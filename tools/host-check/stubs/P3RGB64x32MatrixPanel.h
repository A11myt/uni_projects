#pragma once
#include "Arduino.h"
struct P3RGB64x32MatrixPanel {
  P3RGB64x32MatrixPanel(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t,
                        uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) {}
  void begin() {}
  void setTextSize(uint8_t) {}
  void fillScreen(uint16_t) {}
  void fillRect(int16_t, int16_t, int16_t, int16_t, uint16_t) {}
  uint16_t color444(uint8_t, uint8_t, uint8_t) { return 0; }
};
