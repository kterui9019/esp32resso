#include "../src/replay.h"
#include <cassert>
#include <cstdio>
#include <cstring>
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
static void checkTrip(unsigned d){
  const uint32_t start=0xfffff000u, t=start+d; // first crossing wraps micros()
  Phase p=syncAt(start,d,95);
  assert(!p.trip.label() && p.crossing(t));
  assert(!p.crossing(t+650) && !p.crossing(t+754) && !p.trip.label());
  assert(p.crossing(t+1000) && !p.armed && p.faults==1 && p.losses==1);
  assert(!strcmp(p.trip.label(),"extra") && p.trip.shortCount==3);
  assert(p.trip.intervalUs==1000 && p.trip.elapsedUs==d+1000 && p.trip.periodUs==d && p.trip.power==95);
  // Later edges, timeout, a rejected start and a sync recovery must not replace it.
  p.tick(t+15000);
  assert(!p.set(t+15000,0,true));
  for(unsigned i=2;i<=11;i++)p.crossing(t+i*d);
  const uint32_t next=t+11*d;
  assert(p.ready(next) && !p.set(next,95,false));
  p.offAt(next);
  assert(!strcmp(p.trip.label(),"extra") && p.trip.intervalUs==1000);
  assert(p.set(next,75,true) && !p.trip.label() && !p.trip.shortCount && !p.trip.power);
  p.offAt(next+10);
  p.tick(next+20000);
  assert(!p.trip.label()); // normal switch-off, no armed trip
  p=syncAt(start,d,0);
  assert(!p.crossing(start+754) && p.crossing(start+2100));
  assert(!strcmp(p.trip.label(),"interval") && p.trip.shortCount==1 && p.trip.periodUs==d);
  assert(p.trip.intervalUs==2100 && p.trip.power==0);
  p=syncAt(start,d,60);
  const unsigned other=d==10000?8333:10000;
  p.crossing(start+other);
  assert(!strcmp(p.trip.label(),"frequency") && p.trip.intervalUs==other && p.trip.periodUs==d);
  // Timer, controller refresh and an explicit off after hz() all detect silence.
  for(unsigned method=0;method<3;method++){
    p=syncAt(start,d,70);
    p.crossing(start+754);
    const uint32_t deadline=t+1000;
    assert(p.ready(deadline-1) && !p.ready(deadline));
    if(method==0)assert(!p.tick(deadline));
    if(method==1)assert(!p.set(deadline,0,false));
    if(method==2)p.offAt(deadline);
    assert(!p.armed && !strcmp(p.trip.label(),"missing") && p.trip.periodUs==d);
    assert(p.trip.intervalUs==d+1000 && p.trip.elapsedUs==d+1000 && p.trip.shortCount==1);
    assert(!p.faults && p.losses==(method==0?1u:0u));
  }
  p=syncAt(start,d,85);
  assert(!p.set(start+100,101,false) && !strcmp(p.trip.label(),"invalid") && p.trip.power==85);
  for(bool useTimer: {false,true}){
    for(uint32_t limit: {150000u,120000000u}){
      p=syncAt(start,d,55);
      for(uint32_t at=d;at<limit;at+=d){
        p.crossing(start+at);
        if(limit>150000)assert(p.set(start+at,55,false));
      }
      if(useTimer)assert(!p.tick(start+limit));
      else assert(!p.set(start+limit,90,false));
      assert(!p.armed && !strcmp(p.trip.label(),limit==150000?"refresh":"duration"));
      assert(p.trip.elapsedUs==limit && p.trip.periodUs==d && p.trip.power==55);
    }
  }
}
static void checkBursts(unsigned d){
  const uint32_t t=0xfffffe00u; // the burst spans wraparound
  // Three duplicates by +708 us. The first two offsets are synthetic.
  // Cover the gate before, during and after firing at every power.
  for (int pct=0;pct<=100;++pct) {
    for(unsigned last: {350u,708u,999u}){
      Phase clean=syncAt(t-d,d,pct), noisy=clean;
      assert(clean.crossing(t) && noisy.crossing(t));
      const unsigned at[]={100,250,last};
      unsigned i=0;
      for (unsigned j=0;j<d;j+=50){
        while (i<3 && at[i]<=j) assert(!noisy.crossing(t+at[i++]));
        assert(clean.tick(t+j)==noisy.tick(t+j));
        assert(clean.delay==noisy.delay && clean.pending==noisy.pending && noisy.edge==t);
      }
      assert(noisy.armed && !noisy.trip.label() && noisy.trip.filteredBursts==1);
      assert(noisy.ignored==3 && noisy.lastSkip==last && !noisy.losses && !noisy.faults);
      assert(noisy.refresh==t-d && noisy.crossing(t+d) && noisy.ready(t+d));
      assert(noisy.crossing(t+2*d) && noisy.armed && noisy.trip.filteredBursts==1);
      assert(!noisy.crossing(t+2*d+450) && !noisy.crossing(t+2*d+600));
      assert(!noisy.crossing(t+2*d+708) && noisy.trip.filteredBursts==2);
      noisy.offAt(t+2*d+850);
      assert(noisy.set(t+2*d+900,pct,true) && !noisy.trip.filteredBursts);
    }
  }
  Phase p=syncAt(t-d,d,67);
  assert(p.crossing(t) && !p.crossing(t+630) && !p.crossing(t+665) && !p.crossing(t+708));
  Phase repeated=p;
  assert(repeated.crossing(t+d));
  assert(!repeated.crossing(t+d+630) && !repeated.crossing(t+d+665));
  assert(repeated.crossing(t+d+708) && !repeated.armed && repeated.trip.shortCount==3);
  assert(repeated.trip.reason==Phase::Trip::Reason::Extra && repeated.trip.filteredBursts==1);
  // Neither the previous input nor any duplicate moves the period reference.
  Phase bad=p;
  assert(bad.crossing(t+2000) && !bad.armed && bad.trip.reason==Phase::Trip::Reason::Interval);
  assert(bad.trip.intervalUs==2000 && bad.trip.shortCount==3);
  Phase changed=p;
  assert(changed.crossing(t+(d==10000?8333:10000)) && !changed.armed);
  assert(changed.trip.reason==Phase::Trip::Reason::Frequency);
  assert(p.ready(t+d+999) && !p.tick(t+d+1000) && !p.armed && p.losses==1);
  assert(p.trip.reason==Phase::Trip::Reason::Missing && p.trip.intervalUs==d+1000);
  assert(p.trip.filteredBursts==1 && p.trip.shortCount==3 && p.trip.power==67);
  // No new exception while acquiring sync or waiting for start.
  for (unsigned n: {4u,9u}){
    Phase waiting;
    for(unsigned i=0;i<=n;i++) waiting.crossing(t-(n-i)*d);
    assert(!waiting.crossing(t+620) && !waiting.crossing(t+650));
    assert(waiting.crossing(t+708) && !waiting.ready(t+708) && !waiting.trip.filteredBursts);
  }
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
  assert(!p.crossing(t+800) && p.armed);
  assert(p.crossing(t+810) && !p.armed && p.losses==1 && p.faults==1);
  assert(p.trip.reason==Phase::Trip::Reason::Extra && p.trip.shortCount==4);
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
  checkTrip(10000);checkTrip(8333);
  checkBursts(10000);checkBursts(8333);
  check(10000);check(8333);
  for(int pct=0;pct<=100;++pct) replayShot(pct);
  puts("ZC replay OK: 96 intervals, 28 skipped, 68 valid, 50Hz, 0-100%, no restart, timeout and fault OK");
}
