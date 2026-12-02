#include "ui.h"
#include "display.h"
#include "settings.h"
#include "touch.h"
#include "power.h"
#include "pulse.h"
#include "net.h"
#include "config.h"
#include "apps.h"

// Навигация, меню и общий цикл отрисовки. Сами экраны - в screen_*.cpp.
Screen   screen = SCR_CLOCK;
static Screen   navStack[4];
static int8_t   navDepth = 0;
bool     needRedraw = true;
uint32_t lastDrawMs = 0, beatShownMs = 0, osdUntil = 0;
static char     osdText[24] = "";
int      listScroll = 0;
static int listDragBase = 0;                           // прокрутка списков, px

void setBacklight(uint8_t v) { analogWrite(PIN_LCD_BL, v); }
void showOsd(const char *s) { strncpy(osdText, s, sizeof(osdText) - 1); osdText[sizeof(osdText) - 1] = 0; osdUntil = millis() + 1000; needRedraw = true; }

void gotoScreen(Screen s) { screen = s; listScroll = 0; needRedraw = true; lastDrawMs = 0; }
void navTo(Screen s)  { if (navDepth < 4) navStack[navDepth++] = screen; gotoScreen(s); }
void navBack()        { gotoScreen(navDepth > 0 ? navStack[--navDepth] : SCR_CLOCK); }
void navHome()        { navDepth = 0; gotoScreen(SCR_CLOCK); }

// ---- пункты меню (сюда будем добавлять новые функции) ----
const MenuItem MENU[] = {
  {"Pulse",     C_RED,    ICON_HEART,     SCR_PULSE,     nullptr,       nullptr,      false},
  {"Level",     C_GREEN,  ICON_LEVEL,     SCR_LEVEL,     drawLevel,     nullptr,      true},
  {"Stopwatch", C_ORANGE, ICON_STOPWATCH, SCR_STOPWATCH, drawStopwatch, stopwatchTap, true},
  {"Timer",     C_CYAN,   ICON_TIMER,     SCR_TIMER,     drawTimer,     timerTap,     true},
  {"Settings",  C_PURPLE, ICON_GEAR,      SCR_SETTINGS,  nullptr,       nullptr,      false},
};
const int MENU_N = sizeof(MENU) / sizeof(MENU[0]);

const MenuItem *appFor(Screen s) {
  for (int i = 0; i < MENU_N; i++) if (MENU[i].target == s) return &MENU[i];
  return nullptr;
}

int listMax() {                                // максимальная прокрутка текущего списка
  int n = (screen == SCR_MENU) ? MENU_N : settingsCount();
  int m = n * ROW_H + 8 - (SCR_H - LIST_TOP);
  return m > 0 ? m : 0;
}

void drawFrame() {
  gfx->fillScreen(C_BG);
  switch (screen) {
    case SCR_CLOCK:    drawClock();    break;
    case SCR_PULSE:    drawPulse();    break;
    case SCR_MENU:     drawMenu();     break;
    case SCR_SETTINGS: drawSettings(); break;
    case SCR_WIFI:     drawWifi();     break;
    default: { const MenuItem *a = appFor(screen); if (a && a->draw) a->draw(); }
  }
  if (millis() < osdUntil) {
    int w = strlen(osdText) * 12 + 20;
    gfx->fillRoundRect(SCR_W / 2 - w / 2, SCR_H - 40, w, 28, 8, rgb(40, 48, 64));
    drawCentered(osdText, SCR_W / 2, SCR_H - 34, 2, C_FG);
  }
  gfx->flush();
}

// касание строки в списке: какая строка и попали ли в неё
int rowAt(int y) {
  int rel = y - LIST_TOP + listScroll;
  if (rel < 0) return -1;
  int idx = rel / ROW_H;
  return (rel % ROW_H) < ROW_BODY ? idx : -1;
}

