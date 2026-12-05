// Automatic gain for the spectrum bars, without Arduino dependencies so it can
// be unit-tested on the host (tools/host-check/tests/auto_gain_test.cpp).
// It tracks the loudest band level: a louder frame raises the full-scale value
// at once (no clipped bars), quieter frames let it decay slowly, so quiet music
// still fills the matrix after a few seconds. AUTO_GAIN_MIN keeps silence or
// ADC noise from being blown up to full-height bars.
#pragma once
#include <stdint.h>

const uint16_t AUTO_GAIN_MIN = 400;       // smallest full-scale value (noise floor)
const uint16_t AUTO_GAIN_MAX = 4095;      // ESP32 12-bit ADC
const uint8_t AUTO_GAIN_DECAY_SHIFT = 7;  // decay 1/128 per frame: halves in ~2.2 s at 40 fps

struct AutoGain {
  uint16_t fullScale;  // level that fills a bar to the top
};

inline void resetAutoGain(AutoGain &gain) { gain.fullScale = AUTO_GAIN_MIN; }

// Call once per frame with the loudest level of all bands.
inline void updateAutoGain(AutoGain &gain, uint16_t frameMax) {
  if (frameMax > AUTO_GAIN_MAX) frameMax = AUTO_GAIN_MAX;
  if (frameMax >= gain.fullScale) {
    gain.fullScale = frameMax;
  } else {
    uint16_t decay = gain.fullScale >> AUTO_GAIN_DECAY_SHIFT;
    if (decay == 0) decay = 1;
    gain.fullScale -= decay;
    if (gain.fullScale < frameMax) gain.fullScale = frameMax;
  }
  if (gain.fullScale < AUTO_GAIN_MIN) gain.fullScale = AUTO_GAIN_MIN;
}

// Bar height in pixels for a level, 0..maxHeight. Levels above fullScale are
// clipped. fullScale 0 is treated as 1 to avoid a division by zero.
inline uint8_t levelToHeight(uint16_t level, uint16_t fullScale, uint8_t maxHeight) {
  if (fullScale == 0) fullScale = 1;
  if (level >= fullScale) return maxHeight;
  return static_cast<uint8_t>(static_cast<uint32_t>(level) * maxHeight / fullScale);
}
