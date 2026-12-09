#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace xd::realwin {

enum class Win {
  Field,
  Menu,
};

bool Ready();

bool Say(Win win, const std::string& text);
int YesNo(Win win, const std::string& text, bool startOnNo, bool low = false);
int Choose(Win win, const std::string& text, const std::vector<std::string>& rows, int start, bool cancel, bool low = false);

void Queue(const char* name, std::function<bool()> when, std::function<void()> job, bool held = false);
bool Busy();
bool SwallowInput();
void Frame();
void TestPress(uint16_t& buttons);

bool FieldCalm();
void HoldHero(bool on);

int Rule(const std::string& text);

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& out);

}
