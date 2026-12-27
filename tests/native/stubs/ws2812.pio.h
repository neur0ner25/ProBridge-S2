#pragma once
#include "hardware/pio.h"
inline unsigned ws2812_program;
void ws2812_program_init(PIO, unsigned, unsigned, int, int, bool);
