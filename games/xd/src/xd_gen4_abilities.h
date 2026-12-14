#ifndef XD_GEN4_ABILITIES_H
#define XD_GEN4_ABILITIES_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace xd::gen4 {

constexpr uint32_t kAbilityTangledFeet = 76, kAbilityAirLock = 77;
inline uint32_t PackAbilityToXd(uint32_t a) { return a == 76 ? 77u : a == 77 ? 76u : a; }
inline bool IsAddedAbility(uint32_t a) { return a == kAbilityTangledFeet || a >= 78; }
int SwapPackAbilityNumbers(std::string& text);

const char* LangText(const char* kind, const char* key);

void AppendAbilityTexts(std::vector<std::pair<uint32_t, std::string>>& texts);
void InstallAbilityRows();
void SyncAbilityDescriptions();
void SyncSpeciesAbilities();
std::pair<uint8_t, uint8_t> RulesOffAbilities(const std::string& species, uint8_t a, uint8_t b);
void AppendAbilityNames(std::vector<std::pair<std::string, int64_t>>& out);
const char* Gen4AbilityName(uint32_t id);

class StageGuard {
 public:
  StageGuard(void* attacker, void* defender);
  ~StageGuard();
  StageGuard(const StageGuard&) = delete;
  StageGuard& operator=(const StageGuard&) = delete;

 private:
  void* atk_ = nullptr;
  void* def_ = nullptr;
  uint8_t saved_[4] = {};
  bool on_ = false;
};
class MoldScope {
 public:
  MoldScope(void* attacker, void* defender);
  ~MoldScope();
  MoldScope(const MoldScope&) = delete;
  MoldScope& operator=(const MoldScope&) = delete;

 private:
  void* def_ = nullptr;
  uint16_t old_ = 0;
};
bool IgnoresFoeAbility(void* attacker);
int32_t AbilityDamage(void* attacker, void* defender, uint16_t waza, uint16_t type, int32_t damage);
uint32_t AbilitySpeed(void* fop, uint32_t speed);
uint8_t AbilityAccuracy(void* attacker, void* defender, uint8_t avg);
bool MotorDriveHit(void* attacker, void* defender, uint16_t waza, uint8_t* result);
bool RodDrainHit(void* attacker, void* defender, uint16_t waza, uint8_t* result);
void MagicGuardHpDec();

}

#endif
