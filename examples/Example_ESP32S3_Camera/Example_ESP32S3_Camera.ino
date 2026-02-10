/*
  HM01B0 Camera Example for ESP32-S3
  
  This example demonstrates how to:
  1. Initialize the HM01B0 camera on ESP32-S3
  2. Capture frames
  3. Access pixel data
  4. Perform auto-exposure calibration
  5. Enable test patterns
  
  Camera connections (adjust pins in hm01b0_platform_esp32s3.h if different):
  - D0-D7: GPIO 2, 4, 5, 18-22 (8-bit parallel data)
  - VSYNC: GPIO 7
  - HSYNC: GPIO 8
  - PCLK: GPIO 6
  - MCLK: GPIO 0 (12 MHz)
  - SCL: GPIO 10
  - SDA: GPIO 9
  - TRIG: GPIO 3
*/

#include "hm01b0_arduino.h"

// Global camera object
HM01B0 camera(hm01b0_cfg);

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n========================================");
  Serial.println("HM01B0 Camera Driver - ESP32-S3 Example");
  Serial.println("========================================\n");
  
  // Initialize camera
  Serial.println("Initializing camera...");
  hm01b0_status_e status = camera.begin();
  
  if (status == HM01B0_ERR_OK) {
    Serial.println("✓ Camera initialized successfully");
    Serial.printf("  Frame buffer size: %u bytes (%u x %u pixels)\n", 
                  camera.frameBufferSize, 
                  HM01B0_PIXEL_X_NUM, 
                  HM01B0_PIXEL_Y_NUM);
  } else {
    Serial.printf("✗ Camera initialization failed (error: %d)\n", status);
    return;
  }
  
  // Calibrate auto-exposure
  Serial.println("\nCalibrating auto-exposure...");
  status = camera.calibrateAutoExposure();
  
  if (status == HM01B0_ERR_OK) {
    Serial.println("✓ Auto-exposure calibration complete");
    Serial.printf("  AE Target Mean: %d\n", camera.aecfg.ui8AETargetMean);
    Serial.printf("  AE Min Mean: %d\n", camera.aecfg.ui8AEMinMean);
  } else if (status == HM01B0_ERR_AE_NOT_CONVERGED) {
    Serial.println("⚠ Auto-exposure did not converge (check lighting)");
  } else {
    Serial.printf("✗ Auto-exposure calibration failed (error: %d)\n", status);
  }
  
  // Test mode example (optional)
  Serial.println("\n--- Test Mode (Walking 1s Pattern) ---");
  status = camera.enableTestMode();
  if (status == HM01B0_ERR_OK) {
    Serial.println("Test pattern enabled");
    
    // Capture a frame in test mode
    if (camera.capture() == HM01B0_ERR_OK) {
      uint32_t mismatches = camera.countTestMismatches();
      Serial.printf("Test frame mismatches: %u\n", mismatches);
    }
  }
  
  Serial.println("\n--- Live Camera Stream Starting ---");
  Serial.println("Frame #  | Min | Max | Avg | Status");
  Serial.println("---------|-----|-----|-----|----------");
}

void loop() {
  static uint32_t frame_count = 0;
  static uint32_t last_print = 0;
  
  // Capture a frame
  hm01b0_status_e status = camera.capture();
  
  if (status != HM01B0_ERR_OK) {
    Serial.printf("Capture failed (error: %d)\n", status);
    delay(100);
    return;
  }
  
  frame_count++;
  
  // Every 5 frames, print statistics
  if (frame_count - last_print >= 5) {
    last_print = frame_count;
    
    // Calculate statistics
    uint8_t min_val = 255;
    uint8_t max_val = 0;
    uint32_t sum = 0;
    
    for (size_t i = 0; i < camera.frameBufferSize; i++) {
      uint8_t pixel = camera.frameBuffer[i];
      if (pixel < min_val) min_val = pixel;
      if (pixel > max_val) max_val = pixel;
      sum += pixel;
    }
    
    uint8_t avg_val = sum / camera.frameBufferSize;
    
    // Print statistics
    Serial.printf("%8u | %3u | %3u | %3u | OK\n", 
                  frame_count, min_val, max_val, avg_val);
  }
  
  // Optional: Print first row of pixels (horizontal line)
  if (frame_count == 1) {
    Serial.println("\n--- First Pixel Row (debug) ---");
    for (int x = 0; x < HM01B0_PIXEL_X_NUM; x += 10) {
      Serial.printf("Pixel[%d] = %3d  ", x, camera.frameBuffer[x]);
    }
    Serial.println("\n");
  }
  
  // Control frame rate (5 FPS = 200ms per frame)
  delay(200);
}

/*
  ADDITIONAL FUNCTIONS (uncomment to use)
*/

// Print full frame as text (slow, use only for debugging small images)
/*
void print_frame_as_text() {
  Serial.println("\n--- Frame Data (Brightness Map) ---");
  for (int y = 0; y < HM01B0_PIXEL_Y_NUM; y += 4) {  // Every 4th row
    for (int x = 0; x < HM01B0_PIXEL_X_NUM; x += 4) {  // Every 4th column
      uint8_t pixel = camera.frameBuffer[y * HM01B0_PIXEL_X_NUM + x];
      char intensity = ' ';
      
      if (pixel < 50)       intensity = ' ';
      else if (pixel < 100) intensity = '.';
      else if (pixel < 150) intensity = '*';
      else                  intensity = '#';
      
      Serial.print(intensity);
    }
    Serial.println();
  }
}
*/

// Detect motion between frames (simple frame difference)
/*
uint32_t detect_motion(const uint8_t* prev_frame, const uint8_t* curr_frame, uint16_t threshold) {
  uint32_t diff_pixels = 0;
  
  for (size_t i = 0; i < HM01B0_PIXEL_X_NUM * HM01B0_PIXEL_Y_NUM; i++) {
    int diff = abs((int)curr_frame[i] - (int)prev_frame[i]);
    if (diff > threshold) {
      diff_pixels++;
    }
  }
  
  return diff_pixels;
}
*/

// Find brightest region in frame
/*
void find_brightest_region(uint16_t region_size) {
  uint16_t max_brightness = 0;
  uint16_t max_x = 0, max_y = 0;
  
  for (int y = 0; y < HM01B0_PIXEL_Y_NUM - region_size; y += region_size) {
    for (int x = 0; x < HM01B0_PIXEL_X_NUM - region_size; x += region_size) {
      uint32_t region_sum = 0;
      
      for (int dy = 0; dy < region_size; dy++) {
        for (int dx = 0; dx < region_size; dx++) {
          region_sum += camera.frameBuffer[(y + dy) * HM01B0_PIXEL_X_NUM + (x + dx)];
        }
      }
      
      uint16_t avg = region_sum / (region_size * region_size);
      if (avg > max_brightness) {
        max_brightness = avg;
        max_x = x;
        max_y = y;
      }
    }
  }
  
  Serial.printf("Brightest region at (%u, %u) with brightness %u\n", max_x, max_y, max_brightness);
}
*/
