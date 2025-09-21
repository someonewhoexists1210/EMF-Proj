#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <sys/param.h>
#include <sys/stat.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"

#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "driver/sdmmc_host.h"
#include "driver/sdmmc_defs.h"
#include "driver/sdspi_host.h"
#include "esp_vfs_fat.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "lwip/sockets.h"
#include "lwip/inet.h"
#include "lwip/netdb.h"
#include "esp_netif.h"
#include "esp_http_client.h"

// ===================== CONFIG =====================
static const char *TAG = "EMF_FW";

// ---- SPI buses for ADCs (SEPARATE HOSTS + CUSTOM PINS) ----
// MCP3201 on its own SPI host & pins
#define MCP_SPI_HOST       SPI3_HOST   // VSPI controller
#define MCP_SPI_MISO_PIN   19          
#define MCP_SPI_MOSI_PIN   -1
#define MCP_SPI_SCLK_PIN   18
#define MCP3201_CS_PIN     5

// ADS8028 on its own SPI host & pins:
#define ADS_SPI_HOST       SPI2_HOST   // HSPI controller
#define ADS_SPI_MISO_PIN   27
#define ADS_SPI_MOSI_PIN   -1
#define ADS_SPI_SCLK_PIN   14
#define ADS8028_CS_PIN     23

#define SD_MOUNT_POINT     "/sdcard"

// ---- WiFi ----
#define WIFI_SSID          ""
#define WIFI_PASS          ""

#define TRANSFER_ADDRESS "http://192.168.1.100:8000"

// ---- Sampling rates ----
#define LOW_SPS            25000 
#define HIGH_SPS           350000
#define LOW_SAMPLE_INTERVAL_US (1000000 / LOW_SPS)
#define HIGH_SAMPLE_INTERVAL_US   (1000000 / HIGH_SPS)

#define ADS_SPI_CLOCK_HZ   6000000 // ~6 MHz
#define MCP_SPI_CLOCK_HZ   1000000 // ~1 MHz

// ---- Buffer sizes (ping-pong) ----
#define HIGH_BUF_SAMPLES   16384  
#define LOW_BUF_SAMPLES    2048

// ---- File path for raw high-frequency data ----
#define SD_DATA_PATH       SD_MOUNT_POINT "/data.bin"

// ===================== Globals =====================
// SPI handles
static spi_device_handle_t spi_mcp = NULL;  // MCP3201
static spi_device_handle_t spi_ads = NULL;  // ADS8028

// Ping-pong buffer
static uint16_t *highA = NULL;
static uint16_t *highB = NULL;
static uint16_t *lowA  = NULL;
static uint16_t *lowB  = NULL;

// Control flags
static volatile bool running = false;
static volatile bool low_using_A = true;

// Synchronization
static QueueHandle_t q_low_full;   // queue of completed low buffers
static QueueHandle_t q_high_full;  // queue of completed high buffers

static uint64_t tA_start_us = 0;
static uint64_t tB_start_us = 0;

static EventGroupHandle_t sd_events;
#define SD_EVENT_CLOSED (1<<0)
static volatile bool stop_requested = false;


// Low sampler machinery
static TaskHandle_t         low_sampler_task_h = NULL;
static esp_timer_handle_t   low_timer = NULL;
static size_t               low_idx = 0;

// High DMA machinery
static TaskHandle_t         high_dma_task_h = NULL;   // waits for DMA completion & re-queues
static TaskHandle_t         sd_writer_task_h = NULL;  // writes completed buffers to SD

// SD card file pointer
static FILE *sd_fp = NULL;

// Timing
static uint64_t t0_us = 0;

// Utility struct to pass buffer completions
typedef struct {
    uint64_t time;
    uint16_t adc;
    uint16_t samples;
    uint16_t buf[MAX(HIGH_BUF_SAMPLES, LOW_BUF_SAMPLES)];
} data_chunk_t;



