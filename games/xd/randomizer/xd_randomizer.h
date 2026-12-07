#ifndef XD_RANDOMIZER_H
#define XD_RANDOMIZER_H

#include <data_mods.h>
#include <randomizer.h>
#include <xd_shadow_orders.h>
#include "xd_learnsets.h"

#include <filesystem>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace xd::randomizer {

constexpr const char* kModId = "randomizer";

enum class Style { Light, Classic, Chaos, Custom };
bool StyleFromName(const std::string& name, Style& out);

const engine::randomizer::Schema& GetSchema();
void ApplyStyle(engine::randomizer::Settings& s, Style style);

struct TextFix {
  std::map<uint32_t, std::string> messages;
  std::set<uint32_t> ownDescription;
  struct Source {
    uint32_t own = 0, source = 0;
    bool fit = false;
    std::map<std::string, std::string> words;
  };
  std::vector<Source> sources;
  std::map<std::string, std::map<uint32_t, std::string>> byLanguage;
  bool Empty() const { return messages.empty(); }
};
std::string FitTmLines(const std::string& text);
std::string FitPackMoveLines(const std::string& text);

struct StarterBase {
  uint32_t count = 1;
  uint32_t species[2] = {0x85, 0};
  uint32_t level[2] = {10, 0};
  uint32_t moves[2][4] = {{0x21, 0x27, 0x2C, 0x1C}, {}};
};
constexpr StarterBase kXGStarterBase = {2, {0x85, 0x120}, {15, 14}, {{0x1D, 0x2C, 0x130, 0xB6}, {0x21, 0x2D, 0xB6, 0x10E}}};

struct StarterPlan {
  bool on = false;
  uint32_t choice = 0;
  uint32_t species[3] = {};
  uint32_t count = 0;
  uint32_t level = 10;
  bool natural = true;
  uint32_t moves[3][4] = {};
  StarterBase base;
  bool second = false;
  uint32_t species2 = 0;
  uint32_t level2 = 0;
  uint32_t moves2[4] = {};
};
constexpr uint32_t kStarterEevee = 0x85;
constexpr uint32_t kStarterEeveeMoves[4] = {0x21, 0x27, 0x2C, 0x1C};

struct Result {
  engine::randomizer::ModOutput mod;
  StarterPlan starter;
  TextFix text;
  std::string code;
  bool shadowLevels = false;
  std::string GameJson(const std::string& note) const;
};

bool Generate(const engine::mods::DataCatalog& catalog, const engine::mods::EntryReader& read,
              const engine::randomizer::Settings& s, Result& out, std::string& error, const StarterBase* starterBase = nullptr);

bool WriteMod(const Result& r, const engine::randomizer::Settings& s, const std::filesystem::path& folder, std::string& error);

struct Gen4Species {
  uint32_t id = 0, dex = 0;
  bool legendary = false;
  uint32_t catchRate = 0;
  std::string name;
  uint32_t stats[6] = {}, types[2] = {}, abilities[2] = {}, evolves[5] = {}, level[20] = {}, move[20] = {};
};
void SetGen4Species(std::vector<Gen4Species> species);
bool LoadGen4Species(const std::filesystem::path& randomizerTxt, std::string& error);
void TranslateGen4Species(const std::function<void(Gen4Species&)>& fix);
void TranslateGen57Species(const std::function<void(Gen4Species&)>& fix);
bool CodeIncludesGen4(const std::string& code);
bool LoadGen57Species(const std::filesystem::path& randomizerTxt, std::string& error);
bool CodeIncludesGen57(const std::string& code);
struct PackMove {
  uint32_t national = 0;
  std::string name, doc;
  std::map<std::string, std::string> docIn;
  bool works = true;
};
struct PackForm {
  std::string name;
  uint32_t national = 0;
  std::string copy;
  uint32_t copyRow = 0;
  bool alolan = false;
};
void SetPackMoves(std::vector<PackMove> gen4, std::vector<PackMove> gen57, std::vector<PackForm> forms);
void SetLearnsets(int gen, xd::learnsets::Lists lists);
void SetPlaythroughLearnsets(bool on);
int CodeLearnsetGen(const std::string& code);
int SettingsLearnsetGen(const engine::randomizer::Settings& s);
void SetSettingsLearnsetGen(engine::randomizer::Settings& s, int gen);

struct MoveKindCount {
  uint32_t tmDamaging = 0, tmStatus = 0, tmOhko = 0, tutorDamaging = 0, tutorStatus = 0, tutorOhko = 0;
};
MoveKindCount CountMoveKinds(const engine::mods::DataCatalog& catalog, const engine::mods::EntryReader& read, const Result& r);

bool MoveKindsFixCode(const std::string& code, std::string& fixed);
struct MoveKindsFixDiff {
  bool ok = false;
  uint32_t tmMoves = 0, tmDocs = 0, tutorMoves = 0, texts = 0;
  uint32_t same = 0;
  std::vector<std::string> others;
};
MoveKindsFixDiff CompareMoveKindsFix(const Result& before, const Result& after);

Style StyleOf(const engine::randomizer::Settings& s);
uint32_t CodeVersionOf(const std::string& code);
std::string CodeFor(Style style, uint64_t seed);
bool NormalizeCode(const std::string& text, std::string& code, std::string& error);

struct MoreShadowsPlan {
  int amount = 0;
  uint64_t seed = 0;
  int percent = 0;
  bool capacityOnly = false;
  bool coverMoves = false;
  bool shadowRules = false;
  bool oneLine = false;
};
struct MoreShadowsCapacity {
  uint32_t trainers = 0, slots = 0, species = 0, rows = 0, count = 0;
  uint32_t speciesStory = 0, speciesMt = 0;
};
uint32_t ShadowCatchRateFor(uint32_t speciesRate);
bool ParseMoreShadows(const std::string& text, MoreShadowsPlan& plan);
std::string MoreShadowsText(int amount, uint64_t seed, int percent = 0, bool coverMoves = false, bool shadowRules = false, bool oneLine = false);
uint32_t MoreShadowsRows();
bool GenerateMoreShadows(const engine::mods::DataCatalog& catalog, const engine::mods::EntryReader& read, const MoreShadowsPlan& plan,
                         const Result* rando, bool gen4, engine::randomizer::ModOutput& out, std::string& error, bool gen57 = false,
                         MoreShadowsCapacity* capacity = nullptr, int learnsetGen = 0);

constexpr uint32_t kFirstExtraShadowRow = 128;
struct ExtraShadowRow {
  uint32_t row = 0;
  uint16_t species = 0;
  uint8_t deck[0x18] = {};
};
std::vector<ExtraShadowRow> TakeExtraShadowRows(engine::randomizer::ModOutput& mod);

bool GenerateEditorShadows(const engine::mods::DataCatalog& catalog, const engine::mods::EntryReader& read, const std::vector<xd::save::ShadowOrder>& orders,
                           const std::set<uint32_t>& taken, engine::randomizer::ModOutput& out, std::string& error, std::vector<std::string>* skipped = nullptr);

}

#endif
