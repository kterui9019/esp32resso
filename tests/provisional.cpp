#include "../src/plans.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

// Synthetic data. Source IDs describe the fit and do not select a recipe.
const char* saveTrial = R"({
  "v":4,"rev":1,"op":"saveTrial","trialAck":true,
  "trial":{"source":1,"maxSource":2,"loadSource":3,"hydraulics":{
    "p1":5,"q1":1,"u1":40,"p2":6,"q2":3,"u2":70,
    "pMax":6.5,"qMax":4,"pLoad":10.5,"qLoad":2}}
})";

static Plans configured() {
  Plans p{};
  p.defaults();
  p.hydraulics.fixed = 4;
  assert(!p.byId(9));
  DynamicJsonDocument d(4096);
  assert(!deserializeJson(d, saveTrial));
  auto reject = [&]() {
    assert(!p.change(d.as<JsonVariantConst>()));
    assert(p.rev == 1 && !p.trial.valid() && p.hydraulics.fixed == 4);
    assert(!deserializeJson(d, saveTrial));
  };
  d.remove("trialAck"); reject();
  d["trialAck"] = 1; reject();
  d["trialAck"] = false; reject();
  d["v"] = 3; reject();
  d["trial"]["maxSource"] = 0; reject();
  d["trial"]["loadSource"] = 2; reject();
  d["trial"]["loadSource"] = 1; reject();
  d["trial"]["source"] = "1"; reject();
  d["trial"]["hydraulics"]["fixed"] = 4; reject();
  d["trial"]["hydraulics"].remove("qLoad"); reject();
  d["trial"]["hydraulics"]["qLoad"] = 4; reject();
  // A valid pump curve can still lack headroom for a 2 bar target.
  d["trial"]["hydraulics"]["pLoad"] = 8; reject();
  assert(p.change(d.as<JsonVariantConst>()) && p.rev == 2);
  assert(!p.change(d.as<JsonVariantConst>())); // stale revision
  assert(!p.byId(9) && p.count == 4 && p.byId(8)->calibration);
  assert(p.trial.valid() && p.trial.hydraulics.fixed == 0);
  assert(p.hydraulics.fixed == 4 && !p.hydraulics.dynamicValid());
  for (int i=0; i<p.count; ++i) {
    const Profile& plan = p.items[i];
    assert(p.allowed(plan) && p.trialFor(&plan)==&p.trial.hydraulics);
    for (int k=0; k<plan.count; ++k) assert(plan.steps[k].mode==Basis::Trial);
  }
  return p;
}

static void persistence() {
  Plans p = configured(), loaded{};
  DynamicJsonDocument doc(Plans::JsonCapacity);
  p.write(doc);
  assert(!doc.overflowed() && !doc.containsKey("trialProfile"));
  assert(doc["trial"]["maxSource"] == 2 && !doc["trial"]["hydraulics"].containsKey("fixed"));
  std::string out;
  serializeJson(doc, out);
  assert(!deserializeJson(doc, out) && loaded.read(doc.as<JsonVariantConst>()));
  assert(loaded.trial.valid() && loaded.trial.loadSource == 3 && loaded.trial.source == 1);
  assert(loaded.trial.hydraulics.pLoad == 10.5 && loaded.hydraulics.fixed == 4);
  doc["trial"]["hydraulics"]["qLoad"] = "bad";
  assert(loaded.read(doc.as<JsonVariantConst>()));
  assert(!loaded.trial.valid() && loaded.hydraulics.fixed == 4 && loaded.count == 4);
  assert(loaded.items[0].steps[0].mode == Basis::Fixed);
  doc.remove("trial");
  assert(p.read(doc.as<JsonVariantConst>()) && !p.trial.valid());

  // A single completed calibration may supply both free-flow points.
  DynamicJsonDocument d(4096);
  assert(!deserializeJson(d, saveTrial));
  d["rev"] = p.rev;
  d["trial"]["source"] = 2;
  assert(p.change(d.as<JsonVariantConst>()) && p.trial.valid());
  assert(!deserializeJson(d, R"({"op":"hydraulics","hydraulics":{"fixed":5}})"));
  d["rev"] = p.rev;
  assert(p.change(d.as<JsonVariantConst>()) && p.trial.valid() && p.hydraulics.fixed == 5);
  d["op"] = "clearTrial";
  d["rev"] = p.rev;
  assert(!p.change(d.as<JsonVariantConst>()) && p.trial.valid());
  d["v"] = 4;
  assert(p.change(d.as<JsonVariantConst>()) && !p.trial.valid());
  assert(p.hydraulics.fixed == 5 && p.count == 4);
  doc.clear();
  p.writeResponse(doc);
  assert(!doc.containsKey("trial") && !doc.containsKey("trialProfile"));
}

