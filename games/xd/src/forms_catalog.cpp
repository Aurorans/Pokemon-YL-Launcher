#include "xd_forms.h"
#include "xd_real_windows.h"

#include <i18n.h>

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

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
uint16_t pokemon_GetPokemonWazaDataId(void* pokemon, uint32_t slot);
void pokemon_SetPokemonWazaDataId(void* pokemon, uint32_t slot, uint16_t waza);
uint8_t pokemon_GetPokemonWazaPp(void* pokemon, uint32_t slot);
void pokemon_SetPokemonWazaPp(void* pokemon, uint32_t slot, uint8_t pp);
uint8_t pokemon_GetPokemonWazaPpCount(void* pokemon, uint32_t slot);
void pokemon_SetPokemonWazaPpCount(void* pokemon, uint32_t slot, uint8_t count);
uint8_t pokemonWazaGetMaxPP(void* pokemon, uint16_t slot);
void* wazaDataBiosGetPtr(uint16_t id);
uint32_t wazaDataBiosGetName(void* data);
uint16_t* GSmsgGetGSchar(uint32_t key);
}

namespace {
using engine::i18n::Tr;

constexpr uint32_t kTextChanged = (0x7D0u << 20) | 0xBF21;
constexpr uint32_t kMsgNoEffect = 0xC374;
constexpr uint32_t kMsgShadow = 0xC371;

constexpr uint16_t kSignature[6] = {0, 315, 56, 59, 423, 457};
constexpr uint16_t kThunderShock = 84;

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

std::string GameText(uint32_t key) {
  const uint16_t* t = key != 0 ? GSmsgGetGSchar(key) : nullptr;
  std::string out;
  for (int n = 0; t != nullptr && n < 40; n++) {
    const uint16_t c = t[n];
    if (c == 0 || c == 0xFFFF) break;
    if (c < 0x80) {
      out += static_cast<char>(c);
    } else if (c < 0x800) {
      out += static_cast<char>(0xC0 | c >> 6);
      out += static_cast<char>(0x80 | (c & 0x3F));
    } else {
      out += static_cast<char>(0xE0 | c >> 12);
      out += static_cast<char>(0x80 | (c >> 6 & 0x3F));
      out += static_cast<char>(0x80 | (c & 0x3F));
    }
  }
  return out;
}
std::string MoveName(uint16_t move) { return GameText(wazaDataBiosGetName(wazaDataBiosGetPtr(move))); }

struct Slot { uint16_t id = 0; uint8_t pp = 0; uint8_t ups = 0; };

void ChangeMoves(void* pokemon, int from, int to) {
  Slot s[4];
  for (uint32_t i = 0; i < 4; i++) {
    s[i].id = pokemon_GetPokemonWazaDataId(pokemon, i);
    s[i].pp = pokemon_GetPokemonWazaPp(pokemon, i);
    s[i].ups = pokemon_GetPokemonWazaPpCount(pokemon, i);
  }
  const uint16_t oldSig = kSignature[from], newSig = kSignature[to];
  int oldAt = -1, newAt = -1;
  for (int i = 0; i < 4; i++) {
    if (oldSig != 0 && s[i].id == oldSig) oldAt = i;
    if (newSig != 0 && s[i].id == newSig) newAt = i;
  }
  const Slot fresh{newSig, 0, 0};
  bool freshAt[4] = {false, false, false, false};
  if (newSig != 0 && newAt < 0) {
    int put = oldAt;
    for (int i = 0; put < 0 && i < 4; i++) if (s[i].id == 0) put = i;
    if (put < 0) {
      std::vector<std::string> rows;
      for (int i = 0; i < 4; i++) rows.push_back(MoveName(s[i].id));
      rows.push_back(Tr("No move"));
      const int pick = xd::realwin::Choose(xd::realwin::Win::Menu, Tr("Which move should it forget for the new one?"), rows, 0, true);
      if (pick >= 0 && pick < 4) put = pick;
    }
    if (put >= 0) { s[put] = fresh; freshAt[put] = true; oldAt = oldAt == put ? -1 : oldAt; }
  }
  if (oldAt >= 0) s[oldAt] = Slot{};
  Slot out[4];
  bool outFresh[4] = {false, false, false, false};
  int n = 0;
  for (int i = 0; i < 4; i++) if (s[i].id != 0) { out[n] = s[i]; outFresh[n] = freshAt[i]; n++; }
  if (n == 0) { out[0] = Slot{kThunderShock, 0, 0}; outFresh[0] = true; n = 1; }
  for (uint32_t i = 0; i < 4; i++) {
    pokemon_SetPokemonWazaDataId(pokemon, i, out[i].id);
    pokemon_SetPokemonWazaPpCount(pokemon, i, out[i].ups);
    pokemon_SetPokemonWazaPp(pokemon, i, out[i].pp);
    if (outFresh[i]) pokemon_SetPokemonWazaPp(pokemon, i, pokemonWazaGetMaxPP(pokemon, static_cast<uint16_t>(i)));
  }
}

int32_t UseRotomCatalog(uint16_t item, int* consume) {
  const int32_t slot = menuPocket2OpenPokemonMenu(item, 1);
  if (slot < 0) { menuPocket2ClosePokemonMenu(slot); return 1; }
  void* pokemon = nullptr; void* fp = nullptr;
  menuPocket2GetTemochiPokemon(slot, &pokemon, &fp);
  int32_t result = 1;
  const uint32_t row = pokemon != nullptr ? pokemonBiosGetPokemonDataId(pokemon) : 0;
  const int cur = pokemon != nullptr && pokemonBiosGetTamagoFlag(pokemon) == 0 ? xd::forms::RotomIndex(row) : -1;
  if (cur >= 0 && pokemonIsDarkPokemon(pokemon) != 0) {
    Say(kMsgShadow);
  } else if (cur < 0) {
    Say(kMsgNoEffect);
  } else {
    const std::vector<std::string> rows = {Tr("Normal"), Tr("Heat"), Tr("Wash"), Tr("Frost"), Tr("Fan"), Tr("Mow")};
    int pick = xd::realwin::Choose(xd::realwin::Win::Menu, Tr("Which form should Rotom take?"), rows, cur, true);
    if (pick == -1) pick = (cur + 1) % 6;
    if (pick >= 0 && pick < 6 && pick != cur) {
      pokemonBiosSetPokemonDataId(pokemon, static_cast<uint16_t>(xd::forms::RotomRow(pick)));
      pokemonResetBasisStatus(pokemon);
      ChangeMoves(pokemon, cur, pick);
      menuPokemonUpdate();
      std::fprintf(stderr, "[forms] Rotom Catalog used: party slot %d, species row %u -> %u (form %d -> %d)\n", static_cast<int>(slot) + 1, row,
                   xd::forms::RotomRow(pick), cur, pick);
      msgctrlSetValue(0x32, reinterpret_cast<uintptr_t>(pokemonBiosGetNicknamePtr(pokemon)));
      Say(kTextChanged);
      *consume = 0;
      result = 0;
    } else if (pick == cur) {
      Say(kMsgNoEffect);
    }
  }
  menuOffScreenSetPriority(0);
  menuPocket2ClosePokemonMenu(slot);
  return result;
}
}

namespace xd::forms {
int32_t (*CatalogUse(uint32_t item))(uint16_t, int*) {
  if (item == 0 || item != CatalogItem()) return nullptr;
  return UseRotomCatalog;
}
}
