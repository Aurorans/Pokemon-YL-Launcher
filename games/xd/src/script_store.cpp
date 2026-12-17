#include "script_store.h"
#include "script_ext.h"

#include "xd_save_ext.h"
#include "xd_ui.h"

#include <imgui.h>
#include <port_imgui.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <array>
#include <map>
#include <mutex>
#include <string>
#include <vector>

struct Pokemon;
enum darkPokemonWhere { place0, place1, place2, place3, place4, place5, place6 };
struct DarkPokemon {
  void setPlace(darkPokemonWhere, unsigned char);
  bool isRelive() const;
  float getDarkPoint() const;
  void setDarkPoint(float);
  void init();
  void setRnd(uint32_t);
};
struct PCBOX {
  static PCBOX* getPointer();
  bool setPokemon(Pokemon*, signed char, signed char);
  Pokemon* getPokemon(signed char, signed char);
};
extern "C" {
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
uint32_t pokemonBiosGetPokemonDataId(void* pokemon);
void pokemonBiosCopy(void* dst, const void* src);
DarkPokemon* darkPokemonGetDarkPokemon(uint32_t id);
int32_t pcboxCount(void);
void* heroItemGetItemKindToItemAryPtr(void* hero, uint8_t kind, uint16_t* count, uint16_t* max, uint8_t* f1, uint8_t* f2);
void itemInitAry(void* ary, uint16_t count);
uintptr_t savedataGetStatus(uint32_t save, uint32_t kind);
void heroBiosSetPokedoru(void* hero, int32_t value);
uint32_t itemBiosGetNum(uint8_t* p);
uint32_t itemBiosGetItemDataId(uint8_t* p);
uint8_t fightIsFight(void);
int PortXD_SpeciesEvolvesInto(int id, uint16_t* out, int max);
int PortXD_EvolutionItems(uint16_t species, uint16_t* out, int max);
int PortXD_EvolvesByFriendship(uint16_t species);
void pokemonBiosSetFriend(void* pokemon, uint16_t value);
extern uint32_t* pokemon_data_number;
int32_t PortXD_GiftPokemon(int32_t species, int32_t level, int32_t m1, int32_t m2, int32_t m3, int32_t m4, int32_t partyOnly);
int32_t PortXD_GiftShadow(int32_t shadowId, int32_t level);
void pokemonBiosSetMaxHpRnd(void* p, uint16_t v);
void pokemonBiosSetPhyAtkRnd(void* p, uint16_t v);
void pokemonBiosSetPhyDefRnd(void* p, uint16_t v);
void pokemonBiosSetSpeAtkRnd(void* p, uint16_t v);
void pokemonBiosSetSpeDefRnd(void* p, uint16_t v);
void pokemonBiosSetNimblenessRnd(void* p, uint16_t v);
void pokemonResetBasisStatus(void* p);
uint32_t pokemonBiosGetCatchTrainerRnd(void* p);
void pokemonInit(uintptr_t p);
uint8_t pokemonBiosGetLevel(void* poke);
void pokemonBiosSetTokuseiFlag(void* pokemon, bool second);
void pokemon_SetPokemonWazaDataId(void* pokemon, uint32_t index, uint16_t waza);
void pokemon_SetPokemonWazaPp(void* pokemon, uint32_t index, uint8_t pp);
uint16_t pokemon_GetPokemonWazaDataId(void* pokemon, uint32_t slot);
uint8_t pokemon_GetPokemonWazaPp(void* pokemon, uint32_t slot);
uint8_t wazaDB_GetPp(uint16_t waza);
extern uint32_t* waza_data_number;
int32_t pokemon_GetHp(void* p);
int32_t pokemon_GetMaxHp(void* p);
void pokemon_SetHp(void* p, uint16_t v);
void pokemonAllKaihuku(void* pokemon);
void pokemonInitJoutaiDataId(void* pokemon, uint16_t id);
extern uint16_t darkPokemonList[];
extern uint32_t darkPokemonList_number;
uint16_t pokemonBiosGetDarkpokemonDataId(void* p);
void darkPokemonBiosSetReliveFlag(uint16_t id, int32_t flag);
bool pokemonIsJoutaiDataId(void* p, uint16_t joutai);
uint32_t pokemonBiosGetPoolExp(void* p);
uint16_t pokemonBiosGetFriend(void* p);
void pokemonBiosSetFriend(void* p, uint16_t v);
uint32_t pokemonBiosGetPoolFriend(void* p);
void pokemonBiosSetPoolFriend(void* p, uint16_t v);
void pokemonSetStatus(void* p, uint32_t a, uint16_t id, uint32_t b, uint32_t value);
uint32_t pokemonBiosGetExp(void* p);
uint32_t pokemonGetLevelToExp(void* p, uint8_t level);
void pokemonBiosSetExp(void* p, uint32_t v);
void pokemonGetFriendFormPokemonFriendFilterId(void* p, uint16_t item, uint16_t filter);
uint16_t pokemonGetSoubiItemSoubiDataId(void* p);
uint16_t pokemonGetOboeWazaDataId(void* p, uint8_t level, uint8_t* cursor);
int8_t pokemonSearchWazaDataId(void* p, uint16_t waza);
int32_t evolutionWazaLearn(void* p, uint32_t waza, uint8_t* slot, int32_t a, void* forget, uint32_t* b);
void pokemonWazaCreate(void* p, uint16_t slot, uint16_t waza);
extern unsigned char xdExpLevelLimit;
}
#include "script_teams.h"
#include "xd_hidden_ability.h"

class DeckDarkPokemon {
public:
  unsigned short getBonusExp() const;
  static DeckDarkPokemon* getDeckDarkPokemonObj(unsigned int id);
};

namespace xd::scriptstore {

using engine::script::Value;

namespace {

constexpr size_t kRecordBytes = 0xC4;
uint16_t U16(const uint8_t* p) { uint16_t v; std::memcpy(&v, p, 2); return v; }
uint32_t U32(const uint8_t* p) { uint32_t v; std::memcpy(&v, p, 4); return v; }

uint8_t* PartyRecord(int slot) { return reinterpret_cast<uint8_t*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(slot))); }
uint8_t* BoxRecord(int box, int place) {
  if (box < 0 || box >= pcboxCount() || place < 0 || place >= 30) return nullptr;
  return reinterpret_cast<uint8_t*>(PCBOX::getPointer()->getPokemon(static_cast<signed char>(box), static_cast<signed char>(place)));
}
bool Valid(uint8_t* rec) { return rec != nullptr && (pokemonBiosGetPokemonDataId(rec) & 0xFFFF) != 0; }

struct Field {
  bool isText = false;
  int64_t number = 0;
  std::string text;
};
using Record = std::map<std::string, Field>;
using Collection = std::map<std::string, Record>;
std::map<std::string, std::map<std::string, Collection>> sStore;

constexpr size_t kMaxName = 48, kMaxText = 200, kMaxFields = 32, kMaxRecords = 5000, kMaxCollections = 32;

bool GoodName(const std::string& s) { return !s.empty() && s.size() <= kMaxName; }

void PutStr(std::vector<uint8_t>& out, const std::string& s) {
  const uint16_t n = static_cast<uint16_t>(s.size());
  out.push_back(static_cast<uint8_t>(n)), out.push_back(static_cast<uint8_t>(n >> 8));
  out.insert(out.end(), s.begin(), s.end());
}
void PutU32(std::vector<uint8_t>& out, uint32_t v) { for (int i = 0; i < 4; i++) out.push_back(static_cast<uint8_t>(v >> (8 * i))); }
struct Reader {
  const uint8_t* d;
  size_t n, at = 0;
  bool ok = true;
  uint32_t U(int bytes) {
    if (at + bytes > n) { ok = false; return 0; }
    uint32_t v = 0;
    for (int i = 0; i < bytes; i++) v |= static_cast<uint32_t>(d[at + i]) << (8 * i);
    at += bytes;
    return v;
  }
  std::string Str() {
    const uint32_t len = U(2);
    if (!ok || at + len > n) { ok = false; return {}; }
    std::string s(reinterpret_cast<const char*>(d + at), len);
    at += len;
    return s;
  }
};

