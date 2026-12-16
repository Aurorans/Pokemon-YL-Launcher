#include "xd_challenges.h"
#include "xd_gen4.h"
#include "xd_held_items.h"
#include "xd_forms.h"
#include "xd_gen_rules.h"
#include "xd_gen4_abilities.h"
#include "xd_xg.h"
#include "xd_mod_battle.h"

#include <cstdint>
#include "port_addr_window.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <initializer_list>
#include <utility>
#include "savestate_features.h"

extern "C" {
void* wazaDataBiosGetPtr(uint16_t index);
int32_t PortXD_RealDamageCalc(void* attacker, void* defender, void* attackSide, uint16_t waza, uint16_t iryoku, int32_t zokusei);
uint16_t zokuseiGetWazaJoutai(uint16_t wazaType, uint16_t defenderType);
uint16_t fightOutPokemonGetTokuseiDataId(void* fop);
uint16_t fightOutPokemonGetZokuseiDataId(void* fop, uint8_t index);
void* fightOutPokemon_GetFightWazaPtr(void* fop);
uint8_t fightWaza_GetCritical(void* waza);
uint16_t wazaDB_GetIryoku(uint16_t waza);
uint16_t wazaDB_GetZokuseiDataId(uint16_t waza);
uint16_t wazaDB_GetSeqId(uint16_t waza);
uint8_t wazaDB_GetAvg(uint16_t waza);
uint8_t wazaDB_GetAddFightKoukaAvg(uint16_t waza);
void* fightTargetGetPtrAsNowFightType(uint32_t kind, uint32_t arg);
uint32_t fightOutPokemonGetNowNimbleness(void* fop, uint8_t useBadge, uint8_t weather, uint16_t rnd, void* hero);
uint16_t fightFloor_GetTurnCount(void* floor);
void fightSeq_CallWazaSeqCustom(void* floor, void* script, uint32_t flag);
void PortVideo_Notice(const char* text, double seconds);
uint32_t PortXD_SplitCheckDarkWaza(uint16_t waza);
int32_t PortXD_SplitTypeKind(uint16_t type);
uint32_t fightFloorGetNowTenkouDataId(void* floor, uint8_t now);
uint16_t fightOutPokemonMaxHpWaruValue(void* fop, uint16_t divisor);
void fightWaza_SetDamage(void* fw, int32_t damage);
void fightWazaInitJoutai(void* fw);
void fightWazaBiosCopy(void* dst, void* src);
void fightFloor_SetAppointPokemonPtr(void* floor, void* fop);
uint8_t fightSide_GetMakibisiCheckFlag(void* side);
void fightSide_SetMakibisiCheckFlag(void* side, uint8_t flag);
uint8_t fightOutPokemonCheckFightOut(void* fop);
uint8_t fightWazaIsHit(void* fw);
uint8_t fightOutPokemonIsHpMantan(void* fop);
uint16_t fightOutPokemon_GetUseWazaDataId(void* fop);
void fightWaza_SetKaisuu(void* waza, uint8_t count);
void fightOutPokemonSetTokuseiDataId(void* fop, uint16_t id);
void* fightSeq_GetWazaSeq(void);
void fightSeq_CallWazaSeq(void* script);
void fightSeq_NextWazaSeq(int32_t size);
void WS_POKE_RESHUFFLE_END(void);
void WS_RENZOKU(void);
uint8_t PortXD_RealTokuseiWazaHit(void* attacker, void* defender, uint16_t waza);
extern uint8_t ServerWork[8];
uint8_t fightSeqOpenMsg(uint32_t msg);
void fightMsgctrlSetValue(int32_t id, uintptr_t value);
void fightMainWaitFrame(uint32_t frames);
void fightMenuCloseMsg(void);
void fightSeq_JumpWazaSeq(void* target);
void fightFloor_SetAttackPokemonPtr(int32_t floor, void* fop);
void fightSeqFloorJoutaiCheck(void);
void WS_KAIFUKU(void);
uint16_t fightOutPokemonNowHpWaruValue(void* fop, uint8_t divisor);
uint8_t fightOutPokemonIsJoutaiDataId(void* fop, uint16_t id);
void fightOutPokemonInitJoutaiDataId(void* fop, uint16_t id);
uint8_t fightOutPokemonIsJoutaiNormal(void* fop);
uint8_t fightOutPokemonGetSex(void* fop);
uint8_t fightOutPokemonIsGcHeroFightOutPokemon(void* fop);
uint32_t fightOutPokemonGetSoubiItemSoubiDataId(void* fop);
uint16_t fightOutPokemonGetSoubiItemDataId(void* fop);
uint32_t fightOutPokemon_GetDamageAtkValue(void* fop);
uint32_t fightOutPokemon_GetDamageSpeValue(void* fop);
uint16_t fightOutPokemon_GetLastSelectWazaDataId(void* fop);
void fightSideInitJoutaiDataId(void* side, uint16_t id);
uint8_t fightSideIsJoutaiDataId(void* side, uint32_t id);
uint8_t fightOutPokemonBiosGetAbicntPhyAtk(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntPhyDef(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntSpeAtk(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntSpeDef(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntNimbleness(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntAverage(uint8_t* p);
uint8_t fightOutPokemonBiosGetAbicntAvoid(uint8_t* p);
void fightOutPokemonBiosSetAbicntPhyAtk(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntPhyDef(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntSpeAtk(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntSpeDef(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntNimbleness(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntAverage(uint8_t* p, uint8_t v);
void fightOutPokemonBiosSetAbicntAvoid(uint8_t* p, uint8_t v);
void fightWaza_SetCritical(void* fw, uint32_t value);
uint32_t HSD_Rand(void);
void* fightOutPokemonGetPokemonPtr(void* fop);
uint16_t fightOutPokemonGetCmpNimblenessWazaDataId(void* fop);
void fightWazaSetUseWazaStatus(void* fw, uint16_t waza);
void* fightSeqSelectDefensePokemonPtr(void* atk, uint16_t waza, uint32_t type, uint32_t a, uint32_t b, uint32_t c, int32_t d);
void fightFloor_SetDefPokemonAndAtkFightWazaTargetId(int32_t floor, void* target);
uint8_t fightFloor_GetFightType(int32_t floor);
void fightWaza_SetZokusei(void* fw, uint32_t type);
uint16_t fightOutPokemonDoItemSoubi(void* fop, uint16_t item, uint8_t mode, uint8_t update);
uint16_t pokemon_GetPokemonWazaDataId(void* pokemon, uint32_t slot);
void pokemon_SetPokemonWazaPp(void* pokemon, uint32_t slot, uint8_t pp);
uint8_t pokemonWazaGetMaxPP(void* pokemon, uint16_t slot);
int16_t pokemonGetStatus(void* fop, uint32_t a, uint16_t id, uint32_t b);
void pokemonSetStatus(void* fop, int32_t a, int32_t id, int32_t b, uint32_t value);
uint16_t pokemon_GetPhyAtk(void* pokemon);
uint16_t pokemon_GetPhyDef(void* pokemon);
uint16_t pokemon_GetMaxHp(void* pokemon);
uint8_t wazaDB_GetRangeId(uint16_t waza);
uint16_t fightFloorGetValidFightOutPokemonCount(void* floor, uint8_t a, void* fop, uint8_t b);
int16_t fightFloor_GetFightSideFightOutPokemonSideMax(void* floor);
uint16_t fightFloorGetFightOutPokemonPtrAry(void* floor, uint8_t fightOut, uint8_t mode, void* fop, void** ary);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
void* pokemonDataBiosGetPtr(uint16_t species);
uint8_t pokemonDataBiosGetSinkaKind(void* data, uint16_t index);
uint16_t pokemonDataBiosGetSinkaPokemonDataId(void* data, uint16_t index);
uint8_t waza_GetZokuseiKindData(uint16_t waza);
uint16_t figthOutPokemonGetPokemonDataId(void* fop);
uint8_t fightOutPokemon_GetFightActionFlag(void* defender);
int32_t fightWaza_GetHitDamage(void* fw);
uint16_t fightWaza_GetUseWazaDataId(void* fw);
void WS_COUNTER(void);
int8_t fightWaza_GetWazaBanme(void* fw);
uint8_t pokemon_GetPokemonWazaPp(void* pokemon, uint32_t slot);
uint8_t fightOutPokemonIsNokoriHpFollowing(void* fop, uint8_t divisor);
uint8_t fightOutPokemonIsHinsi(void* fop);
uint8_t fightOutPokemonIsZokuseiDataId(void* fop, uint16_t type);
void wazaSequenceSysFreeAllWaza(void);
extern uint32_t ServerStatusFlag;
void* PortXD_GameAddress(uint32_t gcAddress);
void PortXD_AddScriptBlock(uint32_t gcAddress, void* bytes, uint32_t size);
}

namespace {

constexpr uint16_t kIronFist = 89, kAdaptability = 91, kSniper = 97, kNoGuard = 99, kTechnician = 101, kTintedLens = 110,
                   kFilter = 111, kScrappy = 113, kSolidRock = 116, kReckless = 120;
constexpr uint16_t kHeatproof = 85, kDrySkin = 87, kSolarPower = 94, kSkillLink = 92, kSnowCloak = 81;

bool Gen4On() { return !xd::xg::On() && xd::challenges::Active("gen4_rules"); }
int TailwindSpan() { return xd::rulegen::AtLeast(5) ? 3 : 2; }

bool XgFixesOn() { return xd::xg::On() && xd::challenges::Active(xd::xg::kMoveFixesRule); }
constexpr uint16_t kXgRoost = 117;
void* sXgRoostMon = nullptr;
int sXgRoostTurn = -1;
int sXgLastTurn = -1;
constexpr uint16_t kXgThunderSeq = 152;
struct XgFix {
  uint16_t id, seq, type;
};
constexpr uint16_t kXgFireFang = 213, kXgIceFang = 282, kXgFlareBlitz = 25, kXgBugBite = 40, kXgHeadSmash = 131, kXgDrainingKiss = 167,
                   kXgStompingTantrum = 175, kXgHurricane = 239, kXgKnockOff = 48, kXgThunder = 87;
constexpr XgFix kXgFixes[] = {{kXgFireFang, 4, 10},  {kXgIceFang, 5, 15},          {kXgFlareBlitz, 198, 10},
                              {kXgBugBite, 0, 6},    {kXgHeadSmash, 198, 5},       {kXgDrainingKiss, 3, 9},
                              {kXgStompingTantrum, 0, 4}, {kXgHurricane, 76, 2},   {kXgKnockOff, 188, 17},
                              {kXgThunder, kXgThunderSeq, 13}};
int XgExtraPercent();
bool XgIs(uint16_t used, uint16_t id) {
  if (used != id) return false;
  for (const XgFix& f : kXgFixes) {
    if (f.id == id) return wazaDB_GetSeqId(id) == f.seq && wazaDB_GetZokuseiDataId(id) == f.type;
  }
  return false;
}
struct XgMoveResult {
  void* mon = nullptr;
  bool failed = false;
};
XgMoveResult sXgResults[8];
void* sXgPendingMon = nullptr;
void XgTick() {
  const int turn = fightFloor_GetTurnCount(nullptr);
  if (turn < sXgLastTurn) {
    sXgRoostMon = nullptr, sXgRoostTurn = -1, sXgPendingMon = nullptr;
    for (auto& r : sXgResults) r = XgMoveResult();
  }
  sXgLastTurn = turn;
}
bool XgLastFailed(void* mon) {
  for (const auto& r : sXgResults) {
    if (r.mon == mon && mon != nullptr) return r.failed;
  }
  return false;
}
void XgSetResult(void* mon, bool failed) {
  XgMoveResult* free = nullptr;
  for (auto& r : sXgResults) {
    if (r.mon == mon) {
      r.failed = failed;
      return;
    }
    if (r.mon == nullptr && free == nullptr) free = &r;
  }
  if (free == nullptr) free = &sXgResults[0];
  free->mon = mon;
  free->failed = failed;
}

uint16_t PowerOverride(uint16_t waza, void* attacker, void* defender);
bool GravityActive();
bool MagnetRiseActive(void* fop);
bool HealBlocked(void* fop);
bool BalloonAirborne(void* holder) {
  return xd::helditems::ActiveFor(holder) == xd::helditems::Kind::AirBalloon &&
         !GravityActive() && fightOutPokemonIsJoutaiDataId(holder, 0x25) == 0;
}

bool CanEvolve(void* pokemon) {
  void* data = pokemon != nullptr ? pokemonDataBiosGetPtr(pokemonBiosGetPokemonDataId(pokemon)) : nullptr;
  for (uint16_t i = 0; data != nullptr && i < 5; ++i) {
    if (pokemonDataBiosGetSinkaKind(data, i) != 0 && pokemonDataBiosGetSinkaPokemonDataId(data, i) != 0) return true;
  }
  return false;
}
bool MiracleEyeActive(void* fop);
bool LuckyChantOn(void* fop);
bool EmbargoActive(void* fop);

bool IsPunch(uint16_t waza) {
  switch (waza) {
  case 4: case 5: case 7: case 8: case 9: case 146: case 183: case 223: case 264: case 309: case 325: case 327:
    return true;
  default:
    break;
  }
  if (waza < 375) return false;
  const auto* row = static_cast<const uint8_t*>(wazaDataBiosGetPtr(waza));
  return row != nullptr && row[0x16] == 0xA4 && (row[0x17] & 1) != 0;
}

bool IsRecoil(uint16_t waza) {
  const uint16_t seq = wazaDB_GetSeqId(waza);
  return seq == 45 || seq == 48 || seq == 198;
}

int32_t Scale(int32_t damage, int32_t num, int32_t den) { return (damage - 2) * num / den + 2; }

int Effect(uint16_t moveType, void* defender, bool scrappy) {
  const uint16_t t1 = fightOutPokemonGetZokuseiDataId(defender, 0), t2 = fightOutPokemonGetZokuseiDataId(defender, 1);
  int mult = 4;
  for (uint16_t t : {t1, static_cast<uint16_t>(t2 != t1 ? t2 : 0xFF)}) {
    if (t == 0xFF || t == 9) continue;
    const uint16_t r = zokuseiGetWazaJoutai(moveType, t);
    if (r == 0x43) {
      if (scrappy && t == 7 && moveType <= 1) continue;
      return 0;
    }
    if (r == 0x41) mult *= 2;
    if (r == 0x42) mult /= 2;
  }
  return mult;
}

}

extern "C" {

uint16_t pokemon_GetSpeAtk(void* pokemon);
static thread_local void* sSpecsHolder = nullptr;
static thread_local void* sHeldDefense = nullptr;
static thread_local bool sHeldPhysicalDefense = false;
static thread_local void* sLightBall = nullptr;
static thread_local void* sSoulDewAtk = nullptr;
static thread_local void* sSoulDewDef = nullptr;
static thread_local void* sNoHalve = nullptr;
uint16_t PortXD_HeldSpeAtk(void* pokemon) {
  const uint16_t split = xd::modbattle::SpeAtkRead(pokemon);
  uint16_t value = split != 0 ? split : pokemon_GetSpeAtk(pokemon);
  if (sSoulDewAtk != nullptr && pokemon == sSoulDewAtk) value = static_cast<uint16_t>(value * 2u / 3u);
  return sSpecsHolder && pokemon == sSpecsHolder ? static_cast<uint16_t>(value * 3u / 2u) : value;
}
bool PortXD_ItemEmbargo(void* holder) { return EmbargoActive(holder); }

void PortXD_CalcHarness(void* attacker, void* defender, void* attackSide);
uint16_t PortXD_Gen4GetSoubi(void* fop);
int32_t fightSeqWazaDamageCalc(void* attacker, void* defender, void* attackSide, uint16_t waza, uint16_t iryoku, int32_t zokusei) {
  PortXD_CalcHarness(attacker, defender, attackSide);
  xd::gen4::StageGuard stages(attacker, defender);
  xd::modbattle::DamageGuard modStages(attacker, defender, waza);
  if (xd::modbattle::Active() && attacker != nullptr && defender != nullptr) {
    if (const uint16_t p = xd::modbattle::PowerOf(waza, iryoku, attacker, defender)) iryoku = p;
  }
  if (XgFixesOn() && attacker != nullptr && defender != nullptr) {
    XgTick();
    const uint16_t base = iryoku != 0 ? iryoku : wazaDB_GetIryoku(waza);
    static int told = 0;
    if (XgIs(waza, kXgStompingTantrum) && XgLastFailed(attacker)) {
      iryoku = static_cast<uint16_t>(base * 2);
      if (told++ < 40) std::fprintf(stderr, "[xg fixes] turn %d: Stomping Tantrum after a failed move: power %u -> %u\n", fightFloor_GetTurnCount(nullptr), base, iryoku);
    } else if (XgIs(waza, kXgKnockOff) && fightOutPokemonGetSoubiItemDataId(defender) != 0) {
      iryoku = static_cast<uint16_t>(base * 3 / 2);
      if (told++ < 40) std::fprintf(stderr, "[xg fixes] turn %d: Knock Off against a held item (%u): power %u -> %u\n", fightFloor_GetTurnCount(nullptr),
                                    fightOutPokemonGetSoubiItemDataId(defender), base, iryoku);
    }
  }
  if (Gen4On() && attacker != nullptr && defender != nullptr && waza == 282 && xd::rulegen::AtLeast(6) && fightOutPokemonGetSoubiItemDataId(defender) != 0) {
    iryoku = static_cast<uint16_t>((iryoku != 0 ? iryoku : wazaDB_GetIryoku(waza)) * 3 / 2);
    static int told = 0;
    if (told++ < 6) std::fprintf(stderr, "[rules] gen %d: Knock Off against a held item: power x1.5 (%u)\n", xd::rulegen::Gen(), static_cast<unsigned>(iryoku));
  }
  if (Gen4On() && attacker != nullptr && defender != nullptr && xd::rulegen::AtLeast(7) && fightOutPokemonGetTokuseiDataId(attacker) == 96) {
    const uint16_t base = iryoku != 0 ? iryoku : wazaDB_GetIryoku(waza);
    if (base > 1) iryoku = static_cast<uint16_t>(base * 12 / 10);
  }
  void* const keepSoulAtk = sSoulDewAtk;
  void* const keepSoulDef = sSoulDewDef;
  sSoulDewAtk = nullptr;
  sSoulDewDef = nullptr;
  if (xd::rulegen::AtLeast(7)) {
    const auto lati = [](void* fop) { const uint16_t id = figthOutPokemonGetPokemonDataId(fop); return PortXD_Gen4GetSoubi(fop) == 0x22 && (id == 0x197 || id == 0x198); };
    if (attacker != nullptr && lati(attacker)) {
      sSoulDewAtk = fightOutPokemonGetPokemonPtr(attacker);
      const uint16_t sdType = zokusei < 0 ? wazaDB_GetZokuseiDataId(waza) : static_cast<uint16_t>(zokusei);
      const uint16_t sdPower = iryoku != 0 ? iryoku : wazaDB_GetIryoku(waza);
      if (sdPower > 1 && (sdType == 14 || sdType == 16)) {
        iryoku = static_cast<uint16_t>(sdPower * 12 / 10);
        static int told = 0;
        if (told++ < 6) std::fprintf(stderr, "[rules] gen %d: Soul Dew: Dragon / Psychic move power %u -> %u, no Sp. Atk / Sp. Def boost\n", xd::rulegen::Gen(), static_cast<unsigned>(sdPower), static_cast<unsigned>(iryoku));
      }
    }
    if (defender != nullptr && attacker != defender && lati(defender)) sSoulDewDef = fightOutPokemonGetPokemonPtr(defender);
  }
  struct SoulDewRestore { void* a; void* d; ~SoulDewRestore() { sSoulDewAtk = a; sSoulDewDef = d; } } soulDewRestore{keepSoulAtk, keepSoulDef};
  void* const keepLightBall = sLightBall;
  sLightBall = nullptr;
  if (Gen4On() && attacker != nullptr && defender != nullptr && fightOutPokemonGetSoubiItemSoubiDataId(attacker) == 0x2D && figthOutPokemonGetPokemonDataId(attacker) == 0x19) {
    const uint16_t lbType = zokusei < 0 ? wazaDB_GetZokuseiDataId(waza) : static_cast<uint16_t>(zokusei);
    const uint16_t lbPower = iryoku != 0 ? iryoku : wazaDB_GetIryoku(waza);
    if (lbPower > 1 && (PortXD_SplitCheckDarkWaza(waza) == 1 ? waza_GetZokuseiKindData(waza) : PortXD_SplitTypeKind(lbType)) == 1)
      sLightBall = fightOutPokemonGetPokemonPtr(attacker);
  }
  struct LightBallRestore { void* keep; ~LightBallRestore() { sLightBall = keep; } } lightBallRestore{keepLightBall};
  if (Gen4On() && attacker != nullptr && defender != nullptr) {
    if (const uint16_t p = PowerOverride(waza, attacker, defender)) iryoku = p;
    if (xd::forms::Loaded()) {
      const uint16_t type = zokusei < 0 ? wazaDB_GetZokuseiDataId(waza) : static_cast<uint16_t>(zokusei);
      const uint16_t power = iryoku != 0 ? iryoku : wazaDB_GetIryoku(waza);
      const uint16_t item = fightOutPokemonGetSoubiItemDataId(attacker);
      if (power > 1 && xd::forms::PlateBoosts(item, type) && fightOutPokemonGetTokuseiDataId(attacker) != 103 && !EmbargoActive(attacker)) {
        iryoku = static_cast<uint16_t>(power * 6 / 5);
        static int told = 0;
        if (told++ < 12) std::fprintf(stderr, "[gen4] Plate %u: move %u (type %u) power %u -> %u\n", item, waza, type, power, iryoku);
      }
    }
  }
  using xd::helditems::Kind;
  const auto item = defender ? xd::helditems::ActiveFor(attacker) : Kind::None;
  const auto defenseItem = attacker && attacker != defender ? xd::helditems::ActiveFor(defender) : Kind::None;
  const uint16_t moveType = item != Kind::None && zokusei < 0 ? wazaDB_GetZokuseiDataId(waza) : static_cast<uint16_t>(zokusei);
  if (item == Kind::MuscleBand || item == Kind::WiseGlasses) {
    const int category = PortXD_SplitCheckDarkWaza(waza) == 1 ? waza_GetZokuseiKindData(waza) : PortXD_SplitTypeKind(moveType);
    const uint16_t power = iryoku != 0 ? iryoku : wazaDB_GetIryoku(waza);
    if (power > 1 && category == (item == Kind::MuscleBand ? 1 : 2)) iryoku = static_cast<uint16_t>(power * 11 / 10);
  }
  void* previous = sSpecsHolder;
  void* previousDefense = sHeldDefense;
  const bool previousPhysicalDefense = sHeldPhysicalDefense;
  void* defenderPokemon = defenseItem == Kind::Eviolite || defenseItem == Kind::AssaultVest ? fightOutPokemonGetPokemonPtr(defender) : nullptr;
  sHeldPhysicalDefense = defenseItem == Kind::Eviolite && CanEvolve(defenderPokemon);
  sHeldDefense = sHeldPhysicalDefense || defenseItem == Kind::AssaultVest ? defenderPokemon : nullptr;
  sSpecsHolder = item == Kind::ChoiceSpecs ? fightOutPokemonGetPokemonPtr(attacker) : nullptr;
  const bool noHalve = Gen4On() && defender != nullptr && xd::rulegen::AtLeast(5) && wazaDB_GetSeqId(waza) == 7;
  void* const previousNoHalve = sNoHalve;
  if (noHalve) sNoHalve = fightOutPokemonGetPokemonPtr(defender);
  int32_t damage = PortXD_RealDamageCalc(attacker, defender, attackSide, waza, iryoku, zokusei);
  sNoHalve = previousNoHalve;
  if (Gen4On() && attacker != nullptr && defender != nullptr && damage > 2 && fightFloor_GetFightSideFightOutPokemonSideMax(nullptr) >= 2) {
    const uint8_t range = wazaDB_GetRangeId(waza);
    if (range == 4 && fightFloorGetValidFightOutPokemonCount(nullptr, 1, defender, 0) >= 2) {
      static int told = 0;
      if (told++ < 8) std::fprintf(stderr, "[rules] gen %d: spread move on two foes: x0.75 in all (the game's own x0.5 then x1.5: %d -> %d)\n", xd::rulegen::Gen(), static_cast<int>(damage), static_cast<int>(Scale(damage, 3, 2)));
      damage = Scale(damage, 3, 2);
    } else if (range == 6) {
      void* foes[8] = {};
      void* mates[8] = {};
      const uint16_t nf = fightFloorGetFightOutPokemonPtrAry(nullptr, 1, 2, attacker, foes);
      const uint16_t nm = fightFloorGetFightOutPokemonPtrAry(nullptr, 1, 1, attacker, mates);
      int targets = nf < 8 ? nf : 8;
      for (uint16_t i = 0; i < nm && i < 8; i++) if (mates[i] != nullptr && mates[i] != attacker) targets++;
      if (targets >= 2) {
        static int told = 0;
        if (told++ < 8) std::fprintf(stderr, "[rules] gen %d: spread move on %d targets: x0.75 (%d -> %d)\n", xd::rulegen::Gen(), targets, static_cast<int>(damage), static_cast<int>(Scale(damage, 3, 4)));
        damage = Scale(damage, 3, 4);
      }
    }
  }
  sSpecsHolder = previous;
  sHeldDefense = previousDefense;
  sHeldPhysicalDefense = previousPhysicalDefense;
  if (item == Kind::LifeOrb && damage > 0) damage = Scale(damage, 13, 10);
  if (Gen4On() && attacker != nullptr && defender != nullptr && damage > 2) {
    const uint16_t power = iryoku != 0 ? iryoku : wazaDB_GetIryoku(waza);
    const uint16_t type = zokusei < 0 ? wazaDB_GetZokuseiDataId(waza) : static_cast<uint16_t>(zokusei);
    if (waza == 263 && xd::rulegen::AtLeast(6) && fightOutPokemonIsJoutaiDataId(attacker, 6) == 1 && fightOutPokemonGetTokuseiDataId(attacker) != 0x3E)
      damage = Scale(damage, 2, 1);
    (void)power; (void)type;
  }
  if (item == Kind::ExpertBelt && damage > 2 &&
      Effect(moveType, defender, fightOutPokemonGetTokuseiDataId(attacker) == kScrappy) >= 8) {
    damage = damage * 6 / 5;
  }
  if (xd::modbattle::Active() && attacker != nullptr && defender != nullptr && damage > 2) {
    const uint16_t modType = zokusei < 0 ? wazaDB_GetZokuseiDataId(waza) : static_cast<uint16_t>(zokusei);
    damage = xd::modbattle::Damage(attacker, defender, waza, modType, damage);
  }
  if (!Gen4On() || attacker == nullptr || defender == nullptr || damage <= 2) {
    return damage;
  }
  damage = xd::rulegen::DamageRules(attacker, defender, waza, zokusei < 0 ? wazaDB_GetZokuseiDataId(waza) : static_cast<uint16_t>(zokusei), damage);
  const uint16_t atk = fightOutPokemonGetTokuseiDataId(attacker);
  uint16_t def = fightOutPokemonGetTokuseiDataId(defender);
  if (atk == 104 || atk == 163 || atk == 164) def = 0;
  if (!xd::gen4::IsAddedAbility(atk) && !xd::gen4::IsAddedAbility(def)) {
    return damage;
  }
  const uint16_t power = iryoku != 0 ? iryoku : wazaDB_GetIryoku(waza);
  const uint16_t type = zokusei < 0 ? wazaDB_GetZokuseiDataId(waza) : static_cast<uint16_t>(zokusei);
  switch (atk) {
  case kTechnician:
    if (power != 0 && power <= 60) damage = Scale(damage, 3, 2);
    break;
  case kIronFist:
    if (IsPunch(waza)) damage = Scale(damage, 6, 5);
    break;
  case kReckless:
    if (IsRecoil(waza)) damage = Scale(damage, 6, 5);
    break;
  case kAdaptability:
    if (type == fightOutPokemonGetZokuseiDataId(attacker, 0) || type == fightOutPokemonGetZokuseiDataId(attacker, 1)) {
      damage = Scale(damage, 4, 3);
    }
    break;
  case kSniper:
    if (fightWaza_GetCritical(fightOutPokemon_GetFightWazaPtr(attacker)) == 2) damage = Scale(damage, 3, 2);
    break;
  case kTintedLens:
    if (const int e = Effect(type, defender, false); e > 0 && e < 4) damage = Scale(damage, 2, 1);
    break;
  case kSolarPower:
    if (fightFloorGetNowTenkouDataId(nullptr, 1) == 1) {
      PortXD_SplitCheckDarkWaza(waza);
      if (PortXD_SplitTypeKind(type) == 2) damage = Scale(damage, 3, 2);
    }
    break;
  default:
    break;
  }
  damage = xd::gen4::AbilityDamage(attacker, defender, waza, type, damage);
  if (def == kHeatproof && type == 10) damage = Scale(damage, 1, 2);
  if (def == kDrySkin && type == 10) damage = Scale(damage, 5, 4);
  if (def == kFilter || def == kSolidRock) {
    if (Effect(type, defender, atk == kScrappy) >= 8) damage = Scale(damage, 3, 4);
  }
  return damage;
}

int32_t PortXD_AiDamageCalc(void* attacker, void* defender, void* attackSide, uint16_t waza, uint16_t iryoku, int32_t zokusei) {
  return xd::modbattle::AiParentalBond(attacker, waza, fightSeqWazaDamageCalc(attacker, defender, attackSide, waza, iryoku, zokusei));
}
int32_t fightSeqGetNromalWazaDamage(void* floor, uint16_t waza, void* attack, void* defense, uint8_t critical, uint8_t loss, void* before, void* after);
int32_t PortXD_AiNormalDamage(void* floor, uint16_t waza, void* attack, void* defense, uint8_t critical, uint8_t loss, void* before, void* after) {
  return xd::modbattle::AiParentalBond(attack, waza, fightSeqGetNromalWazaDamage(floor, waza, attack, defense, critical, loss, before, after));
}
int32_t fightSeqWazaDamageCalcHikaePokemon(void* attacker, void* defender, void* attackSide, uint16_t waza, uint16_t iryoku, int32_t zokusei);
int32_t PortXD_AiDamageCalcHikae(void* attacker, void* defender, void* attackSide, uint16_t waza, uint16_t iryoku, int32_t zokusei) {
  return xd::modbattle::AiParentalBond(attacker, waza, fightSeqWazaDamageCalcHikaePokemon(attacker, defender, attackSide, waza, iryoku, zokusei));
}

uint16_t PortXD_Gen4TypeJoutai(uint16_t wazaType, uint16_t defenderType) {
  uint16_t r = zokuseiGetWazaJoutai(wazaType, defenderType);
  if (xd::modbattle::Active()) r = xd::modbattle::StrongWindAnswer(defenderType, xd::modbattle::MoveTypeAnswer(wazaType, defenderType, r));
  if (wazaType == 4 && xd::helditems::Loaded() && BalloonAirborne(fightTargetGetPtrAsNowFightType(0x12, 0)) &&
      xd::modbattle::MoveTypeAnswer(4, 2, 0x43) == 0x43) return 0x43;
  if (xd::xg::On()) {
    static const bool all = std::getenv("XD_XG_FIX_LOG") != nullptr;
    static int logged = 0;
    const bool roosting = sXgRoostMon != nullptr && XgFixesOn() && fightTargetGetPtrAsNowFightType(0x12, 0) == sXgRoostMon;
    if ((roosting || all) && logged++ < 400)
      std::fprintf(stderr, "[xg fixes] turn %d: a type %u move against type %u%s: answer 0x%X\n", fightFloor_GetTurnCount(nullptr), wazaType,
                   defenderType, roosting ? " (the Roosting Pokemon)" : "", r);
  }
  if (Gen4On() && (wazaType == 4 || wazaType == 17)) {
    void* defender = fightTargetGetPtrAsNowFightType(0x12, 0);
    if (defender != nullptr) {
      if (wazaType == 4) {
        if (defenderType == 2 && r == 0x43 && GravityActive()) return 0;
        if (MagnetRiseActive(defender)) return 0x43;
      } else if (defenderType == 14 && r == 0x43 && MiracleEyeActive(defender)) {
        return 0;
      }
    }
  }
  if (r == 0x43 && defenderType == 7 && wazaType <= 1 && Gen4On()) {
    void* attacker = fightTargetGetPtrAsNowFightType(0x11, 0);
    if (attacker != nullptr && fightOutPokemonGetTokuseiDataId(attacker) == kScrappy) {
      return 0;
    }
  }
  return r;
}

uint8_t PortXD_XgAddKoukaAvg(uint16_t waza) {
  const uint8_t chance = xd::modbattle::RainbowChance(wazaDB_GetAddFightKoukaAvg(waza));
  if (chance == 0 && XgFixesOn() && XgIs(waza, kXgIceFang)) {
    const int p = XgExtraPercent();
    static int told = 0;
    if (told++ < 20) std::fprintf(stderr, "[xg fixes] turn %d: Ice Fang: freeze chance 0 -> %d\n", fightFloor_GetTurnCount(nullptr), p > 99 ? 99 : p);
    return static_cast<uint8_t>(p > 99 ? 99 : p < 0 ? 0 : p);
  }
  return chance;
}

uint8_t PortXD_Gen4GetAvg(uint16_t waza) {
  uint8_t avg = wazaDB_GetAvg(waza);
  avg = xd::modbattle::Accuracy(waza, avg);
  if (XgFixesOn() && (XgIs(waza, kXgHurricane) || XgIs(waza, kXgThunder)) && avg > 50 && fightFloorGetNowTenkouDataId(nullptr, 1) == 1) {
    static int told = 0;
    if (told++ < 20) std::fprintf(stderr, "[xg fixes] turn %d: %s in sun: accuracy %u -> 50\n", fightFloor_GetTurnCount(nullptr),
                                  waza == kXgThunder ? "Thunder" : "Hurricane", avg);
    return 50;
  }
  if (Gen4On()) {
    if (GravityActive() && avg != 0 && avg < 100) avg = static_cast<uint8_t>(avg * 5 / 3 > 100 ? 100 : avg * 5 / 3);
    void* attacker = fightTargetGetPtrAsNowFightType(0x11, 0);
    void* defender = fightTargetGetPtrAsNowFightType(0x12, 0);
    if (waza == 92 && attacker != nullptr && xd::rulegen::AtLeast(6) && fightOutPokemonIsZokuseiDataId(attacker, 3) == 1 && avg != 0) {
      static int told = 0;
      if (told++ < 6) std::fprintf(stderr, "[rules] gen %d: Toxic from a Poison Pokemon cannot miss\n", xd::rulegen::Gen());
      return 255;
    }
    if ((attacker != nullptr && fightOutPokemonGetTokuseiDataId(attacker) == kNoGuard) ||
        (defender != nullptr && fightOutPokemonGetTokuseiDataId(defender) == kNoGuard)) {
      return 255;
    }
    if (defender != nullptr && avg != 0 && avg < 255 && fightOutPokemonGetTokuseiDataId(defender) == kSnowCloak &&
        fightFloorGetNowTenkouDataId(nullptr, 1) == 4 && (attacker == nullptr || (fightOutPokemonGetTokuseiDataId(attacker) != 104 && fightOutPokemonGetTokuseiDataId(attacker) != 163 && fightOutPokemonGetTokuseiDataId(attacker) != 164))) {
      std::fprintf(stderr, "[gen4] ability: Snow Cloak in hail: accuracy %d -> %d\n", avg, avg * 4 / 5);
      return static_cast<uint8_t>(avg * 4 / 5);
    }
    return xd::gen4::AbilityAccuracy(attacker, defender, avg);
  }
  return avg;
}

uint16_t PortXD_HeldHitChance(void* attacker, void* defender, uint16_t hit) {
  using xd::helditems::Kind;
  const auto item = xd::helditems::ActiveFor(attacker);
  if (item == Kind::WideLens) return static_cast<uint16_t>(hit * 11 / 10);
  if (item == Kind::ZoomLens && defender != nullptr && attacker != defender && fightOutPokemon_GetFightActionFlag(defender) != 0)
    return static_cast<uint16_t>(hit * 6 / 5);
  return hit;
}

uint8_t PortXD_HeldSpikesType(void* holder, uint32_t type) {
  return BalloonAirborne(holder) ? 1 : fightOutPokemonIsZokuseiDataId(holder, static_cast<uint16_t>(type));
}

bool PortXD_BalloonAirborne(void* holder) { return BalloonAirborne(holder); }
bool PortXD_HeldHealBlocked(void* holder) { return HealBlocked(holder); }

}

namespace {

constexpr uint32_t kScriptBase = 0x8F000000u;
constexpr uint32_t kWazaEnd = 0x8041410Fu;
constexpr uint32_t kWazaEffectTbl = 0x80417EDFu;
constexpr int kUTurnSlot = 12, kCloseCombatSlot = 14, kStealthRockSlot = 15, kTrickRoomSlot = 21, kHammerArmSlot = 22,
              kRoostSlot = 55, kTailwindSlot = 56, kRecoverSlot = 32, kSuperpowerSlot = 182;
constexpr uint32_t kTrickOffset = 0, kUTurnOffset = 0x40, kCloseOffset = 0x120, kHammerOffset = 0x1C0, kRockOffset = 0x1E0,
                   kTailwindOffset = 0x200, kRockHitOffset = 0x220;
constexpr uint32_t kSelfOffset = 0x300, kFoeOffset = 0x330, kSeedFlareOffset = 0x360, kChargeBeamOffset = 0x380,
                   kSuckerOffset = 0x3A0, kAquaHealOffset = 0x3E0;
constexpr int kSelfSlot = 61, kFoeSlot = 63, kSeedFlareSlot = 64, kChargeBeamSlot = 74, kSuckerSlot = 96;
constexpr uint32_t kHitExtraOffset = 0x440, kCopyOffset = 0x4E0, kWishOffset = 0x500, kWishHealOffset = 0x540, kLunarHealOffset = 0x570,
                   kBerryHealOffset = 0x5A0;
constexpr uint32_t kChargePlusOffset = 0x5D0;
constexpr int kCrunchSeq = 72, kIronTailSeq = 69, kChargeSeq = 174;
constexpr uint16_t kCrunchMove = 242, kChargeMove = 268, kDestinyBond = 194;
constexpr int kHitExtraSlot = 110, kCopySlot = 131, kWishSlot = 141;
constexpr uint8_t kPortOp = 0x53, kPortMark = 0xF0;
constexpr uint32_t kBank = 0x7D0u << 20;
constexpr uint32_t kFailed = 0x80415C93u;
constexpr uint32_t kFailedWithMessage = 0x80415C91u;
enum : uint8_t { kCmdCheck = 1, kCmdApply = 2, kCmdSucker = 3, kCmdTrickRoom = 4, kCmdRockSet = 5, kCmdTailwind = 6, kCmdRockMsg = 7,
                 kCmdHitExtra = 8, kCmdCopy = 9, kCmdHitSetup = 10 };

struct MoveText {
  uint32_t id;
  const char* text;
};
constexpr uint32_t kMsgGravityOn = 0xA000, kMsgGravityOff = 0xA001, kMsgMagnetOn = 0xA002, kMsgMagnetOff = 0xA003, kMsgAquaOn = 0xA004,
                   kMsgAquaHeal = 0xA005, kMsgToxicSet = 0xA006, kMsgToxicAbsorb = 0xA008, kMsgLuckyOn = 0xA009,
                   kMsgLuckyOff = 0xA00B, kMsgEyeOn = 0xA00D, kMsgGastro = 0xA00E, kMsgWorry = 0xA00F, kMsgEmbargoOn = 0xA010,
                   kMsgEmbargoOff = 0xA011, kMsgHealBlockOn = 0xA012, kMsgHealBlockOff = 0xA013, kMsgPowerSwap = 0xA014,
                   kMsgGuardSwap = 0xA015, kMsgHeartSwap = 0xA016, kMsgPsychoShift = 0xA017, kMsgRockSet = 0xA018,
                   kMsgRockHit = 0xA01A, kMsgTrickOn = 0xA01B, kMsgTrickOff = 0xA01C, kMsgTailwindOn = 0xA01D,
                   kMsgTailwindOff = 0xA01F, kMsgHealBlocked = 0xA021, kMsgWishCame = 0xA022, kMsgLunarCame = 0xA023,
                   kMsgBerryAte = 0xA024, kMsgBerryHeal = 0xA025, kMsgPowerTrick = 0xA026, kMsgGravityNo = 0xA027,
                   kMsgAssaultVest = 0xA028;
constexpr MoveText kMoveTexts[] = {
    {kMsgAssaultVest, "The Assault Vest prevents status moves!"},
    {kMsgGravityOn, "Gravity intensified!"},
    {kMsgGravityOff, "Gravity returned to normal!"},
    {kMsgMagnetOn, "{10} levitated with electromagnetism!"},
    {kMsgMagnetOff, "{10}'s electromagnetism wore off!"},
    {kMsgAquaOn, "{10} wrapped itself in a veil of water!"},
    {kMsgAquaHeal, "A veil of water restored {10}'s HP!"},
    {kMsgToxicSet, "Poison spikes were scattered around your team!"},
    {kMsgToxicSet + 1, "Poison spikes were scattered around the foe's team!"},
    {kMsgToxicAbsorb, "{10} absorbed the poison spikes!"},
    {kMsgLuckyOn, "Your team is shielded from critical hits!"},
    {kMsgLuckyOn + 1, "The foe's team is shielded from critical hits!"},
    {kMsgLuckyOff, "Your team's Lucky Chant wore off!"},
    {kMsgLuckyOff + 1, "The foe's team's Lucky Chant wore off!"},
    {kMsgEyeOn, "{10} was identified!"},
    {kMsgGastro, "{10}'s ability was suppressed!"},
    {kMsgWorry, "{10} acquired Insomnia!"},
    {kMsgEmbargoOn, "{10} can't use items anymore!"},
    {kMsgEmbargoOff, "{10} can use items again!"},
    {kMsgHealBlockOn, "{10} was prevented from healing!"},
    {kMsgHealBlockOff, "{10}'s Heal Block wore off!"},
    {kMsgPowerSwap, "{10} swapped Attack and Sp. Atk boosts!"},
    {kMsgGuardSwap, "{10} swapped Defense and Sp. Def boosts!"},
    {kMsgHeartSwap, "{10} swapped stat changes with its foe!"},
    {kMsgPsychoShift, "{10} moved its status problem to the foe!"},
    {kMsgRockSet, "Pointed stones float around your team!"},
    {kMsgRockSet + 1, "Pointed stones float around the foe's team!"},
    {kMsgRockHit, "Pointed stones dug into {10}!"},
    {kMsgTrickOn, "{10} twisted the dimensions!"},
    {kMsgTrickOff, "The twisted dimensions returned to normal!"},
    {kMsgTailwindOn, "The tailwind blew from behind your team!"},
    {kMsgTailwindOn + 1, "The tailwind blew from behind the foe's team!"},
    {kMsgTailwindOff, "Your team's tailwind petered out!"},
    {kMsgTailwindOff + 1, "The foe's team's tailwind petered out!"},
    {kMsgHealBlocked, "{10} was prevented from healing!"},
    {kMsgWishCame, "The healing wish came true for {10}!"},
    {kMsgLunarCame, "{10} became cloaked in mystical moonlight!"},
    {kMsgBerryAte, "{10} ate the foe's berry!"},
    {kMsgBerryHeal, "{10} ate the foe's berry and was healed!"},
    {kMsgPowerTrick, "{10} switched its Attack and Defense!"},
    {kMsgGravityNo, "{10} can't use that move in this gravity!"},
};
constexpr uint32_t kPlainHit = 0x80414090u;
constexpr uint32_t kBatonPass = 0x80415722u;
constexpr uint32_t kMakibishi[3] = {0x80416FFCu, 0x8041702Fu, 0x80417062u};
constexpr uint32_t kMakibishiSize = 0x33, kMakibishiMessage = 0x80417095u;
constexpr uint32_t kServerWork3 = 0x804E85C3u;
constexpr uint8_t kSelf = 0x40, kAlways = 0x80;
constexpr uint8_t kSeedFlareEffect = 0x2D + 5;
uint8_t sScripts[0x640];
bool sInstalled = false;

struct SideState {
  void* side = nullptr;
  bool rocks = false;
  int tailwindTurn = -1;
  int toxicLayers = 0;
  int luckyTurn = -1;
  int wish = 0;
};
SideState sSides[8];
struct MonState {
  void* mon = nullptr;
  int magnetTurn = -1;
  bool aquaRing = false;
  bool miracleEye = false;
  int embargoTurn = -1;
  int healBlockTurn = -1;
  int movedTurn = -1;
  bool powerTrick = false;
  uint8_t usedMask = 0;
  int meFirstTurn = -1;
  uint16_t lastMove = 0;
};
uint16_t sLastMove = 0;
MonState sMons[8];
int sGravityTurn = -1;
int sTrickSetTurn = -1, sLastTurn = -1;
void* sRoostMon = nullptr;
int sRoostTurn = -1;
void* sRockVictim = nullptr;

const MonState* FindMon(void* mon) {
  for (auto& m : sMons) if (m.mon == mon && mon != nullptr) return &m;
  return nullptr;
}

MonState& MonOf(void* mon) {
  for (auto& m : sMons) if (m.mon == mon) return m;
  for (auto& m : sMons) if (m.mon == nullptr) { m.mon = mon; return m; }
  sMons[0] = MonState();
  sMons[0].mon = mon;
  return sMons[0];
}

SideState& SideOf(void* side) {
  for (auto& s : sSides) if (s.side == side) return s;
  for (auto& s : sSides) if (s.side == nullptr) { s.side = side; return s; }
  sSides[0] = SideState();
  sSides[0].side = side;
  return sSides[0];
}

uint32_t Narrow(const void* p) { return PortWin_Off(p); }
void* SideOfPokemon(void* fop) { return fightTargetGetPtrAsNowFightType(2, Narrow(fop)); }

void PutBe32(uint8_t* p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
uint32_t GetBe32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }

int Relocate(uint8_t* p, size_t n, uint32_t from, uint32_t to) {
  int count = 0;
  for (size_t i = 0; i + 4 <= n; i++) {
    if (GetBe32(p + i) == from) {
      PutBe32(p + i, to);
      count++;
      i += 3;
    }
  }
  return count;
}

bool CopyPlainHit(uint8_t* out, uint32_t base) {
  const auto* hit = static_cast<const uint8_t*>(PortXD_GameAddress(kPlainHit));
  if (hit == nullptr || hit[0] != 0xFA || GetBe32(hit + 0x7F) != 0x2F804EB9u) return false;
  std::memcpy(out, hit, 0x7F);
  return Relocate(out, 0x7F, 0x804140DEu, base + 0x4E) == 2;
}

size_t BuildUTurn(uint8_t* out, size_t cap, uint32_t base) {
  const auto* baton = static_cast<const uint8_t*>(PortXD_GameAddress(kBatonPass));
  if (baton == nullptr || cap < 0x7F + 7 + 0x26 + 5) return 0;
  if (baton[0] != 0x50 || baton[7] != 0x0A || baton[8] != 0x0B || baton[0x2E] != 0x53 || !CopyPlainHit(out, base)) return 0;
  size_t n = 0x7F;
  std::memcpy(out + n, baton, 7);
  n += 7;
  std::memcpy(out + n, baton + 10, 0x30 - 10);
  n += 0x30 - 10;
  if (Relocate(out + 0x7F, n - 0x7F, 0x80415C93u, kWazaEnd) < 2) return 0;
  out[n++] = 0x29;
  PutBe32(out + n, kWazaEnd);
  return n + 4;
}

size_t BuildCloseCombat(uint8_t* out, size_t cap, uint32_t base) {
  if (cap < 6 + 0x7F + 6 + 1 + 5 || !CopyPlainHit(out + 6, base + 6)) return 0;
  const uint8_t set[6] = {0x2F, 0x80, 0x4E, 0x85, 0xC3, uint8_t(kAlways | kSelf | 0x17)};
  std::memcpy(out, set, 6);
  size_t n = 6 + 0x7F;
  const uint8_t set2[6] = {0x2F, 0x80, 0x4E, 0x85, 0xC3, uint8_t(kSelf | 0x1A)};
  std::memcpy(out + n, set2, 6);
  n += 6;
  out[n++] = 0x17;
  out[n++] = 0x29;
  PutBe32(out + n, kWazaEnd);
  return n + 4;
}

size_t BuildHammerArm(uint8_t* out, size_t cap) {
  const auto* table = static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * kSuperpowerSlot));
  const auto* super = static_cast<const uint8_t*>(PortXD_GameAddress(GetBe32(table)));
  if (super == nullptr || cap < 11 || super[0] != 0x2F) return 0;
  if (super[0] != 0x2F || GetBe32(super + 1) != kServerWork3 || super[5] != 0xE5 || super[6] != 0x29 || GetBe32(super + 7) != kPlainHit) {
    return 0;
  }
  std::memcpy(out, super, 11);
  out[5] = kAlways | kSelf | 0x18;
  return 11;
}

size_t BuildPlainStatus(uint8_t* out, uint8_t portId = 0) {
  uint8_t* o = out;
  for (uint8_t b : {0x00, 0x02, 0x04, 0x0A, 0x0B, 0xFF}) *o++ = b;
  if (portId != 0) {
    for (uint8_t b : {kPortOp, kPortMark, portId, uint8_t(0), uint8_t(0)}) *o++ = b;
  }
  *o++ = 0x29;
  PutBe32(o, kWazaEnd);
  return static_cast<size_t>(o + 4 - out);
}

void PutPort(uint8_t*& o, uint8_t id) {
  for (uint8_t b : {kPortOp, kPortMark, id, uint8_t(0), uint8_t(0)}) *o++ = b;
}

size_t BuildStatusMove(uint8_t* out, bool foe) {
  uint8_t* o = out;
  *o++ = 0x00;
  if (foe) {
    *o++ = 0x01;
    PutBe32(o, 0x8041412Du);
    o += 4;
    *o++ = 0;
    *o++ = 0;
  }
  *o++ = 0x02;
  *o++ = 0x04;
  PutPort(o, kCmdCheck);
  for (uint8_t b : {0x0A, 0x0B, 0xFF}) *o++ = b;
  PutPort(o, kCmdApply);
  *o++ = 0x29;
  PutBe32(o, kWazaEnd);
  return static_cast<size_t>(o + 4 - out);
}

size_t BuildHitWithEffect(uint8_t* out, uint8_t code) {
  const uint8_t s[] = {0x2F, 0x80, 0x4E, 0x85, 0xC3, code, 0x29, 0, 0, 0, 0};
  std::memcpy(out, s, sizeof s);
  PutBe32(out + 7, kPlainHit);
  return sizeof s;
}

size_t BuildSuckerPunch(uint8_t* out) {
  uint8_t* o = out;
  *o++ = 0x00;
  PutPort(o, kCmdSucker);
  *o++ = 0x29;
  PutBe32(o, kPlainHit);
  return static_cast<size_t>(o + 4 - out);
}

size_t BuildChargePlus(uint8_t* out) {
  const auto* table = static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * kChargeSeq));
  const auto* src = static_cast<const uint8_t*>(PortXD_GameAddress(GetBe32(table)));
  if (src == nullptr || src[0] != 0x00 || src[1] != 0x02 || src[2] != 0x04 || src[17] != 0x29 || GetBe32(src + 18) != kWazaEnd) return 0;
  std::memcpy(out, src, 17);
  size_t n = 17;
  const uint8_t set[6] = {0x2F, 0x80, 0x4E, 0x85, 0xC3, uint8_t(kSelf | 0x13)};
  std::memcpy(out + n, set, 6);
  n += 6;
  out[n++] = 0x17;
  out[n++] = 0x29;
  PutBe32(out + n, kWazaEnd);
  return n + 4;
}

size_t BuildHealScript(uint8_t* out, uint32_t msg) {
  const auto* src = static_cast<const uint8_t*>(PortXD_GameAddress(0x80417E41u));
  if (src == nullptr || src[0] != 0x46 || src[0x13] != 0x11 || src[0x14] != 0x11 || src[0x20] != 0x3D) return 0;
  std::memcpy(out, src, 0x21);
  PutBe32(out + 0x15, kBank | msg);
  return 0x21;
}
size_t BuildAquaHeal(uint8_t* out) { return BuildHealScript(out, kMsgAquaHeal); }

size_t BuildHitExtra(uint8_t* out, uint32_t base) {
  uint8_t* o = out;
  PutPort(o, kCmdHitSetup);
  if (!CopyPlainHit(o, base + 5)) return 0;
  o += 0x7F;
  PutPort(o, kCmdHitExtra);
  *o++ = 0x29;
  PutBe32(o, kWazaEnd);
  return static_cast<size_t>(o + 4 - out);
}

size_t BuildCopy(uint8_t* out) {
  uint8_t* o = out;
  *o++ = 0x00;
  *o++ = 0x02;
  *o++ = 0x04;
  PutPort(o, kCmdCopy);
  *o++ = 0x29;
  PutBe32(o, kFailed);
  return static_cast<size_t>(o + 4 - out);
}

size_t BuildWish(uint8_t* out) {
  const auto* baton = static_cast<const uint8_t*>(PortXD_GameAddress(kBatonPass));
  if (baton == nullptr || baton[0] != 0x50) return 0;
  uint8_t* o = out;
  *o++ = 0x00;
  *o++ = 0x02;
  *o++ = 0x04;
  std::memcpy(o, baton, 7);
  o += 7;
  *o++ = 0x7B;
  for (uint8_t b : {0x0A, 0x0B, 0x04}) *o++ = b;
  PutPort(o, kCmdApply);
  *o++ = 0x1A;
  *o++ = 0x11;
  PutBe32(o, 0);
  o += 4;
  *o++ = 0x00;
  *o++ = 0x29;
  PutBe32(o, kWazaEnd);
  return static_cast<size_t>(o + 4 - out);
}

bool BuildRockHit(uint8_t* out, int which, uint32_t base) {
  const auto* src = static_cast<const uint8_t*>(PortXD_GameAddress(kMakibishi[which]));
  if (src == nullptr || src[0] != 0x36) return false;
  std::memcpy(out, src, kMakibishiSize);
  for (uint32_t i = 0; i + 4 < kMakibishiSize; i++) {
    const uint32_t v = GetBe32(out + i + 1);
    if (out[i] == 0x42 && v == kMakibishiMessage) {
      out[i] = kPortOp;
      out[i + 1] = kPortMark;
      out[i + 2] = kCmdRockMsg;
      out[i + 3] = 0;
      out[i + 4] = 0;
      i += 4;
    }
  }
  for (uint32_t i = 0; i + 4 <= kMakibishiSize; i++) {
    const uint32_t v = GetBe32(out + i);
    if (v >= kMakibishi[which] && v < kMakibishi[which] + kMakibishiSize) {
      PutBe32(out + i, v - kMakibishi[which] + base);
      i += 3;
    }
  }
  return true;
}

void SetSlot(int slot, uint32_t script) { PutBe32(static_cast<uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * slot)), script); }

void EnsureInstalled() {
  if (sInstalled) return;
  sInstalled = true;
  const size_t trick = BuildPlainStatus(sScripts + kTrickOffset, kCmdTrickRoom);
  const size_t uturn = BuildUTurn(sScripts + kUTurnOffset, kCloseOffset - kUTurnOffset, kScriptBase + kUTurnOffset);
  const size_t close = BuildCloseCombat(sScripts + kCloseOffset, kHammerOffset - kCloseOffset, kScriptBase + kCloseOffset);
  const size_t hammer = BuildHammerArm(sScripts + kHammerOffset, kRockOffset - kHammerOffset);
  BuildPlainStatus(sScripts + kRockOffset, kCmdRockSet);
  BuildPlainStatus(sScripts + kTailwindOffset, kCmdTailwind);
  BuildStatusMove(sScripts + kSelfOffset, false);
  BuildStatusMove(sScripts + kFoeOffset, true);
  BuildHitWithEffect(sScripts + kSeedFlareOffset, kSeedFlareEffect);
  BuildHitWithEffect(sScripts + kChargeBeamOffset, kSelf | 0x12);
  BuildSuckerPunch(sScripts + kSuckerOffset);
  BuildChargePlus(sScripts + kChargePlusOffset);
  const size_t aqua = BuildAquaHeal(sScripts + kAquaHealOffset);
  const size_t hitExtra = BuildHitExtra(sScripts + kHitExtraOffset, kScriptBase + kHitExtraOffset);
  BuildCopy(sScripts + kCopyOffset);
  const size_t wish = BuildWish(sScripts + kWishOffset);
  BuildHealScript(sScripts + kWishHealOffset, kMsgWishCame);
  BuildHealScript(sScripts + kLunarHealOffset, kMsgLunarCame);
  BuildHealScript(sScripts + kBerryHealOffset, kMsgBerryHeal);
  bool rocks = true;
  for (int i = 0; i < 3; i++) rocks = BuildRockHit(sScripts + kRockHitOffset + 0x40 * i, i, kScriptBase + kRockHitOffset + 0x40 * i) && rocks;
  PortXD_AddScriptBlock(kScriptBase, sScripts, sizeof sScripts);
  (void)trick;
  SetSlot(kTrickRoomSlot, kScriptBase + kTrickOffset);
  if (uturn != 0) SetSlot(kUTurnSlot, kScriptBase + kUTurnOffset);
  if (close != 0) SetSlot(kCloseCombatSlot, kScriptBase + kCloseOffset);
  if (hammer != 0) SetSlot(kHammerArmSlot, kScriptBase + kHammerOffset);
  if (rocks) SetSlot(kStealthRockSlot, kScriptBase + kRockOffset);
  SetSlot(kTailwindSlot, kScriptBase + kTailwindOffset);
  SetSlot(kSelfSlot, kScriptBase + kSelfOffset);
  SetSlot(kFoeSlot, kScriptBase + kFoeOffset);
  SetSlot(kSeedFlareSlot, kScriptBase + kSeedFlareOffset);
  SetSlot(kChargeBeamSlot, kScriptBase + kChargeBeamOffset);
  SetSlot(kSuckerSlot, kScriptBase + kSuckerOffset);
  if (hitExtra != 0) SetSlot(kHitExtraSlot, kScriptBase + kHitExtraOffset);
  SetSlot(kCopySlot, kScriptBase + kCopyOffset);
  if (wish != 0) SetSlot(kWishSlot, kScriptBase + kWishOffset);
  std::fprintf(stderr, "[gen4] round 4 scripts installed: hit with extra (place %d: %s), copy a move (%d), Healing Wish (%d: %s)\n",
               kHitExtraSlot, hitExtra ? "built" : "NOT built", kCopySlot, kWishSlot, wish ? "built" : "NOT built");
  std::fprintf(stderr, "[gen4] Seed Flare side effect code 0x%02X (Sp. Def -2)\n", kSeedFlareEffect);
  std::fprintf(stderr, "[gen4] round 3 scripts installed: self/field status (place %d), foe status (%d), Seed Flare (%d), Charge Beam (%d), Sucker Punch (%d), Aqua Ring heal (%s)\n",
               kSelfSlot, kFoeSlot, kSeedFlareSlot, kChargeBeamSlot, kSuckerSlot, aqua ? "built" : "NOT built");
  SetSlot(kRoostSlot, GetBe32(static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * kRecoverSlot))));
  std::fprintf(stderr,
               "[gen4] effect scripts installed: Trick Room (place 21), U-turn (12: %s), Close Combat (14: %s), Hammer Arm (22: %s), "
               "Stealth Rock (15: %s), Tailwind (56), Roost (55)\n",
               uturn ? "built" : "NOT built", close ? "built" : "NOT built", hammer ? "built" : "NOT built",
               rocks ? "built" : "NOT built");
}

void Tick() {
  const int turn = fightFloor_GetTurnCount(nullptr);
  if (turn < sLastTurn) {
    std::fprintf(stderr, "[gen4] new battle (turn %d after %d): Trick Room, Tailwind, Stealth Rock and Roost forgotten\n", turn, sLastTurn);
    sTrickSetTurn = -1;
    sGravityTurn = -1;
    sLastMove = 0;
    for (auto& m : sMons) m = MonState();
    for (auto& s : sSides) s = SideState();
    sRoostMon = nullptr;
    sRoostTurn = -1;
  }
  sLastTurn = turn;
}

bool TrickRoomActive() {
  Tick();
  return sTrickSetTurn >= 0 && sLastTurn > sTrickSetTurn && sLastTurn <= sTrickSetTurn + 4;
}

bool TailwindActive(void* fop) {
  const SideState& s = SideOf(SideOfPokemon(fop));
  return s.tailwindTurn >= 0 && sLastTurn > s.tailwindTurn && sLastTurn <= s.tailwindTurn + TailwindSpan();
}

uint32_t RockDamage(void* p) {
  const int e = Effect(5, p, false);
  uint32_t d = static_cast<uint32_t>(fightOutPokemonMaxHpWaruValue(p, 8)) * static_cast<uint32_t>(e) / 4;
  return d == 0 ? 1 : d;
}

bool RocksHit(void* p, uint8_t sideCode) {
  void* side = SideOfPokemon(p);
  const uint32_t damage = RockDamage(p);
  fightSide_SetMakibisiCheckFlag(side, 1);
  ServerStatusFlag &= ~0x40u;
  void* waza = fightOutPokemon_GetFightWazaPtr(fightTargetGetPtrAsNowFightType(0x11, 0));
  uint8_t saved[0xAC];
  fightWazaBiosCopy(saved, waza);
  fightWaza_SetDamage(waza, static_cast<int32_t>(damage));
  fightWazaInitJoutai(waza);
  fightFloor_SetAppointPokemonPtr(nullptr, p);
  const int which = sideCode == 0x12 ? 1 : (sideCode == 0x11 || sideCode == 0x14) ? 0 : 2;
  std::fprintf(stderr, "[gen4] Stealth Rock hits a Pokemon coming in: %u damage (x%d/4 of 1/8)\n", damage, Effect(5, p, false));
  sRockVictim = p;
  fightSeq_CallWazaSeq(PortXD_GameAddress(kScriptBase + kRockHitOffset + 0x40 * which));
  fightWazaBiosCopy(waza, saved);
  if (!fightSide_GetMakibisiCheckFlag(side)) {
    fightSeq_NextWazaSeq(2);
    return true;
  }
  fightSide_SetMakibisiCheckFlag(side, 0);
  return false;
}

constexpr uint16_t kGravity = 376, kMiracleEye = 377, kAcupressure = 387, kEmbargo = 393, kPsychoShift = 395, kHealBlock = 397,
                   kGastroAcid = 400, kLuckyChant = 401, kPowerSwap = 404, kGuardSwap = 405, kWorrySeed = 408, kToxicSpikes = 410,
                   kHeartSwap = 411, kAquaRing = 412, kMagnetRise = 413, kDefog = 452, kCaptivate = 465;
constexpr uint16_t kTrumpCard = 396, kWakeUpSlap = 378, kGyroBall = 380, kBrine = 382, kPayback = 391, kAssurance = 392, kWringOut = 398,
                   kPunishment = 406, kCrushGrip = 482;
constexpr uint16_t kHealingWish = 381, kNaturalGift = 383, kFeint = 384, kPluck = 385, kMetalBurst = 388, kFling = 394, kPowerTrick = 399,
                   kMeFirst = 402, kCopycat = 403, kLastResort = 407, kFlareBlitz = 414, kThunderFang = 442, kIceFang = 443,
                   kFireFang = 444, kBugBite = 470, kHeadSmash = 477, kLunarDance = 481, kShadowForce = 487;
constexpr uint16_t kLevitate = 26, kInsomnia = 15;
constexpr uint32_t kWazaSinkuro = 0x80417C25u;

void* Target(uint32_t kind, uint32_t arg = 0) { return fightTargetGetPtrAsNowFightType(kind, arg); }
int Turn() { return fightFloor_GetTurnCount(nullptr); }
bool OnPlayersSide(void* fop) { return fightOutPokemonIsGcHeroFightOutPokemon(fop) != 0; }

void Say(uint32_t id, void* mon, uint32_t frames = 0x60) {
  fightMsgctrlSetValue(0x10, reinterpret_cast<uintptr_t>(mon));
  fightSeqOpenMsg(kBank | id);
  if (ServerWork[7] == 1) {
    fightMainWaitFrame(frames);
    fightMenuCloseMsg();
    ServerWork[7] = 0;
  }
}
void SaySide(uint32_t id, void* mon) { Say(id + (OnPlayersSide(mon) ? 0 : 1), mon); }

bool GravityOn() { return sGravityTurn >= 0 && sLastTurn >= sGravityTurn && sLastTurn <= sGravityTurn + 4; }
bool InWindow(int setTurn, int length) { return setTurn >= 0 && sLastTurn >= setTurn && sLastTurn <= setTurn + length - 1; }

void GetStages(void* fop, uint8_t v[7]) {
  auto* p = static_cast<uint8_t*>(fop);
  v[0] = fightOutPokemonBiosGetAbicntPhyAtk(p);
  v[1] = fightOutPokemonBiosGetAbicntPhyDef(p);
  v[2] = fightOutPokemonBiosGetAbicntNimbleness(p);
  v[3] = fightOutPokemonBiosGetAbicntSpeAtk(p);
  v[4] = fightOutPokemonBiosGetAbicntSpeDef(p);
  v[5] = fightOutPokemonBiosGetAbicntAverage(p);
  v[6] = fightOutPokemonBiosGetAbicntAvoid(p);
}
void SetStages(void* fop, const uint8_t v[7]) {
  auto* p = static_cast<uint8_t*>(fop);
  fightOutPokemonBiosSetAbicntPhyAtk(p, v[0]);
  fightOutPokemonBiosSetAbicntPhyDef(p, v[1]);
  fightOutPokemonBiosSetAbicntNimbleness(p, v[2]);
  fightOutPokemonBiosSetAbicntSpeAtk(p, v[3]);
  fightOutPokemonBiosSetAbicntSpeDef(p, v[4]);
  fightOutPokemonBiosSetAbicntAverage(p, v[5]);
  fightOutPokemonBiosSetAbicntAvoid(p, v[6]);
}

void ApplyEffect(uint8_t code, bool onAttacker) {
  ServerWork[3] = static_cast<uint8_t>(code | (onAttacker ? kSelf : 0));
  ServerStatusFlag |= 0x2000;
  fightSeq_CallWazaSeq(PortXD_GameAddress(kWazaSinkuro));
}

bool Fail() {
  fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailed));
  return true;
}

uint32_t Speed(void* fop) { return fightOutPokemonGetNowNimbleness(fop, 0, 0, 0, nullptr); }

int PositiveStages(void* fop) {
  uint8_t v[7];
  GetStages(fop, v);
  int sum = 0;
  for (uint8_t s : v) if (s > 6) sum += s - 6;
  return sum;
}

bool Asleep(void* fop) { return fightOutPokemonIsJoutaiDataId(fop, 8) != 0 || xd::modbattle::Comatose(fop); }

uint8_t StatusCode(void* fop) {
  static const uint8_t ids[6] = {8, 3, 6, 7, 5, 4};
  static const uint8_t codes[6] = {1, 2, 3, 4, 5, 6};
  for (int i = 0; i < 6; i++) if (fightOutPokemonIsJoutaiDataId(fop, ids[i]) != 0) return codes[i];
  return 0;
}
void CureStatus(void* fop, uint8_t code) {
  static const uint8_t ids[7] = {0, 8, 3, 6, 7, 5, 4};
  if (code >= 1 && code <= 6) fightOutPokemonInitJoutaiDataId(fop, ids[code]);
}

void ClearSideEffects(void* side, SideState& s) {
  s.rocks = false;
  s.toxicLayers = 0;
  for (uint16_t id : {0x48, 0x49, 0x4A, 0x4B, 0x4C}) {
    if (side != nullptr && fightSideIsJoutaiDataId(side, id) != 0) fightSideInitJoutaiDataId(side, id);
  }
}

bool MoveCanWork(uint16_t move, void* atk, void* def) {
  switch (move) {
  case kGravity: return !GravityOn();
  case kMagnetRise: return !GravityOn() && !InWindow(MonOf(atk).magnetTurn, 5);
  case kAquaRing: return !MonOf(atk).aquaRing;
  case kToxicSpikes: return SideOf(Target(3, Narrow(atk))).toxicLayers < 2;
  case kLuckyChant: return !InWindow(SideOf(SideOfPokemon(atk)).luckyTurn, 5);
  case kAcupressure: {
    uint8_t v[7];
    GetStages(atk, v);
    for (uint8_t s : v) if (s < 12) return true;
    return false;
  }
  case kMiracleEye: return def != nullptr && !MonOf(def).miracleEye;
  case kGastroAcid: return def != nullptr && fightOutPokemonGetTokuseiDataId(def) != 0;
  case kWorrySeed: return def != nullptr && fightOutPokemonGetTokuseiDataId(def) != kInsomnia;
  case kEmbargo: return def != nullptr && !InWindow(MonOf(def).embargoTurn, 5);
  case kHealBlock: return def != nullptr && !InWindow(MonOf(def).healBlockTurn, 5);
  case kCaptivate: {
    if (def == nullptr) return false;
    const uint8_t a = fightOutPokemonGetSex(atk), b = fightOutPokemonGetSex(def);
    std::fprintf(stderr, "[gen4] Captivate: user sex %u, target sex %u\n", a, b);
    return a <= 1 && b <= 1 && a != b;
  }
  case kPsychoShift: return def != nullptr && StatusCode(atk) != 0 && StatusCode(def) == 0 && fightOutPokemonIsJoutaiNormal(def) != 0;
  default: return true;
  }
}

void MoveWork(uint16_t move, void* atk, void* def, int turn) {
  switch (move) {
  case kGravity:
    sGravityTurn = turn;
    Say(kMsgGravityOn, atk);
    break;
  case kMagnetRise:
    MonOf(atk).magnetTurn = turn;
    Say(kMsgMagnetOn, atk);
    break;
  case kAquaRing:
    MonOf(atk).aquaRing = true;
    Say(kMsgAquaOn, atk);
    break;
  case kToxicSpikes: {
    SideState& s = SideOf(Target(3, Narrow(atk)));
    s.toxicLayers++;
    Say(kMsgToxicSet + (OnPlayersSide(atk) ? 1 : 0), atk);
    break;
  }
  case kLuckyChant:
    SideOf(SideOfPokemon(atk)).luckyTurn = turn;
    SaySide(kMsgLuckyOn, atk);
    break;
  case kAcupressure: {
    uint8_t v[7];
    GetStages(atk, v);
    int open[7], n = 0;
    for (int i = 0; i < 7; i++) if (v[i] < 12) open[n++] = i;
    if (n > 0) ApplyEffect(static_cast<uint8_t>(0x27 + open[HSD_Rand() % n]), true);
    break;
  }
  case kDefog: {
    ClearSideEffects(Target(2, Narrow(def)), SideOf(Target(2, Narrow(def))));
    ApplyEffect(0x1C, false);
    break;
  }
  case kMiracleEye:
    MonOf(def).miracleEye = true;
    {
      uint8_t v[7];
      GetStages(def, v);
      if (v[6] > 6) {
        v[6] = 6;
        SetStages(def, v);
      }
    }
    Say(kMsgEyeOn, def);
    break;
  case kGastroAcid:
    fightOutPokemonSetTokuseiDataId(def, 0);
    Say(kMsgGastro, def);
    break;
  case kWorrySeed:
    fightOutPokemonSetTokuseiDataId(def, kInsomnia);
    Say(kMsgWorry, def);
    break;
  case kEmbargo:
    MonOf(def).embargoTurn = turn;
    Say(kMsgEmbargoOn, def);
    break;
  case kHealBlock:
    MonOf(def).healBlockTurn = turn;
    Say(kMsgHealBlockOn, def);
    break;
  case kCaptivate:
    ApplyEffect(0x31, false);
    break;
  case kPowerSwap:
  case kGuardSwap:
  case kHeartSwap: {
    uint8_t a[7], b[7];
    GetStages(atk, a);
    GetStages(def, b);
    const int first = move == kGuardSwap ? 1 : 0;
    for (int i = 0; i < 7; i++) {
      const bool swap = move == kHeartSwap || (move == kPowerSwap ? (i == 0 || i == 3) : (i == 1 || i == 4));
      (void)first;
      if (swap) std::swap(a[i], b[i]);
    }
    SetStages(atk, a);
    SetStages(def, b);
    Say(move == kPowerSwap ? kMsgPowerSwap : move == kGuardSwap ? kMsgGuardSwap : kMsgHeartSwap, atk);
    break;
  }
  case kPsychoShift: {
    const uint8_t code = StatusCode(atk);
    CureStatus(atk, code);
    ApplyEffect(code, false);
    break;
  }
  case kPowerTrick:
    MonOf(atk).powerTrick = !MonOf(atk).powerTrick;
    Say(kMsgPowerTrick, atk);
    break;
  case kHealingWish:
  case kLunarDance:
    SideOf(SideOfPokemon(atk)).wish = move == kHealingWish ? 1 : 2;
    break;
  default:
    break;
  }
  std::fprintf(stderr, "[gen4] move %u worked at turn %d\n", move, turn);
}

bool IsBerry(uint16_t item) { return item >= 133 && item <= 175; }
uint16_t BerryType(uint16_t item) {
  static const uint8_t types[16] = {10, 11, 13, 12, 15, 1, 3, 4, 2, 14, 6, 5, 7, 16, 17, 8};
  const int n = item <= 148 ? item - 133 : item <= 162 ? item - 149 : (item - 163 + 14) % 16;
  return types[n];
}
uint16_t BerryPower(uint16_t item) { return item <= 148 ? 60 : item <= 162 ? 70 : 80; }

extern "C" { void* itemDataBiosGetPtr(uint16_t item); uint32_t itemDataBiosGetName(void* data); const uint16_t* GSmsgGetGSchar(uint32_t id); }
struct FlingRow { const char* key; uint16_t power; uint8_t effect; };
const FlingRow kFlingRows[] = {
    {"ironball", 130, 0}, {"hardstone", 100, 0}, {"rarebone", 100, 0}, {"thickclub", 90, 0}, {"deepseatooth", 90, 0}, {"quickclaw", 80, 0}, {"razorclaw", 80, 0},
    {"poisonbarb", 70, 2}, {"dragonfang", 70, 0}, {"stick", 60, 0}, {"adamantorb", 60, 0}, {"lustrousorb", 60, 0}, {"griseousorb", 60, 0}, {"sharpbeak", 50, 0},
    {"lightball", 30, 5}, {"kingsrock", 30, 8}, {"razorfang", 30, 8}, {"toxicorb", 30, 6}, {"flameorb", 30, 3},
    {"poweranklet", 70, 0}, {"powerband", 70, 0}, {"powerbelt", 70, 0}, {"powerbracer", 70, 0}, {"powerlens", 70, 0}, {"powerweight", 70, 0}, {"machobrace", 60, 0},
    {"stickybarb", 80, 0},
};
std::string ItemKey(uint16_t item) {
  std::string key;
  void* data = item != 0 ? itemDataBiosGetPtr(item) : nullptr;
  const uint16_t* name = data != nullptr ? GSmsgGetGSchar(itemDataBiosGetName(data)) : nullptr;
  for (int i = 0; name != nullptr && name[i] != 0 && i < 40; i++) {
    const uint16_t c = name[i];
    if (c >= 'A' && c <= 'Z') key += static_cast<char>(c + 32);
    else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) key += static_cast<char>(c);
  }
  return key;
}
const FlingRow* FlingRowOf(uint16_t item) {
  const std::string key = ItemKey(item);
  for (const FlingRow& r : kFlingRows) if (key == r.key) return &r;
  static const FlingRow plate = {"plate", 90, 0};
  if (key.size() > 5 && key.compare(key.size() - 5, 5, "plate") == 0) return &plate;
  return nullptr;
}

