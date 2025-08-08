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

void enableExternalREF() {
  uint16_t cmd = 0;
  cmd |= (1 << 2);
  cmd <<= (16 - 6);

  digitalWrite(CS, LOW);
  SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
  SPI.transfer16(cmd);
  digitalWrite(CS, HIGH);
}

void setup() {
  SPI.begin(SCLK, MISO, MOSI, CS);
  Serial.begin(115200);
  

  pinMode(CS, OUTPUT);
  digitalWrite(CS, HIGH);

  enableExternalREF();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("Connected to WiFi");
}

void loop() {


}

