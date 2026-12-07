#pragma once
#include "Arduino.h"
class File {
 public:
  operator bool() const { return false; }
  int available() { return 0; }
  unsigned long size() { return 0; }
  unsigned long position() { return 0; }
  String readStringUntil(char) { return String(); }
  void close() {}
  bool isDirectory() { return false; }
  const char *name() { return ""; }
  File openNextFile() { return File(); }
  void rewindDirectory() {}
};
struct SDClass {
  bool begin(int) { return true; }
  bool exists(const String &) { return false; }
  File open(const String &, int = 0) { return File(); }
};
extern SDClass SD;
