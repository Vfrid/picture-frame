#pragma once
#include <stdint.h>
#include <stddef.h>
struct MockSerial {template<class... T> void printf(const char *,T...){} void println(const char *){}};
inline MockSerial Serial;
constexpr int OUTPUT=1,INPUT=0,LOW=0;
inline void pinMode(int,int){}
inline void digitalWrite(int,int){}
inline void delay(unsigned long){}