uint16_t PowerOf(uint16_t move, void* atk, void* def) {
  const MonState* am = FindMon(atk);
  if (am != nullptr && am->meFirstTurn == Turn() && move != kMeFirst && wazaDB_GetIryoku(move) > 1) {
    return static_cast<uint16_t>(wazaDB_GetIryoku(move) * 3 / 2);
  }
  switch (move) {
  case kNaturalGift: {
    const uint16_t item = fightOutPokemonGetSoubiItemDataId(atk);
    return IsBerry(item) ? BerryPower(item) : 0;
  }
  case kFling: {
    const uint16_t item = fightOutPokemonGetSoubiItemDataId(atk);
    if (item == 0) return 0;
    if (const FlingRow* r = FlingRowOf(item)) return r->power;
    return 10;
  }
  case kGyroBall: {
    const uint32_t us = Speed(atk), them = Speed(def);
    if (us == 0) return 0;
    const uint32_t p = 25 * them / us + 1;
    return static_cast<uint16_t>(p > 150 ? 150 : p);
  }
  case kBrine:
    return fightOutPokemonIsNokoriHpFollowing(def, 2) != 0 ? 130 : 65;
  case kWringOut:
  case kCrushGrip: {
    const uint32_t cur = fightOutPokemonNowHpWaruValue(def, 1), max = fightOutPokemonMaxHpWaruValue(def, 1);
    if (max == 0) return 0;
    const uint32_t p = 120 * cur / max;
    return static_cast<uint16_t>(p == 0 ? 1 : p);
  }
  case kPunishment: {
    const int p = 60 + 20 * PositiveStages(def);
    return static_cast<uint16_t>(p > 200 ? 200 : p);
  }
  case kPayback:
    return FindMon(def) != nullptr && FindMon(def)->movedTurn == Turn() ? 100 : 50;
  case kAssurance:
    return fightOutPokemon_GetDamageAtkValue(def) + fightOutPokemon_GetDamageSpeValue(def) > 0 ? 100 : 50;
  case kWakeUpSlap:
    return Asleep(def) ? 120 : 60;
  case kTrumpCard: {
    void* pokemon = fightOutPokemonGetPokemonPtr(atk);
    const int slot = fightWaza_GetWazaBanme(fightOutPokemon_GetFightWazaPtr(atk));
    if (pokemon == nullptr || slot < 0) return 40;
    const uint8_t pp = pokemon_GetPokemonWazaPp(pokemon, static_cast<uint32_t>(slot));
    return pp >= 4 ? 40 : pp == 3 ? 50 : pp == 2 ? 60 : pp == 1 ? 80 : 200;
  }
  default:
    return 0;
  }
}

