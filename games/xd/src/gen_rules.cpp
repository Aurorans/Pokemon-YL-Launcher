#include "xd_gen_rules.h"

#include "gen_numbers.h"
#include "xd_challenges.h"
#include "xd_gen4.h"
#include "xd_gen4_abilities.h"
#include "xd_gen57.h"
#include "xd_xg.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

extern "C" {
uint8_t fightOutPokemonIsJoutaiDataId(void* fop, uint16_t id);
uint16_t fightOutPokemonGetTokuseiDataId(void* fop);
uint16_t fightOutPokemonGetZokuseiDataId(void* fop, uint8_t index);
uint32_t fightFloorGetNowTenkouDataId(void* floor, uint8_t now);
uint8_t fightWaza_GetCritical(void* waza);
void* fightOutPokemon_GetFightWazaPtr(void* fop);
void* fightWazaCriticalDataBiosGetPtr(uint16_t index);
uint32_t PortXD_SplitCheckDarkWaza(uint16_t waza);
int32_t PortXD_SplitTypeKind(uint16_t type);
uint16_t fightOutPokemonMaxHpWaruValue(void* fop, uint16_t divisor);
uint8_t fightOutPokemonIsZokuseiDataId(void* fop, uint16_t type);
uint8_t fightFloorIsJoutaiDataId(void* floor, uint16_t id);
void fightFloorInitJoutaiDataId(void* floor, uint16_t id);
void fightFloorWriteJoutaiDataId(void* floor, uint16_t id, uint16_t value);
void fightFloorSetNowKaisuuJoutaiDataId(void* floor, uint16_t id, int8_t value);
}

namespace {
int sNumbers = 3;
int sAbilityRows = 0;
int sLearnsets = 3;
int sLogged = 0;
constexpr uint16_t kQuickFeet = 95;

int32_t Scale(int32_t damage, int32_t num, int32_t den) { return (damage - 2) * num / den + 2; }

std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}
bool PackHas(const std::vector<engine::mods::DataModFile>& files, const std::string& name) {
  const std::string key = "\"" + Lower(name) + "\"";
  for (const engine::mods::DataModFile& f : files) {
    if (Lower(f.text).find(key) != std::string::npos) return true;
  }
  return false;
}
struct CatchRateDiff {
  uint16_t national;
  const char* name;
  int fromGen;
  uint8_t rate;
};
constexpr CatchRateDiff kCatchRates[] = {{483, "Dialga", 7, 3}, {484, "Palkia", 7, 3}};

