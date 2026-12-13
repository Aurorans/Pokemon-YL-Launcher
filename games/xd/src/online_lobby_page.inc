namespace ol {

using xd::online::Peer;
using xd::online::RoomRules;

enum class Step { Menu, Settings, Details, Typing, Connect, Address, HostView, JoinView, SavePick, Choose, Team, Ready, Preview, FormatList, TeamCheck, Restart, Message, Bans, Setups, Group };

struct Slot {
  std::string name;
  std::filesystem::path root;
  bool ok = false;
  std::string trainer, why;
};

struct State {
  Step step = Step::Menu;
  bool host = false;
  int menuCursor = 0;
  RoomRules rules;
  xd::online::PcInfo pc;
  int row = 0, top = 0;
  std::string typed;
  int key = 0;
  std::unique_ptr<xdnet::Connection> conn;
  std::string code;
  xd::online::Capabilities mine, theirs;
  xd::online::Verdict verdict;
  bool judged = false;
  Peer peer;
  bool iAccepted = false, iReady = false;
  uint32_t myNonce = 0;
  std::string message;
  std::unique_ptr<xd::legality::DiscRules> rulesData;
  std::vector<Slot> slots;
  int slotCursor = 0;
  xd::trade::CardSave card;
  std::unique_ptr<xd::trade::Trader> trader;
  std::vector<xd::trade::Entry> entries;
  std::vector<std::string> entryWhy;
  std::vector<int> picked;
  std::vector<uint16_t> species;
  std::vector<uint16_t> chosenSpecies;
  std::string pickWhy;
  bool local = false;
  bool cover = true;
  int player = 0;
  std::string p1Save;
  std::vector<xd::online::Pick> p1Picks;
  std::vector<uint16_t> p1Species;
  int p1Count = 0;
  std::vector<int> p1PvIds;
  int pvPlayer = 0;
  bool pvCard = true;
  std::vector<int> pvOrder1;
  int cursor = 0, listTop = 0;
  float age = 0.f;
  bool started = false;
  const PortMenuPage* sub = nullptr;
  bool pvDone = false, pvStarted = false, pvSent = false, pvLocked = false, pvRevealSent = false;
  std::vector<int> pvMine;
  std::vector<int> pvChosen;
  std::vector<int> pvOrder;
  std::string pvNonceHex, pvRecord;
  std::vector<uint16_t> pvPresetOrder;
  std::vector<uint16_t> pvFriendPicked;
  std::chrono::steady_clock::time_point pvDeadline;
  int fmtCursor = 0;
  std::vector<engine::rulesets::MemberProblem> tcProblems;
  bool cardSent = false, haveFriendCard = false;
  std::string friendCardLine;
  ot::AddrEntry addr;
  std::string tried;
  char banKind = 'p';
  int setupCursor = 0, setupTop = 0;
  std::string setupNote, setupCode;
  std::vector<std::pair<int, std::string>> banChoices;
  int banCursor = 0, banTop = 0;
};
State L;
bool gClose = false;
struct GameKeyboard {
  int phase = 0;
  bool watch = false;
  std::string typed;
};
GameKeyboard gKeyboard;
struct PcBox {
  int phase = 0;
  std::vector<int> picks;
};
PcBox gPcBox;
bool gPcBoxSkip = false;
bool (*gPcBoxOffer)(int slot) = nullptr;
xd::online::Record gRecord;

using ot::kGold; using ot::kGrey; using ot::kGreen; using ot::kRed; using ot::kWhite;

std::filesystem::path LastFile() { return xd::SettingsFolder() / L"online_room_last.txt"; }
RoomRules LoadLast(const xd::online::PcInfo& pc) {
  RoomRules r = xd::online::DefaultRoom();
  std::string text;
  if (const char* env = std::getenv("XD_ONLINE_RULES")) {
    text = env;
  } else if (!std::getenv("XD_ONLINE_LOBBY_NO_SAVE")) {
    std::ifstream in(LastFile(), std::ios::binary);
    std::getline(in, text);
  }
  RoomRules parsed;
  if (!text.empty() && xd::online::ParseRules(text, parsed, nullptr)) r = parsed;
  if (r.format == xd::online::kCustomFormat) xd::online::SetCustom(r, xd::online::CustomFormatOf(r));
  return xd::online::Sanitized(r, pc);
}
void SaveLast() {
  if (std::getenv("XD_ONLINE_LOBBY_NO_SAVE") || xd::PlayerFilesReadOnly()) return;
  std::ofstream out(LastFile(), std::ios::binary | std::ios::trunc);
  out << xd::online::RulesToText(L.rules) << "\n";
}

void Note(const std::string& s) { std::fprintf(stderr, "[online lobby] %s\n", s.c_str()); }

void Fail(const std::string& why) {
  Note(why);
  L.conn.reset();
  L.step = Step::Message;
  L.message = why;
}

void StartHosting(const std::string& fixedCode);
void StartJoining();
bool sPairLink = false;
bool GroupOn();
bool GroupInPair();
void GroupHostStart();
void GroupJoined();
bool GroupReset();
void GroupOpened();
void GroupReport(xd::online::Outcome o);
void GroupTick();
bool StepGroup(ImDrawList* dl, const Screen& sc, const PortMenuInput* in);
void BeginTeam();
void UnsetResume() {
#ifdef _WIN32
  _putenv_s("XD_ONLINE_ROOM_RESUME", "");
#else
  unsetenv("XD_ONLINE_ROOM_RESUME");
#endif
}
bool ResumeDue(const WinWorkLayout* w) {
  if (w == nullptr || !IsTitleMenu(w) || w->state != 2 || w->pad_a4 != 0 || PortMenu_Active() || PortMenu_Pending()) return false;
  const char* r = std::getenv("XD_ONLINE_ROOM_RESUME");
  return r != nullptr && r[0] != '\0';
}

void Open(void*) {
  sOnlineKind = 1;
  if (gPcBox.phase == 2) {
    gPcBox.phase = 0;
    if (L.step == Step::Choose && L.rules.team == "save") {
      L.picked = gPcBox.picks;
      L.cursor = static_cast<int>(L.entries.size());
      L.listTop = std::max(0, L.cursor - 9);
    }
    Note("back from the PC box screen: " + std::to_string(gPcBox.picks.size()) + " chosen, step " + std::to_string(static_cast<int>(L.step)));
    return;
  }
  L = State();
  L.pc = xd::online::LobbyPcInfo();
  L.mine = xd::online::LobbyCapabilities();
  L.rules = LoadLast(L.pc);
  if (xd::online::LobbyLink() != nullptr) xd::online::LobbyLeave();
  const char* resume = std::getenv("XD_ONLINE_ROOM_RESUME");
  if (resume != nullptr && resume[0] != '\0') {
    const std::string r = resume;
    UnsetResume();
    if (const char* lan = std::getenv("XD_ONLINE_ROOM_RESUME_LAN")) ot::sLan = lan[0] == '1';
    const size_t a = r.find('|'), b = r.find('|', a + 1);
    const std::string what = r.substr(0, a), code = r.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
    Note("back from the restart: " + what + " room " + code);
    if (what == "local") {
      RoomRules rr;
      if (b != std::string::npos && xd::online::ParseRules(r.substr(b + 1), rr, nullptr)) L.rules = xd::online::Sanitized(rr, L.pc);
      ot::sHere = true;
      L.local = true;
      L.cover = code != "0";
      L.host = true;
      L.player = 0;
      Note("on this PC: back from the restart, the room is set up (" + xd::online::RulesText(L.rules) + "), player 1 chooses a team");
      BeginTeam();
    } else if (what == "host") {
      RoomRules rr;
      if (b != std::string::npos && xd::online::ParseRules(r.substr(b + 1), rr, nullptr)) L.rules = xd::online::Sanitized(rr, L.pc);
      L.step = Step::Settings;
      StartHosting(code);
    } else {
      L.typed = code;
      StartJoining();
    }
  }
  GroupOpened();
}

void Close(void*) {
  sOnlineKind = 0;
  if (gPcBox.phase != 0) return;
  ot::sHere = false;
  if (!L.started) L.conn.reset();
}

xdnet::ConnectionConfig MakeConfig(const xd::online::Fingerprint& fp) {
  xdnet::ConnectionConfig cfg = xdnet::Connection::defaultConfig();
  cfg.session.fingerprint = xd::online::Encode(fp);
  if (const char* d = std::getenv("XD_ONLINE_DIRECT"); d != nullptr && !sPairLink) {
    std::string cur;
    for (const char* c = d; ; c++) {
      if (*c == ';' || *c == '\0') { if (!cur.empty()) cfg.directPeers.push_back(cur); cur.clear(); } else cur += *c;
      if (*c == '\0') break;
    }
  }
  if (const char* lp = std::getenv("XD_ONLINE_LOCAL_PORT"); lp != nullptr && !sPairLink) cfg.localPort = static_cast<uint16_t>(std::atoi(lp));
  if (std::getenv("XD_ONLINE_NO_GO_BETWEEN")) cfg.useGoBetween = false;
  if (ot::sLan || (sPairLink && !cfg.useGoBetween)) ot::UseLan(cfg);
  L.addr = ot::AddrEntry();
  L.tried.clear();
  return cfg;
}

void StartHosting(const std::string& fixedCode = "") {
  SaveLast();
  xd::online::Fingerprint fp;
  fp.caps = L.mine;
  fp.rules = L.rules;
  if (!xd::online::EncodeFits(fp))
    return Fail(Tr("This room has too many settings to send to a friend. Switch some of them off (a long draft, edited Shadows, mods) and try again."));
  L.code = !fixedCode.empty() ? fixedCode : std::getenv("XD_ONLINE_CODE") ? xdnet::normalizeRoomCode(std::getenv("XD_ONLINE_CODE")) : xdnet::newRoomCode();
  L.host = true;
  gRecord = xd::online::Record();
  if (L.rules.group > 0 && !sPairLink && !L.local) return GroupHostStart();
  L.conn = std::make_unique<xdnet::Connection>();
  if (!L.conn->start(L.code, MakeConfig(fp))) return Fail(L.conn->status().text);
  L.step = Step::Connect;
  Note("hosting room " + xdnet::formatRoomCode(L.code) + ": " + xd::online::RulesText(L.rules));
}

void StartJoining() {
  xd::online::Fingerprint fp;
  fp.caps = L.mine;
  L.conn = std::make_unique<xdnet::Connection>();
  std::string typed = L.typed;
  if (const char* fixed = std::getenv("XD_ONLINE_CODE"); fixed != nullptr && !sPairLink) typed = fixed;
  L.code = xdnet::normalizeRoomCode(typed);
  L.host = false;
  gRecord = xd::online::Record();
  if (L.code.empty()) return Fail(Tr("That is not a room code. Check it and try again."));
  if (!L.conn->start(L.code, MakeConfig(fp))) return Fail(L.conn->status().text);
  L.step = Step::Connect;
  Note("joining room " + xdnet::formatRoomCode(L.code));
}

void Send(const std::string& line) {
  if (L.conn) L.conn->send(line, true);
}

void Reset() {
  if (GroupReset()) return;
  L.conn.reset();
  L.peer = Peer();
  L.judged = L.iAccepted = L.iReady = false;
  L.picked.clear();
  L.chosenSpecies.clear();
  L.step = Step::Menu;
}

void Follow() {
  if (!L.conn) return;
  const xdnet::ConnectionStatus st = L.conn->status();
  if (L.step == Step::Address && st.phase != xdnet::Phase::Connecting && st.phase != xdnet::Phase::WaitingForFriend && st.phase != xdnet::Phase::FindingAddress)
    L.step = Step::Connect;
  if (L.step == Step::Connect && st.phase == xdnet::Phase::Connected && !L.judged) {
    L.judged = true;
    xd::online::Fingerprint peer;
    if (!xd::online::Decode(st.peerFingerprint, peer)) {
      return Fail(Tr("Your friend's game does not speak the same online battle version. Update both games."));
    }
    L.theirs = peer.caps;
    if (L.host) {
      L.verdict = xd::online::Judge(L.mine, L.rules, peer.caps, false);
      if (!L.verdict.Ok()) {
        L.message = Fmt(Tr("Your friend can't play in this room: %s"), L.verdict.refuse.front().c_str());
        Note(L.message);
        {
          const xd::online::Verdict forGuest = xd::online::Judge(L.mine, L.rules, peer.caps, true);
          int sent = 0;
          for (const std::string& r : forGuest.refuse) {
            if (sent++ >= 3) break;
            Send(xd::online::Msg("REFUSE", r));
          }
        }
        L.step = Step::Message;
        return;
      }
      if (L.rules.format == xd::online::kCustomFormat) Send(xd::online::Msg("FMT", xd::online::EscapeFormatText(L.rules.customFormat)));
      L.step = Step::HostView;
    } else {
      L.rules = peer.rules;
      L.theirs = peer.caps;
      L.verdict = xd::online::Judge(peer.caps, peer.rules, L.mine, true);
      L.step = Step::JoinView;
    }
    Note(std::string("connected; room: ") + xd::online::RulesText(L.rules));
  }
  if (L.judged || L.step == Step::Connect) {
    std::vector<uint8_t> m;
    while (L.conn && L.conn->receive(m)) {
      const std::string line(m.begin(), m.end());
      if (!xd::online::Apply(L.peer, line) && line.compare(0, 2, "K ") == 0) { L.friendCardLine = line; L.haveFriendCard = true; }
    }
  }
  if (!L.host && L.judged && L.rules.format == xd::online::kCustomFormat && L.rules.customFormat.empty() && !L.peer.fmtText.empty()) {
    engine::rulesets::Format f;
    std::string why;
    if (engine::rulesets::ParseFormat(L.peer.fmtText, f, why) && f.id == xd::online::kCustomFormat && engine::rulesets::Digest(f) == L.rules.formatHash) {
      L.rules.customFormat = L.peer.fmtText;
      xd::online::FormatExtrasInto(L.rules, f);
      Note("the host's own rules arrived: " + L.peer.fmtText);
    } else {
      L.verdict.refuse.push_back(Tr("The room's own rules arrived damaged. Ask the host to make the room again."));
      Note("the host's own rules do not match the room's digest: " + L.peer.fmtText + (why.empty() ? "" : " (" + why + ")"));
    }
    L.peer.fmtText.clear();
  }
  if (!L.host && L.judged && L.step == Step::JoinView && L.verdict.refuse.empty() && !L.peer.refusals.empty()) {
    L.verdict.refuse = L.peer.refusals;
    Note("the host refuses this game: " + L.peer.refusals.front());
  }
  const bool refusalShown = !L.host && L.step == Step::JoinView && !L.verdict.Ok();
  if (L.host && L.judged && L.step == Step::HostView && (L.peer.left || L.peer.declined || st.phase == xdnet::Phase::Closed || st.phase == xdnet::Phase::Failed)) {
    Note("the friend left before accepting: the room " + xdnet::formatRoomCode(L.code) + " opens again");
    const std::string code = L.code;
    L.conn.reset();
    L.peer = Peer();
    L.judged = false;
    StartHosting(code);
  } else if (L.judged && (st.phase == xdnet::Phase::Closed || st.phase == xdnet::Phase::Failed) && L.step != Step::Message && !refusalShown) {
    Fail(Tr("The connection to your friend ended."));
  } else if (L.judged && L.peer.left && L.step != Step::Message && !refusalShown) {
    Fail(Tr("Your friend left the room."));
  }
}

void Title(ImDrawList* dl, const Screen& sc, const char* t) {
  if (L.local) { kit::Header(dl, sc, t, L.step == Step::Ready || L.step == Step::Settings ? Tr("On this PC") : Fmt(Tr("Player %d"), (L.step == Step::Preview ? L.pvPlayer : L.player) + 1)); return; }
  kit::Header(dl, sc, t, L.code.empty() ? "" : Fmt(Tr("Room %s"), xdnet::formatRoomCode(L.code).c_str()));
}
void Hint(ImDrawList* dl, const Screen& sc, const char* t) { kit::HintBar(dl, sc, t); }
void Buttons(ImDrawList* dl, const Screen& sc, float y, const std::vector<std::string>& labels, int cursor, float w = 240.f, float pitch = 44.f) {
  for (size_t i = 0; i < labels.size(); i++) kit::Button(dl, sc, 320.f - w / 2.f, y + pitch * static_cast<float>(i), w, labels[i], static_cast<int>(i) == cursor);
}

bool Back(const PortMenuInput* in) {
  if (in->pressed & PAD_BUTTON_B) {
    PlayMenuSound(kTitleMenu, kSoundBack);
    return true;
  }
  return false;
}
void Move(const PortMenuInput* in, int& cursor, int n) {
  if (in->repeat & PAD_BUTTON_UP) cursor = (cursor + n - 1) % n, PlayMenuSound(kTitleMenu, kSoundMove);
  if (in->repeat & PAD_BUTTON_DOWN) cursor = (cursor + 1) % n, PlayMenuSound(kTitleMenu, kSoundMove);
}

bool StepMenu(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  const char* items[3] = {"Make a room", "Join a room", "Back"};
  const int count = ot::sHere ? 2 : 3;
  if (L.menuCursor >= count) L.menuCursor = count - 1;
  Move(in, L.menuCursor, count);
  if (ot::CycleHow(in) && ot::sHere && L.menuCursor >= 2) L.menuCursor = 1;
  if (Back(in)) return false;
  if (in->pressed & PAD_BUTTON_A) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    const int choice = ot::sHere && L.menuCursor == 1 ? 2 : L.menuCursor;
    L.local = ot::sHere;
    if (choice == 0) L.step = Step::Settings, L.row = L.top = 0;
    else if (choice == 1) L.step = Step::Typing, L.typed.clear(), L.key = 0;
    else return false;
  }
  Title(dl, sc, Tr("BATTLE A FRIEND"));
  kit::Window(dl, sc, 100.f, 82.f, 540.f, 198.f);
  if (ot::sHere) {
    kit::Text(dl, sc, 124.f, 98.f, Tr("Make a room for two players,"), kit::kText, 0.8f, 392.f);
    kit::Text(dl, sc, 124.f, 124.f, Tr("each with a controller, on this PC."), kit::kText, 0.8f, 392.f);
  } else {
    kit::Text(dl, sc, 124.f, 98.f, Tr("Make a room and tell your friend its code,"), kit::kText, 0.8f, 392.f);
    kit::Text(dl, sc, 124.f, 124.f, Tr("or join the room your friend made."), kit::kText, 0.8f, 392.f);
  }
  ot::HowRow(dl, sc, 158.f);
  if (ot::sHere) Buttons(dl, sc, 212.f, {Tr(items[0]), Tr(items[2])}, L.menuCursor, 240.f, 42.f);
  else Buttons(dl, sc, 212.f, {Tr(items[0]), Tr(items[1]), Tr(items[2])}, L.menuCursor, 240.f, 42.f);
  ot::HowNote(dl, sc, ot::IpWarning());
  Hint(dl, sc, Tr("A: choose   Left/Right: how to connect   B: back"));
  return true;
}

