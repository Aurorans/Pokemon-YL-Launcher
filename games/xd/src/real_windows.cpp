#include "xd_font_extra.h"
#include "xd_real_windows.h"
#include "xd_test_run.h"

#include <dolphin/pad.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <memory>

extern "C" {
int32_t winMsgOpenField(void* msg, bool a, bool b);
void winMsgCloseField(bool wait);
int32_t winMsgOpen(int8_t type, void* msg, bool a, bool b);
void winMsgClose(bool wait);
int32_t winMsgCheck(void);
uint32_t menuSubOpenSelect2(uint8_t selection, int32_t* ids, int32_t n, int32_t x, int32_t y, int32_t cursor, int32_t rows, uint8_t a7);
int8_t menuSubOpenYesNo(uint8_t type, int16_t x, int16_t y, int32_t initial);
int8_t menuSubOpenYesNoField(void);
uint32_t GSmsgGetRect(uint32_t key);
uint16_t* GSmsgGetGSchar(uint32_t key);
void GSthreadSwitch(void);
void* GSthreadGetCurrentThread(void);
void* GSthreadCreate(uint8_t affinity, uint32_t group, uint32_t stackSize, uint8_t usesFPU, uint8_t autoStart, void* entry);
void GSthreadSetName(void* thread, const char* name);
bool GSthreadIsRunning(void* thread);
int32_t GSfloorGetCurrentFloorGroupID(void);
uint32_t GSfloorGetCurrent(void);
bool GSfloorIsFloorPushed(void);
int32_t floorGetFloorState(void);
int32_t fightIsFight(void);
int32_t windowGetActiveID(void);
void* windowSearchID(int32_t id);
int32_t heroMoveGetLeader(void);
void heroMoveGetResID(uint32_t* group, uint32_t* id, int32_t member);
bool peopleCheckFlag(uint32_t group, uint32_t id, uint32_t flags);
void heroMoveInitEvent(void);
void heroMoveTermEvent(void);
void heroMoveSetColision(uint8_t enable);
uint32_t PortVI_GetFlipCount(void);
void PortInput_SetReplayTestOverlay(void (*overlay)(PADStatus* status));
bool PortXD_LandingCoverActive(void);
void PADSetVirtualStatus(uint32_t port, const PADStatus* status);
void PADClearVirtualStatus(uint32_t port);
extern void* floordata;
}

namespace xd::realwin {
namespace {

constexpr uint32_t kBank = 0x7D0u << 20;
constexpr uint32_t kText = 0xFF600, kMeasure = 0xFF601;
constexpr uint32_t kRow = 0xFF610;
constexpr int kRows = 8;
constexpr size_t kTextRoom = 1000, kMeasureRoom = 200, kRowRoom = 64;
constexpr uint8_t kCR = 0x00, kKeyEnd = 0x02, kKeyWait = 0x03;
bool sMade = false;
enum class Phase { Idle, Text, Box };
Phase sPhase = Phase::Idle;

bool SwitchOn() {
  static const bool on = [] { const char* e = std::getenv("XD_REALWIN"); return e == nullptr || std::strcmp(e, "0") != 0; }();
  return on;
}
int LineWidth(Win w) {
  static const int field = [] { const char* e = std::getenv("XD_TALK_LINE_W"); return e != nullptr ? std::atoi(e) : 470; }();
  static const int menu = [] { const char* e = std::getenv("XD_REALWIN_MENU_W"); return e != nullptr ? std::atoi(e) : 440; }();
  return w == Win::Field ? field : menu;
}
int LinesPerWindow(Win w) {
  static const int menu = [] { const char* e = std::getenv("XD_REALWIN_MENU_LINES"); return e != nullptr ? std::atoi(e) : 3; }();
  return w == Win::Field ? 2 : menu;
}

struct Bytes {
  std::vector<uint8_t> b;
  void Char(uint16_t c) { uint8_t t[2]; std::memcpy(t, &c, 2); b.push_back(t[0]), b.push_back(t[1]); }
  void Code(uint8_t c) { Char(0xFFFF), b.push_back(c); }
  void Text(const std::string& s) {
    for (size_t i = 0; i < s.size();) {
      const unsigned char c = static_cast<unsigned char>(s[i]);
      if (c < 0x80) Char(xd::fontx::GameChar(c)), i++;
      else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) Char(xd::fontx::GameChar(static_cast<uint32_t>((c & 0x1F) << 6 | (s[i + 1] & 0x3F)))), i += 2;
      else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) Char(xd::fontx::GameChar(static_cast<uint32_t>((c & 0x0F) << 12 | (s[i + 1] & 0x3F) << 6 | (s[i + 2] & 0x3F)))), i += 3;
      else i++;
    }
  }
};

