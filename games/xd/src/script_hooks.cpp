#include "xd_safari.h"
#include "xd_field_pokemon.h"
#include <controls.h>
#include "button_label.h"
#include "xd_shiny.h"
#include "xd_mod_mail.h"
#include "i18n.h"
#include "xd_added_rows.h"
#include "xd_pc_boxes.h"
#include "xd_forms.h"
#include "xd_gen4_abilities.h"
#include "xd_mod_battle.h"
#include "xd_pokedex.h"
#include "xd_scripts.h"
#include "online_battle.h"
#include "script_teams.h"
#include "xd_rental_box.h"
#include "script_ext.h"
#include "minigame.h"
#include "script_store.h"
#include "xd_real_windows.h"
#include "xd_ui.h"
#include "xd_pokedex.h"

struct Pokemon;
struct PCBOX {
  static PCBOX* getPointer();
  Pokemon* getPokemon(signed char, signed char);
};
extern "C" int32_t pcboxCount(void);

namespace xd::follower {
engine::script::Value ApiSet(const std::string&, const std::vector<engine::script::Value>&, std::string&);
engine::script::Value ApiClear(const std::string&, const std::vector<engine::script::Value>&, std::string&);
engine::script::Value ApiGet(const std::string&, const std::vector<engine::script::Value>&, std::string&);
void Reset();
}
namespace xd::player2 {
engine::script::Value ApiEnable(const std::string&, const std::vector<engine::script::Value>&, std::string&);
engine::script::Value ApiDisable(const std::string&, const std::vector<engine::script::Value>&, std::string&);
engine::script::Value ApiGet(const std::string&, const std::vector<engine::script::Value>&, std::string&);
engine::script::Value ApiToPlayer1(const std::string&, const std::vector<engine::script::Value>&, std::string&);
engine::script::Value ApiTriggeredBy(const std::string&, const std::vector<engine::script::Value>&, std::string&);
engine::script::Value ApiBattlePartner(const std::string&, const std::vector<engine::script::Value>&, std::string&);
void OnRoomReady(int32_t mode);
void BattleOver();
void Reset();
int Member();
}

#include <mods.h>
#include <mod_layout.h>
#include <script_host.h>
#include <script_names.h>
#include <xd_save.h>

#include <algorithm>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include "xd_mod_looks.h"
#include <memory>
#include <string>

extern "C" {
void PortInput_SetPadSwap(int on);
int PortInput_Pad2Present(void);
int PortInput_GetPadSwap(void);
void PortInput_SetCoopChoice(int on, void (*wrongPadFn)(void));
void PortVideo_Notice(const char* text, double seconds);
void PortXD_PlayMenuSound(int event);
extern int32_t pokecoloFrameCounter;
void* fightFloorGetFightOutPokemonPtrToFightTrainerPtr(void* floor, void* fop);
void* fightTrainerGetValidFightOutPokemonPtr(void* trainer, uint16_t index);
uint8_t fightTypeDataBiosGetFightoutPokemonNum(void* data);
void* fightTypeDataBiosGetPtr(uint32_t type);
uint16_t fightFloor_GetFightType(void* floor);
uint8_t fightKind_CheckFightKind(uint8_t kind);
void PortXD_ControllerEnd(void);
uint32_t figthOutPokemonGetPokemonDataId(void* fop);
void* fightOutPokemonGetPokemonPtr(void* fop);
uint16_t pokemon_GetHp(void* poke);
uint16_t pokemon_GetMaxHp(void* poke);
uint8_t pokemonBiosGetLevel(void* poke);
uint16_t fightFloor_GetTurnCount(void* floor);
uint16_t fightGetFightResultId(void);
void PortXD_OnlineTurnActions(void);
void PortXD_OnlineTurnEnd(void);
void PortXD_BattleReplayTurnEnd(void);
void PortXD_BattleReplayBattleEnd(uint32_t result);
void PortXD_OnlineBattleEnd(uint32_t result);
uint8_t fightFloorIsGcHeroWin(void* floor, uint16_t result);
void PortVideo_Notice(const char* text, double seconds);
uint32_t GSflagGet(uint32_t id);
void GSflagSet(uint32_t id, uint32_t value);
extern uint32_t* flag_data_number;
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
uint32_t pokemonBiosGetPokemonDataId(void* pokemon);
void* pokemonDataBiosGetPtr(uint16_t species);
uint32_t pokemonDataBiosGetVoice(void* data);
uint8_t GSsndPlayVolume(uint32_t id, int32_t time, uint8_t vol, uint32_t flag);
int32_t GSsndGetStatus(uint32_t id);
uint32_t pokemonDataBiosGetZokuseiDataId(void* data, uint16_t index);
int32_t GSfloorGetCurrent(void);
struct PortGSvec {
  float x, y, z;
};
int32_t heroItemAddItemDataId(void* hero, uint32_t item, uint32_t num, int32_t slot);
uintptr_t savedataGetStatus(uint32_t save, uint32_t kind);
int32_t heroBiosGetPokedoru(void* hero);
void heroBiosSetPokedoru(void* hero, int32_t value);
uint32_t heroItemCheckHaveItemDataId(void* hero, uint32_t item);
int32_t PortXD_GiftPokemon(int32_t species, int32_t level, int32_t move1, int32_t move2, int32_t move3, int32_t move4, int32_t flags);
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
void* pcboxGetPokemonBoxName(void* pcbox, int8_t box);
uint32_t pokemonBiosGetPokemonDataId(void* pokemon);
uint16_t pokemonBiosGetCatchFloorId(void* pokemon);
uint32_t pokemon_GetRnd(void* pokemon);
uint32_t pokemon_GetCatchTrainerRnd(void* pokemon);
void pokemonBiosSetRnd(void* pokemon, uint32_t rnd);
int32_t GSfloorGetCurrent(void);
extern uint32_t* fight_encount_data_number;
extern void (*PortXD_OnFloorReady)(uint32_t floorID, int32_t mode);
extern void (*PortXD_OnBattleStart)(uint32_t battleID);
extern void (*PortXD_OnBattleEnd)(uint32_t battleID, uint32_t result, int32_t lost);
extern int32_t (*(*PortXD_FieldItemUseFunc)(uint32_t item))(uint16_t, int*);
extern "C" int32_t (*PortXD_HiddenItemUse(uint32_t item))(uint16_t, int*);
extern void (*PortXD_OnHeroStep)(void);
int32_t PortXD_GiftShadow(int32_t shadowId, int32_t level);
int32_t PortXD_ShadowSpecies(int32_t shadowId);
uint32_t PortXD_WildRowOfSpot(int32_t spot);
int PortXD_WildArm(int32_t species, int32_t level);
void PortXD_WildArmShiny(int32_t shiny);
extern "C" uint32_t* __hsd_rand_seed_hold;
extern "C" void PortXD_OrbitCameraSet(bool on, bool snap);
void PortXD_WildDisarm(void);
extern void (*PortXD_ScriptOnFlag)(uint32_t id, uint32_t oldValue, uint32_t newValue);
extern void (*PortXD_ScriptOnMoney)(int32_t oldValue, int32_t newValue);
extern void (*PortXD_ScriptOnCaught)(void* pokemon, int32_t slot);
extern void (*PortXD_ScriptOnMenu)(int32_t which);
uint32_t pokemonBiosGetDarkFlag(void* pokemon);
extern uint32_t* pokemon_data_number;
extern uint32_t* waza_data_number;
void mailMainSendByScrpt(int id);
int32_t mailGetReceiveNumber(int id);
uint32_t mailGetNbMailInMailbox(void);
void menuScriptReciveMail(void);
uint16_t pokemonDB_GetBasisMaxHp(uint16_t);
uint16_t pokemonDB_GetBasisPhyAtk(uint16_t);
uint16_t pokemonDB_GetBasisPhyDef(uint16_t);
uint16_t pokemonDB_GetBasisSpeAtk(uint16_t);
uint16_t pokemonDB_GetBasisSpeDef(uint16_t);
uint16_t pokemonDB_GetBasisNimbleness(uint16_t);
uint16_t pokemonDB_GetGiveExp(uint16_t);
int8_t pokemonDB_GetTokuseiDataId(uint16_t, uint16_t);
void* pokemonDataBiosGetPtr(uint16_t row);
uint16_t pokemonDataBiosGetKowaza(void* data, uint16_t index);
uint16_t pokemonDataBiosGetNumPokemon(void* data);
uint16_t pokemonDataBiosGetNumZukan(void* data);
uint16_t pokemonDataBiosGetGetWazaDataId(void* data, uint16_t index);
uint8_t pokemonDataBiosGetGetWazaLevel(void* data, uint16_t index);
bool pokemonDataBiosGetWazaMcn(void* data, uint16_t index);
uint32_t itemDataBiosGetWazaIDByWazaMachineNo(uint32_t machineNo);
uint8_t pokemonDB_GetZokuseiDataId(uint16_t, uint32_t);
int16_t wazaDB_GetIryoku(uint16_t);
int32_t wazaDB_GetRangeId(uint16_t);
int8_t wazaDB_GetPri(uint16_t);
uint8_t wazaDB_GetZokuseiDataId(uint16_t);
uint8_t wazaDB_GetPp(uint16_t);
uint8_t wazaDB_GetAvg(uint16_t);
int32_t PortXD_MoveCategory(uint16_t waza);
void* peopleGet(uint32_t group, uint32_t id);
void peopleGetPos(int32_t group, int32_t id, PortGSvec* out);
bool GScolsys2HitCollision(PortGSvec* start, PortGSvec* end, float radius, PortGSvec* hitOut);
bool GScolsys2HitNpcCollision(PortGSvec* start, PortGSvec* end, float radius, PortGSvec* hitOut);
}

namespace {

using engine::i18n::Tr;

std::unique_ptr<engine::script::Host> sHost;
engine::script::Names sNames;
std::string sActiveText;

constexpr const char* kHookDamage = "battle.damage";
constexpr const char* kHookPredict = "battle.damage_predict";
constexpr const char* kHookMoveUsed = "battle.move_used";
constexpr const char* kHookTurnStart = "battle.turn_start";
constexpr const char* kHookTurnEnd = "battle.turn_end";
constexpr const char* kHookBattleEnd = "battle.end";
constexpr const char* kHookFieldRoomReady = "field.room_ready";
constexpr const char* kHookFieldBattleStart = "field.battle_start";
constexpr const char* kHookFieldBattleEnd = "field.battle_end";
constexpr const char* kHookFieldItemUse = "field.item_use";
constexpr const char* kHookFieldStep = "field.step";
constexpr const char* kHookFieldFlag = "field.flag_changed";
constexpr const char* kHookFieldMoney = "field.money_changed";
constexpr const char* kHookFieldCaught = "field.pokemon_caught";
constexpr const char* kHookFieldMenu = "field.menu_open";
constexpr const char* kHookAbility = "battle.ability";
constexpr const char* kHookAiSwitch = "battle.ai_switch";
constexpr const char* kHookAiItem = "battle.ai_item";
constexpr const char* kHookReplayKept = "field.replay_kept";
constexpr const char* kHookInputDevice = "input.device_changed";
constexpr const char* kHookFoeTeam = "field.foe_team";
constexpr const char* kHookController = "battle.controller";

constexpr const char* kPrelude =
    "local on = on\n"
    "ITEM_USE = {GAME = 0, REFUSE = 1, CONSUME = 2, KEEP = 3}\n"
    "function on_room_ready(f) on('field.room_ready', function(e) f(e.floor, e.mode) end) end\n"
    "function on_battle_start(f) on('field.battle_start', function(e) f(e.battle) end) end\n"
    "function on_battle_end(f) on('field.battle_end', function(e) f(e.battle, e.result, e.lost) end) end\n"
    "function on_item_use(f) on('field.item_use', function(e) return f(e.item) end) end\n"
    "function on_step(f) on('field.step', function(e) f() end) end\n"
    "function on_flag_changed(f) on('field.flag_changed', function(e) f(e.flag, e.old, e.new) end) end\n"
    "function on_money_changed(f) on('field.money_changed', function(e) f(e.old, e.new) end) end\n"
    "function on_pokemon_caught(f) on('field.pokemon_caught', function(e) f(e.species, e.level, e.slot, e.shadow, e) end) end\n"
    "MENU = {FIELD = 0}\n"
    "function on_menu_open(f) on('field.menu_open', function(e) f(e.menu) end) end\n"
    "AI = {ALLOW = 0, VETO = 1}\n"
    "CONTROLLER = {ONE = 1, TWO = 2}\n"
    "function on_replay_kept(f) on('field.replay_kept', function(e) f(e.label, e.battle, e.won) end) end\n"
    "function on_foe_team(f) on('field.foe_team', function(e) f(e.battle, e.trainer, e.members, e) end) end\n"
    "function on_input_changed(f) on('input.device_changed', function(e) f(e.device, e.previous) end) end\n";

struct LastBattle {
  bool known = false;
  uint32_t battle = 0, result = 0;
  int32_t lost = 0;
  int won = 0;
} sLastBattle;
struct PendingRoom { uint32_t floor = 0, entrancePlusOne = 0; } sPendingRoom;
uint32_t sPendingBattle = 0;
int sItemCode = 0, sItemConsume = 0;

engine::script::Value Battler(void* fop) {
  using engine::script::Value;
  Value v = Value::Table();
  void* pokemon = fightOutPokemonGetPokemonPtr(fop);
  v.Set("species", static_cast<int64_t>(figthOutPokemonGetPokemonDataId(fop) & 0xFFFF));
  if (pokemon != nullptr) {
    v.Set("level", static_cast<int64_t>(pokemonBiosGetLevel(pokemon)));
    v.Set("hp", static_cast<int64_t>(pokemon_GetHp(pokemon)));
    v.Set("max_hp", static_cast<int64_t>(pokemon_GetMaxHp(pokemon)));
  }
  return v;
}

using engine::script::Value;

const engine::mods::AddedRow* OwnRow(const std::string& mod, const char* table, const std::string& key) {
  for (const engine::mods::AddedRow& r : xd::added::Rows()) {
    if (r.mod == mod && r.table == table && r.key == key) return &r;
  }
  return nullptr;
}

Value ApiFlag(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1) { error = "flag(number or name): one argument"; return Value(); }
  uint32_t id = 0;
  if (args[0].kind == Value::Kind::Int) {
    id = static_cast<uint32_t>(args[0].integer);
  } else if (args[0].kind == Value::Kind::String) {
    const engine::mods::AddedRow* r = OwnRow(mod, "flag_data", args[0].text);
    int64_t named = 0;
    if (r != nullptr) {
      id = r->id;
    } else if (sNames.Find("flag", args[0].text, named)) {
      id = static_cast<uint32_t>(named);
    } else {
      error = "flag(\"" + args[0].text + "\"): this mod has no story flag of that name, and the game's flag names do not have it";
      return Value();
    }
  } else {
    error = "flag(number or name)";
    return Value();
  }
  if (flag_data_number == nullptr || id == 0 || id > *flag_data_number) return Value::Int(0);
  return Value::Int(static_cast<int64_t>(GSflagGet(id)));
}

