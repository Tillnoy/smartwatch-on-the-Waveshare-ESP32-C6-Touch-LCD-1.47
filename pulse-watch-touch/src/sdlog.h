#pragma once
// SD-карта: журнал пульса.
#include <Arduino.h>
extern bool     sdOk;
extern uint32_t sdLogged;
extern char     sdInfo[24];
bool sdMount();
void sdTodayName(char *dst, size_t n);
void sdLogTick(uint32_t now);
