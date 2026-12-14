#include "xd_forms.h"

#include "xd_gen57.h"
#include "xd_pc_boxes.h"

#include <settings.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>

extern "C" {
uint8_t pokemonDB_GetZokuseiDataId(uint16_t id, uint16_t idx);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
void pokemonBiosSetPokemonDataId(void* pokemon, uint16_t id);
uint16_t pokemonBiosGetItemDataId(void* pokemon);
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
void* pcboxGetPokemonBoxName(void* pcbox, int8_t box);
uint8_t fightIsFight(void);
int32_t GSfloorGetCurrent(void);
extern void* floordata;
void* pokemonDataBiosGetPtr(uint16_t pokeNum);
uint16_t pokemonDataBiosGetNumPokemon(void* pdata);
uint32_t pokemonDataBiosGetPkxDataId(void* pdata);
const char* pokemonDB_GetName(uint16_t id);
const uint16_t* GSmsgGetGSchar(uint32_t id);
uint8_t pokemonDB_GetSexRatio(uint16_t id);
uint32_t pokemon_GetRnd(void* pokemon);
}
namespace es = engine::settings;

namespace {
std::vector<xd::forms::Form> sForms;
std::map<uint32_t, uint32_t> sBase;
bool sLoaded = false;
uint32_t sPatch = 0;
std::vector<uint32_t> sMemories;
uint32_t sCharm = 0;
uint32_t sCatalog = 0;
uint32_t sRotom[6] = {0, 0, 0, 0, 0, 0};
uint32_t sGlass = 0;
std::map<uint32_t, uint32_t> sGlassPair;
struct Look { uint32_t row, weight; };
std::map<uint32_t, std::vector<Look>> sLooks;
std::map<uint32_t, uint32_t> sFemaleOf;
std::map<uint32_t, uint32_t> sFemaleBase;
uint32_t LookHash(uint32_t pid, uint32_t row) {
  uint64_t x = (static_cast<uint64_t>(pid) << 32 | row) + 0x9E3779B97F4A7C15ull;
  x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
  x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
  x ^= x >> 31;
  return static_cast<uint32_t>(x >> 16);
}

std::vector<std::string> Split(const std::string& s, char sep) {
  std::vector<std::string> out;
  std::string cur;
  for (char c : s) {
    if (c == sep) { out.push_back(cur); cur.clear(); } else cur += c;
  }
  out.push_back(cur);
  return out;
}
xd::forms::Kind KindOf(const std::string& k) {
  using xd::forms::Kind;
  if (k == "alola") return Kind::Alola;
  if (k == "mega") return Kind::Mega;
  if (k == "primal") return Kind::Primal;
  if (k == "battle") return Kind::Battle;
  if (k == "cosmetic") return Kind::Cosmetic;
  if (k == "plate") return Kind::Plate;
  return Kind::None;
}
}

