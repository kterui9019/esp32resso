#include "../src/plans.h"
#include <cassert>
#include <cstdio>
int main() {
  Plans p = {};
  p.defaults();
  DynamicJsonDocument doc(24000);
  p.write(doc);
  assert(!doc.overflowed());
  std::string out;
  serializeJson(doc, out);
  doc.clear();
  assert(!deserializeJson(doc, out));
  Plans r = {};
  assert(r.read(doc.as<JsonVariantConst>()));
  assert(r.count == 4 && r.items[3].steps[1].weight == 36);
  DynamicJsonDocument d(4096);
  d["rev"] = 1;
  d["op"] = "save";
  d["i"] = 4;
  d["p"] = doc["profiles"][0];
  assert(r.change(d.as<JsonVariantConst>()) && r.count == 5);
  assert(!r.change(d.as<JsonVariantConst>()));
  d["rev"] = 2;
  d["op"] = "erase";
  assert(r.change(d.as<JsonVariantConst>()) && r.count == 4);
  d["rev"] = 3;
  d["op"] = "save";
  d["p"]["steps"][0]["value"] = 15;
  assert(!r.change(d.as<JsonVariantConst>()));
  p.count = 8;
  for (auto& v : p.items) {
    v.count = 8;
    memset(v.name, 'x', 64);
    v.name[64] = 0;
    for (auto& s : v.steps) {
      s = Stage{"a", true, true, 8, 3000, 0, 0, Basis::Sensor};
      memset(s.name, 'a', 48);
      s.name[48] = 0;
    }
  }
  doc.clear();
  p.write(doc);
  assert(!doc.overflowed());
  printf("profiles passed, max JSON %zu bytes\n", measureJson(doc));
}