// ===================== WiFi =====================
static void wifi_init_sta(void) {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    wifi_config_t wifi_config = {0};
    strncpy((char*)wifi_config.sta.ssid, WIFI_SSID, sizeof(wifi_config.sta.ssid));
    strncpy((char*)wifi_config.sta.password, WIFI_PASS, sizeof(wifi_config.sta.password));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "WiFi init, connecting to %s", WIFI_SSID);
}

// ===================== SD Card =====================
static esp_err_t sd_init(void) {
    esp_err_t ret;
    ESP_LOGI(TAG, "Initializing SD card");

    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT();

    slot_config.width = 4;
    gpio_set_pull_mode(GPIO_NUM_15, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(GPIO_NUM_2,  GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(GPIO_NUM_4,  GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(GPIO_NUM_12, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(GPIO_NUM_13, GPIO_PULLUP_ONLY);

    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 3,
        .allocation_unit_size = 16 * 1024
    };

    sdmmc_card_t *card;
    ret = esp_vfs_fat_sdmmc_mount(SD_MOUNT_POINT, &host, &slot_config, &mount_config, &card);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to mount SD card: %s", esp_err_to_name(ret));
        return ret;
    }
    sdmmc_card_print_info(stdout, card);
    return ESP_OK;
}

// ===================== SPI ADC Setup =====================
static esp_err_t spi_init_adcs(void) {
    spi_bus_config_t buscfg_mcp = {
        .mosi_io_num = MCP_SPI_MOSI_PIN,
        .miso_io_num = MCP_SPI_MISO_PIN,
        .sclk_io_num = MCP_SPI_SCLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LOW_BUF_SAMPLES * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(MCP_SPI_HOST, &buscfg_mcp, SPI_DMA_CH_AUTO));

    spi_device_interface_config_t devcfg_mcp = {
        .clock_speed_hz = MCP_SPI_CLOCK_HZ,
        .mode = 0,
        .spics_io_num = MCP3201_CS_PIN,
        .queue_size = 4,
        .flags = SPI_DEVICE_NO_DUMMY,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(MCP_SPI_HOST, &devcfg_mcp, &spi_mcp));

    spi_bus_config_t buscfg_ads = {
        .mosi_io_num = ADS_SPI_MOSI_PIN,
        .miso_io_num = ADS_SPI_MISO_PIN,
        .sclk_io_num = ADS_SPI_SCLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = HIGH_BUF_SAMPLES * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(ADS_SPI_HOST, &buscfg_ads, SPI_DMA_CH_AUTO));

    spi_device_interface_config_t devcfg_ads = {
        .clock_speed_hz = ADS_SPI_CLOCK_HZ,
        .mode = 0,
        .spics_io_num = ADS8028_CS_PIN,
        .queue_size = 8,
        .flags = SPI_DEVICE_NO_DUMMY,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(ADS_SPI_HOST, &devcfg_ads, &spi_ads));

    return ESP_OK;
}

// ===================== MCP3201: one-sample read =====================
static inline uint16_t mcp3201_read_sample(void) {
    // MCP3201 returns 12-bit AD value MSB-aligned over 2 bytes
    uint16_t rx = 0;
    spi_transaction_t t = {0};
    t.length = 16; 
    t.flags = SPI_TRANS_USE_RXDATA; // internal rxdata faster for 2 bytes
    esp_err_t ret = spi_device_polling_transmit(spi_mcp, &t);
    if (ret != ESP_OK) {
        return 0;
    }
    rx = (t.rx_data[0] << 8) | t.rx_data[1];
    // First null bit, then 12 data bits
    rx = (rx >> 1) & 0x0FFF;
    return rx;
}

// ===================== Low-frequency sampler =====================
static void low_sampler_task(void *arg) {
    uint16_t *cur = lowA;
    uint64_t time_start = get_rel_us();

    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (!running) {
            if (low_idx != 0) {
                // Send partial buffer
                data_chunk_t chunk = {
                    .adc = 1,
                    .buf = {0},
                    .samples = low_idx,
                    .time = time_start
                };
                memcpy(chunk.buf, cur, low_idx * sizeof(uint16_t));
                xQueueSend(q_low_full, &chunk, portMAX_DELAY);
                low_idx = 0;
            }
            continue;
        }
        cur[low_idx] = mcp3201_read_sample();
    
        if (low_idx >= LOW_BUF_SAMPLES) {
            // Buffer full
            data_chunk_t chunk = {
                .adc = 1,
                .buf = {0},
                .samples = LOW_BUF_SAMPLES,
                .time = time_start
            };
            memcpy(chunk.buf, cur, LOW_BUF_SAMPLES * sizeof(uint16_t));

            if (cur == lowA) {
                low_using_A = true;
                cur = lowB;
            } else {
                low_using_A = false;
                cur = lowA;
            }
            low_idx = 0;
            time_start = get_rel_us();
            xQueueSend(q_low_full, &chunk, portMAX_DELAY);
        }
    }
}

static void low_timer_cb(void *arg) {
    if (running) vTaskNotifyGive(low_sampler_task_h);
}

static void low_sampler_start(void) {
    const esp_timer_create_args_t targs = {
        .callback = &low_timer_cb,
        .arg = NULL,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "low-25k"
    };
    ESP_ERROR_CHECK(esp_timer_create(&targs, &low_timer));
    // Period = 1e6 / 25,000 = 40 us
    ESP_ERROR_CHECK(esp_timer_start_periodic(low_timer, 40));
}

static void low_sampler_stop(void) {
    if (low_timer) esp_timer_stop(low_timer);
}

// ===================== ADS8028: continuous DMA reader =====================
static void high_dma_task(void *arg) {
    uint16_t ctrl = ads8028_ctrl_word(true /*repeat*/, 0x01 /*AIN0*/);
    uint8_t ctrl_tx[2] = { (uint8_t)(ctrl >> 8), (uint8_t)(ctrl & 0xFF) };
    spi_transaction_t t_cfg = {0};
    t_cfg.length = 16;
    t_cfg.tx_buffer = ctrl_tx;
    ESP_ERROR_CHECK(spi_device_transmit(spi_ads, &t_cfg));

    // Discard first result frame
    spi_transaction_t t_dummy = {0};
    t_dummy.length = 16;
    t_dummy.flags = SPI_TRANS_USE_RXDATA;
    ESP_ERROR_CHECK(spi_device_transmit(spi_ads, &t_dummy));

    spi_transaction_t tA = {0}, tB = {0};
    tA.length = HIGH_BUF_SAMPLES * 16; // bits
    tA.rx_buffer = highA;              // tx will be 0x00, clocks data out
    tB.length = HIGH_BUF_SAMPLES * 16;
    tB.rx_buffer = highB;

    // Queue both to prime the pump
    ESP_ERROR_CHECK(spi_device_queue_trans(spi_ads, &tA, portMAX_DELAY));
    uint64_t tA_start_us = get_rel_us();

    ESP_ERROR_CHECK(spi_device_queue_trans(spi_ads, &tB, portMAX_DELAY));
    uint64_t tB_start_us = get_rel_us();

    while (1) {
        spi_transaction_t *ret_t = NULL;
        esp_err_t ret = spi_device_get_trans_result(spi_ads, &ret_t, portMAX_DELAY);
        if (ret == ESP_OK) {
            if (running) {
                data_chunk_t chunk = {
                    .time = (ret_t == &tA) ? tA_start_us : tB_start_us,
                    .adc = 0,
                    .samples = HIGH_BUF_SAMPLES,
                    .buf = (uint16_t*)ret_t->rx_buffer
                };
                xQueueSend(q_high_full, &chunk, portMAX_DELAY);

                if (ret_t == &tA) {
                    ESP_ERROR_CHECK(spi_device_queue_trans(spi_ads, &tA, portMAX_DELAY));
                    tA_start_us = get_rel_us();
                } else {
                    ESP_ERROR_CHECK(spi_device_queue_trans(spi_ads, &tB, portMAX_DELAY));
                    tB_start_us = get_rel_us();
                }
            }
            else {
                int64_t now_us = get_rel_us();
                int64_t elapsed_us;
                if (ret_t == &tA) {
                    elapsed_us = now_us - tA_start_us;
                } else {
                    elapsed_us = now_us - tB_start_us;
                }

                size_t samples_valid = elapsed_us / 3; // 1 second / 350 ksps is ~3 us/sample
                if (samples_valid > HIGH_BUF_SAMPLES) samples_valid = HIGH_BUF_SAMPLES;

                data_chunk_t last_chunk = {
                    .buf = (uint16_t*)ret_t->rx_buffer,
                    .samples = samples_valid,
                    .time = (ret_t == &tA) ? tA_start_us : tB_start_us,
                    .adc = (ret_t == &tA) ? 0 : 1
                };

                xQueueSend(q_high_full, &last_chunk, portMAX_DELAY);
            }
        }
    }
}

// ===================== SD writer task =====================
static void sd_writer_task(void *arg) {
    sd_fp = fopen(SD_DATA_PATH, "wb");
    if (!sd_fp) {
        ESP_LOGE(TAG, "Failed to open SD file for writing");
    }

    
    QueueSetHandle_t qset = xQueueCreateSet(16);
    xQueueAddToSet(q_high_full, qset);
    xQueueAddToSet(q_low_full, qset);

    data_chunk_t hch;
    data_chunk_t lch;

    while (1) {
        QueueSetMemberHandle_t which = xQueueSelectFromSet(qset, pdMS_TO_TICKS(500));
        if (which == q_high_full && xQueueReceive(q_high_full, &hch, 0) == pdTRUE) {
            if (sd_fp && running && hch.samples) {

                data_chunk_t data;
                data.time = hch.time;
                data.samples = (uint16_t)hch.samples;
                data.adc = 0;
                memcpy(data.buf, hch.buf, hch.samples * sizeof(uint16_t));

                size_t wrote_hdr = fwrite(&data, sizeof(data), 1, sd_fp);
                uint8_t pad[5] = {0};
                size_t wrote_pad = fwrite(pad, 1, 5, sd_fp);
                if (wrote_hdr != 1 || wrote_pad != 5) {
                    ESP_LOGE(TAG, "HIGH FREQ SD write header failed: %u", (unsigned)wrote_hdr);
                }

                size_t wrote = fwrite(hch.buf, sizeof(uint16_t), hch.samples, sd_fp);
                if (wrote != hch.samples) {
                    ESP_LOGE(TAG, "HIGH FREQ SD write short: %u/%u", (unsigned)wrote, (unsigned)hch.samples);
                }
            }
        } else if (which == q_low_full && xQueueReceive(q_low_full, &lch, 0) == pdTRUE) {
            if (sd_fp && running && lch.samples) {

                data_chunk_t data;
                data.time = lch.time;
                data.samples = (uint16_t)lch.samples;
                data.adc = 1;
                memcpy(data.buf, lch.buf, lch.samples * sizeof(uint16_t));

                size_t wrote_hdr = fwrite(&data, sizeof(data), 1, sd_fp);
                if (wrote_hdr != 1) {
                    ESP_LOGE(TAG, "LOW FREQ SD write header failed: %u", (unsigned)wrote_hdr);
                }

                size_t wrote = fwrite(lch.buf, sizeof(uint16_t), lch.samples, sd_fp);
                if (wrote != lch.samples) {
                    ESP_LOGE(TAG, "LOW FREQ SD write short: %u/%u", (unsigned)wrote, (unsigned)lch.samples);
                }
            }

        } else{
            if (stop_requested){
                while (xQueueReceive(q_high_full, &hch, 0) == pdTRUE) {
                    if (sd_fp && hch.samples) {
                        data_chunk_t data;
                        data.time = hch.time;
                        data.samples = (uint16_t)hch.samples;
                        data.adc = 1;
                        memcpy(data.buf, hch.buf, hch.samples * sizeof(uint16_t));
                        fwrite(&data, sizeof(data), 1, sd_fp);
                        fwrite(hch.buf, sizeof(uint16_t), hch.samples, sd_fp);
                    }
                }
                while (xQueueReceive(q_low_full, &lch, 0) == pdTRUE) {
                    if (sd_fp && lch.samples) {
                        data_chunk_t data;
                        data.time = lch.time;
                        data.samples = (uint16_t)lch.samples;
                        data.adc = 1;
                        memcpy(data.buf, lch.buf, lch.samples * sizeof(uint16_t));
                        fwrite(&data, sizeof(data), 1, sd_fp);
                        fwrite(lch.buf, sizeof(uint16_t), lch.samples, sd_fp);
                    }
                }
                if (sd_fp) {
                    fflush(sd_fp);
                    fclose(sd_fp);
                    sd_fp = NULL;
                }
                xEventGroupSetBits(sd_events, SD_EVENT_CLOSED);
                stop_requested = false;
            }

        }
    }
}

// ===================== Main setup =====================
void setup_signal(){
    t0_us = esp_timer_get_time();
    ESP_ERROR_CHECK(nvs_flash_init());

    // Wait a bit for IP
    vTaskDelay(pdMS_TO_TICKS(2000));

    // SD card
    ESP_ERROR_CHECK(sd_init());

    // SPI ADCs
    ESP_ERROR_CHECK(spi_init_adcs());

    // Buffers
    highA = heap_caps_malloc(HIGH_BUF_SAMPLES * sizeof(uint16_t), MALLOC_CAP_DMA);
    highB = heap_caps_malloc(HIGH_BUF_SAMPLES * sizeof(uint16_t), MALLOC_CAP_DMA);
    lowA  = heap_caps_malloc(LOW_BUF_SAMPLES  * sizeof(uint16_t), MALLOC_CAP_8BIT);
    lowB  = heap_caps_malloc(LOW_BUF_SAMPLES  * sizeof(uint16_t), MALLOC_CAP_8BIT);

    if (!highA || !highB || !lowA || !lowB) {
        ESP_LOGE(TAG, "Buffer allocation failed");
        abort();
    }

    // Sync primitives
    q_high_full = xQueueCreate(8, sizeof(data_chunk_t));
    q_low_full  = xQueueCreate(8, sizeof(data_chunk_t));

    // Tasks
    xTaskCreatePinnedToCore(low_sampler_task, "low_sampler", 4096, NULL, 8, &low_sampler_task_h, 0);
    xTaskCreatePinnedToCore(high_dma_task,   "high_dma",    4096, NULL, 9, &high_dma_task_h, 1);
    xTaskCreatePinnedToCore(sd_writer_task,  "sd_writer",   4096, NULL, 7, &sd_writer_task_h, 1);

    sd_events = xEventGroupCreate();

    // Web server
    start_webserver();

    // Start low sampler timer
    low_sampler_start();
}

void setup_transfer(){
    struct stat st;
    if (stat(SD_DATA_PATH, &st) != 0) {
        ESP_LOGE(TAG, "Data file does not exist");
        return;
    }
    size_t file_size = st.st_size;
    ESP_LOGI(TAG, "Data file size: %u bytes", (unsigned)file_size);

    if (file_size < (sizeof(uint64_t) + sizeof(uint16_t) * 2)) {
        ESP_LOGE(TAG, "Data file too small");
        return;
    }

    FILE *fp = fopen(SD_DATA_PATH, "rb");
    if (!fp) {
        ESP_LOGE(TAG, "Failed to open SD card data file");
        return;
    }

    esp_http_client_config_t config = {
        .url = TRANSFER_ADDRESS,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 10000,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        ESP_LOGE(TAG, "Failed to initialize HTTP client");
        fclose(fp);
        return;
    }

    char clen[32];
    snprintf(clen, sizeof(clen), "%u", (unsigned)file_size);
    esp_http_client_set_header(client, "Content-Type", "application/octet-stream");
    esp_http_client_set_header(client, "Content-Length", clen);

    esp_err_t err = esp_http_client_open(client, file_size);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open HTTP connection: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        fclose(fp);
        return;
    }

    uint8_t buf[4096];
    size_t sent = 0;
    while (1){
        size_t r = fread(buf, 1, sizeof(buf), fp);
        if (r <= 0) break;
        int w = esp_http_client_write(client, (const char *)buf, r);
        if (w < 0) {
            ESP_LOGE(TAG, "write failed: %d", w);
            err = ESP_FAIL;
            break;
        }
        sent += w;
    }
    fclose(fp);

    esp_http_client_close(client);
    int status = esp_http_client_get_status_code(client);
    long long resp_len = esp_http_client_get_content_length(client);
    ESP_LOGI(TAG, "HTTP POST Status = %d, content_length = %lld, sent = %u", status, resp_len, (unsigned)sent);
    return (status % 200 < 100) ? ESP_OK : ESP_FAIL;
    
}

