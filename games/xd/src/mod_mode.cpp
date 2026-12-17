#include "xd_mod_mode.h"

#include "xd_playthrough.h"
#include "xd_playthrough_files.h"
#include "xd_save_picker.h"
#include "xd_speedrun.h"
#include "xd_user_folder.h"

#include <dolphin/types.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <system_error>
#include <vector>

struct GSthread;
extern "C" {
GSthread* GSthreadCreate(u8 affinity, u32 group, u32 stackSize, u8 usesFPU, u8 autoStart, void* entry);
s32 GSfloorGetCurrent(void);
s32 GSfloorGetCurrentFloorGroupID(void);
bool GSfloorIsFloorPushed(void);
void floorLink(u32 floorID, u32 posIndex);
u8 fightIsFight(void);
void dbgMenuFlagSetEtc(s32 index);
extern u32* flag_etc_number;
}

namespace xd::scripts {
int OwnFloor(const std::string& mod, const std::string& room);
bool IsOwnFloor(const std::string& mod, int floor);
}

namespace xd::modmode {

namespace fs = std::filesystem;

namespace {

std::vector<Entry> sEntries;

void SetEnv(const char* name, const char* value) {
#ifdef _WIN32
  SetEnvironmentVariableA(name, value);
#else
  if (value != nullptr) setenv(name, value, 1);
  else unsetenv(name);
#endif
}

const Entry* ActiveEntry() {
  const std::string& a = Active();
  if (a.empty()) return nullptr;
  for (const Entry& e : sEntries) {
    if (e.mod + "/" + e.id == a) return &e;
  }
  return nullptr;
}

fs::path RootOf(const std::string& modAndId) {
#ifdef _WIN32
  const wchar_t* dir = _wgetenv(L"XD_CARD_DIR");
#else
  const char* dir = std::getenv("XD_CARD_DIR");
#endif
  const fs::path base = dir != nullptr && dir[0] != 0 ? fs::path(dir) : SaveDataFolder(UsingXGSaves());
  return base / L"mod_modes" / FolderOf(modAndId);
}

bool HasSave(const fs::path& root) {
  std::error_code ec;
  if (!fs::is_directory(root, ec)) return false;
  xd::CardRootScope scope(root);
  return xd::playthrough::SaveIdOnCard().found;
}

bool sNewGame = false;
bool sStoryDone = false;
bool sSeenRoom = false;
int sStable = 0, sLastFloor = -1, sCooldown = 0;
volatile bool sThreadBusy = false;
int sThreadStory = 0, sThreadFloor = 0, sThreadEntrance = 0;

void ThreadEntry(void) {
  if (sThreadStory > 0) {
    std::fprintf(stderr, "[mode] story point %d set\n", sThreadStory);
    dbgMenuFlagSetEtc(sThreadStory);
  } else {
    std::fprintf(stderr, "[mode] back into the mode's room (floor %d, entrance %d)\n", sThreadFloor, sThreadEntrance);
    floorLink(static_cast<u32>(sThreadFloor), static_cast<u32>(sThreadEntrance));
  }
  sThreadBusy = false;
}

void StartThread(int story, int floor, int entrance) {
  sThreadStory = story, sThreadFloor = floor, sThreadEntrance = entrance;
  sThreadBusy = true;
  if (GSthreadCreate(1, static_cast<u32>(GSfloorGetCurrentFloorGroupID()), 0x4000, 1, 1, reinterpret_cast<void*>(&ThreadEntry)) == nullptr) {
    sThreadBusy = false;
    std::fprintf(stderr, "[mode] the game has no free task for the mode's step (tried again later)\n");
  }
}

}

bool Add(const Entry& e, std::string& why) {
  for (auto it = sEntries.begin(); it != sEntries.end(); ++it) {
    if (it->mod == e.mod && it->id == e.id) {
      *it = e;
      return true;
    }
  }
  if (sEntries.size() >= 2) {
    why = "at most 2 VS MODE rows in all (the menu's window has room for no more)";
    return false;
  }
  if (e.room.empty()) {
    why = "a mode needs room = \"<one of the mod's own rooms>\"";
    return false;
  }
  sEntries.push_back(e);
  return true;
}

void ClearMod(const std::string& mod) {
  sEntries.erase(std::remove_if(sEntries.begin(), sEntries.end(), [&](const Entry& e) { return e.mod == mod; }), sEntries.end());
}

size_t Count() { return sEntries.size(); }
const Entry* At(size_t i) { return i < sEntries.size() ? &sEntries[i] : nullptr; }

const std::string& Active() {
  static const std::string active = [] {
    const char* v = std::getenv("XD_MOD_MODE");
    std::string s = v != nullptr ? v : "";
    if (!s.empty()) std::fprintf(stderr, "[mode] this run is the mode \"%s\": its own memory card, the player's settings are not written\n", s.c_str());
    return s;
  }();
  return active;
}

bool Enter(size_t i) {
  const Entry* e = At(i);
  if (e == nullptr) return false;
  if (!Active().empty()) {
    std::fprintf(stderr, "[mode] already in a mode: the row does nothing\n");
    return false;
  }
  const std::string key = e->mod + "/" + e->id;
  const fs::path root = RootOf(key);
  std::error_code ec;
  fs::create_directories(root, ec);
  const bool hasSave = HasSave(root);
  std::fprintf(stderr, "[mode] VS MODE > %s chosen: starting again in the mode \"%s\" (%s; card %s)\n", e->label.c_str(), key.c_str(),
               hasSave ? "CONTINUE" : "NEW GAME", root.u8string().c_str());
  SetEnv("XD_MOD_MODE", key.c_str());
  xd::picker::SetForRestart(hasSave ? xd::picker::Intent::Continue : xd::picker::Intent::NewGame);
  xd::pt::RestartNow("a mod's mode chosen on VS MODE");
  return true;
}

bool Leave() {
  if (Active().empty()) return false;
  std::fprintf(stderr, "[mode] leaving the mode \"%s\": starting again on the player's own save\n", Active().c_str());
  SetEnv("XD_MOD_MODE", nullptr);
  xd::picker::SetForRestart(xd::picker::Intent::Title);
  xd::pt::RestartNow("leaving a mod's mode");
  return true;
}

void MenuTopFloorLink(int floor, int pos) {
  const Entry* e = ActiveEntry();
  if (e != nullptr && floor == 0xB6) {
    const int room = xd::scripts::OwnFloor(e->mod, e->room);
    if (room > 0) {
      std::fprintf(stderr, "[mode] New Game in the mode: the opening skipped, first floor = the mod's room \"%s\" (floor %d, entrance %d)\n", e->room.c_str(), room,
                   e->entrance);
      sNewGame = true;
      if (e->story > 0 && flag_etc_number != nullptr && static_cast<u32>(e->story) < *flag_etc_number) {
        std::fprintf(stderr, "[mode] story point %d set before the first floor (no detour through the story's place)\n", e->story);
        dbgMenuFlagSetEtc(e->story);
        sStoryDone = true;
      }
      floorLink(static_cast<u32>(room), static_cast<u32>(e->entrance));
      return;
    }
    std::fprintf(stderr, "[mode] the mode's room \"%s\" is not one of %s's rooms: the game's own opening\n", e->room.c_str(), e->mod.c_str());
  }
  floorLink(static_cast<u32>(floor), static_cast<u32>(pos));
}

void Frame() {
  const Entry* e = ActiveEntry();
  if (e == nullptr || sThreadBusy) return;
  static const xd::picker::Intent startIntent = xd::picker::Current();
  if (!sNewGame && !xd::speedrun::MapStarted() && !(startIntent == xd::picker::Intent::Continue && xd::picker::Current() == xd::picker::Intent::None)) return;
  const int room = xd::scripts::OwnFloor(e->mod, e->room);
  if (room <= 0) return;
  const int cur = GSfloorGetCurrent();
  if (cur <= 0 || fightIsFight() != 0 || GSfloorIsFloorPushed()) {
    sStable = 0;
    return;
  }
  if (cur != sLastFloor) sLastFloor = cur, sStable = 0, sCooldown = 0;
  if (sCooldown > 0) {
    sCooldown--;
    return;
  }
  if (++sStable < 60) return;
  if (cur == room || xd::scripts::IsOwnFloor(e->mod, cur)) {
    sSeenRoom = true;
    if (cur == room && sNewGame && !sStoryDone) {
      sStoryDone = true;
      if (e->story > 0 && flag_etc_number != nullptr && static_cast<u32>(e->story) < *flag_etc_number) {
        StartThread(e->story, room, e->entrance);
        sCooldown = 600;
      }
    }
    return;
  }
  if (sSeenRoom) {
    StartThread(0, room, e->entrance);
    sCooldown = 600;
  }
}

}

extern "C" void PortXD_MenuTopFloorLink(s32 floor, s32 pos) { xd::modmode::MenuTopFloorLink(floor, pos); }
