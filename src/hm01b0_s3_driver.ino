#include <Arduino.h>
#include <Wire.h>

#include "hm01b0.h"
#include "cam_s3.h"

#define SDA_PIN 4
#define SCL_PIN 5

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("=== HM01B0 ESP32-S3 DRIVER TEST ===");

  Wire.begin(SDA_PIN, SCL_PIN, 400000);

  Serial.println("Initializing HM01B0...");
  if (!hm01b0_init()) {
    Serial.println("HM01B0 init failed");
    while (1);
  }

  Serial.println("Initializing CAM peripheral...");
  if (!cam_init()) {
    Serial.println("CAM init failed");
    while (1);
  }

  Serial.println("Capturing one frame...");
  uint8_t *frame;

  if (!cam_capture_frame(&frame)) {
    Serial.println("Capture failed");
    while (1);
  }

  Serial.println("Capture OK. Dump first 64 bytes:");
  for (int i = 0; i < 64; i++) {
    Serial.printf("%02X ", frame[i]);
  }
  Serial.println();
}

void loop() {}
