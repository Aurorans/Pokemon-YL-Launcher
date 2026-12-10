#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace engine::hdtex {

constexpr uint16_t kExtraCodeBase = 0xF700;

struct FontGlyph {
  int w = 0, h = 0, yofs = 0;
  std::vector<uint8_t> px;
};

struct ComposedFonts {
  std::vector<uint8_t> table;
  std::vector<std::pair<char32_t, uint16_t>> map;
  std::vector<std::string> notes;
};

const std::vector<char32_t>& ComposableChars();

ComposedFonts ComposeMissingLetters(const uint8_t* table, size_t size);
ComposedFonts ComposeMissingLetters(const std::vector<std::pair<const uint8_t*, size_t>>& tables);

size_t FontTableExtent(const uint8_t* table, size_t limit);

bool FontLetter(const uint8_t* table, size_t size, uint16_t fontId, char32_t c, FontGlyph& out);
bool ComposeLetter(const uint8_t* table, size_t size, uint16_t fontId, char32_t c, FontGlyph& out);
std::vector<uint16_t> FontIds(const uint8_t* table, size_t size);

}
