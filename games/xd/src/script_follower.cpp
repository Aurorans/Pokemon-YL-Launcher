#include <script_host.h>
#include <port_menu.h>
#include <imgui.h>

#include "xd_real_windows.h"
#include "xd_starter.h"
#include "xd_ui.h"
#include "script_ext.h"
#include "i18n.h"

struct GSvec {
  float x, y, z;
};

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

struct Hero {
 public:
  static Hero* getHeroPtr();
  uint8_t getFollowerID();
  uint32_t getFollowerGrpID();
  uint32_t getFollowerResID();
  uint8_t getFollowerModelLevel();
  void setFollowerModelLevel(uint8_t);
  void setFollowerID(uint8_t);
  void setFollowerObjID(uint32_t);
  void setFollowerGrpID(uint32_t);
  void setFollowerResID(uint32_t);
  uint8_t PortXD_WorldMapFollowerID();
};

extern "C" {
extern void (*PortXD_SaveBegin)(void);
extern void (*PortXD_SaveEnd)(void);
void heroSetFollower(uint32_t groupID, uint32_t resID, uint32_t objID);
void heroSetFollowerWithID(uint8_t id, uint8_t variant);
int32_t heroGetFollower(void);
void* peopleInfoBiosGetPtrFromIndex(uint32_t index);
uint32_t peopleInfoBiosGetModelResID(void* info);
int32_t GSfloorGetCurrent(void);
int32_t heroMoveJoinMember(int32_t member);
bool heroMoveIsMember(int32_t member);
uint8_t heroMoveDismissMember(int32_t member);
bool peopleReadObject(uint32_t groupID, uint32_t peopleID, uint32_t objectID);
void* peopleGet(uint32_t group, uint32_t id);
void GSmodelGetPosition(void* model, GSvec* pos);
void GSmodelGetRotation(void* model, GSvec* rot);
void GSmodelSetVisibility(void* model, uint8_t visible);
uint32_t GSmodelGetVisibility(void* model);
void peopleSetDisp(uint32_t group, uint32_t id, uint8_t disp);
uint32_t PortTick_GSinputButtonsPressed(int32_t pad);
uint32_t PortTick_GSinputButtonsChanged(int32_t pad);
void* peopleTalkCheck(uint32_t group, uint32_t id, float unused, float range);
int32_t heroMoveCheckEvent(void* out);
int32_t heroMoveGetLeader(void);
void heroMoveGetResID(uint32_t* group, uint32_t* id, int32_t member);
uint8_t GSsndPlayNow(uint32_t id);
int32_t GSsndGetStatus(uint32_t id);
void* pokemonDataBiosGetPtr(uint16_t species);
uint32_t pokemonDataBiosGetVoice(void* data);
void peopleSetRot(uint32_t group, uint32_t id, GSvec* rot);
uint32_t PortVI_GetFlipCount(void);
void peopleGetPos(uint32_t group, uint32_t id, GSvec* pos);
void peopleSetPos(uint32_t group, uint32_t id, GSvec* pos);
void peopleSetCollision(uint32_t group, uint32_t id, uint8_t enable);
uint32_t PortSpeedups_FollowerPresses(void);
void PortInput_FollowerNote(const char* action);
const char* PortInput_ReplayFollowerAt(size_t index, uint32_t* frame, int* replaying);
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
uint32_t pokemonBiosGetRnd(void* pokemon);
uint8_t pokemon_GetCatchBallId(void* pokemon);
extern int32_t pokecoloFrameCounter;
void GSthreadSwitch(void);
void* GSthreadCreate(uint8_t affinity, uint32_t group, uint32_t stackSize, uint8_t usesFPU, uint8_t autoStart, void* entry);
void GSthreadSetName(void* thread, const char* name);
int32_t GSfloorGetCurrentFloorGroupID(void);
int32_t fightIsFight(void);
int32_t peopleBiosGetUseObjIDSize(uint32_t objectID);
void* GSresGetResource(uint32_t group, uint32_t id);
}
namespace xd::people {
uint32_t ObjectOf(const void* work);
bool InUse(const void* work);
bool OwnsFile(const void* work);
void DontOwnFile(void* work);
}

namespace {
using engine::script::Value;

int sPokemon = 0;
int sSlot = 0;
uint32_t sObj = 0;
std::string sMod;

int sP2Slot = 0;
uint32_t sP2Obj = 0;
int sP2Row = 0;
bool sP2Defer = false;

struct SavedRecord { uint8_t id, level; uint32_t grp, res; bool taken; };
SavedRecord sSaved{0, 0, 0, 0, false};
void SaveBegin() {
  Hero* hero = Hero::getHeroPtr();
  if (hero == nullptr || (sSlot == 0 && sP2Slot == 0)) return;
  sSaved = {hero->getFollowerID(), hero->getFollowerModelLevel(), hero->getFollowerGrpID(), hero->getFollowerResID(), true};
  hero->setFollowerID(0), hero->setFollowerModelLevel(0), hero->setFollowerGrpID(0), hero->setFollowerResID(0), hero->setFollowerObjID(0);
  std::fprintf(stderr, "[follower] save: the mod's follower is left out of the save image\n");
}
void SaveEnd() {
  Hero* hero = Hero::getHeroPtr();
  if (hero == nullptr || !sSaved.taken) return;
  hero->setFollowerID(sSaved.id), hero->setFollowerModelLevel(sSaved.level), hero->setFollowerGrpID(sSaved.grp), hero->setFollowerResID(sSaved.res),
      hero->setFollowerObjID(sP2Slot != 0 && sSaved.id == sP2Slot ? sP2Obj : sObj);
  sSaved.taken = false;
}
void SaveHooksOn() { PortXD_SaveBegin = SaveBegin, PortXD_SaveEnd = SaveEnd; }

int sComp = 0;
std::string sCompMod;
bool sCompUnhide = false;
std::vector<GSvec> sCompTrail;

constexpr uint32_t kRes[4] = {0, 0x65, 0x68, 0x69};
constexpr uint32_t kRetailModel[4] = {0, 0x16C70400u, 0x195B0400u, 0x19540400u};

int32_t sUseFloor = -1;
unsigned sUseMask = 0;
uint32_t sOwnModel[4] = {0, 0, 0, 0};
unsigned RoomMask() { return GSfloorGetCurrent() == sUseFloor ? sUseMask : 0u; }

int StoryFollower() {
  const int shown = heroGetFollower();
  Hero* hero = Hero::getHeroPtr();
  const int recorded = hero != nullptr ? hero->getFollowerID() : 0;
  const int now = shown != 0 ? shown : recorded;
  if (now == 0) return 0;
  if (sSlot != 0 && now == sSlot) return 0;
  if (sP2Slot != 0 && now == sP2Slot) return 0;
  return now;
}

struct PeopleView {
  uint8_t active; uint8_t pad1[7]; void* model; uint8_t padC; uint8_t unkD; uint8_t pad0E[6]; uint32_t group, id, objID;
};
void Dump(const char* where) {
  static const bool on = std::getenv("XD_FOLLOWER_LOG") != nullptr;
  if (!on) return;
  Hero* hero = Hero::getHeroPtr();
  std::fprintf(stderr, "[follower dbg] %s: hero follower id %d grp %u res 0x%X shown %d\n", where, hero ? hero->getFollowerID() : -1,
               hero ? hero->getFollowerGrpID() : 0, hero ? hero->getFollowerResID() : 0, heroGetFollower());
  for (uint32_t r : {0x65u, 0x68u, 0x69u}) {
    auto* p = static_cast<PeopleView*>(peopleGet(0, r));
    if (p == nullptr) { std::fprintf(stderr, "[follower dbg]   people 0x%X: none\n", r); continue; }
    std::fprintf(stderr, "[follower dbg]   people 0x%X: active %d unkD %d obj 0x%X model %p\n", r, p->active, p->unkD, p->objID, p->model);
  }
}

bool SharedGuardOn() {
  static const bool on = [] { const char* e = std::getenv("XD_FOLLOWER_SHARED_MODEL_GUARD"); return e == nullptr || e[0] != '0'; }();
  return on;
}
uint32_t KeepSharedModel(int m, uint32_t next) {
  if (m < 1 || m > 3) return 0;
  void* w = peopleGet(0, kRes[m]);
  const uint32_t obj = xd::people::ObjectOf(w);
  if (w == nullptr || obj == 0 || obj == next) return 0;
  if (!xd::people::OwnsFile(w) || peopleBiosGetUseObjIDSize(obj) < 2) return obj;
  if (!SharedGuardOn()) {
    std::fprintf(stderr, "[follower] place %d's model file 0x%08X is shown by another person too: given back anyway (XD_FOLLOWER_SHARED_MODEL_GUARD=0)\n", m, obj);
    return obj;
  }
  xd::people::DontOwnFile(w);
  std::fprintf(stderr, "[follower] place %d's model file 0x%08X is shown by another person too: kept for the room (not given back)\n", m, obj);
  return obj;
}
void CheckModelHeld(uint32_t old, const char* where) {
  if (old == 0 || peopleBiosGetUseObjIDSize(old) == 0 || GSresGetResource(0x9A, old) != nullptr) return;
  std::fprintf(stderr, "[follower] MODEL FILE GONE: a person still shows model 0x%08X but its file was given back (%s)\n", old, where);
}

bool MineShown() {
  if (sSlot == 0) return false;
  if (heroGetFollower() == sSlot) return true;
  if (sP2Slot == 0 || sP2Slot == sSlot) return false;
  auto* p = static_cast<PeopleView*>(peopleGet(0, kRes[sSlot]));
  return p != nullptr && p->active != 0 && p->unkD != 0 && p->objID != 0;
}
void LeaveSlot(int m) {
  if (sP2Slot != 0 && m != sP2Slot && m >= 1 && m <= 3) {
    if (heroMoveIsMember(m)) heroMoveDismissMember(m);
    peopleSetDisp(0, kRes[m], 0);
  } else {
    heroSetFollowerWithID(0, 0);
  }
}

Value Result(const char* status, int slot = 0) {
  Value v = Value::Table();
  v.Set("status", Value::Text(status)).Set("slot", static_cast<int64_t>(slot));
  return v;
}
}

