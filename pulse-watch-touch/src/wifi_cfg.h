#pragma once
// Сохранённая домашняя сеть Wi-Fi (вводится через веб-страницу /wifi) и включение/выключение Wi-Fi.
#include "feature.h"
const char *wifiSsid();                    // сохранённое имя сети или WIFI_SSID из config.h
const char *wifiPass();
void wifiCfgLoad();                        // прочитать из flash (один раз)
void wifiCfgRoutes();                      // страницы /wifi, /wifiscan, /wifisave, /wififorget
void wifiSetEnabled(bool on);              // включить/выключить Wi-Fi целиком
extern const Feature featureWifiCfg;
