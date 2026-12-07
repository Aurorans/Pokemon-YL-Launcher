#include <port_pointer_awake.h>
#include <port_freeze.h>
#include <port_menu.h>

#include <aurora/input.hpp>

#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace {

constexpr uint64_t kFrozenSleepMs = 10ull * 60ull * 1000ull;

aurora::input::LayerId sLayer = aurora::input::kInvalidLayerId;
bool sFrozen = false;
uint64_t sFrozenSince = 0;
bool sSaverAllowed = false;

bool Paused() { return PortMenu_Active() || PortMenu_Pending() || PortFreeze_Active(); }

aurora::input::PointerMode WantedPointer(void*) {
  return Paused() ? aurora::input::PointerMode::Visible : aurora::input::PointerMode::AutoHide;
}

}

extern "C" void PortPointerAwake_Init(void) {
  if (sLayer != aurora::input::kInvalidLayerId) return;
  sLayer = aurora::input::register_layer({
      .label = "port.pointer",
      .priority = aurora::input::kGameLayerPriority - 1,
      .onEvent = [](const aurora::input::InputEvent&, void*) { return aurora::input::EventResult::Pass; },
      .pointerMode = WantedPointer,
  });
  if (std::getenv("XD_POINTER_LOG") != nullptr)
    std::fprintf(stderr, "[pointer] auto-hide layer %s; screen saver %s\n", sLayer != aurora::input::kInvalidLayerId ? "on" : "FAILED",
                 SDL_ScreenSaverEnabled() ? "ENABLED (not kept awake)" : "disabled (screen kept awake)");
}

extern "C" void PortPointerAwake_Frame(void) {
  const bool paused = Paused();
  const uint64_t now = SDL_GetTicks();
  if (paused && !sFrozen) {
    sFrozen = true;
    sFrozenSince = now;
  } else if (!paused && sFrozen) {
    sFrozen = false;
  }
  const bool allow = paused && now - sFrozenSince >= kFrozenSleepMs;
  if (allow != sSaverAllowed) {
    sSaverAllowed = allow;
    if (allow) SDL_EnableScreenSaver(); else SDL_DisableScreenSaver();
    if (std::getenv("XD_POINTER_LOG") != nullptr)
      std::fprintf(stderr, "[pointer] screen saver %s\n", allow ? "allowed (frozen for 10 minutes)" : "held off again");
  }
}
