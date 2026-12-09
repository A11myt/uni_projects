// Plotter-Logik ohne Arduino-Abhaengigkeit, damit sie auf dem PC getestet
// werden kann (tools/host-check/tests/plotter_logic_test.cpp). Der Sketch
// liest nur die Datei, ruft diese Funktionen auf und bewegt die Motoren.
#pragma once

namespace plotter {

struct Point {
  int x;
  int y;
};

// Liest eine Dezimalzahl ("0.25", "-1", ".5", "1.") ab p. Fuehrende
// Leerzeichen werden uebersprungen. Gibt false zurueck, wenn dort keine Zahl
// steht; sonst zeigt p danach hinter die Zahl.
inline bool parseNumber(const char *&p, float &value) {
  while (*p == ' ' || *p == '\t') p++;
  float sign = 1.0f;
  if (*p == '+' || *p == '-') {
    if (*p == '-') sign = -1.0f;
    p++;
  }
  bool digits = false;
  float result = 0.0f;
  while (*p >= '0' && *p <= '9') {
    result = result * 10.0f + (*p - '0');
    digits = true;
    p++;
  }
  if (*p == '.') {
    p++;
    float scale = 0.1f;
    while (*p >= '0' && *p <= '9') {
      result += (*p - '0') * scale;
      scale *= 0.1f;
      digits = true;
      p++;
    }
  }
  if (!digits) return false;
  value = sign * result;
  return true;
}

// Liest eine Zeile der Bilddatei: "x,y" (auf 0..1 normiert). Erlaubt
// Leerzeichen, Windows-Zeilenenden (\r) und Kommentare ab '#'.
// Gibt false fuer Leer-, Kommentar- und kaputte Zeilen zurueck; die soll der
// Aufrufer ueberspringen, statt den Stift in eine Ecke zu fahren.
inline bool parsePoint(const char *line, float &x, float &y) {
  const char *p = line;
  float px = 0.0f;
  float py = 0.0f;
  if (!parseNumber(p, px)) return false;
  while (*p == ' ' || *p == '\t') p++;
  if (*p != ',') return false;
  p++;
  if (!parseNumber(p, py)) return false;
  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
  if (*p != '\0' && *p != '#') return false;
  x = px;
  y = py;
  return true;
}

// true fuer Zeilen, die absichtlich nichts enthalten (leer, nur Leerzeichen
// oder Kommentar ab '#'). Alles andere, was parsePoint() ablehnt, ist kaputt.
inline bool isBlankOrComment(const char *line) {
  while (*line == ' ' || *line == '\t' || *line == '\r' || *line == '\n') line++;
  return *line == '\0' || *line == '#';
}

// Art einer Zeile der Bilddatei (siehe parseLine()).
enum LineKind {
  LINE_SKIP,     // leer oder Kommentar
  LINE_POINT,    // "x,y"
  LINE_PEN_UP,   // "up": Strich zu Ende, Stift anheben
  LINE_INVALID,  // kaputt, wird uebersprungen und gemeldet
};

// true, wenn die Zeile (ohne Leerzeichen, \r und Kommentar) genau das
// Schluesselwort ist. Gross-/Kleinschreibung ist egal.
inline bool isKeyword(const char *line, const char *word) {
  while (*line == ' ' || *line == '\t') line++;
  while (*word != '\0') {
    char c = *line;
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    if (c != *word) return false;
    line++;
    word++;
  }
  while (*line == ' ' || *line == '\t' || *line == '\r' || *line == '\n') line++;
  return *line == '\0' || *line == '#';
}

// Liest eine Zeile der Bilddatei. Neben "x,y" gibt es die Zeile "up": Sie
// beendet den aktuellen Strich, der Stift faehrt angehoben zum naechsten
// Punkt. Dateien ohne "up" sind ein einziger Strich (wie bisher).
inline LineKind parseLine(const char *line, float &x, float &y) {
  if (parsePoint(line, x, y)) return LINE_POINT;
  if (isBlankOrComment(line)) return LINE_SKIP;
  if (isKeyword(line, "up")) return LINE_PEN_UP;
  return LINE_INVALID;
}

// Entscheidet pro Punkt, ob der Stift dorthin faehrt (angehoben) oder zeichnet.
// Der erste Punkt eines Bildes und der erste Punkt nach "up" sind Fahrten:
// Stift hoch, hinfahren, Stift runter. Alle anderen Punkte werden gezeichnet.
enum MoveKind { MOVE_TRAVEL, MOVE_DRAW };

struct PenPlanner {
  bool strokeStart;
  int strokes;  // Anzahl begonnener Striche (fuer die Anzeige)
};

inline void beginPicture(PenPlanner &plan) {
  plan.strokeStart = true;
  plan.strokes = 0;
}

inline void penUpLine(PenPlanner &plan) { plan.strokeStart = true; }

inline MoveKind nextPoint(PenPlanner &plan) {
  if (plan.strokeStart) {
    plan.strokeStart = false;
    plan.strokes++;
    return MOVE_TRAVEL;
  }
  return MOVE_DRAW;
}

// Normierten Wert (0..1, wird begrenzt) auf 0..range Schritte abbilden.
inline int toSteps(float normalised, int range) {
  if (normalised < 0.0f) normalised = 0.0f;
  if (normalised > 1.0f) normalised = 1.0f;
  return static_cast<int>(normalised * range + 0.5f);
}

// Bildkoordinate (Ursprung oben links) in Plotter-Schritte (Ursprung unten
// links, y zeigt nach oben).
inline Point toPlotter(float x, float y, int width, int height) {
  Point point;
  point.x = toSteps(x, width);
  point.y = toSteps(1.0f - y, height);
  return point;
}

// Bresenham-Gerade von (x0, y0) nach (x1, y1). nextStep() liefert pro Aufruf
// einen Schritt (-1, 0 oder +1 je Achse), bis das Ziel erreicht ist. So
// faehrt der Stift eine echte Gerade statt erst diagonal und dann gerade.
struct LineStepper {
  int x;
  int y;
  int x1;
  int y1;
  int dx;
  int dy;
  int sx;
  int sy;
  int err;
};

inline void beginLine(LineStepper &line, int x0, int y0, int x1, int y1) {
  line.x = x0;
  line.y = y0;
  line.x1 = x1;
  line.y1 = y1;
  line.dx = x1 > x0 ? x1 - x0 : x0 - x1;
  line.dy = y1 > y0 ? y0 - y1 : y1 - y0;  // negativ, wie im Standard-Bresenham
  line.sx = x0 < x1 ? 1 : -1;
  line.sy = y0 < y1 ? 1 : -1;
  line.err = line.dx + line.dy;
}

// Gibt false zurueck, wenn die Gerade fertig ist (stepX/stepY sind dann 0).
inline bool nextStep(LineStepper &line, int &stepX, int &stepY) {
  stepX = 0;
  stepY = 0;
  if (line.x == line.x1 && line.y == line.y1) return false;
  // long: 2 * err passt bei grossen Zeichenflaechen nicht sicher in 16 Bit.
  const long e2 = 2L * line.err;
  if (e2 >= line.dy) {
    line.err += line.dy;
    line.x += line.sx;
    stepX = line.sx;
  }
  if (e2 <= line.dx) {
    line.err += line.dx;
    line.y += line.sy;
    stepY = line.sy;
  }
  return true;
}

// Anzahl der Schritte, die eine mit beginLine() begonnene Gerade braucht.
inline long lineSteps(const LineStepper &line) {
  const long ady = -static_cast<long>(line.dy);
  return line.dx > ady ? line.dx : ady;
}

// Trapez-Rampe fuer die Schrittzeit: Die ersten und letzten rampSteps
// Schritte einer Geraden gehen linear von startUs auf cruiseUs (halbe
// Periode in Mikrosekunden, also Zeit fuer HIGH bzw. LOW am STEP-Pin).
// Kurze Geraden erreichen cruiseUs nicht und bremsen frueher wieder ab.
struct Ramp {
  unsigned int startUs;
  unsigned int cruiseUs;
  unsigned int rampSteps;
};

inline unsigned int rampDelayUs(const Ramp &ramp, long index, long total) {
  if (ramp.rampSteps == 0 || ramp.cruiseUs >= ramp.startUs) return ramp.cruiseUs;
  long k = index;
  const long fromEnd = total - 1 - index;
  if (fromEnd < k) k = fromEnd;
  if (k < 0) k = 0;
  if (k >= static_cast<long>(ramp.rampSteps)) return ramp.cruiseUs;
  const unsigned long span = ramp.startUs - ramp.cruiseUs;
  return ramp.startUs - static_cast<unsigned int>(span * static_cast<unsigned long>(k) / ramp.rampSteps);
}

// Fortschritt in Prozent (0..100), z. B. aus Dateiposition und -groesse.
inline int progressPercent(unsigned long done, unsigned long total) {
  if (total == 0) return 100;
  if (done >= total) return 100;
  // done * 100 wuerde bei sehr grossen Dateien 32 Bit (AVR) ueberlaufen.
  if (total > 40000000UL) return static_cast<int>(done / (total / 100UL));
  return static_cast<int>(done * 100UL / total);
}

// Schreibt einen Fortschrittsbalken fuer das LCD nach out, z. B.
// "##########------ 63%" (width Zeichen Balken, dann " NNN%"), mit '\0'
// abgeschlossen. out muss mindestens width + 6 Zeichen fassen.
inline void progressBar(char *out, int width, int percent) {
  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;
  const int filled = percent * width / 100;
  int i = 0;
  for (; i < width; i++) out[i] = i < filled ? '#' : '-';
  out[i++] = ' ';
  out[i++] = percent >= 100 ? '1' : ' ';
  out[i++] = percent >= 10 ? static_cast<char>('0' + (percent / 10) % 10) : ' ';
  out[i++] = static_cast<char>('0' + percent % 10);
  out[i++] = '%';
  out[i] = '\0';
}

}  // namespace plotter
