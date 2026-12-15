enum Sp : int {
  kSpNone = 0, kSpBestow, kSpPowerSplit, kSpGuardSplit, kSpSimpleBeam, kSpEntrainment, kSpClearSmog, kSpIncinerate, kSpEchoedVoice, kSpTechnoBlast,
  kSpAllyOnly, kSpCelebrate, kSpMagneticFlux, kSpGearUp, kSpLaserFocus, kSpAutotomize, kSpShoreUp, kSpFloralHealing, kSpStrengthSap, kSpBurnUp,
  kSpSparklingAria, kSpSmackDown, kSpTelekinesis,
  kSpFinalGambit, kSpHappyHour, kSpGuardWide, kSpGuardQuick, kSpGuardCrafty, kSpGuardMat, kSpWonderRoom, kSpMagicRoom, kSpTopsy, kSpReflectType,
  kSpElectrify, kSpIonDeluge, kSpPowder, kSpInstruct, kSpSpeedSwap, kSpFusionFlare, kSpFusionBolt, kSpRetaliate, kSpStomping, kSpBelch, kSpThroatChop,
  kSpSpectralThief, kSpSynchronoise, kSpIgnoreAbility, kSpCoreEnforcer, kSpBreakProtect, kSpRevelation,
  kSpAfterYou, kSpQuash, kSpSpotlight, kSpHoldHands, kSpAromaticMist, kSpPollenPuff, kSpFairyLock, kSpPledgeFire, kSpPledgeWater, kSpPledgeGrass,
  kSpCount
};

struct BuiltinMove { const char* name; int sp; bool foe; bool replace = false; };
const BuiltinMove kBuiltin[] = {
  {"Bestow", kSpBestow, true}, {"Power Split", kSpPowerSplit, true}, {"Guard Split", kSpGuardSplit, true}, {"Simple Beam", kSpSimpleBeam, true},
  {"Entrainment", kSpEntrainment, true}, {"Clear Smog", kSpClearSmog, false}, {"Incinerate", kSpIncinerate, false}, {"Echoed Voice", kSpEchoedVoice, false},
  {"Techno Blast", kSpTechnoBlast, false},
  {"After You", kSpAfterYou, true}, {"Quash", kSpQuash, true}, {"Ally Switch", kSpAllyOnly, false}, {"Hold Hands", kSpHoldHands, false},
  {"Spotlight", kSpSpotlight, true}, {"Aromatic Mist", kSpAromaticMist, false}, {"Celebrate", kSpCelebrate, false},
  {"Pollen Puff", kSpPollenPuff, true}, {"Fairy Lock", kSpFairyLock, false}, {"Fire Pledge", kSpPledgeFire, false}, {"Water Pledge", kSpPledgeWater, false},
  {"Grass Pledge", kSpPledgeGrass, false},
  {"Magnetic Flux", kSpMagneticFlux, false, true}, {"Gear Up", kSpGearUp, false, true}, {"Laser Focus", kSpLaserFocus, false}, {"Autotomize", kSpAutotomize, false},
  {"Shore Up", kSpShoreUp, false, true}, {"Floral Healing", kSpFloralHealing, true, true}, {"Strength Sap", kSpStrengthSap, true, true}, {"Burn Up", kSpBurnUp, false},
  {"Sparkling Aria", kSpSparklingAria, false}, {"Smack Down", kSpSmackDown, false}, {"Thousand Arrows", kSpSmackDown, false}, {"Telekinesis", kSpTelekinesis, true},
  {"Final Gambit", kSpFinalGambit, false}, {"Happy Hour", kSpHappyHour, false}, {"Wide Guard", kSpGuardWide, false}, {"Quick Guard", kSpGuardQuick, false},
  {"Crafty Shield", kSpGuardCrafty, false}, {"Mat Block", kSpGuardMat, false}, {"Wonder Room", kSpWonderRoom, false}, {"Magic Room", kSpMagicRoom, false},
  {"Topsy-Turvy", kSpTopsy, true}, {"Reflect Type", kSpReflectType, true}, {"Electrify", kSpElectrify, true}, {"Ion Deluge", kSpIonDeluge, false},
  {"Powder", kSpPowder, true}, {"Instruct", kSpInstruct, true}, {"Speed Swap", kSpSpeedSwap, true}, {"Fusion Flare", kSpFusionFlare, false},
  {"Fusion Bolt", kSpFusionBolt, false}, {"Retaliate", kSpRetaliate, false}, {"Stomping Tantrum", kSpStomping, false}, {"Belch", kSpBelch, false},
  {"Throat Chop", kSpThroatChop, false}, {"Spectral Thief", kSpSpectralThief, false}, {"Synchronoise", kSpSynchronoise, false},
  {"Moongeist Beam", kSpIgnoreAbility, false}, {"Sunsteel Strike", kSpIgnoreAbility, false}, {"Core Enforcer", kSpCoreEnforcer, false},
  {"Phantom Force", kSpBreakProtect, false}, {"Hyperspace Hole", kSpBreakProtect, false}, {"Revelation Dance", kSpRevelation, false},
};

const char* const kSpText[kSpCount] = {
  "", "{name} received {0E} from {0D}!", "{name} shared its power with the target!", "{name} shared its guard with the target!", "{name} acquired Simple!",
  "{name} acquired {0E}!", "{name}'s stat changes were removed!", "{name}'s {0E} was burned up!", "", "",
  "", "Congratulations, {0E}!", "", "", "{name} concentrated intensely!", "{name} became nimble!", "", "", "", "{name} burned itself out!",
  "{name}'s burn was healed!", "{name} fell straight down!", "{name} was hurled into the air!",
  "", "Everyone is caught up in the happy atmosphere!", "Wide Guard protected {name}'s team!", "Quick Guard protected {name}'s team!", "Crafty Shield protected {name}'s team!", "",
  "It created a bizarre area in which Defense and Sp. Def stats are swapped!", "It created a bizarre area in which Pokemon's held items lose their effects!",
  "{name}'s stat changes were all reversed!", "{name}'s type changed to match {0D}'s!", "{name}'s moves have been electrified!",
  "A deluge of ions showers the battlefield!", "{name} is covered in powder!", "{name} followed {0D}'s instructions!", "{name} switched Speed with its target!",
  "", "", "", "", "", "The effects of Throat Chop prevent {name} from using certain moves!", "{name} stole the target's stat boosts!", "", "",
  "{name}'s ability was suppressed!", "", "",
  "{name} took the kind offer!", "{name}'s move was postponed!", "{name} became the center of attention!", "{name} and {0D} are holding hands!", "", "",
  "No one will be able to run away during the next turn!", "", "", "",
};
const char* const kPledgeStart[3] = {"A sea of fire enveloped {name}'s side!", "A rainbow appeared in the sky over {name}'s side!", "A swamp enveloped {name}'s side!"};
const char* const kPledgeEnd[3] = {"The sea of fire around {name}'s side disappeared!", "The rainbow over {name}'s side disappeared!", "The swamp around {name}'s side disappeared!"};
const char kPledgeHurt[] = "{name} was hurt by the sea of fire!";
const char kPledgeWait[] = "{name} is waiting for {0D}'s move...";
const char kPledgeJoin[] = "The two moves have become one! It's a combined move!";
const char kNoEffectOn[] = "It doesn't affect {name}...";
int sMsgPledgeStart[3], sMsgPledgeEnd[3], sMsgPledgeWait = -1, sMsgPledgeJoin = -1, sMsgNoEffectOn = -1;
xb::Block sPledgeHurt;
const char kWonderEnd[] = "Wonder Room wore off, and Defense and Sp. Def stats returned to normal!";
const char kMagicEnd[] = "Magic Room wore off, and held items' effects returned to normal!";
const char kPowderBurst[] = "When the flame touched the powder on the Pokemon, it exploded!";
const char kBeakHeat[] = "{name} started heating up its beak!";
const char kGambitHurt[] = "{name} was hurt!";
int sMsgCelebratePlain = -1;
const char kCelebratePlain[] = "Congratulations!";
int sMsgWonderEnd = -1, sMsgMagicEnd = -1, sMsgBeakHeat = -1;
xb::Block sPowderHurt, sGambitHurt;
const char kTelekinesisEnd[] = "{name} was freed from the telekinesis!";
const char kHealWords[] = "{name} regained health!";
int sMsgTeleEnd = -1;
xb::Block sMvHeal;
int sSpMsg[kSpCount];

