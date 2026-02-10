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

#if defined(ARDUINO_ARCH_ESP32) || defined(ARDUINO_ESP32_S3)

#include "platforms/esp32s3/include/hm01b0_platform_esp32s3.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Platform-specific argument structure and interface
hm01b0_platform_esp32s3_arg_t hm01b0_platform_esp32s3_args = {
  .ui16SlvAddr        = HM01B0_DEFAULT_ADDRESS,
  .eI2CPort           = HM01B0_I2C_PORT,
  .ui8PinSCL          = HM01B0_I2C_SCL_PIN,
  .ui8PinSDA          = HM01B0_I2C_SDA_PIN,
  
  // Data pins
  .ui8PinD0           = HM01B0_PIN_D0,
  .ui8PinD1           = HM01B0_PIN_D1,
  .ui8PinD2           = HM01B0_PIN_D2,
  .ui8PinD3           = HM01B0_PIN_D3,
  .ui8PinD4           = HM01B0_PIN_D4,
  .ui8PinD5           = HM01B0_PIN_D5,
  .ui8PinD6           = HM01B0_PIN_D6,
  .ui8PinD7           = HM01B0_PIN_D7,
  
  // Sync pins
  .ui8PinVSYNC        = HM01B0_PIN_VSYNC,
  .ui8PinHSYNC        = HM01B0_PIN_HSYNC,
  .ui8PinPCLK         = HM01B0_PIN_PCLK,
  
  // Control pins
  .ui8PinTrig         = HM01B0_PIN_TRIG,
  .ui8PinInt          = HM01B0_PIN_INT,
  .ui8PinMCLK         = HM01B0_PIN_MCLK,
};

// Interface structure
hm01b0_if_t hm01b0_platform_esp32s3_if = {
  .init     = hm01b0_platform_esp32s3_init,
  .write    = hm01b0_platform_esp32s3_write,
  .read     = hm01b0_platform_esp32s3_read,
  .mclk     = hm01b0_platform_esp32s3_mclk,
  .trig     = hm01b0_platform_esp32s3_trig,
  .deinit   = hm01b0_platform_esp32s3_deinit,
  .arg      = (void*)(&hm01b0_platform_esp32s3_args),
};

// Configuration structure
hm01b0_cfg_t hm01b0_cfg = {
  .interface = &hm01b0_platform_esp32s3_if,
};

// Global I2C handle and mclk initialization flag
static bool mclk_initialized = false;

/**
 * @brief Initialize the ESP32-S3 platform
 * 
 * Sets up I2C interface, GPIO pins for data/sync lines, and configures
 * the camera parallel interface.
 */
hm01b0_status_e hm01b0_platform_esp32s3_init(hm01b0_cfg_t* psCfg, void* arg) {
  hm01b0_status_e retval = HM01B0_ERR_OK;
  hm01b0_platform_esp32s3_arg_t* args = (hm01b0_platform_esp32s3_arg_t*)(arg);
  
  // Configure I2C master
  i2c_config_t conf = {
    .mode = I2C_MODE_MASTER,
    .sda_io_num = args->ui8PinSDA,
    .scl_io_num = args->ui8PinSCL,
    .sda_pullup_en = GPIO_PULLUP_ENABLE,
    .scl_pullup_en = GPIO_PULLUP_ENABLE,
    .master.clk_speed = HM01B0_I2C_CLOCK_FREQ,
    .clk_flags = 0,
  };
  
  if (i2c_param_config(args->eI2CPort, &conf) != ESP_OK) {
    return HM01B0_ERR_I2C;
  }
  
  if (i2c_driver_install(args->eI2CPort, conf.mode, 0, 0, 0) != ESP_OK) {
    return HM01B0_ERR_I2C;
  }
  
  // Configure data pins as inputs
  gpio_config_t io_conf = {};
  io_conf.intr_type = GPIO_INTR_DISABLE;
  io_conf.mode = GPIO_MODE_INPUT;
  io_conf.pin_bit_mask = (1ULL << args->ui8PinD0) | 
                         (1ULL << args->ui8PinD1) |
                         (1ULL << args->ui8PinD2) |
                         (1ULL << args->ui8PinD3) |
                         (1ULL << args->ui8PinD4) |
                         (1ULL << args->ui8PinD5) |
                         (1ULL << args->ui8PinD6) |
                         (1ULL << args->ui8PinD7) |
                         (1ULL << args->ui8PinVSYNC) |
                         (1ULL << args->ui8PinHSYNC) |
                         (1ULL << args->ui8PinPCLK);
  
  if (gpio_config(&io_conf) != ESP_OK) {
    return HM01B0_ERR_INIT;
  }
  
  // Configure trigger pin as output
  gpio_set_direction(args->ui8PinTrig, GPIO_MODE_OUTPUT);
  gpio_set_level(args->ui8PinTrig, 0);
  
  // Configure interrupt pin (optional)
  gpio_set_direction(args->ui8PinInt, GPIO_MODE_INPUT);
  
  return retval;
}

