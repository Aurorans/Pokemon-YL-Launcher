#include "xd_deck_hidden_ability.h"

#include "data_mods.h"
#include "xd_hidden_ability.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string_view>

class DeckPokemon {
public:
  static DeckPokemon* getDeckPokemonObj(uint32_t index);
};

extern "C" {
void* GSresGetResource(uint32_t kind, uint32_t id);
void pokemon_SetFightTrainerPokemonDataId(void* pokemon, uint16_t id);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
}

namespace {
struct Deck {
  uint32_t resource;
  std::string_view table;
};
constexpr Deck kDecks[] = {
    {0, ""},
    {0x184B3400, "bingo_pokemon"},
    {0x184C3400, "colosseum_pokemon"},
    {0x184E3400, "hundred_pokemon"},
    {0x184F3400, "imasugu_pokemon"},
    {0x18503400, "story_pokemon"},
    {0x18513400, "virtual_pokemon"},
    {0x195F3400, "sample_pokemon"},
};
std::array<std::set<uint32_t>, std::size(kDecks)> sRows;
DeckPokemon* sActiveBase = nullptr;
uint8_t sActiveDeck = 0;
bool sHasFlags = false;
bool Trace() { static const bool on = std::getenv("XD_DECK_HIDDEN_LOG") != nullptr; return on; }
}

namespace xd::deckhidden {
void Load(const std::vector<engine::mods::DataChange>& changes) {
  sActiveDeck = 0;
  sActiveBase = nullptr;
  sHasFlags = false;
  for (auto& deck : sRows) deck.clear();
  for (const auto& change : changes) {
    if (!change.runtimeBool || change.field != "hiddenAbility" || change.after == 0) continue;
    for (uint8_t deck = 1; deck < std::size(kDecks); ++deck) {
      if (change.table == kDecks[deck].table) {
        sRows[deck].insert(change.entry);
        sHasFlags = true;
      }
    }
  }
}

void Registered(uint32_t kind, uint32_t id) {
  if (!sHasFlags) return;
  DeckPokemon* const base = DeckPokemon::getDeckPokemonObj(0);
  const auto* data = static_cast<const uint8_t*>(GSresGetResource(kind, id));
  if (Trace()) std::fprintf(stderr, "[deck hidden] register %x:%x, data %p, rows %p\n", kind, id,
                            static_cast<const void*>(data), static_cast<void*>(base));
  if (data == nullptr || std::memcmp(data, "DECK", 4) != 0 || base == nullptr) return;
  const uint32_t size = (uint32_t{data[4]} << 24) | (uint32_t{data[5]} << 16) | (uint32_t{data[6]} << 8) | data[7];
  const auto start = reinterpret_cast<uintptr_t>(data);
  const auto rows = reinterpret_cast<uintptr_t>(base);
  if (rows < start || rows - start >= size) return;
  sActiveBase = base;
  sActiveDeck = 0;
  for (uint8_t deck = 1; deck < std::size(kDecks); ++deck) {
    if (kDecks[deck].resource == id) {
      sActiveDeck = deck;
      break;
    }
  }
  if (Trace()) std::fprintf(stderr, "[deck hidden] selected deck %u with %zu flagged rows\n", unsigned{sActiveDeck}, sRows[sActiveDeck].size());
}
}

extern "C" void PortXD_SetDeckPokemonId(void* pokemon, uint16_t id) {
  pokemon_SetFightTrainerPokemonDataId(pokemon, id);
  if (!sHasFlags) return;
  const bool selected = sActiveDeck != 0 && sRows[sActiveDeck].count(id) != 0 &&
                        sActiveBase == DeckPokemon::getDeckPokemonObj(0);
  const bool give = selected && xd::hidden::Enabled() && xd::hidden::Give(pokemon, true);
  if (Trace()) {
    const uint16_t species = pokemonBiosGetPokemonDataId(pokemon);
    std::fprintf(stderr, "[deck hidden] deck %u row %u species %u: selected %d, enabled %d, hidden ability %d, marked %d\n",
                 unsigned{sActiveDeck}, unsigned{id}, unsigned{species}, selected, xd::hidden::Enabled(), xd::hidden::OfRow(species), give);
  }
}
