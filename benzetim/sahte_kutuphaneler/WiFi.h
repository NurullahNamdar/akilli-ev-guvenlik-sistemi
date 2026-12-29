#pragma once
#include "Arduino.h"
#define WL_CONNECTED 3
#define WIFI_STA 1
struct WiFiClient {};
struct WiFiC {
  int status();
  void mode(int);
  void setAutoReconnect(bool);
  void begin(const char*, const char*);
};
extern WiFiC WiFi;
