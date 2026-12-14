#include "xd_gen4_xg.h"
#include "xd_deck_hidden_ability.h"
#include "xd_challenges.h"
#include "xd_xg.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>

class DeckPokemon {
public:
  static DeckPokemon* getDeckPokemonObj(uint32_t index);
};

extern "C" {
void floorMappingScript(void* res);
void deckRegister(uint32_t kind, uint32_t id);
void* wazaDataBiosGetPtr(uint16_t index);
uint32_t wazaDataBiosGetName(void* p);
uint8_t wazaDB_GetPp(uint16_t id);
uint16_t* GSmsgGetGSchar(uint32_t key);
extern uint32_t* waza_data_number;
int32_t GSfloorGetCurrent(void);
}

namespace {

bool On() { return xd::xg::On() && xd::challenges::Active(xd::xg::kMoveFixesRule); }

uint32_t Be32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }
uint16_t Be16(const uint8_t* p) { return static_cast<uint16_t>((p[0] << 8) | p[1]); }
void PutBe16(uint8_t* p, uint16_t v) { p[0] = static_cast<uint8_t>(v >> 8), p[1] = static_cast<uint8_t>(v); }

bool IsPushInt(const uint8_t* w) { return w[0] == 2 && (w[1] == 0 || w[1] == 1); }
void PatchLoop(uint8_t* data) {
  if (data == nullptr || std::memcmp(data, "TCOD", 4) != 0) return;
  const uint32_t size = Be32(data + 4);
  if (size < 64 || size > (16u << 20)) return;
  static const char kFunc[] = "battle_enter";
  bool named = false;
  for (uint32_t i = 0; i + sizeof kFunc <= size && !named; i++) named = std::memcmp(data + i, kFunc, sizeof kFunc) == 0;
  if (!named) return;
  uint8_t* found = nullptr;
  int matches = 0;
  for (uint32_t o = 0; o + 7 * 4 <= size; o += 4) {
    const uint8_t* w = data + o;
    if (!IsPushInt(w) || Be32(w + 4) != 0) continue;
    if (w[8] != 4 || (w[9] & 15) != 1) continue;
    if (!IsPushInt(w + 12) || Be32(w + 16) != 0) continue;
    if (w[20] != 11) continue;
    if (w[24] != 3 || (w[25] & 15) != 1 || Be16(w + 26) != Be16(w + 10)) continue;
    found = data + o + 16;
    matches++;
  }
  if (matches != 1) {
    std::fprintf(stderr, "[xg cds] a script with battle_enter: %d places look like the machine's loop: left as it is\n", matches);
    return;
  }
  found[3] = 1;
  std::fprintf(stderr, "[xg cds] the Battle CD machine's loop (floor %d, script function battle_enter): 0 -> 1, as on the retail disc\n",
               GSfloorGetCurrent());
}

