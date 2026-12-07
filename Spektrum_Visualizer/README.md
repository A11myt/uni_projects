# Spektrum Visualizer (ESP32 + 64x32 RGB matrix)

Stereo audio spectrum analyzer: a spectrum shield with two MSGEQ7 chips splits
the left and right channels into 7 frequency bands each. The ESP32 reads the
bands about 40 times per second and draws them as bars on a 64x32 RGB matrix
(left channel cyan, right channel orange). A white peak marker sits on top
of each bar, holds for half a second and then falls back slowly
(`Spektrum_Visualizer/PeakHold.h`, unit-tested on the PC). Auto-gain scales
the bars to the current loudness, so quiet and loud music both fill the matrix
(`Spektrum_Visualizer/AutoGain.h`, also unit-tested).

| `COLOR_MODE = BAR_COLOR_CHANNEL` | `COLOR_MODE = BAR_COLOR_LEVEL` |
|---|---|
| ![per-channel colours](../docs/images/spectrum-channel.png) | ![VU-meter gradient](../docs/images/spectrum-level.png) |

*Simulated frames, not photos: rendered on the PC from the sketch's logic
headers with synthetic audio (`tools/preview/render.sh`).*

## Hardware

- ESP32 dev board
- 64x32 RGB LED matrix (HUB75, 1/16 scan) with a 5 V supply
- Spectrum shield with 2x MSGEQ7 (for example SparkFun Spectrum Shield) and an audio source

## Wiring

| Signal | ESP32 GPIO |
|---|---|
| R1 / G1 / B1 | 14 / 19 / 21 |
| R2 / G2 / B2 | 27 / 25 / 26 |
| CLK / LAT / OE | 15 / 32 / 33 |
| A / B / C / D | 12 / 16 / 17 / 18 |
| MSGEQ7 STROBE | 13 |
| MSGEQ7 RESET | 4 |
| Right channel output | 34 |
| Left channel output | 39 |

## Tuning

`AUTO_GAIN = true` (default): the loudest band of each frame sets the full
scale. It rises at once when the music gets louder and decays slowly
(about half in 2 s, `AUTO_GAIN_DECAY_SHIFT`) when it gets quieter.
`AUTO_GAIN_MIN` in `AutoGain.h` is the smallest full scale, so silence and ADC
noise stay low; raise it if the bars flicker without music.

`AUTO_GAIN = false`: `DISPLAY_INPUT_MAX` is the fixed ADC value that fills a
bar to the top. Lower it if the bars stay small, raise it if they are always
at full height.

`COLOR_MODE` picks the bar colours: `BAR_COLOR_CHANNEL` (default, left cyan,
right orange) or `BAR_COLOR_LEVEL`, a VU-meter gradient from green at the
bottom over yellow to red at the top for both channels
(`Spektrum_Visualizer/BarColors.h`, unit-tested).

`SHOW_PEAKS` switches the peak markers off. `PEAK_HOLD_FRAMES` and
`PEAK_FALL_FRAMES` in `PeakHold.h` set how long a peak stays and how fast it
falls (in frames of 25 ms).

## Libraries

- Adafruit GFX Library
- [ESP32-P3RGB64x32MatrixPanel](https://github.com/NeoCat/ESP32-P3RGB64x32MatrixPanel)
- ESP32 Arduino core 2.x
