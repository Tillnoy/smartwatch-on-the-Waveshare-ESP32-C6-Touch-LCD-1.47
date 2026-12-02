#include "ui.h"
#include "display.h"
#include "settings.h"
#include "net.h"

// ---- ЧАСЫ ----
void drawClock() {
  struct tm ti; time_t nowT = time(nullptr); localtime_r(&nowT, &ti);
  char buf[32];
  drawSdBadge(6, 6);
  drawBattery(SCR_W - 4, 4);

  static const char *days[]   = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  static const char *months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  snprintf(buf, sizeof(buf), "%s %d %s", days[ti.tm_wday], ti.tm_mday, months[ti.tm_mon]);
  drawCentered(buf, SCR_W / 2, 6, 2, C_FG);

  const int w = 52, h = 92, t = 10, g = 8, cg = 28, y = 28;
  int x0 = (SCR_W - (4 * w + 2 * g + cg)) / 2;
  drawSeg7(x0,         y, w, h, t, ti.tm_hour / 10 ? ti.tm_hour / 10 : -2, C_CYAN);
  drawSeg7(x0 + w + g, y, w, h, t, ti.tm_hour % 10, C_CYAN);
  int cx = x0 + 2 * w + g + cg / 2;                          // двоеточие (мигает раз в секунду)
  uint16_t cc = (ti.tm_sec & 1) ? C_DIM : C_CYAN;
  gfx->fillRoundRect(cx - 4, y + 30, 8, 8, 2, cc);
  gfx->fillRoundRect(cx - 4, y + 54, 8, 8, 2, cc);
  int x1 = x0 + 2 * w + g + cg;
  drawSeg7(x1,         y, w, h, t, ti.tm_min / 10, C_CYAN);
  drawSeg7(x1 + w + g, y, w, h, t, ti.tm_min % 10, C_CYAN);

  if (setSeconds) {
    int sx = (SCR_W - (2 * 14 + 6)) / 2;
    drawSeg7(sx,      125, 14, 26, 4, ti.tm_sec / 10, C_DIM);
    drawSeg7(sx + 20, 125, 14, 26, 4, ti.tm_sec % 10, C_DIM);
  }
  if (apMode) snprintf(buf, sizeof(buf), "AP %s %s", AP_SSID, ipStr.c_str());
  else        snprintf(buf, sizeof(buf), "WiFi %s", ipStr.c_str());
  drawCentered(buf, SCR_W / 2, 158, 1, C_DIM);
}