struct MoveExtra {
  int fromGen;
  int toGen;
  uint16_t id;
  const char* name;
  const char* field;
  int value;
};
constexpr int kSeqBiteFlinch = 31;
constexpr int kSeqSpDefDown = 72;
constexpr MoveExtra kMoveExtras[] = {
    {4, 7, 105, "Recover", "pp", 10},
    {4, 7, 117, "Bide", "pri", 1},
    {4, 7, 117, "Bide", "avg", 0},
    {4, 7, 165, "Struggle", "avg", 0},
    {4, 7, 170, "Mind Reader", "avg", 0},
    {4, 7, 199, "Lock-On", "avg", 0},
    {4, 7, 193, "Foresight", "avg", 0},
    {4, 7, 316, "Odor Sleuth", "avg", 0},
    {6, 7, 18, "Whirlwind", "avg", 0},
    {6, 7, 46, "Roar", "avg", 0},
    {6, 7, 18, "Whirlwind", "mamoru", 0},
    {6, 7, 46, "Roar", "mamoru", 0},
    {6, 7, 212, "Mean Look", "mamoru", 0},
    {6, 7, 335, "Block", "mamoru", 0},
    {6, 6, 0, "Water Shuriken", "pad37", 1},
    {4, 7, 57, "Surf", "rangeId", 6},
    {4, 7, 127, "Waterfall", "seqId", kSeqBiteFlinch},
    {4, 7, 127, "Waterfall", "addFightKoukaAvg", 20},
    {4, 7, 51, "Acid", "seqId", kSeqSpDefDown},
    {5, 7, 139, "Poison Gas", "rangeId", 4},
    {6, 7, 178, "Cotton Spore", "rangeId", 4},
    {6, 7, 305, "Poison Fang", "addFightKoukaAvg", 50},
    {4, 7, 252, "Fake Out", "dageki", 1},
    {4, 7, 185, "Feint Attack", "dageki", 1},
    {4, 7, 343, "Covet", "dageki", 1},
    {4, 7, 246, "Ancient Power", "dageki", 0},
    {4, 7, 315, "Overheat", "dageki", 0},
    {4, 7, 269, "Taunt", "monomane", 1},
    {4, 7, 298, "Teeter Dance", "monomane", 1},
    {5, 7, 46, "Roar", "majikku", 1},
    {5, 7, 18, "Whirlwind", "majikku", 1},
    {5, 7, 50, "Disable", "majikku", 1},
    {5, 7, 227, "Encore", "majikku", 1},
    {5, 7, 269, "Taunt", "majikku", 1},
    {5, 7, 259, "Torment", "majikku", 1},
    {5, 7, 180, "Spite", "majikku", 1},
    {5, 7, 191, "Spikes", "majikku", 1},
    {5, 7, 193, "Foresight", "majikku", 1},
    {5, 7, 316, "Odor Sleuth", "majikku", 1},
    {5, 7, 160, "Conversion", "yokodori", 1},
    {5, 7, 273, "Wish", "yokodori", 1},
    {5, 7, 278, "Recycle", "yokodori", 1},
    {5, 7, 286, "Imprison", "yokodori", 1},
};

void Note(const char* what, int a, int b) {
  if (sLogged++ < 40) std::fprintf(stderr, "[rules] gen %d: %s (%d -> %d)\n", xd::rulegen::Gen(), what, a, b);
}
}

namespace xd::rulegen {

int GenOfIds(const std::vector<std::string>& ids) {
  const auto has = [&](const char* id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); };
  return has("gen7_rules") ? 7 : has("gen6_rules") ? 6 : has("gen5_rules") ? 5 : has("gen4_rules") ? 4 : 3;
}

int NumbersOfIds(const std::vector<std::string>& ids) {
  return std::find(ids.begin(), ids.end(), "gen_numbers") != ids.end() ? GenOfIds(ids) : 3;
}

int Gen() {
  if (xd::xg::On()) return 3;
  for (int g = 7; g >= 5; g--) {
    if (xd::challenges::Active((std::string("gen") + std::to_string(g) + "_rules").c_str())) return g;
  }
  return xd::challenges::Active("gen4_rules") ? 4 : 3;
}

int NumbersLoaded() { return sNumbers; }
int AbilityPairsLoaded() { return sAbilityRows; }