constexpr int kVisibleRows = 9;
void BeginTeam();
void OpenBans(char kind);
std::string SpeciesName(uint16_t id);
bool StepSettings(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  std::vector<xd::online::Row> rows = xd::online::SettingRows(L.rules, L.pc);
  {
    xd::online::Row setups;
    setups.id = "setups";
    setups.title = "Saved setups";
    setups.options = {{"line", "Save, load or share..."}};
    rows.push_back(setups);
  }
  if (L.local) {
    xd::online::Row cover;
    cover.id = "local_cover";
    cover.title = "Turn cards";
    cover.options = {{"on", "On"}, {"off", "Off"}};
    cover.current = L.cover ? 0 : 1;
    rows.push_back(cover);
  }
  const int n = static_cast<int>(rows.size()) + 1;
  L.row = std::min(L.row, n - 1);
  Move(in, L.row, n);
  if (Back(in)) { L.step = Step::Menu; return true; }
  const bool onButton = L.row == n - 1;
  if (!onButton) {
    int d = 0;
    if (in->repeat & PAD_BUTTON_LEFT) d = -1;
    if (in->repeat & PAD_BUTTON_RIGHT) d = 1;
    const std::string& rid = rows[static_cast<size_t>(L.row)].id;
    if (rid == "local_cover") {
      if (d != 0 || (in->pressed & PAD_BUTTON_A)) { L.cover = !L.cover; PlayMenuSound(kTitleMenu, kSoundMove); }
      d = 0;
    }
    if ((in->pressed & PAD_BUTTON_A) && (rid == "clauses" || rid == "bans")) {
      PlayMenuSound(kTitleMenu, kSoundChoose);
      L.step = Step::Details;
      return true;
    }
    if (rid == "setups") {
      d = 0;
      if (in->pressed & PAD_BUTTON_A) {
        PlayMenuSound(kTitleMenu, kSoundChoose);
        L.setupCursor = L.setupTop = 0;
        L.setupNote.clear(), L.setupCode.clear();
        L.step = Step::Setups;
        return true;
      }
    }
    if ((in->pressed & PAD_BUTTON_A) && (rid == "c_bsp" || rid == "c_bmv" || rid == "c_bit" || rid == "c_bab")) {
      PlayMenuSound(kTitleMenu, kSoundChoose);
      OpenBans(rid == "c_bsp" ? 'p' : rid == "c_bmv" ? 'm' : rid == "c_bit" ? 'i' : 'a');
      return true;
    }
    if ((in->pressed & PAD_BUTTON_A) && rid == "format") {
      PlayMenuSound(kTitleMenu, kSoundChoose);
      L.fmtCursor = 0;
      if (L.rules.format.empty()) L.fmtCursor = static_cast<int>(L.pc.formats.size());
      for (size_t i = 0; i < L.pc.formats.size(); i++) if (L.pc.formats[i].id == L.rules.format) L.fmtCursor = static_cast<int>(i);
      L.step = Step::FormatList;
      return true;
    }
    if ((in->pressed & PAD_BUTTON_A) && !rows[static_cast<size_t>(L.row)].number && rid != "preview" && rid != "timers" && rid.compare(0, 3, "c_b") != 0) d = 1;
    if (d != 0) {
      if (xd::online::Cycle(L.rules, rows[static_cast<size_t>(L.row)].id, d, L.pc)) PlayMenuSound(kTitleMenu, kSoundMove);
      else PlayMenuSound(kTitleMenu, kSoundBack);
    }
  } else if (in->pressed & PAD_BUTTON_A) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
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
    return true;
  }
  if (L.row < L.top) L.top = L.row;
  if (L.row >= L.top + kVisibleRows) L.top = L.row - kVisibleRows + 1;
  Title(dl, sc, Tr("ROOM SETTINGS"));
  kit::Window(dl, sc, 40.f, 72.f, 600.f, 388.f);
  for (int r = 0; r < kVisibleRows; r++) {
    const int i = L.top + r;
    if (i >= n) break;
    const float y = 82.f + 33.f * static_cast<float>(r);
    const bool sel = i == L.row;
    if (i == n - 1) {
      kit::Button(dl, sc, 210.f, y, 220.f, Tr("Make the room"), sel);
      continue;
    }
    if (sel) kit::RowSel(dl, sc, 48.f, 592.f, y, 30.f);
    const xd::online::Row& row = rows[static_cast<size_t>(i)];
    kit::Text(dl, sc, 76.f, y + 6.f, Tr(row.title), sel ? kit::kText : kit::kSoft, 0.78f, 236.f, 1);
    kit::Value(dl, sc, 322.f, y + 3.f, 262.f, Tr(row.Current().label), sel, sel ? kit::kText : kit::kGold);
    if (row.id == "format" || row.id == "clauses" || row.id == "bans" || row.id.compare(0, 3, "c_b") == 0) kit::Text(dl, sc, 572.f, y + 8.f, "...", kit::kDim, 0.7f);
  }
  if (L.top > 0) kit::Arrow(dl, sc, 320.f, 78.f, true);
  if (L.top + kVisibleRows < n) kit::Arrow(dl, sc, 320.f, 384.f, false);
  if (!onButton && rows[static_cast<size_t>(L.row)].id == "format" && !L.rules.format.empty()) {
    kit::Window(dl, sc, 40.f, 394.f, 600.f, 440.f);
    kit::Para(dl, sc, 64.f, 403.f, 512.f, xd::rulesets::text::FormatInfo(L.rules.format), kit::kText, 0.62f, 14.f, 3);
  }
  if (!onButton && rows[static_cast<size_t>(L.row)].id == "local_cover") {
    kit::Window(dl, sc, 40.f, 394.f, 600.f, 440.f);
    kit::Para(dl, sc, 64.f, 403.f, 512.f, Tr("On: before each player's choice a card hides the battle until that player presses A on his controller."), kit::kText, 0.66f, 15.f, 2);
  }
  if (!onButton) {
    const std::string info = xd::online::RowInfo(rows[static_cast<size_t>(L.row)].id);
    if (!info.empty()) {
      kit::Window(dl, sc, 40.f, 394.f, 600.f, 440.f);
      kit::Para(dl, sc, 64.f, 403.f, 512.f, Tr(info.c_str()), kit::kText, 0.62f, 14.f, 3);
    }
  }
  if (!onButton && rows[static_cast<size_t>(L.row)].id == "edited") {
    kit::Window(dl, sc, 40.f, 394.f, 600.f, 440.f);
    kit::Para(dl, sc, 64.f, 403.f, 512.f, L.rules.editedShadows ? Tr("Allowed: Shadow Pokemon made with the save editor can come in too.") : Tr("Shadow Pokemon made with the save editor. Not allowed: a team with one can't come in."),
              kit::kText, 0.66f, 15.f, 2);
  }
  if (!onButton) {
    const xd::online::Row& row = rows[static_cast<size_t>(L.row)];
    std::vector<const xd::online::Option*> greyed;
    for (const xd::online::Option& o : row.options) {
      if (o.enabled || std::any_of(greyed.begin(), greyed.end(), [&](const xd::online::Option* g) { return g->why == o.why; })) continue;
      greyed.push_back(&o);
    }
    if (greyed.size() == 1) {
      kit::Window(dl, sc, 40.f, 394.f, 600.f, 440.f);
      kit::Para(dl, sc, 64.f, 403.f, 512.f, Tr(greyed[0]->label) + ": " + Tr(greyed[0]->why), kit::kBad, 0.66f, 15.f, 2);
    } else if (greyed.size() > 1) {
      kit::Window(dl, sc, 40.f, 394.f, 600.f, 440.f);
      float y = 399.f;
      int left = 3;
      for (const xd::online::Option* o : greyed) {
        if (left <= 0) break;
        const int used = kit::Para(dl, sc, 64.f, y, 512.f, Tr(o->label) + ": " + Tr(o->why), kit::kBad, 0.58f, 12.5f, left);
        y += 12.5f * static_cast<float>(used);
        left -= used;
      }
    }
  }
  Hint(dl, sc, Tr("Up / down: choose   Left / right: change   A: open \"...\"   B: back"));
  return true;
}

extern "C" {
void* pokemonTokuseiDataBiosGetPtr(u16 id);
u32 pokemonTokuseiDataBiosGetName(void* data);
}
bool EnsureRules();
std::string BanName(char kind, int id) {
  if (!L.rulesData) return std::string();
  const xd::save::GameNames* n = L.rulesData->names.get();
  switch (kind) {
  case 'p': {
    const xd::legality::Rules& r = L.rulesData->rules;
    for (size_t i = 1; i < r.species.size(); i++) if (r.species[i].exists && r.species[i].national == id && (r.species[i].formOf == 0 || r.species[i].formOf == i)) return SpeciesName(static_cast<uint16_t>(i));
    return std::string();
  }
  case 'm': return n ? n->Move(static_cast<uint16_t>(id)) : std::string();
  case 'i': return n ? n->Item(static_cast<uint16_t>(id)) : std::string();
  case 'a': {
    void* t = pokemonTokuseiDataBiosGetPtr(static_cast<u16>(id));
    if (t == nullptr) return std::string();
    const u32 msg = pokemonTokuseiDataBiosGetName(t);
    return msg ? xd::pokedex::Utf8(GSmsgGetGSchar(msg)) : std::string();
  }
  }
  return std::string();
}
void OpenBans(char kind) {
  L.banKind = kind;
  L.banChoices.clear();
  L.banCursor = L.banTop = 0;
  if (!EnsureRules()) { L.step = Step::Message; return; }
  std::set<int> seen;
  const int top = kind == 'p' ? 1000 : kind == 'm' ? 1000 : kind == 'i' ? 1000 : 400;
  int empties = 0;
  for (int id = 1; id < top && empties < 120; id++) {
    const std::string name = BanName(kind, id);
    if (name.empty() || name[0] == '#' || name == "-" || name == "----") { empties++; continue; }
    empties = 0;
    if (seen.insert(id).second) L.banChoices.push_back({id, name});
  }
  std::stable_sort(L.banChoices.begin(), L.banChoices.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
  Note(Fmt("ban list %c: %d to choose from", kind, static_cast<int>(L.banChoices.size())));
  L.step = Step::Bans;
}
bool StepBans(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  const int n = static_cast<int>(L.banChoices.size());
  if (Back(in)) { L.step = Step::Settings; return true; }
  if (n > 0) {
    Move(in, L.banCursor, n);
    if (in->repeat & PAD_BUTTON_RIGHT) L.banCursor = std::min(n - 1, L.banCursor + 10), PlayMenuSound(kTitleMenu, kSoundMove);
    if (in->repeat & PAD_BUTTON_LEFT) L.banCursor = std::max(0, L.banCursor - 10), PlayMenuSound(kTitleMenu, kSoundMove);
    if (in->pressed & PAD_BUTTON_A) {
      if (xd::online::ToggleBan(L.rules, L.banKind, L.banChoices[static_cast<size_t>(L.banCursor)].first)) PlayMenuSound(kTitleMenu, kSoundChoose);
      else PlayMenuSound(kTitleMenu, kSoundBack);
    }
  }
  constexpr int kShown = 9;
  if (L.banCursor < L.banTop) L.banTop = L.banCursor;
  if (L.banCursor >= L.banTop + kShown) L.banTop = L.banCursor - kShown + 1;
  const std::vector<int> banned = xd::online::Bans(L.rules, L.banKind);
  const char* titles[] = {"BANNED POKEMON", "BANNED MOVES", "BANNED ITEMS", "BANNED ABILITIES"};
  Title(dl, sc, Tr(titles[L.banKind == 'p' ? 0 : L.banKind == 'm' ? 1 : L.banKind == 'i' ? 2 : 3]));
  kit::Window(dl, sc, 40.f, 72.f, 600.f, 388.f);
  for (int k = 0; k < kShown; k++) {
    const int i = L.banTop + k;
    if (i >= n) break;
    const float y = 82.f + 33.f * static_cast<float>(k);
    const bool sel = i == L.banCursor;
    const bool on = std::find(banned.begin(), banned.end(), L.banChoices[static_cast<size_t>(i)].first) != banned.end();
    if (sel) kit::RowSel(dl, sc, 48.f, 592.f, y, 30.f);
    kit::Text(dl, sc, 76.f, y + 6.f, L.banChoices[static_cast<size_t>(i)].second, on ? kit::kBad : sel ? kit::kText : kit::kSoft, 0.78f, 330.f, 1);
    kit::Value(dl, sc, 420.f, y + 3.f, 160.f, on ? Tr("Banned") : Tr("Allowed"), sel, on ? kit::kBad : kit::kDim);
  }
  if (L.banTop > 0) kit::Arrow(dl, sc, 320.f, 78.f, true);
  if (L.banTop + kShown < n) kit::Arrow(dl, sc, 320.f, 384.f, false);
  std::string list;
  for (int id : banned) { const std::string nm = BanName(L.banKind, id); list += (list.empty() ? "" : ", ") + (nm.empty() ? "#" + std::to_string(id) : nm); }
  kit::Window(dl, sc, 40.f, 394.f, 600.f, 440.f);
  kit::Para(dl, sc, 64.f, 403.f, 512.f, banned.empty() ? std::string(Tr("Nothing is banned on this list yet.")) : Fmt(Tr("Banned (%d): %s"), static_cast<int>(banned.size()), list.c_str()), kit::kText, 0.62f, 14.f, 3);
  Hint(dl, sc, Tr("Up / down: choose   Left / right: 10 at a time   A: ban / allow   B: back"));
  return true;
}

bool StepSetups(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  const std::filesystem::path folder = xd::SettingsFolder();
  const std::vector<xd::online::SavedSetup> saved = xd::online::ListSetups(folder);
  std::vector<std::string> items = {Tr("Save these settings"), Tr("Show the share code"), Tr("Paste a share code")};
  for (const xd::online::SavedSetup& s : saved) items.push_back(Fmt(Tr("Load \"%s\""), s.name.c_str()));
  const int n = static_cast<int>(items.size());
  if (Back(in)) { L.step = Step::Settings; return true; }
  Move(in, L.setupCursor, n);
  L.setupCursor = std::min(L.setupCursor, n - 1);
  const int sel = L.setupCursor;
  if (in->pressed & PAD_BUTTON_A) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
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
      L.rules = xd::online::Sanitized(saved[static_cast<size_t>(sel - 3)].rules, L.pc);
      L.setupNote = Fmt(Tr("\"%s\" is loaded."), saved[static_cast<size_t>(sel - 3)].name.c_str());
    }
  }
  if ((in->pressed & PAD_BUTTON_X) && sel >= 3 && !xd::PlayerFilesReadOnly()) {
    PlayMenuSound(kTitleMenu, kSoundBack);
    xd::online::DeleteSetup(folder, saved[static_cast<size_t>(sel - 3)].name);
    L.setupNote = Fmt(Tr("\"%s\" is deleted."), saved[static_cast<size_t>(sel - 3)].name.c_str());
  }
  constexpr int kShown = 7;
  if (L.setupCursor < L.setupTop) L.setupTop = L.setupCursor;
  if (L.setupCursor >= L.setupTop + kShown) L.setupTop = L.setupCursor - kShown + 1;
  Title(dl, sc, Tr("SAVED SETUPS"));
  kit::Window(dl, sc, 40.f, 72.f, 600.f, 322.f);
  for (int k = 0; k < kShown; k++) {
    const int i = L.setupTop + k;
    if (i >= n) break;
    const float y = 82.f + 33.f * static_cast<float>(k);
    if (i == sel) kit::RowSel(dl, sc, 48.f, 592.f, y, 30.f);
    kit::Text(dl, sc, 76.f, y + 6.f, items[static_cast<size_t>(i)], i == sel ? kit::kText : i < 3 ? kit::kGold : kit::kSoft, 0.78f, 500.f, 1);
  }
  if (L.setupTop > 0) kit::Arrow(dl, sc, 320.f, 78.f, true);
  if (L.setupTop + kShown < n) kit::Arrow(dl, sc, 320.f, 318.f, false);
  kit::Window(dl, sc, 40.f, 328.f, 600.f, 440.f);
  float y = 336.f;
  if (!L.setupCode.empty()) y += 24.f * static_cast<float>(kit::Para(dl, sc, 64.f, y, 512.f, L.setupCode, kit::kGold, 0.78f, 24.f, 3));
  if (!L.setupNote.empty()) kit::Para(dl, sc, 64.f, y + 2.f, 512.f, L.setupNote, kit::kText, 0.62f, 14.f, 3);
  else if (sel >= 3) kit::Para(dl, sc, 64.f, y + 2.f, 512.f, xd::online::RulesText(saved[static_cast<size_t>(sel - 3)].rules), kit::kSoft, 0.55f, 13.f, 6);
  Hint(dl, sc, sel >= 3 ? Tr("A: load   X: delete   B: back") : Tr("A: choose   B: back"));
  return true;
}

