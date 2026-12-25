#include "../src/notes.h"
#include <cassert>
#include <map>
#include <string>

struct File {
  std::string& data;
  bool shortWrite, corrupt;
  operator bool() const { return true; }
  size_t size() const { return data.size(); }
  void close() {}
  size_t write(const uint8_t* p, size_t n) {
    data.assign(reinterpret_cast<const char*>(p), shortWrite ? n - 1 : n);
    if (corrupt) data[0] ^= 1;
    return size();
  }
  size_t readBytes(char* p, size_t n) { return data.copy(p, n); }
};
struct Storage {
  std::map<std::string, std::string> files;
  std::string failRename, failDelete;
  bool shortWrite = false, corrupt = false;
  bool exists(const char* path) const { return files.count(path); }
  File open(const char* path, const char*) { return {files[path], shortWrite, corrupt}; }
  bool remove(const char* path) { return failDelete != path && files.erase(path); }
  bool rename(const char* from, const char* to) {
    if (!exists(from) || exists(to) || from == failRename) return false;
    files[to] = files[from];
    files.erase(from);
    return true;
  }
};

int main() {
  using namespace notes;
  assert(parseId("36", 2) == 36 && parseId("4294967295", 10) == UINT32_MAX);
  for (auto bad : {"", "0", "036", "36/1", "-1", " 36", "4294967296", "10000000000"})
    assert(!parseId(bad, strlen(bad)));
  assert(!parseId("36\0x", 4));
  const auto taste = [](const std::string& s) { return validText(s.c_str(), s.size(), TasteBytes, true); };
  assert(validText("", 0, GrindBytes) && validText("1.75", 4, GrindBytes));
  assert(validText("あいうえおかきく", 24, GrindBytes));
  assert(!validText("あいうえおかきくa", 25, GrindBytes));
  assert(!validText("3\n4", 3, GrindBytes));
  assert(taste("甘い ☕️\r\nえぐみ少ない 🫘") && taste(std::string(240, 'x')) && !taste(std::string(241, 'x')));
  assert(!taste(std::string("a\0b", 3)) && !taste("\x7f"));
  for (auto bad : {"\x80", "\xc0\x80", "\xe0\x80\x80", "\xed\xa0\x80", "\xf0\x80\x80\x80",
                   "\xf4\x90\x80\x80", "\xf5\x80\x80\x80", "\xe3\x81", "\xf0\x90\x80x"})
    assert(!taste(bad));

  Storage fs;
  fs.files["/s36.json"] = "raw";
  Files f(36);
  assert(!f.find(fs));
  const std::string prev = R"({"grind":"1.7","taste":"甘い"})", edit = R"({"grind":"","taste":""})";
  assert(f.save(fs, prev.c_str(), prev.size()));
  auto retry = [&] { return f.save(fs, edit.c_str(), edit.size()); };
  fs.shortWrite = true;
  assert(!retry() && fs.files.at(f.find(fs)) == prev);
  fs.shortWrite = false;
  fs.corrupt = true;
  assert(!retry() && fs.files.at(f.find(fs)) == prev);
  fs.corrupt = false;
  fs.failRename = f.current;
  assert(!retry() && fs.files.at(f.find(fs)) == prev);
  fs.failRename = f.pending;
  assert(!retry() && fs.files.at(f.find(fs)) == prev && !fs.exists(f.current));
  fs.files[f.pending] = "partial"; // Power lost after moving current to backup.
  assert(fs.files.at(f.find(fs)) == prev);
  fs.failRename.clear();
  assert(retry() && fs.files.at(f.find(fs)) == edit && fs.files.size() == 2);
  fs.files[f.backup] = prev;
  fs.files[f.pending] = "partial";
  fs.failDelete = f.backup;
  assert(!f.erase(fs) && fs.files.at(f.find(fs)) == edit);
  fs.failDelete.clear();
  assert(f.erase(fs) && f.erase(fs) && !f.find(fs));
  assert(fs.files.size() == 1 && fs.files.at("/s36.json") == "raw");
  puts("Shot notes OK: UTF-8, edits, interrupted writes, deletion, original shot preserved");
}
