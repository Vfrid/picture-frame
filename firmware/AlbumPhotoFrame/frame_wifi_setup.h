#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <Preferences.h>
#include "frame_wifi_policy.h"

using FrameWifiScreen = void (*)(const char *network, const char *password);
void frame_wifi_begin(const char *legacy_ssid, const char *legacy_password, FrameWifiScreen screen);
void frame_wifi_process();
bool frame_wifi_portal_active();
