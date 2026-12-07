
/* Stereo spectrum visualizer for an ESP32, spectrum shield, and 64x32 matrix.
   With AUTO_GAIN the bar height adapts to the loudness of the music; without
   it, DISPLAY_INPUT_MAX is the fixed level that fills a bar.
   A white peak marker sits on top of each bar and slowly falls back.
   COLOR_MODE picks one colour per channel or a green/yellow/red VU gradient. */
#include <Adafruit_GFX.h>
#include <P3RGB64x32MatrixPanel.h>
#include "AutoGain.h"
#include "BarColors.h"
#include "PeakHold.h"

P3RGB64x32MatrixPanel ledmatrix(14, 19, 21, 27, 25, 26, 15, 32, 33, 12, 16, 17, 18);

const uint8_t STROBE_PIN = 13;
const uint8_t RESET_PIN = 4;
const uint8_t RIGHT_CHANNEL_PIN = 34;
const uint8_t LEFT_CHANNEL_PIN = 39;
const uint8_t MATRIX_WIDTH = 64;
const uint8_t MATRIX_HEIGHT = 32;
const uint16_t DISPLAY_INPUT_MAX = 3000;
const uint16_t FRAME_INTERVAL_MS = 25;
const uint8_t BAR_WIDTH = 3;
const bool SHOW_PEAKS = true;
// true: full scale follows the loudest band (see AutoGain.h),
// false: fixed full scale DISPLAY_INPUT_MAX.
const bool AUTO_GAIN = true;
// BAR_COLOR_CHANNEL: left cyan, right orange.
// BAR_COLOR_LEVEL: green -> yellow -> red by height, like a VU meter.
const BarColorMode COLOR_MODE = BAR_COLOR_CHANNEL;

uint16_t rightLevels[7];
uint16_t leftLevels[7];
PeakHold rightPeaks[7];
PeakHold leftPeaks[7];
AutoGain gain;
unsigned long lastFrameAt = 0;

void readFrequencies() {
  digitalWrite(RESET_PIN, HIGH);
  delayMicroseconds(5);
  digitalWrite(RESET_PIN, LOW);
  digitalWrite(STROBE_PIN, LOW);
  delayMicroseconds(30);

  for (uint8_t band = 0; band < 7; band++) {
    rightLevels[band] = analogRead(RIGHT_CHANNEL_PIN);
    leftLevels[band] = analogRead(LEFT_CHANNEL_PIN);

    digitalWrite(STROBE_PIN, HIGH);
    delayMicroseconds(30);
    digitalWrite(STROBE_PIN, LOW);
    delayMicroseconds(30);
  }
}

void updateGain() {
  if (!AUTO_GAIN) return;
  uint16_t frameMax = 0;
  for (uint8_t band = 0; band < 7; band++) {
    if (leftLevels[band] > frameMax) frameMax = leftLevels[band];
    if (rightLevels[band] > frameMax) frameMax = rightLevels[band];
  }
  updateAutoGain(gain, frameMax);
}

uint8_t barHeight(uint16_t level) {
  const uint16_t fullScale = AUTO_GAIN ? gain.fullScale : DISPLAY_INPUT_MAX;
  return levelToHeight(level, fullScale, MATRIX_HEIGHT);
}

uint16_t toColor(Rgb4 c) { return ledmatrix.color444(c.r, c.g, c.b); }

void drawBar(uint8_t x, uint8_t height, PeakHold &peak, bool rightChannel) {
  if (height > 0) {
    if (COLOR_MODE == BAR_COLOR_CHANNEL) {
      const Rgb4 c = barRowColor(COLOR_MODE, rightChannel, 0, MATRIX_HEIGHT);
      ledmatrix.fillRect(x, MATRIX_HEIGHT - height, BAR_WIDTH, height, toColor(c));
    } else {
      for (uint8_t row = 0; row < height; row++) {
        const Rgb4 c = barRowColor(COLOR_MODE, rightChannel, row, MATRIX_HEIGHT);
        ledmatrix.drawFastHLine(x, MATRIX_HEIGHT - 1 - row, BAR_WIDTH, toColor(c));
      }
    }
  }
  if (!SHOW_PEAKS) return;
  updatePeak(peak, height);
  // Only draw the marker when it is above the bar, otherwise it would just
  // repaint the bar's top row.
  if (peak.height > height) {
    ledmatrix.drawFastHLine(x, MATRIX_HEIGHT - peak.height, BAR_WIDTH,
                            ledmatrix.color444(15, 15, 15));
  }
}

void drawSpectrum() {
  ledmatrix.fillScreen(ledmatrix.color444(0, 0, 0));

  for (uint8_t band = 0; band < 7; band++) {
    const uint8_t leftHeight = barHeight(leftLevels[band]);
    const uint8_t rightHeight = barHeight(rightLevels[band]);
    const uint8_t leftX = 4 + band * 8;
    const uint8_t rightX = leftX + 4;

    drawBar(leftX, leftHeight, leftPeaks[band], false);
    drawBar(rightX, rightHeight, rightPeaks[band], true);
  }
}

void setup() {
  Serial.begin(115200);
  ledmatrix.begin();
  ledmatrix.fillScreen(ledmatrix.color444(0, 0, 0));

  pinMode(STROBE_PIN, OUTPUT);
  pinMode(RESET_PIN, OUTPUT);
  pinMode(RIGHT_CHANNEL_PIN, INPUT);
  pinMode(LEFT_CHANNEL_PIN, INPUT);
  digitalWrite(STROBE_PIN, HIGH);
  digitalWrite(RESET_PIN, LOW);
  resetAutoGain(gain);
}

void loop() {
  const unsigned long now = millis();
  if (now - lastFrameAt < FRAME_INTERVAL_MS) {
    return;
  }

  lastFrameAt = now;
  readFrequencies();
  updateGain();
  drawSpectrum();
}