std::set<int> sAbNoEntrainFrom, sAbNoEntrainTo, sAbCantSuppress;
int sAbSimple = -1, sAbTruant = -1;

struct SplitStats { void* pk = nullptr; int atk = 0, def = 0, spa = 0, spd = 0; };
SplitStats sSplit[8];
struct MvMon {
  void* fop = nullptr; int laser = -10; int weightLoss = 0; bool smacked = false; int teleEnd = -10;
  int electrify = -10, powder = -10, throat = -10;
  bool minimized = false, lastFailed = false, stoleStages = false;
  int movedTurn = -10, lastMove = 0, gambitHp = 0, spdBase = 0, spdSwap = 0;
};
MvMon sMvMon[16];
MvMon* MvMonOf(void* fop, bool make) {
  if (fop == nullptr) return nullptr;
  for (auto& m : sMvMon) if (m.fop == fop) return &m;
  if (!make) return nullptr;
  for (auto& m : sMvMon) if (m.fop == nullptr) { m = MvMon(); m.fop = fop; return &m; }
  return nullptr;
}
bool Lifted(void* fop) { const MvMon* m = MvMonOf(fop, false); return m != nullptr && m->teleEnd >= sLastTurn; }
int sEchoTurn = -10, sEchoMult = 0;
int sWonderEnd = -10, sMagicEnd = -10, sIonTurn = -10;
int sFaintTurn[2] = {-10, -10};
int sFusionTurn = -10, sFusionLast = 0; bool sFusionDouble = false;
std::set<void*> sAteBerry, sFaintSeen;
bool sBeakMsgPending = false; void* sBeakMon = nullptr;
void* sInstructTarget = nullptr; void* sInstructUser = nullptr;
std::set<int> sNoInstruct;
std::set<int> sMinimizeMoves;
int sMoveMinimize = -1;
bool sSpecialFailed = false;
int sLockStart = -10; bool sLockOn = false;
struct PledgeWait { void* first = nullptr; uint16_t move = 0; int turn = -10; } sPledgeWait;
int sPledgeCombo = 0;
void* sPledgeSecond = nullptr;
int sSeaEnd[2] = {-10, -10}, sRainbowEnd[2] = {-10, -10}, sSwampEnd[2] = {-10, -10};

SplitStats* SplitOf(void* pk, bool make) {
  if (pk == nullptr) return nullptr;
  for (auto& s : sSplit) if (s.pk == pk) return &s;
  if (!make) return nullptr;
  for (auto& s : sSplit) if (s.pk == nullptr) { s = SplitStats(); s.pk = pk; return &s; }
  return nullptr;
}
void MvForget(void* fop) {
  void* pk = fightOutPokemonGetPokemonPtr(fop);
  if (SplitStats* s = SplitOf(pk, false)) *s = SplitStats();
  if (MvMon* m = MvMonOf(fop, false)) *m = MvMon();
}
void MvResetBattle() {
  for (auto& s : sSplit) s = SplitStats();
  for (auto& m : sMvMon) m = MvMon();
  sEchoTurn = -10; sEchoMult = 0;
  sWonderEnd = sMagicEnd = -10; sIonTurn = -10; sFaintTurn[0] = sFaintTurn[1] = -10; sFusionTurn = -10; sFusionLast = 0; sFusionDouble = false;
  sAteBerry.clear(); sFaintSeen.clear(); sBeakMsgPending = false; sInstructTarget = sInstructUser = nullptr;
  sLockStart = -10; sLockOn = false; sPledgeWait = PledgeWait(); sPledgeCombo = 0; sPledgeSecond = nullptr;
  for (int i = 0; i < 2; i++) sSeaEnd[i] = sRainbowEnd[i] = sSwampEnd[i] = -10;
}

int SplitRead(void* pokemon, int which) {
  const SplitStats* s = SplitOf(pokemon, false);
  if (s == nullptr) return 0;
  const int v = which == 0 ? s->atk : which == 1 ? s->def : which == 2 ? s->spa : s->spd;
  static int told = 0;
  if (v != 0 && told++ < 6) Log("a shared stat is read by the damage question: ", std::string(which == 0 ? "Attack " : which == 1 ? "Defense " : which == 2 ? "Sp. Atk " : "Sp. Def ") + std::to_string(v));
  return v;
}

int RawAbility(void* fop) {
  sRawAbility = true;
  const int id = fightOutPokemonGetTokuseiDataId(fop);
  sRawAbility = false;
  return id;
}
bool HasSubstitute(void* fop) { return fightOutPokemonIsJoutaiDataId(fop, 0x14) == 1; }

extern "C" void* fightFloor_GetFightOutPokemonPtrAry(void* floor, uint16_t i);
extern "C" uint8_t fightOutPokemon_GetSuccessCnt(void* fop);
extern "C" void fightOutPokemon_SetSuccessCnt(void* fop, uint8_t value);
extern "C" uint16_t fightOutPokemon_GetLastUseWazaDataId(void* fop);
extern "C" uint8_t pokemon_GetPokemonWazaPp(void* pokemon, uint32_t slot);
extern "C" uint16_t pokemon_GetPokemonWazaDataId(void* pokemon, uint32_t slot);
extern "C" uint8_t fightOutPokemon_GetTameWazaFlag(void* fop);
extern "C" void fightFloor_SetfightoutPokemonPtrAryPtr(void* floor, void** ary);
extern "C" void* fightOutPokemon_GetFightActionBuffPtr(void* fop);
extern "C" uint8_t fightActionCheckValid(void* action);
extern "C" uint16_t fightActionGetKindDataId(void* action);
extern "C" uint8_t fightOutPokemon_GetFightActionFlag(void* fop);
extern "C" void* fightTypeDataBiosGetPtr(uint16_t type);
extern "C" uint8_t fightTypeDataBiosGetFightoutPokemonNum(void* data);
extern "C" uint8_t fightSideCheckWriteJoutaiDataId(void* side, uint32_t id);
extern "C" void fightSideWriteJoutaiDataId(void* side, uint32_t id, uint32_t value);
extern "C" uint16_t fightTargetGetTragetPtrToRelativeHostSideFightTargetId(void* target, uint16_t type);
using SideFn = void* (*)(uint32_t, void*);
bool MvDouble() { return fightTypeDataBiosGetFightoutPokemonNum(fightTypeDataBiosGetPtr(fightFloor_GetFightType(0))) >= 2; }
void* MvAllyOf(void* fop) {
  if (fop == nullptr || !MvDouble()) return nullptr;
  void* a = reinterpret_cast<SideFn>(&fightTargetGetPtrAsNowFightType)(0xE, fop);
  return a != nullptr && a != fop && Alive(a) && OnPlayersSide(a) == OnPlayersSide(fop) ? a : nullptr;
}
bool MvIsAllyTarget(void* user, void* target) { return user != nullptr && target != nullptr && target != user && MvAllyOf(user) == target; }
bool MvNotMoved(void* fop) {
  if (!Alive(fop)) return false;
  void* act = fightOutPokemon_GetFightActionBuffPtr(fop);
  return act != nullptr && fightActionCheckValid(act) != 0 && fightActionGetKindDataId(act) != 8 && fightOutPokemon_GetFightActionFlag(fop) == 0;
}
void MvPlaceAfter(void* who, void* after) {
  void* old[8]; void* ary[8] = {};
  for (int i = 0; i < 8; i++) old[i] = fightFloor_GetFightOutPokemonPtrAry(nullptr, static_cast<uint16_t>(i));
  int n = 0;
  for (int i = 0; i < 8; i++) if (old[i] != nullptr && old[i] != who) ary[n++] = old[i];
  int at = n;
  if (after != nullptr) for (int i = 0; i < n; i++) if (ary[i] == after) { at = i + 1; break; }
  for (int i = n; i > at; i--) ary[i] = ary[i - 1];
  ary[at] = who;
  fightFloor_SetfightoutPokemonPtrAryPtr(nullptr, ary);
  std::string order;
  for (int i = 0; i < 8; i++) if (ary[i] != nullptr) order += std::string(order.empty() ? "" : ", ") + NickText(ary[i]);
  Log("turn order changed: ", order);
}
bool MvSharedGuard(uint16_t move) {
  const auto it = sMoves.find(move);
  return it != sMoves.end() && (it->second->special == kSpGuardWide || it->second->special == kSpGuardQuick);
}
bool GuardRoll(void* user) {
  static const uint16_t table[4] = {0xFFFF, 0x7FFF, 0x3FFF, 0x1FFF};
  if (user == nullptr) return true;
  const uint16_t last = fightOutPokemon_GetLastUseWazaDataId(user);
  int cnt = fightOutPokemon_GetSuccessCnt(user);
  if (last != 0xB6 && last != 0xC5 && last != 0xCB && !MvSharedGuard(last)) cnt = 0;
  const bool lastMover = fightFloorIsLastActionFightOutPokemon(nullptr) == 1;
  const uint32_t roll = HSD_Rand();
  if (table[cnt] > roll && !lastMover) {
    fightOutPokemon_SetSuccessCnt(user, static_cast<uint8_t>(std::min(3, cnt + 1)));
    Log("a guard move: the roll passes, consecutive uses before: ", std::to_string(cnt));
    return false;
  }
  fightOutPokemon_SetSuccessCnt(user, 0);
  Log("a guard move: the roll fails, consecutive uses before: ", std::to_string(cnt));
  return true;
}
int PledgeKind(uint16_t move) {
  const auto it = sMoves.find(move);
  if (it == sMoves.end()) return -1;
  const int sp = it->second->special;
  return sp >= kSpPledgeFire && sp <= kSpPledgeGrass ? sp - kSpPledgeFire : -1;
}
int PledgeCombo(int a, int b) { const int m = (1 << a) | (1 << b); return m == 5 ? 1 : m == 3 ? 2 : m == 6 ? 3 : 0; }
int PledgeType(int combo) { return combo == 1 ? 10 : combo == 2 ? 11 : 12; }

