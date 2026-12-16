#include "xd_critical_capture.h"

#include "battle_replay.h"
#include "critical_capture_math.h"
#include "xd_gen4.h"
#include "xd_gen_rules.h"
#include "xd_pokedex.h"

#include <i18n.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>

extern "C" {
uint32_t HSD_Rand(void);
uint8_t fightFloor_GetTrainer(void* floor);
void* fightTargetGetPtrAsNowFightType(uint16_t slotType, void* ptr);
uint16_t figthOutPokemonGetPokemonDataId(void* fop);
uint8_t fightSeqOpenMsg(uint32_t msg);
void fightMainWaitFrame(uint32_t frames);
void fightMenuCloseMsg(void);
extern uint8_t ServerWork[8];
int PortXD_CheatCatchOn(void);
extern uint32_t* __hsd_rand_seed_hold;
}

namespace {
constexpr uint32_t kBank = 0x7D0u << 20;
constexpr uint32_t kTextCritical = 0xBF40;

int sBattleCount = -1;
int sReplayCount = -1;

struct Throw {
  bool begun = false, shadow = false;
  int phase = 0;
  bool eligible = false;
  bool critical = false;
  bool checked = false;
  bool caught = false;
  bool hideMiss = false;
  uint32_t value = 0, threshold = 0;
  uint32_t exact = 0;
};
Throw sThrow;

bool Log() {
  static int on = -1;
  if (on < 0) { const char* e = std::getenv("XD_CATCH_LOG"); on = (e != nullptr && e[0] == '1') ? 1 : 0; }
  return on == 1;
}
}

namespace xd::catching {

bool RulesHave() { return xd::rulegen::Gen() >= 5; }

int CaughtSpeciesNow() { return static_cast<int>(xd::pokedex::CaughtSpeciesCount()); }

void SetReplayCount(int count) { sReplayCount = count; }

void OnBattleStart() {
  sThrow = Throw();
  if (!RulesHave()) {
    sBattleCount = -1;
    return;
  }
  sBattleCount = xd::replay::Watching() ? sReplayCount : CaughtSpeciesNow();
  std::fprintf(stderr, "[catch] gen %d rules: critical captures with %d species caught (%s)\n", xd::rulegen::Gen(), sBattleCount,
               xd::replay::Watching() ? "the replay file's count" : "the caught list + what is owned now");
}

int BattleCount() { return sBattleCount; }

void ThrowBegin(bool shadow) {
  sThrow = Throw();
  sThrow.begun = true;
  sThrow.shadow = shadow;
}

uint32_t ShakeRand() {
  if (!sThrow.critical) {
    const uint32_t raw = HSD_Rand();
    if (sThrow.begun && sThrow.exact != 0 && sThrow.threshold != 0) {
      const uint32_t mapped = static_cast<uint32_t>((static_cast<uint64_t>(raw & 0xFFFFu) * sThrow.threshold) / sThrow.exact);
      std::fprintf(stderr, "[catch] shake check: roll %u against %u (the game's threshold %u)\n", raw & 0xFFFFu, sThrow.exact, sThrow.threshold);
      return mapped > 0xFFFFu ? 0xFFFFu : mapped;
    }
    return raw;
  }
  if (sThrow.checked) return 0;
  sThrow.checked = true;
  const uint32_t r = HSD_Rand();
  sThrow.caught = (r & 0xFFFFu) < (sThrow.exact != 0 ? sThrow.exact : sThrow.threshold);
  std::fprintf(stderr, "[catch] critical capture: one shake check, roll %u against %u -> %s\n", r & 0xFFFFu, sThrow.threshold,
               sThrow.caught ? "caught" : "broke free");
  return r;
}

uint8_t ShakesShown(uint8_t mode, uint8_t shakes) {
  const bool one = mode == 1 && sThrow.critical && sThrow.caught && shakes >= 4;
  sThrow.hideMiss = one;
  return one ? 1 : shakes;
}

void AfterShakes(uint8_t mode) {
  if (mode == 1) sThrow.hideMiss = false;
}

void BeforeShakes(uint8_t mode) {
  if (mode != 1 || !sThrow.critical) return;
  fightSeqOpenMsg(kBank | kTextCritical);
  if (ServerWork[7] == 1) {
    fightMainWaitFrame(0x60);
    fightMenuCloseMsg();
    ServerWork[7] = 0;
  }
}

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts) {
  if (!xd::gen4::Loaded()) return;
  texts.emplace_back(kBank | kTextCritical, engine::i18n::Tr("A critical capture!"));
}

}

