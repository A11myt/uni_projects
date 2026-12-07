// Bar colours for the spectrum, without Arduino dependencies so they can be
// unit-tested on the host (tools/host-check/tests/bar_colors_test.cpp).
// BAR_COLOR_CHANNEL: one colour per channel (left cyan, right orange).
// BAR_COLOR_LEVEL:   colour by row like a VU meter, green at the bottom,
//                    yellow in the middle, red at the top, for both channels.
// Colours are 4 bits per channel (0..15), as used by color444().
#pragma once
#include <stdint.h>

enum BarColorMode { BAR_COLOR_CHANNEL, BAR_COLOR_LEVEL };

struct Rgb4 {
  uint8_t r, g, b;
};

const Rgb4 LEFT_CHANNEL_COLOR = {0, 12, 15};
const Rgb4 RIGHT_CHANNEL_COLOR = {15, 7, 0};

// Colour of one row of a bar. row counts from the bottom (0 = lowest row),
// rows is the matrix height. Red rises from 0 to 15 over the lower half,
// green falls from 15 to 0 over the upper half, so the middle is yellow.
inline Rgb4 levelColor(uint8_t row, uint8_t rows) {
  if (rows < 2) return Rgb4{0, 15, 0};
  if (row >= rows) row = rows - 1;
  const uint16_t top = rows - 1;
  const uint16_t pos = (uint16_t)row * 30 / top;  // 0..30 from bottom to top
  Rgb4 c;
  c.r = pos >= 15 ? 15 : (uint8_t)pos;
  c.g = pos <= 15 ? 15 : (uint8_t)(30 - pos);
  c.b = 0;
  return c;
}

// Colour of one row for the given mode and channel.
inline Rgb4 barRowColor(BarColorMode mode, bool rightChannel, uint8_t row, uint8_t rows) {
  if (mode == BAR_COLOR_LEVEL) return levelColor(row, rows);
  return rightChannel ? RIGHT_CHANNEL_COLOR : LEFT_CHANNEL_COLOR;
}
