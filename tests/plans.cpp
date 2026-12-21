#include "../src/plans.h"
#include <cassert>
#include <cstdio>
static void builtIn() {
  Plans p{};
  p.defaults();
  assert(!p.byId(-2) && !p.byId(-1) && !p.byId(4) && !p.byId(7) && !p.byId(9));
  const auto* cal = p.byId(8);
  assert(cal && cal->calibration && p.allowed(*cal));
  assert(p.indexOf(cal)==8 && p.indexOf(nullptr)==-1 && p.indexOf(p.byId(3))==3);
  DynamicJsonDocument doc(24000);
  p.writeResponse(doc);
  assert(!doc.overflowed() && doc["profiles"].size()==4);
  auto builtin = doc["calibrationProfile"];
  assert(builtin["calibration"]==true && builtin["steps"].size()==7);
  assert(builtin["steps"][6]["bar"]==false && builtin["steps"][6]["value"]==100);
  DynamicJsonDocument cmd(4096);
  cmd["op"]="save"; cmd["i"]=4; cmd["rev"]=p.rev; cmd["p"]=builtin;
  assert(!p.change(cmd.as<JsonVariantConst>()));
  cmd["i"]=8; cmd["p"]=doc["profiles"][0];
  assert(!p.change(cmd.as<JsonVariantConst>()));
  cmd["op"]="erase";
  assert(!p.change(cmd.as<JsonVariantConst>()));
  // Even if more than one legacy copy exists, free every such slot.
  auto a=doc["profiles"].as<JsonArray>();
  assert(a.add(builtin) && a.add(builtin));
  Plans migrated{};
  assert(migrated.read(doc.as<JsonVariantConst>()));
  assert(migrated.count==4 && migrated.rev==p.rev+1);
  doc.clear(); migrated.write(doc);
  assert(!doc.containsKey("calibrationProfile") && doc["profiles"].size()==4);
  assert(p.read(doc.as<JsonVariantConst>()) && p.rev==migrated.rev && p.byId(8)==cal);
}
int main() {
  builtIn();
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
  assert(p.byId(7)==&p.items[7] && p.byId(8)->calibration);
  doc.clear(); p.writeResponse(doc);
  assert(!doc.overflowed() && doc["profiles"].size()==8 && doc["calibrationProfile"]["calibration"]==true);
  printf("profiles passed, max JSON %zu bytes\n", measureJson(doc));
}