uint16_t ChosenMove(void* fop) {
  const uint16_t m = fightOutPokemonGetCmpNimblenessWazaDataId(fop);
  return m != 0 ? m : fightOutPokemon_GetLastSelectWazaDataId(fop);
}

bool SuckerCanWork(void* def) {
  if (def == nullptr || (FindMon(def) != nullptr && FindMon(def)->movedTurn == Turn())) return false;
  const uint16_t chosen = ChosenMove(def);
  return chosen != 0 && wazaDB_GetIryoku(chosen) > 0;
}

bool LastResortCanWork(void* atk) {
  void* pokemon = fightOutPokemonGetPokemonPtr(atk);
  if (pokemon == nullptr) return false;
  const int self = fightWaza_GetWazaBanme(fightOutPokemon_GetFightWazaPtr(atk));
  const MonState* m = FindMon(atk);
  const uint8_t used = m != nullptr ? m->usedMask : 0;
  int known = 0;
  for (int i = 0; i < 4; i++) {
    if (pokemon_GetPokemonWazaDataId(pokemon, static_cast<uint32_t>(i)) == 0) continue;
    known++;
    if (i != self && ((used >> i) & 1) == 0) return false;
  }
  return known >= 2;
}

void HealWith(void* mon, uint32_t amount, uint32_t scriptOffset) {
  const uint32_t cur = fightOutPokemonNowHpWaruValue(mon, 1), max = fightOutPokemonMaxHpWaruValue(mon, 1);
  if (cur + amount > max) amount = max - cur;
  if (amount == 0) return;
  fightFloor_SetAttackPokemonPtr(0, mon);
  fightWaza_SetDamage(fightOutPokemon_GetFightWazaPtr(mon), -static_cast<int32_t>(amount));
  fightSeq_CallWazaSeq(PortXD_GameAddress(kScriptBase + scriptOffset));
}

