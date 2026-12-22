#pragma once
#include <ArduinoJson.h>
#include "control.h"
struct Plans {
  // Include space for 8 x 8 distinct, full-length stage names on reload.
  static constexpr size_t JsonCapacity = 26 * 1024;
  Profile items[MaxProfiles];
  // IDs 0..7 belong to user profiles. The calibration ID never changes as
  // users add or remove profiles and never takes up an editable slot.
  static constexpr int CalibrationId = 8;
  static constexpr int TrialId = 9;
  static constexpr int LoadId = 10;
  static_assert(MaxProfiles <= CalibrationId, "reserved calibration profile ID");
  static const Profile& calibrationProfile() {
    static const Profile cal = {
      "バルブ校正", 7,
      {{"測定 1", true, false, 4,   8000, 0, 0, Basis::Sensor, false},
       {"測定 2", true, false, 4.5, 8000, 0, 0, Basis::Sensor, false},
       {"測定 3", true, false, 5,   8000, 0, 0, Basis::Sensor, false},
       {"測定 4", true, false, 5.5, 8000, 0, 0, Basis::Sensor, false},
       {"測定 5", true, false, 6,   8000, 0, 0, Basis::Sensor, false},
       {"測定 6", true, false, 6.5, 8000, 0, 0, Basis::Sensor, false},
       {"最大出力", false, false, 100, 8000, 0, 0, Basis::Sensor, false}}, true};
    return cal;
  }
  static const Profile& trialProfile() {
    static const Profile pre = {
      "暫定 2 bar 蒸らし", 3,
      {{"蒸らし", true,  false, 2,  8000,  0, 0, Basis::Dynamic, false},
       {"休止",   false, false, 0,  5000,  0, 0, Basis::Sensor, false},
       {"抽出",   true,  false, 9, 30000, 35, 0, Basis::Sensor, false}}, false};
    return pre;
  }
  static const Profile& loadProfile() { return Profile::loadProfile(); }
  struct Trial {
    // An imported JSON file has no controller shot ID. Zero is the in-memory
    // representation only. Numeric zero is never a valid input or output.
    uint32_t source = 0, maxSource = 0, loadSource = 0;
    Hydraulics hydraulics;
    bool valid() const {
      return (!loadSource || (source != loadSource && maxSource != loadSource)) &&
             trialProfile().allowed(hydraulics);
    }
  } trial;
  const Profile* byId(int id) const {
    if (id == CalibrationId) return &calibrationProfile();
    if (id == LoadId) return &loadProfile();
    if (id == TrialId && trial.valid()) return &trialProfile();
    return id >= 0 && id < count ? &items[id] : nullptr;
  }
  int indexOf(const Profile* p) const {
    if (p == &calibrationProfile()) return CalibrationId;
    if (p == &loadProfile()) return LoadId;
    if (p == &trialProfile() && trial.valid()) return TrialId;
    for (int i = 0; i < count; ++i)
      if (p == &items[i]) return i;
    return -1;
  }
  Hydraulics hydraulics;
  // Preserve the legacy preset's 'dynamic' step. User recipes must opt in
  // per stage with 'trial'; 'dynamic' still uses normal calibration.
  const Hydraulics& modelFor(const Profile* p) const {
    return p == &trialProfile() ? trial.hydraulics : hydraulics;
  }
  const Hydraulics* trialFor(const Profile* p) const {
    return p && p->usesTrial() && trial.valid() ? &trial.hydraulics : nullptr;
  }
  bool allowed(const Profile& p) const {
    return &p == &trialProfile() ? trial.valid() : p.allowed(hydraulics,trialFor(&p));
  }
  static bool acknowledged(JsonVariantConst v) {
    return v.is<bool>() && v.as<bool>();
  }
  bool startAllowed(const Profile& p, JsonVariantConst d) const {
    if ((p.measurement() || p.corrected()) && d["v"] != 4) return false;
    if (p.measurement() && !acknowledged(d["calAck"])) return false;
    if ((&p == &trialProfile() || p.usesTrial()) && !acknowledged(d["trialAck"])) return false;
    return allowed(p);
  }
  static bool readModel(JsonVariantConst v, Hydraulics& out) {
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
    out=h;
    return true;
  }
  static bool readSource(JsonVariantConst v, uint32_t& id) {
    if (v.is<const char*>() && v == "json") {
      id = 0;
      return true;
    }
    if (!v.is<uint32_t>()) return false;
    id = v.as<uint32_t>();
    return id > 0;
  }
  static void writeSource(JsonObject v, const char* key, uint32_t id) {
    if (id) v[key] = id;
    else v[key] = "json";
  }
  bool readTrial(JsonVariantConst v) {
    Trial next;
    if (!readSource(v["source"], next.source) || !readSource(v["maxSource"], next.maxSource) ||
        !readSource(v["loadSource"], next.loadSource) || v["hydraulics"].containsKey("fixed")) return false;
    if (!readModel(v["hydraulics"], next.hydraulics) || !next.valid()) return false;
    trial = next;
    return true;
  }
  int count = 0;
  float kp = 8, ki = 3, drip = 1.5f;
  uint32_t rev = 1;
  void defaults() {
    hydraulics = Hydraulics{};
    trial = Trial{};
    count = 4;
    items[0] = Profile{"クラシック 9 bar", 1, {{"抽出", true, false, 9, 30000, 0, 0, Basis::Sensor, false}}, false};
    items[1] = Profile{"プリインフュージョン",
                       2,
                       {{"蒸らし", true, false, 3, 8000, 0, 0, Basis::Sensor, false}, {"抽出", true, false, 9, 24000, 0, 0, Basis::Sensor, false}}, false};
    items[2] = Profile{"減圧 9 → 6 bar",
                       2,
                       {{"抽出", true, false, 9, 12000, 0, 0, Basis::Sensor, false}, {"減圧", true, true, 6, 18000, 0, 0, Basis::Sensor, false}}, false};
    items[3] = Profile{
        "DOT 36 g", 2, {{"蒸らし", true, false, 3, 8000, 0, 0, Basis::Sensor, false}, {"抽出", true, false, 9, 40000, 36, 0, Basis::Sensor, false}}, false};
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
    if (v.containsKey("loadTest") && (!v["loadTest"].is<bool>() || v["loadTest"].as<bool>())) return false;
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
        else if (j["mode"]=="trial") s.mode=Basis::Trial;
        else if (j["mode"]!="sensor") return false;
        if (!s.pressure && s.mode!=Basis::Sensor) return false;
      }
      if (j.containsKey("extended") && !j["extended"].is<bool>()) return false;
      s.extended = j["extended"] | false;
      if (s.extended && s.mode == Basis::Sensor) return false;
      s.ramp = j["ramp"];
      s.until = j["until"];
      s.duration = j["ms"];
      if (!range(j["value"], s.pressure ? 0.1f : 0,
                 s.extended ? MaxExtendedPuck : s.pressure ? 13 : 100)) return false;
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
    if (doc.containsKey("hydraulics") && !readModel(doc["hydraulics"], hydraulics)) return false;
    // Ignore an invalid optional trial without losing unrelated plans.
    trial = Trial{};
    if (doc.containsKey("trial")) readTrial(doc["trial"]);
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
    if (&p == &loadProfile()) v["loadTest"] = true;
    auto steps = v.createNestedArray("steps");
    for (int k = 0; k < p.count; k++) {
      const auto& s = p.steps[k];
      auto j = steps.createNestedObject();
      j["name"] = s.name;
      j["bar"] = s.pressure;
      if (s.mode != Basis::Sensor) j["mode"] = modeName(s.mode);
      if (s.extended) j["extended"] = true;
      j["ramp"] = s.ramp;
      j["value"] = s.target;
      j["ms"] = s.duration;
      j["until"] = s.until;
      j["weight"] = s.weight;
    }
  }
  static void writeModel(JsonObject h, const Hydraulics& model) {
    h["p1"]=model.p1; h["q1"]=model.q1; h["u1"]=model.u1;
    h["p2"]=model.p2; h["q2"]=model.q2; h["u2"]=model.u2;
    h["pMax"]=model.pMax; h["qMax"]=model.qMax;
    h["pLoad"]=model.pLoad; h["qLoad"]=model.qLoad;
  }
  void write(JsonDocument& doc) const {
    auto h=doc.createNestedObject("hydraulics");
    h["fixed"]=hydraulics.fixed;
    writeModel(h, hydraulics);
    if (trial.valid()) {
      auto v = doc.createNestedObject("trial");
      writeSource(v, "source", trial.source);
      writeSource(v, "maxSource", trial.maxSource);
      writeSource(v, "loadSource", trial.loadSource);
      writeModel(v.createNestedObject("hydraulics"), trial.hydraulics);
    }
    doc["drip"] = drip;
    doc["kp"] = kp;
    doc["ki"] = ki;
    doc["rev"] = rev;
    auto a = doc.createNestedArray("profiles");
    for (int i = 0; i < count; i++) writeProfile(a.createNestedObject(), items[i]);
  }
  void writeResponse(JsonDocument& doc) const {
    write(doc);
    doc["trialModes"]=true;
    writeProfile(doc.createNestedObject("calibrationProfile"), calibrationProfile());
    writeProfile(doc.createNestedObject("loadProfile"), loadProfile());
    if (trial.valid()) writeProfile(doc.createNestedObject("trialProfile"), trialProfile());
  }
  bool change(JsonVariantConst d) {
    if (!d["rev"].is<uint32_t>() || d["rev"] != rev) return false;
    if (d["op"] == "saveTrial") {
      if (d["v"] != 4 || !acknowledged(d["trialAck"]) || !readTrial(d["trial"])) return false;
    } else if (d["op"] == "clearTrial") {
      if (d["v"] != 4) return false;
      trial = Trial{};
    } else if (d["op"] == "hydraulics") {
      if (!readModel(d["hydraulics"], hydraulics)) return false;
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
      } else if (d["op"] == "save" && !(d["p"]["calibration"] | false)) {
        Profile candidate{};
        if (!parse(d["p"], candidate) || !allowed(candidate)) return false;
        // Old v4 editors would map 'trial' to raw sensor pressure on save.
        if ((candidate.usesTrial() || (i<count && items[i].usesTrial())) &&
            (d["v"] != 4 || !acknowledged(d["trialModes"]))) return false;
        items[i] = candidate;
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
