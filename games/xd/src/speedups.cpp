#include "i18n.h"
#include <port_speedups.h>
#include <settings.h>

#include <cstdint>
#include <cstdio>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <port_seh.h>
#else
#include <port_win_compat.h>
#endif

extern "C" {
uint32_t timeGetLastFrameTime(void);
void spriteSetEnv(int32_t layer);
uint8_t fightIsFight(void);
uint16_t wazaSequenceSysGetActiveWazaNum(void);
uint8_t GSgfxVideoGetLockFrameActive(void);
int32_t GSgfxVideoGetLockFrameRate(void);
uint8_t GSgfxVideoGetXFBCount(void);
void PortVI_SetFramePeriodQuery(int (*query)(void));
int floorGetFloorState(void);
int32_t GSfloorGetCurrent(void);
uint16_t PortInput_DeliveredButtons(int port);
void PortVideo_Notice(const char* text, double seconds);
}

namespace {

namespace es = engine::settings;
using engine::i18n::Tr;

constexpr uint32_t kInstant = 500;

struct TextSpeed {
  bool ready = false;
  es::EnumSetting setting;
  int32_t x2 = -1, x3 = -1, instant = -1;
} sText;

bool sPrinterNext = false;

uint32_t TextMultiplier() {
  if (!sText.ready) {
    sText.ready = true;
    const es::Registry& r = es::Global();
    sText.setting = r.Enum("gameplay.text_speed");
    sText.x2 = r.ChoiceIndex("gameplay.text_speed", "2x");
    sText.x3 = r.ChoiceIndex("gameplay.text_speed", "3x");
    sText.instant = r.ChoiceIndex("gameplay.text_speed", "instant");
  }
  if (!sText.setting.Valid()) return 1;
  const int32_t v = sText.setting.Get();
  return v == sText.x2 ? 2 : v == sText.x3 ? 3 : v == sText.instant ? kInstant : 1;
}

int SafeBattleAnimation() {
  PORT_SEH_TRY {
    return fightIsFight() != 0 && wazaSequenceSysGetActiveWazaNum() > 0 ? 1 : 0;
  } PORT_SEH_EXCEPT {
    return 0;
  }
}

int SafeFloorState() {
  PORT_SEH_TRY {
    return floorGetFloorState();
  } PORT_SEH_EXCEPT {
    return -1;
  }
}

uint64_t sLoadFrames = 0;

int FramePeriod() {
  if (GSgfxVideoGetXFBCount() < 2 || GSgfxVideoGetLockFrameActive() != 1) return 0;
  const int state = SafeFloorState();
  if (state != 4 && state != 5) {
    if (++sLoadFrames == 1 || sLoadFrames % 2000 == 0)
      std::fprintf(stderr, "[speedups] sped-up clock during a load (floor state %d): %llu frame(s) measured whole so far (game time)\n", state,
                   static_cast<unsigned long long>(sLoadFrames));
    return 0;
  }
  const int32_t rate = GSgfxVideoGetLockFrameRate();
  return rate >= 0 && rate < 60 ? rate + 1 : 0;
}

struct BattleAnims {
  bool ready = false;
  es::BoolSetting setting;
} sAnims;

}

extern "C" {

void PortXD_MsgSpriteSetEnv(int32_t layer) {
  sPrinterNext = true;
  spriteSetEnv(layer);
}

uint32_t PortXD_MsgFrameTime(void) {
  const uint32_t frames = timeGetLastFrameTime();
  if (!sPrinterNext) {
    return frames;
  }
  sPrinterNext = false;
  const uint32_t m = TextMultiplier();
  if (m == 1) {
    return frames;
  }
  static uint32_t sNoted = 0;
  if (sNoted != m) {
    sNoted = m;
    PortSpeedups_Used(m == 2 ? "text speed 2x" : m == 3 ? "text speed 3x" : "text speed instant");
  }
  return (frames == 0 ? 1 : frames) * m;
}

int32_t SafeFloorNumber() {
  PORT_SEH_TRY {
    return GSfloorGetCurrent();
  } PORT_SEH_EXCEPT {
    return -1;
  }
}

bool OpeningSkipWants() {
  static es::BoolSetting sSetting;
  static bool sReady = false;
  static int32_t sLastFloor = -2;
  static uint32_t sHeld = 0;
  static bool sNoted = false;
  if (!sReady) {
    sReady = true;
    sSetting = es::Global().Bool("gameplay.skip_opening");
  }
  if (!sSetting.Get()) return false;
  const int32_t floor = SafeFloorNumber();
  if (floor != 0xB6) {
    sLastFloor = floor;
    sHeld = 0;
    return false;
  }
  if (sLastFloor != 0xB6) {
    sLastFloor = 0xB6;
    sNoted = false;
    PortVideo_Notice(Tr("Hold START to speed through this scene"), 7.0);
  }
  if (PortInput_DeliveredButtons(0) & 0x1000) {
    if (sHeld < 100000) sHeld++;
  } else {
    sHeld = 0;
  }
  const bool fast = sHeld >= 60;
  if (fast && !sNoted) {
    sNoted = true;
    PortSpeedups_Used("opening sped up with START");
    std::fprintf(stderr, "[speedups] opening scene: START held, fast-forward on\n");
  }
  return fast;
}

void PortXD_SpeedupsFrame(void) {
  if (!sAnims.ready) {
    sAnims.ready = true;
    sAnims.setting = es::Global().Bool("gameplay.fast_battle_animations");
    PortVI_SetFramePeriodQuery(FramePeriod);
  }
  const bool anim = sAnims.setting.Get() && SafeBattleAnimation() != 0;
  PortSpeedups_Frame(anim || OpeningSkipWants());
}

}
