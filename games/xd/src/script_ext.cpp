#include "xd_font_extra.h"
#include "xd_bag_look.h"
#include "script_ext.h"
#include "xd_rental_box.h"

#include "i18n.h"
#include "xd_challenges.h"
#include "xd_ui.h"

#include <game/pxdvs/app/pokemon/pokemonDB.hpp>
#include <game/pxdvs/app/waza/wazaData.h>

#include <imgui.h>
#include <xd_save.h>
#include <port_imgui.h>
#include <port_menu.h>

#include <algorithm>
#include <cctype>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <tuple>

extern "C" {
uint32_t PortVI_GetFlipCount(void);
uint16_t PortInput_DeliveredButtons(int port);
int PortInput_DeliveredStickY(int port);
void GSthreadSwitch(void);
void PortInput_LatchHeld(void);
void msgctrlSetValue(int32_t id, uintptr_t value);
void PortVideo_Notice(const char* text, double seconds);
uint32_t GSflagGet(uint32_t id);
int32_t heroItemAddItemDataId(void* hero, uint32_t item, uint32_t num, int32_t slot);
uint32_t heroItemCheckHaveItemDataId(void* hero, uint32_t item);
void* itemDataBiosGetPtr(uint16_t item);
int32_t itemDataBiosGetName(void* data);
uint32_t itemDataBiosGetDoc(void* data);
void* heroItemGetItemDataIdToItemAryPtr(void* hero, uint32_t item, uint16_t* count, uint16_t* max, uint8_t* flag1, uint8_t* flag2);
uint16_t* GSmsgGetGSchar(uint32_t key);
extern uint32_t* pokemon_data_number;
extern uint32_t* waza_data_number;
extern uint32_t* item_data_prime_number;
extern uint32_t* flag_data_number;
WazaData* wazaDataBiosGetPtr(uint16_t id);
uint32_t wazaDataBiosGetName(void* data);
PokemonData* pokemonDataBiosGetPtr(uint16_t id);
uint8_t fightIsFight(void);
int32_t PortXD_SaveForced(void);
int32_t pokecoloGetRomVersion(void);
uint32_t memcardTaskCall(int32_t a, int32_t b, int32_t c);
void* savedataGetStatus(void* save, int32_t kind);
uint32_t gamedatasaveGetStatus(void* save, int32_t kind);
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
void* memcardMemAllocForSavedata(void);
void* memcardMemFreeForSavedata(void* p);
void menuShopOpen(int shop);
struct MenuShopPortGoods {
  const uint16_t* items;
  int (*price)(uint16_t id);
  int (*balance)(void);
  void (*pay)(int amount);
  uint32_t (*doc)(uint16_t id);
  uint32_t moneyMsg;
  const uint32_t* clerkMsgs;
  uint32_t titleMsg;
};
extern MenuShopPortGoods* menuShopPortGoods;
struct Pokemon;
extern int (*menuPcBoxChoose)(int box, int place, Pokemon* under);
extern void (*menuPcBoxSlotDraw)(int box, int place, Pokemon* p, short x, short y);
extern int menuPcBoxStartAtPokemon;
int menuPcBoxPeekCursor(int* box, int* place, int* state, int* holding, int* quick, void** under);
struct ShopSalesmanRow { uint8_t se; uint8_t pad[3]; uint32_t msg[14]; };
struct ShopDataRow { uint8_t clerk, mode; uint16_t goodsIdx; };
extern ShopSalesmanRow* shopSalesman;
extern ShopDataRow* shopData;
extern int32_t shopmode[7];
uint16_t* GSmsgGetGSchar(uint32_t key);
void peopleBlock(void);
void peopleUnblock(void);
}

