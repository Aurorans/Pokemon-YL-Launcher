#include "xd_mod_mode.h"
#include "xd_forms.h"
#include "xd_playthrough.h"
#include "i18n.h"
#include "xd_added_rows.h"
#include "xd_room_lib.h"
#include "xd_battles_won.h"
#include "xd_pokedex.h"
#include "discord_presence.h"
#include "stream_overlay.h"
#include "xd_challenges.h"
#include "xd_mod_mail.h"
#include "xd_shiny.h"
#include "xd_exp_share.h"
#include "xd_starter.h"
#include "xd_gen4.h"
#include "xd_gen57.h"
#include "xd_gen_rules.h"
#include "xd_held_items.h"
#include "xd_battle_models.h"
#include "xd_rulesets.h"
#include "xd_modern_types.h"

#include "xd_playthrough_files.h"
#include "xd_speedrun.h"
#include "xd_auto_save.h"
#include "script_ext.h"
#include "xd_randomizer.h"
#include "xd_save_picker.h"
#include "xd_save_ext.h"
#include "xd_memo_overflow.h"
#include "xd_extra_shadows.h"
#include "xd_rental_box.h"
#include "xd_pc_boxes.h"
#include "script_store.h"
#include "xd_user_folder.h"
#include "xd_test_run.h"
#include "xd_xg.h"
#include "xd_xg_restore.h"
#include "tables_file.h"

#include <mods.h>
#include <mod_layout.h>
#include <playthrough.h>
#include <settings.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <port_win_compat.h>
#include <filesystem>
static const wchar_t* _wgetenv(const wchar_t* name) {
  static std::wstring value;
  const char* v = std::getenv(std::filesystem::path(name).string().c_str());
  if (v == nullptr) return nullptr;
  value = std::filesystem::path(v).wstring();
  return value.c_str();
}
static void SetEnvironmentVariableW(const wchar_t* name, const char* value) {
  const std::string n = std::filesystem::path(name).string();
  if (value != nullptr) {
    setenv(n.c_str(), value, 1);
  } else {
    unsetenv(n.c_str());
  }
}
#endif

#include <algorithm>
#include <fstream>
#include <cstdarg>
#include <map>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#ifndef XD_PORT_VERSION
#define XD_PORT_VERSION "unknown"
#endif

extern "C" {
uint32_t PortVI_GetFlipCount(void);
void PortInput_SettingsNote(const char* list);
void PortInput_PlaythroughNote(const char* what);
const char* PortInput_ReplaySettingsAt(size_t index, uint32_t* frame);
uint32_t PortInput_ReplayRecordedFrame(void);
void PortInput_LatchHeld(void);
void OSResetSystem(int reset, uint32_t resetCode, int forceMenu);
uint32_t PortInput_ScriptNow(void);
size_t PortXD_CheatsUsedCount(void);
const char* PortXD_CheatsUsedAt(size_t i);
void PortXD_CheatsSetUsed(const char* const* lines, size_t count);
const char* PortXD_CheatsStateText(void);
void PortXD_CheatsApplyState(const char* text);
void PortXD_CheatsAllOff(void);
int PortXD_CheatsWarned(void);
void PortXD_CheatsSetWarned(int warned);
bool PortXD_CheatHidesStart(void);
}

namespace {

namespace ep = engine::playthrough;
namespace em = engine::mods;
#include <port_audio.h>

namespace es = engine::settings;
namespace xp = xd::playthrough;
namespace fs = std::filesystem;

enum class CardState { NoSave, NoFile, Setup, Unreadable };
using engine::i18n::Tr;

void MergeCheats(ep::Setup& stamped) {
  for (size_t i = 0; i < PortXD_CheatsUsedCount(); i++) {
    const std::string used = PortXD_CheatsUsedAt(i);
    if (std::find(stamped.cheatsUsed.begin(), stamped.cheatsUsed.end(), used) == stamped.cheatsUsed.end()) stamped.cheatsUsed.push_back(used);
  }
  if (!stamped.cheatsUsed.empty()) {
    stamped.cheatState.clear();
    const std::string state = PortXD_CheatsStateText();
    for (size_t at = 0; !state.empty() && at <= state.size();) {
      const size_t end = std::min(state.find(';', at), state.size());
      stamped.cheatState.push_back(state.substr(at, end - at));
      at = end + 1;
    }
  }
  if (PortXD_CheatsWarned() != 0) stamped.cheatWarned = true;
}
std::map<std::string, engine::rulesets::Looks> sLooksBaseline;
void NoteLooksBaseline(const fs::path& file, const ep::Setup& s) { if (s.rules.present) sLooksBaseline[file.generic_string()] = s.rules.looks; }
void KeepOutsideLooks(const fs::path& file, ep::Setup& stamped) {
  const std::string key = file.generic_string();
  const auto base = sLooksBaseline.find(key);
  ep::Setup onDisk;
  std::string error;
  std::error_code ec;
  if (base == sLooksBaseline.end() || !fs::exists(file, ec) || !ep::ReadFile(file, onDisk, error) || !onDisk.rules.present || !stamped.rules.present) return;
  const engine::rulesets::Looks& was = base->second;
  if (onDisk.rules.looks.sources == was.sources && onDisk.rules.looks.preset == was.preset) return;
  if (stamped.rules.looks.sources == onDisk.rules.looks.sources) return;
  std::fprintf(stderr, "[playthrough] the looks in %ls were changed from outside: kept\n", file.wstring().c_str());
  stamped.rules.looks.sources = onDisk.rules.looks.sources;
  stamped.rules.looks.preset = onDisk.rules.looks.preset;
  if (stamped.rules.looks.overrides == was.overrides) stamped.rules.looks.overrides = onDisk.rules.looks.overrides;
}
std::vector<em::ModFolder> sFound;
bool WriteSetup(const fs::path& file, const ep::Setup& setup) {
  ep::Setup stamped = setup;
  {
    std::string modeMod;
    if (const char* v = std::getenv("XD_MOD_MODE")) { modeMod = v; modeMod = modeMod.substr(0, modeMod.find('/')); }
    xp::LeaveOutModeOnlyMods(stamped, sFound, modeMod);
  }
  KeepOutsideLooks(file, stamped);
  MergeCheats(stamped);
  xd::rulesets::Stamp(stamped);
  if (xd::pcboxes::Count() > stamped.pcBoxes && xd::pcboxes::Count() > xd::pcboxes::kGameBoxes) stamped.pcBoxes = xd::pcboxes::Count();
  if (xd::xg::On() && stamped.edition.empty()) stamped.edition = "xg";
  const bool ok = ep::WriteFile(file, stamped);
  if (ok && sLooksBaseline.find(file.generic_string()) == sLooksBaseline.end()) NoteLooksBaseline(file, stamped);
  return ok;
}
void AdoptCheats(const ep::Setup* setup) {
  if (setup == nullptr) {
    PortXD_CheatsSetUsed(nullptr, 0);
    PortXD_CheatsAllOff();
    PortXD_CheatsSetWarned(0);
    return;
  }
  std::vector<const char*> lines;
  for (const std::string& u : setup->cheatsUsed) lines.push_back(u.c_str());
  PortXD_CheatsSetUsed(lines.data(), lines.size());
  PortXD_CheatsSetWarned(setup->cheatWarned ? 1 : 0);
  if (!setup->cheatsUsed.empty()) {
    std::string state;
    for (const std::string& c : setup->cheatState) state += (state.empty() ? "" : ";") + c;
    PortXD_CheatsApplyState(state.c_str());
  }
}

std::string Fmt(const char* format, ...) {
  char buf[2048];
  va_list args;
  va_start(args, format);
  std::vsnprintf(buf, sizeof buf, format, args);
  va_end(args);
  return buf;
}
const char* EngineNameTr(engine::playthrough::Engine e) {
  return e == engine::playthrough::Engine::Enhanced ? Tr("Enhanced") : Tr("Faithful");
}
const char* const kCardStateText[] = {"no save", "a save without a setup file", "a save with its setup",
                                      "a save whose setup file can't be read"};

xp::SaveId sCardId;
bool sTablesDue = true;
CardState sCardState = CardState::NoSave;
ep::Setup sCardSetup;
bool sRestarted = false;
ep::Setup sRestartSetup;
fs::path sRestartFile;

std::vector<std::string> sLibraryOn;
std::vector<std::pair<std::string, em::AppliesVerdict>> sVerdicts;
std::vector<ep::ModUse> sLoaded;
std::string sLoadedRandomizer;
std::string sLoadedMoreShadows;
std::string sBootKey;
bool sRestartNow = false;

enum class Chosen { None, NewGame, Continue };
Chosen sChosen = Chosen::None;
uint32_t sChosenFrame = 0;
ep::Setup sCurrent;
bool sCurrentUnknown = false;

bool sPending = false;
ep::Setup sPendingSetup;
std::string sKeyAtNewGame;

std::vector<std::string> sContinueProblems, sContinueNotes;
std::vector<std::string> sChoiceNotes;
bool sContinueAccepted = false;
bool sHeldItemsSaveWritable = true;

std::vector<ep::AddedRowRef> CurrentAddedRows() {
  std::vector<ep::AddedRowRef> now;
  for (const em::AddedRow& r : xd::added::Rows()) if (!r.unbound) now.push_back({r.mod, r.table, r.key, r.id, r.label});
  return now;
}
std::vector<std::pair<std::string, std::string>> CurrentRoomRecipes() { return xd::rooms::RoomHashes(); }
ep::Engine sPlayersEngine = ep::Engine::Faithful;
bool sAsk = false;
bool sEngineAnswered = false;
bool sNewGameTaken = false;
bool sNewGameHeld = false;
bool sNewGamePassOn = false;
bool sContinueNoteShown = false;
int sInjectA = 0;
uint32_t sInjectFrom = 0;
bool sScreen = false;
bool sModeSetup = false;
bool sTitleSeen = false;
bool sNewGameCreated = false;
bool sLateDone = false;

std::vector<std::pair<uint32_t, std::string>> sReplaySettings;
size_t sReplayNext = 0;
std::string sReport;

bool EnvIs(const char* name, const char* value) {
  const char* v = std::getenv(name);
  return v != nullptr && std::strcmp(v, value) == 0;
}
bool EnvSet(const char* name) {
  const char* v = std::getenv(name);
  return v != nullptr && v[0] != '\0';
}

std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

const em::ModFolder* FoundMod(const std::string& id) {
  for (const em::ModFolder& f : sFound) {
    if (Lower(f.manifest.id) == Lower(id)) return &f;
  }
  return nullptr;
}

const em::AppliesVerdict* VerdictOf(const std::string& id) {
  for (const auto& [mid, v] : sVerdicts) {
    if (Lower(mid) == Lower(id)) return &v;
  }
  return nullptr;
}

std::string CardLabel() {
  switch (sCardState) {
  case CardState::Setup: return ep::Label(sCardSetup);
  case CardState::NoFile:
  case CardState::Unreadable: return ep::UnknownLabel();
  default: return "no save";
  }
}

bool sInPadFilter = false;
std::vector<std::string> sNotesLater;
void Note(const std::string& what) {
  if (sInPadFilter) {
    sNotesLater.push_back(what);
  } else {
    PortInput_PlaythroughNote(what.c_str());
  }
}

constexpr const char* kSplitId = "gameplay.physical_special_split";
}

namespace xd::pt {
std::string SplitNow(ep::Engine engine) {
  if (engine != ep::Engine::Enhanced) return "";
  es::Registry& reg = es::Global();
  const size_t i = reg.Find(kSplitId);
  if (i == es::kNoSetting) return "";
  const bool overridden = reg.IsOverridden(i);
  std::string v;
  if (overridden) {
    const std::string now = reg.ValueText(i);
    reg.ClearOverride(i);
    v = reg.ValueText(i);
    reg.Override(kSplitId, now);
  } else {
    v = reg.ValueText(i);
  }
  return v == "on" ? "on" : "off";
}

void ApplySplitOf(const ep::Setup* setup, const char* why);
void ApplySplit(const char* why) { ApplySplitOf(sChosen != Chosen::None && !sCurrentUnknown ? &sCurrent : nullptr, why); }
void ApplySplitOf(const ep::Setup* setup, const char* why) {
  es::Registry& reg = es::Global();
  const size_t i = reg.Find(kSplitId);
  if (i == es::kNoSetting || EnvIs("XD_REQUIRE_ORIGINAL", "1")) return;
  const bool inPlay = setup != nullptr && setup->engine == ep::Engine::Enhanced && !setup->split.empty();
  static bool mine = false;
  if (inPlay) {
    reg.Override(kSplitId, setup->split);
    mine = true;
    std::fprintf(stderr, "[playthrough] physical/special split %s: kept with this playthrough (%s)\n", setup->split.c_str(), why);
  } else if (mine) {
    mine = false;
    if (setup == nullptr || setup->engine == ep::Engine::Enhanced) reg.ClearOverride(i);
  }
}

void AdoptSplit() {
  if (sCardState != CardState::Setup || sCardSetup.engine != ep::Engine::Enhanced || !sCardSetup.split.empty()) return;
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) return;
  sCardSetup.split = SplitNow(ep::Engine::Enhanced);
  if (sCardSetup.split.empty()) return;
  if (!WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
    std::fprintf(stderr, "[playthrough] could not write %ls (the split is adopted for this run only)\n", xp::SetupFileFor(sCardId).wstring().c_str());
  }
  std::fprintf(stderr, "[playthrough] physical/special split adopted from the settings for this playthrough: %s\n", sCardSetup.split.c_str());
  Note("physical/special split kept with the playthrough from now on: " + sCardSetup.split);
}
}

namespace {
ep::Engine EngineNow() {
  const es::Registry& reg = es::Global();
  for (size_t i = 0; i < reg.Count(); i++) {
    if (ep::IsEngineSetting(reg.Get(i)) && reg.ValueText(i) != reg.TextOf(i, reg.DefaultOf(i, es::Preset::Original))) {
      return ep::Engine::Enhanced;
    }
  }
  return ep::Engine::Faithful;
}

void RecordSetupChanged(const std::string& what) {
  sCardSetup.setupChanged.push_back(ep::Now() + ": " + what);
  if (!WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
    std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(sCardId).wstring().c_str());
  }
}

}

extern "C" void PortXD_PlaythroughSaveWritten(const uint8_t* file, size_t size);
extern "C" void PortXD_SetSaveWrittenHook(void (*hook)(const uint8_t* file, size_t size));
extern "C" void PortXD_PlaythroughGuardAdvice(void);

extern "C" void PortXD_SetSaveExtHooks(int (*before)(const uint8_t*, size_t), void (*after)(int),
                                       int (*onRead)(const uint8_t*, size_t, size_t, char*, size_t));

namespace xd::pt {
void DecideRandomizerFix();
void RandomizerFixAtContinue();
}