extern "C" double PortXD_CatchSqrt(double x) {
  const double r = std::sqrt(x);
  Throw& t = sThrow;
  if (!t.begun) return r;
  if (t.phase == 0) {
    t.phase = 1;
    t.value = xd::catching::ValueFromQuotient(x);
    if (t.value == 0 || sBattleCount < 0 || !xd::catching::RulesHave() || PortXD_CheatCatchOn() != 0 || (fightFloor_GetTrainer(nullptr) != 0 && !t.shadow)) {
      if (Log() && xd::catching::RulesHave())
        std::fprintf(stderr, "[catch] no critical check (value %u, shadow %d, count %d, trainer battle %d)\n", t.value, t.shadow ? 1 : 0, sBattleCount,
                     fightFloor_GetTrainer(nullptr) != 0 ? 1 : 0);
      return r;
    }
    const uint32_t cc = xd::catching::CriticalChance(t.value, sBattleCount);
    void* target = fightTargetGetPtrAsNowFightType(0x12, nullptr);
    const unsigned species = target != nullptr ? figthOutPokemonGetPokemonDataId(target) : 0u;
    if (cc == 0) {
      std::fprintf(stderr, "[catch] species %u value %u: %d species caught, P 0, no critical check\n", species, t.value, sBattleCount);
      return r;
    }
    t.eligible = true;
    const uint32_t state = __hsd_rand_seed_hold != nullptr ? *__hsd_rand_seed_hold : 0u;
    uint32_t roll = xd::catching::CriticalRoll(HSD_Rand());
    static const char* testRoll = std::getenv("XD_CATCH_TEST_ROLL");
    if (testRoll != nullptr && testRoll[0] != 0) {
      roll = static_cast<uint32_t>(std::strtoul(testRoll, nullptr, 0)) & 0xFF;
      std::fprintf(stderr, "[catch] test switch XD_CATCH_TEST_ROLL: the roll counts as %u\n", roll);
    }
    t.critical = roll < cc;
    std::fprintf(stderr, "[catch] %sspecies %u value %u: %d species caught, P %d/4, chance %u/256, roll %u -> %s (random state 0x%08x)\n",
                 t.shadow ? "snag: Shadow " : "", species, t.value, sBattleCount, xd::catching::MultiplierQuarters(sBattleCount), cc, roll, t.critical ? "CRITICAL CAPTURE" : "normal shakes", state);
  } else if (t.phase == 1) {
    t.phase = 2;
    t.threshold = 0xFFFF0u / static_cast<uint32_t>(r);
    t.exact = 0;
    if (xd::rulegen::AtLeast(6) && t.value > 0 && t.value < 255) {
      const double b = 65536.0 / std::pow(255.0 / static_cast<double>(t.value), 0.1875);
      t.exact = b >= 65535.0 ? 65535u : static_cast<uint32_t>(b);
      std::fprintf(stderr, "[catch] gen %d: shake threshold %u (3/16 power) instead of %u\n", xd::rulegen::Gen(), t.exact, t.threshold);
    }
  }
  return r;
}

extern "C" uint32_t itemBallDB_GetSnatchMissWzxDataId(uint16_t ball);
extern "C" uint32_t PortXD_SnatchMissWzx(uint16_t ball) {
  if (sThrow.hideMiss) return 0;
  return itemBallDB_GetSnatchMissWzxDataId(ball);
}
