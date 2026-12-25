#include "../src/pressure.h"
#include <cassert>
#include <cmath>
int main() {
  Pressure p;
  assert(p.sample(.5, .5) == 0);
  assert(p.sample(4.5, .5) == 8);
  for(int i=0;i<5;i++) p.sample(4.5,.5);
  assert(p.sample(4.5,.5) == 16);
  p.reset();
  assert(fabs(p.sample(2.8,.55)-9)<.001);
  Shot s;
  for(uint32_t t=0;t<300000;t+=50){
    float pressure=t<5000?0.f:t<20000?.51f:.88f;
    assert(!s.due(t,false,0,pressure) && !s.active);
  }
  s.begin(100);
  assert(s.active && s.start==100);
  assert(!s.due(9000,true,0,8.0f));
  assert(!s.due(12999,false,10000,.88f));
  assert(s.due(13000,false,10000,.88f));
  assert(s.due(10100,false,10000,NAN));
  assert(!s.due(2743,false,0xffffff00,.88f));
  assert(s.due(2744,false,0xffffff00,.88f));
  using S=StartState;
  auto check=[](float raw,float avg){return checkStart(false,false,false,5,0,raw,avg,50);};
  assert(check(0,0)==S::Ready && check(.499f,.499f)==S::Ready);
  assert(check(.50f,.49f)==S::Ready && check(.49f,.5f)==S::Ready);
  assert(check(.70f,.70f)==S::Ready && check(.88f,.88f)==S::Ready);
  float below = std::nextafter(2.f,0.f);
  assert(check(below,below)==S::Ready);
  assert(check(2.f,.7f)==S::Pressure && check(.7f,2.f)==S::Pressure);
  assert(check(1.f,1.f)==S::Ready && check(1.99f,1.99f)==S::Ready);
  assert(check(2.f,2.f)==S::Pressure && check(2.11f,2.11f)==S::Pressure);
  assert(checkStart(false,false,false,5,15,.7f,.7f,0)==S::Sync);
  assert(checkStart(false,false,true,5,15,.7f,.7f,50)==S::Busy);
  assert(checkStart(false,false,false,5,100,.7f,.7f,50)==S::Samples);
  assert(check(NAN,0)==S::Sensor && check(0,NAN)==S::Sensor);
  assert(checkStart(true,false,false,5,0,0,0,50)==S::History);
  assert(checkStart(false,true,false,5,0,0,0,50)==S::Busy);
  assert(checkStart(false,false,true,5,0,0,0,50)==S::Busy);
  assert(checkStart(false,false,false,5,0,0,0,0)==S::Sync);
  assert(checkStart(false,false,false,4,0,0,0,50)==S::Samples);
  assert(checkStart(false,false,false,5,100,0,0,50)==S::Samples);
  assert(checkStart(false,false,false,5,99,0,0,60)==S::Ready);
  p.reset();
  for(int i=0;i<5;i++)p.sample(1.2f,.5f);
  assert(check(0,p.sample(.5f,.5f))==S::Pressure);
  for(int i=0;i<4;i++)p.sample(.5f,.5f);
  assert(check(0,p.sample(.5f,.5f))==S::Ready);
}