namespace xd::scriptext {

namespace {

using engine::i18n::Tr;
using engine::script::Value;

engine::mods::ModValues sValues;
std::map<std::string, std::string> sVersions;
std::map<std::string, std::string> sSaved;
StoryCaller sCaller = nullptr;
bool sInStory = false;
std::thread::id sStoryThread;
bool sArming = false;
bool InStory() { return sInStory && sStoryThread == std::this_thread::get_id(); }
int sNumbers[2] = {0, 0};
std::string sTexts[2];

const Value* Field(const Value& table, const char* name) {
  if (table.kind != Value::Kind::Table) return nullptr;
  for (size_t i = 0; i < table.fieldNames.size(); i++) {
    if (table.fieldNames[i] == name) return &table.fieldValues[i];
  }
  return nullptr;
}
bool Text(const Value& t, const char* name, std::string& out, size_t maxLen) {
  const Value* v = Field(t, name);
  if (v == nullptr || v->kind != Value::Kind::String) return false;
  out = v->text.substr(0, maxLen);
  return true;
}
std::string Utf8Of(const uint16_t* t) {
  std::string out;
  if (t == nullptr) return out;
  for (int n = 0; n < 60; n++) {
    const uint16_t c = t[n];
    if (c == 0 || c >= 0xFF00 || c < 0x20) break;
    if (c < 0x80) out += static_cast<char>(c);
    else if (c < 0x800) out += static_cast<char>(0xC0 | c >> 6), out += static_cast<char>(0x80 | (c & 0x3F));
    else out += static_cast<char>(0xE0 | c >> 12), out += static_cast<char>(0x80 | (c >> 6 & 0x3F)), out += static_cast<char>(0x80 | (c & 0x3F));
  }
  return out;
}
std::string ItemName(uint16_t item) {
  void* d = itemDataBiosGetPtr(item);
  if (d == nullptr) return "item " + std::to_string(item);
  const std::string n = Utf8Of(GSmsgGetGSchar(static_cast<uint32_t>(itemDataBiosGetName(d))));
  return n.empty() ? "item " + std::to_string(item) : n;
}

std::string ItemDoc(uint16_t item) {
  void* d = itemDataBiosGetPtr(item);
  if (d == nullptr) return "";
  const uint16_t* t = GSmsgGetGSchar(itemDataBiosGetDoc(d));
  std::string out;
  for (int n = 0; t != nullptr && n < 400; n++) {
    const uint16_t c = t[n];
    if (c == 0) break;
    if (c == 0xFFFF) {
      const uint16_t code = t[++n];
      if (code == 0 && n > 0) break;
      if ((code == 0x00 || code == 0x02 || code == 0x03) && !out.empty() && out.back() != ' ') out += ' ';
      continue;
    }
    if (c < 0x20 || c >= 0xFF00) continue;
    if (c < 0x80) out += static_cast<char>(c);
    else if (c < 0x800) out += static_cast<char>(0xC0 | c >> 6), out += static_cast<char>(0x80 | (c & 0x3F));
    else out += static_cast<char>(0xE0 | c >> 12), out += static_cast<char>(0x80 | (c >> 6 & 0x3F)), out += static_cast<char>(0x80 | (c & 0x3F));
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  return out;
}
int ItemsInBag(uint16_t item) {
  uint16_t count = 0, max = 0;
  const auto* slots = static_cast<const uint16_t*>(heroItemGetItemDataIdToItemAryPtr(nullptr, item, &count, &max, nullptr, nullptr));
  int n = 0;
  for (int i = 0; slots != nullptr && i < count; i++) {
    if (slots[i * 2] == item) n += slots[i * 2 + 1];
  }
  return n;
}

std::string Fill(const std::string& mod, const std::string& text) {
  std::string out;
  for (size_t i = 0; i < text.size(); i++) {
    if (text[i] != '{') {
      out += text[i];
      continue;
    }
    const size_t end = text.find('}', i);
    if (end == std::string::npos || end - i > 60) {
      out += text[i];
      continue;
    }
    const std::string key = text.substr(i + 1, end - i - 1);
    std::string rep;
    bool known = true;
    const size_t colon = key.find(':');
    const std::string head = colon == std::string::npos ? key : key.substr(0, colon), arg = colon == std::string::npos ? "" : key.substr(colon + 1);
    if (head == "value") rep = std::to_string(sValues.Get(mod, arg));
    else if (head == "currency") rep = std::to_string(sValues.Balance(mod, arg));
    else if (head == "currency_name") rep = sValues.Currency(mod, arg) != nullptr ? sValues.Currency(mod, arg)->name : arg;
    else if (key == "number1") rep = std::to_string(sNumbers[0]);
    else if (key == "number2") rep = std::to_string(sNumbers[1]);
    else if (key == "text1") rep = sTexts[0];
    else if (key == "text2") rep = sTexts[1];
    else known = false;
    if (known) out += rep, i = end;
    else out += text[i];
  }
  return out;
}

struct ShopItem {
  uint16_t item = 0;
  int64_t price = 0;
  std::string desc;
};
struct Page {
  enum class Kind { List, Pick, Shop } kind = Kind::List;
  std::string mod, title, text, callback, currency;
  std::vector<std::string> choices;
  std::vector<ShopItem> items;
  int pick = 0;
  bool cancel = true;
  bool real = true;
};
struct Runner {
  Page page;
  int cursor = 0, top = 0, purchases = 0;
  int msgPage = 0;
  uint16_t lastBought = 0;
  std::vector<bool> chosen;
  std::string note;
  bool done = false, cancelled = false;
  int rows() const {
    return page.kind == Page::Kind::Shop ? static_cast<int>(page.items.size()) + 1 : page.kind == Page::Kind::Pick ? static_cast<int>(page.choices.size()) + 1 : std::max<int>(1, static_cast<int>(page.choices.size()));
  }
  int picked() const { return static_cast<int>(std::count(chosen.begin(), chosen.end(), true)); }
};

constexpr uint16_t kUp = 0x08, kDown = 0x04, kA = 0x100, kB = 0x200, kStart = 0x1000;
std::vector<Page> sPending;
std::mutex sUiLock;
std::unique_ptr<Runner> sActive;

void Start(Runner& r, const Page& p) {
  r = Runner();
  r.page = p;
  r.chosen.assign(p.choices.size(), false);
  for (std::string& c : r.page.choices) c = Fill(p.mod, c);
  r.page.title = Fill(p.mod, p.title);
  r.page.text = Fill(p.mod, p.text);
}

void Step(Runner& r, uint16_t pressed, uint16_t repeat) {
  const int n = r.rows();
  if (r.page.kind == Page::Kind::Shop && !r.note.empty() && ((repeat & (kUp | kDown)) || (pressed & (kA | kB | kStart)))) {
    std::fprintf(stderr, "[script %s] shop: the message line \"%s\" is cleared\n", r.page.mod.c_str(), r.note.c_str());
    r.note.clear();
  }
  if (repeat & kUp) r.cursor = (r.cursor + n - 1) % n;
  if (repeat & kDown) r.cursor = (r.cursor + 1) % n;
  const bool list = r.page.kind == Page::Kind::List;
  const int visible = list ? xd::ui::ChoiceRowsFit() : r.page.kind == Page::Kind::Shop ? xd::baglook::ShopRowsShown() : 7;
  if (list) {
    if (r.msgPage + 1 < xd::ui::NpcPages(r.page.title, r.page.text)) {
      if (pressed & kA) r.msgPage++;
      else if ((pressed & kB) && r.page.cancel) r.done = r.cancelled = true;
      return;
    }
  }
  if (r.cursor < r.top) r.top = r.cursor;
  if (r.cursor >= r.top + visible) r.top = r.cursor - visible + 1;
  if ((pressed & kB) && r.page.cancel) {
    r.done = r.cancelled = true;
    return;
  }
  if (!(pressed & (kA | kStart))) return;
  switch (r.page.kind) {
  case Page::Kind::List:
    if (r.page.choices.empty() || (pressed & kA)) r.done = true;
    break;
  case Page::Kind::Pick:
    if (pressed & kStart) {
      if (r.picked() == r.page.pick) r.done = true;
    } else if (r.cursor < static_cast<int>(r.page.choices.size())) {
      const bool was = r.chosen[static_cast<size_t>(r.cursor)];
      if (was) r.chosen[static_cast<size_t>(r.cursor)] = false;
      else if (r.picked() < r.page.pick) r.chosen[static_cast<size_t>(r.cursor)] = true;
    } else if (r.picked() == r.page.pick) {
      r.done = true;
    }
    break;
  case Page::Kind::Shop:
    if (r.cursor >= static_cast<int>(r.page.items.size())) {
      if (pressed & kA) r.done = true;
      break;
    }
    if (pressed & kA) {
      const ShopItem& it = r.page.items[static_cast<size_t>(r.cursor)];
      std::string why;
      if (sValues.Balance(r.page.mod, r.page.currency) < it.price) {
        const engine::mods::CurrencyInfo* c = sValues.Currency(r.page.mod, r.page.currency);
        char line[96];
        std::snprintf(line, sizeof line, Tr("Not enough %s."), (c != nullptr ? c->name : r.page.currency).c_str());
        r.note = line;
      } else {
        const int32_t left = heroItemAddItemDataId(nullptr, it.item, 1, -1);
        if (left != 0) {
          r.note = Tr("The bag is full.");
          std::fprintf(stderr, "[script %s] shop: item %u not sold: the bag has no room (nothing was charged)\n", r.page.mod.c_str(), it.item);
        } else if (!sValues.Spend(r.page.mod, r.page.currency, it.price, why)) {
          r.note = why;
        } else {
          r.purchases++, r.lastBought = it.item;
          r.note = Tr("Thank you!");
          std::fprintf(stderr, "[script %s] shop: bought item %u for %lld, %lld left\n", r.page.mod.c_str(), it.item, static_cast<long long>(it.price),
                       static_cast<long long>(sValues.Balance(r.page.mod, r.page.currency)));
        }
      }
    }
    break;
  }
}

void DrawRunner(const Runner& r) {
  ImDrawList* dl = port_imgui::Foreground();
  if (r.page.kind == Page::Kind::List) {
    const bool last = xd::ui::NpcMessage(dl, r.page.title, r.page.text, r.msgPage);
    if (last && !r.page.choices.empty()) xd::ui::ChoiceBox(dl, r.page.choices, r.cursor, r.top);
    return;
  }
  if (r.page.kind == Page::Kind::Shop) {
    xd::baglook::Shop shop;
    shop.title = r.page.title.empty() ? std::string(" ") : r.page.title;
    for (const ShopItem& it : r.page.items) shop.rows.push_back({ItemName(it.item), std::to_string(it.price)});
    shop.rows.push_back({Tr("Leave"), ""});
    shop.cursor = r.cursor;
    const engine::mods::CurrencyInfo* c = sValues.Currency(r.page.mod, r.page.currency);
    shop.currency = c != nullptr ? c->name : r.page.currency;
    for (char& ch : shop.currency) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    shop.balance = std::to_string(sValues.Balance(r.page.mod, r.page.currency));
    const bool onItem = r.cursor < static_cast<int>(r.page.items.size());
    if (onItem) {
      char bagLine[64];
      std::snprintf(bagLine, sizeof bagLine, Tr("IN BAG  %d"), ItemsInBag(r.page.items[static_cast<size_t>(r.cursor)].item));
      shop.inBag = bagLine;
    }
    static int lastCursor = -1;
    static std::string lastNote;
    static float age = 0.f;
    if (lastCursor != r.cursor || lastNote != r.note) lastCursor = r.cursor, lastNote = r.note, age = 0.f;
    age += 1.f / 60.f;
    shop.descAge = age;
    shop.note = !r.note.empty();
    if (shop.note) shop.description = r.note;
    else if (!onItem) shop.description = Tr("Leave the counter.");
    else {
      const ShopItem& it = r.page.items[static_cast<size_t>(r.cursor)];
      shop.description = !it.desc.empty() ? it.desc : ItemDoc(it.item);
    }
    int first = r.top;
    xd::baglook::DrawShop(dl, shop, first);
    return;
  }
  xd::ui::Dim(dl, 150);
  const float x0 = 90.f, x1 = 550.f, y0 = 60.f;
  const int n = r.rows(), visible = 7;
  const int textLines = r.page.text.empty() ? 0 : std::min(3, std::max(1, static_cast<int>(std::ceil(xd::ui::Width(r.page.text, 0.9f) / (x1 - x0 - 40.f)))));
  const float y1 = y0 + 34.f + (textLines > 0 ? 22.f * static_cast<float>(textLines) + 6.f : 0.f) + (r.page.kind == Page::Kind::Shop ? 26.f : 0.f) + 26.f * static_cast<float>(std::min(n, visible)) + 70.f;
  xd::ui::TitledWindow(dl, x0, y0, x1, y1, r.page.title.empty() ? std::string(" ") : r.page.title, true);
  float y = y0 + 34.f;
  if (!r.page.text.empty()) y += 22.f * static_cast<float>(xd::ui::Para(dl, x0 + 20.f, y, x1 - x0 - 40.f, r.page.text, xd::ui::kSoft, 0.9f, 22.f, 3)) + 6.f;
  if (r.page.kind == Page::Kind::Shop) {
    const engine::mods::CurrencyInfo* c = sValues.Currency(r.page.mod, r.page.currency);
    xd::ui::Text(dl, x0 + 20.f, y, (c != nullptr ? c->name : r.page.currency) + ": " + std::to_string(sValues.Balance(r.page.mod, r.page.currency)), xd::ui::kGold, 0.9f);
    y += 26.f;
  }
  for (int i = r.top; i < std::min(n, r.top + visible); i++) {
    const float ry = y + static_cast<float>(i - r.top) * 26.f;
    const bool sel = i == r.cursor;
    if (sel) xd::ui::RowSel(dl, x0 + 12.f, x1 - 12.f, ry, 24.f);
    std::string label, price;
    const uint8_t* col = sel ? xd::ui::kText : xd::ui::kSoft;
    if (r.page.kind == Page::Kind::Shop) {
      if (i < static_cast<int>(r.page.items.size())) {
        label = ItemName(r.page.items[static_cast<size_t>(i)].item);
        price = std::to_string(r.page.items[static_cast<size_t>(i)].price);
      } else {
        label = Tr("Leave");
      }
    } else if (r.page.kind == Page::Kind::Pick) {
      if (i < static_cast<int>(r.page.choices.size())) label = std::string(r.chosen[static_cast<size_t>(i)] ? "[x] " : "[ ] ") + r.page.choices[static_cast<size_t>(i)];
      else label = std::string(Tr("Done")) + " (" + std::to_string(r.picked()) + "/" + std::to_string(r.page.pick) + ")";
    } else {
      label = r.page.choices.empty() ? std::string(Tr("OK")) : r.page.choices[static_cast<size_t>(i)];
    }
    xd::ui::Text(dl, x0 + 34.f, ry + 2.f, label, col, 0.9f, price.empty() ? x1 - x0 - 70.f : x1 - x0 - 150.f);
    if (!price.empty()) xd::ui::Text(dl, x1 - 110.f, ry + 2.f, price, xd::ui::kGold, 0.9f);
  }
  if (!r.note.empty()) xd::ui::Text(dl, x0 + 20.f, y1 - 38.f, r.note, xd::ui::kGood, 0.9f);
  xd::ui::HintBar(dl, r.page.kind == Page::Kind::Pick ? Tr("A: choose   START: done   B: back") : r.page.cancel ? Tr("A: choose   B: back") : Tr("A: choose"));
}

void Deliver(const Runner& r) {
  if (r.page.callback.empty() || sCaller == nullptr) return;
  std::vector<Value> args;
  if (r.page.kind == Page::Kind::List) {
    args.push_back(Value::Int(r.cancelled ? 0 : r.cursor + 1));
  } else if (r.page.kind == Page::Kind::Pick) {
    Value list = Value::List();
    if (!r.cancelled) {
      for (size_t i = 0; i < r.chosen.size(); i++) {
        if (r.chosen[i]) list.Add(Value::Int(static_cast<int64_t>(i) + 1));
      }
    }
    args.push_back(std::move(list));
  } else {
    args.push_back(Value::Int(r.purchases));
    args.push_back(Value::Int(r.lastBought));
  }
  if (!sCaller(r.page.mod, r.page.callback, args)) {
    std::fprintf(stderr, "[script %s] page: the callback \"%s\" is not a story_function of this mod (or it failed)\n", r.page.mod.c_str(), r.page.callback.c_str());
  }
}

uint16_t PageHeld() {
  static int stickDir = 0;
  const int y = PortInput_DeliveredStickY(0);
  if (y >= 56) stickDir = 1;
  else if (y <= -56) stickDir = -1;
  else if (y > -36 && y < 36) stickDir = 0;
  uint16_t held = PortInput_DeliveredButtons(0);
  if (stickDir > 0) held |= kUp;
  if (stickDir < 0) held |= kDown;
  return held;
}

extern "C" {
int32_t winMsgOpenField(void* msg, bool a, bool b);
void winMsgCloseField(bool wait);
int32_t winMsgCheck(void);
uint32_t menuSubOpenSelect2(uint8_t selection, int32_t* ids, int32_t n, int32_t x, int32_t y, int32_t cursor, int32_t rows, uint8_t a7);
uint32_t GSmsgGetRect(uint32_t key);
}
namespace talk {
constexpr uint32_t kBank = 0x7D0u << 20;
constexpr uint32_t kText = 0xFF700, kMeasure = 0xFF701;
constexpr uint32_t kChoice = 0xFF710;
constexpr uint32_t kShopMoney = 0xFF730;
constexpr size_t kShopMoneyRoom = 40;
constexpr uint32_t kShopTitle = 0xFF732;
constexpr size_t kShopTitleRoom = 28;
constexpr int kChoices = 16;
constexpr size_t kTextRoom = 1400, kMeasureRoom = 200, kChoiceRoom = 64;
constexpr uint8_t kCR = 0x00, kKeyEnd = 0x02, kKeyWait = 0x03;

bool On() {
  static const bool on = [] { const char* e = std::getenv("XD_MODPAGE_REAL"); return e == nullptr || std::strcmp(e, "0") != 0; }();
  return on;
}
int LineWidth() {
  static const int w = [] { const char* e = std::getenv("XD_TALK_LINE_W"); return e != nullptr ? std::atoi(e) : 530; }();
  return w;
}

struct Bytes {
  std::vector<uint8_t> b;
  void Char(uint16_t c) { uint8_t t[2]; std::memcpy(t, &c, 2); b.push_back(t[0]), b.push_back(t[1]); }
  void Code(uint8_t c) { Char(0xFFFF), b.push_back(c); }
  void Text(const std::string& s) {
    for (size_t i = 0; i < s.size();) {
      const unsigned char c = static_cast<unsigned char>(s[i]);
      if (c < 0x80) Char(xd::fontx::GameChar(c)), i++;
      else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) Char(xd::fontx::GameChar(static_cast<uint32_t>((c & 0x1F) << 6 | (s[i + 1] & 0x3F)))), i += 2;
      else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) Char(xd::fontx::GameChar(static_cast<uint32_t>((c & 0x0F) << 12 | (s[i + 1] & 0x3F) << 6 | (s[i + 2] & 0x3F)))), i += 3;
      else i++;
    }
  }
};

bool Write(uint32_t id, size_t room, Bytes bytes) {
  bytes.Char(0);
  uint16_t* at = GSmsgGetGSchar(kBank | id);
  if (at == nullptr) return false;
  static std::map<uint32_t, size_t> sRoomOf;
  auto it = sRoomOf.find(id);
  if (it == sRoomOf.end()) {
    size_t have = 0;
    while (have < room && at[have] != 0) have++;
    it = sRoomOf.emplace(id, have + 1).first;
  }
  if (bytes.b.size() > it->second * 2) return false;
  std::memcpy(at, bytes.b.data(), bytes.b.size());
  return true;
}
int Measure(const std::string& line) {
  Bytes b;
  b.Text(line);
  if (!Write(kMeasure, kMeasureRoom, b)) return 1 << 20;
  return static_cast<int>(GSmsgGetRect(kBank | kMeasure) >> 16);
}
std::vector<std::string> Lines(const std::string& text) {
  std::vector<std::string> out;
  std::string line, word;
  const auto flush_word = [&] {
    if (word.empty()) return;
    const std::string tryLine = line.empty() ? word : line + " " + word;
    if (!line.empty() && Measure(tryLine) > LineWidth()) out.push_back(line), line = word;
    else line = tryLine;
    word.clear();
  };
  for (const char c : text) {
    if (c == ' ') flush_word();
    else if (c == '\n') flush_word(), out.push_back(line), line.clear();
    else word += c;
  }
  flush_word();
  if (!line.empty()) out.push_back(line);
  if (out.size() >= 2 && out.back().find(' ') == std::string::npos && out.back().size() <= 6) {
    std::string& prev = out[out.size() - 2];
    const size_t cut = prev.rfind(' ');
    if (cut != std::string::npos) {
      const std::string moved = prev.substr(cut + 1) + " " + out.back();
      if (Measure(moved) <= LineWidth()) out.back() = moved, prev.resize(cut);
    }
  }
  return out;
}

int WindowLines() {
  static const int n = [] { const char* e = std::getenv("XD_TALK_LINES"); const int v = e != nullptr ? std::atoi(e) : 3; return v >= 2 && v <= 4 ? v : 3; }();
  return n;
}
constexpr int kMostLines = 4;

struct Unit {
  std::string text;
  bool sentence = true;
  bool hard = false;
};
bool EndsSentence(const std::string& word) {
  std::string w = word;
  while (!w.empty() && (w.back() == '"' || w.back() == ')' || w.back() == '\'')) w.pop_back();
  if (w.empty()) return false;
  const char c = w.back();
  if (c != '.' && c != '!' && c != '?') return false;
  static const char* const kShort[] = {"MR.", "MRS.", "MS.", "DR.", "ST.", "LV.", "NO.", "VS.", "JR."};
  std::string up;
  for (const char ch : w) up += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
  for (const char* s : kShort) {
    if (up == s) return false;
  }
  return true;
}
bool EndsClause(const std::string& word) {
  if (word.empty()) return false;
  const char c = word.back();
  return c == ',' || c == ';' || c == ':';
}
std::vector<Unit> Sentences(const std::string& para) {
  std::vector<Unit> out;
  Unit cur;
  std::string word;
  bool nextHard = false;
  const auto end_unit = [&] {
    if (!cur.text.empty()) out.push_back(cur);
    cur = Unit();
    cur.hard = nextHard;
    nextHard = false;
  };
  const auto flush_word = [&] {
    if (word.empty()) return;
    cur.text += (cur.text.empty() ? "" : " ") + word;
    if (EndsSentence(word)) end_unit();
    word.clear();
  };
  for (const char c : para) {
    if (c == ' ') flush_word();
    else if (c == '\n') flush_word(), nextHard = true, end_unit();
    else word += c;
  }
  flush_word();
  end_unit();
  return out;
}
std::vector<Unit> Clauses(const Unit& u) {
  std::vector<Unit> out;
  Unit cur = u;
  cur.text.clear();
  std::string word;
  const auto flush_word = [&](bool last) {
    if (word.empty()) return;
    cur.text += (cur.text.empty() ? "" : " ") + word;
    const bool dash = word == "-" || word == "--";
    if (!last && (EndsClause(word) || dash)) {
      out.push_back(cur);
      cur = Unit();
      cur.sentence = false;
    }
    word.clear();
  };
  for (size_t i = 0; i < u.text.size(); i++) {
    if (u.text[i] == ' ') flush_word(false);
    else word += u.text[i];
  }
  flush_word(true);
  if (!cur.text.empty()) out.push_back(cur);
  return out;
}
std::vector<std::string> Layout(const std::vector<Unit>& units, bool ownLines) {
  std::vector<std::string> lines;
  std::string run;
  for (const Unit& u : units) {
    if (!run.empty() && (u.hard || (ownLines && u.sentence))) {
      for (std::string& l : Lines(run)) lines.push_back(std::move(l));
      run.clear();
    }
    run += (run.empty() ? "" : " ") + u.text;
  }
  if (!run.empty()) {
    for (std::string& l : Lines(run)) lines.push_back(std::move(l));
  }
  return lines;
}
std::vector<std::string> Fit(const std::vector<Unit>& units, int most) {
  std::vector<std::string> a = Layout(units, true);
  if (static_cast<int>(a.size()) <= most) return a;
  std::vector<std::string> b = Layout(units, false);
  if (static_cast<int>(b.size()) <= most) return b;
  return {};
}
std::vector<std::vector<std::string>> Windows(const std::string& text) {
  std::vector<std::string> paras;
  {
    std::string t, cur;
    for (size_t i = 0; i < text.size(); i++) {
      if (text[i] == '\f' || (text[i] == '\n' && i + 1 < text.size() && text[i + 1] == '\n')) {
        paras.push_back(cur), cur.clear();
        while (i + 1 < text.size() && (text[i + 1] == '\n' || text[i + 1] == '\f')) i++;
        continue;
      }
      cur += text[i];
    }
    paras.push_back(cur);
  }
  const int lines = WindowLines();
  std::vector<std::vector<std::string>> out;
  for (const std::string& para : paras) {
    struct Piece {
      Unit unit;
      std::vector<std::vector<std::string>> fixed;
    };
    std::vector<Piece> pieces;
    for (const Unit& s : Sentences(para)) {
      if (!Fit({s}, lines).empty()) {
        pieces.push_back({s, {}});
        continue;
      }
      if (std::vector<std::string> four = Fit({s}, kMostLines); !four.empty()) {
        pieces.push_back({s, {four}});
        continue;
      }
      for (const Unit& c : Clauses(s)) {
        if (!Fit({c}, lines).empty()) {
          pieces.push_back({c, {}});
          continue;
        }
        Piece p{c, {}};
        const std::vector<std::string> all = Lines(c.text);
        for (size_t k = 0; k < all.size(); k += static_cast<size_t>(lines))
          p.fixed.emplace_back(all.begin() + static_cast<long>(k), all.begin() + static_cast<long>(std::min(all.size(), k + static_cast<size_t>(lines))));
        pieces.push_back(std::move(p));
      }
    }
    const size_t n = pieces.size();
    struct Best { int windows = 1 << 20, single = 0, empty = 0; size_t from = 0; std::vector<std::vector<std::string>> last; bool set = false; };
    std::vector<Best> best(n + 1);
    best[0].windows = 0, best[0].set = true;
    for (size_t i = 1; i <= n; i++) {
      for (size_t j = i; j-- > 0;) {
        if (!best[j].set) continue;
        std::vector<std::vector<std::string>> wins;
        if (!pieces[i - 1].fixed.empty() || !pieces[j].fixed.empty()) {
          if (j + 1 != i) break;
          wins = pieces[j].fixed.empty() ? std::vector<std::vector<std::string>>{Fit({pieces[j].unit}, lines)} : pieces[j].fixed;
        } else {
          std::vector<Unit> group;
          for (size_t k = j; k < i; k++) group.push_back(pieces[k].unit);
          std::vector<std::string> fit = Fit(group, lines);
          if (fit.empty()) break;
          wins.push_back(std::move(fit));
        }
        Best b;
        b.windows = best[j].windows, b.single = best[j].single, b.empty = best[j].empty;
        for (const auto& w : wins) {
          b.windows++;
          b.single += w.size() == 1 ? 1 : 0;
          const int room = std::max(0, lines - static_cast<int>(w.size()));
          b.empty += room * room;
        }
        b.from = j, b.last = wins, b.set = true;
        const Best& c = best[i];
        if (!c.set || std::tie(b.windows, b.single, b.empty) < std::tie(c.windows, c.single, c.empty)) best[i] = b;
      }
    }
    std::vector<std::vector<std::vector<std::string>>> chain;
    for (size_t i = n; i > 0 && best[i].set; i = best[i].from) chain.push_back(best[i].last);
    for (auto it = chain.rbegin(); it != chain.rend(); ++it)
      for (const auto& w : *it) out.push_back(w);
  }
  if (out.empty()) out.push_back({});
  return out;
}
void Dump() {
  static bool done = false;
  const char* e = std::getenv("XD_TALK_DUMP");
  if (done || e == nullptr) return;
  done = true;
  int shown = 0;
  for (const char* p = e; *p != 0 && shown < 40;) {
    uint32_t id = static_cast<uint32_t>(std::strtoul(p, const_cast<char**>(&p), 0)), last = id;
    if (*p == '-') p++, last = static_cast<uint32_t>(std::strtoul(p, const_cast<char**>(&p), 0));
    if (*p == ',') p++;
    for (; id <= last && shown < 40; id++) {
      const uint16_t* t = GSmsgGetGSchar(id);
      if (t == nullptr) continue;
      shown++;
      std::string s, raw;
      const uint8_t* at = reinterpret_cast<const uint8_t*>(t);
      for (int n = 0; n < 160; n++) {
        char hex[8];
        std::snprintf(hex, sizeof hex, "%02X ", at[n]);
        raw += hex;
      }
      for (size_t i = 0; i < 600;) {
        uint16_t c;
        std::memcpy(&c, at + i, 2);
        i += 2;
        if (c == 0) break;
        if (c == 0xFFFF) {
          const uint8_t code = at[i++];
          char hex[16];
          if (code == 0x07 || code == 0x54) std::snprintf(hex, sizeof hex, "{%02X %02X}", code, at[i]), i++;
          else std::snprintf(hex, sizeof hex, "{%02X}", code);
          s += hex;
          continue;
        }
        s += c >= 0x20 && c < 0x7F ? static_cast<char>(c) : '?';
      }
      const uint32_t r = GSmsgGetRect(id);
      std::fprintf(stderr, "[talk] text 0x%X (rect %u x %u): %s\n[talk]   bytes: %s\n", id, r >> 16, r & 0xFFFF, s.c_str(), raw.c_str());
    }
  }
}

bool Show(const Page& p, int& answer, bool& cancelled) {
  Dump();
  const int n = static_cast<int>(p.choices.size());
  if (n > kChoices || p.text.empty()) return false;
  const std::vector<std::vector<std::string>> windows = Windows(p.text);
  Bytes msg;
  size_t lineCount = 0;
  msg.Code(0x07), msg.b.push_back(0x00);
  static const bool logWindows = std::getenv("XD_TALK_LOG") != nullptr;
  for (size_t w = 0; w < windows.size(); w++) {
    if (w != 0) msg.Code(kKeyWait), msg.Code(0x07), msg.b.push_back(0x00);
    for (size_t i = 0; i < windows[w].size(); i++) {
      if (i != 0) msg.Code(kCR);
      msg.Text(windows[w][i]);
      lineCount++;
      if (logWindows) std::fprintf(stderr, "[talk] window %zu line %zu: %s\n", w + 1, i + 1, windows[w][i].c_str());
    }
  }
  if (n == 0) msg.Code(kKeyEnd);
  if (!Write(kText, kTextRoom, msg)) return false;
  std::vector<int32_t> ids(static_cast<size_t>(std::max(n, 1)));
  for (int i = 0; i < n; i++) {
    Bytes c;
    c.Text(p.choices[static_cast<size_t>(i)]);
    if (!Write(kChoice + static_cast<uint32_t>(i), kChoiceRoom, c)) return false;
    ids[static_cast<size_t>(i)] = static_cast<int32_t>(kBank | (kChoice + static_cast<uint32_t>(i)));
  }
  std::fprintf(stderr, "[script %s] page \"%s\" up in the game's own windows: %zu line(s) in %zu window(s), %d choice(s) (game frame %u)\n", p.mod.c_str(), p.title.c_str(), lineCount, windows.size(), n, PortVI_GetFlipCount());
  winMsgOpenField(reinterpret_cast<void*>(static_cast<uintptr_t>(kBank | kText)), true, false);
  while (winMsgCheck() == 1) GSthreadSwitch();
  answer = 0, cancelled = false;
  while (n > 0) {
    const int32_t r = static_cast<int32_t>(menuSubOpenSelect2(0, ids.data(), n, 50, 145, 0, n, 1));
    std::fprintf(stderr, "[script %s] choice box answered %d of %d (game frame %u)\n", p.mod.c_str(), r, n, PortVI_GetFlipCount());
    if (r >= 0 && r < n) {
      answer = r;
      break;
    }
    if (p.cancel) {
      cancelled = true;
      break;
    }
  }
  winMsgCloseField(true);
  return true;
}
}

void AppendTalkTextsImpl(std::vector<std::pair<uint32_t, std::string>>& out) {
  out.emplace_back(talk::kBank | talk::kText, std::string(talk::kTextRoom - 1, ' '));
  out.emplace_back(talk::kBank | talk::kMeasure, std::string(talk::kMeasureRoom - 1, ' '));
  for (int i = 0; i < talk::kChoices; i++) out.emplace_back(talk::kBank | (talk::kChoice + static_cast<uint32_t>(i)), std::string(talk::kChoiceRoom - 1, ' '));
  out.emplace_back(talk::kBank | talk::kShopMoney, std::string(talk::kShopMoneyRoom - 1, ' '));
  out.emplace_back(talk::kBank | talk::kShopTitle, std::string(talk::kShopTitleRoom - 1, ' '));
}

struct RealShopState {
  std::string mod, currency;
  std::vector<uint16_t> goods;
  std::map<uint16_t, int64_t> price;
  int purchases = 0, shop = 0;
  bool texted = false, titled = false;
  int32_t titleWas = 0;
};
RealShopState sRealShop;
int RealShopPrice(uint16_t id) {
  const auto it = sRealShop.price.find(id);
  return it == sRealShop.price.end() ? 0 : static_cast<int>(std::min<int64_t>(it->second, 999999999));
}
void RealShopTextDump(int shop) {
  const ShopSalesmanRow& c = shopSalesman[shopData[shop].clerk];
  std::fprintf(stderr, "[shop text] shop %d clerk %d title id 0x%X\n", shop, shopData[shop].clerk, static_cast<unsigned>(shopmode[0]));
  auto dump = [](const char* what, uint32_t id) {
    const uint16_t* t = GSmsgGetGSchar(id);
    std::string out;
    for (int i = 0; t != nullptr && i < 200 && t[i] != 0; i++) {
      char b[16];
      if (t[i] >= 0x20 && t[i] < 0x7F) out += static_cast<char>(t[i]);
      else std::snprintf(b, sizeof b, "<%X>", t[i]), out += b;
    }
    std::fprintf(stderr, "[shop text] %s 0x%X: %s\n", what, id, out.c_str());
  };
  for (int i : {0, 3, 9}) {
    const uint8_t* t = reinterpret_cast<const uint8_t*>(GSmsgGetGSchar(c.msg[i]));
    std::string hex;
    for (int k = 0; t != nullptr && k < 40; k++) { char b[8]; std::snprintf(b, sizeof b, "%02X ", t[k]); hex += b; }
    std::fprintf(stderr, "[shop text] bytes of code %d: %s\n", i, hex.c_str());
  }
  dump("title", static_cast<uint32_t>(shopmode[0]));
  for (int i = 0; i < 14; i++) dump(("code " + std::to_string(i)).c_str(), c.msg[i]);
}
int RealShopBalance() {
  if (!sRealShop.texted) {
    sRealShop.texted = true;
    if (const char* d = std::getenv("XD_SHOP_TEXT_DUMP"); d != nullptr && d[0] == '1') RealShopTextDump(sRealShop.shop);
  }
 return static_cast<int>(std::min<int64_t>(sValues.Balance(sRealShop.mod, sRealShop.currency), 999999999)); }
void RealShopPay(int amount) {
  std::string why;
  if (!sValues.Spend(sRealShop.mod, sRealShop.currency, amount, why)) {
    std::fprintf(stderr, "[script %s] real shop: the payment of %d was refused: %s\n", sRealShop.mod.c_str(), amount, why.c_str());
    return;
  }
  sRealShop.purchases++;
  std::fprintf(stderr, "[script %s] real shop: paid %d, %lld left\n", sRealShop.mod.c_str(), amount, static_cast<long long>(sValues.Balance(sRealShop.mod, sRealShop.currency)));
}
bool RealShopOn() {
  static const bool on = [] { const char* e = std::getenv("XD_MODSHOP_REAL"); return e == nullptr || std::strcmp(e, "0") != 0; }();
  return on;
}
void ShowRealShop(const Page& page, Runner& out) {
  sRealShop = RealShopState();
  sRealShop.mod = page.mod, sRealShop.currency = page.currency;
  std::map<uint16_t, int> before;
  for (const ShopItem& it : page.items) {
    sRealShop.goods.push_back(it.item);
    sRealShop.price[it.item] = it.price;
    before[it.item] = ItemsInBag(it.item);
  }
  sRealShop.goods.push_back(0);
  const engine::mods::CurrencyInfo* c = sValues.Currency(page.mod, page.currency);
  std::string name = c != nullptr ? c->name : page.currency;
  if (name.size() > 7) name = page.currency;
  for (char& ch : name) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
  bool texted = false;
  {
    talk::Bytes b;
    b.Code(0x50);
    b.Text(" " + name.substr(0, 12));
    texted = talk::Write(talk::kShopMoney, talk::kShopMoneyRoom, b);
  }
  {
    std::string t = page.title;
    for (char& ch : t) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    talk::Bytes b;
    b.Text(t.substr(0, 20));
    sRealShop.titled = !page.title.empty() && talk::Write(talk::kShopTitle, talk::kShopTitleRoom, b);
  }
  static MenuShopPortGoods goods;
  goods = MenuShopPortGoods{sRealShop.goods.data(), RealShopPrice, RealShopBalance, RealShopPay, nullptr, texted ? (talk::kBank | talk::kShopMoney) : 0u,
                         nullptr, sRealShop.titled ? (talk::kBank | talk::kShopTitle) : 0u};
  static const int shop = [] { const char* e = std::getenv("XD_SHOP_BORROW"); return e != nullptr ? std::atoi(e) : 0; }();
  sRealShop.shop = shop;
  std::fprintf(stderr, "[script %s] real shop up: %zu goods, the game's shop %d (game frame %u)\n", page.mod.c_str(), page.items.size(), shop, PortVI_GetFlipCount());
  peopleBlock();
  menuShopPortGoods = &goods;
  menuShopOpen(shop);
  menuShopPortGoods = nullptr;
  peopleUnblock();
  out.purchases = sRealShop.purchases;
  for (const ShopItem& it : page.items) {
    if (ItemsInBag(it.item) > before[it.item]) out.lastBought = it.item;
  }
  std::fprintf(stderr, "[script %s] real shop closed: %d purchase(s), %lld left\n", page.mod.c_str(), out.purchases,
               static_cast<long long>(sValues.Balance(page.mod, page.currency)));
}

std::atomic<bool> sShowing{false};
void ShowBlocking(const Page& page) {
  if (sShowing.exchange(true)) {
    std::fprintf(stderr, "[script %s] page \"%s\" refused: another page is up\n", page.mod.c_str(), page.title.c_str());
    return;
  }
  struct Free { ~Free() { sShowing = false; } } free_;
  if (page.kind == Page::Kind::Shop && page.real && InStory() && talk::On() && RealShopOn()) {
    Runner r;
    Start(r, page);
    ShowRealShop(r.page, r);
    r.done = true;
    Deliver(r);
    return;
  }
  if (page.kind == Page::Kind::List && InStory() && talk::On()) {
    Runner r;
    Start(r, page);
    int answer = 0;
    bool cancelled = false;
    if (talk::Show(r.page, answer, cancelled)) {
      r.cursor = answer, r.cancelled = cancelled, r.done = true;
      std::fprintf(stderr, "[script %s] page \"%s\" closed: %s\n", page.mod.c_str(), r.page.title.c_str(), cancelled ? "cancelled" : "answered");
      Deliver(r);
      return;
    }
    std::fprintf(stderr, "[script %s] page \"%s\": too long for the game's own windows, shown in the port's look\n", page.mod.c_str(), page.title.c_str());
  }
  Runner local;
  Start(local, page);
  {
    std::lock_guard<std::mutex> lock(sUiLock);
    sActive = std::make_unique<Runner>(local);
  }
  uint32_t last = PortVI_GetFlipCount();
  uint16_t prev = PageHeld();
  int heldUp = 0, heldDown = 0;
  std::fprintf(stderr, "[script %s] page \"%s\" up (%zu choices)\n", page.mod.c_str(), local.page.title.c_str(), local.page.choices.size());
  while (!local.done) {
    GSthreadSwitch();
    const uint32_t flip = PortVI_GetFlipCount();
    if (flip == last) continue;
    last = flip;
    const uint16_t held = PageHeld();
    static const bool trace = std::getenv("XD_MODPAGE_LOG") != nullptr;
    if (trace && (held != prev || flip % 60 == 0)) std::fprintf(stderr, "[script %s] page trace: game frame %u held 0x%04x\n", page.mod.c_str(), flip, static_cast<unsigned>(held));
    const uint16_t pressed = static_cast<uint16_t>(held & ~prev);
    uint16_t repeat = pressed & (kUp | kDown);
    heldUp = (held & kUp) ? heldUp + 1 : 0;
    heldDown = (held & kDown) ? heldDown + 1 : 0;
    if (heldUp > 15 && (heldUp - 15) % 5 == 0) repeat |= kUp;
    if (heldDown > 15 && (heldDown - 15) % 5 == 0) repeat |= kDown;
    prev = held;
    if (pressed != 0) std::fprintf(stderr, "[script %s] page: buttons 0x%04x, cursor %d\n", page.mod.c_str(), static_cast<unsigned>(pressed), local.cursor);
    Step(local, pressed, repeat);
    std::lock_guard<std::mutex> lock(sUiLock);
    sActive = std::make_unique<Runner>(local);
  }
  {
    std::lock_guard<std::mutex> lock(sUiLock);
    sActive.reset();
  }
  for (int tries = 0; tries < 300 && (PageHeld() & (kA | kB | kStart | kUp | kDown)) != 0; tries++) {
    const uint32_t before = PortVI_GetFlipCount();
    while (PortVI_GetFlipCount() == before) GSthreadSwitch();
  }
  std::fprintf(stderr, "[script %s] page \"%s\" closed: %s\n", page.mod.c_str(), local.page.title.c_str(), local.cancelled ? "cancelled" : "answered");
  Deliver(local);
}

struct MenuEntry {
  std::string mod, id, label, run;
};
std::vector<MenuEntry> sEntries;

struct MoveChange {
  uint16_t id = 0;
  int power = -1, accuracy = -1, priority = -999, type = -1;
};
struct SpeciesChange {
  uint16_t id = 0;
  int types[2] = {-1, -1}, abilities[2] = {-1, -1};
};
struct BattleArm {
  bool armed = false;
  std::string mod;
  bool hasBag = false, bag = true, hasGen4 = false, gen4 = false;
  std::vector<MoveChange> moves;
  std::vector<SpeciesChange> species;
};
BattleArm sArm;
bool sApplied = false, sAppliedRules = false;
std::vector<std::string> sSavedRules;
struct MoveBackup { uint16_t id; int16_t power; uint8_t accuracy, type; uint8_t priority; };
struct SpeciesBackup { uint16_t id; uint8_t types[2], abilities[2]; };
std::vector<MoveBackup> sMoveBackup;
std::vector<SpeciesBackup> sSpeciesBackup;

std::string One(const std::vector<Value>& a, size_t n, const char* usage) { return a.size() == n ? std::string() : std::string(usage); }

Value ApiValueGet(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::String) { error = "value_get(\"name\")"; return Value(); }
  return Value::Int(sValues.Get(mod, args[0].text));
}
Value ApiValueSet(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 2 || args[0].kind != Value::Kind::String || args[1].kind != Value::Kind::Int) { error = "value_set(\"name\", whole number)"; return Value(); }
  std::string why;
  if (!sValues.Set(mod, args[0].text, args[1].integer, why)) {
    std::fprintf(stderr, "[script %s] value_set(\"%s\") refused: %s\n", mod.c_str(), args[0].text.c_str(), why.c_str());
    return Value::Bool(false);
  }
  return Value::Bool(true);
}
Value ApiValueAdd(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 2 || args[0].kind != Value::Kind::String || args[1].kind != Value::Kind::Int) { error = "value_add(\"name\", whole number)"; return Value(); }
  std::string why;
  int64_t result = 0;
  if (!sValues.Add(mod, args[0].text, args[1].integer, result, why)) {
    std::fprintf(stderr, "[script %s] value_add(\"%s\") refused: %s\n", mod.c_str(), args[0].text.c_str(), why.c_str());
    return Value();
  }
  return Value::Int(result);
}
Value ApiSavedVersion(const std::string& mod, const std::vector<Value>&, std::string&) {
  const auto it = sSaved.find(mod);
  return it == sSaved.end() || it->second.empty() ? Value() : Value::Text(it->second);
}
Value ApiDefineCurrency(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Table) { error = "define_currency{id = \"bp\", name = \"Battle Points\", max = 9999}"; return Value(); }
  std::string id, name, why;
  const Value* max = Field(args[0], "max");
  if (!Text(args[0], "id", id, 40) || !Text(args[0], "name", name, 40) || (max != nullptr && max->kind != Value::Kind::Int)) { error = "define_currency{id = \"bp\", name = \"Battle Points\", max = 9999}"; return Value(); }
  if (!sValues.Define(mod, id, name, max != nullptr ? max->integer : 999999, why)) {
    std::fprintf(stderr, "[script %s] define_currency(\"%s\") refused: %s\n", mod.c_str(), id.c_str(), why.c_str());
    return Value::Bool(false);
  }
  return Value::Bool(true);
}
Value ApiCurrencyGet(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::String) { error = "currency_get(\"id\")"; return Value(); }
  return Value::Int(sValues.Balance(mod, args[0].text));
}
Value ApiCurrencyAdd(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 2 || args[0].kind != Value::Kind::String || args[1].kind != Value::Kind::Int) { error = "currency_add(\"id\", amount)"; return Value(); }
  std::string why;
  int64_t result = 0;
  if (!sValues.Earn(mod, args[0].text, args[1].integer, result, why)) {
    std::fprintf(stderr, "[script %s] currency_add(\"%s\") refused: %s\n", mod.c_str(), args[0].text.c_str(), why.c_str());
    return Value();
  }
  return Value::Int(result);
}
Value ApiCurrencySpend(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 2 || args[0].kind != Value::Kind::String || args[1].kind != Value::Kind::Int) { error = "currency_spend(\"id\", amount)"; return Value(); }
  std::string why;
  if (!sValues.Spend(mod, args[0].text, args[1].integer, why)) {
    std::fprintf(stderr, "[script %s] currency_spend(\"%s\", %lld): %s\n", mod.c_str(), args[0].text.c_str(), static_cast<long long>(args[1].integer), why.c_str());
    return Value::Bool(false);
  }
  return Value::Bool(true);
}