/**
 * @brief Write to HM01B0 registers via I2C
 */
hm01b0_status_e hm01b0_platform_esp32s3_write(hm01b0_cfg_t* psCfg, uint16_t ui16Reg, uint8_t *pui8Value, uint32_t ui32NumBytes, void* arg) {
  hm01b0_status_e retval = HM01B0_ERR_OK;
  hm01b0_platform_esp32s3_arg_t* args = (hm01b0_platform_esp32s3_arg_t*)(arg);
  
  // Prepare I2C write buffer: [register_high, register_low, data...]
  uint8_t write_buffer[ui32NumBytes + 2];
  write_buffer[0] = (ui16Reg >> 8) & 0xFF;  // High byte of register address
  write_buffer[1] = ui16Reg & 0xFF;         // Low byte of register address
  memcpy(&write_buffer[2], pui8Value, ui32NumBytes);
  
  i2c_master_write_to_device(args->eI2CPort, args->ui16SlvAddr, write_buffer, ui32NumBytes + 2, pdMS_TO_TICKS(100));
  
  return retval;
}

/**
 * @brief Read from HM01B0 registers via I2C
 */
hm01b0_status_e hm01b0_platform_esp32s3_read(hm01b0_cfg_t* psCfg, uint16_t ui16Reg, uint8_t *pui8Value, uint32_t ui32NumBytes, void* arg) {
  hm01b0_status_e retval = HM01B0_ERR_OK;
  hm01b0_platform_esp32s3_arg_t* args = (hm01b0_platform_esp32s3_arg_t*)(arg);
  
  // Prepare register address buffer
  uint8_t reg_addr[2];
  reg_addr[0] = (ui16Reg >> 8) & 0xFF;  // High byte
  reg_addr[1] = ui16Reg & 0xFF;         // Low byte
  
  // Write register address then read data
  i2c_master_write_read_device(args->eI2CPort, args->ui16SlvAddr, reg_addr, 2, pui8Value, ui32NumBytes, pdMS_TO_TICKS(100));
  
  return retval;
}

/**
 * @brief Enable/Disable MCLK using LEDC PWM
 * 
 * The ESP32-S3 uses LEDC (LED Control) to generate PWM signals. We use this
 * to generate the 12 MHz master clock signal for the camera.
 */
