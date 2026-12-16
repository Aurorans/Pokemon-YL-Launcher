#include "xd_mod_battle.h"
#include "xd_challenges.h"

#include "data/xd_battle_defs.h"
#include "xd_forms.h"
#include "xd_gen_rules.h"
#include "xd_gen4_abilities.h"
#include "xd_gen4_xg.h"
#include "xd_gen57.h"
#include "xd_hidden_ability.h"
#include "xd_held_items.h"
#include "xd_modern_types.h"
#include "xd_playthrough.h"
#include "xd_xg.h"
#include "xd_scripts.h"

#include <mod_layout.h>
#include <mods.h>
#include <script_names.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <i18n.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <filesystem>
#include <map>
#include <set>

extern "C" {
extern uint8_t ServerWork[8];
extern uint8_t* UserWork;
extern uint32_t ServerStatusFlag;
extern uint32_t pokemon_tokusei_data_number;
extern uint8_t pokemon_tokusei_data[];
uint32_t HSD_Rand(void);
int16_t wazaDB_GetIryoku(uint16_t waza);
uint8_t wazaDB_GetZokuseiDataId(uint16_t waza);
uint8_t wazaDB_GetDageki(uint16_t waza);
uint8_t wazaDB_GetRangeId(uint16_t waza);
void fightTrainer_SetOkaneBai(void* trainer, uint8_t value);
void* fightTrainerGetNamePtr(void* trainer);
uint16_t pokemon_GetNimbleness(void* pokemon);
uint8_t fightFloorIsLastActionFightOutPokemon(void* floor);
uint32_t fightOutPokemon_GetMyselfDamageAtkValue(void* fop);
uint32_t fightOutPokemon_GetMyselfDamageSpeValue(void* fop);
uint16_t PortXD_Gen4GetType(void* fop, uint8_t index);
uint8_t wazaDB_GetBouon(uint16_t waza);
uint8_t wazaDB_GetMajikku(uint16_t waza);
uint32_t wazaDB_GetAddFightKoukaAvg(uint16_t waza);
void* wazaDataBiosGetPtr(uint16_t index);
uint16_t wazaDB_GetSeqId(uint16_t waza);
int32_t wazaDB_GetPri(uint16_t waza);
uint16_t fightOutPokemonGetCmpNimblenessWazaDataId(void* fop);
void* fightTargetGetPtrAsNowFightType(uint32_t kind, uint32_t arg);
void* fightFloorGetFightOutBanmeToValidFightOutPokemon(void* floor, uint8_t banme);
uint16_t fightOutPokemon_GetUseWazaDataId(void* fop);
void* fightOutPokemon_GetFightWazaPtr(void* fop);
void* fightOutPokemonGetPokemonPtr(void* fop);
uint8_t fightOutPokemon_GetFightActionFlag(void* fop);
uint16_t fightOutPokemonGetTokuseiDataId(void* fop);
uint16_t fightOutPokemonGetSoubiItemDataId(void* fop);
uint16_t fightOutPokemonDoItemSoubi(void* fop, uint16_t item, uint8_t mode, uint8_t update);
uint8_t fightOutPokemonCheckFightOut(void* fop);
uint8_t fightOutPokemonIsHpMantan(void* fop);
uint8_t fightOutPokemonIsJoutaiNormal(void* fop);
uint8_t fightOutPokemonCheckWriteJoutaiDataId(void* fop, uint16_t id);
void fightOutPokemonWriteJoutaiDataId(void* fop, uint16_t id, uint32_t value);
void fightOutPokemonInitJoutaiDataId(void* fop, uint16_t id);
uint16_t fightOutPokemonGetZokuseiDataId(void* fop, uint8_t index);
uint8_t fightWaza_GetCritical(void* waza);
void fightWaza_SetCritical(void* waza, uint32_t value);
uint16_t fightOutPokemonMaxHpWaruValue(void* fop, uint8_t divisor);
uint8_t fightOutPokemon_GetPassPpdecFlag(void* fop);
uint8_t fightWazaIsHit(void* fw);
uint8_t fightSeqTameWazaCheck(uint16_t waza);
void fightWaza_SetDamage(void* fw, int32_t damage);
uint16_t pokemon_GetHp(void* pokemon);
uint16_t pokemon_GetMaxHp(void* pokemon);
void pokemon_SetHp(void* pokemon, uint16_t hp);
uint16_t zokuseiGetWazaJoutai(uint16_t wazaType, uint16_t defenderType);
uint32_t PortXD_Gen4WazaZokusei(void* fw);
uint32_t fightFloorGetNowTenkouDataId(void* floor, uint8_t now);
uint16_t fightFloor_GetTurnCount(void* floor);
uint8_t fightFloorCheckWriteJoutaiDataId(void* floor, uint16_t id);
void fightFloorWriteJoutaiDataId(void* floor, uint16_t id, uint16_t value);
uint8_t fightFloorIsJoutaiDataId(void* floor, uint16_t id);
void fightFloorInitJoutaiDataId(void* floor, uint16_t id);
void fightFloor_SetAttackPokemonPtr(void* floor, void* fop);
void fightFloor_SetAppointPokemonPtr(void* floor, void* fop);
uint16_t fightFloorGetFightOutPokemonPtrAry(void* floor, uint8_t fightOut, uint8_t mode, void* fop, void** ary);
uint8_t fightFloorLoopValidFightOutPokemon(void* floor, int32_t (*func)(void*, uint16_t, void*), void* data, uint8_t useAry);
uint8_t fightOutPokemonIsGcHeroFightOutPokemon(void* fop);
void fightSeq_CallWazaSeq(void* script);
void fightSeq_JumpWazaSeq(void* script);
void fightSeq_NextWazaSeq(int32_t size);
void* fightSeq_GetWazaSeq(void);
int32_t fightOutPokemonGetJoutaiMigawariHp(void*);
int32_t fightWaza_GetDamage(void*);
bool PortXD_BalloonAirborne(void*);
bool PortXD_HeldHealBlocked(void*);
void wazaSequenceSysFreeAllWaza(void);
void fightMsgctrlSetValue(int32_t id, uintptr_t value);
uint8_t fightSeqOpenMsg(uint32_t msg);
void fightMainWaitFrame(uint32_t frames);
void fightMenuCloseMsg(void);
uint32_t PortXD_SplitCheckDarkWaza(uint16_t waza);
int32_t PortXD_SplitTypeKind(int32_t type);
uint8_t pokemonBiosGetLevel(void* poke);
void PortXD_PokemonSetLevelStats(void* poke, uint8_t level);
uint32_t pokemon_GetExp(void* pokemon);
void pokemon_SetExp(void* pokemon, uint32_t exp);
uint32_t pokemonGetLevelToExp(void* pokemon, uint8_t level);
void* fightTrainerGetValidFightPokemonPtr(void* trainer, uint16_t index);
void* fightFloorGetFightOutPokemonPtrToFightTrainerPtr(void* floor, void* fightOutPokemon);
void* fightOutPokemon_GetMotoFightPokemonPtr(void* fop);
uint16_t pokemonBiosGetItemDataId(void* pokemon);
void pokemonBiosSetItemDataId(void* pokemon, uint16_t item);
int fightOutPokemon_GetIrekaetaFlag(void* fop);
void fightOutPokemonCreate(void* fop, void* fp, void* seq);
void fightOutPokemonDasuEffect(void* trainer, void* fop, uint8_t mode);
void* fightPokemon_GetPokemonBuffPtr(void* fp);
void fightPokemon_SetLevelUpFlag(void* fp, uint8_t flag);
void* fightPokemon_GetMotoPokemonPtr(void* fp);
void fightTrainerBackFightPokemonToTemotiPokemon(void* trainer, uint8_t restoreItem);
void* PortXD_GameAddress(uint32_t gcAddress);
void PortXD_AddScriptBlock(uint32_t gcAddress, void* bytes, uint32_t size);
uint16_t pokemonDB_GetWeight(uint32_t species);
uint16_t figthOutPokemonGetPokemonDataId(void* fop);
uint32_t fightOutPokemonGetNowNimbleness(void* fop, uint8_t useBadge, uint8_t weather, uint16_t rnd, void* hero);
uint8_t fightOutPokemonBiosGetAbicntPhyAtk(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntPhyDef(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntSpeAtk(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntSpeDef(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntNimbleness(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntAverage(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntAvoid(uint8_t* p);
void fightOutPokemonBiosSetAbicntPhyAtk(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntPhyDef(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntSpeDef(uint8_t* p, uint8_t v);
uint8_t fightOutPokemonIsJoutaiDataId(void* fop, uint16_t id);
void fightOutPokemonSetTokuseiDataId(void* fop, uint16_t id);
uint16_t pokemon_GetPhyAtk(void* pokemon);
uint16_t pokemon_GetPhyDef(void* pokemon);
uint16_t pokemon_GetSpeAtk(void* pokemon);
uint16_t pokemon_GetSpeDef(void* pokemon);
void WS_BADGECHECK(void);
void WS_GUARDCHECK(void);
void WS_CONDCHG(void);
void WS_CONDITION_CHECK(void);
void WS_KIZETSU(void);
void WS_CONDITION2_CHECK(void);
uint8_t wazaDB_GetMamoru(uint16_t waza);
void WS_TSUIKA_CHECK(void);
void WS_SIZENKAIHUKU(void);
uint16_t fightOutPokemon_GetUsedItemDataId(void* fop);
void fightFloor_SetDefPokemonAndAtkFightWazaTargetId(void* floor, void* fop);
void fightOutPokemonSetIdBuffJoutaiDataId(void* fop, uint16_t id, uint16_t value);
void WS_HENSHIN(void);
void WS_CHECK_TYPE(void);
uint8_t fightFloorCheckFightActionFightOutPokemonIrekaeSelect(void* floor, void* pokemon, void** out);
void WS_WAZAEND(void);
uint32_t fightFloor_GetEncountDataId(void* floor);
void* fightEncountDataBiosGetPtr(uint16_t id);
uint32_t fightEncountDataBiosGetFightKind(void* enc);
void fightWazaSetUseWazaStatus(void* fw, uint16_t waza);
void fightFloor_SetAttackPokemonFightWazaJoutaiDataId(uint32_t floor, uint32_t id);
void fightFloorSetFightResultId(void* floor, int result);
void* fightSeqSelectDefensePokemonPtr(void* atk, uint16_t waza, uint32_t type, uint32_t a, uint32_t b, uint32_t c, int32_t d);
uint8_t fightFloor_GetFightType(int32_t floor);
extern uint32_t ServerStatusFlag;
uint8_t fightOutPokemonIsZokuseiDataId(void* fop, uint16_t type);
const void* fightOutPokemonGetNamePtr(void* fop);
void* itemDataBiosGetPtr(uint16_t item);
uint32_t itemDataBiosGetName(void* data);
const uint16_t* GSmsgGetGSchar(uint32_t id);
void* pokemonTokuseiDataBiosGetPtr(uint16_t id);
uint32_t pokemonTokuseiDataBiosGetName(void* data);
void fightOutPokemonBiosSetAbicntSpeAtk(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntNimbleness(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntAverage(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntAvoid(uint8_t* p, uint8_t v);
char16_t* fightOutPokemonGetNicknamePtr(void* battler);
}

namespace xd::modbattle {
namespace {

namespace em = engine::mods;
namespace xb = xd::battle;

constexpr uint32_t kBank = 0x7D0u << 20;
constexpr uint32_t kAbilityText = 0x8000, kMessageText = 0xB000;
constexpr uint32_t kScriptBase = 0x8F002000u;
constexpr uint32_t kWazaEnd = 0x8041410Fu, kWazaEffectTbl = 0x80417EDFu, kPlainHit = 0x80414090u, kBatonPass = 0x80415722u;
constexpr uint32_t kWazaSinkuro = 0x80417C25u, kNoHit = 0x8041412Du, kFailedWithMessage = 0x80415C91u;
constexpr uint32_t kAmeukezara = 0x8041791Cu, kDokudoku = 0x804174FDu;
constexpr uint32_t kRain = 0x8041783Cu, kSand = 0x80417858u, kSun = 0x80417874u;
constexpr int kSlot = 163;
constexpr uint8_t kPortOp = 0x53, kPortMark = 0xF1;
enum : uint8_t { kCmdDispatch = 1, kCmdSetup = 2, kCmdAfter = 3, kCmdApply = 4, kCmdAbsorb = 5, kCmdForce = 6, kCmdVanish = 7, kCmdUnvanishA = 8, kCmdUnvanishB = 9, kCmdDance = 10, kCmdTraceStart = 11, kCmdTraceFail = 12, kCmdTraceEnd = 13, kCmdStrongSay = 14, kCmdImposterSay = 15 };
constexpr uint8_t kSelf = 0x40;
constexpr size_t kBlockSize = 0x2000;
constexpr uint32_t kOffDispatch = 0x000, kOffHit = 0x040, kOffHitSwitch = 0x120, kOffSelf = 0x200, kOffFoe = 0x240, kOffAbsorb = 0x280,
                   kOffHail = 0x2C0, kOffStrongMove = 0x2D0, kOffStrongSay = 0x2F0, kOffHitForce = 0x300, kOffFoeSwitch = 0x3A0, kOffScripts = 0x420;
constexpr uint16_t kTeleportMove = 100;
constexpr uint32_t kRoarSeq = 28;
constexpr int kMaxScripts = (kBlockSize - kOffScripts) / 0x40;
constexpr uint32_t kScriptBase2 = 0x8F004000u;
constexpr size_t kBlock2Size = 0x2000;
constexpr uint32_t kOff2Switch = 0x000, kOff2Dance = 0x0C0, kOff2Skip = 0x0F0, kOff2Fail = 0x0E0, kOff2Picture = 0x0D0, kOff2Charge = 0x100;
constexpr uint32_t kSkipScript = kScriptBase2 + kOff2Skip;
constexpr size_t kChargeStride = 0x300, kChargeCopy = 0x240;
constexpr size_t kVanishCopy = 0x13A;
constexpr int kMaxCharge = 8;

extern "C" void PortXD_SetStrongWinds(int on);
extern "C" void PortXD_RebuildBattlerModel(void* fop);
extern "C" void PortXD_SetCarried(void* target, void* carrier);
extern "C" void PortXD_ReleaseCarried(void* target);
extern "C" void PortXD_RebuildBattlerModel(void* fop);
extern "C" void PortXD_SetShownAs(void* fop, void* shownAs);

xb::Defs sDefs;
bool sLoaded = false;
uint64_t sDigest = 0;
std::map<int64_t, const xb::MoveDef*> sMoves;
const xb::AbilityDef* sAbility[256];
std::vector<std::string> sMessages;
std::map<const xb::Block*, int> sBlockScript;
int sFreeScript = 0;
uint8_t sScripts[kBlockSize];
uint8_t sScripts2[kBlock2Size];
bool sInstalled = false;
std::map<int64_t, int> sChargeIndex;
int sMsgDisabled = -1, sMsgTransformed = -1, sMsgIllusion = -1;
int sMsgTurboblaze = -1, sMsgTeravolt = -1;

void PutBe32(uint8_t* p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
uint32_t GetBe32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }
void Log(const char* what, const std::string& text) { std::fprintf(stderr, "[mod battle] %s%s\n", what, text.c_str()); }

struct Mon {
  void* fop = nullptr;
  int entry = 0;
  int type = -1;
  int type2 = -1;
  int protect = 0;
  bool berryNoted = false;
  uint16_t prevItem = 0;
  int charging = 0;
  bool heating = false;
  bool skyRefused = false;
  bool shellArmed = false, shellHit = false;
};
int WeightOf(void* fop);
void MvResetBattle();
void MvAteBerry(void* fop);
void MvNoteMove(void* user, uint16_t move);
void MvBeakBlast(void* fop);
void MvMoveEnded(void* attacker);
bool MvTryInstruct();
bool MvWonderRoom();
bool MvMagicRoom();
int MvTypeOverride(void* user, int type);
bool MvMinimizeBonus(void* defender, uint16_t waza);
int MvGambitHp(void* attacker, uint16_t waza);
uint32_t MvSpeed(void* fop, uint32_t speed);
int MvStopKind(void* mover, uint16_t move);
void MvForget(void* fop);
int MvGroundState(void* fop);
bool MvLaserFocused(void* fop);
int MvWeightLoss(void* fop);
void MvEndOfTurn();
Mon sMons[16];
int sStrong = 0;
void* sStrongHolder = nullptr;
bool sStrongWriting = false;
int sStrongEndSay = 0;
bool sWindWeakened = false;
int sStrongPendingSay = -1;
int sMsgStrongStart[7] = {-1, -1, -1, -1, -1, -1, -1}, sMsgStrongEnd[7] = {-1, -1, -1, -1, -1, -1, -1}, sMsgStrongBlock[7] = {-1, -1, -1, -1, -1, -1, -1};
int sMsgFizzle[3] = {-1, -1, -1}, sMsgWindWeakened = -1;
int sTerrain = 0;
int sTerrainEnd = -1;
xb::Absorb sImmune;
int sMsgImmune = -1;
std::map<std::pair<const xb::AbilityDef*, int>, int> sMsgDropBlock;
int sVeilEnd[2] = {-1, -1};
bool sWeb[2] = {false, false};
int sMsgVeil = -1, sMsgVeilEnd = -1, sMsgWeb = -1, sMsgWebHit = -1;
int sMsgTerrain[5] = {-1, -1, -1, -1, -1}, sMsgTerrainEnd[5] = {-1, -1, -1, -1, -1};
xb::Block sSpikyHurt;
xb::Block sDisguiseHurt;
xb::Block sLifeOrbHurt, sSludgeHeal, sSludgeHurt, sHelmetHurt;
int sBalloonPop = -1, sBalloonFloat = -1, sSash = -1;
void* sOrbUser = nullptr;
xb::Block sTerrainHeal;
std::vector<int> sFieldEnd;
int sLastTurn = -1;
int32_t sDealt = 0;
void* sDealtTo = nullptr;
uint8_t sDropBefore[7] = {};  bool sDropCheck = false;
void* sRepTarget = nullptr; uint8_t sRepBefore[7] = {};
void* sDropReact = nullptr;
const xb::AbilityDef* sAbsorbing = nullptr;
const xb::Absorb* sAbsorbEntry = nullptr;
void* sBounceFop = nullptr;
void* sPendingSwitch = nullptr;
uint16_t sDanceMove = 0;
bool sAnyAlly = false;
const char* const kAllyNames[] = {"Friend Guard", "Battery", "Telepathy", "Victory Star", "Sweet Veil", "Healer", "Receiver", "Power of Alchemy", "Aroma Veil", "Flower Veil", "Symbiosis"};
bool sPbSecond = false;
bool sPbNoSecond = false;
int sMsgHit2 = -1, sMsgHealer = -1, sMsgReceiver = -1, sMsgTelepathy = -1, sMsgAroma = -1, sMsgFlowerVeil = -1, sMsgSymbiosis = -1;
bool sSwitchFaithful = false;
void* sSwitchKeepAtk = nullptr;
void* sCorrode = nullptr;
bool sAnyUnnerve = false, sAnyWind = false, sAnyStrong = false, sAnyInfiltrator = false, sAnyDancer = false;
const xb::RuleSet* sRules = nullptr;
bool sRuleWeatherDone = false;

Mon& MonOf(void* fop) {
  for (auto& m : sMons) if (m.fop == fop) return m;
  for (auto& m : sMons) if (m.fop == nullptr) { m.fop = fop; m.entry = sLastTurn < 0 ? 0 : sLastTurn; return m; }
  sMons[0] = Mon();
  sMons[0].fop = fop;
  return sMons[0];
}

struct UsedUp { void* fightPokemon; uint16_t item; };
std::vector<UsedUp> sUsedUp;
void NoteUsedUp(void* fop, xd::helditems::Kind kind) {
  if (!xd::rulegen::AtLeast(5) || fop == nullptr) return;
  void* fp = fightOutPokemon_GetMotoFightPokemonPtr(fop);
  const uint16_t item = static_cast<uint16_t>(xd::helditems::Id(kind));
  if (fp == nullptr || item == 0) return;
  for (const UsedUp& u : sUsedUp) if (u.fightPokemon == fp) return;
  sUsedUp.push_back({fp, item});
  Log("held item used up, comes back after the battle: item ", std::to_string(item));
}

void ResetBattle() {
  for (auto& m : sMons) m = Mon();
  MvResetBattle();
  for (auto& f : sFieldEnd) f = -1;
  sTerrain = 0; sTerrainEnd = -1; sStrong = 0; sStrongHolder = nullptr; sStrongWriting = false; sStrongEndSay = 0; sWindWeakened = false; sStrongPendingSay = -1;
  sVeilEnd[0] = sVeilEnd[1] = -1; sWeb[0] = sWeb[1] = false;
  sOrbUser = nullptr;
  sDealt = 0; sDealtTo = nullptr; sRuleWeatherDone = false; sBounceFop = nullptr; sPendingSwitch = nullptr; sSwitchKeepAtk = nullptr;
}

void Tick() {
  const int turn = fightFloor_GetTurnCount(nullptr);
  if (turn < sLastTurn) { ResetBattle(); sUsedUp.clear(); }
  sLastTurn = turn;
}

void* Target(uint32_t kind) { return fightTargetGetPtrAsNowFightType(kind, 0); }
bool Alive(void* f) { return f != nullptr && fightOutPokemonCheckFightOut(f) != 0; }
bool sRawAbility = false;
const xb::AbilityDef* AbilityOf(void* fop) {
  if (fop == nullptr) return nullptr;
  sRawAbility = true;
  const uint16_t id = fightOutPokemonGetTokuseiDataId(fop);
  sRawAbility = false;
  return id < 256 ? sAbility[id] : nullptr;
}
int Weather() { return static_cast<int>(fightFloorGetNowTenkouDataId(nullptr, 1)); }
bool OnPlayersSide(void* fop) { return fightOutPokemonIsGcHeroFightOutPokemon(fop) != 0; }

void* sSayUser = nullptr;
std::string NickText(void* fop) {
  const char16_t* n = fightOutPokemonGetNicknamePtr(fop);
  std::string out;
  for (int i = 0; n != nullptr && i < 24 && n[i] != 0; i++) out += n[i] < 0x80 ? static_cast<char>(n[i]) : '?';
  return out;
}
void SetUserSlot(void* fallback) { fightMsgctrlSetValue(0x11, reinterpret_cast<uintptr_t>(sSayUser != nullptr ? sSayUser : fallback)); }
void Say(int id, void* mon, uint32_t frames = 0x60) {
  if (id < 0) return;
  fightMsgctrlSetValue(0x10, reinterpret_cast<uintptr_t>(mon));
  SetUserSlot(mon);
  if (static_cast<size_t>(id) < sMessages.size() && sMessages[static_cast<size_t>(id)].find("{11}") != std::string::npos) {
    void* user = sSayUser != nullptr ? sSayUser : mon;
    Log("message names user=", NickText(user) + " target=" + NickText(mon));
  }
  if (std::getenv("XD_MOD_MSG_LOG") != nullptr && static_cast<size_t>(id) < sMessages.size()) Log("mod line shown #", std::to_string(id) + " " + sMessages[static_cast<size_t>(id)]);
  fightSeqOpenMsg(kBank | (kMessageText + static_cast<uint32_t>(id)));
  if (ServerWork[7] == 1) {
    fightMainWaitFrame(frames);
    fightMenuCloseMsg();
    ServerWork[7] = 0;
  }
}

int TerrainNow() { return sTerrain != 0 && sTerrainEnd >= sLastTurn ? sTerrain : 0; }
bool Grounded(void* fop);

struct Cx {
  void* holder = nullptr;
  void* other = nullptr;
  uint16_t move = 0;
  uint16_t type = 0;
};

bool HpBelow(void* fop, int num, int den) {
  void* pk = fightOutPokemonGetPokemonPtr(fop);
  if (pk == nullptr) return false;
  return static_cast<int>(pokemon_GetHp(pk)) * den < static_cast<int>(pokemon_GetMaxHp(pk)) * num;
}
bool Grounded(void* fop) {
  if (const int g = MvGroundState(fop)) return g > 0;
  if (PortXD_BalloonAirborne(fop)) return false;
  if (fop == nullptr) return false;
  if (fightOutPokemonGetZokuseiDataId(fop, 0) == 2 || fightOutPokemonGetZokuseiDataId(fop, 1) == 2) return false;
  return fightOutPokemonGetTokuseiDataId(fop) != 26;
}
bool HasStatus(void* fop) { return fop != nullptr && fightOutPokemonIsJoutaiNormal(fop) == 0; }
bool ComatoseMon(void* fop) {
  if (!sLoaded || fop == nullptr) return false;
  const xb::AbilityDef* a = AbilityOf(fop);
  return a != nullptr && a->id == 213 && Alive(fop);
}
bool HasType(void* fop, int type) {
  return fop != nullptr && (fightOutPokemonGetZokuseiDataId(fop, 0) == type || fightOutPokemonGetZokuseiDataId(fop, 1) == type);
}
int Effect(uint16_t moveType, void* def) {
  if (def == nullptr) return 4;
  int mult = 4;
  const uint16_t t1 = fightOutPokemonGetZokuseiDataId(def, 0), t2 = fightOutPokemonGetZokuseiDataId(def, 1);
  for (uint16_t t : {t1, static_cast<uint16_t>(t2 != t1 ? t2 : 0xFF)}) {
    if (t == 0xFF || t == 9) continue;
    const uint16_t r = zokuseiGetWazaJoutai(moveType, t);
    if (r == 0x43) return 0;
    if (r == 0x41) mult *= 2;
    if (r == 0x42) mult /= 2;
  }
  return mult;
}

bool Test(const xb::Condition& c, const Cx& x) {
  bool r = false;
  const uint16_t type = x.type != 0 || x.move == 0 ? x.type : wazaDB_GetZokuseiDataId(x.move);
  switch (c.kind) {
  case xb::Cond::FullHp: r = x.holder != nullptr && fightOutPokemonIsHpMantan(x.holder) != 0; break;
  case xb::Cond::NotFullHp: r = x.holder != nullptr && fightOutPokemonIsHpMantan(x.holder) == 0; break;
  case xb::Cond::HpBelowHalf: r = x.holder != nullptr && HpBelow(x.holder, 1, 2); break;
  case xb::Cond::HpAboveHalf: r = x.holder != nullptr && !HpBelow(x.holder, 1, 2); break;
  case xb::Cond::HpBelowThird: r = x.holder != nullptr && HpBelow(x.holder, 1, 3); break;
  case xb::Cond::TargetFullHp: r = x.other != nullptr && fightOutPokemonIsHpMantan(x.other) != 0; break;
  case xb::Cond::TargetHpBelowHalf: r = x.other != nullptr && HpBelow(x.other, 1, 2); break;
  case xb::Cond::StatusMove: r = x.move != 0 && wazaDB_GetIryoku(x.move) == 0; break;
  case xb::Cond::DamagingMove: r = x.move != 0 && wazaDB_GetIryoku(x.move) > 0; break;
  case xb::Cond::Contact: r = x.move != 0 && wazaDB_GetDageki(x.move) != 0; break;
  case xb::Cond::Physical: case xb::Cond::Special: {
    if (x.move == 0) break;
    PortXD_SplitCheckDarkWaza(x.move);
    const int kind = PortXD_SplitTypeKind(type);
    r = c.kind == xb::Cond::Physical ? kind == 1 : kind == 2;
    break;
  }
  case xb::Cond::MoveType: r = type == static_cast<uint16_t>(c.arg); break;
  case xb::Cond::UserType: r = HasType(x.holder, c.arg); break;
  case xb::Cond::TargetType: r = HasType(x.other, c.arg); break;
  case xb::Cond::Weather: r = c.arg == 9 ? Weather() != 0 : Weather() == c.arg; break;
  case xb::Cond::HasStatus: r = HasStatus(x.holder); break;
  case xb::Cond::NoStatus: r = x.holder != nullptr && !HasStatus(x.holder); break;
  case xb::Cond::TargetHasStatus: r = HasStatus(x.other) || ComatoseMon(x.other); break;
  case xb::Cond::TargetNoStatus: r = x.other != nullptr && !HasStatus(x.other) && !ComatoseMon(x.other); break;
  case xb::Cond::UserHasItem: r = x.holder != nullptr && fightOutPokemonGetSoubiItemDataId(x.holder) != 0; break;
  case xb::Cond::UserNoItem: r = x.holder != nullptr && fightOutPokemonGetSoubiItemDataId(x.holder) == 0; break;
  case xb::Cond::TargetHasItem: r = x.other != nullptr && fightOutPokemonGetSoubiItemDataId(x.other) != 0; break;
  case xb::Cond::TargetNoItem: r = x.other != nullptr && fightOutPokemonGetSoubiItemDataId(x.other) == 0; break;
  case xb::Cond::FirstTurn: r = x.holder != nullptr && sLastTurn <= MonOf(x.holder).entry + 1; break;
  case xb::Cond::MoveHasSecondary: {
    r = x.move != 0 && wazaDB_GetAddFightKoukaAvg(x.move) > 0;
    const auto it = sMoves.find(x.move);
    if (it != sMoves.end()) {
      r = false;
      for (const auto& b : it->second->effects) if (b.chance < 100 && (b.kind == xb::BlockKind::Stat || b.kind == xb::BlockKind::Status)) r = true;
    }
    break;
  }
  case xb::Cond::SuperEffective: r = x.move != 0 && Effect(type, x.other) >= 8; break;
  case xb::Cond::NotVeryEffective: { const int e = Effect(type, x.other); r = x.move != 0 && e > 0 && e < 4; break; }
  case xb::Cond::MoveIs: r = x.move == static_cast<uint16_t>(c.arg); break;
  case xb::Cond::Field: r = c.arg >= 0 && c.arg < static_cast<int>(sFieldEnd.size()) && sFieldEnd[c.arg] >= sLastTurn && sFieldEnd[c.arg] >= 0; break;
  case xb::Cond::Sound: r = x.move != 0 && wazaDB_GetBouon(x.move) != 0; break;
  case xb::Cond::Punch: r = false; break;
  case xb::Cond::TargetStatusKind: case xb::Cond::UserStatusKind: {
    void* who = c.kind == xb::Cond::TargetStatusKind ? x.other : x.holder;
    if (who == nullptr) break;
    r = c.arg == 3 ? (fightOutPokemonIsJoutaiDataId(who, 3) != 0 || fightOutPokemonIsJoutaiDataId(who, 4) != 0) : fightOutPokemonIsJoutaiDataId(who, static_cast<uint16_t>(c.arg)) != 0;
    if (c.arg == 8 && !r && ComatoseMon(who)) r = true;
    break;
  }
  case xb::Cond::MoveInList: r = false; for (int m : c.list) if (m == x.move) r = true; break;
  case xb::Cond::HpCrossedHalf: {
    if (x.holder == nullptr || sDealtTo != x.holder) break;
    void* pk = fightOutPokemonGetPokemonPtr(x.holder);
    if (pk == nullptr) break;
    const int now = pokemon_GetHp(pk), max = pokemon_GetMaxHp(pk);
    r = now * 2 <= max && (now + sDealt) * 2 > max;
    static const bool force = std::getenv("XD_WIMP_FORCE") != nullptr && std::getenv("XD_SETTINGS_DIR") != nullptr;
    if (force && now > 0) r = true;
    break;
  }
  case xb::Cond::SlowerThanTarget: {
    r = x.holder != nullptr;
    for (uint8_t b = 0; r && b < 4; b++) {
      void* o = fightFloorGetFightOutBanmeToValidFightOutPokemon(nullptr, b);
      if (o != nullptr && o != x.holder && Alive(o) && fightOutPokemon_GetFightActionFlag(o) == 0) r = false;
    }
    break;
  }
  case xb::Cond::TargetFainted: { void* pk = x.other != nullptr ? fightOutPokemonGetPokemonPtr(x.other) : nullptr; r = pk != nullptr && pokemon_GetHp(pk) == 0; break; }
  case xb::Cond::TargetFirstTurn: r = x.other != nullptr && MonOf(x.other).entry >= sLastTurn; break;
  case xb::Cond::Terrain: r = TerrainNow() != 0 && (c.arg == 9 || TerrainNow() == c.arg); break;
  case xb::Cond::TargetGrounded: r = Grounded(x.other); break;
  case xb::Cond::UserGrounded: r = Grounded(x.holder); break;
  }
  return c.negate ? !r : r;
}
bool All(const std::vector<xb::Condition>& when, const Cx& x) {
  for (const auto& c : when) if (!Test(c, x)) return false;
  return true;
}

int32_t Scale(int32_t damage, int percent) { return (damage - 2) * percent / 100 + 2; }

size_t BuildCopy(uint8_t* out, uint32_t from, size_t size, uint8_t b0, size_t at, uint8_t atByte) {
  const auto* src = static_cast<const uint8_t*>(PortXD_GameAddress(from));
  if (src == nullptr || src[0] != b0 || src[at] != atByte) return 0;
  std::memcpy(out, src, size);
  return size;
}
void PutPort(uint8_t*& o, uint8_t id) { for (uint8_t b : {kPortOp, kPortMark, id, uint8_t(0), uint8_t(0)}) *o++ = b; }
int Relocate(uint8_t* p, size_t n, uint32_t from, uint32_t to) {
  int count = 0;
  for (size_t i = 0; i + 4 <= n; i++) if (GetBe32(p + i) == from) { PutBe32(p + i, to); count++; i += 3; }
  return count;
}
bool CopyPlainHit(uint8_t* out, uint32_t base) {
  const auto* hit = static_cast<const uint8_t*>(PortXD_GameAddress(kPlainHit));
  if (hit == nullptr || hit[0] != 0xFA || GetBe32(hit + 0x7F) != 0x2F804EB9u) return false;
  std::memcpy(out, hit, 0x7F);
  return Relocate(out, 0x7F, 0x804140DEu, base + 0x4E) == 2;
}

int MakeScript(bool heal, int messageId) {
  if (sFreeScript >= kMaxScripts) return -1;
  uint8_t* at = sScripts + kOffScripts + 0x40 * sFreeScript;
  const uint32_t msg = kBank | (kMessageText + static_cast<uint32_t>(messageId));
  if (heal) {
    if (BuildCopy(at, kAmeukezara, 35, 0x36, 20, 0x11) == 0 || at[34] != 0x40) return -1;
    PutBe32(at + 21, msg);
  } else {
    if (BuildCopy(at, kDokudoku, 40, 0x65, 15, 0x11) == 0 || at[20] != 0x13 || at[39] != 0x3F) return -1;
    PutBe32(at + 16, msg);
  }
  return sFreeScript++;
}
void* ScriptAt(uint32_t off) { return PortXD_GameAddress(kScriptBase + off); }

void ApplyTo(void* p, uint8_t code) {
  if (!Alive(p)) return;
  void* atk = Target(0x11);
  void* def = Target(0x12);
  uint8_t value = code;
  void* restore = nullptr;
  if (p == atk) value |= kSelf;
  else if (p != def) { restore = atk; fightFloor_SetAttackPokemonPtr(nullptr, p); value |= kSelf; }
  ServerWork[3] = value;
  if (UserWork != nullptr) {
    uint8_t kind = 0, amount = 0;
    if (code >= 0x0F && code <= 0x15) { kind = code - 0x0E; amount = 0x10; }
    else if (code >= 0x16 && code <= 0x1C) { kind = code - 0x15; amount = 0x90; }
    else if (code >= 0x27 && code <= 0x2D) { kind = code - 0x26; amount = 0x20; }
    else if (code >= 0x2E && code <= 0x34) { kind = code - 0x2D; amount = 0xA0; }
    if (kind != 0) {
      const uint8_t now = static_cast<uint8_t>(kind + amount);
      char text[64];
      std::snprintf(text, sizeof text, "%02X was 0x%02X (code 0x%02X)", now, UserWork[0x1601E], code);
      Log("stat effect: the game's stat kind + amount set to 0x", text);
      UserWork[0x1601E] = now;
    }
  }
  ServerStatusFlag |= 0x2000;
  fightSeq_CallWazaSeq(PortXD_GameAddress(kWazaSinkuro));
  if (restore != nullptr) fightFloor_SetAttackPokemonPtr(nullptr, restore);
}

int BestStat(void* fop) {
  void* pk = fightOutPokemonGetPokemonPtr(fop);
  if (pk == nullptr) return 1;
  const int v[5] = {pokemon_GetPhyAtk(pk), pokemon_GetPhyDef(pk), 0, 0, pokemon_GetSpeDef(pk)};
  int best = 1, bv = v[0];
  const int spe = static_cast<int>(fightOutPokemonGetNowNimbleness(fop, 0, 0, 0, nullptr)), spa = pokemon_GetSpeAtk(pk);
  const int all[5] = {v[0], v[1], spe, spa, v[4]};
  for (int i = 1; i < 5; i++) if (all[i] > bv) { bv = all[i]; best = i + 1; }
  return best;
}

void ChangeStat(void* p, int stat, int stages) {
  int left = stages < 0 ? -stages : stages;
  while (left > 0) {
    const int step = left >= 2 ? 2 : 1;
    const uint8_t code = static_cast<uint8_t>(stages > 0 ? (step == 2 ? 0x26 : 0x0E) + stat : (step == 2 ? 0x2D : 0x15) + stat);
    ApplyTo(p, code);
    left -= step;
  }
}

uint32_t HealAmount(void* p, int permille) {
  uint32_t d = static_cast<uint32_t>(fightOutPokemonMaxHpWaruValue(p, 1)) * static_cast<uint32_t>(permille) / 1000u;
  return d == 0 ? 1 : d;
}

void HealWith(void* p, uint32_t amount, int script, bool silent) {
  void* pk = fightOutPokemonGetPokemonPtr(p);
  if (pk == nullptr || amount == 0) return;
  const uint32_t cur = pokemon_GetHp(pk), max = pokemon_GetMaxHp(pk);
  if (cur >= max) return;
  if (cur + amount > max) amount = max - cur;
  if (silent || script < 0) { pokemon_SetHp(pk, static_cast<uint16_t>(cur + amount)); return; }
  fightFloor_SetAttackPokemonPtr(nullptr, p);
  SetUserSlot(p);
  fightWaza_SetDamage(fightOutPokemon_GetFightWazaPtr(p), -static_cast<int32_t>(amount));
  fightSeq_CallWazaSeq(ScriptAt(kOffScripts + 0x40 * script));
}
void HurtWith(void* p, uint32_t amount, int script, bool turnEnd) {
  if (!Alive(p) || amount == 0 || script < 0) return;
  if (turnEnd) ServerStatusFlag = ServerStatusFlag | 0x01000000u | 0x20u;
  fightFloor_SetAttackPokemonPtr(nullptr, p);
  fightFloor_SetAppointPokemonPtr(nullptr, p);
  SetUserSlot(p);
  fightWaza_SetDamage(fightOutPokemon_GetFightWazaPtr(p), static_cast<int32_t>(amount));
  fightSeq_CallWazaSeq(ScriptAt(kOffScripts + 0x40 * script));
  if (turnEnd) {
    ServerStatusFlag &= 0xFEFFFFDFu;
    wazaSequenceSysFreeAllWaza();
  }
}

void StartWeather(void* p, int weather) {
  static const uint16_t ids[5] = {0, 0x54, 0x55, 0x56, 0x53};
  if (weather < 1 || weather > 4 || fightFloorCheckWriteJoutaiDataId(nullptr, ids[weather]) != 2) return;
  fightFloorWriteJoutaiDataId(nullptr, ids[weather], 0);
  fightFloor_SetAppointPokemonPtr(nullptr, p);
  if (weather == 4) {
    ServerWork[5] = 5;
    fightFloor_SetAttackPokemonPtr(nullptr, p);
    fightSeq_CallWazaSeq(ScriptAt(kOffHail));
    return;
  }
  fightSeq_CallWazaSeq(PortXD_GameAddress(weather == 1 ? kSun : weather == 2 ? kRain : kSand));
}

bool IsBerry(uint16_t item) { return item >= 0x85 && item <= 0xAF; }

void* sImpUser = nullptr; void* sImpFoe = nullptr; void* sImpKeepAtk = nullptr; void* sImpKeepDef = nullptr; int sImpMsg = -1; uint16_t sImpPrevMove = 0;
bool sPortScriptsReady = false;
void DoTransform(void* user, void* foe, int messageId) {
  if (!Alive(user) || !Alive(foe) || user == foe) return;
  const void* seq = fightSeq_GetWazaSeq();
  void* keepAtk = Target(0x11);
  void* keepDef = Target(0x12);
  fightFloor_SetAttackPokemonPtr(nullptr, user);
  fightFloor_SetDefPokemonAndAtkFightWazaTargetId(nullptr, foe);
  ServerWork[5] = 0;
  WS_HENSHIN();
  const bool ok = ServerWork[5] == 0;
  Log("Imposter: the owner transforms into the foe: ", ok ? "done" : "failed");
  fightSeq_JumpWazaSeq(const_cast<void*>(seq));
  if (ok && sPortScriptsReady) {
    PortXD_RebuildBattlerModel(user);
    sImpUser = user; sImpFoe = foe; sImpKeepAtk = keepAtk; sImpKeepDef = keepDef; sImpMsg = messageId;
    void* fw = fightOutPokemon_GetFightWazaPtr(user);
    sImpPrevMove = fightOutPokemon_GetUseWazaDataId(user);
    fightWazaSetUseWazaStatus(fw, 144);
    fightFloor_SetAttackPokemonFightWazaJoutaiDataId(0, 0x40);
    Log("Imposter: the Transform picture is played", "");
    fightSeq_CallWazaSeq(PortXD_GameAddress(kScriptBase2 + kOff2Picture));
    return;
  }
  if (keepAtk != nullptr) fightFloor_SetAttackPokemonPtr(nullptr, keepAtk);
  if (keepDef != nullptr) fightFloor_SetDefPokemonAndAtkFightWazaTargetId(nullptr, keepDef);
  if (ok) {
    PortXD_RebuildBattlerModel(user);
    fightMsgctrlSetValue(0xD, reinterpret_cast<uintptr_t>(fightOutPokemonGetNamePtr(foe)));
    Say(messageId, user);
  }
}

struct Run {
  void* user = nullptr;
  void* other = nullptr;
  uint16_t move = 0;
  bool hit = true;
  bool silent = false;
  bool turnEnd = false;
};

void Foes(void* of, void** out, uint16_t& n) {
  n = fightFloorGetFightOutPokemonPtrAry(nullptr, 1, 2, of, out);
  if (n > 8) n = 8;
}

void RunSpecial(int sp, const Run& run);
void RunBlocks(const std::vector<xb::Block>& blocks, const Run& run, bool noChances = false, bool ownerFainted = false) {
  Cx cx;
  cx.holder = run.user; cx.other = run.other; cx.move = run.move;
  struct UserGuard { void* keep; UserGuard(void* u) : keep(sSayUser) { sSayUser = u; } ~UserGuard() { sSayUser = keep; } } userGuard(run.user);
  for (const xb::Block& b : blocks) {
    if (!All(b.when, cx)) continue;
    if (noChances && b.chance < 100) continue;
    if (b.kind == xb::BlockKind::SwitchOut || b.kind == xb::BlockKind::ForceSwitch) continue;
    void* targets[8] = {};
    uint16_t n = 0;
    if (b.onFoes) Foes(run.user, targets, n);
    else { targets[0] = b.onUser ? run.user : run.other; n = 1; }
    if (b.kind == xb::BlockKind::Side && b.field == 1) { targets[0] = run.user; n = 1; }
    if (b.kind == xb::BlockKind::Message || (b.kind == xb::BlockKind::SetType && b.onUser) || b.kind == xb::BlockKind::Field || b.kind == xb::BlockKind::Weather || b.kind == xb::BlockKind::Terrain || b.kind == xb::BlockKind::Special) {
      n = 1;
      targets[0] = run.user;
    }
    if (b.chance < 100 && static_cast<int>(HSD_Rand() % 100) >= b.chance) continue;
    for (uint16_t i = 0; i < n; i++) {
      void* t = targets[i];
      if (t == nullptr || (!Alive(t) && !(ownerFainted && t == run.user))) continue;
      switch (b.kind) {
      case xb::BlockKind::Stat: {
        const bool foeDrop = b.stages < 0 && t != run.user && run.user != nullptr && OnPlayersSide(run.user) != OnPlayersSide(t);
        uint8_t before[7] = {};
        if (foeDrop) SnapshotStages(t, before);
        int stages = b.stages;
        if (b.stat == 3 && stages == 2 && run.user != nullptr && AbilityOf(run.user) != nullptr && AbilityOf(run.user)->name == "Weak Armor" && xd::rulegen::Gen() >= 4 && xd::rulegen::Gen() <= 6) stages = 1;
        if (b.stat == 1 && stages == 3 && xd::rulegen::Gen() == 6) {
          const auto fm = sMoves.find(run.move);
          if (fm != sMoves.end() && fm->second->name == "Fell Stinger") stages = 2;
        }
        uint8_t repBefore[7] = {};
        void* const keepRepTarget = sRepTarget; uint8_t keepRepBefore[7]; std::memcpy(keepRepBefore, sRepBefore, 7);
        if (b.messageReplaces) { SnapshotStages(t, repBefore); sRepTarget = t; std::memcpy(sRepBefore, repBefore, 7); }
        ChangeStat(t, b.stat == 8 ? BestStat(t) : b.stat, stages);
        sRepTarget = keepRepTarget; std::memcpy(sRepBefore, keepRepBefore, 7);
        if (b.messageReplaces) {
          uint8_t now[7]; SnapshotStages(t, now);
          if (std::memcmp(now, repBefore, 7) == 0) {
            Log("message_replaces: the stage did not change, the game's own line stands", "");
            if (foeDrop) { if (sDropReact == t) sDropReact = nullptr; StatsMayHaveFallen(t, before, run.user); }
            continue;
          }
        }
        if (foeDrop) { if (sDropReact == t) sDropReact = nullptr; StatsMayHaveFallen(t, before, run.user); }
        break;
      }
      case xb::BlockKind::Status:
        ApplyTo(t, static_cast<uint8_t>(b.code));
        if (b.code == 0x20) {
          void* out = nullptr;
          Log("trap: the game's own switch check for the target says ", std::to_string(fightFloorCheckFightActionFightOutPokemonIrekaeSelect(nullptr, t, &out)) + " (1 = cannot switch), joutai 0x16 = " + std::to_string(fightOutPokemonIsJoutaiDataId(t, 0x16)));
        }
        break;
      case xb::BlockKind::Heal:
        if (fightOutPokemonIsHpMantan(t) == 0) HealWith(t, HealAmount(t, b.permille), sBlockScript.count(&b) ? sBlockScript[&b] : -1, run.silent);
        break;
      case xb::BlockKind::Hurt: {
        const auto it = sBlockScript.find(&b);
        int permille = b.permille;
        if (permille == 125 && run.other != nullptr && AbilityOf(run.user) != nullptr && AbilityOf(run.user)->name == "Iron Barbs" && xd::rulegen::Gen() >= 4 && xd::rulegen::Gen() <= 6) permille = 63;
        HurtWith(t, HealAmount(t, permille), it == sBlockScript.end() ? -1 : it->second, run.turnEnd);
        break;
      }
      case xb::BlockKind::Recoil: {
        const auto it = sBlockScript.find(&b);
        if (sDealt > 0) HurtWith(run.user, std::max<int32_t>(1, sDealt * b.permille / 1000), it == sBlockScript.end() ? -1 : it->second, false);
        break;
      }
      case xb::BlockKind::Drain: {
        const auto it = sBlockScript.find(&b);
        if (sDealt > 0 && fightOutPokemonIsHpMantan(run.user) == 0) HealWith(run.user, std::max<int32_t>(1, sDealt * b.permille / 1000), it == sBlockScript.end() ? -1 : it->second, false);
        break;
      }
      case xb::BlockKind::HurtDealt: {
        const auto it = sBlockScript.find(&b);
        if (sDealt > 0) HurtWith(t, std::max<int32_t>(1, sDealt * b.permille / 1000), it == sBlockScript.end() ? -1 : it->second, false);
        break;
      }
      case xb::BlockKind::Moody: {
        const int up = 1 + static_cast<int>(HSD_Rand() % 7);
        int down = 1 + static_cast<int>(HSD_Rand() % 7);
        if (down == up) down = down % 7 + 1;
        ChangeStat(t, up, 2);
        ChangeStat(t, down, -1);
        break;
      }
      case xb::BlockKind::Weather: StartWeather(t, b.weather); break;
      case xb::BlockKind::Special: RunSpecial(b.special, run); break;
      case xb::BlockKind::RestoreBerry: {
        const uint16_t used = fightOutPokemon_GetUsedItemDataId(t);
        if (IsBerry(used) && fightOutPokemonGetSoubiItemDataId(t) == 0) {
          fightOutPokemonDoItemSoubi(t, used, 1, 1);
          Log("Harvest: the berry is back: item ", std::to_string(used));
          MonOf(t).berryNoted = false;
          Say(b.messageId, t);
        }
        break;
      }
      case xb::BlockKind::Transform: DoTransform(run.user, t, b.messageId); break;
      case xb::BlockKind::RemoveItem:
        if (fightOutPokemonGetSoubiItemDataId(t) != 0) { fightOutPokemonDoItemSoubi(t, 0, 0, 0); Say(b.messageId, t); }
        break;
      case xb::BlockKind::Message: Say(b.messageId, t); break;
      case xb::BlockKind::SetAbility:
        if (b.ability > 0 && b.ability < 256) fightOutPokemonSetTokuseiDataId(t, static_cast<uint16_t>(b.ability));
        break;
      case xb::BlockKind::CureStatus:
        for (uint16_t id = 3; id <= 8; id++) if (fightOutPokemonIsJoutaiDataId(t, id)) fightOutPokemonInitJoutaiDataId(t, id);
        break;
      case xb::BlockKind::StealItem: {
        void* from = t == run.user ? run.other : run.user;
        void* to = t;
        if (from == nullptr || to == nullptr || from == to) break;
        const uint16_t item = fightOutPokemonGetSoubiItemDataId(from);
        if (item == 0 || fightOutPokemonGetSoubiItemDataId(to) != 0 || fightOutPokemonGetTokuseiDataId(from) == 60) break;
        fightOutPokemonDoItemSoubi(from, 0, 0, 0);
        fightOutPokemonDoItemSoubi(to, item, 1, 0);
        Say(b.messageId, to);
        break;
      }
      case xb::BlockKind::Side: {
        const int side = OnPlayersSide(t) ? 0 : 1;
        if (b.field == 1) { sVeilEnd[side] = sLastTurn + 4; Say(sMsgVeil, t); }
        else if (!sWeb[side]) { sWeb[side] = true; Say(sMsgWeb, t); }
        break;
      }
      case xb::BlockKind::Terrain:
        if (b.field >= 1 && b.field <= 4) {
          sTerrain = b.field; sTerrainEnd = sLastTurn + 4;
          Say(sMsgTerrain[b.field], t);
        }
        break;
      case xb::BlockKind::SetType: {
        Mon& m = MonOf(t);
        m.type = b.type >= 0 ? b.type : (run.move != 0 ? wazaDB_GetZokuseiDataId(run.move) : -1);
        break;
      }
      case xb::BlockKind::Field:
        if (b.field >= 0 && b.field < static_cast<int>(sFieldEnd.size())) { sFieldEnd[b.field] = sLastTurn + b.turns - 1; Say(b.messageId, t); }
        break;
      default: break;
      }
      if (b.kind != xb::BlockKind::Message && b.kind != xb::BlockKind::Field && b.kind != xb::BlockKind::RemoveItem && b.kind != xb::BlockKind::RestoreBerry && b.kind != xb::BlockKind::Transform && b.kind != xb::BlockKind::Heal &&
          b.kind != xb::BlockKind::Hurt && b.kind != xb::BlockKind::Recoil && b.kind != xb::BlockKind::Drain && b.kind != xb::BlockKind::StealItem && !b.message.empty()) Say(b.messageId, t);
    }
  }
}

int AddMessage(const std::string& text, bool script);
#include "mod_battle_moves.inc"

void SetupScripts() {
  uint8_t* o = sScripts + kOffDispatch;
  PutPort(o, kCmdDispatch);
  *o++ = 0x29; PutBe32(o, kWazaEnd);
  o = sScripts + kOffHit;
  PutPort(o, kCmdSetup);
  CopyPlainHit(o, kScriptBase + kOffHit + 5);
  o += 0x7F;
  PutPort(o, kCmdAfter);
  *o++ = 0x29; PutBe32(o, kWazaEnd);
  o = sScripts + kOffHitSwitch;
  PutPort(o, kCmdSetup);
  CopyPlainHit(o, kScriptBase + kOffHitSwitch + 5);
  o += 0x7F;
  PutPort(o, kCmdAfter);
  const auto* baton = static_cast<const uint8_t*>(PortXD_GameAddress(kBatonPass));
  if (baton != nullptr && baton[0] == 0x50 && baton[7] == 0x0A && baton[8] == 0x0B && baton[0x2E] == 0x53) {
    uint8_t* tail = o;
    std::memcpy(o, baton, 7); o += 7;
    std::memcpy(o, baton + 10, 0x30 - 10); o += 0x30 - 10;
    Relocate(tail, static_cast<size_t>(o - tail), 0x80415C93u, kWazaEnd);
  }
  *o++ = 0x29; PutBe32(o, kWazaEnd);
  o = sScripts + kOffHitForce;
  PutPort(o, kCmdSetup);
  CopyPlainHit(o, kScriptBase + kOffHitForce + 5);
  o += 0x7F;
  PutPort(o, kCmdAfter);
  PutPort(o, kCmdForce);
  *o++ = 0x29; PutBe32(o, kWazaEnd);
  o = sScripts + kOffFoeSwitch;
  *o++ = 0x00; *o++ = 0x01; PutBe32(o, kNoHit); o += 4; *o++ = 0; *o++ = 0;
  *o++ = 0x02; *o++ = 0x04;
  for (uint8_t b : {0x0A, 0x0B, 0xFF}) *o++ = b;
  PutPort(o, kCmdApply);
  {
    const auto* baton = static_cast<const uint8_t*>(PortXD_GameAddress(kBatonPass));
    if (baton != nullptr && baton[0] == 0x50 && baton[7] == 0x0A && baton[8] == 0x0B && baton[0x2E] == 0x53) {
      PutPort(o, kCmdTraceStart);
      uint8_t* tail = o;
      std::memcpy(o, baton, 7); o += 7;
      std::memcpy(o, baton + 10, 0x30 - 10); o += 0x30 - 10;
      Relocate(tail, static_cast<size_t>(o - tail), 0x80415C93u, kWazaEnd);
    }
  }
  *o++ = 0x29; PutBe32(o, kWazaEnd);
  for (int foe = 0; foe < 2; foe++) {
    o = sScripts + (foe ? kOffFoe : kOffSelf);
    *o++ = 0x00;
    if (foe) { *o++ = 0x01; PutBe32(o, kNoHit); o += 4; *o++ = 0; *o++ = 0; }
    *o++ = 0x02; *o++ = 0x04;
    for (uint8_t b : {0x0A, 0x0B, 0xFF}) *o++ = b;
    PutPort(o, kCmdApply);
    *o++ = 0x29; PutBe32(o, kWazaEnd);
  }
  o = sScripts + kOffAbsorb;
  *o++ = 0x04; *o++ = 0x02;
  PutPort(o, kCmdAbsorb);
  *o++ = 0x29; PutBe32(o, kWazaEnd);
  o = sScripts + kOffAbsorb + 0x20;
  *o++ = 0x02;
  PutPort(o, kCmdAbsorb);
  *o++ = 0x29; PutBe32(o, kWazaEnd);
  o = sScripts + kOffStrongMove;
  *o++ = 0x04; *o++ = 0x02;
  PutPort(o, kCmdStrongSay);
  *o++ = 0x29; PutBe32(o, kWazaEnd);
  o = sScripts + kOffStrongMove + 0x10;
  *o++ = 0x02;
  PutPort(o, kCmdStrongSay);
  *o++ = 0x29; PutBe32(o, kWazaEnd);
  o = sScripts + kOffStrongSay;
  PutPort(o, kCmdStrongSay);
  *o++ = 0x29; PutBe32(o, kWazaEnd);
  const uint8_t hail[] = {0x14, 0x80, 0x2F, 0x8F, 0x38, 0x13, 0x00, 0x60, 0x0B, 0x04, 0x40};
  std::memcpy(sScripts + kOffHail, hail, sizeof hail);
}

}

bool Active() { return sLoaded; }
uint64_t Digest() { return sDigest; }
std::string ActiveText() {
  if (!sLoaded) return std::string();
  char text[64];
  std::snprintf(text, sizeof text, "battle effects %016llx", static_cast<unsigned long long>(sDigest));
  return text;
}

namespace {
std::string ForBank(std::string text, bool script) {
  const std::string code = script ? "{0F}" : "{10}";
  for (size_t at = text.find("{name}"); at != std::string::npos; at = text.find("{name}", at + code.size())) text.replace(at, 6, code);
  for (size_t at = text.find("{target}"); at != std::string::npos; at = text.find("{target}", at + code.size())) text.replace(at, 8, code);
  for (size_t at = text.find("{user}"); at != std::string::npos; at = text.find("{user}", at + 4)) text.replace(at, 6, "{11}");
  for (size_t at = text.find("{foe}"); at != std::string::npos; at = text.find("{foe}", at + 4)) text.replace(at, 5, "{0D}");
  return text;
}
int AddMessage(const std::string& text, bool script) {
  sMessages.push_back(ForBank(text.empty() ? text : std::string(engine::i18n::Tr(text.c_str())), script));
  return static_cast<int>(sMessages.size() - 1);
}
void PrepareBlocks(std::vector<xb::Block>& blocks) {
  for (xb::Block& b : blocks) {
    const bool script = b.kind == xb::BlockKind::Heal || b.kind == xb::BlockKind::Hurt || b.kind == xb::BlockKind::Recoil || b.kind == xb::BlockKind::Drain || b.kind == xb::BlockKind::HurtDealt;
    std::string text = b.message;
    if (script && text.empty()) {
      text = b.kind == xb::BlockKind::Heal || b.kind == xb::BlockKind::Drain ? "{name} restored some HP!" : "{name} was hurt!";
    }
    if (!text.empty()) b.messageId = AddMessage(text, script);
    if (b.kind == xb::BlockKind::Field && !b.endMessage.empty()) AddMessage(b.endMessage, false);
  }
}
}

void Load(const em::LoadResult& result, const std::vector<em::ModFolder>& found, const std::string& gameId, std::vector<std::string>& problems) {
  sAnyUnnerve = sAnyWind = sAnyStrong = sAnyInfiltrator = sAnyAlly = false; sChargeIndex.clear(); std::memset(sScripts2, 0, sizeof sScripts2); sPortScriptsReady = false; sCorrode = nullptr;
  sOrbUser = nullptr;
  sLoaded = false; sDigest = 0; sDefs = xb::Defs(); sMoves.clear(); sMessages.clear(); sBlockScript.clear(); sFreeScript = 0; sInstalled = false; sRules = nullptr;
  std::memset(sAbility, 0, sizeof sAbility);
  std::memset(sScripts, 0, sizeof sScripts);
  engine::script::Names names = xd::scripts::BuildNames(result);
  const xb::Resolver resolve = [&](const std::string& cat, const std::string& name, int64_t& v) { return names.Find(cat, name, v); };
  bool any = false;
  if (xd::gen57::Loaded()) {
    std::error_code ec;
    std::vector<std::filesystem::path> files;
    for (const auto& e : std::filesystem::directory_iterator(xd::gen57::PackFolder() / "battle", ec)) {
      if (e.is_regular_file() && e.path().extension() == ".json") files.push_back(e.path());
    }
    std::sort(files.begin(), files.end());
    for (const auto& f : files) {
      std::ifstream in(f, std::ios::binary);
      const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      xb::ParseFile("gen57", "battle/" + f.filename().string(), text, resolve, sDefs);
      any = true;
    }
  }
  if (xd::xg::On() && xd::gen4::xg::Active() != nullptr) {
    xb::ParseFile("xg", "built-in abilities", xd::gen4::xg::BuiltInAbilitiesJson(), resolve, sDefs);
    any = true;
  }
  for (const em::Manifest& m : result.active) {
    for (const em::ModFolder& f : found) {
      if (f.manifest.id != m.id || f.texturePack) continue;
      for (const em::LayoutFile& file : em::LayoutFiles(f.folder, gameId, "battle", false)) {
        if (file.rel.size() < 5 || file.rel.substr(file.rel.size() - 5) != ".json") continue;
        std::ifstream in(file.path, std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        xb::ParseFile(m.id, "battle/" + file.rel, text, resolve, sDefs);
        any = true;
      }
    }
  }
  if (!any && !xd::helditems::Loaded()) return;
  xb::Finish(sDefs);
  int chargeLeftOut = 0;
  for (const std::string& p : sDefs.problems) {
    if (xd::xg::On() && p.find("the donor is one of the game's own two-turn moves") != std::string::npos) { chargeLeftOut++; continue; }
    problems.push_back(p);
  }
  if (chargeLeftOut != 0) Log("XG: no charge turn for ", std::to_string(chargeLeftOut) + " move(s): the two-turn donor Razor Wind is not on XG, they act at once");  if (xd::xg::On() && xd::gen57::Loaded()) {
    std::set<int64_t> added;
    for (const auto& r : result.addedRows) {
      if (r.table == "waza_data") added.insert(static_cast<int64_t>(r.id));
    }
    const size_t before = sDefs.moves.size();
    sDefs.moves.erase(std::remove_if(sDefs.moves.begin(), sDefs.moves.end(),
                                     [&](const xb::MoveDef& m) { return m.mod == "gen57" && added.count(m.id) == 0; }),
                      sDefs.moves.end());
    Log("XG: the pack's battle code for ", std::to_string(sDefs.moves.size()) + " of its " + std::to_string(before) + " moves (the others are XG's own moves)");
  }
  if (xd::gen57::Loaded()) {
    std::set<int64_t> added;
    for (const auto& r : result.addedRows) if (r.table == "waza_data") added.insert(static_cast<int64_t>(r.id));
    MvLoadNames(names);
    AddBuiltinMoves(resolve, xd::xg::On() ? &added : nullptr);
  }
  if (sDefs.moves.empty() && sDefs.abilities.empty() && sDefs.ruleSets.empty() && sDefs.hiddenNat.empty() && sDefs.hiddenRow.empty() && !xd::helditems::Loaded()) return;
  {
    int fixed = 0;
    for (xb::AbilityDef& a : sDefs.abilities) {
      if (a.mod != "gen57") continue;
      const int want = a.strongWeather != 0 ? a.strongWeather : a.name == "Primordial Sea" ? 2 : a.name == "Desolate Land" ? 1 : 0;
      if (want == 0) continue;
      const size_t before = a.switchIn.size();
      a.switchIn.erase(std::remove_if(a.switchIn.begin(), a.switchIn.end(), [&](const xb::Block& b) {
        return (b.kind == xb::BlockKind::Weather && b.weather == want) || (want == 6 && b.kind == xb::BlockKind::Message && b.message == "The mysterious air current blows on regardless!"); }), a.switchIn.end());
      if (a.strongWeather == 0 || a.switchIn.size() != before) fixed++;
      a.strongWeather = want;
    }
    for (const xb::AbilityDef& a : sDefs.abilities) sAnyStrong |= a.strongWeather != 0;
    if (fixed > 0) Log("strong weathers: ", std::to_string(fixed) + " ability entr" + (fixed == 1 ? "y" : "ies") + " of a Gen 5-7 pack made before 0.9.6 read as the strong weathers (Make the pack again to have them in the file)");
  }
  sFieldEnd.assign(sDefs.fieldNames.size(), -1);
  {
    static const char* start[5] = {"", "Grass grew to cover the battlefield!", "An electric current runs across the battlefield!", "The battlefield got weird!", "Mist swirled about the battlefield!"};
    static const char* stop[5] = {"", "The grass disappeared from the battlefield.", "The electricity disappeared from the battlefield.", "The weirdness disappeared from the battlefield.", "The mist disappeared from the battlefield."};
    for (int i = 1; i <= 4; i++) { sMsgTerrain[i] = AddMessage(start[i], false); sMsgTerrainEnd[i] = AddMessage(stop[i], false); }
    sMsgHit2 = AddMessage("Hit 2 times!", false);
    sMsgHealer = AddMessage("{name} was cured of its status problem by its partner!", false);
    sMsgReceiver = AddMessage("{name} took on its fallen partner's ability!", false);
    sMsgTelepathy = AddMessage("{name} avoids attacks by its ally Pokemon!", false);
    sMsgAroma = AddMessage("{name} is protected by an aromatic veil!", false);
    sMsgFlowerVeil = AddMessage("{name} surrounded itself with a veil of petals!", false);
    sMsgSymbiosis = AddMessage("{11} shared its item with {10}!", false);
    sMsgVeil = AddMessage("Aurora Veil made {name}'s team stronger against physical and special moves!", false);
    sMsgWeb = AddMessage("A sticky web spreads out on the ground at {name}'s feet!", false);
    sMsgWebHit = AddMessage("{name} was caught in a sticky web!", false);
    sMsgImmune = AddMessage("{name} is not affected!", false);
    sMsgDropBlock.clear();
    {
      static const char* stats[8] = {"", "Attack", "Defense", "Speed", "Sp. Atk", "Sp. Def", "accuracy", "evasiveness"};
      for (const xb::AbilityDef& a : sDefs.abilities) {
        for (int st : a.statDropBlock) {
          if (st < 0 || st > 7 || sMsgDropBlock.count({&a, st})) continue;
          std::string text = st == 0 ? engine::i18n::Tr("{name}'s {ability} prevents its stats from being lowered!") : engine::i18n::Tr("{name}'s {ability} prevents {stat} loss!");
          for (size_t at = text.find("{ability}"); at != std::string::npos; at = text.find("{ability}", at + a.name.size())) text.replace(at, 9, a.name);
          if (st != 0) for (size_t at = text.find("{stat}"); at != std::string::npos; at = text.find("{stat}")) text.replace(at, 6, engine::i18n::Tr(stats[st]));
          sMsgDropBlock[{&a, st}] = AddMessage(text, false);
        }
      }
    }
    sMsgDisabled = AddMessage("{name}'s move was disabled!", false);
    sMsgIllusion = AddMessage("{name}'s Illusion wore off!", false);
    sMsgTurboblaze = sMsgTeravolt = -1;
    if (xd::gen57::Loaded() && !xd::xg::On()) {
      sMsgTurboblaze = AddMessage("{name} is radiating a blazing aura!", false);
      sMsgTeravolt = AddMessage("{name} is radiating a bursting aura!", false);
    }
    if (sAnyStrong) {
      sMsgStrongStart[1] = AddMessage("The sunlight turned extremely harsh!", false);
      sMsgStrongEnd[1] = AddMessage("The extremely harsh sunlight faded.", false);
      sMsgStrongBlock[1] = AddMessage("The extremely harsh sunlight was not lessened at all!", false);
      sMsgFizzle[1] = AddMessage("The Water-type attack evaporated in the harsh sunlight!", false);
      sMsgStrongStart[2] = AddMessage("A heavy rain began to fall!", false);
      sMsgStrongEnd[2] = AddMessage("The heavy rain has lifted!", false);
      sMsgStrongBlock[2] = AddMessage("There is no relief from this heavy rain!", false);
      sMsgFizzle[2] = AddMessage("The Fire-type attack fizzled out in the heavy rain!", false);
      sMsgStrongStart[6] = AddMessage("Mysterious strong winds are protecting Flying-type Pokémon!", false);
      sMsgStrongEnd[6] = AddMessage("The mysterious strong winds have dissipated!", false);
      sMsgStrongBlock[6] = AddMessage("The mysterious strong winds blow on regardless!", false);
      sMsgWindWeakened = AddMessage("The mysterious strong winds weakened the attack!", false);
    }
    sSpikyHurt = xb::Block();
    sSpikyHurt.kind = xb::BlockKind::Hurt;
    sSpikyHurt.messageId = AddMessage("{name} was hurt!", true);
    sBlockScript[&sSpikyHurt] = -2;
    sDisguiseHurt = xb::Block();
    sDisguiseHurt.kind = xb::BlockKind::Hurt;
    sDisguiseHurt.messageId = AddMessage("{name} was hurt!", true);
    sBlockScript[&sDisguiseHurt] = -2;
    if (xd::helditems::Loaded()) {
      sSludgeHeal.kind = xb::BlockKind::Heal;
      sSludgeHeal.messageId = AddMessage("{name} restored HP with Black Sludge!", true);
      sBlockScript[&sSludgeHeal] = -2;
      sBalloonPop = AddMessage("{name}'s Air Balloon popped!", false);
      sSash = AddMessage("{name} held on with its Focus Sash!", false);
      sLifeOrbHurt.kind = xb::BlockKind::Hurt;
      sLifeOrbHurt.messageId = AddMessage("{name} lost some of its HP!", true);
      sBlockScript[&sLifeOrbHurt] = -2;
      sSludgeHurt.kind = xb::BlockKind::Hurt;
      sSludgeHurt.messageId = AddMessage("{name} was hurt by its Black Sludge!", true);
      sBlockScript[&sSludgeHurt] = -2;
      sHelmetHurt.kind = xb::BlockKind::Hurt;
      sHelmetHurt.messageId = AddMessage("{name} was hurt by the Rocky Helmet!", true);
      sBlockScript[&sHelmetHurt] = -2;
      sBalloonFloat = AddMessage("{name} floats in the air with its Air Balloon!", false);
    }
    sTerrainHeal = xb::Block();
    sTerrainHeal.kind = xb::BlockKind::Heal;
    sTerrainHeal.messageId = AddMessage("{name} was healed by the grassy terrain!", true);
    sBlockScript[&sTerrainHeal] = -2;
  }
  MvLoadMessages();
  for (xb::MoveDef& m : sDefs.moves) {
    PrepareBlocks(m.effects);
    if (m.chargeDonor != 0 && !m.chargeMessage.empty()) m.chargeMessageId = AddMessage(m.chargeMessage, false);
  }
  for (xb::AbilityDef& a : sDefs.abilities) {
    for (auto* v : {&a.switchIn, &a.endOfTurn, &a.ko, &a.contact, &a.switchOut, &a.beforeMove, &a.hit, &a.hitDealt, &a.fainted, &a.statDropped, &a.anyFaint, &a.berryEaten, &a.halfHp}) PrepareBlocks(*v);
    for (xb::Absorb& o : a.absorb) {
      std::string text = o.message;
      if (text.empty()) text = o.healPermille > 0 ? "{name} absorbed the move and restored HP!" : "{name} absorbed the move!";
      o.messageId = AddMessage(text, false);
    }
  }
  auto scripts = [&](std::vector<xb::Block>& blocks) {
    for (xb::Block& b : blocks) {
      if (b.kind != xb::BlockKind::Heal && b.kind != xb::BlockKind::Hurt && b.kind != xb::BlockKind::Recoil && b.kind != xb::BlockKind::Drain && b.kind != xb::BlockKind::HurtDealt) continue;
      sBlockScript[&b] = -2;
    }
  };
  for (xb::MoveDef& m : sDefs.moves) { scripts(m.effects); sMoves[m.id] = &m; }
  for (xb::AbilityDef& a : sDefs.abilities) {
    for (auto* v : {&a.switchIn, &a.endOfTurn, &a.ko, &a.contact, &a.switchOut, &a.beforeMove, &a.hit, &a.hitDealt, &a.fainted, &a.statDropped, &a.anyFaint, &a.berryEaten, &a.halfHp}) scripts(*v);
    if (a.name == "Parental Bond" && !a.parentalBond) { a.parentalBond = true; a.damageDealt.clear(); }
    for (const char* nm : kAllyNames) if (a.name == nm) sAnyAlly = true;
    sAbility[a.id] = &a;
    sAnyUnnerve |= a.unnerve; sAnyWind |= a.strongWind; sAnyStrong |= a.strongWeather != 0; sAnyInfiltrator |= a.infiltrator; sAnyDancer |= !a.dancer.empty();
  }
  for (const xb::MoveDef& m : sDefs.moves) {
    for (const xb::Block& b : m.effects) {
      (void)b;
    }
  }
  for (const xb::RuleSet& r : sDefs.ruleSets) {
    if (r.forceDouble) Log("not built yet, left out: force_double of the rule set ", r.name);
  }
  xd::hidden::SetTables(sDefs.hiddenNat, sDefs.hiddenRow);
  sDigest = xb::Digest(sDefs);
  sLoaded = true;
  Log("definitions: ", std::to_string(sDefs.moves.size()) + " moves, " + std::to_string(sDefs.abilities.size()) + " abilities, " + std::to_string(sDefs.ruleSets.size()) +
                           " rule sets, " + std::to_string(sMessages.size()) + " texts");
}

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts) {
  if (!sLoaded) return;
  for (const auto& a : sDefs.abilities) {
    if (a.nativeOverride) {
      if (!a.text.empty()) texts.emplace_back((0x7D0u << 20) | (kAbilityText + static_cast<uint32_t>(a.id) * 2 + 1), a.text);
      continue;
    }
    if (a.id >= 0 && xd::gen57::AbilityName(static_cast<uint32_t>(a.id)) != nullptr) continue;
    std::string shown = a.name;
    for (char& c : shown) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    texts.emplace_back((0x7D0u << 20) | (kAbilityText + static_cast<uint32_t>(a.id) * 2), shown);
    texts.emplace_back((0x7D0u << 20) | (kAbilityText + static_cast<uint32_t>(a.id) * 2 + 1), a.text.empty() ? a.name : a.text);
  }
  for (size_t i = 0; i < sMessages.size(); i++) texts.emplace_back((0x7D0u << 20) | (kMessageText + static_cast<uint32_t>(i)), sMessages[i]);
}

void InstallAbilityRows() {
  if (!sLoaded || sDefs.abilities.empty()) return;
  static bool done = false;
  if (done) return;
  done = true;
  uint32_t top = pokemon_tokusei_data_number;
  for (const auto& a : sDefs.abilities) {
    if (a.nativeOverride) {
      if (!a.text.empty() && !xd::xg::On() && static_cast<uint32_t>(a.id) < pokemon_tokusei_data_number)
        reinterpret_cast<uint32_t*>(pokemon_tokusei_data)[3 * a.id + 2] = (0x7D0u << 20) | (kAbilityText + static_cast<uint32_t>(a.id) * 2 + 1);
      continue;
    }
    xd::xg::SetAbilityRow(pokemon_tokusei_data, static_cast<uint32_t>(a.id), (0x7D0u << 20) | (kAbilityText + static_cast<uint32_t>(a.id) * 2),
                          (0x7D0u << 20) | (kAbilityText + static_cast<uint32_t>(a.id) * 2 + 1));
    if (static_cast<uint32_t>(a.id) + 1 > top) top = static_cast<uint32_t>(a.id) + 1;
  }
  Log("ability table grown: ", std::to_string(pokemon_tokusei_data_number) + " -> " + std::to_string(top) + " rows");
  pokemon_tokusei_data_number = top;
}

void AppendAbilityNames(std::vector<std::pair<std::string, int64_t>>& out) {
  if (!sLoaded) return;
  for (const auto& a : sDefs.abilities) if (!a.nativeOverride) out.emplace_back(a.name, a.id);
}

void EnsureInstalled() {
  if (!sLoaded || sInstalled) return;
  sInstalled = true;
  for (auto& it : sBlockScript) {
    const xb::Block& b = *it.first;
    it.second = MakeScript(b.kind == xb::BlockKind::Heal || b.kind == xb::BlockKind::Drain, b.messageId);
    if (it.second < 0) Log("no room or the game's script is not as read for a block at line ", std::to_string(b.line));
  }
  SetupScripts();
  if (const char* dump = std::getenv("XD_MODBATTLE_DUMP")) {
    for (const char* at = dump; *at != 0;) {
      const bool raw = at[0] == '0' && (at[1] == 'x' || at[1] == 'X');
      const int move = raw ? 0 : std::atoi(at);
      const uint16_t seq = raw ? 0 : wazaDB_GetSeqId(static_cast<uint16_t>(move));
      const uint32_t addr = raw ? static_cast<uint32_t>(std::strtoul(at, nullptr, 16)) : GetBe32(static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * seq)));
      const auto* bytes = static_cast<const uint8_t*>(PortXD_GameAddress(addr));
      std::string line;
      char hex[8];
      const int dumpLen = std::getenv("XD_MODBATTLE_DUMP_LEN") != nullptr ? std::atoi(std::getenv("XD_MODBATTLE_DUMP_LEN")) : 0x80;
      for (int i = 0; bytes != nullptr && i < dumpLen; i++) { std::snprintf(hex, sizeof hex, "%02X ", bytes[i]); line += hex; }
      std::fprintf(stderr, "[mod battle] script of move %d: effect place %u at 0x%08X: %s\n", move, seq, addr, line.c_str());
      while (*at != 0 && *at != ',') at++;
      if (*at == ',') at++;
    }
  }
  {
    uint8_t* o = sScripts2 + kOff2Switch;
    const auto* baton = static_cast<const uint8_t*>(PortXD_GameAddress(kBatonPass));
    if (baton != nullptr && baton[0] == 0x50 && baton[7] == 0x0A && baton[8] == 0x0B && baton[0x2E] == 0x53) {
      uint8_t* tail = o;
      std::memcpy(o, baton, 7); o += 7;
      std::memcpy(o, baton + 13, 0x30 - 13); o += 0x30 - 13;
      Relocate(tail, static_cast<size_t>(o - tail), 0x80415C93u, kScriptBase2 + kOff2Fail);
      {
        uint8_t* fl = sScripts2 + kOff2Fail;
        PutPort(fl, kCmdTraceFail);
        *fl++ = 0x29; PutBe32(fl, kWazaEnd);
      }
      static const struct { uint8_t at, op; int mode; } kChain[] = {{0, 0x50, -1}, {7, 0x51, -1}, {13, 0xE1, -1}, {16, 0x52, -1}, {19, 0x59, -1}, {21, 0x4D, -1},
                                                                    {23, 0x4E, 0}, {26, 0x74, -1}, {33, 0x4F, 0}, {40, 0x53, -1}};
      bool ok = true;
      for (const auto& c : kChain) if (tail[c.at] != c.op || tail[c.at + 1] != 0x11) ok = false;
      if (ok) {
        for (const auto& c : kChain) { tail[c.at + 1] = 0x12; if (c.mode == 0) tail[c.at + 2] = 0x00; }
        tail[6] = 0x00;
        sSwitchFaithful = true;
      } else Log("Baton Pass's script is not as read: the switch-out chain is not made", "");
    }
    PutPort(o, kCmdTraceEnd);
    *o++ = 0x29; PutBe32(o, kWazaEnd);
    {
      uint8_t* d = sScripts2 + kOff2Dance;
      *d++ = 0x00; *d++ = 0x02; *d++ = 0x04;
      PutPort(d, kCmdDance);
      *d++ = 0x29; PutBe32(d, kWazaEnd);
    }
    {
      uint8_t* t = sScripts2 + kOff2Picture;
      *t++ = 0x0A; *t++ = 0x0B; *t++ = 0x00;
      PutPort(t, kCmdImposterSay);
      *t++ = 0x3D;
    }
    {
      uint8_t* k = sScripts2 + kOff2Skip;
      *k++ = 0x29; PutBe32(k, kWazaEnd);
    }
    int ci = 0;
    for (const auto& m : sDefs.moves) {
      if (m.chargeDonor == 0) continue;
      if (ci >= kMaxCharge) { Log("too many two-turn moves, left out: ", m.name); continue; }
      const uint16_t seq = wazaDB_GetSeqId(static_cast<uint16_t>(m.chargeDonor));
      const auto* tbl = static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * seq));
      const auto* src = tbl != nullptr ? static_cast<const uint8_t*>(PortXD_GameAddress(GetBe32(tbl))) : nullptr;
      if (src == nullptr) { Log("the donor's script was not found: ", m.name); continue; }
      const uint32_t addr = GetBe32(tbl);
      uint8_t* dst = sScripts2 + kOff2Charge + kChargeStride * ci;
      const uint32_t base = kScriptBase2 + kOff2Charge + static_cast<uint32_t>(kChargeStride) * ci;
      const bool vanish = seq == wazaDB_GetSeqId(19);
      const size_t copyLen = vanish ? kVanishCopy : kChargeCopy;
      std::memcpy(dst, src, copyLen);
      int jumps = 0, tables = 0, vanishes = 0;
      for (size_t i = 0; i + 4 <= copyLen; i++) {
        const uint32_t v = GetBe32(dst + i);
        if (dst[i] == 0x80 && v >= addr && v < addr + copyLen) { PutBe32(dst + i, v - addr + base); jumps++; i += 3; }
      }
      if (vanish) {
        for (size_t i = 0; i + 8 <= copyLen; i++) {
          if (dst[i] == 0x2B && dst[i + 1] == 0x00 && dst[i + 2] == 0x80 && dst[i + 6] == ((m.chargeDonor >> 8) & 0xFF) && dst[i + 7] == (m.chargeDonor & 0xFF)) {
            dst[i + 6] = static_cast<uint8_t>(m.id >> 8); dst[i + 7] = static_cast<uint8_t>(m.id & 0xFF); vanishes++; i += 7;
          }
        }
        tables = vanishes;
      }
      if (m.chargeMessageId >= 0 && !vanish) {
        for (size_t i = 0; i + 5 <= copyLen; i++) {
          if (dst[i] == 0x14 && dst[i + 1] == 0x80 && dst[i + 2] == 0x2F) {
            if (tables == 0) for (int k = 0; k < 16; k++) PutBe32(dst + kChargeCopy + 4 * k, kBank | (kMessageText + static_cast<uint32_t>(m.chargeMessageId)));
            PutBe32(dst + i + 1, base + static_cast<uint32_t>(kChargeCopy));
            tables++;
          }
        }
      }
      sChargeIndex[m.id] = ci++;
      Log(("two-turn move " + m.name + ": ").c_str(), "the script of " + std::to_string(m.chargeDonor) + " copied (" + std::to_string(jumps) + " jumps, " + std::to_string(tables) + (vanish ? " vanish places)" : " message tables)"));
    }
    PortXD_AddScriptBlock(kScriptBase2, sScripts2, sizeof sScripts2);
    sPortScriptsReady = true;
  }
  PortXD_AddScriptBlock(kScriptBase, sScripts, sizeof sScripts);
  PutBe32(static_cast<uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * kSlot)), kScriptBase + kOffDispatch);
  for (const auto& m : sDefs.moves) {
    bool acts = !m.effects.empty() || m.chargeDonor != 0 || m.crit || m.ignoreBoosts || m.useTargetAttack || m.defendWithDef || m.firstTurnOnly || m.needsPhysicalHit || m.heatsUp;
    if (!acts) continue;
    auto* row = static_cast<uint8_t*>(wazaDataBiosGetPtr(static_cast<uint16_t>(m.id)));
    if (row == nullptr) continue;
    row[0x1C] = kSlot & 0xFF;
    row[0x1D] = kSlot >> 8;
    const bool ok = wazaDB_GetSeqId(static_cast<uint16_t>(m.id)) == kSlot;
    Log(ok ? "move uses the mod effect: " : "COULD NOT set the effect place of ", m.name + " (#" + std::to_string(m.id) + ")");
  }
}

bool PortCommand(uint8_t id) {
  Tick();
  EnsureInstalled();
  void* atk = Target(0x11);
  void* def = Target(0x12);
  const uint16_t move = atk != nullptr ? fightOutPokemon_GetUseWazaDataId(atk) : 0;
  const auto it = sMoves.find(move);
  switch (id) {
  case kCmdDispatch: {
    if (it == sMoves.end()) { fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailedWithMessage)); return true; }
    const xb::MoveDef& m = *it->second;
    if (m.chargeCarry && atk != nullptr && MonOf(atk).skyRefused) {
      Mon& sm = MonOf(atk);
      sm.skyRefused = false; sm.charging = 0;
      fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailedWithMessage));
      return true;
    }
    if (m.chargeDonor != 0) {
      const auto ci = sChargeIndex.find(move);
      if (ci != sChargeIndex.end()) { fightSeq_JumpWazaSeq(PortXD_GameAddress(kScriptBase2 + kOff2Charge + static_cast<uint32_t>(kChargeStride) * ci->second)); return true; }
    }
    if (m.special != 0 && SpecialNoEffect(m.special, atk, def)) { fightSeq_JumpWazaSeq(PortXD_GameAddress(kSkipScript)); return true; }
    if (m.special != 0 && SpecialStart(m.special, atk, def, move)) { fightSeq_JumpWazaSeq(PortXD_GameAddress(kSkipScript)); return true; }
    if (m.special != 0 && SpecialFails(m.special, atk, def)) { Log("built-in move: it fails: ", m.name); fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailedWithMessage)); return true; }
    const bool damaging = wazaDB_GetIryoku(move) > 0 && !(m.special != 0 && SpecialSoftens(m.special, atk, def));
    bool switchOut = false, foe = false, force = false;
    for (const auto& b : m.effects) {
      switchOut |= b.kind == xb::BlockKind::SwitchOut;
      force |= b.kind == xb::BlockKind::ForceSwitch;
      foe |= !b.onUser || b.onFoes;
    }
    if (m.needsPhysicalHit && atk != nullptr) {
      Mon& sm = MonOf(atk);
      const bool ok = sm.shellHit;
      Log(ok ? "Shell Trap: a physical move hit the user first: the move goes off, aimed at " : "Shell Trap: nothing hit the user first: the move fails, aimed at ", def != nullptr ? NickText(def) : "nobody");
      if (!ok) { fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailedWithMessage)); return true; }
    }
    if (m.firstTurnOnly) {
      void* user = atk;
      if (user != nullptr && sLastTurn > MonOf(user).entry + 1) { fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailedWithMessage)); return true; }
    }
    uint32_t off = damaging ? (switchOut ? kOffHitSwitch : force ? kOffHitForce : kOffHit) : (switchOut ? kOffFoeSwitch : foe ? kOffFoe : kOffSelf);
    fightSeq_JumpWazaSeq(ScriptAt(off));
    return true;
  }
  case kCmdSetup:
    sDealt = 0; sDealtTo = nullptr;
    return false;
  case kCmdAfter: case kCmdApply: {
    if (it == sMoves.end() || atk == nullptr) return false;
    const bool hit = id == kCmdApply || fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(atk)) != 0;
    if (!hit) return false;
    Run run;
    run.user = atk; run.other = def; run.move = move;
    const xb::AbilityDef* ab = AbilityOf(atk);
    RunBlocks(it->second->effects, run, ab != nullptr && ab->removesSecondary && id == kCmdAfter);
    return false;
  }
  case kCmdTraceStart: case kCmdTraceFail: case kCmdTraceEnd: {
    Log(id == kCmdTraceStart ? "switch chain: start" : id == kCmdTraceFail ? "switch chain: nobody can come in (the check jumped to the end)" : "switch chain: done",
        std::string(" attacker ") + (atk == nullptr ? "none" : OnPlayersSide(atk) ? "player's" : "foe's") + ", defender " + (def == nullptr ? "none" : OnPlayersSide(def) ? "player's" : "foe's") +
        ", defender irekae flag " + std::to_string(def != nullptr ? fightOutPokemon_GetIrekaetaFlag(def) : -1));
    return false;
  }
  case kCmdDance: {
    if (atk == nullptr || sDanceMove == 0) return false;
    const uint16_t copy = sDanceMove;
    void* target = fightSeqSelectDefensePokemonPtr(atk, copy, fightFloor_GetFightType(0), 0, 1, 1, -1);
    fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, target);
    ServerStatusFlag &= ~0x400u;
    Log("Dancer: copies the dance move ", std::to_string(copy));
    const auto* table = static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * wazaDB_GetSeqId(copy)));
    if (table == nullptr) return false;
    fightSeq_JumpWazaSeq(PortXD_GameAddress(GetBe32(table)));
    return true;
  }
  case kCmdForce: {
    if (def == nullptr || atk == nullptr || def == atk || !Alive(def)) return false;
    void* pk = fightOutPokemonGetPokemonPtr(def);
    if (pk == nullptr || pokemon_GetHp(pk) == 0 || fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(atk)) == 0) return false;
    const auto* table = static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * kRoarSeq));
    if (table == nullptr) return false;
    const uint32_t roar = GetBe32(table);
    const auto* bytes = static_cast<const uint8_t*>(PortXD_GameAddress(roar + 35));
    if (bytes == nullptr || bytes[0] != 0x90) { Log("Roar's script is not as read: forced switch left out", ""); return false; }
    fightSeq_JumpWazaSeq(PortXD_GameAddress(roar + 35));
    return true;
  }
  case kCmdImposterSay: {
    void* user = sImpUser;
    if (user != nullptr) {
      fightWazaSetUseWazaStatus(fightOutPokemon_GetFightWazaPtr(user), sImpPrevMove);
      if (sImpKeepAtk != nullptr) fightFloor_SetAttackPokemonPtr(nullptr, sImpKeepAtk);
      if (sImpKeepDef != nullptr) fightFloor_SetDefPokemonAndAtkFightWazaTargetId(nullptr, sImpKeepDef);
      if (sImpFoe != nullptr) fightMsgctrlSetValue(0xD, reinterpret_cast<uintptr_t>(fightOutPokemonGetNamePtr(sImpFoe)));
      Say(sImpMsg, user);
    }
    sImpUser = sImpFoe = sImpKeepAtk = sImpKeepDef = nullptr;
    return false;
  }
  case kCmdStrongSay: {
    const int msg = sStrongPendingSay;
    sStrongPendingSay = -1;
    Say(msg, atk);
    return false;
  }
  case kCmdAbsorb: {
    if (sAbsorbEntry == nullptr) return false;
    const xb::Absorb& a = *sAbsorbEntry;
    void* holder = sAbsorbing != nullptr ? def : nullptr;
    sAbsorbEntry = nullptr; sAbsorbing = nullptr;
    if (holder == nullptr) return false;
    if (a.healPermille > 0 && fightOutPokemonIsHpMantan(holder) == 0) {
      HealWith(holder, HealAmount(holder, a.healPermille), -1, true);
    }
    Say(a.messageId, holder);
    if (a.stat != 0) ChangeStat(holder, a.stat, a.stages);
    return false;
  }
  default:
    return false;
  }
}

