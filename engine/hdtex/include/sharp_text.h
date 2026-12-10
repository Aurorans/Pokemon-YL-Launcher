#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace engine::hdtex {

constexpr const char* kSharpTextFile = "sharp_text.bin";

inline uint32_t GlyphRowBytes(uint32_t w) { return (w + 1) / 2; }

uint64_t GlyphKey(uint32_t w, uint32_t h, const uint8_t* packedRows);

bool ForEachFontGlyph(const uint8_t* table, size_t size,
                      const std::function<void(uint16_t code, uint32_t w, uint32_t h, int yofs, const uint8_t* packedRows)>& each);

struct SharpGlyph {
  uint64_t key = 0;
  uint16_t w = 0, h = 0;
  std::vector<uint8_t> coverage;
};

bool WriteSharpText(const std::filesystem::path& file, uint32_t scale, const std::vector<SharpGlyph>& glyphs);

class SharpFont {
 public:
  bool Load(const std::filesystem::path& file, std::string* error = nullptr);
  void Clear();
  bool Empty() const { return index_.empty(); }
  uint32_t Scale() const { return scale_; }
  size_t Count() const { return index_.size(); }
  const uint8_t* Find(uint64_t key, uint32_t w, uint32_t h) const;

 private:
  struct Entry {
    uint16_t w, h;
    uint32_t offset;
  };
  uint32_t scale_ = 0;
  std::unordered_map<uint64_t, Entry> index_;
  std::vector<uint8_t> data_;
};

}
