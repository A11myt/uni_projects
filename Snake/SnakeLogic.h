// Snake game logic without any Arduino dependency, so it can be unit-tested
// on the host (tools/host-check/tests/snake_logic_test.cpp). The sketch reads
// the joystick, calls these functions and draws the board on the LED matrix.
#pragma once

namespace snake {

const int SIZE = 8;
const int CELLS = SIZE * SIZE;

enum Direction { NONE = 0, UP = 1, RIGHT = 2, DOWN = 3, LEFT = 4 };

enum Event {
  IDLE,       // not moving yet (no direction chosen)
  MOVED,      // moved one cell
  ATE,        // moved and ate the food (snake grows by one)
  GAME_OVER,  // ran into its own body
};

struct Point {
  int row;
  int col;
};

struct Game {
  // 0 = empty, otherwise the number of moves until this body segment
  // disappears (the head has the highest value, the tail 1).
  int board[SIZE][SIZE];
  Point head;
  Point food;  // {-1, -1} while there is no food
  int length;
  Direction direction;
  // Game mode: false = the snake wraps around the edges (classic),
  // true = the edges are walls and running into one ends the game.
  bool walls;
  // Obstacles of the current level: one bit per cell, bit 7 = column 0.
  unsigned char obstacles[SIZE];
  int obstacleCount;
};

// Obstacle layouts, one byte per row (bit 7 = column 0). Level 0 is empty.
const int LEVEL_COUNT = 4;
const unsigned char LEVELS[LEVEL_COUNT][SIZE] = {
  {0, 0, 0, 0, 0, 0, 0, 0},                          // 0: open field
  {0, 0, 0x24, 0, 0, 0x24, 0, 0},                    // 1: four pillars
  {0, 0, 0, 0x3C, 0x3C, 0, 0, 0},                    // 2: block in the middle
  {0xE7, 0x81, 0x81, 0, 0, 0x81, 0x81, 0xE7},        // 3: frame with gaps
};

inline bool isObstacle(const Game &game, Point p) {
  return (game.obstacles[p.row] >> (SIZE - 1 - p.col)) & 1;
}

// Loads an obstacle layout (out-of-range levels load the open field).
inline void loadLevel(Game &game, int level) {
  if (level < 0 || level >= LEVEL_COUNT) level = 0;
  game.obstacleCount = 0;
  for (int row = 0; row < SIZE; row++) {
    game.obstacles[row] = LEVELS[level][row];
    for (int col = 0; col < SIZE; col++)
      if ((game.obstacles[row] >> col) & 1) game.obstacleCount++;
  }
}

inline void reset(Game &game, int initialLength, Point head) {
  for (int row = 0; row < SIZE; row++)
    for (int col = 0; col < SIZE; col++) game.board[row][col] = 0;
  game.head = head;
  game.food.row = -1;
  game.food.col = -1;
  game.length = initialLength;
  game.direction = NONE;
  game.walls = false;
  for (int row = 0; row < SIZE; row++) game.obstacles[row] = 0;
  game.obstacleCount = 0;
}

inline bool isReverse(Direction a, Direction b) {
  return (a == UP && b == DOWN) || (a == DOWN && b == UP)
      || (a == LEFT && b == RIGHT) || (a == RIGHT && b == LEFT);
}

// Changes the direction unless that would turn the snake back into itself.
inline void steer(Game &game, Direction requested) {
  if (requested != NONE && !isReverse(requested, game.direction)) game.direction = requested;
}

inline bool hasFood(const Game &game) { return game.food.row >= 0 && game.food.col >= 0; }

// Every cell is covered: there is no place left for food.
inline bool boardFull(const Game &game) { return game.length >= CELLS - game.obstacleCount; }

// True if food may be placed there (no body segment and not the head, which
// is not on the board before the first move).
inline bool isFree(const Game &game, Point p) {
  return game.board[p.row][p.col] == 0 && !isObstacle(game, p)
      && !(p.row == game.head.row && p.col == game.head.col);
}

// Puts the head of a fresh game (see reset/loadLevel) on a random cell that
// is not an obstacle. rng(n) must return a value in [0, n).
template <class Rng>
inline void placeHead(Game &game, Rng &&rng) {
  Point p;
  do {
    p.col = static_cast<int>(rng(SIZE));
    p.row = static_cast<int>(rng(SIZE));
  } while (isObstacle(game, p));
  game.head = p;
}

// Places food on a random free cell. rng(n) must return a value in [0, n).
// Returns false (and places nothing) if the board is full.
template <class Rng>
inline bool placeFood(Game &game, Rng &&rng) {
  if (boardFull(game)) return false;
  Point p;
  do {
    p.col = static_cast<int>(rng(SIZE));
    p.row = static_cast<int>(rng(SIZE));
  } while (!isFree(game, p));
  game.food = p;
  return true;
}

inline int wrap(int v) { return ((v % SIZE) + SIZE) % SIZE; }

// Moves the snake one cell in its direction, wrapping around the edges.
inline Event step(Game &game) {
  switch (game.direction) {
    case UP: game.head.row--; break;
    case RIGHT: game.head.col++; break;
    case DOWN: game.head.row++; break;
    case LEFT: game.head.col--; break;
    default: return IDLE;
  }
  if (game.walls) {
    if (game.head.row < 0 || game.head.row >= SIZE || game.head.col < 0 || game.head.col >= SIZE) {
      // keep the head on the board (the last valid cell) for drawing
      game.head.row = game.head.row < 0 ? 0 : (game.head.row >= SIZE ? SIZE - 1 : game.head.row);
      game.head.col = game.head.col < 0 ? 0 : (game.head.col >= SIZE ? SIZE - 1 : game.head.col);
      return GAME_OVER;
    }
  } else {
    game.head.row = wrap(game.head.row);
    game.head.col = wrap(game.head.col);
  }

  if (isObstacle(game, game.head)) return GAME_OVER;

  int &cell = game.board[game.head.row][game.head.col];
  // A segment with value 1 is the tail, which moves away in this step.
  if (cell > 1) return GAME_OVER;

  Event event = MOVED;
  if (game.head.row == game.food.row && game.head.col == game.food.col) {
    game.food.row = -1;
    game.food.col = -1;
    game.length++;
    // keep every segment one move longer, so the tail stays where it is
    for (int row = 0; row < SIZE; row++)
      for (int col = 0; col < SIZE; col++)
        if (game.board[row][col] > 0) game.board[row][col]++;
    event = ATE;
  }

  cell = game.length + 1;  // decremented right below
  for (int row = 0; row < SIZE; row++)
    for (int col = 0; col < SIZE; col++)
      if (game.board[row][col] > 0) game.board[row][col]--;
  return event;
}

inline int score(const Game &game, int initialLength) { return game.length - initialLength; }

// Optional speed-up: every eaten food shortens the move delay by
// percentPerFood percent, but never by more than maxPercent in total.
inline int speedUpDelay(int baseDelay, int score, int percentPerFood, int maxPercent) {
  if (score < 0 || percentPerFood <= 0) return baseDelay;
  long cut = static_cast<long>(score) * percentPerFood;
  if (cut > maxPercent) cut = maxPercent;
  if (cut < 0) cut = 0;
  return static_cast<int>(static_cast<long>(baseDelay) * (100 - cut) / 100);
}

// High score in EEPROM: one magic byte marks the slot as written (fresh
// EEPROM reads 0xFF), followed by the score byte.
const unsigned char HIGH_SCORE_MAGIC = 0x5A;

inline int decodeHighScore(unsigned char magic, unsigned char value) {
  if (magic != HIGH_SCORE_MAGIC || value >= CELLS) return 0;
  return value;
}

}  // namespace snake
