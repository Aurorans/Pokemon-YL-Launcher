#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <string>

namespace engine::hdtex {

constexpr const char* kManifestFile = "maker_manifest.tsv";

struct ManifestEntry {
  std::string cls;
  std::string source;
  std::string recipe;
  std::string file;
  uint64_t bytes = 0;
};

struct Manifest {
  std::map<std::string, ManifestEntry> entries;
  bool existed = false;
};

Manifest ReadManifest(const std::filesystem::path& pack);
bool WriteManifest(const std::filesystem::path& pack, const Manifest& m);
bool AppendManifest(const std::filesystem::path& pack, const std::string& stem, const ManifestEntry& e);
std::string ManifestLine(const std::string& stem, const ManifestEntry& e);

std::string LegacyRecipe(const std::filesystem::path& pack);

bool PngSize(const std::filesystem::path& file, uint32_t& w, uint32_t& h);

enum class PlanAction : uint8_t {
  UpToDate,
  Adopt,
  Make,
  Remake,
};
const char* PlanActionName(PlanAction a);

struct PlanInput {
  std::string stem, cls, source, recipe;
  uint32_t outW = 0, outH = 0;
};
struct PlanDecision {
  PlanAction action = PlanAction::Make;
  bool needsWork = true;
  ManifestEntry entry;
};
struct PackFiles {
  std::function<bool(const std::string& file, uint64_t& bytes)> fileSize;
  std::function<bool(const std::string& file, uint32_t& w, uint32_t& h)> pngSize;
  static PackFiles OnDisk(const std::filesystem::path& pack);
};
PlanDecision PlanPicture(const PlanInput& in, const Manifest& m, const std::string& legacyRecipe, const PackFiles& files);

}