static void importedSources() {
  Plans p{};
  p.defaults();
  DynamicJsonDocument d(4096), doc(Plans::JsonCapacity);
  for (const char* key : {"source","maxSource","loadSource"}) {
    assert(!deserializeJson(d,saveTrial));
    auto rejected = [&]() { assert(!p.change(d.as<JsonVariantConst>()) && p.rev == 1 && !p.trial.valid()); };
    d["trial"].remove(key); rejected();
    d["trial"][key] = 0; rejected();
    d["trial"][key] = -1; rejected();
    d["trial"][key] = "JSON"; rejected();
    d["trial"][key] = "json-1"; rejected();
    d["trial"][key] = true; rejected();
  }
  for (int mask=1; mask<8; ++mask) {
    assert(!deserializeJson(d,saveTrial));
    d["rev"]=p.rev;
    const char* keys[] = {"source", "maxSource", "loadSource"};
    for (int i=0; i<3; ++i) if (mask & (1<<i)) d["trial"][keys[i]]="json";
    assert(p.change(d.as<JsonVariantConst>()) && p.trial.valid());
    doc.clear();
    p.write(doc);
    std::string out;
    serializeJson(doc,out);
    Plans loaded{};
    assert(!deserializeJson(doc,out) && loaded.read(doc.as<JsonVariantConst>()) && loaded.trial.valid());
    doc.clear();
    loaded.writeResponse(doc);
    for (int i=0; i<3; ++i) {
      auto id = doc["trial"][keys[i]];
      if (mask & (1<<i)) assert(id=="json");
      else assert(id==i+1);
    }
  }
  assert(!deserializeJson(d,saveTrial));
  d["rev"]=p.rev;
  d["trial"]["source"]="json";
  d["trial"]["loadSource"]=2;
  assert(!p.change(d.as<JsonVariantConst>()) && p.trial.loadSource==0);
}

static void upgrade() {
  Plans p = configured();
  DynamicJsonDocument doc(Plans::JsonCapacity);
  p.writeResponse(doc);
  doc.remove("recipeVersion");
  doc.remove("needsCalibration");
  doc["kp"]=6.5; doc["ki"]=1.25; doc["drip"]=2; doc["rev"]=41;
  doc["trial"]["source"]="json";
  doc["profiles"].as<JsonArray>().clear();
  auto old=doc["profiles"].as<JsonArray>().createNestedObject();
  old["name"]="My old recipe";
  old.createNestedArray("steps").createNestedObject()["value"]=13;
  Plans upgraded{};
  assert(!upgraded.read(doc.as<JsonVariantConst>()));
  assert(upgraded.readPrevious(doc.as<JsonVariantConst>()));
  assert(upgraded.count==4 && upgraded.rev==42 && upgraded.kp==6.5f && upgraded.ki==1.25f && upgraded.drip==2);
  assert(upgraded.trial.valid() && upgraded.trial.source==0 && upgraded.trial.maxSource==2 &&
         upgraded.trial.loadSource==3 && upgraded.hydraulics.fixed==4);
  auto pre=upgraded.byId(1);
  assert(!strcmp(pre->name,"プリインフュージョン") && pre->count==2);
  assert(pre->steps[0].target==3 && pre->steps[0].duration==8000 && pre->steps[0].mode==Basis::Trial);
  assert(pre->steps[1].target==9 && pre->steps[1].mode==Basis::Trial && pre->steps[1].extended);
  assert(upgraded.byId(3)->steps[1].weight==36);
  assert(!upgraded.byId(8)->corrected() && !upgraded.byId(9) && !upgraded.byId(10)->corrected());
  // Edit after migration. Further boots load the edit and never seed the list again.
  DynamicJsonDocument d(4096);
  assert(!deserializeJson(d, R"({"v":4,"recipeVersion":3,"op":"save","i":1,"rev":42,"p":{
    "name":"Keep me","steps":[{"name":"pre","bar":true,"mode":"trial","value":2.5,"ms":6000,"ramp":false}]
  }})"));
  assert(upgraded.change(d.as<JsonVariantConst>()));
  doc.clear();
  upgraded.write(doc);
  assert(doc["recipeVersion"]==3 && !doc["profiles"][1]["steps"][0].containsKey("mode"));
  std::string out;
  serializeJson(doc,out);
  Plans reloaded{};
  assert(!deserializeJson(doc,out) && !reloaded.readPrevious(doc.as<JsonVariantConst>()));
  assert(reloaded.read(doc.as<JsonVariantConst>()) && reloaded.rev==43 && reloaded.count==4);
  assert(!strcmp(reloaded.items[1].name,"Keep me") && reloaded.items[1].steps[0].target==2.5f);
  assert(reloaded.items[1].steps[0].mode==Basis::Trial && reloaded.trial.valid());
  doc["profiles"].as<JsonArray>().clear();
  assert(reloaded.read(doc.as<JsonVariantConst>()) && reloaded.count==0);
}

