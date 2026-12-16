#ifndef XD_MOD_LOOKS_H
#define XD_MOD_LOOKS_H

#include <cstdint>
#include <string>
#include <vector>

namespace xd::modlooks {

struct Person { uint32_t group = 0, person = 0; int need = 1; };
struct Trainer { uint32_t trainer = 0; std::string named; int need = 1; uint32_t firstBattle = 0, lastBattle = 0xFFFF; };
struct Set {
  std::string mod, levelFn;
  std::vector<Person> people;
  std::vector<Trainer> trainers;
};

std::string Register(const Set& set);
void Clear();

}

#endif
