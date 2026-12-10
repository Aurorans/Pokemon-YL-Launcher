#ifndef XD_ONLINE_SETUPS_H
#define XD_ONLINE_SETUPS_H

#include "online_room.h"

#include <filesystem>
#include <string>
#include <vector>

namespace xd::online {

std::string ShareCode(const RoomRules& r);
bool ParseShareCode(const std::string& code, RoomRules& out, std::string* error);

struct SavedSetup {
  std::string name;
  RoomRules rules;
};
std::vector<SavedSetup> ListSetups(const std::filesystem::path& settingsFolder);
bool SaveSetup(const std::filesystem::path& settingsFolder, const std::string& name, const RoomRules& r, std::string* error);
bool DeleteSetup(const std::filesystem::path& settingsFolder, const std::string& name);
std::string CleanSetupName(const std::string& name);
std::string NextSetupName(const std::filesystem::path& settingsFolder);

}

#endif
