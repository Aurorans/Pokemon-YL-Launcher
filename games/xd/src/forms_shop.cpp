#include "xd_forms.h"
#include "xd_gen57.h"
#include "xd_gen4.h"
#include "xd_gen_rules.h"
#include "xd_held_items.h"
#include "xd_hidden_ability.h"
#include "xd_xg.h"
#include "xd_modern_types.h"
#include "xd_playthrough.h"
#include "xd_pokedex.h"
#include <game/winwork.h>

#include <algorithm>
#include <cstdint>
#include <set>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

extern "C" {
extern uint16_t* shopGoods;
extern uint32_t* shopGoods_number;
struct PortShopData { uint8_t unk0, mode; uint16_t goodsIdx; };
extern PortShopData* shopData;
uint8_t* itemDataBiosGetPtr(uint16_t item);
uint32_t itemDataBiosGetItemSoubiDataId(uint8_t* item);
uint32_t itemDataBiosGetCoupon(uint8_t* item);
}

namespace xd::forms {
constexpr uint32_t kSpare = 220;
uint32_t ShopSpareRows() { return kSpare; }
constexpr bool kGen4DeskPages = true;
bool Gen4DeskPages() {
  static const bool on = [] {
    const char* e = std::getenv("XD_DESK_PAGES");
    return e != nullptr && e[0] != 0 ? e[0] == '1' : kGen4DeskPages;
  }();
  return on;
}
static bool sSpareAdded = false;
void SetShopSpareRowsAdded(bool added) { sSpareAdded = added; }
bool ShopSpareRowsAdded() { return sSpareAdded; }
}

extern "C" void (*PortXD_ShopTablesLinkedHook)(void);
static void ShopTablesLinked();
namespace { struct Register { Register() { PortXD_ShopTablesLinkedHook = &ShopTablesLinked; } } sRegister; }
static void LogShops(const char* tag = "[shops]") {
  const char* on = std::getenv("XD_SHOP_LOG");
  if (on == nullptr || on[0] != '1' || shopGoods == nullptr || shopGoods_number == nullptr || shopData == nullptr) return;
  for (int d = 0; d < 21; d++) {
    std::string line;
    const uint32_t from = shopData[d].goodsIdx;
    for (uint32_t i = from; i < *shopGoods_number && shopGoods[i] != 0 && i < from + 120; i++) line += " " + std::to_string(shopGoods[i]);
    std::fprintf(stderr, "%s shop %d (mode %u):%s\n", tag, d, static_cast<unsigned>(shopData[d].mode), line.c_str());
  }
}
namespace {
struct ShopPage { uint32_t msg; uint32_t start; uint32_t count; };
std::vector<ShopPage> sPages;
int sPage = 0;
struct XgPrize { uint16_t item; uint16_t effect; };
constexpr XgPrize kXgPrizes[] = {
    {62, 75},
    {185, 79},
    {190, 78},
    {52, 29},
    {53, 29},
    {108, 76},
    {51, 83},
    {196, 39},
    {58, 71},
    {54, 67},
    {56, 69},
    {49, 80},
    {220, 77},
};
std::vector<uint16_t> sXgShopGoods;
uint32_t sXgShopGoodsCount = 0;

bool XgPrizeExists(const XgPrize& prize) {
  auto* data = itemDataBiosGetPtr(prize.item);
  return data != nullptr && itemDataBiosGetItemSoubiDataId(data) == prize.effect && itemDataBiosGetCoupon(data) != 0;
}

constexpr uint32_t kPageMsg = 0xBF30;
constexpr uint32_t kMarkL = 0xBF35, kMarkR = 0xBF36;

bool ExtendXgDesk(uint32_t old, const uint16_t* end) {
  const uint32_t count = *shopGoods_number;
  if (count > UINT16_MAX || shopData[10].goodsIdx != old || shopData[11].goodsIdx != old) return false;
  const uint16_t* begin = shopGoods + old;
  std::vector<uint16_t> goods(begin, end);
  for (const XgPrize& prize : kXgPrizes) {
    if (std::find(goods.begin(), goods.end(), prize.item) == goods.end() && XgPrizeExists(prize)) goods.push_back(prize.item);
  }
  if (goods.size() == static_cast<size_t>(end - begin)) return false;
  sXgShopGoods.assign(shopGoods, shopGoods + count);
  sXgShopGoods.insert(sXgShopGoods.end(), goods.begin(), goods.end());
  sXgShopGoods.push_back(0);
  sXgShopGoodsCount = static_cast<uint32_t>(sXgShopGoods.size());
  shopGoods = sXgShopGoods.data();
  shopGoods_number = &sXgShopGoodsCount;
  for (int desk = 9; desk <= 11; ++desk) shopData[desk].goodsIdx = static_cast<uint16_t>(count);
  return true;
}
}

