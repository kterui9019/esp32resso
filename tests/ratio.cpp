#include "../src/control.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

int main() {
  Profile p = {"brew", 2, {
    {"pre", true, false, 3, 500, 0, 0, Basis::Sensor, false, 0},
    {"brew", true, false, 9, 1000, 0, 0, Basis::Sensor, false, 2}
  }, false};
  auto& last = p.steps[1];
  Controller c;
  auto start = [&](float dose) { c.begin(1, 0, &p, 0, 0, nullptr, dose); };
  auto stopped = [&](const char* why) {
    return !c.running() && !c.output && !strcmp(c.reason, why);
  };
  assert(p.ratio() == 2 && p.goalFor(14) == 28 && p.goalFor(18) == 36);
  c.begin(1, 0, &p, 0, 0);
  assert(stopped("dose"));
  for (float invalid : {NAN, INFINITY, -1.f, 0.f, .9f, 14.15f, 100.1f}) {
    assert(isnan(p.goalFor(invalid)));
    start(invalid);
    assert(stopped("dose"));
  }
  start(1);  // 2 g cannot exceed the 1.5 g drip allowance by more than 0.5 g.
  assert(stopped("dose"));
  last.ratio = 1.5f;
  assert(p.goalFor(14.1f) == 21.2f);  // 21.15 rounds up.
  last.ratio = .1f;
  assert(isnan(p.goalFor(9)) && p.goalFor(10) == 1);
  last.ratio = 10;
  assert(isnan(p.goalFor(50.1f)) && p.goalFor(50) == 500);
  for (float invalid : {NAN, INFINITY, -1.f, .09f, 1.555f, 10.01f}) {
    last.ratio = invalid;
    assert(!p.allowed(c.hydraulics) && isnan(p.goalFor(14)));
  }
  last.ratio = 2;
  last.weight = 36;
  assert(!p.allowed(c.hydraulics) && isnan(p.goalFor(14)));
  last.weight = 0;
  p.steps[0].ratio = 2;
  assert(!p.allowed(c.hydraulics));
  p.steps[0].ratio = 0;

  start(14);
  assert(c.goalGrams == 28 && c.needsScale);
  last.ratio = 4;  // The active shot keeps its original goal.
  c.update(50, 2, 2, true, 26.4f);
  assert(c.running() && c.index == 0);
  c.update(100, 2, 2, true, dot::Reading{26.4f, 26.5f, 2, nullptr});
  assert(stopped("weight") && c.goalGrams == 28 && c.index == 0);

  last.ratio = 2;
  start(18);
  for (int t = 50; t <= 500; t += 50) c.update(t, 2, 2, true, 0);
  assert(c.running() && c.index == 1 && c.goalGrams == 36);
  c.update(550, 2, 2, true, 34.5f);
  assert(stopped("weight"));
  start(18);
  for (int t = 50; t <= 1500; t += 50) c.update(t, 2, 2, true, 0);
  assert(stopped("threshold"));
  start(18);
  c.update(50, 2, 2, true, NAN);
  assert(stopped("scale"));
  start(18);
  c.update(50, 14, 2, true, 0);
  assert(c.running() && c.needsScale);
  c.update(100,14.1f,14,true,34.5f);
  assert(stopped("weight"));
  start(14);
  c.last = c.since = 5875;
  c.update(5925,10.7f,10.65f,false,4.3f);
  assert(stopped("sync"));

  last.ratio = 0;
  last.weight = 36;
  start(NAN);
  assert(c.running() && c.goalGrams == 36 && c.needsScale);
  c.update(50, 2, 2, true, 34.5f);
  assert(stopped("weight"));
  last.weight = 0;
  start(NAN);
  assert(c.running() && !c.goalGrams && !c.needsScale);
  for (int t = 50; t <= 1500; t += 50) c.update(t, 2, 2, true);
  assert(stopped("done"));
  puts("Ratio rounding, dose validation, weight stops, safety limits and timer OK");
}
