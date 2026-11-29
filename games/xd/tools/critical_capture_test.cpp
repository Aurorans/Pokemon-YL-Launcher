#include "critical_capture_math.h"

#include <cmath>
#include <cstdint>
#include <cstdio>

namespace {
uint32_t gSeed = 1;
uint32_t Rand() {
  gSeed = gSeed * 214013u + 2531011u;
  return gSeed >> 16;
}
int gFail = 0;
void Check(bool ok, const char* what) {
  if (!ok) {
    std::printf("FAILED: %s\n", what);
    gFail++;
  }
}
}

int main() {
  using namespace xd::catching;
  const int counts[] = {0, 30, 31, 150, 151, 300, 301, 450, 451, 600, 601, 1000};
  const int quarters[] = {0, 0, 2, 2, 4, 4, 6, 6, 8, 8, 10, 10};
  for (int i = 0; i < 12; i++) Check(MultiplierQuarters(counts[i]) == quarters[i], "multiplier band");
  Check(CriticalChance(100, 601) == 41, "CC 100 x 2.5");
  Check(CriticalChance(255, 601) == 106, "CC 255 x 2.5");
  Check(CriticalChance(400, 601) == 106, "CC capped at X 255");
  Check(CriticalChance(200, 31) == 16, "CC 200 x 0.5");
  Check(CriticalChance(254, 151) == 42, "CC 254 x 1");
  Check(CriticalChance(254, 30) == 0, "CC 0 at 30 caught");
  for (uint32_t v = 1; v < 255; v++) Check(ValueFromQuotient(static_cast<double>(0xFF0000u / v)) == v, "value from quotient");
  Check(ValueFromQuotient(0.0) == 0 && ValueFromQuotient(1.5) == 0, "not a quotient");

  const int kThrows = 400000;
  const uint32_t values[] = {3, 30, 45, 100, 200, 254};
  const int bandCounts[] = {0, 100, 200, 400, 500, 700};
  std::printf("Critical captures, Gen 5 / 6 / 7 rule sets (the same rule in all three). %d simulated throws per row.\n", kThrows);
  std::printf("%7s %6s %4s %8s | %9s %9s | %9s %9s\n", "caught", "value", "P", "CC/256", "crit exp", "crit got", "catch exp", "catch got");
  for (int count : bandCounts) {
    for (uint32_t value : values) {
      const uint32_t cc = CriticalChance(value, count);
      const uint32_t y = GameThreshold(value);
      const double py = y / 65536.0, pc = cc / 256.0;
      const double expCatch = pc * py + (1.0 - pc) * py * py * py * py;
      int crits = 0, caught = 0;
      gSeed = 0x12345u + value * 7919u + static_cast<uint32_t>(count);
      for (int n = 0; n < kThrows; n++) {
        bool critical = false;
        if (cc > 0) critical = CriticalRoll(Rand()) < cc;
        bool got;
        if (critical) {
          crits++;
          got = (Rand() & 0xFFFFu) < y;
        } else {
          int shakes = 0;
          for (; shakes < 4; shakes++) {
            if (static_cast<uint16_t>(Rand()) >= y) break;
          }
          got = shakes == 4;
        }
        caught += got ? 1 : 0;
      }
      const double gotCrit = static_cast<double>(crits) / kThrows, gotCatch = static_cast<double>(caught) / kThrows;
      const double sdCrit = std::sqrt(pc * (1 - pc) / kThrows) + 1e-9, sdCatch = std::sqrt(expCatch * (1 - expCatch) / kThrows) + 1e-9;
      const bool ok = std::fabs(gotCrit - pc) <= 5 * sdCrit && std::fabs(gotCatch - expCatch) <= 5 * sdCatch;
      std::printf("%7d %6u %4.1f %8u | %8.4f%% %8.4f%% | %8.4f%% %8.4f%% %s\n", count, value, MultiplierQuarters(count) / 4.0, cc, 100 * pc, 100 * gotCrit,
                  100 * expCatch, 100 * gotCatch, ok ? "ok" : "OUT OF RANGE");
      Check(ok, "statistics row");
      if (cc == 0) Check(crits == 0, "no critical at P 0");
    }
  }
  std::printf("\nWithout critical captures (XD original / Gen 4 rule sets): catch chance = (Y/65536)^4, e.g. value 45 -> %.4f%%\n",
              100 * std::pow(GameThreshold(45) / 65536.0, 4));
  std::printf(gFail == 0 ? "ALL OK\n" : "%d FAILED\n", gFail);
  return gFail == 0 ? 0 : 1;
}
