#ifndef ENGINE_MODS_H
#define ENGINE_MODS_H

#include "data_mods.h"
#include "labels.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace engine::mods {

constexpr const char* kManifestFile = "mod.json";
constexpr int kManifestFormat = 1;

struct VersionNeed {
  std::string op, version;
  bool SatisfiedBy(std::string_view have) const;
};
int CompareVersions(std::string_view a, std::string_view b);
std::string PortVersionForMods();
std::string NeedsPortRefusal(std::string_view needsPort, std::string_view have);

enum class Applies { AnyTime, Restart, NewPlaythrough, Place };
const char* AppliesId(Applies applies);
const char* AppliesName(Applies applies);
bool ParseApplies(std::string_view text, Applies& out);

enum class ScriptEffect { LooksOnly, Place, World };
struct ScriptVerdict {
  ScriptEffect effect = ScriptEffect::World;
  std::string why;
};
using ScriptJudge = std::function<ScriptVerdict(const std::string& file, const std::string& text)>;
void SetScriptJudge(ScriptJudge judge);
void SetPlaceTables(std::vector<std::string> tables);
void SetLooksOnlyColumns(std::map<std::string, std::vector<std::string>> columns);

struct ChoiceOption {
  std::string value, label, help;
};
struct ChoiceDef {
  std::string id, label, help, defaultValue;
  bool changeLater = false;
  std::vector<ChoiceOption> options;
  const ChoiceOption* Find(std::string_view value) const;
};
struct ModeDef {
  std::string id, label, info, room;
  int entrance = 0, story = 0;
};
struct MakeStep {
  std::string label, provides, how, done;
  std::string program, programFolder;
  std::string discName;
  std::vector<std::string> discGames;
  bool needsGameDisc = true, needsPlainGameDisc = false;
  bool required = false;
  std::vector<std::string> arguments;
  std::string script;
  int makeApi = 1;
  bool Present() const { return !program.empty(); }
};
constexpr const char* kMakeScriptProgram = "mod_make_script";
constexpr const char* kMadeFolder = "made";
constexpr const char* kChoicesFolder = "choices";

struct Manifest {
  std::string id, name, version, author, description;
  std::vector<std::string> games;
  std::vector<std::string> required, conflicts;
  std::vector<VersionNeed> requiredVersions;
  std::vector<std::string> after;
  std::vector<std::string> before;
  std::vector<std::string> worksWith, recommends;
  std::vector<std::string> needsAssets, recommendsAssets;
  std::vector<std::string> onlyWith;
  std::string updates;
  std::map<std::string, std::string> links;
  std::string authorKey;
  std::string labelNamespace;
  std::string needsPort;
  int priority = 0;
  Applies applies = Applies::NewPlaythrough;
  bool appliesGiven = false;
  bool scripts = false;
  int scriptApi = 1;
  std::vector<ModeDef> modes;
  bool alsoInStory = false;
  bool ModeOnly() const { return !modes.empty() && !alsoInStory; }
  std::vector<ChoiceDef> choices;
  MakeStep make;
};
constexpr int kScriptApi = 1;
constexpr size_t kMaxScriptFileBytes = 256 * 1024;
constexpr size_t kMaxScriptFiles = 32;

struct AssetInfo {
  const char* id;
  const char* name;
  const char* hint;
};
const std::vector<AssetInfo>& KnownAssets();
const AssetInfo* FindAsset(std::string_view id);
std::string AssetNames(const std::vector<std::string>& ids);
using AssetCheck = std::function<std::string(const std::string& id)>;
using AutoMake = std::function<bool(const Manifest& manifest, const std::filesystem::path& folder, std::string& error)>;
using MakeStale = std::function<bool(const Manifest& manifest, const std::filesystem::path& folder, const std::string& madeVersion)>;

bool ParseManifest(std::string_view json, Manifest& out, std::string& error);
bool ValidModId(std::string_view id);

constexpr const char* kListFile = "mods.ini";

struct ModList {
  struct Profile {
    std::string name;
    std::vector<std::pair<std::string, bool>> mods;
    std::set<std::string> scriptsOff;
  };
  std::string active = "default";
  std::vector<Profile> profiles;

  Profile& Active();
};

ModList ParseModList(std::string_view text, std::vector<std::string>& warnings);
std::string FormatModList(const ModList& list);

