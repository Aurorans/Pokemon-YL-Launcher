#include "xd_gen7_learners.h"

#include "xd_gen7_learners_data.inc"

namespace xd::gen7 {
namespace {

int Nibble(char c) { return c <= '9' ? c - '0' : c - 'a' + 10; }

bool Bit(const char* hex, uint32_t move) {
  if (move == 0 || move > kLastMove) return false;
  const uint32_t at = (move - 1) / 8 * 2;
  const int byte = Nibble(hex[at]) * 16 + Nibble(hex[at + 1]);
  return ((byte >> ((move - 1) % 8)) & 1) != 0;
}

const Gen7AlolaRow* Alolan(uint32_t national) {
  for (const Gen7AlolaRow& r : kGen7Alola) {
    if (r.national == national) return &r;
  }
  return nullptr;
}

}

bool Learns(uint32_t national, uint32_t move, bool alolan) {
  if (national == 0 || national > kLastSpecies) return false;
  if (alolan) {
    if (const Gen7AlolaRow* a = Alolan(national)) return Bit(a->bits, move);
  }
  return Bit(kGen7Learners[national - 1], move);
}

bool HasAlolan(uint32_t national) { return Alolan(national) != nullptr; }

uint32_t LearnerCount(uint32_t move) {
  uint32_t n = 0;
  for (uint32_t s = 1; s <= kLastSpecies; s++) n += Learns(s, move) ? 1 : 0;
  return n;
}

}
