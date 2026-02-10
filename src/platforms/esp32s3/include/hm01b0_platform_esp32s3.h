/*
Copyright (c) 2019 SparkFun Electronics

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#ifndef _HM01B0_PLATFORM_ESP32S3_H_
#define _HM01B0_PLATFORM_ESP32S3_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "hm01b0.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "esp_err.h"
#include "esp_timer.h"

// ESP32-S3 Camera Data Pins (8-bit parallel interface)
// Modify these according to your board configuration
#define HM01B0_PIN_D0           GPIO_NUM_2
#define HM01B0_PIN_D1           GPIO_NUM_4
#define HM01B0_PIN_D2           GPIO_NUM_5
#define HM01B0_PIN_D3           GPIO_NUM_18
#define HM01B0_PIN_D4           GPIO_NUM_19
#define HM01B0_PIN_D5           GPIO_NUM_20
#define HM01B0_PIN_D6           GPIO_NUM_21
#define HM01B0_PIN_D7           GPIO_NUM_22

// Synchronization Pins
#define HM01B0_PIN_VSYNC        GPIO_NUM_7
#define HM01B0_PIN_HSYNC        GPIO_NUM_8
#define HM01B0_PIN_PCLK         GPIO_NUM_6

// Control Pins
#define HM01B0_PIN_TRIG         GPIO_NUM_3
#define HM01B0_PIN_INT          GPIO_NUM_1
#define HM01B0_PIN_MCLK         GPIO_NUM_0

// I2C Configuration
#define HM01B0_I2C_PORT         I2C_NUM_0
#define HM01B0_I2C_SDA_PIN      GPIO_NUM_9
#define HM01B0_I2C_SCL_PIN      GPIO_NUM_10
#define HM01B0_I2C_CLOCK_FREQ   100000  // 100 kHz

// MCLK Configuration (using LEDC PWM timer)
#define HM01B0_LEDC_TIMER       LEDC_TIMER_0
#define HM01B0_LEDC_CHANNEL     LEDC_CHANNEL_0
#define HM01B0_LEDC_MODE        LEDC_HIGH_SPEED_MODE
#define HM01B0_MCLK_FREQ        12000000  // 12 MHz

// Fast-access macros for reading sync signals
#define HM01B0_READ_VSYNC       (gpio_get_level(HM01B0_PIN_VSYNC))
#define HM01B0_READ_HSYNC       (gpio_get_level(HM01B0_PIN_HSYNC))
#define HM01B0_READ_PCLK        (gpio_get_level(HM01B0_PIN_PCLK))
#define HM01B0_READ_BYTE        (read_camera_byte())

// Type Definitions for ESP32-S3 platform
typedef struct _hm01b0_platform_esp32s3_arg_t {
  uint16_t                ui16SlvAddr;           // I2C slave address
  i2c_port_t              eI2CPort;              // I2C port number
  
  gpio_num_t              ui8PinD0;
  gpio_num_t              ui8PinD1;
  gpio_num_t              ui8PinD2;
  gpio_num_t              ui8PinD3;
  gpio_num_t              ui8PinD4;
  gpio_num_t              ui8PinD5;
  gpio_num_t              ui8PinD6;
  gpio_num_t              ui8PinD7;
  
  gpio_num_t              ui8PinVSYNC;
  gpio_num_t              ui8PinHSYNC;
  gpio_num_t              ui8PinPCLK;
  
  gpio_num_t              ui8PinTrig;
  gpio_num_t              ui8PinInt;
  gpio_num_t              ui8PinMCLK;
  
  gpio_num_t              ui8PinSCL;
  gpio_num_t              ui8PinSDA;
} hm01b0_platform_esp32s3_arg_t;

extern hm01b0_platform_esp32s3_arg_t   hm01b0_platform_esp32s3_args;

// ESP32-S3 HM01B0 Configuration (provided to hm01b0_arduino.h)
extern hm01b0_cfg_t hm01b0_cfg;

// Interface Function Declarations
hm01b0_status_e   hm01b0_platform_esp32s3_init(hm01b0_cfg_t* psCfg, void* arg);
hm01b0_status_e   hm01b0_platform_esp32s3_write(hm01b0_cfg_t* psCfg, uint16_t ui16Reg, uint8_t *pui8Value, uint32_t ui32NumBytes, void* arg);
hm01b0_status_e   hm01b0_platform_esp32s3_read(hm01b0_cfg_t* psCfg, uint16_t ui16Reg, uint8_t *pui8Value, uint32_t ui32NumBytes, void* arg);
hm01b0_status_e   hm01b0_platform_esp32s3_mclk(hm01b0_cfg_t* psCfg, bool enable, void* arg);
hm01b0_status_e   hm01b0_platform_esp32s3_trig(hm01b0_cfg_t* psCfg, bool enable, void* arg);
hm01b0_status_e   hm01b0_platform_esp32s3_deinit(hm01b0_cfg_t* psCfg, void* arg);

// Helper functions
uint8_t read_camera_byte(void);
void gpio_isr_handler(void* arg);

#ifdef __cplusplus
}
#endif

#endif // _HM01B0_PLATFORM_ESP32S3_H_