namespace {
int WeightOf(void* fop) {
  int w = pokemonDB_GetWeight(figthOutPokemonGetPokemonDataId(fop));
  const uint16_t ab = fightOutPokemonGetTokuseiDataId(fop);
  if (ab == 134) w *= 2;
  else if (ab == 135) w /= 2;
  w -= MvWeightLoss(fop);
  return w < 1 ? 1 : w;
}
int FormulaPower(int formula, void* atk, void* def) {
  switch (formula) {
  case 1: {
    const int r = WeightOf(atk) / WeightOf(def);
    return r >= 5 ? 120 : r >= 4 ? 100 : r >= 3 ? 80 : r >= 2 ? 60 : 40;
  }
  case 2: {
    const uint32_t us = fightOutPokemonGetNowNimbleness(atk, 0, 0, 0, nullptr), them = std::max<uint32_t>(1, fightOutPokemonGetNowNimbleness(def, 0, 0, 0, nullptr));
    const uint32_t r = us / them;
    return r >= 4 ? 150 : r >= 3 ? 120 : r >= 2 ? 80 : r >= 1 ? 60 : 40;
  }
  case 3: {
    auto* p = static_cast<uint8_t*>(atk);
    const uint8_t v[7] = {fightOutPokemonBiosGetAbicntPhyAtk(p), fightOutPokemonBiosGetAbicntPhyDef(p), fightOutPokemonBiosGetAbicntNimbleness(p),
                          fightOutPokemonBiosGetAbicntSpeAtk(p), fightOutPokemonBiosGetAbicntSpeDef(p), fightOutPokemonBiosGetAbicntAverage(p),
                          fightOutPokemonBiosGetAbicntAvoid(p)};
    int up = 0;
    for (uint8_t s : v) if (s > 6) up += s - 6;
    return 20 + 20 * up;
  }
  default: return 0;
  }
}
}

