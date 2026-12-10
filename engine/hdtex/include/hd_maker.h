#pragma once

#include "disc_textures.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace engine::hdtex {

struct ToolInfo {
  std::string url;
  std::string sha256;
  std::string system;
  std::string exeName;
  uint64_t bytes = 0;
};
ToolInfo OfficialTool();
std::string ToolLicenceText();

bool ToolInstalled(const std::filesystem::path& folder, std::filesystem::path* exe = nullptr);
bool InstallTool(const std::filesystem::path& folder, std::string& error,
                 const std::function<bool(uint64_t, uint64_t)>& progress);

struct Image {
  uint32_t w = 0, h = 0;
  std::vector<uint8_t> rgba;
};
bool ReadPng(const std::filesystem::path& file, Image& out);
bool WritePng(const std::filesystem::path& file, uint32_t w, uint32_t h, const uint8_t* rgba, bool hasAlpha, int level = 6);

void BleedColour(std::vector<uint8_t>& rgba, uint32_t w, uint32_t h);
bool LooksTiling(const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h);
double ColourMatch(std::vector<uint8_t>& result, const std::vector<uint8_t>& original, uint32_t w, uint32_t h, uint32_t s,
                   bool wrap, int radius = 3);
double MeanColourDifference(const std::vector<uint8_t>& result, const std::vector<uint8_t>& original, uint32_t w, uint32_t h,
                            uint32_t s);

bool UpscaleLooksBroken(const std::vector<uint8_t>& result, const std::vector<uint8_t>& original, uint32_t w, uint32_t h,
                        uint32_t s, std::string* why = nullptr);

struct ExtraSource {
  FileSource files;
  std::map<std::string, Image> larger;
};

struct MakerOptions {
  std::filesystem::path toolExe;
  std::filesystem::path models;
  std::filesystem::path work;
  std::filesystem::path pack;
  uint32_t scale = 2;
  std::string model = "realesrgan-x4plus";
  uint32_t batch = 48;
  uint32_t minSide = 16;
  bool colourMatch = true;
  bool includeCharacters = false;
  bool includeEffects = false;
  bool includeInterface = true;
  std::string gpu;
  uint64_t limit = 0;
  std::vector<std::string> only;
  bool planOnly = false;
  std::vector<std::vector<uint8_t>> fontTables;
  std::vector<std::string> flatArtUpscaled;
  std::vector<ExtraSource> extras;
};

struct MakerProgress {
  const char* phase = "";
  uint64_t done = 0, total = 0;
  std::string detail;
};

struct MakerResult {
  bool ok = false, cancelled = false;
  std::string error;
  uint64_t candidates = 0;
  uint64_t made = 0, resumed = 0, tooSmall = 0, failed = 0;
  uint64_t upToDate = 0, adopted = 0, toMake = 0, toRemake = 0;
  uint64_t redone = 0;
  uint64_t rejected = 0;
  uint64_t skippedByClass[6] = {};
  uint64_t flatArt = 0;
  uint64_t extraCandidates = 0;
  uint64_t extraLarger = 0;
  uint64_t sharpLetters = 0;
  bool sharpMade = false;
  uint64_t packBytes = 0;
  double seconds = 0, colourChange = 0;
};

std::string RecipeFor(TexClass cls, uint32_t w, uint32_t h, const MakerOptions& o);
std::string RecipeForLarger(TexClass cls, uint32_t w, uint32_t h, uint32_t lw, uint32_t lh, const MakerOptions& o);
bool IsFlatArt(const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h);
std::string SourceHash(const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h);

MakerResult MakePack(const FileSource& source, const MakerOptions& options,
                     const std::function<bool(const MakerProgress&)>& progress);

}