bool Write(uint32_t id, size_t room, Bytes bytes) {
  bytes.Char(0);
  uint16_t* at = GSmsgGetGSchar(kBank | id);
  if (at == nullptr) return false;
  static std::map<uint32_t, size_t> sRoomOf;
  auto it = sRoomOf.find(id);
  if (it == sRoomOf.end()) {
    size_t have = 0;
    while (have < room && at[have] != 0) have++;
    it = sRoomOf.emplace(id, have + 1).first;
  }
  if (bytes.b.size() > it->second * 2) return false;
  std::memcpy(at, bytes.b.data(), bytes.b.size());
  return true;
}
int Measure(const std::string& line) {
  Bytes b;
  b.Text(line);
  if (!Write(kMeasure, kMeasureRoom, b)) return 1 << 20;
  return static_cast<int>(GSmsgGetRect(kBank | kMeasure) >> 16);
}
std::vector<std::string> Lines(Win win, const std::string& text) {
  std::vector<std::string> out;
  std::string line, word;
  const auto flush_word = [&] {
    if (word.empty()) return;
    const std::string tryLine = line.empty() ? word : line + " " + word;
    if (!line.empty() && Measure(tryLine) > LineWidth(win)) out.push_back(line), line = word;
    else line = tryLine;
    word.clear();
  };
  for (const char c : text) {
    if (c == ' ') flush_word();
    else if (c == '\n') flush_word(), out.push_back(line), line.clear();
    else word += c;
  }
  flush_word();
  if (!line.empty()) out.push_back(line);
  return out;
}

void Dump() {
  static bool done = false;
  const char* e = std::getenv("XD_REALWIN_DUMP");
  if (done || e == nullptr) return;
  done = true;
  int shown = 0;
  for (const char* p = e; *p != 0 && shown < 40;) {
    uint32_t id = static_cast<uint32_t>(std::strtoul(p, const_cast<char**>(&p), 0)), last = id;
    if (*p == '-') p++, last = static_cast<uint32_t>(std::strtoul(p, const_cast<char**>(&p), 0));
    if (*p == ',') p++;
    for (; id <= last && shown < 40; id++) {
      const uint16_t* t = GSmsgGetGSchar(id);
      if (t == nullptr) continue;
      shown++;
      std::string s;
      const uint8_t* at = reinterpret_cast<const uint8_t*>(t);
      for (size_t i = 0; i < 600;) {
        uint16_t c;
        std::memcpy(&c, at + i, 2);
        i += 2;
        if (c == 0) break;
        if (c == 0xFFFF) {
          const uint8_t code = at[i++];
          char hex[16];
          if (code == 0x07 || code == 0x54 || code == 0x09) std::snprintf(hex, sizeof hex, "{%02X %02X}", code, at[i]), i++;
          else std::snprintf(hex, sizeof hex, "{%02X}", code);
          s += hex;
          continue;
        }
        s += c >= 0x20 && c < 0x7F ? static_cast<char>(c) : '?';
      }
      const uint32_t r = GSmsgGetRect(id);
      std::fprintf(stderr, "[real windows] text 0x%X (rect %u x %u): %s\n", id, r >> 16, r & 0xFFFF, s.c_str());
    }
  }
}

bool WriteMessage(Win win, const std::string& text, bool end, size_t* lineCount) {
  Dump();
  Bytes msg;
  msg.Code(0x07), msg.b.push_back(0x00);
  const size_t per = static_cast<size_t>(std::max(1, LinesPerWindow(win)));
  size_t total = 0;
  for (size_t from = 0; from <= text.size();) {
    size_t to = text.find('\f', from);
    if (to == std::string::npos) to = text.size();
    const std::vector<std::string> lines = Lines(win, text.substr(from, to - from));
    for (size_t i = 0; i < lines.size(); i++) {
      if (total != 0) msg.Code(i % per == 0 ? kKeyWait : kCR);
      msg.Text(lines[i]);
      total++;
    }
    from = to + 1;
  }
  if (total == 0) return false;

  if (end) msg.Code(kKeyEnd);
  if (lineCount != nullptr) *lineCount = total;
  return Write(kText, kTextRoom, msg);
}
void* MsgId() { return reinterpret_cast<void*>(static_cast<uintptr_t>(kBank | kText)); }

