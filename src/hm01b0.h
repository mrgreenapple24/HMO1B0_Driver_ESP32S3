#pragma once
#include <stdint.h>
#include <stdbool.h>

bool hm01b0_init();
bool hm01b0_write_reg(uint8_t reg, uint8_t val);
uint8_t hm01b0_read_reg(uint8_t reg);
