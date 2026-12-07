#ifndef XD_ONLINE_ROOM_H
#define XD_ONLINE_ROOM_H

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace xd::online {

constexpr int kExtrasProtocol = 3;
constexpr int kBattleProtocol = 11;

struct RoomRules {
  std::string ruleSet = "classic";
  std::string items = "none";
  int timerSeconds = 0;
  bool shadowAllowed = false;
  bool editedShadows = false;
  std::string shadowObey = "story";
  std::string level = "asis";
  std::string team = "preset";
  bool oldAbilities = false;
  std::string draft;
  std::string style = "single";
  bool split = false;
  std::string rs;
  std::string gens;
  std::string details;
  std::string format;
  std::string formatHash;
  bool sleepClause = false;
  bool preview = false;
  int pick = 0;
  int previewSeconds = 0;
  int bankSeconds = 0;
};

inline bool RoomGen4Pokemon(const std::string& ruleSet) { return ruleSet != "classic"; }
inline bool RoomGen4Rules(const std::string& ruleSet) { return ruleSet == "gen4" || ruleSet == "gen4mt"; }

constexpr const char* kGens57 = "3,4,5,6,7";
bool RoomGen57Pokemon(const RoomRules& r);

std::string RoomRuleSetId(const RoomRules& r);
std::string RoomGens(const RoomRules& r);
std::string RoomDetails(const RoomRules& r);
void SetRuleChoice(RoomRules& r, const std::string& rs, const std::string& gens, const std::string& details);
bool NeedsNewProtocol(const RoomRules& r);
bool NeedsExtras(const RoomRules& r);
std::string ExtrasKeyText(const RoomRules& r);
std::string RoomNumbers(const RoomRules& r);
std::string WireRuleSet(const std::string& rs);
std::string FromWireRuleSet(const std::string& rs, bool* older);
int RoomMaxGen(const RoomRules& r);
void SetRoomGen57(RoomRules& r, bool on);
std::string RoomOldRuleSet(const RoomRules& r);

struct Capabilities {
  int protocol = kBattleProtocol;
  std::string version;
  std::string disc = "GXXE01";
  std::string edition = "xd";
  std::string ruleSet = "classic";
  std::string numbers = "3";
  std::string gen4Pack;
  int packFormat = 2;
  std::string gen4PackLegacy;
  std::string gen57HereLegacy;
  std::string gen57Here;
  std::string mods;
  std::string randomizer;
  uint64_t tables = 0;
  bool cheats = false;
  std::string formatsDigest;
  std::string knownRuleSets = "xd,gen4,gen5,gen6,gen7";
  int knownMaxGen = 7;
  std::string knownFormats;
  std::map<std::string, std::string> modAssets;
  std::set<std::string> modsBlocked;
};

struct Fingerprint {
  Capabilities caps;
  RoomRules rules;
};

bool ParseRules(const std::string& text, RoomRules& out, std::string* error);
bool RulesValid(const RoomRules& r, std::string* error);
std::string RulesText(const RoomRules& r, const std::string& edition = "xd");
std::string RulesKeyText(const RoomRules& r);

std::vector<uint8_t> Encode(const Fingerprint& f);
bool Decode(const std::vector<uint8_t>& blob, Fingerprint& out);

struct Verdict {
  std::vector<std::string> refuse;
  std::vector<std::string> restart;
  std::vector<std::string> notes;
  bool Ok() const { return refuse.empty(); }
  bool NeedsRestart() const { return !restart.empty(); }
};
Verdict Judge(const Capabilities& room, const RoomRules& rules, const Capabilities& mine, bool joiner);

struct RoomRestart {
  bool gen4 = false;
  bool gen4Rules = false;
  bool gen57 = false;
  std::string ruleSet;
};
RoomRestart RestartPlan(const RoomRules& rules);
Capabilities AfterRoomRestart(const Capabilities& mine, const RoomRules& rules);
std::vector<std::string> NotCuredByRestart(const Capabilities& room, const RoomRules& rules, const Capabilities& after);
std::string VersionLabel(const Capabilities& c);

int ActionNumbers(const std::string& text);

uint64_t Fnv64(const void* data, size_t size, uint64_t seed = 1469598103934665603ull);
std::string Hex(uint64_t v);
std::string PackBattleDigest(const std::filesystem::path& folder, bool gen57 = false);
std::string PackLegacyDigest(const std::filesystem::path& folder, bool gen57 = false);
std::string PackPart57(const std::string& pack);
std::string PackWithout57(const std::string& pack);

}

#endif