hm01b0_status_e hm01b0_platform_esp32s3_mclk(hm01b0_cfg_t* psCfg, bool enable, void* arg) {
  hm01b0_status_e retval = HM01B0_ERR_OK;
  hm01b0_platform_esp32s3_arg_t* args = (hm01b0_platform_esp32s3_arg_t*)(arg);
  
  if (enable) {
    if (!mclk_initialized) {
      // Configure LEDC timer
      ledc_timer_config_t timer_conf = {
        .speed_mode      = HM01B0_LEDC_MODE,
        .timer_num       = HM01B0_LEDC_TIMER,
        .bit_num         = 8,  // 8-bit resolution
        .freq_hz         = HM01B0_MCLK_FREQ,  // 12 MHz
        .clk_src         = LEDC_AUTO_CLK,
      };
      
      if (ledc_timer_config(&timer_conf) != ESP_OK) {
        return HM01B0_ERR_MCLK;
      }
      
      // Configure LEDC channel
      ledc_channel_config_t channel_conf = {
        .speed_mode      = HM01B0_LEDC_MODE,
        .channel         = HM01B0_LEDC_CHANNEL,
        .timer_sel       = HM01B0_LEDC_TIMER,
        .intr_type       = LEDC_INTR_DISABLE,
        .gpio_num        = args->ui8PinMCLK,
        .duty            = 128,  // 50% duty cycle
        .hpoint          = 0,
      };
      
      if (ledc_channel_config(&channel_conf) != ESP_OK) {
        return HM01B0_ERR_MCLK;
      }
      
      mclk_initialized = true;
    }
  } else {
    if (mclk_initialized) {
      // Stop the LEDC channel and reset
      ledc_stop(HM01B0_LEDC_MODE, HM01B0_LEDC_CHANNEL, 0);
      gpio_set_direction(args->ui8PinMCLK, GPIO_MODE_DISABLE);
      mclk_initialized = false;
    }
  }
  
  return retval;
}

/**
 * @brief Enable/Disable trigger pin
 */
hm01b0_status_e hm01b0_platform_esp32s3_trig(hm01b0_cfg_t* psCfg, bool enable, void* arg) {
  hm01b0_status_e retval = HM01B0_ERR_OK;
  hm01b0_platform_esp32s3_arg_t* args = (hm01b0_platform_esp32s3_arg_t*)(arg);
  
  gpio_set_level(args->ui8PinTrig, enable ? 1 : 0);
  
  return retval;
}

/**
 * @brief Deinitialize ESP32-S3 platform
 */
hm01b0_status_e hm01b0_platform_esp32s3_deinit(hm01b0_cfg_t* psCfg, void* arg) {
  hm01b0_status_e retval = HM01B0_ERR_OK;
  hm01b0_platform_esp32s3_arg_t* args = (hm01b0_platform_esp32s3_arg_t*)(arg);
  
  // Disable MCLK if still running
  if (mclk_initialized) {
    ledc_stop(HM01B0_LEDC_MODE, HM01B0_LEDC_CHANNEL, 0);
    gpio_set_direction(args->ui8PinMCLK, GPIO_MODE_DISABLE);
    mclk_initialized = false;
  }
  
  // Disable I2C driver
  i2c_driver_delete(args->eI2CPort);
  
  // Reset GPIO pins
  gpio_reset_pin(args->ui8PinSCL);
  gpio_reset_pin(args->ui8PinSDA);
  gpio_reset_pin(args->ui8PinTrig);
  
  return retval;
}

/**
 * @brief Read all 8 data lines and return as a byte
 * 
 * This function reads GPIO pins D0-D7 and combines them into a single byte.
 * Called when PCLK is high and HSYNC indicates valid data.
 */
uint8_t read_camera_byte(void) {
  hm01b0_platform_esp32s3_arg_t* args = &hm01b0_platform_esp32s3_args;
  uint8_t byte_val = 0;
  
  byte_val |= (gpio_get_level(args->ui8PinD0) & 1) << 0;
  byte_val |= (gpio_get_level(args->ui8PinD1) & 1) << 1;
  byte_val |= (gpio_get_level(args->ui8PinD2) & 1) << 2;
  byte_val |= (gpio_get_level(args->ui8PinD3) & 1) << 3;
  byte_val |= (gpio_get_level(args->ui8PinD4) & 1) << 4;
  byte_val |= (gpio_get_level(args->ui8PinD5) & 1) << 5;
  byte_val |= (gpio_get_level(args->ui8PinD6) & 1) << 6;
  byte_val |= (gpio_get_level(args->ui8PinD7) & 1) << 7;
  
  return byte_val;
}

/**
 * @brief GPIO interrupt handler (optional, for future enhancement)
 */
void gpio_isr_handler(void* arg) {
  // This can be used for VSYNC interrupts or other GPIO-triggered events
  // Currently not implemented
}

#endif // ARDUINO_ARCH_ESP32 || ARDUINO_ESP32_S3
