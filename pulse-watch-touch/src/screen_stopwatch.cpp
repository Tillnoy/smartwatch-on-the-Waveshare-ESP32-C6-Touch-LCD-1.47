#include "ui.h"
#include "display.h"
#include "apps.h"

// Секундомер: старт/стоп и сброс, идёт и при выходе на другой экран.
static bool     running = false;
static uint32_t startMs = 0, accumMs = 0;

bool stopwatchRunning() { return running; }

static uint32_t elapsed() { return accumMs + (running ? millis() - startMs : 0); }

void drawStopwatch() {
  drawListHeader("STOPWATCH");
  uint32_t e = elapsed();
  int mm = (e / 60000) % 100, ss = (e / 1000) % 60, ds = (e / 100) % 10;
  const int w = 30, h = 58, t = 6, y = 38;
  int x = 66;
  drawSeg7(x, y, w, h, t, mm / 10, C_FG); x += w + 6;
  drawSeg7(x, y, w, h, t, mm % 10, C_FG); x += w + 4;
  gfx->fillRect(x + 3, y + 18, 5, 5, C_DIM); gfx->fillRect(x + 3, y + 36, 5, 5, C_DIM); x += 14;
  drawSeg7(x, y, w, h, t, ss / 10, C_FG); x += w + 6;
  drawSeg7(x, y, w, h, t, ss % 10, C_FG); x += w + 8;
  drawSeg7(x, y + 28, 18, 30, 4, ds, C_ORANGE);
  // кнопки
  gfx->fillRoundRect(12, 114, 144, 48, 14, running ? C_ORANGE : C_GREEN);
  drawCentered(running ? "STOP" : "START", 84, 129, 2, C_BG);
  gfx->fillRoundRect(164, 114, 144, 48, 14, C_ROW);
  drawCentered("RESET", 236, 129, 2, C_FG);
}

void stopwatchTap(int x, int y) {
  if (y < 110) return;
  if (x < SCR_W / 2) {
    if (running) { accumMs += millis() - startMs; running = false; }
    else { startMs = millis(); running = true; }
  } else {
    running = false; accumMs = 0;
  }
  needRedraw = true;
}
