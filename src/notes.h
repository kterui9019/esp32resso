#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace notes {
constexpr size_t GrindBytes = 24, TasteBytes = 240;
// Quotes, backslashes and permitted control characters may double in JSON.
constexpr size_t JsonBytes = 2 * (GrindBytes + TasteBytes) + 32;

inline bool validText(const char* s, size_t len, size_t maxBytes, bool multiline = false) {
  if (!s || len > maxBytes) return false;
  const auto* p = reinterpret_cast<const uint8_t*>(s);
  const auto* end = p + len;
  while (p < end) {
    const uint8_t c = *p++;
    if (multiline && (c == '\r' || c == '\n' || c == '\t')) continue;
    if (c < 0x20 || c == 0x7f) return false;
    if (c < 0x80) continue;
    if (c < 0xc2 || c > 0xf4) return false;
    const int extra = c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3;
    // Reject truncated sequences, overlong encodings, surrogates and > U+10ffff.
    if (end - p < extra || (c == 0xe0 && *p < 0xa0) || (c == 0xed && *p > 0x9f) ||
        (c == 0xf0 && *p < 0x90) || (c == 0xf4 && *p > 0x8f)) return false;
    for (int k = 0; k < extra; ++k) if ((*p++ & 0xc0) != 0x80) return false;
  }
  return true;
}

inline uint32_t parseId(const char* s, size_t len) {
  if (!s || !len || len > 10 || *s == '0') return 0;
  uint32_t id = 0;
  for (size_t i = 0; i < len; ++i) {
    const unsigned digit = unsigned(s[i] - '0');
    if (digit > 9 || id > (UINT32_MAX - digit) / 10) return 0;
    id = id * 10 + digit;
  }
  return id;
}

// Keep original samples immutable, including on machines with older shots.
// Only .json and .bak are committed. Never expose an interrupted .tmp.
struct Files {
  char current[20], backup[20], pending[20];
  explicit Files(uint32_t id) {
    snprintf(current, sizeof current, "/n%lu.json", (unsigned long)id);
    snprintf(backup, sizeof backup, "/n%lu.bak", (unsigned long)id);
    snprintf(pending, sizeof pending, "/n%lu.tmp", (unsigned long)id);
  }
  template <class FS>
  const char* find(FS& fs) const {
    return fs.exists(current) ? current : fs.exists(backup) ? backup : nullptr;
  }
  template <class FS>
  bool erase(FS& fs) const {
    // A deleted highest shot ID may be reissued on reboot.
    return (!fs.exists(pending) || fs.remove(pending)) &&
           (!fs.exists(backup) || fs.remove(backup)) &&
           (!fs.exists(current) || fs.remove(current));
  }
  template <class FS>
  bool save(FS& fs, const char* json, size_t n) const {
    if (!n || n > JsonBytes) return false;
    auto out = fs.open(pending, "w");
    if (!out) return false;
    bool ok = out.write(reinterpret_cast<const uint8_t*>(json), n) == n;
    out.close();
    if (ok) {
      auto check = fs.open(pending, "r");
      char bytes[JsonBytes];
      ok = check && check.size() == n && check.readBytes(bytes, n) == n && !memcmp(bytes, json, n);
      check.close();
    }
    if (ok && fs.exists(current)) {
      ok = (!fs.exists(backup) || fs.remove(backup)) && fs.rename(current, backup);
    }
    if (!ok || !fs.rename(pending, current)) {
      fs.remove(pending);
      return false; // If the last rename failed, find() still serves the backup.
    }
    if (fs.exists(backup)) fs.remove(backup);
    return true;
  }
};
}  // namespace notes

#ifdef ARDUINO
// Called under the history lock, before removing the corresponding shot.
inline bool eraseNotes(uint32_t id) { return notes::Files(id).erase(SPIFFS); }

inline void notesRoutes() {
  server.on("/notes", HTTP_GET | HTTP_POST, [](Request* r) {
    const bool save = r->method() == HTTP_POST;
    if (!(save ? local(r) : authorized(r))) return r->send(403);
    if (!r->hasParam("id")) return r->send(400);
    const auto& arg = r->getParam("id")->value();
    const uint32_t id = notes::parseId(arg.c_str(), arg.length());
    if (!id) return r->send(400);

    Lock lock;
    if (!mounted) return r->send(503);
    if (save && maintenanceBusy()) return r->send(409);
    if (!SPIFFS.exists(shotPath(id))) return r->send(404);
    notes::Files files(id);
    StaticJsonDocument<384> doc;
    if (!save) {
      doc.to<JsonObject>();
      if (const char* path = files.find(SPIFFS)) {
        auto file = SPIFFS.open(path, "r");
        if (!file || file.size() > notes::JsonBytes || deserializeJson(doc, file) ||
            !doc["grind"].is<const char*>() || !doc["taste"].is<const char*>()) return r->send(500);
      }
      return jsonPrivate(r, doc);
    }
    if (!r->hasParam("grind", true) || !r->hasParam("taste", true)) return r->send(400);
    const auto& grind = r->getParam("grind", true)->value();
    const auto& taste = r->getParam("taste", true)->value();
    if (!notes::validText(grind.c_str(), grind.length(), notes::GrindBytes) ||
        !notes::validText(taste.c_str(), taste.length(), notes::TasteBytes, true)) return r->send(422);
    doc["grind"] = grind.c_str();
    doc["taste"] = taste.c_str();
    char json[notes::JsonBytes];
    const size_t n = serializeJson(doc, json, sizeof json);
    if (doc.overflowed() || n != measureJson(doc)) return r->send(500);
    r->send(files.save(SPIFFS, json, n) ? 204 : 507);
  });
}
#endif
