#include "xd_randomizer.h"
#include "xd_learnsets.h"
#include "xd_gen7_learners.h"
#include "json.h"
#include "xd_spare.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <numeric>
#include <set>
#include <tuple>

namespace em = engine::mods;
namespace er = engine::randomizer;

namespace xd::randomizer {

namespace {

constexpr uint32_t kAbilityWonderGuard = 25, kAbilityForecast = 59;
struct PackAbility {
  std::string name;
  bool effect = false;
};
std::map<uint32_t, PackAbility> gPackAbilities;
constexpr uint32_t kFirstPackAbility = 124;
constexpr uint32_t kGen4AbilityNoEffect = 77, kGen4AbilityMultitype = 121, kGen4AbilityFlowerGift = 122;
constexpr uint32_t kNationalLugia = 249;
constexpr uint32_t kNationalLast = 386, kNationalLastGen4 = 493, kNationalLastGen57 = 807;
constexpr uint32_t kMoveStruggle = 165;
constexpr uint32_t kItemKindTm = 4;
constexpr uint32_t kMoveEffectOhko = 38;
constexpr uint32_t kMaxLevel = 100;
constexpr uint32_t kNatureCount = 25;
const char* const kNatureNames[kNatureCount] = {"Hardy",   "Lonely", "Brave", "Adamant", "Naughty", "Bold",    "Docile", "Relaxed", "Impish",
                                                "Lax",     "Timid",  "Hasty", "Serious", "Jolly",   "Naive",   "Modest", "Mild",    "Quiet",
                                                "Bashful", "Rash",   "Calm",  "Gentle",  "Sassy",   "Careful", "Quirky"};
constexpr uint32_t kLevelPercents[] = {0, 10, 20, 30, 50, 0, 75, 100};
constexpr uint32_t kLevelsByStrength = 5;

er::Schema MakeSchema() {
  er::Schema s;
  s.prefix = "XDR";
  s.version = 16;
  const std::vector<std::string> onOff = {"off", "on"};
  s.switches = {
      {"wild", "Randomize Poke Spot Pokemon", onOff},
      {"wild.similar", "Poke Spots: similar strength (BST)", onOff},
      {"trainers", "Randomize trainers' Pokemon (story)", onOff},
      {"trainers.similar", "Trainers: similar strength (BST)", onOff},
      {"trainers.moves", "Trainers: moves", {"kept", "natural (by level)"}},
      {"trainers.no_dupes", "Trainers: no duplicate species in one team", onOff},
      {"shadow", "Randomize which Pokemon are Shadow", onOff},
      {"shadow.similar", "Shadows: similar strength (BST)", onOff},
      {"shadow.keep_lugia", "Keep Shadow Lugia", onOff},
      {"items.ground", "Items on the ground", {"off", "random", "shuffle"}},
      {"abilities", "Randomize abilities", onOff},
      {"abilities.family", "Abilities: same within an evolution family", onOff},
      {"tm_compat", "Who can learn each TM", {"off", "random"}},
      {"legendaries", "Legendaries allowed", {"never", "only where the disc had one", "any"}},
      {"tm_moves", "Which move each TM teaches", {"off", "random", "random, no one-hit-KO moves"}, 2},
      {"trainer_levels", "Trainers' Pokemon: levels", {"kept", "+10%", "+20%", "+30%", "+50%", "matched to the new Pokemon's strength", "+75%", "+100%"}, 3},
      {"trainer_items", "Trainers' Pokemon: held items", {"kept", "random", "none"}, 3},
      {"trainer_natures", "Trainers' Pokemon: natures", {"kept", "random"}, 3},
      {"shops", "Poke Mart stock", {"off", "shuffled", "everyday goods", "anything"}, 4},
      {"tutor_moves", "Move tutor's moves", {"off", "random", "random, no one-hit-KO moves"}, 4},
      {"wild.scope", "Poke Spots: scope", {"each spot its own", "same swap everywhere"}, 4},
      {"wild.types", "Poke Spots: keep the type theme", {"off", "similar types"}, 4},
      {"wild_levels", "Poke Spot Pokemon: levels", {"kept", "+10%", "+20%", "+30%", "+50%"}, 4},
      {"gen4", "Include Gen 4 Pokemon", onOff, 5},
      {"starter", "Randomize the starter", onOff, 6},
      {"starter.choice", "Starter: choice", {"random", "pick 1 of 3", "Eevee family only"}, 6},
      {"starter.similar", "Starter: similar strength to Eevee", {"on", "off"}, 6},
      {"starter.moves", "Starter: moves", {"natural (by level)", "kept"}, 6},
      {"gen57", "Include Gen 5-7 Pokemon", onOff, 7},
      {"items.named", "Items on the ground (random): only items that have a name", onOff, 8},
      {"battles_mt", "Randomize Mt. Battle's teams", onOff, 9},
      {"battles_colosseum", "Randomize the Orre Colosseum's teams", onOff, 9},
      {"battle_similar", "Other battles: similar strength", {"on", "off"}, 9},
      {"battle_moves", "Other battles: moves", {"natural (by level)", "kept"}, 9},
      {"gens_1", "Generation 1 Pokemon", {"used", "left out"}, 9},
      {"gens_2", "Generation 2 Pokemon", {"used", "left out"}, 9},
      {"gens_3", "Generation 3 Pokemon", {"used", "left out"}, 9},
      {"gens_4", "Generation 4 Pokemon", {"used", "left out"}, 9},
      {"gens_5", "Generation 5 Pokemon", {"used", "left out"}, 9},
      {"gens_6", "Generation 6 Pokemon", {"used", "left out"}, 9},
      {"gens_7", "Generation 7 Pokemon", {"used", "left out"}, 9},
      {"abilities.all", "Abilities: the Gen 4-7 Pokemon too", {"disc Pokemon only", "every Pokemon"}, 9},
      {"abilities.rules", "Abilities: newer ones only with their rules", {"original rules only", "+ Gen 4 abilities", "+ Gen 4-7 abilities"}, 9},
      {"learnsets", "Level-up moves", {"the game's own", "Gen 5", "Gen 6", "Gen 7"}, 10},
      {"move_kinds_xg", "XG: random TM / tutor moves of every kind", onOff, 11},
      {"shadow.lugia_dex_order", "Keep Shadow Lugia: as codes before version 9 find it", onOff, 11},
      {"learnsets.gen4", "Level-up moves: Gen 4", onOff, 12},
      {"shadow.moves_cover", "Shadows: an own move under each Shadow move", onOff, 13},
      {"trainer_levels.shadows", "Trainers' Pokemon: levels: Shadow Pokemon too", onOff, 14},
      {"shadow.one_per_line", "Shadows: one species per evolution line", {"every species once", "one per evolution line"}, 15},
      {"moves.gen7", "TM / tutor moves: the packs' moves too, learnt as in Gen 7", onOff, 16},
  };
  return s;
}

class Tables {
public:
  Tables(const em::DataCatalog& c, const em::EntryReader& r) : cat_(c), read_(r) {}
  const em::DataTable* T(const std::string& name) const { return cat_.FindTable(name); }
  const em::DataField* F(const em::DataTable& t, const std::string& field) const {
    for (const em::DataField& f : t.fields) {
      if (f.name == field) return &f;
    }
    return nullptr;
  }
  bool Need(const std::string& table, std::initializer_list<const char*> fields, std::string& error) const {
    const em::DataTable* t = T(table);
    if (t == nullptr || t->places.empty()) {
      error = "table " + table + " not found on the disc";
      return false;
    }
    for (const char* f : fields) {
      if (F(*t, f) == nullptr) {
        error = "table " + table + " has no field " + f;
        return false;
      }
    }
    return true;
  }
  void UseGen4(const std::vector<Gen4Species>* g, uint32_t nationalLast = kNationalLastGen4) { gen4_ = g; nationalLast_ = nationalLast; }
  uint32_t NationalLast() const { return gen4_ != nullptr ? nationalLast_ : kNationalLast; }
  void SetXG(bool xg) { xg_ = xg; }
  void UseLearnsets(const xd::learnsets::Lists* l) { learnsets_ = l; }
  bool XG() const { return xg_; }
  void SetXGMoveKinds(bool on) { xgMoveKinds_ = on; }
  bool XGMoveKinds() const { return xgMoveKinds_; }
  bool Gen4() const { return gen4_ != nullptr; }
  void UseGen7Moves(std::map<uint32_t, const PackMove*> byRow, std::vector<std::pair<uint32_t, PackForm>> forms) {
    gen7_ = true;
    packMoves_ = std::move(byRow);
    forms_ = std::move(forms);
  }
  bool Gen7Moves() const { return gen7_; }
  const PackMove* PackMoveAt(uint32_t row) const {
    const auto it = packMoves_.find(row);
    return it != packMoves_.end() ? it->second : nullptr;
  }
  const std::map<uint32_t, const PackMove*>& PackMoves() const { return packMoves_; }
  const std::vector<std::pair<uint32_t, PackForm>>& PackForms() const { return forms_; }
  uint32_t DiscCount(const std::string& table) const {
    const em::DataTable* t = T(table);
    return t != nullptr ? t->count : 0;
  }
  const Gen4Species* Virtual(const std::string& table, uint32_t entry) const {
    if (gen4_ == nullptr || table != "pokemon_data") return nullptr;
    for (const Gen4Species& g : *gen4_) {
      if (g.id == entry) return &g;
    }
    return nullptr;
  }
  uint32_t Count(const std::string& table) const {
    const em::DataTable* t = T(table);
    if (gen4_ != nullptr && table == "pokemon_data" && t != nullptr) {
      uint32_t last = t->count;
      for (const Gen4Species& g : *gen4_) last = std::max(last, g.id + 1);
      return last;
    }
    return t != nullptr ? t->count : 0;
  }
  uint32_t Get(const std::string& table, uint32_t entry, const std::string& field, uint32_t element = 0) const {
    if (learnsets_ != nullptr && table == "pokemon_data" && (field == "waza.level" || field == "waza.dataId")) {
      const uint32_t national = Get(table, entry, "numPokemon");
      const auto it = learnsets_->find(national);
      const em::DataTable* pt = T(table);
      const bool discRow = pt != nullptr && entry < pt->count;
      if (it != learnsets_->end() && (!discRow || xd::learnsets::GameRow(static_cast<uint16_t>(national)) == entry)) {
        if (element >= it->second.size()) return 0;
        return field == "waza.level" ? it->second[element].first : it->second[element].second;
      }
    }
    const em::DataTable* t = T(table);
    if (gen7_ && table == "pokemon_data" && (field == "wazaMcn" || field == "teachWaza") && t != nullptr && entry >= t->count) {
      return 0xFFFFFFFFu;
    }
    if (t != nullptr && entry >= t->count) {
      if (const Gen4Species* g = Virtual(table, entry)) {
        if (field == "numZukan" || field == "numPokemon") return g->dex;
        if (field == "get") return g->catchRate;
        if (field == "basisStatus") return element < 6 ? g->stats[element] : 0;
        if (field == "zokuseiDataId") return element < 2 ? g->types[element] : 0;
        if (field == "tokuseiDataId") return element < 2 ? g->abilities[element] : 0;
        if (field == "sinka.pokemonDataId") return element < 5 ? g->evolves[element] : 0;
        if (field == "waza.level") return element < 20 ? g->level[element] : 0;
        if (field == "waza.dataId") return element < 20 ? g->move[element] : 0;
        return 0;
      }
    }
    if (t == nullptr || t->places.empty() || entry >= t->count) return 0;
    const em::DataField* f = F(*t, field);
    if (f == nullptr || element >= f->count) return 0;
    const em::DataPlace& p = t->places[0];
    auto key = std::make_pair(p.archive, p.entry);
    auto it = cache_.find(key);
    if (it == cache_.end()) {
      std::vector<uint8_t> bytes;
      if (!read_(p.archive, p.entry, bytes)) bytes.clear();
      it = cache_.emplace(key, std::move(bytes)).first;
    }
    const size_t at = p.offset + static_cast<size_t>(entry) * t->entrySize;
    if (at + t->entrySize > it->second.size()) return 0;
    return em::ReadDataField(it->second.data() + at, *f, element);
  }
  std::string Name(const std::string& list, uint32_t v) const {
    if (list == "move") {
      if (const PackMove* p = PackMoveAt(v)) return p->name;
    }
    if (list == "species") {
      if (const Gen4Species* g = Virtual("pokemon_data", v)) return g->name;
    }
    if (const em::NameList* l = cat_.FindList(list)) {
      for (const auto& [n, num] : l->names) {
        if (num == v) return n;
      }
    }
    return "#" + std::to_string(v);
  }
  std::string Text(uint32_t id) const {
    if (!cat_.text.read) return "";
    for (const em::DataPlace& p : cat_.text.places) {
      auto key = std::make_pair(p.archive, p.entry);
      auto it = cache_.find(key);
      if (it == cache_.end()) {
        std::vector<uint8_t> bytes;
        if (!read_(p.archive, p.entry, bytes)) bytes.clear();
        it = cache_.emplace(key, std::move(bytes)).first;
      }
      std::string out;
      if (p.offset < it->second.size() && cat_.text.read(it->second.data() + p.offset, it->second.size() - p.offset, id, out)) return out;
    }
    return "";
  }

private:
  const std::vector<Gen4Species>* gen4_ = nullptr;
  uint32_t nationalLast_ = kNationalLastGen4;
  bool xg_ = false;
  const xd::learnsets::Lists* learnsets_ = nullptr;
  bool xgMoveKinds_ = false;
  bool gen7_ = false;
  std::map<uint32_t, const PackMove*> packMoves_;
  std::vector<std::pair<uint32_t, PackForm>> forms_;
  const em::DataCatalog& cat_;
  const em::EntryReader& read_;
  mutable std::map<std::pair<std::string, std::string>, std::vector<uint8_t>> cache_;
};

std::string Field(const char* name, uint32_t element) { return std::string(name) + "[" + std::to_string(element) + "]"; }

struct Species {
  std::vector<uint32_t> pool;
  std::vector<uint32_t> bst;
  std::vector<bool> legendary;
  std::vector<uint32_t> family;
  std::vector<uint32_t> line;
  std::vector<uint32_t> national;
  std::vector<uint32_t> natno;
  uint32_t lugia = 0;
  uint32_t lugiaReal = 0;
};

bool ReadSpecies(const Tables& t, Species& sp, std::string& error) {
  if (!t.Need("pokemon_data", {"numZukan", "basisStatus", "sinka.pokemonDataId", "tokuseiDataId"}, error)) return false;
  const uint32_t n = t.Count("pokemon_data");
  sp.bst.assign(n, 0);
  sp.legendary.assign(n, false);
  sp.national.assign(n, 0);
  sp.natno.assign(n, 0);
  sp.family.resize(n);
  std::iota(sp.family.begin(), sp.family.end(), 0u);
  std::set<uint32_t> visitors;
  for (uint32_t i = 0; i < t.Count("esabapokemondata_EX"); i++) visitors.insert(t.Get("esabapokemondata_EX", i, "id"));
  if (t.Gen4()) {
    for (uint32_t s = 1; s < n; s++) {
      if (const Gen4Species* g = t.Virtual("pokemon_data", s)) sp.legendary[s] = g->legendary;
    }
  }
  if (const em::DataTable* lt = t.T("legendPokemonData"); lt != nullptr && !lt->fields.empty()) {
    for (uint32_t i = 0; i < lt->count; i++) {
      const uint32_t s = t.Get("legendPokemonData", i, lt->fields[0].name);
      if (s < n) sp.legendary[s] = true;
    }
  }
  std::set<uint32_t> seenNational;
  for (uint32_t s = 1; s < n; s++) {
    uint32_t total = 0;
    for (uint32_t k = 0; k < 6; k++) total += t.Get("pokemon_data", s, "basisStatus", k);
    sp.bst[s] = total;
    const uint32_t nat = t.Get("pokemon_data", s, "numZukan");
    sp.national[s] = nat;
    sp.natno[s] = t.Get("pokemon_data", s, "numPokemon");
    if (nat == kNationalLugia && sp.lugia == 0) sp.lugia = s;
    if (sp.natno[s] == kNationalLugia && sp.lugiaReal == 0) sp.lugiaReal = s;
    if (nat == 0 || nat > t.NationalLast() || total == 0 || visitors.count(s) != 0 || !seenNational.insert(nat).second) continue;
    sp.pool.push_back(s);
  }
  auto root = [&](uint32_t x) {
    while (sp.family[x] != x) x = sp.family[x] = sp.family[sp.family[x]];
    return x;
  };
  for (uint32_t s = 1; s < n; s++) {
    for (uint32_t k = 0; k < 5; k++) {
      const uint32_t to = t.Get("pokemon_data", s, "sinka.pokemonDataId", k);
      if (to == 0 || to >= n) continue;
      const uint32_t a = root(s), b = root(to);
      if (a != b) sp.family[std::max(a, b)] = std::min(a, b);
    }
  }
  for (uint32_t s = 0; s < n; s++) sp.family[s] = root(s);
  {
    std::vector<uint32_t> parent(n, 0), children(n, 0);
    for (uint32_t s = 1; s < n; s++) {
      for (uint32_t k = 0; k < 5; k++) {
        const uint32_t to = t.Get("pokemon_data", s, "sinka.pokemonDataId", k);
        if (to == 0 || to >= n || to == s) continue;
        children[s]++;
        if (parent[to] == 0) parent[to] = s;
      }
    }
    sp.line.resize(n);
    for (uint32_t s = 0; s < n; s++) {
      uint32_t x = s;
      for (uint32_t guard = 0; guard < 8 && parent[x] != 0 && children[parent[x]] == 1; guard++) x = parent[x];
      sp.line[s] = x;
    }
  }
  if (sp.pool.size() < 100) {
    error = "too few species found on the disc (" + std::to_string(sp.pool.size()) + ")";
    return false;
  }
  return true;
}

std::vector<uint32_t> NaturalMoves(const Tables& t, uint32_t species, uint32_t level) {
  std::vector<uint32_t> moves;
  for (uint32_t k = 0; k < 20; k++) {
    const uint32_t lv = t.Get("pokemon_data", species, "waza.level", k);
    const uint32_t mv = t.Get("pokemon_data", species, "waza.dataId", k);
    if (mv == 0) break;
    if (lv > level) break;
    moves.erase(std::remove(moves.begin(), moves.end(), mv), moves.end());
    moves.push_back(mv);
  }
  if (moves.size() > 4) moves.erase(moves.begin(), moves.end() - 4);
  moves.resize(4, 0);
  return moves;
}

std::vector<uint32_t> PoolFor(const Species& sp, bool allowLegendary) {
  std::vector<uint32_t> p;
  for (uint32_t s : sp.pool) {
    if (allowLegendary || !sp.legendary[s]) p.push_back(s);
  }
  return p;
}

uint32_t Pick(er::Rng& rng, const std::vector<uint32_t>& pool, const Species& sp, uint32_t old, bool similar,
              const std::vector<bool>* used) {
  if (similar && old < sp.bst.size() && sp.bst[old] != 0) return er::PickSimilar(rng, pool, sp.bst, sp.bst[old], 10, used);
  std::vector<uint32_t> free;
  for (uint32_t x : pool) {
    if (used == nullptr || !(*used)[x]) free.push_back(x);
  }
  const std::vector<uint32_t>& from = free.empty() ? pool : free;
  return from[rng.Below(static_cast<uint32_t>(from.size()))];
}

constexpr const char* kSpots[] = {"esabapokemondata_E1", "esabapokemondata_E2", "esabapokemondata_E3"};

bool SharesType(const Tables& t, uint32_t a, uint32_t b) {
  for (uint32_t i = 0; i < 2; i++) {
    for (uint32_t k = 0; k < 2; k++) {
      if (t.Get("pokemon_data", a, "zokuseiDataId", i) == t.Get("pokemon_data", b, "zokuseiDataId", k)) return true;
    }
  }
  return false;
}

void Wild(const Tables& t, const Species& sp, const er::Settings& s, Result& r) {
  const auto& sc = GetSchema();
  er::Rng rng = er::Rng::Stream(s.seed, "wild");
  const auto pool = PoolFor(sp, s.Get(sc, "legendaries") == 2);
  const bool similar = s.Get(sc, "wild.similar") != 0, global = s.Get(sc, "wild.scope") != 0, types = s.Get(sc, "wild.types") != 0;
  std::vector<bool> usedEverywhere(sp.bst.size(), false);
  std::map<uint32_t, uint32_t> swap;
  for (const char* spot : kSpots) {
    std::vector<bool> usedHere(sp.bst.size(), false);
    std::vector<bool>& used = global ? usedEverywhere : usedHere;
    for (uint32_t i = 0; i < t.Count(spot); i++) {
      const uint32_t old = t.Get(spot, i, "id");
      if (old == 0) continue;
      uint32_t now = 0;
      if (const auto known = swap.find(old); global && known != swap.end()) {
        now = known->second;
      } else if (types) {
        std::vector<uint32_t> themed;
        for (uint32_t x : pool) {
          if (SharesType(t, old, x)) themed.push_back(x);
        }
        now = Pick(rng, themed.size() >= 3 ? themed : pool, sp, old, similar, &used);
      } else {
        now = Pick(rng, pool, sp, old, similar, &used);
      }
      swap[old] = now;
      used[now] = true;
      r.mod.Set(spot, i, "id", now);
      r.mod.spoiler.push_back(std::string("Poke Spot ") + spot + " #" + std::to_string(i) + ": " + t.Name("species", old) +
                              " -> " + t.Name("species", now));
    }
  }
}

struct StoryTeams {
  std::set<uint32_t> shadowEntries;
  std::vector<uint32_t> shadows;
  std::vector<std::vector<uint32_t>> normalTeams;
};

StoryTeams ReadTeams(const Tables& t) {
  StoryTeams st;
  std::set<uint32_t> seenShadow;
  const uint32_t pokemonCount = t.Count("story_pokemon");
  for (uint32_t tr = 0; tr < t.Count("story_trainers"); tr++) {
    const uint32_t flags = t.Get("story_trainers", tr, "darkPokemonFlags");
    std::vector<uint32_t> team;
    for (uint32_t k = 0; k < 6; k++) {
      const uint32_t id = t.Get("story_trainers", tr, "pokemonDataID", k);
      if (id == 0) continue;
      if (flags & (1u << k)) {
        if (id < t.Count("darkpokemon_shadow") && seenShadow.insert(id).second) {
          st.shadows.push_back(id);
          const uint32_t deck = t.Get("darkpokemon_shadow", id, "deckPokemonID");
          if (deck != 0 && deck < pokemonCount) st.shadowEntries.insert(deck);
        }
      } else if (id < pokemonCount) {
        team.push_back(id);
      }
    }
    st.normalTeams.push_back(team);
  }
  return st;
}

void SetMoves(const Tables& t, Result& r, uint32_t entry, uint32_t species, uint32_t level) {
  const auto moves = NaturalMoves(t, species, level);
  for (uint32_t k = 0; k < 4; k++) r.mod.Set("story_pokemon", entry, Field("wazaID", k), moves[k]);
}

void Trainers(const Tables& t, const Species& sp, const StoryTeams& st, const er::Settings& s, Result& r) {
  const auto& sc = GetSchema();
  er::Rng rng = er::Rng::Stream(s.seed, "trainers");
  const auto pool = PoolFor(sp, s.Get(sc, "legendaries") == 2);
  const bool similar = s.Get(sc, "trainers.similar") != 0, natural = s.Get(sc, "trainers.moves") == 1,
             noDupes = s.Get(sc, "trainers.no_dupes") != 0;
  std::set<uint32_t> done;
  for (size_t tr = 0; tr < st.normalTeams.size(); tr++) {
    std::vector<bool> used(sp.bst.size(), false);
    for (uint32_t e : st.normalTeams[tr]) {
      if (done.count(e)) used[t.Get("story_pokemon", e, "pokemonID")] = true;
    }
    for (uint32_t e : st.normalTeams[tr]) {
      if (done.count(e) != 0 || st.shadowEntries.count(e) != 0) continue;
      done.insert(e);
      const uint32_t old = t.Get("story_pokemon", e, "pokemonID");
      if (old == 0 || old >= sp.bst.size()) continue;
      const uint32_t now = Pick(rng, pool, sp, old, similar, noDupes ? &used : nullptr);
      used[now] = true;
      r.mod.Set("story_pokemon", e, "pokemonID", now);
      const uint32_t level = t.Get("story_pokemon", e, "level");
      if (natural) SetMoves(t, r, e, now, level);
      r.mod.spoiler.push_back("Trainer " + t.Name("story_trainer", static_cast<uint32_t>(tr)) + ": " + t.Name("species", old) +
                              " -> " + t.Name("species", now) + " (level " + std::to_string(level) + ")");
    }
  }
}

struct TeamEntry {
  uint32_t entry;
  uint32_t trainer;
};
std::vector<TeamEntry> NormalEntries(const Tables& t, const StoryTeams& st) {
  std::vector<TeamEntry> out;
  std::set<uint32_t> done;
  for (size_t tr = 0; tr < st.normalTeams.size(); tr++) {
    for (uint32_t e : st.normalTeams[tr]) {
      if (st.shadowEntries.count(e) != 0 || !done.insert(e).second) continue;
      if (t.Get("story_pokemon", e, "pokemonID") == 0) continue;
      out.push_back({e, static_cast<uint32_t>(tr)});
    }
  }
  return out;
}

uint32_t NowValue(const Tables& t, const Result& r, const std::string& table, uint32_t entry, const std::string& field) {
  const auto ti = r.mod.tables.find(table);
  if (ti != r.mod.tables.end()) {
    const auto ei = ti->second.find(entry);
    if (ei != ti->second.end()) {
      const auto fi = ei->second.find(field);
      if (fi != ei->second.end()) return fi->second;
    }
  }
  return t.Get(table, entry, field);
}

std::string TeamEntryName(const Tables& t, const Result& r, const TeamEntry& e) {
  return "Trainer " + t.Name("story_trainer", e.trainer) + ": " + t.Name("species", NowValue(t, r, "story_pokemon", e.entry, "pokemonID"));
}

uint32_t RaisedLevel(const Species& sp, const er::Settings& s, uint32_t old, uint32_t discSpecies, uint32_t species) {
  const uint32_t mode = s.Get(GetSchema(), "trainer_levels");
  uint32_t now = old;
  if (mode == kLevelsByStrength) {
    if (discSpecies < sp.bst.size() && species < sp.bst.size()) {
      now = er::LevelForStrength(old, sp.bst[discSpecies], sp.bst[species], kMaxLevel);
    }
  } else if (mode < std::size(kLevelPercents)) {
    now = er::ScaleLevel(old, kLevelPercents[mode], kMaxLevel);
  }
  return now;
}

void TrainerLevels(const Tables& t, const Species& sp, const StoryTeams& st, const er::Settings& s, Result& r) {
  const auto& sc = GetSchema();
  const bool natural = s.Get(sc, "trainers") != 0 && s.Get(sc, "trainers.moves") == 1;
  for (const TeamEntry& e : NormalEntries(t, st)) {
    const uint32_t old = t.Get("story_pokemon", e.entry, "level");
    if (old == 0) continue;
    const uint32_t discSpecies = t.Get("story_pokemon", e.entry, "pokemonID");
    const uint32_t species = NowValue(t, r, "story_pokemon", e.entry, "pokemonID");
    const uint32_t now = RaisedLevel(sp, s, old, discSpecies, species);
    if (now == old) continue;
    r.mod.Set("story_pokemon", e.entry, "level", now);
    if (natural && r.mod.tables["story_pokemon"][e.entry].count("pokemonID") != 0) SetMoves(t, r, e.entry, species, now);
    r.mod.spoiler.push_back(TeamEntryName(t, r, e) + " level " + std::to_string(old) + " -> " + std::to_string(now));
  }
}

uint32_t ShadowBattleLevel(const Tables& t, const Species& sp, const er::Settings& s, const Result& r, uint32_t deck) {
  const uint32_t old = t.Get("story_pokemon", deck, "level");
  if (old <= 1) return old;
  return RaisedLevel(sp, s, old, t.Get("story_pokemon", deck, "pokemonID"), NowValue(t, r, "story_pokemon", deck, "pokemonID"));
}

void ShadowLevels(const Tables& t, const Species& sp, const StoryTeams& st, const er::Settings& s, Result& r) {
  std::set<uint32_t> doneDeck;
  for (uint32_t id : st.shadows) {
    const uint32_t deck = t.Get("darkpokemon_shadow", id, "deckPokemonID");
    if (deck == 0 || deck >= t.Count("story_pokemon")) continue;
    const uint32_t oldBattle = t.Get("story_pokemon", deck, "level"), oldCaught = t.Get("darkpokemon_shadow", id, "playerLevel");
    const uint32_t newBattle = ShadowBattleLevel(t, sp, s, r, deck);
    if (newBattle == oldBattle) continue;
    if (doneDeck.insert(deck).second) r.mod.Set("story_pokemon", deck, "level", newBattle);
    const int64_t gap = static_cast<int64_t>(oldBattle) - static_cast<int64_t>(oldCaught);
    const uint32_t newCaught = static_cast<uint32_t>(std::clamp<int64_t>(static_cast<int64_t>(newBattle) - gap, 1, kMaxLevel));
    r.mod.Set("darkpokemon_shadow", id, "playerLevel", newCaught);
    r.mod.spoiler.push_back("Shadow #" + std::to_string(id) + " (" + t.Name("species", NowValue(t, r, "story_pokemon", deck, "pokemonID")) + "): level " + std::to_string(oldBattle) + " -> " +
                            std::to_string(newBattle) + ", once snagged " + std::to_string(oldCaught) + " -> " + std::to_string(newCaught));
  }
}

bool gItemNumbersByEntry = false;

uint32_t ItemEntry(const Tables& t, uint32_t item) {
  return item < t.Count("item_data_index") ? t.Get("item_data_index", item, "value") : 0;
}
bool NamedItem(const Tables& t, uint32_t item) {
  const uint32_t e = ItemEntry(t, item);
  return item != 0 && e != 0 && e < t.Count("item_data_prime") && t.Get("item_data_prime", e, "name") != 0;
}

std::vector<uint32_t> HeldItemPool(const Tables& t) {
  std::set<uint32_t> held;
  for (const char* deck : {"story_pokemon", "colosseum_pokemon", "hundred_pokemon", "imasugu_pokemon", "virtual_pokemon",
                           "bingo_pokemon", "sample_pokemon"}) {
    const em::DataTable* table = t.T(deck);
    if (table == nullptr || table->places.empty() || t.F(*table, "holdItem") == nullptr) continue;
    for (uint32_t i = 1; i < table->count; i++) {
      if (t.Get(deck, i, "pokemonID") != 0) held.insert(t.Get(deck, i, "holdItem"));
    }
  }
  std::vector<uint32_t> pool;
  const uint32_t itemCount = t.Count("item_data_prime");
  for (uint32_t item : held) {
    if (item == 0 || item >= itemCount || !NamedItem(t, item)) continue;
    const uint32_t e = ItemEntry(t, item);
    if (t.Get("item_data_prime", e, "important") != 0 || t.Get("item_data_prime", e, "itemSoubiDataId") == 0) continue;
    pool.push_back(item);
  }
  return pool;
}

bool TrainerItems(const Tables& t, const StoryTeams& st, const er::Settings& s, Result& r, std::string& error) {
  const uint32_t mode = s.Get(GetSchema(), "trainer_items");
  er::Rng rng = er::Rng::Stream(s.seed, "trainer_items");
  const std::vector<uint32_t> pool = mode == 1 ? HeldItemPool(t) : std::vector<uint32_t>{};
  if (mode == 1 && pool.size() < 5) {
    error = "too few held items found on the disc (" + std::to_string(pool.size()) + ")";
    return false;
  }
  for (const TeamEntry& e : NormalEntries(t, st)) {
    const uint32_t old = t.Get("story_pokemon", e.entry, "holdItem");
    const uint32_t now = mode == 1 ? pool[rng.Below(static_cast<uint32_t>(pool.size()))] : 0;
    r.mod.Set("story_pokemon", e.entry, "holdItem", now);
    if (now == old) continue;
    r.mod.spoiler.push_back(TeamEntryName(t, r, e) + " holds " + (now != 0 ? t.Name("item", now) : std::string("nothing")) +
                            " (was " + (old != 0 ? t.Name("item", old) : std::string("nothing")) + ")");
  }
  return true;
}

void TrainerNatures(const Tables& t, const StoryTeams& st, const er::Settings& s, Result& r) {
  er::Rng rng = er::Rng::Stream(s.seed, "trainer_natures");
  for (const TeamEntry& e : NormalEntries(t, st)) {
    if (t.Get("story_pokemon", e.entry, "randomSetting") != 0) continue;
    const uint32_t old = t.Get("story_pokemon", e.entry, "seikakuID");
    const uint32_t now = rng.Below(kNatureCount);
    r.mod.Set("story_pokemon", e.entry, "seikakuID", now);
    if (now == old) continue;
    r.mod.spoiler.push_back(TeamEntryName(t, r, e) + " nature " + kNatureNames[now] + " (was " +
                            (old < kNatureCount ? kNatureNames[old] : "?") + ")");
  }
}

uint32_t lugiaOf(const Species& sp, const er::Settings& s) {
  return GetSchema().CodeVersion(s) >= 9 && s.Get(GetSchema(), "shadow.lugia_dex_order") == 0 ? sp.lugiaReal : sp.lugia;
}

uint32_t ShadowSlotsOf(const Tables& t, uint32_t row) {
  uint32_t needed = 0;
  for (uint32_t k = 0; k < 4; k++) {
    if (t.Get("darkpokemon_shadow", row, "darkWaza", k) != 0) needed = k + 1;
  }
  return needed;
}

uint32_t ShadowSlotsOfDeck(const Tables& t, uint32_t deck) {
  uint32_t needed = 0;
  for (uint32_t row = 1; row < t.Count("darkpokemon_shadow"); row++) {
    if (t.Get("darkpokemon_shadow", row, "deckPokemonID") == deck) needed = std::max(needed, ShadowSlotsOf(t, row));
  }
  return needed;
}

bool OrdinaryMove(const Tables& t, uint32_t move) {
  if (move == 0 || move >= t.Count("waza_data") || move == kMoveStruggle) return false;
  if (t.Get("waza_data", move, "hidenFlag") != 0) return false;
  if (!t.XG() && t.Get("waza_data", move, "darkWazaKind") != 0) return false;
  if (t.Get("waza_data", move, "pp") == 0 || t.Get("waza_data", move, "name") == 0) return false;
  const std::string name = t.Name("move", move);
  return !name.empty() && name[0] != '#' && name.find_first_not_of('?') != std::string::npos;
}

std::vector<uint32_t> CoverShadowMoves(const Tables& t, uint32_t species, uint32_t level, uint32_t needed, std::vector<uint32_t>& moves) {
  std::vector<uint32_t> added;
  moves.resize(4, 0);
  bool missing = false;
  for (uint32_t k = 0; k < needed && k < 4; k++) missing |= moves[k] == 0;
  if (!missing) return added;
  std::vector<uint32_t> below, above;
  for (uint32_t k = 0; k < 20; k++) {
    const uint32_t lv = t.Get("pokemon_data", species, "waza.level", k);
    const uint32_t mv = t.Get("pokemon_data", species, "waza.dataId", k);
    if (mv == 0) break;
    (lv <= level ? below : above).push_back(mv);
  }
  std::vector<uint32_t> order(below.rbegin(), below.rend());
  order.insert(order.end(), above.begin(), above.end());
  std::vector<uint32_t> plain;
  for (uint32_t mv = 1; mv < t.Count("waza_data"); mv++) {
    if (t.Get("waza_data", mv, "seqId") == 0 && t.Get("waza_data", mv, "iryoku") != 0) plain.push_back(mv);
  }
  std::stable_sort(plain.begin(), plain.end(), [&](uint32_t a, uint32_t b) {
    const uint32_t ta = t.Get("waza_data", a, "zokuseiDataId") != 0, tb = t.Get("waza_data", b, "zokuseiDataId") != 0;
    return ta != tb ? ta < tb : t.Get("waza_data", a, "iryoku") < t.Get("waza_data", b, "iryoku");
  });
  order.insert(order.end(), plain.begin(), plain.end());
  size_t next = 0;
  const auto have = [&](uint32_t mv) { return std::find(moves.begin(), moves.end(), mv) != moves.end(); };
  for (uint32_t k = 0; k < needed && k < 4; k++) {
    if (moves[k] != 0) continue;
    uint32_t pick = 0;
    while (pick == 0 && next < order.size()) {
      const uint32_t mv = order[next++];
      if (OrdinaryMove(t, mv) && !have(mv)) pick = mv;
    }
    if (pick == 0) break;
    moves[k] = pick;
    added.push_back(pick);
  }
  return added;
}

std::string MoveList(const Tables& t, const std::vector<uint32_t>& moves) {
  std::string text;
  for (uint32_t mv : moves) text += (text.empty() ? "" : ", ") + t.Name("move", mv);
  return text;
}

void Shadows(const Tables& t, const Species& sp, const StoryTeams& st, const er::Settings& s, Result& r) {
  const auto& sc = GetSchema();
  er::Rng rng = er::Rng::Stream(s.seed, "shadow");
  const uint32_t legend = s.Get(sc, "legendaries");
  const bool similar = s.Get(sc, "shadow.similar") != 0, keepLugia = s.Get(sc, "shadow.keep_lugia") != 0;
  const bool cover = s.Get(sc, "shadow.moves_cover") != 0;
  const bool oneLine = s.Get(sc, "shadow.one_per_line") != 0;
  const auto normalPool = PoolFor(sp, legend == 2);
  const auto anyPool = PoolFor(sp, true);
  std::vector<bool> used(sp.bst.size(), false);
  const auto useLine = [&](uint32_t species) {
    if (!oneLine || species >= sp.line.size()) return;
    for (uint32_t x = 0; x < sp.line.size(); x++) if (sp.line[x] == sp.line[species]) used[x] = true;
  };
  std::vector<uint32_t> order;
  for (uint32_t id : st.shadows) {
    const uint32_t deck = t.Get("darkpokemon_shadow", id, "deckPokemonID");
    const uint32_t old = t.Get("story_pokemon", deck, "pokemonID");
    if (keepLugia && old == lugiaOf(sp, s) && lugiaOf(sp, s) != 0) {
      used[old] = true;
      useLine(old);
      continue;
    }
    order.push_back(id);
  }
  std::set<uint32_t> randomizedDecks;
  for (uint32_t id : order) randomizedDecks.insert(t.Get("darkpokemon_shadow", id, "deckPokemonID"));
  const uint32_t listCount = std::min(t.Count("darkPokemonList"), t.Count("darkpokemon_shadow"));
  for (uint32_t i = 1; i < listCount; i++) {
    const uint32_t deck = t.Get("darkpokemon_shadow", i, "deckPokemonID");
    const uint32_t species = t.Get("darkPokemonList", i, "pokemonID");
    if (deck != 0 && randomizedDecks.count(deck) == 0 && species != 0 && species < used.size()) { used[species] = true; useLine(species); }
  }
  std::map<uint32_t, std::pair<uint32_t, uint32_t>> changed;
  std::set<uint32_t> doneDeck;
  for (uint32_t id : order) {
    const uint32_t deck = t.Get("darkpokemon_shadow", id, "deckPokemonID");
    if (!doneDeck.insert(deck).second) continue;
    const uint32_t old = t.Get("story_pokemon", deck, "pokemonID");
    if (old == 0 || old >= sp.bst.size()) continue;
    std::vector<uint32_t> pool = normalPool;
    if (legend == 1 && sp.legendary[old]) {
      pool.clear();
      for (uint32_t x : anyPool) {
        if (sp.legendary[x]) pool.push_back(x);
      }
      if (pool.empty()) pool = normalPool;
      bool anyFree = false;
      for (uint32_t x : pool) anyFree |= !used[x];
      if (!anyFree) pool = normalPool;
    }
    const uint32_t now = Pick(rng, pool, sp, old, similar, &used);
    used[now] = true;
    useLine(now);
    r.mod.Set("story_pokemon", deck, "pokemonID", now);
    changed[deck] = {old, now};
    uint32_t level = t.Get("story_pokemon", deck, "level");
    if (s.Get(sc, "trainer_levels") != 0 && s.Get(sc, "trainer_levels.shadows") != 0) level = ShadowBattleLevel(t, sp, s, r, deck);
    if (level <= 1) level = std::max(level, t.Get("darkpokemon_shadow", id, "playerLevel"));
    SetMoves(t, r, deck, now, level);
    std::string filled;
    if (cover) {
      std::vector<uint32_t> moves = NaturalMoves(t, now, level);
      const auto added = CoverShadowMoves(t, now, level, ShadowSlotsOfDeck(t, deck), moves);
      if (!added.empty()) {
        for (uint32_t k = 0; k < 4; k++) r.mod.Set("story_pokemon", deck, Field("wazaID", k), moves[k]);
        filled = "; own moves under its Shadow moves: + " + MoveList(t, added);
      }
    }
    r.mod.spoiler.push_back("Shadow #" + std::to_string(id) + ": " + t.Name("species", old) + " -> " + t.Name("species", now) +
                            " (level " + std::to_string(level) + ")" + filled);
  }
  for (uint32_t i = 0; i < listCount; i++) {
    const auto c = changed.find(t.Get("darkpokemon_shadow", i, "deckPokemonID"));
    if (c != changed.end() && t.Get("darkPokemonList", i, "pokemonID") == c->second.first) {
      r.mod.Set("darkPokemonList", i, "pokemonID", c->second.second);
    }
  }
}

void GroundItems(const Tables& t, const er::Settings& s, Result& r) {
  const uint32_t mode = s.Get(GetSchema(), "items.ground");
  er::Rng rng = er::Rng::Stream(s.seed, "items.ground");
  const uint32_t itemCount = t.Count("item_data_prime");
  const bool identity = !gItemNumbersByEntry && s.Get(GetSchema(), "items.named") == 0;
  auto movable = [&](uint32_t item) {
    if (identity) return item != 0 && item < itemCount && t.Get("item_data_prime", item, "important") == 0;
    return item != 0 && item < itemCount && NamedItem(t, item) && t.Get("item_data_prime", ItemEntry(t, item), "important") == 0;
  };
  std::vector<uint32_t> boxes, items;
  for (uint32_t i = 0; i < t.Count("floor_tresure_list"); i++) {
    const uint32_t item = t.Get("floor_tresure_list", i, "item");
    if (!movable(item)) continue;
    boxes.push_back(i);
    items.push_back(item);
  }
  if (mode == 2) {
    rng.Shuffle(items);
  } else {
    std::vector<uint32_t> any;
    for (uint32_t it = 1; it < itemCount; it++) {
      if (movable(it) && t.Get("item_data_prime", identity ? it : ItemEntry(t, it), "price") != 0) any.push_back(it);
    }
    if (any.empty()) return;
    for (uint32_t& it : items) it = any[rng.Below(static_cast<uint32_t>(any.size()))];
  }
  for (size_t k = 0; k < boxes.size(); k++) {
    const uint32_t old = t.Get("floor_tresure_list", boxes[k], "item");
    r.mod.Set("floor_tresure_list", boxes[k], "item", items[k]);
    r.mod.spoiler.push_back("Item box #" + std::to_string(boxes[k]) + ": " + t.Name("item", old) + " -> " + t.Name("item", items[k]));
  }
}

std::string UpperName(std::string n) {
  for (char& c : n) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return n;
}

const char* const kGen4AbilityNames[] = {
    "TANGLED FEET", "MOTOR DRIVE", "RIVALRY", "STEADFAST", "SNOW CLOAK", "GLUTTONY", "ANGER POINT", "UNBURDEN", "HEATPROOF", "SIMPLE", "DRY SKIN", "DOWNLOAD",
    "IRON FIST", "POISON HEAL", "ADAPTABILITY", "SKILL LINK", "HYDRATION", "SOLAR POWER", "QUICK FEET", "NORMALIZE", "SNIPER", "MAGIC GUARD", "NO GUARD", "STALL",
    "TECHNICIAN", "LEAF GUARD", "KLUTZ", "MOLD BREAKER", "SUPER LUCK", "AFTERMATH", "ANTICIPATION", "FOREWARN", "UNAWARE", "TINTED LENS", "FILTER", "SLOW START",
    "SCRAPPY", "STORM DRAIN", "ICE BODY", "SOLID ROCK", "SNOW WARNING", "HONEY GATHER", "FRISK", "RECKLESS", "MULTITYPE", "FLOWER GIFT", "BAD DREAMS"};

std::string AbilityNameOf(const Tables& t, uint32_t id) {
  const std::string n = t.Name("ability", id);
  if (!n.empty() && n[0] != '#') return UpperName(n);
  if (const auto it = gPackAbilities.find(id); it != gPackAbilities.end()) return it->second.name;
  if (!t.XG() && id >= 77 && id < 77 + sizeof kGen4AbilityNames / sizeof kGen4AbilityNames[0]) return kGen4AbilityNames[id - 77];
  return "";
}

bool IsFormAbility(const Tables& t, uint32_t id, bool packRow = false) {
  static const char* const kNames[] = {"MULTITYPE", "FLOWER GIFT", "SCHOOLING", "STANCE CHANGE", "ZEN MODE", "SHIELDS DOWN", "DISGUISE", "POWER CONSTRUCT",
                                       "BATTLE BOND", "RKS SYSTEM", "COMATOSE"};
  std::string n;
  if (packRow) {
    if (id < 77) return false;
    if (id >= kFirstPackAbility) {
      const auto it = gPackAbilities.find(id);
      if (it != gPackAbilities.end()) n = it->second.name;
    } else if (id - 77 < sizeof kGen4AbilityNames / sizeof kGen4AbilityNames[0]) {
      n = kGen4AbilityNames[id - 77];
    }
  } else {
    if (!t.XG() && (id == kGen4AbilityMultitype || id == kGen4AbilityFlowerGift)) return true;
    n = AbilityNameOf(t, id);
  }
  for (const char* k : kNames) {
    if (n == k) return true;
  }
  return false;
}

bool AbilityHandable(const Tables& t, uint32_t id, uint32_t rules = 2) {
  if (!t.XG()) {
    if (id >= kFirstPackAbility && rules < 2) return false;
    if (id >= 77 && id < kFirstPackAbility && rules < 1) return false;
  }
  if (id == 0 || id == kAbilityWonderGuard || id == kAbilityForecast) return false;
  const std::string n = AbilityNameOf(t, id);
  if (n == "WONDER GUARD" || n == "FORECAST") return false;
  if (IsFormAbility(t, id)) return false;
  if (n == "*" || n.find_first_not_of("-* ") == std::string::npos) return false;
  if (n == "PRIMORDIAL SEA" || n == "DESOLATE LAND" || n == "DELTA STREAM") return false;
  if (!t.XG() && id == kGen4AbilityNoEffect) return false;
  if (id >= kFirstPackAbility) {
    const auto it = gPackAbilities.find(id);
    return it != gPackAbilities.end() && it->second.effect;
  }
  return true;
}

void Abilities(const Tables& t, const Species& sp, const er::Settings& s, Result& r) {
  er::Rng rng = er::Rng::Stream(s.seed, "abilities");
  const bool family = s.Get(GetSchema(), "abilities.family") != 0;
  const bool every = GetSchema().CodeVersion(s) >= 9 && s.Get(GetSchema(), "abilities.all") != 0;
  std::set<uint32_t> inUse;
  const uint32_t discSpecies = t.DiscCount("pokemon_data");
  for (uint32_t x : sp.pool) {
    if (x >= discSpecies && (!every || t.XG())) continue;
    for (uint32_t k = 0; k < 2; k++) inUse.insert(t.Get("pokemon_data", x, "tokuseiDataId", k));
  }
  std::vector<uint32_t> abilities;
  for (uint32_t a : inUse) {
    if (every ? AbilityHandable(t, a, s.Get(GetSchema(), "abilities.rules")) : (a != 0 && a != kAbilityWonderGuard && a != kAbilityForecast)) abilities.push_back(a);
  }
  if (abilities.empty()) return;
  std::set<uint32_t> keepFamily;
  if (every) {
    for (uint32_t x : sp.pool) {
      for (uint32_t k = 0; k < 2; k++) {
        if (IsFormAbility(t, t.Get("pokemon_data", x, "tokuseiDataId", k), x >= discSpecies)) keepFamily.insert(sp.family[x]);
      }
    }
  }
  const auto shown = [&](uint32_t a) {
    if (!every) return std::to_string(a);
    const std::string n = AbilityNameOf(t, a);
    return n.empty() ? std::to_string(a) : n;
  };
  std::map<uint32_t, std::array<uint32_t, 2>> byFamily;
  for (uint32_t x : sp.pool) {
    if (x >= discSpecies && !every) continue;
    if (every && keepFamily.count(sp.family[x]) != 0) continue;
    std::array<uint32_t, 2> pick{};
    auto it = family ? byFamily.find(sp.family[x]) : byFamily.end();
    if (it != byFamily.end()) {
      pick = it->second;
    } else {
      pick[0] = abilities[rng.Below(static_cast<uint32_t>(abilities.size()))];
      do pick[1] = abilities[rng.Below(static_cast<uint32_t>(abilities.size()))];
      while (pick[1] == pick[0] && abilities.size() > 1);
      if (family) byFamily[sp.family[x]] = pick;
    }
    const uint32_t old0 = t.Get("pokemon_data", x, "tokuseiDataId", 0), old1 = t.Get("pokemon_data", x, "tokuseiDataId", 1);
    const bool single = old1 == 0 || (every && old1 == old0);
    std::array<uint32_t, 2> give = pick;
    if (every && old1 == old0) give[1] = give[0];
    for (uint32_t k = 0; k < 2; k++) {
      const uint32_t old = k == 0 ? old0 : old1;
      if (k == 1 && old == 0) continue;
      r.mod.Set("pokemon_data", x, Field("tokuseiDataId", k), give[k]);
    }
    r.mod.spoiler.push_back("Abilities " + t.Name("species", x) + ": " + shown(give[0]) + (old1 != 0 && !(every && single) ? " / " + shown(give[1]) : ""));
  }
}

void TmCompat(const Tables& t, const Species& sp, const er::Settings& s, Result& r) {
  er::Rng rng = er::Rng::Stream(s.seed, "tm_compat");
  const em::DataTable* pd = t.T("pokemon_data");
  const em::DataField* f = pd != nullptr ? t.F(*pd, "wazaMcn") : nullptr;
  if (f == nullptr) return;
  for (uint32_t tm = 0; tm < f->count; tm++) {
    uint32_t learners = 0, species = 0;
    const uint32_t discSpecies = t.DiscCount("pokemon_data");
    for (uint32_t x : sp.pool) {
      if (x >= discSpecies) continue;
      species++;
      learners += t.Get("pokemon_data", x, "wazaMcn", tm) != 0 ? 1 : 0;
    }
    const uint32_t percent = static_cast<uint32_t>(learners * 100ull / std::max(species, 1u));
    for (uint32_t x : sp.pool) {
      if (x < discSpecies) r.mod.Set("pokemon_data", x, Field("wazaMcn", tm), rng.Chance(percent) ? 1 : 0);
    }
    r.mod.spoiler.push_back("TM " + std::to_string(tm + 1) + ": learned by about " + std::to_string(percent) + "% of species");
  }
}

struct TmMoves {
  std::vector<uint32_t> machines;
  std::map<uint32_t, uint32_t> itemOf;
  std::vector<uint32_t> pool;
  std::set<uint32_t> taken;
  std::map<uint32_t, uint32_t> docOf;
};

uint32_t TmDescription(const Tables& t, const TmMoves& tm, uint32_t move) {
  const auto it = tm.docOf.find(move);
  return it != tm.docOf.end() ? it->second : t.Get("waza_data", move, "doc");
}

bool TmMoveUsable(const Tables& t, uint32_t move) {
  if (t.Gen7Moves() && move >= t.DiscCount("waza_data")) {
    const PackMove* p = t.PackMoveAt(move);
    return p != nullptr && p->works && !p->name.empty();
  }
  if (move == 0 || move >= t.Count("waza_data") || move == kMoveStruggle) return false;
  if (!t.XGMoveKinds() && t.Get("waza_data", move, "darkWazaKind") != 0) return false;
  if (t.Get("waza_data", move, "hidenFlag") != 0) return false;
  if (t.Get("waza_data", move, "pp") == 0 || t.Get("waza_data", move, "name") == 0) return false;
  const std::string name = t.Name("move", move);
  return !name.empty() && name[0] != '#' && name.find_first_not_of('?') != std::string::npos;
}

bool OneHitKo(const Tables& t, uint32_t move) { return t.Get("waza_data", move, "seqId") == kMoveEffectOhko; }

uint32_t MoveNational(const Tables& t, uint32_t row) {
  if (row >= 1 && row <= 354) return row;
  if (const PackMove* p = t.PackMoveAt(row)) return p->national;
  return 0;
}

uint32_t Gen7Learners(const Tables& t, uint32_t row) { return xd::gen7::LearnerCount(MoveNational(t, row)); }

struct MarkRow {
  uint32_t row, national;
  bool alolan;
};

std::vector<MarkRow> MarkRows(const Tables& t) {
  std::vector<MarkRow> rows;
  const uint32_t n = t.Count("pokemon_data");
  for (uint32_t s = 1; s < n; s++) {
    uint32_t total = 0;
    for (uint32_t k = 0; k < 6; k++) total += t.Get("pokemon_data", s, "basisStatus", k);
    const uint32_t nat = t.Get("pokemon_data", s, "numPokemon");
    if (total == 0 || nat == 0 || nat > xd::gen7::kLastSpecies) continue;
    rows.push_back({s, nat, false});
  }
  for (const auto& [row, f] : t.PackForms()) {
    if (f.national >= 1 && f.national <= xd::gen7::kLastSpecies) rows.push_back({row, f.national, f.alolan});
  }
  return rows;
}

uint32_t WriteGen7Marks(const Tables& t, const std::vector<MarkRow>& rows, Result& r, const char* field, uint32_t element, uint32_t move) {
  const uint32_t national = MoveNational(t, move);
  std::set<uint32_t> able;
  for (const MarkRow& m : rows) {
    const bool learns = xd::gen7::Learns(m.national, national, m.alolan);
    if (learns) able.insert(m.national);
    r.mod.Set("pokemon_data", m.row, Field(field, element), learns ? 1 : 0);
  }
  return static_cast<uint32_t>(able.size());
}

TmMoves ReadTmMoves(const Tables& t, bool fair) {
  TmMoves tm;
  const uint32_t count = t.Count("item_waza_machine_no"), moveCount = t.Count("waza_data");
  for (uint32_t item = 1; item < t.Count("item_data_prime"); item++) {
    if (t.Get("item_data_prime", item, "kind") != kItemKindTm) continue;
    const uint32_t machine = t.Get("item_data_prime", item, "buff");
    if (machine < count && tm.itemOf.count(machine) == 0) tm.itemOf[machine] = item;
  }
  std::set<uint32_t> tutor;
  for (uint32_t i = 0; i < t.Count("wazaoshie_data"); i++) tutor.insert(t.Get("wazaoshie_data", i, "id"));
  for (uint32_t m = 0; m < count; m++) {
    const uint32_t move = t.Get("item_waza_machine_no", m, "wazaID");
    if (const auto item = tm.itemOf.find(m); item != tm.itemOf.end() && move != 0 && tm.docOf.count(move) == 0) {
      if (const uint32_t doc = t.Get("item_data_prime", item->second, "doc"); doc != 0) tm.docOf[move] = doc;
    }
    if (tm.itemOf.count(m) != 0 && move != 0 && move < moveCount && t.Get("waza_data", move, "hidenFlag") == 0) {
      tm.machines.push_back(m);
    } else {
      tm.taken.insert(move);
    }
  }
  for (uint32_t move = 1; move < moveCount; move++) {
    if (!TmMoveUsable(t, move) || tutor.count(move) != 0 || tm.taken.count(move) != 0) continue;
    if (fair && OneHitKo(t, move)) continue;
    if (t.Gen7Moves() && Gen7Learners(t, move) == 0) continue;
    tm.pool.push_back(move);
  }
  for (const auto& [move, pm] : t.PackMoves()) {
    if (!TmMoveUsable(t, move) || pm->doc.empty() || tutor.count(move) != 0 || tm.taken.count(move) != 0 || Gen7Learners(t, move) == 0) continue;
    tm.pool.push_back(move);
  }
  return tm;
}

std::string TmName(uint32_t machine) {
  char text[16];
  std::snprintf(text, sizeof text, "TM%02u", machine + 1);
  return text;
}

constexpr const char* kLineBreak = "{00}";

std::string FitLines(const std::string& text) {
  std::vector<std::string> words;
  std::string flat = text;
  for (size_t p; (p = flat.find(kLineBreak)) != std::string::npos;) flat.replace(p, 4, " ");
  if (flat.find('{') != std::string::npos) return "";
  for (size_t i = 0; i < flat.size();) {
    const size_t e = flat.find(' ', i);
    if (e != i) words.push_back(flat.substr(i, e == std::string::npos ? e : e - i));
    if (e == std::string::npos) break;
    i = e + 1;
  }
  if (words.empty()) return "";
  const auto length = [](const std::string& w) {
    size_t n = 0;
    for (unsigned char c : w) n += (c & 0xC0) != 0x80 ? 1 : 0;
    return n;
  };
  const auto join = [&](size_t from, size_t to) {
    std::string line;
    for (size_t i = from; i < to; i++) line += (i != from ? " " : "") + words[i];
    return line;
  };
  const auto tryWidths = [&](const std::vector<std::string>& ws) -> std::string {
    for (size_t width : {19u, 20u, 21u}) {
      std::vector<std::string> lines;
      std::string cur;
      for (const std::string& w : ws) {
        if (!cur.empty() && length(cur) + 1 + length(w) > width) {
          lines.push_back(cur);
          cur = w;
        } else {
          cur += (cur.empty() ? "" : " ") + w;
        }
      }
      lines.push_back(cur);
      bool fits = lines.size() <= 3;
      for (const std::string& l : lines) fits = fits && length(l) <= width;
      if (!fits) continue;
      std::string out;
      for (size_t i = 0; i < lines.size(); i++) out += (i != 0 ? kLineBreak : "") + lines[i];
      return out;
    }
    return "";
  };
  if (const std::string fitted = tryWidths(words); !fitted.empty()) return fitted;
  static const std::pair<const char*, const char*> kShorter[] = {
      {"rainbow-colored", "rainbow"}, {"electrical", "electric"}, {"resistance", "resist"}, {"ATTACK", "ATK"}, {"DEFENSE", "DEF"}};
  std::vector<std::string> shorter = words;
  for (const auto& [from, to] : kShorter) {
    bool changed = false;
    for (std::string& w : shorter) {
      const size_t at = w.find(from);
      if (at == std::string::npos || w.size() - at - std::strlen(from) > 1) continue;
      w.replace(at, std::strlen(from), to);
      changed = true;
    }
    if (changed) {
      if (const std::string fitted = tryWidths(shorter); !fitted.empty()) return fitted;
    }
  }
  size_t bestA = 1, bestB = 2, best = SIZE_MAX;
  for (size_t a = 1; a < words.size(); a++) {
    for (size_t b = a + 1; b < words.size(); b++) {
      const size_t longest = std::max({length(join(0, a)), length(join(a, b)), length(join(b, words.size()))});
      if (longest < best) best = longest, bestA = a, bestB = b;
    }
  }
  if (best == SIZE_MAX) return join(0, words.size());
  return join(0, bestA) + kLineBreak + join(bestA, bestB) + kLineBreak + join(bestB, words.size());
}

bool FitsBox(const std::string& text) {
  size_t lines = 1, width = 0;
  for (size_t i = 0; i < text.size();) {
    if (text.compare(i, 4, kLineBreak) == 0) {
      lines++;
      width = 0;
      i += 4;
      continue;
    }
    if ((static_cast<unsigned char>(text[i]) & 0xC0) != 0x80) width++;
    if (width > 21) return false;
    i++;
  }
  return lines <= 3;
}

std::string FitPackText(const std::string& doc) {
  std::string flat = doc;
  for (size_t p; (p = flat.find(kLineBreak)) != std::string::npos;) flat.replace(p, 4, " ");
  std::vector<size_t> ends;
  for (size_t i = 0; i < flat.size(); i++) {
    if ((flat[i] == '.' || flat[i] == '!' || flat[i] == '?') && (i + 1 == flat.size() || flat[i + 1] == ' ')) ends.push_back(i + 1);
  }
  if (ends.empty() || ends.back() != flat.size()) ends.push_back(flat.size());
  for (size_t k = ends.size(); k-- > 0;) {
    const std::string fitted = FitLines(flat.substr(0, ends[k]));
    if (!fitted.empty() && FitsBox(fitted)) return fitted;
  }
  const std::string first = flat.substr(0, ends.front());
  std::vector<size_t> spaces;
  for (size_t i = 0; i < first.size(); i++) {
    if (first[i] == ' ') spaces.push_back(i);
  }
  for (size_t k = spaces.size(); k-- > 0;) {
    const std::string fitted = FitLines(first.substr(0, spaces[k]) + "...");
    if (!fitted.empty() && FitsBox(fitted)) return fitted;
  }
  return FitLines(first.substr(0, 18) + "...");
}
}
std::string FitTmLines(const std::string& text) { return FitLines(text); }
std::string FitPackMoveLines(const std::string& text) { return FitPackText(text); }
namespace {

size_t TextBytes(const std::string& text) {
  size_t n = 2;
  for (size_t i = 0; i < text.size(); i++) {
    if (text.compare(i, 4, kLineBreak) == 0) {
      n += 3;
      i += 3;
    } else if ((static_cast<unsigned char>(text[i]) & 0xC0) != 0x80) {
      n += 2;
    }
  }
  return n;
}

void TmTexts(const Tables& t, const TmMoves& tm, Result& r) {
  struct Plan {
    uint32_t item, own;
    std::string text;
    bool fitted;
    uint32_t source;
    const PackMove* pack = nullptr;
  };
  std::vector<Plan> plans;
  std::set<uint32_t> owns;
  size_t room = 0;
  for (uint32_t machine : tm.machines) {
    const uint32_t item = tm.itemOf.at(machine), own = t.Get("item_data_prime", item, "doc");
    const std::string old = t.Text(own);
    if (own == 0 || old.empty() || !owns.insert(own).second) return;
    room += TextBytes(old);
    const uint32_t now = NowValue(t, r, "item_waza_machine_no", machine, "wazaID");
    const auto disc = tm.docOf.find(now);
    const PackMove* pm = t.PackMoveAt(now);
    const uint32_t source = pm != nullptr ? 0 : disc != tm.docOf.end() ? disc->second : t.Get("waza_data", now, "doc");
    Plan p{item, own, pm != nullptr ? FitPackText(pm->doc) : disc != tm.docOf.end() ? t.Text(disc->second) : FitLines(t.Text(t.Get("waza_data", now, "doc"))), pm != nullptr || disc == tm.docOf.end(), source, pm};
    plans.push_back(p);
  }
  for (;;) {
    size_t need = 0;
    Plan* longest = nullptr;
    for (Plan& p : plans) {
      need += TextBytes(p.text);
      if (p.fitted && p.pack == nullptr && !p.text.empty() && (longest == nullptr || p.text.size() > longest->text.size())) longest = &p;
    }
    if (need <= room) break;
    if (longest == nullptr) return;
    longest->text.clear();
  }
  for (const Plan& p : plans) {
    r.text.messages[p.own] = p.text;
    if (!p.text.empty()) r.text.ownDescription.insert(p.item);
    if (!p.text.empty()) r.text.sources.push_back({p.own, p.source, p.fitted, p.pack != nullptr ? p.pack->docIn : std::map<std::string, std::string>()});
  }
}

void TmMovesRandom(const Tables& t, const er::Settings& s, Result& r) {
  er::Rng rng = er::Rng::Stream(s.seed, "tm_moves");
  const TmMoves tm = ReadTmMoves(t, s.Get(GetSchema(), "tm_moves") == 2);
  if (tm.pool.size() < tm.machines.size()) return;
  std::vector<uint32_t> moves = tm.pool;
  rng.Shuffle(moves);
  for (size_t k = 0; k < tm.machines.size(); k++) {
    const uint32_t machine = tm.machines[k], old = t.Get("item_waza_machine_no", machine, "wazaID"), now = moves[k];
    r.mod.Set("item_waza_machine_no", machine, "wazaID", now);
    if (t.PackMoveAt(now) == nullptr) r.mod.Set("item_data_prime", tm.itemOf.at(machine), "doc", TmDescription(t, tm, now));
    r.mod.spoiler.push_back(TmName(machine) + ": " + t.Name("move", old) + " -> " + t.Name("move", now));
  }
  TmTexts(t, tm, r);
  if (t.Gen7Moves() && s.Get(GetSchema(), "tm_compat") == 0) {
    const std::vector<MarkRow> rows = MarkRows(t);
    for (uint32_t machine : tm.machines) {
      const uint32_t now = NowValue(t, r, "item_waza_machine_no", machine, "wazaID");
      const uint32_t able = WriteGen7Marks(t, rows, r, "wazaMcn", machine, now);
      r.mod.spoiler.push_back(TmName(machine) + " is learned by " + std::to_string(able) + " Pokemon in Gen 7");
    }
  }
}

void WildLevels(const Tables& t, const er::Settings& s, Result& r) {
  const uint32_t mode = s.Get(GetSchema(), "wild_levels");
  if (mode == 0 || mode >= std::size(kLevelPercents)) return;
  for (const char* spot : kSpots) {
    for (uint32_t i = 0; i < t.Count(spot); i++) {
      if (t.Get(spot, i, "id") == 0) continue;
      const uint32_t oldMin = t.Get(spot, i, "minLevel"), oldMax = t.Get(spot, i, "maxLevel");
      const uint32_t nowMin = er::ScaleLevel(oldMin, kLevelPercents[mode], kMaxLevel);
      const uint32_t nowMax = std::max(nowMin, er::ScaleLevel(oldMax, kLevelPercents[mode], kMaxLevel));
      r.mod.Set(spot, i, "minLevel", nowMin);
      r.mod.Set(spot, i, "maxLevel", nowMax);
      r.mod.spoiler.push_back(std::string("Poke Spot ") + spot + " #" + std::to_string(i) + " (" +
                              t.Name("species", NowValue(t, r, spot, i, "id")) + "): levels " + std::to_string(oldMin) + "-" +
                              std::to_string(oldMax) + " -> " + std::to_string(nowMin) + "-" + std::to_string(nowMax));
    }
  }
}

constexpr uint32_t kShopKindMart = 0;
constexpr uint32_t kItemKindBall = 1, kItemKindMedicine = 2, kItemKindBerry = 3;

struct Shops {
  std::vector<std::vector<uint32_t>> lists;
  std::vector<uint32_t> firsts;
  std::vector<uint32_t> pool;
};

bool ShopGoods(const Tables& t, uint32_t item) {
  const uint32_t e = ItemEntry(t, item);
  if (item == 0 || e == 0 || e >= t.Count("item_data_prime")) return false;
  const uint32_t kind = t.Get("item_data_prime", e, "kind");
  if (kind != kItemKindMedicine && kind != kItemKindBerry && kind != kItemKindTm) return false;
  if (t.Get("item_data_prime", e, "important") != 0 || t.Get("item_data_prime", e, "price") == 0) return false;
  if (t.Get("item_data_prime", e, "name") == 0) return false;
  const std::string name = t.Name("item", item);
  return !name.empty() && name[0] != '#' && name.find_first_not_of('?') != std::string::npos;
}

bool Everyday(const Tables& t, uint32_t item) {
  const uint32_t e = ItemEntry(t, item);
  const uint32_t kind = t.Get("item_data_prime", e, "kind");
  if (kind == kItemKindBerry) return true;
  if (kind != kItemKindMedicine) return false;
  const uint32_t effect = t.Get("item_data_prime", e, "itemEffectParam");
  if ((effect >= 1 && effect <= 31) || (effect >= 41 && effect <= 47)) return true;
  return e == 80 || e == 81 || (e >= 83 && e <= 86);
}

Shops ReadShops(const Tables& t, uint32_t mode) {
  Shops sh;
  const uint32_t goods = t.Count("shopGoods");
  std::set<uint32_t> starts;
  for (uint32_t shop = 0; shop < t.Count("shopData"); shop++) {
    if (t.Get("shopData", shop, "mode") != kShopKindMart) continue;
    const uint32_t first = t.Get("shopData", shop, "goodsIdx");
    if (first >= goods || !starts.insert(first).second) continue;
    std::vector<uint32_t> list;
    for (uint32_t g = first; g < goods && t.Get("shopGoods", g, "value") != 0; g++) {
      const uint32_t item = t.Get("shopGoods", g, "value");
      if (!ShopGoods(t, item)) continue;
      list.push_back(g);
    }
    sh.lists.push_back(list);
    sh.firsts.push_back(first);
  }
  std::set<uint32_t> seen;
  for (uint32_t item = 1; item < t.Count("item_data_index"); item++) {
    if (!ShopGoods(t, item) || (mode == 2 && !Everyday(t, item))) continue;
    if (seen.insert(ItemEntry(t, item)).second) sh.pool.push_back(item);
  }
  return sh;
}

void ShopStock(const Tables& t, const er::Settings& s, Result& r) {
  const uint32_t mode = s.Get(GetSchema(), "shops");
  er::Rng rng = er::Rng::Stream(s.seed, "shops");
  const Shops sh = ReadShops(t, mode);
  if (sh.pool.empty()) return;
  std::vector<uint32_t> bag;
  for (const auto& list : sh.lists) {
    for (uint32_t g : list) bag.push_back(t.Get("shopGoods", g, "value"));
  }
  rng.Shuffle(bag);
  for (size_t l = 0; l < sh.lists.size(); l++) {
    std::set<uint32_t> here;
    for (uint32_t g = sh.firsts[l]; g < t.Count("shopGoods") && t.Get("shopGoods", g, "value") != 0; g++) {
      if (std::find(sh.lists[l].begin(), sh.lists[l].end(), g) == sh.lists[l].end()) here.insert(t.Get("shopGoods", g, "value"));
    }
    for (uint32_t g : sh.lists[l]) {
      const uint32_t old = t.Get("shopGoods", g, "value");
      uint32_t now = old;
      if (mode == 1) {
        size_t pick = 0;
        while (pick < bag.size() && here.count(bag[pick]) != 0) pick++;
        if (pick == bag.size()) pick = 0;
        now = bag[pick];
        bag.erase(bag.begin() + static_cast<std::ptrdiff_t>(pick));
      } else {
        for (int tries = 0; tries < 50; tries++) {
          now = sh.pool[rng.Below(static_cast<uint32_t>(sh.pool.size()))];
          if (here.count(now) == 0) break;
        }
      }
      here.insert(now);
      r.mod.Set("shopGoods", g, "value", now);
      r.mod.spoiler.push_back("Shop list " + std::to_string(l + 1) + " #" + std::to_string(g) + ": " + t.Name("item", old) + " -> " +
                              t.Name("item", now));
    }
  }
}

std::set<uint32_t> MachineMoves(const Tables& t, const Result& r) {
  std::set<uint32_t> moves;
  for (uint32_t m = 0; m < t.Count("item_waza_machine_no"); m++) moves.insert(NowValue(t, r, "item_waza_machine_no", m, "wazaID"));
  return moves;
}

void TutorMoves(const Tables& t, const er::Settings& s, Result& r) {
  er::Rng rng = er::Rng::Stream(s.seed, "tutor_moves");
  const bool fair = s.Get(GetSchema(), "tutor_moves") == 2;
  const std::set<uint32_t> machines = MachineMoves(t, r);
  std::vector<uint32_t> pool;
  const bool gen7 = t.Gen7Moves();
  for (uint32_t move = 1; move < t.Count("waza_data"); move++) {
    if (TmMoveUsable(t, move) && machines.count(move) == 0 && !(fair && OneHitKo(t, move)) && !(gen7 && Gen7Learners(t, move) == 0)) pool.push_back(move);
  }
  for (const auto& [move, pm] : t.PackMoves()) {
    if (TmMoveUsable(t, move) && machines.count(move) == 0 && Gen7Learners(t, move) != 0) pool.push_back(move);
  }
  if (pool.size() < t.Count("wazaoshie_data")) return;
  rng.Shuffle(pool);
  size_t next = 0;
  const std::vector<MarkRow> rows = gen7 ? MarkRows(t) : std::vector<MarkRow>();
  static const uint32_t kRowToMark[12] = {3, 5, 2, 7, 6, 4, 8, 0, 11, 9, 1, 10};
  for (uint32_t i = 0; i < t.Count("wazaoshie_data"); i++) {
    const uint32_t old = t.Get("wazaoshie_data", i, "id");
    if (old == 0) continue;
    const uint32_t now = pool[next++];
    r.mod.Set("wazaoshie_data", i, "id", now);
    std::string line = "Move tutor #" + std::to_string(i + 1) + ": " + t.Name("move", old) + " -> " + t.Name("move", now);
    if (gen7 && i < 12) {
      const uint32_t able = WriteGen7Marks(t, rows, r, "teachWaza", kRowToMark[i], now);
      line += " (learned by " + std::to_string(able) + " Pokemon in Gen 7)";
    }
    r.mod.spoiler.push_back(line);
  }
}

constexpr uint32_t kNationalLeafeon = 470, kNationalGlaceon = 471;

bool Starter(const Tables& t, const Species& sp, const er::Settings& s, const StarterBase& base, Result& r, std::string& error) {
  const auto& sc = GetSchema();
  er::Rng rng = er::Rng::Stream(s.seed, "starter");
  StarterPlan& p = r.starter;
  p = StarterPlan{};
  p.on = true;
  p.base = base;
  p.level = base.level[0];
  p.choice = s.Get(sc, "starter.choice");
  const bool similar = s.Get(sc, "starter.similar") == 0;
  p.natural = s.Get(sc, "starter.moves") == 0;
  const bool two = base.count >= 2 && base.species[1] != 0;
  if (kStarterEevee >= sp.bst.size() || sp.bst[kStarterEevee] == 0) {
    error = "the starter's species (Eevee, number " + std::to_string(kStarterEevee) + ") is not in this disc's table";
    return false;
  }
  const uint32_t target = sp.bst[kStarterEevee];
  std::vector<uint32_t> pool;
  for (uint32_t x : sp.pool) {
    if (x == kStarterEevee || (two && x == base.species[1])) continue;
    if (sp.legendary[x] && (similar || s.Get(sc, "legendaries") != 2)) continue;
    if (NaturalMoves(t, x, p.level)[2] == 0) continue;
    pool.push_back(x);
  }
  if (pool.empty()) {
    error = "no species is left for the starter";
    return false;
  }
  if (p.choice == 2) {
    std::vector<uint32_t> family;
    for (uint32_t x : sp.pool) {
      if (sp.family[x] == sp.family[kStarterEevee] || sp.national[x] == kNationalLeafeon || sp.national[x] == kNationalGlaceon) family.push_back(x);
    }
    if (family.empty()) {
      error = "no Pokemon of Eevee's family is left in the generations turned on: turn Generation 1, 2, 4 or 6 on, or pick another starter choice";
      return false;
    }
    p.count = 1;
    p.species[0] = family[rng.Below(static_cast<uint32_t>(family.size()))];
  } else {
    p.count = p.choice == 1 ? 3 : 1;
    std::vector<bool> used(sp.bst.size(), false);
    for (uint32_t k = 0; k < p.count; k++) {
      p.species[k] = similar ? er::PickSimilar(rng, pool, sp.bst, target, 10, &used) : Pick(rng, pool, sp, 0, false, &used);
      for (uint32_t x = 0; x < sp.family.size(); x++) {
        if (sp.family[x] == sp.family[p.species[k]]) used[x] = true;
      }
    }
  }
  for (uint32_t k = 0; k < p.count; k++) {
    if (p.natural) {
      const auto moves = NaturalMoves(t, p.species[k], p.level);
      for (uint32_t m = 0; m < 4; m++) p.moves[k][m] = moves[m];
    } else {
      for (uint32_t m = 0; m < 4; m++) p.moves[k][m] = base.moves[0][m];
    }
  }
  if (two) {
    er::Rng rng2 = er::Rng::Stream(s.seed, "starter2");
    const uint32_t second = base.species[1];
    p.second = true;
    p.level2 = base.level[1];
    const uint32_t target2 = second < sp.bst.size() && sp.bst[second] != 0 ? sp.bst[second] : target;
    std::vector<uint32_t> pool2;
    for (uint32_t x : pool) {
      bool taken = false;
      for (uint32_t k = 0; k < p.count; k++) taken |= sp.family[x] == sp.family[p.species[k]];
      if (!taken && NaturalMoves(t, x, p.level2)[2] != 0) pool2.push_back(x);
    }
    if (p.choice == 2) {
      std::vector<uint32_t> family;
      if (second < sp.family.size()) {
        for (uint32_t x : sp.pool) {
          if (sp.family[x] == sp.family[second]) family.push_back(x);
        }
      }
      p.species2 = family.empty() ? second : family[rng2.Below(static_cast<uint32_t>(family.size()))];
    } else {
      if (pool2.empty()) {
        error = "no species is left for the second starter";
        return false;
      }
      std::vector<bool> used2(sp.bst.size(), false);
      p.species2 = similar ? er::PickSimilar(rng2, pool2, sp.bst, target2, 10, &used2) : Pick(rng2, pool2, sp, 0, false, &used2);
    }
    if (p.natural) {
      const auto moves = NaturalMoves(t, p.species2, p.level2);
      for (uint32_t m = 0; m < 4; m++) p.moves2[m] = moves[m];
    } else {
      for (uint32_t m = 0; m < 4; m++) p.moves2[m] = base.moves[1][m];
    }
  }
  auto movesOf = [&](uint32_t k) {
    std::string out;
    for (uint32_t m = 0; m < 4; m++) {
      if (p.moves[k][m] != 0) out += (out.empty() ? "" : ", ") + t.Name("move", p.moves[k][m]);
    }
    return out.empty() ? std::string("no moves") : out;
  };
  if (p.choice == 1) {
    std::string line;
    for (uint32_t k = 0; k < p.count; k++) line += (k > 0 ? ", " : "") + t.Name("species", p.species[k]);
    r.mod.spoiler.push_back("Starter: you choose one of " + line + " (level " + std::to_string(p.level) + ") instead of " +
                            t.Name("species", kStarterEevee));
    for (uint32_t k = 0; k < p.count; k++) r.mod.spoiler.push_back("  " + t.Name("species", p.species[k]) + ": " + movesOf(k));
  } else {
    r.mod.spoiler.push_back("Starter: " + t.Name("species", kStarterEevee) + " -> " + t.Name("species", p.species[0]) + " (level " +
                            std::to_string(p.level) + "; moves " + movesOf(0) + ")");
  }
  if (p.second) {
    std::string mv;
    for (uint32_t m = 0; m < 4; m++) {
      if (p.moves2[m] != 0) mv += (mv.empty() ? "" : ", ") + t.Name("move", p.moves2[m]);
    }
    r.mod.spoiler.push_back("Second starter: " + t.Name("species", base.species[1]) + " -> " + t.Name("species", p.species2) + " (level " +
                            std::to_string(p.level2) + "; moves " + (mv.empty() ? std::string("no moves") : mv) + ")");
  }
  return true;
}

uint32_t GenOfNational(uint32_t nat) {
  return nat <= 151 ? 1 : nat <= 251 ? 2 : nat <= 386 ? 3 : nat <= 493 ? 4 : nat <= 649 ? 5 : nat <= 721 ? 6 : 7;
}
bool GenAvailable(const er::Settings& s, uint32_t gen) {
  return gen <= 3 || (gen == 4 && s.Get(GetSchema(), "gen4") != 0) || (gen >= 5 && s.Get(GetSchema(), "gen57") != 0);
}
bool GenLeftOut(const er::Settings& s, uint32_t gen) { return s.Get(GetSchema(), std::string("gens_") + static_cast<char>('0' + gen)) != 0; }

bool FilterGenerations(Species& sp, const er::Settings& s, std::string& error) {
  bool left = false, any = false;
  for (uint32_t g = 1; g <= 7; g++) {
    if (!GenAvailable(s, g)) continue;
    (GenLeftOut(s, g) ? left : any) = true;
  }
  if (!left) return true;
  if (!any) {
    error = "every generation is left out: at least one must stay on";
    return false;
  }
  std::vector<uint32_t> keep;
  for (uint32_t x : sp.pool) {
    if (!GenLeftOut(s, GenOfNational(sp.natno[x]))) keep.push_back(x);
  }
  sp.pool = std::move(keep);
  uint32_t plain = 0;
  for (uint32_t x : sp.pool) plain += sp.legendary[x] ? 0 : 1;
  if (plain < 90) {
    error = "the generations left on have too few Pokemon (" + std::to_string(plain) + " that are not legendary; at least 90 are needed): turn another generation on";
    return false;
  }
  return true;
}

struct BattleKind {
  const char* switchId;
  const char* prefix;
  const char* label;
};
constexpr BattleKind kBattleKinds[] = {{"battles_mt", "hundred", "Mt. Battle"},
                                       {"battles_colosseum", "colosseum", "Orre Colosseum"}};
constexpr uint32_t kItemRefusedA = 0xAF, kItemRefusedB = 0xBF;
constexpr uint32_t kMtBattleGroup = 10;

struct DeckTeam {
  uint32_t trainer = 0;
  std::vector<uint32_t> entries;
};

std::vector<DeckTeam> DeckTeams(const Tables& t, const std::string& prefix) {
  std::vector<DeckTeam> teams;
  const std::string trainers = prefix + "_trainers", pokemon = prefix + "_pokemon";
  const uint32_t rows = t.Count(pokemon);
  std::set<uint32_t> seen;
  for (uint32_t tr = 1; tr < t.Count(trainers); tr++) {
    const uint32_t flags = t.Get(trainers, tr, "darkPokemonFlags");
    DeckTeam team;
    team.trainer = tr;
    for (uint32_t k = 0; k < 6; k++) {
      const uint32_t id = t.Get(trainers, tr, "pokemonDataID", k);
      if (id == 0 || (flags & (1u << k)) != 0 || id >= rows || t.Get(pokemon, id, "pokemonID") == 0) continue;
      if (seen.insert(id).second) team.entries.push_back(id);
    }
    if (!team.entries.empty()) teams.push_back(std::move(team));
  }
  return teams;
}

struct LevelBand {
  uint32_t lo = 0, hi = 0;
};
LevelBand BandOf(const Tables& t, const std::string& prefix, const std::vector<DeckTeam>& teams, const DeckTeam& team, uint32_t level) {
  if (prefix != "hundred") return {level, level};
  LevelBand b{kMaxLevel, 0};
  const uint32_t group = (team.trainer - 1) / kMtBattleGroup;
  for (const DeckTeam& other : teams) {
    if ((other.trainer - 1) / kMtBattleGroup != group) continue;
    for (uint32_t e : other.entries) {
      const uint32_t l = t.Get(prefix + "_pokemon", e, "level");
      b.lo = std::min(b.lo, l);
      b.hi = std::max(b.hi, l);
    }
  }
  return b;
}

void SetDeckMoves(const Tables& t, Result& r, const std::string& table, uint32_t entry, uint32_t species, uint32_t level) {
  const auto moves = NaturalMoves(t, species, level);
  for (uint32_t k = 0; k < 4; k++) r.mod.Set(table, entry, Field("wazaID", k), moves[k]);
}

bool RandomizeDeck(const Tables& t, const Species& sp, const er::Settings& s, const BattleKind& kind, Result& r, std::string& error) {
  const auto& sc = GetSchema();
  const std::string prefix = kind.prefix, pokemon = prefix + "_pokemon";
  if (t.T(prefix + "_trainers") == nullptr || t.T(pokemon) == nullptr || t.T(pokemon)->places.empty()) {
    r.mod.spoiler.push_back(std::string(kind.label) + ": this game has no such teams; nothing changed");
    return true;
  }
  if (!t.Need(pokemon, {"pokemonID", "level", "wazaID", "holdItem", "seikakuID", "randomSetting"}, error) ||
      !t.Need(prefix + "_trainers", {"darkPokemonFlags", "pokemonDataID"}, error) || !t.Need("item_data_prime", {"itemSoubiDataId", "name"}, error)) {
    return false;
  }
  er::Rng rng = er::Rng::Stream(s.seed, std::string("battles.") + prefix);
  er::Rng itemRng = er::Rng::Stream(s.seed, std::string("battles.items.") + prefix);
  er::Rng natureRng = er::Rng::Stream(s.seed, std::string("battles.natures.") + prefix);
  const uint32_t legend = s.Get(sc, "legendaries"), levelMode = s.Get(sc, "trainer_levels"), itemMode = s.Get(sc, "trainer_items"),
                 natureMode = s.Get(sc, "trainer_natures");
  const bool similar = s.Get(sc, "battle_similar") == 0, natural = s.Get(sc, "battle_moves") == 0;
  std::vector<uint32_t> itemPool;
  if (itemMode == 1) {
    for (uint32_t item : HeldItemPool(t)) {
      if (item != kItemRefusedA && item != kItemRefusedB) itemPool.push_back(item);
    }
    if (itemPool.size() < 12) {
      error = "too few held items found on the disc (" + std::to_string(itemPool.size()) + ")";
      return false;
    }
  }
  const std::vector<DeckTeam> teams = DeckTeams(t, prefix);
  for (const DeckTeam& team : teams) {
    std::vector<bool> used(sp.bst.size(), false);
    std::set<uint32_t> items;
    for (uint32_t e : team.entries) {
      const uint32_t old = t.Get(pokemon, e, "pokemonID");
      if (old == 0 || old >= sp.bst.size()) continue;
      const bool legendOk = legend == 2 || (legend == 1 && sp.legendary[old]);
      std::vector<uint32_t> pool;
      for (uint32_t x : sp.pool) {
        if (legendOk || !sp.legendary[x]) pool.push_back(x);
      }
      if (legend == 1 && sp.legendary[old]) {
        std::vector<uint32_t> only;
        for (uint32_t x : pool) {
          if (sp.legendary[x]) only.push_back(x);
        }
        if (!only.empty()) pool = only;
      }
      const uint32_t now = Pick(rng, pool, sp, old, similar, &used);
      used[now] = true;
      r.mod.Set(pokemon, e, "pokemonID", now);
      const uint32_t level = t.Get(pokemon, e, "level");
      uint32_t newLevel = level;
      if (levelMode != 0 && level != 0) {
        const LevelBand band = BandOf(t, prefix, teams, team, level);
        if (levelMode == kLevelsByStrength) newLevel = er::LevelForStrength(level, sp.bst[old], sp.bst[now], kMaxLevel);
        else if (levelMode < std::size(kLevelPercents)) newLevel = er::ScaleLevel(level, kLevelPercents[levelMode], kMaxLevel);
        newLevel = std::clamp(newLevel, band.lo, band.hi);
        if (newLevel != level) r.mod.Set(pokemon, e, "level", newLevel);
      }
      if (natural) SetDeckMoves(t, r, pokemon, e, now, newLevel);
      if (itemMode == 1) {
        uint32_t item = 0;
        for (int tries = 0; tries < 200; tries++) {
          item = itemPool[itemRng.Below(static_cast<uint32_t>(itemPool.size()))];
          if (items.insert(item).second) break;
          item = 0;
        }
        r.mod.Set(pokemon, e, "holdItem", item);
      } else if (itemMode == 2) {
        r.mod.Set(pokemon, e, "holdItem", 0);
      }
      if (natureMode == 1 && t.Get(pokemon, e, "randomSetting") == 0) r.mod.Set(pokemon, e, "seikakuID", natureRng.Below(kNatureCount));
      r.mod.spoiler.push_back(std::string(kind.label) + " " + t.Name(prefix + "_trainer", team.trainer) + ": " + t.Name("species", old) + " -> " +
                              t.Name("species", now) + " (level " + std::to_string(newLevel) + ")");
    }
  }
  return true;
}

bool OtherBattles(const Tables& t, const Species& sp, const er::Settings& s, Result& r, std::string& error) {
  const auto& sc = GetSchema();
  for (const BattleKind& kind : kBattleKinds) {
    if (s.Get(sc, kind.switchId) != 0 && !RandomizeDeck(t, sp, s, kind, r, error)) return false;
  }
  return true;
}

bool VerifyBattles(const Tables& t, const Species& sp, const er::Settings& s, const Result& r, std::string& error) {
  const auto& sc = GetSchema();
  const uint32_t legend = s.Get(sc, "legendaries"), itemMode = s.Get(sc, "trainer_items");
  const std::set<uint32_t> pool(sp.pool.begin(), sp.pool.end());
  auto value = [&](const std::string& table, uint32_t entry, const std::string& field) { return NowValue(t, r, table, entry, field); };
  auto fail = [&](const std::string& what) {
    error = "generator check failed: " + what;
    return false;
  };
  std::set<uint32_t> itemPool;
  if (itemMode == 1) {
    for (uint32_t item : HeldItemPool(t)) itemPool.insert(item);
  }
  for (const BattleKind& kind : kBattleKinds) {
    if (s.Get(sc, kind.switchId) == 0) continue;
    const std::string prefix = kind.prefix, pokemon = prefix + "_pokemon", trainers = prefix + "_trainers";
    if (t.T(pokemon) == nullptr || t.T(trainers) == nullptr) continue;
    const std::vector<DeckTeam> teams = DeckTeams(t, prefix);
    std::set<uint32_t> normal;
    for (const DeckTeam& team : teams) normal.insert(team.entries.begin(), team.entries.end());
    if (const auto changed = r.mod.tables.find(pokemon); changed != r.mod.tables.end()) {
      for (const auto& [entry, fields] : changed->second) {
        if (normal.count(entry) == 0) return fail(pokemon + " #" + std::to_string(entry) + " changed outside a trainer's normal slot");
        for (const auto& [field, v] : fields) {
          if (field.rfind("wazaID", 0) == 0 || field == "holdItem" || field == "level" || field == "pokemonID" || field == "seikakuID") continue;
          return fail(pokemon + " #" + std::to_string(entry) + ": " + field + " changed, which no switch of the other battles does");
        }
      }
    }
    for (const DeckTeam& team : teams) {
      std::set<uint32_t> species, items;
      for (uint32_t e : team.entries) {
        const uint32_t before = t.Get(pokemon, e, "pokemonID"), now = value(pokemon, e, "pokemonID");
        if (!species.insert(now).second) return fail(std::string(kind.label) + " trainer " + std::to_string(team.trainer) + ": one species twice in a team");
        if (now != before) {
          if (pool.count(now) == 0) return fail(pokemon + " #" + std::to_string(e) + " got a species outside the pool");
          if (sp.legendary[now] && legend == 0) return fail("a legendary in " + std::string(kind.label) + " with legendaries off");
          if (sp.legendary[now] && legend == 1 && !sp.legendary[before]) return fail("a legendary in " + std::string(kind.label) + " where the disc had none");
        }
        const uint32_t item = value(pokemon, e, "holdItem");
        if (item != t.Get(pokemon, e, "holdItem")) {
          if (itemMode == 1 && itemPool.count(item) == 0) return fail("a held item outside the pool in " + std::string(kind.label));
          if (item == kItemRefusedA || item == kItemRefusedB) return fail("a held item the tool-battle rules refuse");
          if (item != 0 && !items.insert(item).second) return fail(std::string(kind.label) + " trainer " + std::to_string(team.trainer) + ": one item twice in a team");
        } else if (item != 0) {
          items.insert(item);
        }
        const uint32_t level = value(pokemon, e, "level"), discLevel = t.Get(pokemon, e, "level");
        if (level < 1 || level > kMaxLevel) return fail("a level outside 1-100 in " + std::string(kind.label));
        if (level != discLevel) {
          const LevelBand band = BandOf(t, prefix, teams, team, discLevel);
          if (level < band.lo || level > band.hi) return fail(std::string(kind.label) + ": a level outside the battle's own levels");
        }
        const uint32_t nature = value(pokemon, e, "seikakuID");
        if (nature != t.Get(pokemon, e, "seikakuID") && (nature >= kNatureCount || t.Get(pokemon, e, "randomSetting") != 0)) return fail("a nature that can't be set");
      }
    }
  }
  return true;
}

bool Verify(const Tables& t, const Species& sp, const StoryTeams& st, const er::Settings& s, const Result& r, std::string& error) {
  const auto& sc = GetSchema();
  const uint32_t legend = s.Get(sc, "legendaries");
  std::set<uint32_t> pool(sp.pool.begin(), sp.pool.end());
  auto value = [&](const std::string& table, uint32_t entry, const std::string& field) {
    auto ti = r.mod.tables.find(table);
    if (ti != r.mod.tables.end()) {
      auto ei = ti->second.find(entry);
      if (ei != ti->second.end()) {
        auto fi = ei->second.find(field);
        if (fi != ei->second.end()) return fi->second;
      }
    }
    return t.Get(table, entry, field);
  };
  auto fail = [&](const std::string& what) {
    error = "generator check failed: " + what;
    return false;
  };
  std::set<uint32_t> shadowSpecies;
  for (uint32_t id : st.shadows) {
    const uint32_t deck = t.Get("darkpokemon_shadow", id, "deckPokemonID");
    const uint32_t before = t.Get("story_pokemon", deck, "pokemonID"), now = value("story_pokemon", deck, "pokemonID");
    if (before != now) {
      if (pool.count(now) == 0) return fail("Shadow #" + std::to_string(id) + " got a species outside the pool");
      if (sp.legendary[now] && legend == 0) return fail("a legendary Shadow with legendaries off");
      if (sp.legendary[now] && legend == 1 && !sp.legendary[before]) return fail("a legendary Shadow where the disc had none");
      if (before == lugiaOf(sp, s) && s.Get(sc, "shadow.keep_lugia")) return fail("Shadow Lugia changed");
    }
    shadowSpecies.insert(now);
  }
  if (s.Get(sc, "shadow") && shadowSpecies.size() != st.shadows.size()) return fail("two Shadows of the same species");
  if (s.Get(sc, "shadow") && s.Get(sc, "shadow.one_per_line") != 0) {
    std::set<uint32_t> lines;
    for (uint32_t x : shadowSpecies) {
      if (x < sp.line.size() && !lines.insert(sp.line[x]).second) return fail("two Shadows of the same evolution line");
    }
  }
  std::set<uint32_t> listSpecies;
  uint32_t listReal = 0;
  for (uint32_t i = 1; i < std::min(t.Count("darkPokemonList"), t.Count("darkpokemon_shadow")); i++) {
    const uint32_t deck = t.Get("darkpokemon_shadow", i, "deckPokemonID");
    if (deck == 0) continue;
    const uint32_t listNow = value("darkPokemonList", i, "pokemonID");
    if (t.Get("darkPokemonList", i, "pokemonID") == t.Get("story_pokemon", deck, "pokemonID") &&
        listNow != value("story_pokemon", deck, "pokemonID")) {
      return fail("Shadow #" + std::to_string(i) + "'s species in the Shadow list differs from its battle Pokemon");
    }
    listReal++;
    listSpecies.insert(listNow);
  }
  if (s.Get(sc, "shadow") && listSpecies.size() != listReal) return fail("two Shadow list entries of the same species");
  if (r.mod.tables.count("item_waza_machine_no") != 0) {
    const bool fair = s.Get(sc, "tm_moves") == 2;
    const TmMoves tm = ReadTmMoves(t, fair);
    std::set<uint32_t> seen;
    for (uint32_t m = 0; m < t.Count("item_waza_machine_no"); m++) {
      const uint32_t before = t.Get("item_waza_machine_no", m, "wazaID"), now = value("item_waza_machine_no", m, "wazaID");
      if (now != 0 && !seen.insert(now).second) return fail("two TMs teach the same move");
      if (now == before) continue;
      if (!TmMoveUsable(t, now)) return fail(TmName(m) + " got a move that can't be used");
      if (fair && OneHitKo(t, now)) return fail(TmName(m) + " got a one-hit-KO move with those ruled out");
      const auto item = tm.itemOf.find(m);
      if (item == tm.itemOf.end() || t.Get("waza_data", before, "hidenFlag") != 0) return fail("a machine that is no TM changed");
      if (t.PackMoveAt(now) == nullptr && value("item_data_prime", item->second, "doc") != TmDescription(t, tm, now)) {
        return fail(TmName(m) + "'s description is not its new move's");
      }
    }
  }
  if (const auto pokemon = r.mod.tables.find("story_pokemon"); pokemon != r.mod.tables.end()) {
    std::set<uint32_t> normal;
    for (const TeamEntry& e : NormalEntries(t, st)) normal.insert(e.entry);
    const std::vector<uint32_t> itemPool = HeldItemPool(t);
    const std::set<uint32_t> items(itemPool.begin(), itemPool.end());
    for (const auto& [entry, fields] : pokemon->second) {
      for (const auto& [field, v] : fields) {
        if (field != "level" && field != "holdItem" && field != "seikakuID") continue;
        if (normal.count(entry) == 0 && !(field == "level" && r.mod.tables.count("story_pokemon") != 0 && s.Get(sc, "trainer_levels.shadows") != 0 && st.shadowEntries.count(entry) != 0)) {
          return fail("story_pokemon #" + std::to_string(entry) + ": " + field + " changed outside a trainer's normal slot");
        }
        if (field == "level" && (v < 1 || v > kMaxLevel)) return fail("a level outside 1-100");
        if (field == "holdItem" && v != 0 && items.count(v) == 0) return fail("a held item outside the pool");
        if (field == "seikakuID" && v >= kNatureCount) return fail("a nature that doesn't exist");
      }
    }
  }
  if (const auto goods = r.mod.tables.find("shopGoods"); goods != r.mod.tables.end()) {
    const Shops sh = ReadShops(t, s.Get(sc, "shops"));
    std::set<uint32_t> may, pool(sh.pool.begin(), sh.pool.end());
    for (const auto& list : sh.lists) may.insert(list.begin(), list.end());
    for (const auto& [entry, fields] : goods->second) {
      for (const auto& [field, v] : fields) {
        if (may.count(entry) == 0) return fail("shopGoods #" + std::to_string(entry) + " is not a Mart's ordinary item but changed");
        if (v == 0 || pool.count(v) == 0) return fail("a shop got an item outside the pool");
      }
    }
  }
  if (r.mod.tables.count("wazaoshie_data") != 0) {
    const std::set<uint32_t> machines = MachineMoves(t, r);
    std::set<uint32_t> seen;
    for (uint32_t i = 0; i < t.Count("wazaoshie_data"); i++) {
      const uint32_t before = t.Get("wazaoshie_data", i, "id"), now = value("wazaoshie_data", i, "id");
      if (now != 0 && !seen.insert(now).second) return fail("two tutor entries teach the same move");
      if (now == before) continue;
      if (before == 0 || !TmMoveUsable(t, now)) return fail("a tutor entry got a move that can't be used");
      if (machines.count(now) != 0) return fail("a tutor move that a TM teaches");
      if (s.Get(sc, "tutor_moves") == 2 && OneHitKo(t, now)) return fail("a one-hit-KO tutor move with those ruled out");
    }
  }
  for (const char* spot : kSpots) {
    for (uint32_t i = 0; i < t.Count(spot); i++) {
      const uint32_t lo = value(spot, i, "minLevel"), hi = value(spot, i, "maxLevel");
      if (r.mod.tables.count(spot) != 0 && t.Get(spot, i, "id") != 0 && (lo < 1 || hi > kMaxLevel || lo > hi)) {
        return fail("a Poke Spot level outside 1-100");
      }
    }
  }
  const bool every = GetSchema().CodeVersion(s) >= 9 && s.Get(sc, "abilities.all") != 0 && s.Get(sc, "abilities") != 0;
  for (const auto& [table, entries] : r.mod.tables) {
    for (const auto& [entry, fields] : entries) {
      for (const auto& [field, v] : fields) {
        const bool species = (table == "story_pokemon" && field == "pokemonID") || (field == "id" && table.rfind("esabapokemondata", 0) == 0);
        if (species && pool.count(v) == 0) return fail(table + " #" + std::to_string(entry) + " got a species outside the pool");
        if (species && table != "story_pokemon" && sp.legendary[v] && legend != 2) return fail("a legendary in a Poke Spot");
        if (species && table == "story_pokemon" && st.shadowEntries.count(entry) == 0 && sp.legendary[v] && legend != 2) {
          return fail("a legendary trainer Pokemon with legendaries limited");
        }
        if (field.rfind("tokuseiDataId", 0) == 0 && (v == kAbilityWonderGuard || v == kAbilityForecast)) return fail("a banned ability");
        if (field.rfind("tokuseiDataId", 0) == 0 && every && !AbilityHandable(t, v, s.Get(sc, "abilities.rules"))) return fail("an ability that is banned or does nothing in the game");
        if (table == "floor_tresure_list" && field == "item" && t.Get("item_data_prime", ItemEntry(t, t.Get(table, entry, "item")), "important") != 0) {
          return fail("a key item moved");
        }
      }
    }
  }
  if (s.Get(sc, "starter")) {
    const StarterPlan& p = r.starter;
    if (!p.on || p.count == 0 || p.count > 3 || (p.choice == 1) != (p.count == 3)) return fail("the starter plan is not as the switches say");
    const bool similar = s.Get(sc, "starter.similar") == 0;
    std::set<uint32_t> families;
    for (uint32_t k = 0; k < p.count; k++) {
      const uint32_t x = p.species[k];
      if (pool.count(x) == 0) return fail("the starter is a species outside the pool");
      if (p.choice != 2 && x == kStarterEevee) return fail("a randomized starter that is Eevee");
      if (p.second && p.choice != 2 && x == p.species2) return fail("both starters are the same species");
      if (sp.legendary[x] && (similar || legend != 2) && p.choice != 2) return fail("a legendary starter with those ruled out");
      if (p.choice == 1 && !families.insert(sp.family[x]).second) return fail("two of the three starters from one family");
      if (p.moves[k][0] == 0) return fail("a starter without a first move");
      for (uint32_t m = 0; m < 4; m++) {
        if (!p.natural && p.moves[k][m] != p.base.moves[0][m]) return fail("a starter's moves are not Eevee's with \"kept\"");
      }
    }
    if (p.second != (p.base.count >= 2 && p.base.species[1] != 0)) return fail("the second starter is not as the game has it");
    if (p.second) {
      if (pool.count(p.species2) == 0 && p.choice != 2) return fail("the second starter is a species outside the pool");
      if (p.moves2[0] == 0) return fail("a second starter without a first move");
    }
  }
  return true;
}

}

const er::Schema& GetSchema() {
  static const er::Schema schema = MakeSchema();
  return schema;
}

bool StyleFromName(const std::string& name, Style& out) {
  if (name == "light") out = Style::Light;
  else if (name == "classic") out = Style::Classic;
  else if (name == "chaos") out = Style::Chaos;
  else if (name == "custom") out = Style::Custom;
  else return false;
  return true;
}

void ApplyStyle(er::Settings& s, Style style) {
  const auto& sc = GetSchema();
  if (style == Style::Custom) {
    s.values.resize(sc.switches.size(), 0);
    s.Set(sc, "trainers.moves", 1);
    return;
  }
  s.values.assign(sc.switches.size(), 0);
  const bool chaos = style == Style::Chaos;
  const uint32_t fair = chaos ? 0 : 1;
  s.Set(sc, "wild", 1);
  s.Set(sc, "wild.similar", fair);
  s.Set(sc, "shadow", 1);
  s.Set(sc, "shadow.similar", fair);
  s.Set(sc, "shadow.keep_lugia", 1);
  s.Set(sc, "items.ground", chaos ? 1 : 2);
  s.Set(sc, "items.named", chaos ? 1 : 0);
  s.Set(sc, "legendaries", chaos ? 2 : 1);
  if (style == Style::Light) return;
  s.Set(sc, "trainers", 1);
  s.Set(sc, "trainers.similar", fair);
  s.Set(sc, "trainers.moves", 1);
  s.Set(sc, "trainers.no_dupes", fair);
  s.Set(sc, "abilities", 1);
  s.Set(sc, "abilities.family", fair);
  s.Set(sc, "tm_compat", 1);
  s.Set(sc, "tm_moves", chaos ? 1 : 2);
}

namespace {
std::vector<Gen4Species> sGen4;
std::vector<Gen4Species> sGen57;
std::vector<Gen4Species> sGenAll;
int sLearnsetGen = 0;
xd::learnsets::Lists sLearnsets;
}

void SetGen4Species(std::vector<Gen4Species> species) { sGen4 = std::move(species); }

void SetLearnsets(int gen, xd::learnsets::Lists lists) {
  sLearnsetGen = gen;
  sLearnsets = std::move(lists);
}

namespace {
bool sPlaythroughLearnsets = false;
}
void SetPlaythroughLearnsets(bool on) { sPlaythroughLearnsets = on; }

int CodeLearnsetGen(const std::string& code) {
  er::Settings s;
  bool seedOnly = false;
  std::string error;
  if (!er::DecodeCode(GetSchema(), code, s, seedOnly, error) || seedOnly) return 0;
  return SettingsLearnsetGen(s);
}

int SettingsLearnsetGen(const er::Settings& s) {
  const uint32_t v = s.Get(GetSchema(), "learnsets");
  if (v >= 1 && v <= 3) return static_cast<int>(v) + 4;
  return s.Get(GetSchema(), "learnsets.gen4") != 0 ? 4 : 0;
}

void SetSettingsLearnsetGen(er::Settings& s, int gen) {
  s.Set(GetSchema(), "learnsets", gen >= 5 && gen <= 7 ? static_cast<uint32_t>(gen - 4) : 0);
  s.Set(GetSchema(), "learnsets.gen4", gen == 4 ? 1 : 0);
}

bool LoadSpeciesFile(const std::filesystem::path& file, std::vector<Gen4Species>& outAll, size_t minCount, std::string& error) {
  std::ifstream in(file);
  if (!in) {
    error = "cannot read " + file.string();
    return false;
  }
  std::vector<Gen4Species> all;
  std::string line;
  while (std::getline(in, line)) {
    if (line.rfind("sp ", 0) != 0) continue;
    std::vector<std::vector<uint32_t>> parts(1);
    std::string word;
    size_t at = 3;
    std::vector<std::string> words;
    for (size_t i = at; i <= line.size(); i++) {
      if (i == line.size() || line[i] == ' ') {
        if (!word.empty()) words.push_back(word);
        word.clear();
      } else {
        word += line[i];
      }
    }
    for (const std::string& w : words) {
      if (w == "|") parts.emplace_back();
      else parts.back().push_back(static_cast<uint32_t>(std::strtoul(w.c_str(), nullptr, 10)));
    }
    if (parts.size() != 6 || parts[0].size() != 9 || parts[1].size() != 2 || parts[2].size() != 2 || parts[3].size() != 5 ||
        parts[4].size() != 20 || parts[5].size() != 20) {
      error = "a line of " + file.string() + " is not as expected";
      return false;
    }
    Gen4Species g;
    g.id = parts[0][0], g.dex = parts[0][1], g.legendary = parts[0][2] != 0;
    for (int k = 0; k < 6; k++) g.stats[k] = parts[0][3 + k];
    for (int k = 0; k < 2; k++) g.types[k] = parts[1][k], g.abilities[k] = parts[2][k];
    for (int k = 0; k < 5; k++) g.evolves[k] = parts[3][k];
    for (int k = 0; k < 20; k++) g.level[k] = parts[4][k], g.move[k] = parts[5][k];
    g.name = "Gen4#" + std::to_string(g.dex);
    all.push_back(g);
  }
  {
    std::ifstream tin(file.parent_path() / "tables.txt");
    std::map<uint32_t, std::string> names;
    while (std::getline(tin, line)) {
      uint32_t dex = 0, id = 0;
      char name[64] = {};
      if (std::sscanf(line.c_str(), "species %u %u %63s", &dex, &id, name) == 3 && name[0] != '#') names[id] = name;
    }
    for (Gen4Species& g : all) {
      const auto it = names.find(g.id);
      if (it != names.end()) {
        g.name = it->second;
        for (char& c : g.name) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      }
    }
  }
  {
    std::ifstream jin(file.parent_path() / "data" / "02_species.json", std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(jin)), std::istreambuf_iterator<char>());
    std::map<uint32_t, uint32_t> byDex;
    size_t at = 0;
    while ((at = text.find("\"get\":", at)) != std::string::npos) {
      const uint32_t rate = static_cast<uint32_t>(std::strtoul(text.c_str() + at + 6, nullptr, 10));
      const size_t nx = text.find("\"numPokemon\":", at);
      const size_t brace = text.find('}', at);
      if (nx == std::string::npos) break;
      if (brace == std::string::npos || nx < brace || text.find('{', at + 1) > nx) {
        const uint32_t dex = static_cast<uint32_t>(std::strtoul(text.c_str() + nx + 13, nullptr, 10));
        byDex.emplace(dex, rate);
      }
      at += 6;
    }
    for (Gen4Species& g : all) {
      const auto it = byDex.find(g.dex);
      if (it != byDex.end()) g.catchRate = it->second;
    }
  }
  if (all.size() < minCount) {
    error = file.string() + " lists too few species";
    return false;
  }
  outAll = std::move(all);
  return true;
}

