#ifndef ENGINE_MAKE_TOOLS_H
#define ENGINE_MAKE_TOOLS_H

#include <cstdint>
#include <string>
#include <vector>

namespace engine::make {

std::vector<uint8_t> TigaEdit(const std::vector<uint8_t>& script, const std::string& plan, uint32_t textBase, std::string& error, bool& wrongDisc);
bool TigaPlanTexts(const std::string& plan, std::vector<std::string>& texts, std::string& error);
std::vector<uint8_t> MessageBankAdd(const std::vector<uint8_t>& bank, uint32_t firstKey, const std::vector<std::string>& texts, std::string& error);

}

#endif