Value ApiMessageNumber(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 2 || args[0].kind != Value::Kind::Int || args[1].kind != Value::Kind::Int) { error = "message_number(1 or 2, number)"; return Value(); }
  if (args[0].integer < 1 || args[0].integer > 2 || args[1].integer < 0 || args[1].integer > 999999999) {
    std::fprintf(stderr, "[script %s] message_number refused: the slot is 1 or 2, the number 0 to 999999999\n", mod.c_str());
    return Value::Bool(false);
  }
  sNumbers[args[0].integer - 1] = static_cast<int>(args[1].integer);
  msgctrlSetValue(args[0].integer == 1 ? 0x2F : 0x30, static_cast<uintptr_t>(args[1].integer));
  return Value::Bool(true);
}
Value ApiMessageText(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  static uint16_t buffers[2][48];
  if (args.size() != 2 || args[0].kind != Value::Kind::Int || args[1].kind != Value::Kind::String) { error = "message_text(1 or 2, \"text\")"; return Value(); }
  if (args[0].integer < 1 || args[0].integer > 2) {
    std::fprintf(stderr, "[script %s] message_text refused: the slot is 1 or 2\n", mod.c_str());
    return Value::Bool(false);
  }
  uint16_t* b = buffers[args[0].integer - 1];
  size_t n = 0;
  const std::string& s = args[1].text;
  for (size_t i = 0; i < s.size() && n < 46;) {
    const uint8_t c = static_cast<uint8_t>(s[i]);
    uint32_t cp = c;
    size_t len = 1;
    if (c >= 0xE0 && i + 2 < s.size()) cp = (c & 0x0Fu) << 12 | (static_cast<uint8_t>(s[i + 1]) & 0x3Fu) << 6 | (static_cast<uint8_t>(s[i + 2]) & 0x3Fu), len = 3;
    else if (c >= 0xC0 && i + 1 < s.size()) cp = (c & 0x1Fu) << 6 | (static_cast<uint8_t>(s[i + 1]) & 0x3Fu), len = 2;
    b[n++] = static_cast<uint16_t>(cp >= 0x20 && cp < 0xFF00 ? cp : '?');
    i += len;
  }
  b[n] = 0;
  sTexts[args[0].integer - 1] = s.substr(0, 46);
  msgctrlSetValue(args[0].integer == 1 ? 0x4D : 0x57, reinterpret_cast<uintptr_t>(b));
  return Value::Bool(true);
}
Value ApiMessageSpecies(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "message_species(species)"; return Value(); }
  if (pokemon_data_number == nullptr || args[0].integer < 1 || args[0].integer >= static_cast<int64_t>(*pokemon_data_number)) {
    std::fprintf(stderr, "[script %s] message_species refused: no such species\n", mod.c_str());
    return Value::Bool(false);
  }
  msgctrlSetValue(0x4E, static_cast<uintptr_t>(args[0].integer));
  return Value::Bool(true);
}
Value ApiMessageItem(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 2 || args[0].kind != Value::Kind::Int || args[1].kind != Value::Kind::Int) { error = "message_item(1 or 2, item)"; return Value(); }
  if (args[0].integer < 1 || args[0].integer > 2 || item_data_prime_number == nullptr || args[1].integer < 1 || args[1].integer >= static_cast<int64_t>(*item_data_prime_number)) {
    std::fprintf(stderr, "[script %s] message_item refused: the slot is 1 or 2 and the item must exist\n", mod.c_str());
    return Value::Bool(false);
  }
  msgctrlSetValue(args[0].integer == 1 ? 0x2D : 0x2E, static_cast<uintptr_t>(args[1].integer));
  return Value::Bool(true);
}
Value ApiMessageMove(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "message_move(move)"; return Value(); }
  if (waza_data_number == nullptr || args[0].integer < 1 || args[0].integer >= static_cast<int64_t>(*waza_data_number)) {
    std::fprintf(stderr, "[script %s] message_move refused: no such move\n", mod.c_str());
    return Value::Bool(false);
  }
  msgctrlSetValue(0x39, static_cast<uintptr_t>(args[0].integer));
  return Value::Bool(true);
}
Value ApiFill(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::String) { error = "fill(\"text with {value:streak}\")"; return Value(); }
  return Value::Text(Fill(mod, args[0].text));
}

