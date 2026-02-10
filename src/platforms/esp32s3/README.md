# ESP32-S3 HM01B0 Camera Driver

## Overview

This is an ESP32-S3 platform driver for the HM01B0 ultra-low power microimage sensor. The driver provides hardware abstraction for:

- **I2C Interface**: Camera register read/write operations
- **8-bit Parallel Data Interface**: Camera data output (D0-D7)
- **Synchronization Signals**: VSYNC, HSYNC, PCLK
- **Control Signals**: Trigger, Interrupt, MCLK (Master Clock)
- **MCLK Generation**: 12 MHz PWM clock using LEDC timer

## Hardware Connections

### Default Pin Configuration

| Signal | ESP32-S3 GPIO | Purpose |
|--------|---------------|---------|
| D0 | GPIO2 | Data bit 0 |
| D1 | GPIO4 | Data bit 1 |
| D2 | GPIO5 | Data bit 2 |
| D3 | GPIO18 | Data bit 3 |
| D4 | GPIO19 | Data bit 4 |
| D5 | GPIO20 | Data bit 5 |
| D6 | GPIO21 | Data bit 6 |
| D7 | GPIO22 | Data bit 7 |
| VSYNC | GPIO7 | Vertical sync (frame start) |
| HSYNC | GPIO8 | Horizontal sync (line start) |
| PCLK | GPIO6 | Pixel clock (data valid) |
| TRIG | GPIO3 | Trigger/strobe output |
| INT | GPIO1 | Interrupt input (optional) |
| MCLK | GPIO0 | Master clock output (12 MHz) |
| SCL | GPIO10 | I2C clock |
| SDA | GPIO9 | I2C data |

### Customizing Pins

To use different GPIO pins, edit the pin definitions in `hm01b0_platform_esp32s3.h`:

```c
#define HM01B0_PIN_D0           GPIO_NUM_2
#define HM01B0_PIN_D1           GPIO_NUM_4
// ... etc
```

Ensure you choose pins that:
1. Support the required functionality (input/output, I2C, PWM)
2. Are not used by other peripherals
3. Don't conflict with USB-JTAG or other system pins

## How It Works

### Architecture

The driver uses a modular interface pattern:

```
HM01B0 (Arduino C++ class)
    ↓
hm01b0_core (C functions) - Camera register operations
    ↓
hm01b0_platform_esp32s3 (Platform abstraction)
    ├── I2C: Register read/write
    ├── GPIO: Data/sync line reading
    ├── LEDC PWM: MCLK generation
    └── Timer: Synchronization
```

### Key Components

#### 1. **I2C Interface**
- Uses ESP32-S3's built-in I2C controller
- Clock: 100 kHz (configurable via `HM01B0_I2C_CLOCK_FREQ`)
- Transfers camera register addresses (2 bytes) and data

#### 2. **Data Capture (8-bit Parallel)**
- 8 GPIO pins read pixel data (one byte per pixel clock)
- `read_camera_byte()` samples all 8 pins simultaneously
- Data synchronized with PCLK and HSYNC signals

#### 3. **Master Clock (MCLK) Generation**
- Uses LEDC PWM timer at 12 MHz
- 50% duty cycle square wave
- Can be enabled/disabled via `hm01b0_platform_esp32s3_mclk()`

#### 4. **Synchronization**
- VSYNC: Frame start indicator
- HSYNC: Line start indicator
- PCLK: Pixel clock - data is valid on rising edge

## Usage Example

```cpp
#include "hm01b0_arduino.h"

// Global camera object
HM01B0 camera(hm01b0_cfg);

void setup() {
  Serial.begin(115200);
  
  // Initialize camera
  if (camera.begin() == HM01B0_ERR_OK) {
    Serial.println("Camera initialized!");
  } else {
    Serial.println("Camera init failed");
    return;
  }
  
  // Calibrate auto-exposure
  camera.calibrateAutoExposure();
}

void loop() {
  // Capture a frame
  if (camera.capture() == HM01B0_ERR_OK) {
    // Frame data is now in camera.frameBuffer
    // Access pixel at (x,y): camera.frameBuffer[y * HM01B0_PIXEL_X_NUM + x]
    
    // Example: Print first pixel value
    Serial.printf("First pixel: %d\n", camera.frameBuffer[0]);
  }
  
  delay(1000);
}
```

## Performance Considerations

### Camera Frame Rate
- Default: 5 FPS at QVGA (324x244)
- Limited by:
  - I2C register access (~100 kHz)
  - GPIO data line reading (bit-banging)
  - Frame buffer size (~79 KB)

### ESP32-S3 Optimization Tips

1. **Increase I2C Clock**: Change `HM01B0_I2C_CLOCK_FREQ` to higher value (up to 400 kHz)
2. **Use PSRAM**: Store multiple frames in external PSRAM
3. **DMA Transfers**: Consider using I2S or SPI with DMA for higher speed
4. **Core Allocation**: Run capture in dedicated FreeRTOS task on Core 1

### Future Enhancements

- [ ] I2S interface for faster parallel data capture
- [ ] DMA support for zero-copy transfers
- [ ] JPEG compression support
- [ ] WiFi streaming via RTMP/HLS
- [ ] VSYNC interrupt handling

## Troubleshooting

### Camera Not Detected
- Check I2C connections and pull-ups (4.7k to 3.3V)
- Verify GPIO pins are correctly configured
- Monitor I2C bus with logic analyzer

### No Image Data
- Verify MCLK is generating 12 MHz signal
- Check PCLK timing with oscilloscope
- Ensure HSYNC/VSYNC are functioning

### Poor Image Quality
- Calibrate auto-exposure: `camera.calibrateAutoExposure()`
- Check lighting conditions
- Verify camera lens is not obstructed

### Crashes/Freezes
- Check stack size of capture task
- Monitor heap usage (frame buffer is ~79 KB)
- Disable debug output during capture

## ESP32-S3 Specific Notes

### Power Management
- Camera requires steady 3.3V supply (consider LDO regulator)
- Add bulk capacitor (10µF) near camera power pins
- ESP32-S3 can supply ~500 mA on 3.3V rail

### GPIO Limitations
- Pins 26-31 are not available (used internally)
- USB-JTAG uses GPIO 19-20 (if enabled in menuconfig)
- GPIOs 35-37 are input-only (suitable for interrupt pins)

### CPU Performance
- ESP32-S3 @ 240 MHz can handle ~6 FPS QVGA capture
- For higher frame rates, use I2S + DMA

## File Structure

```
platforms/esp32s3/
├── include/
│   └── hm01b0_platform_esp32s3.h   # Header with type definitions
└── src/
    └── hm01b0_platform_esp32s3.c   # Implementation
```

## License

SparkFun Electronics MIT License - See file headers for details

## References

- [HM01B0 Datasheet](https://github.com/sparkfun/HM01B0-Documentation)
- [ESP32-S3 Technical Reference Manual](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/)
- [Arduino-ESP32 GitHub](https://github.com/espressif/arduino-esp32)
