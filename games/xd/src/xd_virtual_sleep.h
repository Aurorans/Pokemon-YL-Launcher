//Sleep-Turn Implementation
#ifndef XD_VIRTUAL_SLEEP_H
#define XD_VIRTUAL_SLEEP_H

#include <data_mods.h>

#include <vector>

namespace xd::virtualsleep {

void Load(const std::vector<engine::mods::DataChange>& changes);
void Apply(void* pokemon);

}  // namespace xd::virtualsleep

#endif
//END