bool StepDetails(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  if (Back(in)) { L.step = Step::Settings; return true; }
  namespace tx = xd::rulesets::text;
  const engine::rulesets::Format* f = xd::online::RoomFormat(L.rules);
  Title(dl, sc, Tr("CLAUSES AND BANS"));
  kit::Window(dl, sc, 20.f, 76.f, 620.f, 270.f);
  kit::Text(dl, sc, 45.f, 82.f, Tr("Clauses"), kit::kGold, 0.8f, 200.f, 1);
  const char* ids[] = {"species", "item", "sleep", "ohko", "evasion"};
  for (int i = 0; i < 5; i++) {
    const float y = 104.f + 32.f * static_cast<float>(i);
    const bool on = f != nullptr && f->clauses.count(ids[i]) > 0;
    kit::Text(dl, sc, 55.f, y, tx::ClauseName(ids[i]), kit::kText, 0.75f, 120.f, 1);
    kit::Text(dl, sc, 135.f, y + 4.f, tx::ClauseInfo(ids[i]), kit::kSoft, 0.46f, 295.f);
    const bool atTeam = engine::rulesets::ClauseCheckedAtSubmit(ids[i]);
    kit::Text(dl, sc, 435.f, y + 4.f, atTeam ? Tr("team step") : Tr("battle rule"), kit::kDim, 0.5f, 70.f);
    kit::Value(dl, sc, 520.f, y - 3.f, 80.f, on ? Tr("On") : Tr("Off"), false, on ? kit::kGold : kit::kDim);
  }
  kit::Window(dl, sc, 20.f, 280.f, 620.f, 392.f);
  kit::Text(dl, sc, 45.f, 285.f, Tr("Bans"), kit::kGold, 0.8f, 200.f, 1);
  const bool leg = f != nullptr && f->bannedCategories.count("legendary") > 0, myth = f != nullptr && f->bannedCategories.count("mythical") > 0;
  kit::Text(dl, sc, 55.f, 308.f, tx::CategoryName("legendary"), kit::kText, 0.72f, 220.f, 1);
  kit::Value(dl, sc, 490.f, 304.f, 110.f, leg ? Tr("Not allowed") : Tr("Allowed"), false, leg ? kit::kGold : kit::kDim);
  kit::Text(dl, sc, 55.f, 336.f, tx::CategoryName("mythical"), kit::kText, 0.72f, 220.f, 1);
  kit::Value(dl, sc, 490.f, 332.f, 110.f, myth ? Tr("Not allowed") : Tr("Allowed"), false, myth ? kit::kGold : kit::kDim);
  const size_t n = f != nullptr ? f->bannedSpecies.size() + f->bannedItems.size() + f->bannedMoves.size() + f->bannedAbilities.size() : 0;
  kit::Text(dl, sc, 55.f, 362.f, n > 0 ? Fmt(Tr("Ban list: %d entries (species, items, moves, abilities)"), static_cast<int>(n)) : std::string(Tr("Ban list: none")), kit::kSoft, 0.62f, 540.f);
  kit::Window(dl, sc, 20.f, 398.f, 620.f, 436.f);
  kit::Para(dl, sc, 40.f, 406.f, 560.f, Tr("Only our own categories and a list. No outside tier lists; a format file can carry its own ban list. The clauses are the format's own: choose another format to change them."), kit::kText, 0.6f, 14.f, 2);
  Hint(dl, sc, Tr("B: back"));
  return true;
}

bool StepTyping(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  const int nkeys = 31;
  if (ImGui::GetCurrentContext() != nullptr) {
    for (ImWchar ch : ImGui::GetIO().InputQueueCharacters) {
      const char u = static_cast<char>(std::toupper(static_cast<int>(ch)));
      if (ch < 128 && std::strchr(ot::kAlphabet, u) != nullptr && static_cast<int>(L.typed.size()) < ot::kCodeLen) L.typed += u;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Backspace, true) && !L.typed.empty()) L.typed.pop_back();
  }
  const int row = L.key / ot::kKeyCols;
  if (L.key < 32) {
    if (in->repeat & PAD_BUTTON_LEFT) L.key = std::max(0, L.key - 1), PlayMenuSound(kTitleMenu, kSoundMove);
    if (in->repeat & PAD_BUTTON_RIGHT) L.key = std::min(31, L.key + 1), PlayMenuSound(kTitleMenu, kSoundMove);
    if (in->repeat & PAD_BUTTON_UP) L.key = row > 0 ? L.key - ot::kKeyCols : L.key, PlayMenuSound(kTitleMenu, kSoundMove);
    if (in->repeat & PAD_BUTTON_DOWN) L.key = (row < 3 && L.key + ot::kKeyCols <= 32) ? L.key + ot::kKeyCols : 33, PlayMenuSound(kTitleMenu, kSoundMove);
  } else if (in->repeat & PAD_BUTTON_UP) {
    L.key = 24, PlayMenuSound(kTitleMenu, kSoundMove);
  }
  if (Back(in)) { L.step = Step::Menu; return true; }
  if ((in->pressed & PAD_BUTTON_X) && !L.typed.empty()) L.typed.pop_back();
  const bool full = static_cast<int>(L.typed.size()) == ot::kCodeLen;
  if (((in->pressed & PAD_BUTTON_START) || ((in->pressed & PAD_BUTTON_A) && L.key == 33)) && full) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    StartJoining();
    return true;
  }
  if (in->pressed & PAD_BUTTON_A) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    if (L.key < nkeys) { if (static_cast<int>(L.typed.size()) < ot::kCodeLen) L.typed += ot::kAlphabet[L.key]; }
    else if (L.key == 31 && !L.typed.empty()) L.typed.pop_back();
  }
  Title(dl, sc, Tr("BATTLE A FRIEND"));
  kit::TitledWindow(dl, sc, 90.f, 76.f, 550.f, 150.f, Tr("Type your friend's room code"));
  std::string shown;
  for (int i = 0; i < ot::kCodeLen; i++) shown += i < static_cast<int>(L.typed.size()) ? L.typed[static_cast<size_t>(i)] : '_';
  ot::CodeLine(dl, sc, 114.f, shown, 1.3f);
  ot::Keyboard(dl, sc, L.key, full, 158.f);
  kit::Window(dl, sc, 90.f, 380.f, 550.f, 436.f);
  kit::Para(dl, sc, 114.f, 392.f, 412.f, ot::IpWarning(), kit::kBad, 0.7f, 17.f, 2);
  Hint(dl, sc, Tr("D-pad: choose  A: type  X: delete  START: join  B: back"));
  (void)nkeys;
  return true;
}

std::vector<std::string> RoomLinesTr(const RoomRules& r);

bool StepConnect(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  if (Back(in)) { Reset(); return true; }
  const xdnet::ConnectionStatus st = L.conn->status();
  const bool lan = st.lan;
  if (lan && st.phase != xdnet::Phase::Failed && st.phase != xdnet::Phase::Closed && (in->pressed & PAD_BUTTON_Y)) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    L.addr = ot::AddrEntry();
    L.step = Step::Address;
    return true;
  }
  Title(dl, sc, L.host ? Tr("YOUR ROOM") : Tr("JOINING A ROOM"));
  const bool failed = st.phase == xdnet::Phase::Failed;
  kit::Window(dl, sc, 90.f, 80.f, 550.f, 336.f, failed);
  if (L.host) {
    kit::TextC(dl, sc, 90.f, 96.f, 460.f, Tr("Room code (tell your friend):"), kit::kText, 0.8f);
    kit::TextC(dl, sc, 90.f, 122.f, 460.f, xdnet::formatRoomCode(L.code), kit::kGold, 1.9f, 1);
    const std::vector<std::string> lines = RoomLinesTr(L.rules);
    kit::TextC(dl, sc, 100.f, 176.f, 440.f, lines[0] + "; " + lines[1], kit::kSoft, 0.6f);
  } else {
    kit::TextC(dl, sc, 90.f, 100.f, 460.f, Fmt(Tr("Room code: %s"), xdnet::formatRoomCode(L.code).c_str()), kit::kGold, 1.f, 1);
  }
  if (lan) {
    if (!failed) kit::Ring(dl, sc, 150.f, 244.f, 26.f);
    kit::Para(dl, sc, failed ? 116.f : 196.f, 208.f, failed ? 410.f : 330.f, ot::LanStatus(st, L.host), failed ? kit::kBad : kit::kText, 0.85f, 24.f, 3);
    ot::LanConnect(dl, sc, st, L.tried);
    Hint(dl, sc, failed ? Tr("B: cancel") : Tr("Y: type the other PC's address   B: cancel"));
    return true;
  }
  if (!failed) kit::Ring(dl, sc, 150.f, 258.f, 26.f);
  kit::Para(dl, sc, failed ? 116.f : 196.f, 214.f, failed ? 410.f : 330.f, st.text + (st.detail.empty() ? "" : " " + st.detail), failed ? kit::kBad : kit::kText, 0.85f, 24.f, 4);
  kit::Window(dl, sc, 90.f, 346.f, 550.f, 432.f);
  kit::Para(dl, sc, 114.f, 362.f, 412.f, ot::IpWarning(), kit::kBad, 0.78f, 21.f, 3);
  Hint(dl, sc, Tr("B: cancel"));
  return true;
}

bool StepAddress(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  const int r = ot::AddressStep(dl, sc, in, L.addr, L.host ? Tr("YOUR ROOM") : Tr("JOINING A ROOM"));
  if (r == 1 && L.conn && L.conn->addPeer(L.addr.typed)) L.tried = L.addr.typed, Note("an address was typed (same network)");
  if (r != 0) L.step = Step::Connect;
  return true;
}

std::vector<std::string> RoomLinesTr(const RoomRules& r) {
  std::vector<std::string> l;
  const std::string old = xd::online::RoomOldRuleSet(r);
  l.push_back(Fmt(Tr("Rules: %s"), old == "gen4pokemon" ? Tr("Gen 4 Pokemon with the classic XD rules") : old == "gen4" ? Tr("Gen 4 Pokemon and moves") : old == "gen4mt" ? Tr("Gen 4 Pokemon and moves with the modern types") : L.pc.edition == "xg" ? Tr("Classic XG") : Tr("Classic XD")));
  l.push_back(Fmt(Tr("Battle: %s, physical/special split %s"), r.style == "double" ? Tr("double") : Tr("single"), r.split ? Tr("on") : Tr("off")));
  l.push_back(Fmt(Tr("Teams: %s"), r.team == "preset"   ? Tr("preset teams")
                                   : r.team == "save"   ? Tr("you bring a team from one of your saves")
                                   : r.team == "free12" || r.team == "free14" ? Tr("free pick")
                                   : r.team == "draft"  ? Tr("snake draft")
                                                        : Tr("random offers")));
  if (r.team != "preset") {
    const std::vector<int> pool = xd::online::PoolGens(r);
    std::string t = xd::online::PoolText(pool);
    if (t.compare(0, 4, "Gen ") == 0) t = Fmt(Tr("Gen %s"), t.substr(4).c_str());
    {
      const std::string word = std::string(" ") + Tr("and") + " ";
      for (std::string::size_type at = t.find(" and "); at != std::string::npos; at = t.find(" and ", at + word.size())) t.replace(at, 5, word);
    }
    l.push_back(Fmt(Tr("Pokemon: %s"), t.c_str()) + (xd::online::RoomGen57Pokemon(r) ? std::string(" ") + Tr("(both players need the same Gen 5-7 pack)") : std::string()));
  } else if (xd::online::RoomGen57Pokemon(r)) l.push_back(Tr("Pokemon: Gen 1-7 (both players need the same Gen 5-7 pack)"));
  if (r.team == "draft" || r.team == "offer") {
    xd::online::draft::Settings ds;
    xd::online::draft::ParseSettings(r.team == "offer" ? "offer" : "snake", r.draft, ds, nullptr);
    l.push_back(Fmt(Tr("Draft: %s"), xd::online::draft::SettingsDescribe(ds).c_str()));
  }
  l.push_back(Fmt(Tr("Levels: %s"), (r.level == "asis" ? std::string(Tr("as they are"))
                                    : r.level.compare(0, 4, "all:") == 0 ? Fmt(Tr("all set to level %s"), r.level.substr(4).c_str())
                                                                         : Fmt(Tr("capped at level %s"), r.level.substr(4).c_str())).c_str()));
  l.push_back(Fmt(Tr("Items: %s"), r.items == "none" ? Tr("none") : r.items == "bag" ? Tr("your own bag items (not used up in your save)") : Tr("standard kit (Max Potion, Full Heal, Revive)")));
  l.push_back(Fmt(Tr("Time per choice: %s"), (r.timerSeconds == 0 ? std::string(Tr("no limit")) : Fmt(Tr("%d seconds"), r.timerSeconds)).c_str()));
  l.push_back(Fmt(Tr("Shadow Pokemon: %s"), !r.shadowAllowed ? Tr("not allowed") : r.shadowObey == "story" ? Tr("allowed, they may refuse orders as in the story") : Tr("allowed, they obey like purified ones")));
  if (r.shadowAllowed) l.push_back(Fmt(Tr("Edited Shadows: %s"), r.editedShadows ? Tr("allowed") : Tr("not allowed")));
  return l;
}

std::string TrVerdictLine(const std::string& s) {
  if (s == "This room plays with Gen 5-7 Pokemon. You need the Gen 5-7 pack from your Ultra Sun or Ultra Moon (the launcher makes it on its Extra assets page).")
    return Tr("This room plays with Gen 5-7 Pokemon. You need the Gen 5-7 pack from your Ultra Sun or Ultra Moon (the launcher makes it on its Extra assets page).");
  if (s == "Your friend does not have the Gen 5-7 pack (from Ultra Sun or Ultra Moon), which this room needs.")
    return Tr("Your friend does not have the Gen 5-7 pack (from Ultra Sun or Ultra Moon), which this room needs.");
  if (s == "The game restarts with the Gen 5-7 Pokemon for this battle (it comes back to your own game afterwards).")
    return Tr("The game restarts with the Gen 5-7 Pokemon for this battle (it comes back to your own game afterwards).");
  if (s == "Your friend's game restarts with the Gen 5-7 Pokemon (it comes back to your own game afterwards).")
    return Tr("Your friend's game restarts with the Gen 5-7 Pokemon (it comes back to your own game afterwards).");
  if (s == "This room plays with Gen 4 Pokemon. You need the Gen 4 pack from your Pokemon Battle Revolution disc (the launcher makes it).")
    return Tr("This room plays with Gen 4 Pokemon. You need the Gen 4 pack from your Pokemon Battle Revolution disc (the launcher makes it).");
  if (s == "Your friend does not have the Gen 4 pack from the Pokemon Battle Revolution disc, which this room needs.")
    return Tr("Your friend does not have the Gen 4 pack from the Pokemon Battle Revolution disc, which this room needs.");
  if (s == "Your friend's Gen 4 pack is a different version from yours. Ask them to make it again in the launcher.")
    return Tr("Your friend's Gen 4 pack is a different version from yours. Ask them to make it again in the launcher.");
  if (s == "Your friend's Gen 5-7 pack is a different version from yours. Ask them to make it again in the launcher.")
    return Tr("Your friend's Gen 5-7 pack is a different version from yours. Ask them to make it again in the launcher.");
  if (s == "The game data of the two games differs in a way the list above does not explain. Both players should use the same game version.")
    return Tr("The game data of the two games differs in a way the list above does not explain. Both players should use the same game version.");
  if (s == "The room was made by another version of the game (its battles are not the same as yours). Both players need the same game version: update the game, or ask your friend to.")
    return Tr("The room was made by another version of the game (its battles are not the same as yours). Both players need the same game version: update the game, or ask your friend to.");
  if (s == "Your friend's game is another version from yours (its battles are not the same as yours). Both players need the same game version: ask them to update the game, or update yours.")
    return Tr("Your friend's game is another version from yours (its battles are not the same as yours). Both players need the same game version: ask them to update the game, or update yours.");
  for (const bool room : {true, false}) {
    const std::string head = room ? "This room's game is another version (" : "Your friend's game is another version (";
    const std::string mid = "). You have ", tail = ". Both players need the same game version.";
    if (s.compare(0, head.size(), head) != 0 || s.size() < tail.size() || s.compare(s.size() - tail.size(), tail.size(), tail) != 0) continue;
    const size_t m = s.find(mid, head.size());
    if (m == std::string::npos) continue;
    const std::string theirs = s.substr(head.size(), m - head.size()), mine = s.substr(m + mid.size(), s.size() - tail.size() - (m + mid.size()));
    return Fmt(room ? Tr("This room's game is another version (%s). You have %s. Both players need the same game version.")
                    : Tr("Your friend's game is another version (%s). You have %s. Both players need the same game version."),
               theirs.c_str(), mine.c_str());
  }
  {
    const std::string head = "Your game has mods that this room does not use: ", tail = ". A restart keeps your mods: switch them off on the MODS page (EXTRAS), then come back.";
    if (s.size() > head.size() + tail.size() && s.compare(0, head.size(), head) == 0 && s.compare(s.size() - tail.size(), tail.size(), tail) == 0)
      return Fmt(Tr("Your game has mods that this room does not use: %s. A restart keeps your mods: switch them off on the MODS page (EXTRAS), then come back."),
                 s.substr(head.size(), s.size() - head.size() - tail.size()).c_str());
  }
  return s;
}

