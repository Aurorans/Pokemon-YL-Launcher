#ifndef XD_SOUNDS_H
#define XD_SOUNDS_H

#include <mods.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace xd::sound {

void BuildSounds(engine::mods::RowsJob& job);

long SongNumber(const std::string& name);

void SetSongCache(const std::filesystem::path& folder);
void SetBusyHook(void (*hook)(bool));

void SetTaken(uint32_t sndFiles, uint32_t sndData);

}

#endif
