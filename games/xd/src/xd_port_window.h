#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

struct PortMenuPage;

namespace xd::portwin {

constexpr int32_t kFirstId = 0x200;

struct Data {
  uint8_t b0 = 0;
  uint8_t b1 = 0;
  uint8_t b2 = 0;
  uint8_t dispMax = 0;
  uint8_t cursorID = 0;
  uint8_t pad5 = 0;
  int16_t firstItem = 0;
  int16_t x = 0, y = 0;
  void (*cursor)(void* window) = nullptr;
  void (*button)(void* window) = nullptr;
  void (*tick)(void* window) = nullptr;
  void (*draw)(void* window) = nullptr;
};
static_assert(sizeof(Data) == 0x30, "MenuData on PC");

struct Item {
  uint8_t b0 = 0;
  uint8_t b1 = 0;
  uint8_t alpha = 0xFF;
  uint8_t pad3 = 0;
  int16_t sprite = 0;
  int16_t x = 0, y = 0, w = 0, h = 0;
  int16_t cursorSprite = 0;
  uintptr_t msg = 0;
  void (*hook)(void* window, void* sprite) = nullptr;
  int16_t next = -1;
  int16_t pad1A = 0;
};
static_assert(sizeof(Item) == 0x28, "MENU_ITEM on PC");

void Register(int32_t id, const Data& data, const std::vector<Item>& items);
bool IsPortMenu(int32_t id);
Data* DataOf(int32_t id);
Item* ItemOf(int32_t id, int index);

const Data* GameData(int32_t menuId);
const Item* GameItem(int32_t menuId, int index);

bool Available();
bool InSandbox();

struct Page {
  const char* name = "port window";
  std::function<void()> open;
  std::function<bool(uint16_t held, uint16_t pressed)> tick;
  std::function<void()> close;
  std::function<void()> after;
  std::vector<int32_t> hidden;
};
bool OpenPage(const Page& page);
bool OpenPageAfter(const Page& page);
const ::PortMenuPage* ScriptPage(const Page& page);
const ::PortMenuPage* SubPage(const Page& page);

uint32_t SetText(int slot, const std::string& utf8, int font = 0);
int TextWidth(uint32_t id);
void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& out);

int16_t Sprite(int type, uint32_t tex, int u, int v, int w, int h);
void* SpriteRecord(uint32_t id);

bool LoadDiscTexture(uint32_t resId);

void PlayGameSound(uint32_t snd);

}
