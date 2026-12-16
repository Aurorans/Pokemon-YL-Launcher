//Sleep-Turns Implementation

#include "xd_virtual_sleep.h"

#include <array>
#include <cstdint>
#include <unordered_map>

// Real C++-mangled getters in deckDataVirtualBios.cpp
uint8_t deckDataVirtualDB_GetAllyJoutai(uint16_t id, uint8_t index);
uint8_t deckDataVirtualDB_GetEnemyJoutai(uint16_t id, uint8_t index);

extern "C" {
void pokemonWriteJoutaiDataId(void* pokemon, uint16_t joutaiDataId);
void pokemonSetKaisuuJoutaiDataId(void* pokemon, uint16_t joutaiDataId, uint32_t value);
void pokemonSetNowKaisuuJoutaiDataId(void* pokemon, uint16_t joutaiDataId, uint32_t value);
}

namespace {

std::unordered_map<uint32_t, std::array<uint8_t, 12>> sTurns;

struct PendingSleep {
  bool active = false;
  uint16_t diskId = 0;
  uint8_t slot = 0;
  uint8_t status = 0;
};

PendingSleep sPending;

bool IsSleepTurnsField(const std::string& field) {
  static constexpr const char kName[] = "sleep.turns";
  static constexpr size_t kLen = sizeof(kName) - 1;
  return field == kName || (field.size() > kLen && field.compare(0, kLen, kName) == 0 && field[kLen] == '[');
}

}  // namespace

// C++ linkage matches fightActionFlow.cpp's `extern "C++"` declarations
uint8_t PortXD_VirtualAllyJoutai(uint16_t id, uint8_t index) {
  const uint8_t status = deckDataVirtualDB_GetAllyJoutai(id, index);
  sPending = {index < 6, id, index, status};
  return status;
}

uint8_t PortXD_VirtualEnemyJoutai(uint16_t id, uint8_t index) {
  const uint8_t status = deckDataVirtualDB_GetEnemyJoutai(id, index);
  sPending = {index < 6, id, static_cast<uint8_t>(index + 6), status};
  return status;
}

namespace xd::virtualsleep {

void Load(const std::vector<engine::mods::DataChange>& changes) {
  sTurns.clear();
  sPending = {};
  for (const auto& change : changes) {
    if (!change.runtimeOnly || change.table != "deckdata_virtual" || change.offset >= 12) continue;
    if (!IsSleepTurnsField(change.field)) continue;
    sTurns[change.entry][change.offset] = static_cast<uint8_t>(change.after);
  }
}

void Apply(void* pokemon) {
  if (!sPending.active) return;
  const PendingSleep p = sPending;
  sPending.active = false;
  if (pokemon == nullptr || p.status != 8 || p.slot >= 12) return;

  // Initializes condition = 8, conditionTurnNow = 0, and rolls XD's native random sleep turns
  pokemonWriteJoutaiDataId(pokemon, 8);

  const auto it = sTurns.find(p.diskId);
  if (it == sTurns.end()) return;
  const uint8_t turns = it->second[p.slot];
  if (turns == 0) return;

  // fightSeq.cpp reads conditionTurn as s8 and wakes when (now + 1) >= conditionTurn:
  // turns = N full turns asleep -> conditionTurn = N + 1 (clamped to s8 max 127)
  const uint32_t limit = turns >= 126 ? 127u : static_cast<uint32_t>(turns) + 1u;
  pokemonSetKaisuuJoutaiDataId(pokemon, 8, limit);
  pokemonSetNowKaisuuJoutaiDataId(pokemon, 8, 0);
}

}  // namespace xd::virtualsleep

//END