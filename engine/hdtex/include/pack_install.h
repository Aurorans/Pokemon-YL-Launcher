#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

namespace engine::hdtex {

struct PackInstallRequest {
  std::filesystem::path zip;
  std::string zipName;
  std::filesystem::path texturesRoot;
  std::filesystem::path workFolder;
  uint64_t spareBytes = 256ull << 20;
  std::function<void(size_t filesDone, size_t files, uint64_t bytesDone, uint64_t bytes)> progress;
  std::function<bool()> stop;
};

struct PackInstallResult {
  bool ok = false;
  bool replaced = false;
  bool cancelled = false;
  bool looksLikeMod = false;
  std::string name;
  std::filesystem::path folder;
  uint64_t pictures = 0;
  uint64_t ddsPictures = 0;
  uint64_t bytes = 0;
  uint64_t skippedFiles = 0;
  std::string error;
};

std::string PackNameFor(const std::filesystem::path& unpacked, const std::string& zipName, const std::string& gameId,
                        std::filesystem::path& content);

PackInstallResult InstallPackZip(const PackInstallRequest& request);

bool RemovePackFolder(const std::filesystem::path& texturesRoot, const std::filesystem::path& folder, std::string& error);

}
