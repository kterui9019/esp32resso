#include "../src/control.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

static Hydraulics sample() {
  Hydraulics h;
  h.fixed = 5;
  h.p1 = 5;
  h.q1 = 1.19f;
  h.p2 = 6;
  h.q2 = 2.90f;
  h.pMax = 6.6f;
  h.qMax = 4.45f;
  // Illustrative phase commands and load measurement, not machine defaults.
  h.u1 = 48;
  h.u2 = 70;
  h.pLoad = 12;
  h.qLoad = 1.75f;
  return h;
}
static void near(float x, float expected) { assert(fabsf(x - expected) < 1e-5f); }

static void extendedPressure() {
  const Hydraulics h = sample();
  Profile p = {"extended", 2, {
    {"brew", true, false, 9, 500, 0, 0, Basis::Trial, true},
    {"finish", true, true, 2, 500, 35, 0, Basis::Trial, false}
  }, false};
  auto& brew = p.steps[0];
  assert(p.allowed({}, &h) && !p.allowed(h));
  brew.extended = false;
  assert(!p.allowed({}, &h));
  brew.extended = true;
  for (float bad : {0.f, 9.1f, INFINITY, NAN}) {
    brew.target = bad;
    assert(!p.allowed({}, &h));
  }
  brew.target = 9;
  Controller c;
  c.begin(1, 0, &p, 0, 0, &h);
  for (unsigned t = 50; t <= 750; t += 50) {
    const float bar = t == 50 ? 0.f : 12.f;
    c.update(t, bar, bar, true, 0);
    assert(c.running() && c.output >= 0 && c.output <= 100);
    if (t < 500) {
      assert(c.target > 13 && c.puckTarget == 9);
      near(c.target, 9 + c.drop);
      if (t == 50) assert(c.output == 100 && isnan(c.puck));
      else assert(c.puck < 9);
    } else {
      near(c.from, h.pLoad - h.pMax);
      assert(c.target <= h.pLoad);
    }
  }
  c.update(800, 10, 10, true, 33.5f);
  assert(!c.running() && c.output == 0 && !strcmp(c.reason, "weight"));
  for (bool instant : {true, false}) {
    c.begin(1, 0, &p, 0, 0, &h);
    c.update(50, instant ? 14 : 12, instant ? 12 : 14, true, 0);
    assert(c.running() && c.target>13 && c.output<=100);
    near(c.target, 9 + c.drop);
  }
  c.begin(1, 0, &p, 0, 0, &h);
  c.trialFlow = NAN;
  c.update(50, 0, 0, true, 0);
  assert(!c.running() && c.output == 0 && !strcmp(c.reason, "model"));

  // Dynamic correction tracks both sides of 13 bar without a discontinuity.
  p.count = 1;
  brew.mode = Basis::Dynamic;
  c.hydraulics = h;
  c.begin(1, 0, &p, 0, 0);
  c.update(50, 13, 13, true);
  assert(c.running() && c.target > 13 && c.output > 0);
  near(c.target, 9 + c.drop);
  c.hydraulics.p1 = 3;
  c.hydraulics.p2 = 4;
  c.hydraulics.pMax = 4;
  c.begin(1, 0, &p, 0, 0);
  c.update(50, 0, 0, true);
  assert(c.running() && c.puckTarget == 9 && c.target < 13);
  near(c.target, 9 + c.drop);
  brew.mode = Basis::Fixed;
  brew.extended = false;
  c.hydraulics.fixed = 3;
  c.begin(1, 0, &p, 0, 0);
  c.update(50, 0, 0, true);
  c.update(100, 12, 12, true);
  assert(c.running() && c.target == 12 && c.puckTarget == 9 && c.puck == 9);
  c.hydraulics.fixed = 5;
  c.begin(1, 0, &p, 0, 0);
  c.update(50, 0, 0, true);
  assert(c.running() && c.target == 14 && c.puckTarget == 9 && c.output == 100);
  c.update(100, 13, 13, true);
  assert(c.running() && c.output > 0 && c.puck == 8);
  c.update(150, 14, 14, true);
  assert(c.running() && c.puck == 9 && c.target == 14);
  c.update(200, 15, 15, true);
  assert(c.running() && c.output == 0);
  // Requests beyond the sensor span fail before arming, never mid-shot.
  brew.target = 9.1f;
  assert(!p.allowed(c.hydraulics));
  brew.target = 9;
  brew.mode = Basis::Trial;
  brew.extended = true;
  Hydraulics large = h;
  large.pMax = 7;
  assert(p.allowed({}, &large));
  large.pMax = 7.1f;
  assert(large.dynamicValid() && !p.allowed({}, &large));
  c.begin(1, 0, &p, 0, 0, &large);
  assert(!c.running() && !c.output);
}