void SayWith(int msg, void* about, void* other, const uint16_t* word) {
  if (msg < 0) return;
  fightMsgctrlSetValue(0xD, reinterpret_cast<uintptr_t>(other != nullptr ? fightOutPokemonGetNamePtr(other) : nullptr));
  fightMsgctrlSetValue(0xE, reinterpret_cast<uintptr_t>(word));
  Say(msg, about);
}
const uint16_t* ItemWord(uint16_t item) {
  void* data = item != 0 ? itemDataBiosGetPtr(item) : nullptr;
  return data != nullptr ? GSmsgGetGSchar(itemDataBiosGetName(data)) : nullptr;
}
const uint16_t* AbilityWord(int ability) {
  void* data = ability > 0 ? pokemonTokuseiDataBiosGetPtr(static_cast<uint16_t>(ability)) : nullptr;
  return data != nullptr ? GSmsgGetGSchar(pokemonTokuseiDataBiosGetName(data)) : nullptr;
}

int StageGet(void* fop, int i) {
  auto* p = static_cast<uint8_t*>(fop);
  switch (i) {
  case 0: return fightOutPokemonBiosGetAbicntPhyAtk(p); case 1: return fightOutPokemonBiosGetAbicntPhyDef(p); case 2: return fightOutPokemonBiosGetAbicntSpeAtk(p);
  case 3: return fightOutPokemonBiosGetAbicntSpeDef(p); case 4: return fightOutPokemonBiosGetAbicntNimbleness(p); case 5: return fightOutPokemonBiosGetAbicntAverage(p);
  default: return fightOutPokemonBiosGetAbicntAvoid(p);
  }
}
void StageSet(void* fop, int i, int v) {
  auto* p = static_cast<uint8_t*>(fop);
  v = std::max(0, std::min(12, v));
  switch (i) {
  case 0: fightOutPokemonBiosSetAbicntPhyAtk(p, static_cast<uint8_t>(v)); break; case 1: fightOutPokemonBiosSetAbicntPhyDef(p, static_cast<uint8_t>(v)); break;
  case 2: fightOutPokemonBiosSetAbicntSpeAtk(p, static_cast<uint8_t>(v)); break; case 3: fightOutPokemonBiosSetAbicntSpeDef(p, static_cast<uint8_t>(v)); break;
  case 4: fightOutPokemonBiosSetAbicntNimbleness(p, static_cast<uint8_t>(v)); break; case 5: fightOutPokemonBiosSetAbicntAverage(p, static_cast<uint8_t>(v)); break;
  default: fightOutPokemonBiosSetAbicntAvoid(p, static_cast<uint8_t>(v)); break;
  }
}
bool ShareType(void* a, void* b) {
  for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
    const int x = fightOutPokemonGetZokuseiDataId(a, static_cast<uint8_t>(i)), y = fightOutPokemonGetZokuseiDataId(b, static_cast<uint8_t>(j));
    if (x == y && x != 9) return true;
  }
  return false;
}
void* AnyAlive() { for (auto& m : sMvMon) if (m.fop != nullptr && Alive(m.fop)) return m.fop; for (auto& m : sMons) if (m.fop != nullptr && Alive(m.fop)) return m.fop; return nullptr; }

bool SpecialFails(int sp, void* user, void* target) {
  switch (sp) {
  case kSpBestow:
    return user == nullptr || target == nullptr || fightOutPokemonGetSoubiItemDataId(user) == 0 || fightOutPokemonGetSoubiItemDataId(target) != 0;
  case kSpSimpleBeam: {
    if (target == nullptr || HasSubstitute(target)) return true;
    const int ab = RawAbility(target);
    return ab == sAbSimple || ab == sAbTruant || sAbCantSuppress.count(ab) != 0;
  }
  case kSpEntrainment: {
    if (user == nullptr || target == nullptr) return true;
    const int mine = RawAbility(user), theirs = RawAbility(target);
    return mine == theirs || mine == 0 || sAbNoEntrainFrom.count(mine) != 0 || sAbNoEntrainTo.count(theirs) != 0 || theirs == sAbTruant || sAbCantSuppress.count(theirs) != 0;
  }
  case kSpAllyOnly: return true;
  case kSpAfterYou: case kSpQuash: return !MvDouble() || user == nullptr || target == nullptr || target == user || !MvNotMoved(target);
  case kSpSpotlight: return !MvDouble() || user == nullptr || target == nullptr || target == user || !Alive(target);
  case kSpHoldHands: case kSpAromaticMist: return !MvIsAllyTarget(user, target);
  case kSpMagneticFlux: case kSpGearUp: { const int ab = RawAbility(user); return ab != 57 && ab != 58; }
  case kSpFloralHealing: return target == nullptr || fightOutPokemonIsHpMantan(target) != 0;
  case kSpShoreUp: return user == nullptr || fightOutPokemonIsHpMantan(user) != 0;
  case kSpStrengthSap: return target == nullptr || fightOutPokemonBiosGetAbicntPhyAtk(static_cast<uint8_t*>(target)) <= 0;
  case kSpBurnUp: return user == nullptr || !HasType(user, 10);
  case kSpTelekinesis: { const MvMon* m = MvMonOf(target, false); return target == nullptr || Lifted(target) || (m != nullptr && m->smacked); }
  case kSpGuardWide: case kSpGuardQuick: return GuardRoll(user);
  case kSpGuardCrafty: return user == nullptr || fightFloorIsLastActionFightOutPokemon(nullptr) == 1;
  case kSpBelch: { void* pk = user != nullptr ? fightOutPokemonGetPokemonPtr(user) : nullptr; return pk == nullptr || sAteBerry.count(pk) == 0; }
  case kSpTopsy: { if (target == nullptr) return true; for (int i = 0; i < 7; i++) if (StageGet(target, i) != 6) return false; return true; }
  case kSpReflectType: return target == nullptr || user == nullptr;
  case kSpElectrify: { const MvMon* m = MvMonOf(target, false); return target == nullptr || (m != nullptr && m->movedTurn == sLastTurn); }
  case kSpPowder: { const MvMon* m = MvMonOf(target, false); return target == nullptr || (m != nullptr && m->powder == sLastTurn); }
  case kSpInstruct: {
    const MvMon* m = MvMonOf(target, false);
    if (target == nullptr || m == nullptr || m->lastMove == 0) return true;
    if (sNoInstruct.count(m->lastMove) != 0) return true;
    const auto it = sMoves.find(m->lastMove);
    if (it != sMoves.end() && (it->second->special == kSpInstruct || it->second->chargeDonor != 0)) return true;
    void* pk = fightOutPokemonGetPokemonPtr(target);
    for (uint32_t i = 0; pk != nullptr && i < 4; i++) if (pokemon_GetPokemonWazaDataId(pk, i) == m->lastMove) return pokemon_GetPokemonWazaPp(pk, i) == 0;
    return false;
  }
  case kSpSpeedSwap: return target == nullptr || user == nullptr;
  case kSpSynchronoise: return target == nullptr || user == nullptr;
  default: return false;
  }
}

