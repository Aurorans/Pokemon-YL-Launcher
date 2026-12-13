#ifndef XD_XG_RESTORE_H
#define XD_XG_RESTORE_H

#include <mods.h>

#include <string>
#include <vector>

namespace xd::xg::restore {

void Prepare(engine::mods::LoadOptions& options);
bool Prepared();
std::string PlainDiscFile(std::string& why);
std::string LayerText();

bool MakeData(const engine::mods::DataCatalog& catalog, const engine::mods::EntryReader& read, std::vector<engine::mods::DataModFile>& out,
              std::string& error);

void AfterLoad(const engine::mods::LoadResult& result);

}

#endif
