#pragma once
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdint>
#include <map>
#include <functional>
class String:public std::string{
public:
 using std::string::string;
 String():std::string(){}
 String(const std::string &s):std::string(s){}
};
inline uint32_t mock_now=0;
inline uint32_t millis(){return mock_now;}
inline void delay(uint32_t n){mock_now+=n;}
struct SerialClass{void println(const char*){}};
inline SerialClass Serial;
inline int restart_count=0;
struct ESPClass{uint64_t getEfuseMac(){return 0xAB12;}void restart(){restart_count++;}};
inline ESPClass ESP;
