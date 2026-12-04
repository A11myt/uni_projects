// Unit tests for Spektrum_Visualizer/PeakHold.h, run by tools/host-check/check.sh.
#include "../../../Spektrum_Visualizer/PeakHold.h"
#include "test.h"

static void testRisesWithBar() {
  PeakHold p = {0, 0};
  updatePeak(p, 10);
  CHECK(p.height == 10);
  updatePeak(p, 20);
  CHECK(p.height == 20);
}

static void testHoldsThenFalls() {
  PeakHold p = {0, 0};
  updatePeak(p, 20);
  for (int i = 0; i < PEAK_HOLD_FRAMES; i++) {
    updatePeak(p, 0);
    CHECK(p.height == 20);
  }
  updatePeak(p, 0);
  CHECK(p.height == 19);
  // Then one pixel every PEAK_FALL_FRAMES frames.
  for (int i = 0; i < PEAK_FALL_FRAMES; i++) updatePeak(p, 0);
  CHECK(p.height == 18);
}

static void testFallsToZeroAndStops() {
  PeakHold p = {0, 0};
  updatePeak(p, 32);
  for (int i = 0; i < 1000; i++) updatePeak(p, 0);
  CHECK(p.height == 0);
}

static void testNeverBelowBar() {
  PeakHold p = {0, 0};
  updatePeak(p, 12);
  for (int i = 0; i < 1000; i++) {
    updatePeak(p, 10);
    CHECK(p.height >= 10);
  }
  CHECK(p.height == 10);
}

static void testNewPeakResetsHold() {
  PeakHold p = {0, 0};
  updatePeak(p, 20);
  for (int i = 0; i < PEAK_HOLD_FRAMES + 3; i++) updatePeak(p, 0);
  CHECK(p.height < 20);
  updatePeak(p, 25);
  CHECK(p.height == 25);
  CHECK(p.timer == PEAK_HOLD_FRAMES);
}

int main() {
  testRisesWithBar();
  testHoldsThenFalls();
  testFallsToZeroAndStops();
  testNeverBelowBar();
  testNewPeakResetsHold();
  return TEST_RESULT();
}
