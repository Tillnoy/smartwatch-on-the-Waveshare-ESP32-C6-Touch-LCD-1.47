#include "ui.h"
#include "display.h"
#include "settings.h"
#include "sdlog.h"
#include "feature_ble.h"

int settingsCount() { return 7; }

void drawSettings() {
  char buf[16];
  const int RX = SCR_W - 20 - 44;                               // левый край переключателя
  for (int i = 0; i < settingsCount(); i++) {
    int y = LIST_TOP + i * ROW_H - listScroll;
    if (y < LIST_TOP - ROW_H || y > SCR_H) continue;
    gfx->fillRoundRect(8, y, SCR_W - 20, ROW_BODY, 14, C_ROW);
    switch (i) {
      case 0:                                                   // яркость: 4 деления
        drawText("Brightness", 20, y + 13, 2, C_FG);
        for (int k = 0; k < 4; k++) gfx->fillRoundRect(RX - 70 + k * 28, y + 13, 24, 14, 4, k <= brightIdx ? C_CYAN : C_OFF);
        break;
      case 1: {                                                 // время до сна
        drawText("Sleep after", 20, y + 13, 2, C_FG);
        int s = TIMEOUT_S[timeoutIdx];
        if (s >= 60) snprintf(buf, sizeof(buf), "%d min", s / 60); else snprintf(buf, sizeof(buf), "%d s", s);
        drawText(buf, SCR_W - 20 - (int)strlen(buf) * 12 - 8, y + 13, 2, C_CYAN);
        break;
      }
      case 2:
        drawText("Seconds", 20, y + 13, 2, C_FG);
        drawToggle(RX, y + 8, setSeconds);
        break;
      case 3:
        drawText("SD log", 20, sdOk ? y + 13 : y + 8, 2, C_FG);
        if (!sdOk) drawText("NO CARD", 20, y + 27, 1, C_ORANGE);
        drawToggle(RX, y + 8, setSdLog && sdOk);
        break;
      case 4:
        drawText("Raise to wake", 20, SLEEP_MODE == 0 ? y + 13 : y + 8, 2, C_FG);
        if (SLEEP_MODE != 0) drawText("needs SLEEP_MODE 0", 20, y + 27, 1, C_ORANGE);
        drawToggle(RX, y + 8, setRaise && SLEEP_MODE == 0);
        break;
      case 5:
        drawText("Wi-Fi", 20, y + 13, 2, C_FG);
        drawText(setWifi ? "ON" : "OFF", RX - 24, y + 13, 2, setWifi ? C_GREEN : C_DIM);
        drawText(">", RX + 36, y + 13, 2, C_DIM);
        break;
      case 6:
        drawText("Bluetooth", 20, setBle ? y + 8 : y + 13, 2, C_FG);
        if (setBle) drawText(bleConnected() ? "CONNECTED" : "VISIBLE AS PulseWatch", 20, y + 27, 1, bleConnected() ? C_GREEN : C_BLUE);
        drawToggle(RX, y + 8, setBle);
        break;
    }
  }
  drawListHeader("SETTINGS");
  drawScrollBar(settingsCount());
}


// касание строки настроек: переключить/сменить значение
void settingTap(int i) {
  switch (i) {
    case 0: brightIdx = (brightIdx + 1) % 4; setBacklight(BRIGHT[brightIdx]); break;
    case 1: timeoutIdx = (timeoutIdx + 1) % 5; break;
    case 2: setSeconds = !setSeconds; break;
    case 3: if (sdOk) setSdLog = !setSdLog; break;
    case 4: setRaise = !setRaise; break;
    case 5: navTo(SCR_WIFI); return;
    case 6: setBle = !setBle; bleSetEnabled(setBle); break;
    default: return;
  }
  settingsSave();
  needRedraw = true;
}
