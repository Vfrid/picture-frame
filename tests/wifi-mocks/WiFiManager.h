#pragma once
#include "WiFi.h"
inline bool submit_success=false,submit_failure=false;
inline String submitted_ssid="NewHome",submitted_password="new-pass";
class WiFiManager{
 std::function<void(WiFiManager*)> callback;
public:
 bool active=false,debug=true;String pre_ssid,pre_password,ap_name,ap_password;
 void setDebugOutput(bool b){debug=b;}void setConnectTimeout(int){}void setSaveConnectTimeout(int){}void setConfigPortalBlocking(bool){}
 void setAPCallback(std::function<void(WiFiManager*)> f){callback=f;}
 void preloadWiFi(String s,String p){pre_ssid=s;pre_password=p;}
 bool startConfigPortal(const char*n,const char*p){active=true;ap_name=n;ap_password=p;if(callback)callback(this);return false;}
 bool autoConnect(const char*n,const char*p){if(pre_ssid.length())WiFi.begin(pre_ssid.c_str(),pre_password.c_str());if(WiFi.status()==WL_CONNECTED)return true;return startConfigPortal(n,p);}
 bool getConfigPortalActive(){return active;}
 bool process(){if(submit_failure){submit_failure=false;WiFi.state=0;WiFi.ssid="Wrong";WiFi.password="wrong";}if(submit_success){submit_success=false;WiFi.ssid=submitted_ssid;WiFi.password=submitted_password;WiFi.state=WL_CONNECTED;active=false;return true;}return false;}
};
