#include <sdk_port.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <set>

extern "C" {
uint32_t VIGetRetraceCount(void);
uint32_t wazaDataBiosGetDoc(uint8_t* ptr);
int32_t GSmsgPrintRect(int32_t layer, int32_t x, int32_t y, int16_t w, int16_t h, uint32_t color, uint32_t msg);
int32_t GSmsgPrint2(int32_t layer, int32_t x, int32_t y, uint32_t color, uint32_t msg);
uint32_t GSmsgGetRect(uint32_t msg);
void spriteSetScissor(int32_t layer, int32_t x, int32_t y, int32_t w, int32_t h);
void spriteClearScissor(int32_t layer);
}

namespace {

constexpr uint32_t kAddedGroup = 0x7D0;
constexpr int kLinePitch = 23;
constexpr int kBoxH = 2 * kLinePitch;
constexpr int kScriptBoxH = kBoxH;

struct Scroll {
  uint32_t msg = 0;
  uint32_t start = 0;
  uint32_t last = 0;
};
Scroll sScroll;
std::set<uint32_t> sScriptDocs;

bool LogOn() {
  static const bool on = std::getenv("XD_MOVEDOC_LOG") != nullptr;
  return on;
}

double Ease(double u) { return u * u * (3.0 - 2.0 * u); }

int Offset(uint32_t msg, int hiddenLines) {
  const uint32_t now = VIGetRetraceCount();
  if (sScroll.msg != msg || now - sScroll.last > 20) {
    sScroll.msg = msg;
    sScroll.start = now;
  }
  sScroll.last = now;
  constexpr double kTopHold = 2.2, kGlide = 0.6, kLineHold = 1.3, kEndHold = 2.2, kBack = 0.9;
  const double cycle = kTopHold + hiddenLines * kGlide + (hiddenLines - 1) * kLineHold + kEndHold + kBack;
  double t = std::fmod((now - sScroll.start) / 60.0, cycle);
  if (t < kTopHold) return 0;
  t -= kTopHold;
  for (int i = 0; i < hiddenLines; i++) {
    if (t < kGlide) return static_cast<int>(std::lround((i + Ease(t / kGlide)) * kLinePitch));
    t -= kGlide;
    const double hold = (i == hiddenLines - 1) ? kEndHold : kLineHold;
    if (t < hold) return (i + 1) * kLinePitch;
    t -= hold;
  }
  return static_cast<int>(std::lround((1.0 - Ease(t / kBack)) * hiddenLines * kLinePitch));
}

template <typename Draw>
bool DrawScrolled(int32_t layer, int x, int y, int w, int visibleH, uint32_t msg, Draw draw, int clipExtra = 0) {
  if ((msg >> 20) != kAddedGroup) return false;
  const uint32_t rect = GSmsgGetRect(msg);
  const int textW = static_cast<int>(rect >> 16) + 1;
  const int textH = static_cast<int>(rect & 0xFFFF);
  if (LogOn()) std::fprintf(stderr, "[move text] msg %08x: text %d x %d, box %d x %d\n", msg, textW, textH, w, visibleH);
  if (textH <= visibleH + 4) return false;
  if (visibleH < kBoxH) visibleH = kBoxH;
  const int hidden = (textH - visibleH + kLinePitch - 1 - 4) / kLinePitch;
  const int off = Offset(msg, hidden > 0 ? hidden : 1);
  spriteSetScissor(layer, x, y, w > 0 ? w + clipExtra : textW + 2, visibleH);
  draw(y - off);
  spriteClearScissor(layer);
  return true;
}

}

extern "C" int32_t PortXD_SummaryPrintRect(int32_t layer, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color, int32_t msg) {
  if (DrawScrolled(layer, x, y, w, h, static_cast<uint32_t>(msg), [&](int yy) {
        GSmsgPrintRect(layer, x, yy, static_cast<int16_t>(w), static_cast<int16_t>(h), color, static_cast<uint32_t>(msg));
      }, 16))
    return 0;
  return GSmsgPrintRect(layer, x, y, static_cast<int16_t>(w), static_cast<int16_t>(h), color, static_cast<uint32_t>(msg));
}

extern "C" int32_t PortXD_FightPrintRect(int32_t layer, int32_t x, int32_t y, int16_t w, int16_t h, uint32_t color, uint32_t msg) {
  if (DrawScrolled(layer, x, y, w, h, msg, [&](int yy) { GSmsgPrintRect(layer, x, yy, w, h, color, msg); })) return 0;
  return GSmsgPrintRect(layer, x, y, w, h, color, msg);
}

extern "C" uint32_t PortXD_ScriptWazaDoc(uint8_t* ptr) {
  const uint32_t doc = wazaDataBiosGetDoc(ptr);
  sScriptDocs.insert(doc);
  return doc;
}

extern "C" void PortXD_ScriptPrint2(int32_t layer, int32_t x, int32_t y, uint32_t color, uint32_t msg) {
  if (sScriptDocs.count(msg) != 0 && DrawScrolled(layer, x, y, 0, kScriptBoxH, msg, [&](int yy) { GSmsgPrint2(layer, x, yy, color, msg); })) return;
  GSmsgPrint2(layer, x, y, color, msg);
}
