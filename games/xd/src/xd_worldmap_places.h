#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace xd::worldmap {

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& out);
std::string PlaceNameOfFloor(uint32_t floor);

}
