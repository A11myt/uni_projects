// Minimal Arduino API stubs so sketches can be syntax-checked with a host
// compiler. Behaviour is NOT emulated; this only catches compile errors.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <string>

#define PROGMEM
#define F(s) (s)
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define FILE_READ 0
enum { A0 = 14, A1, A2, A3, A4, A5, A6, A7 };
typedef uint8_t byte;
typedef bool boolean;

inline uint8_t pgm_read_byte(const void *p) { return *(const uint8_t *)p; }
inline void pinMode(uint8_t, uint8_t) {}
inline void digitalWrite(uint8_t, uint8_t) {}
inline int digitalRead(uint8_t) { return 0; }
inline int analogRead(uint8_t) { return 0; }
inline unsigned long millis() { return 0; }
inline void delay(unsigned long) {}
inline void delayMicroseconds(unsigned int) {}
inline long random(long) { return 0; }
inline long random(long, long) { return 0; }
inline void randomSeed(unsigned long) {}
inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
template <class T, class L, class H> T constrain(T x, L lo, H hi) { return x < lo ? lo : (x > hi ? hi : x); }

class String : public std::string {
 public:
  String(const char *s = "") : std::string(s) {}
  String(const std::string &s) : std::string(s) {}
  String(int v) : std::string(std::to_string(v)) {}
  String &operator+=(const char *s) { append(s); return *this; }
  String &operator+=(const String &s) { append(s); return *this; }
  String &operator+=(int v) { append(std::to_string(v)); return *this; }
  String &operator+=(char c) { push_back(c); return *this; }
  bool endsWith(const String &s) const { return size() >= s.size() && compare(size() - s.size(), s.size(), s) == 0; }
  void toUpperCase() { for (auto &c : *this) c = toupper(c); }
  void trim() {}
  double toDouble() const { return atof(c_str()); }
};

struct HardwareSerial {
  void begin(unsigned long) {}
  template <class T> void print(const T &) {}
  template <class T> void println(const T &) {}
  template <class T> void print(const T &, int) {}
  template <class T> void println(const T &, int) {}
  void println() {}
};
extern HardwareSerial Serial;