uint16_t PowerOf(uint16_t waza, uint16_t power, void* attacker, void* defender) {
  const auto it = sMoves.find(waza);
  if (it == sMoves.end() || (it->second->power.empty() && it->second->powerFormula == 0 && it->second->special == 0)) return 0;
  int32_t p = power != 0 ? power : wazaDB_GetIryoku(waza);
  if (p <= 0) return 0;
  bool changed = false;
  if (it->second->special != 0) { if (const int sp = SpecialPower(it->second->special, p, attacker, defender)) { p = sp; changed = true; } }
  if (it->second->powerFormula != 0 && attacker != nullptr && defender != nullptr) {
    if (const int fp = FormulaPower(it->second->powerFormula, attacker, defender)) {
      static int shown = 0;
      if (shown++ < 4) std::fprintf(stderr, "[mod battle] power formula of %s: %d\n", it->second->name.c_str(), fp);
      p = fp; changed = true;
    }
  }
  Cx cx;
  cx.holder = attacker; cx.other = defender; cx.move = waza;
  for (const auto& r : it->second->power) {
    if (!All(r.when, cx)) continue;
    p = p * r.percent / 100;
    changed = true;
  }
  if (!changed) return 0;
  return static_cast<uint16_t>(std::max(1, std::min(p, 65000)));
}

