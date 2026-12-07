#ifndef XD_GEN_RULES_H
#define XD_GEN_RULES_H

#include <mods.h>
#include <xd_learnsets.h>

#include <cstdint>
#include <string>
#include <vector>

namespace xd::rulegen {

int Gen();
inline bool AtLeast(int g) { return Gen() >= g; }
int GenOfIds(const std::vector<std::string>& ids);
int NumbersOfIds(const std::vector<std::string>& ids);

int NumbersLoaded();
int AbilityPairsLoaded();
void PrepareNumbers(int gen, std::vector<engine::mods::DataModFile>& dataFiles);

int LearnsetsOfIds(const std::vector<std::string>& ids);
int LearnsetsLoaded();
bool LearnsetsAvailable(int gen, std::string* why = nullptr);
bool LoadLearnsets(int gen, xd::learnsets::Lists& out, std::string* why = nullptr);
void PrepareLearnsets(int gen, std::vector<engine::mods::DataModFile>& dataFiles);

uint32_t ParalysisSpeed(void* fop, uint32_t speed);
int32_t DamageRules(void* attacker, void* defender, uint16_t waza, uint16_t type, int32_t damage);
void SetCritTable();
int32_t BurnDamage(void* fop, uint16_t divisorGameUsed);
void AbilityWeatherTimed();
bool StatusImmune(void* fop, uint8_t effect);
bool PowderImmune(void* fop, uint16_t move);
bool TrapImmune(void* fop);

}
#endif
