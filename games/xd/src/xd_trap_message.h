#ifndef XD_TRAP_MESSAGE_H
#define XD_TRAP_MESSAGE_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace xd::trap {

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts);

}

#endif