std::vector<uint8_t> SaveSection() {
  std::vector<uint8_t> out;
  size_t mods = 0;
  for (auto& [mod, cols] : sStore) mods += cols.empty() ? 0 : 1;
  if (mods == 0) return out;
  PutU32(out, static_cast<uint32_t>(mods));
  for (auto& [mod, cols] : sStore) {
    if (cols.empty()) continue;
    PutStr(out, mod);
    PutU32(out, static_cast<uint32_t>(cols.size()));
    for (auto& [col, recs] : cols) {
      PutStr(out, col);
      PutU32(out, static_cast<uint32_t>(recs.size()));
      for (auto& [key, rec] : recs) {
        PutStr(out, key);
        out.push_back(static_cast<uint8_t>(rec.size())), out.push_back(static_cast<uint8_t>(rec.size() >> 8));
        for (auto& [name, f] : rec) {
          PutStr(out, name);
          out.push_back(f.isText ? 1 : 0);
          if (f.isText) PutStr(out, f.text);
          else for (int i = 0; i < 8; i++) out.push_back(static_cast<uint8_t>(static_cast<uint64_t>(f.number) >> (8 * i)));
        }
      }
    }
  }
  return out;
}

bool LoadSection(const uint8_t* d, size_t n, uint16_t version) {
  if (version != 1) return false;
  Reader r{d, n};
  std::map<std::string, std::map<std::string, Collection>> loaded;
  const uint32_t mods = r.U(4);
  for (uint32_t m = 0; r.ok && m < mods; m++) {
    auto& cols = loaded[r.Str()];
    const uint32_t ncol = r.U(4);
    for (uint32_t c = 0; r.ok && c < ncol; c++) {
      Collection& recs = cols[r.Str()];
      const uint32_t nrec = r.U(4);
      for (uint32_t k = 0; r.ok && k < nrec; k++) {
        Record& rec = recs[r.Str()];
        const uint32_t nf = r.U(2);
        for (uint32_t f = 0; r.ok && f < nf; f++) {
          Field& fld = rec[r.Str()];
          fld.isText = r.U(1) == 1;
          if (fld.isText) fld.text = r.Str();
          else { const uint64_t lo = r.U(4), hi = r.U(4); fld.number = static_cast<int64_t>(lo | (hi << 32)); }
        }
      }
    }
  }
  if (!r.ok || r.at != n) return false;
  sStore = std::move(loaded);
  size_t total = 0;
  for (auto& [mod, cols] : sStore) for (auto& [col, recs] : cols) total += recs.size();
  std::fprintf(stderr, "[script] mod storage read with the save: %zu record(s) of %zu mod(s)\n", total, sStore.size());
  return true;
}

void ResetSection() { sStore.clear(); }

bool CollectionArg(const std::vector<Value>& a, size_t i, std::string& out) {
  if (a.size() <= i || a[i].kind != Value::Kind::String || !GoodName(a[i].text)) return false;
  out = a[i].text;
  return true;
}
bool KeyArg(const std::vector<Value>& a, size_t i, std::string& out) {
  if (a.size() <= i) return false;
  if (a[i].kind == Value::Kind::Int) { out = std::to_string(a[i].integer); return true; }
  if (a[i].kind == Value::Kind::String && GoodName(a[i].text)) { out = a[i].text; return true; }
  return false;
}

Value ApiStorePut(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  std::string col, key;
  if (a.size() != 3 || !CollectionArg(a, 0, col) || !KeyArg(a, 1, key) || a[2].kind != Value::Kind::Table) {
    error = "store_put(\"collection\", key, { field = number or text, ... })";
    return Value();
  }
  const Value& t = a[2];
  if (t.fieldNames.size() > kMaxFields) { error = "store_put: at most 32 fields in a record"; return Value(); }
  Record rec;
  for (size_t i = 0; i < t.fieldNames.size(); i++) {
    const Value& v = t.fieldValues[i];
    if (!GoodName(t.fieldNames[i])) { error = "store_put: a field name is empty or longer than 48 letters"; return Value(); }
    Field f;
    if (v.kind == Value::Kind::Int) f.number = v.integer;
    else if (v.kind == Value::Kind::Bool) f.number = v.boolean ? 1 : 0;
    else if (v.kind == Value::Kind::String && v.text.size() <= kMaxText) f.isText = true, f.text = v.text;
    else { error = "store_put: field \"" + t.fieldNames[i] + "\" must be a whole number, true/false or a text of up to 200 letters"; return Value(); }
    rec[t.fieldNames[i]] = std::move(f);
  }
  auto& cols = sStore[mod];
  if (cols.find(col) == cols.end() && cols.size() >= kMaxCollections) { error = "store_put: at most 32 collections per mod"; return Value(); }
  Collection& c = cols[col];
  if (c.find(key) == c.end() && c.size() >= kMaxRecords) {
    std::fprintf(stderr, "[script %s] store_put(\"%s\"): the collection is full (%zu records): refused\n", mod.c_str(), col.c_str(), kMaxRecords);
    return Value::Bool(false);
  }
  c[key] = std::move(rec);
  return Value::Bool(true);
}

Value ApiStoreGet(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  std::string col, key;
  if (a.size() != 2 || !CollectionArg(a, 0, col) || !KeyArg(a, 1, key)) { error = "store_get(\"collection\", key)"; return Value(); }
  auto m = sStore.find(mod);
  if (m == sStore.end()) return Value();
  auto c = m->second.find(col);
  if (c == m->second.end()) return Value();
  auto r = c->second.find(key);
  if (r == c->second.end()) return Value();
  Value out = Value::Table();
  for (auto& [name, f] : r->second) out.Set(name, f.isText ? Value::Text(f.text) : Value::Int(f.number));
  return out;
}

Value ApiStoreRemove(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  std::string col, key;
  if (a.size() != 2 || !CollectionArg(a, 0, col) || !KeyArg(a, 1, key)) { error = "store_remove(\"collection\", key)"; return Value(); }
  auto m = sStore.find(mod);
  if (m == sStore.end()) return Value::Bool(false);
  auto c = m->second.find(col);
  if (c == m->second.end()) return Value::Bool(false);
  const bool had = c->second.erase(key) > 0;
  if (c->second.empty()) m->second.erase(c);
  if (m->second.empty()) sStore.erase(m);
  return Value::Bool(had);
}

const Collection* Find(const std::string& mod, const std::string& col) {
  auto m = sStore.find(mod);
  if (m == sStore.end()) return nullptr;
  auto c = m->second.find(col);
  return c == m->second.end() ? nullptr : &c->second;
}

Value ApiStoreKeys(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  std::string col;
  if (a.size() != 1 || !CollectionArg(a, 0, col)) { error = "store_keys(\"collection\")"; return Value(); }
  Value list = Value::List();
  if (const Collection* c = Find(mod, col)) for (auto& [key, rec] : *c) list.Add(Value::Text(key));
  return list;
}

Value ApiStoreCount(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  std::string col;
  if (a.size() != 1 || !CollectionArg(a, 0, col)) { error = "store_count(\"collection\")"; return Value(); }
  const Collection* c = Find(mod, col);
  return Value::Int(c ? static_cast<int64_t>(c->size()) : 0);
}

Value ApiPartyBoxSwap(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 3 || a[0].kind != Value::Kind::Int || a[1].kind != Value::Kind::Int || a[2].kind != Value::Kind::Int) {
    error = "party_box_swap(party slot 1-6, box, place 1-30)";
    return Value();
  }
  const int slot = static_cast<int>(a[0].integer) - 1, box = static_cast<int>(a[1].integer) - 1, place = static_cast<int>(a[2].integer) - 1;
  auto refuse = [&](const char* why) {
    std::fprintf(stderr, "[script %s] party_box_swap(%d, %d, %d) refused: %s\n", mod.c_str(), slot + 1, box + 1, place + 1, why);
    return Value::Bool(false);
  };
  if (fightIsFight()) return refuse("a battle is running");
  if (slot < 0 || slot >= 6) return refuse("no such party slot");
  uint8_t* partyRec = PartyRecord(slot);
  uint8_t* boxRec = BoxRecord(box, place);
  if (!Valid(partyRec)) return refuse("that party slot is empty");
  if (!Valid(boxRec)) return refuse("that box place is empty");
  alignas(16) uint8_t incoming[0x100] = {};
  pokemonBiosCopy(incoming, boxRec);
  if (!PCBOX::getPointer()->setPokemon(reinterpret_cast<Pokemon*>(partyRec), static_cast<signed char>(box), static_cast<signed char>(place))) {
    return refuse("the PC box would not take it");
  }
  pokemonBiosCopy(partyRec, incoming);
  const uint16_t sid = U16(partyRec + 0xBA);
  if (sid != 0) {
    if (DarkPokemon* d = darkPokemonGetDarkPokemon(sid)) d->setPlace(place1, 0);
  }
  std::fprintf(stderr, "[script %s] party_box_swap: party slot %d <-> box %d place %d (species %u into the party)\n", mod.c_str(), slot + 1, box + 1,
               place + 1, static_cast<unsigned>(U16(partyRec)));
  return Value::Bool(true);
}