std::string TrRecord(const xd::online::Record& r) {
  if (r.Battles() == 0) return Tr("no battles yet");
  std::string t = Fmt(r.wins == 1 ? Tr("%d win") : Tr("%d wins"), r.wins) + ", " + Fmt(r.losses == 1 ? Tr("%d loss") : Tr("%d losses"), r.losses);
  if (r.draws > 0) t += ", " + Fmt(r.draws == 1 ? Tr("%d draw") : Tr("%d draws"), r.draws);
  if (r.unfinished > 0) t += ", " + Fmt(Tr("%d unfinished"), r.unfinished);
  return t;
}

std::string TrOutcomeText(xd::online::Outcome o) {
  switch (o) {
  case xd::online::Outcome::Won: return Tr("You won the battle!");
  case xd::online::Outcome::Lost: return Tr("You lost the battle.");
  case xd::online::Outcome::YouQuit: return Tr("You gave in. Your friend wins.");
  case xd::online::Outcome::FriendQuit: return Tr("Your friend gave in. You win!");
  case xd::online::Outcome::ConnectionLost: return Tr("The connection to your friend was lost. The battle ended without a winner.");
  case xd::online::Outcome::Desync: return Tr("The two games stopped agreeing about the battle, so it was ended. Nobody won.");
  case xd::online::Outcome::Draw: return Tr("The battle ended in a draw.");
  }
  return "";
}

std::string TrLocalOutcomeText(xd::online::Outcome o) {
  switch (o) {
  case xd::online::Outcome::Won: return Tr("Player 1 wins the battle!");
  case xd::online::Outcome::Lost: return Tr("Player 2 wins the battle!");
  case xd::online::Outcome::YouQuit: return Tr("Player 1 gave in. Player 2 wins!");
  case xd::online::Outcome::FriendQuit: return Tr("Player 2 gave in. Player 1 wins!");
  default: return TrOutcomeText(o);
  }
}

float DrawRoom(ImDrawList* dl, const Screen& sc, float y) {
  const std::vector<std::string> lines = RoomLinesTr(L.rules);
  const float bottom = y + 44.f + 18.f * static_cast<float>(lines.size());
  kit::TitledWindow(dl, sc, 40.f, y, 600.f, bottom, Tr("ROOM SETTINGS"));
  for (size_t i = 0; i < lines.size(); i++) kit::Text(dl, sc, 64.f, y + 39.f + 18.f * static_cast<float>(i), lines[i], kit::kText, 0.66f, 512.f);
  return bottom;
}

std::string FormatTitle(const RoomRules& r) { return r.format.empty() ? std::string(Tr("Custom")) : xd::rulesets::text::FormatName(r.format, r.format); }
std::string LevelsText(const RoomRules& r) {
  return r.level == "asis" ? std::string(Tr("as they are")) : r.level.compare(0, 4, "all:") == 0 ? Fmt(Tr("all set to %s for the battle"), r.level.substr(4).c_str()) : Fmt(Tr("capped at level %s"), r.level.substr(4).c_str());
}
float DrawRoomCard(ImDrawList* dl, const Screen& sc, float y0, float y1) {
  namespace tx = xd::rulesets::text;
  kit::Window(dl, sc, 40.f, y0, 600.f, y1, true);
  kit::Text(dl, sc, 62.f, y0 + 10.f, Fmt(Tr("The room: %s"), FormatTitle(L.rules).c_str()), kit::kGold, 0.86f, 520.f, 1);
  std::vector<std::pair<std::string, std::string>> rows;
  rows.push_back({Tr("Rule set"), tx::RuleSetShort(xd::online::RoomRuleSetId(L.rules))});
  rows.push_back({Tr("Pokemon"), tx::PokemonShort(xd::online::RoomMaxGen(L.rules))});
  rows.push_back({Tr("Levels"), LevelsText(L.rules)});
  const bool fmt = L.pc.formatLine != nullptr && !L.rules.format.empty();
  if (fmt) {
    rows.push_back({Tr("Clauses"), L.pc.formatLine(L.rules, "clauses")});
    rows.push_back({Tr("Bans"), L.pc.formatLine(L.rules, "bans")});
    rows.push_back({Tr("Team preview"), L.rules.preview ? Fmt(Tr("%s - timers: %s"), L.pc.formatLine(L.rules, "preview").c_str(), L.pc.formatLine(L.rules, "timers").c_str()) : std::string(Tr("Off"))});
  }
  float y = y0 + 42.f;
  for (const auto& kv : rows) {
    kit::Text(dl, sc, 62.f, y, kv.first, kit::kSoft, 0.7f, 140.f);
    y += 17.f * static_cast<float>(kit::Para(dl, sc, 212.f, y, 360.f, kv.second, kit::kText, 0.7f, 17.f, 2));
  }
  return y;
}

bool DrawJoinRefusal(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  Title(dl, sc, Tr("JOIN A ROOM"));
  const float bottom = DrawRoomCard(dl, sc, 76.f, 352.f);
  float y = bottom + 4.f;
  kit::Text(dl, sc, 62.f, y, Tr("You can't join this room yet:"), kit::kBad, 0.82f, 520.f, 1);
  y += 24.f;
  for (const std::string& r : L.verdict.refuse) y += 16.f * static_cast<float>(kit::Para(dl, sc, 62.f, y, 510.f, std::string("- ") + TrVerdictLine(r), kit::kBad, 0.68f, 16.f, 3));
  kit::Text(dl, sc, 62.f, 330.f, Tr("Looks are never a room rule: each player sees their own."), kit::kDim, 0.62f, 520.f);
  kit::Button(dl, sc, 200.f, 380.f, 240.f, Tr("Back"), true);
  Hint(dl, sc, Tr("A: choose   B: back"));
  (void)in;
  return true;
}

bool StepHostView(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  if (Back(in)) { Send(xd::online::Msg("LEAVE")); Reset(); return true; }
  if (L.peer.accepted) {
    L.step = Step::Team;
    L.cursor = L.listTop = 0;
    return true;
  }
  Title(dl, sc, Tr("YOUR FRIEND HAS JOINED"));
  const float y = DrawRoom(dl, sc, 76.f) + 10.f;
  kit::Window(dl, sc, 40.f, y, 600.f, y + 64.f, true);
  kit::Ring(dl, sc, 80.f, y + 32.f, 16.f);
  kit::Para(dl, sc, 110.f, y + 14.f, 470.f, Tr("Your friend is reading the settings. Waiting for them to accept..."), kit::kText, 0.78f, 20.f, 2);
  Hint(dl, sc, Tr("B: close the room"));
  return true;
}

bool StepJoinView(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  const bool ok = L.verdict.Ok();
  const bool restart = ok && L.verdict.NeedsRestart();
  const bool waiting = L.rules.format == xd::online::kCustomFormat && L.rules.customFormat.empty();
  std::vector<std::string> items;
  if (waiting && ok) items = {"Leave"};
  else if (ok && !restart) items = {"Accept", "Leave"};
  else if (restart) items = {"Restart into the room", "Leave"};
  else items = {"Leave"};
  Move(in, L.cursor, static_cast<int>(items.size()));
  if (Back(in)) { Send(xd::online::Msg("DECLINE")); Reset(); return true; }
  if (in->pressed & PAD_BUTTON_A) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    const std::string& it = items[static_cast<size_t>(L.cursor)];
    if (it == "Accept") {
      if (L.rules.group > 0) { GroupJoined(); return true; }
      L.iAccepted = true;
      Send(xd::online::Msg("ACCEPT"));
      L.step = Step::Team;
      L.cursor = L.listTop = 0;
      return true;
    }
    if (it == "Restart into the room") { L.step = Step::Restart; return true; }
    Send(xd::online::Msg("DECLINE"));
    Reset();
    return true;
  }
  if (!ok) return DrawJoinRefusal(dl, sc, in);
  Title(dl, sc, Tr("THE ROOM'S SETTINGS"));
  float y = DrawRoom(dl, sc, 72.f) + 6.f;
  if (!L.verdict.refuse.empty() || !L.verdict.restart.empty()) {
    int lines = 0;
    for (const std::string& r : L.verdict.refuse) lines += std::min(3, kit::LinesOf(TrVerdictLine(r), 540.f, 0.68f));
    for (const std::string& r : L.verdict.restart) lines += std::min(3, kit::LinesOf(TrVerdictLine(r), 540.f, 0.68f));
    kit::Window(dl, sc, 40.f, y, 600.f, std::min(y + 16.f + 16.f * static_cast<float>(lines), 352.f));
    y += 9.f;
    for (const std::string& r : L.verdict.refuse) y += 16.f * static_cast<float>(kit::Para(dl, sc, 64.f, y, 512.f, TrVerdictLine(r), kit::kBad, 0.68f, 16.f, 3));
    for (const std::string& r : L.verdict.restart) y += 16.f * static_cast<float>(kit::Para(dl, sc, 64.f, y, 512.f, TrVerdictLine(r), kit::kGold, 0.68f, 16.f, 3));
  }
  std::vector<std::string> labels;
  for (const std::string& it : items) labels.push_back(Tr(it));
  Buttons(dl, sc, 444.f - 44.f * static_cast<float>(labels.size()) - 4.f, labels, L.cursor, 280.f);
  Hint(dl, sc, Tr("A: choose   B: back"));
  return true;
}

std::vector<std::string> RestartLeftovers() {
  const xd::online::Capabilities after = xd::online::AfterRoomRestart(L.mine, L.rules);
  return xd::online::NotCuredByRestart(L.host ? after : L.theirs, L.rules, after);
}

bool StepRestart(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  const std::vector<std::string> leftovers = RestartLeftovers();
  const bool cures = leftovers.empty();
  Move(in, L.cursor, cures ? 2 : 1);
  if (Back(in)) { L.step = L.host ? Step::Settings : Step::JoinView; return true; }
  if (in->pressed & PAD_BUTTON_A) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    if (cures && L.cursor == 0) {
      std::string resume;
      if (L.local) {
        resume = std::string("local|") + (L.cover ? "1" : "0") + "|" + xd::online::RulesToText(L.rules);
      } else if (L.host) {
        L.code = L.code.empty() ? (std::getenv("XD_ONLINE_CODE") ? xdnet::normalizeRoomCode(std::getenv("XD_ONLINE_CODE")) : xdnet::newRoomCode()) : L.code;
        resume = "host|" + L.code + "|" + xd::online::RulesToText(L.rules);
      } else {
        resume = "join|" + L.code;
        Send(xd::online::Msg("LEAVE"));
      }
      const xd::online::RoomRestart plan = xd::online::RestartPlan(L.rules);
      if (xd::pt::RestartForRoom(plan.gen4, plan.gen4Rules, plan.ruleSet, plan.gen57)) {
#ifdef _WIN32
        _putenv_s("XD_ONLINE_ROOM_RESUME", resume.c_str());
#else
        setenv("XD_ONLINE_ROOM_RESUME", resume.c_str(), 1);
#endif
#ifdef _WIN32
        _putenv_s("XD_ONLINE_ROOM_RESUME_LAN", ot::sLan ? "1" : "0");
#else
        setenv("XD_ONLINE_ROOM_RESUME_LAN", ot::sLan ? "1" : "0", 1);
#endif
        Note("restarting into the room: " + resume);
        L.conn.reset();
        gClose = true;
        return false;
      }
      L.message = Tr("The game could not be started again. Close it and start it again yourself.");
      L.step = Step::Message;
    } else {
      L.step = L.host ? Step::Settings : Step::JoinView;
    }
    return true;
  }
  if (dl == nullptr) return true;
  Title(dl, sc, Tr("A RESTART IS NEEDED"));
  kit::Window(dl, sc, 40.f, 78.f, 600.f, 336.f, true);
  float y = 94.f;
  const float gs = cures ? 0.8f : 0.66f, gl = cures ? 21.f : 16.f;
  for (const std::string& r : L.verdict.restart) {
    if (!cures && r.compare(0, 40, "The game restarts without the mods the r") == 0) continue;
    y += gl * static_cast<float>(kit::Para(dl, sc, 66.f, y, 508.f, TrVerdictLine(r), kit::kGold, gs, gl, 4)) + (cures ? 6.f : 4.f);
  }
  if (cures) {
    kit::Para(dl, sc, 66.f, y + 8.f, 508.f, Tr("The game starts again with the room's data and comes back to this room by itself (you wait through the opening again). Your saves stay as they are."),
              kit::kText, 0.72f, 18.f, 4);
  } else {
    y += 6.f + 17.f * static_cast<float>(kit::Para(dl, sc, 66.f, y + 6.f, 508.f, Tr("A restart alone can't fix this:"), kit::kBad, 0.7f, 17.f, 1));
    for (const std::string& r : leftovers) {
      const int room = static_cast<int>((326.f - (y + 2.f)) / 16.f);
      if (room < 1) break;
      y += 16.f * static_cast<float>(kit::Para(dl, sc, 66.f, y + 2.f, 508.f, std::string("- ") + TrVerdictLine(r), kit::kBad, 0.66f, 16.f, std::min(4, room))) + 3.f;
    }
  }
  const char* items[2] = {"Restart into the room", "Back"};
  std::vector<std::string> labels;
  for (int i = 0; i < (cures ? 2 : 1); i++) labels.push_back(Tr(items[cures ? i : 1]));
  Buttons(dl, sc, 350.f, labels, L.cursor, 280.f);
  Hint(dl, sc, Tr("A: choose   B: back"));
  return true;
}

bool StepMessage(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  if ((in->pressed & (PAD_BUTTON_A | PAD_BUTTON_B))) { PlayMenuSound(kTitleMenu, kSoundBack); Reset(); return true; }
  Title(dl, sc, Tr("BATTLE A FRIEND"));
  kit::Window(dl, sc, 60.f, 100.f, 580.f, 300.f, true);
  kit::Para(dl, sc, 86.f, 122.f, 468.f, L.message, kit::kText, 0.85f, 26.f, 6);
  Hint(dl, sc, Tr("A or B: back"));
  return true;
}

bool EnsureRules() {
  if (L.rulesData) return true;
  std::string err;
  auto rules = std::make_unique<xd::legality::DiscRules>();
  char derr[256] = {};
  if (!PortDisc_Open(PortXD_DiscPath(), derr, sizeof(derr))) { L.message = Fmt(Tr("The disc could not be read: %s"), derr); return false; }
  const bool ok = xd::legality::LoadRulesFromRunningGame(*rules, err);
  PortDisc_Close();
  if (!ok) { L.message = Fmt(Tr("The game's Pokemon tables could not be read: %s"), err.c_str()); return false; }
  for (const xd::forms::Form& f : xd::forms::All()) {
    if (f.row >= rules->rules.species.size() || f.base >= 65536) continue;
    rules->rules.species[f.row].formOf = static_cast<uint16_t>(f.base);
    rules->rules.species[f.row].formKind = static_cast<uint8_t>(f.kind);
  }
  L.rulesData = std::move(rules);
  return true;
}

std::string RowName(uint16_t id) {
  std::string n = L.rulesData && L.rulesData->names ? L.rulesData->names->Species(id) : std::string();
  if (n.empty()) {
    n = xd::starter::SpeciesName(id);
    if (!n.empty() && n[0] == '#') n.clear();
    for (char& c : n) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  }
  if (!n.empty() && L.rulesData && id < L.rulesData->rules.species.size() && L.rulesData->rules.species[id].formKind == 1) n += " (ALOLA)";
  return n;
}
std::string SpeciesName(uint16_t id) {
  const std::string n = RowName(id);
  return n.empty() ? "#" + std::to_string(id) : n;
}

void OpenSlot(int i);
void BeginTeam() {
  L.picked.clear();
  L.chosenSpecies.clear();
  L.cursor = L.listTop = 0;
  const std::string& t = L.rules.team;
  if (t == "preset" || t == "draft" || t == "offer") {
    L.step = Step::Team;
    return;
  }
  if (!EnsureRules()) { L.step = Step::Message; return; }
  if (t == "save") {
    namespace sl = engine::memcard::slots;
    std::vector<std::pair<std::string, std::filesystem::path>> roots;
    if (const char* dir = std::getenv("XD_ONLINE_LOBBY_SAVE_DIR")) {
      roots.push_back({"Save", std::filesystem::path(dir)});
    } else if (xd::SaveSlotsInUse()) {
      for (const sl::Slot& slot : sl::Load(xd::UserFolder()).slots) roots.push_back({slot.name, sl::RootOf(xd::UserFolder(), slot.id)});
    } else {
      roots.push_back({"Save", xd::CardRoot()});
    }
    L.slots.clear();
    xd::trade::Config cfg;
    cfg.rules = &L.rulesData->rules;
    cfg.names = L.rulesData->names.get();
    int usable = 0, only = 0;
    for (size_t i = 0; i < roots.size(); i++) {
      Slot si;
      si.name = roots[i].first;
      si.root = roots[i].second;
      xd::trade::CardSave cs;
      std::string e2;
      xd::trade::Trader tr(cfg);
      if (!xd::trade::LoadCardSave(si.root, cs, e2)) si.why = Tr("No Pokemon XD save in it yet.");
      else if (!tr.Load(cs.data, e2)) si.why = Fmt(Tr("Can't be read: %s"), e2.c_str());
      else si.ok = true, si.trainer = tr.trainerName();
      Note("save " + si.name + " (" + si.root.string() + "): " + (si.ok ? "ok, trainer " + si.trainer : si.why));
      if (si.ok) usable++, only = static_cast<int>(i);
      L.slots.push_back(si);
    }
    if (usable == 0) { L.message = Tr("There is no save to bring a team from. Play and save once first, or ask your friend for another team source."); L.step = Step::Message; return; }
    L.slotCursor = only;
    if (usable == 1) OpenSlot(only);
    else L.step = Step::SavePick;
    return;
  }
  L.species.clear();
  const xd::legality::Rules& r = L.rulesData->rules;
  const size_t limit = r.species.size();
  const bool with57 = xd::online::RoomGen57Pokemon(L.rules);
  for (size_t i = 1; i < limit; i++) {
    if (!r.species[i].exists || RowName(static_cast<uint16_t>(i)).empty()) continue;
    const xd::legality::SpeciesRules& sp = r.species[i];
    if (sp.formOf != 0 && sp.formOf != i && (sp.formKind != 1 || !with57)) continue;
    if (!with57 && xd::online::IsGen57Row(r, static_cast<uint16_t>(i))) continue;
    if (!xd::online::PoolAllows(L.rules, xd::online::SpeciesGenOfRow(r, static_cast<uint16_t>(i)))) continue;
    if (const engine::rulesets::Format* f = xd::online::RoomFormat(L.rules)) {
      const int nat = sp.national != 0 ? sp.national : static_cast<int>(i);
      if (f->bannedSpecies.count(nat) || (f->bannedCategories.count("legendary") && xd::rulesets::IsLegendary(nat)) ||
          (f->bannedCategories.count("mythical") && xd::rulesets::IsMythical(nat)))
        continue;
    }
    L.species.push_back(static_cast<uint16_t>(i));
  }
  L.step = Step::Choose;
}

