#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_timer.h>
#include <controls.h>
#include <dolphin/pad.h>

#include <algorithm>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <port_log.h>

extern "C" void PortInput_StopRecording(void);

namespace {

struct Step {
  uint32_t field;
  uint32_t held;
  uint16_t buttons;
  bool exit;
  std::vector<uint16_t> keys;
  int8_t cx = 0, cy = 0;
  int8_t sx = 0, sy = 0;
  uint16_t buttons2 = 0;
  int8_t cx2 = 0, cy2 = 0, sx2 = 0, sy2 = 0;
};

std::vector<Step> sSteps;
uint32_t sNow = 0;
bool sVirtual = false;
PADStatus sLastStatus{};
bool sVirtual2 = false;
bool sUsesP2 = false;
std::vector<uint16_t> sKeysDown;
bool (*sStickFn)(uint32_t field, int8_t* x, int8_t* y) = nullptr;

void send_key(uint16_t scancode, bool down) {
  SDL_Event e{};
  e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
  e.key.timestamp = SDL_GetTicksNS();
  e.key.scancode = static_cast<SDL_Scancode>(scancode);
  e.key.key = SDL_GetKeyFromScancode(e.key.scancode, SDL_KMOD_NONE, false);
  e.key.down = down;
  SDL_PushEvent(&e);
}

uint16_t button_named(const std::string& name) {
  static const struct {
    const char* name;
    uint16_t bit;
  } kButtons[] = {
      {"a", PAD_BUTTON_A},       {"b", PAD_BUTTON_B},         {"x", PAD_BUTTON_X},       {"y", PAD_BUTTON_Y},
      {"z", PAD_TRIGGER_Z},      {"l", PAD_TRIGGER_L},        {"r", PAD_TRIGGER_R},      {"start", PAD_BUTTON_START},
      {"up", PAD_BUTTON_UP},     {"down", PAD_BUTTON_DOWN},   {"left", PAD_BUTTON_LEFT}, {"right", PAD_BUTTON_RIGHT},
  };
  for (const auto& b : kButtons) {
    if (name == b.name) {
      return b.bit;
    }
  }
  std::fprintf(stderr, "[input script] unknown button '%s'\n", name.c_str());
  return 0;
}

std::vector<std::string> split(const std::string& s, char sep) {
  std::vector<std::string> out;
  size_t start = 0;
  while (true) {
    const size_t end = s.find(sep, start);
    out.push_back(s.substr(start, end == std::string::npos ? std::string::npos : end - start));
    if (end == std::string::npos) {
      return out;
    }
    start = end + 1;
  }
}

}

