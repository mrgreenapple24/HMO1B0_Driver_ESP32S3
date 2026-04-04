#include <Arduino.h>
#include <Wire.h>
#include "hm01b0_driver.h"

#define I2C_SDA 8
#define I2C_SCL 9

uint8_t *frame_buffer;

const hm01b0_reg_config_t hm01b0_init_seq[] = {
    {HM01B0_REG_MODE_SELECT, HM01B0_MODE_STREAMING}
};

void setup() {
    Serial.begin(2000000); // Very high baud rate for image transfer
    while (!Serial) delay(10);

    Wire.begin(I2C_SDA, I2C_SCL);
    hm01b0_init_parallel_pins();

    if (hm01b0_check_id() != 0) {
        Serial.println("Sensor not found!");
        while(1);
    }

    // Load configuration to start camera
    hm01b0_load_config(hm01b0_init_seq, sizeof(hm01b0_init_seq)/sizeof(hm01b0_init_seq[0]));

    // Allocate buffer
    frame_buffer = (uint8_t*)malloc(HM01B0_WIDTH * HM01B0_HEIGHT);
    if (frame_buffer == NULL) {
        Serial.println("Memory allocation failed!");
        while(1);
    }
}

void loop() {
    if (hm01b0_read_frame(frame_buffer) == 0) {
        Serial.write((const uint8_t*)"*FRAME*", 7);
        Serial.write(frame_buffer, HM01B0_WIDTH * HM01B0_HEIGHT);
    } else {
        Serial.println("Failed to read frame.");
    }
    delay(2000);
}
