#include "console.h"
#include "config.h"
#include "pulse.h"
#include "imu.h"
#include "sdlog.h"
#include "touch.h"
#include "net.h"
#include <SD.h>

// Режим вывода в консоль: 0 - только события, 1 - ASCII-график, 2 - формат для Serial Plotter
uint8_t serialMode = 1;

// ====================== КОНСОЛЬ ======================
static uint32_t printSeq = 0;

void serialGraphOut() {
  uint32_t cur = seqNo;
  if (cur - printSeq > (uint32_t)(BUF_N - 8)) printSeq = cur;
  while (printSeq < cur) {
    int v = buf[printSeq % BUF_N];
    uint32_t idx = printSeq++;
    if (serialMode == 1) {
      if (idx & 1) continue;                               // 25 строк/с
      static uint32_t lastMsg = 0;
      if (!fingerOn) {
        if (millis() - lastMsg > 2000) {
          lastMsg = millis();
          if (railed) Serial.println("-- signal stuck at ADC limit: check wiring / 3V3 --");
          else Serial.printf("-- no finger (amp=%d, need > %d) --\n", (int)amp, (int)MIN_AMP);
        }
        continue;
      }
      char line[44];
      memset(line, ' ', 41); line[41] = 0;
      line[20] = '|';
      line[(v + 100) * 40 / 200] = '*';
      Serial.printf("%s  %4d  %3d BPM  amp=%d%s\n", line, v, (int)bpm, (int)amp, g_moving ? "  MOVING" : "");
    } else if (serialMode == 2) {
      Serial.printf("sig:%d,bpm:%d,amp:%d\n", v, (int)bpm, (int)amp);
    }
  }
}

void handleSerialCmd() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'i') {
      printNetInfo();
      Serial.printf("Battery: %d mV (%d%%)\n", (int)g_vbatMv, batteryPercent());
    } else if (c == 'g') {
      Serial.printf("IMU %s  acc[g] %.2f %.2f %.2f  gyro[dps] %.1f %.1f %.1f  moving=%d\n",
                    imuOk ? "ok" : "NOT FOUND", ax, ay, az, gx, gy, gz, g_moving ? 1 : 0);
    } else if (c == 's') {
      if (sdOk) {
        char t[24]; sdTodayName(t, sizeof(t));
        Serial.printf("SD ok (%s), used %llu MB, строк записано с запуска: %u, сегодня: %s/%s\n",
                      sdInfo, (unsigned long long)(SD.usedBytes() / (1024 * 1024)), (unsigned)sdLogged, SD_DIR, t);
      } else Serial.println("SD: карта не найдена (FAT32, вставь и подожди до 30 с)");
    } else if (c == 'm') {
      serialMode = (serialMode + 1) % 3;
      Serial.printf("serial mode = %d\n", serialMode);
    } else if (c == 't') {
      touchDebug = !touchDebug;
      Serial.printf("touch debug = %d\n", touchDebug ? 1 : 0);
    }
  }
}

