#pragma once
// Приложения с собственным экраном (пункты меню). Каждое - в своём файле.
#include "feature.h"
void drawLevel();                                   // screen_level.cpp
void drawStopwatch();                               // screen_stopwatch.cpp
void stopwatchTap(int x, int y);
bool stopwatchRunning();
void drawTimer();                                   // feature_timer.cpp
void timerTap(int x, int y);
bool timerRunning();
extern const Feature featureTimer;
