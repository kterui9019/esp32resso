#include <initializer_list>
#include "../src/control.h"
#include "../src/dot.h"
#include <cassert>
#include <cstring>
#include <cstdio>

struct Fixture {
  dot::State d;
  Controller pump;
  Profile p = {"cal",7,{},true};
  Fixture(bool calibration = true) {
    for (int i = 0; i < 7; ++i)
      p.steps[i] = Stage{"test", i != 6, false, i == 6 ? 100.f : 4.f + .5f*i, 8000, 0, 0, Basis::Sensor};
    if (!calibration) {
      p.calibration = false;
      p.count = 2;
      p.steps[1].weight = 36;
    }
    d.connected = d.known = d.grams = true;
    for (int i = 0; i < 3; ++i) feed(0);
    pump.begin(1, 0, &p, 0, 0);
  }
  void feed(uint32_t t, int dg = 0, bool corrupt = false, bool overload = false) {
    uint8_t b[17] = {0xa5,0x5a,1,1,0,9};
    for (int i = 0; i < 4; ++i) b[9-i] = uint32_t(dg) >> (8*i);
    b[14] = overload;
    b[16] = corrupt;
    d.frame(b,sizeof b,t);
  }
  void tick(uint32_t t, float bar = 2) {
    pump.heartbeat = t;
    pump.update(t,bar,bar,true,d.reading(t));
  }
  void stopped(const char* why) {
    assert(!pump.running() && !pump.output && !strcmp(pump.reason,why));
  }
};

static void loadMeasurement() {
  Fixture f;
  auto start = [&]() {
    f.d = dot::State{};
    f.d.connected = f.d.known = f.d.grams = true;
    for (int i = 0; i < 3; ++i) f.feed(0);
    f.pump.begin(1,0,&Profile::loadProfile(),0,0);
    assert(f.pump.needsScale && f.pump.running() && !f.pump.output);
  };
  start();
  for (unsigned t = 50; t <= 20000; t += 50) {
    f.feed(t, t < 4000 ? 0 : (t - 4000) / 30);
    f.tick(t,11.7f);
    if (t < 20000) assert(f.pump.running() && f.pump.output == 100);
  }
  f.stopped("done");
  start();
  f.feed(50,4500); f.tick(50,11); f.stopped("calibration");
  start();
  f.feed(50,0,true); f.tick(50,11); f.stopped("scaleData");
  start();
  f.pump.update(50,14,11,true,0); f.stopped("pressure");
  start();
  f.pump.update(50,11,14,true,0); f.stopped("pressure");
  start();
  f.d.connected = false;
  f.tick(50,11); f.stopped("scaleLost");
}

