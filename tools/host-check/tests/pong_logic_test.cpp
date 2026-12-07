// Unit tests for Pong/PongLogic.h, run by tools/host-check/check.sh.
#include "../../../Pong/PongLogic.h"
#include "test.h"

using namespace pong;

static Ball ballAt(float x, float y, float sx, float sy) {
  Ball b;
  b.x = x; b.y = y; b.speedX = sx; b.speedY = sy;
  return b;
}

static void testServe() {
  Ball b = ballAt(0, 0, 0, 0);
  serve(b, -1, true);
  CHECK_NEAR(b.x, 31.0f);
  CHECK_NEAR(b.y, 15.0f);
  CHECK(b.speedX < 0);
  CHECK(b.speedY < 0);
  serve(b, 1, false);
  CHECK(b.speedX > 0);
  CHECK(b.speedY > 0);
}

static void testWallBounce() {
  Ball b = ballAt(30, 0.2f, 1, -0.5f);
  CHECK(step(b, 0, 0) == NOBODY);
  CHECK_NEAR(b.y, 0.0f);
  CHECK(b.speedY > 0);

  b = ballAt(30, CANVAS_HEIGHT - BALL_SIZE - 0.2f, 1, 0.5f);
  step(b, 0, 0);
  CHECK_NEAR(b.y, CANVAS_HEIGHT - BALL_SIZE);
  CHECK(b.speedY < 0);
}

static void testLeftPaddleHitInCentre() {
  // Ball centre at the paddle centre -> flat return.
  Ball b = ballAt(LEFT_PAD_X + PAD_WIDTH + 0.5f, 11, -1, 0);
  CHECK(step(b, 8, 0) == NOBODY);
  CHECK(b.speedX > 0);
  CHECK_NEAR(b.x, LEFT_PAD_X + PAD_WIDTH);
  CHECK_NEAR(b.speedY, 0.0f);
}

static void testRightPaddleEdgeHitIsSteep() {
  Ball b = ballAt(RIGHT_PAD_X - BALL_SIZE - 0.5f, 1, 1, 0);
  step(b, 0, 2);  // ball hits the upper edge of the paddle (rows 2..9)
  CHECK(b.speedX < 0);
  CHECK_NEAR(b.x, RIGHT_PAD_X - BALL_SIZE);
  CHECK(b.speedY < -0.5f);  // goes back upwards, steeper than a serve

  b = ballAt(RIGHT_PAD_X - BALL_SIZE - 0.5f, 9, 1, 0);
  step(b, 0, 2);
  CHECK(b.speedY > 0);  // lower half -> downwards
}

static void testMissScores() {
  // Paddle far away: ball passes the left paddle and leaves the field.
  Ball b = ballAt(5, 28, -1, 0);
  Scorer s = NOBODY;
  for (int i = 0; i < 20 && s == NOBODY; i++) s = step(b, 0, 0);
  CHECK(s == PLAYER2);

  b = ballAt(55, 28, 1, 0);
  s = NOBODY;
  for (int i = 0; i < 20 && s == NOBODY; i++) s = step(b, 0, 0);
  CHECK(s == PLAYER1);
}

static void testBallNeverStuckInPaddle() {
  // A ball that already went past the paddle's front must not be pulled back.
  Ball b = ballAt(LEFT_PAD_X - BALL_SIZE - 0.5f, 10, -1, 0);
  step(b, 8, 0);
  CHECK(b.speedX < 0);
}

static void testRallyStaysInField() {
  // Two perfect paddles that follow the ball: nobody may score and the ball
  // must stay inside the canvas for a long rally.
  Ball b = ballAt(0, 0, 0, 0);
  serve(b, 1, true);
  bool ok = true;
  for (int i = 0; i < 5000; i++) {
    int pad = static_cast<int>(b.y + BALL_SIZE / 2.0f - PAD_HEIGHT / 2.0f);
    if (pad < 0) pad = 0;
    if (pad > PAD_MAX_Y) pad = PAD_MAX_Y;
    if (step(b, pad, pad) != NOBODY) ok = false;
    if (b.y < 0 || b.y > CANVAS_HEIGHT - BALL_SIZE) ok = false;
  }
  CHECK(ok);
}

static void testPaddleFromAdc() {
  CHECK(paddleFromAdc(0, 4095) == 0);
  CHECK(paddleFromAdc(4095, 4095) == PAD_MAX_Y);
  CHECK(paddleFromAdc(-5, 4095) == 0);
  CHECK(paddleFromAdc(5000, 4095) == PAD_MAX_Y);
  CHECK(paddleFromAdc(2048, 4095) == PAD_MAX_Y / 2);
}

static void testAiPaddle() {
  Ball b = ballAt(30, 28, 1, 0);
  float pad = 0;
  pad = aiPaddle(pad, b);
  CHECK_NEAR(pad, AI_MAX_STEP);  // limited speed
  for (int i = 0; i < 100; i++) pad = aiPaddle(pad, b);
  CHECK_NEAR(pad, PAD_MAX_Y);  // clamped at the bottom
  b.y = 0;
  for (int i = 0; i < 100; i++) pad = aiPaddle(pad, b);
  CHECK_NEAR(pad, 0.0f);
}

