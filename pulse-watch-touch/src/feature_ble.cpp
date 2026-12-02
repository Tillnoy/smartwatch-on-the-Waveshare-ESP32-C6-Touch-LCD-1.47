#include "feature_ble.h"
#include "config.h"
#include "pulse.h"
#include "settings.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define BLE_NAME "PulseWatch"
#define UUID_HR_SERVICE   "180D"
#define UUID_HR_MEASURE   "2A37"
#define UUID_HR_LOCATION  "2A38"
#define UUID_BAT_SERVICE  "180F"
#define UUID_BAT_LEVEL    "2A19"

static bool            running = false;
static volatile bool   linked = false;
static BLEServer      *srv = nullptr;
static BLECharacteristic *chHr = nullptr, *chBat = nullptr;
static uint32_t        lastSendMs = 0, lastBeatSeen = 0;

class SrvCb : public BLEServerCallbacks {
  void onConnect(BLEServer *) override    { linked = true; }
  void onDisconnect(BLEServer *) override { linked = false; if (running) BLEDevice::startAdvertising(); }
};

static void bleStart() {
  if (running) return;
  BLEDevice::init(BLE_NAME);
  srv = BLEDevice::createServer();
  srv->setCallbacks(new SrvCb());

  BLEService *hr = srv->createService(UUID_HR_SERVICE);
  chHr = hr->createCharacteristic(UUID_HR_MEASURE, BLECharacteristic::PROPERTY_NOTIFY);
  chHr->addDescriptor(new BLE2902());
  BLECharacteristic *loc = hr->createCharacteristic(UUID_HR_LOCATION, BLECharacteristic::PROPERTY_READ);
  uint8_t wrist = 2;                                         // 2 = запястье
  loc->setValue(&wrist, 1);
  hr->start();

  BLEService *bat = srv->createService(UUID_BAT_SERVICE);
  chBat = bat->createCharacteristic(UUID_BAT_LEVEL, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  chBat->addDescriptor(new BLE2902());
  bat->start();

  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(UUID_HR_SERVICE);
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();
  running = true;
  linked = false;
  Serial.println("[BLE] on, name \"" BLE_NAME "\"");
}

static void bleStop() {
  if (!running) return;
  running = false; linked = false;
  BLEDevice::deinit(true);
  srv = nullptr; chHr = chBat = nullptr;
  Serial.println("[BLE] off");
}

static void bleTick(uint32_t now) {
  if (!running || !linked || !chHr) return;
  bool beat = beatCount != lastBeatSeen;
  if (!beat && now - lastSendMs < 1000) return;               // на каждый удар и не реже раза в секунду
  lastBeatSeen = beatCount; lastSendMs = now;
  uint8_t pkt[2] = {0x00, (uint8_t)constrain((int)bpm, 0, 255)};   // flags: 8-битный пульс
  chHr->setValue(pkt, 2);
  chHr->notify();
  static uint32_t lastBat = 0;
  if (now - lastBat > 30000 && chBat) {
    lastBat = now;
    int p = batteryPercent();
    uint8_t lvl = p < 0 ? 100 : (uint8_t)p;
    chBat->setValue(&lvl, 1);
    chBat->notify();
  }
}

void bleSetEnabled(bool on) { if (on) bleStart(); else bleStop(); }
bool bleEnabled()   { return running; }
bool bleConnected() { return linked; }

static void bleInit()  { if (setBle) bleStart(); }
static void bleSleep() { bleStop(); }                          // свет сна: BLE выключаем целиком
static void bleWake()  { if (setBle) bleStart(); }

const Feature featureBle = { "ble", bleInit, bleTick, bleSleep, bleWake };
