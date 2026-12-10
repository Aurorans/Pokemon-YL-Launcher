#include "xd_rental_box.h"
#include "xd_pc_boxes.h"
#include "xd_font_extra.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
void* savedataGetStatus(int32_t, int32_t);
void pokemonInitAry(void* pokemon, uint16_t count);
}

namespace xd::rentalbox {
namespace {
using xd::pcboxes::kBoxBytes;
using xd::pcboxes::kGameBoxes;
using xd::pcboxes::kNameChars;
using xd::pcboxes::kPokemonBytes;
using xd::pcboxes::kSlots;
constexpr size_t kItems = 235 * 4;
constexpr size_t kRegion = kGameBoxes * kBoxBytes + kItems + 4;

struct Session {
  bool on = false;
  uint8_t* base = nullptr;
  std::vector<uint8_t> backup;
  std::vector<uint8_t> written;
  int lastView = 0;
  int count = 0;
  std::string name;
  std::vector<std::string> names;
  uint32_t stream = 0;
} sOn;

void Name(uint8_t* box, const std::string& text) {
  uint16_t name[kNameChars] = {};
  size_t n = 0;
  for (size_t i = 0; i < text.size() && n + 1 < kNameChars; i++) name[n++] = static_cast<uint16_t>(xd::fontx::GameChar(static_cast<unsigned char>(text[i])));
  std::memcpy(box, name, sizeof name);
}
}

bool Active() { return sOn.on; }
int Count() { return sOn.on ? sOn.count : 0; }

bool Begin(const std::vector<xd::teams::Member>& members, const std::string& name, std::string& why) {
  if (members.empty()) { why = "no members"; return false; }
  uint8_t* base = static_cast<uint8_t*>(savedataGetStatus(0, 3));
  if (base == nullptr) { why = "no save in memory"; return false; }
  if (sOn.on && base != sOn.base) { why = "the save in memory changed"; return false; }
  const int start = sOn.on && name != sOn.name ? (sOn.count + kSlots - 1) / kSlots * kSlots : (sOn.on ? sOn.count : 0);
  const int room = kGameBoxes * kSlots - start;
  if (static_cast<int>(members.size()) > room) { why = "the PC has room for " + std::to_string(room) + " more"; return false; }
  std::vector<std::vector<uint8_t>> records;
  xd::teams::MakeRecords(members, records, kPokemonBytes, &sOn.stream);
  if (records.empty()) { why = "none of the members could be made"; return false; }
  if (!sOn.on) {
    const uint32_t stream = sOn.stream;
    sOn = Session();
    sOn.stream = stream;
    sOn.base = base;
    sOn.name = name;
    sOn.backup.assign(base, base + kRegion);
    sOn.lastView = xd::pcboxes::LastView();
    for (int b = 0; b < kGameBoxes; b++) {
      uint8_t* box = base + static_cast<size_t>(b) * kBoxBytes;
      pokemonInitAry(box + kNameChars * 2, static_cast<uint16_t>(kSlots));
      Name(box, "");
    }
    int32_t zero = 0;
    std::memcpy(base + kGameBoxes * kBoxBytes + kItems, &zero, 4);
    xd::pcboxes::HideExtra(true);
    sOn.on = true;
  } else if (std::memcmp(base, sOn.written.data(), sOn.written.size()) != 0) {
    why = "the boxes changed since the rentals were put in";
    return false;
  }
  if (start > sOn.count) sOn.count = start;
  sOn.name = name;
  for (const std::vector<uint8_t>& r : records) {
    const int k = sOn.count++;
    std::memcpy(base + static_cast<size_t>(k / kSlots) * kBoxBytes + kNameChars * 2 + static_cast<size_t>(k % kSlots) * kPokemonBytes, r.data(), kPokemonBytes);
  }
  const int boxes = (sOn.count + kSlots - 1) / kSlots;
  sOn.names.resize(static_cast<size_t>(boxes), name);
  for (int b = 0; b < boxes; b++) {
    int same = 0, nth = 0;
    for (int o = 0; o < boxes; o++) {
      if (sOn.names[o] != sOn.names[b]) continue;
      same++;
      if (o <= b) nth++;
    }
    Name(base + static_cast<size_t>(b) * kBoxBytes, same == 1 ? sOn.names[b] : sOn.names[b].substr(0, 6) + " " + std::to_string(nth));
  }
  sOn.written.assign(base, base + kGameBoxes * kBoxBytes);
  std::fprintf(stderr, "[rental box] %zu rental(s) put in (%d in %d box(es) \"%s\") for this visit of the PC; the player's boxes are kept aside (%zu bytes)\n", records.size(), sOn.count, boxes,
               sOn.name.c_str(), kRegion);
  return true;
}

void End(const char* why) {
  if (!sOn.on) return;
  xd::pcboxes::HideExtra(false);
  uint8_t* base = static_cast<uint8_t*>(savedataGetStatus(0, 3));
  if (base == sOn.base && base != nullptr && std::memcmp(base, sOn.written.data(), sOn.written.size()) == 0) {
    std::memcpy(base, sOn.backup.data(), sOn.backup.size());
    xd::pcboxes::SetLastView(sOn.lastView);
    std::fprintf(stderr, "[rental box] the player's PC boxes are back, byte for byte (%s)\n", why);
  } else {
    std::fprintf(stderr, "[rental box] the boxes are not the ones the rentals were put into (a save was loaded meanwhile): nothing written back (%s)\n", why);
  }
  sOn = Session();
}

void Drop() {
  if (!sOn.on) return;
  xd::pcboxes::HideExtra(false);
  std::fprintf(stderr, "[rental box] dropped (a new start): nothing written back\n");
  sOn = Session();
}

}