Value ApiBoxPokemon(const std::string&, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 2 || a[0].kind != Value::Kind::Int || a[1].kind != Value::Kind::Int) { error = "box_pokemon(box, place 1-30)"; return Value(); }
  uint8_t* rec = BoxRecord(static_cast<int>(a[0].integer) - 1, static_cast<int>(a[1].integer) - 1);
  if (!Valid(rec)) return Value();
  Value v = Value::Table();
  v.Set("species", static_cast<int64_t>(U16(rec))).Set("level", static_cast<int64_t>(rec[0x11]));
  Describe(rec, v);
  return v;
}

const Value* Get(const Value& t, const char* name) {
  if (t.kind != Value::Kind::Table) return nullptr;
  for (size_t i = 0; i < t.fieldNames.size(); i++) {
    if (t.fieldNames[i] == name) return t.fieldValues[i].kind == Value::Kind::Nil ? nullptr : &t.fieldValues[i];
  }
  return nullptr;
}
int PartyCount() {
  int n = 0;
  for (int i = 0; i < 6; i++) n += Valid(PartyRecord(i)) ? 1 : 0;
  return n;
}
bool RowHeld(uint16_t row) {
  for (int i = 0; i < 6; i++) {
    uint8_t* r = PartyRecord(i);
    if (Valid(r) && U16(r + 0xBA) == row) return true;
  }
  for (int b = 0; b < pcboxCount(); b++) {
    for (int i = 0; i < 30; i++) {
      uint8_t* r = BoxRecord(b, i);
      if (Valid(r) && U16(r + 0xBA) == row) return true;
    }
  }
  return false;
}

std::map<uint32_t, std::array<uint16_t, 4>> sOrigDarkWaza;
uint8_t* DarkWazaBytes(uint32_t row) {
  if (row == 0 || row >= darkPokemonList_number) return nullptr;
  uint8_t* d = reinterpret_cast<uint8_t*>(DeckDarkPokemon::getDeckDarkPokemonObj(row));
  return d == nullptr ? nullptr : d + 0x0C;
}
void WriteDarkWaza(uint32_t row, const std::array<uint16_t, 4>& v) {
  uint8_t* b = DarkWazaBytes(row);
  if (b == nullptr) return;
  if (sOrigDarkWaza.find(row) == sOrigDarkWaza.end()) {
    std::array<uint16_t, 4> o{};
    for (int i = 0; i < 4; i++) o[i] = static_cast<uint16_t>((b[2 * i] << 8) | b[2 * i + 1]);
    sOrigDarkWaza[row] = o;
  }
  for (int i = 0; i < 4; i++) { b[2 * i] = static_cast<uint8_t>(v[i] >> 8); b[2 * i + 1] = static_cast<uint8_t>(v[i]); }
}
void RestoreDarkWaza(uint32_t row) {
  auto it = sOrigDarkWaza.find(row);
  if (it == sOrigDarkWaza.end()) return;
  WriteDarkWaza(row, it->second);
  sOrigDarkWaza.erase(it);
}

void SetOwnMovePp(uint8_t* rec, uint32_t i, uint8_t pp) { if (i < 4) rec[0x80 + 4 * i + 2] = pp; }