struct Row {
  uint16_t row;
  uint32_t hash;
};
constexpr Row kRows[] = {
    {25, 0xE71D0338u}, {26, 0x2D3F38ABu}, {27, 0x45660348u}, {28, 0x8FA59756u}, {29, 0x7ACE8877u}, {30, 0x67DA7A5Cu},
    {31, 0xAC14245Au}, {41, 0x20DA0B02u}, {42, 0x208E800Bu}, {43, 0xA34B6562u}, {44, 0x7E7EDA27u}, {45, 0xE87960A7u},
    {46, 0xD0936094u}, {47, 0xCB4395A2u}, {48, 0xBE954792u}, {49, 0x94545F10u}, {50, 0xB246E7E9u}, {51, 0xCA73948Fu},
    {52, 0x8FB408F6u}, {53, 0x5D9CAFCCu}, {54, 0xFA99CE15u}, {55, 0x43C6FE82u}, {56, 0x22B6325Du}, {57, 0x09DA66C9u},
    {58, 0x8C74DE61u}, {59, 0xE2CF0FACu}, {60, 0xD1A0D2D5u}, {61, 0xF84B2F11u}, {62, 0xBB237CCBu}, {63, 0x03712F30u},
    {64, 0x2E009B8Cu}, {65, 0xA9A69DF6u}, {66, 0x01014A8Bu}, {67, 0x74BDCE83u}, {68, 0x3449897Fu}, {69, 0x594CB675u},
    {70, 0x94D96B20u}, {71, 0x2ED22EE1u}, {72, 0xCB657BC7u}, {73, 0xD5FE838Fu}, {74, 0xD4A6CE42u}, {75, 0x30A66EC8u},
    {76, 0x327415CEu}, {77, 0x6721AB71u}, {78, 0x9698D954u}, {79, 0xCDE6AFFCu}, {80, 0x366D7F7Cu}, {81, 0xD53AFEF4u},
    {82, 0xB67FC948u}, {83, 0xAA5EFBFCu}, {84, 0x248A6F05u}, {85, 0x39CAA3CDu}, {86, 0x6AE33AD8u}, {87, 0x121B54CEu},
    {88, 0x97F79E15u}, {89, 0xED6271C8u}, {90, 0x8EFE6784u}, {91, 0xE86870E8u}, {92, 0xE86870E8u}, {93, 0xC8C6B14Du},
    {94, 0xB7A3F886u}, {95, 0xEE979757u}, {96, 0x139243E1u}, {97, 0x139243E1u}, {98, 0x9C79469Au}, {99, 0xDBC2B475u},
    {100, 0xEAFF83FAu}, {101, 0x9CE42314u}, {102, 0xA290DC4Bu}, {103, 0xD2006E5Du}, {104, 0xFCBDE1E2u}, {105, 0x0159DCF9u},
    {106, 0x7FD03D7Au}, {107, 0x9D74567Au}, {108, 0x6126F949u}, {109, 0x6D74BD26u}, {110, 0xEEA150A1u}, {111, 0x03B8CBE8u},
    {112, 0x27FAAA2Cu}, {113, 0xFC863060u}, {114, 0x39EF16B6u}, {115, 0x0A2630C2u}, {116, 0x89DE8513u}, {117, 0x3BB994A0u},
    {122, 0x37612633u}, {123, 0x0DCC71D9u}, {124, 0x40BB6445u}, {125, 0x330886CCu}, {126, 0x9E8D0D81u}, {127, 0x195668C3u},
    {128, 0x3D26A11Cu}, {129, 0xB95D8E01u}, {130, 0xAB5CA2D9u}, {131, 0x81162E16u}, {132, 0xD640CC7Eu}, {133, 0x2B971996u},
    {134, 0x1E9F1811u}, {135, 0xD977FAB7u}, {136, 0x668F5314u}, {137, 0xF4DB545Fu}, {138, 0xB5D74526u}, {139, 0x9EDE2A79u},
    {140, 0x918D66B9u}, {141, 0xE6EE8107u}, {142, 0xA23945B5u}, {143, 0x1E9F1811u}, {144, 0xD977FAB7u}, {145, 0x668F5314u},
    {146, 0x1FB1636Bu}, {147, 0x073E8739u}, {148, 0x4FD18034u}, {149, 0x87B2E30Cu}, {150, 0xF9759671u}, {151, 0x81C69E8Eu},
    {152, 0x7A20D683u}, {153, 0x4719F32Au}, {154, 0x303DC223u}, {155, 0xAFC2C4E7u}, {156, 0xB5A36270u}, {157, 0x551DE182u},
    {158, 0xFF718429u}, {159, 0xE9683B08u}, {160, 0xEC5ADF78u}, {161, 0xCEECBFC9u}, {162, 0xC1E357C8u}, {163, 0x17F7A53Cu},
    {164, 0x9CF1CA07u}, {165, 0x701D3A53u}, {166, 0x71512564u}, {167, 0x115A6D4Eu}, {168, 0x2C7C0E01u}, {169, 0xE494181Cu},
    {170, 0xF301639Cu}, {171, 0xC540B8E6u}, {172, 0x21F0DCB7u}, {173, 0xBA25258Du}, {174, 0x96C91F1Du}, {175, 0xCE4C6D29u},
    {176, 0xEC55013Eu}, {177, 0x6DCDDBE6u}, {179, 0x57A9A911u}, {180, 0xEC55013Eu}, {181, 0x6DCDDBE6u}, {182, 0x9ECDFDD1u},
    {183, 0xBA25258Du}, {184, 0xF301639Cu}, {185, 0xC540B8E6u}, {186, 0x4A4CA5F1u}, {187, 0xD52DCF08u}, {188, 0xF630F7B8u},
    {189, 0x9A5C3EA8u}, {190, 0xFD60B5F3u}, {191, 0x715DC024u}, {192, 0x9A5C3EA8u}, {193, 0xFD60B5F3u}, {194, 0x715DC024u},
    {195, 0xF790A87Cu}, {196, 0x96519AC3u}, {197, 0x85F84074u}, {198, 0xB4B0CB4Bu}, {199, 0x264B0CB9u}, {200, 0xDFE6482Bu},
    {201, 0x9B19ECAFu}, {202, 0x8D1AAF24u}, {203, 0x21A64572u}, {204, 0xE9B3DD14u}, {205, 0x7B6D72A7u}, {206, 0xDCE0B9B1u},
    {207, 0x15E73712u}, {208, 0x4CA3AC9Cu}, {209, 0x48554522u}, {210, 0x1348F2D8u}, {211, 0x7AF8A02Au}, {212, 0x086FC680u},
    {213, 0x5ADFD95Bu}, {214, 0xD686FCFFu}, {215, 0x4B236054u}, {216, 0xC23EBC81u}, {217, 0x2BBFD0CDu}, {218, 0x66DC707Bu},
    {219, 0x14912290u}, {220, 0xCF7F2F19u}, {221, 0x086FC680u}, {222, 0xC6A4096Du}, {223, 0xE8E04DA6u}, {224, 0xA83D87E6u},
    {225, 0xC45D9B9Au}, {226, 0xC79C806Au}, {227, 0x899B27C4u}, {228, 0xFE4FA38Eu}, {229, 0xC4AB4998u}, {230, 0x20385ACDu},
    {231, 0xC11EA081u}, {232, 0x2602FD6Fu}, {233, 0xC507BCB6u}, {234, 0xB74A99B8u}, {235, 0x50B7A15Au}, {236, 0x09DD3E1Bu},
    {237, 0x68FD77ECu}, {238, 0xAA89FD2Au}, {239, 0x0C3756E2u}, {240, 0x727EC9D3u}, {241, 0xFF001699u}, {242, 0xEA744AE8u},
    {243, 0xA7EB33BFu}, {244, 0xAC7E9654u},
};

