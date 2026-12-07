#ifndef XD_GEN7_LEARNERS_H
#define XD_GEN7_LEARNERS_H

#include <cstdint>

namespace xd::gen7 {

constexpr uint32_t kLastSpecies = 807;
constexpr uint32_t kLastMove = 728;

bool Learns(uint32_t national, uint32_t move, bool alolan = false);
bool HasAlolan(uint32_t national);
uint32_t LearnerCount(uint32_t move);

}

#endif
