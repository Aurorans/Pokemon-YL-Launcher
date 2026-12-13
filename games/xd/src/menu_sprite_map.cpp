#include "menu_sprite_map.h"

#include <cstdlib>
#include <cstring>

namespace xd::menusprite {
namespace {

constexpr int kWindow = 32;

const uint8_t* Row(const uint8_t* t, size_t i) { return t + i * kRowBytes; }

bool SamePicture(const uint8_t* a, const uint8_t* b) {
  return std::memcmp(a, b, 4) == 0 && std::memcmp(a + 8, b + 8, 12) == 0;
}
bool SameSheet(const uint8_t* a, const uint8_t* b) {
  return std::memcmp(a, b, 4) == 0 && std::memcmp(a + 16, b + 16, 4) == 0;
}

}

Match MatchRows(const uint8_t* from, const uint8_t* to, size_t rows) {
  Match m;
  m.row.resize(rows);
  std::vector<int> shift(rows, 0);
  std::vector<bool> exact(rows, false);
  const auto inRange = [&](long j) { return j >= 0 && j < static_cast<long>(rows); };
  int prev = 0;
  for (size_t n = 0; n < rows; n++) {
    const uint8_t* a = Row(from, n);
    long found = -1;
    if (inRange(static_cast<long>(n) + prev) && SamePicture(a, Row(to, n + prev))) found = static_cast<long>(n) + prev;
    for (int d = 0; found < 0 && d <= kWindow; d++) {
      for (int s : {-d, d}) {
        const long j = static_cast<long>(n) + s;
        if (inRange(j) && SamePicture(a, Row(to, static_cast<size_t>(j)))) {
          found = j;
          break;
        }
      }
    }
    if (found >= 0) {
      exact[n] = true;
      shift[n] = static_cast<int>(found - static_cast<long>(n));
      prev = shift[n];
    }
  }
  for (size_t n = 0; n < rows; n++) {
    long target = static_cast<long>(n);
    if (exact[n]) {
      target += shift[n];
    } else {
      int near = 0;
      bool have = false;
      for (size_t d = 1; d < rows && !have; d++) {
        if (n >= d && exact[n - d]) { near = shift[n - d]; have = true; }
        else if (n + d < rows && exact[n + d]) { near = shift[n + d]; have = true; }
      }
      const long j = static_cast<long>(n) + near;
      if (have && near != 0 && inRange(j) && SameSheet(Row(from, n), Row(to, static_cast<size_t>(j)))) {
        target = j;
      } else if (!SameSheet(Row(from, n), Row(to, n))) {
        m.unmatched++;
      }
    }
    m.row[n] = static_cast<uint16_t>(target);
    if (target != static_cast<long>(n)) m.moved++;
  }
  return m;
}

}
