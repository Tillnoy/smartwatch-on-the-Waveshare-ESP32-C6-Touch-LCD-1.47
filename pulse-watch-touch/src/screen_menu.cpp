#include "ui.h"
#include "display.h"

// значок пункта меню в кружке (cx,cy - центр, bg - цвет кружка)
static void drawAppIcon(int icon, int cx, int cy, uint16_t bg) {
  switch (icon) {
    case ICON_HEART: drawHeart(cx, cy + 1, 7, C_FG); break;
    case ICON_GEAR:  drawGear(cx, cy, C_FG, bg); break;
    case ICON_LEVEL:                                           // пузырёк в круге
      gfx->drawCircle(cx, cy, 9, C_FG); gfx->drawCircle(cx, cy, 8, C_FG);
      gfx->fillCircle(cx + 2, cy - 1, 3, C_FG);
      break;
    case ICON_STOPWATCH:                                       // секундомер
      gfx->fillCircle(cx, cy + 1, 9, C_FG); gfx->fillCircle(cx, cy + 1, 6, bg);
      gfx->fillRect(cx - 2, cy - 10, 5, 3, C_FG);
      gfx->drawLine(cx, cy + 1, cx + 3, cy - 3, C_FG);
      break;
    case ICON_TIMER:                                           // песочные часы
      gfx->fillTriangle(cx - 7, cy - 9, cx + 7, cy - 9, cx, cy, C_FG);
      gfx->fillTriangle(cx - 7, cy + 9, cx + 7, cy + 9, cx, cy, C_FG);
      break;
  }
}

void drawMenu() {
  for (int i = 0; i < MENU_N; i++) {
    int y = LIST_TOP + i * ROW_H - listScroll;
    if (y < LIST_TOP - ROW_H || y > SCR_H) continue;
    gfx->fillRoundRect(8, y, SCR_W - 20, ROW_BODY, 14, C_ROW);
    int cx = 8 + 26, cy = y + ROW_BODY / 2;
    gfx->fillCircle(cx, cy, 14, MENU[i].color);
    drawAppIcon(MENU[i].icon, cx, cy, MENU[i].color);
    drawText(MENU[i].label, 56, y + 13, 2, C_FG);
  }
  drawListHeader("MENU");
  drawScrollBar(MENU_N);
}