Value ApiSetFlag(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 2 || args[0].kind != Value::Kind::String || (args[1].kind != Value::Kind::Int && args[1].kind != Value::Kind::Bool)) {
    error = "set_flag(\"name\", value)";
    return Value();
  }
  const engine::mods::AddedRow* r = OwnRow(mod, "flag_data", args[0].text);
  if (r == nullptr) { error = "set_flag: this mod has no story flag called \"" + args[0].text + "\" (a script can only set its own mod's flags)"; return Value(); }
  const int64_t value = args[1].kind == Value::Kind::Bool ? (args[1].boolean ? 1 : 0) : args[1].integer;
  const uint32_t bits = r->bytes.empty() ? 1 : (r->bytes[0] & 0x3F);
  if (value < 0 || value >= (1ll << bits)) {
    error = "set_flag(\"" + args[0].text + "\"): the flag has " + std::to_string(bits) + " bit(s), the value must be 0 to " + std::to_string((1ll << bits) - 1);
    return Value();
  }
  if (flag_data_number == nullptr || r->id == 0 || r->id > *flag_data_number) { error = "set_flag: the game's flags are not ready"; return Value(); }
  GSflagSet(r->id, static_cast<uint32_t>(value));
  return Value::Int(value);
}

Value PokemonTable(void* p) {
    if (p == nullptr) return Value();
    const uint32_t species = pokemonBiosGetPokemonDataId(p) & 0xFFFF;
    if (species == 0) return Value();
    Value one = Value::Table();
    one.Set("species", static_cast<int64_t>(species));
    one.Set("level", static_cast<int64_t>(pokemonBiosGetLevel(p)));
    one.Set("hp", static_cast<int64_t>(pokemon_GetHp(p))).Set("max_hp", static_cast<int64_t>(pokemon_GetMaxHp(p)));
    Value types = Value::List();
    if (void* data = pokemonDataBiosGetPtr(static_cast<uint16_t>(species))) {
      types.Add(Value::Int(static_cast<int64_t>(pokemonDataBiosGetZokuseiDataId(data, 0) & 0xFF)));
      types.Add(Value::Int(static_cast<int64_t>(pokemonDataBiosGetZokuseiDataId(data, 1) & 0xFF)));
    }
    one.Set("types", types);
    xd::scriptstore::Describe(p, one);
    const xd::save::Pokemon rec = xd::save::ParsePokemon(static_cast<const uint8_t*>(p), xd::save::ByteOrder::PC);
    one.Set("item", static_cast<int64_t>(rec.heldItem)).Set("nature", static_cast<int64_t>(rec.Nature()));
    one.Set("ability", rec.SecondAbility() ? 1 : 0).Set("friendship", static_cast<int64_t>(rec.friendship));
    one.Set("shadow", rec.shadowId != 0 ? 1 : 0).Set("egg", rec.IsEgg() ? 1 : 0);
    Value moves = Value::List(), pps = Value::List(), ivs = Value::List(), evs = Value::List();
    for (const auto& m : rec.moves) {
      if (m.id != 0) { moves.Add(Value::Int(static_cast<int64_t>(m.id))); pps.Add(Value::Int(static_cast<int64_t>(m.pp))); }
    }
    for (int i = 0; i < 6; i++) {
      ivs.Add(Value::Int(static_cast<int64_t>(rec.ivs[static_cast<size_t>(i)])));
      evs.Add(Value::Int(static_cast<int64_t>(rec.evs[static_cast<size_t>(i)])));
    }
    one.Set("moves", moves).Set("pp", pps).Set("ivs", ivs).Set("evs", evs);
    return one;
}

Value ApiParty(const std::string&, const std::vector<Value>&, std::string&) {
  Value list = Value::List();
  for (int slot = 0; slot < 6; slot++) {
    Value one = PokemonTable(reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(slot))));
    if (one.kind != Value::Kind::Table) continue;
    one.Set("slot", slot + 1);
    list.Add(std::move(one));
  }
  return list;
}

Value ApiPcPokemon(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 2 || args[0].kind != Value::Kind::Int || args[1].kind != Value::Kind::Int) { error = "pc_pokemon(box, place): box 0 = the party (place 1-6), box 1 and up = the PC boxes (place 1-30)"; return Value(); }
  const int box = static_cast<int>(args[0].integer), place = static_cast<int>(args[1].integer) - 1;
  void* rec = nullptr;
  if (box == 0) rec = place >= 0 && place < 6 ? reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(place))) : nullptr;
  else if (box >= 1 && box <= pcboxCount() && place >= 0 && place < 30) rec = PCBOX::getPointer()->getPokemon(static_cast<signed char>(box - 1), static_cast<signed char>(place));
  Value one = PokemonTable(rec);
  if (one.kind == Value::Kind::Table) one.Set("box", box).Set("place", place + 1);
  return one;
}

bool HeroPosition(float xyz[3]) {
  if (peopleGet(0, 0x64) == nullptr) return false;
  PortGSvec p{0, 0, 0};
  peopleGetPos(0, 0x64, &p);
  xyz[0] = p.x, xyz[1] = p.y, xyz[2] = p.z;
  return true;
}

Value ApiPosition(const std::string&, const std::vector<Value>&, std::string&) {
  Value v = Value::Table();
  float xyz[3] = {0, 0, 0};
  const bool known = HeroPosition(xyz);
  v.Set("floor", static_cast<int64_t>(GSfloorGetCurrent()));
  v.Set("x", static_cast<int64_t>(xyz[0])).Set("y", static_cast<int64_t>(xyz[1])).Set("z", static_cast<int64_t>(xyz[2]));
  v.Set("known", known ? 1 : 0);
  return v;
}

int ZoneInside(const std::string& name) {
  float p[3];
  if (!HeroPosition(p)) return 0;
  const uint32_t floor = static_cast<uint32_t>(GSfloorGetCurrent());
  for (const engine::mods::AddedRow& r : xd::added::Rows()) {
    if (r.table != "floor_zone" || r.id != floor || (r.bytes.size() != 16 && r.bytes.size() != 36)) continue;
    const size_t dot = r.key.find('.');
    if (dot == std::string::npos || r.key.compare(dot + 1, std::string::npos, name) != 0) continue;
    const auto be = [&](size_t at) {
      uint32_t bits = static_cast<uint32_t>(r.bytes[at]) << 24 | static_cast<uint32_t>(r.bytes[at + 1]) << 16 | static_cast<uint32_t>(r.bytes[at + 2]) << 8 | r.bytes[at + 3];
      float f;
      std::memcpy(&f, &bits, 4);
      return f;
    };
    const float dx = p[0] - be(0), dy = p[1] - be(4), dz = p[2] - be(8), rad = be(12);
    const int inside = dx * dx + dy * dy + dz * dz <= rad * rad ? 1 : 0;
    static std::map<std::string, int> last;
    int& was = last.emplace(r.key, -1).first->second;
    if (was != inside) {
      was = inside;
      std::fprintf(stderr, "[script] zone %s: the hero is %s (%.0f %.0f %.0f)\n", r.key.c_str(), inside ? "inside" : "outside", p[0], p[1], p[2]);
    }
    return inside;
  }
  return 0;
}

Value ApiInZone(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::String) { error = "in_zone(\"name\")"; return Value(); }
  return Value::Int(ZoneInside(args[0].text));
}

extern "C" uint8_t floorExecScriptIntegerThread(int func, int32_t a, int32_t b, int32_t c, int32_t d);
extern "C" bool floorIsRunningThread(int32_t handle);
void ZoneWatchStep() {
  float p[3];
  const uint32_t floor = static_cast<uint32_t>(GSfloorGetCurrent());
  static std::map<std::string, std::pair<uint32_t, int>> seen;
  static int32_t running = 0;
  static uint32_t lastStart = 0;
  const uint32_t frameNow = static_cast<uint32_t>(pokecoloFrameCounter);
  if (lastStart != 0 && frameNow - lastStart < 150) return;
  if (running != 0 && floorIsRunningThread(running)) return;
  running = 0;
  if (!HeroPosition(p)) return;
  static float prev[3];
  static uint32_t prevFloor = 0;
  static bool havePrev = false;
  const float now[3] = {p[0], p[1], p[2]};
  struct Remember { float* to; const float* from; uint32_t* floorTo; uint32_t floorNow; bool* flag; ~Remember() { to[0] = from[0], to[1] = from[1], to[2] = from[2]; *floorTo = floorNow; *flag = true; } } remember{prev, now, &prevFloor, floor, &havePrev};
  for (const engine::mods::AddedRow& r : xd::added::Rows()) {
    if (r.table != "floor_zone" || r.id != floor || r.bytes.size() != 36) continue;
    const auto be = [&](size_t at) { return static_cast<uint32_t>(r.bytes[at]) << 24 | static_cast<uint32_t>(r.bytes[at + 1]) << 16 | static_cast<uint32_t>(r.bytes[at + 2]) << 8 | r.bytes[at + 3]; };
    const auto bf = [&](size_t at) { const uint32_t bits = be(at); float f; std::memcpy(&f, &bits, 4); return f; };
    const float dx = p[0] - bf(0), dy = p[1] - bf(4), dz = p[2] - bf(8), rad = bf(12);
    int inside = dx * dx + dy * dy + dz * dz <= rad * rad ? 1 : 0;
    auto it = seen.find(r.key);
    if (it == seen.end() || it->second.first != floor || !havePrev || prevFloor != floor) {
      seen[r.key] = {floor, inside};
      continue;
    }
    const int was = it->second.second;
    it->second.second = inside;
    bool crossed = false;
    if (inside == 0 && was == 0) {
      const float sx = p[0] - prev[0], sz = p[2] - prev[2], len2 = sx * sx + sz * sz;
      float t = len2 > 0 ? ((bf(0) - prev[0]) * sx + (bf(8) - prev[2]) * sz) / len2 : 0;
      t = t < 0 ? 0 : t > 1 ? 1 : t;
      const float cx = prev[0] + t * sx - bf(0), cz = prev[2] + t * sz - bf(8), cy = p[1] - bf(4);
      crossed = cx * cx + cz * cz + cy * cy <= rad * rad;
    }
    if ((inside == 1 && was == 0) || crossed) {
      std::fprintf(stderr, "[script] zone %s: the hero walked in (%.0f %.0f %.0f): starting its story function\n", r.key.c_str(), p[0], p[1], p[2]);
      lastStart = frameNow;
      running = static_cast<int32_t>(floorExecScriptIntegerThread(static_cast<int>(be(16)), static_cast<int32_t>(be(20)), static_cast<int32_t>(be(24)), static_cast<int32_t>(be(28)), static_cast<int32_t>(be(32))));
      return;
    }
  }
}

Value ApiRoom(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::String) { error = "room(\"name\")"; return Value(); }
  const engine::mods::AddedRow* r = OwnRow(mod, "floordata", args[0].text);
  return r != nullptr ? Value::Int(r->id) : Value();
}

std::vector<engine::mods::Manifest> sActiveManifests;
Value ApiModChoice(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::String) { error = "mod_choice(\"id\"): the id of one of your mod.json choices"; return Value(); }
  auto lower = [](std::string t) { for (char& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return t; };
  for (const engine::mods::Manifest& m : sActiveManifests) {
    if (lower(m.id) != lower(mod)) continue;
    for (const engine::mods::ChoiceDef& c : m.choices)
      if (c.id == args[0].text) return Value::Text(engine::mods::ChoiceValue(m, c));
  }
  return Value();
}

Value ApiGiveItem(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 2 || args[0].kind != Value::Kind::Int || args[1].kind != Value::Kind::Int) { error = "give_item(item, count): two whole numbers (ITEM.POTION, 2)"; return Value(); }
  Value out = Value::Table();
  const int64_t item = args[0].integer, count = args[1].integer;
  if (count < 1 || count > 999 || item < 1 || item > 0xFFFF) {
    std::fprintf(stderr, "[script %s] give_item(%lld, %lld) refused: the count must be 1 to 999 and the item a real number\n", mod.c_str(), static_cast<long long>(item), static_cast<long long>(count));
    out.Set("status", Value::Text("refused")).Set("given", 0).Set("left", count > 0 ? count : 0);
    return out;
  }
  const int32_t left = heroItemAddItemDataId(nullptr, static_cast<uint32_t>(item), static_cast<uint32_t>(count), -1);
  if (left < 0) {
    out.Set("status", Value::Text("no_such_item")).Set("given", 0).Set("left", count);
  } else {
    out.Set("status", Value::Text(left == 0 ? "ok" : "bag_full")).Set("given", count - left).Set("left", static_cast<int64_t>(left));
  }
  std::fprintf(stderr, "[script %s] give_item(%lld, %lld): %s, %lld left over\n", mod.c_str(), static_cast<long long>(item), static_cast<long long>(count),
               left < 0 ? "no such item" : (left == 0 ? "all given" : "bag full"), static_cast<long long>(left < 0 ? count : left));
  return out;
}

Value ApiHaveItem(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "have_item(item): one whole number (ITEM.POTION)"; return Value(); }
  if (args[0].integer < 1 || args[0].integer > 0xFFFF) return Value::Int(0);
  return Value::Int(static_cast<int64_t>(heroItemCheckHaveItemDataId(nullptr, static_cast<uint32_t>(args[0].integer))));
}

