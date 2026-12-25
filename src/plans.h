#pragma once
#include <ArduinoJson.h>
#include "control.h"
// A rinse uses the existing timed-stage controller, without consuming a
// recipe slot or depending on any saved calibration. Set only while idle.
struct Preheat {
  static constexpr int Id = -2;
  Profile profile = {"予熱", 1, {{"予熱", false, false, 100, 0, 0, 0, Basis::Sensor, false, 0}}, false};
  bool prepare(JsonVariantConst cmd) {
    if (!cmd["seconds"].is<int>() || cmd["power"] != 100) return false;
    const int seconds = cmd["seconds"];
    if (seconds < 1 || seconds > 30) return false;
    profile.steps[0].duration = seconds * 1000U;
    return true;
  }
};
struct Plans {
  // Include space for 8 x 8 distinct, full-length stage names on reload.
  static constexpr size_t JsonCapacity = 26 * 1024;
  Profile items[MaxProfiles];
  // IDs 0..7 belong to user profiles. The calibration ID never changes as
  // users add or remove profiles and never takes up an editable slot.
  static constexpr int CalibrationId = 8;
  static constexpr int RecipeVersion = 3;
  static constexpr int LoadId = 10;
  static_assert(MaxProfiles <= CalibrationId, "reserved calibration profile ID");
  static const Profile& calibrationProfile() {
    static const Profile cal = {
      "バルブ校正", 7,
      {{"測定 1", true, false, 4,   8000, 0, 0, Basis::Sensor, false, 0},
       {"測定 2", true, false, 4.5, 8000, 0, 0, Basis::Sensor, false, 0},
       {"測定 3", true, false, 5,   8000, 0, 0, Basis::Sensor, false, 0},
       {"測定 4", true, false, 5.5, 8000, 0, 0, Basis::Sensor, false, 0},
       {"測定 5", true, false, 6,   8000, 0, 0, Basis::Sensor, false, 0},
       {"測定 6", true, false, 6.5, 8000, 0, 0, Basis::Sensor, false, 0},
       {"最大出力", false, false, 100, 8000, 0, 0, Basis::Sensor, false, 0}}, true};
    return cal;
  }
  static const Profile& loadProfile() { return Profile::loadProfile(); }
  struct Trial {
    // An imported JSON file has no controller shot ID. Zero is the in-memory
    // representation only. Numeric zero is never a valid input or output.
    uint32_t source = 0, maxSource = 0, loadSource = 0;
    Hydraulics hydraulics;
    bool valid() const {
      return (!loadSource || (source != loadSource && maxSource != loadSource)) &&
             hydraulics.dynamicValid() && hydraulics.withinLoad(hydraulics.pMax + 2.f);
    }
  } trial;
  const Profile* byId(int id) const {
    if (id == CalibrationId) return &calibrationProfile();
    if (id == LoadId) return &loadProfile();
    return id >= 0 && id < count ? &items[id] : nullptr;
  }
  int indexOf(const Profile* p) const {
    if (p == &calibrationProfile()) return CalibrationId;
    if (p == &loadProfile()) return LoadId;
    for (int i = 0; i < count; ++i)
      if (p == &items[i]) return i;
    return -1;
  }
  Hydraulics hydraulics;
  // Once a calibration has been used, clearing it must not silently turn
  // puck targets into upstream sensor targets. Missing Dynamic is a lockout.
  bool needsCalibration = false;
  Basis pressureMode() const {
    if (trial.valid()) return Basis::Trial;
    if (hydraulics.dynamicValid()) return Basis::Dynamic;
    if (hydraulics.fixedValid()) return Basis::Fixed;
    return needsCalibration ? Basis::Dynamic : Basis::Sensor;
  }
  // Store only the requested pressure. Resolve its basis and operating
  // range for every editable recipe together, never for measurements.
  void bindProfile(Profile& p, Basis mode) const {
    const auto& model = mode == Basis::Trial ? trial.hydraulics : hydraulics;
    const bool dynamic = flowCorrected(mode) && model.dynamicValid();
    for (int j = 0; j < p.count; ++j) {
      auto& s = p.steps[j];
      s.mode = s.pressure ? mode : Basis::Sensor;
      // A descending pressure ramp also requests its starting pressure.
      // Use the two setpoints, never a prior step's flag or power percentage.
      const float peak = s.pressure && s.ramp && j && p.steps[j-1].pressure
          ? fmaxf(p.steps[j-1].target, s.target) : s.target;
      s.extended = s.pressure && dynamic && !model.withinLoad(peak + model.pMax);
    }
  }
  void bindRecipes() {
    const Basis mode = pressureMode();
    needsCalibration = mode != Basis::Sensor;
    for (int i = 0; i < count; ++i) bindProfile(items[i], mode);
  }
  const Hydraulics* trialFor(const Profile* p) const {
    return p && p->usesTrial() && trial.valid() ? &trial.hydraulics : nullptr;
  }
  bool allowed(const Profile& p) const {
    return p.allowed(hydraulics,trialFor(&p));
  }
  static bool acknowledged(JsonVariantConst v) {
    return v.is<bool>() && v.as<bool>();
  }
  bool startAllowed(const Profile& p, JsonVariantConst d) const {
    if (d["v"] != 4) return false;
    if (p.measurement()) {
      if (!acknowledged(d["calAck"])) return false;
    } else if (d["recipeVersion"] != int(RecipeVersion)) return false;
    if (!allowed(p)) return false;
    if (!p.ratio()) return true;
    if (!range(d["dose"], 1, 100)) return false;
    const float goal = p.goalFor(d["dose"].as<float>());
    return isfinite(goal) && goal > drip + .5f;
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
  static const Profile& preset(int index) {
    static const Profile recipes[] = {
      {"クラシック 9 bar", 1, {{"抽出", true, false, 9, 40000, 0, 0, Basis::Sensor, false, 2}}, false},
      {"プリインフュージョン", 2,
       {{"蒸らし", true, false, 3, 8000, 0, 0, Basis::Sensor, false, 0},
        {"抽出", true, false, 9, 40000, 0, 0, Basis::Sensor, false, 2}}, false},
      {"減圧 9 → 6 bar", 2,
       {{"抽出", true, false, 9, 12000, 0, 0, Basis::Sensor, false, 0},
        {"減圧", true, true, 6, 18000, 0, 0, Basis::Sensor, false, 2}}, false},
      {"DOT 36 g", 2,
       {{"蒸らし", true, false, 3, 8000, 0, 0, Basis::Sensor, false, 0},
        {"抽出", true, false, 9, 40000, 36, 0, Basis::Sensor, false, 0}}, false}
    };
    return recipes[index];
  }
  void defaults() {
    hydraulics = Hydraulics{};
    trial = Trial{};
    needsCalibration = false;
    count = 4;
    for (int i = 0; i < count; ++i) items[i] = preset(i);
  }
  // Only the three untouched, timer-based presets change. Match the whole
  // recipe, independent of its position or the machine's calibration.
  static void convertTimedPreset(Profile& p) {
    const uint32_t priorLastMs[] = {30000, 24000, 18000};
    for (int i = 0; i < 3; ++i) {
      const Profile& next = preset(i);
      if (strcmp(p.name, next.name) || p.count != next.count) continue;
      for (int k = 0; k < next.count; ++k) {
        const auto& s = p.steps[k];
        const auto& expected = next.steps[k];
        const auto ms = k == next.count - 1 ? priorLastMs[i] : expected.duration;
        if (strcmp(s.name, expected.name) || s.pressure != expected.pressure ||
            s.target != expected.target || s.ramp != expected.ramp || s.duration != ms ||
            s.weight || s.until || s.ratio) return;
      }
      p = next;
      return;
    }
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
  static bool parse(JsonVariantConst v, Profile& p, Basis mode, bool fromEditor) {
    JsonArrayConst a = v["steps"].as<JsonArrayConst>();
    if (!name(v["name"], p.name, sizeof p.name) || !a.size() || a.size() > MaxStages) return false;
    // A built-in measurement can never be placed in an editable slot.
    if ((v.containsKey("calibration") && (!v["calibration"].is<bool>() || v["calibration"].as<bool>())) ||
        (v.containsKey("loadTest") && (!v["loadTest"].is<bool>() || v["loadTest"].as<bool>()))) return false;
    p.calibration = false;
    p.count = 0;
    uint32_t total = 0;
    for (JsonObjectConst j : a) {
      auto& s = p.steps[p.count++];
      if (!name(j["name"], s.name, sizeof s.name) || !j["bar"].is<bool>() || !j["ramp"].is<bool>() ||
          !j["ms"].is<uint32_t>() || !range(j["ms"], 500, 120000) ||
          (j.containsKey("until") && !range(j["until"], 0, 0)) ||
          (j.containsKey("weight") && !range(j["weight"], 0, 500)))
        return false;
      s.weight = j["weight"] | 0.f;
      if (s.weight > 0 && (s.weight < 1 || p.count != (int)a.size())) return false;
      s.ratio = 0;
      if (j.containsKey("ratio")) {
        if (s.weight || p.count != (int)a.size() || !range(j["ratio"], .1f, 10)) return false;
        s.ratio = j["ratio"].as<float>();
        if (!Profile::validRatio(s.ratio)) return false;
      }
      s.pressure = j["bar"];
      s.mode = s.pressure ? mode : Basis::Sensor;
      // The editor echoes the currently displayed basis. Reject stale or
      // mixed recipes rather than interpreting an upstream target as puck bar.
      if (j.containsKey("mode")) {
        if (j["mode"] != modeName(s.mode)) return false;
      } else if (fromEditor && s.mode != Basis::Sensor) return false;
      if (j.containsKey("extended") &&
          (!j["extended"].is<bool>() || (j["extended"].as<bool>() && s.mode == Basis::Sensor)))
        return false;
      s.extended = false;
      s.ramp = j["ramp"];
      s.until = 0;
      s.duration = j["ms"];
      if (!range(j["value"], s.pressure ? 0.1f : 0, s.pressure ? MaxExtendedPuck : 100)) return false;
      s.target = j["value"];
      total += s.duration;
    }
    return total <= 120000;
  }
  bool readSettings(JsonVariantConst doc) {
    if (!range(doc["kp"], 0, 30) || !range(doc["ki"], 0, 20) || !doc["rev"].is<uint32_t>() ||
        (doc.containsKey("drip") && !range(doc["drip"], 0, 10))) return false;
    hydraulics = Hydraulics{};
    if (doc.containsKey("hydraulics") && !readModel(doc["hydraulics"], hydraulics)) return false;
    // Ignore an invalid optional trial without losing unrelated plans.
    trial = Trial{};
    if (doc.containsKey("trial")) readTrial(doc["trial"]);
    drip = doc["drip"] | 1.5f;
    kp = doc["kp"];
    ki = doc["ki"];
    rev = doc["rev"];
    return true;
  }
  // Pre-versioned files contain incompatible pressure modes. Import only settings.
  bool readPrevious(JsonVariantConst doc) {
    if (doc.containsKey("recipeVersion")) return false;
    defaults();
    if (!readSettings(doc)) return false;
    bindRecipes();
    ++rev;
    return true;
  }
  bool read(JsonVariantConst doc, bool upgradeTimers = false) {
    auto a = doc["profiles"].as<JsonArrayConst>();
    if (doc["recipeVersion"] != (upgradeTimers ? 2 : int(RecipeVersion)) || !doc["needsCalibration"].is<bool>() ||
        a.isNull() || a.size() > MaxProfiles || !readSettings(doc)) return false;
    needsCalibration = doc["needsCalibration"];
    count = 0;
    const Basis mode = pressureMode();
    for (JsonVariantConst v : a) {
      if (!parse(v, items[count], mode, false)) return false;
      if (upgradeTimers) convertTimedPreset(items[count]);
      ++count;
    }
    if (upgradeTimers) ++rev;
    bindRecipes();
    return true;
  }
  static void writeProfile(JsonObject v, const Profile& p, bool resolved = true) {
    v["name"] = p.name;
    if (p.calibration) v["calibration"] = true;
    if (&p == &loadProfile()) v["loadTest"] = true;
    auto steps = v.createNestedArray("steps");
    for (int k = 0; k < p.count; k++) {
      const auto& s = p.steps[k];
      auto j = steps.createNestedObject();
      j["name"] = s.name;
      j["bar"] = s.pressure;
      if (resolved && s.mode != Basis::Sensor) j["mode"] = modeName(s.mode);
      if (resolved && s.extended) j["extended"] = true;
      j["ramp"] = s.ramp;
      j["value"] = s.target;
      j["ms"] = s.duration;
      if (resolved) j["until"] = s.until;
      j["weight"] = s.weight;
      if (s.ratio) j["ratio"] = roundf(s.ratio * 100) / 100.;
    }
  }
  static void writeModel(JsonObject h, const Hydraulics& model) {
    h["p1"]=model.p1; h["q1"]=model.q1; h["u1"]=model.u1;
    h["p2"]=model.p2; h["q2"]=model.q2; h["u2"]=model.u2;
    h["pMax"]=model.pMax; h["qMax"]=model.qMax;
    h["pLoad"]=model.pLoad; h["qLoad"]=model.qLoad;
  }
  void write(JsonDocument& doc, bool resolved = false) const {
    doc["recipeVersion"] = int(RecipeVersion);
    doc["needsCalibration"] = needsCalibration;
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
    for (int i = 0; i < count; i++) writeProfile(a.createNestedObject(), items[i], resolved);
  }
  void writeResponse(JsonDocument& doc) const {
    write(doc, true);
    writeProfile(doc.createNestedObject("calibrationProfile"), calibrationProfile());
    writeProfile(doc.createNestedObject("loadProfile"), loadProfile());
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
      if (d["v"] != 4 || d["recipeVersion"] != int(RecipeVersion) || !d["i"].is<int>()) return false;
      int i = d["i"];
      if (i < 0 || i > count || i >= MaxProfiles) return false;
      if (d["op"] == "erase" && i < count) {
        for (int k = i + 1; k < count; k++) items[k - 1] = items[k];
        --count;
      } else if (d["op"] == "save") {
        Profile candidate{};
        const Basis mode = pressureMode();
        if (!parse(d["p"], candidate, mode, true)) return false;
        bindProfile(candidate, mode);
        if (!allowed(candidate)) return false;
        items[i] = candidate;
        if (i == count) ++count;
      } else
        return false;
    }
    if (d["op"] == "saveTrial" || d["op"] == "clearTrial" || d["op"] == "hydraulics")
      bindRecipes();
    for (int k = 0; k < count; k++) {
      float goal = items[k].steps[items[k].count - 1].weight;
      if (goal > 0 && goal <= drip + .5f) return false;
    }
    ++rev;
    return true;
  }
};
