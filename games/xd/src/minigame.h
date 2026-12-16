#ifndef XD_MINIGAME_H
#define XD_MINIGAME_H

#include <script_host.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace xd::minigame {

void RegisterApis(engine::script::Host& host);
void SetModFolders(const std::vector<std::pair<std::string, std::filesystem::path>>& folders, const std::string& layoutTarget);
void Reset();

bool Queued();
void Run();
bool Running();
bool TakeResult(int32_t& out);

void Draw();

struct Last {
  int64_t result = 0;
  uint32_t ticks = 0;
  int how = 0;
};
Last LastRun();

}

extern "C" {
int32_t PortXD_MinigameTakeResult(int32_t* out);
}

#endif
