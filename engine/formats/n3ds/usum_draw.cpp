#include "n3ds_draw.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>

namespace fs = std::filesystem;

namespace n3ds {

namespace {

struct Ledger {
  std::string file;
  std::map<std::string, char> m;
  std::mutex mu;
  explicit Ledger(const std::string& f) : file(f) { if (!file.empty()) m = read_giveup(file); }
  bool has(const std::string& n) { std::lock_guard<std::mutex> g(mu); return m.count(n) != 0; }
  char state(const std::string& n) { std::lock_guard<std::mutex> g(mu); auto it = m.find(n); return it == m.end() ? 0 : it->second; }
  void set(const std::string& n, char s) { std::lock_guard<std::mutex> g(mu); m[n] = s; save_locked(); }
  void forget(const std::string& n) { std::lock_guard<std::mutex> g(mu); m.erase(n); save_locked(); }
  void save_locked() {
    if (file.empty()) return;
    std::error_code ec;
    fs::create_directories(fs::path(file).parent_path(), ec);
    const std::string part = file + ".part";
    {
      std::ofstream o(part, std::ios::binary | std::ios::trunc);
      for (auto& kv : m) o << kv.first << '\t' << kv.second << '\n';
    }
    fs::rename(part, file, ec);
  }
};

std::string read_current(const fs::path& out) {
  std::ifstream in(out / "draw.current", std::ios::binary);
  std::string s;
  std::getline(in, s);
  while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ')) s.pop_back();
  return s;
}

}

std::map<std::string, char> read_giveup(const std::string& file) {
  std::map<std::string, char> m;
  std::ifstream in(file, std::ios::binary);
  std::string line;
  while (std::getline(in, line)) {
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
    const size_t tab = line.rfind('\t');
    if (tab == std::string::npos || tab == 0 || tab + 2 != line.size()) continue;
    const char s = line[tab + 1];
    if (s == '1' || s == 'x') m[line.substr(0, tab)] = s;
  }
  return m;
}

std::vector<std::string> draw_items(const DrawArgs& d, const std::vector<std::string>& items, const std::vector<std::string>& names, const std::string& tag, int runs_asked) {
  const fs::path out(d.out);
  const bool tracking = d.max_rounds > 1 && !d.giveup_file.empty();
  Ledger L(tracking ? d.giveup_file : std::string());
  auto cancelled = [&]() { return d.cancelled && d.cancelled(); };
  auto log = [&](const std::string& s) { if (d.log) d.log(s); };
  std::map<std::string, std::string> name_of;
  std::map<std::string, std::string> item_of;
  for (size_t i = 0; i < items.size(); i++) {
    name_of[items[i]] = names[i];
    std::string stem = names[i];
    if (stem.size() > 4 && stem.compare(stem.size() - 4, 4, ".png") == 0) stem.resize(stem.size() - 4);
    item_of[stem] = items[i];
  }
  auto have = [&](const std::string& item) { return fs::exists(out / name_of[item]); };
  std::vector<std::string> need;
  for (size_t i = 0; i < items.size(); i++) if (!fs::exists(out / names[i]) && !(tracking && L.has(names[i]))) need.push_back(items[i]);
  const int runs = std::max(1, std::min(runs_asked, (int)std::max<size_t>(need.size(), 1)));
  std::vector<std::vector<std::string>> pieces((size_t)runs);
  for (int k = 0; k < runs; k++) for (size_t i = need.size() * (size_t)k / (size_t)runs; i < need.size() * (size_t)(k + 1) / (size_t)runs; i++) pieces[(size_t)k].push_back(need[i]);

  std::mutex note_mu;
  auto note = [&](const std::string& s) {
    log(s);
    if (d.crash_note.empty()) return;
    std::lock_guard<std::mutex> g(note_mu);
    std::error_code ec;
    fs::create_directories(fs::path(d.crash_note).parent_path(), ec);
    std::ofstream(d.crash_note, std::ios::app | std::ios::binary) << s << "\n";
  };

  auto draw = [&](int k) {
    int n = 0;
    auto tag_of = [&]() { return tag + std::to_string(k) + "_" + std::to_string(n++); };
    auto batches = [&](const std::vector<std::string>& list) {
      std::vector<std::vector<std::string>> bs;
      std::vector<std::string> part;
      size_t size = 0;
      for (auto& it : list) {
        if (!part.empty() && size + it.size() + 1 > d.max_chars) { bs.push_back(part); part.clear(); size = 0; }
        part.push_back(it);
        size += it.size() + 1;
      }
      if (!part.empty()) bs.push_back(part);
      return bs;
    };
    if (!tracking) {
      for (auto& b : batches(pieces[(size_t)k])) d.run(b, tag_of());
      return;
    }
    int idle = 0;
    for (int round = 0; round < d.max_rounds; round++) {
      if (cancelled()) return;
      std::vector<std::string> miss;
      for (auto& it : pieces[(size_t)k]) if (!have(it) && !L.has(name_of[it])) miss.push_back(it);
      if (miss.empty()) break;
      bool gave = false;
      for (auto& b : batches(miss)) {
        if (cancelled()) return;
        std::error_code ec;
        fs::remove(out / "draw.current", ec);
        const int rc = d.run(b, tag_of());
        if (cancelled()) return;
        if (rc == 0 || rc == 2) {
          for (auto& it : b) if (!have(it)) { L.set(name_of[it], '1'); gave = true; note("render: " + name_of[it] + " was not drawn (the game could not draw it): given up for now"); }
        } else {
          const std::string cur = read_current(out);
          const auto f = item_of.find(cur);
          if (!cur.empty() && f != item_of.end() && !have(f->second) && !L.has(name_of[f->second])) {
            L.set(name_of[f->second], '1');
            gave = true;
            note("render: the drawing process ended (code " + std::to_string(rc) + ") while drawing " + cur + ": given up for now");
          } else {
            note("render: the drawing process ended (code " + std::to_string(rc) + "), no picture was named (" + (cur.empty() ? std::string("draw.current empty") : cur) + ")");
          }
          break;
        }
      }
      size_t left = 0;
      for (auto& it : miss) if (!have(it)) left++;
      if (gave || left < miss.size()) { idle = 0; continue; }
      if (++idle >= 2) break;
      for (auto& it : miss) if (!have(it)) { L.set(name_of[it], '1'); note("render: " + name_of[it] + " was not drawn in a round that drew nothing: given up for now"); break; }
    }
  };
  std::vector<std::thread> th;
  for (int k = 0; k < runs; k++) if (!pieces[(size_t)k].empty()) th.emplace_back(draw, k);
  for (auto& t : th) t.join();

  if (tracking && !cancelled()) {
    int idx = 0;
    for (size_t i = 0; i < items.size(); i++) {
      if (fs::exists(out / names[i]) || L.state(names[i]) != '1') continue;
      if (cancelled()) break;
      std::error_code ec;
      fs::remove(out / "draw.current", ec);
      const int rc = d.run({items[i]}, tag + "e_" + std::to_string(idx++));
      if (cancelled()) break;
      if (fs::exists(out / names[i])) { L.forget(names[i]); log("render: " + names[i] + " was drawn alone"); }
      else { L.set(names[i], 'x'); note("render: " + names[i] + " could not be drawn alone either (code " + std::to_string(rc) + "): left out"); }
    }
  }
  std::vector<std::string> missing;
  for (auto& nm : names) if (!fs::exists(out / nm)) missing.push_back(nm);
  return missing;
}

}