uint8_t Hero::PortXD_WorldMapFollowerID() {
  const uint8_t id = getFollowerID();
  if ((sSlot != 0 && id == sSlot) || (sP2Slot != 0 && id == sP2Slot)) {
    std::fprintf(stderr, "[follower] world map: the mod's follower in slot %d is not the story's partner (the plain scooter)\n", id);
    return 0;
  }
  return id;
}

namespace xd::player2 {
bool Settling();
void WantTick();
int Member();
}
namespace xd::puppet {
void Start(int species);
void Stop();
void RoomChanged();
bool Wanted();
void Frame(const GSvec& pos, const GSvec& rot, bool shown);
int Species();
void React(const GSvec& hero);
void Recall();
bool RecallDone();
void SendOut(bool cry);
bool BallBusy();
bool OutSpot(GSvec* at);
bool TakeCry();
void SetBallItem(int ball);
}

namespace xd::follower {

namespace {
bool sDefer = false;
int dSpecies = 0;
int dSlot = 0;
uint32_t dObj = 0;
std::string dMod;
bool dMove = false;

void Join(int slot, uint32_t obj, bool pokemon) {
  Dump("before");
  if (auto* own = static_cast<PeopleView*>(peopleGet(0, kRes[slot])); own != nullptr && own->objID != 0)
    sOwnModel[slot] = own->objID != obj || obj == kRetailModel[slot] ? own->objID : (sOwnModel[slot] != 0 ? sOwnModel[slot] : kRetailModel[slot]);
  if (sP2Slot != 0 && sP2Slot != slot) {
    if (heroMoveIsMember(slot)) heroMoveDismissMember(slot);
    const uint32_t old = KeepSharedModel(slot, obj);
    peopleReadObject(0, kRes[slot], obj);
    CheckModelHeld(old, "a place joins beside Player 2");
    peopleSetDisp(0, kRes[slot], 1);
    if (pokemon) {
      auto* p = static_cast<PeopleView*>(peopleGet(0, kRes[slot]));
      if (p != nullptr && p->model != nullptr) GSmodelSetVisibility(p->model, 0);
    }
    peopleSetCollision(0, kRes[slot], 0);
    std::fprintf(stderr, "[follower] beside Player 2: place %d joins (Player 2 keeps place %d)\n", slot, sP2Slot);
    Dump("after join beside Player 2");
    return;
  }
  KeepSharedModel(slot, kRetailModel[slot]);
  heroSetFollowerWithID(static_cast<uint8_t>(slot), 0);
  Dump("after setWithID");
  if (obj != kRetailModel[slot]) KeepSharedModel(slot, obj), heroSetFollower(0, kRes[slot], obj);
  for (int m = 1; m <= 3; m++) {
    if (m != slot) heroMoveDismissMember(m);
  }
  heroMoveJoinMember(static_cast<int32_t>(slot));
  Dump("after join");
  const uint32_t old = KeepSharedModel(slot, obj);
  peopleReadObject(0, kRes[slot], obj);
  CheckModelHeld(old, "a place joins");
  peopleSetDisp(0, kRes[slot], 1);
  if (pokemon) {
    auto* p = static_cast<PeopleView*>(peopleGet(0, kRes[slot]));
    if (p != nullptr && p->model != nullptr) GSmodelSetVisibility(p->model, 0);
  }
  Dump("after read");
}
}

void CompanionStart(const std::string& mod, int species);

int FreeSlot(int want);
void Release(int m, bool byRoom);
bool Ours();

int SetSlotImpl(const std::string& mod, int slot, int row, std::string& why, int species, bool mayMove);
int SetSlot(const std::string& mod, int slot, int row, std::string& why, int species) { return SetSlotImpl(mod, slot, row, why, species, false); }
int SetSlotImpl(const std::string& mod, int slot, int row, std::string& why, int species, bool mayMove) {
  if (slot < 1 || slot > 3 || row < 0) {
    std::fprintf(stderr, "[script %s] follower_set(%d, %d) refused: slot 1 to 3, row 0 or more\n", mod.c_str(), slot, row);
    return why = "bad", 1;
  }
  void* info = peopleInfoBiosGetPtrFromIndex(static_cast<uint32_t>(row));
  const uint32_t obj = info != nullptr ? peopleInfoBiosGetModelResID(info) : 0;
  if (obj == 0) {
    std::fprintf(stderr, "[script %s] follower_set(%d, %d) refused: no such row in the people table\n", mod.c_str(), slot, row);
    return why = "bad", 1;
  }
  if (GSfloorGetCurrent() <= 0 || Hero::getHeroPtr() == nullptr) {
    std::fprintf(stderr, "[script %s] follower_set: not in a room yet\n", mod.c_str());
    return why = "no_room", 1;
  }
  if (const int story = StoryFollower(); story != 0) {
    std::fprintf(stderr, "[script %s] follower_set(%d, %d) refused: the story has follower %d now (a mod never takes a slot the story uses)\n", mod.c_str(), slot, row, story);
    CompanionStart(mod, species);
    return why = "story", 1;
  }
  if (sP2Slot != 0 && slot == sP2Slot) {
    const int free = FreeSlot(slot);
    if (free == 0) {
      std::fprintf(stderr, "[script %s] follower_set(%d, %d): Player 2 holds that place and no other is free here\n", mod.c_str(), slot, row);
      return why = "room", 1;
    }
    std::fprintf(stderr, "[script %s] follower_set: Player 2 holds place %d: place %d is taken instead\n", mod.c_str(), slot, free);
    slot = free;
  }
  if (mayMove) {
    const int free = FreeSlot(slot);
    if (free == 0) {
      std::fprintf(stderr, "[script %s] follower_set(%d, %d): this room uses every follower place's person itself: not shown here\n", mod.c_str(), slot, row);
      return why = "room", 1;
    }
    if (free != slot) std::fprintf(stderr, "[script %s] follower_set: this room uses place %d's person itself: place %d is taken instead\n", mod.c_str(), slot, free);
    slot = free;
  }
  if (xd::player2::Settling()) {
    sDefer = true, dSlot = slot, dObj = obj, dMod = mod, dSpecies = species, dMove = mayMove;
    sSlot = slot, sObj = obj, sMod = mod, SaveHooksOn();
    xd::player2::WantTick();
    std::fprintf(stderr, "[script %s] follower_set: slot %d takes the model of people row %d (0x%08X) a moment after the room is ready\n", mod.c_str(), slot, row, obj);
    return why = "later", 0;
  }
  Join(slot, obj, species > 0);
  sPokemon = species;
  if (species > 0) xd::puppet::Start(species); else xd::puppet::Stop();
  xd::player2::WantTick();
  sSlot = slot, sObj = obj, sMod = mod, SaveHooksOn();
  std::fprintf(stderr, "[script %s] follower_set: slot %d takes the model of people row %d (0x%08X)\n", mod.c_str(), slot, row, obj);
  return 0;
}

void JoinP2() {
  const int slot = sP2Slot;
  const uint32_t obj = sP2Obj;
  if (slot < 1 || slot > 3) return;
  if (auto* own = static_cast<PeopleView*>(peopleGet(0, kRes[slot])); own != nullptr && own->objID != 0)
    sOwnModel[slot] = own->objID != obj || obj == kRetailModel[slot] ? own->objID : (sOwnModel[slot] != 0 ? sOwnModel[slot] : kRetailModel[slot]);
  KeepSharedModel(slot, kRetailModel[slot]);
  heroSetFollowerWithID(static_cast<uint8_t>(slot), 0);
  if (obj != kRetailModel[slot]) KeepSharedModel(slot, obj), heroSetFollower(0, kRes[slot], obj);
  for (int m = 1; m <= 3; m++) {
    if (m != slot) heroMoveDismissMember(m);
  }
  heroMoveJoinMember(static_cast<int32_t>(slot));
  const uint32_t old = KeepSharedModel(slot, obj);
  peopleReadObject(0, kRes[slot], obj);
  CheckModelHeld(old, "Player 2 joins");
  peopleSetDisp(0, kRes[slot], 1);
  Dump("after Player 2 join");
}

int SetPlayer2(const std::string& mod, int slot, int row, std::string& why, int species) {
  if (species > 0) return SetSlotImpl(mod, slot, row, why, species, false);
  if (slot < 1 || slot > 3 || row < 0) {
    std::fprintf(stderr, "[script %s] player2_enable(%d, %d) refused: slot 1 to 3, row 0 or more\n", mod.c_str(), slot, row);
    return why = "bad", 1;
  }
  void* info = peopleInfoBiosGetPtrFromIndex(static_cast<uint32_t>(row));
  const uint32_t obj = info != nullptr ? peopleInfoBiosGetModelResID(info) : 0;
  if (obj == 0) {
    std::fprintf(stderr, "[script %s] player2_enable(%d, %d) refused: no such row in the people table\n", mod.c_str(), slot, row);
    return why = "bad", 1;
  }
  if (GSfloorGetCurrent() <= 0 || Hero::getHeroPtr() == nullptr) {
    std::fprintf(stderr, "[script %s] player2_enable: not in a room yet\n", mod.c_str());
    return why = "no_room", 1;
  }
  if (const int story = StoryFollower(); story != 0 && story != sP2Slot) {
    std::fprintf(stderr, "[script %s] player2_enable(%d, %d) refused: the story has follower %d now (a mod never takes a slot the story uses)\n", mod.c_str(), slot, row, story);
    return why = "story", 1;
  }
  if (sSlot == slot) {
    int free = 0;
    for (int m = 1; m <= 3 && free == 0; m++)
      if (m != slot && (RoomMask() & (1u << m)) == 0) free = m;
    std::fprintf(stderr, "[follower] Player 2 takes place %d: the mod's follower moves to place %d\n", slot, free);
    if (sDefer) dSlot = free;
    if (free == 0) sDefer = false, xd::puppet::Stop();
    sSlot = free;
  }
  sP2Slot = slot, sP2Obj = obj, sP2Row = row, SaveHooksOn();
  if (xd::player2::Settling()) {
    sP2Defer = true;
    xd::player2::WantTick();
    std::fprintf(stderr, "[script %s] follower_set: slot %d takes the model of people row %d (0x%08X) a moment after the room is ready (Player 2)\n", mod.c_str(), slot, row, obj);
    return why = "later", 0;
  }
  sP2Defer = false;
  JoinP2();
  xd::player2::WantTick();
  std::fprintf(stderr, "[script %s] follower_set: slot %d takes the model of people row %d (0x%08X) (Player 2)\n", mod.c_str(), slot, row, obj);
  return 0;
}

bool ParseModel(const Value& v, int& row, int& species) {
  row = 2, species = 0;
  if (v.kind == Value::Kind::Int) {
    row = static_cast<int>(v.integer);
    return true;
  }
  if (v.kind != Value::Kind::Table) return false;
  for (size_t i = 0; i < v.fieldNames.size() && i < v.fieldValues.size(); i++) {
    if (v.fieldNames[i] == "pokemon" && v.fieldValues[i].kind == Value::Kind::Int) species = static_cast<int>(v.fieldValues[i].integer);
    if (v.fieldNames[i] == "row" && v.fieldValues[i].kind == Value::Kind::Int) row = static_cast<int>(v.fieldValues[i].integer);
  }
  return species > 0;
}

void DescribeSlot(int slot, char* out, size_t size) {
  auto* p = slot >= 1 && slot <= 3 ? static_cast<PeopleView*>(peopleGet(0, kRes[slot])) : nullptr;
  if (p == nullptr) {
    std::snprintf(out, size, "no person");
    return;
  }
  std::snprintf(out, size, "disp %d model %p vis %u", p->unkD, p->model, p->model != nullptr ? GSmodelGetVisibility(p->model) : 0u);
}

bool sTalk = false;
std::string sTalkText;
enum class Talk { Idle, Shown } sTalkState = Talk::Idle;
std::string sTalkLine;
constexpr uint16_t kTalkEevee = 133;

int sTalkCursor = 0;
bool sTalkRecall = false;
bool TalkPageFrame(void*, const PortMenuInput* in) {
  ImDrawList* dl = ImGui::GetForegroundDrawList();
  xd::ui::NpcMessageNote(dl, sTalkLine);
  const std::vector<std::string> rows{engine::i18n::Tr("Stay out"), engine::i18n::Tr("Come back")};
  if (in->repeat & 0x0004) sTalkCursor = 1;
  if (in->repeat & 0x0008) sTalkCursor = 0;
  xd::ui::ChoiceBox(dl, rows, sTalkCursor, 0);
  if (in->pressed & 0x100) {
    sTalkRecall = sTalkCursor == 1;
    std::fprintf(stderr, "[follower] talk: \"%s\" chosen\n", sTalkCursor == 1 ? "Come back" : "Stay out");
    return false;
  }
  return (in->pressed & 0x200) == 0;
}
void TalkPageClose(void*) {
  sTalkState = Talk::Idle;
  std::fprintf(stderr, "[follower] talk: message closed\n");
}
const PortMenuPage kTalkPage{"follower talk", nullptr, TalkPageFrame, TalkPageClose, nullptr};

void TalkFrame(const GSvec& pokemonPos) {
  if (!sTalk) return;
  uint32_t group = 0, id = 0;
  heroMoveGetResID(&group, &id, heroMoveGetLeader());
  auto* hero = static_cast<PeopleView*>(peopleGet(group, id));
  if (hero == nullptr || hero->model == nullptr) return;
  GSvec h{0, 0, 0}, hr{0, 0, 0};
  GSmodelGetPosition(hero->model, &h);
  GSmodelGetRotation(hero->model, &hr);
  if (sTalkState != Talk::Idle) return;
  static const uint32_t faceAt = [] { const char* e = std::getenv("XD_FOLLOWER_FACE"); return e != nullptr ? static_cast<uint32_t>(std::strtoul(e, nullptr, 10)) : 0u; }();
  static bool faced = false;
  if (faceAt != 0 && PortVI_GetFlipCount() >= faceAt && PortVI_GetFlipCount() < faceAt + 40) {
    GSvec turn{0.0f, std::atan2(pokemonPos.x - h.x, pokemonPos.z - h.z), 0.0f};
    peopleSetRot(group, id, &turn);
    if (!faced) std::fprintf(stderr, "[follower] test: the hero turns to face the Pokemon\n");
    faced = true;
  }
  if ((PortTick_GSinputButtonsPressed(1) & PortTick_GSinputButtonsChanged(1) & 0x100) == 0) return;
  const int species = xd::puppet::Species();
  if (species <= 0) return;
  const float dx = pokemonPos.x - h.x, dz = pokemonPos.z - h.z;
  const float dist = std::sqrt(dx * dx + dz * dz);
  const float off = std::fabs(std::remainder(std::atan2(dx, dz) - hr.y, 6.2831853f));
  if (dist > 26.0f || off > 0.87f) {
    static const bool log = std::getenv("XD_FOLLOWER_TALK_LOG") != nullptr;
    if (log) std::fprintf(stderr, "[follower] talk: A not toward the Pokemon (%.1f units, %.0f degrees off; hero looks %.0f, Pokemon at %.0f; hero %.1f %.1f, Pokemon %.1f %.1f)\n", dist, off * 57.29578f,
                          hr.y * 57.29578f, std::atan2(dx, dz) * 57.29578f, h.x, h.z, pokemonPos.x, pokemonPos.z);
    return;
  }
  void* target = peopleTalkCheck(group, id, 0.3f, 40.0f);
  void* mine = sSlot != 0 ? peopleGet(0, kRes[sSlot]) : nullptr;
  if (target != nullptr && target != mine) {
    std::fprintf(stderr, "[follower] talk: the game's own talk target is in front: left to the game\n");
    return;
  }
  uint8_t events[0xD0];
  if (heroMoveCheckEvent(events) != 0) {
    std::fprintf(stderr, "[follower] talk: something to examine is in front: left to the game\n");
    return;
  }
  void* data = pokemonDataBiosGetPtr(static_cast<uint16_t>(species));
  uint32_t voice = data != nullptr ? (pokemonDataBiosGetVoice(data) & 0xFFFF) : 0;
  const bool fallback = voice == 0;
  if (fallback) {
    void* ev = pokemonDataBiosGetPtr(kTalkEevee);
    voice = ev != nullptr ? (pokemonDataBiosGetVoice(ev) & 0xFFFF) : 0;
  }
  if (voice != 0) GSsndPlayNow(voice);
  xd::puppet::React(h);
  sTalkLine = sTalkText;
  const std::string name = xd::starter::SpeciesName(static_cast<uint32_t>(species));
  for (size_t at = sTalkLine.find("{name}"); at != std::string::npos; at = sTalkLine.find("{name}", at + name.size())) sTalkLine.replace(at, 6, name);
  std::fprintf(stderr, "[follower] talk: species %d cry %u played%s (hero %.1f units away, %.0f degrees off)\n", species, voice,
               fallback ? " (no cry of its own: Eevee's)" : "", dist, off * 57.29578f);
  if (!xd::realwin::Ready()) {
    if (PortMenu_Open(&kTalkPage)) sTalkState = Talk::Shown, sTalkCursor = 0;
    return;
  }
  xd::realwin::HoldHero(true);
  const int32_t from = pokecoloFrameCounter;
  int32_t seen = from, passes = 0;
  for (;;) {
    GSthreadSwitch();
    if (pokecoloFrameCounter == seen) continue;
    seen = pokecoloFrameCounter, passes++;
    if ((passes >= 8 && GSsndGetStatus(voice) != 2) || passes >= 75) break;
  }
  std::fprintf(stderr, "[follower] talk: message \"%s\" in the game's own window after %d frames (game frame %d)\n", sTalkLine.c_str(), passes, pokecoloFrameCounter);
  const std::vector<std::string> rows{engine::i18n::Tr("Stay out"), engine::i18n::Tr("Come back")};
  const int answer = xd::realwin::Choose(xd::realwin::Win::Field, sTalkLine, rows, 0, true);
  xd::realwin::HoldHero(false);
  sTalkRecall = answer == 1;
  std::fprintf(stderr, "[follower] talk: \"%s\" chosen (game frame %d)\n", answer == 1 ? "Come back" : answer == -2 ? "Stay out (B)" : "Stay out", pokecoloFrameCounter);
  std::fprintf(stderr, "[follower] talk: message closed\n");
  seen = pokecoloFrameCounter;
  while (pokecoloFrameCounter == seen) GSthreadSwitch();
}

std::atomic<uint32_t> sKeyFlip{0};
uint32_t sKeySeen = 0;
bool sRecalling = false;
int sFar = 0;
struct Trail { GSvec p[16]; int n = 0, next = 0; } sTrail;
constexpr char kAwayName[] = "follower.away";
int32_t sReadyFloor = -1;
constexpr char kPickName[] = "follower.pick";
int sMenuAction = 0;
uint32_t sMenuPid = 0;
int sMenuSpecies = 0;
int sSwapTo = 0;
size_t sReplayNext = 0;

bool Away() { return sSlot != 0 && !sMod.empty() && xd::scriptext::Values().Get(sMod, kAwayName) != 0; }
void SetAway(bool away) {
  std::string why;
  if (!sMod.empty() && !xd::scriptext::Values().Set(sMod, kAwayName, away ? 1 : 0, why)) std::fprintf(stderr, "[follower] could not keep \"in its ball\": %s\n", why.c_str());
}
void* PartyPokemon(int slot) {
  if (slot < 0 || slot > 5) return nullptr;
  void* p = reinterpret_cast<void*>(heroGetStatus(nullptr, 3, static_cast<uint16_t>(slot)));
  return p != nullptr && (pokemonBiosGetPokemonDataId(p) & 0xFFFF) != 0 ? p : nullptr;
}
uint32_t Pick() { return sMod.empty() ? 0 : static_cast<uint32_t>(xd::scriptext::Values().Get(sMod, kPickName)); }
void SetPick(uint32_t pid) {
  std::string why;
  if (!sMod.empty() && !xd::scriptext::Values().Set(sMod, kPickName, static_cast<int64_t>(pid), why)) std::fprintf(stderr, "[follower] could not keep the choice: %s\n", why.c_str());
}
int FollowerPartySlot() {
  const uint32_t pick = Pick();
  if (pick != 0)
    for (int i = 0; i < 6; i++)
      if (void* p = PartyPokemon(i); p != nullptr && pokemonBiosGetRnd(p) == pick) return i;
  for (int i = 0; i < 6; i++)
    if (void* p = PartyPokemon(i); p != nullptr && static_cast<int>(pokemonBiosGetPokemonDataId(p) & 0xFFFF) == sPokemon) return i;
  return -1;
}
void TellBall() {
  const int slot = FollowerPartySlot();
  void* p = PartyPokemon(slot);
  xd::puppet::SetBallItem(p != nullptr ? pokemon_GetCatchBallId(p) : 0);
}
bool HeroAt(GSvec* pos, GSvec* rot) {
  uint32_t group = 0, id = 0;
  heroMoveGetResID(&group, &id, heroMoveGetLeader());
  auto* hero = static_cast<PeopleView*>(peopleGet(group, id));
  if (hero == nullptr || hero->model == nullptr) return false;
  GSmodelGetPosition(hero->model, pos);
  if (rot != nullptr) GSmodelGetRotation(hero->model, rot);
  return true;
}
GSvec BehindHero(const GSvec& h, const GSvec& hr) {
  for (int k = 1; k <= sTrail.n; k++) {
    const GSvec& q = sTrail.p[(sTrail.next - k + 16) % 16];
    const float dx = q.x - h.x, dz = q.z - h.z;
    if (dx * dx + dz * dz >= 10.0f * 10.0f) return q;
  }
  GSvec b = h;
  b.x -= 10.0f * std::sin(hr.y), b.z -= 10.0f * std::cos(hr.y);
  return b;
}
void PutBehindHero() {
  GSvec h{0, 0, 0}, hr{0, 0, 0};
  if (!HeroAt(&h, &hr)) return;
  GSvec b = BehindHero(h, hr);
  peopleSetPos(0, kRes[sSlot], &b);
  GSvec turn{0.0f, std::atan2(h.x - b.x, h.z - b.z), 0.0f};
  peopleSetRot(0, kRes[sSlot], &turn);
}
void BallSound(bool out) {
  if (!out) return;
  const int species = sPokemon;
  void* data = species > 0 ? pokemonDataBiosGetPtr(static_cast<uint16_t>(species)) : nullptr;
  uint32_t voice = data != nullptr ? (pokemonDataBiosGetVoice(data) & 0xFFFF) : 0;
  if (voice == 0) {
    void* ev = pokemonDataBiosGetPtr(kTalkEevee);
    voice = ev != nullptr ? (pokemonDataBiosGetVoice(ev) & 0xFFFF) : 0;
  }
  if (voice != 0) GSsndPlayNow(voice);
}
void SendOutNow() {
  if (const int story = StoryFollower(); story != 0) {
    std::fprintf(stderr, "[follower] out: the story has follower %d now: it stays in its ball\n", story);
    return;
  }
  if (const int free = FreeSlot(sSlot); free != sSlot) {
    if (free == 0) {
      std::fprintf(stderr, "[follower] out: this room uses every follower place's person itself: species %d stays in its ball here\n", sPokemon);
      return;
    }
    std::fprintf(stderr, "[follower] out: this room uses place %d's person itself: place %d is taken instead\n", sSlot, free);
    sSlot = free;
  }
  Join(sSlot, sObj, sPokemon > 0);
  PutBehindHero();
  SetAway(false);
  TellBall();
  xd::puppet::Start(sPokemon);
  xd::puppet::SendOut(true);
  sFar = 0;
  std::fprintf(stderr, "[follower] out: species %d comes out of its ball (frame flip %u)\n", sPokemon, PortVI_GetFlipCount());
}

extern "C" void PortXD_FollowerKeyFrame(void) {
  if (PortSpeedups_FollowerPresses() > 0 && sSlot != 0) sKeyFlip.store(PortVI_GetFlipCount() | 1u);
  static const bool seenLog = std::getenv("XD_FOLLOWER_SEEN_LOG") != nullptr;
  if (!seenLog) return;
  static bool told = false;
  if (!told) told = true, std::fprintf(stderr, "[follower] seen check on: the slot's person must never be drawn under a Pokemon follower\n");
  if (sSlot == 0) return;
  if (GSfloorGetCurrent() != sReadyFloor) return;
  for (int m = 1; m <= 3; m++) {
    static int32_t hiddenPass[4] = {-100, -100, -100, -100};
    auto* q = (RoomMask() & (1u << m)) != 0 ? static_cast<PeopleView*>(peopleGet(0, kRes[m])) : nullptr;
    if (q == nullptr || q->model == nullptr || q->unkD == 0 || GSmodelGetVisibility(q->model) != 0) {
      hiddenPass[m] = -100;
      continue;
    }
    if (hiddenPass[m] < 0) hiddenPass[m] = pokecoloFrameCounter;
    if (hiddenPass[m] == pokecoloFrameCounter) continue;
    static uint32_t unseen = 0;
    if (unseen++ % 30 == 0)
      std::fprintf(stderr, "[follower] unseen: place %d's person (model 0x%08X) is this room's own but not drawn, video field %u\n", m, q->objID, PortVI_GetFlipCount());
  }
  if (!Ours()) return;
  auto* p = static_cast<PeopleView*>(peopleGet(0, kRes[sSlot]));
  static int32_t lastPass = -100;
  if (p == nullptr || p->model == nullptr || p->unkD == 0 || GSmodelGetVisibility(p->model) == 0) {
    lastPass = -100;
    return;
  }
  const int32_t pass = pokecoloFrameCounter;
  const bool again = lastPass >= 0 && pass != lastPass;
  if (pass != lastPass && lastPass < 0) lastPass = pass;
  if (!again) return;
  static uint32_t seen = 0;
  if (seen++ % 30 == 0)
    std::fprintf(stderr, "[follower] seen: the slot's person (model 0x%08X) is drawn in place of the Pokemon at video field %u (%u fields so far)\n", p->objID,
                 PortVI_GetFlipCount(), seen);
}

void ControlFrame() {
  if (xd::puppet::TakeCry()) BallSound(true);
  if (sSlot == 0 || sDefer || sPokemon <= 0 || xd::player2::Member() == sSlot) return;
  GSvec h{0, 0, 0}, hr{0, 0, 0};
  const bool hero = HeroAt(&h, &hr);
  if (hero) {
    const GSvec& last = sTrail.p[(sTrail.next + 15) % 16];
    if (sTrail.n == 0 || (h.x - last.x) * (h.x - last.x) + (h.z - last.z) * (h.z - last.z) > 1.0f) {
      sTrail.p[sTrail.next] = h, sTrail.next = (sTrail.next + 1) % 16;
      if (sTrail.n < 16) sTrail.n++;
    }
  }
  bool press = false, fromReplay = false;
  int replaying = 0;
  uint32_t lineFrame = 0;
  const char* line = PortInput_ReplayFollowerAt(sReplayNext, &lineFrame, &replaying);
  if (replaying != 0) {
    if (line != nullptr && PortVI_GetFlipCount() >= lineFrame && !sRecalling && !xd::puppet::BallBusy()) {
      sReplayNext++;
      press = fromReplay = true;
      std::fprintf(stderr, "[follower] replay: the recording's FOLLOWER %s (frame %u) at frame %u\n", line, lineFrame, PortVI_GetFlipCount());
    }
    sKeySeen = sKeyFlip.load(), sTalkRecall = false;
  } else {
    if (const uint32_t k = sKeyFlip.load(); k != 0 && k != sKeySeen) {
      sKeySeen = k;
      press = PortVI_GetFlipCount() - k < 20;
    }
    if (sTalkRecall) {
      sTalkRecall = false;
      if (!Away() && !sRecalling) press = true;
    }
  }
  if (sRecalling) {
    if (xd::puppet::RecallDone()) {
      sRecalling = false;
      xd::puppet::Stop();
      LeaveSlot(sSlot);
      SetAway(true);
      std::fprintf(stderr, "[follower] back: species %d is in its ball\n", sPokemon);
      if (sSwapTo > 0) {
        sPokemon = sSwapTo, sSwapTo = 0;
        SendOutNow();
      }
    }
    return;
  }
  if (sMenuAction != 0 && !press && !xd::puppet::BallBusy()) {
    const int act = sMenuAction;
    sMenuAction = 0;
    if (act == 2) {
      if (!Away()) press = true;
    } else {
      SetPick(sMenuPid);
      std::fprintf(stderr, "[follower] menu: FOLLOW on species %d (now %d, %s)\n", sMenuSpecies, sPokemon, Away() ? "in its ball" : "out");
      if (Away()) {
        sPokemon = sMenuSpecies;
        SendOutNow();
        return;
      }
      if (sMenuSpecies != sPokemon && MineShown()) {
        sSwapTo = sMenuSpecies;
        TellBall();
        sRecalling = true;
        xd::puppet::Recall();
        std::fprintf(stderr, "[follower] back: species %d goes back into its ball for species %d (frame flip %u)\n", sPokemon, sSwapTo, PortVI_GetFlipCount());
        return;
      }
      if (sMenuSpecies != sPokemon) {
        sPokemon = sMenuSpecies;
        xd::puppet::Stop();
        xd::puppet::Start(sPokemon);
      }
      return;
    }
  }
  if (press && !xd::puppet::BallBusy()) {
    if (Away()) {
      if (!fromReplay) PortInput_FollowerNote("out");
      SendOutNow();
    } else if (MineShown()) {
      if (!fromReplay) PortInput_FollowerNote("back");
      TellBall();
      sRecalling = true;
      xd::puppet::Recall();
      std::fprintf(stderr, "[follower] back: species %d goes back into its ball (frame flip %u)\n", sPokemon, PortVI_GetFlipCount());
    }
    return;
  }
  if (Away() || !MineShown()) return;
  peopleSetCollision(0, kRes[sSlot], 0);
  GSvec f{0, 0, 0};
  peopleGetPos(0, kRes[sSlot], &f);
  const float dx = f.x - h.x, dz = f.z - h.z;
  sFar = hero && dx * dx + dz * dz > 48.0f * 48.0f && !xd::puppet::BallBusy() ? sFar + 1 : 0;
  if (sFar >= 30 && !xd::puppet::BallBusy()) {
    sFar = 0;
    PutBehindHero();
    xd::puppet::SendOut(false);
    std::fprintf(stderr, "[follower] caught up: species %d was %.0f units behind; put back on the hero's path\n", sPokemon, std::sqrt(dx * dx + dz * dz));
  }
}

void CompanionStart(const std::string& mod, int species) {
  if (species <= 0 || xd::scriptext::Values().Get(mod, kAwayName) != 0) return;
  if (sComp == species && sCompMod == mod) return;
  sComp = species, sCompMod = mod, sCompTrail.clear();
  xd::puppet::Start(species);
  xd::player2::WantTick();
  std::fprintf(stderr, "[follower] companion: species %d walks behind the story's partner (mod %s)\n", species, mod.c_str());
}

void StoryTakes(uint8_t id) {
  if (id != 0 && sP2Slot != 0) {
    std::fprintf(stderr, "[follower] the story puts partner %d in; Player 2 (place %d) steps aside\n", id, sP2Slot);
    sP2Slot = 0, sP2Obj = 0, sP2Row = 0, sP2Defer = false;
  }
  if (id == 0 || sSlot == 0) return;
  const bool pokemon = sPokemon > 0 && !Away();
  std::fprintf(stderr, "[follower] the story puts partner %d in; the mod's follower (slot %d%s) steps aside\n", id, sSlot, pokemon ? ", a Pokemon" : "");
  const int species = sPokemon;
  const std::string mod = sMod;
  if (sSlot != id && (RoomMask() & (1u << sSlot)) == 0 && xd::player2::Member() != sSlot) Release(sSlot, false);
  sDefer = false, sRecalling = false;
  sSlot = 0, sObj = 0;
  sCompUnhide = pokemon;
  if (pokemon) CompanionStart(mod, species);
  else xd::puppet::Stop(), sPokemon = 0;
}

void CompanionFrame() {
  const int story = StoryFollower();
  if (story < 1 || story > 3) {
    const int species = sComp;
    const std::string mod = sCompMod;
    sComp = 0, sCompMod.clear(), sCompTrail.clear();
    xd::puppet::Stop();
    if (GSfloorGetCurrent() > 0 && Hero::getHeroPtr() != nullptr && !xd::player2::Settling()) {
      std::string why;
      std::fprintf(stderr, "[follower] companion: the story's partner is gone: species %d takes the follower place\n", species);
      SetSlotImpl(mod, 1, 2, why, species, true);
    }
    return;
  }
  auto* person = static_cast<PeopleView*>(peopleGet(0, kRes[story]));
  if (person == nullptr || person->model == nullptr || !xd::puppet::Wanted()) return;
  if (sCompUnhide && person->unkD != 0) GSmodelSetVisibility(person->model, 1), sCompUnhide = false;
  GSvec at{0, 0, 0}, h{0, 0, 0};
  GSmodelGetPosition(person->model, &at);
  const bool hero = HeroAt(&h, nullptr);
  if (!sCompTrail.empty()) {
    const GSvec& last = sCompTrail.back();
    const float dx = at.x - last.x, dz = at.z - last.z;
    if (dx * dx + dz * dz > 80.0f * 80.0f) sCompTrail.clear();
  }
  if (sCompTrail.empty()) {
    float dx = hero ? at.x - h.x : 0.0f, dz = hero ? at.z - h.z : -1.0f;
    float len = std::sqrt(dx * dx + dz * dz);
    if (len < 0.5f) dx = 0.0f, dz = -1.0f, len = 1.0f;
    for (int k = 15; k >= 0; k--) sCompTrail.push_back({at.x + dx / len * static_cast<float>(k), at.y, at.z + dz / len * static_cast<float>(k)});
  } else {
    const GSvec& last = sCompTrail.back();
    if ((at.x - last.x) * (at.x - last.x) + (at.z - last.z) * (at.z - last.z) > 1.0f) {
      sCompTrail.push_back(at);
      if (sCompTrail.size() > 64) sCompTrail.erase(sCompTrail.begin());
    }
  }
  constexpr float kBehind = 14.0f;
  GSvec target = sCompTrail.front();
  GSvec from = at, nearer = at;
  float used = 0.0f;
  for (size_t i = sCompTrail.size(); i-- > 0;) {
    const GSvec& q = sCompTrail[i];
    const float seg = std::sqrt((from.x - q.x) * (from.x - q.x) + (from.z - q.z) * (from.z - q.z));
    if (used + seg >= kBehind) {
      const float t = seg > 0.0001f ? (kBehind - used) / seg : 0.0f;
      target = {from.x + (q.x - from.x) * t, from.y + (q.y - from.y) * t, from.z + (q.z - from.z) * t};
      nearer = from;
      break;
    }
    used += seg;
    from = q;
  }
  GSvec rot{0, 0, 0};
  if (nearer.x != target.x || nearer.z != target.z) rot.y = std::atan2(nearer.x - target.x, nearer.z - target.z);
  xd::puppet::Frame(target, rot, person->unkD != 0);
}

int P2Place() { return sP2Slot != 0 ? sP2Slot : xd::player2::Member(); }
int FreeSlot(int want) {
  const unsigned used = RoomMask();
  if (want >= 1 && want <= 3 && (used & (1u << want)) == 0 && (sP2Slot == 0 || want != sP2Slot)) return want;
  for (int m = 1; m <= 3; m++)
    if ((used & (1u << m)) == 0 && m != P2Place()) return m;
  return 0;
}
void Release(int m, bool byRoom) {
  if (m < 1 || m > 3) return;
  const uint32_t own = sOwnModel[m] != 0 ? sOwnModel[m] : kRetailModel[m];
  auto* p = static_cast<PeopleView*>(peopleGet(0, kRes[m]));
  if (p == nullptr) return;
  if (p->objID != own) {
    const uint32_t old = KeepSharedModel(m, own);
    peopleReadObject(0, kRes[m], own);
    CheckModelHeld(old, "a place given back");
  }
  p = static_cast<PeopleView*>(peopleGet(0, kRes[m]));
  if (p != nullptr && p->model != nullptr) GSmodelSetVisibility(p->model, 1);
  peopleSetCollision(0, kRes[m], 1);
  if (!byRoom) peopleSetDisp(0, kRes[m], 0);
}
void StepAside(int m) {
  GSvec at{0, 0, 0}, rot{0, 0, 0};
  peopleGetPos(0, kRes[m], &at);
  if (auto* p = static_cast<PeopleView*>(peopleGet(0, kRes[m])); p != nullptr && p->model != nullptr) GSmodelGetRotation(p->model, &rot);
  Hero* hero = Hero::getHeroPtr();
  if (heroGetFollower() == m || (hero != nullptr && hero->getFollowerID() == m) || (sP2Slot != 0 && m != sP2Slot && m == sSlot)) LeaveSlot(m);
  Release(m, true);
  if (sDefer) {
    std::fprintf(stderr, "[follower] place %d is this room's own person: the waiting follower joins at another place\n", m);
    return;
  }
  if (sPokemon <= 0 || Away()) {
    std::fprintf(stderr, "[follower] place %d is this room's own person: given back (the follower is in its ball)\n", m);
    return;
  }
  const int free = FreeSlot(m);
  if (free == 0) {
    xd::puppet::Stop();
    std::fprintf(stderr, "[follower] place %d is this room's own person and no other place is free: species %d is not shown in this room\n", m, sPokemon);
    return;
  }
  sSlot = free;
  Join(free, sObj, true);
  peopleSetPos(0, kRes[free], &at);
  peopleSetRot(0, kRes[free], &rot);
  std::fprintf(stderr, "[follower] place %d is this room's own person: species %d walks on at place %d\n", m, sPokemon, free);
}
void ScriptTouch(int32_t group, int32_t id, int show, const GSvec* at) {
  if (group != 0) return;
  const int m = id == 0x65 ? 1 : id == 0x68 ? 2 : id == 0x69 ? 3 : 0;
  if (m == 0) return;
  const int32_t floor = GSfloorGetCurrent();
  if (floor != sUseFloor) sUseFloor = floor, sUseMask = 0;
  static const bool log = std::getenv("XD_FOLLOWER_ROOM_LOG") != nullptr;
  if (log) {
    Hero* hero = Hero::getHeroPtr();
    char where[64] = "";
    if (at != nullptr) std::snprintf(where, sizeof where, " at %.1f %.1f %.1f", at->x, at->y, at->z);
    std::fprintf(stderr, "[follower] room 0x%03X script: person %d %s%s (game frame %d; shown follower %d, record %d, story %d, mod place %d)\n", floor, m,
                 show == 0 ? "hidden" : show == 1 ? "shown" : "placed", where, pokecoloFrameCounter, heroGetFollower(),
                 hero != nullptr ? hero->getFollowerID() : -1, StoryFollower(), sSlot);
  }
  const unsigned bit = 1u << m;
  if (show == 0) {
    sUseMask &= ~bit;
    return;
  }
  if ((sUseMask & bit) != 0 || StoryFollower() != 0) return;
  sUseMask |= bit;
  if (sSlot != m || xd::player2::Member() == m) return;
  std::fprintf(stderr, "[follower] room 0x%03X: the room's script %s place %d's person itself (game frame %d)\n", floor, show == 1 ? "shows" : "places", m,
               pokecoloFrameCounter);
  StepAside(m);
}

int32_t sPuppetPass = -100;
int32_t sKeeperPass = -100;
bool KeeperOn() {
  static const bool on = [] { const char* e = std::getenv("XD_FOLLOWER_KEEPER"); return e == nullptr || std::strcmp(e, "0") != 0; }();
  return on;
}
int KeptSpecies() { return sSlot == 0 ? 0 : sPokemon > 0 ? sPokemon : sDefer ? dSpecies : 0; }
bool Ours() {
  if (sSlot == 0 || (RoomMask() & (1u << sSlot)) != 0) return false;
  if (sDefer) return dSpecies > 0;
  return sPokemon > 0 && !Away();
}
void KeeperPass() {
  if (!Ours()) return;
  auto* p = static_cast<PeopleView*>(peopleGet(0, kRes[sSlot]));
  if (p == nullptr || p->model == nullptr) return;
  if (GSmodelGetVisibility(p->model) != 0) {
    static int32_t lastNote = -1000;
    if (pokecoloFrameCounter - lastNote > 300)
      std::fprintf(stderr, "[follower] keeper: the slot's person (model 0x%08X) was shown by the game at game frame %d: hidden (the Pokemon is drawn there)\n", p->objID, pokecoloFrameCounter);
    lastNote = pokecoloFrameCounter;
    GSmodelSetVisibility(p->model, 0);
  }
  if (pokecoloFrameCounter - sPuppetPass < 2 || !xd::puppet::Wanted() || fightIsFight() != 0) return;
  GSvec pos{0, 0, 0}, rot{0, 0, 0};
  GSmodelGetPosition(p->model, &pos);
  GSmodelGetRotation(p->model, &rot);
  xd::puppet::Frame(pos, rot, p->unkD != 0);
}
void KeeperThread() {
  std::fprintf(stderr, "[follower] keeper: on for this room (game frame %d)\n", pokecoloFrameCounter);
  for (;;) {
    if (pokecoloFrameCounter != sKeeperPass) {
      sKeeperPass = pokecoloFrameCounter;
      KeeperPass();
    }
    GSthreadSwitch();
  }
}
void EnsureKeeper(bool room) {
  if (!KeeperOn() || KeptSpecies() <= 0) return;
  if (!room && sKeeperPass >= 0 && pokecoloFrameCounter - sKeeperPass <= 2) return;
  sKeeperPass = pokecoloFrameCounter;
  void* t = GSthreadCreate(1, static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), 0x4000, 1, 1, reinterpret_cast<void*>(&KeeperThread));
  if (t != nullptr) GSthreadSetName(t, "follower keeper");
  else std::fprintf(stderr, "[follower] keeper: no game task could be made\n");
}

