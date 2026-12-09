#ifndef XD_ONLINE_LOBBY_H
#define XD_ONLINE_LOBBY_H

#include "online_room.h"

#include <string>
#include <vector>

namespace xd::online {

struct PcInfo {
  std::string edition = "xd";
  std::string gen4RulesOff;
  std::string gen4Off;
  bool gen4PackPresent = false;
  bool gen4Loaded = false;
  bool gen57Loaded = false;
  std::string gen57Why = "This game has no Gen 5-7 Pokemon loaded.";
  struct FormatChoice { std::string id, name; bool enabled = true; std::string why; };
  std::vector<FormatChoice> formats;
  bool (*applyFormat)(RoomRules& room) = nullptr;
  std::string (*formatLine)(const RoomRules& room, const char* what) = nullptr;
  std::vector<std::string> arenaNames;
};

struct Option {
  std::string value;
  std::string label;
  bool enabled = true;
  std::string why;
};

struct Row {
  std::string id;
  std::string title;
  std::vector<Option> options;
  int current = 0;
  bool number = false;
  const Option& Current() const { return options[static_cast<size_t>(current)]; }
};

std::vector<Row> SettingRows(const RoomRules& r, const PcInfo& pc);
bool Cycle(RoomRules& r, const std::string& id, int dir, const PcInfo& pc);
bool SelectFormat(RoomRules& r, const std::string& id, const PcInfo& pc);
RoomRules Sanitized(RoomRules r, const PcInfo& pc);
RoomRules DefaultRoom();

bool ToggleBan(RoomRules& r, char kind, int id);
std::vector<int> Bans(const RoomRules& r, char kind);
std::string RowInfo(const std::string& id);
enum SettingsTab { kTabRoom, kTabTeams, kTabClauses, kTabBans, kTabMore, kSettingsTabs };
int RowTab(const std::string& id);
const char* TabTitle(int tab);
std::vector<Row> TabRows(const std::vector<Row>& rows, int tab);
enum class RowShape { Two, Arrows, Box, Link, Info };
RowShape ShapeOf(const Row& r);
std::string GreyedWhy(const Row& r);

std::vector<std::string> CustomClauseTitles(const RoomRules& r);

enum class Outcome { Won, Lost, YouQuit, FriendQuit, ConnectionLost, Desync, Draw };
struct Record {
  int wins = 0, losses = 0, draws = 0, unfinished = 0;
  int Battles() const { return wins + losses + draws + unfinished; }
};
void Tally(Record& mine, Outcome o);
std::string RecordText(const Record& r);
Record FriendView(const Record& mine);
std::string RecordMsg(const Record& mine);
bool RecordsAgree(const Record& mine, const Record& friendsOwn);

std::vector<std::string> RoomLines(const RoomRules& r, const std::string& edition = "xd");

std::string RulesToText(const RoomRules& r);

std::string Msg(const std::string& verb, const std::string& arg = "");
std::string JoinInts(const std::vector<int>& v);
std::vector<int> SplitInts(const std::string& text);
bool PickValid(const std::vector<int>& pick, int teamSize, int want);
std::vector<int> TimeoutPick(const std::vector<int>& chosen, int teamSize, int want);
struct Peer {
  bool accepted = false, declined = false, ready = false, rematch = false, left = false;
  int teamCount = -1;
  std::vector<std::string> refusals;
  bool pvTeam = false, pvCommit = false, pvReveal = false;
  std::vector<int> pvIds;
  std::string pvCommitHex;
  std::string pvNonce, pvList;
  uint32_t nonce = 0;
  std::string fmtText;
  bool haveRecord = false;
  Record record;
};
bool Apply(Peer& peer, const std::string& line);

Outcome OutcomeOf(unsigned result, bool host, bool desync);
std::string OutcomeText(Outcome o);

struct GroupMember {
  int id = 0;
  std::string name;
  Record record;
  int with = -1;
  bool here = true;
  std::string watch;
};
struct Group {
  std::vector<GroupMember> members;
  int nextId = 1;
  int Join(const std::string& name);
  GroupMember* Find(int id);
  const GroupMember* Find(int id) const;
  int Here() const;
  bool Free(int id) const;
  void Leave(int id);
  void Begin(int a, int b, const std::string& watchCode);
  void End(int a);
};
std::string CleanName(const std::string& name);
std::string GroupBoardMsg(const Group& g, int you);
bool ParseGroupBoard(const std::string& arg, int& you, Group& out);
std::string BoardText(const Group& g);
bool ReportsAgree(Outcome a, Outcome b);
void CountPair(Group& g, int a, Outcome oa, int b, Outcome ob);
void CountUnfinished(Group& g, int a, int b);
bool SplitLine(const std::string& line, std::string& verb, std::vector<std::string>& args);

}

#endif
