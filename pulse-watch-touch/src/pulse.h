#pragma once
// Пульс: сэмплер в отдельной задаче FreeRTOS, детектор ударов, батарея.
#include <Arduino.h>
#define BUF_N 512                          // кольцевой буфер графика (50 точек/с)
extern int8_t buf[BUF_N];                  // -100..100
extern volatile uint32_t seqNo;            // всего записано точек
extern float lp1, lp2, baseLine, amp;
extern volatile int  bpm;
extern volatile bool fingerOn, railed, beatFlag, g_moving, pulseResetReq;
extern volatile uint32_t beatCount;
extern volatile int  g_vbatMv, g_raw;

void pulseInit();                          // АЦП, задача-сэмплер (вызвать из setup)
int  batteryPercent();                     // -1 = питание от USB / нет данных
