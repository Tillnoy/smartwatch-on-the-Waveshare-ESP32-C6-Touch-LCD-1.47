#pragma once
// Все настройки и пины в одном месте.
#include <Arduino.h>
#include <math.h>
#include <time.h>

// ====================== НАСТРОЙКИ ======================
#define WIFI_SSID ""               // домашняя сеть (пусто = сразу точка доступа)
#define WIFI_PASS ""
#define AP_SSID   "PulseWatch"     // имя запасной точки доступа
#define AP_PASS   "12345678"       // минимум 8 символов
#define WIFI_TIMEOUT_MS 12000
#define HOSTNAME  "pulse"          // http://pulse.local
#define TZ_INFO   "<+03>-3"        // Минск, UTC+3

#define ROTATION  1                // 1 или 3: если картинка вверх ногами, поставь другое
#define SWIPE_INVERT 0             // 1 - поменять направление свайпа влево/вправо

// время до сна без касаний задаётся в меню Settings (на экране пульса с пальцем и пока открыта веб-страница плата не спит)
#define LONG_PRESS_MS    1200
// Режим сна:
//   0 - только гаснет экран (датчик, Wi-Fi и веб продолжают работать, будит тач/BOOT/движение руки)
//   1 - сон (light sleep): всё выключено, будит касание экрана или BOOT, время идёт, просыпается мгновенно
//   2 - глубокий сон (deep sleep): минимальный ток, будит ТОЛЬКО кнопка RESET (после неё плата загружается заново)
#define SLEEP_MODE       1
#define BOOT_SHORT_SLEEP 1         // 1 - короткое нажатие BOOT усыпляет; 0 - на часах усыпляет, в меню возвращает на часы
#define DEEP_WAKE_PIN    -1        // SLEEP_MODE 2: доп. кнопка на LP-пин (GPIO0..7, например 7) на землю; -1 = нет

// Датчик пульса и порог "палец на датчике" (подбирается по консоли, см. amp=...)
#define PIN_PULSE 5
#define PIN_PULSE_PWR 6            // питание датчика (+) идёт отсюда: в сне пин в 0 и светодиод датчика гаснет
#define MIN_AMP   25.0f

// SD-карта: журнал пульса
#define SD_ENABLE        1         // 0 - не трогать SD
#define SD_LOG_PERIOD_S  5         // как часто писать строку, пока измеряется пульс
#define SD_DIR           "/pulse"
// Внешний светодиод для мигания в такт пульсу (на плате своего управляемого светодиода нет).
// GPIO7 свободен на заголовке: LED + резистор 330 Ом на GND. -1 = не использовать.
#define PIN_BEAT_LED 7

// Движение: пороги для гироскопа (град/с) и ускорения (g)
#define MOVE_GYRO_DPS 45.0f
#define MOVE_ACC_G    0.30f
#define WAKE_GYRO_DPS 200.0f
#define WAKE_ACC_G    0.80f
// ====================== ПИНЫ ПЛАТЫ (по схеме Waveshare) ======================
#define PIN_LCD_SCK  1
#define PIN_LCD_MOSI 2
#define PIN_LCD_CS   14
#define PIN_LCD_DC   15
#define PIN_LCD_RST  22
#define PIN_LCD_BL   23
#define PIN_I2C_SDA  18
#define PIN_I2C_SCL  19
#define PIN_TP_RST   20
#define PIN_TP_INT   21
#define PIN_BAT_ADC  0             // делитель 200K/100K: Vbat = Vadc * 3
#define PIN_BOOT     9             // кнопка BOOT на этой плате = GPIO9 (GPIO8 - отдельный свободный пин)
#define PIN_SD_CS    4             // SD: SCK/MOSI общие с экраном (GPIO1/GPIO2), MISO = GPIO3
#define PIN_SD_MISO  3

#define AXS_ADDR     0x63          // тач AXS5106L
#define AXS_REG_ID   0x08
#define AXS_REG_DATA 0x01
#define IMU_ADDR     0x6B          // QMI8658A (запасной 0x6A)

// Уровень (пузырёк): как оси гироскопа связаны с экраном. Если пузырёк уходит не туда - переключи
#define LEVEL_SWAP_XY 0            // 1 - поменять оси местами
#define LEVEL_INV_X   0            // 1 - инвертировать по горизонтали
#define LEVEL_INV_Y   0            // 1 - инвертировать по вертикали

#define SCR_W 320                  // горизонтально (ландшафт)
#define SCR_H 172