std::vector<PackMove> sGen4Moves, sGen57Moves;
std::vector<PackForm> sPackForms;

namespace {
bool ReadJson(const std::filesystem::path& file, engine::mods::json::Value& out) {
  std::ifstream in(file, std::ios::binary);
  if (!in) return false;
  const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  engine::mods::json::Reader reader(text);
  return reader.Document(out);
}

const engine::mods::json::Value* Field(const engine::mods::json::Value& v, const char* name) {
  if (v.kind != engine::mods::json::Value::Kind::Object) return nullptr;
  const auto it = v.fields.find(name);
  return it != v.fields.end() ? &it->second : nullptr;
}

const char* const kGen4Failing[] = {"Stealth Rock", "Trick Room", "Tailwind", "Gravity", "Magnet Rise", "Aqua Ring", "Toxic Spikes", "Lucky Chant", "Acupressure",
                                    "Defog", "Miracle Eye", "Gastro Acid", "Worry Seed", "Embargo", "Heal Block", "Captivate", "Power Swap", "Guard Swap",
                                    "Heart Swap", "Psycho Shift", "Me First", "Copycat", "Healing Wish", "Lunar Dance", "Power Trick"};

bool ReadMoveFile(const std::filesystem::path& file, std::vector<std::pair<std::string, PackMove>>& out) {
  engine::mods::json::Value root;
  if (!ReadJson(file, root)) return false;
  const auto* add = Field(root, "add");
  const auto* moves = add != nullptr ? Field(*add, "moves") : nullptr;
  if (moves == nullptr) return false;
  for (const std::string& key : moves->order) {
    const engine::mods::json::Value& m = moves->fields.at(key);
    PackMove p;
    p.name = key;
    if (const auto* text = Field(m, "text")) {
      for (const auto& [k, v] : text->fields) {
        if (v.kind != engine::mods::json::Value::Kind::String) continue;
        if (k == "name") p.name = v.text;
        else if (k == "doc") p.doc = v.text;
        else if (k.rfind("doc.", 0) == 0) p.docIn[k.substr(4)] = v.text;
      }
    }
    out.emplace_back(key, std::move(p));
  }
  return true;
}
}

