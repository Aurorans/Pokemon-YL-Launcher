#include "xd_battles_won.h"
#include "xd_pc_boxes.h"
#include "xd_challenges.h"
#include "xd_critical_capture.h"
#include "xd_rulesets.h"
#include "xd_gen4_abilities.h"
#include "xd_gen57.h"
#include "xd_playthrough.h"
#include "xd_xg.h"

#include <game/winwork.h>

#include <dolphin/pad.h>

#include "i18n.h"

#include "savestate_features.h"

#include <algorithm>
#include <any>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <cstring>

extern "C" {
u16 menuPocket2Open(s32 mode, s32* slot, void* trainer);
void* windowSearchID(s32 id);
void fightOutPokemonKizetuEffect(void* fightOutPokemon, u8 mode);
u8 fightOutPokemonIsGcHeroFightOutPokemon(void* fightOutPokemon);
u8 fightFloor_GetFightKindBackSaveDataFlag(void* floor);
void* fightOutPokemon_GetMotoFightPokemonPtr(void* fightOutPokemon);
void* fightPokemon_GetMotoPokemonPtr(void* fightPokemon);
void* fightFloorGetFightOutPokemonPtrToFightTrainerPtr(void* floor, void* fightOutPokemon);
s16 fightTrainerGetFightOutPokemonToTemotiBanme(void* trainer, void* fightOutPokemon);
u8 fightIsFight(void);
u32 fightGetFightResultId(void);
bool GSfloorIsFloorPushed(void);
uintptr_t heroGetStatus(void* hero, u32 selector, u16 index);
u32 pokemonBiosGetPokemonDataId(void* pokemon);
s32 pcboxAddPokemon(void* pcbox, void* pokemon, s8 box);
void pokemonInit(void* pokemon);
u32 pokemon_GetRnd(void* pokemon);
u32 pokemon_GetCatchTrainerRnd(void* pokemon);
u8 pokemonIsDarkPokemon(void* pokemon);
s8 pcboxGetPokemonBoxNbEmptySlot(void* pcbox, s8 box);
void* pcboxGetPokemonBoxName(void* pcbox, s8 box);
s32 GSfloorGetCurrent(void);
extern void* floordata;
void fightPokemon_SetHokakuFlag(void* fightPokemon, u8 value);
void fightOutPokemonHokakuEffect(void* fightOutPokemon, u8 shakes, u8 ball, u8 mode, u8* work);
u32 fightFloor_GetEncountFloorId(void* floor);
u32 floorGetPlaceName(u32 floorID);
u16* GSmsgGetGSchar(u32 key);
uint32_t PortVI_GetFlipCount(void);
extern int (*menuPcBoxActionFilter)(u32 msg, int box, int place, void* under, void* held);
int menuPcBoxPeekCursor(int* box, int* place, int* state, int* holding, int* quick, void** under);
int menuPcBoxPeekMore(int* stateNext, void** held);
s32 windowGetActiveID(void);
void* savedataGetStatus(void* save, s32 kind);
extern unsigned char xdExpLevelLimit;
u32 GSflagGet(u32 id);
extern u32* flag_data_number;
}

namespace xd::challenges {
namespace {

constexpr s32 kPocketMenu = 0x2C;
constexpr s32 kActionMenu = 0x2D;
constexpr int kItemPocket = 0, kBerryPocket = 3;

std::vector<std::string> sActive;
bool sBattleBag = false;
constexpr u32 kUseMessage = 0x4292;

struct ActionMenuItemView {
  u32 msg;
  void (*func)();
  u16 flags;
  u16 pad;
};
struct ActionMenuParamView {
  const ActionMenuItemView* menu;
  int n;
};

bool CursorOnUse(const WinWorkLayout* w) {
  const auto* param = reinterpret_cast<const ActionMenuParamView*>(w->params[0]);
  if (param == nullptr || param->menu == nullptr || w->cursor < 0 || w->cursor >= param->n || param->n > 4) return false;
  return param->menu[w->cursor].msg == kUseMessage;
}
bool sLog = false;

int sGraveyard = -1;
int GraveyardIndex() {
  if (sGraveyard >= 0) return sGraveyard;
  return xd::pcboxes::Count() - 1;
}
s8 GraveyardBoxNow() { return static_cast<s8>(GraveyardIndex()); }
constexpr size_t kPokemonBytes = 0xC4;
constexpr int kCalmFrames = 30;
constexpr int kPartySweepFrames = 300;
struct Faint {
  u32 species, rnd, trainerRnd;
};
std::vector<Faint> sFaints;
std::vector<std::string> sRuleLog;
bool sWasFight = false, sInFight = false, sPushedSeen = false, sPartyCheck = false;
int sCalm = 0;

struct Lost {
  u32 species, rnd, trainerRnd;
};
std::vector<Lost> sLost;

enum class AreaBy {
  PlaceName,
  Map,
};
constexpr AreaBy kAreaBy = AreaBy::PlaceName;
constexpr bool kFailedThrowUsesArea = false;
constexpr int kBallPocket = 1;
std::vector<u32> sAreas;
int sOwnedAtStart = -1;
int sCaughtInBattle = 0;
int sThrownInBattle = 0;
u32 sCatchArea = 0;

std::vector<std::string> sMessages;
using engine::i18n::Tr;
std::string Fmt(const char* format, ...) {
  char buf[512];
  va_list args;
  va_start(args, format);
  std::vsnprintf(buf, sizeof buf, format, args);
  va_end(args);
  return buf;
}
void Say(const std::string& text) {
  xd::pt::RuleNote(text);
  sMessages.push_back(text);
}

constexpr u32 kStoryFlag = 0x3C4;
bool sCapWrote = false;
int sCapTold = -1;
int sCap = 100;
u32 sCapStory = 0xFFFFFFFFu;
unsigned sCapBoss = 0;
unsigned sCapWonChanges = 0;
bool sCapInStory = false;

extern "C" int PortXD_CheatIgnoresLevelCap(void);
extern "C" int PortXD_ModLevelCap(void);
void SetLimit(int level, const char* why) {
  if (PortXD_CheatIgnoresLevelCap() != 0) level = 100;
  level = std::min(level, PortXD_ModLevelCap());
  if (xdExpLevelLimit == level) return;
  std::fprintf(stderr, "[challenge] level_cap: the game's experience limit %d -> %d (%s)\n", xdExpLevelLimit, level, why);
  xdExpLevelLimit = static_cast<unsigned char>(level);
  sCapWrote = true;
}

void LevelCapFrame() {
  if (floordata == nullptr || flag_data_number == nullptr) return;
  if (!sCapInStory) {
    const s32 map = GSfloorGetCurrent();
    if (map == 0 || fightIsFight() != 0 || floorGetPlaceName(static_cast<u32>(map)) == 0) {
      if (sCapWrote) SetLimit(100, "not on a map of the story");
      return;
    }
    sCapInStory = true;
    std::fprintf(stderr, "[challenge] level_cap: the story's first map of this playthrough (0x%X)\n", map);
  }
  const u32 story = GSflagGet(kStoryFlag);
  if (story != sCapStory || xd::battles::Changes() != sCapWonChanges) {
    static bool logged = false;
    if (!logged && (sLog || std::getenv("XD_LEVEL_CAP_LOG") != nullptr)) LogLevelCaps();
    logged = true;
    const bool same = story == sCapStory;
    const int capBefore = sCap;
    const unsigned bossBefore = sCapBoss;
    sCapStory = story;
    sCapWonChanges = xd::battles::Changes();
    sCap = LevelCapAt(story, &sCapBoss);
    if (!same || sCap != capBefore || sCapBoss != bossBefore) {
      std::fprintf(stderr, "[challenge] level_cap: story %u: cap %d (the next boss: battle %u)\n", story, sCap, sCapBoss);
    }
  }
  if (fightIsFight() != 0 && fightFloor_GetFightKindBackSaveDataFlag(nullptr) == 0) {
    SetLimit(100, "a battle kind that doesn't reach the save");
  } else {
    SetLimit(sCap, "the story's cap");
  }
}

void LevelCapTell() {
  if (sCapStory == 0xFFFFFFFFu || sCapTold == sCap) return;
  const bool first = sCapTold < 0;
  sCapTold = sCap;
  if (sCap >= 100) {
    if (first) return;
    sRuleLog.push_back("level cap: none from here on (story point " + std::to_string(sCapStory) + ")");
    Say(Tr("Level cap: none from here on."));
    return;
  }
  sRuleLog.push_back("level cap " + std::to_string(sCap) + " (story point " + std::to_string(sCapStory) + ")");
  Say(Fmt(Tr("Level cap: %d. Pokemon at this level gain no more experience."), static_cast<int>(sCap)));
}

void* PartyRecord(int slot) { return reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<u16>(slot))); }
int PartyCount() {
  int n = 0;
  while (n < 6 && PartyRecord(n) != nullptr && pokemonBiosGetPokemonDataId(PartyRecord(n)) != 0) n++;
  return n;
}
int OwnedCount() {
  int n = PartyCount();
  for (s8 box = 0; box < xd::pcboxes::Count(); box++) {
    const int empty = pcboxGetPokemonBoxNbEmptySlot(nullptr, box);
    if (empty >= 0 && empty <= 30) n += 30 - empty;
  }
  return n;
}

