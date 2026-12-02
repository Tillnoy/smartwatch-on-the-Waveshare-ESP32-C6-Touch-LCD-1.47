#pragma once
// Сон экрана и всей платы, кнопка BOOT.
#include <Arduino.h>
extern bool     displayOn;
extern uint32_t wakeAtMs, lastActivityMs, sleepStartMs;
void displayWake();
void displaySleep();
void sleepNow();
void bootButtonPoll(uint32_t now);
void powerUpdate(uint32_t now);            // авто-сон по бездействию, пробуждение движением
