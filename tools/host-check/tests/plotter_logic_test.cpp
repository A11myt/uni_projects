// Unit tests for XY_Plotter/PlotterLogic.h, run by tools/host-check/check.sh.
#include "../../../XY_Plotter/PlotterLogic.h"
#include "test.h"
#include <cstdlib>
#include <string>

using namespace plotter;

static void testParsePointValid() {
  float x = -1, y = -1;
  CHECK(parsePoint("0.10,0.90", x, y));
  CHECK_NEAR(x, 0.10f);
  CHECK_NEAR(y, 0.90f);

  CHECK(parsePoint("  0.5 , .25\r", x, y));  // spaces, CRLF file
  CHECK_NEAR(x, 0.5f);
  CHECK_NEAR(y, 0.25f);

  CHECK(parsePoint("1,0", x, y));  // integers
  CHECK_NEAR(x, 1.0f);
  CHECK_NEAR(y, 0.0f);

  CHECK(parsePoint("-0.2,1.5 # outside, clamped later", x, y));
  CHECK_NEAR(x, -0.2f);
  CHECK_NEAR(y, 1.5f);

  CHECK(parsePoint("0.3,0.4\n", x, y));
  CHECK_NEAR(y, 0.4f);
}

static void testParsePointRejects() {
  float x = 7, y = 7;
  CHECK(!parsePoint("", x, y));
  CHECK(!parsePoint("\r", x, y));
  CHECK(!parsePoint("# comment", x, y));
  CHECK(!parsePoint("0.5", x, y));
  CHECK(!parsePoint("0.5,", x, y));
  CHECK(!parsePoint(",0.5", x, y));
  CHECK(!parsePoint("a,b", x, y));
  CHECK(!parsePoint("0.1,0.2,0.3", x, y));
  CHECK(!parsePoint(".,.", x, y));
  // Rejected lines must not touch the outputs.
  CHECK_NEAR(x, 7.0f);
  CHECK_NEAR(y, 7.0f);
}

static void testBlankOrComment() {
  CHECK(isBlankOrComment(""));
  CHECK(isBlankOrComment("  \r"));
  CHECK(isBlankOrComment(" # pen path for the logo"));
  CHECK(!isBlankOrComment("0.5"));
  CHECK(!isBlankOrComment("x,y"));
}

static void testToPlotter() {
  // Image origin top left, plotter origin bottom left.
  Point p = toPlotter(0, 0, 1189, 820);
  CHECK(p.x == 0 && p.y == 820);
  p = toPlotter(1, 1, 1189, 820);
  CHECK(p.x == 1189 && p.y == 0);
  p = toPlotter(0.5f, 0.5f, 1189, 820);
  CHECK(p.x == 595 && p.y == 410);
  p = toPlotter(-3, 4, 1189, 820);  // clamped to the drawing area
  CHECK(p.x == 0 && p.y == 0);
}

// Walks a line and checks: ends at the target, takes max(|dx|,|dy|) steps,
// every step moves by at most one per axis and stays within half a step of
// the ideal line along the minor axis.
static void checkLine(int x0, int y0, int x1, int y1) {
  LineStepper line;
  beginLine(line, x0, y0, x1, y1);
  const int adx = std::abs(x1 - x0);
  const int ady = std::abs(y1 - y0);
  int x = x0, y = y0, steps = 0, sx = 0, sy = 0;
  bool ok = true;
  while (nextStep(line, sx, sy)) {
    if (sx < -1 || sx > 1 || sy < -1 || sy > 1 || (sx == 0 && sy == 0)) ok = false;
    x += sx;
    y += sy;
    steps++;
    if (adx >= ady && adx > 0) {
      const float ideal = y0 + static_cast<float>(y1 - y0) * (x - x0) / (x1 - x0);
      if (std::fabs(y - ideal) > 0.5f + 1e-4f) ok = false;
    } else if (ady > 0) {
      const float ideal = x0 + static_cast<float>(x1 - x0) * (y - y0) / (y1 - y0);
      if (std::fabs(x - ideal) > 0.5f + 1e-4f) ok = false;
    }
    if (steps > adx + ady + 1) break;  // guard against endless loops
  }
  if (!ok || x != x1 || y != y1 || steps != (adx > ady ? adx : ady)) {
    std::printf("line (%d,%d)->(%d,%d): end (%d,%d), %d steps\n", x0, y0, x1, y1, x, y, steps);
  }
  CHECK(ok);
  CHECK(x == x1 && y == y1);
  CHECK(steps == (adx > ady ? adx : ady));
  CHECK(!nextStep(line, sx, sy) && sx == 0 && sy == 0);
}

static void testLines() {
  checkLine(0, 0, 0, 0);
  checkLine(0, 0, 10, 0);
  checkLine(0, 0, 0, -10);
  checkLine(0, 0, 10, 10);
  checkLine(5, 5, -5, 5);
  // All octants with a shallow and a steep slope.
  const int targets[][2] = {{7, 3}, {3, 7}, {-3, 7}, {-7, 3}, {-7, -3}, {-3, -7}, {3, -7}, {7, -3}};
  for (const auto &t : targets) checkLine(0, 0, t[0], t[1]);
  // A full-size diagonal of the plotter's drawing area.
  checkLine(0, 820, 1189, 0);
  checkLine(1189, 0, 0, 820);
}

