#include "pulse.h"
#include "config.h"
#include "imu.h"

// ====================== ПУЛЬС (обработка в отдельной задаче) ======================
static const uint32_t SAMPLE_US = 2000;       // АЦП 500 Гц
static const int      OVS       = 10;         // среднее из 10 отсчётов = 20 мс: гасит помехи 50 и 100 Гц
static const int      DECIM     = 5;          // на выходе 100 Гц
int8_t         buf[BUF_N];             // -100..100
volatile uint32_t seqNo  = 0;          // всего записано точек

float lp1 = 0, lp2 = 0, baseLine = 0, amp = 0;
static bool  armed = true;
static int   warmup = 300;                    // 3 с на установку фильтров после старта
static uint32_t lastBeatMs = 0;
static uint32_t ibi[8];
static int      ibiCount = 0, ibiIdx = 0, goodRun = 0;
static uint32_t lastIbi = 0;
volatile int  bpm = 0;
volatile bool fingerOn = false, railed = false;
volatile uint32_t beatCount = 0;
volatile bool beatFlag = false;
volatile bool g_moving = false;        // из гироскопа: рука двигается
volatile int  g_vbatMv = 0;            // напряжение батареи, мВ
volatile bool pulseResetReq = false;   // после сна: заново установить фильтры датчика
volatile int  g_raw = 0;               // сырое значение АЦП датчика пульса (для диагностики)

static void resetLock() { goodRun = 0; lastIbi = 0; ibiCount = 0; ibiIdx = 0; bpm = 0; }

static void pushSample(int v) {
  buf[seqNo % BUF_N] = (int8_t)v;
  seqNo = seqNo + 1;
}

// 100 раз в секунду, x - усреднённый отсчёт АЦП
static void pulseSample100(float x) {
  if (pulseResetReq) {                        // запрос из loop() (после сна)
    pulseResetReq = false;
    lp1 = lp2 = baseLine = x; amp = 0; warmup = 300; armed = true; lastBeatMs = 0; resetLock();
  }
  railed = (x < 30.0f || x > 4060.0f);
  g_raw = (int)x;

  // фильтр: два сглаживания (~3.5 Гц) + вычитание медленной составляющей (~0.5 Гц)
  lp1 += 0.2f * (x - lp1);
  lp2 += 0.2f * (lp1 - lp2);
  baseLine += 0.03f * (lp2 - baseLine);
  float ac = lp2 - baseLine;

  if (warmup > 0) { warmup--; amp = 0; return; }

  float a = fabsf(ac);
  amp = (a > amp) ? a : amp * 0.996f;         // огибающая с затуханием
  uint32_t now = millis();
  bool finger = !railed && amp > MIN_AMP;
  fingerOn = finger;
  bool moving = g_moving;

  static uint8_t div = 0;
  if ((div++ & 1) == 0) {                     // 50 точек/с для графиков
    float n = finger ? ac / (amp * 1.1f) : 0;
    n = constrain(n, -1.0f, 1.0f);
    pushSample((int)(n * 100));
  }

  // детектор удара: порог 50% амплитуды + гистерезис (сигнал должен сначала упасть)
  float thr = 0.5f * amp;
  if (ac < 0.2f * thr) armed = true;
  if (moving) armed = false;                  // при движении удары не считаем
  if (finger && armed && !moving && ac >= thr && (now - lastBeatMs) > 300) {
    armed = false;
    uint32_t period = now - lastBeatMs;
    lastBeatMs = now;
    if (period <= 1500) {
      // новый удар должен быть похож на предыдущий по интервалу, иначе начинаем серию заново
      if (lastIbi && fabsf((float)period - (float)lastIbi) < 0.3f * lastIbi) goodRun++;
      else { goodRun = 1; ibiCount = 0; ibiIdx = 0; }
      lastIbi = period;
      ibi[ibiIdx] = period; ibiIdx = (ibiIdx + 1) % 8;
      if (ibiCount < 8) ibiCount++;
      // пульс показываем только после 4 ровных ударов подряд
      if (goodRun >= 4) {
        uint32_t sum = 0; for (int i = 0; i < ibiCount; i++) sum += ibi[i];
        bpm = (int)(60000.0f / (sum / (float)ibiCount) + 0.5f);
        beatFlag = true;
        beatCount = beatCount + 1;
      }
    } else {
      resetLock();
    }
  }

  if (!finger || now - lastBeatMs > 3000) resetLock();    // палец убрали / нет ударов
}

// каждые 2 мс: читает АЦП и усредняет по окну 20 мс
static void adcTick() {
  static uint16_t ring[OVS];
  static int idx = 0, cnt = 0, dec = 0;
  static uint32_t sum = 0;
  uint16_t v = analogRead(PIN_PULSE);
  sum -= ring[idx]; ring[idx] = v; sum += v;
  idx = (idx + 1) % OVS;
  if (cnt < OVS) cnt++;
  if (++dec >= DECIM) {
    dec = 0;
    if (cnt >= OVS) pulseSample100(sum / (float)OVS);
  }
}

void readBattery() {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_BAT_ADC);
  g_vbatMv = (int)(mv / 8 * 3);               // делитель 1/3
}

// Выборка пульса живёт в своей задаче с повышенным приоритетом:
// отрисовка экрана и веб-сервер не мешают ей снимать сигнал ровно 500 раз в секунду.
void samplerTask(void *) {
  uint32_t next = micros();
  uint32_t lastBat = 0;
  for (;;) {
    vTaskDelay(1);
    uint32_t nowUs = micros();
    if ((int32_t)(nowUs - next) > 100000) next = nowUs;     // сильно отстали - не догоняем
    while ((int32_t)(nowUs - next) >= 0) { adcTick(); next += SAMPLE_US; }
    uint32_t ms = millis();
    if (lastBat == 0 || ms - lastBat > 5000) { lastBat = ms ? ms : 1; readBattery(); }
  }
}

int batteryPercent() {
  int mv = g_vbatMv;
  if (mv < 2500) return -1;                   // батареи нет / не измерено
  static const int T[][2] = {{4200,100},{4100,90},{4000,78},{3900,60},{3800,42},{3700,25},{3600,12},{3500,5},{3300,0}};
  if (mv >= T[0][0]) return 100;
  for (int i = 1; i < 9; i++) {
    if (mv >= T[i][0]) {
      return T[i][1] + (T[i-1][1] - T[i][1]) * (mv - T[i][0]) / (T[i-1][0] - T[i][0]);
    }
  }
  return 0;
}


// Настройка АЦП и запуск задачи-сэмплера (вызывается из setup после включения питания датчика)
void pulseInit() {
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  pinMode(PIN_PULSE, INPUT);
  delay(100);                                 // датчик успел запитаться
  lp1 = lp2 = baseLine = analogRead(PIN_PULSE);
  readBattery();
  xTaskCreate(samplerTask, "pulse", 4096, nullptr, 5, nullptr);   // приоритет выше, чем у loop()
}
