#pragma once
#include <filesystem>
#include <string>

#include "mods.h"

namespace xd {
bool AutoMakeMod(const engine::mods::Manifest& manifest, const std::filesystem::path& modFolder, std::string& error);
bool MakeStaleMod(const engine::mods::Manifest& manifest, const std::filesystem::path& modFolder, const std::string& madeVersion);
}