Value ApiGivePartyPokemon(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  static const char* const kKnown[] = {"species", "level", "shadow", "heart", "ivs", "moves", "shiny", "ability", "hidden_ability", "extra_move", "shadow_moves", "under", "friendship"};
  if (a.size() != 1 || a[0].kind != Value::Kind::Table) { error = "give_party_pokemon{species = ..., level = ..., [shadow, heart, ivs, moves, shiny]}"; return Value(); }
  const Value& t = a[0];
  for (const std::string& k : t.fieldNames) {
    bool ok = false;
    for (const char* n : kKnown) ok = ok || k == n;
    if (!ok) { error = "give_party_pokemon: unknown field \"" + k + "\" (species, level, shadow, heart, ivs, moves, shiny, ability, hidden_ability, extra_move, shadow_moves, under, friendship)"; return Value(); }
  }
  auto num = [&](const char* name, int64_t lo, int64_t hi, int64_t def, int64_t& out) {
    const Value* v = Get(t, name);
    if (v == nullptr) { out = def; return true; }
    if (v->kind != Value::Kind::Int || v->integer < lo || v->integer > hi) { error = std::string("give_party_pokemon: ") + name + " must be a whole number " + std::to_string(lo) + " to " + std::to_string(hi); return false; }
    out = v->integer;
    return true;
  };
  int64_t species = 0, level = 0, shadow = 0, heart = -1, ability = -1, extraMove = 0, friendship = -1;
  if (!num("species", 1, 0xFFFF, 0, species) || !num("level", 1, 100, 5, level) || !num("shadow", 0, 0xFFFF, 0, shadow) || !num("heart", 0, 65535, -1, heart) ||
      !num("ability", 0, 1, -1, ability) || !num("extra_move", 0, 0xFFFF, 0, extraMove) || !num("friendship", 0, 255, -1, friendship)) return Value();
  if (extraMove != 0 && (waza_data_number == nullptr || extraMove >= static_cast<int64_t>(*waza_data_number))) { error = "give_party_pokemon: extra_move is not a move"; return Value(); }
  if (species == 0) { error = "give_party_pokemon: species is needed"; return Value(); }
  int32_t moves[4] = {0, 0, 0, 0};
  if (const Value* mv = Get(t, "moves")) {
    if (mv->kind != Value::Kind::List || mv->fieldValues.size() > 4) { error = "give_party_pokemon: moves is a list of up to 4 moves"; return Value(); }
    for (size_t i = 0; i < mv->fieldValues.size(); i++) {
      if (mv->fieldValues[i].kind != Value::Kind::Int || mv->fieldValues[i].integer < 0 || mv->fieldValues[i].integer > 0xFFFF) { error = "give_party_pokemon: moves are move numbers"; return Value(); }
      moves[i] = static_cast<int32_t>(mv->fieldValues[i].integer);
    }
  }
  int32_t picks[4] = {0, 0, 0, 0}, under[4] = {0, 0, 0, 0};
  bool havePicks = false;
  for (int which = 0; which < 2; which++) {
    const Value* lv = Get(t, which == 0 ? "shadow_moves" : "under");
    if (lv == nullptr) continue;
    if (lv->kind != Value::Kind::List || lv->fieldValues.size() > 4) { error = std::string("give_party_pokemon: ") + (which == 0 ? "shadow_moves" : "under") + " is a list of up to 4 moves"; return Value(); }
    for (size_t i = 0; i < lv->fieldValues.size(); i++) {
      if (lv->fieldValues[i].kind != Value::Kind::Int || lv->fieldValues[i].integer < 0 || lv->fieldValues[i].integer > 0xFFFF) { error = "give_party_pokemon: moves are move numbers"; return Value(); }
      (which == 0 ? picks : under)[i] = static_cast<int32_t>(lv->fieldValues[i].integer);
    }
    if (which == 0) havePicks = true;
  }
  if (havePicks && shadow == 0) { error = "give_party_pokemon: shadow_moves needs shadow = <row>"; return Value(); }
  int ivs[6] = {-1, -1, -1, -1, -1, -1};
  if (const Value* iv = Get(t, "ivs")) {
    if (iv->kind == Value::Kind::Int && iv->integer >= 0 && iv->integer <= 31) {
      for (int& v : ivs) v = static_cast<int>(iv->integer);
    } else if (iv->kind == Value::Kind::List && iv->fieldValues.size() == 6) {
      for (int i = 0; i < 6; i++) {
        const Value& v = iv->fieldValues[i];
        if (v.kind != Value::Kind::Int || v.integer < 0 || v.integer > 31) { error = "give_party_pokemon: ivs are 0 to 31"; return Value(); }
        ivs[i] = static_cast<int>(v.integer);
      }
    } else { error = "give_party_pokemon: ivs is one number 0-31 or a list of 6 (HP, Atk, Def, SpA, SpD, Spe)"; return Value(); }
  }
  bool shiny = false;
  if (const Value* sh = Get(t, "shiny")) {
    if (sh->kind != Value::Kind::Bool) { error = "give_party_pokemon: shiny is true or false"; return Value(); }
    shiny = sh->boolean;
  }
  bool hidden = false;
  if (const Value* hv = Get(t, "hidden_ability")) {
    if (hv->kind != Value::Kind::Bool) { error = "give_party_pokemon: hidden_ability is true or false"; return Value(); }
    hidden = hv->boolean;
  }
  Value out = Value::Table();
  auto answer = [&](const char* status, int slot) {
    out.Set("status", Value::Text(status)).Set("slot", static_cast<int64_t>(slot));
    std::fprintf(stderr, "[script %s] give_party_pokemon(species %lld, level %lld%s%s): %s%s\n", mod.c_str(), static_cast<long long>(species),
                 static_cast<long long>(level), shadow != 0 ? ", Shadow row " : "", shadow != 0 ? std::to_string(shadow).c_str() : "", status,
                 slot > 0 ? (" (slot " + std::to_string(slot) + ")").c_str() : "");
    return out;
  };
  if (fightIsFight()) return answer("refused", 0);
  if (PartyCount() >= 6) return answer("no_room", 0);
  int32_t r;
  if (shadow != 0) {
    if (static_cast<uint32_t>(shadow) >= darkPokemonList_number) return answer("bad", 0);
    const uint16_t was = darkPokemonList[shadow];
    RestoreDarkWaza(static_cast<uint32_t>(shadow));
    if (havePicks) {
      std::array<uint16_t, 4> list{0, 0, 0, 0};
      for (int i = 0; i < 4; i++) list[i] = (picks[i] >= 0x164 && picks[i] < 0x176) ? static_cast<uint16_t>(picks[i]) : 0;
      WriteDarkWaza(static_cast<uint32_t>(shadow), list);
    }
    darkPokemonList[shadow] = static_cast<uint16_t>(species);
    r = PortXD_GiftShadow(static_cast<int32_t>(shadow), static_cast<int32_t>(level));
    darkPokemonList[shadow] = was;
    if (r >= 0 && heart >= 0) {
      if (DarkPokemon* d = darkPokemonGetDarkPokemon(static_cast<uint32_t>(shadow))) d->setDarkPoint(static_cast<float>(heart));
    }
    if (r == -4) return answer("already_have", 0);
  } else {
    r = PortXD_GiftPokemon(static_cast<int32_t>(species), static_cast<int32_t>(level), moves[0], moves[1], moves[2], moves[3], 1);
  }
  if (r < 0) return answer(r == -2 || r == -1 ? "no_room" : "bad", 0);
  uint8_t* p = PartyRecord(r);
  if (!Valid(p)) return answer("bad", 0);
  if (havePicks) {
    int nextUnder = 0;
    for (int i = 0; i < 4; i++) {
      int32_t m = picks[i];
      if (m >= 0x164 && m < 0x176) { while (nextUnder < 4 && under[nextUnder] == 0) nextUnder++; m = nextUnder < 4 ? under[nextUnder++] : 0; }
      pokemon_SetPokemonWazaDataId(p, static_cast<uint32_t>(i) + 4, static_cast<uint16_t>(m));
      SetOwnMovePp(p, static_cast<uint32_t>(i), m != 0 ? wazaDB_GetPp(static_cast<uint16_t>(m)) : 0);
    }
    std::fprintf(stderr, "[script %s] give_party_pokemon: PP of places 0..7: %u %u %u %u | %u %u %u %u\n", mod.c_str(), pokemon_GetPokemonWazaPp(p, 0), pokemon_GetPokemonWazaPp(p, 1),
                 pokemon_GetPokemonWazaPp(p, 2), pokemon_GetPokemonWazaPp(p, 3), p[0x82], p[0x86], p[0x8A],
                 p[0x8E]);
    std::fprintf(stderr, "[script %s] give_party_pokemon: Shadow places %d %d %d %d, record (raw) %u %u %u %u, shown now %u %u %u %u\n", mod.c_str(), picks[0], picks[1], picks[2], picks[3],
                 pokemon_GetPokemonWazaDataId(p, 4), pokemon_GetPokemonWazaDataId(p, 5), pokemon_GetPokemonWazaDataId(p, 6), pokemon_GetPokemonWazaDataId(p, 7),
                 pokemon_GetPokemonWazaDataId(p, 0), pokemon_GetPokemonWazaDataId(p, 1), pokemon_GetPokemonWazaDataId(p, 2), pokemon_GetPokemonWazaDataId(p, 3));
  } else if (shadow != 0 && (moves[0] | moves[1] | moves[2] | moves[3]) != 0) {
    int next = 0;
    int target[4] = {0, 0, 0, 0};
    bool underShadow[4] = {false, false, false, false};
    for (uint32_t i = 0; i < 4; i++) {
      const uint16_t cur = pokemon_GetPokemonWazaDataId(p, i);
      if (cur >= 0x164 && cur < 0x176) { underShadow[i] = true; continue; }
      while (next < 4 && moves[next] == 0) next++;
      if (next < 4) target[i] = moves[next++];
    }
    for (uint32_t i = 0; i < 4; i++) {
      if (!underShadow[i]) continue;
      while (next < 4 && moves[next] == 0) next++;
      if (next < 4) target[i] = moves[next++];
    }
    for (int pass = 0; pass < 2; pass++) {
      for (uint32_t i = 0; i < 4; i++) {
        if (target[i] != 0 && underShadow[i] == (pass == 0)) {
          pokemon_SetPokemonWazaDataId(p, i + 4, static_cast<uint16_t>(target[i]));
          SetOwnMovePp(p, i, wazaDB_GetPp(static_cast<uint16_t>(target[i])));
        }
      }
    }
    std::fprintf(stderr, "[script %s] give_party_pokemon: Shadow moves asked %d %d %d %d, now (raw) %u %u %u %u\n", mod.c_str(), moves[0], moves[1], moves[2], moves[3],
                 pokemon_GetPokemonWazaDataId(p, 4), pokemon_GetPokemonWazaDataId(p, 5), pokemon_GetPokemonWazaDataId(p, 6), pokemon_GetPokemonWazaDataId(p, 7));
  }
  if (friendship >= 0) pokemonBiosSetFriend(p, static_cast<uint16_t>(friendship));
  if (ivs[0] >= 0) {
    pokemonBiosSetMaxHpRnd(p, static_cast<uint16_t>(ivs[0])), pokemonBiosSetPhyAtkRnd(p, static_cast<uint16_t>(ivs[1]));
    pokemonBiosSetPhyDefRnd(p, static_cast<uint16_t>(ivs[2])), pokemonBiosSetSpeAtkRnd(p, static_cast<uint16_t>(ivs[3]));
    pokemonBiosSetSpeDefRnd(p, static_cast<uint16_t>(ivs[4])), pokemonBiosSetNimblenessRnd(p, static_cast<uint16_t>(ivs[5]));
  }
  if (shiny && xd::teams::MakeShiny(p, pokemonBiosGetCatchTrainerRnd(p)) && shadow != 0) {
    if (DarkPokemon* d = darkPokemonGetDarkPokemon(static_cast<uint32_t>(shadow))) d->setRnd(U32(p + 0x28));
  }
  if (ability >= 0) pokemonBiosSetTokuseiFlag(p, ability != 0);
  bool hiddenGiven = false;
  if (hidden && xd::hidden::Enabled()) hiddenGiven = xd::hidden::Give(p, true);
  out.Set("hidden", Value::Bool(hiddenGiven));
  if (extraMove != 0) {
    uint32_t at = 3;
    bool known = false;
    for (uint32_t i = 0; i < 4; i++) known = known || pokemon_GetPokemonWazaDataId(p, i) == static_cast<uint16_t>(extraMove);
    for (uint32_t i = 0; i < 4; i++) {
      if (pokemon_GetPokemonWazaDataId(p, i) == 0) { at = i; break; }
    }
    if (!known) {
      pokemon_SetPokemonWazaDataId(p, at, static_cast<uint16_t>(extraMove));
      pokemon_SetPokemonWazaPp(p, at, wazaDB_GetPp(static_cast<uint16_t>(extraMove)));
    }
  }
  pokemonResetBasisStatus(p);
  return answer("party", r + 1);
}

