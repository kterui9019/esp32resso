#pragma once
#include <NimBLEDevice.h>
#include "dot.h"
namespace scale {
static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static dot::State state;
static dot::Decoder decoder;
static bool queued = false, setUnit = false, busy = false;
struct Status {
  const char *stage = "init", *failure = "";
  int scans = 0, devices = 0, attempts = 0, code = 0;
};
static Status status;
void stage(const char* message, bool failed = false, int code = 0) {
  portENTER_CRITICAL(&guard);
  status.stage = message;
  if (failed) {
    status.failure = message;
    status.code = code;
  }
  portEXIT_CRITICAL(&guard);
}
dot::State get(Status* info = nullptr) {
  portENTER_CRITICAL(&guard);
  auto copy = state;
  if (info) *info = status;
  portEXIT_CRITICAL(&guard);
  return copy;
}
void active(bool on) {
  portENTER_CRITICAL(&guard);
  busy = on;
  portEXIT_CRITICAL(&guard);
}
bool inUse() {
  portENTER_CRITICAL(&guard);
  bool result = busy;
  portEXIT_CRITICAL(&guard);
  return result;
}
void reset(bool connected) {
  portENTER_CRITICAL(&guard);
  if (connected) {
    state = dot::State{};
    state.connected = true;
  } else {
    state.connected = false;
    state.invalidate();
    state.taring = false;
  }
  decoder.used = 0;
  queued = setUnit = false;
  portEXIT_CRITICAL(&guard);
}
void grams() {
  portENTER_CRITICAL(&guard);
  if (state.connected && !busy && !state.taring && !state.grams) {
    setUnit = true;
    state.invalidate();
  }
  portEXIT_CRITICAL(&guard);
}
void tare() {
  portENTER_CRITICAL(&guard);
  if (state.connected && state.grams && !busy && !state.taring) {
    state.invalidate();
    state.taring = queued = true;
    state.tareAt = millis();
    state.error = 0;
  }
  portEXIT_CRITICAL(&guard);
}
void notify(NimBLERemoteCharacteristic*, uint8_t* b, size_t n, bool) {
  portENTER_CRITICAL(&guard);
  if (state.connected) decoder.push(state, b, n, millis());
  portEXIT_CRITICAL(&guard);
}
class Link : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient*) override { reset(false); }
};
static Link linkCallbacks;
void session(NimBLEClient* client, NimBLEAddress& saved, bool& verified) {
  stage("model");
  auto info = client->getService("180a");
  auto model = info ? info->getCharacteristic("2a24") : nullptr;
  if (!model) return stage("noModel", true);
  String m(model->readValue().c_str());
  m.trim();
  m.toUpperCase();
  if (m != "TES017") return stage("other", true);
  stage("gatt");
  auto service = client->getService("fff0");
  if (!service) return stage("noService", true);
  auto rx = service->getCharacteristic("fff1"), tx = service->getCharacteristic("fff2");
  if (!rx || !tx || !rx->canNotify() || !tx->canWriteNoResponse()) return stage("noChar", true);
  stage("subscribe");
  reset(true);
  if (!rx->subscribe(true, notify, true)) return stage("noNotify", true);
  saved = client->getPeerAddress();
  verified = true;
  stage("stream");
  uint32_t start = millis(), asked = start - 1200;
  while (client->isConnected()) {
    portENTER_CRITICAL(&guard);
    bool sendTare = queued && !busy, writeUnit = setUnit && !busy;
    if (writeUnit) {
      state.unitPending = true;
      state.unitAt = millis();
      state.known = state.grams = false;
    }
    queued = setUnit = false;
    auto s = state;
    portEXIT_CRITICAL(&guard);
    uint32_t now = millis();
    if (!s.connected) break;
    // Keep a live connection for diagnostics even on unit/CRC errors.
    // Loss of usable data still invalidates the weight after 600 ms.
    if (now - (s.packets ? s.received : start) >= 15000) return stage("silent", true);
    if (writeUnit) {
      uint8_t request[9];
      dot::setGrams(request);
      if (!tx->writeValue(request, sizeof request, false)) return stage("write", true);
      asked = now - 800;
    } else if (sendTare || (!s.known && now - asked >= 1000)) {
      uint8_t buf[8];
      dot::command(buf, sendTare);
      if (!tx->writeValue(buf, sizeof buf, false)) return stage("write", true);
      asked = now;
    }
    delay(40);
  }
  stage("lost", true);
}
void task(void*) {
  NimBLEDevice::init("");
  auto scanner = NimBLEDevice::getScan();
  scanner->setActiveScan(true);
  scanner->setInterval(100);
  scanner->setWindow(60);
  scanner->setMaxResults(64);
  auto client = NimBLEDevice::createClient();
  if (!client) {
    stage("memory", true);
    vTaskDelete(nullptr);
    return;
  }
  client->setClientCallbacks(&linkCallbacks, false);
  client->setConnectTimeout(5);
  NimBLEAddress saved;
  bool verified = false;
  for (;;) {
    if (inUse() || client->isConnected()) {
      delay(500);
      continue;
    }
    stage("scan");
    auto results = scanner->start(3, false);
    portENTER_CRITICAL(&guard);
    ++status.scans;
    status.devices = results.getCount();
    portEXIT_CRITICAL(&guard);
    int best = -1, priority = 0;
    bool unnamed = false;
    for (int i = 0; i < results.getCount(); ++i) {
      auto device = results.getDevice(i);
      String name(device.getName().c_str());
      name.trim();
      name.toLowerCase();
      bool service = device.isAdvertisingService(NimBLEUUID((uint16_t)0xfff0));
      bool dotName = name.indexOf("tes017") >= 0 || name == "dot" ||
                     (name.indexOf("dot") >= 0 && (name.indexOf("timemore") >= 0 || service));
      if (!name.length() && service) unnamed = true;
      int score = (verified && device.getAddress() == saved) ? 3 : dotName ? (service ? 2 : 1) : 0;
      if (score > priority) {
        best = i;
        priority = score;
      }
    }
    if (best >= 0 && !inUse()) {
      auto device = results.getDevice(best);
      portENTER_CRITICAL(&guard);
      ++status.attempts;
      portEXIT_CRITICAL(&guard);
      stage("connect");
      if (client->connect(&device)) {
        session(client, saved, verified);
        reset(false);
        if (client->isConnected()) client->disconnect();
      } else
        stage("retry", true, client->getLastError());
    } else if (!inUse())
      stage(unnamed ? "unnamed" : "missing");
    scanner->clearResults();
    delay(1800);
  }
}
}  // namespace scale