void OpenSlot(int i) {
  xd::trade::Config c2;
  c2.rules = &L.rulesData->rules;
  c2.names = L.rulesData->names.get();
  std::string e3;
  if (!xd::trade::LoadCardSave(L.slots[static_cast<size_t>(i)].root, L.card, e3)) { L.message = e3; L.step = Step::Message; return; }
  L.trader = std::make_unique<xd::trade::Trader>(c2);
  if (!L.trader->Load(L.card.data, e3)) { L.message = Fmt(Tr("This save can't be read: %s"), e3.c_str()); L.step = Step::Message; return; }
  L.entries = L.trader->List();
  L.entryWhy.assign(L.entries.size(), "");
  const std::vector<std::string> editorOrders = xd::online::EditorOrdersOfCardRoot(L.slots[static_cast<size_t>(i)].root, L.card.data);
  const std::vector<uint8_t> shadowSection = xd::online::ShadowSectionBesideSave(L.card.file, L.card.data);
  for (size_t k = 0; k < L.entries.size(); k++) {
    const std::vector<std::string> why = xd::online::CheckTeam({L.entries[k].pokemon}, L.rulesData->rules, L.rules, xd::online::EditedShadowMask({L.entries[k].pokemon}, editorOrders),
                                                               xd::online::PurifiedExtraMask({L.entries[k].pokemon}, shadowSection));
    L.entryWhy[k] = why.empty() ? "" : why.front();
  }
  L.step = Step::Choose;
  L.cursor = L.listTop = 0;
  if (gPcBoxOffer != nullptr && gPcBoxOffer(i)) return;
}

bool StepSavePick(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  const int n = static_cast<int>(L.slots.size());
  Move(in, L.slotCursor, n);
  if (Back(in)) { L.step = Step::Team; L.cursor = 0; return true; }
  if (in->pressed & PAD_BUTTON_A) {
    if (L.slots[static_cast<size_t>(L.slotCursor)].ok) { PlayMenuSound(kTitleMenu, kSoundChoose); OpenSlot(L.slotCursor); return true; }
    PlayMenuSound(kTitleMenu, kSoundBack);
  }
  Title(dl, sc, Tr("WHICH SAVE IS YOUR TEAM FROM?"));
  kit::Window(dl, sc, 60.f, 80.f, 580.f, 400.f);
  for (int i = 0; i < n && i < 8; i++) {
    const Slot& s = L.slots[static_cast<size_t>(i)];
    const float y = 92.f + 36.f * static_cast<float>(i);
    const bool sel = i == L.slotCursor;
    if (sel) kit::RowSel(dl, sc, 68.f, 572.f, y, 32.f);
    kit::Text(dl, sc, 96.f, y + 6.f, s.name, !s.ok ? kit::kDim : sel ? kit::kText : kit::kSoft, 0.85f, 180.f, 1);
    kit::Text(dl, sc, 290.f, y + 7.f, s.ok ? s.trainer : s.why, s.ok ? kit::kGold : kit::kDim, 0.8f, 270.f);
  }
  Hint(dl, sc, Tr("A: choose   B: back"));
  return true;
}

std::string Plain(const std::string& t) {
  for (char c : t) if (static_cast<unsigned char>(c) < 32 || static_cast<unsigned char>(c) > 126) return "";
  return t;
}
int MaxTeam() { return 6; }

bool CheckPickedTeam();
bool CheckPickedTeamEarly() { return CheckPickedTeam(); }
std::string ProblemText(const engine::rulesets::MemberProblem& p);
std::string FreePickWhy(uint16_t id) {
  const engine::rulesets::Format* f = xd::online::RoomFormat(L.rules);
  if (f == nullptr || !L.rulesData || (f->bannedMoves.empty() && f->bannedAbilities.empty() && f->clauses.empty())) return std::string();
  std::vector<xd::save::Pokemon> team;
  std::string why;
  if (!xd::online::BuildTeamFromSpecies(L.rules, {id}, team, why)) return std::string();
  const std::vector<engine::rulesets::MemberProblem> problems = xd::online::CheckTeamMembers(team, L.rulesData->rules, L.rules);
  for (const auto& pr : problems) {
    if (pr.member == 0) return SpeciesName(id) + ": " + ProblemText(pr);
  }
  return std::string();
}
bool StepChoose(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  const bool fromSave = L.rules.team == "save";
  const int n = fromSave ? static_cast<int>(L.entries.size()) : static_cast<int>(L.species.size());
  const int total = n + 1;
  Move(in, L.cursor, total);
  if (in->repeat & PAD_BUTTON_LEFT) L.cursor = std::max(0, L.cursor - 8), PlayMenuSound(kTitleMenu, kSoundMove);
  if (in->repeat & PAD_BUTTON_RIGHT) L.cursor = std::min(total - 1, L.cursor + 8), PlayMenuSound(kTitleMenu, kSoundMove);
  if (Back(in)) {
    L.picked.clear();
    L.chosenSpecies.clear();
    gPcBoxSkip = true;
    if (fromSave && L.slots.size() > 1) L.step = Step::SavePick;
    else L.step = Step::Team, L.cursor = 0;
    return true;
  }
  const int count = fromSave ? static_cast<int>(L.picked.size()) : static_cast<int>(L.chosenSpecies.size());
  if (in->pressed & PAD_BUTTON_A) {
    if (L.cursor == n) {
      if (count >= 1 && fromSave && !CheckPickedTeamEarly()) {
        PlayMenuSound(kTitleMenu, kSoundBack);
        L.step = Step::TeamCheck;
        return true;
      }
      if (count >= 1) {
        PlayMenuSound(kTitleMenu, kSoundChoose);
        Send(xd::online::Msg("TEAM", std::to_string(count)));
        L.step = Step::Ready;
        L.cursor = 0;
        return true;
      }
      PlayMenuSound(kTitleMenu, kSoundBack);
    } else if (fromSave) {
      auto it = std::find(L.picked.begin(), L.picked.end(), L.cursor);
      if (it != L.picked.end()) { L.picked.erase(it); PlayMenuSound(kTitleMenu, kSoundBack); }
      else if (!L.entryWhy[static_cast<size_t>(L.cursor)].empty() || static_cast<int>(L.picked.size()) >= MaxTeam()) PlayMenuSound(kTitleMenu, kSoundBack);
      else { L.picked.push_back(L.cursor); PlayMenuSound(kTitleMenu, kSoundChoose); }
    } else {
      const uint16_t id = L.species[static_cast<size_t>(L.cursor)];
      auto it = std::find(L.chosenSpecies.begin(), L.chosenSpecies.end(), id);
      if (it != L.chosenSpecies.end()) { L.chosenSpecies.erase(it); PlayMenuSound(kTitleMenu, kSoundBack); }
      else if (static_cast<int>(L.chosenSpecies.size()) >= MaxTeam()) PlayMenuSound(kTitleMenu, kSoundBack);
      else if (const std::string why = FreePickWhy(id); !why.empty()) { L.pickWhy = why; PlayMenuSound(kTitleMenu, kSoundBack); Note("free pick refused: " + why); }
      else { L.chosenSpecies.push_back(id); L.pickWhy.clear(); PlayMenuSound(kTitleMenu, kSoundChoose); }
    }
  }
  if (L.cursor < L.listTop) L.listTop = L.cursor;
  if (L.cursor >= L.listTop + 10) L.listTop = L.cursor - 9;
  if (dl == nullptr) return true;
  Title(dl, sc, fromSave ? Tr("CHOOSE YOUR TEAM FROM YOUR SAVE") : Tr("PICK YOUR TEAM"));
  kit::Window(dl, sc, 40.f, 72.f, 430.f, 436.f);
  for (int r = 0; r < 10; r++) {
    const int i = L.listTop + r;
    if (i > n) break;
    const float y = 82.f + 35.f * static_cast<float>(r);
    const bool sel = i == L.cursor;
    if (i == n) { kit::Button(dl, sc, 95.f, y, 280.f, count >= 1 ? Tr("Done") : Tr("Done (pick at least one)"), sel, count >= 1); continue; }
    if (sel) kit::RowSel(dl, sc, 46.f, 424.f, y, 31.f);
    if (fromSave) {
      const xd::trade::Entry& e = L.entries[static_cast<size_t>(i)];
      const bool on = std::find(L.picked.begin(), L.picked.end(), i) != L.picked.end();
      const bool bad = !L.entryWhy[static_cast<size_t>(i)].empty();
      std::string where = e.box < 0 ? std::string(Tr("Party")) : Fmt(Tr("Box %d"), e.box + 1);
      const int order = on ? static_cast<int>(std::find(L.picked.begin(), L.picked.end(), i) - L.picked.begin()) + 1 : 0;
      if (on) kit::Chip(dl, sc, 384.f, y + 6.f, std::to_string(order), true);
      kit::Text(dl, sc, 76.f, y + 6.f, e.card.name + (e.card.name != e.card.species && !Plain(e.card.species).empty() ? " (" + e.card.species + ")" : ""), bad ? kit::kDim : on ? kit::kGood : sel ? kit::kText : kit::kSoft, 0.75f, 178.f, 1);
      kit::Text(dl, sc, 262.f, y + 7.f, Fmt(Tr("Lv %d"), static_cast<int>(e.card.level)), bad ? kit::kDim : kit::kGold, 0.72f, 58.f);
      kit::Text(dl, sc, 324.f, y + 8.f, where, kit::kSoft, 0.66f, 70.f);
    } else {
      const uint16_t id = L.species[static_cast<size_t>(i)];
      const auto at = std::find(L.chosenSpecies.begin(), L.chosenSpecies.end(), id);
      const bool on = at != L.chosenSpecies.end();
      if (on) kit::Chip(dl, sc, 384.f, y + 6.f, std::to_string(at - L.chosenSpecies.begin() + 1), true);
      kit::Text(dl, sc, 76.f, y + 6.f, SpeciesName(id), on ? kit::kGood : sel ? kit::kText : kit::kSoft, 0.78f, 310.f, 1);
    }
  }
  if (L.listTop > 0) kit::Arrow(dl, sc, 240.f, 78.f, true);
  if (L.listTop + 10 <= n) kit::Arrow(dl, sc, 240.f, 432.f, false);
  kit::TitledWindow(dl, sc, 438.f, 72.f, 604.f, 250.f, Fmt(Tr("Your team (%d/%d)"), count, MaxTeam()));
  for (int k = 0; k < count; k++) {
    std::string nm = fromSave ? L.entries[static_cast<size_t>(L.picked[static_cast<size_t>(k)])].card.name : SpeciesName(L.chosenSpecies[static_cast<size_t>(k)]);
    kit::Text(dl, sc, 462.f, 112.f + 21.f * static_cast<float>(k), std::to_string(k + 1) + "  " + nm, kit::kText, 0.7f, 118.f);
  }
  kit::Window(dl, sc, 438.f, 258.f, 604.f, 436.f);
  if (L.cursor < n && fromSave) {
    const xd::trade::Entry& e = L.entries[static_cast<size_t>(L.cursor)];
    const std::string& why = L.entryWhy[static_cast<size_t>(L.cursor)];
    if (!why.empty()) kit::Para(dl, sc, 461.f, 270.f, 120.f, why, kit::kBad, 0.62f, 16.f, 9);
    else {
      kit::Text(dl, sc, 460.f, 270.f, Fmt(Tr("Nature: %s"), Plain(e.card.nature).c_str()), kit::kGold, 0.6f, 120.f);
      for (int m = 0; m < 4; m++) kit::Text(dl, sc, 460.f, 290.f + 18.f * static_cast<float>(m), Plain(e.card.moves[m]).empty() ? "-" : e.card.moves[m], kit::kText, 0.62f, 120.f);
      kit::Text(dl, sc, 460.f, 366.f, Fmt(Tr("Item: %s"), (Plain(e.card.item).empty() ? std::string(Tr("none")) : e.card.item).c_str()), kit::kSoft, 0.6f, 120.f);
      if (L.rules.level != "asis") kit::Para(dl, sc, 461.f, 388.f, 120.f, Fmt(Tr("The room sets the level (%s)."), L.rules.level.c_str()), kit::kSoft, 0.58f, 15.f, 3);
    }
  } else if (L.cursor < n) {
    kit::Para(dl, sc, 461.f, 270.f, 120.f, Tr("The room sets its level and moves; the game gives it the moves a wild one of that level knows."), kit::kSoft, 0.6f, 16.f, 9);
  }
  if (!L.pickWhy.empty()) kit::Para(dl, sc, 448.f, 380.f, 150.f, L.pickWhy, kit::kBad, 0.55f, 13.f, 4);
  Hint(dl, sc, Tr("A: pick / un-pick   Left / right: page   B: back"));
  return true;
}

bool StepTeam(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  if (L.rules.team == "save" || L.rules.team == "free12" || L.rules.team == "free14") {
    BeginTeam();
    return true;
  }
  if (Back(in)) { Send(xd::online::Msg("LEAVE")); Reset(); return true; }
  if (in->pressed & PAD_BUTTON_A) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    Send(xd::online::Msg("TEAM", "0"));
    L.step = Step::Ready;
    L.cursor = 0;
    return true;
  }
  Title(dl, sc, Tr("TEAMS"));
  kit::Window(dl, sc, 60.f, 96.f, 580.f, 300.f, true);
  std::string what = L.rules.team == "preset" ? Tr("The game gives you both a preset team.") :
                     L.rules.team == "draft" ? Tr("You and your friend take turns picking Pokemon from a shared pool. The draft starts when the battle starts.") :
                                               Tr("You are offered random Pokemon to pick from. The offers come when the battle starts.");
  kit::Para(dl, sc, 86.f, 120.f, 468.f, what, kit::kText, 0.85f, 26.f, 6);
  Hint(dl, sc, Tr("A: continue   B: leave the room"));
  return true;
}

bool PreviewWanted() {
  const std::string& t = L.rules.team;
  return L.rules.preview && (t == "save" || t == "free12" || t == "free14" || t == "preset");
}
std::vector<int> MyPreviewTeam() {
  std::vector<int> ids;
  const std::string& t = L.rules.team;
  if (t == "save") { for (int i : L.picked) ids.push_back(L.entries[static_cast<size_t>(i)].pokemon.species); }
  else if (t == "preset") { for (int id : (L.host ? std::vector<int>{3, 6, 9} : std::vector<int>{135, 134, 136})) ids.push_back(id); }
  else { for (uint16_t id : L.chosenSpecies) ids.push_back(id); }
  return ids;
}
std::string PreviewName(int id) {
  std::string n = xd::starter::SpeciesName(static_cast<uint32_t>(id));
  if (n.empty()) return "#" + std::to_string(id);
  for (char& c : n) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return n;
}
int PreviewWant(int teamSize) { return std::max(1, std::min(L.rules.pick > 0 ? L.rules.pick : 6, teamSize)); }
void PreviewLock(const std::vector<int>& order) {
  L.pvOrder = order;
  L.pvLocked = true;
  unsigned char nonce[xd::online::kNonceBytes];
  xdnet::randomBytes(nonce, sizeof nonce);
  L.pvNonceHex = xd::online::ToHex(nonce, sizeof nonce);
  L.pvRecord = xd::online::JoinInts(order);
  Send(xd::online::Msg("PVC", xd::online::Commit(L.pvNonceHex, L.pvRecord)));
  Note("team preview: my pick " + L.pvRecord + " is locked in (committed)");
}
void PreviewApply(const std::vector<int>& friendOrder) {
  const std::string& t = L.rules.team;
  if (t == "save") { std::vector<int> np; for (int pos : L.pvOrder) np.push_back(L.picked[static_cast<size_t>(pos)]); L.picked = np; }
  else if (t == "preset") { L.pvPresetOrder.clear(); for (int pos : L.pvOrder) L.pvPresetOrder.push_back(static_cast<uint16_t>(L.pvMine[static_cast<size_t>(pos)])); }
  else { std::vector<uint16_t> ns; for (int pos : L.pvOrder) ns.push_back(L.chosenSpecies[static_cast<size_t>(pos)]); L.chosenSpecies = ns; }
  L.pvFriendPicked.clear();
  for (int pos : friendOrder) L.pvFriendPicked.push_back(static_cast<uint16_t>(L.peer.pvIds[static_cast<size_t>(pos)]));
  L.peer.teamCount = static_cast<int>(friendOrder.size());
  L.pvDone = true;
  Note("team preview: done, mine " + xd::online::JoinInts(L.pvOrder) + " of " + std::to_string(L.pvMine.size()) + ", the friend's " + xd::online::JoinInts(friendOrder) + " of " + std::to_string(L.peer.pvIds.size()));
}

