#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <settings.h>

namespace es = engine::settings;

extern "C" {
void scriptGlowStart(float scale, uint8_t r, uint8_t g, uint8_t b, uint8_t additive, uint8_t mode);
}

namespace {
bool GlowOn() {
  static const int sTest = [] {
    const char* e = std::getenv("XD_GLOW");
    return e == nullptr ? -1 : (e[0] == '0' ? 0 : 1);
  }();
  if (sTest >= 0) return sTest != 0;
  return es::Global().Bool("video.cutscene_glow").Get();
}
bool Log() {
  static const bool sOn = [] { const char* e = std::getenv("XD_BLUR_LOG"); return e != nullptr && e[0] == '1'; }();
  return sOn;
}
}

extern "C" void PortXD_ScriptGlowStart(float scale, uint8_t r, uint8_t g, uint8_t b, uint8_t additive, uint8_t mode) {
  const bool on = GlowOn();
  if (Log()) {
    std::fprintf(stderr, "[glow] a cutscene starts a glow (scale %.2f, colour %u/%u/%u, %s, mode %u): %s\n", scale, r, g, b,
                 additive != 0 ? "added" : "subtracted", mode, on ? "drawn" : "left out (setting off)");
  }
  if (on) scriptGlowStart(scale, r, g, b, additive, mode);
}
