// Unit tests for Snake/SnakeLogic.h, run by tools/host-check/check.sh.
#include "../../../Snake/SnakeLogic.h"
#include "test.h"

using namespace snake;

static Game newGame(int length, int row, int col) {
  Game g;
  reset(g, length, Point{row, col});
  return g;
}

static int occupiedCells(const Game &g) {
  int n = 0;
  for (int r = 0; r < SIZE; r++)
    for (int c = 0; c < SIZE; c++) n += g.board[r][c] > 0;
  return n;
}

static Event move(Game &g, Direction d) {
  steer(g, d);
  return step(g);
}

static void testIdleUntilSteered() {
  Game g = newGame(3, 4, 4);
  CHECK(step(g) == IDLE);
  CHECK(g.head.row == 4 && g.head.col == 4);
  CHECK(occupiedCells(g) == 0);
  steer(g, NONE);
  CHECK(g.direction == NONE);
}

static void testNoReverse() {
  Game g = newGame(3, 4, 4);
  steer(g, LEFT);  // any direction is fine from standstill
  CHECK(g.direction == LEFT);
  steer(g, RIGHT);
  CHECK(g.direction == LEFT);
  steer(g, UP);
  CHECK(g.direction == UP);
  steer(g, DOWN);
  CHECK(g.direction == UP);
}

static void testWrapAround() {
  Game g = newGame(3, 0, 0);
  move(g, UP);
  CHECK(g.head.row == 7 && g.head.col == 0);
  move(g, LEFT);
  CHECK(g.head.row == 7 && g.head.col == 7);
  move(g, DOWN);
  CHECK(g.head.row == 0 && g.head.col == 7);
  move(g, RIGHT);
  CHECK(g.head.row == 0 && g.head.col == 0);
}

static void testGrowsToInitialLength() {
  Game g = newGame(3, 0, 0);
  steer(g, RIGHT);
  for (int i = 1; i <= 6; i++) {
    CHECK(step(g) == MOVED);
    CHECK(occupiedCells(g) == (i < 3 ? i : 3));
  }
  // head has the highest value, the tail 1
  CHECK(g.board[0][6] == 3);
  CHECK(g.board[0][4] == 1);
}

static void testEatingGrows() {
  Game g = newGame(3, 2, 2);
  g.food = Point{2, 3};
  CHECK(move(g, RIGHT) == ATE);
  CHECK(g.length == 4);
  CHECK(!hasFood(g));
  CHECK(score(g, 3) == 1);
  for (int i = 0; i < 5; i++) step(g);
  CHECK(occupiedCells(g) == 4);
}

// Runs a full lap around a 2x2 square; returns the last event.
static Event lap(Game &g) {
  move(g, RIGHT);
  move(g, DOWN);
  move(g, LEFT);
  return move(g, UP);
}

static void testFollowingOwnTailIsAllowed() {
  // length 4 fills the 2x2 square: the head always moves into the tail cell
  Game g = newGame(4, 0, 0);
  for (int i = 0; i < 3; i++) CHECK(lap(g) == MOVED);
  CHECK(occupiedCells(g) == 4);
}

static void testSelfCollision() {
  // length 5 does not fit into the 2x2 square: while the snake is still
  // growing its tail stays put, so the fifth move bites the body
  Game g = newGame(5, 0, 0);
  CHECK(lap(g) == MOVED);
  CHECK(move(g, RIGHT) == GAME_OVER);
  CHECK(g.head.row == 0 && g.head.col == 1);
}

struct SequenceRng {
  const int *values;
  int count;
  int index;
  long operator()(long n) {
    const int v = values[index % count];
    index++;
    return v % n;
  }
};

static void testFoodAvoidsSnake() {
  Game g = newGame(3, 0, 0);
  steer(g, RIGHT);
  step(g);
  step(g);  // body on (0,1) and (0,2); head (0,2)
  // rng yields col, row pairs: (0,1) body, (0,2) head, then (5,6) free
  const int seq[] = {1, 0, 2, 0, 6, 5};
  SequenceRng rng = {seq, 6, 0};
  CHECK(placeFood(g, rng));
  CHECK(g.food.row == 5 && g.food.col == 6);
  CHECK(rng.index == 6);
}