void EatBerry(void* user, void* target) {
  const uint16_t item = fightOutPokemonGetSoubiItemDataId(target);
  if (!IsBerry(item)) return;
  fightOutPokemonDoItemSoubi(target, 0, 0, 0);
  const uint8_t code = StatusCode(user);
  uint32_t heal = 0;
  if (item == 139) heal = 10;
  else if (item == 142) heal = fightOutPokemonMaxHpWaruValue(user, 4);
  const bool cures = (item == 141 && code != 0) || (item == 133 && code == 5) || (item == 134 && code == 1) ||
                     (item == 135 && (code == 2 || code == 6)) || (item == 136 && code == 3) || (item == 137 && code == 4);
  std::fprintf(stderr, "[gen4] berry %u eaten by the user (heal %u, cure %d)\n", item, heal, cures ? 1 : 0);
  if (heal != 0 && fightOutPokemonIsHpMantan(user) == 0 && !InWindow(MonOf(user).healBlockTurn, 5)) {
    HealWith(user, heal, kBerryHealOffset);
  } else {
    Say(kMsgBerryAte, user);
    if (cures) CureStatus(user, code);
  }
}

void HitExtra(uint16_t move, void* atk, void* def) {
  const bool alive = def != nullptr && fightOutPokemonCheckFightOut(def) != 0;
  static const int percent = [] { const char* e = std::getenv("XD_GEN4_EXTRA_PERCENT"); return e != nullptr ? std::atoi(e) : 10; }();
  switch (move) {
  case kFireFang:
  case kIceFang:
  case kThunderFang:
    if (alive && static_cast<int>(HSD_Rand() % 100) < percent) ApplyEffect(8, false);
    break;
  case kFlareBlitz:
    if (alive && static_cast<int>(HSD_Rand() % 100) < percent) ApplyEffect(3, false);
    break;
  case kFling:
  case kNaturalGift: {
    const uint16_t thrown = fightOutPokemonGetSoubiItemDataId(atk);
    fightOutPokemonDoItemSoubi(atk, 0, 0, 0);
    if (move == kFling && alive) {
      const FlingRow* r = FlingRowOf(thrown);
      std::fprintf(stderr, "[gen4] Fling: item %u thrown: power %u, effect %u\n", thrown, r != nullptr ? r->power : 10, r != nullptr ? r->effect : 0);
      if (r != nullptr && r->effect != 0) ApplyEffect(r->effect, false);
    }
    xd::modbattle::ItemConsumed(atk);
    break;
  }
  case kPluck:
  case kBugBite:
    if (alive) EatBerry(atk, def);
    break;
  default:
    break;
  }
}

