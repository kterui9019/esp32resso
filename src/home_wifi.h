#pragma once
#include <ESPmDNS.h>
#include <esp_wifi.h>
#include <esp_netif.h>
#include "access.h"
#include "wifi_diagnostics.h"

namespace home {
struct Config {
  String ssid, key, code;
  bool valid() const {
    if (!ssid.length() || ssid.length()>32 || key.length()<8 || key.length()>63 ||
        ssid.length()!=strlen(ssid.c_str()) || !accessPolicy::codeValid(code.c_str())) return false;
    for (unsigned char b : ssid) if (b<32 || b==127) return false;
    for (unsigned char b : key) if (b<32 || b>126) return false;
    return true;
  }
  void newCode() {
    // Called only with the radio running. Rotate when the LAN is changed.
    uint8_t random[16];
    esp_fill_random(random,sizeof random);
    const char hex[]="0123456789abcdef";
    code="";
    for (uint8_t b : random) { code+=hex[b>>4]; code+=hex[b&15]; }
  }
};

// Isolate the new secrets from the existing pressure zero/AP settings file.
// Wi-Fi SDK persistence stays off, including on failed attempts.
static Config config;
static bool changing=false, mdns=false, apReady=false;
static uint32_t changedAt=0;
static StationDiagnostics station;
static void stationEvent(arduino_event_t* event) {
  if (event->event_id==ARDUINO_EVENT_WIFI_STA_DISCONNECTED)
    station.disconnected(event->event_info.wifi_sta_disconnected.reason);
  else if (event->event_id==ARDUINO_EVENT_WIFI_STA_GOT_IP)
    station.gotIp();
}
static bool associated() { return WiFi.getStatusBits() & STA_CONNECTED_BIT; }
static bool read(const char* path, Config& out) {
  File f=SPIFFS.open(path,"r");
  StaticJsonDocument<512> d;
  if (!f || deserializeJson(d,f)) return false;
  if (d["disabled"]==true) { out=Config{}; return true; }
  out.ssid=d["ssid"] | "";
  out.key=d["key"] | "";
  out.code=d["code"] | "";
  return out.valid();
}
static bool store(const Config& next) {
  StaticJsonDocument<512> d;
  if (next.ssid.length()) {
    if (!next.valid()) return false;
    d["ssid"]=next.ssid; d["key"]=next.key; d["code"]=next.code;
  } else d["disabled"]=true;
  File f=SPIFFS.open("/lan.tmp","w");
  if (!f || d.overflowed() || serializeJson(d,f)!=measureJson(d)) return false;
  f.close();
  Config check;
  if (!read("/lan.tmp",check) || check.ssid!=next.ssid || check.key!=next.key || check.code!=next.code)
    return false;
  SPIFFS.remove("/lan.bak");
  if (SPIFFS.exists("/lan.json") && !SPIFFS.rename("/lan.json","/lan.bak")) return false;
  if (!SPIFFS.rename("/lan.tmp","/lan.json")) {
    if (SPIFFS.exists("/lan.bak")) SPIFFS.rename("/lan.bak","/lan.json");
    return false;
  }
  SPIFFS.remove("/lan.bak");
  config=next;
  station.reset();
  changing=true;
  changedAt=millis();
  return true;
}
static void join() {
  station.trying(millis());
  WiFi.setAutoReconnect(false);
  WiFi.setMinSecurity(WIFI_AUTH_WPA2_PSK);
  // On retries, consider other radios advertising the same SSID.
  WiFi.setScanMethod(station.attempts>1?WIFI_ALL_CHANNEL_SCAN:WIFI_FAST_SCAN);
  // begin() returns the current asynchronous status, possibly left over
  // from an earlier attempt. Do not interpret that as a bad password.
  const auto before=WiFi.status();
  const auto result=WiFi.begin(config.ssid.c_str(),config.key.c_str());
  if ((result==WL_CONNECT_FAILED && before!=WL_CONNECT_FAILED) ||
      !(WiFi.getMode() & WIFI_STA)) station.failedToStart();
}
static void begin(bool mounted, const String& password) {
  if (mounted) {
    if (!SPIFFS.exists("/lan.json") && SPIFFS.exists("/lan.bak"))
      SPIFFS.rename("/lan.bak","/lan.json");
    if (SPIFFS.exists("/lan.json") && !read("/lan.json",config)) config=Config{};
  }
  WiFi.persistent(false);
  WiFi.onEvent(stationEvent);
  WiFi.mode(config.valid()?WIFI_AP_STA:WIFI_AP);
  apReady=WiFi.softAP("espresso",password.c_str());
  if (!apReady) WiFi.softAPdisconnect(true);
  if (config.valid()) join();
}
static bool addressConflict() {
  if (!apReady || WiFi.status()!=WL_CONNECTED) return false;
  const auto ip=WiFi.localIP();
  return ip[0]==192 && ip[1]==168 && ip[2]==4;
}
static bool connected() {
  return !changing && config.valid() && WiFi.status()==WL_CONNECTED &&
         uint32_t(WiFi.localIP())!=0 && !addressConflict();
}
// Run in the main loop while idle. Switching the station can also move
// the AP to a different radio channel. Keep the AP for recovery.
static void service(uint32_t now) {
  static uint32_t lastDiscovery=0;
  if (changing) {
    if (now-changedAt<2500) return;
    if (mdns) { MDNS.end(); mdns=false; }
    WiFi.disconnect(false,false);
    WiFi.mode(config.valid()?WIFI_AP_STA:WIFI_AP);
    station.reset();
    if (config.valid()) join();
    changing=false;
  } else if (connected()) {
    if (!mdns && (!lastDiscovery || now-lastDiscovery>=10000)) {
      lastDiscovery=now;
      if (MDNS.begin("espresso")) {
        mdns=true;
        MDNS.addService("http","tcp",80);
      }
    }
  } else {
    if (mdns) { MDNS.end(); mdns=false; lastDiscovery=0; }
    if (config.valid() && station.retry(now,associated())) join();
  }
}
static bool apClient(AsyncWebServerRequest* r) {
  if (!apReady) return false;
  const auto here=r->client()->localIP(), peer=r->client()->remoteIP();
  if (!accessPolicy::host(true,r->host().c_str(),here.toString().c_str()) ||
      here!=WiFi.softAPIP() || peer[0]!=192 || peer[1]!=168 || peer[2]!=4) return false;
  // Refuse a packet addressed to the AP via the STA interface. Only
  // associated stations with a DHCP lease can configure the home network.
  wifi_sta_list_t radios{};
  esp_netif_sta_list_t leases{};
  if (esp_wifi_ap_get_sta_list(&radios)!=ESP_OK || esp_netif_get_sta_list(&radios,&leases)!=ESP_OK)
    return false;
  for (int i=0; i<leases.num; ++i) if (leases.sta[i].ip.addr==uint32_t(peer)) return true;
  return false;
}
static bool onLan(AsyncWebServerRequest* r) {
  if (!connected()) return false;
  const auto here=r->client()->localIP(), peer=r->client()->remoteIP();
  const auto mask=uint32_t(WiFi.subnetMask());
  return here==WiFi.localIP() && mask && (uint32_t(here)&mask)==(uint32_t(peer)&mask) &&
         accessPolicy::host(false,r->host().c_str(),here.toString().c_str());
}
static bool origin(AsyncWebServerRequest* r) {
  return accessPolicy::sameOrigin(r->host().c_str(),r->header("Origin").c_str());
}
static bool loggedIn(AsyncWebServerRequest* r) {
  return accessPolicy::paired(r->header("Cookie").c_str(),config.code.c_str());
}
const char LOGIN[] PROGMEM=R"HTML(<!doctype html>
<html lang="ja"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>espresso | 端末の登録</title>
<style>body{background:#101317;color:#eee;font:16px/1.6 system-ui;margin:12vh auto;max-width:380px;padding:20px}b{color:#ffb05e}h1{font-size:25px}p{color:#c2c8ce}input,button{font:inherit;box-sizing:border-box;padding:12px;border-radius:9px;width:100%;margin-top:10px;border:1px solid #47515b}input{background:#192029;color:#fff}button{background:#ffb05e;color:#201608;font-weight:bold}</style>
<b>ECP3220J · DOT</b><h1>スマホを登録</h1>
<p>本体の Wi-Fi「espresso」に直接つないだときに「設定」で表示される32文字の接続コードを入力してください。自宅の Wi-Fi パスワードは入力しないでください。</p>
<form method="post" action="/pair"><label>接続コード<input name="code" type="password" minlength="32" maxlength="32" pattern="[a-f0-9]{32}" autocomplete="off" required></label><button>このブラウザを登録</button></form>
<p>信頼できる家庭内 LAN でのみ使用してください。操作権限はこのブラウザの Cookie に保存されます。</p></html>)HTML";
}  // namespace home