static void sharedTrial() {
  Plans p = configured();
  DynamicJsonDocument d(4096);
  assert(!deserializeJson(d, R"({"rev":2,"v":4,"op":"save","i":4,"p":{"name":"custom","steps":[
    {"name":"pre","mode":"trial","bar":true,"value":4,"ms":1000,"until":0,"ramp":true},
    {"name":"pause","bar":false,"value":0,"ms":500,"ramp":false},
    {"name":"brew","mode":"trial","bar":true,"value":9,"ms":30000,"until":0,"weight":35,"ramp":false}
  ]}})"));
  auto save = [&]() { return p.change(d.as<JsonVariantConst>()); };
  assert(!save());
  d["recipeVersion"]=3;
  JsonObject step=d["p"]["steps"][0];
  step["bar"]=false;
  assert(!save());
  step["bar"]=true;
  step["mode"]="sensor";
  assert(!save());
  step["mode"]="trial";
  step["extended"]=1; assert(!save());
  step["extended"]="true"; assert(!save());
  step["extended"]=true; // Recompute even if the browser supplied an obsolete flag.
  step["value"]=9.1; assert(!save());
  step["value"]=4;
  d["p"]["steps"][1]["extended"]=true; assert(!save());
  d["p"]["steps"][1]["extended"]=false;
  assert(save() && p.count==5 && p.rev==3);
  auto custom=p.byId(4);
  assert(custom && custom->corrected() && custom->usesTrial());
  assert(!custom->steps[0].extended && custom->steps[2].extended);
  assert(!custom->steps[1].pressure && custom->steps[1].mode==Basis::Sensor);
  assert(p.allowed(*custom) && p.trialFor(custom)==&p.trial.hydraulics);
  assert(!p.trialFor(p.byId(8)) && !p.trialFor(nullptr));

  DynamicJsonDocument doc(Plans::JsonCapacity);
  p.writeResponse(doc);
  assert(doc["recipeVersion"]==3 && !doc.containsKey("trialModes") && !doc.containsKey("trialProfile"));
  assert(doc["profiles"][4]["steps"][0]["mode"]=="trial" && doc["profiles"][4]["steps"][2]["extended"]==true);
  assert(!doc["profiles"][4].containsKey("hydraulics"));
  doc.clear();
  p.write(doc);
  assert(!doc["profiles"][4]["steps"][0].containsKey("mode"));
  assert(!doc["profiles"][4]["steps"][2].containsKey("extended"));
  std::string out;
  serializeJson(doc,out);
  Plans loaded{};
  assert(!deserializeJson(doc,out) && loaded.read(doc.as<JsonVariantConst>()));
  assert(loaded.count==5 && loaded.allowed(loaded.items[4]) && loaded.items[4].usesTrial());
  assert(loaded.items[4].steps[2].extended);
  doc["trial"]["hydraulics"]["qLoad"]=0;
  doc["hydraulics"]["fixed"]=0;
  assert(loaded.read(doc.as<JsonVariantConst>()) && loaded.count==5);
  assert(!loaded.allowed(loaded.items[4]) && !loaded.allowed(loaded.items[0]));

  // A changed calibration updates every pressure target's range.
  assert(!deserializeJson(d,saveTrial));
  d["rev"]=p.rev;
  d["trial"]["hydraulics"]["pLoad"]=10;
  assert(save() && custom->steps[0].extended && p.allowed(*custom));
  d["rev"]=p.rev;
  d["trial"]["hydraulics"]["pLoad"]=11;
  assert(save() && !custom->steps[0].extended && p.trialFor(custom)->pLoad==11);
  p.hydraulics=p.trial.hydraulics;
  d["rev"]=p.rev;
  d["op"]="clearTrial";
  assert(save() && !p.trial.valid() && p.byId(4)==custom && p.allowed(*custom));
  assert(custom->steps[0].mode==Basis::Dynamic && custom->steps[2].mode==Basis::Dynamic);
  assert(!custom->steps[1].pressure && custom->steps[1].mode==Basis::Sensor);
  assert(!p.trialFor(custom));
}