bool CopyMove(uint16_t move, void* atk, void* def) {
  uint16_t copy = 0;
  if (move == kCopycat) {
    copy = sLastMove;
  } else if (def != nullptr && !(FindMon(def) != nullptr && FindMon(def)->movedTurn == Turn())) {
    const uint16_t chosen = ChosenMove(def);
    if (chosen != 0 && wazaDB_GetIryoku(chosen) > 1) copy = chosen;
  }
  if (copy == 0 || copy == kCopycat || copy == kMeFirst) {
    std::fprintf(stderr, "[gen4] move %u failed at turn %d (nothing to copy)\n", move, Turn());
    return Fail();
  }
  if (move == kMeFirst) MonOf(atk).meFirstTurn = Turn();
  fightWazaSetUseWazaStatus(fightOutPokemon_GetFightWazaPtr(atk), copy);
  void* target = fightSeqSelectDefensePokemonPtr(atk, copy, fightFloor_GetFightType(0), 0, 1, 1, -1);
  fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, target);
  ServerStatusFlag &= ~0x400u;
  std::fprintf(stderr, "[gen4] move %u uses move %u at turn %d\n", move, copy, Turn());
  fightSeq_JumpWazaSeq(PortXD_GameAddress(GetBe32(static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * wazaDB_GetSeqId(copy))))));
  return true;
}

