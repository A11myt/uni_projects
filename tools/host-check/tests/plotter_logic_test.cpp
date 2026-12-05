// Unit tests for XY_Plotter/PlotterLogic.h, run by tools/host-check/check.sh.
#include "../../../XY_Plotter/PlotterLogic.h"
#include "test.h"
#include <cstdlib>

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

int main() {
  testParsePointValid();
  testParsePointRejects();
  testBlankOrComment();
  testToPlotter();
  testLines();
  return TEST_RESULT();
}
