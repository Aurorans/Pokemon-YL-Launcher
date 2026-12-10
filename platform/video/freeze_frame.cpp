#include <port_freeze.h>

#include <port_capture.h>

#include <port_audio.h>
#include <port_menu_music.h>
#include <run_status.h>

#include <aurora/aurora.h>
#include <aurora/time.hpp>
#include <dolphin/gx.h>
#include <dolphin/gx/GXAurora.h>

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <utility>
#include <vector>

extern "C" {
void PortGX_ReplayBegin(void);
void PortGX_ReplayWrite(const void* data, uint32_t size);
void PortGX_ReplayEnd(void);
const void* PortGX_FeedSource(void);
}

namespace {

std::mutex sTapLock;
std::vector<uint8_t> sCurrent;
std::vector<uint8_t> sLast;
uint32_t sPictures = 0;
std::atomic<bool> sReplaying{false};
bool sTapOn = false;
struct Seg {
  size_t offset;
  const void* source;
};
std::vector<Seg> sCurrentSegs, sLastSegs, sFrameSegs;

struct ListCopies {
  struct Entry {
    uint32_t address, length;
    size_t offset;
  };
  std::vector<uint8_t> bytes;
  std::vector<Entry> entries;
  void clear() {
    bytes.clear();
    entries.clear();
  }
};
ListCopies sCurrentLists, sLastLists, sFrameLists;
std::vector<AuroraCalledList> sReplayLists;

void ListTap(uint32_t address, const void* data, uint32_t length) {
  if (sReplaying.load(std::memory_order_acquire)) {
    return;
  }
  std::lock_guard<std::mutex> lock(sTapLock);
  const auto* bytes = static_cast<const uint8_t*>(data);
  sCurrentLists.entries.push_back({address, length, sCurrentLists.bytes.size()});
  sCurrentLists.bytes.insert(sCurrentLists.bytes.end(), bytes, bytes + length);
}

void BeginListReplay() {
  sReplayLists.clear();
  sReplayLists.reserve(sFrameLists.entries.size());
  for (const auto& e : sFrameLists.entries) {
    sReplayLists.push_back({e.address, e.length, sFrameLists.bytes.data() + e.offset});
  }
  AuroraSetCalledListReplay(sReplayLists.data(), static_cast<uint32_t>(sReplayLists.size()));
}

void EndListReplay() {
  AuroraSetCalledListReplay(nullptr, 0);
  sReplayLists.clear();
}

std::vector<uint8_t> sFrame;
std::vector<uint8_t> sPartial;
ListCopies sPartialLists;
bool sActive = false;
bool sRedrawing = false;
float sSpeed = 1.f;
void* sSavedState = nullptr;

void Tap(const void* data, u32 size, GXBool displayCopy) {
  if (sReplaying.load(std::memory_order_acquire)) {
    return;
  }
  std::lock_guard<std::mutex> lock(sTapLock);
  const auto* bytes = static_cast<const uint8_t*>(data);
  const void* source = PortGX_FeedSource();
  if (sCurrentSegs.empty() || sCurrentSegs.back().source != source) sCurrentSegs.push_back({sCurrent.size(), source});
  sCurrent.insert(sCurrent.end(), bytes, bytes + size);
  if (displayCopy) {
    sLast.swap(sCurrent);
    sCurrent.clear();
    sLastSegs.swap(sCurrentSegs);
    sCurrentSegs.clear();
    std::swap(sLastLists, sCurrentLists);
    sCurrentLists.clear();
    sPictures++;
  }
}

}

