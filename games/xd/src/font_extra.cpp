#include "xd_font_extra.h"

#include <font_compose.h>
#include <sdk_port.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

extern "C" void* GSmsgFontOpen(void* font);

namespace xd::fontx {
namespace {
std::map<uint32_t, uint16_t> sMap;
bool sOpened = false;
}

uint16_t GameChar(uint32_t c) {
  if (c >= 0x80 || c == ';' || c == '"') {
    const auto it = sMap.find(c);
    if (it != sMap.end()) return it->second;
  }
  return static_cast<uint16_t>(c);
}

bool Has(uint32_t c) { return sMap.count(c) != 0; }

}

namespace {
std::vector<std::pair<const uint8_t*, size_t>> sTables;
}
extern "C" void PortXD_FontExtraNote(const void* fontTable) {
  if (fontTable == nullptr || xd::fontx::sOpened) return;
  const uint8_t* t = static_cast<const uint8_t*>(fontTable);
  if (const size_t size = engine::hdtex::FontTableExtent(t, size_t(1) << 22)) sTables.push_back({t, size});
}

extern "C" void PortXD_FontExtraOpen(void) {
  using namespace xd::fontx;
  if (sOpened || sTables.empty()) return;
  sOpened = true;
  if (const char* e = std::getenv("XD_FONT_EXTRA"); e != nullptr && std::strcmp(e, "0") == 0) {
    std::fprintf(stderr, "[font extra] off (XD_FONT_EXTRA=0)\n");
    return;
  }
  const engine::hdtex::ComposedFonts made = engine::hdtex::ComposeMissingLetters(sTables);
  if (made.table.empty()) {
    std::fprintf(stderr, "[font extra] the fonts lack nothing the port knows how to make\n");
    return;
  }
  void* block = PortMem_LowAlloc(made.table.size(), 32);
  if (block == nullptr) {
    std::fprintf(stderr, "[font extra] problem: no low memory for %zu bytes: port texts keep boxes for missing letters\n", made.table.size());
    return;
  }
  std::memcpy(block, made.table.data(), made.table.size());
  GSmsgFontOpen(block);
  std::string chars;
  for (const auto& m : made.map) {
    sMap[m.first] = m.second;
    const char32_t c = m.first;
    if (c < 0x80) chars += char(c);
    else if (c < 0x800) chars += char(0xC0 | (c >> 6)), chars += char(0x80 | (c & 0x3F));
    else chars += char(0xE0 | (c >> 12)), chars += char(0x80 | ((c >> 6) & 0x3F)), chars += char(0x80 | (c & 0x3F));
  }
  std::fprintf(stderr, "[font extra] %zu letters for the port's texts (%s), %zu bytes\n", made.map.size(), chars.c_str(), made.table.size());
  for (const std::string& n : made.notes) std::fprintf(stderr, "[font extra]   %s\n", n.c_str());
}