extern "C" void PortXD_PlaythroughBoot(void) {
  PortXD_SetSaveWrittenHook(PortXD_PlaythroughSaveWritten);
  PortXD_PlaythroughGuardAdvice();
  xd::memo::RegisterSaveExt();
  xd::shadowrows::RegisterSaveExt();
  xd::scriptstore::RegisterSaveExt();
  xd::pcboxes::Install();
  if (const char* e = std::getenv("XD_PC_BOXES"); e != nullptr && std::atoi(e) > 8) xd::pcboxes::Configure(std::atoi(e));
  PortXD_SetSaveExtHooks(PortXD_SaveExtBeforeWrite, PortXD_SaveExtAfterWrite, PortXD_SaveExtOnRead);
  sCardId = xp::SaveIdOnCard();
  if (sCardId.found) sBootKey = sCardId.key;
  if (sCardId.found) {
    std::string error;
    const fs::path file = xp::SetupFileFor(sCardId);
    std::fprintf(stderr, "[playthrough] the save's setup file: %s\n", file.filename().string().c_str());
    std::error_code ec;
    if (!fs::exists(file, ec)) {
      sCardState = CardState::NoFile;
    } else if (ep::ReadFile(file, sCardSetup, error)) {
      NoteLooksBaseline(file, sCardSetup);
      sCardState = CardState::Setup;
      xd::rulesets::Resolve(sCardSetup);
      xd::pcboxes::Configure(sCardSetup.pcBoxes);
    } else {
      sCardState = CardState::Unreadable;
      std::fprintf(stderr, "[playthrough] the save's setup file %ls %s: treated as a save without one\n", file.wstring().c_str(),
                   error.c_str());
    }
  }
  std::fprintf(stderr, "[playthrough] memory card: %s%s%s (%s)\n", kCardStateText[static_cast<int>(sCardState)],
               sCardId.found ? ", trainer " : "", sCardId.found ? sCardId.trainer.c_str() : "", CardLabel().c_str());
  if (!xd::challenges::TestSwitch().empty()) xd::challenges::SetActive({}, "XD_CHALLENGES");
  if (!xd::shiny::TestSwitch().empty()) xd::shiny::SetActive(xd::shiny::TestSwitch(), "XD_SHINY");
  if (!xd::expshare::TestSwitch().empty()) xd::expshare::SetActive(xd::expshare::TestSwitch(), "XD_EXP_SHARE_ALL");
  if (sCardState == CardState::NoSave) {
    xd::battles::Set({}, true, "start-up: no save on the card");
    xd::pokedex::SetLists("", "", true);
    xd::pokedex::SetLookPins({});
  } else if (sCardState == CardState::Setup) {
    xd::pokedex::SetLookPins(xd::rulesets::ChoiceOf(sCardSetup).looks.overrides);
    xd::battles::Set(sCardSetup.battlesWon, sCardSetup.battlesWonKept, "start-up: the save on the card");
    xd::pokedex::SetLists(sCardSetup.dexCaught, sCardSetup.dexShiny, sCardSetup.dexKept);
    xd::scriptext::LoadValues(sCardSetup.modData, "start-up: the save on the card");
  } else {
    xd::battles::Set({}, false, "start-up: a save without a setup file");
  }
  xd::picker::ReadIntent();
  if (const wchar_t* next = _wgetenv(L"XD_NEWGAME_SETUP"); next != nullptr && next[0] != L'\0') {
    std::string error;
    if (ep::ReadFile(next, sRestartSetup, error)) {
      xd::rulesets::Resolve(sRestartSetup);
      sRestarted = true;
      sRestartFile = next;
      std::fprintf(stderr, "[playthrough] started again for a New Game setup: %s\n", ep::Label(sRestartSetup).c_str());
    } else {
      std::fprintf(stderr, "[playthrough] XD_NEWGAME_SETUP: %ls %s; ignored\n", next, error.c_str());
    }
  }
  if (!sRestarted && sCardState == CardState::NoSave && EnvSet("XD_MOD_MODE") && !EnvIs("XD_REQUIRE_ORIGINAL", "1")) {
    ep::Setup m;
    m.engine = ep::DefaultEngine(es::Global());
    std::string why;
    const engine::rulesets::Choice c = xd::rulesets::NewestForPacks(xd::gen4::PackPresent(), xd::gen57::PackPresent(), why);
    xd::rulesets::Apply(m, c);
    std::fprintf(stderr, "[playthrough] mod mode: the newest rules the packs allow are used (no setup screen): %s; %s\n", ep::Label(m).c_str(), why.c_str());
    std::string modeMod;
    if (const char* v = std::getenv("XD_MOD_MODE")) { modeMod = v; modeMod = modeMod.substr(0, modeMod.find('/')); }
    if (!modeMod.empty() && std::none_of(m.mods.begin(), m.mods.end(), [&](const ep::ModUse& u) { return Lower(u.id) == Lower(modeMod); })) {
      ep::ModUse u;
      u.id = modeMod;
      m.mods.push_back(u);
    }
    sRestartSetup = m;
    sRestarted = true;
    sModeSetup = true;
  }
  xd::pt::DecideRandomizerFix();
  xd::picker::DecideStartUp();
  es::Registry& reg = es::Global();
  sPlayersEngine = ep::DefaultEngine(reg);
  std::string changed;
  if (sRestarted) {
    changed = ep::ApplyEngine(reg, sRestartSetup.engine);
  } else if (sCardState == CardState::Setup) {
    changed = ep::ApplyEngine(reg, sCardSetup.engine);
  }
  if (!changed.empty()) {
    std::fprintf(stderr, "[playthrough] Faithful engine: for this run %s\n", changed.c_str());
  }
  const char* why = nullptr;
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) {
    why = "XD_REQUIRE_ORIGINAL (comparison run)";
  } else if (EnvSet("XD_MOD_MODE")) {
    why = "a mod's mode (it starts in its own room; its own card needs no setup screen)";
  } else if (EnvIs("XD_NEWGAME_SCREEN", "1")) {
    why = nullptr;
  } else if (EnvIs("XD_NEWGAME_SCREEN", "0")) {
    why = "XD_NEWGAME_SCREEN=0";
  } else if (!reg.Bool("system.newgame_setup").Get()) {
    why = "system.newgame_setup is off (Original)";
  } else if (EnvSet("XD_REPLAY")) {
    why = "a replay";
  } else if (EnvSet("XD_INPUT_SCRIPT")) {
    why = "scripted presses";
  } else if (EnvSet("XD_RENDER_ICON")) {
    why = "icon pictures";
  }
  sScreen = why == nullptr;
  std::fprintf(stderr, "[playthrough] New Game setup screen %s%s%s\n", sScreen ? "on" : "off this run", why ? ": " : "",
               why ? why : "");
  if (sCardState == CardState::Setup && !sRestarted && ep::EngineQuestionDue(sCardSetup, sPlayersEngine)) {
    const char* no = nullptr;
    if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) {
      no = "XD_REQUIRE_ORIGINAL (comparison run)";
    } else if (EnvSet("XD_MOD_MODE")) {
      no = "a mod's mode";
    } else if (EnvIs("XD_NEWGAME_SCREEN", "1") || EnvIs("XD_ENGINE_QUESTION", "1")) {
      no = nullptr;
    } else if (EnvIs("XD_NEWGAME_SCREEN", "0")) {
      no = "XD_NEWGAME_SCREEN=0";
    } else if (EnvSet("XD_REPLAY")) {
      no = "a replay";
    } else if (EnvSet("XD_INPUT_SCRIPT")) {
      no = "scripted presses";
    } else if (EnvSet("XD_RENDER_ICON")) {
      no = "icon pictures";
    }
    sAsk = no == nullptr;
    std::fprintf(stderr, "[playthrough] this save is %s and the settings are %s now: CONTINUE %s%s\n", ep::EngineName(sCardSetup.engine),
                 ep::EngineName(sPlayersEngine), sAsk ? "asks which it is to be" : "would ask, but not in this run: ", sAsk ? "" : no);
  }
}

namespace xd::pt {

std::string RandomizerOf(const ep::Setup& s);
std::string MoreShadowsOf(const ep::Setup& s);

static std::map<std::string, std::map<std::string, std::string>> sBootChoices;

std::map<std::string, std::map<std::string, std::string>> BootModChoices() {
  sBootChoices.clear();
  const ep::Setup* s = sRestarted ? &sRestartSetup : sCardState == CardState::Setup ? &sCardSetup : nullptr;
  if (s != nullptr) {
    for (const ep::ModUse& m : s->mods) {
      for (const auto& [c, v] : m.choices) sBootChoices[Lower(m.id)][c] = v;
    }
  }
  for (const auto& [mod, choices] : sBootChoices) {
    for (const auto& [c, v] : choices) std::fprintf(stderr, "[mods] %s: choice %s = %s\n", mod.c_str(), c.c_str(), v.c_str());
  }
  return sBootChoices;
}

static std::vector<std::pair<std::string, std::string>> ChoicesOf(const em::Manifest& m,
                                                                  const std::map<std::string, std::map<std::string, std::string>>& values) {
  std::vector<std::pair<std::string, std::string>> out;
  const auto mod = values.find(Lower(m.id));
  for (const em::ChoiceDef& c : m.choices) {
    std::string v = c.defaultValue;
    if (mod != values.end()) {
      const auto it = mod->second.find(c.id);
      if (it != mod->second.end() && c.Find(it->second) != nullptr) v = it->second;
    }
    out.emplace_back(c.id, v);
  }
  return out;
}

static std::string ChoicesKey(const std::vector<ep::ModUse>& mods) {
  std::vector<std::string> parts;
  for (const ep::ModUse& m : mods) {
    const em::ModFolder* f = FoundMod(m.id);
    for (const auto& [c, v] : m.choices) {
      const em::ChoiceDef* def = nullptr;
      if (f != nullptr) {
        for (const em::ChoiceDef& d : f->manifest.choices) {
          if (d.id == c) def = &d;
        }
      }
      if (def != nullptr && def->defaultValue == v) continue;
      parts.push_back(Lower(m.id) + "/" + c + "=" + v);
    }
  }
  std::sort(parts.begin(), parts.end());
  std::string out;
  for (const std::string& p : parts) out += p + ";";
  return out;
}

bool BootWorldMods(std::vector<std::string>& ids) {
  if (sRestarted) {
    ids = ep::WorldModIds(sRestartSetup);
    return true;
  }
  switch (sCardState) {
  case CardState::Setup: ids = ep::WorldModIds(sCardSetup); return true;
  case CardState::NoFile:
  case CardState::Unreadable: ids.clear(); return true;
  default: return false;
  }
}

void AfterModsLoaded(const em::LoadResult& result, const fs::path& modsFolder, const fs::path& listFile,
                     const em::DiscView& disc) {
  std::vector<em::Message> messages;
  sFound = em::FindMods(modsFolder, messages);
  for (const em::ModFolder& f : sFound) {
    sVerdicts.emplace_back(f.manifest.id, em::CheckApplies(f, xp::LooksOrSound, &disc));
  }
  {
    std::string modeMod;
    if (const char* v = std::getenv("XD_MOD_MODE")) { modeMod = v; modeMod = modeMod.substr(0, modeMod.find('/')); }
    for (ep::Setup* s : {&sCardSetup, &sRestartSetup}) {
      for (auto it = s->mods.begin(); it != s->mods.end();) {
        const em::ModFolder* f = FoundMod(it->id);
        if (f != nullptr && f->manifest.ModeOnly() && Lower(f->manifest.id) != Lower(modeMod) && it->applies != em::Applies::Place) {
          std::fprintf(stderr, "[mods] %s is a mode-only mod (its own VS MODE game): not loaded into the story\n", f->manifest.id.c_str());
          it = s->mods.erase(it);
        } else ++it;
      }
    }
  }
  em::ModList list;
  std::vector<std::string> warnings;
  em::ReadModListFile(listFile, list, warnings);
  for (const auto& [id, on] : list.Active().mods) {
    if (on && FoundMod(id) != nullptr) sLibraryOn.push_back(id);
  }
  for (const std::string& id : sLibraryOn) {
    const em::ModFolder* f = FoundMod(id);
    const bool loaded = std::any_of(result.active.begin(), result.active.end(), [&](const em::Manifest& a) { return Lower(a.id) == Lower(id); });
    if (f == nullptr || loaded) continue;
    for (const em::ModeDef& d : f->manifest.modes) {
      xd::modmode::Entry e;
      e.mod = f->manifest.id, e.id = d.id, e.label = d.label.substr(0, 20), e.info = d.info.substr(0, 60), e.room = d.room, e.entrance = d.entrance, e.story = d.story;
      std::string why;
      if (xd::modmode::Add(e, why)) std::fprintf(stderr, "[mode] VS MODE row \"%s\" (%s/%s) from mod.json: the mod is not loaded in this run\n", e.label.c_str(), e.mod.c_str(), e.id.c_str());
      else std::fprintf(stderr, "[mode] VS MODE row of %s refused: %s\n", e.mod.c_str(), why.c_str());
    }
  }
  for (size_t i = 0; i < result.active.size(); i++) {
    const em::Manifest& m = result.active[i];
    ep::ModUse u{m.id, m.name, m.version, i < result.activeApplies.size() ? result.activeApplies[i].effective : em::Applies::NewPlaythrough, {}};
    u.choices = ChoicesOf(m, sBootChoices);
    for (const em::ChoiceDef& c : m.choices) {
      const std::string v = em::ChoiceValue(m, c);
      const em::ModFolder* f = FoundMod(m.id);
      if (v == c.defaultValue || f == nullptr || !em::ChoiceFolder(f->folder, c.id, v).empty()) continue;
      const em::ChoiceOption* want = c.Find(v);
      const em::ChoiceOption* def = c.Find(c.defaultValue);
      std::fprintf(stderr, "[mods] %s: choice %s = %s: its files are not on this PC (not made yet?): %s is used\n", m.id.c_str(), c.id.c_str(),
                   v.c_str(), c.defaultValue.c_str());
      sChoiceNotes.push_back(Fmt(Tr("%s: %s is not made on this PC, so %s is shown (make it on the launcher's Extra assets page)."),
                                   m.name.c_str(), want != nullptr ? want->label.c_str() : v.c_str(),
                                   def != nullptr ? def->label.c_str() : c.defaultValue.c_str()));
    }
    sLoaded.push_back(u);
  }
  if (sCardState == CardState::Setup) {
    const ep::Check c = ep::Compare(sCardSetup, sFound);
    sContinueProblems = c.worldProblems;
    sContinueNotes = c.notes;
    for (const ep::ModUse* w : sCardSetup.WorldMods()) {
      const bool loaded = std::any_of(sLoaded.begin(), sLoaded.end(), [&](const ep::ModUse& l) { return Lower(l.id) == Lower(w->id); });
      if (!loaded && FoundMod(w->id) != nullptr) sContinueProblems.push_back(Fmt(Tr("%s could not be used (see the mods message)"), (w->name.empty() ? w->id : w->name).c_str()));
    }
    for (const ep::ModUse* p : ep::PlacesMissing(sCardSetup, LoadedModIds())) {
      if (FoundMod(p->id) != nullptr) sContinueProblems.push_back(Fmt(Tr("the place %s is switched off in the mod list"), (p->name.empty() ? p->id : p->name).c_str()));
    }
    const std::vector<std::string> updated = ep::AdoptPlaceVersions(sCardSetup, sFound, LoadedModIds());
    if (!updated.empty()) {
      std::string list;
      for (const std::string& u : updated) list += (list.empty() ? "" : ", ") + u;
      if (WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
        std::fprintf(stderr, "[playthrough] place version updated in the setup: %s\n", list.c_str());
      } else {
        std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(sCardId).wstring().c_str());
      }
    }
    for (const std::string& p : sContinueProblems) std::fprintf(stderr, "[playthrough] the save's setup: %s\n", p.c_str());
    for (const std::string& n : sContinueNotes) std::fprintf(stderr, "[playthrough] the save's setup (note): %s\n", n.c_str());
  }
}

bool WorldModsFixed(std::vector<std::string>& ids) { return BootWorldMods(ids); }

