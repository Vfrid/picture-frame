#pragma once
#include "Arduino.h"
inline std::map<std::string,String> fake_preferences;
class Preferences{
public:
 bool begin(const char*,bool){return true;}
 String getString(const char*k,const char*fallback){auto i=fake_preferences.find(k);return i==fake_preferences.end()?String(fallback):i->second;}
 size_t putString(const char*k,const String&v){fake_preferences[k]=v;return v.length();}
 bool getBool(const char*k,bool fallback){auto i=fake_preferences.find(k);return i==fake_preferences.end()?fallback:i->second=="true";}
 size_t putBool(const char*k,bool v){fake_preferences[k]=v?"true":"false";return 1;}
};
