#include "xd_long_texts.h"

#include "data/xd_data_mods.h"

#include <sdk_port.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

extern "C" void* GSmsgOpen(void* bank);
extern "C" int GSmsgClose(uintptr_t bank);
extern "C" const char* PortXD_GetLanguageCode(void);

namespace {

std::vector<engine::mods::TextChange> sGiven;
bool sPrepared = false;
struct Item {
  uint32_t key;
  std::vector<uint8_t> bytes;
};
std::vector<Item> sItems;

struct Clone {
  uint8_t* mem = nullptr;
  size_t cap = 0;
  uint64_t fingerprint = 0;
  bool open = false;
  uint64_t used = 0;
};
std::map<const uint8_t*, Clone> sClones;
std::vector<std::pair<uint8_t*, size_t>> sFree;
uint64_t sTick = 0;

uint32_t be32(const uint8_t* p) { return static_cast<uint32_t>(p[0]) << 24 | static_cast<uint32_t>(p[1]) << 16 | static_cast<uint32_t>(p[2]) << 8 | p[3]; }
uint16_t be16(const uint8_t* p) { return static_cast<uint16_t>(p[0] << 8 | p[1]); }
void put32(uint8_t* p, uint32_t v) {
  p[0] = static_cast<uint8_t>(v >> 24);
  p[1] = static_cast<uint8_t>(v >> 16);
  p[2] = static_cast<uint8_t>(v >> 8);
  p[3] = static_cast<uint8_t>(v);
}

uint32_t ctrl_args(uint8_t c) {
  switch (c) {
  case 7: case 9: case 56: case 82: case 83: case 84: case 91: case 92: return 1;
  case 8: return 4;
  }
  return 0;
}
size_t text_end(const uint8_t* b, size_t at) {
  for (size_t p = at;;) {
    const uint16_t ch = be16(b + p);
    p += 2;
    if (ch == 0) return p;
    if (ch == 0xFFFF) p += 1 + ctrl_args(b[p]);
  }
}

void prepare() {
  if (sPrepared) return;
  sPrepared = true;
  const char* code = PortXD_GetLanguageCode();
  const std::string lang = code != nullptr && std::strcmp(code, "us") != 0 ? code : "";
  std::map<uint32_t, std::string> chosen;
  for (const auto& t : sGiven) {
    if (t.language == lang) chosen[t.id] = t.text;
    else if (t.language.empty() && lang.empty()) chosen.emplace(t.id, t.text);
  }
  for (const auto& [id, text] : chosen) {
    Item item{id, {}};
    if (!xd::data::EncodeMessageText(text, item.bytes)) {
      std::fprintf(stderr, "[long text] message #%u has a character or a {control code} the game's text can't hold: left as the game has it\n", id);
      continue;
    }
    sItems.push_back(std::move(item));
  }
}

uint64_t fingerprint(const uint8_t* b, size_t n) {
  uint64_t h = 1469598103934665603ull;
  for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 1099511628211ull;
  return h;
}

uint8_t* take(size_t need, size_t& cap) {
  for (size_t i = 0; i < sFree.size(); i++) {
    if (sFree[i].second >= need) {
      uint8_t* m = sFree[i].first;
      cap = sFree[i].second;
      sFree.erase(sFree.begin() + static_cast<std::ptrdiff_t>(i));
      return m;
    }
  }
  cap = (need + 0xFFF) & ~static_cast<size_t>(0xFFF);
  return static_cast<uint8_t*>(PortMem_LowAlloc(cap, 16));
}

}

namespace xd::longtext {
void Install(const std::vector<engine::mods::TextChange>& texts) {
  sGiven = texts;
  sPrepared = false;
  sItems.clear();
  if (!texts.empty()) std::fprintf(stderr, "[long text] %zu message text(s) are served by the game itself (too long for their table, or in a room's own table)\n", texts.size());
}
}

