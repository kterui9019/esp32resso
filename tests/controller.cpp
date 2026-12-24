#include <cassert>
#include <cstring>
#include <cstdio>
#include "../src/control.h"
#include "../src/phase.h"
#include "../src/dot.h"

static void cycles(uint32_t period) {
  Phase p;
  uint32_t t = 0xffff5000;
  assert(!p.set(t, 50, true));
  for (int i = 0; i < 12; i++) {
    t += period;
    p.crossing(t);
    assert(!p.tick(t + 500));
  }
  assert(p.ready(t));
  for (int pct = 0; pct <= 100; pct++) {
    assert(p.set(t + 600, pct, pct == 0));
    t += period;
    p.crossing(t);
    int high = 0;
    for (unsigned j = 0; j < period; j += 50) {
      if (p.tick(t + j)) {
        assert(j >= 250 && j + 400 < period);
        ++high;
      }
    }
    assert(high == (pct ? 4 : 0));
  }
  p.crossing(t + period);
  assert(p.tick(t + period + 250));
  p.off();
  assert(!p.tick(t + period + 300));
  assert(!p.set(t + period + 300, 80, false));
  assert(p.set(t + period + 350, 80, true));
  p.tick(t + period + 12500);
  assert(!p.armed);
  for (int i = 0; i < 12; i++) p.crossing(t += period);
  assert(p.set(t + 100, 100, true));
  for (int i = 0; i < 12; i++) p.crossing(t += period);
  assert(p.set(t + 100, 100, true));
  for (int i = 0; i < 20; i++) {
    p.crossing(t += period);
    p.tick(t + 250);
  }
  assert(!p.armed);
}
int main() {
  cycles(8333);
  cycles(10000);
  Controller c;
  assert(!c.running() && !c.output);
  c.begin(1, 0, nullptr, 65, 0);
  c.update(50, 0, 0, true);
  assert(c.output == 65);
  c.update(100, 14, 3, true);
  assert(c.output == 65 && c.running());
  c.update(150, 14.1f, 14, true);
  assert(c.output == 65 && c.running());
  c.update(200, 14.1f, 14, false);
  assert(!c.running() && !c.output && !strcmp(c.reason,"sync"));
  c.update(250, 0, 0, true);
  assert(!c.running());
  c.begin(1, 0, nullptr, 100, 0);
  c.heartbeat = c.last = 9648;
  c.update(9698, 14.01f, 13.751f, true, 15.5f);
  assert(c.running() && c.output == 100);
  c.update(9748, 13.8f, 13.758f, true, 15.5f);
  assert(c.running() && c.output == 100);
  c.stop("stop",9798);
  assert(!c.running() && !c.output);
  c.begin(1, 0, nullptr, 50, 0);
  c.update(50, NAN, 0, true);
  assert(!c.running());
  c.begin(1, 0, nullptr, 50, 0);
  c.update(50, 0, 0, false);
  assert(!c.running());
  c.begin(1, 0, nullptr, 50, 0);
  c.update(150, 0, 0, true);
  assert(!c.running());
  c.begin(1, 0, nullptr, 50, 0);
  for (int t = 50; t < 10000; t += 50) {
    c.update(t, 1, 1, true);
    assert(c.running());
  }
  c.update(10000, 1, 1, true);
  assert(!c.running() && !strcmp(c.reason, "offline"));
  uint32_t start = 0xffff0000u;
  c.begin(1, start, nullptr, 50, 0);
  for (int t = 50; t <= 120000; t += 50) {
    c.heartbeat = start + t;
    c.update(start + t, 1, 1, true);
    assert(c.running() == (t < 120000));
  }
  Profile profile = {"test", 2, {{"a", true, false, 9, 500, 0, 0, Basis::Sensor}, {"b", true, true, 6, 1000, 0, 0, Basis::Sensor}}, false};
  c.begin(1, 0, &profile, 0, 0);
  for (int t = 50; t <= 1500; t += 50) {
    c.update(t, 1, 1, true);
    if (t == 500) assert(c.index == 1 && c.target == 9);
    if (t == 1000) assert(c.target == 7.5f);
    assert(c.output >= 0 && c.output <= 100);
  }
  assert(!c.running() && !strcmp(c.reason, "done"));
  profile.steps[0].until = 2;
  profile.steps[1].pressure = false;
  profile.steps[1].ramp = false;
  profile.steps[1].target = 43;
  profile.steps[1].weight = 36;
  c.begin(1, 0, &profile, 0, 0);
  c.update(50, 2, 2, true, 0);
  assert(c.output == 43 && c.index == 1);
  c.update(100, 2, 2, true, 34.4);
  assert(c.running());
  c.update(150, 2, 2, true, 34.5);
  assert(!c.running() && !strcmp(c.reason, "weight"));
  c.begin(1, 0, &profile, 0, 0);
  c.update(50, 0, 0, true, 35);
  assert(!c.running());
  c.begin(1, 0, &profile, 0, 0);
  c.update(50, 0, 0, true, NAN);
  assert(!c.running());
  c.begin(1, 0, &profile, 0, 0);
  for (int t = 50; t <= 500; t += 50) c.update(t, 0, 0, true, 0);
  assert(!c.running() && !strcmp(c.reason, "threshold"));
  assert(dot::crc((const uint8_t*)"123456789", 9) == 0x4b37);
  dot::State d;
  d.connected = true;
  uint8_t msg[] = {0xa5, 0x5a, 1, 1, 0, 9, 0, 0, 1, 0x59, 0, 0, 0, 0, 0, 0, 0};
  auto feed = [&](uint8_t* b, int n) {
    auto crc = dot::crc(b, n - 2);
    b[n - 2] = crc >> 8;
    b[n - 1] = crc;
    d.frame(b, n, 1000);
  };
  feed(msg, 17);
  assert(isnan(d.weight(1000)));
  uint8_t unit[] = {0xa5, 0x5a, 2, 6, 0, 1, 0, 0, 0};
  feed(unit, 9);
  feed(msg, 17);
  assert(d.weight(1000) == 34.5f && isnan(d.weight(1600)));
  msg[6] = msg[7] = msg[8] = 0xff;
  msg[9] = 0xf6;
  feed(msg, 17);
  assert(d.weight(1000) == -1);
  msg[9] = 0;
  d.frame(msg, 17, 1000);
  assert(isnan(d.weight(1000)));
  msg[14] = 1;
  feed(msg, 17);
  assert(isnan(d.weight(1000)));
  unit[6] = 1;
  feed(unit, 9);
  msg[14] = 0;
  feed(msg, 17);
  assert(isnan(d.weight(1000)));
  uint8_t cmd[8];
  dot::command(cmd, true);
  assert(cmd[2] == 3 && cmd[3] == 13);
  puts("phase / controller / DOT tests passed");
}
