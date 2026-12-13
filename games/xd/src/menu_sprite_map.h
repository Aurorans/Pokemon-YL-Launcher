#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace xd::menusprite {

constexpr size_t kRowBytes = 0x48;

struct Match {
  std::vector<uint16_t> row;
  size_t moved = 0;
  size_t unmatched = 0;
};

Match MatchRows(const uint8_t* from, const uint8_t* to, size_t rows);

}