std::vector<std::string> LoadedModIds() {
  std::vector<std::string> ids;
  for (const ep::ModUse& m : sLoaded) ids.push_back(m.id);
  return ids;
}

em::AppliesVerdict ModApplies(const em::ModFolder& mod) {
  if (const em::AppliesVerdict* v = VerdictOf(mod.manifest.id)) return *v;
  return em::CheckApplies(mod, xp::LooksOrSound, nullptr);
}

void RestartForMods(const std::vector<ep::ModUse>& use) {
  if (sRestarted) {
    sRestartSetup.mods = use;
    if (!WriteSetup(sRestartFile, sRestartSetup)) {
      std::fprintf(stderr, "[playthrough] could not write %ls: the restart keeps the New Game setup's old mods\n",
                   sRestartFile.wstring().c_str());
    }
  }
  Note("mods changed on the MODS page: starting again");
  std::fprintf(stderr, "[playthrough] starting the game again with the mod list the MODS page wrote\n");
  std::fflush(stderr);
  sRestartNow = true;
  xd::picker::SetForRestart(xd::picker::Intent::Title);
}

void RestartToTitle() {
  Note("starting again (back to the title menu)");
  std::fflush(stderr);
  sRestartNow = true;
  xd::picker::SetForRestart(xd::picker::Intent::Title);
}

bool PickerPossible() { return xd::picker::Possible(); }

void PickerAnswer(const xd::picker::Row* row) {
  if (row == nullptr) {
    Note("save picker: back");
    return;
  }
  xd::picker::SetAnswered(true);
  if (row->active) {
    Note("save picker: " + row->name + " (" + row->trainer + "), already loaded");
    sInjectA = 4;
    sInjectFrom = PortVI_GetFlipCount();
    return;
  }
  if (!xd::picker::SwitchTo(*row)) {
    PortXD_ShowNote("That save could not be made the active one.", 5.f);
    return;
  }
  Note("save picker: " + row->name + " (" + row->trainer + "): starting again to load it");
  SetEnvironmentVariableW(L"XD_NEWGAME_SETUP", nullptr);
  xd::picker::SetForRestart(xd::picker::Intent::Continue);
  std::fflush(stderr);
  sRestartNow = true;
}

void RestartNow(const char* why) {
  Note(std::string(why) + ": starting again");
  std::fprintf(stderr, "[playthrough] starting the game again (%s)\n", why);
  std::fflush(stderr);
  sRestartNow = true;
}

bool RestartForRoom(bool gen4, bool gen4Rules, const std::string& ruleSet, bool gen57) {
  ep::Setup setup;
  setup.engine = ep::DefaultEngine(es::Global());
  setup.mods = sLoaded;
  if (gen4) setup.challenges.push_back("gen4_pokemon");
  if (gen4 && gen4Rules) setup.challenges.push_back("gen4_rules");
  if (gen4 && gen57) setup.challenges.push_back("gen57_pokemon");
  if (gen4 && (ruleSet == "gen5" || ruleSet == "gen6" || ruleSet == "gen7")) {
    setup.challenges.push_back("gen_numbers");
    setup.challenges.push_back(ruleSet + "_rules");
    if (ruleSet != "gen5") setup.challenges.push_back("modern_types");
  }
  const fs::path file = xd::CardRoot() / L"playthroughs" / L"next_new_game.json";
  if (!WriteSetup(file, setup)) {
    std::fprintf(stderr, "[playthrough] could not write %ls: no restart for the room\n", file.wstring().c_str());
    return false;
  }
  SetEnvironmentVariableW(L"XD_NEWGAME_SETUP", file.c_str());
  std::fprintf(stderr, "[playthrough] starting the game again for an online room (Gen 4 rules %s, Gen 5-7 Pokemon %s)\n", gen4 ? "on" : "off", gen4 && gen57 ? "on" : "off");
  std::fflush(stderr);
  xd::picker::SetForRestart(xd::picker::Intent::Title);
  sRestartNow = true;
  return true;
}

static std::vector<std::string> TestOptions() {
  std::vector<std::string> o = xd::shiny::TestSwitch();
  for (const std::string& s : xd::starter::TestOptions()) o.push_back(s);
  for (const std::string& s : xd::expshare::TestSwitch()) o.push_back(s);
  return o;
}

static fs::path LastNewGameFile(bool& forced) {
  const wchar_t* e = _wgetenv(L"XD_LAST_NEW_GAME");
  forced = e != nullptr && e[0] != L'\0';
  if (forced) return fs::path(e);
  return xd::SettingsFolder() / (xd::xg::On() ? L"last_new_game_xg.json" : L"last_new_game.json");
}
static std::string LastNewGameKey(ep::Setup s) {
  s.started.clear(), s.portVersion.clear(), s.chosenBy.clear();
  if (!s.seed.empty()) {
    engine::randomizer::Settings rs;
    bool seedOnly = false;
    std::string error;
    if (engine::randomizer::DecodeCode(xd::randomizer::GetSchema(), s.seed, rs, seedOnly, error) && !seedOnly) {
      rs.seed = 0;
      s.seed = engine::randomizer::EncodeCode(xd::randomizer::GetSchema(), rs);
    }
  }
  xd::randomizer::MoreShadowsPlan plan;
  if (!s.moreShadows.empty() && xd::randomizer::ParseMoreShadows(s.moreShadows, plan))
    s.moreShadows = xd::randomizer::MoreShadowsText(plan.amount, 0, plan.percent, plan.coverMoves, plan.shadowRules, plan.oneLine);
  xd::rulesets::Stamp(s);
  return ep::ToJson(s);
}
static void RememberNewGame(const ep::Setup& setup) {
  bool forced = false;
  const fs::path file = LastNewGameFile(forced);
  if (!forced && xd::PlayerFilesReadOnly()) {
    std::fprintf(stderr, "[playthrough] New Game setup not kept for \"As last time\": %s\n", xd::kPlayerFilesReadOnlyNote);
    return;
  }
  ep::Setup before;
  std::string error;
  std::error_code ec;
  const bool had = fs::is_regular_file(file, ec) && ep::ReadFile(file, before, error);
  if (had) xd::rulesets::Resolve(before);
  ep::Setup keep = setup;
  xd::rulesets::Stamp(keep);
  fs::create_directories(file.parent_path(), ec);
  const bool ok = ep::WriteFile(file, keep);
  {
    std::ofstream lib(fs::path(file).concat(L".library.txt"), std::ios::binary | std::ios::trunc);
    for (const std::string& id : sLibraryOn) lib << id << "\n";
  }
  std::fprintf(stderr, "[playthrough] New Game setup kept for \"As last time\" (%ls): %s%s\n", file.wstring().c_str(), ok ? "ok" : "FAILED",
               !had ? "; there was none before" : LastNewGameKey(before) == LastNewGameKey(setup) ? "; the same as last time" : "; not the same as last time");
}

Defaults NewGameDefaults() {
  Defaults d;
  d.restarted = sRestarted;
  ep::Setup last;
  bool fromLast = false;
  std::vector<std::string> lastLibrary;
  bool haveLastLibrary = false;
  if (!sRestarted) {
    bool forced = false;
    const fs::path file = LastNewGameFile(forced);
    std::error_code ec;
    std::string error;
    if (fs::is_regular_file(file, ec)) {
      if (ep::ReadFile(file, last, error)) {
        xd::rulesets::Resolve(last);
        fromLast = true;
        std::fprintf(stderr, "[playthrough] New Game screen: last time's setup: %s\n", ep::Label(last).c_str());
        std::ifstream lib(fs::path(file).concat(L".library.txt"), std::ios::binary);
        haveLastLibrary = lib.is_open();
        for (std::string line; std::getline(lib, line);) {
          while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
          if (!line.empty()) lastLibrary.push_back(line);
        }
      } else {
        std::fprintf(stderr, "[playthrough] New Game screen: %ls %s; the defaults instead\n", file.wstring().c_str(), error.c_str());
      }
    }
  }
  const ep::Setup* from = sRestarted ? &sRestartSetup : fromLast ? &last : nullptr;
  d.fromLast = fromLast;
  d.engine = from != nullptr ? from->engine : ep::DefaultEngine(es::Global());
  if (from != nullptr) d.randomizer = RandomizerOf(*from);
  if (from != nullptr) d.moreShadows = MoreShadowsOf(*from);
  if (from != nullptr) d.challenges = from->challenges;
  else if (xd::xg::On() && xd::xg::kMoveFixesDefaultOn) d.challenges.push_back(xd::xg::kMoveFixesRule);
  d.options = from != nullptr ? from->options : TestOptions();
  d.rules = from != nullptr ? xd::rulesets::ChoiceOf(*from) : xd::rulesets::LauncherDefaults(xd::gen4::PackPresent());
  if (from != nullptr) d.pcBoxes = from->pcBoxes, d.speedrun = from->speedrun, d.hasSpeedrun = true;
  std::vector<std::string> ids = sLibraryOn;
  for (const ep::ModUse& l : sLoaded) {
    if (std::none_of(ids.begin(), ids.end(), [&](const std::string& i) { return Lower(i) == Lower(l.id); })) ids.push_back(l.id);
  }
  if (sRestarted) {
    for (const ep::ModUse& m : sRestartSetup.mods) {
      if (std::none_of(ids.begin(), ids.end(), [&](const std::string& i) { return Lower(i) == Lower(m.id); })) ids.push_back(m.id);
    }
  }
  for (const std::string& id : ids) {
    const em::ModFolder* f = FoundMod(id);
    if (f == nullptr) continue;
    if (f->manifest.ModeOnly()) continue;
    ModChoice c;
    c.id = f->manifest.id;
    c.name = f->manifest.name;
    c.version = f->manifest.version;
    c.description = f->manifest.description;
    if (const em::AppliesVerdict* v = VerdictOf(id)) {
      c.applies = v->effective;
      c.reason = v->reason;
    }
    for (const em::ChoiceDef& def : f->manifest.choices) {
      ChoiceState cs;
      cs.def = def;
      for (const em::ChoiceOption& o : def.options) cs.offered.push_back(em::ChoiceOffered(f->folder, def, o));
      cs.value = def.defaultValue;
      if (from != nullptr) {
        for (const ep::ModUse& m : from->mods) {
          if (Lower(m.id) != Lower(id)) continue;
          for (const auto& [cid, v] : m.choices) {
            for (size_t k = 0; k < def.options.size(); k++) {
              if (cid == def.id && def.options[k].value == v && cs.offered[k]) cs.value = v;
            }
          }
        }
      }
      c.choices.push_back(std::move(cs));
    }
    if (from != nullptr) {
      c.on = std::any_of(from->mods.begin(), from->mods.end(), [&](const ep::ModUse& m) { return Lower(m.id) == Lower(id); });
      const auto has = [&](const std::vector<std::string>& v) { return std::any_of(v.begin(), v.end(), [&](const std::string& i) { return Lower(i) == Lower(id); }); };
      if (!c.on && fromLast && has(sLibraryOn) && !(haveLastLibrary && has(lastLibrary))) {
        c.on = true;
        std::fprintf(stderr, "[playthrough] New Game screen: %s switched on in the mod list since last time: offered on\n", id.c_str());
      }
    } else {
      c.on = std::any_of(sLibraryOn.begin(), sLibraryOn.end(), [&](const std::string& i) { return Lower(i) == Lower(id); });
    }
    d.mods.push_back(std::move(c));
  }
  return d;
}

void SetRandomizer(ep::Setup& s, const std::string& code) {
  s.randomizer.clear(), s.randomizerVersion.clear(), s.seed.clear();
  if (code.empty()) return;
  s.randomizer = "XD";
  s.randomizerVersion = std::to_string(xd::randomizer::CodeVersionOf(code));
  s.seed = code;
}

ep::Setup SetupOf(ep::Engine engine, const std::vector<ModChoice>& mods, const std::string& randomizer,
                  const std::vector<std::string>& challenges, const std::vector<std::string>& options) {
  ep::Setup s;
  s.engine = engine;
  s.challenges = challenges;
  s.options = options;
  for (const ModChoice& m : mods) {
    if (!m.on) continue;
    ep::ModUse u{m.id, m.name, m.version, m.applies, {}};
    for (const ChoiceState& c : m.choices) u.choices.emplace_back(c.def.id, c.value);
    s.mods.push_back(std::move(u));
  }
  SetRandomizer(s, randomizer);
  s.speedrun = xd::speedrun::NewGameDefault();
  s.started = ep::Now();
  s.portVersion = XD_PORT_VERSION;
  return s;
}

const std::string& LoadedRandomizer() { return sLoadedRandomizer; }

static std::vector<std::string> sRunStarter;
static bool sRunStarterInit = false;
const std::vector<std::string>& CurrentOptions() {
  if (sChosen == Chosen::NewGame) return sCurrent.options;
  if (!sRunStarterInit) {
    sRunStarterInit = true;
    sRunStarter = xd::starter::TestOptions();
  }
  return sRunStarter;
}

void OptionsChanged(const std::vector<std::string>& options, const std::string& note) {
  if (sChosen == Chosen::NewGame) {
    sCurrent.options = options;
    sPendingSetup.options = options;
  } else {
    sRunStarter = options;
  }
  if (!note.empty()) Note(note);
}

std::string RandomizerOf(const ep::Setup& s) {
  return s.randomizer.empty() || xd::xg::Off(xd::xg::Feature::Randomizer) != nullptr ? std::string() : s.seed;
}

std::string BootRandomizer() {
  const char* env = std::getenv("XD_RANDOMIZER");
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) return {};
  if (env != nullptr && std::strcmp(env, "0") == 0) {
    std::fprintf(stderr, "[randomizer] XD_RANDOMIZER=0: off this run\n");
    return {};
  }
  std::string code;
  if (sRestarted) {
    code = RandomizerOf(sRestartSetup);
  } else if (sCardState == CardState::Setup) {
    code = RandomizerOf(sCardSetup);
  } else if (env != nullptr && env[0] != '\0') {
    std::string error;
    if (!xd::randomizer::NormalizeCode(env, code, error)) {
      std::fprintf(stderr, "[randomizer] XD_RANDOMIZER=%s: %s; off\n", env, error.c_str());
      code.clear();
    }
  }
  return code;
}

void RandomizerMade(const std::string& code) { sLoadedRandomizer = code; }

std::string sFixFrom;
std::string sFixLine;
bool sFixTell = false;
bool sFixDone = false;

std::string RecordedRandomizer(const char* recording) {
  std::FILE* f = recording != nullptr ? std::fopen(recording, "rb") : nullptr;
  if (f == nullptr) return {};
  char line[4096];
  std::string code;
  for (int n = 0; n < 200 && std::fgets(line, sizeof line, f) != nullptr; n++) {
    if (line[0] != '#') break;
    const char* key = std::strstr(line, "; randomizer this run: ");
    if (key == nullptr) continue;
    code = key + std::strlen("; randomizer this run: ");
    while (!code.empty() && (code.back() == '\n' || code.back() == '\r' || code.back() == ' ' || code.back() == ';')) code.pop_back();
    if (const size_t end = code.find(';'); end != std::string::npos) code.resize(end);
    break;
  }
  std::fclose(f);
  return code;
}

