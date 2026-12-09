#include "sharp_text.h"

#include "disc_textures.h"

#include <algorithm>
#include <cstring>
#include <fstream>

namespace engine::hdtex {
namespace {
uint16_t Be16(const uint8_t* p) { return static_cast<uint16_t>((p[0] << 8) | p[1]); }
uint32_t Be32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }
void PutLe(std::vector<uint8_t>& v, uint64_t x, int bytes) {
  for (int i = 0; i < bytes; i++) v.push_back(static_cast<uint8_t>(x >> (8 * i)));
}
uint64_t GetLe(const uint8_t* p, int bytes) {
  uint64_t x = 0;
  for (int i = 0; i < bytes; i++) x |= uint64_t(p[i]) << (8 * i);
  return x;
}
constexpr char kMagic[8] = {'S', 'H', 'A', 'R', 'P', 'T', 'X', '1'};
constexpr uint32_t kVersion = 1;
constexpr size_t kHeader = 8 + 4 * 4, kEntry = 8 + 2 + 2 + 4;
}

uint64_t GlyphKey(uint32_t w, uint32_t h, const uint8_t* packedRows) {
  const size_t n = static_cast<size_t>(GlyphRowBytes(w)) * h;
  std::vector<uint8_t> buf(packedRows, packedRows + n);
  buf.push_back(static_cast<uint8_t>(w));
  buf.push_back(static_cast<uint8_t>(w >> 8));
  buf.push_back(static_cast<uint8_t>(h));
  buf.push_back(static_cast<uint8_t>(h >> 8));
  return Xxh64(buf.data(), buf.size());
}

bool ForEachFontGlyph(const uint8_t* table, size_t size,
                      const std::function<void(uint16_t, uint32_t, uint32_t, int, const uint8_t*)>& each) {
  if (table == nullptr || size < 24) return false;
  size_t p = 0;
  bool any = false;
  for (int guard = 0; guard < 256 && p + 24 <= size; guard++) {
    const uint8_t* blk = table + p;
    if (Be16(blk) == 0xFFFF) break;
    const uint32_t next = Be32(blk + 4);
    const size_t info = p + 8;
    const uint16_t count = Be16(table + info);
    const uint32_t dataOff = Be32(table + info + 4);
    if (info + 16 + size_t(count) * 8 > size) return any;
    for (uint32_t i = 0; i < count; i++) {
      const uint8_t* e = table + info + 16 + i * 8;
      const uint16_t code = Be16(e);
      const uint32_t w = e[2], h = e[3];
      const uint32_t bits = Be32(e + 4);
      const size_t src = info + dataOff + (bits & 0xFFFFFF);
      int yofs = static_cast<int>(bits >> 24);
      if (yofs >= 128) yofs -= 256;
      if (w == 0 || h == 0 || src + size_t(GlyphRowBytes(w)) * h > size) continue;
      each(code, w, h, yofs, table + src);
      any = true;
    }
    if (next == 0) break;
    p += next;
  }
  return any;
}

bool WriteSharpText(const std::filesystem::path& file, uint32_t scale, const std::vector<SharpGlyph>& glyphs) {
  std::vector<const SharpGlyph*> sorted;
  for (const SharpGlyph& g : glyphs) sorted.push_back(&g);
  std::sort(sorted.begin(), sorted.end(), [](const SharpGlyph* a, const SharpGlyph* b) { return a->key < b->key; });
  std::vector<uint8_t> out(kMagic, kMagic + 8);
  PutLe(out, kVersion, 4);
  PutLe(out, scale, 4);
  PutLe(out, sorted.size(), 4);
  PutLe(out, 0, 4);
  uint64_t offset = 0;
  for (const SharpGlyph* g : sorted) {
    PutLe(out, g->key, 8);
    PutLe(out, g->w, 2);
    PutLe(out, g->h, 2);
    PutLe(out, offset, 4);
    offset += g->coverage.size();
  }
  for (const SharpGlyph* g : sorted) out.insert(out.end(), g->coverage.begin(), g->coverage.end());
  std::filesystem::path tmp = file;
  tmp += ".tmp";
  {
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
    if (!f) return false;
  }
  std::error_code ec;
  std::filesystem::rename(tmp, file, ec);
  if (ec) {
    std::filesystem::remove(tmp, ec);
    return false;
  }
  return true;
}

void SharpFont::Clear() {
  scale_ = 0;
  index_.clear();
  data_.clear();
}

bool SharpFont::Load(const std::filesystem::path& file, std::string* error) {
  Clear();
  auto fail = [&](const char* why) {
    if (error) *error = why;
    Clear();
    return false;
  };
  std::ifstream f(file, std::ios::binary);
  if (!f) return fail("not there");
  std::vector<uint8_t> all((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  if (all.size() < kHeader || std::memcmp(all.data(), kMagic, 8) != 0) return fail("not a sharp text file");
  if (GetLe(&all[8], 4) != kVersion) return fail("another version");
  const uint32_t scale = static_cast<uint32_t>(GetLe(&all[12], 4));
  const uint64_t count = GetLe(&all[16], 4);
  if (scale < 2 || scale > 8 || kHeader + count * kEntry > all.size()) return fail("damaged");
  const size_t dataStart = kHeader + count * kEntry;
  for (uint64_t i = 0; i < count; i++) {
    const uint8_t* e = &all[kHeader + i * kEntry];
    Entry en{static_cast<uint16_t>(GetLe(e + 8, 2)), static_cast<uint16_t>(GetLe(e + 10, 2)), static_cast<uint32_t>(GetLe(e + 12, 4))};
    const uint64_t bytes = uint64_t(en.w) * scale * en.h * scale;
    if (dataStart + uint64_t(en.offset) + bytes > all.size()) return fail("damaged");
    index_[GetLe(e, 8)] = en;
  }
  scale_ = scale;
  data_.assign(all.begin() + static_cast<std::ptrdiff_t>(dataStart), all.end());
  return true;
}

const uint8_t* SharpFont::Find(uint64_t key, uint32_t w, uint32_t h) const {
  const auto it = index_.find(key);
  if (it == index_.end() || it->second.w != w || it->second.h != h) return nullptr;
  return data_.data() + it->second.offset;
}

}
