#pragma once
#include "Arduino.h"
struct LedControl {
  LedControl(int, int, int, int) {}
  void shutdown(int, bool) {}
  void setIntensity(int, int) {}
  void clearDisplay(int) {}
  void setLed(int, int, int, bool) {}
};
