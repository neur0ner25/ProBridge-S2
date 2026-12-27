#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
extern std::array<uint8_t, 2 * 1024 * 1024> mockFlash;
#define XIP_BASE (reinterpret_cast<uintptr_t>(mockFlash.data()))
void flash_range_erase(uint32_t, size_t);
void flash_range_program(uint32_t, const uint8_t*, size_t);
