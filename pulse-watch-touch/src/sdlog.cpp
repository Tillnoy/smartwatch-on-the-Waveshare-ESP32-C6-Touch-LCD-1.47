#include "sdlog.h"
#include "config.h"
#include "pulse.h"
#include "imu.h"
#include "settings.h"
#include <FS.h>
#include <SD.h>
#include <SPI.h>

// ====================== SD-КАРТА ======================
bool     sdOk = false;
static uint8_t  sdFails = 0;
uint32_t sdRetryMs = 0, sdLogged = 0;
char     sdInfo[24] = "";

bool sdMount() {
  if (!SD.begin(PIN_SD_CS, SPI, 10000000)) return false;
  if (SD.cardType() == CARD_NONE) { SD.end(); return false; }
  if (!SD.exists(SD_DIR)) SD.mkdir(SD_DIR);
  uint64_t mb = SD.cardSize() / (1024 * 1024);
  snprintf(sdInfo, sizeof(sdInfo), "%lluMB", (unsigned long long)mb);
  return true;
}

void sdTodayName(char *dst, size_t n) {
  struct tm ti; time_t t = time(nullptr); localtime_r(&t, &ti);
  snprintf(dst, n, "%04d-%02d-%02d.csv", ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday);
}

// Раз в SD_LOG_PERIOD_S секунд дописывает строку "время,пульс,движение,напряжение батареи"
void sdLogTick(uint32_t now) {
#if SD_ENABLE
  static uint32_t last = 0;
  if (!sdOk) {                                           // карты нет - иногда пробуем снова
    if (now - sdRetryMs > 30000) {
      sdRetryMs = now;
      sdOk = sdMount();
      if (sdOk) Serial.printf("SD card mounted (%s)\n", sdInfo);
    }
    return;
  }
  if (!setSdLog) return;                                 // журнал выключен в настройках
  if (now - last < (uint32_t)SD_LOG_PERIOD_S * 1000) return;
  last = now;
  int b = bpm;
  if (b <= 0 || !fingerOn) return;                      // пишем только устойчивые измерения

  char name[24], path[48];
  sdTodayName(name, sizeof(name));
  snprintf(path, sizeof(path), SD_DIR "/%s", name);
  bool isNew = !SD.exists(path);
  File f = SD.open(path, FILE_APPEND);
  if (!f) {
    if (++sdFails >= 3) { SD.end(); sdOk = false; sdFails = 0; sdRetryMs = now; Serial.println("SD write failed, card removed?"); }
    return;
  }
  struct tm ti; time_t t = time(nullptr); localtime_r(&t, &ti);
  if (isNew) f.println("time,bpm,moving,battery_mv");
  f.printf("%02d:%02d:%02d,%d,%d,%d\n", ti.tm_hour, ti.tm_min, ti.tm_sec, b, g_moving ? 1 : 0, (int)g_vbatMv);
  f.close();
  sdFails = 0; sdLogged++;
#else
  (void)now;
#endif
}

