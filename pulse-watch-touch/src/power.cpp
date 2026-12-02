#include "power.h"
#include "config.h"
#include "display.h"
#include "ui.h"
#include "imu.h"
#include "pulse.h"
#include "settings.h"
#include "net.h"
#include "touch.h"
#include "feature.h"
#include "apps.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include "esp_sleep.h"
#include "driver/gpio.h"

// ====================== СОН ЭКРАНА ======================
bool     displayOn = true;
uint32_t wakeAtMs = 0;                         // когда плата проснулась после сна
uint32_t lastActivityMs = 0;                   // последнее касание/событие (для авто-сна)
uint32_t sleepStartMs = 0;
void displayWake() {
  if (displayOn) return;
  panel->displayOn();
  displayOn = true;
  lastActivityMs = millis();
  needRedraw = true;
  drawFrame();
  setBacklight(BRIGHT[brightIdx]);
}

void displaySleep() {
  if (!displayOn) return;
  displayOn = false;
  sleepStartMs = millis();
  motionWake = false;
  setBacklight(0);
  panel->displayOff();
  Serial.println("Display sleep");
}


// ====================== СОН ВСЕЙ ПЛАТЫ ======================
static void waitReleased() {                   // не засыпать, пока нажата кнопка или касание
  uint32_t t0 = millis();
  while ((digitalRead(PIN_BOOT) == LOW || digitalRead(PIN_TP_INT) == LOW) && millis() - t0 < 1500) delay(10);
}

static void enterLowPower() {
  Serial.println("Sleep: display, pulse sensor, IMU, Wi-Fi off");
  Serial.flush();
  displaySleep();                              // подсветка 0, панель в sleep-in
  pinMode(PIN_LCD_BL, OUTPUT); digitalWrite(PIN_LCD_BL, LOW);   // подсветка точно выключена (без ШИМ)
  digitalWrite(PIN_PULSE_PWR, LOW);            // датчик пульса обесточен - светодиод погас
  imuEnable(false);
  featuresSleep();                             // BLE и другие функции выключаются сами
  server.stop(); MDNS.end();
  WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
  waitReleased();

#if SLEEP_MODE == 2
  // глубокий сон: удерживаем нужные пины в нуле, плата проснётся только по RESET (или доп. кнопке)
  gpio_hold_en((gpio_num_t)PIN_PULSE_PWR);
  gpio_hold_en((gpio_num_t)PIN_LCD_BL);
  gpio_hold_en((gpio_num_t)PIN_SD_CS);
  gpio_deep_sleep_hold_en();
#if DEEP_WAKE_PIN >= 0
  esp_sleep_enable_ext1_wakeup_io(1ULL << DEEP_WAKE_PIN, ESP_EXT1_WAKEUP_ANY_LOW);
#endif
  esp_deep_sleep_start();                      // отсюда возврата нет: просыпается setup()
#else
  // light sleep: будит касание экрана (INT тача = 0) или BOOT
  gpio_wakeup_enable((gpio_num_t)PIN_BOOT, GPIO_INTR_LOW_LEVEL);
  gpio_wakeup_enable((gpio_num_t)PIN_TP_INT, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_light_sleep_start();

  // --- проснулись ---
  gpio_wakeup_disable((gpio_num_t)PIN_BOOT);
  gpio_wakeup_disable((gpio_num_t)PIN_TP_INT);
  wakeAtMs = millis();
  digitalWrite(PIN_PULSE_PWR, HIGH);           // датчик снова под питанием
  pulseResetReq = true;                        // сигнал датчика устаканится за ~3 с
  imuEnable(true);
  uint32_t t0 = millis();
  while (digitalRead(PIN_BOOT) == LOW && millis() - t0 < 2000) delay(10);   // дождаться отпускания BOOT
  lastActivityMs = millis();
  displayWake();                               // экран сразу, сеть поднимется следом
  netResume();
  featuresWake();
  lastActivityMs = millis();
#endif
}

void sleepNow() {
#if SLEEP_MODE == 0
  displaySleep();
#else
  enterLowPower();
#endif
}

// ====================== КНОПКА BOOT ======================
void bootButtonPoll(uint32_t now) {
  static bool down = false, longDone = false; static uint32_t t0 = 0;
  bool pressed = digitalRead(PIN_BOOT) == LOW;
  if (pressed && !down) {
    down = true; t0 = now; longDone = false;
    lastActivityMs = now;
    if (!displayOn) { displayWake(); longDone = true; }    // (режим 0) нажатие будит экран, дальше ничего не делаем
  }
  if (pressed && down && !longDone && now - t0 > LONG_PRESS_MS) { longDone = true; down = false; sleepNow(); return; }
  if (!pressed && down) {
    down = false;
    if (!longDone && now - t0 > 30) {
#if BOOT_SHORT_SLEEP
      sleepNow();
#else
      if (screen != SCR_CLOCK) navHome(); else sleepNow();    // как кнопка на Mi Band: из меню - домой, на часах - сон
#endif
    }
  }
}


// Авто-сон по бездействию и пробуждение движением руки (вызывать из loop)
void powerUpdate(uint32_t now) {
  bool webOpen = lastWebMs && (now - lastWebMs < 5000);                 // страница пульса открыта в браузере
  bool keepAwake = (screen == SCR_PULSE && fingerOn) || touchDown || webOpen || timerRunning() || stopwatchRunning();
  if (keepAwake) lastActivityMs = now;
  if (displayOn) {
    if (now - lastActivityMs > sleepTimeoutMs()) sleepNow();
  } else {
#if SLEEP_MODE == 0
    if (setRaise && motionWake && now - sleepStartMs > 2000) { motionWake = false; displayWake(); }
#endif
  }
}
