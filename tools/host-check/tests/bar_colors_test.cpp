// Unit tests for Spektrum_Visualizer/BarColors.h, run by tools/host-check/check.sh.
#include "../../../Spektrum_Visualizer/BarColors.h"
#include "test.h"

static bool same(Rgb4 a, Rgb4 b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

static void testEndsAreGreenAndRed() {
  CHECK(same(levelColor(0, 32), Rgb4{0, 15, 0}));
  CHECK(same(levelColor(31, 32), Rgb4{15, 0, 0}));
}

static void testMiddleIsYellow() {
  const Rgb4 mid = levelColor(16, 32);
  CHECK(mid.r >= 14 && mid.g >= 14 && mid.b == 0);
}

static void testGradientIsMonotonic() {
  Rgb4 prev = levelColor(0, 32);
  for (uint8_t row = 1; row < 32; row++) {
    const Rgb4 c = levelColor(row, 32);
    CHECK(c.r >= prev.r);
    CHECK(c.g <= prev.g);
    CHECK(c.r <= 15 && c.g <= 15 && c.b == 0);
    // Never dark: at least one channel fully on.
    CHECK(c.r == 15 || c.g == 15);
    prev = c;
  }
}

static void testOutOfRangeAndTinyMatrix() {
  CHECK(same(levelColor(200, 32), Rgb4{15, 0, 0}));
  CHECK(same(levelColor(0, 1), Rgb4{0, 15, 0}));
  CHECK(same(levelColor(0, 0), Rgb4{0, 15, 0}));
  CHECK(same(levelColor(1, 2), Rgb4{15, 0, 0}));
}

static void testChannelMode() {
  CHECK(same(barRowColor(BAR_COLOR_CHANNEL, false, 5, 32), LEFT_CHANNEL_COLOR));
  CHECK(same(barRowColor(BAR_COLOR_CHANNEL, true, 31, 32), RIGHT_CHANNEL_COLOR));
  CHECK(same(barRowColor(BAR_COLOR_LEVEL, true, 31, 32), levelColor(31, 32)));
  CHECK(same(barRowColor(BAR_COLOR_LEVEL, false, 0, 32), levelColor(0, 32)));
}

int main() {
  testEndsAreGreenAndRed();
  testMiddleIsYellow();
  testGradientIsMonotonic();
  testOutOfRangeAndTinyMatrix();
  testChannelMode();
  return TEST_RESULT();
}
