#include "../src/plans.h"
#include <cassert>
#include <cstring>
#include <cstdio>

int main() {
  Plans plans{};
  plans.defaults();
  plans.needsCalibration = true;
  plans.bindRecipes();
  Preheat heat;
  Controller pump;
  StaticJsonDocument<512> cmd;
  cmd["v"] = 4;
  cmd["recipeVersion"] = 3;
  cmd["index"] = -2;
  cmd["power"] = 100;
  auto prepare = [&]() {return heat.prepare(cmd.as<JsonVariantConst>());};
  assert(!prepare());
  cmd["seconds"] = "5"; assert(!prepare());
  cmd["seconds"] = true; assert(!prepare());
  cmd["seconds"] = 1.5; assert(!prepare());
  cmd["seconds"] = 0; assert(!prepare());
  cmd["seconds"] = -1; assert(!prepare());
  cmd["seconds"] = 31; assert(!prepare());
  cmd["seconds"] = 5;
  cmd["power"] = 50; assert(!prepare());
  cmd["power"] = 100;
  assert(prepare());
  assert(!plans.byId(Preheat::Id) && !plans.allowed(*plans.byId(0)));
  assert(plans.startAllowed(heat.profile, cmd.as<JsonVariantConst>()));
  assert(!heat.profile.measurement() && !heat.profile.corrected());
  auto start = [&]() {
    pump.begin(1, 0, &heat.profile, 100, 1.95f);
    assert(pump.running() && !pump.needsScale && !pump.goalGrams);
  };
  auto stopped = [&](const char* why) {
    return !pump.running() && !pump.output && strcmp(pump.reason, why)==0;
  };
  const int cases[] = {1,5,30};
  for (int seconds : cases) {
    cmd["seconds"] = seconds;
    assert(prepare());
    start();
    for (int t=50; t<seconds*1000; t+=50) {
      pump.heartbeat = t;
      pump.update(t,5,5,true,NAN);
      assert(pump.running() && pump.output==100);
    }
    pump.update(seconds*1000,5,5,true,NAN);
    assert(stopped("done"));
  }
  start(); pump.update(50,5,5,false); assert(stopped("sync"));
  start(); pump.update(50,NAN,5,true); assert(stopped("sensor"));
  start(); pump.update(150,5,5,true); assert(stopped("stale"));
  start(); pump.update(50,5,5,true); pump.stop("stop", 51); assert(stopped("stop"));
  start();
  for (int t=50; t<=10000; t+=50) pump.update(t,5,5,true);
  assert(stopped("offline"));
  puts("Preheat OK: validation, independent timer, scale offline, aborts");
}
