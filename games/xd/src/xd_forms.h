#ifndef XD_FORMS_H
#define XD_FORMS_H

#include <mods.h>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace xd::forms {

enum class Kind : uint8_t { None, Alola, Mega, Primal, Battle, Cosmetic, Plate };

struct Form {
  uint32_t row = 0;
  uint32_t base = 0;
  Kind kind = Kind::None;
  uint32_t stone = 0;
  uint32_t move = 0;
  uint32_t moveLevel = 0;
  std::string key;
};

void Load(const engine::mods::LoadResult& result);
bool Loaded();
const std::vector<Form>& All();
uint32_t BaseOf(uint32_t row);
uint32_t AlolaEvolution(uint32_t current, uint32_t held, uint32_t result);
bool LycanrocForms(uint32_t& base, uint32_t& midnight, uint32_t& dusk);
bool IsForm(uint32_t row);
uint32_t VariantOf(uint32_t row);
uint32_t SpeciesBaseOf(uint32_t row);
uint32_t CharmItem();
uint32_t GlassItem();
uint32_t GlassTarget(uint32_t row);
bool GlassBase(uint32_t row);
int32_t (*GlassUse(uint32_t item))(uint16_t, int*);
uint32_t CatalogItem();
int RotomIndex(uint32_t row);
uint32_t RotomRow(int index);
int32_t (*CatalogUse(uint32_t item))(uint16_t, int*);
uint32_t PatchItem();
const std::vector<uint32_t>& MemoryItems();
std::vector<uint32_t> PlateItems();
uint32_t PlateFormRow(uint32_t base, uint32_t item);
bool IsPlateRow(uint32_t row);
bool PlateBoosts(uint32_t item, uint32_t moveType);
void PlateSyncOne(void* pokemon);
void PlateFrame();
void RandomLook(void* pokemon, uint32_t pid);
uint32_t PickLook(uint32_t row, uint32_t pid, bool force);
size_t LookSpecies();
uint32_t SexLookRow(uint32_t row, uint32_t pid);
void SexLookSync(void* pokemon);
size_t SexLookSpecies();
uint32_t ShopSpareRows();
bool Gen4DeskPages();
void SetShopSpareRowsAdded(bool added);
bool ShopSpareRowsAdded();
void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts);

bool MegaRule();
void MoveFrame();
int32_t AddedTutorRow(int32_t waza);
const Form* MoveMegaOf(uint32_t baseRow);
void BattleEnded();
void TurnStart();
void FriendMega(void* fop);
bool TakeChoiceMega(void* fop);
void SetFriendApplying(bool on);
void EntryPrimal(void* fop);
void BattleFormEntry(void* fop);
void BattleFormTurnEnd();
void BattleFormMove(void* attacker, uint16_t move, bool kingsShield, bool damaging);
bool MiniorInMeteor(void* fop);
void BattleFormHit(void* attacker, void* defender, uint16_t move, bool ko);
bool AshGreninja(void* fop);
bool DisguiseIntact(void* defender);
void DisguiseBust(void* defender);

}

#endif
