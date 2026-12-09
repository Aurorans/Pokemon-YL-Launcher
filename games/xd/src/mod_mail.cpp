#include "xd_mod_mail.h"
#include "xd_added_rows.h"

#include <sdk_port.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

extern "C" {
extern void* mailData;
extern uint32_t* mailData_number;
}

namespace xd::mail {
namespace {

constexpr uint32_t kRow = 0x14;
uint8_t* sCopy = nullptr;
uint32_t sCount = 0;
void* sFrom = nullptr;
bool sChecked = false, sAny = false;

uint32_t Be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }

bool AnyMail() {
  if (!sChecked) {
    sChecked = true;
    for (const engine::mods::AddedRow& r : xd::added::Rows()) sAny |= r.table == "mailData" && r.bytes.size() >= kRow;
  }
  return sAny;
}

}

void Frame() {
  if (!AnyMail() || mailData == nullptr || mailData_number == nullptr) return;
  if (mailData == sCopy && mailData_number == &sCount) return;
  const uint32_t disc = *mailData_number;
  if (disc >= kFirst) {
    std::fprintf(stderr, "[mail] the game's mail table has %u rows (more than %u): the mods' mails are left out\n", disc, kFirst);
    sAny = false;
    return;
  }
  uint32_t top = 0;
  for (const engine::mods::AddedRow& r : xd::added::Rows()) {
    if (r.table == "mailData" && r.bytes.size() >= kRow) top = std::max(top, r.row);
  }
  if (sCopy == nullptr || sFrom != mailData) {
    const size_t rows = size_t(top) + 2;
    sCopy = static_cast<uint8_t*>(PortMem_LowAlloc(rows * kRow, 16));
    std::memset(sCopy, 0, rows * kRow);
    std::memcpy(sCopy, mailData, size_t(disc + 1) * kRow);
    for (const engine::mods::AddedRow& r : xd::added::Rows()) {
      if (r.table != "mailData" || r.bytes.size() < kRow) continue;
      uint32_t v[5];
      for (int i = 0; i < 5; i++) v[i] = Be32(r.bytes.data() + 4 * i);
      std::memcpy(sCopy + size_t(r.row) * kRow, v, sizeof v);
      std::fprintf(stderr, "[mail] mod %s: mail \"%s\" = number %u\n", r.mod.c_str(), r.key.c_str(), r.row);
    }
    std::fprintf(stderr, "[mail] the game's %u mails + the mods' (up to number %u)\n", disc, top);
  }
  sFrom = mailData;
  sCount = top;
  mailData = sCopy;
  mailData_number = &sCount;
}

int32_t NumberOf(const std::string& mod, const std::string& name) {
  for (const engine::mods::AddedRow& r : xd::added::Rows()) {
    if (r.table == "mailData" && r.mod == mod && r.key == name) return static_cast<int32_t>(r.row);
  }
  return -1;
}

}
