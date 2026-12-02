#include "net.h"
#include "config.h"
#include "pulse.h"
#include "imu.h"
#include "sdlog.h"
#include "settings.h"
#include "ui.h"
#include "wifi_cfg.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <sys/time.h>
#include <FS.h>
#include <SD.h>

bool apMode = false;
String ipStr;

// ====================== ВРЕМЯ / WI-FI / ВЕБ ======================
WebServer server(80);
bool timeSynced = false;

void setTimeFromBuild() {
  setenv("TZ", TZ_INFO, 1); tzset();
  char mon[4]; int d, y, h, m, s;
  sscanf(__DATE__, "%3s %d %d", mon, &d, &y);
  sscanf(__TIME__, "%d:%d:%d", &h, &m, &s);
  const char *months = "JanFebMarAprMayJunJulAugSepOctNovDec";
  int mi = (strstr(months, mon) - months) / 3;
  struct tm t = {};
  t.tm_year = y - 1900; t.tm_mon = mi; t.tm_mday = d;
  t.tm_hour = h; t.tm_min = m; t.tm_sec = s; t.tm_isdst = -1;
  struct timeval tv = { mktime(&t), 0 };
  settimeofday(&tv, nullptr);
}

static bool connectSta() {
  if (strlen(wifiSsid()) == 0) return false;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(wifiSsid(), wifiPass());
  Serial.printf("Connecting to Wi-Fi \"%s\" ", wifiSsid());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_TIMEOUT_MS) { delay(250); Serial.print('.'); }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) return false;
  configTzTime(TZ_INFO, "pool.ntp.org", "time.google.com");     // время из интернета
  if (!timeSynced) {
    struct tm ti;
    if (getLocalTime(&ti, 5000)) timeSynced = true;
  }
  return true;
}

static void startAp() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  apMode = true;
  ipStr = WiFi.softAPIP().toString();
}

void printNetInfo() {
  if (apMode) {
    Serial.printf("[Wi-Fi] ACCESS POINT  SSID: %s  pass: %s\n", AP_SSID, AP_PASS);
    Serial.printf("[Wi-Fi] Open: http://%s\n", ipStr.c_str());
  } else {
    Serial.printf("[Wi-Fi] Connected to %s\n", wifiSsid());
    Serial.printf("[Wi-Fi] Open: http://%s  (or http://%s.local)\n", ipStr.c_str(), HOSTNAME);
  }
}

void startNetwork() {
  apMode = false;
  wifiCfgLoad();
  if (!setWifi) {                              // Wi-Fi выключен в настройках
    WiFi.mode(WIFI_OFF);
    ipStr = "off";
    return;
  }
  if (connectSta()) ipStr = WiFi.localIP().toString();
  else {
    if (strlen(wifiSsid())) Serial.println("Wi-Fi connect failed -> starting access point");
    startAp();
  }
  WiFi.setSleep(false);
  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
  printNetInfo();
}

