#include <dolphin/gx.h>
#include <aurora/texture.hpp>
#include <sharp_text.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

struct GStexture;
extern "C" void* GStextureLockImage(GStexture* tex, uint8_t n);

extern "C" {
int PortXD_SharpTextOn = 0;
}

namespace {
namespace eh = engine::hdtex;
constexpr uint32_t kSheet = 512;

struct Placed {
  uint16_t x, y, w, h;
  uint64_t key;
};
struct Sheet {
  const uint8_t* data = nullptr;
  std::vector<Placed> letters;
  bool registered = false;
};

std::mutex sMutex;
Sheet sSheets[2];
const uint8_t* sLastLock = nullptr;
eh::SharpFont sFont;
bool sWanted = false;
std::atomic<uint64_t> sMade{0}, sMadeNs{0}, sLettersSharp{0}, sLettersOwn{0};
bool sOwnOnly = false;
int sLog = 0;

inline size_t I4Byte(uint32_t x, uint32_t y) { return (((x >> 3) + (y >> 3) * (kSheet / 8)) << 5) + (((x & 7) + ((y & 7) << 3)) >> 1); }

void ReadRows(const uint8_t* sheet, uint32_t x, uint32_t y, uint32_t w, uint32_t h, std::vector<uint8_t>& rows) {
  const uint32_t rb = eh::GlyphRowBytes(w);
  rows.resize(static_cast<size_t>(rb) * h);
  for (uint32_t r = 0; r < h; r++)
    for (uint32_t b = 0; b < rb; b++) rows[static_cast<size_t>(r) * rb + b] = sheet[I4Byte(x + 2 * b, y + r)];
}

Sheet* SheetFor(const void* data) {
  for (Sheet& s : sSheets)
    if (s.data == data) return &s;
  return nullptr;
}

bool Make(void*, const void* data, uint32_t width, uint32_t height, uint32_t gxFormat, std::vector<uint8_t>& out,
          uint32_t& outW, uint32_t& outH, uint32_t& outFormat) {
  if (width != kSheet || height != kSheet || gxFormat != GX_TF_I4) return false;
  const auto t0 = std::chrono::steady_clock::now();
  std::lock_guard lk(sMutex);
  const Sheet* s = SheetFor(data);
  if (s == nullptr || sFont.Empty()) return false;
  const uint32_t k = sFont.Scale(), W = kSheet * k;
  const uint8_t* sheet = static_cast<const uint8_t*>(data);
  out.assign(static_cast<size_t>(W) * W, 0);
  std::vector<uint8_t> rows;
  uint64_t sharp = 0, own = 0;
  for (const Placed& p : s->letters) {
    ReadRows(sheet, p.x, p.y, p.w, p.h, rows);
    const uint8_t* g = !sOwnOnly && eh::GlyphKey(p.w, p.h, rows.data()) == p.key ? sFont.Find(p.key, p.w, p.h) : nullptr;
    const uint32_t gw = p.w * k;
    for (uint32_t y = 0; y < p.h * k; y++) {
      uint8_t* d = &out[static_cast<size_t>(p.y * k + y) * W + p.x * k];
      if (g) {
        std::memcpy(d, g + static_cast<size_t>(y) * gw, gw);
      } else {
        const uint32_t rb = eh::GlyphRowBytes(p.w);
        auto px = [&](int c, int r) -> int {
          if (c < 0 || r < 0 || c >= static_cast<int>(p.w) || r >= static_cast<int>(p.h)) return 0;
          const uint8_t b = rows[static_cast<size_t>(r) * rb + c / 2];
          return ((c & 1) ? (b & 15) : (b >> 4)) * 17;
        };
        const float fy = (y + 0.5f) / k - 0.5f;
        const int r0 = static_cast<int>(std::floor(fy));
        const float ty = fy - r0;
        for (uint32_t x = 0; x < gw; x++) {
          const float fx = (x + 0.5f) / k - 0.5f;
          const int c0 = static_cast<int>(std::floor(fx));
          const float tx = fx - c0;
          const float top = px(c0, r0) * (1 - tx) + px(c0 + 1, r0) * tx;
          const float bottom = px(c0, r0 + 1) * (1 - tx) + px(c0 + 1, r0 + 1) * tx;
          d[x] = static_cast<uint8_t>(top * (1 - ty) + bottom * ty + 0.5f);
        }
      }
    }
    (g ? sharp : own)++;
  }
  outW = outH = W;
  outFormat = GX_TF_R8_PC;
  sLettersSharp += sharp;
  sLettersOwn += own;
  sMade++;
  sMadeNs += static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
  if (sLog > 1 || (sLog && (sMade == 1 || sMade % 300 == 0)))
    std::fprintf(stderr, "[sharp text] %llu sheets made, %.3f ms each, letters sharp %llu, from the sheet %llu\n",
                 static_cast<unsigned long long>(sMade.load()), sMadeNs.load() / 1e6 / static_cast<double>(sMade.load()),
                 static_cast<unsigned long long>(sLettersSharp.load()), static_cast<unsigned long long>(sLettersOwn.load()));
  return true;
}

struct Totals {
  ~Totals() {
    if (sLog && sMade.load() > 0)
      std::fprintf(stderr, "[sharp text] totals: %llu sheets made, %.3f ms each, letters sharp %llu, from the sheet %llu\n",
                   static_cast<unsigned long long>(sMade.load()), sMadeNs.load() / 1e6 / static_cast<double>(sMade.load()),
                   static_cast<unsigned long long>(sLettersSharp.load()), static_cast<unsigned long long>(sLettersOwn.load()));
  }
} sTotals;

void Register(Sheet& s) {
  if (s.registered || s.data == nullptr) return;
  aurora::texture::set_live_source(s.data, {Make, nullptr});
  s.registered = true;
}
}

