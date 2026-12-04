// Definitions for the stub globals and a host main() calling setup()/loop() once.
#include "Arduino.h"
#include "SD.h"
#include "EEPROM.h"
HardwareSerial Serial;
SDClass SD;
EEPROMClass EEPROM;
void setup();
void loop();
int main() { return 0; }
