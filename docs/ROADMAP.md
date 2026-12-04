# Roadmap

This is a portfolio/learning repo, not a product. Ideas, roughly by value:

## Now

- Enable `docs/ci/compile.yml` as a GitHub Actions workflow, then check the build (AVR + ESP32 cores) and fix anything the real toolchains report that the host check misses.
- Photos or GIFs per project (see TODO-Jason.md).

## Next

- **XY_Plotter:** pen lift (servo) so pictures can have separate strokes; a small script that converts an SVG path into the `x,y` text format; implement or drop "Zufälliges Raster".
- **Pong:** first-to-N win screen and a restart; difficulty levels for the AI (`AI_MAX_STEP`), maybe a button to toggle 1/2 players at runtime.
- **Snake:** keep a high score in EEPROM.
- **Spektrum Visualizer:** auto-gain instead of the fixed `DISPLAY_INPUT_MAX` (testable the same way as `PeakHold.h`).

## Later

- Pull the Snake board update into a plain C++ header and unit-test it on the host, like `Pong/PongLogic.h`.
- Wokwi simulation configs (`diagram.json`) so the projects can be tried in the browser.

## Done

- Pong: score on the matrix, optional AI opponent, logic in `PongLogic.h` with host unit tests.
- Spektrum Visualizer: peak-hold markers (`PeakHold.h`, host unit tests).
