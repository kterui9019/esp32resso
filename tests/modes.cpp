#include "../src/plans.h"
#include <cassert>
#include <cstdio>
#include <cstring>

// Synthetic calibration, with exactly representable boundaries for the
// fixed (8 + 5) and dynamic (4 + 6.5) worst-case target checks.
static Plans settings() {
  Plans p{};
  p.defaults();
  DynamicJsonDocument d(4096);
  assert(!deserializeJson(d, R"({"rev":1,"op":"hydraulics","hydraulics":{
    "fixed":5,"p1":5,"q1":1,"u1":40,"p2":6,"q2":3,"u2":70,"pMax":6.5,"qMax":4}})"));
  assert(p.change(d.as<JsonVariantConst>()) && p.rev == 2);
  assert(p.hydraulics.valveValid() && !p.hydraulics.dynamicValid());
  assert(!p.change(d.as<JsonVariantConst>()));  // revision conflict
  d["rev"] = 2;
  d["hydraulics"]["pLoad"] = 10.5;
  assert(!p.change(d.as<JsonVariantConst>()));  // no measured load flow
  assert(p.rev == 2 && p.hydraulics.pLoad == 0);
  d["hydraulics"]["qLoad"] = "2";
  assert(!p.change(d.as<JsonVariantConst>()));
  d["hydraulics"]["qLoad"] = 2;
  d["hydraulics"]["u2"] = 40;
  assert(!p.change(d.as<JsonVariantConst>()));
  d["hydraulics"]["u2"] = 70;
  assert(p.change(d.as<JsonVariantConst>()) && p.hydraulics.dynamicValid());
  return p;
}

static void profiles() {
  Plans p = settings();
  DynamicJsonDocument d(4096);
  assert(!deserializeJson(d, R"({"rev":3,"op":"save","i":4,"p":{"name":"mix","steps":[
    {"name":"fixed","mode":"fixed","bar":true,"ramp":false,"ms":500,"value":8,"until":0},
    {"name":"dynamic","mode":"dynamic","bar":true,"ramp":true,"ms":500,"value":4,"until":0}
  ]}})"));
  assert(p.change(d.as<JsonVariantConst>()));
  assert(p.items[4].corrected() && p.allowed(p.items[4]));
  d["rev"] = 4;
  JsonArray steps = d["p"]["steps"];
  auto rejected = [&]() {
    Plans next = p;  // same transaction boundary as the API
    assert(!next.change(d.as<JsonVariantConst>()));
    assert(p.rev == 4 && p.allowed(p.items[4]));
  };
  steps[0]["value"] = 8.01;
  rejected();
  steps[0]["value"] = 8;
  steps[1]["value"] = 4.01;
  rejected();
  steps[1]["value"] = 4;
  steps[1]["bar"] = false;
  rejected();
  steps[1]["bar"] = true;
  steps[1]["mode"] = nullptr;
  rejected();
  steps[1]["mode"] = "dynamic";
  d["p"]["calibration"] = true;
  rejected();

  // Clearing the model must not allow existing profiles to run uncorrected.
  assert(!deserializeJson(d, R"({"rev":4,"op":"hydraulics","hydraulics":{}})"));
  assert(p.change(d.as<JsonVariantConst>()));
  assert(!p.allowed(p.items[4]));
  assert(p.allowed(p.items[0]));
  Controller c;
  c.hydraulics = p.hydraulics;
  c.begin(1, 0, &p.items[4], 0, 0);
  assert(!c.running() && !c.output && !strcmp(c.reason, "model"));

  // v3 profiles have neither a model nor a per-stage mode. Reusing a
  // previously calibrated Plans must not retain either of them.
  assert(!deserializeJson(d, R"({"rev":7,"kp":8,"ki":3,"profiles":[{"name":"v3","steps":[
    {"name":"brew","bar":true,"ramp":false,"ms":500,"value":9,"until":0}
  ]}]})"));
  p = settings();
  p.items[0].calibration = true;
  p.items[0].steps[0].mode = Basis::Dynamic;
  assert(p.read(d.as<JsonVariantConst>()));
  assert(!p.items[0].calibration && !p.items[0].corrected() && !p.hydraulics.fixedValid() &&
         !p.hydraulics.dynamicValid() && p.allowed(p.items[0]));
}

static void ramps() {
  Controller c;
  c.hydraulics = settings().hydraulics;
  Profile p = {"ramp", 6, {
    {"raw", true, false, 9, 500, 0, 0, Basis::Sensor},
    {"pre", true, true, 2, 500, 0, 0, Basis::Fixed},
    {"dyn", true, true, 3, 500, 0, 0, Basis::Dynamic},
    {"pause", false, false, 0, 500, 0, 0, Basis::Sensor},
    {"pre", true, true, 1, 500, 0, 0, Basis::Fixed},
    {"raw", true, true, 8, 500, 0, 0, Basis::Sensor}
  }, false};
  c.begin(1, 0, &p, 0, 0);
  for (unsigned t = 50; t < 3000; t += 50) {
    const float bar = t == 1000 ? 12.f : t == 2000 ? 0.f : 8.f;
    c.update(t, bar, bar, true);
    assert(c.running() && c.output >= 0 && c.output <= 100);
    if (t == 500) assert(c.from == 3 && c.puckTarget == 3 && c.target == 8);
    if (t == 750) assert(c.puckTarget == 2.5f && c.target == 7.5f);
    if (t == 1000) assert(c.from == 4 && c.puckTarget == 4 && c.target <= 10.5f);
    if (t == 1250) assert(c.puckTarget == 3.5f);
    if (t == 1500) assert(!c.output && isnan(c.puckTarget) && isnan(c.drop));
    if (t == 2000) assert(c.from == 0 && c.target == 5 && isnan(c.puck));
    if (t == 2500) assert(c.from == 8 && c.target == 8 && isnan(c.puckTarget));
  }

  // A threshold can be crossed before the first computed puck target.
  // A same-basis ramp must still have a finite starting point.
  p.count = 2;
  p.steps[0] = Stage{"prime", true, false, 1, 500, 0, 0.5f, Basis::Fixed};
  c.begin(1, 0, &p, 0, 0.7f);
  c.update(50, 0.7f, 0.7f, true);
  assert(c.running() && c.index == 1 && isfinite(c.from) && isfinite(c.target));
}

int main() {
  profiles();
  ramps();
  puts("Mixed modes, transitions, calibration changes and legacy loading OK");
}
