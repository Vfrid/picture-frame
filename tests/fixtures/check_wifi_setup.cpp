#include "Arduino.h"
#include "Preferences.h"
#include "WiFiManager.h"
#include "frame_wifi_setup.cpp"
#include "frame_setup_screen.h"
#include <cassert>
#include <vector>
static int screen_calls=0;
static void screen(const char*n,const char*p){screen_calls++;assert(strlen(n)>10);assert(strlen(p)==16);}
int main(int argc,char**argv){
 assert(argc==2);const std::string scenario=argv[1];
 if(scenario=="migration"){
  frame_wifi_begin("Home","home-pass",screen);assert(WiFi.status()==WL_CONNECTED);assert(!frame_wifi_portal_active());assert(fake_preferences["ssid"]=="Home");assert(fake_preferences["pass"]=="home-pass");assert(!manager.debug);assert(screen_calls==0);
 }else if(scenario=="saved-wins"){
  fake_preferences["ssid"]="Home";fake_preferences["pass"]="home-pass";frame_wifi_begin("Old","old-pass",screen);assert(manager.pre_ssid=="Home");assert(WiFi.status()==WL_CONNECTED);
 }else if(scenario=="new-network"){
  frame_wifi_begin("Unavailable","old-pass",screen);assert(frame_wifi_portal_active());assert(screen_calls==1);assert(manager.ap_password.length()==16);
  submit_success=true;frame_wifi_process();assert(fake_preferences["ssid"]=="NewHome");assert(fake_preferences["pass"]=="new-pass");assert(restart_count==1);
 }else if(scenario=="bad-password"){
  fake_preferences["ssid"]="Unavailable";fake_preferences["pass"]="known-good";frame_wifi_begin("Home","home-pass",screen);submit_failure=true;frame_wifi_process();assert(frame_wifi_portal_active());assert(fake_preferences["ssid"]=="Unavailable");assert(fake_preferences["pass"]=="known-good");assert(restart_count==0);
 }else if(scenario=="double-reset"){
  fake_preferences["quickboot"]="true";frame_wifi_begin("Home","home-pass",screen);assert(frame_wifi_portal_active());assert(wifi_begin_count==0);assert(fake_preferences["quickboot"]=="false");mock_now+=60000;frame_wifi_process();assert(wifi_begin_count==0);
 }else if(scenario=="outage"){
  frame_wifi_begin("Home","home-pass",screen);WiFi.state=0;frame_wifi_process();mock_now+=89999;frame_wifi_process();assert(!frame_wifi_portal_active());mock_now++;frame_wifi_process();assert(frame_wifi_portal_active());
  mock_now+=30000;frame_wifi_process();frame_wifi_process();assert(WiFi.status()==WL_CONNECTED);assert(restart_count==1);
 }else if(scenario=="phone-not-interrupted"){
  fake_preferences["ssid"]="Unavailable";fake_preferences["pass"]="pass";frame_wifi_begin("","",screen);phone_clients=1;const int calls=wifi_begin_count;mock_now+=31000;frame_wifi_process();assert(wifi_begin_count==calls);
 }else if(scenario=="no-config"){
  frame_wifi_begin("YOUR_WIFI_NAME","YOUR_WIFI_PASSWORD",screen);assert(manager.pre_ssid.empty());assert(frame_wifi_portal_active());assert(fake_preferences["quickboot"]=="false");
 }else if(scenario=="screen"){
  const size_t count=800*480;std::vector<uint16_t> pixels(count+2,0);pixels[0]=0xABCD;pixels[count+1]=0xDCBA;
  frame_draw_setup_screen(pixels.data()+1,"FRAMESETUP-AB12","ABCDEFGH23456789");assert(pixels[0]==0xABCD&&pixels[count+1]==0xDCBA);
  for(char c:std::string("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.:/")){const auto*g=frame_setup_glyph(c);bool ink=false;for(int r=0;r<7;r++)ink|=g[r]!=0;assert(ink);}
 }else if(scenario=="timer-wrap"){
  assert(!frame_wifi_open_after_outage(100,0xfffffff0u,false,false));assert(frame_wifi_open_after_outage(100000,0xfffffff0u,false,false));assert(!frame_wifi_open_after_outage(100000,0,true,false));assert(!frame_wifi_open_after_outage(100000,0,false,true));
 }else return 2;
 puts("Wi-Fi setup scenario passed");
}
