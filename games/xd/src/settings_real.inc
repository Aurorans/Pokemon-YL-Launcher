namespace real {

namespace pw = xd::portwin;
constexpr int32_t kMenu = 0x200;
constexpr uint32_t kSheetT = 0x16BD1200u, kArrowsT = 0x16BE1200u, kCursorT = 0x16C11200u, kHelpT = 0x16CA1200u, kPdaT = 0x18131200u;
constexpr int kPages = 5;
constexpr int kShown = 9;
constexpr int kRowTop = 141, kPitch = 30;
constexpr int kLabelX = 51, kValueRight = 316;
constexpr int kBarW = 80, kBarH = 10;

const char* PageName(int p) {
  switch (p) {
  case 0: return Tr("PICTURE");
  case 1: return Tr("SOUND");
  case 2: return Tr("PLAY");
  case 3: return Tr("CONTROLS");
  default: return Tr("EXTRAS");
  }
}
int PageOf(const Row& r) {
  const std::string id = r.id != nullptr ? r.id : "";
  if (id == "video.speedrun_timer_position" || id == "video.speedrun_timer_size" || id == "video.speedrun_timer_splits") return 4;
  if (id == "video.battle_revolution_models") return 0;
  if (id == "x.looks") return 0;
  if (id.rfind("video.", 0) == 0) return 0;
  if (id.rfind("audio.ff_", 0) == 0) return 2;
  if (id.rfind("audio.", 0) == 0) return 1;
  if (id.rfind("gameplay.", 0) == 0 || id == "system.pause_on_focus_loss") return 2;
  if (id.rfind("controls.", 0) == 0 || id == "system.background_controller") return 3;
  return 4;
}
bool IsVolume(const Row& r) { return r.id != nullptr && std::strncmp(r.id, "audio.", 6) == 0 && std::strstr(r.id, "_volume") != nullptr; }
bool Greyed(const Row& r) { return r.enhancedOnly && es::Global().CurrentPreset() == es::Preset::Original; }
bool Listed(const Row& r) {
  if (r.id == nullptr) return false;
  if (RowShown(r)) return true;
  if (!r.enhancedOnly) return false;
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find(r.id);
  if (i == es::kNoSetting || !reg.Get(i).implemented) return false;
  if (std::strcmp(r.id, "gameplay.physical_special_split") == 0) return false;
  if (std::strcmp(r.id, xd::battle_models::kSetting) == 0 && !PortXD_BattleModelsFound()) return false;
  return Greyed(r);
}

struct Layout {
  int dim = -1, plateText = -1, prompt = -1, preset = -1, desc = -1;
  int dots[kPages] = {}, redDot = -1;
  int label[kShown] = {}, value[kShown] = {};
  int barBack[kShown] = {}, barFill[kShown] = {};
  int pill[5] = {};
  int arrowL = -1, arrowR = -1, moreUp = -1, moreDown = -1, descMore = -1;
  int presetPill[3] = {};
  int plate1[2] = {}, plate2[2] = {}, keyX = -1, keyL = -1, keyR = -1, prompt2 = -1;
} L;

std::vector<pw::Item> sItems;
int Add(int16_t sprite, int x, int y, int w, int h, uint8_t alpha = 0xFF, uint32_t msg = 0) {
  pw::Item it;
  it.b0 = 0;
  it.b1 = 0;
  it.alpha = alpha;
  it.sprite = sprite;
  it.x = static_cast<int16_t>(x), it.y = static_cast<int16_t>(y), it.w = static_cast<int16_t>(w), it.h = static_cast<int16_t>(h);
  it.msg = msg;
  sItems.push_back(it);
  return static_cast<int>(sItems.size()) - 1;
}
int Piece(uint32_t tex, int u, int v, int uw, int uh, int x, int y, int w, int h, uint8_t alpha = 0xFF) { return Add(pw::Sprite(1, tex, u, v, uw, uh), x, y, w, h, alpha); }
int Box(int r, int g, int b, int x, int y, int w, int h, uint8_t alpha) { return Add(pw::Sprite(2, 0x10002, r, g, b, 0), x, y, w, h, alpha); }
int TextItem(int slot, int x, int y, int w, int h) { return Add(0, x, y, w, h, 0xFF, pw::SetText(slot, " ")); }

constexpr int kSlotPrompt2 = 95;
constexpr int kSlotPlate = 0, kSlotPrompt = 1, kSlotPreset = 2, kSlotLabel = 3, kSlotValue = 3 + kShown, kSlotMeasure = 98, kSlotDesc = 96;

void Build() {
  sItems.clear();
  L.dim = Box(0, 0, 0, -200, -100, 1040, 680, 128);
  Piece(kSheetT, 152, 166, 8, 8, 24, 96, 324, 340);
  Piece(kSheetT, 152, 166, 8, 8, 24, 40, 324, 34);
  Piece(kSheetT, 66, 0, 4, 76, 75, 37, 222, 76);
  Piece(kSheetT, 0, 0, 65, 104, 10, 37, 65, 104);
  Piece(kSheetT, 0, 0, 65, 104, 297, 37, -65, 104);
  Piece(kSheetT, 128, 166, 14, 6, 10, 141, 14, 264);
  Piece(kSheetT, 128, 166, 14, 6, 348, 141, 14, 264);
  Piece(kSheetT, 144, 166, 6, 6, 37, 434, 298, 6);
  Piece(kSheetT, 184, 0, 27, 35, 10, 405, 27, 35);
  Piece(kSheetT, 184, 0, 27, 35, 335, 405, -27, 35);
  for (int i = 0; i < kPages; i++) L.dots[i] = Piece(kSheetT, 33, 144, 31, 31, 91 + 40 * i, 80, 31, 31);
  L.redDot = Piece(kSheetT, 1, 144, 31, 31, 91, 80, 31, 31);
  Piece(kArrowsT, 2, 15, 10, 17, 44, 48, 10, 17);
  Piece(kArrowsT, 2, 15, 10, 17, 319, 48, -10, 17);
  L.plateText = TextItem(kSlotPlate, 62, 44, 248, 26);
  L.keyL = Piece(kPdaT, 278, 150, 22, 21, 376, 38, 22, 21);
  L.keyR = Piece(kPdaT, 278, 173, 22, 20, 398, 38, 22, 20);
  L.plate1[0] = Piece(kHelpT, 27, 3, 8, 22, 380, 38, 60, 22);
  L.plate1[1] = Piece(kHelpT, 36, 3, 15, 22, 440, 38, 15, 22);
  L.prompt = TextItem(kSlotPrompt, 384, 40, 200, 18);
  L.keyX = Piece(kHelpT, 2, 2, 24, 24, 470, 37, 24, 24);
  L.plate2[0] = Piece(kHelpT, 27, 3, 8, 22, 494, 38, 60, 22);
  L.plate2[1] = Piece(kHelpT, 36, 3, 15, 22, 554, 38, 15, 22);
  L.prompt2 = TextItem(kSlotPrompt2, 495, 40, 200, 18);
  L.presetPill[0] = Piece(kCursorT, 47, 2, 14, 28, 380, 60, 14, 28);
  L.presetPill[1] = Piece(kCursorT, 62, 2, 8, 28, 394, 60, 100, 28);
  L.presetPill[2] = Piece(kCursorT, 47, 2, 14, 28, 494, 60, -14, 28);
  L.preset = TextItem(kSlotPreset, 392, 64, 250, 24);
  L.pill[0] = Piece(kCursorT, 47, 2, 14, 28, 28, kRowTop, 14, 28);
  L.pill[1] = Piece(kCursorT, 62, 2, 8, 28, 42, kRowTop, 288, 28);
  L.pill[2] = Piece(kCursorT, 47, 2, 14, 28, 330, kRowTop, -14, 28);
  L.pill[3] = Piece(kCursorT, 1, 1, 18, 18, 31, kRowTop + 5, 18, 18);
  L.pill[4] = Piece(kCursorT, 101, 1, 18, 18, 31, kRowTop + 5, 18, 18);
  for (int i = 0; i < kShown; i++) {
    const int top = kRowTop + kPitch * i;
    L.barBack[i] = Box(0x30, 0x30, 0x30, 0, top + 9, kBarW, kBarH, 0);
    L.barFill[i] = Box(0x30, 0x78, 0xF8, 0, top + 9, kBarW, kBarH, 0);
    L.label[i] = TextItem(kSlotLabel + i, kLabelX, top + 2, 260, 26);
    L.value[i] = TextItem(kSlotValue + i, kValueRight - 60, top + 2, 120, 26);
  }
  L.arrowL = Piece(kArrowsT, 2, 15, 10, 17, 0, 0, 10, 17, 0);
  L.arrowR = Piece(kArrowsT, 2, 15, 10, 17, 0, 0, -10, 17, 0);
  L.moreUp = Piece(kArrowsT, 23, 1, 13, 8, 180, 128, 13, 8, 0);
  L.moreDown = Piece(kArrowsT, 23, 48, 13, 8, 180, 414, 13, 8, 0);
  Piece(kSheetT, 152, 166, 8, 8, 380, 348, 235, 86);
  Piece(kSheetT, 187, 36, 24, 16, 366, 342, 24, 16);
  Piece(kSheetT, 187, 36, 24, 16, 604, 342, -24, 16);
  Piece(kSheetT, 187, 36, 24, 16, 366, 424, 24, -16);
  Piece(kSheetT, 187, 36, 24, 16, 604, 424, -24, -16);
  Piece(kSheetT, 128, 166, 14, 6, 366, 358, 14, 67);
  Piece(kSheetT, 128, 166, 14, 6, 614, 358, 14, 67);
  Piece(kSheetT, 144, 166, 6, 6, 390, 342, 214, 6);
  Piece(kSheetT, 144, 166, 6, 6, 390, 434, 214, 6);
  L.desc = TextItem(kSlotDesc, 391, 352, 216, 80);
  L.descMore = Piece(kArrowsT, 23, 48, 13, 8, 598, 419, 13, 8, 0);
  sItems[0].b0 |= 0x80;
}

struct State {
  int page = 0, cursor = 0, first = 0;
  bool changed = false;
  bool openMods = false;
  bool openLooks = false;
  bool restart = false;
  int descPage = 0;
  uint32_t descFrames = 0;
  int frames = 0;
  int closing = 0;
  std::string desc;
} S;
#include "settings_real_keys.inc"
template <int I> const char* KeyRowLabel() {
  static std::string s;
  s = keys::RowName(I);
  return s.c_str();
}
const Row kLinkRows[] = {{"x.keys", [] { return Tr("Keyboard keys"); }, 0, false, ""},
                         {"x.pad", [] { return Tr("Controller buttons"); }, 0, false, ""},
                         {"x.p2", [] { return Tr("Player 2"); }, 0, false, ""},
                         {"x.p3", [] { return Tr("Player 3"); }, 0, false, ""},
                         {"x.p4", [] { return Tr("Player 4"); }, 0, false, ""}};
const Row kKeyRows[] = {{"k.0", KeyRowLabel<0>, 0, false, ""},   {"k.1", KeyRowLabel<1>, 0, false, ""},   {"k.2", KeyRowLabel<2>, 0, false, ""},
                        {"k.3", KeyRowLabel<3>, 0, false, ""},   {"k.4", KeyRowLabel<4>, 0, false, ""},   {"k.5", KeyRowLabel<5>, 0, false, ""},
                        {"k.6", KeyRowLabel<6>, 0, false, ""},   {"k.7", KeyRowLabel<7>, 0, false, ""},   {"k.8", KeyRowLabel<8>, 0, false, ""},
                        {"k.9", KeyRowLabel<9>, 0, false, ""},   {"k.10", KeyRowLabel<10>, 0, false, ""}, {"k.11", KeyRowLabel<11>, 0, false, ""},
                        {"k.12", KeyRowLabel<12>, 0, false, ""}, {"k.13", KeyRowLabel<13>, 0, false, ""}, {"k.14", KeyRowLabel<14>, 0, false, ""},
                        {"k.15", KeyRowLabel<15>, 0, false, ""}, {"k.16", KeyRowLabel<16>, 0, false, ""}, {"k.17", KeyRowLabel<17>, 0, false, ""},
                        {"k.18", KeyRowLabel<18>, 0, false, ""}, {"k.19", KeyRowLabel<19>, 0, false, ""}};
static_assert(sizeof(kKeyRows) / sizeof(kKeyRows[0]) == keys::kCount, "a row per GameCube control");
int KeyRowIndex(const Row& r) { return &r >= kKeyRows && &r < kKeyRows + keys::kCount ? static_cast<int>(&r - kKeyRows) : -1; }
int LinkRow(const Row& r) {
  for (int i = 0; i < 5; i++) {
    if (&r == &kLinkRows[i]) return i + 1;
  }
  return 0;
}
bool PageOnly(const Row& r) { return KeyRowIndex(r) >= 0 || LinkRow(r) != 0; }
std::string RowValueText(const Row& r) {
  if (const int k = KeyRowIndex(r); k >= 0) return keys::RowValue(k);
  if (LinkRow(r) != 0) return "";
  return ValueText(r);
}
std::string RowDescription(const Row& r) {
  if (KeyRowIndex(r) >= 0) {
    return keys::sMode == 1 ? Tr("The key that presses this. A: press a new key. A key used for another control asks to swap them.")
                            : Tr("The controller button that presses this. A: press a new one. One used for another control asks to swap them.");
  }
  if (LinkRow(r) >= 3) return Tr("The keys and buttons of this player. A opens the two lists.");
  if (keys::sMode == 3) {
    return LinkRow(r) == 1 ? Tr("This player's keyboard keys for each GameCube button and stick. A opens the list.")
                           : Tr("This player's controller buttons for each GameCube button and stick. A opens the list.");
  }
  if (LinkRow(r) == 1) return Tr("The keyboard's keys for each GameCube button and stick. A opens the list.");
  if (LinkRow(r) == 2) return Tr("Controller 1's buttons for each GameCube button and stick. A opens the list.");
  return Description(r);
}

std::vector<const Row*> RowsOf(int page) {
  std::vector<const Row*> v;
  if (keys::sMode == 3) {
    v.push_back(&kLinkRows[0]), v.push_back(&kLinkRows[1]);
    return v;
  }
  if (keys::sMode != 0) {
    for (const Row& r : kKeyRows) v.push_back(&r);
    return v;
  }
  for (const Row& r : kRows) {
    if (Listed(r) && PageOf(r) == page) v.push_back(&r);
  }
  if (page == 3) {
    for (const Row& r : kLinkRows) v.push_back(&r);
  }
  return v;
}
int NextPage(int from, int dir) {
  for (int k = 1; k <= kPages; k++) {
    const int p = (from + dir * k + 2 * kPages) % kPages;
    if (!RowsOf(p).empty()) return p;
  }
  return from;
}

SpriteWorkLayout* SpriteOf(int item) {
  auto* w = static_cast<WinWorkLayout*>(windowSearchID(kMenu));
  if (w == nullptr) return nullptr;
  for (auto* sp = static_cast<SpriteWorkLayout*>(w->itemSprites); sp != nullptr; sp = static_cast<SpriteWorkLayout*>(sp->next)) {
    if (sp->id == item) return sp;
  }
  return nullptr;
}
void Show(int item, bool on, int x = INT_MIN, int y = INT_MIN, int w = INT_MIN) {
  if (SpriteOf(item) == nullptr) return;
  SpriteWorkLayout* sp = SpriteOf(item);
  sp->color[3] = on ? 0xFF : 0x00;
  if (x != INT_MIN) sp->x = static_cast<s16>(x);
  if (y != INT_MIN) sp->y = static_cast<s16>(y);
  if (w != INT_MIN) sp->w = static_cast<s16>(w);
}
void Tint(int item, uint8_t grey) {
  if (SpriteWorkLayout* sp = SpriteOf(item)) sp->color[0] = sp->color[1] = sp->color[2] = grey;
}
void TintRgb(int item, uint8_t r, uint8_t g, uint8_t b) {
  if (SpriteWorkLayout* sp = SpriteOf(item)) sp->color[0] = r, sp->color[1] = g, sp->color[2] = b;
}
void SetMsg(int item, uint32_t msg) {
  if (SpriteWorkLayout* sp = SpriteOf(item)) sp->msg = msg;
}

std::vector<std::string> Wrap(const std::string& text, int room, int font = 0) {
  std::vector<std::string> out;
  std::string line, word;
  auto flush = [&] {
    if (word.empty()) return;
    const std::string tryLine = line.empty() ? word : line + " " + word;
    if (!line.empty() && pw::TextWidth(pw::SetText(kSlotMeasure, tryLine, font)) > room) out.push_back(line), line = word;
    else line = tryLine;
    word.clear();
  };
  for (const char c : text) {
    if (c == ' ') flush();
    else if (c == '\n') flush(), out.push_back(line), line.clear();
    else word += c;
  }
  flush();
  if (!line.empty()) out.push_back(line);
  return out;
}

std::string PresetName() {
  switch (es::Global().CurrentPreset()) {
  case es::Preset::Original: return Tr("ORIGINAL");
  case es::Preset::Enhanced: return Tr("ENHANCED");
  default: return Tr("CUSTOM");
  }
}

bool ResetRow(const Row& r) {
  if (r.id == nullptr || IsSpecialRow(r) || IsActionRow(r.id) || Greyed(r)) return false;
  es::Registry& reg = es::Global();
  const size_t i = reg.Find(r.id);
  if (i == es::kNoSetting) return false;
  const es::Preset p = reg.CurrentPreset() == es::Preset::Custom ? reg.BasePreset() : reg.CurrentPreset();
  const es::Value want = reg.DefaultOf(i, p);
  if (reg.TextOf(i, want) == reg.ValueText(i)) return false;
  reg.Set(i, want);
  return true;
}

uint32_t NarrowText(int slot, const std::string& text, int room) {
  static int narrow = -2;
  if (narrow == -2) {
    narrow = -1;
    int best = pw::TextWidth(pw::SetText(slot, "Controller in the background"));
    for (int f : {2, 3, 4}) {
      const int w = pw::TextWidth(pw::SetText(slot, "Controller in the background", f));
      if (w > 0 && w < best - 8) best = w, narrow = f;
    }
    std::fprintf(stderr, "[settings menu] long names: %s\n", narrow >= 0 ? ("the game's font " + std::to_string(narrow)).c_str() : "cut with ...");
  }
  uint32_t id = pw::SetText(slot, text, narrow >= 0 ? narrow : 0);
  if (pw::TextWidth(id) <= room) return id;
  std::string t = text;
  while (t.size() > 1 && pw::TextWidth(pw::SetText(slot, t + "...", narrow >= 0 ? narrow : 0)) > room) t.pop_back();
  return pw::SetText(slot, t + "...", narrow >= 0 ? narrow : 0);
}

constexpr int kSlideIn = 8, kSlideOut = 6;
float SlideShown() {
  auto ease = [](float t) { t = std::clamp(t, 0.f, 1.f); return 1.f - (1.f - t) * (1.f - t); };
  return ease(static_cast<float>(S.frames) / kSlideIn) * (1.f - ease(static_cast<float>(S.closing) / kSlideOut));
}
void SetDim(int item, uint8_t alpha) {
  if (SpriteWorkLayout* sp = SpriteOf(item)) sp->color[3] = alpha;
}

void FillBag() {
  const std::vector<const Row*> rows = RowsOf(S.page);
  const int n = static_cast<int>(rows.size());
  S.cursor = std::clamp(S.cursor, 0, std::max(0, n - 1));
  S.first = std::clamp(S.first, std::max(0, S.cursor - kShown + 1), S.cursor);
  S.first = std::clamp(S.first, 0, std::max(0, n - kShown));
  SetMsg(L.plateText, pw::SetText(kSlotPlate, keys::sMode != 0 ? keys::Title() : PageName(S.page)));
  {
    const int w = pw::TextWidth(pw::SetText(kSlotPlate, keys::sMode != 0 ? keys::Title() : PageName(S.page)));
    Show(L.plateText, true, 62 + (248 - w) / 2, 44);
  }
  {
    const uint32_t m1 = pw::SetText(kSlotPrompt, Tr("PAGE"), 1), m2 = pw::SetText(kSlotPrompt2, Tr("DEFAULT"), 1);
    const int w1 = pw::TextWidth(m1) + 8, w2 = pw::TextWidth(m2) + 6;
    int x = 376;
    SetMsg(L.prompt, m1), SetMsg(L.prompt2, m2);
    Show(L.keyL, true, x, 38), x += 22;
    Show(L.keyR, true, x, 38), x += 22;
    Show(L.plate1[0], true, x, 38, w1), Show(L.prompt, true, x + 4, 40), x += w1;
    Show(L.plate1[1], true, x, 38), x += 15 + 6;
    Show(L.keyX, true, x, 37), x += 24;
    Show(L.plate2[0], true, x, 38, w2), Show(L.prompt2, true, x + 1, 40), x += w2;
    Show(L.plate2[1], true, x, 38);
  }
  {
    const uint32_t pm = pw::SetText(kSlotPreset, PresetName(), 1);
    SetMsg(L.preset, pm);
    const int w = std::max(40, pw::TextWidth(pm));
    Show(L.presetPill[0], true, 380, 60);
    Show(L.presetPill[1], true, 394, 60, w);
    Show(L.presetPill[2], true, 394 + w, 60);
    Show(L.preset, true, 394 + (w - pw::TextWidth(pm)) / 2, 64);
  }
  for (int i = 0; i < kPages; i++) Tint(L.dots[i], RowsOf(i).empty() ? 0x50 : 0xFF);
  Show(L.redDot, true, 91 + 40 * S.page, 80);
  for (int k = 0; k < kShown; k++) {
    const int at = S.first + k;
    const int top = kRowTop + kPitch * k;
    if (at >= n) {
      Show(L.label[k], false), Show(L.value[k], false), Show(L.barBack[k], false), Show(L.barFill[k], false);
      continue;
    }
    const Row& r = *rows[static_cast<size_t>(at)];
    const bool sel = at == S.cursor;
    const uint8_t grey = Greyed(r) ? 0x70 : 0xFF;
    std::string v = Greyed(r) ? "" : RowValueText(r);
    const bool vol = IsVolume(r) && !Greyed(r);
    if (vol && !v.empty() && v.back() == '%') v.pop_back();
    const uint32_t vm = pw::SetText(kSlotValue + k, v);
    const int vw = v.empty() ? 0 : pw::TextWidth(vm);
    const int right = sel ? kValueRight : kValueRight + 20;
    const int valueLeft = (vol ? right - vw - 12 - kBarW : right - vw) - (sel ? 22 : 8);
    uint32_t lm = pw::SetText(kSlotLabel + k, r.label());
    const bool small = kLabelX + pw::TextWidth(lm) > valueLeft;
    if (small) lm = NarrowText(kSlotLabel + k, r.label(), valueLeft - kLabelX);
    SetMsg(L.label[k], lm);
    Show(L.label[k], true, kLabelX, small ? top + 7 : top + 2);
    Tint(L.label[k], grey);
    Show(L.value[k], !v.empty(), right - vw, top + 2, 140);
    SetMsg(L.value[k], vm);
    Tint(L.value[k], grey);
    if (sel && !Greyed(r) && (vol || TimerWhich(r) < 0)) TintRgb(L.value[k], 0xFF, 0xB0, 0x40);
    if (vol) {
      const size_t i = es::Global().Find(r.id);
      const int pct = i == es::kNoSetting ? 0 : std::clamp(std::atoi(es::Global().ValueText(i).c_str()), 0, 100);
      const int bx = right - vw - 12 - kBarW;
      Show(L.barBack[k], true, bx, top + 9, kBarW);
      Show(L.barFill[k], pct > 0, bx, top + 9, kBarW * pct / 100);
    } else {
      Show(L.barBack[k], false), Show(L.barFill[k], false);
    }
    if (sel) {
      for (int p = 0; p < 5; p++) {
        SpriteWorkLayout* sp = SpriteOf(L.pill[p]);
        if (sp != nullptr) sp->y = static_cast<s16>(p >= 3 ? top + 5 : top);
      }
      const bool arrows = !v.empty() && !IsSpecialRow(r) && !IsActionRow(r.id) && !Greyed(r) && !PageOnly(r);
      const int vx0 = vol ? right - vw - 12 - kBarW : right - vw;
      Show(L.arrowL, arrows, vx0 - 16, top + 5);
      Show(L.arrowR, arrows || LinkRow(r) != 0, LinkRow(r) != 0 ? kValueRight - 4 : right + 6, top + 5);
    }
  }
  if (n == 0) {
    for (int p = 0; p < 5; p++) Show(L.pill[p], false);
    Show(L.arrowL, false), Show(L.arrowR, false);
  } else {
    for (int p = 0; p < 5; p++) Show(L.pill[p], true);
  }
  Show(L.moreUp, S.first > 0);
  Show(L.moreDown, S.first + kShown < n);
  std::string desc = n > 0 ? RowDescription(*rows[static_cast<size_t>(S.cursor)]) : "";
  if (n > 0 && Greyed(*rows[static_cast<size_t>(S.cursor)])) desc += std::string(" ") + Tr("Off in the Original preset: the game plays as on the GameCube.");
  if (desc != S.desc) S.desc = desc, S.descPage = 0, S.descFrames = 0;
  const std::vector<std::string> lines = Wrap(S.desc, 212, 1);
  const int pages = std::max(1, (static_cast<int>(lines.size()) + 2) / 3);
  if (++S.descFrames >= 120) S.descFrames = 0, S.descPage = (S.descPage + 1) % pages;
  std::string shown;
  for (int k = 0; k < 3; k++) {
    const size_t li = static_cast<size_t>(S.descPage * 3 + k);
    if (li < lines.size()) shown += (k > 0 ? "\n" : "") + lines[li];
  }
  SetMsg(L.desc, pw::SetText(kSlotDesc, shown, 1));
  Show(L.descMore, pages > 1);
  {
    const float shown = SlideShown();
    const int dx = static_cast<int>(-400.f * (1.f - shown));
    if (auto* w = static_cast<WinWorkLayout*>(windowSearchID(kMenu))) w->offX = static_cast<s16>(dx);
    Show(L.dim, true, -200 - dx, -100);
    SetDim(L.dim, static_cast<uint8_t>(128.f * shown));
  }
}

bool sTitleLook = false;
namespace title {
constexpr int32_t kOpt = 0x117;
constexpr int kRowsShown = 5, kTop = 96, kRowPitch = 44, kBarH = 40;
constexpr int kSlotLeft = 60, kSlotRight = 66;
struct Layout {
  int label[kRowsShown] = {}, value[kRowsShown] = {}, left[kRowsShown] = {}, right[kRowsShown] = {}, bar[kRowsShown] = {};
  int choice1[kRowsShown] = {}, choice2[kRowsShown] = {}, wide[kRowsShown][3] = {};
  int head = -1, page = -1, pageL = -1, pageR = -1, desc = -1, arrowL = -1, arrowR = -1, moreUp = -1, moreDown = -1, descMore = -1;
  int cover = -1;
} T;
int GameAdd(int index, int x = INT_MIN, int y = INT_MIN, int w = INT_MIN, int h = INT_MIN, uint8_t alpha = 0xFF) {
  const pw::Item* g = pw::GameItem(kOpt, index);
  if (g == nullptr) return Add(0, 0, 0, 0, 0, 0);
  pw::Item it = *g;
  it.b0 = static_cast<uint8_t>(it.b0 & ~0xC0);
  it.hook = nullptr;
  it.msg = 0;
  it.alpha = alpha;
  if (x != INT_MIN) it.x = static_cast<int16_t>(x);
  if (y != INT_MIN) it.y = static_cast<int16_t>(y);
  if (w != INT_MIN) it.w = static_cast<int16_t>(w), it.b1 = static_cast<uint8_t>(it.b1 & ~0x03);
  if (h != INT_MIN) it.h = static_cast<int16_t>(h);
  sItems.push_back(it);
  return static_cast<int>(sItems.size()) - 1;
}
int GameY(int index) {
  const pw::Item* g = pw::GameItem(kOpt, index);
  return g != nullptr ? g->y : 0;
}
void Sliced(int index, int x, int y, int w, int edge, int out[3]) {
  const pw::Item* g = pw::GameItem(kOpt, index);
  void* ms = g != nullptr && g->sprite != 0 ? menuSpriteBiosGetPtr(static_cast<u32>(g->sprite)) : nullptr;
  void* val = ms != nullptr ? menuSpriteBiosGetValPtr(ms) : nullptr;
  if (val == nullptr) {
    for (int k = 0; k < 3; k++) out[k] = Add(0, 0, 0, 0, 0, 0);
    return;
  }
  int16_t uvwh[4];
  uint32_t tex = 0;
  std::memcpy(uvwh, val, 8);
  std::memcpy(&tex, static_cast<uint8_t*>(val) + 8, 4);
  const int u = uvwh[0], v = uvwh[1], uw = uvwh[2], uh = uvwh[3];
  const int h = std::abs(g->h);
  out[0] = Piece(tex, u, v, edge, uh, x, y, edge, h);
  out[1] = Piece(tex, u + edge, v, std::max(1, uw - 2 * edge), uh, x + edge, y, w - 2 * edge, h);
  out[2] = Piece(tex, u + uw - edge, v, edge, uh, x + w - edge, y, edge, h);
}

void Build() {
  sItems.clear();
  L = real::Layout();
  T = Layout();
  Box(0, 0, 0, -200, -100, 1040, 680, 255);
  GameAdd(kOptBgTop, -200, GameY(kOptBgTop), 1040);
  GameAdd(kOptBgBottom, -200, GameY(kOptBgBottom), 1040);
  GameAdd(kOptPanel);
  for (int i = kOptDescFirst; i <= kOptDescLast; i++) GameAdd(i);
  GameAdd(kOptHeader, -200, GameY(kOptHeader), 1040);
  T.head = TextItem(kSlotPrompt, 82, 38, 240, 26);
  T.page = TextItem(kSlotPlate, 400, 38, 200, 26);
  T.pageL = Piece(kArrowsT, 2, 15, 10, 17, 0, 42, 10, 17);
  T.pageR = Piece(kArrowsT, 2, 15, 10, 17, 0, 42, -10, 17);
  for (int i = 0; i < kRowsShown; i++) {
    const int y = kTop + kRowPitch * i, mid = y + kBarH / 2, boxY = mid - 12;
    T.bar[i] = GameAdd(kOptRowBar, 0, y, 640, kBarH, 0);
    T.choice1[i] = GameAdd(kOptChoice, 321, boxY, INT_MIN, INT_MIN, 0);
    T.choice2[i] = GameAdd(kOptChoice2, 449, boxY, INT_MIN, INT_MIN, 0);
    Sliced(kOptChoice, 321, boxY, 249, 14, T.wide[i]);
    T.label[i] = TextItem(kSlotLabel + i, 74, mid - 13, 240, 26);
    T.value[i] = TextItem(kSlotValue + i, 321, mid - 13, 249, 26);
    T.left[i] = TextItem(kSlotLeft + i, 321, mid - 13, 121, 26);
    T.right[i] = TextItem(kSlotRight + i, 449, mid - 13, 121, 26);
  }
  T.arrowL = Piece(kArrowsT, 2, 15, 10, 17, 0, 0, 10, 17, 0);
  T.arrowR = Piece(kArrowsT, 2, 15, 10, 17, 0, 0, -10, 17, 0);
  T.moreUp = Piece(kArrowsT, 23, 1, 13, 8, 314, 80, 13, 8, 0);
  T.moreDown = Piece(kArrowsT, 23, 48, 13, 8, 314, 322, 13, 8, 0);
  T.desc = TextItem(kSlotDesc, 90, 360, 452, 70);
  T.descMore = Piece(kArrowsT, 23, 48, 13, 8, 538, 420, 13, 8, 0);
  T.cover = Box(0, 0, 0, -200, -100, 1040, 680, 255);
  sItems[0].b0 |= 0x80;
}

void Fill() {
  const std::vector<const Row*> rows = RowsOf(S.page);
  const int n = static_cast<int>(rows.size());
  S.cursor = std::clamp(S.cursor, 0, std::max(0, n - 1));
  S.first = std::clamp(S.first, std::max(0, S.cursor - kRowsShown + 1), S.cursor);
  S.first = std::clamp(S.first, 0, std::max(0, n - kRowsShown));
  SetMsg(T.head, pw::SetText(kSlotPrompt, EntryName()));
  {
    const uint32_t pm = pw::SetText(kSlotPlate, keys::sMode != 0 ? keys::Title() : PageName(S.page));
    const int w = pw::TextWidth(pm);
    SetMsg(T.page, pm);
    Show(T.page, true, 566 - w, 38);
    Show(T.pageL, true, 566 - w - 18, 42);
    Show(T.pageR, true, 574, 42);
  }
  for (int k = 0; k < kRowsShown; k++) {
    const int at = S.first + k;
    const int y = kTop + kRowPitch * k, mid = y + kBarH / 2;
    const bool here = at < n;
    const Row* r = here ? rows[static_cast<size_t>(at)] : nullptr;
    const bool sel = here && at == S.cursor;
    const bool grey = here && Greyed(*r);
    Show(T.bar[k], sel);
    Show(T.label[k], here);
    if (here) {
      uint32_t lm = pw::SetText(kSlotLabel + k, r->label());
      const bool small = 74 + pw::TextWidth(lm) > 313;
      if (small) lm = NarrowText(kSlotLabel + k, r->label(), 313 - 74);
      SetMsg(T.label[k], lm);
      Show(T.label[k], true, 74, small ? mid - 10 : mid - 13);
      Tint(T.label[k], grey ? 0x70 : 0xFF);
    }
    const bool two = here && !grey && TwoChoices(*r);
    std::string left, right;
    const int set = two ? ChoiceNames(*r, left, right) : -1;
    Show(T.choice1[k], two && set == 0);
    Show(T.choice2[k], two && set == 1);
    Show(T.left[k], two), Show(T.right[k], two);
    if (two) {
      const uint32_t lid = pw::SetText(kSlotLeft + k, left), rid = pw::SetText(kSlotRight + k, right);
      SetMsg(T.left[k], lid), SetMsg(T.right[k], rid);
      Show(T.left[k], true, 321 + (121 - pw::TextWidth(lid)) / 2, mid - 13);
      Show(T.right[k], true, 449 + (121 - pw::TextWidth(rid)) / 2, mid - 13);
      Tint(T.left[k], set == 0 ? 0xFF : 0x90), Tint(T.right[k], set == 1 ? 0xFF : 0x90);
    }
    const bool wide = here && !two && !grey && !RowValueText(*r).empty();
    for (int p = 0; p < 3; p++) Show(T.wide[k][p], wide);
    Show(T.value[k], wide);
    if (wide) {
      std::string v = RowValueText(*r);
      uint32_t vm = pw::SetText(kSlotValue + k, v);
      if (pw::TextWidth(vm) > 249 - 68) {
        const std::string sh = PageOnly(*r) ? std::string() : ValueShort(*r);
        vm = pw::SetText(kSlotValue + k, sh.empty() ? v : sh, sh.empty() ? 1 : 0);
      }
      SetMsg(T.value[k], vm);
      Show(T.value[k], true, 321 + (249 - pw::TextWidth(vm)) / 2, mid - 13);
      if (sel) TintRgb(T.value[k], 0xFF, 0xB0, 0x40);
      else Tint(T.value[k], 0xFF);
    }
    if (sel) {
      const bool arrows = wide && !IsSpecialRow(*r) && !IsActionRow(r->id) && !PageOnly(*r);
      Show(T.arrowL, arrows, 321 + 14, mid - 8);
      Show(T.arrowR, arrows, 321 + 249 - 24, mid - 8);
    }
  }
  if (n == 0) Show(T.arrowL, false), Show(T.arrowR, false);
  Show(T.moreUp, S.first > 0);
  Show(T.moreDown, S.first + kRowsShown < n);
  std::string desc = n > 0 ? RowDescription(*rows[static_cast<size_t>(S.cursor)]) : "";
  if (n > 0 && Greyed(*rows[static_cast<size_t>(S.cursor)])) desc += std::string(" ") + Tr("Off in the Original preset: the game plays as on the GameCube.");
  if (desc != S.desc) S.desc = desc, S.descPage = 0, S.descFrames = 0;
  const std::vector<std::string> lines = Wrap(S.desc, 446, 0);
  const int pages = std::max(1, (static_cast<int>(lines.size()) + 1) / 2);
  if (++S.descFrames >= 120) S.descFrames = 0, S.descPage = (S.descPage + 1) % pages;
  std::string shown;
  for (int k = 0; k < 2; k++) {
    const size_t li = static_cast<size_t>(S.descPage * 2 + k);
    if (li < lines.size()) shown += (k > 0 ? "\n" : "") + lines[li];
  }
  SetMsg(T.desc, pw::SetText(kSlotDesc, shown, 0));
  Show(T.descMore, pages > 1);
  SetDim(T.cover, static_cast<uint8_t>(255.f * (1.f - SlideShown())));
}
}

void Fill() {
  if (sTitleLook) title::Fill();
  else FillBag();
}

extern "C" {
int32_t winMsgOpen(int8_t type, void* msg, bool a, bool b);
void winMsgClose(bool wait);
int32_t winMsgCheck(void);
void menuSetPosition(s32 id, s16 x, s16 y);
s32 menuGetCursor(s32 id);
}
namespace warn {
int sStep = 0;
uint32_t sFrames = 0;
std::string MessageOf(const std::string& text) {
  const std::vector<std::string> lines = Wrap(text, 440);
  std::string out;
  for (size_t i = 0; i < lines.size(); i++) {
    if (i > 0) out += (i % 3 == 0) ? "\f" : "\n";
    out += lines[i];
  }
  return out;
}
void OpenMessage(const std::string& text) {
  const uint32_t id = pw::SetText(kSlotDesc + 1, MessageOf(text), 0);
  winMsgOpen(2, reinterpret_cast<void*>(static_cast<uintptr_t>(id)), false, true);
}
void Start() {
  sStep = 1, sFrames = 0;
  OpenMessage(cw::Text(1) + "\f" + cw::Text(2));
  std::fprintf(stderr, "[settings menu] cheat warning in the game's message window\n");
}
bool Tick(uint16_t pressed) {
  if (sStep == 0) return false;
  sFrames++;
  if (sStep == 1 && sFrames > 4 && winMsgCheck() != 1) {
    s32 initial = 1;
    menuOpenCustom(0x35, windowGetActiveID(), &initial, 0, 0, 0);
    menuSetPosition(0x35, 0x1C2, 0xC0);
    sStep = 2, sFrames = 0;
  } else if (sStep == 2 && sFrames > 2 && (pressed & (PAD_BUTTON_A | PAD_BUTTON_B))) {
    const bool yes = (pressed & PAD_BUTTON_A) && menuGetCursor(0x35) == 0;
    menuCloseCustom(0x35, 0, 0);
    std::fprintf(stderr, "[settings menu] cheat warning answered %s\n", yes ? "YES" : "NO");
    if (yes) {
      cw::SwitchOn();
      S.changed = true;
      sStep = 3, sFrames = 0;
      OpenMessage(cw::Text(3));
    } else {
      winMsgClose(false);
      sStep = 0;
    }
  } else if (sStep == 3 && sFrames > 4 && winMsgCheck() != 1 && (pressed & (PAD_BUTTON_A | PAD_BUTTON_B))) {
    winMsgClose(false);
    sStep = 0;
  }
  return true;
}
}

namespace explain {
int sStep = 0;
uint32_t sFrames = 0;
std::filesystem::path Marker() { return xd::SettingsFolder() / "auto_save_explained.txt"; }
bool Explained() {
  std::error_code ec;
  return !xd::PlayerFilesReadOnly() && std::filesystem::exists(Marker(), ec);
}
bool AutoSaveOn() {
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find("gameplay.auto_save");
  return i != es::kNoSetting && reg.ValueOf(i).i != 0;
}
void Start() {
  sStep = 1, sFrames = 0;
  warn::OpenMessage(std::string(Tr("Auto save is on. The game saves by itself when you reach a new place, every few minutes and after you catch a Pokemon. Keep saving yourself too: a backup is kept before every save (launcher, Save page).")));
  std::fprintf(stderr, "[settings menu] auto save explained in the game's message window\n");
  if (!xd::PlayerFilesReadOnly()) {
    std::error_code ec;
    std::filesystem::create_directories(xd::SettingsFolder(), ec);
    std::ofstream(Marker(), std::ios::binary) << "shown\n";
  }
}
bool Tick(uint16_t pressed) {
  if (sStep == 0) return false;
  sFrames++;
  if (sFrames > 4 && winMsgCheck() != 1 && (pressed & (PAD_BUTTON_A | PAD_BUTTON_B))) {
    winMsgClose(false);
    sStep = 0;
  }
  return true;
}
}

namespace choose {
constexpr int32_t kBox = 0xAE;
constexpr int kFirstSlot = 40, kMaxRows = 10;
const Row* sRow = nullptr;
std::vector<int32_t> sValues;
std::vector<int32_t> ValuesOf(const Row& r) {
  std::vector<int32_t> v;
  if (r.id == nullptr || IsSpecialRow(r) || IsActionRow(r.id) || Greyed(r)) return v;
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find(r.id);
  if (i == es::kNoSetting) return v;
  const es::Definition& d = reg.Get(i);
  if (d.type == es::Type::Enum) {
    for (size_t k = 0; k < d.choices.size(); k++) v.push_back(static_cast<int32_t>(k));
  } else if (d.type == es::Type::Int) {
    for (const auto& n : d.intNames) v.push_back(n.first);
  }
  if (v.size() < 5 || v.size() > kMaxRows) v.clear();
  return v;
}
bool Open() { return sRow != nullptr; }
void Start(const Row& r, int rowTop) {
  sValues = ValuesOf(r);
  if (sValues.empty()) return;
  const es::Registry& reg = es::Global();
  const int32_t now = reg.ValueOf(reg.Find(r.id)).i;
  std::vector<int32_t> ids;
  s32 start = 0;
  int widest = 0;
  for (size_t k = 0; k < sValues.size(); k++) {
    es::Value val;
    val.i = sValues[k];
    const uint32_t id = pw::SetText(kFirstSlot + static_cast<int>(k), ValueTextAt(r, val));
    widest = std::max(widest, pw::TextWidth(id));
    ids.push_back(static_cast<int32_t>(id));
    if (sValues[k] == now) start = static_cast<s32>(k);
  }
  const int n = static_cast<int>(ids.size());
  const int height = 37 * n + 6;
  const int top = sTitleLook ? 30 : 100;
  const int y = std::clamp(rowTop - height / 2 + 15, top + 15, std::max(top + 15, 470 - height + 15));
  const int x = std::min(sTitleLook ? kValueRight + 50 : 372 + 25, 630 - (widest + 87) + 25);
  menuOpenCustom(kBox, windowGetActiveID(), &start, 0, 0, 6, static_cast<uint8_t>(0), ids.data(), static_cast<s32>(n), static_cast<s32>(n),
                 static_cast<uint8_t>(1), 1);
  menuSetPosition(kBox, static_cast<s16>(x), static_cast<s16>(y));
  sRow = &r;
  std::fprintf(stderr, "[settings menu] %s: the game's choice box with %d line(s)\n", r.id, n);
}
bool sMoved = false;
bool Tick(uint16_t pressed, bool& closed) {
  closed = false;
  sMoved = false;
  if (sRow != nullptr && (pressed & (PAD_BUTTON_UP | PAD_BUTTON_DOWN)) != 0) {
    const int n = static_cast<int>(sValues.size());
    const int at = std::clamp(static_cast<int>(menuGetCursor(kBox)), 0, n - 1);
    const int to = (pressed & PAD_BUTTON_UP) ? (at + n - 1) % n : (at + 1) % n;
    menuSetCursor(kBox, static_cast<s8>(to));
    sMoved = true;
  }
  if (sRow == nullptr || (pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) == 0) return false;
  const s32 at = menuGetCursor(kBox);
  menuCloseCustom(kBox, 0, 0);
  const Row& r = *sRow;
  sRow = nullptr;
  closed = true;
  if ((pressed & PAD_BUTTON_A) == 0 || at < 0 || at >= static_cast<s32>(sValues.size())) return false;
  es::Registry& reg = es::Global();
  const size_t i = reg.Find(r.id);
  es::Value v = reg.ValueOf(i);
  if (v.i == sValues[static_cast<size_t>(at)]) return false;
  for (size_t guard = 0; guard < sValues.size() && reg.ValueOf(i).i != sValues[static_cast<size_t>(at)]; guard++) Change(r, +1);
  std::fprintf(stderr, "[settings menu] choice box: %s = %s\n", r.id, reg.ValueText(i).c_str());
  return true;
}
}

int sKeysFromCursor = 0, sKeysFromFirst = 0;
bool Tick(uint16_t held, uint16_t pressed) {
  S.frames++;
  if (S.closing > 0) {
    if (++S.closing > kSlideOut) return false;
    Fill();
    return true;
  }
  if (warn::Tick(pressed) || explain::Tick(pressed)) {
    Fill();
    return true;
  }
  if (choose::Open()) {
    bool closed = false;
    sPage.changed = false;
    const bool changed = choose::Tick(pressed, closed);
    if (changed) S.changed = true;
    if (closed) PlayMenuSound(0x57, changed || (pressed & PAD_BUTTON_A) ? kSoundChoose : kSoundBack);
    else if (choose::sMoved) PlayMenuSound(0x57, kSoundMove);
    Fill();
    return true;
  }
  (void)held;
  static uint16_t lastHeld = 0;
  static int repeatWait = 0;
  uint16_t rep = pressed;
  const uint16_t dirs = held & (PAD_BUTTON_UP | PAD_BUTTON_DOWN | PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT);
  if ((pressed & dirs) != 0) repeatWait = 8;
  else if (dirs != 0 && dirs == (lastHeld & dirs) && --repeatWait <= 0) repeatWait = 3, rep |= dirs;
  lastHeld = held;

  int sound = 0;
  if (keys::sMode != 0) {
    keys::Tick(held, rep, pressed, sound);
    if (keys::sMode == 0) {
      S.cursor = sKeysFromCursor, S.first = sKeysFromFirst;
      if (keys::sChanged) S.changed = true;
    } else {
      S.cursor = keys::sCursor;
    }
    if (sound != 0) PlayMenuSound(0x57, sound);
    Fill();
    return true;
  }
  const std::vector<const Row*> rows = RowsOf(S.page);
  const int n = static_cast<int>(rows.size());
  if (pressed & (PAD_BUTTON_B | PAD_BUTTON_START)) {
    PlayMenuSound(0x57, kSoundBack);
    S.closing = 1;
    Fill();
    return true;
  }
  if (pressed & (PAD_TRIGGER_L | PAD_TRIGGER_R)) {
    const int to = NextPage(S.page, (pressed & PAD_TRIGGER_R) ? +1 : -1);
    if (to != S.page) {
      S.page = to, S.cursor = 0, S.first = 0;
      pw::PlayGameSound(0x44D);
    }
  } else if (n > 0) {
    if (rep & PAD_BUTTON_UP) S.cursor = (S.cursor + n - 1) % n, sound = kSoundMove;
    if (rep & PAD_BUTTON_DOWN) S.cursor = (S.cursor + 1) % n, sound = kSoundMove;
    const Row& r = *rows[static_cast<size_t>(S.cursor)];
    const bool grey = Greyed(r);
    sPage.changed = false;
    if (!grey && !PageOnly(r) && (rep & PAD_BUTTON_LEFT)) Change(r, -1);
    if (!grey && !PageOnly(r) && (rep & PAD_BUTTON_RIGHT)) Change(r, +1);
    if (!grey && (pressed & PAD_BUTTON_A)) {
      if (LinkRow(r) != 0) {
        sKeysFromCursor = S.cursor, sKeysFromFirst = S.first;
        if (LinkRow(r) >= 3) keys::EnterPlayer(LinkRow(r) - 2);
        else keys::sPort = 0, keys::Enter(LinkRow(r));
        S.cursor = 0, S.first = 0;
        sound = kSoundChoose;
      } else if (IsModsRow(r)) {
        S.openMods = true;
        PlayMenuSound(0x57, kSoundChoose);
        return false;
      } else if (IsLooksRow(r)) {
        S.openLooks = true;
        PlayMenuSound(0x57, kSoundChoose);
        return false;
      } else if (IsActionRow(r.id)) {
        if (std::strcmp(r.id, "language.restart_now") == 0) {
          if (!sLangConfirm) {
            sLangConfirm = true;
          } else {
            S.restart = true;
            PlayMenuSound(0x57, kSoundChoose);
            return false;
          }
        } else {
          sLangAck = true;
          sLangConfirm = false;
        }
        sound = kSoundChoose;
      } else if (!choose::ValuesOf(r).empty()) {
        choose::Start(r, sTitleLook ? title::kTop + title::kRowPitch * (S.cursor - S.first) + 4 : kRowTop + kPitch * (S.cursor - S.first));
        sound = kSoundChoose;
      } else {
        Change(r, +1);
      }
    }
    if (!grey && (pressed & PAD_BUTTON_X) && ResetRow(r)) sPage.changed = true;
    if (grey && (pressed & (PAD_BUTTON_A | PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_X))) sound = 4;
    if (cw::Active()) {
      cw::Dismiss();
      warn::Start();
      sound = kSoundChoose;
    }
    if (sPage.changed) {
      S.changed = true, sound = kSoundMove;
      if (r.id != nullptr && std::strcmp(r.id, "gameplay.auto_save") == 0 && explain::AutoSaveOn() && !explain::Explained()) explain::Start(), sound = kSoundChoose;
    }
  }
  if (sound == 4) pw::PlayGameSound(0x11);
  else if (sound != 0) PlayMenuSound(0x57, sound);
  Fill();
  return true;
}

bool Wanted() {
  if (const char* e = std::getenv("XD_SETTINGS_PAGE_OLD"); e != nullptr) return pw::Available() && std::strcmp(e, "1") != 0;
  const es::Registry& reg = es::Global();
  const size_t i = reg.Find("system.settings_page_drawn");
  return pw::Available() && (i == es::kNoSetting || reg.ValueText(i) != "on");
}

pw::Page MakePage(bool fromTitle = false) {
  pw::Page p;
  p.name = "settings";
  if (!fromTitle) p.hidden = {0x57};
  sTitleLook = fromTitle;
  p.open = [] {
    pw::LoadDiscTexture(0x16BD);
    pw::LoadDiscTexture(0x16BE);
    pw::LoadDiscTexture(0x16C1);
    pw::LoadDiscTexture(0x16CA);
    pw::LoadDiscTexture(0x1813);
    if (sTitleLook) title::Build();
    else Build();
    pw::Data d;
    d.b0 = 0x02;
    d.b1 = 0;
    d.b2 = 2 << 5;
    pw::Register(kMenu, d, sItems);
    S = State();
    keys::sMode = 0, keys::sPort = 0, keys::sStep = 0, keys::sChanged = false;
    choose::sRow = nullptr;
    warn::sStep = 0;
    explain::sStep = 0;
    menuOpenCustom(kMenu, 0, nullptr, 0, 0, 0);
    Fill();
  };
  p.tick = Tick;
  p.close = [] { port_controls::CaptureEnd(); };
  p.after = [] {
    if (S.changed) {
      const es::Registry& reg = es::Global();
      PortVideo_ApplySettings();
      for (const char* id : {"audio.master_volume", "audio.music_volume", "audio.sfx_volume", "audio.cry_volume"}) {
        const size_t i = reg.Find(id);
        if (i == es::kNoSetting) continue;
        const int v = std::atoi(reg.ValueText(i).c_str());
        if (std::strcmp(id, "audio.master_volume") == 0) PortAudio_SetVolume(static_cast<float>(v) / 100.f);
        else PortXD_AudioCategoryVolumeChanged(id, v);
      }
      ApplyMenuSoundVolume();
    }
    if (S.changed && xd::SaveSettings(es::Global()) == xd::SettingsSave::Saved) {
      std::fprintf(stderr, "[settings menu] saved to %ls\n", (xd::SettingsFolder() / es::Registry::kFileName).wstring().c_str());
    }
    if (S.restart) {
      xd::SaveSettings(es::Global());
      xd::pt::RestartNow("language changed");
    }
    if (S.openLooks) {
      const bool opened = ng::OpenPlaythroughLooks();
      std::fprintf(stderr, "[settings menu] Looks: the playthrough's looks page opens%s\n", opened ? "" : " (refused)");
    }
    if (S.openMods) {
      sModsOnly = true;
      if (!PortMenu_OpenAfter(&kPage)) sModsOnly = false;
      std::fprintf(stderr, "[settings menu] MODS: the mods' list opens%s\n", sModsOnly ? "" : " (refused)");
    }
  };
  return p;
}
bool Open() { return Wanted() && pw::OpenPage(MakePage()); }
const PortMenuPage* TitleSub() { return Wanted() ? pw::SubPage(MakePage(true)) : nullptr; }

}