namespace {
struct AuraScan { int type; int percent; bool broken; bool found; };
int32_t ScanAura(void* fop, uint16_t, void* data) {
  auto* s = static_cast<AuraScan*>(data);
  if (!Alive(fop)) return 1;
  const xb::AbilityDef* a = AbilityOf(fop);
  if (a == nullptr) return 1;
  if (a->auraType == s->type) { s->found = true; s->percent = a->auraPercent; }
  if (a->breaksAuras) s->broken = true;
  return 1;
}
const xb::Convert* ConvertFor(void* attacker, uint16_t waza, uint16_t type) {
  const xb::AbilityDef* a = AbilityOf(attacker);
  if (a == nullptr || a->convert.empty()) return nullptr;
  Cx cx;
  cx.holder = attacker; cx.move = waza; cx.type = type;
  for (const auto& k : a->convert) {
    if ((k.from < 0 || k.from == type) && All(k.when, cx) && !(k.to == 18 && !xd::modern::Loaded())) return &k;
  }
  return nullptr;
}
int32_t AuraAndConvert(void* attacker, void* defender, uint16_t waza, uint16_t type, int32_t damage) {
  (void)defender;
  if (const xb::Convert* k = ConvertFor(attacker, waza, type); k != nullptr && wazaDB_GetIryoku(waza) > 0) {
    int percent = k->percent;
    if (percent == 120 && xd::rulegen::Gen() >= 4 && xd::rulegen::Gen() == 6) {
      const xb::AbilityDef* ca = AbilityOf(attacker);
      if (ca != nullptr && (ca->name == "Pixilate" || ca->name == "Aerilate" || ca->name == "Refrigerate")) percent = 130;
    }
    damage = Scale(damage, percent);
  }
  const uint16_t shownType = [&]() { const xb::Convert* k = ConvertFor(attacker, waza, type); return k != nullptr ? static_cast<uint16_t>(k->to) : type; }();
  AuraScan s{shownType, 133, false, false};
  fightFloorLoopValidFightOutPokemon(nullptr, ScanAura, &s, 0);
  if (s.found) damage = Scale(damage, s.broken ? 75 : s.percent);
  return damage;
}
}

static void* AllyOf(void* f) {
  if (f == nullptr) return nullptr;
  void* ary[8] = {};
  const uint16_t n = std::min<uint16_t>(8, fightFloorGetFightOutPokemonPtrAry(nullptr, 1, 1, f, ary));
  for (uint16_t i = 0; i < n; i++) if (ary[i] != nullptr && ary[i] != f && Alive(ary[i])) return ary[i];
  return nullptr;
}
static bool AllyHas(void* f, const char* name) {
  if (!sAnyAlly) return false;
  void* ally = AllyOf(f);
  const xb::AbilityDef* a = ally != nullptr ? AbilityOf(ally) : nullptr;
  return a != nullptr && a->name == name;
}
static bool SelfOrAllyHas(void* f, const char* name) {
  if (!sAnyAlly || f == nullptr) return false;
  const xb::AbilityDef* own = AbilityOf(f);
  return (own != nullptr && own->name == name) || AllyHas(f, name);
}
uint16_t TypeOf(void* fop, uint8_t index, uint16_t type);
uint8_t WazaType(void* fop, uint8_t type) {
  if (!sLoaded || fop == nullptr) return type;
  const uint16_t move = fightOutPokemon_GetUseWazaDataId(fop);
  if (move == 0) return type;
  if (const auto mit = sMoves.find(move); mit != sMoves.end() && mit->second->typeFromUser) return static_cast<uint8_t>(TypeOf(fop, 0, fightOutPokemonGetZokuseiDataId(fop, 0)));
  if (const auto sit = sMoves.find(move); sit != sMoves.end() && sit->second->special == kSpTechnoBlast) { const int t = TechnoType(fop); if (t >= 0) { static int shown = 0; if (shown++ < 3) Log("Techno Blast: the type follows the Genesect form: type ", std::to_string(t)); return static_cast<uint8_t>(t); } }
  if (const xb::Convert* k = ConvertFor(fop, move, type); k != nullptr && wazaDB_GetIryoku(move) > 0) type = static_cast<uint8_t>(k->to);
  if (const int o = MvTypeOverride(fop, type); o >= 0) return static_cast<uint8_t>(o);
  return type;
}

bool StrongWindOn();
void StrongSync(void* leaving, bool say);
int32_t Damage(void* attacker, void* defender, uint16_t waza, uint16_t type, int32_t damage) {
  if (sLoaded && attacker != nullptr && defender != nullptr && damage > 0) {
    if (const int g = MvGambitHp(attacker, waza); g > 0) return g;
    if (MvMinimizeBonus(defender, waza)) damage *= 2;
  }
  if (!sLoaded || attacker == nullptr || defender == nullptr || damage <= 2) return damage;
  if (xd::forms::DisguiseIntact(defender) && wazaDB_GetIryoku(waza) > 0) return 0;
  if (const int terrain = TerrainNow()) {
    const uint16_t ty = type;
    if (Grounded(attacker)) {
      if ((terrain == 1 && ty == 12) || (terrain == 2 && ty == 13) || (terrain == 3 && ty == 14)) damage = Scale(damage, 150);
    }
    if (Grounded(defender)) {
      if (terrain == 4 && ty == 16) damage = Scale(damage, 50);
      if (terrain == 1 && (waza == 89 || waza == 222 || waza == 543)) damage = Scale(damage, 50);
    }
  }
  damage = AuraAndConvert(attacker, defender, waza, type, damage);
  if (sPbSecond) { const xb::AbilityDef* pb = AbilityOf(attacker); if (pb != nullptr && pb->parentalBond) damage = Scale(damage, xd::rulegen::Gen() == 6 ? 50 : 25); }
  if (waza == 614 && xd::forms::AshGreninja(attacker)) { damage = Scale(damage, 133); Log("Battle Bond: Ash-Greninja's Water Shuriken is stronger", ""); }
  if (sVeilEnd[OnPlayersSide(defender) ? 0 : 1] >= sLastTurn && fightWaza_GetCritical(fightOutPokemon_GetFightWazaPtr(attacker)) != 2 &&
      !(sAnyInfiltrator && AbilityOf(attacker) != nullptr && AbilityOf(attacker)->infiltrator)) damage = Scale(damage, 67);
  if (sAnyAlly) {
    if (const xb::AbilityDef* dd = AbilityOf(defender); dd != nullptr && dd->name == "Telepathy" && attacker != defender && AllyOf(defender) == attacker) { Log("Telepathy: the partner's move does nothing to it", ""); return 0; }
    if (AllyHas(defender, "Friend Guard")) { damage = Scale(damage, 75); Log("Friend Guard: the partner takes less damage", ""); }
    if (AllyHas(attacker, "Battery") && PortXD_SplitTypeKind(type) == 2) { damage = Scale(damage, 130); Log("Battery: the partner's special move is stronger", ""); }
  }
  const xb::AbilityDef* a = AbilityOf(attacker);
  const xb::AbilityDef* d = AbilityOf(defender);
  if (a == nullptr && d == nullptr) return damage;
  Cx atk;
  atk.holder = attacker; atk.other = defender; atk.move = waza; atk.type = type;
  Cx def;
  def.holder = defender; def.other = attacker; def.move = waza; def.type = type;
  PortXD_SplitCheckDarkWaza(waza);
  const int kind = PortXD_SplitTypeKind(type);
  if (a != nullptr) {
    for (const auto& r : a->damageDealt) if (All(r.when, atk)) damage = Scale(damage, r.percent);
    for (const auto& s : a->statMods) {
      if (!All(s.when, atk)) continue;
      if ((s.stat == 1 && kind == 1) || (s.stat == 4 && kind == 2)) damage = Scale(damage, s.percent);
    }
  }
  if (d != nullptr) {
    for (const auto& r : d->damageTaken) if (All(r.when, def)) damage = Scale(damage, r.percent);
    for (const auto& s : d->statMods) {
      if (!All(s.when, def)) continue;
      if ((s.stat == 2 && kind == 1) || (s.stat == 5 && kind == 2)) damage = Scale(damage, 10000 / s.percent);
    }
  }
  return damage;
}

uint8_t Accuracy(uint16_t waza, uint8_t avg) {
  if (sPbSecond) return 255;
  if (sLoaded && avg != 0 && avg < 255) { void* mini = Target(0x12); if (mini != nullptr && MvMinimizeBonus(mini, waza)) return 255; }
  if (sLoaded && avg != 0 && avg < 255 && waza != 12 && waza != 32 && waza != 90 && waza != 329) {
    void* lifted = Target(0x12);
    if (lifted != nullptr && MvGroundState(lifted) < 0) { static int told = 0; if (told++ < 6) Log("Telekinesis: the lifted target is hit for sure: accuracy ", std::to_string(avg) + " -> 255"); return 255; }
  }
  if (sLoaded && avg == 0) {
    const auto nit = sMoves.find(waza);
    if (nit != sMoves.end() && nit->second->special != 0 && wazaDB_GetIryoku(waza) > 0) return 255;
  }
  if (sLoaded && avg != 0 && avg < 255) {
    void* atk = Target(0x11);
    void* def = Target(0x12);
    if (AllyHas(atk, "Victory Star")) { avg = static_cast<uint8_t>(std::min(100, avg * 110 / 100)); Log("Victory Star: the partner's move is more accurate", ""); }
    Cx cx;
    cx.holder = atk; cx.other = def; cx.move = waza;
    if (const xb::AbilityDef* d = AbilityOf(def)) for (const auto& r : d->accuracyAgainst) if (r.accuracy >= 0 && All(r.when, Cx{def, atk, waza, 0}) && avg > r.accuracy) avg = static_cast<uint8_t>(r.accuracy);
    if (const xb::AbilityDef* a = AbilityOf(atk)) for (const auto& r : a->accuracyDealt) if (All(r.when, cx)) avg = static_cast<uint8_t>(std::min(100, avg * r.percent / 100));
  }
  const auto it = sMoves.find(waza);
  if (it == sMoves.end() || it->second->accuracy.empty() || avg == 0) return avg;
  Cx cx;
  cx.holder = Target(0x11); cx.other = Target(0x12); cx.move = waza;
  for (const auto& r : it->second->accuracy) if (All(r.when, cx)) avg = static_cast<uint8_t>(r.accuracy);
  return avg;
}

uint32_t CriticalValue(uint32_t value) {
  if (!sLoaded || value != 1) return value;
  void* atk = Target(0x11);
  if (atk == nullptr) return value;
  const auto it = sMoves.find(fightOutPokemon_GetUseWazaDataId(atk));
  if (const xb::AbilityDef* a = AbilityOf(atk)) {
    Cx cx; cx.holder = atk; cx.other = Target(0x12); cx.move = fightOutPokemon_GetUseWazaDataId(atk);
    if (!a->critWhen.empty() && All(a->critWhen, cx)) {
      void* d = Target(0x12);
      const uint16_t ab = d != nullptr ? fightOutPokemonGetTokuseiDataId(d) : 0;
      if (ab != 4 && ab != 0x4B && wazaDB_GetIryoku(cx.move) > 0) return 2;
    }
  }
  if (MvLaserFocused(atk)) { static int told = 0; if (told++ < 6) Log("Laser Focus: this move is a critical hit", ""); void* d = Target(0x12); const uint16_t ab = d != nullptr ? fightOutPokemonGetTokuseiDataId(d) : 0; if (ab != 4 && ab != 0x4B) return 2; }
  if (it == sMoves.end() || it->second->crit != 1) return value;
  void* def = Target(0x12);
  if (def != nullptr) { const uint16_t ab = fightOutPokemonGetTokuseiDataId(def); if (ab == 4 || ab == 0x4B) return value; }
  return 2;
}