void Open(Win win, bool stay) {
  if (win == Win::Field) {
    winMsgOpenField(MsgId(), true, stay);
    while (winMsgCheck() == 1) GSthreadSwitch();
  } else {
    winMsgOpen(2, MsgId(), true, stay);
  }
}
void Close(Win win) {
  if (win == Win::Field) winMsgCloseField(true);
  else winMsgClose(true);
}

struct Job {
  std::string name;
  std::function<bool()> when;
  std::function<void()> job;
  bool held = false;
  bool retry = false;
  bool finished = false;
  uint32_t queuedAt = 0;
};
std::deque<Job> sJobs;
std::unique_ptr<Job> sRunning;
void* sThread = nullptr;
uint32_t sStartFrame = 0;
bool sDone = true;
bool sHeroHeld = false;
int sCalmFrames = 0;

void JobThread() {
  if (sRunning) {
    std::fprintf(stderr, "[real windows] %s: up (game frame %u)\n", sRunning->name.c_str(), PortVI_GetFlipCount());
    sRunning->job();
    sRunning->finished = true;
    if (sHeroHeld) HoldHero(false);
    std::fprintf(stderr, "[real windows] %s: done (game frame %u)\n", sRunning->name.c_str(), PortVI_GetFlipCount());
  }
  sDone = true;
}

}

bool Ready() { return sMade && SwitchOn(); }

bool Say(Win win, const std::string& text) {
  if (!Ready() || GSthreadGetCurrentThread() == nullptr) return false;
  size_t n = 0;
  if (!WriteMessage(win, text, true, &n)) return false;
  std::fprintf(stderr, "[real windows] message, %zu line(s): \"%.48s...\"\n", n, text.c_str());
  sPhase = Phase::Text;
  Open(win, false);
  Close(win);
  sPhase = Phase::Idle;
  return true;
}

int YesNo(Win win, const std::string& text, bool startOnNo, bool low) {
  if (!Ready() || GSthreadGetCurrentThread() == nullptr) return -1;
  size_t n = 0;
  if (!WriteMessage(win, text, false, &n)) return -1;
  std::fprintf(stderr, "[real windows] question (YES / NO), %zu line(s): \"%.48s...\"\n", n, text.c_str());
  sPhase = Phase::Text;
  Open(win, true);
  sPhase = Phase::Box;
  const int8_t r = win == Win::Field ? menuSubOpenYesNoField()
                  : low             ? menuSubOpenYesNo(0, 0x1C2, 0xC0, startOnNo ? 1 : 0)
                                    : menuSubOpenYesNo(0, 0x3C, 0xA6, startOnNo ? 1 : 0);
  Close(win);
  sPhase = Phase::Idle;
  std::fprintf(stderr, "[real windows] answered %s (game frame %u)\n", r == 0 ? "YES" : "NO", PortVI_GetFlipCount());
  return r == 0 ? 0 : 1;
}

int Choose(Win win, const std::string& text, const std::vector<std::string>& rows, int start, bool cancel, bool low) {
  const int n = static_cast<int>(rows.size());
  if (!Ready() || GSthreadGetCurrentThread() == nullptr || n == 0 || n > kRows) return -1;
  std::vector<int32_t> ids(static_cast<size_t>(n));
  for (int i = 0; i < n; i++) {
    Bytes c;
    c.Text(rows[static_cast<size_t>(i)]);
    if (!Write(kRow + static_cast<uint32_t>(i), kRowRoom, c)) return -1;
    ids[static_cast<size_t>(i)] = static_cast<int32_t>(kBank | (kRow + static_cast<uint32_t>(i)));
  }
  int widest = 0;
  for (const std::string& row : rows) widest = std::max(widest, Measure(row));
  size_t lines = 0;
  if (!WriteMessage(win, text, false, &lines)) return -1;
  std::fprintf(stderr, "[real windows] question with %d row(s), %zu line(s): \"%.48s...\"\n", n, lines, text.c_str());
  sPhase = Phase::Text;
  Open(win, true);
  sPhase = Phase::Box;
  int x = win == Win::Field ? 50 : 0x3C, y = win == Win::Field ? 145 : 0xA6 - 37 * std::max(0, n - 2);
  if (low && win == Win::Menu) {
    const int width = widest + 87, height = 37 * n + 6;
    x = std::max(0x3C, 0x1C2 + 158 - width + 25);
    y = 296 - height + 15;
  }
  int answer = -1;
  for (;;) {
    const int32_t r = static_cast<int32_t>(menuSubOpenSelect2(0, ids.data(), n, x, y, start, n, 1));
    std::fprintf(stderr, "[real windows] choice box answered %d of %d (game frame %u)\n", r, n, PortVI_GetFlipCount());
    if (r >= 0 && r < n) { answer = r; break; }
    if (cancel) { answer = -2; break; }
  }
  Close(win);
  sPhase = Phase::Idle;
  return answer;
}

