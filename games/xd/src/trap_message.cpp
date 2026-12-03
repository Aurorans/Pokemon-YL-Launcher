#include "xd_trap_message.h"

#include "xd_gen4.h"

#include <i18n.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

extern "C" {
void* PortXD_GameAddress(uint32_t gcAddress);
void PortXD_AddScriptBlock(uint32_t gcAddress, void* bytes, uint32_t size);
void fightSeq_CallWazaSeq(void* seq);
void fightOutPokemonSetIdBuffJoutaiDataId(void* fop, uint16_t id, uint16_t value);
void fightMsgctrlSetValue(int32_t id, uintptr_t value);
uint32_t wazaDB_GetName(uint16_t id);
const uint16_t* GSmsgGetGSchar(uint32_t id);
extern uint8_t ServerWork[8];
}

namespace {
constexpr uint32_t kBank = 0x7D0u << 20;
constexpr uint32_t kTextTrap = 0xBF50;
constexpr uint32_t kBlock = 0x8F008000u;
constexpr uint32_t kAddShime = 0x804177A7u;
constexpr uint16_t kShimeMoves[6] = {20, 35, 83, 128, 250, 328};
uint16_t sTrapMove = 0;
uint8_t sScript[0x40];
bool sInstalled = false, sTried = false;

bool Install() {
  if (sTried) return sInstalled;
  sTried = true;
  const auto* src = static_cast<const uint8_t*>(PortXD_GameAddress(kAddShime));
  if (src == nullptr || src[0] != 0x46 || src[7] != 0x14 || src[12] != 0x13 || src[17] != 0x3D) return false;
  std::memcpy(sScript, src, 7);
  sScript[7] = 0x11;
  const uint32_t msg = kBank | kTextTrap;
  sScript[8] = static_cast<uint8_t>(msg >> 24), sScript[9] = static_cast<uint8_t>(msg >> 16), sScript[10] = static_cast<uint8_t>(msg >> 8), sScript[11] = static_cast<uint8_t>(msg);
  std::memcpy(sScript + 12, src + 12, 6);
  PortXD_AddScriptBlock(kBlock, sScript, 18);
  sInstalled = true;
  return true;
}

bool OwnMove(uint16_t move) {
  for (uint16_t m : kShimeMoves) {
    if (m == move) return true;
  }
  return false;
}
}

extern "C" void PortXD_TrapSetIdBuff(void* fop, uint16_t id, uint16_t value) {
  if (id == 0xE) sTrapMove = value;
  fightOutPokemonSetIdBuffJoutaiDataId(fop, id, value);
}

extern "C" void PortXD_TrapCallWazaSeq(void* seq) {
  const uint16_t move = sTrapMove;
  sTrapMove = 0;
  if (move != 0 && !OwnMove(move) && seq == PortXD_GameAddress(kAddShime) && xd::gen4::Loaded() && Install()) {
    fightMsgctrlSetValue(0xD, reinterpret_cast<uintptr_t>(GSmsgGetGSchar(wazaDB_GetName(move))));
    std::fprintf(stderr, "[trap] move %u is not one of the game's six trapping moves: its own message\n", move);
    seq = PortXD_GameAddress(kBlock);
  }
  fightSeq_CallWazaSeq(seq);
}

namespace xd::trap {
void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts) {
  if (!xd::gen4::Loaded()) return;
  texts.emplace_back(kBank | kTextTrap, engine::i18n::Tr("{0F} was trapped by {0D}!"));
}
}