static const char PAGE[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="ru"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Пульс</title>
<style>
  :root{color-scheme:dark}
  body{margin:0;background:#0d1117;color:#e6edf3;font-family:system-ui,sans-serif;text-align:center}
  .wrap{max-width:720px;margin:0 auto;padding:16px}
  #heart{font-size:42px;display:inline-block;transition:transform .12s;color:#4a1d22}
  #heart.beat{transform:scale(1.35);color:#ff3b4e}
  #bpm{font-size:96px;font-weight:700;line-height:1}
  .unit{font-size:20px;color:#ff3b4e;letter-spacing:2px}
  #msg{height:22px;color:#8b949e;font-size:14px;margin:6px 0 10px}
  canvas{width:100%;height:220px;background:#010409;border:1px solid #21262d;border-radius:8px}
  .row{display:flex;justify-content:space-around;margin-top:14px;color:#8b949e;font-size:14px}
  .row b{display:block;color:#e6edf3;font-size:20px}
</style></head><body><div class="wrap">
  <div id="heart">&#9829;</div>
  <div id="bpm">--</div><div class="unit">уд/мин</div>
  <div id="msg">подключение...</div>
  <canvas id="g"></canvas>
  <div class="row">
    <div>Ударов<b id="cnt">0</b></div>
    <div>Батарея<b id="bat">--</b></div>
    <div>Время<b id="clk">--:--:--</b></div>
  </div>
  <p><a href="/files" style="color:#58a6ff">Журнал на SD-карте</a></p>
</div>
<script>
const cv=document.getElementById('g'),ctx=cv.getContext('2d');
const $=id=>document.getElementById(id);
const N=300; let seq=0,data=[],lastBeats=-1,fails=0;
function draw(){
  const dpr=window.devicePixelRatio||1,w=cv.clientWidth,h=cv.clientHeight;
  if(cv.width!==w*dpr){cv.width=w*dpr;cv.height=h*dpr}
  ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,w,h);
  ctx.strokeStyle='#21262d';ctx.lineWidth=1;ctx.beginPath();ctx.moveTo(0,h/2);ctx.lineTo(w,h/2);ctx.stroke();
  if(!data.length)return;
  ctx.strokeStyle='#3fb950';ctx.lineWidth=2;ctx.lineJoin='round';ctx.beginPath();
  for(let i=0;i<data.length;i++){
    const x=(i+(N-data.length))*w/(N-1), y=h/2-data[i]/100*(h/2-8);
    i?ctx.lineTo(x,y):ctx.moveTo(x,y);
  }
  ctx.stroke();
}
async function tick(){
  try{
    const r=await fetch('/data?since='+seq,{cache:'no-store'});
    const d=await r.json(); fails=0; seq=d.seq;
    for(const v of d.s)data.push(v);
    while(data.length>N)data.shift();
    $('bpm').textContent=d.bpm>0?d.bpm:'--';
    $('msg').textContent=!d.finger?'приложите палец к датчику':(d.moving?'держите руку неподвижно':(d.bpm>0?'':'измеряю...'));
    $('cnt').textContent=d.beats;
    $('bat').textContent=d.bat>=0?d.bat+'%':'USB';
    if(lastBeats!==-1&&d.beats!==lastBeats){const hh=$('heart');hh.classList.add('beat');setTimeout(()=>hh.classList.remove('beat'),140)}
    lastBeats=d.beats;
  }catch(e){ if(++fails>3)$('msg').textContent='нет связи с платой...'; }
  draw(); setTimeout(tick,200);
}
setInterval(()=>{$('clk').textContent=new Date().toLocaleTimeString('ru-RU')},500);
fetch('/settime?t='+Math.floor(Date.now()/1000)).catch(()=>{});   // часы на плате берут время с телефона
tick();
</script></body></html>)rawliteral";

static void handleRoot() { server.send_P(200, "text/html; charset=utf-8", PAGE); }

static void handleSetTime() {
  if (server.hasArg("t")) {
    time_t t = (time_t)strtoul(server.arg("t").c_str(), nullptr, 10);
    if (t > 1700000000) {
      time_t cur = time(nullptr);
      if (!timeSynced || llabs((long long)t - (long long)cur) > 2) {
        struct timeval tv = { t, 0 };
        settimeofday(&tv, nullptr);
        needRedraw = true;
      }
      timeSynced = true;
    }
  }
  server.send(200, "text/plain", "ok");
}

uint32_t lastWebMs = 0;                 // последний запрос страницы пульса: пока она открыта, не спим

static void handleData() {
  lastWebMs = millis();
  uint32_t since = server.hasArg("since") ? strtoul(server.arg("since").c_str(), nullptr, 10) : 0;
  uint32_t cur = seqNo;
  if (since > cur || cur - since > (uint32_t)(BUF_N - 8)) since = (cur > 250) ? cur - 250 : 0;

  String j;
  j.reserve(120 + (cur - since) * 5);
  j += "{\"seq\":";     j += cur;
  j += ",\"bpm\":";     j += (int)bpm;
  j += ",\"finger\":";  j += fingerOn ? 1 : 0;
  j += ",\"moving\":";  j += g_moving ? 1 : 0;
  j += ",\"beats\":";   j += (uint32_t)beatCount;
  j += ",\"bat\":";     j += batteryPercent();
  j += ",\"sd\":";      j += sdOk ? 1 : 0;
  j += ",\"s\":[";
  for (uint32_t i = since; i < cur; i++) {
    if (i > since) j += ',';
    j += (int)buf[i % BUF_N];
  }
  j += "]}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", j);
}

// ---- журнал на SD: список файлов и скачивание ----
static void handleFiles() {
  String h = F("<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
               "<body style='background:#0d1117;color:#e6edf3;font-family:system-ui,sans-serif;padding:16px;max-width:720px;margin:0 auto'>"
               "<h3>Журнал пульса (SD)</h3>");
  if (!sdOk) {
    h += F("<p>SD-карта не найдена. Вставь карту (FAT32), через 30 секунд она подключится.</p>");
  } else {
    File dir = SD.open(SD_DIR);
    int n = 0;
    if (dir) {
      File f = dir.openNextFile();
      while (f) {
        if (!f.isDirectory()) {
          String nm = f.name();
          int s = nm.lastIndexOf('/');
          if (s >= 0) nm = nm.substring(s + 1);
          h += "<p><a style='color:#58a6ff' href='/log?f=" + nm + "'>" + nm + "</a> &nbsp; " + String((unsigned long)f.size()) + " B</p>";
          n++;
        }
        f = dir.openNextFile();
      }
      dir.close();
    }
    if (!n) h += F("<p>Файлов пока нет: запись начнётся, когда на датчике появится устойчивый пульс.</p>");
  }
  h += F("<p><a style='color:#58a6ff' href='/'>&larr; назад</a></p>");
  server.send(200, "text/html; charset=utf-8", h);
}

static void handleLog() {
  if (!sdOk) { server.send(404, "text/plain", "no SD card"); return; }
  String name;
  if (server.hasArg("f")) name = server.arg("f");
  else { char t[24]; sdTodayName(t, sizeof(t)); name = t; }
  bool good = name.length() > 0 && name.length() < 24 && name.indexOf("..") < 0;
  for (int i = 0; good && i < (int)name.length(); i++) {
    char c = name[i];
    if (!(isalnum((unsigned char)c) || c == '-' || c == '.' || c == '_')) good = false;   // защита от путей вида ../
  }
  if (!good) { server.send(400, "text/plain", "bad name"); return; }
  String path = String(SD_DIR) + "/" + name;
  File f = SD.open(path.c_str(), FILE_READ);
  if (!f) { server.send(404, "text/plain", "not found"); return; }
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + name + "\"");
  server.streamFile(f, "text/csv");
  f.close();
}


// Маршруты веб-сервера (вызывать из setup после startNetwork)
void netBegin() {
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/settime", handleSetTime);
  server.on("/files", handleFiles);
  server.on("/log", handleLog);
  wifiCfgRoutes();
  if (setWifi) server.begin();
}

// после сна: поднять сеть заново (если Wi-Fi включён)
void netResume() {
  startNetwork();
  if (setWifi) server.begin();
}
