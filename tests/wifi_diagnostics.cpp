#include "../src/wifi_diagnostics.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static void check(home::StationDiagnostics::Report report, const char* state, unsigned reason=0) {
  assert(!strcmp(report.state,state) && report.reason==reason);
}

int main() {
  home::StationDiagnostics station;
  check(station.report(false,false,false,false,false,100),"unset");
  station.trying(100);
  check(station.report(true,false,false,false,false,100),"connecting");
  station.failedToStart();
  check(station.report(true,false,false,false,false,200),"start_failed");
  station.disconnected(201);
  station.disconnected(8);
  check(station.report(true,false,false,false,false,300),"failed",201);
  assert(!station.retry(30099,false));
  assert(station.retry(30100,false));
  station.trying(30100);
  assert(station.attempts==2);
  check(station.report(true,false,false,false,false,30101),"failed",201);
  station.disconnected(202);
  check(station.report(true,false,false,false,false,30200),"failed",202);
  check(station.report(true,false,false,false,true,71000),"waiting_ip");
  assert(!station.retry(71000,true));
  station.gotIp();
  check(station.report(true,false,false,true,true,71100),"ip_conflict");
  check(station.report(true,false,true,false,true,71101),"online");
  check(station.report(true,false,false,false,false,71102),"failed");
  station.disconnected(204);
  check(station.report(true,true,false,false,false,72000),"applying");
  station.reset();
  assert(station.attempts==0);
  station.trying(UINT32_MAX-999);
  check(station.report(true,false,false,false,false,1000),"connecting");
  assert(!station.retry(28999,false) && station.retry(29000,false));
  check(station.report(true,false,false,false,false,29000),"failed");
  puts("Station diagnostics OK: retries, association, DHCP, reason lifetime, IP overlap and timer wrap");
}
