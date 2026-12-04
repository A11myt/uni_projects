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

## How to play

1. Power on and do **not** touch the joystick: it is calibrated during the first moments.
2. "SNAKE" scrolls over the matrix. Move the joystick to skip it and start.
3. Eat the blinking dot. Turn the potentiometer to change the speed.
4. Running into yourself ends the game and scrolls the score. Filling the whole board flashes the matrix (win).

Uncomment `dumpGameBoard()` in `loop()` to print the board to the serial monitor (115200 baud).