void AfterCritical() {
  if (!sLoaded) return;
  void* atk = Target(0x11);
  if (atk == nullptr) return;
  void* fw = fightOutPokemon_GetFightWazaPtr(atk);
  const uint32_t v = fightWaza_GetCritical(fw);
  const uint32_t nv = CriticalValue(v);
  if (nv != v) fightWaza_SetCritical(fw, nv);
}

namespace {
void* sFoulAtk = nullptr; void* sFoulDef = nullptr; void* sPsyDef = nullptr;
}
DamageGuard::DamageGuard(void* attacker, void* defender, uint16_t waza) {
  if (!sLoaded || attacker == nullptr || defender == nullptr) return;
  const auto it = sMoves.find(waza);
  if (it == sMoves.end()) return;
  const xb::MoveDef& m = *it->second;
  if (m.special == kSpSpectralThief) MvBeforeDamage(attacker, defender, m.special);
  if (!m.ignoreBoosts && !m.useTargetAttack && !m.defendWithDef) return;
  atk_ = attacker; def_ = defender;
  auto* a = static_cast<uint8_t*>(attacker);
  auto* d = static_cast<uint8_t*>(defender);
  saved_[0] = fightOutPokemonBiosGetAbicntPhyAtk(a);
  saved_[1] = fightOutPokemonBiosGetAbicntPhyDef(d);
  saved_[2] = fightOutPokemonBiosGetAbicntSpeDef(d);
  on_ = true;
  if (m.ignoreBoosts) { fightOutPokemonBiosSetAbicntPhyDef(d, 6); fightOutPokemonBiosSetAbicntSpeDef(d, 6); }
  if (m.useTargetAttack) {
    fightOutPokemonBiosSetAbicntPhyAtk(a, fightOutPokemonBiosGetAbicntPhyAtk(d));
    sFoulAtk = fightOutPokemonGetPokemonPtr(attacker); sFoulDef = fightOutPokemonGetPokemonPtr(defender);
  }
  if (m.defendWithDef) {
    fightOutPokemonBiosSetAbicntSpeDef(d, m.ignoreBoosts ? 6 : saved_[1]);
    sPsyDef = fightOutPokemonGetPokemonPtr(defender);
  }
}
DamageGuard::~DamageGuard() {
  if (!on_) return;
  fightOutPokemonBiosSetAbicntPhyAtk(static_cast<uint8_t*>(atk_), saved_[0]);
  fightOutPokemonBiosSetAbicntPhyDef(static_cast<uint8_t*>(def_), saved_[1]);
  fightOutPokemonBiosSetAbicntSpeDef(static_cast<uint8_t*>(def_), saved_[2]);
  sFoulAtk = sFoulDef = sPsyDef = nullptr;
}
uint16_t PhyAtkRead(void* pokemon) {
  if (const int o = SplitRead(pokemon, 0)) return static_cast<uint16_t>(o);
  if (sFoulAtk != nullptr && pokemon == sFoulAtk) {
    static int shown = 0;
    if (shown++ < 3) std::fprintf(stderr, "[mod battle] Foul Play: Attack read from the target (%u instead of %u)\n", pokemon_GetPhyAtk(sFoulDef), pokemon_GetPhyAtk(pokemon));
    return pokemon_GetPhyAtk(sFoulDef);
  }
  return 0;
}
bool UsesPhysicalDefense(void* pokemon) { return sPsyDef != nullptr && pokemon == sPsyDef; }
uint16_t PhyDefRead(void* pokemon) {
  if (const int o = SplitRead(pokemon, 1)) return static_cast<uint16_t>(o);
  return MvWonderRoom() ? pokemon_GetSpeDef(pokemon) : 0;
}
uint16_t SpeAtkRead(void* pokemon) { return static_cast<uint16_t>(SplitRead(pokemon, 2)); }
uint16_t SpeDefRead(void* pokemon) {
  if (const int o = SplitRead(pokemon, 3)) return static_cast<uint16_t>(o);
  if (MvWonderRoom() && !UsesPhysicalDefense(pokemon)) return pokemon_GetPhyDef(pokemon);
  if (UsesPhysicalDefense(pokemon)) {
    if (MvWonderRoom()) return pokemon_GetSpeDef(pokemon);
    static int shown = 0;
    if (shown++ < 3) std::fprintf(stderr, "[mod battle] Psyshock: Sp. Def read as Defense (%u instead of %u)\n", pokemon_GetPhyDef(pokemon), pokemon_GetSpeDef(pokemon));
    return pokemon_GetPhyDef(pokemon);
  }
  return pokemon_GetSpeDef(pokemon);
}

uint32_t Speed(void* fop, uint32_t speed) {
  speed = MvSpeed(fop, speed);
  const xb::AbilityDef* a = AbilityOf(fop);
  if (a == nullptr) return speed;
  Cx cx;
  cx.holder = fop;
  for (const auto& s : a->statMods) if (s.stat == 3 && All(s.when, cx)) speed = speed * static_cast<uint32_t>(s.percent) / 100;
  return speed;
}

int PriorityOf(void* fop, uint16_t waza, int pri) {
  const xb::AbilityDef* a = AbilityOf(fop);
  if (a == nullptr || waza == 0) return pri;
  Cx cx;
  cx.holder = fop; cx.move = waza;
  const bool galeWings = a->name == "Gale Wings" && xd::rulegen::Gen() == 6;
  for (const auto& r : a->priority) {
    if (galeWings) {
      std::vector<xb::Condition> without;
      for (const auto& c : r.when) if (c.kind != xb::Cond::FullHp) without.push_back(c);
      if (All(without, cx)) {
        pri += r.add;
        static int told = 0;
        if (told++ < 6) Log("Gale Wings (Gen 6 rules): the Flying move gets +1 priority at any HP: priority ", std::to_string(pri));
      }
    } else if (All(r.when, cx)) pri += r.add;
  }
  return pri;
}

void FlushDrops();
bool StatusBlocked(void* p, uint8_t effect) {
  if (const int terrain = TerrainNow()) {
    const int e = effect & 0x3F;
    if (p != nullptr && Grounded(p) && ((terrain == 2 && e == 1) || (terrain == 4 && e >= 1 && e <= 7))) return true;
  }
  if (sAnyAlly && (effect & 0x3F) == 1 && p != Target(0x11) && SelfOrAllyHas(p, "Sweet Veil")) { Log("Sweet Veil: the partner cannot fall asleep", ""); return true; }
  if (sAnyAlly && p != Target(0x11) && HasType(p, 12) && SelfOrAllyHas(p, "Flower Veil")) {
    const int fe = effect & 0x3F;
    if ((fe >= 1 && fe <= 7) || (fe >= 22 && fe <= 28) || (fe >= 46 && fe <= 52)) { Log("Flower Veil: a Grass-type partner is protected", ""); Say(sMsgFlowerVeil, p); return true; }
  }
  const xb::AbilityDef* a = AbilityOf(p);
  if (a == nullptr) return false;
  int e = effect & 0x3F;
  if (a->contrary && ((e >= 15 && e <= 28) || (e >= 39 && e <= 52))) {
    const bool up = (e >= 15 && e <= 21) || (e >= 39 && e <= 45);
    e = up ? e + 7 : e - 7;
    ServerWork[3] = static_cast<uint8_t>((ServerWork[3] & 0xC0) | e);
  }
  if (p == Target(0x11)) return false;
  if (e >= 1 && e <= 9) {
    const bool majorOnly = a->id == 213 || (a->id == 197 && xd::forms::MiniorInMeteor(p));
    if (a->id == 197 && !majorOnly) return false;
    for (int c : a->statusBlock) if ((c == 0 && (!majorOnly || e <= 6 || e == 9)) || c == e) return true;
    if (a->id == 197 && majorOnly && (e <= 6 || e == 9)) return true;
    return false;
  }
  int stat = 0;
  if (e >= 22 && e <= 28) stat = e - 21;
  else if (e >= 46 && e <= 52) stat = e - 45;
  if (stat != 0) {
    for (int s : a->statDropBlock) if (s == 0 || s == stat) return true;
    if (!a->statDropped.empty()) { sDropReact = p; SnapshotStages(p, sDropBefore); sDropCheck = true; }
  }
  return false;
}

int CondChgPre(uint8_t flags) {
  if (!sLoaded || UserWork == nullptr) return 0;
  void* atk = Target(0x11);
  void* p = (flags & 0x40) ? atk : Target(0x12);
  if (sAnyAlly && Alive(p) && p != atk && !(flags & 0x40) && HasType(p, 12) && SelfOrAllyHas(p, "Flower Veil")) {
    const uint8_t pk = UserWork[0x1601E] & 0xF0;
    if (pk == 0x90 || pk == 0xA0) { Log("Flower Veil: a Grass-type partner's stat drop is refused", ""); Say(sMsgFlowerVeil, p); return 1; }
  }
  const xb::AbilityDef* a = AbilityOf(p);
  if (a == nullptr || !Alive(p)) return 0;
  uint8_t packed = UserWork[0x1601E];
  uint8_t para = packed & 0xF0;
  const int stat = packed & 0x0F;
  if (a->contrary && (para == 0x10 || para == 0x20 || para == 0x90 || para == 0xA0)) {
    para = static_cast<uint8_t>(para ^ 0x80);
    UserWork[0x1601E] = static_cast<uint8_t>(para | stat);
    Log("Contrary: the stat change of the move is turned round: stat ", std::to_string(stat) + (para & 0x80 ? " down" : " up"));
  }
  const bool drop = para == 0x90 || para == 0xA0;
  if (drop && !(flags & 0xC0) && p != atk && stat >= 1 && stat <= 7) {
    for (int s : a->statDropBlock) {
      if (s != 0 && s != stat) continue;
      const auto it = sMsgDropBlock.find({a, s});
      Log("stat drop refused by the ability: stat ", std::to_string(stat));
      if (it != sMsgDropBlock.end()) Say(it->second, p);
      return 1;
    }
  }
  return 0;
}

bool NoContact(void* attacker) {
  if (!sLoaded) return false;
  const xb::AbilityDef* a = AbilityOf(attacker);
  return a != nullptr && a->noContact;
}

bool Comatose(void* fop) { return ComatoseMon(fop); }
static bool Uncopyable(uint16_t id) {
  if (id == 25 || id == 36 || id == 59) return true;
  if (id < 256 && sAbility[id] != nullptr) {
    static const char* const kNames[] = {"Imposter", "Illusion", "Stance Change", "Schooling", "Shields Down", "Comatose", "Disguise", "Battle Bond", "Power Construct", "RKS System", "Zen Mode", "Receiver", "Power of Alchemy", "Flower Gift", "Multitype"};
    for (const char* n : kNames) if (sAbility[id]->name == n) return true;
  }
  return false;
}
void AnyFaint(void* fainted) {
  if (!sLoaded || fainted == nullptr) return;
  if (sAnyAlly) {
    void* ary[8] = {};
    const uint16_t n = std::min<uint16_t>(8, fightFloorGetFightOutPokemonPtrAry(nullptr, 0, 1, fainted, ary));
    const uint16_t ab = fightOutPokemonGetTokuseiDataId(fainted);
    for (uint16_t i = 0; i < n; i++) {
      void* o = ary[i];
      const xb::AbilityDef* ad = o != nullptr && o != fainted && Alive(o) ? AbilityOf(o) : nullptr;
      if (ad == nullptr || (ad->name != "Receiver" && ad->name != "Power of Alchemy") || Uncopyable(ab)) continue;
      EnsureInstalled();
      fightOutPokemonSetTokuseiDataId(o, ab);
      Log("Receiver / Power of Alchemy: the partner takes on the ability ", std::to_string(ab));
      Say(sMsgReceiver, o);
    }
  }
  for (uint8_t b = 0; b < 4; b++) {
    void* o = fightFloorGetFightOutBanmeToValidFightOutPokemon(nullptr, b);
    const xb::AbilityDef* ad = Alive(o) && o != fainted ? AbilityOf(o) : nullptr;
    if (ad == nullptr || ad->anyFaint.empty()) continue;
    Log("a Pokemon fainted: the ability of another Pokemon on the field answers: ", ad->name);
    Run run; run.user = o; run.other = fainted;
    RunBlocks(ad->anyFaint, run);
  }
}

namespace {
struct FieldScan { void* holder = nullptr; bool found = false; };
int32_t ScanUnnerve(void* f, uint16_t, void* data) {
  auto* s = static_cast<FieldScan*>(data);
  if (Alive(f) && f != s->holder && OnPlayersSide(f) != OnPlayersSide(s->holder)) { const xb::AbilityDef* a = AbilityOf(f); if (a != nullptr && a->unnerve) s->found = true; }
  return 1;
}
}

namespace {
constexpr uint16_t kRowSunLasting = 0x4F, kRowRainLasting = 0x50;
struct StrongScan { void* leaving = nullptr; int kind = 0; bool found = false; };
int32_t ScanStrong(void* f, uint16_t, void* data) {
  auto* s = static_cast<StrongScan*>(data);
  if (Alive(f) && f != s->leaving) { const xb::AbilityDef* a = AbilityOf(f); if (a != nullptr && a->strongWeather == s->kind) s->found = true; }
  return 1;
}
bool StrongRowOn(int kind) {
  if (kind == 6) return fightFloorGetNowTenkouDataId(nullptr, 0) == 6;
  return fightFloorIsJoutaiDataId(nullptr, kind == 1 ? kRowSunLasting : kRowRainLasting) == 1;
}
const char* StrongName(int kind) { return kind == 1 ? "Desolate Land: extremely harsh sunlight" : kind == 2 ? "Primordial Sea: heavy rain" : "Delta Stream: strong winds"; }
void StrongEnd(bool say) {
  const int kind = sStrong;
  sStrong = 0;
  sStrongWriting = true;
  if (kind == 6) PortXD_SetStrongWinds(0);
  else fightFloorInitJoutaiDataId(nullptr, kind == 1 ? kRowSunLasting : kRowRainLasting);
  sStrongWriting = false;
  Log(StrongName(kind), say ? " ends (no Pokemon with the ability is left on the field)" : " ends (its owner went back; the words follow when the next Pokemon appears)");
  if (say) Say(sMsgStrongEnd[kind], sStrongHolder);
  else sStrongEndSay = kind;
}
}
bool StrongWindOn() { return sStrong == 6 && StrongRowOn(6); }

void StrongSync(void* leaving, bool say) {
  if (!sLoaded || !sAnyStrong || sStrong == 0) return;
  if (!StrongRowOn(sStrong)) { Log(StrongName(sStrong), " is no longer on the field"); sStrong = 0; return; }
  StrongScan s; s.leaving = leaving; s.kind = sStrong;
  fightFloorLoopValidFightOutPokemon(nullptr, ScanStrong, &s, 0);
  if (!s.found) StrongEnd(say);
}

void StrongStart(void* p, int kind) {
  if (sStrong == kind && StrongRowOn(kind)) { sStrongHolder = p; return; }
  sStrongWriting = true;
  if (fightFloorGetNowTenkouDataId(nullptr, 0) == 6) PortXD_SetStrongWinds(0);
  if (kind == 6) PortXD_SetStrongWinds(1);
  else fightFloorWriteJoutaiDataId(nullptr, kind == 1 ? kRowSunLasting : kRowRainLasting, 0);
  sStrongWriting = false;
  sStrong = kind;
  sStrongHolder = p;
  Log(StrongName(kind), " begins (the game's weather value " + std::to_string(fightFloorGetNowTenkouDataId(nullptr, 0)) + ")");
  Say(sMsgStrongStart[kind], p);
}

bool GameStatLineSkipped() {
  if (sRepTarget == nullptr) return false;
  uint8_t now[7]; SnapshotStages(sRepTarget, now);
  return std::memcmp(now, sRepBefore, 7) != 0;
}
bool StrongWeatherRefuses(uint16_t row) {
  if (!sLoaded || sStrongWriting || (sStrong != 1 && sStrong != 2) || row < kRowSunLasting || row > 0x56 || !StrongRowOn(sStrong)) return false;
  static int told = 0;
  if (told++ < 8) Log(StrongName(sStrong), std::string(": another weather was refused (the game's row ") + std::to_string(row) + ")");
  return true;
}
void* StrongWeatherMoveBlock(uint16_t row) {
  if (!StrongWeatherRefuses(row)) return nullptr;
  EnsureInstalled();
  sStrongPendingSay = sMsgStrongBlock[sStrong];
  return ScriptAt(kOffStrongSay);
}
void* StrongWindsBlockScript() {
  if (!sLoaded || sMsgStrongBlock[6] < 0) return nullptr;
  EnsureInstalled();
  sStrongPendingSay = sMsgStrongBlock[6];
  return ScriptAt(kOffStrongSay);
}
bool StrongWeatherStopsMove(void* attacker, uint16_t waza, uint32_t type, uint8_t* result) {
  if (!sLoaded || (sStrong != 1 && sStrong != 2) || attacker == nullptr || waza == 0 || wazaDB_GetIryoku(waza) == 0) return false;
  if (Weather() != sStrong) return false;
  if (type != (sStrong == 2 ? 10u : 11u)) return false;
  EnsureInstalled();
  static int told = 0;
  if (told++ < 8) Log(StrongName(sStrong), std::string(sStrong == 2 ? ": a Fire" : ": a Water") + " move fails (move " + std::to_string(waza) + ")");
  sStrongPendingSay = sMsgFizzle[sStrong];
  fightSeq_JumpWazaSeq(ScriptAt(kOffStrongMove + (fightOutPokemon_GetPassPpdecFlag(attacker) ? 0x10 : 0)));
  *result = 1;
  return true;
}
uint16_t StrongWindAnswer(uint16_t defenderType, uint16_t r) {
  if (!sLoaded || sStrong != 6 || defenderType != 2 || r != 0x41 || Weather() != 6) return r;
  void* attacker = Target(0x11);
  if (attacker == nullptr || wazaDB_GetIryoku(fightOutPokemon_GetUseWazaDataId(attacker)) == 0) return r;
  sWindWeakened = true;
  static int told = 0;
  if (told++ < 8) Log("Delta Stream: Flying's weakness to this move is gone (the type answer reads neutral)", "");
  return 0;
}

uint16_t SoubiKind(void* fop, uint16_t kind) {
  if (sLoaded && kind != 0 && MvMagicRoom()) return 0;
  if (sLoaded && sAnyUnnerve && kind != 0 && fop != nullptr && IsBerry(fightOutPokemonGetSoubiItemDataId(fop))) {
    FieldScan s; s.holder = fop;
    fightFloorLoopValidFightOutPokemon(nullptr, ScanUnnerve, &s, 0);
    if (s.found) {
      static int told = 0;
      if (told++ < 4) Log("Unnerve: a berry's effect is read as none", "");
      return 0;
    }
  }
  if (sRules == nullptr || sRules->bannedItems.empty() || fop == nullptr || kind == 0) return kind;
  const uint16_t item = fightOutPokemonGetSoubiItemDataId(fop);
  for (int b : sRules->bannedItems) if (b == item) return 0;
  return kind;
}

void CorrosionBegin() {
  sCorrode = nullptr;
  if (!sLoaded) return;
  const uint8_t v = ServerWork[3];
  const int e = v & 0x3F;
  { static int seen = 0; if (seen++ < 12) Log("status effect about to be applied: effect number ", std::to_string(v)); }
  if ((e != 2 && e != 6) || (v & 0x40) != 0) return;
  void* atk = Target(0x11);
  void* def = Target(0x12);
  const xb::AbilityDef* a = AbilityOf(atk);
  if (a != nullptr && a->poisonAnyType && def != nullptr && def != atk) {
    sCorrode = def;
    static int told = 0;
    if (told++ < 4) Log("Corrosion: poison may land on any type", "");
  }
}
bool CorrosionBeginType(uint8_t targetKind, uint8_t type) {
  sCorrode = nullptr;
  if (!sLoaded || targetKind != 0x12 || (type != 3 && type != 8)) return false;
  void* atk = Target(0x11);
  void* def = Target(0x12);
  const xb::AbilityDef* a = AbilityOf(atk);
  if (a == nullptr || !a->poisonAnyType || def == nullptr || def == atk) return false;
  const uint16_t move = fightOutPokemon_GetUseWazaDataId(atk);
  if (wazaDB_GetZokuseiDataId(move) != 3) return false;
  sCorrode = def;
  static int told = 0;
  if (told++ < 4) Log("Corrosion: the poison move does not see the target's Poison / Steel type", "");
  return true;
}
void CorrosionEnd() { sCorrode = nullptr; }
bool TypeHiddenFrom(void* fop, uint16_t type) { return sCorrode != nullptr && sCorrode == fop && (type == 3 || type == 8); }

bool SideIgnored(void* side, uint16_t id) {
  if (!sLoaded || !sAnyInfiltrator || (id != 0x48 && id != 0x49 && id != 0x4B && id != 0x4C)) return false;
  void* atk = Target(0x11);
  const xb::AbilityDef* a = AbilityOf(atk);
  if (a == nullptr || !a->infiltrator) return false;
  using SideFn = void* (*)(uint32_t, void*);
  void* own = reinterpret_cast<SideFn>(&fightTargetGetPtrAsNowFightType)(2, atk);
  const bool ignored = side != own;
  static int told = 0;
  if (ignored && told++ < 4) Log(("Infiltrator: the other side's screen state " + std::to_string(id) + " is not seen").c_str(), "");
  return ignored;
}

bool VanishUntouchable(uint16_t waza) { const auto it = sMoves.find(waza); return it != sMoves.end() && it->second->chargeUntouchable; }

int64_t VanishDonorOf(uint16_t waza) {
  const auto it = sMoves.find(waza);
  if (it == sMoves.end() || it->second->chargeDonor == 0) return 0;
  return wazaDB_GetSeqId(static_cast<uint16_t>(it->second->chargeDonor)) == wazaDB_GetSeqId(19) ? it->second->chargeDonor : 0;
}

bool IgnoresSubstitute(void* attacker, uint16_t move = 0) {
  if (move != 0 && xd::rulegen::AtLeast(6) && wazaDB_GetBouon(move) != 0) {
    static int told = 0;
    if (told++ < 6) Log("Gen 6 and later: the sound move goes past the Substitute", "");
    return true;
  }
  if (!sLoaded || !sAnyInfiltrator) return false;
  const xb::AbilityDef* a = AbilityOf(attacker);
  static int told = 0;
  const bool yes = a != nullptr && a->infiltrator;
  if (yes && told++ < 4) Log("Infiltrator: the hit goes past the Substitute", "");
  return yes;
}

uint16_t TypeOf(void* fop, uint8_t index, uint16_t type) {
  if (!sLoaded || fop == nullptr) return type;
  if (sCorrode == fop && (type == 3 || type == 8)) return 9;
  if (const xb::AbilityDef* a = AbilityOf(fop); a != nullptr && !a->typeByItem.empty()) {
    const uint16_t item = fightOutPokemonGetSoubiItemDataId(fop);
    for (const auto& e : a->typeByItem) if (e.item == item) return index == 0 ? static_cast<uint16_t>(e.type) : 9;
  }
  for (const auto& m : sMons) {
    if (m.fop == fop && m.type >= 0) return index == 0 ? static_cast<uint16_t>(m.type) : (m.type2 >= 0 ? static_cast<uint16_t>(m.type2) : 9);
  }
  return type;
}

uint32_t ActsAs(uint32_t id) {
  if (!sLoaded || sRawAbility || id >= 256 || sAbility[id] == nullptr) return id;
  if (sAbility[id]->actsAs != 0) return static_cast<uint32_t>(sAbility[id]->actsAs);
  if (sAbility[id]->nativeOverride && !sAbility[id]->keepNative) return 0;
  return id;
}

uint32_t AiAbility(uint32_t id, const char* who) {
  const uint32_t seen = ActsAs(id);
  static int told[4] = {};
  const int slot = who[0] == 't' ? 0 : who[0] == 'r' ? 1 : 2;
  if (seen != id && told[slot]++ < 3) std::fprintf(stderr, "[mod battle] %s: ability %u is seen as %u (a mod changed it)\n", who, static_cast<unsigned>(id), static_cast<unsigned>(seen));
  return seen;
}

bool DescriptionOverridden(uint32_t id) {
  return sLoaded && id < 256 && sAbility[id] != nullptr && sAbility[id]->nativeOverride && !sAbility[id]->text.empty();
}

uint16_t InverseJoutai(uint16_t r) {
  if (sRules == nullptr || !sRules->inverse) return r;
  if (r == 0x41) return 0x42;
  if (r == 0x42 || r == 0x43) return 0x41;
  return r;
}
bool Rules() { return sRules != nullptr; }

void* MoveScriptOverride(void* mover, uint16_t used, void* script) {
  if (!sLoaded || mover == nullptr || used == 0) return script;
  Tick();
  void* failed = PortXD_GameAddress(kFailedWithMessage);
  switch (MvStopKind(mover, used)) {
  case 1: Log("Throat Chop: a sound move is stopped", ""); Say(sSpMsg[kSpThroatChop], mover); return failed;
  case 2: {
    EnsureInstalled();
    Log("Powder: the Fire move fails and the user is hurt", "");
    const auto it = sBlockScript.find(&sPowderHurt);
    HurtWith(mover, std::max<uint32_t>(1, fightOutPokemonMaxHpWaruValue(mover, 4)), it == sBlockScript.end() ? -1 : it->second, false);
    return failed;
  }
  case 3: Log("Mat Block: only on the first turn: it fails", ""); return failed;
  default: break;
  }
  return script;
}
bool BreaksProtect(void* mover, uint16_t move) {
  if (!sLoaded || mover == nullptr) return false;
  const auto it = sMoves.find(move);
  return it != sMoves.end() && it->second->special == kSpBreakProtect && MonOf(mover).charging == 0;
}
bool GuardPasses(void* attacker, void* defender, uint16_t move) {
  (void)attacker;
  if (!sLoaded || defender == nullptr || move == 0) return false;
  const int kind = MonOf(defender).protect;
  if (kind < 4) return false;
  const int range = wazaDB_GetRangeId(move);
  const bool status = wazaDB_GetIryoku(move) == 0;
  switch (kind) {
  case 4: return !(range == 4 || range == 6);
  case 5: return wazaDB_GetPri(move) <= 0;
  case 6: return !(status && (range == 0 || range == 3 || range == 4 || range == 6));
  default: return status;
  }
}
bool MoveIgnoresAbility(void* attacker) {
  if (!sLoaded || attacker == nullptr) return false;
  const auto it = sMoves.find(fightOutPokemon_GetUseWazaDataId(attacker));
  return it != sMoves.end() && (it->second->special == kSpIgnoreAbility || it->second->special == kSpCoreEnforcer);
}

