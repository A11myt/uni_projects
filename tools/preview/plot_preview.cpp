// Renders an XY_Plotter picture file (.TXT, see XY_Plotter/README.md) to a
// PPM image on stdout, using the same logic as the sketch (PlotterLogic.h:
// parseLine, PenPlanner, toPlotter, LineStepper). Every motor step is
// simulated, so the image shows exactly the lines the plotter would draw:
// pen-down strokes dark, pen-up travel moves as a dashed red line.
// Statistics and an estimated drawing time go to stderr.
// Usage: plot_preview PICTURE.TXT [width height] > out.ppm   (see render.sh)
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "../../XY_Plotter/PlotterLogic.h"

// Timing of XY_Plotter.ino (keep in sync): every Bresenham step takes two
// half periods from the ramp, both motors step at the same time.
const plotter::Ramp DRAW_RAMP = {2000, 2000, 0};
const plotter::Ramp TRAVEL_RAMP = {2000, 1000, 100};
const int PEN_SETTLE_MS = 250;

// One image pixel per SCALE motor steps, plus a margin around the area.
const int SCALE = 2;
const int MARGIN = 16;

struct Rgb {
  unsigned char r, g, b;
};
const Rgb PAPER = {250, 248, 240};
const Rgb FRAME = {200, 200, 195};
const Rgb INK = {25, 35, 85};
const Rgb TRAVEL = {220, 70, 60};

struct Image {
  int w, h;
  std::vector<Rgb> px;
  void set(int x, int y, Rgb c) {
    if (x >= 0 && x < w && y >= 0 && y < h) px[y * w + x] = c;
  }
};

struct Sim {
  Image img;
  int areaW, areaH;
  int x = 0, y = 0;  // pen position in steps, origin bottom left
  bool penDown = false;
  long drawSteps = 0, travelSteps = 0, penMoves = 0;
  double micros = 0;
  long travelDash = 0;

  void plot() {
    const int ix = MARGIN + x / SCALE;
    const int iy = MARGIN + (areaH - y) / SCALE;
    if (penDown) {
      img.set(ix, iy, INK);
      img.set(ix + 1, iy, INK);
      img.set(ix, iy + 1, INK);
      img.set(ix + 1, iy + 1, INK);
    } else if ((travelDash++ / (6 * SCALE)) % 2 == 0 && img.px[iy * img.w + ix].r != INK.r) {
      img.set(ix, iy, TRAVEL);
    }
  }

  // Same as moveTo() in the sketch: clamp, then walk the Bresenham line.
  void moveTo(int tx, int ty) {
    tx = tx < 0 ? 0 : (tx > areaW ? areaW : tx);
    ty = ty < 0 ? 0 : (ty > areaH ? areaH : ty);
    plotter::LineStepper line;
    plotter::beginLine(line, x, y, tx, ty);
    const long total = plotter::lineSteps(line);
    const plotter::Ramp &ramp = penDown ? DRAW_RAMP : TRAVEL_RAMP;
    int sx = 0, sy = 0;
    long index = 0;
    while (plotter::nextStep(line, sx, sy)) {
      x += sx;
      y += sy;
      micros += 2.0 * plotter::rampDelayUs(ramp, index++, total);
      (penDown ? drawSteps : travelSteps)++;
      plot();
    }
  }

  void pen(bool down) {
    if (penDown == down) return;
    penDown = down;
    penMoves++;
  }
};

int main(int argc, char **argv) {
  if (argc != 2 && argc != 4) {
    std::fprintf(stderr, "usage: %s PICTURE.TXT [width height] > out.ppm\n", argv[0]);
    return 2;
  }
  Sim sim;
  sim.areaW = argc == 4 ? std::atoi(argv[2]) : 1189;  // width/height in XY_Plotter.ino
  sim.areaH = argc == 4 ? std::atoi(argv[3]) : 820;
  if (sim.areaW <= 0 || sim.areaH <= 0 || sim.areaW > 20000 || sim.areaH > 20000) {
    std::fprintf(stderr, "bad drawing area\n");
    return 2;
  }
  FILE *file = std::fopen(argv[1], "r");
  if (!file) {
    std::perror(argv[1]);
    return 1;
  }

  Image &img = sim.img;
  img.w = sim.areaW / SCALE + 2 * MARGIN + 2;
  img.h = sim.areaH / SCALE + 2 * MARGIN + 2;
  img.px.assign(static_cast<size_t>(img.w) * img.h, PAPER);
  for (int i = 0; i <= sim.areaW / SCALE + 1; i++) {
    img.set(MARGIN + i, MARGIN, FRAME);
    img.set(MARGIN + i, MARGIN + sim.areaH / SCALE + 1, FRAME);
  }
  for (int i = 0; i <= sim.areaH / SCALE + 1; i++) {
    img.set(MARGIN, MARGIN + i, FRAME);
    img.set(MARGIN + sim.areaW / SCALE + 1, MARGIN + i, FRAME);
  }

  // Same loop as drawPic() in the sketch.
  plotter::PenPlanner plan;
  plotter::beginPicture(plan);
  char line[256];
  int lineNumber = 0, invalid = 0, points = 0;
  while (std::fgets(line, sizeof line, file)) {
    lineNumber++;
    float px = 0, py = 0;
    const plotter::LineKind kind = plotter::parseLine(line, px, py);
    if (kind == plotter::LINE_PEN_UP) plotter::penUpLine(plan);
    if (kind == plotter::LINE_INVALID) {
      invalid++;
      std::fprintf(stderr, "skipping line %d\n", lineNumber);
    }
    if (kind != plotter::LINE_POINT) continue;
    points++;
    const plotter::Point target = plotter::toPlotter(px, py, sim.areaW, sim.areaH);
    if (plotter::nextPoint(plan) == plotter::MOVE_TRAVEL) {
      sim.pen(false);
      sim.moveTo(target.x, target.y);
      sim.pen(true);
    } else {
      sim.moveTo(target.x, target.y);
    }
  }
  std::fclose(file);
  sim.pen(false);
  sim.moveTo(0, 0);  // goHome()

  const long ms = static_cast<long>(sim.micros / 1000) + sim.penMoves * PEN_SETTLE_MS;
  std::fprintf(stderr,
               "%d points, %d strokes, %d invalid lines\n"
               "drawing %ld steps, pen-up travel %ld steps\n"
               "estimated time %ld min %ld s\n",
               points, plan.strokes, invalid, sim.drawSteps, sim.travelSteps, ms / 60000,
               (ms / 1000) % 60);

  std::printf("P6\n%d %d\n255\n", img.w, img.h);
  std::fwrite(img.px.data(), sizeof(Rgb), img.px.size(), stdout);
  return points > 0 ? 0 : 1;
}
