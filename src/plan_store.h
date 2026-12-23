#pragma once
#include <initializer_list>
#include "plans.h"

// A completed v6 file is the one-time migration marker. Never modify the
// previous format, and never import it over a current file or its backup.
namespace planStore {
constexpr const char* current = "/plans6.json";
constexpr const char* backup = "/plans6.bak";
constexpr const char* pending = "/plans6.tmp";

template <class FS>
bool save(FS& fs, const Plans& plans) {
  DynamicJsonDocument doc(Plans::JsonCapacity);
  plans.write(doc);
  if (doc.overflowed()) return false;
  const size_t size = measureJson(doc);
  auto out = fs.open(pending, "w");
  if (!out || serializeJson(doc, out) != size) return false;
  out.close();
  auto check = fs.open(pending, "r");
  if (!check || check.size() != size) return false;
  check.close();
  if (fs.exists(current)) {
    if (fs.exists(backup) && !fs.remove(backup)) return false;
    if (!fs.rename(current, backup)) return false;
  }
  if (!fs.rename(pending, current)) {
    if (fs.exists(backup)) fs.rename(backup, current);
    return false;
  }
  if (fs.exists(backup)) fs.remove(backup);
  return true;
}

template <class FS>
bool load(FS& fs, Plans& plans) {
  const char* path = fs.exists(current) ? current : fs.exists(backup) ? backup : nullptr;
  const bool migrating = path == nullptr;
  if (migrating) {
    path = fs.exists("/plans5.json") ? "/plans5.json" : fs.exists("/plans5.bak") ? "/plans5.bak" : nullptr;
  }
  const bool upgradeTimers = migrating && path;
  if (!path) {
    for (const char* prior : {"/plans4.json", "/plans4.bak", "/plans.json", "/plans.bak"}) {
      if (fs.exists(prior)) { path = prior; break; }
    }
    if (!path) {
      plans.defaults();
      return true;
    }
  }
  {
    // Release the document and file handle before allocating the writer.
    DynamicJsonDocument doc(Plans::JsonCapacity);
    auto file = fs.open(path, "r");
    if (!file || deserializeJson(doc, file)) return false;
    const auto data = doc.as<JsonVariantConst>();
    if (!migrating) return plans.read(data);
    if (upgradeTimers ? !plans.read(data, true) : !plans.readPrevious(data)) return false;
  }
  return save(fs, plans);
}
}  // namespace planStore
