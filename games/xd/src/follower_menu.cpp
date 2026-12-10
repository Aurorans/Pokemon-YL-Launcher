#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "data/xd_data_mods.h"
#include "xd_scripts.h"

extern "C" {
int32_t menuOpen(int32_t menuID, int32_t flag);
int32_t menuGetCursor(int32_t id);
void* menuDataBiosGetPtr(int32_t menuID);
void* PortXD_RealMenuItemPtr(int32_t menuID, uint32_t index);
void winSpriteSetDisp(void* sprite, bool on);
}
namespace xd::follower {
int MenuState(int partySlot);
void MenuChoice(int partySlot);
}

namespace {
struct Item {
  uint8_t flags;
  uint8_t flags2;
  uint8_t unk2, unk3;
  uint16_t imageId;
  int16_t x, y, w, h;
  int16_t spriteId;
  uint32_t msgId;
  void* hook;
  int16_t next;
  int16_t unk1A;
};
static_assert(sizeof(Item) == 0x28, "the item table's entry");
struct MenuDataView {
  uint8_t type, unk1[2], dispMax;
  uint8_t unk4[2];
  uint16_t itemIndex;
};
constexpr int kPlateId = 32000, kStopId = 32001, kTextId = 32002;
constexpr uint32_t kFollowMsg = (xd::data::kAddedTextGroup << 20) | 0xFFE01u, kPutAwayMsg = (xd::data::kAddedTextGroup << 20) | 0xFFE02u;

Item sExt[3];
int32_t sWindow = 0;
int sNewRow = -1;
void HookNewPlate(void*, void* sprite) { winSpriteSetDisp(sprite, menuGetCursor(sWindow) == sNewRow); }
void HookLastPlate(void*, void* sprite) { winSpriteSetDisp(sprite, menuGetCursor(sWindow) == sNewRow + 1); }
bool sOn = false;
struct Saved { Item* item; Item was; };
std::vector<Saved> sSaved;

Item* Real(int32_t menu, int idx) { return static_cast<Item*>(PortXD_RealMenuItemPtr(menu, static_cast<uint32_t>(idx))); }

void Dump(int32_t menu) {
  static bool done[2] = {false, false};
  bool& d = done[menu == 0x5A ? 1 : 0];
  if (d) return;
  d = true;
  auto* m = static_cast<MenuDataView*>(menuDataBiosGetPtr(menu));
  if (m == nullptr) return;
  std::fprintf(stderr, "[follower menu] window 0x%X: first item %u\n", menu, m->itemIndex);
  int idx = m->itemIndex;
  for (int n = 0; n < 64; n++) {
    Item* it = Real(menu, idx);
    if (it == nullptr) break;
    std::fprintf(stderr, "[follower menu]   item %d: flags %02x img %u x %d y %d w %d h %d sprite %d msg 0x%X hook %p next %d\n", idx, it->flags, it->imageId,
                 it->x, it->y, it->w, it->h, it->spriteId, it->msgId, it->hook, it->next);
    if (it->flags & 0x40) break;
    idx = it->next;
  }
}

void Keep(Item* it) {
  for (const Saved& s : sSaved)
    if (s.item == it) return;
  sSaved.push_back({it, *it});
}
void PutBack() {
  for (auto it = sSaved.rbegin(); it != sSaved.rend(); ++it) *it->item = it->was;
  sSaved.clear();
  sOn = false;
}

bool LayOut(int32_t menu, uint32_t msg) {
  auto* m = static_cast<MenuDataView*>(menuDataBiosGetPtr(menu));
  if (m == nullptr) return false;
  struct Row { int plate = -1, stop = -1, text = -1; };
  std::vector<int> frame, plates, stops, texts;
  int idx = m->itemIndex;
  for (int n = 0; n < 64; n++) {
    Item* it = Real(menu, idx);
    if (it == nullptr) return false;
    if (it->flags & 0x80) stops.push_back(idx);
    else if (it->msgId != 0) texts.push_back(idx);
    else if (it->hook != nullptr) plates.push_back(idx);
    else frame.push_back(idx);
    if (it->flags & 0x40) break;
    idx = it->next;
  }
  const size_t rows = stops.size();
  if (rows < 2 || plates.size() != rows || texts.size() != rows || frame.empty() || !(Real(menu, texts.back())->flags & 0x40)) return false;
  const int16_t step = static_cast<int16_t>(Real(menu, stops[rows - 1])->y - Real(menu, stops[rows - 2])->y);
  if (step <= 0 || step > 60) return false;
  int16_t top = 0x7FFF;
  for (int f : frame) top = std::min<int16_t>(top, Real(menu, f)->y);
  sExt[0] = *Real(menu, plates[rows - 2]);
  sExt[1] = *Real(menu, stops[rows - 2]);
  sExt[2] = *Real(menu, texts[rows - 2]);
  sExt[2].msgId = msg;
  for (Item& e : sExt) e.flags &= static_cast<uint8_t>(~0x40);
  sSaved.clear();
  for (int f : frame) {
    Item* it = Real(menu, f);
    if (it->y == top) Keep(it), it->y = static_cast<int16_t>(it->y - step);
    else if (it->h > step) Keep(it), it->y = static_cast<int16_t>(it->y - step), it->h = static_cast<int16_t>(it->h + step);
  }
  for (size_t r = 0; r + 1 < rows; r++)
    for (int i : {plates[r], stops[r], texts[r]}) Keep(Real(menu, i)), Real(menu, i)->y = static_cast<int16_t>(Real(menu, i)->y - step);
  Keep(Real(menu, plates[rows - 1]));
  sWindow = menu, sNewRow = static_cast<int>(rows) - 1;
  if (sExt[0].hook != nullptr) sExt[0].hook = reinterpret_cast<void*>(&HookNewPlate);
  if (Item* last = Real(menu, plates[rows - 1]); last->hook != nullptr) last->hook = reinterpret_cast<void*>(&HookLastPlate);
  Item* stopAbove = Real(menu, stops[rows - 2]);
  Keep(stopAbove);
  sExt[1].next = stopAbove->next;
  sExt[0].next = kStopId;
  stopAbove->next = kPlateId;
  Item* textAbove = Real(menu, texts[rows - 2]);
  Keep(textAbove);
  sExt[2].next = textAbove->next;
  textAbove->next = kTextId;
  sOn = true;
  return true;
}
}