void PrepareNumbers(int gen, std::vector<engine::mods::DataModFile>& files) {
  sNumbers = 3;
  const gennum::GenTable* t = gennum::Table(gen);
  if (t == nullptr) return;
  const std::vector<engine::mods::DataModFile> packs = files;
  static const char* const kStat[6] = {"maxHp", "phyAtk", "phyDef", "speAtk", "speDef", "nimbleness"};
  std::string pokemon, moves;
  std::vector<std::pair<std::string, std::string>> rows;
  int ns = 0, nm = 0;
  for (size_t i = 0; i < t->nSpecies; i++) {
    const gennum::SpeciesDiff& d = t->species[i];
    const std::string key = d.gameId != 0 ? "#" + std::to_string(d.gameId) : std::string(d.name);
    if (d.gameId == 0 && !PackHas(packs, d.name)) continue;
    std::string body;
    for (int k = 0; k < 6; k++) {
      if (d.stat[k] != 0) body += std::string(body.empty() ? "" : ", ") + "\"basisStatus[0]." + kStat[k] + "\": " + std::to_string(d.stat[k]);
    }
    if (d.type[0] != 255 || d.type[1] != 255) {
      const auto one = [](uint8_t v) { return v == 255 ? std::string("null") : std::to_string(v); };
      body += std::string(body.empty() ? "" : ", ") + "\"zokuseiDataId\": [" + one(d.type[0]) + ", " + one(d.type[1]) + "]";
    }
    static const char* const kEv[6] = {"maxHp", "phyAtk", "phyDef", "speAtk", "speDef", "nimbleness"};
    for (int k = 0; k < 6; k++) {
      if (d.ev[k] != 255) body += std::string(body.empty() ? "" : ", ") + "\"basisStatus[1]." + kEv[k] + "\": " + std::to_string(d.ev[k]);
    }
    if (body.empty()) continue;
    rows.emplace_back(key, body);
  }
  int na = 0, skipped = 0;
  if (const gennum::AbilityTable* at = gennum::AbilitiesOf(gen)) {
    for (size_t i = 0; i < at->nSpecies; i++) {
      const gennum::AbilityDiff& d = at->species[i];
      const std::string key = d.gameId != 0 ? "#" + std::to_string(d.gameId) : std::string(d.name);
      if (d.gameId == 0 && !PackHas(packs, d.name)) continue;
      if ((d.ability[0] > 123 || d.ability[1] > 123) && !xd::gen57::Loaded()) {
        skipped++;
        continue;
      }
      const std::string field = "\"tokuseiDataId\": [" + std::to_string(xd::gen4::PackAbilityToXd(d.ability[0])) + ", " +
                                std::to_string(xd::gen4::PackAbilityToXd(d.ability[1])) + "]";
      auto it = std::find_if(rows.begin(), rows.end(), [&](const auto& r) { return r.first == key; });
      if (it != rows.end()) {
        it->second += ", " + field;
      } else {
        rows.emplace_back(key, field);
      }
      na++;
    }
  }
  sAbilityRows = na;
  for (const CatchRateDiff& c : kCatchRates) {
    if (gen < c.fromGen || !PackHas(packs, c.name)) continue;
    const std::string field = "\"get\": " + std::to_string(c.rate);
    auto it = std::find_if(rows.begin(), rows.end(), [&](const auto& r) { return r.first == c.name; });
    if (it != rows.end()) {
      it->second += ", " + field;
    } else {
      rows.emplace_back(c.name, field);
    }
    std::fprintf(stderr, "[rules] gen %d numbers: catch rate of %s (national %u) = %u\n", gen, c.name, static_cast<unsigned>(c.national), static_cast<unsigned>(c.rate));
  }
  for (const auto& r : rows) {
    pokemon += std::string(pokemon.empty() ? "" : ",\n") + "  \"" + r.first + "\": {" + r.second + "}";
    ns++;
  }
  std::vector<std::pair<std::string, std::string>> moveRows;
  for (size_t i = 0; i < t->nMoves; i++) {
    const gennum::MoveDiff& d = t->moves[i];
    const bool own = d.id <= 354;
    if (!own && !PackHas(packs, d.name)) continue;
    std::string body;
    const auto add = [&](const char* f, int v) { body += std::string(body.empty() ? "" : ", ") + "\"" + f + "\": " + std::to_string(v); };
    if (d.power != 65535) add("iryoku", d.power);
    if (d.pp != 0) add("pp", d.pp);
    if (d.accuracy != 255) add("avg", d.accuracy == 0 ? 255 : d.accuracy);
    if (d.type != 255) add("zokuseiDataId", d.type);
    if (d.priority != 127) add("pri", d.priority & 0xFF);
    if (body.empty()) continue;
    moveRows.emplace_back(own ? "#" + std::to_string(d.id) : std::string(d.name), body);
  }
  for (const MoveExtra& e : kMoveExtras) {
    if (gen < e.fromGen || gen > e.toGen) continue;
    const bool own = e.id != 0 && e.id <= 354;
    if (!own && !PackHas(packs, e.name)) continue;
    const std::string key = own ? "#" + std::to_string(e.id) : std::string(e.name);
    const bool never = e.value == 0 && std::string(e.field) == "avg";
    const std::string field = std::string("\"") + e.field + "\": " + std::to_string(never ? 255 : e.value);
    auto it = std::find_if(moveRows.begin(), moveRows.end(), [&](const auto& r) { return r.first == key; });
    if (it != moveRows.end()) {
      it->second += ", " + field;
    } else {
      moveRows.emplace_back(key, field);
    }
  }
  for (const auto& r : moveRows) {
    moves += std::string(moves.empty() ? "" : ",\n") + "  \"" + r.first + "\": {" + r.second + "}";
    nm++;
  }
  engine::mods::DataModFile f;
  f.mod = "gen_numbers";
  f.builtIn = true;
  f.modName = "Generation numbers";
  f.label = "gen_numbers/gen" + std::to_string(gen) + ".json";
  f.text = "{\n \"_note\": \"made by the port (games/xd/src/gen_rules.cpp): the numbers of generation " + std::to_string(gen) +
           " from public data (tools/gen_numbers.py)\",\n \"pokemon\": {\n" + pokemon + "\n },\n \"moves\": {\n" + moves + "\n }\n}\n";
  files.push_back(std::move(f));
  sNumbers = gen;
  std::fprintf(stderr, "[rules] gen %d numbers: %d species rows and %d move rows changed from the game's own (%d ability pairs, %d left out: Gen 5-7 abilities need the Gen 5-7 pack)\n", gen, ns, nm, na, skipped);
}

