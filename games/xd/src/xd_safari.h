#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace xd::safari {
struct Result {
  int balls = 0;
  bool caught = false;
  std::string ended;
  int turns = 0;
};
void Arm(int balls, int catchPercent = 100);
void BattleStarted();
void BattleEnded(uint32_t result);
void Disarm();
bool Active();
Result Last();
void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& out);
}