void TestPress(uint16_t& buttons) {
  static const char* keys = std::getenv("XD_REALWIN_KEYS");
  if (keys == nullptr || sPhase == Phase::Idle || !xd::TestRun()) return;
  static uint32_t phaseFrom = 0;
  static Phase last = Phase::Idle;
  static size_t at = 0;
  static uint16_t pressing = 0;
  const uint32_t now = PortVI_GetFlipCount();
  if (sPhase != last) last = sPhase, phaseFrom = now;
  const uint32_t t = now - phaseFrom;
  if (t < 20) return;
  const uint32_t step = (t - 20) % 24;
  static uint32_t stepFrame = 0xFFFFFFFFu;
  if (step == 0 && now != stepFrame) {
    stepFrame = now;
    pressing = 0x0100;
    if (sPhase == Phase::Box) {
      std::string k;
      while (keys[at] != 0 && keys[at] != ',') k += keys[at++];
      if (keys[at] == ',') at++;
      pressing = k == "b" ? 0x0200 : k == "up" ? 0x0008 : k == "down" ? 0x0004 : 0x0100;
      std::fprintf(stderr, "[real windows] test press %s at the box (game frame %u)\n", k.empty() ? "a" : k.c_str(), now);
    }
  }
  if (step < 4) buttons = static_cast<uint16_t>(buttons | pressing);
  static uint32_t logged = 0, loggedFrame = 0xFFFFFFFFu;
  if (step == 0 && sPhase == Phase::Text && now != loggedFrame && logged++ < 40 && (loggedFrame = now, true)) std::fprintf(stderr, "[real windows] test press a (words, game frame %u)\n", now);
}

void Queue(const char* name, std::function<bool()> when, std::function<void()> job, bool held) {
  Job j{name, std::move(when), std::move(job), held};
  j.queuedAt = PortVI_GetFlipCount();
  sJobs.push_back(std::move(j));
}
bool Busy() { return !sJobs.empty() || !sDone; }
bool SwallowInput() {
  return !sJobs.empty() && sJobs.front().held && sDone && PortVI_GetFlipCount() - sJobs.front().queuedAt < 30;
}

namespace {
void ReplayOverlay(PADStatus* status) {
  if (sPhase == Phase::Idle) return;
  if (status[0].err != PAD_ERR_NONE) {
    status[0] = PADStatus{};
    status[0].err = PAD_ERR_NONE;
  }
  TestPress(status[0].button);
}
}

