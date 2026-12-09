#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include "PlotterLogic.h"

LiquidCrystal_I2C lcd(0x27, 20, 4);

int xPin = 500;
int yPin = 500;
int button = 500;
int menu = 1;
const int MENU_ENTRIES = 4;
const int chipSelect = 10;
const int height = 820;   // Zeichenbereich in Schritten (Y)
const int width = 1189;   // Zeichenbereich in Schritten (X)
int xPos = 0;
int yPos = 0;

//stepper setup
const int stepPinY = 6;
const int dirPinY = 5;
const int stepPinX = 4;
const int dirPinX = 3;
const int enaPin = 7;
const int Speed = 2;      // halbe Schrittperiode in ms fuer Joystick-Modi und Rahmen

// Schrittzeiten fuer Bilder (halbe Periode in Mikrosekunden, siehe Ramp in
// PlotterLogic.h): {Start, Reisegeschwindigkeit, Rampenlaenge in Schritten}.
// Zeichnen: konstant wie bisher (2 ms). Leerfahrten mit gehobenem Stift
// beschleunigen in 100 Schritten auf 1 ms. Verliert der Motor dabei
// Schritte, den mittleren Wert von TRAVEL_RAMP erhoehen.
// tools/preview/plot_preview.cpp nutzt dieselben Werte (gleich halten).
const plotter::Ramp DRAW_RAMP = {2000, 2000, 0};
const plotter::Ramp TRAVEL_RAMP = {2000, 1000, 100};

// Stifthub per Servo. Ohne Servo HAS_PEN_SERVO = false setzen: Dann zeichnet
// der Stift auch die Fahrten zwischen zwei Strichen (wie frueher).
const bool HAS_PEN_SERVO = true;
const int PEN_SERVO_PIN = 9;
const int PEN_UP_ANGLE = 90;     // Winkel, bei dem der Stift das Papier nicht beruehrt
const int PEN_DOWN_ANGLE = 30;   // Winkel, bei dem der Stift aufliegt
const int PEN_SETTLE_MS = 250;   // Wartezeit, bis der Servo seine Position erreicht hat
Servo penServo;
bool penIsDown = false;

// Abbruch beim Zeichnen eines Bildes: moveTo() fragt alle ABORT_CHECK_STEPS
// Schritte den Button ab, solange abortEnabled gesetzt ist.
const int ABORT_CHECK_STEPS = 64;
bool abortEnabled = false;
bool abortRequested = false;

// Joystick-Schwellen (analogRead 0..1023)
const int JOY_UP = 1000;
const int JOY_DOWN = 20;

// Vorwaertsdeklarationen (die Arduino-IDE erzeugt sie automatisch,
// normale C++-Compiler nicht)
void updateMenu();
void execute();
void freeDraw();
void analytics();
void fileMenu();
void drawPic(const String &fileName);
void moveTo(int x, int y);
void stepMotors(int stepX, int stepY, unsigned int halfPeriodUs);
void goHome();
void outline();
void right(int steps);
void left(int steps);
void up(int steps);
void down(int steps);
void waitForButtonRelease();
void penUp();
void penDown();
void showProgress(int percent);

void setup()
{
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  updateMenu();

  if (HAS_PEN_SERVO) {
    penServo.attach(PEN_SERVO_PIN);
    penServo.write(PEN_UP_ANGLE);
    delay(PEN_SETTLE_MS);
  }

  pinMode(enaPin, OUTPUT);
  digitalWrite(enaPin, HIGH);

  pinMode(stepPinX, OUTPUT);
  pinMode(dirPinX, OUTPUT);
  digitalWrite(dirPinX, HIGH);
  digitalWrite(stepPinX, LOW);

  pinMode(stepPinY, OUTPUT);
  pinMode(dirPinY, OUTPUT);
  digitalWrite(dirPinY, HIGH);
  digitalWrite(stepPinY, LOW);

  //versuche die SD-Karte zu initialisieren
  if (!SD.begin(chipSelect)) {
    Serial.println(F("Card failed or not present"));
    return;
  }

  Serial.println(F("card initialized."));
  outline();
}

void loop() //liest die Werte vom Joystick aus und setzt Variable fuer den Menueeintrag
{
  yPin = analogRead(A0);
  xPin = analogRead(A1);
  button = analogRead(A2);

  if (button == 0) {
    waitForButtonRelease();
    execute();
    updateMenu();
    waitForButtonRelease();
  }

  if (yPin >= JOY_UP) {
    menu--;
    updateMenu();
    delay(200);
  } else if (yPin <= JOY_DOWN) {
    menu++;
    updateMenu();
    delay(200);
  }
}

