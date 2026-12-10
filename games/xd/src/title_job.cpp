#include "xd_title_job.h"

#include <dolphin/pad.h>

#include <cstdio>
#include <string>
#include <utility>

extern "C" {
void menuTitleOption(void);
}

namespace {
std::function<void()> sJob;
std::string sName;
bool sRunning = false;
int sSettle = 0, sSteer = 0, sPressed = 0, sTries = 0;
int sStart = -1;
int sRestore = -1;
int sRestoreWait = 0;
constexpr int kOptions = 3;
}

namespace xd::titlejob {

void Ask(const char* name, std::function<void()> job) {
  sJob = std::move(job);
  sName = name;
  sSettle = sSteer = sPressed = sTries = 0;
  sStart = -1;
  std::fprintf(stderr, "[title job] %s: asked (the title's cursor goes to OPTIONS, A)\n", name);
}
bool Pending() { return static_cast<bool>(sJob); }
bool Running() { return sRunning; }

void Drive(PADStatus* status, bool titleOpen, int select) {
  if (sRunning) return;
  if (!sJob && sRestore < 0) return;
  PADStatus* pad = nullptr;
  for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
    if (status[i].err == PAD_ERR_NONE) {
      pad = &status[i];
      break;
    }
  }
  if (pad == nullptr) return;
  if (!titleOpen) {
    if (sPressed > 0) {
      sPressed = 0;
      if (++sTries >= 3) {
        std::fprintf(stderr, "[title job] %s: the title did not open OPTIONS after 3 presses: dropped\n", sName.c_str());
        sJob = nullptr;
      }
    }
    sSettle = 0;
    return;
  }
  if (!sJob) {
    pad->button = 0;
    if (select == sRestore || ++sRestoreWait > 400) { sRestore = -1; return; }
    if (++sSettle >= 10 && ++sSteer % 8 == 1) pad->button |= select < sRestore ? PAD_BUTTON_DOWN : PAD_BUTTON_UP;
    return;
  }
  if (sStart < 0 && select >= 0) sStart = select;
  pad->button = 0;
  if (++sSettle < 10) return;
  if (select != kOptions) {
    if (++sSteer % 8 == 1) pad->button |= select < kOptions ? PAD_BUTTON_DOWN : PAD_BUTTON_UP;
    return;
  }
  if (sPressed < 3) {
    pad->button |= PAD_BUTTON_A;
    sPressed++;
  }
}

}

extern "C" void PortXD_MenuTitleOption(void) {
  if (!sJob) {
    menuTitleOption();
    return;
  }
  std::function<void()> job = std::move(sJob);
  sJob = nullptr;
  sRunning = true;
  std::fprintf(stderr, "[title job] %s: runs on the title's thread (in the place of OPTIONS)\n", sName.c_str());
  job();
  sRunning = false;
  sRestore = sStart, sStart = -1, sRestoreWait = 0, sSettle = sSteer = 0;
  if (sRestore == kOptions) sRestore = -1;
  std::fprintf(stderr, "[title job] %s: done, the title comes back\n", sName.c_str());
}
