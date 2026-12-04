#include "gsthread_port.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <excpt.h>
#include <port_seh.h>
#else
#include <dlfcn.h>
#include <port_win_compat.h>
static void* GetCurrentFiber() { return nullptr; }
#endif

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <string>
#include <vector>

extern "C" uint32_t PortVI_GetFlipCount(void);
extern "C" void PortCrash_DescribeAddress(const void* address, char* out, size_t outSize);
extern "C" void* GSthreadGetCurrentThread(void);
extern "C" void GSthreadSwitch(void);
extern "C" void PortInput_LastInputFrames(uint32_t* lastChange, uint32_t* lastPoll);
extern "C" int PortXD_ReportMap(char* out, int size);
extern "C" uint8_t fightIsFight(void);
extern "C" void* fightFloorBiosGetFightFloorPtr(void);
extern "C" int8_t fadeCheck(bool wait);
extern "C" uint32_t fadeGetType(void);
extern "C" uint32_t GSmsgDebugState(char* out, uint32_t size);
extern "C" uint32_t tigaDebugState(char* out, uint32_t size);
extern "C" uint32_t PortXD_NoDebugState(char* out, uint32_t size) {
  std::snprintf(out, size, "(not in this decomp snapshot yet)");
  return 0;
}
#ifdef _MSC_VER
#pragma comment(linker, "/alternatename:GSmsgDebugState=PortXD_NoDebugState")
#pragma comment(linker, "/alternatename:tigaDebugState=PortXD_NoDebugState")
#endif

extern "C" void GSthreadBlock(void* thread);
extern "C" void PortXD_SoftLockWait(void);

namespace {

constexpr size_t kMaxFrames = 32;
constexpr size_t kMaxRecords = 48;

struct Record {
  volatile uint32_t seq = 0;
  void* task = nullptr;
  uint32_t frame = 0;
  uint32_t switches = 0;
  uint16_t depth = 0;
  void* calls[kMaxFrames];
};
Record sRecords[kMaxRecords];
size_t sRecordCount = 0;

struct GSthreadView {
  void* prev;
  void* next;
  uint8_t active, blocked, sleeping, affinity;
  uint32_t group;
  uint32_t stackSize;
  uint8_t running, pending, usesFPU, autoStart;
  uint32_t result;
  void* entry;
  void* stack;
  void* ctx;
  int32_t heap;
  uint32_t savedLR;
  char name[0x20];
};

std::vector<uint32_t> sFrames;
size_t sNext = 0;
std::set<void*> sDone;

bool InProgram(const void* address) {
#ifdef _WIN32
  HMODULE module = nullptr;
  return GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            static_cast<LPCWSTR>(address), &module) != 0 &&
         module == GetModuleHandleW(nullptr);
#else
  Dl_info info;
  return dladdr(address, &info) != 0 && info.dli_fname != nullptr;
#endif
}

std::string Where(const void* address) {
  char text[96];
#ifdef _WIN32
  HMODULE module = nullptr;
  if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         static_cast<LPCWSTR>(address), &module)) {
    char path[MAX_PATH] = "?";
    GetModuleFileNameA(module, path, MAX_PATH);
    const char* name = path;
    for (const char* p = path; *p != '\0'; p++) {
      if (*p == '\\' || *p == '/') name = p + 1;
    }
    std::snprintf(text, sizeof text, "%s+0x%llx", name,
                  static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(address) - reinterpret_cast<uintptr_t>(module)));
    return text;
  }
#else
  Dl_info info;
  if (dladdr(address, &info) != 0 && info.dli_fbase != nullptr) {
    const char* name = info.dli_fname != nullptr ? info.dli_fname : "?";
    for (const char* p = name; *p != '\0'; p++) {
      if (*p == '/') name = p + 1;
    }
    std::snprintf(text, sizeof text, "%s+0x%llx", name,
                  static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(address) - reinterpret_cast<uintptr_t>(info.dli_fbase)));
    return text;
  }
