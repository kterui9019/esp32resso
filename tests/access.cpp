#include "../src/access.h"
#include <cassert>
#include <cstdio>
#include <string>
int main(){
  using namespace accessPolicy;
  const std::string code="03aaccffeebb11223344001122334455";
  const char* key=code.c_str();
  const std::string cookie="espresso_lan="+code;
  assert(codeValid(key) && !codeValid("") && !codeValid((code+"0").c_str()));
  assert(!paired(nullptr,key) && !paired(cookie.c_str(),""));
  assert(paired(cookie.c_str(),key) && paired(("sid=x; "+cookie+"; z=y").c_str(),key));
  assert(!paired(("prefix_"+cookie).c_str(),key));
  assert(!paired((cookie+"a").c_str(),key) && !paired("espresso_lan=03",key));
  assert(!paired(cookie.c_str(),"13aaccffeebb11223344001122334455"));
  assert(host(true,"192.168.4.1","192.168.4.1"));
  assert(!host(true,"espresso.local","192.168.4.1"));
  assert(!host(true,"192.168.4.1","192.168.1.8"));
  assert(!host(false,"192.168.4.1","192.168.4.1"));
  assert(!host(false,"192.168.4.1","192.168.1.8"));
  assert(host(false,"espresso.local","192.168.1.8"));
  assert(host(false,"192.168.1.8","192.168.1.8"));
  assert(!host(false,"espresso.local.attacker.test","192.168.1.8"));
  assert(!host(false,"espresso.local","0.0.0.0"));
  assert(sameOrigin("espresso.local","http://espresso.local"));
  assert(!sameOrigin("espresso.local","http://espresso.local:8080"));
  assert(!sameOrigin("192.168.4.1","http://192.168.4.10"));
  assert(!sameOrigin("192.168.4.1","null") && !sameOrigin("192.168.4.1",""));
  Quiet q;
  assert(!q.ready(999,0) && q.ready(1000,0) && !q.ready(1200,1));
  q.sample(1201,1);
  assert(!q.ready(2200,1) && q.ready(2201,1));
  q.sample(UINT32_MAX-499,100);
  assert(!q.ready(499,100) && q.ready(500,100));
  puts("Network policy OK: pairing, interface, origin, Z-C quiet interval");
}
