#pragma once
#include <stdint.h>
#include <stdbool.h>

bool cam_init();
bool cam_capture_frame(uint8_t **out_buf);
