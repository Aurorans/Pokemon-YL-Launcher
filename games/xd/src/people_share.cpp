#include <game/peoplework.h>

#include <cstdint>

namespace xd::people {

uint32_t ObjectOf(const void* work) { return work != nullptr ? static_cast<const PeopleWorkLayout*>(work)->objectID : 0u; }
bool InUse(const void* work) { return work != nullptr && static_cast<const PeopleWorkLayout*>(work)->used != 0 && static_cast<const PeopleWorkLayout*>(work)->model != nullptr; }
bool OwnsFile(const void* work) { return work != nullptr && static_cast<const PeopleWorkLayout*>(work)->ownsRes != 0; }
void DontOwnFile(void* work) {
  if (work != nullptr) static_cast<PeopleWorkLayout*>(work)->ownsRes = 0;
}

}