bool AbsorbHit(void* attacker, void* defender, uint16_t waza, uint8_t* result) {
  if (!sLoaded || attacker == nullptr || defender == nullptr || attacker == defender) return false;
  const xb::AbilityDef* d = AbilityOf(defender);
  if (d == nullptr || (d->absorb.empty() && d->immuneMoves.empty()) || waza == 0 || wazaDB_GetIryoku(waza) == 0 || !Alive(defender)) return false;
  Tick();
  for (int m : d->immuneMoves) {
    if (m != waza) continue;
    if (d->name == "Overcoat" && xd::rulegen::Gen() == 5) continue;
    EnsureInstalled();
    sImmune.messageId = sMsgImmune;
    sAbsorbing = d;
    sAbsorbEntry = &sImmune;
    fightSeq_JumpWazaSeq(ScriptAt(kOffAbsorb + (fightOutPokemon_GetPassPpdecFlag(attacker) ? 0x20 : 0)));
    *result = 1;
    return true;
  }
  const uint16_t type = wazaDB_GetZokuseiDataId(waza);
  for (const auto& o : d->absorb) {
    if (o.type != type) continue;
    EnsureInstalled();
    sAbsorbing = d;
    sAbsorbEntry = &o;
    fightSeq_JumpWazaSeq(ScriptAt(kOffAbsorb + (fightOutPokemon_GetPassPpdecFlag(attacker) ? 0x20 : 0)));
    *result = 1;
    return true;
  }
  return false;
}

void CheckFocusSash() {
  if (!xd::helditems::Loaded() || (ServerStatusFlag & 0x20u)) return;
  const auto* seq = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
  void* user = Target(0x11);
  void* defender = Target(0x12);
  if (!seq || !user || !defender || user == defender || Target(seq[1]) != defender ||
      xd::helditems::ActiveFor(defender) != xd::helditems::Kind::FocusSash ||
      fightOutPokemonGetJoutaiMigawariHp(defender) > 0 || !fightOutPokemonIsHpMantan(defender)) return;
  void* move = fightOutPokemon_GetFightWazaPtr(user);
  void* pk = fightOutPokemonGetPokemonPtr(defender);
  if (!pk || !move || !fightWazaIsHit(move)) return;
  const int hp = pokemon_GetHp(pk);
  if (hp > 0 && fightWaza_GetDamage(move) >= hp) {
    fightWaza_SetDamage(move, hp - 1);
    NoteUsedUp(defender, xd::helditems::Kind::FocusSash);
    fightOutPokemonDoItemSoubi(defender, 0, 0, 0);
    Say(sSash, defender);
  }
}

void NoteDamage(void* attacker, void* defender, int32_t dealt) {
  if (!sLoaded) return;
  if (dealt > 0 && !(ServerStatusFlag & 0x20u) && xd::helditems::ActiveFor(attacker) == xd::helditems::Kind::LifeOrb &&
      fightOutPokemonGetTokuseiDataId(attacker) != 98) {
    const auto* ab = AbilityOf(attacker);
    const uint16_t move = fightOutPokemon_GetUseWazaDataId(attacker);
    if (!ab || !ab->removesSecondary || !Test(xb::Condition{xb::Cond::MoveHasSecondary}, Cx{attacker, defender, move}))
      sOrbUser = attacker;
  }
  sDealt = dealt;
  sDealtTo = defender;
}

void FlushDrops() {
  if (sDropReact == nullptr) return;
  void* p = sDropReact;
  sDropReact = nullptr;
  if (sDropCheck) {
    sDropCheck = false;
    uint8_t now[7] = {};
    SnapshotStages(p, now);
    bool fell = false;
    for (int i = 0; i < 7; i++) if (now[i] < sDropBefore[i]) fell = true;
    if (!fell) return;
  }
  const xb::AbilityDef* a = AbilityOf(p);
  if (a == nullptr || !Alive(p)) return;
  EnsureInstalled();
  void* foes[8] = {};
  uint16_t n = 0;
  Foes(p, foes, n);
  Run run; run.user = p; run.other = n > 0 ? foes[0] : nullptr;
  RunBlocks(a->statDropped, run);
}

void CheckBerry(void* fop) {
  if (fop == nullptr || !sLoaded) return;
  const uint16_t used = fightOutPokemon_GetUsedItemDataId(fop);
  Mon& m = MonOf(fop);
  if (!IsBerry(used)) { m.berryNoted = false; return; }
  if (m.berryNoted || !Alive(fop)) return;
  m.berryNoted = true;
  MvAteBerry(fop);
  const xb::AbilityDef* a = AbilityOf(fop);
  if (a == nullptr || a->berryEaten.empty()) return;
  Log("Cheek Pouch: a berry was eaten: item ", std::to_string(used));
  EnsureInstalled();
  void* foes[8] = {};
  uint16_t n = 0;
  Foes(fop, foes, n);
  Run run; run.user = fop; run.other = n > 0 ? foes[0] : nullptr;
  RunBlocks(a->berryEaten, run);
}

void PassItemOn(void* fop);
void SymbiosisCheck(void* fop) {
  if (!sLoaded || !sAnyAlly || fop == nullptr || !Alive(fop)) return;
  Mon& m = MonOf(fop);
  const uint16_t now = fightOutPokemonGetSoubiItemDataId(fop);
  const uint16_t before = m.prevItem;
  m.prevItem = now;
  if (before == 0 || now != 0 || fightOutPokemon_GetUsedItemDataId(fop) != before) return;
  PassItemOn(fop);
}
void ItemConsumed(void* fop) {
  if (!sLoaded || !sAnyAlly || fop == nullptr) return;
  MonOf(fop).prevItem = 0;
  PassItemOn(fop);
}
void PassItemOn(void* fop) {
  void* ally = AllyOf(fop);
  const xb::AbilityDef* a = ally != nullptr ? AbilityOf(ally) : nullptr;
  if (a == nullptr || a->name != "Symbiosis") return;
  const uint16_t item = fightOutPokemonGetSoubiItemDataId(ally);
  if (item == 0) return;
  EnsureInstalled();
  fightOutPokemonDoItemSoubi(ally, 0, 0, 0);
  fightOutPokemonDoItemSoubi(fop, item, 1, 0);
  MonOf(fop).prevItem = item; MonOf(ally).prevItem = 0;
  Log("Symbiosis: the partner passes its item on: item ", std::to_string(item));
  void* keep = sSayUser; sSayUser = ally;
  Say(sMsgSymbiosis, fop);
  sSayUser = keep;
}

void DisableMove(void* atk, uint16_t move) {
  if (!Alive(atk) || move == 0 || fightOutPokemonCheckWriteJoutaiDataId(atk, 0x29) != 2) return;
  fightOutPokemonWriteJoutaiDataId(atk, 0x29, 0);
  fightOutPokemonSetIdBuffJoutaiDataId(atk, 0x29, move);
  Log("Cursed Body: the attacker's move is disabled: move ", std::to_string(move));
  Say(sMsgDisabled, atk);
}

void SwitchOwner(void* p) {
  if (!Alive(p)) return;
  sPendingSwitch = p;
}

struct DanceScan { void* user; uint16_t move; std::vector<void*> found; };
std::vector<void*> sDancers;
int32_t ScanDancer(void* f, uint16_t, void* data) {
  auto* s = static_cast<DanceScan*>(data);
  if (f == s->user || !Alive(f)) return 1;
  const xb::AbilityDef* a = AbilityOf(f);
  if (a == nullptr) return 1;
  for (int m : a->dancer) if (m == s->move) { s->found.push_back(f); break; }
  return 1;
}
bool StartDance(void* user, void* dancer, uint16_t move) {
  EnsureInstalled();
  sDanceMove = move;
  sSwitchKeepAtk = user;
  fightFloor_SetAttackPokemonPtr(nullptr, dancer);
  fightWazaSetUseWazaStatus(fightOutPokemon_GetFightWazaPtr(dancer), move);
  fightSeq_JumpWazaSeq(PortXD_GameAddress(kScriptBase2 + kOff2Dance));
  return true;
}
bool NextDancer(void* user, uint16_t move) {
  while (!sDancers.empty()) {
    void* d = sDancers.front();
    sDancers.erase(sDancers.begin());
    if (Alive(d)) return StartDance(user, d, move);
  }
  return false;
}

bool TryDance() {
  if (!sLoaded || !sAnyDancer) return false;
  void* user = Target(0x11);
  if (user == nullptr) return false;
  const uint16_t move = fightOutPokemon_GetUseWazaDataId(user);
  if (move == 0) return false;
  DanceScan s{user, move, {}};
  fightFloorLoopValidFightOutPokemon(nullptr, ScanDancer, &s, 0);
  if (s.found.empty()) return false;
  if (fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(user)) == 0) { Log("Dancer: the dance move failed, not copied", ""); return false; }
  std::stable_sort(s.found.begin(), s.found.end(), [](void* x, void* y) { return fightOutPokemonGetNowNimbleness(x, 0, 0, 0, nullptr) > fightOutPokemonGetNowNimbleness(y, 0, 0, 0, nullptr); });
  sDancers = s.found;
  return NextDancer(user, move);
}

void* sIllusionModelPending = nullptr;
void IllusionSetup(void* fop) {
  if (!sLoaded || fop == nullptr) return;
  const xb::AbilityDef* a = AbilityOf(fop);
  if (a == nullptr || !a->illusion) return;
  void* trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(nullptr, fop);
  if (trainer == nullptr) return;
  void* own = fightOutPokemon_GetMotoFightPokemonPtr(fop);
  for (int i = 5; i >= 0; i--) {
    void* fp = fightTrainerGetValidFightPokemonPtr(trainer, static_cast<uint16_t>(i));
    if (fp == nullptr || fp == own) continue;
    void* pk = fightPokemon_GetPokemonBuffPtr(fp);
    if (pk == nullptr || pokemon_GetHp(pk) == 0) continue;
    PortXD_SetShownAs(fop, pk);
    sIllusionModelPending = fop;
    Log("Illusion: sent out as party slot ", std::to_string(i));
    return;
  }
}
void IllusionBroken(void* fop) { EnsureInstalled(); Say(sMsgIllusion, fop); Log("Illusion: the disguise is broken", ""); }

static bool TryParentalBond() {
  void* atk = Target(0x11);
  void* def = Target(0x12);
  if (!sLoaded || sPbSecond || atk == nullptr || def == nullptr || atk == def || !Alive(atk) || !Alive(def)) return false;
  const xb::AbilityDef* a = AbilityOf(atk);
  if (a == nullptr || !a->parentalBond) return false;
  const uint16_t move = fightOutPokemon_GetUseWazaDataId(atk);
  if (move == 0 || wazaDB_GetIryoku(move) == 0 || sPbNoSecond || move == 12 || move == 32 || move == 90 || move == 329) return false;
  if (fightSeqTameWazaCheck(move) == 1 || wazaDB_GetSeqId(move) == wazaDB_GetSeqId(19)) return false;
  if (const auto mit = sMoves.find(move); mit != sMoves.end() && mit->second->chargeDonor != 0) return false;
  if (fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(atk)) == 0) return false;
  const auto* table = static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * wazaDB_GetSeqId(move)));
  if (table == nullptr) return false;
  EnsureInstalled();
  sPbSecond = true;
  ServerStatusFlag &= ~0x400u;
  Log("Parental Bond: the second hit of move ", std::to_string(move));
  fightSeq_JumpWazaSeq(PortXD_GameAddress(GetBe32(table)));
  return true;
}
void NoteMultiHit() { sPbNoSecond = true; }
int32_t AiParentalBond(void* attacker, uint16_t move, int32_t damage) {
  if (!sLoaded || attacker == nullptr || damage <= 2 || move == 0 || wazaDB_GetIryoku(move) == 0) return damage;
  const xb::AbilityDef* a = AbilityOf(attacker);
  if (a == nullptr || !a->parentalBond || move == 12 || move == 32 || move == 90 || move == 329) return damage;
  if (fightSeqTameWazaCheck(move) == 1 || wazaDB_GetSeqId(move) == wazaDB_GetSeqId(19)) return damage;
  static const uint16_t kMulti[] = {3, 4, 24, 31, 41, 42, 131, 140, 154, 155, 167};
  const uint16_t seq = wazaDB_GetSeqId(move);
  for (uint16_t m : kMulti) if (wazaDB_GetSeqId(m) == seq) return damage;
  if (const auto mit = sMoves.find(move); mit != sMoves.end() && mit->second->chargeDonor != 0) return damage;
  static int told = 0;
  if (told++ < 6) Log("Parental Bond: the AI's damage guess counts the second hit: move ", std::to_string(move));
  return damage + damage / 4;
}

namespace {
struct RuleMove { void* mon = nullptr; uint16_t move = 0; bool failed = false; };
RuleMove sRuleMove;
struct ProtectState { void* mon = nullptr; int chain = 0; int turn = -10; };
ProtectState sProtect[8];
int sProtectTurn = 0;
int StageOf(void* fop, int stat) {
  auto* p = static_cast<uint8_t*>(fop);
  switch (stat) {
  case 1: return fightOutPokemonBiosGetAbicntPhyAtk(p);
  case 2: return fightOutPokemonBiosGetAbicntPhyDef(p);
  case 3: return fightOutPokemonBiosGetAbicntNimbleness(p);
  case 4: return fightOutPokemonBiosGetAbicntSpeAtk(p);
  case 5: return fightOutPokemonBiosGetAbicntSpeDef(p);
  case 6: return fightOutPokemonBiosGetAbicntAverage(p);
  default: return fightOutPokemonBiosGetAbicntAvoid(p);
  }
}
uint32_t RuleRoll(uint32_t modulo) {
  uint32_t r = HSD_Rand() % modulo;
  static const char* test = std::getenv("XD_RULES_TEST_ROLL");
  if (test != nullptr && test[0] != 0) r = static_cast<uint32_t>(std::strtoul(test, nullptr, 0)) % modulo;
  return r;
}
bool Landed(void* user, void* def) {
  if (user == nullptr || def == nullptr || user == def || !Alive(def)) return false;
  return fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(user)) == 1 && (fightOutPokemon_GetMyselfDamageAtkValue(def) != 0 || fightOutPokemon_GetMyselfDamageSpeValue(def) != 0);
}
}

void RulesMoveStart(void* mover, uint16_t used, bool failedScript) {
  const int g = xd::rulegen::Gen();
  if (g < 4) return;
  sRuleMove.mon = mover; sRuleMove.move = used; sRuleMove.failed = failedScript;
  static int told = 0;
  if (mover != nullptr && told++ < 120) {
    void* pk = fightOutPokemonGetPokemonPtr(mover);
    std::fprintf(stderr, "[rules] gen %d: turn %d: %s uses move %u%s (HP %u/%u)\n", g, static_cast<int>(fightFloor_GetTurnCount(nullptr)), OnPlayersSide(mover) ? "ours" : "the foe", static_cast<unsigned>(used), failedScript ? " (fails)" : "",
                 pk != nullptr ? static_cast<unsigned>(pokemon_GetHp(pk)) : 0u, pk != nullptr ? static_cast<unsigned>(pokemon_GetMaxHp(pk)) : 0u);
  }
}

bool ProtectChain(void* mover, uint16_t used) {
  if (mover == nullptr) return false;
  const int turn = fightFloor_GetTurnCount(nullptr);
  if (turn < sProtectTurn) for (auto& s : sProtect) s = ProtectState();
  sProtectTurn = turn;
  ProtectState* st = nullptr;
  for (auto& s : sProtect) if (s.mon == mover) { st = &s; break; }
  const bool guard = used == 182 || used == 197 || used == 203 || SharedGuard(used);
  if (!guard) { if (st != nullptr) st->chain = 0; return false; }
  if (st == nullptr) {
    for (auto& s : sProtect) if (s.mon == nullptr) { st = &s; break; }
    if (st == nullptr) st = &sProtect[0];
    *st = ProtectState();
    st->mon = mover;
  }
  if (turn - st->turn > 1) st->chain = 0;
  st->turn = turn;
  if (fightFloorIsLastActionFightOutPokemon(nullptr) == 1) { st->chain = 0; return true; }
  int denom = 1;
  for (int i = 0; i < st->chain && i < 6; i++) denom *= 3;
  const bool ok = denom == 1 || RuleRoll(static_cast<uint32_t>(denom)) == 0;
  Log("Gen 5 and later: Protect in a row, chance 1 in ", std::to_string(denom) + (ok ? ": it works" : ": it fails"));
  st->chain = ok ? st->chain + 1 : 0;
  return !ok;
}
bool ProtectForced(void* fop) {
  if (xd::rulegen::Gen() < 5 || fop == nullptr) return false;
  const uint16_t used = fightOutPokemon_GetUseWazaDataId(fop);
  return used == 182 || used == 197 || used == 203 || SharedGuard(used);
}

void RulesMoveEnd() {
  const int g = xd::rulegen::Gen();
  const RuleMove m = sRuleMove;
  sRuleMove = RuleMove();
  if (g < 4 || m.mon == nullptr || m.failed) return;
  void* user = Target(0x11);
  if (user != m.mon || !Alive(user) || fightOutPokemon_GetUseWazaDataId(user) != m.move) return;
  void* def = Target(0x12);
  const bool hit = fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(user)) == 1;
  switch (m.move) {
  case 74:
    if (g >= 5) {
      if (Weather() == 1) { Log("Gen 5 and later: Growth in sun: Sp. Atk +2 and Attack +2", ""); ChangeStat(user, 4, 1); ChangeStat(user, 1, 2); }
      else { Log("Gen 5 and later: Growth raises Attack too", ""); ChangeStat(user, 1, 1); }
    }
    break;
  case 107: if (g >= 5 && StageOf(user, 7) < 12) { Log("Gen 5 and later: Minimize raises evasion by two", ""); ChangeStat(user, 7, 1); } break;
  case 294: if (g >= 5 && StageOf(user, 4) < 12) { Log("Gen 5 and later: Tail Glow raises Sp. Atk by three", ""); ChangeStat(user, 4, 1); } break;
  case 81:
  case 230:
    if (g >= 6 && hit) {
      void* foes[8] = {};
      uint16_t n = 0;
      Foes(user, foes, n);
      for (uint16_t i = 0; i < n; i++) {
        if (foes[i] == nullptr || !Alive(foes[i]) || fightOutPokemonIsJoutaiDataId(foes[i], 0x14) == 1) continue;
        Log(m.move == 81 ? "Gen 6 and later: String Shot lowers Speed by two" : "Gen 6 and later: Sweet Scent lowers evasion by two", "");
        ChangeStat(foes[i], m.move == 81 ? 3 : 7, -1);
      }
    }
    break;
  case 344:
    if (Landed(user, def) && fightOutPokemonIsJoutaiDataId(def, 0x14) != 1) {
      const uint32_t chance = fightOutPokemonGetTokuseiDataId(user) == 0x20 ? 20 : 10;
      if (RuleRoll(100) < chance) { Log("Gen 4 and later: Volt Tackle paralyses (", std::to_string(chance) + " %)"); ApplyTo(def, 5); }
    }
    break;
  default: break;
  }
  if (g >= 5 && fightOutPokemonGetTokuseiDataId(user) == 1 && Alive(user) && wazaDB_GetIryoku(m.move) > 0 && wazaDB_GetSeqId(m.move) != 31 && Landed(user, def) &&
      fightOutPokemonIsJoutaiDataId(def, 0x14) != 1 && RuleRoll(10) == 0) {
    Log("Gen 5 and later: Stench makes the target flinch", "");
    ApplyTo(def, 8);
  }
}

bool WazaEndHook() {
  if (sPbSecond) { sPbSecond = false; Say(sMsgHit2, Target(0x11)); }
  else if (TryParentalBond()) return true;
  if (sOrbUser) {
    void* user = sOrbUser;
    sOrbUser = nullptr;
    if (Alive(user) && user == Target(0x11)) {
      EnsureInstalled();
      void* other = Target(0x12);
      HurtWith(user, std::max<uint32_t>(1, fightOutPokemonMaxHpWaruValue(user, 10)), sBlockScript.at(&sLifeOrbHurt), false);
      fightFloor_SetAppointPokemonPtr(nullptr, other);
    }
  }
  if (sLoaded) { MvMoveEnded(Target(0x11)); CheckBerry(Target(0x12)); CheckBerry(Target(0x11)); SymbiosisCheck(Target(0x12)); SymbiosisCheck(Target(0x11)); }
  if (sPendingSwitch == nullptr) {
    if (sSwitchKeepAtk != nullptr) {
      void* user = sSwitchKeepAtk;
      if (sDanceMove != 0 && !sDancers.empty() && NextDancer(user, sDanceMove)) return true;
      fightFloor_SetAttackPokemonPtr(nullptr, user); sSwitchKeepAtk = nullptr; sDanceMove = 0; sDancers.clear(); return false;
    }
    return MvTryInstruct() || TryDance();
  }
  void* p = sPendingSwitch;
  sPendingSwitch = nullptr;
  if (!sLoaded || !Alive(p)) return false;
  EnsureInstalled();
  if (!OnPlayersSide(p) && fightEncountDataBiosGetFightKind(fightEncountDataBiosGetPtr(static_cast<uint16_t>(fightFloor_GetEncountDataId(nullptr)))) == 0xC) {
    const auto* table = static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * wazaDB_GetSeqId(kTeleportMove)));
    const uint32_t tele = table != nullptr ? GetBe32(table) : 0;
    const auto* bytes = tele != 0 ? static_cast<const uint8_t*>(PortXD_GameAddress(tele + 28)) : nullptr;
    if (bytes != nullptr && bytes[0] == 0xEF) {
      Log("Wimp Out / Emergency Exit: a wild Pokemon flees (the game's own Teleport script ends the battle)", "");
      sSwitchKeepAtk = Target(0x11);
      fightFloor_SetAttackPokemonPtr(nullptr, p);
      fightWazaSetUseWazaStatus(fightOutPokemon_GetFightWazaPtr(p), kTeleportMove);
      fightFloorSetFightResultId(nullptr, 2);
      fightSeq_JumpWazaSeq(PortXD_GameAddress(tele + 33));
      return true;
    }
  }
  if (sSwitchFaithful) {
    fightFloor_SetDefPokemonAndAtkFightWazaTargetId(nullptr, p);
  } else {
    sSwitchKeepAtk = Target(0x11);
    fightFloor_SetAttackPokemonPtr(nullptr, p);
  }
  Log("Wimp Out / Emergency Exit: the owner goes back at the end of the move", "");
  fightSeq_JumpWazaSeq(PortXD_GameAddress(kScriptBase2 + kOff2Switch));
  return true;
}