class OutsideBytes {
public:
  OutsideBytes() = default;
  ~OutsideBytes() { Reset(); }
  OutsideBytes(const OutsideBytes&) = delete;
  OutsideBytes& operator=(const OutsideBytes&) = delete;
  OutsideBytes(OutsideBytes&& o) noexcept : mData(o.mData), mSize(o.mSize) { o.mData = nullptr, o.mSize = 0; }
  OutsideBytes& operator=(OutsideBytes&& o) noexcept {
    if (this != &o) Reset(), mData = o.mData, mSize = o.mSize, o.mData = nullptr, o.mSize = 0;
    return *this;
  }
  bool Allocate(size_t size);
  void Adopt(uint8_t* data, size_t size) { Reset(), mData = data, mSize = size; }
  void Reset();
  uint8_t* data() { return mData; }
  const uint8_t* data() const { return mData; }
  size_t size() const { return mSize; }

private:
  uint8_t* mData = nullptr;
  size_t mSize = 0;
};

struct DiscView {
  std::string gameId;
  std::vector<std::string> files;
  std::function<bool(const std::string& path, std::vector<uint8_t>& out)> read;
  std::function<bool(const std::string& path, OutsideBytes& out)> readOutside;
  std::function<bool(std::vector<uint8_t>& out)> readProgram;
};

struct Message {
  enum class Level { Info, Warning, Problem };
  Level level;
  std::string text;
};

struct Replacement {
  std::string discPath;
  std::filesystem::path file;
  std::vector<uint8_t> data;
  bool rebuilt = false;
  std::vector<std::pair<uint32_t, std::filesystem::path>> entries;
  bool added = false;
  std::vector<std::pair<uint32_t, std::vector<uint8_t>>> generated;
  std::string from;
};

using LooksOrSound = std::function<bool(const std::string& path, int fsysType)>;

using CheckEntry = std::function<bool(int fsysType, const std::string& mod, std::vector<uint8_t>& data,
                                      const std::vector<AddedRow>& rows, std::string& why)>;

struct AppliesVerdict {
  Applies claimed = Applies::NewPlaythrough;
  Applies effective = Applies::NewPlaythrough;
  std::string reason;
  bool Downgraded() const { return effective != claimed; }
};

struct RowsJob {
  std::vector<AddedRow>* rows = nullptr;
  std::map<std::string, std::filesystem::path> modFolders;
  std::set<std::string> builtInMods;
  std::string gameId;
  std::function<bool(const std::string& path, std::vector<uint8_t>& out)> readFile;
  EntryReader readEntry;
  const DataCatalog* catalog = nullptr;
  std::vector<std::string> discFiles;
  CheckEntry checkEntry;
  std::function<void(Message::Level, const std::string&)> say;
  struct OutFile {
    std::string discPath;
    std::vector<uint8_t> data;
    std::string mods;
  };
  std::vector<OutFile> outFiles;
  std::vector<EditedAsset> editedAssets;
  struct EditedRow {
    std::string table;
    uint32_t entry = 0;
    std::vector<uint8_t> bytes;
    std::string mods;
  };
  std::vector<EditedRow> editedRows;
};

struct LoadOptions {
  std::filesystem::path modsFolder;
  std::filesystem::path listFile;
  DiscView disc;
  CatalogBuilder dataCatalog;
  bool catalogForScripts = false;
  AssetCheck assetCheck;
  MakeStale makeStale;
  AutoMake autoMake;
  CheckEntry checkEntry;
  LooksOrSound looksOrSound;
  bool usePlaythroughMods = false;
  bool skipModeOnly = false;
  std::string modeMod;
  std::vector<std::string> playthroughMods;
  std::function<bool(const DataCatalog& catalog, const EntryReader& read, std::vector<DataModFile>& out, std::string& error)>
      generateData;
  std::function<void(const DataCatalog& catalog, const EntryReader& read, DataModFile& file)> prepareData;
  std::function<void(RowsJob& job)> finishRows;
  bool listReadOnly = false;
  struct ExtraLayer {
    std::string id;
    std::string name;
    std::filesystem::path folder;
    std::set<std::string> onlyArchives, skipArchives;
  };
  std::vector<ExtraLayer> extraLayers;
  std::map<std::string, std::filesystem::path> builtInFolders;
};

struct ScriptFile {
  std::string modId;
  std::string name;
  std::string text;
};

