#include <cassert>
#include <cstring>
#include <cstdio>
#include "../src/plans.h"

static Hydraulics model(){
  Hydraulics h;
  h.fixed=5; h.p1=5; h.q1=1.19; h.u1=40;
  h.p2=6; h.q2=2.90; h.u2=70; h.pMax=6.6; h.qMax=4.45;
  h.pLoad=11; h.qLoad=2.62;
  return h;
}
static void roundTrip(Plans& p) {
  DynamicJsonDocument doc(24000);
  p.write(doc);
  assert(!doc.overflowed());
  std::string json;
  serializeJson(doc,json);
  doc.clear();
  assert(!deserializeJson(doc,json));
  Plans copy{};
  assert(copy.read(doc.as<JsonVariantConst>()));
  assert(copy.hydraulics.dynamicValid() && copy.items[0].steps[0].mode==Basis::Dynamic);
  assert(copy.count==p.count && copy.rev==p.rev);
  for (int i=0; i<copy.count; ++i)
    assert(copy.items[i].steps[0].mode==Basis::Dynamic);
  assert(copy.byId(8)->calibration);
  doc["profiles"][0]["steps"][0]["mode"]="typo";
  assert(!copy.read(doc.as<JsonVariantConst>()));
}
int main(){
  Plans p{};
  p.defaults();
  auto& a=p.items[0];
  a.steps[0].ratio=0;  // Isolate pressure control without a scale.
  a.steps[0].mode=Basis::Fixed;
  a.steps[0].target=2;
  assert(!p.allowed(a));
  p.hydraulics=model();
  assert(p.allowed(a));
  Controller c;
  c.hydraulics=p.hydraulics;
  c.begin(1,0,&a,0,0);
  c.update(50,0,0,true);
  assert(c.target==7 && isnan(c.puck) && c.output>0);
  c.update(100,6,6,true);
  assert(c.puck==1 && c.target==7);
  c.update(150,14,6,true);
  assert(c.running() && c.target==7);
  c.update(200,14,14,true);
  assert(c.running() && !c.output);
  a.steps[0].target=8.1;
  assert(p.allowed(a));
  c.begin(1,0,&a,0,0);
  c.update(50,13,13,true);
  assert(c.running() && fabsf(c.target-13.1f)<.0001f && c.output>0);
  a.steps[0].mode=Basis::Dynamic;
  a.steps[0].target=5;
  assert(!p.allowed(a)); // maximum target must fit measured load
  a.steps[0].target=2;
  assert(p.allowed(a));
  c.begin(1,0,&a,0,0);
  for(unsigned t=50;t<=3000;t+=50){
    float bar=t<500?0:6;
    c.update(t,bar,bar,true);
    assert(c.running() && c.target>=6.3 && c.target<=8.61);
    if(t>1000)assert(isfinite(c.flow) && c.flow>=0);
  }
  c.update(3050,10,14,true);
  assert(c.running() && c.target<=8.61 && c.output<=100);
  c.hydraulics.qLoad=0;
  c.begin(1,0,&a,0,0);
  assert(!c.running() && c.output==0);
  c.hydraulics=model();
  const Profile& b=*p.byId(8);
  assert(p.allowed(b));
  c.begin(1,0,&b,0,0);
  c.update(50,1,1,true,0);
  assert(c.running());
  c.update(100,1,1,true,NAN);
  assert(!c.running() && !strcmp(c.reason,"scale"));
  c.begin(1,0,&b,0,0);
  c.update(50,10,8,true,0);
  assert(!c.running() && !strcmp(c.reason,"calibration"));
  c.begin(1,0,&b,0,0);
  for(unsigned t=50;t<=56000;t+=50){
    c.heartbeat=t;
    c.update(t,5,5,true,t*.001f);
    if(t>=48000 && t<56000)assert(c.output==100);
  }
  assert(!strcmp(c.reason,"done"));
  c.begin(1,0,&b,0,0);
  for(unsigned t=50;t<=48000;t+=50){
    c.heartbeat=t;
    c.update(t,5,5,true,0);
  }
  assert(!strcmp(c.reason,"dry") && c.output==0);
  p.bindRecipes();
  roundTrip(p);
  p.items[1]=b;
  p.items[1].steps[0].target=12;
  assert(!p.allowed(p.items[1]) && p.allowed(b));
  puts("pressure modes, limits, acquisition and persistence OK");
}
