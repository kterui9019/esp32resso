#include "../src/history.h"
#include "../src/pressure.h"
#include <string>
#include <cassert>
#include <cmath>
using namespace history;
struct File {
  std::string* body;
  Result fault;
  operator bool() const { return body!=nullptr; }
  void close(){}
  size_t write(const uint8_t* p,size_t n){
    if(fault==Write && !body->empty()) --n;
    body->append((const char*)p,n);
    return n;
  }
  size_t size() const {return body->size()+(fault==Verify?1:0);}
};
struct FakeFS {
  std::string tmp, saved;
  Result fault=None;
  bool exists(const char*) {return !saved.empty();}
  File open(const char*,const char* mode){
    if(*mode=='w')tmp.clear();
    return {fault==Open?nullptr:&tmp,fault};
  }
  bool rename(const char*,const char*){
    if(fault==Rename) return false;
    saved=tmp;tmp.clear();return true;
  }
};
int main(){
  Archive a;
  FakeFS fs;
  auto save=[&](){return a.save(fs,true,"/t1.tmp","/s1.json");};
  strcpy(a.name,"テスト \"9 bar\"");
  for(unsigned i=0;i<2700;++i)a.rows[a.used++]={i*50,880,820,0,255,255,255};
  a.rows[0]={0,-1,INT16_MIN,100,255,255,255};
  a.finish(82,"stop",false,7);
  assert(a.save(fs,false,"tmp","out")==Mount && a.held());
  for(Result fault: {Open,Write,Verify,Rename}){
    fs.fault=fault;
    assert(save()==fault && a.held() && fs.saved.empty() && a.used==2700);
  }
  unsigned recovered=0;
  while(recovered<a.used){
    size_t bytes=0, end=std::min(a.used,(size_t)recovered+40);
    std::string page; File f{&page,None};
    assert(a.encode(f,recovered,end,bytes)==Saved && bytes==page.size() && bytes<1800);
    DynamicJsonDocument d(15000);
    assert(!deserializeJson(d,page));
    assert(d["samples"][0][0]==recovered*50 && d["count"]==2700);
    recovered+=d["samples"].size();
  }
  fs.fault=None;
  assert(save()==Saved && !a.held() && recovered==2700);
  DynamicJsonDocument d(1000000);
  assert(!deserializeJson(d,fs.saved));
  assert(d["name"]==a.name && d["samples"].size()==2700 && d["stop"]=="stop");
  assert(d["final_g"]==82 && d["samples"][0][1].isNull() && d["samples"][0][3].isNull());
  assert(d["samples"][2699][0]==134950 && d["samples"][2699][3]==82);
  std::string old=fs.saved;
  assert(save()==Conflict && a.held() && fs.saved==old);
  a.release();assert(!a.held());
  a.rows[0]={0,880,INT16_MIN,0,255,255,255};a.used=1;a.finish(NAN,"partial",true,123);
  fs.saved.clear();assert(save()==Saved);
  assert(!deserializeJson(d,fs.saved) && d["partial"]==true && d["final_g"].isNull());
  assert(!d.containsKey("dose_g") && !d.containsKey("target_g"));
  a.setGoal(14.1f,2.5f,35.3f,1.5f);
  a.corrected=true;
  a.rows[0]={100,6820,18,49,19,12,20}; a.rows[1]={150,7000,20,0,255,255,255};
  a.used=2; a.finish(2,"done",false,456); fs.saved.clear(); assert(save()==Saved);
  assert(!deserializeJson(d,fs.saved) && d["estimates"]==true);
  assert(d["samples"][0].size()==7 && d["samples"][0][4]==2);
  assert(fabs(d["samples"][0][5].as<float>()-1.9f)<.001f && d["samples"][1][5].isNull());
  assert(fabs(d["dose_g"].as<float>()-14.1f)<.001f && d["ratio"]==2.5);
  assert(fabs(d["target_g"].as<float>()-35.3f)<.001f && fabs(d["stop_g"].as<float>()-33.8f)<.001f);
  std::string page;
  File first{&page,None};
  size_t n=0;
  assert(a.encode(first,0,1,n)==Saved && !deserializeJson(d,page));
  assert(d["ratio"]==2.5 && d["count"]==2 && d["samples"].size()==1);
  a.setGoal(NAN,0,36,1.5f);
  fs.saved.clear(); assert(save()==Saved && !deserializeJson(d,fs.saved));
  assert(!d.containsKey("dose_g") && !d.containsKey("ratio") && d["target_g"]==36 && d["stop_g"]==34.5);
  a.setGoal(NAN,0,0,1.5f);
  a.calibration=true; a.corrected=false; fs.saved.clear(); assert(save()==Saved);
  assert(!deserializeJson(d,fs.saved) && d["calibration"]==true && d["samples"][0].size()==4);
  assert(!d.containsKey("target_g") && !d.containsKey("stop_g"));
  puts("History OK: 2700 samples, partial capture, fault injection, RAM recovery, retry and ID collision");
}
