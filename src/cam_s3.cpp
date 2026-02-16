#include "cam_s3.h"
#include <Arduino.h>

// ---------------- Pins ----------------
// The HM01B0 outputs an 8-bit parallel pixel bus:
// D0–D7 = pixel data bits
// PCLK = pixel clock (camera toggles this each pixel)
// HSYNC = line sync (new row)
// VSYNC = frame sync (new frame)
// So each time PCLK ticks, the camera is presenting a new pixel byte on D0–D7.

#define PIN_D0   9
#define PIN_D1   10
#define PIN_D2   11
#define PIN_D3   12
#define PIN_D4   13
#define PIN_D5   14
#define PIN_D6   15
#define PIN_D7   16
#define PIN_PCLK   17
#define PIN_HSYNC  18
#define PIN_VSYNC  8

// Frame Config
#define FRAME_W 160
#define FRAME_H 120
#define FRAME_SIZE (FRAME_W * FRAME_H)

static uint8_t *frame_buf = nullptr; // this is where the captured image will be stored

// These headers expose the ESP32-S3 internal hardware registers
extern "C" {
  #include "soc/lcd_cam_struct.h"
  #include "soc/lcd_cam_reg.h"
  #include "soc/gpio_sig_map.h"
  #include "driver/periph_ctrl.h"
  #include "esp_heap_caps.h"
  #include "rom/lldesc.h"
  #include "soc/soc.h"
}

// DMA descriptors tell hardware:
// where the buffer is
// how many bytes to write
// what comes next (linked list)
static lldesc_t dma_desc;

static void cam_gpio_matrix_setup() {
  pinMode(PIN_D0, INPUT);
  pinMode(PIN_D1, INPUT);
  pinMode(PIN_D2, INPUT);
  pinMode(PIN_D3, INPUT);
  pinMode(PIN_D4, INPUT);
  pinMode(PIN_D5, INPUT);
  pinMode(PIN_D6, INPUT);
  pinMode(PIN_D7, INPUT);

  pinMode(PIN_PCLK, INPUT);
  pinMode(PIN_HSYNC, INPUT);
  pinMode(PIN_VSYNC, INPUT);

  // Route GPIO -> camera peripheral signals
  gpio_matrix_in(PIN_D0, CAM_DATA_IN0_IDX, false);
  gpio_matrix_in(PIN_D1, CAM_DATA_IN1_IDX, false);
  gpio_matrix_in(PIN_D2, CAM_DATA_IN2_IDX, false);
  gpio_matrix_in(PIN_D3, CAM_DATA_IN3_IDX, false);
  gpio_matrix_in(PIN_D4, CAM_DATA_IN4_IDX, false);
  gpio_matrix_in(PIN_D5, CAM_DATA_IN5_IDX, false);
  gpio_matrix_in(PIN_D6, CAM_DATA_IN6_IDX, false);
  gpio_matrix_in(PIN_D7, CAM_DATA_IN7_IDX, false);

  gpio_matrix_in(PIN_PCLK, CAM_PCLK_IDX, false);
  gpio_matrix_in(PIN_HSYNC, CAM_H_ENABLE_IDX, false);
  gpio_matrix_in(PIN_VSYNC, CAM_V_SYNC_IDX, false);
}

static void cam_dma_setup() {
  frame_buf = (uint8_t*)heap_caps_malloc(FRAME_SIZE, MALLOC_CAP_DMA);

  if (!frame_buf) {
    Serial.println("[cam] DMA buffer alloc failed");
    while (1);
  }

  memset(frame_buf, 0, FRAME_SIZE);

  dma_desc.length = FRAME_SIZE;
  dma_desc.size = FRAME_SIZE;
  dma_desc.owner = 1;
  dma_desc.sosf = 1;
  dma_desc.buf = frame_buf;
  dma_desc.eof = 1;
  dma_desc.qe.stqe_next = nullptr;
}

static void cam_hw_setup() {
  // Enable peripheral clock
  periph_module_enable(PERIPH_LCD_CAM_MODULE);

  // Reset LCD_CAM
  lcd_cam_dev.cam_ctrl.val = 0;
  lcd_cam_dev.cam_ctrl1.val = 0;
  lcd_cam_dev.cam_rgb_yuv.val = 0;

  // Camera enable
  lcd_cam_dev.cam_ctrl.cam_en = 1;

  // 8-bit mode
  lcd_cam_dev.cam_ctrl1.cam_2byte_en = 0;

  // Capture mode using HSYNC/VSYNC
  lcd_cam_dev.cam_ctrl1.cam_vsync_filter_thres = 0;
  lcd_cam_dev.cam_ctrl1.cam_hsync_filter_thres = 0;

  // DMA enable
  lcd_cam_dev.cam_dma_ctrl.cam_dma_en = 1;

  // Clear interrupts
  lcd_cam_dev.cam_int_clr.val = 0xFFFFFFFF;

  // Enable interrupt flags we care about
  lcd_cam_dev.cam_int_ena.val = 0;
  lcd_cam_dev.cam_int_ena.cam_dma_finish_int_ena = 1;
}

// ---------------- Public API ----------------
bool cam_init() {
  cam_gpio_matrix_setup();
  cam_dma_setup();
  cam_hw_setup();

  Serial.println("[cam] init OK");
  return true;
}

bool cam_capture_frame(uint8_t **out_buf) {
  if (!frame_buf) return false;

  // Reset / clear
  lcd_cam_dev.cam_int_clr.val = 0xFFFFFFFF;

  // Link DMA descriptor
  lcd_cam_dev.cam_dma_addr.val = (uint32_t)&dma_desc;

  // Start capture
  lcd_cam_dev.cam_ctrl.cam_start = 1;

  // Wait for DMA finish
  uint32_t start = millis();
  while (millis() - start < 2000) {
    if (lcd_cam_dev.cam_int_st.cam_dma_finish_int_st) {
      lcd_cam_dev.cam_int_clr.cam_dma_finish_int_clr = 1;
      *out_buf = frame_buf;
      return true;
    }
  }

  Serial.println("[cam] capture timeout");
  return false;
}