extern "C" {

void PortFreeze_Capture(void) {
  if (sTapOn) return;
  sTapOn = true;
  AuroraSetCommandTap(Tap);
  AuroraSetCalledListTap(ListTap);
}

bool PortFreeze_Ready(int* waitHooks) {
  size_t partial = 0;
  uint32_t pictures = 0;
  {
    std::lock_guard<std::mutex> lock(sTapLock);
    partial = sCurrent.size();
    pictures = sPictures;
  }
  if (pictures == 0) {
    return false;
  }
  if (partial > 0 && ++*waitHooks < 30) {
    return false;
  }
  if (partial > 0) {
    std::fprintf(stderr, "[freeze] pausing in the middle of a picture (%zu bytes of it drawn)\n", partial);
  }
  *waitHooks = 0;
  return true;
}

namespace {
std::chrono::steady_clock::time_point sFrozenSince;
double sFrozenTotal = 0.0;
}

double PortFreeze_FrozenSeconds(void) {
  return sFrozenTotal + (sActive ? std::chrono::duration<double>(std::chrono::steady_clock::now() - sFrozenSince).count() : 0.0);
}

bool PortFreeze_Begin(void) {
  if (sActive || sRedrawing) return false;
  {
    std::lock_guard<std::mutex> lock(sTapLock);
    sFrame = sLast;
    sFrameLists = sLastLists;
    sFrameSegs = sLastSegs;
    sPartial = sCurrent;
    sPartialLists = sCurrentLists;
  }
  if (sFrame.empty()) {
    return false;
  }
  sActive = true;
  sFrozenSince = std::chrono::steady_clock::now();
  sSpeed = aurora::time::scale();
  aurora::time::set_scale(0.0f);
  PortAudio_SetFrozen(true);
  PortMenuMusic_Begin(PortMenuMusic_TakeNext());
  PortRunStatus_SetWaitingForPlayer(true);
  sSavedState = AuroraSaveGXState();
  sReplaying.store(true, std::memory_order_release);
  PortGX_ReplayBegin();
  BeginListReplay();
  return true;
}

const uint8_t* PortFreeze_Picture(size_t* size) {
  if (size != nullptr) *size = sFrame.size();
  return sFrame.data();
}

void PortFreeze_Write(const void* data, size_t size) {
  if (size > 0) PortGX_ReplayWrite(data, static_cast<uint32_t>(size));
}

#if defined(__linux__) || defined(__APPLE__) || defined(_WIN32)
extern "C" bool PortShot_LinuxFrozenDraw(const uint8_t* frame, size_t size);
void PortFreeze_DrawPicture(void) {
  if (sActive && PortShot_LinuxFrozenDraw(sFrame.data(), sFrame.size())) return;
  PortFreeze_Write(sFrame.data(), sFrame.size());
}
#else
void PortFreeze_DrawPicture(void) { PortFreeze_Write(sFrame.data(), sFrame.size()); }
#endif

void PortFreeze_Present(void (*pump)(void)) {
  aurora_end_frame();
  PortCapture_Field();
  pump();
  while (!aurora_begin_frame()) {
    pump();
    SDL_Delay(10);
  }
}

void PortFreeze_End(void) {
  if (!sActive) return;
  if (!sPartial.empty()) {
    EndListReplay();
    sFrameLists = std::move(sPartialLists);
    sPartialLists.clear();
    BeginListReplay();
    PortGX_ReplayWrite(sPartial.data(), static_cast<uint32_t>(sPartial.size()));
    sPartial.clear();
  }
  PortGX_ReplayEnd();
  EndListReplay();
  sReplaying.store(false, std::memory_order_release);
  AuroraRestoreGXState(sSavedState);
  sSavedState = nullptr;
  PortMenuMusic_End();
  PortAudio_SetFrozen(false);
  aurora::time::set_scale(sSpeed);
  PortRunStatus_SetWaitingForPlayer(false);
  sFrozenTotal += std::chrono::duration<double>(std::chrono::steady_clock::now() - sFrozenSince).count();
  sActive = false;
}

bool PortFreeze_Active(void) { return sActive; }

void PortFreeze_DrawPictureWith(const void* const* skip, size_t skipCount, const uint8_t* extra, size_t extraSize) {
  if (sFrame.size() < 5) return;
  const size_t end = sFrame.size() - 5;
  for (size_t i = 0; i < sFrameSegs.size(); i++) {
    const size_t from = std::min(sFrameSegs[i].offset, end);
    const size_t to = std::min(i + 1 < sFrameSegs.size() ? sFrameSegs[i + 1].offset : sFrame.size(), end);
    bool skipped = false;
    for (size_t k = 0; k < skipCount; k++) skipped = skipped || skip[k] == sFrameSegs[i].source;
    if (!skipped && to > from) PortFreeze_Write(sFrame.data() + from, to - from);
    if (skipped && extra != nullptr && extraSize > 0) PortFreeze_Write(extra, extraSize), extra = nullptr;
  }
  if (sFrameSegs.empty()) PortFreeze_Write(sFrame.data(), end);
  if (extra != nullptr && extraSize > 0) PortFreeze_Write(extra, extraSize);
  PortFreeze_Write(sFrame.data() + end, 5);
}

size_t PortFreeze_PictureSources(const void** sources, size_t* bytes, size_t max) {
  size_t n = 0;
  for (size_t i = 0; i < sFrameSegs.size() && n < max; i++) {
    sources[n] = sFrameSegs[i].source;
    bytes[n] = (i + 1 < sFrameSegs.size() ? sFrameSegs[i + 1].offset : sFrame.size()) - sFrameSegs[i].offset;
    n++;
  }
  return n;
}

uint32_t PortFreeze_PictureCount(size_t* partial) {
  std::lock_guard<std::mutex> lock(sTapLock);
  if (partial != nullptr) *partial = sCurrent.size();
  return sPictures;
}

/* bool PortFreeze_RedrawBegin(void) {
  if (sActive || sRedrawing) return false;
  {
    std::lock_guard<std::mutex> lock(sTapLock);
    sFrame = sLast;
    sFrameLists = sLastLists;
  }
  if (sFrame.empty()) return false;
  sRedrawing = true;
  sSavedState = AuroraSaveGXState();
  sReplaying.store(true, std::memory_order_release);
  PortGX_ReplayBegin();
  BeginListReplay();
  return true;
}

void PortFreeze_RedrawEnd(void) {
  if (!sRedrawing) return;
  PortGX_ReplayEnd();
  EndListReplay();
  sReplaying.store(false, std::memory_order_release);
  AuroraRestoreGXState(sSavedState);
  sSavedState = nullptr;
  sRedrawing = false;
} */ //Original

bool PortFreeze_RedrawBegin(void) {
  if (sActive || sRedrawing) return false;
  {
    std::lock_guard<std::mutex> lock(sTapLock);
    sFrame = sLast;
    sFrameLists = sLastLists;
    sPartial = sCurrent;
    sPartialLists = sCurrentLists;
  }
  if (sFrame.empty()) return false;
  sRedrawing = true;
  sSavedState = AuroraSaveGXState();
  sReplaying.store(true, std::memory_order_release);
  PortGX_ReplayBegin();
  BeginListReplay();
  return true;
}
//BEGIN: Fix Combining Slomo and Unpause Photo-Camera Conflict Version 0.2 - Screen Flicker
void PortFreeze_RedrawEnd(void) {
  if (!sRedrawing) return;
  if (!sPartial.empty()) {
    EndListReplay();
    sFrameLists = std::move(sPartialLists);
    sPartialLists.clear();
    BeginListReplay();
    PortGX_ReplayWrite(sPartial.data(), static_cast<uint32_t>(sPartial.size()));
    sPartial.clear();
  }
  PortGX_ReplayEnd();
  EndListReplay();
  sReplaying.store(false, std::memory_order_release);
  AuroraRestoreGXState(sSavedState);
  sSavedState = nullptr;
  sRedrawing = false;
}
//END

}
