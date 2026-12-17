#pragma once
#include <stdint.h>
#include <stddef.h>
#include <vector>
struct MockWire {
 uint8_t address=0,status=0x80;uint16_t reg=0,x=0,y=0;size_t cursor=0;std::vector<uint8_t> written,reply;
 bool begin(int,int,int){return true;}void setTimeOut(int){}
 void beginTransmission(uint8_t value){address=value;written.clear();}
 void write(uint8_t value){written.push_back(value);}
 int endTransmission(bool=true){if(written.size()>=2)reg=(written[0]<<8)|written[1];return address==0x5D?0:4;}
 size_t requestFrom(uint8_t,size_t count){
  cursor=0;reply.clear();
  if(reg==0x8140)reply={'9','1','1',0};
  else if(reg==0x814E)reply={status};
  else if(reg==0x814F)reply={0,static_cast<uint8_t>(x),static_cast<uint8_t>(x>>8),static_cast<uint8_t>(y),static_cast<uint8_t>(y>>8),0,0,0};
  return reply.size()==count?count:0;
 }
 int read(){return reply[cursor++];}
};
inline MockWire Wire;
