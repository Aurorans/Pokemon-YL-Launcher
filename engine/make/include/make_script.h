#ifndef ENGINE_MAKE_SCRIPT_H
#define ENGINE_MAKE_SCRIPT_H

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace engine::make {

constexpr int kMakeApi = 2;

struct DiscAccess {
  std::string id;
  std::string dolSha1;
  std::function<bool(const std::string& name, std::vector<uint8_t>& bytes)> read;
  std::function<std::vector<std::string>()> list;
};

struct RenderRequest {
  std::vector<std::pair<std::string, std::string>> choices;
  std::vector<std::pair<std::string, std::string>> items;
  int size = 1024;
  std::filesystem::path made;
};

struct Caps {
  size_t fileBytes = 64u << 20;
  size_t totalBytes = 256u << 20;
  size_t files = 5000;
  size_t readBytes = 128u << 20;
  size_t openArchives = 16;
};

struct Env {
  std::filesystem::path modFolder;
  std::filesystem::path outFolder;
  std::string script;
  std::string modId, modVersion, modName, modGame;
  int makeApi = 1;
  DiscAccess disc;
  std::map<std::string, DiscAccess> extraDiscs;
  std::function<bool(const RenderRequest&, std::map<std::string, std::vector<uint8_t>>& pictures, std::string& why)> render;
  std::function<void(const std::string& line)> say;
  std::function<void(const std::string& line)> log;
  uint32_t steps = 100000000;
  size_t memoryBytes = 256u << 20;
  uint64_t workBudget = uint64_t(3) << 30;
  double seconds = 1500;
  Caps caps;
};

struct Result {
  bool ok = false;
  int code = 0;
  std::string error;
  int made = 0;
  long long bytes = 0;
};

Result Run(const Env& env);

bool SafeRelativePath(const std::string& path, std::string& why);

}

#endif
