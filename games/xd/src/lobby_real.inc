namespace ol {
namespace lr {

namespace pw = xd::portwin;
using ::real::Box;
using ::real::Piece;
using ::real::SetMsg;
using ::real::Show;
using ::real::Tint;
using ::real::TintRgb;
using ::real::kArrowsT;
using ::real::kCursorT;
using xd::online::RowShape;
constexpr int32_t kMenu = ::real::kMenu;
constexpr int kTabs = xd::online::kSettingsTabs;

struct LR {
  std::string id, label, value, left, right;
  int set = -1;
  bool arrows = false;
  bool link = false;
  bool grey = false;
  bool alignRight = false;
  bool hot = false;
  std::string why, desc;
  RowShape shape = RowShape::Info;
};

struct G {
  int tab = xd::online::kTabRoom;
  int tabCursor[kTabs] = {}, tabFirst[kTabs] = {};
  int cursor = 0, first = 0;
  int menuCursor = 1;
  int button = 0;
  std::string why;
  std::string desc;
  int descPage = 0;
  uint32_t descFrames = 0;
  int frames = 0;
  Step lastStep = Step::Menu;
  bool lastReal = true;
  bool boxOpen = false;
  std::string boxRow;
  std::vector<std::string> boxValues;
  bool pickOpen = false;
  std::string pickRow;
  int pickCursor = 0, pickFirst = 0;
  int msgStep = 0;
  uint32_t msgFrames = 0;
  bool closing = false;
  bool watch = false;
} g;

constexpr int kRowsShown = 7, kTop = 97, kPitch = 33, kBarH = 32;
constexpr int kButtonY = 298;

constexpr int kSHead = 0, kSPage = 1, kSTab = 2, kSPath = 8, kSLabel = 9, kSValue = 16, kSLeft = 23, kSRight = 30, kSB1 = 37, kSB2 = 38, kSBox = 40,
              kSPlateKey = 50, kSPlateVal = 58, kSCode = 66, kSKeyboard = 95, kSDesc = 96, kSWhy = 97, kSMsg = 99;
constexpr int kPlateLines = 8;
constexpr int kKeyChars = 31, kKeyActions = 3, kKeyCells = kKeyChars + kKeyActions, kKeyCols = 10;

struct Layout {
  int head = -1, page = -1, pageL = -1, pageR = -1, path = -1, tabs[kTabs] = {}, tabLine = -1;
  int bar[kRowsShown] = {}, label[kRowsShown] = {}, value[kRowsShown] = {}, left[kRowsShown] = {}, right[kRowsShown] = {};
  int choice1[kRowsShown] = {}, choice2[kRowsShown] = {}, wide[kRowsShown][3] = {}, link[kRowsShown] = {};
  int arrowL = -1, arrowR = -1, moreUp = -1, moreDown = -1, descMore = -1;
  int b1 = -1, b1Cursor = -1, b1Text = -1, b2 = -1, b2Cursor = -1, b2Text = -1, ball = -1, ballRed = -1;
  int why = -1, desc = -1;
  int plate = -1, plateKey[kPlateLines] = {}, plateVal[kPlateLines] = {};
  int codeLine[3] = {}, codeText = -1;
  int keyCell[34] = {}, keySel[3] = {};
  int bgTop = -1, bgBottom = -1, panel = -1, headBand = -1, descBox[kOptDescLast - kOptDescFirst + 1] = {};
} Lay;

int TextItem(int slot, int x, int y, int w, int h) { return ::real::TextItem(slot, x, y, w, h); }

void Build() {
  ::real::sItems.clear();
  ::real::L = ::real::Layout();
  Lay = Layout();
  using ::real::title::GameAdd;
  using ::real::title::GameY;
  Box(0, 0, 0, -200, -100, 1040, 680, 255);
  Lay.bgTop = GameAdd(kOptBgTop, -200, GameY(kOptBgTop), 1040);
  Lay.bgBottom = GameAdd(kOptBgBottom, -200, GameY(kOptBgBottom), 1040);
  Lay.panel = GameAdd(kOptPanel);
  for (int i = kOptDescFirst; i <= kOptDescLast; i++) Lay.descBox[i - kOptDescFirst] = GameAdd(i);
  Lay.headBand = GameAdd(kOptHeader, -200, GameY(kOptHeader), 1040);
  Lay.head = TextItem(kSHead, 82, 38, 300, 26);
  Lay.page = TextItem(kSPage, 400, 38, 200, 26);
  Lay.pageL = Piece(kArrowsT, 2, 15, 10, 17, 0, 42, 10, 17);
  Lay.pageR = Piece(kArrowsT, 2, 15, 10, 17, 0, 42, -10, 17);
  for (int t = 0; t < kTabs; t++) Lay.tabs[t] = TextItem(kSTab + t, 83, 70, 120, 18);
  Lay.tabLine = Box(0xF8, 0xA8, 0x30, 83, 88, 40, 2, 255);
  Lay.path = TextItem(kSPath, 83, 70, 500, 18);
  for (int i = 0; i < kRowsShown; i++) {
    const int y = kTop + kPitch * i, mid = y + kBarH / 2, boxY = mid - 12;
    Lay.bar[i] = GameAdd(kOptRowBar, 0, y, 640, kBarH, 0);
    Lay.choice1[i] = GameAdd(kOptChoice, 321, boxY, INT_MIN, INT_MIN, 0);
    Lay.choice2[i] = GameAdd(kOptChoice2, 449, boxY, INT_MIN, INT_MIN, 0);
    ::real::title::Sliced(kOptChoice, 321, boxY, 249, 14, Lay.wide[i]);
    Lay.label[i] = TextItem(kSLabel + i, 74, mid - 13, 240, 26);
    Lay.value[i] = TextItem(kSValue + i, 321, mid - 13, 249, 26);
    Lay.left[i] = TextItem(kSLeft + i, 321, mid - 13, 121, 26);
    Lay.right[i] = TextItem(kSRight + i, 449, mid - 13, 121, 26);
    Lay.link[i] = Piece(kArrowsT, 2, 15, 10, 17, 560, mid - 8, -10, 17, 0);
  }
  Lay.arrowL = Piece(kArrowsT, 2, 15, 10, 17, 0, 0, 10, 17, 0);
  Lay.arrowR = Piece(kArrowsT, 2, 15, 10, 17, 0, 0, -10, 17, 0);
  Lay.moreUp = Piece(kArrowsT, 23, 1, 13, 8, 314, 90, 13, 8, 0);
  Lay.moreDown = Piece(kArrowsT, 23, 48, 13, 8, 314, 330, 13, 8, 0);
  Lay.plate = Box(0x10, 0x10, 0x14, 64, 96, 512, 196, 0);
  for (int i = 0; i < kPlateLines; i++) {
    Lay.plateKey[i] = TextItem(kSPlateKey + i, 76, 102 + 23 * i, 120, 20);
    Lay.plateVal[i] = TextItem(kSPlateVal + i, 202, 102 + 23 * i, 370, 20);
  }
  ::real::title::Sliced(kOptChoice, 96, 100, 448, 14, Lay.codeLine);
  Lay.codeText = TextItem(kSCode, 110, 101, 420, 26);
  for (int c = 0; c < kKeyCells; c++) Lay.keyCell[c] = TextItem(kSLabel + c, 0, 0, 100, 26);
  Lay.keySel[0] = Piece(kCursorT, 47, 2, 14, 28, 0, 0, 14, 28, 0);
  Lay.keySel[1] = Piece(kCursorT, 62, 2, 8, 28, 0, 0, 20, 28, 0);
  Lay.keySel[2] = Piece(kCursorT, 47, 2, 14, 28, 0, 0, -14, 28, 0);
  Lay.b1 = GameAdd(kOptExit, 248, kButtonY, INT_MIN, INT_MIN, 0);
  Lay.b1Cursor = GameAdd(kOptExitCursor, 245, kButtonY - 3, INT_MIN, INT_MIN, 0);
  Lay.b1Text = TextItem(kSB1, 248, kButtonY + 3, 144, 26);
  Lay.b2 = GameAdd(kOptExit, 336, kButtonY, INT_MIN, INT_MIN, 0);
  Lay.b2Cursor = GameAdd(kOptExitCursor, 333, kButtonY - 3, INT_MIN, INT_MIN, 0);
  Lay.b2Text = TextItem(kSB2, 336, kButtonY + 3, 144, 26);
  Lay.ballRed = Piece(kCursorT, 1, 1, 18, 18, 226, 305, 18, 18, 0);
  Lay.ball = Piece(kCursorT, 101, 1, 18, 18, 226, 305, 18, 18, 0);
  Lay.why = TextItem(kSWhy, 90, 352, 452, 80);
  Lay.desc = TextItem(kSDesc, 90, 352, 452, 80);
  Lay.descMore = Piece(kArrowsT, 23, 48, 13, 8, 538, 420, 13, 8, 0);
  ::real::sItems[0].b0 |= 0x80;
}

constexpr int kDescFont = 3, kTabFont = 2;
constexpr int kDescRoom = 446, kDescLines = 3, kLinePitch = 24;
std::string ForFont(std::string s, int font) {
  for (char& c : s) {
    if (c == ';' && !xd::fontx::Has(';')) c = ',';
    else if (c == '"' && font >= 2 && !xd::fontx::Has('"')) c = '\'';
  }
  return s;
}
std::string Upper(std::string t) {
  for (char& c : t) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return t;
}
void Sound(int s) {
  if (s == 4) pw::PlayGameSound(0x11);
  else if (s != 0) PlayMenuSound(kTitleMenu, s);
}

void FillDesc(const std::string& why, const std::string& text) {
  if (why + "|" + text != g.desc) g.desc = why + "|" + text, g.descPage = 0, g.descFrames = 0;
  const std::vector<std::string> w = ::real::Wrap(ForFont(why, kDescFont), kDescRoom, kDescFont);
  const std::vector<std::string> t = ::real::Wrap(ForFont(text, kDescFont), kDescRoom, kDescFont);
  std::vector<std::pair<std::string, bool>> lines;
  for (const std::string& x : w) lines.push_back({x, true});
  for (const std::string& x : t) lines.push_back({x, false});
  const int pages = std::max(1, (static_cast<int>(lines.size()) + kDescLines - 1) / kDescLines);
  if (++g.descFrames >= 120) g.descFrames = 0, g.descPage = (g.descPage + 1) % pages;
  g.descPage = std::min(g.descPage, pages - 1);
  int firstWhite = -1;
  std::string white, orange;
  for (int k = 0; k < kDescLines; k++) {
    const size_t li = static_cast<size_t>(g.descPage * kDescLines + k);
    if (li >= lines.size()) break;
    if (lines[li].second && firstWhite < 0) {
      orange += (orange.empty() ? "" : "\n") + lines[li].first;
    } else {
      if (firstWhite < 0) firstWhite = k;
      white += (white.empty() ? "" : "\n") + lines[li].first;
    }
  }
  SetMsg(Lay.why, pw::SetText(kSWhy, orange, kDescFont));
  Show(Lay.why, !orange.empty(), 90, 352);
  TintRgb(Lay.why, 0xF8, 0xB0, 0x30);
  SetMsg(Lay.desc, pw::SetText(kSDesc, white, kDescFont));
  Show(Lay.desc, !white.empty(), 90, 352 + kLinePitch * std::max(0, firstWhite));
  Show(Lay.descMore, pages > 1);
}

void HideList() {
  for (int k = 0; k < kRowsShown; k++) {
    Show(Lay.bar[k], false), Show(Lay.label[k], false), Show(Lay.value[k], false), Show(Lay.left[k], false), Show(Lay.right[k], false);
    Show(Lay.choice1[k], false), Show(Lay.choice2[k], false), Show(Lay.link[k], false);
    for (int p = 0; p < 3; p++) Show(Lay.wide[k][p], false);
  }
  Show(Lay.arrowL, false), Show(Lay.arrowR, false), Show(Lay.moreUp, false), Show(Lay.moreDown, false);
}
void HideButtons() {
  Show(Lay.b1, false), Show(Lay.b1Cursor, false), Show(Lay.b1Text, false), Show(Lay.ball, false), Show(Lay.ballRed, false);
  Show(Lay.b2, false), Show(Lay.b2Cursor, false), Show(Lay.b2Text, false);
}
void HidePlate() {
  Show(Lay.plate, false);
  for (int i = 0; i < kPlateLines; i++) Show(Lay.plateKey[i], false), Show(Lay.plateVal[i], false);
  for (int k = 0; k < 3; k++) Show(Lay.codeLine[k], false);
  Show(Lay.codeText, false);
}
void HideAll() {
  for (int i = 0; i < static_cast<int>(::real::sItems.size()); i++) Show(i, false);
}
void ShowFrame() {
  for (int i : {Lay.bgTop, Lay.bgBottom, Lay.panel, Lay.headBand, Lay.head}) Show(i, true);
  for (int i : Lay.descBox) Show(i, true);
  Show(0, true);
}
void Button(int item, int cursor, int text, int slot, const std::string& word, int x, bool sel) {
  Show(item, true, x, kButtonY);
  Show(cursor, sel, x - 3, kButtonY - 3);
  uint32_t id = pw::SetText(slot, word);
  const bool narrow = pw::TextWidth(id) > 136;
  if (narrow) id = ::real::NarrowText(slot, word, 136);
  SetMsg(text, id);
  Show(text, true, x + (144 - pw::TextWidth(id)) / 2, kButtonY + (narrow ? 10 : 3));
  if (sel) Show(Lay.ballRed, true, x - 22, kButtonY + 7), Show(Lay.ball, true, x - 22, kButtonY + 7);
}
void Buttons(const std::vector<std::string>& words, int cursor) {
  HideButtons();
  if (words.size() == 1) Button(Lay.b1, Lay.b1Cursor, Lay.b1Text, kSB1, words[0], 248, cursor == 0);
  else if (words.size() >= 2) {
    Button(Lay.b1, Lay.b1Cursor, Lay.b1Text, kSB1, words[0], 170, cursor == 0);
    Button(Lay.b2, Lay.b2Cursor, Lay.b2Text, kSB2, words[1], 336, cursor == 1);
  }
}

void FillHeader(const std::string& head, bool tabs, const std::string& path) {
  SetMsg(Lay.head, pw::SetText(kSHead, head));
  if (tabs) {
    const uint32_t pm = pw::SetText(kSPage, Tr(xd::online::TabTitle(g.tab)));
    const int w = pw::TextWidth(pm);
    SetMsg(Lay.page, pm);
    Show(Lay.page, true, 566 - w, 38);
    Show(Lay.pageL, true, 566 - w - 18, 42);
    Show(Lay.pageR, true, 574, 42);
  } else {
    Show(Lay.page, false), Show(Lay.pageL, false), Show(Lay.pageR, false);
  }
  int x = 83;
  for (int t = 0; t < kTabs; t++) {
    const uint32_t id = pw::SetText(kSTab + t, Tr(xd::online::TabTitle(t)), kTabFont);
    SetMsg(Lay.tabs[t], id);
    const int w = pw::TextWidth(id);
    Show(Lay.tabs[t], tabs, x, 70);
    Tint(Lay.tabs[t], t == g.tab ? 0xFF : 0x90);
    if (t == g.tab && tabs) Show(Lay.tabLine, true, x - 1, 88, w + 2);
    x += w + 13;
  }
  if (!tabs) Show(Lay.tabLine, false);
  Show(Lay.path, !path.empty());
  if (!path.empty()) {
    uint32_t pid = pw::SetText(kSPath, path, kTabFont);
    if (pw::TextWidth(pid) > 420) pid = ::real::NarrowText(kSPath, path, 420);
    SetMsg(Lay.path, pid);
    TintRgb(Lay.path, 0xF8, 0xB0, 0x30);
  }
}

void FillList(const std::vector<LR>& rows, int& cursor, int& first, int shown, bool lit = true) {
  const int n = static_cast<int>(rows.size());
  cursor = std::clamp(cursor, 0, std::max(0, n - 1));
  first = std::clamp(first, std::max(0, cursor - shown + 1), std::max(0, cursor));
  first = std::clamp(first, 0, std::max(0, n - shown));
  Show(Lay.arrowL, false), Show(Lay.arrowR, false);
  for (int k = 0; k < kRowsShown; k++) {
    const int at = first + k;
    const int y = kTop + kPitch * k, mid = y + kBarH / 2;
    const bool here = k < shown && at < n;
    const LR* r = here ? &rows[static_cast<size_t>(at)] : nullptr;
    const bool sel = lit && here && at == cursor;
    const bool grey = here && r->grey;
    Show(Lay.bar[k], sel);
    Show(Lay.label[k], here);
    if (here) {
      uint32_t lm = pw::SetText(kSLabel + k, r->label);
      int valueX = 321;
      if (r->set < 0 && (r->link || r->alignRight) && !r->value.empty()) valueX = 556 - pw::TextWidth(pw::SetText(kSValue + k, r->value));
      const int room = std::max(60, valueX - 8 - 74);
      const bool small = pw::TextWidth(lm) > room;
      if (small) lm = ::real::NarrowText(kSLabel + k, r->label, room);
      SetMsg(Lay.label[k], lm);
      Show(Lay.label[k], true, 74, small ? mid - 6 : mid - 13);
      Tint(Lay.label[k], grey ? 0x70 : 0xFF);
    }
    const bool two = here && r->set >= 0;
    Show(Lay.choice1[k], two && r->set == 0);
    Show(Lay.choice2[k], two && r->set == 1);
    Show(Lay.left[k], two), Show(Lay.right[k], two);
    if (two) {
      uint32_t lid = pw::SetText(kSLeft + k, r->left), rid = pw::SetText(kSRight + k, r->right);
      const bool narrowL = pw::TextWidth(lid) > 115, narrowR = pw::TextWidth(rid) > 115;
      if (narrowL) lid = ::real::NarrowText(kSLeft + k, r->left, 115);
      if (narrowR) rid = ::real::NarrowText(kSRight + k, r->right, 115);
      SetMsg(Lay.left[k], lid), SetMsg(Lay.right[k], rid);
      Show(Lay.left[k], true, 321 + (121 - pw::TextWidth(lid)) / 2, narrowL ? mid - 6 : mid - 13);
      Show(Lay.right[k], true, 449 + (121 - pw::TextWidth(rid)) / 2, narrowR ? mid - 6 : mid - 13);
      Tint(Lay.left[k], grey ? 0x70 : r->set == 0 ? 0xFF : 0x90), Tint(Lay.right[k], grey ? 0x70 : r->set == 1 ? 0xFF : 0x90);
      if (sel && !grey) TintRgb(r->set == 0 ? Lay.left[k] : Lay.right[k], 0xF8, 0xB0, 0x30);
    }
    const bool link = here && r->link;
    Show(Lay.link[k], link, 560, mid - 8);
    if (link) Tint(Lay.link[k], grey ? 0x70 : 0xFF);
    const bool single = here && !two && !r->value.empty();
    const bool oval = single && sel && !grey && !link && r->arrows;
    for (int p = 0; p < 3; p++) Show(Lay.wide[k][p], oval);
    Show(Lay.value[k], single);
    if (single) {
      uint32_t vm = pw::SetText(kSValue + k, r->value);
      const bool right = link || r->alignRight;
      const int room = right ? 556 - 330 : oval ? 249 - 60 : 249 - 10;
      const bool narrowV = pw::TextWidth(vm) > room;
      if (narrowV) vm = ::real::NarrowText(kSValue + k, r->value, room);
      SetMsg(Lay.value[k], vm);
      const int vw = pw::TextWidth(vm);
      Show(Lay.value[k], true, right ? 556 - vw - (link ? 8 : 0) : 321 + (249 - vw) / 2, (narrowV ? mid - 6 : mid - 13));
      if (grey) Tint(Lay.value[k], 0x70);
      else if (sel || r->hot) TintRgb(Lay.value[k], 0xF8, 0xB0, 0x30);
      else Tint(Lay.value[k], 0xFF);
    }
    if (oval) {
      Show(Lay.arrowL, true, 321 + 14, mid - 8);
      Show(Lay.arrowR, true, 321 + 249 - 24, mid - 8);
    }
  }
  Show(Lay.moreUp, first > 0);
  Show(Lay.moreDown, first + shown < n);
}

std::vector<LR> MenuRows() {
  std::vector<LR> v;
  LR how;
  how.id = "how", how.label = Tr("Connect"), how.value = ot::HowName(), how.arrows = true, how.shape = RowShape::Arrows;
  how.desc = Tr("How the two games meet: over the internet, on the same network (router or Wi-Fi), or both players here at this PC.");
  if (!ot::sHere && !ot::sLan) how.why = ot::IpWarning();
  if (ot::sLan) how.desc = Tr("Same network: nothing goes over the internet. Both games must be on the same router or Wi-Fi, or on this PC.");
  if (ot::sHere) how.desc = Tr("On this PC: both players play here, one after the other. Player 1 uses controller 1 or the keyboard, player 2 controller 2. Nothing goes over the network and nothing is saved.");
  v.push_back(how);
  LR make;
  make.id = "make", make.label = Tr("Make a room"), make.link = true, make.shape = RowShape::Link;
  make.desc = ot::sHere ? Tr("Make a room for two players, each with a controller, on this PC.") : Tr("Make a room and tell your friend its code. You choose the room's rules.");
  v.push_back(make);
  if (!ot::sHere) {
    LR join;
    join.id = "join", join.label = Tr("Join a room"), join.link = true, join.shape = RowShape::Link;
    join.desc = Tr("Join the room your friend made: type its code.");
    v.push_back(join);
    LR watch;
    watch.id = "watch", watch.label = Tr("Watch a room"), watch.link = true, watch.shape = RowShape::Link;
    watch.desc = Tr("Watch the battles of a room whose host allows watchers: type its code. The game starts again to watch, then comes back to the title.");
    watch.why = Tr("A watcher's game learns the host's internet address (IP), as a player's does.");
    v.push_back(watch);
  }
  return v;
}

LR FromRow(const xd::online::Row& r) {
  LR n;
  n.id = r.id;
  n.label = Tr(r.title);
  n.shape = xd::online::ShapeOf(r);
  const std::string cur = Tr(r.Current().label);
  switch (n.shape) {
  case RowShape::Two:
    n.left = Tr(r.options[0].label), n.right = Tr(r.options[1].label), n.set = r.current;
    break;
  case RowShape::Arrows: n.value = cur, n.arrows = true; break;
  case RowShape::Box: n.value = cur, n.arrows = true; break;
  case RowShape::Link: n.value = cur, n.link = true; break;
  case RowShape::Info: n.value = cur, n.alignRight = false; break;
  }
  std::string info = xd::online::RowInfo(r.id);
  n.desc = info.empty() ? std::string() : std::string(Tr(info.c_str()));
  if (r.id == "format") n.desc = L.rules.format.empty() || L.rules.format == xd::online::kCustomFormat
                                   ? std::string(Tr("Custom: you set every rule yourself. A ready-made format sets the rules, clauses and bans for you. A: the list of formats."))
                                   : xd::rulesets::text::FormatInfo(L.rules.format);
  if (r.id == "edited") n.desc = L.rules.editedShadows ? Tr("Allowed: Shadow Pokemon made with the save editor can come in too.") : Tr("Shadow Pokemon made with the save editor. Not allowed: a team with one can't come in.");
  if (n.shape == RowShape::Info && n.desc.empty()) n.desc = cur + ". " + Tr("The format's own: choose Custom on ROOM to change it.");
  std::string why;
  std::set<std::string> seen;
  for (const xd::online::Option& o : r.options) {
    if (o.enabled || o.why.empty() || !seen.insert(o.why).second) continue;
    why += (why.empty() ? "" : " ") + std::string(Tr(o.label)) + ": " + Tr(o.why);
  }
  if (n.shape != RowShape::Box) n.why = why;
  return n;
}

std::vector<xd::online::Row> AllRows() {
  std::vector<xd::online::Row> rows = xd::online::SettingRows(L.rules, L.pc);
  if (L.local) rows.erase(std::remove_if(rows.begin(), rows.end(), [](const xd::online::Row& r) { return r.id == "people"; }), rows.end());
  xd::online::Row setups;
  setups.id = "setups";
  setups.title = "Saved setups";
  setups.options = {{"line", "Save, load or share"}};
  rows.push_back(setups);
  if (L.local) {
    xd::online::Row cover;
    cover.id = "local_cover";
    cover.title = "Turn cards";
    cover.options = {{"on", "On"}, {"off", "Off"}};
    cover.current = L.cover ? 0 : 1;
    rows.push_back(cover);
  }
  return rows;
}
std::vector<LR> SettingsRows(int tab) {
  std::vector<LR> v;
  for (const xd::online::Row& r : xd::online::TabRows(AllRows(), tab)) {
    LR n = FromRow(r);
    if (r.id == "local_cover") n.desc = Tr("On: before each player's choice a card hides the battle until that player presses A on his controller.");
    if (r.id == "setups") n.desc = Tr("Save these settings under a name, load a saved setup, or share them with a friend as a code.");
    v.push_back(n);
  }
  if (v.empty()) {
    LR n;
    n.id = "none", n.label = Tr("Set by the format"), n.grey = true;
    n.why = Tr("Choose \"Custom (your own rules)\" on ROOM to set these yourself.");
    v.push_back(n);
  }
  return v;
}
const char* BanTitle(char kind) {
  return kind == 'p' ? Tr("BANNED POKEMON") : kind == 'm' ? Tr("BANNED MOVES") : kind == 'i' ? Tr("BANNED ITEMS") : Tr("BANNED ABILITIES");
}
std::vector<LR> BanRows() {
  std::vector<LR> v;
  const std::vector<int> banned = xd::online::Bans(L.rules, L.banKind);
  for (const auto& c : L.banChoices) {
    LR n;
    n.id = std::to_string(c.first), n.label = c.second, n.alignRight = true;
    const bool on = std::find(banned.begin(), banned.end(), c.first) != banned.end();
    n.value = on ? Tr("Banned") : Tr("Allowed");
    n.hot = on;
    v.push_back(n);
  }
  return v;
}
std::vector<xd::online::SavedSetup> sSaved;
std::vector<LR> SetupRows() {
  sSaved = xd::online::ListSetups(xd::SettingsFolder());
  std::vector<LR> v;
  for (const char* t : {"Save these settings", "Show the share code", "Paste a share code"}) {
    LR n;
    n.label = Tr(t);
    v.push_back(n);
  }
  for (const xd::online::SavedSetup& s : sSaved) {
    LR n;
    n.label = s.name, n.value = Tr("Load"), n.alignRight = true;
    v.push_back(n);
  }
  return v;
}

std::vector<std::pair<std::string, std::string>> PlateLines(std::string& rest) {
  std::vector<std::pair<std::string, std::string>> out;
  out.push_back({Tr("FORMAT"), L.rules.format.empty() || L.rules.format == xd::online::kCustomFormat ? std::string(Tr("Custom (your own rules)")) : FormatTitle(L.rules)});
  for (const std::string& line : RoomLinesTr(L.rules)) {
    const size_t c = line.find(": ");
    if (c == std::string::npos) { rest += (rest.empty() ? "" : " ") + line + "."; continue; }
    if (static_cast<int>(out.size()) < kPlateLines) out.push_back({Upper(line.substr(0, c)), line.substr(c + 2)});
    else rest += (rest.empty() ? "" : " ") + line + ".";
  }
  const std::vector<std::string> own = xd::online::CustomClauseTitles(L.rules);
  if (!own.empty()) {
    std::string t;
    for (const std::string& c : own) t += (t.empty() ? "" : ", ") + std::string(Tr(c.c_str()));
    rest += (rest.empty() ? "" : " ") + Fmt(Tr("Clauses: %s."), t.c_str());
  } else if (L.pc.formatLine != nullptr && !L.rules.format.empty() && L.rules.format != xd::online::kCustomFormat) {
    rest += (rest.empty() ? "" : " ") + Fmt(Tr("Clauses: %s."), L.pc.formatLine(L.rules, "clauses").c_str());
  }
  return out;
}
void FillPlate(const std::vector<std::pair<std::string, std::string>>& lines, int firstLine = 0) {
  Show(Lay.plate, true);
  for (int i = 0; i < kPlateLines; i++) {
    const int li = i - firstLine;
    const bool here = li >= 0 && li < static_cast<int>(lines.size());
    Show(Lay.plateKey[i], here), Show(Lay.plateVal[i], here);
    if (!here) continue;
    uint32_t kid = pw::SetText(kSPlateKey + i, lines[static_cast<size_t>(li)].first, kTabFont);
    if (pw::TextWidth(kid) > 118) kid = ::real::NarrowText(kSPlateKey + i, lines[static_cast<size_t>(li)].first, 118);
    SetMsg(Lay.plateKey[i], kid);
    TintRgb(Lay.plateKey[i], 0xF8, 0xB0, 0x30);
    const std::string val = ForFont(lines[static_cast<size_t>(li)].second, kDescFont);
    uint32_t vid = pw::SetText(kSPlateVal + i, val, kDescFont);
    if (pw::TextWidth(vid) > 366) vid = ::real::NarrowText(kSPlateVal + i, val, 366);
    SetMsg(Lay.plateVal[i], vid);
    Show(Lay.plateKey[i], true, 76, 104 + 23 * i);
    Show(Lay.plateVal[i], true, 202, 102 + 23 * i);
  }
}
void FillCode(const std::string& text) {
  for (int k = 0; k < 3; k++) Show(Lay.codeLine[k], true);
  const uint32_t id = pw::SetText(kSCode, text);
  SetMsg(Lay.codeText, id);
  Show(Lay.codeText, true, 320 - pw::TextWidth(id) / 2, 99);
  TintRgb(Lay.codeText, 0xF8, 0xB0, 0x30);
}

namespace box {
constexpr int32_t kBox = 0xAE;
constexpr int kMaxLines = 10;
void Start(const xd::online::Row& r, int rowTop) {
  std::vector<int32_t> ids;
  int widest = 0;
  g.boxValues.clear();
  for (size_t k = 0; k < r.options.size() && k < static_cast<size_t>(kMaxLines); k++) {
    const std::string word = std::string(Tr(r.options[k].label)) + (r.options[k].enabled ? "" : " (-)");
    uint32_t id = pw::SetText(kSBox + static_cast<int>(k), word);
    if (pw::TextWidth(id) > 360) id = ::real::NarrowText(kSBox + static_cast<int>(k), word, 360);
    widest = std::max(widest, pw::TextWidth(id));
    ids.push_back(static_cast<int32_t>(id));
    g.boxValues.push_back(r.options[k].value);
  }
  const int count = static_cast<int>(ids.size());
  s32 start = std::clamp(r.current, 0, count - 1);
  const int height = 37 * count + 6;
  const int y = std::clamp(rowTop - height / 2 + 15, 45, std::max(45, 470 - height + 15));
  const int x = std::max(40, std::min(::real::kValueRight + 50, 630 - (widest + 87) + 25));
  menuOpenCustom(kBox, windowGetActiveID(), &start, 0, 0, 6, static_cast<uint8_t>(0), ids.data(), static_cast<s32>(count), static_cast<s32>(count), static_cast<uint8_t>(1), 1);
  ::real::menuSetPosition(kBox, static_cast<s16>(x), static_cast<s16>(y));
  g.boxOpen = true;
  g.boxRow = r.id;
  std::fprintf(stderr, "[online lobby page] %s: the game's choice box with %d line(s)\n", r.id.c_str(), count);
}
int Tick(uint16_t pressed, bool& closed, bool& moved) {
  closed = moved = false;
  const int count = static_cast<int>(g.boxValues.size());
  if (pressed & (PAD_BUTTON_UP | PAD_BUTTON_DOWN)) {
    const int at = std::clamp(static_cast<int>(::real::menuGetCursor(kBox)), 0, count - 1);
    ::real::menuSetCursor(kBox, static_cast<s8>((pressed & PAD_BUTTON_UP) ? (at + count - 1) % count : (at + 1) % count));
    moved = true;
  }
  if ((pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) == 0) return -1;
  const s32 at = ::real::menuGetCursor(kBox);
  menuCloseCustom(kBox, 0, 0);
  g.boxOpen = false;
  closed = true;
  return (pressed & PAD_BUTTON_A) ? static_cast<int>(at) : -1;
}
}

void BoxDesc() {
  const int at = std::clamp(static_cast<int>(::real::menuGetCursor(box::kBox)), 0, std::max(0, static_cast<int>(g.boxValues.size()) - 1));
  for (const auto& x : AllRows()) {
    if (x.id != g.boxRow || at >= static_cast<int>(x.options.size())) continue;
    const xd::online::Option& o = x.options[static_cast<size_t>(at)];
    std::string white;
    if (x.id == "format") white = o.value.empty() ? std::string(Tr("Custom: you set every rule yourself.")) : xd::rulesets::text::FormatInfo(o.value);
    else white = std::string(Tr(o.label));
    FillDesc(o.enabled ? std::string() : std::string(Tr(o.why)), white);
  }
}
bool SetOption(const std::string& id, const std::string& value, std::string& why) {
  if (id == "format") {
    if (xd::online::SelectFormat(L.rules, value, L.pc)) return true;
    for (const auto& f : L.pc.formats) if (f.id == value) why = std::string(Tr(f.name.c_str())) + ": " + Tr(f.why.c_str());
    return false;
  }
  for (int guard = 0; guard < 16; guard++) {
    const std::vector<xd::online::Row> rows = xd::online::SettingRows(L.rules, L.pc);
    const xd::online::Row* r = nullptr;
    for (const auto& x : rows) if (x.id == id) r = &x;
    if (r == nullptr) return false;
    if (r->Current().value == value) return guard > 0;
    for (const auto& o : r->options) if (o.value == value && !o.enabled) { why = std::string(Tr(o.label)) + ": " + Tr(o.why); return false; }
    if (!xd::online::Cycle(L.rules, id, 1, L.pc)) return false;
  }
  return false;
}

std::string MessageOf(const std::string& text) {
  const std::vector<std::string> lines = ::real::Wrap(text, 440);
  std::string out;
  for (size_t i = 0; i < lines.size(); i++) {
    if (i > 0) out += (i % 3 == 0) ? "\f" : "\n";
    out += lines[i];
  }
  return out;
}
void OpenMessage(const std::string& text) {
  const uint32_t id = pw::SetText(kSMsg, MessageOf(text), 0);
  ::real::winMsgOpen(2, reinterpret_cast<void*>(static_cast<uintptr_t>(id)), false, true);
  g.msgStep = 1, g.msgFrames = 0;
  std::fprintf(stderr, "[online lobby page] message in the game's window: %s\n", text.c_str());
}
void CloseMessage() {
  if (g.msgStep != 0) ::real::winMsgClose(false);
  g.msgStep = 0;
}

std::vector<LR> sRows;
int sShown = kRowsShown;

bool IsReal() {
  if (L.sub != nullptr) return false;
  switch (L.step) {
  case Step::Menu: case Step::Settings: case Step::Bans: case Step::Setups: case Step::Message: case Step::HostView: case Step::JoinView: case Step::Typing: case Step::Team: case Step::SavePick:
  case Step::Choose: case Step::TeamCheck: case Step::Preview: case Step::Restart: case Step::Ready: case Step::Group: return true;
  case Step::Connect: return L.conn != nullptr;
  case Step::Address: return L.conn != nullptr;
  default: return false;
  }
}

void FillPlateText(const std::vector<std::pair<std::string, bool>>& paras, int firstLine = 0) {
  Show(Lay.plate, true);
  std::vector<std::pair<std::string, int>> lines;
  for (const auto& p : paras) {
    const int colour = p.second ? 1 : 0;
    for (const std::string& l : ::real::Wrap(ForFont(p.first, kDescFont), 360, kDescFont)) lines.push_back({l, colour});
  }
  for (int i = 0; i < kPlateLines; i++) {
    Show(Lay.plateKey[i], false);
    const int li = i - firstLine;
    const bool here = li >= 0 && li < static_cast<int>(lines.size());
    Show(Lay.plateVal[i], here);
    if (!here) continue;
    SetMsg(Lay.plateVal[i], pw::SetText(kSPlateVal + i, lines[static_cast<size_t>(li)].first, kDescFont));
    Show(Lay.plateVal[i], true, 140, 102 + 23 * i);
    if (lines[static_cast<size_t>(li)].second == 1) TintRgb(Lay.plateVal[i], 0xF8, 0xB0, 0x30);
    else Tint(Lay.plateVal[i], 0xFF);
  }
}
std::string Names(const std::vector<std::string>& v) {
  std::string t;
  for (const std::string& s : v) t += (t.empty() ? "" : ", ") + s;
  return t;
}
std::string EntryName(const xd::trade::Entry& e) {
  return e.card.name + (e.card.name != e.card.species && !Plain(e.card.species).empty() ? " (" + e.card.species + ")" : "");
}
void FillPickList(std::vector<LR> rows, int& cursor, int& first, const std::string& button) {
  sRows = std::move(rows);
  sShown = kRowsShown - 1;
  const int n = static_cast<int>(sRows.size());
  cursor = std::clamp(cursor, 0, n);
  int listCursor = std::min(cursor, std::max(0, n - 1));
  FillList(sRows, listCursor, first, sShown, cursor < n);
  if (!button.empty()) Button(Lay.b1, Lay.b1Cursor, Lay.b1Text, kSB1, button, 248, cursor == n);
}
std::string OrderWord(int k) { return Fmt(Tr("No. %d"), k); }

bool PcBoxWanted(int slot);
bool FillTeamSteps(const std::string& room) {
  const std::string who = L.local ? Fmt(Tr("Player %d"), (L.step == Step::Preview ? L.pvPlayer : L.player) + 1) : room;
  switch (L.step) {
  case Step::Choose: {
    const bool fromSave = L.rules.team == "save";
    const int n = fromSave ? static_cast<int>(L.entries.size()) : static_cast<int>(L.species.size());
    const int count = fromSave ? static_cast<int>(L.picked.size()) : static_cast<int>(L.chosenSpecies.size());
    std::vector<std::string> names;
    for (int k = 0; k < count; k++) names.push_back(fromSave ? L.entries[static_cast<size_t>(L.picked[static_cast<size_t>(k)])].card.name : SpeciesName(L.chosenSpecies[static_cast<size_t>(k)]));
    std::string path = (L.local ? who + " > " : std::string()) + Fmt(Tr("CHOSEN %d/%d"), count, MaxTeam()) + (names.empty() ? "" : ": " + Names(names));
    FillHeader(fromSave ? Tr("YOUR TEAM") : Tr("PICK YOUR TEAM"), false, path);
    if (pw::TextWidth(pw::SetText(kSPath, path, kTabFont)) > 420) SetMsg(Lay.path, ::real::NarrowText(kSPath, path, 420)), TintRgb(Lay.path, 0xF8, 0xB0, 0x30);
    std::vector<LR> rows;
    for (int i = 0; i < n; i++) {
      LR r;
      r.alignRight = true;
      if (fromSave) {
        const xd::trade::Entry& e = L.entries[static_cast<size_t>(i)];
        const auto at = std::find(L.picked.begin(), L.picked.end(), i);
        r.label = EntryName(e);
        r.grey = !L.entryWhy[static_cast<size_t>(i)].empty();
        r.why = L.entryWhy[static_cast<size_t>(i)];
        const std::string where = e.box < 0 ? std::string(Tr("Party")) : Fmt(Tr("Box %d"), e.box + 1);
        r.value = at != L.picked.end() ? OrderWord(static_cast<int>(at - L.picked.begin()) + 1) : Fmt(Tr("Lv %d"), static_cast<int>(e.card.level)) + "  " + where;
        r.hot = at != L.picked.end();
      } else {
        const uint16_t id = L.species[static_cast<size_t>(i)];
        const auto at = std::find(L.chosenSpecies.begin(), L.chosenSpecies.end(), id);
        r.label = SpeciesName(id);
        if (at != L.chosenSpecies.end()) r.value = OrderWord(static_cast<int>(at - L.chosenSpecies.begin()) + 1), r.hot = true;
        else if (L.rulesData) r.value = Fmt(Tr("Gen %d"), xd::online::SpeciesGenOfRow(L.rulesData->rules, id));
      }
      rows.push_back(r);
    }
    FillPickList(rows, L.cursor, L.listTop, count >= 1 ? Tr("DONE") : Tr("PICK ONE FIRST"));
    std::string orange = L.pickWhy, white;
    if (L.cursor == n) white = count >= 1 ? Tr("Done: this is your team, in this order (the first one leads).") : Tr("Pick at least one Pokemon.");
    else if (fromSave) {
      const xd::trade::Entry& e = L.entries[static_cast<size_t>(L.cursor)];
      const std::string& why = L.entryWhy[static_cast<size_t>(L.cursor)];
      if (!why.empty()) orange = why;
      std::vector<std::string> moves;
      for (int m = 0; m < 4; m++) if (!Plain(e.card.moves[m]).empty()) moves.push_back(e.card.moves[m]);
      white = Fmt(Tr("Nature: %s."), Plain(e.card.nature).c_str()) + " " + Fmt(Tr("Moves: %s."), Names(moves).c_str()) + " " +
              Fmt(Tr("Item: %s."), (Plain(e.card.item).empty() ? std::string(Tr("none")) : e.card.item).c_str());
      if (L.rules.level != "asis") white += " " + Fmt(Tr("Levels: %s."), LevelsText(L.rules).c_str());
    } else {
      white = Tr("The room sets its level and moves; the game gives it the moves a wild one of that level knows.");
    }
    bool boxToo = false;
    if (fromSave) for (size_t k = 0; k < L.slots.size(); k++) boxToo = boxToo || (L.slots[k].ok && PcBoxWanted(static_cast<int>(k)));
    FillDesc(orange, white + " " + Tr("A: pick / un-pick   Left / right: page") + (boxToo ? std::string("   ") + Tr("X: choose in the PC box") : std::string()));
    return true;
  }
  case Step::TeamCheck: {
    HideList();
    FillHeader(Tr("YOUR TEAM"), false, std::string(Tr("CHECKED AGAINST THE ROOM'S RULES")) + ": " + FormatTitle(L.rules));
    std::set<int> bad;
    for (const auto& p : L.tcProblems) if (p.member >= 0) bad.insert(p.member);
    std::vector<std::pair<std::string, std::string>> lines;
    for (int k = 0; k < static_cast<int>(L.picked.size()) && k < kPlateLines; k++) {
      const xd::trade::Entry& e = L.entries[static_cast<size_t>(L.picked[static_cast<size_t>(k)])];
      std::string v = Tr("OK");
      for (const auto& p : L.tcProblems) if (p.member == k) { v = ProblemText(p); break; }
      lines.push_back({Upper(e.card.name), v});
    }
    FillPlate(lines);
    for (int k = 0; k < static_cast<int>(lines.size()); k++) {
      if (bad.count(k)) TintRgb(Lay.plateVal[k], 0xF8, 0x60, 0x40);
      else Tint(Lay.plateVal[k], 0xFF);
    }
    Buttons({Tr("PICK AGAIN")}, 0);
    const int broken = static_cast<int>(bad.size());
    FillDesc(broken > 0 ? Fmt(Tr("This team can't enter: %d Pokemon break the room's rules."), broken) : std::string(Tr("This team can't enter: it does not fit the room's rules.")),
             std::string(Tr("Change the team in your save, or pick another save. Your Pokemon are never changed by the room.")) + " " + Tr("B: leave the room."));
    return true;
  }
  case Step::Preview: {
    if (L.local && L.pvCard) {
      HideList();
      FillHeader(Fmt(Tr("PLAYER %d'S TURN"), L.pvPlayer + 1), false, Tr("TEAM PREVIEW"));
      FillPlateText({{Fmt(Tr("Team preview: player %d picks the Pokemon he battles with. Player %d, look away."), L.pvPlayer + 1, 2 - L.pvPlayer), false}}, 2);
      Buttons({Fmt(Tr("PLAYER %d"), L.pvPlayer + 1)}, 0);
      FillDesc("", Fmt(Tr("Press A on controller %d."), L.pvPlayer + 1));
      return true;
    }
    std::vector<int> team, other;
    if (L.local) team = LocalPreviewTeam(L.pvPlayer), other = LocalPreviewTeam(1 - L.pvPlayer);
    else team = L.pvMine, other = L.peer.pvIds;
    const bool haveFriend = L.local || (L.peer.pvTeam && !L.peer.pvIds.empty());
    const int n = static_cast<int>(team.size());
    const int want = PreviewWant(n);
    const std::vector<int>& chosen = (!L.local && L.pvLocked) ? L.pvOrder : L.pvChosen;
    std::vector<LR> rows;
    for (int k = 0; k < n; k++) {
      LR r;
      r.label = PreviewName(team[static_cast<size_t>(k)]);
      r.alignRight = true;
      const auto at = std::find(chosen.begin(), chosen.end(), k);
      if (at != chosen.end()) r.value = OrderWord(static_cast<int>(at - chosen.begin()) + 1), r.hot = true;
      rows.push_back(r);
    }
    std::vector<std::string> theirs;
    for (int id : other) theirs.push_back(PreviewName(id));
    FillHeader(Tr("TEAM PREVIEW"), false, (L.local ? Fmt(Tr("PLAYER %d'S TEAM"), 2 - L.pvPlayer) : std::string(Tr("YOUR FRIEND'S TEAM"))) + ": " +
                                              (theirs.empty() ? std::string(Tr("waiting...")) : Names(theirs)));
    const int picked = static_cast<int>(L.pvChosen.size());
    const bool locked = !L.local && L.pvLocked;
    FillPickList(rows, L.cursor, L.listTop, locked ? Tr("WAITING...") : picked == want ? Tr("LOCK IN") : Fmt(Tr("PICK %d MORE"), want - picked));
    if (locked) Show(Lay.b1Cursor, false), Show(Lay.ball, false), Show(Lay.ballRed, false);
    std::string orange;
    const bool timed = !L.local && (L.rules.previewSeconds > 0 || std::getenv("XD_ONLINE_TEST_PREVIEW_MS") != nullptr);
    if (timed && !locked) {
      const long leftMs = static_cast<long>(std::chrono::duration_cast<std::chrono::milliseconds>(L.pvDeadline - std::chrono::steady_clock::now()).count());
      orange = Fmt(Tr("Time left: %d s"), static_cast<int>(std::max(0L, (leftMs + 999) / 1000)));
    }
    std::string white = Fmt(Tr("Pick %d of your %d, the one you lead with first."), want, n);
    if (locked) white = L.peer.pvCommit ? Tr("Revealing the picks...") : Tr("Locked in. Waiting for your friend...");
    else if (!haveFriend) white = Tr("Waiting for your friend...");
    FillDesc(orange, white);
    return true;
  }
  case Step::Restart: {
    HideList();
    FillHeader(Tr("A RESTART IS NEEDED"), false, L.local ? std::string(Tr("On this PC")) : room);
    const std::vector<std::string> leftovers = RestartLeftovers();
    const bool cures = leftovers.empty();
    std::vector<std::pair<std::string, bool>> paras;
    for (const std::string& r : L.verdict.restart) {
      if (!cures && r.compare(0, 40, "The game restarts without the mods the r") == 0) continue;
      paras.push_back({TrVerdictLine(r), true});
    }
    if (!cures) {
      std::string t = Tr("A restart alone can't fix this:");
      for (const std::string& r : leftovers) t += " " + TrVerdictLine(r);
      paras.push_back({t, false});
    }
    FillPlateText(paras);
    if (cures) Buttons({Tr("RESTART"), Tr("BACK")}, L.cursor);
    else Buttons({Tr("BACK")}, 0);
    FillDesc(cures ? std::string() : std::string(Tr("A restart alone can't fix this.")),
             cures ? Tr("The game starts again with the room's data and comes back to this room by itself (you wait through the opening again). Your saves stay as they are.")
                   : Tr("B: back"));
    return true;
  }
  case Step::Address: {
    HideList();
    FillHeader(L.host ? Tr("YOUR ROOM") : Tr("JOINING A ROOM"), false, Tr("THE OTHER PC'S ADDRESS"));
    FillCode(L.addr.typed.empty() ? std::string("_") : L.addr.typed + "_");
    for (int c = 0; c < 14; c++) {
      const std::string t = c < 12 ? std::string(1, ot::kAddrKeys[c]) : c == 12 ? std::string(Tr("DEL")) : std::string(Tr("OK"));
      const uint32_t tid = pw::SetText(kSLabel + c, t);
      SetMsg(Lay.keyCell[c], tid);
      const int col = c % ot::kAddrCols, row = c / ot::kAddrCols;
      const int cx = c == 13 ? 320 : c == 12 ? 140 + 60 * 5 + 30 : 140 + 60 * col;
      const int y = c == 13 ? 148 + 32 * 3 : 148 + 40 * row;
      const int w = pw::TextWidth(tid);
      Show(Lay.keyCell[c], true, cx - w / 2, y);
      if (c == L.addr.key) {
        TintRgb(Lay.keyCell[c], 0xF8, 0xB0, 0x30);
        const int pw2 = std::max(16, w + 12);
        Show(Lay.keySel[0], true, cx - pw2 / 2 - 14, y - 1);
        Show(Lay.keySel[1], true, cx - pw2 / 2, y - 1, pw2);
        Show(Lay.keySel[2], true, cx + pw2 / 2, y - 1);
      } else {
        Tint(Lay.keyCell[c], 0xFF);
      }
    }
    FillDesc(L.addr.error, Tr("Type the other PC's address (its screen shows it). Use this only when the game does not find the other one by itself. START: OK   B: back"));
    return true;
  }
  case Step::Ready: {
    HideList();
    FillHeader(Tr("READY TO BATTLE?"), false, Tr("On this PC"));
    std::string rest;
    std::vector<std::pair<std::string, std::string>> lines = PlateLines(rest);
    if (lines.size() > 5) lines.resize(5);
    lines.push_back({Tr("PLAYER 1"), Fmt(Tr("%d Pokemon"), L.p1Count)});
    lines.push_back({Tr("PLAYER 2"), Fmt(Tr("%d Pokemon"), LocalCountNow())});
    lines.push_back({Tr("TURN CARDS"), L.cover ? Tr("On") : Tr("Off")});
    FillPlate(lines);
    Buttons({Tr("START"), Tr("TEAMS AGAIN")}, L.cursor);
    FillDesc(xd::online::SecondControllerPresent() ? std::string() : std::string(Tr("No second controller is connected. Player 2 needs one: the keyboard and the first controller are player 1.")),
             Tr("START: the battle begins. TEAMS AGAIN: both players choose their teams again. B: leave the room."));
    return true;
  }
  default: return false;
  }
}

bool TickTeamSteps(uint16_t held, uint16_t pressed, uint16_t rep) {
  if (L.step == Step::Restart || L.step == Step::Ready || (L.step == Step::Preview && L.local && L.pvCard) || L.step == Step::TeamCheck) {
    if (rep & PAD_BUTTON_LEFT) rep = static_cast<uint16_t>((rep & ~PAD_BUTTON_LEFT) | PAD_BUTTON_UP);
    if (rep & PAD_BUTTON_RIGHT) rep = static_cast<uint16_t>((rep & ~PAD_BUTTON_RIGHT) | PAD_BUTTON_DOWN);
  }
  PortMenuInput in{held, pressed, rep};
  const Screen sc = ScreenNow();
  switch (L.step) {
  case Step::Choose: return StepChoose(nullptr, sc, &in);
  case Step::TeamCheck: return StepTeamCheck(nullptr, sc, &in);
  case Step::Preview: return L.local ? StepLocalPreview(nullptr, sc, &in) : StepPreview(nullptr, sc, &in);
  case Step::Restart: return StepRestart(nullptr, sc, &in);
  case Step::Address: return StepAddress(nullptr, sc, &in);
  case Step::Ready: return StepReady(nullptr, sc, &in);
  default: return true;
  }
}

std::vector<std::string> JoinItems();

void Fill() {
  if (!IsReal()) { HideAll(); return; }
  ShowFrame();
  HidePlate(), HideButtons();
  for (int c = 0; c < kKeyCells; c++) Show(Lay.keyCell[c], false);
  for (int k = 0; k < 3; k++) Show(Lay.keySel[k], false);
  const std::string room = L.local ? std::string() : L.code.empty() ? std::string() : Fmt(Tr("Room %s"), xdnet::formatRoomCode(L.code).c_str());
  switch (L.step) {
  case Step::Group: {
    FillHeader(Tr("THE ROOM"), false, room);
    std::vector<LR> rows;
    for (const GroupRow& gr : GroupRows()) {
      LR n;
      n.label = gr.label, n.value = gr.value, n.alignRight = true, n.grey = gr.grey;
      rows.push_back(n);
    }
    sRows = rows;
    sShown = kRowsShown;
    static int first = 0;
    FillList(sRows, sGroup.cursor, first, sShown);
    const std::string line = GroupLine();
    if (sGroup.question >= 0) FillDesc(line, "");
    else FillDesc("", line.empty() ? std::string(Tr("A: challenge someone, or watch a battle   B: to Leave the room")) : line);
    return;
  }
  case Step::Menu: {
    FillHeader(Tr("BATTLE A FRIEND"), false, "");
    sRows = MenuRows();
    sShown = kRowsShown;
    g.menuCursor = std::clamp(g.menuCursor, 0, static_cast<int>(sRows.size()) - 1);
    int first = 0;
    FillList(sRows, g.menuCursor, first, sShown);
    const LR& r = sRows[static_cast<size_t>(g.menuCursor)];
    FillDesc(!g.why.empty() ? g.why : r.why, r.desc);
    return;
  }
  case Step::Settings: {
    if (g.pickOpen) {
      std::string title;
      std::vector<LR> rows;
      for (const auto& x : AllRows()) {
        if (x.id != g.pickRow) continue;
        title = Upper(Tr(x.title));
        for (size_t k = 0; k < x.options.size(); k++) {
          LR n;
          n.label = Tr(x.options[k].label), n.grey = !x.options[k].enabled, n.why = x.options[k].enabled ? std::string() : std::string(Tr(x.options[k].why));
          if (static_cast<int>(k) == x.current) n.value = Tr("In use"), n.alignRight = true;
          rows.push_back(n);
        }
      }
      FillHeader(title, false, std::string(Tr("ROOM SETTINGS")) + " > " + title);
      sRows = rows;
      sShown = kRowsShown;
      FillList(sRows, g.pickCursor, g.pickFirst, sShown);
      FillDesc(g.why, Tr("A: take it   B: back"));
      if (!sRows.empty() && sRows[static_cast<size_t>(g.pickCursor)].grey) FillDesc(sRows[static_cast<size_t>(g.pickCursor)].why, "");
      return;
    }
    FillHeader(Tr("ROOM SETTINGS"), true, "");
    sRows = SettingsRows(g.tab);
    sShown = kRowsShown - 1;
    const int n = static_cast<int>(sRows.size());
    int& cur = g.tabCursor[g.tab];
    int& first = g.tabFirst[g.tab];
    cur = std::clamp(cur, 0, n);
    int listCursor = std::min(cur, n - 1);
    FillList(sRows, listCursor, first, sShown, cur < n);
    Button(Lay.b1, Lay.b1Cursor, Lay.b1Text, kSB1, L.local ? Tr("START") : Tr("MAKE THE ROOM"), 248, cur == n);
    if (cur == n) FillDesc(g.why, L.local ? Tr("Start: player 1 chooses a team, then player 2. START works on every page.") : Tr("Make the room with these settings and get its code. START works on every page."));
    else FillDesc(!g.why.empty() ? g.why : sRows[static_cast<size_t>(cur)].why, sRows[static_cast<size_t>(cur)].desc);
    return;
  }
  case Step::Bans: {
    const std::string title = BanTitle(L.banKind);
    FillHeader(title, false, std::string(Tr("ROOM SETTINGS")) + " > " + Tr("BANS") + " > " + title);
    sRows = BanRows();
    sShown = kRowsShown;
    FillList(sRows, L.banCursor, L.banTop, sShown);
    const std::vector<int> banned = xd::online::Bans(L.rules, L.banKind);
    std::string list;
    for (int id : banned) { const std::string nm = BanName(L.banKind, id); list += (list.empty() ? "" : ", ") + (nm.empty() ? "#" + std::to_string(id) : nm); }
    FillDesc(banned.empty() ? std::string() : Fmt(Tr("Banned (%d): %s"), static_cast<int>(banned.size()), list.c_str()),
             banned.empty() ? std::string(Tr("Nothing is banned on this list yet. A: ban or allow   Left / right: 10 at a time")) : std::string());
    return;
  }
  case Step::Setups: {
    FillHeader(Tr("SAVED SETUPS"), false, std::string(Tr("ROOM SETTINGS")) + " > " + Tr("SAVED SETUPS"));
    sRows = SetupRows();
    sShown = kRowsShown;
    FillList(sRows, L.setupCursor, L.setupTop, sShown);
    const int sel = L.setupCursor;
    std::string white = L.setupNote;
    if (white.empty()) {
      if (sel == 0) white = Tr("Saves the room's settings under the next free name (Setup 1, Setup 2 ...).");
      else if (sel == 1) white = Tr("Shows these settings as a code your friend can paste on this page.");
      else if (sel == 2) white = Tr("Takes the settings from a share code you copied (it starts with XD9).");
      else if (sel >= 3 && sel - 3 < static_cast<int>(sSaved.size())) white = xd::online::RulesText(sSaved[static_cast<size_t>(sel - 3)].rules) + " " + Tr("A: load   X: delete");
    }
    FillDesc(L.setupCode, white);
    return;
  }
  case Step::Typing: {
    HideList();
    FillHeader(g.watch ? Tr("WATCH A ROOM") : Tr("JOIN A ROOM"), false, "");
    std::string shown;
    for (int i = 0; i < ot::kCodeLen; i++) shown += i < static_cast<int>(L.typed.size()) ? L.typed[static_cast<size_t>(i)] : '_';
    FillCode(xdnet::formatRoomCode(shown));
    L.key = std::clamp(L.key, 0, kKeyCells - 1);
    for (int c = 0; c < kKeyCells; c++) {
      const char* act[kKeyActions] = {Tr("DEL"), Tr("PASTE"), Tr("OK")};
      const std::string t = c < kKeyChars ? std::string(1, ot::kAlphabet[c]) : std::string(act[c - kKeyChars]);
      const uint32_t tid = pw::SetText(kSLabel + c, t);
      SetMsg(Lay.keyCell[c], tid);
      const int col = c < kKeyChars ? c % kKeyCols : c - kKeyChars, row = c < kKeyChars ? c / kKeyCols : 4;
      const int cx = c < kKeyChars ? 108 + 44 * col + 11 : 160 + 160 * col;
      const int w = pw::TextWidth(tid);
      Show(Lay.keyCell[c], true, cx - w / 2, 148 + 32 * row);
      const bool full = static_cast<int>(L.typed.size()) == ot::kCodeLen;
      if (c == L.key) {
        TintRgb(Lay.keyCell[c], 0xF8, 0xB0, 0x30);
        const int pw2 = std::max(16, w + 12);
        Show(Lay.keySel[0], true, cx - pw2 / 2 - 14, 147 + 32 * row);
        Show(Lay.keySel[1], true, cx - pw2 / 2, 147 + 32 * row, pw2);
        Show(Lay.keySel[2], true, cx + pw2 / 2, 147 + 32 * row);
      } else {
        Tint(Lay.keyCell[c], c == kKeyChars + 2 && !full ? 0x70 : 0xFF);
      }
    }
    if (g.watch) FillDesc(!g.why.empty() ? g.why : std::string(Tr("A watcher's game learns the host's internet address (IP).")),
                          Tr("Type the code of the room to watch. START or OK: the game starts again and watches the room's battles. B rubs out."));
    else FillDesc(g.why, Tr("Type the room code your friend sent you (6 symbols; you can also type it on the PC's keyboard). B rubs out, START or OK joins. PASTE takes a code you copied."));
    return;
  }
  case Step::Team: {
    HideList();
    FillHeader(Tr("TEAMS"), false, L.local ? Fmt(Tr("Player %d"), L.player + 1) : room);
    std::string rest;
    std::vector<std::pair<std::string, std::string>> lines = PlateLines(rest);
    FillPlate(lines);
    Buttons({Tr("CONTINUE")}, 0);
    FillDesc("", L.rules.team == "preset" ? Tr("The game gives you both a preset team.") :
                 L.rules.team == "draft" ? Tr("You and your friend take turns picking Pokemon from a shared pool. The draft starts when the battle starts.") :
                                           Tr("You are offered random Pokemon to pick from. The offers come when the battle starts."));
    return;
  }
  case Step::SavePick: {
    FillHeader(Tr("YOUR TEAM"), false, L.local ? Fmt(Tr("Player %d"), L.player + 1) + " > " + Tr("WHICH SAVE?") : std::string(Tr("WHICH SAVE IS YOUR TEAM FROM?")));
    std::vector<LR> rows;
    for (const Slot& sl : L.slots) {
      LR n;
      n.label = sl.name, n.alignRight = true;
      n.value = sl.ok ? sl.trainer : std::string(Tr("can't be used"));
      n.grey = !sl.ok, n.why = sl.why;
      rows.push_back(n);
    }
    sRows = rows;
    sShown = kRowsShown;
    int first = 0;
    FillList(sRows, L.slotCursor, first, sShown);
    const LR* cur = sRows.empty() ? nullptr : &sRows[static_cast<size_t>(L.slotCursor)];
    FillDesc(cur != nullptr && cur->grey ? cur->why : std::string(), Tr("The Pokemon of the save you choose: its party and PC boxes. Your save is never changed by the room."));
    return;
  }
  case Step::Message: {
    FillHeader(Tr("BATTLE A FRIEND"), false, "");
    HideList();
    FillDesc("", "");
    if (g.msgStep == 0) OpenMessage(L.message);
    return;
  }
  case Step::Connect: {
    HideList();
    const xdnet::ConnectionStatus st = L.conn->status();
    const bool failed = st.phase == xdnet::Phase::Failed;
    FillHeader(L.host ? Tr("YOUR ROOM") : Tr("JOINING A ROOM"), false, room);
    FillCode(xdnet::formatRoomCode(L.code));
    if (L.host) {
      std::string rest;
      std::vector<std::pair<std::string, std::string>> lines = PlateLines(rest);
      if (static_cast<int>(lines.size()) > kPlateLines - 2) lines.resize(kPlateLines - 2);
      FillPlate(lines, 2);
    }
    const std::string status = st.lan ? ot::LanStatus(st, L.host) : st.text + (st.detail.empty() ? "" : " " + st.detail);
    FillDesc(failed ? status : (!st.lan ? std::string(ot::IpWarning()) : std::string()),
             failed ? std::string(Tr("B: back")) : status + (st.lan ? std::string(" ") + Tr("Y: type the other PC's address.") : std::string()));
    return;
  }
  case Step::HostView: {
    HideList();
    FillHeader(Tr("YOUR FRIEND HAS JOINED"), false, room);
    std::string rest;
    FillPlate(PlateLines(rest));
    FillDesc("", std::string(Tr("Your friend is reading the settings. Waiting for them to accept...")) + " " + Tr("B: close the room."));
    return;
  }
  case Step::JoinView: {
    HideList();
    const bool ok = L.verdict.Ok();
    FillHeader(ok ? Tr("THE ROOM'S SETTINGS") : Tr("JOIN A ROOM"), false, room);
    std::string rest;
    FillPlate(PlateLines(rest));
    std::vector<std::string> words;
    for (const std::string& it : JoinItems()) words.push_back(Upper(Tr(it.c_str())));
    g.button = std::clamp(g.button, 0, static_cast<int>(words.size()) - 1);
    Buttons(words, g.button);
    std::string orange, white = rest;
    if (!ok) orange = Tr("You can't join this room yet:");
    for (const std::string& r : L.verdict.refuse) orange += (orange.empty() ? "" : " ") + TrVerdictLine(r);
    for (const std::string& r : L.verdict.restart) white = TrVerdictLine(r) + (white.empty() ? "" : " ") + white;
    if (ok && L.rules.format == xd::online::kCustomFormat && L.rules.customFormat.empty()) white = std::string(Tr("Reading the room's rules...")) + " " + white;
    FillDesc(orange, white);
    return;
  }
  case Step::Ready: {
    if (L.local) { FillTeamSteps(room); return; }
    HideList();
    FillHeader(Tr("READY TO BATTLE?"), false, room);
    std::string rest;
    std::vector<std::pair<std::string, std::string>> lines = PlateLines(rest);
    if (lines.size() > 5) lines.resize(5);
    const int mine = L.rules.team == "save" ? static_cast<int>(L.picked.size()) : L.rules.team.compare(0, 4, "free") == 0 ? static_cast<int>(L.chosenSpecies.size()) : 0;
    lines.push_back({Tr("YOUR TEAM"), mine > 0 ? Fmt(Tr("%d Pokemon"), mine) : std::string(Tr("chosen"))});
    lines.push_back({Tr("FRIEND'S TEAM"), L.peer.teamCount < 0 ? std::string(Tr("choosing...")) : L.peer.teamCount > 0 ? Fmt(Tr("%d Pokemon"), L.peer.teamCount) : std::string(Tr("chosen"))});
    lines.push_back({Tr("YOUR FRIEND"), L.peer.ready ? Tr("ready") : Tr("not ready yet")});
    FillPlate(lines);
    if (L.iReady) Buttons({Tr("WAITING...")}, -1);
    else Buttons({Tr("READY"), Tr("TRAINER CARD")}, g.button);
    FillDesc("", L.iReady ? std::string(Tr("Waiting for your friend. B: not ready.")) : std::string(Tr("READY when your team is set. TRAINER CARD: what your friend sees of you. B: leave the room.")));
    return;
  }
  default:
    if (!FillTeamSteps(room)) HideAll();
    return;
  }
}

int JoinTyped();
bool GameKeyboardWanted() {
  const char* e = std::getenv("XD_LOBBY_GAME_KEYBOARD");
  if (e != nullptr && e[0] != 0) return e[0] == '1';
  return !xd::TestRun();
}
void AskGameKeyboard(bool watch) {
  gKeyboard = GameKeyboard{};
  gKeyboard.phase = 1, gKeyboard.watch = watch;
  g.closing = true, gClose = true;
  Note(std::string("room code: the game's keyboard opens over the title (") + (watch ? "watch a room" : "join a room") + ")");
  xd::titlejob::Ask("room code keyboard", [] {
    static uint16_t name[16];
    std::memset(name, 0, sizeof name);
    const std::string title = gKeyboard.watch ? std::string(Tr("Code of the room to watch?")) : std::string(Tr("The room's code?"));
    menuNameEntryPortTitle = pw::SetText(kSKeyboard, title);
    menuNameEntryPortMaxLen = ot::kCodeLen;
    std::fprintf(stderr, "[online lobby] room code: the game's name keyboard opens (mode 6, %d symbols, title text %08x)\n", ot::kCodeLen,
                 static_cast<unsigned>(menuNameEntryPortTitle));
    const int32_t changed = menuNameEntryOpen(6, reinterpret_cast<intptr_t>(name));
    menuNameEntryPortTitle = 0, menuNameEntryPortMaxLen = 0;
    std::string typed;
    for (int i = 0; i < 15 && name[i] != 0; i++) typed += name[i] < 0x80 ? static_cast<char>(name[i]) : '?';
    gKeyboard.typed = typed, gKeyboard.phase = 2;
    std::fprintf(stderr, "[online lobby] room code: the keyboard closed (%s): \"%s\"\n", changed ? "a name given" : "nothing given", typed.c_str());
  });
}
bool PcBoxWanted(int slot) {
  const char* e = std::getenv("XD_LOBBY_PCBOX");
  const bool forced = e != nullptr && e[0] == '1';
  if (e != nullptr && e[0] == '0') return false;
  if (xd::TestRun() && !forced) return false;
  if (!IsReal() || (!sPageFromTitle && !forced) || sGroup.on || L.rules.team != "save") return false;
  if (slot < 0 || slot >= static_cast<int>(L.slots.size())) return false;
  std::error_code ec;
  if (!std::filesystem::equivalent(L.slots[static_cast<size_t>(slot)].root, xd::CardRoot(), ec) || ec) return false;
  return true;
}
int EntryAt(int box, int place) {
  for (size_t i = 0; i < L.entries.size(); i++) {
    const xd::trade::Entry& e = L.entries[i];
    if (e.box + 1 == box && e.slot + 1 == place) return static_cast<int>(i);
  }
  return -1;
}
void AskPcBox() {
  gPcBox = PcBox{};
  gPcBox.phase = 1;
  g.closing = true, gClose = true;
  std::vector<xd::titlepc::Pick> initial;
  for (int idx : L.picked) {
    const xd::trade::Entry& e = L.entries[static_cast<size_t>(idx)];
    initial.push_back({e.box + 1, e.slot + 1});
  }
  Note("team: the game's PC box screen opens over the title (" + std::to_string(MaxTeam()) + " at most)");
  xd::titlepc::Open(
      MaxTeam(), Tr("CHOOSE YOUR TEAM"),
      [](const xd::titlepc::Pick& p) -> std::string {
        const int i = EntryAt(p.box, p.place);
        if (i < 0) return std::string(Tr("That Pokemon can't be read from the save."));
        return L.entryWhy[static_cast<size_t>(i)];
      },
      [](const std::vector<xd::titlepc::Pick>& picks) {
        gPcBox.picks.clear();
        for (const xd::titlepc::Pick& p : picks) {
          const int i = EntryAt(p.box, p.place);
          if (i >= 0) gPcBox.picks.push_back(i);
        }
        gPcBox.phase = 2;
        std::fprintf(stderr, "[online lobby] team: the PC box screen closed, %zu chosen\n", gPcBox.picks.size());
      },
      initial);
}
bool OfferPcBox(int slot) {
  if (gPcBoxSkip) { gPcBoxSkip = false; return false; }
  if (!PcBoxWanted(slot)) return false;
  AskPcBox();
  return true;
}
void PcBoxTick() {
  if (gPcBox.phase == 0 || !L.conn) return;
  Follow();
}

bool KeyboardResumeDue(const WinWorkLayout* w) {
  if (gKeyboard.phase != 2 && gPcBox.phase != 2) return false;
  return w != nullptr && IsTitleMenu(w) && w->state == 2 && w->pad_a4 == 0 && !PortMenu_Active() && !PortMenu_Pending() && !xd::titlejob::Pending() &&
         !xd::titlejob::Running();
}
void KeyboardFollow() {
  if (gKeyboard.phase != 2) return;
  gKeyboard.phase = 0;
  if (L.step != Step::Menu) return;
  L.local = false, ot::sHere = false;
  g.watch = gKeyboard.watch;
  L.step = Step::Typing, L.key = 0, L.typed.clear();
  const std::string code = xdnet::normalizeRoomCode(gKeyboard.typed);
  if (!code.empty()) {
    L.typed = code;
    Note("room code typed on the game's keyboard: " + code);
    Sound(JoinTyped());
    return;
  }
  for (char ch : gKeyboard.typed) {
    const char u = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    if (u != 0 && std::strchr(ot::kAlphabet, u) != nullptr && static_cast<int>(L.typed.size()) < ot::kCodeLen) L.typed += u;
  }
  g.why = gKeyboard.typed.empty() ? std::string(Tr("PASTE takes a room code you copied. B: back."))
                                  : Fmt(Tr("\"%s\" is not a room code: it has 6 symbols, letters and numbers without 0, 1, I, L and O."), gKeyboard.typed.c_str());
  Note("room code from the game's keyboard not taken: \"" + gKeyboard.typed + "\": the keys page");
}

int TickMenu(uint16_t rep, uint16_t pressed) {
  sRows = MenuRows();
  const int n = static_cast<int>(sRows.size());
  int sound = 0;
  const int before = g.menuCursor;
  if (rep & PAD_BUTTON_UP) g.menuCursor = (g.menuCursor + n - 1) % n;
  if (rep & PAD_BUTTON_DOWN) g.menuCursor = (g.menuCursor + 1) % n;
  if (g.menuCursor != before) sound = kSoundMove, g.why.clear();
  const LR& r = sRows[static_cast<size_t>(std::clamp(g.menuCursor, 0, n - 1))];
  if ((rep & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) && r.id == "how") {
    int v = ot::sHere ? 2 : ot::sLan ? 1 : 0;
    v = (v + ((rep & PAD_BUTTON_RIGHT) ? 1 : 2)) % 3;
    ot::sLan = v == 1, ot::sHere = v == 2;
    sound = kSoundMove;
  }
  if (pressed & PAD_BUTTON_A) {
    if (r.id == "make") {
      L.local = ot::sHere;
      L.step = Step::Settings, L.row = L.top = 0;
      g.tab = xd::online::kTabRoom;
      for (int t = 0; t < kTabs; t++) g.tabCursor[t] = g.tabFirst[t] = 0;
      sound = kSoundChoose;
    } else if (r.id == "join" || r.id == "watch") {
      L.local = false;
      g.watch = r.id == "watch";
      L.step = Step::Typing, L.typed.clear(), L.key = 0;
      if (const char* c = std::getenv("XD_ONLINE_TEST_TYPED"); c != nullptr && xd::TestRun()) L.typed = c;
      else if (GameKeyboardWanted()) AskGameKeyboard(g.watch);
      sound = kSoundChoose;
    } else if (r.id == "how") {
      sound = 4;
    }
  }
  return sound;
}

void MakeRoom() {
  xd::online::Verdict own = xd::online::Judge(L.mine, L.rules, L.mine, true);
  if (!own.Ok()) {
    L.verdict = own;
    L.step = Step::Message;
    L.message = own.refuse.front();
  } else if (own.NeedsRestart()) {
    L.verdict = own;
    L.host = true;
    L.step = Step::Restart;
  } else if (L.local) {
    L.host = true;
    L.player = 0;
    Note("on this PC: the room is set up (" + xd::online::RulesText(L.rules) + "), player 1 chooses a team");
    BeginTeam();
  } else {
    StartHosting();
  }
}

int TickSettings(uint16_t rep, uint16_t pressed) {
  int sound = 0;
  if (g.pickOpen) {
    const std::vector<xd::online::Row> all = AllRows();
    const xd::online::Row* row = nullptr;
    for (const auto& x : all) if (x.id == g.pickRow) row = &x;
    const int n = row != nullptr ? static_cast<int>(row->options.size()) : 0;
    if ((pressed & PAD_BUTTON_B) || n == 0) { g.pickOpen = false, g.why.clear(); return kSoundBack; }
    const int before = g.pickCursor;
    if (rep & PAD_BUTTON_UP) g.pickCursor = (g.pickCursor + n - 1) % n;
    if (rep & PAD_BUTTON_DOWN) g.pickCursor = (g.pickCursor + 1) % n;
    if (g.pickCursor != before) sound = kSoundMove, g.why.clear();
    if (pressed & PAD_BUTTON_A) {
      std::string why;
      if (SetOption(g.pickRow, row->options[static_cast<size_t>(g.pickCursor)].value, why) || row->current == g.pickCursor) {
        g.pickOpen = false, g.why.clear();
        Note("room settings: " + g.pickRow + " = " + row->options[static_cast<size_t>(g.pickCursor)].value);
        sound = kSoundChoose;
      } else {
        g.why = why;
        sound = 4;
      }
    }
    return sound;
  }
  sRows = SettingsRows(g.tab);
  const int n = static_cast<int>(sRows.size());
  int& cur = g.tabCursor[g.tab];
  cur = std::clamp(cur, 0, n);
  if (pressed & PAD_BUTTON_B) { L.step = Step::Menu; return kSoundBack; }
  if (pressed & (PAD_TRIGGER_L | PAD_TRIGGER_R)) {
    g.tab = (g.tab + ((pressed & PAD_TRIGGER_R) ? 1 : kTabs - 1)) % kTabs;
    g.why.clear();
    pw::PlayGameSound(0x44D);
    Note(std::string("room settings page: ") + xd::online::TabTitle(g.tab));
    return 0;
  }
  if (pressed & PAD_BUTTON_START) { MakeRoom(); return kSoundChoose; }
  const int before = cur;
  if (rep & PAD_BUTTON_UP) cur = (cur + n) % (n + 1);
  if (rep & PAD_BUTTON_DOWN) cur = (cur + 1) % (n + 1);
  if (cur != before) { g.why.clear(); return kSoundMove; }
  if (cur == n) {
    if (pressed & PAD_BUTTON_A) { MakeRoom(); return kSoundChoose; }
    return 0;
  }
  const LR& r = sRows[static_cast<size_t>(cur)];
  const bool left = (rep & PAD_BUTTON_LEFT) != 0, right = (rep & PAD_BUTTON_RIGHT) != 0, a = (pressed & PAD_BUTTON_A) != 0;
  if (!left && !right && !a) return 0;
  if (r.id == "none") return 4;
  if (r.id == "local_cover") { L.cover = !L.cover; return kSoundMove; }
  if (r.id == "setups") {
    if (!a) return 0;
    L.setupCursor = L.setupTop = 0;
    L.setupNote.clear(), L.setupCode.clear();
    L.step = Step::Setups;
    return kSoundChoose;
  }
  if (r.shape == RowShape::Link) {
    if (!a) return 0;
    OpenBans(r.id == "c_bsp" ? 'p' : r.id == "c_bmv" ? 'm' : r.id == "c_bit" ? 'i' : 'a');
    return kSoundChoose;
  }
  if (r.shape == RowShape::Info) return a ? 4 : 0;
  const std::vector<xd::online::Row> all = AllRows();
  const xd::online::Row* row = nullptr;
  for (const auto& x : all) if (x.id == r.id) row = &x;
  if (row == nullptr) return 0;
  if (r.shape == RowShape::Box && a) {
    if (row->options.size() > static_cast<size_t>(box::kMaxLines)) {
      g.pickOpen = true, g.pickRow = r.id, g.pickCursor = row->current, g.pickFirst = 0;
      Note("room settings: the list of " + r.id);
    } else {
      box::Start(*row, kTop + kPitch * (cur - g.tabFirst[g.tab]) + 4);
    }
    return kSoundChoose;
  }
  if (r.shape == RowShape::Two) {
    const int target = left ? 0 : right ? 1 : 1 - row->current;
    if (target == row->current) return 0;
    const xd::online::Option& o = row->options[static_cast<size_t>(target)];
    if (!o.enabled) { g.why = std::string(Tr(o.label)) + ": " + Tr(o.why); return 4; }
    std::string why;
    if (!SetOption(r.id, o.value, why)) { g.why = why; return 4; }
    Note("room settings: " + r.id + " = " + o.value);
    return kSoundMove;
  }
  if (row->number && a) return 0;
  const int dir = left ? -1 : 1;
  if (xd::online::Cycle(L.rules, r.id, dir, L.pc)) { Note("room settings: " + r.id + " changed"); return kSoundMove; }
  return 4;
}

int JoinTyped() {
  const bool full = static_cast<int>(L.typed.size()) == ot::kCodeLen;
  if (!full) { g.why = Tr("The code has 6 symbols."); return 4; }
  if (g.watch) {
    Note("watch a room: " + L.typed + ": the game starts again to watch it");
#ifdef _WIN32
    _putenv_s("XD_SPECTATE", L.typed.c_str());
    _putenv_s("XD_SPECTATE_FROM_LOBBY", "1");
#else
    setenv("XD_SPECTATE", L.typed.c_str(), 1);
    setenv("XD_SPECTATE_FROM_LOBBY", "1", 1);
#endif
    xd::pt::RestartNow("watching a room");
    g.closing = true;
    return static_cast<int>(kSoundChoose);
  }
  Note("room code typed on the page: " + L.typed);
  StartJoining();
  return static_cast<int>(kSoundChoose);
}

int TickTyping(uint16_t rep, uint16_t pressed) {
  int sound = 0;
  auto add = [](char ch) {
    const char u = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    if (std::strchr(ot::kAlphabet, u) != nullptr && u != 0 && static_cast<int>(L.typed.size()) < ot::kCodeLen) L.typed += u;
  };
  if (ImGui::GetCurrentContext() != nullptr) {
    for (ImWchar ch : ImGui::GetIO().InputQueueCharacters) if (ch < 128) add(static_cast<char>(ch));
    if (ImGui::IsKeyPressed(ImGuiKey_Backspace, true) && !L.typed.empty()) L.typed.pop_back();
  }
  const int rows = (kKeyChars + kKeyCols - 1) / kKeyCols;
  int col = L.key < kKeyChars ? L.key % kKeyCols : (L.key - kKeyChars) * 3 + 1;
  int row = L.key < kKeyChars ? L.key / kKeyCols : rows;
  auto place = [&] {
    if (row >= rows) L.key = kKeyChars + std::clamp(col / 3, 0, kKeyActions - 1);
    else L.key = std::min(row * kKeyCols + col, kKeyChars - 1);
  };
  if (rep & PAD_BUTTON_UP) row = (row + rows) % (rows + 1), place(), sound = kSoundMove;
  if (rep & PAD_BUTTON_DOWN) row = (row + 1) % (rows + 1), place(), sound = kSoundMove;
  if (rep & PAD_BUTTON_LEFT) {
    if (row >= rows) L.key = kKeyChars + (L.key - kKeyChars + kKeyActions - 1) % kKeyActions;
    else col = (col + kKeyCols - 1) % kKeyCols, place();
    sound = kSoundMove;
  }
  if (rep & PAD_BUTTON_RIGHT) {
    if (row >= rows) L.key = kKeyChars + (L.key - kKeyChars + 1) % kKeyActions;
    else col = (col + 1) % kKeyCols, place();
    sound = kSoundMove;
  }
  if (sound != 0) g.why.clear();
  auto join = [] { return JoinTyped(); };
  if (pressed & PAD_BUTTON_START) return join();
  if (pressed & PAD_BUTTON_B) {
    if (L.typed.empty()) { L.step = Step::Menu; return kSoundBack; }
    L.typed.pop_back();
    return kSoundBack;
  }
  if (pressed & PAD_BUTTON_X) { if (!L.typed.empty()) L.typed.pop_back(); return kSoundBack; }
  if (pressed & PAD_BUTTON_A) {
    if (L.key < kKeyChars) { add(ot::kAlphabet[L.key]); return kSoundChoose; }
    if (L.key == kKeyChars) { if (!L.typed.empty()) L.typed.pop_back(); return kSoundBack; }
    if (L.key == kKeyChars + 1) {
      char* clip = xd::TestRun() ? nullptr : SDL_GetClipboardText();
      const std::string text = clip ? clip : xd::TestRun() && std::getenv("XD_ONLINE_PASTE") ? std::getenv("XD_ONLINE_PASTE") : "";
      if (clip) SDL_free(clip);
      L.typed.clear();
      for (char ch : text) add(ch);
      if (L.typed.empty()) g.why = Tr("Copy your friend's room code first, then choose PASTE again.");
      return kSoundChoose;
    }
    return join();
  }
  return sound;
}

int TickBans(uint16_t rep, uint16_t pressed) {
  const int n = static_cast<int>(L.banChoices.size());
  if (pressed & PAD_BUTTON_B) { L.step = Step::Settings; return kSoundBack; }
  if (n == 0) return 0;
  int sound = 0;
  const int before = L.banCursor;
  if (rep & PAD_BUTTON_UP) L.banCursor = (L.banCursor + n - 1) % n;
  if (rep & PAD_BUTTON_DOWN) L.banCursor = (L.banCursor + 1) % n;
  if (rep & PAD_BUTTON_RIGHT) L.banCursor = std::min(n - 1, L.banCursor + 10);
  if (rep & PAD_BUTTON_LEFT) L.banCursor = std::max(0, L.banCursor - 10);
  if (L.banCursor != before) sound = kSoundMove;
  if (pressed & PAD_BUTTON_A) {
    const int id = L.banChoices[static_cast<size_t>(L.banCursor)].first;
    sound = xd::online::ToggleBan(L.rules, L.banKind, id) ? kSoundChoose : 4;
    Note(Fmt("ban list %c: %d toggled", L.banKind, id));
  }
  return sound;
}

int TickSetups(uint16_t rep, uint16_t pressed) {
  SetupRows();
  const int n = 3 + static_cast<int>(sSaved.size());
  if (pressed & PAD_BUTTON_B) { L.step = Step::Settings; return kSoundBack; }
  int sound = 0;
  const int before = L.setupCursor;
  if (rep & PAD_BUTTON_UP) L.setupCursor = (L.setupCursor + n - 1) % n;
  if (rep & PAD_BUTTON_DOWN) L.setupCursor = (L.setupCursor + 1) % n;
  if (L.setupCursor != before) sound = kSoundMove, L.setupNote.clear(), L.setupCode.clear();
  const int sel = L.setupCursor;
  const std::filesystem::path folder = xd::SettingsFolder();
  if (pressed & PAD_BUTTON_A) {
    sound = kSoundChoose;
    L.setupCode.clear();
    if (sel == 0) {
      std::string err;
      const std::string name = xd::online::NextSetupName(folder);
      if (xd::PlayerFilesReadOnly()) L.setupNote = Tr("This is a test run: setups are not saved.");
      else if (xd::online::SaveSetup(folder, name, L.rules, &err)) L.setupNote = Fmt(Tr("Saved as \"%s\"."), name.c_str()), Note("setup saved as " + name);
      else L.setupNote = err;
    } else if (sel == 1) {
      L.setupCode = xd::online::ShareCode(L.rules);
      if (!xd::TestRun()) SDL_SetClipboardText(L.setupCode.c_str());
      L.setupNote = Tr("The code is copied: paste it to your friend. They choose \"Paste a share code\" here.");
      Note("share code " + L.setupCode);
    } else if (sel == 2) {
      char* clip = xd::TestRun() ? nullptr : SDL_GetClipboardText();
      const std::string text = clip ? clip : xd::TestRun() && std::getenv("XD_ONLINE_PASTE") ? std::getenv("XD_ONLINE_PASTE") : "";
      if (clip) SDL_free(clip);
      RoomRules r;
      std::string err;
      if (text.empty()) L.setupNote = Tr("Copy a share code first (it starts with XD9), then choose this again.");
      else if (!xd::online::ParseShareCode(text, r, &err)) L.setupNote = Tr(err.c_str());
      else { L.rules = xd::online::Sanitized(r, L.pc); L.setupNote = Tr("The settings from the code are in. Check them, then make the room."); Note("share code read: " + xd::online::RulesText(L.rules)); }
    } else {
      L.rules = xd::online::Sanitized(sSaved[static_cast<size_t>(sel - 3)].rules, L.pc);
      L.setupNote = Fmt(Tr("\"%s\" is loaded."), sSaved[static_cast<size_t>(sel - 3)].name.c_str());
      Note("setup loaded: " + sSaved[static_cast<size_t>(sel - 3)].name);
    }
  }
  if ((pressed & PAD_BUTTON_X) && sel >= 3 && !xd::PlayerFilesReadOnly()) {
    sound = kSoundBack;
    xd::online::DeleteSetup(folder, sSaved[static_cast<size_t>(sel - 3)].name);
    L.setupNote = Fmt(Tr("\"%s\" is deleted."), sSaved[static_cast<size_t>(sel - 3)].name.c_str());
  }
  return sound;
}

std::vector<std::string> JoinItems() {
  const bool ok = L.verdict.Ok();
  const bool restart = ok && L.verdict.NeedsRestart();
  const bool waiting = L.rules.format == xd::online::kCustomFormat && L.rules.customFormat.empty();
  if (waiting && ok) return {"Leave"};
  if (ok && !restart) return {"Accept", "Leave"};
  if (restart) return {"Restart into the room", "Leave"};
  return {"Leave"};
}
int TickJoinView(uint16_t rep, uint16_t pressed) {
  const std::vector<std::string> items = JoinItems();
  const int n = static_cast<int>(items.size());
  int sound = 0;
  const int before = g.button;
  if (rep & (PAD_BUTTON_LEFT | PAD_BUTTON_UP)) g.button = (g.button + n - 1) % n;
  if (rep & (PAD_BUTTON_RIGHT | PAD_BUTTON_DOWN)) g.button = (g.button + 1) % n;
  g.button = std::clamp(g.button, 0, n - 1);
  if (g.button != before) sound = kSoundMove;
  if (pressed & PAD_BUTTON_B) { Send(xd::online::Msg("DECLINE")); Reset(); return kSoundBack; }
  if (pressed & PAD_BUTTON_A) {
    const std::string& it = items[static_cast<size_t>(g.button)];
    Note("join view: " + it);
    if (it == "Accept") {
      if (L.rules.group > 0) { GroupJoined(); return kSoundChoose; }
      L.iAccepted = true;
      Send(xd::online::Msg("ACCEPT"));
      L.step = Step::Team;
      L.cursor = L.listTop = 0;
    } else if (it == "Restart into the room") {
      L.step = Step::Restart;
    } else {
      Send(xd::online::Msg("DECLINE"));
      Reset();
    }
    return kSoundChoose;
  }
  return sound;
}
int TickReady(uint16_t rep, uint16_t pressed) {
  int sound = 0;
  if (!L.iReady && (rep & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_UP | PAD_BUTTON_DOWN))) g.button = 1 - g.button, sound = kSoundMove;
  if (pressed & PAD_BUTTON_B) {
    if (L.iReady) { L.iReady = false; Send(xd::online::Msg("UNREADY")); }
    else { Send(xd::online::Msg("LEAVE")); Reset(); }
    return kSoundBack;
  }
  if ((pressed & PAD_BUTTON_A) && !L.iReady) {
    if (g.button == 1) {
      L.sub = PortXD_TrainerCardPage();
      if (L.sub->open) L.sub->open(L.sub->ctx);
      return kSoundChoose;
    }
    L.iReady = true;
    if (L.host) L.myNonce = xd::online::NewNonce();
    char nb[16];
    std::snprintf(nb, sizeof nb, "%x", static_cast<unsigned>(L.host ? L.myNonce : 0u));
    Send(xd::online::Msg("READY", L.host ? std::string(nb) : std::string()));
    Note("ready");
    sound = kSoundChoose;
  }
  return sound;
}
bool ReadyFollow() {
  if (!(L.iReady && L.peer.ready)) return false;
  if (PreviewWanted() && !L.pvDone) { L.step = Step::Preview; return false; }
  if (!L.cardSent) { L.cardSent = true; Send(xd::card::Encode(xd::card::MyCard())); }
  if (!L.haveFriendCard) return false;
  xd::card::Card theirs, mine = xd::card::MyCard();
  std::string why;
  if (!xd::card::Decode(L.friendCardLine, theirs, &why)) theirs = xd::card::Card();
  xd::card::SetRoom(L.host, mine, theirs);
  Go();
  return true;
}

bool Tick(uint16_t held, uint16_t pressed) {
  g.frames++;
  if (g.closing) return false;
  Follow();
  KeyboardFollow();
  if (g.closing) return false;
  GroupTick();
  if (L.local && L.step == Step::Ready && L.player == 0) LocalNextPlayer();
  const bool real = IsReal();
  if (!real || !g.lastReal || L.step != g.lastStep) {
    if (L.step != g.lastStep) g.why.clear(), g.button = 0;
    if (L.step != Step::Message) CloseMessage();
    if (g.boxOpen) menuCloseCustom(box::kBox, 0, 0), g.boxOpen = false;
    if (L.step != Step::Settings) g.pickOpen = false;
    if (!g.lastReal || !real) pressed = 0;
  }
  g.lastStep = L.step, g.lastReal = real;
  static uint16_t lastHeld = 0;
  static int repeatWait = 0;
  uint16_t rep = pressed;
  const uint16_t dirs = held & (PAD_BUTTON_UP | PAD_BUTTON_DOWN | PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT);
  if ((pressed & dirs) != 0) repeatWait = 8;
  else if (dirs != 0 && dirs == (lastHeld & dirs) && --repeatWait <= 0) repeatWait = 3, rep |= dirs;
  lastHeld = held;
  if (!real) { Fill(); return true; }
  int sound = 0;
  if (g.boxOpen) {
    bool closed = false, moved = false;
    const int at = box::Tick(pressed, closed, moved);
    if (closed && at >= 0 && at < static_cast<int>(g.boxValues.size())) {
      std::string why;
      if (SetOption(g.boxRow, g.boxValues[static_cast<size_t>(at)], why)) Note("room settings: " + g.boxRow + " = " + g.boxValues[static_cast<size_t>(at)]);
      else if (!why.empty()) g.why = why;
    }
    sound = closed ? (at >= 0 && g.why.empty() ? kSoundChoose : at >= 0 ? 4 : kSoundBack) : moved ? kSoundMove : 0;
    Sound(sound);
    Fill();
    if (g.boxOpen) BoxDesc();
    return true;
  }
  switch (L.step) {
  case Step::Menu:
    if (pressed & PAD_BUTTON_B) { g.closing = true; Sound(kSoundBack); return false; }
    sound = TickMenu(rep, pressed);
    break;
  case Step::Settings: sound = TickSettings(rep, pressed); break;
  case Step::Bans: sound = TickBans(rep, pressed); break;
  case Step::Team:
    if (L.rules.team == "save" || L.rules.team == "free12" || L.rules.team == "free14") { BeginTeam(); break; }
    if (pressed & PAD_BUTTON_B) { Send(xd::online::Msg("LEAVE")); Reset(); sound = kSoundBack; }
    else if (pressed & PAD_BUTTON_A) { Send(xd::online::Msg("TEAM", "0")); L.step = Step::Ready, L.cursor = 0; sound = kSoundChoose; Note("teams: the room's own (" + L.rules.team + ")"); }
    break;
  case Step::SavePick: {
    const int n = static_cast<int>(L.slots.size());
    if (pressed & PAD_BUTTON_B) { L.step = Step::Team, L.cursor = 0; sound = kSoundBack; break; }
    if (n == 0) break;
    const int before = L.slotCursor;
    if (rep & PAD_BUTTON_UP) L.slotCursor = (L.slotCursor + n - 1) % n;
    if (rep & PAD_BUTTON_DOWN) L.slotCursor = (L.slotCursor + 1) % n;
    if (L.slotCursor != before) sound = kSoundMove;
    if (pressed & PAD_BUTTON_A) {
      if (L.slots[static_cast<size_t>(L.slotCursor)].ok) { OpenSlot(L.slotCursor); sound = kSoundChoose; }
      else sound = 4;
    }
    break;
  }
  case Step::Typing:
    sound = TickTyping(rep, pressed);
    if (g.closing) { Sound(sound); return false; }
    break;
  case Step::Setups: sound = TickSetups(rep, pressed); break;
  case Step::Message:
    if (g.msgStep == 1) g.msgFrames++;
    if (g.msgStep == 1 && g.msgFrames > 4 && ::real::winMsgCheck() != 1 && (pressed & (PAD_BUTTON_A | PAD_BUTTON_B))) {
      CloseMessage();
      Reset();
      sound = kSoundBack;
    }
    break;
  case Step::Connect: {
    const xdnet::ConnectionStatus st = L.conn->status();
    if (pressed & PAD_BUTTON_B) { Reset(); sound = kSoundBack; }
    else if (st.lan && st.phase != xdnet::Phase::Failed && st.phase != xdnet::Phase::Closed && (pressed & PAD_BUTTON_Y)) {
      L.addr = ot::AddrEntry();
      L.step = Step::Address;
      sound = kSoundChoose;
    }
    break;
  }
  case Step::HostView:
    if (pressed & PAD_BUTTON_B) { Send(xd::online::Msg("LEAVE")); Reset(); sound = kSoundBack; }
    else if (L.peer.accepted) { L.step = Step::Team; L.cursor = L.listTop = 0; }
    break;
  case Step::JoinView: sound = TickJoinView(rep, pressed); break;
  case Step::Ready:
    if (L.local) { if (!TickTeamSteps(held, pressed, rep)) { g.closing = true; return false; } break; }
    sound = TickReady(rep, pressed);
    if (ReadyFollow()) { Sound(sound); g.closing = true; return false; }
    break;
  case Step::Choose: case Step::TeamCheck: case Step::Preview: case Step::Restart: case Step::Address:
    if (L.step == Step::Choose && (pressed & PAD_BUTTON_X) && !L.rules.team.empty()) {
      int open = -1;
      for (size_t k = 0; k < L.slots.size(); k++) if (L.slots[k].ok && PcBoxWanted(static_cast<int>(k))) open = static_cast<int>(k);
      if (open >= 0 && L.trader) { AskPcBox(); return false; }
    }
    if (!TickTeamSteps(held, pressed, rep)) { g.closing = true; return false; }
    break;
  case Step::Group: {
    PortMenuInput gin{held, pressed, rep};
    if (!StepGroup(nullptr, ScreenNow(), &gin)) { g.closing = true; return false; }
    break;
  }
  default: break;
  }
  Sound(sound);
  Fill();
  return true;
}

bool Wanted() {
  if (const char* e = std::getenv("XD_LOBBY_PAGE_OLD"); e != nullptr) return pw::Available() && std::strcmp(e, "1") != 0;
  return ::real::Wanted();
}

pw::Page MakePage() {
  pw::Page p;
  p.name = "online battle";
  p.open = [] {
    pw::LoadDiscTexture(0x16BE);
    pw::LoadDiscTexture(0x16C1);
    gPcBoxOffer = OfferPcBox;
    ol::Open(nullptr);
    Build();
    pw::Data d;
    d.b0 = 0x02;
    d.b1 = 0;
    d.b2 = 2 << 5;
    pw::Register(kMenu, d, ::real::sItems);
    g = G();
    if (const char* t = std::getenv("XD_ONLINE_TEST_MESSAGE"); t != nullptr && xd::TestRun()) Fail(t);
    g.lastStep = L.step;
    menuOpenCustom(kMenu, 0, nullptr, 0, 0, 0);
    Fill();
    std::fprintf(stderr, "[online lobby page] the lobby as the game's windows\n");
  };
  p.tick = Tick;
  p.after = [] { ol::Close(nullptr); };
  return p;
}

const PortMenuPage* sPw = nullptr;
void WrapOpen(void* ctx) {
  if (sPw != nullptr && sPw->open) sPw->open(ctx);
}
bool WrapFrame(void* ctx, const PortMenuInput* in) {
  if (sPw == nullptr) return false;
  if (IsReal()) TestPace();
  const Step before = L.step;
  const bool wasReal = IsReal();
  const bool going = sPw->frame(sPw->ctx, in);
  if (!going) return false;
  if (IsReal()) return true;
  PortMenuInput quiet = *in;
  if (L.step != before || wasReal) quiet.pressed = quiet.repeat = 0;
  if (!ol::Frame(ctx, &quiet)) { g.closing = true; return false; }
  return true;
}
void WrapClose(void* ctx) {
  if (sPw != nullptr && sPw->close) sPw->close(sPw->ctx);
  (void)ctx;
}
void WrapDraw(void* ctx) {
  if (sPw != nullptr && sPw->draw_picture) sPw->draw_picture(sPw->ctx);
  (void)ctx;
}
PortMenuPage sWrap{};
const PortMenuPage* Page() {
  if (!Wanted()) return nullptr;
  sPw = pw::SubPage(MakePage());
  if (sPw == nullptr) return nullptr;
  sWrap = PortMenuPage{"online battle", WrapOpen, WrapFrame, WrapClose, nullptr};
  sWrap.draw_picture = WrapDraw;
  return &sWrap;
}

namespace res {
int step = 0;
uint32_t frames = 0;
std::vector<std::string> choices;
int boxAt = 0;
bool toldRematch = false, toldEnded = false;
std::string Words() {
  std::string t = R.outcome + "\n" + RecordLine();
  if (!R.ended.empty()) t += "\n" + R.ended;
  else if (R.peer.rematch && !R.local) t += "\n" + std::string(Tr("Your friend would like a rematch."));
  return t;
}
void Say(const std::string& text) {
  CloseMessage();
  OpenMessage(text);
  step = 0, frames = 0;
}
void OpenBox() {
  choices.clear();
  if (ResultCanRematch()) choices.push_back(Tr("Rematch"));
  choices.push_back(Tr("Leave"));
  std::vector<int32_t> ids;
  int widest = 0;
  for (size_t k = 0; k < choices.size(); k++) {
    const uint32_t id = pw::SetText(kSBox + static_cast<int>(k), choices[k]);
    widest = std::max(widest, pw::TextWidth(id));
    ids.push_back(static_cast<int32_t>(id));
  }
  s32 start = 0;
  const int count = static_cast<int>(ids.size());
  menuOpenCustom(box::kBox, windowGetActiveID(), &start, 0, 0, 6, static_cast<uint8_t>(0), ids.data(), static_cast<s32>(count), static_cast<s32>(count),
                 static_cast<uint8_t>(1), 1);
  ::real::menuSetPosition(box::kBox, static_cast<s16>(630 - (widest + 87) + 25), static_cast<s16>(300 - (37 * count + 6)));
  g.boxOpen = true;
  boxAt = 0;
  step = 1;
}
void CloseBox() {
  if (g.boxOpen) menuCloseCustom(box::kBox, 0, 0);
  g.boxOpen = false;
}
bool Tick(uint16_t, uint16_t pressed) {
  frames++;
  ResultPoll();
  if (ResultRematchDue()) {
    CloseBox(), CloseMessage();
    Note("result: the rematch starts");
    return false;
  }
  if (!R.ended.empty() && !toldEnded) {
    toldEnded = true;
    CloseBox();
    Say(Words());
    return true;
  }
  if (R.peer.rematch && !R.local && !toldRematch && step != 2) {
    toldRematch = true;
    CloseBox();
    Say(Words());
    return true;
  }
  if (step == 0) {
    if (frames > 4 && ::real::winMsgCheck() != 1) OpenBox();
    return true;
  }
  if (step == 2) return true;
  const int count = static_cast<int>(choices.size());
  boxAt = std::clamp(boxAt, 0, count - 1);
  if (pressed & (PAD_BUTTON_UP | PAD_BUTTON_DOWN)) {
    const int was = boxAt;
    boxAt = (pressed & PAD_BUTTON_UP) ? (boxAt + count - 1) % count : (boxAt + 1) % count;
    std::fprintf(stderr, "[online lobby page] result: the choice box's cursor %d -> %d (the game's box said %d)\n", was, boxAt, static_cast<int>(::real::menuGetCursor(box::kBox)));
    Sound(kSoundMove);
  }
  if (static_cast<int>(::real::menuGetCursor(box::kBox)) != boxAt) ::real::menuSetCursor(box::kBox, static_cast<s8>(boxAt));
  if ((pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) == 0) return true;
  const int at = boxAt;
  const bool leave = (pressed & PAD_BUTTON_B) || choices[static_cast<size_t>(at)] == Tr("Leave");
  CloseBox();
  if (leave) {
    Sound(kSoundBack);
    CloseMessage();
    xd::online::LobbyLeave();
    Note("result: leave");
    return false;
  }
  Sound(kSoundChoose);
  ResultAskRematch();
  Note("result: rematch asked");
  CloseMessage();
  if (ResultRematchDue()) return false;
  OpenMessage(Tr("Waiting for your friend to answer..."));
  step = 2;
  return true;
}
pw::Page MakePage() {
  pw::Page p;
  p.name = "online result";
  p.open = [] {
    OpenResult(nullptr);
    ::real::sItems.clear();
    Box(0, 0, 0, 0, 0, 1, 1, 0);
    ::real::sItems[0].b0 |= 0x80;
    pw::Data d;
    d.b0 = 0x02, d.b1 = 0, d.b2 = 2 << 5;
    pw::Register(kMenu, d, ::real::sItems);
    menuOpenCustom(kMenu, 0, nullptr, 0, 0, 0);
    g = G();
    step = 0, frames = 0, toldRematch = false, toldEnded = !R.ended.empty();
    OpenMessage(Words());
    std::fprintf(stderr, "[online lobby page] result in the game's message window\n");
  };
  p.tick = Tick;
  return p;
}
}

bool OpenResultPage() { return Wanted() && pw::OpenPage(res::MakePage()); }

}
}