int LearnsetsOfIds(const std::vector<std::string>& ids) {
  if (std::find(ids.begin(), ids.end(), "gen_learnsets") == ids.end()) return 3;
  const int g = GenOfIds(ids);
  return g >= 4 ? g : 3;
}

int LearnsetsLoaded() { return sLearnsets; }

namespace {
std::string sGen7Source;
bool Gen7Lists(std::vector<learnsets::Raw>& raw) {
  std::string why;
  if (!xd::gen57::PackPresent(&why)) {
    why = "no Gen 5-7 pack";
  } else {
    std::ifstream in(xd::gen57::PackFolder() / L"learnsets_gen7.txt", std::ios::binary);
    if (!in) {
      why = "the pack was made by an older version: no learnsets_gen7.txt";
    } else {
      const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      std::string error;
      if (learnsets::ParseGen7(text, raw, error)) {
        sGen7Source = "the pack's learnsets_gen7.txt (from the player's Ultra Sun / Ultra Moon files)";
        return true;
      }
      why = error;
    }
  }
  sGen7Source = "the built-in Gen 7 table (" + why + ")";
  return learnsets::BuiltIn(7, raw);
}
std::string sGen4Source;
bool Gen4Lists(std::vector<learnsets::Raw>& raw) {
  std::string why;
  if (!xd::gen4::PackPresent(&why)) {
    why = "no Gen 4 pack";
  } else {
    std::ifstream in(xd::gen4::PackFolder() / L"learnsets_gen4.txt", std::ios::binary);
    if (!in) {
      why = "the pack has no learnsets_gen4.txt: made from the Ultra Sun / Ultra Moon files or by an older version";
    } else {
      const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      std::string error;
      if (learnsets::ParseFile(text, "learnsets_gen4.txt", raw, error)) {
        sGen4Source = "the pack's learnsets_gen4.txt (from the player's Battle Revolution disc)";
        return true;
      }
      why = error;
    }
  }
  sGen4Source = "the built-in Diamond / Pearl table (" + why + ")";
  return learnsets::BuiltIn(4, raw);
}
bool RawLists(int gen, std::vector<learnsets::Raw>& raw, std::string* why) {
  if (gen == 4) return Gen4Lists(raw);
  if (gen >= 5 && gen <= 6) return learnsets::BuiltIn(gen, raw);
  if (gen == 7) return Gen7Lists(raw);
  if (why) *why = "no level-up lists for generation " + std::to_string(gen);
  return false;
}
}

