#ifndef XD_CRITICAL_CAPTURE_MATH_H
#define XD_CRITICAL_CAPTURE_MATH_H

#include <cmath>
#include <cstdint>

namespace xd::catching {

inline int MultiplierQuarters(int caughtSpecies) {
  return caughtSpecies > 600 ? 10 : caughtSpecies > 450 ? 8 : caughtSpecies > 300 ? 6 : caughtSpecies > 150 ? 4 : caughtSpecies > 30 ? 2 : 0;
}

inline uint32_t CriticalChance(uint32_t value, int caughtSpecies) {
  const uint32_t x = value < 255u ? value : 255u;
  return x * static_cast<uint32_t>(MultiplierQuarters(caughtSpecies)) / 24u;
}

inline uint32_t CriticalRoll(uint32_t rand16) { return (rand16 & 0xFFFFu) >> 8; }

inline uint32_t GameThreshold(uint32_t value) {
  const uint32_t root = static_cast<uint32_t>(std::sqrt(static_cast<double>(0xFF0000u / value)));
  return 0xFFFF0u / static_cast<uint32_t>(std::sqrt(static_cast<double>(root)));
}

inline uint32_t ValueFromQuotient(double quotient) {
  if (!(quotient >= 1.0) || quotient > 16711680.0) return 0;
  const uint32_t q = static_cast<uint32_t>(quotient);
  if (static_cast<double>(q) != quotient) return 0;
  const uint32_t v = 0xFF0000u / q;
  return (v >= 1 && v < 255 && 0xFF0000u / v == q) ? v : 0;
}

}

#endif
