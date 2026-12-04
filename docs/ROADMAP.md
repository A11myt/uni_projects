# Roadmap

This is a portfolio/learning repo, not a product. Ideas, roughly by value:

## Now

- Enable `docs/ci/compile.yml` as a GitHub Actions workflow, then check the build (AVR + ESP32 cores) and fix anything the real toolchains report that the host check misses.
- Photos or GIFs per project (see TODO-Jason.md).

## Next

- **XY_Plotter:** pen lift (servo) so pictures can have separate strokes; a small script that converts an SVG path into the `x,y` text format; implement or drop "Zufälliges Raster".
- **Pong:** draw the score on the matrix (the GFX text functions are already available) instead of only on serial; single-player mode with a simple AI paddle.
- **Snake:** keep a high score in EEPROM.
- **Spektrum Visualizer:** peak-hold dots and an auto-gain instead of the fixed `DISPLAY_INPUT_MAX`.

## Later

- Pull the game logic (Snake board update, Pong ball/paddle collision) into plain C++ headers and unit-test them on the host.
- Wokwi simulation configs (`diagram.json`) so the projects can be tried in the browser.
