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
    assert(p.rev == 1 && !p.byId(9) && p.hydraulics.fixed == 4);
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
  const Profile* pre = p.byId(9);
  assert(pre && pre->count == 3 && p.indexOf(pre) == 9 && p.allowed(*pre));
  assert(p.count == 4 && p.byId(8)->calibration);
  assert(p.modelFor(pre).dynamicValid() && p.modelFor(pre).fixed == 0);
  assert(p.modelFor(nullptr).fixed == 4 && !p.modelFor(p.byId(0)).dynamicValid());
  Profile copied = *pre;
  assert(!p.allowed(copied) && p.indexOf(&copied) == -1);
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
  assert(loaded.byId(9) && loaded.trial.loadSource == 3 && loaded.trial.source == 1);
  assert(loaded.trial.hydraulics.pLoad == 10.5 && loaded.hydraulics.fixed == 4);
  doc["trial"]["hydraulics"]["qLoad"] = "bad";
  assert(loaded.read(doc.as<JsonVariantConst>()));
  assert(!loaded.byId(9) && loaded.hydraulics.fixed == 4 && loaded.count == 4);
  doc.remove("trial");
  assert(p.read(doc.as<JsonVariantConst>()) && !p.byId(9));

  // A single completed calibration may supply both free-flow points.
  DynamicJsonDocument d(4096);
  assert(!deserializeJson(d, saveTrial));
  d["rev"] = p.rev;
  d["trial"]["source"] = 2;
  assert(p.change(d.as<JsonVariantConst>()) && p.byId(9));
  assert(!deserializeJson(d, R"({"op":"hydraulics","hydraulics":{"fixed":5}})"));
  d["rev"] = p.rev;
  assert(p.change(d.as<JsonVariantConst>()) && p.byId(9) && p.hydraulics.fixed == 5);
  d["op"] = "clearTrial";
  d["rev"] = p.rev;
  assert(!p.change(d.as<JsonVariantConst>()) && p.byId(9));
  d["v"] = 4;
  assert(p.change(d.as<JsonVariantConst>()) && !p.byId(9));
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
    auto rejected = [&]() { assert(!p.change(d.as<JsonVariantConst>()) && p.rev == 1 && !p.byId(9)); };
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
    assert(p.change(d.as<JsonVariantConst>()) && p.byId(9));
    doc.clear();
    p.write(doc);
    std::string out;
    serializeJson(doc,out);
    Plans loaded{};
    assert(!deserializeJson(doc,out) && loaded.read(doc.as<JsonVariantConst>()) && loaded.byId(9));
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

