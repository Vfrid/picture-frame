#pragma once
#include "Arduino.h"
#define WL_CONNECTED 3
#define WIFI_AP_STA 3
inline String available_ssid="Home",available_password="home-pass";
inline int wifi_begin_count=0,phone_clients=0;
struct WiFiClass{
 int state=0;String ssid,password;
 int status(){return state;}
 String SSID(){return ssid;}String psk(){return password;}
 void setAutoReconnect(bool){}void persistent(bool){}void mode(int){}
 int softAPgetStationNum(){return phone_clients;}
 void begin(const char*s,const char*p){wifi_begin_count++;ssid=s;password=p;state=(ssid==available_ssid&&password==available_password)?WL_CONNECTED:0;}
};
inline WiFiClass WiFi;
