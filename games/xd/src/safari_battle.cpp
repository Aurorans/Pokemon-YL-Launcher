#include "xd_safari.h"
#include "xd_xg.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

extern "C" {
extern uint32_t (*PortXD_FightMenuLabel)(uint32_t itemId, uint32_t msgId);
extern int32_t (*PortXD_FightMenuCommand)(void* trainer, void* outPokemon, uint16_t id, int32_t top);
extern int32_t (*PortXD_TrainerSelectAction)(void* trainer, uint32_t side);
extern int32_t (*PortXD_UseItemFlow)(void* action, void* outPokemon, uint16_t itemId);
extern void (*PortXD_SafariCatchRate)(void* target, uint16_t ball, uint8_t* catchRate, uint8_t* rate);
extern int32_t (*PortXD_SkipShowTrainer)(void* trainer);
extern int32_t (*PortXD_StatusBoxVeto)(void* outPokemon);
extern int32_t (*PortXD_FightMenuDraw)(void* window, void* sprite, uint32_t spriteId);
extern uint8_t fight_action_data_turn[];
extern uint8_t fight_action_data_item[];
extern uint8_t ServerWork[8];
void* fightOutPokemonCreateFightAction(void* fop, int32_t a, int32_t kind, int32_t c, void* data, int32_t buff);
void* fightOutPokemonCreateFightActionUseItem(void* fop, int32_t a, int32_t kind, int32_t c, void* data, int32_t item, uint16_t target, uint8_t slot, uint8_t buff);
void* fightTargetGetPtr(uint16_t slotType, void* ptr, uint16_t type);
uint32_t fightTargetGetTragetPtrToRelativeHostSideFightTargetId(void* target, uint16_t type);
void* fightTargetGetRelativeHostSideFightTargetIdToTragetPtr(uint16_t slotType, uint16_t type);
void* fightOutPokemon_GetFightItemPtr(void* fop);
uint16_t fightItem_GetTargetDataId(void* item);
void fightFloor_SetDefensePokemonPtr(void* floor, void* fop);
uint16_t fightFloor_GetFightType(void* floor);
void fightSeqItemExec(void* action, uint16_t itemId);
uint32_t fightGetFightResultId(void);
uint8_t fightFloorSetFightResultId(void* floor, uint16_t resultId);
void fightFloor_SetEscapePokemonPtr(void* floor, void* fop);
uint8_t fightOutPokemonIsGcHeroFightOutPokemon(void* fop);
void* fightTrainerGetValidFightOutPokemonPtr(void* trainer, uint16_t index);
void* fightOutPokemonGetPokemonPtr(void* fop);
uint32_t pokemon_GetPokemonDataId(void* pokemon);
uint16_t pokemonDB_GetBasisNimbleness(uint16_t id);
uintptr_t pokemonGetStatus(void* p, uint16_t a, uint16_t id, uint16_t b);
void Sequence_SetVisibility(void* seq, int32_t visible);
uint32_t fightMenuOpenMsg(uint32_t msg);
void fightMenuCloseMsg(void);
void fightMainWaitFrame(uint32_t frames);
void fightMsgctrlSetValue(int32_t id, uintptr_t value);
uint8_t fightSeqOpenMsg(uint32_t msg);
uint32_t HSD_Rand(void);
int32_t menuGetCursorItemID(int32_t menuId);
void winSpriteSetDisp(void* sprite, int32_t visible);
int32_t winSpriteGetLayerID(void* window, void* sprite);
int32_t GSmsgPrint2(int32_t layer, int32_t x, int32_t y, uint32_t color, uint32_t msg);
uint32_t menuSubCalcColor(void* window, void* sprite);
void* itemDataBiosGetPtr(uint16_t item);
}