std::vector<GSvec> sBesideTrail;
void BesideFrame() {
  if (sP2Slot == 0 || sSlot == 0 || sSlot == sP2Slot || heroGetFollower() == sSlot || !MineShown() || Away() || xd::puppet::BallBusy()) return;
  if (fightIsFight() != 0) return;
  GSvec h{0, 0, 0};
  if (!HeroAt(&h, nullptr)) return;
  if (!sBesideTrail.empty()) {
    const GSvec& last = sBesideTrail.back();
    const float dx = h.x - last.x, dz = h.z - last.z;
    if (dx * dx + dz * dz > 80.0f * 80.0f) sBesideTrail.clear();
  }
  if (sBesideTrail.empty()) {
    GSvec at{0, 0, 0};
    peopleGetPos(0, kRes[sSlot], &at);
    float dx = at.x - h.x, dz = at.z - h.z;
    float len = std::sqrt(dx * dx + dz * dz);
    if (len < 0.5f || len > 48.0f) dx = 0.0f, dz = -1.0f, len = 1.0f;
    const int n = static_cast<int>(std::min(len, 22.0f));
    for (int k = n; k >= 0; k--) sBesideTrail.push_back({h.x + dx / len * static_cast<float>(k), h.y, h.z + dz / len * static_cast<float>(k)});
    return;
  }
  const GSvec& last = sBesideTrail.back();
  if ((h.x - last.x) * (h.x - last.x) + (h.z - last.z) * (h.z - last.z) <= 1.0f) return;
  sBesideTrail.push_back(h);
  if (sBesideTrail.size() > 64) sBesideTrail.erase(sBesideTrail.begin());
  constexpr float kBehind = 22.0f;
  GSvec target = sBesideTrail.front();
  GSvec from = h, nearer = h;
  float used = 0.0f;
  for (size_t i = sBesideTrail.size(); i-- > 0;) {
    const GSvec& q = sBesideTrail[i];
    const float seg = std::sqrt((from.x - q.x) * (from.x - q.x) + (from.z - q.z) * (from.z - q.z));
    if (used + seg >= kBehind) {
      const float t = seg > 0.0001f ? (kBehind - used) / seg : 0.0f;
      target = {from.x + (q.x - from.x) * t, from.y + (q.y - from.y) * t, from.z + (q.z - from.z) * t};
      nearer = from;
      break;
    }
    used += seg;
    from = q;
  }
  peopleSetPos(0, kRes[sSlot], &target);
  if (nearer.x != target.x || nearer.z != target.z) {
    GSvec turn{0.0f, std::atan2(nearer.x - target.x, nearer.z - target.z), 0.0f};
    peopleSetRot(0, kRes[sSlot], &turn);
  }
}