static void SetPage(int page) {
  if (page < 0 || page >= static_cast<int>(sPages.size())) return;
  sPage = page;
  if (shopData == nullptr) return;
  for (int d = 9; d <= 11; d++) shopData[d].goodsIdx = static_cast<uint16_t>(sPages[page].start);
}

static void ShopTablesLinked() {
  if (!sXgShopGoods.empty() && shopGoods == sXgShopGoods.data()) return;
  LogShops();
  sPages.clear();
  sPage = 0;
  if (xd::xg::Off(xd::xg::Feature::PrizeDesk) != nullptr) return;
  const bool xg = xd::xg::On();
  const bool enhanceXg = xg && xd::pt::HeldBattleItemsActive();
  const bool packPages = xd::gen4::Loaded() && xd::forms::ShopSpareRowsAdded();
  if (!enhanceXg && !packPages) return;
  if (shopGoods == nullptr || shopGoods_number == nullptr || shopData == nullptr) return;
  const uint32_t count = *shopGoods_number;
  const uint32_t old = shopData[9].goodsIdx;
  if (old >= count) return;
  const uint16_t* end = std::find(shopGoods + old, shopGoods + count, uint16_t{0});
  if (end == shopGoods + count || end - (shopGoods + old) >= 140) return;
  if (!packPages) {
    if (ExtendXgDesk(old, end)) LogShops("[shops after]");
    return;
  }
  if (count < xd::forms::ShopSpareRows() + 8) return;
  const uint32_t start = count - xd::forms::ShopSpareRows();
  if (old == start) return;
  const size_t kOwnCount = xg ? 21 : 18;
  std::vector<uint16_t> own, gen4goods;
  for (const uint16_t* p = shopGoods + old; p != end; ++p) (own.size() < kOwnCount ? own : gen4goods).push_back(*p);
  std::vector<uint16_t> evo, stonesPage, memories, held;
  {
    std::vector<uint16_t> machines;
    for (uint16_t g : gen4goods) {
      bool item = false;
      for (uint16_t d : xd::gen4::DeskItems()) item = item || d == g;
      (item ? evo : machines).push_back(g);
    }
    gen4goods.swap(machines);
  }
  auto has = [&](uint32_t item) {
    for (const auto* l : {&own, &gen4goods, &evo, &stonesPage, &memories, &held}) for (uint16_t g : *l) if (g == item) return true;
    return false;
  };
  auto add = [&](std::vector<uint16_t>& l, uint32_t item) { if (item != 0 && !has(item) && l.size() < 60) l.push_back(static_cast<uint16_t>(item)); };
  if (xg) for (uint16_t g : xd::gen4::DeskItems()) add(evo, g);
  if (xd::gen57::Loaded()) for (uint16_t g : xd::gen57::EvolutionShopItems()) add(evo, g);
  if (xd::gen57::Loaded()) {
    const uint32_t prism = xd::gen57::PrismScaleItem();
    if (prism != 0 && xd::rulegen::AtLeast(5)) add(evo, prism);
  }
  const uint32_t charm = xd::forms::Loaded() ? xd::forms::CharmItem() : 0;
  add(evo, charm);
  const uint32_t patch = xd::forms::Loaded() ? xd::forms::PatchItem() : 0;
  if (patch != 0 && xd::hidden::Enabled()) add(memories, patch);
  if (const uint32_t glass = xd::forms::Loaded() ? xd::forms::GlassItem() : 0; glass != 0) {
    xd::pokedex::RefreshPlayer();
    for (uint16_t c : xd::pokedex::Player().caught) {
      if (xd::forms::GlassBase(c)) { add(memories, glass); break; }
    }
  }
  if (const uint32_t catalog = xd::forms::Loaded() ? xd::forms::CatalogItem() : 0; catalog != 0) {
    xd::pokedex::RefreshPlayer();
    for (uint16_t c : xd::pokedex::Player().caught) {
      if (xd::forms::RotomIndex(c) >= 0) { add(memories, catalog); break; }
    }
  }
  if (xd::forms::Loaded() && xd::hidden::Enabled()) for (uint32_t m : xd::forms::MemoryItems()) add(memories, m);
  size_t plates = 0;
  if (xd::forms::Loaded() && xd::rulegen::AtLeast(4)) {
    for (const auto& f : xd::forms::All()) {
      if (f.kind != xd::forms::Kind::Plate || f.stone == 0) continue;
      if (f.key.find("(Fairy)") != std::string::npos && !xd::modern::Loaded()) continue;
      add(memories, f.stone);
      plates++;
    }
  }
  size_t stones = 0;
  if (xd::forms::Loaded() && xd::forms::MegaRule()) {
    xd::pokedex::RefreshPlayer();
    const std::set<uint16_t>& caught = xd::pokedex::Player().caught;
    for (const auto& f : xd::forms::All()) {
      if (f.kind != xd::forms::Kind::Mega || f.stone == 0 || has(f.stone) || stonesPage.size() >= 60) continue;
      if (caught.count(static_cast<uint16_t>(f.base)) != 0) { stonesPage.push_back(static_cast<uint16_t>(f.stone)); stones++; }
    }
  }
  for (uint16_t item : xd::helditems::DeskItems()) add(held, item);
  const size_t ownCount = own.size();
  if (enhanceXg) for (const XgPrize& prize : kXgPrizes) if (XgPrizeExists(prize)) add(own, prize.item);
  const size_t extras = gen4goods.size() + evo.size() + stonesPage.size() + memories.size() + held.size();
  std::fprintf(stderr, "[forms] prize shop: %zu goods (charm %u, %zu Mega Stones, %zu Plates)\n", own.size() + extras, charm, stones, plates);
  if (extras == 0 && own.size() == ownCount) return;
  struct Src { uint32_t msg; const std::vector<uint16_t>* list; };
  const Src srcs[] = {{kPageMsg + 0, &own}, {kPageMsg + 4, &gen4goods}, {kPageMsg + 1, &evo},
                      {kPageMsg + 2, &stonesPage}, {kPageMsg + 3, &memories}, {xd::helditems::kDeskTitle, &held}};
  uint32_t row = start;
  const uint32_t limit = start + xd::forms::ShopSpareRows();
  for (const Src& sr : srcs) {
    if (sr.list->empty()) continue;
    if (row + sr.list->size() + 1 > limit) break;
    for (size_t i = 0; i < sr.list->size(); i++) shopGoods[row + i] = (*sr.list)[i];
    shopGoods[row + sr.list->size()] = 0;
    sPages.push_back({sr.msg, row, static_cast<uint32_t>(sr.list->size())});
    row += static_cast<uint32_t>(sr.list->size()) + 1;
  }
  SetPage(0);
  std::fprintf(stderr, "[forms] prize shop pages: %zu (", sPages.size());
  for (const ShopPage& pg : sPages) std::fprintf(stderr, " %u", pg.count);
  std::fprintf(stderr, " )\n");
  LogShops("[shops after]");
  if (const char* on = std::getenv("XD_SHOP_LOG"); on != nullptr && on[0] == '1') {
    for (size_t i = 0; i < sPages.size(); i++) {
      std::string line;
      for (uint32_t k = 0; k < sPages[i].count; k++) line += " " + std::to_string(shopGoods[sPages[i].start + k]);
      std::fprintf(stderr, "[shops pages] page %zu (%u goods):%s\n", i + 1, sPages[i].count, line.c_str());
    }
  }
}

