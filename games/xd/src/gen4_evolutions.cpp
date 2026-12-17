#include "xd_challenges.h"
#include "xd_forms.h"
#include "xd_gen4.h"
#include "xd_gen_rules.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

extern "C" {
uint16_t PortXD_RealEvolutionCheck(void* pokemon, int32_t mode, uint16_t item, uint16_t* extra, void* info);
uint8_t pokemonCheckValid(void* pokemon);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
uint16_t pokemonBiosGetItemDataId(void* pokemon);
uint16_t pokemonGetSoubiItemDataId(void* pokemon);
void* itemDataBiosGetPtr(uint16_t item);
uint16_t itemDataBiosGetItemSoubiDataId(void* itemData);
uint32_t pokemonGetSex(void* pokemon);
uint8_t pokemonBiosGetLevel(void* pokemon);
int8_t pokemonSearchWazaDataId(void* pokemon, uint16_t move);
void* pokemonDataBiosGetPtr(uint16_t species);
uint8_t pokemonDataBiosGetZokuseiDataId(void* data, uint16_t index);
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
uint8_t pokemonDataBiosGetSexRatio(void* data);
uint8_t pokemonDataBiosGetSinkaKind(void* data, uint16_t index);
uint16_t pokemonDataBiosGetSinkaBuff(void* data, uint16_t index);
uint16_t pokemonDataBiosGetSinkaPokemonDataId(void* data, uint16_t index);
uint32_t pokemon_GetRnd(void* pokemon);
}

namespace {

struct EvolutionInfo {
  uint8_t kind;
  uint8_t reserved;
  uint16_t parameter;
};

constexpr uint8_t kLevelHolding = 17, kUseFemale = 18, kUseMale = 19;
constexpr uint8_t kLevelDark = 20, kLevelFemale = 21, kKnowsMove = 22;
constexpr uint8_t kLevelHoldingRules = 24;
constexpr uint8_t kLevelOnly = 23;
constexpr uint8_t kLevelHoldingLycan = 25;
constexpr uint8_t kLycanLevel = 25;
constexpr uint8_t kDarkType = 17;
constexpr uint16_t kEverstoneEffect = 0x26;

std::vector<xd::gen4::ExtraEvolution> sList;
int32_t sCord = -1;

bool DarkInParty() {
  for (uint16_t slot = 0; slot < 6; slot++) {
    void* other = reinterpret_cast<void*>(heroGetStatus(nullptr, 3, slot));
    if (other == nullptr || !(pokemonCheckValid(other) & 0xFF)) continue;
    const uint16_t sp = pokemonBiosGetPokemonDataId(other);
    void* data = sp != 0 ? pokemonDataBiosGetPtr(sp) : nullptr;
    if (data != nullptr && (pokemonDataBiosGetZokuseiDataId(data, 0) == kDarkType || pokemonDataBiosGetZokuseiDataId(data, 1) == kDarkType)) return true;
  }
  return false;
}

bool Gen4On() { return xd::challenges::Active("gen4_pokemon"); }

constexpr uint16_t kFirstPackRow = 415;
int OneSex(uint16_t species) {
  void* data = species != 0 ? pokemonDataBiosGetPtr(species) : nullptr;
  if (data == nullptr) return 2;
  const uint8_t r = pokemonDataBiosGetSexRatio(data);
  return r == 0 ? 0 : r == 254 ? 1 : 2;
}
bool BothSexes(uint16_t species) {
  void* data = species != 0 ? pokemonDataBiosGetPtr(species) : nullptr;
  if (data == nullptr) return false;
  const uint8_t r = pokemonDataBiosGetSexRatio(data);
  return r != 0 && r != 254 && r != 255;
}
int SexRule(uint16_t from, uint16_t to) {
  if (to < kFirstPackRow || !BothSexes(from)) return 2;
  return OneSex(to);
}

uint16_t FixSex(void* pokemon, int32_t mode, uint16_t result, EvolutionInfo* info) {
  if (result == 0) return 0;
  const uint16_t species = pokemonBiosGetPokemonDataId(pokemon);
  const int need = SexRule(species, result);
  const int sex = static_cast<int>(pokemonGetSex(pokemon) & 0xFF);
  if (need == 2 || need == sex) return result;
  uint16_t other = 0;
  void* data = mode == 0 ? pokemonDataBiosGetPtr(species) : nullptr;
  for (uint16_t i = 0; data != nullptr && i < 5; i++) {
    const uint8_t k = pokemonDataBiosGetSinkaKind(data, i);
    const uint16_t to = pokemonDataBiosGetSinkaPokemonDataId(data, i);
    const uint16_t level = pokemonDataBiosGetSinkaBuff(data, i);
    if ((k == 4 || k == 11 || k == 12) && to != 0 && to != result && pokemonBiosGetLevel(pokemon) >= level && SexRule(species, to) == sex) {
      other = to;
      if (info != nullptr) { info->kind = 4; info->parameter = level; }
      break;
    }
  }
  static std::vector<uint32_t> told;
  const uint32_t key = (static_cast<uint32_t>(species) << 18) ^ (static_cast<uint32_t>(result) << 2) ^ static_cast<uint32_t>(sex);
  for (uint32_t t : told) if (t == key) return other;
  told.push_back(key);
  std::fprintf(stderr, "[gen4] evolution of species %u into %u refused: that one is %s only, this Pokemon is %s%s\n", static_cast<unsigned>(species),
               static_cast<unsigned>(result), need == 1 ? "female" : "male", sex == 1 ? "female" : sex == 0 ? "male" : "neither",
               other != 0 ? (" (it becomes " + std::to_string(other) + " instead)").c_str() : "");
  return other;
}

}

