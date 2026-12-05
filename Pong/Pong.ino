#include <Adafruit_GFX.h>
#include <P3RGB64x32MatrixPanel.h>
#include "PongLogic.h"

P3RGB64x32MatrixPanel ledmatrix(14, 19, 21, 27, 25, 26, 15, 32, 33, 12, 16, 17, 18);

// Paddle potentiometers. Must be ADC1 pins that the matrix does not use:
// A4/A5 are GPIO32/33 on the ESP32 core, which are LAT and OE of the matrix
// above, so reading them breaks the display. GPIO34/39 are input-only ADC1
// pins (the same ones the Spektrum_Visualizer uses for its audio inputs).
const uint8_t PLAYER1_IN = 34;
const uint8_t PLAYER2_IN = 39;
const int ADC_MAX = 4095;
const unsigned long FRAME_INTERVAL_MS = 25;
// true: the right paddle is played by the ESP32, only one pot is needed.
const bool PLAYER2_AI = false;
// Difficulty of the AI paddle: pong::AI_EASY, pong::AI_NORMAL or pong::AI_HARD.
const pong::AiLevel AI_LEVEL = pong::AI_NORMAL;
// First to this many points wins the match; 0 plays forever.
const int WIN_SCORE = 7;
// How long the winner is shown before a new match starts.
const unsigned long WIN_SCREEN_MS = 4000;
// Text size 1 of Adafruit GFX: 5x7 glyphs on a 6 px grid.
const int GLYPH_WIDTH = 6;

pong::Ball ball;
int player1Pad = 0;
int player2Pad = 0;
float player2AiPad = pong::PAD_MAX_Y / 2.0f;
int player1Score = 0;
int player2Score = 0;
unsigned long lastFrameAt = 0;
pong::Scorer matchWinner = pong::NOBODY;
unsigned long matchWonAt = 0;

// Forward declarations (the Arduino IDE generates them, plain g++ does not).
void drawWinner();
void startMatch(int serveDirection);

void updatePaddles() {
  player1Pad = pong::paddleFromAdc(analogRead(PLAYER1_IN), ADC_MAX);
  if (!PLAYER2_AI) {
    player2Pad = pong::paddleFromAdc(analogRead(PLAYER2_IN), ADC_MAX);
  }
}

void updateBall() {
  if (PLAYER2_AI) {
    player2AiPad = pong::aiPaddle(player2AiPad, ball, pong::aiStepFor(AI_LEVEL));
    player2Pad = static_cast<int>(player2AiPad + 0.5f);
  }

  const pong::Scorer scorer = pong::step(ball, player1Pad, player2Pad);
  if (scorer == pong::PLAYER1) {
    player1Score++;
    Serial.print("PLAYER1SCORE:");
    Serial.println(player1Score);
    pong::serve(ball, -1, millis() & 1);
  } else if (scorer == pong::PLAYER2) {
    player2Score++;
    Serial.print("PLAYER2SCORE:");
    Serial.println(player2Score);
    pong::serve(ball, 1, millis() & 1);
  }

  if (scorer != pong::NOBODY) {
    matchWinner = pong::matchWinner(player1Score, player2Score, WIN_SCORE);
    if (matchWinner != pong::NOBODY) {
      matchWonAt = millis();
      Serial.print("WINNER:");
      Serial.println(matchWinner == pong::PLAYER1 ? 1 : 2);
    }
  }
}

// Resets the score. serveDirection: +1 sends the first ball to player 2,
// -1 to player 1 (the caller sends it to the loser of the last match).
void startMatch(int serveDirection) {
  player1Score = 0;
  player2Score = 0;
  matchWinner = pong::NOBODY;
  pong::serve(ball, serveDirection, millis() & 1);
  Serial.println("NEWMATCH");
}

int digitCount(int value) {
  int count = 1;
  while (value >= 10) {
    value /= 10;
    count++;
  }
  return count;
}

// Scores left and right of the centre line, dimmed so the ball stays visible
// when it flies over them.
void drawScores() {
  const int centre = pong::CANVAS_WIDTH / 2;
  ledmatrix.setTextColor(ledmatrix.color444(0, 4, 3));
  ledmatrix.setCursor(centre - 2 - digitCount(player1Score) * GLYPH_WIDTH, 1);
  ledmatrix.print(player1Score);
  ledmatrix.setTextColor(ledmatrix.color444(4, 2, 0));
  ledmatrix.setCursor(centre + 3, 1);
  ledmatrix.print(player2Score);
}

void drawGame() {
  ledmatrix.fillScreen(ledmatrix.color444(0, 0, 0));
  for (int y = 0; y < pong::CANVAS_HEIGHT; y += 4) {
    ledmatrix.fillRect(pong::CANVAS_WIDTH / 2, y, 1, 2, ledmatrix.color444(3, 3, 3));
  }
  drawScores();
  ledmatrix.fillRect(pong::LEFT_PAD_X, player1Pad, pong::PAD_WIDTH, pong::PAD_HEIGHT,
                     ledmatrix.color444(0, 15, 10));
  ledmatrix.fillRect(pong::RIGHT_PAD_X, player2Pad, pong::PAD_WIDTH, pong::PAD_HEIGHT,
                     ledmatrix.color444(15, 8, 0));
  ledmatrix.fillRect(static_cast<int>(ball.x), static_cast<int>(ball.y),
                     pong::BALL_SIZE, pong::BALL_SIZE, ledmatrix.color444(15, 0, 15));
}

void printCentred(const char *text, int y) {
  const int width = static_cast<int>(strlen(text)) * GLYPH_WIDTH - 1;
  ledmatrix.setCursor((pong::CANVAS_WIDTH - width) / 2, y);
  ledmatrix.print(text);
}

// "P1 WINS" / "P2 WINS" (or "CPU WINS") in the winner's colour and the final
// score below it.
void drawWinner() {
  ledmatrix.fillScreen(ledmatrix.color444(0, 0, 0));
  const bool player1Won = matchWinner == pong::PLAYER1;
  ledmatrix.setTextColor(player1Won ? ledmatrix.color444(0, 15, 10)
                                    : ledmatrix.color444(15, 8, 0));
  if (player1Won) {
    printCentred("P1 WINS", 6);
  } else {
    printCentred(PLAYER2_AI ? "CPU WINS" : "P2 WINS", 6);
  }
  char score[12];
  snprintf(score, sizeof(score), "%d:%d", player1Score, player2Score);
  ledmatrix.setTextColor(ledmatrix.color444(4, 4, 4));
  printCentred(score, 18);
}

void setup() {
  Serial.begin(115200);
  pinMode(PLAYER1_IN, INPUT);
  pinMode(PLAYER2_IN, INPUT);
  ledmatrix.begin();
  ledmatrix.setTextSize(1);
  ledmatrix.setTextWrap(false);
  ledmatrix.fillScreen(ledmatrix.color444(0, 0, 0));
  pong::serve(ball, 1, false);
  lastFrameAt = millis();
}

void loop() {
  updatePaddles();
  const unsigned long now = millis();
  if (now - lastFrameAt < FRAME_INTERVAL_MS) return;

  lastFrameAt = now;
  if (matchWinner != pong::NOBODY) {
    drawWinner();
    if (now - matchWonAt >= WIN_SCREEN_MS) {
      startMatch(matchWinner == pong::PLAYER1 ? 1 : -1);
    }
    return;
  }
  updateBall();
  drawGame();
}