void waitForButtonRelease()
{
  while (analogRead(A2) == 0) {}
  delay(50); // entprellen
}

void updateMenu() //Aktualisiert die Anzeige, wenn ein neuer Menueeintrag ausgewaehlt wurde
{
  menu = constrain(menu, 1, MENU_ENTRIES);

  lcd.clear();
  lcd.print(menu == 1 ? F(">Zufalliges Raster<") : F("Zufalliges Raster"));
  lcd.setCursor(0, 1);
  lcd.print(menu == 2 ? F(">Freies Malen<") : F("Freies Malen"));
  lcd.setCursor(0, 2);
  lcd.print(menu == 3 ? F(">Joystick Analyse<") : F("Joystick Analyse"));
  lcd.setCursor(0, 3);
  lcd.print(menu == 4 ? F(">Bild<") : F("Bild"));
}

void execute() //fuehrt ausgewaehlten Menueeintrag aus, wenn der Button gedrueckt wird
{
  switch (menu)
  {
    case 1:
      // "Zufaelliges Raster" ist noch nicht implementiert
      break;

    case 2:
      freeDraw();
      break;

    case 3:
      analytics();
      break;

    case 4:
      fileMenu();
      break;
  }
}

void freeDraw()
{
  penDown();
  while (analogRead(A2) > 0)
  {
    while (analogRead(A1) > 520)
    {
      right(1);
      delay(500 / (analogRead(A1) / 2));
      if (analogRead(A0) > 500)
      { up(1);
        delay(500 / (analogRead(A0) / 2));
      }
      else if (analogRead(A0) < 480)
      { down(1);
        delay((analogRead(A0) * 2) / 500);
      }
    }

    while (analogRead(A1) < 510)
    {
      left(1);
      delay((analogRead(A1) * 2) / 500);
      if (analogRead(A0) > 500)
      { up(1);
        delay(500 / (analogRead(A0) / 2));
      }
      else if (analogRead(A0) < 480)
      { down(1);
        delay((analogRead(A0) * 2) / 500);
      }
    }
    while (analogRead(A0) > 490)
    {
      up(1);
      delay(500 / (analogRead(A0) / 2));
      if (analogRead(A1) > 520)
      { right(1);
        delay(500 / (analogRead(A1) / 2));
      }
      else if (analogRead(A1) < 510)
      { left(1);
        delay((analogRead(A1) * 2) / 500);
      }
    }

    while (analogRead(A0) < 475)
    {
      down(1);
      delay((analogRead(A0) * 2) / 500);
      if (analogRead(A1) > 520)
      { right(1);
        delay(500 / (analogRead(A1) / 2));
      }
      else if (analogRead(A1) < 510)
      { left(1);
        delay((analogRead(A1) * 2) / 500);
      }
    }
  }
  goHome();
  delay(300);
}

void analytics() //zeichnet ein Achsenkreuz und folgt danach der absoluten Joystick-Position
{
  penDown();
  up(height / 2);
  right(width / 4);
  up(30);
  down(60);
  up(30);
  right(width / 4);
  up(30);
  down(60);
  up(30);
  right(width / 4);
  up(30);
  down(60);
  up(30);
  right(width / 4);
  up(height / 2);
  left(width / 2);
  down(height / 4);
  left(30);
  right(60);
  left(30);
  down(height / 4);
  left(30);
  right(60);
  left(30);
  down(height / 4);
  left(30);
  right(60);
  left(30);
  down(height / 4);
  up(height / 2);

  // Joystick-Ausschlag (0..1023) auf den Zeichenbereich abbilden.
  // Vorher wurde hier mit Ganzzahlen geteilt (xPos/width), das ergab
  // immer 0, der Stift hat sich also nie bewegt.
  while (analogRead(A2) > 0)
  {
    const int targetX = map(analogRead(A1), 0, 1023, 0, width);
    const int targetY = map(analogRead(A0), 0, 1023, 0, height);
    if (xPos < targetX) right(1);
    else if (xPos > targetX) left(1);
    if (yPos < targetY) up(1);
    else if (yPos > targetY) down(1);
  }
  goHome();
}

