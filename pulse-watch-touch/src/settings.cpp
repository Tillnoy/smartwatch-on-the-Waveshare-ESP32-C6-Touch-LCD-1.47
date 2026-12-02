#include "settings.h"
#include "config.h"
#include <Preferences.h>

// ====================== НАСТРОЙКИ (сохраняются во flash) ======================
static Preferences prefs;
const uint8_t  BRIGHT[4]    = {25, 80, 160, 255};
const uint16_t TIMEOUT_S[5] = {10, 20, 30, 60, 120};
int8_t brightIdx  = 2;
int8_t timeoutIdx = 1;
bool   setSeconds = true;     // показывать секунды на часах
bool   setSdLog   = true;     // писать журнал пульса на SD
bool   setRaise   = true;
bool   setWifi    = true;
bool   setBle     = false;    // Bluetooth по умолчанию выключен

void settingsLoad() {
  prefs.begin("watch", true);
  brightIdx  = constrain((int)prefs.getUChar("bri", 2), 0, 3);
  timeoutIdx = constrain((int)prefs.getUChar("tmo", 1), 0, 4);
  setSeconds = prefs.getBool("sec", true);
  setSdLog   = prefs.getBool("sdl", true);
  setRaise   = prefs.getBool("rse", true);
  setWifi    = prefs.getBool("wifi", true);
  setBle     = prefs.getBool("ble", false);
  prefs.end();
}
void settingsSave() {
  prefs.begin("watch", false);
  prefs.putUChar("bri", brightIdx);
  prefs.putUChar("tmo", timeoutIdx);
  prefs.putBool("sec", setSeconds);
  prefs.putBool("sdl", setSdLog);
  prefs.putBool("rse", setRaise);
  prefs.putBool("wifi", setWifi);
  prefs.putBool("ble", setBle);
  prefs.end();
}
uint32_t sleepTimeoutMs() { return (uint32_t)TIMEOUT_S[timeoutIdx] * 1000UL; }