namespace {
struct ShopMenuArg {
  int index;
  uint16_t item, pad6;
  uint16_t* goods;
  int count;
  float* curPos;
  int* isScroll;
  float* rollUpTime;
  uint8_t mode, flags;
};
bool Paged(const ShopMenuArg* arg) {
  if (sPages.size() < 2 || arg == nullptr || shopGoods == nullptr) return false;
  const uint16_t* lo = shopGoods + sPages.front().start;
  const uint16_t* hi = shopGoods + sPages.back().start + sPages.back().count + 1;
  return arg->goods >= lo && arg->goods < hi;
}
}

extern "C" {
int PortXD_ShopCursorGame(void* w);
void PortXD_ShopOpenGame(int shop);
int PortXD_ShopTitleGame(void* w, void* sp);
int32_t GSmsgPrint2(int32_t layer, int32_t x, int32_t y, uint32_t color, uint32_t msg);
int GSmsgGetRect(int msg);
bool winSeqCheckMove(int menuID);
uint32_t windowGetKeyTrg(void);
void menuSubCursorAnimeStart(void);
}
void menuPtPlaySe(uint32_t id);

extern "C" void menuShopOpen(int shop) {
  if (shop >= 9 && shop <= 11 && sPages.size() >= 2) SetPage(0);
  PortXD_ShopOpenGame(shop);
}

