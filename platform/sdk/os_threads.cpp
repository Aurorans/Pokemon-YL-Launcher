#include <aurora/time.hpp>

#include "port_savestate.h"
#include <settings_c.h>

#include <algorithm>
#include <any>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <timeapi.h>
#include <dbghelp.h>
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "dbghelp.lib")
#else
#include <dlfcn.h>
#include <execinfo.h>
#include <pthread.h>
#include <signal.h>
#include <sys/mman.h>
#ifndef MAP_32BIT
#define MAP_32BIT 0
#endif
#include "include/port_addr_window.h"
#endif

extern "C" int64_t OSGetTime(void);

namespace {

#if defined(__linux__) || defined(__APPLE__)
class FairMutex {
public:
  void lock() {
    std::unique_lock<std::mutex> l(m_);
    const uint64_t ticket = next_++;
    cv_.wait(l, [&] { return serving_ == ticket; });
  }
  void unlock() {
    {
      std::lock_guard<std::mutex> l(m_);
      ++serving_;
    }
    cv_.notify_all();
  }

private:
  std::mutex m_;
  std::condition_variable cv_;
  uint64_t next_ = 0, serving_ = 0;
};
using SchedMutex = FairMutex;
using SchedCv = std::condition_variable_any;
#else
using SchedMutex = std::mutex;
using SchedCv = std::condition_variable;
#endif

#ifdef _WIN32
struct TimerCv : SchedCv {
  HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  void notify_all() noexcept {
    SchedCv::notify_all();
    SetEvent(wake);
  }
  void notify_one() noexcept {
    SchedCv::notify_one();
    SetEvent(wake);
  }
};
#else
using TimerCv = SchedCv;
#endif

constexpr int kIdlePriority = 32;
constexpr int kMainPriority = 16;

struct PThread {
  void* key = nullptr;
  int priority = kMainPriority;
  int suspend = 0;
  bool waiting = false;
  bool dead = false;
  bool idle = false;
  bool idleEnabled = false;
  uint64_t seq = 0;
  uint64_t runs = 0;
  void* (*func)(void*) = nullptr;
  void* param = nullptr;
  void* result = nullptr;
  bool started = false;
  SchedCv cv;
  std::vector<PThread*> joiners;
};

SchedMutex gSched;
TimerCv gTimerCv;
std::unordered_map<void*, PThread*> gThreads;
std::unordered_map<void*, std::deque<PThread*>> gQueues;
PThread* gRunning = nullptr;
uint64_t gSeq = 0;
thread_local PThread* tSelf = nullptr;
thread_local bool tInterruptsEnabled = true;
thread_local bool tInHandler = false;
struct PendingIrq {
  std::function<void()> run;
  uint32_t site = 0, seq = 0;
};
std::deque<PendingIrq> gPendingInterrupts;
alignas(8) unsigned char gMainThreadStruct[0x318];
alignas(8) unsigned char gIdleThreadStruct[0x318];

[[noreturn]] void fatal(const char* what) {
  std::fprintf(stderr, "[platform/sdk] OS threads: %s\n", what);
  std::fflush(stderr);
  std::abort();
}

bool runnable(const PThread* t) {
  return !t->dead && t->suspend == 0 && !t->waiting && (!t->idle || t->idleEnabled);
}

PThread* pick() {
  PThread* best = nullptr;
  for (auto& [key, t] : gThreads) {
    if (runnable(t) && (best == nullptr || t->priority < best->priority ||
                        (t->priority == best->priority && t->seq < best->seq))) {
      best = t;
    }
  }
  return best;
}

void make_ready(PThread* t) { t->seq = ++gSeq; }

void wait_for_token(std::unique_lock<SchedMutex>& lock, PThread* self) {
  self->cv.wait(lock, [&] { return gRunning == self; });
  self->runs++;
}

void hand_over(std::unique_lock<SchedMutex>& lock, PThread* self, PThread* next) {
  gRunning = next;
  if (next != nullptr) {
    next->cv.notify_one();
  }
  if (next == nullptr || next->idle) {
    gTimerCv.notify_all();
  }
  if (self != nullptr && !self->dead) {
    wait_for_token(lock, self);
  }
}

struct IrqSite {
  uintptr_t fn = 0;
  bool alarm = false;
  uint32_t seq = 0;
  uint32_t recorded = 0;
};
struct IrqNote {
  uint64_t count;
  uint32_t site, seq;
  char kind;
};
struct IrqSiteDecl {
  uint64_t rva;
  int alarm;
};
std::vector<IrqSite> gIrqSites;
std::unordered_map<uintptr_t, uint32_t> gIrqSiteOf[2];
uint64_t gIrqCount = 0;
uint64_t gIrqDelivered = 0;
std::vector<IrqNote> gIrqNotes;
bool gIrqNotesOn = true;
constexpr size_t kIrqNotesMax = 1u << 18;
bool gSchedOn = false;
bool gSchedFailed = false;
std::deque<IrqNote> gSchedule;
std::vector<IrqSiteDecl> gSchedSites;
std::vector<bool> gSchedSiteTaken;
bool gSchedByOrder = false;
std::vector<PendingIrq> gIrqPool;
uint64_t gSchedDelivered = 0;

uint64_t gTraceFrom = UINT64_MAX, gTraceTo = 0;
bool gTraceByFrame = false;
extern "C" uint32_t PortVI_GetFlipCount(void);
void irq_trace_init() {
  static bool done = false;
  if (done) return;
  done = true;
  if (const char* e = std::getenv("XD_IRQ_TRACE"); e != nullptr && *e != '\0') {
    char* end = nullptr;
    if (*e == 'f') {
      gTraceByFrame = true;
      e++;
    }
    gTraceFrom = std::strtoull(e, &end, 10);
    gTraceTo = (end != nullptr && *end == '-') ? std::strtoull(end + 1, nullptr, 10) : gTraceFrom;
#ifdef _WIN32
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
    SymInitialize(GetCurrentProcess(), nullptr, TRUE);
#endif
  }
}
#ifdef _WIN32
__declspec(noinline) void irq_trace(char what) {
  void* stack[10];
  const USHORT n = RtlCaptureStackBackTrace(2, 10, stack, nullptr);
  std::string line;
  for (USHORT i = 0; i < n && i < 7; i++) {
    char buffer[sizeof(SYMBOL_INFO) + 256] = {};
    auto* sym = reinterpret_cast<SYMBOL_INFO*>(buffer);
    sym->SizeOfStruct = sizeof(SYMBOL_INFO);
    sym->MaxNameLen = 255;
    DWORD64 disp = 0;
    line += ' ';
    line += SymFromAddr(GetCurrentProcess(), reinterpret_cast<DWORD64>(stack[i]), &disp, sym) ? sym->Name : "?";
  }
  std::fprintf(stderr, "[irq trace] %llu %c thread %lu <-%s\n", static_cast<unsigned long long>(gIrqCount), what,
               GetCurrentThreadId(), line.c_str());
}
#else
__attribute__((noinline)) void irq_trace(char what) {
  void* stack[12];
  const int n = backtrace(stack, 12);
  std::string line;
  for (int i = 2; i < n && i < 9; i++) {
    Dl_info info{};
    line += ' ';
    line += (dladdr(stack[i], &info) != 0 && info.dli_sname != nullptr) ? info.dli_sname : "?";
  }
  std::fprintf(stderr, "[irq trace] %llu %c thread %lu <-%s\n", static_cast<unsigned long long>(gIrqCount), what,
#ifdef __APPLE__
               reinterpret_cast<unsigned long>(pthread_self()), line.c_str());
#else
               static_cast<unsigned long>(pthread_self()), line.c_str());
#endif
}
#endif
std::atomic<bool> gSandboxHold{false};
inline bool sandbox_held() { return gSandboxHold.load(std::memory_order_relaxed); }

