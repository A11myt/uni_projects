# University Projects

This repository contains a small collection of university projects focused on embedded systems, electronics, and interactive hardware.

The projects were developed as practical exercises to explore sensors, displays, control logic, and real-time interaction with hardware.

## Projects

Each project folder has its own README with hardware, wiring and libraries.

| Project | Board | Display | Input |
|---|---|---|---|
| [Spektrum Visualizer](Spektrum_Visualizer/) | ESP32 | 64x32 RGB matrix | Spectrum shield (MSGEQ7) |
| [Snake](Snake/) | Arduino Uno | 8x8 MAX7219 matrix | Joystick, potentiometer |
| [XY Plotter](XY_Plotter/) | Arduino Uno | 20x4 I2C LCD | Joystick, SD card |
| [Pong](Pong/) | ESP32 | 64x32 RGB matrix | 2 potentiometers |

### 1. Spektrum Visualizer
- ESP32-based audio spectrum visualizer
- Reads audio signals from a spectrum analyzer module
- Displays the signal on a 64x32 RGB LED matrix
- Peak-hold markers on top of the bars
- Auto-gain: the bars adapt to the loudness of the music
- Optional VU-meter colours (green / yellow / red by bar height)
- Demonstrates analog input processing and real-time visualization

### 2. Snake
- Classic Snake game implemented on a LED matrix
- Controlled via joystick and speed potentiometer
- Includes game logic, collision detection, and score handling
- High score kept in EEPROM, shown at start-up
- Example for embedded control and interactive game development

### 3. XY Plotter
- Two-axis drawing/plotter project
- Uses joystick input and stepper motors for positioning
- Includes menu navigation on an LCD display
- Demonstrates motor control and coordinate-based movement

- Draws pictures from the SD card on straight lines, with a servo pen lift
  between strokes; SVGs can be converted with `tools/svg2plot/svg2plot.py`
  (one stroke per shape, ordered for short pen-up travel) and previewed on the
  PC with `tools/preview/plot.sh`

### 4. Pong
- Two-player Pong on an ESP32 and the same 64x32 RGB LED matrix
- Each player turns a potentiometer to move a paddle; the score is shown on the
  matrix and sent over serial
- Optional single-player mode against an AI paddle (easy / normal / hard)
- First to 7 points wins, with a win screen and an automatic rematch
- Focuses on real-time interaction and game state logic

## Technologies used
- Arduino / C++
- ESP32
- Joystick input
- Stepper motors
- LED matrices
- LCD displays
- Sensors and analog signal processing

## Building

Open a project folder in the Arduino IDE (the `.ino` file has the same name as
its folder) or use `arduino-cli`. The board and the libraries to install are
listed in each project's README.

A GitHub Actions workflow that builds every sketch with the real AVR/ESP32
toolchains is prepared in `docs/ci/compile.yml` (copy it to
`.github/workflows/` to enable it). For a quick local check without any
Arduino toolchain:

```sh
tools/host-check/check.sh
```

This compiles every sketch with `g++` against small stub headers (syntax and
type errors only, no hardware emulation) and then runs the unit tests in
`tools/host-check/tests/` for the hardware-independent logic (Pong ball
physics, AI and match winner, Snake board and collision rules, spectrum peak
hold, auto-gain and bar colours, XY_Plotter line parser, pen-lift planning and straight-line stepping) with
AddressSanitizer/UBSan, plus the Python tests of the SVG converter.

`tools/preview/render.sh` renders simulated matrix frames (synthetic input,
same logic headers as the sketches) and a simulated plot of the XY_Plotter
example into `docs/images/` for the READMEs.

## Goals
These projects were created to:
- learn microcontroller programming
- work with physical inputs and outputs
- understand embedded system design
- build interactive prototypes and visual feedback systems

## Status
The projects are mainly prototype and university learning projects. 
They are intended to demonstrate practical engineering work, experimentation, and iterative development.

## Notes
This is a simple project collection.
