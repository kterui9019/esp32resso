#include "../src/plans.h"
#include <cassert>
#include <cstdio>
#include <cstring>

// Synthetic calibration, with exactly representable pressure boundaries.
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
  assert(!deserializeJson(d, R"({"rev":3,"v":4,"recipeVersion":3,"op":"save","i":4,"p":{"name":"brew","steps":[
    {"name":"pre","mode":"dynamic","bar":true,"ramp":false,"ms":500,"value":3,"until":0},
    {"name":"brew","mode":"dynamic","bar":true,"ramp":true,"ms":500,"value":9}
  ]}})"));
  assert(p.change(d.as<JsonVariantConst>()));
  assert(p.items[4].corrected() && p.allowed(p.items[4]));
  assert(!p.items[4].steps[0].extended && p.items[4].steps[1].extended);
  d["rev"] = 4;
  JsonArray steps = d["p"]["steps"];
  auto rejected = [&]() {
    Plans next = p;  // same transaction boundary as the API
    assert(!next.change(d.as<JsonVariantConst>()));
    assert(p.rev == 4 && p.allowed(p.items[4]));
  };
  steps[0]["value"] = 9.01;
  rejected();
  steps[0]["value"] = 3;
  steps[1]["until"] = 4;
  rejected();
  steps[1]["until"] = 0;
  steps[1]["bar"] = false;
  rejected();
  steps[1]["bar"] = true;
  for (auto basis : {"fixed", "sensor", "trial"}) {
    steps[1]["mode"] = basis;
    rejected();
  }
  steps[1]["mode"] = nullptr;
  rejected();
  steps[1].remove("mode");
  rejected();
  steps[1]["mode"] = "dynamic";
  d["p"]["calibration"] = true;
  rejected();

  // Clearing all models locks out pressure recipes, including after reboot.
  assert(!deserializeJson(d, R"({"rev":4,"op":"hydraulics","hydraulics":{}})"));
  assert(p.change(d.as<JsonVariantConst>()));
  assert(!p.allowed(p.items[4]) && !p.allowed(p.items[0]));
  assert(p.allowed(*p.byId(8)) && p.allowed(*p.byId(10)));
  Controller c;
  c.hydraulics = p.hydraulics;
  c.begin(1, 0, &p.items[4], 0, 0);
  assert(!c.running() && !c.output && !strcmp(c.reason, "model"));
  DynamicJsonDocument doc(Plans::JsonCapacity);
  p.write(doc);
  Plans next{};
  assert(next.read(doc.as<JsonVariantConst>()) && next.needsCalibration);
  assert(next.count == 5 && !next.allowed(next.items[4]));
  // Output-only steps do not need a pressure model.
  assert(!deserializeJson(d, R"({"rev":5,"v":4,"recipeVersion":3,"op":"save","i":5,"p":{"name":"power","steps":[
    {"name":"power","bar":false,"ramp":false,"ms":500,"value":50}]}})"));
  assert(next.change(d.as<JsonVariantConst>()) && next.allowed(next.items[5]));
  assert(!deserializeJson(d, R"({"rev":6,"op":"hydraulics","hydraulics":{"fixed":5}})"));
  assert(next.change(d.as<JsonVariantConst>()) && next.allowed(next.items[4]));
  assert(next.items[4].steps[0].mode == Basis::Fixed && !next.items[4].steps[1].extended);
  assert(!next.items[5].corrected() && next.allowed(next.items[5]));

  // Uncalibrated upgrades reset the list, never reusing a previous model.
  assert(!deserializeJson(d, R"({"rev":7,"kp":8,"ki":3,"profiles":[{"name":"v3","steps":[]}]})"));
  assert(!next.read(d.as<JsonVariantConst>()));
  assert(next.readPrevious(d.as<JsonVariantConst>()) && next.count==4 && next.rev==8);
  assert(!next.needsCalibration && !next.items[0].corrected() && !next.hydraulics.fixedValid() &&
         !next.hydraulics.dynamicValid() && next.allowed(next.items[0]));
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

static void descending() {
  Plans p = settings();
  // Synthetic trial with 6.25 bar of calibrated headroom.
  p.trial.hydraulics = p.hydraulics;
  p.trial.hydraulics.pLoad = 12.75f;
  assert(p.trial.valid());
  p.bindRecipes();
  auto& recipe = p.items[2];
  assert(recipe.steps[0].extended && recipe.steps[1].extended && p.allowed(recipe));
  Controller c;
  c.hydraulics = p.hydraulics;
  c.begin(1, 0, &recipe, 0, 0, p.trialFor(&recipe), 14);
  for (unsigned t = 50; t < 30000; t += 50) {
    c.heartbeat = t;
    c.update(t, 12, 12, true, 0);
    assert(c.running() && c.output >= 0 && c.output <= 100);
    const float goal = t <= 12000 ? 9.f : 9.f - (t - 12000) / 6000.f;
    assert(fabsf(c.puckTarget - goal) < 1e-5f);
    assert(fabsf(c.target - (goal + c.drop)) < 1e-5f);
    if (t == 12000) assert(c.from == 9 && c.target > 13);
  }
  c.update(30000, 12, 12, true, 0);
  assert(!c.running() && !strcmp(c.reason, "threshold"));
  // Do not inherit the extended flag, a percentage, or an instantaneous step.
  recipe.steps[2] = recipe.steps[1];
  recipe.steps[1].ratio = 0;
  recipe.count = 3;
  p.bindRecipes();
  assert(recipe.steps[1].extended && !recipe.steps[2].extended);
  recipe.steps[1].ramp = false;
  p.bindRecipes();
  assert(!recipe.steps[1].extended);
  recipe.steps[1].ramp = true;
  recipe.steps[0].pressure = false;
  recipe.steps[0].target = 100;
  p.bindRecipes();
  assert(!recipe.steps[1].extended);
  recipe = Plans::preset(2);
  p.trial = Plans::Trial{};
  p.hydraulics.pLoad = 13;
  p.bindRecipes();
  assert(recipe.steps[1].mode == Basis::Dynamic && recipe.steps[1].extended);
  p.hydraulics = Hydraulics{};
  p.hydraulics.fixed = 5;
  p.bindRecipes();
  assert(recipe.steps[1].mode == Basis::Fixed && !recipe.steps[1].extended);
  c.hydraulics = p.hydraulics;
  c.begin(1, 0, &recipe, 0, 0, nullptr, 14);
  for (unsigned t = 50; t <= 21000; t += 50) {
    c.heartbeat = t;
    c.update(t, 13, 13, true, 0);
    assert(c.running());
    if (t == 12000) assert(c.from == 9 && c.target == 14);
    if (t == 21000) assert(c.target == 12.5f && c.puckTarget == 7.5f);
  }
  c.update(21050, 12, 12, true, 26.5f);
  assert(!c.running() && !strcmp(c.reason, "weight"));
  p.hydraulics.fixed = 7;
  p.bindRecipes();
  assert(p.allowed(recipe) && !recipe.steps[0].extended && !recipe.steps[1].extended);
  p.hydraulics.fixed = 7.1f;
  p.bindRecipes();
  assert(!p.allowed(recipe) && p.allowed(*p.byId(8)) && p.allowed(*p.byId(10)));
}

int main() {
  profiles();
  ramps();
  descending();
  puts("Global recipe basis, transitions, calibration lockout and reset OK");
}