bool MakeShiny(void* p) {
  const uint32_t rnd = pokemon_GetRnd(p), tr = pokemon_GetCatchTrainerRnd(p);
  const uint32_t tsv = (tr >> 16) ^ (tr & 0xFFFF), nature = rnd % 25, low = rnd & 0xFF;
  for (uint32_t hb = 0; hb < 256; hb++) {
    for (uint32_t k = 0; k < 8; k++) {
      const uint32_t L = (hb << 8) | low, H = (tsv ^ L ^ k) & 0xFFFF, pid = (H << 16) | L;
      if (pid % 25 != nature) continue;
      pokemonBiosSetRnd(p, pid);
      return true;
    }
  }
  return false;
}
bool IsShiny(void* p) {
  const uint32_t a = pokemon_GetRnd(p), b = pokemon_GetCatchTrainerRnd(p);
  return ((a >> 16) ^ (a & 0xFFFF) ^ (b >> 16) ^ (b & 0xFFFF)) < 8;
}
void* FindGift(int32_t r, int32_t species) {
  if (r >= 0) return reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(r)));
  if (r != -1) return nullptr;
  const uint32_t floor = static_cast<uint32_t>(GSfloorGetCurrent()) & 0xFFFF;
  for (int b = xd::pcboxes::Count() - 1; b >= 0; b--) {
    uint8_t* box = static_cast<uint8_t*>(pcboxGetPokemonBoxName(nullptr, static_cast<int8_t>(b)));
    if (box == nullptr) continue;
    for (int i = 29; i >= 0; i--) {
      uint8_t* rec = box + 20 + static_cast<size_t>(i) * 0xC4;
      if (pokemonBiosGetPokemonDataId(rec) == static_cast<uint32_t>(species) && pokemonBiosGetCatchFloorId(rec) == floor && !IsShiny(rec)) return rec;
    }
  }
  return nullptr;
}

Value ApiGivePokemon(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() < 2 || args.size() > 8) { error = "give_pokemon(species, level [, move1, move2, move3, move4 [, party_only [, shiny]]])"; return Value(); }
  int32_t v[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  for (size_t i = 0; i < args.size(); i++) {
    if (args[i].kind == Value::Kind::Int) v[i] = static_cast<int32_t>(args[i].integer);
    else if (args[i].kind == Value::Kind::Bool && i >= 6) v[i] = args[i].boolean ? 1 : 0;
    else if (args[i].kind != Value::Kind::Nil) { error = "give_pokemon: whole numbers (SPECIES.EEVEE, 10, MOVE.TACKLE, ...), true / false last"; return Value(); }
  }
  const int32_t r = PortXD_GiftPokemon(v[0], v[1], v[2], v[3], v[4], v[5], v[6]);
  bool shiny = false;
  if (v[7] != 0 && (r >= 0 || r == -1)) {
    void* p = FindGift(r, v[0]);
    shiny = p != nullptr && MakeShiny(p) && IsShiny(p);
  }
  Value out = Value::Table();
  out.Set("status", Value::Text(r >= 0 ? "party" : r == -1 ? "pc" : r == -2 ? "no_room" : "bad")).Set("slot", static_cast<int64_t>(r >= 0 ? r + 1 : 0));
  if (v[7] != 0) out.Set("shiny", Value::Bool(shiny));
  std::fprintf(stderr, "[script %s] give_pokemon(%d, %d%s): %s%s\n", mod.c_str(), v[0], v[1], v[7] ? ", shiny" : "",
               r >= 0 ? "party" : r == -1 ? "party full, sent to the PC box" : r == -2 ? "no room (party and PC full)" : "bad species or level",
               v[7] == 0 ? "" : shiny ? " (shiny)" : " (NOT made shiny: the gift was not found)");
  return out;
}

Value ApiSpeciesInfo(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "species_info(species): one whole number (SPECIES.EEVEE)"; return Value(); }
  if (pokemon_data_number == nullptr || args[0].integer < 1 || args[0].integer >= static_cast<int64_t>(*pokemon_data_number)) return Value();
  const uint16_t n = static_cast<uint16_t>(args[0].integer);
  Value v = Value::Table();
  v.Set("hp", static_cast<int64_t>(pokemonDB_GetBasisMaxHp(n))).Set("attack", static_cast<int64_t>(pokemonDB_GetBasisPhyAtk(n)));
  v.Set("defense", static_cast<int64_t>(pokemonDB_GetBasisPhyDef(n))).Set("sp_attack", static_cast<int64_t>(pokemonDB_GetBasisSpeAtk(n)));
  v.Set("sp_defense", static_cast<int64_t>(pokemonDB_GetBasisSpeDef(n))).Set("speed", static_cast<int64_t>(pokemonDB_GetBasisNimbleness(n)));
  v.Set("base_exp", static_cast<int64_t>(pokemonDB_GetGiveExp(n)));
  Value types = Value::List(), abilities = Value::List();
  for (uint16_t i = 0; i < 2; i++) {
    types.Add(Value::Int(static_cast<int64_t>(pokemonDB_GetZokuseiDataId(n, i) & 0xFF)));
    abilities.Add(Value::Int(static_cast<int64_t>(pokemonDB_GetTokuseiDataId(n, i) & 0xFF)));
  }
  v.Set("types", types).Set("abilities", abilities);
  Value eggs = Value::List();
  if (void* data = pokemonDataBiosGetPtr(n)) {
    for (uint16_t i = 0; i < 8; i++) {
      const uint16_t m = pokemonDataBiosGetKowaza(data, i);
      if (m != 0) eggs.Add(Value::Int(static_cast<int64_t>(m)));
    }
  }
  v.Set("egg_moves", eggs);
  if (void* data = pokemonDataBiosGetPtr(n)) {
    v.Set("dex", static_cast<int64_t>(pokemonDataBiosGetNumPokemon(data))).Set("regional_dex", static_cast<int64_t>(pokemonDataBiosGetNumZukan(data)));
  }
  if (const engine::pokedex::Species* dex = xd::pokedex::Find(n)) {
    v.Set("national", static_cast<int64_t>(dex->national)).Set("gen", static_cast<int64_t>(dex->gen));
    if (dex->formOf != 0) v.Set("form_of", static_cast<int64_t>(dex->formOf));
  }
  if (const auto* d = static_cast<const uint8_t*>(pokemonDataBiosGetPtr(n))) {
    v.Set("catch_rate", static_cast<int64_t>(d[1]));
    uint16_t height, weight;
    std::memcpy(&height, d + 0x08, 2), std::memcpy(&weight, d + 0x0A, 2);
    v.Set("height", static_cast<int64_t>(height)).Set("weight", static_cast<int64_t>(weight));
    Value evo = Value::List();
    for (int i = 0; i < 5; i++) {
      const uint8_t* s = d + 0xA6 + 6 * i;
      uint16_t value, into;
      std::memcpy(&value, s + 2, 2), std::memcpy(&into, s + 4, 2);
      if (s[0] == 0 || into == 0) continue;
      Value e = Value::Table();
      e.Set("kind", static_cast<int64_t>(s[0])).Set("value", static_cast<int64_t>(value)).Set("species", static_cast<int64_t>(into));
      evo.Add(e);
    }
    v.Set("evolutions", evo);
  }
  return v;
}

Value ApiLearnset(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "learnset(species): one whole number (SPECIES.EEVEE)"; return Value(); }
  if (pokemon_data_number == nullptr || args[0].integer < 1 || args[0].integer >= static_cast<int64_t>(*pokemon_data_number)) return Value();
  Value out = Value::Table(), levels = Value::List(), machines = Value::List(), eggs = Value::List();
  if (void* data = pokemonDataBiosGetPtr(static_cast<uint16_t>(args[0].integer))) {
    for (uint16_t i = 0; i < 20; i++) {
      const uint16_t m = pokemonDataBiosGetGetWazaDataId(data, i);
      if (m == 0) continue;
      Value e = Value::Table();
      e.Set("move", static_cast<int64_t>(m)).Set("level", static_cast<int64_t>(pokemonDataBiosGetGetWazaLevel(data, i)));
      levels.Add(std::move(e));
    }
    for (uint16_t i = 0; i < 50; i++) {
      if (!pokemonDataBiosGetWazaMcn(data, i)) continue;
      const uint32_t m = itemDataBiosGetWazaIDByWazaMachineNo(i);
      if (m != 0) machines.Add(Value::Int(static_cast<int64_t>(m)));
    }
    for (uint16_t i = 0; i < 8; i++) {
      const uint16_t m = pokemonDataBiosGetKowaza(data, i);
      if (m != 0) eggs.Add(Value::Int(static_cast<int64_t>(m)));
    }
  }
  out.Set("level", levels).Set("machines", machines).Set("egg", eggs);
  return out;
}

int32_t MailOfMod(const std::string& mod, const std::string& name) {
  xd::mail::Frame();
  return xd::mail::NumberOf(mod, name);
}

Value ApiSendMail(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.empty() || args.size() > 2 || args[0].kind != Value::Kind::String) { error = "send_mail(name [, notice]): the name of a mail your mod adds (data file \"mails\")"; return Value(); }
  const int32_t id = MailOfMod(mod, args[0].text);
  if (id < 0) {
    std::fprintf(stderr, "[script %s] send_mail(\"%s\"): the mod adds no mail of that name (data file \"add\": { \"mails\": ... })\n", mod.c_str(), args[0].text.c_str());
    return Value::Bool(false);
  }
  if (mailGetReceiveNumber(id) >= 0) return Value::Bool(false);
  if (mailGetNbMailInMailbox() >= 32) {
    std::fprintf(stderr, "[script %s] send_mail(\"%s\"): the P*DA's mailbox is full (32 mails); not sent\n", mod.c_str(), args[0].text.c_str());
    return Value::Bool(false);
  }
  mailMainSendByScrpt(id);
  const bool in = mailGetReceiveNumber(id) >= 0;
  std::fprintf(stderr, "[script %s] send_mail(\"%s\"): mail %d %s\n", mod.c_str(), args[0].text.c_str(), id, in ? "sent to the P*DA" : "NOT taken by the mailbox");
  const bool notice = args.size() < 2 || args[1].kind != Value::Kind::Bool || args[1].boolean;
  if (in && notice) {
    if (xd::scriptext::InStoryThread()) {
      menuScriptReciveMail();
    } else {
      xd::realwin::Queue("new mail notice", [] { return xd::realwin::FieldCalm(); }, [] {
        xd::realwin::HoldHero(true);
        menuScriptReciveMail();
        xd::realwin::HoldHero(false);
      });
    }
  }
  return Value::Bool(in);
}

Value ApiMailReceived(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::String) { error = "mail_received(name): the name of a mail your mod adds"; return Value(); }
  const int32_t id = MailOfMod(mod, args[0].text);
  return Value::Bool(id >= 0 && mailGetReceiveNumber(id) >= 0);
}

Value ApiMoveInfo(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "move_info(move): one whole number (MOVE.TACKLE)"; return Value(); }
  if (waza_data_number == nullptr || args[0].integer < 1 || args[0].integer >= static_cast<int64_t>(*waza_data_number)) return Value();
  const uint16_t n = static_cast<uint16_t>(args[0].integer);
  Value v = Value::Table();
  v.Set("power", static_cast<int64_t>(wazaDB_GetIryoku(n))).Set("type", static_cast<int64_t>(wazaDB_GetZokuseiDataId(n) & 0xFF));
  v.Set("pp", static_cast<int64_t>(wazaDB_GetPp(n))).Set("priority", static_cast<int64_t>(wazaDB_GetPri(n)));
  v.Set("accuracy", static_cast<int64_t>(wazaDB_GetAvg(n))).Set("range", static_cast<int64_t>(wazaDB_GetRangeId(n)));
  v.Set("description", Value::Text(xd::pokedex::MoveDescriptionOf(n)));
  v.Set("category", Value::Text(wazaDB_GetIryoku(n) <= 0 ? "status" : PortXD_MoveCategory(n) == 2 ? "special" : "physical"));
  return v;
}

Value ApiSpeciesMoves(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "species_moves(species): one whole number (SPECIES.EEVEE)"; return Value(); }
  if (pokemon_data_number == nullptr || args[0].integer < 1 || args[0].integer >= static_cast<int64_t>(*pokemon_data_number)) return Value();
  const engine::pokedex::Species* dex = xd::pokedex::Find(static_cast<uint16_t>(args[0].integer));
  if (dex == nullptr) return Value();
  Value list = Value::List();
  for (const engine::pokedex::LearnedMove& m : dex->moves) {
    Value e = Value::Table();
    e.Set("move", static_cast<int64_t>(m.move));
    e.Set("how", Value::Text(m.source == engine::pokedex::MoveSource::Level ? "level" : m.source == engine::pokedex::MoveSource::Machine ? "machine" : "tutor"));
    if (m.source == engine::pokedex::MoveSource::Level) e.Set("level", static_cast<int64_t>(m.level));
    list.Add(e);
  }
  return list;
}

Value ApiGiveShadow(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.empty() || args.size() > 2 || args[0].kind != Value::Kind::Int || (args.size() == 2 && args[1].kind != Value::Kind::Int)) {
    error = "give_shadow_pokemon(shadow [, level]): whole numbers";
    return Value();
  }
  const int32_t r = PortXD_GiftShadow(static_cast<int32_t>(args[0].integer), args.size() == 2 ? static_cast<int32_t>(args[1].integer) : 0);
  Value out = Value::Table();
  out.Set("status", Value::Text(r >= 0 ? "party" : r == -2 ? "no_room" : r == -4 ? "already_have" : "bad")).Set("slot", static_cast<int64_t>(r >= 0 ? r + 1 : 0));
  std::fprintf(stderr, "[script %s] give_shadow_pokemon(%lld): %s\n", mod.c_str(), static_cast<long long>(args[0].integer),
               r >= 0 ? "party" : r == -2 ? "no room in the party" : r == -4 ? "the player already has this Shadow" : "no such Shadow row or level");
  return out;
}

Value ApiShadowSpecies(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "shadow_species(shadow): one whole number"; return Value(); }
  const int32_t s = PortXD_ShadowSpecies(static_cast<int32_t>(args[0].integer));
  return s > 0 ? Value::Int(s) : Value();
}

Value ApiWildBattle(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 3 || args[0].kind != Value::Kind::Int || args[1].kind != Value::Kind::Int || args[2].kind != Value::Kind::Int) {
    error = "wild_battle(spot, species, level): three whole numbers (spot 1, 2 or 3; SPECIES.EEVEE; 5)";
    return Value();
  }
  const uint32_t row = PortXD_WildRowOfSpot(static_cast<int32_t>(args[0].integer));
  if (row == 0 || !PortXD_WildArm(static_cast<int32_t>(args[1].integer), static_cast<int32_t>(args[2].integer))) {
    std::fprintf(stderr, "[script %s] wild_battle(%lld, %lld, %lld): not started (spot 1 to 3, a real species, level 1 to 100)\n", mod.c_str(), static_cast<long long>(args[0].integer),
                 static_cast<long long>(args[1].integer), static_cast<long long>(args[2].integer));
    return Value::Bool(false);
  }
  sPendingBattle = row;
  std::fprintf(stderr, "[script %s] wild_battle(%lld, %lld, %lld): queued as battle row %u\n", mod.c_str(), static_cast<long long>(args[0].integer), static_cast<long long>(args[1].integer),
               static_cast<long long>(args[2].integer), row);
  return Value::Bool(true);
}

