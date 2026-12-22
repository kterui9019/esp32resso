#include "../src/plan_store.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <string>

struct MemoryFile {
  std::string* bytes;
  size_t pos;
  operator bool() const { return bytes != nullptr; }
  size_t size() const { return bytes->size(); }
  void close() {}
  int read() { return pos < size() ? (unsigned char)(*bytes)[pos++] : -1; }
  size_t readBytes(char* dst, size_t n) {
    const size_t count = bytes->copy(dst, n, pos);
    pos += count;
    return count;
  }
  size_t write(const uint8_t* p, size_t n) {
    bytes->append(reinterpret_cast<const char*>(p), n);
    return n;
  }
  size_t write(uint8_t b) { return write(&b, 1); }
};
struct MemoryFS {
  std::map<std::string,std::string> files;
  bool failPublish = false;
  bool exists(const char* name) const { return files.count(name); }
  bool remove(const char* name) { return files.erase(name); }
  MemoryFile open(const char* name, const char* mode) {
    if (*mode == 'w') files[name].clear();
    return {exists(name) ? &files[name] : nullptr, 0};
  }
  bool rename(const char* source, const char* dest) {
    if (!exists(source) || exists(dest)) return false;
    if (failPublish && !strcmp(source, planStore::pending)) return false;
    files[dest] = files[source];
    return remove(source);
  }
};

int main() {
  using namespace planStore;
  MemoryFS fs;
  Plans p{};
  assert(load(fs,p) && p.count == 4 && fs.files.empty());
  fs.files["/plans4.json"] = R"({"rev":11,"kp":7,"ki":1,"drip":2.5,"hydraulics":{"fixed":4.5},
    "trial":{"source":1,"maxSource":2,"loadSource":3,
    "hydraulics":{"p1":4.8,"q1":2.5,"u1":55,"p2":5.2,"q2":4.4,"u2":66,
                  "pMax":5.5,"qMax":6,"pLoad":11.73,"qLoad":3.2}},
    "profiles":[{"name":"old","steps":[{"until":3}]}]})";
  fs.files["/settings"] = "settings";
  fs.files["/s28.json"] = "shot";
  fs.files["/lan.json"] = "wifi";
  const auto original = fs.files;

  fs.failPublish = true;
  assert(!load(fs,p) && !fs.exists(current));
  fs.failPublish = false;
  assert(load(fs,p) && fs.exists(current) && p.count == 4 && p.rev == 12);
  assert(p.kp == 7 && p.ki == 1 && p.drip == 2.5f && p.hydraulics.fixed == 4.5f);
  assert(p.trial.valid() && p.trial.maxSource == 2 && p.needsCalibration);
  const auto& pre = p.items[1];
  assert(pre.steps[0].mode == Basis::Trial && pre.steps[0].target == 3);
  assert(pre.steps[1].mode == Basis::Trial && pre.steps[1].target == 9 && pre.steps[1].extended);
  assert(!p.byId(9) && p.byId(8)->calibration && p.byId(10)->measurement());

  // A subsequent normal save supersedes the old file, including an empty list.
  strcpy(p.items[1].name, "mine");
  ++p.rev;
  assert(save(fs,p));
  Plans restored{};
  assert(load(fs,restored) && restored.rev == 13 && !strcmp(restored.items[1].name,"mine"));
  assert(restored.items[1].steps[1].extended && restored.trial.valid());
  p.count = 0;
  ++p.rev;
  fs.failPublish = true;
  assert(!save(fs,p));
  assert(load(fs,restored) && restored.rev == 13 && restored.count == 4);
  assert(fs.rename(current,backup)); // interrupted after moving the previous version
  assert(load(fs,restored) && restored.rev == 13 && restored.count == 4);
  fs.failPublish = false;
  assert(save(fs,p) && load(fs,restored) && restored.rev == 14 && !restored.count);
  assert(restored.trial.valid());
  fs.files[current] = "{";
  assert(!load(fs,restored) && fs.files[current] == "{");
  for (const auto& entry : original) assert(fs.files.at(entry.first) == entry.second);
  puts("Recipe storage OK: single reset, retained settings, interrupted save and retry");
}