static void testParseLine() {
  float x = 0, y = 0;
  CHECK(parseLine("0.25,0.75", x, y) == LINE_POINT);
  CHECK_NEAR(x, 0.25f);
  CHECK_NEAR(y, 0.75f);
  CHECK(parseLine("up", x, y) == LINE_PEN_UP);
  CHECK(parseLine("  UP\r", x, y) == LINE_PEN_UP);
  CHECK(parseLine("Up # next stroke", x, y) == LINE_PEN_UP);
  CHECK(parseLine("", x, y) == LINE_SKIP);
  CHECK(parseLine("# only a comment", x, y) == LINE_SKIP);
  CHECK(parseLine("upx", x, y) == LINE_INVALID);
  CHECK(parseLine("u", x, y) == LINE_INVALID);
  CHECK(parseLine("up 0.1,0.2", x, y) == LINE_INVALID);
  CHECK(parseLine("down", x, y) == LINE_INVALID);
  CHECK(parseLine("0.5", x, y) == LINE_INVALID);
}

// Replays a picture file through parseLine() and the PenPlanner like the
// sketch does and records travel ('T') and draw ('D') moves.
static std::string plan(const char *const *lines, int count, int &strokes) {
  PenPlanner planner;
  beginPicture(planner);
  std::string moves;
  for (int i = 0; i < count; i++) {
    float x = 0, y = 0;
    const LineKind kind = parseLine(lines[i], x, y);
    if (kind == LINE_PEN_UP) penUpLine(planner);
    if (kind != LINE_POINT) continue;
    moves += nextPoint(planner) == MOVE_TRAVEL ? 'T' : 'D';
  }
  strokes = planner.strokes;
  return moves;
}

static void testPenPlanner() {
  int strokes = 0;
  // Old files without "up": one stroke, only the first point is a travel move.
  const char *single[] = {"0.1,0.1", "0.9,0.1", "", "0.9,0.9"};
  CHECK(plan(single, 4, strokes) == "TDD");
  CHECK(strokes == 1);

  // Two strokes; repeated or leading/trailing "up" lines do no harm.
  const char *two[] = {"up", "0.1,0.1", "0.2,0.2", "up", "up", "# roof", "0.5,0.5", "0.6,0.6", "up"};
  CHECK(plan(two, 9, strokes) == "TDTD");
  CHECK(strokes == 2);

  // A single point between two "up" lines is a dot: travel there, pen down.
  const char *dot[] = {"0.1,0.1", "0.2,0.1", "up", "0.5,0.5", "up", "0.7,0.7", "0.8,0.8"};
  CHECK(plan(dot, 7, strokes) == "TDTTD");
  CHECK(strokes == 3);

  const char *empty[] = {"up", "# nothing"};
  CHECK(plan(empty, 2, strokes).empty());
  CHECK(strokes == 0);
}

static void testLineSteps() {
  LineStepper line;
  beginLine(line, 0, 0, 7, -3);
  CHECK(lineSteps(line) == 7);
  beginLine(line, 5, 5, 2, 20);
  CHECK(lineSteps(line) == 15);
  beginLine(line, 1, 1, 1, 1);
  CHECK(lineSteps(line) == 0);
}

static void testRamp() {
  const Ramp ramp = {2000, 1000, 100};
  // Long line: starts slow, reaches cruise speed, slows down symmetrically.
  CHECK(rampDelayUs(ramp, 0, 1000) == 2000);
  CHECK(rampDelayUs(ramp, 50, 1000) == 1500);
  CHECK(rampDelayUs(ramp, 100, 1000) == 1000);
  CHECK(rampDelayUs(ramp, 500, 1000) == 1000);
  CHECK(rampDelayUs(ramp, 949, 1000) == 1500);
  CHECK(rampDelayUs(ramp, 999, 1000) == 2000);
  // Never faster than cruise, never slower than start, smooth (no jumps).
  for (long total : {1L, 2L, 3L, 57L, 199L, 200L, 1189L}) {
    unsigned int previous = rampDelayUs(ramp, 0, total);
    for (long i = 0; i < total; i++) {
      const unsigned int d = rampDelayUs(ramp, i, total);
      CHECK(d >= 1000 && d <= 2000);
      CHECK(d + 10 >= previous && previous + 10 >= d);
      CHECK(d == rampDelayUs(ramp, total - 1 - i, total));  // symmetric
      previous = d;
    }
  }
  // Short line: does not reach cruise speed.
  CHECK(rampDelayUs(ramp, 10, 21) == 1900);
  // No ramp configured: constant speed, as before.
  const Ramp constant = {2000, 2000, 100};
  CHECK(rampDelayUs(constant, 0, 10) == 2000);
  const Ramp noSteps = {2000, 800, 0};
  CHECK(rampDelayUs(noSteps, 0, 10) == 800);
}

static void testProgress() {
  CHECK(progressPercent(0, 1000) == 0);
  CHECK(progressPercent(999, 1000) == 99);
  CHECK(progressPercent(1000, 1000) == 100);
  CHECK(progressPercent(5000, 1000) == 100);
  CHECK(progressPercent(0, 0) == 100);
  CHECK(progressPercent(3000000000UL, 4000000000UL) == 75);  // no overflow on 32 bit

  char bar[32];
  progressBar(bar, 15, 0);
  CHECK(std::string(bar) == "---------------   0%");
  progressBar(bar, 15, 7);
  CHECK(std::string(bar) == "#--------------   7%");
  progressBar(bar, 15, 63);
  CHECK(std::string(bar) == "#########------  63%");
  progressBar(bar, 15, 100);
  CHECK(std::string(bar) == "############### 100%");
  CHECK(std::string(bar).size() == 20);  // fills one 20x4 LCD row
  progressBar(bar, 15, 250);
  CHECK(std::string(bar) == "############### 100%");
}

int main() {
  testParsePointValid();
  testParsePointRejects();
  testBlankOrComment();
  testToPlotter();
  testLines();
  testParseLine();
  testPenPlanner();
  testLineSteps();
  testRamp();
  testProgress();
  return TEST_RESULT();
}