static const Value* Field(const Value& table, const char* name) {
  if (table.kind != Value::Kind::Table) return nullptr;
  for (size_t i = 0; i < table.fieldNames.size(); i++) {
    if (table.fieldNames[i] == name) return &table.fieldValues[i];
  }
  return nullptr;
}
static bool ReadSix(const Value* v, uint8_t* out, int64_t lo, int64_t hi, const char* what, std::string& why) {
  if (v == nullptr || v->kind == Value::Kind::Nil) return true;
  if (v->kind == Value::Kind::Int) {
    if (v->integer < lo || v->integer > hi) { why = std::string(what) + " must be " + std::to_string(lo) + " to " + std::to_string(hi); return false; }
    for (int i = 0; i < 6; i++) out[i] = static_cast<uint8_t>(v->integer);
    return true;
  }
  if (v->kind != Value::Kind::List || v->fieldValues.size() != 6) { why = std::string(what) + " must be one number or a list of 6 (HP, Atk, Def, SpA, SpD, Spe)"; return false; }
  for (int i = 0; i < 6; i++) {
    const Value& e = v->fieldValues[i];
    if (e.kind != Value::Kind::Int || e.integer < lo || e.integer > hi) { why = std::string(what) + " entries are whole numbers " + std::to_string(lo) + " to " + std::to_string(hi); return false; }
    out[i] = static_cast<uint8_t>(e.integer);
  }
  return true;
}
static bool ReadTeam(const Value& list, xd::teams::Team& team, std::string& why) {
  if (list.kind != Value::Kind::List || list.fieldValues.empty()) { why = "the team must be a list of members: {{species = SPECIES.EEVEE, level = 50, moves = {MOVE.TACKLE}}, ...}"; return false; }
  for (const Value& m : list.fieldValues) {
    if (m.kind != Value::Kind::Table) { why = "every member of the team is a table: {species = ..., level = ..., moves = {...}}"; return false; }
    static const char* const kKnown[] = {"species", "level", "item", "moves", "nature", "ability", "friendship", "ivs", "evs", "shadow", "shiny", "catch_rate"};
    for (const std::string& k : m.fieldNames) {
      if (std::find_if(std::begin(kKnown), std::end(kKnown), [&](const char* n) { return k == n; }) == std::end(kKnown)) {
        why = "a member has a field called \"" + k + "\" that the game does not know (species, level, item, moves, nature, ability, friendship, ivs, evs, shadow, shiny, catch_rate)";
        return false;
      }
    }
    xd::teams::Member out;
    const auto whole = [&](const char* name, int64_t lo, int64_t hi, int64_t& dest, bool required) {
      const Value* v = Field(m, name);
      if (v == nullptr || v->kind == Value::Kind::Nil) { if (required) why = std::string(name) + " is needed"; return !required; }
      if (v->kind != Value::Kind::Int || v->integer < lo || v->integer > hi) { why = std::string(name) + " must be a whole number " + std::to_string(lo) + " to " + std::to_string(hi); return false; }
      dest = v->integer;
      return true;
    };
    int64_t species = 0, level = 50, item = 0, nature = 0, ability = 0, friendship = 0, shadow = 0, catchRate = 0;
    if (!whole("species", 1, 0xFFFF, species, true) || !whole("level", 1, 100, level, false) || !whole("item", 0, 0xFFFF, item, false) || !whole("nature", 0, 24, nature, false) ||
        !whole("ability", 0, 1, ability, false) || !whole("friendship", 0, 255, friendship, false) || !whole("shadow", 0, 0xFFFF, shadow, false) ||
        !whole("catch_rate", 0, 255, catchRate, false)) return false;
    if (catchRate != 0 && shadow == 0) { why = "catch_rate is for a Shadow member (shadow = <row>) only"; return false; }
    out.catchRate = static_cast<uint8_t>(catchRate);
    out.shadow = static_cast<uint16_t>(shadow);
    out.species = static_cast<uint16_t>(species), out.level = static_cast<uint8_t>(level), out.item = static_cast<uint16_t>(item), out.nature = static_cast<uint8_t>(nature);
    out.ability = static_cast<uint8_t>(ability), out.friendship = static_cast<uint8_t>(friendship);
    if (const Value* mv = Field(m, "moves"); mv != nullptr && mv->kind != Value::Kind::Nil) {
      if (mv->kind != Value::Kind::List || mv->fieldValues.empty() || mv->fieldValues.size() > 4) { why = "moves is a list of 1 to 4 moves"; return false; }
      for (size_t i = 0; i < mv->fieldValues.size(); i++) {
        if (mv->fieldValues[i].kind != Value::Kind::Int || mv->fieldValues[i].integer < 0 || mv->fieldValues[i].integer > 0xFFFF) { why = "moves entries are move numbers (MOVE.TACKLE)"; return false; }
        out.moves[i] = static_cast<uint16_t>(mv->fieldValues[i].integer);
      }
    }
    if (!ReadSix(Field(m, "ivs"), out.iv, 0, 31, "ivs", why) || !ReadSix(Field(m, "evs"), out.ev, 0, 255, "evs", why)) return false;
    if (const Value* sh = Field(m, "shiny"); sh != nullptr && sh->kind != Value::Kind::Nil) {
      if (sh->kind != Value::Kind::Bool) { why = "shiny is true or false"; return false; }
      out.shiny = sh->boolean;
    }
    team.members.push_back(out);
  }
  return true;
}

Value ApiSetTrainerTeam(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() < 2 || args.size() > 3 || args[0].kind != Value::Kind::Int) { error = "set_trainer_team(slot, members [, options]): slot 1 to 3, a list of members"; return Value(); }
  xd::teams::Team team;
  std::string why;
  if (!ReadTeam(args[1], team, why)) { error = "set_trainer_team: " + why; return Value(); }
  if (args.size() == 3) {
    if (const Value* items = Field(args[2], "ai_items"); items != nullptr) {
      if (items->kind != Value::Kind::List || items->fieldValues.size() > 4) { error = "set_trainer_team: ai_items is a list of up to 4 items"; return Value(); }
      team.hasAiItems = true;
      for (size_t i = 0; i < items->fieldValues.size(); i++) {
        if (items->fieldValues[i].kind != Value::Kind::Int || items->fieldValues[i].integer < 0 || items->fieldValues[i].integer > 0xFFFF) { error = "set_trainer_team: ai_items entries are item numbers"; return Value(); }
        team.aiItems[i] = static_cast<uint16_t>(items->fieldValues[i].integer);
      }
    }
  }
  why = xd::teams::SetFoeTeam(static_cast<int>(args[0].integer), team);
  if (!why.empty()) std::fprintf(stderr, "[script %s] set_trainer_team(%lld): refused: %s\n", mod.c_str(), static_cast<long long>(args[0].integer), why.c_str());
  else std::fprintf(stderr, "[script %s] set_trainer_team(%lld): armed, %zu member(s)\n", mod.c_str(), static_cast<long long>(args[0].integer), team.members.size());
  return Value::Bool(why.empty());
}

Value ApiLendTeam(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1) { error = "lend_team(members): a list of members"; return Value(); }
  xd::teams::Team team;
  std::string why;
  if (!ReadTeam(args[0], team, why)) { error = "lend_team: " + why; return Value(); }
  why = xd::teams::LendTeam(team);
  if (!why.empty()) std::fprintf(stderr, "[script %s] lend_team: refused: %s\n", mod.c_str(), why.c_str());
  else std::fprintf(stderr, "[script %s] lend_team: armed, %zu member(s)\n", mod.c_str(), team.members.size());
  return Value::Bool(why.empty());
}

Value ApiEditFoeMember(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  const char* usage = "edit_foe_member{member = 2, species = SPECIES.LUDICOLO, moves = {MOVE.WATER_GUN}, was = 27}";
  if (args.size() != 1 || args[0].kind != Value::Kind::Table) { error = usage; return Value(); }
  xd::teams::FoeEdit e;
  const auto whole = [&](const char* name, int64_t lo, int64_t hi, int64_t& dest, bool required) {
    const Value* v = Field(args[0], name);
    if (v == nullptr || v->kind == Value::Kind::Nil) return !required;
    if (v->kind != Value::Kind::Int || v->integer < lo || v->integer > hi) return false;
    dest = v->integer;
    return true;
  };
  int64_t member = 0, species = 0, was = 0;
  if (!whole("member", 1, 6, member, true) || !whole("species", 1, 0xFFFF, species, true) || !whole("was", 0, 0xFFFF, was, false)) { error = usage; return Value(); }
  e.member = static_cast<int>(member), e.species = static_cast<uint16_t>(species), e.was = static_cast<uint16_t>(was);
  const Value* mv = Field(args[0], "moves");
  if (mv == nullptr || mv->kind != Value::Kind::List || mv->fieldValues.empty() || mv->fieldValues.size() > 4) { error = usage; return Value(); }
  for (size_t i = 0; i < mv->fieldValues.size(); i++) {
    if (mv->fieldValues[i].kind != Value::Kind::Int || mv->fieldValues[i].integer < 0 || mv->fieldValues[i].integer > 0xFFFF) { error = "edit_foe_member: moves are move numbers"; return Value(); }
    e.moves[i] = static_cast<uint16_t>(mv->fieldValues[i].integer);
  }
  const std::string why = xd::teams::StageFoeEdit(e);
  if (!why.empty()) std::fprintf(stderr, "[script %s] edit_foe_member: refused: %s\n", mod.c_str(), why.c_str());
  return Value::Bool(why.empty());
}

void ReportFailures();
Value ApiModelLooks(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  const char* usage = "model_looks{level = \"story function\", people = {{group, person, need}}, trainers = {{trainer, need, first battle, last battle}}}";
  if (args.size() != 1 || args[0].kind != Value::Kind::Table) { error = usage; return Value(); }
  xd::modlooks::Set set;
  set.mod = mod;
  const Value* level = Field(args[0], "level");
  if (level == nullptr || level->kind != Value::Kind::String) { error = usage; return Value(); }
  set.levelFn = level->text;
  const auto whole = [](const Value& v, int64_t lo, int64_t hi, int64_t& out) { out = v.integer; return v.kind == Value::Kind::Int && v.integer >= lo && v.integer <= hi; };
  if (const Value* people = Field(args[0], "people"); people != nullptr && people->kind == Value::Kind::List) {
    if (people->fieldValues.size() > 600) { error = "model_looks: at most 600 people"; return Value(); }
    for (const Value& e : people->fieldValues) {
      int64_t g = 0, p = 0, n = 0;
      if (e.kind != Value::Kind::List || e.fieldValues.size() != 3 || !whole(e.fieldValues[0], 0, 0xFFFFF, g) || !whole(e.fieldValues[1], 0, 0xFFFF, p) || !whole(e.fieldValues[2], 1, 1000, n)) { error = usage; return Value(); }
      xd::modlooks::Person q;
      q.group = static_cast<uint32_t>(g), q.person = static_cast<uint32_t>(p), q.need = static_cast<int>(n);
      set.people.push_back(q);
    }
  }
  if (const Value* trainers = Field(args[0], "trainers"); trainers != nullptr && trainers->kind == Value::Kind::List) {
    if (trainers->fieldValues.size() > 600) { error = "model_looks: at most 600 trainers"; return Value(); }
    for (const Value& e : trainers->fieldValues) {
      int64_t n = 0, a = 0, b = 0xFFFF, id = 0;
      if (e.kind != Value::Kind::List || e.fieldValues.size() < 2 || e.fieldValues.size() > 4 || !whole(e.fieldValues[1], 1, 1000, n)) { error = usage; return Value(); }
      if (e.fieldValues.size() > 2 && !whole(e.fieldValues[2], 0, 0xFFFF, a)) { error = usage; return Value(); }
      if (e.fieldValues.size() > 3 && !whole(e.fieldValues[3], 0, 0xFFFF, b)) { error = usage; return Value(); }
      xd::modlooks::Trainer t;
      if (e.fieldValues[0].kind == Value::Kind::String) t.named = e.fieldValues[0].text;
      else if (whole(e.fieldValues[0], 0, 0xFFFF, id)) t.trainer = static_cast<uint32_t>(id);
      else { error = usage; return Value(); }
      t.need = static_cast<int>(n), t.firstBattle = static_cast<uint32_t>(a), t.lastBattle = static_cast<uint32_t>(b);
      set.trainers.push_back(t);
    }
  }
  const std::string why = xd::modlooks::Register(set);
  if (!why.empty()) { error = "model_looks: " + why; return Value(); }
  std::fprintf(stderr, "[script %s] model_looks: %zu people, %zu trainers, level from %s\n", mod.c_str(), set.people.size(), set.trainers.size(), set.levelFn.c_str());
  return Value::Bool(true);
}

void FoeTeamHook(uint16_t battle, uint16_t trainer, int fightKind, int fixedAction, const std::vector<xd::teams::FoeMember>& members) {
  if (!sHost) return;
  Value e = Value::Table();
  e.Set("battle", static_cast<int64_t>(battle)).Set("trainer", static_cast<int64_t>(trainer)).Set("kind", static_cast<int64_t>(fightKind)).Set("fixed_action", static_cast<int64_t>(fixedAction));
  Value list = Value::List();
  for (const xd::teams::FoeMember& m : members) {
    Value one = Value::Table();
    one.Set("slot", static_cast<int64_t>(m.slot)).Set("row", static_cast<int64_t>(m.row)).Set("species", static_cast<int64_t>(m.species));
    one.Set("level", static_cast<int64_t>(m.level)).Set("shadow", Value::Bool(m.shadow));
    list.Add(one);
  }
  e.Set("members", list);
  sHost->CallInt(kHookFoeTeam, e, "ignored", 0);
  ReportFailures();
}

