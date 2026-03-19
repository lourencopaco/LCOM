#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>

#define MSK_END -1

uint8_t clear(uint8_t msk, int pos);

uint8_t set(uint8_t msk, int pos);

bool is_set(uint8_t msk, int pos);

uint8_t lsb(uint16_t wide_msk);

uint8_t msb(uint16_t wide_msk);

uint8_t mask(int pos, ...);