static void testAiReturnsSlowBall() {
  // Single-player check: AI on the right, perfect human on the left.
  // A flat serve must come back at least once before anyone scores.
  Ball b = ballAt(0, 0, 0, 0);
  serve(b, 1, false);
  float ai = PAD_MAX_Y / 2.0f;
  int returns = 0;
  for (int i = 0; i < 2000; i++) {
    ai = aiPaddle(ai, b);
    int human = static_cast<int>(b.y + BALL_SIZE / 2.0f - PAD_HEIGHT / 2.0f);
    if (human < 0) human = 0;
    if (human > PAD_MAX_Y) human = PAD_MAX_Y;
    const float before = b.speedX;
    if (step(b, human, static_cast<int>(ai + 0.5f)) != NOBODY) break;
    if (before > 0 && b.speedX < 0) returns++;
  }
  CHECK(returns >= 1);
}

static void testMatchWinner() {
  CHECK(matchWinner(0, 0, 7) == NOBODY);
  CHECK(matchWinner(6, 6, 7) == NOBODY);
  CHECK(matchWinner(7, 6, 7) == PLAYER1);
  CHECK(matchWinner(3, 7, 7) == PLAYER2);
  CHECK(matchWinner(99, 0, 0) == NOBODY);  // 0 = endless game
  CHECK(matchWinner(5, 5, 5) == NOBODY);   // cannot happen in play, no winner
}

static void testFullMatchEnds() {
  // AI against a player that never moves: the AI must win a match to 3 and
  // the score must never pass the target.
  Ball b = ballAt(0, 0, 0, 0);
  serve(b, 1, false);
  float ai = PAD_MAX_Y / 2.0f;
  int s1 = 0, s2 = 0;
  Scorer winner = NOBODY;
  for (int i = 0; i < 100000 && winner == NOBODY; i++) {
    ai = aiPaddle(ai, b);
    const Scorer s = step(b, 0, static_cast<int>(ai + 0.5f));
    if (s == PLAYER1) { s1++; serve(b, -1, i & 1); }
    if (s == PLAYER2) { s2++; serve(b, 1, i & 1); }
    winner = matchWinner(s1, s2, 3);
  }
  CHECK(winner == PLAYER2);
  CHECK(s2 == 3);
}

// Simulates `frames` frames of AI (right) against a bot that never misses and
// hits the ball `edgeOffset` pixels off its paddle centre, alternating above
// and below (steeper returns the larger the offset). Returns the points the
// AI conceded.
static int aiConcededAgainstEdgeShots(AiLevel level, int edgeOffset, int frames) {
  Ball b = ballAt(0, 0, 0, 0);
  serve(b, 1, false);
  float ai = PAD_MAX_Y / 2.0f;
  int conceded = 0, hits = 0;
  for (int i = 0; i < frames; i++) {
    ai = aiPaddle(ai, b, aiStepFor(level));
    const int sign = (hits % 2) ? 1 : -1;
    int human = static_cast<int>(b.y + BALL_SIZE / 2.0f - PAD_HEIGHT / 2.0f) + sign * edgeOffset;
    if (human < 0) human = 0;
    if (human > PAD_MAX_Y) human = PAD_MAX_Y;
    const float before = b.speedX;
    const Scorer s = step(b, human, static_cast<int>(ai + 0.5f));
    if (before < 0 && b.speedX > 0) hits++;
    if (s == PLAYER1) { conceded++; serve(b, -1, i & 1); }
    if (s == PLAYER2) serve(b, 1, i & 1);
  }
  return conceded;
}

static void testAiLevels() {
  CHECK_NEAR(aiStepFor(AI_EASY), AI_STEP_EASY);
  CHECK_NEAR(aiStepFor(AI_NORMAL), AI_MAX_STEP);
  CHECK_NEAR(aiStepFor(AI_HARD), AI_STEP_HARD);
  CHECK(AI_STEP_EASY < AI_STEP_NORMAL && AI_STEP_NORMAL < AI_STEP_HARD);

  // Explicit step limit is honoured.
  Ball b = ballAt(30, 28, 1, 0);
  CHECK_NEAR(aiPaddle(0, b, AI_STEP_HARD), AI_STEP_HARD);

  // Balancing: the same moderately steep shots beat easy most often, hard never.
  const int easy = aiConcededAgainstEdgeShots(AI_EASY, 3, 100000);
  const int normal = aiConcededAgainstEdgeShots(AI_NORMAL, 3, 100000);
  const int hard = aiConcededAgainstEdgeShots(AI_HARD, 3, 100000);
  CHECK(easy > normal);
  CHECK(normal > hard);
  CHECK(hard == 0);
  // Hard must still be beatable with shots near the paddle edge.
  CHECK(aiConcededAgainstEdgeShots(AI_HARD, 4, 100000) > 0);
}

int main() {
  testServe();
  testWallBounce();
  testLeftPaddleHitInCentre();
  testRightPaddleEdgeHitIsSteep();
  testMissScores();
  testBallNeverStuckInPaddle();
  testRallyStaysInField();
  testPaddleFromAdc();
  testAiPaddle();
  testAiReturnsSlowBall();
  testAiLevels();
  testMatchWinner();
  testFullMatchEnds();
  return TEST_RESULT();
}