namespace xd::safari {
namespace {
constexpr uint32_t kBank = 0x7D0u << 20;
constexpr uint32_t kText = 0xFFA00;
enum : uint32_t { tBall, tBait, tRock, tRun, tThrowBait, tThrowRock, tEating, tAngry, tWatching, tFled, tNoBalls, tGotAway, tBallName, tCount };
const char* const kWords[tCount] = {
    "BALL", "BAIT", "ROCK", "RUN", "You threw some BAIT!", "You threw a ROCK!", "{10} is eating!", "{10} is angry!", "{10} is watching carefully!",
    "{10} fled!", "You have no SAFARI BALLS left!", "Got away safely!", "SAFARI BALL"};
constexpr int kMaxBallText = 99;
constexpr uint16_t kSafariBall = 5;
enum class Pending { None, Ball, Bait, Rock };

struct State {
  bool armed = false, running = false, caught = false;
  int balls = 0, ballsAtStart = 0, turns = 0;
  int eat = 0, angry = 0, rateStep = 0;
  int catchPercent = 100;
  std::string ended;
  Pending pending = Pending::None;
  int mood = 0;
  bool fleeing = false;
  void* wild = nullptr;
  bool labelsLogged = false;
  bool ballNameLogged = false;
} s;

uint32_t Text(uint32_t n) { return kBank | (kText + n); }

void* WildOf(void* heroFop, uint16_t type) { return fightTargetGetPtr(0xF, heroFop, type); }

uint16_t SpeciesOf(void* fop) {
  void* pk = fop != nullptr ? fightOutPokemonGetPokemonPtr(fop) : nullptr;
  return pk != nullptr ? static_cast<uint16_t>(pokemon_GetPokemonDataId(pk)) : 0;
}

void Say(uint32_t n, void* mon) {
  if (mon != nullptr) fightMsgctrlSetValue(0x10, reinterpret_cast<uintptr_t>(mon));
  fightSeqOpenMsg(Text(n));
  if (ServerWork[7] == 1) {
    fightMainWaitFrame(0x50);
    fightMenuCloseMsg();
    ServerWork[7] = 0;
  }
}

void WildReacts() {
  if (s.wild == nullptr || fightGetFightResultId() != 0) return;
  Say(s.mood == 1 ? tEating : s.mood == 2 ? tAngry : tWatching, s.wild);
  if (s.fleeing) {
    Say(tFled, s.wild);
    if (fightFloorSetFightResultId(nullptr, 5) == 1) fightFloor_SetEscapePokemonPtr(nullptr, s.wild);
    s.ended = "fled";
  }
}

uint32_t MenuLabel(uint32_t item, uint32_t msg) {
  if (!s.running) return msg;
  if (!s.labelsLogged) std::fprintf(stderr, "[safari] menu item 0x%X label 0x%X\n", item, msg);
  switch (item) {
  case 0x133: return Text(tBall);
  case 0x134: return Text(tBait);
  case 0x135: return Text(tRock);
  case 0x136: return Text(tRun);
  default: break;
  }
  return msg;
}

int32_t MenuCommand(void* trainer, void* fop, uint16_t id, int32_t top) {
  (void)trainer;
  if (!s.running) return -1;
  s.labelsLogged = true;
  if (top < 0 || top > 3) return -1;
  s.wild = WildOf(fop, id);
  const int32_t item = menuGetCursorItemID(0x3A);
  if (item == 0x132 || (item != 0x12C && item != 0x12E && item != 0x130 && top == 3)) {
    fightMenuOpenMsg(Text(tGotAway));
    fightMainWaitFrame(0x30);
    fightMenuCloseMsg();
    fightOutPokemonCreateFightAction(fop, 0, 8, 0, fight_action_data_turn, 0);
    s.ended = "ran";
    return 0;
  }
  if ((item == 0x12C || (item != 0x12E && item != 0x130 && item != 0x132 && top == 0)) && s.balls <= 0) {
    fightMenuOpenMsg(Text(tNoBalls));
    fightMainWaitFrame(0x40);
    fightMenuCloseMsg();
    return 2;
  }
  s.pending = top == 0 ? Pending::Ball : top == 1 ? Pending::Rock : Pending::Bait;
  switch (menuGetCursorItemID(0x3A)) {
  case 0x12C: s.pending = Pending::Ball; break;
  case 0x12E: s.pending = Pending::Rock; break;
  case 0x130: s.pending = Pending::Bait; break;
  default: break;
  }
  const uint16_t target = static_cast<uint16_t>(fightTargetGetTragetPtrToRelativeHostSideFightTargetId(s.wild, id));
  fightOutPokemonCreateFightActionUseItem(fop, 0, 0x12, 0, fight_action_data_item, kSafariBall, target, 0, 0);
  return 0;
}

int32_t SelectAction(void* trainer, uint32_t side) {
  (void)side;
  if (!s.running) return 0;
  s.fleeing = false;
  void* wildFop = fightTrainerGetValidFightOutPokemonPtr(trainer, 0);
  if (wildFop == nullptr) return 1;
  s.wild = wildFop;
  if (s.pending == Pending::Bait || s.pending == Pending::Rock) {
    const int turns = 1 + static_cast<int>(HSD_Rand() % 5);
    if (s.pending == Pending::Bait) s.eat = turns, s.angry = 0, s.rateStep = s.rateStep > -2 ? s.rateStep - 1 : -2;
    else s.angry = turns, s.eat = 0, s.rateStep = s.rateStep < 2 ? s.rateStep + 1 : 2;
  }
  s.mood = s.eat > 0 ? 1 : s.angry > 0 ? 2 : 0;
  const uint16_t species = SpeciesOf(wildFop);
  int x = species != 0 ? pokemonDB_GetBasisNimbleness(species) * 2 : 100;
  if (x > 255) x = 255;
  if (s.angry > 0) x = x * 2 > 255 ? 255 : x * 2;
  else if (s.eat > 0) x /= 4;
  const int r = static_cast<int>(HSD_Rand() & 0xFF);
  if (s.eat > 0) s.eat--;
  if (s.angry > 0) s.angry--;
  s.fleeing = r < x;
  std::fprintf(stderr, "[safari] turn %d: choice %d, wild %u flee chance %d/256, roll %d, %s, eating %d, angry %d, catch step %d\n", s.turns + 1, static_cast<int>(s.pending),
               species, x, r, s.fleeing ? "RUNS AWAY" : "stays", s.eat, s.angry, s.rateStep);
  return 1;
}

int32_t UseItemFlow(void* action, void* actor, uint16_t item) {
  if (!s.running || actor == nullptr || fightOutPokemonIsGcHeroFightOutPokemon(actor) == 0) return 0;
  const Pending what = s.pending;
  s.pending = Pending::None;
  s.turns++;
  if (what == Pending::Bait || what == Pending::Rock) {
    Say(what == Pending::Bait ? tThrowBait : tThrowRock, nullptr);
    WildReacts();
    return 1;
  }
  if (what != Pending::Ball) return 0;
  s.balls--;
  const uint16_t type = fightFloor_GetFightType(nullptr);
  void* fightItem = fightOutPokemon_GetFightItemPtr(actor);
  void* target = fightItem != nullptr ? fightTargetGetRelativeHostSideFightTargetIdToTragetPtr(fightItem_GetTargetDataId(fightItem), type) : s.wild;
  fightFloor_SetDefensePokemonPtr(nullptr, target);
  uint32_t* nameSlot = nullptr;
  uint32_t oldName = 0;
  if (xd::xg::On()) {
    if (uint8_t* row = static_cast<uint8_t*>(itemDataBiosGetPtr(item))) {
      nameSlot = reinterpret_cast<uint32_t*>(row + 0x10);
      oldName = *nameSlot;
      *nameSlot = Text(tBallName);
      if (!s.ballNameLogged) {
        s.ballNameLogged = true;
        std::fprintf(stderr, "[safari] XG: the throw names the ball SAFARI BALL (item %u's own name, message 0x%X, put back after each throw)\n", item, oldName);
      }
    }
  }
  fightSeqItemExec(action, item);
  if (nameSlot != nullptr) *nameSlot = oldName;
  std::fprintf(stderr, "[safari] ball thrown, %d left, battle result now %u\n", s.balls, fightGetFightResultId());
  if (fightGetFightResultId() != 0) {
    s.caught = true;
    s.ended = "caught";
    return 1;
  }
  WildReacts();
  if (fightGetFightResultId() == 0 && !s.fleeing && s.balls <= 0) {
    Say(tNoBalls, nullptr);
    if (fightFloorSetFightResultId(nullptr, 4) == 1) fightFloor_SetEscapePokemonPtr(nullptr, actor);
    s.ended = "no_balls";
  }
  return 1;
}

void CatchRate(void* target, uint16_t ball, uint8_t* catchRate, uint8_t* rate) {
  (void)target;
  if (!s.running || ball != kSafariBall) return;
  int c = (*catchRate * s.catchPercent + 50) / 100;
  for (int i = 0; i < s.rateStep; i++) c *= 2;
  for (int i = 0; i > s.rateStep; i--) c /= 2;
  if (c < 1) c = 1;
  if (c > 255) c = 255;
  std::fprintf(stderr, "[safari] catch rate %u -> %d (scale %d%%, step %d), ball rate %u -> 15\n", *catchRate, c, s.catchPercent, s.rateStep, *rate);
  *catchRate = static_cast<uint8_t>(c);
  *rate = 15;
}

void HideHeroModel(void* fop) {
  void* seq = reinterpret_cast<void*>(pokemonGetStatus(fop, 0, 0xEE, 0));
  if (seq != nullptr) Sequence_SetVisibility(seq, 0);
}

int32_t SkipShow(void* trainer) {
  if (!s.running) return 0;
  void* fop = fightTrainerGetValidFightOutPokemonPtr(trainer, 0);
  if (fop == nullptr || fightOutPokemonIsGcHeroFightOutPokemon(fop) == 0) return 0;
  HideHeroModel(fop);
  return 1;
}

int32_t StatusVeto(void* fop) {
  if (!s.running || fop == nullptr) return 0;
  if (fightOutPokemonIsGcHeroFightOutPokemon(fop) == 0) return 0;
  HideHeroModel(fop);
  return 1;
}

int32_t MenuDraw(void* window, void* sprite, uint32_t id) {
  if (!s.running) return 0;
  if (id == 0x137) {
    const int n = s.balls > kMaxBallText ? kMaxBallText : (s.balls < 0 ? 0 : s.balls);
    GSmsgPrint2(winSpriteGetLayerID(window, sprite), 0, -2, menuSubCalcColor(window, sprite), Text(0x100 + static_cast<uint32_t>(n)));
    return 1;
  }
  if (id >= 0xB1 && id <= 0xCF) {
    winSpriteSetDisp(sprite, 0);
    return 1;
  }
  return 0;
}

void SetHooks(bool on) {
  PortXD_FightMenuDraw = on ? MenuDraw : nullptr;
  PortXD_FightMenuLabel = on ? MenuLabel : nullptr;
  PortXD_FightMenuCommand = on ? MenuCommand : nullptr;
  PortXD_TrainerSelectAction = on ? SelectAction : nullptr;
  PortXD_UseItemFlow = on ? UseItemFlow : nullptr;
  PortXD_SafariCatchRate = on ? CatchRate : nullptr;
  PortXD_SkipShowTrainer = on ? SkipShow : nullptr;
  PortXD_StatusBoxVeto = on ? StatusVeto : nullptr;
}
}

void Arm(int balls, int catchPercent) {
  s = State{};
  s.armed = true;
  s.balls = s.ballsAtStart = balls;
  s.catchPercent = catchPercent;
}

void BattleStarted() {
  if (!s.armed) {
    if (s.running) {
      std::fprintf(stderr, "[safari] a safari battle was left without its end: hooks cleared\n");
      s.running = false;
      SetHooks(false);
    }
    return;
  }
  s.armed = false;
  s.running = true;
  SetHooks(true);
  std::fprintf(stderr, "[safari] battle starts with %d SAFARI BALLS\n", s.balls);
}

void BattleEnded(uint32_t result) {
  if (!s.running && !s.armed) return;
  if (s.running && s.ended.empty()) s.ended = result == 4 ? "ran" : result == 5 ? "fled" : s.caught ? "caught" : "other";
  s.armed = s.running = false;
  SetHooks(false);
  std::fprintf(stderr, "[safari] battle ended (result %u): %s, %d SAFARI BALLS left, %d turns\n", result, s.ended.c_str(), s.balls, s.turns);
}

void Disarm() {
  s.armed = s.running = false;
  SetHooks(false);
}

bool Active() { return s.running; }

Result Last() { return Result{s.balls, s.caught, s.ended, s.turns}; }

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& out) {
  for (uint32_t i = 0; i < tCount; i++) out.emplace_back(Text(i), kWords[i]);
  for (int n = 0; n <= kMaxBallText; n++) out.emplace_back(Text(0x40 + static_cast<uint32_t>(n)), "BALL x" + std::to_string(n));
  for (int n = 0; n <= kMaxBallText; n++) out.emplace_back(Text(0x100 + static_cast<uint32_t>(n)), "SAFARI BALLS x" + std::to_string(n));
}

}