bool LoadGen4Species(const std::filesystem::path& file, std::string& error) {
  if (!LoadSpeciesFile(file, sGen4, 100, error)) return false;
  sGen4Moves.clear();
  std::vector<std::pair<std::string, PackMove>> moves;
  if (ReadMoveFile(file.parent_path() / "data" / "01_moves.json", moves) && moves.size() == 113 && moves.front().first == "Roost" && moves[91].first == "Stealth Rock" &&
      moves.back().first == "Shadow Force") {
    for (size_t k = 0; k < moves.size(); k++) {
      PackMove p = std::move(moves[k].second);
      p.national = 355 + static_cast<uint32_t>(k);
      p.works = std::find_if(std::begin(kGen4Failing), std::end(kGen4Failing), [&](const char* f) { return moves[k].first == f; }) == std::end(kGen4Failing);
      sGen4Moves.push_back(std::move(p));
    }
  }
  return true;
}

void ReadPackAbilities(const std::filesystem::path& folder) {
  gPackAbilities.clear();
  {
    std::ifstream in(folder / "abilities.txt");
    std::string line;
    while (std::getline(in, line)) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      if (line.empty() || line[0] == '#' || line.rfind("format", 0) == 0) continue;
      const size_t a = line.find('	');
      if (a == std::string::npos) continue;
      const uint32_t id = static_cast<uint32_t>(std::strtoul(line.c_str(), nullptr, 10));
      const size_t b = line.find('	', a + 1);
      if (id < kFirstPackAbility || id > 255) continue;
      gPackAbilities[id].name = UpperName(line.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1));
    }
  }
  std::ifstream in(folder / "battle" / "abilities.json", std::ios::binary);
  if (!in) return;
  const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  int depth = 0;
  uint32_t id = 0;
  int keys = 0;
  for (size_t i = 0; i < text.size(); i++) {
    const char c = text[i];
    if (c == '"') {
      size_t e = i + 1;
      while (e < text.size() && text[e] != '"') e += text[e] == '\\' ? 2 : 1;
      size_t f = e + 1;
      while (f < text.size() && std::isspace(static_cast<unsigned char>(text[f]))) f++;
      if (depth == 3 && f < text.size() && text[f] == ':') {
        keys++;
        if (text.compare(i + 1, e - i - 1, "id") == 0 && e - i - 1 == 2) id = static_cast<uint32_t>(std::strtoul(text.c_str() + f + 1, nullptr, 10));
      }
      i = e;
    } else if (c == '{' || c == '[') {
      depth++;
      if (depth == 3 && c == '{') {
        id = 0;
        keys = 0;
      }
    } else if (c == '}' || c == ']') {
      if (depth == 3 && c == '}' && id != 0 && keys >= 2) gPackAbilities[id].effect = true;
      depth--;
    }
  }
}

