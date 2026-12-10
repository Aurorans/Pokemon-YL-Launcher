#pragma once
#include <cstdint>
#include <vector>

namespace pbr {
namespace portrait {

struct Picture {
  int w = 0, h = 0;
  std::vector<uint8_t> rgba;
};

Picture fit_head(const Picture& head, int width, int height, float cut_fraction = 0.84f);

Picture read_blob(const std::vector<uint8_t>& file);
std::vector<uint8_t> write_blob(const Picture& p);

Picture fill_frames(const Picture& original, const Picture heads[3]);

}
}
