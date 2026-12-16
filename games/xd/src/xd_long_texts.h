#ifndef XD_LONG_TEXTS_H
#define XD_LONG_TEXTS_H

#include <data_mods.h>

#include <cstdint>
#include <vector>

namespace xd::longtext {
void Install(const std::vector<engine::mods::TextChange>& texts);
}

extern "C" void* PortXD_LongTextBank(void* bank);
extern "C" void PortXD_MsgClose(uintptr_t bank);
extern "C" void PortXD_RoomMsgOpen(void* bank);

#endif