bool IsLost(void* record) {
  if (record == nullptr || pokemonBiosGetPokemonDataId(record) == 0) return false;
  const u32 rnd = pokemon_GetRnd(record), trainerRnd = pokemon_GetCatchTrainerRnd(record);
  for (const Lost& l : sLost) {
    if (l.rnd == rnd && l.trainerRnd == trainerRnd) return true;
  }
  return false;
}

bool MoveToPc(int slot) {
  void* p = PartyRecord(slot);
  if (pcboxAddPokemon(nullptr, p, GraveyardBoxNow()) != 1 && pcboxAddPokemon(nullptr, p, -1) != 1) return false;
  const int n = PartyCount();
  for (int s = slot; s + 1 < n; s++) std::memcpy(PartyRecord(s), PartyRecord(s + 1), kPokemonBytes);
  pokemonInit(PartyRecord(n - 1));
  return true;
}

std::string GameText(u32 key) {
  const u16* t = key != 0 ? GSmsgGetGSchar(key) : nullptr;
  std::string out;
  for (int n = 0; t != nullptr && n < 40 && t[n] != 0 && t[n] != 0xFFFF; n++) {
    out += t[n] >= 0x20 && t[n] < 0x7F ? static_cast<char>(t[n]) : t[n] == 0xE9 ? 'e' : '?';
  }
  return out;
}

u32 BattleArea() {
  const u32 map = fightFloor_GetEncountFloorId(nullptr) & 0xFFFFu;
  const u32 place = kAreaBy == AreaBy::PlaceName ? floorGetPlaceName(map) : 0;
  return place != 0 ? place : 0x10000000u + map;
}
std::string AreaName(u32 area) { return area >= 0x10000000u ? Fmt(Tr("map %u"), static_cast<unsigned>(area - 0x10000000u)) : GameText(area); }
bool AreaUsed(u32 area) { return std::find(sAreas.begin(), sAreas.end(), area) != sAreas.end(); }
void UseArea(u32 area, const char* why) {
  if (AreaUsed(area)) return;
  sAreas.push_back(area);
  sRuleLog.push_back("area used: " + AreaName(area) + " (" + why + ")");
  std::fprintf(stderr, "[challenge] nuzlocke_one_per_area: area %u \"%s\" is used up (%s)\n", area, AreaName(area).c_str(), why);
}

void NoteFaint(void* fightOutPokemon) {
  if (!sLog && !Active("nuzlocke_faint")) return;
  if (fightOutPokemon == nullptr || fightOutPokemonIsGcHeroFightOutPokemon(fightOutPokemon) != 1) return;
  if (fightFloor_GetFightKindBackSaveDataFlag(nullptr) == 0) {
    std::fprintf(stderr, "[challenge] faint in a battle kind that doesn't reach the save: not counted\n");
    return;
  }
  void* trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(nullptr, fightOutPokemon);
  const int place = trainer != nullptr ? fightTrainerGetFightOutPokemonToTemotiBanme(trainer, fightOutPokemon) : -1;
  void* fp = fightOutPokemon_GetMotoFightPokemonPtr(fightOutPokemon);
  void* moto = fp != nullptr ? fightPokemon_GetMotoPokemonPtr(fp) : nullptr;
  const u32 species = moto != nullptr ? pokemonBiosGetPokemonDataId(moto) : 0;
  if (species == 0) {
    std::fprintf(stderr, "[challenge] faint: the player's Pokemon, but its record can't be told (battle place %d): not counted\n", place + 1);
    return;
  }
  const Faint f = {species, pokemon_GetRnd(moto), pokemon_GetCatchTrainerRnd(moto)};
  int slot = -1;
  for (int s = 0; s < 6 && slot < 0; s++) {
    void* p = PartyRecord(s);
    if (p != nullptr && pokemonBiosGetPokemonDataId(p) != 0 && pokemon_GetRnd(p) == f.rnd && pokemon_GetCatchTrainerRnd(p) == f.trainerRnd) slot = s;
  }
  std::fprintf(stderr, "[challenge] faint: the player's Pokemon, party slot %d, species %u (battle place %d)%s\n", slot + 1, species, place + 1,
               slot < 0 ? ": not in the saved party now; counts if it is there after the battle" : "");
  for (const Faint& seen : sFaints) {
    if (seen.rnd == f.rnd && seen.trainerRnd == f.trainerRnd) return;
  }
  sFaints.push_back(f);
}

struct Release {
  bool on, held;
  void* record;
  u32 species, rnd, trainerRnd;
};
Release sRelease = {};