void RunSpecial(int sp, const Run& run) {
  void* user = run.user;
  void* target = run.other;
  switch (sp) {
  case kSpBestow: {
    if (SpecialFails(sp, user, target)) return;
    const uint16_t item = fightOutPokemonGetSoubiItemDataId(user);
    fightOutPokemonDoItemSoubi(user, 0, 0, 0);
    fightOutPokemonDoItemSoubi(target, item, 1, 0);
    Log("Bestow: the user's item goes to the target: item ", std::to_string(item));
    SayWith(sSpMsg[sp], target, user, ItemWord(item));
    break;
  }
  case kSpPowerSplit: case kSpGuardSplit: {
    void* pu = fightOutPokemonGetPokemonPtr(user);
    void* pt = fightOutPokemonGetPokemonPtr(target);
    SplitStats* su = SplitOf(pu, true);
    SplitStats* st = SplitOf(pt, true);
    if (su == nullptr || st == nullptr) return;
    auto eff = [](SplitStats* s, void* pk, int which) {
      const int shared = which == 0 ? s->atk : which == 1 ? s->def : which == 2 ? s->spa : s->spd;
      return shared != 0 ? shared : static_cast<int>(which == 0 ? pokemon_GetPhyAtk(pk) : which == 1 ? pokemon_GetPhyDef(pk) : which == 2 ? pokemon_GetSpeAtk(pk) : pokemon_GetSpeDef(pk));
    };
    const int first = sp == kSpPowerSplit ? 0 : 1;
    const int second = sp == kSpPowerSplit ? 2 : 3;
    for (int which : {first, second}) {
      const int mine = eff(su, pu, which), theirs = eff(st, pt, which);
      const int avg = (mine + theirs) / 2;
      (which == 0 ? su->atk : which == 1 ? su->def : which == 2 ? su->spa : su->spd) = avg;
      (which == 0 ? st->atk : which == 1 ? st->def : which == 2 ? st->spa : st->spd) = avg;
      Log(sp == kSpPowerSplit ? "Power split: " : "Guard split: ", std::string(which == 0 ? "Attack " : which == 1 ? "Defense " : which == 2 ? "Sp. Atk " : "Sp. Def ") + std::to_string(mine) + " and " + std::to_string(theirs) + " average to " + std::to_string(avg));
    }
    Log(sp == kSpPowerSplit ? "Power Split: Attack and Sp. Atk averaged: " : "Guard Split: Defense and Sp. Def averaged: ",
        std::to_string(su->atk + su->def) + " / " + std::to_string(su->spa + su->spd));
    SayWith(sSpMsg[sp], user, target, nullptr);
    break;
  }
  case kSpSimpleBeam: {
    if (SpecialFails(sp, user, target)) return;
    fightOutPokemonSetTokuseiDataId(target, static_cast<uint16_t>(sAbSimple));
    Log("Simple Beam: the target's ability becomes Simple", RawAbility(target) == sAbSimple ? "" : " (NOT CHANGED)");
    SayWith(sSpMsg[sp], target, user, nullptr);
    break;
  }
  case kSpEntrainment: {
    if (SpecialFails(sp, user, target)) return;
    const int mine = RawAbility(user);
    fightOutPokemonSetTokuseiDataId(target, static_cast<uint16_t>(mine));
    Log("Entrainment: the target's ability becomes the user's: ", std::to_string(mine) + (RawAbility(target) == mine ? ", the target now has it" : " (NOT CHANGED)"));
    SayWith(sSpMsg[sp], target, user, AbilityWord(mine));
    break;
  }
  case kSpClearSmog: {
    if (target == nullptr || !Alive(target) || HasSubstitute(target)) { Log("Clear Smog: nothing to clear (no target, fainted or behind a Substitute)", ""); return; }
    auto* p = static_cast<uint8_t*>(target);
    const int atkBefore = fightOutPokemonBiosGetAbicntPhyAtk(p);
    fightOutPokemonBiosSetAbicntPhyAtk(p, 6); fightOutPokemonBiosSetAbicntPhyDef(p, 6); fightOutPokemonBiosSetAbicntSpeAtk(p, 6);
    fightOutPokemonBiosSetAbicntSpeDef(p, 6); fightOutPokemonBiosSetAbicntNimbleness(p, 6); fightOutPokemonBiosSetAbicntAverage(p, 6);
    fightOutPokemonBiosSetAbicntAvoid(p, 6);
    Log("Clear Smog: the target's stat changes are gone, Attack stage was ", std::to_string(atkBefore));
    SayWith(sSpMsg[sp], target, user, nullptr);
    break;
  }
  case kSpIncinerate: {
    if (target == nullptr || !Alive(target) || HasSubstitute(target)) return;
    const uint16_t item = fightOutPokemonGetSoubiItemDataId(target);
    if (!IsBerry(item) || RawAbility(target) == 60) return;
    fightOutPokemonDoItemSoubi(target, 0, 0, 0);
    Log("Incinerate: the target's berry is burned up: item ", std::to_string(item));
    SayWith(sSpMsg[sp], target, user, ItemWord(item));
    break;
  }
  case kSpCelebrate: Log("Celebrate: congratulations", ""); break;
  case kSpMagneticFlux: ChangeStat(user, 2, 1); ChangeStat(user, 5, 1); Log("Magnetic Flux: Defense and Sp. Def up for a Plus / Minus user", ""); break;
  case kSpGearUp: ChangeStat(user, 1, 1); ChangeStat(user, 4, 1); Log("Gear Up: Attack and Sp. Atk up for a Plus / Minus user", ""); break;
  case kSpLaserFocus: { MvMon* m = MvMonOf(user, true); if (m != nullptr) m->laser = sLastTurn; Log("Laser Focus: the user's next move is a critical hit, turn ", std::to_string(sLastTurn + 1)); break; }
  case kSpAutotomize: { MvMon* m = MvMonOf(user, true); if (m != nullptr) m->weightLoss += 1000; Log("Autotomize: the user is 100 kg lighter: weight now ", std::to_string(WeightOf(user))); break; }
  case kSpShoreUp: case kSpFloralHealing: {
    void* who = sp == kSpShoreUp ? user : target;
    if (who == nullptr || fightOutPokemonIsHpMantan(who) != 0) return;
    const bool boosted = sp == kSpShoreUp ? Weather() == 3 : TerrainNow() == 1;
    const auto it = sBlockScript.find(&sMvHeal);
    Log(sp == kSpShoreUp ? "Shore Up: heals " : "Floral Healing: heals ", boosted ? "two thirds" : "half");
    HealWith(who, HealAmount(who, boosted ? 667 : 500), it == sBlockScript.end() ? -1 : it->second, false);
    return;
  }
  case kSpStrengthSap: {
    if (target == nullptr || !Alive(target)) return;
    auto* tp = static_cast<uint8_t*>(target);
    const int stage = fightOutPokemonBiosGetAbicntPhyAtk(tp) - 6;
    int atk = pokemon_GetPhyAtk(fightOutPokemonGetPokemonPtr(target));
    atk = stage >= 0 ? atk * (2 + stage) / 2 : atk * 2 / (2 - stage);
    const auto it = sBlockScript.find(&sMvHeal);
    Log("Strength Sap: heals as much as the target's Attack: ", std::to_string(atk));
    if (fightOutPokemonIsHpMantan(user) == 0) HealWith(user, static_cast<uint32_t>(std::max(1, atk)), it == sBlockScript.end() ? -1 : it->second, false);
    ChangeStat(target, 1, -1);
    return;
  }
  case kSpBurnUp: {
    if (!Alive(user)) return;
    const int t0 = fightOutPokemonGetZokuseiDataId(user, 0), t1 = fightOutPokemonGetZokuseiDataId(user, 1);
    Mon& um = MonOf(user);
    um.type = t0 == 10 ? (t1 != 10 && t1 != 9 ? t1 : 9) : t0;
    Log("Burn Up: the user loses its Fire type, now type ", std::to_string(um.type));
    break;
  }
  case kSpSparklingAria: {
    if (target == nullptr || !Alive(target) || fightOutPokemonIsJoutaiDataId(target, 6) == 0) { Log("Sparkling Aria: the target is not burned (nothing to heal)", ""); return; }
    fightOutPokemonInitJoutaiDataId(target, 6);
    Log("Sparkling Aria: the target's burn is healed", "");
    SayWith(sSpMsg[sp], target, user, nullptr);
    return;
  }
  case kSpSmackDown: {
    if (target == nullptr || !Alive(target)) return;
    MvMon* m = MvMonOf(target, true);
    if (m == nullptr) return;
    m->smacked = true; m->teleEnd = -10;
    Log("Smack Down / Thousand Arrows: the target is grounded", "");
    SayWith(sSpMsg[sp], target, user, nullptr);
    return;
  }
  case kSpTelekinesis: {
    MvMon* m = MvMonOf(target, true);
    if (m == nullptr) return;
    m->teleEnd = sLastTurn + 2;
    Log("Telekinesis: the target is in the air for three turns", "");
    SayWith(sSpMsg[sp], target, user, nullptr);
    return;
  }
  case kSpAfterYou: MvPlaceAfter(target, user); Log("After You: the target moves next", ""); SayWith(sSpMsg[sp], target, user, nullptr); return;
  case kSpQuash: MvPlaceAfter(target, nullptr); Log("Quash: the target moves last", ""); SayWith(sSpMsg[sp], target, user, nullptr); return;
  case kSpSpotlight: {
    void* side = reinterpret_cast<SideFn>(&fightTargetGetPtrAsNowFightType)(2, target);
    if (fightSideCheckWriteJoutaiDataId(side, 0x4D) == 2) fightSideWriteJoutaiDataId(side, 0x4D, fightTargetGetTragetPtrToRelativeHostSideFightTargetId(target, fightFloor_GetFightType(0)));
    Log("Spotlight: the target is the center of attention", "");
    SayWith(sSpMsg[sp], target, user, nullptr);
    return;
  }
  case kSpHoldHands: Log("Hold Hands: the user and its partner hold hands", ""); SayWith(sSpMsg[sp], user, target, nullptr); return;
  case kSpAromaticMist: ChangeStat(target, 5, 1); Log("Aromatic Mist: the partner's Sp. Def goes up", ""); return;
  case kSpPollenPuff: {
    if (!MvIsAllyTarget(user, target)) return;
    if (fightOutPokemonIsHpMantan(target) != 0) { Log("Pollen Puff: the partner has full HP", ""); Say(sMsgNoEffectOn, target); return; }
    const auto it = sBlockScript.find(&sMvHeal);
    Log("Pollen Puff: heals the partner by half", "");
    HealWith(target, HealAmount(target, 500), it == sBlockScript.end() ? -1 : it->second, false);
    return;
  }
  case kSpFairyLock: sLockStart = sLastTurn; Log("Fairy Lock: nobody can switch or run away next turn", ""); SayWith(sSpMsg[sp], user, user, nullptr); return;
  case kSpPledgeFire: case kSpPledgeWater: case kSpPledgeGrass: {
    if (sPledgeCombo == 0 || user != sPledgeSecond) return;
    const int mine = OnPlayersSide(user) ? 0 : 1;
    if (sPledgeCombo == 1) { sSeaEnd[1 - mine] = sLastTurn + 3; Say(sMsgPledgeStart[0], target != nullptr ? target : user); Log("Pledges: a sea of fire on the foes' side", ""); }
    else if (sPledgeCombo == 2) { sRainbowEnd[mine] = sLastTurn + 3; Say(sMsgPledgeStart[1], user); Log("Pledges: a rainbow on the user's side", ""); }
    else { sSwampEnd[1 - mine] = sLastTurn + 3; Say(sMsgPledgeStart[2], target != nullptr ? target : user); Log("Pledges: a swamp on the foes' side", ""); }
    return;
  }
  case kSpFinalGambit: {
    if (!Alive(user)) return;
    const auto it = sBlockScript.find(&sGambitHurt);
    void* pk = fightOutPokemonGetPokemonPtr(user);
    Log("Final Gambit: the user faints after dealing its HP: ", std::to_string(pk != nullptr ? pokemon_GetHp(pk) : 0));
    if (pk != nullptr) HurtWith(user, pokemon_GetHp(pk), it == sBlockScript.end() ? -1 : it->second, false);
    return;
  }
  case kSpHappyHour: {
    void* tr = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(nullptr, user);
    if (tr != nullptr && OnPlayersSide(user)) { fightTrainer_SetOkaneBai(tr, 2); Log("Happy Hour: the prize money is doubled", ""); }
    else Log("Happy Hour: the foe's side used it: nothing to double", "");
    break;
  }
  case kSpGuardWide: case kSpGuardQuick: case kSpGuardCrafty: {
    if (sp == kSpGuardCrafty && SpecialFails(sp, user, target)) { Log("a guard move: it fails (the user moves last)", ""); return; }
    if (fightOutPokemonCheckWriteJoutaiDataId(user, 0x2B) == 2) fightOutPokemonWriteJoutaiDataId(user, 0x2B, 0);
    Log("a guard move: the user is protected from the moves of its kind: state ", std::to_string(static_cast<int>(fightOutPokemonIsJoutaiDataId(user, 0x2B))));
    SayWith(sSpMsg[sp], user, user, nullptr);
    return;
  }
  case kSpWonderRoom: case kSpMagicRoom: {
    int& end = sp == kSpWonderRoom ? sWonderEnd : sMagicEnd;
    const char* name = sp == kSpWonderRoom ? "Wonder Room" : "Magic Room";
    if (end >= sLastTurn) { end = -10; Log(name, ": used again, it ends"); Say(sp == kSpWonderRoom ? sMsgWonderEnd : sMsgMagicEnd, user); return; }
    end = sLastTurn + 4;
    Log(name, ": five turns, counting this one");
    break;
  }
  case kSpTopsy: {
    if (target == nullptr) return;
    for (int i = 0; i < 7; i++) StageSet(target, i, 12 - StageGet(target, i));
    Log("Topsy-Turvy: the target's stat changes are reversed", "");
    SayWith(sSpMsg[sp], target, user, nullptr);
    return;
  }
  case kSpReflectType: {
    if (target == nullptr || user == nullptr) return;
    const int t0 = PortXD_Gen4GetType(target, 0), t1 = PortXD_Gen4GetType(target, 1);
    Mon& um = MonOf(user);
    um.type = t0; um.type2 = t1 != t0 && t1 != 9 ? t1 : -1;
    Log("Reflect Type: the user's types are the target's: ", std::to_string(um.type) + " / " + std::to_string(um.type2));
    SayWith(sSpMsg[sp], user, target, nullptr);
    return;
  }
  case kSpElectrify: { MvMon* m = MvMonOf(target, true); if (m == nullptr) return; m->electrify = sLastTurn; Log("Electrify: the target's move this turn is Electric", ""); SayWith(sSpMsg[sp], target, user, nullptr); return; }
  case kSpIonDeluge: sIonTurn = sLastTurn; Log("Ion Deluge: Normal moves are Electric for the rest of the turn", ""); SayWith(sSpMsg[sp], user, user, nullptr); return;
  case kSpPowder: { MvMon* m = MvMonOf(target, true); if (m == nullptr) return; m->powder = sLastTurn; Log("Powder: the target's Fire move this turn fails and hurts it", ""); SayWith(sSpMsg[sp], target, user, nullptr); return; }
  case kSpInstruct: {
    sInstructTarget = target; sInstructUser = user;
    Log("Instruct: the target will use its last move again: ", std::to_string(MvMonOf(target, false) != nullptr ? MvMonOf(target, false)->lastMove : 0));
    SayWith(sSpMsg[sp], target, user, nullptr);
    return;
  }
  case kSpSpeedSwap: {
    void* pu = fightOutPokemonGetPokemonPtr(user);
    void* pt = fightOutPokemonGetPokemonPtr(target);
    MvMon* mu = MvMonOf(user, true);
    MvMon* mt = MvMonOf(target, true);
    if (pu == nullptr || pt == nullptr || mu == nullptr || mt == nullptr) return;
    const int su = pokemon_GetNimbleness(pu), st = pokemon_GetNimbleness(pt);
    mu->spdBase = su; mu->spdSwap = st; mt->spdBase = st; mt->spdSwap = su;
    Log("Speed Swap: the Speed stats are swapped: ", std::to_string(su) + " <-> " + std::to_string(st));
    SayWith(sSpMsg[sp], user, target, nullptr);
    return;
  }
  case kSpThroatChop: {
    if (target == nullptr || !Alive(target)) return;
    MvMon* m = MvMonOf(target, true);
    if (m == nullptr) return;
    m->throat = sLastTurn + 1;
    Log("Throat Chop: the target cannot use sound moves for two turns", "");
    SayWith(sSpMsg[sp], target, user, nullptr);
    return;
  }
  case kSpSpectralThief: {
    MvMon* m = MvMonOf(user, false);
    if (m != nullptr && m->stoleStages) { m->stoleStages = false; SayWith(sSpMsg[sp], user, target, nullptr); }
    return;
  }
  case kSpCoreEnforcer: {
    const MvMon* m = MvMonOf(target, false);
    if (target == nullptr || !Alive(target) || m == nullptr || m->movedTurn != sLastTurn) { Log("Core Enforcer: the target had not moved: its ability stays", ""); return; }
    const int ab = RawAbility(target);
    if (ab == 0 || sAbCantSuppress.count(ab) != 0) return;
    fightOutPokemonSetTokuseiDataId(target, 0);
    Log("Core Enforcer: the target's ability is suppressed: ", std::to_string(ab));
    SayWith(sSpMsg[sp], target, user, nullptr);
    return;
  }
  default: break;
  }
  if (sp == kSpCelebrate) {
    void* tr = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(nullptr, user);
    void* name = tr != nullptr ? fightTrainerGetNamePtr(tr) : nullptr;
    if (name != nullptr && static_cast<const uint16_t*>(name)[0] != 0) SayWith(sSpMsg[sp], user, user, static_cast<const uint16_t*>(name));
    else SayWith(sMsgCelebratePlain, user, user, nullptr);
    return;
  }
  if (sp == kSpCelebrate || sp == kSpLaserFocus || sp == kSpAutotomize || sp == kSpBurnUp || sp == kSpHappyHour || sp == kSpWonderRoom || sp == kSpMagicRoom) SayWith(sSpMsg[sp], user, user, nullptr);
}

