#ifndef XD_PACK_MOTIONS_H
#define XD_PACK_MOTIONS_H

#include <cstdint>

struct _GSmodel;

namespace xd::motions {

struct Info {
  float frames = 0.f;
  float stride = 0.f;
  bool measured = false;
};

inline constexpr uint32_t kLentSlot = 0;

bool Has(_GSmodel* model, const char* kind, Info* info = nullptr);
bool Play(_GSmodel* model, const char* kind, float rate);
void Stop(_GSmodel* model, uint32_t slot = 0);
float RateFor(const Info& info, float units_per_frame, float scale = 1.f);

}

#endif
