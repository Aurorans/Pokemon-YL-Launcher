#ifndef XD_CRITICAL_CAPTURE_H
#define XD_CRITICAL_CAPTURE_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace xd::catching {

bool RulesHave();
void OnBattleStart();
int BattleCount();
void SetReplayCount(int count);
int CaughtSpeciesNow();

void ThrowBegin(bool shadow);
uint32_t ShakeRand();
uint8_t ShakesShown(uint8_t mode, uint8_t shakes);
void AfterShakes(uint8_t mode);
void BeforeShakes(uint8_t mode);

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts);

}

#endif
