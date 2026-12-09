# Snake (8x8 LED matrix)

Snake on a single MAX7219 8x8 LED matrix, steered with an analog joystick.
A potentiometer sets the speed. The snake wraps around the edges, food
blinks, and after game over the score scrolls across the matrix.

## Hardware

- Arduino Uno (or another 5 V AVR board with a 10-bit ADC)
- MAX7219 8x8 LED matrix module
- Analog joystick module
- 10 kΩ potentiometer

## Wiring

| Part | Pin on the module | Arduino pin |
|---|---|---|
| LED matrix | DIN | D10 |
| LED matrix | CS | D9 |
| LED matrix | CLK | D8 |
| Joystick | VRx | A5 |
| Joystick | VRy | A4 |
| Joystick | +5V | D2 (driven HIGH by the sketch) |
| Joystick | GND | D3 (driven LOW by the sketch) |
| Potentiometer | wiper | A3 |

All pins are set in the `Pin` struct at the top of `Snake.ino`.

## Libraries

- [LedControl](https://github.com/wayoda/LedControl) (Library Manager: "LedControl")
- EEPROM (part of the Arduino AVR core, nothing to install)

## How to play

1. Power on and do **not** touch the joystick: it is calibrated during the first moments.
2. "SNAKE" scrolls over the matrix, followed by the high score ("HI 12") once
   there is one. Move the joystick to skip it and start.
3. Eat the blinking dot. Turn the potentiometer to change the speed.
4. Running into yourself ends the game and scrolls the score. Filling the whole board flashes the matrix (win).
5. A new high score makes the border of the matrix blink. It is stored in the
   EEPROM (bytes 0 and 1), so it survives a power cycle.

**Game mode:** by default the snake wraps around the edges. Set
`WALLS = true` at the top of `Snake.ino` to make the edges walls (running into
one ends the game).

**Levels:** `LEVEL` at the top of `Snake.ino` picks an obstacle layout
(0 = open field, 1 = four pillars, 2 = block in the middle, 3 = frame with
gaps). Obstacles are lit like the snake; running into one ends the game, and
food never appears on them.

**Speed-up:** every eaten food makes the snake 3 % faster (at most 60 %), on
top of the potentiometer setting. Set `SPEEDUP_PERCENT = 0` to turn it off.

To reset the high score, run `EEPROM.write(0, 0);` once (for example from a
tiny sketch) or flash an EEPROM-clear example.

## Code

The board, movement, wrap-around, food placement and collision rules live in
`SnakeLogic.h` without any Arduino dependency. They are unit-tested on the host
by `tools/host-check/tests/snake_logic_test.cpp` (run `tools/host-check/check.sh`).
`Snake.ino` only reads the joystick, calls these functions and draws the board.

Uncomment `dumpGameBoard()` in `loop()` to print the board to the serial monitor (115200 baud).