constexpr uint32_t kXgScriptBase = 0x8F008000u;
constexpr uint8_t kXgMark = 0xF2;
constexpr uint32_t kXgHitOffset = 0, kXgHealOffset = 0xA0;
enum : uint8_t { kXgCmdSetup = 1, kXgCmdExtra = 2 };
uint8_t sXgScripts[0x100];
bool sXgInstalled = false, sXgHitBuilt = false, sXgHealBuilt = false;

void PutXg(uint8_t*& o, uint8_t id) {
  for (uint8_t b : {kPortOp, kXgMark, id, uint8_t(0), uint8_t(0)}) *o++ = b;
}
void XgInstall() {
  if (sXgInstalled) return;
  sXgInstalled = true;
  uint8_t* o = sXgScripts + kXgHitOffset;
  PutXg(o, kXgCmdSetup);
  if (CopyPlainHit(o, kXgScriptBase + kXgHitOffset + 5)) {
    o += 0x7F;
    PutXg(o, kXgCmdExtra);
    *o++ = 0x29;
    PutBe32(o, kWazaEnd);
    sXgHitBuilt = true;
  }
  sXgHealBuilt = BuildHealScript(sXgScripts + kXgHealOffset, kMsgBerryHeal) != 0;
  PortXD_AddScriptBlock(kXgScriptBase, sXgScripts, sizeof sXgScripts);
  std::fprintf(stderr, "[xg fixes] scripts: hit with a second effect %s, berry heal %s\n", sXgHitBuilt ? "built" : "NOT built (XG's bytes differ)",
               sXgHealBuilt ? "built" : "NOT built");
}
int XgExtraPercent() {
  static const int percent = [] { const char* e = std::getenv("XD_XG_EXTRA_PERCENT"); return e != nullptr ? std::atoi(e) : 10; }();
  return percent;
}
void XgEatBerry(void* user, void* target) {
  const uint16_t item = fightOutPokemonGetSoubiItemDataId(target);
  if (!IsBerry(item)) return;
  fightOutPokemonDoItemSoubi(target, 0, 0, 0);
  const uint8_t code = StatusCode(user);
  uint32_t heal = 0;
  if (item == 139) heal = 10;
  else if (item == 142) heal = fightOutPokemonMaxHpWaruValue(user, 4);
  const bool cures = (item == 141 && code != 0) || (item == 133 && code == 5) || (item == 134 && code == 1) ||
                     (item == 135 && (code == 2 || code == 6)) || (item == 136 && code == 3) || (item == 137 && code == 4);
  std::fprintf(stderr, "[xg fixes] Bug Bite: berry %u eaten by the user (heal %u, cure %d)\n", item, heal, cures ? 1 : 0);
  if (heal != 0 && sXgHealBuilt && fightOutPokemonIsHpMantan(user) == 0) {
    const uint32_t cur = fightOutPokemonNowHpWaruValue(user, 1), max = fightOutPokemonMaxHpWaruValue(user, 1);
    if (cur + heal > max) heal = max - cur;
    fightFloor_SetAttackPokemonPtr(0, user);
    fightWaza_SetDamage(fightOutPokemon_GetFightWazaPtr(user), -static_cast<int32_t>(heal));
    fightSeq_CallWazaSeq(PortXD_GameAddress(kXgScriptBase + kXgHealOffset));
  } else {
    Say(kMsgBerryAte, user);
    if (cures) CureStatus(user, code);
  }
}
bool XgCommand(uint8_t id) {
  void* atk = Target(0x11);
  void* def = Target(0x12);
  const uint16_t move = atk != nullptr ? fightOutPokemon_GetUseWazaDataId(atk) : 0;
  if (id == kXgCmdSetup) {
    ServerWork[3] = move == kXgFireFang ? 3 : move == kXgIceFang ? 4 : move == kXgFlareBlitz ? 0xE6 : 0;
    return false;
  }
  if (id != kXgCmdExtra || atk == nullptr) return false;
  const bool alive = def != nullptr && fightOutPokemonCheckFightOut(def) != 0;
  const bool hit = fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(atk)) != 0;
  if (!alive || !hit) return false;
  if (move == kXgFireFang || move == kXgIceFang) {
    if (move == kXgIceFang && fightOutPokemonIsJoutaiDataId(def, 7) != 0) {
      static int told = 0;
      if (told++ < 20) std::fprintf(stderr, "[xg fixes] turn %d: Ice Fang: the target is frozen\n", Turn());
    }
    if (static_cast<int>(HSD_Rand() % 100) < XgExtraPercent()) {
      std::fprintf(stderr, "[xg fixes] turn %d: %s: the target flinches\n", Turn(), move == kXgFireFang ? "Fire Fang" : "Ice Fang");
      ApplyEffect(8, false);
    }
  } else if (move == kXgFlareBlitz) {
    if (static_cast<int>(HSD_Rand() % 100) < XgExtraPercent()) {
      std::fprintf(stderr, "[xg fixes] turn %d: Flare Blitz: a burn for the target\n", Turn());
      ApplyEffect(3, false);
    }
  } else if (move == kXgBugBite) {
    XgEatBerry(atk, def);
  }
  return false;
}

uint16_t PowerOverride(uint16_t waza, void* attacker, void* defender) { return PowerOf(waza, attacker, defender); }
bool GravityActive() { Tick(); return Gen4On() && GravityOn(); }
bool MagnetRiseActive(void* fop) { Tick(); return Gen4On() && InWindow(MonOf(fop).magnetTurn, 5); }
bool MiracleEyeActive(void* fop) { return Gen4On() && MonOf(fop).miracleEye; }
bool LuckyChantOn(void* fop) { Tick(); return Gen4On() && InWindow(SideOf(SideOfPokemon(fop)).luckyTurn, 5); }
bool EmbargoActive(void* fop) { Tick(); return Gen4On() && InWindow(MonOf(fop).embargoTurn, 5); }
bool HealBlocked(void* fop) { Tick(); return Gen4On() && InWindow(MonOf(fop).healBlockTurn, 5); }

bool PortCommand(uint8_t id) {
  Tick();
  void* atk = Target(0x11);
  void* def = Target(0x12);
  const int turn = Turn();
  const uint16_t move = atk != nullptr ? fightOutPokemon_GetUseWazaDataId(atk) : 0;
  switch (id) {
  case kCmdCheck:
    if (!MoveCanWork(move, atk, def)) {
      std::fprintf(stderr, "[gen4] move %u failed at turn %d\n", move, turn);
      return Fail();
    }
    return false;
  case kCmdApply:
    MoveWork(move, atk, def, turn);
    return false;
  case kCmdSucker:
    if (move == kLastResort ? !LastResortCanWork(atk) : !SuckerCanWork(def)) {
      std::fprintf(stderr, "[gen4] move %u failed at turn %d\n", move, turn);
      fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailedWithMessage));
      return true;
    }
    return false;
  case kCmdHitSetup: {
    ServerWork[3] = 0;
    uint16_t item = atk != nullptr ? fightOutPokemonGetSoubiItemDataId(atk) : 0;
    if (atk != nullptr && EmbargoActive(atk)) item = 0;
    if ((move == kNaturalGift && !IsBerry(item)) || (move == kFling && item == 0)) {
      std::fprintf(stderr, "[gen4] move %u failed at turn %d (no item to use)\n", move, turn);
      fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailedWithMessage));
      return true;
    }
    if (move == kNaturalGift) {
      fightWaza_SetZokusei(fightOutPokemon_GetFightWazaPtr(atk), BerryType(item));
      std::fprintf(stderr, "[gen4] Natural Gift: berry %u: type %u, power %u\n", item, BerryType(item), BerryPower(item));
    }
    if (move == kFireFang) ServerWork[3] = 3;
    else if (move == kIceFang) ServerWork[3] = 4;
    else if (move == kThunderFang) ServerWork[3] = 5;
    else if (move == kFlareBlitz) ServerWork[3] = 0xE6;
    return false;
  }
  case kCmdHitExtra:
    HitExtra(move, atk, def);
    return false;
  case kCmdCopy:
    return CopyMove(move, atk, def);
  case kCmdTrickRoom:
    if (TrickRoomActive()) {
      sTrickSetTurn = -1;
      Say(kMsgTrickOff, atk);
    } else {
      sTrickSetTurn = turn;
      Say(kMsgTrickOn, atk);
    }
    std::fprintf(stderr, "[gen4] Trick Room %s at turn %d\n", sTrickSetTurn >= 0 ? "on" : "off", turn);
    return false;
  case kCmdRockSet: {
    SideState& s = SideOf(Target(3, Narrow(atk)));
    if (s.rocks) {
      std::fprintf(stderr, "[gen4] Stealth Rock failed (already there) at turn %d\n", turn);
      return Fail();
    }
    s.rocks = true;
    Say(kMsgRockSet + (OnPlayersSide(atk) ? 1 : 0), atk);
    std::fprintf(stderr, "[gen4] Stealth Rock set at turn %d\n", turn);
    return false;
  }
  case kCmdTailwind: {
    SideState& s = SideOf(SideOfPokemon(atk));
    if (s.tailwindTurn >= 0 && turn <= s.tailwindTurn + TailwindSpan()) {
      std::fprintf(stderr, "[gen4] Tailwind failed at turn %d\n", turn);
      return Fail();
    }
    s.tailwindTurn = turn;
    SaySide(kMsgTailwindOn, atk);
    std::fprintf(stderr, "[gen4] Tailwind at turn %d\n", turn);
    return false;
  }
  case kCmdRockMsg:
    Say(kMsgRockHit, sRockVictim);
    return false;
  default:
    return false;
  }
}

void AquaHeal(void* mon) {
  if (fightOutPokemonIsHpMantan(mon) != 0 || InWindow(MonOf(mon).healBlockTurn, 5)) return;
  uint32_t heal = fightOutPokemonMaxHpWaruValue(mon, 16);
  if (heal == 0) heal = 1;
  const uint32_t cur = fightOutPokemonNowHpWaruValue(mon, 1), max = fightOutPokemonMaxHpWaruValue(mon, 1);
  if (cur + heal > max) heal = max - cur;
  fightFloor_SetAttackPokemonPtr(0, mon);
  fightWaza_SetDamage(fightOutPokemon_GetFightWazaPtr(mon), -static_cast<int32_t>(heal));
  std::fprintf(stderr, "[gen4] Aqua Ring heals %u\n", heal);
  fightSeq_CallWazaSeq(PortXD_GameAddress(kScriptBase + kAquaHealOffset));
}

void EndOfTurn() {
  Tick();
  const int turn = sLastTurn;
  if (sGravityTurn >= 0 && turn == sGravityTurn + 4) {
    sGravityTurn = -1;
    Say(kMsgGravityOff, nullptr);
  }
  if (sTrickSetTurn >= 0 && turn == sTrickSetTurn + 4) {
    sTrickSetTurn = -1;
    Say(kMsgTrickOff, nullptr);
  }
  for (auto& s : sSides) {
    if (s.side == nullptr) continue;
    void* mon = nullptr;
    for (auto& m : sMons) {
      if (m.mon != nullptr && SideOfPokemon(m.mon) == s.side) mon = m.mon;
    }
    if (s.tailwindTurn >= 0 && turn == s.tailwindTurn + TailwindSpan()) {
      std::fprintf(stderr, "[rules] gen %d: Tailwind set at turn %d ends at turn %d (%d turns counting the first)\n", xd::rulegen::Gen(), s.tailwindTurn, turn, TailwindSpan() + 1);
      s.tailwindTurn = -1;
      if (mon != nullptr) SaySide(kMsgTailwindOff, mon);
    }
    if (s.luckyTurn >= 0 && turn == s.luckyTurn + 4) {
      s.luckyTurn = -1;
      if (mon != nullptr) SaySide(kMsgLuckyOff, mon);
    }
  }
  for (auto& m : sMons) {
    if (m.mon == nullptr || fightOutPokemonCheckFightOut(m.mon) == 0) continue;
    if (m.magnetTurn >= 0 && turn == m.magnetTurn + 4) {
      m.magnetTurn = -1;
      Say(kMsgMagnetOff, m.mon);
    }
    if (m.embargoTurn >= 0 && turn == m.embargoTurn + 4) {
      m.embargoTurn = -1;
      Say(kMsgEmbargoOff, m.mon);
    }
    if (m.healBlockTurn >= 0 && turn == m.healBlockTurn + 4) {
      m.healBlockTurn = -1;
      Say(kMsgHealBlockOff, m.mon);
    }
    if (m.aquaRing && fightOutPokemonIsHinsi(m.mon) == 0) AquaHeal(m.mon);
  }
}