extern "C" void* PortXD_LongTextBank(void* bankPtr) {
  if (sGiven.empty() || bankPtr == nullptr) return bankPtr;
  static const bool log = std::getenv("XD_LONG_TEXT_LOG") != nullptr;
  if (log) std::fprintf(stderr, "[long text] table %p opened: id %u, %u messages\n", bankPtr, be16(static_cast<const uint8_t*>(bankPtr)), be16(static_cast<const uint8_t*>(bankPtr) + 4));
  prepare();
  if (sItems.empty()) return bankPtr;
  const auto* bank = static_cast<const uint8_t*>(bankPtr);
  if (be16(bank) != 0) return bankPtr;
  const uint32_t count = be16(bank + 4);
  if (count == 0 || count > 20000) return bankPtr;
  std::vector<std::pair<uint32_t, const Item*>> hits;
  for (const Item& item : sItems) {
    uint32_t lo = 0, hi = count;
    while (lo < hi) {
      const uint32_t mid = (lo + hi) >> 1, k = be32(bank + 0x10 + mid * 8);
      if (k == item.key) {
        hits.emplace_back(mid, &item);
        break;
      }
      if (k < item.key) lo = mid + 1;
      else hi = mid;
    }
  }
  if (hits.empty()) return bankPtr;
  const uint64_t print = fingerprint(bank, 0x10 + static_cast<size_t>(count) * 8);
  Clone& c = sClones[bank];
  if (c.mem != nullptr && c.fingerprint == print) {
    c.open = true;
    c.used = ++sTick;
    return c.mem;
  }
  size_t end = 0x10 + static_cast<size_t>(count) * 8;
  for (uint32_t i = 0; i < count; i++) end = std::max(end, text_end(bank, be32(bank + 0x10 + i * 8 + 4)));
  end = (end + 1) & ~static_cast<size_t>(1);
  size_t extra = 0;
  for (const auto& h : hits) extra += h.second->bytes.size();
  if (c.mem != nullptr) sFree.emplace_back(c.mem, c.cap);
  c = Clone{};
  c.mem = take(end + extra, c.cap);
  if (c.mem == nullptr) {
    sClones.erase(bank);
    std::fprintf(stderr, "[long text] out of memory below 4 GB: the long texts of a table are left out\n");
    return bankPtr;
  }
  std::memcpy(c.mem, bank, end);
  std::memset(c.mem + 8, 0, 8);
  size_t at = end;
  for (const auto& h : hits) {
    std::memcpy(c.mem + at, h.second->bytes.data(), h.second->bytes.size());
    put32(c.mem + 0x10 + h.first * 8 + 4, static_cast<uint32_t>(at));
    at += h.second->bytes.size();
  }
  c.fingerprint = print;
  c.open = true;
  c.used = ++sTick;
  std::fprintf(stderr, "[long text] a table with %u messages: %zu long text(s) served from its copy (+%zu bytes)\n", count, hits.size(), extra);
  size_t closed = 0;
  for (const auto& [k, v] : sClones) closed += !v.open;
  while (closed > 8) {
    auto oldest = sClones.end();
    for (auto it = sClones.begin(); it != sClones.end(); ++it) {
      if (!it->second.open && (oldest == sClones.end() || it->second.used < oldest->second.used)) oldest = it;
    }
    if (oldest == sClones.end()) break;
    sFree.emplace_back(oldest->second.mem, oldest->second.cap);
    sClones.erase(oldest);
    closed--;
  }
  return c.mem;
}

extern "C" void PortXD_RoomMsgOpen(void* bank) { GSmsgOpen(PortXD_LongTextBank(bank)); }

extern "C" void PortXD_MsgClose(uintptr_t bank) {
  const auto it = sClones.find(reinterpret_cast<const uint8_t*>(bank));
  if (it != sClones.end() && it->second.open) {
    it->second.open = false;
    GSmsgClose(reinterpret_cast<uintptr_t>(it->second.mem));
    return;
  }
  GSmsgClose(bank);
}