void PuppetFrame() {
  ControlFrame();
  BesideFrame();
  if (sSlot == 0 && sComp > 0) return CompanionFrame();
  static const bool trace = std::getenv("XD_PUPPET_TRACE") != nullptr;
  if (sPokemon <= 0 || sSlot == 0 || !xd::puppet::Wanted() || (RoomMask() & (1u << sSlot)) != 0) {
    if (trace) std::fprintf(stderr, "[follower] trace flip %u: species %d slot %d wanted %d\n", PortVI_GetFlipCount(), sPokemon, sSlot, xd::puppet::Wanted() ? 1 : 0);
    return;
  }
  auto* p = static_cast<PeopleView*>(peopleGet(0, kRes[sSlot]));
  if (p == nullptr || p->model == nullptr) {
    if (trace) std::fprintf(stderr, "[follower] trace flip %u: no person\n", PortVI_GetFlipCount());
    return;
  }
  if (trace) std::fprintf(stderr, "[follower] trace flip %u: frame\n", PortVI_GetFlipCount());
  GSvec pos{0, 0, 0}, rot{0, 0, 0};
  if (GSvec at; xd::puppet::OutSpot(&at)) peopleSetPos(0, kRes[sSlot], &at);
  GSmodelGetPosition(p->model, &pos);
  GSmodelGetRotation(p->model, &rot);
  GSmodelSetVisibility(p->model, 0);
  xd::puppet::Frame(pos, rot, p->unkD != 0);
  sPuppetPass = pokecoloFrameCounter;
  EnsureKeeper(false);
  if (p->unkD != 0) TalkFrame(pos);
}