bool LoadGen57Species(const std::filesystem::path& file, std::string& error) {
  if (!LoadSpeciesFile(file, sGen57, 300, error)) return false;
  ReadPackAbilities(file.parent_path());
  const std::filesystem::path folder = file.parent_path();
  sGen57Moves.clear();
  sPackForms.clear();
  std::vector<std::pair<std::string, PackMove>> moves;
  engine::mods::json::Value report;
  if (ReadMoveFile(folder / "data" / "01_moves.json", moves) && ReadJson(folder / "moves_report.json", report) && report.kind == engine::mods::json::Value::Kind::Array) {
    std::map<std::string, std::pair<uint32_t, bool>> byName;
    for (const auto& e : report.items) {
      const auto *id = Field(e, "id"), *name = Field(e, "name"), *status = Field(e, "status");
      if (id != nullptr && name != nullptr && status != nullptr) byName[name->text] = {static_cast<uint32_t>(id->number), status->text != "name only"};
    }
    bool ok = true;
    std::vector<PackMove> made;
    for (auto& [key, p] : moves) {
      const auto it = byName.find(key);
      if (it == byName.end() || it->second.first != 468 + made.size()) { ok = false; break; }
      p.national = it->second.first;
      p.works = it->second.second;
      made.push_back(std::move(p));
    }
    if (ok) {
      for (const char* lang : {"fr", "ge", "it", "sp", "jp"}) {
        std::vector<std::pair<std::string, PackMove>> other;
        if (!ReadMoveFile(folder / (std::string("data_") + lang) / "01_moves.json", other)) continue;
        std::map<std::string, std::string> docs;
        for (auto& [key, p] : other) docs[key] = p.doc;
        for (size_t k = 0; k < made.size(); k++) {
          if (const auto it = docs.find(moves[k].first); it != docs.end() && !it->second.empty()) made[k].docIn[lang] = it->second;
        }
      }
      sGen57Moves = std::move(made);
    }
  }
  {
    engine::mods::json::Value forms;
    std::set<std::string> alolan;
    std::ifstream in(folder / "forms.txt");
    std::string line;
    while (std::getline(in, line)) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      if (line.rfind("form ", 0) != 0) continue;
      const size_t a = line.find('|', 5), b = a == std::string::npos ? a : line.find('|', a + 1);
      if (b != std::string::npos && line.compare(b + 1, 5, "alola") == 0 && (line.size() == b + 6 || line[b + 6] == '|')) alolan.insert(line.substr(5, a - 5));
    }
    const auto* add = ReadJson(folder / "data" / "03_forms.json", forms) ? Field(forms, "add") : nullptr;
    const auto* pokemon = add != nullptr ? Field(*add, "pokemon") : nullptr;
    if (pokemon != nullptr) {
      for (const std::string& key : pokemon->order) {
        PackForm f;
        f.name = key;
        if (const auto* n = Field(pokemon->fields.at(key), "numPokemon")) f.national = static_cast<uint32_t>(n->number);
        if (const auto* c = Field(pokemon->fields.at(key), "copy")) {
          if (c->kind == engine::mods::json::Value::Kind::Number) f.copyRow = static_cast<uint32_t>(c->number);
          else f.copy = c->text;
        }
        f.alolan = alolan.count(key) != 0;
        sPackForms.push_back(std::move(f));
      }
    }
  }
  return true;
}

