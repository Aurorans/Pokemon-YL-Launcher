#pragma once

#include <cstdint>
#include <vector>

namespace engine::mods {
struct DataChange;
}

namespace xd::deckhidden {
void Load(const std::vector<engine::mods::DataChange>& changes);
void Registered(uint32_t kind, uint32_t id);
}
