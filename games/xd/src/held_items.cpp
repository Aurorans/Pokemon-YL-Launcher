#include "xd_held_items.h"

#include "i18n.h"
#include "xd_gen_rules.h"
#include "xd_playthrough.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <iterator>
#include <string>
#include <string_view>

namespace xd::helditems {
namespace {
struct Item {
  Kind kind;
  const char* key;
  const char* name;
  const char* description;
  int gen;
};
constexpr Item kItems[] = {
    {Kind::LifeOrb, "Life Orb", "LIFE ORB", "Boosts move damage{00}at the cost of HP.", 4},
    {Kind::ToxicOrb, "Toxic Orb", "TOXIC ORB", "Badly poisons the{00}holder in battle.", 4},
    {Kind::FlameOrb, "Flame Orb", "FLAME ORB", "Burns the holder{00}in battle.", 4},
    {Kind::ChoiceScarf, "Choice Scarf", "CHOICE SCARF", "Boosts Speed but{00}allows only one move.", 4},
    {Kind::ChoiceSpecs, "Choice Specs", "CHOICE SPECS", "Boosts Sp. Atk but{00}allows only one move.", 4},
    {Kind::AssaultVest, "Assault Vest", "ASSAULT VEST", "Boosts Sp. Def but{00}blocks status moves.", 6},
    {Kind::WideLens, "Wide Lens", "WIDE LENS", "Slightly boosts move{00}accuracy.", 4},
    {Kind::ZoomLens, "Zoom Lens", "ZOOM LENS", "Boosts accuracy when{00}the holder moves later.", 4},
    {Kind::FocusSash, "Focus Sash", "FOCUS SASH", "Survives one hit at full{00}HP, then it is used up.", 4},
    {Kind::ExpertBelt, "Expert Belt", "EXPERT BELT", "Boosts super-effective{00}move damage.", 4},
    {Kind::Eviolite, "Eviolite", "EVIOLITE", "Boosts Defense and{00}Sp. Def if able to evolve.", 5},
    {Kind::BlackSludge, "Black Sludge", "BLACK SLUDGE", "Restores Poison-type HP,{00}hurts other types.", 4},
    {Kind::MuscleBand, "Muscle Band", "MUSCLE BAND", "Boosts physical move{00}damage.", 4},
    {Kind::WiseGlasses, "Wise Glasses", "WISE GLASSES", "Boosts special move{00}damage.", 4},
    {Kind::WeaknessPolicy, "Weakness Policy", "WEAKNESS POLICY", "Raises Attack and Sp. Atk{00}when hit super-effectively.", 6},
    {Kind::RockyHelmet, "Rocky Helmet", "ROCKY HELMET", "Hurts an attacker that{00}makes contact.", 5},
    {Kind::AirBalloon, "Air Balloon", "AIR BALLOON", "Floats until a hit pops it.", 5},
};
constexpr int kCouponPrice = 6000;
std::array<uint16_t, std::size(kItems)> sIds{};
std::vector<uint16_t> sDeskItems;
const std::vector<uint16_t> kNoItems;

std::string Quote(std::string_view value) {
  std::string quoted = "\"";
  for (const char c : value) {
    switch (c) {
      case '\\': quoted += "\\\\"; break;
      case '"': quoted += "\\\""; break;
      case '\n': quoted += "\\n"; break;
      case '\r': quoted += "\\r"; break;
      case '\t': quoted += "\\t"; break;
      default: quoted += c; break;
    }
  }
  return quoted + '"';
}
}

void Prepare(std::vector<engine::mods::DataModFile>& files) {

  std::string data = "{\"add\":{\"items\":{";
  for (const Item& item : kItems) {
    if (item.kind != Kind::LifeOrb) data += ',';
    data += Quote(item.key) + ":{\"copy\":\"#254\",\"price\":100,\"coupon\":" +
        std::to_string(kCouponPrice) + ",\"text\":{\"name\":" + Quote(engine::i18n::Tr(item.name)) +
        ",\"doc\":" + Quote(engine::i18n::Tr(item.description)) + "}}";
  }
  data += "}}}";
  files.push_back({kModId, "Held Battle Items", "held_battle_items/items.json", std::move(data), true});
}

void AfterLoad(const engine::mods::LoadResult& result) {
  sIds.fill(0);
  sDeskItems.clear();
  for (const auto& row : result.addedRows) {
    if (row.mod != kModId || row.table != "item_data_prime" || row.id > UINT16_MAX) continue;
    for (size_t i = 0; i < std::size(kItems); ++i) {
      if (row.key == kItems[i].key) sIds[i] = static_cast<uint16_t>(row.id);
    }
  }
  if (std::find(sIds.begin(), sIds.end(), 0) != sIds.end()) return;
  sDeskItems.assign(sIds.begin(), sIds.end());
  std::fprintf(stderr, "[held items] item IDs:");
  for (uint16_t id : sIds) std::fprintf(stderr, " %u", unsigned{id});
  std::fprintf(stderr, "\n");
}

bool Loaded() { return !sDeskItems.empty(); }

uint32_t Id(Kind kind) {
  if (!Loaded()) return 0;
  for (size_t i = 0; i < std::size(kItems); ++i) if (kItems[i].kind == kind) return sIds[i];
  return 0;
}

Kind Of(uint32_t item) {
  if (!Loaded() || item == 0) return Kind::None;
  for (size_t i = 0; i < std::size(kItems); ++i) {
    if (sIds[i] == item && xd::pt::HeldBattleItemsActive() && xd::rulegen::AtLeast(kItems[i].gen)) return kItems[i].kind;
  }
  return Kind::None;
}

const std::vector<uint16_t>& CatalogIds() { return sDeskItems; }

const std::vector<uint16_t>& DeskItems() {
  static std::vector<uint16_t> listed;
  listed.clear();
  if (!Loaded() || !xd::pt::HeldBattleItemsShopAvailable() || !xd::rulegen::AtLeast(4)) return kNoItems;
  for (size_t i = 0; i < std::size(kItems); ++i) if (xd::rulegen::AtLeast(kItems[i].gen)) listed.push_back(sIds[i]);
  return listed;
}

}