void RoomReady() {
  sReadyFloor = GSfloorGetCurrent();
  if (sReadyFloor != sUseFloor) sUseFloor = sReadyFloor, sUseMask = 0;
  sTrail = Trail{};
  sBesideTrail.clear();
  if (sRecalling) {
    sRecalling = false;
    const int to = sSwapTo;
    sSwapTo = 0;
    std::fprintf(stderr, "[follower] room change during the ball effect: the recall of species %d is finished here%s\n", sPokemon, to > 0 ? " (the swap goes on)" : "");
    if (to > 0) {
      sPokemon = to;
      xd::puppet::Stop();
      xd::puppet::Start(sPokemon);
    } else if (sSlot != 0) {
      xd::puppet::Stop();
      LeaveSlot(sSlot);
      SetAway(true);
    }
  }
  EnsureKeeper(true);
}

void ApplyPending() {
  if (sP2Defer) {
    sP2Defer = false;
    if (const int story = StoryFollower(); story != 0) {
      std::fprintf(stderr, "[follower] Player 2: the story has follower %d now: Player 2 waits\n", story);
      sP2Slot = 0, sP2Obj = 0, sP2Row = 0;
    } else {
      JoinP2();
    }
  }
  if (!sDefer) return;
  sDefer = false;
  if (dSpecies > 0 && sSlot != 0 && Away()) {
    sPokemon = dSpecies;
    std::fprintf(stderr, "[script %s] follower_set: species %d stays in its ball\n", dMod.c_str(), dSpecies);
    return;
  }
  if (const int story = StoryFollower(); story != 0) {
    std::fprintf(stderr, "[script %s] follower_set: the story has follower %d now: left alone\n", dMod.c_str(), story);
    sSlot = 0;
    CompanionStart(dMod, dSpecies);
    return;
  }
  if (dMove) {
    const int free = FreeSlot(dSlot);
    if (free == 0) {
      sPokemon = dSpecies;
      xd::puppet::Stop();
      std::fprintf(stderr, "[script %s] follower_set: this room uses every follower place's person itself: species %d is not shown here\n", dMod.c_str(), dSpecies);
      return;
    }
    if (free != dSlot) std::fprintf(stderr, "[script %s] follower_set: this room uses place %d's person itself: place %d is taken instead\n", dMod.c_str(), dSlot, free);
    dSlot = free, sSlot = free;
  }
  Join(dSlot, dObj, dSpecies > 0);
  sPokemon = dSpecies;
  if (dSpecies > 0) xd::puppet::Start(dSpecies); else xd::puppet::Stop();
}

