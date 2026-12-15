#include <game/winwork.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "i18n.h"
#include "xd_mod_mode.h"

#include <dolphin/pad.h>

extern "C" {
void menuTitleCursorAnime(void* w, void* s);
void winSpriteSetDisp(void* sprite, bool on);
int32_t winSpriteGetLayerID(void* window, void* sprite);
void msgctrlSetValue(int32_t id, uintptr_t value);
void GSmsgPrint2(int32_t layer, int32_t x, int32_t y, uint32_t color, uint32_t msg);
void* PortXD_RealMenuItemPtr(int32_t menuID, uint32_t index);
bool PortXD_VsRowEnabled(void);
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
using Hook = void (*)(void*, void*);

constexpr int32_t kMenu = 0x118;
constexpr int kBackFrame = 114, kBackBase = 109, kBackText = 115, kDesc = 116, kLastPanel = 113;
constexpr int kFrameId = 30100, kBaseId = 30101, kTextId = 30102;
constexpr int kRowX = 48, kRowY = 297;
const char16_t* Wide(const char* utf8, std::u16string& keep) {
  keep.clear();
  for (const unsigned char* p = reinterpret_cast<const unsigned char*>(utf8); *p != 0;) {
    const unsigned c = *p;
    const int extra = c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    unsigned cp = extra == 0 ? c : extra == 1 ? (c & 0x1Fu) : (c & 0x0Fu);
    p++;
    for (int i = 0; i < extra && (*p & 0xC0) == 0x80; i++, p++) cp = cp << 6 | (*p & 0x3Fu);
    keep.push_back(static_cast<char16_t>(cp));
  }
  return keep.c_str();
}
const char16_t* Label() {
  static std::u16string s;
  return Wide(engine::i18n::Tr("ONLINE BATTLE"), s);
}
const char16_t* Info() {
  static std::u16string s;
  return Wide(engine::i18n::Tr("Battle a friend over the internet."), s);
}

constexpr int kMaxRows = 3;
struct Row {
  Item frame, base, text;
  int mode = -1;
};
Row sRows[kMaxRows];
int sRowCount = 0;
int sChosen = -1;
bool sLaidOut = false;
Hook sRealFrameHook = nullptr, sRealDescHook = nullptr;

Item* Real(int idx) { return static_cast<Item*>(PortXD_RealMenuItemPtr(kMenu, static_cast<uint32_t>(idx))); }

void Say(void* w, void* sprite, const char16_t* text, int y) {
  msgctrlSetValue(0x37, reinterpret_cast<uintptr_t>(text));
  const uint8_t alpha = reinterpret_cast<const uint8_t*>(&static_cast<WinWorkLayout*>(w)->pad_90)[3];
  GSmsgPrint2(winSpriteGetLayerID(w, sprite), 0, y, alpha | 0xFFFFFF00u, 0x4277);
}

void CursorFrame(void* w, void* s, int position) {
  if (static_cast<WinWorkLayout*>(w)->cursor == position) {
    menuTitleCursorAnime(w, s);
    winSpriteSetDisp(s, true);
  } else {
    winSpriteSetDisp(s, false);
  }
}

int RowOfId(int id) {
  const int k = (id - kFrameId) / 3;
  return id >= kFrameId && k < sRowCount ? k : -1;
}

const char16_t* RowLabel(int k) {
  if (sRows[k].mode < 0) return Label();
  static std::u16string keep[kMaxRows];
  const xd::modmode::Entry* e = xd::modmode::At(static_cast<size_t>(sRows[k].mode));
  return Wide(e != nullptr ? e->label.c_str() : "", keep[k]);
}
const char16_t* RowInfo(int k) {
  if (sRows[k].mode < 0) return Info();
  static std::u16string keep[kMaxRows];
  const xd::modmode::Entry* e = xd::modmode::At(static_cast<size_t>(sRows[k].mode));
  return Wide(e != nullptr ? e->info.c_str() : "", keep[k]);
}

void FrameHook(void* w, void* s) {
  const int id = static_cast<SpriteWorkLayout*>(s)->id;
  const int k = RowOfId(id);
  if (k >= 0 && (id - kFrameId) % 3 == 0) CursorFrame(w, s, 2 + k);
  else if (id == kBackFrame) CursorFrame(w, s, 2 + sRowCount);
  else if (sRealFrameHook != nullptr) sRealFrameHook(w, s);
}

void TextHook(void* w, void* s) {
  const int k = RowOfId(static_cast<SpriteWorkLayout*>(s)->id);
  Say(w, s, RowLabel(k >= 0 ? k : 0), 0);
}

void DescHook(void* w, void* s) {
  auto* win = static_cast<WinWorkLayout*>(w);
  const int pos = win->cursor;
  if (pos >= 2 && pos < 2 + sRowCount) {
    Say(w, s, RowInfo(pos - 2), -8);
  } else if (pos == 2 + sRowCount) {
    win->cursor = 2;
    if (sRealDescHook != nullptr) sRealDescHook(w, s);
    win->cursor = static_cast<int16_t>(pos);
  } else if (sRealDescHook != nullptr) {
    sRealDescHook(w, s);
  }
}

void LayOut() {
  if (sLaidOut) return;
  sRowCount = 0;
  if (PortXD_VsRowEnabled()) sRows[sRowCount++].mode = -1;
  for (size_t i = 0; i < xd::modmode::Count() && sRowCount < kMaxRows; i++) sRows[sRowCount++].mode = static_cast<int>(i);
  Item* frame = Real(kBackFrame);
  Item* base = Real(kBackBase);
  Item* text = Real(kBackText);
  Item* desc = Real(kDesc);
  Item* panel = Real(kLastPanel);
  sRealFrameHook = reinterpret_cast<Hook>(frame->hook);
  sRealDescHook = reinterpret_cast<Hook>(desc->hook);
  const int16_t backNext = panel->next;
  const int step = frame->h + 4;
  const bool sideBySide = sRowCount == 2;
  const int pitch = frame->w + 6;
  int16_t prev = -1;
  for (int k = 0; k < sRowCount; k++) {
    Row& r = sRows[k];
    const int x = kRowX + (sideBySide ? k * pitch : 0);
    const int y = kRowY + (sideBySide ? 0 : k * step);
    r.frame = *frame;
    r.frame.x = static_cast<int16_t>(x), r.frame.y = static_cast<int16_t>(y), r.frame.spriteId = 0;
    r.frame.hook = reinterpret_cast<void*>(&FrameHook);
    r.base = *base;
    r.base.x = static_cast<int16_t>(x + 3), r.base.y = static_cast<int16_t>(y + 3);
    r.base.flags &= static_cast<uint8_t>(~0x80);
    r.text = *text;
    r.text.x = static_cast<int16_t>(x + 7), r.text.y = static_cast<int16_t>(y + 10), r.text.w = 136;
    r.text.msgId = 0;
    r.text.flags &= static_cast<uint8_t>(~0x80);
    r.text.hook = reinterpret_cast<void*>(&TextHook);
    r.frame.flags &= static_cast<uint8_t>(~0x40), r.base.flags &= static_cast<uint8_t>(~0x40), r.text.flags &= static_cast<uint8_t>(~0x40);
    const int16_t idFrame = static_cast<int16_t>(kFrameId + 3 * k), idBase = static_cast<int16_t>(kBaseId + 3 * k), idText = static_cast<int16_t>(kTextId + 3 * k);
    if (prev < 0) panel->next = idBase;
    else sRows[k - 1].frame.next = idBase;
    r.base.next = idText;
    r.text.next = idFrame;
    r.frame.next = backNext;
    prev = idFrame;
  }
  if (sRowCount > 2) {
    const int16_t shift = static_cast<int16_t>((sRowCount - 1) * step);
    frame->y = static_cast<int16_t>(frame->y + shift), base->y = static_cast<int16_t>(base->y + shift), text->y = static_cast<int16_t>(text->y + shift);
  }
  frame->hook = reinterpret_cast<void*>(&FrameHook);
  desc->hook = reinterpret_cast<void*>(&DescHook);
  sLaidOut = true;
  std::fprintf(stderr, "[online lobby] VS MODE: %d row(s) added (menu 0x118; %zu of a mod's mode)\n", sRowCount, xd::modmode::Count());
}

}

