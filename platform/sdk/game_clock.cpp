#include <atomic>
#include <cstdint>
#include <cstdio>
#ifdef _MSC_VER
#include <intrin.h>
#else
#define _ReturnAddress() __builtin_return_address(0)
#define __declspec(x) __attribute__((x))
#endif

extern "C" {
int64_t OSGetTime(void);
int64_t PortTime_Now(void);
bool PortTime_IsDeterministic(void);

using PortTimeGameReadHook = int64_t (*)(int64_t live, const void* caller);
}

namespace {
std::atomic<PortTimeGameReadHook> sHook{nullptr};
std::atomic<int64_t (*)(int64_t)> sFilter{nullptr};

int64_t lastVirtual = 0, reads = 0, lastGame = 0, gameReads = 0;

constexpr int64_t kFieldTicks = 40500000LL * 1001 / 60000;
std::atomic<int (*)(void)> sFramePeriod{nullptr};
int64_t frameShift = 0, lastFrame = 0;
bool haveFrame = false;
uint64_t framesShortened = 0;

int64_t frame_clock(int64_t game) {
  int64_t v = game - frameShift;
  const auto period = sFramePeriod.load(std::memory_order_acquire);
  const int fields = period != nullptr ? period() : 0;
  if (haveFrame && fields > 0) {
    const int64_t onTime = lastFrame + fields * kFieldTicks;
    if (v != onTime) {
      frameShift += v - onTime;
      v = onTime;
      if (++framesShortened == 1 || framesShortened % 5000 == 0) {
        std::fprintf(stderr, "[platform/sdk] sped-up clock: %llu late or early frame(s) measured as on-time frames "
                             "so far (the PC's work at the faster clock moved them)\n",
                     static_cast<unsigned long long>(framesShortened));
      }
    }
  }
  if (haveFrame && v <= lastFrame) {
    v = lastFrame + 1;
  }
  lastFrame = v;
  haveFrame = true;
  return v;
}

int64_t game_read(const void* caller, bool realTime = false, bool frameRead = false) {
  int64_t live;
  if (PortTime_IsDeterministic()) {
    const int64_t v = PortTime_Now();
    reads = (v == lastVirtual) ? reads + 1 : 0;
    lastVirtual = v;
    live = v + reads;
  } else {
    live = PortTime_Now();
    if (const auto filter = sFilter.load(std::memory_order_acquire); filter != nullptr && !realTime) {
      int64_t v = filter(live);
      if (v < lastGame) {
        v = lastGame;
      }
      gameReads = (v == lastGame) ? gameReads + 1 : 0;
      lastGame = v;
      live = v + gameReads;
      if (frameRead) {
        live = frame_clock(live);
      }
    }
  }
  const PortTimeGameReadHook hook = sHook.load(std::memory_order_acquire);
  return hook != nullptr ? hook(live, caller) : live;
}
}

extern "C" {

void PortTime_SetGameReadHook(PortTimeGameReadHook hook) { sHook.store(hook, std::memory_order_release); }

void PortTime_SetGameClockFilter(int64_t (*filter)(int64_t pcClock)) {
  sFilter.store(filter, std::memory_order_release);
}

__declspec(noinline) int64_t PortTime_GameGetTime(void) { return game_read(_ReturnAddress()); }

__declspec(noinline) int64_t PortTime_GameGetRealTime(void) { return game_read(_ReturnAddress(), true); }

__declspec(noinline) uint32_t PortTime_GameGetTick(void) {
  return static_cast<uint32_t>(game_read(_ReturnAddress()) & 0xFFFFFFFF);
}

int64_t PortTime_GamePerfGetTime(void) { return PortTime_Now(); }

void PortTime_GameClockStateGet(int64_t out[4]) {
  out[0] = PortTime_IsDeterministic() ? lastVirtual : frameShift;
  out[1] = reads; out[2] = lastGame; out[3] = gameReads;
}
void PortTime_GameClockStateSet(const int64_t in[4]) {
  if (PortTime_IsDeterministic()) {
    lastVirtual = in[0];
  } else {
    frameShift = in[0];
    haveFrame = false;
  }
  reads = in[1]; lastGame = in[2]; gameReads = in[3];
}

__declspec(noinline) int64_t PortTime_GameGetFrameTime(void) { return game_read(_ReturnAddress(), false, true); }

void PortTime_SetFramePeriodQuery(int (*query)(void)) { sFramePeriod.store(query, std::memory_order_release); }

uint32_t PortTime_CardSeconds(void) { return static_cast<uint32_t>(PortTime_Now() / 40500000); }

}
