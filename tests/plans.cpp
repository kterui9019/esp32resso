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
  cmd["recipeVersion"]=2; cmd["v"]=4;
  cmd["op"]="save"; cmd["i"]=4; cmd["rev"]=p.rev; cmd["p"]=builtin;
  assert(!p.change(cmd.as<JsonVariantConst>()));
  cmd["i"]=8; cmd["p"]=doc["profiles"][0];
  assert(!p.change(cmd.as<JsonVariantConst>()));
  cmd["op"]="erase";
  assert(!p.change(cmd.as<JsonVariantConst>()));
  // Built-ins cannot be inserted into the new on-disk schema either.
  auto a=doc["profiles"].as<JsonArray>();
  assert(a.add(builtin) && a.add(builtin));
  Plans migrated{};
  assert(!migrated.read(doc.as<JsonVariantConst>()));
  doc.remove("recipeVersion");
  assert(migrated.readPrevious(doc.as<JsonVariantConst>()));
  assert(migrated.count==4 && migrated.rev==p.rev+1);
  doc.clear(); migrated.write(doc);
  assert(!doc.containsKey("calibrationProfile") && doc["profiles"].size()==4);
  assert(p.read(doc.as<JsonVariantConst>()) && p.rev==migrated.rev && p.byId(8)==cal);
}
static void loadMeasurement() {
  Plans p{};
  p.defaults();
  const auto* load = p.byId(10);
  assert(load && load == &Plans::loadProfile() && p.indexOf(load) == 10 && !p.byId(11));
  assert(load->measurement() && !load->calibration && !load->corrected() && p.count == 4);
  assert(load->count == 1 && !strcmp(load->name, "負荷測定"));
  const Stage& s = load->steps[0];
  assert(!s.pressure && !s.ramp && s.target == 100 && s.duration == 20000 && !s.weight && !s.until);
  DynamicJsonDocument d(4096);
  auto canStart = [&]() { return p.startAllowed(*load, d.as<JsonVariantConst>()); };
  d["v"] = 4;
  assert(!canStart());
  d["calAck"] = 1; assert(!canStart());
  d["calAck"] = true; assert(canStart());
  d["v"] = 3; assert(!canStart());

  DynamicJsonDocument doc(Plans::JsonCapacity);
  p.writeResponse(doc);
  auto builtin = doc["loadProfile"];
  assert(!doc.overflowed() && builtin["loadTest"] == true && !builtin.containsKey("calibration"));
  assert(builtin["steps"].size()==1 && builtin["steps"][0]["bar"]==false && builtin["steps"][0]["ms"]==20000);
  d.clear();
  d["v"]=4; d["recipeVersion"]=2;
  d["op"]="save"; d["i"]=p.count; d["rev"]=p.rev; d["p"]=builtin;
  assert(!p.change(d.as<JsonVariantConst>())); // a measurement cannot be saved into a slot
  d["p"].remove("loadTest");
  assert(p.change(d.as<JsonVariantConst>())); // a pre-existing namesake is an ordinary recipe
  assert(!p.byId(4)->measurement() && p.indexOf(p.byId(4)) == 4 && p.byId(10)==load);
  d["rev"]=p.rev; d["i"]=10;
  assert(!p.change(d.as<JsonVariantConst>()));
  d["op"]="erase";
  assert(!p.change(d.as<JsonVariantConst>()));
  doc.clear();
  p.write(doc);
  assert(!doc.containsKey("loadProfile") && doc["profiles"].size()==5);
}
int main() {
  builtIn();
  loadMeasurement();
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
  d["v"] = 4;
  assert(!r.change(d.as<JsonVariantConst>())); // stale editor
  d["recipeVersion"] = 2;
  assert(r.change(d.as<JsonVariantConst>()) && r.count == 5);
  assert(!r.change(d.as<JsonVariantConst>()));
  d["rev"] = 2;
  d["op"] = "erase";
  d["recipeVersion"] = 1;
  assert(!r.change(d.as<JsonVariantConst>()));
  d["recipeVersion"] = 2;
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