struct SavedState {
  std::vector<Faint> faints;
  std::vector<std::string> ruleLog, messages;
  std::vector<Lost> lost;
  std::vector<u32> areas;
  bool wasFight, inFight, pushedSeen, partyCheck, battleBag, capWrote, capInStory;
  int calm, ownedAtStart, caughtInBattle, thrownInBattle, capTold, cap;
  u32 catchArea, capStory;
  unsigned capBoss, capWonChanges;
  Release release;
};
const xd::savestate::Feature sStateFeature(
    "challenges",
    [] {
      return std::any(SavedState{sFaints, sRuleLog, sMessages, sLost, sAreas, sWasFight, sInFight, sPushedSeen, sPartyCheck, sBattleBag,
                                 sCapWrote, sCapInStory, sCalm, sOwnedAtStart, sCaughtInBattle, sThrownInBattle, sCapTold, sCap,
                                 sCatchArea, sCapStory, sCapBoss, sCapWonChanges, sRelease});
    },
    [](const std::any& a) {
      const SavedState& s = std::any_cast<const SavedState&>(a);
      sFaints = s.faints;
      sRuleLog = s.ruleLog;
      sMessages = s.messages;
      sLost = s.lost;
      sAreas = s.areas;
      sWasFight = s.wasFight;
      sInFight = s.inFight;
      sPushedSeen = s.pushedSeen;
      sPartyCheck = s.partyCheck;
      sBattleBag = s.battleBag;
      sCapWrote = s.capWrote;
      sCapInStory = s.capInStory;
      sCalm = s.calm;
      sOwnedAtStart = s.ownedAtStart;
      sCaughtInBattle = s.caughtInBattle;
      sThrownInBattle = s.thrownInBattle;
      sCapTold = s.capTold;
      sCap = s.cap;
      sCatchArea = s.catchArea;
      sCapStory = s.capStory;
      sCapBoss = s.capBoss;
      sCapWonChanges = s.capWonChanges;
      sRelease = s.release;
      if (sLog) {
        std::fprintf(stderr, "[challenge] state put back by a save state: %zu fainted in this battle, %zu lost, %zu areas used, in fight %d\n",
                     sFaints.size(), sLost.size(), sAreas.size(), sInFight ? 1 : 0);
      }
    },
    [](const std::any& a, portstate::Out& out) {
      const SavedState& s = std::any_cast<const SavedState&>(a);
      out.vec(s.faints);
      out.u64(s.ruleLog.size());
      for (const std::string& t : s.ruleLog) out.str(t);
      out.u64(s.messages.size());
      for (const std::string& t : s.messages) out.str(t);
      out.vec(s.lost);
      out.vec(s.areas);
      out.pod(s.wasFight); out.pod(s.inFight); out.pod(s.pushedSeen); out.pod(s.partyCheck); out.pod(s.battleBag); out.pod(s.capWrote); out.pod(s.capInStory);
      out.pod(s.calm); out.pod(s.ownedAtStart); out.pod(s.caughtInBattle); out.pod(s.thrownInBattle); out.pod(s.capTold); out.pod(s.cap);
      out.pod(s.catchArea); out.pod(s.capStory); out.pod(s.capBoss); out.pod(s.capWonChanges);
      out.pod(s.release);
    },
    [](portstate::In& in, std::any& a) {
      SavedState s{};
      s.faints = in.vec<Faint>();
      const uint64_t nr = in.u64();
      if (nr > (1u << 20)) return false;
      for (uint64_t i = 0; i < nr && in.ok(); i++) s.ruleLog.push_back(in.str());
      const uint64_t nm = in.u64();
      if (nm > (1u << 20)) return false;
      for (uint64_t i = 0; i < nm && in.ok(); i++) s.messages.push_back(in.str());
      s.lost = in.vec<Lost>();
      s.areas = in.vec<u32>();
      s.wasFight = in.pod<bool>(); s.inFight = in.pod<bool>(); s.pushedSeen = in.pod<bool>(); s.partyCheck = in.pod<bool>(); s.battleBag = in.pod<bool>();
      s.capWrote = in.pod<bool>(); s.capInStory = in.pod<bool>();
      s.calm = in.pod<int>(); s.ownedAtStart = in.pod<int>(); s.caughtInBattle = in.pod<int>(); s.thrownInBattle = in.pod<int>(); s.capTold = in.pod<int>(); s.cap = in.pod<int>();
      s.catchArea = in.pod<u32>(); s.capStory = in.pod<u32>(); s.capBoss = in.pod<unsigned>(); s.capWonChanges = in.pod<unsigned>();
      s.release = in.pod<Release>();
      if (!in.ok()) return false;
      a = std::move(s);
      return true;
    });

void ReleaseCheck(bool last) {
  if (!sRelease.on) return;
  void* now = sRelease.record;
  int next = 0;
  void* held = nullptr;
  const bool open = menuPcBoxPeekMore(&next, &held) != 0;
  if (sRelease.held) now = open ? held : nullptr;
  if (sRelease.held && !open) {
    sRelease.on = false;
    return;
  }
  const bool there = now != nullptr && pokemonBiosGetPokemonDataId(now) != 0 && pokemon_GetRnd(now) == sRelease.rnd &&
                     pokemon_GetCatchTrainerRnd(now) == sRelease.trainerRnd;
  if (there) {
    if (last || !open) sRelease.on = false;
    return;
  }
  sRelease.on = false;
  for (size_t i = 0; i < sLost.size(); i++) {
    if (sLost[i].rnd != sRelease.rnd || sLost[i].trainerRnd != sRelease.trainerRnd) continue;
    sLost.erase(sLost.begin() + static_cast<std::ptrdiff_t>(i));
    sRuleLog.push_back("released: lost species " + std::to_string(sRelease.species) + " was released at the PC (Nuzlocke)");
    std::fprintf(stderr, "[challenge] nuzlocke_faint: lost species %u was released at the PC: off the lost list (%zu lost now)\n",
                 sRelease.species, sLost.size());
    break;
  }
}

constexpr int kPcFirstPartyPlace = 4, kPcFirstBoxPlace = 10;
constexpr u32 kPcMove = 0x3BC8, kPcSummary = 0x3BC9, kPcWithdraw = 0x3BCA, kPcMarkings = 0x3BCB, kPcDeposit = 0x3BCD,
              kPcPutDown = 0x3BCE, kPcSwap = 0x3BCF, kPcRelease = 0x3BE8;
