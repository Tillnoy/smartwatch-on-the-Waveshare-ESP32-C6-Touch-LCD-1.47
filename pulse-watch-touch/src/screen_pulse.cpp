#include "ui.h"
#include "display.h"
#include "pulse.h"

// ---- ПУЛЬС ----
void drawPulse() {
  const int LC = 82;                                          // центр левой колонки
  drawText("PULSE", 8, 6, 1, C_DIM);
  drawSdBadge(60, 6);
  drawBattery(SCR_W - 4, 4);

  uint32_t now = millis();
  uint32_t e = now - beatShownMs;
  bool flash = e < 180;
  int hr = 11 + (flash ? (int)(5 * (180 - e) / 180) : 0);
  drawHeart(LC, 34, hr, flash ? C_RED : C_REDDIM);

  int b = bpm;
  const int w = 34, h = 64, t = 7, y = 56;
  int x = LC - (3 * w + 2 * 6) / 2;
  int d1 = b >= 100 ? b / 100 : -2;
  int d2 = b >= 10 ? (b / 10) % 10 : -2;
  int d3 = b % 10;
  if (b <= 0) { d1 = d2 = d3 = -1; }
  drawSeg7(x, y, w, h, t, d1, C_FG); x += w + 6;
  drawSeg7(x, y, w, h, t, d2, C_FG); x += w + 6;
  drawSeg7(x, y, w, h, t, d3, C_FG);
  drawCentered("BPM", LC, 124, 2, C_RED);

  const char *st = ""; uint16_t sc = C_DIM;
  if (railed)           { st = "CHECK WIRE"; sc = C_RED; }       // сигнал упёрся в 0 или в максимум АЦП
  else if (!fingerOn)   { st = "NO FINGER";  sc = C_DIM; }
  else if (g_moving)    { st = "HOLD STILL"; sc = C_ORANGE; }
  else if (b <= 0)      { st = "MEASURING";  sc = C_CYAN; }
  drawCentered(st, LC, 146, 2, sc);

  // график справа
  const int gx0 = 160, gy0 = 24, gw = 152, gh = 124, mid = gy0 + gh / 2;
  gfx->drawRect(gx0, gy0, gw, gh, C_GRID);
  gfx->drawFastHLine(gx0 + 1, mid, gw - 2, C_GRID);
  uint32_t cur = seqNo;
  int n = gw - 4;
  uint32_t start = (cur >= (uint32_t)n) ? cur - n : 0;
  int cnt = cur - start;
  int px = 0, py = mid;
  for (int i = 0; i < cnt; i++) {
    int v = buf[(start + i) % BUF_N];
    int xx = gx0 + 2 + (n - cnt) + i;
    int yy = mid - (v * (gh / 2 - 6)) / 100;
    if (i > 0) { gfx->drawLine(px, py, xx, yy, C_GREEN); gfx->drawLine(px, py + 1, xx, yy + 1, C_GREEN); }
    px = xx; py = yy;
  }
  char dbg[32];                                                // диагностика датчика: raw = сырой АЦП, amp = размах
  snprintf(dbg, sizeof(dbg), "raw %d amp %d/%d", (int)g_raw, (int)amp, (int)MIN_AMP);
  drawCentered(dbg, gx0 + gw / 2, 156, 1, C_DIM);
}