extern "C" {

bool PortInput_LoadScript(const char* script) {
  if (script == nullptr || script[0] == '\0') {
    return false;
  }
  for (const std::string& item : split(script, ',')) {
    const std::vector<std::string> parts = split(item, ':');
    if (parts.size() < 2 || parts[0].empty()) {
      std::fprintf(stderr, "[input script] skipped '%s' (FIELD:BUTTONS[:HELD])\n", item.c_str());
      continue;
    }
    Step step{static_cast<uint32_t>(std::strtoul(parts[0].c_str(), nullptr, 10)), 10, 0, false};
    if (parts[1] == "exit") {
      step.exit = true;
    } else {
      for (const std::string& name : split(parts[1], '+')) {
        if (name.rfind("p2_", 0) == 0) {
          sUsesP2 = true;
          const std::string b = name.substr(3);
          if (b == "cup" || b == "cdown") {
            step.cy2 = b == "cup" ? 127 : -128;
          } else if (b == "cleft" || b == "cright") {
            step.cx2 = b == "cright" ? 127 : -128;
          } else if (b == "sup" || b == "sdown") {
            step.sy2 = b == "sup" ? 127 : -128;
          } else if (b == "sleft" || b == "sright") {
            step.sx2 = b == "sright" ? 127 : -128;
          } else if (b.size() > 3 && b[0] == 's' && b.find_first_of("0123456789") != std::string::npos &&
                     (b.rfind("sup", 0) == 0 || b.rfind("sdown", 0) == 0 || b.rfind("sleft", 0) == 0 || b.rfind("sright", 0) == 0)) {
            const size_t digits = b.find_first_of("0123456789");
            const std::string dir = b.substr(0, digits);
            const long amount = std::min(127L, std::strtol(b.c_str() + digits, nullptr, 10));
            if (dir == "sup" || dir == "sdown") {
              step.sy2 = static_cast<int8_t>(dir == "sup" ? amount : -amount);
            } else {
              step.sx2 = static_cast<int8_t>(dir == "sright" ? amount : -amount);
            }
          } else {
            step.buttons2 |= button_named(b);
          }
          continue;
        }
        if (name.rfind("key_", 0) == 0) {
          const auto key = engine::controls::ParseKeyToken(name.substr(4));
          if (key) {
            step.keys.push_back(key->code);
          } else {
            std::fprintf(stderr, "[input script] unknown key '%s'\n", name.c_str());
          }
          continue;
        }
        if (name.size() >= 3 && name[0] == 's' && (name.rfind("sup", 0) == 0 || name.rfind("sdown", 0) == 0 || name.rfind("sleft", 0) == 0 ||
                                                   name.rfind("sright", 0) == 0)) {
          const size_t digits = name.find_first_of("0123456789");
          const std::string dir = name.substr(0, digits);
          const long amount = digits == std::string::npos ? 127 : std::min(127L, std::strtol(name.c_str() + digits, nullptr, 10));
          if (dir == "sup" || dir == "sdown") {
            step.sy = static_cast<int8_t>(dir == "sup" ? amount : -amount);
            continue;
          }
          if (dir == "sleft" || dir == "sright") {
            step.sx = static_cast<int8_t>(dir == "sright" ? amount : -amount);
            continue;
          }
        }
        if (name == "cup" || name == "cdown") {
          step.cy = name == "cup" ? 127 : -128;
        } else if (name == "cleft" || name == "cright") {
          step.cx = name == "cright" ? 127 : -128;
        } else {
          step.buttons |= button_named(name);
        }
      }
      if (parts.size() >= 3) {
        step.held = static_cast<uint32_t>(std::strtoul(parts[2].c_str(), nullptr, 10));
      }
    }
    sSteps.push_back(step);
  }
  std::fprintf(stderr, "[input script] %zu steps\n", sSteps.size());
  return !sSteps.empty();
}

uint32_t PortInput_ScriptNow(void) { return sNow; }

void PortInput_SetScriptStick(bool (*fn)(uint32_t field, int8_t* x, int8_t* y)) { sStickFn = fn; }

void PortInput_ScriptField(uint32_t field) {
  sNow = field;
  uint16_t buttons = 0;
  std::vector<uint16_t> keys;
  int8_t cx = 0, cy = 0;
  uint16_t buttons2 = 0;
  int8_t cx2 = 0, cy2 = 0, sx2 = 0, sy2 = 0;
  int8_t ssx = 0, ssy = 0;
  for (const Step& step : sSteps) {
    if (step.exit && field >= step.field) {
      std::fprintf(stderr, "[input script] exit at field %u\n", field);
      PortInput_StopRecording();
      std::fflush(stdout);
      std::fflush(stderr);
      PortLog_Flush();
      std::_Exit(0);
    }
    if (!step.exit && field >= step.field && field < step.field + step.held) {
      buttons |= step.buttons;
      keys.insert(keys.end(), step.keys.begin(), step.keys.end());
      cx = step.cx != 0 ? step.cx : cx;
      cy = step.cy != 0 ? step.cy : cy;
      ssx = step.sx != 0 ? step.sx : ssx;
      ssy = step.sy != 0 ? step.sy : ssy;
      buttons2 |= step.buttons2;
      cx2 = step.cx2 != 0 ? step.cx2 : cx2;
      cy2 = step.cy2 != 0 ? step.cy2 : cy2;
      sx2 = step.sx2 != 0 ? step.sx2 : sx2;
      sy2 = step.sy2 != 0 ? step.sy2 : sy2;
    }
  }
  if (sUsesP2 || buttons2 != 0 || cx2 != 0 || cy2 != 0 || sx2 != 0 || sy2 != 0) {
    static uint16_t last2 = 0;
    if (buttons2 != 0 && last2 == 0) {
      std::fprintf(stderr, "[input script] field %u: controller 2 buttons 0x%04x\n", field, buttons2);
    }
    last2 = buttons2;
    PADStatus s2{};
    s2.button = buttons2;
    s2.stickX = sx2;
    s2.stickY = sy2;
    s2.substickX = cx2;
    s2.substickY = cy2;
    s2.err = PAD_ERR_NONE;
    PADSetVirtualStatus(1, &s2);
    sVirtual2 = true;
  } else if (sVirtual2) {
    PADClearVirtualStatus(1);
    sVirtual2 = false;
  }
  for (uint16_t k : keys) {
    if (std::find(sKeysDown.begin(), sKeysDown.end(), k) == sKeysDown.end()) {
      std::fprintf(stderr, "[input script] field %u: key %s down\n", field,
                   engine::controls::InputToken(engine::controls::Input::Key(k)).c_str());
      send_key(k, true);
      sKeysDown.push_back(k);
    }
  }
  for (auto it = sKeysDown.begin(); it != sKeysDown.end();) {
    if (std::find(keys.begin(), keys.end(), *it) == keys.end()) {
      std::fprintf(stderr, "[input script] field %u: key %s up\n", field,
                   engine::controls::InputToken(engine::controls::Input::Key(*it)).c_str());
      send_key(*it, false);
      it = sKeysDown.erase(it);
    } else {
      ++it;
    }
  }
  int8_t sx = 0, sy = 0;
  bool stick = sStickFn != nullptr && sStickFn(field, &sx, &sy);
  if (!stick && (ssx != 0 || ssy != 0)) {
    sx = ssx, sy = ssy, stick = true;
  }
  if (buttons != 0 || cx != 0 || cy != 0 || stick) {
    if (!sVirtual && !stick) {
      std::fprintf(stderr, "[input script] field %u: buttons 0x%04x c stick %d,%d\n", field, buttons, cx, cy);
    }
    PADStatus status{};
    status.button = buttons;
    status.stickX = sx;
    status.stickY = sy;
    status.substickX = cx;
    status.substickY = cy;
    status.err = PAD_ERR_NONE;
    PADSetVirtualStatus(0, &status);
    sLastStatus = status;
    sVirtual = true;
  } else if (sVirtual) {
    PADClearVirtualStatus(0);
    sVirtual = false;
  }
}

struct PortInputScriptState {
  bool virtualSet;
  PADStatus status;
};
void PortInput_ScriptStateGet(PortInputScriptState* out) {
  out->virtualSet = sVirtual;
  out->status = sLastStatus;
}
void PortInput_ScriptStateSet(const PortInputScriptState* in) {
  if (in->virtualSet) {
    PADSetVirtualStatus(0, &in->status);
    sLastStatus = in->status;
    sVirtual = true;
  } else if (sVirtual) {
    PADClearVirtualStatus(0);
    sVirtual = false;
  }
}

}
