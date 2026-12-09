# Roadmap

This is a portfolio/learning repo, not a product. Ideas, roughly by value:

## Now

- Enable `docs/ci/compile.yml` as a GitHub Actions workflow, then check the build (AVR + ESP32 cores) and fix anything the real toolchains report that the host check misses.
- Photos or GIFs per project (see TODO-Jason.md).

## Next

- **XY_Plotter:** implement or drop "Zufälliges Raster".
- **Pong:** a button to toggle 1/2 players and the AI level at runtime and to restart a match (needs a free pin, hardware decision).

## Later

- Simulated preview images for Pong and Snake as well (same approach as `tools/preview/spectrum_preview.cpp`), possibly as animated GIFs.
- Wokwi simulation configs (`diagram.json`) so the projects can be tried in the browser.

## Done

- XY_Plotter: pen lift (servo on D9, `up` lines in picture files, `PenPlanner` in `PlotterLogic.h` with host tests); `svg2plot.py` emits one stroke per shape/subpath (`--single-stroke` for the old behaviour) and orders them for short pen-up travel; PC preview `tools/preview/plot.sh` (step-by-step simulation, estimated time); trapezoid speed ramp for pen-up travel, both motors step simultaneously; progress bar on the LCD and abort with the button while drawing.
- Simulated Spektrum preview images in the README (`tools/preview/`), built by `check.sh`.
- Spektrum Visualizer: VU-meter colour mode (`COLOR_MODE = BAR_COLOR_LEVEL`, `BarColors.h`, host tests).
- Spektrum Visualizer: auto-gain (`AutoGain.h`, host tests), fixed `DISPLAY_INPUT_MAX` still selectable.
- Pong: AI difficulty levels easy/normal/hard with a balancing simulation in the host tests.
- XY_Plotter: straight lines (Bresenham) instead of "diagonal, then straight"; tolerant picture reader (blank lines, comments, CRLF; broken lines skipped); logic in `PlotterLogic.h` with host unit tests.
- XY_Plotter: SVG converter `tools/svg2plot/svg2plot.py` with tests and an example.
- Pong: first-to-7 matches with a win screen and automatic rematch.

- Snake: logic in `SnakeLogic.h` with host unit tests; high score in EEPROM ("HI" at start-up, border blink on a new record).
- Pong: score on the matrix, optional AI opponent, logic in `PongLogic.h` with host unit tests.
- Spektrum Visualizer: peak-hold markers (`PeakHold.h`, host unit tests).