uint32_t RowHash(const uint8_t* r) {
  const uint16_t v[7] = {Be16(r), r[2], Be16(r + 4), Be16(r + 0x14), Be16(r + 0x16), Be16(r + 0x18), Be16(r + 0x1A)};
  uint32_t h = 0x811C9DC5u;
  for (uint16_t n : v) {
    for (uint8_t b : {static_cast<uint8_t>(n & 0xFF), static_cast<uint8_t>(n >> 8)}) h = (h ^ b) * 0x01000193u;
  }
  return h;
}

const std::map<std::string, int>& XgMoves() {
  static std::map<std::string, int> keys;
  static bool built = false;
  if (built) return keys;
  built = true;
  std::map<std::string, int> pp;
  const uint32_t n = waza_data_number != nullptr ? *waza_data_number : 0;
  for (uint32_t i = 1; i < n && i < 0x400; i++) {
    void* row = wazaDataBiosGetPtr(static_cast<uint16_t>(i));
    const uint16_t* text = row != nullptr ? GSmsgGetGSchar(wazaDataBiosGetName(row)) : nullptr;
    if (text == nullptr) continue;
    std::string name;
    for (int k = 0; k < 40 && text[k] != 0; k++) name += text[k] < 0x80 ? static_cast<char>(text[k]) : ' ';
    const std::string key = xd::gen4::xg::MoveKey(name);
    const int p = wazaDB_GetPp(static_cast<uint16_t>(i));
    if (key.empty() || p == 0) continue;
    const auto it = keys.find(key);
    if (it == keys.end() || p > pp[key]) keys[key] = static_cast<int>(i), pp[key] = p;
  }
  return keys;
}

