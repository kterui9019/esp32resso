#include "../src/replay.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
static Phase syncAt(uint32_t end, unsigned d, int pct) {
  Phase p;
  for(int i=9;i>=0;--i){
    uint32_t now=end-i*d;
    assert(p.crossing(now));
    assert(p.ready(now)==(i==0));
  }
  assert(p.set(end,pct,true));
  return p;
}
static void check(unsigned d){
  const uint32_t start=0xffffd800u;
  const uint32_t t=start+d;
  // A glitch must not interrupt the gate or change the timing. Compare
  // every timer sample to an identical controller with clean inputs.
  for(int pct=0;pct<=100;pct++){
    for(unsigned glitch: {0u,30u,250u,300u,642u,717u,1789u,1999u}){
      Phase clean=syncAt(start,d,pct), noisy=clean;
      assert(clean.crossing(t) && noisy.crossing(t));
      bool injected=false;
      int highs=0;
      for(unsigned j=0;j<d;j+=50){
        if(!injected && j>=glitch){
          assert(!noisy.crossing(t+glitch));
          injected=true;
        }
        bool h=clean.tick(t+j);
        assert(h==noisy.tick(t+j));
        highs+=h;
      }
      assert(highs==(pct?4:0) && noisy.ignored==1 && noisy.edge==t);
      assert(noisy.crossing(t+d) && noisy.ready(t+d));
    }
  }
  Phase p=syncAt(start,d,65);
  p.crossing(t);
  assert(!p.crossing(t+655) && !p.crossing(t+710));
  assert(p.crossing(t+800) && !p.armed && p.losses==1 && p.faults==1);
  for(unsigned i=1;i<=14;i++){
    p.crossing(t+d*i);
    assert(!p.tick(t+d*i+300));
  }
  assert(!p.armed && p.ready(t+d*14) && !p.set(t+d*14,50,false));
  for(unsigned bad: {2000u,2500u,5200u,7849u,8801u,9499u,10501u,18000u}){
    Phase q=syncAt(start,d,100);
    q.crossing(t);
    assert(!q.crossing(t+1900));
    assert(q.crossing(t+bad) && !q.armed && !q.ready(t+bad));
  }
  p=syncAt(start,d,100);p.crossing(t);
  assert(!p.crossing(t+1999));
  assert(p.ready(t+d+999));
  assert(!p.tick(t+d+1000) && !p.armed && p.losses==1);
  p=syncAt(start,d,100);
  assert(p.crossing(start+(d==10000?8333:10000)) && !p.armed);
}
static void replayShot(int pct){
  uint32_t t=0xffff7000u, next=t;
  Phase p=syncAt(t-10000,10000,pct);
  unsigned pulses=0;
  bool high=false;
  auto step=[&](){
    bool level=p.tick(next);
    if(level&&!high) ++pulses;
    high=level;
    next+=50;
  };
  p.crossing(t);
  for(auto dt:replay::intervals){
    t+=dt;
    while(int32_t(next-t)<0) step();
    if(p.crossing(t)) high=false;
    assert(p.ready(t) && p.armed && p.period==10000);
    assert(p.set(t,pct,false));
  }
  assert(p.ignored==28 && !p.faults && !p.losses);
  while(int32_t(next-t)<66000) step();
  assert(pulses==(pct?69u:0u) && !p.armed && !high && p.losses==1);
}
int main(){
  assert(replay::check());
  check(10000);check(8333);
  for(int pct=0;pct<=100;++pct) replayShot(pct);
  puts("ZC replay OK: 96 intervals, 28 skipped, 68 valid, 50Hz, 0-100%, no restart, timeout and fault OK");
}
