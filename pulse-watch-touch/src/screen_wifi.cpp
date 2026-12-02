#include "ui.h"
#include "display.h"
#include "net.h"
#include "settings.h"
#include "wifi_cfg.h"
#include <WiFi.h>

// Экран Wi-Fi (открывается из Settings): состояние, адрес и две кнопки.
static void line(const char *k, const char *v, int y, uint16_t col) {
  char b[40]; snprintf(b, sizeof(b), "%s%.*s", k, 24 - (int)strlen(k), v);
  drawText(b, 12, y, 2, col);
}

void drawWifi() {
  drawListHeader("WI-FI");
  if (!setWifi) {
    drawCentered("Wi-Fi is OFF", SCR_W / 2, 58, 2, C_DIM);
  } else if (apMode) {
    drawText("ACCESS POINT", 12, 34, 2, C_ORANGE);
    line("Net:  ", AP_SSID, 56, C_FG);
    line("Pass: ", AP_PASS, 76, C_FG);
    line("IP:   ", ipStr.c_str(), 96, C_CYAN);
  } else {
    drawText("CONNECTED", 12, 34, 2, C_GREEN);
    line("Net:  ", wifiSsid(), 56, C_FG);
    line("IP:   ", ipStr.c_str(), 76, C_CYAN);
    char b[24]; snprintf(b, sizeof(b), "Signal: %d dBm", (int)WiFi.RSSI());
    drawText(b, 12, 96, 2, C_DIM);
  }
  if (setWifi) {
    char u[48]; snprintf(u, sizeof(u), "Choose network: http://%s/wifi", ipStr.c_str());
    drawText(u, 12, 118, 1, C_DIM);
  }
  gfx->fillRoundRect(12, 130, 144, 38, 12, setWifi ? C_ORANGE : C_GREEN);
  drawCentered(setWifi ? "TURN OFF" : "TURN ON", 84, 142, 2, C_BG);
  gfx->fillRoundRect(164, 130, 144, 38, 12, C_ROW);
  drawCentered("RECONNECT", 236, 142, 2, setWifi ? C_FG : C_DIM);
}

void wifiTap(int x, int y) {
  if (y < 126) return;
  if (x < SCR_W / 2) { wifiSetEnabled(!setWifi); }
  else if (setWifi) { server.stop(); startNetwork(); server.begin(); }
  needRedraw = true;
}
