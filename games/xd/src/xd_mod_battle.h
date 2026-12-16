#ifndef XD_MOD_BATTLE_H
#define XD_MOD_BATTLE_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace engine::mods {
struct LoadResult;
struct ModFolder;
}
namespace xd::battle {
struct MoveDef;
}

namespace xd::modbattle {

void Load(const engine::mods::LoadResult& result, const std::vector<engine::mods::ModFolder>& found, const std::string& gameId, std::vector<std::string>& problems);
bool Active();
std::string ActiveText();
uint64_t Digest();
void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts);
void InstallAbilityRows();
void AppendAbilityNames(std::vector<std::pair<std::string, int64_t>>& out);

void EnsureInstalled();
bool PortCommand(uint8_t id);
uint16_t PowerOf(uint16_t waza, uint16_t power, void* attacker, void* defender);
int32_t Damage(void* attacker, void* defender, uint16_t waza, uint16_t type, int32_t damage);
uint8_t Accuracy(uint16_t waza, uint8_t avg);
uint32_t Speed(void* fop, uint32_t speed);
uint32_t CriticalValue(uint32_t value);
void AfterCritical();
void ProtectPenalty(void* attacker, void* defender, uint16_t move);
uint8_t WazaType(void* fop, uint8_t type);
class DamageGuard {
 public:
  DamageGuard(void* attacker, void* defender, uint16_t waza);
  ~DamageGuard();
  DamageGuard(const DamageGuard&) = delete;
  DamageGuard& operator=(const DamageGuard&) = delete;

 private:
  bool on_ = false;
  void* atk_ = nullptr;
  void* def_ = nullptr;
  uint8_t saved_[3] = {};
};
uint16_t PhyDefRead(void* pokemon);
uint16_t SpeAtkRead(void* pokemon);
uint16_t PhyAtkRead(void* pokemon);
bool UsesPhysicalDefense(void* pokemon);
uint16_t SpeDefRead(void* pokemon);
void* MoveScriptOverride(void* mover, uint16_t used, void* script);
bool BreaksProtect(void* mover, uint16_t move);
bool GuardPasses(void* attacker, void* defender, uint16_t move);
bool MoveIgnoresAbility(void* attacker);

bool AbsorbHit(void* attacker, void* defender, uint16_t waza, uint8_t* result);
void CheckFocusSash();
void NoteDamage(void* attacker, void* defender, int32_t dealt);
void HitAfter(void* attacker, void* defender);
void MoveStarting(void* attacker, uint16_t move);
void Appear(void* p);
void SwitchingOut(void* p);
void EndOfTurn();
void AnyFaint(void* fainted);
bool Comatose(void* fop);
bool NoContact(void* attacker);
int CondChgPre(uint8_t flags);
bool StatusBlocked(void* p, uint8_t effect);
uint32_t MoveTypeFromUser(void* attacker, void* fightWaza, uint32_t type);
uint16_t MoveTypeAnswer(uint16_t wazaType, uint16_t defenderType, uint16_t r);
void AiNoteMove(uint16_t waza);
const xd::battle::MoveDef* AiMoveWithOwnAnswers(uint16_t wazaType);
uint16_t AiTypeAnswer(uint16_t wazaType, uint16_t defenderType, uint16_t r);
bool FairyLocked();
bool PartnerRange(uint16_t move);
bool SharedGuard(uint16_t move);
uint8_t RainbowChance(uint8_t chance);
void ChosenMove(void* fop, uint16_t waza);
int PriorityOf(void* fop, uint16_t waza, int pri);
void GiveBackUsedItems(void* trainer);
void SnapshotStages(void* defender, uint8_t before[7]);
void StatsMayHaveFallen(void* defender, const uint8_t before[7], void* cause = nullptr);
bool GameStatLineSkipped();
bool StrongWeatherRefuses(uint16_t row);
void* StrongWeatherMoveBlock(uint16_t row);
void* StrongWindsBlockScript();
bool StrongWeatherStopsMove(void* attacker, uint16_t waza, uint32_t type, uint8_t* result);
uint16_t StrongWindAnswer(uint16_t defenderType, uint16_t r);
bool PriorityBlocked();
bool AromaBlocked();
int32_t AiParentalBond(void* attacker, uint16_t move, int32_t damage);
void ItemConsumed(void* fop);
void BadgeCheck();
void TsuikaCheck();
void CorrosionBegin();
void CorrosionEnd();
bool TypeHiddenFrom(void* fop, uint16_t type);
void NoteMultiHit();
void RulesMoveStart(void* mover, uint16_t used, bool failedScript);
bool ProtectChain(void* mover, uint16_t used);
bool ProtectForced(void* fop);
void RulesMoveEnd();
bool WazaEndHook();
bool CorrosionBeginType(uint8_t targetKind, uint8_t type);
bool SideIgnored(void* side, uint16_t id);
uint16_t SoubiKind(void* fop, uint16_t kind);
uint16_t TypeOf(void* fop, uint8_t index, uint16_t type);
uint32_t AiAbility(uint32_t id, const char* who);
bool DescriptionOverridden(uint32_t id);
uint32_t ActsAs(uint32_t ability);
uint16_t InverseJoutai(uint16_t result);
void BattleEnded();
void RuleLevel(void* pokemon);
bool SetRules(const std::string& nameOrNone);
void ForgetCopy(void* pokemon);
bool RestoreRealLevels(void* trainer);
bool Rules();

}

#endif