static void testFoodNotOnHeadBeforeFirstMove() {
  Game g = newGame(3, 3, 3);
  const int seq[] = {3, 3, 4, 3};
  SequenceRng rng = {seq, 4, 0};
  CHECK(placeFood(g, rng));
  CHECK(g.food.row == 3 && g.food.col == 4);
}

static void testBoardFullMeansWin() {
  Game g = newGame(CELLS, 0, 0);
  const int seq[] = {0};
  SequenceRng rng = {seq, 1, 0};
  CHECK(boardFull(g));
  CHECK(!placeFood(g, rng));
  CHECK(!hasFood(g));
  CHECK(rng.index == 0);
}

static void testHighScoreDecode() {
  CHECK(decodeHighScore(0xFF, 0xFF) == 0);  // fresh EEPROM
  CHECK(decodeHighScore(HIGH_SCORE_MAGIC, 17) == 17);
  CHECK(decodeHighScore(HIGH_SCORE_MAGIC, 200) == 0);  // corrupt
  CHECK(decodeHighScore(0x00, 17) == 0);
}

static void testWallsEndTheGame() {
  Game g = newGame(3, 0, 0);
  g.walls = true;
  steer(g, UP);
  CHECK(step(g) == GAME_OVER);
  CHECK(g.head.row == 0 && g.head.col == 0);  // head stays on the board

  Game h = newGame(3, 3, 6);
  h.walls = true;
  steer(h, RIGHT);
  CHECK(step(h) == MOVED);  // (3,7) is still inside
  CHECK(step(h) == GAME_OVER);
  CHECK(h.head.col == SIZE - 1);
}

static void testWrapIsDefault() {
  Game g = newGame(3, 0, 0);
  CHECK(!g.walls);
  steer(g, UP);
  CHECK(step(g) == MOVED);
  CHECK(g.head.row == SIZE - 1);
}

static void testObstacleEndsTheGame() {
  Game g = newGame(3, 2, 0);
  loadLevel(g, 1);  // pillars at (2,2), (2,5), (5,2), (5,5)
  CHECK(g.obstacleCount == 4);
  CHECK(isObstacle(g, Point{2, 2}) && isObstacle(g, Point{5, 5}));
  CHECK(!isObstacle(g, Point{2, 1}));
  steer(g, RIGHT);
  CHECK(step(g) == MOVED);  // (2,1)
  CHECK(step(g) == GAME_OVER);  // (2,2) is a pillar
}

static void testFoodAndHeadAvoidObstacles() {
  Game g = newGame(3, 0, 0);
  loadLevel(g, 2);  // block at rows 3-4, cols 2-5
  const int seq[] = {3, 3, 2, 4, 1, 1};  // (3,3) and (4,2) are blocked
  SequenceRng rng = {seq, 6, 0};
  CHECK(placeFood(g, rng));
  CHECK(g.food.row == 1 && g.food.col == 1);

  SequenceRng rng2 = {seq, 6, 0};
  placeHead(g, rng2);
  CHECK(g.head.row == 1 && g.head.col == 1);
}

static void testBoardFullCountsObstacles() {
  Game g = newGame(CELLS - 8, 0, 0);
  loadLevel(g, 2);  // 8 blocked cells
  CHECK(boardFull(g));
  loadLevel(g, 99);  // unknown level: open field
  CHECK(g.obstacleCount == 0);
  CHECK(!boardFull(g));
}

static void testSpeedUp() {
  CHECK(speedUpDelay(400, 0, 3, 60) == 400);
  CHECK(speedUpDelay(400, 5, 3, 60) == 340);   // 15 % faster
  CHECK(speedUpDelay(400, 50, 3, 60) == 160);  // capped at 60 %
  CHECK(speedUpDelay(400, 5, 0, 60) == 400);   // disabled
}

int main() {
  testSpeedUp();
  testObstacleEndsTheGame();
  testFoodAndHeadAvoidObstacles();
  testBoardFullCountsObstacles();
  testWallsEndTheGame();
  testWrapIsDefault();
  testIdleUntilSteered();
  testNoReverse();
  testWrapAround();
  testGrowsToInitialLength();
  testEatingGrows();
  testFollowingOwnTailIsAllowed();
  testSelfCollision();
  testFoodAvoidsSnake();
  testFoodNotOnHeadBeforeFirstMove();
  testBoardFullMeansWin();
  testHighScoreDecode();
  return TEST_RESULT();
}