const char* PcActionName(u32 msg) {
  switch (msg) {
  case kPcMove: return "MOVE";
  case kPcSummary: return "SUMMARY";
  case kPcWithdraw: return "WITHDRAW";
  case kPcMarkings: return "MARKINGS";
  case kPcDeposit: return "DEPOSIT";
  case kPcPutDown: return "put down";
  case kPcSwap: return "swap";
  case kPcRelease: return "RELEASE";
  default: return "?";
  }
}
int PcAction(u32 msg, int box, int place, void* under, void* held) {
  ReleaseCheck(true);
  if (!Active("nuzlocke_faint") || sLost.empty()) return 0;
  const bool heldLost = IsLost(held), underLost = IsLost(under);
  if (!heldLost && !underLost) return 0;
  const bool party = place >= kPcFirstPartyPlace && place < kPcFirstBoxPlace;
  const bool graveyard = place >= kPcFirstBoxPlace && box == GraveyardIndex();
  void* current = held != nullptr ? held : under;
  const bool currentLost = held != nullptr ? heldLost : underLost;
  const char* refused = nullptr;
  std::string boxText;
  switch (msg) {
  case kPcWithdraw:
    if (currentLost) refused = Tr("Nuzlocke: this Pokemon is lost. It can't rejoin your party.");
    break;
  case kPcDeposit:
    if (heldLost) refused = (boxText = Fmt(Tr("Nuzlocke: this Pokemon is lost. It can only be put down in PC box %d."), GraveyardIndex() + 1)).c_str();
    break;
  case kPcPutDown:
  case kPcSwap:
    if (heldLost && !graveyard) {
      refused = party ? Tr("Nuzlocke: this Pokemon is lost. It can't rejoin your party.")
                      : (boxText = Fmt(Tr("Nuzlocke: this Pokemon is lost. It can only be put down in PC box %d."), GraveyardIndex() + 1)).c_str();
      break;
    }
    if (msg == kPcPutDown) break;
    [[fallthrough]];
  case kPcMove:
    if (underLost && !graveyard && pcboxGetPokemonBoxNbEmptySlot(nullptr, GraveyardBoxNow()) <= 0) {
      refused = (boxText = Fmt(Tr("Nuzlocke: this Pokemon is lost, and PC box %d has no room for it. It stays here."), GraveyardIndex() + 1)).c_str();
    }
    break;
  default:
    break;
  }
  const u32 species = pokemonBiosGetPokemonDataId(currentLost ? current : heldLost ? held : under);
  if (refused != nullptr || sLog) {
    std::fprintf(stderr, "[challenge] nuzlocke_faint: PC %s %s (%s %d place %d, lost species %u, %s)\n", PcActionName(msg),
                 refused != nullptr ? "refused" : "allowed", party ? "party, box shown" : "box", box + 1,
                 party ? place - kPcFirstPartyPlace + 1 : place - kPcFirstBoxPlace + 1, species,
                 heldLost ? "the lost one in the hand" : held != nullptr ? "another Pokemon in the hand" : "empty hand");
  }
  if (refused != nullptr) {
    Say(refused);
    return 1;
  }
  if (msg == kPcRelease && currentLost) {
    sRelease = {true, held != nullptr, held != nullptr ? nullptr : under, species, pokemon_GetRnd(current), pokemon_GetCatchTrainerRnd(current)};
  }
  return 0;
}

void GraveyardCheck() {
  if (!Active("nuzlocke_faint") || GSfloorGetCurrent() == 0 || sGraveyard < 0) return;
  const int target = xd::pcboxes::Count() - 1;
  if (sGraveyard == target) return;
  const int from = sGraveyard;
  sGraveyard = target;
  int moved = 0, stayed = 0;
  for (int b = 0; b < target; b++) {
    uint8_t* box = static_cast<uint8_t*>(pcboxGetPokemonBoxName(nullptr, static_cast<s8>(b)));
    if (box == nullptr) continue;
    for (int i = 0; i < 30; i++) {
      uint8_t* rec = box + 20 + static_cast<size_t>(i) * kPokemonBytes;
      if (!IsLost(rec)) continue;
      if (pcboxAddPokemon(nullptr, rec, static_cast<s8>(target)) == 1) {
        pokemonInit(rec);
        moved++;
      } else {
        stayed++;
      }
    }
  }
  sRuleLog.push_back("graveyard moved from box " + std::to_string(from + 1) + " to box " + std::to_string(target + 1) + ": " + std::to_string(moved) + " lost Pokemon moved");
  std::fprintf(stderr, "[challenge] nuzlocke_faint: the PC has more boxes: the graveyard moves from box %d to box %d, %d lost Pokemon moved, %d stay\n", from + 1, target + 1,
               moved, stayed);
  if (moved + stayed > 0) Say(Fmt(Tr("Nuzlocke: the graveyard is now PC box %d. The lost Pokemon were moved there."), target + 1));
}

void CheckParty(bool announce) {
  ReleaseCheck(true);
  GraveyardCheck();
  if (!Active("nuzlocke_faint") || sLost.empty() || GSfloorGetCurrent() == 0) return;
  const int count = PartyCount();
  std::vector<int> lost;
  for (int s = count - 1; s >= 0; s--) {
    if (IsLost(PartyRecord(s))) lost.push_back(s);
  }
  if (lost.empty()) return;
  const bool onlyLost = static_cast<int>(lost.size()) >= count;
  if (onlyLost) lost.pop_back();
  int moved = 0, kept = 0;
  for (int slot : lost) {
    const u32 species = pokemonBiosGetPokemonDataId(PartyRecord(slot));
    if (MoveToPc(slot)) {
      moved++;
      sRuleLog.push_back("lost Pokemon (species " + std::to_string(species) + ") was in the party: moved back to the PC");
      std::fprintf(stderr, "[challenge] nuzlocke_faint: lost species %u was in the party (slot %d): moved back to the PC; party now %d\n",
                   species, slot + 1, PartyCount());
    } else {
      kept++;
    }
  }
  if (moved != 0) {
    Say(moved == 1 ? Tr("Nuzlocke: a lost Pokemon can't rejoin your party. It was moved back to the PC.")
                   : Tr("Nuzlocke: lost Pokemon can't rejoin your party. They were moved back to the PC."));
  }
  if (!announce && moved == 0) return;
  if (kept != 0) {
    std::fprintf(stderr, "[challenge] nuzlocke_faint: every PC box is full: %d lost Pokemon stay in the party for now\n", kept);
    Say(Tr("Nuzlocke: the PC boxes are full, so a lost Pokemon stays with you. Please make room."));
  } else if (onlyLost) {
    std::fprintf(stderr, "[challenge] nuzlocke_faint: the party holds only lost Pokemon: the first one stays for now\n");
    Say(Tr("Nuzlocke: your party holds only lost Pokemon. Please withdraw another Pokemon."));
  }
}

void BattleBegins() {
  sCaughtInBattle = sThrownInBattle = 0;
  sCatchArea = 0;
  sOwnedAtStart = Active("nuzlocke_one_per_area") && GSfloorGetCurrent() != 0 ? OwnedCount() : -1;
}

void CatchesOver() {
  const int caught = sCaughtInBattle, thrown = sThrownInBattle;
  sCaughtInBattle = sThrownInBattle = 0;
  if (!Active("nuzlocke_one_per_area") || thrown == 0 || sOwnedAtStart < 0) return;
  const int owned = OwnedCount();
  std::fprintf(stderr, "[challenge] nuzlocke_one_per_area: battle over: %d ball(s) thrown, %d caught; Pokemon owned %d -> %d\n", thrown,
               caught, sOwnedAtStart, owned);
  if (AreaUsed(sCatchArea)) return;
  if (owned > sOwnedAtStart) {
    UseArea(sCatchArea, "a Pokemon caught there joined you");
    Say(Fmt(Tr("Nuzlocke: that was your one catch in this area (%s)."), AreaName(sCatchArea).c_str()));
  } else if (kFailedThrowUsesArea) {
    UseArea(sCatchArea, "a Poke Ball was thrown there");
    Say(Fmt(Tr("Nuzlocke: that was your one try in this area (%s)."), AreaName(sCatchArea).c_str()));
  }
}

