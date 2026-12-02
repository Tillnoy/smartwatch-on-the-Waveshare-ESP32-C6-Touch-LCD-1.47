#include "wifi_cfg.h"
#include "config.h"
#include "net.h"
#include "settings.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <Preferences.h>

static Preferences wp;
static String savedSsid, savedPass;
static bool   loaded = false;
static bool   reconnectReq = false;
static uint32_t reconnectAt = 0;

const char *wifiSsid() { wifiCfgLoad(); return savedSsid.length() ? savedSsid.c_str() : WIFI_SSID; }
const char *wifiPass() { wifiCfgLoad(); return savedSsid.length() ? savedPass.c_str() : WIFI_PASS; }

void wifiCfgLoad() {
  if (loaded) return;
  loaded = true;
  wp.begin("wificfg", true);
  savedSsid = wp.getString("ssid", "");
  savedPass = wp.getString("pass", "");
  wp.end();
}

static void saveCreds(const String &s, const String &p) {
  wp.begin("wificfg", false);
  wp.putString("ssid", s);
  wp.putString("pass", p);
  wp.end();
  savedSsid = s; savedPass = p;
}

void wifiSetEnabled(bool on) {
  setWifi = on;
  settingsSave();
  if (on) {
    startNetwork();
    server.begin();
  } else {
    server.stop(); MDNS.end();
    WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
    apMode = false; ipStr = "off";
  }
}

static const char CFG_PAGE[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="ru"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Wi-Fi часов</title>
<style>body{font-family:sans-serif;background:#0b0e14;color:#eee;max-width:420px;margin:20px auto;padding:0 14px}
input,select,button{width:100%;padding:12px;margin:6px 0;font-size:16px;border-radius:8px;border:1px solid #345;background:#161b26;color:#eee;box-sizing:border-box}
button{background:#2a7;border:0;color:#fff}button.red{background:#a33}#msg{margin-top:10px;color:#9cf}</style></head><body>
<h2>Домашняя сеть Wi-Fi</h2>
<div id="cur">...</div>
<select id="list" onchange="ssid.value=this.value"><option value="">(список сетей загружается...)</option></select>
<input id="ssid" placeholder="Имя сети (SSID)">
<input id="pass" type="password" placeholder="Пароль">
<button onclick="save()">Сохранить и подключиться</button>
<button class="red" onclick="forget()">Забыть сеть (только точка доступа)</button>
<div id="msg"></div>
<script>
const $=id=>document.getElementById(id);
fetch('/wifiscan').then(r=>r.json()).then(d=>{
  $('cur').textContent='Сохранена: '+(d.saved||'нет');
  $('list').innerHTML='<option value="">Выбери сеть...</option>'+d.nets.map(n=>'<option>'+n.replace(/</g,'&lt;')+'</option>').join('');
}).catch(()=>{$('cur').textContent='не удалось получить список'});
function done(t){$('msg').textContent=t}
function save(){
  fetch('/wifisave?ssid='+encodeURIComponent($('ssid').value)+'&pass='+encodeURIComponent($('pass').value))
   .then(()=>done('Сохранено. Часы подключаются... Если не получится, они снова поднимут точку PulseWatch.')).catch(()=>done('Сохранено. Подключаюсь (связь пропадёт).'));
}
function forget(){fetch('/wififorget').then(()=>done('Сеть забыта.')).catch(()=>done('Сеть забыта.'))}
</script></body></html>)rawliteral";

static void handleCfg() { server.send_P(200, "text/html; charset=utf-8", CFG_PAGE); }

static String jsonEsc(const String &s) {
  String o;
  for (int i = 0; i < (int)s.length(); i++) { char c = s[i]; if (c == '"' || c == '\\') o += '\\'; if ((uint8_t)c >= 32) o += c; }
  return o;
}

static void handleScan() {
  wifiCfgLoad();
  if (apMode) WiFi.mode(WIFI_AP_STA);                       // для скана нужен и режим клиента
  int n = WiFi.scanNetworks();
  String j = "{\"saved\":\"" + jsonEsc(savedSsid) + "\",\"nets\":[";
  for (int i = 0; i < n; i++) { if (i) j += ","; j += "\"" + jsonEsc(WiFi.SSID(i)) + "\""; }
  j += "]}";
  WiFi.scanDelete();
  if (apMode) WiFi.mode(WIFI_AP);
  server.send(200, "application/json", j);
}

static void handleSave() {
  if (!server.hasArg("ssid")) { server.send(400, "text/plain", "ssid?"); return; }
  saveCreds(server.arg("ssid"), server.arg("pass"));
  server.send(200, "text/plain", "OK");
  reconnectReq = true; reconnectAt = millis() + 800;        // переподключимся после ответа
}

static void handleForget() {
  saveCreds("", "");
  server.send(200, "text/plain", "OK");
  reconnectReq = true; reconnectAt = millis() + 800;
}

void wifiCfgRoutes() {
  server.on("/wifi", handleCfg);
  server.on("/wifiscan", handleScan);
  server.on("/wifisave", handleSave);
  server.on("/wififorget", handleForget);
}

static void cfgTick(uint32_t now) {
  if (reconnectReq && (int32_t)(now - reconnectAt) >= 0) {
    reconnectReq = false;
    server.stop(); MDNS.end();
    startNetwork();
    server.begin();
  }
}

const Feature featureWifiCfg = { "wificfg", nullptr, cfgTick, nullptr, nullptr };
