#include "xd_font_extra.h"
#include "xd_port_window.h"
#include "ui_kit2.h"

#include <dolphin/pad.h>
#include <port_freeze.h>
#include <port_menu.h>
#include <port_sfx.h>

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

extern "C" {
void* PortXDReal_menuDataBiosGetPtr(int32_t menuID);
void PortXDReal_menuDataBiosGetXY(int32_t menuID, int16_t* x, int16_t* y);
void PortXDReal_menuDataBiosSetXY(int32_t menuID, int16_t x, int16_t y);
uint8_t PortXDReal_menuDataBiosGetDispMax(int32_t menuID);
int32_t PortXDReal_menuItemBiosGetLayerID(int32_t menuID);
void PortXDReal_menuItemBiosSetXY(int32_t menuID, uint32_t index, int16_t x, int16_t y);
bool PortXDReal_menuItemBiosGetSelectFlag(int32_t menuID, uint32_t index);
void PortXDReal_menuItemBiosSetSelectFlag(int32_t menuID, uint32_t index, bool flag);
void* PortXD_RealMenuItemPtr(int32_t menuID, uint32_t index);
extern uint32_t _menu_data_number;

void menuDaemon(void);
void GSmsgDaemon(void);
void menuSetDisp(int32_t id, uint8_t enable);
void* windowSearchID(int32_t id);
int32_t windowGetActiveID(void);
uint8_t GSsndPlayNow(uint32_t id);
int32_t GSinputIsConnected(int32_t pad);
uint32_t GSinputButtonsPressed(int32_t pad);
uint32_t GSinputGetLeftStickXData(int32_t pad, int32_t mode);
uint32_t GSinputGetLeftStickYData(int32_t pad, int32_t mode);
uint32_t GSinputGetRightStickXData(int32_t pad, int32_t mode);
uint32_t GSinputGetRightStickYData(int32_t pad, int32_t mode);
extern void* snd_data;
extern uint32_t* snd_data_number;
uint32_t PortVI_GetFlipCount(void);
void* GSresGetResourceAllGroup(uint32_t id);

bool PortXD_SandboxSave(void);
void PortXD_SandboxRestore(void);
unsigned long long PortXD_SandboxHash(char* line, size_t size);
void PortXD_SandboxDiffReport(void);
void PortXD_SandboxWriterProbe(const char* when, unsigned ms);
void PortOS_SandboxHold(int on);
void PortGX_CaptureBegin(void);
size_t PortGX_CaptureEnd(const uint8_t** data);
size_t PortGX_CaptureRings(const void** out, size_t max);
}

void GSgfxLayerInvalidateAll();
void PortXD_PortWinDumpMenus();