bool ReadPage(const std::string& mod, const Value& t, Page::Kind kind, Page& page, std::string& why) {
  if (t.kind != Value::Kind::Table) { why = "a table is needed: {title = ..., text = ..., choices = {...}, on_choice = \"story function\"}"; return false; }
  page = Page();
  page.kind = kind;
  page.mod = mod;
  Text(t, "title", page.title, 40);
  Text(t, "text", page.text, 1000);
  if (const Value* tx = Field(t, "text"); tx != nullptr && tx->kind == Value::Kind::String && tx->text.size() > 1000) {
    std::fprintf(stderr, "[script %s] page \"%s\": the text is %zu letters long; only the first 1000 are shown (split it into two pages)\n", mod.c_str(), page.title.c_str(), tx->text.size());
  }
  Text(t, "on_choice", page.callback, 60);
  if (const Value* c = Field(t, "cancel"); c != nullptr && c->kind == Value::Kind::Bool) page.cancel = c->boolean;
  if (const Value* ch = Field(t, "choices"); ch != nullptr && ch->kind != Value::Kind::Nil) {
    if (ch->kind != Value::Kind::List || ch->fieldValues.size() > 64) { why = "choices is a list of up to 64 texts"; return false; }
    for (const Value& e : ch->fieldValues) {
      if (e.kind != Value::Kind::String) { why = "every choice is a text"; return false; }
      page.choices.push_back(e.text.substr(0, 60));
    }
  }
  if (kind == Page::Kind::Pick) {
    const Value* p = Field(t, "pick");
    if (p == nullptr || p->kind != Value::Kind::Int || p->integer < 1 || p->integer > static_cast<int64_t>(page.choices.size())) { why = "pick is how many to choose (1 up to the number of choices)"; return false; }
    page.pick = static_cast<int>(p->integer);
  }
  if (kind == Page::Kind::List && page.choices.empty() && page.text.empty() && page.title.empty()) { why = "a page with nothing on it"; return false; }
  return true;
}
Value Queue(const std::string& mod, Page::Kind kind, const std::vector<Value>& args, std::string& error, const char* usage) {
  if (args.size() != 1) { error = usage; return Value(); }
  Page page;
  std::string why;
  if (!ReadPage(mod, args[0], kind, page, why)) { error = std::string(usage) + ": " + why; return Value(); }
  if (sPending.size() >= 8) {
    std::fprintf(stderr, "[script %s] page refused: too many pages waiting\n", mod.c_str());
    return Value::Bool(false);
  }
  sPending.push_back(std::move(page));
  return Value::Bool(true);
}
Value ApiModPage(const std::string& mod, const std::vector<Value>& a, std::string& e) { return Queue(mod, Page::Kind::List, a, e, "mod_page{title, text, choices, on_choice}"); }
Value ApiModPick(const std::string& mod, const std::vector<Value>& a, std::string& e) { return Queue(mod, Page::Kind::Pick, a, e, "mod_pick{title, text, choices, pick, on_choice}"); }
Value ApiModShop(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  const char* usage = "mod_shop{currency = \"bp\", title = \"Prize counter\", items = {{item = ITEM.LEFTOVERS, price = 48}, ...}, on_choice = \"story function\"}";
  Page page;
  std::string why;
  if (args.size() != 1 || !ReadPage(mod, args[0], Page::Kind::Shop, page, why)) { error = std::string(usage) + (why.empty() ? "" : ": " + why); return Value(); }
  if (!Text(args[0], "currency", page.currency, 40) || sValues.Currency(mod, page.currency) == nullptr) {
    error = "mod_shop: the currency must be declared first with define_currency";
    return Value();
  }
  const Value* items = Field(args[0], "items");
  if (items == nullptr || items->kind != Value::Kind::List || items->fieldValues.empty() || items->fieldValues.size() > 40) { error = "mod_shop: items is a list of 1 to 40 {item, price}"; return Value(); }
  for (const Value& e : items->fieldValues) {
    const Value* it = Field(e, "item");
    const Value* pr = Field(e, "price");
    if (it == nullptr || pr == nullptr || it->kind != Value::Kind::Int || pr->kind != Value::Kind::Int || it->integer < 1 || pr->integer < 0 || pr->integer > 999999999) {
      error = "mod_shop: every item is {item = ITEM.X, price = whole number 0 or more}";
      return Value();
    }
    if (item_data_prime_number != nullptr && it->integer >= static_cast<int64_t>(*item_data_prime_number)) { error = "mod_shop: no such item " + std::to_string(it->integer); return Value(); }
    ShopItem one{static_cast<uint16_t>(it->integer), pr->integer, ""};
    Text(e, "desc", one.desc, 240);
    page.items.push_back(std::move(one));
  }
  if (const Value* real = Field(args[0], "real"); real != nullptr && real->kind == Value::Kind::Bool) page.real = real->boolean;
  if (sPending.size() >= 8) return Value::Bool(false);
  sPending.push_back(std::move(page));
  return Value::Bool(true);
}

