#include "xd_added_rows.h"
#include "data/xd_objects.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

extern "C" {
void peopleClose(uint32_t group, uint32_t id, uint8_t freeRes);
void* peopleGet(uint32_t group, uint32_t id);
int32_t peopleGetMoveSctID(uint32_t group, uint32_t id);
uint8_t peopleExecMoveScript(uint32_t group, uint32_t id, uint32_t func);
int32_t GSfloorGetCurrent(void);
void* floorDataBiosGetPtr(uint32_t key);
uint32_t floorDataBiosGetGroupID(void* floor);
uint8_t floorIsContinueMode(void);
}

namespace {
uint32_t RoomGroup() {
  void* floor = floorDataBiosGetPtr(static_cast<uint32_t>(GSfloorGetCurrent()));
  return floor != nullptr ? floorDataBiosGetGroupID(floor) : 0;
}
struct Kept { uint32_t group, id; };
std::vector<Kept> sKept;
uint32_t sKeptGroup = 0;

bool ModsAddObjects() {
  for (const engine::mods::AddedRow& r : xd::added::Rows()) {
    if (r.table == "floor_chars" || r.table == "floor_tresure_list") return true;
  }
  return false;
}
}

extern "C" void PortXD_RestoreClose(uint32_t group, uint32_t id, uint8_t freeRes) {
  const bool person = id >= xd::objects::kModPeopleBase && id < 0x10000u;
  const bool chest = (id & 0xFFFF0000u) == 0x7FFF0000u;
  if ((person || chest) && group != 0 && group == RoomGroup() && peopleGet(group, id) != nullptr && ModsAddObjects()) {
    if (sKeptGroup != group) sKept.clear(), sKeptGroup = group;
    if (person) sKept.push_back({group, id});
    std::fprintf(stderr, "[mods] CONTINUE: the %s %u of room group %u was added by a mod and is not in the save: kept, as on a fresh entry\n",
                 person ? "person" : "chest", person ? id : (id & 0xFFFFu), group);
    return;
  }
  peopleClose(group, id, freeRes);
}

extern "C" void PortXD_ContinuePeopleFrame(void) {
  if (sKept.empty() || floorIsContinueMode() != 0) return;
  std::vector<Kept> list;
  list.swap(sKept);
  if (list.front().group != RoomGroup()) return;
  size_t present = 0;
  for (const Kept& k : list) {
    if (peopleGet(k.group, k.id) == nullptr) continue;
    present++;
    const int32_t sct = peopleGetMoveSctID(k.group, k.id);
    if (sct != 0) peopleExecMoveScript(k.group, k.id, static_cast<uint32_t>(sct));
  }
  std::fprintf(stderr, "[mods] CONTINUE: %zu mod person(s) of the room set up\n", present);
}