// Laedt den Namen der n-ten .TXT-Datei im Wurzelverzeichnis der SD-Karte.
// Gibt false zurueck, wenn es weniger Dateien gibt. Die Namen werden nicht
// zwischengespeichert, damit der Arduino Uno nicht zu wenig RAM hat.
bool nthPictureFile(int n, String &name)
{
  File root = SD.open("/");
  if (!root) return false;
  int index = 0;
  bool found = false;
  while (true) {
    File entry = root.openNextFile();
    if (!entry) break;
    String entryName = entry.name();
    entryName.toUpperCase();
    const bool isPicture = !entry.isDirectory() && entryName.endsWith(".TXT");
    entry.close();
    if (isPicture) {
      if (index == n) {
        name = entryName;
        found = true;
        break;
      }
      index++;
    }
  }
  root.close();
  return found;
}

// Untermenue "Bild": Eintrag 0 ist "Zurueck", danach die .TXT-Dateien.
// Joystick hoch/runter waehlt, Button startet bzw. geht zurueck.
void fileMenu()
{
  int selected = 0;
  bool redraw = true;

  while (true)
  {
    if (redraw) {
      const int first = (selected / 4) * 4; // 4 Zeilen pro Seite
      lcd.clear();
      for (int line = 0; line < 4; line++) {
        const int entry = first + line;
        String label;
        if (entry == 0) {
          label = "Zurueck";
        } else if (!nthPictureFile(entry - 1, label)) {
          break;
        }
        lcd.setCursor(0, line);
        lcd.print(entry == selected ? ">" : " ");
        lcd.print(label);
      }
      redraw = false;
    }

    yPin = analogRead(A0);
    button = analogRead(A2);

    if (button == 0) {
      waitForButtonRelease();
      if (selected == 0) return;
      String fileName;
      if (nthPictureFile(selected - 1, fileName)) {
        lcd.clear();
        lcd.print(F("Zeichne "));
        lcd.print(fileName);
        drawPic(fileName);
      }
      redraw = true;
    } else if (yPin >= JOY_UP && selected > 0) {
      selected--;
      redraw = true;
      delay(200);
    } else if (yPin <= JOY_DOWN) {
      String dummy;
      if (nthPictureFile(selected, dummy)) { // gibt es einen naechsten Eintrag?
        selected++;
        redraw = true;
      }
      delay(200);
    }
  }
}

void drawPic(const String &fileName) //Oeffnet die Textdatei und malt Inhalt anhand der auf 1 normierten Koordinaten (basiert auf Code von S. Boehning)
{
  File dataFile = SD.open(fileName);
  if (dataFile) {
    Serial.println(F("file is available"));
    int lineNumber = 0;
    int skipped = 0;
    plotter::PenPlanner plan;
    plotter::beginPicture(plan);
    const unsigned long fileSize = dataFile.size();
    int shownPercent = -1;
    abortRequested = false;
    abortEnabled = true;
    lcd.setCursor(0, 3);
    lcd.print(F("Button: Abbruch"));

    //lese die Datei Zeile fuer Zeile ("x,y" oder "up"); Leer-, Kommentar- und
    //kaputte Zeilen werden uebersprungen statt den Stift in eine Ecke zu fahren
    while (dataFile.available() && !abortRequested) {
      const String line = dataFile.readStringUntil('\n');
      lineNumber++;
      // Fortschritt nur bei Aenderung schreiben, das LCD ist langsam.
      const int percent = plotter::progressPercent(dataFile.position(), fileSize);
      if (percent != shownPercent) {
        showProgress(percent);
        shownPercent = percent;
      }
      float x = 0;
      float y = 0;
      const plotter::LineKind kind = plotter::parseLine(line.c_str(), x, y);
      if (kind == plotter::LINE_PEN_UP) {
        plotter::penUpLine(plan);
        continue;
      }
      if (kind != plotter::LINE_POINT) {
        if (kind == plotter::LINE_INVALID) {
          skipped++;
          Serial.print(F("skipping line "));
          Serial.println(lineNumber);
        }
        continue;
      }
      const plotter::Point target = plotter::toPlotter(x, y, width, height);
      if (plotter::nextPoint(plan) == plotter::MOVE_TRAVEL) {
        penUp();
        moveTo(target.x, target.y);
        if (!abortRequested) penDown();
      } else {
        moveTo(target.x, target.y);
      }
    }
    dataFile.close();
    abortEnabled = false;
    lcd.setCursor(0, 3);
    if (abortRequested) {
      lcd.print(F("Abgebrochen        "));
      Serial.println(F("aborted"));
      waitForButtonRelease();
    } else {
      showProgress(100);
      lcd.print(F("Fertig             "));
    }
    if (skipped > 0) {
      lcd.setCursor(0, 1);
      lcd.print(skipped);
      lcd.print(F(" Zeilen ungueltig"));
    }
    delay(2000); // sonst ueberschreibt das Dateimenue die Meldung sofort
  }
  else {
    Serial.print(F("error opening "));
    Serial.println(fileName);
  }
  goHome();
}