Value ApiAddMenuEntry(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  const char* usage = "add_menu_entry{id = \"tower\", label = \"BATTLE TOWER\", run = \"story function\"}";
  if (args.size() != 1 || args[0].kind != Value::Kind::Table) { error = usage; return Value(); }
  MenuEntry e;
  e.mod = mod;
  if (!Text(args[0], "id", e.id, 40) || !Text(args[0], "label", e.label, 30) || !Text(args[0], "run", e.run, 60) || e.label.empty()) { error = usage; return Value(); }
  if (const Value* where = Field(args[0], "where"); where != nullptr && !(where->kind == Value::Kind::String && where->text == "field")) {
    std::fprintf(stderr, "[script %s] add_menu_entry(\"%s\") refused: only where = \"field\" (the field menu) exists; the PC and PDA screens are the game's own\n", mod.c_str(), e.id.c_str());
    return Value::Bool(false);
  }
  for (const MenuEntry& o : sEntries) {
    if (o.mod == mod && o.id == e.id) {
      sEntries.erase(std::remove_if(sEntries.begin(), sEntries.end(), [&](const MenuEntry& m) { return m.mod == mod && m.id == e.id; }), sEntries.end());
      break;
    }
  }
  if (sEntries.size() >= 8) {
    std::fprintf(stderr, "[script %s] add_menu_entry refused: at most 8 entries in all\n", mod.c_str());
    return Value::Bool(false);
  }
  sEntries.push_back(e);
  std::fprintf(stderr, "[script %s] menu entry \"%s\" (%s) -> %s\n", mod.c_str(), e.label.c_str(), e.id.c_str(), e.run.c_str());
  return Value::Bool(true);
}

