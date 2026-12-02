#pragma once
// Bluetooth LE: часы видны телефону как стандартный датчик пульса (Heart Rate Service 0x180D)
// + уровень батареи (0x180F).
#include "feature.h"
extern const Feature featureBle;
void bleSetEnabled(bool on);               // из меню Settings
bool bleEnabled();
bool bleConnected();
