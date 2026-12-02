#pragma once
// Экраны, навигация, меню. Каждый экран - отдельный файл screen_*.cpp.
#include <Arduino.h>
enum Screen { SCR_CLOCK = 0, SCR_PULSE = 1, SCR_MENU = 2, SCR_SETTINGS = 3,
              SCR_LEVEL = 4, SCR_STOPWATCH = 5, SCR_TIMER = 6, SCR_WIFI = 7 };
extern Screen   screen;
extern bool     needRedraw;
extern uint32_t lastDrawMs, beatShownMs, osdUntil;
extern int      listScroll;

#define ROW_H    46                        // шаг строк списка
#define ROW_BODY 40                        // высота самой строки
#define LIST_TOP 30

void gotoScreen(Screen s);
void navTo(Screen s);
void navBack();
void navHome();
void showOsd(const char *s);
int  listMax();
int  rowAt(int y);
void drawFrame();
void uiUpdate(uint32_t now);               // жесты тача
void uiRender(uint32_t now);               // перерисовка по необходимости

// экраны
void drawClock();
void drawPulse();
void drawMenu();
void drawSettings();
void drawWifi();                           // screen_wifi.cpp
void wifiTap(int x, int y);
void settingTap(int i);                    // касание строки настроек
int  settingsCount();
void drawListHeader(const char *title);
void drawScrollBar(int rows);

// Пункты меню. Новая функция = новая строка в MENU[] (ui.cpp) + свой экран.
enum { ICON_HEART, ICON_GEAR, ICON_LEVEL, ICON_STOPWATCH, ICON_TIMER };
// draw/tap/live - для приложений с собственным экраном: рисование, касание (x,y), нужна ли частая перерисовка
struct MenuItem { const char *label; uint16_t color; uint8_t icon; Screen target;
                  void (*draw)(); void (*tap)(int x, int y); bool live; };
extern const MenuItem MENU[];
extern const int MENU_N;
const MenuItem *appFor(Screen s);          // приложение (пункт меню) для экрана или nullptr
