#pragma once
#include <cstdint>
#include <string>

namespace xd::mail {
constexpr uint32_t kFirst = 0x100;
void Frame();
int32_t NumberOf(const std::string& mod, const std::string& name);
}