namespace xd::gen4 {

void SetExtraEvolutions(const std::vector<ExtraEvolution>& list, int32_t linkingCord) {
  sList = list;
  sCord = linkingCord;
}

const std::vector<ExtraEvolution>& ExtraEvolutions() { return sList; }

int EvolutionSex(uint16_t from, uint16_t to) { return Gen4On() ? SexRule(from, to) : 2; }

void AddExtraEvolution(const ExtraEvolution& e) {
  for (const ExtraEvolution& x : sList) if (x.species == e.species && x.kind == e.kind && x.param == e.param && x.target == e.target) return;
  sList.push_back(e);
}

}

static uint16_t Gen4EvolutionCheck(void* pokemon, int32_t mode, uint16_t item, uint16_t* extra, void* infoPtr) {
  if (!Gen4On()) return PortXD_RealEvolutionCheck(pokemon, mode, item, extra, infoPtr);
  if (sList.empty() && sCord < 0) {
    const uint16_t r = PortXD_RealEvolutionCheck(pokemon, mode, item, extra, infoPtr);
    return (pokemonCheckValid(pokemon) & 0xFF) ? FixSex(pokemon, mode, r, static_cast<EvolutionInfo*>(infoPtr)) : r;
  }
  const bool cord = mode == 1 && sCord >= 0 && item == static_cast<uint16_t>(sCord);
  const int32_t askMode = cord ? 2 : mode;
  uint16_t result = PortXD_RealEvolutionCheck(pokemon, askMode, item, extra, infoPtr);
  if (!(pokemonCheckValid(pokemon) & 0xFF)) return result;
  const uint16_t heldFor = pokemonGetSoubiItemDataId(pokemon);
  const bool stoneHeld = heldFor != 0 && itemDataBiosGetItemSoubiDataId(itemDataBiosGetPtr(heldFor)) == kEverstoneEffect;
  if (stoneHeld && result != 0) return FixSex(pokemon, askMode, result, static_cast<EvolutionInfo*>(infoPtr));
  const uint16_t species = pokemonBiosGetPokemonDataId(pokemon);
  auto* info = static_cast<EvolutionInfo*>(infoPtr);
  for (const xd::gen4::ExtraEvolution& e : sList) {
    if (e.species != species) continue;
    if (stoneHeld && !(e.param == heldFor && (e.kind == 6 || e.kind == kLevelHolding || e.kind == kLevelHoldingRules || e.kind == kLevelHoldingLycan))) continue;
    bool fits = false;
    uint8_t reportKind = e.kind;
    switch (e.kind) {
    case 5:
      fits = askMode == 2;
      break;
    case 6:
      fits = askMode == 2 && pokemonBiosGetItemDataId(pokemon) == e.param;
      break;
    case 7:
      fits = askMode == 1 && item == e.param;
      break;
    case kUseFemale:
      fits = askMode == 1 && item == e.param && (pokemonGetSex(pokemon) & 0xFF) == 1;
      reportKind = 7;
      break;
    case kUseMale:
      fits = askMode == 1 && item == e.param && (pokemonGetSex(pokemon) & 0xFF) == 0;
      reportKind = 7;
      break;
    case kLevelHolding:
      fits = askMode == 0 && pokemonBiosGetItemDataId(pokemon) == e.param;
      reportKind = 6;
      break;
    case kLevelHoldingRules:
      fits = askMode == 0 && xd::rulegen::AtLeast(5) && pokemonBiosGetItemDataId(pokemon) == e.param;
      reportKind = 6;
      break;
    case kLevelHoldingLycan:
      fits = askMode == 0 && pokemonBiosGetLevel(pokemon) >= kLycanLevel && pokemonBiosGetItemDataId(pokemon) == e.param;
      reportKind = 6;
      break;
    case kLevelDark:
      fits = askMode == 0 && pokemonBiosGetLevel(pokemon) >= e.param && DarkInParty();
      reportKind = 4;
      break;
    case kLevelFemale:
      fits = askMode == 0 && pokemonBiosGetLevel(pokemon) >= e.param && (pokemonGetSex(pokemon) & 0xFF) == 1;
      reportKind = 4;
      break;
    case kLevelOnly:
      fits = askMode == 0 && pokemonBiosGetLevel(pokemon) >= e.param;
      reportKind = 4;
      break;
    case kKnowsMove:
      fits = askMode == 0 && pokemonSearchWazaDataId(pokemon, e.param) >= 0;
      reportKind = 4;
      break;
    default:
      break;
    }
    if (!fits) continue;
    result = e.target;
    info->kind = reportKind;
    info->parameter = e.kind == kKnowsMove ? 0 : e.param;
  }
  return FixSex(pokemon, askMode, result, info);
}