int SpecialPower(int sp, int power, void* attacker, void* defender) {
  (void)attacker; (void)defender;
  switch (sp) {
  case kSpEchoedVoice: return 40 * std::max(1, sEchoMult);
  case kSpFusionFlare: case kSpFusionBolt: return sFusionDouble ? power * 2 : 0;
  case kSpRetaliate: return sFaintTurn[OnPlayersSide(attacker) ? 0 : 1] == sLastTurn - 1 ? power * 2 : 0;
  case kSpStomping: { const MvMon* m = MvMonOf(attacker, false); return m != nullptr && m->lastFailed ? power * 2 : 0; }
  case kSpPledgeFire: case kSpPledgeWater: case kSpPledgeGrass: return sPledgeCombo != 0 && attacker == sPledgeSecond ? 150 : 0;
  default: return 0;
  }
}

int TechnoType(void* user) {
  const uint32_t row = figthOutPokemonGetPokemonDataId(user);
  for (const auto& f : xd::forms::All()) {
    if (f.row != row) continue;
    if (f.key == "Genesect (Shock)") return 13;
    if (f.key == "Genesect (Burn)") return 10;
    if (f.key == "Genesect (Chill)") return 15;
    if (f.key == "Genesect (Douse)") return 11;
  }
  return -1;
}