struct LoadResult {
  struct LayerResult {
    std::string id;
    size_t files = 0;
    bool found = false;
  };
  std::vector<LayerResult> extraLayers;
  std::vector<Manifest> active;
  std::vector<AppliesVerdict> activeApplies;
  std::vector<Replacement> files;
  std::vector<Message> messages;
  bool listWritten = false;
  bool listWriteSkipped = false;
  std::vector<ModOverride> dataOverrides;
  std::vector<DataChange> dataChanges;
  std::vector<AddedRow> addedRows;
  std::vector<AddedText> addedTexts;
  std::vector<TextChange> longTexts;
  uint32_t addedTextGroup = 0;
  std::shared_ptr<const DataCatalog> catalog;
  std::vector<uint8_t> program;
  std::vector<ScriptFile> scripts;
  std::vector<std::pair<std::string, std::filesystem::path>> modFolders;
  std::string layoutTarget;
  struct AssetBlock {
    std::string id, name;
    std::vector<std::string> assets;
    std::string reason;
  };
  std::vector<AssetBlock> assetBlocked;
  std::vector<std::string> biggerBuiltIn;
  bool biggerAny = false;
  std::vector<std::string> scriptsSwitchedOff;

  bool HasWarnings() const;
  std::string Report() const;
  std::string ReportCapped(size_t maxMessages) const;
  std::string ActiveText() const;
};

LoadResult Load(const LoadOptions& options);

struct ModFolder {
  Manifest manifest;
  std::filesystem::path folder;
  std::string folderName;
  bool texturePack = false;
  bool looseFiles = false;
};

void SetTexturePackSource(const std::filesystem::path& root, std::string_view gameId, const std::vector<std::string>& alsoTargets = {});
std::vector<ModFolder> FindTexturePacks();

std::vector<ModFolder> FindMods(const std::filesystem::path& modsFolder, std::vector<Message>& messages);
struct BrokenFolder {
  std::string folderName;
  std::string reason;
};
std::vector<ModFolder> FindMods(const std::filesystem::path& modsFolder, std::vector<Message>& messages,
                                std::vector<BrokenFolder>& broken);
bool ReadModListFile(const std::filesystem::path& file, ModList& list, std::vector<std::string>& warnings);
bool WriteModListFile(const std::filesystem::path& file, const ModList& list);
std::vector<std::string> AddNewMods(ModList& list, const std::vector<ModFolder>& found);

AppliesVerdict CheckApplies(const ModFolder& mod, const LooksOrSound& looks, const DiscView* disc = nullptr);

bool ObjectsAreAdditive(const std::string& text, std::string* why);
bool RecipeIsAdditive(const std::string& text, std::string* why);

std::vector<std::string> AddedRooms(const ModFolder& mod);

struct ModChanges {
  std::vector<std::string> files;
  std::vector<std::string> entries;
  std::vector<std::string> dataFiles;
  bool Empty() const { return files.empty() && entries.empty() && dataFiles.empty(); }
};
ModChanges ChangesOf(const ModFolder& mod, std::string_view gameId = std::string_view());
std::string DescribeChanges(const ModChanges& changes);

struct ReviewRow {
  std::string id;
  bool on = false;
  const ModFolder* mod = nullptr;
  std::vector<std::string> problems;
  std::vector<std::string> warnings;
  std::vector<std::string> suggestions;
  bool Usable() const { return mod != nullptr && problems.empty(); }
};
struct Review {
  std::vector<ReviewRow> rows;
};
Review ReviewList(const ModList::Profile& profile, const std::vector<ModFolder>& found, std::string_view gameId,
                  const AssetCheck& assets = AssetCheck());
std::string AssetProblemText(const std::string& modName, const std::vector<std::string>& notReady, const std::vector<std::string>& reasons);
std::string MakeProblemText(const Manifest& manifest);

struct OrderResult {
  std::vector<std::string> order;
  std::vector<std::string> cycle;
  bool changed = false;
};
OrderResult SortMods(const std::vector<const ModFolder*>& mods);
bool SortProfile(ModList::Profile& profile, const std::vector<ModFolder>& found, OrderResult* result = nullptr);

struct Requirements {
  std::vector<const ModFolder*> turnOn;
  struct Missing {
    std::string id, op, version;
    std::string have;
    std::string link;
    std::string neededBy;
  };
  std::vector<Missing> missing;
  std::vector<std::string> conflicts;
};
Requirements ResolveRequirements(const ModFolder& mod, const std::vector<ModFolder>& found, const std::vector<std::string>& onIds,
                                 std::string_view gameId);

struct FineConflict {
  enum class Kind { DataField, StoryRoom, LuaHook } kind = Kind::DataField;
  std::string what;
  std::string earlier, later;
};
std::vector<FineConflict> FineConflicts(const std::vector<const ModFolder*>& inOrder, std::string_view gameId = std::string_view());

bool MoveMod(ModList::Profile& profile, size_t index, int dir);

}

#endif
