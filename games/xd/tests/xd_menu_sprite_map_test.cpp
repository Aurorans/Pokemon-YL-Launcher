#include "menu_sprite_map.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

using xd::menusprite::kRowBytes;

namespace {
int fails = 0;
void Check(bool ok, const char* what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) fails++;
}

void Put16(uint8_t* p, uint16_t v) { p[0] = static_cast<uint8_t>(v >> 8); p[1] = static_cast<uint8_t>(v); }
void Put32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = static_cast<uint8_t>(v >> (24 - 8 * i)); }

void MakeRow(uint8_t* r, uint32_t flags, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t tex) {
  std::memset(r, 0, kRowBytes);
  Put32(r, flags);
  for (int k = 0; k < 5; k++) {
    uint8_t* e = r + 8 + 12 * k;
    Put16(e, x); Put16(e + 2, y); Put16(e + 4, w); Put16(e + 6, h); Put32(e + 8, tex);
  }
}

void MadeUp() {
  const size_t n = 100;
  std::vector<uint8_t> us(n * kRowBytes), eu(n * kRowBytes);
  for (size_t i = 0; i < n; i++)
    MakeRow(&us[i * kRowBytes], 0x90000000u, static_cast<uint16_t>(i), 1, 17, 18, i >= 40 && i < 48 ? 0x1FFFu : 0x1000u + static_cast<uint32_t>(i / 10));
  size_t o = 0;
  for (size_t i = 0; i < n; i++) {
    if (i >= 40 && i < 48) continue;
    std::memcpy(&eu[o * kRowBytes], &us[i * kRowBytes], kRowBytes);
    o++;
  }
  for (; o < n; o++) MakeRow(&eu[o * kRowBytes], 0x90000000u, 500, 2, 121, 32, 0x2205u);
  MakeRow(&eu[20 * kRowBytes], 0x90000000u, 20, 1, 40, 30, 0x1002u);
  MakeRow(&eu[(70 - 8) * kRowBytes], 0x90000000u, 70, 4, 50, 22, 0x1007u);
  const auto m = xd::menusprite::MatchRows(us.data(), eu.data(), n);
  Check(m.row[0] == 0 && m.row[39] == 39, "rows before the cut keep their number");
  Check(m.row[20] == 20, "a row translated in place keeps its number");
  Check(m.row[48] == 40 && m.row[99] == 91, "rows after the cut move 8 rows up");
  Check(m.row[70] == 62, "a row translated where it moved to follows its neighbours");
  Check(m.row[43] == 43, "a row the other table took out keeps its number");
  Check(m.moved == 52, "52 rows moved");
  Check(m.unmatched == 8, "8 rows without a match (the ones taken out)");
  const auto same = xd::menusprite::MatchRows(us.data(), us.data(), n);
  Check(same.moved == 0 && same.unmatched == 0, "the same table: every row keeps its number");
}

bool ReadFile(const char* path, std::vector<uint8_t>& out) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;
  out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
  return true;
}

const uint8_t* DolAt(const std::vector<uint8_t>& dol, uint32_t addr, uint32_t size) {
  auto be = [&](size_t at) { return static_cast<uint32_t>(dol[at]) << 24 | dol[at + 1] << 16 | dol[at + 2] << 8 | dol[at + 3]; };
  if (dol.size() < 0x100) return nullptr;
  for (int s = 0; s < 18; s++) {
    const uint32_t off = be(s * 4), start = be(0x48 + s * 4), len = be(0x90 + s * 4);
    if (addr >= start && addr + size <= start + len && off + (addr - start) + size <= dol.size()) return dol.data() + off + (addr - start);
  }
  return nullptr;
}

void Real(const char* dolPath, const char* tablePath) {
  std::vector<uint8_t> dol, eu;
  if (!ReadFile(dolPath, dol) || !ReadFile(tablePath, eu)) {
    Check(false, "the two files can be read");
    return;
  }
  const uint32_t kSize = 0x11E98;
  const uint8_t* us = DolAt(dol, 0x803001A8u, kSize);
  if (us == nullptr || eu.size() != kSize) {
    Check(false, "a USA main.dol and a pack's _menu_sprite.bin");
    return;
  }
  const size_t rows = kSize / kRowBytes;
  const auto m = xd::menusprite::MatchRows(us, eu.data(), rows);
  std::printf("%zu rows: %zu moved, %zu without a match\n", rows, m.moved, m.unmatched);
  struct Want { uint16_t us, loaded; const char* what; };
  const bool european = std::memcmp(us, eu.data(), kSize) != 0;
  const Want want[] = {{0x3DF, 0x3D7, "0x3DF the message's end mark -> 0x3D7"}, {0x0BA, 0x0BA, "0xBA the A-button mark stays"},
                       {0x0B3, 0x0B3, "0xB3 the message window corner stays"},   {0x39A, 0x392, "0x39A Bingo arrow -> 0x392"},
                       {0x39D, 0x395, "0x39D Bingo arrow -> 0x395"},              {0x3F7, 0x3EF, "0x3F7 battle label -> 0x3EF"},
                       {0x3A1, 0x399, "0x3A1 PDA face -> 0x399"},                 {0x3A2, 0x39A, "0x3A2 PDA face -> 0x39A"}};
  for (const Want& w : want) {
    const uint16_t expect = european ? w.loaded : w.us;
    char line[160];
    std::snprintf(line, sizeof line, "%s (got 0x%X)", w.what, m.row[w.us]);
    Check(m.row[w.us] == expect, line);
  }
  size_t bad = 0;
  for (size_t i = 0; i < rows; i++) {
    const uint8_t* a = us + i * kRowBytes;
    const uint8_t* b = eu.data() + m.row[i] * kRowBytes;
    if (m.row[i] != i && (std::memcmp(a, b, 4) != 0 || std::memcmp(a + 16, b + 16, 4) != 0)) bad++;
  }
  Check(bad == 0, "every moved row lands on the same picture sheet");
}
}

int main(int argc, char** argv) {
  MadeUp();
  if (argc >= 3) Real(argv[1], argv[2]);
  std::printf("%s\n", fails == 0 ? "ALL OK" : "FAILED");
  return fails == 0 ? 0 : 1;
}
