#include "hm01b0_driver.h"

#ifndef DBG_PRINTLN
    #ifdef SERIAL_DEBUG
        #define DBG_PRINTLN(x) Serial.println(x)
        #define DBG_PRINTF(...) Serial.printf(__VA_ARGS__)
    #else
        #define DBG_PRINTLN(x)
        #define DBG_PRINTF(...)
    #endif
#endif

int hm01b0_read_byte(uint16_t reg, uint8_t *dest) {
    Wire.beginTransmission(HM01B0_DEVICE_ADDR);
    Wire.write(reg >> 8);   // MSB
    Wire.write(reg & 0xFF); // LSB
    if (Wire.endTransmission(false) != 0) {
        DBG_PRINTLN("Sensor did not ACK (read)");
        return -1;
    }

    Wire.requestFrom((uint16_t)HM01B0_DEVICE_ADDR, (uint8_t)1, (uint8_t)true);
    if (Wire.available()) {
        *dest = Wire.read();
        return 0;
    }
    return -1;
}

int hm01b0_read_bytes(uint16_t reg, uint8_t *dest, unsigned int len) {
    Wire.beginTransmission(HM01B0_DEVICE_ADDR);
    Wire.write(reg >> 8);
    Wire.write(reg & 0xFF);
    if (Wire.endTransmission(false) != 0) {
        return -1;
    }

    Wire.requestFrom((uint16_t)HM01B0_DEVICE_ADDR, (uint8_t)len, (uint8_t)true);
    unsigned int idx = 0;
    while (Wire.available() && idx < len) {
        dest[idx++] = Wire.read();
    }
    return (idx == len) ? 0 : -1;
}

int hm01b0_write_byte(uint16_t reg, uint8_t data) {
    Wire.beginTransmission(HM01B0_DEVICE_ADDR);
    Wire.write(reg >> 8);   // MSB
    Wire.write(reg & 0xFF); // LSB
    Wire.write(data);
    if (Wire.endTransmission() != 0) {
        DBG_PRINTLN("Sensor did not ACK (write)");
        return -1;
    }
    return 0;
}

int hm01b0_check_id() {
    uint8_t id_h = 0, id_l = 0;
    if (hm01b0_read_byte(HM01B0_REG_MODEL_ID_H, &id_h) != 0) return -1;
    if (hm01b0_read_byte(HM01B0_REG_MODEL_ID_L, &id_l) != 0) return -1;

    uint16_t model_id = (id_h << 8) | id_l;
    DBG_PRINTF("HM01B0 Model ID: 0x%04X\n", model_id);

    if (model_id != HM01B0_MODEL_ID) {
        DBG_PRINTLN("ID mismatch!");
        return -1;
    }
    return 0;
}

int hm01b0_software_reset() {
    return hm01b0_write_byte(HM01B0_REG_SW_RESET, 0x01);
}

int hm01b0_set_mode(uint8_t mode) {
    return hm01b0_write_byte(HM01B0_REG_MODE_SELECT, mode);
}

int hm01b0_load_config(const hm01b0_reg_config_t *config_array, size_t size) {
    for (size_t i = 0; i < size; i++) {
        if (hm01b0_write_byte(config_array[i].reg, config_array[i].val) != 0) {
            DBG_PRINTF("Failed writing reg 0x%04X\n", config_array[i].reg);
            return -1;
        }
        delay(1);
    }
    return 0;
}

void hm01b0_init_parallel_pins() {
    pinMode(HM01B0_PIN_VSYNC, INPUT);
    pinMode(HM01B0_PIN_HSYNC, INPUT);
    pinMode(HM01B0_PIN_PCLK, INPUT);
    pinMode(HM01B0_PIN_D0, INPUT);
    pinMode(HM01B0_PIN_D1, INPUT);
    pinMode(HM01B0_PIN_D2, INPUT);
    pinMode(HM01B0_PIN_D3, INPUT);
    pinMode(HM01B0_PIN_D4, INPUT);
    pinMode(HM01B0_PIN_D5, INPUT);
    pinMode(HM01B0_PIN_D6, INPUT);
    pinMode(HM01B0_PIN_D7, INPUT);
}

// Reads one frame via software polling.
// This is a blocking call and relies on strict timing.
int hm01b0_read_frame(uint8_t *frame_buffer) {
    uint32_t pixels_read = 0;
    const uint32_t total_pixels = HM01B0_WIDTH * HM01B0_HEIGHT;

    // 1. Wait for VSYNC to go LOW (End of old frame)
    while(digitalRead(HM01B0_PIN_VSYNC) == HIGH) { yield(); }

    // 2. Wait for VSYNC to go HIGH (Start of new frame)
    while(digitalRead(HM01B0_PIN_VSYNC) == LOW) { yield(); }

    // 3. Read pixels based on PCLK and HSYNC
    while(digitalRead(HM01B0_PIN_VSYNC) == HIGH && pixels_read < total_pixels) {

        // Wait for HSYNC to indicate valid line data
        if (digitalRead(HM01B0_PIN_HSYNC) == HIGH) {

            // Wait for PCLK rising edge (assuming sensor outputs on rising)
            while(digitalRead(HM01B0_PIN_PCLK) == LOW) {}

            uint8_t pixel_val = 0;
            pixel_val |= (digitalRead(HM01B0_PIN_D7) << 7);
            pixel_val |= (digitalRead(HM01B0_PIN_D6) << 6);
            pixel_val |= (digitalRead(HM01B0_PIN_D5) << 5);
            pixel_val |= (digitalRead(HM01B0_PIN_D4) << 4);
            pixel_val |= (digitalRead(HM01B0_PIN_D3) << 3);
            pixel_val |= (digitalRead(HM01B0_PIN_D2) << 2);
            pixel_val |= (digitalRead(HM01B0_PIN_D1) << 1);
            pixel_val |= (digitalRead(HM01B0_PIN_D0) << 0);

            frame_buffer[pixels_read++] = pixel_val;

            // Wait for PCLK to go low
            while(digitalRead(HM01B0_PIN_PCLK) == HIGH) {}
        }
    }

    if (pixels_read == total_pixels) {
        return 0; // Success
    } else {
        DBG_PRINTLN("Frame read timeout or incomplete");
        return -1; // Failure
    }
}
