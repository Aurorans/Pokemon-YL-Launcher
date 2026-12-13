extern "C" {
void winMsgClose(bool wait);
void menuSetPosition(s32 id, s16 x, s16 y);
s32 menuGetCursor(s32 id);
s32 menuSetCursor(s32 id, s8 cursor);
}
namespace warn {
void OpenMessage(const std::string& text);
}
namespace keys {
namespace ec = engine::controls;
constexpr ec::GcInput kOrder[] = {
    ec::GcInput::A,         ec::GcInput::B,          ec::GcInput::X,        ec::GcInput::Y,          ec::GcInput::Z,
    ec::GcInput::L,         ec::GcInput::R,          ec::GcInput::Start,    ec::GcInput::StickUp,    ec::GcInput::StickDown,
    ec::GcInput::StickLeft, ec::GcInput::StickRight, ec::GcInput::DpadUp,   ec::GcInput::DpadDown,   ec::GcInput::DpadLeft,
    ec::GcInput::DpadRight, ec::GcInput::CStickUp,   ec::GcInput::CStickDown, ec::GcInput::CStickLeft, ec::GcInput::CStickRight};
constexpr int kCount = static_cast<int>(sizeof(kOrder) / sizeof(kOrder[0]));
constexpr uint16_t kEscape = 41;
constexpr uint32_t kPadWait = 150;

int sMode = 0;
int sPort = 0;
int sChooserCursor = 0;
int sCursor = 0, sFirst = 0;
int sStep = 0;
uint32_t sFrames = 0;
ec::Input sNew;
int sOther = -1;
bool sChanged = false;
bool sReleased = false;

ec::Device PadDevice() {
  const ec::Device d = port_controls::PortDevice(sPort);
  return d == ec::Device::Keyboard ? ec::Device::Xbox : d;
}
std::vector<ec::Input> InputsOf(const ec::PortMap& map, int i) {
  const size_t k = static_cast<size_t>(kOrder[i]);
  if (sMode == 1) return map.keyboard.keys[k];
  return ec::PadInputs(map.gamepad, kOrder[i], PadDevice());
}
std::string Names(const std::vector<ec::Input>& v) {
  std::string out;
  for (const ec::Input& in : v) {
    const std::string t = ec::InputLabel(in, sMode == 1 ? ec::Device::Keyboard : PadDevice()).text;
    if (t.empty()) continue;
    out += (out.empty() ? "" : ", ") + t;
  }
  return out.empty() ? std::string(Tr("None")) : out;
}
std::string RowName(int i) { return Tr(ec::GcInputName(kOrder[i])); }
std::string RowValue(int i) {
  if (sStep >= 1 && sStep <= 2 && i == sCursor) return "- - -";
  return Names(InputsOf(ec::ReadPort(es::Global(), sPort), i));
}
const char* Title() {
  static char text[64];
  if (sPort == 0) return sMode == 1 ? Tr("KEYBOARD KEYS") : Tr("CONTROLLER");
  std::snprintf(text, sizeof text, sMode == 3 ? Tr("PLAYER %d") : sMode == 1 ? Tr("PLAYER %d KEYS") : Tr("PLAYER %d PAD"), sPort + 1);
  return text;
}

void Assign(int i, const ec::Input& in, int other) {
  es::Registry& reg = es::Global();
  ec::PortMap map = ec::ReadPort(reg, sPort);
  const size_t k = static_cast<size_t>(kOrder[i]);
  const std::vector<ec::Input> old = InputsOf(map, i);
  if (sMode == 1) {
    if (other >= 0) {
      auto& o = map.keyboard.keys[static_cast<size_t>(kOrder[other])];
      o.erase(std::remove(o.begin(), o.end(), in), o.end());
      for (const ec::Input& x : old) o.push_back(x);
    }
    map.keyboard.keys[k] = {in};
  } else {
    if (other >= 0) {
      std::vector<ec::Input> o = InputsOf(map, other);
      o.erase(std::remove(o.begin(), o.end(), in), o.end());
      for (const ec::Input& x : old) o.push_back(x);
      map.gamepad.buttons[static_cast<size_t>(kOrder[other])] = o;
    }
    map.gamepad.buttons[k] = std::vector<ec::Input>{in};
  }
  if (ec::WritePort(reg, sPort, map)) sChanged = true;
  std::fprintf(stderr, "[settings menu] %s%s: %s = %s%s\n", sPort > 0 ? ("player " + std::to_string(sPort + 1) + " ").c_str() : "", sMode == 1 ? "keyboard" : "controller", ec::GcInputId(kOrder[i]), ec::InputToken(in).c_str(),
               other >= 0 ? " (swapped)" : "");
}
int UsedBy(const ec::Input& in, int except) {
  const ec::PortMap map = ec::ReadPort(es::Global(), sPort);
  for (int j = 0; j < kCount; j++) {
    if (j == except) continue;
    const std::vector<ec::Input> v = InputsOf(map, j);
    if (std::find(v.begin(), v.end(), in) != v.end()) return j;
  }
  return -1;
}

void Enter(int mode) {
  sMode = mode, sCursor = 0, sFirst = 0, sStep = 0;
  std::fprintf(stderr, "[settings menu] player %d %s list opened\n", sPort + 1, mode == 1 ? "keyboard keys" : "controller buttons");
}
void EnterPlayer(int port) {
  sPort = port, sMode = 3, sCursor = 0, sFirst = 0, sStep = 0, sChooserCursor = 0;
  std::fprintf(stderr, "[settings menu] player %d chooser opened\n", port + 1);
}
bool Tick(uint16_t held, uint16_t rep, uint16_t pressed, int& sound) {
  if (sMode == 0) return false;
  if (sMode == 3) {
    if (pressed & (PAD_BUTTON_B | PAD_BUTTON_START)) {
      sMode = 0, sPort = 0;
      sound = kSoundBack;
    } else if (rep & (PAD_BUTTON_UP | PAD_BUTTON_DOWN)) {
      sCursor = 1 - sCursor, sound = kSoundMove;
    } else if (pressed & PAD_BUTTON_A) {
      sChooserCursor = sCursor;
      Enter(sCursor + 1);
      sound = kSoundChoose;
    }
    return true;
  }
  sFrames++;
  if (sStep == 1) {
    ec::Input in;
    bool came = port_controls::CaptureTake(in);
    if (!came && sFrames == 12) {
      if (const char* t = std::getenv("XD_SETTINGS_KEY_TEST"); t != nullptr && xd::TestRun()) {
        const std::optional<ec::Input> k = sMode == 1 ? ec::ParseKeyToken(t) : ec::ParsePadToken(t);
        if (k) in = *k, came = true, port_controls::CaptureEnd();
      }
    }
    const bool padBack = !came && sMode == 1 && sFrames > 1 && (pressed & (PAD_BUTTON_B | PAD_BUTTON_START)) != 0;
    const bool gaveUp = !came && ((sMode == 2 && sFrames > kPadWait) || padBack);
    if (!came && !gaveUp) return true;
    winMsgClose(false);
    if (gaveUp || (in.kind == ec::Input::Kind::Key && in.code == kEscape)) {
      port_controls::CaptureEnd();
      std::fprintf(stderr, "[settings menu] %s: kept%s\n", ec::GcInputId(kOrder[sCursor]), padBack ? " (B on the controller)" : "");
      sStep = 3, sFrames = 0;
      sound = kSoundBack;
      return true;
    }
    sNew = in;
    sOther = UsedBy(in, sCursor);
    if (sOther < 0) {
      Assign(sCursor, in, -1);
      sStep = 3, sFrames = 0;
      sound = kSoundChoose;
      return true;
    }
    char text[256];
    std::snprintf(text, sizeof text, Tr("%s already presses %s. Swap them?"), ec::InputLabel(in, sMode == 1 ? ec::Device::Keyboard : PadDevice()).text.c_str(),
                  RowName(sOther).c_str());
    warn::OpenMessage(text);
    sStep = 2, sFrames = 0, sReleased = false;
    return true;
  }
  if (sStep == 2) {
    if (sFrames == 6) {
      s32 initial = 1;
      menuOpenCustom(0x35, windowGetActiveID(), &initial, 0, 0, 0);
      menuSetPosition(0x35, 0x1C2, 0xC0);
    }
    if (held == 0) sReleased = true;
    if (sReleased && sFrames > 8 && (pressed & (PAD_BUTTON_A | PAD_BUTTON_B))) {
      const bool yes = (pressed & PAD_BUTTON_A) && menuGetCursor(0x35) == 0;
      menuCloseCustom(0x35, 0, 0);
      winMsgClose(false);
      std::fprintf(stderr, "[settings menu] swap answered %s\n", yes ? "YES" : "NO");
      if (yes) Assign(sCursor, sNew, sOther);
      sStep = 3, sFrames = 0;
      sound = yes ? kSoundChoose : kSoundBack;
    }
    return true;
  }
  if (sStep == 3) {
    if (held == 0 || sFrames > 60) sStep = 0;
    return true;
  }
  if (pressed & (PAD_BUTTON_B | PAD_BUTTON_START)) {
    if (sPort > 0 && (pressed & PAD_BUTTON_B)) {
      sMode = 3, sCursor = sChooserCursor, sFirst = 0;
    } else {
      sMode = 0, sPort = 0;
    }
    sound = kSoundBack;
    return true;
  }
  if (rep & PAD_BUTTON_UP) sCursor = (sCursor + kCount - 1) % kCount, sound = kSoundMove;
  if (rep & PAD_BUTTON_DOWN) sCursor = (sCursor + 1) % kCount, sound = kSoundMove;
  if (pressed & PAD_BUTTON_A) {
    char text[256];
    std::snprintf(text, sizeof text, sMode == 1 ? Tr("Press the new key for %s. Esc or B on a controller keeps the old one.") : Tr("Press the new button for %s. Waiting keeps the old one."),
                  RowName(sCursor).c_str());
    warn::OpenMessage(text);
    port_controls::CaptureBegin(sMode == 1 ? 0 : 1);
    sStep = 1, sFrames = 0;
    sound = kSoundChoose;
  }
  return true;
}
}
