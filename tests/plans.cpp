#include "../src/plans.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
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
  cmd["recipeVersion"]=3; cmd["v"]=4;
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
  d["v"]=4; d["recipeVersion"]=3;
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
static void ratios() {
  Plans p{};
  p.defaults();
  for (int i = 0; i < 3; ++i) assert(p.byId(i)->ratio() == 2);
  assert(!p.byId(3)->ratio() && p.byId(3)->goalFor(NAN) == 36);
  DynamicJsonDocument d(4096);
  assert(!deserializeJson(d, R"({"v":4,"recipeVersion":3,"goal":36})"));
  auto start = [&]() { return p.startAllowed(*p.byId(1), d.as<JsonVariantConst>()); };
  assert(!start());  // A client-supplied target never replaces a dose.
  assert(p.startAllowed(*p.byId(3), d.as<JsonVariantConst>()));
  d["dose"] = nullptr; assert(!start());
  d["dose"] = true; assert(!start());
  d["dose"] = "14"; assert(!start());
  for (float invalid : {NAN, INFINITY, 0.f, 1.f, 14.05f, 100.1f}) {
    d["dose"] = invalid;
    assert(!start());
  }
  d["dose"] = 100; assert(start());
  d["dose"] = 14.1; assert(start());
  d["recipeVersion"] = 2; assert(!start());
  d["recipeVersion"] = 3;
  d["v"] = 3; assert(!start());

  assert(!deserializeJson(d, R"({"v":4,"recipeVersion":3,"rev":1,"op":"save","i":4,
    "p":{"name":"ratio","steps":[
      {"name":"pre","bar":true,"value":3,"ms":8000,"ramp":false},
      {"name":"brew","bar":true,"value":9,"ms":40000,"ramp":false,"ratio":1.75}
    ]}})"));
  auto save = [&]() { return p.change(d.as<JsonVariantConst>()); };
  auto steps = d["p"]["steps"].as<JsonArray>();
  d["recipeVersion"] = 2; assert(!save());
  d["recipeVersion"] = 3;
  steps[0]["ratio"] = 2; assert(!save());
  steps[0].remove("ratio");
  steps[1]["weight"] = 36; assert(!save());
  steps[1]["weight"] = 0;
  steps[1]["ratio"] = nullptr; assert(!save());
  steps[1]["ratio"] = "2"; assert(!save());
  steps[1]["ratio"] = true; assert(!save());
  for (float invalid : {NAN, INFINITY, 0.f, .09f, 1.123f, 10.01f}) {
    steps[1]["ratio"] = invalid;
    assert(!save());
  }
  steps[1]["ratio"] = 1.75;
  assert(p.rev == 1 && save() && p.byId(4)->goalFor(18) == 31.5f);
  d.clear();
  p.write(d);
  assert(!d.overflowed() && !d["profiles"][4]["steps"][0].containsKey("ratio"));
  assert(d["profiles"][4]["steps"][1]["ratio"] == 1.75);
  Plans restored{};
  assert(restored.read(d.as<JsonVariantConst>()) && restored.byId(4)->ratio() == 1.75f);
}
int main() {
  ratios();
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
  d["recipeVersion"] = 3;
  assert(r.change(d.as<JsonVariantConst>()) && r.count == 5);
  assert(!r.change(d.as<JsonVariantConst>()));
  d["rev"] = 2;
  d["op"] = "erase";
  d["recipeVersion"] = 1;
  assert(!r.change(d.as<JsonVariantConst>()));
  d["recipeVersion"] = 3;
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