void DecideRandomizerFix() {
  if (sCardState != CardState::Setup || sRestarted || !xd::xg::On()) return;
  const std::string code = RandomizerOf(sCardSetup);
  std::string fixed;
  if (code.empty()) return;
  if (!xd::randomizer::MoveKindsFixCode(code, fixed)) {
    std::fprintf(stderr, "[randomizer] XG playthrough code %s: nothing to fix (no random TM / tutor moves, or made with move_kinds_xg)\n", code.c_str());
    return;
  }
  const char* no = nullptr;
  bool tell = true;
  if (EnvIs("XD_RANDOMIZER_FIX", "0")) {
    no = "XD_RANDOMIZER_FIX=0";
  } else if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) {
    no = "XD_REQUIRE_ORIGINAL (comparison run)";
  } else if (EnvIs("XD_RANDOMIZER", "0")) {
    no = "XD_RANDOMIZER=0";
  } else if (EnvSet("XD_REPLAY")) {
    tell = false;
    if (RecordedRandomizer(std::getenv("XD_REPLAY")) != fixed) no = "a replay of a run that played without it";
  } else if (EnvIs("XD_RANDOMIZER_FIX", "1")) {
    no = nullptr;
  } else if (EnvSet("XD_INPUT_SCRIPT")) {
    no = "scripted presses";
  } else if (EnvSet("XD_RENDER_ICON")) {
    no = "icon pictures";
  }
  if (no != nullptr) {
    std::fprintf(stderr, "[randomizer] XG TM / tutor fix due for %s, but not in this run: %s\n", code.c_str(), no);
    return;
  }
  sFixFrom = code;
  sFixTell = tell;
  sCardSetup.seed = fixed;
  sCardSetup.randomizerVersion = std::to_string(xd::randomizer::CodeVersionOf(fixed));
  sCardSetup.randomizerChanged.push_back(ep::Now() + ": randomizer fix: XG TM and tutor moves of every kind (code was " + code + ", now " + fixed + ")");
  std::fprintf(stderr, "[randomizer] XG TM / tutor fix: this playthrough's code %s becomes %s (the data is made with it%s)\n", code.c_str(),
               fixed.c_str(), tell ? "; the setup file is written at CONTINUE" : "; a replay: as the recorded run played, nothing written");
}

std::string RandomizerFixFrom() { return sFixFrom; }

void RandomizerFixChecked(bool used, const std::string& what) {
  if (sFixFrom.empty()) return;
  if (used) {
    sFixLine = what;
    std::fprintf(stderr, "[randomizer] XG TM / tutor fix checked: %s\n", what.c_str());
    return;
  }
  std::fprintf(stderr, "[randomizer] XG TM / tutor fix NOT used (the playthrough keeps its code %s, nothing written): %s\n", sFixFrom.c_str(),
               what.c_str());
  sCardSetup.seed = sFixFrom;
  sCardSetup.randomizerVersion = std::to_string(xd::randomizer::CodeVersionOf(sFixFrom));
  if (!sCardSetup.randomizerChanged.empty()) sCardSetup.randomizerChanged.pop_back();
  sFixFrom.clear();
  sFixTell = false;
}

void RandomizerFixAtContinue() {
  if (sFixFrom.empty() || sFixDone || sCardState != CardState::Setup) return;
  sFixDone = true;
  Note("randomizer fix: XG TM and tutor moves of every kind, " + (sFixLine.empty() ? "code " + sFixFrom + " -> " + sCardSetup.seed : sFixLine));
  if (!sFixTell) return;
  if (!WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
    std::fprintf(stderr, "[playthrough] could not write %ls (the fix is made again at the next start)\n", xp::SetupFileFor(sCardId).wstring().c_str());
  } else {
    std::fprintf(stderr, "[playthrough] randomizer fix written to the setup file: %s\n", sCardSetup.randomizerChanged.back().c_str());
  }
  PortXD_ShowNote(Tr("Randomizer fix: this XG playthrough's TMs and move tutor only had status moves because of a bug. They now teach "
                     "a normal mix of moves. Moves your Pokemon already learned stay."),
                  12.f);
}

std::string MoreShadowsOf(const ep::Setup& s) { return xd::xg::Off(xd::xg::Feature::Randomizer) != nullptr ? std::string() : s.moreShadows; }

std::string BootMoreShadows() {
  const char* env = std::getenv("XD_MORE_SHADOWS");
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) return {};
  if (env != nullptr && std::strcmp(env, "0") == 0) {
    std::fprintf(stderr, "[more shadows] XD_MORE_SHADOWS=0: off this run\n");
    return {};
  }
  std::string text;
  if (sRestarted) {
    text = MoreShadowsOf(sRestartSetup);
  } else if (sCardState == CardState::Setup) {
    text = MoreShadowsOf(sCardSetup);
  } else if (env != nullptr && env[0] != '\0') {
    xd::randomizer::MoreShadowsPlan plan;
    if (xd::randomizer::ParseMoreShadows(env, plan)) {
      text = env;
    } else {
      std::fprintf(stderr, "[more shadows] XD_MORE_SHADOWS=%s: expected few|many|all|pct:<percent>:<seed number>|own:<percent>:<seed number>|own2:<percent>:<seed number>; off\n", env);
    }
  }
  return text;
}

std::vector<std::string> BootEditorShadows() {
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1") || EnvIs("XD_EDITOR_SHADOWS", "0")) return {};
  if (xd::xg::Off(xd::xg::Feature::Randomizer) != nullptr || sRestarted || sCardState != CardState::Setup) return {};
  return sCardSetup.editorShadows;
}

void MoreShadowsMade(const std::string& text) { sLoadedMoreShadows = text; }
const std::string& LoadedMoreShadows() { return sLoadedMoreShadows; }

namespace {
bool HasRule(const std::vector<std::string>& rules, const char* id) {
  return xd::xg::OffForRule(id) == nullptr && std::find(rules.begin(), rules.end(), id) != rules.end();
}
bool RandoGen57(const std::string& code) { return xd::xg::Off(xd::xg::Feature::Gen4Pokemon) == nullptr && xd::randomizer::CodeIncludesGen57(code); }
bool RandoGen4(const std::string& code) { return xd::xg::Off(xd::xg::Feature::Gen4Pokemon) == nullptr && xd::randomizer::CodeIncludesGen4(code); }
bool HasGen57(const std::vector<std::string>& rules) { return HasRule(rules, "gen57_pokemon"); }
bool HasGen4(const std::vector<std::string>& rules) { return HasRule(rules, "gen4_pokemon") || HasRule(rules, "gen4_rules") || HasGen57(rules); }
bool HasGen4Spots(const std::vector<std::string>& rules) { return HasGen4(rules) && HasRule(rules, "gen4_spots"); }
}

bool BootGen4() {
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) return false;
  if (HasGen4(xd::challenges::TestSwitch())) return true;
  if (RandoGen4(BootRandomizer())) return true;
  if (sRestarted) return HasGen4(sRestartSetup.challenges);
  if (sCardState == CardState::Setup) return HasGen4(sCardSetup.challenges);
  return false;
}

bool BootGen57() {
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) return false;
  if (HasGen57(xd::challenges::TestSwitch())) return true;
  if (RandoGen57(BootRandomizer())) return true;
  if (sRestarted) return HasGen57(sRestartSetup.challenges);
  if (sCardState == CardState::Setup) return HasGen57(sCardSetup.challenges);
  return false;
}

int BootRuleGen() {
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1") || xd::xg::On()) return 3;
  int g = xd::rulegen::NumbersOfIds(xd::challenges::TestSwitch());
  if (sRestarted) g = std::max(g, xd::rulegen::NumbersOfIds(sRestartSetup.challenges));
  else if (sCardState == CardState::Setup) g = std::max(g, xd::rulegen::NumbersOfIds(sCardSetup.challenges));
  return g;
}

static bool HeldBattleItemsWanted(const ep::Setup* setup) {
  const ep::Engine engine = setup != nullptr ? setup->engine : sPlayersEngine;
  return engine == ep::Engine::Enhanced &&
         (xd::rulegen::GenOfIds(xd::challenges::TestSwitch()) >= 4 ||
          (setup != nullptr && xd::rulegen::GenOfIds(setup->challenges) >= 4));
}

bool BootHeldBattleItems() {
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1") || xd::xg::On()) return false;
  const ep::Setup* setup = sRestarted ? &sRestartSetup : sCardState == CardState::Setup ? &sCardSetup : nullptr;
  return HeldBattleItemsWanted(setup) || (setup != nullptr &&
      std::any_of(setup->addedRows.begin(), setup->addedRows.end(), [](const ep::AddedRowRef& row) {
        return row.mod == xd::helditems::kModId;
      }));
}

bool HeldBattleItemsActive() {
  if (sPending) return sPendingSetup.engine == ep::Engine::Enhanced;
  if (sChosen != Chosen::None && !sCurrentUnknown) return sCurrent.engine == ep::Engine::Enhanced;
  if (sRestarted) return sRestartSetup.engine == ep::Engine::Enhanced;
  if (sCardState == CardState::Setup && !sNewGameCreated) return sCardSetup.engine == ep::Engine::Enhanced;
  return sPlayersEngine == ep::Engine::Enhanced;
}

bool HeldBattleItemsShopAvailable() { return sHeldItemsSaveWritable && HeldBattleItemsActive(); }

int BootLearnsetGen() {
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1") || xd::xg::On()) return 3;
  int g = xd::rulegen::LearnsetsOfIds(xd::challenges::TestSwitch());
  if (sRestarted) g = std::max(g, xd::rulegen::LearnsetsOfIds(sRestartSetup.challenges));
  else if (sCardState == CardState::Setup) g = std::max(g, xd::rulegen::LearnsetsOfIds(sCardSetup.challenges));
  return g;
}

int BootMaxGen() {
  if (const char* v = std::getenv("XD_SPOTS_MAXGEN")) {
    const int g = std::atoi(v);
    if (g >= 5 && g <= 7) return g;
  }
  const ep::Setup* s = sRestarted ? &sRestartSetup : sCardState == CardState::Setup ? &sCardSetup : nullptr;
  if (s != nullptr && s->rules.present && !s->rules.gens.empty()) return std::max(5, std::min(7, s->rules.gens.back()));
  return 7;
}

bool BootGen4Spots() {
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) return false;
  if (HasGen4Spots(xd::challenges::TestSwitch())) return true;
  if (sRestarted) return HasGen4Spots(sRestartSetup.challenges);
  if (sCardState == CardState::Setup) return HasGen4Spots(sCardSetup.challenges);
  return false;
}

bool BootModernTypes() {
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) return false;
  if (HasRule(xd::challenges::TestSwitch(), "modern_types")) return true;
  if (sRestarted) return HasRule(sRestartSetup.challenges, "modern_types");
  if (sCardState == CardState::Setup) return HasRule(sCardSetup.challenges, "modern_types");
  return false;
}

bool BootLooks(engine::rulesets::Looks& out) {
  out = {};
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) {
    out.sources = {"xd"};
    return true;
  }
  const xd::rulesets::TestChoice t = xd::rulesets::Test();
  if (t.hasLooks) { out = t.choice.looks; return true; }
  {
    const engine::rulesets::Looks legacy = xd::rulesets::FromLegacy(xd::challenges::TestSwitch(), "").looks;
    if (legacy.Says()) { out = legacy; return true; }
  }
  if (sRestarted) out = xd::rulesets::ChoiceOf(sRestartSetup).looks;
  else if (sCardState == CardState::Setup) out = xd::rulesets::ChoiceOf(sCardSetup).looks;
  return out.Says();
}
static std::string sLoadedLooks = "?";
static std::string sLooksMissing;
void LooksMissing(const std::string& names) { sLooksMissing = names; }
void LooksLoaded(const std::string& key) { sLoadedLooks = key; }
static std::string LooksKey(const engine::rulesets::Looks& looks) {
  const es::BoolSetting b = es::Global().Bool(xd::battle_models::kSetting);
  std::string key;
  for (const std::string& l : xd::rulesets::LayerOrderOf(looks, b.Valid() && b.Get())) key += (key.empty() ? "" : ",") + l;
  for (const auto& p : looks.overrides) key += ";" + std::to_string(p.first) + ":" + p.second;
  return key;
}
std::string LooksKeyOfBoot() {
  engine::rulesets::Looks l;
  BootLooks(l);
  return LooksKey(l);
}

bool NeedsRestart(const ep::Setup& setup) {
  if (sLoadedLooks != "?" && !EnvIs("XD_MODS", "0")) {
    engine::rulesets::Looks want = xd::rulesets::ChoiceOf(setup).looks;
    const xd::rulesets::TestChoice t = xd::rulesets::Test();
    if (t.hasLooks) want = t.choice.looks;
    else if (const engine::rulesets::Looks legacy = xd::rulesets::FromLegacy(xd::challenges::TestSwitch(), "").looks; legacy.Says()) want = legacy;
    if (LooksKey(want) != sLoadedLooks) return true;
  }
  if ((HasRule(setup.challenges, "modern_types") || HasRule(xd::challenges::TestSwitch(), "modern_types")) != xd::modern::Loaded() &&
      !EnvIs("XD_MODS", "0")) {
    return true;
  }
  if (RandomizerOf(setup) != sLoadedRandomizer) return true;
  if (!EnvIs("XD_MODS", "0") && !xd::xg::On() && xd::gen4::Loaded() &&
      HeldBattleItemsWanted(&setup) != xd::helditems::Loaded()) return true;
  if (!EnvIs("XD_MODS", "0") && xd::gen4::Loaded() &&
      std::max(xd::rulegen::NumbersOfIds(setup.challenges), xd::rulegen::NumbersOfIds(xd::challenges::TestSwitch())) != xd::rulegen::NumbersLoaded()) {
    return true;
  }
  {
    const int want = std::max(xd::rulegen::LearnsetsOfIds(setup.challenges), xd::rulegen::LearnsetsOfIds(xd::challenges::TestSwitch()));
    if (!EnvIs("XD_MODS", "0") && xd::gen4::Loaded() && want != xd::rulegen::LearnsetsLoaded() && (want < 4 || xd::rulegen::LearnsetsAvailable(want))) return true;
  }
  if (MoreShadowsOf(setup) != sLoadedMoreShadows) return true;
  if ((HasGen4(setup.challenges) || HasGen4(xd::challenges::TestSwitch())) && xd::gen4::PackPresent() != xd::gen4::Loaded()) return true;
  if (!HasGen4(setup.challenges) && !HasGen4(xd::challenges::TestSwitch()) && !RandoGen4(RandomizerOf(setup)) &&
      xd::gen4::Loaded()) {
    return true;
  }
  if (xd::gen4::Loaded() && (HasGen57(setup.challenges) || HasGen57(xd::challenges::TestSwitch()) || RandoGen57(RandomizerOf(setup))) != xd::gen57::Loaded() &&
      xd::gen57::PackPresent() && !EnvIs("XD_MODS", "0")) {
    return true;
  }
  if (xd::gen4::Loaded() && (HasGen4Spots(setup.challenges) || HasGen4Spots(xd::challenges::TestSwitch())) != xd::gen4::SpotsLoaded()) return true;
  if (xd::xg::Off(xd::xg::Feature::Mods) != nullptr) return false;
  std::vector<std::string> want, have;
  for (const ep::ModUse& m : setup.mods) want.push_back(Lower(m.id));
  for (const ep::ModUse& m : sLoaded) have.push_back(Lower(m.id));
  std::sort(want.begin(), want.end());
  std::sort(have.begin(), have.end());
  if (want != have) return true;
  return ChoicesKey(setup.mods) != ChoicesKey(sLoaded);
}

