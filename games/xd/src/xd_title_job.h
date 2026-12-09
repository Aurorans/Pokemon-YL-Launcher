#pragma once

#include <dolphin/pad.h>

#include <functional>
#include <string>
#include <vector>

namespace xd::titlejob {

void Ask(const char* name, std::function<void()> job);
bool Pending();
bool Running();
void Drive(PADStatus* status, bool titleOpen, int select);

}

namespace xd::titlepc {
struct Pick { int box = 0, place = 0; };
void Open(int want, const char* header, std::function<std::string(const Pick&)> why, std::function<void(const std::vector<Pick>&)> done, std::vector<Pick> initial = {});
void TestDue();
}
