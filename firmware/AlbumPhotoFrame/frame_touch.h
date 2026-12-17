#pragma once
#include <Arduino.h>
#include <driver/i2c.h>

// GT911 on the Waveshare ESP32-S3-Touch-LCD-7: SDA8, SCL9.
// Poll its registers; do not repurpose GPIO0/BOOT (an LCD data output).
// Preserve the expander's LCD/backlight/USB output levels during touch reset.
// Match the legacy ESP-IDF I2C driver used by the working display library.
// Arduino Wire uses driver_ng on newer cores; linking it here aborts before setup.
static uint8_t frame_touch_address=0;
static bool frame_touch_down=false;
static bool frame_touch_probe()
{
 const uint8_t addresses[]={0x5D,0x14};
 for(uint8_t address:addresses){
  frame_touch_address=address;uint8_t product[4]={};
  const uint8_t command[]={0x81,0x40};
  if(i2c_master_write_read_device(I2C_NUM_0,address,command,sizeof(command),product,sizeof(product),pdMS_TO_TICKS(30))==ESP_OK){
   Serial.printf("Touch product ID at 0x%02X: %02X %02X %02X %02X\n",address,product[0],product[1],product[2],product[3]);
   if(product[0]=='9'&&product[1]=='1'&&product[2]=='1'){
    Serial.printf("GT911 touch ready at 0x%02X\n",address);return true;
   }
  }
 }
 frame_touch_address=0;return false;
}
static bool frame_touch_reset_controller()
{
 // CH422G registers are separate I2C addresses. Read the existing pin levels
 // before enabling outputs; never overwrite the LCD/USB state with a guessed mask.
 uint8_t pins=0;
 if(i2c_master_read_from_device(I2C_NUM_0,0x26,&pins,1,pdMS_TO_TICKS(30))!=ESP_OK){
  Serial.println("Touch recovery: could not read CH422G; output levels left unchanged.");return false;
 }
 const uint8_t released=pins|0x02,enabled=0x01,asserted=released&~0x02;
 if(i2c_master_write_to_device(I2C_NUM_0,0x38,&released,1,pdMS_TO_TICKS(30))!=ESP_OK)return false;
 if(i2c_master_write_to_device(I2C_NUM_0,0x24,&enabled,1,pdMS_TO_TICKS(30))!=ESP_OK)return false;
 Serial.println("Touch recovery: resetting GT911 through CH422G EXIO1.");
 // Waveshare's sequence: INT/GPIO4 low during the reset selects address 0x5D.
 pinMode(4,OUTPUT);digitalWrite(4,LOW);delay(10);
 const esp_err_t low=i2c_master_write_to_device(I2C_NUM_0,0x38,&asserted,1,pdMS_TO_TICKS(30));
 delay(100);
 const esp_err_t high=i2c_master_write_to_device(I2C_NUM_0,0x38,&released,1,pdMS_TO_TICKS(30));
 delay(200);pinMode(4,INPUT);
 return low==ESP_OK&&high==ESP_OK;
}
static bool frame_touch_read(uint16_t reg,uint8_t *out,size_t count)
{
 const uint8_t command[]={static_cast<uint8_t>(reg>>8),static_cast<uint8_t>(reg)};
 return i2c_master_write_read_device(I2C_NUM_0,frame_touch_address,command,sizeof(command),out,count,pdMS_TO_TICKS(30))==ESP_OK;
}
static bool frame_touch_begin()
{
 i2c_config_t config={};
 config.mode=I2C_MODE_MASTER;
 config.sda_io_num=static_cast<gpio_num_t>(8);
 config.scl_io_num=static_cast<gpio_num_t>(9);
 config.sda_pullup_en=GPIO_PULLUP_ENABLE;
 config.scl_pullup_en=GPIO_PULLUP_ENABLE;
 config.master.clk_speed=400000;
 if(i2c_param_config(I2C_NUM_0,&config)!=ESP_OK){Serial.println("Touch I2C configuration failed");return false;}
 const esp_err_t installed=i2c_driver_install(I2C_NUM_0,I2C_MODE_MASTER,0,0,0);
 if(installed!=ESP_OK&&installed!=ESP_ERR_INVALID_STATE){Serial.println("Touch I2C initialization failed");return false;}
 frame_touch_down=false;
 if(frame_touch_probe())return true;
 if(frame_touch_reset_controller()&&frame_touch_probe())return true;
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
 const uint8_t clear_status[]={0x81,0x4E,0};
 if(i2c_master_write_to_device(I2C_NUM_0,frame_touch_address,clear_status,sizeof(clear_status),pdMS_TO_TICKS(30))!=ESP_OK)return false;
 if(count==0){frame_touch_down=false;return false;}
 if(!valid){frame_touch_down=true;return false;}
 const bool edge=!frame_touch_down;frame_touch_down=true;
 x=point[1]|(point[2]<<8);y=point[3]|(point[4]<<8);
 return edge&&x>=0&&x<800&&y>=0&&y<480;
}