#endif
  std::snprintf(text, sizeof text, "0x%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(address)));
  return text;
}

std::string Name(const void* address) {
  char where[512] = "";
  PortCrash_DescribeAddress(address, where, sizeof where);
  if (where[0] == '?' || where[0] == '\0') {
    return "";
  }
  return where;
}

bool ReadView(void* task, GSthreadView* out) {
  if (task == nullptr) return false;
  PORT_SEH_TRY {
    std::memcpy(out, task, sizeof *out);
    return true;
  } PORT_SEH_EXCEPT {
    return false;
  }
}

Record* FindRecord(void* task) {
  for (size_t i = 0; i < sRecordCount; i++) {
    if (sRecords[i].task == task) return &sRecords[i];
  }
  if (sRecordCount < kMaxRecords) {
    sRecords[sRecordCount].task = task;
    return &sRecords[sRecordCount++];
  }
  size_t oldest = 0;
  for (size_t i = 1; i < kMaxRecords; i++) {
    if (sRecords[i].frame < sRecords[oldest].frame) oldest = i;
  }
  sRecords[oldest].task = task;
  sRecords[oldest].switches = 0;
  return &sRecords[oldest];
}

uint32_t sSoftLockFrame = 0;
bool sSoftLockBlock = false;
bool sSoftLockDone = false;

bool sWalkOff = false;
bool sWalkStats = false;
#ifdef __ANDROID__
bool sNoCapture = true;
#else
constexpr bool sNoCapture = false;
#endif
uint64_t sStatSwitches = 0, sStatTicks = 0, sStatTotalSwitches = 0, sStatTotalTicks = 0;
uint32_t sStatLastFrame = 0;

uint64_t StatNow() {
#ifdef _WIN32
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  return static_cast<uint64_t>(t.QuadPart);
#else
  return 0;
#endif
}

void on_switch_out() {
  const uint32_t frame = PortVI_GetFlipCount();
  void* task = GSthreadGetCurrentThread();
  if (!sWalkOff) {
    const uint64_t t0 = sWalkStats ? StatNow() : 0;
    Record* rec = FindRecord(task);
    rec->seq = rec->seq + 1;
    rec->frame = frame;
    rec->switches++;
    rec->depth = sNoCapture ? 0 : RtlCaptureStackBackTrace(1, kMaxFrames, rec->calls, nullptr);
    rec->seq = rec->seq + 1;
    if (sWalkStats) {
      sStatSwitches++;
      sStatTicks += StatNow() - t0;
      if (frame >= sStatLastFrame + 600) {
#ifdef _WIN32
        LARGE_INTEGER hz;
        QueryPerformanceFrequency(&hz);
        const double us = hz.QuadPart != 0 ? 1e6 * static_cast<double>(sStatTicks) / static_cast<double>(hz.QuadPart) : 0;
#else
        const double us = 0;
#endif
        const uint32_t frames = frame - sStatLastFrame;
        sStatTotalSwitches += sStatSwitches;
        sStatTotalTicks += sStatTicks;
        std::fprintf(stderr, "[task walk] frames %u..%u: %llu switches (%.1f a frame), walks %.0f us (%.2f us each, %.1f us a frame)\n",
                     sStatLastFrame, frame, static_cast<unsigned long long>(sStatSwitches),
                     static_cast<double>(sStatSwitches) / frames, us, sStatSwitches != 0 ? us / sStatSwitches : 0.0, us / frames);
        std::fflush(stderr);
        sStatSwitches = 0;
        sStatTicks = 0;
        sStatLastFrame = frame;
      }
    }
  }
  Record* rec = nullptr;
  if (!sWalkOff) rec = FindRecord(task);

  if (sSoftLockFrame != 0 && !sSoftLockDone && frame >= sSoftLockFrame && task != nullptr) {
    sSoftLockDone = true;
    std::fprintf(stderr, "[task stacks] XD_TEST_SOFTLOCK: task %p waits forever from game frame %u%s\n", task, frame,
                 sSoftLockBlock ? " (blocked)" : "");
    std::fflush(stderr);
    if (sSoftLockBlock) GSthreadBlock(task);
    PortXD_SoftLockWait();
  }

  while (sNext < sFrames.size() && sNext + 1 < sFrames.size() && frame >= sFrames[sNext + 1]) {
    sNext++;
    sDone.clear();
  }
  if (sFrames.empty() || sNext >= sFrames.size() || frame < sFrames[sNext]) {
    return;
  }
  if (!sDone.insert(task).second) {
    return;
  }
  std::fprintf(stderr, "[task stacks] frame %u, task %p (fiber %p):\n", frame, task, GetCurrentFiber());
  for (uint16_t i = 0; rec != nullptr && i < rec->depth; i++) {
    char where[512];
    PortCrash_DescribeAddress(rec->calls[i], where, sizeof where);
    std::fprintf(stderr, "    #%-2u %s\n", static_cast<unsigned>(i), where);
  }
  std::fflush(stderr);
}

}