inline void irq_point(char what) {
  if (sandbox_held()) return;
  ++gIrqCount;
  if (gTraceFrom != UINT64_MAX) {
    const uint64_t at = gTraceByFrame ? PortVI_GetFlipCount() : gIrqCount;
    if (at >= gTraceFrom && at <= gTraceTo) irq_trace(what);
  }
}

#ifdef _WIN32
uintptr_t image_base() { return reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)); }
#else
uintptr_t image_base() {
  static const uintptr_t base = [] {
    static const char anchor = 0;
    Dl_info info{};
    if (dladdr(&anchor, &info) != 0) {
      return reinterpret_cast<uintptr_t>(info.dli_fbase);
    }
    return static_cast<uintptr_t>(0);
  }();
  return base;
}
#endif

void irq_map_recorded(IrqSite& s) {
  if (gSchedSites.empty()) return;
  const uint64_t rva = s.fn - image_base();
  for (size_t i = 0; i < gSchedSites.size() && !gSchedByOrder && s.recorded == 0; i++) {
    if (!gSchedSiteTaken[i] && gSchedSites[i].rva == rva && (gSchedSites[i].alarm != 0) == s.alarm) {
      s.recorded = static_cast<uint32_t>(i + 1);
    }
  }
  if (s.recorded == 0) {
    gSchedByOrder = true;
    for (size_t i = 0; i < gSchedSites.size(); i++) {
      if (!gSchedSiteTaken[i] && (gSchedSites[i].alarm != 0) == s.alarm) {
        s.recorded = static_cast<uint32_t>(i + 1);
        break;
      }
    }
  }
  if (s.recorded != 0) gSchedSiteTaken[s.recorded - 1] = true;
}

uint32_t irq_site(uintptr_t fn, bool alarm) {
  auto& map = gIrqSiteOf[alarm ? 1 : 0];
  auto it = map.find(fn);
  if (it != map.end()) return it->second;
  IrqSite s;
  s.fn = fn;
  s.alarm = alarm;
  irq_map_recorded(s);
  gIrqSites.push_back(s);
  const uint32_t n = static_cast<uint32_t>(gIrqSites.size());
  map[fn] = n;
  return n;
}

void irq_note(const PendingIrq& p, char kind) {
  gIrqDelivered++;
  if (!gIrqNotesOn) return;
  if (gIrqNotes.size() >= kIrqNotesMax) {
    gIrqNotesOn = false;
    gIrqNotes.clear();
    gIrqNotes.shrink_to_fit();
    return;
  }
  gIrqNotes.push_back({gIrqCount, p.site, p.seq, kind});
}

bool alarm_take(uint32_t recordedSite, uint32_t seq, PendingIrq* out, int64_t* when, bool peek, bool advance);
void idle_run(std::unique_lock<SchedMutex>& lock);

void sched_stop(const std::string& why, bool failed) {
  if (!gSchedOn) return;
  gSchedOn = false;
  gSchedFailed = failed;
  std::fprintf(stderr, "[replay] interrupt schedule %s after %llu interrupts (delivery point %llu, %zu left): %s\n",
               failed ? "DROPPED" : "finished", static_cast<unsigned long long>(gSchedDelivered),
               static_cast<unsigned long long>(gIrqCount), gSchedule.size(), why.c_str());
  if (failed && !gSchedule.empty()) {
    const IrqNote& e = gSchedule.front();
    std::fprintf(stderr, "[replay]   next recorded: point %llu site %u seq %u kind %c; raised and waiting here:",
                 static_cast<unsigned long long>(e.count), e.site, e.seq, e.kind);
    for (const PendingIrq& p : gIrqPool) {
      std::fprintf(stderr, " %u.%u", gIrqSites[p.site - 1].recorded, p.seq);
    }
    std::fprintf(stderr, "\n");
  }
  std::fflush(stderr);
  gSchedule.clear();
  for (PendingIrq& p : gIrqPool) gPendingInterrupts.push_back(std::move(p));
  gIrqPool.clear();
  gTimerCv.notify_all();
}

bool sched_obtain(const IrqNote& e, PendingIrq* out) {
  for (size_t i = 0; i < gIrqPool.size(); i++) {
    if (gIrqSites[gIrqPool[i].site - 1].recorded == e.site && gIrqPool[i].seq == e.seq) {
      *out = std::move(gIrqPool[i]);
      gIrqPool.erase(gIrqPool.begin() + static_cast<std::ptrdiff_t>(i));
      return true;
    }
  }
  return alarm_take(e.site, e.seq, out, nullptr, false, e.kind != 'p');
}

bool sched_due(char kind) {
  if (gSchedule.empty()) {
    sched_stop("the recording's list is at its end", false);
    return !gPendingInterrupts.empty();
  }
  const IrqNote& e = gSchedule.front();
  if (e.count < gIrqCount) {
    sched_stop("the game went past the place of the next recorded interrupt", true);
    return !gPendingInterrupts.empty();
  }
  return e.count == (kind == 'b' ? gIrqCount + 1 : gIrqCount) && e.kind == kind;
}

void run_one(std::unique_lock<SchedMutex>& lock, PendingIrq& p) {
  const bool wasEnabled = tInterruptsEnabled;
  tInterruptsEnabled = false;
  tInHandler = true;
  lock.unlock();
  p.run();
  lock.lock();
  tInHandler = false;
  tInterruptsEnabled = wasEnabled;
}

void run_handlers(std::unique_lock<SchedMutex>& lock, char kind) {
  bool first = true;
  while (gSchedOn) {
    if (gSchedule.empty()) {
      sched_stop("the recording's list is at its end", false);
      break;
    }
    const IrqNote e = gSchedule.front();
    const char want = (kind == 'i' && !first) ? 'j' : kind;
    if (e.count != gIrqCount || e.kind != want) {
      if (e.count < gIrqCount) {
        sched_stop("the game went past the place of the next recorded interrupt", true);
        break;
      }
      return;
    }
    PendingIrq p;
    if (!sched_obtain(e, &p)) {
      sched_stop("the next recorded interrupt doesn't exist here (not raised, or its alarm isn't set)", true);
      break;
    }
    gSchedule.pop_front();
    gSchedDelivered++;
    irq_note(p, want);
    first = false;
    run_one(lock, p);
  }
  while (!gSchedOn && !gPendingInterrupts.empty()) {
    PendingIrq p = std::move(gPendingInterrupts.front());
    gPendingInterrupts.pop_front();
    irq_note(p, (kind == 'i' && !first) ? 'j' : kind);
    first = false;
    run_one(lock, p);
  }
}

bool irq_due(char kind) { return gSchedOn ? sched_due(kind) : !gPendingInterrupts.empty(); }

void reschedule(std::unique_lock<SchedMutex>& lock, char kind = 'p') {
  if (tInHandler) {
    return;
  }
  if (sandbox_held()) {
    return;
  }
  PThread* self = tSelf;
  if (tInterruptsEnabled && !tInHandler) {
    if (kind == 'b') {
      if (irq_due('b')) {
        irq_point('b');
        run_handlers(lock, 'b');
      }
    } else {
      if (kind == 'p') irq_point('p');
      run_handlers(lock, 'p');
    }
  }
  PThread* next = pick();
  if (self != nullptr && runnable(self) && next != nullptr && next != self && next->priority >= self->priority) {
    next = self;
  }
  if (next != self) {
    hand_over(lock, self, next);
  }
}