static ep::Setup* RunningSetup() {
  if (sPending) return &sPendingSetup;
  if (sCardState == CardState::Setup) return &sCardSetup;
  return nullptr;
}

bool LooksChangeAvailable(std::string* why) {
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) {
    if (why) *why = Tr("A comparison run always shows the game's own models.");
    return false;
  }
  if (RunningSetup() == nullptr) {
    if (why) *why = Tr("This save has no setup file yet. Save the game once, then the looks can be changed here.");
    return false;
  }
  return true;
}

engine::rulesets::Looks CurrentLooks() {
  if (const ep::Setup* s = RunningSetup()) {
    engine::rulesets::Looks l = xd::rulesets::ChoiceOf(*s).looks;
    if (!l.Says()) {
      const es::BoolSetting b = es::Global().Bool(xd::battle_models::kSetting);
      l.sources = xd::rulesets::LayerOrderOf(l, b.Valid() && b.Get());
      std::reverse(l.sources.begin(), l.sources.end());
      l.sources.push_back("xd");
      for (const auto& p : xd::rulesets::Registry().Presets()) if (p.sources == l.sources) l.preset = p.id;
    }
    return l;
  }
  return {};
}

engine::rulesets::Choice CurrentChoice() {
  engine::rulesets::Choice c;
  if (const ep::Setup* s = RunningSetup()) c = xd::rulesets::ChoiceOf(*s);
  c.looks = CurrentLooks();
  c.present = true;
  return c;
}

bool LooksNeedRestart() {
  if (sLoadedLooks == "?" || EnvIs("XD_MODS", "0")) return false;
  const ep::Setup* s = RunningSetup();
  if (s == nullptr) return false;
  engine::rulesets::Looks want = xd::rulesets::ChoiceOf(*s).looks;
  const xd::rulesets::TestChoice t = xd::rulesets::Test();
  if (t.hasLooks) want = t.choice.looks;
  return LooksKey(want) != sLoadedLooks;
}

bool ChangeLooks(const std::vector<std::string>& order, const std::map<int, std::string>& pins, std::string& error) {
  ep::Setup* s = RunningSetup();
  if (s == nullptr) {
    LooksChangeAvailable(&error);
    return false;
  }
  ep::Setup next = *s;
  if (!xd::rulesets::ChangeLooks(next, order, pins, error)) return false;
  const std::string was = xd::rulesets::RankedText(xd::rulesets::ChoiceOf(*s).looks, false);
  const std::string now = xd::rulesets::RankedText(xd::rulesets::ChoiceOf(next).looks, false);
  const bool same = xd::rulesets::ChoiceOf(*s).looks == xd::rulesets::ChoiceOf(next).looks;
  if (same) return true;
  next.setupChanged.push_back(ep::Now() + ": looks " + was + " -> " + now + " (" + std::to_string(pins.size()) + " pinned)");
  *s = next;
  if (sRestarted) {
    sRestartSetup.rules = next.rules;
    sRestartSetup.challenges = next.challenges;
  }
  if (sChosen != Chosen::None && !sCurrentUnknown) {
    sCurrent.rules = next.rules;
    sCurrent.challenges = next.challenges;
  }
  xd::pokedex::SetLookPins(xd::rulesets::ChoiceOf(next).looks.overrides);
  std::fprintf(stderr, "[looks] this playthrough now: %s%s%s\n", now.c_str(), pins.empty() ? "" : " with pins for some species",
               sPending ? " (kept with its first save)" : "");
  Note("looks changed: " + now + (pins.empty() ? "" : " with pins"));
  if (!sPending && !WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
    error = Tr("The setup file could not be written.");
    std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(sCardId).wstring().c_str());
    return false;
  }
  return true;
}

bool ModChoiceChangeAvailable() {
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) return false;
  return RunningSetup() != nullptr || xp::ActiveSaveHasSetup();
}

std::string ModChoiceNow(const std::string& modId, const std::string& choiceId) {
  if (const ep::Setup* s = RunningSetup()) return ep::ModChoiceOf(*s, modId, choiceId);
  return xp::ChoiceInActiveSave(modId, choiceId);
}

bool ChangeModChoice(const ep::ModUse& use, const std::string& choiceId, const std::string& value, std::string& error) {
  ep::Setup* s = RunningSetup();
  if (s == nullptr) return xp::ChangeChoiceInActiveSave(use, choiceId, value, error);
  const std::string when = ep::Now();
  if (!ep::SetModChoice(*s, use, choiceId, value, when)) return true;
  if (sRestarted) ep::SetModChoice(sRestartSetup, use, choiceId, value, when);
  if (sChosen != Chosen::None && !sCurrentUnknown) ep::SetModChoice(sCurrent, use, choiceId, value, when);
  std::fprintf(stderr, "[mods] %s: choice %s now %s in this playthrough%s (the game in memory keeps the old one: it shows at the next start)\n", use.id.c_str(),
               choiceId.c_str(), value.c_str(), sPending ? " (kept with its first save)" : "");
  Note("mod choice changed: " + use.id + " " + choiceId + " = " + value);
  if (!sPending && !WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
    error = Tr("The setup file could not be written.");
    return false;
  }
  return true;
}

static bool RestartAlreadyDone(const ep::Setup& setup) {
  if (!sRestarted) return false;
  if (ep::Label(setup) != ep::Label(sRestartSetup)) return false;
  std::vector<std::string> a, b;
  for (const ep::ModUse& m : setup.mods) a.push_back(Lower(m.id));
  for (const ep::ModUse& m : sRestartSetup.mods) b.push_back(Lower(m.id));
  std::sort(a.begin(), a.end());
  std::sort(b.begin(), b.end());
  return a == b && LooksKey(xd::rulesets::ChoiceOf(setup).looks) == LooksKey(xd::rulesets::ChoiceOf(sRestartSetup).looks);
}

void BeginPending(const ep::Setup& setup, const std::string& settingsChanged);
void Begin(const ep::Setup& setup, const std::string& settingsChanged) {
  RememberNewGame(setup);
  if (NeedsRestart(setup) && RestartAlreadyDone(setup)) {
    std::fprintf(stderr, "[playthrough] this New Game setup (%s) already started the game again once and still wants packs or mods that are not loaded "
                         "(Gen 4: %d, Gen 5-7: %d, other mods: see [mods] above): NOT starting again, carrying on with what is loaded\n",
                 ep::Label(setup).c_str(), xd::gen4::Loaded() ? 1 : 0, xd::gen57::Loaded() ? 1 : 0);
    Note(Tr("Some of the packs or mods chosen for this New Game could not be loaded, even after starting the game again. The game carries on without them (the log says which)."));
  } else if (NeedsRestart(setup)) {
    const fs::path file = xd::CardRoot() / L"playthroughs" / L"next_new_game.json";
    if (WriteSetup(file, setup)) {
      Note("new game setup needs other mods: starting again (" + ep::Label(setup) + ")");
      SetEnvironmentVariableW(L"XD_NEWGAME_SETUP", file.c_str());
      std::fprintf(stderr, "[playthrough] starting the game again with the mods of this setup: %s\n", ep::Label(setup).c_str());
      for (const ep::ModUse& m : setup.mods) {
        for (const auto& [c, v] : m.choices) std::fprintf(stderr, "[playthrough] New Game: %s choice %s = %s\n", m.id.c_str(), c.c_str(), v.c_str());
      }
      std::fflush(stderr);
      sRestartNow = true;
      sNewGameHeld = false;
      xd::picker::SetForRestart(xd::picker::Intent::NewGame);
      return;
    }
    std::fprintf(stderr, "[playthrough] could not write %ls: the new game keeps the mods loaded now\n", file.wstring().c_str());
  }
  BeginPending(setup, settingsChanged);
}

void BeginPending(const ep::Setup& setup, const std::string& settingsChanged) {
  if (!settingsChanged.empty()) PortInput_SettingsNote(settingsChanged.c_str());
  sPending = true;
  sHeldItemsSaveWritable = true;
  sPendingSetup = setup;
  sPendingSetup.mods = sLoaded;
  sPendingSetup.roomRecipes = CurrentRoomRecipes();
  sPendingSetup.addedRows = CurrentAddedRows();
  SetRandomizer(sPendingSetup, sLoadedRandomizer);
  sPendingSetup.moreShadows = sLoadedMoreShadows;
  sPendingSetup.chosenBy = sScreen ? "screen" : "run";
  {
    const xd::rulesets::TestChoice t = xd::rulesets::Test();
    engine::rulesets::Choice c = xd::rulesets::ChoiceOf(sPendingSetup);
    if (sRestarted && sRestartSetup.rules.present) {
      std::vector<std::string> a = xd::rulesets::LegacyIds(sRestartSetup.rules), b = xd::rulesets::LegacyIds(c);
      std::sort(a.begin(), a.end());
      std::sort(b.begin(), b.end());
      if (a == b) c = sRestartSetup.rules;
    } else if (sPendingSetup.rules.present) {
      c = sPendingSetup.rules;
    }
    if (t.hasRuleSet && !t.choice.ruleSet.empty()) { c.ruleSet = t.choice.ruleSet; c.mechanics = t.choice.mechanics; }
    if (t.hasPokemon) {
      if (!t.choice.gens.empty()) c.gens = t.choice.gens;
      if (!t.choice.pokemonOptions.empty()) c.pokemonOptions = t.choice.pokemonOptions;
    }
    if (t.hasLooks) c.looks = t.choice.looks;
    c.present = true;
    xd::rulesets::Apply(sPendingSetup, c);
  }
  if (sPendingSetup.split.empty()) sPendingSetup.split = SplitNow(sPendingSetup.engine);
  sKeyAtNewGame = sCardId.found ? sCardId.key : std::string();
  sChosen = Chosen::NewGame;
  sChosenFrame = PortVI_GetFlipCount();
  sCurrent = sPendingSetup;
  sCurrentUnknown = false;
  AdoptCheats(nullptr);
  xd::challenges::SetActive(sCurrent.challenges, "new game");
  xd::shiny::SetActive(sCurrent.options, "new game");
  xd::expshare::SetActive(!xd::expshare::TestSwitch().empty() ? xd::expshare::TestSwitch()
                          : sCurrent.engine == ep::Engine::Enhanced ? sCurrent.options : std::vector<std::string>(), "new game");
  ApplySplit("new game");
  xd::challenges::SetState({}, "new game");
  if (const char* e = std::getenv("XD_PC_BOXES"); e != nullptr && std::atoi(e) > 8) {
    sCurrent.pcBoxes = xd::pcboxes::Clamp(std::atoi(e));
    sPendingSetup.pcBoxes = sCurrent.pcBoxes;
  }
  xd::rentalbox::Drop();
  xd::pcboxes::Forget();
  xd::pcboxes::Configure(sCurrent.pcBoxes);
  xd::battles::Set({}, true, "new game");
  xd::pokedex::SetLookPins(xd::rulesets::ChoiceOf(sCurrent).looks.overrides);
  xd::scriptext::ClearValues("new game");
  xd::speedrun::NewGame(sCurrent.speedrun);
  Note("new game: " + ep::Label(sCurrent));
  if (sNewGameHeld) {
    sNewGameHeld = false;
    sNewGamePassOn = true;
    sInjectA = 4;
    sInjectFrom = PortVI_GetFlipCount();
  }
}

void NewGameBack() {
  sNewGameHeld = false;
  sNewGameTaken = false;
  Note("new game setup: back to the title menu (nothing chosen)");
}

static void SyncPlaces() {
  static bool done = false;
  if (done || sCardState != CardState::Setup) return;
  done = true;
  const std::vector<ep::AddedRowRef> rowsNow = CurrentAddedRows();
  const std::vector<std::pair<std::string, std::string>> roomsNow = CurrentRoomRecipes();
  std::string added;
  for (const ep::ModUse& l : sLoaded) {
    if (l.applies != em::Applies::Place) continue;
    if (std::any_of(sCardSetup.mods.begin(), sCardSetup.mods.end(), [&](const ep::ModUse& m) { return Lower(m.id) == Lower(l.id); })) continue;
    std::vector<ep::AddedRowRef> rows;
    for (const ep::AddedRowRef& r : rowsNow) if (Lower(r.mod) == Lower(l.id)) rows.push_back(r);
    std::vector<std::pair<std::string, std::string>> rooms;
    if (const em::ModFolder* f = FoundMod(l.id)) {
      const std::vector<std::string> names = em::AddedRooms(*f);
      for (const auto& rr : roomsNow) if (std::find(names.begin(), names.end(), rr.first) != names.end()) rooms.push_back(rr);
    }
    if (ep::AddPlace(sCardSetup, l, rows, rooms, ep::Now())) added += (added.empty() ? "" : ", ") + l.id;
  }
  if (added.empty()) return;
  if (!WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
    std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(sCardId).wstring().c_str());
  }
  if (sChosen == Chosen::Continue) {
    sCurrent.mods = sCardSetup.mods;
    sCurrent.addedRows = sCardSetup.addedRows;
    sCurrent.roomRecipes = sCardSetup.roomRecipes;
    sCurrent.placesChanged = sCardSetup.placesChanged;
  }
  std::fprintf(stderr, "[playthrough] place(s) added to this playthrough: %s\n", added.c_str());
  Note("places added to this playthrough: " + added);
}

static bool BindHeldBattleItems() {
  if (sCardState != CardState::Setup || !sCardId.found || !xd::helditems::Loaded() || !HeldBattleItemsActive()) return true;
  std::vector<ep::AddedRowRef> missing;
  for (const ep::AddedRowRef& row : CurrentAddedRows()) {
    if (row.mod != xd::helditems::kModId) continue;
    const auto matches = [&](const ep::AddedRowRef& saved) { return saved.mod == row.mod && saved.name == row.name; };
    if (std::none_of(sCardSetup.addedRows.begin(), sCardSetup.addedRows.end(), matches)) missing.push_back(row);
  }
  if (missing.empty()) return true;
  ep::Setup updated = sCardSetup;
  updated.addedRows.insert(updated.addedRows.end(), missing.begin(), missing.end());
  const fs::path file = xp::SetupFileFor(sCardId);
  if (!WriteSetup(file, updated)) {
    std::fprintf(stderr, "[held items] could not bind item IDs to %ls\n", file.wstring().c_str());
    return false;
  }
  sCardSetup.addedRows = std::move(updated.addedRows);
  if (sChosen == Chosen::Continue && !sCurrentUnknown) sCurrent.addedRows = sCardSetup.addedRows;
  return true;
}

void ContinueSetUp(const ep::Setup* setup, const char* why) {
  SyncPlaces();
  sHeldItemsSaveWritable = BindHeldBattleItems();
  AdoptSplit();
  AdoptCheats(setup);
  ApplySplitOf(setup, why);
  xd::challenges::SetActive(setup != nullptr ? setup->challenges : std::vector<std::string>(), why);
  xd::rentalbox::Drop();
  if (setup != nullptr) xd::pcboxes::Configure(setup->pcBoxes);
  xd::shiny::SetActive(!xd::shiny::TestSwitch().empty() ? xd::shiny::TestSwitch()
                       : setup != nullptr ? setup->options : std::vector<std::string>(), why);
  xd::expshare::SetActive(!xd::expshare::TestSwitch().empty() ? xd::expshare::TestSwitch()
                          : setup != nullptr && setup->engine == ep::Engine::Enhanced ? setup->options : std::vector<std::string>(), why);
  xd::challenges::SetState(setup != nullptr ? setup->challengeState : std::vector<std::string>(), why);
  if (setup != nullptr) {
    xd::battles::Set(setup->battlesWon, setup->battlesWonKept, why);
    xd::pokedex::SetLists(setup->dexCaught, setup->dexShiny, setup->dexKept);
    xd::pokedex::SetLookPins(xd::rulesets::ChoiceOf(*setup).looks.overrides);
    xd::scriptext::LoadValues(setup->modData, why);
  } else {
    xd::battles::Set({}, false, why);
    xd::pokedex::SetLists("", "", false);
    xd::scriptext::ClearValues((std::string(why) + ": a save without a setup file").c_str());
  }
}