extern "C" int menuShopCursor(void* window) {
  auto* w = static_cast<WinWorkLayout*>(window);
  auto* arg = reinterpret_cast<ShopMenuArg*>(w->params[0]);
  if (Paged(arg) && *arg->curPos == 0.0f && !winSeqCheckMove(w->menuID)) {
    const uint32_t trg = windowGetKeyTrg();
    int dir = 0;
    if ((trg & 0x200) != 0) dir = -1;
    if ((trg & 0x400) != 0) dir = 1;
    if (dir != 0) {
      const int n = static_cast<int>(sPages.size());
      SetPage((sPage + dir + n) % n);
      arg->goods = shopGoods + sPages[sPage].start;
      arg->count = static_cast<int>(sPages[sPage].count);
      w->cursorX = 0;
      w->cursor = 0;
      *arg->isScroll = 0;
      menuSubCursorAnimeStart();
      menuPtPlaySe(0x11);
      std::fprintf(stderr, "[forms] prize desk page %d of %d (%u goods)\n", sPage + 1, n, sPages[sPage].count);
    }
  }
  return PortXD_ShopCursorGame(window);
}

extern "C" int menuShopDrawTitleText(void* window, void* sprite) {
  auto* w = static_cast<WinWorkLayout*>(window);
  auto* arg = reinterpret_cast<ShopMenuArg*>(w->params[0]);
  if (!Paged(arg) || sPage == 0) {
    const int r = PortXD_ShopTitleGame(window, sprite);
    if (!Paged(arg)) return r;
  } else {
    const auto* sp = static_cast<const SpriteWorkLayout*>(sprite);
    const uint32_t msg = (0x7D0u << 20) | sPages[sPage].msg;
    const int width = static_cast<int>(static_cast<uint32_t>(GSmsgGetRect(static_cast<int>(msg))) >> 16);
    GSmsgPrint2(w->layerID, (sp->w - width) / 2, 0, 0xFFFFFFFFu, msg);
  }
  static int left = -52, right = 250, y = 353;
  static bool read = false;
  if (!read) { read = true; if (const char* e = std::getenv("XD_DESK_MARKS")) std::sscanf(e, "%d,%d,%d", &left, &right, &y); }
  const uint32_t ml = (0x7D0u << 20) | kMarkL, mr = (0x7D0u << 20) | kMarkR;
  const int wr = static_cast<int>(static_cast<uint32_t>(GSmsgGetRect(static_cast<int>(mr))) >> 16);
  GSmsgPrint2(w->layerID, left, y, 0xFFFFFFFFu, ml);
  GSmsgPrint2(w->layerID, right - wr, y, 0xFFFFFFFFu, mr);
  return 0;
}