bool BattleOver() {
  const u32 result = fightGetFightResultId() & 0xFFFFu;
  CatchesOver();
  std::vector<int> lost;
  for (int s = 0; s < 6; s++) {
    void* p = PartyRecord(s);
    if (p == nullptr || pokemonBiosGetPokemonDataId(p) == 0) continue;
    for (const Faint& f : sFaints) {
      if (pokemon_GetRnd(p) == f.rnd && pokemon_GetCatchTrainerRnd(p) == f.trainerRnd) {
        lost.push_back(s);
        break;
      }
    }
  }
  sFaints.clear();
  const int count = PartyCount();
  if (sLog) std::fprintf(stderr, "[challenge] battle over: result %u, party %d, fainted in it %zu\n", result, count, lost.size());
  if (!Active("nuzlocke_faint") || lost.empty()) return false;
  if (static_cast<int>(lost.size()) >= count) {
    std::fprintf(stderr, "[challenge] nuzlocke_faint: every party Pokemon fainted: run failed, party kept\n");
    sRuleLog.push_back("failed: every party Pokemon fainted (Nuzlocke)");
    Say(Tr("Nuzlocke: all your Pokemon fainted. This run has failed."));
    return false;
  }
  std::sort(lost.rbegin(), lost.rend());
  int moved = 0, kept = 0;
  for (int slot : lost) {
    void* p = PartyRecord(slot);
    const u32 species = pokemonBiosGetPokemonDataId(p);
    const bool shadow = pokemonIsDarkPokemon(p) != 0;
    if (!IsLost(p)) sLost.push_back({species, pokemon_GetRnd(p), pokemon_GetCatchTrainerRnd(p)});
    if (!MoveToPc(slot)) {
      std::fprintf(stderr, "[challenge] nuzlocke_faint: every PC box is full: species %u stays in the party\n", species);
      sRuleLog.push_back("lost: species " + std::to_string(species) + " fainted (Nuzlocke); the PC boxes were full, it stayed in the party");
      kept++;
      continue;
    }
    moved++;
    sRuleLog.push_back("lost: species " + std::to_string(species) + " fainted (Nuzlocke), moved to the PC");
    std::fprintf(stderr, "[challenge] nuzlocke_faint: species %u%s (party slot %d) moved to the PC; party now %d\n", species,
                 shadow ? " (a Shadow Pokemon)" : "", slot + 1, PartyCount());
  }
  if (moved != 0) {
    Say(moved == 1 ? Fmt(Tr("Nuzlocke: 1 Pokemon fainted and was moved to PC box %d."), GraveyardIndex() + 1)
                   : Fmt(Tr("Nuzlocke: %d Pokemon fainted and were moved to PC box %d."), moved, GraveyardIndex() + 1));
  }
  if (kept != 0) {
    sRuleLog.push_back("failed: the PC boxes were full, a fainted Pokemon could not be put away (Nuzlocke)");
    Say(Tr("Nuzlocke: the PC boxes are full, so a fainted Pokemon stays with you. This run has failed."));
  }
  return kept != 0;
}

}

