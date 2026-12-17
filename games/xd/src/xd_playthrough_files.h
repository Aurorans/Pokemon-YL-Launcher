#ifndef XD_PLAYTHROUGH_FILES_H
#define XD_PLAYTHROUGH_FILES_H

#include <playthrough.h>
#include <xd_save.h>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace xd::playthrough {

std::filesystem::path CardFolder();
std::filesystem::path SetupFolder();

struct SaveId {
  bool found = false;
  std::string key;
  std::string trainer;
  uint32_t trainerId = 0, secretId = 0;
  std::filesystem::path file;
  std::string error;
};

SaveId SaveIdOf(const std::vector<uint8_t>& saveFile);
SaveId SaveIdOnCard();
bool RemapCardSave(const SaveId& id, const xd::save::IdRemap& map, size_t& changed, std::string& error);
bool KeepExtensionPaired(const std::vector<uint8_t>& oldFile, const std::vector<uint8_t>& newFile);
std::filesystem::path SetupFileFor(const SaveId& id);
void LeaveOutModeOnlyMods(engine::playthrough::Setup& setup, const std::vector<engine::mods::ModFolder>& found, const std::string& modeMod = std::string());
void LeaveOutModeOnlyMods(engine::playthrough::Setup& setup);
bool SaveDataOf(const SaveId& id, std::vector<uint8_t>& data, std::vector<uint8_t>* fileBytes = nullptr);
bool BackupCardSave(const SaveId& id, std::string& error);

struct PlaceInfo {
  std::string id, name, version;
};
std::vector<PlaceInfo> PlacesInActiveSave();
bool TakePlacesOut(const std::vector<std::string>& ids, const std::function<std::vector<std::string>(const std::string& id)>& roomsOf, std::string& error);

bool ActiveSaveHasSetup();
std::string ChoiceInActiveSave(const std::string& modId, const std::string& choiceId);
bool ChangeChoiceInSetupFile(const std::filesystem::path& setupFile, const engine::playthrough::ModUse& use, const std::string& choiceId, const std::string& value, std::string& error);
bool ChangeChoiceInActiveSave(const engine::playthrough::ModUse& use, const std::string& choiceId, const std::string& value, std::string& error);

bool LooksOrSound(const std::string& path, int fsysType);

}

#endif
