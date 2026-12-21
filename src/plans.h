#pragma once
#include <ArduinoJson.h>
#include "control.h"
struct Plans {
  Profile items[MaxProfiles];
  int count = 0;
  float kp = 8, ki = 3, drip = 1.5f;
  uint32_t rev = 1;
  void defaults() {
    count = 4;
    items[0] = Profile{"クラシック 9 bar", 1, {{"抽出", true, false, 9, 30000, 0, 0}}};
    items[1] = Profile{"プリインフュージョン",
                       2,
                       {{"蒸らし", true, false, 3, 8000, 0, 0}, {"抽出", true, false, 9, 24000, 0, 0}}};
    items[2] = Profile{"減圧 9 → 6 bar",
                       2,
                       {{"抽出", true, false, 9, 12000, 0, 0}, {"減圧", true, true, 6, 18000, 0, 0}}};
    items[3] = Profile{
        "DOT 36 g", 2, {{"蒸らし", true, false, 3, 8000, 0, 0}, {"抽出", true, false, 9, 40000, 36, 0}}};
  }
  static bool name(JsonVariantConst v, char* dest, size_t cap) {
    const char* s = v.as<const char*>();
    if (!s || !*s || strlen(s) >= cap) return false;
    for (const char* p = s; *p; ++p)
      if ((unsigned char)*p < 32) return false;
    strcpy(dest, s);
    return true;
  }
  static bool range(JsonVariantConst v, float a, float b) {
    return v.is<float>() && isfinite(v.as<float>()) && v.as<float>() >= a && v.as<float>() <= b;
  }
  static bool parse(JsonVariantConst v, Profile& p) {
    JsonArrayConst a = v["steps"].as<JsonArrayConst>();
    if (!name(v["name"], p.name, sizeof p.name) || !a.size() || a.size() > MaxStages) return false;
    p.count = 0;
    uint32_t total = 0;
    for (JsonObjectConst j : a) {
      auto& s = p.steps[p.count++];
      if (!name(j["name"], s.name, sizeof s.name) || !j["bar"].is<bool>() || !j["ramp"].is<bool>() ||
          !j["ms"].is<uint32_t>() || !range(j["ms"], 500, 120000) || !range(j["until"], 0, 13) ||
          (j.containsKey("weight") && !range(j["weight"], 0, 500)))
        return false;
      s.weight = j["weight"] | 0.f;
      if (s.weight > 0 && (s.weight < 1 || p.count != (int)a.size() || j["until"].as<float>() != 0))
        return false;
      s.pressure = j["bar"];
      s.ramp = j["ramp"];
      s.until = j["until"];
      s.duration = j["ms"];
      if (!range(j["value"], s.pressure ? 0.1f : 0, s.pressure ? 13 : 100)) return false;
      s.target = j["value"];
      total += s.duration;
    }
    return total <= 120000;
  }
  bool read(JsonVariantConst doc) {
    auto a = doc["profiles"].as<JsonArrayConst>();
    if (a.isNull() || a.size() > MaxProfiles || !range(doc["kp"], 0, 30) || !range(doc["ki"], 0, 20) ||
        !doc["rev"].is<uint32_t>())
      return false;
    drip = doc["drip"] | 1.5f;
    if (!(drip >= 0 && drip <= 10)) return false;
    kp = doc["kp"];
    ki = doc["ki"];
    rev = doc["rev"];
    count = 0;
    for (JsonVariantConst v : a)
      if (!parse(v, items[count++])) return false;
    return true;
  }
  void write(JsonDocument& doc) const {
    doc["drip"] = drip;
    doc["kp"] = kp;
    doc["ki"] = ki;
    doc["rev"] = rev;
    auto a = doc.createNestedArray("profiles");
    for (int i = 0; i < count; i++) {
      const auto& p = items[i];
      auto v = a.createNestedObject();
      v["name"] = p.name;
      auto steps = v.createNestedArray("steps");
      for (int k = 0; k < p.count; k++) {
        const auto& s = p.steps[k];
        auto j = steps.createNestedObject();
        j["name"] = s.name;
        j["bar"] = s.pressure;
        j["ramp"] = s.ramp;
        j["value"] = s.target;
        j["ms"] = s.duration;
        j["until"] = s.until;
        j["weight"] = s.weight;
      }
    }
  }
  bool change(JsonVariantConst d) {
    if (!d["rev"].is<uint32_t>() || d["rev"] != rev) return false;
    if (d["op"] == "gains") {
      if (!range(d["kp"], 0, 30) || !range(d["ki"], 0, 20)) return false;
      if (!range(d["drip"], 0, 10)) return false;
      drip = d["drip"];
      kp = d["kp"];
      ki = d["ki"];
    } else {
      if (!d["i"].is<int>()) return false;
      int i = d["i"];
      if (i < 0 || i > count || i >= MaxProfiles) return false;
      if (d["op"] == "erase" && i < count) {
        for (int k = i + 1; k < count; k++) items[k - 1] = items[k];
        --count;
      } else if (d["op"] == "save" && parse(d["p"], items[i])) {
        if (i == count) ++count;
      } else
        return false;
    }
    for (int k = 0; k < count; k++) {
      float goal = items[k].steps[items[k].count - 1].weight;
      if (goal > 0 && goal <= drip + .5f) return false;
    }
    ++rev;
    return true;
  }
};
