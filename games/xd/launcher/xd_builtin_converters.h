#ifndef XD_BUILTIN_CONVERTERS_H
#define XD_BUILTIN_CONVERTERS_H

#include <filesystem>

struct XdLanguagesExit {
  int code;
};

namespace xd {
void RegisterBuiltinConverters();
std::filesystem::path BuiltinListsFolder();
}

#endif