bool StepPreview(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  if (!EnsureRules()) { L.step = Step::Message; return true; }
  if (!L.pvStarted) {
    L.pvStarted = true;
    L.pvMine = MyPreviewTeam();
    L.pvChosen.clear();
    L.cursor = 0;
    const char* testMs = std::getenv("XD_ONLINE_TEST_PREVIEW_MS");
    L.pvDeadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(testMs ? std::atoi(testMs) : (L.rules.previewSeconds > 0 ? L.rules.previewSeconds * 1000 : 0));
    Send(xd::online::Msg("PV", xd::online::JoinInts(L.pvMine)));
    L.pvSent = true;
  }
  const int mineN = static_cast<int>(L.pvMine.size());
  const int want = PreviewWant(mineN);
  const bool haveFriend = L.peer.pvTeam && !L.peer.pvIds.empty();
  const int friendN = static_cast<int>(L.peer.pvIds.size());
  const int friendWant = PreviewWant(friendN);
  const bool timed = L.rules.previewSeconds > 0 || std::getenv("XD_ONLINE_TEST_PREVIEW_MS") != nullptr;
  const long leftMs = timed ? static_cast<long>(std::chrono::duration_cast<std::chrono::milliseconds>(L.pvDeadline - std::chrono::steady_clock::now()).count()) : (1L << 30);
  if (Back(in)) { Send(xd::online::Msg("LEAVE")); Reset(); return true; }
  if (haveFriend && !L.pvLocked) {
    if (const char* t = std::getenv("XD_ONLINE_TEST_PREVIEW")) {
      if (std::strcmp(t, "timeout") != 0) {
        std::vector<int> order = xd::online::SplitInts(t);
        if (!xd::online::PickValid(order, mineN, want)) order = xd::online::TimeoutPick(order, mineN, want);
        PreviewLock(order);
      }
    }
  }
  if (haveFriend && !L.pvLocked) {
    if (timed && leftMs <= 0) { Note("team preview: time is up, the timeout rule picks"); PreviewLock(xd::online::TimeoutPick(L.pvChosen, mineN, want)); }
    else {
      Move(in, L.cursor, mineN + 1);
      if (in->pressed & PAD_BUTTON_A) {
        if (L.cursor == mineN) {
          if (static_cast<int>(L.pvChosen.size()) == want) { PlayMenuSound(kTitleMenu, kSoundChoose); PreviewLock(L.pvChosen); }
          else PlayMenuSound(kTitleMenu, kSoundBack);
        } else {
          auto it = std::find(L.pvChosen.begin(), L.pvChosen.end(), L.cursor);
          if (it != L.pvChosen.end()) { L.pvChosen.erase(it); PlayMenuSound(kTitleMenu, kSoundBack); }
          else if (static_cast<int>(L.pvChosen.size()) >= want) PlayMenuSound(kTitleMenu, kSoundBack);
          else { L.pvChosen.push_back(L.cursor); PlayMenuSound(kTitleMenu, kSoundChoose); }
        }
      }
    }
  }
  if (L.pvLocked && L.peer.pvCommit && !L.pvRevealSent) { Send(xd::online::Msg("PVR", L.pvNonceHex + " " + L.pvRecord)); L.pvRevealSent = true; }
  if (L.pvRevealSent && L.peer.pvReveal) {
    const std::vector<int> theirs = xd::online::SplitInts(L.peer.pvList);
    if (!xd::online::Verify(L.peer.pvCommitHex, L.peer.pvNonce, L.peer.pvList) || !xd::online::PickValid(theirs, friendN, friendWant)) {
      L.message = Tr("Your friend's team preview pick does not match what they locked in. The battle was not started.");
      Send(xd::online::Msg("LEAVE"));
      L.step = Step::Message;
      return true;
    }
    PreviewApply(theirs);
    L.step = Step::Ready;
    return true;
  }
  if (dl == nullptr) return true;
  Title(dl, sc, Tr("TEAM PREVIEW"));
  kit::TitledWindow(dl, sc, 40.f, 72.f, 330.f, 380.f, Tr("Your team"));
  for (int k = 0; k < mineN; k++) {
    const float y = 108.f + 36.f * static_cast<float>(k);
    const bool sel = !L.pvLocked && L.cursor == k;
    if (sel) kit::RowSel(dl, sc, 46.f, 324.f, y, 31.f);
    const auto at = std::find(L.pvChosen.begin(), L.pvChosen.end(), k);
    const bool on = L.pvLocked ? std::find(L.pvOrder.begin(), L.pvOrder.end(), k) != L.pvOrder.end() : at != L.pvChosen.end();
    if (on) {
      const int order = L.pvLocked ? static_cast<int>(std::find(L.pvOrder.begin(), L.pvOrder.end(), k) - L.pvOrder.begin()) + 1 : static_cast<int>(at - L.pvChosen.begin()) + 1;
      kit::Chip(dl, sc, 282.f, y + 6.f, std::to_string(order), true);
    }
    kit::Text(dl, sc, 62.f, y + 6.f, PreviewName(L.pvMine[static_cast<size_t>(k)]), on ? kit::kGood : sel ? kit::kText : kit::kSoft, 0.78f, 210.f, 1);
  }
  kit::TitledWindow(dl, sc, 340.f, 72.f, 610.f, 380.f, Tr("Your friend's team"));
  if (!haveFriend) kit::Text(dl, sc, 356.f, 120.f, Tr("Waiting for your friend..."), kit::kSoft, 0.72f, 240.f);
  for (int k = 0; k < friendN; k++) kit::Text(dl, sc, 356.f, 108.f + 36.f * static_cast<float>(k) + 6.f, PreviewName(L.peer.pvIds[static_cast<size_t>(k)]), kit::kText, 0.78f, 240.f, 1);
  const std::string timeText = timed && leftMs < (1L << 29) ? Fmt(Tr("Time left: %d s"), static_cast<int>(std::max(0L, (leftMs + 999) / 1000))) : std::string();
  kit::Text(dl, sc, 46.f, 386.f, Fmt(Tr("Pick %d of your %d, the one you lead with first."), want, mineN) + (timeText.empty() ? "" : "   " + timeText), kit::kGold, 0.7f, 560.f);
  if (L.pvLocked) kit::Text(dl, sc, 46.f, 408.f, L.peer.pvCommit ? Tr("Revealing the picks...") : Tr("Locked in. Waiting for your friend..."), kit::kGood, 0.72f, 560.f);
  else if (haveFriend) kit::Button(dl, sc, 214.f, 404.f, 212.f, static_cast<int>(L.pvChosen.size()) == want ? Tr("Lock in") : Fmt(Tr("Pick %d more"), want - static_cast<int>(L.pvChosen.size())), L.cursor == mineN, static_cast<int>(L.pvChosen.size()) == want);
  Hint(dl, sc, Tr("A: pick / un-pick   B: leave the room"));
  return true;
}

std::string FormatSummary(const engine::rulesets::Format& f) {
  namespace tx = xd::rulesets::text;
  std::string s = f.ruleSet == "xd" ? std::string(Tr("XD rules")) : f.ruleSet == "gen4" ? std::string(Tr("Gen 4 rules")) : f.ruleSet.empty() ? std::string(Tr("your own rules")) : std::string(tx::RuleSetShort(f.ruleSet));
  int top = 3;
  for (int g : f.gens) top = std::max(top, g);
  s += std::string(" - ") + tx::PokemonShort(top);
  s += std::string(" - ") + (f.style == "double" ? Tr("double") : Tr("single"));
  s += " - " + (f.level.kind == engine::rulesets::LevelRule::Kind::SetAll ? Fmt(Tr("level %d"), f.level.a) : std::string(Tr("levels as they are")));
  if (!f.clauses.empty()) s += " - " + Fmt(Tr("%d clauses"), static_cast<int>(f.clauses.size()));
  if (f.teamPreview) s += " - " + Fmt(Tr("pick %d of %d"), f.pick > 0 ? f.pick : f.teamMax, f.teamMax);
  return s;
}

bool StepFormatList(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  namespace tx = xd::rulesets::text;
  const int n = static_cast<int>(L.pc.formats.size()) + 1;
  Move(in, L.fmtCursor, n);
  if (Back(in)) { L.step = Step::Settings; return true; }
  if (in->pressed & PAD_BUTTON_A) {
    const std::string id = L.fmtCursor < n - 1 ? L.pc.formats[static_cast<size_t>(L.fmtCursor)].id : std::string();
    if (xd::online::SelectFormat(L.rules, id, L.pc)) { PlayMenuSound(kTitleMenu, kSoundChoose); L.step = Step::Settings; return true; }
    PlayMenuSound(kTitleMenu, kSoundBack);
  }
  Title(dl, sc, Tr("MAKE A ROOM"));
  kit::Window(dl, sc, 30.f, 70.f, 610.f, 372.f, true);
  kit::Text(dl, sc, 52.f, 84.f, Tr("Choose a format"), kit::kGold, 0.9f, 400.f, 1);
  for (int i = 0; i < n; i++) {
    const float y = 114.f + 29.f * static_cast<float>(i) + (i == n - 1 ? 8.f : 0.f);
    const bool sel = i == L.fmtCursor;
    const bool custom = i == n - 1;
    const bool enabled = custom || L.pc.formats[static_cast<size_t>(i)].enabled;
    if (sel) kit::RowSel(dl, sc, 38.f, 602.f, y, 27.f);
    const std::string name = custom ? std::string(Tr("Custom...")) : L.pc.formats[static_cast<size_t>(i)].name;
    kit::Text(dl, sc, 56.f, y + 4.f, name, enabled ? (sel ? kit::kText : kit::kSoft) : kit::kDim, 0.78f, 190.f, 1);
    std::string right = custom ? std::string(Tr("set every row yourself")) : enabled ? FormatSummary(*xd::rulesets::FindFormat(L.pc.formats[static_cast<size_t>(i)].id)) : std::string(Tr("needs the Gen 4 pack"));
    kit::Text(dl, sc, 232.f, y + 6.f, right, enabled ? kit::kSoft : kit::kDim, 0.5f, 362.f);
  }
  kit::Window(dl, sc, 30.f, 384.f, 610.f, 432.f);
  const std::string info = L.fmtCursor < n - 1 ? std::string(tx::FormatInfo(L.pc.formats[static_cast<size_t>(L.fmtCursor)].id)) : std::string(Tr("Custom: the rows of the room are yours, no format."));
  kit::Para(dl, sc, 46.f, 391.f, 548.f, info, kit::kText, 0.6f, 15.f, 3);
  Hint(dl, sc, Tr("Up / down: choose   A: pick   B: back"));
  return true;
}

std::string ProblemText(const engine::rulesets::MemberProblem& p) {
  namespace tx = xd::rulesets::text;
  const auto name = [&](const char* fallback) { const std::string a = Plain(p.arg); return a.empty() ? std::string(fallback) : a; };
  if (p.kind == "item") return Tr("no two Pokemon hold the same item");
  if (p.kind == "species") return Tr("no two Pokemon of one species");
  if (p.kind == "category") return Fmt(Tr("%s: not allowed here"), tx::CategoryName(p.arg));
  if (p.kind == "evasion") return Fmt(Tr("knows %s (evasion clause)"), name(Tr("a move")).c_str());
  if (p.kind == "ohko") return Fmt(Tr("knows %s (OHKO clause)"), name(Tr("a move")).c_str());
  if (p.kind == "banned_species") return Tr("banned in this format");
  if (p.kind == "gen") return Fmt(Tr("generation %s Pokemon are not allowed here"), p.arg.c_str());
  if (p.kind == "banned_item") return Fmt(Tr("holds %s, which is banned"), name(Tr("this item")).c_str());
  if (p.kind == "banned_move") return Fmt(Tr("knows %s, which is banned"), name(Tr("a move")).c_str());
  if (p.kind == "banned_ability") return Fmt(Tr("has the ability %s, which is banned"), name(Tr("an ability")).c_str());
  if (p.kind == "level") return Fmt(Tr("level %s is above the room's limit"), p.arg.c_str());
  return Tr("not allowed here");
}
bool CheckPickedTeam() {
  L.tcProblems.clear();
  if (L.rules.format.empty() || L.rules.team != "save" || !L.rulesData) return true;
  std::vector<xd::save::Pokemon> team;
  for (int i : L.picked) team.push_back(L.entries[static_cast<size_t>(i)].pokemon);
  if (std::getenv("XD_ONLINE_TEST_TEAM_FIXTURE") && team.size() >= 3) {
    team[0].heldItem = team[1].heldItem = 17;
    team[2].moves[0].id = 107;
  }
  L.tcProblems = xd::online::CheckTeamMembers(team, L.rulesData->rules, L.rules);
  return L.tcProblems.empty();
}

bool StepTeamCheck(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  if (Back(in)) { Send(xd::online::Msg("LEAVE")); Reset(); return true; }
  if (in->pressed & PAD_BUTTON_A) { PlayMenuSound(kTitleMenu, kSoundChoose); L.picked.clear(); BeginTeam(); return true; }
  if (dl == nullptr) return true;
  kit::Header(dl, sc, Tr("YOUR TEAM"), FormatTitle(L.rules));
  const int count = static_cast<int>(L.picked.size());
  kit::TitledWindow(dl, sc, 30.f, 66.f, 610.f, 66.f + 54.f + 56.f * static_cast<float>(std::min(count, 6)) - 8.f, Tr("Checked against the room's rules"));
  std::set<int> bad;
  for (const auto& p : L.tcProblems) if (p.member >= 0) bad.insert(p.member);
  for (int k = 0; k < count && k < 6; k++) {
    const xd::trade::Entry& e = L.entries[static_cast<size_t>(L.picked[static_cast<size_t>(k)])];
    const float y = 106.f + 56.f * static_cast<float>(k);
    const bool isBad = bad.count(k) > 0;
    if (isBad) kit::RowSel(dl, sc, 38.f, 602.f, y, 50.f, false);
    kit::Text(dl, sc, 60.f, y + 14.f, e.card.name, kit::kText, 0.78f, 190.f, 1);
    kit::Text(dl, sc, 262.f, y + 17.f, Plain(e.card.item).empty() ? std::string("-") : e.card.item, kit::kSoft, 0.62f, 110.f);
    if (!isBad) { kit::Text(dl, sc, 392.f, y + 14.f, Tr("OK"), kit::kGood, 0.78f, 40.f, 1); continue; }
    for (const auto& p : L.tcProblems) {
      if (p.member != k) continue;
      kit::Para(dl, sc, 392.f, y + 6.f, 200.f, ProblemText(p), kit::kBad, 0.6f, 15.f, 3);
      break;
    }
  }
  const float by = 66.f + 54.f + 56.f * static_cast<float>(std::min(count, 6)) + 4.f;
  kit::Window(dl, sc, 30.f, by, 610.f, by + 74.f, true);
  int broken = static_cast<int>(bad.size());
  kit::Text(dl, sc, 46.f, by + 8.f, broken > 0 ? Fmt(Tr("This team can't enter: %d Pokemon break the room's rules."), broken) : Tr("This team can't enter: it does not fit the room's rules."), kit::kBad, 0.78f, 560.f, 1);
  kit::Para(dl, sc, 46.f, by + 32.f, 560.f, Tr("Change the team in your save, or pick another save. Your Pokemon are never changed by the room."), kit::kSoft, 0.6f, 15.f, 2);
  Hint(dl, sc, Tr("A: pick another save   B: leave the room"));
  return true;
}

void StartDrive(bool rematch);