namespace xd::portwin {
namespace {

struct Menu {
  Data data;
  std::vector<Item> items;
};
std::map<int32_t, Menu> sMenus;

bool sInSandbox = false;
uint16_t sHeld = 0;
uint16_t sPrevHeld = 0;

Page sPage;
bool sOpen = false;
bool sClosing = false;
std::vector<uint8_t> sDrawn;
std::vector<const void*> sSkip;
uint64_t sNextTick = 0;
uint16_t sPressedSince = 0, sHeldSince = 0;
unsigned long long sHashBefore = 0;
std::vector<std::pair<int32_t, bool>> sHiddenWas;

uint32_t TickMs() {
  static const uint32_t ms = [] {
    const char* e = std::getenv("XD_PORTWIN_HZ");
    const int hz = e != nullptr ? std::atoi(e) : 30;
    return static_cast<uint32_t>(1000 / std::clamp(hz, 10, 120));
  }();
  return ms;
}

void RunWindowSystem() {
  PortGX_CaptureBegin();
  GSgfxLayerInvalidateAll();
  menuDaemon();
  GSmsgDaemon();
  const uint8_t* data = nullptr;
  const size_t n = PortGX_CaptureEnd(&data);
  sDrawn.assign(data, data + n);
  static int logged = 0;
  if (const char* dir = std::getenv("XD_PORTWIN_GXOUT"); dir != nullptr && logged == 1) {
    if (FILE* f = std::fopen((std::string(dir) + "/caught.bin").c_str(), "wb")) std::fwrite(data, 1, n, f), std::fclose(f);
    size_t size = 0;
    const uint8_t* pic = PortFreeze_Picture(&size);
    if (FILE* f = std::fopen((std::string(dir) + "/picture.bin").c_str(), "wb")) std::fwrite(pic, 1, size, f), std::fclose(f);
  }
  if (std::getenv("XD_PORTWIN_LOG") != nullptr && logged++ < 6) {
    std::fprintf(stderr, "[port window] window system frame: %zu bytes drawn, active window 0x%X, page window %s\n", n, windowGetActiveID(),
                 windowSearchID(0x200) != nullptr ? "open" : "not open");
  }
  const void* rings[8];
  const size_t r = PortGX_CaptureRings(rings, 8);
  for (size_t i = 0; i < r; i++) {
    if (std::find(sSkip.begin(), sSkip.end(), rings[i]) == sSkip.end()) {
      sSkip.push_back(rings[i]);
      std::fprintf(stderr, "[port window] the window system draws into ring %p: left out of the kept picture\n", rings[i]);
    }
  }
}

void PageOpen(void*) {
  if (std::getenv("XD_PORTWIN_DUMP") != nullptr) PortXD_PortWinDumpMenus();
  sClosing = false;
  sDrawn.clear();
  sSkip.clear();
  char line[1024] = {};
  const char* probe = std::getenv("XD_PORTWIN_WRITER");
  if (probe != nullptr) PortXD_SandboxWriterProbe("before the copy", static_cast<unsigned>(std::atoi(probe)));
  PortOS_SandboxHold(1);
  if (!PortXD_SandboxSave()) {
    PortOS_SandboxHold(0);
    std::fprintf(stderr, "[port window] %s: the game's memory could not be copied: closed at once\n", sPage.name);
    sClosing = true;
    return;
  }
  sHashBefore = PortXD_SandboxHash(line, sizeof line);
  if (std::getenv("XD_PORTWIN_LOG") != nullptr) PortXD_SandboxDiffReport();
  sInSandbox = true;
  std::fprintf(stderr, "[port window] %s: open at game frame %u (game memory %016llx:%s)\n", sPage.name, PortVI_GetFlipCount(), sHashBefore, line);
  {
    const void* src[64];
    size_t bytes[64];
    const size_t n = PortFreeze_PictureSources(src, bytes, 64);
    if (std::getenv("XD_PORTWIN_LOG") != nullptr) {
      for (size_t i = 0; i < n; i++) std::fprintf(stderr, "[port window]   picture piece %zu: ring %p, %zu bytes\n", i, src[i], bytes[i]);
    }
  }
  sHiddenWas.clear();
  for (const int32_t id : sPage.hidden) {
    if (windowSearchID(id) != nullptr) menuSetDisp(id, 0);
  }
  sHeld = 0;
  if (sPage.open) sPage.open();
  RunWindowSystem();
  sNextTick = SDL_GetTicks() + TickMs();
  sPressedSince = sHeldSince = 0;
}

bool PageFrame(void*, const PortMenuInput* in) {
  if (sClosing) return false;
  sPressedSince |= in->pressed;
  sHeldSince |= in->held;
  const uint64_t now = SDL_GetTicks();
  static const bool byRefresh = std::getenv("XD_MENU_SCRIPT") != nullptr;
  static uint32_t refresh = 0;
  if (byRefresh ? (++refresh % 2) != 0 : now < sNextTick) return true;
  sNextTick = std::max<uint64_t>(sNextTick + TickMs(), now);
  const uint16_t held = static_cast<uint16_t>(sHeldSince | sPressedSince);
  const uint16_t pressed = sPressedSince;
  sPressedSince = 0;
  sHeldSince = in->held;
  if (sPage.tick && !sPage.tick(held, pressed)) {
    sClosing = true;
    return false;
  }
  sPrevHeld = sHeld;
  sHeld = held;
  RunWindowSystem();
  return true;
}

void PageDraw(void*) { PortFreeze_DrawPictureWith(sSkip.data(), sSkip.size(), sDrawn.data(), sDrawn.size()); }

void PageClose(void*) {
  if (sInSandbox) {
    if (const char* probe = std::getenv("XD_PORTWIN_WRITER"); probe != nullptr) PortXD_SandboxWriterProbe("before the close", static_cast<unsigned>(std::atoi(probe)));
    if (sPage.close) sPage.close();
    sInSandbox = false;
    PortXD_SandboxRestore();
    PortOS_SandboxHold(0);
    char line[1024] = {};
    const unsigned long long after = PortXD_SandboxHash(line, sizeof line);
    std::fprintf(stderr, "[port window] %s: closed at game frame %u; game memory put back: %s (%016llx:%s)\n", sPage.name, PortVI_GetFlipCount(),
                 after == sHashBefore ? "the same" : "DIFFERENT", after, line);
    if (after != sHashBefore) PortXD_SandboxDiffReport();
  }
  sOpen = false;
  sHeld = 0;
  if (sPage.after) sPage.after();
}

}

void Register(int32_t id, const Data& data, const std::vector<Item>& items) {
  Menu m;
  m.data = data;
  m.data.firstItem = 0;
  m.items = items;
  for (size_t i = 0; i < m.items.size(); i++) {
    m.items[i].next = static_cast<int16_t>(i + 1 < m.items.size() ? i + 1 : -1);
    m.items[i].b0 = static_cast<uint8_t>((m.items[i].b0 & ~0x40) | (i + 1 == m.items.size() ? 0x40 : 0));
  }
  sMenus[id] = std::move(m);
}
bool IsPortMenu(int32_t id) { return id >= kFirstId && sMenus.count(id) != 0; }
Data* DataOf(int32_t id) {
  auto it = sMenus.find(id);
  return it == sMenus.end() ? nullptr : &it->second.data;
}
Item* ItemOf(int32_t id, int index) {
  auto it = sMenus.find(id);
  if (it == sMenus.end() || index < 0 || index >= static_cast<int>(it->second.items.size())) return nullptr;
  return &it->second.items[static_cast<size_t>(index)];
}
const Data* GameData(int32_t menuId) {
  if (menuId < 0 || static_cast<uint32_t>(menuId) >= _menu_data_number) return nullptr;
  return static_cast<const Data*>(PortXDReal_menuDataBiosGetPtr(menuId));
}
const Item* GameItem(int32_t menuId, int index) { return static_cast<const Item*>(PortXD_RealMenuItemPtr(menuId, static_cast<uint32_t>(index))); }

bool Available() {
#if defined(_WIN32) || (defined(__linux__) && !defined(__ANDROID__) && defined(__x86_64__)) || (defined(__APPLE__) && (defined(__x86_64__) || defined(__aarch64__)))
  static const bool on = [] { const char* e = std::getenv("XD_PORTWIN"); return e == nullptr || std::strcmp(e, "0") != 0; }();
  return on;
#else
  return false;
#endif
}
bool InSandbox() { return sInSandbox; }

namespace {
struct SpriteRec {
  uint16_t bits = 0;
  uint8_t pad2 = 0;
  int8_t offX = 0, offY = 0;
  uint8_t alpha = 0xFF;
  uint8_t pad6[2] = {};
  struct Val {
    int16_t u, v, w, h;
    uint32_t tex;
  } val[5];
  int16_t next = 0;
  uint8_t pad46[2] = {};
};
static_assert(sizeof(SpriteRec) == 0x48, "MENU_SPRITE on PC");
std::vector<SpriteRec> sSprites;
std::map<std::string, int16_t> sSpriteByKey;
}

int16_t Sprite(int type, uint32_t tex, int u, int v, int w, int h) {
  char key[96];
  std::snprintf(key, sizeof key, "%d %08X %d %d %d %d", type, tex, u, v, w, h);
  auto it = sSpriteByKey.find(key);
  if (it != sSpriteByKey.end()) return it->second;
  SpriteRec r{};
  r.bits = static_cast<uint16_t>((type & 3) << 12);
  r.alpha = 0xFF;
  for (auto& v5 : r.val) v5 = {static_cast<int16_t>(u), static_cast<int16_t>(v), static_cast<int16_t>(w), static_cast<int16_t>(h), tex};
  sSprites.push_back(r);
  const auto id = static_cast<int16_t>(0x4000 + sSprites.size() - 1);
  sSpriteByKey[key] = id;
  return id;
}
void* SpriteRecord(uint32_t id) {
  if (id < 0x4000 || id - 0x4000 >= sSprites.size()) return nullptr;
  return &sSprites[id - 0x4000];
}

namespace {
Page sScriptPage;
PortMenuPage MenuPageOf(const char* name, void (*open)(void*)) {
  PortMenuPage pm{};
  pm.name = name;
  pm.open = open;
  pm.frame = PageFrame;
  pm.close = PageClose;
  pm.ctx = nullptr;
  pm.draw_picture = PageDraw;
  return pm;
}
}

bool OpenPage(const Page& page) {
  if (!Available() || sOpen) return false;
  sPage = page;
  static PortMenuPage pm{};
  pm = MenuPageOf(sPage.name, PageOpen);
  if (!PortMenu_Open(&pm)) return false;
  sOpen = true;
  return true;
}

bool OpenPageAfter(const Page& page) {
  if (!Available()) return false;
  static Page later;
  later = page;
  static PortMenuPage pm{};
  pm = MenuPageOf(later.name, [](void* ctx) {
    sPage = later;
    sOpen = true;
    PageOpen(ctx);
  });
  return PortMenu_OpenAfter(&pm);
}

const ::PortMenuPage* ScriptPage(const Page& page) {
  if (!Available()) return nullptr;
  sScriptPage = page;
  static PortMenuPage pm{};
  pm = MenuPageOf(sScriptPage.name, [](void* ctx) {
    sPage = sScriptPage;
    sOpen = true;
    PageOpen(ctx);
  });
  return &pm;
}

const ::PortMenuPage* SubPage(const Page& page) {
  if (!Available() || sOpen) return nullptr;
  static Page sub;
  sub = page;
  static PortMenuPage pm{};
  pm = MenuPageOf(sub.name, [](void* ctx) {
    sPage = sub;
    sOpen = true;
    PageOpen(ctx);
  });
  return &pm;
}

namespace {
constexpr uint32_t kBank = 0x7D0u << 20;
constexpr uint32_t kSlotBase = 0xFF900;
constexpr int kSlotsSmall = 96, kSmallRoom = 48;
constexpr int kSlotsBig = 4, kBigRoom = 400;
bool sTextsMade = false;
std::map<uint32_t, size_t> sRoom;
}
extern "C" uint16_t* GSmsgGetGSchar(uint32_t key);
extern "C" uint32_t GSmsgGetRect(uint32_t key);

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& out) {
  for (int i = 0; i < kSlotsSmall; i++) out.emplace_back(kBank | (kSlotBase + static_cast<uint32_t>(i)), std::string(kSmallRoom - 1, ' '));
  for (int i = 0; i < kSlotsBig; i++) out.emplace_back(kBank | (kSlotBase + kSlotsSmall + static_cast<uint32_t>(i)), std::string(kBigRoom - 1, ' '));
  sTextsMade = true;
}