void HitAfter(void* attacker, void* defender) {
  FlushDrops();
  StrongSync(nullptr, true);
  if (sWindWeakened) { sWindWeakened = false; Say(sMsgWindWeakened, defender); }
  if (sLoaded) { CheckBerry(attacker); CheckBerry(defender); SymbiosisCheck(attacker); SymbiosisCheck(defender); }
  if (sLoaded && sAnyAlly && attacker != nullptr && defender != nullptr && attacker != defender && Alive(defender) && wazaDB_GetIryoku(fightOutPokemon_GetUseWazaDataId(attacker)) > 0 &&
      AbilityOf(defender) != nullptr && AbilityOf(defender)->name == "Telepathy" && AllyOf(defender) == attacker) {
    EnsureInstalled();
    Log("Telepathy: the words are said for ", NickText(defender));
    Say(sMsgTelepathy, defender);
    return;
  }
  if (sLoaded && attacker != nullptr && defender != nullptr && attacker != defender && Alive(defender) &&
      wazaDB_GetIryoku(fightOutPokemon_GetUseWazaDataId(attacker)) > 0 && xd::forms::DisguiseIntact(defender)) {
    EnsureInstalled();
    const auto it = sBlockScript.find(&sDisguiseHurt);
    HurtWith(defender, std::max<uint32_t>(1, fightOutPokemonMaxHpWaruValue(defender, 8)), it == sBlockScript.end() ? -1 : it->second, false);
    if (Alive(defender)) xd::forms::DisguiseBust(defender);
    sDealt = 0;
    return;
  }
  if (!sLoaded || attacker == nullptr || defender == nullptr || attacker == defender || sDealtTo != defender || sDealt <= 0) return;
  Tick();
  EnsureInstalled();
  const uint16_t move = fightOutPokemon_GetUseWazaDataId(attacker);
  void* pk = fightOutPokemonGetPokemonPtr(defender);
  const bool ko = pk != nullptr && pokemon_GetHp(pk) == 0;
  using xd::helditems::Kind;
  const auto held = xd::helditems::ActiveFor(defender);
  if (held == Kind::AirBalloon) {
    NoteUsedUp(defender, Kind::AirBalloon);
    fightOutPokemonDoItemSoubi(defender, 0, 0, 0);
    Say(sBalloonPop, defender);
  } else if (held == Kind::WeaknessPolicy && !ko) {
    const auto type = PortXD_Gen4WazaZokusei(fightOutPokemon_GetFightWazaPtr(attacker));
    auto* p = static_cast<uint8_t*>(defender);
    if (Effect(static_cast<uint16_t>(type), defender) >= 8 &&
        (fightOutPokemonBiosGetAbicntPhyAtk(p) < 12 || fightOutPokemonBiosGetAbicntSpeAtk(p) < 12)) {
      NoteUsedUp(defender, Kind::WeaknessPolicy);
      fightOutPokemonDoItemSoubi(defender, 0, 0, 0);
      fightFloor_SetAttackPokemonPtr(nullptr, defender);
      ChangeStat(defender, 1, 2);
      ChangeStat(defender, 4, 2);
      fightFloor_SetAttackPokemonPtr(nullptr, attacker);
    }
  } else if (held == Kind::RockyHelmet && Alive(attacker) && wazaDB_GetDageki(move) &&
             fightOutPokemonGetTokuseiDataId(attacker) != 98) {
    const auto* ab = AbilityOf(attacker);
    if (!ab || !ab->noContact) {
      void* fw = fightOutPokemon_GetFightWazaPtr(attacker);
      const auto saved = fightWaza_GetDamage(fw);
      HurtWith(attacker, std::max<uint32_t>(1, fightOutPokemonMaxHpWaruValue(attacker, 6)), sBlockScript.at(&sHelmetHurt), false);
      fightFloor_SetAppointPokemonPtr(nullptr, defender);
      fightWaza_SetDamage(fw, saved);
    }
  }
  xd::forms::BattleFormHit(attacker, defender, move, ko);
  if (const xb::AbilityDef* d = AbilityOf(defender)) {
    const xb::AbilityDef* atkAb = AbilityOf(attacker);
    if (!d->contact.empty() && wazaDB_GetDageki(move) != 0 && !(atkAb != nullptr && atkAb->noContact)) {
      Run run; run.user = defender; run.other = attacker; run.move = move;
      RunBlocks(d->contact, run);
    }
  }
  if (const xb::AbilityDef* d = AbilityOf(defender)) {
    if (!ko && !d->hit.empty()) { Run run; run.user = defender; run.other = attacker; run.move = move; RunBlocks(d->hit, run); }
    if (ko && !d->fainted.empty()) { Run run; run.user = defender; run.other = attacker; run.move = move; RunBlocks(d->fainted, run, false, true); }
  }
  if (const xb::AbilityDef* a = AbilityOf(attacker)) {
    if (!a->hitDealt.empty() && Alive(attacker) && wazaDB_GetIryoku(move) > 0) { Run run; run.user = attacker; run.other = defender; run.move = move; RunBlocks(a->hitDealt, run); }
  }
  if (ko) {
    if (const xb::AbilityDef* a = AbilityOf(attacker)) {
      if (!a->ko.empty() && Alive(attacker)) {
        Run run; run.user = attacker; run.other = defender; run.move = move;
        RunBlocks(a->ko, run);
      }
    }
  }
  {
    Mon& dm = MonOf(defender);
    if (dm.shellArmed) {
      Cx pcx; pcx.holder = defender; pcx.other = attacker; pcx.move = move;
      xb::Condition ph; ph.kind = xb::Cond::Physical;
      if (Test(ph, pcx) && OnPlayersSide(attacker) != OnPlayersSide(defender)) { dm.shellHit = true; Log("Shell Trap: a physical move hit the waiting user", ""); }
    }
    if (dm.heating && wazaDB_GetDageki(move) != 0 && Alive(attacker)) {
      const xb::AbilityDef* atkAb = AbilityOf(attacker);
      if (!(atkAb != nullptr && atkAb->noContact)) { Log("Beak Blast: a contact move hit the heating beak: the attacker is burned", ""); ApplyTo(attacker, 3); }
    }
  }
  if (!ko && Alive(attacker) && Alive(defender) && wazaDB_GetIryoku(move) > 0) {
    const xb::AbilityDef* d = AbilityOf(defender);
    if (d != nullptr && d->disableOnHit > 0 && static_cast<int>(HSD_Rand() % 100) < d->disableOnHit) DisableMove(attacker, move);
  }
  if (!ko && Alive(defender)) {
    const xb::AbilityDef* d = AbilityOf(defender);
    if (d != nullptr && !d->halfHp.empty()) {
      Cx cx; cx.holder = defender; cx.other = attacker; cx.move = move;
      xb::Condition cross; cross.kind = xb::Cond::HpCrossedHalf;
      if (Test(cross, cx)) {
        bool sw = false;
        std::vector<xb::Block> rest;
        for (const auto& b : d->halfHp) { if (b.kind == xb::BlockKind::SwitchOut) sw = true; else rest.push_back(b); }
        Run run; run.user = defender; run.other = attacker; run.move = move;
        if (!rest.empty()) RunBlocks(rest, run);
        if (sw && Alive(defender)) SwitchOwner(defender);
      }
    }
  }
  if (const auto sit = sMoves.find(move); sit != sMoves.end() && sit->second->chargeCarry && defender != nullptr) { PortXD_ReleaseCarried(defender); Log("Sky Drop: the target is let go", ""); }
  if (const auto mit = sMoves.find(move); mit != sMoves.end() && mit->second->chargeDonor != 0 && Alive(attacker) && !mit->second->effects.empty()) {
    Run run; run.user = attacker; run.other = defender; run.move = move;
    RunBlocks(mit->second->effects, run);
  }
  sDealt = 0;
}

uint32_t MoveTypeFromUser(void* attacker, void* fightWaza, uint32_t type) {
  if (!sLoaded || attacker == nullptr || fightOutPokemon_GetFightWazaPtr(attacker) != fightWaza) return type;
  const auto mit = sMoves.find(fightOutPokemon_GetUseWazaDataId(attacker));
  if (mit == sMoves.end() || !mit->second->typeFromUser) return type;
  return TypeOf(attacker, 0, fightOutPokemonGetZokuseiDataId(attacker, 0));
}
static uint16_t OwnTypeAnswer(const xd::battle::MoveDef& m, uint16_t defenderType, uint16_t r, const char* who) {
  for (const auto& tc : m.typeChart) {
    if (tc.first == defenderType) {
      if (tc.second != r && who != nullptr) Log(who, std::string("the move's own type answer: ") + m.name + " against type " + std::to_string(defenderType) + " (the chart says " + std::to_string(r) + ", the move " + std::to_string(tc.second) + ")");
      return static_cast<uint16_t>(tc.second);
    }
  }
  if (m.alsoType >= 0) {
    auto factor = [](uint16_t code) { return code == 0x41 ? 4 : code == 0x42 ? 1 : code == 0x43 ? 0 : 2; };
    const int f = factor(r) * factor(zokuseiGetWazaJoutai(static_cast<uint16_t>(m.alsoType), defenderType));
    const uint16_t out = f == 0 ? 0x43 : f >= 8 ? 0x41 : f <= 2 ? 0x42 : 0x3F;
    if (out != r && who != nullptr) Log(who, std::string("the move also counts as a second type: ") + m.name + " (type " + std::to_string(m.alsoType) + ") against type " + std::to_string(defenderType) + " (the chart says " + std::to_string(r) + ", the move " + std::to_string(out) + ")");
    return out;
  }
  return r;
}

uint16_t MoveTypeAnswer(uint16_t wazaType, uint16_t defenderType, uint16_t r) {
  if (!sLoaded) return r;
  if (wazaType == 4) {
    void* d = fightTargetGetPtrAsNowFightType(0x12, 0);
    const int g = d != nullptr ? MvGroundState(d) : 0;
    if (g < 0) return 0x43;
    if (g > 0 && defenderType == 2 && r == 0x43) return 0;
  }
  void* attacker = fightTargetGetPtrAsNowFightType(0x11, 0);
  if (attacker == nullptr) return r;
  const auto mit = sMoves.find(fightOutPokemon_GetUseWazaDataId(attacker));
  if (mit == sMoves.end() || (mit->second->typeChart.empty() && mit->second->alsoType < 0)) return r;
  const xd::battle::MoveDef& m = *mit->second;
  void* fw = fightOutPokemon_GetFightWazaPtr(attacker);
  if (fw == nullptr || PortXD_Gen4WazaZokusei(fw) != wazaType) return r;
  return OwnTypeAnswer(m, defenderType, r, "");
}

static uint16_t sAiMove = 0;
void AiNoteMove(uint16_t waza) { sAiMove = waza; }
const xd::battle::MoveDef* AiMoveWithOwnAnswers(uint16_t wazaType) {
  if (!sLoaded || sAiMove == 0) return nullptr;
  const auto mit = sMoves.find(sAiMove);
  if (mit == sMoves.end() || (mit->second->typeChart.empty() && mit->second->alsoType < 0)) return nullptr;
  if (wazaDB_GetZokuseiDataId(sAiMove) != wazaType) return nullptr;
  return mit->second;
}
uint16_t AiTypeAnswer(uint16_t wazaType, uint16_t defenderType, uint16_t r) {
  const xd::battle::MoveDef* m = AiMoveWithOwnAnswers(wazaType);
  if (m == nullptr) return r;
  static std::set<uint32_t> said;
  const bool first = said.insert((static_cast<uint32_t>(sAiMove) << 8) | defenderType).second;
  return OwnTypeAnswer(*m, defenderType, r, first ? "AI: " : nullptr);
}

bool FairyLocked() { return Active() && MvFairyLocked(); }
bool PartnerRange(uint16_t move) { return sLoaded && MvPartnerRange(move); }
bool SharedGuard(uint16_t move) { return sLoaded && MvSharedGuard(move); }
uint8_t RainbowChance(uint8_t chance) { return Active() && sLoaded ? MvRainbowChance(chance) : chance; }
void ChosenMove(void* fop, uint16_t move) {
  if (!sLoaded || fop == nullptr || move == 0) return;
  const auto it = sMoves.find(move);
  if (it == sMoves.end() || (!it->second->heatsUp && !it->second->needsPhysicalHit)) return;
  Tick();
  Mon& m = MonOf(fop);
  if (it->second->heatsUp && !m.heating) { m.heating = true; MvBeakBlast(fop); Log("Beak Blast: the user is heating up its beak (a contact move on it burns the attacker until its move)", ""); }
  if (it->second->needsPhysicalHit && !m.shellArmed) { m.shellArmed = true; m.shellHit = false; }
}

void MoveStarting(void* attacker, uint16_t move) {
  if (!sLoaded || attacker == nullptr) return;
  sPbSecond = false; sPbNoSecond = false;
  Tick();
  MvNoteMove(attacker, move);
  MonOf(attacker).heating = false;
  { void* aim = Target(0x12); std::fprintf(stderr, "[mod battle] move used: turn %d, %s, move %u, by %s, aimed at %s\n", sLastTurn, OnPlayersSide(attacker) ? "player's side" : "foe's side", static_cast<unsigned>(move), NickText(attacker).c_str(), aim != nullptr ? NickText(aim).c_str() : "nobody"); }
  if (const auto cit = sMoves.find(move); cit != sMoves.end() && cit->second->chargeDonor != 0) {
    Mon& cm = MonOf(attacker);
    if (cm.charging == static_cast<int>(move)) {
      cm.charging = 0;
      if (wazaDB_GetIryoku(move) == 0 && !cit->second->effects.empty()) {
        EnsureInstalled();
        Run run; run.user = attacker; run.other = Target(0x12); run.move = move;
        RunBlocks(cit->second->effects, run);
      }
    } else {
      cm.charging = static_cast<int>(move);
      if (cit->second->chargeCarry) {
        void* foe = Target(0x12);
        cm.skyRefused = foe != nullptr && (HasType(foe, 2) || WeightOf(foe) >= 2000 || fightOutPokemonIsJoutaiDataId(foe, 0x14) == 1);
        if (cm.skyRefused) Log("Sky Drop: the target cannot be lifted (Flying type, 200 kg or more, or a Substitute): the move fails", "");
        else if (foe != nullptr && foe != attacker && Alive(foe)) { PortXD_SetCarried(foe, attacker); Log("Sky Drop: the target is carried: state set = ", std::to_string(fightOutPokemonIsJoutaiDataId(foe, 0x57))); }
      }
    }
  }
  if (const auto sit = sMoves.find(move); sit != sMoves.end() && sit->second->special != 0) SpecialMoveStarted(attacker, move, sit->second->special);
  { const auto pit = sMoves.find(move); MonOf(attacker).protect = pit != sMoves.end() ? pit->second->protectKind : 0; }
  xd::forms::BattleFormMove(attacker, move, MonOf(attacker).protect == 1, wazaDB_GetIryoku(move) > 0);
  const xb::AbilityDef* a = AbilityOf(attacker);
  if (a == nullptr || a->beforeMove.empty()) return;
  Run run; run.user = attacker; run.other = Target(0x12); run.move = move;
  RunBlocks(a->beforeMove, run);
}

void Appear(void* p) {
  if (!sLoaded || !Alive(p)) return;
  Tick();
  EnsureInstalled();
  FlushDrops();
  if (sStrongEndSay != 0) { Say(sMsgStrongEnd[sStrongEndSay], p); sStrongEndSay = 0; }
  StrongSync(nullptr, true);
  MvForget(p);
  Mon& m = MonOf(p);
  m = Mon();
  m.fop = p;
  m.entry = sLastTurn;
  m.berryNoted = IsBerry(fightOutPokemon_GetUsedItemDataId(p));
  m.prevItem = fightOutPokemonGetSoubiItemDataId(p);
  if (sRules != nullptr && sRules->weather != 0 && !sRuleWeatherDone) {
    sRuleWeatherDone = true;
    StartWeather(p, sRules->weather);
  }
  if (sWeb[OnPlayersSide(p) ? 0 : 1] && Grounded(p)) { Say(sMsgWebHit, p); ChangeStat(p, 3, -1); }
  if (sBalloonFloat >= 0 && xd::helditems::Loaded() && xd::helditems::ActiveFor(p) == xd::helditems::Kind::AirBalloon) Say(sBalloonFloat, p);
  xd::forms::BattleFormEntry(p);
  if (sMsgTurboblaze >= 0 && xd::challenges::Active("gen4_rules")) {
    sRawAbility = true;
    const uint16_t raw = fightOutPokemonGetTokuseiDataId(p);
    sRawAbility = false;
    if (raw == 163) { Say(sMsgTurboblaze, p); Log("Turboblaze: entry words", ""); }
    else if (raw == 164) { Say(sMsgTeravolt, p); Log("Teravolt: entry words", ""); }
  }
  const xb::AbilityDef* a = AbilityOf(p);
  if (a != nullptr && a->strongWeather != 0) StrongStart(p, a->strongWeather);
  if (a == nullptr || a->switchIn.empty()) return;
  void* foes[8] = {};
  uint16_t n = 0;
  Foes(p, foes, n);
  Run run; run.user = p; run.other = n > 0 ? foes[0] : nullptr;
  RunBlocks(a->switchIn, run);
}

void SwitchingOut(void* p) {
  if (!sLoaded || !Alive(p)) return;
  Tick();
  MonOf(p).type = -1;
  MvForget(p);
  StrongSync(p, false);
  const xb::AbilityDef* a = AbilityOf(p);
  if (a == nullptr || a->switchOut.empty()) return;
  EnsureInstalled();
  Run run; run.user = p; run.silent = true;
  RunBlocks(a->switchOut, run);
}

namespace {
int32_t EachMon(void* fop, uint16_t, void*) {
  if (!Alive(fop)) return 1;
  const xb::AbilityDef* a = AbilityOf(fop);
  if (a == nullptr || a->endOfTurn.empty()) return 1;
  void* foes[8] = {};
  uint16_t n = 0;
  Foes(fop, foes, n);
  Run run; run.user = fop; run.other = n > 0 ? foes[0] : nullptr; run.turnEnd = true;
  RunBlocks(a->endOfTurn, run);
  return 1;
}
}

void EndOfTurn() {
  if (!sLoaded) return;
  Tick();
  StrongSync(nullptr, true);
  EnsureInstalled();
  FlushDrops();
  for (auto& m : sMons) { m.heating = false; m.shellArmed = false; m.shellHit = false; }
  MvEndOfTurn();
  fightFloorLoopValidFightOutPokemon(nullptr, [](void* fop, uint16_t, void*) -> int32_t { CheckBerry(fop); SymbiosisCheck(fop); return 1; }, nullptr, 0);
  fightFloorLoopValidFightOutPokemon(nullptr, EachMon, nullptr, 0);
  if (sAnyAlly) fightFloorLoopValidFightOutPokemon(nullptr, [](void* f, uint16_t, void*) -> int32_t {
    const xb::AbilityDef* a = Alive(f) ? AbilityOf(f) : nullptr;
    if (a == nullptr || a->name != "Healer") return 1;
    void* ally = AllyOf(f);
    if (ally == nullptr) return 1;
    bool has = false;
    for (uint16_t id = 3; id <= 8; id++) if (fightOutPokemonIsJoutaiDataId(ally, id)) has = true;
    if (!has) return 1;
    const int roll = static_cast<int>(HSD_Rand() % 100);
    Log("Healer: the partner has a status problem: roll ", std::to_string(roll));
    static const bool force = std::getenv("XD_HEALER_FORCE") != nullptr && std::getenv("XD_SETTINGS_DIR") != nullptr;
    if (roll >= 30 && !force) return 1;
    for (uint16_t id = 3; id <= 8; id++) if (fightOutPokemonIsJoutaiDataId(ally, id)) fightOutPokemonInitJoutaiDataId(ally, id);
    Log("Healer: the partner's status problem is cured", "");
    Say(sMsgHealer, ally);
    return 1;
  }, nullptr, 0);
  if (xd::helditems::Loaded()) {
    fightFloorLoopValidFightOutPokemon(nullptr, [](void* p, uint16_t, void*) -> int32_t {
      using xd::helditems::Kind;
      if (!Alive(p)) return 1;
      const auto item = xd::helditems::ActiveFor(p);
      if (item == Kind::BlackSludge) {
        if (HasType(p, 3)) {
          if (!PortXD_HeldHealBlocked(p))
            HealWith(p, std::max<uint32_t>(1, fightOutPokemonMaxHpWaruValue(p, 16)), sBlockScript.at(&sSludgeHeal), false);
        } else if (fightOutPokemonGetTokuseiDataId(p) != 98) {
          HurtWith(p, std::max<uint32_t>(1, fightOutPokemonMaxHpWaruValue(p, 8)), sBlockScript.at(&sSludgeHurt), true);
        }
        return 1;
      }
      if ((item != Kind::FlameOrb && item != Kind::ToxicOrb) || HasStatus(p)) return 1;
      const uint8_t code = item == Kind::FlameOrb ? 3 : 6;
      if (StatusBlocked(p, code)) return 1;
      void* prev = Target(0x11);
      fightFloor_SetAttackPokemonPtr(nullptr, p);
      ApplyTo(p, code);
      fightFloor_SetAttackPokemonPtr(nullptr, prev);
      return 1;
    }, nullptr, 0);
  }
  xd::forms::BattleFormTurnEnd();
  if (sTerrain != 0 && sTerrainEnd >= sLastTurn && sTerrain == 1) {
    fightFloorLoopValidFightOutPokemon(nullptr, [](void* fop, uint16_t, void*) -> int32_t {
      if (Alive(fop) && Grounded(fop) && fightOutPokemonIsHpMantan(fop) == 0) {
        const auto it = sBlockScript.find(&sTerrainHeal);
        HealWith(fop, std::max<uint32_t>(1, fightOutPokemonMaxHpWaruValue(fop, 16)), it == sBlockScript.end() ? -1 : it->second, false);
      }
      return 1;
    }, nullptr, 0);
  }
  if (sTerrain != 0 && sTerrainEnd == sLastTurn) {
    void* any = nullptr;
    fightFloorLoopValidFightOutPokemon(nullptr, [](void* fop, uint16_t, void* out) -> int32_t {
      if (*static_cast<void**>(out) == nullptr && Alive(fop)) *static_cast<void**>(out) = fop;
      return 1;
    }, &any, 0);
    if (any != nullptr) Say(sMsgTerrainEnd[sTerrain], any);
    sTerrain = 0; sTerrainEnd = -1;
  }
  for (size_t i = 0; i < sFieldEnd.size(); i++) {
    if (sFieldEnd[i] >= 0 && sFieldEnd[i] == sLastTurn) {
      sFieldEnd[i] = -1;
      std::fprintf(stderr, "[mod battle] field %s ends\n", sDefs.fieldNames[i].c_str());
    }
  }
}

void BadgeCheck() {
  if (!sLoaded) return;
  void* atk = Target(0x11);
  void* def = Target(0x12);
  if (atk == nullptr || def == nullptr || atk == def || !Alive(def) || (ServerStatusFlag & 0x02000000u) != 0) return;
  const xb::AbilityDef* d = AbilityOf(def);
  if (d == nullptr || !d->reflectStatus || AbilityOf(atk) == d) return;
  const uint16_t move = fightOutPokemon_GetUseWazaDataId(atk);
  if (wazaDB_GetMajikku(move) != 1) return;
  if (fightOutPokemonCheckWriteJoutaiDataId(def, 0x37) == 2) {
    fightOutPokemonWriteJoutaiDataId(def, 0x37, 0);
    sBounceFop = def;
  }
}
void ProtectPenalty(void* atk, void* def, uint16_t move) {
  if (!sLoaded || atk == nullptr || def == nullptr || !Alive(atk)) return;
  const int kind = MonOf(def).protect;
  if (kind == 0 || wazaDB_GetDageki(move) == 0) return;
  EnsureInstalled();
  if (kind == 1) ChangeStat(atk, 1, -2);
  else if (kind == 3) ApplyTo(atk, 2);
  else if (kind == 2) {
    const auto it = sBlockScript.find(&sSpikyHurt);
    HurtWith(atk, std::max<uint32_t>(1, fightOutPokemonMaxHpWaruValue(atk, 8)), it == sBlockScript.end() ? -1 : it->second, false);
  }
}
bool PriorityBlocked() {
  if (!sLoaded) return false;
  void* atk = Target(0x11);
  void* def = Target(0x12);
  if (atk == nullptr || def == nullptr || atk == def || !Alive(def) || OnPlayersSide(atk) == OnPlayersSide(def)) return false;
  const uint16_t move = fightOutPokemon_GetUseWazaDataId(atk);
  if (move == 0 || PriorityOf(atk, move, wazaDB_GetPri(move)) <= 0) return false;
  const xb::AbilityDef* d = AbilityOf(def);
  const xb::AbilityDef* mine = AbilityOf(atk);
  if (mine != nullptr && mine->name == "Prankster" && xd::rulegen::AtLeast(7) && wazaDB_GetIryoku(move) == 0 && HasType(def, 17)) {
    Log("Prankster: the status move fails against a Dark Pokemon (Gen 7 rules)", "");
    EnsureInstalled();
    fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailedWithMessage));
    return true;
  }
  const bool ability = d != nullptr && d->blocksPriority;
  const bool terrain = TerrainNow() == 3 && Grounded(def);
  if (!ability && !terrain) return false;
  EnsureInstalled();
  fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailedWithMessage));
  return true;
}
bool AromaBlocked() {
  if (!sLoaded || !sAnyAlly) return false;
  void* atk = Target(0x11);
  void* def = Target(0x12);
  if (atk == nullptr || def == nullptr || atk == def || !Alive(def)) return false;
  const uint16_t move = fightOutPokemon_GetUseWazaDataId(atk);
  if (move != 50 && move != 213 && move != 227 && move != 259 && move != 269 && move != 397) return false;
  if (!SelfOrAllyHas(def, "Aroma Veil")) return false;
  Log("Aroma Veil: the move is refused: move ", std::to_string(move));
  EnsureInstalled();
  Say(sMsgAroma, def);
  fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailedWithMessage));
  return true;
}

void SnapshotStages(void* def, uint8_t before[7]) {
  auto* p = static_cast<uint8_t*>(def);
  before[0] = fightOutPokemonBiosGetAbicntPhyAtk(p); before[1] = fightOutPokemonBiosGetAbicntPhyDef(p); before[2] = fightOutPokemonBiosGetAbicntNimbleness(p);
  before[3] = fightOutPokemonBiosGetAbicntSpeAtk(p); before[4] = fightOutPokemonBiosGetAbicntSpeDef(p); before[5] = fightOutPokemonBiosGetAbicntAverage(p);
  before[6] = fightOutPokemonBiosGetAbicntAvoid(p);
}

void StatsMayHaveFallen(void* def, const uint8_t before[7], void* cause) {
  if (!sLoaded || def == nullptr) return;
  if (cause != nullptr && (cause == def || OnPlayersSide(cause) == OnPlayersSide(def))) return;
  const xb::AbilityDef* a = AbilityOf(def);
  if (a == nullptr || a->statDropped.empty()) return;
  auto* p = static_cast<uint8_t*>(def);
  const uint8_t now[7] = {fightOutPokemonBiosGetAbicntPhyAtk(p), fightOutPokemonBiosGetAbicntPhyDef(p), fightOutPokemonBiosGetAbicntNimbleness(p),
                          fightOutPokemonBiosGetAbicntSpeAtk(p), fightOutPokemonBiosGetAbicntSpeDef(p), fightOutPokemonBiosGetAbicntAverage(p),
                          fightOutPokemonBiosGetAbicntAvoid(p)};
  for (int i = 0; i < 7; i++) {
    if (now[i] < before[i]) { sDropReact = def; sDropCheck = false; FlushDrops(); return; }
  }
}

void BadgeCheckDone() {
  if (sBounceFop != nullptr) { fightOutPokemonInitJoutaiDataId(sBounceFop, 0x37); sBounceFop = nullptr; }
}

void TsuikaCheck() {
  if (!sLoaded) return;
  void* atk = Target(0x11);
  const xb::AbilityDef* a = AbilityOf(atk);
  if (a != nullptr && a->removesSecondary && atk != nullptr && wazaDB_GetIryoku(fightOutPokemon_GetUseWazaDataId(atk)) > 0) ServerWork[3] = 0;
}

struct RealMon { uint8_t level; uint32_t exp; uint16_t hp, maxHp; };
static std::map<void*, RealMon> sReal;

static int ScaledHp(int hp, int fromMax, int toMax) {
  if (hp <= 0 || fromMax <= 0) return 0;
  int v = static_cast<int>((static_cast<int64_t>(hp) * toMax + fromMax / 2) / fromMax);
  if (v < 1) v = 1;
  if (v > toMax) v = toMax;
  return v;
}

void BattleEnded() {
  sDancers.clear(); sPbSecond = false; sPbNoSecond = false;
  if (!sLoaded) return;
  ResetBattle();
  if (sRules != nullptr) Log("rules back to normal: ", sRules->name);
  sRules = nullptr;
}

