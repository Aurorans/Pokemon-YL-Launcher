#include "xd_held_items.h"
#include "xd_mod_battle.h"

extern "C" {
uint16_t PortXD_Gen4GetSoubi(void*);
uint32_t fightOutPokemonGetSoubiItemDataId(void*);
uint32_t fightOutPokemonGetSoubiItemSoubiDataId(void*);
uint16_t fightOutPokemonGetTokuseiDataId(void*);
bool PortXD_ItemEmbargo(void*);

}

xd::helditems::Kind xd::helditems::ActiveFor(void* holder) {
  if (!holder || !Loaded()) return Kind::None;
  const auto kind = Of(fightOutPokemonGetSoubiItemDataId(holder));
  if (kind == Kind::None || fightOutPokemonGetTokuseiDataId(holder) == 103 ||
      PortXD_ItemEmbargo(holder) || xd::modbattle::SoubiKind(holder, 1) == 0) return Kind::None;
  return kind;
}

extern "C" {
static bool HasChoiceItem(void* holder) {
  using xd::helditems::Kind;
  const auto kind = xd::helditems::ActiveFor(holder);
  return kind == Kind::ChoiceScarf || kind == Kind::ChoiceSpecs;
}

uint16_t PortXD_ChoiceMenuSoubi(void* holder) {
  return HasChoiceItem(holder) ? 0x1D : static_cast<uint16_t>(fightOutPokemonGetSoubiItemSoubiDataId(holder));
}

uint32_t PortXD_ChoiceLockSoubi(void* holder) {
  return HasChoiceItem(holder) ? 0x1D : PortXD_Gen4GetSoubi(holder);
}

bool PortXD_AssaultVestBlocks(void* holder, uint16_t move, uint16_t power) {
  return power == 0 && move != 402 && xd::helditems::ActiveFor(holder) == xd::helditems::Kind::AssaultVest;
}
}