void SetPackMoves(std::vector<PackMove> gen4, std::vector<PackMove> gen57, std::vector<PackForm> forms) {
  sGen4Moves = std::move(gen4);
  sGen57Moves = std::move(gen57);
  sPackForms = std::move(forms);
}

void TranslateGen4Species(const std::function<void(Gen4Species&)>& fix) {
  for (Gen4Species& g : sGen4) fix(g);
}

void TranslateGen57Species(const std::function<void(Gen4Species&)>& fix) {
  for (Gen4Species& g : sGen57) fix(g);
}

bool CodeIncludesGen4(const std::string& code) {
  er::Settings s;
  bool seedOnly = false;
  std::string error;
  ApplyStyle(s, Style::Classic);
  return er::DecodeCode(GetSchema(), code, s, seedOnly, error) && (s.Get(GetSchema(), "gen4") != 0 || s.Get(GetSchema(), "gen57") != 0);
}

MoveKindCount CountMoveKinds(const em::DataCatalog& catalog, const em::EntryReader& read, const Result& r) {
  MoveKindCount c;
  Tables t(catalog, read);
  const auto count = [&](uint32_t move, uint32_t& damaging, uint32_t& status, uint32_t& ohko) {
    if (move == 0 || move >= t.Count("waza_data")) return;
    (t.Get("waza_data", move, "iryoku") != 0 ? damaging : status)++;
    if (OneHitKo(t, move)) ohko++;
  };
  std::set<uint32_t> tms;
  for (uint32_t item = 1; item < t.Count("item_data_prime"); item++) {
    if (t.Get("item_data_prime", item, "kind") == kItemKindTm) tms.insert(t.Get("item_data_prime", item, "buff"));
  }
  for (uint32_t m = 0; m < t.Count("item_waza_machine_no"); m++) {
    const uint32_t disc = t.Get("item_waza_machine_no", m, "wazaID");
    if (tms.count(m) == 0 || disc == 0 || disc >= t.Count("waza_data") || t.Get("waza_data", disc, "hidenFlag") != 0) continue;
    count(NowValue(t, r, "item_waza_machine_no", m, "wazaID"), c.tmDamaging, c.tmStatus, c.tmOhko);
  }
  for (uint32_t i = 0; i < t.Count("wazaoshie_data"); i++) count(NowValue(t, r, "wazaoshie_data", i, "id"), c.tutorDamaging, c.tutorStatus, c.tutorOhko);
  return c;
}

