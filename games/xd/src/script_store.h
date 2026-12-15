#pragma once
#include <script_host.h>

namespace xd::scriptstore {

void RegisterSaveExt();
void RegisterApis(engine::script::Host& host);
void Describe(void* record, engine::script::Value& v);
bool FindInBoxes(void* pokemon, int& box, int& place);

}
