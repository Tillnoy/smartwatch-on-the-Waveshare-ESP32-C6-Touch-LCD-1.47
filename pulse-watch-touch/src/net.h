#pragma once
// Время, Wi-Fi (STA или точка доступа) и веб-страница.
#include <Arduino.h>
#include <WebServer.h>
extern WebServer server;
extern bool   apMode;
extern String ipStr;
extern uint32_t lastWebMs;
void startNetwork();                       // подключиться к сети или поднять точку доступа
void netResume();                          // после сна
void netBegin();                           // маршруты веб-сервера + server.begin()
void printNetInfo();
void setTimeFromBuild();
