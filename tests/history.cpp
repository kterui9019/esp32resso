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
  for(unsigned i=0;i<2700;++i)a.rows[a.used++]={i*50,880,820,0};
  a.rows[0]={0,-1,INT16_MIN,100};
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
  a.rows[0]={0,880,INT16_MIN,0};a.used=1;a.finish(NAN,"partial",true,123);
  fs.saved.clear();assert(save()==Saved);
  assert(!deserializeJson(d,fs.saved) && d["partial"]==true && d["final_g"].isNull());
  puts("History OK: 2700 samples, partial capture, fault injection, RAM recovery, retry and ID collision");
}
