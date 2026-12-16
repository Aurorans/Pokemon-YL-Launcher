#pragma once
#include <cstdint>
#include <vector>

namespace pbr::graft {

struct HairFit {
  int head = -1;
  double height = 0.49;
  double depth = 0.06;
  double size = 1.04;
  int hat = 0;
  int replace = -1;
  int replaceVertices = 0;
  std::vector<int> vertices;
};

std::vector<uint8_t> graft_hair(const std::vector<uint8_t>& model, bool pkx, const std::vector<uint8_t>& donor, int donor_mesh, const HairFit& fit);

}
