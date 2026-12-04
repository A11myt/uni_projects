// Peak-hold marker for one spectrum bar, without Arduino dependencies so it
// can be unit-tested on the host (tools/host-check/tests/peak_hold_test.cpp).
// The marker jumps up with the bar, stays for PEAK_HOLD_FRAMES frames and then
// falls one pixel every PEAK_FALL_FRAMES frames until it meets the bar again.
#pragma once
#include <stdint.h>

const uint8_t PEAK_HOLD_FRAMES = 20;  // 0.5 s at 40 frames per second
const uint8_t PEAK_FALL_FRAMES = 2;   // fall speed: 20 px per second

struct PeakHold {
  uint8_t height;  // marker row counted from the bottom, 0 = no marker
  uint8_t timer;   // frames until the next fall step
};

inline void updatePeak(PeakHold &peak, uint8_t barHeight) {
  if (barHeight >= peak.height) {
    peak.height = barHeight;
    peak.timer = PEAK_HOLD_FRAMES;
    return;
  }
  if (peak.timer > 0) {
    peak.timer--;
    return;
  }
  peak.height--;
  peak.timer = PEAK_FALL_FRAMES - 1;
  if (peak.height < barHeight) peak.height = barHeight;
}
