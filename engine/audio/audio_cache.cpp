#include "audio_cache.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>

namespace engine::audio {

namespace fs = std::filesystem;

namespace {

struct Hash128 {
  uint64_t a = 0xcbf29ce484222325ull, b = 0x84222325cbf29ce4ull;
  void Add(const void* data, size_t n) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < n; i++) {
      a = (a ^ p[i]) * 0x100000001b3ull;
      b = ((b ^ (static_cast<uint64_t>(p[i]) + 0x9eull)) * 0x9E3779B97F4A7C15ull) ^ (b >> 29);
    }
  }
  void AddNumber(uint64_t v) { Add(&v, sizeof v); }
  std::string Hex() const {
    char buf[40];
    std::snprintf(buf, sizeof buf, "%016llx%016llx", static_cast<unsigned long long>(a), static_cast<unsigned long long>(b));
    return buf;
  }
};

void Put32(std::vector<uint8_t>& v, uint32_t x) {
  for (int i = 0; i < 4; i++) v.push_back(static_cast<uint8_t>(x >> (8 * i)));
}
bool Get32(const std::vector<uint8_t>& v, size_t& at, uint32_t& x) {
  if (at + 4 > v.size()) return false;
  x = static_cast<uint32_t>(v[at]) | static_cast<uint32_t>(v[at + 1]) << 8 | static_cast<uint32_t>(v[at + 2]) << 16 | static_cast<uint32_t>(v[at + 3]) << 24;
  at += 4;
  return true;
}
constexpr char kMagic[4] = {'X', 'S', 'C', '1'};

fs::path EntryPath(const fs::path& folder, const std::string& name) { return folder / name; }

}

std::string StreamCacheKey(const std::vector<uint8_t>& source, const std::string& params) {
  Hash128 h;
  h.AddNumber(kStreamConverterVersion);
  h.AddNumber(source.size());
  h.Add(source.data(), source.size());
  h.AddNumber(params.size());
  h.Add(params.data(), params.size());
  return h.Hex();
}

bool LoadCachedStream(const fs::path& folder, const std::string& key, BuildResult& out) {
  const fs::path file = EntryPath(folder, key + ".sc");
  std::ifstream in(file, std::ios::binary);
  if (!in) return false;
  std::vector<uint8_t> all((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  in.close();
  if (all.size() < 4 + 4 + 16 || std::memcmp(all.data(), kMagic, 4) != 0) return false;
  Hash128 h;
  h.Add(all.data(), all.size() - 16);
  uint64_t a, b;
  std::memcpy(&a, &all[all.size() - 16], 8), std::memcpy(&b, &all[all.size() - 8], 8);
  if (a != h.a || b != h.b) return false;
  all.resize(all.size() - 16);
  size_t at = 4;
  uint32_t version = 0, notes = 0, hs = 0, bs = 0;
  if (!Get32(all, at, version) || version != kStreamConverterVersion || !Get32(all, at, notes)) return false;
  BuildResult r;
  for (uint32_t i = 0; i < notes; i++) {
    uint32_t n = 0;
    if (!Get32(all, at, n) || at + n > all.size()) return false;
    r.notes.emplace_back(reinterpret_cast<const char*>(&all[at]), n);
    at += n;
  }
  if (!Get32(all, at, hs) || !Get32(all, at, bs) || at + static_cast<size_t>(hs) + static_cast<size_t>(bs) != all.size()) return false;
  r.header.assign(all.begin() + static_cast<std::ptrdiff_t>(at), all.begin() + static_cast<std::ptrdiff_t>(at + hs));
  r.body.assign(all.begin() + static_cast<std::ptrdiff_t>(at + hs), all.end());
  AdpcmChannel back[2];
  std::string ignore;
  if (!ParseStreamHeader(r.header, r.info, back, ignore)) return false;
  out = std::move(r);
  std::error_code ec;
  fs::last_write_time(file, fs::file_time_type::clock::now(), ec);
  return true;
}

bool StoreCachedStream(const fs::path& folder, const std::string& key, const BuildResult& result) {
  std::error_code ec;
  fs::create_directories(folder, ec);
  std::vector<uint8_t> all;
  all.reserve(result.header.size() + result.body.size() + 256);
  all.insert(all.end(), kMagic, kMagic + 4);
  Put32(all, kStreamConverterVersion);
  Put32(all, static_cast<uint32_t>(result.notes.size()));
  for (const std::string& n : result.notes) {
    Put32(all, static_cast<uint32_t>(n.size()));
    all.insert(all.end(), n.begin(), n.end());
  }
  Put32(all, static_cast<uint32_t>(result.header.size()));
  Put32(all, static_cast<uint32_t>(result.body.size()));
  all.insert(all.end(), result.header.begin(), result.header.end());
  all.insert(all.end(), result.body.begin(), result.body.end());
  Hash128 h;
  h.Add(all.data(), all.size());
  all.resize(all.size() + 16);
  std::memcpy(&all[all.size() - 16], &h.a, 8), std::memcpy(&all[all.size() - 8], &h.b, 8);
  const fs::path file = EntryPath(folder, key + ".sc"), tmp = EntryPath(folder, key + ".tmp");
  {
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(reinterpret_cast<const char*>(all.data()), static_cast<std::streamsize>(all.size()));
    if (!out) {
      out.close();
      fs::remove(tmp, ec);
      return false;
    }
  }
  fs::rename(tmp, file, ec);
  if (ec) {
    ec.clear();
    fs::remove(file, ec);
    ec.clear();
    fs::rename(tmp, file, ec);
  }
  if (ec) {
    fs::remove(tmp, ec);
    return false;
  }
  return true;
}

size_t PruneStreamCache(const fs::path& folder, uint64_t maxBytes) {
  struct Item {
    fs::path path;
    uint64_t size;
    fs::file_time_type time;
  };
  std::vector<Item> items;
  uint64_t total = 0;
  std::error_code ec;
  for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
    const fs::path p = it->path();
    if (p.extension() != ".sc" && p.extension() != ".tmp") continue;
    std::error_code e2;
    const uint64_t size = it->file_size(e2);
    if (e2) continue;
    const fs::file_time_type time = it->last_write_time(e2);
    items.push_back({p, size, time});
    total += size;
  }
  if (total <= maxBytes) return 0;
  std::sort(items.begin(), items.end(), [](const Item& x, const Item& y) { return x.time < y.time; });
  size_t removed = 0;
  for (const Item& i : items) {
    if (total <= maxBytes) break;
    if (fs::remove(i.path, ec)) total -= i.size, removed++;
  }
  return removed;
}

}
