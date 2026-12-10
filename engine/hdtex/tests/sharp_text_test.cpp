
#include <sharp_text.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

namespace eh = engine::hdtex;
namespace fs = std::filesystem;

static int sFailed = 0;
#define CHECK(c)                                                         \
  do {                                                                   \
    if (!(c)) {                                                          \
      std::fprintf(stderr, "FAILED line %d: %s\n", __LINE__, #c);        \
      sFailed++;                                                         \
    }                                                                    \
  } while (0)

static void Be16(std::vector<uint8_t>& v, size_t at, uint16_t x) { v[at] = uint8_t(x >> 8); v[at + 1] = uint8_t(x); }
static void Be32(std::vector<uint8_t>& v, size_t at, uint32_t x) {
  for (int i = 0; i < 4; i++) v[at + i] = uint8_t(x >> (24 - 8 * i));
}


static std::vector<uint8_t> MakeFont() {
  std::vector<uint8_t> t(8 + 16 + 2 * 8 + 64 + 8, 0);
  Be16(t, 0, 0); t[2] = 8; t[3] = 8; Be32(t, 4, 0);
  const size_t info = 8;
  Be16(t, info, 2); Be32(t, info + 4, 16 + 2 * 8);

  Be16(t, info + 16, 'A'); t[info + 18] = 3; t[info + 19] = 2; Be32(t, info + 20, (0xFFu << 24) | 0);
  Be16(t, info + 24, 'B'); t[info + 26] = 4; t[info + 27] = 3; Be32(t, info + 28, (2u << 24) | 4);
  const size_t data = info + 16 + 2 * 8;
  const uint8_t a[4] = {0xF0, 0x80, 0x0F, 0x00};
  const uint8_t b[6] = {0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC};
  std::memcpy(&t[data], a, 4);
  std::memcpy(&t[data + 4], b, 6);
  Be16(t, t.size() - 8, 0xFFFF);
  return t;
}

int main() {
  const std::vector<uint8_t> font = MakeFont();
  struct Seen { uint16_t code; uint32_t w, h; int yofs; uint64_t key; };
  std::vector<Seen> seen;
  CHECK(eh::ForEachFontGlyph(font.data(), font.size(), [&](uint16_t c, uint32_t w, uint32_t h, int y, const uint8_t* rows) {
    seen.push_back({c, w, h, y, eh::GlyphKey(w, h, rows)});
  }));
  CHECK(seen.size() == 2);
  if (seen.size() == 2) {
    CHECK(seen[0].code == 'A' && seen[0].w == 3 && seen[0].h == 2 && seen[0].yofs == -1);
    CHECK(seen[1].code == 'B' && seen[1].w == 4 && seen[1].h == 3 && seen[1].yofs == 2);
    CHECK(seen[0].key != seen[1].key);
    const uint8_t a[4] = {0xF0, 0x80, 0x0F, 0x00};
    CHECK(eh::GlyphKey(3, 2, a) == seen[0].key);
    CHECK(eh::GlyphKey(4, 2, a) != seen[0].key);
  }
  CHECK(!eh::ForEachFontGlyph(font.data(), 10, [](uint16_t, uint32_t, uint32_t, int, const uint8_t*) {}));


  const fs::path dir = fs::temp_directory_path() / "sharp_text_test";
  fs::create_directories(dir);
  const fs::path file = dir / eh::kSharpTextFile;
  std::vector<eh::SharpGlyph> glyphs(2);
  glyphs[0].key = seen.size() == 2 ? seen[1].key : 2; glyphs[0].w = 4; glyphs[0].h = 3;
  glyphs[0].coverage.assign(4 * 2 * 3 * 2, 7);
  glyphs[1].key = seen.size() == 2 ? seen[0].key : 1; glyphs[1].w = 3; glyphs[1].h = 2;
  for (int i = 0; i < 3 * 2 * 2 * 2; i++) glyphs[1].coverage.push_back(uint8_t(i));
  CHECK(eh::WriteSharpText(file, 2, glyphs));
  eh::SharpFont f;
  std::string why;
  CHECK(f.Load(file, &why));
  CHECK(f.Scale() == 2 && f.Count() == 2);
  const uint8_t* g = f.Find(glyphs[1].key, 3, 2);
  CHECK(g != nullptr && g[0] == 0 && g[23] == 23);
  CHECK(f.Find(glyphs[1].key, 4, 2) == nullptr);
  CHECK(f.Find(12345, 3, 2) == nullptr);
  const uint8_t* g2 = f.Find(glyphs[0].key, 4, 3);
  CHECK(g2 != nullptr && g2[0] == 7);

  {
    std::ifstream in(file, std::ios::binary);
    std::vector<char> all((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out.write(all.data(), static_cast<std::streamsize>(all.size() - 5));
  }
  CHECK(!f.Load(file, &why) && f.Empty());
  fs::remove_all(dir);
  std::printf("%s\n", sFailed ? "sharp_text_test: FAILED" : "sharp_text_test: ok");
  return sFailed ? 1 : 0;
}
