namespace ol {

struct GroupState {
  bool on = false, host = false;
  std::string code;
  RoomRules rules;
  xd::online::Capabilities mine;
  xd::online::Group board;
  int me = 0;
  std::unique_ptr<xdnet::Connection> door;
  int doorNo = 0;
  bool doorJudged = false, doorRefused = false, doorNamed = false;
  std::chrono::steady_clock::time_point doorSince;
  Peer doorPeer;
  std::string doorName;
  std::map<int, std::unique_ptr<xdnet::Connection>> links;
  std::map<int, int> asks;
  struct Reports { std::vector<xd::online::Outcome> lo, hi; bool backLo = false, backHi = false; };
  std::map<std::pair<int, int>, Reports> reports;
  std::unique_ptr<xdnet::Connection> link;
  int question = -1;
  int waitingFor = -1;
  std::string note;
  bool inPair = false, pairHost = false;
  int pairWith = -1;
  std::string pairCode;
  bool wantPage = false;
  int cursor = 0;
  bool testChallenged = false;
};
GroupState sGroup;

void GNote(const std::string& s) { std::fprintf(stderr, "[online group] %s\n", s.c_str()); }
bool GroupOn() { return sGroup.on; }
bool GroupInPair() { return sGroup.on && sGroup.inPair; }

std::string MyName() {
  if (const char* n = std::getenv("XD_ONLINE_NAME"); n != nullptr && *n != 0) return xd::online::CleanName(n);
  std::string o;
  for (char16_t c : xd::card::MyCard().name) o += c < 128 ? static_cast<char>(c) : '?';
  return xd::online::CleanName(o);
}
std::string MemberName(int id) {
  const xd::online::GroupMember* m = sGroup.board.Find(id);
  return m != nullptr ? m->name : std::string("?");
}

xdnet::ConnectionConfig GroupConfig(int doorNo) {
  xd::online::Fingerprint fp;
  fp.caps = sGroup.mine;
  if (sGroup.host) fp.rules = sGroup.rules;
  xdnet::ConnectionConfig cfg = xdnet::Connection::defaultConfig();
  cfg.session.fingerprint = xd::online::Encode(fp);
  if (const char* d = std::getenv("XD_ONLINE_DIRECT")) {
    std::string cur;
    for (const char* c = d; ; c++) {
      if (*c == ';' || *c == '\0') { if (!cur.empty()) cfg.directPeers.push_back(cur); cur.clear(); } else cur += *c;
      if (*c == '\0') break;
    }
  }
  if (const char* lp = std::getenv("XD_ONLINE_LOCAL_PORT")) cfg.localPort = static_cast<uint16_t>(std::atoi(lp) + doorNo);
  if (std::getenv("XD_ONLINE_NO_GO_BETWEEN")) cfg.useGoBetween = false;
  if (ot::sLan) ot::UseLan(cfg);
  cfg.findFriendTimeoutMs = 24u * 3600u * 1000u;
  return cfg;
}

void SendTo(int id, const std::string& line) {
  auto it = sGroup.links.find(id);
  if (it != sGroup.links.end() && it->second) it->second->send(line, true);
}
void Broadcast() {
  for (auto& [id, c] : sGroup.links) if (c) c->send(xd::online::GroupBoardMsg(sGroup.board, id), true);
  GNote("board: " + xd::online::BoardText(sGroup.board));
}
void OpenDoor() {
  sGroup.door = std::make_unique<xdnet::Connection>();
  sGroup.doorJudged = sGroup.doorRefused = sGroup.doorNamed = false;
  sGroup.doorPeer = Peer();
  sGroup.doorName.clear();
  sGroup.doorSince = std::chrono::steady_clock::now();
  if (!sGroup.door->start(sGroup.code, GroupConfig(sGroup.doorNo))) GNote("the door could not be opened: " + sGroup.door->status().text);
  else GNote("door " + std::to_string(sGroup.doorNo) + " open on room " + xdnet::formatRoomCode(sGroup.code));
}

void GroupHostStart() {
  sGroup = GroupState();
  sGroup.on = sGroup.host = true;
  sGroup.code = L.code;
  sGroup.rules = L.rules;
  sGroup.mine = L.mine;
  sGroup.me = sGroup.board.Join(MyName());
  sGroup.note = Tr("Your room is open. Give its code to your friends.");
  OpenDoor();
  L.host = true;
  L.step = Step::Group;
  GNote("group room " + xdnet::formatRoomCode(sGroup.code) + " for up to " + std::to_string(sGroup.rules.group) + " people: " + xd::online::RulesText(sGroup.rules));
}
void GroupJoined() {
  sGroup = GroupState();
  sGroup.on = true;
  sGroup.host = false;
  sGroup.code = L.code;
  sGroup.rules = L.rules;
  sGroup.mine = L.mine;
  sGroup.link = std::move(L.conn);
  sGroup.link->send(xd::online::Msg("GNAME", MyName()), true);
  sGroup.link->send(xd::online::Msg("ACCEPT"), true);
  sGroup.note = Tr("You are in the room. Choose someone to challenge.");
  L.step = Step::Group;
  GNote("joined group room " + xdnet::formatRoomCode(sGroup.code) + " as " + MyName());
}

void EnterPair(const std::string& code, bool iHost, int other) {
  sGroup.inPair = true, sGroup.pairHost = iHost, sGroup.pairWith = other, sGroup.pairCode = code;
  sGroup.question = sGroup.waitingFor = -1;
  L.peer = Peer();
  L.judged = L.iAccepted = L.iReady = false;
  L.started = false;
  L.picked.clear(), L.chosenSpecies.clear();
  L.rules = sGroup.rules;
  L.rules.group = 0;
  sPairLink = true;
  if (iHost) StartHosting(code);
  else { L.typed = code; StartJoining(); }
  sPairLink = false;
  GNote(std::string("battle with ") + MemberName(other) + " on pair link " + code + (iHost ? " (this PC opens it)" : " (this PC joins it)"));
}
void StartPair(int a, int b) {
  const std::string code = xdnet::newRoomCode();
  sGroup.board.Begin(a, b, sGroup.rules.watch.empty() ? std::string() : code);
  for (int who : {a, b}) {
    const int other = who == a ? b : a;
    if (who == 0) continue;
    SendTo(who, xd::online::Msg("GGO", code + " " + (who == a ? "1" : "0") + " " + std::to_string(other)));
  }
  Broadcast();
  if (a == 0 || b == 0) EnterPair(code, a == 0, a == 0 ? b : a);
}

void AddReport(int from, int other, xd::online::Outcome o) {
  const int lo = std::min(from, other), hi = std::max(from, other);
  GroupState::Reports& r = sGroup.reports[{lo, hi}];
  (from == lo ? r.lo : r.hi).push_back(o);
  while (!r.lo.empty() && !r.hi.empty()) {
    const bool agree = xd::online::ReportsAgree(r.lo.front(), r.hi.front());
    xd::online::CountPair(sGroup.board, lo, r.lo.front(), hi, r.hi.front());
    GNote(std::string("result ") + MemberName(lo) + " / " + MemberName(hi) + (agree ? ": counted" : ": the two reports differ, unfinished for both"));
    r.lo.erase(r.lo.begin()), r.hi.erase(r.hi.begin());
  }
  Broadcast();
}
void MemberBack(int id) {
  xd::online::GroupMember* m = sGroup.board.Find(id);
  if (m == nullptr) return;
  const int other = m->with;
  m->with = -1, m->watch.clear();
  if (other >= 0) {
    const int lo = std::min(id, other), hi = std::max(id, other);
    auto it = sGroup.reports.find({lo, hi});
    if (it != sGroup.reports.end()) {
      (id == lo ? it->second.backLo : it->second.backHi) = true;
      const xd::online::GroupMember* o = sGroup.board.Find(other);
      if (it->second.backLo && it->second.backHi || o == nullptr || !o->here) {
        for (size_t k = 0; k < std::max(it->second.lo.size(), it->second.hi.size()); k++) xd::online::CountUnfinished(sGroup.board, lo, hi);
        sGroup.reports.erase(it);
      }
    }
  }
  Broadcast();
}

void HostChallenge(int a, int b) {
  if (a == b || !sGroup.board.Free(a) || !sGroup.board.Free(b)) {
    if (a != 0) SendTo(a, xd::online::Msg("GCR", std::to_string(b) + " 0"));
    else sGroup.note = Fmt(Tr("%s can't battle now."), MemberName(b).c_str()), sGroup.waitingFor = -1;
    return;
  }
  sGroup.asks[b] = a;
  if (b == 0) { sGroup.question = a; GNote(MemberName(a) + " challenges the host"); }
  else SendTo(b, xd::online::Msg("GCQ", std::to_string(a)));
}
void HostAnswer(int a, int b, bool yes) {
  auto it = sGroup.asks.find(b);
  if (it == sGroup.asks.end() || it->second != a) return;
  sGroup.asks.erase(it);
  if (yes && sGroup.board.Free(a) && sGroup.board.Free(b)) return StartPair(a, b);
  if (a != 0) SendTo(a, xd::online::Msg("GCR", std::to_string(b) + " 0"));
  else sGroup.note = Fmt(Tr("%s said no."), MemberName(b).c_str()), sGroup.waitingFor = -1;
}

void LeaveGroup(const std::string& why) {
  if (sGroup.host) {
    for (auto& [id, c] : sGroup.links) if (c) { c->send(xd::online::Msg("LEAVE"), true); c->close(); }
    if (sGroup.door) sGroup.door->close();
  } else if (sGroup.link) {
    sGroup.link->send(xd::online::Msg("LEAVE"), true);
    sGroup.link->close();
  }
  GNote("left the group room" + (why.empty() ? std::string() : ": " + why));
  sGroup = GroupState();
}

void HostTick() {
  if (sGroup.door) {
    const xdnet::ConnectionStatus st = sGroup.door->status();
    bool reopen = st.phase == xdnet::Phase::Failed || st.phase == xdnet::Phase::Closed;
    if (st.phase == xdnet::Phase::Connected && !sGroup.doorJudged) {
      sGroup.doorJudged = true;
      xd::online::Fingerprint peer;
      std::vector<std::string> refuse;
      if (!xd::online::Decode(st.peerFingerprint, peer)) refuse.push_back("This room needs a newer version of the game.");
      else {
        const xd::online::Verdict forGuest = xd::online::Judge(sGroup.mine, sGroup.rules, peer.caps, true);
        refuse = forGuest.refuse;
        if (refuse.empty() && sGroup.board.Here() >= sGroup.rules.group) refuse.push_back("This room is full (" + std::to_string(sGroup.rules.group) + " people).");
      }
      if (!refuse.empty()) {
        int sent = 0;
        for (const std::string& r : refuse) if (sent++ < 3) sGroup.door->send(xd::online::Msg("REFUSE", r), true);
        sGroup.doorRefused = true;
        sGroup.doorSince = std::chrono::steady_clock::now();
        GNote("door: someone can't come in: " + refuse.front());
      } else if (sGroup.rules.format == xd::online::kCustomFormat) {
        sGroup.door->send(xd::online::Msg("FMT", xd::online::EscapeFormatText(sGroup.rules.customFormat)), true);
      }
    }
    std::vector<uint8_t> m;
    while (sGroup.door && sGroup.door->receive(m)) {
      const std::string line(m.begin(), m.end());
      std::string verb;
      std::vector<std::string> args;
      if (xd::online::SplitLine(line, verb, args) && verb == "GNAME") sGroup.doorName = line.size() > 9 ? line.substr(9) : std::string(), sGroup.doorNamed = true;
      else xd::online::Apply(sGroup.doorPeer, line);
    }
    if (sGroup.doorRefused && std::chrono::steady_clock::now() - sGroup.doorSince > std::chrono::seconds(4)) reopen = true;
    if (!sGroup.doorRefused && (sGroup.doorPeer.declined || sGroup.doorPeer.left)) reopen = true;
    if (!sGroup.doorRefused && sGroup.doorPeer.accepted) {
      const int id = sGroup.board.Join(sGroup.doorNamed ? sGroup.doorName : std::string("Player"));
      sGroup.links[id] = std::move(sGroup.door);
      GNote(MemberName(id) + " came into the room (id " + std::to_string(id) + ")");
      sGroup.note = Fmt(Tr("%s came into the room."), MemberName(id).c_str());
      Broadcast();
      sGroup.doorNo++;
      OpenDoor();
      return;
    }
    if (reopen) {
      sGroup.door->close();
      sGroup.door.reset();
      sGroup.doorNo++;
      OpenDoor();
    }
  }
  std::vector<int> gone;
  for (auto& [id, c] : sGroup.links) {
    if (!c) continue;
    std::vector<uint8_t> m;
    while (c->receive(m)) {
      const std::string line(m.begin(), m.end());
      std::string verb;
      std::vector<std::string> a;
      if (!xd::online::SplitLine(line, verb, a)) continue;
      if (verb == "GCH" && a.size() >= 1) HostChallenge(id, std::atoi(a[0].c_str()));
      else if (verb == "GCA" && a.size() >= 2) HostAnswer(std::atoi(a[0].c_str()), id, a[1] == "1");
      else if (verb == "GRES" && a.size() >= 2) AddReport(id, std::atoi(a[0].c_str()), static_cast<xd::online::Outcome>(std::clamp(std::atoi(a[1].c_str()), 0, 6)));
      else if (verb == "GBACK") MemberBack(id);
      else if (verb == "LEAVE") gone.push_back(id);
    }
    const xdnet::Phase ph = c->status().phase;
    if (ph == xdnet::Phase::Closed || ph == xdnet::Phase::Failed) gone.push_back(id);
  }
  for (int id : gone) {
    if (!sGroup.links.count(id)) continue;
    sGroup.links.erase(id);
    const xd::online::GroupMember* m = sGroup.board.Find(id);
    const int partner = m != nullptr ? m->with : -1;
    MemberBack(id);
    sGroup.board.Leave(id);
    for (auto it = sGroup.asks.begin(); it != sGroup.asks.end();) it = it->first == id || it->second == id ? sGroup.asks.erase(it) : std::next(it);
    if (sGroup.question == id) sGroup.question = -1;
    if (sGroup.waitingFor == id) sGroup.waitingFor = -1;
    (void)partner;
    GNote(MemberName(id) + " left the room");
    sGroup.note = Fmt(Tr("%s left the room."), MemberName(id).c_str());
    Broadcast();
  }
}
void GuestTick() {
  if (!sGroup.link) return;
  std::vector<uint8_t> m;
  while (sGroup.link && sGroup.link->receive(m)) {
    const std::string line(m.begin(), m.end());
    std::string verb;
    std::vector<std::string> a;
    if (!xd::online::SplitLine(line, verb, a)) continue;
    if (verb == "GR") {
      int you = -1;
      xd::online::Group b;
      if (xd::online::ParseGroupBoard(line.substr(6), you, b)) { sGroup.board = b, sGroup.me = you; GNote("board: " + xd::online::BoardText(b)); }
    } else if (verb == "GCQ" && !a.empty()) {
      sGroup.question = std::atoi(a[0].c_str());
      GNote(MemberName(sGroup.question) + " challenges this player");
    } else if (verb == "GCR" && a.size() >= 2) {
      const int who = std::atoi(a[0].c_str());
      sGroup.note = Fmt(Tr("%s can't battle now or said no."), MemberName(who).c_str());
      sGroup.waitingFor = -1;
    } else if (verb == "GGO" && a.size() >= 3) {
      EnterPair(a[0], a[1] == "1", std::atoi(a[2].c_str()));
    } else if (verb == "LEAVE") {
      sGroup.link->close();
    }
  }
  const xdnet::Phase ph = sGroup.link ? sGroup.link->status().phase : xdnet::Phase::Closed;
  if (ph == xdnet::Phase::Closed || ph == xdnet::Phase::Failed) {
    const bool showing = L.step == Step::Group;
    LeaveGroup("the host closed the room");
    if (showing) { L.message = Tr("The host closed the room."); L.step = Step::Message; }
  }
}
void GroupReport(xd::online::Outcome o) {
  if (!GroupInPair()) return;
  if (sGroup.host) AddReport(0, sGroup.pairWith, o);
  else if (sGroup.link) sGroup.link->send(xd::online::Msg("GRES", std::to_string(sGroup.pairWith) + " " + std::to_string(static_cast<int>(o))), true);
  GNote("reported the battle with " + MemberName(sGroup.pairWith) + ": " + xd::online::OutcomeText(o));
}
void PairOver() {
  if (!GroupInPair()) return;
  GNote("the battle with " + MemberName(sGroup.pairWith) + " is over: back in the room");
  sGroup.inPair = false;
  if (sGroup.host) MemberBack(0);
  else if (sGroup.link) sGroup.link->send(xd::online::Msg("GBACK"), true);
  sGroup.pairWith = -1;
  sGroup.note = Tr("Back in the room.");
}
bool GroupReset() {
  if (!sGroup.on) return false;
  L.conn.reset();
  L.peer = Peer();
  L.judged = L.iAccepted = L.iReady = false;
  L.picked.clear(), L.chosenSpecies.clear();
  L.rules = sGroup.rules;
  L.code = sGroup.code;
  L.host = sGroup.host;
  PairOver();
  L.step = Step::Group;
  return true;
}
void GroupOpened() {
  if (!sGroup.on) return;
  sGroup.wantPage = false;
  L.rules = sGroup.rules;
  L.code = sGroup.code;
  L.host = sGroup.host;
  L.mine = sGroup.mine;
  L.step = Step::Group;
}

void WatchPair(const std::string& code);
void GroupTick() {
  if (!sGroup.on) return;
  if (sGroup.host) HostTick(); else GuestTick();
  if (!sGroup.on) return;
  if (sGroup.inPair && L.started && xd::online::LobbyLink() == nullptr && !xd::online::InFight()) {
    L.started = false;
    PairOver();
    sGroup.wantPage = true;
  }
  if (sGroup.inPair && !sGroup.pairHost && L.step == Step::JoinView && L.judged && !L.iAccepted) {
    const bool waiting = L.rules.format == xd::online::kCustomFormat && L.rules.customFormat.empty();
    if (!waiting && L.verdict.Ok() && !L.verdict.NeedsRestart()) {
      L.iAccepted = true;
      Send(xd::online::Msg("ACCEPT"));
      L.step = Step::Team;
      L.cursor = L.listTop = 0;
      GNote("pair link: the room's rules, accepted");
    } else if (!waiting) {
      GNote("pair link: this PC can't play the pair's room (" + (L.verdict.refuse.empty() ? std::string("restart needed") : L.verdict.refuse.front()) + ")");
      Send(xd::online::Msg("DECLINE"));
      GroupReset();
    }
  }
  if (std::getenv("XD_GROUP_TEST_AUTO") != nullptr && sGroup.inPair && PortMenu_Active()) {
    if (L.step == Step::Team && L.rules.team == "preset") { Send(xd::online::Msg("TEAM", "0")); L.step = Step::Ready, L.cursor = 0; GNote("test: preset teams"); }
    else if (L.step == Step::Ready && !L.iReady) {
      L.iReady = true;
      if (L.host) L.myNonce = xd::online::NewNonce();
      char nb[16];
      std::snprintf(nb, sizeof nb, "%x", static_cast<unsigned>(L.host ? L.myNonce : 0u));
      Send(xd::online::Msg("READY", L.host ? std::string(nb) : std::string()));
      GNote("test: ready");
    }
  }
  if (!sGroup.inPair && L.step == Step::Group) {
    if (const char* t = std::getenv("XD_GROUP_TEST_ACCEPT"); t != nullptr && sGroup.question >= 0) {
      const int from = sGroup.question;
      sGroup.question = -1;
      GNote("test: yes to " + MemberName(from));
      if (sGroup.host) HostAnswer(from, 0, true);
      else sGroup.link->send(xd::online::Msg("GCA", std::to_string(from) + " 1"), true);
    }
    if (const char* t = std::getenv("XD_GROUP_TEST_CHALLENGE"); t != nullptr && !sGroup.testChallenged && sGroup.waitingFor < 0) {
      for (const xd::online::GroupMember& m : sGroup.board.members) {
        if (m.name != t || m.id == sGroup.me || !sGroup.board.Free(m.id) || !sGroup.board.Free(sGroup.me)) continue;
        sGroup.testChallenged = true;
        sGroup.waitingFor = m.id;
        GNote("test: challenge " + m.name);
        if (sGroup.host) HostChallenge(0, m.id); else sGroup.link->send(xd::online::Msg("GCH", std::to_string(m.id)), true);
      }
    }
    if (const char* tw = std::getenv("XD_GROUP_TEST_WATCH"); tw != nullptr && sGroup.question < 0 && PortMenu_Active()) {
      static int seen = 0;
      for (const xd::online::GroupMember& m : sGroup.board.members) {
        if (m.id == sGroup.me || !m.here || m.with < 0 || m.watch.empty()) continue;
        if (++seen < std::max(1, std::atoi(tw))) break;
        GNote("test: watch " + m.name + "'s battle");
        WatchPair(m.watch);
        return;
      }
    }
  }
}
bool GroupResumeDue(const WinWorkLayout* w) {
  if (!sGroup.on || !sGroup.wantPage) return false;
  return w != nullptr && IsTitleMenu(w) && w->state == 2 && w->pad_a4 == 0 && !PortMenu_Active() && !PortMenu_Pending();
}

struct GroupRow { int id = -1; std::string label, value; bool you = false, grey = false; };
std::vector<GroupRow> GroupRows() {
  std::vector<GroupRow> v;
  for (const xd::online::GroupMember& m : sGroup.board.members) {
    if (!m.here) continue;
    GroupRow r;
    r.id = m.id;
    r.you = m.id == sGroup.me;
    r.label = m.name + (r.you ? std::string(" ") + Tr("(you)") : m.id == 0 ? std::string(" ") + Tr("(host)") : std::string());
    std::string st = std::to_string(m.record.wins) + "-" + std::to_string(m.record.losses) + (m.record.draws > 0 ? "-" + std::to_string(m.record.draws) : std::string());
    if (m.with >= 0) st += "  " + Fmt(Tr("battling %s"), MemberName(m.with).c_str());
    r.value = st;
    r.grey = m.with >= 0 && m.watch.empty();
    v.push_back(r);
  }
  for (const xd::online::GroupMember& m : sGroup.board.members) {
    if (m.here) continue;
    GroupRow r;
    r.id = m.id;
    r.label = m.name;
    r.value = std::to_string(m.record.wins) + "-" + std::to_string(m.record.losses) + "  " + Tr("(left)");
    r.grey = true;
    v.push_back(r);
  }
  GroupRow leave;
  leave.label = Tr("Leave the room");
  v.push_back(leave);
  return v;
}
std::string GroupLine() {
  if (sGroup.question >= 0) return Fmt(Tr("%s challenges you! A: battle   B: no"), MemberName(sGroup.question).c_str());
  if (sGroup.waitingFor >= 0) return Fmt(Tr("Waiting for %s to answer..."), MemberName(sGroup.waitingFor).c_str());
  return sGroup.note;
}
void WatchPair(const std::string& code) {
#ifdef _WIN32
  _putenv_s("XD_SPECTATE", code.c_str());
  _putenv_s("XD_SPECTATE_FROM_LOBBY", "1");
#else
  setenv("XD_SPECTATE", code.c_str(), 1);
  setenv("XD_SPECTATE_FROM_LOBBY", "1", 1);
#endif
  if (std::getenv("XD_GROUP_TEST_WATCH") != nullptr) {
    for (const char* k : {"XD_ONLINE_CODE", "XD_ONLINE_RULES", "XD_MENU_SCRIPT", "XD_MENU_SCRIPT_PAGE", "XD_GROUP_TEST_WATCH", "XD_ONLINE_PASTE"}) {
#ifdef _WIN32
      _putenv_s(k, "");
#else
      unsetenv(k);
#endif
    }
  }
  LeaveGroup("watching a battle (come back with the room's code)");
  xd::pt::RestartNow("watching a battle of the room");
}
bool StepGroup(ImDrawList* dl, const Screen& sc, const PortMenuInput* in) {
  if (!sGroup.on) { L.step = Step::Menu; return true; }
  const std::vector<GroupRow> rows = GroupRows();
  const int n = static_cast<int>(rows.size());
  sGroup.cursor = std::clamp(sGroup.cursor, 0, n - 1);
  if (sGroup.question >= 0) {
    const int from = sGroup.question;
    if (in->pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) {
      const bool yes = (in->pressed & PAD_BUTTON_A) != 0;
      sGroup.question = -1;
      GNote(std::string(yes ? "yes" : "no") + " to " + MemberName(from) + "'s challenge");
      if (sGroup.host) HostAnswer(from, 0, yes);
      else if (sGroup.link) sGroup.link->send(xd::online::Msg("GCA", std::to_string(from) + (yes ? " 1" : " 0")), true);
      PlayMenuSound(kTitleMenu, yes ? kSoundChoose : kSoundBack);
    }
  } else {
    if (in->repeat & PAD_BUTTON_UP) sGroup.cursor = (sGroup.cursor + n - 1) % n, PlayMenuSound(kTitleMenu, kSoundMove);
    if (in->repeat & PAD_BUTTON_DOWN) sGroup.cursor = (sGroup.cursor + 1) % n, PlayMenuSound(kTitleMenu, kSoundMove);
    if (in->pressed & PAD_BUTTON_B) sGroup.cursor = n - 1, PlayMenuSound(kTitleMenu, kSoundMove);
    if (in->pressed & PAD_BUTTON_A) {
      const GroupRow& r = rows[static_cast<size_t>(sGroup.cursor)];
      const xd::online::GroupMember* m = r.id >= 0 ? sGroup.board.Find(r.id) : nullptr;
      if (r.id < 0) {
        PlayMenuSound(kTitleMenu, kSoundBack);
        LeaveGroup("left by the player");
        L.conn.reset();
        L.step = Step::Menu;
        return true;
      }
      if (m == nullptr || r.you || !m->here) PlayMenuSound(kTitleMenu, 4);
      else if (m->with >= 0 && !m->watch.empty()) { PlayMenuSound(kTitleMenu, kSoundChoose); WatchPair(m->watch); return false; }
      else if (m->with >= 0) { sGroup.note = Fmt(Tr("%s is battling. This room does not allow watchers."), m->name.c_str()); PlayMenuSound(kTitleMenu, 4); }
      else if (sGroup.waitingFor >= 0) PlayMenuSound(kTitleMenu, 4);
      else {
        sGroup.waitingFor = m->id;
        GNote("challenge " + m->name);
        if (sGroup.host) HostChallenge(0, m->id); else if (sGroup.link) sGroup.link->send(xd::online::Msg("GCH", std::to_string(m->id)), true);
        PlayMenuSound(kTitleMenu, kSoundChoose);
      }
    }
  }
  if (dl == nullptr) return true;
  Title(dl, sc, Fmt(Tr("ROOM %s"), xdnet::formatRoomCode(sGroup.code).c_str()).c_str());
  float y = 80.f;
  for (int i = 0; i < n; i++) {
    const GroupRow& r = rows[static_cast<size_t>(i)];
    const bool sel = i == sGroup.cursor;
    kit::Text(dl, sc, 70.f, y, r.label, r.grey ? kit::kDim : sel ? kit::kGold : kit::kText, 0.8f, 260.f);
    kit::Text(dl, sc, 340.f, y, r.value, r.grey ? kit::kDim : kit::kText, 0.72f, 250.f);
    y += 26.f;
  }
  kit::Para(dl, sc, 62.f, 360.f, 510.f, GroupLine(), sGroup.question >= 0 ? kit::kGold : kit::kText, 0.7f, 18.f, 3);
  Hint(dl, sc, Tr("A: challenge / watch   B: to Leave"));
  return true;
}

}
