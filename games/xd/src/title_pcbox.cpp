#include "xd_title_job.h"
#include "xd_test_run.h"
#include "script_ext.h"
#include "i18n.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

struct Pokemon;
extern "C" {
extern int (*menuPcBoxChoose)(int box, int place, Pokemon* under);
extern int menuPcBoxStartAtPokemon;
void* savedataGetStatus(void* save, int32_t kind);
uint8_t GSfloorPush(uint32_t id);
void floorWaitForChange(void);
}

namespace xd::titlepc {
using engine::i18n::Tr;

namespace {
constexpr size_t kSave = 0x27FD0;
std::vector<Pick> sPicks;
int sWant = 3;
std::string sHeader, sNote;
std::function<std::string(const Pick&)> sWhy;
bool PickPlace(int box, int place, Pick& out) {
  if (place >= 10 && place < 40) { out.box = box + 1, out.place = place - 9; return true; }
  if (place >= 4 && place < 10) { out.box = 0, out.place = place - 3; return true; }
  return false;
}
void Show(int (*choose)(int, int)) {
  std::vector<xd::scriptext::PcPickMarkNative> marks;
  for (size_t i = 0; i < sPicks.size(); i++) marks.push_back({sPicks[i].box, sPicks[i].place, std::to_string(i + 1)});
  xd::scriptext::PcPickNative(true, choose, sHeader, sNote, static_cast<int>(sPicks.size()), sWant, marks);
}
int ChooseLb(int lb, int lp) {
  const Pick p{lb, lp};
  sNote.clear();
  for (size_t i = 0; i < sPicks.size(); i++) {
    if (sPicks[i].box == p.box && sPicks[i].place == p.place) {
      sPicks.erase(sPicks.begin() + static_cast<long>(i));
      std::fprintf(stderr, "[title pc box] box %d place %d: not chosen any more (%zu chosen)\n", p.box, p.place, sPicks.size());
      Show(ChooseLb);
      return 1;
    }
  }
  if (sWhy) {
    const std::string why = sWhy(p);
    if (!why.empty()) {
      std::fprintf(stderr, "[title pc box] box %d place %d refused: %s\n", p.box, p.place, why.c_str());
      sNote = why;
      Show(ChooseLb);
      return 0;
    }
  }
  if (static_cast<int>(sPicks.size()) >= sWant) {
    std::fprintf(stderr, "[title pc box] box %d place %d: %d chosen already\n", p.box, p.place, sWant);
    char buf[160];
    std::snprintf(buf, sizeof buf, Tr("%d are chosen already. A on one takes it back."), sWant);
    sNote = buf;
    Show(ChooseLb);
    return 0;
  }
  sPicks.push_back(p);
  std::fprintf(stderr, "[title pc box] box %d place %d chosen (%zu of %d)\n", p.box, p.place, sPicks.size(), sWant);
  Show(ChooseLb);
  return 1;
}
}

void Open(int want, const char* header, std::function<std::string(const Pick&)> why, std::function<void(const std::vector<Pick>&)> done, std::vector<Pick> initial) {
  xd::titlejob::Ask("pc box at the title", [want, header, why, done, initial] {
    sWant = want > 0 ? want : 3;
    sPicks = initial;
    sNote.clear();
    sHeader = header != nullptr ? header : "";
    sWhy = why;
    std::vector<uint8_t> backup(kSave);
    std::memcpy(backup.data(), savedataGetStatus(nullptr, 0), kSave);
    Show(ChooseLb);
    menuPcBoxStartAtPokemon = 1;
    std::fprintf(stderr, "[title pc box] the PC's floor 0x391 pushed from the title (pick %d)\n", sWant);
    GSfloorPush(0x391);
    floorWaitForChange();
    menuPcBoxStartAtPokemon = 0;
    xd::scriptext::PcPickNative(false, nullptr, "", "", 0, 0, {});
    sWhy = nullptr;
    const bool same = std::memcmp(backup.data(), savedataGetStatus(nullptr, 0), kSave) == 0;
    std::memcpy(savedataGetStatus(nullptr, 0), backup.data(), kSave);
    std::fprintf(stderr, "[title pc box] closed: %zu chosen; save memory %s, put back\n", sPicks.size(), same ? "unchanged" : "CHANGED by the screen");
    if (done) done(sPicks);
  });
}

void TestDue() {
  static bool asked = false;
  if (asked || !xd::TestRun()) return;
  const char* e = std::getenv("XD_TITLE_PCBOX");
  if (e == nullptr || e[0] == 0 || e[0] == '0') return;
  asked = true;
  Open(std::atoi(e), "TEST: CHOOSE", nullptr, [](const std::vector<Pick>& picks) {
    std::string list;
    for (const Pick& p : picks) list += (list.empty() ? "" : ", ") + std::string(p.box == 0 ? "party " : "box ") + std::to_string(p.box) + "/" + std::to_string(p.place);
    std::fprintf(stderr, "[title pc box] test: chosen %s\n", list.empty() ? "nothing" : list.c_str());
  });
}

}