int LocalCountNow() {
  if (L.rules.team == "save") return static_cast<int>(L.picked.size());
  if (L.rules.team == "free12" || L.rules.team == "free14") return static_cast<int>(L.chosenSpecies.size());
  if (L.rules.team == "draft" || L.rules.team == "offer") {
    xd::online::draft::Settings ds;
    xd::online::draft::ParseSettings(L.rules.team == "offer" ? "offer" : "snake", L.rules.draft, ds, nullptr);
    return ds.teamSize;
  }
  return 3;
}
void LocalNextPlayer() {
  L.p1Save.clear();
  L.p1Picks.clear();
  L.p1Species.clear();
  if (L.rules.team == "save") {
    L.p1Save = L.card.file.string();
    for (int i : L.picked) { xd::online::Pick p; p.box = L.entries[static_cast<size_t>(i)].box; p.slot = L.entries[static_cast<size_t>(i)].slot; L.p1Picks.push_back(p); }
  } else if (L.rules.team == "free12" || L.rules.team == "free14") {
    L.p1Species = L.chosenSpecies;
  }
  L.p1Count = LocalCountNow();
  L.p1PvIds = MyPreviewTeam();
  L.player = 1;
  Note("on this PC: player 1's team is chosen (" + std::to_string(L.p1Count) + " Pokemon), player 2 chooses");
  BeginTeam();
}
void GoLocal() {
  xd::online::LobbyHandOver h;
  h.host = true;
  h.local = true;
  h.cover = L.cover;
  h.rules = L.rules;
  h.code.clear();
  if (L.rules.team == "save") {
    h.saveFile = L.p1Save;
    h.picks = L.p1Picks;
    h.friendSaveFile = L.card.file.string();
    for (int i : L.picked) { xd::online::Pick p; p.box = L.entries[static_cast<size_t>(i)].box; p.slot = L.entries[static_cast<size_t>(i)].slot; h.friendPicks.push_back(p); }
  } else if (L.rules.team == "free12" || L.rules.team == "free14") {
    h.freeSpecies = L.p1Species;
    h.friendSpecies = L.chosenSpecies;
  } else if (L.rules.team == "preset") {
    h.freeSpecies = {3, 6, 9};
    h.friendSpecies = {135, 134, 136};
  }
  h.mineCount = std::max(1, L.p1Count);
  h.friendCount = std::max(1, LocalCountNow());
  if (L.pvDone) {
    if (L.rules.team == "preset") {
      h.freeSpecies.clear();
      h.friendSpecies.clear();
      for (int pos : L.pvOrder1) h.freeSpecies.push_back(static_cast<uint16_t>(L.p1PvIds[static_cast<size_t>(pos)]));
      for (int pos : L.pvOrder) h.friendSpecies.push_back(static_cast<uint16_t>(L.pvMine[static_cast<size_t>(pos)]));
    }
    h.mineCount = static_cast<int>(L.pvOrder1.size());
    h.friendCount = static_cast<int>(L.pvOrder.size());
  }
  xd::online::SetVsNonce(xd::online::NewNonce());
  Note("on this PC: both players are ready: the battle starts (" + xd::online::RulesText(h.rules) + ")");
  xd::online::SetLobbyRoom(h);
  L.started = true;
  StartDrive(false);
  gClose = true;
}
std::vector<int> LocalPreviewTeam(int player) {
  if (L.rules.team == "preset") return player == 0 ? std::vector<int>{3, 6, 9} : std::vector<int>{135, 134, 136};
  return player == 0 ? L.p1PvIds : MyPreviewTeam();
}
void LocalPreviewApply() {
  const std::string& t = L.rules.team;
  std::vector<xd::online::Pick> p1;
  std::vector<uint16_t> s1;
  for (int pos : L.pvOrder1) {
    if (t == "save" && pos < static_cast<int>(L.p1Picks.size())) p1.push_back(L.p1Picks[static_cast<size_t>(pos)]);
    if ((t == "free12" || t == "free14") && pos < static_cast<int>(L.p1Species.size())) s1.push_back(L.p1Species[static_cast<size_t>(pos)]);
  }
  if (t == "save") L.p1Picks = p1;
  if (t == "free12" || t == "free14") L.p1Species = s1;
  L.p1Count = static_cast<int>(L.pvOrder1.size());
  L.pvMine = LocalPreviewTeam(1);
  if (t == "save") { std::vector<int> np; for (int pos : L.pvOrder) np.push_back(L.picked[static_cast<size_t>(pos)]); L.picked = np; }
  else if (t == "free12" || t == "free14") { std::vector<uint16_t> ns; for (int pos : L.pvOrder) ns.push_back(L.chosenSpecies[static_cast<size_t>(pos)]); L.chosenSpecies = ns; }
  L.pvDone = true;
  Note("on this PC: team preview done, player 1 " + xd::online::JoinInts(L.pvOrder1) + " of " + std::to_string(L.p1PvIds.size()) + ", player 2 " + xd::online::JoinInts(L.pvOrder) + " of " +
       std::to_string(L.pvMine.size()));
}
bool StepLocalPreview(ImDrawList* dl, const Screen& sc, const PortMenuInput* in0) {
  if (!EnsureRules()) { L.step = Step::Message; return true; }
  PortMenuInput none{};
  const PortMenuInput* in = xd::online::LocalPadHolds(L.pvPlayer) ? in0 : &none;
  if (Back(in)) { L.step = Step::Ready; L.cursor = 0; return true; }
  const std::vector<int> team = LocalPreviewTeam(L.pvPlayer), other = LocalPreviewTeam(1 - L.pvPlayer);
  const int n = static_cast<int>(team.size());
  const int want = PreviewWant(n);
  if (L.pvCard) {
    if (in->pressed & PAD_BUTTON_A) { PlayMenuSound(kTitleMenu, kSoundChoose); L.pvCard = false; L.cursor = 0; L.pvChosen.clear(); return true; }
    if (dl == nullptr) return true;
    Title(dl, sc, Fmt(Tr("PLAYER %d'S TURN"), L.pvPlayer + 1).c_str());
    kit::Window(dl, sc, 90.f, 170.f, 550.f, 300.f, true);
    kit::Para(dl, sc, 116.f, 190.f, 410.f, Fmt(Tr("Team preview: player %d picks the Pokemon he battles with. Player %d, look away."), L.pvPlayer + 1, 2 - L.pvPlayer), kit::kText, 0.8f, 22.f, 4);
    Hint(dl, sc, Fmt(Tr("Press A on controller %d."), L.pvPlayer + 1).c_str());
    return true;
  }
  bool lock = false;
  if (const char* tp = std::getenv("XD_ONLINE_TEST_PREVIEW")) {
    std::vector<int> order = xd::online::SplitInts(tp);
    if (!xd::online::PickValid(order, n, want)) order = xd::online::TimeoutPick(order, n, want);
    L.pvChosen = order;
    lock = true;
  }
  Move(in, L.cursor, n + 1);
  if (!lock && (in->pressed & PAD_BUTTON_A)) {
    if (L.cursor == n) {
      if (static_cast<int>(L.pvChosen.size()) == want) lock = true;
      else PlayMenuSound(kTitleMenu, kSoundBack);
    } else {
      auto it = std::find(L.pvChosen.begin(), L.pvChosen.end(), L.cursor);
      if (it != L.pvChosen.end()) { L.pvChosen.erase(it); PlayMenuSound(kTitleMenu, kSoundBack); }
      else if (static_cast<int>(L.pvChosen.size()) >= want) PlayMenuSound(kTitleMenu, kSoundBack);
      else { L.pvChosen.push_back(L.cursor); PlayMenuSound(kTitleMenu, kSoundChoose); }
    }
  }
  if (lock) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    Note("on this PC: team preview, player " + std::to_string(L.pvPlayer + 1) + " picked " + xd::online::JoinInts(L.pvChosen));
    if (L.pvPlayer == 0) { L.pvOrder1 = L.pvChosen; L.pvPlayer = 1; L.pvCard = L.cover; L.pvChosen.clear(); L.cursor = 0; return true; }
    L.pvOrder = L.pvChosen;
    LocalPreviewApply();
    L.step = Step::Ready;
    L.cursor = 0;
    return true;
  }
  if (dl == nullptr) return true;
  Title(dl, sc, Tr("TEAM PREVIEW"));
  kit::TitledWindow(dl, sc, 40.f, 72.f, 330.f, 380.f, Fmt(Tr("Player %d's team"), L.pvPlayer + 1));
  for (int k = 0; k < n; k++) {
    const float y = 108.f + 36.f * static_cast<float>(k);
    const bool sel = L.cursor == k;
    if (sel) kit::RowSel(dl, sc, 46.f, 324.f, y, 31.f);
    const auto at = std::find(L.pvChosen.begin(), L.pvChosen.end(), k);
    const bool on = at != L.pvChosen.end();
    if (on) kit::Chip(dl, sc, 282.f, y + 6.f, std::to_string(static_cast<int>(at - L.pvChosen.begin()) + 1), true);
    kit::Text(dl, sc, 62.f, y + 6.f, PreviewName(team[static_cast<size_t>(k)]), on ? kit::kGood : sel ? kit::kText : kit::kSoft, 0.78f, 210.f, 1);
  }
  kit::TitledWindow(dl, sc, 340.f, 72.f, 610.f, 380.f, Fmt(Tr("Player %d's team"), 2 - L.pvPlayer));
  for (int k = 0; k < static_cast<int>(other.size()); k++) kit::Text(dl, sc, 356.f, 108.f + 36.f * static_cast<float>(k) + 6.f, PreviewName(other[static_cast<size_t>(k)]), kit::kText, 0.78f, 240.f, 1);
  kit::Text(dl, sc, 46.f, 386.f, Fmt(Tr("Pick %d of your %d, the one you lead with first."), want, n), kit::kGold, 0.7f, 560.f);
  kit::Button(dl, sc, 214.f, 404.f, 212.f, static_cast<int>(L.pvChosen.size()) == want ? Tr("Lock in") : Fmt(Tr("Pick %d more"), want - static_cast<int>(L.pvChosen.size())), L.cursor == n, static_cast<int>(L.pvChosen.size()) == want);
  Hint(dl, sc, Tr("A: pick / un-pick   B: back"));
  return true;
}

bool StepLocalReady(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  Move(in, L.cursor, 2);
  if (Back(in)) { Reset(); return true; }
  if (in->pressed & PAD_BUTTON_A) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    if (L.cursor == 0) {
      if (PreviewWanted() && !L.pvDone) { L.step = Step::Preview; L.pvPlayer = 0; L.pvCard = L.cover; L.pvChosen.clear(); L.pvOrder1.clear(); L.pvMine.clear(); L.cursor = 0; return true; }
      GoLocal();
      return false;
    }
    L.pvDone = false;
    L.player = 0;
    BeginTeam();
    return true;
  }
  if (dl == nullptr) return true;
  Title(dl, sc, Tr("READY TO BATTLE?"));
  float y = DrawRoom(dl, sc, 72.f) + 6.f;
  const bool noPad2 = !xd::online::SecondControllerPresent();
  kit::Window(dl, sc, 40.f, y, 600.f, y + (noPad2 ? 106.f : 70.f));
  kit::Text(dl, sc, 64.f, y + 9.f, Fmt(Tr("Player 1's team: %d Pokemon."), L.p1Count), kit::kText, 0.72f, 512.f);
  kit::Text(dl, sc, 64.f, y + 28.f, Fmt(Tr("Player 2's team: %d Pokemon."), LocalCountNow()), kit::kText, 0.72f, 512.f);
  kit::Text(dl, sc, 64.f, y + 47.f, L.cover ? Tr("Turn cards: on. Each player chooses while the other looks away.") : Tr("Turn cards: off."), kit::kSoft, 0.72f, 512.f);
  if (noPad2) kit::Para(dl, sc, 64.f, y + 68.f, 512.f, Tr("No second controller is connected. Player 2 needs one: the keyboard and the first controller are player 1."), kit::kBad, 0.62f, 15.f, 2);
  const float by = std::max(358.f, y + (noPad2 ? 112.f : 76.f));
  Buttons(dl, sc, by, {Tr("Start the battle"), Tr("Choose the teams again")}, L.cursor, 330.f);
  Hint(dl, sc, Tr("A: choose   B: leave the room"));
  return true;
}

void Go() {
  xd::online::LobbyHandOver h;
  h.host = L.host;
  h.conn = L.conn.release();
  h.rules = L.rules;
  h.code = L.code;
  if (L.rules.team == "save") {
    h.saveFile = L.card.file.string();
    for (int i : L.picked) {
      xd::online::Pick p;
      p.box = L.entries[static_cast<size_t>(i)].box;
      p.slot = L.entries[static_cast<size_t>(i)].slot;
      h.picks.push_back(p);
    }
    h.mineCount = static_cast<int>(L.picked.size());
    h.friendCount = std::max(1, L.peer.teamCount);
  } else if (L.rules.team == "free12" || L.rules.team == "free14") {
    h.freeSpecies = L.chosenSpecies;
    h.mineCount = static_cast<int>(L.chosenSpecies.size());
    h.friendCount = std::max(1, L.peer.teamCount);
  } else if (L.rules.team == "preset") {
    h.freeSpecies = L.host ? std::vector<uint16_t>{3, 6, 9} : std::vector<uint16_t>{135, 134, 136};
    if (const char* t = std::getenv("XD_ONLINE_TEST_PRESET_TEAM")) {
      std::vector<uint16_t> ids;
      for (const char* c = t; *c;) { ids.push_back(static_cast<uint16_t>(std::strtoul(c, nullptr, 10))); while (*c && *c != ',') c++; if (*c == ',') c++; }
      if (ids.size() == 3) h.freeSpecies = ids;
    }
    h.mineCount = h.friendCount = 3;
  } else {
    xd::online::draft::Settings ds;
    xd::online::draft::ParseSettings(L.rules.team == "offer" ? "offer" : "snake", L.rules.draft, ds, nullptr);
    h.mineCount = h.friendCount = ds.teamSize;
  }
  h.friendPreview = L.pvFriendPicked;
  if (L.pvDone && L.rules.team == "preset") { h.freeSpecies = L.pvPresetOrder; h.mineCount = static_cast<int>(L.pvPresetOrder.size()); }
  if (L.pvDone) h.friendCount = static_cast<int>(L.pvFriendPicked.size());
  xd::online::SetVsNonce(L.host ? L.myNonce : L.peer.nonce);
  Note("both ready: the battle starts (" + xd::online::RulesText(h.rules) + ")");
  xd::online::SetLobbyRoom(h);
  L.started = true;
  StartDrive(false);
  gClose = true;
}

bool StepReady(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  if (L.local) return StepLocalReady(dl, sc, in);
  if (!L.iReady) Move(in, L.cursor, 2);
  if (Back(in)) {
    if (L.iReady) { L.iReady = false; Send(xd::online::Msg("UNREADY")); }
    else { Send(xd::online::Msg("LEAVE")); Reset(); }
    return true;
  }
  if ((in->pressed & PAD_BUTTON_A) && !L.iReady) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    if (L.cursor == 1) {
      L.sub = PortXD_TrainerCardPage();
      if (L.sub->open) L.sub->open(L.sub->ctx);
      return true;
    }
    L.iReady = true;
    if (L.host) L.myNonce = xd::online::NewNonce();
    { char nb[16]; std::snprintf(nb, sizeof nb, "%x", static_cast<unsigned>(L.host ? L.myNonce : 0u)); Send(xd::online::Msg("READY", L.host ? std::string(nb) : std::string())); }
  }
  if (L.iReady && L.peer.ready && PreviewWanted() && !L.pvDone) { L.step = Step::Preview; return true; }
  if (L.iReady && L.peer.ready) {
    if (!L.cardSent) { L.cardSent = true; Send(xd::card::Encode(xd::card::MyCard())); }
    if (L.haveFriendCard) {
      xd::card::Card theirs, mine = xd::card::MyCard();
      std::string why;
      if (!xd::card::Decode(L.friendCardLine, theirs, &why)) theirs = xd::card::Card();
      xd::card::SetRoom(L.host, mine, theirs);
      Go();
      return false;
    }
  }
  Title(dl, sc, Tr("READY TO BATTLE?"));
  float y = DrawRoom(dl, sc, 72.f) + 6.f;
  const int mine = L.rules.team == "save" ? static_cast<int>(L.picked.size()) : L.rules.team.compare(0, 4, "free") == 0 ? static_cast<int>(L.chosenSpecies.size()) : 0;
  std::string line = mine > 0 ? Fmt(Tr("Your team: %d Pokemon."), mine) : Fmt(Tr("Your team: %s."), L.rules.team.c_str());
  kit::Window(dl, sc, 40.f, y, 600.f, y + 70.f);
  kit::Text(dl, sc, 64.f, y + 9.f, line, kit::kText, 0.72f, 512.f);
  std::string theirs = L.peer.teamCount < 0 ? std::string(Tr("Your friend is choosing a team...")) : L.peer.teamCount > 0 ? Fmt(Tr("Your friend's team is chosen (%d Pokemon)."), L.peer.teamCount) : std::string(Tr("Your friend's team is chosen."));
  kit::Text(dl, sc, 64.f, y + 28.f, theirs, L.peer.teamCount < 0 ? kit::kSoft : kit::kGood, 0.72f, 512.f);
  kit::Text(dl, sc, 64.f, y + 47.f, L.peer.ready ? Tr("Your friend is ready.") : Tr("Your friend is not ready yet."), L.peer.ready ? kit::kGood : kit::kSoft, 0.72f, 512.f);
  const float by = std::max(358.f, y + 76.f);
  if (L.iReady) {
    kit::Ring(dl, sc, 194.f, by + 16.f, 14.f);
    kit::Button(dl, sc, 216.f, by, 240.f, Tr("Waiting for your friend..."), false, false);
  } else {
    Buttons(dl, sc, by, {Tr("Ready"), Tr("Trainer card")}, L.cursor, 220.f);
  }
  Hint(dl, sc, L.iReady ? Tr("B: not ready") : Tr("A: choose   B: leave the room"));
  return true;
}