Value ApiHealPartyPokemon(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 2 || a[0].kind != Value::Kind::Int || a[1].kind != Value::Kind::Table) {
    error = "heal_party_pokemon(slot 1-6, {hp = n | \"full\", revive = \"half\" | \"full\", status = true, all = true})";
    return Value();
  }
  const Value& t = a[1];
  for (const std::string& k : t.fieldNames) {
    if (k != "hp" && k != "revive" && k != "status" && k != "all") { error = "heal_party_pokemon: unknown field \"" + k + "\" (hp, revive, status, all)"; return Value(); }
  }
  int64_t hpAdd = 0;
  bool hpFull = false, cure = false, all = false;
  int revive = 0;
  if (const Value* v = Get(t, "hp")) {
    if (v->kind == Value::Kind::Int && v->integer != 0) hpAdd = v->integer;
    else if (v->kind == Value::Kind::String && v->text == "full") hpFull = true;
    else { error = "heal_party_pokemon: hp is a whole number (not 0) or \"full\""; return Value(); }
  }
  if (const Value* v = Get(t, "revive")) {
    if (v->kind == Value::Kind::String && (v->text == "half" || v->text == "full")) revive = v->text == "full" ? 2 : 1;
    else { error = "heal_party_pokemon: revive is \"half\" or \"full\""; return Value(); }
  }
  if (const Value* v = Get(t, "status")) {
    if (v->kind != Value::Kind::Bool) { error = "heal_party_pokemon: status is true or false"; return Value(); }
    cure = v->boolean;
  }
  if (const Value* v = Get(t, "all")) {
    if (v->kind != Value::Kind::Bool) { error = "heal_party_pokemon: all is true or false"; return Value(); }
    all = v->boolean;
  }
  const int slot = static_cast<int>(a[0].integer) - 1;
  Value out = Value::Table();
  auto answer = [&](const char* status, uint8_t* p) {
    const int hp = p ? pokemon_GetHp(p) : 0, maxHp = p ? pokemon_GetMaxHp(p) : 0;
    out.Set("status", Value::Text(status)).Set("hp", static_cast<int64_t>(hp)).Set("max_hp", static_cast<int64_t>(maxHp));
    std::fprintf(stderr, "[script %s] heal_party_pokemon(%d): %s (HP %d/%d)\n", mod.c_str(), slot + 1, status, hp, maxHp);
    return out;
  };
  if (fightIsFight()) return answer("refused", nullptr);
  if (slot < 0 || slot >= 6 || !Valid(PartyRecord(slot))) return answer("no_pokemon", nullptr);
  uint8_t* p = PartyRecord(slot);
  if (all) {
    pokemonAllKaihuku(p);
    return answer("healed", p);
  }
  const int32_t hp0 = pokemon_GetHp(p), maxHp = pokemon_GetMaxHp(p);
  bool changed = false;
  if (hp0 <= 0) {
    if (revive == 0) return answer("fainted", p);
    pokemon_SetHp(p, static_cast<uint16_t>(revive == 2 ? maxHp : std::max<int32_t>(1, maxHp / 2)));
    changed = true;
  } else {
    const int32_t want = hpFull ? maxHp : static_cast<int32_t>(std::min<int64_t>(maxHp, hp0 + hpAdd));
    if (want > hp0) {
      pokemon_SetHp(p, static_cast<uint16_t>(want));
      changed = true;
    } else if (hpAdd < 0 && hp0 > 1) {
      pokemon_SetHp(p, static_cast<uint16_t>(std::max<int64_t>(1, hp0 + hpAdd)));
      return answer("hurt", p);
    }
  }
  if (cure) {
    for (uint16_t id = 3; id <= 8; id++) pokemonInitJoutaiDataId(p, id);
    changed = true;
  }
  return answer(changed ? "healed" : "no_effect", p);
}

Value ApiReleasePartyPokemon(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int) { error = "release_party_pokemon(slot 1-6)"; return Value(); }
  const int slot = static_cast<int>(a[0].integer) - 1;
  if (fightIsFight() || slot < 0 || slot >= 6 || !Valid(PartyRecord(slot))) {
    std::fprintf(stderr, "[script %s] release_party_pokemon(%d) refused: %s\n", mod.c_str(), slot + 1, fightIsFight() ? "a battle is running" : "no Pokemon in that slot");
    return Value::Bool(false);
  }
  uint8_t* rec = PartyRecord(slot);
  const uint16_t species = U16(rec), row = U16(rec + 0xBA);
  pokemonInit(reinterpret_cast<uintptr_t>(rec));
  for (int i = slot; i < 5; i++) {
    uint8_t* next = PartyRecord(i + 1);
    if (!Valid(next)) break;
    pokemonBiosCopy(PartyRecord(i), next);
    pokemonInit(reinterpret_cast<uintptr_t>(next));
  }
  if (row != 0 && !RowHeld(row)) { xd::teams::ResetShadowRecord(row); RestoreDarkWaza(row); }
  std::fprintf(stderr, "[script %s] release_party_pokemon(%d): species %u released%s\n", mod.c_str(), slot + 1, static_cast<unsigned>(species),
               row != 0 ? (", Shadow row " + std::to_string(row) + " back to never met").c_str() : "");
  return Value::Bool(true);
}

Value ApiResetShadowRow(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int) { error = "reset_shadow_row(row)"; return Value(); }
  const int64_t row = a[0].integer;
  const char* why = nullptr;
  if (row < 1 || static_cast<uint32_t>(row) >= darkPokemonList_number) why = "no such Shadow row";
  else if (fightIsFight()) why = "a battle is running";
  else if (RowHeld(static_cast<uint16_t>(row))) why = "a party or PC box Pokemon holds that row";
  if (why == nullptr && !xd::teams::ResetShadowRecord(static_cast<uint32_t>(row))) why = "the row has no record";
  if (why == nullptr) RestoreDarkWaza(static_cast<uint32_t>(row));
  if (why != nullptr) {
    std::fprintf(stderr, "[script %s] reset_shadow_row(%lld) refused: %s\n", mod.c_str(), static_cast<long long>(row), why);
    return Value::Bool(false);
  }
  return Value::Bool(true);
}

std::map<uint16_t, uint16_t> sFrom;
uint32_t sFromRows = 0;
void BuildFrom() {
  const uint32_t rows = pokemon_data_number != nullptr ? *pokemon_data_number : 0;
  if (rows == sFromRows) return;
  sFrom.clear();
  sFromRows = rows;
  for (uint32_t id = 1; id < rows && id < 0x2000; id++) {
    uint16_t to[16];
    const int n = PortXD_SpeciesEvolvesInto(static_cast<int>(id), to, 16);
    for (int i = 0; i < n; i++) sFrom.emplace(to[i], static_cast<uint16_t>(id));
  }
}
Value ApiEvolutions(const std::string&, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int) { error = "evolutions(species)"; return Value(); }
  uint16_t to[16];
  const int n = PortXD_SpeciesEvolvesInto(static_cast<int>(a[0].integer), to, 16);
  Value list = Value::List();
  for (int i = 0; i < n; i++) list.Add(Value::Int(to[i]));
  return list;
}
Value ApiEvolutionItems(const std::string&, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int) { error = "evolution_items(species)"; return Value(); }
  uint16_t items[16];
  const int n = PortXD_EvolutionItems(static_cast<uint16_t>(a[0].integer), items, 16);
  Value list = Value::List();
  for (int i = 0; i < n; i++) list.Add(Value::Int(items[i]));
  return list;
}
Value ApiEvolvesByFriendship(const std::string&, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int) { error = "evolves_by_friendship(species)"; return Value(); }
  return Value::Bool(PortXD_EvolvesByFriendship(static_cast<uint16_t>(a[0].integer)) != 0);
}
Value ApiFirstEvolution(const std::string&, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int) { error = "first_evolution(species)"; return Value(); }
  BuildFrom();
  uint16_t s = static_cast<uint16_t>(a[0].integer);
  for (int guard = 0; guard < 8; guard++) {
    auto it = sFrom.find(s);
    if (it == sFrom.end()) break;
    s = it->second;
  }
  return Value::Int(s);
}

constexpr size_t kDarkBytes = 0x48;
constexpr const char* kStashCol = "~stash";

uint8_t* DarkRecord(uint16_t row) {
  if (row == 0 || row >= darkPokemonList_number) return nullptr;
  return reinterpret_cast<uint8_t*>(darkPokemonGetDarkPokemon(row));
}
void PutBytes(Record& rec, const char* prefix, const uint8_t* src, size_t n) {
  for (size_t at = 0, i = 0; at < n; at += 8, i++) {
    uint64_t v = 0;
    std::memcpy(&v, src + at, std::min<size_t>(8, n - at));
    rec[std::string(prefix) + std::to_string(i)].number = static_cast<int64_t>(v);
  }
}
bool GetBytes(const Record& rec, const char* prefix, uint8_t* dst, size_t n) {
  for (size_t at = 0, i = 0; at < n; at += 8, i++) {
    auto f = rec.find(std::string(prefix) + std::to_string(i));
    if (f == rec.end() || f->second.isText) return false;
    const uint64_t v = static_cast<uint64_t>(f->second.number);
    std::memcpy(dst + at, &v, std::min<size_t>(8, n - at));
  }
  return true;
}
Collection& StashCol(const std::string& mod) { return sStore[mod][kStashCol]; }
std::string PartyKey(const std::string& name, int i) { return name + "|party|" + std::to_string(i); }
std::string BagKey(const std::string& name, int kind, int i) { return name + "|bag|" + std::to_string(kind) + "|" + std::to_string(i); }
std::string BagHead(const std::string& name) { return name + "|bag"; }
void DropEmptyStash(const std::string& mod) {
  auto m = sStore.find(mod);
  if (m == sStore.end()) return;
  auto c = m->second.find(kStashCol);
  if (c != m->second.end() && c->second.empty()) m->second.erase(c);
  if (m->second.empty()) sStore.erase(m);
}
int StashedPartyCount(const std::string& mod, const std::string& name) {
  const Collection* c = Find(mod, kStashCol);
  int n = 0;
  while (c && c->count(PartyKey(name, n))) n++;
  return n;
}
bool NameArg(const std::vector<Value>& a, std::string& out) {
  if (a.empty() || a[0].kind != Value::Kind::String || a[0].text.empty() || a[0].text.size() > 24 || a[0].text.find('|') != std::string::npos) return false;
  out = a[0].text;
  return true;
}