const std::vector<Rule>& Rules() {
  static const std::vector<Rule> rules = {
      {"models_br", [] { return Tr("Models: Battle Revolution"); },
       [] { return Tr("Pokemon Battle Revolution's models for the Pokemon of this playthrough, from the models you made with your own "
       "Battle Revolution disc. Only how they look changes."); }},
      {"models_usum", [] { return Tr("Models: Ultra Sun / Ultra Moon"); },
       [] { return Tr("The Pokemon models of Ultra Sun / Ultra Moon for the Pokemon of this playthrough, from the models you made with "
       "your own 3DS dump. Only how they look changes."); }},
      {"no_battle_items", [] { return Tr("No items in battle"); },
       [] { return Tr("In battles the bag only gives Poke Balls: no potions, no status healers, no X items. Snagging stays possible."); }},
      {"nuzlocke_faint", [] { return Tr("Nuzlocke: fainted is lost"); },
       [] { return Tr("A Pokemon of yours that faints is moved to the last PC box when the battle is over, even if it was revived, and "
       "can't join your party again. If all of them faint, the run has failed."); }},
      {"nuzlocke_one_per_area", [] { return Tr("Nuzlocke: one catch per area"); },
       [] { return Tr("In each area you may catch one Pokemon of your choice, snagged or wild. After that, Poke Balls can't be used "
       "in that area's battles."); }},
      {"gen4_pokemon", [] { return Tr("Gen 4 Pokemon"); },
       [] { return Tr("The 107 Diamond/Pearl Pokemon (their models, cries and names), 113 moves and the new items, TMs and evolutions, made from "
       "your own Pokemon Battle Revolution disc. The battles keep the GameCube rules: the new moves that need Gen 4 rules do a plain hit "
       "or fail, and a Pokemon whose ability is new uses a Gen 3 ability instead, or has none."); }},
      {"gen57_pokemon", [] { return Tr("Gen 5-7 Pokemon"); },
       [] { return Tr("Pokemon of the Gen 5 to 7 games (so far Lillipup, Herdier, Stoutland, Tepig and Bouffalant), with their models, names, "
       "cries and moves, made from your own Ultra Sun / Ultra Moon dump. The battles keep the GameCube rules: abilities and moves that "
       "need later rules do a plain hit or nothing."); }},
      {"mega_evolution", [] { return Tr("Mega Evolution"); },
       [] { return Tr("Pokemon that hold their Mega Stone can Mega Evolve once per battle for each side (press the Z button in the move "
       "menu, then pick the move). The trainers' Pokemon with a Mega Stone do it too. Groudon and Kyogre "
       "go Primal when they come in holding their Orb."); }},
      {"gen4_rules", [] { return Tr("Gen 4 rules"); },
       [] { return Tr("The Diamond/Pearl rules for battles (needs the Gen 4 Pokemon): abilities (Technician, Adaptability, Iron Fist, "
       "Scrappy...) and the new effects of moves such as U-turn and Trick Room."); }},
      {"gen_numbers", [] { return Tr("The rule set's own numbers"); },
       [] { return Tr("Base stats, move power, accuracy and PP and the types are the ones of the rule set's generation."); }},
      {"gen_learnsets", [] { return Tr("The rule set's own level-up moves"); },
       [] { return Tr("The Pokemon of Gen 1 to 4 learn their moves by level as in the rule set's generation (the moves the game has)."); }},
      {"gen5_rules", [] { return Tr("Gen 5 rules"); }, [] { return Tr("The Black / White rules for battles, on top of the Gen 4 rules."); }},
      {"gen6_rules", [] { return Tr("Gen 6 rules"); }, [] { return Tr("The X / Y rules for battles, on top of the Gen 4 rules: critical hits and the Fairy type chart."); }},
      {"gen7_rules", [] { return Tr("Gen 7 rules"); }, [] { return Tr("The Sun / Moon rules for battles, on top of the Gen 6 rules: paralysis and burn are milder."); }},
      {"modern_types", [] { return Tr("Modern types (Fairy)"); },
       [] { return Tr("The Fairy type from the later games: its place in the type chart (strong against Fighting, Dragon and Dark; weak to Poison "
       "and Steel; Dragon moves do nothing to it), its name and picture, the Pokemon that became Fairy (Clefairy, Jigglypuff, Togepi, "
       "Snubbull, Marill, Mr. Mime, Ralts and Mawile lines) and the moves Charm, Sweet Kiss and Moonlight. Steel no longer resists "
       "Ghost and Dark moves. Online battles need the same choice on both sides."); }},
      {"gen4_spots", [] { return Tr("Gen 4 Pokemon at the Poke Spots"); },
       [] { return Tr("With the Gen 4 Pokemon: the three Poke Spots (Rock, Oasis, Cave) also offer Pokemon of the later games: five Gen 4 Pokemon at each spot, "
       "and five more for every later generation you chose (Gen 5, 6, 7), with the Alolan forms for Gen 7. The Pokemon the game has there stay, with smaller chances. "
       "Levels stay the same."); }},
      {"level_cap", [] { return Tr("Level caps"); },
       [] { return Tr("Your Pokemon can't grow past the level of the next story boss's strongest Pokemon: at the cap they gain no "
       "experience, and Rare Candy has no effect. The cap rises when the boss is beaten."); }},
      {"level_cap_solo", [] { return Tr("Level cap: lone bosses let go"); },
       [] { return Tr("Recommended on Pokemon XG. A boss battle with only one Pokemon sets the cap while it is ahead of you, but once it is "
       "beaten it no longer holds the cap up. Without this, Chobin's Robo Groudon (one level 50 Pokemon on XG) keeps the cap at 50 until the "
       "Cipher Key Lair, although the bosses in between are at most level 45; with it the cap falls back to 45. With the randomizer's "
       "higher trainer levels (+30%) the same happens with Eagun's lone Pikachu (33, while the Cipher Lab's admin is 31) and Robo Groudon "
       "(65, the bosses after it 47 to 55). Kept with this playthrough."); }},
      {"level_cap_spots", [] { return Tr("Level cap: Poke Spot Pokemon too"); },
       [] { return Tr("A wild Pokemon at a Poke Spot is never above the level cap: one that would be higher comes at the cap's level. "
       "Kept with this playthrough."); }},
      {"xg_move_fixes", [] { return Tr("XG: complete move effects"); },
       [] { return Tr("Recommended on Pokemon XG. A few of XG's newer moves use an older move's effect and leave out part of what they "
       "do, and the Battle CD machine in Realgam Tower does nothing. With this the moves work as in the later games (Roost takes away "
       "the Flying type for the turn, Fire Fang and Ice Fang can make the target flinch, Ice Fang can freeze, Flare Blitz can burn, Bug Bite eats the "
       "target's Berry, Head Smash takes half the damage as recoil, Draining Kiss heals three quarters, Stomping Tantrum is twice as "
       "strong after a failed move, Knock Off is stronger against a held item, Hurricane and Thunder are less accurate in sun), the Battle CD "
       "machine works, and the Battle CD Pokemon XG left unchanged get XG's moves of the same name. Numbers and the rest of XG stay "
       "as XG made them. Kept with this playthrough."); }},
  };
  return rules;
}

const Rule* Find(const std::string& id) {
  for (const Rule& r : Rules()) {
    if (id == r.id) return &r;
  }
  return nullptr;
}

const char* Requires(const std::string& id) {
  if (id == "gen4_rules" || id == "gen4_spots" || id == "gen57_pokemon") return "gen4_pokemon";
  if (id == "mega_evolution") return "gen57_pokemon";
  if (id == "level_cap_solo" || id == "level_cap_spots") return "level_cap";
  if (id == "gen5_rules" || id == "gen6_rules" || id == "gen7_rules" || id == "gen_numbers" || id == "gen_learnsets") return "gen4_rules";
  return nullptr;
}

std::vector<std::string> TestSwitch() {
  std::vector<std::string> ids;
  for (const std::string& id : xd::rulesets::TestLegacyIds()) ids.push_back(id);
  const char* env = std::getenv("XD_CHALLENGES");
  if (env == nullptr || env[0] == '\0') return ids;
  if (const char* o = std::getenv("XD_REQUIRE_ORIGINAL"); o != nullptr && std::strcmp(o, "1") == 0) return ids;
  std::string text = env;
  for (size_t at = 0; at <= text.size();) {
    const size_t end = std::min(text.find(',', at), text.size());
    const std::string id = text.substr(at, end - at);
    if (Find(id) != nullptr) ids.push_back(id);
    else if (!id.empty()) std::fprintf(stderr, "[challenge] XD_CHALLENGES: no rule \"%s\"; left out\n", id.c_str());
    at = end + 1;
  }
  return ids;
}

void SetActive(const std::vector<std::string>& ids, const char* why) {
  sLog = std::getenv("XD_CHALLENGE_LOG") != nullptr;
  std::vector<std::string> known = TestSwitch();
  for (const std::string& id : ids) {
    if (std::find(known.begin(), known.end(), id) != known.end()) continue;
    if (const char* why = xd::xg::OffForRule(id.c_str())) {
      std::fprintf(stderr, "[challenge] XG mode: rule \"%s\" is off (%s)\n", id.c_str(), why);
      continue;
    }
    if (Find(id) != nullptr) known.push_back(id);
    else std::fprintf(stderr, "[challenge] this playthrough has a rule this version doesn't know (\"%s\"): not enforced\n", id.c_str());
  }
  if (std::find(known.begin(), known.end(), "gen4_rules") != known.end() &&
      std::find(known.begin(), known.end(), "gen4_pokemon") == known.end()) {
    known.insert(known.begin(), "gen4_pokemon");
  }
  sRuleLog.clear();
  sFaints.clear();
  sLost.clear();
  sGraveyard = -1;
  sAreas.clear();
  sCaughtInBattle = sThrownInBattle = 0;
  sRelease = {};
  sCapTold = -1;
  sCapStory = 0xFFFFFFFFu;
  sCapInStory = false;
  if (sCapWrote && std::find(known.begin(), known.end(), "level_cap") == known.end()) SetLimit(100, "the rule is off");
  const bool changed = known != sActive;
  sActive = known;
  xd::gen4::SyncSpeciesAbilities();
  xd::gen4::SyncAbilityDescriptions();
  xd::gen57::SyncAbilityDescriptions();
  static const bool pcOff = [] {
    const char* e = std::getenv("XD_CHALLENGE_PC_REFUSAL");
    return e != nullptr && std::strcmp(e, "0") == 0;
  }();
  menuPcBoxActionFilter = Active("nuzlocke_faint") && !pcOff ? &PcAction : nullptr;
  if (!changed) return;
  std::string list;
  for (const std::string& id : sActive) list += (list.empty() ? "" : ", ") + id;
  std::fprintf(stderr, "[challenge] rules of this playthrough (%s): %s\n", why, list.empty() ? "none" : list.c_str());
}

