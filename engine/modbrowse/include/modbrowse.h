#ifndef ENGINE_MODBROWSE_H
#define ENGINE_MODBROWSE_H

#include <cstdint>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace engine::modbrowse {

enum KindBits : uint32_t {
  kTexturePack = 1u << 0,
  kDataMod = 1u << 1,
  kScriptMod = 1u << 2,
  kModels = 1u << 3,
  kMaps = 1u << 4,
  kOtherMod = 1u << 5,
};
const char* KindName(uint32_t bit);
std::string KindsText(uint32_t bits);

enum class Verdict {
  Unknown,
  PortMod,
  TexturePack,
  NotForPort,
  Unsafe,
};

struct FileEntry {
  uint64_t id = 0;
  std::string name;
  uint64_t size = 0;
  std::string md5;
  int64_t added = 0;
  std::string version;
  std::string description;
  std::string url;
  std::string key;
  bool sizeUnknown = false;
  std::string avResult;
  std::string analysisResult;
  std::vector<std::string> warnings;
  bool archived = false;
  bool contentsKnown = false;
  std::vector<std::string> contents;
  Verdict verdict = Verdict::Unknown;
  uint32_t kinds = 0;
  uint64_t pictures = 0;
  std::string why;
  std::string blockReason;
  bool Usable() const { return verdict == Verdict::PortMod || verdict == Verdict::TexturePack; }
};

struct Picture {
  std::string small;
  std::string large;
};

struct ModEntry {
  uint64_t id = 0;
  std::string key;
  std::string source = "gamebanana";
  std::string name, author, version, category;
  std::string pageUrl;
  int64_t added = 0, modified = 0;
  uint64_t likes = 0, views = 0, downloads = 0;
  std::vector<Picture> pictures;
  bool rated = false;
  std::vector<std::string> ratings;
  bool obsolete = false, withheld = false, trashed = false, isPrivate = false;
  bool detailed = false;
  std::string summary;
  std::string text;
  std::string license;
  std::vector<std::string> allowYes, allowAsk, allowNo;
  std::vector<std::string> credits;
  std::vector<FileEntry> files;
  bool judged = false;
  bool listed = false;
  uint32_t kinds = 0;
  std::string hiddenWhy;
};

namespace gamebanana {
inline constexpr const char* kApi = "https://gamebanana.com/apiv11";
std::string IndexUrl(const std::string& api, uint64_t section, int page, int perPage = 50);
std::string ProfileUrl(const std::string& api, uint64_t modId);
std::string FileListUrl(const std::string& api, uint64_t fileId);
bool ParseIndex(std::string_view json, std::vector<ModEntry>& out, bool& complete, std::string& error);
bool ParseProfile(std::string_view json, ModEntry& mod, std::string& error);
}

namespace thunderstore {
inline constexpr const char* kApi = "https://thunderstore.io";
bool ValidCommunity(const std::string& slug);
std::string ListUrl(const std::string& api, const std::string& community);
uint64_t StableId(const std::string& name);
int64_t ParseTime(const std::string& text);
bool ParseList(std::string_view json, std::vector<ModEntry>& out, std::string& error);
bool ValidPackageName(const std::string& name);
bool ValidVersion(const std::string& version);
}

std::vector<std::string> ParseFileList(std::string_view text);

void ClassifyContents(FileEntry& file);

struct BlockList {
  bool known = false;
  std::string date;
  uint64_t section = 0;
  std::map<uint64_t, std::string> files;
  std::map<uint64_t, std::string> mods;
  std::string thunderstoreCommunity;
  std::map<std::string, std::string> packages;
  std::map<std::string, std::string> versions;
  const std::string* FileReason(uint64_t id) const;
  const std::string* ModReason(uint64_t id) const;
  const std::string* PackageReason(const std::string& key) const;
  const std::string* VersionReason(const std::string& key) const;
};
bool ReadBlockList(std::string_view updateFileText, std::string_view publicKey, std::string_view product, BlockList& out,
                   std::string& error);

struct JudgeRules {
  int64_t portSince = 0;
  const BlockList* block = nullptr;
};
void Judge(ModEntry& mod, const JudgeRules& rules);
inline constexpr int64_t kPortPublicSince = 1794355200;

enum class Sort { Newest, Updated, Downloads, Likes, Name };
bool Matches(const ModEntry& mod, const std::string& search);
std::vector<size_t> Filter(const std::vector<ModEntry>& mods, const std::string& search, uint32_t kinds, Sort sort);

struct Origin {
  std::string localId;
  bool pack = false;
  std::string source = "gamebanana";
  std::string key;
  uint64_t mod = 0, file = 0;
  std::string md5, fileName, version, name;
  int64_t fileAdded = 0;
  int64_t installedAt = 0;
};
std::vector<Origin> LoadOrigins(const std::filesystem::path& file);
bool SaveOrigins(const std::filesystem::path& file, const std::vector<Origin>& origins);
const Origin* OriginOfMod(const std::vector<Origin>& origins, uint64_t modId);
const Origin* OriginOfLocal(const std::vector<Origin>& origins, const std::string& localId, bool pack);
void PutOrigin(std::vector<Origin>& origins, const Origin& o);

const FileEntry* NewerFile(const ModEntry& mod, const Origin& installed);

struct Installed {
  std::string id, name, version;
  std::string folderName;
  std::string storePackage;
  std::string gameTag;
};
std::string Squash(std::string_view text);
enum class Match { None, Name, Package };
Match MatchInstalled(const ModEntry& m, const Installed& in);
std::string StoreGame(const ModEntry& m);
std::string NeedsPortOf(const ModEntry& m);
const FileEntry* NewestModFile(const ModEntry& m);

enum class Standing {
  UpToDate,
  UpdateAvailable,
  UpdateNeedsPort,
  NewerThanStore,
  VersionUnknown,
};
struct StoreStatus {
  Standing standing = Standing::VersionUnknown;
  const FileEntry* file = nullptr;
  std::string storeVersion;
  std::string needsPort;
};
StoreStatus Compare(const ModEntry& m, const Installed& in, std::string_view portVersion);

std::string PlainText(std::string_view html);
std::string Md5Hex(const void* data, size_t size);
bool Md5File(const std::filesystem::path& file, std::string& hex, std::string& error);
std::string Ago(int64_t then, int64_t now);
std::string SizeText(uint64_t bytes);
enum class Site { GameBanana, Thunderstore };
bool SiteUrlAllowed(const std::string& url, bool allowLocal, Site site = Site::GameBanana);
std::string CacheName(const std::string& key, const std::string& ext);

}

#endif
