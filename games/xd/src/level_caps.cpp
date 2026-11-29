#include "xd_battles_won.h"
#include "xd_challenges.h"

#include "data/xd_data_mods.h"

#include <data_mods.h>
#include <gs_formats.h>
#include <port_disc.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;

extern "C" {
void* fightEncountDataBiosGetPtr(u16 id);
u16 fightEncountDataBiosGetFightTrainerDataId(void* data, u8 index);
u16 fightEncountDataBiosGetFightDeckGrpId(void* data, u8 index);
u32 fightEncountDataBiosGetFightKind(void* data);
u32 getDeckResourceID(u8 kind);
u16* GSmsgGetGSchar(u32 key);
extern u32* fight_encount_data_number;
void PortXD_ReadTrainerLevels(void);
}

namespace {
namespace em = engine::mods;

struct Deck {
  uint16_t resource;
  std::string file;
  std::vector<uint8_t> maxLevel;
  std::vector<uint16_t> name;
  std::vector<std::vector<uint8_t>> levels;
};
std::vector<Deck> sDecks;
bool sRead = false;

constexpr int kCapOffset = 0;

struct Boss {
  u32 after;
  u16 battles[4];
};
const Boss kBosses[] = {
    {100, {224}},
    {270, {235}},
    {350, {268}},
    {480, {278}},
    {490, {289}},
    {580, {306}},
    {680, {326, 327, 329}},
    {730, {330}},
    {751, {349, 441}},
    {770, {336}},
    {800, {347}},
    {810, {349, 441}},
    {860, {367}},
    {900, {375}},
    {900, {393}},
    {940, {396}},
    {940, {395}},
    {940, {398}},
    {960, {401, 402}},
};
constexpr bool kCapNeverFalls = true;

enum class CapRule { kTop, kSolo, kAce, kNoCarry };
constexpr CapRule kCapRule = CapRule::kTop;
constexpr int kAceGap = 3;
constexpr int kMinBossLevel = 5;

const em::DataField* FieldOf(const em::DataTable& t, const char* name) {
  for (const em::DataField& f : t.fields) {
    if (f.name == name) return &f;
  }
  return nullptr;
}

}