bool ContinueWatch() { return sCardState == CardState::Setup && !sRestarted; }
void NoteTitleSeen() { sTitleSeen = true; }
void NoteNewGameCreated() {
  sNewGameCreated = true;
  xd::pokedex::NewPlaythrough();
  if (sChosen != Chosen::NewGame) {
    xd::scriptext::ClearValues("new game (no setup screen)");
    xd::challenges::SetState({}, "new game (no setup screen)");
    if (xd::pcboxes::Count() > xd::pcboxes::kGameBoxes) {
      xd::pcboxes::Forget();
      if (const char* e = std::getenv("XD_PC_BOXES"); e != nullptr && std::atoi(e) > 8) xd::pcboxes::Configure(std::atoi(e));
    }
  }
  if (!sScreen || sPending || EnvIs("XD_REQUIRE_ORIGINAL", "1")) return;
  if (EnvIs("XD_NO_LATE_NEWGAME", "1")) return;
  ep::Setup s;
  if (sRestarted) {
    s = sRestartSetup;
  } else {
    s = SetupOf(EngineNow(), {}, sLoadedRandomizer, xd::challenges::TestSwitch(), TestOptions());
    s.moreShadows = sLoadedMoreShadows;
  }
  s.mods = sLoaded;
  std::fprintf(stderr, "[playthrough] LATE NEW GAME NET: the game makes a new game but no New Game setup was begun this run (%s): "
                       "set up now, so the first save gets its setup file: %s\n",
               sRestarted ? "the run was started again for a New Game setup" : "the title menu never saw NEW GAME", ep::Label(s).c_str());
  std::fflush(stderr);
  BeginPending(s, "");
  Note("new game set up late (the title menu did not see NEW GAME): " + ep::Label(s));
}

void LateContinueNet() {
  if (sLateDone || sChosen != Chosen::None || sCardState != CardState::Setup || sRestarted || !sTitleSeen || sNewGameCreated) return;
  if (std::getenv("XD_SAVESTATE_SCRIPT") != nullptr || std::getenv("XD_NO_LATE_CONTINUE") != nullptr) return;
  if (!xd::speedrun::FieldMapUp()) return;
  sLateDone = true;
  std::fprintf(stderr, "[playthrough] CONTINUE reached the game without the title menu seeing it: the save's set-up is applied now (late safety net)\n");
  if (HasGen4(sCardSetup.challenges) && !xd::gen4::PackPresent()) {
    std::fprintf(stderr, "[playthrough] late safety net: the save has Gen 4 Pokemon and the Gen 4 pack is not there (too late to refuse; the save guard stops a save)\n");
  }
  sChosen = Chosen::Continue;
  sChosenFrame = PortVI_GetFlipCount();
  sCurrentUnknown = false;
  AdoptSplit();
  sCurrent = sCardSetup;
  ContinueSetUp(&sCurrent, "continue, late safety net");
  Note("continue: " + ep::Label(sCurrent) + " (late safety net)");
  RandomizerFixAtContinue();
}

bool ChallengesPossible() {
  return (sCardState == CardState::Setup && !sCardSetup.challenges.empty()) || (sRestarted && !sRestartSetup.challenges.empty()) ||
         !xd::challenges::TestSwitch().empty();
}

void RuleNote(const std::string& what) { sNotesLater.push_back("rule " + what); }

const std::vector<std::string>& ContinueProblems() { return sContinueProblems; }

void ContinueAnswer(bool carryOn) {
  if (!carryOn) {
    Note("continue stopped: the save's setup can't be met");
    return;
  }
  sContinueAccepted = true;
  std::string what;
  for (const std::string& p : sContinueProblems) what += (what.empty() ? "" : "; ") + p;
  if (sCardState == CardState::Setup) {
    const std::vector<const ep::ModUse*> gone = ep::PlacesMissing(sCardSetup, LoadedModIds());
    if (!gone.empty()) {
      std::string error;
      if (xp::BackupCardSave(sCardId, error)) {
        std::vector<std::string> ids;
        for (const ep::ModUse* p : gone) ids.push_back(p->id);
        for (const std::string& id : ids) {
          std::vector<std::string> rooms;
          if (const em::ModFolder* f = FoundMod(id)) rooms = em::AddedRooms(*f);
          ep::RemovePlace(sCardSetup, id, rooms, ep::Now());
        }
      } else {
        std::fprintf(stderr, "[playthrough] the places stay recorded: no backup of the save could be made (%s)\n", error.c_str());
      }
    }
  }
  RecordSetupChanged(what);
  sInjectA = 4;
  sInjectFrom = PortVI_GetFlipCount();
  Note("continue anyway (setup changed: " + what + ")");
  RandomizerFixAtContinue();
}

void ContinueGoOn() {
  sInjectA = 4;
  sInjectFrom = PortVI_GetFlipCount();
}

void EngineAnswer(int answer) {
  if (answer != 1 && answer != 2) {
    Note("continue stopped: Faithful or Enhanced not answered");
    return;
  }
  const ep::Engine was = sCardSetup.engine;
  std::string changed;
  if (answer == 2) {
    ep::SwitchEngine(sCardSetup, sPlayersEngine, ep::Now());
    if (!WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
      std::fprintf(stderr, "[playthrough] could not write %ls (the save keeps its engine; asked again next time)\n",
                   xp::SetupFileFor(sCardId).wstring().c_str());
    }
    sAsk = false;
    changed = ep::ApplyEngine(es::Global(), sCardSetup.engine);
    std::fprintf(stderr, "[playthrough] the playthrough is %s from now on (was %s): for the game %s\n", ep::EngineName(sCardSetup.engine),
                 ep::EngineName(was), changed.empty() ? "nothing changes this run" : changed.c_str());
    if (changed.find("system.disc_timing") != std::string::npos || changed.find("system.card_timing") != std::string::npos) {
      PortXD_ShowNote(Fmt(Tr("Switched to %s. Loading speed and Memory card speed change the next time you start the game."),
                          EngineNameTr(sCardSetup.engine)),
                      7.f);
    }
  } else {
    std::fprintf(stderr, "[playthrough] the playthrough stays %s (kept at the Continue question; nothing written)\n", ep::EngineName(was));
  }
  sEngineAnswered = true;
  sChosen = Chosen::Continue;
  sChosenFrame = PortVI_GetFlipCount();
  AdoptSplit();
  sCurrent = sCardSetup;
  sCurrentUnknown = false;
  ContinueSetUp(&sCurrent, "continue, after the engine question");
  sInjectA = 4;
  sInjectFrom = PortVI_GetFlipCount();
  Note("continue: " + ep::Label(sCurrent) +
       (answer == 2 ? std::string(" (asked: switched from ") + ep::EngineName(was) + " to " + ep::EngineName(sCardSetup.engine) +
                          (changed.empty() ? std::string() : ": " + changed) + ")"
                    : std::string(" (asked: kept ") + ep::EngineName(was) + ")"));
  RandomizerFixAtContinue();
}

bool EngineQuestionPossible() { return sAsk; }
ep::Engine EngineQuestionSave() { return sCardSetup.engine; }
std::vector<std::string> EngineQuestionSettings() { return ep::EngineSettingNames(es::Global()); }

bool ScreenEnabled() { return sScreen; }
std::string RestartLabel() { return sRestarted ? ep::DisplayLabel(sRestartSetup) : std::string(); }
bool TimerWatch() { return xd::speedrun::TitleWatchNeeded(sCardState == CardState::Setup && sCardSetup.speedrun.present); }
void TimerPersist() {
  if (sCardState != CardState::Setup || !sCardId.found) return;
  sCardSetup.speedrun = xd::speedrun::TimerState();
  sCardSetup.stats = xd::speedrun::StatsState();
  if (!WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
    std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(sCardId).wstring().c_str());
  }
}

void PadPoll(PADStatus* status) {
  if (PortXD_CheatHidesStart()) {
    for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) status[i].button &= static_cast<u16>(~PAD_BUTTON_START);
  }
  if (status[0].err == PAD_ERR_NONE) xd::speedrun::NotePad(status[0].stickX, status[0].stickY);
  if (sInjectA > 0) {
    if (PortVI_GetFlipCount() >= sInjectFrom + static_cast<uint32_t>(sInjectA)) {
      sInjectA = 0;
      sNewGamePassOn = false;
    } else if (status[0].err == PAD_ERR_NONE) {
      status[0].button |= PAD_BUTTON_A;
    }
  }
}

bool TitleInputImpl(PADStatus* status, int select, u16 newButtons);
bool TitleInput(PADStatus* status, int select, u16 newButtons) {
  sInPadFilter = true;
  const bool kept = TitleInputImpl(status, select, newButtons);
  sInPadFilter = false;
  return kept;
}

bool TitleInputImpl(PADStatus* status, int select, u16 newButtons) {
  if ((newButtons & PAD_BUTTON_A) == 0) return false;
  if (select == 1 && EnvIs("XD_TEST_MISS_CONTINUE", "1")) return false;
  if (select == 0 && EnvIs("XD_TEST_MISS_NEWGAME", "1")) return false;
  if (select == 0 && sNewGamePassOn) {
    sNewGamePassOn = false;
    return false;
  }
  if (select == 1 && xd::picker::Possible() && !xd::picker::AnsweredThisRun() && xd::picker::Current() != xd::picker::Intent::Continue) {
    for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
      if (status[i].err == PAD_ERR_NONE) status[i].button &= static_cast<u16>(~PAD_BUTTON_A);
    }
    PortInput_LatchHeld();
    if (!PortXD_OpenSavePicker()) {
      xd::picker::SetAnswered(true);
      sInjectA = 4;
      sInjectFrom = PortVI_GetFlipCount();
    }
    return true;
  }
  if (select == 0 && sScreen && xd::picker::WantsNewGameNow() && sRestarted) {
    static bool begun = false;
    if (begun) return false;
    begun = true;
    sNewGameTaken = true;
    sContinueAccepted = false;
    ep::Setup s = sRestartSetup;
    s.mods = sLoaded;
    Begin(s, "");
    return false;
  }
  if (select == 1) {
    if (sCardState == CardState::Setup && HasGen4(sCardSetup.challenges) && !xd::gen4::PackPresent()) {
      for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
        if (status[i].err == PAD_ERR_NONE) status[i].button &= static_cast<u16>(~PAD_BUTTON_A);
      }
      PortInput_LatchHeld();
      std::fprintf(stderr, "[playthrough] CONTINUE refused: the save has Gen 4 Pokemon and the Gen 4 pack is not there (the save is not touched)\n");
      if (PortXD_OpenContinueRefusal(Tr("This playthrough has Gen 4 Pokemon."), Tr("Add your Battle Revolution disc or your Ultra Sun / Ultra Moon dump in the launcher (Extra assets) to continue it."),
                                     Tr("Your save is safe and unchanged. It needs the Gen 4 pack because the Pokemon in it come from there."), std::string())) return true;
      return false;
    }
  }
  if (!sScreen) {
    const bool watched = sAsk || TimerWatch() || PickerPossible();
    if (select == 0) {
      if (watched) {
        xd::speedrun::NewGame(xd::speedrun::NewGameDefault());
        AdoptCheats(nullptr);
      }
      if (sModeSetup && !sPending) BeginPending(sRestartSetup, std::string());
    } else if (select == 1 && !(sAsk && !sEngineAnswered)) {
      if (watched) xd::speedrun::Continue(sCardState == CardState::Setup ? sCardSetup : ep::Setup{}, sCardId.key, sCardState == CardState::Setup);
      ContinueSetUp(sCardState == CardState::Setup ? &sCardSetup : nullptr, "continue");
      RandomizerFixAtContinue();
    }
    if (select == 1 && sAsk && !sEngineAnswered) {
      for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
        if (status[i].err == PAD_ERR_NONE) status[i].button &= static_cast<u16>(~PAD_BUTTON_A);
      }
      PortInput_LatchHeld();
      return PortXD_OpenEngineQuestion();
    }
    return false;
  }
  if (select == 0) {
    if (sNewGameTaken && sChosen == Chosen::NewGame && sPending) {
      Note("new game again: the setup chosen before (" + ep::Label(sCurrent) + ")");
      std::string label = ep::DisplayLabel(sCurrent);
      for (size_t at; (at = label.find("\xC2\xB7")) != std::string::npos;) label.replace(at, 2, "-");
      PortXD_ShowNote(Fmt(Tr("New Game: %s (as chosen before)"), label.c_str()), 4.f);
      return false;
    }
    sNewGameTaken = true;
    sContinueAccepted = false;
    if (sScreen) {
      if (!PortXD_OpenNewGameSetup()) {
        std::fprintf(stderr, "[playthrough] the New Game setup screen could not open\n");
        return false;
      }
      for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
        if (status[i].err == PAD_ERR_NONE) status[i].button &= static_cast<u16>(~PAD_BUTTON_A);
      }
      PortInput_LatchHeld();
      sNewGameHeld = true;
      return true;
    } else {
      ep::Setup s = SetupOf(EngineNow(), {}, sLoadedRandomizer,
                            sRestarted ? sRestartSetup.challenges : xd::challenges::TestSwitch(),
                            sRestarted ? sRestartSetup.options : TestOptions());
      s.moreShadows = sLoadedMoreShadows;
      s.mods = sLoaded;
      if (sRestarted && sRestartSetup.rules.present) s.rules = sRestartSetup.rules;
      Begin(s, "");
    }
    return false;
  }
  if (select == 1) {
    const bool again = sChosen == Chosen::Continue;
    sPending = false;
    sChosen = Chosen::Continue;
    sChosenFrame = PortVI_GetFlipCount();
    sCurrentUnknown = sCardState != CardState::Setup;
    AdoptSplit();
    if (sCardState == CardState::Setup) sCurrent = sCardSetup;
    ContinueSetUp(sCardState == CardState::Setup ? &sCurrent : nullptr, "continue");
    if (sCardState == CardState::Setup && !sContinueProblems.empty() && !sContinueAccepted && sScreen) {
      for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
        if (status[i].err == PAD_ERR_NONE) status[i].button &= static_cast<u16>(~PAD_BUTTON_A);
      }
      PortInput_LatchHeld();
      if (PortXD_OpenContinueQuestion()) return true;
      return false;
    }
    if (sAsk && !sEngineAnswered) {
      for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
        if (status[i].err == PAD_ERR_NONE) status[i].button &= static_cast<u16>(~PAD_BUTTON_A);
      }
      PortInput_LatchHeld();
      if (PortXD_OpenEngineQuestion()) return true;
      return false;
    }
    if (!again) sContinueNoteShown = false;
    std::string noteText;
    if (!sContinueNotes.empty() && sScreen && !sContinueNoteShown) {
      std::string list;
      for (size_t i = 0; i < sContinueNotes.size(); i++) list += (i > 0 ? "; " : "") + sContinueNotes[i];
      noteText = Fmt(Tr("This save's setup had: %s. The game carries on without it."), list.c_str());
    }
    std::string looksText;
    if (!sChoiceNotes.empty() && !again) {
      std::string list;
      for (size_t i = 0; i < sChoiceNotes.size(); i++) list += (i > 0 ? " " : "") + sChoiceNotes[i];
      looksText = list;
      std::fprintf(stderr, "[mods] note shown: %s\n", list.c_str());
      sChoiceNotes.clear();
    }
    if (!sLooksMissing.empty() && sScreen && !again) {
      looksText += std::string(looksText.empty() ? "" : "\f") + Fmt(Tr("%s not found: the next source in this playthrough's list shows instead."), sLooksMissing.c_str());
      sLooksMissing.clear();
    }
    if (!again) {
      xd::speedrun::Continue(sCardState == CardState::Setup ? sCardSetup : ep::Setup{}, sCardId.key, sCardState == CardState::Setup);
      Note(std::string("continue: ") + (sCurrentUnknown ? ep::UnknownLabel() : ep::Label(sCurrent)));
      RandomizerFixAtContinue();
    }
    if (!noteText.empty() || !looksText.empty()) {
      sContinueNoteShown = true;
      const std::string both = noteText.empty() ? looksText : looksText.empty() ? noteText : noteText + "\f" + looksText;
      if (PortXD_ContinueNoteReal(both)) {
        for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
          if (status[i].err == PAD_ERR_NONE) status[i].button &= static_cast<u16>(~PAD_BUTTON_A);
        }
        PortInput_LatchHeld();
        return true;
      }
      if (!noteText.empty()) PortXD_ShowNote(noteText, 6.f);
      if (!looksText.empty()) PortXD_ShowNote(looksText, 5.f);
    }
  }
  return false;
}

}