Value ApiPartyStash(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  std::string name;
  if (a.size() != 1 || !NameArg(a, name)) { error = "party_stash(\"name\"): a name of 1 to 24 letters, no '|'"; return Value(); }
  const char* why = fightIsFight() ? "a battle is running" : (StashedPartyCount(mod, name) > 0 ? "a party is already put away under that name" : nullptr);
  if (why) {
    std::fprintf(stderr, "[script %s] party_stash(\"%s\") refused: %s\n", mod.c_str(), name.c_str(), why);
    return Value::Bool(false);
  }
  int n = 0;
  for (int i = 0; i < 6; i++) {
    uint8_t* r = PartyRecord(i);
    if (!Valid(r)) continue;
    Record rec;
    PutBytes(rec, "b", r, kRecordBytes);
    const uint16_t row = U16(r + 0xBA);
    if (const uint8_t* d = DarkRecord(row)) { rec["row"].number = row; PutBytes(rec, "d", d, kDarkBytes); }
    StashCol(mod)[PartyKey(name, n++)] = std::move(rec);
  }
  for (int i = 0; i < 6; i++) if (uint8_t* r = PartyRecord(i)) pokemonInit(reinterpret_cast<uintptr_t>(r));
  std::fprintf(stderr, "[script %s] party_stash(\"%s\"): %d Pokemon put away, the party is empty\n", mod.c_str(), name.c_str(), n);
  DropEmptyStash(mod);
  return Value::Int(n);
}

Value ApiPartyRestore(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  std::string name;
  if (a.size() != 1 || !NameArg(a, name)) { error = "party_restore(\"name\")"; return Value(); }
  const int n = StashedPartyCount(mod, name), have = PartyCount();
  const char* why = fightIsFight() ? "a battle is running" : (n == 0 ? "nothing is put away under that name" : (have + n > 6 ? "the party has no room for them" : nullptr));
  if (why) {
    std::fprintf(stderr, "[script %s] party_restore(\"%s\") refused: %s\n", mod.c_str(), name.c_str(), why);
    return Value::Bool(false);
  }
  Collection& c = StashCol(mod);
  int back = 0;
  for (int i = 0; i < n; i++) {
    const Record& rec = c[PartyKey(name, i)];
    uint8_t buf[kRecordBytes];
    if (!GetBytes(rec, "b", buf, kRecordBytes)) continue;
    auto rowf = rec.find("row");
    if (rowf != rec.end()) {
      const uint16_t row = static_cast<uint16_t>(rowf->second.number);
      uint8_t dark[kDarkBytes];
      uint8_t* d = DarkRecord(row);
      if (RowHeld(row)) std::fprintf(stderr, "[script %s] party_restore(\"%s\"): Shadow row %u is held by another Pokemon now: its record is left as it is\n", mod.c_str(), name.c_str(), static_cast<unsigned>(row));
      else if (d && GetBytes(rec, "d", dark, kDarkBytes)) std::memcpy(d, dark, kDarkBytes);
    }
    std::memcpy(PartyRecord(have + back), buf, kRecordBytes);
    back++;
  }
  for (int i = 0; i < n; i++) c.erase(PartyKey(name, i));
  DropEmptyStash(mod);
  std::fprintf(stderr, "[script %s] party_restore(\"%s\"): %d Pokemon back in the party\n", mod.c_str(), name.c_str(), back);
  return Value::Int(back);
}

Value ApiStashedParty(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  std::string name;
  if (a.size() != 1 || !NameArg(a, name)) { error = "stashed_party(\"name\")"; return Value(); }
  Value list = Value::List();
  const Collection* c = Find(mod, kStashCol);
  for (int i = 0; c != nullptr; i++) {
    auto it = c->find(PartyKey(name, i));
    if (it == c->end()) break;
    uint8_t buf[kRecordBytes];
    if (!GetBytes(it->second, "b", buf, kRecordBytes)) continue;
    Value one = Value::Table();
    one.Set("species", static_cast<int64_t>(U16(buf))).Set("level", static_cast<int64_t>(pokemonBiosGetLevel(buf))).Set("shadow_row", static_cast<int64_t>(U16(buf + 0xBA)));
    list.Add(one);
  }
  return list;
}

int PocketKind(const std::string& s) {
  static const std::pair<const char*, int> k[] = {{"balls", 1}, {"items", 2}, {"berries", 3}, {"tms", 4}, {"key_items", 5}, {"colognes", 6}};
  for (auto& [n, v] : k) if (s == n) return v;
  return 0;
}

Value ApiItemCount(const std::string&, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int) { error = "item_count(item): one whole number (ITEM.POKE_BALL)"; return Value(); }
  int64_t n = 0;
  for (int kind = 1; kind <= 7; kind++) {
    uint16_t count = 0, max = 0;
    uint8_t f1 = 0, f2 = 0;
    uint8_t* ary = static_cast<uint8_t*>(heroItemGetItemKindToItemAryPtr(nullptr, static_cast<uint8_t>(kind), &count, &max, &f1, &f2));
    if (ary == nullptr) continue;
    for (int i = 0; i < count; i++) {
      if (static_cast<int64_t>(itemBiosGetItemDataId(ary + 4 * i)) == a[0].integer) n += itemBiosGetNum(ary + 4 * i);
    }
  }
  return Value::Int(n);
}

Value ApiBagStash(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  std::string name;
  uint32_t mask = (1u << 1) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 6);
  bool ok = (a.size() == 1 || a.size() == 2) && NameArg(a, name);
  if (ok && a.size() == 2) {
    ok = a[1].kind == Value::Kind::List || a[1].kind == Value::Kind::Table;
    mask = 0;
    for (size_t i = 0; ok && i < a[1].fieldValues.size(); i++) {
      const int k = a[1].fieldValues[i].kind == Value::Kind::String ? PocketKind(a[1].fieldValues[i].text) : 0;
      ok = k != 0, mask |= 1u << k;
    }
  }
  if (!ok) { error = "bag_stash(\"name\" [, { \"balls\", \"items\", \"berries\", \"tms\", \"key_items\", \"colognes\" }])"; return Value(); }
  const Collection* have = Find(mod, kStashCol);
  const char* why = fightIsFight() ? "a battle is running" : (have && have->count(BagHead(name)) ? "a bag is already put away under that name" : nullptr);
  if (why) {
    std::fprintf(stderr, "[script %s] bag_stash(\"%s\") refused: %s\n", mod.c_str(), name.c_str(), why);
    return Value::Bool(false);
  }
  Collection& c = StashCol(mod);
  int slots = 0;
  for (int kind = 1; kind <= 6; kind++) {
    if (!(mask & (1u << kind))) continue;
    uint16_t count = 0, max = 0;
    uint8_t f1 = 0, f2 = 0;
    uint8_t* ary = static_cast<uint8_t*>(heroItemGetItemKindToItemAryPtr(nullptr, static_cast<uint8_t>(kind), &count, &max, &f1, &f2));
    if (ary == nullptr) continue;
    for (int i = 0; i < count; i++) {
      const uint32_t v = U32(ary + 4 * i);
      if (v != 0) { c[BagKey(name, kind, i)]["v"].number = v; slots++; }
    }
    itemInitAry(ary, count);
  }
  c[BagHead(name)]["pockets"].number = mask;
  std::fprintf(stderr, "[script %s] bag_stash(\"%s\"): %d bag slot(s) put away, those pockets are empty\n", mod.c_str(), name.c_str(), slots);
  return Value::Int(slots);
}

