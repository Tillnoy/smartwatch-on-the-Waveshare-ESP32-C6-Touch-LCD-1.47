#include "ui.h"
#include "display.h"
#include "imu.h"
#include "apps.h"

// Уровень: пузырёк по акселерометру. Плата должна лежать экраном вверх.
void drawLevel() {
  drawListHeader("LEVEL");
  float x = ax, y = ay;
#if LEVEL_SWAP_XY
  { float t = x; x = y; y = t; }
#endif
#if LEVEL_INV_X
  x = -x;
#endif
#if LEVEL_INV_Y
  y = -y;
#endif
  x = constrain(x, -1.0f, 1.0f); y = constrain(y, -1.0f, 1.0f);
  float degX = asinf(x) * 57.2958f, degY = asinf(y) * 57.2958f;
  const int cx = SCR_W / 2, cy = 102, R = 62;
  gfx->drawCircle(cx, cy, R, C_DIM);
  gfx->drawCircle(cx, cy, R / 2, C_GRID);
  gfx->drawFastHLine(cx - R, cy, 2 * R, C_GRID);
  gfx->drawFastVLine(cx, cy - R, 2 * R, C_GRID);
  gfx->drawCircle(cx, cy, 10, C_DIM);                            // метка "ровно"
  int bx = cx + (int)(x * (R - 12) * 3.0f), by = cy + (int)(y * (R - 12) * 3.0f);
  float d = sqrtf((float)((bx - cx) * (bx - cx) + (by - cy) * (by - cy)));
  if (d > R - 12) { bx = cx + (int)((bx - cx) * (R - 12) / d); by = cy + (int)((by - cy) * (R - 12) / d); }
  bool flat = fabsf(degX) < 1.5f && fabsf(degY) < 1.5f;
  gfx->fillCircle(bx, by, 11, flat ? C_GREEN : C_CYAN);
  char b[16];
  snprintf(b, sizeof(b), "X %+.1f", degX); drawText(b, 8, 70, 2, C_FG);
  snprintf(b, sizeof(b), "Y %+.1f", degY); drawText(b, 8, 94, 2, C_FG);
  if (!imuOk) drawCentered("NO IMU", cx, 150, 2, C_RED);
}