namespace xd::forms {

void Load(const engine::mods::LoadResult& result) {
  sForms.clear();
  sBase.clear();
  sCharm = 0;
  sPatch = 0;
  sGlass = 0;
  sGlassPair.clear();
  sMemories.clear();
  sLooks.clear();
  sFemaleOf.clear();
  sFemaleBase.clear();
  sLoaded = false;
  if (!xd::gen57::Loaded()) return;
  std::ifstream in(xd::gen57::PackFolder() / L"forms.txt");
  if (!in) return;
  std::map<std::string, uint32_t> species, items, baseOfRow, moves;
  std::vector<std::vector<std::string>> megaMoves;
  for (const auto& r : result.addedRows) {
    if (r.table == "waza_data") {
      moves[r.key] = r.id;
    } else if (r.table == "pokemon_data") {
      species[r.key] = r.id;
      baseOfRow[r.key] = r.copyOf;
    } else if (r.table.find("item") != std::string::npos) {
      items[r.key] = r.id;
    }
  }
  std::string line;
  std::map<std::string, uint32_t> baseWeight;
  std::vector<std::pair<std::string, Look>> looks;
  std::map<std::string, uint32_t> baseRowOfName;
  while (std::getline(in, line)) {
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
    if (line.rfind("spawnbase ", 0) == 0) {
      const std::vector<std::string> f = Split(line.substr(10), '|');
      if (f.size() == 2) baseWeight[f[0]] = static_cast<uint32_t>(std::atoi(f[1].c_str()));
      continue;
    }
    if (line.rfind("patch ", 0) == 0) {
      const auto st = items.find(line.substr(6));
      if (st != items.end()) sPatch = st->second;
      continue;
    }
    if (line.rfind("memory ", 0) == 0) {
      const auto st = items.find(line.substr(7));
      if (st != items.end()) sMemories.push_back(st->second);
      continue;
    }
    if (line.rfind("megamove ", 0) == 0) {
      megaMoves.push_back(Split(line.substr(9), '|'));
      continue;
    }
    if (line.rfind("charm ", 0) == 0) {
      const auto st = items.find(line.substr(6));
      if (st != items.end()) sCharm = st->second;
      continue;
    }
    if (line.rfind("form ", 0) != 0) continue;
    const std::vector<std::string> f = Split(line.substr(5), '|');
    if (f.size() < 3) continue;
    const auto it = species.find(f[0]);
    if (it == species.end()) continue;
    Form form;
    form.key = f[0];
    form.row = it->second;
    form.base = baseOfRow[f[0]];
    if (const auto b = species.find(f[1]); b != species.end()) form.base = b->second;
    form.kind = KindOf(f[2]);
    if (f.size() > 3 && !f[3].empty()) {
      const auto st = items.find(f[3]);
      if (st != items.end()) form.stone = st->second;
    }
    if (form.base == 0) continue;
    sBase[form.row] = form.base;
    sForms.push_back(form);
    if (form.key == f[1] + " (Female)") {
      sFemaleOf[form.base] = form.row;
      sFemaleBase[form.row] = form.base;
    }
    if (f.size() > 4 && std::atoi(f[4].c_str()) > 0) {
      looks.push_back({f[1], {form.row, static_cast<uint32_t>(std::atoi(f[4].c_str()))}});
      baseRowOfName[f[1]] = form.base;
    }
  }
  for (const auto& m : megaMoves) {
    if (m.size() < 2) continue;
    const auto mv = moves.find(m[1]);
    for (Form& f : sForms) {
      if (f.key != m[0] || f.kind != Kind::Mega) continue;
      if (mv == moves.end()) { std::fprintf(stderr, "[forms] %s: its move %s is not in this run: no Mega for it\n", f.key.c_str(), m[1].c_str()); break; }
      f.move = mv->second;
      f.moveLevel = m.size() > 2 ? static_cast<uint32_t>(std::atoi(m[2].c_str())) : 0;
      std::fprintf(stderr, "[forms] %s: Mega Evolves knowing move row %u (%s), no stone; learnt at level %u and from the tutor\n", f.key.c_str(), f.move,
                   m[1].c_str(), f.moveLevel);
    }
  }
  for (const auto& l : looks) {
    const uint32_t base = baseRowOfName[l.first];
    const auto bw = baseWeight.find(l.first);
    if (bw == baseWeight.end() || bw->second == 0) continue;
    auto& v = sLooks[base];
    if (v.empty()) v.push_back({base, bw->second});
    v.push_back(l.second);
  }
  if (const auto g = items.find("Reveal Glass"); g != items.end()) sGlass = g->second;
  for (const Form& f : sForms) {
    const std::string tail = " (Therian)";
    if (f.key.size() <= tail.size() || f.key.compare(f.key.size() - tail.size(), tail.size(), tail) != 0) continue;
    sGlassPair[f.base] = f.row;
    sGlassPair[f.row] = f.base;
  }
  sCatalog = 0;
  for (uint32_t& r : sRotom) r = 0;
  if (const auto c = items.find("Rotom Catalog"); c != items.end()) sCatalog = c->second;
  for (const Form& f : sForms) {
    static const char* const kNames[5] = {"Rotom (Heat)", "Rotom (Wash)", "Rotom (Frost)", "Rotom (Fan)", "Rotom (Mow)"};
    for (int i = 0; i < 5; i++) if (f.key == kNames[i]) { sRotom[0] = f.base; sRotom[i + 1] = f.row; }
  }
  if (sCatalog != 0 || sRotom[0] != 0) std::fprintf(stderr, "[forms] Rotom Catalog: item %u, Rotom rows %u %u %u %u %u %u\n", sCatalog, sRotom[0], sRotom[1], sRotom[2], sRotom[3], sRotom[4], sRotom[5]);
  if (sGlass != 0 || !sGlassPair.empty()) {
    std::string pairs;
    for (const auto& [from, to] : sGlassPair) {
      if (sBase.find(from) == sBase.end()) pairs += " " + std::to_string(from) + "<->" + std::to_string(to);
    }
    std::fprintf(stderr, "[forms] Reveal Glass: item %u, %zu species with a Therian Forme:%s\n", sGlass, sGlassPair.size() / 2, pairs.c_str());
  }
  sLoaded = !sForms.empty();
  size_t megas = 0, alola = 0;
  for (const Form& f : sForms) { megas += f.kind == Kind::Mega; alola += f.kind == Kind::Alola; }
  std::fprintf(stderr, "[forms] %zu form rows (%zu Alolan, %zu Mega) numbered, %zu species with random looks\n", sForms.size(), alola, megas, sLooks.size());
  for (const auto& [base, row] : sFemaleOf) std::fprintf(stderr, "[forms] species row %u: the female look is row %u (by sex, not by chance)\n", base, row);
}

bool Loaded() { return sLoaded; }
const std::vector<Form>& All() { return sForms; }

uint32_t BaseOf(uint32_t row) {
  const auto it = sBase.find(row);
  return it == sBase.end() ? row : it->second;
}
uint32_t VariantOf(uint32_t row) {
  static std::vector<uint32_t> canon;
  static uint32_t madeFor = 0;
  void* first = pokemonDataBiosGetPtr(1);
  if (first == nullptr) return 0;
  uint32_t n = 0;
  while (n < 415 && pokemonDataBiosGetPtr(static_cast<uint16_t>(n)) != nullptr) n++;
  if (madeFor != n) {
    madeFor = n;
    canon.assign(n, 0);
    auto name = [](uint32_t r) {
      const char* m = pokemonDB_GetName(static_cast<uint16_t>(r));
      const uint16_t* s = m != nullptr ? GSmsgGetGSchar(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(m))) : nullptr;
      std::u16string out;
      for (; s != nullptr && *s != 0 && out.size() < 32; s++) out.push_back(static_cast<char16_t>(*s));
      return out;
    };
    std::map<uint32_t, uint32_t> canonOf;
    for (uint32_t r = 1; r < n; r++) {
      const uint32_t dex = pokemonDataBiosGetNumPokemon(pokemonDataBiosGetPtr(static_cast<uint16_t>(r)));
      if (dex == 0) continue;
      const bool home = (dex <= 251 && r == dex) || (dex >= 252 && dex <= 386 && r >= 277 && r <= 411);
      if (home && canonOf.find(dex) == canonOf.end()) canonOf[dex] = r;
    }
    for (uint32_t r = 1; r < n; r++) {
      void* d = pokemonDataBiosGetPtr(static_cast<uint16_t>(r));
      const uint32_t dex = pokemonDataBiosGetNumPokemon(d);
      const auto c = canonOf.find(dex);
      if (dex == 0 || c == canonOf.end() || c->second == r) continue;
      const uint32_t b = c->second;
      const bool sameName = name(r) == name(b) && !name(r).empty();
      const bool sameModel = pokemonDataBiosGetPkxDataId(d) == pokemonDataBiosGetPkxDataId(pokemonDataBiosGetPtr(static_cast<uint16_t>(b)));
      bool typeShared = false;
      for (uint16_t i = 0; i < 2; i++)
        for (uint16_t j = 0; j < 2; j++)
          typeShared = typeShared || pokemonDB_GetZokuseiDataId(static_cast<uint16_t>(r), i) == pokemonDB_GetZokuseiDataId(static_cast<uint16_t>(b), j);
      if (sameName || (sameModel && typeShared)) {
        canon[r] = b;
        std::fprintf(stderr, "[forms] disc row %u is No. %u under a second row number: a variant of row %u (%s)\n", r, dex, b, sameName ? "same name" : "same model");
      }
    }
  }
  return row < canon.size() ? canon[row] : 0;
}
uint32_t SpeciesBaseOf(uint32_t row) {
  if (IsForm(row)) return BaseOf(row);
  const uint32_t v = VariantOf(row);
  return v != 0 ? v : row;
}
uint32_t CharmItem() { return sCharm; }
uint32_t GlassItem() { return sLoaded && !sGlassPair.empty() ? sGlass : 0; }
uint32_t GlassTarget(uint32_t row) {
  const auto it = sGlassPair.find(row);
  return it == sGlassPair.end() ? 0 : it->second;
}
bool GlassBase(uint32_t row) { return sGlassPair.find(row) != sGlassPair.end() && !IsForm(row); }
uint32_t CatalogItem() {
  for (uint32_t r : sRotom) if (r == 0) return 0;
  return sLoaded ? sCatalog : 0;
}
int RotomIndex(uint32_t row) {
  if (row == 0) return -1;
  for (int i = 0; i < 6; i++) if (sRotom[i] == row) return i;
  return -1;
}
uint32_t RotomRow(int index) { return index >= 0 && index < 6 ? sRotom[index] : 0; }
uint32_t PatchItem() { return sPatch; }
const std::vector<uint32_t>& MemoryItems() { return sMemories; }
bool IsForm(uint32_t row) { return sBase.find(row) != sBase.end(); }
const Form* MoveMegaOf(uint32_t baseRow) {
  for (const Form& f : sForms) if (f.kind == Kind::Mega && f.move != 0 && f.base == baseRow) return &f;
  return nullptr;
}
std::vector<uint32_t> PlateItems() {
  std::vector<uint32_t> out;
  for (const Form& f : sForms) if (f.kind == Kind::Plate && f.stone != 0) out.push_back(f.stone);
  return out;
}
bool IsPlateRow(uint32_t row) {
  for (const Form& f : sForms) if (f.kind == Kind::Plate && f.row == row) return true;
  return false;
}
bool PlateBoosts(uint32_t item, uint32_t moveType) {
  if (item == 0 || !sLoaded) return false;
  for (const Form& f : sForms) {
    if (f.kind == Kind::Plate && f.stone == item) return pokemonDB_GetZokuseiDataId(static_cast<uint16_t>(f.row), 0) == moveType;
  }
  return false;
}

