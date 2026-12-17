#include "xd_mod_mode.h"
#include "xd_pokedex.h"
#include "i18n.h"
#include "xd_font_extra.h"
#include "xd_bag_look.h"
#include "xd_mod_assets.h"
#if defined(XD_ADDR_WINDOW) && defined(XD_WINDOW_STANDIN)
#include "port_addr_window.h"
#endif
#include "xd_battle_models.h"
#include "xd_playthrough.h"
#include "xd_playthrough_files.h"
#include "xd_shadow_capacity.h"
#include "xd_rulesets.h"
#include "xd_savestate_ui.h"
#include "xd_ruleset_texts.h"
#include "xd_speedrun.h"
#include "xd_challenges.h"
#include "xd_shiny.h"
#include "xd_exp_share.h"
#include "xd_pc_boxes.h"
#include "xd_gen4.h"
#include "xd_gen57.h"
#include "xd_gen_rules.h"
#include "xd_languages.h"
#include "xd_randomizer.h"
#include "xd_starter.h"
#include "xd_forms.h"
#include "xd_user_folder.h"
#include "xd_xg.h"
#include "xd_real_windows.h"
#include "xd_title_job.h"
#include "xd_port_window.h"
#include "xd_test_run.h"
#include "online_commit.h"
#include "online_battle.h"
#include "battle_replay.h"
#include "online_lobby.h"
#include "online_setups.h"
#include "online_team.h"
#include "online_draft.h"
#include "online_draft_game.h"
#include "trainer_card_game.h"
#include <xd_trade.h>
#include <net_connection.h>
#include <atomic>
#include <fstream>
#include <thread>
#include <filesystem>
#include <memory>
#include <net_crypto.h>
#include <net_lan.h>
#include <save_slots.h>
#include <mod_layout.h>
#include <xd_legality_disc.h>
#include <xd_trade_online.h>
#include "xd_pc_trade.h"
#include "xd_ui.h"
#include "ui_kit2.h"
#include <gs_formats.h>
#include "xd_auto_save.h"
#include "script_ext.h"
#include "script_store.h"

#include <SDL3/SDL_clipboard.h>
#include <SDL3/SDL_misc.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_stdinc.h>

#include <gx_texture_decode.h>
#include <controls.h>
#include <port_audio.h>
#include <port_disc.h>
#include <port_controls.h>
#include <port_freeze.h>
#include <port_menu.h>
#include <port_user_folder.h>
#include <port_sfx.h>
#include <port_video.h>
#include <settings.h>

#include <aurora/imgui.h>
#include <dolphin/pad.h>
#include <imgui.h>
#include <port_imgui.h>

#include <game/bitfield.h>
#include <game/gstexture.h>
#include <game/pxdvs/GSAPI/GSsnd/sndData.h>
#include <game/winwork.h>
#include <game/relglobal.h>
#include <game/pxdvs/app/pokemon/pokemonDB.hpp>

#include <algorithm>
#include <functional>
#include <cctype>
#include <climits>
#include <chrono>
#include <mutex>
#include <random>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

extern "C" {
void winSpriteDraw(void* window, void* sprite);
s32 GSmsgPrint2(s32 layer, s32 x, s32 y, u32 color, u32 msg);
void* windowSearchID(s32 id);
s32 windowGetActiveID(void);
void* GSresGetResourceAllGroup(u32 id);
uint32_t PortVI_GetFlipCount(void);
uint8_t* PortXD_GetDolTable(const char* name);
void PortInput_SetPadFilter(void (*filter)(PADStatus* status));
void PortInput_LatchHeld(void);
s16 menuTitleGetSelect(s32 index);
void* menuItemBiosGetPtr(s32 menuID, u32 index);
void* menuDataBiosGetPtr(s32 menuID);
void PortXD_VsRowPad(PADStatus* status, void* window);
s32 menuIsCheck(s32 id);
s32 menuCloseCustom(s32 id, u32 flags, u8 wait);
void menuSetDisp(s32 id, u8 enable);
s32 menuOpenCustom(s32 menu_id, s32 parent_id, s32* cursor_out, u32 close_flags, u8 check_cursor, s32 open_param, ...);
void menuTitleCloseSelectAnime(void);
void menuTitleOpenSelectAnime(void);
int32_t menuNameEntryOpen(int32_t mode, intptr_t param);
extern uint32_t menuNameEntryPortTitle;
extern int32_t menuNameEntryPortMaxLen;
void PortVideo_Notice(const char* text, double seconds);
void PortVideo_SetNoticeDrawer(bool (*draw)(const char* text));
void PortVideo_SetFrameDrawer(void (*draw)());
}
uint32_t PortXD_HintButtonStyle();
bool PortXD_HintButtonPicture(int gcInput, int w, int h, std::vector<uint8_t>& rgba, uint32_t& style);
extern "C" {
void* menuSpriteBiosGetPtr(u32 id);
void* menuSpriteBiosGetValPtr(void* sprite);
void* menuSeBiosGetPtr(u32 id);
u16 menuSeBiosGetSndId(void* se, u8 kind);
extern void* snd_data;
extern u32* snd_data_number;
u8 sndPushGroup(void* prj, u16 gid, void* samples, void* sampdir, void* pool);
u8 GSsndPlayNow(u32 id);
s32 winSpriteGetLayerID(void* window, void* sprite);
void* GSgfxLayerFindByID(intptr_t id);
s32 GSfloorGetCurrent(void);
s32 floorGetNextChangeID(void);
int floorGetFloorState(void);
const char* PortXD_DiscPath(void);
struct XDCommonTables;
const struct XDCommonTables* PortXD_LiveCommonTables(void);
void PortXD_AudioCategoriesInit(void);
void PortXD_TrainerCardScriptPage(void);
const PortMenuPage* PortXD_TrainerCardPage(void);
int PortXD_AudioCategoryVolumeChanged(const char* id, int percent);
void* itemDataBiosGetPtr(u16 index);
u32 itemDataBiosGetName(void* item);
u32 itemDataBiosGetDoc(void* item);
u8 itemDataBiosGetKind(void* item);
u32 itemDataBiosGetItemEffectParam(void* item);
u8* itemParamGetPtr(u8 index);
u8 itemParamGetLevelUpFlag(u8* param);
void* heroItemGetItemKindToItemAryPtr(void* hero, u8 kind, u16* count, u16* max, u8* f1, u8* f2);
uintptr_t heroGetStatus(void* hero, u32 selector, u16 index);
u16* GSmsgGetGSchar(u32 key);
int PortXD_CheatsEnabled(void);
int PortXD_CheatDo(const char* action);
int PortXD_CheatsWarned(void);
void PortXD_CheatsSetWarned(int warned);
uint32_t PortSpeedups_SaveStatesPresses(void);
uint32_t PortSpeedups_CheatMenuPresses(void);
}
struct BagSlot {
  u16 itemDataId;
  u16 num;
};

extern "C" int PortXD_SpeciesIndexOfNational(int national) {
  if (pokemon_data == nullptr || pokemon_data_number == nullptr) return 0;
  for (uint32_t i = 1; i < *pokemon_data_number; i++) if (pokemon_data[i].numPokemon == national) return static_cast<int>(i);
  return 0;
}

namespace {

namespace es = engine::settings;

constexpr bool PreviewOn() { return true; }
using engine::i18n::Tr;

std::string Fmt(const char* format, ...) {
  va_list args, again;
  va_start(args, format);
  va_copy(again, args);
  const int n = std::vsnprintf(nullptr, 0, format, args);
  va_end(args);
  std::string out(static_cast<size_t>(n > 0 ? n : 0), '\0');
  if (n > 0) std::vsnprintf(out.data(), out.size() + 1, format, again);
  va_end(again);
  return out;
}

struct FieldMenu {
  s32 menuId;
  s16 exitIndex;
  s16 side, cap, button, bar, flash, text, hand;
};
constexpr FieldMenu kMenus[] = {{0x57, 4, 13, 14, 20, 25, 30, 35, 1647},
                                {0x58, 3, 700, 701, 706, 710, 714, 718, 1651},
                                {0x70, 4, 13, 14, 20, 25, 30, 35, 1647}};
constexpr int kRow = 36;

const FieldMenu* MenuOf(const void* window) {
  if (window == nullptr) return nullptr;
  const s32 id = static_cast<const WinWorkLayout*>(window)->menuID;
  for (const FieldMenu& m : kMenus) {
    if (m.menuId == id) return &m;
  }
  return nullptr;
}

constexpr s32 kTitleMenu = 0x116;
constexpr s16 kOptBox = 65, kOptFrame = 66, kOptText = 71, kTitleInfo = 73;
constexpr s16 kTitleOptions = 3;
constexpr u32 kOptionsInfoMsg = 0x42E3;
constexpr int kTitleDx = -166;
const char* TitleInfoText() { return Tr("Online, mods and settings (PC version)."); }
const char* TitleExtrasText() { return Tr("EXTRAS"); }
constexpr int kModsW = 104, kModsGap = 10;
const char* ModsText() { return Tr("MODS"); }
const char* ModsInfoText() { return Tr("Switch the installed mods on or off (PC version)."); }
constexpr uint16_t kTitleFont = 1;

bool IsTitleMenu(const void* window) {
  return window != nullptr && static_cast<const WinWorkLayout*>(window)->menuID == kTitleMenu;
}

bool sOn = false;
int sWrapPass = 0;
int sSel = 0;
int ExtraRows() { return xd::savestate_ui::Offered() ? 2 : 1; }
bool sTitleSelected = false;
bool sTitleMods = false;
bool sTitleOnline = false;
bool sPageFromTitle = false;
bool sModsOnly = false;
enum MenuSound { kSoundMove = 1, kSoundChoose = 2, kSoundBack = 3 };
void PlayMenuSound(s32 menuId, int event);

struct Picture {
  ImTextureID id{};
  float w = 0, h = 0;
  bool ok = false;
};
std::map<const void*, Picture> sPictures;

Picture PictureOf(const GStexture* tex) {
  if (tex == nullptr) return {};
  const void* data = GXGetTexObjData(&tex->texObj);
  auto it = sPictures.find(data);
  if (it != sPictures.end()) return it->second;
  Picture p;
  const u16 w = GXGetTexObjWidth(&tex->texObj), h = GXGetTexObjHeight(&tex->texObj);
  const u32 fmt = GXGetTexObjFmt(&tex->texObj);
  const u32 tlutFmt = tex->tlutFormat == 2 ? GX_TL_RGB565 : tex->tlutFormat == 3 ? GX_TL_RGB5A3 : GX_TL_IA8;
  std::vector<uint8_t> rgba(static_cast<size_t>(w) * h * 4);
  if (data != nullptr && w > 0 && h > 0 && PortGX_DecodeTexture(data, w, h, fmt, tex->tlutData, tlutFmt, rgba.data())) {
    p.id = aurora_imgui_add_texture(w, h, rgba.data());
    p.w = w, p.h = h, p.ok = true;
  } else {
    std::fprintf(stderr, "[settings menu] a field menu picture in format %u could not be read\n", fmt);
  }
  sPictures[data] = p;
  return p;
}

std::map<u32, Picture> sPicturesById;

Picture PictureById(u32 id) {
  auto it = sPicturesById.find(id);
  if (it != sPicturesById.end()) return it->second;
  const auto* tex = static_cast<const GStexture*>(GSresGetResourceAllGroup(id));
  if (tex != nullptr) {
    const Picture p = PictureOf(tex);
    if (p.ok) {
      sPicturesById[id] = p;
      return p;
    }
  }
  const xd::kit2::Image& k = xd::kit2::Texture(id >> 16);
  if (!k.ok) return {};
  Picture p;
  p.id = k.id, p.w = static_cast<float>(k.w), p.h = static_cast<float>(k.h), p.ok = true;
  sPicturesById[id] = p;
  return p;
}

uint16_t Be16(const uint8_t* p) { return static_cast<uint16_t>(p[0] << 8 | p[1]); }
uint32_t Be32(const uint8_t* p) { return static_cast<uint32_t>(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

struct Glyph {
  ImTextureID id{};
  int w = 0, h = 0, yofs = 0;
  bool ok = false;
};
struct Font {
  std::vector<const uint8_t*> infos;
  int w = 22;
  std::map<uint16_t, Glyph> glyphs;
  bool searched = false;
};
std::map<uint16_t, Font> sFonts;
uint16_t sFontId = 0;
#define sFontInfos (sFonts[sFontId].infos)
#define sFontW (sFonts[sFontId].w)
#define sGlyphs (sFonts[sFontId].glyphs)

struct UseFont {
  uint16_t before;
  explicit UseFont(uint16_t id) : before(sFontId) { sFontId = id; }
  ~UseFont() { sFontId = before; }
};

void FindFont() {
  Font& f = sFonts[sFontId];
  if (f.searched) return;
  f.searched = true;
  for (const char* name : {"resident_fnt", "common_fnt"}) {
    const uint8_t* blk = PortXD_GetDolTable(name);
    for (int guard = 0; blk != nullptr && guard < 64; guard++) {
      const uint16_t id = Be16(blk);
      if (id == 0xFFFF) break;
      if (id == sFontId) {
        f.w = blk[2];
        f.infos.push_back(blk + 8);
      }
      const uint32_t next = Be32(blk + 4);
      if (next == 0) break;
      blk += next;
    }
  }
}

const Glyph* GlyphOf(uint16_t code) {
  auto it = sGlyphs.find(code);
  if (it != sGlyphs.end()) return it->second.ok ? &it->second : nullptr;
  Glyph g;
  FindFont();
  for (const uint8_t* info : sFontInfos) {
    const uint16_t count = Be16(info);
    const uint32_t dataOff = Be32(info + 4);
    const uint8_t* entries = info + 16;
    uint32_t lo = 0, hi = count;
    while (lo < hi) {
      const uint32_t mid = (lo + hi) / 2;
      const uint8_t* e = entries + mid * 8;
      const uint16_t c = Be16(e);
      if (c == code) {
        g.w = e[2], g.h = e[3];
        const uint32_t bits = Be32(e + 4);
        g.yofs = static_cast<int8_t>(bits >> 24);
        const uint8_t* src = info + dataOff + (bits & 0xFFFFFF);
        const int rowBytes = ((g.w + 1) & ~1) / 2;
        std::vector<uint8_t> rgba(static_cast<size_t>(g.w) * g.h * 4);
        for (int y = 0; y < g.h; y++) {
          for (int x = 0; x < g.w; x++) {
            const uint8_t b = src[y * rowBytes + x / 2];
            const uint8_t v = static_cast<uint8_t>(((x & 1) ? (b & 15) : (b >> 4)) * 17);
            uint8_t* p = &rgba[(static_cast<size_t>(y) * g.w + x) * 4];
            p[0] = p[1] = p[2] = 255;
            p[3] = v;
          }
        }
        if (g.w > 0 && g.h > 0) {
          g.id = aurora_imgui_add_texture(static_cast<uint32_t>(g.w), static_cast<uint32_t>(g.h), rgba.data());
          g.ok = true;
        }
        break;
      }
      if (c < code) lo = mid + 1;
      else hi = mid;
    }
    if (g.ok) break;
  }
  sGlyphs[code] = g;
  return g.ok ? &sGlyphs[code] : nullptr;
}

uint32_t NextCodePoint(const char*& p) {
  const uint8_t c = static_cast<uint8_t>(*p);
  const int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
  if (extra == 0 || c >= 0xF8) {
    p++;
    return c;
  }
  uint32_t cp = c & (0x3F >> extra);
  const char* q = p + 1;
  for (int i = 0; i < extra; i++, q++) {
    if ((static_cast<uint8_t>(*q) & 0xC0) != 0x80) {
      p++;
      return c;
    }
    cp = cp << 6 | (static_cast<uint8_t>(*q) & 0x3F);
  }
  p = q;
  return cp;
}

const char* FoldOf(uint32_t cp) {
  switch (cp) {
  case 0xC0: case 0xC1: case 0xC2: case 0xC3: case 0xC4: case 0xC5: return "A";
  case 0xE0: case 0xE1: case 0xE2: case 0xE3: case 0xE4: case 0xE5: return "a";
  case 0xC6: return "AE";
  case 0xE6: return "ae";
  case 0xC7: return "C";
  case 0xE7: return "c";
  case 0xC8: case 0xC9: case 0xCA: case 0xCB: return "E";
  case 0xE8: case 0xE9: case 0xEA: case 0xEB: return "e";
  case 0xCC: case 0xCD: case 0xCE: case 0xCF: return "I";
  case 0xEC: case 0xED: case 0xEE: case 0xEF: return "i";
  case 0xD1: return "N";
  case 0xF1: return "n";
  case 0xD2: case 0xD3: case 0xD4: case 0xD5: case 0xD6: return "O";
  case 0xF2: case 0xF3: case 0xF4: case 0xF5: case 0xF6: return "o";
  case 0x152: return "OE";
  case 0x153: return "oe";
  case 0xD9: case 0xDA: case 0xDB: case 0xDC: return "U";
  case 0xF9: case 0xFA: case 0xFB: case 0xFC: return "u";
  case 0xDD: return "Y";
  case 0xFD: case 0xFF: return "y";
  case 0xDF: return "ss";
  case 0xA1: case 0xBF: return "";
  case 0x2018: case 0x2019: return "'";
  case 0x201C: case 0x201D: case 0xAB: case 0xBB: return "\"";
  case 0x2013: case 0x2014: return "-";
  case 0x2026: return "...";
  case 0x2022: return "*";
  case 0xB0: return "o";
  default: return nullptr;
  }
}

enum Shape : uint8_t { kNoShape = 0, kStarFull, kStarEmpty, kHeart, kDot };
struct Cell {
  const Glyph* g = nullptr;
  bool space = false;
  uint8_t shape = kNoShape;
};
Shape ShapeOf(uint32_t cp) {
  switch (cp) {
  case 0x2605: return kStarFull;
  case 0x2606: return kStarEmpty;
  case 0x2665: return kHeart;
  case 0x25CF: return kDot;
  default: return kNoShape;
  }
}
int ShapeW() { return sFontW * 4 / 5; }

template <class F> void EachCell(const char* text, F&& f) {
  for (const char* p = text; *p != '\0';) {
    const uint32_t cp = NextCodePoint(p);
    if (cp == ' ' || cp == 0xA0) {
      f(Cell{nullptr, true});
      continue;
    }
    if (const Shape sh = ShapeOf(cp); sh != kNoShape) {
      f(Cell{nullptr, false, sh});
      continue;
    }
    if (cp < 0x10000) {
      if (const Glyph* g = GlyphOf(static_cast<uint16_t>(cp))) {
        f(Cell{g, false});
        continue;
      }
    }
    if (const char* fold = FoldOf(cp)) {
      for (; *fold != '\0'; fold++) f(Cell{GlyphOf(static_cast<uint8_t>(*fold)), false});
      continue;
    }
    f(Cell{nullptr, false});
  }
}

int TextWidth(const char* text) {
  int w = 0;
  EachCell(text, [&](const Cell& c) { w += c.space ? sFontW / 2 : c.shape != kNoShape ? ShapeW() : c.g != nullptr ? c.g->w : sFontW; });
  return w - 1;
}

struct Screen {
  float x = 0, y = 0, s = 1;
  ImVec2 At(float px, float py) const { return ImVec2(x + px * s, y + py * s); }
};

Screen ScreenNow() {
  Screen sc;
  PortMenu_PictureRect(&sc.x, &sc.y, &sc.s);
  return sc;
}

ImU32 Rgba(const uint8_t* c) { return IM_COL32(c[0], c[1], c[2], c[3]); }

namespace fit {
struct Box {
  float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  std::string what;
};
constexpr float kMinGap = 6.f;
struct State {
  bool live = false;
  bool noDraw = false;
  bool inited = false;
  int frame = -1;
  std::string scene;
  std::vector<Box> text, art, regions;
  long checked = 0, bad = 0, narrowed = 0;
  FILE* out = nullptr;
  bool audit = false;
  bool mute = false;
  std::vector<std::string> notes;
} sFit;

bool On() {
  if (!sFit.inited) {
    sFit.inited = true;
    const char* e = std::getenv("XD_TEXT_FIT_LOG");
    sFit.live = e != nullptr && e[0] != '\0' && e[0] != '0';
  }
  return sFit.live || !sFit.scene.empty();
}
std::string Clip(const std::string& s) { return s.size() > 36 ? s.substr(0, 36) + "~" : s; }
std::vector<std::string> Check() {
  std::vector<std::string> bad;
  auto inter = [](const Box& a, const Box& b, float padX, float& ix, float& iy) {
    ix = std::min(a.x1, b.x1) - std::max(a.x0, b.x0) + padX;
    iy = std::min(a.y1, b.y1) - std::max(a.y0, b.y0);
    return ix > 0.f && iy > 0.f;
  };
  char buf[400];
  for (size_t i = 0; i < sFit.text.size(); i++) {
    const Box& a = sFit.text[i];
    for (size_t j = i + 1; j < sFit.text.size(); j++) {
      const Box& b = sFit.text[j];
      if (a.what == b.what && std::fabs(a.x0 - b.x0) < 0.5f && std::fabs(a.y0 - b.y0) < 0.5f) continue;
      const float h = std::min(a.y1 - a.y0, b.y1 - b.y0);
      const float iy = std::min(a.y1, b.y1) - std::max(a.y0, b.y0);
      if (iy <= 0.f) continue;
      const bool sameLine = iy >= 0.5f * h;
      float ix = 0.f, iy2 = 0.f;
      if (sameLine) {
        const float gap = std::max(a.x0, b.x0) - std::min(a.x1, b.x1);
        if (gap < kMinGap) {
          std::snprintf(buf, sizeof buf, "%s: '%s' and '%s' %s (gap %.1f)", sFit.scene.c_str(), Clip(a.what).c_str(), Clip(b.what).c_str(),
                        gap < 0.f ? "OVERLAP" : "TOO CLOSE", gap);
          bad.push_back(buf);
        }
      } else if (inter(a, b, 0.f, ix, iy2) && iy2 > 0.25f * h && ix > 1.f) {
        std::snprintf(buf, sizeof buf, "%s: '%s' and '%s' OVERLAP (lines)", sFit.scene.c_str(), Clip(a.what).c_str(), Clip(b.what).c_str());
        bad.push_back(buf);
      }
    }
    for (const Box& r : sFit.art) {
      float ix = 0.f, iy = 0.f;
      if (inter(a, r, 0.f, ix, iy) && ix > 1.f && iy > 2.f) {
        std::snprintf(buf, sizeof buf, "%s: '%s' runs into the %s", sFit.scene.c_str(), Clip(a.what).c_str(), r.what.c_str());
        bad.push_back(buf);
      }
    }
    for (const Box& r : sFit.regions) {
      const float cx = (a.x0 + a.x1) / 2.f, cy = (a.y0 + a.y1) / 2.f;
      if (cx >= r.x0 && cx <= r.x1 && cy >= r.y0 && cy <= r.y1 && (a.x0 < r.x0 - 0.5f || a.x1 > r.x1 + 0.5f)) {
        std::snprintf(buf, sizeof buf, "%s: '%s' leaves the %s (%.1f..%.1f of %.1f..%.1f)", sFit.scene.c_str(), Clip(a.what).c_str(), r.what.c_str(), a.x0,
                      a.x1, r.x0, r.x1);
        bad.push_back(buf);
      }
    }
  }
  sFit.checked++;
  sFit.bad += static_cast<long>(bad.size());
  sFit.text.clear(), sFit.art.clear(), sFit.regions.clear();
  return bad;
}
void Report(const std::vector<std::string>& bad) {
  for (const std::string& l : bad) std::fprintf(sFit.out != nullptr ? sFit.out : stderr, "[textfit] %s\n", l.c_str());
}
void FrameTick() {
  if (!sFit.live || !sFit.scene.empty() || ImGui::GetCurrentContext() == nullptr) return;
  const int f = ImGui::GetFrameCount();
  if (f == sFit.frame) return;
  if (sFit.frame >= 0 && !sFit.text.empty()) {
    char scene[64];
    std::snprintf(scene, sizeof scene, "frame %d", sFit.frame);
    sFit.scene = scene;
    Report(Check());
    sFit.scene.clear();
  }
  sFit.frame = f;
  sFit.text.clear(), sFit.art.clear(), sFit.regions.clear();
}
void AddText(float x, float y, float w, float h, const char* text) {
  FrameTick();
  if (sFit.mute) return;
  sFit.text.push_back(Box{x, y, x + w, y + h, text});
}
void Art(float x, float y, float w, float h, const char* what) {
  if (!On()) return;
  FrameTick();
  sFit.art.push_back(Box{x, y, x + w, y + h, what});
}
void Region(float x0, float y0, float x1, float y1, const char* what) {
  if (!On()) return;
  FrameTick();
  sFit.regions.push_back(Box{x0, y0, x1, y1, what});
}
void Finish() {
  if (!sFit.live) return;
  if (!sFit.text.empty()) {
    sFit.scene = "last frame";
    Report(Check());
    sFit.scene.clear();
  }
  std::fprintf(stderr, "[textfit] live frames checked: %ld, problems: %ld\n", sFit.checked, sFit.bad);
}
}

void DrawShape(ImDrawList* dl, const Screen& sc, uint8_t shape, float cx, float cy, float r, ImU32 col) {
  if (shape == kStarFull || shape == kStarEmpty) {
    ImVec2 pts[10];
    for (int i = 0; i < 10; i++) {
      const float a = -1.5707963f + 3.14159265f * static_cast<float>(i) / 5.f;
      const float rr = (i & 1) ? r * 0.45f : r;
      pts[i] = sc.At(cx + std::cos(a) * rr, cy + std::sin(a) * rr);
    }
    if (shape == kStarFull) {
      const ImVec2 mid = sc.At(cx, cy);
      for (int i = 0; i < 10; i++) dl->AddTriangleFilled(mid, pts[i], pts[(i + 1) % 10], col);
    } else {
      dl->AddPolyline(pts, 10, col, ImDrawFlags_Closed, std::max(1.f, 1.3f * sc.s));
    }
  } else if (shape == kHeart) {
    const float k = r * 0.52f;
    dl->AddCircleFilled(sc.At(cx - k, cy - r * 0.35f), k * sc.s, col, 16);
    dl->AddCircleFilled(sc.At(cx + k, cy - r * 0.35f), k * sc.s, col, 16);
    dl->AddTriangleFilled(sc.At(cx - 2.f * k, cy - r * 0.2f), sc.At(cx + 2.f * k, cy - r * 0.2f), sc.At(cx, cy + r), col);
  } else if (shape == kDot) {
    dl->AddCircleFilled(sc.At(cx, cy), r * 0.8f * sc.s, col, 16);
  }
}

void DrawText(ImDrawList* dl, const Screen& sc, float x, float y, const char* text, const uint8_t rgba[4],
              float squeeze = 1.f, float scale = 1.f) {
  const uint8_t shadowA = static_cast<uint8_t>(rgba[3] * 0xC0 / 0xFF);
  const float xs = squeeze * scale;
  float cx = x;
  if (fit::On()) {
    float w = 0.f;
    EachCell(text, [&](const Cell& c) { w += (c.space ? static_cast<float>(sFontW / 2) : c.shape != kNoShape ? static_cast<float>(ShapeW()) : c.g != nullptr ? static_cast<float>(c.g->w) : static_cast<float>(sFontW)) * xs; });
    fit::AddText(x, y, w, static_cast<float>(sFontW) * scale, text);
    if (fit::sFit.noDraw) return;
  }
  EachCell(text, [&](const Cell& c) {
    if (c.space) {
      cx += static_cast<float>(sFontW / 2) * xs;
      return;
    }
    if (c.shape != kNoShape) {
      const float cw = static_cast<float>(ShapeW()) * xs;
      DrawShape(dl, sc, c.shape, cx + cw / 2.f + 1.f, y + static_cast<float>(sFontW) * 0.42f * scale + 1.f, static_cast<float>(sFontW) * 0.36f * scale, IM_COL32(0, 0, 0, shadowA));
      DrawShape(dl, sc, c.shape, cx + cw / 2.f, y + static_cast<float>(sFontW) * 0.42f * scale, static_cast<float>(sFontW) * 0.36f * scale, Rgba(rgba));
      cx += cw;
      return;
    }
    const Glyph* g = c.g;
    if (g == nullptr) {
      cx += static_cast<float>(sFontW) * xs;
      return;
    }
    const float gy = y + (static_cast<float>(g->yofs) - 2.f) * scale;
    const float gw = static_cast<float>(g->w) * xs, gh = static_cast<float>(g->h) * scale;
    dl->AddImage(g->id, sc.At(cx + 1, gy + 1), sc.At(cx + 1 + gw, gy + 1 + gh), ImVec2(0, 0), ImVec2(1, 1),
                 IM_COL32(0, 0, 0, shadowA));
    dl->AddImage(g->id, sc.At(cx, gy), sc.At(cx + gw, gy + gh), ImVec2(0, 0), ImVec2(1, 1), Rgba(rgba));
    cx += gw;
  });
}

struct Shot {
  SpriteWorkLayout sp{};
  s16 offX = 0, offY = 0;
  s16 shift = 0;
  uint8_t winColor[4] = {255, 255, 255, 255};
  const GStexture* tex = nullptr;
  Picture pic;
  bool inset = false;
  bool valid = false;
  bool seen = false;
};

void UVOf(const SpriteWorkLayout& sp, const Picture& pic, float& s0, float& s1, float& t0, float& t1) {
  const int absW = std::abs(sp.w), absH = std::abs(sp.h);
  int left, width, top, height;
  if (sp.b76 == 0) {
    if (sp.uw != absW) {
      if (sp.uw < 0) left = sp.u, width = std::abs(sp.uw);
      else width = sp.uw - 2, left = sp.u + 1;
      width = std::max(width, 0);
    } else {
      left = sp.u, width = sp.uw;
    }
    if (sp.uh != absH) {
      if (sp.uh < 0) top = sp.v, height = std::abs(sp.uh);
      else height = sp.uh - 2, top = sp.v + 1;
      height = std::max(height, 0);
    } else {
      top = sp.v, height = sp.uh;
    }
  } else {
    left = sp.u, width = sp.uw, top = sp.v, height = sp.uh;
  }
  s0 = left / pic.w, s1 = (left + width) / pic.w;
  t0 = top / pic.h, t1 = (top + height) / pic.h;
}

void DrawSprite(ImDrawList* dl, const Screen& sc, const Shot& shot, float dy, const uint8_t* colorOverride = nullptr,
                float stretchW = 0.f, float atX = -1.f) {
  if (!shot.valid) return;
  const SpriteWorkLayout& sp = shot.sp;
  const Picture pic = shot.pic.ok ? shot.pic : PictureOf(shot.tex);
  if (!pic.ok) return;
  uint8_t c[4];
  const uint8_t* sc4 = colorOverride != nullptr ? colorOverride : sp.color;
  for (int i = 0; i < 4; i++) c[i] = static_cast<uint8_t>(sc4[i] * shot.winColor[i] / 255);
  if (c[3] == 0) return;
  const int absW = std::abs(sp.w), absH = std::abs(sp.h);
  float s0, s1, t0, t1;
  UVOf(sp, pic, s0, s1, t0, t1);
  if (shot.inset) s0 += 0.5f / pic.w, s1 -= 0.5f / pic.w, t0 += 0.5f / pic.h, t1 -= 0.5f / pic.h;
  float px = sp.x, py = sp.y, w = static_cast<float>(absW), h = static_cast<float>(absH);
  switch (sp.b76) {
  case 1: px = sp.x + (absW - sp.uw) / 2; py = sp.y + (absH - sp.uh) / 2; w = sp.uw, h = sp.uh; break;
  case 2: py = sp.y + (absH - sp.uh); w = sp.uw, h = sp.uh; break;
  case 3: px = sp.x + (absW - sp.uw); py = sp.y + (absH - sp.uh); w = sp.uw, h = sp.uh; break;
  default: break;
  }
  if (stretchW > 0.f) w = stretchW;
  if (atX >= 0.f) px = atX - shot.offX;
  px += shot.offX;
  py += shot.offY + dy;
  const float cx = w * 0.5f + px, cy = h * 0.5f + py;
  float xl = px - cx, xr = px + w - cx, yt = py - cy, yb = py + h - cy;
  if (sp.w < 0) std::swap(xl, xr);
  if (sp.h < 0) std::swap(yt, yb);
  const float cr = std::cos(sp.rot), sr = std::sin(sp.rot);
  auto corner = [&](float x, float y) {
    const float rx = x * cr + y * sr, ry = -x * sr + y * cr;
    return sc.At(cx + rx * sp.sx, cy + ry * sp.sy);
  };
  dl->AddImageQuad(pic.id, corner(xl, yb), corner(xl, yt), corner(xr, yt), corner(xr, yb), ImVec2(s0, t1),
                   ImVec2(s0, t0), ImVec2(s1, t0), ImVec2(s1, t1), Rgba(c));
}

void DrawSliced(ImDrawList* dl, const Screen& sc, const Shot& shot, float x, float y, float w, float edgeL, float edgeR,
                const uint8_t* colorOverride = nullptr) {
  if (!shot.seen) return;
  const SpriteWorkLayout& sp = shot.sp;
  const Picture pic = shot.pic.ok ? shot.pic : PictureOf(shot.tex);
  if (!pic.ok) return;
  uint8_t c[4];
  const uint8_t* sc4 = colorOverride != nullptr ? colorOverride : sp.color;
  for (int i = 0; i < 4; i++) c[i] = static_cast<uint8_t>(sc4[i] * shot.winColor[i] / 255);
  if (c[3] == 0) return;
  float s0, s1, t0, t1;
  UVOf(sp, pic, s0, s1, t0, t1);
  if (shot.inset) s0 += 0.5f / pic.w, s1 -= 0.5f / pic.w, t0 += 0.5f / pic.h, t1 -= 0.5f / pic.h;
  const float sw = static_cast<float>(std::abs(sp.w)), h = static_cast<float>(std::abs(sp.h));
  const float du = (s1 - s0) / sw;
  const float xs[4] = {x, x + edgeL, x + w - edgeR, x + w};
  const float us[4] = {s0, s0 + edgeL * du, s1 - edgeR * du, s1};
  for (int k = 0; k < 3; k++) {
    dl->AddImage(pic.id, sc.At(xs[k], y), sc.At(xs[k + 1], y + h), ImVec2(us[k], t0), ImVec2(us[k + 1], t1), Rgba(c));
  }
}

int sLogMenu = -1;
std::map<int, bool> sLoggedSprites;

void LogSprite(const WinWorkLayout* w, const SpriteWorkLayout* sp) {
  if (sLogMenu < 0 || w == nullptr || w->menuID != sLogMenu) return;
  const int key = sp->id * 8 + (sp->kind & 7);
  if (sLoggedSprites[key]) return;
  sLoggedSprites[key] = true;
  const auto* tex = static_cast<const GStexture*>(GSresGetResourceAllGroup(sp->tex2));
  int tw = 0, th = 0, fmt = -1;
  if (tex != nullptr) {
    tw = GXGetTexObjWidth(&tex->texObj), th = GXGetTexObjHeight(&tex->texObj), fmt = (int)GXGetTexObjFmt(&tex->texObj);
  }
  std::fprintf(stderr,
               "[menu sprites] menu 0x%X id %d kind %d flags 0x%X pos %d,%d size %d,%d tex2 0x%X (%dx%d fmt %d) uv %d,%d "
               "%dx%d colour %02X%02X%02X%02X b76 %d off %d,%d winA %d msg 0x%X\n",
               w->menuID, sp->id, sp->kind, sp->flags, sp->x, sp->y, sp->w, sp->h, sp->tex2, tw, th, fmt, sp->u, sp->v, sp->uw,
               sp->uh, sp->color[0], sp->color[1], sp->color[2], sp->color[3], sp->b76, w->offX, w->offY,
               reinterpret_cast<const uint8_t*>(&w->pad_90)[3], static_cast<unsigned>(sp->msg));
}

struct MenuItemView {
  GC_BITS4(u8 selectable : 1, u8 last : 1, u8 spriteType : 2, u8 low : 4)
  GC_BITS2(u8 top2 : 2, u8 rest1 : 6)
  u8 alpha;
  u8 pad3;
  s16 spriteID;
  s16 x, y, w, h;
  s16 cursorSprite;
  void* msg;
  void* callback;
  s16 next;
};
static_assert(sizeof(MenuItemView) == 0x28, "MENU_ITEM on PC");
struct MenuSpriteView {
  GC_BITS4(u16 last : 1, u16 fit : 1, u16 type : 2, u16 seq : 12)
  u8 pad2;
  s8 offX, offY;
  u8 alpha;
};
struct MenuSpriteValView {
  s16 u, v, w, h;
  u32 tex;
};

struct ItemPic {
  Shot shot;
  bool ok = false;
};

ItemPic ItemPicture(s32 menuId, int index) {
  ItemPic r;
  const auto* item = static_cast<const MenuItemView*>(menuItemBiosGetPtr(menuId, static_cast<u32>(index)));
  if (item == nullptr || item->spriteID == 0) return r;
  const auto* ms = static_cast<const MenuSpriteView*>(menuSpriteBiosGetPtr(static_cast<u32>(item->spriteID)));
  if (ms == nullptr || ms->type != 1) return r;
  const auto* val = static_cast<const MenuSpriteValView*>(menuSpriteBiosGetValPtr(const_cast<MenuSpriteView*>(ms)));
  if (val == nullptr) return r;
  SpriteWorkLayout& sp = r.shot.sp;
  sp.id = static_cast<s16>(index);
  sp.x = item->x, sp.y = item->y, sp.w = item->w, sp.h = item->h;
  sp.tex2 = val->tex;
  sp.u = val->u, sp.v = val->v, sp.uw = val->w, sp.uh = val->h;
  sp.color[0] = sp.color[1] = sp.color[2] = 255;
  sp.color[3] = static_cast<u8>(item->alpha * ms->alpha / 255);
  sp.sx = sp.sy = 1.f;
  sp.b76 = item->top2;
  r.shot.pic = PictureById(val->tex);
  r.shot.valid = r.shot.seen = r.shot.pic.ok;
  r.shot.inset = true;
  r.ok = r.shot.valid;
  return r;
}

int sProbeMenu = -1;
s32 sProbeLastActive = -2;
void ProbeItems() {
  if (sProbeMenu < 0) return;
  const s32 active = windowGetActiveID();
  if (active == sProbeLastActive) return;
  sProbeLastActive = active;
  const auto* md = static_cast<const uint8_t*>(menuDataBiosGetPtr(sProbeMenu));
  int index = *reinterpret_cast<const s16*>(md + 6);
  int loaded = 0, total = 0;
  for (int guard = 0; guard < 200; guard++) {
    const auto* item = static_cast<const MenuItemView*>(menuItemBiosGetPtr(sProbeMenu, static_cast<u32>(index)));
    const ItemPic p = ItemPicture(sProbeMenu, index);
    if (item->spriteID != 0) {
      total++;
      loaded += p.ok ? 1 : 0;
    }
    std::fprintf(stderr, "[menu probe] active 0x%X: menu 0x%X item %d sprite %d tex 0x%X %s pos %d,%d size %d,%d\n", active,
                 sProbeMenu, index, item->spriteID, p.shot.sp.tex2, p.ok ? "loaded" : "-", item->x, item->y, item->w, item->h);
    if (item->last) break;
    index = item->next;
  }
  std::fprintf(stderr, "[menu probe] active 0x%X: %d of %d pictures of menu 0x%X loaded\n", active, loaded, total, sProbeMenu);
}

struct Capture {
  const FieldMenu* menu = nullptr;
  Shot button, bar, flash, text, hand;
  uint32_t flip = 0;
  bool any = false;
};
Capture sBuilding, sShown;
bool sFrozenValid = false;
int sFrozenShift = 0;
float sFrozenWide = 1.f;
uint32_t sClosedFlip = 0;
float sFlashSpeed = 0.f;
float sLastRot = 0.f;
uint32_t sLastRotFlip = 0;

extern "C" int PortXD_WideMenuShiftNow(void);

Shot ShotOf(const WinWorkLayout* w, const SpriteWorkLayout* sp, s16 realY) {
  Shot s;
  s.sp = *sp;
  s.sp.y = realY;
  s.shift = static_cast<s16>(PortXD_WideMenuShiftNow());
  s.offX = static_cast<s16>(w->offX + s.shift);
  s.offY = w->offY;
  std::memcpy(s.winColor, &w->pad_90, 4);
  s.tex = static_cast<const GStexture*>(GSresGetResourceAllGroup(sp->tex2));
  s.valid = (sp->kind & 2) != 0;
  s.seen = true;
  return s;
}

void BarColour(const uint8_t* c, uint8_t* out) {
  if (c[1] == 0xD0 && c[2] == 0xC0 && c[3] == 0xC0) {
    out[0] = c[3], out[1] = c[2], out[2] = c[1], out[3] = c[0];
  } else {
    std::memcpy(out, c, 4);
  }
}

const char* EntryName() { return Tr("SETTINGS"); }
const char* EntryNameOf(int k) { return k == 2 ? Tr("SAVE STATES") : Tr("SETTINGS"); }

void DrawEntry(ImDrawList* dl, const Capture& cap, int sel) {
  if (!cap.any || cap.menu == nullptr) return;
  const Screen sc = ScreenNow();
  const int n = ExtraRows();
  for (int k = 1; k <= n; k++) {
    const int dy = kRow * k;
    const bool selected = sel == k;
    DrawSprite(dl, sc, cap.button, static_cast<float>(dy));
    if (selected) {
      uint8_t bar[4];
      BarColour(cap.bar.sp.color, bar);
      DrawSprite(dl, sc, cap.bar, static_cast<float>(dy), bar);
      DrawSprite(dl, sc, cap.flash, static_cast<float>(dy));
    }
    if (cap.text.seen) {
      const SpriteWorkLayout& t = cap.text.sp;
      const char* name = EntryNameOf(k);
      int rectW = TextWidth(name);
      const int rectH = sFontW + 1;
      const float squeeze = rectW > t.w && t.w > 0 ? static_cast<float>(t.w) / static_cast<float>(rectW) : 1.f;
      rectW = static_cast<int>(static_cast<float>(rectW) * squeeze);
      const int x = (t.w - rectW) / 2, y = (t.h - rectH) / 2 - 2;
      uint8_t col[4] = {0xF0, 0xF0, 0xF0, static_cast<uint8_t>(selected ? 0xFF : 0x80)};
      col[3] = static_cast<uint8_t>(col[3] * cap.text.winColor[3] / 255);
      DrawText(dl, sc, static_cast<float>(cap.text.offX + t.x + x), static_cast<float>(cap.text.offY + t.y + y + dy),
               name, col, squeeze);
    }
    if (selected) DrawSprite(dl, sc, cap.hand, static_cast<float>(dy));
  }
}

struct TitleCapture {
  Shot box, frame, text, info;
  uint32_t flip = 0;
  bool any = false;
};
TitleCapture sTitleBuilding, sTitleShown;

void DrawTextCentred(ImDrawList* dl, const Screen& sc, float x, float y, float w, float h, const char* text,
                     const uint8_t rgba[4]) {
  float tw = static_cast<float>(TextWidth(text));
  const float th = static_cast<float>(sFontW + 1);
  float squeeze = 1.f;
  if (w > 8.f && tw > w) squeeze = w / tw, tw = w;
  DrawText(dl, sc, std::floor(x + (w - tw) / 2.f), std::floor(y + (h - th) / 2.f), text, rgba, squeeze);
}

void DrawFitted(ImDrawList* dl, const Screen& sc, float x, float y, const char* text, const uint8_t rgba[4], float maxW) {
  const float tw = static_cast<float>(TextWidth(text));
  DrawText(dl, sc, x, y, text, rgba, tw > maxW && maxW > 8.f ? maxW / tw : 1.f);
}

void DrawTitleEntry(ImDrawList* dl, const TitleCapture& cap, bool selected) {
  if (!cap.any) return;
  const Screen sc = ScreenNow();
  Shot box = cap.box;
  box.sp.x = static_cast<s16>(box.sp.x + kTitleDx);
  DrawSprite(dl, sc, box, 0.f);
  if (selected) {
    Shot frame = cap.frame;
    frame.sp.x = static_cast<s16>(frame.sp.x + kTitleDx);
    DrawSprite(dl, sc, frame, 0.f);
  }
  if (cap.text.seen) {
    const UseFont font(kTitleFont);
    const SpriteWorkLayout& t = cap.text.sp;
    uint8_t col[4] = {0xF0, 0xF0, 0xF0, 0xFF};
    col[3] = static_cast<uint8_t>(col[3] * cap.text.winColor[3] / 255);
    DrawTextCentred(dl, sc, static_cast<float>(cap.text.offX + t.x + kTitleDx), static_cast<float>(cap.text.offY + t.y),
                    static_cast<float>(t.w), static_cast<float>(t.h), TitleExtrasText(), col);
  }
  if (selected && cap.info.seen) {
    uint8_t col[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    col[3] = static_cast<uint8_t>(col[3] * cap.info.winColor[3] / 255);
    const float ix = static_cast<float>(cap.info.offX + cap.info.sp.x);
    DrawFitted(dl, sc, ix, static_cast<float>(cap.info.offY + cap.info.sp.y - 8), TitleInfoText(), col, 624.f - ix);
  }
}

void DrawTitleModsEntry(ImDrawList* dl, const TitleCapture& cap, bool selected) {
  if (!cap.any) return;
  const Screen sc = ScreenNow();
  const float boxW = static_cast<float>(std::abs(cap.box.sp.w));
  const float x = static_cast<float>(cap.box.offX + cap.box.sp.x + kTitleDx - kModsGap - kModsW);
  const float y = static_cast<float>(cap.box.offY + cap.box.sp.y);
  DrawSliced(dl, sc, cap.box, x, y, static_cast<float>(kModsW), 22.f, 22.f);
  if (selected && cap.frame.seen) {
    const float fx = x + static_cast<float>(cap.frame.sp.x - cap.box.sp.x) + static_cast<float>(cap.frame.offX - cap.box.offX);
    const float fw = static_cast<float>(kModsW) + static_cast<float>(std::abs(cap.frame.sp.w)) - boxW;
    DrawSliced(dl, sc, cap.frame, fx, static_cast<float>(cap.frame.offY + cap.frame.sp.y), fw, 24.f, 24.f);
  }
  if (cap.text.seen) {
    const UseFont font(kTitleFont);
    const SpriteWorkLayout& t = cap.text.sp;
    uint8_t col[4] = {0xF0, 0xF0, 0xF0, 0xFF};
    col[3] = static_cast<uint8_t>(col[3] * cap.text.winColor[3] / 255);
    DrawTextCentred(dl, sc, x, static_cast<float>(cap.text.offY + t.y), static_cast<float>(kModsW), static_cast<float>(t.h), ModsText(),
                    col);
  }
  if (selected && cap.info.seen) {
    uint8_t col[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    col[3] = static_cast<uint8_t>(col[3] * cap.info.winColor[3] / 255);
    const float ix = static_cast<float>(cap.info.offX + cap.info.sp.x);
    DrawFitted(dl, sc, ix, static_cast<float>(cap.info.offY + cap.info.sp.y - 8), ModsInfoText(), col, 624.f - ix);
  }
}

constexpr int kOnlineW = 140, kOnlineDy = 33;
const char* OnlineText() { return Tr("ONLINE"); }
const char* OnlineInfoText() { return Tr("Trade Pokemon with a friend online (PC version)."); }
void DrawTitleOnlineEntry(ImDrawList* dl, const TitleCapture& cap, bool selected) {
  if (!cap.any) return;
  const Screen sc = ScreenNow();
  const float boxW = static_cast<float>(std::abs(cap.box.sp.w));
  const float x = static_cast<float>(cap.box.offX + cap.box.sp.x + kTitleDx - kModsGap - kModsW);
  const float y = static_cast<float>(cap.box.offY + cap.box.sp.y + kOnlineDy);
  DrawSliced(dl, sc, cap.box, x, y, static_cast<float>(kOnlineW), 22.f, 22.f);
  if (selected && cap.frame.seen) {
    const float fx = x + static_cast<float>(cap.frame.sp.x - cap.box.sp.x) + static_cast<float>(cap.frame.offX - cap.box.offX);
    const float fw = static_cast<float>(kOnlineW) + static_cast<float>(std::abs(cap.frame.sp.w)) - boxW;
    DrawSliced(dl, sc, cap.frame, fx, static_cast<float>(cap.frame.offY + cap.frame.sp.y + kOnlineDy), fw, 24.f, 24.f);
  }
  if (cap.text.seen) {
    const UseFont font(kTitleFont);
    const SpriteWorkLayout& t = cap.text.sp;
    uint8_t col[4] = {0xF0, 0xF0, 0xF0, 0xFF};
    col[3] = static_cast<uint8_t>(col[3] * cap.text.winColor[3] / 255);
    DrawTextCentred(dl, sc, x, static_cast<float>(cap.text.offY + t.y + kOnlineDy), static_cast<float>(kOnlineW), static_cast<float>(t.h),
                    OnlineText(), col);
  }
  if (selected && cap.info.seen) {
    uint8_t col[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    col[3] = static_cast<uint8_t>(col[3] * cap.info.winColor[3] / 255);
    DrawText(dl, sc, static_cast<float>(cap.info.offX + cap.info.sp.x), static_cast<float>(cap.info.offY + cap.info.sp.y - 8),
             OnlineInfoText(), col);
  }
}

struct Row {
  const char* id;
  const char* (*label)();
  int step;
  bool enhancedOnly;
  const char* unit;
};
const Row kRows[] = {
    {"video.resolution_scale", [] { return Tr("Resolution"); }, 1, false, ""},
    {"video.performance", [] { return Tr("Performance mode"); }, 0, false, ""},
    {"video.widescreen", [] { return Tr("Widescreen"); }, 0, false, ""},
    {"video.widescreen_shape", [] { return Tr("Widescreen shape"); }, 0, false, ""},
    {"video.widescreen_edge_menus", [] { return Tr("Menus at the edges"); }, 0, false, ""},
    {"video.fullscreen", [] { return Tr("Full screen"); }, 0, false, ""},
    {"video.borderless_window", [] { return Tr("Borderless window"); }, 0, false, ""},
    {"video.frame_rate", [] { return Tr("Frame rate"); }, 0, false, ""},
    {"video.frame_pacing", [] { return Tr("Frame pacing"); }, 0, false, ""},
    {"video.anti_aliasing", [] { return Tr("Anti-aliasing"); }, 0, false, ""},
    {"video.texture_filtering", [] { return Tr("Texture filtering"); }, 0, false, ""},
    {"video.graphics_mode", [] { return Tr("Graphics mode"); }, 0, false, ""},
    {"video.hd_textures", [] { return Tr("HD textures"); }, 0, true, ""},
    {"video.fps_counter", [] { return Tr("Frame rate counter"); }, 0, false, ""},
    {"video.photo_mode", [] { return Tr("Photo mode"); }, 0, true, ""},
    {"video.mega_effect", [] { return Tr("Mega light show"); }, 0, true, ""},
    {"video.cutscene_glow", [] { return Tr("Cutscene glow"); }, 0, true, ""},
    {"x.looks", [] { return Tr("Looks"); }, 0, false, ""},
    {"x.mods", [] { return Tr("MODS"); }, 0, false, ""},
    {"x.speedrun_timer", [] { return Tr("Speedrun timer"); }, 0, false, ""},
    {"x.speedrun_category", [] { return Tr("Timer category"); }, 0, false, ""},
    {"x.speedrun_start", [] { return Tr("Timer start (Custom)"); }, 0, false, ""},
    {"x.speedrun_end", [] { return Tr("Timer end (Custom)"); }, 0, false, ""},
    {"video.speedrun_timer_position", [] { return Tr("Timer position"); }, 0, false, ""},
    {"video.speedrun_timer_size", [] { return Tr("Timer size"); }, 10, false, "%"},
    {"video.speedrun_timer_splits", [] { return Tr("Timer split list"); }, 0, false, ""},
    {"x.play_stats", [] { return Tr("Play statistics"); }, 0, false, ""},
    {"audio.master_volume", [] { return Tr("Volume"); }, 10, false, "%"},
    {"audio.music_volume", [] { return Tr("Music"); }, 10, false, "%"},
    {"audio.sfx_volume", [] { return Tr("Sound effects"); }, 10, false, "%"},
    {"audio.cry_volume", [] { return Tr("Cries"); }, 10, false, "%"},
    {"audio.menu_music", [] { return Tr("Music in menus"); }, 0, false, ""},
    {"controls.button_icons", [] { return Tr("Button pictures"); }, 0, false, ""},
    {"touch.layout", [] { return Tr("Touch layout"); }, 0, false, ""},
    {"touch.show", [] { return Tr("Show buttons"); }, 0, false, ""},
    {"touch.size", [] { return Tr("Button size"); }, 10, false, "%"},
    {"touch.opacity", [] { return Tr("See-through"); }, 10, false, "%"},
    {"touch.haptics", [] { return Tr("Vibrate on press"); }, 0, false, ""},
    {"touch.stick", [] { return Tr("Touch stick"); }, 0, false, ""},
    {"touch.ff_button", [] { return Tr("Fast-forward button"); }, 0, false, ""},
    {"system.language", [] { return Tr("Language"); }, 0, false, ""},
    {"language.restart_now", [] { return Tr("Restart now"); }, 0, false, ""},
    {"language.next_start", [] { return Tr("Next start"); }, 0, false, ""},
    {"gameplay.text_speed", [] { return Tr("Text speed"); }, 0, true, ""},
    {"gameplay.fast_forward", [] { return Tr("Fast-forward"); }, 0, true, ""},
    {"gameplay.fast_forward_mode", [] { return Tr("Fast-forward key"); }, 0, true, ""},
    {"gameplay.fast_forward_speed", [] { return Tr("Fast-forward speed"); }, 1, true, "x"},
    {"gameplay.fast_battle_animations", [] { return Tr("Fast animations"); }, 0, true, ""},
    {"gameplay.team_exp_share", [] { return Tr("Exp. Share for all"); }, 0, true, ""},
    {"audio.ff_music", [] { return Tr("Music while fast-forwarding"); }, 0, true, ""},
    {"audio.ff_effects", [] { return Tr("Effects while fast-forwarding"); }, 0, true, ""},
    {"gameplay.physical_special_split", [] { return Tr("Physical/special split"); }, 0, true, ""},
    {"gameplay.tm_move_names", [] { return Tr("TMs show their move"); }, 0, true, ""},
    {"gameplay.random_forms", [] { return Tr("Random looks"); }, 0, true, ""},
    {"gameplay.skip_opening", [] { return Tr("Speed up the opening"); }, 0, true, ""},
    {"gameplay.skip_intro_movies", [] { return Tr("Skip the logo movies"); }, 0, true, ""},
    {"gameplay.pokedex", [] { return Tr("Pokédex"); }, 0, true, ""},
    {"gameplay.pokedex_show_all", [] { return Tr("Pokédex shows all"); }, 0, false, ""},
    {"gameplay.pokedex_moon_entries", [] { return Tr("Pokédex Moon entries"); }, 0, false, ""},
    {"video.battle_revolution_models", [] { return Tr("Battle Revolution models"); }, 0, true, ""},
    {"system.pause_on_focus_loss", [] { return Tr("Pause in the background"); }, 0, true, ""},
    {"gameplay.keep_battle_replays", [] { return Tr("Keep battle replays"); }, 0, false, ""},
    {"gameplay.battle_replays_kept", [] { return Tr("Battle replays kept"); }, 10, false, ""},
    {"system.background_controller", [] { return Tr("Controller in the background"); }, 0, false, ""},
    {"system.discord_presence", [] { return Tr("Discord presence"); }, 0, false, ""},
    {"system.stream_overlay", [] { return Tr("Stream overlay"); }, 0, false, ""},
    {"system.stream_overlay_moving", [] { return Tr("Moving pictures"); }, 0, false, ""},
    {"system.stream_overlay_look", [] { return Tr("Stream overlay look"); }, 0, false, ""},
    {"gameplay.auto_save", [] { return Tr("Auto save"); }, 0, true, ""},
    {"gameplay.auto_save_new_place", [] { return Tr("Save at a new place"); }, 1, true, ""},
    {"gameplay.auto_save_every", [] { return Tr("Save every"); }, 5, true, ""},
    {"gameplay.auto_save_catch", [] { return Tr("Save after a catch"); }, 1, true, ""},
    {"gameplay.auto_save_battles", [] { return Tr("Save after battles"); }, 0, true, ""},
    {"system.save_states", [] { return Tr("Save states"); }, 0, true, ""},
    {"cheats.enabled", [] { return Tr("Enable cheats"); }, 0, true, ""},
    {nullptr, [] { return Tr("Back"); }, 0, false, ""},
};

struct Page {
  std::vector<const Row*> rows;
  int cursor = 0;
  bool changed = false;
  float flashRot = 0.f;
  float pulse = 0.f;
  float titleTimer = 0.f;
  int first = 0;
  std::vector<float> rowAlpha;
  float age = 0.f;
  std::chrono::steady_clock::time_point lastRefresh{};
};
constexpr int kVisibleRows = 10;
Page sPage;

namespace secs {

constexpr int kSections = 5;
const char* SectionName(int i) {
  switch (i) {
  case 0: return Tr("PICTURE");
  case 1: return Tr("SOUND");
  case 2: return Tr("SPEED");
  case 3: return Tr("CONTROLS");
  default: return Tr("MEMO");
  }
}
int SectionOf(const Row& r) {
  if (r.id == nullptr) return 4;
  const std::string id = r.id;
  if (id == "x.looks") return 0;
  if (id == "video.speedrun_timer_position" || id == "video.speedrun_timer_size" || id == "video.speedrun_timer_splits") return 4;
  if (id.rfind("video.", 0) == 0) return 0;
  if (id.rfind("gameplay.auto_save", 0) == 0) return 4;
  if (id.rfind("audio.ff_", 0) == 0) return 2;
  if (id.rfind("audio.", 0) == 0) return 1;
  if (id.rfind("gameplay.", 0) == 0) return 2;
  if (id.rfind("controls.", 0) == 0 || id.rfind("touch.", 0) == 0) return 3;
  return 4;
}

struct State {
  int section = 0;
  const Row* row = nullptr;
  int first = 0;
  float descAge = 0.f;
};
State sB;
std::vector<std::vector<const Row*>> sSec(kSections);

void Collect() {
  for (auto& v : sSec) v.clear();
  for (const Row* r : sPage.rows) {
    if (r->id != nullptr) sSec[static_cast<size_t>(SectionOf(*r))].push_back(r);
  }
}
bool Find(const Row* row, int& sec, int& idx) {
  for (int s = 0; s < kSections; s++) {
    for (size_t i = 0; i < sSec[static_cast<size_t>(s)].size(); i++) {
      if (sSec[static_cast<size_t>(s)][i] == row) return sec = s, idx = static_cast<int>(i), true;
    }
  }
  return false;
}
int NextSection(int from, int dir) {
  for (int k = 1; k <= kSections; k++) {
    const int s = (from + dir * k + kSections * 2) % kSections;
    if (!sSec[static_cast<size_t>(s)].empty()) return s;
  }
  return from;
}
void Reset() {
  sB = State();
  Collect();
  const int s = NextSection(kSections - 1, 1);
  sB.section = s;
  sB.row = sSec[static_cast<size_t>(s)].empty() ? nullptr : sSec[static_cast<size_t>(s)].front();
  int tsec = 0, trow = 0;
  if (const char* e = std::getenv("XD_SETTINGS_PAGE"); e != nullptr && std::sscanf(e, "%d:%d", &tsec, &trow) == 2 && tsec >= 0 && tsec < kSections &&
                                                         !sSec[static_cast<size_t>(tsec)].empty()) {
    sB.section = tsec;
    sB.row = sSec[static_cast<size_t>(tsec)][static_cast<size_t>(std::clamp(trow, 0, static_cast<int>(sSec[static_cast<size_t>(tsec)].size()) - 1))];
  }
}
const Row* BackRow() {
  for (const Row* r : sPage.rows) {
    if (r->id == nullptr) return r;
  }
  return nullptr;
}
void Navigate(const PortMenuInput* in, bool withBack) {
  Collect();
  int sec = sB.section, idx = 0;
  const bool onBack = sB.row != nullptr && sB.row->id == nullptr;
  if (!onBack && (sB.row == nullptr || !Find(sB.row, sec, idx))) {
    Reset();
    if (!Find(sB.row, sec, idx)) return;
  }
  const int before = sec;
  if (in->pressed & PAD_TRIGGER_L) sec = NextSection(sec, -1);
  if (in->pressed & PAD_TRIGGER_R) sec = NextSection(sec, +1);
  if (sec != before) {
    sB.descAge = 0.f;
    sB.first = 0;
    sB.row = sSec[static_cast<size_t>(sec)].front();
    idx = 0;
  } else if (onBack) {
    idx = static_cast<int>(sSec[static_cast<size_t>(sec)].size());
  }
  const int sn = static_cast<int>(sSec[static_cast<size_t>(sec)].size());
  const int n = sn + (withBack ? 1 : 0);
  int next = idx;
  if (in->repeat & PAD_BUTTON_UP) next = (idx + n - 1) % n;
  if (in->repeat & PAD_BUTTON_DOWN) next = (idx + 1) % n;
  if (next != idx) sB.descAge = 0.f;
  sB.section = sec;
  sB.row = next < sn ? sSec[static_cast<size_t>(sec)][static_cast<size_t>(next)] : BackRow();
  for (size_t i = 0; i < sPage.rows.size(); i++) {
    if (sPage.rows[i] == sB.row) sPage.cursor = static_cast<int>(i);
  }
}
std::vector<const Row*> TitleRows() {
  std::vector<const Row*> v = sSec[static_cast<size_t>(sB.section)];
  if (const Row* back = BackRow()) v.push_back(back);
  return v;
}
}

int TimerWhich(const Row& r) {
  if (r.id == nullptr) return -1;
  if (std::strcmp(r.id, "x.speedrun_timer") == 0) return 0;
  if (std::strcmp(r.id, "x.speedrun_start") == 0) return 1;
  if (std::strcmp(r.id, "x.speedrun_end") == 0) return 2;
  if (std::strcmp(r.id, "x.speedrun_category") == 0) return 3;
  return -1;
}
bool IsTimerRow(const Row& r) { return TimerWhich(r) >= 0; }
bool IsStatsRow(const Row& r) { return r.id != nullptr && std::strcmp(r.id, "x.play_stats") == 0; }
bool IsModsRow(const Row& r) { return r.id != nullptr && std::strcmp(r.id, "x.mods") == 0; }
bool IsLooksRow(const Row& r) { return r.id != nullptr && std::strcmp(r.id, "x.looks") == 0; }
bool IsSpecialRow(const Row& r) { return IsTimerRow(r) || IsStatsRow(r) || IsModsRow(r) || IsLooksRow(r); }
std::string LooksNowId() {
  const std::vector<std::string> sources = xd::pt::CurrentLooks().sources;
  for (const engine::rulesets::LooksPreset& p : xd::rulesets::Registry().Presets()) {
    if (engine::rulesets::Ranked({p.id, p.sources, {}}, xd::rulesets::Registry()) == engine::rulesets::Ranked({"", sources, {}}, xd::rulesets::Registry())) return p.id;
  }
  return "custom";
}
std::string LooksNowText() { return xd::rulesets::text::StyleName(LooksNowId()); }
std::string LooksNowShort() { return xd::rulesets::text::StyleShort(LooksNowId()); }
const char* const kTimerModes[] = {"Off", "Real time", "Without loads"};

bool IsLanguageRow(const char* id) { return id != nullptr && std::strcmp(id, xd::languages::kSetting) == 0; }
xd::languages::Pack LanguagePack() {
  static xd::languages::Pack pack;
  static std::chrono::steady_clock::time_point at{};
  const auto now = std::chrono::steady_clock::now();
  if (at == std::chrono::steady_clock::time_point{} || now - at > std::chrono::seconds(1)) {
    pack = xd::languages::ReadPack(xd::SettingsFolder());
    at = now;
  }
  return pack;
}
bool LanguageInGame(const std::string& id) {
  return id == "us" || (xd::xg::Off(xd::xg::Feature::LanguagePacks) == nullptr && LanguagePack().Has(id));
}
bool sLangAck = false;
bool sLangConfirm = false;
bool IsActionRow(const char* id) { return id != nullptr && std::strncmp(id, "language.", 9) == 0; }
bool LanguagePending() {
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find(xd::languages::kSetting);
  if (i == es::kNoSetting) return false;
  const std::string want = reg.ValueText(i);
  return (LanguageInGame(want) ? want : std::string("us")) != xd::languages::Active()->id;
}

extern "C" bool PortTouchPad_InUse(void);
bool RowShown(const Row& r) {
  if (r.id == nullptr) return true;
  if (IsTimerRow(r)) return true;
  if (IsModsRow(r)) return !sPageFromTitle && xd::scriptext::HasMenuEntries();
  if (IsLooksRow(r)) return !sPageFromTitle && xd::pt::LooksChangeAvailable(nullptr);
  if (IsStatsRow(r)) return xd::speedrun::PlaythroughChosen();
  if (IsActionRow(r.id)) return LanguagePending() && !sLangAck;
  if (std::strncmp(r.id, "gameplay.auto_save_", 19) == 0) {
    const size_t m = es::Global().Find("gameplay.auto_save");
    if (m == es::kNoSetting || es::Global().ValueOf(m).i == 0) return false;
  }
  if (std::strcmp(r.id, "audio.ff_effects") == 0) {
    const size_t m = es::Global().Find("audio.ff_music");
    if (m != es::kNoSetting && es::Global().ValueText(m) != "realtime") return false;
  }
  if (std::strcmp(r.id, "gameplay.physical_special_split") == 0) return false;
  if (std::strncmp(r.id, "touch.", 6) == 0) {
    if (!PortTouchPad_InUse()) return false;
#ifndef __ANDROID__
    if (std::strcmp(r.id, "touch.haptics") == 0) return false;
#endif
  }
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find(r.id);
  if (i == es::kNoSetting || !reg.Get(i).implemented) return false;
  if (std::strcmp(r.id, xd::battle_models::kSetting) == 0 && !PortXD_BattleModelsFound()) return false;
  return !r.enhancedOnly || reg.CurrentPreset() != es::Preset::Original;
}

std::string ShortOf(const char* english);
std::string ValueShortAt(const Row& r, int32_t value) {
  if (r.id == nullptr) return "";
  if (IsLooksRow(r)) return LooksNowShort();
  if (IsTimerRow(r)) return ShortOf(xd::speedrun::RowName(TimerWhich(r), value));
  if (IsModsRow(r) || IsStatsRow(r) || IsActionRow(r.id)) return "";
  const es::Registry& reg = es::Global();
  const es::Definition& d = reg.Get(reg.Find(r.id));
  if (d.type == es::Type::Enum && value >= 0 && value < static_cast<int32_t>(d.choices.size())) return ShortOf(d.choices[value].name.c_str());
  return "";
}

std::string ValueTextAt(const Row& r, const es::Value& v) {
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find(r.id);
  const es::Definition& d = reg.Get(i);
  switch (d.type) {
  case es::Type::Bool: return v.i ? Tr("On") : Tr("Off");
  case es::Type::Enum:
    if (v.i < 0 || v.i >= static_cast<int32_t>(d.choices.size())) return "?";
    if (IsLanguageRow(r.id)) return engine::i18n::LanguageName(d.choices[v.i].id);
    return Tr(d.choices[v.i].name);
  case es::Type::Int: {
    std::string name = d.IntName(v.i);
    if (!name.empty()) {
      if (name == "Match the window") return Tr("Window");
      name = Tr(name);
      const size_t paren = name.find(" (");
      return paren != std::string::npos ? name.substr(0, paren) : name;
    }
    return std::to_string(v.i) + r.unit;
  }
  default: return reg.ValueText(i);
  }
}

std::string ValueShort(const Row& r) {
  if (r.id == nullptr || IsModsRow(r) || IsStatsRow(r) || IsActionRow(r.id)) return "";
  if (IsLooksRow(r)) return LooksNowShort();
  if (IsTimerRow(r)) return ValueShortAt(r, xd::speedrun::RowValue(TimerWhich(r)));
  const es::Registry& reg = es::Global();
  return ValueShortAt(r, reg.ValueOf(reg.Find(r.id)).i);
}

std::string ValueText(const Row& r) {
  if (r.id == nullptr) return "";
  if (IsTimerRow(r)) return Tr(xd::speedrun::RowName(TimerWhich(r), xd::speedrun::RowValue(TimerWhich(r))));
  if (IsModsRow(r)) return "";
  if (IsLooksRow(r)) return LooksNowText();
  if (IsStatsRow(r)) return Tr("See below");
  if (IsActionRow(r.id)) return std::strcmp(r.id, "language.restart_now") == 0 && sLangConfirm ? Tr("Press A again") : "";
  const es::Registry& reg = es::Global();
  return ValueTextAt(r, reg.ValueOf(reg.Find(r.id)));
}

std::vector<std::pair<std::string, std::string>> RowValueForms(const Row& r) {
  std::vector<std::pair<std::string, std::string>> v;
  if (r.id == nullptr) return v;
  if (IsTimerRow(r)) {
    for (int k = 0; k < xd::speedrun::RowCount(TimerWhich(r)); k++) v.emplace_back(Tr(xd::speedrun::RowName(TimerWhich(r), k)), ShortOf(xd::speedrun::RowName(TimerWhich(r), k)));
    return v;
  }
  if (IsModsRow(r)) return {{"", ""}};
  if (IsLooksRow(r)) {
    std::vector<std::pair<std::string, std::string>> forms;
    for (const char* id : {"original_xd", "most_modern", "br_first", "custom"}) forms.emplace_back(xd::rulesets::text::StyleName(id), xd::rulesets::text::StyleShort(id));
    return forms;
  }
  if (IsStatsRow(r)) return {{Tr("See below"), ""}};
  if (IsActionRow(r.id)) return {{"", ""}, {Tr("Press A again"), ""}};
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find(r.id);
  if (i == es::kNoSetting) return v;
  const es::Definition& d = reg.Get(i);
  auto at = [&](int32_t x) {
    es::Value val;
    val.i = x;
    v.emplace_back(ValueTextAt(r, val), ValueShortAt(r, x));
  };
  switch (d.type) {
  case es::Type::Bool: at(0), at(1); break;
  case es::Type::Enum:
    for (size_t k = 0; k < d.choices.size(); k++) at(static_cast<int32_t>(k));
    break;
  case es::Type::Int:
    if (!d.intNames.empty()) {
      for (const auto& n : d.intNames) at(n.first);
    } else {
      at(d.minInt), at(d.maxInt), at((d.minInt + d.maxInt) / 2);
    }
    break;
  default: v.emplace_back(ValueText(r), ""); break;
  }
  return v;
}

void ApplyMenuSoundVolume() {
  const es::Registry& reg = es::Global();
  float gain = static_cast<float>(reg.Int("audio.master_volume").Get()) / 100.f;
  if (reg.Find("audio.sfx_volume") != es::kNoSetting) gain *= static_cast<float>(reg.Int("audio.sfx_volume").Get()) / 100.f;
  PortSfx_SetVolume(gain);
}

namespace cw {
bool IsRow(const char* id);
bool Intercept(bool turningOn);
bool Active();
bool Input(const PortMenuInput* in, bool& changed, int& sound);
void Draw(ImDrawList* dl, const Screen& sc);
std::string KeyName();
std::string Text(int step);
void SwitchOn();
void Dismiss();
}

void RebuildRows() {
  const Row* cur = sPage.cursor < static_cast<int>(sPage.rows.size()) ? sPage.rows[sPage.cursor] : nullptr;
  sPage.rows.clear();
  for (const Row& r : kRows) {
    if (RowShown(r)) sPage.rows.push_back(&r);
  }
  sPage.cursor = 0;
  for (size_t k = 0; k < sPage.rows.size(); k++) {
    if (sPage.rows[k] == cur) sPage.cursor = static_cast<int>(k);
  }
}

void Change(const Row& r, int dir) {
  if (IsTimerRow(r)) {
    const int w = TimerWhich(r), n = xd::speedrun::RowCount(w);
    xd::speedrun::SetRow(w, (xd::speedrun::RowValue(w) + dir + n) % n);
    sPage.changed = true;
    return;
  }
  if (IsStatsRow(r) || IsModsRow(r) || IsLooksRow(r)) return;
  if (IsActionRow(r.id)) return;
  es::Registry& reg = es::Global();
  const size_t i = reg.Find(r.id);
  const es::Definition& d = reg.Get(i);
  es::Value v = reg.ValueOf(i);
  switch (d.type) {
  case es::Type::Bool: v.i = v.i ? 0 : 1; break;
  case es::Type::Enum: {
    const int n = static_cast<int>(d.choices.size());
    v.i = (v.i + dir + n) % n;
    break;
  }
  case es::Type::Int:
    if (!d.intNames.empty()) {
      size_t at = 0;
      for (size_t k = 0; k < d.intNames.size(); k++) {
        if (d.intNames[k].first == v.i) at = k;
      }
      at = (at + d.intNames.size() + dir) % d.intNames.size();
      v.i = d.intNames[at].first;
    } else {
      v.i = std::clamp(v.i + dir * std::max(r.step, 1), d.minInt, d.maxInt);
    }
    break;
  default: return;
  }
  if (cw::IsRow(r.id) && v.i != 0 && cw::Intercept(true)) return;
  if (!reg.Set(i, v)) return;
  sPage.changed = true;
  std::fprintf(stderr, "[settings menu] %s = %s\n", r.id, reg.ValueText(i).c_str());
  if (IsLanguageRow(r.id)) {
    engine::i18n::SetLanguage(d.choices[v.i].id);
    sLangAck = false;
    sLangConfirm = false;
    RebuildRows();
  }
  if (std::strcmp(r.id, "audio.ff_music") == 0) RebuildRows();
  if (std::strncmp(r.id, "video.", 6) == 0) {
    PortVideo_ApplySettings();
  } else if (std::strcmp(r.id, "audio.master_volume") == 0) {
    PortAudio_SetVolume(static_cast<float>(v.i) / 100.f);
    ApplyMenuSoundVolume();
  } else {
    PortXD_AudioCategoryVolumeChanged(r.id, v.i);
    if (std::strcmp(r.id, "audio.sfx_volume") == 0) ApplyMenuSoundVolume();
  }
}

void OpenModsList();
void CloseModsList();
void PageOpen(void*) {
  sFrozenValid = sShown.any;
  sFrozenShift = sShown.button.shift;
  sFrozenWide = PortVideo_WideScale();
  sPage.rows.clear();
  for (const Row& r : kRows) {
    if (RowShown(r)) sPage.rows.push_back(&r);
  }
  sPage.cursor = 0;
  sPage.first = 0;
  sPage.changed = false;
  sPage.rowAlpha.clear();
  sPage.age = 0.f;
  sPage.titleTimer = 0.f;
  sPage.lastRefresh = {};
  if (sModsOnly) OpenModsList();
}

namespace ng { bool OpenPlaythroughLooks(); }
bool sLooksAfter = false;
void PageClose(void*) {
  if (sLooksAfter) {
    sLooksAfter = false;
    std::fprintf(stderr, "[settings menu] Looks: the playthrough's looks page opens%s\n", ng::OpenPlaythroughLooks() ? "" : " (refused)");
  }
  if (sModsOnly) sModsOnly = false, CloseModsList();
  sClosedFlip = PortVI_GetFlipCount();
  if (sShown.any) sShown.flip = sClosedFlip;
  if (sPage.changed) {
    if (xd::SaveSettings(es::Global()) == xd::SettingsSave::Saved) {
      std::fprintf(stderr, "[settings menu] saved to %ls\n", (xd::SettingsFolder() / es::Registry::kFileName).wstring().c_str());
    }
  }
}

constexpr s32 kOptMenu = 0x117;
constexpr int kOptBgTop = 74, kOptBgBottom = 75, kOptDescFirst = 76, kOptDescLast = 84, kOptPanel = 85, kOptRowBar = 86,
              kOptHeader = 89, kOptExit = 90, kOptChoice = 91, kOptChoice2 = 92, kOptExitCursor = 95;
constexpr float kScrRowTop = 96.f, kScrPitch = 44.f, kScrBarH = 40.f;
constexpr int kScrRows = 5;
constexpr uint16_t kScrFont = 1;
constexpr uint16_t kScrInfoFont = 0;
bool sLookScreen = false;

void KeepOptionsPictures() {
  static bool kept = false, framesKept = false;
  if (!framesKept) {
    int f = 0;
    for (int i = 36; i <= 44; i++) f += ItemPicture(0x33, i).ok ? 1 : 0;
    for (int i = 66; i <= 74; i++) f += ItemPicture(0x35, i).ok ? 1 : 0;
    framesKept = f == 18;
  }
  if (kept) return;
  int n = 0;
  for (int i = kOptBgTop; i <= kOptExitCursor; i++) n += ItemPicture(kOptMenu, i).ok ? 1 : 0;
  if (n == kOptExitCursor - kOptBgTop + 1) {
    kept = true;
    std::fprintf(stderr, "[settings menu] the OPTIONS screen's pictures kept for the settings screen\n");
  }
}

bool TwoChoices(const Row& r) {
  if (r.id == nullptr || IsSpecialRow(r) || IsActionRow(r.id)) return false;
  const es::Registry& reg = es::Global();
  if (reg.Find(r.id) == es::kNoSetting) return false;
  const es::Definition& d = reg.Get(reg.Find(r.id));
  return d.type == es::Type::Bool || (d.type == es::Type::Enum && d.choices.size() == 2);
}

int ChoiceNames(const Row& r, std::string& left, std::string& right) {
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find(r.id);
  const es::Definition& d = reg.Get(i);
  const es::Value v = reg.ValueOf(i);
  if (d.type == es::Type::Bool) {
    left = Tr("On"), right = Tr("Off");
    return v.i ? 0 : 1;
  }
  left = Tr(d.choices[0].name), right = Tr(d.choices[1].name);
  if (std::strcmp(r.id, "video.frame_rate") == 0) left = "30", right = "60";
  return v.i == 0 ? 0 : 1;
}

void Choose(const Row& r) {
  Change(r, +1);
}

template <class F> std::vector<std::string> WrapBy(const std::string& text, F&& widthOf) {
  std::vector<std::string> lines;
  std::string line, word;
  auto addChars = [&](const std::string& chars) {
    for (const char* q = chars.c_str(); *q != 0;) {
      const char* st = q;
      NextCodePoint(q);
      const std::string ch(st, q), tryLine = line + ch;
      if (!line.empty() && static_cast<float>(TextWidth(tryLine.c_str())) > widthOf(lines.size())) {
        lines.push_back(line);
        line = ch;
      } else {
        line = tryLine;
      }
    }
  };
  auto flush = [&]() {
    if (word.empty()) return;
    const std::string tryLine = line.empty() ? word : line + " " + word;
    if (!line.empty() && static_cast<float>(TextWidth(tryLine.c_str())) > widthOf(lines.size())) {
      lines.push_back(line);
      line.clear();
    } else if (!line.empty()) {
      line = tryLine;
      word.clear();
      return;
    }
    if (static_cast<float>(TextWidth(word.c_str())) > widthOf(lines.size())) addChars(word);
    else line = word;
    word.clear();
  };
  for (const char* p = text.c_str(); *p != 0;) {
    const char* start = p;
    const uint32_t cp = NextCodePoint(p);
    if (cp == ' ') {
      flush();
    } else if (cp >= 0x3000 && cp != 0xA0) {
      flush();
      addChars(std::string(start, p));
    } else {
      word.append(start, p);
    }
  }
  flush();
  if (!line.empty()) lines.push_back(line);
  return lines;
}
std::vector<std::string> Wrap(const std::string& text, float w) {
  return WrapBy(text, [w](size_t) { return w; });
}
std::vector<std::string> WrapPaged(const std::string& text, float w, float lastW, int perPage) {
  std::vector<std::string> lines = Wrap(text, w);
  if (static_cast<int>(lines.size()) <= perPage) return lines;
  return WrapBy(text, [=](size_t line) { return static_cast<int>(line % static_cast<size_t>(perPage)) == perPage - 1 ? lastW : w; });
}

std::string Description(const Row& r) {
  if (r.id == nullptr) return Tr("Save any changes and leave the settings.");
  if (IsTimerRow(r)) return xd::speedrun::TimerRowInfo(TimerWhich(r));
  if (IsModsRow(r)) return Tr("The things mods let you do from here. Choose one and press A.");
  if (IsLooksRow(r)) return Tr("Which models this playthrough shows: the order of Ultra Sun / Ultra Moon, Battle Revolution and XD's own, and a pick for single Pokemon. Press A. Only pictures change, never a battle. The models are read when the game starts: a soft reset or CONTINUE shows a change.");
  if (IsStatsRow(r)) return xd::speedrun::StatsText();
  if (cw::IsRow(r.id)) {
    return sPageFromTitle ? Fmt(Tr("Cheats for this save. Once on, %s opens the cheat menu while you play."), cw::KeyName().c_str())
                          : Fmt(Tr("Cheats for this save: %s opens the cheat menu."), cw::KeyName().c_str());
  }
  const es::Registry& reg = es::Global();
  if (IsActionRow(r.id)) {
    return std::strcmp(r.id, "language.restart_now") == 0
               ? Tr("Starts the game again now in the new language. Progress you have not saved is lost.")
               : Tr("Keeps the new language for the next time the game starts. Nothing happens now.");
  }
  if (IsLanguageRow(r.id)) {
    if (const char* xg = xd::xg::Off(xd::xg::Feature::LanguagePacks)) {
      if (!LanguageInGame(reg.ValueText(reg.Find(r.id)))) return Fmt(Tr("Game text stays as it is on XG: %s Menus added by this port are translated."), Tr(xg));
    } else if (!LanguageInGame(reg.ValueText(reg.Find(r.id)))) {
      return Tr("Game text needs the European disc pack; menus added by this port are translated.");
    }
    if (LanguagePending() && sLangAck) return Tr("The new language is used the next time the game starts.");
    return Tr("Takes effect the next time the game starts.");
  }
  return Tr(reg.Get(reg.Find(r.id)).description);
}

uint8_t PulseAlpha(float t) {
  return t < 0.5f ? static_cast<uint8_t>(255 - static_cast<int>(128.f * std::sin(3.14f * t / 0.5f))) : 255;
}

void DrawItem(ImDrawList* dl, const Screen& sc, int index, float x, float y, float w = -1.f, float h = -1.f,
              uint8_t alpha = 255, float edge = 0.f) {
  ItemPic p = ItemPicture(kOptMenu, index);
  if (!p.ok) return;
  SpriteWorkLayout& sp = p.shot.sp;
  sp.color[3] = static_cast<uint8_t>(sp.color[3] * alpha / 255);
  if (h >= 0.f) sp.h = static_cast<s16>(sp.h < 0 ? -h : h);
  if (edge > 0.f) {
    DrawSliced(dl, sc, p.shot, x, y, w >= 0.f ? w : std::abs(static_cast<float>(sp.w)), edge, edge);
    return;
  }
  sp.x = static_cast<s16>(x), sp.y = static_cast<s16>(y);
  if (w >= 0.f) sp.w = static_cast<s16>(sp.w < 0 ? -w : w);
  DrawSprite(dl, sc, p.shot, 0.f);
}

void DrawItemAsIs(ImDrawList* dl, const Screen& sc, int index) {
  const auto* item = static_cast<const MenuItemView*>(menuItemBiosGetPtr(kOptMenu, static_cast<u32>(index)));
  DrawItem(dl, sc, index, item->x, item->y);
}

void DrawTriangle(ImDrawList* dl, const Screen& sc, float x, float y, float size, int dir, ImU32 col) {
  const float h = size * 0.5f, d = h * 0.6f;
  switch (dir) {
  case 0: dl->AddTriangleFilled(sc.At(x - h, y + d), sc.At(x + h, y + d), sc.At(x, y - d), col); break;
  case 1: dl->AddTriangleFilled(sc.At(x - h, y - d), sc.At(x, y + d), sc.At(x + h, y - d), col); break;
  case 2: dl->AddTriangleFilled(sc.At(x + d, y - h), sc.At(x + d, y + h), sc.At(x - d, y), col); break;
  default: dl->AddTriangleFilled(sc.At(x - d, y - h), sc.At(x + d, y), sc.At(x - d, y + h), col); break;
  }
}

void FillWindow(ImDrawList* dl, ImU32 col) {
  float W = 640.f, H = 480.f;
  if (ImGui::GetCurrentContext() != nullptr) W = ImGui::GetIO().DisplaySize.x, H = ImGui::GetIO().DisplaySize.y;
  dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), col);
}

std::string ShortOf(const char* english) {
  const std::string e = english;
  if (e == "Confirm New Game") return Tr("Confirm");
  if (e == "First control") return Tr("1st control");
  if (e == "Credits start") return Tr("Credits");
  if (e == "Black before cinematic") return Tr("Black, pre-film");
  if (e == "Black after last text") return Tr("Black, last text");
  if (e == "Without loads") return Tr("No loads");
  if (e == "Follows your thumb") return Tr("Follows thumb");
  return "";
}

std::string CutTo(const std::string& text, float room) {
  std::string t = text;
  while (!t.empty() && static_cast<float>(TextWidth((t + "...").c_str())) > room) {
    size_t cut = t.size() - 1;
    while (cut > 0 && (static_cast<uint8_t>(t[cut]) & 0xC0) == 0x80) cut--;
    t.erase(cut);
  }
  return t.empty() ? t : t + "...";
}

struct RowLay {
  std::string label;
  std::string value;
  float labelS = 1.f;
  float valueS = 1.f;
  float scale = 1.f;
  float labelRoom = 0.f;
  float valueRoom = 0.f;
  bool labelCut = false;
  bool valueCut = false;
  int how = 0;
};
std::string WithoutParen(const std::string& t) {
  const size_t p = t.rfind(" (");
  return p != std::string::npos && p > 2 && t.back() == ')' ? t.substr(0, p) : std::string();
}
RowLay FitRowOnly(const char* label, const std::string& value, const std::string& shortValue, float avail, float gap) {
  RowLay L;
  L.label = label, L.value = value;
  auto W = [](const std::string& t) { return static_cast<float>(TextWidth(t.c_str())); };
  const std::string shortLabel = WithoutParen(label);
  const std::string sv = shortValue.empty() ? WithoutParen(value) : shortValue;
  constexpr float kMinScale = 0.72f, kMinSqueeze = 0.85f;
  if (value.empty()) {
    L.value.clear();
    const float lw = W(label);
    L.labelRoom = avail;
    if (lw > avail && avail > 8.f) {
      if (!shortLabel.empty() && W(shortLabel) <= avail) return L.label = shortLabel, L.how = 1, L;
      if (lw * kMinScale <= avail) return L.scale = avail / lw, L.how = 2, L;
      L.scale = kMinScale, L.labelCut = true, L.how = 3;
    }
    return L;
  }
  const float lw = W(label), vw = W(value);
  L.labelRoom = lw, L.valueRoom = vw;
  if (lw + gap + vw <= avail) return L;
  if (!sv.empty() && lw + gap + W(sv) <= avail) return L.value = sv, L.valueRoom = W(sv), L.how = 1, L;
  if (!shortLabel.empty() && W(shortLabel) + gap + vw <= avail) return L.label = shortLabel, L.labelRoom = W(shortLabel), L.how = 1, L;
  if (!shortLabel.empty() && !sv.empty() && W(shortLabel) + gap + W(sv) <= avail) {
    return L.label = shortLabel, L.value = sv, L.labelRoom = W(shortLabel), L.valueRoom = W(sv), L.how = 1, L;
  }
  if (!shortLabel.empty()) L.label = shortLabel;
  if (!sv.empty()) L.value = sv;
  const float l2 = W(L.label), v2 = W(L.value);
  const float k = (avail - gap) / (l2 + v2);
  L.how = 2;
  if (k >= kMinScale) return L.scale = std::min(1.f, k), L.labelRoom = l2 * L.scale, L.valueRoom = v2 * L.scale, L;
  if (k >= kMinScale * kMinSqueeze) {
    L.scale = kMinScale, L.labelS = L.valueS = k / kMinScale;
    return L.labelRoom = l2 * k, L.valueRoom = v2 * k, L;
  }
  L.scale = kMinScale, L.how = 3;
  const float room = avail - gap, lN = l2 * kMinScale, vN = v2 * kMinScale;
  L.valueRoom = std::min(vN, std::max(room * 0.5f, room - lN));
  L.labelRoom = room - L.valueRoom;
  L.labelCut = lN > L.labelRoom + 0.5f, L.valueCut = vN > L.valueRoom + 0.5f;
  return L;
}
RowLay FitRow(const char* label, const std::string& value, const std::string& shortValue, float avail, float gap) {
  const RowLay L = FitRowOnly(label, value, shortValue, avail, gap);
  if (L.how >= 2 && fit::On()) {
    fit::sFit.notes.push_back(std::string(L.how == 3 ? "C" : "N") + "'" + label + "' + '" + value + "' in " + std::to_string(static_cast<int>(avail)) + " px -> '" + L.label + "' '" + L.value + "'");
  }
  return L;
}

void DrawFitText(ImDrawList* dl, const Screen& sc, float x, float y, float room, const std::string& text, const uint8_t* col, float squeeze, float scale,
                 bool cut, bool chosen, bool alignRight) {
  const float nat = static_cast<float>(TextWidth(text.c_str())) * squeeze * scale;
  if (!cut || nat <= room + 0.5f) {
    DrawText(dl, sc, alignRight ? x + room - nat : x, y, text.c_str(), col, squeeze, scale);
    return;
  }
  if (!chosen) {
    const std::string t = CutTo(text, room / (squeeze * scale));
    DrawText(dl, sc, x, y, t.c_str(), col, squeeze, scale);
    return;
  }
  static const auto t0 = std::chrono::steady_clock::now();
  const float t = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count();
  const float over = nat - room, speed = 28.f, cycle = 2.f + over / speed;
  const float at = std::fmod(t, cycle), off = std::clamp((at - 1.f) * speed, 0.f, over);
  if (fit::On()) {
    fit::AddText(x, y, room, static_cast<float>(sFontW) * scale, text.c_str());
    if (fit::sFit.noDraw) return;
    fit::sFit.mute = true;
  }
  dl->PushClipRect(sc.At(x, y - 3.f), sc.At(x + room, y + static_cast<float>(sFontW + 4) * scale), true);
  DrawText(dl, sc, x - off, y, text.c_str(), col, squeeze, scale);
  dl->PopClipRect();
  fit::sFit.mute = false;
}

#include "ui_kit.inc"

void DrawScreenRow(ImDrawList* dl, const Screen& sc, float mid, const char* label, bool sel, uint8_t pulse, int set, const std::string& left,
                   const std::string& right, const std::string& value, const std::string& shortValue) {
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  const UseFont font(kScrFont);
  const float labelW = static_cast<float>(TextWidth(label)), room = 321.f - 8.f - 74.f;
  DrawText(dl, sc, 74.f, std::floor(mid - static_cast<float>(sFontW + 1) / 2.f), label, white, labelW > room ? room / labelW : 1.f);
  const float boxY = mid - 12.f;
  auto inBox = [&](float x, float w, const std::string& text) {
    const RowLay L = FitRow("", text, "", w - 16.f, 0.f);
    const float tw = std::min(w - 16.f, static_cast<float>(TextWidth(L.value.c_str())) * L.valueS * L.scale);
    DrawFitText(dl, sc, std::floor(x + (w - tw) / 2.f), std::floor(boxY + (24.f - static_cast<float>(sFontW + 1) * L.scale) / 2.f), tw, L.value, white, L.valueS, L.scale, L.how == 3, sel, false);
  };
  if (set >= 0) {
    DrawItem(dl, sc, set == 0 ? kOptChoice : kOptChoice2, set == 0 ? 321.f : 449.f, boxY, -1.f, -1.f, sel ? pulse : 255);
    inBox(321.f, 121.f, left);
    inBox(449.f, 121.f, right);
    return;
  }
  DrawItem(dl, sc, kOptChoice, 321.f, boxY, 249.f, -1.f, sel ? pulse : 255, 14.f);
  const RowLay L = FitRow("", value, shortValue, 249.f - 2.f * 34.f, 0.f);
  const float tw = std::min(249.f - 2.f * 34.f, static_cast<float>(TextWidth(L.value.c_str())) * L.valueS * L.scale);
  DrawFitText(dl, sc, std::floor(321.f + (249.f - tw) / 2.f), std::floor(boxY + (24.f - static_cast<float>(sFontW + 1) * L.scale) / 2.f), tw, L.value, white, L.valueS, L.scale, L.how == 3, sel, false);
  if (sel) {
    fit::Art(321.f + 14.f, mid - 6.f, 12, 12, "left arrow");
    fit::Art(321.f + 249.f - 26.f, mid - 6.f, 12, 12, "right arrow");
    DrawTriangle(dl, sc, 321.f + 20.f, mid, 12.f, 2, IM_COL32(0xF0, 0xF0, 0xF0, 0xFF));
    DrawTriangle(dl, sc, 321.f + 249.f - 20.f, mid, 12.f, 3, IM_COL32(0xF0, 0xF0, 0xF0, 0xFF));
  }
}

void DrawScreenHeader(ImDrawList* dl, const Screen& sc, const std::string& name) {
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  const UseFont font(kScrFont);
  const float ty = 38.f + std::floor((22.f - static_cast<float>(sFontW + 1)) / 2.f);
  DrawText(dl, sc, 82.f, ty, EntryName(), white);
  const float nw = static_cast<float>(TextWidth(name.c_str()));
  const float cx = 588.f - 22.f - 6.f - nw / 2.f - 4.f;
  kit::Key(dl, sc, cx - nw / 2.f - 22.f, ty + 11.f, "L");
  DrawText(dl, sc, cx - nw / 2.f, ty, name.c_str(), white);
  kit::Key(dl, sc, cx + nw / 2.f + 22.f, ty + 11.f, "R");
}

void DrawScreenDesc(ImDrawList* dl, const Screen& sc, const std::string& text, float age, int forcePage = -1) {
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  const UseFont font(kScrInfoFont);
  const std::vector<std::string> lines = WrapPaged(text, 446.f, 446.f, 2);
  fit::Region(90.f, 355.f, 542.f, 430.f, "description box");
  const int pages = std::max(1, (static_cast<int>(lines.size()) + 1) / 2);
  const int page = forcePage >= 0 ? std::min(forcePage, pages - 1) : kit::DescPageNow(text, pages, static_cast<int>(lines.size()), 2);
  for (int k = 0; k < 2; k++) {
    const size_t li = static_cast<size_t>(page * 2 + k);
    if (li < lines.size()) DrawText(dl, sc, 90.f, 363.f + 33.f * static_cast<float>(k), lines[li].c_str(), white);
  }
  if (pages > 1) {
    fit::Art(538.f, 418.f, 14.f, 14.f, "more arrow");
    DrawTriangle(dl, sc, 545.f, 425.f + 2.f * std::sin(kit::Time() * 6.28f), 14.f, 1, IM_COL32(0xF0, 0xF0, 0xF0, 0xE0));
  }
}

void DrawSettingsScreen(ImDrawList* dl, float dt) {
  const Screen sc = ScreenNow();
  secs::Collect();
  const std::vector<const Row*> vis = secs::TitleRows();
  const int n = static_cast<int>(vis.size());
  int cur = 0;
  for (int i = 0; i < n; i++) {
    if (vis[static_cast<size_t>(i)] == secs::sB.row) cur = i;
  }
  FillWindow(dl, IM_COL32(0, 0, 0, 255));
  kit::OptionsScreen(dl, sc);
  for (int i = kOptDescFirst; i <= kOptDescLast; i++) DrawItemAsIs(dl, sc, i);
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  DrawScreenHeader(dl, sc, secs::SectionName(secs::sB.section));
  const int shown = std::min(n, kScrRows);
  sPage.first = std::clamp(sPage.first, std::max(0, cur - shown + 1), cur);
  sPage.first = std::clamp(sPage.first, 0, n - shown);
  if (static_cast<int>(sPage.rowAlpha.size()) != n) sPage.rowAlpha.assign(n, 0.f);
  for (int i = 0; i < n; i++) {
    const float target = i == cur ? 255.f : 0.f;
    const float step = 255.f * dt / 0.15f;
    float& a = sPage.rowAlpha[i];
    a = a < target ? std::min(target, a + step) : std::max(target, a - step);
  }
  const uint8_t pulse = PulseAlpha(sPage.titleTimer);
  for (int i = sPage.first; i < sPage.first + shown; i++) {
    const Row& r = *vis[static_cast<size_t>(i)];
    const bool sel = i == cur;
    const float y = kScrRowTop + kScrPitch * static_cast<float>(i - sPage.first);
    const float mid = y + kScrBarH / 2.f;
    DrawItem(dl, sc, kOptRowBar, 0.f, y, 640.f, kScrBarH, static_cast<uint8_t>(sPage.rowAlpha[i]));
    const UseFont font(kScrFont);
    if (r.id == nullptr) {
      DrawItem(dl, sc, kOptExit, 437.f, mid - 16.f);
      if (sel) DrawItem(dl, sc, kOptExitCursor, 434.f, mid - 19.f, -1.f, -1.f, pulse);
      DrawTextCentred(dl, sc, 437.f, mid - 16.f, 144.f, 32.f, Tr("EXIT"), white);
      continue;
    }
    std::string left, right, value;
    int set = -1;
    if (TwoChoices(r)) set = ChoiceNames(r, left, right);
    else value = ValueText(r);
    DrawScreenRow(dl, sc, mid, r.label(), sel, pulse, set, left, right, value, ValueShort(r));
  }
  if (sPage.first > 0) DrawTriangle(dl, sc, 320.f, 75.f, 16.f, 0, IM_COL32(0xF0, 0xF0, 0xF0, 0xE0));
  if (sPage.first + shown < n) DrawTriangle(dl, sc, 320.f, 328.f, 16.f, 1, IM_COL32(0xF0, 0xF0, 0xF0, 0xE0));
  secs::sB.descAge += dt;
  DrawScreenDesc(dl, sc, Description(*secs::sB.row), secs::sB.descAge);
  if (sPage.age < 0.25f) FillWindow(dl, IM_COL32(0, 0, 0, std::clamp(static_cast<int>(255.f * (1.f - sPage.age / 0.25f)), 0, 255)));
}

namespace bag {

constexpr uint32_t kSheet = 0x16BD, kArrows = 0x16BE, kCursor = 0x16C1;
using namespace secs;

void Frame(ImDrawList* dl, const Screen& sc, int active, const bool* live) {
  using kit::Spr;
  Spr(dl, sc, kSheet, 152, 166, 8, 8, 24, 96, 324, 340);
  Spr(dl, sc, kSheet, 152, 166, 8, 8, 24, 40, 324, 34);
  Spr(dl, sc, kSheet, 66, 0, 4, 76, 75, 37, 222, 76);
  Spr(dl, sc, kSheet, 0, 0, 65, 104, 10, 37, 65, 104);
  Spr(dl, sc, kSheet, 0, 0, 65, 104, 297, 37, -65, 104);
  Spr(dl, sc, kSheet, 128, 166, 14, 6, 10, 141, 14, 264);
  Spr(dl, sc, kSheet, 128, 166, 14, 6, 348, 141, 14, 264);
  Spr(dl, sc, kSheet, 144, 166, 6, 6, 37, 434, 298, 6);
  Spr(dl, sc, kSheet, 184, 0, 27, 35, 10, 405, 27, 35);
  Spr(dl, sc, kSheet, 184, 0, 27, 35, 335, 405, -27, 35);
  for (int i = 0; live != nullptr && i < kSections; i++) {
    const float x = 91.f + 40.f * static_cast<float>(i);
    const uint8_t a = live[i] ? 255 : 90;
    Spr(dl, sc, kSheet, 33, 144, 31, 31, x, 80, 31, 31, a);
    if (i == active) Spr(dl, sc, kSheet, 1, 144, 31, 31, x, 80, 31, 31);
  }
}
void Pill(ImDrawList* dl, const Screen& sc, float x0, float x1, float y) { kit::ListPill(dl, sc, x0, x1, y); }
void DescBox(ImDrawList* dl, const Screen& sc) {
  using kit::Spr;
  Spr(dl, sc, kSheet, 152, 166, 8, 8, 380, 348, 235, 86);
  Spr(dl, sc, kSheet, 187, 36, 24, 16, 366, 342, 24, 16);
  Spr(dl, sc, kSheet, 187, 36, 24, 16, 604, 342, -24, 16);
  Spr(dl, sc, kSheet, 187, 36, 24, 16, 366, 424, 24, -16);
  Spr(dl, sc, kSheet, 187, 36, 24, 16, 604, 424, -24, -16);
  Spr(dl, sc, kSheet, 128, 166, 14, 6, 366, 358, 14, 67);
  Spr(dl, sc, kSheet, 128, 166, 14, 6, 614, 358, 14, 67);
  Spr(dl, sc, kSheet, 144, 166, 6, 6, 390, 342, 214, 6);
  Spr(dl, sc, kSheet, 144, 166, 6, 6, 390, 434, 214, 6);
}

void Plate(ImDrawList* dl, const Screen& sc, const std::string& name) {
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  fit::Art(44.f, 48.f, 10, 17, "plate arrow");
  fit::Art(319.f, 48.f, 10, 17, "plate arrow");
  kit::TextC(dl, sc, 62.f, 56.f - std::floor(static_cast<float>(sFontW + 1) / 2.f) + 2.f, 248.f, name, white, 1.f, 1);
  kit::Spr(dl, sc, kArrows, 2, 15, 10, 17, 44.f, 48.f, 10, 17);
  kit::Spr(dl, sc, kArrows, 2, 15, 10, 17, 319.f, 48.f, -10, 17);
}

constexpr float kRowTop = 141.f, kPitch = 30.f, kRowsShown = 9.f;

void DrawDescription(ImDrawList* dl, const Screen& sc, const std::string& text, float age, int forcePage = -1) {
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  DescBox(dl, sc);
  const UseFont font(1);
  const std::vector<std::string> lines = WrapPaged(text, 210.f, 196.f, 3);
  const int pages = std::max(1, (static_cast<int>(lines.size()) + 2) / 3);
  const int page = forcePage >= 0 ? std::min(forcePage, pages - 1) : kit::DescPageNow(text, pages, static_cast<int>(lines.size()), 3);
  fit::Region(391.f, 350.f, 606.f, 430.f, "description box");
  for (int k = 0; k < 3; k++) {
    const size_t li = static_cast<size_t>(page * 3 + k);
    if (li < lines.size()) DrawText(dl, sc, 391.f, 354.f + 24.f * static_cast<float>(k), lines[li].c_str(), white);
  }
  if (pages > 1) {
    fit::Art(598.f, 417.f, 13, 8, "more arrow");
    kit::Spr(dl, sc, kArrows, 23, 48, 13, 8, 598.f, 417.f + 2.f * std::sin(kit::Time() * 6.28f), 13, 8);
  }
}

void DrawRow(ImDrawList* dl, const Screen& sc, float top, const char* label, const std::string& value, const std::string& shortValue, bool sel,
             bool arrows, const uint8_t* colour = nullptr) {
  const uint8_t white0[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  const uint8_t* white = colour != nullptr ? colour : white0;
  const UseFont font(1);
  const float ty = std::floor(top + 14.f - static_cast<float>(sFontW + 1) / 2.f);
  if (sel) Pill(dl, sc, 28.f, 344.f, top);
  const float vr = arrows ? 316.f : 336.f;
  const RowLay L = FitRow(label, value, shortValue, vr - 51.f - 4.f, arrows || !value.empty() ? 26.f : 10.f);
  const float vw = L.valueCut ? L.valueRoom : static_cast<float>(TextWidth(L.value.c_str())) * L.valueS * L.scale;
  const float ty2 = ty + (1.f - L.scale) * static_cast<float>(sFontW) / 2.f;
  DrawFitText(dl, sc, 51.f, ty2, L.labelRoom, L.label, white, L.labelS, L.scale, L.labelCut, sel, false);
  if (!L.value.empty()) DrawFitText(dl, sc, vr - L.valueRoom, ty2, L.valueRoom, L.value, white, L.valueS, L.scale, L.valueCut, sel, true);
  if (arrows && !L.value.empty()) {
    fit::Art(vr - vw - 16.f, top + 5.5f, 10, 17, "left arrow");
    fit::Art(vr + 6.f, top + 5.5f, 10, 17, "right arrow");
    kit::Spr(dl, sc, kArrows, 2, 15, 10, 17, vr - vw - 16.f, top + 5.5f, 10, 17);
    kit::Spr(dl, sc, kArrows, 2, 15, 10, 17, vr + 6.f, top + 5.5f, -10, 17);
  }
}

void Draw(ImDrawList* dl, float dt) {
  const Screen sc = ScreenNow();
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  FillWindow(dl, IM_COL32(0, 0, 0, 128));
  Collect();
  bool live[kSections];
  for (int i = 0; i < kSections; i++) live[i] = !sSec[static_cast<size_t>(i)].empty();
  Frame(dl, sc, sB.section, live);
  Plate(dl, sc, SectionName(sB.section));
  kit::Prompt(dl, sc, 380.f, 44.f, {"L", "R"}, Tr("PAGE"));
  const std::vector<const Row*>& rows = sSec[static_cast<size_t>(sB.section)];
  const int n = static_cast<int>(rows.size()), shown = std::min(n, static_cast<int>(kRowsShown));
  int at = 0;
  for (int i = 0; i < n; i++) {
    if (rows[static_cast<size_t>(i)] == sB.row) at = i;
  }
  sB.first = std::clamp(sB.first, std::max(0, at - shown + 1), at);
  sB.first = std::clamp(sB.first, 0, std::max(0, n - shown));
  for (int i = sB.first; i < sB.first + shown; i++) {
    const Row& r = *rows[static_cast<size_t>(i)];
    const bool sel = &r == sB.row;
    DrawRow(dl, sc, kRowTop + kPitch * static_cast<float>(i - sB.first), r.label(), ValueText(r), ValueShort(r), sel,
            sel && !ValueText(r).empty() && !IsSpecialRow(r) && !IsActionRow(r.id));
  }
  if (sB.first > 0) kit::Spr(dl, sc, kArrows, 23, 1, 13, 8, 180.f, 128.f, 13, 8);
  if (sB.first + shown < n) kit::Spr(dl, sc, kArrows, 23, 48, 13, 8, 180.f, 414.f, 13, 8);
  if (sB.row != nullptr) {
    sB.descAge += dt;
    DrawDescription(dl, sc, Description(*sB.row), sB.descAge);
  } else {
    DescBox(dl, sc);
  }
}

struct ModsList {
  bool up = false;
  int cursor = 0, first = 0;
} sMods;

void DrawMods(ImDrawList* dl) {
  const Screen sc = ScreenNow();
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  FillWindow(dl, IM_COL32(0, 0, 0, 128));
  const bool dots[kSections] = {true, false, false, false, false};
  Frame(dl, sc, 0, dots);
  Plate(dl, sc, Tr("MODS"));
  const int n = static_cast<int>(xd::scriptext::MenuEntryCount()), shown = std::min(n, static_cast<int>(kRowsShown));
  sMods.first = std::clamp(sMods.first, std::max(0, sMods.cursor - shown + 1), sMods.cursor);
  sMods.first = std::clamp(sMods.first, 0, std::max(0, n - shown));
  for (int i = sMods.first; i < sMods.first + shown; i++) {
    DrawRow(dl, sc, kRowTop + kPitch * static_cast<float>(i - sMods.first), xd::scriptext::MenuEntryLabel(static_cast<size_t>(i)), "", "", i == sMods.cursor, false);
  }
  if (sMods.first > 0) kit::Spr(dl, sc, kArrows, 23, 1, 13, 8, 180.f, 128.f, 13, 8);
  if (sMods.first + shown < n) kit::Spr(dl, sc, kArrows, 23, 48, 13, 8, 180.f, 414.f, 13, 8);
  static float age = 0.f;
  age += 1.f / 60.f;
  if (n > 0) DrawDescription(dl, sc, Fmt(Tr("From the mod %s. Press A to use it."), xd::scriptext::MenuEntryMod(static_cast<size_t>(sMods.cursor))), age);
  else DescBox(dl, sc);
}

}

void PlayMenuSound(s32 menuId, int event);
s32 PageSoundMenu();

void CloseModsList() { bag::sMods.up = false; }
void OpenModsList() {
  bag::sMods = bag::ModsList();
  bag::sMods.up = true;
  xd::scriptext::EntryPageReset();
}
bool ModsListFrame(const PortMenuInput* in) {
  if (xd::scriptext::EntryPageUp()) {
    xd::scriptext::EntryPageFrame(in);
    return true;
  }
  const int n = static_cast<int>(xd::scriptext::MenuEntryCount());
  int event = 0;
  if (n > 0 && (in->repeat & PAD_BUTTON_UP)) bag::sMods.cursor = (bag::sMods.cursor + n - 1) % n, event = kSoundMove;
  if (n > 0 && (in->repeat & PAD_BUTTON_DOWN)) bag::sMods.cursor = (bag::sMods.cursor + 1) % n, event = kSoundMove;
  if (n > 0 && (in->pressed & PAD_BUTTON_A)) {
    xd::scriptext::MenuEntryRun(static_cast<size_t>(bag::sMods.cursor));
    PlayMenuSound(PageSoundMenu(), kSoundChoose);
    return true;
  }
  if ((in->pressed & (PAD_BUTTON_B | PAD_BUTTON_START)) || n == 0) {
    bag::sMods.up = false;
    PlayMenuSound(PageSoundMenu(), kSoundBack);
    PortInput_LatchHeld();
    return !sModsOnly;
  }
  if (event != 0) PlayMenuSound(PageSoundMenu(), event);
  bag::DrawMods(port_imgui::Foreground());
  return true;
}

bool PageFrame(void*, const PortMenuInput* in) {
  kit::DescInput(in, false);
  const PortMenuInput none{};
  struct CheatWarning {
    int sound = 0;
    ~CheatWarning() {
      if (sound != 0) PlayMenuSound(PageSoundMenu(), sound);
      if (cw::Active() && ImGui::GetCurrentContext() != nullptr) cw::Draw(port_imgui::Foreground(), ScreenNow());
    }
  } cheatWarning;
  if (cw::Active()) {
    bool on = false;
    cw::Input(in, on, cheatWarning.sound);
    if (on) sPage.changed = true;
    in = &none;
  }
  const int n = static_cast<int>(sPage.rows.size());
  const int cursorBefore = sPage.cursor;
  const bool changedBefore = sPage.changed;
  sPage.changed = false;
  struct Sound {
    int event = 0;
    ~Sound() {
      if (event != 0) PlayMenuSound(PageSoundMenu(), event);
    }
  } sound;
  if (in->pressed != 0 && std::getenv("XD_SETTINGS_DEBUG") != nullptr) {
    std::fprintf(stderr, "[settings menu] pressed 0x%X held 0x%X cursor %d of %d\n", in->pressed, in->held, sPage.cursor, n);
  }
  const bool screen = (sPageFromTitle || sLookScreen) && ItemPicture(kOptMenu, kOptPanel).ok;
  const bool bagLook = !sPageFromTitle && !sLookScreen && xd::kit2::Texture(bag::kSheet).ok;
  if (bagLook && bag::sMods.up) return ModsListFrame(in);
  if (bagLook) {
    if (sPage.age == 0.f) secs::Reset();
    secs::Navigate(in, false);
  } else if (screen) {
    if (sPage.age == 0.f) secs::Reset();
    secs::Navigate(in, true);
  } else {
    if (in->repeat & PAD_BUTTON_UP) sPage.cursor = (sPage.cursor + n - 1) % n;
    if (in->repeat & PAD_BUTTON_DOWN) sPage.cursor = (sPage.cursor + 1) % n;
  }
  const Row& row = *sPage.rows[sPage.cursor];
  if (row.id != nullptr) {
    if (screen && TwoChoices(row)) {
      if (in->repeat & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) Choose(row);
    } else {
      if (in->repeat & PAD_BUTTON_LEFT) Change(row, -1);
      if (in->repeat & PAD_BUTTON_RIGHT) Change(row, +1);
    }
    if (IsActionRow(row.id)) {
      if (in->pressed & PAD_BUTTON_A) {
        if (std::strcmp(row.id, "language.restart_now") == 0) {
          if (!sLangConfirm) {
            sLangConfirm = true;
          } else {
            xd::SaveSettings(es::Global());
            xd::pt::RestartNow("language changed");
            sound.event = kSoundChoose;
            return false;
          }
        } else {
          sLangAck = true;
          sLangConfirm = false;
          RebuildRows();
        }
        sPage.changed = true;
      }
    } else if (in->pressed & PAD_BUTTON_A) {
      if (IsModsRow(row)) OpenModsList();
      else if (IsLooksRow(row)) {
        sLooksAfter = true;
        sound.event = kSoundChoose;
        return false;
      } else Change(row, +1);
    }
  } else if (in->pressed & PAD_BUTTON_A) {
    sPage.changed = changedBefore;
    sound.event = kSoundChoose;
    return false;
  }
  if (sPage.cursor != cursorBefore || sPage.changed) sound.event = kSoundMove;
  sPage.changed = sPage.changed || changedBefore;
  if (in->pressed & (PAD_BUTTON_B | PAD_BUTTON_START)) {
    sound.event = kSoundBack;
    return false;
  }

  ImDrawList* dl = port_imgui::Foreground();
  const auto now = std::chrono::steady_clock::now();
  float dt = sPage.lastRefresh.time_since_epoch().count() == 0
                 ? 1.f / 60.f
                 : std::chrono::duration<float>(now - sPage.lastRefresh).count();
  sPage.lastRefresh = now;
  dt = std::clamp(dt, 0.f, 0.1f);
  sPage.flashRot += sFlashSpeed * dt;
  sPage.pulse = std::fmod(sPage.pulse + 6.2831855f * dt / 0.8f, 6.2831855f);
  sPage.titleTimer = std::fmod(sPage.titleTimer + dt, 1.f);
  sPage.age += dt;
  if (screen) {
    DrawSettingsScreen(dl, dt);
    return true;
  }
  if (bagLook) {
    bag::Draw(dl, dt);
    return true;
  }
  if (sPageFromTitle) {
    DrawTitleEntry(dl, sTitleShown, true);
  }
  DrawEntry(dl, sShown, true);
  const Capture& cap = sShown;
  if (!cap.any) return true;
  const Screen sc = ScreenNow();
  const int shownRows = std::min(n, kVisibleRows);
  sPage.first = std::clamp(sPage.first, std::max(0, sPage.cursor - shownRows + 1), sPage.cursor);
  sPage.first = std::clamp(sPage.first, 0, n - shownRows);
  const float colRight = 404.f, rowW = 340.f, colLeft = colRight - rowW;
  const float top = 81.f - kRow;
  const float panelTop = top - 10.f, panelBottom = top + kRow * (shownRows + 1) + 14.f;
  dl->AddRectFilled(sc.At(colLeft - 34.f, panelTop), sc.At(colRight + 6.f, panelBottom), IM_COL32(0, 0, 0, 150),
                    10.f * sc.s);
  const uint8_t titleCol[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  DrawText(dl, sc, colLeft + 4.f, top + 4.f, EntryName(), titleCol);
  const ImU32 arrowCol = IM_COL32(0xF0, 0xF0, 0xF0, 0xE0);
  const float ax = colRight - 30.f;
  if (sPage.first > 0) {
    dl->AddTriangleFilled(sc.At(ax - 9.f, top + 24.f), sc.At(ax + 9.f, top + 24.f), sc.At(ax, top + 12.f), arrowCol);
  }
  if (sPage.first + shownRows < n) {
    const float by = top + kRow * (shownRows + 1) + 1.f;
    dl->AddTriangleFilled(sc.At(ax - 9.f, by), sc.At(ax + 9.f, by), sc.At(ax, by + 11.f), arrowCol);
  }
  for (int i = sPage.first; i < sPage.first + shownRows; i++) {
    const Row& r = *sPage.rows[i];
    const float y = top + kRow * (i - sPage.first + 1);
    DrawSliced(dl, sc, cap.button, colLeft, y, rowW, 64.f, 40.f);
    const bool sel = i == sPage.cursor;
    if (sel) {
      uint8_t col[4];
      BarColour(cap.bar.sp.color, col);
      col[3] = static_cast<uint8_t>(200.f + 55.f * (1.f + std::sin(sPage.pulse)) / 2.f);
      DrawSliced(dl, sc, cap.bar, colLeft + 34.f, y + (cap.bar.sp.y - cap.button.sp.y), rowW - 44.f, 24.f, 24.f, col);
      Shot flash = cap.flash;
      flash.offX = 0, flash.offY = 0, flash.sp.y = static_cast<s16>(y + (cap.flash.sp.y - cap.button.sp.y));
      flash.sp.rot = sPage.flashRot;
      flash.valid = true;
      DrawSprite(dl, sc, flash, 0.f, nullptr, 0.f, colLeft + 5.f);
    }
    const uint8_t col[4] = {0xF0, 0xF0, 0xF0, static_cast<uint8_t>(sel ? 0xFF : 0x80)};
    const float ty = y + (cap.text.sp.y - cap.button.sp.y) + ((cap.text.sp.h - (sFontW + 1)) / 2 - 2);
    const std::string v = ValueText(r);
    const float textLeft = colLeft + 60.f, textRight = colLeft + rowW - 26.f, gap = 14.f;
    const char* rowLabel = r.label();
    const float labelW = static_cast<float>(TextWidth(rowLabel));
    const float valueW = v.empty() ? 0.f : static_cast<float>(TextWidth(("< " + v + " >").c_str()));
    const float need = labelW + (v.empty() ? 0.f : gap + valueW);
    const float squeeze = need > textRight - textLeft ? (textRight - textLeft) / need : 1.f;
    DrawText(dl, sc, textLeft, ty, rowLabel, col, squeeze);
    if (!v.empty()) {
      const std::string shown = sel ? "< " + v + " >" : v;
      DrawText(dl, sc, textRight - TextWidth(shown.c_str()) * squeeze, ty, shown.c_str(), col, squeeze);
    }
    if (sel && cap.hand.seen) {
      Shot hand = cap.hand;
      hand.offX = 0, hand.offY = 0, hand.sp.y = static_cast<s16>(y + (cap.hand.sp.y - cap.button.sp.y));
      hand.valid = true;
      DrawSprite(dl, sc, hand, 0.f, nullptr, 0.f, colLeft + 12.f);
    }
  }
  return true;
}

extern const PortMenuPage kPage;
#include "settings_real.inc"

const PortMenuPage kPage{"settings", PageOpen, PageFrame, PageClose, nullptr};

namespace ls {
void CoverNewGame(const std::string& label, const char* why);
void CoverContinue(const char* why);
void CoverBattle(const std::vector<std::string>& chips, bool rematch);
void CoverRoomResume();
}

namespace ng {

constexpr int kShadowPcts[] = {10, 25, 50, 75, 100};

enum class Kind { Original, RuleSet, Pokemon, Looks, Engine, Timer, Setting, Mod, Randomizer, RandomizerSwitch, RandomizerCode, RandomizerPaste, MoreShadows, Challenges, ShinyOdds, ShinyShadow, ShinyGift, ShinySpot, Starter, StarterTwo, ExpShare, ShadowLines, PcBoxes, ModChoice, Start };
struct SRow {
  Kind kind;
  const Row* setting = nullptr;
  int mod = -1;
  int sw = -1;
};

struct State {
  xd::pt::Defaults defaults;
  engine::playthrough::Engine engine = engine::playthrough::Engine::Faithful;
  std::vector<SRow> rows;
  std::vector<std::pair<size_t, std::string>> before;
  bool settingsChanged = false;
  int cursor = 0, first = 0;
  std::vector<float> rowAlpha;
  float titleTimer = 0.f, age = 0.f;
  std::chrono::steady_clock::time_point last{};
  bool original = false;
  bool back = false;
  engine::playthrough::Engine engineBefore = engine::playthrough::Engine::Faithful;
  es::Preset presetBefore = es::Preset::Original;
  std::vector<std::pair<size_t, std::string>> savedBefore;
  int rStyle = 0;
  std::string rCode;
  std::string rMessage;
  int moreShadows = 0;
  int moreShadowsPct = 0;
  uint64_t moreShadowsSeed = 0;
  std::string moreShadowsNote;
  int shinyOdds = 0;
  int starterChoose = 0, starterTwo = 0;
  int shadowLines = 0;
  int expShare = 0;
  int pcBoxes = 8;
  int shinyUnlock = 0;
  std::vector<bool> rules;
  int timer[4] = {0, 0, 0, 0};
  std::string gen57Why;
  std::string gen4Why;
  engine::rulesets::Choice choice;
  int view = 0;
} s;

std::string RuleBlockedWhy(const char* id) {
  if (const char* xg = xd::xg::OffForRule(id)) return Tr(xg);
  if (!s.gen4Why.empty() && std::string(id).rfind("gen4_", 0) == 0) return s.gen4Why;
  if (!s.gen57Why.empty() && std::strcmp(id, "gen57_pokemon") == 0) return s.gen57Why;
  return {};
}

int RuleIndex(const char* id) {
  const auto& rules = xd::challenges::Rules();
  for (int i = 0; i < static_cast<int>(rules.size()); i++) {
    if (std::strcmp(rules[i].id, id) == 0) return i;
  }
  return -1;
}

const xd::challenges::Rule* NeededOff(int rule) {
  const char* need = xd::challenges::Requires(xd::challenges::Rules()[rule].id);
  if (need == nullptr) return nullptr;
  const int at = RuleIndex(need);
  return at >= 0 && !s.rules[at] ? &xd::challenges::Rules()[at] : nullptr;
}

void SetRule(int rule, bool on) {
  s.rules[rule] = on;
  if (on && xd::xg::On() && std::strcmp(xd::challenges::Rules()[rule].id, "level_cap") == 0) {
    const int solo = RuleIndex("level_cap_solo");
    if (solo >= 0) s.rules[solo] = true;
  }
  if (on) return;
  for (int i = 0; i < static_cast<int>(s.rules.size()); i++) {
    const char* need = xd::challenges::Requires(xd::challenges::Rules()[i].id);
    if (need != nullptr && std::strcmp(need, xd::challenges::Rules()[rule].id) == 0) s.rules[i] = false;
  }
}

#include "rulesets_pages.inc"

namespace lk {
engine::rulesets::Looks sBefore;
void Open(void*) {
  s = State{};
  s.choice = xd::pt::CurrentChoice();
  sBefore = s.choice.looks;
  s.view = rp::kLooks;
  rp::vCur = 0;
  rp::sInGame = true;
  rp::sPinNote.clear();
  s.age = 0.f;
}
void Close(void*) {
  rp::sInGame = false;
  const engine::rulesets::Looks now = s.choice.looks;
  if (now.sources == sBefore.sources && now.overrides == sBefore.overrides) return;
  std::string error;
  if (!xd::pt::ChangeLooks(now.sources, now.overrides, error)) {
    PortXD_ShowNote(Fmt(Tr("The looks could not be changed: %s"), error.c_str()), 5.f);
    return;
  }
  if (xd::pt::LooksNeedRestart()) PortXD_ShowNote(Tr("Looks kept. The pictures change the next time the game starts (a soft reset or CONTINUE)."), 6.f);
}
bool Frame(void*, const PortMenuInput* in) {
  kit::DescInput(in, true);
  const int ev = rp::FrameView(in);
  if (ev != 0) PlayMenuSound(PageSoundMenu(), ev);
  if (s.view == rp::kMain) return false;
  rp::DrawView(port_imgui::Foreground());
  return true;
}
}
const PortMenuPage kLooksPage{"playthrough looks", lk::Open, lk::Frame, lk::Close, nullptr};

const char* RandomizerStyleName(int style) {
  switch (style) {
  case 1: return Tr("Light");
  case 2: return Tr("Classic");
  case 3: return Tr("Chaos");
  case 4: return Tr("Custom");
  default: return Tr("Off");
  }
}

struct SwitchText {
  const char* id;
  const char* (*label)();
  const char* (*info)();
};
const SwitchText kSwitchTexts[] = {
    {"wild", [] { return Tr("Poke Spot Pokemon"); },
     [] { return Tr("Other wild Pokemon at the three Poke Spots: the ones you find there are not the ones the game had. "
                    "The two visitors, Munchlax and Bonsly, never change."); }},
    {"wild.similar", [] { return Tr("Similar strength"); },
     [] { return Tr("Poke Spots. On: a weak Pokemon is replaced by another weak one and a strong one by a strong one "
                    "(Sandshrew will not turn into Dragonite). Off: anything can replace anything."); }},
    {"trainers", [] { return Tr("Trainers' Pokemon"); },
     [] { return Tr("Other Pokemon in the story trainers' teams. Every team keeps its size. The Shadow Pokemon in a team "
                    "are not touched here (the Shadow Pokemon row does those). Levels, held items and natures have rows of their own."); }},
    {"trainers.similar", [] { return Tr("Similar strength"); },
     [] { return Tr("Trainers. On: each Pokemon is replaced by one about as strong, so early trainers stay easy and late ones "
                    "stay hard. Off: anything can show up anywhere."); }},
    {"trainers.moves", [] { return Tr("Moves"); },
     [] { return Tr("Which moves a trainer's new Pokemon knows. Kept: the moves the old Pokemon had. By level: the moves the new "
                    "Pokemon would normally know at that level."); }},
    {"trainers.no_dupes", [] { return Tr("No repeats"); },
     [] { return Tr("Trainers. On: a team never gets the same Pokemon twice. Off: two of the same can happen."); }},
    {"shadow", [] { return Tr("Shadow Pokemon"); },
     [] { return Tr("Other species are the Shadow Pokemon you snag: each species is a Shadow only once, and the P*DA's "
                    "list follows. Where and when you meet them stays. A Shadow Pokemon that is purified knows the moves its new species learns."); }},
    {"shadow.similar", [] { return Tr("Similar strength"); },
     [] { return Tr("Shadow Pokemon. On: each one is replaced by a Pokemon about as strong. Off: anything can be a Shadow Pokemon."); }},
    {"shadow.keep_lugia", [] { return Tr("Keep Shadow Lugia"); },
     [] { return Tr("On: Shadow Lugia stays Lugia, because the story and its scenes show Lugia. Recommended. Off: Lugia can be "
                    "any Pokemon, and the scenes still show Lugia."); }},
    {"shadow.one_per_line", [] { return Tr("One per evolution line"); },
     [] { return Tr("Shadow Pokemon. One per line: no two Shadow Pokemon come from the same evolution line (not Bulbasaur and Ivysaur); "
                    "a line that splits, like Eevee's, counts each branch. Every species once: only no species twice."); }},
    {"items.ground", [] { return Tr("Items on the ground"); },
     [] { return Tr("The item boxes lying on the maps. Important items (the story's, Battle CDs) never move. "
                    "Shuffle keeps the same items, so nothing is lost or doubled."); }},
    {"items.named", [] { return Tr("Named items only"); },
     [] { return Tr("Only for \"Random\" ground items. On: only items that have a name (no \"????\" items). Off: every item number, "
                    "as codes from before version 0.7.2 did. Leave it On unless you are playing an old code."); }},
    {"abilities", [] { return Tr("Abilities"); },
     [] { return Tr("Pokemon get other abilities, so a Pokemon may surprise you in battle. Wonder Guard, Forecast and the abilities "
                    "that change a Pokemon's form are never handed out."); }},
    {"abilities.all", [] { return Tr("Abilities of every generation"); },
     [] { return Tr("Every Pokemon: the Gen 4-7 Pokemon get other abilities too, and the abilities they carry (Technician, Moxie, "
                    "Prankster...) can go to any Pokemon, but only those the game has an effect for. Pokemon whose ability changes "
                    "their form (Wishiwashi, Aegislash, Arceus...) keep theirs. Newer abilities are only handed out when their rules are on: Gen 4 abilities with the Gen 4 rules, Gen 5-7 abilities with a Gen 5-7 rule set; without them only abilities of the original game. "
                    "Disc Pokemon only: as codes made before version 0.8.0."); }},
    {"abilities.rules", [] { return Tr("Newer abilities"); },
     [] { return Tr("With \"Abilities of every generation\". Gen 4 abilities are handed out only when the Gen 4 rules are on, and Gen 5-7 abilities "
                    "only when a Gen 5-7 rule set is on (they would do nothing otherwise). Starting the game sets this from your rules."); }},
    {"abilities.family", [] { return Tr("Same in a family"); },
     [] { return Tr("Abilities. On: a Pokemon keeps its ability when it evolves. Off: each stage gets its own."); }},
    {"tm_compat", [] { return Tr("TM learners"); },
     [] { return Tr("Which Pokemon can learn each TM. Each TM stays about as common as on the disc. Off: as the game."); }},
    {"legendaries", [] { return Tr("Legendaries"); },
     [] { return Tr("Whether the switches above may hand out legendary Pokemon (Mewtwo, Articuno, Entei...)."); }},
    {"tm_moves", [] { return Tr("TM moves"); },
     [] { return Tr("Each TM teaches another move, all different (never a Shadow move). The bag and the shops "
                    "show the new move and its description. The TM names (TM01...) stay."); }},
    {"trainer_levels", [] { return Tr("Trainers' levels"); },
     [] { return Tr("How strong the story trainers' Pokemon are. Shadow Pokemon keep their levels."); }},
    {"trainer_items", [] { return Tr("Trainers' held items"); },
     [] { return Tr("What the story trainers' Pokemon hold. Shadow Pokemon keep theirs."); }},
    {"trainer_natures", [] { return Tr("Trainers' natures"); },
     [] { return Tr("The nature of the story trainers' Pokemon (it nudges their stats). Shadow Pokemon get theirs from "
                    "the game, as always."); }},
    {"shops", [] { return Tr("Poke Mart stock"); },
     [] { return Tr("What the Poke Marts sell. Poke Balls and Poke Snacks always stay where they are."); }},
    {"tutor_moves", [] { return Tr("Tutor moves"); },
     [] { return Tr("The moves the move tutor teaches. All different, and none that a TM teaches. Each is learned by the "
                    "Pokemon that could learn the move it replaces."); }},
    {"wild.scope", [] { return Tr("Scope"); },
     [] { return Tr("Poke Spots. Whether a Pokemon is swapped the same way in every spot."); }},
    {"wild.types", [] { return Tr("Type theme"); },
     [] { return Tr("Poke Spots. Similar types: the new Pokemon shares a type with the one it replaces, so a spot keeps "
                    "its theme (a Rock Pokemon turns into something Rock or Ground, for instance). Off: any type."); }},
    {"wild_levels", [] { return Tr("Poke Spot levels"); },
     [] { return Tr("How high the Poke Spot Pokemon are in level (never above level 100)."); }},
    {"starter", [] { return Tr("Starter Pokemon"); },
     [] { return Tr("You start with another Pokemon instead of Eevee, at level 10. The film scenes and the Eevee evolution "
                    "offer still say Eevee."); }},
    {"starter.choice", [] { return Tr("Starter choice"); },
     [] { return Tr("How your starter is picked (only if \"Starter Pokemon\" is on)."); }},
    {"starter.similar", [] { return Tr("Similar to Eevee"); },
     [] { return Tr("On: the starter's base stats add up to about Eevee's, and it is never a legendary. Off: any Pokemon the "
                    "Legendaries row allows. Not used for \"Eevee family\"."); }},
    {"starter.moves", [] { return Tr("Starter's moves"); },
     [] { return Tr("Which four moves the starter begins with."); }},
    {"gen4", [] { return Tr("Include Gen 4 Pokemon"); },
     [] { return Tr("Adds the 107 Gen 4 Pokemon (Turtwig, Lucario, Garchomp...) to everything above, so they can show up "
                    "as Poke Spot Pokemon, in trainers' teams and as Shadow Pokemon. Needs the Gen 4 pack (launcher, Extra assets page)."); }},
    {"gen57", [] { return Tr("Include Gen 5-7 Pokemon"); },
     [] { return Tr("Also adds the 314 Gen 5-7 Pokemon. Needs the Gen 4 Pokemon switch on and the Gen 5-7 pack "
                    "(launcher, Extra assets page)."); }},
    {"battles_mt", [] { return Tr("Mt. Battle teams"); },
     [] { return Tr("Other Pokemon in the teams of Mt. Battle's 100 trainers. Levels stay as the game has them, and a team never has the "
                    "same Pokemon or the same held item twice. Example: a trainer's Zubat may turn into a Poliwag. "
                    "The prizes stay."); }},
    {"battles_colosseum", [] { return Tr("Orre Colosseum teams"); },
     [] { return Tr("Other Pokemon in the teams of the Orre Colosseum's trainers. Levels stay (all level 20 or 40, as the game has them), "
                    "and a team never has the same Pokemon or the same held item twice. Example: a level 20 Pidgey may turn into a "
                    "level 20 Poliwag."); }},
    {"battle_similar", [] { return Tr("Battles: strength"); },
     [] { return Tr("Mt. Battle and the Orre Colosseum: each Pokemon is replaced by one about as "
                    "strong. Off: any Pokemon the Legendaries row allows."); }},
    {"battle_moves", [] { return Tr("Battles: moves"); },
     [] { return Tr("For those battles' new Pokemon. By level: the last four moves it learns up to its level. Kept: the moves the game "
                    "gave that slot. The Trainers' levels, held items and natures rows below "
                    "count here too (Mt. Battle levels never go past their area's top level)."); }},
    {"gens_1", [] { return Tr("Generation 1 Pokemon"); },
     [] { return Tr("Bulbasaur to Mew (151). Left out: none of them is handed out anywhere the randomizer picks Pokemon (Poke Spots, "
                    "trainers, Shadow Pokemon, the starter, the other battles). At least one generation stays used. Example: with "
                    "Generation 1 left out, no Eevee or Pikachu appears."); }},
    {"gens_2", [] { return Tr("Generation 2 Pokemon"); },
     [] { return Tr("Chikorita to Celebi (100). Left out: none of them is handed out anywhere the randomizer picks Pokemon. At least "
                    "one generation stays used. Example: with Generation 2 left out, no Togepi or Lugia appears."); }},
    {"gens_3", [] { return Tr("Generation 3 Pokemon"); },
     [] { return Tr("Treecko to Deoxys (135). Left out: none of them is handed out anywhere the randomizer picks Pokemon. At least "
                    "one generation stays used. Example: with Generation 3 left out, no Gardevoir or Rayquaza appears."); }},
    {"gens_4", [] { return Tr("Generation 4 Pokemon"); },
     [] { return Tr("Turtwig to Arceus (107; needs \"Include Gen 4 Pokemon\"). Left out: none of them is handed out. Example: with "
                    "Generation 4 left out, no Lucario or Garchomp appears."); }},
    {"gens_5", [] { return Tr("Generation 5 Pokemon"); },
     [] { return Tr("Victini to Genesect (156; needs \"Include Gen 5-7 Pokemon\"). Left out: none of them is handed out."); }},
    {"gens_6", [] { return Tr("Generation 6 Pokemon"); },
     [] { return Tr("Chespin to Volcanion (72; needs \"Include Gen 5-7 Pokemon\"). Left out: none of them is handed out."); }},
    {"gens_7", [] { return Tr("Generation 7 Pokemon"); },
     [] { return Tr("Rowlet to Zeraora (86; needs \"Include Gen 5-7 Pokemon\"). Left out: none of them is handed out."); }},
};

uint32_t NextShownChoice(const std::string& id, uint32_t v, uint32_t n, bool back) {
  static const uint32_t kLevels[] = {0, 1, 2, 3, 4, 6, 7, 5};
  if (id == "trainer_levels" && n == 8) {
    uint32_t at = 0;
    while (at < 8 && kLevels[at] != v) at++;
    if (at == 8) at = 0;
    return kLevels[(at + (back ? 7 : 1)) % 8];
  }
  return (v + (back ? n - 1 : 1)) % n;
}

std::string ChoiceNote(const std::string& id, uint32_t v) {
  if (id == "trainers.moves") {
    return v == 0 ? Tr("Kept: the new Pokemon uses the old one's moves, so a trainer's Eevee that replaced a Cacnea may know "
                       "Poison Sting. Odd moves are normal with this choice, not a bug.")
                  : Tr("By level: a trainer's Pokemon knows what its own species learns by that level, like a wild one.");
  }
  if (id == "items.ground") {
    return v == 0 ? Tr("Off: every item box holds what the game put there.")
         : v == 1 ? Tr("Random: each box holds any item, so you may find many of one kind and none of another.")
                  : Tr("Shuffle: the boxes swap their items with each other: the same items exist, just in other places.");
  }
  if (id == "legendaries") {
    return v == 0 ? Tr("Never: no legendary Pokemon is handed out. The ones the game had stay where they were.")
         : v == 1 ? Tr("As on the disc: only a place that had a legendary may get another one (a Shadow legendary turns into "
                       "another legendary); nobody else gets any.")
                  : Tr("Any: legendaries can show up as Poke Spot Pokemon, in trainers' teams and as Shadow Pokemon.");
  }
  if (id == "tm_moves") {
    return v == 0 ? Tr("Off: the TMs teach what they always did.")
         : v == 1 ? Tr("Random: every TM teaches a random move, one-hit-KO moves too (Fissure, Sheer Cold...).")
                  : Tr("Random, no one-hit-KO: random moves, but never Fissure, Guillotine, Horn Drill or Sheer Cold.");
  }
  if (id == "tutor_moves") {
    return v == 0 ? Tr("Off: the tutor teaches what it always did.")
         : v == 1 ? Tr("Random: the tutor's moves are random, one-hit-KO moves too.")
                  : Tr("Random, no one-hit-KO: random moves, but never Fissure, Guillotine, Horn Drill or Sheer Cold.");
  }
  if (id == "trainer_levels") {
    const char* const text[] = {
        Tr("Kept: each Pokemon keeps the level the game gave it."),
        Tr("+10%: every level is about a tenth higher (a level 40 Pokemon is level 44)."),
        Tr("+20%: every level is about a fifth higher."),
        Tr("+30%: every level is about a third higher."),
        Tr("+50%: every level is half as high again. Trainers get hard."),
        Tr("To strength: a new Pokemon that is stronger than the old one gets a lower level, a weaker one a higher level, so "
           "the fight stays about as hard."),
        Tr("+75%: every level is three quarters higher (level 40 becomes 70). Very hard."),
        Tr("+100%: every level is doubled (level 40 becomes 80, capped at 100). For experts: early trainers far above your "
           "team. With Level cap it may not be beatable.")};
    return v < 8 ? text[v] : std::string();
  }
  if (id == "trainer_items") {
    return v == 0 ? Tr("Kept: each Pokemon holds what the game gave it.")
         : v == 1 ? Tr("Random: each Pokemon holds one of the items trainers' Pokemon hold in the game.")
                  : Tr("None: nobody holds anything.");
  }
  if (id == "trainer_natures") {
    return v == 0 ? Tr("Kept: natures stay as the game made them.")
                  : Tr("Random: each Pokemon gets any of the 25 natures.");
  }
  if (id == "shops") {
    return v == 0 ? Tr("Off: every Poke Mart sells what it always did.")
         : v == 1 ? Tr("Shuffled: the Marts' own goods turn up in other Marts.")
         : v == 2 ? Tr("Everyday goods: medicine, status cures, repels, battle items and berries.")
                  : Tr("Anything: also held items, TMs, vitamins, stones and valuables.");
  }
  if (id == "wild.scope") {
    return v == 0 ? Tr("Each spot its own: every spot rolls its own Pokemon (Sandshrew may become Larvitar at one spot and Ralts at "
                       "another).")
                  : Tr("Same swap everywhere: one swap list for the whole game (if Sandshrew becomes Larvitar, it's Larvitar at every "
                       "spot).");
  }
  if (id == "wild.types") {
    return v == 0 ? Tr("Off: the new Pokemon can be of any type.")
                  : Tr("Similar types: the new Pokemon shares a type with the old one.");
  }
  if (id == "wild_levels") {
    const char* const text[] = {
        Tr("Kept: the levels the game gave them."),
        Tr("+10%: about a tenth higher."),
        Tr("+20%: about a fifth higher."),
        Tr("+30%: about a third higher."),
        Tr("+50%: half as high again.")};
    return v < 5 ? text[v] : std::string();
  }
  if (id == "starter.choice") {
    return v == 0 ? Tr("Random: one Pokemon is picked for you.")
         : v == 1 ? Tr("Pick 1 of 3: you choose from three Pokemon when the game would give you Eevee.")
                  : Tr("Eevee family: Eevee or one of its evolutions (Vaporeon, Jolteon, Espeon...).");
  }
  if (id == "starter.moves") {
    return v == 0 ? Tr("By level: the last four moves your starter learns up to level 10.")
                  : Tr("Kept: Eevee's four moves (Tackle, Tail Whip, Bite, Sand-Attack), whoever your starter is.");
  }
  if (id == "tm_compat") {
    return v == 0 ? std::string() : Tr("Random: a Pokemon that could learn a TM may now be unable to, and the other way round.");
  }
  return {};
}
const SwitchText* SwitchTextOf(const std::string& id) {
  for (const SwitchText& t : kSwitchTexts) {
    if (id == t.id) return &t;
  }
  return nullptr;
}
int SwitchParent(int sw) {
  const auto& schema = xd::randomizer::GetSchema();
  const std::string& id = schema.switches[sw].id;
  const size_t dot = id.find('.');
  return dot == std::string::npos ? -1 : schema.Find(id.substr(0, dot));
}
std::string ChoiceShown(std::string name) {
  if (name == "natural (by level)") return Tr("By level");
  if (name == "only where the disc had one") return Tr("As on the disc");
  if (name == "matched to the new Pokemon's strength") return Tr("To strength");
  if (name == "disc Pokemon only") return Tr("Disc Pokemon only");
  if (name == "every Pokemon") return Tr("Every Pokemon");
  if (name == "original rules only") return Tr("Original rules only");
  if (name == "+ Gen 4 abilities") return Tr("+ Gen 4 abilities");
  if (name == "+ Gen 4-7 abilities") return Tr("+ Gen 4-7 abilities");
  if (name == "used") return Tr("Used");
  if (name == "left out") return Tr("Left out");
  if (name == "off") return Tr("Off");
  if (name == "on") return Tr("On");
  if (name == "kept") return Tr("Kept");
  if (name == "random") return Tr("Random");
  if (name == "none") return Tr("None");
  if (name == "shuffle") return Tr("Shuffle");
  if (name == "shuffled") return Tr("Shuffled");
  if (name == "everyday goods") return Tr("Everyday goods");
  if (name == "anything") return Tr("Anything");
  if (name == "never") return Tr("Never");
  if (name == "any") return Tr("Any");
  if (name == "similar types") return Tr("Similar types");
  if (name == "each spot its own") return Tr("Each spot its own");
  if (name == "same swap everywhere") return Tr("Same swap everywhere");
  if (name == "random, no one-hit-KO moves") return Tr("Random, no one-hit-KO moves");
  if (name == "pick 1 of 3") return Tr("Pick 1 of 3");
  if (name == "Eevee family only") return Tr("Eevee family");
  if (!name.empty()) name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
  return name;
}

uint64_t NewSeed() {
  std::random_device rd;
  return (static_cast<uint64_t>(rd()) << 32) ^ rd() ^
         static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
}

int StyleIndexOf(const engine::randomizer::Settings& rs) {
  switch (xd::randomizer::StyleOf(rs)) {
  case xd::randomizer::Style::Light: return 1;
  case xd::randomizer::Style::Classic: return 2;
  case xd::randomizer::Style::Chaos: return 3;
  default: return 4;
  }
}

engine::randomizer::Settings CodeSettings(const std::string& code) {
  engine::randomizer::Settings rs;
  xd::randomizer::ApplyStyle(rs, xd::randomizer::Style::Classic);
  bool seedOnly = false;
  std::string error;
  engine::randomizer::DecodeCode(xd::randomizer::GetSchema(), code, rs, seedOnly, error);
  return rs;
}

void SetRandomizerStyle(int style) {
  s.rStyle = style;
  if (style >= 1 && style <= 3) {
    const xd::randomizer::Style st[] = {xd::randomizer::Style::Light, xd::randomizer::Style::Classic, xd::randomizer::Style::Chaos};
    s.rCode = xd::randomizer::CodeFor(st[style - 1], s.rCode.empty() ? NewSeed() : CodeSettings(s.rCode).seed);
  } else if (style == 4 && s.rCode.empty()) {
    s.rCode = xd::randomizer::CodeFor(xd::randomizer::Style::Classic, NewSeed());
  } else if (style == 4) {
    const auto& schema = xd::randomizer::GetSchema();
    engine::randomizer::Settings rs = CodeSettings(s.rCode);
    if (rs.Get(schema, "trainers") == 0 && rs.Get(schema, "trainers.moves") == 0) {
      rs.Set(schema, "trainers.moves", 1);
      s.rCode = engine::randomizer::EncodeCode(schema, rs);
    }
  }
}

void SetRandomizerSwitch(int sw, uint32_t value) {
  const auto& schema = xd::randomizer::GetSchema();
  engine::randomizer::Settings rs = CodeSettings(s.rCode);
  rs.Set(schema, schema.switches[sw].id, value);
  {
    const std::string& id = schema.switches[sw].id;
    if (id == "gen4" || id == "gen57" || id == "abilities") {
      if (id == "gen4" && value == 0) rs.Set(schema, "abilities.all", 0);
      else if (value != 0 && rs.Get(schema, "abilities") != 0 && rs.Get(schema, "gen4") != 0) rs.Set(schema, "abilities.all", 1);
    }
  }
  if (schema.switches[sw].id.rfind("gens_", 0) == 0 && value != 0) {
    bool anyUsed = false;
    for (int g = 1; g <= 7; g++) {
      const bool exists = g <= 3 || (g == 4 && rs.Get(schema, "gen4") != 0) || (g >= 5 && rs.Get(schema, "gen57") != 0);
      if (exists && rs.Get(schema, "gens_" + std::to_string(g)) == 0) anyUsed = true;
    }
    if (!anyUsed) {
      s.rMessage = Tr("At least one generation has to stay used.");
      return;
    }
  }
  s.rCode = engine::randomizer::EncodeCode(schema, rs);
  s.rMessage.clear();
}

void NewRandomizerSeed() {
  engine::randomizer::Settings rs = CodeSettings(s.rCode);
  rs.seed = NewSeed();
  s.rCode = engine::randomizer::EncodeCode(xd::randomizer::GetSchema(), rs);
  s.rMessage.clear();
}

void PasteRandomizerCode() {
  char* clip = SDL_GetClipboardText();
  std::string text = clip != nullptr ? clip : "";
  SDL_free(clip);
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.pop_back();
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) text.erase(text.begin());
  std::string code, error;
  if (text.empty()) {
    s.rMessage = Tr("Nothing to paste: copy a code first (Ctrl+C in a message or a web page).");
  } else if (text.size() > 80 || !xd::randomizer::NormalizeCode(text, code, error)) {
    s.rMessage = Fmt(Tr("That is not a randomizer code (%s)."), (error.empty() ? std::string(Tr("too long")) : error).c_str());
  } else {
    s.rCode = code;
    s.rStyle = StyleIndexOf(CodeSettings(code));
    s.rMessage = Fmt(Tr("Code taken: %s."), code.c_str());
  }
}

const Row* SettingRow(const char* id) {
  for (const Row& r : kRows) {
    if (r.id != nullptr && std::strcmp(r.id, id) == 0) return RowShown(r) || true ? &r : nullptr;
  }
  return nullptr;
}

std::string StarterBlockedWhy() {
  if (s.rStyle == 0 || xd::xg::Off(xd::xg::Feature::Randomizer) != nullptr) return {};
  const auto& schema = xd::randomizer::GetSchema();
  return CodeSettings(s.rCode).Get(schema, "starter") != 0 ? std::string(Tr("The randomizer is giving the starter.")) : std::string();
}

void BuildRows() {
  s.rows.clear();
  s.rows.push_back({Kind::Original});
  s.rows.push_back({Kind::RuleSet});
  s.rows.push_back({Kind::Pokemon});
  s.rows.push_back({Kind::Looks});
  s.rows.push_back({Kind::Engine});
  for (int w : {0, 3, 1, 2}) s.rows.push_back({Kind::Timer, nullptr, -1, w});
  if (s.engine == engine::playthrough::Engine::Enhanced) {
    for (const char* id : {"gameplay.text_speed", "gameplay.fast_forward", "gameplay.fast_battle_animations",
                            "gameplay.physical_special_split"}) {
      const es::Registry& reg = es::Global();
      const size_t i = reg.Find(id);
      if (i != es::kNoSetting && reg.Get(i).implemented) {
        if (const Row* r = SettingRow(id)) s.rows.push_back({Kind::Setting, r});
      }
    }
  }
  if (s.engine == engine::playthrough::Engine::Enhanced) {
    s.rows.push_back({Kind::ShinyOdds});
    s.rows.push_back({Kind::ShinyShadow});
    s.rows.push_back({Kind::ShinyGift});
    s.rows.push_back({Kind::ShinySpot});
  }
  for (int m = 0; m < static_cast<int>(s.defaults.mods.size()); m++) {
    s.rows.push_back({Kind::Mod, nullptr, m});
    if (!s.defaults.mods[m].on) continue;
    for (int c = 0; c < static_cast<int>(s.defaults.mods[m].choices.size()); c++) s.rows.push_back({Kind::ModChoice, nullptr, m, c});
  }
  s.rows.push_back({Kind::Randomizer});
  if (s.rStyle != 0) {
    const auto& schema = xd::randomizer::GetSchema();
    const engine::randomizer::Settings rs = CodeSettings(s.rCode);
    for (int i = 0; i < static_cast<int>(schema.switches.size()); i++) {
      const int parent = SwitchParent(i);
      if (parent >= 0 && rs.Get(schema, schema.switches[parent].id) == 0) continue;
      if (schema.switches[i].id == "gen4" && xd::xg::Off(xd::xg::Feature::Gen4Pokemon) != nullptr) continue;
      if (schema.switches[i].id == "starter.similar" && rs.Get(schema, "starter.choice") == 2) continue;
      const std::string& swId = schema.switches[i].id;
      if (swId == "gens_4" && rs.Get(schema, "gen4") == 0) continue;
      if (swId == "abilities.all" && rs.Get(schema, "gen4") == 0) continue;
      if (swId == "abilities.rules") continue;
      if (swId == "learnsets" || swId == "learnsets.gen4") continue;
      if (swId == "move_kinds_xg") continue;
      if (swId == "shadow.moves_cover") continue;
      if (swId == "trainer_levels.shadows") continue;
      if (swId == "moves.gen7") continue;
      if (swId == "shadow.lugia_dex_order") continue;
      if ((swId == "gens_5" || swId == "gens_6" || swId == "gens_7") && rs.Get(schema, "gen57") == 0) continue;
      if ((swId == "battle_similar" || swId == "battle_moves") && rs.Get(schema, "battles_mt") + rs.Get(schema, "battles_colosseum") == 0) {
        continue;
      }
      s.rows.push_back({Kind::RandomizerSwitch, nullptr, -1, i});
    }
  }
  if (s.rStyle != 0) {
    s.rows.push_back({Kind::RandomizerCode});
    s.rows.push_back({Kind::RandomizerPaste});
  }
  if (xd::xg::Off(xd::xg::Feature::Randomizer) == nullptr) s.rows.push_back({Kind::MoreShadows});
  s.rows.push_back({Kind::Starter});
  if (s.starterChoose != 0) s.rows.push_back({Kind::StarterTwo});
  if (s.engine == engine::playthrough::Engine::Enhanced && xd::xg::Off(xd::xg::Feature::Randomizer) == nullptr) s.rows.push_back({Kind::ShadowLines});
  if (s.engine == engine::playthrough::Engine::Enhanced) s.rows.push_back({Kind::PcBoxes});
  if (xd::xg::On()) {
    if (const int fix = RuleIndex(xd::xg::kMoveFixesRule); fix >= 0) s.rows.push_back({Kind::Challenges, nullptr, -1, fix});
  }
  for (int i = 0; i < static_cast<int>(xd::challenges::Rules().size()); i++) {
    if (xd::rulesets::IsOwnedId(xd::challenges::Rules()[i].id)) continue;
    if (!xd::xg::On() && std::strcmp(xd::challenges::Rules()[i].id, "level_cap_solo") == 0) continue;
    if (std::strcmp(xd::challenges::Rules()[i].id, "level_cap_spots") == 0) {
      const int cap = RuleIndex("level_cap");
      if (cap < 0 || !s.rules[cap]) continue;
    }
    if (std::strcmp(xd::challenges::Rules()[i].id, xd::xg::kMoveFixesRule) == 0) continue;
    s.rows.push_back({Kind::Challenges, nullptr, -1, i});
  }
  s.rows.push_back({Kind::Start});
  s.cursor = std::clamp(s.cursor, 0, static_cast<int>(s.rows.size()) - 1);
}

engine::playthrough::Setup Chosen() {
  std::vector<std::string> rules;
  for (size_t i = 0; i < s.rules.size(); i++) {
    if (s.rules[i]) rules.push_back(xd::challenges::Rules()[i].id);
  }
  const std::vector<std::string> options = s.engine == engine::playthrough::Engine::Enhanced
                                               ? xd::shiny::OptionsOf(s.shinyOdds, s.shinyUnlock)
                                               : std::vector<std::string>();
  const std::vector<std::string> expOptions = s.engine == engine::playthrough::Engine::Enhanced ? xd::expshare::OptionsOf(s.expShare != 0) : std::vector<std::string>();
  if (s.rStyle != 0 && xd::xg::Off(xd::xg::Feature::Gen4Pokemon) == nullptr && xd::randomizer::CodeIncludesGen4(s.rCode) &&
      std::find(rules.begin(), rules.end(), "gen4_pokemon") == rules.end()) {
    rules.insert(rules.begin(), "gen4_pokemon");
  }
  if (s.rStyle != 0 && xd::xg::Off(xd::xg::Feature::Gen4Pokemon) == nullptr && xd::randomizer::CodeIncludesGen57(s.rCode) &&
      std::find(rules.begin(), rules.end(), "gen57_pokemon") == rules.end()) {
    rules.insert(rules.begin(), "gen57_pokemon");
  }
  std::vector<std::string> allOptions = options;
  for (const std::string& o : expOptions) allOptions.push_back(o);
  if (StarterBlockedWhy().empty()) {
    for (const std::string& o : xd::starter::ChoiceOptions(s.starterChoose != 0, s.starterTwo != 0)) allOptions.push_back(o);
  }
  engine::playthrough::Setup setup = xd::pt::SetupOf(s.engine, s.defaults.mods, s.rStyle != 0 ? s.rCode : std::string(), rules, allOptions);
  {
    engine::rulesets::Choice c = s.choice;
    if (s.rStyle != 0 && xd::xg::Off(xd::xg::Feature::Gen4Pokemon) == nullptr && xd::randomizer::CodeIncludesGen4(s.rCode) && !c.HasGen(4)) c.gens = {3, 4};
    c.present = true;
    xd::rulesets::NewPlaythroughDefaults(c);
    xd::rulesets::Apply(setup, c);
  }
  if (!setup.randomizer.empty() && !setup.seed.empty()) {
    const auto& schema = xd::randomizer::GetSchema();
    engine::randomizer::Settings rs = CodeSettings(setup.seed);
    bool changed = false;
    const int lg = xd::rulegen::LearnsetsOfIds(setup.challenges);
    const int want = lg >= 4 ? lg : 0;
    if (!xd::xg::On() && xd::randomizer::SettingsLearnsetGen(rs) != want) {
      xd::randomizer::SetSettingsLearnsetGen(rs, want);
      changed = true;
    }
    if (rs.Get(schema, "abilities.all") != 0) {
      const auto has = [&](const char* id) { return std::find(setup.challenges.begin(), setup.challenges.end(), id) != setup.challenges.end(); };
      const uint32_t level = has("gen5_rules") || has("gen6_rules") || has("gen7_rules") ? 2 : has("gen4_rules") ? 1 : 0;
      if (rs.Get(schema, "abilities.rules") != level) {
        rs.Set(schema, "abilities.rules", level);
        changed = true;
      }
    }
    if (xd::xg::On() && (rs.Get(schema, "tm_moves") != 0 || rs.Get(schema, "tutor_moves") != 0) && rs.Get(schema, "move_kinds_xg") == 0) {
      rs.Set(schema, "move_kinds_xg", 1);
      changed = true;
    }
    if (rs.Get(schema, "shadow") != 0 && rs.Get(schema, "shadow.moves_cover") == 0) {
      rs.Set(schema, "shadow.moves_cover", 1);
      changed = true;
    }
    if (rs.Get(schema, "trainer_levels") != 0 && rs.Get(schema, "trainer_levels.shadows") == 0) {
      rs.Set(schema, "trainer_levels.shadows", 1);
      changed = true;
    }
    if (!xd::xg::On() && (rs.Get(schema, "tm_moves") != 0 || rs.Get(schema, "tutor_moves") != 0) && rs.Get(schema, "gen4") != 0 && rs.Get(schema, "moves.gen7") == 0) {
      rs.Set(schema, "moves.gen7", 1);
      changed = true;
    }
    if (changed) {
      setup.seed = engine::randomizer::EncodeCode(schema, rs);
      setup.randomizerVersion = std::to_string(xd::randomizer::CodeVersionOf(setup.seed));
    }
  }
  if (s.moreShadows != 0 && xd::xg::Off(xd::xg::Feature::Randomizer) == nullptr) setup.moreShadows = xd::randomizer::MoreShadowsText(s.moreShadows, s.moreShadowsSeed, s.moreShadowsPct, true, true, s.shadowLines != 0);
  setup.pcBoxes = s.engine == engine::playthrough::Engine::Enhanced ? xd::pcboxes::Clamp(s.pcBoxes) : 8;
  if (setup.pcBoxes <= 8) setup.pcBoxes = 0;
  setup.speedrun.present = setup.speedrun.on = s.timer[0] != 0;
  setup.speedrun.withoutLoads = s.timer[0] == 2;
  setup.speedrun.start = s.timer[1];
  setup.speedrun.end = s.timer[2];
  setup.speedrun.category = s.timer[3];
  return setup;
}

std::string Shown(std::string text) {
  const std::string dot = "\xC2\xB7";
  const std::string with = GlyphOf(0xB7) != nullptr ? std::string(1, static_cast<char>(0xB7)) : std::string("-");
  for (size_t at; (at = text.find(dot)) != std::string::npos;) text.replace(at, dot.size(), with);
  return text;
}

std::string RowLabel(const SRow& r) {
  switch (r.kind) {
  case Kind::Original: return Tr("Play the original game");
  case Kind::RuleSet: return Tr("Rule set");
  case Kind::Pokemon: return Tr("Pokemon");
  case Kind::Looks: return Tr("Looks");
  case Kind::Engine: return Tr("Engine");
  case Kind::Timer: {
    switch (r.sw) {
    case 0: return Tr("Speedrun timer");
    case 1: return Tr("Timer start (Custom)");
    case 2: return Tr("Timer end (Custom)");
    default: return Tr("Timer category");
    }
  }
  case Kind::Setting: return r.setting->label();
  case Kind::Mod:
    return xd::xg::Off(xd::xg::Feature::Mods) != nullptr ? Fmt(Tr("%s (not available)"), s.defaults.mods[r.mod].name.c_str())
                                                          : s.defaults.mods[r.mod].name;
  case Kind::ModChoice: return s.defaults.mods[r.mod].choices[r.sw].def.label;
  case Kind::Randomizer:
    return xd::xg::Off(xd::xg::Feature::Randomizer) != nullptr ? std::string(Tr("Randomizer (not available)")) : std::string(Tr("Randomizer"));
  case Kind::RandomizerSwitch: {
    const auto& def = xd::randomizer::GetSchema().switches[r.sw];
    const SwitchText* t = SwitchTextOf(def.id);
    if (t != nullptr) return t->label();
    return Tr(def.label);
  }
  case Kind::RandomizerCode: return Tr("Randomizer code");
  case Kind::RandomizerPaste: return Tr("Use a friend's code");
  case Kind::MoreShadows: return Tr("More Shadow Pokemon");
  case Kind::ShinyOdds: return Tr("Shiny odds");
  case Kind::ShinyShadow: return Tr("Shiny Shadow Pokemon");
  case Kind::ShinyGift: return Tr("Shiny gift Pokemon");
  case Kind::ShinySpot: return Tr("Shiny Bonsly / Munchlax");
  case Kind::Starter: return Tr("Starter");
  case Kind::StarterTwo: return Tr("Two starters");
  case Kind::ExpShare: return Tr("Modern Exp. Share");
  case Kind::ShadowLines: return Tr("Shadow species");
  case Kind::PcBoxes: return Tr("PC boxes");
  case Kind::Challenges:
    if (!RuleBlockedWhy(xd::challenges::Rules()[r.sw].id).empty()) {
      return Fmt(Tr("%s (not available)"), xd::challenges::Rules()[r.sw].label());
    }
    if (const xd::challenges::Rule* need = NeededOff(r.sw)) return Fmt(Tr("%s (needs %s)"), xd::challenges::Rules()[r.sw].label(), need->label());
    return xd::challenges::Rules()[r.sw].label();
  default: return Tr("START");
  }
}

std::string MoreShadowsInfo() {
  if (s.moreShadows >= 5 && s.moreShadowsPct > 0) {
    if (s.shadowLines != 0) return Fmt(Tr("%d%%: Pokemon of trainers become Shadow Pokemon, one per evolution line."), s.moreShadowsPct);
    xd::randomizer::MoreShadowsCapacity cap;
    bool have = false;
    if (s.rStyle != 0 && !s.rCode.empty()) {
      const auto& challenges = Chosen().challenges;
      const auto has = [&](const char* id) { return std::find(challenges.begin(), challenges.end(), std::string(id)) != challenges.end(); };
      have = xd::shadowcap::ForCode(s.rCode, has("gen57_pokemon") ? 2 : (has("gen4_pokemon") || has("gen4_rules")) ? 1 : 0, cap);
    } else {
      have = xd::shadowcap::Get(0, cap);
    }
    if (have) return Fmt(Tr("%d%%: %d Pokemon of trainers become Shadow Pokemon (no species twice)."), s.moreShadowsPct, xd::shadowcap::RealCountOf(cap, s.moreShadowsPct));
  }
  return Tr("Off: the plain game. Pick a percentage of trainers' Pokemon to become Shadow Pokemon.");
}

std::string StyleNote(int style) {
  switch (style) {
  case 1: return Tr("Light: only the wild Pokemon at the Poke Spots, which Pokemon are Shadow Pokemon, and the item boxes (shuffled). "
                    "Everything else stays as on the disc.");
  case 2: return Tr("Classic: Light, plus the trainers' teams, abilities, TM learners and TM moves, with the fairness options on "
                    "(similar strength, no repeats).");
  case 3: return Tr("Chaos: the same as Classic, but with no fairness: strength is ignored, any legendary can show up and "
                    "ground items are random.");
  case 4: return Tr("Custom: you set every switch yourself in the rows below, starting from how they stood. (Every style shows "
                    "the rows, and you can change any of them.)");
  default: return Tr("Off: the game as it is on the disc. Left / right or A picks a style.");
  }
}

std::string RowInfo(const SRow& r) {
  const bool restart = xd::pt::NeedsRestart(Chosen());
  switch (r.kind) {
  case Kind::Original:
    return xd::pt::NeedsRestart(xd::pt::SetupOf(engine::playthrough::Engine::Faithful, {}))
               ? Tr("Faithful, no mods: exactly the GameCube game. Starts at once (the game first starts again without the mods it has loaded).")
               : Tr("Faithful, no mods: exactly the GameCube game. Starts at once.");
  case Kind::RuleSet:
    return std::string(rp::tx::RuleSetInfo(s.choice.ruleSet)) + " " +
           (s.choice.ruleSet == "gen5" || s.choice.ruleSet == "gen6" || s.choice.ruleSet == "gen7"
                ? std::string(Tr("The Pokemon also learn their moves by level as in that generation.")) + " "
                : std::string()) +
           (rp::tx::RuleSetExpShare(s.choice.ruleSet)[0] != '\0' ? std::string(rp::tx::RuleSetExpShare(s.choice.ruleSet)) + " " : std::string()) +
           Tr("A: open the list and its detail rows.");
  case Kind::Pokemon: return std::string(rp::tx::PokemonInfo(rp::TopGen())) + (rp::FitNote().empty() ? "" : " " + rp::FitNote());
  case Kind::Looks: return rp::YouWillSee() + ". " + Tr("Only pictures change, never a battle. A: open the Looks page.");
  case Kind::Engine:
    return Tr("Faithful: the game decides everything exactly as on the GameCube. Enhanced: speed-ups (text, fast-forward, "
              "battle animations) can be used.");
  case Kind::Timer:
    if (r.sw != 0) return xd::speedrun::TimerRowInfo(r.sw);
    return Tr("A timer over the picture for this playthrough, kept with the save: Real time counts from NEW GAME (what speedruns "
              "use); Without loads takes the game's loading time out. Only drawn: the game plays exactly the same with it on or "
              "off, also Faithful. Change it later on the SETTINGS page.");
  case Kind::Setting: return Description(*r.setting);
  case Kind::Mod: {
    if (const char* xg = xd::xg::Off(xd::xg::Feature::Mods)) return Tr(xg);
    const xd::pt::ModChoice& m = s.defaults.mods[r.mod];
    std::string t = Fmt(Tr("%s mod, version %s."), engine::mods::AppliesName(m.applies), m.version.c_str());
    if (!m.reason.empty()) t += " " + Fmt(Tr("Counted as new playthrough only: %s."), m.reason.c_str());
    if (!m.description.empty()) t += " " + m.description;
    return t;
  }
  case Kind::ModChoice: {
    const xd::pt::ChoiceState& c = s.defaults.mods[r.mod].choices[r.sw];
    std::string t = c.def.help;
    if (const engine::mods::ChoiceOption* o = c.def.Find(c.value); o != nullptr && !o->help.empty()) t += (t.empty() ? "" : " ") + o->help;
    return t;
  }
  case Kind::Randomizer:
    if (const char* xg = xd::xg::Off(xd::xg::Feature::Randomizer)) return Tr(xg);
    return StyleNote(s.rStyle) + " " +
           Tr("Makes a new game from your own disc: other Pokemon in the Poke Spots, other Shadow Pokemon, items in "
              "other places, and more. It is made when you start and can't be changed in a running game.");
  case Kind::RandomizerSwitch: {
    const auto& def = xd::randomizer::GetSchema().switches[r.sw];
    const SwitchText* t = SwitchTextOf(def.id);
    const std::string note = ChoiceNote(def.id, std::min(CodeSettings(s.rCode).Get(xd::randomizer::GetSchema(), def.id), def.Choices() - 1));
    const std::string refused = def.id.rfind("gens_", 0) == 0 && !s.rMessage.empty() ? s.rMessage + " " : std::string();
    if (t != nullptr) return refused + (note.empty() ? std::string() : note + " ") + t->info();
    return Fmt("%s.", Tr(def.label).c_str());
  }
  case Kind::RandomizerCode:
    return Fmt(Tr("Code: %s. It holds the seed and every switch below, so a friend who uses the same code gets exactly your game: "
                  "same Pokemon, same teams, same items. Share it from the launcher's Save page. Left / right or A: a new random "
                  "seed, which makes a different game. A save keeps its code for good."),
               s.rCode.c_str()) + " " +
           Tr("A mod you turn on wins over the randomizer on the numbers it sets, so share your mods together with the code.");
  case Kind::Starter:
    if (!StarterBlockedWhy().empty()) return StarterBlockedWhy() + " " + Tr("Turn its starter switch off to choose your own.");
    return std::string(Tr("Choosing your starter marks this playthrough as cheats used.")) + " " + Tr("Eevee: the game's own partner Pokemon. Choose: after you name yourself, pick your starter from every Pokemon of this playthrough "
              "(Pokemon of the generations you turned on). It starts at level 10 with the moves it would know, like Eevee. Kept with this playthrough.");
  case Kind::ShadowLines:
    return Tr("For More Shadow Pokemon. One per line: no two Shadow Pokemon from the same evolution line (a line that splits, like Eevee's, counts each branch). Every species once: only no species twice.");
  case Kind::ExpShare:
    return Tr("On: Pokemon that didn't battle get half the experience of the ones that did (the Gen 6 and 7 rule). Shadow Pokemon store theirs as usual, "
              "the level cap still counts, and the Exp. Share item works as before. Kept with this playthrough. Off: as the game.");
  case Kind::PcBoxes:
    return Tr("How many boxes the Pokemon PC has: 8 (the game) up to 32. You can add more later from the launcher's Save page, never fewer. "
              "Pokemon in boxes 9 and up stay only in this game: a save taken to a GameCube or Dolphin has the first 8 boxes.");
  case Kind::StarterTwo:
    return Tr("On: you pick a second starter, which joins your party in the second place at level 10. Off: one starter.");
  case Kind::ShinyOdds:
    return Tr("How often a Pokemon is shiny: Original 1 in 8192 (the GameCube game), Modern 1 in 4096 (Gen 6 and later), or 1 in 1024, "
              "512, 128. Applies where the game allows shiny Pokemon (Poke Spot Pokemon, your Eevee, trades). Kept with this "
              "playthrough. A shiny is just a shiny in online battles and trades.");
  case Kind::ShinyShadow:
    return Tr("On: Shadow Pokemon can be shiny, with the odds above (in the GameCube game they never are). Each Shadow Pokemon "
              "gets its looks when you first meet it and keeps them, also after purifying. Off: as the game.");
  case Kind::ShinyGift:
    return Tr("On: the gift Pokemon the game never makes shiny (Jolteon, Vaporeon, Plusle, Ho-Oh, Pikachu, Celebi) can be shiny, with the odds "
              "above. Your starter Eevee, trades and the Mt. Battle starters already follow the odds. Off: as the game.");
  case Kind::ShinySpot:
    return Tr("On: the Poke Spot visitors Bonsly and Munchlax, which are never shiny in the game, can be shiny, with the odds above. "
              "Other Poke Spot Pokemon already follow the odds. Off: as the game.");
  case Kind::MoreShadows:
    if (!s.moreShadowsNote.empty()) return s.moreShadowsNote;
    return MoreShadowsInfo();
  case Kind::RandomizerPaste:
    return s.rMessage.empty() ? std::string(Tr("Copy a code (or a seed number) on the PC, then press A here to use it. It replaces all the switches above with your friend's.")) : s.rMessage;
  case Kind::Challenges:
    if (const char* xg = xd::xg::OffForRule(xd::challenges::Rules()[r.sw].id)) return Tr(xg);
    if (!s.gen4Why.empty() && std::string(xd::challenges::Rules()[r.sw].id).rfind("gen4_", 0) == 0) {
      return Fmt(Tr("Not available: %s. The Gen 4 Pokemon, moves, cries and models are made from your own Pokemon Battle "
                    "Revolution disc (launcher, Extra assets page)."),
                 s.gen4Why.c_str());
    }
    if (!s.gen57Why.empty() && std::strcmp(xd::challenges::Rules()[r.sw].id, "gen57_pokemon") == 0) {
      return Fmt(Tr("Not available: %s. The Gen 5-7 Pokemon are made from your own Ultra Sun / Ultra Moon dump (launcher, Extra assets page)."),
                 s.gen57Why.c_str());
    }
    if (const xd::challenges::Rule* need = NeededOff(r.sw)) {
      return Fmt(Tr("Greyed: switch \"%s\" on first. %s"), need->label(), xd::challenges::Rules()[r.sw].info());
    }
    return Fmt(Tr("Challenge rule, for this playthrough from start to end. %s"), xd::challenges::Rules()[r.sw].info());
  default:
    return restart ? Tr("Start the new game with this setup. The game starts again with these mods first; then choose NEW "
                        "GAME again.")
                   : (s.defaults.restarted ? Tr("The game started again with your setup: start the new game with it.")
                                           : Tr("Start the new game with this setup."));
  }
}

void SetEngine(engine::playthrough::Engine e) {
  if (s.engine == e) return;
  s.engine = e;
  engine::playthrough::ApplyEngine(es::Global(), e);
  BuildRows();
}

void Open(void*) {
  s = State{};
  s.defaults = xd::pt::NewGameDefaults();
  if (xd::xg::Off(xd::xg::Feature::Mods) != nullptr) {
    for (xd::pt::ModChoice& m : s.defaults.mods) m.on = false;
  }
  s.engine = s.defaults.engine;
  s.choice = s.defaults.rules;
  s.view = 0;
  for (int w = 0; w < 4; w++) s.timer[w] = xd::speedrun::RowValue(w);
  if (s.defaults.hasSpeedrun) {
    const engine::playthrough::Speedrun& t = s.defaults.speedrun;
    s.timer[0] = t.on ? (t.withoutLoads ? 2 : 1) : 0;
    if (t.on) s.timer[1] = t.start, s.timer[2] = t.end, s.timer[3] = t.category;
    for (int w = 0; w < 4; w++) s.timer[w] = std::clamp(s.timer[w], 0, std::max(0, xd::speedrun::RowCount(w) - 1));
  }
  if (s.defaults.pcBoxes > 8) s.pcBoxes = xd::pcboxes::Clamp(s.defaults.pcBoxes);
  if (!s.defaults.randomizer.empty()) {
    s.rCode = s.defaults.randomizer;
    s.rStyle = StyleIndexOf(CodeSettings(s.rCode));
  }
  if (!s.defaults.moreShadows.empty()) {
    xd::randomizer::MoreShadowsPlan plan;
    if (xd::randomizer::ParseMoreShadows(s.defaults.moreShadows, plan)) s.moreShadows = plan.amount, s.moreShadowsSeed = plan.seed, s.moreShadowsPct = plan.percent, s.shadowLines = plan.oneLine ? 1 : 0;
  }
  s.starterChoose = xd::starter::ChooseOn(s.defaults.options) ? 1 : 0;
  s.starterTwo = xd::starter::TwoOn(s.defaults.options) ? 1 : 0;
  s.shinyOdds = xd::shiny::OddsIndexOf(s.defaults.options);
  s.expShare = xd::expshare::OnIn(s.defaults.options) ? 1 : 0;
  s.shinyUnlock = xd::shiny::UnlocksOf(s.defaults.options);
  s.rules.assign(xd::challenges::Rules().size(), false);
  if (!xd::gen4::PackPresent(&s.gen4Why)) {
  } else {
    s.gen4Why.clear();
  }
  if (xd::gen57::PackPresent(&s.gen57Why)) s.gen57Why.clear();
  for (size_t i = 0; i < s.rules.size(); i++) {
    const std::vector<std::string>& had = s.defaults.challenges;
    s.rules[i] = std::find(had.begin(), had.end(), xd::challenges::Rules()[i].id) != had.end();
  }
  for (size_t i = 0; i < s.rules.size(); i++) {
    const char* need = s.rules[i] ? xd::challenges::Requires(xd::challenges::Rules()[i].id) : nullptr;
    if (need == nullptr) continue;
    const int at = RuleIndex(need);
    if (at >= 0 && std::strcmp(xd::challenges::Rules()[i].id, "gen4_rules") == 0) s.rules[at] = true;
    else if (at >= 0 && !s.rules[at]) s.rules[i] = false;
  }
  if (s.defaults.fromLast) {
    if (!s.rCode.empty()) NewRandomizerSeed();
    if (s.moreShadowsSeed != 0) s.moreShadowsSeed = NewSeed() % 1000000000000ull + 1;
    std::fprintf(stderr, "[playthrough] New Game screen: last time's setup with a new random seed%s\n",
                 s.rCode.empty() && s.moreShadowsSeed == 0 ? " (no randomizer or More Shadow Pokemon in it)" : "");
  }
  if (s.defaults.fromLast) {
    for (size_t i = 0; i < s.rules.size(); i++) {
      if (s.rules[i] && !RuleBlockedWhy(xd::challenges::Rules()[i].id).empty()) SetRule(static_cast<int>(i), false);
    }
    if (rp::TopGen() >= 5 && !rp::Gen57Ready()) rp::SetGens(rp::Gen4Ready() ? 4 : 3);
    if (rp::TopGen() >= 4 && !rp::Gen4Ready()) rp::SetGens(3);
    if (s.choice.ruleSet != "xd" && !rp::RulesReady()) {
      const auto kept = s.choice.mechanics;
      rp::SetRuleSet("xd");
      s.choice.mechanics = kept;
      s.choice.mechanics.erase(xd::rulesets::kModernTypes);
    }
  }
  const es::Registry& reg = es::Global();
  s.engineBefore = engine::playthrough::Engine::Faithful;
  for (size_t i = 0; i < reg.Count(); i++) {
    s.savedBefore.emplace_back(i, reg.TextOf(i, reg.SavedValueOf(i)));
    if (!engine::playthrough::IsEngineSetting(reg.Get(i))) continue;
    s.before.emplace_back(i, reg.ValueText(i));
    if (reg.ValueText(i) != reg.TextOf(i, reg.DefaultOf(i, es::Preset::Original))) s.engineBefore = engine::playthrough::Engine::Enhanced;
  }
  s.presetBefore = reg.CurrentPreset();
  engine::playthrough::ApplyEngine(es::Global(), s.engine);
  BuildRows();
  if (s.defaults.restarted) s.cursor = static_cast<int>(s.rows.size()) - 1;
  sPage.rowAlpha.clear();
}

void GoBack() {
  es::Registry& reg = es::Global();
  for (const auto& [i, was] : s.savedBefore) {
    if (reg.TextOf(i, reg.SavedValueOf(i)) != was) reg.SetFromText(reg.Get(i).id, was);
  }
  if (reg.CurrentPreset() != s.presetBefore && s.presetBefore != es::Preset::Custom) reg.ApplyPreset(s.presetBefore);
  engine::playthrough::ApplyEngine(reg, s.engineBefore);
  std::string differs;
  for (const auto& [i, was] : s.before) {
    if (reg.ValueText(i) != was) differs += (differs.empty() ? "" : ";") + reg.Get(i).id + "=" + reg.ValueText(i) + " (was " + was + ")";
  }
  std::fprintf(stderr, "[new game setup] back to the title menu: nothing chosen%s%s\n", differs.empty() ? "" : "; NOT AS BEFORE: ",
               differs.c_str());
  xd::pt::NewGameBack();
}

void Close(void*) {
  if (s.back) {
    GoBack();
    return;
  }
  if (s.original) {
    s.engine = engine::playthrough::Engine::Faithful;
    engine::playthrough::ApplyEngine(es::Global(), s.engine);
    for (xd::pt::ModChoice& m : s.defaults.mods) m.on = false;
    s.rStyle = 0;
    s.choice = engine::rulesets::Default(xd::rulesets::Registry());
    s.choice.looks.preset = "original_xd", s.choice.looks.sources = {"xd"};
    s.shinyOdds = 0, s.shinyUnlock = 0, s.starterChoose = 0, s.starterTwo = 0, s.expShare = 0, s.shadowLines = 0, s.pcBoxes = 8;
    s.rules.assign(s.rules.size(), false);
  }
  const es::Registry& reg = es::Global();
  std::string changed;
  for (const auto& [i, was] : s.before) {
    if (reg.ValueText(i) != was) changed += (changed.empty() ? "" : ";") + reg.Get(i).id + "=" + reg.ValueText(i);
  }
  if (s.settingsChanged && xd::SaveSettings(es::Global()) == xd::SettingsSave::Saved) {
    std::fprintf(stderr, "[new game setup] settings saved\n");
  }
  const engine::playthrough::Setup setup = Chosen();
  std::fprintf(stderr, "[new game setup] %s\n", engine::playthrough::Label(setup).c_str());
  if (const char* dump = std::getenv("XD_NEWGAME_SETUP_DUMP"); dump != nullptr && *dump != 0) {
    std::fprintf(stderr, "[new game setup] setup written to %s: %s\n", dump, engine::playthrough::WriteFile(dump, setup) ? "ok" : "FAILED");
  }
  xd::speedrun::NewGameStartPressed();
  ls::CoverNewGame(engine::playthrough::DisplayLabel(setup), "the New Game setup's START");
  xd::pt::Begin(setup, changed);
}

void RowValues(const SRow& r, std::string& left, std::string& right, std::string& value, int& set) {
  if (r.kind == Kind::RuleSet) {
    value = rp::RuleSetValue();
  } else if (r.kind == Kind::Pokemon) {
    value = rp::PokemonValue();
  } else if (r.kind == Kind::Looks) {
    value = rp::LooksValue();
  } else if (r.kind == Kind::Engine) {
    left = Tr("Faithful"), right = Tr("Enhanced");
    set = s.engine == engine::playthrough::Engine::Faithful ? 0 : 1;
  } else if (r.kind == Kind::Timer) {
    value = Tr(xd::speedrun::RowName(r.sw, s.timer[r.sw]));
  } else if (r.kind == Kind::Mod) {
    left = Tr("On"), right = Tr("Off");
    set = s.defaults.mods[r.mod].on ? 0 : 1;
  } else if (r.kind == Kind::ModChoice) {
    const xd::pt::ChoiceState& c = s.defaults.mods[r.mod].choices[r.sw];
    const engine::mods::ChoiceOption* o = c.def.Find(c.value);
    value = o != nullptr ? o->label : c.value;
  } else if (r.kind == Kind::Challenges) {
    left = Tr("On"), right = Tr("Off");
    set = s.rules[r.sw] ? 0 : 1;
  } else if (r.kind == Kind::Setting && TwoChoices(*r.setting)) {
    set = ChoiceNames(*r.setting, left, right);
  } else if (r.kind == Kind::Setting) {
    value = ValueText(*r.setting);
  } else if (r.kind == Kind::ShinyOdds) {
    value = xd::shiny::kOdds[s.shinyOdds].name;
  } else if (r.kind == Kind::Starter) {
    left = Tr("Eevee"), right = Tr("Choose");
    set = s.starterChoose != 0 && StarterBlockedWhy().empty() ? 1 : 0;
  } else if (r.kind == Kind::StarterTwo) {
    left = Tr("On"), right = Tr("Off");
    set = s.starterTwo != 0 ? 0 : 1;
  } else if (r.kind == Kind::ShadowLines) {
    left = Tr("One per line"), right = Tr("Each once");
    set = s.shadowLines != 0 ? 0 : 1;
  } else if (r.kind == Kind::ExpShare) {
    left = Tr("On"), right = Tr("Off");
    set = s.expShare != 0 ? 0 : 1;
  } else if (r.kind == Kind::ShinyShadow) {
    left = "On", right = "Off";
    set = (s.shinyUnlock & xd::shiny::kUnlockShadow) != 0 ? 0 : 1;
  } else if (r.kind == Kind::ShinyGift) {
    left = "On", right = "Off";
    set = (s.shinyUnlock & xd::shiny::kUnlockGifts) != 0 ? 0 : 1;
  } else if (r.kind == Kind::ShinySpot) {
    left = "On", right = "Off";
    set = (s.shinyUnlock & xd::shiny::kUnlockSpots) != 0 ? 0 : 1;
  } else if (r.kind == Kind::Randomizer) {
    value = RandomizerStyleName(s.rStyle);
  } else if (r.kind == Kind::RandomizerSwitch) {
    const auto& schema = xd::randomizer::GetSchema();
    const auto& def = schema.switches[r.sw];
    const uint32_t v = std::min(CodeSettings(s.rCode).Get(schema, def.id), def.Choices() - 1);
    if (def.Choices() == 2 && def.choiceNames[0] == "off") {
      left = ChoiceShown(def.choiceNames[1]), right = Tr("Off");
      set = v != 0 ? 0 : 1;
    } else if (def.Choices() == 2) {
      left = ChoiceShown(def.choiceNames[0]), right = ChoiceShown(def.choiceNames[1]);
      set = static_cast<int>(v);
    } else {
      value = ChoiceShown(def.choiceNames[v]);
    }
  } else if (r.kind == Kind::RandomizerCode) {
    value = s.rCode;
  } else if (r.kind == Kind::RandomizerPaste) {
    value = Tr("Paste (A)");
  } else if (r.kind == Kind::PcBoxes) {
    value = std::to_string(s.pcBoxes);
  } else if (r.kind == Kind::MoreShadows) {
    value = s.moreShadows >= 5 ? Fmt("%d%%", s.moreShadowsPct) : s.moreShadows == 1 ? Tr("A few") : s.moreShadows == 2 ? Tr("Many") : s.moreShadows >= 3 ? Tr("All") : Tr("Off");
  }
}

void DrawNative(ImDrawList* dl, float dt);
void Draw(ImDrawList* dl, float dt) {
  if (PreviewOn()) { DrawNative(dl, dt); return; }
  if (s.view != 0) { rp::DrawView(dl); return; }
  const Screen sc = ScreenNow();
  const int n = static_cast<int>(s.rows.size());
  FillWindow(dl, IM_COL32(0, 0, 0, 255));
  kit::OptionsScreen(dl, sc);
  for (int i = kOptDescFirst; i <= kOptDescLast; i++) DrawItemAsIs(dl, sc, i);
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF}, grey[4] = {0xA0, 0xA0, 0xA0, 0xFF};
  {
    const UseFont font(kScrFont);
    DrawText(dl, sc, 82.f, 38.f + std::floor((22.f - static_cast<float>(sFontW + 1)) / 2.f), Tr("NEW GAME"), white);
  }
  const int shown = std::min(n, kScrRows);
  s.first = std::clamp(s.first, std::max(0, s.cursor - shown + 1), s.cursor);
  s.first = std::clamp(s.first, 0, n - shown);
  if (static_cast<int>(s.rowAlpha.size()) != n) s.rowAlpha.assign(n, 0.f);
  for (int i = 0; i < n; i++) {
    const float target = i == s.cursor ? 255.f : 0.f, step = 255.f * dt / 0.15f;
    float& a = s.rowAlpha[i];
    a = a < target ? std::min(target, a + step) : std::max(target, a - step);
  }
  const uint8_t pulse = PulseAlpha(s.titleTimer);
  for (int i = s.first; i < s.first + shown; i++) {
    const SRow& r = s.rows[i];
    const bool sel = i == s.cursor;
    const float y = kScrRowTop + kScrPitch * static_cast<float>(i - s.first), mid = y + kScrBarH / 2.f;
    DrawItem(dl, sc, kOptRowBar, 0.f, y, 640.f, kScrBarH, static_cast<uint8_t>(s.rowAlpha[i]));
    const UseFont font(kScrFont);
    const std::string label = RowLabel(r);
    if (r.kind == Kind::Original) {
      DrawItem(dl, sc, kOptExit, 120.f, mid - 16.f, 400.f, -1.f, 255, 16.f);
      if (sel) DrawItem(dl, sc, kOptExitCursor, 117.f, mid - 19.f, 406.f, -1.f, pulse, 16.f);
      DrawTextCentred(dl, sc, 120.f, mid - 16.f, 400.f, 32.f, label.c_str(), white);
      continue;
    }
    if (r.kind == Kind::Start) {
      DrawItem(dl, sc, kOptExit, 437.f, mid - 16.f);
      if (sel) DrawItem(dl, sc, kOptExitCursor, 434.f, mid - 19.f, -1.f, -1.f, pulse);
      DrawTextCentred(dl, sc, 437.f, mid - 16.f, 144.f, 32.f, label.c_str(), white);
      continue;
    }
    const float labelW = static_cast<float>(TextWidth(label.c_str())), room = 321.f - 8.f - 74.f;
    const float indent =
        (r.kind == Kind::RandomizerSwitch && SwitchParent(r.sw) >= 0) || r.kind == Kind::ModChoice ? 16.f : 0.f;
    const bool dim = (r.kind == Kind::Challenges && (NeededOff(r.sw) != nullptr || !RuleBlockedWhy(xd::challenges::Rules()[r.sw].id).empty())) ||
                     ((r.kind == Kind::Starter || r.kind == Kind::StarterTwo) && !StarterBlockedWhy().empty());
    const uint8_t* ink = dim ? grey : white;
    DrawText(dl, sc, 74.f + indent, std::floor(mid - static_cast<float>(sFontW + 1) / 2.f), label.c_str(), ink,
             labelW > room - indent ? (room - indent) / labelW : 1.f);
    const float boxY = mid - 12.f;
    std::string left, right, value;
    int set = -1;
    RowValues(r, left, right, value, set);
    if (set >= 0) {
      DrawItem(dl, sc, set == 0 ? kOptChoice : kOptChoice2, set == 0 ? 321.f : 449.f, boxY, -1.f, -1.f, sel ? pulse : 255);
      DrawTextCentred(dl, sc, 321.f, boxY, 121.f, 24.f, left.c_str(), ink);
      DrawTextCentred(dl, sc, 449.f, boxY, 121.f, 24.f, right.c_str(), ink);
    } else {
      const bool soon = false;
      DrawItem(dl, sc, kOptChoice, 321.f, boxY, 249.f, -1.f, soon ? 110 : (sel ? pulse : 255), 14.f);
      const float valueW = static_cast<float>(TextWidth(value.c_str())), valueRoom = 249.f - 64.f;
      if (valueW > valueRoom) {
        DrawText(dl, sc, 321.f + 32.f, std::floor(boxY + (24.f - static_cast<float>(sFontW + 1)) / 2.f), value.c_str(), white,
                 valueRoom / valueW);
      } else {
        DrawTextCentred(dl, sc, 321.f, boxY, 249.f, 24.f, value.c_str(), soon ? grey : white);
      }
      if (r.kind == Kind::RuleSet || r.kind == Kind::Looks) DrawText(dl, sc, 579.f, std::floor(mid - static_cast<float>(sFontW + 1) / 2.f), "...", grey);
      if (sel && !soon && r.kind != Kind::RandomizerPaste) {
        DrawTriangle(dl, sc, 321.f + 20.f, mid, 12.f, 2, IM_COL32(0xF0, 0xF0, 0xF0, 0xFF));
        DrawTriangle(dl, sc, 321.f + 249.f - 20.f, mid, 12.f, 3, IM_COL32(0xF0, 0xF0, 0xF0, 0xFF));
      }
    }
  }
  if (s.first > 0) DrawTriangle(dl, sc, 320.f, 75.f, 16.f, 0, IM_COL32(0xF0, 0xF0, 0xF0, 0xE0));
  if (s.first + shown < n) DrawTriangle(dl, sc, 320.f, 328.f, 16.f, 1, IM_COL32(0xF0, 0xF0, 0xF0, 0xE0));
  {
    const UseFont font(kScrInfoFont);
    const SRow& r = s.rows[s.cursor];
    const std::string summary =
        r.kind == Kind::RuleSet || r.kind == Kind::Pokemon || r.kind == Kind::Looks ? Shown(engine::playthrough::DisplayLabel(Chosen())) :
        Shown(engine::playthrough::DisplayLabel(r.kind == Kind::Original ? xd::pt::SetupOf(engine::playthrough::Engine::Faithful, {})
                                                                  : Chosen()));
    const float summaryW = std::max(1.f, static_cast<float>(TextWidth(summary.c_str())));
    DrawText(dl, sc, 90.f, 356.f, summary.c_str(), white, std::min(0.9f, 452.f / summaryW));
    const std::vector<std::string> lines = Wrap(RowInfo(r), 452.f / (0.75f * 0.9f));
    for (size_t k = 0; k < std::min<size_t>(lines.size(), 4); k++) {
      DrawText(dl, sc, 90.f, 375.f + 14.5f * static_cast<float>(k), lines[k].c_str(), white, 0.9f, 0.75f);
    }
  }
  if (s.age < 0.25f) FillWindow(dl, IM_COL32(0, 0, 0, std::clamp(static_cast<int>(255.f * (1.f - s.age / 0.25f)), 0, 255)));
}

std::vector<std::string> sNativeLines;
int sNativeFirst = 0;
float sNativeDescAge = 0.f;
int sNativeLastCursor = -1, sNativeLastView = -1;

kit::NRow MakeNRow(const SRow& r) {
  kit::NRow n;
    std::string left, right, value;
    int set = -1;
    RowValues(r, left, right, value, set);
    n.label = RowLabel(r);
    n.value = set >= 0 ? (set == 0 ? left : right) : value;
    if (set < 0 && r.kind == Kind::Timer) n.shortValue = ShortOf(xd::speedrun::RowName(r.sw, s.timer[r.sw]));
    if (set < 0 && r.kind == Kind::Setting) n.shortValue = ValueShort(*r.setting);
    n.arrows = set >= 0 || (!value.empty() && r.kind != Kind::RuleSet && r.kind != Kind::Pokemon && r.kind != Kind::Looks &&
                            r.kind != Kind::RandomizerPaste && r.kind != Kind::RandomizerCode);
    n.action = r.kind == Kind::Start || r.kind == Kind::Original;
    n.grey = r.kind == Kind::Challenges && (NeededOff(r.sw) != nullptr || !RuleBlockedWhy(xd::challenges::Rules()[r.sw].id).empty());
    n.indent = r.kind == Kind::RandomizerSwitch ? (SwitchParent(r.sw) >= 0 ? 32.f : 16.f) : r.kind == Kind::RandomizerCode || r.kind == Kind::RandomizerPaste || r.kind == Kind::ModChoice ? 16.f : 0.f;
  return n;
}

void DrawNativeMain(ImDrawList* dl, const Screen& sc, float dt) {
  std::vector<kit::NRow> rows;
  for (const SRow& r : s.rows) rows.push_back(MakeNRow(r));
  if (s.cursor != sNativeLastCursor || s.view != sNativeLastView) sNativeDescAge = 0.f, sNativeLastCursor = s.cursor, sNativeLastView = s.view;
  kit::StageList(dl, sc, Tr("NEW GAME"), rows, s.cursor, s.first, RowInfo(s.rows[static_cast<size_t>(s.cursor)]), sNativeDescAge, dt);
}

bool ViewRows(int view, std::vector<kit::NRow>& rows, std::string& desc, std::string& title) {
  using namespace rp;
  if (view == kRuleSet) {
    title = Tr("RULE SET");
    const std::vector<std::string> ids = RuleSetIds();
    for (const std::string& id : ids) {
      const er::RuleSet* r = xd::rulesets::Registry().FindRuleSet(id);
      const bool ok = r->available && (id == "xd" || RulesReady());
      kit::NRow n;
      n.label = std::string(tx::RuleSetName(id));
      n.mark = s.choice.ruleSet == id;
      n.grey = !ok;
      if (!r->available) n.value = Tr("later");
      else if (id != "xd" && !RulesReady()) n.value = Gen4Ready() ? Tr("not on XG") : Tr("needs the Gen 4 pack");
      rows.push_back(n);
    }
    const std::vector<int> details = DetailRows();
    for (size_t k = 0; k < details.size(); k++) {
      kit::NRow n;
      bool changeable = false;
      const bool isSplit = details[k] == 5;
      const std::string split = SplitValue(changeable);
      const bool fairy = s.choice.MechanicOn(xd::rulesets::Registry(), xd::rulesets::kModernTypes);
      n.label = isSplit ? Tr("Physical/special split") : Tr("Fairy type");
      n.value = isSplit ? split : std::string(fairy ? Tr("On") : Tr("Off"));
      n.arrows = !isSplit || changeable;
      n.grey = isSplit && !changeable;
      rows.push_back(n);
    }
    if (vCur < static_cast<int>(ids.size())) {
      desc = std::string(tx::RuleSetInfo(ids[static_cast<size_t>(vCur)]));
      if (tx::RuleSetExpShare(ids[static_cast<size_t>(vCur)])[0] != '\0') desc += std::string(" ") + tx::RuleSetExpShare(ids[static_cast<size_t>(vCur)]);
      if (ids[static_cast<size_t>(vCur)] != "xd" && !RulesReady()) desc += " " + RulesWhy();
    }
    else desc = Tr("Moves are physical or special by the move, not by its type (Gen 4 and later). Free with XD original; part of Gen 4.");
  } else if (view == kPokemon) {
    title = Tr("POKEMON");
    const int gens[5] = {3, 4, 5, 6, 7};
    for (int g : gens) {
      kit::NRow n;
      n.label = std::string(tx::PokemonName(g));
      n.mark = TopGen() == g;
      const bool avail = g == 3 || (g == 4 ? Gen4Ready() : Gen57Ready());
      n.grey = !avail;
      if (g >= 5 && Gen4Ready() && !Gen57Ready()) n.value = Tr("needs the Gen 5-7 pack");
      else if (g >= 4 && !Gen4Ready()) n.value = Tr("needs the Gen 4 pack");
      rows.push_back(n);
    }
    kit::NRow spots;
    spots.label = Tr("Also at the Poke Spots");
    spots.value = s.choice.HasGen(4) && s.choice.HasOption(xd::rulesets::kOptionSpots) ? Tr("On") : Tr("Off");
    spots.arrows = true;
    spots.grey = !s.choice.HasGen(4);
    rows.push_back(spots);
    desc = std::string(tx::PokemonInfo(vCur < 5 ? gens[vCur] : TopGen()));
    if (vCur >= 1 && vCur < 5 && !Gen4Ready()) desc += " " + Gen4Why();
    else if (vCur >= 2 && vCur < 5 && !Gen57Ready()) desc += " " + Gen57Why();
  } else if (view == kLooks) {
    title = Tr("LOOKS");
    const std::string cur0 = StyleOf(s.choice.looks);
    for (int i = 0; i < 4; i++) {
      kit::NRow n;
      n.label = std::string(tx::StyleName(kStyles[i]));
      n.mark = cur0 == kStyles[i];
      rows.push_back(n);
    }
    const std::vector<std::string> src = SourceRows();
    const std::vector<std::string> ranked = er::Ranked(s.choice.looks, xd::rulesets::Registry());
    for (const std::string& id : src) {
      kit::NRow n;
      const bool listed = std::find(ranked.begin(), ranked.end(), id) != ranked.end();
      const bool ready = id != "xy" && SourceReady(id);
      n.label = std::string(tx::SourceName(id));
      n.indent = 14.f;
      n.value = id == "xy" ? Tr("later") : ready ? (listed ? Tr("ready") : Tr("off")) : std::string(tx::SourceAdd(id));
      n.grey = !(ready && listed);
      rows.push_back(n);
    }
    kit::NRow pins;
    pins.label = Tr("Advanced: per Pokemon ...");
    pins.value = Fmt(Tr("%d pinned"), static_cast<int>(s.choice.looks.overrides.size()));
    rows.push_back(pins);
    desc = vCur < 4 ? std::string(tx::StyleOrder(kStyles[vCur]))
                    : Tr("For each Pokemon the game uses the first source in the list that has it, so there are never gaps. Grey sources are skipped until you add them in the launcher.");
  } else {
    return false;
  }
  return true;
}

void DrawNativeView(ImDrawList* dl, const Screen& sc, float dt) {
  using namespace rp;
  std::vector<kit::NRow> rows;
  std::string desc, title;
  const int cur = vCur;
  if (!ViewRows(s.view, rows, desc, title)) {
    DrawView(dl);
    return;
  }
  if (vCur != sNativeLastCursor || s.view != sNativeLastView) sNativeDescAge = 0.f, sNativeLastCursor = vCur, sNativeLastView = s.view;
  kit::StageList(dl, sc, title, rows, std::clamp(cur, 0, std::max(0, static_cast<int>(rows.size()) - 1)), vFirst, desc, sNativeDescAge, dt);
}

void DrawNative(ImDrawList* dl, float dt) {
  const Screen sc = ScreenNow();
  if (s.view != 0) DrawNativeView(dl, sc, dt);
  else DrawNativeMain(dl, sc, dt);
}

using AuditRun = std::function<void(const std::string&, const std::function<void()>&)>;
void Audit(const AuditRun& run, ImDrawList* dl, const Screen& sc) {
  s = State();
  s.engine = engine::playthrough::Engine::Enhanced;
  s.rStyle = 4;
  {
    engine::randomizer::Settings rs;
    xd::randomizer::ApplyStyle(rs, xd::randomizer::Style::Classic);
    rs.seed = 12345;
    for (const char* on : {"battles_mt", "gen4", "gen57"}) rs.Set(xd::randomizer::GetSchema(), on, 1);
    s.rCode = engine::randomizer::EncodeCode(xd::randomizer::GetSchema(), rs);
  }
  s.rules.assign(xd::challenges::Rules().size(), false);
  for (const char* name : {"A mod", "A mod with a rather long name indeed: the Great Big Ultra Mod"}) {
    xd::pt::ModChoice m;
    m.id = name, m.name = name;
    s.defaults.mods.push_back(m);
  }
  BuildRows();
  for (size_t i = 0; i < s.rows.size(); i++) {
    const SRow r = s.rows[i];
    std::vector<kit::NRow> variants;
    const kit::NRow base = MakeNRow(r);
    auto add = [&](const std::string& value, const std::string& shortValue = "") {
      kit::NRow n = base;
      n.value = value, n.shortValue = shortValue;
      n.arrows = base.arrows || !value.empty();
      variants.push_back(n);
    };
    switch (r.kind) {
    case Kind::Timer:
      for (int k = 0; k < xd::speedrun::RowCount(r.sw); k++) add(Tr(xd::speedrun::RowName(r.sw, k)), ShortOf(xd::speedrun::RowName(r.sw, k)));
      break;
    case Kind::Setting:
      for (const auto& f : RowValueForms(*r.setting)) add(f.first, f.second);
      break;
    case Kind::RuleSet:
      for (const std::string& id : rp::RuleSetIds()) {
        add(rp::tx::RuleSetShort(id));
        add(std::string(rp::tx::RuleSetShort(id)) + " + " + Tr("Fairy type"));
      }
      break;
    case Kind::Pokemon:
      for (int g : {3, 4, 5, 6, 7}) {
        add(rp::tx::PokemonShort(g));
        add(std::string(rp::tx::PokemonShort(g)) + " + " + Tr("Poke Spots"));
      }
      break;
    case Kind::Looks:
      for (int k = 0; k < 4; k++) add(rp::tx::StyleName(rp::kStyles[k]));
      add(Tr("Custom..."));
      break;
    case Kind::Randomizer:
      for (int k = 0; k < 5; k++) add(RandomizerStyleName(k));
      break;
    case Kind::RandomizerSwitch: {
      const auto& def = xd::randomizer::GetSchema().switches[r.sw];
      for (uint32_t k = 0; k < def.Choices(); k++) add(ChoiceShown(def.choiceNames[k]));
      break;
    }
    case Kind::MoreShadows:
      add(Tr("Off"));
      for (int pct : kShadowPcts) add(Fmt("%d%%", pct));
      break;
    case Kind::ShinyOdds:
      for (int k = 0; k < xd::shiny::kOddsCount; k++) add(xd::shiny::kOdds[k].name);
      break;
    case Kind::ModChoice:
      for (const engine::mods::ChoiceOption& o : s.defaults.mods[r.mod].choices[r.sw].def.options) add(o.label);
      break;
    default:
      variants.push_back(base);
      break;
    }
    for (size_t v = 0; v < variants.size(); v++) {
      for (int sel = 0; sel < 2; sel++) {
        run("newgame row " + std::to_string(i) + " [" + base.label + "] = '" + variants[v].value + "' sel" + std::to_string(sel),
            [&] { kit::StageRow(dl, sc, variants[v], 87.f, sel != 0, false); });
      }
    }
    {
      const std::string d = RowInfo(r);
      const int pages = std::max(1, (kit::LinesOf(d, 530.f, 1.f, 0) + 1) / 2);
      if (r.kind == Kind::MoreShadows) {
        for (const std::string& f : {Fmt(Tr("%d%%: %d Pokemon of trainers become Shadow Pokemon (no species twice)."), 100, 203)}) {
          const int p1 = std::max(1, (kit::LinesOf(f, 530.f, 1.f, 0) + 1) / 2);
          if (p1 > 1) std::fprintf(stderr, "[textfit] MORE SHADOWS TEXT SPILLS ONTO %d PAGES: %s\n", p1, f.c_str());
        }
      }
      for (int pg = 0; pg < pages; pg++) run("newgame row " + std::to_string(i) + " desc page " + std::to_string(pg), [&] { kit::StageDesc(dl, sc, d, 0.f, pg); });
    }
  }
  for (const char* t : {"NEW GAME", "RULE SET", "POKEMON", "LOOKS"}) {
    run(std::string("newgame plate ") + t, [&] { kit::TextC(dl, sc, kit::kStageX0, 28.f, kit::kStageX1 - kit::kStageX0, Tr(t), kit::kText, 1.f, 1); });
  }
  for (int view : {rp::kRuleSet, rp::kPokemon, rp::kLooks}) {
    for (int cur = 0; cur < 12; cur++) {
      rp::vCur = cur;
      std::vector<kit::NRow> rows;
      std::string desc, title;
      if (!ViewRows(view, rows, desc, title)) continue;
      if (cur >= static_cast<int>(rows.size())) break;
      bool marks = false;
      for (const kit::NRow& n : rows) marks = marks || n.mark;
      for (size_t k = 0; k < rows.size(); k++) {
        for (int sel = 0; sel < 2; sel++) {
          if (cur != 0 && sel == 0) continue;
          run("newgame view " + std::to_string(view) + " row " + std::to_string(k) + " [" + rows[k].label + "] sel" + std::to_string(sel),
              [&] { kit::StageRow(dl, sc, rows[k], 87.f, sel != 0, marks); });
        }
      }
      run("newgame view " + std::to_string(view) + " desc " + std::to_string(cur), [&] { kit::StageDesc(dl, sc, desc, 0.f, 0); });
    }
  }
}

int ActRow(SRow r, bool left, bool right, bool a, bool& close) {
  int event = 0;
  switch (r.kind) {
  case Kind::Engine:
    if (left || right || a) {
      SetEngine(s.engine == engine::playthrough::Engine::Faithful ? engine::playthrough::Engine::Enhanced
                                                                  : engine::playthrough::Engine::Faithful);
      event = kSoundMove;
    }
    break;
  case Kind::RuleSet:
    if (a) { s.view = rp::kRuleSet; rp::vCur = 0; event = kSoundChoose; }
    else if (left || right) {
      const std::vector<std::string> ids = rp::RuleSetIds();
      size_t at = std::find(ids.begin(), ids.end(), s.choice.ruleSet) - ids.begin();
      for (size_t k = 1; k < ids.size(); k++) {
        const std::string& id = ids[(at + (left ? ids.size() - k : k)) % ids.size()];
        const auto* rs = xd::rulesets::Registry().FindRuleSet(id);
        if (rs != nullptr && rs->available && (id == "xd" || rp::RulesReady())) { rp::SetRuleSet(id); break; }
      }
      event = kSoundMove;
    }
    break;
  case Kind::Pokemon:
    if (a) { s.view = rp::kPokemon; rp::vCur = rp::TopGen() - 3; event = kSoundChoose; }
    else if (left || right) { rp::SetGens(rp::NextTop(left)); event = kSoundMove; }
    break;
  case Kind::Looks:
    if (a) { s.view = rp::kLooks; rp::vCur = 0; event = kSoundChoose; }
    else if (left || right) {
      const std::string cur = rp::StyleOf(s.choice.looks);
      int at = 0;
      for (int k = 0; k < 4; k++) if (cur == rp::kStyles[k]) at = k;
      rp::SetStyle(rp::kStyles[(at + (left ? 3 : 1)) % 4]);
      event = kSoundMove;
    }
    break;
  case Kind::Timer:
    if (left || right || a) {
      const int n = xd::speedrun::RowCount(r.sw);
      s.timer[r.sw] = (s.timer[r.sw] + (left ? n - 1 : 1)) % n;
      event = kSoundMove;
    }
    break;
  case Kind::Setting:
    if (left || right || a) {
      sPage.changed = false;
      if (TwoChoices(*r.setting) && (left || right)) Choose(*r.setting);
      else Change(*r.setting, left ? -1 : +1);
      s.settingsChanged |= sPage.changed;
      event = kSoundMove;
    }
    break;
  case Kind::Mod:
    if ((left || right || a) && xd::xg::Off(xd::xg::Feature::Mods) == nullptr) {
      bool& on = s.defaults.mods[r.mod].on;
      on = !on;
      if (!s.defaults.mods[r.mod].choices.empty()) BuildRows();
      event = kSoundMove;
    }
    break;
  case Kind::ModChoice:
    if (left || right || a) {
      xd::pt::ChoiceState& c = s.defaults.mods[r.mod].choices[r.sw];
      const int n = static_cast<int>(c.def.options.size());
      int at = 0;
      for (int k = 0; k < n; k++) {
        if (c.def.options[k].value == c.value) at = k;
      }
      for (int step = 0; step < n; step++) {
        at = (at + (left ? n - 1 : 1)) % n;
        if (c.offered[at]) break;
      }
      c.value = c.def.options[at].value;
      event = kSoundMove;
    }
    break;
  case Kind::Randomizer:
    if ((left || right || a) && xd::xg::Off(xd::xg::Feature::Randomizer) == nullptr) {
      SetRandomizerStyle(a ? (s.rStyle == 0 ? 2 : 0) : (s.rStyle + (left ? 4 : 1)) % 5);
      BuildRows();
      event = kSoundMove;
    }
    break;
  case Kind::MoreShadows:
    if (left || right || a) {
      const int top = static_cast<int>(sizeof kShadowPcts / sizeof kShadowPcts[0]);
      int at = 0;
      if (s.moreShadows >= 5) {
        for (int k = 0; k < top; k++) if (kShadowPcts[k] == s.moreShadowsPct) at = k + 1;
      }
      const int to = a ? (at == 0 ? 1 : 0) : (at + (left ? top : 1)) % (top + 1);
      s.moreShadowsNote.clear();
      if (to != 0 && s.moreShadowsSeed == 0) s.moreShadowsSeed = NewSeed() % 1000000000000ull + 1;
      s.moreShadows = to == 0 ? 0 : 7;
      s.moreShadowsPct = to == 0 ? 0 : kShadowPcts[to - 1];
      event = kSoundMove;
    }
    break;
  case Kind::RandomizerSwitch:
    if (left || right || a) {
      const auto& schema = xd::randomizer::GetSchema();
      const auto& def = schema.switches[r.sw];
      const uint32_t n2 = def.Choices(), v = std::min(CodeSettings(s.rCode).Get(schema, def.id), n2 - 1);
      const uint32_t to = NextShownChoice(def.id, v, n2, left);
      SetRandomizerSwitch(r.sw, to);
      s.rStyle = StyleIndexOf(CodeSettings(s.rCode));
      BuildRows();
      event = kSoundMove;
    }
    break;
  case Kind::Challenges:
    if (left || right || a) {
      const bool blocked = !RuleBlockedWhy(xd::challenges::Rules()[r.sw].id).empty();
      if (blocked) break;
      const bool on = !s.rules[r.sw];
      if (on && NeededOff(r.sw) != nullptr) break;
      SetRule(r.sw, on);
      if (std::strcmp(xd::challenges::Rules()[r.sw].id, "level_cap") == 0) BuildRows();
      event = kSoundMove;
    }
    break;
  case Kind::Starter:
    if ((left || right || a) && StarterBlockedWhy().empty()) {
      s.starterChoose = 1 - s.starterChoose;
      BuildRows();
      event = kSoundMove;
    }
    break;
  case Kind::StarterTwo:
    if ((left || right || a) && StarterBlockedWhy().empty()) {
      s.starterTwo = 1 - s.starterTwo;
      event = kSoundMove;
    }
    break;
  case Kind::ShadowLines:
    if (left || right || a) {
      s.shadowLines = 1 - s.shadowLines;
      event = kSoundMove;
    }
    break;
  case Kind::ExpShare:
    if (left || right || a) {
      s.expShare = 1 - s.expShare;
      event = kSoundMove;
    }
    break;
  case Kind::PcBoxes:
    if (left || right || a) {
      const int up = a ? (s.pcBoxes >= 32 ? 8 : (s.pcBoxes / 8 + 1) * 8) : left ? s.pcBoxes - 1 : s.pcBoxes + 1;
      s.pcBoxes = std::clamp(up, 8, 32);
      event = kSoundMove;
    }
    break;
  case Kind::ShinyOdds:
    if (left || right || a) {
      s.shinyOdds = (s.shinyOdds + (left ? xd::shiny::kOddsCount - 1 : 1)) % xd::shiny::kOddsCount;
      event = kSoundMove;
    }
    break;
  case Kind::ShinyShadow:
  case Kind::ShinyGift:
  case Kind::ShinySpot:
    if (left || right || a) {
      const int bit = r.kind == Kind::ShinyShadow ? xd::shiny::kUnlockShadow
                      : r.kind == Kind::ShinyGift ? xd::shiny::kUnlockGifts : xd::shiny::kUnlockSpots;
      const bool on = (s.shinyUnlock & bit) == 0;
      s.shinyUnlock = on ? (s.shinyUnlock | bit) : (s.shinyUnlock & ~bit);
      event = kSoundMove;
    }
    break;
  case Kind::RandomizerCode:
    if (left || right || a) {
      NewRandomizerSeed();
      event = kSoundMove;
    }
    break;
  case Kind::RandomizerPaste:
    if (a) {
      PasteRandomizerCode();
      BuildRows();
      event = kSoundMove;
    }
    break;
  case Kind::Original:
    if (a) s.original = close = true;
    break;
  case Kind::Start:
    if (a) close = true;
    break;
  default: break;
  }
  return event;
}

bool Frame(void*, const PortMenuInput* in) {
  kit::DescInput(in, true);
  if (s.view != 0) {
    const int ev = rp::FrameView(in);
    if (ev != 0) PlayMenuSound(kTitleMenu, ev);
    const auto now2 = std::chrono::steady_clock::now();
    float dt2 = s.last.time_since_epoch().count() == 0 ? 1.f / 60.f : std::chrono::duration<float>(now2 - s.last).count();
    s.last = now2;
    s.age += std::clamp(dt2, 0.f, 0.1f);
    if (PreviewOn()) DrawNative(port_imgui::Foreground(), std::clamp(dt2, 0.f, 0.1f));
    else rp::DrawView(port_imgui::Foreground());
    return true;
  }
  const int n = static_cast<int>(s.rows.size());
  int event = 0;
  const int before = s.cursor;
  if (in->repeat & PAD_BUTTON_UP) s.cursor = (s.cursor + n - 1) % n;
  if (in->repeat & PAD_BUTTON_DOWN) s.cursor = (s.cursor + 1) % n;
  if (s.cursor != before) event = kSoundMove;
  SRow& r = s.rows[s.cursor];
  const bool left = (in->repeat & PAD_BUTTON_LEFT) != 0, right = (in->repeat & PAD_BUTTON_RIGHT) != 0;
  const bool a = (in->pressed & PAD_BUTTON_A) != 0;
  bool close = false;
  auto rowText = [](const SRow& row) {
    std::string l, rt, v;
    int set = -1;
    RowValues(row, l, rt, v, set);
    return set >= 0 ? (set == 0 ? "[" + l + "] " + rt : l + " [" + rt + "]") : v;
  };
  static const bool rowLog = std::getenv("XD_NEWGAME_ROW_LOG") != nullptr;
  const std::string rowBefore = rowLog && (left || right || a) ? rowText(r) : std::string(), rowName = rowLog ? RowLabel(r) : std::string();
  if (const int ev = ActRow(r, left, right, a, close); ev != 0) event = ev;
  if (rowLog && (left || right || a)) {
    const std::string after = rowText(s.rows[std::min<size_t>(s.cursor, s.rows.size() - 1)]);
    std::fprintf(stderr, "[newgame row] %s %s: \"%s\" -> \"%s\"%s\n", rowName.c_str(), a ? "A" : left ? "left" : "right", rowBefore.c_str(), after.c_str(), rowBefore == after ? " (UNCHANGED)" : "");
  }
  if (in->pressed & PAD_BUTTON_START) close = true;
  if (!close && (in->pressed & PAD_BUTTON_B)) { s.back = close = true; event = kSoundBack; }
  else if (close) event = kSoundChoose;
  if (event != 0) PlayMenuSound(kTitleMenu, event);
  if (close) return false;
  const auto now = std::chrono::steady_clock::now();
  float dt = s.last.time_since_epoch().count() == 0 ? 1.f / 60.f : std::chrono::duration<float>(now - s.last).count();
  s.last = now;
  dt = std::clamp(dt, 0.f, 0.1f);
  s.titleTimer = std::fmod(s.titleTimer + dt, 1.f);
  s.age += dt;
  if (!ItemPicture(kOptMenu, kOptPanel).ok) {
    ImDrawList* dl = port_imgui::Foreground();
    FillWindow(dl, IM_COL32(0, 0, 0, 230));
    const Screen sc = ScreenNow();
    const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
    for (int i = 0; i < n; i++) {
      DrawText(dl, sc, 80.f, 60.f + 30.f * i, ((i == s.cursor ? "> " : "  ") + RowLabel(s.rows[i])).c_str(), white);
    }
    return true;
  }
  Draw(port_imgui::Foreground(), dt);
  return true;
}

const PortMenuPage kSetupPage{"new game setup", Open, Frame, Close, nullptr};

#include "newgame_real.inc"

constexpr s32 kMsgMenu = 0x33, kYesNoMenu = 0x35;
constexpr int kMsgFrameFirst = 36, kMsgFrameLast = 44, kYesNoFrameFirst = 66, kYesNoFrameLast = 74;
constexpr float kYesNoX = 60.f, kYesNoY = 166.f;
int qCursor = 1;
bool qCarryOn = false;
float qAge = 0.f;
std::chrono::steady_clock::time_point qLast{};
void QOpen(void*) { qCursor = 1, qCarryOn = false, qAge = 0.f, qLast = {}; }
void QClose(void*) { xd::pt::ContinueAnswer(qCarryOn); }

bool DrawFrame(ImDrawList* dl, const Screen& sc, s32 menu, int first, int last, float dx, float dy) {
  for (int i = first; i <= last; i++) {
    if (!ItemPicture(menu, i).ok) return false;
  }
  for (int i = first; i <= last; i++) {
    ItemPic p = ItemPicture(menu, i);
    p.shot.sp.x = static_cast<s16>(p.shot.sp.x + dx), p.shot.sp.y = static_cast<s16>(p.shot.sp.y + dy);
    DrawSprite(dl, sc, p.shot, 0.f);
  }
  return true;
}

std::vector<std::string> QuestionLines(float& scale, float& pitch) {
  const std::vector<std::string>& problems = xd::pt::ContinueProblems();
  const float room = 520.f;
  for (size_t keep = problems.size();; keep--) {
    std::string list;
    for (size_t i = 0; i < keep; i++) list += (i > 0 ? "; " : "") + problems[i];
    if (keep < problems.size()) {
      const int more = static_cast<int>(problems.size() - keep);
      list += keep > 0 ? "; " + Fmt(Tr("and %d more"), more) : Fmt(Tr("%d more"), more);
    }
    const std::string text = Fmt(Tr("This save was started with mods that are missing or changed: %s. Carry on without them? (It can "
                                    "change the game.)"),
                                 list.c_str());
    scale = 1.f, pitch = 28.f;
    std::vector<std::string> lines = Wrap(text, room);
    if (lines.size() <= 4) return lines;
    scale = 0.8f, pitch = 23.f;
    lines = Wrap(text, room / scale);
    if (lines.size() <= 5 || keep == 0) {
      lines.resize(std::min<size_t>(lines.size(), 5));
      return lines;
    }
  }
}

bool QFrame(void*, const PortMenuInput* in) {
  if (in->pressed & (PAD_BUTTON_UP | PAD_BUTTON_DOWN)) {
    qCursor ^= 1;
    PlayMenuSound(kTitleMenu, kSoundMove);
  }
  if (in->pressed & PAD_BUTTON_B) {
    PlayMenuSound(kTitleMenu, kSoundBack);
    return false;
  }
  if (in->pressed & PAD_BUTTON_A) {
    qCarryOn = qCursor == 0;
    PlayMenuSound(kTitleMenu, kSoundChoose);
    return false;
  }
  const auto now = std::chrono::steady_clock::now();
  qAge += qLast.time_since_epoch().count() == 0 ? 0.f : std::clamp(std::chrono::duration<float>(now - qLast).count(), 0.f, 0.1f);
  qLast = now;
  ImDrawList* dl = port_imgui::Foreground();
  const Screen sc = ScreenNow();
  FillWindow(dl, IM_COL32(0, 0, 0, 120));
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  const UseFont font(0);
  if (!DrawFrame(dl, sc, kMsgMenu, kMsgFrameFirst, kMsgFrameLast, 0.f, 0.f)) {
    dl->AddRectFilled(sc.At(27.f, 290.f), sc.At(613.f, 440.f), IM_COL32(26, 26, 26, 250), 8.f * sc.s);
  }
  float scale = 1.f, pitch = 28.f;
  const std::vector<std::string> lines = QuestionLines(scale, pitch);
  for (size_t i = 0; i < lines.size(); i++) {
    DrawText(dl, sc, 52.f, 307.f + pitch * static_cast<float>(i), lines[i].c_str(), white, 1.f, scale);
  }
  if (!DrawFrame(dl, sc, kYesNoMenu, kYesNoFrameFirst, kYesNoFrameLast, kYesNoX, kYesNoY)) {
    dl->AddRectFilled(sc.At(kYesNoX, kYesNoY), sc.At(kYesNoX + 159.f, kYesNoY + 89.f), IM_COL32(26, 26, 26, 250), 8.f * sc.s);
  }
  const char* const answers[2] = {Tr("YES"), Tr("NO")};
  for (int i = 0; i < 2; i++) {
    const float rowY = kYesNoY + (i == 0 ? 10.f : 47.f);
    if (i == qCursor) {
      const float pulse = 0.75f + 0.25f * std::cos(qAge * 6.28f);
      dl->AddRect(sc.At(kYesNoX + 21.f, rowY), sc.At(kYesNoX + 138.f, rowY + 28.f),
                  IM_COL32(0xA8, 0xA8, 0xA8, static_cast<int>(255.f * pulse)), 14.f * sc.s, 0, 1.5f * sc.s);
      const ImVec2 c = sc.At(kYesNoX + 37.f, rowY + 14.f);
      dl->AddCircleFilled(c, 8.5f * sc.s, IM_COL32(0xD8, 0x18, 0x20, 255), 24);
      const ImVec2 pts[3] = {ImVec2(c.x - 2.5f * sc.s, c.y - 5.f * sc.s), ImVec2(c.x + 3.f * sc.s, c.y),
                             ImVec2(c.x - 2.5f * sc.s, c.y + 5.f * sc.s)};
      dl->AddPolyline(pts, 3, IM_COL32(0x18, 0x18, 0x18, 255), 0, 2.6f * sc.s);
    }
    DrawText(dl, sc, kYesNoX + 52.f, rowY + 5.f + std::floor((22.f - static_cast<float>(sFontW + 1)) / 2.f), answers[i], white);
  }
  return true;
}
const PortMenuPage kQuestionPage{"continue question", QOpen, QFrame, QClose, nullptr};

std::vector<std::string> ePages;
int ePage = 0, eCursor = 0, eAnswer = 0;
float eAge = 0.f;
std::chrono::steady_clock::time_point eLast{};
const char* kEngineChoices[2] = {"Keep Faithful", "Switch to Enhanced"};

void EOpen(void*) {
  ePage = 0, eCursor = 0, eAnswer = 0, eAge = 0.f, eLast = {};
  if (xd::pt::EngineQuestionSave() == engine::playthrough::Engine::Faithful) {
    kEngineChoices[0] = Tr("Keep Faithful"), kEngineChoices[1] = Tr("Switch to Enhanced");
    ePages = {
        Tr("This save is Faithful, but your settings are Enhanced."),
        Tr("Keep it Faithful, or switch it to Enhanced?"),
    };
  } else {
    kEngineChoices[0] = Tr("Keep Enhanced"), kEngineChoices[1] = Tr("Switch to Faithful");
    ePages = {
        Tr("This save is Enhanced, but your settings are Original."),
        Tr("Keep it Enhanced, or switch it to Faithful?"),
    };
  }
}
void EClose(void*) { xd::pt::EngineAnswer(eAnswer); }

std::vector<std::string> PageLines(const std::string& text, float& scale, float& pitch) {
  const float room = 520.f;
  scale = 1.f, pitch = 28.f;
  std::vector<std::string> lines = Wrap(text, room);
  if (lines.size() <= 4) return lines;
  scale = 0.8f, pitch = 23.f;
  lines = Wrap(text, room / scale);
  if (lines.size() > 5) {
    scale = 0.7f, pitch = 19.f;
    lines = Wrap(text, room / scale);
    lines.resize(std::min<size_t>(lines.size(), 6));
  }
  return lines;
}

bool DrawFrameWide(ImDrawList* dl, const Screen& sc, s32 menu, int first, int last, float dx, float dy, float extra) {
  int minX = INT_MAX, maxX = INT_MIN;
  for (int i = first; i <= last; i++) {
    const ItemPic p = ItemPicture(menu, i);
    if (!p.ok) return false;
    minX = std::min<int>(minX, p.shot.sp.x), maxX = std::max<int>(maxX, p.shot.sp.x);
  }
  for (int i = first; i <= last; i++) {
    ItemPic p = ItemPicture(menu, i);
    const int x = p.shot.sp.x;
    float stretch = 0.f;
    if (x == maxX && maxX != minX) p.shot.sp.x = static_cast<s16>(x + extra);
    else if (x != minX) stretch = static_cast<float>(std::abs(p.shot.sp.w)) + extra;
    p.shot.sp.x = static_cast<s16>(p.shot.sp.x + dx), p.shot.sp.y = static_cast<s16>(p.shot.sp.y + dy);
    DrawSprite(dl, sc, p.shot, 0.f, nullptr, stretch);
  }
  return true;
}

bool EFrame(void*, const PortMenuInput* in) {
  bool choice = ePage + 1 >= static_cast<int>(ePages.size());
  if (in->pressed & PAD_BUTTON_B) {
    PlayMenuSound(kTitleMenu, kSoundBack);
    return false;
  }
  if (choice && (in->pressed & (PAD_BUTTON_UP | PAD_BUTTON_DOWN))) {
    eCursor ^= 1;
    PlayMenuSound(kTitleMenu, kSoundMove);
  }
  if (in->pressed & PAD_BUTTON_A) {
    if (choice) {
      eAnswer = eCursor == 0 ? 1 : 2;
      PlayMenuSound(kTitleMenu, kSoundChoose);
      return false;
    }
    ePage++;
    choice = ePage + 1 >= static_cast<int>(ePages.size());
    PlayMenuSound(kTitleMenu, kSoundMove);
  }
  const auto now = std::chrono::steady_clock::now();
  eAge += eLast.time_since_epoch().count() == 0 ? 0.f : std::clamp(std::chrono::duration<float>(now - eLast).count(), 0.f, 0.1f);
  eLast = now;
  ImDrawList* dl = port_imgui::Foreground();
  const Screen sc = ScreenNow();
  FillWindow(dl, IM_COL32(0, 0, 0, 120));
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  const UseFont font(0);
  if (!DrawFrame(dl, sc, kMsgMenu, kMsgFrameFirst, kMsgFrameLast, 0.f, 0.f)) {
    dl->AddRectFilled(sc.At(27.f, 290.f), sc.At(613.f, 440.f), IM_COL32(26, 26, 26, 250), 8.f * sc.s);
  }
  float scale = 1.f, pitch = 28.f;
  const std::vector<std::string> lines = PageLines(ePages[ePage], scale, pitch);
  for (size_t i = 0; i < lines.size(); i++) {
    DrawText(dl, sc, 52.f, 307.f + pitch * static_cast<float>(i), lines[i].c_str(), white, 1.f, scale);
  }
  const float pulse = 0.75f + 0.25f * std::cos(eAge * 6.28f);
  if (!choice) {
    const float by = 421.f + 2.f * std::sin(eAge * 6.28f);
    dl->AddTriangleFilled(sc.At(578.f, by), sc.At(592.f, by), sc.At(585.f, by + 8.f), IM_COL32(0xF0, 0xF0, 0xF0, 255));
    return true;
  }
  float textW = 0.f;
  for (const char* c : kEngineChoices) textW = std::max(textW, static_cast<float>(TextWidth(c)));
  const float extra = std::max(0.f, std::ceil(textW) - 64.f);
  if (!DrawFrameWide(dl, sc, kYesNoMenu, kYesNoFrameFirst, kYesNoFrameLast, kYesNoX, kYesNoY, extra)) {
    dl->AddRectFilled(sc.At(kYesNoX, kYesNoY), sc.At(kYesNoX + 159.f + extra, kYesNoY + 89.f), IM_COL32(26, 26, 26, 250), 8.f * sc.s);
  }
  for (int i = 0; i < 2; i++) {
    const float rowY = kYesNoY + (i == 0 ? 10.f : 47.f);
    if (i == eCursor) {
      dl->AddRect(sc.At(kYesNoX + 21.f, rowY), sc.At(kYesNoX + 138.f + extra, rowY + 28.f),
                  IM_COL32(0xA8, 0xA8, 0xA8, static_cast<int>(255.f * pulse)), 14.f * sc.s, 0, 1.5f * sc.s);
      const ImVec2 c = sc.At(kYesNoX + 37.f, rowY + 14.f);
      dl->AddCircleFilled(c, 8.5f * sc.s, IM_COL32(0xD8, 0x18, 0x20, 255), 24);
      const ImVec2 pts[3] = {ImVec2(c.x - 2.5f * sc.s, c.y - 5.f * sc.s), ImVec2(c.x + 3.f * sc.s, c.y),
                             ImVec2(c.x - 2.5f * sc.s, c.y + 5.f * sc.s)};
      dl->AddPolyline(pts, 3, IM_COL32(0x18, 0x18, 0x18, 255), 0, 2.6f * sc.s);
    }
    DrawText(dl, sc, kYesNoX + 52.f, rowY + 5.f + std::floor((22.f - static_cast<float>(sFontW + 1)) / 2.f), kEngineChoices[i], white);
  }
  return true;
}
const PortMenuPage kEnginePage{"faithful or enhanced", EOpen, EFrame, EClose, nullptr};

namespace sk {
int cursor = 0;
float age = 0.f;
std::chrono::steady_clock::time_point last{};
std::vector<std::string> names;
void Open(void*) {
  cursor = 0, age = 0.f, last = {};
  names.clear();
  const xd::randomizer::StarterPlan& plan = xd::starter::Plan();
  for (uint32_t k = 0; k < plan.count; k++) names.push_back(xd::starter::SpeciesName(plan.species[k]));
}
bool Frame(void*, const PortMenuInput* in) {
  const int n = static_cast<int>(names.size());
  if (n == 0) return false;
  if (in->repeat & PAD_BUTTON_UP) {
    cursor = (cursor + n - 1) % n;
    PlayMenuSound(kTitleMenu, kSoundMove);
  } else if (in->repeat & PAD_BUTTON_DOWN) {
    cursor = (cursor + 1) % n;
    PlayMenuSound(kTitleMenu, kSoundMove);
  }
  if (in->pressed & PAD_BUTTON_A) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    xd::starter::Choose(cursor);
    return false;
  }
  const auto now = std::chrono::steady_clock::now();
  age += last.time_since_epoch().count() == 0 ? 0.f : std::clamp(std::chrono::duration<float>(now - last).count(), 0.f, 0.1f);
  last = now;
  ImDrawList* dl = port_imgui::Foreground();
  const Screen sc = ScreenNow();
  FillWindow(dl, IM_COL32(0, 0, 0, 120));
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  const UseFont font(0);
  if (!DrawFrame(dl, sc, kMsgMenu, kMsgFrameFirst, kMsgFrameLast, 0.f, 0.f)) {
    dl->AddRectFilled(sc.At(27.f, 290.f), sc.At(613.f, 440.f), IM_COL32(26, 26, 26, 250), 8.f * sc.s);
  }
  const std::vector<std::string> lines = Wrap(Tr("Your partner Pokemon is not Eevee this time. Choose one of these three to start with."), 520.f);
  for (size_t i = 0; i < std::min<size_t>(lines.size(), 4); i++) {
    DrawText(dl, sc, 52.f, 307.f + 28.f * static_cast<float>(i), lines[i].c_str(), white);
  }
  const float boxX = 190.f, boxY = 86.f, boxW = 260.f, rowH = 38.f;
  const float boxH = rowH * static_cast<float>(n) + 22.f;
  if (!kit::Nine(dl, sc, kYesNoMenu, kYesNoFrameFirst, kYesNoFrameLast, boxX, boxY, boxX + boxW, boxY + boxH)) kit::Window(dl, sc, boxX, boxY, boxX + boxW, boxY + boxH);
  for (int i = 0; i < n; i++) {
    const float rowY = boxY + 11.f + rowH * static_cast<float>(i);
    if (i == cursor) {
      kit::Oval(dl, sc, boxX + 18.f, rowY + 3.f, boxW - 36.f, true);
      kit::Cursor(dl, sc, boxX + 34.f, rowY + 15.f);
    }
    kit::Text(dl, sc, boxX + 52.f, rowY + 4.f, names[i], i == cursor ? kit::kText : kit::kSoft, 1.f, boxW - 80.f, 1);
  }
  (void)age;
  return true;
}
const PortMenuPage kPage{"starter choice", Open, Frame, nullptr, nullptr};
}

#include "starter_page.inc"

std::string ruleText;
bool RuleFrame(void*, const PortMenuInput* in) {
  if (in->pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) return false;
  ImDrawList* dl = port_imgui::Foreground();
  const Screen sc = ScreenNow();
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  const UseFont font(0);
  if (!DrawFrame(dl, sc, kMsgMenu, kMsgFrameFirst, kMsgFrameLast, 0.f, 0.f)) {
    dl->AddRectFilled(sc.At(27.f, 290.f), sc.At(613.f, 440.f), IM_COL32(26, 26, 26, 250), 8.f * sc.s);
  }
  const std::vector<std::string> lines = Wrap(ruleText, 520.f);
  for (size_t i = 0; i < std::min<size_t>(lines.size(), 4); i++) {
    DrawText(dl, sc, 52.f, 307.f + 28.f * static_cast<float>(i), lines[i].c_str(), white);
  }
  return true;
}
const PortMenuPage kRulePage{"challenge rule", nullptr, RuleFrame, nullptr, nullptr};

std::string noteText;
std::chrono::steady_clock::time_point noteUntil{};
void DrawNote() {
  if (noteText.empty() || std::chrono::steady_clock::now() > noteUntil) return;
  ImDrawList* dl = port_imgui::Foreground();
  const Screen sc = ScreenNow();
  if (PreviewOn()) {
    std::vector<std::string> lines;
    {
      const UseFont f(0);
      lines = Wrap(noteText, 540.f);
    }
    const size_t shown = std::min<size_t>(lines.size(), 5);
    const float extra = 33.f * static_cast<float>(shown > 3 ? shown - 3 : 0);
    kit::MessageWindow(dl, sc, 27.f, 316.f - extra, 613.f, 440.f);
    for (size_t i = 0; i < shown; i++) kit::Text(dl, sc, 52.f, 331.f - extra + 33.f * static_cast<float>(i), lines[i], kit::kText, 1.f, 0.f, 0);
    return;
  }
  const UseFont font(0);
  const std::vector<std::string> lines = Wrap(noteText, 500.f / 0.85f);
  const float h = 16.f + 18.f * static_cast<float>(lines.size());
  kit::Window(dl, sc, 44.f, 440.f - h, 596.f, 452.f);
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  for (size_t i = 0; i < lines.size(); i++) DrawText(dl, sc, 44.f + kit::kInset + 4.f, 448.f - h + 18.f * i, lines[i].c_str(), white, 0.85f, 0.85f);
}

bool NoteFrame(void*, const PortMenuInput* in) {
  if (in->pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) return false;
  if (noteText.empty()) noteText = Fmt(Tr("%s not found: the next source in this playthrough's list shows instead."), Tr("Ultra Sun / Ultra Moon"));
  noteUntil = std::chrono::steady_clock::now() + std::chrono::seconds(5);
  DrawNote();
  return true;
}
const PortMenuPage kNotePage{"continue note", nullptr, NoteFrame, nullptr, nullptr};

}

namespace pn {
std::mutex lock;
std::string title, sub;
int style = 0;
uint32_t startFlip = 0, holdFrames = 0;
bool on = false;
constexpr uint32_t kIn = 9, kOut = 12;

void Show(const std::string& t, const std::string& s2, int st, float seconds, float delay) {
  std::lock_guard<std::mutex> g(lock);
  title = t, sub = s2, style = st;
  startFlip = PortVI_GetFlipCount() + static_cast<uint32_t>(std::max(0.f, delay) * 30.f);
  holdFrames = static_cast<uint32_t>(std::clamp(seconds, 0.5f, 20.f) * 30.f);
  on = true;
}

void Draw() {
  std::string t, s2;
  int st;
  uint32_t start, hold;
  {
    std::lock_guard<std::mutex> g(lock);
    if (!on) return;
    t = title, s2 = sub, st = style, start = startFlip, hold = holdFrames;
  }
  const uint32_t now = PortVI_GetFlipCount();
  if (now < start) return;
  const uint32_t k = now - start;
  if (k >= kIn + hold + kOut) {
    std::lock_guard<std::mutex> g(lock);
    if (startFlip == start) on = false;
    return;
  }
  float in = k < kIn ? static_cast<float>(k) / kIn : 1.f;
  in = 1.f - (1.f - in) * (1.f - in);
  const float out = k < kIn + hold ? 1.f : 1.f - static_cast<float>(k - kIn - hold) / kOut;
  const float f = std::clamp(in * out, 0.f, 1.f);
  const uint8_t a = static_cast<uint8_t>(255.f * f);
  const float slide = -18.f * (1.f - in);
  ImDrawList* dl = ImGui::GetForegroundDrawList();
  const Screen sc = ScreenNow();
  const uint8_t white[4] = {kit::kText[0], kit::kText[1], kit::kText[2], a};
  const uint8_t gold[4] = {kit::kGold[0], kit::kGold[1], kit::kGold[2], a};
  if (st == 2) {
    float l, r;
    kit::WideSpan(sc, l, r);
    const float tw = kit::Width(t, 1.f, 1), sw = s2.empty() ? 0.f : kit::Width(s2, 1.f, 1);
    const float x0 = 44.f + slide, y = 30.f, h = 36.f;
    const float x1 = x0 + tw + (s2.empty() ? 0.f : 28.f + sw) + 54.f;
    const float l0 = l - 4.f;
    if (ItemPicture(kOptMenu, kOptHeader).ok) {
      DrawItem(dl, sc, kOptHeader, l0, y, x1 - l0, h, a);
    } else {
      dl->AddRectFilled(sc.At(l0, y), sc.At(x1, y + h), IM_COL32(0, 0, 0, a));
      dl->AddLine(sc.At(l0, y + 2.f), sc.At(x1, y + 2.f), IM_COL32(0xD0, 0xD0, 0xD0, a), 1.f * sc.s);
      dl->AddLine(sc.At(l0, y + h - 3.f), sc.At(x1, y + h - 3.f), IM_COL32(0xD0, 0xD0, 0xD0, a), 1.f * sc.s);
    }
    float ty;
    {
      const UseFont uf(1);
      ty = y + 8.f + std::floor((22.f - static_cast<float>(sFontW + 1)) / 2.f);
    }
    kit::Text(dl, sc, x0, ty, t, white, 1.f, 0.f, 1);
    if (!s2.empty()) kit::Text(dl, sc, x0 + tw + 28.f, ty, s2, gold, 1.f, 0.f, 1);
    return;
  }
  const float tw = kit::Width(t, 1.f, 1), sw = s2.empty() ? 0.f : kit::Width(s2, st == 1 ? 0.9f : 0.85f, st == 1 ? 0 : 1);
  const float x0 = 30.f + slide, y0 = 28.f;
  if (st == 1) {
    const float x1 = x0 + std::max(tw, sw) + 2.f * kit::kInset + 14.f, y1 = y0 + (s2.empty() ? 40.f : 66.f);
    kit::Window(dl, sc, x0, y0, x1, y1, false, a);
    kit::Text(dl, sc, x0 + kit::kInset + 6.f, y0 + 10.f, t, gold, 1.f, 0.f, 1);
    if (!s2.empty()) {
      dl->AddLine(sc.At(x0 + kit::kInset, y0 + 35.f), sc.At(x1 - kit::kInset, y0 + 35.f), IM_COL32(0x70, 0x70, 0x74, a), 1.f * sc.s);
      kit::Text(dl, sc, x0 + kit::kInset + 6.f, y0 + 40.f, s2, white, 0.9f, 0.f, 0);
    }
    return;
  }
  const float x1 = x0 + std::max(tw, sw) + 70.f, y1 = y0 + (s2.empty() ? 38.f : 62.f);
  if (!kit::Nine(dl, sc, kit::kMsgMenu, kit::kMsgFirst, kit::kMsgLast, x0, y0, x1, y1, a, 120)) kit::Window(dl, sc, x0, y0, x1, y1, false, a);
  kit::Text(dl, sc, x0 + 30.f, y0 + 9.f, t, white, 1.f, 0.f, 1);
  if (!s2.empty()) kit::Text(dl, sc, x0 + 30.f, y0 + 34.f, s2, gold, 0.85f, 0.f, 1);
}
}

namespace mm {

namespace em = engine::mods;

enum class Kind { Mod, Broken, Choice, Apply, Reload, Exit };
extern "C" const char* PortXD_ModReloadMenu(void);
extern "C" bool PortXD_ModReloadEnabled(void);
struct PRow {
  Kind kind;
  int index = -1;
  int sub = -1;
};

struct State {
  em::ModList list;
  em::ModList original;
  std::vector<em::ModFolder> found;
  std::vector<em::BrokenFolder> broken;
  em::Review review;
  std::string gameId;
  bool worldFixed = false;
  std::vector<std::string> worldIds;
  std::vector<std::string> loaded;
  std::vector<PRow> rows;
  int cursor = 0, first = 0;
  std::vector<float> rowAlpha, rowOff;
  bool held = false;
  float titleTimer = 0.f, age = 0.f;
  std::chrono::steady_clock::time_point last{};
  std::string notice;
  bool haveSetup = false;
  std::map<std::string, std::string> values;
  bool placesWarned = false;
  std::vector<std::pair<std::string, bool>> hidden;
} s;

std::filesystem::path ListFile() { return xd::SettingsFolder() / em::kListFile; }

bool Changed() { return em::FormatModList(s.list) != em::FormatModList(s.original); }

std::string LowerOf(std::string t) {
  for (char& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return t;
}
bool InIds(const std::vector<std::string>& ids, const std::string& id) {
  return std::any_of(ids.begin(), ids.end(), [&](const std::string& x) { return LowerOf(x) == LowerOf(id); });
}

bool ChoiceMod(const em::ReviewRow& row) {
  if (row.mod == nullptr || !row.on || !row.Usable() || row.mod->manifest.choices.empty()) return false;
  const em::Applies a = xd::pt::ModApplies(*row.mod).effective;
  return a == em::Applies::AnyTime || a == em::Applies::Restart;
}
bool ChoiceRow(const em::ReviewRow& row, int c) {
  if (row.mod == nullptr || !row.on || !row.Usable() || c >= static_cast<int>(row.mod->manifest.choices.size())) return false;
  return ChoiceMod(row) || em::ChoiceChangeableLater(row.mod->folder, row.mod->manifest.choices[c]);
}
const em::ChoiceDef& ChoiceOf(const PRow& r) { return s.review.rows[r.index].mod->manifest.choices[r.sub]; }
std::string ChoiceValue(const PRow& r) {
  const em::ChoiceDef& def = ChoiceOf(r);
  const std::string key = LowerOf(s.review.rows[r.index].mod->manifest.id) + "/" + def.id;
  auto it = s.values.find(key);
  if (it == s.values.end()) {
    std::string v = xd::pt::ModChoiceNow(s.review.rows[r.index].mod->manifest.id, def.id);
    if (def.Find(v) == nullptr) v = def.defaultValue;
    it = s.values.emplace(key, v).first;
  }
  return it->second;
}
std::string ChoiceLabel(const PRow& r) {
  const em::ChoiceOption* o = ChoiceOf(r).Find(ChoiceValue(r));
  return o != nullptr ? o->label : ChoiceValue(r);
}
bool ChangeChoice(const PRow& r, int dir) {
  const em::ModFolder& mod = *s.review.rows[r.index].mod;
  const em::ChoiceDef& def = ChoiceOf(r);
  const int n = static_cast<int>(def.options.size());
  int at = 0;
  for (int i = 0; i < n; i++) {
    if (def.options[i].value == ChoiceValue(r)) at = i;
  }
  int pick = -1;
  for (int step = 1; step < n; step++) {
    const int k = ((at + dir * step) % n + n) % n;
    if (em::ChoiceOffered(mod.folder, def, def.options[k])) {
      pick = k;
      break;
    }
  }
  if (pick < 0) {
    s.notice = Tr("There is no other choice to switch to: the files of the others are not on this PC yet (make them with the mod's Make button in the launcher).");
    return false;
  }
  if (xd::PlayerFilesReadOnly()) {
    s.notice = Fmt(Tr("This test run can't change the playthrough: %s"), xd::kPlayerFilesReadOnlyNote);
    return false;
  }
  const em::Manifest& m = mod.manifest;
  std::string error;
  if (!xd::pt::ChangeModChoice({m.id, m.name, m.version, xd::pt::ModApplies(mod).effective, {}}, def.id, def.options[pick].value, error)) {
    s.notice = Fmt(Tr("The choice could not be changed: %s"), error.c_str());
    std::fprintf(stderr, "[mods menu] choice %s/%s not changed: %s\n", m.id.c_str(), def.id.c_str(), error.c_str());
    return false;
  }
  s.values[LowerOf(m.id) + "/" + def.id] = def.options[pick].value;
  s.notice = Fmt(Tr("%s: %s. It is kept with your save now and shows the next time the game starts (CONTINUE or a soft reset)."), def.label.c_str(),
                 def.options[pick].label.c_str());
  std::fprintf(stderr, "[mods menu] %s: choice %s = %s (kept with the save; shows at the next start)\n", m.id.c_str(), def.id.c_str(), def.options[pick].value.c_str());
  return true;
}

void Rebuild() {
  s.placesWarned = false;
  xd::modassets::Context assets;
  assets.assets = xd::SettingsFolder() / L"extra_assets";
  s.review = em::ReviewList(s.list.Active(), s.found, s.gameId, xd::modassets::Checker(assets));
  s.rows.clear();
  for (int i = 0; i < static_cast<int>(s.review.rows.size()); i++) s.rows.push_back({Kind::Mod, i});
  for (int i = 0; i < static_cast<int>(s.broken.size()); i++) s.rows.push_back({Kind::Broken, i});
  if (s.haveSetup) {
    for (int i = 0; i < static_cast<int>(s.review.rows.size()); i++) {
      if (s.review.rows[i].mod == nullptr) continue;
      for (int c = 0; c < static_cast<int>(s.review.rows[i].mod->manifest.choices.size()); c++)
        if (ChoiceRow(s.review.rows[i], c)) s.rows.push_back({Kind::Choice, i, c});
    }
  }
  s.rows.push_back({Kind::Reload});
  s.rows.push_back({Kind::Apply});
  s.rows.push_back({Kind::Exit});
  s.cursor = std::clamp(s.cursor, 0, static_cast<int>(s.rows.size()) - 1);
}

void Open(void*) {
  s = State{};
  const std::filesystem::path modsFolder = xd::SettingsFolder() / L"mods";
  std::vector<em::Message> messages;
  s.found = em::FindMods(modsFolder, messages, s.broken);
  std::vector<std::string> warnings;
  em::ReadModListFile(ListFile(), s.list, warnings);
  const auto hiddenId = [](const std::string& id) { return LowerOf(id) == "battle-revolution-models"; };
  s.found.erase(std::remove_if(s.found.begin(), s.found.end(), [&](const em::ModFolder& f) { return hiddenId(f.manifest.id); }), s.found.end());
  auto& listed = s.list.Active().mods;
  for (const auto& e : listed) {
    if (hiddenId(e.first)) s.hidden.push_back(e);
  }
  listed.erase(std::remove_if(listed.begin(), listed.end(), [&](const auto& e) { return hiddenId(e.first); }), listed.end());
  em::AddNewMods(s.list, s.found);
  s.original = s.list;
  const char* id = PortDisc_GameId();
  s.gameId = em::MakeTarget(id != nullptr ? id : "", xd::xg::Edition());
  s.worldFixed = xd::pt::WorldModsFixed(s.worldIds);
  s.loaded = xd::pt::LoadedModIds();
  s.haveSetup = xd::pt::ModChoiceChangeAvailable();
  Rebuild();
  for (const em::ReviewRow& row : s.review.rows) {
    if (row.mod == nullptr || row.mod->manifest.choices.empty()) continue;
    int shown = 0;
    for (const PRow& r : s.rows) shown += r.kind == Kind::Choice && r.index == static_cast<int>(&row - s.review.rows.data()) ? 1 : 0;
    std::fprintf(stderr, "[mods menu] %s has %zu choice(s): playthrough setup %s, kind %s, on %d, usable %d -> %d choice row(s) shown\n", row.id.c_str(),
                 row.mod->manifest.choices.size(), s.haveSetup ? "there" : "none", em::AppliesId(xd::pt::ModApplies(*row.mod).effective), row.on ? 1 : 0,
                 row.Usable() ? 1 : 0, shown);
    if (!s.haveSetup && row.on && row.Usable()) {
      for (const em::ChoiceDef& c : row.mod->manifest.choices) {
        if (em::ChoiceChangeableLater(row.mod->folder, c)) {
          std::fprintf(stderr, "[mods menu] %s: choice %s has no row yet (no saved playthrough): the mod's text says where it is picked\n", row.id.c_str(), c.id.c_str());
        }
      }
    }
  }
  s.rowAlpha.clear();
  std::fprintf(stderr, "[mods menu] %zu mod(s) in the list \"%s\", %zu folder(s) that can't be used; %zu in use now\n",
               s.list.Active().mods.size(), s.list.active.c_str(), s.broken.size(), s.loaded.size());
}

void Close(void*) {}

void Details(const PRow& r, std::string& summary, std::string& text) {
  const int mods = static_cast<int>(std::count_if(s.review.rows.begin(), s.review.rows.end(),
                                                  [](const em::ReviewRow& e) { return e.on && e.Usable(); }));
  switch (r.kind) {
  case Kind::Mod: {
    const em::ReviewRow& row = s.review.rows[r.index];
    if (row.mod == nullptr) {
      summary = row.id;
      text = row.problems.empty() ? std::string() : row.problems.front();
      return;
    }
    const em::Manifest& m = row.mod->manifest;
    summary = m.name + (m.version.empty() ? "" : "  " + m.version) + (m.author.empty() ? "" : "  " + Fmt(Tr("by %s"), m.author.c_str()));
    if (const std::string tag = em::GameTag(m); !tag.empty() && !row.mod->texturePack) summary += "  [" + tag + "]";
    const auto add = [&](const std::string& part) {
      if (!part.empty()) text += (text.empty() ? "" : " ") + part;
    };
    for (const std::string& p : row.problems) add(p);
    for (const std::string& w : row.warnings) add(w);
    if (!s.haveSetup && row.on && row.Usable()) {
      for (const em::ChoiceDef& c : m.choices) {
        if (!em::ChoiceChangeableLater(row.mod->folder, c)) continue;
        add(Fmt(Tr("\"%s\" is picked on the New Game setup screen (EXTRAS, Mods). Once that game is saved, its row shows here to change it."), c.label.c_str()));
      }
    }
    add(m.description);
    add(Fmt(Tr("Changes: %s."), em::DescribeChanges(em::ChangesOf(*row.mod, s.gameId)).c_str()));
    if (const std::string works = em::SupportText(em::SupportOf(row.mod->folder, m)); !works.empty()) {
      add(Fmt(Tr("Works with: %s."), works.c_str()));
    }
    const em::AppliesVerdict v = xd::pt::ModApplies(*row.mod);
    switch (v.effective) {
    case em::Applies::AnyTime: add(Tr("Looks and sound only.")); break;
    case em::Applies::Restart: add(Tr("Read when the game starts.")); break;
    case em::Applies::Place:
      add(Tr("Adds a place. You can put it into a game that is already going, and take it out again (that asks first, because it can break that save)."));
      break;
    default:
      if (s.worldFixed && InIds(s.worldIds, row.id)) {
        add(Tr("New playthrough only: your save is set up with it, so it stays on for that save whatever is chosen here."));
      } else if (s.worldFixed) {
        add(Tr("New playthrough only: it is chosen when you start a new game. Your save keeps the mods it was started with."));
      } else {
        add(Tr("New playthrough only: it is chosen when you start a new game."));
      }
      break;
    }
    if (v.Downgraded()) add(Fmt(Tr("(It says %s, but %s.)"), em::AppliesName(v.claimed), v.reason.c_str()));
    if (m.scripts) {
      const bool allowed = s.list.Active().scriptsOff.count(row.id) == 0;
      add(allowed ? Tr("Runs scripts (Luau): allowed. They run in a locked box and cannot touch your files, but they can change how the game plays. Press Z to skip them (the rest of the mod stays).")
                  : Tr("Runs scripts (Luau): skipped. The rest of the mod is still used. Press Z to allow them."));
    }
    if (InIds(s.loaded, row.id)) add(Tr("In use now."));
    return;
  }
  case Kind::Choice: {
    const em::ChoiceDef& def = ChoiceOf(r);
    summary = s.review.rows[r.index].mod->manifest.name + ": " + def.label;
    const em::ChoiceOption* o = def.Find(ChoiceValue(r));
    text = def.help;
    if (o != nullptr && !o->help.empty()) text += (text.empty() ? "" : " ") + o->help;
    text += (text.empty() ? "" : " ");
    text += s.notice.empty() ? Tr("Left / right changes it for this playthrough. It is kept with your save at once and shows the next time the game starts (CONTINUE or a soft reset); the game that is open keeps its old look until then.")
                             : s.notice;
    return;
  }
  case Kind::Broken: {
    const em::BrokenFolder& b = s.broken[r.index];
    summary = b.folderName;
    text = Fmt(Tr("Can't be used: %s. Fix or remove it in the mods folder, then open this page again."), b.reason.c_str());
    return;
  }
  case Kind::Apply:
    summary = mods == 1 ? Fmt(Tr("List \"%s\": 1 mod on"), s.list.active.c_str())
                        : Fmt(Tr("List \"%s\": %d mods on"), s.list.active.c_str(), mods);
    if (!s.notice.empty()) {
      text = s.notice;
    } else if (Changed()) {
      text = Tr("Save this mod list and start the game again with it. Until you do, nothing changes: EXIT or B leaves the list as it was.");
    } else {
      text = Tr("Nothing has changed yet. Switch mods on or off above (L / R, or X / Y, move one up or down the order: further down wins "
                "when two mods change the same file).");
    }
    return;
  case Kind::Reload:
    summary = Tr("Reload mods");
    if (!s.notice.empty()) {
      text = s.notice;
    } else if (!PortXD_ModReloadEnabled()) {
      text = Tr("Off. For people who make mods: turn on \"Reload mods while playing\" on the SETTINGS page. It is never used in Original, in replays or in test runs.");
    } else {
      text = Tr("Loads changed script mods and texture packs again without restarting. Data values, text and replaced files need Apply and restart. It changes nothing in your game.");
    }
    return;
  default:
    summary = Fmt(Tr("List \"%s\""), s.list.active.c_str());
    text = Tr("Leave without applying: the mod list stays as it was.");
    return;
  }
}

bool Apply() {
  if (!Changed()) {
    s.notice = Tr("Nothing has changed, so there is nothing to apply.");
    return false;
  }
  if (xd::PlayerFilesReadOnly()) {
    s.notice = Fmt(Tr("This test run can't save the mod list: %s"), xd::kPlayerFilesReadOnlyNote);
    std::fprintf(stderr, "[mods menu] %s (mods.ini)\n", xd::kPlayerFilesReadOnlyNote);
    return false;
  }
  {
    std::vector<xd::playthrough::PlaceInfo> going = xd::playthrough::PlacesInActiveSave();
    std::vector<std::string> taking;
    std::string names;
    for (const xd::playthrough::PlaceInfo& p : going) {
      const bool stays = std::any_of(s.review.rows.begin(), s.review.rows.end(),
                                     [&](const em::ReviewRow& row) { return row.on && row.Usable() && row.mod != nullptr && LowerOf(row.mod->manifest.id) == LowerOf(p.id); });
      if (stays) continue;
      taking.push_back(p.id);
      names += (names.empty() ? "" : ", ") + p.name;
    }
    if (!taking.empty() && !s.placesWarned) {
      s.placesWarned = true;
      s.notice = Fmt(Tr("Careful: your save was played with %s. Taking it out can break that save (the place's rooms and story flags are gone, and a hero standing in it has nowhere to be). "
                        "A copy of the save is made first. Press APPLY again to take it out, or change the list to keep it."),
                     names.c_str());
      std::fprintf(stderr, "[mods menu] APPLY would take out the place(s) %s: warned, waiting for the second APPLY\n", names.c_str());
      return false;
    }
    if (!taking.empty()) {
      std::string error;
      const auto roomsOf = [&](const std::string& id) {
        for (const em::ModFolder& f : s.found) {
          if (LowerOf(f.manifest.id) == LowerOf(id)) return em::AddedRooms(f);
        }
        return std::vector<std::string>();
      };
      if (!xd::playthrough::TakePlacesOut(taking, roomsOf, error)) {
        s.notice = Fmt(Tr("The place could not be taken out of your save, so nothing was changed: %s"), error.c_str());
        std::fprintf(stderr, "[mods menu] taking out %s failed: %s\n", names.c_str(), error.c_str());
        return false;
      }
      std::fprintf(stderr, "[mods menu] the place(s) %s taken out of the save's setup (the save was backed up first)\n", names.c_str());
    }
  }
  std::error_code ec;
  std::filesystem::create_directories(ListFile().parent_path(), ec);
  em::ModList toWrite = s.list;
  for (const auto& e : s.hidden) toWrite.Active().mods.push_back(e);
  if (!em::WriteModListFile(ListFile(), toWrite)) {
    s.notice = Tr("The mod list couldn't be saved to mods.ini, so nothing was changed.");
    std::fprintf(stderr, "[mods menu] could not write %ls\n", ListFile().wstring().c_str());
    return false;
  }
  std::vector<engine::playthrough::ModUse> use;
  std::string ids;
  for (const em::ReviewRow& row : s.review.rows) {
    if (!row.on || !row.Usable()) continue;
    use.push_back({row.mod->manifest.id, row.mod->manifest.name, row.mod->manifest.version, xd::pt::ModApplies(*row.mod).effective});
    ids += (ids.empty() ? "" : ", ") + row.mod->manifest.id;
  }
  std::fprintf(stderr, "[mods menu] applied: mods.ini written (%ls); on, in order: %s; starting the game again\n", ListFile().wstring().c_str(),
               ids.empty() ? "none" : ids.c_str());
  xd::pt::RestartForMods(use);
  return true;
}

constexpr uint32_t kBagArrows = 0x16BE;
constexpr int kModRows = 4;
constexpr float kModTop = 98.f, kModPitch = 48.f, kModBar = 44.f, kModButtonsMid = 290.f;

bool IsButton(Kind k) { return k == Kind::Apply || k == Kind::Reload || k == Kind::Exit; }
int FirstButton() {
  for (int i = 0; i < static_cast<int>(s.rows.size()); i++) {
    if (IsButton(s.rows[i].kind)) return i;
  }
  return static_cast<int>(s.rows.size());
}
int ApplyIndex() {
  for (int i = 0; i < static_cast<int>(s.rows.size()); i++) {
    if (s.rows[i].kind == Kind::Apply) return i;
  }
  return 0;
}
std::string RowName(const PRow& r) {
  const em::ReviewRow& row = s.review.rows[r.index];
  return row.mod != nullptr ? row.mod->manifest.name : row.id;
}

void DrawButton(ImDrawList* dl, const Screen& sc, float x, float w, float mid, const char* text, bool sel, uint8_t alpha, uint8_t pulse, const uint8_t* col) {
  DrawItem(dl, sc, kOptExit, x, mid - 16.f, w, -1.f, alpha, 16.f);
  if (sel) DrawItem(dl, sc, kOptExitCursor, x - 3.f, mid - 19.f, w + 6.f, -1.f, pulse, 16.f);
  DrawTextCentred(dl, sc, x, mid - 16.f, w, 32.f, text, col);
}

void Draw(ImDrawList* dl, float dt) {
  const Screen sc = ScreenNow();
  const int n = static_cast<int>(s.rows.size());
  const int nl = FirstButton();
  FillWindow(dl, IM_COL32(0, 0, 0, 255));
  kit::OptionsScreen(dl, sc);
  for (int i = kOptDescFirst; i <= kOptDescLast; i++) DrawItemAsIs(dl, sc, i);
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF}, grey[4] = {0xA0, 0xA0, 0xA0, 0xFF}, dimgrey[4] = {0x80, 0x80, 0x80, 0xFF},
                amber[4] = {0xFF, 0xD0, 0x60, 0xFF}, red[4] = {0xFF, 0x90, 0x90, 0xFF};
  const PRow& cur = s.rows[s.cursor];
  const bool onMod = cur.kind == Kind::Mod;
  {
    const UseFont font(kScrFont);
    DrawText(dl, sc, 82.f, 38.f + std::floor((22.f - static_cast<float>(sFontW + 1)) / 2.f), ModsText(), white);
  }
  if (onMod) {
    const char* word = s.held ? Tr("DROP") : Tr("MOVE");
    const float w = kit::Width(word, 0.85f, 1);
    kit::Prompt(dl, sc, 598.f - 32.f - w, 48.f, {"A"}, word);
  }
  const int shown = std::min(nl, kModRows);
  if (onMod) s.first = std::clamp(s.first, std::max(0, s.cursor - shown + 1), s.cursor);
  s.first = std::clamp(s.first, 0, std::max(0, nl - shown));
  if (static_cast<int>(s.rowAlpha.size()) != n) s.rowAlpha.assign(n, 0.f);
  if (static_cast<int>(s.rowOff.size()) != n) s.rowOff.assign(n, 0.f);
  for (int i = 0; i < n; i++) {
    const float target = i == s.cursor ? 255.f : 0.f, step = 255.f * dt / 0.15f;
    float& a = s.rowAlpha[i];
    a = a < target ? std::min(target, a + step) : std::max(target, a - step);
    float& o = s.rowOff[i];
    const float slide = kModPitch * dt / 0.13f;
    o = o > 0.f ? std::max(0.f, o - slide) : std::min(0.f, o + slide);
  }
  const uint8_t pulse = PulseAlpha(s.titleTimer);
  const uint8_t others = s.held ? 110 : 255;
  for (int i = s.first; i < s.first + shown; i++) {
    const PRow& r = s.rows[i];
    const bool sel = i == s.cursor;
    const float mid = kModTop + kModPitch * static_cast<float>(i - s.first) + s.rowOff[i];
    const bool held = s.held && sel;
    DrawItem(dl, sc, kOptRowBar, 0.f, mid - kModBar / 2.f, 640.f, kModBar, static_cast<uint8_t>(s.rowAlpha[i]));
    const UseFont font(kScrFont);
    std::string label, value;
    const uint8_t* labelColour = s.held && !held ? dimgrey : white;
    int set = -1;
    bool isChoice = false;
    if (r.kind == Kind::Mod) {
      const em::ReviewRow& row = s.review.rows[r.index];
      label = row.mod != nullptr ? row.mod->manifest.name : row.id;
      if (row.mod == nullptr) {
        value = Tr("Missing");
        if (!s.held) labelColour = red;
      } else {
        set = row.on ? 0 : 1;
        if (!s.held) {
          if (!row.problems.empty() && row.on) labelColour = red;
          else if (!row.warnings.empty() && row.on) labelColour = amber;
        }
      }
      const std::string num = std::to_string(r.index + 1);
      DrawText(dl, sc, 57.f - static_cast<float>(TextWidth(num.c_str())) / 2.f, std::floor(mid - static_cast<float>(sFontW + 1) / 2.f), num.c_str(),
               s.held && !held ? dimgrey : white);
    } else if (r.kind == Kind::Choice) {
      label = s.review.rows[r.index].mod->manifest.name + ": " + ChoiceOf(r).label;
      value = ChoiceLabel(r);
      isChoice = true;
    } else {
      label = s.broken[r.index].folderName;
      value = Tr("Can't load");
      labelColour = s.held ? dimgrey : red;
    }
    const float labelW = static_cast<float>(TextWidth(label.c_str()));
    if (held) {
      const float pw = std::clamp(labelW + 44.f, 150.f, 232.f);
      DrawButton(dl, sc, 70.f, pw, mid, label.c_str(), true, 255, pulse, white);
      kit::Spr(dl, sc, kBagArrows, 23, 1, 13, 8, 20.f, mid - 20.f, 13, 8);
      kit::Spr(dl, sc, kBagArrows, 23, 48, 13, 8, 20.f, mid + 12.f, 13, 8);
    } else {
      const float room = 321.f - 8.f - 82.f;
      DrawText(dl, sc, 82.f, std::floor(mid - static_cast<float>(sFontW + 1) / 2.f), label.c_str(), labelColour, labelW > room ? room / labelW : 1.f);
    }
    const float boxY = mid - 12.f;
    if (set >= 0) {
      const uint8_t a = held ? 255 : others;
      DrawItem(dl, sc, set == 0 ? kOptChoice : kOptChoice2, set == 0 ? 321.f : 449.f, boxY, -1.f, -1.f, sel && !s.held ? pulse : a);
      DrawTextCentred(dl, sc, 321.f, boxY, 121.f, 24.f, Tr("On"), s.held && !held ? dimgrey : white);
      DrawTextCentred(dl, sc, 449.f, boxY, 121.f, 24.f, Tr("Off"), s.held && !held ? dimgrey : white);
      if (sel && !s.held) {
        kit::Spr(dl, sc, kBagArrows, 2, 15, 10, 17, 304.f, mid - 8.5f, 10, 17);
        kit::Spr(dl, sc, kBagArrows, 2, 15, 10, 17, 584.f, mid - 8.5f, -10, 17);
      }
    } else if (isChoice) {
      DrawItem(dl, sc, kOptChoice, 321.f, boxY, 249.f, -1.f, sel && !s.held ? pulse : others, 14.f);
      DrawTextCentred(dl, sc, 321.f, boxY, 249.f, 24.f, value.c_str(), s.held ? dimgrey : white);
      if (sel && !s.held) {
        kit::Spr(dl, sc, kBagArrows, 2, 15, 10, 17, 304.f, mid - 8.5f, 10, 17);
        kit::Spr(dl, sc, kBagArrows, 2, 15, 10, 17, 584.f, mid - 8.5f, -10, 17);
      }
    } else {
      DrawItem(dl, sc, kOptChoice, 321.f, boxY, 249.f, -1.f, 110, 14.f);
      DrawTextCentred(dl, sc, 321.f, boxY, 249.f, 24.f, value.c_str(), grey);
    }
  }
  if (s.first > 0) kit::Spr(dl, sc, kBagArrows, 23, 1, 13, 8, 313.f, 70.f, 13, 8);
  if (s.first + shown < nl) kit::Spr(dl, sc, kBagArrows, 23, 48, 13, 8, 313.f, kModTop + kModPitch * static_cast<float>(shown) - 24.f, 13, 8);
  {
    const UseFont font(kScrFont);
    const float mid = kModButtonsMid;
    for (int i = nl; i < n; i++) {
      const PRow& r = s.rows[i];
      const bool sel = i == s.cursor;
      if (r.kind == Kind::Reload) {
        const bool on = PortXD_ModReloadEnabled();
        DrawButton(dl, sc, 150.f, 140.f, mid, Tr("RELOAD"), sel && !s.held, static_cast<uint8_t>((on ? 255 : 150) * (s.held ? 110 : 255) / 255), pulse,
                   on && !s.held ? white : grey);
      } else if (r.kind == Kind::Apply) {
        const bool on = Changed();
        DrawButton(dl, sc, 303.f, 124.f, mid, Tr("APPLY"), sel && !s.held, static_cast<uint8_t>((on ? 255 : 150) * (s.held ? 110 : 255) / 255), pulse,
                   on && !s.held ? white : grey);
      } else {
        DrawButton(dl, sc, 441.f, 136.f, mid, Tr("EXIT"), sel && !s.held, s.held ? 110 : 255, pulse, s.held ? grey : white);
      }
    }
  }
  {
    const UseFont font(kScrInfoFont);
    std::string summary, text;
    Details(s.rows[s.cursor], summary, text);
    if (s.held && onMod) {
      summary = RowName(cur);
      text = Fmt(Tr("Move %s up or down, then press A to put it down there."), RowName(cur).c_str());
    }
    const float summaryW = std::max(1.f, static_cast<float>(TextWidth(summary.c_str())));
    DrawText(dl, sc, 90.f, 352.f, summary.c_str(), white, std::min(0.9f, 452.f / summaryW), 0.85f);
    struct Fit {
      size_t lines;
      float pitch, scale;
    };
    constexpr Fit kFits[] = {{3, 16.f, 0.75f}, {4, 13.f, 0.65f}, {5, 10.6f, 0.52f}};
    Fit fit = kFits[0];
    std::vector<std::string> lines;
    for (const Fit& f : kFits) {
      fit = f;
      lines = Wrap(text, 452.f / (f.scale * 0.9f));
      if (lines.size() <= f.lines) break;
    }
    if (lines.size() > fit.lines) {
      lines.resize(fit.lines);
      lines.back() += " ...";
    }
    for (size_t k = 0; k < lines.size(); k++) {
      DrawText(dl, sc, 90.f, 379.f + fit.pitch * static_cast<float>(k), lines[k].c_str(), white, 0.9f, fit.scale);
    }
  }
  if (s.age < 0.25f) FillWindow(dl, IM_COL32(0, 0, 0, std::clamp(static_cast<int>(255.f * (1.f - s.age / 0.25f)), 0, 255)));
}

bool Frame(void*, const PortMenuInput* in) {
  const int n = static_cast<int>(s.rows.size());
  const int nl = FirstButton();
  int event = 0;
  const int before = s.cursor;
  const bool up = (in->repeat & PAD_BUTTON_UP) != 0, down = (in->repeat & PAD_BUTTON_DOWN) != 0;
  const bool left = (in->repeat & PAD_BUTTON_LEFT) != 0, right = (in->repeat & PAD_BUTTON_RIGHT) != 0;
  const bool a = (in->pressed & PAD_BUTTON_A) != 0, b = (in->pressed & PAD_BUTTON_B) != 0;
  bool close = false;
  if (s.held) {
    if (s.cursor >= nl || s.rows[s.cursor].kind != Kind::Mod) {
      s.held = false;
    } else if (up || down) {
      const int dir = up ? -1 : 1;
      if (em::MoveMod(s.list.Active(), static_cast<size_t>(s.rows[s.cursor].index), dir)) {
        s.cursor += dir;
        Rebuild();
        if (s.rowOff.size() != s.rows.size()) s.rowOff.assign(s.rows.size(), 0.f);
        s.rowOff[static_cast<size_t>(s.cursor)] = -static_cast<float>(dir) * kModPitch;
        s.rowOff[static_cast<size_t>(s.cursor - dir)] = static_cast<float>(dir) * kModPitch;
        s.notice.clear();
        event = kSoundMove;
        std::fprintf(stderr, "[mods menu] moved %s to place %d\n", RowName(s.rows[s.cursor]).c_str(), s.rows[s.cursor].index + 1);
      }
    }
    if (s.held && (a || b)) {
      s.held = false;
      event = a ? kSoundChoose : kSoundBack;
      std::fprintf(stderr, "[mods menu] put down %s at place %d\n", RowName(s.rows[s.cursor]).c_str(), s.rows[s.cursor].index + 1);
    }
    if (event != 0) PlayMenuSound(kTitleMenu, event);
  } else {
    const PRow cr = s.rows[s.cursor];
    if (IsButton(cr.kind)) {
      if (up) s.cursor = nl > 0 ? nl - 1 : s.cursor;
      else if (down) s.cursor = 0;
      else if (left && s.cursor > nl) s.cursor--;
      else if (right && s.cursor + 1 < n) s.cursor++;
    } else {
      if (up) s.cursor = s.cursor > 0 ? s.cursor - 1 : ApplyIndex();
      if (down) s.cursor = s.cursor + 1 < nl ? s.cursor + 1 : ApplyIndex();
    }
    if (s.cursor != before) {
      event = kSoundMove;
      s.notice.clear();
    }
    const PRow r = s.rows[s.cursor];
    if (r.kind == Kind::Mod) {
      const em::ReviewRow& row = s.review.rows[r.index];
      auto& entry = s.list.Active().mods[static_cast<size_t>(r.index)];
      if (row.mod != nullptr && (left || right)) {
        entry.second = !entry.second;
        s.notice.clear();
        Rebuild();
        event = kSoundMove;
        std::fprintf(stderr, "[mods menu] switched %s %s\n", RowName(r).c_str(), entry.second ? "on" : "off");
      }
      if (a) {
        std::fprintf(stderr, "[mods menu] picked up %s (place %d)\n", RowName(r).c_str(), r.index + 1);
        s.held = true;
        s.notice.clear();
        event = kSoundChoose;
      }
      if (row.mod != nullptr && row.mod->manifest.scripts && (in->pressed & PAD_TRIGGER_Z) != 0) {
        auto& off = s.list.Active().scriptsOff;
        if (off.count(entry.first) != 0) off.erase(entry.first);
        else off.insert(entry.first);
        s.notice.clear();
        Rebuild();
        event = kSoundMove;
      }
    } else if (r.kind == Kind::Choice) {
      if (left || right || a) {
        s.notice.clear();
        event = ChangeChoice(r, left ? -1 : 1) ? kSoundMove : kSoundBack;
      }
    } else if (r.kind == Kind::Apply && a) {
      if (Apply()) close = true;
      else event = kSoundBack;
    } else if (r.kind == Kind::Reload && a) {
      s.notice = PortXD_ModReloadMenu();
      event = PortXD_ModReloadEnabled() ? kSoundChoose : kSoundBack;
    } else if (r.kind == Kind::Exit && a) {
      close = true;
    }
    if (b) {
      close = true;
      event = kSoundBack;
    } else if (close) {
      event = kSoundChoose;
    }
    if (event != 0) PlayMenuSound(kTitleMenu, event);
    if (close) return false;
  }
  const auto now = std::chrono::steady_clock::now();
  float dt = s.last.time_since_epoch().count() == 0 ? 1.f / 60.f : std::chrono::duration<float>(now - s.last).count();
  s.last = now;
  dt = std::clamp(dt, 0.f, 0.1f);
  s.titleTimer = std::fmod(s.titleTimer + dt, 1.f);
  s.age += dt;
  if (!ItemPicture(kOptMenu, kOptPanel).ok) {
    ImDrawList* dl = port_imgui::Foreground();
    FillWindow(dl, IM_COL32(0, 0, 0, 230));
    const Screen sc = ScreenNow();
    const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
    for (int i = 0; i < n; i++) {
      std::string label = i == s.cursor ? (s.held ? "* " : "> ") : "  ";
      const PRow& row = s.rows[i];
      if (row.kind == Kind::Mod) {
        const em::ReviewRow& rr = s.review.rows[row.index];
        label += std::to_string(row.index + 1) + (rr.on ? " [on]  " : " [off] ") + (rr.mod != nullptr ? rr.mod->manifest.name : rr.id);
      } else if (row.kind == Kind::Choice) {
        label += s.review.rows[row.index].mod->manifest.name + ": " + ChoiceOf(row).label + " = " + ChoiceLabel(row);
      } else if (row.kind == Kind::Broken) {
        label += Fmt(Tr("(can't load) %s"), s.broken[row.index].folderName.c_str());
      } else {
        label += row.kind == Kind::Apply ? Tr("APPLY") : row.kind == Kind::Reload ? Tr("RELOAD") : Tr("EXIT");
      }
      DrawText(dl, sc, 80.f, 60.f + 30.f * i, label.c_str(), white);
    }
    return true;
  }
  Draw(port_imgui::Foreground(), dt);
  return true;
}

const PortMenuPage kModsPage{"mods", Open, Frame, Close, nullptr};

}

int sOnlineKind = 0;
#include "online_trade_page.inc"
void Neutral(PADStatus& s);
void Filter(PADStatus* status);
#include "online_lobby_page.inc"
#include "online_group_page.inc"
#include "lobby_real.inc"
#include "save_picker_page.inc"
#include "savestate_page.inc"
#include "cheat_menu.inc"
#include "loading_screen.inc"

namespace ex {

enum class Level { Top, Online };
Level level = Level::Top;
int cursor = 0;
const PortMenuPage* sub = nullptr;
const PortMenuPage* sBattle = &ol::kPage;

kit::Age age;
constexpr const char* kDiscordUrl = "https://discord.gg/XVbDVXH4Pn";
bool asking = false;
int askCursor = 1;
void Open(void*) {
  level = Level::Top;
  cursor = 0;
  sub = nullptr;
  asking = false;
  age.Reset();
}
void OpenDiscord() {
  if (xd::TestRun()) {
    std::fprintf(stderr, "[discord] would open %s\n", kDiscordUrl);
    return;
  }
  if (!SDL_OpenURL(kDiscordUrl)) std::fprintf(stderr, "[discord] could not open the browser: %s\n", SDL_GetError());
  else std::fprintf(stderr, "[discord] opened %s\n", kDiscordUrl);
}
void DrawAsk(ImDrawList* dl, const Screen& sc) {
  if (sTitleShown.any) {
    TitleCapture cap = sTitleShown;
    cap.info.seen = false;
    DrawTitleEntry(dl, cap, true);
  }
  kit::MessageWindow(dl, sc);
  kit::Para(dl, sc, 52.f, 307.f, 520.f, Tr("Join the Pokemon XD PC Port Discord? This opens the invite in your web browser."), kit::kText, 1.f, 33.f, 3);
  kit::ChoiceBox(dl, sc, {Tr("YES"), Tr("NO")}, askCursor, 0);
}

void RunSub(const PortMenuPage* page) {
  sub = page;
  if (page->open) page->open(page->ctx);
}

bool PreviewBox(ImDrawList* dl, const Screen& sc, int cursor, float age) {
  if (!sTitleShown.any) return false;
  TitleCapture cap = sTitleShown;
  cap.info.seen = false;
  DrawTitleEntry(dl, cap, true);
  const float bx = static_cast<float>(cap.box.offX + cap.box.sp.x + kTitleDx);
  const float by = static_cast<float>(cap.box.offY + cap.box.sp.y);
  const float bw = static_cast<float>(std::abs(cap.box.sp.w)), bh = static_cast<float>(std::abs(cap.box.sp.h));
  const bool below = std::getenv("XD_PREVIEW_EXTRAS") != nullptr && std::strcmp(std::getenv("XD_PREVIEW_EXTRAS"), "below") == 0;
  const char* names[4] = {Tr("ONLINE"), Tr("MODS"), Tr("SETTINGS"), Tr("DISCORD")};
  const float pitch = below ? 24.f : 28.f, full = 14.f + 4.f * pitch;
  const float grow = std::min(1.f, age / 0.16f), t = 1.f - (1.f - grow) * (1.f - grow);
  const float x0 = below ? bx - 6.f : bx - 30.f, x1 = std::max(x0 + 190.f, below ? bx + bw + 6.f : bx + bw + 22.f);
  const float y0 = below ? by + bh + 3.f : by - 2.f, y1 = y0 + 14.f + (full - 14.f) * t + (below ? 0.f : 0.f);
  kit::Nine(dl, sc, kit::kYesNoMenu, kit::kYesNoFirst, kit::kYesNoLast, x0, y0, x1, y1);
  if (t < 0.7f) return true;
  for (int i = 0; i < 4; i++) {
    const float y = y0 + 7.f + pitch * static_cast<float>(i);
    if (i == cursor) kit::ListPill(dl, sc, x0 + 14.f, x1 - 14.f, y, false);
    const bool grey = (i == 0 && xd::xg::Off(xd::xg::Feature::Online) != nullptr) || (i == 1 && xd::xg::Off(xd::xg::Feature::Mods) != nullptr);
    kit::Text(dl, sc, x0 + 14.f + 30.f, y + 4.f, names[i], grey ? kit::kDim : kit::kText, 1.f, 0.f, 1);
  }
  return true;
}
bool Frame(void*, const PortMenuInput* in) {
  const Screen sc = ScreenNow();
  ImDrawList* dl = port_imgui::Foreground();
  if (sub != nullptr) {
    if (!sub->frame(sub->ctx, in)) {
      if (sub->close) sub->close(sub->ctx);
      sub = nullptr;
      PortInput_LatchHeld();
      if (ol::gClose) { ol::gClose = false; return false; }
    }
    return true;
  }
  if (asking) {
    if (in->repeat & (PAD_BUTTON_UP | PAD_BUTTON_DOWN | PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) askCursor = 1 - askCursor, PlayMenuSound(kTitleMenu, kSoundMove);
    if (in->pressed & PAD_BUTTON_B) askCursor = 1;
    if (in->pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) {
      const bool yes = askCursor == 0 && (in->pressed & PAD_BUTTON_A);
      PlayMenuSound(kTitleMenu, yes ? kSoundChoose : kSoundBack);
      asking = false;
      if (yes) OpenDiscord();
      else std::fprintf(stderr, "[discord] answered NO: nothing opened\n");
      PortInput_LatchHeld();
      return true;
    }
    DrawAsk(dl, sc);
    return true;
  }
  const bool top = level == Level::Top;
  const bool preview = top && PreviewOn();
  const int n = preview ? 4 : 4;
  if (in->repeat & PAD_BUTTON_UP) cursor = (cursor + n - 1) % n, PlayMenuSound(kTitleMenu, kSoundMove);
  if (in->repeat & PAD_BUTTON_DOWN) cursor = (cursor + 1) % n, PlayMenuSound(kTitleMenu, kSoundMove);
  if (in->pressed & PAD_BUTTON_B) {
    PlayMenuSound(kTitleMenu, kSoundBack);
    if (top) return false;
    level = Level::Top, cursor = 0;
    return true;
  }
  if (in->pressed & PAD_BUTTON_A) {
    if (top) {
      const bool xgOff = (cursor == 0 && xd::xg::Off(xd::xg::Feature::Online) != nullptr) ||
                         (cursor == 1 && xd::xg::Off(xd::xg::Feature::Mods) != nullptr);
      if (xgOff) {
        PlayMenuSound(kTitleMenu, kSoundBack);
        return true;
      }
      PlayMenuSound(kTitleMenu, kSoundChoose);
      if (cursor == 0) level = Level::Online, cursor = 0;
      else if (cursor == 1) sPageFromTitle = true, RunSub(&mm::kModsPage);
      else if (cursor == 2) {
        sPageFromTitle = true;
        const PortMenuPage* realPage = real::TitleSub();
        RunSub(realPage != nullptr ? realPage : &kPage);
      }
      else if (cursor == 3 && preview) asking = true, askCursor = 1;
      else return false;
    } else if (cursor == 0) {
      PlayMenuSound(kTitleMenu, kSoundChoose);
      RunSub(&ot::kPage);
    } else if (cursor == 1 && sBattle != nullptr) {
      PlayMenuSound(kTitleMenu, kSoundChoose);
      const PortMenuPage* realLobby = sBattle == &ol::kPage ? ol::lr::Page() : nullptr;
      RunSub(realLobby != nullptr ? realLobby : sBattle);
    } else if (cursor == 2) {
      PlayMenuSound(kTitleMenu, kSoundChoose);
      RunSub(PortXD_TrainerCardPage());
    } else if (cursor == 3) {
      PlayMenuSound(kTitleMenu, kSoundBack);
      level = Level::Top, cursor = 0;
    } else {
      PlayMenuSound(kTitleMenu, kSoundBack);
    }
  }
  if (preview) {
    if (PreviewBox(dl, sc, cursor, age.Tick())) return true;
  }
  kit::Backdrop(dl, sc);
  kit::Header(dl, sc, top ? Tr("EXTRAS") : Tr("ONLINE"));
  const char* topItems[4] = {Tr("ONLINE"), Tr("MODS"), Tr("SETTINGS"), Tr("Back")};
  const char* onItems[4] = {Tr("Trade with a friend"), Tr("Battle a friend"), Tr("Trainer card"), Tr("Back")};
  const char* topInfo[4] = {Tr("Trade or battle with a friend over the internet."), ModsInfoText(),
                            Tr("The PC version's settings: picture, sound, controls and more."), Tr("Back to the title menu.")};
  const char* onInfo[4] = {Tr("Trade Pokemon with a friend over the internet."), Tr("Battle a friend over the internet."),
                           Tr("Your title, name and character for online battles."), Tr("Back to EXTRAS.")};
  kit::Window(dl, sc, 150.f, 96.f, 490.f, 96.f + 52.f * static_cast<float>(n) + 20.f);
  for (int i = 0; i < n; i++) {
    const float y = 112.f + 52.f * static_cast<float>(i);
    const bool grey = (!top && i == 1 && sBattle == nullptr) ||
                      (top && ((i == 0 && xd::xg::Off(xd::xg::Feature::Online) != nullptr) || (i == 1 && xd::xg::Off(xd::xg::Feature::Mods) != nullptr)));
    const bool sel = i == cursor;
    if (sel) kit::RowSel(dl, sc, 156.f, 484.f, y, 40.f);
    kit::Text(dl, sc, 192.f, y + 8.f, (top ? topItems : onItems)[i], grey ? kit::kDim : sel ? kit::kText : kit::kSoft, 1.f, 270.f, kTitleFont);
  }
  kit::Window(dl, sc, 60.f, 342.f, 580.f, 432.f);
  const char* xgWhy = top && cursor == 0 ? xd::xg::Off(xd::xg::Feature::Online) : top && cursor == 1 ? xd::xg::Off(xd::xg::Feature::Mods) : nullptr;
  const std::string info = xgWhy != nullptr ? std::string(Tr(xgWhy)) : !top && cursor == 1 && sBattle == nullptr ? std::string(Tr("Online battles are not in this build yet."))
                                                                     : std::string((top ? topInfo : onInfo)[cursor]);
  kit::Para(dl, sc, 86.f, 364.f, 468.f, info, kit::kText, 0.9f, 24.f, 2);
  kit::HintBar(dl, sc, Tr("A: choose   B: back"));
  kit::FadeIn(dl, age.Tick());
  return true;
}
void DrawPicture(void*) {
  if (sub != nullptr && sub->draw_picture != nullptr) sub->draw_picture(sub->ctx);
  else PortFreeze_DrawPicture();
}
void Close(void*) {
  if (sub != nullptr && sub->close != nullptr) sub->close(sub->ctx);
  sub = nullptr;
}
const PortMenuPage kPage{"extras", Open, Frame, Close, nullptr, DrawPicture};

}

constexpr u16 kUp = PAD_BUTTON_UP, kDown = PAD_BUTTON_DOWN, kLeft = PAD_BUTTON_LEFT, kRight = PAD_BUTTON_RIGHT;
u16 sPrevDirs = 0, sPrevButtons = 0;

u16 DirsOf(const PADStatus& s) {
  u16 d = s.button & (kUp | kDown | kLeft | kRight);
  const int x = s.stickX, y = s.stickY;
  if (std::abs(x) > 0x48 || std::abs(y) > 0x48) {
    const float sa = std::atan2(static_cast<float>(x), static_cast<float>(-y));
    const float a = std::fabs(sa);
    if (a < 0.9599311f) d |= kDown;
    else if (a > 2.1816616f) d |= kUp;
    if (a > 0.61086524f && a < 2.5307274f) d |= sa < 0.f ? kLeft : kRight;
  }
  return d;
}

void Neutral(PADStatus& s) {
  if (s.err != PAD_ERR_NONE) return;
  s.button = 0;
  s.stickX = s.stickY = s.substickX = s.substickY = 0;
  s.triggerLeft = s.triggerRight = 0;
  s.analogA = s.analogB = 0;
}

void TitleFilter(PADStatus* status, const WinWorkLayout* w, u16 newDirs, u16 newButtons) {
  const bool open = w->state == 2 && w->pad_a4 == 0;
  if (!open || w->cursor < 0 || w->cursor >= 5) {
    if (sTitleSelected) std::fprintf(stderr, "[settings menu] the title menu is no longer taking input: entry off\n");
    sTitleSelected = sTitleMods = sTitleOnline = false;
    return;
  }
  if (!sTitleSelected) {
    if (menuTitleGetSelect(w->cursor) == kTitleOptions && (newDirs & kLeft) != 0) {
      sTitleSelected = true;
      sTitleMods = sTitleOnline = false;
      PlayMenuSound(w->menuID, kSoundMove);
      PortInput_LatchHeld();
      for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) Neutral(status[i]);
    }
    return;
  }
  if (newDirs & kRight) {
    if (sTitleOnline) sTitleOnline = false;
    else if (sTitleMods) sTitleMods = false;
    else sTitleSelected = false;
    PlayMenuSound(w->menuID, kSoundMove);
    PortInput_LatchHeld();
    PlayMenuSound(w->menuID, kSoundMove);
    PortInput_LatchHeld();
  } else if ((newDirs & (kLeft | kUp | kDown)) != 0 || (newButtons & PAD_BUTTON_B) != 0) {
    sTitleSelected = sTitleMods = sTitleOnline = false;
    return;
  } else if (newButtons & PAD_BUTTON_A) {
    sPageFromTitle = true;
    if (PortMenu_Open(&ex::kPage)) PlayMenuSound(w->menuID, kSoundChoose);
  }
  for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) Neutral(status[i]);
}

void EntryFilter(PADStatus* status);

u16 sPtPrevButtons = 0;
struct DropPressGuard {
  PADStatus* status;
  ~DropPressGuard() {
    if (!xd::picker::DropPressNow()) return;
    for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
      if (status[i].err == PAD_ERR_NONE) status[i].button &= static_cast<u16>(~PAD_BUTTON_A);
    }
  }
};
void Filter(PADStatus* status) {
  xd::online::LocalPadPoll(status);
  const DropPressGuard dropPress{status};
  ls::CoverMute(status);
  xd::pt::PadPoll(status);
  if (PortXD_PcTradeSwallowInput() || xd::realwin::SwallowInput()) {
    for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
      if (status[i].err == PAD_ERR_NONE) status[i].button = 0;
    }
    PortInput_LatchHeld();
    return;
  }
  const auto* w = static_cast<const WinWorkLayout*>(windowSearchID(windowGetActiveID()));
  PortXD_VsRowPad(status, const_cast<WinWorkLayout*>(w));
  if (ol::D.on) ol::Drive(status, w);
  if (xd::replay::Watching() || xd::replay::KeysScripted()) xd::replay::PadPoll(status, IsTitleMenu(w) && w->state == 2 && w->pad_a4 == 0);
  ol::lr::PcBoxTick();
  ol::GroupTick();
  {
    const bool titleOpen = IsTitleMenu(w) && w->state == 2 && w->pad_a4 == 0 && w->cursor >= 0 && w->cursor < 5 && !PortMenu_Active() && !PortMenu_Pending();
    if (titleOpen) xd::titlepc::TestDue();
    xd::titlejob::Drive(status, titleOpen, titleOpen ? menuTitleGetSelect(w->cursor) : -1);
  }
  if (ol::lr::KeyboardResumeDue(w)) { sPageFromTitle = true; const PortMenuPage* rl = ol::lr::Page(); PortMenu_Open(rl != nullptr ? rl : &ol::kPage); }
  if (ol::GroupResumeDue(w)) { sPageFromTitle = true; const PortMenuPage* rl = ol::lr::Page(); PortMenu_Open(rl != nullptr ? rl : &ol::kPage); }
  if (ol::ResumeDue(w)) { sPageFromTitle = true; const PortMenuPage* rl = ol::lr::Page(); PortMenu_Open(rl != nullptr ? rl : &ol::kPage); }
  ol::LocalTestDue(w);
  if (xd::picker::Current() != xd::picker::Intent::None) {
    const bool open = IsTitleMenu(w) && w->state == 2 && w->pad_a4 == 0 && w->cursor >= 0 && w->cursor < 5;
    xd::picker::Drive(status, w != nullptr ? w->menuID : 0, open, open ? menuTitleGetSelect(w->cursor) : -1);
  }
  ls::CoverDrive(status, w);
  u16 buttons = 0;
  for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
    if (status[i].err == PAD_ERR_NONE) buttons |= status[i].button;
  }
  const u16 newButtons = buttons & ~sPtPrevButtons;
  sPtPrevButtons = buttons;
  if (std::string message; xd::challenges::RefusePress(w, newButtons, message)) {
    for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
      if (status[i].err == PAD_ERR_NONE) status[i].button &= static_cast<u16>(~newButtons);
    }
    PortInput_LatchHeld();
    xd::pt::RuleNote(message);
    PortXD_ShowRuleMessage(message);
    return;
  }
  if (IsTitleMenu(w)) xd::pt::NoteTitleSeen();
  if (xd::pt::ScreenEnabled() || xd::pt::EngineQuestionPossible() || xd::pt::TimerWatch() || xd::pt::PickerPossible() || xd::pt::ContinueWatch()) {
    if (IsTitleMenu(w) && w->state == 2 && w->pad_a4 == 0 && w->cursor >= 0 && w->cursor < 5 && !sTitleSelected &&
        xd::pt::TitleInput(status, menuTitleGetSelect(w->cursor), newButtons)) {
      return;
    }
  }
  EntryFilter(status);
}

void EntryFilter(PADStatus* status) {
  if (!sOn) return;
  const auto* w = static_cast<const WinWorkLayout*>(windowSearchID(windowGetActiveID()));
  const FieldMenu* m = MenuOf(w);
  const bool open = m != nullptr && w->state == 2 && w->pad_a4 == 0;
  u16 dirs = 0, buttons = 0;
  for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
    if (status[i].err != PAD_ERR_NONE) continue;
    dirs |= DirsOf(status[i]);
    buttons |= status[i].button;
  }
  const u16 newDirs = dirs & ~sPrevDirs, newButtons = buttons & ~sPrevButtons;
  sPrevDirs = dirs;
  sPrevButtons = buttons;
  if (IsTitleMenu(w)) {
    TitleFilter(status, w, newDirs, newButtons);
    return;
  }
  if (sTitleSelected) {
    std::fprintf(stderr, "[settings menu] the title menu is no longer taking input: entry off\n");
    sTitleSelected = sTitleMods = sTitleOnline = false;
  }
  if (!open) {
    if (sSel != 0) std::fprintf(stderr, "[settings menu] the field menu is no longer taking input: entry off\n");
    sSel = 0;
    sWrapPass = 0;
    return;
  }
  if (sSel == 0) {
    if (w->cursor == m->exitIndex && (newDirs & kDown) != 0) {
      sSel = 1;
      PlayMenuSound(w->menuID, kSoundMove);
      PortInput_LatchHeld();
      for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) Neutral(status[i]);
    } else if (w->cursor == 0 && (newDirs & kUp) != 0) {
      sSel = ExtraRows();
      sWrapPass = 60;
    }
    return;
  }
  if (sSel > ExtraRows()) sSel = ExtraRows();
  if (sWrapPass > 0) {
    if (w->cursor == m->exitIndex) {
      sWrapPass = 0;
      PortInput_LatchHeld();
      for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) Neutral(status[i]);
    } else if (--sWrapPass == 0) {
      sSel = 0;
    }
    return;
  }
  if (newDirs & kDown) {
    if (sSel < ExtraRows()) {
      sSel++;
      PlayMenuSound(w->menuID, kSoundMove);
      PortInput_LatchHeld();
    } else {
      sSel = 0;
      return;
    }
  } else if (newButtons & (PAD_BUTTON_B | PAD_BUTTON_START)) {
    sSel = 0;
    return;
  } else if (newDirs & kUp) {
    sSel--;
    PlayMenuSound(w->menuID, kSoundMove);
    PortInput_LatchHeld();
  } else if (newButtons & PAD_BUTTON_A) {
    sPageFromTitle = false;
    if (sSel == 2) {
      if (PortMenu_Open(&ss::kPage)) PlayMenuSound(w->menuID, kSoundChoose);
    } else if (real::Open() || PortMenu_Open(&kPage)) {
      PlayMenuSound(w->menuID, kSoundChoose);
    }
  }
  for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) Neutral(status[i]);
}

bool EnvIs(const char* name, const char* value) {
  const char* v = std::getenv(name);
  return v != nullptr && std::strcmp(v, value) == 0;
}
bool EnvSet(const char* name) {
  const char* v = std::getenv(name);
  return v != nullptr && v[0] != '\0';
}

void PlayMenuSound(s32 menuId, int event) {
  const auto* md = static_cast<const uint8_t*>(menuDataBiosGetPtr(menuId));
  if (md == nullptr || snd_data == nullptr || snd_data_number == nullptr) return;
  void* se = menuSeBiosGetPtr(md[1] >> 4);
  if (se == nullptr) return;
  const u16 snd = menuSeBiosGetSndId(se, static_cast<u8>(event));
  if (snd == 0 || snd >= *snd_data_number) return;
  const SndData& d = static_cast<const SndData*>(snd_data)[snd];
  if (d.se != 1) return;
  if (const char* dir = std::getenv("XD_SFX_WAV_DIR")) {
    static std::map<int, bool> written;
    if (!written[d.fxid]) {
      written[d.fxid] = true;
      const std::string path = std::string(dir) + "/menu_sound_" + std::to_string(event) + "_fx" + std::to_string(d.fxid) + ".wav";
      std::fprintf(stderr, "[settings menu] menu sound %d: GSsnd sound %u, sound effect %u -> %s (%s)\n", event, snd, d.fxid,
                   path.c_str(), PortSfx_WriteWav(d.fxid, 0x7F, 0x40, path.c_str()) ? "written" : "could not be made");
    }
  }
  if (!PortSfx_Play(d.fxid, 0x7F, 0x40)) {
    static bool told = false;
    if (!told) std::fprintf(stderr, "[settings menu] menu sound %u (sound effect %u) could not be played\n", snd, d.fxid);
    told = true;
  }
}

}
extern "C" void PortXD_PlayGameSoundId(uint32_t snd) {
  if (snd == 0 || snd_data == nullptr || snd_data_number == nullptr || snd >= *snd_data_number) return;
  const SndData& d = static_cast<const SndData*>(snd_data)[snd];
  if (d.se != 1) return;
  PortSfx_Play(d.fxid, 0x7F, 0x40);
}
extern "C" void PortXD_PlayMenuSound(int event) { PlayMenuSound(0x57, event); }
namespace {
s32 PageSoundMenu() { return sPageFromTitle ? kTitleMenu : 0x57; }

bool MenuLayerMissing(void* window, void* sprite) {
  if (window == nullptr || sprite == nullptr) return false;
  const s32 layer = winSpriteGetLayerID(window, sprite);
  if (GSgfxLayerFindByID(layer) != nullptr) return false;
  const auto* w = static_cast<const WinWorkLayout*>(window);
  const auto* sp = static_cast<const SpriteWorkLayout*>(sprite);
  static std::map<int64_t, bool> told;
  const int64_t key = static_cast<int64_t>(w->menuID) << 16 | static_cast<uint16_t>(sp->id);
  if (!told[key]) {
    told[key] = true;
    unsigned layers = 0;
    for (int i = 0; i < 16; i++) layers |= GSgfxLayerFindByID(i) != nullptr ? 1u << i : 0u;
    std::fprintf(stderr,
                 "[menu guard] menu 0x%X sprite %d (b74 %u) is on layer %d, which doesn't exist: not drawn (game frame "
                 "%u; floor 0x%X state %d, next floor 0x%X, layers 0x%04X; a port/decomp bug, please report)\n",
                 w->menuID, sp->id, sp->b74, layer, PortVI_GetFlipCount(), GSfloorGetCurrent(), floorGetFloorState(),
                 floorGetNextChangeID(), layers);
  }
  return true;
}

}

namespace xd::baglook {
int ShopRowsShown() { return static_cast<int>(bag::kRowsShown); }

static void BagBox(ImDrawList* dl, const Screen& sc, float x0, float y0, float x1, float y1) {
  using kit::Spr;
  constexpr uint32_t S = bag::kSheet;
  Spr(dl, sc, S, 152, 166, 8, 8, x0 + 14.f, y0 + 6.f, x1 - x0 - 28.f, y1 - y0 - 12.f);
  Spr(dl, sc, S, 187, 36, 24, 16, x0, y0, 24, 16);
  Spr(dl, sc, S, 187, 36, 24, 16, x1 - 24.f, y0, -24, 16);
  Spr(dl, sc, S, 187, 36, 24, 16, x0, y1 - 16.f, 24, -16);
  Spr(dl, sc, S, 187, 36, 24, 16, x1 - 24.f, y1 - 16.f, -24, -16);
  Spr(dl, sc, S, 128, 166, 14, 6, x0, y0 + 16.f, 14, y1 - y0 - 31.f);
  Spr(dl, sc, S, 128, 166, 14, 6, x1 - 14.f, y0 + 16.f, 14, y1 - y0 - 31.f);
  Spr(dl, sc, S, 144, 166, 6, 6, x0 + 24.f, y0, x1 - x0 - 48.f, 6);
  Spr(dl, sc, S, 144, 166, 6, 6, x0 + 24.f, y1 - 6.f, x1 - x0 - 48.f, 6);
}

void DrawShop(ImDrawList* dl, const Shop& shop, int& first) {
  const Screen sc = ScreenNow();
  const uint8_t white[4] = {0xF0, 0xF0, 0xF0, 0xFF};
  const uint8_t gold[4] = {0xF8, 0xD8, 0x58, 0xFF};
  FillWindow(dl, IM_COL32(0, 0, 0, 128));
  bag::Frame(dl, sc, 0, nullptr);
  {
    const UseFont font(1);
    kit::TextC(dl, sc, 62.f, 56.f - std::floor(static_cast<float>(sFontW + 1) / 2.f) + 2.f, 248.f, shop.title, white, 1.f, 1);
  }
  kit::Prompt(dl, sc, 380.f, 44.f, {"A"}, shop.prompt.empty() ? std::string(Tr("EXCHANGE")) : shop.prompt);
  const int n = static_cast<int>(shop.rows.size()), shown = std::min(n, ShopRowsShown());
  first = std::clamp(first, std::max(0, shop.cursor - shown + 1), shop.cursor);
  first = std::clamp(first, 0, std::max(0, n - shown));
  for (int i = first; i < first + shown; i++) {
    const ShopRow& r = shop.rows[static_cast<size_t>(i)];
    bag::DrawRow(dl, sc, bag::kRowTop + bag::kPitch * static_cast<float>(i - first), r.label.c_str(), r.value, r.value, i == shop.cursor, false);
  }
  if (first > 0) kit::Spr(dl, sc, bag::kArrows, 23, 1, 13, 8, 180.f, 128.f, 13, 8);
  if (first + shown < n) kit::Spr(dl, sc, bag::kArrows, 23, 48, 13, 8, 180.f, 414.f, 13, 8);
  BagBox(dl, sc, 366.f, 96.f, 628.f, 196.f);
  {
    const UseFont font(1);
    DrawText(dl, sc, 391.f, 108.f, shop.currency.c_str(), gold);
    const float bw = static_cast<float>(TextWidth(shop.balance.c_str()));
    DrawText(dl, sc, 604.f - bw, 136.f, shop.balance.c_str(), white);
    if (!shop.balanceLabel.empty()) DrawText(dl, sc, 391.f, 136.f, shop.balanceLabel.c_str(), white);
    if (!shop.inBag.empty()) {
      const float w = static_cast<float>(TextWidth(shop.inBag.c_str())), fit = std::min(1.f, 213.f / std::max(1.f, w));
      DrawText(dl, sc, 391.f, 164.f + (1.f - fit) * 8.f, shop.inBag.c_str(), white, 1.f, fit);
    }
  }
  bag::DrawDescription(dl, sc, shop.description, shop.descAge);
}
}

namespace xd::ui {
ImVec2 At(float x, float y) { return ScreenNow().At(x, y); }
float Scale() { return ScreenNow().s; }
void Backdrop(ImDrawList* dl) { kit::Backdrop(dl, ScreenNow()); }
void Dim(ImDrawList* dl, uint8_t alpha) { kit::Dim(dl, alpha); }
void Header(ImDrawList* dl, const std::string& title, const std::string& right) { kit::Header(dl, ScreenNow(), title, right); }
void Window(ImDrawList* dl, float x0, float y0, float x1, float y1, bool accent) { kit::Window(dl, ScreenNow(), x0, y0, x1, y1, accent); }
void TitledWindow(ImDrawList* dl, float x0, float y0, float x1, float y1, const std::string& title, bool accent) {
  kit::TitledWindow(dl, ScreenNow(), x0, y0, x1, y1, title, accent);
}
void RowSel(ImDrawList* dl, float x0, float x1, float y, float h, bool cursor) { kit::RowSel(dl, ScreenNow(), x0, x1, y, h, cursor); }
void Cursor(ImDrawList* dl, float cx, float cy) { kit::Cursor(dl, ScreenNow(), cx, cy); }
void Button(ImDrawList* dl, float x, float y, float w, const std::string& label, bool selected, bool enabled) {
  kit::Button(dl, ScreenNow(), x, y, w, label, selected, enabled);
}
void Value(ImDrawList* dl, float x, float y, float w, const std::string& value, bool selected) { kit::Value(dl, ScreenNow(), x, y, w, value, selected); }
void HintBar(ImDrawList* dl, const std::string& hints) { kit::HintBar(dl, ScreenNow(), hints); }
void Ring(ImDrawList* dl, float cx, float cy, float r) { kit::Ring(dl, ScreenNow(), cx, cy, r); }
uint8_t Pulse() { return kit::Pulse(); }
void Text(ImDrawList* dl, float x, float y, const std::string& t, const uint8_t* col, float scale, float maxW, int font) {
  kit::Text(dl, ScreenNow(), x, y, t, col, scale, maxW, static_cast<uint16_t>(font));
}
void TextC(ImDrawList* dl, float x, float y, float w, const std::string& t, const uint8_t* col, float scale, int font) {
  kit::TextC(dl, ScreenNow(), x, y, w, t, col, scale, static_cast<uint16_t>(font));
}
int Para(ImDrawList* dl, float x, float y, float w, const std::string& t, const uint8_t* col, float scale, float pitch, int maxLines) {
  return kit::Para(dl, ScreenNow(), x, y, w, t, col, scale, pitch, maxLines);
}
float Width(const std::string& t, float scale, int font) { return kit::Width(t, scale, static_cast<uint16_t>(font)); }
float Prompt(ImDrawList* dl, float x, float cy, std::initializer_list<const char*> keys, const std::string& word) { return kit::Prompt(dl, ScreenNow(), x, cy, keys, word); }
float Key(ImDrawList* dl, float cx, float cy, const std::string& button, float size) { return kit::Key(dl, ScreenNow(), cx, cy, button, size); }
int NpcPages(const std::string& title, const std::string& text) { return kit::NpcPages(title, text); }
bool NpcMessage(ImDrawList* dl, const std::string& title, const std::string& text, int page) { return kit::NpcMessage(dl, ScreenNow(), title, text, page); }
int ChoiceRowsFit() { return kit::ChoiceRowsFit(); }
void NpcMessageNote(ImDrawList* dl, const std::string& text) { kit::NpcMessageNote(dl, ScreenNow(), text); }
bool HasGlyph(uint32_t cp) { return kit::HasGlyph(cp); }
void ChoiceBox(ImDrawList* dl, const std::vector<std::string>& rows, int cursor, int top) { kit::ChoiceBox(dl, ScreenNow(), rows, cursor, top); }
void BallMark(ImDrawList* dl, float cx, float cy, float size) { kit::BallMark(dl, ScreenNow(), cx, cy, size); }
void ShowPlaceName(const std::string& title, const std::string& sub, int style, float seconds, float delay) { pn::Show(title, sub, style, seconds, delay); }
}

namespace {
#include "auto_save_badge.inc"
void AutoSaveBadge() { asb::Draw(); }
}

void PortXD_TextFitAudit(const char* path);

extern "C" {

const PortMenuPage* pw_script_page() { static const PortMenuPage* p = xd::portwin::ScriptPage(real::MakePage()); return p; }
void PortXD_SettingsMenuInit(void) {
  if (fit::On()) std::atexit(fit::Finish);
  const es::Registry& reg = es::Global();
  PortAudio_SetVolume(static_cast<float>(reg.Int("audio.master_volume").Get()) / 100.f);
  PortXD_AudioCategoriesInit();
  ApplyMenuSoundVolume();
  PortMenu_SetScriptPage(EnvIs("XD_MENU_SCRIPT_PAGE", "online") ? &ot::kPage : EnvIs("XD_MENU_SCRIPT_PAGE", "battle") ? &ol::kPage : EnvIs("XD_MENU_SCRIPT_PAGE", "battle_real") && ol::lr::Page() != nullptr ? ol::lr::Page() : EnvIs("XD_MENU_SCRIPT_PAGE", "mods") ? &mm::kModsPage : EnvIs("XD_MENU_SCRIPT_PAGE", "refusal") ? &ng::kRefusalPage : EnvIs("XD_MENU_SCRIPT_PAGE", "note") ? &ng::kNotePage : EnvIs("XD_MENU_SCRIPT_PAGE", "cheats") ? &cm::kPage : real::Wanted() && pw_script_page() != nullptr ? pw_script_page() : &kPage);
  PortXD_TrainerCardScriptPage();
  if (std::getenv("XD_LOADSCREEN_TEST") != nullptr) PortMenu_SetScriptPage(&ls::kPage);
  PortVideo_SetNoticeDrawer(&kit::Notice);
  PortVideo_SetFrameDrawer(&AutoSaveBadge);
  xd::replay::HookBattles();
  if (xd::picker::Current() == xd::picker::Intent::NewGame) ls::CoverStart(ls::Cover::NewGame, xd::pt::RestartLabel(), "started again for the New Game");
  if (xd::picker::Current() == xd::picker::Intent::Continue) ls::CoverStart(ls::Cover::Continue, "", "started again for the chosen save");
  if (const char* r = std::getenv("XD_ONLINE_ROOM_RESUME"); r != nullptr && r[0] != '\0') ls::CoverRoomResume();
  if (const char* v = std::getenv("XD_MENU_SPRITE_LOG")) sLogMenu = static_cast<int>(std::strtol(v, nullptr, 0));
  if (const char* v = std::getenv("XD_MENU_TEX_PROBE")) sProbeMenu = static_cast<int>(std::strtol(v, nullptr, 0));
  sLookScreen = EnvIs("XD_SETTINGS_LOOK", "screen");
  const char* why = nullptr;
  if (EnvIs("XD_SETTINGS_ENTRY", "1")) {
    sOn = true;
  } else if (EnvIs("XD_SETTINGS_ENTRY", "0")) {
    why = "XD_SETTINGS_ENTRY=0";
  } else if (!reg.Bool("system.settings_entry").Get()) {
    why = "system.settings_entry is off";
  } else if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) {
    why = "XD_REQUIRE_ORIGINAL (comparison run)";
  } else if (EnvSet("XD_REPLAY")) {
    why = "a replay";
  } else if (EnvSet("XD_INPUT_SCRIPT")) {
    why = "scripted presses";
  } else if (EnvSet("XD_RENDER_ICON")) {
    why = "icon pictures";
  } else {
    sOn = true;
  }
  if (sOn || xd::pt::ScreenEnabled() || xd::pt::ChallengesPossible() || xd::pt::EngineQuestionPossible() || xd::pt::TimerWatch() || xd::pt::PickerPossible() || xd::pt::ContinueWatch() || std::getenv("XD_ONLINE_ROOM_RESUME") != nullptr ||
      xd::picker::Current() != xd::picker::Intent::None || xd::replay::Watching() || xd::replay::KeysScripted() || std::getenv("XD_LOCAL_BATTLE_TEST") != nullptr) {
    PortInput_SetPadFilter(Filter);
  }
  if (sOn) {
    std::fprintf(stderr, "[settings menu] SETTINGS after EXIT in the field menu, left of OPTIONS in the title menu; MODS left of SETTINGS\n");
  } else {
    std::fprintf(stderr, "[settings menu] no SETTINGS entry this run (%s)\n", why);
  }
}

u8 PortXD_SndPushGroup(void* prj, u16 gid, void* samples, void* sampdir, void* pool) {
#if defined(XD_ADDR_WINDOW) && defined(XD_WINDOW_STANDIN)
  {
    const uint64_t a = reinterpret_cast<uint64_t>(prj), d = reinterpret_cast<uint64_t>(sampdir);
    if (std::getenv("XD_WINDOW_LOG_GROUPS") != nullptr) {
      std::fprintf(stderr, "[window] sndPushGroup group %u: project %p, sample directory %p, samples %p, pool %p\n", gid, prj, sampdir, samples, pool);
    }
    if ((a >= 0x80000000ull && a < 0x100000000ull) || (d >= 0x80000000ull && d < 0x100000000ull)) {
      PortWin_Note("sndPushGroup was given a raw GameCube address as the project or the sample directory (value = group id)", gid);
    }
  }
#endif
  const u8 ok = sndPushGroup(prj, gid, samples, sampdir, pool);
  if (ok) PortSfx_NoteGroup(prj, gid, sampdir, pool);
  return ok;
}

void PortXD_WideMenuSprite(const void* window, const void* sprite);
void PortXD_WideMenuSpriteDone(void);
static void MenuWinSpriteDraw(void* window, void* sprite);
bool PortXD_MegaRowSprite(void* window, void* sprite, void (*draw)(void*, void*));
void PortXD_MenuWinSpriteDraw(void* window, void* sprite) {
  PortXD_WideMenuSprite(window, sprite);
  if (!PortXD_MegaRowSprite(window, sprite, &MenuWinSpriteDraw)) MenuWinSpriteDraw(window, sprite);
  PortXD_WideMenuSpriteDone();
}
static void MenuWinSpriteDraw(void* window, void* sprite) {
  LogSprite(static_cast<const WinWorkLayout*>(window), static_cast<const SpriteWorkLayout*>(sprite));
  if (MenuLayerMissing(window, sprite)) return;
  if (sOn && IsTitleMenu(window)) {
    auto* w = static_cast<WinWorkLayout*>(window);
    auto* sp = static_cast<SpriteWorkLayout*>(sprite);
    const uint32_t flip = PortVI_GetFlipCount();
    if (sTitleBuilding.flip != flip) {
      sTitleBuilding = TitleCapture{};
      sTitleBuilding.flip = flip;
    }
    KeepOptionsPictures();
    const s16 id = sp->id, y = sp->y;
    if (sTitleSelected && id == kOptFrame) sp->y = -4000;
    winSpriteDraw(window, sprite);
    sp->y = y;
    TitleCapture& c = sTitleBuilding;
    if (id == kOptBox) c.box = ShotOf(w, sp, y);
    else if (id == kOptFrame) c.frame = ShotOf(w, sp, y);
    else if (id == kOptText) c.text = ShotOf(w, sp, y);
    else if (id == kTitleInfo) c.info = ShotOf(w, sp, y);
    c.any = c.box.valid;
    return;
  }
  const FieldMenu* m = sOn ? MenuOf(window) : nullptr;
  if (m == nullptr) {
    winSpriteDraw(window, sprite);
    return;
  }
  auto* w = static_cast<WinWorkLayout*>(window);
  auto* sp = static_cast<SpriteWorkLayout*>(sprite);
  const uint32_t flip = PortVI_GetFlipCount();
  if (sBuilding.flip != flip || sBuilding.menu != m) {
    sBuilding = Capture{};
    sBuilding.menu = m;
    sBuilding.flip = flip;
  }
  const s16 id = sp->id;
  const s16 y = sp->y;
  const bool hide = sSel != 0 && (id == m->bar || id == m->flash || id == m->hand);
  const s16 h = sp->h;
  if (id == m->cap) {
    sp->y = static_cast<s16>(y + kRow * ExtraRows());
  } else if (id == m->side) {
    sp->h = static_cast<s16>(h + kRow * ExtraRows());
  } else if (hide) {
    sp->y = -4000;
  }
  winSpriteDraw(window, sprite);
  sp->y = y;
  sp->h = h;
  Capture& c = sBuilding;
  if (id == m->button) c.button = ShotOf(w, sp, y);
  else if (id == m->bar) c.bar = ShotOf(w, sp, y);
  else if (id == m->flash) {
    c.flash = ShotOf(w, sp, y);
    if (c.flash.valid && flip > sLastRotFlip) {
      float d = sp->rot - sLastRot;
      if (flip - sLastRotFlip <= 2 && d > 0.f && d < 1.f) sFlashSpeed = d / (flip - sLastRotFlip) * 30.f;
      sLastRot = sp->rot;
      sLastRotFlip = flip;
    }
  } else if (id == m->text) c.text = ShotOf(w, sp, y);
  else if (id == m->hand) c.hand = ShotOf(w, sp, y);
  c.any = c.button.valid;
}

s32 PortXD_FieldMenuPrint2(s32 layer, s32 x, s32 y, s32 color, u32 msg) {
  if (sOn && sSel != 0 && msg == 0x429B) {
    color = static_cast<s32>((static_cast<u32>(color) & 0xFFFFFF00u) | 0x80u);
  }
  return GSmsgPrint2(layer, x, y, static_cast<u32>(color), msg);
}

void PortXD_TitleMenuPrint2(s32 layer, s32 x, s32 y, s32 color, s32 msg) {
  if (sOn && sTitleSelected && static_cast<u32>(msg) == kOptionsInfoMsg) {
    color = static_cast<s32>(static_cast<u32>(color) & 0xFFFFFF00u);
  }
  GSmsgPrint2(layer, x, y, static_cast<u32>(color), static_cast<u32>(msg));
}

void DrawCoopTag(ImDrawList* dl);
void PortXD_SettingsMenuOverlay(void) {
  static const auto envCopy = [](const char* name) { const char* v = std::getenv(name); return v != nullptr ? new std::string(v) : nullptr; };
  static const std::string* const textFitAudit = envCopy("XD_TEXT_FIT_AUDIT");
  static const std::string* const sfxGameTest = envCopy("XD_SFX_GAME_TEST");
  static const std::string* const noticeTest = envCopy("XD_NOTICE_TEST");
  static const std::string* const noteTest = envCopy("XD_NOTE_TEST");
  static const std::string* const placeNameTest = envCopy("XD_PLACE_NAME_TEST");
  if (const char* a = textFitAudit != nullptr ? textFitAudit->c_str() : nullptr) {
    static bool done = false;
    if (!done && a[0] != '\0' && ImGui::GetCurrentContext() != nullptr) {
      done = true;
      PortXD_TextFitAudit(a);
    }
  }
  ProbeItems();
  xd::scriptext::DrawPage();
  xd::scriptext::DrawHud(sShown.any || windowSearchID(windowGetActiveID()) != nullptr);
  ol::DrawLocalCover();
  if (const char* t = sfxGameTest != nullptr ? sfxGameTest->c_str() : nullptr) {
    static bool done = false;
    unsigned frame = 0, snd = 0;
    if (!done && std::sscanf(t, "%u:%u", &frame, &snd) == 2 && PortVI_GetFlipCount() >= frame) {
      done = true;
      std::fprintf(stderr, "[settings menu] XD_SFX_GAME_TEST: the game plays sound %u at game frame %u\n", snd,
                   PortVI_GetFlipCount());
      GSsndPlayNow(snd);
    }
  }
  if (const char* t = noticeTest != nullptr ? noticeTest->c_str() : nullptr) {
    static bool done = false;
    unsigned frame = 0;
    int at = 0;
    if (!done && std::sscanf(t, "%u:%n", &frame, &at) == 1 && at > 0 && PortVI_GetFlipCount() >= frame) {
      done = true;
      PortVideo_Notice(t + at, 6.0);
    }
  }
  if (const char* t = noteTest != nullptr ? noteTest->c_str() : nullptr) {
    static bool done = false;
    unsigned frame = 0;
    float seconds = 0.f;
    int at = 0;
    if (!done && std::sscanf(t, "%u:%f:%n", &frame, &seconds, &at) == 2 && at > 0 && PortVI_GetFlipCount() >= frame) {
      done = true;
      PortXD_ShowNote(t + at, seconds);
    }
  }
  xd::replay::BarFrame();
  if (xd::replay::BarView bar; xd::replay::BarGet(&bar)) xd::replay::DrawBar(bar);
  DrawCoopTag(port_imgui::Background());
  if (!PortMenu_Active()) ng::DrawNote();
  if (const char* t = placeNameTest != nullptr ? placeNameTest->c_str() : nullptr) {
    static bool done = false;
    unsigned frame = 0;
    int st = 0, at = 0;
    if (!done && std::sscanf(t, "%u:%d:%n", &frame, &st, &at) == 2 && at > 0 && PortVI_GetFlipCount() >= frame) {
      done = true;
      const std::string all = t + at;
      const size_t bar = all.find('|');
      pn::Show(all.substr(0, bar), bar == std::string::npos ? std::string() : all.substr(bar + 1), st, 3.f, 0.f);
    }
  }
  pn::Draw();
  if (!PortMenu_Active()) ls::CoverDraw();
  if (!sOn || PortMenu_Active()) return;
  const uint32_t flip = PortVI_GetFlipCount();
  if (sTitleBuilding.any) sTitleShown = sTitleBuilding;
  const auto* active = static_cast<const WinWorkLayout*>(windowSearchID(windowGetActiveID()));
  const bool titleInFront = active == nullptr || IsTitleMenu(active);
  if (sTitleShown.any && flip <= sTitleShown.flip + 2 && titleInFront) {
    DrawTitleEntry(port_imgui::Background(), sTitleShown, sTitleSelected && !sTitleMods);
  } else {
    sTitleShown.any = false;
  }
  if (sBuilding.any) sShown = sBuilding;
  if (!sShown.any || flip > sShown.flip + 2) {
    sShown.any = false;
    return;
  }
  Capture shown = sShown;
  if (sFrozenValid && flip <= sClosedFlip + 1 && std::fabs(PortVideo_WideScale() - sFrozenWide) > 0.001f) {
    const int d = sFrozenShift - shown.button.shift;
    for (Shot* sh : {&shown.button, &shown.bar, &shown.flash, &shown.text, &shown.hand}) sh->offX = static_cast<s16>(sh->offX + d);
  }
  DrawEntry(port_imgui::Background(), shown, sSel);
}

}

void PortXD_RegisterOnlineBattlePage(const PortMenuPage* page) { ex::sBattle = page; }
namespace xd::online {
void SpectatorDriveVsMenus() { ::ol::D = ::ol::Driver(); ::ol::D.on = true; PortInput_SetPadFilter(Filter); }
void LobbyBattleOver() { if (!::ol::lr::OpenResultPage()) PortMenu_Open(&::ol::kResultPage); }
}
int PortXD_OnlineScreenKind() { return sOnlineKind; }
bool PortXD_OpenOnlineTrade() { ot::sLive = false; return PortMenu_Open(&ot::kPage); }
bool PortXD_OpenOnlineTradeLive() {
  ot::sLive = true;
  if (!PortMenu_Open(&ot::kPage)) { ot::sLive = false; return false; }
  return true;
}
bool PortXD_PcTradeAvailable() { return sOn; }
bool PortXD_OpenNewGameSetup() {
  if (ng::nr::Wanted() && xd::portwin::OpenPage(ng::nr::MakePage())) return true;
  return PortMenu_Open(&ng::kSetupPage);
}
bool PortXD_OpenSavePicker() { return sp::Open() && PortMenu_Open(&sp::kPage); }
extern "C" {
bool PortXD_VsRowEnabled(void) { return sOn && ex::sBattle != nullptr; }
int PortXD_VsRowChosenMode(void);
void PortXD_VsRowPad(PADStatus* status, void* window);
int32_t PortXD_VsMenuExtraSelected(void) {
  if (const int mode = PortXD_VsRowChosenMode(); mode >= 0) {
    return xd::modmode::Enter(static_cast<size_t>(mode)) ? 1 : 0;
  }
  if (!PortXD_VsRowEnabled()) return 0;
  if (menuIsCheck(0x118) == 1) menuCloseCustom(0x118, 2, 1);
  sPageFromTitle = true;
  std::fprintf(stderr, "[online lobby] VS MODE > ONLINE BATTLE chosen: opening the lobby\n");
  return PortMenu_Open(ex::sBattle) ? 1 : 0;
}
}

extern "C" int PortXD_ActiveWindowState(int* id) {
  const auto* w = static_cast<const WinWorkLayout*>(windowSearchID(windowGetActiveID()));
  if (w == nullptr) return -1;
  *id = w->menuID;
  return static_cast<int>(w->state) + 256 * static_cast<int>(w->pad_a4);
}
extern "C" void PortInput_SettingsNote(const char* list);
namespace realq {
using xd::realwin::Win;
bool TitleUp() {
  const auto* w = static_cast<const WinWorkLayout*>(windowSearchID(windowGetActiveID()));
  return IsTitleMenu(w) && w->state == 2 && w->pad_a4 == 0;
}
bool Real() { return xd::realwin::Ready() && !ls::CoverActive(); }
bool HideTitleOn() {
  static const bool on = [] { const char* e = std::getenv("XD_REALWIN_TITLE_HIDE"); return e == nullptr || e[0] != '0'; }();
  return on;
}
void HideTitle(bool hide, bool goOn = false) {
  if (!HideTitleOn()) return;
  if (!hide && goOn) {
    std::fprintf(stderr, "[real windows] title menu buttons left hidden: CONTINUE goes on\n");
    return;
  }
  if (hide) {
    menuSetDisp(kTitleMenu, 0);
    menuTitleCloseSelectAnime();
  } else {
    menuTitleOpenSelectAnime();
    menuSetDisp(kTitleMenu, 1);
  }
  std::fprintf(stderr, "[real windows] title menu buttons %s\n", hide ? "hidden" : "shown again");
}
std::string MissingText() {
  std::string list;
  for (const std::string& p : xd::pt::ContinueProblems()) list += (list.empty() ? "" : "; ") + p;
  return Fmt(Tr("This save was started with mods that are missing or changed: %s. Carry on without them? (It can change the game.)"), list.c_str());
}
}
bool PortXD_OpenContinueQuestion() {
  if (realq::Real()) {
    xd::realwin::Queue("continue question (mods)", realq::TitleUp, [] {
      realq::HideTitle(true);
      const int r = xd::realwin::YesNo(realq::Win::Menu, realq::MissingText(), true, true);
      realq::HideTitle(false, r == 0);
      if (r < 0) std::fprintf(stderr, "[playthrough] the CONTINUE question could not be shown: not carried on\n");
      xd::pt::ContinueAnswer(r == 0);
    }, true);
    return true;
  }
  return PortMenu_Open(&ng::kQuestionPage);
}
bool PortXD_OpenContinueRefusal(const std::string& head, const std::string& red, const std::string& soft, const std::string& who) {
  if (realq::Real()) {
    const std::string text = head + "\f" + red + "\f" + soft;
    xd::realwin::Queue("continue refusal", realq::TitleUp, [text] {
      realq::HideTitle(true);
      xd::realwin::Say(realq::Win::Menu, text);
      realq::HideTitle(false);
    }, true);
    return true;
  }
  ng::sRefusal = {head, red, soft, who};
  return PortMenu_Open(&ng::kRefusalPage);
}
bool PortXD_OpenEngineQuestion() {
  if (realq::Real()) {
    xd::realwin::Queue("continue question (Faithful or Enhanced)", realq::TitleUp, [] {
      ng::EOpen(nullptr);
      std::string text;
      for (const std::string& page : ng::ePages) text += (text.empty() ? "" : "\f") + page;
      realq::HideTitle(true);
      const int r = xd::realwin::Choose(realq::Win::Menu, text, {ng::kEngineChoices[0], ng::kEngineChoices[1]}, 0, true, true);
      realq::HideTitle(false, r == 0 || r == 1);
      ng::eAnswer = r == 0 ? 1 : r == 1 ? 2 : 0;
      const std::string before = es::Global().ReplayText();
      ng::EClose(nullptr);
      if (const std::string after = es::Global().ReplayText(); after != before) PortInput_SettingsNote(after.c_str());
    }, true);
    return true;
  }
  return PortMenu_Open(&ng::kEnginePage);
}
bool PortXD_ContinueNoteReal(const std::string& text) {
  if (!realq::Real()) return false;
  xd::realwin::Queue("continue note", realq::TitleUp, [text] {
    realq::HideTitle(true);
    xd::realwin::Say(realq::Win::Menu, text);
    realq::HideTitle(false, true);
    xd::pt::ContinueGoOn();
  }, true);
  return true;
}
bool PortXD_OpenStarterPick() { return PortMenu_Open(&ng::sk::kPage); }
bool PortXD_OpenStarterChoose(int two) {
  ng::sch::two = two != 0;
  return PortMenu_Open(&ng::sch::kPage);
}
bool PortXD_ShowRuleMessage(const std::string& text) {
  if (PortMenu_Active() || PortMenu_Pending()) return false;
  if (const int r = xd::realwin::Rule(text); r >= 0) return r == 1;
  ng::ruleText = text;
  return PortMenu_Open(&ng::kRulePage);
}
extern "C" bool PortXD_OpenSaveStatesMenu(void) { return PortMenu_Open(&ss::kPage); }
extern "C" bool PortXD_OpenCheatMenu(void) {
  if (!PortXD_CheatsEnabled()) return false;
  return PortMenu_Open(&cm::kPage);
}

extern "C" bool PortXD_OpenSettingsPageForTouch(void) {
  sPageFromTitle = false;
  return PortMenu_Open(&kPage);
}

extern "C" int menuPcBoxPeekCursor(int* box, int* place, int* state, int* holding, int* quick, void** under);
int32_t windowGetActiveID(void);
struct CMenuGlobalState;
void menuReliveHallExecFromPcBox(CMenuGlobalState&);
static std::atomic<int> sPurifyOpen{0};
void PortXD_ReliveHallExec(CMenuGlobalState& s) {
  sPurifyOpen.fetch_add(1);
  xd::challenges::PurifyChamberOpen(&s);
  menuReliveHallExecFromPcBox(s);
  xd::challenges::PurifyChamberClosed();
  sPurifyOpen.fetch_sub(1);
}
extern "C" uint32_t PortXD_TouchContext(void) {
  constexpr uint32_t kDpadBit = 1u << 1, kXBit = 1u << 4, kZBit = 1u << 6, kLBit = 1u << 7, kRBit = 1u << 8;
  static int32_t sLastId = -2;
  static const bool log = std::getenv("XD_TOUCH_CONTEXT_LOG") != nullptr;
  const int32_t id = windowGetActiveID();
  if (log && id != sLastId) {
    sLastId = id;
    std::fprintf(stderr, "[touch context] the game's active window: menu id 0x%X\n", static_cast<unsigned>(id));
  }
  if (PortMenu_Active()) return kLBit | kRBit | kZBit | kXBit | kDpadBit;
  int box = 0, place = 0, state = 0, holding = 0, quick = 0;
  void* under = nullptr;
  if (menuPcBoxPeekCursor(&box, &place, &state, &holding, &quick, &under) != 0) return kLBit | kRBit | kZBit;
  if (sPurifyOpen.load() > 0) return kLBit | kRBit | kZBit;
  return 0;
}

extern "C" bool PortXD_LandingCoverActive(void) { return ls::CoverActive(); }
void PortXD_ShowNote(const std::string& text, float seconds) {
  ng::noteText = text;
  ng::noteUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(static_cast<int>(seconds * 1000.f));
}

void DrawBarOn(ImDrawList* dl, const xd::replay::BarView& v);
void xd::replay::DrawBar(const xd::replay::BarView& v) { DrawBarOn(port_imgui::Background(), v); }
void DrawBarOn(ImDrawList* dl, const xd::replay::BarView& v) {
  const Screen sc = ScreenNow();
  const uint8_t amber[4] = {0xFF, 0xB8, 0x30, 0xFF};
  float left = 0.f, right = 640.f;
  kit::WideSpan(sc, left, right);
  const bool edges = es::Global().Find("video.widescreen_edge_menus") != es::kNoSetting && es::Global().Bool("video.widescreen_edge_menus").Get() &&
                     PortVideo_WideScale() > 1.001f;
  const float x0 = (edges ? left : 0.f) + 17.f, x1 = (edges ? right : 640.f) - 17.f;
  const auto glass = [&](float ax, float ay, float bx, float by) {
    if (!kit::Nine(dl, sc, kit::kMsgMenu, kit::kMsgFirst, kit::kMsgLast, ax, ay, bx, by, 255, 120)) kit::Window(dl, sc, ax, ay, bx, by, false, 200);
  };
  std::string turnText = Fmt(Tr("TURN %d / %d"), std::max(1, v.turn), std::max(v.turns, std::max(1, v.turn)));
  if (v.turns == 0) turnText = Fmt(Tr("TURN %d"), std::max(1, v.turn));
  char speedText[16];
  std::snprintf(speedText, sizeof speedText, v.speed < 1.f ? (v.speed < 0.3f ? "x0.25" : "x0.5") : "x%d", static_cast<int>(v.speed + 0.5f));
  if (!v.full) {
    std::string right2 = v.paused ? std::string(Tr("PAUSED")) : v.speed != 1.f ? std::string(speedText) : std::string();
    const float w = kit::Width(turnText, 1.f, 1) + (right2.empty() ? 0.f : 22.f + kit::Width(right2, 1.f, 1)) + 44.f;
    const float tx = 320.f - w / 2.f;
    glass(tx, 4.f, tx + w, 38.f);
    kit::Text(dl, sc, tx + 22.f, 9.f, turnText, kit::kText, 1.f, 0.f, 1);
    if (!right2.empty()) kit::Text(dl, sc, tx + 22.f + kit::Width(turnText, 1.f, 1) + 22.f, 9.f, right2, v.paused ? kit::kText : amber, 1.f, 0.f, 1);
    return;
  }
  const float oy = -64.f;
  const std::string state = v.finished ? std::string(Tr("FINISHED")) : v.paused ? std::string(Tr("PAUSED")) : std::string(Tr("PLAYING"));
  const float tabW = kit::Width(turnText, 1.f, 1) + 26.f + kit::Width(state, 1.f, 1) + 44.f;
  glass(x0, 320.f + oy, x0 + tabW, 354.f + oy);
  kit::Text(dl, sc, x0 + 22.f, 325.f + oy, turnText, kit::kText, 1.f, 0.f, 1);
  kit::Text(dl, sc, x0 + 22.f + kit::Width(turnText, 1.f, 1) + 26.f, 325.f + oy, state, kit::kText, 1.f, 0.f, 1);
  if (v.camera) kit::Text(dl, sc, x0 + tabW + 14.f, 326.f + oy, Tr("CAMERA"), amber, 0.85f, 0.f, 1);
  glass(x0, 361.f + oy, x1, 440.f + oy);
  const float tx0 = x0 + 38.f, tx1 = x1 - 38.f, ty0 = 369.f + oy, ty1 = 385.f + oy;
  kit::Spr(dl, sc, 0x16BE, 2, 15, 10, 17, x0 + 16.f, 368.5f + oy, 10, 17);
  kit::Spr(dl, sc, 0x16BE, 2, 15, 10, 17, x1 - 26.f, 368.5f + oy, -10, 17);
  dl->AddRectFilled(sc.At(tx0 - 1.f, ty0 - 1.f), sc.At(tx1 + 1.f, ty1 + 1.f), IM_COL32(0xB8, 0xB8, 0xC0, 0xE0), 2.f * sc.s);
  dl->AddRectFilled(sc.At(tx0, ty0), sc.At(tx1, ty1), IM_COL32(0x18, 0x18, 0x1C, 0xF0), 1.5f * sc.s);
  const int turns = std::max(v.turns, std::max(1, v.turn));
  const float seg = (tx1 - tx0) / static_cast<float>(turns);
  const int cur = std::clamp(v.turn, 1, turns);
  const float knobX = tx0 + seg * (static_cast<float>(cur) - 0.5f);
  dl->AddRectFilled(sc.At(tx0, ty0 + 1.f), sc.At(std::min(tx1, knobX), ty1 - 1.f), IM_COL32(0x22, 0xE0, 0x22, 0xFF));
  for (int i = 1; i < turns; i++) {
    const float tx = tx0 + seg * static_cast<float>(i);
    dl->AddLine(sc.At(tx, ty0 + 1.f), sc.At(tx, ty1 - 1.f), IM_COL32(0x10, 0x10, 0x14, 0xC0), std::max(1.f, 0.6f * sc.s));
  }
  kit::Spr(dl, sc, 0x16BD, 1, 144, 31, 31, knobX - 12.f, (ty0 + ty1) / 2.f - 13.f, 24, 24);
  const bool all = seg >= 17.f;
  for (int i = 1; i <= turns; i++) {
    if (!all && i != 1 && i != turns && i != cur && i % 5 != 0) continue;
    if (!all && i != cur && std::abs(i - cur) < 2) continue;
    const std::string n = std::to_string(i);
    const bool now = i == cur;
    const float sz = now ? 0.62f : 0.5f;
    const float w = kit::Width(n, sz, now ? 1 : 0);
    kit::Text(dl, sc, tx0 + seg * (static_cast<float>(i) - 0.5f) - w / 2.f, 388.f + oy, n, now ? kit::kText : kit::kDim, sz, 0.f, now ? 1 : 0);
  }
  const float cy = 417.f + oy;
  float px = x0 + 30.f;
  px += kit::Key(dl, sc, px + 11.f, cy, "L", 1.f) + 6.f;
  kit::Text(dl, sc, px, cy - 10.f, Tr("SPEED"), kit::kText, 0.85f, 0.f, 1);
  px += kit::Width(Tr("SPEED"), 0.85f, 1) + 10.f;
  kit::Text(dl, sc, px, cy - 10.f, speedText, amber, 0.85f, 0.f, 1);
  px += kit::Width(speedText, 0.85f, 1) + 10.f;
  kit::Key(dl, sc, px + 11.f, cy, "R", 1.f);
  const std::string play = v.finished ? std::string() : v.paused ? std::string(Tr("PLAY")) : std::string(Tr("PAUSE"));
  if (!play.empty()) {
    const float pw = 26.f + kit::Width(play, 0.85f, 1);
    const float cx = (x0 + x1) / 2.f - pw / 2.f;
    kit::Key(dl, sc, cx + 11.f, cy, "A", 1.f);
    kit::Text(dl, sc, cx + 29.f, cy - 10.f, play, kit::kText, 0.85f, 0.f, 1);
  }
  const float hw = 26.f + kit::Width(Tr("HIDE"), 0.85f, 1);
  const float hx = x1 - 34.f - hw;
  kit::Key(dl, sc, hx + 11.f, cy, "Y", 1.f);
  kit::Text(dl, sc, hx + 29.f, cy - 10.f, Tr("HIDE"), kit::kText, 0.85f, 0.f, 1);
}

extern "C" int PortXD_CoopTag(void);
extern "C" int PortXD_CoopTagShift(void);
void DrawCoopTag(ImDrawList* dl) {
  const int who = PortXD_CoopTag();
  if (who == 0) return;
  const Screen sc = ScreenNow();
  const float dx = static_cast<float>(PortXD_CoopTagShift());
  const uint8_t base[2][3] = {{52, 118, 232}, {226, 62, 62}};
  const uint8_t* c = base[who - 1];
  const uint8_t light[4] = {static_cast<uint8_t>(std::min(255, c[0] * 5 / 4 + 40)), static_cast<uint8_t>(std::min(255, c[1] * 5 / 4 + 40)),
                            static_cast<uint8_t>(std::min(255, c[2] * 5 / 4 + 40)), 0xFF};
  dl->AddRect(sc.At(dx + 17.f, 324.f), sc.At(dx + 404.f, 360.f), IM_COL32(c[0], c[1], c[2], 0xE6), 18.f * sc.s, 0, 3.f * sc.s);
  const std::string t = Fmt(Tr("PLAYER %d"), who);
  const float w = kit::Width(t, 0.8f, 1);
  kit::Text(dl, sc, dx + 385.f - 8.f - w, 334.f, t, light, 0.8f, 0.f, 1);
}

extern "C" void PortLog_Flush(void);
void PortXD_TextFitAudit(const char* path) {
  FILE* out = std::fopen(path, "w");
  if (out == nullptr) return;
  fit::sFit.out = out;
  ImDrawList tmp(ImGui::GetDrawListSharedData());
  const Screen sc = ScreenNow();
  long cases = 0, problems = 0, cuts = 0, narrowed = 0, shorts = 0;
  std::string lang;
  const std::function<void(const std::string&, const std::function<void()>&)> run = [&](const std::string& scene, const std::function<void()>& fn) {
    tmp._ResetForNewFrame();
    fit::sFit.scene = lang + " " + scene;
    fit::sFit.noDraw = true;
    fit::sFit.text.clear(), fit::sFit.art.clear(), fit::sFit.regions.clear(), fit::sFit.notes.clear();
    fn();
    fit::sFit.noDraw = false;
    const std::vector<std::string> bad = fit::Check();
    for (const std::string& n : fit::sFit.notes) {
      if (n[0] == 'C') cuts++, std::fprintf(out, "[textfit] scrolled-or-cut %s: %s\n", fit::sFit.scene.c_str(), n.c_str() + 1);
      else if (n[0] == 'N') narrowed++, std::fprintf(out, "[textfit] narrowed %s: %s\n", fit::sFit.scene.c_str(), n.c_str() + 1);
      else shorts++;
    }
    for (const std::string& b : bad) std::fprintf(out, "[textfit] %s\n", b.c_str());
    fit::sFit.scene.clear();
    problems += static_cast<long>(bad.size());
    cases++;
  };
  fit::sFit.audit = true;
  fit::sFit.checked = 0;
  for (const char* id : {"en", "fr", "de", "it", "es", "ja"}) {
    engine::i18n::SetLanguage(id);
    lang = id;
    std::fprintf(out, "[textfit] language %s\n", id);
    for (const Row& r : kRows) {
      if (r.id == nullptr) continue;
      const auto forms = RowValueForms(r);
      for (const auto& f : forms) {
        for (int sel = 0; sel < 2; sel++) {
          run(std::string("bag ") + r.id + " = '" + f.first + "' sel" + std::to_string(sel), [&] {
            bag::DrawRow(&tmp, sc, bag::kRowTop, r.label(), f.first, f.second, sel != 0,
                         sel != 0 && !f.first.empty() && !IsSpecialRow(r) && !IsActionRow(r.id));
          });
        }
      }
      const std::string d = Description(r);
      int pages = 1;
      {
        const UseFont f(1);
        pages = std::max(1, (static_cast<int>(WrapPaged(d, 210.f, 196.f, 3).size()) + 2) / 3);
      }
      for (int pg = 0; pg < pages; pg++) run(std::string("bag desc ") + r.id + " page " + std::to_string(pg), [&] { bag::DrawDescription(&tmp, sc, d, 0.f, pg); });
      if (TwoChoices(r)) {
        std::string l, rt;
        ChoiceNames(r, l, rt);
        for (int set = 0; set < 2; set++) {
          for (int sel = 0; sel < 2; sel++) {
            run(std::string("title ") + r.id + " two choices set" + std::to_string(set) + " sel" + std::to_string(sel), [&] {
              DrawScreenRow(&tmp, sc, 120.f, r.label(), sel != 0, 255, set, l, rt, "", "");
            });
          }
        }
      } else {
        for (const auto& f : forms) {
          for (int sel = 0; sel < 2; sel++) {
            run(std::string("title ") + r.id + " = '" + f.first + "' sel" + std::to_string(sel),
                [&] { DrawScreenRow(&tmp, sc, 120.f, r.label(), sel != 0, 255, -1, "", "", f.first, f.second); });
          }
        }
      }
      int tpages = 1;
      {
        const UseFont f(kScrInfoFont);
        tpages = std::max(1, (static_cast<int>(WrapPaged(d, 446.f, 446.f, 2).size()) + 1) / 2);
      }
      for (int pg = 0; pg < tpages; pg++) run(std::string("title desc ") + r.id + " page " + std::to_string(pg), [&] { DrawScreenDesc(&tmp, sc, d, 0.f, pg); });
    }
    for (int sec = 0; sec < secs::kSections; sec++) {
      run(std::string("bag plate ") + secs::SectionName(sec), [&] { bag::Plate(&tmp, sc, secs::SectionName(sec)); });
      run(std::string("title header ") + secs::SectionName(sec), [&] { DrawScreenHeader(&tmp, sc, secs::SectionName(sec)); });
    }
    run("bag plate MODS", [&] { bag::Plate(&tmp, sc, Tr("MODS")); });
    run("bag prompt", [&] { kit::Prompt(&tmp, sc, 380.f, 44.f, {"L", "R"}, Tr("PAGE")); });
    for (const char* label : {"DEX HELPER", "Quick heal", "An action with a really long name that goes on and on and on for ever"}) {
      for (int sel = 0; sel < 2; sel++) run(std::string("mods list '") + label + "' sel" + std::to_string(sel), [&] { bag::DrawRow(&tmp, sc, bag::kRowTop, label, "", "", sel != 0, false); });
    }
    cm::Audit(run, &tmp, sc);
    ss::Audit(run, &tmp, sc);
    cw::Audit(run, &tmp, sc);
    run("mods list desc", [&] { bag::DrawDescription(&tmp, sc, Fmt(Tr("From the mod %s. Press A to use it."), "A mod with a rather long name indeed"), 0.f, 0); });
    ng::Audit(run, &tmp, sc);
    for (int turns : {0, 3, 22, 99}) {
      for (int full = 0; full < 2; full++) {
        for (int st = 0; st < 4; st++) {
          xd::replay::BarView v;
          v.turn = turns == 0 ? 7 : std::max(1, turns / 2), v.turns = turns, v.full = full != 0, v.paused = st == 1, v.finished = st == 2, v.camera = st == 3;
          v.speed = st == 1 ? 0.25f : 16.f;
          run("replay bar turns " + std::to_string(turns) + " full" + std::to_string(full) + " state" + std::to_string(st), [&] { DrawBarOn(&tmp, v); });
        }
      }
    }
  }
  fit::sFit.audit = false;
  std::fprintf(out, "[textfit] AUDIT: %ld cases, %ld problems (%ld cut, %ld narrowed, %ld short forms used)\n", cases, problems, cuts, narrowed, shorts);
  std::fclose(out);
  std::fprintf(stderr, "[textfit] audit written to %s: %ld cases, %ld problems\n", path, cases, problems);
  std::fflush(stderr);
  PortLog_Flush();
  std::_Exit(problems == 0 ? 0 : 3);
}

extern "C" float PortXD_GameTextWidth(const char* text, float scale) { return kit::Width(text, scale, 0); }
extern "C" void PortXD_GameText(float x, float y, const char* text, uint8_t r, uint8_t g, uint8_t b, uint8_t a, float scale) {
  const Screen sc = ScreenNow();
  const uint8_t col[4] = {r, g, b, a};
  kit::Text(port_imgui::Foreground(), sc, x, y, text, col, scale, 0.f, 0);
}
