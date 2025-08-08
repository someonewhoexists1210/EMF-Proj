#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <WiFi.h>

#define MISO 12
#define MOSI 13
#define SCLK 14
#define CS 15

const char* ssid = "your-SSID";
const char* password = "your-PASSWORD";

static const SPISettings ADS_SPI(8000000, MSBFIRST, SPI_MODE0);
const uint16_t sampleCount = 4096;
uint16_t samplesA[sampleCount];
uint16_t samplesB[sampleCount];

bool usingA = true;
bool readytosend = false;

const uint16_t command = 0xA004; 
uint16_t startTime;

void sendCmd(uint16_t cmd) {
  digitalWrite(CS, LOW);
  SPI.transfer16(cmd);
  digitalWrite(CS, HIGH);
}

void sampling(void *pv){
  SPI.begin(SCLK, MISO, MOSI, CS);
  SPI.beginTransaction(ADS_SPI);
  sendCmd(0xA004);
  delayMicroseconds(10);

  while (1){
    uint16_t *buf = usingA ? samplesA : samplesB;
    for (uint16_t i = 0; i < sampleCount; i++) {
      digitalWrite(CS, LOW);
      buf[i] = SPI.transfer16(0x0000) >> 4;
      digitalWrite(CS, HIGH);
    }
    usingA = !usingA;
    readytosend = true;
  }
}


void transfer(void *pv) {
  while (1) {
    if (readytosend) {
      uint16_t *bufToSend = usingA ? samplesB : samplesA;
      
      readytosend = false;
    }
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}


void setup() {
  pinMode(CS, OUTPUT);
  digitalWrite(CS, HIGH);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println(".");
  }
  Serial.println("Connected to WiFi");

  xTaskCreatePinnedToCore(sampling, "Sampler", 4096, NULL, 5, NULL, 1);
}

void loop() {
  
  // Process samples (e.g., send over Wi-Fi)
  // ...

}

