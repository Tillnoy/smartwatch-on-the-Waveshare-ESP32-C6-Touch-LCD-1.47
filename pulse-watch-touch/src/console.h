#pragma once
// Консоль: ASCII-график и команды (i, g, s, m, t).
#include <Arduino.h>
extern uint8_t serialMode;
void serialGraphOut();
void handleSerialCmd();
