#pragma once
#include "Arduino.h"
struct EEPROMClass {
  uint8_t read(int) { return 0xFF; }
  void write(int, uint8_t) {}
  void update(int, uint8_t) {}
  template <class T> T &get(int, T &t) { return t; }
  template <class T> const T &put(int, const T &t) { return t; }
};
extern EEPROMClass EEPROM;
