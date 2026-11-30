#include "xd_forms.h"
#include "xd_pokedex.h"

#include <cstdint>
#include <cstdio>
#include <vector>

#include <dolphin/types.h>
#include <game/menuTables.h>
#include <game/pxdvs/GSAPI/GSflag/flagData.h>
#include <game/pxdvs/app/pokemon/pokemonDB.hpp>
#include <game/relglobal.h>

extern "C" {
bool GSflagTest(u32 id);
void GSflagOn(u32 id);
u32 GSflagGet(u32 id);
int32_t scriptPokemonTeachWazaIndex(int32_t waza);
s32 PortXD_TeachWazaIndex(s32 waza);
extern int (*PortXD_TeachWazaExtra)(u16 species, u16 tutor);
}

namespace {
constexpr u32 kNoFlag = 0xFFFFFFFFu;

bool sApplied = false;
xd::forms::Form sFormCopy;
const xd::forms::Form* sForm = nullptr;
bool sInLevelList = false;
std::vector<WAZAOSHIE_DATA> sTable;
void* sGameTable = nullptr;
s32* sGameNumber = nullptr;
s32 sNumber = 0;
int sTutorRow = -1;
int (*sPrevExtra)(u16, u16) = nullptr;

int TeachExtra(u16 species, u16 tutor) {
  if (sApplied && sForm != nullptr && static_cast<int>(tutor) == sTutorRow) return xd::forms::BaseOf(species) == sForm->base ? 1 : 0;
  return sPrevExtra != nullptr ? sPrevExtra(species, tutor) : 0;
}

PokemonData* BaseRow() {
  if (sForm == nullptr || pokemon_data == nullptr || pokemon_data_number == nullptr || sForm->base >= *pokemon_data_number) return nullptr;
  return &pokemon_data[sForm->base];
}

void PutIntoLevelList(bool on) {
  PokemonData* d = BaseRow();
  if (d == nullptr) return;
  const u16 move = static_cast<u16>(sForm->move);
  const u8 level = static_cast<u8>(sForm->moveLevel);
  int n = 0;
  while (n < 20 && d->waza[n].level != 0) n++;
  int at = -1;
  for (int i = 0; i < n; i++) if (d->waza[i].dataId == move) at = i;
  if (on) {
    if (at >= 0 || level == 0) return;
    if (n >= 20) {
      std::fprintf(stderr, "[forms] %s: the base's level-up list is full (20 moves): move %u not added by level\n", sForm->key.c_str(), move);
      return;
    }
    int i = 0;
    while (i < n && d->waza[i].level <= level) i++;
    for (int k = n; k > i; k--) d->waza[k] = d->waza[k - 1];
    d->waza[i].level = level;
    d->waza[i].dataId = move;
    sInLevelList = true;
    xd::pokedex::Invalidate();
    std::fprintf(stderr, "[forms] %s: species row %u learns move %u at level %u (level-up list entry %d of %d)\n", sForm->key.c_str(), sForm->base, move, level, i + 1, n + 1);
  } else {
    if (!sInLevelList || at < 0 || d->waza[at].level != level) return;
    for (int k = at; k + 1 < 20; k++) d->waza[k] = d->waza[k + 1];
    d->waza[19].level = 0;
    d->waza[19].dataId = 0;
    sInLevelList = false;
    xd::pokedex::Invalidate();
    std::fprintf(stderr, "[forms] %s: move %u taken out of species row %u's level-up list again (the Mega rule is off)\n", sForm->key.c_str(), move, sForm->base);
  }
}

void PointTutor(bool on) {
  if (on) {
    if (wazaoshie_data == nullptr || wazaoshie_data_number == nullptr) return;
    if (!sTable.empty() && wazaoshie_data == sTable.data()) return;
    sGameTable = wazaoshie_data;
    sGameNumber = wazaoshie_data_number;
    const auto* rows = static_cast<const WAZAOSHIE_DATA*>(sGameTable);
    const s32 n = *sGameNumber;
    sTable.assign(rows, rows + n);
    const auto* etc = static_cast<const FlagEtc*>(flag_etc);
    u32 mission = 0, best = 0;
    for (s32 i = 0; i < n; i++) {
      const u32 m = rows[i].mission;
      const u32 v = etc != nullptr && flag_etc_number != nullptr && m < *flag_etc_number ? etc[m].flagValue : 0;
      if (i == 0 || v >= best) { best = v; mission = m; }
    }
    WAZAOSHIE_DATA added{};
    added.id = static_cast<u16>(sForm->move);
    added.mission = mission;
    added.flag = kNoFlag;
    sTable.push_back(added);
    sTutorRow = static_cast<int>(n);
    sNumber = n + 1;
    wazaoshie_data = sTable.data();
    wazaoshie_data_number = &sNumber;
    if (PortXD_TeachWazaExtra != TeachExtra) { sPrevExtra = PortXD_TeachWazaExtra; PortXD_TeachWazaExtra = TeachExtra; }
    xd::pokedex::Invalidate();
    std::fprintf(stderr, "[forms] %s: the move tutor teaches move %u as row %d (offered from story value %u, with the tutor's last moves; no taught flag)\n",
                 sForm->key.c_str(), added.id, sTutorRow, best);
  } else {
    if (!sTable.empty() && wazaoshie_data == sTable.data()) {
      wazaoshie_data = sGameTable;
      wazaoshie_data_number = sGameNumber;
      std::fprintf(stderr, "[forms] %s: the move tutor's own 12 rows again (the Mega rule is off)\n", sForm != nullptr ? sForm->key.c_str() : "?");
    }
    if (PortXD_TeachWazaExtra == TeachExtra) PortXD_TeachWazaExtra = sPrevExtra;
    sTutorRow = -1;
  }
}

bool IsAddedRowFlag(u32 id) { return id == kNoFlag && sApplied; }
}

