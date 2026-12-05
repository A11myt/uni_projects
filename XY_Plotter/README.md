# XY Plotter

Two-axis plotter with stepper motors, a 20x4 I2C LCD menu, a joystick and an
SD card. On start-up it draws a frame around the drawing area, then shows the
menu.

## Menu

| Entry | What it does |
|---|---|
| Zufälliges Raster | Not implemented yet |
| Freies Malen | Draw freely with the joystick. Press the button to finish; the pen returns to the origin. |
| Joystick Analyse | Draws a coordinate cross with tick marks, then the pen follows the joystick position. Press the button to finish. |
| Bild | Lists the `.TXT` files on the SD card. Pick one and press the button to draw it. "Zurueck" returns to the main menu. |

Joystick up/down moves the cursor, the joystick button selects.

## Picture files

Plain text, one point per line, `x,y` normalised to `0..1`, origin at the top
left:

```text
0.10,0.10
0.90,0.10
0.90,0.90
0.10,0.90
0.10,0.10
```

The pen is never lifted; it moves from point to point on a straight line
(Bresenham, both motors step interleaved). Points outside `0..1` are clamped to
the edge.

The reader is tolerant: spaces around the numbers, Windows line endings, empty
lines and comments starting with `#` are fine. Lines that are not `x,y` are
skipped (the line number goes to the serial port, 9600 baud, and the LCD shows
how many lines were invalid) instead of sending the pen into a corner.

### From an SVG

`tools/svg2plot/svg2plot.py` (Python 3, no extra packages) turns the outlines
of an SVG into such a file, scaled to fit the drawing area without distortion:

```sh
python3 tools/svg2plot/svg2plot.py drawing.svg -o DRAWING.TXT
```

It understands paths (lines and Bézier curves; arcs become straight lines),
lines, polylines, polygons, rectangles, circles and ellipses. Transforms are
ignored. Since there is no pen lift, all shapes are joined into one stroke, so
draw the SVG as a single line where possible. `--area 1189x820` must match
`width`/`height` in the sketch if you changed them. An example is in
`tools/svg2plot/examples/` (`house.svg` -> `HOUSE.TXT`).

## Code layout

- `XY_Plotter.ino`: menu, joystick, SD card and stepper control.
- `PlotterLogic.h`: picture-line parser, mapping from image coordinates to
  steps and the straight-line stepper. Plain C++ without Arduino calls,
  unit-tested on the PC by `tools/host-check/check.sh`
  (`tools/host-check/tests/plotter_logic_test.cpp`).

## Hardware

- Arduino Uno
- 2x stepper motor with step/dir driver (for example A4988 or TB6600)
- 20x4 LCD with I2C backpack (address `0x27`)
- Analog joystick with push button
- SD card module (SPI)

## Wiring

| Part | Signal | Arduino pin |
|---|---|---|
| X driver | STEP / DIR | D4 / D3 |
| Y driver | STEP / DIR | D6 / D5 |
| Both drivers | ENA | D7 |
| Joystick | Y / X | A0 / A1 |
| Joystick | button (reads 0 when pressed) | A2 |
| SD module | CS | D10 |
| SD module | MOSI / MISO / SCK | D11 / D12 / D13 |
| LCD | SDA / SCL | A4 / A5 |

The drawing area is `width = 1189` x `height = 820` steps. Change these if your
mechanics differ. The pen must be at the bottom-left corner when the board
starts, since there are no end stops.

## Libraries

- LiquidCrystal I2C
- SD (bundled with the Arduino IDE)