void KeepBeside();
void ClearSlot(const std::string&);
bool PutLookBack(const char* when) {
  if (sP2Slot == 0 || sP2Defer || StoryFollower() != 0 || heroGetFollower() != sP2Slot) return false;
  auto* p = static_cast<PeopleView*>(peopleGet(0, kRes[sP2Slot]));
  if (p == nullptr || p->objID == sP2Obj) return false;
  const uint32_t had = p->objID;
  const uint32_t old = KeepSharedModel(sP2Slot, sP2Obj);
  peopleReadObject(0, kRes[sP2Slot], sP2Obj);
  CheckModelHeld(old, "Player 2's look again");
  Hero* hero = Hero::getHeroPtr();
  if (hero != nullptr) hero->setFollowerObjID(sP2Obj);
  std::fprintf(stderr, "[player2] look kept%s: place %d has the model of people row %d again (the room had put 0x%08X in)\n", when, sP2Slot, sP2Row, had);
  return true;
}
void PutLookBackAtRoomReady() { PutLookBack(" at once (the room was just made)"); }
void Reapply() {
  if (sP2Slot != 0) {
    if (sP2Defer || StoryFollower() != 0) return;
    if (heroGetFollower() != sP2Slot) {
      JoinP2();
    } else {
      PutLookBack("");
    }
    KeepBeside();
    return;
  }
  if (sSlot == 0 || sDefer || heroGetFollower() == sSlot || (sPokemon > 0 && Away())) return;
  if (const int story = StoryFollower(); story != 0) return;
  Join(sSlot, sObj, sPokemon > 0);
}