void ComingIn(void* p, uint8_t sideCode) {
  MonOf(p) = MonState();
  MonOf(p).mon = p;
  SideState& s = SideOf(SideOfPokemon(p));
  if (s.wish != 0 && fightOutPokemonCheckFightOut(p) != 0) {
    const int w = s.wish;
    s.wish = 0;
    if (uint8_t code = StatusCode(p)) CureStatus(p, code);
    if (w == 2) {
      void* pokemon = fightOutPokemonGetPokemonPtr(p);
      for (uint32_t i = 0; pokemon != nullptr && i < 4; i++) {
        if (pokemon_GetPokemonWazaDataId(pokemon, i) != 0) pokemon_SetPokemonWazaPp(pokemon, i, pokemonWazaGetMaxPP(pokemon, static_cast<uint16_t>(i)));
      }
    }
    std::fprintf(stderr, "[gen4] %s comes true for the Pokemon coming in\n", w == 1 ? "Healing Wish" : "Lunar Dance");
    if (fightOutPokemonIsHpMantan(p) != 0) Say(w == 1 ? kMsgWishCame : kMsgLunarCame, p);
    else HealWith(p, fightOutPokemonMaxHpWaruValue(p, 1), w == 1 ? kWishHealOffset : kLunarHealOffset);
  }
  if (s.toxicLayers <= 0 || fightOutPokemonCheckFightOut(p) == 0) return;
  if (BalloonAirborne(p)) return;
  if (fightOutPokemonIsZokuseiDataId(p, 3) != 0) {
    s.toxicLayers = 0;
    Say(kMsgToxicAbsorb, p);
    return;
  }
  const bool flying = fightOutPokemonIsZokuseiDataId(p, 2) != 0 || fightOutPokemonGetTokuseiDataId(p) == kLevitate;
  if ((flying && !GravityOn()) || fightOutPokemonIsZokuseiDataId(p, 8) != 0 || fightOutPokemonIsJoutaiNormal(p) == 0) return;
  if (sideCode != 0x11 && sideCode != 0x12) return;
  ApplyEffect(s.toxicLayers >= 2 ? 6 : 2, sideCode == 0x11);
}

}

struct RulesOffMove {
  uint16_t move;
  uint16_t donor;
};
constexpr RulesOffMove kRulesOffMoves[] = {
    {375, 105},
    {389, 1}, {379, 1}, {409, 1}, {407, 1},
    {390, 276},
    {485, 94}, {471, 1},
    {442, 85}, {443, 58}, {444, 53},
    {414, 38},
    {394, 1}, {383, 1}, {385, 1}, {470, 1},
    {466, 0}, {453, 0}, {386, 0}, {376, 0}, {413, 0}, {412, 0}, {410, 0}, {401, 0}, {387, 0}, {452, 0}, {377, 0}, {400, 0}, {408, 0},
    {393, 0}, {397, 0}, {465, 0}, {404, 0}, {405, 0}, {411, 0}, {395, 0}, {402, 0}, {403, 0}, {381, 0}, {481, 0}, {399, 0},
};

bool IsPackEffectSlot(uint16_t seq) {
  switch (seq) {
  case 12: case 14: case 15: case 21: case 22: case 55: case 56: case 61: case 63: case 64: case 74: case 96: case 110: case 131: case 141:
    return true;
  default:
    return false;
  }
}

void* RulesOffScript(void* script) {
  void* mover = fightTargetGetPtrAsNowFightType(0x11, 0);
  if (mover == nullptr) return script;
  const uint16_t used = fightOutPokemon_GetUseWazaDataId(mover);
  if (used < 375 || used > 487) return script;
  const uint16_t seq = wazaDB_GetSeqId(used);
  if (!IsPackEffectSlot(seq)) return script;
  const auto* table = static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl));
  if (script != PortXD_GameAddress(GetBe32(table + 4 * seq))) return script;
  for (const RulesOffMove& m : kRulesOffMoves) {
    if (m.move != used) continue;
    void* to = m.donor == 0 ? PortXD_GameAddress(kFailedWithMessage)
                            : PortXD_GameAddress(GetBe32(table + 4 * wazaDB_GetSeqId(m.donor)));
    std::fprintf(stderr, "[gen4] move %u without the Gen 4 rules: %s\n", used, m.donor == 0 ? "it fails" : "the effect of an XD move");
    return to;
  }
  return script;
}

extern "C" {

uint32_t PortXD_Gen4NowNimbleness(void* fop, uint8_t useBadge, uint8_t weather, uint16_t rnd, void* hero) {
  uint32_t speed = fightOutPokemonGetNowNimbleness(fop, useBadge, weather, rnd, hero);
  if (xd::modbattle::Active()) speed = xd::modbattle::Speed(fop, speed);
  if (!Gen4On()) return speed;
  EnsureInstalled();
  Tick();
  if (fop != nullptr && TailwindActive(fop)) speed *= 2;
  if (xd::helditems::ActiveFor(fop) == xd::helditems::Kind::ChoiceScarf) speed = speed * 3 / 2;
  speed = xd::rulegen::ParalysisSpeed(fop, speed);
  speed = xd::gen4::AbilitySpeed(fop, speed);
  if (!TrickRoomActive()) return speed;
  return 65535u - (speed > 65535u ? 65535u : speed);
}

void PortXD_Gen4CallWazaSeq(void* floor, void* script, uint32_t flag) {
  if (!Gen4On() && xd::gen4::Loaded() && !xd::xg::On()) script = RulesOffScript(script);
  if (xd::modbattle::Active()) {
    xd::modbattle::EnsureInstalled();
    if (void* mover = fightTargetGetPtrAsNowFightType(0x11, 0)) {
      xd::modbattle::MoveStarting(mover, fightOutPokemon_GetUseWazaDataId(mover));
      script = xd::modbattle::MoveScriptOverride(mover, fightOutPokemon_GetUseWazaDataId(mover), script);
    }
  }
  if (XgFixesOn()) {
    XgTick();
    void* mover = fightTargetGetPtrAsNowFightType(0x11, 0);
    if (mover != nullptr && fightOutPokemon_GetUseWazaDataId(mover) == kXgRoost && wazaDB_GetSeqId(kXgRoost) == kRecoverSlot &&
        wazaDB_GetZokuseiDataId(kXgRoost) == 2 && fightOutPokemonIsHpMantan(mover) == 0) {
      sXgRoostMon = mover;
      sXgRoostTurn = fightFloor_GetTurnCount(nullptr);
      std::fprintf(stderr, "[xg fixes] Roost at turn %d: no Flying type until the turn ends (types %u/%u)\n", sXgRoostTurn,
                   fightOutPokemonGetZokuseiDataId(mover, 0), fightOutPokemonGetZokuseiDataId(mover, 1));
    }
    if (mover != nullptr) {
      sXgPendingMon = mover;
      const uint16_t used = fightOutPokemon_GetUseWazaDataId(mover);
      if (XgIs(used, kXgFireFang) || XgIs(used, kXgIceFang) || XgIs(used, kXgFlareBlitz) || XgIs(used, kXgBugBite)) {
        const auto* entry = static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * wazaDB_GetSeqId(used)));
        if (entry != nullptr && script == PortXD_GameAddress(GetBe32(entry))) {
          XgInstall();
          if (sXgHitBuilt) script = PortXD_GameAddress(kXgScriptBase + kXgHitOffset);
        }
      }
    }
  }
  if (Gen4On()) {
    EnsureInstalled();
    Tick();
    const int turn = fightFloor_GetTurnCount(nullptr);
    if (void* mover = fightTargetGetPtrAsNowFightType(0x11, 0)) {
      MonState& ms = MonOf(mover);
      ms.movedTurn = turn;
      const uint16_t used = fightOutPokemon_GetUseWazaDataId(mover);
      const uint16_t previous = ms.lastMove;
      ms.lastMove = used;
      if (used == kDestinyBond && previous == kDestinyBond && xd::rulegen::AtLeast(7)) {
        std::fprintf(stderr, "[gen4] Destiny Bond used twice in a row fails (Gen 7 rules)\n");
        script = PortXD_GameAddress(kFailedWithMessage);
      }
      if (xd::rulegen::AtLeast(5)) {
        if (xd::modbattle::ProtectChain(mover, used) && script != PortXD_GameAddress(kFailedWithMessage)) {
          std::fprintf(stderr, "[rules] gen %d: Protect in a row failed (thirds)\n", xd::rulegen::Gen());
          script = PortXD_GameAddress(kFailedWithMessage);
        }
      }
      if (xd::rulegen::AtLeast(6) && script != PortXD_GameAddress(kFailedWithMessage)) {
        if (xd::rulegen::PowderImmune(fightTargetGetPtrAsNowFightType(0x12, 0), used)) script = PortXD_GameAddress(kFailedWithMessage);
      }
      const int slot = fightWaza_GetWazaBanme(fightOutPokemon_GetFightWazaPtr(mover));
      if (slot >= 0 && slot < 4) ms.usedMask |= static_cast<uint8_t>(1u << slot);
      if (used != kCopycat && used != kMeFirst) sLastMove = used;
      if (used == kCrunchMove || used == kChargeMove) {
        const auto* wtab = static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl));
        if (used == kCrunchMove && script == PortXD_GameAddress(GetBe32(wtab + 4 * kCrunchSeq))) {
          script = PortXD_GameAddress(GetBe32(wtab + 4 * kIronTailSeq));
          std::fprintf(stderr, "[gen4] Crunch lowers Defense (Gen 4 rules)\n");
        } else if (used == kChargeMove && script == PortXD_GameAddress(GetBe32(wtab + 4 * kChargeSeq)) && sScripts[kChargePlusOffset + 17] == 0x2F) {
          script = PortXD_GameAddress(kScriptBase + kChargePlusOffset);
          std::fprintf(stderr, "[gen4] Charge also raises Sp. Def (Gen 4 rules)\n");
        }
      }
      if (GravityActive() && (used == 19 || used == 340 || used == 150 || used == 136 || used == 26)) {
        std::fprintf(stderr, "[gen4] move %u stopped by Gravity at turn %d\n", used, turn);
        script = PortXD_GameAddress(kFailedWithMessage);
      }
      if (used == kFeint || used == kShadowForce || xd::modbattle::BreaksProtect(mover, used)) {
        void* def = fightTargetGetPtrAsNowFightType(0x12, 0);
        if (def != nullptr && fightOutPokemonIsJoutaiDataId(def, 0x2B) != 0) {
          fightOutPokemonInitJoutaiDataId(def, 0x2B);
          std::fprintf(stderr, "[gen4] move %u ended the target's Protect at turn %d\n", used, turn);
        }
      }
      xd::modbattle::RulesMoveStart(mover, used, script == PortXD_GameAddress(kFailedWithMessage));
    }
    if (script == PortXD_GameAddress(GetBe32(static_cast<const uint8_t*>(PortXD_GameAddress(kWazaEffectTbl + 4 * kRecoverSlot))))) {
      void* attacker = fightTargetGetPtrAsNowFightType(0x11, 0);
      if (attacker != nullptr && wazaDB_GetSeqId(fightOutPokemon_GetUseWazaDataId(attacker)) == kRoostSlot &&
          fightOutPokemonIsHpMantan(attacker) == 0) {
        sRoostMon = attacker;
        sRoostTurn = turn;
        std::fprintf(stderr, "[gen4] Roost at turn %d: no Flying type until the turn ends\n", turn);
      }
    }
  }
  fightSeq_CallWazaSeqCustom(floor, script, flag);
}

void fightOutPokemonWriteJoutaiDataId(void* fop, uint16_t id, uint32_t value);
void fightOutPokemonSetKaisuuJoutaiDataId(void* fop, uint16_t id, uint8_t value);
void PortXD_RuleJoutaiWrite(void* fop, uint16_t id, uint32_t value) {
  fightOutPokemonWriteJoutaiDataId(fop, id, value);
  if (id == 0xE && fop != nullptr && xd::rulegen::AtLeast(6)) {
    const uint8_t turns = static_cast<uint8_t>(4 + (HSD_Rand() & 1u));
    fightOutPokemonSetKaisuuJoutaiDataId(fop, 0xE, turns);
    std::fprintf(stderr, "[rules] gen %d: the binding move lasts %u turns\n", xd::rulegen::Gen(), static_cast<unsigned>(turns));
  }
}
uint16_t PortXD_Gen4GetType(void* fop, uint8_t index) {
  uint16_t t = fightOutPokemonGetZokuseiDataId(fop, index);
  if (xd::modbattle::Active()) t = xd::modbattle::TypeOf(fop, index, t);
  static int sRoostLogged = 0;
  static const bool sRoostLog = std::getenv("XD_GEN4_ROOST_LOG") != nullptr;
  if (sRoostLog && fop != nullptr && sRoostLogged++ < 300)
    std::fprintf(stderr, "[gen4] Roost log: turn %d (Roost at %d), %p%s slot %u reads %u\n", fightFloor_GetTurnCount(nullptr), sRoostTurn, fop,
                 fop == sRoostMon ? " (Roosting)" : "", index, t);
  if (t == 2 && fop == sRoostMon && fop != nullptr && Gen4On() && fightFloor_GetTurnCount(nullptr) == sRoostTurn) {
    const bool pure = fightOutPokemonGetZokuseiDataId(fop, index == 0 ? 1 : 0) == 2;
    const uint16_t r = pure && xd::rulegen::AtLeast(5) ? 0 : 9;
    static int told = 0;
    if (told++ < 20) std::fprintf(stderr, "[gen4] Roost: the Flying type slot %u reads as %u (%s, gen %d rules)\n", index, r, pure ? "pure Flying" : "two types", xd::rulegen::Gen());
    return r;
  }
  if (t == 2 && fop != nullptr && fop == sXgRoostMon && XgFixesOn()) {
    XgTick();
    if (fightFloor_GetTurnCount(nullptr) == sXgRoostTurn) {
      const uint16_t other = fightOutPokemonGetZokuseiDataId(fop, index == 0 ? 1 : 0);
      return other != 2 ? other : 0;
    }
  }
  return t;
}

void PortXD_Gen4ReshuffleEnd(void) {
  {
    const auto* modCmd = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
    if (modCmd != nullptr && modCmd[1] == 0xF1 && xd::modbattle::Active()) {
      if (!xd::modbattle::PortCommand(modCmd[2])) fightSeq_NextWazaSeq(5);
      return;
    }
  }
  if (xd::xg::On()) {
    const auto* cmd = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
    if (cmd != nullptr && cmd[1] == kXgMark) {
      if (!XgCommand(cmd[2])) fightSeq_NextWazaSeq(5);
      return;
    }
  }
  if (Gen4On()) {
    Tick();
    const auto* cmd = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
    if (cmd != nullptr && cmd[1] == kPortMark) {
      if (!PortCommand(cmd[2])) fightSeq_NextWazaSeq(5);
      return;
    }
    void* p = cmd != nullptr ? fightTargetGetPtrAsNowFightType(cmd[1], 0) : nullptr;
    if (p != nullptr) {
      ComingIn(p, cmd[1]);
      if (SideOf(SideOfPokemon(p)).rocks && fightOutPokemonCheckFightOut(p) != 0 && RocksHit(p, cmd[1])) return;
    }
  }
  WS_POKE_RESHUFFLE_END();
}

void PortXD_Gen4TurnEnd(void) {
  if (Gen4On()) xd::rulegen::AbilityWeatherTimed();
  fightSeqFloorJoutaiCheck();
  if (sXgRoostMon != nullptr) sXgRoostMon = nullptr, sXgRoostTurn = -1;
  if (Gen4On()) {
    EndOfTurn();
    wazaSequenceSysFreeAllWaza();
  }
}

uint8_t fightFloorCheckFightActionFightOutPokemonIrekaeSelect(void* floor, void* pokemon, void** out);
uint8_t EscapeNGCheck(void* pokemon);
uint8_t PortXD_Gen4IrekaeSelect(void* floor, void* pokemon, void** out) {
  if (xd::modbattle::FairyLocked()) { static int told = 0; if (told++ < 6) std::fprintf(stderr, "[mod battle] Fairy Lock: the switch question answers 'held' for a Pokemon\n"); return 1; }
  const uint8_t r = fightFloorCheckFightActionFightOutPokemonIrekaeSelect(floor, pokemon, out);
  if (r == 2 && xd::rulegen::TrapImmune(pokemon)) return 0;
  return r;
}
uint8_t PortXD_Gen4EscapeNG(void* pokemon) {
  if (xd::modbattle::FairyLocked()) { static int told = 0; if (told++ < 6) std::fprintf(stderr, "[mod battle] Fairy Lock: running away is refused\n"); ServerWork[5] = 0; return 1; }
  const uint8_t r = EscapeNGCheck(pokemon);
  if (r == 2 && xd::rulegen::TrapImmune(pokemon)) {
    if (fightOutPokemonIsJoutaiDataId(pokemon, 0xE) == 1 || fightOutPokemonIsJoutaiDataId(pokemon, 0x16) == 1 || fightOutPokemonIsJoutaiDataId(pokemon, 0x25) == 1) {
      ServerWork[5] = 0;
      return 1;
    }
    return 0;
  }
  return r;
}

