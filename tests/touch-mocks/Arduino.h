#pragma once
#include <stdint.h>
#include <stddef.h>
struct MockSerial {template<class... T> void printf(const char *,T...){} void println(const char *){}};
inline MockSerial Serial;