static void sharedCalibration() {
  Hydraulics normal = sample(), shared = sample();
  shared.p1 = 3; shared.p2 = 4; shared.pMax = 4.3f; shared.pLoad = 6.6f;
  assert(shared.dynamicValid());
  Profile p = {"mixed", 6, {
    {"fill", false, false, 100, 500, 0, 0, Basis::Sensor, false},
    {"shared", true, true, 2.3f, 500, 0, 0, Basis::Trial, false},
    {"normal", true, true, 3, 500, 0, 0, Basis::Dynamic, false},
    {"fixed", true, false, 2, 500, 0, 0, Basis::Fixed, false},
    {"shared", true, false, 1, 500, 0, 0, Basis::Trial, false},
    {"raw", true, false, 9, 500, 35, 0, Basis::Sensor, false}
  }, false};
  assert(!p.allowed(normal) && p.allowed(normal,&shared));
  assert(!p.allowed(Hydraulics{},&shared)); // no fallback for normal stages either
  p.steps[1].target=2.31f;
  assert(!p.allowed(normal,&shared));
  p.steps[1].target=2.3f; // 4.3f + 2.3f can round one float above 6.6f
  Controller c;
  c.hydraulics = normal;
  c.begin(1,0,&p,0,0,&shared);
  float expected=0, regular=0;
  for (unsigned t=50; t<3000; t+=50) {
    float bar=t<=450 ? 0 : 9;
    expected += (shared.flow(c.output,bar)-expected)/7;
    regular += (normal.flow(c.output,bar)-regular)/7;
    c.update(t,bar,bar,true,0);
    assert(c.running());
    if (t==500) {
      near(c.from,2.3f);
      near(c.flow,expected);
      assert(c.target<=shared.pLoad);
    }
    if (c.index==1 || c.index==4) {
      near(c.drop,shared.offset(expected));
      assert(c.target<=shared.pLoad);
    }
    if (c.index==2) near(c.drop,normal.offset(regular));
    if (c.index==3) near(c.target,7);
    if (c.index==5) assert(c.target==9 && isnan(c.puckTarget));
  }
  c.update(3000,9,9,true,33.5f);
  assert(!c.running() && !strcmp(c.reason,"weight"));
  c.begin(1,0,&p,0,0);
  assert(!c.running() && !strcmp(c.reason,"model")); // no stale snapshot
  c.begin(1,0,&p,0,0,&shared);
  c.update(50,14,0,true,0);
  assert(c.running() && c.index==0 && c.output==100);
}

