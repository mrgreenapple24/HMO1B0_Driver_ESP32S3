#ifndef HM01B0_DRIVER_H
#define HM01B0_DRIVER_H

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

// I2C Address for HM01B0 (Usually 0x24 when I2C_SEL is low, 0x34 when high)
#define HM01B0_DEVICE_ADDR 0x24

// Key Registers (HM01B0 uses 16-bit register addresses, 8-bit data)
#define HM01B0_REG_MODEL_ID_H      0x0000
#define HM01B0_REG_MODEL_ID_L      0x0001
#define HM01B0_REG_MODE_SELECT     0x0100
#define HM01B0_REG_SW_RESET        0x0103

#define HM01B0_MODEL_ID            0x01B0

#define HM01B0_MODE_STANDBY        0x00
#define HM01B0_MODE_STREAMING      0x01

// Camera Resolution
#define HM01B0_WIDTH               320
#define HM01B0_HEIGHT              240

// ESP32-S3 Parallel Bus Pins (Define these according to your wiring)
#define HM01B0_PIN_VSYNC           4
#define HM01B0_PIN_HSYNC           5
#define HM01B0_PIN_PCLK            6
// For fastest software polling on ESP32-S3, try to wire D0-D7 to contiguous GPIOs (e.g., 7 to 14)
#define HM01B0_PIN_D0              7
#define HM01B0_PIN_D1              8
#define HM01B0_PIN_D2              9
#define HM01B0_PIN_D3              10
#define HM01B0_PIN_D4              11
#define HM01B0_PIN_D5              12
#define HM01B0_PIN_D6              13
#define HM01B0_PIN_D7              14

typedef struct {
    uint16_t reg;
    uint8_t  val;
} hm01b0_reg_config_t;

int hm01b0_write_byte(uint16_t reg, uint8_t data);
int hm01b0_read_byte(uint16_t reg, uint8_t *dest);
int hm01b0_read_bytes(uint16_t reg, uint8_t *dest, unsigned int len);

int hm01b0_check_id();
int hm01b0_software_reset();
int hm01b0_set_mode(uint8_t mode);
int hm01b0_load_config(const hm01b0_reg_config_t *config_array, size_t size);

void hm01b0_init_parallel_pins();
int hm01b0_read_frame(uint8_t *frame_buffer);

#endif // HM01B0_DRIVER_H