Value ApiSaveGame(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (!args.empty()) { error = "save_game()"; return Value(); }
  Value out = Value::Table();
  const auto say = [&](const char* status, const char* line) {
    std::fprintf(stderr, "[script %s] save_game: %s (%s)\n", mod.c_str(), status, line);
    out.Set("status", Value::Text(status));
    return out;
  };
  if (!InStory()) return say("not_allowed", "only from a story function: a hook cannot wait for the memory card");
  xd::rentalbox::End("save_game: rentals are never saved");
  if (fightIsFight() != 0) return say("in_battle", "no saving in a battle");
  if (pokecoloGetRomVersion() == 1 || GSflagGet(0x3DE) == 0) return say("not_here", "the game does not allow saving at this point of the story");
  void* backup = memcardMemAllocForSavedata();
  std::memcpy(backup, savedataGetStatus(nullptr, 0), 0x27FD0);
  bool other = false;
  if (memcardTaskCall(3, 2, 0) == 3 && gamedatasaveGetStatus(nullptr, 4) != 0) {
    const uintptr_t mine = heroGetStatus(savedataGetStatus(backup, 2), 2, 0), card = heroGetStatus(nullptr, 2, 0);
    other = mine != card && gamedatasaveGetStatus(backup, 4) != 0;
  }
  std::memcpy(savedataGetStatus(nullptr, 0), backup, 0x27FD0);
  memcardMemFreeForSavedata(backup);
  if (other) return say("other_save", "the memory card holds another trainer's save: not written over");
  const int32_t r = PortXD_SaveForced();
  if (r != 4) {
    char line[80];
    std::snprintf(line, sizeof line, "the memory card job ended with %d", r);
    return say("card_error", line);
  }
  return say("saved", "written");
}

Value ApiBattleRules(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  const char* usage = "battle_rules{bag = false, gen4 = true}";
  if (args.size() != 1 || args[0].kind != Value::Kind::Table) { error = usage; return Value(); }
  if (fightIsFight() != 0 && !sArming) {
    std::fprintf(stderr, "[script %s] battle_rules refused: a battle is running (rules are for the next one)\n", mod.c_str());
    return Value::Bool(false);
  }
  for (const std::string& k : args[0].fieldNames) {
    if (k == "level") {
      std::fprintf(stderr, "[script %s] battle_rules refused: \"level\" (all Pokemon at one level) is not built; lend_team / set_trainer_team set their members' levels\n", mod.c_str());
      return Value::Bool(false);
    }
    if (k != "bag" && k != "gen4") { error = std::string(usage) + ": the game does not know \"" + k + "\" (bag, gen4)"; return Value(); }
  }
  BattleArm next = sArm;
  next.armed = true;
  next.mod = mod;
  if (const Value* b = Field(args[0], "bag")) { if (b->kind != Value::Kind::Bool) { error = "bag is true or false"; return Value(); } next.hasBag = true, next.bag = b->boolean; }
  if (const Value* g = Field(args[0], "gen4")) {
    if (g->kind != Value::Kind::Bool) { error = "gen4 is true or false"; return Value(); }
    bool has = false;
    for (const xd::challenges::Rule& r : xd::challenges::Rules()) has = has || std::strcmp(r.id, "gen4_rules") == 0;
    if (!has) {
      std::fprintf(stderr, "[script %s] battle_rules refused: the Gen 4 rules are not in this game\n", mod.c_str());
      return Value::Bool(false);
    }
    next.hasGen4 = true, next.gen4 = g->boolean;
  }
  sArm = next;
  std::fprintf(stderr, "[script %s] battle_rules: armed for the next battle%s%s\n", mod.c_str(), sArm.hasBag ? (sArm.bag ? " bag on" : " bag off") : "", sArm.hasGen4 ? (sArm.gen4 ? " gen4 on" : " gen4 off") : "");
  return Value::Bool(true);
}

Value ApiBattleTables(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  const char* usage = "battle_tables{moves = {{move = MOVE.X, power = 90}}, species = {{species = SPECIES.X, types = {a, b}}}}";
  if (args.size() != 1 || args[0].kind != Value::Kind::Table) { error = usage; return Value(); }
  if (fightIsFight() != 0 && !sArming) {
    std::fprintf(stderr, "[script %s] battle_tables refused: a battle is running (the change is for the next one)\n", mod.c_str());
    return Value::Bool(false);
  }
  BattleArm next = sArm;
  next.moves.clear(), next.species.clear();
  for (size_t i = 0; i < args[0].fieldNames.size(); i++) {
    const std::string& group = args[0].fieldNames[i];
    const Value& rows = args[0].fieldValues[i];
    if (group != "moves" && group != "species") { error = std::string(usage) + ": the game does not know \"" + group + "\" (moves, species)"; return Value(); }
    if (rows.kind != Value::Kind::List) { error = std::string(usage) + ": " + group + " is a list of rows"; return Value(); }
    for (size_t j = 0; j < rows.fieldValues.size(); j++) {
      const bool moves = group == "moves";
      const Value& row = rows.fieldValues[j];
      const Value* idv = Field(row, moves ? "move" : "species");
      if (idv == nullptr || idv->kind != Value::Kind::Int || idv->integer < 1) { error = std::string("battle_tables: every row of ") + group + " names its " + (moves ? "move" : "species") + " (" + (moves ? "move = MOVE.X" : "species = SPECIES.X") + ")"; return Value(); }
      const int64_t id = idv->integer;
      if ((moves && (waza_data_number == nullptr || id >= static_cast<int64_t>(*waza_data_number))) || (!moves && (pokemon_data_number == nullptr || id >= static_cast<int64_t>(*pokemon_data_number)))) {
        error = "battle_tables: no such " + std::string(moves ? "move " : "species ") + std::to_string(id);
        return Value();
      }
      MoveChange m;
      SpeciesChange s;
      m.id = s.id = static_cast<uint16_t>(id);
      for (size_t k = 0; k < row.fieldNames.size(); k++) {
        const std::string& f = row.fieldNames[k];
        const Value& v = row.fieldValues[k];
        if (f == "move" || f == "species") continue;
        const auto whole = [&](int64_t lo, int64_t hi) { return v.kind == Value::Kind::Int && v.integer >= lo && v.integer <= hi; };
        if (moves && f == "power" && whole(0, 255)) m.power = static_cast<int>(v.integer);
        else if (moves && f == "accuracy" && whole(0, 255)) m.accuracy = static_cast<int>(v.integer);
        else if (moves && f == "priority" && whole(-6, 6)) m.priority = static_cast<int>(v.integer);
        else if (moves && f == "type" && whole(0, 255)) m.type = static_cast<int>(v.integer);
        else if (!moves && (f == "types" || f == "abilities") && v.kind == Value::Kind::List && v.fieldValues.size() == 2 && v.fieldValues[0].kind == Value::Kind::Int && v.fieldValues[1].kind == Value::Kind::Int &&
                 v.fieldValues[0].integer >= 0 && v.fieldValues[0].integer <= 255 && v.fieldValues[1].integer >= 0 && v.fieldValues[1].integer <= 255) {
          int* dest = f == "types" ? s.types : s.abilities;
          dest[0] = static_cast<int>(v.fieldValues[0].integer), dest[1] = static_cast<int>(v.fieldValues[1].integer);
        } else if (f == "hp" || f == "attack" || f == "defense" || f == "sp_attack" || f == "sp_defense" || f == "speed" || f == "pp") {
          std::fprintf(stderr, "[script %s] battle_tables refused: \"%s\" is kept in the save (a Pokemon's stats and PP are written from it); use a data file (change-data.md) for that\n", mod.c_str(), f.c_str());
          return Value::Bool(false);
        } else {
          error = "battle_tables: \"" + f + "\" is not a field the game can change for one battle (moves: power, accuracy, priority, type; species: types, abilities) or its value is out of range";
          return Value();
        }
      }
      (moves ? next.moves.push_back(m) : next.species.push_back(s));
    }
  }
  if (next.moves.size() + next.species.size() > 40) { error = "battle_tables: at most 40 rows"; return Value(); }
  next.armed = true;
  next.mod = mod;
  sArm = next;
  std::fprintf(stderr, "[script %s] battle_tables: armed for the next battle (%zu move(s), %zu species)\n", mod.c_str(), sArm.moves.size(), sArm.species.size());
  return Value::Bool(true);
}

}