uint32_t SetText(int slot, const std::string& utf8, int font) {
  const bool big = slot >= kSlotsSmall;
  if (!sTextsMade || slot < 0 || slot >= kSlotsSmall + kSlotsBig) return 0;
  const uint32_t id = kSlotBase + static_cast<uint32_t>(slot);
  uint16_t* at = GSmsgGetGSchar(kBank | id);
  if (at == nullptr) return 0;
  auto it = sRoom.find(id);
  if (it == sRoom.end()) {
    size_t have = 0;
    const size_t room = big ? kBigRoom : kSmallRoom;
    while (have < room && at[have] != 0) have++;
    it = sRoom.emplace(id, have + 1).first;
  }
  std::vector<uint8_t> bytes;
  auto ch = [&](uint16_t c) { uint8_t t[2]; std::memcpy(t, &c, 2); bytes.push_back(t[0]), bytes.push_back(t[1]); };
  if (font >= 0) ch(0xFFFF), bytes.push_back(0x07), bytes.push_back(static_cast<uint8_t>(font));
  for (size_t i = 0; i < utf8.size();) {
    const unsigned char c = static_cast<unsigned char>(utf8[i]);
    if (c == '\n') ch(0xFFFF), bytes.push_back(0x00), i++;
    else if (c == '\f') ch(0xFFFF), bytes.push_back(0x03), i++;
    else if (c < 0x80) ch(xd::fontx::GameChar(c)), i++;
    else if ((c & 0xE0) == 0xC0 && i + 1 < utf8.size()) ch(xd::fontx::GameChar(static_cast<uint32_t>((c & 0x1F) << 6 | (utf8[i + 1] & 0x3F)))), i += 2;
    else if ((c & 0xF0) == 0xE0 && i + 2 < utf8.size()) ch(xd::fontx::GameChar(static_cast<uint32_t>((c & 0x0F) << 12 | (utf8[i + 1] & 0x3F) << 6 | (utf8[i + 2] & 0x3F)))), i += 3;
    else i++;
  }
  ch(0);
  if (bytes.size() > it->second * 2) {
    bytes.resize(it->second * 2 - 2);
    ch(0);
  }
  std::memcpy(at, bytes.data(), bytes.size());
  return kBank | id;
}

