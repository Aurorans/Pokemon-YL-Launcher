#ifndef XD_HELD_ITEMS_H
#define XD_HELD_ITEMS_H

#include <mods.h>

#include <cstdint>
#include <vector>

namespace xd::helditems {

enum class Kind { None, LifeOrb, ToxicOrb, FlameOrb, ChoiceScarf, ChoiceSpecs,
                  AssaultVest, WideLens, ZoomLens, FocusSash, ExpertBelt, Eviolite, BlackSludge, MuscleBand, WiseGlasses, WeaknessPolicy, RockyHelmet, AirBalloon };
constexpr uint32_t kDeskTitle = 0xBF37;
constexpr const char* kModId = "held_battle_items";

void Prepare(std::vector<engine::mods::DataModFile>& files);
void AfterLoad(const engine::mods::LoadResult& result);
bool Loaded();
uint32_t Id(Kind kind);
Kind Of(uint32_t item);
Kind ActiveFor(void* holder);
const std::vector<uint16_t>& CatalogIds();
const std::vector<uint16_t>& DeskItems();

}
#endif