Value ApiBagClear(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  uint32_t mask = (1u << 1) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 6);
  bool ok = a.size() <= 1;
  if (ok && a.size() == 1) {
    ok = a[0].kind == Value::Kind::List || a[0].kind == Value::Kind::Table;
    mask = 0;
    for (size_t i = 0; ok && i < a[0].fieldValues.size(); i++) {
      const int k = a[0].fieldValues[i].kind == Value::Kind::String ? PocketKind(a[0].fieldValues[i].text) : 0;
      ok = k != 0, mask |= 1u << k;
    }
  }
  if (!ok) { error = "bag_clear([{ \"balls\", \"items\", \"berries\", \"tms\", \"key_items\", \"colognes\" }])"; return Value(); }
  if (fightIsFight()) { std::fprintf(stderr, "[script %s] bag_clear refused: a battle is running\n", mod.c_str()); return Value::Bool(false); }
  int slots = 0;
  for (int kind = 1; kind <= 6; kind++) {
    if (!(mask & (1u << kind))) continue;
    uint16_t count = 0, max = 0;
    uint8_t f1 = 0, f2 = 0;
    uint8_t* ary = static_cast<uint8_t*>(heroItemGetItemKindToItemAryPtr(nullptr, static_cast<uint8_t>(kind), &count, &max, &f1, &f2));
    if (ary == nullptr) continue;
    for (int i = 0; i < count; i++) if (U32(ary + 4 * i) != 0) slots++;
    itemInitAry(ary, count);
  }
  std::fprintf(stderr, "[script %s] bag_clear: %d bag slot(s) emptied\n", mod.c_str(), slots);
  return Value::Int(slots);
}

Value ApiSetMoney(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int || a[0].integer < 0 || a[0].integer > 9999999) { error = "set_money(amount): a whole number 0 to 9999999"; return Value(); }
  heroBiosSetPokedoru(reinterpret_cast<void*>(savedataGetStatus(0, 2)), static_cast<int32_t>(a[0].integer));
  std::fprintf(stderr, "[script %s] set_money(%lld)\n", mod.c_str(), static_cast<long long>(a[0].integer));
  return Value::Bool(true);
}

Value ApiBagRestore(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  std::string name;
  if (a.size() != 1 || !NameArg(a, name)) { error = "bag_restore(\"name\")"; return Value(); }
  const Collection* have = Find(mod, kStashCol);
  const char* why = fightIsFight() ? "a battle is running" : (!(have && have->count(BagHead(name))) ? "nothing is put away under that name" : nullptr);
  if (why) {
    std::fprintf(stderr, "[script %s] bag_restore(\"%s\") refused: %s\n", mod.c_str(), name.c_str(), why);
    return Value::Bool(false);
  }
  Collection& c = StashCol(mod);
  const uint32_t mask = static_cast<uint32_t>(c[BagHead(name)]["pockets"].number);
  int slots = 0, lost = 0;
  for (int kind = 1; kind <= 6; kind++) {
    if (!(mask & (1u << kind))) continue;
    uint16_t count = 0, max = 0;
    uint8_t f1 = 0, f2 = 0;
    uint8_t* ary = static_cast<uint8_t*>(heroItemGetItemKindToItemAryPtr(nullptr, static_cast<uint8_t>(kind), &count, &max, &f1, &f2));
    if (ary != nullptr) itemInitAry(ary, count);
    const std::string prefix = name + "|bag|" + std::to_string(kind) + "|";
    for (auto it = c.lower_bound(prefix); it != c.end() && it->first.compare(0, prefix.size(), prefix) == 0;) {
      const int i = std::atoi(it->first.c_str() + prefix.size());
      const uint32_t v = static_cast<uint32_t>(it->second["v"].number);
      if (ary != nullptr && i < count) { std::memcpy(ary + 4 * i, &v, 4); slots++; } else lost++;
      it = c.erase(it);
    }
  }
  c.erase(BagHead(name));
  DropEmptyStash(mod);
  std::fprintf(stderr, "[script %s] bag_restore(\"%s\"): %d bag slot(s) back%s\n", mod.c_str(), name.c_str(), slots,
               lost ? (", " + std::to_string(lost) + " did not fit (the pocket is smaller now)").c_str() : "");
  return Value::Int(slots);
}

Value ApiBoxPut(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 3 || a[0].kind != Value::Kind::Int || a[1].kind != Value::Kind::Int || a[2].kind != Value::Kind::Int) {
    error = "box_put(party slot 1-6, box, place 1-30)";
    return Value();
  }
  const int slot = static_cast<int>(a[0].integer) - 1, box = static_cast<int>(a[1].integer) - 1, place = static_cast<int>(a[2].integer) - 1;
  const char* why = nullptr;
  uint8_t* rec = slot >= 0 && slot < 6 ? PartyRecord(slot) : nullptr;
  uint8_t* dst = BoxRecord(box, place);
  if (fightIsFight()) why = "a battle is running";
  else if (!Valid(rec)) why = "that party slot is empty";
  else if (dst == nullptr) why = "no such box place";
  else if (Valid(dst)) why = "that box place is taken";
  if (why == nullptr && !PCBOX::getPointer()->setPokemon(reinterpret_cast<Pokemon*>(rec), static_cast<signed char>(box), static_cast<signed char>(place))) {
    why = "the PC box would not take it";
  }
  if (why != nullptr) {
    std::fprintf(stderr, "[script %s] box_put(%d, %d, %d) refused: %s\n", mod.c_str(), slot + 1, box + 1, place + 1, why);
    return Value::Bool(false);
  }
  pokemonInit(reinterpret_cast<uintptr_t>(rec));
  for (int i = slot; i < 5; i++) {
    uint8_t* next = PartyRecord(i + 1);
    if (!Valid(next)) break;
    pokemonBiosCopy(PartyRecord(i), next);
    pokemonInit(reinterpret_cast<uintptr_t>(next));
  }
  return Value::Bool(true);
}
Value ApiShadowMoves(const std::string&, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int) { error = "shadow_moves(row): one whole number (a Shadow row)"; return Value(); }
  Value list = Value::List();
  const int64_t row = a[0].integer;
  if (row <= 0 || row >= static_cast<int64_t>(darkPokemonList_number)) return list;
  std::array<uint16_t, 4> w{0, 0, 0, 0};
  const auto it = sOrigDarkWaza.find(static_cast<uint32_t>(row));
  if (it != sOrigDarkWaza.end()) w = it->second;
  else if (const uint8_t* b = DarkWazaBytes(static_cast<uint32_t>(row))) for (int i = 0; i < 4; i++) w[i] = static_cast<uint16_t>((b[2 * i] << 8) | b[2 * i + 1]);
  for (uint16_t m : w) if (m >= 0x164 && m <= 0x175) list.Add(Value::Int(m));
  return list;
}
Value ApiBoxClear(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 2 || a[0].kind != Value::Kind::Int || a[1].kind != Value::Kind::Int) { error = "box_clear(box, place 1-30)"; return Value(); }
  const int box = static_cast<int>(a[0].integer) - 1, place = static_cast<int>(a[1].integer) - 1;
  uint8_t* rec = BoxRecord(box, place);
  if (fightIsFight() || !Valid(rec)) return Value::Bool(false);
  const uint16_t row = U16(rec + 0xBA);
  pokemonInit(reinterpret_cast<uintptr_t>(rec));
  if (row != 0 && !RowHeld(row)) { xd::teams::ResetShadowRecord(row); RestoreDarkWaza(row); }
  (void)mod;
  return Value::Bool(true);
}

std::vector<uint16_t> sPurifyWanted;
int8_t PurifyForget(Pokemon*, unsigned short waza, int32_t) {
  sPurifyWanted.push_back(waza);
  return -1;
}
extern "C" int32_t PortXD_FieldEvolve(void* pokemon, int32_t kind, int32_t item);
Value ApiEvolvePartyPokemon(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int) { error = "evolve_party_pokemon(slot 1-6)"; return Value(); }
  const int slot = static_cast<int>(a[0].integer) - 1;
  Value out = Value::Table();
  uint8_t* rec = slot >= 0 && slot < 6 ? PartyRecord(slot) : nullptr;
  auto answer = [&](const char* status) {
    out.Set("status", Value::Text(status)).Set("species", static_cast<int64_t>(Valid(rec) ? pokemonBiosGetPokemonDataId(rec) & 0xFFFF : 0));
    std::fprintf(stderr, "[script %s] evolve_party_pokemon(%d): %s\n", mod.c_str(), slot + 1, status);
    return out;
  };
  if (fightIsFight() || !Valid(rec) || !xd::scriptext::InStoryThread()) return answer("refused");
  const uint32_t before = pokemonBiosGetPokemonDataId(rec) & 0xFFFF;
  const int32_t r = PortXD_FieldEvolve(rec, 0, 0);
  if (r == 2) return answer("none");
  return answer((pokemonBiosGetPokemonDataId(rec) & 0xFFFF) != before ? "evolved" : "stopped");
}

