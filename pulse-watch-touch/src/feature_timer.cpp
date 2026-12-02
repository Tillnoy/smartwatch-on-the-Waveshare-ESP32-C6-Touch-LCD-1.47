#include "apps.h"
#include "ui.h"
#include "display.h"
#include "power.h"

// Таймер: пресеты по касанию на цифры, старт/пауза и сброс. Работает, пока экран не уснул
// (идущий таймер сам не даёт плате заснуть). По окончании возвращает на экран таймера и мигает.
static const uint16_t PRESET_S[] = {60, 180, 300, 600, 900, 1800};
static int8_t   presetIdx = 2;
static bool     running = false, done = false;
static uint32_t endMs = 0, leftMs = 0;                 // leftMs - остаток, пока на паузе

bool timerRunning() { return running; }

static uint32_t remaining() {
  if (running) { uint32_t now = millis(); return endMs > now ? endMs - now : 0; }
  return leftMs;
}

static void timerReset() { running = false; done = false; leftMs = (uint32_t)PRESET_S[presetIdx] * 1000UL; }

static void timerInit() { timerReset(); }

static void timerTick(uint32_t now) {
  if (running && now >= endMs) {
    running = false; done = true; leftMs = 0;
    displayWake();
    gotoScreen(SCR_TIMER);
  }
}

void drawTimer() {
  drawListHeader("TIMER");
  uint32_t r = remaining();
  uint32_t secs = (r + 999) / 1000;
  int mm = (secs / 60) % 100, ss = secs % 60;
  bool blink = done && ((millis() / 400) & 1);
  uint16_t col = done ? (blink ? C_RED : C_FG) : C_FG;
  const int w = 34, h = 62, t = 7, y = 38;
  int x = 74;
  drawSeg7(x, y, w, h, t, mm / 10, col); x += w + 8;
  drawSeg7(x, y, w, h, t, mm % 10, col); x += w + 6;
  gfx->fillRect(x + 3, y + 20, 6, 6, C_DIM); gfx->fillRect(x + 3, y + 38, 6, 6, C_DIM); x += 16;
  drawSeg7(x, y, w, h, t, ss / 10, col); x += w + 8;
  drawSeg7(x, y, w, h, t, ss % 10, col);
  if (done) drawCentered("TIME IS UP", SCR_W / 2, 104, 1, C_RED);
  else if (!running && leftMs == (uint32_t)PRESET_S[presetIdx] * 1000UL) drawCentered("tap digits to change", SCR_W / 2, 104, 1, C_DIM);
  gfx->fillRoundRect(12, 118, 144, 44, 14, running ? C_ORANGE : C_GREEN);
  drawCentered(running ? "PAUSE" : "START", 84, 132, 2, C_BG);
  gfx->fillRoundRect(164, 118, 144, 44, 14, C_ROW);
  drawCentered("RESET", 236, 132, 2, C_FG);
}

void timerTap(int x, int y) {
  if (y >= 112) {
    if (x < SCR_W / 2) {
      if (done) { timerReset(); }
      else if (running) { leftMs = remaining(); running = false; }
      else if (leftMs > 0) { endMs = millis() + leftMs; running = true; }
    } else {
      timerReset();
    }
  } else if (y > 34 && !running) {                      // касание цифр: следующий пресет
    presetIdx = (presetIdx + 1) % (int)(sizeof(PRESET_S) / sizeof(PRESET_S[0]));
    timerReset();
  }
  needRedraw = true;
}

const Feature featureTimer = { "timer", timerInit, timerTick, nullptr, nullptr };