PThread* current_or_register() {
  if (tSelf == nullptr && !tInHandler) {
    auto* t = new PThread();
    t->key = gMainThreadStruct;
    make_ready(t);
    std::lock_guard<SchedMutex> guard(gSched);
    if (gThreads.count(t->key)) {
      fatal("a second thread tried to become the main thread");
    }
    gThreads[t->key] = t;
    if (gRunning == nullptr) {
      gRunning = t;
    }
    tSelf = t;
  }
  return tSelf;
}

void thread_main(PThread* self) {
  tSelf = self;
  {
    std::unique_lock<SchedMutex> lock(gSched);
    wait_for_token(lock, self);
  }
  void* result = self->func(self->param);
  std::unique_lock<SchedMutex> lock(gSched);
  self->result = result;
  self->dead = true;
  for (PThread* j : self->joiners) {
    j->waiting = false;
    make_ready(j);
  }
  self->joiners.clear();
  hand_over(lock, self, pick());
}

#ifdef _WIN32
void start_game_thread(PThread* t) { std::thread(thread_main, t).detach(); }
#else
void start_game_thread(PThread* t) {
#if defined(__APPLE__) || defined(__ANDROID__)
  constexpr size_t kStack = 0x100000, kGuard = 0x4000;
#else
  constexpr size_t kStack = 0x100000, kGuard = 0x1000;
#endif
#ifdef XD_ADDR_WINDOW
  void* block = PortWin_StackMapKind(kGuard + kStack, 4);
  if (block == nullptr) {
#ifdef XD_WINDOW_STANDIN
    block = mmap(nullptr, kGuard + kStack, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT | MAP_STACK, -1, 0);
#else
    block = MAP_FAILED;
#endif
  }
#else
  void* block = mmap(nullptr, kGuard + kStack, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT | MAP_STACK, -1, 0);
#endif
  if (block == MAP_FAILED) {
    fatal("no memory below 2 GB for a game thread's stack");
  }
  mprotect(block, kGuard, PROT_NONE);
  pthread_attr_t attr;
  pthread_attr_init(&attr);
  pthread_attr_setstack(&attr, static_cast<char*>(block) + kGuard, kStack);
  pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
  pthread_t id;
  const int err = pthread_create(
      &id, &attr,
      [](void* p) -> void* {
        constexpr size_t kSignalStack = 0x10000;
        if (void* alt = mmap(nullptr, kSignalStack, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            alt != MAP_FAILED) {
          stack_t ss{};
          ss.ss_sp = alt;
          ss.ss_size = kSignalStack;
          sigaltstack(&ss, nullptr);
        }
        thread_main(static_cast<PThread*>(p));
        return nullptr;
      },
      t);
  pthread_attr_destroy(&attr);
  if (err != 0) {
    fatal("could not start a game thread");
  }
}
#endif

struct Alarm {
  int64_t when = 0;
  int64_t period = 0;
  void (*handler)(void*, void*) = nullptr;
  bool armed = false;
  uint32_t site = 0, seq = 0;
};
std::map<void*, Alarm> gAlarms;

void alarm_arm(Alarm& a, int64_t when, int64_t period, void (*handler)(void*, void*)) {
  a.when = when;
  a.period = period;
  a.handler = handler;
  a.armed = true;
  a.site = irq_site(reinterpret_cast<uintptr_t>(handler), true);
  a.seq = ++gIrqSites[a.site - 1].seq;
}

PendingIrq alarm_fire(void* key, Alarm& a) {
  auto handler = a.handler;
  PendingIrq p{[key, handler] { handler(key, nullptr); }, a.site, a.seq};
  if (a.period > 0) {
    a.when += a.period;
  } else {
    a.armed = false;
  }
  return p;
}
bool gTimerStarted = false;

bool gDeterministic = false;
int64_t gVTime = 0;
int64_t gVBase = 0;
std::chrono::steady_clock::time_point gRealBase;
constexpr int64_t kDeterministicStart = 366LL * 86400LL * 40500000LL;

void init_time() {
  static bool done = false;
  if (done) return;
  done = true;
  const char* det = std::getenv("XD_DETERMINISTIC");
  gDeterministic = det != nullptr && det[0] == '1';
  irq_trace_init();
  if (gDeterministic) {
    gVTime = gVBase = kDeterministicStart;
    gRealBase = std::chrono::steady_clock::now();
    std::fprintf(stderr, "[platform/sdk] XD_DETERMINISTIC: the GameCube clock is virtual (moves while the CPU is idle)\n");
  }
}

std::atomic<int64_t> gClockShift{0};
std::atomic<uint32_t> gClockEpoch{0};
int64_t real_now() { return OSGetTime() - gClockShift.load(std::memory_order_relaxed); }

int64_t now_locked() {
  init_time();
  return gDeterministic ? gVTime : real_now();
}

bool gIdleHandlersRunning = false;

bool gYieldWaiting = false;
SchedCv gYieldCv;

bool gBusyWaiting = false;
int64_t gBusyUntil = 0;
std::atomic<int64_t> gIrqDebt{0};

bool yield_sleeps() {
  static const bool sleeps = [] {
    const char* spin = std::getenv("XD_YIELD_SPIN");
    return spin == nullptr || std::strcmp(spin, "1") != 0;
  }();
  return sleeps;
}

bool cpu_idle() {
  return (gRunning == nullptr || gRunning->idle || gYieldWaiting || gBusyWaiting) && gPendingInterrupts.empty() &&
         !gIdleHandlersRunning;
}

bool uncapped() {
  static const bool on = [] {
    const char* u = std::getenv("XD_TEST_UNCAPPED");
    const char* script = std::getenv("XD_INPUT_SCRIPT");
    return gDeterministic && u != nullptr && u[0] == '1' && script != nullptr && script[0] != '\0';
  }();
  return on;
}

bool pace_to(std::unique_lock<SchedMutex>& lock, int64_t t) {
  if (uncapped()) return true;
  const float scale = aurora::time::scale();
  const double speed = scale > 0.0f ? scale : 1.0;
  const auto due = gRealBase + std::chrono::microseconds(static_cast<int64_t>(
                                   static_cast<double>(t - gVBase) * 1e6 / 40500000.0 / speed));
  const auto now = std::chrono::steady_clock::now();
  if (now > due + std::chrono::milliseconds(100)) {
    gVBase = t;
    gRealBase = now;
  } else if (now < due) {
    lock.unlock();
    std::this_thread::sleep_until(due - std::chrono::microseconds(1500));
    while (std::chrono::steady_clock::now() < due) {
      std::this_thread::yield();
    }
    lock.lock();
    return false;
  }
  return true;
}

void raise_interrupt(std::unique_lock<SchedMutex>& lock, PendingIrq irq);

bool alarm_take(uint32_t recordedSite, uint32_t seq, PendingIrq* out, int64_t* when, bool peek, bool advance) {
  for (auto& [key, a] : gAlarms) {
    if (a.armed && a.seq == seq && a.site != 0 && gIrqSites[a.site - 1].recorded == recordedSite) {
      if (when != nullptr) *when = a.when;
      if (peek) return true;
      if (advance && a.when > gVTime) gVTime = a.when;
      *out = alarm_fire(key, a);
      return true;
    }
  }
  return false;
}

void deterministic_step(std::unique_lock<SchedMutex>& lock) {
  static bool warnedBusy = false;
  if (!gTimerCv.wait_for(lock, std::chrono::seconds(2), [] { return cpu_idle(); })) {
    if (!warnedBusy) {
      warnedBusy = true;
      std::fprintf(stderr, "[platform/sdk] deterministic time: the GameCube CPU has been busy for 2 s without "
                           "idling (the clock waits for it; a game loop polling for an interrupt would hang here)\n");
    }
    return;
  }
  void* key = nullptr;
  int64_t next = INT64_MAX;
  for (auto& [k, a] : gAlarms) {
    if (a.armed && a.when < next) {
      next = a.when;
      key = k;
    }
  }
  if (gBusyWaiting && gBusyUntil > gVTime && gBusyUntil < next) {
    if (!pace_to(lock, gBusyUntil)) {
      return;
    }
    gVTime = gBusyUntil;
    gBusyWaiting = false;
    gYieldCv.notify_all();
    return;
  }
  if (key == nullptr) {
    gTimerCv.wait(lock);
    return;
  }
  if (next > gVTime) {
    if (!pace_to(lock, next)) {
      return;
    }
    gVTime = next;
  }
  Alarm& a = gAlarms[key];
  if (!a.armed || a.when != next) {
    return;
  }
  raise_interrupt(lock, alarm_fire(key, a));
}

void scheduled_idle_step(std::unique_lock<SchedMutex>& lock) {
  gTimerCv.wait(lock, [] { return !gSchedOn || (gRunning == nullptr && !gIdleHandlersRunning && !gThreads.empty()); });
  if (!gSchedOn) return;
  if (gSchedule.empty()) {
    sched_stop("the recording's list is at its end", false);
  } else {
    const IrqNote e = gSchedule.front();
    if (e.kind != 'i' || e.count != gIrqCount) {
      sched_stop(e.count < gIrqCount ? "the game went past the place of the next recorded interrupt"
                                     : "every game thread waits, but the recorded run was still working here",
                 true);
    } else {
      int64_t when = 0;
      if (alarm_take(e.site, e.seq, nullptr, &when, true, false) && when > gVTime) {
        if (!pace_to(lock, when)) return;
      }
    }
  }
  idle_run(lock);
}

std::atomic<bool> gTimerQuit{false}, gTimerGone{false};
void stop_timer_at_exit() {
  const bool wasRunning = !gTimerGone.load();
  gTimerQuit.store(true);
  int waited = 0;
  for (; waited < 300 && !gTimerGone.load(); ++waited) {
    gTimerCv.notify_all();
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  if (std::getenv("XD_EXIT_LOG") != nullptr) {
    std::fprintf(stderr, "[exit] timer thread %s after %d ms%s\n", gTimerGone.load() ? "stopped" : "NOT stopped", waited,
                 wasRunning ? " (it was running: before 2026-11-13 it ran on while the static objects were destroyed)" : "");
  }
}
#define TIMER_QUIT() gTimerQuit.load()

bool timer_relaxed_wait_ok() {
  static const bool spin = [] {
    const char* v = std::getenv("XD_TIMER_SPIN");
    return v != nullptr && v[0] == '1';
  }();
  if (spin) return false;
  return gRunning != nullptr && !gRunning->idle && !gYieldWaiting && !gBusyWaiting && !gIdleHandlersRunning;
}

void timer_main() {
  init_time();
  std::unique_lock<SchedMutex> lock(gSched);
  for (;;) {
    if (gTimerQuit.load()) {
      gTimerGone.store(true);
      return;
    }
    if (gSchedOn) {
      scheduled_idle_step(lock);
      continue;
    }
    if (gDeterministic) {
      deterministic_step(lock);
      continue;
    }
    const int64_t now = real_now();
    int64_t next = INT64_MAX;
    void* dueKey = nullptr;
    for (auto& [key, a] : gAlarms) {
      if (a.armed && a.when < next) {
        next = a.when;
        dueKey = key;
      }
    }
    if (dueKey != nullptr && next <= now) {
      {
        static const bool logLate = std::getenv("XD_TIMER_LATE_LOG") != nullptr;
        if (logLate) {
          static int64_t sumTicks = 0, maxTicks = 0, over500 = 0, count = 0;
          const int64_t late = now - next;
          sumTicks += late;
          if (late > maxTicks) maxTicks = late;
          if (late > 500 * 40500 / 1000) ++over500;
          if (++count % 2000 == 0) {
            std::fprintf(stderr, "[timer late] %lld alarms: mean %.0f us, max %.0f us, %lld later than 500 us\n", static_cast<long long>(count),
                         static_cast<double>(sumTicks) / 40.5 / static_cast<double>(count), static_cast<double>(maxTicks) / 40.5,
                         static_cast<long long>(over500));
          }
        }
      }
      raise_interrupt(lock, alarm_fire(dueKey, gAlarms[dueKey]));
      continue;
    }
    if (next == INT64_MAX) {
      gTimerCv.wait(lock);
      continue;
    }
    const float scale = aurora::time::scale();
    const int64_t remainingUs = static_cast<int64_t>((next - now) * 8 / 324 / (scale > 0.0f ? scale : 1.0f));
#ifdef _WIN32
    static HANDLE hrTimer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    static const int64_t fixedSpinUs = [] {
      const char* v = std::getenv("XD_TIMER_SPIN_US");
      return v != nullptr ? static_cast<int64_t>(std::atoll(v)) : static_cast<int64_t>(-1);
    }();
    static const int32_t* performanceMode = EngineSettings_IntSlot("video.performance");
    int64_t kSpinUs = hrTimer != nullptr ? 700 : 1500;
    if (hrTimer != nullptr) {
      if (fixedSpinUs >= 0) kSpinUs = fixedSpinUs;
      else if (performanceMode != nullptr && *performanceMode != 0) kSpinUs = 300;
    }
#else
    constexpr int64_t kSpinUs = 400;
#endif
    if (remainingUs > kSpinUs + 500) {
#ifdef _WIN32
      if (hrTimer != nullptr) {
        LARGE_INTEGER due;
        due.QuadPart = -(remainingUs - kSpinUs) * 10;
        if (SetWaitableTimerEx(hrTimer, &due, 0, nullptr, nullptr, nullptr, 0)) {
          lock.unlock();
          const HANDLE both[2] = {gTimerCv.wake, hrTimer};
          WaitForMultipleObjects(2, both, FALSE, INFINITE);
          lock.lock();
          continue;
        }
      }
#endif
      gTimerCv.wait_for(lock, std::chrono::microseconds(remainingUs - kSpinUs));
    } else if (scale > 1.0f && timer_relaxed_wait_ok()) {
      gTimerCv.wait_for(lock, std::chrono::microseconds(remainingUs > 50 ? remainingUs : 50));
    } else {
      const uint32_t epoch = gClockEpoch.load();
      lock.unlock();
      while (!TIMER_QUIT() && real_now() < next && gClockEpoch.load() == epoch) {
        std::this_thread::yield();
      }
      lock.lock();
    }
  }
}

void ensure_timer() {
  if (!gTimerStarted) {
    gTimerStarted = true;
#ifdef _WIN32
    timeBeginPeriod(1);
#endif
    std::atexit(stop_timer_at_exit);
    std::thread(timer_main).detach();
  }
}

void raise_interrupt(std::unique_lock<SchedMutex>& lock, PendingIrq irq) {
  if (gSchedOn) {
    gIrqPool.push_back(std::move(irq));
    return;
  }
  gPendingInterrupts.push_back(std::move(irq));
  if (gYieldWaiting || gBusyWaiting) {
    gYieldCv.notify_all();
  }
  if (gRunning == nullptr && !tInHandler && !gIdleHandlersRunning) {
    idle_run(lock);
  }
}

void idle_run(std::unique_lock<SchedMutex>& lock) {
  if (gRunning != nullptr || gIdleHandlersRunning || tInHandler) return;
  if (!gSchedOn && gPendingInterrupts.empty()) return;
  gIdleHandlersRunning = true;
  tInterruptsEnabled = true;
  run_handlers(lock, 'i');
  gIdleHandlersRunning = false;
  gTimerCv.notify_all();
  PThread* next = pick();
  if (next != nullptr) {
    gRunning = next;
    next->cv.notify_one();
  }
}

}

extern "C" {

void PortVI_FrameHookIfDue(uint32_t fields);

int OSDisableInterrupts(void) {
  const int previous = tInterruptsEnabled ? 1 : 0;
  tInterruptsEnabled = false;
  return previous;
}

thread_local int64_t tBusyOwed = 0;
int64_t PortOS_BusyFor(int64_t ticks);

void PortOS_BusyLater(int64_t ticks) {
  if (ticks > 0) tBusyOwed += ticks;
}

int PortOS_InHandler(void) { return tInHandler ? 1 : 0; }
void PortOS_SandboxHold(int on) { gSandboxHold.store(on != 0, std::memory_order_relaxed); }
int PortOS_ThreadKnown(void) { return (tSelf != nullptr || tInHandler) ? 1 : 0; }

int PortOS_OnGameThread(void) { return tSelf != nullptr ? 1 : 0; }

int OSEnableInterrupts(void) {
  const int previous = tInterruptsEnabled ? 1 : 0;
  tInterruptsEnabled = true;
  if (!previous && tBusyOwed > 0 && tSelf != nullptr && !tInHandler && !sandbox_held()) {
    const int64_t owed = tBusyOwed;
    tBusyOwed = 0;
    PortOS_BusyFor(owed);
  }
  if (!previous && tSelf != nullptr && !tInHandler && !sandbox_held()) {
    {
      std::unique_lock<SchedMutex> lock(gSched);
      irq_point('e');
      if (irq_due('p')) {
        reschedule(lock, 'e');
      }
    }
    PortVI_FrameHookIfDue(2);
  }
  return previous;
}

int OSRestoreInterrupts(int level) {
  if (level) {
    return OSEnableInterrupts();
  }
  return OSDisableInterrupts();
}

int64_t PortOS_BusyFor(int64_t ticks) {
  init_time();
  if (ticks <= 0 || !tInterruptsEnabled || tInHandler) {
    return 0;
  }
  PThread* self = current_or_register();
  std::unique_lock<SchedMutex> lock(gSched);
  if (gRunning != self || gBusyWaiting) {
    return 0;
  }
  if (gSchedOn) {
    while (gSchedOn && irq_due('b')) {
      reschedule(lock, 'b');
    }
    return 0;
  }
  if (!gDeterministic) {
    const int64_t start = real_now();
    const int64_t until = start + ticks;
    for (;;) {
      const int64_t now = real_now();
      if (now >= until) {
        break;
      }
      const float scale = aurora::time::scale();
      const auto us = std::chrono::microseconds(static_cast<int64_t>(
          static_cast<double>(until - now) * 1e6 / 40500000.0 / (scale > 0.0f ? scale : 1.0)) + 1);
      gBusyWaiting = true;
      gYieldCv.wait_for(lock, us, [] { return !gPendingInterrupts.empty(); });
      gBusyWaiting = false;
      reschedule(lock, 'b');
    }
    return real_now() - start;
  }
  ensure_timer();
  const int64_t start = gVTime;
  int64_t until = gVTime + ticks;
  gIrqDebt.store(0, std::memory_order_relaxed);
  static const bool busyLog = std::getenv("XD_BUSY_LOG") != nullptr;
  int64_t away = 0;
  int switches = 0;
  while (gVTime < until) {
    gBusyUntil = until;
    gBusyWaiting = true;
    gTimerCv.notify_all();
    gYieldCv.wait(lock, [until] { return !gPendingInterrupts.empty() || gVTime >= until; });
    gBusyWaiting = false;
    const int64_t before = gVTime;
    reschedule(lock, 'b');
    away += gVTime - before;
    until += gIrqDebt.exchange(0, std::memory_order_relaxed);
    switches++;
  }
  if (busyLog) {
    std::fprintf(stderr, "[busy] asked %lld spent %lld away %lld wakeups %d\n", static_cast<long long>(ticks),
                 static_cast<long long>(gVTime - start), static_cast<long long>(away), switches);
  }
  return gVTime - start;
}

void PortOS_InterruptCost(int64_t ticks) {
  if (ticks > 0) gIrqDebt.fetch_add(ticks, std::memory_order_relaxed);
}

void PortOS_RaiseInterrupt(void (*handler)(void*), void* arg) {
  std::unique_lock<SchedMutex> lock(gSched);
  const uint32_t site = irq_site(reinterpret_cast<uintptr_t>(handler), false);
  const uint32_t seq = ++gIrqSites[site - 1].seq;
  raise_interrupt(lock, PendingIrq{[handler, arg] { handler(arg); }, site, seq});
}

struct PortIrqNote {
  uint64_t count;
  uint32_t site, seq;
  char kind;
};
struct PortIrqSiteDecl {
  uint64_t rva;
  int alarm;
};

size_t PortOS_TakeIrqNotes(PortIrqNote* out, size_t max) {
  std::lock_guard<SchedMutex> guard(gSched);
  const size_t n = std::min(max, gIrqNotes.size());
  for (size_t i = 0; i < n; i++) {
    out[i] = {gIrqNotes[i].count, gIrqNotes[i].site, gIrqNotes[i].seq, gIrqNotes[i].kind};
  }
  gIrqNotes.erase(gIrqNotes.begin(), gIrqNotes.begin() + static_cast<std::ptrdiff_t>(n));
  return n;
}

int PortOS_IrqSiteInfo(uint32_t site, uint64_t* rva, int* alarm) {
  std::lock_guard<SchedMutex> guard(gSched);
  if (site == 0 || site > gIrqSites.size()) return 0;
  *rva = gIrqSites[site - 1].fn - image_base();
  *alarm = gIrqSites[site - 1].alarm ? 1 : 0;
  return 1;
}

int PortOS_SetIrqSchedule(const PortIrqSiteDecl* sites, size_t siteCount, const PortIrqNote* notes, size_t count) {
  init_time();
  std::unique_lock<SchedMutex> lock(gSched);
  if (!gDeterministic || count == 0 || gSchedOn) return 0;
  gSchedSites.clear();
  for (size_t i = 0; i < siteCount; i++) gSchedSites.push_back({sites[i].rva, sites[i].alarm});
  gSchedSiteTaken.assign(siteCount, false);
  gSchedByOrder = false;
  for (IrqSite& s : gIrqSites) {
    s.recorded = 0;
    irq_map_recorded(s);
  }
  gSchedule.clear();
  for (size_t i = static_cast<size_t>(std::min<uint64_t>(gIrqDelivered, count)); i < count; i++) {
    gSchedule.push_back({notes[i].count, notes[i].site, notes[i].seq, notes[i].kind});
  }
  gSchedOn = true;
  gSchedFailed = false;
  gSchedDelivered = 0;
  ensure_timer();
  gTimerCv.notify_all();
  return 1;
}

int PortOS_IrqScheduleActive(int* failed) {
  std::lock_guard<SchedMutex> guard(gSched);
  if (failed != nullptr) *failed = gSchedFailed ? 1 : 0;
  return gSchedOn ? 1 : 0;
}
uint64_t PortOS_IrqScheduleDelivered(void) {
  std::lock_guard<SchedMutex> guard(gSched);
  return gSchedDelivered;
}

void* OSGetCurrentThread(void) { return current_or_register()->key; }

int OSCreateThread(void* thread, void* (*func)(void*), void* param, void* stack, uint32_t stackSize,
                   int32_t priority, uint16_t attr) {
  (void)stack, (void)stackSize, (void)attr;
  current_or_register();
  if (priority < 0 || priority > 31) {
    return 0;
  }
  std::lock_guard<SchedMutex> guard(gSched);
  auto it = gThreads.find(thread);
  if (it != gThreads.end() && !it->second->dead) {
    fatal("OSCreateThread on a thread that is still alive");
  }
  auto* t = new PThread();
  t->key = thread;
  t->priority = priority;
  t->suspend = 1;
  t->func = func;
  t->param = param;
  gThreads[thread] = t;
  return 1;
}

int32_t OSResumeThread(void* thread) {
  current_or_register();
  std::unique_lock<SchedMutex> lock(gSched);
  auto it = gThreads.find(thread);
  if (it == gThreads.end()) {
    fatal("OSResumeThread on an unknown thread");
  }
  PThread* t = it->second;
  const int32_t previous = t->suspend;
  if (t->suspend > 0 && --t->suspend == 0) {
    make_ready(t);
    if (!t->started) {
      t->started = true;
      start_game_thread(t);
    }
    reschedule(lock);
  }
  return previous;
}

int32_t OSSuspendThread(void* thread) {
  current_or_register();
  std::unique_lock<SchedMutex> lock(gSched);
  auto it = gThreads.find(thread);
  if (it == gThreads.end()) {
    fatal("OSSuspendThread on an unknown thread");
  }
  const int32_t previous = it->second->suspend++;
  if (it->second == tSelf) {
    reschedule(lock);
  }
  return previous;
}

void OSYieldThread(void) {
  if (sandbox_held()) return;
  PThread* self = current_or_register();
  {
    std::unique_lock<SchedMutex> lock(gSched);
    const bool open = tInterruptsEnabled && !tInHandler;
    if (open) {
      irq_point('y');
      run_handlers(lock, 'p');
    }
    make_ready(self);
    PThread* next = pick();
    if (next != nullptr && next != self && next->priority <= self->priority) {
      hand_over(lock, self, next);
    } else if (gSchedOn) {
      if (open) {
        run_handlers(lock, 'w');
      }
    } else if (gDeterministic && tInterruptsEnabled && !tInHandler && gPendingInterrupts.empty()) {
      gYieldWaiting = true;
      gTimerCv.notify_all();
      gYieldCv.wait(lock, [] { return !gPendingInterrupts.empty(); });
      gYieldWaiting = false;
      run_handlers(lock, 'w');
    } else if (!gDeterministic && yield_sleeps() && tInterruptsEnabled && !tInHandler && gPendingInterrupts.empty()) {
      gYieldWaiting = true;
      gYieldCv.wait_for(lock, std::chrono::milliseconds(1), [] { return !gPendingInterrupts.empty(); });
      gYieldWaiting = false;
      run_handlers(lock, 'w');
    }
  }
  PortVI_FrameHookIfDue(1);
}

void OSInitThreadQueue(void* queue) {
  std::lock_guard<SchedMutex> guard(gSched);
  gQueues[queue].clear();
}

void OSSleepThread(void* queue) {
  PThread* self = current_or_register();
  std::unique_lock<SchedMutex> lock(gSched);
  self->waiting = true;
  gQueues[queue].push_back(self);
  reschedule(lock);
}

void OSWakeupThread(void* queue) {
  current_or_register();
  std::unique_lock<SchedMutex> lock(gSched);
  auto& q = gQueues[queue];
  for (PThread* t : q) {
    t->waiting = false;
    make_ready(t);
  }
  q.clear();
  if (!tInHandler) {
    reschedule(lock);
  }
}

void OSExitThread(void* value) {
  PThread* self = current_or_register();
  if (self->key == gMainThreadStruct) {
    fatal("the main thread called OSExitThread");
  }
  std::unique_lock<SchedMutex> lock(gSched);
  self->result = value;
  self->dead = true;
  for (PThread* j : self->joiners) {
    j->waiting = false;
    make_ready(j);
  }
  hand_over(lock, self, pick());
  lock.unlock();
#ifdef _WIN32
  ExitThread(0);
#else
  pthread_exit(nullptr);
#endif
}

int OSIsThreadTerminated(void* thread) {
  std::lock_guard<SchedMutex> guard(gSched);
  auto it = gThreads.find(thread);
  return it == gThreads.end() || it->second->dead;
}

int OSJoinThread(void* thread, void** value) {
  PThread* self = current_or_register();
  std::unique_lock<SchedMutex> lock(gSched);
  auto it = gThreads.find(thread);
  if (it == gThreads.end()) {
    return 0;
  }
  PThread* t = it->second;
  if (!t->dead) {
    self->waiting = true;
    t->joiners.push_back(self);
    reschedule(lock);
  }
  if (value != nullptr) {
    *value = t->result;
  }
  return 1;
}

void* OSSetIdleFunction(void (*func)(void*), void* param, void* stack, uint32_t stackSize) {
  (void)stack, (void)stackSize;
  current_or_register();
  std::unique_lock<SchedMutex> lock(gSched);
  PThread*& idle = gThreads[gIdleThreadStruct];
  if (func == nullptr) {
    if (idle != nullptr) {
      idle->idleEnabled = false;
    }
    return nullptr;
  }
  if (idle != nullptr && idle->started) {
    fatal("OSSetIdleFunction: a second idle function (not used by the game so far)");
  }
  idle = new PThread();
  idle->key = gIdleThreadStruct;
  idle->priority = kIdlePriority;
  idle->idle = true;
  idle->idleEnabled = true;
  idle->func = [](void* p) -> void* {
    auto* fp = static_cast<std::pair<void (*)(void*), void*>*>(p);
    fp->first(fp->second);
    return nullptr;
  };
  idle->param = new std::pair<void (*)(void*), void*>(func, param);
  idle->started = true;
  make_ready(idle);
  start_game_thread(idle);
  return gIdleThreadStruct;
}

void OSCreateAlarm(void* alarm) {
  std::lock_guard<SchedMutex> guard(gSched);
  gAlarms[alarm] = Alarm{};
}

void OSSetAlarm(void* alarm, int64_t ticks, void (*handler)(void*, void*)) {
  std::lock_guard<SchedMutex> guard(gSched);
  ensure_timer();
  alarm_arm(gAlarms[alarm], now_locked() + ticks, 0, handler);
  gTimerCv.notify_one();
}

void OSSetPeriodicAlarm(void* alarm, int64_t start, int64_t period, void (*handler)(void*, void*)) {
  std::lock_guard<SchedMutex> guard(gSched);
  ensure_timer();
  alarm_arm(gAlarms[alarm], start, period, handler);
  gTimerCv.notify_one();
}

void PortOS_SetAlarmAt(void* alarm, int64_t when, void (*handler)(void*, void*)) {
  std::lock_guard<SchedMutex> guard(gSched);
  ensure_timer();
  alarm_arm(gAlarms[alarm], when, 0, handler);
  gTimerCv.notify_one();
}

void OSCancelAlarm(void* alarm) {
  std::lock_guard<SchedMutex> guard(gSched);
  auto it = gAlarms.find(alarm);
  if (it != gAlarms.end()) {
    it->second.armed = false;
  }
}

}

extern "C" int64_t PortTime_Now(void) {
  init_time();
  if (!gDeterministic) {
    return real_now();
  }
  std::lock_guard<SchedMutex> guard(gSched);
  return gVTime;
}
extern "C" bool PortTime_IsDeterministic(void) {
  init_time();
  return gDeterministic;
}

extern "C" void PortTime_SetSpeed(float speed) {
  init_time();
  const float clamped =
      // speed < 1.0f ? 1.0f : speed > aurora::time::kMaximumTimeScale ? aurora::time::kMaximumTimeScale : speed; // Orginal
		speed < 0.25f ? 0.25f : speed > aurora::time::kMaximumTimeScale ? aurora::time::kMaximumTimeScale : speed; // Slomo Implementation Version 1.0
  std::lock_guard<SchedMutex> lock(gSched);
  if (aurora::time::scale() == clamped) {
    return;
  }
  if (gDeterministic) {
    gVBase = gVTime;
    gRealBase = std::chrono::steady_clock::now();
  }
  aurora::time::set_scale(clamped);
  gTimerCv.notify_all();
}

namespace {
struct OsThreadSaved {
  PThread* t = nullptr;
  int priority = 0, suspend = 0;
  bool waiting = false, dead = false, idle = false, idleEnabled = false, started = false;
  uint64_t seq = 0, runs = 0;
  std::vector<PThread*> joiners;
};
struct OsSaved {
  PThread* self = nullptr;
  std::vector<OsThreadSaved> threads;
  std::vector<std::pair<void*, std::vector<PThread*>>> queues;
  std::map<void*, Alarm> alarms;
  PThread* running = nullptr;
  uint64_t seq = 0;
  std::deque<PendingIrq> pending;
  int64_t vtime = 0;
  int64_t clock = 0;
  bool deterministic = false;
  bool interruptsEnabled = true;
  int64_t busyOwed = 0;
  bool fromFile = false;
};
}

std::any PortState_OsSave(portstate::Why& why) {
  init_time();
  if (tSelf == nullptr || tInHandler) {
    why = "not on the game's main thread";
    return {};
  }
  std::lock_guard<SchedMutex> guard(gSched);
  if (gSchedOn) {
    why = "a scheduled replay is running";
    return {};
  }
  if (gYieldWaiting || gBusyWaiting || gIdleHandlersRunning) {
    why = "the game is busy waiting";
    return {};
  }
  OsSaved s;
  s.self = tSelf;
  for (auto& [key, t] : gThreads) {
    OsThreadSaved o;
    o.t = t;
    o.priority = t->priority;
    o.suspend = t->suspend;
    o.waiting = t->waiting;
    o.dead = t->dead;
    o.idle = t->idle;
    o.idleEnabled = t->idleEnabled;
    o.started = t->started;
    o.seq = t->seq;
    o.runs = t->runs;
    o.joiners = t->joiners;
    s.threads.push_back(std::move(o));
  }
  for (auto& [q, v] : gQueues) s.queues.push_back({q, std::vector<PThread*>(v.begin(), v.end())});
  s.alarms = gAlarms;
  s.running = gRunning;
  s.seq = gSeq;
  s.pending = gPendingInterrupts;
  s.vtime = gVTime;
  s.clock = gDeterministic ? 0 : real_now();
  s.deterministic = gDeterministic;
  s.interruptsEnabled = tInterruptsEnabled;
  s.busyOwed = tBusyOwed;
  return s;
}

bool PortState_OsCheck(const std::any& state, portstate::Why& why) {
  const auto* s = std::any_cast<OsSaved>(&state);
  if (s == nullptr) {
    why = "no state";
    return false;
  }
  if (tSelf != s->self) {
    why = "another thread than the one that saved";
    return false;
  }
  std::lock_guard<SchedMutex> guard(gSched);
  if (gYieldWaiting || gBusyWaiting || gIdleHandlersRunning) {
    why = "the game is busy waiting";
    return false;
  }
  if (s->deterministic != gDeterministic) {
    why = "the clock mode changed since the save";
    return false;
  }
  if (s->threads.size() != gThreads.size()) {
    why = "game threads were created since the save (" + std::to_string(s->threads.size()) + " then, " +
          std::to_string(gThreads.size()) + " now)";
    return false;
  }
  for (const OsThreadSaved& o : s->threads) {
    if (o.t == s->self) continue;
    if (s->fromFile) continue;
    if (o.t->runs != o.runs || o.t->dead != o.dead) {
      char key[32];
      std::snprintf(key, sizeof key, "%p", o.t->key);
      why = std::string("game thread ") + key + " has run since the save (runs " + std::to_string(o.runs) + " -> " +
            std::to_string(o.t->runs) + (o.t->dead != o.dead ? ", ended" : "") + ")";
      return false;
    }
  }
  return true;
}

void PortState_OsLoad(const std::any& state) {
  const auto& s = std::any_cast<const OsSaved&>(state);
  std::lock_guard<SchedMutex> guard(gSched);
  for (const OsThreadSaved& o : s.threads) {
    PThread* t = o.t;
    t->priority = o.priority;
    t->suspend = o.suspend;
    t->waiting = o.waiting;
    t->dead = o.dead;
    t->idle = o.idle;
    t->idleEnabled = o.idleEnabled;
    t->started = o.started;
    t->seq = o.seq;
    t->joiners = o.joiners;
  }
  gQueues.clear();
  for (const auto& [q, v] : s.queues) gQueues[q] = std::deque<PThread*>(v.begin(), v.end());
  gAlarms = s.alarms;
  gRunning = s.running;
  gSeq = s.seq;
  gPendingInterrupts = s.pending;
  gVTime = s.vtime;
  if (!gDeterministic) {
    gClockShift.fetch_add(real_now() - s.clock);
    gClockEpoch.fetch_add(1);
  }
  if (std::getenv("XD_SAVESTATE_OS_LOG") != nullptr) {
    int64_t first = INT64_MAX;
    for (auto& [key, al] : gAlarms) if (al.armed && al.when < first) first = al.when;
    std::fprintf(stderr, "[savestate] os: game clock %lld (saved %lld, shift %lld), earliest alarm in %.2f s, vtime %lld, scale %.2f\n", static_cast<long long>(real_now()),
                 static_cast<long long>(s.clock), static_cast<long long>(gClockShift.load()), first == INT64_MAX ? -1.0 : (first - real_now()) / 40500000.0,
                 static_cast<long long>(gVTime), static_cast<double>(aurora::time::scale()));
  }
  gVBase = gVTime;
  gRealBase = std::chrono::steady_clock::now();
  tInterruptsEnabled = s.interruptsEnabled;
  tBusyOwed = s.busyOwed;
  gTimerCv.notify_all();
}

namespace {
uint64_t key_of(const PThread* t) { return t == nullptr ? 0 : static_cast<uint64_t>(reinterpret_cast<uintptr_t>(t->key)); }
constexpr uint32_t kOsMagic = 0x4F533031;
}

bool PortState_OsToBytes(const std::any& state, portstate::Out& out, portstate::Why& why) {
  const auto* s = std::any_cast<OsSaved>(&state);
  if (s == nullptr) {
    why = "no state";
    return false;
  }
  if (!s->pending.empty()) {
    why = "an interrupt is waiting to be delivered (" + std::to_string(s->pending.size()) + ")";
    return false;
  }
  out.pod(kOsMagic);
  out.u64(key_of(s->self));
  out.u64(s->threads.size());
  for (const OsThreadSaved& o : s->threads) {
    out.u64(key_of(o.t));
    out.pod(o.priority);
    out.pod(o.suspend);
    out.pod(o.waiting);
    out.pod(o.dead);
    out.pod(o.idle);
    out.pod(o.idleEnabled);
    out.pod(o.started);
    out.u64(o.seq);
    out.u64(o.runs);
    out.u64(o.joiners.size());
    for (const PThread* j : o.joiners) out.u64(key_of(j));
  }
  out.u64(s->queues.size());
  for (const auto& [q, v] : s->queues) {
    out.u64(static_cast<uint64_t>(reinterpret_cast<uintptr_t>(q)));
    out.u64(v.size());
    for (const PThread* t : v) out.u64(key_of(t));
  }
  out.u64(s->alarms.size());
  for (const auto& [k, a] : s->alarms) {
    out.u64(static_cast<uint64_t>(reinterpret_cast<uintptr_t>(k)));
    out.pod(a);
  }
  out.u64(key_of(s->running));
  out.u64(s->seq);
  out.pod(s->vtime);
  out.pod(s->clock);
  out.pod(s->deterministic);
  out.pod(s->interruptsEnabled);
  out.pod(s->busyOwed);
  return true;
}

bool PortState_OsFromBytes(portstate::In& in, std::any& state, portstate::Why& why) {
  std::lock_guard<SchedMutex> guard(gSched);
  auto find = [&](uint64_t key, PThread*& out) {
    if (key == 0) {
      out = nullptr;
      return true;
    }
    auto it = gThreads.find(reinterpret_cast<void*>(static_cast<uintptr_t>(key)));
    if (it == gThreads.end()) {
      char text[64];
      std::snprintf(text, sizeof text, "the game thread %llx of the state does not exist here", static_cast<unsigned long long>(key));
      why = text;
      return false;
    }
    out = it->second;
    return true;
  };
  if (in.pod<uint32_t>() != kOsMagic) {
    why = "the thread part of the file is not in this program's format";
    return false;
  }
  OsSaved s;
  s.fromFile = true;
  if (!find(in.u64(), s.self)) return false;
  const uint64_t nThreads = in.u64();
  if (nThreads > 4096) {
    why = "the thread part of the file is damaged";
    return false;
  }
  for (uint64_t i = 0; i < nThreads && in.ok(); i++) {
    OsThreadSaved o;
    if (!find(in.u64(), o.t)) return false;
    o.priority = in.pod<int>();
    o.suspend = in.pod<int>();
    o.waiting = in.pod<bool>();
    o.dead = in.pod<bool>();
    o.idle = in.pod<bool>();
    o.idleEnabled = in.pod<bool>();
    o.started = in.pod<bool>();
    o.seq = in.u64();
    o.runs = in.u64();
    const uint64_t nj = in.u64();
    if (nj > 4096) { in.bad = true; break; }
    for (uint64_t j = 0; j < nj && in.ok(); j++) {
      PThread* t = nullptr;
      if (!find(in.u64(), t)) return false;
      o.joiners.push_back(t);
    }
    s.threads.push_back(std::move(o));
  }
  const uint64_t nQueues = in.u64();
  if (nQueues > 65536) in.bad = true;
  for (uint64_t i = 0; i < nQueues && in.ok(); i++) {
    void* q = reinterpret_cast<void*>(static_cast<uintptr_t>(in.u64()));
    const uint64_t nt = in.u64();
    if (nt > 4096) { in.bad = true; break; }
    std::vector<PThread*> v;
    for (uint64_t j = 0; j < nt && in.ok(); j++) {
      PThread* t = nullptr;
      if (!find(in.u64(), t)) return false;
      v.push_back(t);
    }
    s.queues.push_back({q, std::move(v)});
  }
  const uint64_t nAlarms = in.u64();
  if (nAlarms > 65536) in.bad = true;
  for (uint64_t i = 0; i < nAlarms && in.ok(); i++) {
    void* k = reinterpret_cast<void*>(static_cast<uintptr_t>(in.u64()));
    Alarm a = in.pod<Alarm>();
    if (a.handler != nullptr) a.site = irq_site(reinterpret_cast<uintptr_t>(a.handler), true);
    s.alarms[k] = a;
  }
  if (!find(in.u64(), s.running)) return false;
  s.seq = in.u64();
  s.vtime = in.pod<int64_t>();
  s.clock = in.pod<int64_t>();
  s.deterministic = in.pod<bool>();
  s.interruptsEnabled = in.pod<bool>();
  s.busyOwed = in.pod<int64_t>();
  if (!in.ok()) {
    why = "the thread part of the file ends too early";
    return false;
  }
  state = std::move(s);
  return true;
}

extern "C" void PortOS_ThreadReport(void) {
  std::lock_guard<SchedMutex> guard(gSched);
  for (auto& [key, t] : gThreads) {
    std::fprintf(stderr, "[savestate] thread %p prio %d runs %llu%s%s%s%s%s%s\n", key, t->priority,
                 static_cast<unsigned long long>(t->runs), t->dead ? " dead" : "", t->waiting ? " waiting" : "",
                 t->suspend > 0 ? " suspended" : "", t->idle ? " idle" : "", t == gRunning ? " RUNNING" : "",
                 t == tSelf ? " (this)" : "");
  }
  size_t armed = 0;
  for (auto& a : gAlarms) armed += a.second.armed ? 1 : 0;
  std::fprintf(stderr, "[savestate] %zu alarms (%zu armed), %zu interrupts waiting\n", gAlarms.size(), armed,
               gPendingInterrupts.size());
}

extern "C" void PortOS_DebugState(char* buf, size_t n) {
  std::lock_guard<SchedMutex> guard(gSched);
  std::string t;
  char tmp[160];
  std::snprintf(tmp, sizeof tmp, "vt %lld vbase %lld owed %lld ien %d pend %zu run %p |", static_cast<long long>(gVTime), static_cast<long long>(gVBase),
                static_cast<long long>(tBusyOwed), tInterruptsEnabled ? 1 : 0, gPendingInterrupts.size(), static_cast<void*>(gRunning));
  t += tmp;
  for (auto& [k, a] : gAlarms) {
    if (!a.armed) continue;
    std::snprintf(tmp, sizeof tmp, " A%p@%lld/%lld", k, static_cast<long long>(a.when), static_cast<long long>(a.period));
    t += tmp;
  }
  for (auto& [key, th] : gThreads) {
    std::snprintf(tmp, sizeof tmp, " T%p:%d%s%s%s r%llu", key, th->priority, th->waiting ? "w" : "", th->suspend > 0 ? "s" : "", th == gRunning ? "R" : "",
                  static_cast<unsigned long long>(th->runs));
    t += tmp;
  }
  std::snprintf(buf, n, "%s", t.c_str());
}