namespace {

bool TakePending(Page& out) {
  if (sPending.empty()) return false;
  out = sPending.front();
  sPending.erase(sPending.begin());
  return true;
}

struct Hub {
  std::unique_ptr<Runner> runner;
};
Hub sHub;

void HubNext() {
  Page p;
  if (TakePending(p)) {
    sHub.runner = std::make_unique<Runner>();
    Start(*sHub.runner, p);
  }
}

std::vector<std::string> ActiveRules() {
  std::vector<std::string> ids;
  for (const xd::challenges::Rule& r : xd::challenges::Rules()) {
    if (xd::challenges::Active(r.id)) ids.push_back(r.id);
  }
  return ids;
}

void PutTablesBack() {
  for (const MoveBackup& b : sMoveBackup) {
    if (WazaData* w = wazaDataBiosGetPtr(b.id)) w->iryoku = b.power, w->avg = b.accuracy, w->zokuseiDataId = b.type, w->pri = b.priority;
  }
  for (const SpeciesBackup& b : sSpeciesBackup) {
    if (PokemonData* p = pokemonDataBiosGetPtr(b.id)) {
      p->zokuseiDataId[0] = b.types[0], p->zokuseiDataId[1] = b.types[1], p->tokuseiDataId[0] = b.abilities[0], p->tokuseiDataId[1] = b.abilities[1];
    }
  }
  if (!sMoveBackup.empty() || !sSpeciesBackup.empty()) std::fprintf(stderr, "[script] the game's tables are as the game has them again (%zu move(s), %zu species put back)\n", sMoveBackup.size(), sSpeciesBackup.size());
  sMoveBackup.clear(), sSpeciesBackup.clear();
}

struct PickMark {
  int box = 0, place = 0, kind = 0;
  std::string text;
};
struct PickState {
  bool on = false;
  std::string mod, fn, header, note;
  int count = -1, total = 0;
  std::vector<PickMark> marks;
  bool details = false;
};
std::mutex sPickLock;
PickState sPick;
struct PickSeen { short x = 0, y = 0; uint32_t tick = 0; };
std::map<int, PickSeen> sPickSeen;
uint32_t sPickTick = 1;
IntCaller sIntCaller = nullptr;
std::function<int(int, int)> sNativeChoose;

int PickKey(int box, int place) { return box * 100 + place; }
bool PickPlace(int box, int place, int& lb, int& lp) {
  if (place >= 10 && place < 40) { lb = box + 1, lp = place - 9; return true; }
  if (place >= 4 && place < 10) { lb = 0, lp = place - 3; return true; }
  return false;
}
int PickChoose(int box, int place, Pokemon*) {
  int lb = 0, lp = 0;
  if (!PickPlace(box, place, lb, lp)) return 0;
  std::string mod, fn;
  {
    std::lock_guard<std::mutex> lock(sPickLock);
    if (!sPick.on) return 0;
    mod = sPick.mod, fn = sPick.fn;
  }
  std::function<int(int, int)> native;
  {
    std::lock_guard<std::mutex> lock(sPickLock);
    native = sNativeChoose;
  }
  if (native) return native(lb, lp) != 0 ? 1 : 0;
  int64_t out = 0;
  if (sIntCaller == nullptr || fn.empty() || !sIntCaller(mod, fn, {Value::Int(lb), Value::Int(lp)}, out)) return 0;
  return out != 0 ? 1 : 0;
}
void PickSlotDraw(int box, int place, Pokemon*, short x, short y) {
  int lb = 0, lp = 0;
  if (!PickPlace(box, place, lb, lp)) return;
  std::lock_guard<std::mutex> lock(sPickLock);
  sPickSeen[PickKey(lb, lp)] = {x, y, sPickTick};
}
void PickOff() {
  std::lock_guard<std::mutex> lock(sPickLock);
  sPick = PickState();
  sPickSeen.clear();
  sNativeChoose = nullptr;
  menuPcBoxChoose = nullptr;
  menuPcBoxSlotDraw = nullptr;
}
Value ApiPcPick(const std::string& mod, const std::vector<Value>& a, std::string& error) {
  const char* usage = "pc_pick{on_choose = \"story function\", header = \"...\", count = 1, of = 3, note = \"...\", marks = {{box = 1, place = 1, text = \"1\", mark = \"normal\"}, ...}, straight = true} or pc_pick(false)";
  if (a.size() != 1) { error = usage; return Value(); }
  if (a[0].kind == Value::Kind::Bool && !a[0].boolean) {
    if (sPick.on) std::fprintf(stderr, "[script %s] pc_pick: off\n", mod.c_str());
    PickOff();
    xd::rentalbox::End("pc_pick(false)");
    return Value::Bool(true);
  }
  if (a[0].kind != Value::Kind::Table) { error = usage; return Value(); }
  const Value& tb = a[0];
  PickState s;
  s.on = true;
  s.mod = mod;
  auto text = [&](const char* name, std::string& out, size_t max) {
    if (const Value* v = Field(tb, name)) {
      if (v->kind == Value::Kind::Nil) return true;
      if (v->kind != Value::Kind::String) return false;
      out = v->text.substr(0, max);
    }
    return true;
  };
  if (!text("on_choose", s.fn, 60) || !text("header", s.header, 80) || !text("note", s.note, 160)) { error = usage; return Value(); }
  if (s.fn.empty()) { error = "pc_pick: on_choose (a story function) is needed"; return Value(); }
  if (const Value* m = Field(tb, "marks"); m != nullptr && m->kind != Value::Kind::Nil) {
    if (m->kind != Value::Kind::List && !(m->kind == Value::Kind::Table && m->fieldValues.empty())) { error = usage; return Value(); }
    for (const Value& e : m->fieldValues) {
      const Value* b = Field(e, "box");
      const Value* p = Field(e, "place");
      if (b == nullptr || p == nullptr || b->kind != Value::Kind::Int || p->kind != Value::Kind::Int) { error = "pc_pick: each mark needs box and place"; return Value(); }
      PickMark k;
      k.box = static_cast<int>(b->integer), k.place = static_cast<int>(p->integer);
      if (const Value* x = Field(e, "text"); x != nullptr && x->kind == Value::Kind::String) k.text = x->text.substr(0, 16);
      if (const Value* x = Field(e, "mark"); x != nullptr && x->kind == Value::Kind::String) k.kind = x->text == "shadow" ? 2 : x->text == "normal" ? 1 : 0;
      s.marks.push_back(std::move(k));
      if (s.marks.size() >= 600) break;
    }
  }
  if (const Value* c = Field(tb, "count"); c != nullptr && c->kind == Value::Kind::Int) s.count = static_cast<int>(std::max<int64_t>(0, std::min<int64_t>(c->integer, 99)));
  if (const Value* t = Field(tb, "of"); t != nullptr && t->kind == Value::Kind::Int) s.total = static_cast<int>(std::max<int64_t>(0, std::min<int64_t>(t->integer, 99)));
  if (const Value* st = Field(tb, "straight"); st != nullptr && st->kind == Value::Kind::Bool && st->boolean) menuPcBoxStartAtPokemon = 1;
  if (const Value* d = Field(tb, "details"); d != nullptr && d->kind == Value::Kind::Bool) s.details = d->boolean;
  std::lock_guard<std::mutex> lock(sPickLock);
  if (!sPick.on) std::fprintf(stderr, "[script %s] pc_pick: on (%s, %zu marks)\n", mod.c_str(), s.fn.c_str(), s.marks.size());
  sPick = std::move(s);
  menuPcBoxChoose = PickChoose;
  menuPcBoxSlotDraw = PickSlotDraw;
  return Value::Bool(true);
}

void DrawPcPick() {
  PickState s;
  std::map<int, PickSeen> seen;
  uint32_t tick;
  {
    std::lock_guard<std::mutex> lock(sPickLock);
    tick = sPickTick++;
    if (!sPick.on) return;
    s = sPick;
    seen = sPickSeen;
  }
  if (ImGui::GetCurrentContext() == nullptr) return;
  ImDrawList* dl = port_imgui::Foreground();
  const float sc = xd::ui::Scale();
  bool any = false;
  int cbox = 0, cplace = 0, cstate = 0, cholding = 0, cquick = 0;
  void* cunder = nullptr;
  const bool partyList = menuPcBoxPeekCursor(&cbox, &cplace, &cstate, &cholding, &cquick, &cunder) != 0 && cplace >= 4 && cplace < 10;
  for (const PickMark& m : s.marks) {
    auto it = seen.find(PickKey(m.box, m.place));
    if (it == seen.end() || tick - it->second.tick > 3) continue;
    any = true;
    const float x = static_cast<float>(it->second.x), y = static_cast<float>(it->second.y);
    if (partyList && m.box > 0 && x > 262.f && x < 490.f) continue;
    if (m.box > 0) dl->PushClipRect(xd::ui::At(226.f, 70.f), xd::ui::At(622.f, 412.f), true);
    if (m.kind != 0) {
      const ImU32 col = m.kind == 2 ? IM_COL32(0xB0, 0x6C, 0xFF, 255) : IM_COL32(0x98, 0xEC, 0x98, 255);
      const ImU32 fill = m.kind == 2 ? IM_COL32(0xB0, 0x6C, 0xFF, 70) : IM_COL32(0x98, 0xEC, 0x98, 70);
      const float hw = m.box == 0 ? 37.f : 17.f;
      dl->AddRectFilled(xd::ui::At(x - hw, y - hw), xd::ui::At(x + hw, y + hw), fill, 5.f * sc);
      dl->AddRect(xd::ui::At(x - hw, y - hw), xd::ui::At(x + hw, y + hw), col, 5.f * sc, 0, 3.5f * sc);
      if (!m.text.empty()) {
        const ImVec2 c = xd::ui::At(x - hw + 5.f, y - hw + 5.f);
        dl->AddCircleFilled(c, 9.5f * sc, IM_COL32(0, 0, 0, 220), 24);
        dl->AddCircleFilled(c, 8.f * sc, col, 24);
        const float w = xd::ui::Width(m.text, 0.75f, 1);
        const uint8_t dark[4] = {0x10, 0x30, 0x10, 0xFF};
        xd::ui::Text(dl, x - hw + 5.f - w / 2.f, y - hw + 5.f - 8.f, m.text, dark, 0.75f, 0.f, 1);
      }
    } else if (!m.text.empty()) {
      const float w = xd::ui::Width(m.text, 0.6f);
      dl->AddRectFilled(xd::ui::At(x + 17.f - w - 4.f, y + 4.f), xd::ui::At(x + 17.f, y + 18.f), IM_COL32(0, 0, 0, 190), 3.f * sc);
      xd::ui::Text(dl, x + 17.f - w - 2.f, y + 3.f, m.text, xd::ui::kGood, 0.6f);
    }
    if (m.box > 0) dl->PopClipRect();
  }
  if (s.details && cunder != nullptr && !partyList && cholding == 0) {
    const xd::save::Pokemon rec = xd::save::ParsePokemon(static_cast<const uint8_t*>(cunder), xd::save::ByteOrder::PC);
    if (rec.species != 0) {
      const float bx0 = 20.f, bx1 = 201.f, by0 = 350.f, by1 = 405.f;
      dl->AddRectFilled(xd::ui::At(bx0, by0), xd::ui::At(bx1, by1), IM_COL32(0, 0, 0, 255), 4.f * sc);
      const std::string item = rec.heldItem != 0 ? ItemName(rec.heldItem) : std::string(Tr("No item"));
      xd::ui::Text(dl, bx0 + 4.f, by0 + 1.f, std::string("@ ") + item, xd::ui::kGold, 0.62f, bx1 - bx0 - 8.f);
      int k = 0;
      for (const auto& mv : rec.moves) {
        if (mv.id == 0) continue;
        WazaData* w = wazaDataBiosGetPtr(mv.id);
        const std::string name = w != nullptr ? Utf8Of(GSmsgGetGSchar(static_cast<uint32_t>(wazaDataBiosGetName(w)))) : std::string("?");
        xd::ui::Text(dl, bx0 + 4.f + (k % 2) * 90.f, by0 + 14.f + (k / 2) * 13.f, name, xd::ui::kText, 0.55f, 86.f);
        k++;
      }
    }
  }
  bool shown = any;
  for (const auto& e : seen) shown = shown || tick - e.second.tick <= 3;
  if (!shown || (s.header.empty() && s.note.empty())) return;
  const float x0 = 8.f, x1 = 632.f, y0 = 2.f, y1 = 31.f;
  const ImVec2 p0 = xd::ui::At(x0, y0), p1 = xd::ui::At(x1, y1);
  dl->AddRectFilled(p0, p1, IM_COL32(115, 33, 57, 255), 9.f * sc);
  dl->AddRectFilled(xd::ui::At(x0 + 3.f, y0 + 3.f), xd::ui::At(x1 - 3.f, y1 - 3.f), IM_COL32(0, 0, 0, 255), 7.f * sc);
  dl->AddRect(p0, p1, IM_COL32(198, 57, 99, 255), 9.f * sc, 0, 1.5f * sc);
  float right = x1 - 14.f;
  const std::string bText = Tr("DONE"), aText = Tr("CHOOSE");
  right -= xd::ui::Width(bText, 0.85f, 1) + 30.f;
  xd::ui::Prompt(dl, right, y0 + 14.5f, {"B"}, bText);
  right -= xd::ui::Width(aText, 0.85f, 1) + 40.f;
  xd::ui::Prompt(dl, right, y0 + 14.5f, {"A"}, aText);
  float titleRight = right - 10.f;
  if (s.count >= 0 && s.total > 0) {
    char cnt[64];
    std::snprintf(cnt, sizeof cnt, Tr("%d of %d chosen"), s.count, s.total);
    const float w = xd::ui::Width(cnt, 0.8f, 1) + 18.f;
    const bool full = s.count >= s.total;
    const float cx1 = right - 10.f, cx0 = cx1 - w;
    dl->AddRectFilled(xd::ui::At(cx0, y0 + 5.f), xd::ui::At(cx1, y1 - 5.f), full ? IM_COL32(0x98, 0xEC, 0x98, 255) : IM_COL32(0x40, 0x14, 0x24, 255), 9.f * sc);
    const uint8_t dark[4] = {0x10, 0x30, 0x10, 0xFF};
    xd::ui::Text(dl, cx0 + 9.f, y0 + 6.f, cnt, full ? dark : xd::ui::kGold, 0.8f, 0.f, 1);
    titleRight = cx0 - 10.f;
  }
  if (!s.header.empty()) xd::ui::Text(dl, x0 + 14.f, y0 + 6.f, s.header, xd::ui::kText, 0.8f, titleRight - x0 - 14.f, 1);
  if (!s.note.empty()) {
    const float nx0 = 252.f, nx1 = 632.f, ny0 = 33.f, ny1 = 46.f;
    dl->AddRectFilled(xd::ui::At(nx0, ny0), xd::ui::At(nx1, ny1), IM_COL32(0, 0, 0, 200), 6.f * sc);
    xd::ui::Text(dl, nx0 + 8.f, ny0 - 0.5f, s.note, xd::ui::kGold, 0.6f, nx1 - nx0 - 16.f);
  }
}

}

