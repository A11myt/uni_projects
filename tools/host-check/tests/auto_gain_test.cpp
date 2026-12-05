// Unit tests for Spektrum_Visualizer/AutoGain.h, run by tools/host-check/check.sh.
#include "../../../Spektrum_Visualizer/AutoGain.h"
#include "test.h"

static void testLevelToHeight() {
  CHECK(levelToHeight(0, 3000, 32) == 0);
  CHECK(levelToHeight(1500, 3000, 32) == 16);
  CHECK(levelToHeight(3000, 3000, 32) == 32);
  CHECK(levelToHeight(4095, 3000, 32) == 32);  // clipped
  CHECK(levelToHeight(4095, 4095, 32) == 32);
  CHECK(levelToHeight(100, 0, 32) == 32);      // no division by zero
}

static void testStartsAtMinimum() {
  AutoGain g;
  resetAutoGain(g);
  CHECK(g.fullScale == AUTO_GAIN_MIN);
}

static void testSilenceStaysAtMinimum() {
  AutoGain g;
  resetAutoGain(g);
  for (int i = 0; i < 1000; i++) updateAutoGain(g, 50);
  CHECK(g.fullScale == AUTO_GAIN_MIN);
  // ADC noise must not reach full height.
  CHECK(levelToHeight(50, g.fullScale, 32) < 8);
}

static void testLoudFrameRaisesAtOnce() {
  AutoGain g;
  resetAutoGain(g);
  updateAutoGain(g, 3500);
  CHECK(g.fullScale == 3500);
  CHECK(levelToHeight(3500, g.fullScale, 32) == 32);
  updateAutoGain(g, 9000);  // above the ADC range
  CHECK(g.fullScale == AUTO_GAIN_MAX);
}

static void testDecaysSlowlyToQuieterMusic() {
  AutoGain g;
  resetAutoGain(g);
  updateAutoGain(g, 4000);
  // One second (40 frames) later the scale has dropped, but not collapsed.
  for (int i = 0; i < 40; i++) updateAutoGain(g, 1000);
  CHECK(g.fullScale < 4000);
  CHECK(g.fullScale > 2500);
  // After a while it settles exactly on the quieter level, never below.
  for (int i = 0; i < 1000; i++) {
    updateAutoGain(g, 1000);
    CHECK(g.fullScale >= 1000);
  }
  CHECK(g.fullScale == 1000);
  CHECK(levelToHeight(1000, g.fullScale, 32) == 32);
}

static void testNeverBelowMinimumAfterLoudPart() {
  AutoGain g;
  resetAutoGain(g);
  updateAutoGain(g, 4095);
  for (int i = 0; i < 5000; i++) updateAutoGain(g, 0);
  CHECK(g.fullScale == AUTO_GAIN_MIN);
}

int main() {
  testLevelToHeight();
  testStartsAtMinimum();
  testSilenceStaysAtMinimum();
  testLoudFrameRaisesAtOnce();
  testDecaysSlowlyToQuieterMusic();
  testNeverBelowMinimumAfterLoudPart();
  return TEST_RESULT();
}
