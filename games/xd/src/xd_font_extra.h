#pragma once

#include <cstdint>

namespace xd::fontx {

uint16_t GameChar(uint32_t c);
bool Has(uint32_t c);

}

extern "C" void PortXD_FontExtraNote(const void* fontTable);
extern "C" void PortXD_FontExtraOpen(void);
