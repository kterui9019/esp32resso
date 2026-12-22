#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Treat the recovery AP and the home LAN as different trust boundaries.
// The Host header alone cannot tell which one a TCP connection reached.
namespace accessPolicy {
inline bool codeValid(const char* code) {
  return code && strlen(code)==32 && strspn(code,"0123456789abcdef")==32;
}
inline bool paired(const char* cookies, const char* code) {
  if (!cookies || !codeValid(code)) return false;
  const char key[]="espresso_lan=";
  while (*cookies) {
    cookies += strspn(cookies," \t");
    size_t len=strcspn(cookies,";");
    if (len==sizeof(key)-1+32 && !memcmp(cookies,key,sizeof(key)-1) &&
        !memcmp(cookies+sizeof(key)-1,code,32)) return true;
    cookies+=len;
    if (*cookies) ++cookies;
  }
  return false;
}
inline bool host(bool ap, const char* value, const char* localIp) {
  if (!value || !localIp || !*localIp || !strcmp(localIp,"0.0.0.0")) return false;
  if (ap) return !strcmp(localIp,"192.168.4.1") && !strcmp(value,localIp);
  return strcmp(localIp,"192.168.4.1") &&
         (!strcmp(value,localIp) || !strcmp(value,"espresso.local"));
}
inline bool sameOrigin(const char* host, const char* origin) {
  return host && *host && origin && !strncmp(origin,"http://",7) && !strcmp(origin+7,host);
}
struct Quiet {
  uint32_t edges=0, last=0;
  void sample(uint32_t now, uint32_t count) {
    if (count!=edges) { edges=count; last=now; }
  }
  bool ready(uint32_t now, uint32_t count) const { return edges==count && now-last>=1000; }
};
}  // namespace accessPolicy
