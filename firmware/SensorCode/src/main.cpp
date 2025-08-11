#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

// SPI pins for ADS8028
#define PIN_CS   15
#define PIN_MISO 12
#define PIN_MOSI 13
#define PIN_SCLK 14

// Wi-Fi credentials
const char* ssid = "";
const char* password = "";

// Web server and WebSocket
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// SPI settings
static const SPISettings ADS_SPI(16000000, MSBFIRST, SPI_MODE0);

// Sampling buffer params
const uint32_t SAMPLE_COUNT = 4096;
static uint16_t samples[2][SAMPLE_COUNT];
volatile uint8_t fillIndex = 0;
volatile bool bufReady[2] = {false, false};
SemaphoreHandle_t xBufSemaphore;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
volatile uint16_t cmd = 0xA004;

inline uint16_t extract12(uint16_t raw) {
  return (raw >> 4) & 0x0FFF;
}

// ADC sampling task (Core 1)
void samplingTask(void* pv) {
  while (true) {
    uint8_t idx = fillIndex;
    uint16_t* buf = samples[idx];

    SPI.beginTransaction(ADS_SPI);
    digitalWrite(PIN_CS, LOW);

    SPI.transfer16(cmd);

    for (uint32_t i = 0; i < SAMPLE_COUNT; ++i) {
      uint16_t raw = SPI.transfer16(0x0000);
      buf[i] = extract12(raw);
    }

    digitalWrite(PIN_CS, HIGH);
    SPI.endTransaction();
    taskENTER_CRITICAL(&mux);
    bufReady[idx] = true;
    fillIndex = 1 - idx;
    taskEXIT_CRITICAL(&mux);

    xSemaphoreGive(xBufSemaphore);
  }
}

// WebSocket event handler 
void onWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
               AwsEventType type, void* arg, uint8_t* data, size_t len) {
  if (type == WS_EVT_DATA) {
    if (len >= 3) {
      uint8_t channel = data[0];
      uint16_t rate = (data[1] << 8) | data[2];
      bool start = (len > 3) ? (data[3] == 1) : false;

      // Update ADC command for channel selection
      taskENTER_CRITICAL(&mux);
      cmd = 0xA000 | ((channel & 0x07) << 8) | 0x04;
      taskEXIT_CRITICAL(&mux);

      // Sampling rate code pending
      // Start stop code pending
    }
  }
}

// Send buffers via WebSocket
void transferTask(void* pv) {
  while (WiFi.status() != WL_CONNECTED) vTaskDelay(100 / portTICK_PERIOD_MS);

  while (true) {
    if (xSemaphoreTake(xBufSemaphore, portMAX_DELAY)) {
      uint8_t sendIdx = bufReady[0] ? 0 : (bufReady[1] ? 1 : 255);
      if (sendIdx == 255) continue;

      // Pack into 3 bytes per 2 samples
      size_t outSize = (SAMPLE_COUNT / 2) * 3;
      static uint8_t outBuf[ (SAMPLE_COUNT / 2) * 3 ];
      for (uint32_t i = 0, j = 0; i < SAMPLE_COUNT; i += 2, j += 3) {
        uint16_t s0 = samples[sendIdx][i];
        uint16_t s1 = samples[sendIdx][i+1];
        outBuf[j]   = (s0 >> 4) & 0xFF;
        outBuf[j+1] = ((s0 & 0x0F) << 4) | (s1 >> 8);
        outBuf[j+2] = s1 & 0xFF;
      }

      ws.binaryAll(outBuf, outSize);
      taskENTER_CRITICAL(&mux);
      bufReady[sendIdx] = false;
      taskEXIT_CRITICAL(&mux);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_CS, OUTPUT);
  digitalWrite(PIN_CS, HIGH);

  // Initialize SPI and Wi-Fi
  SPI.begin(PIN_SCLK, PIN_MISO, PIN_MOSI, PIN_CS);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(200);
  Serial.println("Wi-Fi connected");

  // Setup WebSocket handler
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.begin();

  xBufSemaphore = xSemaphoreCreateBinary();
  xTaskCreatePinnedToCore(samplingTask, "Sampler", 4096, NULL, 5, NULL, 1);
  xTaskCreatePinnedToCore(transferTask, "Transfer", 8192, NULL, 5, NULL, 0);
}

void loop() {
  delay(1000);
}
