# Roadmap

This is a portfolio/learning repo, not a product. Ideas, roughly by value:

## Now

- Enable `docs/ci/compile.yml` as a GitHub Actions workflow, then check the build (AVR + ESP32 cores) and fix anything the real toolchains report that the host check misses.
- Photos or GIFs per project (see TODO-Jason.md).

## Next

- **XY_Plotter:** pen lift (servo) so pictures can have separate strokes. File format idea: a line `up` / `down` (or an empty line = pen up), parsed in `PlotterLogic.h`; `svg2plot.py` would then emit one stroke per subpath. Needs a servo pin (hardware decision). Implement or drop "Zufälliges Raster".
- **XY_Plotter:** acceleration ramp for the steppers (currently a fixed 2 ms half-period), would allow faster drawing without lost steps.
- **Pong:** a button to toggle 1/2 players and the AI level at runtime and to restart a match (needs a free pin, hardware decision).
- **Spektrum Visualizer:** colour gradient per bar height (green/yellow/red) as an alternative colour mode.

## Later

- Wokwi simulation configs (`diagram.json`) so the projects can be tried in the browser.

## Done

- Spektrum Visualizer: auto-gain (`AutoGain.h`, host tests), fixed `DISPLAY_INPUT_MAX` still selectable.
- Pong: AI difficulty levels easy/normal/hard with a balancing simulation in the host tests.
- XY_Plotter: straight lines (Bresenham) instead of "diagonal, then straight"; tolerant picture reader (blank lines, comments, CRLF; broken lines skipped); logic in `PlotterLogic.h` with host unit tests.
- XY_Plotter: SVG converter `tools/svg2plot/svg2plot.py` with tests and an example.
- Pong: first-to-7 matches with a win screen and automatic rematch.

- Snake: logic in `SnakeLogic.h` with host unit tests; high score in EEPROM ("HI" at start-up, border blink on a new record).
- Pong: score on the matrix, optional AI opponent, logic in `PongLogic.h` with host unit tests.
- Spektrum Visualizer: peak-hold markers (`PeakHold.h`, host unit tests).
