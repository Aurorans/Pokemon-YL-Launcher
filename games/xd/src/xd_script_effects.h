#ifndef XD_SCRIPT_EFFECTS_H
#define XD_SCRIPT_EFFECTS_H

#include <mods.h>

#include <string>

namespace xd::scripteffects {

engine::mods::ScriptVerdict Judge(const std::string& file, const std::string& text);
void Install();

}

#endif
