#pragma once
#include "Arduino.h"
class Servo {
 public:
  uint8_t attach(int) { return 0; }
  void write(int) {}
  void detach() {}
  bool attached() { return false; }
};
