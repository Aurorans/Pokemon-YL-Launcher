#ifndef XD_ONLINE_TEAM_H
#define XD_ONLINE_TEAM_H

#include "online_room.h"

#include <rulesets.h>
#include <xd_legality.h>
#include <xd_save.h>

#include <filesystem>
#include <string>
#include <vector>

namespace xd::online {

constexpr size_t kMaxTeam = 6;

std::string EncodeTeam(const std::vector<xd::save::Pokemon>& team, uint32_t editedMask = 0);
bool DecodeTeam(const std::string& line, std::vector<xd::save::Pokemon>& out, std::string* why, uint32_t* editedMask = nullptr);
uint32_t EditedShadowMask(const std::vector<xd::save::Pokemon>& team, const std::vector<std::string>& orders);
std::vector<std::string> EditorOrdersOfCardRoot(const std::filesystem::path& cardRoot, const std::vector<uint8_t>& saveFileData);
std::vector<std::string> EditorOrdersBesideSave(const std::filesystem::path& savePath, const std::vector<uint8_t>& saveFileData);
std::vector<std::string> GameOptionsOfCardRoot(const std::filesystem::path& cardRoot, const std::vector<uint8_t>& saveFileData);
std::vector<uint8_t> ShadowSectionBesideSave(const std::filesystem::path& savePath, const std::vector<uint8_t>& saveFileData);

uint32_t PurifiedExtraMask(const std::vector<xd::save::Pokemon>& team, const std::vector<uint8_t>& shadowSection);
int ClearPurifiedExtraRows(std::vector<xd::save::Pokemon>& team, uint32_t purifiedMask, uint32_t* editedMask = nullptr);

std::vector<std::string> CheckTeam(const std::vector<xd::save::Pokemon>& team, const xd::legality::Rules& rules, const RoomRules& room, uint32_t editedMask = 0,
                                   uint32_t purifiedMask = 0);
bool IsGen57Row(const xd::legality::Rules& rules, uint16_t species);
int SpeciesGenOfRow(const xd::legality::Rules& rules, uint16_t species);
bool ApplyFormat(RoomRules& room, std::string* error);
const engine::rulesets::Format* RoomFormat(const RoomRules& room);
std::vector<std::string> CheckTeamFormat(const std::vector<xd::save::Pokemon>& team, const xd::legality::Rules& rules, const RoomRules& room);

std::vector<engine::rulesets::MemberProblem> CheckTeamMembers(const std::vector<xd::save::Pokemon>& team, const xd::legality::Rules& rules, const RoomRules& room);

}

#endif
