#pragma once
#include <cstdint>
inline uint32_t esp_random(){static uint32_t state=0x12345678;state=state*1664525+1013904223;return state;}
