#pragma once
#include <stdint.h>
#include <stddef.h>
#include <cstring>
using gpio_num_t=int;
using esp_err_t=int;
constexpr int I2C_NUM_0=0,I2C_MODE_MASTER=1,GPIO_PULLUP_ENABLE=1,ESP_OK=0,ESP_ERR_INVALID_STATE=259;
#define pdMS_TO_TICKS(value) (value)
struct i2c_config_t{int mode,sda_io_num,scl_io_num,sda_pullup_en,scl_pullup_en;struct{int clk_speed;}master;};
struct MockI2C{uint8_t status=0x80;uint16_t x=0,y=0;bool installed=false,fail_read=false,fail_ack=false,needs_reset=false,reset_low=false,reset_done=false,expander_present=true;uint8_t pins=0xAD;int output_writes=0;};
inline MockI2C mock_i2c;
inline esp_err_t i2c_param_config(int,const i2c_config_t *config){return config->sda_io_num==8&&config->scl_io_num==9&&config->master.clk_speed==400000?ESP_OK:1;}
inline esp_err_t i2c_driver_install(int,int,int,int,int){const bool old=mock_i2c.installed;mock_i2c.installed=true;return old?ESP_ERR_INVALID_STATE:ESP_OK;}
inline esp_err_t i2c_master_write_read_device(int,uint8_t address,const uint8_t *command,size_t written,uint8_t *out,size_t count,int){
 if(address!=0x5D||written!=2||mock_i2c.fail_read||(mock_i2c.needs_reset&&!mock_i2c.reset_done))return 1;
 const uint16_t reg=(command[0]<<8)|command[1];
 if(reg==0x8140&&count==4){memcpy(out,"911",4);return ESP_OK;}
 if(reg==0x814E&&count==1){out[0]=mock_i2c.status;return ESP_OK;}
 if(reg==0x814F&&count==8){const uint8_t point[]={0,static_cast<uint8_t>(mock_i2c.x),static_cast<uint8_t>(mock_i2c.x>>8),static_cast<uint8_t>(mock_i2c.y),static_cast<uint8_t>(mock_i2c.y>>8),0,0,0};memcpy(out,point,8);return ESP_OK;}
 return 1;
}
inline esp_err_t i2c_master_read_from_device(int,uint8_t address,uint8_t *data,size_t count,int){if(!mock_i2c.expander_present||address!=0x26||count!=1)return 1;*data=mock_i2c.pins;return ESP_OK;}
inline esp_err_t i2c_master_write_to_device(int,uint8_t address,const uint8_t *data,size_t count,int){
 if(mock_i2c.fail_ack)return 1;
 if(count==1&&mock_i2c.expander_present){
  if(address==0x24)return ESP_OK;
  if(address==0x38){mock_i2c.output_writes++;mock_i2c.pins=*data;if(!(*data&2))mock_i2c.reset_low=true;else if(mock_i2c.reset_low)mock_i2c.reset_done=true;return ESP_OK;}
 }
 return count==3&&data[0]==0x81&&data[1]==0x4e&&data[2]==0?ESP_OK:1;
}