void KeepBeside() {
  if (sP2Slot == 0 || sP2Defer || sSlot == 0 || sSlot == sP2Slot || sDefer || sRecalling || (sPokemon > 0 && Away())) return;
  if ((RoomMask() & (1u << sSlot)) != 0 || StoryFollower() != 0 || heroGetFollower() != sP2Slot) return;
  if (auto* p = static_cast<PeopleView*>(peopleGet(0, kRes[sSlot])); p == nullptr || (MineShown() && p->objID == sObj && !heroMoveIsMember(sSlot))) return;
  static int32_t last = -1000;
  if (pokecoloFrameCounter - last < 30) return;
  last = pokecoloFrameCounter;
  Join(sSlot, sObj, sPokemon > 0);
}

void ClearPlayer2(const std::string& mod) {
  if (sP2Slot == 0) return ClearSlot(mod);
  const int had = sP2Slot;
  sP2Slot = 0, sP2Obj = 0, sP2Row = 0, sP2Defer = false;
  heroSetFollowerWithID(0, 0);
  Release(had, false);
  if (sSlot != 0 && !sDefer && !(sPokemon > 0 && Away()) && StoryFollower() == 0) Join(sSlot, sObj, sPokemon > 0);
}

void ClearSlot(const std::string&) {
  sComp = 0, sCompMod.clear(), sCompTrail.clear();
  sDefer = false, sRecalling = false;
  xd::puppet::Stop(), sPokemon = 0;
  heroSetFollowerWithID(0, 0);
  sSlot = 0, sObj = 0;
}