bool Active(const char* id) { return std::find(sActive.begin(), sActive.end(), id) != sActive.end(); }
bool AnyActive() { return !sActive.empty(); }
std::string ActiveIds() {
  std::vector<std::string> ids = sActive;
  std::sort(ids.begin(), ids.end());
  std::string t;
  for (const std::string& id : ids) t += (t.empty() ? "" : ",") + id;
  return t;
}

int SpotLevelCap() {
  if (!Active("level_cap") || !Active("level_cap_spots")) return 0;
  if (PortXD_CheatIgnoresLevelCap() != 0) return 0;
  if (!sCapInStory || sCapStory == 0xFFFFFFFFu || sCap >= 100) return 0;
  return sCap;
}

namespace {
struct ChamberCursorView {
  u8 active;
  s32 mode;
  float t;
  s32 index;
  u8 pad10[4];
  short pos[2];
  void* table;
  u8 pad1C[4];
  u8 pokemon[kPokemonBytes];
};
struct ChamberStateView {
  s32 f0, kind, next;
  ChamberCursorView cursor;
};
constexpr s32 kChamberKeyWindow = 0xDA;
void* sChamber = nullptr;
bool sChamberToldLost = false;

bool RefuseChamberPress(unsigned newButtons, std::string& message) {
  if (sChamber == nullptr || (newButtons & PAD_BUTTON_A) == 0 || !Active("nuzlocke_faint") || sLost.empty()) return false;
  if (windowGetActiveID() != kChamberKeyWindow) return false;
  auto* st = static_cast<ChamberStateView*>(sChamber);
  if (st->cursor.index < 0 || st->cursor.index > 6 || !IsLost(st->cursor.pokemon)) return false;
  message = Fmt(Tr("Nuzlocke: this Pokemon is lost. It can't go into the Purify Chamber. Put it back in PC box %d."), GraveyardIndex() + 1);
  std::fprintf(stderr, "[challenge] nuzlocke_faint: Purify Chamber place %d refused (lost species %u in the hand)\n",
               static_cast<int>(st->cursor.index), pokemonBiosGetPokemonDataId(st->cursor.pokemon));
  return true;
}
}

void PurifyChamberOpen(void* state) {
  sChamber = state;
  if (!Active("nuzlocke_faint") || sLost.empty()) return;
  auto* st = static_cast<ChamberStateView*>(state);
  if (sLog) {
    std::fprintf(stderr, "[challenge] Purify Chamber open: cursor place %d, species in the hand %u\n", static_cast<int>(st->cursor.index),
                 pokemonBiosGetPokemonDataId(st->cursor.pokemon));
  }
  constexpr size_t kStageBytes = 5 * kPokemonBytes + 4;
  auto* hall = static_cast<uint8_t*>(savedataGetStatus(savedataGetStatus(nullptr, 0), 0x15));
  if (hall == nullptr) return;
  int found = 0;
  for (int s = 0; s < 9; s++) {
    for (int p = 0; p < 5; p++) {
      void* rec = hall + static_cast<size_t>(s) * kStageBytes + static_cast<size_t>(p) * kPokemonBytes;
      if (!IsLost(rec)) continue;
      found++;
      std::fprintf(stderr, "[challenge] nuzlocke_faint: lost species %u is in the Purify Chamber (set %d, %s): left there, it can only go out to PC box %d\n",
                   pokemonBiosGetPokemonDataId(rec), s + 1, p < 4 ? "a place of the set" : "the middle", GraveyardIndex() + 1);
    }
  }
  if (found != 0 && !sChamberToldLost) {
    sChamberToldLost = true;
    Say(Fmt(Tr("Nuzlocke: a lost Pokemon is in the Purify Chamber. It stays lost: take it out and put it in PC box %d."), GraveyardIndex() + 1));
  }
}
void PurifyChamberClosed() { sChamber = nullptr; }

std::string DevMarkLost(unsigned species) {
  if (species == 0) return "<species number>";
  void* found = nullptr;
  std::string where;
  for (int s = 0; s < 6 && found == nullptr; s++) {
    void* rec = PartyRecord(s);
    if (rec != nullptr && pokemonBiosGetPokemonDataId(rec) == species) found = rec, where = "party slot " + std::to_string(s + 1);
  }
  constexpr size_t kStageBytes = 5 * kPokemonBytes + 4;
  auto* hall = static_cast<uint8_t*>(savedataGetStatus(savedataGetStatus(nullptr, 0), 0x15));
  for (int i = 0; hall != nullptr && i < 9 * 5 && found == nullptr; i++) {
    void* rec = hall + static_cast<size_t>(i / 5) * kStageBytes + static_cast<size_t>(i % 5) * kPokemonBytes;
    if (pokemonBiosGetPokemonDataId(rec) == species) found = rec, where = "Purify Chamber set " + std::to_string(i / 5 + 1);
  }
  if (found == nullptr) return "species " + std::to_string(species) + " is not in the party or the Purify Chamber";
  if (!IsLost(found)) sLost.push_back({species, pokemon_GetRnd(found), pokemon_GetCatchTrainerRnd(found)});
  return "species " + std::to_string(species) + " (" + where + ") is on the lost list (" + std::to_string(sLost.size()) + " lost)";
}