bool LearnsetsAvailable(int gen, std::string* why) {
  if (gen >= 4 && gen <= 7) return true;
  if (why) *why = "no level-up lists for generation " + std::to_string(gen);
  return false;
}

bool LoadLearnsets(int gen, learnsets::Lists& out, std::string* why) {
  std::vector<learnsets::Raw> raw;
  if (!RawLists(gen, raw, why)) return false;
  out = learnsets::BuildAll(raw, learnsets::Moves{xd::gen4::Loaded(), xd::gen57::Loaded()});
  return true;
}

void PrepareLearnsets(int gen, std::vector<engine::mods::DataModFile>& files) {
  sLearnsets = 3;
  if (gen < 4) return;
  learnsets::Lists lists;
  std::string why;
  if (!LoadLearnsets(gen, lists, &why)) {
    std::fprintf(stderr, "[rules] gen %d level-up moves: NOT used, the game's own lists stay (%s)\n", gen, why.c_str());
    return;
  }
  const std::vector<engine::mods::DataModFile> packs = files;
  std::string pokemon;
  int n = 0, cut = 0;
  for (const auto& [national, row] : lists) {
    const uint16_t gameRow = learnsets::GameRow(static_cast<uint16_t>(national));
    const std::string name = learnsets::Name(static_cast<uint16_t>(national));
    if (gameRow == 0 && !PackHas(packs, name)) continue;
    if (row.empty()) continue;
    std::string lv, mv;
    for (int k = 0; k < learnsets::kMaxEntries; k++) {
      const bool have = k < static_cast<int>(row.size());
      lv += std::string(k ? ", " : "") + std::to_string(have ? row[k].first : 0);
      mv += std::string(k ? ", " : "") + std::to_string(have ? row[k].second : 0);
    }
    pokemon += std::string(pokemon.empty() ? "" : ",\n") + "  \"" + (gameRow != 0 ? "#" + std::to_string(gameRow) : name) + "\": {\"waza.level\": [" + lv +
               "], \"waza.dataId\": [" + mv + "]}";
    n++;
    if (row.size() == static_cast<size_t>(learnsets::kMaxEntries)) cut++;
  }
  engine::mods::DataModFile f;
  f.mod = "gen_learnsets";
  f.builtIn = true;
  f.modName = "Level-up moves";
  f.label = "gen_learnsets/gen" + std::to_string(gen) + ".json";
  f.text = "{\n \"_note\": \"made by the port (games/xd/src/gen_rules.cpp): the level-up moves of generation " + std::to_string(gen) +
           (gen == 7 ? " from " + sGen7Source : gen == 4 ? " from " + sGen4Source : " from public data (tools/gen_learnsets.py)") + "\",\n \"pokemon\": {\n" + pokemon +
           "\n }\n}\n";
  files.push_back(std::move(f));
  sLearnsets = gen;
  std::fprintf(stderr, "[rules] gen %d level-up moves: %d species rows (%d at the 20-entry limit), source: %s\n", gen, n, cut,
               gen == 7 ? sGen7Source.c_str() : gen == 4 ? sGen4Source.c_str() : "built in");
}

uint32_t ParalysisSpeed(void* fop, uint32_t speed) {
  if (fop == nullptr || Gen() < 7 || fightOutPokemonIsJoutaiDataId(fop, 5) != 1) return speed;
  if (fightOutPokemonGetTokuseiDataId(fop) == kQuickFeet) return speed;
  Note("paralysed Speed halved, not quartered", static_cast<int>(speed), static_cast<int>(speed * 2));
  return speed * 2;
}