extern "C" void PortXD_ReadTrainerLevels(void) {
  sRead = true;
  sDecks.clear();
  size_t size = 0;
  uint8_t* archive = PortDisc_ReadFile("deck_archive.fsys", &size);
  FsysArchive fsys;
  if (archive == nullptr || !Fsys_Open(archive, size, &fsys)) {
    std::fprintf(stderr, "[level cap] the disc's trainer data (deck_archive.fsys) could not be read: no level caps this run\n");
    PortDisc_Free(archive);
    return;
  }
  std::map<std::string, std::vector<uint8_t>> files;
  std::map<std::string, uint16_t> resources;
  const em::EntryReader read = [&](const std::string& a, const std::string& entry, std::vector<uint8_t>& out) {
    if (a != "deck_archive.fsys") return false;
    if (const auto it = files.find(entry); it != files.end()) {
      out = it->second;
      return true;
    }
    for (uint32_t i = 0; i < fsys.count; i++) {
      FsysEntry e;
      if (!Fsys_Entry(&fsys, i, &e)) continue;
      if ((e.fullName == nullptr || entry != e.fullName) && (e.name == nullptr || entry != e.name)) continue;
      uint32_t n = 0;
      uint8_t* p = Fsys_Extract(&fsys, i, &n);
      if (p == nullptr) return false;
      out.assign(p, p + n);
      std::free(p);
      files[entry] = out;
      resources[entry] = e.id;
      return true;
    }
    return false;
  };
  em::DataCatalog catalog;
  xd::data::AddDeckTables(read, catalog);
  const em::DataTable* shadows = catalog.FindTable("darkpokemon_shadow");
  const em::DataField* shadowDeck = shadows != nullptr ? FieldOf(*shadows, "deckPokemonID") : nullptr;
  auto bytesOf = [&](const em::DataTable& t, uint32_t entry) -> const uint8_t* {
    if (t.places.empty() || entry >= t.count) return nullptr;
    const auto it = files.find(t.places[0].entry);
    const size_t at = t.places[0].offset + static_cast<size_t>(entry) * t.entrySize;
    return it != files.end() && at + t.entrySize <= it->second.size() ? it->second.data() + at : nullptr;
  };
  for (const em::DataTable& trainers : catalog.tables) {
    const std::string suffix = "_trainers";
    if (trainers.name.size() <= suffix.size() || trainers.name.compare(trainers.name.size() - suffix.size(), suffix.size(), suffix) != 0) continue;
    const em::DataTable* pokemon = catalog.FindTable(trainers.name.substr(0, trainers.name.size() - suffix.size()) + "_pokemon");
    const em::DataField* team = FieldOf(trainers, "pokemonDataID");
    const em::DataField* flags = FieldOf(trainers, "darkPokemonFlags");
    const em::DataField* name = FieldOf(trainers, "trainerName");
    const em::DataField* level = pokemon != nullptr ? FieldOf(*pokemon, "level") : nullptr;
    if (team == nullptr || flags == nullptr || name == nullptr || level == nullptr || trainers.places.empty()) continue;
    Deck deck;
    deck.file = trainers.places[0].entry;
    deck.resource = resources[deck.file];
    for (uint32_t t = 0; t < trainers.count; t++) {
      const uint8_t* tr = bytesOf(trainers, t);
      uint8_t best = 0;
      std::vector<uint8_t> all;
      for (uint32_t k = 0; tr != nullptr && k < team->count; k++) {
        uint32_t id = em::ReadDataField(tr, *team, k);
        if (id == 0) continue;
        if ((em::ReadDataField(tr, *flags, 0) >> k & 1u) != 0) {
          const uint8_t* s = shadows != nullptr && shadowDeck != nullptr ? bytesOf(*shadows, id) : nullptr;
          id = s != nullptr ? em::ReadDataField(s, *shadowDeck, 0) : 0;
        }
        const uint8_t* p = id != 0 ? bytesOf(*pokemon, id) : nullptr;
        if (p != nullptr) {
          const uint8_t l = static_cast<uint8_t>(em::ReadDataField(p, *level, 0));
          best = std::max(best, l);
          if (l != 0) all.push_back(l);
        }
      }
      std::sort(all.begin(), all.end(), [](uint8_t a, uint8_t b) { return a > b; });
      deck.maxLevel.push_back(best);
      deck.levels.push_back(std::move(all));
      deck.name.push_back(tr != nullptr ? static_cast<uint16_t>(em::ReadDataField(tr, *name, 0)) : 0);
    }
    sDecks.push_back(std::move(deck));
  }
  if (sDecks.empty() || std::getenv("XD_LEVEL_CAP_LOG") != nullptr) {
    FsysEntry e = {};
    std::fprintf(stderr, "[level cap] trainer data read: %u files in deck_archive.fsys (the first: %s / %s), %zu tables, %zu sets of trainers\n",
                 fsys.count, fsys.count != 0 && Fsys_Entry(&fsys, 0, &e) && e.name != nullptr ? e.name : "?",
                 e.fullName != nullptr ? e.fullName : "?", catalog.tables.size(), sDecks.size());
  }
  PortDisc_Free(archive);
}