void Frame() {
  static bool overlaySet = false;
  if (!overlaySet) {
    overlaySet = true;
    if (std::getenv("XD_REALWIN_KEYS") != nullptr && xd::TestRun()) {
      PortInput_SetReplayTestOverlay(&ReplayOverlay);
      std::fprintf(stderr, "[real windows] test presses on (XD_REALWIN_KEYS)\n");
    }
  }
  const uint32_t frame = PortVI_GetFlipCount();
  if (overlaySet && std::getenv("XD_REALWIN_KEYS") != nullptr && std::getenv("XD_REPLAY") == nullptr && xd::TestRun()) {
    static bool mine = false;
    uint16_t b = 0;
    TestPress(b);
    if (b != 0) {
      PADStatus st{};
      st.button = b;
      st.err = PAD_ERR_NONE;
      PADSetVirtualStatus(0, &st);
      mine = true;
    } else if (mine) {
      PADClearVirtualStatus(0);
      mine = false;
    }
  }
  if (!sDone && sThread != nullptr && frame > sStartFrame + 1 && !GSthreadIsRunning(sThread)) {
    std::fprintf(stderr, "[real windows] %s: its task ended early (a map change?)\n", sRunning ? sRunning->name.c_str() : "?");
    if (sHeroHeld) HoldHero(false);
    sDone = true;
    if (sRunning && sRunning->retry && !sRunning->finished) {
      std::fprintf(stderr, "[real windows] %s: asked again when the screen is right\n", sRunning->name.c_str());
      sJobs.push_front(std::move(*sRunning));
    }
    sRunning.reset();
  }
  sCalmFrames = FieldCalm() ? sCalmFrames + 1 : 0;
  if (!sDone || sJobs.empty() || GSthreadGetCurrentThread() != nullptr) return;
  if (sJobs.front().when && !sJobs.front().when()) return;
  sRunning = std::make_unique<Job>(std::move(sJobs.front()));
  sJobs.pop_front();
  sDone = false;
  sStartFrame = frame;
  sThread = GSthreadCreate(1, static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), 0x10000, 1, 1, reinterpret_cast<void*>(&JobThread));
  if (sThread == nullptr) {
    std::fprintf(stderr, "[real windows] %s: the game has no free task for it, dropped\n", sRunning->name.c_str());
    sDone = true;
    return;
  }
  GSthreadSetName(sThread, "realWindows(port)");
}

bool FieldCalm() {
  if (floordata == nullptr || GSfloorGetCurrent() == 0 || fightIsFight() != 0 || GSfloorIsFloorPushed()) return false;
  if (PortXD_LandingCoverActive()) return false;
  const int32_t state = floorGetFloorState();
  if (state == 2 || state == 6) return false;
  if (windowSearchID(windowGetActiveID()) != nullptr) return false;
  uint32_t group = 0, id = 0;
  heroMoveGetResID(&group, &id, heroMoveGetLeader());
  return !peopleCheckFlag(group, id, 0x80000000u);
}

void HoldHero(bool on) {
  if (on == sHeroHeld) return;
  sHeroHeld = on;
  if (on) {
    heroMoveInitEvent();
    heroMoveSetColision(1);
    GSthreadSwitch();
  } else {
    heroMoveTermEvent();
  }
}

namespace {
enum class Where { None, Menu, Field };
Where RuleWhere() {
  void* active = windowSearchID(windowGetActiveID());
  if (fightIsFight() != 0) {
    return active != nullptr && (active == windowSearchID(0x2C) || active == windowSearchID(0x2D)) ? Where::Menu : Where::None;
  }
  if (active != nullptr) {
    for (const int32_t m : {0x52, 0x53, 0x33, 0x34, 0x14, 0x2A, 0xB6, 0x29}) {
      if (windowSearchID(m) != nullptr) return Where::None;
    }
    return Where::Menu;
  }
  return FieldCalm() && sCalmFrames >= 30 ? Where::Field : Where::None;
}
void ShowRuleHere(Where where, const std::string& text) {
  if (where == Where::Field) {
    HoldHero(true);
    Say(Win::Field, text);
    HoldHero(false);
  } else {
    Say(Win::Menu, text);
  }
}
}

int Rule(const std::string& text) {
  if (!Ready()) return -1;
  const Where where = RuleWhere();
  if (where == Where::None) return 0;
  Queue("rule message", [] { return RuleWhere() != Where::None; }, [text] {
    const Where now = RuleWhere();
    if (now == Where::None) {
      Queue("rule message", [] { return RuleWhere() != Where::None; }, [text] { ShowRuleHere(Where::Field, text); });
      std::rotate(sJobs.rbegin(), sJobs.rbegin() + 1, sJobs.rend());
      return;
    }
    ShowRuleHere(now, text);
  }, where == Where::Menu);
  sJobs.back().retry = true;
  return 1;
}

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& out) {
  out.emplace_back(kBank | kText, std::string(kTextRoom - 1, ' '));
  out.emplace_back(kBank | kMeasure, std::string(kMeasureRoom - 1, ' '));
  for (int i = 0; i < kRows; i++) out.emplace_back(kBank | (kRow + static_cast<uint32_t>(i)), std::string(kRowRoom - 1, ' '));
  sMade = true;
}

}

extern "C" void PortXD_RealWinFrame(void) { xd::realwin::Frame(); }
