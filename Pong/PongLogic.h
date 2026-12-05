// Pong game logic without any Arduino dependency, so it can be unit-tested on
// the host (tools/host-check/tests/pong_logic_test.cpp). The sketch only reads
// the potentiometers, calls these functions and draws the result.
#pragma once

namespace pong {

const int CANVAS_WIDTH = 64;
const int CANVAS_HEIGHT = 32;
const int GUTTER_WIDTH = 2;
const int PAD_WIDTH = 2;
const int PAD_HEIGHT = 8;
const int BALL_SIZE = 2;
const float SERVE_SPEED_X = 1.0f;
const float SERVE_SPEED_Y = 0.45f;
// Fastest an AI paddle moves per frame (pixels), per difficulty. Easy and
// normal are below the ball's top vertical speed, so steep shots beat them;
// hard is only beaten by the steepest edge hits.
const float AI_STEP_EASY = 0.5f;
const float AI_STEP_NORMAL = 0.8f;
const float AI_STEP_HARD = 1.1f;
const float AI_MAX_STEP = AI_STEP_NORMAL;  // default difficulty

enum AiLevel { AI_EASY = 0, AI_NORMAL = 1, AI_HARD = 2 };

inline float aiStepFor(AiLevel level) {
  switch (level) {
    case AI_EASY: return AI_STEP_EASY;
    case AI_HARD: return AI_STEP_HARD;
    default: return AI_STEP_NORMAL;
  }
}

const int LEFT_PAD_X = GUTTER_WIDTH;
const int RIGHT_PAD_X = CANVAS_WIDTH - GUTTER_WIDTH - PAD_WIDTH;
const int PAD_MAX_Y = CANVAS_HEIGHT - PAD_HEIGHT;

enum Scorer { NOBODY = 0, PLAYER1 = 1, PLAYER2 = 2 };

struct Ball {
  float x;
  float y;
  float speedX;
  float speedY;
};

// Puts the ball in the middle. direction: +1 serves towards player 2 (right),
// -1 towards player 1 (left). upwards picks the vertical direction.
inline void serve(Ball &ball, int direction, bool upwards) {
  ball.x = CANVAS_WIDTH / 2.0f - BALL_SIZE / 2.0f;
  ball.y = CANVAS_HEIGHT / 2.0f - BALL_SIZE / 2.0f;
  ball.speedX = direction * SERVE_SPEED_X;
  ball.speedY = upwards ? -SERVE_SPEED_Y : SERVE_SPEED_Y;
}

// Vertical speed after a paddle hit: steeper the further from the paddle's
// centre the ball hits.
inline float bounceSpeedY(float ballY, int padY) {
  const float hitOffset = (ballY + BALL_SIZE / 2.0f - (padY + PAD_HEIGHT / 2.0f)) / 4.0f;
  return hitOffset * 1.2f;
}

inline bool overlapsPadY(const Ball &ball, int padY) {
  return ball.y + BALL_SIZE >= padY && ball.y <= padY + PAD_HEIGHT;
}

// Advances the ball by one frame. pad1Y/pad2Y are the top rows of the left
// and right paddle. Returns who scored; the caller serves the ball again.
inline Scorer step(Ball &ball, int pad1Y, int pad2Y) {
  ball.x += ball.speedX;
  ball.y += ball.speedY;

  if (ball.y <= 0) {
    ball.y = 0;
    ball.speedY = -ball.speedY;
  } else if (ball.y >= CANVAS_HEIGHT - BALL_SIZE) {
    ball.y = CANVAS_HEIGHT - BALL_SIZE;
    ball.speedY = -ball.speedY;
  }

  if (ball.speedX < 0 && ball.x <= LEFT_PAD_X + PAD_WIDTH
      && ball.x + BALL_SIZE >= LEFT_PAD_X && overlapsPadY(ball, pad1Y)) {
    ball.x = LEFT_PAD_X + PAD_WIDTH;
    ball.speedX = -ball.speedX;
    ball.speedY = bounceSpeedY(ball.y, pad1Y);
  } else if (ball.speedX > 0 && ball.x + BALL_SIZE >= RIGHT_PAD_X
             && ball.x <= RIGHT_PAD_X + PAD_WIDTH && overlapsPadY(ball, pad2Y)) {
    ball.x = RIGHT_PAD_X - BALL_SIZE;
    ball.speedX = -ball.speedX;
    ball.speedY = bounceSpeedY(ball.y, pad2Y);
  }

  if (ball.x + BALL_SIZE < 0) return PLAYER2;
  if (ball.x > CANVAS_WIDTH) return PLAYER1;
  return NOBODY;
}

// Match winner for "first to winScore points". Returns NOBODY while the
// match is still running (or if winScore is not positive: endless game).
inline Scorer matchWinner(int score1, int score2, int winScore) {
  if (winScore <= 0) return NOBODY;
  if (score1 >= winScore && score1 > score2) return PLAYER1;
  if (score2 >= winScore && score2 > score1) return PLAYER2;
  return NOBODY;
}

// Maps a raw ADC reading (0..adcMax) to a paddle's top row.
inline int paddleFromAdc(int raw, int adcMax) {
  if (raw < 0) raw = 0;
  if (raw > adcMax) raw = adcMax;
  return static_cast<int>(static_cast<long>(raw) * PAD_MAX_Y / adcMax);
}

// Computer paddle: follows the ball's centre with at most maxStep pixels per
// frame (see aiStepFor). padY is a float so slow movements accumulate;
// returns the new position.
inline float aiPaddle(float padY, const Ball &ball, float maxStep = AI_MAX_STEP) {
  const float target = ball.y + BALL_SIZE / 2.0f - PAD_HEIGHT / 2.0f;
  float delta = target - padY;
  if (delta > maxStep) delta = maxStep;
  if (delta < -maxStep) delta = -maxStep;
  padY += delta;
  if (padY < 0) padY = 0;
  if (padY > PAD_MAX_Y) padY = PAD_MAX_Y;
  return padY;
}

}  // namespace pong
