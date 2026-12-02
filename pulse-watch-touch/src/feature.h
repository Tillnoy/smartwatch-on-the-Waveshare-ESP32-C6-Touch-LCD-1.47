#pragma once
// Интерфейс "фичи": новая функция часов = один файл feature_xxx.cpp с описанием Feature
// и одна строка в features.cpp. Главный цикл и сон сами вызывают нужные функции.
#include <Arduino.h>
struct Feature {
  const char *name;
  void (*init)();                  // один раз в setup()
  void (*tick)(uint32_t now);      // в каждом проходе loop() (быстро, не блокировать)
  void (*onSleep)();               // перед сном платы
  void (*onWake)();                // после пробуждения
};
extern const Feature *const FEATURES[];
extern const int FEATURE_N;
void featuresInit();
void featuresTick(uint32_t now);
void featuresSleep();
void featuresWake();