extern "C" void* GSresAllocResourceAlign(uint32_t size, uint32_t align, uint32_t group, uint32_t id, void* freeFunc);
extern "C" void GSresSetResourceView(uint32_t group, uint32_t id, void* view);
extern "C" void* GStextureLoad(void* tex);
bool LoadDiscTexture(uint32_t resId) {
  if (!sInSandbox) return false;
  const uint32_t id = resId << 16 | 0x1200;
  if (GSresGetResourceAllGroup(id) != nullptr) return true;
  std::vector<uint8_t> bytes;
  if (!xd::kit2::RawTexture(resId, bytes) || bytes.empty()) {
    std::fprintf(stderr, "[port window] texture %04X: not found on the disc\n", resId);
    return false;
  }
  constexpr uint32_t kGroup = 0x7D7;
  void* res = GSresAllocResourceAlign(static_cast<uint32_t>((bytes.size() + 0x1F) & ~size_t{0x1F}), 0x20, kGroup, id, nullptr);
  if (res == nullptr) {
    std::fprintf(stderr, "[port window] texture %04X: no room in the game's resources\n", resId);
    return false;
  }
  std::memcpy(res, bytes.data(), bytes.size());
  GSresSetResourceView(kGroup, id, GStextureLoad(res));
  return GSresGetResourceAllGroup(id) != nullptr;
}