namespace {
fs::path sSetupRetryFile;
int sSetupRetry = 0;
uint32_t sSetupRetryAt = 0;

void PendingSetupKept(const fs::path& f) {
  std::fprintf(stderr, "[playthrough] the new playthrough's setup is kept next to its save: %ls%s\n", f.wstring().c_str(),
               sSetupRetry > 0 ? " (after the write failed before)" : "");
  Note("setup kept for " + sPendingSetup.trainer + ": " + ep::Label(sPendingSetup));
  if (sSetupRetry > 0) PortXD_ShowNote(Tr("The save's setup file was written this time."), 4.f);
  sCardSetup = sPendingSetup;
  sCardState = CardState::Setup;
  sPending = false;
  sSetupRetry = 0;
  if (sRestarted) {
    SetEnvironmentVariableW(L"XD_NEWGAME_SETUP", nullptr);
    std::error_code ec;
    fs::remove(sRestartFile, ec);
  }
}

void SetupWriteFailed(const fs::path& f) {
  std::error_code ec;
  const fs::space_info space = fs::space(f.parent_path(), ec);
  std::fprintf(stderr, "[playthrough] COULD NOT WRITE THE SETUP FILE %ls (try %d; free space there: %s). Without it the next CONTINUE does not know "
                       "this playthrough's packs, rules or randomizer: trying again every second and with the next save\n",
               f.wstring().c_str(), sSetupRetry + 1, ec ? "unknown" : (std::to_string(space.available / (1024 * 1024)) + " MB").c_str());
  std::fflush(stderr);
  if (sSetupRetry == 0) {
    PortXD_ShowNote(Tr("The game could not write this save's setup file (is the storage full?). It keeps trying. Please don't close the game yet."), 8.f);
  }
  sSetupRetryFile = f;
  sSetupRetry++;
  sSetupRetryAt = PortVI_GetFlipCount() + 60;
}

void RetrySetupWrite() {
  if (sSetupRetry == 0 || !sPending || PortVI_GetFlipCount() < sSetupRetryAt) return;
  if (WriteSetup(sSetupRetryFile, sPendingSetup)) {
    PendingSetupKept(sSetupRetryFile);
  } else if (sSetupRetry < 600) {
    SetupWriteFailed(sSetupRetryFile);
  } else if (sSetupRetry == 600) {
    std::fprintf(stderr, "[playthrough] the setup file still can't be written after %d tries: the next save tries again\n", sSetupRetry);
    sSetupRetry++;
  }
}
}

extern "C" {

int PortXD_SaveBoundToOtherRows(char* text, size_t size) {
  if (sCardState != CardState::Setup || sCardSetup.addedRows.empty()) return 0;
  const std::vector<ep::AddedRowRef> now = CurrentAddedRows();
  const ep::BoundCheck check = ep::CheckBound(sCardSetup, now);
  std::string list;
  if (check.plan.Refused()) {
    for (size_t i = 0; i < check.plan.problems.size() && i < 3; i++) list += (i > 0 ? "; " : "") + check.plan.problems[i];
  } else if (check.plan.Needed()) {
    xd::save::IdRemap map;
    for (const em::RemapStep& st : check.plan.steps) {
      auto& target = st.kind == "species" ? map.species : st.kind == "move" ? map.moves : map.items;
      target[static_cast<uint16_t>(st.from)] = static_cast<uint16_t>(st.to);
      std::fprintf(stderr, "[playthrough] labels: %s was number %u in the save, is number %u now\n", st.label.c_str(), st.from, st.to);
    }
    size_t changed = 0;
    std::string error;
    if (xp::RemapCardSave(sCardId, map, changed, error)) {
      std::fprintf(stderr, "[playthrough] labels: the save's numbers were changed to the numbers the mods give now (%zu values; the old file is in the save backups)\n", changed);
      sCardSetup.addedRows = now;
      if (!WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
        std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(sCardId).wstring().c_str());
      }
      return 0;
    }
    list = Fmt(Tr("the numbers of the mods' rows are not what they were when it was saved, and the save could not be adjusted (%s)"), error.c_str());
  } else {
    return 0;
  }
  std::string out;
  if (check.plan.Refused() && xd::xg::On() && !xd::xg::restore::Prepared()) {
    ep::Setup others = sCardSetup;
    others.addedRows.erase(std::remove_if(others.addedRows.begin(), others.addedRows.end(), [](const ep::AddedRowRef& r) { return r.mod == "xg_restore"; }),
                           others.addedRows.end());
    if (others.addedRows.size() != sCardSetup.addedRows.size()) {
      out = Tr("This XG save has Venonat, Hypno, Furret or Hoppip. Choose your plain Pokemon XD disc on the launcher's Disc page so the game can load them.");
      const ep::BoundCheck rest = ep::CheckBound(others, now);
      list.clear();
      for (size_t i = 0; rest.plan.Refused() && i < rest.plan.problems.size() && i < 3; i++) list += (i > 0 ? "; " : "") + rest.plan.problems[i];
    }
  }
  if (out.empty() || !list.empty()) {
    out += (out.empty() ? "" : " ") + Fmt(Tr("The save on the memory card holds Pokemon, moves or items that mods added, and their numbers would "
                                             "mean other things without the same mods: %s. Nothing on the card is read or changed."),
                                          list.c_str());
  }
  std::snprintf(text, size, "%s", out.c_str());
  return 1;
}

}
namespace {
constexpr uint32_t kGameSpecies = 415, kGameMoves = 375, kGameItems = 594;
constexpr uint32_t kGen4SpeciesEnd = 520, kGen4MovesEnd = 488;
struct Missing {
  bool checked = false, holdsRows = false, gen57 = false;
  std::vector<std::string> unknown;
} sMissing;

const Missing& MissingSetup() {
  if (sMissing.checked) return sMissing;
  sMissing.checked = true;
  if (sCardState != CardState::NoFile || !sCardId.found || EnvIs("XD_REQUIRE_ORIGINAL", "1")) return sMissing;
  if (xd::gen4::Loaded() || xd::xg::On()) return sMissing;
  std::vector<uint8_t> data;
  xd::save::Save save;
  xd::save::ReadReport report;
  std::string error;
  if (!xp::SaveDataOf(sCardId, data) || !xd::save::ReadSave(data, save, report, error)) return sMissing;
  sMissing.unknown = xd::save::UnknownIds(save, {kGameSpecies, kGameMoves, kGameItems});
  sMissing.holdsRows = !sMissing.unknown.empty();
  sMissing.gen57 = !xd::save::UnknownIds(save, {kGen4SpeciesEnd, kGen4MovesEnd, 0xFFFF}).empty();
  if (sMissing.holdsRows) {
    std::fprintf(stderr, "[playthrough] the save on the card has no setup file and holds Pokemon / moves / items past the game's own tables "
                         "(first: %s; needs the Gen 4 pack%s)\n", sMissing.unknown.front().c_str(), sMissing.gen57 ? " and the Gen 5-7 pack" : "");
  }
  return sMissing;
}

bool PacksForMissing() {
  const Missing& m = MissingSetup();
  return m.holdsRows && xd::gen4::PackPresent() && (!m.gen57 || xd::gen57::PackPresent());
}

std::string MissingSetupText() {
  return Tr("This save's setup file is missing, so the game doesn't know which extra Pokemon, moves and items it was played with.");
}
const char* GuardAdvice() {
  static std::string text;
  if (sCardState != CardState::NoFile && sCardState != CardState::Unreadable) return nullptr;
  text = MissingSetupText() + " " +
         Tr("If it was played with Gen 4 or Gen 5-7 Pokemon: add your Battle Revolution disc or your Ultra Sun / Ultra Moon dump in the "
            "launcher (Extra assets), then start the game again and it offers to rebuild the setup file. Or start a New Game.");
  return text.c_str();
}
}