namespace {
bool HasPlateForms(uint32_t base) {
  for (const Form& f : sForms) if (f.kind == Kind::Plate && f.base == base) return true;
  return false;
}
constexpr size_t kPokemonBytes = 0xC4;
int sSynced = 0;
}

void PlateSyncOne(void* pokemon) {
  if (!sLoaded || pokemon == nullptr) return;
  const uint32_t row = pokemonBiosGetPokemonDataId(pokemon);
  if (row == 0) return;
  const uint32_t base = BaseOf(row);
  if (!HasPlateForms(base)) return;
  const uint32_t want = PlateFormRow(base, pokemonBiosGetItemDataId(pokemon));
  const uint32_t target = want != 0 ? want : base;
  if (target == row) return;
  pokemonBiosSetPokemonDataId(pokemon, static_cast<uint16_t>(target));
  if (sSynced++ < 40) std::fprintf(stderr, "[forms] Arceus outside battle: species row %u -> %u (held item %u)\n", row, target, static_cast<unsigned>(pokemonBiosGetItemDataId(pokemon)));
}

uint32_t SexLookRow(uint32_t row, uint32_t pid) {
  if (sFemaleOf.empty() || row == 0) return row;
  const auto fb = sFemaleBase.find(row);
  const uint32_t base = fb != sFemaleBase.end() ? fb->second : row;
  const auto fo = sFemaleOf.find(base);
  if (fo == sFemaleOf.end()) return row;
  const uint32_t ratio = pokemonDB_GetSexRatio(static_cast<uint16_t>(base));
  if (ratio == 255) return row;
  const bool female = ratio == 254 || (ratio != 0 && ratio > (pid & 0xFF));
  return female ? fo->second : base;
}