struct PortTasksSnapshot {
  struct Task {
    void* task = nullptr;
    bool viewOk = false;
    GSthreadView view{};
    uint32_t lastFrame = 0, switches = 0;
    bool stackOk = false;
    std::vector<void*> calls;
  };
  uint32_t frame = 0;
  uint32_t lastInputChange = 0, lastPoll = 0;
  std::string facts;
  std::vector<Task> tasks;
  std::string image;
};

namespace {

#ifdef _WIN32
void FillImageLine(char* text, size_t size) {
  const auto* base = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
  text[0] = '\0';
  PORT_SEH_TRY {
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    std::snprintf(text, size, "program image: base 0x%llx, link time stamp 0x%08lX, size 0x%lX (the same build's xd.exe and xd.pdb)",
                  static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(base)),
                  static_cast<unsigned long>(nt->FileHeader.TimeDateStamp), static_cast<unsigned long>(nt->OptionalHeader.SizeOfImage));
  } PORT_SEH_EXCEPT {
    text[0] = '\0';
  }
}
std::string ImageLine() {
  char text[200];
  FillImageLine(text, sizeof text);
  return text;
}
#else
std::string ImageLine() { return ""; }
#endif

bool ReadBattle(int* isFight, int* turn, int* encount) {
  PORT_SEH_TRY {
    *isFight = fightIsFight() != 0;
    *turn = -1;
    *encount = -1;
    if (*isFight) {
      const auto* floor = static_cast<const uint8_t*>(fightFloorBiosGetFightFloorPtr());
      if (floor != nullptr) {
        *turn = *reinterpret_cast<const uint16_t*>(floor + 0x10);
        *encount = *reinterpret_cast<const uint16_t*>(floor + 0x12);
      }
    }
    return true;
  } PORT_SEH_EXCEPT {
    return false;
  }
}

void ReadDebug(uint32_t (*fn)(char*, uint32_t), char* out, uint32_t size) {
  out[0] = '\0';
  PORT_SEH_TRY {
    fn(out, size);
    out[size - 1] = '\0';
  } PORT_SEH_EXCEPT {
    out[0] = '\0';
  }
}

bool ReadFade(int* pending, uint32_t* type) {
  PORT_SEH_TRY {
    *pending = fadeCheck(false);
    *type = fadeGetType();
    return true;
  } PORT_SEH_EXCEPT {
    return false;
  }
}

bool IsSwitchFrame(const void* address, const std::string& name) {
  if (name.find("GSthreadSwitch") != std::string::npos || name.find("SwitchToScheduler") != std::string::npos ||
      name.find("_threadSwitch") != std::string::npos || name.find("on_switch_out") != std::string::npos) {
    return true;
  }
  const auto a = reinterpret_cast<uintptr_t>(address);
  const auto within = [a](const void* fn) {
    const auto f = reinterpret_cast<uintptr_t>(fn);
    return a >= f && a < f + 0x100;
  };
  return within(reinterpret_cast<const void*>(&GSthreadSwitch)) || within(reinterpret_cast<const void*>(&PortGSthread_SwitchToScheduler));
}

}