static void fullPlans() {
  Plans p = configured(), loaded{};
  p.count = MaxProfiles;
  p.hydraulics = p.trial.hydraulics;
  for (int i = 0; i < p.count; ++i) {
    auto& v = p.items[i];
    v.count = MaxStages;
    snprintf(v.name, sizeof v.name, "%064d", i);
    for (int k = 0; k < MaxStages; ++k) {
      auto& s = v.steps[k];
      s = Stage{"brew", true, false, 9, 1000, 0, 0, Basis::Trial, true, k == MaxStages - 1 ? 1.75f : 0.f};
      snprintf(s.name, sizeof s.name, "%048d", i * MaxStages + k);
    }
  }
  DynamicJsonDocument d(Plans::JsonCapacity);
  p.write(d);
  assert(!d.overflowed());
  std::string out;
  serializeJson(d, out);
  assert(!deserializeJson(d, out) && loaded.read(d.as<JsonVariantConst>()));
  assert(loaded.count == MaxProfiles && loaded.byId(7) && loaded.byId(8) && !loaded.byId(9) && loaded.byId(10));
  assert(loaded.byId(7)->steps[7].extended && loaded.allowed(*loaded.byId(7)));
  assert(loaded.byId(7)->ratio() == 1.75f);
  d.clear();
  loaded.writeResponse(d);
  assert(!d.overflowed() && d["profiles"].size() == MaxProfiles);
  assert(!d.containsKey("trialProfile") && d["profiles"][7]["steps"][7]["mode"]=="trial");
  assert(d["trial"]["source"] == 1 && d["calibrationProfile"]["calibration"] == true);
}

static void startsAndStops() {
  Plans p = configured();
  const Profile* pre = p.byId(3);
  StaticJsonDocument<512> d;
  auto allowed = [&](const Profile* v) { return p.startAllowed(*v, d.as<JsonVariantConst>()); };
  d["v"] = 4;
  assert(!allowed(pre) && !allowed(p.byId(0)) && !allowed(p.byId(8)));
  d["calAck"] = true;
  assert(allowed(p.byId(8)) && !allowed(pre));
  // Consent belongs to saveTrial. A recipe needs no extra acknowledgement,
  // while measurements still require their own preflight check.
  d.remove("calAck");
  d["recipeVersion"] = 3;
  assert(allowed(pre) && !allowed(p.byId(8)) && !allowed(p.byId(10)));
  d["v"] = 3;
  assert(!allowed(pre));
  d["v"] = 4;
  assert(allowed(pre) && !allowed(p.byId(1)));
  d["dose"] = 18;
  assert(allowed(p.byId(1)));
  Controller c;
  c.hydraulics = p.hydraulics;
  c.begin(1, 0, pre, 0, 0, p.trialFor(pre));
  assert(c.needsScale);
  for (unsigned t = 50; t <= 8000; t += 50) {
    c.heartbeat = t;
    c.update(t, 6, 6, true, 0);
    assert(c.running());
    if (t < 8000) {
      assert(c.puckTarget == 3 && c.target >= 7.5 && c.target <= 9.5);
    } else {
      assert(c.puckTarget == 9 && c.target > 13 && c.target == 9+c.drop && c.output > 0);
    }
  }
  c.update(8050, 9, 9, true, 34.5f);
  assert(!c.running() && c.output == 0 && !strcmp(c.reason, "weight"));
  c.begin(1, 0, pre, 0, 0, p.trialFor(pre));
  c.update(50, 6, 6, true, NAN);
  assert(!c.running() && !strcmp(c.reason, "scale"));
  c.begin(1, 0, pre, 0, 0, p.trialFor(pre));
  c.update(50, 14, 6, true, 0);
  assert(c.running() && c.target==3+c.drop && c.output<=100);
  c.begin(1, 0, pre, 0, 0, p.trialFor(pre));
  for (unsigned t = 50; t <= 48000; t += 50) {
    c.heartbeat = t;
    c.update(t, 6, 6, true, 0);
  }
  assert(!c.running() && c.output == 0 && !strcmp(c.reason, "threshold"));
}

int main() {
  persistence();
  importedSources();
  upgrade();
  sharedTrial();
  fullPlans();
  startsAndStops();
  puts("Global calibration, one-time recipe reset, calibration consent and stop guards OK");
}