struct StandIn {
  const char* move;
  const char* stand[2];
};
constexpr StandIn kStandIns[] = {
    {"METRONOME", {"Assist", ""}},          {"HOWL", {"Hone Claws", "Swords Dance"}},   {"FOLLOW ME", {"Helping Hand", "Wide Guard"}},
    {"PSYCH UP", {"Calm Mind", "Bulk Up"}}, {"MIND READER", {"Lock-On", ""}},           {"SELFDESTRUCT", {"Explosion", ""}},
    {"ROLLING KICK", {"Low Sweep", "Low Kick"}}, {"HYDRO CANNON", {"Hydro Pump", ""}},   {"FRENZY PLANT", {"Leaf Storm", "Solarbeam"}},
    {"BLAST BURN", {"Overheat", "Fire Blast"}}, {"GRUDGE", {"Destiny Bond", ""}},        {"VITAL THROW", {"Circle Throw", "Brick Break"}},
    {"THRASH", {"Outrage", ""}},            {"STRENGTH", {"Body Slam", ""}},            {"SPIDER WEB", {"Mean Look", ""}},
    {"SNATCH", {"Taunt", ""}},              {"SHARPEN", {"Hone Claws", "Swords Dance"}}, {"PAY DAY", {"Quick Attack", "Body Slam"}},
    {"EGG BOMB", {"Seed Bomb", "Body Slam"}}, {"DOUBLE KICK", {"Dual Chop", "Low Kick"}}, {"COVET", {"Knock Off", ""}},
};
int FindXg(const std::string& key) {
  const auto& t = XgMoves();
  const auto it = t.find(key);
  return it == t.end() ? -1 : it->second;
}
int StandInFor(uint16_t xdMove, const std::set<int>& used) {
  const std::string key = xd::gen4::xg::MoveKey(xd::gen4::xg::XdMoveNameOf(xdMove));
  for (const StandIn& s : kStandIns) {
    if (xd::gen4::xg::MoveKey(s.move) != key) continue;
    int first = -1;
    for (const char* alt : s.stand) {
      if (alt[0] == 0) continue;
      const int id = FindXg(xd::gen4::xg::MoveKey(alt));
      if (id < 0) continue;
      if (first < 0) first = id;
      if (used.count(id) == 0) return id;
    }
    return first;
  }
  return -1;
}

void FixRows() {
  if (DeckPokemon::getDeckPokemonObj(kRows[sizeof kRows / sizeof kRows[0] - 1].row) == nullptr) return;
  int fixed = 0, changed = 0, left = 0;
  for (const Row& r : kRows) {
    auto* row = reinterpret_cast<uint8_t*>(DeckPokemon::getDeckPokemonObj(r.row));
    if (row == nullptr || RowHash(row) != r.hash) {
      left++;
      continue;
    }
    std::set<int> used;
    uint16_t out[4] = {0, 0, 0, 0};
    int k = 0;
    for (int s = 0; s < 4; s++) {
      const uint16_t m = Be16(row + 0x14 + 2 * s);
      if (m == 0) continue;
      int id = xd::gen4::xg::XgMoveForXdNumber(m, FindXg, used);
      if (id < 0) id = StandInFor(m, used);
      if (id < 0) {
        static std::set<uint32_t> told;
        if (told.insert(r.row * 1000u + m).second) std::fprintf(stderr, "[xg cds] row %u: no XG move for %s: kept\n", r.row, xd::gen4::xg::XdMoveNameOf(m));
        if (used.insert(m).second) out[k++] = m;
        continue;
      }
      if (!used.insert(id).second) continue;
      if (id != m) changed++;
      out[k++] = static_cast<uint16_t>(id);
    }
    for (int s = 0; s < 4; s++) PutBe16(row + 0x14 + 2 * s, out[s]);
    fixed++;
  }
  if (fixed == 0) return;
  std::fprintf(stderr, "[xg cds] Battle CD Pokemon: %d rows as on the retail disc given XG's moves of the same name (%d moves changed), %d rows left as they are\n",
               fixed, changed, left);
  static const bool all = std::getenv("XD_XG_FIX_LOG") != nullptr;
  static bool dumped = false;
  if (all && !dumped) {
    dumped = true;
    for (const Row& r : kRows) {
      const auto* row = reinterpret_cast<const uint8_t*>(DeckPokemon::getDeckPokemonObj(r.row));
      std::fprintf(stderr, "[xg cds] row %u: moves %u %u %u %u\n", r.row, Be16(row + 0x14), Be16(row + 0x16), Be16(row + 0x18), Be16(row + 0x1A));
    }
  }
}

}

extern "C" void PortXD_FloorMappingScript(void* res) {
  if (On()) PatchLoop(static_cast<uint8_t*>(res));
  floorMappingScript(res);
}

extern "C" void PortXD_DeckRegister(uint32_t kind, uint32_t id) {
  deckRegister(kind, id);
  xd::deckhidden::Registered(kind, id);
  if (On()) FixRows();
}
