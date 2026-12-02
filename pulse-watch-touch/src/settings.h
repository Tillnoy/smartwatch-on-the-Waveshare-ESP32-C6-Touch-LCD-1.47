#pragma once
// Пользовательские настройки (меню Settings), хранятся во flash.
#include <Arduino.h>
extern const uint8_t  BRIGHT[4];
extern const uint16_t TIMEOUT_S[5];
extern int8_t brightIdx, timeoutIdx;
extern bool   setSeconds;                  // показывать секунды на часах
extern bool   setSdLog;                    // писать журнал пульса на SD
extern bool   setRaise;                    // просыпаться при подъёме руки (только SLEEP_MODE 0)
extern bool   setWifi;                     // Wi-Fi включён
extern bool   setBle;                      // Bluetooth включён
void settingsLoad();
void settingsSave();
uint32_t sleepTimeoutMs();
