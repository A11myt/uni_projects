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
| Bild | Lists the `.TXT` files on the SD card. Pick one and press the button to draw it. "Zurueck" returns to the main menu. While drawing, the LCD shows a progress bar; pressing the button aborts (the pen is lifted and returns home). |

Joystick up/down moves the cursor, the joystick button selects.

## Picture files

Plain text, one point per line, `x,y` normalised to `0..1`, origin at the top
left. A line `up` ends the current stroke: the pen is lifted, travels to the
next point and is lowered again. A picture with a square and a line below it:

```text
# square
0.10,0.10
0.90,0.10
0.90,0.70
0.10,0.70
0.10,0.10
up
# separate line
0.10,0.90
0.90,0.90
```

Within a stroke the pen moves from point to point on a straight line
(Bresenham, both motors step interleaved). The pen is always lifted for the
travel to the first point and back home at the end, so files without `up` are
one continuous stroke as before. Points outside `0..1` are clamped to the edge.

The reader is tolerant: spaces around the numbers, Windows line endings, empty
lines and comments starting with `#` are fine, `up` is case-insensitive.
Lines that are neither `x,y` nor `up` are skipped (the line number goes to the
serial port, 9600 baud, and the LCD shows how many lines were invalid) instead
of sending the pen into a corner.

### From an SVG

`tools/svg2plot/svg2plot.py` (Python 3, no extra packages) turns the outlines
of an SVG into such a file, scaled to fit the drawing area without distortion:

```sh
python3 tools/svg2plot/svg2plot.py drawing.svg -o DRAWING.TXT
```

It understands paths (lines and Bézier curves; arcs become straight lines),
lines, polylines, polygons, rectangles, circles and ellipses. Transforms are
ignored. Every shape and every subpath becomes its own stroke, with an `up`
line in between. For a plotter without pen lift (`HAS_PEN_SERVO = false`) add
`--single-stroke`: all shapes are then joined into one line, so draw the SVG as
a single line where possible.

The strokes are reordered so that the pen-up travel stays short: the nearest
stroke comes next, open strokes may be drawn backwards and closed outlines may
start at any of their points. The converter prints the drawing and travel
length in steps (for the house example the travel drops from 1845 to 1332
steps). `--keep-order` keeps the SVG's order.

`--area 1189x820` must match `width`/`height` in the sketch if you changed
them. An example is in `tools/svg2plot/examples/` (`house.svg` -> `HOUSE.TXT`).

### Preview before drawing

`tools/preview/plot.sh PICTURE.TXT out.png` simulates the plotter step by step
with the same code as the sketch (`PlotterLogic.h`) and renders what it would
draw: strokes in dark blue, pen-up travel as a dashed red line. It also prints
the number of strokes, invalid lines and an estimated drawing time (at the
sketch's current step delay). Needs `g++` and Python 3. Pass `width height` if
you changed the drawing area. The house example:

![Simulated plot of HOUSE.TXT](../docs/images/plotter-house.png)

## Code layout

- `XY_Plotter.ino`: menu, joystick, SD card and stepper control.
- `PlotterLogic.h`: picture-line parser (`x,y` / `up`), stroke planning (when
  to lift the pen), mapping from image coordinates to steps, the
  straight-line stepper and the speed ramp. Plain C++ without Arduino calls,
  unit-tested on the PC by `tools/host-check/check.sh`
  (`tools/host-check/tests/plotter_logic_test.cpp`).

## Hardware

- Arduino Uno
- 2x stepper motor with step/dir driver (for example A4988 or TB6600)
- 20x4 LCD with I2C backpack (address `0x27`)
- Analog joystick with push button
- SD card module (SPI)
- Hobby servo (for example SG90) that lifts the pen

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
| Pen servo | signal | D9 |

The drawing area is `width = 1189` x `height = 820` steps. Change these if your
mechanics differ. The pen must be at the bottom-left corner when the board
starts, since there are no end stops.

### Pen lift

The servo is set to `PEN_UP_ANGLE` (90°) at start-up and to `PEN_DOWN_ANGLE`
(30°) for drawing; both are constants at the top of the sketch, together with
`PEN_SETTLE_MS` (wait time after each move). Adjust the angles to your
mechanics. Without a servo, set `HAS_PEN_SERVO = false`: the pen then stays on
the paper and also draws the travel moves between strokes. Power the servo
from 5 V with enough current (not from a weak USB port), otherwise the Uno may
reset when it moves.

Free draw, joystick analysis and the start-up frame draw with the pen down;
every return to the origin lifts it.

### Speed

For pictures both motors step at the same time, so diagonals are as fast as
straight lines. While drawing, each step takes 2 × 2 ms as before
(`DRAW_RAMP`). Pen-up travel accelerates over 100 steps from that speed to
twice as fast and slows down again before the target (`TRAVEL_RAMP`, a
trapezoid ramp from `PlotterLogic.h`). No motor ever steps faster than before
while drawing. If the motors lose steps during travel, raise
`TRAVEL_RAMP.cruiseUs`; if they run smoothly, you can try lowering the drawing
speed's values too. The joystick modes and the start-up frame still use the
fixed `Speed`.

## Libraries

- LiquidCrystal I2C
- SD and Servo (both bundled with the Arduino IDE)