int main() {
  loadMeasurement();
  for (bool cal : {true, false}) {
    // Short dips and a multi-frame positive excursion while still near zero.
    // Test both a fresh measurement each tick and repeated controller reads.
    for (bool everyTick : {true, false}) {
      Fixture wobble(cal);
      const int trace[] = {0,-24,0,5,0,-16,-16,17,80,80,150,40,40,40,0,0,0};
      unsigned t = 0;
      int prev = 0;
      for (int dg : trace) {
        t += 50;
        if (everyTick || dg != prev) wobble.feed(t,dg);
        wobble.tick(t);
        assert(wobble.pump.running() && wobble.pump.peak == 0);
        prev = dg;
      }
      wobble.feed(t+50,cal ? 4500 : 345);
      wobble.tick(t+50);
      wobble.stopped(cal ? "calibration" : "weight");
    }
    Fixture large(cal);
    large.feed(50,-30);
    large.tick(50);
    assert(large.pump.running());
    large.feed(100,-140);
    large.tick(100);
    large.stopped("scaleNegative");

    Fixture limit(cal);
    limit.feed(50,0,true);
    limit.tick(50);
    assert(limit.pump.running());
    limit.feed(150, cal ? 4500 : 345);
    assert(isnan(limit.d.weight(150))); // first zero-tail frame after loss
    limit.tick(150);
    limit.stopped(cal ? "calibration" : "weight");
    for (int fault = 0; fault < 4; ++fault) {
      Fixture f(cal);
      for (unsigned t = 50; t <= 8100; t += 50) {
        if (t % 100 == 0) {
          int dg = fault == 2 && t == 7000 ? -11 : fault == 3 && t == 6900 ? 25 : 0;
          f.feed(t, dg, fault == 1 && t == 7000);
        }
        f.tick(t);
        assert(f.pump.running());
      }
      assert(f.pump.index == 1);
      f.feed(8200, cal ? 4500 : 345);
      f.tick(8200);
      f.stopped(cal ? "calibration" : "weight");
    }
  }

  Fixture missing;
  for (unsigned t = 50; t <= 600; t += 50) {
    if (t == 100 || t == 400) missing.feed(t, 0, true);
    if (t == 200 || t == 300 || t == 500) missing.feed(t);
    missing.tick(t);
    if (t < 600) assert(missing.pump.running() && (t < 100 || isnan(missing.d.weight(t))));
  }
  missing.stopped("scaleTimeout");

  Fixture neg;
  neg.feed(50,-12);
  neg.tick(50);
  neg.tick(100); // two control cycles but only one BLE measurement
  assert(neg.pump.running());
  neg.feed(150,-15);
  neg.tick(150);
  assert(neg.pump.running());
  neg.feed(200,-12);
  neg.tick(200);
  neg.stopped("scaleNegative");

  Fixture duplicate;
  duplicate.feed(50,-20);
  for (unsigned t = 50; t <= 250; t += 50) duplicate.tick(t);
  duplicate.feed(300);
  duplicate.tick(300);
  assert(duplicate.pump.running());

  Fixture held;
  held.feed(50,50);
  for (unsigned t = 50; t <= 450; t += 50) held.tick(t);
  assert(held.pump.running() && held.pump.peak == 0);

  Fixture interrupted;
  for (unsigned t = 50; t <= 600; t += 50) {
    interrupted.feed(t,50,t == 250);
    interrupted.tick(t);
    assert(interrupted.pump.running() && interrupted.pump.peak == 0);
  }

  Fixture drop;
  for (unsigned t = 50; t <= 500; t += 50) {
    drop.feed(t,t <= 400 ? 50 : 29);
    drop.tick(t);
    if (t < 500) assert(drop.pump.running());
  }
  drop.stopped("scaleDrop");
  drop.pump.begin(1,500,&drop.p,0,0);
  drop.feed(550,0);
  drop.tick(550);
  drop.feed(600,0);
  drop.tick(600);
  assert(drop.pump.running() && drop.pump.peak == 0);
  Fixture lost;
  lost.d.connected = false;
  lost.tick(50);
  lost.stopped("scaleLost");
  Fixture unit;
  unit.d.grams = false;
  unit.tick(50);
  unit.stopped("scaleUnit");
  Fixture over;
  over.feed(50,0,false,true);
  over.tick(50);
  over.stopped("scaleOver");
  Fixture range;
  range.feed(50,30001);
  range.tick(50);
  range.stopped("scaleRange");
  Fixture pressure;
  pressure.feed(50,0,true);
  pressure.tick(50,10);
  pressure.stopped("calibration");

  Fixture spike;
  for (unsigned t = 50; t <= 48000; t += 50) {
    spike.feed(t,t >= 47700 ? 100 : 0);
    spike.tick(t);
  }
  spike.stopped("dry");
  Fixture last;
  for (unsigned t = 50; t <= 48000; t += 50) {
    last.feed(t, 50, t == 48000);
    last.tick(t);
  }
  last.stopped("scaleData");
  Fixture high;
  for (unsigned t = 50; t <= 48000; t += 50) {
    high.feed(t, 50);
    high.tick(t);
  }
  assert(high.pump.running() && high.pump.output == 100);
  high.feed(48050,0,true);
  high.tick(48050);
  high.stopped("scaleData");
  puts("DOT: calibration and preinfusion, transient and sustained faults, hard stops OK");
}
