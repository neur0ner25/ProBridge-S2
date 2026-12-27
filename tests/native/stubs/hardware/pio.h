#pragma once
#include <cstdint>
using PIO = void*;
inline PIO pio1 = nullptr;
unsigned pio_add_program(PIO, const void*);
void pio_sm_put_blocking(PIO, unsigned, uint32_t);