Value ApiRentalBox(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  const char* usage = "rental_box(members [, \"name\"]) or rental_box(false)";
  if (args.size() == 1 && args[0].kind == Value::Kind::Bool && !args[0].boolean) {
    xd::rentalbox::End("rental_box(false)");
    return Value::Bool(true);
  }
  if (args.empty() || args.size() > 2 || (args.size() == 2 && args[1].kind != Value::Kind::String)) { error = usage; return Value(); }
  xd::teams::Team team;
  std::string why;
  if (args[0].kind != Value::Kind::List || args[0].fieldValues.size() > 240) { error = std::string(usage) + ": a list of up to 240 members"; return Value(); }
  if (!ReadTeam(args[0], team, why)) { error = "rental_box: " + why; return Value(); }
  const std::string name = args.size() == 2 ? args[1].text.substr(0, 9) : std::string("RENTAL");
  if (!xd::rentalbox::Begin(team.members, name, why)) {
    std::fprintf(stderr, "[script %s] rental_box: refused: %s\n", mod.c_str(), why.c_str());
    return Value::Bool(false);
  }
  return Value::Bool(true);
}

Value ApiMoney(const std::string&, const std::vector<Value>&, std::string&) {
  return Value::Int(heroBiosGetPokedoru(reinterpret_cast<void*>(savedataGetStatus(0, 2))));
}
Value ApiPay(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "pay(amount): one whole number of money"; return Value(); }
  const int64_t n = args[0].integer;
  void* hero = reinterpret_cast<void*>(savedataGetStatus(0, 2));
  const int32_t have = heroBiosGetPokedoru(hero);
  if (n < 1 || n > 9999999 || have < n) {
    std::fprintf(stderr, "[script %s] pay(%lld): not paid (the player has %d)\n", mod.c_str(), static_cast<long long>(n), have);
    return Value::Bool(false);
  }
  heroBiosSetPokedoru(hero, have - static_cast<int32_t>(n));
  std::fprintf(stderr, "[script %s] pay(%lld): paid, %d left\n", mod.c_str(), static_cast<long long>(n), have - static_cast<int32_t>(n));
  return Value::Bool(true);
}

Value ApiSafariBattle(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  const char* use = "safari_battle{battle = \"name\" or 1-3, species = SPECIES.DODUO, level = 20, balls = 30}";
  if (args.size() != 1 || args[0].kind != Value::Kind::Table) { error = use; return Value(); }
  const Value& t = args[0];
  const Value* b = Field(t, "battle");
  const Value* sp = Field(t, "species");
  const Value* lv = Field(t, "level");
  const Value* balls = Field(t, "balls");
  if (b == nullptr || sp == nullptr || lv == nullptr || balls == nullptr || sp->kind != Value::Kind::Int || lv->kind != Value::Kind::Int || balls->kind != Value::Kind::Int) {
    error = use;
    return Value();
  }
  uint32_t row = 0;
  if (b->kind == Value::Kind::String) {
    const engine::mods::AddedRow* r = OwnRow(mod, "fight_encount_data", b->text);
    if (r == nullptr) { error = "safari_battle: this mod has no battle called \"" + b->text + "\""; return Value(); }
    row = r->id;
  } else if (b->kind == Value::Kind::Int) {
    row = PortXD_WildRowOfSpot(static_cast<int32_t>(b->integer));
  }
  if (row == 0 || balls->integer < 1 || balls->integer > 99 || !PortXD_WildArm(static_cast<int32_t>(sp->integer), static_cast<int32_t>(lv->integer))) {
    std::fprintf(stderr, "[script %s] safari_battle: not started (a wild battle row, a real species, level 1 to 100, 1 to 99 balls)\n", mod.c_str());
    return Value::Bool(false);
  }
  int catchPercent = 100;
  if (const Value* c = Field(t, "catch"); c != nullptr && c->kind == Value::Kind::Int) catchPercent = c->integer < 10 ? 10 : (c->integer > 400 ? 400 : static_cast<int>(c->integer));
  if (const Value* sh = Field(t, "shiny"); sh != nullptr && sh->kind != Value::Kind::Nil)
    PortXD_WildArmShiny((sh->kind == Value::Kind::Bool && sh->boolean) || (sh->kind == Value::Kind::Int && sh->integer != 0) ? 1 : 0);
  xd::safari::Arm(static_cast<int>(balls->integer), catchPercent);
  sPendingBattle = row;
  std::fprintf(stderr, "[script %s] safari_battle: species %lld level %lld, %lld balls, catch %d%%, battle row %u\n", mod.c_str(), static_cast<long long>(sp->integer),
               static_cast<long long>(lv->integer), static_cast<long long>(balls->integer), catchPercent, row);
  return Value::Bool(true);
}

Value ApiFieldPokemon(const std::string&, const std::vector<Value>& args, std::string& error) {
  const char* use = "field_pokemon{slot = 1, species = SPECIES.EEVEE, x = 0, z = 0 [, y = 0, angle = 90, moving = true, running = false, speed = 45, height = 16, shiny = false]}";
  if (args.size() != 1 || args[0].kind != Value::Kind::Table) { error = use; return Value(); }
  const Value& t = args[0];
  const auto num = [&](const char* name, int64_t dflt, bool& ok) -> int64_t {
    const Value* v = Field(t, name);
    if (v == nullptr || v->kind == Value::Kind::Nil) return dflt;
    if (v->kind != Value::Kind::Int) { ok = false; return dflt; }
    return v->integer;
  };
  bool ok = Field(t, "slot") != nullptr && Field(t, "species") != nullptr && Field(t, "x") != nullptr && Field(t, "z") != nullptr;
  const int64_t slot = num("slot", 0, ok), species = num("species", 0, ok), x = num("x", 0, ok), z = num("z", 0, ok);
  int64_t y = num("y", INT64_MIN, ok);
  const int64_t angle = num("angle", 0, ok), height = num("height", 0, ok);
  const auto flag = [&](const char* name) {
    const Value* v = Field(t, name);
    return v != nullptr && ((v->kind == Value::Kind::Bool && v->boolean) || (v->kind == Value::Kind::Int && v->integer != 0));
  };
  const bool moving = flag("moving"), running = flag("running"), shiny = flag("shiny");
  const float speed = static_cast<float>(num("speed", 0, ok)) / 100.f;
  if (!ok) { error = use; return Value(); }
  if (y == INT64_MIN) {
    float p[3] = {0, 0, 0};
    y = HeroPosition(p) ? static_cast<int64_t>(std::lround(p[1])) : 0;
  }
  return Value::Int(xd::fieldmon::Show(static_cast<int>(slot), static_cast<int>(species), static_cast<float>(x), static_cast<float>(y), static_cast<float>(z),
                                       static_cast<float>(angle), moving || running, static_cast<float>(height), shiny, running, speed));
}

Value ApiFieldWalk(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 6) { error = "field_walk(x, z, nx, nz, y, radius): numbers (hundredths of a unit; y in units)"; return Value(); }
  int64_t n[6];
  for (size_t i = 0; i < 6; i++) {
    if (args[i].kind != Value::Kind::Int) { error = "field_walk(x, z, nx, nz, y, radius): numbers"; return Value(); }
    n[i] = args[i].integer;
  }
  const float y = static_cast<float>(n[4]) + 8.5f, r = static_cast<float>(n[5]) / 100.f;
  PortGSvec a{static_cast<float>(n[0]) / 100.f, y, static_cast<float>(n[1]) / 100.f};
  PortGSvec b{static_cast<float>(n[2]) / 100.f, y, static_cast<float>(n[3]) / 100.f};
  PortGSvec out = b, tmp = b;
  bool hit = false;
  if (GScolsys2HitCollision(&a, &b, r, &tmp)) hit = true, out = tmp;
  tmp = out;
  if (GScolsys2HitNpcCollision(&a, &out, r, &tmp)) hit = true, out = tmp;
  Value v = Value::Table();
  v.Set("x", static_cast<int64_t>(std::lround(out.x * 100.f))).Set("z", static_cast<int64_t>(std::lround(out.z * 100.f)));
  v.Set("hit", hit ? 1 : 0);
  return v;
}

Value ApiFieldPokemonHide(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "field_pokemon_hide(slot)"; return Value(); }
  xd::fieldmon::Hide(static_cast<int>(args[0].integer));
  return Value::Bool(true);
}

Value ApiCameraArena(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.empty() || args.size() > 2 || (args[0].kind != Value::Kind::Bool && args[0].kind != Value::Kind::Int) ||
      (args.size() == 2 && args[1].kind != Value::Kind::Bool && args[1].kind != Value::Kind::Int)) {
    error = "camera_arena(on [, snap])";
    return Value();
  }
  const auto truth = [](const Value& v) { return v.kind == Value::Kind::Bool ? v.boolean : v.integer != 0; };
  PortXD_OrbitCameraSet(truth(args[0]), args.size() == 2 && truth(args[1]));
  return Value::Bool(true);
}

Value ApiFieldPokemonClear(const std::string&, const std::vector<Value>&, std::string&) {
  xd::fieldmon::Clear();
  return Value::Bool(true);
}

Value ApiPlayCry(const std::string&, const std::vector<Value>& args, std::string& error) {
  static uint32_t last = 0xFFFFFFFFu;
  if (args.empty() || args.size() > 2 || args[0].kind != Value::Kind::Int || (args.size() == 2 && args[1].kind != Value::Kind::Int)) {
    error = "play_cry(species [, volume 1 to 100]): whole numbers";
    return Value();
  }
  const int64_t species = args[0].integer;
  if (species <= 0 || species > 0xFFFF) return Value::Text("bad");
  if (last != 0xFFFFFFFFu && GSsndGetStatus(last) == 2) return Value::Text("busy");
  void* data = pokemonDataBiosGetPtr(static_cast<uint16_t>(species));
  const uint32_t voice = data != nullptr ? (pokemonDataBiosGetVoice(data) & 0xFFFFu) : 0;
  if (voice == 0) return Value::Text("bad");
  const int64_t percent = args.size() == 2 ? std::max<int64_t>(1, std::min<int64_t>(100, args[1].integer)) : 100;
  GSsndPlayVolume(voice, 0, static_cast<uint8_t>(percent * 127 / 100), 0);
  last = voice;
  std::fprintf(stderr, "[cry] pass %d species %lld volume %lld\n", static_cast<int>(pokecoloFrameCounter), static_cast<long long>(species), static_cast<long long>(percent));
  return Value::Text("ok");
}

Value ApiFieldInView(const std::string&, const std::vector<Value>& args, std::string& error) {
  const auto num = [](const Value& v, double& out) {
    if (v.kind != Value::Kind::Int) return false;
    out = static_cast<double>(v.integer);
    return true;
  };
  double x = 0, z = 0, y = 0, margin = 0;
  if (args.size() < 2 || args.size() > 4 || !num(args[0], x) || !num(args[1], z) || (args.size() >= 3 && !num(args[2], y)) || (args.size() >= 4 && !num(args[3], margin))) {
    error = "field_in_view(x, z [, y [, margin]]): numbers";
    return Value();
  }
  if (args.size() < 3) {
    float p[3] = {0, 0, 0};
    y = HeroPosition(p) ? p[1] : 0.0;
  }
  return Value::Bool(xd::fieldmon::InView(static_cast<float>(x), static_cast<float>(y) + 8.f, static_cast<float>(z), static_cast<float>(margin)));
}

Value ApiShinyOdds(const std::string&, const std::vector<Value>&, std::string&) { return Value::Int(xd::shiny::Odds()); }

Value ApiButtonLabel(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::String) { error = "button_label(\"A\"): the GameCube button's name (A B X Y Z L R START UP DOWN LEFT RIGHT STICK_UP... C_UP...)"; return Value(); }
  const auto input = xd::buttonlabel::InputFromName(args[0].text);
  xd::buttonlabel::Info info;
  if (!input || !xd::buttonlabel::Lookup(*input, info)) return Value();
  Value v = Value::Table();
  v.Set("device", Value::Text(info.device)).Set("label", Value::Text(info.text)).Set("icon", Value::Text(info.icon)).Set("bound", Value::Bool(info.bound));
  if (!info.key.empty()) v.Set("key", Value::Text(info.key));
  return v;
}

Value ApiSafariResult(const std::string&, const std::vector<Value>&, std::string&) {
  const xd::safari::Result r = xd::safari::Last();
  Value v = Value::Table();
  v.Set("balls", static_cast<int64_t>(r.balls)).Set("caught", static_cast<int64_t>(r.caught ? 1 : 0)).Set("ended", Value::Text(r.ended)).Set("turns", static_cast<int64_t>(r.turns));
  return v;
}

Value ApiRandomInt(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  static std::map<std::string, uint64_t> counters;
  int64_t lo = 1, hi = 0;
  if (args.size() == 1 && args[0].kind == Value::Kind::Int) hi = args[0].integer;
  else if (args.size() == 2 && args[0].kind == Value::Kind::Int && args[1].kind == Value::Kind::Int) lo = args[0].integer, hi = args[1].integer;
  else { error = "random_int(n) or random_int(lo, hi): whole numbers"; return Value(); }
  if (hi < lo || hi - lo >= (int64_t{1} << 31)) { error = "random_int: the range is empty or too big"; return Value(); }
  uint64_t x = (__hsd_rand_seed_hold != nullptr ? *__hsd_rand_seed_hold : 0) * 0x9E3779B97F4A7C15ull + (counters[mod]++ + 1) * 0xD1B54A32D192ED03ull;
  for (const char c : mod) x = (x ^ static_cast<uint8_t>(c)) * 0x100000001B3ull;
  x ^= x >> 30, x *= 0xBF58476D1CE4E5B9ull, x ^= x >> 27, x *= 0x94D049BB133111EBull, x ^= x >> 31;
  return Value::Int(lo + static_cast<int64_t>(x % static_cast<uint64_t>(hi - lo + 1)));
}

Value ApiStartBattle(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1) { error = "start_battle(battle): a battle number or the name of one of this mod's battles"; return Value(); }
  uint32_t id = 0;
  if (args[0].kind == Value::Kind::Int) {
    id = static_cast<uint32_t>(args[0].integer);
  } else if (args[0].kind == Value::Kind::String) {
    const engine::mods::AddedRow* r = OwnRow(mod, "fight_encount_data", args[0].text);
    if (r == nullptr) { error = "start_battle(\"" + args[0].text + "\"): this mod has no battle of that name"; return Value(); }
    id = r->id;
  } else {
    error = "start_battle(battle): a battle number or name";
    return Value();
  }
  if (id == 0 || fight_encount_data_number == nullptr || id >= *fight_encount_data_number) {
    std::fprintf(stderr, "[script %s] start_battle(%u): there is no such battle row\n", mod.c_str(), id);
    return Value::Bool(false);
  }
  sPendingBattle = id;
  return Value::Bool(true);
}

