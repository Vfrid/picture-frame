#pragma once
#include <Arduino.h>
#include <Wire.h>

// GT911 on the Waveshare ESP32-S3-Touch-LCD-7: SDA8, SCL9.
// Poll its registers; do not repurpose GPIO0/BOOT (an LCD data output).
// Leave the expander's LCD/reset/USB outputs unchanged.
static uint8_t frame_touch_address=0;
static bool frame_touch_down=false;
static bool frame_touch_read(uint16_t reg,uint8_t *out,size_t count)
{
 Wire.beginTransmission(frame_touch_address);
 Wire.write(static_cast<uint8_t>(reg>>8));Wire.write(static_cast<uint8_t>(reg));
 if(Wire.endTransmission(false)!=0)return false;
 if(Wire.requestFrom(frame_touch_address,count)!=count)return false;
 for(size_t i=0;i<count;++i)out[i]=Wire.read();
 return true;
}
static bool frame_touch_begin()
{
 if(!Wire.begin(8,9,400000))return false;
 Wire.setTimeOut(30);
 const uint8_t addresses[]={0x5D,0x14};
 for(uint8_t address:addresses){
  frame_touch_address=address;uint8_t product[4]={};
  if(frame_touch_read(0x8140,product,4)&&product[0]=='9'&&product[1]=='1'&&product[2]=='1'){
   Serial.printf("GT911 touch ready at 0x%02X\n",address);return true;
  }
 }
 frame_touch_address=0;
 Serial.println("GT911 touch not detected. Check touch version and touch ribbon. Photo mode is available.");
 return false;
}
// Return a single press edge. A held finger cannot repeatedly toggle a task.
static bool frame_touch_poll(int &x,int &y)
{
 if(!frame_touch_address)return false;
 uint8_t status=0;
 if(!frame_touch_read(0x814E,&status,1)||!(status&0x80))return false;
 const uint8_t count=status&15;uint8_t point[8]={};
 const bool valid=count==1&&frame_touch_read(0x814F,point,8);
 Wire.beginTransmission(frame_touch_address);Wire.write(0x81);Wire.write(0x4E);Wire.write(0);Wire.endTransmission();
 if(count==0){frame_touch_down=false;return false;}
 if(!valid){frame_touch_down=true;return false;}
 const bool edge=!frame_touch_down;frame_touch_down=true;
 x=point[1]|(point[2]<<8);y=point[3]|(point[4]<<8);
 return edge&&x>=0&&x<800&&y>=0&&y<480;
}