void SpecialMoveStarted(void* user, uint16_t move, int sp) {
  (void)move;
  if (sp == kSpFusionFlare || sp == kSpFusionBolt) {
    sFusionDouble = sFusionTurn == sLastTurn && sFusionLast != sp;
    sFusionTurn = sLastTurn; sFusionLast = sp;
    Log("Fusion move: ", sFusionDouble ? "the other one went first this turn: power doubled" : "plain power");
  }
  if (sp == kSpFinalGambit) { void* pk = fightOutPokemonGetPokemonPtr(user); MvMon* m = MvMonOf(user, true); if (m != nullptr && pk != nullptr) m->gambitHp = pokemon_GetHp(pk); }
  if (sp == kSpEchoedVoice) {
    if (sEchoMult > 0 && sLastTurn == sEchoTurn) { }
    else if (sEchoMult > 0 && sLastTurn == sEchoTurn + 1) sEchoMult = std::min(5, sEchoMult + 1);
    else sEchoMult = 1;
    sEchoTurn = sLastTurn;
    Log("Echoed Voice: power ", std::to_string(40 * sEchoMult));
  }
}

bool SpecialStart(int sp, void* user, void* target, uint16_t move) {
  (void)target;
  if (sp < kSpPledgeFire || sp > kSpPledgeGrass || user == nullptr || !MvDouble()) return false;
  const int mine = sp - kSpPledgeFire;
  if (sPledgeWait.first != nullptr && sPledgeWait.turn == sLastTurn && sPledgeWait.move != move && MvAllyOf(sPledgeWait.first) == user) {
    const int combo = PledgeCombo(PledgeKind(sPledgeWait.move), mine);
    sPledgeWait = PledgeWait();
    if (combo != 0) { sPledgeCombo = combo; sPledgeSecond = user; Log("Pledges: the two Pledges are combined, kind ", std::to_string(combo)); Say(sMsgPledgeJoin, user); }
    return false;
  }
  void* ally = MvAllyOf(user);
  if (ally != nullptr && MvNotMoved(ally)) {
    const uint16_t pm = fightOutPokemonGetCmpNimblenessWazaDataId(ally);
    const int pk = PledgeKind(pm);
    if (pk >= 0 && pk != mine) {
      sPledgeWait.first = user; sPledgeWait.move = move; sPledgeWait.turn = sLastTurn;
      Log("Pledges: the user waits for its partner's Pledge ", std::to_string(pm));
      SayWith(sMsgPledgeWait, user, ally, nullptr);
      MvPlaceAfter(ally, user);
      return true;
    }
  }
  return false;
}
bool SpecialNoEffect(int sp, void* user, void* target) {
  if (sp != kSpSynchronoise || user == nullptr || target == nullptr || ShareType(user, target)) return false;
  Log("Synchronoise: the target shares no type with the user: it does not affect it", "");
  Say(sMsgNoEffectOn, target);
  return true;
}
bool SpecialSoftens(int sp, void* user, void* target) { return sp == kSpPollenPuff && MvIsAllyTarget(user, target); }