extern "C" void* PortXD_VsRowItem(int32_t menuID, uint32_t index) {
  if (menuID != kMenu || (!sLaidOut && !PortXD_VsRowEnabled() && xd::modmode::Count() == 0)) return nullptr;
  LayOut();
  const int k = RowOfId(static_cast<int>(index));
  if (k < 0) return nullptr;
  switch ((static_cast<int>(index) - kFrameId) % 3) {
  case 0: return &sRows[k].frame;
  case 1: return &sRows[k].base;
  default: return &sRows[k].text;
  }
}

extern "C" void PortXD_VsRowPad(PADStatus* status, void* window) {
  auto* w = static_cast<WinWorkLayout*>(window);
  if (!sLaidOut || w == nullptr || w->menuID != kMenu || w->state != 2 || w->pad_a4 != 0) return;
  static bool held = false;
  bool a = false;
  for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
    if (status[i].err == PAD_ERR_NONE && (status[i].button & PAD_BUTTON_A) != 0) a = true;
  }
  const bool pressed = a && !held;
  held = a;
  if (!pressed) return;
  const int pos = w->cursor;
  if (pos < 2 || pos >= 2 + sRowCount) return;
  sChosen = pos - 2;
  if (pos != 2) w->cursor = 2;
}

extern "C" int PortXD_VsRowChosenMode(void) {
  if (sChosen < 0 || sChosen >= sRowCount) return sRowCount > 0 ? sRows[0].mode : -2;
  const int m = sRows[sChosen].mode;
  sChosen = -1;
  return m;
}
