// Renders a simulated frame of Spektrum_Visualizer to a PPM image on stdout,
// using the same logic headers as the sketch (AutoGain, PeakHold, BarColors).
// The audio is synthetic (a few seconds of made-up band levels), so the
// picture shows the layout and colours, not real music.
// Usage: spectrum_preview channel|level > out.ppm   (see render.sh)
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../../Spektrum_Visualizer/AutoGain.h"
#include "../../Spektrum_Visualizer/BarColors.h"
#include "../../Spektrum_Visualizer/PeakHold.h"

// Same geometry as Spektrum_Visualizer.ino.
const int W = 64, H = 32, BANDS = 7, BAR_WIDTH = 3;

static Rgb4 frame[H][W];

static void hline(int x, int y, int w, Rgb4 c) {
  for (int i = 0; i < w; i++)
    if (x + i >= 0 && x + i < W && y >= 0 && y < H) frame[y][x + i] = c;
}

// Synthetic band level: bass-heavy spectrum with a beat and some wobble.
static uint16_t level(int band, int right, int t) {
  const double beat = (t % 20) < 3 ? 1.0 : 0.8;
  const double shape = 1.0 - band * 0.09;
  const double wobble = 0.75 + 0.25 * std::sin(t * 0.37 + band * 1.7 + right * 0.9);
  return (uint16_t)(2600 * beat * shape * wobble);
}

int main(int argc, char **argv) {
  const BarColorMode mode =
      (argc > 1 && std::strcmp(argv[1], "level") == 0) ? BAR_COLOR_LEVEL : BAR_COLOR_CHANNEL;
  AutoGain gain;
  resetAutoGain(gain);
  PeakHold peaks[2][BANDS] = {};
  uint8_t heights[2][BANDS] = {};
  const int frames = 84;  // ends a few frames after a beat, so peaks float above the bars
  for (int t = 0; t < frames; t++) {
    uint16_t lv[2][BANDS], frameMax = 0;
    for (int ch = 0; ch < 2; ch++)
      for (int b = 0; b < BANDS; b++) {
        lv[ch][b] = level(b, ch, t);
        if (lv[ch][b] > frameMax) frameMax = lv[ch][b];
      }
    updateAutoGain(gain, frameMax);
    for (int ch = 0; ch < 2; ch++)
      for (int b = 0; b < BANDS; b++) {
        heights[ch][b] = levelToHeight(lv[ch][b], gain.fullScale, H);
        updatePeak(peaks[ch][b], heights[ch][b]);
      }
  }
  for (int b = 0; b < BANDS; b++)
    for (int ch = 0; ch < 2; ch++) {
      const int x = 4 + b * 8 + ch * 4;
      for (int row = 0; row < heights[ch][b]; row++)
        hline(x, H - 1 - row, BAR_WIDTH, barRowColor(mode, ch == 1, row, H));
      if (peaks[ch][b].height > heights[ch][b])
        hline(x, H - peaks[ch][b].height, BAR_WIDTH, Rgb4{15, 15, 15});
    }
  std::printf("P6\n%d %d\n15\n", W, H);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      std::putchar(frame[y][x].r);
      std::putchar(frame[y][x].g);
      std::putchar(frame[y][x].b);
    }
  return 0;
}
