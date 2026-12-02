// Умные часы + пульсометр: Waveshare ESP32-C6-Touch-LCD-1.47 (горизонтально, 320x172)
//
// Проект разбит на модули, каждая функция - в своём файле (см. README.md):
//   config.h        настройки и пины          display.*, widgets.cpp   экран и виджеты
//   pulse.*         датчик пульса             imu.*                    гироскоп
//   touch.*         тач и жесты               settings.*               меню Settings (во flash)
//   sdlog.*         журнал на SD              net.*                    время, Wi-Fi, веб
//   console.*       консоль                   power.*                  сон, кнопка BOOT
//   ui.* + screen_* экраны и меню             feature*.*               подключаемые функции (Bluetooth...)
//
// Здесь только setup() и loop().
#include <Arduino.h>
#include <Wire.h>
#include "driver/gpio.h"
#include "config.h"
#include "display.h"
#include "pulse.h"
#include "imu.h"
#include "settings.h"
#include "sdlog.h"
#include "touch.h"
#include "net.h"
#include "console.h"
#include "power.h"
#include "ui.h"
#include "feature.h"

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);                   // не тормозить, если консоль не открыта
  delay(1200);
  Serial.println("\n=== Pulse watch (ESP32-C6-Touch-LCD-1.47) ===");
  settingsLoad();                             // яркость, таймаут сна и т.д. из памяти

#if SLEEP_MODE == 2
  gpio_deep_sleep_hold_dis();                 // после глубокого сна снять удержание пинов
  gpio_hold_dis((gpio_num_t)PIN_PULSE_PWR);
  gpio_hold_dis((gpio_num_t)PIN_LCD_BL);
  gpio_hold_dis((gpio_num_t)PIN_SD_CS);
#endif
  pinMode(PIN_SD_CS, OUTPUT);                 // CS карты - сразу в 1, чтобы она не слушала трафик экрана
  digitalWrite(PIN_SD_CS, HIGH);
  pinMode(PIN_PULSE_PWR, OUTPUT);             // питание датчика пульса
  digitalWrite(PIN_PULSE_PWR, HIGH);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_LCD_BL, OUTPUT);
  setBacklight(0);
  if (PIN_BEAT_LED >= 0) { pinMode(PIN_BEAT_LED, OUTPUT); digitalWrite(PIN_BEAT_LED, LOW); }

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);

  // экран
  if (!gfx->begin()) Serial.println("gfx->begin() failed!");
  lcdRegInit();
  panel->setRotation(ROTATION);
  gfx->fillScreen(C_BG);
  drawCentered("Starting...", SCR_W / 2, 78, 2, C_FG);
  gfx->flush();
  setBacklight(BRIGHT[brightIdx]);

#if SD_ENABLE
  sdOk = sdMount();                           // шина SPI уже запущена экраном
  Serial.println(sdOk ? "SD card ok" : "SD card not found (журнал отключён, повторная проверка раз в 30 с)");
  if (sdOk) Serial.printf("SD size: %s\n", sdInfo);
#endif

  touchInit();
  imuOk = imuInit();
  Serial.println(imuOk ? "IMU ok" : "IMU not found (проверь питание/адрес)");
  pulseInit();

  setTimeFromBuild();
  gfx->fillScreen(C_BG);
  drawCentered("Wi-Fi...", SCR_W / 2, 78, 2, C_FG);
  gfx->flush();
  startNetwork();
  netBegin();
  Serial.println("Web server started. Filters settle for 3 s, then put finger on the sensor.");

  featuresInit();                             // Bluetooth и другие подключаемые функции

  lastActivityMs = millis();
  needRedraw = true;
}

void loop() {
  uint32_t now = millis();

  server.handleClient();
  touchPoll(now);
  imuPoll(now);
  bootButtonPoll(now);
  handleSerialCmd();
  serialGraphOut();
  sdLogTick(now);
  featuresTick(now);

  // удар сердца: светодиод, анимация сердца, консоль
  if (beatFlag) {
    beatFlag = false; beatShownMs = now;
    if (PIN_BEAT_LED >= 0) digitalWrite(PIN_BEAT_LED, HIGH);
    if (serialMode != 2) Serial.printf("*** BEAT  %d BPM\n", (int)bpm);
  }
  if (PIN_BEAT_LED >= 0 && now - beatShownMs > 80) digitalWrite(PIN_BEAT_LED, LOW);

  uiUpdate(now);                              // жесты
  powerUpdate(now);                           // сон по бездействию
  uiRender(now);                              // экран

  vTaskDelay(1);                              // отдать время другим задачам
}