void TestPace() {
  static int ms = -1;
  if (ms < 0) ms = std::getenv("XD_ONLINE_LOBBY_FRAME_MS") ? std::atoi(std::getenv("XD_ONLINE_LOBBY_FRAME_MS")) : 0;
  if (ms > 0) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

bool Frame(void*, const PortMenuInput* in) {
  TestPace();
  const Screen sc = ScreenNow();
  ImDrawList* dl = port_imgui::Foreground();
  L.age += 1.f / 60.f;
  kit::Backdrop(dl, sc);
  if (L.sub != nullptr) {
    Follow();
    if (!L.sub->frame(L.sub->ctx, in)) {
      if (L.sub->close) L.sub->close(L.sub->ctx);
      L.sub = nullptr;
      PortInput_LatchHeld();
    }
    return true;
  }
  Follow();
  GroupTick();
  if (L.local && L.step == Step::Ready && L.player == 0) LocalNextPlayer();
  switch (L.step) {
  case Step::Menu: return StepMenu(dl, sc, in);
  case Step::Settings: return StepSettings(dl, sc, in);
  case Step::Details: return StepDetails(dl, sc, in);
  case Step::Bans: return StepBans(dl, sc, in);
  case Step::Setups: return StepSetups(dl, sc, in);
  case Step::Typing: return StepTyping(dl, sc, in);
  case Step::Connect: return StepConnect(dl, sc, in);
  case Step::Address: return StepAddress(dl, sc, in);
  case Step::HostView: return StepHostView(dl, sc, in);
  case Step::JoinView: return StepJoinView(dl, sc, in);
  case Step::SavePick: return StepSavePick(dl, sc, in);
  case Step::Choose: return StepChoose(dl, sc, in);
  case Step::Team: return StepTeam(dl, sc, in);
  case Step::Ready: return StepReady(dl, sc, in);
  case Step::Preview: return L.local ? StepLocalPreview(dl, sc, in) : StepPreview(dl, sc, in);
  case Step::FormatList: return StepFormatList(dl, sc, in);
  case Step::TeamCheck: return StepTeamCheck(dl, sc, in);
  case Step::Restart: return StepRestart(dl, sc, in);
  case Step::Message: return StepMessage(dl, sc, in);
  case Step::Group: return StepGroup(dl, sc, in);
  }
  return false;
}

const PortMenuPage kPage{"online battle", Open, Frame, Close, nullptr};

struct ResultState {
  int cursor = 0;
  bool iRematch = false;
  bool host = false;
  uint32_t myNonce = 0;
  Peer peer;
  std::string outcome, rules;
  std::string ended;
  int shots = 0;
  bool local = false;
};
ResultState R;

std::string RecordLine() {
  if (gRecord.Battles() == 0) return Tr("Your record in this room: no battles yet");
  if (R.local || L.local) return Fmt(Tr("Player 1: %s.  Player 2: %s."), TrRecord(gRecord).c_str(), TrRecord(xd::online::FriendView(gRecord)).c_str());
  return Fmt(Tr("Your record in this room: %s"), TrRecord(gRecord).c_str());
}

void OpenResult(void*) {
  R = ResultState();
  const xd::online::BattleSummary b = xd::online::LobbySummary();
  xd::online::Outcome oc = xd::online::OutcomeOf(b.result, b.host, b.desync);
  if (b.dead && b.result != 1 && !b.desync) oc = xd::online::Outcome::ConnectionLost;
  xd::online::Tally(gRecord, oc);
  GroupReport(oc);
  Note("record in this room: " + xd::online::RecordText(gRecord));
  if (!b.local) {
    if (xd::online::BattleTransport* link = xd::online::LobbyLink(); link != nullptr) {
      const std::string m = xd::online::RecordMsg(gRecord);
      link->Send(reinterpret_cast<const uint8_t*>(m.data()), m.size());
    }
  }
  R.host = b.host;
  R.local = b.local;
  R.outcome = b.local ? TrLocalOutcomeText(oc) : TrOutcomeText(oc);
  R.rules = b.rulesText;
  Note("result screen: " + xd::online::OutcomeText(oc));
  if (b.dead && b.result != 1 && !b.desync) R.outcome = TrOutcomeText(xd::online::Outcome::ConnectionLost);
}

void StartDrive(bool rematch);
void ResultPoll() {
  xd::online::BattleTransport* link = xd::online::LobbyLink();
  if (R.local) {
    if (link == nullptr) R.ended = Tr("The room is closed.");
  } else if (link != nullptr && R.ended.empty()) {
    uint8_t buf[512];
    for (int guard = 0; guard < 64; guard++) {
      const int n = link->Receive(buf, sizeof buf - 1);
      if (n < 0) { R.ended = Tr("The connection to your friend ended."); break; }
      if (n == 0) break;
      xd::online::Apply(R.peer, std::string(reinterpret_cast<char*>(buf), static_cast<size_t>(n)));
    }
    if (R.peer.left) R.ended = Tr("Your friend left the room.");
    static bool told = false;
    if (R.peer.haveRecord && !told) {
      told = true;
      Note(std::string("the friend's count of this room: ") + xd::online::RecordText(R.peer.record) + (xd::online::RecordsAgree(gRecord, R.peer.record) ? " (the same battles)" : " (DIFFERS from this side's)"));
    }
    if (!R.peer.haveRecord) told = false;
  } else if (link == nullptr) {
    R.ended = Tr("The room is closed.");
  }
}
bool ResultCanRematch() { return R.ended.empty() && !xd::online::LobbySummary().dead; }
void ResultAskRematch() {
  xd::online::BattleTransport* link = xd::online::LobbyLink();
  if (R.local) {
    R.iRematch = true;
    R.peer.rematch = true;
    R.myNonce = xd::online::NewNonce();
  } else if (!R.iRematch && link != nullptr) {
    R.iRematch = true;
    if (R.host) R.myNonce = xd::online::NewNonce();
    char nb[16];
    std::snprintf(nb, sizeof nb, "%x", static_cast<unsigned>(R.host ? R.myNonce : 0u));
    const std::string m = xd::online::Msg("REMATCH", R.host ? std::string(nb) : std::string());
    link->Send(reinterpret_cast<const uint8_t*>(m.data()), m.size());
  }
}
bool ResultRematchDue() {
  if (!(ResultCanRematch() && R.iRematch && R.peer.rematch)) return false;
  xd::online::SetVsNonce(R.host ? R.myNonce : R.peer.nonce);
  xd::online::LobbyRematchReset();
  StartDrive(true);
  return true;
}

bool ResultFrame(void*, const PortMenuInput* in) {
  TestPace();
  const Screen sc = ScreenNow();
  ImDrawList* dl = port_imgui::Foreground();
  kit::Backdrop(dl, sc);
  ResultPoll();
  const bool canRematch = ResultCanRematch();
  const int n = canRematch ? 2 : 1;
  Move(in, R.cursor, n);
  if (R.cursor >= n) R.cursor = n - 1;
  const bool leave = canRematch ? R.cursor == 1 : true;
  if ((in->pressed & PAD_BUTTON_B)) { PlayMenuSound(kTitleMenu, kSoundBack); xd::online::LobbyLeave(); return false; }
  if (in->pressed & PAD_BUTTON_A) {
    PlayMenuSound(kTitleMenu, kSoundChoose);
    if (leave) { xd::online::LobbyLeave(); return false; }
    ResultAskRematch();
  }
  if (ResultRematchDue()) return false;
  kit::Header(dl, sc, Tr("BATTLE OVER"));
  kit::Window(dl, sc, 60.f, 96.f, 580.f, 262.f, true);
  kit::Para(dl, sc, 86.f, 120.f, 468.f, R.outcome, kit::kText, 0.95f, 28.f, 3, 1);
  if (!R.ended.empty()) kit::Para(dl, sc, 86.f, 206.f, 468.f, R.ended, kit::kBad, 0.8f, 22.f, 2);
  else if (R.iRematch) {
    kit::Ring(dl, sc, 100.f, 220.f, 12.f);
    kit::Text(dl, sc, 122.f, 210.f, R.peer.rematch ? Tr("Starting the rematch...") : Tr("Waiting for your friend to answer..."), kit::kSoft, 0.8f, 430.f);
  } else if (R.peer.rematch && !R.local) kit::Text(dl, sc, 86.f, 210.f, Tr("Your friend would like a rematch."), kit::kGood, 0.8f, 468.f);
  const char* items[2] = {"Rematch", "Leave"};
  std::vector<std::string> labels;
  for (int i = 0; i < n; i++) labels.push_back(Tr(canRematch ? items[i] : items[1]));
  Buttons(dl, sc, 290.f, labels, R.cursor, 240.f);
  kit::Text(dl, sc, 64.f, 380.f, RecordLine(), kit::kGold, 0.7f, 512.f);
  kit::Text(dl, sc, 64.f, 402.f, Tr("Rematch: the same room and settings again."), kit::kSoft, 0.7f, 512.f);
  kit::HintBar(dl, sc, Tr("A: choose   B: back"));
  return true;
}
void CloseResult(void*) {}
const PortMenuPage kResultPage{"online result", OpenResult, ResultFrame, CloseResult, nullptr};

struct Driver {
  bool on = false;
  bool rematch = false;
  int stage = 0;
  long polls = 0, stageStart = 0, holdUntil = 0, nextPress = 0;
  uint16_t hold = 0;
  bool leftFight = false;
  int scheduleIdx = 0;
};
Driver D;
constexpr s16 kTitleVs = 2;

void StartDrive(bool rematch) {
  D = Driver();
  D.on = true;
  PortInput_SetPadFilter(Filter);
  D.rematch = rematch;
  D.stage = rematch ? 10 : 0;
  Note(rematch ? "driver: back into a battle for the rematch" : "driver: into VS MODE");
  static RoomRules sRules;
  if (!rematch) sRules = L.rules;
  std::vector<std::string> chips;
  const std::string oldRs = xd::online::RoomOldRuleSet(sRules);
  chips.push_back(oldRs == "gen4pokemon" ? Tr("Gen 4 Pokemon") : oldRs == "gen4" ? Tr("Gen 4 rules") : oldRs == "gen4mt" ? Tr("Gen 4 with modern types") : L.pc.edition == "xg" ? Tr("Classic XG") : Tr("Classic XD"));
  chips.push_back(sRules.style == "double" ? Tr("Double battle") : Tr("Single battle"));
  if (sRules.split) chips.push_back(Tr("Split on"));
  ls::CoverBattle(chips, rematch);
}

bool DriveDirect(PADStatus* status, const WinWorkLayout* w) {
  (void)status;
  if (!D.on) return false;
  D.polls++;
  if (D.polls > 60000) { D.on = false; Note("driver: gave up"); return false; }
  if (D.polls % 600 == 0 && !(IsTitleMenu(w) && w->state == 2)) Note("driver: waiting for the title menu (active window " + std::to_string(w ? w->menuID : -1) + ", state " + std::to_string(w ? w->state : -1) + ")");
  if (!(IsTitleMenu(w) && w->state == 2 && w->pad_a4 == 0)) return false;
  D.on = false;
  sTitleSelected = sTitleMods = sTitleOnline = false;
  Note(D.rematch ? "starting the rematch battle" : "starting the battle");
  if (!xd::online::LobbyStartBattleThread()) Note("the battle could not be started");
  return false;
}

void DrawLocalCover() {
  bool switching = false;
  const int player = xd::online::LocalCoverPlayer(&switching);
  if (player == 0) return;
  const Screen sc = ScreenNow();
  ImDrawList* dl = port_imgui::Foreground();
  kit::Backdrop(dl, sc);
  kit::Header(dl, sc, Fmt(Tr("PLAYER %d'S TURN"), player));
  kit::Window(dl, sc, 70.f, 150.f, 570.f, 330.f, true);
  kit::TextC(dl, sc, 70.f, 172.f, 500.f, Fmt(Tr("Player %d, look away."), player == 1 ? 2 : 1), kit::kSoft, 0.9f);
  kit::TextC(dl, sc, 70.f, 216.f, 500.f, switching ? Fmt(Tr("Player %d chooses a Pokemon to send out."), player) : Fmt(Tr("Player %d chooses."), player), kit::kText, 1.f, 1);
  kit::TextC(dl, sc, 70.f, 270.f, 500.f, Fmt(Tr("Press A on controller %d."), player), kit::kGood, 0.9f);
  kit::HintBar(dl, sc, Fmt(Tr("A on controller %d: continue"), player));
}

bool sLocalTestDone = false;
std::vector<uint16_t> SpeciesList(const char* t, std::vector<uint16_t> fallback) {
  if (t == nullptr || *t == 0) return fallback;
  std::vector<uint16_t> out;
  for (const char* p = t; *p;) {
    out.push_back(static_cast<uint16_t>(std::atoi(p)));
    while (*p && *p != ',') p++;
    if (*p == ',') p++;
  }
  return out;
}
std::vector<xd::online::Pick> PickList(const char* t) {
  std::vector<xd::online::Pick> out;
  for (const char* p = t ? t : ""; *p;) {
    xd::online::Pick k;
    k.box = std::atoi(p);
    while (*p && *p != ':' && *p != ',') p++;
    if (*p == ':') { p++; k.slot = std::atoi(p); }
    while (*p && *p != ',') p++;
    if (*p == ',') p++;
    out.push_back(k);
  }
  return out;
}
void StartDrive(bool rematch);
bool LocalTestDue(const WinWorkLayout* w) {
  if (sLocalTestDone) return false;
  if (w == nullptr || !IsTitleMenu(w) || w->state != 2 || w->pad_a4 != 0 || PortMenu_Active() || PortMenu_Pending()) return false;
  const char* test = std::getenv("XD_LOCAL_BATTLE_TEST");
  sLocalTestDone = true;
  if (test == nullptr || *test == 0) return false;
  RoomRules rules;
  std::string why;
  const std::string text = std::string(test) == "1" ? std::string() : std::string(test);
  if (!xd::online::ParseRules(text, rules, &why)) { Note("local test: the rules are not valid: " + why); return false; }
  if (!rules.format.empty() && rules.formatHash.empty() && !xd::online::ApplyFormat(rules, &why)) { Note("local test: the format is not valid: " + why); return false; }
  L = State();
  L.pc = xd::online::LobbyPcInfo();
  L.rules = rules;
  L.host = true;
  xd::online::LobbyHandOver h;
  h.host = true;
  h.local = true;
  h.cover = std::getenv("XD_LOCAL_TEST_NO_COVER") == nullptr;
  h.rules = rules;
  if (const char* s1 = std::getenv("XD_LOCAL_TEST_P1_SAVE")) { h.saveFile = s1; h.picks = PickList(std::getenv("XD_LOCAL_TEST_P1_PICKS")); h.mineCount = static_cast<int>(h.picks.size()); }
  else { h.freeSpecies = SpeciesList(std::getenv("XD_LOCAL_TEST_P1"), {3, 6, 9}); h.mineCount = static_cast<int>(h.freeSpecies.size()); }
  if (const char* s2 = std::getenv("XD_LOCAL_TEST_P2_SAVE")) { h.friendSaveFile = s2; h.friendPicks = PickList(std::getenv("XD_LOCAL_TEST_P2_PICKS")); h.friendCount = static_cast<int>(h.friendPicks.size()); }
  else { h.friendSpecies = SpeciesList(std::getenv("XD_LOCAL_TEST_P2"), {135, 134, 136}); h.friendCount = static_cast<int>(h.friendSpecies.size()); }
  if (rules.team == "draft" || rules.team == "offer") { h.freeSpecies.clear(); h.friendSpecies.clear(); h.mineCount = h.friendCount = LocalCountNow(); }
  xd::online::SetVsNonce(xd::online::NewNonce());
  Note("local test: a battle on this PC (" + xd::online::RulesText(h.rules) + ")");
  xd::online::SetLobbyRoom(h);
  L.started = true;
  StartDrive(false);
  return true;
}

bool DriveTimed(PADStatus* status, const WinWorkLayout* w);
bool Drive(PADStatus* status, const WinWorkLayout* w) {
  static int direct = -1;
  if (direct < 0) direct = std::getenv("XD_ONLINE_DIRECT_START") != nullptr ? 1 : 0;
  return direct ? DriveDirect(status, w) : DriveTimed(status, w);
}

bool DriveTimed(PADStatus* status, const WinWorkLayout* w) {
  if (!D.on) return false;
  D.polls++;
  if (D.polls > 60000) { D.on = false; Note("driver: gave up"); return false; }
  uint16_t press = 0;
  if (D.polls < D.holdUntil) press = D.hold;
  auto push = [&](uint16_t b, int polls) { D.hold = b; D.holdUntil = D.polls + polls; press = b; };
  const bool fight = xd::online::InFight();
  if (D.stage == 0 && D.polls % 600 == 0 && !(IsTitleMenu(w) && w->state == 2)) Note("driver: waiting for the title menu (active window " + std::to_string(w ? w->menuID : -1) + ", state " + std::to_string(w ? w->state : -1) + ")");
  if (D.stage == 0 && w != nullptr && w->menuID == 0x118 && w->state == 2 && w->pad_a4 == 0) {
    const_cast<WinWorkLayout*>(w)->cursor = 1;
    D.stage = 1; D.stageStart = D.polls; D.scheduleIdx = 0; Note("driver: already in the VS MODE submenu");
  }
  if (D.stage == 0) {
    if (IsTitleMenu(w) && w->state == 2 && w->pad_a4 == 0) {
      sTitleSelected = sTitleMods = sTitleOnline = false;
      int vs = -1;
      for (int i = 0; i < 5; i++) if (menuTitleGetSelect(i) == kTitleVs) vs = i;
      static bool logged = false;
      if (!logged) {
        logged = true;
        Note("title selects: " + std::to_string(menuTitleGetSelect(0)) + " " + std::to_string(menuTitleGetSelect(1)) + " " + std::to_string(menuTitleGetSelect(2)) + " " +
             std::to_string(menuTitleGetSelect(3)) + " " + std::to_string(menuTitleGetSelect(4)) + ", cursor " + std::to_string(w->cursor));
      }
      if (D.polls >= D.nextPress && D.polls >= D.holdUntil) {
        if (vs < 0 || w->cursor == vs) { push(PAD_BUTTON_A, 6); D.stage = 1; D.stageStart = D.polls; D.scheduleIdx = 0; Note("driver: A on VS MODE"); }
        else { push(vs > w->cursor ? PAD_BUTTON_RIGHT : PAD_BUTTON_LEFT, 6); D.nextPress = D.polls + 24; }
      }
    }
  } else if (D.stage == 1) {
    static const struct { long at; uint16_t b; } kSched[] = {{60, PAD_BUTTON_RIGHT}, {80, PAD_BUTTON_RIGHT}, {110, PAD_BUTTON_A}};
    xd::online::LobbyApplyVsStyle();
    const long t = D.polls - D.stageStart;
    if (D.scheduleIdx < 3 && t >= kSched[D.scheduleIdx].at) { push(kSched[D.scheduleIdx].b, 6); D.scheduleIdx++; }
    else if (D.scheduleIdx >= 3 && t >= 230 + 120 * static_cast<long>(D.scheduleIdx - 3) && D.polls >= D.holdUntil) { push(PAD_BUTTON_A, 6); D.scheduleIdx++; }
    if (fight) { D.on = false; Note("driver: the battle has started"); }
  } else if (D.stage == 10) {
    if (!fight) D.leftFight = true;
    if (D.leftFight && D.polls >= D.nextPress && D.polls >= D.holdUntil) { push(PAD_BUTTON_A, 6); D.nextPress = D.polls + 100; }
    if (D.leftFight && fight) { D.on = false; Note("driver: the rematch battle has started"); }
  }
  if (press != 0) {
    for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) Neutral(status[i]);
    if (status[0].err == PAD_ERR_NONE) status[0].button |= press;
  }
  return false;
}

}
