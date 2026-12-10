#include "online_lobby.h"

#include "online_draft.h"

#include <rulesets.h>

#include <algorithm>
#include <set>
#include <cstdlib>
#include <sstream>

namespace xd::online {
namespace {
constexpr bool kOfferEditedShadowsRow = false;

const char* kNoPack = "This PC has no Gen 4 pack yet (the launcher makes it from your Pokemon Battle Revolution disc or from Ultra Sun / Ultra Moon).";

int Index(const std::vector<Option>& o, const std::string& value) {
  for (size_t i = 0; i < o.size(); i++) {
    if (o[i].value == value) return static_cast<int>(i);
  }
  return 0;
}

Option Opt(const std::string& v, const std::string& l, bool ok = true, const std::string& why = "") {
  Option o;
  o.value = v;
  o.label = l;
  o.enabled = ok;
  o.why = why;
  return o;
}

Row MakeRow(const std::string& id, const std::string& title, std::vector<Option> o, const std::string& current) {
  Row r;
  r.id = id;
  r.title = title;
  r.options = std::move(o);
  r.current = Index(r.options, current);
  return r;
}

Row NumberRow(const std::string& id, const std::string& title, int n, const std::string& suffix = "") {
  Row r;
  r.id = id;
  r.title = title;
  r.number = true;
  r.options.push_back(Opt(std::to_string(n), std::to_string(n) + suffix));
  return r;
}

std::string LevelKind(const std::string& level) { return level == "asis" ? "asis" : level.substr(0, level.find(':')); }
int LevelN(const std::string& level) { return level == "asis" ? 50 : std::atoi(level.c_str() + level.find(':') + 1); }

struct ClauseRow { const char* id; const char* clause; const char* title; };
const ClauseRow kClauseRows[] = {
    {"c_species", engine::rulesets::kClauseSpecies, "Species clause"},  {"c_item", engine::rulesets::kClauseItem, "Item clause"},
    {"c_sleep", engine::rulesets::kClauseSleep, "Sleep clause"},        {"c_freeze", engine::rulesets::kClauseFreeze, "Freeze clause"},
    {"c_ohko", engine::rulesets::kClauseOhko, "OHKO clause"},           {"c_evasion", engine::rulesets::kClauseEvasion, "Evasion clause"},
    {"c_selfko", engine::rulesets::kClauseSelfKo, "Self-KO clause"},    {"c_dbond", engine::rulesets::kClauseDestinyBond, "Destiny Bond / Perish Song"},
    {"c_sonic", engine::rulesets::kClauseSonicBoom, "Sonic Boom / Dragon Rage"}, {"c_swap", engine::rulesets::kClauseSkillSwap, "Skill Swap"},
};
const ClauseRow* FindClauseRow(const std::string& id) {
  for (const ClauseRow& c : kClauseRows) if (id == c.id) return &c;
  return nullptr;
}
std::set<int>* BanSet(engine::rulesets::Format& f, char kind) {
  switch (kind) {
  case 'p': return &f.bannedSpecies;
  case 'm': return &f.bannedMoves;
  case 'i': return &f.bannedItems;
  case 'a': return &f.bannedAbilities;
  }
  return nullptr;
}
bool IsCustom(const RoomRules& r) { return r.format.empty() || r.format == kCustomFormat; }

draft::Settings DraftOf(const RoomRules& r) {
  draft::Settings s;
  draft::ParseSettings(r.team == "offer" ? "offer" : "snake", r.draft, s, nullptr);
  return s;
}

}

RoomRules DefaultRoom() {
  RoomRules r;
  r.timerSeconds = 90;
  return r;
}

std::vector<Row> SettingRows(const RoomRules& r, const PcInfo& pc) {
  std::vector<Row> rows;
  const bool g4 = r.ruleSet != "classic";
  const std::string noPack = pc.gen4Off.empty() ? std::string(kNoPack) : pc.gen4Off;
  const bool g57 = g4 && pc.gen57Loaded;
  const std::string no57 = !pc.gen57Loaded ? pc.gen57Why : std::string("Needs a rule set with the Gen 4 Pokemon.");
  const bool has57 = RoomGen57Pokemon(r);
  if (!pc.formats.empty()) {
    std::vector<Option> fo = {Opt("", "Custom (your own rules)")};
    for (const PcInfo::FormatChoice& f : pc.formats) fo.push_back(Opt(f.id, f.name, f.enabled, f.why));
    rows.push_back(MakeRow("format", "Format", fo, r.format == kCustomFormat ? std::string() : r.format));
  }
  rows.push_back(MakeRow("rules", "Rule set",
                         {Opt("classic", pc.edition == "xg" ? "Classic XG" : "Classic XD"),
                          Opt("gen4", "Gen 4 rules", pc.gen4PackPresent && pc.gen4RulesOff.empty(), pc.gen4RulesOff.empty() ? noPack : pc.gen4RulesOff),
                          Opt("gen4mt", "Gen 4 rules + modern types", pc.gen4PackPresent && pc.gen4RulesOff.empty(), pc.gen4RulesOff.empty() ? noPack : pc.gen4RulesOff),
                          Opt("gen5", "Gen 5 rules and numbers", pc.gen4PackPresent && pc.gen4RulesOff.empty(), pc.gen4RulesOff.empty() ? noPack : pc.gen4RulesOff),
                          Opt("gen6", "Gen 6 rules and numbers", pc.gen4PackPresent && pc.gen4RulesOff.empty(), pc.gen4RulesOff.empty() ? noPack : pc.gen4RulesOff),
                          Opt("gen7", "Gen 7 rules and numbers", pc.gen4PackPresent && pc.gen4RulesOff.empty(), pc.gen4RulesOff.empty() ? noPack : pc.gen4RulesOff)},
                         (r.rs == "gen5" || r.rs == "gen6" || r.rs == "gen7") ? r.rs : RoomOldRuleSet(r) == "gen4pokemon" ? std::string("classic") : RoomOldRuleSet(r)));
  rows.push_back(MakeRow("split", "Physical / special split", {Opt("off", pc.edition == "xg" ? "Off (as in XG)" : "Off (as in XD)"), Opt("on", "On (as in Gen 4)")}, r.split ? "on" : "off"));
  rows.push_back(MakeRow("style", "Battle style", {Opt("single", "Single battle"), Opt("double", "Double battle")}, r.style));
  rows.push_back(MakeRow("team", "Teams",
                         {Opt("preset", "Preset teams"), Opt("save", "From a save (party or PC)"), Opt("free", "Free pick"), Opt("draft", "Snake draft"),
                          Opt("offer", "Random offers")},
                         r.team == "free12" || r.team == "free14" ? std::string("free") : r.team));
  if (r.team != "preset") {
    const std::vector<int> pool = PoolGens(r);
    for (int gen = 1; gen <= 7; gen++) {
      const bool on = std::find(pool.begin(), pool.end(), gen) != pool.end();
      const bool can = gen <= 3 || (gen == 4 ? pc.gen4PackPresent : pc.gen4PackPresent && pc.gen57Loaded);
      const std::string cant = gen == 4 ? noPack : !pc.gen4PackPresent ? noPack : pc.gen57Why;
      const bool last = on && pool.size() == 1;
      Row row = MakeRow("pool" + std::to_string(gen), "Gen " + std::to_string(gen) + " Pokemon",
                        {Opt("off", "Out", !last, "At least one generation stays in the pool."), Opt("on", "In", can, cant)}, on ? "on" : "off");
      rows.push_back(row);
    }
  }
  if (r.team == "draft" || r.team == "offer") {
    const draft::Settings s = DraftOf(r);
    rows.push_back(NumberRow("d_size", "Pokemon each", s.teamSize));
    if (r.team == "draft") {
      rows.push_back(NumberRow("d_pool", "Pool size", s.poolSize));
      rows.push_back(NumberRow("d_bans", "Bans each", s.bans));
      rows.push_back(MakeRow("d_first", "First pick", {Opt("host", "The host"), Opt("coin", "Coin flip")}, s.first));
    } else {
      rows.push_back(NumberRow("d_offer", "Offers per pick", s.offerCount));
    }
    rows.push_back(MakeRow("d_evo", "Evolution", {Opt("any", "Any stage"), Opt("full", "Fully evolved only"), Opt("final", "Last stage of a line")},
                           s.finalStage ? "final" : s.fullyEvolved ? "full" : "any"));
    rows.push_back(MakeRow("d_legend", "Legendary Pokemon", {Opt("yes", "Allowed"), Opt("no", "Not allowed")}, s.noLegend ? "no" : "yes"));
  }
  rows.push_back(MakeRow("level", "Levels",
                         {Opt("asis", "As they are"), Opt("all", "All the same level"), Opt("cap", "Capped at a level")}, LevelKind(r.level)));
  if (r.level != "asis") rows.push_back(NumberRow("levelN", "Level", LevelN(r.level)));
  if (!pc.formats.empty() && IsCustom(r)) {
    const engine::rulesets::Format f = CustomFormatOf(r);
    for (const ClauseRow& c : kClauseRows) rows.push_back(MakeRow(c.id, c.title, {Opt("off", "Off"), Opt("on", "On")}, f.clauses.count(c.clause) ? "on" : "off"));
    rows.push_back(MakeRow("c_legend", "Legendary Pokemon", {Opt("yes", "Allowed"), Opt("no", "Not allowed")}, f.bannedCategories.count("legendary") ? "no" : "yes"));
    rows.push_back(MakeRow("c_myth", "Mythical Pokemon", {Opt("yes", "Allowed"), Opt("no", "Not allowed")}, f.bannedCategories.count("mythical") ? "no" : "yes"));
    const struct { const char* id; char kind; const char* title; } bans[] = {{"c_bsp", 'p', "Banned Pokemon"}, {"c_bmv", 'm', "Banned moves"}, {"c_bit", 'i', "Banned items"},
                                                                         {"c_bab", 'a', "Banned abilities"}};
    for (const auto& b : bans) {
      engine::rulesets::Format copy = f;
      const size_t n = BanSet(copy, b.kind)->size();
      rows.push_back(MakeRow(b.id, b.title, {Opt("line", n == 0 ? std::string("None") : std::to_string(n) + (n == 1 ? " on the list" : " on the list"))}, "line"));
    }
    rows.push_back(NumberRow("c_tmin", "Team size: at least", f.teamMin));
    rows.push_back(NumberRow("c_tmax", "Team size: at most", f.teamMax));
    rows.push_back(MakeRow("c_preview", "Team preview", {Opt("off", "Off"), Opt("on", "On: see both teams, then pick")}, f.teamPreview ? "on" : "off"));
    if (f.teamPreview) {
      rows.push_back(NumberRow("c_pick", "Pokemon picked", f.pick > 0 ? f.pick : f.teamMax));
      rows.push_back(MakeRow("c_ptime", "Time to pick", {Opt("0", "No limit"), Opt("30", "30 seconds"), Opt("60", "60 seconds"), Opt("90", "90 seconds")},
                             std::to_string(f.timerPreview)));
    }
    rows.push_back(MakeRow("c_clock", "Battle clock",
                           {Opt("0", "Off"), Opt("300", "5 minutes each"), Opt("600", "10 minutes each"), Opt("900", "15 minutes each"), Opt("1200", "20 minutes each")},
                           std::to_string(f.timerPerBattle)));
  }
  if (!pc.formats.empty() && pc.formatLine != nullptr && !r.format.empty() && r.format != kCustomFormat) {
    for (const char* what : {"clauses", "bans", "preview", "timers"}) {
      const char* title = std::string(what) == "clauses" ? "Clauses" : std::string(what) == "bans" ? "Bans" : std::string(what) == "preview" ? "Team preview" : "Timers";
      rows.push_back(MakeRow(what, title, {Opt("line", pc.formatLine(r, what))}, "line"));
    }
  }
  rows.push_back(MakeRow("items", "Items",
                         {Opt("none", "None"), Opt("bag", "Own bag items (never used up in the save)", r.team == "save", "Only with teams from a save."),
                          Opt("kit", "Standard kit (Max Potion, Full Heal, Revive)")},
                         r.items));
  rows.push_back(MakeRow("timer", "Time per choice",
                         {Opt("0", "No limit"), Opt("30", "30 seconds"), Opt("60", "60 seconds"), Opt("90", "90 seconds"), Opt("120", "120 seconds")},
                         std::to_string(r.timerSeconds)));
  rows.push_back(MakeRow("shadow", "Shadow Pokemon", {Opt("off", "Not allowed"), Opt("on", "Allowed")}, r.shadowAllowed ? "on" : "off"));
  if (r.shadowAllowed) {
    if (kOfferEditedShadowsRow) rows.push_back(MakeRow("edited", "Edited Shadows", {Opt("off", "Not allowed"), Opt("on", "Allowed")}, r.editedShadows ? "on" : "off"));
    rows.push_back(MakeRow("obey", "Shadow Pokemon obey", {Opt("story", "As in the story (they may refuse)"), Opt("purified", "Like purified ones")}, r.shadowObey));
  }
  if (!pc.formats.empty()) {
    std::vector<Option> ao = {Opt("", "As the VS menu picks it")};
    for (int i = 0; i < 6; i++) {
      const std::string name = i < static_cast<int>(pc.arenaNames.size()) && !pc.arenaNames[static_cast<size_t>(i)].empty() ? pc.arenaNames[static_cast<size_t>(i)] : "Arena " + std::to_string(i + 1);
      ao.push_back(Opt(std::to_string(i), name));
    }
    ao.push_back(Opt("random", "Random, any of the six"));
    rows.push_back(MakeRow("arena", "Arena", ao, r.arena));
    rows.push_back(MakeRow("watch", "Watchers", {Opt("", "Nobody may watch"), Opt("seconds", "Allowed, a few seconds behind"), Opt("1", "Allowed, one turn behind"),
                                                 Opt("2", "Allowed, two turns behind"), Opt("none", "Allowed, as it happens")}, r.watch));
    rows.push_back(MakeRow("people", "People in the room", {Opt("", "Two (you and a friend)"), Opt("4", "Up to 4"), Opt("8", "Up to 8")},
                           r.group > 0 ? std::to_string(r.group) : std::string()));
  }
  return rows;
}

RoomRules Sanitized(RoomRules r, const PcInfo& pc) {
  if (r.ruleSet != "classic" && !pc.gen4PackPresent) {
    r.ruleSet = "classic";
    r.rs.clear(), r.gens.clear(), r.details.clear();
  }
  {
    draft::Settings s = DraftOf(r);
    const bool source = r.team == "free14" || r.team == "save" || ((r.team == "draft" || r.team == "offer") && s.gen7);
    if (RoomGen57Pokemon(r) && (!pc.gen57Loaded || r.ruleSet == "classic" || !source)) SetRoomGen57(r, false);
    if ((r.team == "draft" || r.team == "offer") && s.gen7 && !RoomGen57Pokemon(r)) {
      s.gen7 = false;
      r.draft = draft::SettingsText(s);
    }
  }
  if (r.ruleSet == "classic") {
    if (r.team == "free14") r.team = "free12";
    if (r.team == "draft" || r.team == "offer") {
      draft::Settings s = DraftOf(r);
      if (s.gen4) {
        s.gen4 = false;
        r.draft = draft::SettingsText(s);
      }
    }
  }
  if (r.items == "bag" && r.team != "save") r.items = "none";
  if (!r.shadowAllowed) r.editedShadows = false;
  if (r.team == "preset") {
    r.pool.clear();
  } else {
    const std::vector<int> was = PoolGens(r);
    std::vector<int> keep;
    for (int g : was) if (g <= 3 || (g == 4 && pc.gen4PackPresent) || (g >= 5 && pc.gen4PackPresent && pc.gen57Loaded)) keep.push_back(g);
    if (keep.empty()) keep = {1, 2, 3};
    if (!r.pool.empty() || keep != was) SetPool(r, keep);
  }
  return r;
}

bool Cycle(RoomRules& r, const std::string& id, int dir, const PcInfo& pc) {
  const RoomRules before = r;
  std::vector<Row> rows = SettingRows(r, pc);
  Row* row = nullptr;
  for (Row& x : rows) {
    if (x.id == id) row = &x;
  }
  if (!row) return false;
  const int n = static_cast<int>(row->options.size());
  std::string value;
  if (row->number) {
    const int cur = std::atoi(row->options[0].value.c_str());
    int lo = 1, hi = 100, step = 1;
    if (id == "d_size") hi = 6;
    else if (id == "d_pool") lo = 4, hi = 120, step = 2;
    else if (id == "d_bans") lo = 0, hi = 5;
    else if (id == "d_offer") lo = 2, hi = 5;
    else if (id == "c_tmin" || id == "c_tmax" || id == "c_pick") hi = 6;
    value = std::to_string(std::max(lo, std::min(hi, cur + dir * step)));
  } else {
    int i = row->current;
    for (int k = 0; k < n; k++) {
      i = (i + dir + n) % n;
      if (row->options[static_cast<size_t>(i)].enabled) break;
    }
    if (!row->options[static_cast<size_t>(i)].enabled) return false;
    value = row->options[static_cast<size_t>(i)].value;
  }
  if (const ClauseRow* c = FindClauseRow(id)) {
    engine::rulesets::Format f = CustomFormatOf(r);
    if (value == "on") f.clauses.insert(c->clause); else f.clauses.erase(c->clause);
    SetCustom(r, f);
  } else if (id == "c_legend" || id == "c_myth" || id == "c_tmin" || id == "c_tmax" || id == "c_preview" || id == "c_pick" || id == "c_ptime" || id == "c_clock") {
    engine::rulesets::Format f = CustomFormatOf(r);
    const int n = std::atoi(value.c_str());
    const char* cat = id == "c_legend" ? "legendary" : "mythical";
    if (id == "c_legend" || id == "c_myth") { if (value == "no") f.bannedCategories.insert(cat); else f.bannedCategories.erase(cat); }
    else if (id == "c_tmin") f.teamMin = std::min(std::max(n, 1), 6), f.teamMax = std::max(f.teamMax, f.teamMin);
    else if (id == "c_tmax") f.teamMax = std::min(std::max(n, 1), 6), f.teamMin = std::min(f.teamMin, f.teamMax), f.pick = std::min(f.pick, f.teamMax);
    else if (id == "c_preview") { f.teamPreview = value == "on"; if (f.teamPreview && f.pick == 0) f.pick = std::min(3, f.teamMax); }
    else if (id == "c_pick") f.pick = std::min(std::max(n, 1), f.teamMax);
    else if (id == "c_ptime") f.timerPreview = n;
    else if (id == "c_clock") f.timerPerBattle = n;
    SetCustom(r, f);
  } else if (id == "arena") {
    r.arena = value;
  } else if (id == "watch") {
    r.watch = value;
  } else if (id == "people") {
    r.group = value.empty() ? 0 : std::clamp(std::atoi(value.c_str()), 3, 8);
  } else if (id == "format") {
    r.format = value;
    r.customFormat.clear(), r.reg.clear();
    r.formatHash.clear();
    r.sleepClause = r.preview = false, r.pick = r.previewSeconds = r.bankSeconds = 0;
    std::string err;
    if (!value.empty() && pc.applyFormat != nullptr && !pc.applyFormat(r)) { r = before; return false; }
  } else if (id == "rules") {
    const std::vector<int> pool = PoolGens(r);
    if (value == "gen5" || value == "gen6" || value == "gen7") SetRuleChoice(r, value, "3,4", "");
    else { r.ruleSet = value; r.rs.clear(); r.gens.clear(); r.details.clear(); }
    if (r.team != "preset") SetPool(r, pool);
    else if (RoomGen57Pokemon(before) && value != "classic") SetRoomGen57(r, true);
  } else if (id.size() == 5 && id.compare(0, 4, "pool") == 0 && id[4] >= '1' && id[4] <= '7') {
    std::vector<int> pool = PoolGens(r);
    const int gen = id[4] - '0';
    pool.erase(std::remove(pool.begin(), pool.end(), gen), pool.end());
    if (value == "on") pool.push_back(gen);
    if (pool.empty()) return false;
    std::sort(pool.begin(), pool.end());
    SetPool(r, pool);
  }
  else if (id == "split") r.split = value == "on";
  else if (id == "style") r.style = value;
  else if (id == "team") {
    const std::vector<int> pool = r.team == "preset" ? std::vector<int>{1, 2, 3} : PoolGens(r);
    r.team = value == "free" || value == "free17" ? "free12" : value;
    if ((value == "free" || value == "free12" || value == "free14" || value == "free17" || value == "draft" || value == "offer") && r.level == "asis") r.level = "all:50";
    if (value == "draft" || value == "offer") {
      draft::Settings s = DraftOf(r);
      draft::Settings d;
      d.mode = value == "offer" ? "offer" : "snake";
      r.draft = draft::SettingsText(d);
    } else {
      r.draft.clear();
    }
    if (r.team != "preset") SetPool(r, pool);
    else r.pool.clear(), SetRoomGen57(r, false);
  } else if (id == "level") {
    r.level = value == "asis" ? "asis" : value + ":" + std::to_string(LevelN(r.level));
  } else if (id == "levelN") {
    r.level = LevelKind(r.level) + ":" + value;
  } else if (id == "items") r.items = value;
  else if (id == "timer") r.timerSeconds = std::atoi(value.c_str());
  else if (id == "shadow") r.shadowAllowed = value == "on";
  else if (id == "edited" && kOfferEditedShadowsRow) r.editedShadows = value == "on";
  else if (id == "obey") r.shadowObey = value;
  else if (id == "gen57") SetRoomGen57(r, value == "on");
  else if (id.compare(0, 2, "d_") == 0) {
    draft::Settings s = DraftOf(r);
    if (id == "d_size") s.teamSize = std::atoi(value.c_str());
    else if (id == "d_pool") s.poolSize = std::atoi(value.c_str());
    else if (id == "d_bans") s.bans = std::atoi(value.c_str());
    else if (id == "d_offer") s.offerCount = std::atoi(value.c_str());
    else if (id == "d_first") s.first = value;
    else if (id == "d_evo") s.fullyEvolved = value != "any", s.finalStage = value == "final";
    else if (id == "d_legend") s.noLegend = value == "no";
    r.draft = draft::SettingsText(s);
  }
  r = Sanitized(r, pc);
  if (r.team == "draft" || r.team == "offer") {
    std::string why;
    draft::Settings s;
    if (!draft::ParseSettings(r.team == "offer" ? "offer" : "snake", r.draft, s, &why)) {
      r = before;
      return false;
    }
  }
  std::string why;
  if (!RulesValid(r, &why)) {
    r = before;
    return false;
  }
  if (id != "format" && id != "arena" && id != "watch" && id != "people" && !r.format.empty() && r.format != kCustomFormat && RulesToText(r) != RulesToText(before))
    r.format.clear(), r.formatHash.clear(), r.sleepClause = r.preview = false, r.pick = r.previewSeconds = r.bankSeconds = 0, r.reg.clear();
  return RulesToText(r) != RulesToText(before);
}

bool SelectFormat(RoomRules& r, const std::string& id, const PcInfo& pc) {
  const RoomRules before = r;
  if (id.empty() && r.format == kCustomFormat) return true;
  r.format = id;
  r.customFormat.clear(), r.reg.clear();
  r.formatHash.clear();
  r.sleepClause = r.preview = false, r.pick = r.previewSeconds = r.bankSeconds = 0;
  if (!id.empty()) {
    bool known = false, enabled = true;
    for (const PcInfo::FormatChoice& c : pc.formats) if (c.id == id) known = true, enabled = c.enabled;
    if (!known || !enabled || (pc.applyFormat != nullptr && !pc.applyFormat(r))) { r = before; return false; }
  }
  std::string why;
  if (!RulesValid(r, &why)) { r = before; return false; }
  return true;
}

std::vector<std::string> RoomLines(const RoomRules& r, const std::string& edition) {
  std::vector<std::string> l;
  const std::string old = RoomOldRuleSet(r);
  l.push_back(std::string("Rules: ") + (old == "gen4pokemon" ? (edition == "xg" ? "Gen 4 Pokemon with the classic XG rules" : "Gen 4 Pokemon with the classic XD rules") : old == "gen4" ? "Gen 4 Pokemon and moves" : old == "gen4mt" ? "Gen 4 Pokemon and moves with the modern types" : (edition == "xg" ? "Classic XG" : "Classic XD")));
  if (r.format == kCustomFormat) {
    const engine::rulesets::Format f = CustomFormatOf(r);
    std::string cl;
    for (const std::string& t : CustomClauseTitles(r)) cl += (cl.empty() ? "" : ", ") + t;
    l.push_back("The host's own rules: " + (cl.empty() ? std::string("no clauses") : cl));
    std::string bans;
    if (f.bannedCategories.count("legendary")) bans += "no legendary Pokemon";
    if (f.bannedCategories.count("mythical")) bans += std::string(bans.empty() ? "" : ", ") + "no mythical Pokemon";
    const struct { size_t n; const char* one; const char* many; } lists[] = {{f.bannedSpecies.size(), "Pokemon", "Pokemon"}, {f.bannedMoves.size(), "move", "moves"},
                                                                          {f.bannedItems.size(), "item", "items"}, {f.bannedAbilities.size(), "ability", "abilities"}};
    for (const auto& x : lists) if (x.n > 0) bans += std::string(bans.empty() ? "" : ", ") + std::to_string(x.n) + " " + (x.n == 1 ? x.one : x.many) + " banned";
    if (!bans.empty()) l.push_back("Bans: " + bans);
    if (f.teamMin != 1 || f.teamMax != 6) l.push_back("Team size: " + std::to_string(f.teamMin) + " to " + std::to_string(f.teamMax) + " Pokemon");
  } else if (!r.format.empty()) l.push_back("Format: " + r.format);
  if (!r.watch.empty()) l.push_back("Watchers: other players may watch this room's battles.");
  if (r.group > 0) l.push_back("A room for up to " + std::to_string(r.group) + " people: you can battle anyone in it, the host keeps everyone's record.");
  if (!r.arena.empty()) l.push_back("Arena: " + (r.arena == "random" ? std::string("a random one each battle") : "arena " + std::to_string(std::atoi(r.arena.c_str()) + 1)));
  if (!r.rs.empty() || !r.gens.empty() || !r.details.empty()) {
    l.push_back("Rule set: " + RoomRuleSetId(r) + ", Pokemon generations " + RoomGens(r) + (RoomDetails(r).empty() ? "" : ", details " + RoomDetails(r)));
  }
  l.push_back(std::string("Battle: ") + (r.style == "double" ? "double" : "single") + ", physical/special split " + (r.split ? "on" : "off"));
  std::string team = r.team == "preset"   ? "preset teams"
                     : r.team == "save"   ? "you bring a team from one of your saves"
                     : r.team == "free12" ? "free pick from Gen 1-3 Pokemon"
                     : r.team == "free14" ? (RoomGen57Pokemon(r) ? "free pick from Gen 1-7 Pokemon" : "free pick from Gen 1-4 Pokemon")
                     : r.team == "draft"  ? "snake draft"
                                          : "random offers";
  l.push_back("Teams: " + team);
  if (r.team == "draft" || r.team == "offer") l.push_back("Draft: " + draft::SettingsDescribe(DraftOf(r)));
  std::string lv = r.level == "asis" ? "as they are" : r.level.compare(0, 4, "all:") == 0 ? "all set to level " + r.level.substr(4) : "capped at level " + r.level.substr(4);
  l.push_back("Levels: " + lv);
  l.push_back(std::string("Items: ") + (r.items == "none" ? "none" : r.items == "bag" ? "your own bag items (not used up in your save)" : "standard kit (Max Potion, Full Heal, Revive)"));
  l.push_back("Time per choice: " + (r.timerSeconds == 0 ? std::string("no limit") : std::to_string(r.timerSeconds) + " seconds"));
  if (r.sleepClause) l.push_back("Sleep clause: a second foe cannot be put to sleep while one of that team is asleep.");
  if (r.preview) l.push_back("Team preview: you see your friend's team, then each of you picks " + std::to_string(r.pick > 0 ? r.pick : 6) + " Pokemon in the order you lead" +
                             (r.previewSeconds > 0 ? " (" + std::to_string(r.previewSeconds) + " seconds)." : "."));
  if (r.bankSeconds > 0) l.push_back("Battle clock: each player has " + std::to_string(r.bankSeconds / 60) + " minutes in all for their choices.");
  l.push_back(std::string("Shadow Pokemon: ") + (!r.shadowAllowed ? "not allowed" : r.shadowObey == "story" ? "allowed, they may refuse orders as in the story" : "allowed, they obey like purified ones"));
  if (r.shadowAllowed && kOfferEditedShadowsRow) l.push_back(std::string("Edited Shadows: ") + (r.editedShadows ? "allowed" : "not allowed"));
  return l;
}

std::string RulesToText(const RoomRules& r) {
  std::ostringstream o;
  o << "rules=" << r.ruleSet << ";items=" << r.items << ";timer=" << r.timerSeconds << ";shadow=" << (r.shadowAllowed ? "on" : "off")
    << ";shadow_obey=" << r.shadowObey << (r.editedShadows ? ";shadow_edited=on" : "") << ";level=" << r.level << ";team=" << r.team << ";split=" << (r.split ? "on" : "off") << ";style=" << r.style;
  if (!r.draft.empty()) o << ";draft=" << r.draft;
  if (!r.rs.empty()) o << ";rs=" << WireRuleSet(r.rs);
  if (!r.gens.empty()) o << ";gens=" << r.gens;
  if (!r.details.empty()) o << ";details=" << r.details;
  if (!r.format.empty()) o << ";format=" << r.format << ";fmthash=" << r.formatHash;
  if (r.sleepClause) o << ";sleep_clause=on";
  if (r.preview) o << ";preview=on;pick=" << r.pick << ";preview_timer=" << r.previewSeconds;
  if (r.bankSeconds > 0) o << ";bank=" << r.bankSeconds;
  if (!r.reg.empty()) o << ";reg=" << r.reg;
  if (!r.pool.empty()) o << ";pool=" << r.pool;
  if (!r.arena.empty()) o << ";arena=" << r.arena;
  if (!r.customFormat.empty()) o << ";fmt_text=" << EscapeFormatText(r.customFormat);
  if (!r.watch.empty()) o << ";watch=" << r.watch;
  if (r.group > 0) o << ";group=" << r.group;
  return o.str();
}

bool ToggleBan(RoomRules& r, char kind, int id) {
  engine::rulesets::Format f = CustomFormatOf(r);
  std::set<int>* set = BanSet(f, kind);
  if (set == nullptr || id <= 0 || id > 0xFFFF) return false;
  if (!set->erase(id)) {
    if (set->size() >= 60) return false;
    set->insert(id);
  }
  SetCustom(r, f);
  return true;
}
std::vector<int> Bans(const RoomRules& r, char kind) {
  engine::rulesets::Format f = CustomFormatOf(r);
  const std::set<int>* set = BanSet(f, kind);
  return set ? std::vector<int>(set->begin(), set->end()) : std::vector<int>();
}
std::string RowInfo(const std::string& id) {
  static const std::pair<const char*, const char*> k[] = {
      {"c_species", "Species clause: no two Pokemon of the same species in a team. Checked when the team is chosen."},
      {"c_item", "Item clause: no two Pokemon holding the same item. Checked when the team is chosen."},
      {"c_sleep", "Sleep clause: a move that would put a second Pokemon of a team to sleep fails while one of them is asleep. The game's own Colosseum rule, in the battle."},
      {"c_freeze", "Freeze clause: a second Pokemon of a team can't be frozen while one of them is frozen. The game's own Colosseum rule, in the battle."},
      {"c_ohko", "OHKO clause: moves that knock out in one hit (Fissure, Sheer Cold, Guillotine, Horn Drill) can't be in a team."},
      {"c_evasion", "Evasion clause: Double Team and Minimize can't be in a team."},
      {"c_selfko", "Self-KO clause: if Self-Destruct or Explosion knocks out the last Pokemon of both sides, the user loses. The game's own Colosseum rule."},
      {"c_dbond", "Destiny Bond and Perish Song fail when the user's side has one Pokemon left. The game's own Colosseum rule."},
      {"c_sonic", "Sonic Boom and Dragon Rage fail in the battle. The game's own Colosseum rule."},
      {"c_swap", "Skill Swap fails in the battle. The game's own Colosseum rule."},
      {"c_legend", "Legendary Pokemon (Mewtwo, Lugia, Groudon ...): allowed or not."},
      {"c_myth", "Mythical Pokemon (Mew, Celebi, Jirachi ...): allowed or not."},
      {"c_bsp", "Pokemon nobody may bring. A: open the list."},
      {"c_bmv", "Moves no team member may know. A: open the list."},
      {"c_bit", "Items no team member may hold. A: open the list."},
      {"c_bab", "Abilities no team member may have. A: open the list."},
      {"c_tmin", "The smallest team a player may bring."},
      {"c_tmax", "The biggest team a player may bring."},
      {"c_preview", "Team preview: both players see the other team first, then each picks the Pokemon that battle, in the order they lead."},
      {"c_pick", "How many Pokemon each player picks after the preview."},
      {"c_ptime", "Time to pick after the preview. When it runs out, the first Pokemon of the team are taken."},
      {"c_clock", "Each player's time for ALL their choices in the battle. When it runs out, every further choice is made at once."},
      {"watch", "Watchers: other players can watch the battles of this room with its code. They only see turns that are over, never a choice before it is made."},
      {"team", "Where the teams come from: preset teams, a team from one of your saves, a free pick, a snake draft or random offers. The Pokemon pool below says which generations may come."},
      {"rules", "The battle's rules: how moves, abilities, items and types work (Classic, Gen 4, Gen 5, 6, 7). Which Pokemon may come is the Pokemon pool on TEAMS."},
      {"pool1", "The Pokemon pool: which generations' Pokemon may come (free pick, the draft, the offers, a save's team). Switch each one in or out; at least one stays in."},
      {"pool2", "The Pokemon pool: which generations' Pokemon may come (free pick, the draft, the offers, a save's team). Switch each one in or out; at least one stays in."},
      {"pool3", "The Pokemon pool: which generations' Pokemon may come (free pick, the draft, the offers, a save's team). Switch each one in or out; at least one stays in."},
      {"pool4", "Gen 4 Pokemon (Turtwig to Arceus) need the Gen 4 pack on both PCs, made from Battle Revolution or from Ultra Sun / Ultra Moon."},
      {"pool5", "Gen 5 Pokemon need the Gen 5-7 pack (from Ultra Sun / Ultra Moon) on both PCs, the same version."},
      {"pool6", "Gen 6 Pokemon need the Gen 5-7 pack (from Ultra Sun / Ultra Moon) on both PCs, the same version."},
      {"pool7", "Gen 7 Pokemon, Alola forms included, need the Gen 5-7 pack (from Ultra Sun / Ultra Moon) on both PCs, the same version."},
      {"arena", "Where the battle is fought. Its ground changes Camouflage, Secret Power and Nature Power. Random: a new one each battle."},
  };
  for (const auto& e : k) if (id == e.first) return e.second;
  return std::string();
}

int RowTab(const std::string& id) {
  if (id == "team" || id == "gen57" || id.compare(0, 4, "pool") == 0 || id.compare(0, 2, "d_") == 0 || id == "c_tmin" || id == "c_tmax" || id == "c_preview" || id == "c_pick" ||
      id == "c_ptime" || id == "shadow" || id == "edited" || id == "obey" || id == "preview")
    return kTabTeams;
  if (FindClauseRow(id) != nullptr || id == "clauses") return kTabClauses;
  if (id == "c_legend" || id == "c_myth" || id == "c_bsp" || id == "c_bmv" || id == "c_bit" || id == "c_bab" || id == "bans") return kTabBans;
  if (id == "arena" || id == "watch" || id == "people" || id == "setups" || id == "local_cover") return kTabMore;
  return kTabRoom;
}
const char* TabTitle(int tab) {
  switch (tab) {
  case kTabRoom: return "ROOM";
  case kTabTeams: return "TEAMS";
  case kTabClauses: return "CLAUSES";
  case kTabBans: return "BANS";
  default: return "MORE";
  }
}
std::vector<Row> TabRows(const std::vector<Row>& rows, int tab) {
  std::vector<Row> out;
  for (const Row& r : rows) if (RowTab(r.id) == tab) out.push_back(r);
  return out;
}
RowShape ShapeOf(const Row& r) {
  if (r.id == "c_bsp" || r.id == "c_bmv" || r.id == "c_bit" || r.id == "c_bab" || r.id == "setups") return RowShape::Link;
  if (r.id == "format") return RowShape::Box;
  if (r.number) return RowShape::Arrows;
  if (r.options.size() <= 1) return RowShape::Info;
  if (r.options.size() == 2) return RowShape::Two;
  return r.options.size() >= 5 ? RowShape::Box : RowShape::Arrows;
}
std::string GreyedWhy(const Row& r) {
  std::string out;
  std::set<std::string> seen;
  for (const Option& o : r.options) {
    if (o.enabled || o.why.empty() || !seen.insert(o.why).second) continue;
    out += (out.empty() ? "" : " ") + o.label + ": " + o.why;
  }
  return out;
}

std::vector<std::string> CustomClauseTitles(const RoomRules& r) {
  std::vector<std::string> out;
  if (r.format != kCustomFormat) return out;
  const engine::rulesets::Format f = CustomFormatOf(r);
  for (const ClauseRow& c : kClauseRows) if (f.clauses.count(c.clause)) out.push_back(c.title);
  return out;
}

void Tally(Record& m, Outcome o) {
  switch (o) {
  case Outcome::Won: case Outcome::FriendQuit: m.wins++; break;
  case Outcome::Lost: case Outcome::YouQuit: m.losses++; break;
  case Outcome::Draw: m.draws++; break;
  case Outcome::ConnectionLost: case Outcome::Desync: m.unfinished++; break;
  }
}
std::string RecordText(const Record& r) {
  if (r.Battles() == 0) return "no battles yet";
  std::string t = std::to_string(r.wins) + (r.wins == 1 ? " win, " : " wins, ") + std::to_string(r.losses) + (r.losses == 1 ? " loss" : " losses");
  if (r.draws > 0) t += ", " + std::to_string(r.draws) + (r.draws == 1 ? " draw" : " draws");
  if (r.unfinished > 0) t += ", " + std::to_string(r.unfinished) + " unfinished";
  return t;
}
std::string RecordMsg(const Record& m) {
  return Msg("REC", std::to_string(m.wins) + " " + std::to_string(m.losses) + " " + std::to_string(m.draws) + " " + std::to_string(m.unfinished));
}
bool RecordsAgree(const Record& mine, const Record& friendsOwn) {
  const Record f = FriendView(friendsOwn);
  return f.wins == mine.wins && f.losses == mine.losses && f.draws == mine.draws && f.unfinished == mine.unfinished;
}
Record FriendView(const Record& m) {
  Record f = m;
  std::swap(f.wins, f.losses);
  return f;
}

std::string Msg(const std::string& verb, const std::string& arg) { return "L1 " + verb + (arg.empty() ? "" : " " + arg); }

bool Apply(Peer& p, const std::string& line) {
  if (line.compare(0, 3, "L1 ") != 0) return false;
  const std::string rest = line.substr(3);
  const size_t sp = rest.find(' ');
  const std::string verb = rest.substr(0, sp);
  const std::string arg = sp == std::string::npos ? "" : rest.substr(sp + 1);
  if (verb == "ACCEPT") p.accepted = true, p.declined = false;
  else if (verb == "DECLINE") p.declined = true, p.accepted = false;
  else if (verb == "TEAM") p.teamCount = std::atoi(arg.c_str());
  else if (verb == "READY") p.ready = true, p.nonce = static_cast<uint32_t>(std::strtoul(arg.c_str(), nullptr, 16));
  else if (verb == "UNREADY") p.ready = false;
  else if (verb == "REMATCH") p.rematch = true, p.nonce = static_cast<uint32_t>(std::strtoul(arg.c_str(), nullptr, 16));
  else if (verb == "LEAVE") p.left = true;
  else if (verb == "REFUSE") { if (p.refusals.size() < 4 && !arg.empty()) p.refusals.push_back(arg.substr(0, 300)); }
  else if (verb == "PV") p.pvTeam = true, p.pvIds = SplitInts(arg);
  else if (verb == "FMT") p.fmtText = UnescapeFormatText(arg.substr(0, 1500));
  else if (verb == "REC") {
    std::string a = arg;
    for (char& c : a) if (c == ' ') c = ',';
    const std::vector<int> n = SplitInts(a);
    if (n.size() == 4) p.haveRecord = true, p.record.wins = n[0], p.record.losses = n[1], p.record.draws = n[2], p.record.unfinished = n[3];
  }
  else if (verb == "PVC") p.pvCommit = true, p.pvCommitHex = arg;
  else if (verb == "PVR") {
    const size_t sp2 = arg.find(' ');
    p.pvReveal = true;
    p.pvNonce = arg.substr(0, sp2);
    p.pvList = sp2 == std::string::npos ? std::string() : arg.substr(sp2 + 1);
  }
  return true;
}

std::string JoinInts(const std::vector<int>& v) {
  std::string out;
  for (int n : v) out += (out.empty() ? "" : ",") + std::to_string(n);
  return out;
}
std::vector<int> SplitInts(const std::string& text) {
  std::vector<int> out;
  std::string cur;
  for (char c : text + ",") {
    if (c == ',') { if (!cur.empty()) out.push_back(std::atoi(cur.c_str())); cur.clear(); }
    else if (c >= '0' && c <= '9') cur += c;
  }
  return out;
}
bool PickValid(const std::vector<int>& pick, int teamSize, int want) {
  if (static_cast<int>(pick.size()) != want || want < 1) return false;
  for (size_t i = 0; i < pick.size(); i++) {
    if (pick[i] < 0 || pick[i] >= teamSize) return false;
    for (size_t j = 0; j < i; j++) if (pick[j] == pick[i]) return false;
  }
  return true;
}
std::vector<int> TimeoutPick(const std::vector<int>& chosen, int teamSize, int want) {
  std::vector<int> out;
  for (int c : chosen) if (static_cast<int>(out.size()) < want && c >= 0 && c < teamSize && std::find(out.begin(), out.end(), c) == out.end()) out.push_back(c);
  for (int i = 0; i < teamSize && static_cast<int>(out.size()) < want; i++) if (std::find(out.begin(), out.end(), i) == out.end()) out.push_back(i);
  return out;
}

Outcome OutcomeOf(unsigned result, bool host, bool desync) {
  if (desync) return Outcome::Desync;
  switch (result) {
  case 2: return host ? Outcome::Won : Outcome::Lost;
  case 3: return host ? Outcome::Lost : Outcome::Won;
  case 4: return host ? Outcome::YouQuit : Outcome::FriendQuit;
  case 5: return host ? Outcome::FriendQuit : Outcome::YouQuit;
  case 6: case 7: return Outcome::Draw;
  default: return Outcome::ConnectionLost;
  }
}

std::string OutcomeText(Outcome o) {
  switch (o) {
  case Outcome::Won: return "You won the battle!";
  case Outcome::Lost: return "You lost the battle.";
  case Outcome::YouQuit: return "You gave in. Your friend wins.";
  case Outcome::FriendQuit: return "Your friend gave in. You win!";
  case Outcome::ConnectionLost: return "The connection to your friend was lost. The battle ended without a winner.";
  case Outcome::Desync: return "The two games stopped agreeing about the battle, so it was ended. Nobody won.";
  case Outcome::Draw: return "The battle ended in a draw.";
  }
  return "";
}

std::string CleanName(const std::string& name) {
  std::string o;
  for (char c : name) {
    const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '.' || c == '-';
    if (ok && o.size() < 10) o += c;
  }
  while (!o.empty() && o.back() == ' ') o.pop_back();
  while (!o.empty() && o.front() == ' ') o.erase(o.begin());
  return o.empty() ? std::string("Player") : o;
}
GroupMember* Group::Find(int id) {
  for (GroupMember& m : members) if (m.id == id) return &m;
  return nullptr;
}
const GroupMember* Group::Find(int id) const {
  for (const GroupMember& m : members) if (m.id == id) return &m;
  return nullptr;
}
int Group::Join(const std::string& raw) {
  std::string name = CleanName(raw);
  for (GroupMember& m : members) {
    if (!m.here && m.name == name && m.id != 0) {
      m.here = true, m.with = -1, m.watch.clear();
      return m.id;
    }
  }
  auto taken = [&](const std::string& n) { for (const GroupMember& m : members) if (m.name == n) return true; return false; };
  for (int k = 2; taken(name) && k < 100; k++) name = CleanName(raw).substr(0, 8) + " " + std::to_string(k);
  GroupMember m;
  m.id = members.empty() ? 0 : nextId++;
  m.name = name;
  members.push_back(m);
  return m.id;
}
int Group::Here() const {
  int n = 0;
  for (const GroupMember& m : members) n += m.here ? 1 : 0;
  return n;
}
bool Group::Free(int id) const {
  const GroupMember* m = Find(id);
  return m != nullptr && m->here && m->with < 0;
}
void Group::End(int a) {
  GroupMember* m = Find(a);
  if (m == nullptr) return;
  if (GroupMember* p = Find(m->with); p != nullptr && p->with == a) p->with = -1, p->watch.clear();
  m->with = -1, m->watch.clear();
}
void Group::Leave(int id) {
  End(id);
  if (GroupMember* m = Find(id)) m->here = false;
}
void Group::Begin(int a, int b, const std::string& watchCode) {
  GroupMember* x = Find(a);
  GroupMember* y = Find(b);
  if (x == nullptr || y == nullptr || a == b) return;
  x->with = b, y->with = a;
  x->watch = y->watch = watchCode;
}
std::string GroupBoardMsg(const Group& g, int you) {
  std::string o = std::to_string(you) + " ";
  bool first = true;
  for (const GroupMember& m : g.members) {
    if (!first) o += ";";
    first = false;
    o += std::to_string(m.id) + "," + std::to_string(m.record.wins) + "," + std::to_string(m.record.losses) + "," + std::to_string(m.record.draws) + "," +
         std::to_string(m.record.unfinished) + "," + std::to_string(m.with) + "," + (m.here ? "1" : "0") + "," + m.watch + "," + CleanName(m.name);
  }
  return Msg("GR", o);
}
bool ParseGroupBoard(const std::string& arg, int& you, Group& out) {
  const size_t sp = arg.find(' ');
  if (sp == std::string::npos) return false;
  you = std::atoi(arg.substr(0, sp).c_str());
  Group g;
  std::string rest = arg.substr(sp + 1);
  size_t at = 0;
  while (at <= rest.size() && !rest.empty()) {
    const size_t end = std::min(rest.find(';', at), rest.size());
    const std::string item = rest.substr(at, end - at);
    std::vector<std::string> f;
    size_t p = 0;
    for (int k = 0; k < 8; k++) {
      const size_t c = item.find(',', p);
      if (c == std::string::npos) return false;
      f.push_back(item.substr(p, c - p));
      p = c + 1;
    }
    f.push_back(item.substr(p));
    GroupMember m;
    m.id = std::atoi(f[0].c_str());
    m.record.wins = std::atoi(f[1].c_str()), m.record.losses = std::atoi(f[2].c_str()), m.record.draws = std::atoi(f[3].c_str()), m.record.unfinished = std::atoi(f[4].c_str());
    m.with = std::atoi(f[5].c_str());
    m.here = f[6] == "1";
    m.watch = f[7].substr(0, 16);
    m.name = CleanName(f[8]);
    g.members.push_back(m);
    g.nextId = std::max(g.nextId, m.id + 1);
    if (g.members.size() > 64) return false;
    at = end + 1;
  }
  if (g.Find(you) == nullptr) return false;
  out = g;
  return true;
}
std::string BoardText(const Group& g) {
  std::string o;
  for (const GroupMember& m : g.members) {
    if (!o.empty()) o += ", ";
    o += m.name + " " + std::to_string(m.record.wins) + "-" + std::to_string(m.record.losses);
    if (m.record.draws > 0) o += "-" + std::to_string(m.record.draws);
  }
  return o;
}
bool ReportsAgree(Outcome a, Outcome b) {
  switch (a) {
  case Outcome::Won: return b == Outcome::Lost || b == Outcome::YouQuit;
  case Outcome::Lost: return b == Outcome::Won || b == Outcome::FriendQuit;
  case Outcome::YouQuit: return b == Outcome::FriendQuit || b == Outcome::Won;
  case Outcome::FriendQuit: return b == Outcome::YouQuit || b == Outcome::Lost;
  case Outcome::Draw: return b == Outcome::Draw;
  default: return false;
  }
}
void CountUnfinished(Group& g, int a, int b) {
  if (GroupMember* x = g.Find(a)) x->record.unfinished++;
  if (GroupMember* y = g.Find(b)) y->record.unfinished++;
}
void CountPair(Group& g, int a, Outcome oa, int b, Outcome ob) {
  if (!ReportsAgree(oa, ob)) return CountUnfinished(g, a, b);
  if (GroupMember* x = g.Find(a)) Tally(x->record, oa);
  if (GroupMember* y = g.Find(b)) Tally(y->record, ob);
}
bool SplitLine(const std::string& line, std::string& verb, std::vector<std::string>& args) {
  if (line.compare(0, 3, "L1 ") != 0) return false;
  args.clear();
  std::string cur;
  bool first = true;
  for (size_t i = 3; i <= line.size(); i++) {
    if (i == line.size() || line[i] == ' ') {
      if (first) verb = cur, first = false;
      else if (!cur.empty()) args.push_back(cur);
      cur.clear();
    } else cur += line[i];
  }
  return !verb.empty();
}

}
