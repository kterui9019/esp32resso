#pragma once
#include <ArduinoJson.h>
#include "control.h"
struct Plans {
  Profile items[MaxProfiles];
  // IDs 0..7 belong to user profiles. The calibration ID never changes as
  // users add or remove profiles and never takes up an editable slot.
  static constexpr int CalibrationId = 8;
  static_assert(MaxProfiles <= CalibrationId, "reserved calibration profile ID");
  static const Profile& calibrationProfile() {
    static const Profile cal = {
      "バルブ校正", 7,
      {{"測定 1", true, false, 4,   8000, 0, 0, Basis::Sensor},
       {"測定 2", true, false, 4.5, 8000, 0, 0, Basis::Sensor},
       {"測定 3", true, false, 5,   8000, 0, 0, Basis::Sensor},
       {"測定 4", true, false, 5.5, 8000, 0, 0, Basis::Sensor},
       {"測定 5", true, false, 6,   8000, 0, 0, Basis::Sensor},
       {"測定 6", true, false, 6.5, 8000, 0, 0, Basis::Sensor},
       {"最大出力", false, false, 100, 8000, 0, 0, Basis::Sensor}}, true};
    return cal;
  }
  const Profile* byId(int id) const {
    if (id == CalibrationId) return &calibrationProfile();
    return id >= 0 && id < count ? &items[id] : nullptr;
  }
  int indexOf(const Profile* p) const {
    if (p == &calibrationProfile()) return CalibrationId;
    for (int i = 0; i < count; ++i)
      if (p == &items[i]) return i;
    return -1;
  }
  Hydraulics hydraulics;
  bool allowed(const Profile& p) const { return p.allowed(hydraulics); }
  bool readModel(JsonVariantConst v) {
    if (!v.is<JsonObjectConst>()) return false;
    Hydraulics h;
    const auto readNumber = [&](const char* key, float& value) {
      if (!v.containsKey(key)) return true;
      if (!range(v[key], 0, 100)) return false;
      value = v[key].as<float>();
      return true;
    };
    if (!readNumber("fixed",h.fixed) || !readNumber("p1",h.p1) || !readNumber("q1",h.q1) ||
        !readNumber("p2",h.p2) || !readNumber("q2",h.q2) || !readNumber("u1",h.u1) ||
        !readNumber("u2",h.u2) || !readNumber("pMax",h.pMax) || !readNumber("qMax",h.qMax) ||
        !readNumber("pLoad",h.pLoad) || !readNumber("qLoad",h.qLoad)) return false;
    if (h.fixed && !h.fixedValid()) return false;
    if ((h.p1 || h.q1 || h.u1 || h.p2 || h.q2 || h.u2 || h.pMax || h.qMax) &&
        (!h.valveValid() || !(0<h.u1 && h.u1<h.u2 && h.u2<100))) return false;
    if ((h.pLoad || h.qLoad) && !h.dynamicValid()) return false;
    hydraulics=h;
    return true;
  }
  int count = 0;
  float kp = 8, ki = 3, drip = 1.5f;
  uint32_t rev = 1;
  void defaults() {
    hydraulics = Hydraulics{};
    count = 4;
    items[0] = Profile{"クラシック 9 bar", 1, {{"抽出", true, false, 9, 30000, 0, 0, Basis::Sensor}}, false};
    items[1] = Profile{"プリインフュージョン",
                       2,
                       {{"蒸らし", true, false, 3, 8000, 0, 0, Basis::Sensor}, {"抽出", true, false, 9, 24000, 0, 0, Basis::Sensor}}, false};
    items[2] = Profile{"減圧 9 → 6 bar",
                       2,
                       {{"抽出", true, false, 9, 12000, 0, 0, Basis::Sensor}, {"減圧", true, true, 6, 18000, 0, 0, Basis::Sensor}}, false};
    items[3] = Profile{
        "DOT 36 g", 2, {{"蒸らし", true, false, 3, 8000, 0, 0, Basis::Sensor}, {"抽出", true, false, 9, 40000, 36, 0, Basis::Sensor}}, false};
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
    if (v.containsKey("calibration") && !v["calibration"].is<bool>()) return false;
    p.calibration = v["calibration"] | false;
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
      s.mode = Basis::Sensor;
      if (j.containsKey("mode")) {
        if (j["mode"]=="fixed") s.mode=Basis::Fixed;
        else if (j["mode"]=="dynamic") s.mode=Basis::Dynamic;
        else if (j["mode"]!="sensor") return false;
        if (!s.pressure && s.mode!=Basis::Sensor) return false;
      }
      s.ramp = j["ramp"];
      s.until = j["until"];
      s.duration = j["ms"];
      if (!range(j["value"], s.pressure ? 0.1f : 0, s.pressure ? 13 : 100)) return false;
      s.target = j["value"];
      total += s.duration;
    }
    return total <= 120000 && (!p.calibration || p.allowed(Hydraulics{}));
  }
  bool read(JsonVariantConst doc) {
    auto a = doc["profiles"].as<JsonArrayConst>();
    if (a.isNull() || a.size() > MaxProfiles || !range(doc["kp"], 0, 30) || !range(doc["ki"], 0, 20) ||
        !doc["rev"].is<uint32_t>())
      return false;
    hydraulics = Hydraulics{};
    if (doc.containsKey("hydraulics") && !readModel(doc["hydraulics"])) return false;
    drip = doc["drip"] | 1.5f;
    if (!(drip >= 0 && drip <= 10)) return false;
    kp = doc["kp"];
    ki = doc["ki"];
    rev = doc["rev"];
    count = 0;
    for (JsonVariantConst v : a) {
      if (!parse(v, items[count])) return false;
      if (!items[count].calibration) ++count;
    }
    // Drop old v4 calibration entries. Invalidate cached indices after compaction.
    // The next normal save persists the new revision and the compacted list.
    if (static_cast<size_t>(count) != a.size()) ++rev;
    return true;
  }
  static void writeProfile(JsonObject v, const Profile& p) {
    v["name"] = p.name;
    if (p.calibration) v["calibration"] = true;
    auto steps = v.createNestedArray("steps");
    for (int k = 0; k < p.count; k++) {
      const auto& s = p.steps[k];
      auto j = steps.createNestedObject();
      j["name"] = s.name;
      j["bar"] = s.pressure;
      if (s.mode != Basis::Sensor) j["mode"] = modeName(s.mode);
      j["ramp"] = s.ramp;
      j["value"] = s.target;
      j["ms"] = s.duration;
      j["until"] = s.until;
      j["weight"] = s.weight;
    }
  }
  void write(JsonDocument& doc) const {
    auto h=doc.createNestedObject("hydraulics");
    h["fixed"]=hydraulics.fixed;
    h["p1"]=hydraulics.p1; h["q1"]=hydraulics.q1; h["u1"]=hydraulics.u1;
    h["p2"]=hydraulics.p2; h["q2"]=hydraulics.q2; h["u2"]=hydraulics.u2;
    h["pMax"]=hydraulics.pMax; h["qMax"]=hydraulics.qMax;
    h["pLoad"]=hydraulics.pLoad; h["qLoad"]=hydraulics.qLoad;
    doc["drip"] = drip;
    doc["kp"] = kp;
    doc["ki"] = ki;
    doc["rev"] = rev;
    auto a = doc.createNestedArray("profiles");
    for (int i = 0; i < count; i++) writeProfile(a.createNestedObject(), items[i]);
  }
  void writeResponse(JsonDocument& doc) const {
    write(doc);
    writeProfile(doc.createNestedObject("calibrationProfile"), calibrationProfile());
  }
  bool change(JsonVariantConst d) {
    if (!d["rev"].is<uint32_t>() || d["rev"] != rev) return false;
    if (d["op"] == "hydraulics") {
      if (!readModel(d["hydraulics"])) return false;
    } else if (d["op"] == "gains") {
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
      } else if (d["op"] == "save" && !(d["p"]["calibration"] | false) &&
                 parse(d["p"], items[i]) && allowed(items[i])) {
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
