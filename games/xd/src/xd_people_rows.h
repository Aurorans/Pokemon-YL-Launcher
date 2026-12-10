#ifndef XD_PEOPLE_ROWS_H
#define XD_PEOPLE_ROWS_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace engine::mods {
struct DataCatalog;
}

namespace xd::people {

using EntryReader = std::function<bool(const std::string& archive, const std::string& entry, std::vector<uint8_t>& out)>;

bool UsesModelRows(const std::string& text);
bool ResolveRows(const engine::mods::DataCatalog& catalog, const EntryReader& read, std::string& text, const std::string& who);
void Reset();
int MapPart(uint32_t modelId, int part);
bool HasParts();

}

#endif