extern "C" int PortXD_EvolutionItems(uint16_t species, uint16_t* out, int max) {
  int n = 0;
  auto add = [&](int32_t item) {
    if (item <= 0 || item > 0xFFFF || n >= max) return;
    for (int i = 0; i < n; i++) if (out[i] == item) return;
    out[n++] = static_cast<uint16_t>(item);
  };
  const bool gen4 = Gen4On();
  const bool cord = gen4 && sCord >= 0;
  if (void* data = pokemonDataBiosGetPtr(species)) {
    for (uint16_t i = 0; i < 5; i++) {
      const uint8_t kind = pokemonDataBiosGetSinkaKind(data, i);
      if (kind == 7) add(pokemonDataBiosGetSinkaBuff(data, i));
      else if (kind == 6) { add(pokemonDataBiosGetSinkaBuff(data, i)); if (cord) add(sCord); }
      else if (kind == 5 && cord) add(sCord);
    }
  }
  if (gen4) {
    for (const xd::gen4::ExtraEvolution& e : sList) {
      if (e.species != species) continue;
      switch (e.kind) {
      case 5: if (cord) add(sCord); break;
      case 6: add(e.param); if (cord) add(sCord); break;
      case 7: case kUseFemale: case kUseMale: case kLevelHolding: case kLevelHoldingLycan: add(e.param); break;
      case kLevelHoldingRules: if (xd::rulegen::AtLeast(5)) add(e.param); break;
      default: break;
      }
    }
  }
  if (xd::forms::MegaRule()) {
    const uint32_t base = xd::forms::SpeciesBaseOf(species);
    for (const xd::forms::Form& f : xd::forms::All())
      if (f.kind == xd::forms::Kind::Mega && f.stone != 0 && f.base == base) add(static_cast<int32_t>(f.stone));
  }
  return n;
}

extern "C" int PortXD_EvolvesByFriendship(uint16_t species) {
  if (void* data = pokemonDataBiosGetPtr(species)) {
    for (uint16_t i = 0; i < 5; i++) {
      const uint8_t kind = pokemonDataBiosGetSinkaKind(data, i);
      if (kind >= 1 && kind <= 3) return 1;
    }
  }
  return 0;
}

extern "C" uint16_t pokemonEvolutionCheck(void* pokemon, int32_t mode, uint16_t item, uint16_t* extra, void* infoPtr) {
  const uint16_t result = Gen4EvolutionCheck(pokemon, mode, item, extra, infoPtr);
  if (result == 0 || !xd::forms::Loaded()) return result;
  const uint32_t to = xd::forms::AlolaEvolution(pokemonBiosGetPokemonDataId(pokemon), pokemonGetSoubiItemDataId(pokemon), result);
  return static_cast<uint16_t>(xd::forms::SexLookRow(to, pokemon_GetRnd(pokemon)));
}