extern "C" void* PortXD_MsgLockImage(GStexture* tex, uint8_t n) {
  void* image = GStextureLockImage(tex, n);
  if (!PortXD_SharpTextOn || image == nullptr) return image;
  const uint8_t* data = static_cast<const uint8_t*>(image);
  std::lock_guard lk(sMutex);
  if (data != sLastLock) {
    Sheet* s = SheetFor(data);
    if (s == nullptr) {
      for (Sheet& c : sSheets)
        if (c.data == nullptr) { s = &c; break; }
      if (s == nullptr) s = &sSheets[sSheets[0].data == sLastLock ? 1 : 0];
      if (s->registered) aurora::texture::set_live_source(s->data, {});
      *s = Sheet{};
      s->data = data;
    }
    s->letters.clear();
    sLastLock = data;
    if (sWanted) Register(*s);
  }
  return image;
}

extern "C" void PortXD_SharpGlyphQuad(float u0, float v0, float u1, float v1) {
  const int x = static_cast<int>(u0 * kSheet + 0.5f), y = static_cast<int>(v0 * kSheet + 0.5f);
  const int w = static_cast<int>(u1 * kSheet + 0.5f) - x, h = static_cast<int>(v1 * kSheet + 0.5f) - y;
  if (x < 0 || y < 0 || w <= 0 || h <= 0 || (x & 1) || x + w > static_cast<int>(kSheet) || y + h > static_cast<int>(kSheet))
    return;
  std::lock_guard lk(sMutex);
  Sheet* s = SheetFor(sLastLock);
  if (s == nullptr) return;
  std::vector<uint8_t> rows;
  ReadRows(s->data, x, y, w, h, rows);
  const Placed p{static_cast<uint16_t>(x), static_cast<uint16_t>(y), static_cast<uint16_t>(w), static_cast<uint16_t>(h),
                 eh::GlyphKey(w, h, rows.data())};
  auto& v = s->letters;
  v.erase(std::remove_if(v.begin(), v.end(),
                         [&](const Placed& o) { return o.x < p.x + p.w + 2 && p.x < o.x + o.w + 2 && o.y < p.y + p.h + 1 && p.y < o.y + o.h + 1; }),
          v.end());
  v.push_back(p);
}

namespace xd::sharp {
void SetPacks(const std::vector<std::filesystem::path>& packFolders) {
  sOwnOnly = std::getenv("XD_SHARP_TEXT_OWN") != nullptr;
  sLog = std::getenv("XD_SHARP_TEXT_LOG") ? std::atoi(std::getenv("XD_SHARP_TEXT_LOG")) : 0;
  eh::SharpFont font;
  std::string from, why;
  const char* off = std::getenv("XD_SHARP_TEXT");
  const bool disabled = off != nullptr && std::strcmp(off, "0") == 0;
  for (auto it = packFolders.rbegin(); !disabled && it != packFolders.rend(); ++it) {
    std::error_code ec;
    const std::filesystem::path f = *it / eh::kSharpTextFile;
    if (!std::filesystem::exists(f, ec)) continue;
    if (font.Load(f, &why)) {
      const auto u = f.u8string();
      from.assign(u.begin(), u.end());
      break;
    }
    std::fprintf(stderr, "[sharp text] %s: %s (skipped)\n", std::string(f.u8string().begin(), f.u8string().end()).c_str(), why.c_str());
  }
  std::lock_guard lk(sMutex);
  const bool want = !font.Empty();
  if (want) {
    std::fprintf(stderr, "[sharp text] on: %zu letters at %ux from %s\n", font.Count(), font.Scale(), from.c_str());
  } else if (sWanted) {
    std::fprintf(stderr, "[sharp text] off\n");
  } else if (disabled && !packFolders.empty()) {
    std::fprintf(stderr, "[sharp text] XD_SHARP_TEXT=0: off\n");
  }
  sFont = std::move(font);
  sWanted = want;
  PortXD_SharpTextOn = want ? 1 : 0;
  for (Sheet& s : sSheets) {
    if (s.registered) aurora::texture::set_live_source(s.data, {});
    s.registered = false;
    s.letters.clear();
    if (want) Register(s);
  }
  if (!want) sLastLock = nullptr;
}

}
