#pragma once
#include "Arduino.h"
struct TW {
  void begin(int, int);
};
extern TW Wire;