size_t SexLookSpecies() { return sFemaleOf.size(); }

void SexLookSync(void* pokemon) {
  if (sFemaleOf.empty() || pokemon == nullptr) return;
  const uint32_t row = pokemonBiosGetPokemonDataId(pokemon);
  const uint32_t want = SexLookRow(row, pokemon_GetRnd(pokemon));
  if (want == row) return;
  pokemonBiosSetPokemonDataId(pokemon, static_cast<uint16_t>(want));
  static int told = 0;
  if (told++ < 40) std::fprintf(stderr, "[forms] the look follows the sex: species row %u -> %u (%s)\n", row, want, sFemaleBase.count(want) != 0 ? "female" : "male");
}

void PlateFrame() {
  static bool any = false, known = false;
  static uint32_t frame = 0;
  if (!known || (frame & 255) == 0) { any = false; for (const Form& f : sForms) any |= f.kind == Kind::Plate; known = true; }
  frame++;
  const bool sex = !sFemaleOf.empty();
  if (!sLoaded || (!any && !sex) || floordata == nullptr || fightIsFight() != 0 || GSfloorGetCurrent() == 0) return;
  for (int i = 0; i < 6; i++) {
    void* p = reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(i)));
    if (any) PlateSyncOne(p);
    if (sex && p != nullptr && pokemonBiosGetPokemonDataId(p) != 0) SexLookSync(p);
  }
  if (frame % 20 != 0) return;
  for (int b = 0; b < xd::pcboxes::Count(); b++) {
    uint8_t* box = static_cast<uint8_t*>(pcboxGetPokemonBoxName(nullptr, static_cast<int8_t>(b)));
    if (box == nullptr) continue;
    for (int i = 0; i < 30; i++) {
      void* p = box + 20 + static_cast<size_t>(i) * kPokemonBytes;
      if (any) PlateSyncOne(p);
      if (sex && pokemonBiosGetPokemonDataId(p) != 0) SexLookSync(p);
    }
  }
}

