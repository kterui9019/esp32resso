#include <cassert>
#include <cstdio>
#include <vector>
#include "../src/dot.h"
using Packet = std::vector<uint8_t>;
Packet hex(const char* s) {
  Packet p;
  while (*s) {
    char pair[3] = {s[0], s[1], 0};
    p.push_back(strtoul(pair, nullptr, 16));
    s += 2;
  }
  return p;
}
int main() {
  // Real DOT data from the public Pourista ScaleDriversTest capture.
  auto five = hex("A55A010100090000003200000000000000");
  auto battery = hex("A55A0105000203550000");
  auto minus = hex("A55A01010009FFFFFFD500000000000000");
  auto unit = hex("A55A02060001000000");
  auto oz = hex("A55A01060001010000");
  auto ack = hex("A55A03060001010000");
  dot::State s;
  s.connected = true;
  dot::Decoder decoder;
  uint32_t now = 1000;
  auto feed = [&](const Packet& p) {
    now += 100;
    decoder.push(s, p.data(), p.size(), now);
  };
  feed(ack);
  feed(five);
  feed(five);
  feed(five);
  assert(!s.known && isnan(s.weight(now)));
  feed(unit);
  feed(five);
  feed(five);
  assert(isnan(s.weight(now)));
  Packet joined = five;
  joined.insert(joined.end(), battery.begin(), battery.end());
  feed(joined);
  assert(s.weight(now) == 5 && s.zeroTail && !s.errors && s.weights == 6);
  for (size_t i = 1; i < five.size(); i++) {
    decoder.push(s, five.data(), i, now);
    decoder.push(s, five.data() + i, five.size() - i, now + 10);
    now += 100;
    assert(s.weight(now) == 5 && decoder.used == 0 && s.errors == 0);
  }
  feed(minus);
  assert(fabsf(s.weight(now) + 4.3f) < .01f);
  assert(!isfinite(s.weight(now + 600)));
  feed(oz);
  feed(five);
  assert(isnan(s.weight(now)));
  feed(unit);
  feed(five);
  feed(five);
  feed(five);
  auto bad = five;
  bad.back() = 1;
  feed(bad);
  assert(isnan(s.weight(now)) && s.error == dot::Checksum);
  bad = five;
  bad[14] = 1;
  feed(bad);
  assert(s.error == dot::Overload && !s.valid);
  bad = five;
  bad[6] = 1;
  feed(bad);
  assert(s.error == dot::Range && !s.valid);
  bad = five;
  bad[5] = 250;
  feed(bad);
  assert(!s.valid);
  feed(five);
  feed(five);
  feed(five);
  assert(s.weight(now) == 5);
  auto a = hex("A55A01010009");
  feed(a);
  now += 500;
  feed(five);
  assert(isnan(s.weight(now)));
  uint8_t cmd[9];
  dot::setGrams(cmd);
  assert(hex("A55A0306000100E8A7") == Packet(cmd, cmd + 9));
  dot::command(cmd, true);
  assert(hex("A55A030D000064D1") == Packet(cmd, cmd + 8));
  puts("DOT v2: captured weights, grouped/fragmented packets, stale/unit/error checks passed");
}
