#include "xd_pack_motions.h"

#include <game/gcdata.h>
#include <game/gcptr.h>
#include <game/gsmodellayout.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" {
void GSmodelSetAnimIndex(_GSmodel* model, u32 index);
void GSmodelSetAnimFrame(_GSmodel* model, f32 frame);
void GSmodelSetAnimRate(_GSmodel* model, f32 rate);
void GSmodelStartAnimation(_GSmodel* model);
u32 GSmodelCanAnimate(_GSmodel* model);
}

namespace xd::motions {
namespace {

constexpr u32 kMagic = 0x58444D31u;
constexpr u32 kMostSlots = 256;

struct Found {
  u8* list = nullptr;
  u32 count = 0;
  const u8* entry = nullptr;
};

bool Find(_GSmodel* model, const char* kind, Found& out) {
  if (model == nullptr || kind == nullptr || GSmodelCanAnimate(model) == 0) return false;
  const GSmodelLayout* lay = reinterpret_cast<const GSmodelLayout*>(model);
  const u8* set = static_cast<const u8*>(lay->set);
  if (set == nullptr) return false;
  u8* list = static_cast<u8*>(pc_ptr32(gc_rd32(set + 4)));
  if (list == nullptr) return false;
  u32 n = 0;
  while (n < kMostSlots && gc_rd32(list + 4 * n) != 0) n++;
  static const bool findLog = std::getenv("XD_PACK_FIND_LOG") != nullptr;
  if (findLog) std::fprintf(stderr, "[pack motions] list %u words, game counted %u, marker %08X\n", n, static_cast<unsigned>(lay->animCount), gc_rd32(list + 4 * (n + 1)));
  if (n == 0 || n >= kMostSlots || n != lay->animCount) return false;
  if (gc_rd32(list + 4 * (n + 1)) != kMagic) return false;
  const u8* tab = static_cast<const u8*>(pc_ptr32(gc_rd32(list + 4 * (n + 2))));
  if (tab == nullptr) return false;
  const u32 m = gc_rd32(tab);
  char want[4] = {' ', ' ', ' ', ' '};
  for (int c = 0; c < 4 && kind[c] != 0; c++) want[c] = kind[c];
  for (u32 i = 0; i < m && i < 16; i++) {
    const u8* e = tab + 4 + 20 * i;
    if (std::memcmp(e, want, 4) == 0 && gc_rd32(e + 16) != 0) {
      out.list = list, out.count = n, out.entry = e;
      return true;
    }
  }
  return false;
}

}

bool Has(_GSmodel* model, const char* kind, Info* info) {
  Found f;
  if (!Find(model, kind, f)) return false;
  if (info != nullptr) {
    info->frames = gc_rdf32(f.entry + 4);
    info->stride = gc_rdf32(f.entry + 8);
    info->measured = (gc_rd32(f.entry + 12) & 1) != 0;
  }
  return true;
}

bool Play(_GSmodel* model, const char* kind, float rate) {
  Found f;
  if (!Find(model, kind, f) || f.count < 2) return false;
  GSmodelSetAnimIndex(model, kLentSlot + 1);
  u8* slot = f.list + 4 * kLentSlot;
  u8 keep[4];
  std::memcpy(keep, slot, 4);
  std::memcpy(slot, f.entry + 16, 4);
  GSmodelSetAnimIndex(model, kLentSlot);
  std::memcpy(slot, keep, 4);
  GSmodelSetAnimFrame(model, 0.f);
  GSmodelSetAnimRate(model, rate);
  GSmodelStartAnimation(model);
  return true;
}

void Stop(_GSmodel* model, uint32_t slot) {
  if (model == nullptr || GSmodelCanAnimate(model) == 0) return;
  const GSmodelLayout* lay = reinterpret_cast<const GSmodelLayout*>(model);
  if (slot >= lay->animCount) return;
  GSmodelSetAnimIndex(model, slot == 0 ? 1 : 0);
  GSmodelSetAnimIndex(model, slot);
  GSmodelSetAnimFrame(model, 0.f);
  GSmodelSetAnimRate(model, 0.5f);
  GSmodelStartAnimation(model);
}

float RateFor(const Info& info, float units_per_frame, float scale) {
  if (!(info.stride > 0.f) || !(info.frames > 0.f) || !(scale > 0.f)) return 0.5f;
  const float ground_per_motion_frame = info.stride * scale / info.frames;
  return 0.5f * units_per_frame / ground_per_motion_frame;
}

}
