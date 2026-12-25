#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <SPIFFS.h>
#include <esp_partition.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Adafruit_ADS1X15.h>
#include <ArduinoJson.h>
#include "pressure.h"
#include "history.h"
#include "page.h"

AsyncWebServer server(80);
AsyncWebSocket live("/ws");
Adafruit_ADS1115 adc;
#include "dimmer.h"
#include "plan_store.h"
#include "scale.h"
float grams = NAN;
using Request = AsyncWebServerRequest;
Controller pump;
Plans plans;
Preheat preheat;
uint32_t token;
float pressure = NAN, raw = NAN;
SemaphoreHandle_t mutex;
struct Lock {
  Lock() { xSemaphoreTake(mutex, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(mutex); }
};

Pressure filter;
Shot shot;
bool mounted, planError = false, recoveryKeySaved = false;
float zero = 0.5f;
#include "wifi_local.h"
static_assert(sizeof(ESPRESSO_AP_PASSWORD) >= 9 && sizeof(ESPRESSO_AP_PASSWORD) <= 64,
              "Initial Wi-Fi password must be 8-63 bytes");
String password = ESPRESSO_AP_PASSWORD;
uint32_t lastMs = 0, lastId = 0;

bool validPassword(const String& s) {
  if (s.length() < 8 || s.length() > 63) return false;
  for (char c : s)
    if (c < 32 || c > 126) return false;
  return true;
}

bool saveSettings(float offset, const String& key) {
  StaticJsonDocument<256> doc;
  doc["zero"] = offset;
  doc["password"] = key;
  File f = SPIFFS.open("/settings.tmp", "w");
  if (!f) return false;
  bool ok = serializeJson(doc, f) == measureJson(doc);
  f.close();
  File check = SPIFFS.open("/settings.tmp", "r");
  if (!ok || !check || check.size() != measureJson(doc)) return false;
  check.close();
  SPIFFS.remove("/backup");
  if (SPIFFS.exists("/settings") && !SPIFFS.rename("/settings", "/backup")) return false;
  if (!SPIFFS.rename("/settings.tmp", "/settings")) return false;
  SPIFFS.remove("/backup");
  zero = offset;
  password = key;
  recoveryKeySaved = true;
  return true;
}

String shotPath(uint32_t id) { return "/s" + String(id) + ".json"; }

void scanShots(AsyncResponseStream* out, bool summary = false) {
  File root = SPIFFS.open("/");
  bool first = true;
  for (File f = root.openNextFile(); f; f = root.openNextFile()) {
    String path = f.path();
    if (!path.startsWith("/s")) continue;
    uint32_t id = strtoul(path.c_str() + 2, nullptr, 10);
    if (!id || path != shotPath(id)) continue;
    if (id > lastId) lastId = id;
    if (out) {
      if (!first) out->print(',');
      if (summary) {
        char prefix[65] = {};
        f.read(reinterpret_cast<uint8_t*>(prefix), sizeof prefix - 1);
        const history::Summary info(prefix);
        out->print('[');
        out->print(id);
        out->print(',');
        if (info.started) out->print(info.started);
        else out->print("null");
        out->print(',');
        if (info.timed) out->print(info.duration);
        else out->print("null");
        out->print(']');
      } else out->print(id);
      first = false;
    }
  }
}

void loadStorage() {
  mounted = SPIFFS.begin(false);
  // Only format erased flash. Preserve existing data on mount failure.
  if (!mounted) {
    const auto* part =
        esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
    if (!part) return;
    uint8_t block[512];
    for (size_t i = 0; i < part->size; i += sizeof block) {
      if (esp_partition_read(part, i, block, sizeof block) != ESP_OK) return;
      for (uint8_t b : block)
        if (b != 0xff) return;
    }
    mounted = SPIFFS.begin(true);
  }
  if (!mounted) return;
  // Keep any interrupted history for read-only recovery.
  if (!SPIFFS.exists("/settings") && SPIFFS.exists("/backup")) SPIFFS.rename("/backup", "/settings");
  if (SPIFFS.exists("/settings")) {
    File f = SPIFFS.open("/settings", "r");
    StaticJsonDocument<256> doc;
    if (!deserializeJson(doc, f)) {
      String key = doc["password"] | "";
      float v = doc["zero"] | 0.5f;
      if (validPassword(key)) {
        password = key;
        recoveryKeySaved = true;
      }
      if (v >= .38f && v <= .62f) zero = v;
    }
  }
  scanShots(nullptr);
}

void loadPlans() {
  planError = !mounted || !planStore::load(SPIFFS, plans);
  if (planError) {
    // Never expose uncorrected targets if the calibration could not be read.
    plans.defaults();
    plans.needsCalibration = true;
    plans.bindRecipes();
  }
}

// All calls under mutex. No writes during pump control. Old /current.tmp
// belongs to an earlier firmware and is deliberately left untouched.
history::Archive logbook;
uint32_t stoppedAt=0, savedId=0, tempId=0;
String tempPath(uint32_t id){return id ? "/t"+String(id)+".tmp" : "/current.tmp";}
void commitHistory(){
  if (mounted && !tempId) {
    tempId=lastId+1;
    while (tempId && SPIFFS.exists(tempPath(tempId))) ++tempId;
  }
  if (mounted && (!tempId || lastId==UINT32_MAX)) {
    logbook.status=history::Conflict;
  } else {
    String tmp=tempPath(tempId), target=shotPath(lastId+1);
    if(logbook.save(SPIFFS,mounted,tmp.c_str(),target.c_str())==history::Saved) {
      savedId=++lastId;
      tempId=0;
    }
  }
  Serial.printf("History %s rows=%u saved=%lu\n",history::label(logbook.status),
                (unsigned)logbook.used,(unsigned long)savedId);
}
void flushShot(){
  shot=Shot{};
  logbook.finish(grams,pump.reason,false,esp_random());
  commitHistory();
}
void record(uint32_t now){
  if (!shot.active || logbook.held()) return;
  const bool end=shot.due(now,pump.running(),stoppedAt,pressure);
  constexpr size_t limit=sizeof(logbook.rows)/sizeof(logbook.rows[0]);
  if(logbook.used<limit && (!logbook.used || now-shot.start > logbook.rows[logbook.used-1].ms)){
    const auto tenths=[](float v)->uint8_t {
      return isfinite(v) && v>=0 && v<25.45f ? lroundf(v*10) : 255;
    };
    logbook.rows[logbook.used++]={now-shot.start,
      (int16_t)(isfinite(pressure)?lroundf(pressure*1000):-1),
      (int16_t)(isfinite(grams)?lroundf(grams*10):INT16_MIN),(uint8_t)pump.output,
      tenths(pump.running()?pump.puck:NAN), tenths(pump.running()?pump.flow:NAN),
      tenths(pump.running()?pump.puckTarget:NAN)};
  }
  if(!pump.running() && (end || logbook.used==limit)) flushShot();
}
void halt(const char* why, uint32_t now) {
  const auto trip = dimmer::off();  // Clear DIM before doing anything with telemetry.
  if (shot.active) logbook.stopped.capture(now - shot.start, raw, pressure, grams, trip);
  scale::active(false);
  pump.stop(why, now);
  stoppedAt = now;
  token = esp_random();
}
bool regRead(uint8_t address, uint16_t& value) {
  Wire.beginTransmission(0x48);
  Wire.write(address);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom((uint8_t)0x48, (size_t)2, true) != 2)
    return false;
  value = uint16_t(Wire.read()) << 8;
  value |= Wire.read();
  return true;
}
float readSensor() {
  static bool ready = false;
  uint16_t config, data;
  if (!ready) {
    Wire.beginTransmission(0x48);
    if (Wire.endTransmission() != 0) return NAN;
    adc.setGain(GAIN_TWOTHIRDS);
    adc.setDataRate(RATE_ADS1115_128SPS);
    adc.startADCReading(ADS1X15_REG_CONFIG_MUX_SINGLE_0, true);
    ready = true;
    return NAN;  // Wait one full sampling interval after configuration.
  }
  if (!regRead(1, config) || (config & 0x7fff) != 0x4080 || !regRead(0, data)) {
    ready = false;
    return NAN;
  }
  float v = adc.computeVolts((int16_t)data);
  return v >= .25f && v <= 4.75f ? v : NAN;
}
#include "maintenance.h"
#include "notes.h"
static_assert(sizeof(logbook.grind) == notes::GrindBytes + 1, "grind capacity");
StartState startState(uint32_t now, int freq) {
  if (updating() || home::changing) return StartState::Busy;
  return checkStart(logbook.held(),pump.running(),shot.active,filter.count,
                    now-lastMs,raw,pressure,freq);
}
bool canStart(uint32_t now) {
  return startState(now,dimmer::hz()) == StartState::Ready;
}
void process(float volts) {
  static StaticJsonDocument<2048> msg;
  msg.clear();
  {
    Lock lock;
    uint32_t now = millis();
    bool gap = now - lastMs >= 150;
    if (gap || !isfinite(volts)) filter.reset();
    lastMs = now;
    pressure = isfinite(volts) ? filter.sample(volts, zero) : NAN;
    raw = (volts - zero) * 4;
    dimmer::Status z;
    int freq = dimmer::hz(&z);
    quiet.sample(now,z.raw);
    msg["otaQuiet"] = quiet.ready(now,z.raw);
    msg["updating"] = updating();
    msg["zInit"] = dimmer::initialized;
    msg["zTest"] = dimmer::replayOK;
    msg["zRaw"] = z.raw;
    msg["zSkip"] = z.ignored;
    msg["zFault"] = z.faults;
    msg["zLoss"] = z.losses;
    msg["zLast"] = z.lastSkip;
    scale::Status link;
    auto dot = scale::get(&link);
    msg["link"] = link.stage;
    msg["fault"] = dot.error;
    msg["rx"] = dot.packets;
    msg["wg"] = dot.weights;
    msg["tail"] = dot.zeroTail;
    msg["unit"] = !dot.known ? -1 : dot.grams ? 0 : 1;
    const auto reading = dot.reading(millis());
    grams = reading.grams;
    msg["g"] = grams;
    msg["ble"] = !dot.connected     ? "search"
                 : dot.taring       ? "tare"
                 : dot.error == 3   ? "fail"
                 : dot.error        ? "invalid"
                 : !dot.known       ? "unit"
                 : !dot.grams       ? "oz"
                 : !isfinite(grams) ? "wait"
                                    : "ok";
    if (pump.running()) {
      if (shot.active) logbook.stopped.observe(now - shot.start, raw, pressure);
      if (gap)
        halt("stale", now);
      else {
        pump.update(now, raw, pressure, freq != 0, reading);
        if (!pump.running())
          halt(pump.reason, now);
        else if (!dimmer::set(pump.output))
          halt("sync", now);
        else if (isfinite(pump.puckTarget))
          logbook.observeTarget(pump.target);
      }
    }
    record(now);
    static uint32_t diag = 0;
    if (now - diag >= 2000 && !pump.running()) {
      Serial.printf("ADC %.3f V | %.2f bar | ZC %d Hz | DOT %s %.1f g | heap %u\n", volts, pressure,
                    freq, msg["ble"].as<const char*>(), grams, ESP.getFreeHeap());
      diag = now;
    }
    msg["t"] = now;
    msg["p"] = pressure;
    msg["rec"] = shot.active;
    msg["err"] = !mounted ? 2 : planError ? 1 : 0;
    msg["save"] = history::label(logbook.status);
    msg["held"] = logbook.held()?logbook.key:0;
    msg["saved"] = savedId;
    msg["partial"] = logbook.partial;
    msg["post"] = shot.active && !pump.running();
    msg["instant"] = raw;
    msg["sensorV"] = volts;
    msg["zeroV"] = zero;
    msg["id"] = lastId;
    msg["hz"] = freq;
    const auto decision = startState(millis(), freq);
    msg["startState"] = startLabel(decision);
    msg["ready"] = decision == StartState::Ready;
    msg["owner"] = pump.owner;
    msg["elapsed"] = pump.elapsed;
    msg["power"] = pump.output;
    msg["why"] = pump.reason;
    msg["token"] = token;
    msg["rev"] = plans.rev;
    // UI only. Send the active profile/phase to every viewer.
    const bool heating = pump.profile == &preheat.profile;
    msg["profileId"] = heating ? Preheat::Id : plans.indexOf(pump.profile);
    if (heating) msg["seconds"] = preheat.profile.steps[0].duration / 1000;
    if (shot.active && logbook.grind[0]) msg["grind"] = logbook.grind;
    msg["phaseId"] = pump.profile ? pump.index : -1;
    msg["stage"] = pump.profile ? pump.profile->steps[pump.index].name : pump.running() ? "手動" : "";
    if (pump.profile) {
      if (pump.goalGrams > 0) msg["goalGrams"] = pump.goalGrams;
      if (shot.active && logbook.ratio > 0) msg["dose"] = logbook.dose;
      const auto& step = pump.profile->steps[pump.index];
      msg["pressureMode"] = modeName(step.mode);
      if (step.pressure) msg["target"] = pump.target;
      if (isfinite(pump.flow)) msg["flow"] = pump.flow;
      if (isfinite(pump.puck)) msg["puck"] = pump.puck;
      if (isfinite(pump.drop)) msg["drop"] = pump.drop;
      if (isfinite(pump.puckTarget)) msg["puckTarget"] = pump.puckTarget;
    }
  }
  if (live.count() && live.availableForWriteAll()) {
    char buf[1408];
    size_t n = serializeJson(msg, buf, sizeof buf);
    if (n < sizeof buf) live.textAll(buf, n);
  }
}
void onSocket(AsyncWebSocket*, AsyncWebSocketClient* c, AwsEventType type, void* arg, uint8_t* data,
              size_t n) {
  uint32_t id = c->id();
  if (type == WS_EVT_CONNECT) {
    c->text(String("{\"client\":") + id + "}");
    return;
  }
  if (type == WS_EVT_DISCONNECT || type == WS_EVT_ERROR) {
    Lock lock;
    if (pump.owner == id) halt("offline", millis());
    return;
  }
  if (type != WS_EVT_DATA || !n || n > 256) return;
  auto f = static_cast<AwsFrameInfo*>(arg);
  if (!f->final || f->index || f->len != n || f->opcode != WS_TEXT) return;
  StaticJsonDocument<512> d;
  if (deserializeJson(d, data, n)) return;
  Lock lock;
  uint32_t now = millis();
  if (d["cmd"] == "stop") {
    if (pump.running())
      halt("stop", now);
    else
      token = esp_random();
    return;
  }
  if (updating() || home::changing || c->status()!=WS_CONNECTED) return;
  if (!d["t"].is<uint32_t>() || now - d["t"].as<uint32_t>() > 1000 || !d["token"].is<uint32_t>() ||
      d["token"] != token)
    return;
  if (d["cmd"] == "grams" && !shot.active && !pump.running()) {
    scale::grams();
    return;
  }
  if (d["cmd"] == "tare" && !shot.active && !pump.running()) {
    scale::tare();
    return;
  }
  if (pump.running() && pump.owner == id) {
    if (d["cmd"] == "beat" && now - pump.heartbeat < 10000) pump.heartbeat = now;
    if (d["cmd"] == "set" && !pump.profile && d["power"].is<int>() && Plans::range(d["power"], 0, 100)) {
      pump.manual = d["power"].as<int>();
      if (!pump.manual) halt("stop", now);
    }
  } else if (d["cmd"] == "start" && id && canStart(now) && d["rev"] == plans.rev &&
             d["index"].is<int>() && d["power"].is<int>()) {
    int i = d["index"], power = d["power"];
    const auto* selected = plans.byId(i);
    if (i == Preheat::Id) {
      if (!preheat.prepare(d.as<JsonVariantConst>())) return;
      selected = &preheat.profile;
    }
    const char* grind = "";
    if (d.containsKey("grind")) {
      const JsonString setting = d["grind"].as<JsonString>();
      if (!notes::validText(setting.c_str(), setting.size(), notes::GrindBytes)) return;
      if (i != Preheat::Id && (!selected || !selected->measurement())) grind = setting.c_str();
    }
    // Only a label for the history. All control deadlines still use millis().
    const uint32_t epoch = d["started_at"].is<uint32_t>() ? d["started_at"].as<uint32_t>() : 0;
    if ((!selected && i != -1) || power < 0 || power > 100 || (!selected && !power)) return;
    float dose = NAN;
    if (selected) {
      const auto& p = *selected;
      if (!plans.startAllowed(p, d.as<JsonVariantConst>())) return;
      if (p.ratio() > 0) dose = d["dose"].as<float>();
      const float goal = p.goalFor(dose);
      if (!isfinite(goal)) return;
      auto reading = scale::get();
      float w = reading.weight(millis());
      if ((p.measurement() || goal > 0) && (reading.error || !isfinite(w) || fabsf(w) > .3f ||
          (goal > 0 && goal <= plans.drip + .5f)))
        return;
    }
    if (!dimmer::set(0, true)) return;
    scale::active(true);
    pump.correction = plans.drip;
    pump.kp = plans.kp;
    pump.ki = plans.ki;
    pump.hydraulics = plans.hydraulics;
    pump.begin(id, now, selected, power, pressure, plans.trialFor(selected), dose);
    if (!pump.running()) { halt("model", now); return; }
    token = esp_random();
    if (i == Preheat::Id) return;  // No coffee shot or drip recording for a rinse.
    logbook.calibration = pump.profile && pump.profile->calibration;
    logbook.corrected = pump.profile && pump.profile->corrected();
    logbook.setGoal(dose, selected ? selected->ratio() : 0, pump.goalGrams, pump.correction, epoch, grind);
    shot.begin(now);
    logbook.used = 0;
    strcpy(logbook.name, selected ? selected->name : "手動");
    record(now);
  }
}
void routes() {
  homeRoutes();
  notesRoutes();
  server.on("/ota",HTTP_POST,otaDone,nullptr,otaBody);
  live.setFilter(local);
  live.onEvent(onSocket);
  server.on("/dot", HTTP_GET, [](Request* r) {
    if (!authorized(r)) return r->send(403);
    scale::Status link;
    auto d = scale::get(&link);
    StaticJsonDocument<768> info;
    info["version"] = "DOT 4.0";
    info["stage"] = link.stage;
    info["scans"] = link.scans;
    info["devices"] = link.devices;
    info["attempts"] = link.attempts;
    info["failure"] = link.failure;
    info["code"] = link.code;
    info["notifications"] = d.packets;
    info["weights"] = d.weights;
    info["unit"] = !d.known ? "?" : d.grams ? "g" : "oz";
    info["trailer"] = !d.weights ? "-" : d.zeroTail ? "0000" : "CRC";
    info["errors"] = d.errors;
    info["lastError"] = d.lastError;
    char hex[41] = {};
    for (size_t i = 0; i < d.badSize; i++) snprintf(hex + i * 2, 3, "%02X", d.lastBad[i]);
    info["rejected"] = hex;
    auto out = r->beginResponseStream("application/json");
    out->addHeader("Cache-Control", "no-store");
    serializeJson(info, *out);
    r->send(out);
  });
  server.on("/plans", HTTP_GET, [](Request* r) {
    if (!authorized(r)) return r->send(403);
    DynamicJsonDocument doc(Plans::JsonCapacity);
    {
      Lock lock;
      plans.writeResponse(doc);
    }
    if (doc.overflowed()) return r->send(503);
    auto out = r->beginResponseStream("application/json");
    out->addHeader("Cache-Control", "no-store");
    serializeJson(doc, *out);
    r->send(out);
  });
  server.on("/plans", HTTP_POST, [](Request* r) {
    if (!local(r) || !r->hasParam("change", true)) return r->send(403);
    DynamicJsonDocument doc(4096);
    if (deserializeJson(doc, r->getParam("change", true)->value())) return r->send(400);
    Lock lock;
    if (!mounted || updating() || pump.running() || shot.active) return r->send(409);
    static Plans next;
    next = plans;
    // Leave a failed import untouched for retry on the next boot.
    if (planError) return r->send(503);
    if ((doc["op"] == "save" || doc["op"] == "hydraulics") && doc["v"] != 4)
      return r->send(409);
    if (!next.change(doc.as<JsonVariantConst>())) return r->send(422);
    if (!planStore::save(SPIFFS, next)) return r->send(500);
    plans = next;
    token = esp_random();
    r->send(204);
  });
  server.addHandler(&live);
  server.on("/", HTTP_GET, [](Request* r) {
    if (!authorized(r)) {
      Lock lock;
      if (home::onLan(r)) return pairingPage(r);
      return r->send(403);
    }
    auto response =
        r->beginResponse(200, "text/html; charset=utf-8", (const uint8_t*)PAGE, sizeof(PAGE) - 1);
    response->addHeader("Cache-Control", "no-store");
    response->addHeader("X-Frame-Options", "DENY");
    r->send(response);
  });
  server.on("/storage", HTTP_GET, [](Request* r){
    if (!authorized(r)) return r->send(403);
    Lock lock;
    if(pump.running() || shot.active) return r->send(409);
    auto out=r->beginResponseStream("application/json");
    out->addHeader("Cache-Control","no-store");
    size_t total=mounted?SPIFFS.totalBytes():0, bytes=mounted?SPIFFS.usedBytes():0;
    out->printf("{\"mounted\":%s,\"total\":%u,\"used\":%u,\"save\":\"%s\",\"files\":[",
      mounted?"true":"false",(unsigned)total,(unsigned)bytes,history::label(logbook.status));
    if(mounted){
      File root=SPIFFS.open("/");
      bool first=true;
      for(File f=root.openNextFile();f;f=root.openNextFile()){
        String path=f.path();
        uint32_t id=0;
        if(path!="/current.tmp"){
          if(!path.startsWith("/t")) continue;
          id=strtoul(path.c_str()+2,nullptr,10);
          if(!id || path!=tempPath(id) || id==tempId) continue;
        }
        out->printf("%s[%lu,%u]",first?"":",",(unsigned long)id,(unsigned)f.size());
        first=false;
      }
    }
    out->print("]}");
    r->send(out);
  });
  server.on("/recover",HTTP_GET,[](Request* r){
    if (!authorized(r)) return r->send(403);
    if(!r->hasParam("id")) return r->send(400);
    String arg=r->getParam("id")->value();
    uint32_t id=strtoul(arg.c_str(),nullptr,10);
    if(arg!=String(id)) return r->send(400);
    Lock lock;
    if(!mounted || pump.running() || (id && id==tempId)) return r->send(409);
    String path=tempPath(id);
    if(!SPIFFS.exists(path)) return r->send(404);
    auto out=r->beginResponse(SPIFFS,path,"application/octet-stream",true);
    out->addHeader("Cache-Control","no-store");
    r->send(out);
  });
  server.on("/unsaved",HTTP_GET,[](Request* r){
    if (!authorized(r)) return r->send(403);
    Lock lock;
    if(!logbook.held() || !r->hasParam("key") ||
        r->getParam("key")->value()!=String(logbook.key)) return r->send(409);
    if(!r->hasParam("from")) return r->send(400);
    String arg=r->getParam("from")->value();
    size_t from=strtoul(arg.c_str(),nullptr,10);
    if(arg!=String(from) || from>=logbook.used) return r->send(400);
    auto out=r->beginResponseStream("application/json",1800);
    out->addHeader("Cache-Control","no-store");
    size_t bytes=0, end=from+40;
    if(logbook.encode(*out,from,end<logbook.used?end:logbook.used,bytes)!=history::Saved){
      delete out;
      return r->send(500);
    }
    r->send(out);
  });
  server.on("/unsaved",HTTP_POST,[](Request* r){
    if(!local(r) || !r->hasParam("key",true) || !r->hasParam("action",true)) return r->send(403);
    Lock lock;
    if(updating() || !logbook.held() || pump.running() || shot.active ||
        r->getParam("key",true)->value()!=String(logbook.key)) return r->send(409);
    String action=r->getParam("action",true)->value();
    if(action=="retry") {
      commitHistory();
      return r->send(logbook.held()?507:204);
    }
    if(action!="discard") return r->send(400);
    logbook.release();
    tempId=0; // Any partial file remains available under /recover.
    r->send(204);
  });
  server.on("/shots", HTTP_GET, [](Request* r) {
    if (!authorized(r)) return r->send(403);
    if (!mounted) return r->send(503);
    Lock lock;
    if (pump.running() || shot.active || updating()) return r->send(409);
    auto out = r->beginResponseStream("application/json");
    out->addHeader("Cache-Control", "no-store");
    out->print('[');
    scanShots(out, r->hasParam("summary") && r->getParam("summary")->value() == "1");
    out->print(']');
    r->send(out);
  });
  server.on("/shot", HTTP_GET | HTTP_DELETE, [](Request* r) {
    if (!authorized(r)) return r->send(403);
    if (!mounted || !r->hasParam("id")) return r->send(400);
    String arg = r->getParam("id")->value();
    uint32_t id = strtoul(arg.c_str(), nullptr, 10);
    if (!id || arg != String(id)) return r->send(400);
    String path = shotPath(id);
    if (!SPIFFS.exists(path)) return r->send(404);
    if (r->method() == HTTP_DELETE) {
      Lock lock;
      if (!home::origin(r) || updating() || pump.running() || shot.active) return r->send(409);
      if (!eraseNotes(id)) return r->send(500);
      return r->send(SPIFFS.remove(path) ? 204 : 500);
    }
    r->send(SPIFFS, path, "application/json");
  });
  server.on("/zero", HTTP_POST, [](Request* r) {
    if (!local(r)) return r->send(403);
    Lock lock;
    if (!mounted || updating() || pump.running() || shot.active || filter.count < 5 || millis() - lastMs >= 100 ||
        !isfinite(raw) || !isfinite(pressure) || raw >= .5f || pressure >= .5f ||
        filter.average < .38f || filter.average > .62f)
      return r->send(409);
    bool ok = saveSettings(filter.average, password);
    filter.reset();
    r->send(ok ? 204 : 500);
  });
  server.on("/password", HTTP_POST, [](Request* r) {
    if (!home::origin(r) || !home::apClient(r)) return r->send(403);
    if (!r->hasParam("key", true)) return r->send(400);
    String key = r->getParam("key", true)->value();
    if (!validPassword(key)) return r->send(400);
    Lock lock;
    if (!mounted || updating() || pump.running() || shot.active) return r->send(409);
    r->send(saveSettings(zero, key) ? 204 : 500);
  });
  server.begin();
}

void setup() {
  bool timerOK = dimmer::init();
  Serial.begin(115200);
  mutex = xSemaphoreCreateMutex();
  if (!mutex) abort();
  loadStorage();
  loadPlans();
  Wire.begin(8, 9);
  Wire.setTimeOut(15);
  adc.begin(0x48, &Wire);
  home::begin(mounted,password);
  token = esp_random();
  routes();
  if (xTaskCreatePinnedToCore(scale::task, "timemore", 7168, nullptr, 1, nullptr, 0) != pdPASS)
    scale::stage("memory", true);
  Serial.printf("ECP3220J Step 3 + DOT v4.0 | timer %s | pump OFF\n", timerOK ? "OK" : "FAIL");
}
void loop() {
  static uint32_t last = 0, cleaned = 0;
  if (millis() - last >= 50) {
    last = millis();
    process(readSensor());
    maintenanceLoop();
  }
  if (millis() - cleaned >= 1000) {
    live.cleanupClients();
    cleaned = millis();
  }
  delay(1);
}