Value ApiEnterRoom(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.empty() || args.size() > 2 || (args.size() == 2 && args[1].kind != Value::Kind::Int)) { error = "enter_room(room, entrance): a room name of this mod or a floor number, and an entrance number"; return Value(); }
  int64_t floor = -1;
  if (args[0].kind == Value::Kind::Int) {
    floor = args[0].integer;
  } else if (args[0].kind == Value::Kind::String) {
    const engine::mods::AddedRow* r = OwnRow(mod, "floordata", args[0].text);
    if (r == nullptr) { error = "enter_room(\"" + args[0].text + "\"): this mod has no room of that name"; return Value(); }
    floor = r->id;
  } else {
    error = "enter_room(room, entrance): a room name or a floor number";
    return Value();
  }
  const int64_t entrance = args.size() == 2 ? args[1].integer : 0;
  if (floor < 1 || floor > 0xFFFF || entrance < 0 || entrance > 255) {
    std::fprintf(stderr, "[script %s] enter_room(%lld, %lld) refused: no such room or entrance number\n", mod.c_str(), static_cast<long long>(floor), static_cast<long long>(entrance));
    return Value::Bool(false);
  }
  if (!xd::scriptext::InStoryThread()) {
    std::fprintf(stderr, "[script %s] enter_room refused: only from a story function (a person's talk, a zone), where the game can wait\n", mod.c_str());
    return Value::Bool(false);
  }
  sPendingRoom = {static_cast<uint32_t>(floor), static_cast<uint32_t>(entrance) + 1};
  return Value::Bool(true);
}

Value ApiBattleId(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::String) { error = "battle_id(\"name\")"; return Value(); }
  const engine::mods::AddedRow* r = OwnRow(mod, "fight_encount_data", args[0].text);
  return r != nullptr ? Value::Int(r->id) : Value();
}

Value ApiBattleResult(const std::string&, const std::vector<Value>&, std::string&) {
  if (!sLastBattle.known) return Value();
  Value v = Value::Table();
  v.Set("battle", static_cast<int64_t>(sLastBattle.battle)).Set("result", static_cast<int64_t>(sLastBattle.result));
  v.Set("won", sLastBattle.won).Set("lost", static_cast<int64_t>(sLastBattle.lost != 0 ? 1 : 0));
  return v;
}

Value ApiBattleRules(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() == 1 && args[0].kind == Value::Kind::Table) return xd::scriptext::BattleRulesTable(mod, args, error);
  if (args.size() > 1 || (args.size() == 1 && args[0].kind != Value::Kind::String)) { error = "battle_rules(\"name\"): the name of a rule set (battle/*.json \"rule_sets\")"; return Value(); }
  const std::string name = args.empty() ? std::string() : args[0].text;
  if (!xd::modbattle::SetRules(name)) { error = "battle_rules(\"" + name + "\"): no rule set of that name"; return Value(); }
  return Value::Bool(true);
}

Value ApiNotice(const std::string&, const std::vector<Value>& args, std::string& error) {
  if (args.empty() || args.size() > 2 || args[0].kind != Value::Kind::String || (args.size() == 2 && args[1].kind != Value::Kind::String)) {
    error = "notice(\"text\" [, \"line\"])";
    return Value();
  }
  const bool line = xd::scriptext::TalkStrip() || (args.size() == 2 && args[1].text == "line");
  if (!line && xd::scriptext::InStoryThread() && xd::realwin::Say(xd::realwin::Win::Field, args[0].text.substr(0, 400))) return Value();
  PortVideo_Notice(args[0].text.substr(0, 120).c_str(), 4.0);
  return Value();
}

Value ApiPlaceName(const std::string&, const std::vector<Value>& args, std::string& error) {
  const auto text = [&](size_t i) { return args.size() > i && args[i].kind == Value::Kind::String; };
  const auto num = [&](size_t i) { return args.size() > i && args[i].kind == Value::Kind::Int; };
  if (args.empty() || args.size() > 5 || !text(0) || (args.size() > 1 && !text(1) && args[1].kind != Value::Kind::Nil) ||
      (args.size() > 2 && !text(2) && args[2].kind != Value::Kind::Nil) || (args.size() > 3 && !num(3)) || (args.size() > 4 && !num(4))) {
    error = "place_name(\"name\", \"second line\", \"plate\" | \"window\" | \"band\", seconds, delay_frames)";
    return Value();
  }
  int style = 0;
  if (text(2)) {
    const std::string& st = args[2].text;
    if (st == "window") style = 1;
    else if (st == "band") style = 2;
    else if (st != "plate") { error = "place_name: the style is \"plate\", \"window\" or \"band\""; return Value(); }
  }
  const float seconds = num(3) ? static_cast<float>(args[3].integer) : 3.f;
  const float delay = num(4) ? static_cast<float>(args[4].integer) / 30.f : 0.f;
  xd::ui::ShowPlaceName(args[0].text.substr(0, 40), text(1) ? args[1].text.substr(0, 40) : std::string(), style, seconds, delay);
  return Value();
}

void ReportFailures();
bool StoryCallerInt(const std::string& mod, const std::string& name, const std::vector<engine::script::Value>& args, int64_t& out) {
  if (!sHost) return false;
  std::string error;
  out = 0;
  const bool ok = sHost->CallFunction(mod + ":" + name, args, out, error);
  ReportFailures();
  if (!ok) std::fprintf(stderr, "[script] story call %s:%s: %s\n", mod.c_str(), name.c_str(), error.c_str());
  return ok;
}

bool StoryCaller(const std::string& mod, const std::string& name, const std::vector<engine::script::Value>& args) {
  if (!sHost) return false;
  int64_t result = 0;
  std::string error;
  const bool ok = sHost->CallFunction(mod + ":" + name, args, result, error);
  ReportFailures();
  if (!ok) std::fprintf(stderr, "[script] story call %s:%s: %s\n", mod.c_str(), name.c_str(), error.c_str());
  return ok;
}

void ReportFailures() {
  for (const engine::script::Failure& f : sHost->TakeFailures()) {
    char text[512];
    std::snprintf(text, sizeof text, Tr("Script mod %s switched off: %s"), f.modId.c_str(), f.message.c_str());
    PortVideo_Notice(std::string(text).substr(0, 150).c_str(), 10.0);
  }
}

void FieldRoomReady(uint32_t floorId, int32_t mode) {
  if (!sHost) return;
  xd::player2::OnRoomReady(mode);
  Value e = Value::Table();
  e.Set("floor", static_cast<int64_t>(floorId)).Set("mode", static_cast<int64_t>(mode));
  sHost->CallInt(kHookFieldRoomReady, e, "ignored", 0);
  ReportFailures();
}

void FieldBattleStart(uint32_t battle) {
  sLastBattle = LastBattle{};
  sLastBattle.battle = battle;
  xd::scriptext::SetArming(true);
  if (sHost && sHost->HasHandlers(kHookFieldBattleStart)) {
    Value e = Value::Table();
    e.Set("battle", static_cast<int64_t>(battle));
    sHost->CallInt(kHookFieldBattleStart, e, "ignored", 0);
    ReportFailures();
  }
  xd::scriptext::BattleStarted();
  xd::scriptext::SetArming(false);
  xd::safari::BattleStarted();
}

void FieldBattleEnd(uint32_t battle, uint32_t result, int32_t lost) {
  xd::player2::BattleOver();
  sLastBattle.known = true;
  sLastBattle.battle = battle;
  sLastBattle.result = result;
  sLastBattle.lost = lost;
  sLastBattle.won = fightFloorIsGcHeroWin(nullptr, static_cast<uint16_t>(result)) ? 1 : 0;
  PortXD_WildDisarm();
  xd::safari::BattleEnded(result);
  xd::teams::Clear();
  xd::scriptext::BattleEnded();
  std::fprintf(stderr, "[script] battle %u ended: result %u, %s%s\n", battle, result, sLastBattle.won ? "the player's side won" : "the player's side did not win",
               lost ? " (a must-win battle: sent back to the Pokemon Center)" : "");
  if (!sHost || !sHost->HasHandlers(kHookFieldBattleEnd)) return;
  Value e = Value::Table();
  e.Set("battle", static_cast<int64_t>(battle)).Set("result", static_cast<int64_t>(result)).Set("lost", static_cast<int64_t>(lost != 0 ? 1 : 0)).Set("won", sLastBattle.won);
  sHost->CallInt(kHookFieldBattleEnd, e, "ignored", 0);
  ReportFailures();
}

void FieldFlagChanged(uint32_t id, uint32_t oldValue, uint32_t newValue) {
  if (!sHost) return;
  Value e = Value::Table();
  e.Set("flag", static_cast<int64_t>(id)).Set("old", static_cast<int64_t>(oldValue)).Set("new", static_cast<int64_t>(newValue));
  sHost->CallInt(kHookFieldFlag, e, "ignored", 0);
  ReportFailures();
}
void FieldMoneyChanged(int32_t oldValue, int32_t newValue) {
  if (!sHost) return;
  Value e = Value::Table();
  e.Set("old", static_cast<int64_t>(oldValue)).Set("new", static_cast<int64_t>(newValue));
  sHost->CallInt(kHookFieldMoney, e, "ignored", 0);
  ReportFailures();
}
void FieldPokemonCaught(void* pokemon, int32_t slot) {
  if (!sHost || pokemon == nullptr) return;
  Value e = Value::Table();
  e.Set("species", static_cast<int64_t>(pokemonBiosGetPokemonDataId(pokemon) & 0xFFFF)).Set("level", static_cast<int64_t>(pokemonBiosGetLevel(pokemon)));
  e.Set("slot", static_cast<int64_t>(slot >= 0 ? slot + 1 : 0)).Set("shadow", static_cast<int64_t>((pokemonBiosGetDarkFlag(pokemon) & 0xFF) ? 1 : 0));
  void* now = slot >= 0 ? reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(slot))) : nullptr;
  int box = 0, place = 0;
  if (slot < 0 && xd::scriptstore::FindInBoxes(pokemon, box, place)) {
    e.Set("box", static_cast<int64_t>(box)).Set("box_slot", static_cast<int64_t>(place));
    now = nullptr;
    xd::scriptstore::Describe(pokemon, e);
  } else if (now != nullptr) {
    const bool landed = (pokemonBiosGetPokemonDataId(now) & 0xFFFF) == (pokemonBiosGetPokemonDataId(pokemon) & 0xFFFF);
    xd::scriptstore::Describe(landed ? now : pokemon, e);
  }
  sHost->CallInt(kHookFieldCaught, e, "ignored", 0);
  ReportFailures();
}
void FieldMenuOpen(int32_t which) {
  if (!sHost) return;
  Value e = Value::Table();
  e.Set("menu", static_cast<int64_t>(which));
  sHost->CallInt(kHookFieldMenu, e, "ignored", 0);
  ReportFailures();
}

void FieldStep() {
  if (!sHost) return;
  sHost->CallInt(kHookFieldStep, Value::Table(), "ignored", 0);
  ReportFailures();
}

int32_t ItemUseTrampoline(uint16_t, int* consume) {
  *consume = sItemConsume;
  return sItemCode;
}

int32_t (*FieldItemUse(uint32_t item))(uint16_t, int*) {
  if (auto* patch = PortXD_HiddenItemUse(item)) return patch;
  if (!sHost) return nullptr;
  Value e = Value::Table();
  e.Set("item", static_cast<int64_t>(item));
  const int64_t code = sHost->CallInt(kHookFieldItemUse, e, "result", 0);
  ReportFailures();
  if (code == 0) return nullptr;
  if (code < 0 || code > 3) {
    std::fprintf(stderr, "[script] on_item_use(%u) answered %lld: only ITEM_USE.GAME (0), REFUSE (1), CONSUME (2) and KEEP (3) mean something; the game's own use is kept\n", item, static_cast<long long>(code));
    return nullptr;
  }
  sItemCode = code == 1 ? 1 : 2;
  sItemConsume = code == 2 ? 1 : 0;
  std::fprintf(stderr, "[script] on_item_use(%u): %s\n", item, code == 1 ? "refused, stays in the bag" : code == 2 ? "used, one is taken" : "used, kept");
  return ItemUseTrampoline;
}

void WireFieldHooks(const engine::mods::LoadResult& result) {
  PortXD_OnFloorReady = nullptr, PortXD_OnBattleStart = nullptr, PortXD_OnBattleEnd = nullptr, PortXD_FieldItemUseFunc = nullptr, PortXD_OnHeroStep = nullptr;
  PortXD_ScriptOnFlag = nullptr, PortXD_ScriptOnMoney = nullptr, PortXD_ScriptOnCaught = nullptr, PortXD_ScriptOnMenu = nullptr;
  PortXD_FieldItemUseFunc = PortXD_HiddenItemUse;
  xd::teams::SetFoeEditHook(nullptr);
  if (!sHost) return;
  bool wantResult = false;
  for (const auto& f : result.scripts) wantResult = wantResult || f.text.find("battle_result") != std::string::npos;
  std::string wired;
  const auto note = [&](const char* name) { wired += (wired.empty() ? "" : ", ") + std::string(name); };
  if (sHost->HasHandlers(kHookFieldRoomReady)) PortXD_OnFloorReady = FieldRoomReady, note("room_ready");
  bool wantsWild = false;
  bool wantsNameEntry = false;
  for (const auto& f : result.scripts) wantsNameEntry = wantsNameEntry || f.text.find("name_entry") != std::string::npos;
  xd::scriptext::SetUsesNameEntry(wantsNameEntry);
  for (const auto& f : result.scripts) wantsWild = wantsWild || f.text.find("wild_battle") != std::string::npos || f.text.find("safari_battle") != std::string::npos;
  bool wantsTeams = false;
  for (const auto& f : result.scripts) wantsTeams = wantsTeams || f.text.find("set_trainer_team") != std::string::npos || f.text.find("lend_team") != std::string::npos ||
                                                    f.text.find("battle_rules") != std::string::npos || f.text.find("battle_tables") != std::string::npos;
  if (wantsTeams) wantResult = true;
  for (const auto& f : result.scripts) wantResult = wantResult || f.text.find("player2_enable") != std::string::npos;
  if (wantsWild) wantResult = true;
  if (sHost->HasHandlers(kHookFieldFlag)) PortXD_ScriptOnFlag = FieldFlagChanged, note("flag_changed");
  if (sHost->HasHandlers(kHookFieldMoney)) PortXD_ScriptOnMoney = FieldMoneyChanged, note("money_changed");
  if (sHost->HasHandlers(kHookFieldCaught)) PortXD_ScriptOnCaught = FieldPokemonCaught, note("pokemon_caught");
  if (sHost->HasHandlers(kHookFieldMenu)) PortXD_ScriptOnMenu = FieldMenuOpen, note("menu_open");
  if (wantResult || sHost->HasHandlers(kHookFieldBattleStart) || sHost->HasHandlers(kHookFieldBattleEnd)) {
    PortXD_OnBattleStart = FieldBattleStart, PortXD_OnBattleEnd = FieldBattleEnd;
    note("battle_start/end");
  }
  if (sHost->HasHandlers(kHookFieldItemUse)) PortXD_FieldItemUseFunc = FieldItemUse, note("item_use");
  bool zones = false;
  for (const engine::mods::AddedRow& r : xd::added::Rows()) zones = zones || (r.table == "floor_zone" && r.bytes.size() == 36);
  const bool stepHook = sHost->HasHandlers(kHookFieldStep);
  if (stepHook || zones) {
    static bool sStepHook = false, sZones = false;
    sStepHook = stepHook, sZones = zones;
    PortXD_OnHeroStep = [] { if (sZones) ZoneWatchStep(); if (sStepHook) FieldStep(); };
    note(zones ? (stepHook ? "step, zone" : "zone") : "step");
  }
  if (sHost->HasHandlers(kHookFoeTeam)) xd::teams::SetFoeEditHook(FoeTeamHook), note("foe_team");
  std::fprintf(stderr, "[script] field hooks wired: %s\n", wired.empty() ? "none" : wired.c_str());
}

}

