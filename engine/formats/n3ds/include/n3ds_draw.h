#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace n3ds {

struct DrawArgs {
  std::string out;
  std::string giveup_file;
  std::string crash_note;
  int max_rounds = 1;
  size_t max_chars = 24000;
  std::function<int(const std::vector<std::string>& items, const std::string& tag)> run;
  std::function<bool()> cancelled;
  std::function<void(const std::string&)> log;
};

std::vector<std::string> draw_items(const DrawArgs& d, const std::vector<std::string>& items, const std::vector<std::string>& names, const std::string& tag, int runs);

std::map<std::string, char> read_giveup(const std::string& file);

}
