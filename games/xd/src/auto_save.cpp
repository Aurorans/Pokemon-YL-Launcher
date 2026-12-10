#include "xd_auto_save.h"

#include "i18n.h"
#include "online_battle.h"
#include "xd_speedrun.h"
#include "xd_test_run.h"

#include <settings.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>

extern "C" {
#ifdef XD_HAVE_FIELD_MENU_FREE
extern int32_t (*PortXD_FieldMenuFree)(void);
#else
int32_t PortXD_RealHeroMoveMain(void);
#endif
void heroMoveInitEvent(void);
void heroMoveTermEvent(void);
uint8_t gimmickBoxIsGimmickMoving(void);
uint8_t peopleCheckFlag(uint32_t group, uint32_t id, uint32_t flag);
uint32_t GSinputButtonsPressed(int32_t pad);
uint32_t GSinputButtonsChanged(int32_t pad);
int8_t GSinputGetLeftStickXData(int32_t pad, int32_t mode);
int8_t GSinputGetLeftStickYData(int32_t pad, int32_t mode);
uint8_t fightIsFight(void);
int floorGetFloorState(void);
int32_t GSfloorGetCurrent(void);
uint32_t floorGetNextFloorID(void);
uint32_t gamedatasaveGetStatus(void* save, int32_t kind);
void gamedatasaveSetStatus(void* save, uint32_t kind, uint32_t value);
uint32_t memcardTaskCall(int32_t kind, int32_t type, int32_t arg);
double pokecoloGetPlayTime(void);
int32_t pokecoloGetRomVersion(void);
uint32_t GSflagGet(uint32_t id);
int8_t fadeCheck(int32_t wait);
uint8_t menuFieldIsOpen(void);
void floorFieldCameraPause(void);
void floorFieldCameraUnpause(void);
void GSmodelAllPauseAnimation(void);
void GSmodelAllUnpauseAnimation(void);
void* fightEncountDataBiosGetPtr(uint16_t id);
uint8_t fightEncountDataBiosGetTrainer(void* data);
int32_t winMsgOpen(int8_t type, intptr_t msg, bool a, bool b);
void winMsgClose(bool flag);
int8_t menuSubOpenYesNo(uint8_t type, int16_t x, int16_t y, int32_t initial);
void GSsndPlay(int32_t id, int32_t a, int32_t b);
void PortCARD_SetForceInstant(int on);
void PortCardBackup_SetAuto(int on);
void PortInput_PlaythroughNote(const char* what);
uint32_t PortVI_GetFlipCount(void);
}

namespace es = engine::settings;
using engine::i18n::Tr;