// ---- жесты ----
void uiUpdate(uint32_t) {
  static bool wasDown = false;
  bool listScreen = (screen == SCR_MENU || screen == SCR_SETTINGS);
  if (touchDown && !wasDown) listDragBase = listScroll;
  if (touchDown && listScreen && !touchWakeSwallow) {          // прокрутка списка пальцем
    int d = tStartY - tNowY;
    if (abs(d) > 6) {
      int ns = constrain(listDragBase + d, 0, listMax());
      if (ns != listScroll) { listScroll = ns; needRedraw = true; }
    }
  }
  wasDown = touchDown;

  if (tEvent == TE_NONE) return;
  TouchEvent ev = tEvent; tEvent = TE_NONE;
  switch (ev) {
    case TE_SWIPE_L: case TE_SWIPE_R: {
      bool left = (ev == TE_SWIPE_L);
      if (SWIPE_INVERT) left = !left;
      if (screen == SCR_CLOCK)      navTo(left ? SCR_MENU : SCR_PULSE);   // влево - меню, вправо - пульс
      else if (screen == SCR_PULSE) navBack();
      else if (!left)               navBack();                            // в списках свайп вправо = назад
      break;
    }
    case TE_SWIPE_U: case TE_SWIPE_D:
      if (screen == SCR_CLOCK || screen == SCR_PULSE) {                   // яркость
        brightIdx = constrain(brightIdx + (ev == TE_SWIPE_U ? 1 : -1), 0, 3);
        setBacklight(BRIGHT[brightIdx]);
        settingsSave();
        char t[24]; snprintf(t, sizeof(t), "Bright %d/4", brightIdx + 1);
        showOsd(t);
      }
      break;
    case TE_TAP:
      if (screen != SCR_CLOCK && tEvY < 26 && tEvX < 50) { navBack(); break; }   // левый верхний угол = назад
      if (screen == SCR_MENU) {
        int i = rowAt(tEvY);
        if (i >= 0 && i < MENU_N) navTo(MENU[i].target);
      } else if (screen == SCR_SETTINGS) {
        int i = rowAt(tEvY);
        if (i >= 0 && i < settingsCount()) settingTap(i);
      } else if (screen == SCR_WIFI) {
        wifiTap(tEvX, tEvY);
      } else {
        const MenuItem *a = appFor(screen);
        if (a && a->tap) a->tap(tEvX, tEvY);
      }
      break;
    case TE_LONG:
      sleepNow();
      break;
    default: break;
  }
}

// ---- отрисовка: пульс - 20 кадров/с, часы - раз в секунду ----
void uiRender(uint32_t now) {
  if (!displayOn) return;
  bool listDrag = (screen == SCR_MENU || screen == SCR_SETTINGS) && touchDown;
  const MenuItem *app = appFor(screen);
  bool live = (screen == SCR_PULSE) || (app && app->live);
  uint32_t period = live ? 50 : 33;
  time_t tNow = time(nullptr);
  static time_t lastSec = 0;
  bool secChanged = (screen == SCR_CLOCK) && (tNow != lastSec);
  bool slowTick = (screen == SCR_WIFI) && (now - lastDrawMs >= 1000);   // статус сети обновляем раз в секунду
  if (needRedraw || secChanged || slowTick || (now - lastDrawMs >= period && (live || listDrag))) {
    lastSec = tNow; lastDrawMs = now; needRedraw = false;
    drawFrame();
  } else if (osdUntil && now > osdUntil) {                     // убрать подсказку
    osdUntil = 0; needRedraw = true;
  }
}

// ---- общие части списков ----
void drawListHeader(const char *title) {
  gfx->fillRect(0, 0, SCR_W, LIST_TOP - 2, C_BG);               // строки при прокрутке уходят под заголовок
  gfx->drawLine(16, 7, 9, 14, C_FG);  gfx->drawLine(17, 7, 10, 14, C_FG);   // "<" назад
  gfx->drawLine(9, 14, 16, 21, C_FG); gfx->drawLine(10, 14, 17, 21, C_FG);
  drawCentered(title, SCR_W / 2, 7, 2, C_FG);
}

void drawScrollBar(int rows) {
  int mx = listMax();
  if (mx <= 0) return;
  int trackH = SCR_H - LIST_TOP - 6;
  int thumb = max(18, trackH * (SCR_H - LIST_TOP) / (rows * ROW_H + 8));
  int ty = LIST_TOP + (trackH - thumb) * listScroll / mx;
  gfx->fillRoundRect(SCR_W - 4, ty, 2, thumb, 1, C_DIM);
}