uint32_t PlateFormRow(uint32_t base, uint32_t item) {
  if (item == 0) return 0;
  for (const Form& f : sForms) if (f.kind == Kind::Plate && f.base == base && f.stone == item) return f.row;
  return 0;
}

size_t LookSpecies() { return sLooks.size(); }

uint32_t PickLook(uint32_t row, uint32_t pid, bool force) {
  const auto it = sLooks.find(row);
  if (it == sLooks.end()) return row;
  if (!force && !es::Global().Bool("gameplay.random_forms").Get()) return row;
  uint64_t total = 0;
  for (const Look& l : it->second) total += l.weight;
  uint64_t r = LookHash(pid, row) % total;
  for (const Look& l : it->second) {
    if (r < l.weight) return l.row;
    r -= l.weight;
  }
  return row;
}

bool LycanrocForms(uint32_t& base, uint32_t& midnight, uint32_t& dusk) {
  base = midnight = dusk = 0;
  if (!sLoaded) return false;
  for (const Form& f : sForms) {
    if (f.key == "Lycanroc (Midnight)") { base = f.base; midnight = f.row; }
    else if (f.key == "Lycanroc (Dusk)") dusk = f.row;
  }
  return midnight != 0 && dusk != 0;
}

uint32_t AlolaEvolution(uint32_t current, uint32_t held, uint32_t result) {
  if (!sLoaded || sCharm == 0 || result == 0 || held != sCharm || IsForm(current)) return result;
  for (const Form& f : sForms) {
    if (f.kind == Kind::Alola && f.base == current) return result;
  }
  for (const Form& f : sForms) {
    if (f.kind == Kind::Alola && f.base == result) return f.row;
  }
  return result;
}

}

extern "C" {
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
void pokemonBiosSetPokemonDataId(void* pokemon, uint16_t id);
uint16_t pokemonBiosGetDarkpokemonDataId(void* pokemon);
}

namespace xd::forms {
void RandomLook(void* pokemon, uint32_t pid) {
  if (pokemon == nullptr || sLooks.empty()) return;
  if (pokemonBiosGetDarkpokemonDataId(pokemon) != 0) return;
  const uint32_t row = pokemonBiosGetPokemonDataId(pokemon);
  const uint32_t pick = PickLook(row, pid, false);
  if (pick != row) pokemonBiosSetPokemonDataId(pokemon, static_cast<uint16_t>(pick));
}
}

extern "C" {
uint16_t PortXD_BaseSpecies(uint16_t id) { return static_cast<uint16_t>(xd::forms::BaseOf(id)); }
}

extern "C" {
uint16_t PortXD_RealDoItemSoubi(void* pokemon, uint16_t item, uint8_t equip);
uint16_t pokemonDoItemSoubi(void* pokemon, uint16_t item, uint8_t equip) {
  const uint16_t r = PortXD_RealDoItemSoubi(pokemon, item, equip);
  if (fightIsFight() == 0) xd::forms::PlateSyncOne(pokemon);
  return r;
}
}