namespace xd::forms {
void MoveFrame() {
  if (!Loaded() && !sApplied) return;
  const Form* f = nullptr;
  if (Loaded() && MegaRule()) {
    for (const Form& x : All()) if (x.kind == Kind::Mega && x.move != 0) { f = &x; break; }
  }
  if (f != nullptr && (!sApplied || f->row != sForm->row || f->base != sForm->base || f->move != sForm->move || f->moveLevel != sForm->moveLevel)) {
    if (sApplied) { PutIntoLevelList(false); PointTutor(false); }
    sFormCopy = *f;
    sForm = &sFormCopy;
    sApplied = true;
  } else if (f == nullptr && sApplied) {
    PutIntoLevelList(false);
    PointTutor(false);
    sApplied = false;
    sForm = nullptr;
    return;
  }
  if (!sApplied) return;
  PutIntoLevelList(true);
  PointTutor(true);
}
}

extern "C" {
bool PortXD_TutorFlagTest(u32 id) { return IsAddedRowFlag(id) ? false : GSflagTest(id); }
void PortXD_TutorFlagOn(u32 id) {
  if (IsAddedRowFlag(id)) return;
  GSflagOn(id);
}
}

namespace xd::forms {
int32_t AddedTutorRow(int32_t waza) {
  if (!sApplied || wazaoshie_data == nullptr || wazaoshie_data_number == nullptr) return -1;
  const auto* rows = static_cast<const WAZAOSHIE_DATA*>(wazaoshie_data);
  for (s32 row = 12; row < *wazaoshie_data_number; row++) if (rows[row].id == waza) return row;
  return -1;
}
}

extern "C" {
int32_t menuScriptWazaBasan(uint8_t* flag);
int32_t menuPokemonOpen(uint8_t kind, uint16_t sel, void* trainer);
s32 PortXD_TutorTestScreen(void) {
  uint8_t taught = 0;
  const int32_t move = menuScriptWazaBasan(&taught);
  const int32_t mark = move > 0 ? PortXD_TeachWazaIndex(move) : -1;
  std::fprintf(stderr, "[devmenu] tutor: move %d chosen (taught %u), tutor mark %d\n", static_cast<int>(move), static_cast<unsigned>(taught), static_cast<int>(mark));
  if (mark < 0) return 0;
  const int32_t r = menuPokemonOpen(8, static_cast<uint16_t>(mark), nullptr);
  std::fprintf(stderr, "[devmenu] tutor: party screen closed (%d)\n", static_cast<int>(r));
  return 0;
}
}