int TextWidth(uint32_t id) { return id == 0 ? 0 : static_cast<int>(GSmsgGetRect(id) >> 16); }

extern "C" void PortXD_PlayGameSoundId(uint32_t snd);
void PlayGameSound(uint32_t snd) { PortXD_PlayGameSoundId(snd); }

}

using namespace xd::portwin;

extern "C" {

void* menuDataBiosGetPtr(int32_t menuID) {
  if (menuID >= kFirstId) {
    if (Data* d = DataOf(menuID)) return d;
  }
  return PortXDReal_menuDataBiosGetPtr(menuID);
}
void menuDataBiosGetXY(int32_t menuID, int16_t* x, int16_t* y) {
  if (Data* d = menuID >= kFirstId ? DataOf(menuID) : nullptr) {
    if (x != nullptr) *x = d->x;
    if (y != nullptr) *y = d->y;
    return;
  }
  PortXDReal_menuDataBiosGetXY(menuID, x, y);
}
void menuDataBiosSetXY(int32_t menuID, int16_t x, int16_t y) {
  if (Data* d = menuID >= kFirstId ? DataOf(menuID) : nullptr) {
    d->x = x, d->y = y;
    return;
  }
  PortXDReal_menuDataBiosSetXY(menuID, x, y);
}
uint8_t menuDataBiosGetDispMax(int32_t menuID) {
  if (Data* d = menuID >= kFirstId ? DataOf(menuID) : nullptr) return d->dispMax;
  return PortXDReal_menuDataBiosGetDispMax(menuID);
}
int32_t menuItemBiosGetLayerID(int32_t menuID) {
  if (menuID >= kFirstId && IsPortMenu(menuID)) return 7;
  return PortXDReal_menuItemBiosGetLayerID(menuID);
}
void menuItemBiosSetXY(int32_t menuID, uint32_t index, int16_t x, int16_t y) {
  if (menuID >= kFirstId && IsPortMenu(menuID)) {
    if (Item* it = ItemOf(menuID, static_cast<int>(index))) it->x = x, it->y = y;
    return;
  }
  PortXDReal_menuItemBiosSetXY(menuID, index, x, y);
}
bool menuItemBiosGetSelectFlag(int32_t menuID, uint32_t index) {
  if (menuID >= kFirstId && IsPortMenu(menuID)) {
    const Item* it = ItemOf(menuID, static_cast<int>(index));
    return it != nullptr && (it->b0 & 0x80) != 0;
  }
  return PortXDReal_menuItemBiosGetSelectFlag(menuID, index);
}
void menuItemBiosSetSelectFlag(int32_t menuID, uint32_t index, bool flag) {
  if (menuID >= kFirstId && IsPortMenu(menuID)) {
    if (Item* it = ItemOf(menuID, static_cast<int>(index))) it->b0 = static_cast<uint8_t>(flag ? it->b0 | 0x80 : it->b0 & ~0x80);
    return;
  }
  PortXDReal_menuItemBiosSetSelectFlag(menuID, index, flag);
}
void* PortXD_PortMenuSprite(uint32_t id) { return SpriteRecord(id); }
void* PortXD_PortMenuItem(int32_t menuID, uint32_t index) {
  if (menuID < kFirstId) return nullptr;
  return ItemOf(menuID, static_cast<int>(index));
}

int32_t PortXD_WinIsConnected(int32_t pad) {
  if (sInSandbox) return pad == 1 ? 1 : 0;
  return GSinputIsConnected(pad);
}
uint32_t PortXD_WinButtons(int32_t pad) {
  if (sInSandbox) return pad == 1 ? sHeld : 0;
  return GSinputButtonsPressed(pad);
}
uint32_t PortXD_WinChanged(int32_t pad) { return sInSandbox && pad == 1 ? static_cast<uint16_t>(sHeld ^ sPrevHeld) : 0; }
uint32_t PortXD_WinStickLX(int32_t pad, int32_t mode) { return sInSandbox ? 0 : GSinputGetLeftStickXData(pad, mode); }
uint32_t PortXD_WinStickLY(int32_t pad, int32_t mode) { return sInSandbox ? 0 : GSinputGetLeftStickYData(pad, mode); }
uint32_t PortXD_WinStickRX(int32_t pad, int32_t mode) { return sInSandbox ? 0 : GSinputGetRightStickXData(pad, mode); }
uint32_t PortXD_WinStickRY(int32_t pad, int32_t mode) { return sInSandbox ? 0 : GSinputGetRightStickYData(pad, mode); }
void PortXD_WinSndPlayNow(uint32_t id) {
  if (sInSandbox) {
    PlayGameSound(id);
    return;
  }
  GSsndPlayNow(id);
}

bool PortXD_PortWinSandbox(void) { return sInSandbox; }

}