void MvBeforeDamage(void* user, void* target, int sp) {
  if (sp != kSpSpectralThief || user == nullptr || target == nullptr || target == user || !Alive(target)) return;
  if (fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(user)) == 0) return;
  MvMon* um = MvMonOf(user, true);
  if (um == nullptr) return;
  bool took = false;
  for (int i = 0; i < 7; i++) {
    const int t = StageGet(target, i);
    if (t > 6) { StageSet(user, i, std::min(12, StageGet(user, i) + t - 6)); StageSet(target, i, 6); took = true; }
  }
  if (took) { um->stoleStages = true; Log("Spectral Thief: the target's stat boosts are the user's", ""); }
}

void AddBuiltinMoves(const xb::Resolver& resolve, const std::set<int64_t>* onlyRows) {
  for (const auto& b : kBuiltin) {
    int64_t id = 0;
    if (!resolve("move", b.name, id) || id <= 0) continue;
    if (onlyRows != nullptr && onlyRows->count(id) == 0) continue;
    xb::MoveDef* def = nullptr;
    for (auto& m : sDefs.moves) if (m.id == id) def = &m;
    if (def == nullptr) {
      sDefs.moves.emplace_back();
      def = &sDefs.moves.back();
      def->name = b.name; def->id = id; def->mod = "gen57";
    }
    def->special = b.sp;
    if (b.sp >= kSpGuardWide && b.sp <= kSpGuardMat) def->protectKind = 4 + (b.sp - kSpGuardWide);
    if (b.sp == kSpRevelation) def->typeFromUser = true;
    if (b.replace) def->effects.clear();
    if (b.sp != kSpEchoedVoice && b.sp != kSpTechnoBlast) {
      xb::Block blk;
      blk.kind = xb::BlockKind::Special; blk.special = b.sp; blk.onUser = !b.foe;
      def->effects.push_back(blk);
    }
    if (def->effects.empty() && (b.sp == kSpEchoedVoice || b.sp == kSpTechnoBlast)) { }
  }
}
bool MvPartnerRange(uint16_t move) {
  const auto it = sMoves.find(move);
  return it != sMoves.end() && (it->second->special == kSpHoldHands || it->second->special == kSpAromaticMist);
}
void MvLoadNames(const engine::script::Names& names) {
  auto ability = [&](const char* n) { int64_t v = 0; return names.Find("ability", n, v) ? static_cast<int>(v) : -1; };
  sAbSimple = ability("Simple"); sAbTruant = ability("Truant");
  sAbCantSuppress.clear(); sAbNoEntrainFrom.clear(); sAbNoEntrainTo.clear();
  sMinimizeMoves.clear(); sMoveMinimize = -1; sNoInstruct.clear();
  for (const char* n : {"Assist", "Beak Blast", "Bide", "Celebrate", "Copycat", "Focus Punch", "Ice Ball", "Instruct", "King's Shield", "Me First", "Metronome", "Mimic", "Mirror Move",
                        "Nature Power", "Outrage", "Petal Dance", "Rollout", "Shell Trap", "Sketch", "Sleep Talk", "Struggle", "Thrash", "Transform",
                        "Hyper Beam", "Giga Impact", "Blast Burn", "Frenzy Plant", "Hydro Cannon", "Rock Wrecker", "Roar of Time", "Prismatic Laser", "Eternabeam",
                        "Fly", "Dig", "Dive", "Bounce", "Solar Beam", "Skull Bash", "Razor Wind", "Sky Attack", "Shadow Force", "Phantom Force", "Freeze Shock", "Ice Burn", "Geomancy", "Sky Drop"}) {
    int64_t v = 0;
    if (names.Find("move", n, v) && v > 0) sNoInstruct.insert(static_cast<int>(v));
  }
  for (const char* n : {"Stomp", "Steamroller", "Body Slam", "Flying Press", "Dragon Rush", "Phantom Force", "Heat Crash", "Shadow Force", "Heavy Slam", "Malicious Moonsault"}) {
    int64_t v = 0;
    if (names.Find("move", n, v) && v > 0) sMinimizeMoves.insert(static_cast<int>(v));
  }
  { int64_t v = 0; if (names.Find("move", "Minimize", v) && v > 0) sMoveMinimize = static_cast<int>(v); }
  for (const char* n : {"Multitype", "Stance Change", "Schooling", "Comatose", "Shields Down", "Disguise", "RKS System", "Battle Bond", "Power Construct", "Zen Mode"})
    if (const int a = ability(n); a >= 0) sAbCantSuppress.insert(a);
  for (const char* n : {"Trace", "Forecast", "Flower Gift", "Zen Mode", "Illusion", "Imposter", "Power of Alchemy", "Receiver", "Disguise", "Schooling", "Comatose", "Shields Down",
                        "Stance Change", "RKS System", "Battle Bond", "Power Construct", "Multitype"})
    if (const int a = ability(n); a >= 0) sAbNoEntrainFrom.insert(a);
  for (const char* n : {"Illusion", "Wonder Guard"})
    if (const int a = ability(n); a >= 0) sAbNoEntrainTo.insert(a);
}
void MvLoadMessages() {
  sMsgTeleEnd = AddMessage(kTelekinesisEnd, false);
  sMvHeal = xb::Block(); sMvHeal.kind = xb::BlockKind::Heal; sMvHeal.messageId = AddMessage(kHealWords, true); sBlockScript[&sMvHeal] = -2;
  for (int i = 1; i < kSpCount; i++) sSpMsg[i] = kSpText[i][0] != 0 ? AddMessage(kSpText[i], false) : -1;
  sMsgCelebratePlain = AddMessage(kCelebratePlain, false); sMsgWonderEnd = AddMessage(kWonderEnd, false); sMsgMagicEnd = AddMessage(kMagicEnd, false); sMsgBeakHeat = AddMessage(kBeakHeat, false);
  sPowderHurt = xb::Block(); sPowderHurt.kind = xb::BlockKind::Hurt; sPowderHurt.messageId = AddMessage(kPowderBurst, true); sBlockScript[&sPowderHurt] = -2;
  for (int i = 0; i < 3; i++) { sMsgPledgeStart[i] = AddMessage(kPledgeStart[i], false); sMsgPledgeEnd[i] = AddMessage(kPledgeEnd[i], false); }
  sMsgPledgeWait = AddMessage(kPledgeWait, false); sMsgPledgeJoin = AddMessage(kPledgeJoin, false); sMsgNoEffectOn = AddMessage(kNoEffectOn, false);
  sPledgeHurt = xb::Block(); sPledgeHurt.kind = xb::BlockKind::Hurt; sPledgeHurt.messageId = AddMessage(kPledgeHurt, true); sBlockScript[&sPledgeHurt] = -2;
  sGambitHurt = xb::Block(); sGambitHurt.kind = xb::BlockKind::Hurt; sGambitHurt.messageId = AddMessage(kGambitHurt, true); sBlockScript[&sGambitHurt] = -2;
}