void RuleLevel(void* pokemon) {
  if (sRules == nullptr || pokemon == nullptr) return;
  const int now = pokemonBiosGetLevel(pokemon);
  int target = now;
  if (sRules->levelAll > 0) target = sRules->levelAll;
  else if (sRules->levelCap > 0 && now > sRules->levelCap) target = sRules->levelCap;
  if (target != now && target >= 1 && target <= 100) {
    const RealMon real{static_cast<uint8_t>(now), pokemon_GetExp(pokemon), pokemon_GetHp(pokemon), pokemon_GetMaxHp(pokemon)};
    PortXD_PokemonSetLevelStats(pokemon, static_cast<uint8_t>(target));
    const int newMax = pokemon_GetMaxHp(pokemon);
    pokemon_SetHp(pokemon, static_cast<uint16_t>(ScaledHp(real.hp, real.maxHp, newMax)));
    pokemon_SetExp(pokemon, pokemonGetLevelToExp(pokemon, static_cast<uint8_t>(target)));
    sReal[pokemon] = real;
    std::fprintf(stderr, "[mod battle] rule %s: level %d -> %d (real level %d, exp %u, HP %u/%u kept for the end)\n", sRules->name.c_str(), now, target, now,
                 static_cast<unsigned>(real.exp), static_cast<unsigned>(real.hp), static_cast<unsigned>(real.maxHp));
  }
}

void ForgetCopy(void* pokemon) { sReal.erase(pokemon); }

void GiveBackUsedItems(void* trainer) {
  if (sUsedUp.empty() || trainer == nullptr) return;
  for (uint16_t i = 0; i < 6; i++) {
    void* fp = fightTrainerGetValidFightPokemonPtr(trainer, i);
    if (fp == nullptr) continue;
    for (const UsedUp& u : sUsedUp) {
      if (u.fightPokemon != fp) continue;
      void* moto = fightPokemon_GetMotoPokemonPtr(fp);
      if (moto == nullptr || pokemonBiosGetItemDataId(moto) != 0) continue;
      pokemonBiosSetItemDataId(moto, u.item);
      Log("held item given back after the battle: party slot ", std::to_string(i));
    }
  }
}

bool RestoreRealLevels(void* trainer) {
  if (sReal.empty() || trainer == nullptr) return false;
  bool any = false;
  for (uint16_t i = 0; i < 6; i++) {
    void* fp = fightTrainerGetValidFightPokemonPtr(trainer, i);
    if (fp == nullptr) continue;
    void* buff = fightPokemon_GetPokemonBuffPtr(fp);
    auto it = sReal.find(buff);
    if (it == sReal.end()) continue;
    const RealMon real = it->second;
    const int curHp = pokemon_GetHp(buff), curMax = pokemon_GetMaxHp(buff);
    pokemon_SetExp(buff, real.exp);
    PortXD_PokemonSetLevelStats(buff, real.level);
    const int newMax = pokemon_GetMaxHp(buff);
    const int hp = ScaledHp(curHp, curMax, newMax);
    pokemon_SetHp(buff, static_cast<uint16_t>(hp));
    fightPokemon_SetLevelUpFlag(fp, 0);
    std::fprintf(stderr, "[mod battle] level back to the real %d (exp %u, HP %d/%d)\n", static_cast<int>(real.level), static_cast<unsigned>(real.exp), hp, newMax);
    sReal.erase(it);
    any = true;
  }
  return any;
}

bool SetRules(const std::string& name) {
  if (name.empty() || name == "none") { sRules = nullptr; return true; }
  auto low = [](std::string s) { for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; };
  for (const auto& r : sDefs.ruleSets) {
    if (low(r.name) == low(name)) {
      sRules = &r;
      sRuleWeatherDone = false;
      Log("rules for the battle: ", r.name);
      if (r.forceDouble) Log("force_double is not available yet (the rule set ", r.name + " keeps the battle's own style)");
      return true;
    }
  }
  return false;
}

}

extern "C" {

static int InfiltratorIgnoresSubstitute(void* attacker, void*, uint16_t waza) { return xd::modbattle::IgnoresSubstitute(attacker, waza) ? 1 : 0; }
void fightOutPokemonSetVisibility(void* fop, int visible);
void fightSeqVanishOff(void* fop);
extern "C" void* (*PortXD_StrongWindsBlockSeq)(void);
namespace {
void* StrongWindsBlock() { std::fprintf(stderr, "[mod battle] Delta Stream: a weather move was refused by the strong winds\n"); return xd::modbattle::StrongWindsBlockScript(); }
struct WindHookInstaller { WindHookInstaller() { PortXD_StrongWindsBlockSeq = &StrongWindsBlock; } } sWindHookInstaller;
}
extern "C" void (*PortXD_IllusionBroken)(void* fop);
extern "C" void (*PortXD_CarriedChanged)(void* fop, int carried);
extern "C" void* (*PortXD_CarriedSkipSeq)(void* fop);
namespace {
void CarriedChanged(void* fop, int carried) { if (carried) fightOutPokemonSetVisibility(fop, 0); else fightSeqVanishOff(fop); }
void* CarriedSkip(void*) { std::fprintf(stderr, "[mod battle] Sky Drop: the carried Pokemon's move is skipped\n"); return PortXD_GameAddress(xd::modbattle::kSkipScript); }
struct CarryHookInstaller { CarryHookInstaller() { PortXD_CarriedChanged = &CarriedChanged; PortXD_CarriedSkipSeq = &CarriedSkip; } } sCarryHookInstaller;
}
void PortXD_ModOutCreate(void* fop, void* fp, void* seq) {
  fightOutPokemonCreate(fop, fp, seq);
  xd::modbattle::IllusionSetup(fop);
}
extern "C" void PortXD_RebuildBattlerModel(void* fop);
void PortXD_ModDasu(void* trainer, void* fop, uint8_t mode) {
  if (fop != nullptr && fop == xd::modbattle::sIllusionModelPending) {
    xd::modbattle::sIllusionModelPending = nullptr;
    PortXD_RebuildBattlerModel(fop);
  }
  fightOutPokemonDasuEffect(trainer, fop, mode);
}
namespace { struct IllusionHookInstaller { IllusionHookInstaller() { PortXD_IllusionBroken = &xd::modbattle::IllusionBroken; } } sIllusionHookInstaller; }
extern "C" int (*PortXD_VanishKind)(uint16_t waza);
namespace {
int VanishKindOf(uint16_t waza) {
  const int64_t it = xd::modbattle::VanishDonorOf(waza);
  if (it != 0 && xd::modbattle::VanishUntouchable(waza)) return 0x58;
  return it == 91 ? 0x20 : it == 291 ? 0x21 : it != 0 ? 0x1F : 0;
}
struct VanishHookInstaller { VanishHookInstaller() { PortXD_VanishKind = &VanishKindOf; } } sVanishHookInstaller;
}
extern "C" int (*PortXD_IgnoresSubstitute)(void* attacker, void* target, uint16_t waza);
namespace {
struct SubstituteHookInstaller { SubstituteHookInstaller() { PortXD_IgnoresSubstitute = &InfiltratorIgnoresSubstitute; } } sSubstituteHookInstaller;
}

uint8_t PortXD_RealSideJoutai(void* side, uint16_t id);
uint8_t fightSideIsJoutaiDataId(void* side, uint16_t id) {
  const uint8_t r = PortXD_RealSideJoutai(side, id);
  if (r == 1 && xd::modbattle::SideIgnored(side, id)) return 0;
  return r;
}

void PortXD_ModBackFightPokemon(void* trainer, uint8_t restoreItem) {
  const bool touched = xd::modbattle::RestoreRealLevels(trainer);
  fightTrainerBackFightPokemonToTemotiPokemon(trainer, restoreItem);
  xd::modbattle::GiveBackUsedItems(trainer);
  if (touched) {
    for (uint16_t i = 0; i < 6; i++) {
      void* fp = fightTrainerGetValidFightPokemonPtr(trainer, i);
      void* moto = fp ? fightPokemon_GetMotoPokemonPtr(fp) : nullptr;
      if (moto) std::fprintf(stderr, "[mod battle] copied back into the party: slot %u level %u exp %u HP %u/%u\n", i, static_cast<unsigned>(pokemonBiosGetLevel(moto)),
                             static_cast<unsigned>(pokemon_GetExp(moto)), static_cast<unsigned>(pokemon_GetHp(moto)), static_cast<unsigned>(pokemon_GetMaxHp(moto)));
    }
  }
}

void PortXD_ModBadgeCheck(void) {
  if (xd::modbattle::PriorityBlocked() || xd::modbattle::AromaBlocked()) return;
  xd::modbattle::BadgeCheck();
  WS_BADGECHECK();
  xd::modbattle::BadgeCheckDone();
}
void WS_WEATHER_CHANGE(void);
void fightFloor_SetAttackPokemonFightWazaJoutaiDataId(uint32_t floor, uint32_t id);
void PortXD_ModWeatherChange(void) {
  const auto* cmd = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
  if (cmd != nullptr && xd::modbattle::Active()) {
    if (void* block = xd::modbattle::StrongWeatherMoveBlock(cmd[1])) {
      fightFloor_SetAttackPokemonFightWazaJoutaiDataId(0, 0x40);
      fightSeq_JumpWazaSeq(block);
      return;
    }
  }
  WS_WEATHER_CHANGE();
}
uint8_t PortXD_RealFloorCheckWrite(void* joutai, uint16_t id);
uint8_t fightFloorCheckWriteJoutaiDataId(void* joutai, uint16_t id) {
  const uint8_t r = PortXD_RealFloorCheckWrite(joutai, id);
  if (r == 2 && joutai == nullptr && xd::modbattle::StrongWeatherRefuses(id)) return 1;
  return r;
}
extern "C" int PortXD_NightmareAsleep(void* fop) {
  return xd::modbattle::Active() && fop != nullptr && xd::modbattle::Comatose(fop) ? 1 : 0;
}
extern "C" int PortXD_ExtraPastSubstitute(void* attacker, void* target) {
  return attacker != nullptr && target != nullptr && attacker != target && xd::modbattle::IgnoresSubstitute(attacker, fightOutPokemon_GetUseWazaDataId(attacker)) ? 1 : 0;
}
static bool InfiltratorPastCheck(const uint8_t* c) {
  if (c == nullptr || c[5] != 0x14) return false;
  void* p = fightTargetGetPtrAsNowFightType(c[1], 0);
  void* atk = fightTargetGetPtrAsNowFightType(0x11, 0);
  return p != nullptr && atk != nullptr && p != atk && fightOutPokemonIsJoutaiDataId(p, 0x14) == 1 && xd::modbattle::IgnoresSubstitute(atk, fightOutPokemon_GetUseWazaDataId(atk));
}
void PortXD_ModConditionCheck(void) {
  if (xd::modbattle::Active() || xd::rulegen::AtLeast(6)) {
    const auto* c = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
    if (InfiltratorPastCheck(c)) { fightSeq_NextWazaSeq(10); return; }
    if (c != nullptr && c[5] == 8 && c[2] == 0 && c[3] == 0 && c[4] == 0) {
      void* p = fightTargetGetPtrAsNowFightType(c[1], 0);
      if (xd::modbattle::Comatose(p) && fightOutPokemonIsJoutaiDataId(p, 8) == 0) {
        std::fprintf(stderr, "[mod battle] Comatose: the script's sleep check answers yes\n");
        fightSeq_JumpWazaSeq(PortXD_GameAddress((uint32_t(c[6]) << 24) | (uint32_t(c[7]) << 16) | (uint32_t(c[8]) << 8) | c[9]));
        return;
      }
    }
  }
  WS_CONDITION_CHECK();
}
void PortXD_ModKizetsu(void) {
  const auto* c = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
  void* fainted = c != nullptr && xd::modbattle::Active() ? fightTargetGetPtrAsNowFightType(c[1], 0) : nullptr;
  WS_KIZETSU();
  if (fainted != nullptr) xd::modbattle::AnyFaint(fainted);
}
void PortXD_ModCondition2Check(void) {
  if (xd::modbattle::Active()) {
    const auto* c = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
    if (InfiltratorPastCheck(c)) { fightSeq_NextWazaSeq(10); return; }
    if (c != nullptr && c[5] == 8 && c[2] == 0 && c[3] == 0 && c[4] == 0) {
      void* p = fightTargetGetPtrAsNowFightType(c[1], 0);
      if (xd::modbattle::Comatose(p) && fightOutPokemonIsJoutaiDataId(p, 8) == 0) {
        fightSeq_JumpWazaSeq(PortXD_GameAddress((uint32_t(c[6]) << 24) | (uint32_t(c[7]) << 16) | (uint32_t(c[8]) << 8) | c[9]));
        return;
      }
    }
  }
  WS_CONDITION2_CHECK();
}
extern "C" void PortXD_ModOpenMsg(uint32_t msg) {
  static const bool logAll = std::getenv("XD_MOD_MSG_LOG") != nullptr;
  if (xd::modbattle::Active() && xd::modbattle::GameStatLineSkipped()) { std::fprintf(stderr, "[mod battle] game line skipped (message_replaces)\n"); return; }
  if (logAll && xd::modbattle::Active()) std::fprintf(stderr, "[mod battle] game line shown 0x%08X\n", msg);
  fightSeqOpenMsg(msg);
}
void PortXD_ModCondChg(void) {
  if (xd::modbattle::Active()) {
    const auto* c = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
    if (c != nullptr && xd::modbattle::CondChgPre(c[1])) { fightSeq_JumpWazaSeq(PortXD_GameAddress((uint32_t(c[2]) << 24) | (uint32_t(c[3]) << 16) | (uint32_t(c[4]) << 8) | c[5])); return; }
  }
  void* atk = fightTargetGetPtrAsNowFightType(0x11, 0);
  void* def = fightTargetGetPtrAsNowFightType(0x12, 0);
  {
    const void* cmd = fightSeq_GetWazaSeq();
    if (xd::modbattle::Active() && cmd != nullptr && cmd == PortXD_GameAddress(0x804178A5u + 31u)) {
      void* in = fightTargetGetPtrAsNowFightType(0x19, 0);
      if (in != nullptr) atk = in;
    }
  }
  const bool track = xd::modbattle::Active() && atk != nullptr && def != nullptr && atk != def;
  uint8_t before[7] = {};
  if (track) xd::modbattle::SnapshotStages(def, before);
  WS_CONDCHG();
  if (track) xd::modbattle::StatsMayHaveFallen(def, before, atk);
}
extern "C" uint8_t PortXD_GuardJoutai(void* fop, uint16_t id) {
  const uint8_t r = fightOutPokemonIsJoutaiDataId(fop, id);
  if (id == 0x2B && r == 1 && fop != nullptr && xd::modbattle::Active()) {
    void* atk = fightTargetGetPtrAsNowFightType(0x11, 0);
    if (atk != nullptr && fop == fightTargetGetPtrAsNowFightType(0x12, 0) && xd::modbattle::GuardPasses(atk, fop, fightOutPokemon_GetUseWazaDataId(atk))) {
      static int told = 0;
      if (told++ < 20) std::fprintf(stderr, "[mod battle] guard: the move passes this kind of protection\n");
      return 0;
    }
    if (atk != nullptr && fop == fightTargetGetPtrAsNowFightType(0x12, 0)) {
      static int stopped = 0;
      if (stopped++ < 20) std::fprintf(stderr, "[mod battle] guard: the move is stopped by the protection\n");
    }
  }
  return r;
}
void PortXD_ModGuardCheck(void) {
  void* atk = fightTargetGetPtrAsNowFightType(0x11, 0);
  void* def = fightTargetGetPtrAsNowFightType(0x12, 0);
  const uint16_t move = atk != nullptr ? fightOutPokemon_GetUseWazaDataId(atk) : 0;
  bool blocked = xd::modbattle::Active() && atk != nullptr && def != nullptr && move != 0 && wazaDB_GetMamoru(move) == 1 && fightOutPokemonIsJoutaiDataId(def, 0x2B) == 1;
  if (blocked && xd::modbattle::GuardPasses(atk, def, move)) blocked = false;
  WS_GUARDCHECK();
  if (blocked) xd::modbattle::ProtectPenalty(atk, def, move);
}
void PortXD_ModCheckType(void) {
  const auto* cmd = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
  const bool on = cmd != nullptr && xd::modbattle::CorrosionBeginType(cmd[1], cmd[2]);
  WS_CHECK_TYPE();
  if (on) {
    const auto* after = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
    static int told = 0;
    if (told++ < 6) std::fprintf(stderr, "[mod battle] Corrosion: the type check %s\n", after == cmd + 7 ? "passed (the script goes on)" : "still refused (the script jumped)");
    xd::modbattle::CorrosionEnd();
  }
}
uint8_t PortXD_ModIsType(void* fop, uint32_t type) {
  const uint8_t r = fightOutPokemonIsZokuseiDataId(fop, static_cast<uint16_t>(type));
  return r != 0 && xd::modbattle::TypeHiddenFrom(fop, static_cast<uint16_t>(type)) ? 0 : r;
}
void PortXD_XgFixWazaEnd(void);
void PortXD_ModWazaEnd(void) {
  PortXD_XgFixWazaEnd();
  if (xd::modbattle::WazaEndHook()) return;
  xd::modbattle::RulesMoveEnd();
  WS_WAZAEND();
}
void PortXD_ModTsuikaCheck(void) {
  xd::modbattle::TsuikaCheck();
  WS_TSUIKA_CHECK();
}
void PortXD_ModSizenkaifuku(void) {
  const auto* cmd = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
  if (cmd != nullptr && xd::modbattle::Active()) xd::modbattle::SwitchingOut(fightTargetGetPtrAsNowFightType(cmd[1], 0));
  WS_SIZENKAIHUKU();
}

static void* sCmpFop[2];
static int sCmpN = 0, sPriN = 0;
uint16_t PortXD_ModCmpWaza(void* fop) {
  const uint16_t chosen = fightOutPokemonGetCmpNimblenessWazaDataId(fop);
  if (xd::modbattle::Active()) {
    if (sCmpN >= 2) sCmpN = 0;
    sCmpFop[sCmpN++] = fop;
    xd::modbattle::ChosenMove(fop, chosen);
  }
  return chosen;
}
extern "C" uint16_t fightOutPokemon_GetLastUseWazaDataId(void* fop);
extern "C" uint16_t PortXD_ModLastUse(void* fop) {
  const uint16_t last = fightOutPokemon_GetLastUseWazaDataId(fop);
  if (xd::modbattle::SharedGuard(last) && xd::modbattle::ProtectForced(fop)) { static int told = 0; if (told++ < 6) std::fprintf(stderr, "[mod battle] Protect's roll counts the Wide Guard / Quick Guard before it as a Protect\n"); }
  if (xd::modbattle::ProtectForced(fop)) { static int told = 0; if (told++ < 4) std::fprintf(stderr, "[rules] Protect's own roll is not used (the chain was rolled before the move)\n"); return 0; }
  if (xd::modbattle::SharedGuard(last)) { static int told = 0; if (told++ < 6) std::fprintf(stderr, "[mod battle] Protect's roll counts the Wide Guard / Quick Guard before it as a Protect\n"); return 0xB6; }
  return last;
}
extern "C" uint8_t PortXD_ModRange(uint16_t waza) {
  return xd::modbattle::PartnerRange(waza) ? 0 : wazaDB_GetRangeId(waza);
}
int8_t PortXD_ModPri(uint16_t waza) {
  const int32_t pri = wazaDB_GetPri(waza);
  if (!xd::modbattle::Active()) return static_cast<int8_t>(pri);
  void* fop = sCmpN == 2 ? sCmpFop[sPriN] : nullptr;
  sPriN = (sPriN + 1) % 2;
  if (sPriN == 0) sCmpN = 0;
  return static_cast<int8_t>(xd::modbattle::PriorityOf(fop, waza, pri));
}

void PortXD_RealWsTypeCheck(void);
uint8_t wazaCheckDarkWaza(uint16_t waza);
uint8_t pokemonIsDarkPokemon(void* pokemon);
uint8_t fightSeqTameWazaTurnCheck(void* fop, uint16_t waza);
void fightFloor_SetAttackPokemonFightWazaJoutaiDataId(uint32_t floor, uint32_t id);
void fightOutPokemon_SetHitWazaDataId(void* fop, uint16_t waza);
void fightOutPokemon_SetHitWazaZokuseiDataId(void* fop, uint16_t type);
void WS_TYPE_CHECK(void) {
  PortXD_RealWsTypeCheck();
  static const bool off = std::getenv("XD_SHADOW_WONDER_GUARD") != nullptr && std::getenv("XD_SHADOW_WONDER_GUARD")[0] == '0';
  const bool enabled = !off && (!xd::pt::LoadedRandomizer().empty() || !xd::pt::LoadedMoreShadows().empty());
  if (!enabled) return;
  void* atk = fightTargetGetPtrAsNowFightType(0x11, 0);
  void* def = fightTargetGetPtrAsNowFightType(0x12, 0);
  if (atk == nullptr || def == nullptr) return;
  const uint16_t waza = fightOutPokemon_GetUseWazaDataId(atk);
  if (waza == 0xA5 || wazaCheckDarkWaza(waza) != 1 || wazaDB_GetIryoku(waza) == 0) return;
  if (fightOutPokemonGetTokuseiDataId(def) != 0x19 || pokemonIsDarkPokemon(fightOutPokemonGetPokemonPtr(def)) != 1) return;
  if (fightSeqTameWazaTurnCheck(atk, waza) != 2) return;
  fightFloor_SetAttackPokemonFightWazaJoutaiDataId(0, 0x40);
  fightOutPokemon_SetHitWazaDataId(def, 0);
  fightOutPokemon_SetHitWazaZokuseiDataId(def, 9);
  ServerWork[6] = 3;
  std::fprintf(stderr, "[mod battle] Wonder Guard: a Shadow Pokemon blocks the Shadow move %u\n", static_cast<unsigned>(waza));
}

}

extern "C" {
uint32_t pokemonGetTokuseiDataId(void* pokemon);
uint16_t pokemonDB_GetTokuseiDataId(uint16_t species, uint16_t slot);
uint16_t fightOutPokemon_GetTokuseiDataId(void* fop);
uint16_t fightTrainer_GetEnemyStoreTokuseiData(void* trainer, int16_t entry);
uint8_t PortXD_RealMonohiroi(void* pokemon);
uint16_t pokemonGetSoubiItemDataId(void* pokemon);

uint16_t PortXD_NativePokemonTokusei(void* pokemon) { return static_cast<uint16_t>(xd::modbattle::AiAbility(pokemonGetTokuseiDataId(pokemon), "native check")); }
uint16_t PortXD_AiPokemonTokusei(void* pokemon) { return static_cast<uint16_t>(xd::modbattle::AiAbility(pokemonGetTokuseiDataId(pokemon), "trainer AI")); }
uint16_t PortXD_NativeFopTokusei(void* fop) { return static_cast<uint16_t>(xd::modbattle::AiAbility(fightOutPokemon_GetTokuseiDataId(fop), "running away")); }
uint16_t PortXD_AiDbTokusei(uint16_t species, uint16_t slot) { return static_cast<uint16_t>(xd::modbattle::AiAbility(pokemonDB_GetTokuseiDataId(species, slot), "trainer AI")); }
uint16_t PortXD_AiStoredTokusei(void* trainer, int16_t entry) { return static_cast<uint16_t>(xd::modbattle::AiAbility(fightTrainer_GetEnemyStoreTokuseiData(trainer, entry), "trainer AI")); }
uint8_t pokemonCheckSetMonohiroi(void* pokemon) {
  if (pokemon != nullptr && xd::modbattle::Active()) {
    const uint32_t real = pokemonGetTokuseiDataId(pokemon);
    if (real == 0x35 && xd::modbattle::ActsAs(real) != 0x35) {
      static int told = 0;
      if (told++ < 4) std::fprintf(stderr, "[mod battle] Pickup: switched off by a mod (no item is picked up)\n");
      return 0;
    }
  }
  return PortXD_RealMonohiroi(pokemon);
}
}

extern "C" {
uint16_t zokuseiBiosGetWazaJoutai(uint32_t id, uint32_t target);
int32_t zokuseiGetWazaJoutaiAsDefenseZokuseiAry(uint16_t type, uint16_t* ary, uint16_t count);

uint32_t PortXD_AiWazaZokusei(uint16_t waza) {
  xd::modbattle::AiNoteMove(waza);
  return wazaDB_GetZokuseiDataId(waza);
}
uint32_t PortXD_AiWazaIryoku(uint16_t waza) {
  xd::modbattle::AiNoteMove(waza);
  return static_cast<uint16_t>(wazaDB_GetIryoku(waza));
}
uint32_t PortXD_AiTypeJoutai(uint16_t wazaType, uint16_t defenderType) {
  return xd::modbattle::AiTypeAnswer(wazaType, defenderType, zokuseiGetWazaJoutai(wazaType, defenderType));
}
int32_t PortXD_AiTypeAry(uint16_t wazaType, uint16_t* ary, uint16_t count) {
  if (xd::modbattle::AiMoveWithOwnAnswers(wazaType) == nullptr) return zokuseiGetWazaJoutaiAsDefenseZokuseiAry(wazaType, ary, count);
  uint16_t super = 0, resisted = 0;
  for (uint16_t i = 0; i < count; i++) {
    if (ary[i] == 9) continue;
    const uint16_t r = xd::modbattle::AiTypeAnswer(wazaType, ary[i], zokuseiBiosGetWazaJoutai(wazaType, ary[i]));
    if (r == 0x43) return 0x43;
    if (r == 0x41) super++;
    else if (r == 0x42) resisted++;
  }
  if (super == resisted) return 0x3F;
  return super > resisted ? 0x41 : 0x42;
}
}

extern "C" uint16_t PortXD_LowKickWeight(uint32_t species) {
  const uint16_t w = pokemonDB_GetWeight(species);
  void* target = fightTargetGetPtrAsNowFightType(0x12, 0);
  if (target == nullptr || xd::xg::On()) return w;
  if (xd::gen4::IgnoresFoeAbility(fightTargetGetPtrAsNowFightType(0x11, 0))) return w;
  const uint16_t ab = fightOutPokemonGetTokuseiDataId(target);
  if (ab == 134) return static_cast<uint16_t>(w * 2 > 0xFFFF ? 0xFFFF : w * 2);
  if (ab == 135) return static_cast<uint16_t>(w / 2 < 1 ? 1 : w / 2);
  return w;
}