void PortXD_Gen4Kaifuku(void) {
  if (Gen4On()) {
    void* atk = fightTargetGetPtrAsNowFightType(0x11, 0);
    if (atk != nullptr && HealBlocked(atk)) {
      Say(kMsgHealBlocked, atk);
      fightSeq_JumpWazaSeq(PortXD_GameAddress(kFailed));
      return;
    }
  }
  WS_KAIFUKU();
}

uint32_t PortXD_Gen4SoubiKind(void* fop) {
  if (Gen4On() && fop != nullptr && EmbargoActive(fop)) return 0;
  return fightOutPokemonGetSoubiItemSoubiDataId(fop);
}

void PortXD_Gen4SetCritical(void* fw, uint32_t value) {
  value = xd::modbattle::CriticalValue(value);
  if (value == 2 && Gen4On()) {
    void* def = fightTargetGetPtrAsNowFightType(0x12, 0);
    if (def != nullptr && LuckyChantOn(def)) value = 1;
  }
  fightWaza_SetCritical(fw, value);
}

static bool PowerTricked(void* pokemon) {
  for (const auto& m : sMons) {
    if (m.mon != nullptr && m.powerTrick && fightOutPokemonGetPokemonPtr(m.mon) == pokemon) return true;
  }
  return false;
}
uint16_t PortXD_Gen4PhyAtk(void* pokemon) {
  if (const uint16_t foul = xd::modbattle::PhyAtkRead(pokemon)) return foul;
  if (sLightBall != nullptr && pokemon == sLightBall) return static_cast<uint16_t>(pokemon_GetPhyAtk(pokemon) * 2u);
  if (Gen4On() && PowerTricked(pokemon)) {
    static int shown = 0;
    if (shown++ < 4) std::fprintf(stderr, "[gen4] Power Trick: Attack read as Defense (%u instead of %u)\n", pokemon_GetPhyDef(pokemon), pokemon_GetPhyAtk(pokemon));
    return pokemon_GetPhyDef(pokemon);
  }
  return pokemon_GetPhyAtk(pokemon);
}
uint16_t PortXD_ModSpeDef(void* pokemon) {
  uint16_t value = xd::modbattle::SpeDefRead(pokemon);
  if (sSoulDewDef != nullptr && pokemon == sSoulDewDef) value = static_cast<uint16_t>(value * 2u / 3u);
  const bool boost = sHeldDefense && pokemon == sHeldDefense &&
                     (sHeldPhysicalDefense || !xd::modbattle::UsesPhysicalDefense(pokemon));
  return boost ? static_cast<uint16_t>(value * 3u / 2u) : value;
}
uint16_t PortXD_Gen4PhyDef(void* pokemon) {
  const uint16_t split = xd::modbattle::PhyDefRead(pokemon);
  uint16_t value = split != 0 ? split : pokemon_GetPhyDef(pokemon);
  if (Gen4On() && PowerTricked(pokemon)) {
    static int shown = 0;
    if (shown++ < 4) std::fprintf(stderr, "[gen4] Power Trick: Defense read as Attack (%u instead of %u)\n", pokemon_GetPhyAtk(pokemon), pokemon_GetPhyDef(pokemon));
    value = pokemon_GetPhyAtk(pokemon);
  }
  if (sNoHalve != nullptr && pokemon == sNoHalve) {
    static int told = 0;
    if (told++ < 6) std::fprintf(stderr, "[rules] gen %d: Explosion / Self-Destruct: Defense not halved (read as %u for the game's own halving)\n", xd::rulegen::Gen(), static_cast<unsigned>(value) * 2u);
    value = static_cast<uint16_t>(value * 2u);
  }
  return sHeldPhysicalDefense && pokemon == sHeldDefense ? static_cast<uint16_t>(value * 3u / 2u) : value;
}

int32_t fightWaza_GetDamage(void* waza);
void fightWaza_SetDamage(void* waza, int32_t value);
uint16_t pokemon_GetHp(void* pokemon);
void PortXD_SturdyAfterLoss(void) {
  if (!Gen4On() || !xd::rulegen::AtLeast(5)) return;
  void* attacker = fightTargetGetPtrAsNowFightType(0x11, 0);
  void* defender = fightTargetGetPtrAsNowFightType(0x12, 0);
  if (attacker == nullptr || defender == nullptr || attacker == defender || fightOutPokemonGetTokuseiDataId(defender) != 5) return;
  const uint16_t atk = fightOutPokemonGetTokuseiDataId(attacker);
  if (atk == 104 || atk == 163 || atk == 164) return;
  if (fightOutPokemonIsJoutaiDataId(defender, 0x14) != 0 || fightOutPokemonIsHpMantan(defender) == 0) return;
  void* waza = fightOutPokemon_GetFightWazaPtr(attacker);
  const int32_t damage = fightWaza_GetDamage(waza);
  const int32_t hp = pokemon_GetHp(fightOutPokemonGetPokemonPtr(defender));
  if (hp > 1 && damage >= hp) {
    fightWaza_SetDamage(waza, hp - 1);
    std::fprintf(stderr, "[rules] gen %d: Sturdy keeps 1 HP from full HP (damage %d -> %d)\n", xd::rulegen::Gen(), damage, hp - 1);
  }
}

int32_t figthOutPokemonGetSoubiItemBuff(void* fop);
extern const uint8_t SoubiItemWazaTypePowUpTbl[34];
int32_t PortXD_ItemBuff(void* fop) {
  const int32_t v = figthOutPokemonGetSoubiItemBuff(fop);
  if (fop == nullptr || !Gen4On()) return v;
  const uint16_t soubi = fightOutPokemonGetSoubiItemSoubiDataId(fop);
  if (v == 10) {
    for (int i = 0; i < 17; i++) {
      if (SoubiItemWazaTypePowUpTbl[i * 2] == soubi) {
        static int told = 0;
        if (told++ < 4) std::fprintf(stderr, "[rules] gen %d: type-boost item %u gives x1.2 (buff 10 -> 20)\n", xd::rulegen::Gen(), static_cast<unsigned>(soubi));
        return 20;
      }
    }
  }
  if (soubi == 1 && fightOutPokemonGetSoubiItemDataId(fop) == 142) {
    const int32_t quarter = pokemon_GetMaxHp(fightOutPokemonGetPokemonPtr(fop)) / 4;
    static int told = 0;
    if (told++ < 4) std::fprintf(stderr, "[rules] gen %d: Sitrus Berry heals a quarter of the maximum HP (%d, not %d)\n", xd::rulegen::Gen(), static_cast<int>(quarter), static_cast<int>(v));
    return quarter;
  }
  if (v == 8 && soubi >= 10 && soubi <= 14 && xd::rulegen::AtLeast(7)) {
    static int told = 0;
    if (told++ < 4) std::fprintf(stderr, "[rules] gen %d: Figy-type berry %u heals half of the maximum HP (buff 8 -> 2), eaten at a quarter\n", xd::rulegen::Gen(), static_cast<unsigned>(soubi));
    return 2;
  }
  return v;
}

int32_t PortXD_Gen4GetHitDamage(void* fw) {
  const int32_t v = fightWaza_GetHitDamage(fw);
  if (Gen4On() && (ServerWork[3] & 0x3F) == 0x26 && fightWaza_GetUseWazaDataId(fw) == kHeadSmash) return v * 3 / 2;
  if (Gen4On() && (ServerWork[3] & 0x3F) == 0xE && fightWaza_GetUseWazaDataId(fw) == 165) {
    if (void* user = fightTargetGetPtrAsNowFightType(0x11, 0)) {
      static int told = 0;
      if (told++ < 10) std::fprintf(stderr, "[rules] gen %d: Struggle recoil is a quarter of the user's max HP (%d, not %d)\n", xd::rulegen::Gen(), static_cast<int>(pokemon_GetMaxHp(fightOutPokemonGetPokemonPtr(user)) / 4), v / 4);
      return pokemon_GetMaxHp(fightOutPokemonGetPokemonPtr(user));
    }
  }
  if (XgFixesOn() && (ServerWork[3] & 0x3F) == 0x26 && XgIs(fightWaza_GetUseWazaDataId(fw), kXgHeadSmash)) {
    static int told = 0;
    if (told++ < 20) std::fprintf(stderr, "[xg fixes] Head Smash: recoil from %d damage: %d (half) instead of %d (a third)\n", v, v * 3 / 2 / 3, v / 3);
    return v * 3 / 2;
  }
  return v;
}

int32_t PortXD_XgDrainHitDamage(void* fw) {
  const int32_t v = fightWaza_GetHitDamage(fw);
  if (XgFixesOn() && XgIs(fightWaza_GetUseWazaDataId(fw), kXgDrainingKiss)) {
    static int told = 0;
    if (told++ < 20) std::fprintf(stderr, "[xg fixes] Draining Kiss: heal from %d damage: %d (3/4) instead of %d (half)\n", v, v * 3 / 2 / 2, v / 2);
    return v * 3 / 2;
  }
  return v;
}

void PortXD_XgFixWazaEnd(void) {
  if (!XgFixesOn()) return;
  XgTick();
  void* atk = fightTargetGetPtrAsNowFightType(0x11, 0);
  if (atk == nullptr || atk != sXgPendingMon) return;
  sXgPendingMon = nullptr;
  const bool failed = fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(atk)) == 0;
  XgSetResult(atk, failed);
  static const bool all = std::getenv("XD_XG_FIX_LOG") != nullptr;
  static int told = 0;
  if (all && told++ < 200)
    std::fprintf(stderr, "[xg fixes] turn %d: move %u ended: %s\n", fightFloor_GetTurnCount(nullptr), fightOutPokemon_GetUseWazaDataId(atk), failed ? "failed" : "worked");
}

void PortXD_Gen4Counter(void) {
  void* atk = Gen4On() ? fightTargetGetPtrAsNowFightType(0x11, 0) : nullptr;
  if (atk != nullptr && fightOutPokemon_GetUseWazaDataId(atk) == kMetalBurst) {
    const int16_t pt = pokemonGetStatus(atk, 0, 0x103, 0), pv = pokemonGetStatus(atk, 0, 0x102, 0);
    const int16_t st = pokemonGetStatus(atk, 0, 0x105, 0), sv = pokemonGetStatus(atk, 0, 0x104, 0);
    const bool special = sv > pv;
    pokemonSetStatus(atk, 0, 0x103, 0, static_cast<uint32_t>(special ? st : pt));
    pokemonSetStatus(atk, 0, 0x102, 0, static_cast<uint32_t>((special ? sv : pv) * 3 / 4));
    std::fprintf(stderr, "[gen4] Metal Burst: %d physical, %d special taken\n", pv, sv);
    WS_COUNTER();
    pokemonSetStatus(atk, 0, 0x103, 0, static_cast<uint32_t>(pt));
    pokemonSetStatus(atk, 0, 0x102, 0, static_cast<uint32_t>(pv));
    return;
  }
  WS_COUNTER();
}

void PortXD_Gen4MoveTexts(void (*add)(void* ctx, uint32_t id, const char* text), void* ctx) {
  if (xd::xg::On()) {
    for (const MoveText& t : kMoveTexts) {
      if (t.id != kMsgBerryAte && t.id != kMsgBerryHeal) continue;
      const char* m = xd::gen4::LangText("message", t.text);
      add(ctx, t.id, m != nullptr ? m : t.text);
    }
    return;
  }
  if (!Gen4On() && !xd::gen4::Loaded()) return;
  for (const MoveText& t : kMoveTexts) {
    const char* m = xd::gen4::LangText("message", t.text);
    add(ctx, t.id, m != nullptr ? m : t.text);
  }
}

void PortXD_Gen4Renzoku(void) {
  const auto* cmd = static_cast<const uint8_t*>(fightSeq_GetWazaSeq());
  const bool fixed = cmd != nullptr && cmd[1] != 0;
  WS_RENZOKU();
  xd::modbattle::NoteMultiHit();
  if (!fixed) {
    void* ash = fightTargetGetPtrAsNowFightType(0x11, 0);
    if (ash != nullptr && fightOutPokemon_GetUseWazaDataId(ash) == 614 && xd::forms::AshGreninja(ash)) {
      fightWaza_SetKaisuu(fightOutPokemon_GetFightWazaPtr(ash), 3);
      std::fprintf(stderr, "[gen57] ability: Battle Bond: Water Shuriken hits 3 times\n");
    }
  }
  if (!fixed && Gen4On()) {
    void* attacker = fightTargetGetPtrAsNowFightType(0x11, 0);
    if (attacker != nullptr && fightOutPokemonGetTokuseiDataId(attacker) == kSkillLink) {
      fightWaza_SetKaisuu(fightOutPokemon_GetFightWazaPtr(attacker), 5);
      std::fprintf(stderr, "[gen4] ability: Skill Link: 5 hits\n");
    }
  }
}

uint32_t PortXD_Gen4WazaZokusei(void* fw);
uint8_t fightSeqFightOutPokemonTokuseiCheckWazaHit(void* attacker, void* defender, uint16_t waza) {
  if (xd::modbattle::Active() && defender != nullptr) {
    uint8_t absorbed = 0;
    if (attacker != nullptr && xd::modbattle::StrongWeatherStopsMove(attacker, waza, PortXD_Gen4WazaZokusei(fightOutPokemon_GetFightWazaPtr(attacker)), &absorbed)) return absorbed;
    if (xd::modbattle::AbsorbHit(attacker, defender, waza, &absorbed)) return absorbed;
  }
  if (Gen4On() && defender != nullptr) {
    uint8_t motor = 0;
    if (xd::gen4::MotorDriveHit(attacker, defender, waza, &motor)) return motor;
    if (xd::gen4::RodDrainHit(attacker, defender, waza, &motor)) return motor;
    xd::gen4::MoldScope mold(attacker, defender);
    const uint16_t ab = fightOutPokemonGetTokuseiDataId(defender);
    if (ab == kLevitate && GravityActive()) {
      fightOutPokemonSetTokuseiDataId(defender, 0);
      const uint8_t r = PortXD_RealTokuseiWazaHit(attacker, defender, waza);
      fightOutPokemonSetTokuseiDataId(defender, kLevitate);
      return r;
    }
    if (ab == kDrySkin) {
      fightOutPokemonSetTokuseiDataId(defender, 11);
      const uint8_t r = PortXD_RealTokuseiWazaHit(attacker, defender, waza);
      fightOutPokemonSetTokuseiDataId(defender, kDrySkin);
      return r;
    }
    if (ab == 10 && waza == 86 && attacker != nullptr && attacker != defender && xd::rulegen::AtLeast(4)) {
      std::fprintf(stderr, "[rules] gen %d: Volt Absorb takes Thunder Wave\n", xd::rulegen::Gen());
      return PortXD_RealTokuseiWazaHit(attacker, defender, 84);
    }
    return PortXD_RealTokuseiWazaHit(attacker, defender, waza);
  }
  return PortXD_RealTokuseiWazaHit(attacker, defender, waza);
}

}

namespace {
const xd::savestate::BytesFeature sStateFeature(
    "gen4_moves",
    [](portstate::Out& o) {
      o.raw(sScripts, sizeof sScripts); o.pod(sInstalled); o.raw(sSides, sizeof sSides); o.pod(sLastMove); o.raw(sMons, sizeof sMons);
      o.pod(sGravityTurn); o.pod(sTrickSetTurn); o.pod(sLastTurn); o.pod(sRoostMon); o.pod(sRoostTurn); o.pod(sRockVictim);
    },
    [](portstate::In& in) {
      in.raw(sScripts, sizeof sScripts); sInstalled = in.pod<bool>(); in.raw(sSides, sizeof sSides); sLastMove = in.pod<uint16_t>(); in.raw(sMons, sizeof sMons);
      sGravityTurn = in.pod<int>(); sTrickSetTurn = in.pod<int>(); sLastTurn = in.pod<int>(); sRoostMon = in.pod<void*>(); sRoostTurn = in.pod<int>(); sRockVictim = in.pod<void*>();
      return in.ok();
    });
}