namespace xd::scripts {

int OwnFloor(const std::string& mod, const std::string& room) {
  const engine::mods::AddedRow* r = OwnRow(mod, "floordata", room);
  return r != nullptr ? static_cast<int>(r->id) : -1;
}

bool IsOwnFloor(const std::string& mod, int floor) {
  for (const engine::mods::AddedRow& r : xd::added::Rows()) {
    if (r.mod == mod && r.table == "floordata" && static_cast<int>(r.id) == floor) return true;
  }
  return false;
}

namespace { std::string sLoadProblems; }

bool sUsesSafari = false;
bool UsesSafari() { return sUsesSafari; }
bool sUsesPages = false;
bool UsesPages() { return sUsesPages; }

void Install(const engine::mods::LoadResult& result) {
  sHost.reset();
  sUsesSafari = false, sUsesPages = false;
  for (const auto& f : result.scripts) sUsesSafari = sUsesSafari || f.text.find("safari_battle") != std::string::npos;
  for (const auto& f : result.scripts) sUsesPages = sUsesPages || f.text.find("mod_page") != std::string::npos;
  {
    bool follower = false;
    for (const auto& f : result.scripts) follower = follower || f.text.find("follower_set") != std::string::npos;
    engine::controls::SetModActionUsed(engine::controls::Action::Follower, follower);
  }
  xd::safari::Disarm();
  PortInput_SetPadSwap(0);
  xd::follower::Reset();
  xd::player2::Reset();
  sLoadProblems.clear();
  sNames = engine::script::Names();
  sActiveText.clear();
  sPendingBattle = 0, sLastBattle = LastBattle{}, sPendingRoom = PendingRoom{};
  PortXD_OnFloorReady = nullptr, PortXD_OnBattleStart = nullptr, PortXD_OnBattleEnd = nullptr, PortXD_FieldItemUseFunc = nullptr, PortXD_OnHeroStep = nullptr;
  PortXD_ScriptOnFlag = nullptr, PortXD_ScriptOnMoney = nullptr, PortXD_ScriptOnCaught = nullptr, PortXD_ScriptOnMenu = nullptr;
  PortXD_FieldItemUseFunc = PortXD_HiddenItemUse;
  PortXD_WildDisarm();
  xd::teams::Clear();
  xd::scriptext::Reset();
  xd::minigame::SetModFolders(result.modFolders, result.layoutTarget);
  {
    std::map<std::string, std::string> versions;
    for (const engine::mods::Manifest& m : result.active) versions[m.id] = m.version;
    xd::scriptext::SetVersions(versions);
    sActiveManifests = result.active;
  }
  xd::modlooks::Clear();
  if (result.scripts.empty()) {
    return;
  }
  using engine::script::Value;
  sHost = std::make_unique<engine::script::Host>(
      std::vector<std::string>{kHookDamage, kHookPredict, kHookMoveUsed, kHookTurnStart, kHookTurnEnd, kHookBattleEnd, kHookFieldRoomReady, kHookFieldBattleStart,
                               kHookFieldBattleEnd, kHookFieldItemUse, kHookFieldStep, kHookFieldFlag, kHookFieldMoney, kHookFieldCaught, kHookFieldMenu, kHookAbility, kHookAiSwitch, kHookAiItem, kHookReplayKept, kHookController, kHookFoeTeam, kHookInputDevice},
      engine::script::Limits{},
      [](const std::string& line) { std::fprintf(stderr, "%s\n", line.c_str()); });
  sHost->SetFrameClock([] { return static_cast<uint64_t>(static_cast<uint32_t>(pokecoloFrameCounter)); });
  sNames = BuildNames(result);
  sNames.Install(*sHost);
  std::fprintf(stderr, "[script] names for numbers: %s\n", sNames.Summary().c_str());
  for (const std::string& note : sNames.Notes()) std::fprintf(stderr, "[script] names: %s\n", note.c_str());
  sHost->SetApi("flag", ApiFlag);
  sHost->SetApi("set_flag", ApiSetFlag);
  sHost->SetApi("party", ApiParty);
  sHost->SetApi("pc_pokemon", ApiPcPokemon);
  sHost->SetApi("position", ApiPosition);
  sHost->SetApi("room", ApiRoom);
  sHost->SetApi("in_zone", ApiInZone);
  sHost->SetApi("follower_set", xd::follower::ApiSet);
  sHost->SetApi("follower_clear", xd::follower::ApiClear);
  sHost->SetApi("follower_get", xd::follower::ApiGet);
  sHost->SetApi("player2_enable", xd::player2::ApiEnable);
  sHost->SetApi("player2_disable", xd::player2::ApiDisable);
  sHost->SetApi("player2_get", xd::player2::ApiGet);
  sHost->SetApi("player2_to_player1", xd::player2::ApiToPlayer1);
  sHost->SetApi("triggered_by", xd::player2::ApiTriggeredBy);
  sHost->SetApi("mod_choice", ApiModChoice);
  sHost->SetApi("battle_partner", xd::player2::ApiBattlePartner);
  sHost->SetApi("give_item", ApiGiveItem);
  sHost->SetApi("have_item", ApiHaveItem);
  sHost->SetApi("give_pokemon", ApiGivePokemon);
  sHost->SetApi("species_info", ApiSpeciesInfo);
  sHost->SetApi("learnset", ApiLearnset);
  sHost->SetApi("move_info", ApiMoveInfo);
  sHost->SetApi("species_moves", ApiSpeciesMoves);
  sHost->SetApi("send_mail", ApiSendMail);
  sHost->SetApi("mail_received", ApiMailReceived);
  sHost->SetApi("give_shadow_pokemon", ApiGiveShadow);
  xd::scriptstore::RegisterApis(*sHost);
  sHost->SetApi("shadow_species", ApiShadowSpecies);
  sHost->SetApi("wild_battle", ApiWildBattle);
  sHost->SetApi("safari_battle", ApiSafariBattle);
  sHost->SetApi("safari_result", ApiSafariResult);
  sHost->SetApi("field_pokemon", ApiFieldPokemon);
  sHost->SetApi("field_pokemon_hide", ApiFieldPokemonHide);
  sHost->SetApi("field_walk", ApiFieldWalk);
  sHost->SetApi("field_pokemon_clear", ApiFieldPokemonClear);
  sHost->SetApi("camera_arena", ApiCameraArena);
  sHost->SetApi("field_in_view", ApiFieldInView);
  sHost->SetApi("play_cry", ApiPlayCry);
  sHost->SetApi("shiny_odds", ApiShinyOdds);
  sHost->SetApi("button_label", ApiButtonLabel);
  sHost->SetApi("money", ApiMoney);
  sHost->SetApi("pay", ApiPay);
  sHost->SetApi("set_trainer_team", ApiSetTrainerTeam);
  sHost->SetApi("lend_team", ApiLendTeam);
  sHost->SetApi("edit_foe_member", ApiEditFoeMember);
  sHost->SetApi("model_looks", ApiModelLooks);
  sHost->SetApi("rental_box", ApiRentalBox);
  sHost->SetApi("random_int", ApiRandomInt);
  sHost->SetApi("start_battle", ApiStartBattle);
  sHost->SetApi("enter_room", ApiEnterRoom);
  sHost->SetApi("battle_id", ApiBattleId);
  sHost->SetApi("battle_result", ApiBattleResult);
  sHost->SetApi("notice", ApiNotice);
  sHost->SetApi("place_name", ApiPlaceName);
  sHost->SetApi("battle_rules", ApiBattleRules);
  xd::scriptext::RegisterApis(*sHost);
  xd::scriptext::SetStoryCaller(StoryCaller);
  xd::scriptext::SetIntCaller(StoryCallerInt);
  sHost->SetPrelude(kPrelude);
  std::string last;
  std::vector<engine::script::Source> sources;
  for (size_t i = 0; i <= result.scripts.size(); i++) {
    if (i == result.scripts.size() || result.scripts[i].modId != last) {
      if (!sources.empty()) {
        std::string error;
        if (sHost->AddMod(last, sources, error)) {
          std::fprintf(stderr, "[script] %s: %zu file(s) loaded\n", last.c_str(), sources.size());
        } else {
          std::fprintf(stderr, "[script] %s: not used: %s\n", last.c_str(), error.c_str());
          sLoadProblems += last + ": not used: " + error + "\n";
        }
        sources.clear();
      }
      if (i == result.scripts.size()) break;
      last = result.scripts[i].modId;
    }
    sources.push_back({result.scripts[i].name, result.scripts[i].text});
  }
  WireFieldHooks(result);
  char digest[32];
  std::snprintf(digest, sizeof digest, "%016llx", static_cast<unsigned long long>(sHost->Digest()));
  for (const std::string& id : sHost->LiveModIds()) {
    sActiveText += (sActiveText.empty() ? "" : ",") + id;
  }
  sActiveText = "script mods " + (sActiveText.empty() ? std::string("none") : sActiveText) + " (scripts " + digest + ")";
  ReportFailures();
}

std::string ActiveText() { return sActiveText; }

void NotifyReplayKept(const char* label, uint32_t battle, int won) {
  if (!sHost || !sHost->HasHandlers(kHookReplayKept)) return;
  Value e = Value::Table();
  e.Set("label", Value::Text(label != nullptr ? label : "")).Set("battle", static_cast<int64_t>(battle)).Set("won", static_cast<int64_t>(won != 0 ? 1 : 0));
  sHost->CallInt(kHookReplayKept, e, "ignored", 0);
  ReportFailures();
}
void NotifyInputChanged() {
  static uint32_t seen = 0;
  if (xd::buttonlabel::Neutral()) return;
  const uint32_t now = xd::buttonlabel::Changes();
  if (now == seen) return;
  seen = now;
  if (!sHost || !sHost->HasHandlers(kHookInputDevice)) return;
  Value e = Value::Table();
  e.Set("device", Value::Text(xd::buttonlabel::Device())).Set("previous", Value::Text(xd::buttonlabel::PreviousDevice()));
  sHost->CallInt(kHookInputDevice, e, "ignored", 0);
  ReportFailures();
}
std::string LoadProblems() { return sLoadProblems; }

}