Value ApiSet(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  int row = 0, species = 0;
  if (args.size() != 2 || args[0].kind != Value::Kind::Int || !ParseModel(args[1], row, species)) {
    error = "follower_set(slot, model): slot 1 to 3 and a row of the people table, or {pokemon = species} (follower_set(1, 10), follower_set(1, {pokemon = SPECIES.EEVEE}))";
    return Value();
  }
  std::string why;
  const int slot = static_cast<int>(args[0].integer);
  sTalk = false, sTalkText.clear();
  if (args[1].kind == Value::Kind::Table && species > 0) {
    for (size_t i = 0; i < args[1].fieldNames.size() && i < args[1].fieldValues.size(); i++) {
      if (args[1].fieldNames[i] != "talk") continue;
      const Value& t = args[1].fieldValues[i];
      if (t.kind == Value::Kind::Bool && t.boolean) sTalk = true, sTalkText = "{name} looks happy!";
      if (t.kind == Value::Kind::String && !t.text.empty()) sTalk = true, sTalkText = t.text.substr(0, 80);
    }
  }
  if (species > 0 && slot >= 1 && slot <= 3 && xd::scriptext::Values().Get(mod, kAwayName) != 0 && GSfloorGetCurrent() > 0 && StoryFollower() == 0) {
    void* info = peopleInfoBiosGetPtrFromIndex(static_cast<uint32_t>(row));
    const uint32_t obj = info != nullptr ? peopleInfoBiosGetModelResID(info) : 0;
    if (obj != 0) {
      if (slot != sP2Slot && (heroGetFollower() == slot || (sP2Slot != 0 && slot == sSlot && MineShown()))) LeaveSlot(slot);
      xd::puppet::Stop();
      sSlot = slot, sObj = obj, sMod = mod, sPokemon = species, sDefer = false, SaveHooksOn();
      xd::player2::WantTick();
      std::fprintf(stderr, "[script %s] follower_set: species %d is in its ball (the follower key brings it out)\n", mod.c_str(), species);
      return Result("away", slot);
    }
  }
  if (SetSlotImpl(mod, slot, row, why, species, species > 0) != 0) return Result(why.c_str(), why == "story" ? StoryFollower() : 0);
  if (why == "later") {
    if (species > 0) { if (!Away()) xd::puppet::Start(species); } else xd::puppet::Stop();
    std::fprintf(stderr, "[follower] room change: species %d is asked for at once (an older one's model is not drawn any more)\n", species);
  }
  EnsureKeeper(false);
  return Result(why == "later" ? "later" : "ok", sSlot);
}

Value ApiClear(const std::string& mod, const std::vector<Value>&, std::string&) {
  if (sSlot == 0) return Result("none");
  if (heroGetFollower() != 0 && heroGetFollower() != sSlot && (sP2Slot == 0 || heroGetFollower() != sP2Slot)) {
    std::fprintf(stderr, "[script %s] follower_clear: the story has taken the follower since; left alone\n", mod.c_str());
    sSlot = 0;
    return Result("story");
  }
  LeaveSlot(sSlot);
  std::fprintf(stderr, "[script %s] follower_clear: slot %d is free again\n", mod.c_str(), sSlot);
  sSlot = 0, sObj = 0;
  return Result("ok");
}

Value ApiGet(const std::string&, const std::vector<Value>&, std::string&) {
  Dump("follower_get");
  int shown = MineShown() ? sSlot : heroGetFollower();
  if (sP2Slot != 0 && shown == sP2Slot) shown = 0;
  Value v = Value::Table();
  const bool away = sPokemon > 0 && Away() && shown == 0;
  v.Set("slot", static_cast<int64_t>(shown)).Set("mine", static_cast<int64_t>(shown != 0 && shown == sSlot ? 1 : 0)).Set("pokemon", static_cast<int64_t>((shown != 0 && shown == sSlot) || away ? sPokemon : 0));
  v.Set("away", static_cast<int64_t>(away ? 1 : 0));
  int chosen = 0;
  if (const uint32_t pick = Pick(); pick != 0)
    for (int i = 0; i < 6; i++)
      if (void* p = PartyPokemon(i); p != nullptr && pokemonBiosGetRnd(p) == pick) chosen = static_cast<int>(pokemonBiosGetPokemonDataId(p) & 0xFFFF);
  v.Set("chosen", static_cast<int64_t>(chosen));
  return v;
}

void Reset() {
  xd::puppet::Stop(), sPokemon = 0;
  sTalk = false, sTalkText.clear(), sTalkState = Talk::Idle, sTalkRecall = false, sRecalling = false;
  sSlot = 0, sObj = 0, sMod.clear(), sSaved.taken = false;
  sP2Slot = 0, sP2Obj = 0, sP2Row = 0, sP2Defer = false;
  sComp = 0, sCompMod.clear(), sCompTrail.clear();
  sMenuAction = 0, sSwapTo = 0;
  PortXD_SaveBegin = nullptr, PortXD_SaveEnd = nullptr;
}

int MenuState(int partySlot) {
  if (sMod.empty() || sSlot == 0 || sPokemon <= 0) return 0;
  void* p = PartyPokemon(partySlot);
  if (p == nullptr) return 0;
  if (sMenuAction == 1) return pokemonBiosGetRnd(p) == sMenuPid ? 2 : 1;
  if (sMenuAction == 2) return 1;
  const bool out = !Away();
  return out && partySlot == FollowerPartySlot() ? 2 : 1;
}
void MenuChoice(int partySlot) {
  const int state = MenuState(partySlot);
  void* p = PartyPokemon(partySlot);
  if (state == 0 || p == nullptr) return;
  if (state == 2) {
    sMenuAction = 2;
  } else {
    sMenuAction = 1, sMenuPid = pokemonBiosGetRnd(p), sMenuSpecies = static_cast<int>(pokemonBiosGetPokemonDataId(p) & 0xFFFF);
  }
  std::fprintf(stderr, "[follower] menu: %s on party slot %d (species %d)\n", state == 2 ? "PUT AWAY" : "FOLLOW", partySlot + 1,
               static_cast<int>(pokemonBiosGetPokemonDataId(p) & 0xFFFF));
}

}

extern "C" void PortXD_StorySetFollowerWithID(uint8_t id, uint8_t variant) {
  xd::follower::StoryTakes(id);
  heroSetFollowerWithID(id, variant);
}
extern "C" void PortXD_StorySetFollower(uint32_t groupID, uint32_t resID, uint32_t objID) {
  xd::follower::StoryTakes(1);
  heroSetFollower(groupID, resID, objID);
}

extern "C" void peopleSetPosXYZ(int32_t group, int32_t id, float x, float y, float z);
extern "C" void PortXD_ScriptPeopleSetDisp(int32_t group, int32_t id, uint8_t disp) {
  xd::follower::ScriptTouch(group, id, disp != 0 ? 1 : 0, nullptr);
  peopleSetDisp(static_cast<uint32_t>(group), static_cast<uint32_t>(id), disp);
}
extern "C" void PortXD_ScriptPeopleSetPosXYZ(int32_t group, int32_t id, float x, float y, float z) {
  const GSvec at{x, y, z};
  xd::follower::ScriptTouch(group, id, 2, &at);
  peopleSetPosXYZ(group, id, x, y, z);
}