int32_t DamageRules(void* attacker, void* defender, uint16_t waza, uint16_t type, int32_t damage) {
  const int g = Gen();
  if (g < 4 || attacker == nullptr || defender == nullptr || damage <= 2) return damage;
  if (g >= 6 && fightWaza_GetCritical(fightOutPokemon_GetFightWazaPtr(attacker)) == 2) {
    const int32_t was = damage;
    damage = Scale(damage, 3, 4);
    Note("critical hit x1.5 instead of x2", was, damage);
  }
  if (fightFloorGetNowTenkouDataId(nullptr, 1) == 3 &&
      (fightOutPokemonGetZokuseiDataId(defender, 0) == 5 || fightOutPokemonGetZokuseiDataId(defender, 1) == 5)) {
    PortXD_SplitCheckDarkWaza(waza);
    if (PortXD_SplitTypeKind(type) == 2) {
      const int32_t was = damage;
      damage = Scale(damage, 2, 3);
      Note("sandstorm: Rock Pokemon's Sp. Def x1.5", was, damage);
    }
  }
  return damage;
}

void SetCritTable() {
  static const uint8_t k3[5] = {16, 8, 4, 3, 2}, k6[5] = {16, 8, 2, 1, 1}, k7[5] = {24, 8, 2, 1, 1};
  static int last = -1;
  const int g = Gen();
  if (g == last) return;
  last = g;
  const uint8_t* t = g >= 7 ? k7 : g == 6 ? k6 : k3;
  for (uint16_t i = 0; i < 5; i++) {
    if (auto* p = static_cast<uint8_t*>(fightWazaCriticalDataBiosGetPtr(i))) *p = t[i];
  }
  if (g >= 6) std::fprintf(stderr, "[rules] gen %d: critical hit table 1 in %u / %u / %u / %u / %u\n", g, t[0], t[1], t[2], t[3], t[4]);
}

void AbilityWeatherTimed() {
  if (Gen() < 6) return;
  static const uint16_t kStates[3][2] = {{0x4F, 0x54}, {0x50, 0x55}, {0x51, 0x56}};
  for (const auto& st : kStates) {
    if (fightFloorIsJoutaiDataId(nullptr, st[0]) != 1) continue;
    fightFloorInitJoutaiDataId(nullptr, st[0]);
    fightFloorWriteJoutaiDataId(nullptr, st[1], 0);
    fightFloorSetNowKaisuuJoutaiDataId(nullptr, st[1], 0);
    Note("weather from an ability now lasts 5 turns", st[0], st[1]);
  }
}

bool StatusImmune(void* fop, uint8_t effect) {
  if (fop == nullptr || Gen() < 6) return false;
  if ((effect & 0x3F) == 5 && fightOutPokemonIsZokuseiDataId(fop, 13) == 1) {
    Note("Electric Pokemon cannot be paralysed", 5, 0);
    return true;
  }
  return false;
}
bool PowderImmune(void* fop, uint16_t move) {
  if (fop == nullptr || Gen() < 6) return false;
  if (move != 77 && move != 78 && move != 79 && move != 147 && move != 178) return false;
  if (fightOutPokemonIsZokuseiDataId(fop, 12) != 1) return false;
  Note("Grass Pokemon are not affected by powder moves", move, 0);
  return true;
}
bool TrapImmune(void* fop) {
  return fop != nullptr && Gen() >= 6 && fightOutPokemonIsZokuseiDataId(fop, 7) == 1;
}

int32_t BurnDamage(void* fop, uint16_t divisor) {
  if (fop == nullptr || Gen() < 7) return -1;
  const int32_t d = fightOutPokemonMaxHpWaruValue(fop, divisor);
  return d < 1 ? 1 : d;
}

}

namespace xd::gennum {
#include "data/gen_numbers_data.inc"
#include "data/gen_abilities_data.inc"
const AbilityTable* AbilitiesOf(int gen) {
  for (const AbilityTable& t : kAbilityTables) {
    if (t.gen == gen) return &t;
  }
  return nullptr;
}
const GenTable* Table(int gen) {
  for (const GenTable& t : kTables) {
    if (t.gen == gen) return &t;
  }
  return nullptr;
}
}