extern "C" {

int32_t PortXD_ScriptLuaCall(const char* name, int32_t a, int32_t b, int32_t c, int32_t* out) {
  *out = 0;
  if (std::strncmp(name, "zone:", 5) == 0) {
    *out = ZoneInside(name + 5);
    return 1;
  }
  if (!sHost) return 0;
  int64_t result = 0;
  std::string error;
  xd::scriptext::SetInStoryCall(true);
  const bool ok = sHost->CallFunction(name, {Value::Int(a), Value::Int(b), Value::Int(c)}, result, error);
  ReportFailures();
  if (!ok) {
    std::fprintf(stderr, "[script] story call %s: %s\n", name, error.c_str());
    return 0;
  }
  std::fprintf(stderr, "[script] story call %s(%d, %d, %d) = %lld\n", name, a, b, c, static_cast<long long>(result));
  *out = static_cast<int32_t>(result);
  return 1;
}

uint32_t PortXD_TakePendingBattle(void) {
  const uint32_t id = sPendingBattle;
  sPendingBattle = 0;
  return id;
}

int32_t PortXD_TakePendingRoom(int32_t* floor, int32_t* entrance) {
  if (sPendingRoom.floor == 0) return 0;
  *floor = static_cast<int32_t>(sPendingRoom.floor), *entrance = static_cast<int32_t>(sPendingRoom.entrancePlusOne) - 1;
  sPendingRoom = PendingRoom{};
  return 1;
}

int32_t PortXD_BattleWon(void) { return fightFloorIsGcHeroWin(nullptr, fightGetFightResultId()) ? 1 : 0; }

void WS_HP_DEC(void);
void* fightSeq_GetWazaSeq(void);
void* fightTargetGetPtrAsNowFightType(uint32_t kind, uint32_t arg);
void* fightOutPokemon_GetFightWazaPtr(void* fop);
uint16_t fightOutPokemon_GetUseWazaDataId(void* fop);
int32_t fightWaza_GetDamage(void* waza);
void fightWaza_SetDamage(void* waza, int32_t value);
bool fightWazaIsHit(void* waza);
uint16_t fightWaza_GetIryoku(void* waza);
uint16_t fightWaza_GetZokusei(void* waza);

void PortXD_WsHpDecInner(void);
void PortXD_CheatHit(void);
void PortXD_WsHpDec(void) {
  PortXD_CheatHit();
  if (xd::modbattle::Active()) {
    const uint8_t* cmd = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
    void* a = fightTargetGetPtrAsNowFightType(0x11, 0);
    void* d = fightTargetGetPtrAsNowFightType(0x12, 0);
    void* t = cmd != nullptr ? fightTargetGetPtrAsNowFightType(cmd[1], 0) : nullptr;
    void* pk = d != nullptr ? fightOutPokemonGetPokemonPtr(d) : nullptr;
    if (a != nullptr && d != nullptr && a != d && t == d && pk != nullptr) {
      const int32_t before = pokemon_GetHp(pk);
      PortXD_WsHpDecInner();
      xd::modbattle::NoteDamage(a, d, before - static_cast<int32_t>(pokemon_GetHp(pk)));
      return;
    }
  }
  PortXD_WsHpDecInner();
}

void PortXD_WsHpDecInner(void) {
  xd::gen4::MagicGuardHpDec();
  if (sHost && sHost->HasHandlers(kHookDamage)) {
    const uint8_t* seq = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
    void* attacker = fightTargetGetPtrAsNowFightType(0x11, 0);
    void* defender = fightTargetGetPtrAsNowFightType(0x12, 0);
    void* target = seq != nullptr ? fightTargetGetPtrAsNowFightType(seq[1], 0) : nullptr;
    void* waza = attacker != nullptr ? fightOutPokemon_GetFightWazaPtr(attacker) : nullptr;
    if (waza != nullptr && defender != nullptr && target == defender && fightWazaIsHit(waza)) {
      const int32_t game = fightWaza_GetDamage(waza);
      if (game > 0) {
        using engine::script::Value;
        Value event = Value::Table();
        event.Set("attacker", Battler(attacker));
        event.Set("defender", Battler(defender));
        Value move = Value::Table();
        move.Set("id", static_cast<int64_t>(fightOutPokemon_GetUseWazaDataId(attacker)))
            .Set("power", static_cast<int64_t>(fightWaza_GetIryoku(waza)))
            .Set("type", static_cast<int64_t>(fightWaza_GetZokusei(waza)));
        event.Set("move", move);
        event.Set("game_damage", static_cast<int64_t>(game));
        int64_t damage = sHost->CallInt(kHookDamage, event, "damage", game);
        ReportFailures();
        if (damage < 1) damage = 1;
        if (damage > 9999) damage = 9999;
        if (damage != game) {
          fightWaza_SetDamage(waza, static_cast<int32_t>(damage));
        }
      }
    }
  }
  xd::modbattle::CheckFocusSash();
  WS_HP_DEC();
}

uint32_t PortXD_RealTokusei(void* fop);
uint32_t fightOutPokemonGetTokuseiDataId(void* fop) {
  const uint32_t real = PortXD_RealTokusei(fop);
  const uint32_t game = xd::modbattle::ActsAs(real);
  static bool inside = false;
  if (!sHost || fop == nullptr || inside || !sHost->HasHandlers(kHookAbility)) return game;
  inside = true;
  using engine::script::Value;
  Value event = Battler(fop);
  event.Set("game_ability", static_cast<int64_t>(game));
  const int64_t answer = sHost->CallInt(kHookAbility, event, "ability", static_cast<int64_t>(game));
  ReportFailures();
  inside = false;
  if (answer < 0 || answer > 0xFF) return game;
  return static_cast<uint32_t>(answer);
}

int32_t PortXD_RealAiSwitch(void* trainer, void* pokemon, void* target);
uint8_t PortXD_RealAiItem(void* trainer, void* pokemon, void* target);
static bool AiVeto(const char* hook, void* pokemon) {
  if (!sHost || pokemon == nullptr || !sHost->HasHandlers(hook)) return false;
  const int64_t answer = sHost->CallInt(hook, Battler(pokemon), "veto", 0);
  ReportFailures();
  return answer == 1;
}
int32_t fightTrainerAiSelectFightActionIrekae(void* trainer, void* pokemon, void* target) {
  if (AiVeto(kHookAiSwitch, pokemon)) return 0;
  return PortXD_RealAiSwitch(trainer, pokemon, target);
}
uint8_t fightTrainerAiSelectFightActionItem(void* trainer, void* pokemon, void* target) {
  if (AiVeto(kHookAiItem, pokemon)) return 0;
  return PortXD_RealAiItem(trainer, pokemon, target);
}

int32_t PortXD_AiWazaDamageReal(void* trainer, void* pokemon, uint16_t waza, void* target, uint8_t dispatch);

int32_t fightTrainerAiWazaDoWazaDamageFunc(void* trainer, void* pokemon, uint16_t waza, void* target, uint8_t dispatch) {
  const int32_t game = PortXD_AiWazaDamageReal(trainer, pokemon, waza, target, dispatch);
  if (sHost && dispatch == 0 && game > 0 && pokemon != nullptr && target != nullptr && sHost->HasHandlers(kHookPredict)) {
    using engine::script::Value;
    Value event = Value::Table();
    event.Set("attacker", Battler(pokemon));
    event.Set("defender", Battler(target));
    Value move = Value::Table();
    move.Set("id", static_cast<int64_t>(waza));
    event.Set("move", move);
    event.Set("game_damage", static_cast<int64_t>(game));
    int64_t damage = sHost->CallInt(kHookPredict, event, "damage", game);
    ReportFailures();
    if (damage < 1) damage = 1;
    if (damage > 9999) damage = 9999;
    return static_cast<int32_t>(damage);
  }
  return game;
}

uint32_t fightActionFlowFightOutPokemonOutWaza(void* action);

uint32_t PortXD_FlowOutWaza(void* action) {
  const uint32_t r = fightActionFlowFightOutPokemonOutWaza(action);
  if (sHost && (r & 0xFF) == 1 && sHost->HasHandlers(kHookMoveUsed)) {
    void* attacker = fightTargetGetPtrAsNowFightType(0x11, 0);
    void* defender = fightTargetGetPtrAsNowFightType(0x12, 0);
    if (attacker != nullptr) {
      using engine::script::Value;
      Value event = Value::Table();
      event.Set("attacker", Battler(attacker));
      if (defender != nullptr) event.Set("defender", Battler(defender));
      Value move = Value::Table();
      move.Set("id", static_cast<int64_t>(fightOutPokemon_GetUseWazaDataId(attacker)));
      event.Set("move", move);
      event.Set("turn", static_cast<int64_t>(fightFloor_GetTurnCount(nullptr)));
      sHost->CallInt(kHookMoveUsed, event, "ignored", 0);
      ReportFailures();
    }
  }
  return r;
}

uint32_t fightActionFlowAllFightOutPokemonDoFightAction(void* action);
uint32_t fightActionFlowOneTurnPost(void* action);
uint32_t fightActionFlowSyuuryou(void* action);

static int sLastTurnStart = -1;

static void NotifyTurn(const char* hook, int64_t turn) {
  using engine::script::Value;
  Value event = Value::Table();
  event.Set("turn", turn);
  sHost->CallInt(hook, event, "ignored", 0);
  ReportFailures();
}

uint32_t PortXD_FlowDoFightAction(void* action) {
  PortXD_OnlineTurnActions();
  xd::forms::TurnStart();
  if (sHost && sHost->HasHandlers(kHookTurnStart)) {
    const int turn = fightFloor_GetTurnCount(nullptr);
    if (turn != sLastTurnStart) {
      sLastTurnStart = turn;
      NotifyTurn(kHookTurnStart, turn);
    }
  }
  return fightActionFlowAllFightOutPokemonDoFightAction(action);
}

uint32_t PortXD_FlowOneTurnPost(void* action) {
  const bool listening = sHost && sHost->HasHandlers(kHookTurnEnd);
  const bool over = listening && fightGetFightResultId() != 0;
  const uint32_t r = fightActionFlowOneTurnPost(action);
  PortXD_OnlineTurnEnd();
  PortXD_BattleReplayTurnEnd();
  if (listening && !over) {
    NotifyTurn(kHookTurnEnd, fightFloor_GetTurnCount(nullptr));
  }
  return r;
}

uint32_t PortXD_FlowSyuuryou(void* action) {
  const bool listening = sHost && sHost->HasHandlers(kHookBattleEnd);
  const uint16_t result = listening ? fightGetFightResultId() : 0;
  const int won = listening && fightFloorIsGcHeroWin(nullptr, result) ? 1 : 0;
  const int turn = listening ? fightFloor_GetTurnCount(nullptr) : 0;
  const uint16_t onlineResult = fightGetFightResultId();
  const uint32_t r = fightActionFlowSyuuryou(action);
  PortXD_ControllerEnd();
  PortXD_OnlineBattleEnd(onlineResult);
  PortXD_BattleReplayBattleEnd(onlineResult);
  xd::modbattle::BattleEnded();
  xd::forms::BattleEnded();
  sLastTurnStart = -1;
  if (listening) {
    using engine::script::Value;
    Value event = Value::Table();
    event.Set("result", static_cast<int64_t>(result));
    event.Set("won", static_cast<int64_t>(won));
    event.Set("turn", static_cast<int64_t>(turn));
    sHost->CallInt(kHookBattleEnd, event, "ignored", 0);
    ReportFailures();
  }
  return r;
}

}

static void WrongControllerPressed(void);
extern "C" int32_t (*PortXD_FightMenuDraw)(void* window, void* sprite, uint32_t spriteId);
static int sTagPlayer = 0;
extern "C" int PortXD_WideMenuShiftNow(void);
extern "C" uint32_t PortVI_GetFlipCount(void);
constexpr uint32_t kShownLag = 2;
struct PlateMark {
  uint32_t flip = 0xFFFFFFFFu;
  int shift = 0;
  int player = 0;
};
static PlateMark sPlateMarks[4];
static int sShownShift = 0;
static int32_t TagMenuDraw(void*, void*, uint32_t id) {
  if (id == 0x137 || id == 0x11d) {
    const uint32_t flip = PortVI_GetFlipCount();
    sPlateMarks[flip % 4] = PlateMark{flip, PortXD_WideMenuShiftNow(), sTagPlayer};
  }
  return 0;
}
extern "C" int PortXD_CoopTagShift(void) { return sShownShift; }
extern "C" int PortXD_CoopTag(void) {
  const uint32_t shown = PortVI_GetFlipCount() - kShownLag;
  const PlateMark& m = sPlateMarks[shown % 4];
  if (m.flip != shown || m.player == 0) return 0;
  sShownShift = m.shift;
  return m.player;
}
static int CoopPadFor(void* fop, int* slotOut, int64_t* answerOut) {
  if (fop == nullptr || xd::online::Active()) return 0;
  const bool script = sHost && sHost->HasHandlers(kHookController);
  if (!script && (xd::player2::Member() == 0 || PortInput_Pad2Present() == 0)) return 0;
  void* trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(nullptr, fop);
  if (trainer == nullptr || xd::online::TrainerIsAi(trainer) || xd::online::TrainerSide(trainer) != 0) return 0;
  if (fightKind_CheckFightKind(0xA) || fightKind_CheckFightKind(0x11)) return 0;
  const uint16_t type = fightFloor_GetFightType(nullptr);
  void* data = fightTypeDataBiosGetPtr(type);
  const int num = data ? fightTypeDataBiosGetFightoutPokemonNum(data) : 1;
  int slot = 0;
  for (int j = 0; j < num; j++) {
    if (fightTrainerGetValidFightOutPokemonPtr(trainer, static_cast<uint16_t>(j)) == fop) { slot = j; break; }
  }
  if (slotOut) *slotOut = slot;
  if (!script) {
    if (num < 2) return 0;
    const int pad = slot == 1 ? 2 : 1;
    if (answerOut) *answerOut = pad;
    return pad;
  }
  using engine::script::Value;
  Value event = Battler(fop);
  event.Set("side", static_cast<int64_t>(0));
  event.Set("slot", static_cast<int64_t>(slot));
  event.Set("double", Value::Bool(num > 1));
  event.Set("turn", static_cast<int64_t>(fightFloor_GetTurnCount(nullptr)));
  event.Set("online", Value::Bool(false));
  const int64_t answer = sHost->CallInt(kHookController, event, "controller", 1);
  ReportFailures();
  if (answerOut) *answerOut = answer;
  return answer == 2 ? 2 : 1;
}
extern "C" void PortXD_ControllerAsk(void* fop) {
  int slot = 0;
  int64_t answer = 1;
  const int pad = CoopPadFor(fop, &slot, &answer);
  if (pad == 0) return;
  static bool saidRule = false;
  if (!saidRule && !(sHost && sHost->HasHandlers(kHookController))) {
    saidRule = true;
    std::fprintf(stderr, "[coop] double battle with Player 2: the left Pokemon is chosen with controller 1, the right one with controller 2\n");
  }
  PortInput_SetCoopChoice(1, WrongControllerPressed);
  if (answer != 1 && answer != 2) std::fprintf(stderr, "[coop] battle.controller answered %lld: only 1 or 2 count (controller 1 answers)\n", static_cast<long long>(answer));
  if ((PortInput_GetPadSwap() != 0) != (pad == 2)) {
    std::fprintf(stderr, "[coop] battle.controller: slot %d (species %u) -> controller %d answers\n", slot, static_cast<unsigned>(figthOutPokemonGetPokemonDataId(fop) & 0xFFFF), pad);
  }
  PortInput_SetPadSwap(pad == 2 ? 1 : 0);
  sTagPlayer = pad;
  if (PortXD_FightMenuDraw == nullptr) PortXD_FightMenuDraw = TagMenuDraw;
}
extern "C" int PortXD_CoopOwnerPad(void* fop) {
  return CoopPadFor(fop, nullptr, nullptr);
}
static void WrongControllerPressed(void) {
  static uint32_t last = 0;
  const uint32_t now = static_cast<uint32_t>(pokecoloFrameCounter);
  if (last != 0 && now - last < 30) return;
  last = now;
  PortXD_PlayMenuSound(3);
  PortVideo_Notice(Tr("It is the other controller's turn."), 2.0);
  std::fprintf(stderr, "[coop] A on the controller that is not choosing now: told it is the other one's turn\n");
}
extern "C" void PortXD_ControllerEnd(void) {
  PortInput_SetCoopChoice(0, nullptr);
  sTagPlayer = 0;
  if (PortXD_FightMenuDraw == TagMenuDraw) PortXD_FightMenuDraw = nullptr;
  if (PortInput_GetPadSwap() == 0) return;
  PortInput_SetPadSwap(0);
  std::fprintf(stderr, "[coop] battle.controller: the choice is over, controllers back to normal\n");
}