extern "C" int PortXD_FollowerMenuTexts(void) { return xd::scripts::ActiveText().empty() ? 0 : 1; }

extern "C" void* PortXD_FollowerMenuItem(uint32_t index) {
  if (!sOn) return nullptr;
  if (index == kPlateId) return &sExt[0];
  if (index == kStopId) return &sExt[1];
  if (index == kTextId) return &sExt[2];
  return nullptr;
}

extern "C" int32_t PortXD_PartyActionOpen(int32_t menuID, int32_t flag) {
  if (menuID != 0x4F && menuID != 0x5A) return menuOpen(menuID, flag);
  PutBack();
  if (std::getenv("XD_FOLLOWER_MENU_DUMP") != nullptr) Dump(menuID);
  const int slot = menuGetCursor(0x4C);
  const int state = xd::follower::MenuState(slot);
  if (state == 0 || !LayOut(menuID, state == 2 ? kPutAwayMsg : kFollowMsg)) return menuOpen(menuID, flag);
  auto* m = static_cast<MenuDataView*>(menuDataBiosGetPtr(menuID));
  int last = -1;
  for (int idx = m->itemIndex, n = 0; n < 64; n++) {
    Item* it = idx >= 32000 ? &sExt[idx - kPlateId] : Real(menuID, idx);
    if (it->flags & 0x80) last = idx;
    if (it->flags & 0x40) break;
    idx = it->next;
  }
  const int32_t r = menuOpen(menuID, flag);
  std::fprintf(stderr, "[follower menu] window 0x%X (party slot %d, row %s) answered %d\n", menuID, slot + 1, state == 2 ? "PUT AWAY" : "FOLLOW", r);
  if (r == kStopId) {
    xd::follower::MenuChoice(slot);
    return last;
  }
  return r;
}