extern "C" {
int PortXD_SaveSetupMissing(char* text, size_t size, int* canRebuild) {
  *canRebuild = 0;
  const Missing& m = MissingSetup();
  if (!m.holdsRows) return 0;
  std::string out;
  if (PacksForMissing()) {
    *canRebuild = 1;
    out = MissingSetupText() + " " +
          Fmt(Tr("It holds %s Pokemon, and those packs are there: the game can rebuild the setup file from the save and start again with them. "
                 "Rules chosen at its New Game that the save doesn't show (rule set, level cap...) may need checking afterwards. A copy of the "
                 "save goes into the save backups first. Rebuild it now?"),
              m.gen57 ? Tr("Gen 4 and Gen 5-7") : Tr("Gen 4"));
  } else {
    out = MissingSetupText() + " " +
          Fmt(Tr("It holds %s Pokemon: add your Battle Revolution disc or your Ultra Sun / Ultra Moon dump in the launcher (Extra assets), "
                 "then start the game again and it offers to rebuild the setup file. Or start a New Game. Until then CONTINUE stops to keep "
                 "the save safe."),
              m.gen57 ? Tr("Gen 4 and Gen 5-7") : Tr("Gen 4"));
  }
  std::snprintf(text, size, "%s", out.c_str());
  return 1;
}

int PortXD_SaveSetupRebuild(void) {
  if (!PacksForMissing()) return 0;
  const Missing& m = MissingSetup();
  std::string error;
  if (!xp::BackupCardSave(sCardId, error)) {
    std::fprintf(stderr, "[playthrough] rebuild: no backup of the save could be made (%s): nothing written\n", error.c_str());
    return 0;
  }
  ep::Setup s;
  bool fromNext = false;
  {
    const fs::path next = xd::CardRoot() / L"playthroughs" / L"next_new_game.json";
    ep::Setup n;
    std::error_code ec;
    if (fs::exists(next, ec) && ep::ReadFile(next, n, error)) {
      xd::rulesets::Resolve(n);
      if (xd::pt::HasGen4(n.challenges) && (!m.gen57 || xd::pt::HasGen57(n.challenges))) {
        s = n;
        fromNext = true;
      } else {
        std::fprintf(stderr, "[playthrough] rebuild: next_new_game.json (%s) doesn't have the Pokemon this save holds: not used\n", ep::Label(n).c_str());
      }
    }
  }
  if (!fromNext) {
    s.engine = sPlayersEngine;
    s.challenges.push_back("gen4_pokemon");
    if (m.gen57) s.challenges.push_back("gen57_pokemon");
    s.portVersion = XD_PORT_VERSION;
  }
  s.trainer = sCardId.trainer;
  s.trainerId = sCardId.trainerId;
  s.secretId = sCardId.secretId;
  s.chosenBy = "rebuilt";
  s.battlesWonKept = false;
  s.battlesWon.clear();
  s.dexKept = false;
  s.setupChanged.push_back(ep::Now() + ": setup file rebuilt (it was missing) " +
                           (fromNext ? std::string("from the New Game setup still kept in next_new_game.json")
                                     : std::string("from the save's Pokemon: Gen 4") + (m.gen57 ? " and Gen 5-7" : "") + " Pokemon"));
  const fs::path file = xp::SetupFileFor(sCardId);
  if (!WriteSetup(file, s)) {
    std::fprintf(stderr, "[playthrough] rebuild: COULD NOT WRITE %ls: nothing changed\n", file.wstring().c_str());
    return 0;
  }
  std::fprintf(stderr, "[playthrough] rebuild: the setup file of %s was missing and is rebuilt (%s): %s; the save is in the backups. Starting again with it\n",
               sCardId.trainer.c_str(), fromNext ? "from next_new_game.json" : "from the save's Pokemon", ep::Label(s).c_str());
  Note("setup file rebuilt for " + sCardId.trainer + ": " + ep::Label(s));
  if (fromNext) {
    std::error_code ec;
    fs::remove(xd::CardRoot() / L"playthroughs" / L"next_new_game.json", ec);
  }
  SetEnvironmentVariableW(L"XD_NEWGAME_SETUP", nullptr);
  xd::picker::SetForRestart(xd::picker::Intent::Continue);
  sRestartNow = true;
  return 1;
}

void PortXD_SetSaveGuardAdviceHook(const char* (*hook)(void));
void PortXD_PlaythroughGuardAdvice(void) { PortXD_SetSaveGuardAdviceHook(GuardAdvice); }

int PortXD_SaveRoomsChanged(char* text, size_t size) {
  if (sCardState != CardState::Setup || sCardSetup.roomRecipes.empty()) return 0;
  std::string list;
  for (const auto& change : ep::RoomRecipeChanges(sCardSetup.roomRecipes, xd::rooms::RoomHashes())) list += (list.empty() ? "" : ", ") + change.room + (change.gone ? Tr(" (no longer there)") : "");
  if (list.empty()) return 0;
  const std::string out = Fmt(Tr("A mod changed rooms since this game was saved: %s. If you carry on, your hero may be standing inside something that is "
                                 "now a wall or is not there any more."),
                              list.c_str());
  std::snprintf(text, size, "%s", out.c_str());
  return 1;
}

void PortXD_SaveRoomsKept(void) {
  if (sCardState != CardState::Setup) return;
  sCardSetup.roomRecipes = CurrentRoomRecipes();
  if (!WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(sCardId).wstring().c_str());
}

const char* PortXD_PlaythroughHeader(void) {
  static std::string text;
  text = "playthrough on the memory card: " + CardLabel();
  if (!sLoadedRandomizer.empty()) text += "; randomizer this run: " + sLoadedRandomizer;
  if (!xd::pt::RandomizerFixFrom().empty()) text += "; XG TM / tutor fix at this start (code was " + xd::pt::RandomizerFixFrom() + ")";
  return text.c_str();
}

extern "C" size_t PortXD_PlaythroughStemCopy(char* out, size_t size) {
  if (size == 0) return 0;
  out[0] = 0;
  if (!sCardId.found) return 0;
  const std::string stem = xp::SetupFileFor(sCardId).stem().string();
  std::snprintf(out, size, "%s", stem.c_str());
  return std::strlen(out);
}

const char* PortXD_PlaythroughReport(void) {
  sReport.clear();
  switch (sChosen) {
  case Chosen::NewGame:
    sReport = "playthrough: " + ep::Label(sCurrent) + " (new game at game frame " + std::to_string(sChosenFrame) + ")";
    break;
  case Chosen::Continue:
    sReport = "playthrough: " + (sCurrentUnknown ? ep::UnknownLabel() : ep::Label(sCurrent)) + " (continued at game frame " +
              std::to_string(sChosenFrame) + ")";
    break;
  default: sReport = "playthrough: not chosen yet; on the memory card: " + CardLabel(); break;
  }
  return sReport.c_str();
}

void PortXD_PlaythroughSaveWritten(const uint8_t* file, size_t size) {
  const xp::SaveId id = xp::SaveIdOf(std::vector<uint8_t>(file, file + size));
  if (!id.found) return;
  xd::speedrun::SaveWritten();
  xd::autosave::SaveWritten();
  if (sPending && id.key != sKeyAtNewGame) {
    sPendingSetup.trainer = id.trainer;
    sPendingSetup.trainerId = id.trainerId;
    sPendingSetup.secretId = id.secretId;
    const fs::path f = xp::SetupFileFor(id);
    sPendingSetup.extRequired = xd::saveext::RequiredNow();
    sPendingSetup.battlesWonKept = xd::battles::Complete();
    sPendingSetup.battlesWon = xd::battles::List();
    if (xd::pokedex::Enabled()) {
      xd::pokedex::RefreshPlayer();
      sPendingSetup.dexKept = true;
      sPendingSetup.dexCaught = xd::pokedex::CaughtText();
      sPendingSetup.dexShiny = xd::pokedex::ShinyText();
      std::fprintf(stderr, "[playthrough] Pokedex caught list kept with the new save: %s\n", sPendingSetup.dexCaught.c_str());
    }
    sPendingSetup.modData = xd::scriptext::ExportValues();
    sPendingSetup.speedrun = xd::speedrun::TimerState();
    sPendingSetup.stats = xd::speedrun::StatsState();
    if (WriteSetup(f, sPendingSetup)) {
      PendingSetupKept(f);
    } else {
      SetupWriteFailed(f);
    }
  } else if (!sPending && id.key != sBootKey && (!sScreen || (sChosen != Chosen::Continue && !EnvIs("XD_NO_LATE_NEWGAME", "1")))) {
    const fs::path f = xp::SetupFileFor(id);
    std::error_code ec;
    if (!fs::exists(f, ec)) {
      std::vector<std::string> runOptions = xd::shiny::Active();
      for (const std::string& o : xd::expshare::TestSwitch()) runOptions.push_back(o);
      for (const std::string& o : xd::pt::CurrentOptions()) runOptions.push_back(o);
      const bool restartSetup = sScreen && sRestarted;
      if (sScreen) {
        std::fprintf(stderr, "[playthrough] WARNING: a new save (%s) with no New Game setup begun in a run with the setup screen: its setup file is "
                             "made from %s\n", id.trainer.c_str(), restartSetup ? "the setup this run was started for" : "what this run loaded");
      }
      if (restartSetup) {
        for (const std::string& o : sRestartSetup.options) {
          if (std::find(runOptions.begin(), runOptions.end(), o) == runOptions.end()) runOptions.push_back(o);
        }
      }
      ep::Setup s = xd::pt::SetupOf(restartSetup ? sRestartSetup.engine : EngineNow(), {}, sLoadedRandomizer,
                                    restartSetup ? sRestartSetup.challenges : xd::challenges::TestSwitch(), runOptions);
      if (restartSetup && sRestartSetup.rules.present) s.rules = sRestartSetup.rules;
      s.moreShadows = sLoadedMoreShadows;
      s.mods = sLoaded;
      s.roomRecipes = CurrentRoomRecipes();
      s.addedRows = CurrentAddedRows();
      s.trainer = id.trainer;
      s.trainerId = id.trainerId;
      s.secretId = id.secretId;
      s.chosenBy = "run";
      MergeCheats(s);
      xd::battles::Set(xd::battles::SinceStart(), true, "a new game's first save");
      s.battlesWonKept = true;
      s.battlesWon = xd::battles::List();
      if (xd::pokedex::Enabled()) {
        xd::pokedex::RefreshPlayer();
        s.dexKept = true;
        s.dexCaught = xd::pokedex::CaughtText();
        s.dexShiny = xd::pokedex::ShinyText();
        std::fprintf(stderr, "[playthrough] Pokedex caught list kept with the new save: %s\n", s.dexCaught.c_str());
      }
      s.modData = xd::scriptext::ExportValues();
      s.speedrun = xd::speedrun::TimerState();
      s.stats = xd::speedrun::StatsState();
      if (WriteSetup(f, s)) {
        std::fprintf(stderr, "[playthrough] a new game's first save (no setup screen this run): setup kept next to it: %ls\n",
                     f.wstring().c_str());
        Note("setup kept for " + id.trainer + " (new game, no setup screen): " + ep::Label(s));
        sCardSetup = s;
        sCardState = CardState::Setup;
        if (sChosen == Chosen::None) {
          sChosen = Chosen::NewGame;
          sCurrent = s;
        }
      } else {
        std::fprintf(stderr, "[playthrough] could not write %ls\n", f.wstring().c_str());
        if (sScreen) {
          sPending = true;
          sPendingSetup = s;
          SetupWriteFailed(f);
        }
      }
    }
  }
  if (sCardState == CardState::Setup && xd::saveext::RequiredNow() != sCardSetup.extRequired) {
    sCardSetup.extRequired = xd::saveext::RequiredNow();
    if (!WriteSetup(xp::SetupFileFor(id), sCardSetup)) {
      std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(id).wstring().c_str());
    }
  }
  if (sCardState == CardState::Setup) {
    const std::vector<std::string> log = xd::challenges::TakeLog();
    const std::vector<std::string> state = xd::challenges::AnyActive() ? xd::challenges::State() : sCardSetup.challengeState;
    if (!log.empty() || state != sCardSetup.challengeState) {
      for (const std::string& e : log) sCardSetup.challengeLog.push_back(ep::Now() + ": " + e);
      sCardSetup.challengeState = state;
      if (!WriteSetup(xp::SetupFileFor(id), sCardSetup)) {
        std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(id).wstring().c_str());
      }
      if (sChosen != Chosen::None && !sCurrentUnknown) {
        sCurrent.challengeLog = sCardSetup.challengeLog;
        sCurrent.challengeState = sCardSetup.challengeState;
      }
      std::fprintf(stderr, "[playthrough] challenge log kept with the save: %zu new line(s); challenge state: %zu line(s)%s\n",
                   log.size(), state.size(), sCardSetup.Failed() ? "; the run is marked as failed" : "");
    }
  }
  if (sCardState == CardState::Setup && sCardSetup.battlesWonKept && xd::battles::Complete() &&
      xd::battles::List() != sCardSetup.battlesWon) {
    sCardSetup.battlesWon = xd::battles::List();
    if (!WriteSetup(xp::SetupFileFor(id), sCardSetup)) {
      std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(id).wstring().c_str());
    }
    if (sChosen != Chosen::None && !sCurrentUnknown) sCurrent.battlesWon = sCardSetup.battlesWon;
    std::fprintf(stderr, "[playthrough] battles won kept with the save: %zu\n", sCardSetup.battlesWon.size());
  }
  if (sCardState == CardState::Setup && xd::pokedex::Enabled()) {
    xd::pokedex::RefreshPlayer();
    if (!sCardSetup.dexKept || xd::pokedex::CaughtText() != sCardSetup.dexCaught || xd::pokedex::ShinyText() != sCardSetup.dexShiny) {
      sCardSetup.dexKept = true;
      sCardSetup.dexCaught = xd::pokedex::CaughtText();
      sCardSetup.dexShiny = xd::pokedex::ShinyText();
      std::fprintf(stderr, "[playthrough] Pokedex caught list kept with the save: %s\n", sCardSetup.dexCaught.c_str());
      if (!WriteSetup(xp::SetupFileFor(id), sCardSetup)) {
        std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(id).wstring().c_str());
      }
      if (sChosen != Chosen::None && !sCurrentUnknown) {
        sCurrent.dexKept = true;
        sCurrent.dexCaught = sCardSetup.dexCaught;
        sCurrent.dexShiny = sCardSetup.dexShiny;
      }
    }
  }
  if (sCardState == CardState::Setup && xd::pokedex::Enabled() && xd::pokedex::LookPinsChanged()) {
    {
      engine::rulesets::Choice c = xd::rulesets::ChoiceOf(sCardSetup);
      c.looks.overrides = xd::pokedex::LookPins();
      c.present = true;
      sCardSetup.rules = c;
    }
    xd::pokedex::ClearLookPinsChanged();
    std::fprintf(stderr, "[playthrough] Looks pins kept with this save: %zu\n", sCardSetup.rules.looks.overrides.size());
    if (!WriteSetup(xp::SetupFileFor(id), sCardSetup)) {
      std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(id).wstring().c_str());
    }
    if (sChosen != Chosen::None && !sCurrentUnknown) sCurrent.rules = sCardSetup.rules;
  }
  if (sCardState == CardState::Setup && xd::scriptext::ValuesChanged(sCardSetup.modData)) {
    sCardSetup.modData = xd::scriptext::ExportValues();
    if (!WriteSetup(xp::SetupFileFor(id), sCardSetup)) {
      std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(id).wstring().c_str());
    } else {
      xd::scriptext::Values().MarkSaved();
      std::fprintf(stderr, "[playthrough] the numbers script mods keep were written next to the save: %zu mod(s)\n", sCardSetup.modData.size());
    }
    if (sChosen != Chosen::None && !sCurrentUnknown) sCurrent.modData = sCardSetup.modData;
  }
  if (sCardState == CardState::Setup && xd::speedrun::PlaythroughChosen()) {
    sCardSetup.speedrun = xd::speedrun::TimerState();
    sCardSetup.stats = xd::speedrun::StatsState();
    if (sCardSetup.speedrun.present || sCardSetup.stats.kept) {
      if (!WriteSetup(xp::SetupFileFor(id), sCardSetup)) {
        std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(id).wstring().c_str());
      } else if (sCardSetup.speedrun.present) {
        std::fprintf(stderr, "[playthrough] timer kept with the save: real time %u ms, loads %u ms, %zu split(s)\n",
                     sCardSetup.speedrun.rtaMs, sCardSetup.speedrun.loadMs, sCardSetup.speedrun.splits.size());
      }
    }
    if (sChosen != Chosen::None && !sCurrentUnknown) {
      sCurrent.speedrun = sCardSetup.speedrun;
      sCurrent.stats = sCardSetup.stats;
    }
  }
  sCardId = id;
  sTablesDue = true;
  xd::picker::ThumbnailAfterSave(xp::SetupFolder() / (id.key + ".png"));
}

void PortXD_PlaythroughFrame(void) {
  if (sTablesDue && sCardState == CardState::Setup && sCardId.found && !sRestartNow && xd::speedrun::MapStarted()) {
    sTablesDue = false;
    const char* off = std::getenv("XD_TABLES_FILE");
    if (off == nullptr || std::strcmp(off, "0") != 0) {
      ep::Setup stamped = sCardSetup;
      xd::rulesets::Stamp(stamped);
      xd::tablesfile::Write(xp::SetupFolder() / (sCardId.key + ".tables"), ep::TablesStamp(stamped));
    }
  }
  RetrySetupWrite();
  xd::picker::ThumbnailFrame();
  xd::discord::Frame();
  xd::stream::Frame();
  xd::battles::Frame();
  xd::autosave::Frame();
  xd::pt::LateContinueNet();
  xd::pokedex::CheckAgainstSave();
  if (!xd::speedrun::PlaythroughChosen() && xd::speedrun::MapStarted()) {
    if (sCardState == CardState::NoSave) {
      xd::speedrun::NewGame(xd::speedrun::NewGameDefault());
    } else {
      xd::speedrun::Continue(sCardState == CardState::Setup ? sCardSetup : ep::Setup{}, sCardId.key, sCardState == CardState::Setup);
    }
  }
  xd::speedrun::SetEngine(sChosen != Chosen::None && !sCurrentUnknown && !sCurrent.PureFaithful());
  {
    const char* req = std::getenv("XD_REQUIRE_ORIGINAL");
    const bool plain = es::Global().CurrentPreset() == es::Preset::Original || (req != nullptr && std::strcmp(req, "1") == 0) ||
                       (sChosen != Chosen::None && !sCurrentUnknown && sCurrent.PureFaithful());
    PortAudio_SetPeakLimiter(plain ? 0 : 1);
  }
  xd::speedrun::Frame();
  xd::modmode::Frame();
  xd::challenges::Frame();
  xd::mail::Frame();
  xd::forms::PlateFrame();
  xd::forms::MoveFrame();
  if (sRestartNow) {
    const bool stop = EnvIs("XD_TEST_RESTART_STOP", "1");
    if (stop) std::fprintf(stderr, "[playthrough] XD_TEST_RESTART_STOP: ending instead of starting the game again (exit at field %u)\n", PortInput_ScriptNow());
    OSResetSystem(stop ? 2 : 0, 0, 0);
  }
  if (!sNotesLater.empty()) {
    const std::vector<std::string> notes = std::move(sNotesLater);
    sNotesLater.clear();
    for (const std::string& n : notes) Note(n);
  }
  static bool read = false;
  if (!read) {
    read = true;
    uint32_t frame = 0;
    for (size_t i = 0; const char* list = PortInput_ReplaySettingsAt(i, &frame); i++) sReplaySettings.emplace_back(frame, list);
    if (!sReplaySettings.empty()) std::fprintf(stderr, "[playthrough] replaying %zu settings changes\n", sReplaySettings.size());
  }
  while (sReplayNext < sReplaySettings.size()) {
    const uint32_t at = PortInput_ReplayRecordedFrame();
    if (at == UINT32_MAX || at < sReplaySettings[sReplayNext].first) break;
    const auto& [frame, recorded] = sReplaySettings[sReplayNext++];
    std::string list = recorded;
    static const bool video = [] {
      const char* e = std::getenv("XD_REPLAY_VIDEO_SETTINGS");
      return e == nullptr || e[0] != '0';
    }();
    if (!video) {
      list.clear();
      for (size_t from = 0; from <= recorded.size();) {
        size_t end = recorded.find(';', from);
        if (end == std::string::npos) end = recorded.size();
        std::string item = recorded.substr(from, end - from);
        const size_t first = item.find_first_not_of(' ');
        if (first != std::string::npos && item.compare(first, 6, "video.") != 0) list += (list.empty() ? "" : ";") + item;
        from = end + 1;
      }
    }
    const int bad = es::Global().ApplyOverrides(list);
    std::fprintf(stderr, "[playthrough] replay: recorded frame %u (game frame %u here): settings %s%s\n", frame,
                 PortVI_GetFlipCount(), list.c_str(), bad ? " (some refused)" : "");
  }
}

void PortXD_PlaythroughCheatsChanged(void) {
  if (sCardState != CardState::Setup || !sCardId.found) return;
  if (!WriteSetup(xp::SetupFileFor(sCardId), sCardSetup)) {
    std::fprintf(stderr, "[playthrough] could not write %ls\n", xp::SetupFileFor(sCardId).wstring().c_str());
  }
}

}