namespace xd::challenges {

namespace {
const Deck* DeckOfGroup(u32 group) {
  const uint16_t resource = static_cast<uint16_t>(getDeckResourceID(static_cast<u8>(group)) >> 16);
  for (const Deck& d : sDecks) {
    if (d.resource == resource && resource != 0) return &d;
  }
  return nullptr;
}

std::string Text(u32 key) {
  const u16* t = key != 0 ? GSmsgGetGSchar(key) : nullptr;
  std::string out;
  for (int n = 0; t != nullptr && n < 40 && t[n] != 0 && t[n] != 0xFFFF; n++) {
    out += t[n] >= 0x20 && t[n] < 0x7F ? static_cast<char>(t[n]) : '?';
  }
  return out;
}
}

bool BattleTeams(unsigned battle, std::vector<const std::vector<uint8_t>*>* teams, std::string* who) {
  if (fight_encount_data_number == nullptr || battle == 0 || battle >= *fight_encount_data_number) return false;
  void* d = fightEncountDataBiosGetPtr(static_cast<u16>(battle));
  if (d == nullptr) return false;
  const Deck* decks[4] = {};
  u32 trainers[4] = {};
  for (u8 i = 0; i < 4; i++) {
    const u32 group = fightEncountDataBiosGetFightDeckGrpId(d, i);
    trainers[i] = fightEncountDataBiosGetFightTrainerDataId(d, i);
    decks[i] = group != 0 && trainers[i] != 0 ? DeckOfGroup(group) : nullptr;
    if (decks[i] != nullptr && trainers[i] >= decks[i]->maxLevel.size()) decks[i] = nullptr;
  }
  const int perSide = trainers[2] != 0 || trainers[3] != 0 ? 2 : 1;
  for (int i = 0; i < 4; i++) {
    if (decks[i] == nullptr) continue;
    const bool opponent = i >= perSide && i < 2 * perSide;
    if (who != nullptr) {
      std::string all;
      for (uint8_t l : decks[i]->levels[trainers[i]]) all += (all.empty() ? "" : ",") + std::to_string(l);
      *who += (who->empty() ? "" : " + ") + Text(decks[i]->name[trainers[i]]) + " (place " + std::to_string(i) +
              (opponent ? ", opponent, " : ", player's side, ") + decks[i]->file + " #" + std::to_string(trainers[i]) + ", level " +
              std::to_string(decks[i]->maxLevel[trainers[i]]) + (all.empty() ? "" : " [" + all + "]") + ")";
    }
    if (opponent && teams != nullptr) teams->push_back(&decks[i]->levels[trainers[i]]);
  }
  return true;
}

int BattleMaxLevel(unsigned battle, std::string* who) {
  std::vector<const std::vector<uint8_t>*> teams;
  if (!BattleTeams(battle, &teams, who)) return 0;
  int best = 0;
  for (const auto* t : teams) {
    if (!t->empty()) best = std::max<int>(best, t->front());
  }
  return best;
}

namespace {
CapRule ActiveRule() {
  static int rule = -1;
  if (rule == -2 || (rule == -1 && (std::getenv("XD_LEVEL_CAP_RULE") == nullptr || *std::getenv("XD_LEVEL_CAP_RULE") == 0))) {
    rule = -2;
    return Active("level_cap_solo") ? CapRule::kSolo : kCapRule;
  }
  if (rule < 0) {
    rule = static_cast<int>(kCapRule);
    if (const char* e = std::getenv("XD_LEVEL_CAP_RULE"); e != nullptr && *e != 0) {
      if (std::strcmp(e, "top") == 0) rule = static_cast<int>(CapRule::kTop);
      else if (std::strcmp(e, "solo") == 0) rule = static_cast<int>(CapRule::kSolo);
      else if (std::strcmp(e, "ace") == 0) rule = static_cast<int>(CapRule::kAce);
      else if (std::strcmp(e, "nocarry") == 0) rule = static_cast<int>(CapRule::kNoCarry);
      else std::fprintf(stderr, "[level cap] XD_LEVEL_CAP_RULE=%s not known (top, solo, ace, nocarry): the default rule\n", e);
      std::fprintf(stderr, "[level cap] rule (XD_LEVEL_CAP_RULE): %s\n", e);
    }
  }
  return static_cast<CapRule>(rule);
}

std::vector<int> OpponentLevels(unsigned battle) {
  std::vector<const std::vector<uint8_t>*> teams;
  std::vector<int> all;
  if (!BattleTeams(battle, &teams, nullptr)) return all;
  for (const auto* t : teams) all.insert(all.end(), t->begin(), t->end());
  std::sort(all.begin(), all.end(), [](int a, int b) { return a > b; });
  return all;
}

int BattleLevel(unsigned battle, CapRule rule) {
  const std::vector<int> all = OpponentLevels(battle);
  if (all.empty()) return 0;
  if (rule == CapRule::kAce && all.size() >= 2 && all[0] - all[1] > kAceGap) return all[1] + kAceGap;
  return all[0];
}

int BossLevel(const Boss& b, unsigned* from, CapRule rule) {
  int level = 0;
  for (u16 battle : b.battles) {
    const int l = battle != 0 ? BattleLevel(battle, rule) : 0;
    if (l > level) {
      level = l;
      if (from != nullptr) *from = battle;
    }
  }
  return level;
}
int BossLevel(const Boss& b, unsigned* from) { return BossLevel(b, from, ActiveRule()); }

bool TooLow(const Boss& b) {
  const int level = BossLevel(b, nullptr, CapRule::kTop);
  return level > 0 && level < kMinBossLevel;
}

bool Carried(size_t i, CapRule rule) {
  const size_t count = sizeof kBosses / sizeof kBosses[0];
  if (!kCapNeverFalls || TooLow(kBosses[i])) return false;
  if (rule == CapRule::kSolo || rule == CapRule::kAce) {
    unsigned battle = 0;
    BossLevel(kBosses[i], &battle, CapRule::kTop);
    if (OpponentLevels(battle).size() == 1) return false;
  }
  if (rule == CapRule::kNoCarry && i > 0 && i + 1 < count) {
    const int level = BossLevel(kBosses[i], nullptr, CapRule::kTop);
    const int prev = BossLevel(kBosses[i - 1], nullptr, CapRule::kTop);
    const int next = BossLevel(kBosses[i + 1], nullptr, CapRule::kTop);
    if (prev > 0 && next > 0 && level > prev + kAceGap && level > next + kAceGap) return false;
  }
  return true;
}

bool AllWon(const Boss& b) {
  for (u16 battle : b.battles) {
    if (battle != 0 && !xd::battles::Won(battle)) return false;
  }
  return true;
}
}

int LevelCapAt(unsigned story, unsigned* bossBattle) {
  if (bossBattle != nullptr) *bossBattle = 0;
  const bool wonKnown = xd::battles::Complete();
  const CapRule rule = ActiveRule();
  int before = 0;
  const size_t count = sizeof kBosses / sizeof kBosses[0];
  for (size_t i = 0; i < count; i++) {
    const Boss& b = kBosses[i];
    if (TooLow(b)) continue;
    unsigned from = 0;
    int level = BossLevel(b, &from, rule);
    if (story >= b.after || (wonKnown && AllWon(b))) {
      if (Carried(i, rule)) before = std::max(before, level);
      continue;
    }
    if (bossBattle != nullptr) *bossBattle = from;
    if (level <= 0) return 100;
    if (!wonKnown) {
      for (size_t k = i + 1; k < count && kBosses[k].after == b.after; k++) {
        if (TooLow(kBosses[k])) continue;
        const int l = BossLevel(kBosses[k], nullptr, rule);
        if (l <= 0) return 100;
        level = std::max(level, l);
      }
    }
    return std::clamp(std::max(level, before) + kCapOffset, 1, 100);
  }
  return 100;
}

void LogLevelCaps() {
  if (!sRead) std::fprintf(stderr, "[level cap] the trainer data was not read at start-up\n");
  const char* env = std::getenv("XD_LEVEL_CAP_LOG");
  if (env != nullptr && std::strcmp(env, "battles") == 0 && fight_encount_data_number != nullptr) {
    for (const Deck& d : sDecks) {
      std::fprintf(stderr, "[level cap] trainer data %s (resource 0x%04X): %zu trainers\n", d.file.c_str(), d.resource, d.maxLevel.size());
    }
    for (u8 group = 1; group <= 7; group++) {
      std::fprintf(stderr, "[level cap] deck group %u is resource 0x%04X\n", group, getDeckResourceID(group) >> 16);
    }
    for (u32 i = 1; i < *fight_encount_data_number; i++) {
      std::string who;
      const int level = BattleMaxLevel(i, &who);
      if (!who.empty()) {
        std::fprintf(stderr, "[level cap] battle %u kind %u: highest level %d: %s\n", i,
                     fightEncountDataBiosGetFightKind(fightEncountDataBiosGetPtr(static_cast<u16>(i))), level, who.c_str());
      }
    }
  }
  u32 from = 0;
  int before = 0;
  const Boss* previous = nullptr;
  for (size_t i = 0; i < sizeof kBosses / sizeof kBosses[0]; i++) {
    const Boss& b = kBosses[i];
    std::string who;
    for (u16 battle : b.battles) {
      if (battle == 0) continue;
      std::string one;
      BattleMaxLevel(battle, &one);
      who += (who.empty() ? "battle " : "; battle ") + std::to_string(battle) + ": " + (one.empty() ? "trainers not known" : one);
    }
    if (TooLow(b)) {
      std::fprintf(stderr, "[level cap] (skipped, below level %d: not a real boss battle in this data: %s)\n", kMinBossLevel, who.c_str());
      continue;
    }
    const int level = BossLevel(b, nullptr);
    const int cap = level <= 0 ? 100 : std::clamp((kCapNeverFalls ? std::max(level, before) : level) + kCapOffset, 1, 100);
    if (previous != nullptr && previous->after == b.after) {
      std::fprintf(stderr, "[level cap] ... then, once that battle is won: cap %d (%s)\n", cap, who.c_str());
    } else {
      std::fprintf(stderr, "[level cap] story %u to %u: cap %d (%s)\n", from, b.after - 1, cap, who.c_str());
    }
    if (Carried(i, ActiveRule())) before = std::max(before, level);
    from = b.after;
    previous = &b;
  }
  std::fprintf(stderr, "[level cap] story %u on: no cap\n", from);
  const size_t count = sizeof kBosses / sizeof kBosses[0];
  const CapRule rules[4] = {CapRule::kTop, CapRule::kSolo, CapRule::kAce, CapRule::kNoCarry};
  int carry[4] = {0, 0, 0, 0};
  std::fprintf(stderr, "[level cap] compare: boss | battle | opponents' levels | cap top | solo | ace | nocarry (gap %d)\n", kAceGap);
  for (size_t i = 0; i < count; i++) {
    unsigned battle = 0;
    BossLevel(kBosses[i], &battle, CapRule::kTop);
    std::string levels;
    for (int l : OpponentLevels(battle)) levels += (levels.empty() ? "" : ",") + std::to_string(l);
    if (TooLow(kBosses[i])) {
      std::fprintf(stderr, "[level cap] compare: %zu | %u | %s | skipped (below level %d)\n", i + 1, battle, levels.c_str(), kMinBossLevel);
      continue;
    }
    int caps[4];
    std::string kept;
    for (int r = 0; r < 4; r++) {
      const int level = BossLevel(kBosses[i], nullptr, rules[r]);
      caps[r] = level <= 0 ? 100 : std::clamp(std::max(level, carry[r]) + kCapOffset, 1, 100);
      if (Carried(i, rules[r])) carry[r] = std::max(carry[r], level);
      else kept += kept.empty() ? " (once beaten, not holding the cap up under:" : "";
      if (!Carried(i, rules[r])) kept += std::string(" ") + (r == 0 ? "top" : r == 1 ? "solo" : r == 2 ? "ace" : "nocarry");
    }
    if (!kept.empty()) kept += ")";
    std::fprintf(stderr, "[level cap] compare: %zu | %u | %s | %d | %d | %d | %d%s\n", i + 1, battle, levels.c_str(), caps[0], caps[1],
                 caps[2], caps[3], kept.c_str());
  }
  if (!xd::battles::Complete()) {
    std::fprintf(stderr, "[level cap] this playthrough's won battles are not known from its start: bosses that share a "
                         "story point count together (the highest level among them)\n");
  }
}

}