void PcPickNative(bool on, const std::function<int(int, int)>& choose, const std::string& header, const std::string& note, int count, int total,
                  const std::vector<PcPickMarkNative>& marks) {
  if (!on) {
    PickOff();
    return;
  }
  PickState s;
  s.on = true;
  s.mod = "";
  s.fn = "native";
  s.header = header, s.note = note, s.count = count, s.total = total;
  for (const PcPickMarkNative& m : marks) {
    PickMark k;
    k.box = m.box, k.place = m.place, k.kind = 1, k.text = m.text;
    s.marks.push_back(std::move(k));
  }
  std::lock_guard<std::mutex> lock(sPickLock);
  sPick = std::move(s);
  sNativeChoose = choose;
  menuPcBoxChoose = PickChoose;
  menuPcBoxSlotDraw = PickSlotDraw;
}

engine::mods::ModValues& Values() { return sValues; }
void SetVersions(const std::map<std::string, std::string>& versionOf) { sVersions = versionOf; }
void LoadValues(const std::vector<engine::mods::ModValueSet>& sets, const char* why) {
  size_t dropped = 0;
  sValues.Load(sets, &dropped);
  sSaved.clear();
  size_t n = 0;
  for (const engine::mods::ModValueSet& s : sets) sSaved[s.mod] = s.version, n += s.values.size();
  std::fprintf(stderr, "[script] saved numbers read (%s): %zu number(s) of %zu mod(s)%s\n", why, n, sets.size(), dropped ? " (some did not follow the rules and were dropped)" : "");
}
void ClearValues(const char* why) {
  const bool had = !sValues.Empty();
  sValues.Load({}, nullptr);
  sSaved.clear();
  if (had) std::fprintf(stderr, "[script] saved numbers cleared (%s)\n", why);
}
std::vector<engine::mods::ModValueSet> ExportValues() { return sValues.Export(sVersions); }
bool ValuesChanged(const std::vector<engine::mods::ModValueSet>& kept) { return ExportValues() != kept; }

void Reset() {
  PickOff();
  sPending.clear();
  sEntries.clear();
  sValues.ClearCurrencies();
  sArm = BattleArm();
  if (sApplied) BattleEnded();
  PutTablesBack();
  std::lock_guard<std::mutex> lock(sUiLock);
  sActive.reset();
}

Value BattleRulesTable(const std::string& mod, const std::vector<Value>& args, std::string& error) { return ApiBattleRules(mod, args, error); }

void RegisterApis(engine::script::Host& host) {
  host.SetApi("pc_pick", ApiPcPick);
  host.SetApi("value_get", ApiValueGet);
  host.SetApi("value_set", ApiValueSet);
  host.SetApi("value_add", ApiValueAdd);
  host.SetApi("saved_version", ApiSavedVersion);
  host.SetApi("define_currency", ApiDefineCurrency);
  host.SetApi("currency_get", ApiCurrencyGet);
  host.SetApi("currency_add", ApiCurrencyAdd);
  host.SetApi("currency_spend", ApiCurrencySpend);
  host.SetApi("message_number", ApiMessageNumber);
  host.SetApi("message_text", ApiMessageText);
  host.SetApi("message_species", ApiMessageSpecies);
  host.SetApi("message_item", ApiMessageItem);
  host.SetApi("message_move", ApiMessageMove);
  host.SetApi("fill", ApiFill);
  host.SetApi("mod_page", ApiModPage);
  host.SetApi("mod_pick", ApiModPick);
  host.SetApi("mod_shop", ApiModShop);
  host.SetApi("add_menu_entry", ApiAddMenuEntry);
  host.SetApi("save_game", ApiSaveGame);
  host.SetApi("battle_tables", ApiBattleTables);
}

void SetStoryCaller(StoryCaller caller) { sCaller = caller; }
void SetIntCaller(IntCaller caller) { sIntCaller = caller; }
void SetInStoryCall(bool on) { sInStory = on, sStoryThread = std::this_thread::get_id(); }
void SetArming(bool on) { sArming = on; }

void AppendTalkTexts(std::vector<std::pair<uint32_t, std::string>>& out) { AppendTalkTextsImpl(out); }
bool InStoryThread() { return InStory(); }

void RunPending() {
  struct Done { ~Done() { sInStory = false; } } done;
  for (int guard = 0; guard < 32; guard++) {
    Page p;
    if (!TakePending(p)) return;
    ShowBlocking(p);
  }
  sPending.clear();
  std::fprintf(stderr, "[script] pages: more than 32 in a row from one call: the rest is dropped\n");
}

void DrawPage() {
  DrawPcPick();
  std::unique_ptr<Runner> copy;
  {
    std::lock_guard<std::mutex> lock(sUiLock);
    if (!sActive) return;
    copy = std::make_unique<Runner>(*sActive);
  }
  DrawRunner(*copy);
}
bool PageUp() {
  std::lock_guard<std::mutex> lock(sUiLock);
  return sActive != nullptr;
}

bool HasMenuEntries() { return !sEntries.empty(); }
size_t MenuEntryCount() { return sEntries.size(); }
const char* MenuEntryLabel(size_t i) { return i < sEntries.size() ? sEntries[i].label.c_str() : ""; }
const char* MenuEntryMod(size_t i) { return i < sEntries.size() ? sEntries[i].mod.c_str() : ""; }
void MenuEntryRun(size_t i) {
  if (i >= sEntries.size()) return;
  const MenuEntry e = sEntries[i];
  std::fprintf(stderr, "[script %s] menu entry \"%s\" chosen: running %s\n", e.mod.c_str(), e.id.c_str(), e.run.c_str());
  sInStory = false;
  sPending.clear();
  if (sCaller == nullptr || !sCaller(e.mod, e.run, {})) std::fprintf(stderr, "[script %s] menu entry \"%s\": the story function \"%s\" is not there (or it failed)\n", e.mod.c_str(), e.id.c_str(), e.run.c_str());
  HubNext();
}
bool EntryPageUp() { return sHub.runner != nullptr; }
void EntryPageReset() { sHub.runner.reset(), sPending.clear(); }
void EntryPageFrame(const PortMenuInput* in) {
  if (!sHub.runner) return;
  Step(*sHub.runner, in->pressed, in->repeat);
  DrawRunner(*sHub.runner);
  if (sHub.runner->done) {
    const Runner finished = *sHub.runner;
    sHub.runner.reset();
    Deliver(finished);
    HubNext();
  }
}

void BattleStarted() {
  if (sApplied) BattleEnded();
  if (!sArm.armed) return;
  const BattleArm arm = sArm;
  sArm = BattleArm();
  for (const MoveChange& m : arm.moves) {
    WazaData* w = wazaDataBiosGetPtr(m.id);
    if (w == nullptr) continue;
    sMoveBackup.push_back({m.id, w->iryoku, w->avg, w->zokuseiDataId, w->pri});
    if (m.power >= 0) w->iryoku = static_cast<int16_t>(m.power);
    if (m.accuracy >= 0) w->avg = static_cast<uint8_t>(m.accuracy);
    if (m.type >= 0) w->zokuseiDataId = static_cast<uint8_t>(m.type);
    if (m.priority != -999) w->pri = static_cast<uint8_t>(static_cast<int8_t>(m.priority));
  }
  for (const SpeciesChange& s : arm.species) {
    PokemonData* p = pokemonDataBiosGetPtr(s.id);
    if (p == nullptr) continue;
    sSpeciesBackup.push_back({s.id, {p->zokuseiDataId[0], p->zokuseiDataId[1]}, {p->tokuseiDataId[0], p->tokuseiDataId[1]}});
    for (int i = 0; i < 2; i++) {
      if (s.types[i] >= 0) p->zokuseiDataId[i] = static_cast<uint8_t>(s.types[i]);
      if (s.abilities[i] >= 0) p->tokuseiDataId[i] = static_cast<uint8_t>(s.abilities[i]);
    }
  }
  if (!arm.moves.empty() || !arm.species.empty()) std::fprintf(stderr, "[script %s] battle_tables in force for this battle (%zu move(s), %zu species)\n", arm.mod.c_str(), arm.moves.size(), arm.species.size());
  if (arm.hasBag || arm.hasGen4) {
    sSavedRules = ActiveRules();
    std::vector<std::string> now = sSavedRules;
    const auto drop = [&](const char* id) { now.erase(std::remove(now.begin(), now.end(), std::string(id)), now.end()); };
    if (arm.hasBag) { drop("no_battle_items"); if (!arm.bag) now.push_back("no_battle_items"); }
    if (arm.hasGen4) { drop("gen4_rules"); if (arm.gen4) now.push_back("gen4_rules"); }
    xd::challenges::SetActive(now, "a script's rules for one battle");
    std::fprintf(stderr, "[script %s] battle_rules in force for this battle\n", arm.mod.c_str());
  }
  sApplied = true;
  sAppliedRules = arm.hasBag || arm.hasGen4;
}

void BattleEnded() {
  if (!sApplied) return;
  sApplied = false;
  PutTablesBack();
  if (sAppliedRules) {
    xd::challenges::SetActive(sSavedRules, "the script's rules for one battle are over: the player's own rules again");
    std::fprintf(stderr, "[script] battle_rules over: the player's own rules are back\n");
  }
  sAppliedRules = false;
}

}

extern "C" void PortXD_ScriptRunPending(void) {
  xd::scriptext::RunPending();
}