static void sharedTrial() {
  Plans p = configured();
  DynamicJsonDocument d(4096);
  assert(!deserializeJson(d, R"({"rev":2,"v":4,"op":"save","i":4,"p":{"name":"custom","steps":[
    {"name":"pre","mode":"trial","bar":true,"value":4,"ms":1000,"until":0,"ramp":true},
    {"name":"brew","bar":true,"value":9,"ms":30000,"until":0,"weight":35,"ramp":false}
  ]}})"));
  auto save = [&]() { return p.change(d.as<JsonVariantConst>()); };
  assert(!save());
  d["trialModes"]=true;
  JsonObject step=d["p"]["steps"][0];
  step["value"]=4.1;
  assert(!save());
  step["value"]=4;
  step["bar"]=false;
  assert(!save());
  step["bar"]=true;
  assert(save() && p.count==5 && p.rev==3);
  auto custom=p.byId(4);
  assert(custom && custom->corrected() && custom->usesTrial());
  assert(p.allowed(*custom) && p.trialFor(custom)==&p.trial.hydraulics);
  assert(!p.trialFor(p.byId(0)) && !p.trialFor(nullptr));
  d["rev"]=p.rev;
  step["mode"]="sensor";
  d.remove("trialModes");
  assert(!save() && custom->usesTrial()); // old editor cannot strip trial mode
  d["v"]=3;
  d["trialAck"]=true;
  auto canStart=[&]() { return p.startAllowed(*custom,d.as<JsonVariantConst>()); };
  assert(!canStart());
  d["v"]=4;
  d["trialAck"]=1;
  assert(!canStart());
  d["trialAck"]=true;
  assert(canStart());

  DynamicJsonDocument doc(Plans::JsonCapacity);
  p.writeResponse(doc);
  assert(doc["trialModes"]==true && doc["profiles"][4]["steps"][0]["mode"]=="trial");
  assert(!doc["profiles"][4].containsKey("hydraulics"));
  doc.clear();
  p.write(doc);
  std::string out;
  serializeJson(doc,out);
  Plans loaded{};
  assert(!deserializeJson(doc,out) && loaded.read(doc.as<JsonVariantConst>()));
  assert(loaded.count==5 && loaded.allowed(loaded.items[4]) && loaded.items[4].usesTrial());
  doc["trial"]["hydraulics"]["qLoad"]=0;
  assert(loaded.read(doc.as<JsonVariantConst>()) && loaded.count==5);
  assert(!loaded.allowed(loaded.items[4]) && loaded.allowed(loaded.items[0]));

  // Replacing or deleting the global fit affects every reference. Do not
  // run with a different calibration or delete the recipe while unavailable.
  assert(!deserializeJson(d,saveTrial));
  d["rev"]=p.rev;
  d["trial"]["hydraulics"]["pLoad"]=10;
  assert(save() && p.byId(9) && !canStart());
  d["rev"]=p.rev;
  d["trial"]["hydraulics"]["pLoad"]=11;
  assert(save() && canStart() && p.trialFor(custom)->pLoad==11);
  p.hydraulics=p.trial.hydraulics;
  d["rev"]=p.rev;
  d["op"]="clearTrial";
  assert(save() && !p.byId(9) && p.byId(4)==custom && !canStart());
  assert(!p.allowed(*custom) && p.allowed(p.items[0]));
  d["op"]="save";
  d["rev"]=p.rev;
  d["i"]=5;
  d["trialModes"]=true;
  Plans::writeProfile(d.createNestedObject("p"),*custom);
  assert(!save());
}

static void extendedTrial() {
  Plans p = configured();
  DynamicJsonDocument d(4096);
  assert(!deserializeJson(d, R"({"v":4,"rev":2,"op":"save","i":4,"trialModes":true,
    "p":{"name":"extended","steps":[
      {"name":"brew","mode":"trial","bar":true,"value":9,"ms":30000,"until":0,"ramp":false}
    ]}})"));
  auto save = [&]() { return p.change(d.as<JsonVariantConst>()); };
  JsonObject s = d["p"]["steps"][0];
  assert(!save());  // no opt-in
  s["extended"] = false; assert(!save());
  s["extended"] = 1; assert(!save());
  s["extended"] = "true"; assert(!save());
  s["extended"] = true;
  s["mode"] = "sensor"; assert(!save());
  s["bar"] = false; assert(!save());
  s["mode"] = "trial"; assert(!save());
  s["bar"] = true;
  s["value"] = 9.1; assert(!save());
  s["value"] = 9;
  assert(save() && p.byId(4)->steps[0].extended);
  DynamicJsonDocument doc(Plans::JsonCapacity);
  p.write(doc);
  assert(doc["profiles"][4]["steps"][0]["extended"] == true);
  assert(!doc["profiles"][0]["steps"][0].containsKey("extended"));
  std::string out;
  serializeJson(doc, out);
  Plans loaded{};
  assert(!deserializeJson(doc, out) && loaded.read(doc.as<JsonVariantConst>()));
  const Profile* profile = loaded.byId(4);
  assert(profile && profile->steps[0].extended && profile->steps[0].target == 9);
  auto canStart = [&]() { return loaded.startAllowed(*profile, d.as<JsonVariantConst>()); };
  assert(!canStart());
  d["trialAck"] = true;
  assert(canStart());
  loaded.trial = {};
  assert(!canStart());
  // Reusing the slot for an older recipe must clear the previous flag.
  doc["profiles"][4]["steps"][0].remove("extended");
  assert(loaded.read(doc.as<JsonVariantConst>()));
  assert(!profile->steps[0].extended && !canStart());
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
      s = Stage{"brew", true, false, 9, 1000, 0, 0, Basis::Dynamic, true};
      snprintf(s.name, sizeof s.name, "%048d", i * MaxStages + k);
    }
  }
  DynamicJsonDocument d(Plans::JsonCapacity);
  p.write(d);
  assert(!d.overflowed());
  std::string out;
  serializeJson(d, out);
  assert(!deserializeJson(d, out) && loaded.read(d.as<JsonVariantConst>()));
  assert(loaded.count == MaxProfiles && loaded.byId(7) && loaded.byId(8) && loaded.byId(9));
  assert(loaded.byId(7)->steps[7].extended && loaded.allowed(*loaded.byId(7)));
  d.clear();
  loaded.writeResponse(d);
  assert(!d.overflowed() && d["profiles"].size() == MaxProfiles);
  assert(d["trialProfile"]["steps"][0]["mode"] == "dynamic");
  assert(d["trialProfile"]["steps"][2]["weight"] == 35);
  assert(d["trial"]["source"] == 1 && d["calibrationProfile"]["calibration"] == true);
}

