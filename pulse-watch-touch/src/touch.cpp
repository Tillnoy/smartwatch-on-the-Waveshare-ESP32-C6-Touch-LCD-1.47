#include "touch.h"
#include "config.h"
#include "power.h"
#include <Wire.h>

// ====================== ТАЧ AXS5106L ======================
TouchEvent tEvent = TE_NONE;
int16_t    tEvX = 0, tEvY = 0;
int16_t    tNowX = 0, tNowY = 0, tStartX = 0, tStartY = 0;   // текущее касание (для прокрутки списков)
bool       touchDown = false;          // палец сейчас на экране
bool       touchWakeSwallow = false;   // касание разбудило экран - жесты игнорируем
bool       touchDebug = false;

static bool touchReadRaw(uint8_t &n, uint16_t &rx, uint16_t &ry) {
  uint8_t d[14];
  Wire.beginTransmission(AXS_ADDR);
  Wire.write(AXS_REG_DATA);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((uint8_t)AXS_ADDR, (size_t)14, true) != 14) return false;
  for (int i = 0; i < 14; i++) d[i] = Wire.read();
  n  = d[1];
  rx = ((uint16_t)(d[2] & 0x0F) << 8) | d[3];
  ry = ((uint16_t)(d[4] & 0x0F) << 8) | d[5];
  return true;
}

static void mapTouch(uint16_t rx, uint16_t ry, int16_t &x, int16_t &y) {
#if ROTATION == 3
  x = SCR_W - 1 - (int16_t)ry;
  y = SCR_H - 1 - (int16_t)rx;
#else
  x = (int16_t)ry;
  y = (int16_t)rx;
#endif
  x = constrain(x, 0, SCR_W - 1);
  y = constrain(y, 0, SCR_H - 1);
}

void touchInit() {
  pinMode(PIN_TP_INT, INPUT);
  pinMode(PIN_TP_RST, OUTPUT);
  digitalWrite(PIN_TP_RST, LOW);  delay(200);
  digitalWrite(PIN_TP_RST, HIGH); delay(300);
  uint8_t id[3] = {0};
  Wire.beginTransmission(AXS_ADDR);
  Wire.write(AXS_REG_ID);
  if (Wire.endTransmission() == 0 && Wire.requestFrom((uint8_t)AXS_ADDR, (size_t)3, true) == 3) {
    for (int i = 0; i < 3; i++) id[i] = Wire.read();
    Serial.printf("Touch AXS5106L ID: %02X %02X %02X\n", id[0], id[1], id[2]);
  } else {
    Serial.println("Touch: нет ответа по I2C (0x63)");
  }
}

// ~50 раз в секунду: собирает жесты из координат касания
void touchPoll(uint32_t now) {
  static uint32_t lastPoll = 0, t0 = 0;
  static bool longFired = false;
  static int16_t sx = 0, sy = 0, lx = 0, ly = 0;
  static uint8_t zeroCnt = 0;
  if (now - lastPoll < 20) return;
  lastPoll = now;

  uint8_t n; uint16_t rx, ry;
  if (!touchReadRaw(n, rx, ry)) return;

  if (n > 0 && n <= 5) {
    int16_t x, y; mapTouch(rx, ry, x, y);
    zeroCnt = 0;
    lastActivityMs = now;
    tNowX = x; tNowY = y;
    if (!touchDown) {
      tStartX = x; tStartY = y;
      touchDown = true; sx = lx = x; sy = ly = y; t0 = now; longFired = false;
      touchWakeSwallow = !displayOn || (wakeAtMs && now - wakeAtMs < 700);   // касание, разбудившее плату, жестом не считаем
      if (!displayOn) displayWake();
      if (touchDebug) Serial.printf("touch down %d,%d\n", x, y);
    } else {
      lx = x; ly = y;
    }
    if (!longFired && !touchWakeSwallow && now - t0 > LONG_PRESS_MS &&
        abs(lx - sx) < 20 && abs(ly - sy) < 20) {
      longFired = true; tEvent = TE_LONG; tEvX = lx; tEvY = ly;
    }
  } else if (touchDown && ++zeroCnt >= 2) {          // палец убрали
    touchDown = false;
    if (!longFired && !touchWakeSwallow) {
      int dx = lx - sx, dy = ly - sy;
      uint32_t dt = now - t0;
      if (abs(dx) > 45 && abs(dx) > abs(dy) * 3 / 2)       tEvent = (dx < 0) ? TE_SWIPE_L : TE_SWIPE_R;
      else if (abs(dy) > 35 && abs(dy) > abs(dx) * 3 / 2)  tEvent = (dy < 0) ? TE_SWIPE_U : TE_SWIPE_D;
      else if (dt < 600 && abs(dx) < 25 && abs(dy) < 25)   tEvent = TE_TAP;
      tEvX = lx; tEvY = ly;
    }
    if (touchDebug) Serial.printf("touch up  dx=%d dy=%d ev=%d\n", lx - sx, ly - sy, (int)tEvent);
    touchWakeSwallow = false;
  }
}