int main() {
  sharedCalibration();
  extendedPressure();
  Hydraulics empty;
  assert(!empty.fixedValid() && !empty.valveValid() && !empty.dynamicValid());
  assert(isnan(empty.flow(50, 5)) && isnan(empty.offset(2)));
  for (float f : {0.1f, 10.f}) {
    empty.fixed = f;
    assert(empty.fixedValid() && !empty.dynamicValid());
  }
  const Hydraulics h = sample();
  assert(h.fixedValid() && h.valveValid() && h.dynamicValid());
  near(h.offset(0), 5 - 1.19f / 1.71f);
  near(h.offset(h.q1), h.p1);
  near(h.offset(h.q2), h.p2);
  near(h.offset((h.q1 + h.q2) / 2), 5.5f);
  near(h.offset(h.qMax), h.pMax);
  near(h.offset(100), h.pMax);

  // Reproduce all four flow measurements and interpolate each segment.
  near(h.flow(0, 5), 0);
  near(h.flow(h.u1, h.p1), h.q1);
  near(h.flow(h.u2, h.p2), h.q2);
  near(h.flow(100, h.pMax), h.qMax);
  near(h.flow(100, h.pLoad), h.qLoad);
  near(h.flow(h.u1 / 2, h.p1), h.q1 / 2);
  near(h.flow(59, 6.6f), (1.19f / 5.25f + 2.90f / 4.75f) * 0.5f * 4.45f);
  near(h.flow(85, 12), (2.90f / 4.75f + 1) * 0.5f * 1.75f);
  near(h.flow(100, 0), 5.25f);
  near(h.flow(100, 14), 1.75f);
  for (int u = 0; u <= 100; ++u) {
    for (int i = 0; i <= 140; ++i) {
      const float p = i / 10.f;
      const float q = h.flow(u, p);
      assert(q >= 0 && q <= 5.25001f);
      if (u) assert(q >= h.flow(u - 1, p));
      if (i) assert(q <= h.flow(u, (i - 1) / 10.f));
    }
  }

  for (float f : {NAN, INFINITY, -INFINITY, -1.f}) {
    assert(isnan(h.flow(f, 6)) && isnan(h.flow(50, f)) && isnan(h.offset(f)));
    Hydraulics x = h;
    x.fixed = f;
    assert(!x.fixedValid() && x.dynamicValid());
    for (auto field : {&Hydraulics::p1, &Hydraulics::p2, &Hydraulics::q1, &Hydraulics::q2,
                       &Hydraulics::pMax, &Hydraulics::qMax, &Hydraulics::u1, &Hydraulics::u2,
                       &Hydraulics::pLoad, &Hydraulics::qLoad}) {
      x = h;
      x.*field = f;
      assert(!x.dynamicValid() && isnan(x.flow(50, 6)));
    }
  }
  assert(isnan(h.flow(101, 5)));
  Hydraulics x = h;
  x.fixed = 10.1f;
  assert(!x.fixedValid());
  x.fixed = 0.09f;
  assert(!x.fixedValid());
  const auto badValve = [&](float Hydraulics::*field, float value) {
    Hydraulics v = h;
    v.*field = value;
    assert(!v.valveValid() && !v.dynamicValid() && isnan(v.offset(2)));
  };
  badValve(&Hydraulics::q1, 0);
  badValve(&Hydraulics::q2, 1.6f);
  badValve(&Hydraulics::p2, 5.25f);
  badValve(&Hydraulics::pMax, 5.9f);
  badValve(&Hydraulics::pMax, 10.1f);
  badValve(&Hydraulics::qMax, 2.8f);
  badValve(&Hydraulics::qMax, 15.1f);
  badValve(&Hydraulics::p1, 2);  // intercept < 1
  x = h;
  x.p2 = x.pMax = 7;
  x.q2 = x.q1 + .5f;
  assert(!x.valveValid());  // slope > 3
  x = h;
  x.q2 = x.qMax = 15;
  x.p2 = x.p1 + .3f;
  assert(!x.valveValid());  // slope < .05

  const auto badPump = [&](float Hydraulics::*field, float value) {
    Hydraulics v = h;
    v.*field = value;
    assert(v.valveValid() && !v.dynamicValid() && isnan(v.flow(50, 6)));
  };
  badPump(&Hydraulics::pLoad, 0);
  badPump(&Hydraulics::pLoad, 7.5f);
  badPump(&Hydraulics::pLoad, 13.1f);
  badPump(&Hydraulics::qLoad, 0);
  badPump(&Hydraulics::qLoad, h.qMax);
  badPump(&Hydraulics::u1, 0);
  badPump(&Hydraulics::u2, h.u1);
  badPump(&Hydraulics::u2, 100);
  puts("Hydraulics: bounds, faults, valve fit and delivery model OK");
}