extern "C" void* menuSpriteBiosGetPtr(uint32_t id);
extern "C" void* menuSpriteBiosGetValPtr(void* sprite);
namespace {
void DumpMenus() {
  const char* e = std::getenv("XD_PORTWIN_DUMP");
  if (e == nullptr) return;
  for (const char* p = e; *p != 0;) {
    char* end = nullptr;
    const int32_t id = static_cast<int32_t>(std::strtol(p, &end, 0));
    if (end == p) break;
    p = *end == ',' ? end + 1 : end;
    const Data* d = GameData(id);
    if (d == nullptr) continue;
    std::fprintf(stderr, "[port window] menu 0x%X: b0 %02X b1 %02X b2 %02X disp %u cursorID %u first %d x %d y %d cb %p %p %p %p (open: %s)\n", id, d->b0, d->b1,
                 d->b2, d->dispMax, d->cursorID, d->firstItem, d->x, d->y, reinterpret_cast<void*>(d->cursor), reinterpret_cast<void*>(d->button),
                 reinterpret_cast<void*>(d->tick), reinterpret_cast<void*>(d->draw), windowSearchID(id) != nullptr ? "yes" : "no");
    for (int i = d->firstItem, guard = 0; guard < 200; guard++) {
      const Item* it = GameItem(id, i);
      if (it == nullptr) break;
      bool loaded = false;
      uint32_t tex = 0;
      uint16_t bits = 0;
      int16_t uvwh[4] = {};
      if (it->sprite != 0) {
        if (void* ms = menuSpriteBiosGetPtr(static_cast<uint32_t>(it->sprite))) {
          std::memcpy(&bits, ms, 2);
          if (void* val = menuSpriteBiosGetValPtr(ms)) {
            std::memcpy(uvwh, val, 8);
            std::memcpy(&tex, static_cast<uint8_t*>(val) + 8, 4);
            loaded = GSresGetResourceAllGroup(tex) != nullptr;
          }
        }
        std::fprintf(stderr, "[port window]     sprite %d: seq %u type %u uv %d,%d wh %d,%d\n", it->sprite, bits & 0xFFF, (bits >> 12) & 3, uvwh[0], uvwh[1], uvwh[2], uvwh[3]);
      }
      std::fprintf(stderr, "[port window]   item %d: b0 %02X b1 %02X a %u sprite %d (tex %08X %s) x %d y %d w %d h %d cursor %d msg %llX hook %p\n", i, it->b0, it->b1,
                   it->alpha, it->sprite, tex, it->sprite == 0 ? "-" : loaded ? "loaded" : "NOT loaded", it->x, it->y, it->w, it->h, it->cursorSprite,
                   static_cast<unsigned long long>(it->msg), reinterpret_cast<void*>(it->hook));
      if (it->b0 & 0x40) break;
      i = it->next;
    }
  }
}
void TestOpen() {
  const Data* fm = GameData(0x57);
  if (fm == nullptr) return;
  Data d = *fm;
  d.cursor = d.button = d.tick = d.draw = nullptr;
  d.b2 = static_cast<uint8_t>((d.b2 & 0x1F) | (1 << 5));
  std::vector<Item> items;
  for (int i = fm->firstItem, guard = 0; guard < 64; guard++) {
    const Item* it = GameItem(0x57, i);
    if (it == nullptr) break;
    Item c = *it;
    c.hook = nullptr;
    items.push_back(c);
    if (it->b0 & 0x40) break;
    i = it->next;
  }
  std::fprintf(stderr, "[port window] test: menu 0x200 = the field menu's %zu items\n", items.size());
  Register(0x200, d, items);
}
}
void PortXD_PortWinDumpMenus() { DumpMenus(); }

