#ifndef ENGINE_AUDIO_CACHE_H
#define ENGINE_AUDIO_CACHE_H

#include "audio_stream.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace engine::audio {

constexpr uint32_t kStreamConverterVersion = 1;

std::string StreamCacheKey(const std::vector<uint8_t>& source, const std::string& params);

bool LoadCachedStream(const std::filesystem::path& folder, const std::string& key, BuildResult& out);
bool StoreCachedStream(const std::filesystem::path& folder, const std::string& key, const BuildResult& result);
size_t PruneStreamCache(const std::filesystem::path& folder, uint64_t maxBytes);

}

#endif
