# Pong (ESP32 + 64x32 RGB matrix)

Two-player Pong on a 64x32 RGB LED matrix (P3 HUB75 panel), driven by an
ESP32. Each player turns a potentiometer to move their paddle. The ball
bounces off a paddle at an angle that depends on where it hits.

The score is shown dimmed at the top of the matrix, left and right of the
centre line. It is also printed on the serial port (115200 baud) as
`PLAYER1SCORE:<n>` and `PLAYER2SCORE:<n>`, so a PC or a second board can
display it.

## Matches

The first player to reach `WIN_SCORE` points (7, at the top of `Pong.ino`)
wins. The matrix then shows `P1 WINS` / `P2 WINS` (`CPU WINS` in
single-player mode) with the final score for 4 seconds (`WIN_SCREEN_MS`), and
a new match starts with the first ball going to the loser. Serial gets
`WINNER:<1|2>` and `NEWMATCH`. Set `WIN_SCORE = 0` for the old endless game.

## Single-player mode

Set `PLAYER2_AI = true` at the top of `Pong.ino` and the ESP32 plays the right
paddle. It follows the ball with a limited speed, so steep shots off the
paddle edge can beat it. Only the player 1 potentiometer is needed then.

`AI_LEVEL` picks the difficulty:

| Level | Max. paddle speed | Beaten by |
|---|---|---|
| `pong::AI_EASY` | 0.5 px/frame | most angled returns |
| `pong::AI_NORMAL` (default) | 0.8 px/frame | hits clearly off the paddle centre |
| `pong::AI_HARD` | 1.1 px/frame | only hits close to the paddle edge |

The speeds are `AI_STEP_EASY/NORMAL/HARD` in `PongLogic.h`. A simulation in
`tools/host-check/tests/pong_logic_test.cpp` checks that the levels really
get harder and that hard can still be beaten.

## Code layout

- `Pong.ino`: reads the potentiometers, keeps the score, draws the frame and
  the win screen.
- `PongLogic.h`: ball movement, wall/paddle bounces, scoring, match winner,
  paddle mapping and the AI paddle. Plain C++ without Arduino calls, unit-tested on the PC by
  `tools/host-check/check.sh` (see `tools/host-check/tests/pong_logic_test.cpp`).

## Hardware

- ESP32 dev board
- 64x32 RGB LED matrix (HUB75, 1/16 scan) with a 5 V supply
- 2x 10 kΩ potentiometer (wiper to the ESP32, outer pins to 3.3 V / GND)

## Wiring

| Signal | ESP32 GPIO |
|---|---|
| R1 / G1 / B1 | 14 / 19 / 21 |
| R2 / G2 / B2 | 27 / 25 / 26 |
| CLK / LAT / OE | 15 / 32 / 33 |
| A / B / C / D | 12 / 16 / 17 / 18 |
| Player 1 paddle (pot wiper) | 34 |
| Player 2 paddle (pot wiper) | 39 |

The matrix wiring is the same as in `Spektrum_Visualizer`.

> The paddles used to be on `A4`/`A5`, which on the ESP32 are GPIO32/33, the
> matrix's LAT and OE pins. They were moved to GPIO34/39 (input-only ADC1 pins).

## Libraries

- Adafruit GFX Library
- [ESP32-P3RGB64x32MatrixPanel](https://github.com/NeoCat/ESP32-P3RGB64x32MatrixPanel)
- ESP32 Arduino core 2.x (the matrix library does not build with core 3.x)