extern "C" {

PortTasksSnapshot* PortXD_TasksSnapshot(void) {
  auto* s = new PortTasksSnapshot();
  s->frame = PortVI_GetFlipCount();
  PortInput_LastInputFrames(&s->lastInputChange, &s->lastPoll);
  s->image = ImageLine();
  char text[400];
  char map[160] = "";
  if (PortXD_ReportMap(map, sizeof map)) {
    std::snprintf(text, sizeof text, "floor: %s\n", map);
  } else {
    std::snprintf(text, sizeof text, "floor: none (title screen, or between maps)\n");
  }
  s->facts += text;
  int isFight = 0, turn = -1, encount = -1;
  if (ReadBattle(&isFight, &turn, &encount)) {
    if (isFight) {
      std::snprintf(text, sizeof text, "battle: a fight is running (turn counter %d, encounter data id %d)\n", turn, encount);
    } else {
      std::snprintf(text, sizeof text, "battle: no fight running\n");
    }
  } else {
    std::snprintf(text, sizeof text, "battle: (could not be read)\n");
  }
  s->facts += text;
  int pending = 0;
  uint32_t type = 0;
  if (ReadFade(&pending, &type)) {
    std::snprintf(text, sizeof text, "fade: %s (type %u)\n", pending == 1 ? "a screen fade is still running" : "no fade running", type);
  } else {
    std::snprintf(text, sizeof text, "fade: (could not be read)\n");
  }
  s->facts += text;
  char dbg[300];
  ReadDebug(GSmsgDebugState, dbg, sizeof dbg);
  s->facts += std::string("message windows: ") + (dbg[0] != '\0' ? dbg : "(could not be read)") + "\n";
  ReadDebug(tigaDebugState, dbg, sizeof dbg);
  s->facts += std::string("floor script: ") + (dbg[0] != '\0' ? dbg : "(could not be read)") + "\n";
  const uint32_t sinceChange = s->frame >= s->lastInputChange ? s->frame - s->lastInputChange : 0;
  const uint32_t sincePoll = s->frame >= s->lastPoll ? s->frame - s->lastPoll : 0;
  std::snprintf(text, sizeof text,
                "controller: last change of any button or stick at game frame %u (%u frames ago%s); the game last read the controls at frame %u (%u frames ago)\n",
                s->lastInputChange, sinceChange, s->lastInputChange == 0 ? ", never" : "", s->lastPoll, sincePoll);
  s->facts += text;

  const size_t count = sRecordCount;
  for (size_t i = 0; i < count; i++) {
    const Record& r = sRecords[i];
    PortTasksSnapshot::Task t;
    for (int tries = 0; tries < 3; tries++) {
      const uint32_t before = r.seq;
      if ((before & 1) != 0) continue;
      t.task = r.task;
      t.lastFrame = r.frame;
      t.switches = r.switches;
      t.calls.assign(r.calls, r.calls + (std::min<size_t>)(r.depth, kMaxFrames));
      if (r.seq == before) {
        t.stackOk = true;
        break;
      }
    }
    t.task = r.task;
    t.viewOk = ReadView(r.task, &t.view);
    if (t.viewOk && !InProgram(t.view.entry)) {
      t.viewOk = false;
    }
    s->tasks.push_back(std::move(t));
  }
  return s;
}

void PortXD_TasksFree(PortTasksSnapshot* s) { delete s; }

size_t PortXD_TasksSummary(const PortTasksSnapshot* s, char* out, size_t size) {
  if (s == nullptr || out == nullptr || size == 0) return 0;
  int live = 0, blocked = 0, sleeping = 0, stale = 0;
  for (const auto& t : s->tasks) {
    if (!t.viewOk) continue;
    if (!t.view.active) continue;
    live++;
    if (t.view.blocked) blocked++;
    if (t.view.sleeping) sleeping++;
    if (s->frame > t.lastFrame + 120 && !t.view.blocked && !t.view.sleeping) stale++;
  }
  const uint32_t sinceChange = s->frame >= s->lastInputChange ? s->frame - s->lastInputChange : 0;
  const int n = std::snprintf(out, size, "tasks %d live (%d blocked, %d asleep, %d not run for 120+ frames), last controller change %u frames ago (tasks.txt)",
                              live, blocked, sleeping, stale, sinceChange);
  return n > 0 ? static_cast<size_t>((std::min<int>)(n, static_cast<int>(size) - 1)) : 0;
}

size_t PortXD_TasksFormat(const PortTasksSnapshot* s, char* out, size_t size) {
  if (s == nullptr || out == nullptr || size == 0) return 0;
  std::string text;
  char line[600];
  text += "Pokemon XD PC port: what the game is waiting for (tasks.txt)\r\n";
  text += "\r\n";
  std::snprintf(line, sizeof line, "game frame %u\r\n", s->frame);
  text += line;
  if (!s->image.empty()) text += s->image + "\r\n";
  for (size_t at = 0; at < s->facts.size();) {
    const size_t end = s->facts.find('\n', at);
    text += s->facts.substr(at, end - at) + "\r\n";
    at = end == std::string::npos ? s->facts.size() : end + 1;
  }
  text +=
      "\r\n"
      "Every game task (script, menu, cutscene, battle sequence) that has run, with the calls it stopped in the LAST time it\r\n"
      "handed control back. A task that is blocked or asleep never runs again until something wakes it, so its stack is\r\n"
      "where it waits. \"waits in\" = the first call above the task switch. Frames are <program>+0x<offset>: with a release\r\n"
      "build the names are added later (tools/report_symbolize.py, symbols of the same build).\r\n";
  int number = 0, ended = 0;
  for (const auto& t : s->tasks) {
    number++;
    if (t.viewOk && !t.view.active) {
      ended++;
      continue;
    }
    text += "\r\n";
    std::string taskName;
    std::string entryName;
    if (t.viewOk) {
      char nm[0x21];
      std::memcpy(nm, t.view.name, 0x20);
      nm[0x20] = '\0';
      for (char* p = nm; *p != '\0'; p++) {
        if (static_cast<unsigned char>(*p) < 0x20 || static_cast<unsigned char>(*p) > 0x7E) *p = '?';
      }
      taskName = nm;
      entryName = Name(t.view.entry);
    }
    std::snprintf(line, sizeof line, "task %d  \"%s\"", number, taskName.c_str());
    text += line;
    if (t.viewOk) {
      std::snprintf(line, sizeof line, "  group 0x%X  %s%s%s%s%s\r\n", t.view.group, t.view.active ? "active" : "ENDED (slot free)",
                    t.view.blocked ? ", BLOCKED" : "", t.view.sleeping ? ", ASLEEP (its group is blocked)" : "",
                    t.view.pending ? ", ending" : "", t.view.running ? ", started" : ", not started");
      text += line;
      text += "  entry " + Where(t.view.entry) + (entryName.empty() ? "" : "  " + entryName) + "\r\n";
    } else {
      text += "  (the task's data could not be read as expected)\r\n";
    }
    const uint32_t ago = s->frame >= t.lastFrame ? s->frame - t.lastFrame : 0;
    std::snprintf(line, sizeof line, "  last handed control back at game frame %u (%u frames ago), %u times in all\r\n", t.lastFrame, ago, t.switches);
    text += line;
    if (!t.stackOk || t.calls.empty()) {
      text += sNoCapture ? "  (no call stack on Android: the walk is off there)\r\n" : "  (no stack: it was being written at that moment)\r\n";
      continue;
    }
    std::vector<std::string> names(t.calls.size());
    for (size_t i = 0; i < t.calls.size(); i++) names[i] = Name(t.calls[i]);
    size_t waiter = 0;
    while (waiter + 1 < t.calls.size() && IsSwitchFrame(t.calls[waiter], names[waiter])) waiter++;
    text += "  waits in: " + Where(t.calls[waiter]) + (names[waiter].empty() ? "" : "  " + names[waiter]) + "\r\n";
    for (size_t i = 0; i < t.calls.size(); i++) {
      std::snprintf(line, sizeof line, "    #%-2u ", static_cast<unsigned>(i));
      text += line + Where(t.calls[i]) + (names[i].empty() ? "" : "  " + names[i]) + "\r\n";
    }
  }
  if (ended > 0) {
    std::snprintf(line, sizeof line, "\r\n%d finished task(s) left out (their slots are free)\r\n", ended);
    text += line;
  }
  if (s->tasks.empty()) {
    text += "\r\nno task has handed control back yet (title screen or very early)\r\n";
  }
  const size_t n = (std::min)(text.size(), size - 1);
  std::memcpy(out, text.data(), n);
  out[n] = '\0';
  return n;
}

int PortXD_TasksWriteFile(PortTasksSnapshot* s, const char* path, char* summary, size_t summarySize) {
  if (s == nullptr) return 0;
  if (summary != nullptr && summarySize > 0) {
    summary[0] = '\0';
    PortXD_TasksSummary(s, summary, summarySize);
  }
  std::vector<char> buffer(1 << 18);
  const size_t n = PortXD_TasksFormat(s, buffer.data(), buffer.size());
  PortXD_TasksFree(s);
  std::ofstream f(std::filesystem::u8path(path), std::ios::binary);
  f.write(buffer.data(), static_cast<std::streamsize>(n));
  return f.good() ? 1 : 0;
}

void PortXD_TaskStacksInit(void) {
  PortGSthread_SwitchOutHook = on_switch_out;
  if (const char* w = std::getenv("XD_TASK_WALK"); w != nullptr && w[0] == '0') sWalkOff = true;
#ifdef __ANDROID__
  if (const char* w = std::getenv("XD_TASK_WALK"); w != nullptr && std::strcmp(w, "unwind") == 0) sNoCapture = false;
#endif
  if (const char* w = std::getenv("XD_TASK_WALK_STATS"); w != nullptr && w[0] == '1') sWalkStats = true;
  if (const char* lock = std::getenv("XD_TEST_SOFTLOCK"); lock != nullptr && lock[0] != '\0') {
    sSoftLockFrame = static_cast<uint32_t>(std::strtoul(lock, nullptr, 10));
    sSoftLockBlock = std::strstr(lock, ":block") != nullptr;
    std::fprintf(stderr, "[task stacks] XD_TEST_SOFTLOCK: a task will wait forever from game frame %u%s\n", sSoftLockFrame,
                 sSoftLockBlock ? " (blocked)" : "");
  }
  const char* list = std::getenv("XD_TASK_STACKS");
  if (list == nullptr || list[0] == '\0') {
    return;
  }
  for (const char* p = list; *p != '\0';) {
    char* end = nullptr;
    const unsigned long frame = std::strtoul(p, &end, 10);
    if (end == p) {
      break;
    }
    sFrames.push_back(static_cast<uint32_t>(frame));
    p = *end == ',' ? end + 1 : end;
  }
  std::sort(sFrames.begin(), sFrames.end());
  if (!sFrames.empty()) {
    std::fprintf(stderr, "[task stacks] XD_TASK_STACKS: %zu frames\n", sFrames.size());
  }
}
}

extern "C" void PortXD_SoftLockWait(void) {
  for (;;) {
    GSthreadSwitch();
  }
}