static void startsAndStops() {
  Plans p = configured();
  const Profile* pre = p.byId(9);
  StaticJsonDocument<512> d;
  auto allowed = [&](const Profile* v) { return p.startAllowed(*v, d.as<JsonVariantConst>()); };
  d["v"] = 4;
  assert(!allowed(pre) && allowed(p.byId(0)) && !allowed(p.byId(8)));
  d["calAck"] = true;
  assert(allowed(p.byId(8)) && !allowed(pre));
  d["trialAck"] = "true";
  assert(!allowed(pre));
  d["trialAck"] = true;
  d["v"] = 3;
  assert(!allowed(pre));
  d["v"] = 4;
  assert(allowed(pre));
  Controller c;
  c.hydraulics = p.modelFor(pre);
  c.begin(1, 0, pre, 0, 0);
  assert(c.needsScale);
  for (unsigned t = 50; t <= 13000; t += 50) {
    c.heartbeat = t;
    c.update(t, 6, 6, true, 0);
    assert(c.running());
    if (t < 8000) {
      assert(c.puckTarget == 2 && c.target >= 6.5 && c.target <= 8.5);
    } else if (t < 13000) {
      assert(c.output == 0 && isnan(c.puckTarget));
    } else {
      assert(c.target == 9 && isnan(c.puckTarget) && c.output > 0);
    }
  }
  c.update(13050, 9, 9, true, 33.5f);
  assert(!c.running() && c.output == 0 && !strcmp(c.reason, "weight"));
  c.begin(1, 0, pre, 0, 0);
  c.update(50, 6, 6, true, NAN);
  assert(!c.running() && !strcmp(c.reason, "scale"));
  c.begin(1, 0, pre, 0, 0);
  c.update(50, 14, 6, true, 0);
  assert(!c.running() && !strcmp(c.reason, "pressure"));
  c.begin(1, 0, pre, 0, 0);
  for (unsigned t = 50; t <= 43000; t += 50) {
    c.heartbeat = t;
    c.update(t, 6, 6, true, 0);
  }
  assert(!c.running() && c.output == 0 && !strcmp(c.reason, "threshold"));
}

int main() {
  persistence();
  importedSources();
  sharedTrial();
  extendedTrial();
  fullPlans();
  startsAndStops();
  puts("Provisional model, built-in recipe, acknowledgements and stop guards OK");
}