bool MoveKindsFixCode(const std::string& code, std::string& fixed) {
  const auto& sc = GetSchema();
  if (sc.Find("move_kinds_xg") < 0) return false;
  er::Settings s;
  ApplyStyle(s, Style::Classic);
  bool seedOnly = false;
  std::string error;
  if (!er::DecodeCode(sc, code, s, seedOnly, error)) return false;
  if (s.Get(sc, "tm_moves") == 0 && s.Get(sc, "tutor_moves") == 0) return false;
  if (s.Get(sc, "move_kinds_xg") != 0) return false;
  if (sc.CodeVersion(s) < 9 && s.Get(sc, "shadow.keep_lugia") != 0 && sc.Find("shadow.lugia_dex_order") >= 0) s.Set(sc, "shadow.lugia_dex_order", 1);
  s.Set(sc, "move_kinds_xg", 1);
  fixed = er::EncodeCode(sc, s);
  return true;
}

MoveKindsFixDiff CompareMoveKindsFix(const Result& before, const Result& after) {
  MoveKindsFixDiff d;
  const auto allowed = [](const std::string& table, const std::string& field) {
    return (table == "item_waza_machine_no" && field.rfind("wazaID", 0) == 0) || (table == "wazaoshie_data" && field == "id") ||
           (table == "item_data_prime" && field == "doc");
  };
  const auto other = [&](const std::string& what) {
    if (d.others.size() < 20) d.others.push_back(what);
    else if (d.others.size() == 20) d.others.push_back("...");
  };
  std::set<std::tuple<std::string, uint32_t, std::string>> keys;
  for (const Result* r : {&before, &after}) {
    for (const auto& [table, entries] : r->mod.tables) {
      for (const auto& [entry, fields] : entries) {
        for (const auto& [field, value] : fields) keys.insert({table, entry, field});
      }
    }
  }
  const auto value = [](const Result& r, const std::string& table, uint32_t entry, const std::string& field, bool& set) -> uint32_t {
    set = false;
    const auto t = r.mod.tables.find(table);
    if (t == r.mod.tables.end()) return 0;
    const auto e = t->second.find(entry);
    if (e == t->second.end()) return 0;
    const auto f = e->second.find(field);
    if (f == e->second.end()) return 0;
    set = true;
    return f->second;
  };
  for (const auto& [table, entry, field] : keys) {
    bool setA = false, setB = false;
    const uint32_t a = value(before, table, entry, field, setA), b = value(after, table, entry, field, setB);
    if (setA == setB && a == b) {
      d.same++;
      continue;
    }
    if (!allowed(table, field)) {
      other(table + " #" + std::to_string(entry) + " " + field + ": " + (setA ? std::to_string(a) : "disc") + " -> " + (setB ? std::to_string(b) : "disc"));
      continue;
    }
    (table == "wazaoshie_data" ? d.tutorMoves : table == "item_data_prime" ? d.tmDocs : d.tmMoves)++;
  }
  std::set<uint32_t> ids;
  for (const auto& [id, words] : before.text.messages) ids.insert(id);
  for (const auto& [id, words] : after.text.messages) ids.insert(id);
  for (uint32_t id : ids) {
    const auto a = before.text.messages.find(id), b = after.text.messages.find(id);
    if (a == before.text.messages.end() || b == after.text.messages.end() || a->second != b->second) d.texts++;
  }
  const StarterPlan &p = before.starter, &q = after.starter;
  bool sameStarter = p.on == q.on && p.choice == q.choice && p.count == q.count && p.level == q.level && p.natural == q.natural &&
                     p.second == q.second && p.species2 == q.species2 && p.level2 == q.level2 && p.base.count == q.base.count;
  for (int i = 0; i < 3 && sameStarter; i++) {
    sameStarter = p.species[i] == q.species[i];
    for (int m = 0; m < 4 && sameStarter; m++) sameStarter = p.moves[i][m] == q.moves[i][m];
  }
  for (int m = 0; m < 4 && sameStarter; m++) sameStarter = p.moves2[m] == q.moves2[m];
  for (int i = 0; i < 2 && sameStarter; i++) {
    sameStarter = p.base.species[i] == q.base.species[i] && p.base.level[i] == q.base.level[i];
    for (int m = 0; m < 4 && sameStarter; m++) sameStarter = p.base.moves[i][m] == q.base.moves[i][m];
  }
  if (!sameStarter) other("the starter plan");
  d.ok = d.others.empty();
  return d;
}

bool CodeIncludesGen57(const std::string& code) {
  er::Settings s;
  bool seedOnly = false;
  std::string error;
  ApplyStyle(s, Style::Classic);
  return er::DecodeCode(GetSchema(), code, s, seedOnly, error) && s.Get(GetSchema(), "gen57") != 0;
}

bool Generate(const em::DataCatalog& catalog, const em::EntryReader& read, const er::Settings& s, Result& out, std::string& error,
              const StarterBase* starterBase) {
  const auto& sc = GetSchema();
  out = Result{};
  out.code = er::EncodeCode(sc, s);
  gItemNumbersByEntry = starterBase != nullptr;
  Tables t(catalog, read);
  t.SetXG(starterBase != nullptr);
  t.SetXGMoveKinds(t.XG() && s.Get(sc, "move_kinds_xg") != 0);
  if (s.Get(sc, "gen4")) {
    if (sGen4.empty()) {
      error = "\"Include Gen 4 Pokemon\" is on, but the Gen 4 files are not made (they come from your Pokemon Battle Revolution disc)";
      return false;
    }
    t.UseGen4(&sGen4);
  }
  if (s.Get(sc, "gen57")) {
    if (sGen57.empty() || sGen4.empty()) {
      error = "\"Include Gen 5-7 Pokemon\" is on, but the Gen 5-7 files (and the Gen 4 ones they continue) are not made (they come from your Ultra Sun / Ultra Moon dump)";
      return false;
    }
    sGenAll = sGen4;
    sGenAll.insert(sGenAll.end(), sGen57.begin(), sGen57.end());
    t.UseGen4(&sGenAll, kNationalLastGen57);
  }
  if (const int lg = SettingsLearnsetGen(s); lg != 0) {
    if (sLearnsetGen != lg) {
      error = "this randomizer code takes the Gen " + std::to_string(lg) + " level-up moves, but they are not available";
      return false;
    }
    t.UseLearnsets(&sLearnsets);
  } else if (sPlaythroughLearnsets && sLearnsetGen >= 4) {
    t.UseLearnsets(&sLearnsets);
    out.mod.spoiler.push_back("Level-up moves: the playthrough's Gen " + std::to_string(sLearnsetGen) + " lists (the code names none)");
  }
  if (s.Get(sc, "moves.gen7") != 0 && s.Get(sc, "gen4") != 0 && !t.XG()) {
    const uint32_t discMoves = t.DiscCount("waza_data");
    std::map<uint32_t, const PackMove*> byRow;
    for (size_t k = 0; k < sGen4Moves.size(); k++) byRow[discMoves + static_cast<uint32_t>(k)] = &sGen4Moves[k];
    if (s.Get(sc, "gen57") != 0 && sGen4Moves.size() == 113) {
      for (size_t k = 0; k < sGen57Moves.size(); k++) byRow[discMoves + 113 + static_cast<uint32_t>(k)] = &sGen57Moves[k];
    }
    std::vector<std::pair<uint32_t, PackForm>> forms;
    if (s.Get(sc, "gen57") != 0) {
      const auto norm = [](const std::string& name) {
        std::string out;
        for (char c : name) {
          if (std::isalnum(static_cast<unsigned char>(c))) out += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        return out;
      };
      std::map<std::string, uint32_t> byName;
      for (uint32_t row = 1; row < t.Count("pokemon_data"); row++) {
        if (const uint32_t nat = t.Get("pokemon_data", row, "numPokemon"); nat != 0) byName.emplace(norm(t.Name("species", row)), nat);
      }
      for (size_t k = 0; k < sPackForms.size(); k++) {
        PackForm f = sPackForms[k];
        if (f.national == 0 && f.copyRow != 0) f.national = t.Get("pokemon_data", f.copyRow, "numPokemon");
        if (f.national == 0 && !f.copy.empty()) {
          if (const auto it = byName.find(norm(f.copy)); it != byName.end()) f.national = it->second;
        }
        forms.emplace_back(t.Count("pokemon_data") + static_cast<uint32_t>(k), std::move(f));
      }
    }
    t.UseGen7Moves(std::move(byRow), std::move(forms));
  }
  Species sp;
  if (!ReadSpecies(t, sp, error)) return false;
  if (!FilterGenerations(sp, s, error)) return false;
  if (!t.Need("story_trainers", {"darkPokemonFlags", "pokemonDataID"}, error) ||
      !t.Need("story_pokemon", {"pokemonID", "level", "wazaID"}, error) ||
      !t.Need("darkpokemon_shadow", {"deckPokemonID", "playerLevel"}, error) || !t.Need("darkPokemonList", {"pokemonID"}, error) || !t.Need("floor_tresure_list", {"item"}, error) ||
      !t.Need("item_data_prime", {"important", "price", "name"}, error) || !t.Need("item_data_index", {"value"}, error) ||
      !t.Need("esabapokemondata_E1", {"id"}, error)) {
    return false;
  }
  const StoryTeams teams = ReadTeams(t);
  if (s.Get(sc, "shadow")) {
    uint32_t plain = 0;
    for (uint32_t x : sp.pool) plain += sp.legendary[x] ? 0 : 1;
    if (plain < teams.shadows.size() + 6) {
      error = "the generations left on have too few Pokemon for the " + std::to_string(teams.shadows.size()) + " Shadow Pokemon, each a different species (" + std::to_string(plain) +
              " that are not legendary): turn another generation on";
      return false;
    }
  }
  if (s.Get(sc, "wild")) Wild(t, sp, s, out);
  if (s.Get(sc, "trainers")) Trainers(t, sp, teams, s, out);
  if (s.Get(sc, "shadow")) Shadows(t, sp, teams, s, out);
  if (s.Get(sc, "trainer_levels") || s.Get(sc, "trainer_items") || s.Get(sc, "trainer_natures")) {
    if (!t.Need("story_pokemon", {"holdItem", "seikakuID", "randomSetting"}, error) ||
        !t.Need("item_data_prime", {"itemSoubiDataId", "name"}, error)) {
      return false;
    }
    if (s.Get(sc, "trainer_levels")) TrainerLevels(t, sp, teams, s, out);
    if (s.Get(sc, "trainer_levels") && s.Get(sc, "trainer_levels.shadows")) {
      ShadowLevels(t, sp, teams, s, out);
      out.shadowLevels = true;
    }
    if (s.Get(sc, "trainer_items") && !TrainerItems(t, teams, s, out, error)) return false;
    if (s.Get(sc, "trainer_natures")) TrainerNatures(t, teams, s, out);
  }
  if (!OtherBattles(t, sp, s, out, error)) return false;
  if (s.Get(sc, "items.ground")) GroundItems(t, s, out);
  if (s.Get(sc, "abilities")) Abilities(t, sp, s, out);
  if (s.Get(sc, "tm_compat")) TmCompat(t, sp, s, out);
  if (s.Get(sc, "tm_moves")) {
    if (!t.Need("item_waza_machine_no", {"wazaID"}, error) || !t.Need("item_data_prime", {"kind", "buff", "doc"}, error) ||
        !t.Need("waza_data", {"darkWazaKind", "hidenFlag", "pp", "name", "doc", "seqId"}, error)) {
      return false;
    }
    TmMovesRandom(t, s, out);
  }
  if (s.Get(sc, "wild_levels")) {
    if (!t.Need("esabapokemondata_E1", {"minLevel", "maxLevel"}, error)) return false;
    WildLevels(t, s, out);
  }
  if (s.Get(sc, "shops")) {
    if (!t.Need("shopData", {"mode", "goodsIdx"}, error) || !t.Need("shopGoods", {"value"}, error) ||
        !t.Need("item_data_index", {"value"}, error) || !t.Need("item_data_prime", {"kind", "name"}, error)) {
      return false;
    }
    ShopStock(t, s, out);
  }
  if (s.Get(sc, "tutor_moves")) {
    if (!t.Need("wazaoshie_data", {"id"}, error) || !t.Need("item_waza_machine_no", {"wazaID"}, error) ||
        !t.Need("waza_data", {"darkWazaKind", "hidenFlag", "pp", "name", "seqId"}, error)) {
      return false;
    }
    TutorMoves(t, s, out);
  }
  if (s.Get(sc, "starter") && !Starter(t, sp, s, starterBase != nullptr ? *starterBase : StarterBase{}, out, error)) return false;
  for (auto ti = out.mod.tables.begin(); ti != out.mod.tables.end();) {
    for (auto ei = ti->second.begin(); ei != ti->second.end();) {
      for (auto fi = ei->second.begin(); fi != ei->second.end();) {
        const std::string& name = fi->first;
        const size_t br = name.find('[');
        const uint32_t element = br == std::string::npos ? 0 : static_cast<uint32_t>(std::stoul(name.substr(br + 1)));
        const uint32_t disc = t.Get(ti->first, ei->first, name.substr(0, br), element);
        fi = disc == fi->second ? ei->second.erase(fi) : std::next(fi);
      }
      ei = ei->second.empty() ? ti->second.erase(ei) : std::next(ei);
    }
    ti = ti->second.empty() ? out.mod.tables.erase(ti) : std::next(ti);
  }
  return Verify(t, sp, teams, s, out, error) && VerifyBattles(t, sp, s, out, error);
}

std::string Result::GameJson(const std::string& note) const {
  if (text.Empty()) return mod.ToJson(note);
  er::ModOutput numbers = mod;
  if (const auto items = numbers.tables.find("item_data_prime"); items != numbers.tables.end()) {
    for (uint32_t item : text.ownDescription) {
      const auto e = items->second.find(item);
      if (e == items->second.end()) continue;
      e->second.erase("doc");
      if (e->second.empty()) items->second.erase(e);
    }
    if (items->second.empty()) numbers.tables.erase(items);
  }
  std::string out = numbers.ToJson(note);
  std::string block = ",\n  \"text\": {";
  bool first = true;
  for (const auto& [id, words] : text.messages) {
    block += first ? "\n" : ",\n";
    first = false;
    block += "    \"#" + std::to_string(id) + "\": \"";
    for (char c : words) {
      if (c == '"' || c == '\\') block += '\\';
      block += c;
    }
    block += "\"";
  }
  for (const auto& [language, texts] : text.byLanguage) {
    for (const auto& [id, words] : texts) {
      block += first ? "\n" : ",\n";
      first = false;
      block += "    \"#" + std::to_string(id) + "." + language + "\": \"";
      for (char c : words) {
        if (c == '"' || c == '\\') block += '\\';
        block += c;
      }
      block += "\"";
    }
  }
  block += "\n  }";
  out.insert(out.size() - 3, block);
  return out;
}

bool WriteMod(const Result& r, const er::Settings& s, const std::filesystem::path& folder, std::string& error) {
  std::error_code ec;
  std::filesystem::create_directories(folder / "data", ec);
  if (ec) {
    error = "can't make the folder " + folder.string() + ": " + ec.message();
    return false;
  }
  auto write = [&](const std::filesystem::path& p, const std::string& text) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << text;
    if (!f) error = "can't write " + p.string();
    return static_cast<bool>(f);
  };
  const std::string mod = "{\n  \"id\": \"" + std::string(kModId) + "\",\n  \"name\": \"Randomizer " + r.code +
                          "\",\n  \"version\": \"" + std::to_string(GetSchema().CodeVersion(s)) +
                          "\",\n  \"description\": \"Made by the randomizer from code " + r.code +
                          "\",\n  \"game\": \"GXXE01\",\n  \"applies\": \"new_playthrough\",\n  \"priority\": 1000\n}\n";
  std::string spoiler = "Randomizer spoiler log\ncode: " + r.code + "\nseed: " + std::to_string(s.seed) + "\n\nswitches:\n";
  const auto& sc = GetSchema();
  for (size_t i = 0; i < sc.switches.size(); i++) {
    if (sc.switches[i].since > sc.CodeVersion(s)) continue;
    const uint32_t v = i < s.values.size() ? s.values[i] : 0;
    spoiler += "  " + sc.switches[i].label + ": " + sc.switches[i].choiceNames[v] + "\n";
  }
  spoiler += "\n";
  for (const std::string& line : r.mod.spoiler) spoiler += line + "\n";
  std::error_code gone;
  std::filesystem::remove(folder / "game.json", gone);
  return write(folder / "mod.json", mod) && write(folder / "data" / "randomizer.json", r.mod.ToJson("randomizer " + r.code)) &&
         write(folder / "spoiler.txt", spoiler) && (r.text.Empty() || write(folder / "game.json", r.GameJson("randomizer " + r.code)));
}

