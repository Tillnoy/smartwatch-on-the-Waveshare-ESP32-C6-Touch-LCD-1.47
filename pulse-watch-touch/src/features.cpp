#include "feature.h"
#include "feature_ble.h"
#include "apps.h"
#include "wifi_cfg.h"

// Список подключённых функций. Чтобы добавить новую: объяви `const Feature featureXxx` в своём файле
// и впиши её сюда.
const Feature *const FEATURES[] = {
  &featureBle,
  &featureTimer,
  &featureWifiCfg,
};
const int FEATURE_N = sizeof(FEATURES) / sizeof(FEATURES[0]);

void featuresInit()            { for (int i = 0; i < FEATURE_N; i++) if (FEATURES[i]->init)    FEATURES[i]->init(); }
void featuresTick(uint32_t n)  { for (int i = 0; i < FEATURE_N; i++) if (FEATURES[i]->tick)    FEATURES[i]->tick(n); }
void featuresSleep()           { for (int i = 0; i < FEATURE_N; i++) if (FEATURES[i]->onSleep) FEATURES[i]->onSleep(); }
void featuresWake()            { for (int i = 0; i < FEATURE_N; i++) if (FEATURES[i]->onWake)  FEATURES[i]->onWake(); }
