





#include <font_compose.h>
#include <hd_textures.h>
#include <sharp_text.h>

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace eh = engine::hdtex;

static int sFailed = 0;
#define CHECK(c)                                                         \
  do {                                                                   \
    if (!(c)) {                                                          \
      std::fprintf(stderr, "FAILED line %d: %s\n", __LINE__, #c);        \
      sFailed++;                                                         \
    }                                                                    \
  } while (0)


struct Art {
  uint16_t code;
  int yofs;
  std::vector<std::string> rows;
};
static std::vector<uint8_t> MakeFont(const std::vector<Art>& arts, uint16_t id = 0) {
  std::vector<uint8_t> t;
  auto p16 = [&](uint16_t x) { t.push_back(uint8_t(x >> 8)), t.push_back(uint8_t(x)); };
  auto p32 = [&](uint32_t x) { for (int i = 0; i < 4; i++) t.push_back(uint8_t(x >> (24 - 8 * i))); };
  p16(id), t.push_back(12), t.push_back(16), p32(0);
  const uint32_t count = uint32_t(arts.size());
  p16(uint16_t(count)), p16(0), p32(16 + count * 8), p32(0), p32(0);
  std::vector<uint8_t> px;
  for (const Art& a : arts) {
    const int w = int(a.rows[0].size()), h = int(a.rows.size());
    p16(a.code), t.push_back(uint8_t(w)), t.push_back(uint8_t(h)), p32(uint32_t(uint8_t(int8_t(a.yofs))) << 24 | uint32_t(px.size()));
    for (const std::string& r : a.rows)
      for (int x = 0; x < w; x += 2) {
        auto v = [&](int i) -> uint8_t { return i < w ? (r[i] == '#' ? 15 : r[i] == '+' ? 8 : 0) : 0; };
        px.push_back(uint8_t(v(x) << 4 | v(x + 1)));
      }
  }
  t.insert(t.end(), px.begin(), px.end());
  return t;
}

static int Ink(const eh::FontGlyph& g) {
  int n = 0;
  for (uint8_t v : g.px) n += v != 0;
  return n;
}

static void MadeUp() {

  const std::vector<Art> arts = {
      {'\'', 2, {".##.", ".##.", ".#..", "...."}},
      {',', 10, {".##.", ".##.", "..#.", ".#.."}},
      {'-', 7, {"......", ".####.", "......"}},
      {'.', 10, {".##.", ".##."}},
      {':', 5, {".##.", ".##.", "....", "....", "....", ".##.", ".##."}},
      {'n', 5, {"#.##..", "##..#.", "#...#.", "#...#.", "#...#.", "#...#.", "#...#."}},
      {'x', 5, {"#...#.", ".#.#..", "..#...", "..#...", ".#.#..", "#...#.", "......"}},
  };
  const std::vector<uint8_t> font = MakeFont(arts);
  CHECK(eh::FontTableExtent(font.data(), font.size()) == font.size());
  CHECK(eh::FontTableExtent(font.data(), 10) == 0);

  eh::FontGlyph semi;
  CHECK(eh::ComposeLetter(font.data(), font.size(), 0, U';', semi));

  CHECK(semi.yofs == 5 && semi.h == 9);
  CHECK(Ink(semi) == 4 + 6);
  CHECK(semi.w == 4);

  eh::FontGlyph quote;
  CHECK(eh::ComposeLetter(font.data(), font.size(), 0, U'"', quote));
  CHECK(Ink(quote) == 2 * 5);
  CHECK(quote.w == 4 + 2 + 2);

  eh::FontGlyph mid;
  CHECK(eh::ComposeLetter(font.data(), font.size(), 0, U'\u00B7', mid));
  CHECK(mid.h == 2 && mid.yofs == 8 - 1);

  eh::FontGlyph dash;
  CHECK(eh::ComposeLetter(font.data(), font.size(), 0, U'\u2013', dash));
  CHECK(Ink(dash) == 5);


  {
    const std::vector<uint8_t> hfont = MakeFont({{'H', 3, {"#...#", "#...#", "#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#", "#...#", "#...#", "#...#"}}});
    eh::FontGlyph heart, full, empty, dot, noH;
    CHECK(eh::ComposeLetter(hfont.data(), hfont.size(), 0, U'\u2665', heart));
    CHECK(eh::ComposeLetter(hfont.data(), hfont.size(), 0, U'\u2605', full));
    CHECK(eh::ComposeLetter(hfont.data(), hfont.size(), 0, U'\u2606', empty));
    CHECK(eh::ComposeLetter(hfont.data(), hfont.size(), 0, U'\u25CF', dot));
    CHECK(Ink(heart) > 12 && Ink(full) > 12 && Ink(dot) > 4);
    CHECK(Ink(empty) > 4 && Ink(empty) < Ink(full));
    CHECK(heart.h <= 12 && heart.yofs >= 3 && heart.yofs + heart.h <= 15);
    CHECK(!eh::ComposeLetter(font.data(), font.size(), 0, U'\u2665', noH));
  }

  eh::FontGlyph none;
  CHECK(!eh::ComposeLetter(font.data(), font.size(), 0, U'\u00E9', none));
  CHECK(!eh::ComposeLetter(font.data(), font.size(), 7, U';', none));

  const eh::ComposedFonts made = eh::ComposeMissingLetters(font.data(), font.size());
  CHECK(!made.table.empty());
  bool hasSemi = false;
  for (const auto& m : made.map) {
    if (m.first == U';') hasSemi = m.second == eh::kExtraCodeBase;
    CHECK(m.second >= eh::kExtraCodeBase);
  }
  CHECK(hasSemi);

  std::vector<uint16_t> codes;
  CHECK(eh::ForEachFontGlyph(made.table.data(), made.table.size(), [&](uint16_t c, uint32_t, uint32_t, int, const uint8_t*) { codes.push_back(c); }));
  CHECK(!codes.empty() && std::is_sorted(codes.begin(), codes.end()));
  eh::FontGlyph back;
  CHECK(eh::FontLetter(made.table.data(), made.table.size(), 0, eh::kExtraCodeBase, back));
  CHECK(back.w == semi.w && back.h == semi.h && back.yofs == semi.yofs && back.px == semi.px);
  CHECK(eh::FontTableExtent(made.table.data(), made.table.size()) > 0);


  const std::vector<uint8_t> more = MakeFont({{';', 5, {".##.", "....", ".##.", "..#."}}});
  const eh::ComposedFonts both = eh::ComposeMissingLetters({{font.data(), font.size()}, {more.data(), more.size()}});
  bool semiAgain = false;
  for (const auto& m : both.map) semiAgain = semiAgain || m.first == U';';
  CHECK(!semiAgain && !both.map.empty());


  const eh::ComposedFonts nothing = eh::ComposeMissingLetters(nullptr, 0);
  CHECK(nothing.table.empty() && nothing.map.empty());
}


static std::string Utf8(char32_t c) {
  std::string s;
  if (c < 0x80) s += char(c);
  else if (c < 0x800) s += char(0xC0 | (c >> 6)), s += char(0x80 | (c & 0x3F));
  else s += char(0xE0 | (c >> 12)), s += char(0x80 | ((c >> 6) & 0x3F)), s += char(0x80 | (c & 0x3F));
  return s;
}

static int Real(const char* tablePath, const char* outPng) {
  std::ifstream in(tablePath, std::ios::binary);
  const std::vector<uint8_t> t((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  if (t.empty()) {
    std::fprintf(stderr, "cannot read %s\n", tablePath);
    return 2;
  }

  constexpr int kS = 3, kCell = 26;
  const std::vector<uint16_t> ids = eh::FontIds(t.data(), t.size());
  const std::vector<char32_t>& chars = eh::ComposableChars();
  const int cols = int(chars.size()), W = cols * kCell * kS, bandH = 2 * kCell * kS + 8;
  const int H = int(ids.size()) * bandH;
  std::vector<uint8_t> rgba(size_t(W) * H * 4, 0);
  for (size_t i = 3; i < rgba.size(); i += 4) rgba[i] = 255;
  auto draw = [&](const eh::FontGlyph& g, int ox, int oy, uint8_t r, uint8_t gg, uint8_t b) {

    for (int x = 0; x < g.w * kS; x++)
      for (int y : {oy, oy + 24 * kS - 1})
        if (ox + x < W && y < H) { uint8_t* p = &rgba[(size_t(y) * W + ox + x) * 4]; p[0] = p[1] = p[2] = 60; }
    for (int y = 0; y < g.h; y++)
      for (int x = 0; x < g.w; x++) {
        const uint8_t v = g.px[size_t(y) * g.w + x];
        for (int sy = 0; sy < kS; sy++)
          for (int sx = 0; sx < kS; sx++) {
            const int X = ox + x * kS + sx, Y = oy + (g.yofs + y + 3) * kS + sy;
            if (X < 0 || Y < 0 || X >= W || Y >= H || v == 0) continue;
            uint8_t* p = &rgba[(size_t(Y) * W + X) * 4];
            p[0] = uint8_t(r * v / 15), p[1] = uint8_t(gg * v / 15), p[2] = uint8_t(b * v / 15);
          }
      }
  };
  for (size_t fi = 0; fi < ids.size(); fi++) {
    std::printf("font %u\n", unsigned(ids[fi]));
    double sumScore = 0;
    int compared = 0;
    for (int ci = 0; ci < cols; ci++) {
      const char32_t c = chars[size_t(ci)];
      eh::FontGlyph real, made;
      const bool hasReal = eh::FontLetter(t.data(), t.size(), ids[fi], c, real);
      const bool hasMade = eh::ComposeLetter(t.data(), t.size(), ids[fi], c, made);
      const int ox = ci * kCell * kS, oy = int(fi) * bandH;
      if (hasReal) draw(real, ox, oy, 255, 255, 255);
      if (hasMade) draw(made, ox, oy + kCell * kS, 255, 220, 120);
      if (hasReal && hasMade) {

        long diff = 0, sum = 0;
        const int y0 = std::min(real.yofs, made.yofs), y1 = std::max(real.yofs + real.h, made.yofs + made.h);
        const int w = std::max(real.w, made.w);
        auto at = [](const eh::FontGlyph& g, int x, int y) -> int {
          const int r = y - g.yofs;
          return (x < g.w && r >= 0 && r < g.h) ? g.px[size_t(r) * g.w + x] : 0;
        };
        for (int y = y0; y < y1; y++)
          for (int x = 0; x < w; x++) diff += std::abs(at(real, x, y) - at(made, x, y)), sum += at(real, x, y);
        const double score = sum ? double(diff) / double(sum) : 0;
        sumScore += score, compared++;
        std::printf("  %s real %dx%d@%d made %dx%d@%d  diff %.2f\n", Utf8(c).c_str(), real.w, real.h, real.yofs, made.w, made.h, made.yofs, score);
      } else if (hasMade) {
        std::printf("  %s made %dx%d@%d (the font has none)\n", Utf8(c).c_str(), made.w, made.h, made.yofs);
      } else {
        std::printf("  %s %s\n", Utf8(c).c_str(), hasReal ? "real only (no rule result)" : "neither");
      }
    }
    if (compared) std::printf("  mean diff over %d letters: %.3f\n", compared, sumScore / compared);
  }
  const eh::ComposedFonts made = eh::ComposeMissingLetters(t.data(), t.size());
  for (const std::string& n : made.notes) std::printf("%s\n", n.c_str());
  std::printf("block list %zu bytes, %zu characters mapped\n", made.table.size(), made.map.size());
  if (outPng && !eh::WritePngRgba(outPng, uint32_t(W), uint32_t(H), rgba.data())) {
    std::fprintf(stderr, "cannot write %s\n", outPng);
    return 2;
  }
  return 0;
}

int main(int argc, char** argv) {
  MadeUp();
  if (argc >= 2) {
    const int r = Real(argv[1], argc >= 3 ? argv[2] : nullptr);
    if (r != 0) return r;
  }
  if (sFailed) {
    std::fprintf(stderr, "%d FAILED\n", sFailed);
    return 1;
  }
  std::printf("font_compose_test: ok\n");
  return 0;
}