namespace {

constexpr double kNewPlaceGap = 120.0;
constexpr double kStillWait = 30.0;
constexpr int kFailLimit = 2;

bool EnvIs(const char* name, const char* value) {
  const char* v = std::getenv(name);
  return v != nullptr && std::strcmp(v, value) == 0;
}
bool Log() {
  static const bool on = std::getenv("XD_AUTO_SAVE_LOG") != nullptr;
  return on;
}

int32_t IntSetting(const char* id, int32_t fallback) {
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find(id);
  return i == es::kNoSetting ? fallback : reg.ValueOf(i).i;
}

bool sInMain = false;
std::thread::id sMainThread;
int sStep = 0;

double sLastSave = -1.0;
double sLastPlay = -1.0;
int32_t sPlaceFloor = -1;
double sPlaceAt = -1.0;
bool sDueNewPlace = false, sDueCatch = false, sDueBattle = false;
double sDueSince = -1.0;
int sFails = 0;
bool sResting = false;
bool sSaving = false;
int sAsked = 0;
std::string sLastAsk;
bool sNoted = false;

std::mutex sBadgeLock;
xd::autosave::Badge sBadge = xd::autosave::Badge::None;
std::string sBadgeText;
double sBadgeAt = 0.0;
double sSavingAt = -1e9;
std::atomic<bool> sBadgeWanted{false};
constexpr double kMinSaving = 1.0;

std::atomic<uint64_t> sBadgeTicks{0};
double BadgeClockNow() {
  static const bool refresh = EnvIs("XD_AUTO_SAVE_BADGE_CLOCK", "refresh") && xd::TestRun();
  if (refresh) return static_cast<double>(sBadgeTicks.load()) / 60.0;
  static const auto t0 = std::chrono::steady_clock::now();
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

void SetBadge(xd::autosave::Badge b, const std::string& text) {
  std::lock_guard<std::mutex> lock(sBadgeLock);
  sBadge = b;
  sBadgeText = text;
  sBadgeAt = BadgeClockNow();
  if (b == xd::autosave::Badge::Saving) sSavingAt = sBadgeAt;
}

double TestSeconds(const char* name, double normal) {
  if (!EnvIs("XD_AUTO_SAVE_TEST", "1")) return normal;
  const char* v = std::getenv(name);
  return v != nullptr && v[0] != '\0' ? std::atof(v) : normal;
}

bool Due(double now, const char*& why) {
  why = nullptr;
  if (sDueCatch) why = "catch";
  else if (sDueBattle) why = "battle";
  else if (sDueNewPlace) why = "new place";
  else {
    const int32_t every = IntSetting("gameplay.auto_save_every", 0);
    if (every > 0 && sLastSave >= 0.0 && now - sLastSave >= TestSeconds("XD_AUTO_SAVE_EVERY_SECONDS", every * 60.0)) why = "play time";
  }
  return why != nullptr;
}

void ClearDue() {
  sDueNewPlace = sDueCatch = sDueBattle = false;
  sDueSince = -1.0;
}

bool SaveNow(const char* why) {
  if (fadeCheck(0) != 0) return false;
  std::fprintf(stderr, "[auto save] saving (%s) at game frame %u, play time %.0f s, floor 0x%x, in battle %d, field menu %d\n", why, PortVI_GetFlipCount(),
               pokecoloGetPlayTime(), static_cast<unsigned>(GSfloorGetCurrent()), fightIsFight() != 0 ? 1 : 0, menuFieldIsOpen() != 0 ? 1 : 0);
  SetBadge(xd::autosave::Badge::Saving, Tr("Saving"));
  heroMoveInitEvent();
  floorFieldCameraPause();
  GSmodelAllPauseAnimation();
  PortCARD_SetForceInstant(1);
  PortCardBackup_SetAuto(1);
  sSaving = true;
  sAsked = 0;
  sLastAsk.clear();
  const auto t0 = std::chrono::steady_clock::now();
  gamedatasaveSetStatus(nullptr, 5, floorGetNextFloorID());
  const uint32_t result = memcardTaskCall(4, 2, 0);
  const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  sSaving = false;
  PortCardBackup_SetAuto(0);
  PortCARD_SetForceInstant(0);
  GSmodelAllUnpauseAnimation();
  floorFieldCameraUnpause();
  heroMoveTermEvent();
  char note[160];
  if (result == 4 && sAsked == 0) {
    sFails = 0;
    SetBadge(xd::autosave::Badge::Saved, Tr("Saved"));
    std::snprintf(note, sizeof note, "auto save: saved (%s), %.0f ms", why, ms);
  } else {
    sFails++;
    const char* reason = sAsked != 0 ? Tr("the memory card needs your answer (save from the menu)") : Tr("memory card error");
    char text[256];
    std::snprintf(text, sizeof text, Tr("Not saved: %s"), reason);
    std::string shown = text;
    if (sFails >= kFailLimit) shown += std::string(". ") + Tr("Auto save rests until the game is started again.");
    SetBadge(xd::autosave::Badge::NotSaved, shown);
    std::snprintf(note, sizeof note, "auto save: NOT saved (%s): card job result %u, %d question(s) answered No%s%s", why, result, sAsked,
                  sLastAsk.empty() ? "" : ", message ", sLastAsk.c_str());
    if (sFails >= kFailLimit) {
      sResting = true;
      std::fprintf(stderr, "[auto save] %d failures in a row: resting until the game is started again\n", sFails);
    }
  }
  std::fprintf(stderr, "[auto save] %s\n", note + 11);
  PortInput_PlaythroughNote(note);
  ClearDue();
  if (result != 4) sLastSave = pokecoloGetPlayTime();
  return true;
}

bool FreeMoment() {
  std::string why;
  if (sSaving || !xd::autosave::Enabled(&why)) return false;
  const int32_t floor = GSfloorGetCurrent();
  const double now = pokecoloGetPlayTime();
  if (sPlaceFloor != floor) {
    if (sPlaceFloor >= 0 && IntSetting("gameplay.auto_save_new_place", 0) != 0 && (sLastSave < 0.0 || now - sLastSave >= TestSeconds("XD_AUTO_SAVE_GAP_SECONDS", kNewPlaceGap))) {
      sDueNewPlace = true;
    }
    sPlaceFloor = floor;
    sPlaceAt = now;
  }
  if (sDueNewPlace && now - sPlaceAt < 1.0 && !sDueCatch && !sDueBattle) return false;
  const char* trigger = nullptr;
  if (!Due(now, trigger)) return false;
  if (sDueSince < 0.0) sDueSince = now;
  if (fightIsFight() != 0 || floorGetFloorState() == 0 || menuFieldIsOpen() != 0) return false;
  if (pokecoloGetRomVersion() == 1 || GSflagGet(0x3DE) == 0) return false;
  if (gamedatasaveGetStatus(nullptr, 4) == 0) return false;
  const bool held = GSinputButtonsPressed(1) != 0 || GSinputGetLeftStickXData(1, 1) != 0 || GSinputGetLeftStickYData(1, 1) != 0;
  if (held && now - sDueSince < kStillWait) return false;
  return SaveNow(trigger);
}

#ifdef XD_HAVE_FIELD_MENU_FREE
int32_t FieldMenuFree(void) { return FreeMoment() ? 1 : 0; }
struct Install {
  Install() { PortXD_FieldMenuFree = &FieldMenuFree; }
} sInstall;
#endif

}

namespace xd::autosave {

bool Enabled(std::string* why) {
  const auto no = [&](const char* w) {
    if (why != nullptr) *why = w;
    return false;
  };
  if (IntSetting("gameplay.auto_save", 0) == 0) return no("off");
  const es::Registry& reg = es::Global();
  if (reg.IsOriginal()) return no("Original");
  if (EnvIs("XD_REQUIRE_ORIGINAL", "1")) return no("Original");
  if (xd::TestRun() && !EnvIs("XD_AUTO_SAVE_TEST", "1")) {
    const char* replay = std::getenv("XD_REPLAY");
    if (replay == nullptr || replay[0] == '\0') return no("test run");
  }
  if (sResting) return no("resting after failures");
  if (xd::speedrun::Active()) return no("speedrun timer");
  if (xd::online::Active()) return no("online");
  return true;
}

void BadgeTest() {
  static size_t next = 0;
  const char* v = std::getenv("XD_AUTO_SAVE_BADGE_TEST");
  if (v == nullptr || !xd::TestRun()) return;
  const char* at = v;
  for (size_t i = 0; i < next && at != nullptr; i++) {
    at = std::strchr(at, ',');
    if (at != nullptr) at++;
  }
  if (at == nullptr || *at == '\0') return;
  unsigned frame = 0;
  char kind[16] = {};
  if (std::sscanf(at, "%u:%15[a-z]", &frame, kind) != 2 || PortVI_GetFlipCount() < frame) return;
  next++;
  const std::string k = kind;
  if (k == "saved") SetBadge(xd::autosave::Badge::Saved, Tr("Saved"));
  else if (k == "notsaved") {
    char text[256];
    std::snprintf(text, sizeof text, Tr("Not saved: %s"), Tr("the memory card needs your answer (save from the menu)"));
    SetBadge(xd::autosave::Badge::NotSaved, text);
  }
  else SetBadge(xd::autosave::Badge::Saving, Tr("Saving"));
}

void Frame() {
  BadgeTest();
  const double now = pokecoloGetPlayTime();
  if (sLastPlay >= 0.0 && (now + 1.0 < sLastPlay || now > sLastPlay + 5.0)) {
    sLastSave = -1.0;
    sPlaceFloor = -1;
    ClearDue();
  }
  sLastPlay = now;
  std::string why;
  const bool on = Enabled(&why);
  sBadgeWanted.store(on || std::getenv("XD_AUTO_SAVE_BADGE_TEST") != nullptr);
  if (on && !sNoted) {
    sNoted = true;
    char note[160];
    std::snprintf(note, sizeof note, "auto save on: new place %d, every %d min, catch %d, battles %d", IntSetting("gameplay.auto_save_new_place", 0),
                  IntSetting("gameplay.auto_save_every", 0), IntSetting("gameplay.auto_save_catch", 0), IntSetting("gameplay.auto_save_battles", 0));
    PortInput_PlaythroughNote(note);
  }
  if (!on) return;
  if (sLastSave < 0.0 && now > 0.0 && gamedatasaveGetStatus(nullptr, 4) != 0) sLastSave = now;
}

void BattleEnded(unsigned battle) {
  if (!Enabled()) return;
  const int32_t mode = IntSetting("gameplay.auto_save_battles", 0);
  if (mode == 0) return;
  if (mode == 1) {
    void* d = battle != 0 ? fightEncountDataBiosGetPtr(static_cast<uint16_t>(battle)) : nullptr;
    if (d == nullptr || fightEncountDataBiosGetTrainer(d) == 0) return;
  }
  sDueBattle = true;
  if (Log()) std::fprintf(stderr, "[auto save] battle %u over: due\n", battle);
}

void SaveWritten() {
  sLastSave = pokecoloGetPlayTime();
  if (!sSaving) ClearDue();
}

Badge BadgeNow(std::string& text, float& alpha, float& age) {
  std::lock_guard<std::mutex> lock(sBadgeLock);
  if (sBadge == Badge::None) return Badge::None;
  const double now = BadgeClockNow();
  const double holdEnd = sSavingAt + kMinSaving;
  if (sBadge != Badge::Saving && sBadgeAt < holdEnd && sBadgeAt - sSavingAt < kMinSaving + 0.5 && now < holdEnd) {
    alpha = 1.f;
    age = static_cast<float>(now - sSavingAt);
    text = Tr("Saving");
    return Badge::Saving;
  }
  const double since = sBadge != Badge::Saving && sBadgeAt < holdEnd && sBadgeAt - sSavingAt < kMinSaving + 0.5 ? holdEnd : sBadgeAt;
  age = static_cast<float>(now - since);
  const float shown = sBadge == Badge::Saving ? 1e9f : sBadge == Badge::Saved ? 2.f : 4.f;
  const float fade = 0.4f;
  if (age > shown + fade) {
    sBadge = Badge::None;
    return Badge::None;
  }
  alpha = age > shown ? 1.f - (age - shown) / fade : 1.f;
  text = sBadgeText;
  return sBadge;
}

Badge BadgeNow(std::string& text, float& alpha) {
  float age = 0.f;
  return BadgeNow(text, alpha, age);
}

void BadgeTick() { sBadgeTicks.fetch_add(1); }
float BadgeClock() { return static_cast<float>(BadgeClockNow()); }
bool BadgeWanted() { return sBadgeWanted.load(); }

}

extern "C" {

void PortXD_AutoSaveCaught(void) {
  if (!xd::autosave::Enabled() || IntSetting("gameplay.auto_save_catch", 0) == 0) return;
  sDueCatch = true;
  if (Log()) std::fprintf(stderr, "[auto save] a Pokemon was caught: due\n");
}

#ifndef XD_HAVE_FIELD_MENU_FREE
int32_t heroMoveMain(void) {
  const bool outer = !sInMain;
  if (outer) sMainThread = std::this_thread::get_id();
  sInMain = true;
  sStep = 0;
  const int32_t r = PortXD_RealHeroMoveMain();
  if (outer) sInMain = false;
  sStep = 0;
  return r;
}
uint8_t PortXD_HeroGimmickMoving(void) {
  const uint8_t r = gimmickBoxIsGimmickMoving();
  sStep = r == 0 ? 1 : 0;
  return r;
}
uint8_t PortXD_HeroPeopleCheckFlag(uint32_t group, uint32_t id, uint32_t flag) {
  const uint8_t r = peopleCheckFlag(group, id, flag);
  sStep = sStep == 1 && r == 0 && flag == 0x80000000u ? 2 : 0;
  return r;
}
uint32_t PortXD_HeroButtonsPressed(int32_t pad) {
  const bool free = sInMain && sStep == 2 && pad == 1 && !sSaving && std::this_thread::get_id() == sMainThread;
  sStep = 0;
  if (free) {
    const bool start = (GSinputButtonsPressed(1) & GSinputButtonsChanged(1) & 0x1C00) != 0;
    if (!start) FreeMoment();
  }
  return GSinputButtonsPressed(pad);
}
#endif

int32_t PortXD_CardWinMsgOpen(int8_t type, intptr_t msg, bool a, bool b) {
  if (sSaving) {
    if (Log()) std::fprintf(stderr, "[auto save] card message 0x%llx not shown\n", static_cast<unsigned long long>(msg));
    char id[24];
    std::snprintf(id, sizeof id, "0x%llx", static_cast<unsigned long long>(msg));
    sLastAsk = id;
    return 0;
  }
  return winMsgOpen(type, msg, a, b);
}
void PortXD_CardWinMsgClose(bool flag) {
  if (!sSaving) winMsgClose(flag);
}
int8_t PortXD_CardYesNo(uint8_t type, int16_t x, int16_t y, int32_t initial) {
  if (sSaving) {
    sAsked++;
    return 1;
  }
  return menuSubOpenYesNo(type, x, y, initial);
}
void PortXD_CardSndPlay(int32_t id, int32_t a, int32_t b) {
  if (!sSaving) GSsndPlay(id, a, b);
}

}
