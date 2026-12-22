#pragma once
// Included after the controller state. The HTTP worker and loop share the same
// mutex as pump start, history commits and settings writes.
#include "home_wifi.h"
#include "ota.h"

FirmwareUpdate firmware;
accessPolicy::Quiet quiet;
Request* uploadOwner=nullptr;
uint32_t restartSince=0, uploadEdges=0;

bool updating() { return firmware.active() || firmware.pending(); }
bool maintenanceBusy() {
  return updating() || home::changing || pump.running() || shot.active || logbook.held();
}
bool authorized(Request* r) {
  Lock lock;
  return home::apClient(r) || (home::onLan(r) && home::loggedIn(r));
}
bool local(Request* r) { return home::origin(r) && authorized(r); }

void jsonPrivate(Request* r, JsonDocument& doc) {
  if (doc.overflowed()) return r->send(503);
  auto* response=r->beginResponseStream("application/json");
  response->addHeader("Cache-Control","no-store");
  serializeJson(doc,*response);
  r->send(response);
}
void sendCode(Request* r) {
  StaticJsonDocument<128> doc;
  doc["code"]=home::config.code;
  jsonPrivate(r,doc);
}
void pairingPage(Request* r, int status) {
  auto* out=r->beginResponse(status,"text/html; charset=utf-8",
                            (const uint8_t*)home::LOGIN,sizeof(home::LOGIN)-1);
  out->addHeader("Cache-Control","no-store");
  out->addHeader("X-Frame-Options","DENY");
  out->addHeader("Content-Security-Policy","default-src 'none'; style-src 'unsafe-inline'; form-action 'self'");
  r->send(out);
}

void homeRoutes() {
  server.on("/pair",HTTP_POST,[](Request* r){
    Lock lock;
    if (!home::origin(r) || !home::onLan(r) || !r->hasParam("code",true)) return r->send(403);
    if (r->getParam("code",true)->value()!=home::config.code) return pairingPage(r,403);
    auto* out=r->beginResponse(303);
    out->addHeader("Location","/");
    out->addHeader("Set-Cookie","espresso_lan="+home::config.code+
                              "; Path=/; Max-Age=31536000; HttpOnly; SameSite=Strict");
    out->addHeader("Cache-Control","no-store");
    r->send(out);
  });
  server.on("/network",HTTP_GET,[](Request* r){
    Lock lock;
    bool ap=home::apClient(r);
    if (!ap && !(home::onLan(r) && home::loggedIn(r))) return r->send(403);
    StaticJsonDocument<512> doc;
    bool online=home::connected();
    doc["ap"]=ap;
    doc["configured"]=home::config.valid();
    doc["connected"]=online;
    doc["ip"]=online?WiFi.localIP().toString():String();
    doc["mdns"]=online && home::mdns;
    doc["updating"]=updating();
    doc["build"]=__DATE__ " " __TIME__;
    jsonPrivate(r,doc);
  });
  server.on("/pairing",HTTP_POST,[](Request* r){
    if (!home::origin(r) || !home::apClient(r)) return r->send(403);
    Lock lock;
    if (!home::config.valid() || maintenanceBusy()) return r->send(409);
    sendCode(r);
  });
  server.on("/network",HTTP_POST,[](Request* r){
    if (!home::origin(r) || !home::apClient(r)) return r->send(403);
    bool forget=r->hasParam("forget",true) && r->getParam("forget",true)->value()=="1";
    home::Config next;
    if (!forget) {
      if (!r->hasParam("ssid",true) || !r->hasParam("key",true)) return r->send(400);
      next.ssid=r->getParam("ssid",true)->value();
      next.key=r->getParam("key",true)->value();
      next.newCode();
      if (!next.valid()) return r->send(400);
    }
    {
      Lock lock;
      if (!mounted || maintenanceBusy()) return r->send(409);
      // Keep the recovery network usable across reboots, including first setup.
      if ((!SPIFFS.exists("/settings") && !saveSettings(zero,password)) ||
          !home::store(next)) return r->send(500);
      token=esp_random();
      if (forget) r->send(204);
      else sendCode(r);
    }
    // Invalidate existing control channels when rotating the LAN code.
    live.closeAll();
  });
}

bool updateRequest(Request* r) {
  return r->contentType()=="application/octet-stream" && r->header("X-Espresso-Update")=="1" &&
         local(r);
}
bool idleForUpdate(uint32_t now) {
  dimmer::Status z;
  return !maintenanceBusy() && dimmer::initialized && !dimmer::hz(&z) &&
         quiet.ready(now,z.raw) && filter.count==5 && now-lastMs<150 &&
         isfinite(raw) && isfinite(pressure) && raw<StartPressureLimitBar && pressure<StartPressureLimitBar;
}
bool uploadSafe() {
  dimmer::Status z;
  return !pump.running() && !shot.active && !logbook.held() && !dimmer::hz(&z) &&
         z.raw==uploadEdges && !firmware.expired(millis());
}
void cancelUpload() {
  firmware.abort();
  uploadOwner=nullptr;
  token=esp_random();
}
void otaBody(Request* r,uint8_t* data,size_t len,size_t index,size_t total) {
  // Body callbacks run before the final request handler. Authenticate before
  // even the first flash operation, not just when returning the response.
  if (!index && !updateRequest(r)) return;
  Lock lock;
  if (!index) {
    if (uploadOwner || !idleForUpdate(millis()) || total!=r->contentLength()) return;
    dimmer::off();
    token=esp_random();
    uploadOwner=r;
    uploadEdges=quiet.edges;
    r->onDisconnect([r]{
      Lock lock;
      if (uploadOwner==r) cancelUpload();
    });
  }
  if (uploadOwner!=r) return;
  if (!uploadSafe() || !firmware.feed(index,data,len,total,millis())) cancelUpload();
}
void otaDone(Request* r) {
  bool allowed=updateRequest(r);
  Lock lock;
  if (uploadOwner!=r) return r->send(!allowed?403:maintenanceBusy()||!idleForUpdate(millis())?409:422);
  if (!allowed || !uploadSafe()) {
    cancelUpload();
    return r->send(allowed?409:403);
  }
  uploadOwner=nullptr;
  if (!firmware.finish()) return r->send(422);
  restartSince=millis();
  auto* out=r->beginResponse(200,"application/json","{\"restarting\":true}");
  out->addHeader("Connection","close");
  r->send(out);
}
void maintenanceLoop() {
  Lock lock;
  uint32_t now=millis();
  if (firmware.pending()) {
    if (now-restartSince>=1800) ESP.restart();
    return;
  }
  if (firmware.active()) {
    if (!uploadSafe()) cancelUpload();
    return;
  }
  if (!pump.running() && !shot.active) home::service(now);
}
