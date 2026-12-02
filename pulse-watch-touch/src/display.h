#pragma once
// Дисплей: общий буфер gfx, цвета, базовые виджеты.
#include <Arduino_GFX_Library.h>
#include "config.h"

extern Arduino_DataBus *bus;
extern Arduino_GFX *panel;
extern Arduino_Canvas *gfx;
void lcdRegInit();

static inline constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
static const uint16_t C_BG     = rgb(6, 8, 14);
static const uint16_t C_FG     = rgb(235, 240, 245);
static const uint16_t C_DIM    = rgb(120, 130, 145);
static const uint16_t C_OFF    = rgb(22, 27, 36);      // погашенные сегменты
static const uint16_t C_CYAN   = rgb(0, 220, 255);
static const uint16_t C_RED    = rgb(255, 59, 78);
static const uint16_t C_REDDIM = rgb(90, 24, 34);
static const uint16_t C_GREEN  = rgb(63, 220, 100);
static const uint16_t C_ORANGE = rgb(255, 170, 40);
static const uint16_t C_GRID   = rgb(33, 40, 52);
static const uint16_t C_ROW    = rgb(24, 29, 40);      // фон строки списка
static const uint16_t C_PURPLE = rgb(98, 110, 255);
static const uint16_t C_BLUE   = rgb(40, 120, 255);

void setBacklight(uint8_t v);

// виджеты (widgets.cpp)
void drawCentered(const char *s, int cx, int y, uint8_t size, uint16_t color);
void drawText(const char *s, int x, int y, uint8_t size, uint16_t color);
void drawSeg7(int x, int y, int w, int h, int t, int d, uint16_t on);   // d: 0..9, -1 прочерк, -2 пусто
void drawHeart(int cx, int cy, int r, uint16_t c);
void drawGear(int cx, int cy, uint16_t c, uint16_t bg);
void drawBattery(int x, int y);                  // x,y - правый верхний угол
void drawSdBadge(int x, int y);
void drawToggle(int x, int y, bool on);
