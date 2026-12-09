#include "xd_forms.h"

#include <cstdint>
#include <cstdio>

extern "C" {
void menuPocket2ClosePokemonMenu(int32_t slot);
int32_t menuPocket2OpenPokemonMenu(uint32_t item, int use);
void menuPocket2GetTemochiPokemon(int32_t slot, void** pokemon, void** fightPokemon);
uint8_t pokemonIsDarkPokemon(void* pokemon);
uint8_t pokemonBiosGetTamagoFlag(void* pokemon);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
void pokemonBiosSetPokemonDataId(void* pokemon, uint16_t id);
void pokemonResetBasisStatus(void* pokemon);
char* pokemonBiosGetNicknamePtr(void* pokemon);
void msgctrlSetValue(int32_t id, uintptr_t value);
void menuPokemonUpdate(void);
uint8_t windowSearchID(int32_t id);
void winMsgOpen(int32_t a, uint32_t msg, int32_t b, int32_t c);
int32_t winMsgCheck(void);
void winMsgClose(int32_t a);
void GSthreadSwitch(void);
void menuOffScreenSetPriority(int32_t p);
uint8_t GSsndPlayNow(uint32_t id);
}

namespace {
constexpr uint32_t kTextChanged = (0x7D0u << 20) | 0xBF21;
constexpr uint32_t kMsgNoEffect = 0xC374;
constexpr uint32_t kMsgShadow = 0xC371;

void Say(uint32_t msg) {
  if (msg == kMsgShadow) GSsndPlayNow(0x13);
  if (windowSearchID(0x4C) == 0) {
    winMsgOpen(2, msg, 1, 0);
  } else {
    winMsgOpen(2, msg, 0, 0);
    do {
      menuOffScreenSetPriority(0);
      GSthreadSwitch();
    } while (winMsgCheck() != 0);
  }
  winMsgClose(1);
}

int32_t UseRevealGlass(uint16_t item, int* consume) {
  const int32_t slot = menuPocket2OpenPokemonMenu(item, 1);
  if (slot < 0) { menuPocket2ClosePokemonMenu(slot); return 1; }
  void* pokemon = nullptr; void* fp = nullptr;
  menuPocket2GetTemochiPokemon(slot, &pokemon, &fp);
  int32_t result = 1;
  const uint32_t row = pokemon != nullptr ? pokemonBiosGetPokemonDataId(pokemon) : 0;
  const uint32_t target = pokemon != nullptr && pokemonBiosGetTamagoFlag(pokemon) == 0 ? xd::forms::GlassTarget(row) : 0;
  if (target != 0 && pokemonIsDarkPokemon(pokemon) != 0) {
    Say(kMsgShadow);
  } else if (target == 0) {
    Say(kMsgNoEffect);
  } else {
    pokemonBiosSetPokemonDataId(pokemon, static_cast<uint16_t>(target));
    pokemonResetBasisStatus(pokemon);
    menuPokemonUpdate();
    std::fprintf(stderr, "[forms] Reveal Glass used: party slot %d, species row %u -> %u (%s Forme)\n", static_cast<int>(slot) + 1, row, target,
                 xd::forms::GlassBase(target) ? "Incarnate" : "Therian");
    msgctrlSetValue(0x32, reinterpret_cast<uintptr_t>(pokemonBiosGetNicknamePtr(pokemon)));
    Say(kTextChanged);
    *consume = 0;
    result = 0;
  }
  menuOffScreenSetPriority(0);
  menuPocket2ClosePokemonMenu(slot);
  return result;
}
}

namespace xd::forms {
int32_t (*GlassUse(uint32_t item))(uint16_t, int*) {
  if (item == 0 || item != GlassItem()) return nullptr;
  return UseRevealGlass;
}
}
