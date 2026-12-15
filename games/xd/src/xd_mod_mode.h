#ifndef XD_MOD_MODE_H
#define XD_MOD_MODE_H

#include <cstddef>
#include <string>

namespace xd::modmode {

struct Entry {
  std::string mod, id, label, info, room;
  int entrance = 0;
  int story = 0;
};

bool Add(const Entry& e, std::string& why);
void ClearMod(const std::string& mod);
size_t Count();
const Entry* At(size_t i);

const std::string& Active();
std::string FolderOf(const std::string& modAndId);

bool Enter(size_t i);
bool Leave();

void MenuTopFloorLink(int floor, int pos);
void Frame();

}

#endif
