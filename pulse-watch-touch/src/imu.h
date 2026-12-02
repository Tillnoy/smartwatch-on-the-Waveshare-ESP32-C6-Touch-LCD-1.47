#pragma once
// Гироскоп/акселерометр QMI8658.
#include <Arduino.h>
extern bool  imuOk;
extern float ax, ay, az, gx, gy, gz;       // g и град/с
extern volatile bool motionWake;           // резкое движение руки
extern volatile bool g_moving;             // рука двигается (мешает измерению пульса)
bool imuInit();
void imuEnable(bool on);
void imuPoll(uint32_t now);