Style StyleOf(const er::Settings& s) {
  static const char* const kDerived[] = {"move_kinds_xg", "shadow.lugia_dex_order", "abilities.rules", "learnsets", "learnsets.gen4", "moves.gen7"};
  for (Style style : {Style::Light, Style::Classic, Style::Chaos}) {
    er::Settings t;
    ApplyStyle(t, style);
    er::Settings u = s;
    u.values.resize(t.values.size(), 0);
    for (const char* id : kDerived) {
      const int i = GetSchema().Find(id);
      if (i >= 0 && static_cast<size_t>(i) < u.values.size()) u.values[i] = t.values[i];
    }
    if (u.values == t.values) return style;
  }
  return Style::Custom;
}

uint32_t CodeVersionOf(const std::string& code) {
  er::Settings s;
  bool seedOnly = false;
  std::string error;
  if (!er::DecodeCode(GetSchema(), code, s, seedOnly, error) || seedOnly) return GetSchema().version;
  return GetSchema().CodeVersion(s);
}

std::string CodeFor(Style style, uint64_t seed) {
  er::Settings s;
  ApplyStyle(s, style);
  s.seed = seed;
  return er::EncodeCode(GetSchema(), s);
}

bool NormalizeCode(const std::string& text, std::string& code, std::string& error) {
  const size_t colon = text.find(':');
  if (colon != std::string::npos) {
    Style style;
    std::string name = text.substr(0, colon);
    for (char& c : name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    const std::string seed = text.substr(colon + 1);
    if (!StyleFromName(name, style) || style == Style::Custom || seed.empty() ||
        seed.find_first_not_of("0123456789") != std::string::npos || seed.size() > 19) {
      error = "expected light|classic|chaos:<seed number> or a code";
      return false;
    }
    code = CodeFor(style, std::stoull(seed));
    return true;
  }
  er::Settings s;
  ApplyStyle(s, Style::Classic);
  bool seedOnly = false;
  if (!er::DecodeCode(GetSchema(), text, s, seedOnly, error)) return false;
  code = er::EncodeCode(GetSchema(), s);
  return true;
}

uint32_t MoreShadowsRows() { return 127 + XD_PC_SPARE_SHADOWS; }

bool ParseMoreShadows(const std::string& whole, MoreShadowsPlan& plan) {
  plan = MoreShadowsPlan{};
  std::string text = whole;
  bool cover = false;
  if (text.size() > 2 && text.compare(text.size() - 2, 2, ":l") == 0) {
    plan.oneLine = true;
    text.resize(text.size() - 2);
  }
  if (text.size() > 2 && text.compare(text.size() - 2, 2, ":s") == 0) {
    plan.shadowRules = true;
    text.resize(text.size() - 2);
  }
  if (text.size() > 2 && text.compare(text.size() - 2, 2, ":m") == 0) {
    cover = true;
    text.resize(text.size() - 2);
  }
  plan.coverMoves = cover;
  const bool rules = plan.shadowRules;
  (void)rules;
  const size_t colon = text.find(':');
  if (colon == std::string::npos) return false;
  const std::string name = text.substr(0, colon), seed = text.substr(colon + 1);
  std::string digits = seed;
  if (name == "pct" || name == "own" || name == "own2") {
    const size_t c2 = seed.find(':');
    if (c2 == std::string::npos || c2 == 0 || c2 > 3 || seed.substr(0, c2).find_first_not_of("0123456789") != std::string::npos) return false;
    plan.percent = std::stoi(seed.substr(0, c2));
    if (plan.percent < 1 || plan.percent > 100) return false;
    plan.amount = name == "own2" ? 7 : name == "own" ? 6 : 5;
    digits = seed.substr(c2 + 1);
  } else if (name == "few") plan.amount = 1;
  else if (name == "many") plan.amount = 2;
  else if (name == "all") plan.amount = 4;
  else return false;
  if (plan.amount == 4 && seed.size() > 2 && seed.compare(seed.size() - 2, 2, ":2") == 0) {
    plan.amount = 3;
    digits = seed.substr(0, seed.size() - 2);
  }
  if (digits.empty() || digits.size() > 19 || digits.find_first_not_of("0123456789") != std::string::npos) return false;
  plan.seed = std::stoull(digits);
  return true;
}

uint32_t ShadowCatchRateFor(uint32_t r) {
  if (r >= 90) return r;
  if (r < 10) return 25;
  return std::min<uint32_t>(120, (r + 45 + 5) / 10 * 10);
}

std::string MoreShadowsText(int amount, uint64_t seed, int percent, bool coverMoves, bool shadowRules, bool oneLine) {
  static const char* const kNames[] = {"", "few", "many", "all", "all", "pct", "own", "own2"};
  if (amount < 1 || amount > 7) return {};
  const std::string m = std::string(coverMoves ? ":m" : "") + (shadowRules ? ":s" : "") + (oneLine && amount >= 6 ? ":l" : "");
  if (amount >= 5) return std::string(kNames[amount]) + ":" + std::to_string(percent) + ":" + std::to_string(seed) + m;
  return std::string(kNames[amount]) + ":" + std::to_string(seed) + (amount == 3 ? ":2" : "") + m;
}

namespace {
std::string AreaOf(const std::string& name) { return name.substr(0, name.find('_')); }
std::string PersonOf(const std::string& name) {
  const size_t a = name.find('_');
  if (a == std::string::npos) return name;
  const size_t b = name.find('_', a + 1);
  return b == std::string::npos ? name : name.substr(0, b);
}
}

bool GenerateMoreShadows(const em::DataCatalog& catalog, const em::EntryReader& read, const MoreShadowsPlan& plan, const Result* rando,
                         bool gen4, er::ModOutput& out, std::string& error, bool gen57, MoreShadowsCapacity* capacity, int learnsetGen) {
  out = er::ModOutput{};
  if (plan.amount < 1) return true;
  Tables t(catalog, read);
  if (learnsetGen != 0 && learnsetGen == sLearnsetGen) t.UseLearnsets(&sLearnsets);
  if (gen4) {
    if (sGen4.empty()) {
      error = "More Shadow Pokemon with the Gen 4 Pokemon: the Gen 4 files are not made";
      return false;
    }
    t.UseGen4(&sGen4);
  }
  if (gen4 && gen57) {
    if (sGen57.empty() || sGen4.empty()) {
      error = "More Shadow Pokemon with the Gen 5-7 Pokemon: the Gen 5-7 files (and the Gen 4 ones they continue) are not made";
      return false;
    }
    sGenAll = sGen4;
    sGenAll.insert(sGenAll.end(), sGen57.begin(), sGen57.end());
    t.UseGen4(&sGenAll, kNationalLastGen57);
  }
  Species sp;
  if (!ReadSpecies(t, sp, error)) return false;
  if (!t.Need("story_trainers", {"darkPokemonFlags", "pokemonDataID"}, error) || !t.Need("story_pokemon", {"pokemonID", "level", "wazaID", "holdItem"}, error) ||
      !t.Need("darkpokemon_shadow", {"deckPokemonID", "worth", "snatchRatio", "playerLevel", "scenarioPokemon", "initDarkPoint", "bonusExp", "darkWaza", "revers", "underTakerFlag"}, error) ||
      !t.Need("darkPokemonList", {"pokemonID"}, error) || !t.Need("fight_encount_data", {"fightKind", "deckGroup", "trainerId"}, error)) {
    return false;
  }
  if (plan.shadowRules && !t.Need("pokemon_data", {"get"}, error)) return false;
  if (plan.amount == 7 && (!t.Need("hundred_trainers", {"darkPokemonFlags", "pokemonDataID"}, error) || !t.Need("hundred_pokemon", {"pokemonID", "level"}, error))) return false;
  if (plan.amount == 7 && plan.coverMoves && !t.Need("hundred_pokemon", {"wazaID"}, error)) return false;
  auto now = [&](const std::string& table, uint32_t entry, const std::string& field) {
    if (rando != nullptr) {
      const auto ti = rando->mod.tables.find(table);
      if (ti != rando->mod.tables.end()) {
        const auto ei = ti->second.find(entry);
        if (ei != ti->second.end()) {
          const auto fi = ei->second.find(field);
          if (fi != ei->second.end()) return fi->second;
        }
      }
    }
    return t.Get(table, entry, field);
  };
  const uint32_t trainerCount = t.Count("story_trainers"), entryCount = t.Count("story_pokemon"), shadowRows = t.Count("darkpokemon_shadow");
  const uint32_t listRows = std::min(t.Count("darkPokemonList"), shadowRows);
  std::vector<bool> isShadow(sp.bst.size(), false);
  std::vector<uint32_t> freeRows;
  for (uint32_t i = 1; i < listRows; i++) {
    const uint32_t deck = t.Get("darkpokemon_shadow", i, "deckPokemonID");
    const uint32_t species = now("darkPokemonList", i, "pokemonID");
    if (deck != 0) {
      if (species < isShadow.size()) isShadow[species] = true;
      if (deck < entryCount) {
        const uint32_t s2 = now("story_pokemon", deck, "pokemonID");
        if (s2 < isShadow.size()) isShadow[s2] = true;
      }
    } else {
      freeRows.push_back(i);
    }
  }
  if (plan.amount == 3 || plan.amount >= 5) {
    for (uint32_t r = kFirstExtraShadowRow; r <= MoreShadowsRows(); r++) freeRows.push_back(r);
  }
  struct Template { uint32_t row, level; };
  std::vector<Template> templates;
  std::map<std::string, uint32_t> areaMinShadow;
  std::set<std::string> shadowPeople;
  for (uint32_t i = 1; i < shadowRows; i++) {
    const uint32_t deck = t.Get("darkpokemon_shadow", i, "deckPokemonID");
    if (deck == 0 || deck >= entryCount) continue;
    if (t.Get("darkpokemon_shadow", i, "worth") != 0 && t.Get("darkpokemon_shadow", i, "underTakerFlag") == 0 &&
        t.Get("darkpokemon_shadow", i, "scenarioPokemon") != 0 && t.Get("darkpokemon_shadow", i, "bonusExp") == 0) {
      templates.push_back({i, t.Get("story_pokemon", deck, "level")});
    }
  }
  if (templates.empty()) {
    error = "no ordinary Shadow Pokemon rows found to copy from";
    return false;
  }
  std::vector<std::string> names(trainerCount);
  for (uint32_t i = 0; i < trainerCount; i++) names[i] = t.Name("story_trainer", i);
  std::set<uint32_t> fought;
  for (uint32_t b = 0; b < t.Count("fight_encount_data"); b++) {
    for (uint32_t side = 0; side < 4; side++) {
      const uint32_t id = t.Get("fight_encount_data", b, "trainerId", side);
      if (t.Get("fight_encount_data", b, "deckGroup", side) == 1 && id > 0 && id < trainerCount && t.Get("fight_encount_data", b, "fightKind") == 2) fought.insert(id);
    }
  }
  std::map<uint32_t, int> entryUses;
  for (uint32_t tr = 0; tr < trainerCount; tr++) {
    const uint32_t flags = t.Get("story_trainers", tr, "darkPokemonFlags");
    for (uint32_t k = 0; k < 6; k++) {
      const uint32_t id = t.Get("story_trainers", tr, "pokemonDataID", k);
      if (id == 0) continue;
      if (flags & (1u << k)) {
        shadowPeople.insert(PersonOf(names[tr]));
        const uint32_t deck = id < shadowRows ? t.Get("darkpokemon_shadow", id, "deckPokemonID") : 0;
        if (deck < entryCount && deck != 0) {
          const std::string area = AreaOf(names[tr]);
          const uint32_t lv = t.Get("story_pokemon", deck, "level");
          if (!areaMinShadow.count(area) || areaMinShadow[area] > lv) areaMinShadow[area] = lv;
        }
      } else {
        entryUses[id]++;
      }
    }
  }
  struct Candidate { uint32_t trainer, slot, entry, level, teamSize; std::vector<uint32_t> slots; bool mt = false; };
  std::vector<Candidate> eligible;
  const bool why = std::getenv("XD_MORE_SHADOWS_WHY") != nullptr;
  auto bestOf = [&](uint32_t tr) {
    uint32_t lv = 0;
    for (uint32_t k = 0; k < 6; k++) {
      const uint32_t id = t.Get("story_trainers", tr, "pokemonDataID", k);
      if (id != 0 && id < entryCount) lv = std::max(lv, t.Get("story_pokemon", id, "level"));
    }
    return lv;
  };
  auto say = [&](uint32_t tr, const char* reason) {
    if (why) std::fprintf(stderr, "[more shadows why] %-14s best level %2u: %s\n", names[tr].c_str(), bestOf(tr), reason);
  };
  for (uint32_t tr = 1; tr < trainerCount; tr++) {
    const std::string& nm = names[tr];
    if (nm.size() > 3 && nm.compare(nm.size() - 3, 3, "_00") == 0) { say(tr, "one-off event fight (_00)"); continue; }
    if (nm.empty() || nm[0] == '#') continue;
    if (t.Get("story_trainers", tr, "darkPokemonFlags") != 0) { say(tr, "has a Shadow Pokemon on the disc"); continue; }
    if (shadowPeople.count(PersonOf(nm)) != 0) { say(tr, "the same person has a Shadow Pokemon in another fight"); continue; }
    if (fought.count(tr) == 0) { say(tr, "no ordinary trainer battle in the story deck"); continue; }
    const auto area = areaMinShadow.find(AreaOf(nm));
    if (area == areaMinShadow.end()) { say(tr, "area has no Shadow Pokemon on the disc"); continue; }
    int bestSlot = -1;
    uint32_t bestLevel = 0, entry = 0, teamSize = 0;
    std::vector<uint32_t> okSlots;
    for (uint32_t k = 0; k < 6; k++) {
      const uint32_t id = t.Get("story_trainers", tr, "pokemonDataID", k);
      if (id != 0) teamSize++;
      if (id == 0 || id >= entryCount || entryUses[id] != 1) continue;
      okSlots.push_back(k);
      const uint32_t lv = t.Get("story_pokemon", id, "level");
      if (lv >= bestLevel) bestLevel = lv, bestSlot = static_cast<int>(k), entry = id;
    }
    if (bestSlot < 0) { say(tr, "no team member of its own (entries shared)"); continue; }
    if (bestLevel < area->second) {
      if (why) std::fprintf(stderr, "[more shadows why] %-14s best level %2u: below the area's first Shadow (level %u)\n", nm.c_str(), bestLevel, area->second);
      continue;
    }
    if (bestLevel >= 50) { say(tr, "level 50 or more (late rematch)"); continue; }
    say(tr, "ELIGIBLE");
    eligible.push_back({tr, static_cast<uint32_t>(bestSlot), entry, bestLevel, teamSize, okSlots});
  }
  std::stable_sort(eligible.begin(), eligible.end(), [](const Candidate& a, const Candidate& b) { return a.level < b.level; });
  std::vector<Candidate> eligibleMt;
  std::vector<std::string> mtNames;
  if (plan.amount == 7) {
    const uint32_t mtCount = t.Count("hundred_trainers"), mtEntries = t.Count("hundred_pokemon");
    mtNames.resize(mtCount);
    for (uint32_t i = 0; i < mtCount; i++) mtNames[i] = t.Name("hundred_trainer", i);
    std::set<uint32_t> mtFought;
    for (uint32_t b = 0; b < t.Count("fight_encount_data"); b++) {
      const uint32_t kind = t.Get("fight_encount_data", b, "fightKind");
      if (kind != 8 && kind != 9) continue;
      for (uint32_t side = 0; side < 4; side++) {
        const uint32_t id = t.Get("fight_encount_data", b, "trainerId", side);
        if (t.Get("fight_encount_data", b, "deckGroup", side) == 2 && id > 0 && id < mtCount) mtFought.insert(id);
      }
    }
    std::map<uint32_t, int> mtUses;
    for (uint32_t tr = 0; tr < mtCount; tr++) {
      for (uint32_t k = 0; k < 6; k++) {
        const uint32_t id = t.Get("hundred_trainers", tr, "pokemonDataID", k);
        if (id != 0) mtUses[id]++;
      }
    }
    for (uint32_t tr = 1; tr < mtCount; tr++) {
      if (mtFought.count(tr) == 0 || t.Get("hundred_trainers", tr, "darkPokemonFlags") != 0) continue;
      uint32_t teamSize = 0, bestLevel = 0, bestSlot = 0, entry = 0;
      std::vector<uint32_t> okSlots;
      bool any = false;
      for (uint32_t k = 0; k < 6; k++) {
        const uint32_t id = t.Get("hundred_trainers", tr, "pokemonDataID", k);
        if (id != 0) teamSize++;
        if (id == 0 || id >= mtEntries || mtUses[id] != 1) continue;
        okSlots.push_back(k);
        const uint32_t lv = t.Get("hundred_pokemon", id, "level");
        if (!any || lv >= bestLevel) bestLevel = lv, bestSlot = k, entry = id, any = true;
      }
      if (!any) continue;
      Candidate c{tr, bestSlot, entry, bestLevel, teamSize, okSlots};
      c.mt = true;
      eligibleMt.push_back(c);
    }
    std::stable_sort(eligibleMt.begin(), eligibleMt.end(), [](const Candidate& a, const Candidate& b) { return a.level < b.level; });
  }
  const uint32_t room = static_cast<uint32_t>(freeRows.size());
  const auto pool = PoolFor(sp, false);
  er::Rng rng = er::Rng::Stream(plan.seed, "more_shadows");
  std::vector<Candidate> chosen;
  if (plan.amount == 6 || plan.amount == 7) {
    const auto speciesOf = [&](const Candidate& c) { return now(c.mt ? "hundred_pokemon" : "story_pokemon", c.entry, "pokemonID"); };
    std::vector<bool> used = isShadow;
    const auto lineOf = [&](uint32_t x) -> uint32_t { return plan.oneLine && x < sp.line.size() ? sp.line[x] : x; };
    const auto takeLine = [&](uint32_t x) {
      used[x] = true;
      if (!plan.oneLine || x >= sp.line.size()) return;
      for (uint32_t y = 0; y < sp.line.size() && y < used.size(); y++) if (sp.line[y] == sp.line[x]) used[y] = true;
    };
    if (plan.oneLine) {
      for (uint32_t x = 0; x < isShadow.size() && x < sp.line.size(); x++) if (isShadow[x]) takeLine(x);
    }
    uint32_t capTrainers = 0, capSlots = 0, capSpecies = 0, capCount = 0, capSpeciesStory = 0, capSpeciesMt = 0;
    uint32_t rowsLeft = room;
    const auto pickPool = [&](const std::vector<Candidate>& places, const std::set<uint32_t>& notCounted, uint32_t* possibleOut) {
      std::vector<std::vector<Candidate>> rounds;
      uint32_t slotCount = 0;
      for (const Candidate& c : places) {
        for (size_t i = 0; i < c.slots.size(); i++) {
          const char* trainers = c.mt ? "hundred_trainers" : "story_trainers";
          const uint32_t k = c.slots[i], id = t.Get(trainers, c.trainer, "pokemonDataID", k);
          if (rounds.size() <= i) rounds.resize(i + 1);
          Candidate place{c.trainer, k, id, t.Get(c.mt ? "hundred_pokemon" : "story_pokemon", id, "level"), c.teamSize, {}};
          place.mt = c.mt;
          rounds[i].push_back(place);
          slotCount++;
        }
      }
      std::set<uint32_t> freeSpecies;
      for (const auto& round : rounds) {
        for (const Candidate& c : round) {
          const uint32_t x = speciesOf(c);
          if (x != 0 && x < used.size() && !used[x] && notCounted.count(x) == 0) freeSpecies.insert(lineOf(x));
        }
      }
      const uint32_t possible = static_cast<uint32_t>(freeSpecies.size());
      if (possibleOut != nullptr) *possibleOut = possible;
      uint32_t target = static_cast<uint32_t>((static_cast<uint64_t>(plan.percent) * possible + 50) / 100);
      if (target == 0 && possible != 0) target = 1;
      const uint32_t real = std::min<uint32_t>({target, possible, rowsLeft, slotCount});
      capTrainers += static_cast<uint32_t>(places.size());
      capSlots += slotCount;
      capSpecies += possible;
      capCount += real;
      rowsLeft -= real;
      if (plan.capacityOnly) return;
      uint32_t remaining = real;
      const auto take = [&](const Candidate& c) {
        const uint32_t x = speciesOf(c);
        if (remaining == 0 || x == 0 || x >= used.size() || used[x]) return false;
        takeLine(x);
        chosen.push_back(c);
        remaining--;
        return true;
      };
      for (auto& round : rounds) {
        if (remaining == 0) break;
        std::stable_sort(round.begin(), round.end(), [](const Candidate& a, const Candidate& b) { return a.level < b.level; });
        std::vector<Candidate> open;
        for (const Candidate& c : round) {
          const uint32_t x = speciesOf(c);
          if (x != 0 && x < used.size() && !used[x]) open.push_back(c);
        }
        const uint32_t n = static_cast<uint32_t>(open.size());
        if (remaining >= n) {
          for (const Candidate& c : open) take(c);
        } else {
          const uint32_t want = remaining;
          for (uint32_t i = 0; i < want; i++) {
            const uint32_t lo = static_cast<uint32_t>(static_cast<uint64_t>(n) * i / want);
            const uint32_t hi = std::max<uint32_t>(lo + 1, static_cast<uint32_t>(static_cast<uint64_t>(n) * (i + 1) / want));
            const uint32_t start = rng.Below(hi - lo);
            for (uint32_t j = 0; j < hi - lo; j++) {
              if (take(open[lo + (start + j) % (hi - lo)])) break;
            }
          }
        }
      }
      for (auto& round : rounds) {
        for (const Candidate& c : round) {
          if (remaining == 0) break;
          take(c);
        }
      }
    };
    if (plan.amount == 7) {
      std::set<uint32_t> storySpecies;
      for (const Candidate& c : eligible) {
        for (uint32_t k : c.slots) storySpecies.insert(now("story_pokemon", t.Get("story_trainers", c.trainer, "pokemonDataID", k), "pokemonID"));
      }
      pickPool(eligible, {}, &capSpeciesStory);
      pickPool(eligibleMt, storySpecies, &capSpeciesMt);
    } else {
      pickPool(eligible, {}, nullptr);
    }
    if (capacity != nullptr) {
      capacity->trainers = capTrainers;
      capacity->slots = capSlots;
      capacity->species = capSpecies;
      capacity->speciesStory = plan.amount == 7 ? capSpeciesStory : 0;
      capacity->speciesMt = plan.amount == 7 ? capSpeciesMt : 0;
      capacity->rows = room;
      capacity->count = capCount;
      if (plan.capacityOnly) return true;
    }
    std::stable_sort(chosen.begin(), chosen.end(), [](const Candidate& a, const Candidate& b) {
      return a.level != b.level ? a.level < b.level : a.mt != b.mt ? a.mt < b.mt : a.trainer != b.trainer ? a.trainer < b.trainer : a.slot < b.slot;
    });
  } else if (plan.amount == 5) {
    std::vector<std::vector<Candidate>> rounds;
    uint32_t slotCount = 0;
    for (const Candidate& c : eligible) {
      for (size_t i = 0; i < c.slots.size(); i++) {
        const uint32_t k = c.slots[i], id = t.Get("story_trainers", c.trainer, "pokemonDataID", k);
        if (rounds.size() <= i) rounds.resize(i + 1);
        rounds[i].push_back({c.trainer, k, id, t.Get("story_pokemon", id, "level"), c.teamSize, {}});
        slotCount++;
      }
    }
    uint32_t freeSpecies = 0;
    for (uint32_t x : pool) {
      if (x < sp.bst.size() && sp.bst[x] != 0 && !isShadow[x]) freeSpecies++;
    }
    uint32_t target = static_cast<uint32_t>((static_cast<uint64_t>(plan.percent) * slotCount + 50) / 100);
    if (target == 0 && slotCount != 0) target = 1;
    const uint32_t real = std::min<uint32_t>({target, freeSpecies, room, slotCount});
    if (capacity != nullptr) {
      capacity->trainers = static_cast<uint32_t>(eligible.size());
      capacity->slots = slotCount;
      capacity->species = freeSpecies;
      capacity->rows = room;
      capacity->count = real;
      if (plan.capacityOnly) return true;
    }
    uint32_t remaining = real;
    for (auto& round : rounds) {
      if (remaining == 0) break;
      std::stable_sort(round.begin(), round.end(), [](const Candidate& a, const Candidate& b) { return a.level < b.level; });
      const uint32_t n = static_cast<uint32_t>(round.size());
      if (remaining >= n) {
        chosen.insert(chosen.end(), round.begin(), round.end());
        remaining -= n;
      } else {
        for (uint32_t i = 0; i < remaining; i++) {
          const uint32_t lo = static_cast<uint32_t>(static_cast<uint64_t>(n) * i / remaining);
          const uint32_t hi = static_cast<uint32_t>(static_cast<uint64_t>(n) * (i + 1) / remaining);
          chosen.push_back(round[lo + rng.Below(std::max<uint32_t>(1, hi - lo))]);
        }
        remaining = 0;
      }
    }
    std::stable_sort(chosen.begin(), chosen.end(), [](const Candidate& a, const Candidate& b) {
      return a.level != b.level ? a.level < b.level : a.trainer != b.trainer ? a.trainer < b.trainer : a.slot < b.slot;
    });
  } else {
    uint32_t want = plan.amount == 1 ? 15 : plan.amount == 2 ? 44 : static_cast<uint32_t>(eligible.size());
    want = std::min<uint32_t>({want, room, static_cast<uint32_t>(eligible.size())});
    if (want >= eligible.size()) {
      chosen = eligible;
    } else {
      for (uint32_t i = 0; i < want; i++) {
        const uint32_t lo = static_cast<uint32_t>(static_cast<uint64_t>(eligible.size()) * i / want);
        const uint32_t hi = static_cast<uint32_t>(static_cast<uint64_t>(eligible.size()) * (i + 1) / want);
        chosen.push_back(eligible[lo + rng.Below(std::max<uint32_t>(1, hi - lo))]);
      }
    }
  }
  const std::vector<bool> wasShadow = isShadow;
  er::Rng moveRng = er::Rng::Stream(plan.seed, "shadow_moves");
  std::set<uint32_t> newSpecies, newEntries;
  std::map<uint32_t, uint32_t> flagsOf, flagsOfMt;
  size_t rowAt = 0;
  for (const Candidate& c : chosen) {
    const uint32_t row = freeRows[rowAt];
    const char* const pokemonTable = c.mt ? "hundred_pokemon" : "story_pokemon";
    const uint32_t oldSpecies = now(pokemonTable, c.entry, "pokemonID");
    const bool own = plan.amount == 6 || plan.amount == 7;
    const uint32_t level = own ? now(pokemonTable, c.entry, "level") : c.level;
    const uint32_t target = oldSpecies < sp.bst.size() ? sp.bst[oldSpecies] : 350;
    std::vector<uint32_t> fit;
    for (uint32_t width = 50; !own && fit.size() < 3 && width <= 400; width += 25) {
      fit.clear();
      for (uint32_t x : pool) {
        if (isShadow[x] || x >= sp.bst.size() || sp.bst[x] == 0) continue;
        const uint32_t d = sp.bst[x] > target ? sp.bst[x] - target : target - sp.bst[x];
        if (d <= width) fit.push_back(x);
      }
    }
    if (fit.empty() && !own) continue;
    const uint32_t species = own ? oldSpecies : fit[rng.Below(static_cast<uint32_t>(fit.size()))];
    if (species >= isShadow.size()) {
      error = "More Shadow Pokemon: a species outside the table (a bug)";
      return false;
    }
    isShadow[species] = true;
    if (wasShadow[species] || !newSpecies.insert(species).second || !newEntries.insert(c.entry + (c.mt ? 0x100000u : 0u)).second) {
      error = "More Shadow Pokemon: a species or entry was handed out twice (a bug)";
      return false;
    }
    std::vector<Template> near = templates;
    std::stable_sort(near.begin(), near.end(), [&](const Template& a, const Template& b) {
      const uint32_t da = a.level > level ? a.level - level : level - a.level, db = b.level > level ? b.level - level : level - b.level;
      return da < db;
    });
    const Template tpl = near[rng.Below(std::min<uint32_t>(3, static_cast<uint32_t>(near.size())))];
    out.Set("darkpokemon_shadow", row, "worth", c.mt ? 0u : t.Get("darkpokemon_shadow", tpl.row, "worth"));
    uint32_t catchRate = t.Get("darkpokemon_shadow", tpl.row, "snatchRatio");
    if (plan.shadowRules) {
      const uint32_t own = now("pokemon_data", species, "get");
      if (own != 0) catchRate = ShadowCatchRateFor(own);
    }
    out.Set("darkpokemon_shadow", row, "snatchRatio", catchRate);
    const bool followLevels = rando != nullptr && rando->shadowLevels;
    const uint32_t battleLevel = followLevels ? now(pokemonTable, c.entry, "level") : level;
    out.Set("darkpokemon_shadow", row, "playerLevel", followLevels ? std::max<uint32_t>(1, battleLevel) : level > 4 ? level - 3 : 1);
    out.Set("darkpokemon_shadow", row, "scenarioPokemon", 0);
    out.Set("darkpokemon_shadow", row, "deckPokemonID", c.entry);
    out.Set("darkpokemon_shadow", row, "initDarkPoint", t.Get("darkpokemon_shadow", tpl.row, "initDarkPoint"));
    out.Set("darkpokemon_shadow", row, "bonusExp", 0);
    uint32_t shadowMoves[4];
    for (uint32_t k = 0; k < 4; k++) shadowMoves[k] = t.Get("darkpokemon_shadow", tpl.row, "darkWaza", k);
    if (plan.shadowRules) {
      std::vector<uint32_t> firsts, others;
      for (uint32_t i = 0; i < std::min<size_t>(8, near.size()); i++) {
        for (uint32_t k = 0; k < 4; k++) {
          const uint32_t mv = t.Get("darkpokemon_shadow", near[i].row, "darkWaza", k);
          if (mv == 0 || t.Get("waza_data", mv, "zokuseiDataId") != 0) continue;
          auto& list = k == 0 ? firsts : others;
          if (std::find(list.begin(), list.end(), mv) == list.end()) list.push_back(mv);
        }
      }
      std::sort(firsts.begin(), firsts.end());
      std::sort(others.begin(), others.end());
      uint32_t n = 0;
      for (uint32_t k = 0; k < 4; k++) n += shadowMoves[k] != 0 ? 1 : 0;
      if (n > 0 && !firsts.empty()) {
        uint32_t picked[4] = {0, 0, 0, 0};
        picked[0] = firsts[moveRng.Below(static_cast<uint32_t>(firsts.size()))];
        for (uint32_t k = 1; k < n; k++) {
          std::vector<uint32_t> left;
          for (uint32_t mv : others) {
            bool used = false;
            for (uint32_t j = 0; j < k; j++) used |= picked[j] == mv;
            if (!used) left.push_back(mv);
          }
          if (left.empty()) break;
          picked[k] = left[moveRng.Below(static_cast<uint32_t>(left.size()))];
        }
        bool whole = true;
        for (uint32_t k = 0; k < n; k++) whole &= picked[k] != 0;
        if (whole) for (uint32_t k = 0; k < 4; k++) shadowMoves[k] = picked[k];
      }
    }
    for (uint32_t k = 0; k < 4; k++) out.Set("darkpokemon_shadow", row, Field("darkWaza", k), shadowMoves[k]);
    out.Set("darkpokemon_shadow", row, "revers", t.Get("darkpokemon_shadow", tpl.row, "revers"));
    out.Set("darkpokemon_shadow", row, "underTakerFlag", 0);
    out.Set("darkPokemonList", row, "pokemonID", species);
    std::string filled;
    if (!own) {
      out.Set("story_pokemon", c.entry, "pokemonID", species);
      out.Set("story_pokemon", c.entry, "holdItem", 0);
      auto moves = NaturalMoves(t, species, c.level);
      if (plan.coverMoves) {
        const auto added = CoverShadowMoves(t, species, c.level, plan.shadowRules ? 4u - static_cast<uint32_t>(std::count(shadowMoves, shadowMoves + 4, 0u)) : ShadowSlotsOf(t, tpl.row), moves);
        if (!added.empty()) filled = "; own moves under its Shadow moves: + " + MoveList(t, added);
      }
      for (uint32_t k = 0; k < 4; k++) out.Set("story_pokemon", c.entry, Field("wazaID", k), moves[k]);
    } else if (plan.coverMoves) {
      std::vector<uint32_t> moves(4, 0);
      for (uint32_t k = 0; k < 4; k++) {
        moves[k] = t.Get(pokemonTable, c.entry, "wazaID", k);
        if (rando != nullptr) {
          const auto ti = rando->mod.tables.find(pokemonTable);
          if (ti != rando->mod.tables.end()) {
            const auto ei = ti->second.find(c.entry);
            if (ei != ti->second.end()) {
              const auto fi = ei->second.find(Field("wazaID", k));
              if (fi != ei->second.end()) moves[k] = fi->second;
            }
          }
        }
      }
      const auto added = CoverShadowMoves(t, species, level, plan.shadowRules ? 4u - static_cast<uint32_t>(std::count(shadowMoves, shadowMoves + 4, 0u)) : ShadowSlotsOf(t, tpl.row), moves);
      if (!added.empty()) {
        for (uint32_t k = 0; k < 4; k++) out.Set(pokemonTable, c.entry, Field("wazaID", k), moves[k]);
        filled = "; own moves under its Shadow moves: + " + MoveList(t, added);
      }
    }
    uint32_t& flags = c.mt ? flagsOfMt[c.trainer] : flagsOf[c.trainer];
    flags |= 1u << c.slot;
    out.Set(c.mt ? "hundred_trainers" : "story_trainers", c.trainer, "darkPokemonFlags", flags);
    out.Set(c.mt ? "hundred_trainers" : "story_trainers", c.trainer, Field("pokemonDataID", c.slot), row);
    const std::string& trainerName = c.mt ? mtNames[c.trainer] : names[c.trainer];
    out.spoiler.push_back("Shadow #" + std::to_string(row) + " " + t.Name("species", species) + " (level " + std::to_string(level) + (own ? ") is the trainer's own Pokemon, now a Shadow Pokemon" : ") replaces ") +
                          (own ? std::string() : t.Name("species", oldSpecies)) + (c.mt ? " of Mt. Battle trainer " : " of trainer ") + trainerName + " (#" + std::to_string(c.trainer) + ", slot " + std::to_string(c.slot + 1) + " of " + std::to_string(c.teamSize) + ")" + filled);
    rowAt++;
  }
  for (const Candidate& c : eligible) {
    out.spoiler.push_back("eligible: #" + std::to_string(c.trainer) + " " + names[c.trainer] + " level " + std::to_string(c.level) + " slot " + std::to_string(c.slot + 1) + " of " + std::to_string(c.teamSize));
  }
  for (const Candidate& c : eligibleMt) {
    out.spoiler.push_back("eligible (Mt. Battle): #" + std::to_string(c.trainer) + " " + mtNames[c.trainer] + " level " + std::to_string(c.level) + " slot " + std::to_string(c.slot + 1) + " of " + std::to_string(c.teamSize));
  }
  if (plan.amount >= 5) {
    out.spoiler.insert(out.spoiler.begin(), "More Shadow Pokemon " + MoreShadowsText(plan.amount, plan.seed, plan.percent) + ": " + std::to_string(rowAt) + (plan.amount >= 6 ? " of the trainers' own Pokemon became Shadow Pokemon, of " : " extra Shadow Pokemon of ") +
                                                std::to_string(flagsOf.size() + flagsOfMt.size()) + " trainers (" + std::to_string(eligible.size() + eligibleMt.size()) + " trainers eligible)");
  } else {
    out.spoiler.insert(out.spoiler.begin(), "More Shadow Pokemon " + MoreShadowsText(plan.amount, plan.seed) + ": " + std::to_string(rowAt) + " of " +
                                                std::to_string(eligible.size()) + " eligible trainers got one");
  }
  return true;
}

bool GenerateEditorShadows(const em::DataCatalog& catalog, const em::EntryReader& read, const std::vector<xd::save::ShadowOrder>& orders,
                           const std::set<uint32_t>& taken, er::ModOutput& out, std::string& error, std::vector<std::string>* skipped) {
  out = er::ModOutput{};
  if (orders.empty()) return true;
  Tables t(catalog, read);
  if (!t.Need("darkpokemon_shadow", {"deckPokemonID", "worth", "snatchRatio", "playerLevel", "scenarioPokemon", "initDarkPoint", "bonusExp", "darkWaza", "revers", "underTakerFlag"}, error) ||
      !t.Need("darkPokemonList", {"pokemonID"}, error)) {
    return false;
  }
  const uint32_t rows = std::min(t.Count("darkpokemon_shadow"), t.Count("darkPokemonList"));
  std::set<uint32_t> mine;
  for (const xd::save::ShadowOrder& o : orders) {
    const auto skip = [&](const std::string& why) {
      if (skipped != nullptr) skipped->push_back("Shadow row " + std::to_string(o.row) + ": " + why);
    };
    const bool spare = o.row >= kFirstExtraShadowRow && o.row <= MoreShadowsRows();
    if (o.row < 1 || (o.row >= rows && !spare)) { skip("the game's Shadow table has no such row"); continue; }
    if (!spare && t.Get("darkpokemon_shadow", o.row, "deckPokemonID") != 0) { skip("it is one of the story's own Shadow rows"); continue; }
    if (taken.count(o.row) != 0) { skip("another change of this playthrough (More Shadow Pokemon, the randomizer) uses it"); continue; }
    if (!mine.insert(o.row).second) { skip("two Shadow Pokemon of the editor want it"); continue; }
    out.Set("darkpokemon_shadow", o.row, "worth", 0);
    out.Set("darkpokemon_shadow", o.row, "snatchRatio", 0);
    out.Set("darkpokemon_shadow", o.row, "playerLevel", static_cast<uint32_t>(o.level));
    out.Set("darkpokemon_shadow", o.row, "scenarioPokemon", 0);
    out.Set("darkpokemon_shadow", o.row, "deckPokemonID", 0);
    out.Set("darkpokemon_shadow", o.row, "initDarkPoint", static_cast<uint32_t>(o.gauge));
    out.Set("darkpokemon_shadow", o.row, "bonusExp", 0);
    for (uint32_t k = 0; k < 4; k++) out.Set("darkpokemon_shadow", o.row, Field("darkWaza", k), o.moves[k]);
    out.Set("darkpokemon_shadow", o.row, "revers", static_cast<uint32_t>(o.revers));
    out.Set("darkpokemon_shadow", o.row, "underTakerFlag", 0);
    out.Set("darkPokemonList", o.row, "pokemonID", o.species);
    out.spoiler.push_back("Shadow #" + std::to_string(o.row) + " " + t.Name("species", o.species) + " (made by the save editor): heart gauge " + std::to_string(o.gauge) +
                          ", Shadow moves " + std::to_string(o.moves[0]) + "/" + std::to_string(o.moves[1]) + "/" + std::to_string(o.moves[2]) + "/" + std::to_string(o.moves[3]) +
                          ", reverse pattern " + std::to_string(o.revers));
  }
  return true;
}

std::vector<ExtraShadowRow> TakeExtraShadowRows(er::ModOutput& mod) {
  std::vector<ExtraShadowRow> rows;
  std::map<uint32_t, ExtraShadowRow> byRow;
  auto& deck = mod.tables["darkpokemon_shadow"];
  for (auto it = deck.lower_bound(kFirstExtraShadowRow); it != deck.end();) {
    ExtraShadowRow& r = byRow[it->first];
    r.row = it->first;
    const auto& f = it->second;
    const auto get = [&](const std::string& name) { const auto i = f.find(name); return i == f.end() ? 0u : i->second; };
    uint8_t* d = r.deck;
    d[0] = static_cast<uint8_t>(get("worth"));
    d[1] = static_cast<uint8_t>(get("snatchRatio"));
    d[2] = static_cast<uint8_t>(get("playerLevel"));
    d[3] = static_cast<uint8_t>((get("scenarioPokemon") & 1) << 7);
    const uint32_t dp = get("deckPokemonID");
    for (int k = 0; k < 4; k++) d[4 + k] = static_cast<uint8_t>(dp >> (24 - 8 * k));
    d[8] = static_cast<uint8_t>(get("initDarkPoint") >> 8), d[9] = static_cast<uint8_t>(get("initDarkPoint"));
    d[10] = static_cast<uint8_t>(get("bonusExp") >> 8), d[11] = static_cast<uint8_t>(get("bonusExp"));
    for (uint32_t k = 0; k < 4; k++) {
      const uint32_t m = get(Field("darkWaza", k));
      d[12 + 2 * k] = static_cast<uint8_t>(m >> 8), d[13 + 2 * k] = static_cast<uint8_t>(m);
    }
    d[0x14] = static_cast<uint8_t>(get("revers"));
    d[0x15] = static_cast<uint8_t>(get("underTakerFlag"));
    it = deck.erase(it);
  }
  auto& list = mod.tables["darkPokemonList"];
  for (auto it = list.lower_bound(kFirstExtraShadowRow); it != list.end();) {
    ExtraShadowRow& r = byRow[it->first];
    r.row = it->first;
    const auto s = it->second.find("pokemonID");
    r.species = static_cast<uint16_t>(s == it->second.end() ? 0 : s->second);
    it = list.erase(it);
  }
  for (auto& e : byRow) rows.push_back(e.second);
  if (deck.empty()) mod.tables.erase("darkpokemon_shadow");
  if (mod.tables.count("darkPokemonList") != 0 && mod.tables["darkPokemonList"].empty()) mod.tables.erase("darkPokemonList");
  return rows;
}

}