extern "C" int32_t menuOpenCustom(int32_t menu_id, int32_t parent_id, int32_t* cursor_out, uint32_t close_flags, uint8_t check_cursor,
                                  int32_t open_param, ...);
extern "C" void PortXD_PortWinFrame(void) {
  static const int wait = [] { const char* e = std::getenv("XD_PORTWIN_TEST"); return e != nullptr ? std::atoi(e) : 0; }();
  static const bool dump = std::getenv("XD_PORTWIN_DUMP") != nullptr;
  static bool done = false, dumped = false;
  static int seen = 0;
  if ((wait == 0 && !dump) || (done && dumped)) return;
  seen = windowGetActiveID() == 0x57 && windowSearchID(0x57) != nullptr ? seen + 1 : 0;
  if (dump && !dumped && seen >= 20) dumped = true, DumpMenus();
  if (wait == 0 || done || seen < wait) return;
  done = true;
  TestOpen();
  Page p;
  p.name = "port window test";
  p.hidden = {0x57};
  p.open = [] { menuOpenCustom(0x200, 0, nullptr, 0, 0, 0); };
  p.tick = [](uint16_t, uint16_t) { return windowSearchID(0x200) != nullptr; };
  std::fprintf(stderr, "[port window] test page asked for: %s\n", OpenPage(p) ? "yes" : "no");
}