int MvGroundState(void* fop) {
  const MvMon* m = MvMonOf(fop, false);
  if (m == nullptr) return 0;
  return m->smacked ? 1 : (m->teleEnd >= sLastTurn ? -1 : 0);
}
bool MvLaserFocused(void* fop) { const MvMon* m = MvMonOf(fop, false); return m != nullptr && m->laser + 1 == sLastTurn; }
int MvWeightLoss(void* fop) { const MvMon* m = MvMonOf(fop, false); return m != nullptr ? m->weightLoss : 0; }
bool MvWonderRoom() { return sWonderEnd >= sLastTurn; }
bool MvMagicRoom() { return sMagicEnd >= sLastTurn; }
void MvAteBerry(void* fop) { void* pk = fop != nullptr ? fightOutPokemonGetPokemonPtr(fop) : nullptr; if (pk != nullptr) sAteBerry.insert(pk); }
bool MvFairyLocked() { return sLockOn; }
uint8_t MvRainbowChance(uint8_t chance) {
  void* atk = Target(0x11);
  if (chance == 0 || atk == nullptr || sRainbowEnd[OnPlayersSide(atk) ? 0 : 1] < sLastTurn) return chance;
  return static_cast<uint8_t>(std::min(100, chance * 2));
}
int MvTypeOverride(void* user, int type) {
  if (sPledgeCombo != 0 && user == sPledgeSecond) return PledgeType(sPledgeCombo);
  const MvMon* m = MvMonOf(user, false);
  if (m != nullptr && m->electrify == sLastTurn) return 13;
  if (sIonTurn == sLastTurn && type == 0) return 13;
  return -1;
}
bool MvMinimizeBonus(void* defender, uint16_t waza) { const MvMon* m = MvMonOf(defender, false); return m != nullptr && m->minimized && sMinimizeMoves.count(waza) != 0; }
int MvGambitHp(void* attacker, uint16_t waza) {
  const auto it = sMoves.find(waza);
  if (it == sMoves.end() || it->second->special != kSpFinalGambit) return 0;
  const MvMon* m = MvMonOf(attacker, false);
  return m != nullptr ? m->gambitHp : 0;
}
uint32_t MvSpeed(void* fop, uint32_t speed) {
  if (fop != nullptr && sSwampEnd[OnPlayersSide(fop) ? 0 : 1] >= sLastTurn) speed /= 4;
  const MvMon* m = MvMonOf(fop, false);
  return m != nullptr && m->spdSwap > 0 && m->spdBase > 0 ? speed * static_cast<uint32_t>(m->spdSwap) / static_cast<uint32_t>(m->spdBase) : speed;
}
void MvNoteMove(void* user, uint16_t move) {
  if (sBeakMsgPending && sBeakMon != nullptr) { void* b = sBeakMon; sBeakMsgPending = false; sBeakMon = nullptr; if (Alive(b)) Say(sMsgBeakHeat, b); }
  MvMon* m = MvMonOf(user, true);
  if (m == nullptr) return;
  m->movedTurn = sLastTurn; m->lastMove = move;
  if (static_cast<int>(move) == sMoveMinimize) m->minimized = true;
}
void MvBeakBlast(void* fop) { sBeakMsgPending = true; sBeakMon = fop; }
void MvMoveEnded(void* attacker) {
  if (attacker == nullptr) return;
  if (attacker == sPledgeSecond) { sPledgeCombo = 0; sPledgeSecond = nullptr; }
  if (const auto mit = sMoves.find(fightOutPokemon_GetUseWazaDataId(attacker)); mit != sMoves.end() && mit->second->needsPhysicalHit) { Mon& sm = MonOf(attacker); sm.shellArmed = false; sm.shellHit = false; }
  MvMon* m = MvMonOf(attacker, false);
  if (m != nullptr) m->lastFailed = fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(attacker)) == 0 && fightOutPokemon_GetTameWazaFlag(attacker) == 0;
}
bool MvTryInstruct() {
  if (sInstructTarget == nullptr) return false;
  void* t = sInstructTarget; void* by = sInstructUser;
  sInstructTarget = sInstructUser = nullptr;
  const MvMon* m = MvMonOf(t, false);
  if (m == nullptr || m->lastMove == 0 || !Alive(t)) return false;
  EnsureInstalled();
  sDanceMove = m->lastMove;
  sSwitchKeepAtk = by;
  fightFloor_SetAttackPokemonPtr(nullptr, t);
  fightWazaSetUseWazaStatus(fightOutPokemon_GetFightWazaPtr(t), m->lastMove);
  fightSeq_JumpWazaSeq(PortXD_GameAddress(kScriptBase2 + kOff2Dance));
  Log("Instruct: the target uses its last move again: ", std::to_string(m->lastMove));
  return true;
}
int MvStopKind(void* mover, uint16_t move) {
  const MvMon* m = MvMonOf(mover, false);
  if (m != nullptr && m->throat >= sLastTurn && wazaDB_GetBouon(move) == 1) return 1;
  if (m != nullptr && m->powder == sLastTurn && wazaDB_GetZokuseiDataId(move) == 10) return 2;
  const auto it = sMoves.find(move);
  if (it != sMoves.end() && it->second->special == kSpGuardMat && sLastTurn > MonOf(mover).entry + 1) return 3;
  return 0;
}
void MvEndOfTurn() {
  for (auto& mon : sMons) {
    if (mon.fop == nullptr) continue;
    void* pk = fightOutPokemonGetPokemonPtr(mon.fop);
    if (pk != nullptr && pokemon_GetHp(pk) == 0 && !Alive(mon.fop)) {
      if (sFaintSeen.insert(mon.fop).second) sFaintTurn[OnPlayersSide(mon.fop) ? 0 : 1] = sLastTurn;
    } else sFaintSeen.erase(mon.fop);
  }
  sPledgeWait = PledgeWait(); sPledgeCombo = 0; sPledgeSecond = nullptr;
  if (sLockOn && sLastTurn > sLockStart) { sLockOn = false; Log("Fairy Lock wore off", ""); }
  if (sLockStart == sLastTurn) { sLockOn = true; Log("Fairy Lock: switching and running are refused during the next turn", ""); }
  for (int s = 0; s < 2; s++) {
    void* any = nullptr;
    std::vector<void*> side;
    for (int i = 0; i < 8; i++) { void* p = fightFloor_GetFightOutPokemonPtrAry(nullptr, static_cast<uint16_t>(i)); if (p != nullptr && Alive(p) && (OnPlayersSide(p) ? 0 : 1) == s) side.push_back(p); }
    if (!side.empty()) any = side[0];
    if (sSeaEnd[s] >= sLastTurn) {
      const auto it = sBlockScript.find(&sPledgeHurt);
      for (void* p : side) if (!HasType(p, 10) && Alive(p)) { Log("the sea of fire hurts a Pokemon of side ", std::to_string(s)); HurtWith(p, HealAmount(p, 125), it == sBlockScript.end() ? -1 : it->second, true); }
    }
    if (sSeaEnd[s] == sLastTurn) { sSeaEnd[s] = -10; if (any != nullptr) Say(sMsgPledgeEnd[0], any); Log("the sea of fire wore off", ""); }
    if (sRainbowEnd[s] == sLastTurn) { sRainbowEnd[s] = -10; if (any != nullptr) Say(sMsgPledgeEnd[1], any); Log("the rainbow wore off", ""); }
    if (sSwampEnd[s] == sLastTurn) { sSwampEnd[s] = -10; if (any != nullptr) Say(sMsgPledgeEnd[2], any); Log("the swamp wore off", ""); }
  }
  if (sWonderEnd == sLastTurn) { sWonderEnd = -10; if (void* a = AnyAlive()) Say(sMsgWonderEnd, a); Log("Wonder Room wore off", ""); }
  if (sMagicEnd == sLastTurn) { sMagicEnd = -10; if (void* a = AnyAlive()) Say(sMsgMagicEnd, a); Log("Magic Room wore off", ""); }
  for (auto& m : sMvMon) {
    if (m.fop != nullptr && m.teleEnd == sLastTurn) { m.teleEnd = -10; if (Alive(m.fop)) Say(sMsgTeleEnd, m.fop); }
  }
}