// ===================== App Main =====================
void app_main(void) {
    ESP_LOGI(TAG, "Firmware starting...");

    ESP_LOGI(TAG, "Waiting for serial message to start...");
    char c;
    while (1) {
        if (read(0, &c, 1) == 1) {
            if (c == '1' || c == '0' || c == 'e') break;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    ESP_LOGI(TAG, "Serial start received");
    if (c == '1') {
        ESP_LOGI(TAG, "Starting signal acquisition mode");
        setup_signal();
    } else if (c == '0') {
        ESP_LOGI(TAG, "Starting data transfer mode");
        wifi_init_sta();
        setup_transfer();
    } else if (c == 'e') {
        ESP_LOGI(TAG, "Exiting as per serial command");
    }
}

// Returns the current relative microsecond timestamp
static inline uint64_t get_rel_us(void) {
    return esp_timer_get_time() - t0_us;
}

// ---- ADS8028 control word builder ----
// Control register [15:0] = {WRITE, REPEAT, AIN0..AIN7, TSENSE, X, X, EXT_REF, TMP_AVG, STANDBY}
// One-frame latency
static inline uint16_t ads8028_ctrl_word(bool repeat, uint8_t channel_mask) {
    uint16_t w = 0;
    w |= (1u << 15);                 // WRITE=1
    if (repeat) w |= (1u << 14);     // REPEAT
    w |= ((uint16_t)(channel_mask & 0xFF) << 6); // AIN0..AIN7
    w |= (1u << 2); // EXT_REF
    return w;
}
// ---- ADS8028 DMA frame ----
static inline uint16_t ads8028_unpack12(const uint8_t rx[2]) {
    // rx[0] contains ADD3..ADD0 and DB11..DB8; rx[1] contains DB7..DB0
    // Keep only the 12 LSBs of the combined 16 bits
    return ((uint16_t)rx[0] << 8 | rx[1]) & 0x0FFF;
}

// ---- MCP3201 read ----
static inline uint16_t mcp3201_read12(const uint8_t b0, const uint8_t b1) {
    // b0: [NULL B11 B10 B9 B8 B7 B6 B5]
    // b1: [B4 B3 B2 B1 B0 x x x] (x = tri-state/undefined)
    uint16_t v = ((uint16_t)(b0 & 0x7F) << 5) | (b1 >> 3); // 12-bit
    return v;
}