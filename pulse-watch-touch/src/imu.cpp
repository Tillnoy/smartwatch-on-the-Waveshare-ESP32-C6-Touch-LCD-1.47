#include "imu.h"
#include "config.h"
#include <Wire.h>

// ====================== ГИРОСКОП QMI8658 ======================
bool     imuOk = false;
static uint8_t  imuAddr = IMU_ADDR;
float    ax = 0, ay = 0, az = 1, gx = 0, gy = 0, gz = 0;     // g и град/с
static uint32_t lastMoveMs = 0;
volatile bool motionWake = false;

static bool imuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool imuReadRegs(uint8_t reg, uint8_t *dst, size_t n) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(imuAddr, n, true) != n) return false;
  for (size_t i = 0; i < n; i++) dst[i] = Wire.read();
  return true;
}

bool imuInit() {
  uint8_t who = 0;
  if (!imuReadRegs(0x00, &who, 1)) {          // не отвечает по 0x6B - пробуем 0x6A
    imuAddr = 0x6A;
    if (!imuReadRegs(0x00, &who, 1)) { imuAddr = IMU_ADDR; return false; }
  }
  Serial.printf("IMU addr 0x%02X WHO_AM_I=0x%02X (ожидается 0x05)\n", imuAddr, who);
  imuWrite(0x60, 0xB0); delay(30);            // программный сброс
  imuWrite(0x02, 0x40);                       // CTRL1: автоинкремент адреса
  imuWrite(0x03, 0x16);                       // CTRL2: акселерометр +-4g, ~112 Гц
  imuWrite(0x04, 0x56);                       // CTRL3: гироскоп +-512 град/с, ~112 Гц
  imuWrite(0x08, 0x03);                       // CTRL7: включить акселерометр и гироскоп
  delay(30);
  return true;
}

void imuEnable(bool on) {              // выключаем в сне: меньше ток
  if (!imuOk) return;
  imuWrite(0x08, on ? 0x03 : 0x00);
  if (on) delay(30);
}

static bool imuReadData() {
  uint8_t d[12];
  if (!imuReadRegs(0x35, d, 12)) return false;
  int16_t r[6];
  for (int i = 0; i < 6; i++) r[i] = (int16_t)(d[2*i] | (d[2*i + 1] << 8));
  ax = r[0] / 8192.0f; ay = r[1] / 8192.0f; az = r[2] / 8192.0f;     // +-4g  -> 8192 LSB/g
  gx = r[3] / 64.0f;   gy = r[4] / 64.0f;   gz = r[5] / 64.0f;       // +-512 -> 64 LSB/(град/с)
  return true;
}

// ~50 раз в секунду
void imuPoll(uint32_t now) {
  static uint32_t last = 0;
  if (!imuOk || now - last < 20) return;
  last = now;
  if (!imuReadData()) return;
  float gm = sqrtf(gx*gx + gy*gy + gz*gz);
  float am = sqrtf(ax*ax + ay*ay + az*az);
  float ad = fabsf(am - 1.0f);
  if (gm > MOVE_GYRO_DPS || ad > MOVE_ACC_G) lastMoveMs = now;
  g_moving = (now - lastMoveMs) < 500;
  if (gm > WAKE_GYRO_DPS || ad > WAKE_ACC_G) motionWake = true;
}

