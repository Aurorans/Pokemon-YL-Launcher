#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace xd::teams {

struct Member {
  uint16_t species = 0;
  uint8_t level = 50;
  uint16_t item = 0;
  uint16_t moves[4] = {0, 0, 0, 0};
  uint8_t nature = 0;
  uint8_t ability = 0;
  uint8_t friendship = 0;
  uint8_t iv[6] = {15, 15, 15, 15, 15, 15};
  uint8_t ev[6] = {0, 0, 0, 0, 0, 0};
  uint16_t shadow = 0;
  uint8_t catchRate = 0;
  bool shiny = false;
};

struct Team {
  std::vector<Member> members;
  bool hasAiItems = false;
  uint16_t aiItems[4] = {0, 0, 0, 0};
};

std::string Check(const Team& team);
std::string SetFoeTeam(int slot, const Team& team);
std::string LendTeam(const Team& team);
void Clear();
bool Armed();
bool LendInUse();
bool MakeShiny(void* pokemon, uint32_t trainerRnd);
bool ResetShadowRecord(uint32_t row);
int MakeRecords(const std::vector<Member>& members, std::vector<std::vector<uint8_t>>& out, size_t recordBytes, uint32_t* stream = nullptr);

struct FoeMember {
  int slot = 0;
  uint16_t row = 0;
  uint16_t species = 0;
  uint8_t level = 0;
  bool shadow = false;
};
struct FoeEdit {
  int member = 0;
  uint16_t species = 0;
  uint16_t moves[4] = {0, 0, 0, 0};
  uint16_t was = 0;
};
using FoeEditHook = void (*)(uint16_t battle, uint16_t trainer, int fightKind, int fixedAction, const std::vector<FoeMember>& members);
void SetFoeEditHook(FoeEditHook hook);
std::string StageFoeEdit(const FoeEdit& edit);

}
