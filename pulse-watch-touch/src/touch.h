#pragma once
// Тач AXS5106L: жесты.
#include <Arduino.h>
enum TouchEvent { TE_NONE, TE_TAP, TE_SWIPE_L, TE_SWIPE_R, TE_SWIPE_U, TE_SWIPE_D, TE_LONG };
extern TouchEvent tEvent;
extern int16_t tEvX, tEvY;                 // где закончился жест
extern int16_t tNowX, tNowY, tStartX, tStartY;   // текущее касание
extern bool touchDown, touchWakeSwallow, touchDebug;
void touchInit();
void touchPoll(uint32_t now);