// Faehrt auf einer Geraden (Bresenham, siehe PlotterLogic.h) zu x/y.
// Ziele ausserhalb des Zeichenbereichs werden auf den Rand begrenzt.
// Beide Motoren machen ihren Schritt gleichzeitig; die Schrittzeit kommt aus
// der Rampe (Leerfahrt oder Zeichnen, je nach Stiftstellung).
void moveTo(int x, int y)
{
  x = constrain(x, 0, width);
  y = constrain(y, 0, height);
  plotter::LineStepper line;
  plotter::beginLine(line, xPos, yPos, x, y);
  const long total = plotter::lineSteps(line);
  const plotter::Ramp &ramp = (HAS_PEN_SERVO && !penIsDown) ? TRAVEL_RAMP : DRAW_RAMP;
  int stepX = 0;
  int stepY = 0;
  long index = 0;
  while (plotter::nextStep(line, stepX, stepY))
  {
    if (abortEnabled && index % ABORT_CHECK_STEPS == 0 && analogRead(A2) == 0) {
      abortRequested = true;
      return; // der Aufrufer hebt den Stift und faehrt nach Hause
    }
    stepMotors(stepX, stepY, plotter::rampDelayUs(ramp, index, total));
    index++;
  }
}

// Fortschrittsbalken in Zeile 3 des LCD, z. B. "#########------  63%".
void showProgress(int percent)
{
  char bar[21];
  plotter::progressBar(bar, 15, percent);
  lcd.setCursor(0, 2);
  lcd.print(bar);
}

// Ein Schritt je Achse (-1, 0, +1), beide STEP-Pins gleichzeitig.
void stepMotors(int stepX, int stepY, unsigned int halfPeriodUs)
{
  digitalWrite(enaPin, HIGH);
  if (stepX != 0) digitalWrite(dirPinX, stepX > 0 ? HIGH : LOW);
  if (stepY != 0) digitalWrite(dirPinY, stepY > 0 ? HIGH : LOW);
  if (stepX != 0) digitalWrite(stepPinX, HIGH);
  if (stepY != 0) digitalWrite(stepPinY, HIGH);
  delayMicroseconds(halfPeriodUs);
  digitalWrite(stepPinX, LOW);
  digitalWrite(stepPinY, LOW);
  delayMicroseconds(halfPeriodUs);
  xPos += stepX;
  yPos += stepY;
}

// Faehrt mit angehobenem Stift zum Ursprung.
void goHome()
{
  penUp();
  moveTo(0, 0);
}

void penUp()
{
  if (!HAS_PEN_SERVO || !penIsDown) return;
  penServo.write(PEN_UP_ANGLE);
  delay(PEN_SETTLE_MS);
  penIsDown = false;
}

void penDown()
{
  if (!HAS_PEN_SERVO || penIsDown) return;
  penServo.write(PEN_DOWN_ANGLE);
  delay(PEN_SETTLE_MS);
  penIsDown = true;
}

//Stepper Bewegungsrichtungen. Jede Funktion bleibt am Rand des
//Zeichenbereichs stehen, damit der Schlitten nicht gegen den Anschlag faehrt.
void step(int stepPin)
{
  digitalWrite(stepPin, HIGH);
  delay(Speed);
  digitalWrite(stepPin, LOW);
  delay(Speed);
}

void right(int steps)
{
  digitalWrite(enaPin, HIGH);
  digitalWrite(dirPinX, HIGH);
  for (int x = 0; x < steps && xPos < width; x++) {
    step(stepPinX);
    xPos++;
  }
}

void left(int steps)
{
  digitalWrite(enaPin, HIGH);
  digitalWrite(dirPinX, LOW);
  for (int x = 0; x < steps && xPos > 0; x++) {
    step(stepPinX);
    xPos--;
  }
}

void up(int steps)
{
  digitalWrite(enaPin, HIGH);
  digitalWrite(dirPinY, HIGH);
  for (int x = 0; x < steps && yPos < height; x++) {
    step(stepPinY);
    yPos++;
  }
}

void down(int steps)
{
  digitalWrite(enaPin, HIGH);
  digitalWrite(dirPinY, LOW);
  for (int x = 0; x < steps && yPos > 0; x++) {
    step(stepPinY);
    yPos--;
  }
}

void outline()  //Zeichnet Rahmen um Zeichenbereich
{
  penDown();
  up(height);
  right(width);
  down(height);
  left(width);
  penUp();
}
