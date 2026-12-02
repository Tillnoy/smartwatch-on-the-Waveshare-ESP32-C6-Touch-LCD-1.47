#include "display.h"
#include "pulse.h"
#include "sdlog.h"

void drawCentered(const char *s, int cx, int y, uint8_t size, uint16_t color) {
  int16_t x1, y1; uint16_t w, h;
  gfx->setTextSize(size);
  gfx->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  gfx->setTextColor(color);
  gfx->setCursor(cx - (int)w / 2 - x1, y);
  gfx->print(s);
}
void drawText(const char *s, int x, int y, uint8_t size, uint16_t color) {
  gfx->setTextSize(size); gfx->setTextColor(color); gfx->setCursor(x, y); gfx->print(s);
}

// ---- семисегментные цифры ----
static const uint8_t SEG7[10] = {0b0111111, 0b0000110, 0b1011011, 0b1001111, 0b1100110,
                                 0b1101101, 0b1111101, 0b0000111, 0b1111111, 0b1101111};
// d: 0..9 цифра, -1 прочерк, -2 пусто (видны только погашенные сегменты)
void drawSeg7(int x, int y, int w, int h, int t, int d, uint16_t on) {
  uint8_t m = (d >= 0 && d <= 9) ? SEG7[d] : (d == -1 ? 0b1000000 : 0);
  int half = h / 2, r = t / 3;
  auto seg = [&](uint8_t bit, int sx, int sy, int sw, int sh) {
    gfx->fillRoundRect(sx, sy, sw, sh, r, (m & (1 << bit)) ? on : C_OFF);
  };
  int hw = w - 2 * t - 2;
  int vh = half - t - t / 2 - 2;
  seg(0, x + t + 1, y,              hw, t);                 // a
  seg(6, x + t + 1, y + half - t/2, hw, t);                 // g
  seg(3, x + t + 1, y + h - t,      hw, t);                 // d
  seg(5, x,         y + t + 1,            t, vh);           // f
  seg(1, x + w - t, y + t + 1,            t, vh);           // b
  seg(4, x,         y + half + t/2 + 1,   t, vh);           // e
  seg(2, x + w - t, y + half + t/2 + 1,   t, vh);           // c
}

void drawHeart(int cx, int cy, int r, uint16_t c) {
  int rr = r / 2;
  gfx->fillCircle(cx - rr, cy - rr / 2, rr + 1, c);
  gfx->fillCircle(cx + rr, cy - rr / 2, rr + 1, c);
  gfx->fillTriangle(cx - r, cy - rr / 2 + 2, cx + r, cy - rr / 2 + 2, cx, cy + r, c);
}

void drawGear(int cx, int cy, uint16_t c, uint16_t bg) {
  for (int k = 0; k < 8; k++) {
    float a = k * 0.785398f;
    gfx->fillCircle(cx + (int)roundf(cosf(a) * 10), cy + (int)roundf(sinf(a) * 10), 3, c);
  }
  gfx->fillCircle(cx, cy, 9, c);
  gfx->fillCircle(cx, cy, 4, bg);
}

void drawBattery(int x, int y) {          // x,y - правый верхний угол
  int p = batteryPercent();
  char t[8];
  if (p < 0) snprintf(t, sizeof(t), "USB"); else snprintf(t, sizeof(t), "%d%%", p);
  gfx->drawRect(x - 28, y, 26, 12, C_DIM);
  gfx->fillRect(x - 2, y + 3, 2, 6, C_DIM);
  if (p >= 0) {
    uint16_t c = p > 30 ? C_GREEN : (p > 15 ? C_ORANGE : C_RED);
    gfx->fillRect(x - 26, y + 2, 22 * p / 100, 8, c);
  }
  int w = strlen(t) * 6;
  drawText(t, x - 34 - w, y + 2, 1, C_DIM);
}

void drawSdBadge(int x, int y) {          // "SD" зелёная - карта есть
#if SD_ENABLE
  drawText("SD", x, y, 1, sdOk ? C_GREEN : C_OFF);
#endif
}

void drawToggle(int x, int y, bool on) {
  gfx->fillRoundRect(x, y, 44, 24, 12, on ? C_GREEN : rgb(70, 76, 90));
  gfx->fillCircle(on ? x + 32 : x + 12, y + 12, 9, C_FG);
}
