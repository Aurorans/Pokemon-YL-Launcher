#ifndef XD_SHARP_TEXT_PIPE_H
#define XD_SHARP_TEXT_PIPE_H

#include "../../../platform/sdk/include/sdk_port.h"

#ifdef __cplusplus
#include <stdint.h>

extern "C" int PortXD_SharpTextOn;
extern "C" void PortXD_SharpGlyphQuad(float u0, float v0, float u1, float v1);

namespace port_sharp {
enum Kind : uint8_t { kOther = 0, kS16 = 1, kU32 = 2, kF32 = 3 };
struct Watch {
  int step = 0;
  float uv[8] = {};
};
inline Watch watch;
inline void Note(Kind k, float f = 0.0f) {
  static const Kind pattern[5] = {kS16, kS16, kU32, kF32, kF32};
  Watch& w = watch;
  if (pattern[w.step % 5] == k) {
    if (k == kF32) w.uv[(w.step / 5) * 2 + (w.step % 5 - 3)] = f;
    if (++w.step == 20) {
      w.step = 0;
      if (w.uv[0] == w.uv[4] && w.uv[2] == w.uv[6] && w.uv[1] == w.uv[3] && w.uv[5] == w.uv[7])
        PortXD_SharpGlyphQuad(w.uv[0], w.uv[1], w.uv[2], w.uv[5]);
    }
    return;
  }
  if (k == kS16) w.step = (w.step % 5 == 2) ? 2 : 1;
  else w.step = 0;
}
struct WGPipe {
  struct P8 { void operator=(uint8_t v) const { PortGX_PipeU8(v); if (PortXD_SharpTextOn) Note(kOther); } };
  struct P16 { void operator=(uint16_t v) const { PortGX_PipeU16(v); if (PortXD_SharpTextOn) Note(kS16); } };
  struct P32 { void operator=(uint32_t v) const { PortGX_PipeU32(v); if (PortXD_SharpTextOn) Note(kU32); } };
  struct P64 { void operator=(uint64_t v) const { PortGX_PipeU64(v); if (PortXD_SharpTextOn) Note(kOther); } };
  struct PF32 { void operator=(float v) const { PortGX_PipeF32(v); if (PortXD_SharpTextOn) Note(kF32, v); } };
  struct PF64 { void operator=(double v) const { PortGX_PipeF64(v); if (PortXD_SharpTextOn) Note(kOther); } };
  P8 u8, s8;
  P16 u16, s16;
  P32 u32, s32;
  P64 u64, s64;
  PF32 f32;
  PF64 f64;
};
inline WGPipe wgpipe;
}

#undef GXWGFifo
#define GXWGFifo (::port_sharp::wgpipe)
#endif

#endif