bool RefusePress(const void* activeWindow, unsigned newButtons, std::string& message) {
  if (sActive.empty()) return false;
  if (RefuseChamberPress(newButtons, message)) return true;
  if (activeWindow == nullptr) return false;
  const auto* w = static_cast<const WinWorkLayout*>(activeWindow);
  if (sLog && (newButtons & PAD_BUTTON_A) != 0) {
    std::fprintf(stderr, "[challenge] A pressed: active menu 0x%X state %d cursor %d,%d busy %d, battle bag %d, items %d\n", w->menuID,
                 w->state, w->cursorX, w->cursor, w->pad_a4, sBattleBag ? 1 : 0, w->itemNum);
    int box = 0, place = 0, state = 0, holding = 0, quick = 0;
    void* under = nullptr;
    if (menuPcBoxPeekCursor(&box, &place, &state, &holding, &quick, &under) != 0) {
      std::fprintf(stderr, "[challenge] A pressed: the PC's Pokemon screen: box %d place %d state %d, hand %s, %s mode, species under the cursor %u\n",
                   box + 1, place, state, holding != 0 ? "full" : "empty", quick != 0 ? "quick" : "list",
                   under != nullptr ? pokemonBiosGetPokemonDataId(under) : 0u);
    }
  }
  if (sBattleBag && Active("no_battle_items") && (newButtons & PAD_BUTTON_A) != 0 && w->menuID == kActionMenu &&
      w->state == 2 && CursorOnUse(w)) {
    const auto* bag = static_cast<const WinWorkLayout*>(windowSearchID(kPocketMenu));
    if (bag != nullptr && (bag->cursor == kItemPocket || bag->cursor == kBerryPocket)) {
      message = Tr("No items in battle: only Poke Balls can be used.");
      std::fprintf(stderr, "[challenge] no_battle_items: an item of pocket %d refused\n", bag->cursor);
      return true;
    }
  }
  if (sBattleBag && Active("nuzlocke_one_per_area") && (newButtons & PAD_BUTTON_A) != 0 && w->menuID == kActionMenu &&
      w->state == 2 && CursorOnUse(w) && fightIsFight() != 0 && fightFloor_GetFightKindBackSaveDataFlag(nullptr) != 0) {
    const auto* bag = static_cast<const WinWorkLayout*>(windowSearchID(kPocketMenu));
    if (bag != nullptr && bag->cursor == kBallPocket) {
      const u32 area = BattleArea();
      const bool inBattle = sCaughtInBattle != 0 || (kFailedThrowUsesArea && sThrownInBattle != 0);
      if (inBattle || AreaUsed(area)) {
        message = inBattle ? std::string(Tr("Nuzlocke: you already had your catch in this battle. One catch per area."))
                           : Fmt(Tr("Nuzlocke: you already caught a Pokemon in this area (%s)."), AreaName(area).c_str());
        std::fprintf(stderr, "[challenge] nuzlocke_one_per_area: a Poke Ball refused (area %u \"%s\", caught in this battle %d)\n", area,
                     AreaName(area).c_str(), sCaughtInBattle);
        return true;
      }
    }
  }
  return false;
}

std::vector<std::string> State() {
  ReleaseCheck(false);
  std::vector<std::string> lines;
  char text[96];
  for (const Lost& l : sLost) {
    std::snprintf(text, sizeof text, "lost %u %08x %08x", l.species, l.rnd, l.trainerRnd);
    lines.push_back(text);
  }
  for (u32 a : sAreas) lines.push_back("area " + std::to_string(a) + " " + AreaName(a));
  if (Active("nuzlocke_faint")) {
    sGraveyard = GraveyardIndex();
    lines.push_back("graveyard " + std::to_string(sGraveyard + 1));
  }
  return lines;
}

void SetState(const std::vector<std::string>& lines, const char* why) {
  sLost.clear();
  sAreas.clear();
  sGraveyard = lines.empty() ? -1 : 7;
  for (const std::string& line : lines) {
    unsigned a = 0, b = 0, c = 0;
    if (std::sscanf(line.c_str(), "graveyard %u", &a) == 1) sGraveyard = a >= 8 && a <= 32 ? static_cast<int>(a) - 1 : 7;
    else if (std::sscanf(line.c_str(), "lost %u %x %x", &a, &b, &c) == 3) sLost.push_back({a, b, c});
    else if (std::sscanf(line.c_str(), "area %u", &a) == 1) sAreas.push_back(a);
    else std::fprintf(stderr, "[challenge] the save's challenge state has a line this version doesn't know: \"%s\"\n", line.c_str());
  }
  sPartyCheck = true;
  if (!lines.empty() || sLog) {
    std::fprintf(stderr, "[challenge] state of this playthrough (%s): %zu lost Pokemon, %zu areas used\n", why, sLost.size(), sAreas.size());
  }
}

std::vector<std::string> TakeLog() {
  std::vector<std::string> log;
  log.swap(sRuleLog);
  return log;
}

void Frame() {
  if (sActive.empty() && !sLog) return;
  if (!sMessages.empty() && PortXD_ShowRuleMessage(sMessages.front())) sMessages.erase(sMessages.begin());
  ReleaseCheck(false);
  if (Active("level_cap")) LevelCapFrame();
  if (fightIsFight() != 0) {
    if (!sInFight) BattleBegins();
    sInFight = sWasFight = true;
    sCalm = 0;
    return;
  }
  sInFight = false;
  if (floordata == nullptr || GSfloorGetCurrent() == 0) return;
  if (GSfloorIsFloorPushed()) {
    sPushedSeen = true;
    sCalm = 0;
    return;
  }
  if (++sCalm < kCalmFrames) return;
  if (Active("level_cap")) LevelCapTell();
  if (sPushedSeen) {
    sPushedSeen = false;
    sPartyCheck = true;
  }
  if (sWasFight) {
    sWasFight = false;
    sPartyCheck = !BattleOver();
  }
  if (sPartyCheck || sCalm % kPartySweepFrames == 0) {
    const bool announce = sPartyCheck;
    sPartyCheck = false;
    CheckParty(announce);
  }
  if (sCalm >= (1 << 30)) sCalm = kCalmFrames;
}

}

extern "C" void PortXD_KizetuEffect(void* fightOutPokemon, u8 mode) {
  if (mode == 0) xd::challenges::NoteFaint(fightOutPokemon);
  fightOutPokemonKizetuEffect(fightOutPokemon, mode);
}

extern "C" void PortXD_HokakuEffect(void* fightOutPokemon, u8 shakes, u16 ball, u8 mode, u8* work) {
  using namespace xd::challenges;
  if (mode == 0 && (Active("nuzlocke_one_per_area") || sLog)) {
    sThrownInBattle++;
    sCatchArea = BattleArea();
    std::fprintf(stderr, "[challenge] ball thrown (%d of this battle, %u shakes, area %u \"%s\")\n", sThrownInBattle, shakes, sCatchArea,
                 AreaName(sCatchArea).c_str());
  }
  xd::catching::BeforeShakes(mode);
  fightOutPokemonHokakuEffect(fightOutPokemon, xd::catching::ShakesShown(mode, shakes), static_cast<u8>(ball), mode, work);
  xd::catching::AfterShakes(mode);
}
extern "C" void PortXD_HokakuFlag(void* fightPokemon, u8 value) {
  using namespace xd::challenges;
  if (value == 1 && (Active("nuzlocke_one_per_area") || sLog)) {
    sCaughtInBattle++;
    sCatchArea = BattleArea();
    std::fprintf(stderr, "[challenge] catch: a ball caught its target (catch %d of this battle, area %u \"%s\")\n", sCaughtInBattle, sCatchArea,
                 AreaName(sCatchArea).c_str());
  }
  fightPokemon_SetHokakuFlag(fightPokemon, value);
}

extern "C" void PortXD_OnlineBagNote(int phase, int mode, int slot, unsigned item);
extern "C" u16 PortXD_FightPocketOpen(s32 mode, s32* slot, void* trainer) {
  xd::challenges::sBattleBag = true;
  PortXD_OnlineBagNote(0, mode, slot ? *slot : -1, 0);
  const u16 item = menuPocket2Open(mode, slot, trainer);
  PortXD_OnlineBagNote(1, mode, slot ? *slot : -1, item);
  xd::challenges::sBattleBag = false;
  return item;
}