Value ApiPurifyPartyPokemon(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  if (a.size() != 1 || a[0].kind != Value::Kind::Int) { error = "purify_party_pokemon(slot 1-6)"; return Value(); }
  const int slot = static_cast<int>(a[0].integer) - 1;
  Value out = Value::Table();
  auto answer = [&](const char* status) {
    out.Set("status", Value::Text(status));
    std::fprintf(stderr, "[script %s] purify_party_pokemon(%d): %s\n", mod.c_str(), slot + 1, status);
    return out;
  };
  if (fightIsFight()) return answer("refused");
  uint8_t* rec = slot >= 0 && slot < 6 ? PartyRecord(slot) : nullptr;
  if (!Valid(rec)) return answer("refused");
  const uint16_t darkId = pokemonBiosGetDarkpokemonDataId(rec);
  if (darkId == 0) return answer("not_shadow");
  if (DarkPokemon* d = darkPokemonGetDarkPokemon(darkId); d != nullptr && d->isRelive()) return answer("already");
  const int levelFrom = pokemonBiosGetLevel(rec);
  std::vector<uint16_t> before;
  for (int i = 0; i < 4; i++) before.push_back(pokemon_GetPokemonWazaDataId(rec, static_cast<uint32_t>(i)));
  pokemonAllKaihuku(rec);
  darkPokemonBiosSetReliveFlag(darkId, 1);
  if (pokemonIsJoutaiDataId(rec, 0x3E)) pokemonInitJoutaiDataId(rec, 0x3E);
  uint32_t gain = pokemonBiosGetPoolExp(rec) + DeckDarkPokemon::getDeckDarkPokemonObj(darkId)->getBonusExp();
  pokemonBiosSetFriend(rec, static_cast<uint16_t>(pokemonBiosGetFriend(rec) + pokemonBiosGetPoolFriend(rec) + 0x46));
  pokemonBiosSetPoolFriend(rec, 0);
  sPurifyWanted.clear();
  const uint32_t gave = gain;
  for (;;) {
    if (gain == 0) { pokemonSetStatus(rec, 0, 0xC6, 0, 0); break; }
    const uint8_t level = pokemonBiosGetLevel(rec);
    if (level >= xdExpLevelLimit) break;
    uint32_t exp = pokemonBiosGetExp(rec);
    const uint32_t next = pokemonGetLevelToExp(rec, static_cast<uint8_t>(level + 1));
    exp += gain;
    if (exp >= next) {
      gain = exp - next;
      pokemonBiosSetExp(rec, next);
      pokemonResetBasisStatus(rec);
      pokemonGetFriendFormPokemonFriendFilterId(rec, pokemonGetSoubiItemSoubiDataId(rec), 0);
      const uint8_t newLevel = pokemonBiosGetLevel(rec);
      uint8_t idx = 0, at = 0;
      uint16_t waza;
      while ((waza = pokemonGetOboeWazaDataId(rec, newLevel, &idx)) != 0) {
        if (pokemonSearchWazaDataId(rec, waza) == -1 && evolutionWazaLearn(rec, waza, &at, 0, reinterpret_cast<void*>(&PurifyForget), nullptr) != 0) {
          pokemonWazaCreate(rec, at, waza);
        }
        idx++;
      }
    } else {
      gain = 0;
      pokemonSetStatus(rec, 0, 0x79, 0, exp);
    }
  }
  Value learned = Value::List(), wanted = Value::List(), now = Value::List();
  for (int i = 0; i < 4; i++) {
    const uint16_t w = pokemon_GetPokemonWazaDataId(rec, static_cast<uint32_t>(i));
    if (w == 0) continue;
    now.Add(Value::Int(w));
    if (std::find(before.begin(), before.end(), w) == before.end()) learned.Add(Value::Int(w));
  }
  for (uint16_t w : sPurifyWanted) wanted.Add(Value::Int(w));
  out.Set("level_from", static_cast<int64_t>(levelFrom)).Set("level", static_cast<int64_t>(pokemonBiosGetLevel(rec))).Set("exp", static_cast<int64_t>(gave));
  out.Set("learned", std::move(learned)).Set("wanted", std::move(wanted)).Set("moves", std::move(now));
  std::fprintf(stderr, "[script %s] purify_party_pokemon(%d): Shadow row %u purified, %u EXP, Lv %d -> %d\n", mod.c_str(), slot + 1, darkId, gave, levelFrom,
               pokemonBiosGetLevel(rec));
  return answer("purified");
}

}

void Describe(void* record, Value& v) {
  const uint8_t* rec = static_cast<const uint8_t*>(record);
  Value ivs = Value::List();
  for (int i = 0; i < 6; i++) ivs.Add(Value::Int(rec[0xA8 + i]));
  v.Set("ivs", ivs);
  const uint32_t ot = U32(rec + 0x24), pid = U32(rec + 0x28);
  v.Set("shiny", static_cast<int64_t>((((ot >> 16) ^ (ot & 0xFFFF) ^ (pid >> 16) ^ (pid & 0xFFFF)) < 8) ? 1 : 0));
  const uint16_t sid = U16(rec + 0xBA);
  v.Set("shadow_row", static_cast<int64_t>(sid));
  if (sid != 0) {
    if (const DarkPokemon* d = darkPokemonGetDarkPokemon(sid)) {
      v.Set("heart", static_cast<int64_t>(d->getDarkPoint()));
      v.Set("purified", static_cast<int64_t>(d->isRelive() ? 1 : 0));
    }
  }
}

bool FindInBoxes(void* pokemon, int& box, int& place) {
  if (pokemon == nullptr) return false;
  const uint8_t* p = static_cast<const uint8_t*>(pokemon);
  const uint16_t species = static_cast<uint16_t>(pokemonBiosGetPokemonDataId(pokemon) & 0xFFFF);
  const uint32_t pid = U32(p + 0x28);
  for (int b = pcboxCount() - 1; b >= 0; b--) {
    for (int i = 0; i < 30; i++) {
      uint8_t* rec = BoxRecord(b, i);
      if (Valid(rec) && U16(rec) == species && U32(rec + 0x28) == pid) {
        box = b + 1, place = i + 1;
        return true;
      }
    }
  }
  return false;
}

void RegisterSaveExt() {
  xd::saveext::Handler h;
  h.name = "modstore";
  h.version = 1;
  h.required = true;
  h.save = SaveSection;
  h.load = LoadSection;
  h.reset = ResetSection;
  xd::saveext::Register(h);
}

void RegisterApis(engine::script::Host& host) {
  host.SetApi("box_put", ApiBoxPut);
  host.SetApi("box_clear", ApiBoxClear);
  host.SetApi("shadow_moves", ApiShadowMoves);
  host.SetApi("purify_party_pokemon", ApiPurifyPartyPokemon);
  host.SetApi("evolve_party_pokemon", ApiEvolvePartyPokemon);
  host.SetApi("store_put", ApiStorePut);
  host.SetApi("store_get", ApiStoreGet);
  host.SetApi("store_remove", ApiStoreRemove);
  host.SetApi("store_keys", ApiStoreKeys);
  host.SetApi("store_count", ApiStoreCount);
  host.SetApi("party_box_swap", ApiPartyBoxSwap);
  host.SetApi("box_pokemon", ApiBoxPokemon);
  host.SetApi("evolutions", ApiEvolutions);
  host.SetApi("first_evolution", ApiFirstEvolution);
  host.SetApi("evolution_items", ApiEvolutionItems);
  host.SetApi("evolves_by_friendship", ApiEvolvesByFriendship);
  host.SetApi("give_party_pokemon", ApiGivePartyPokemon);
  host.SetApi("release_party_pokemon", ApiReleasePartyPokemon);
  host.SetApi("heal_party_pokemon", ApiHealPartyPokemon);
  host.SetApi("reset_shadow_row", ApiResetShadowRow);
  host.SetApi("party_stash", ApiPartyStash);
  host.SetApi("party_restore", ApiPartyRestore);
  host.SetApi("stashed_party", ApiStashedParty);
  host.SetApi("bag_stash", ApiBagStash);
  host.SetApi("bag_restore", ApiBagRestore);
  host.SetApi("bag_clear", ApiBagClear);
  host.SetApi("set_money", ApiSetMoney);
  host.SetApi("item_count", ApiItemCount);
}

}
