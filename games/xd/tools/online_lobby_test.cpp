
#include <algorithm>
#include "../src/online_lobby.h"

#include "../src/online_setups.h"

#include <rulesets.h>

#include <filesystem>

#include <cctype>
#include <cstdio>
#include <string>

using namespace xd::online;

static int sFailed = 0, sChecks = 0;
#define CHECK(c)                                          \
  do {                                                    \
    sChecks++;                                            \
    if (!(c)) {                                           \
      sFailed++;                                          \
      std::printf("FAILED line %d: %s\n", __LINE__, #c);  \
    }                                                     \
  } while (0)

static const Row* Find(const std::vector<Row>& rows, const char* id) {
  for (const Row& r : rows) if (r.id == id) return &r;
  return nullptr;
}

int main() {
  PcInfo noPack, pack;
  pack.gen4PackPresent = true;
  RoomRules r = DefaultRoom();
  CHECK(r.timerSeconds == 90 && r.ruleSet == "classic" && r.team == "preset");
  std::vector<Row> rows = SettingRows(r, noPack);
  const Row* rules = Find(rows, "rules");
  CHECK(rules && rules->options.size() == 6 && rules->options[1].enabled == false && rules->options[2].enabled == false && !rules->options[1].why.empty());
  CHECK(rules->options[1].why.find("Ultra Sun") != std::string::npos && rules->options[1].why.find("Battle Revolution") != std::string::npos);
  CHECK(Find(rows, "levelN") == nullptr && Find(rows, "obey") == nullptr && Find(rows, "d_size") == nullptr);

  CHECK(!Cycle(r, "rules", 1, noPack) && r.ruleSet == "classic");
  CHECK(Cycle(r, "rules", 1, pack) && r.ruleSet == "gen4");
  CHECK(Cycle(r, "rules", -1, pack) && r.ruleSet == "classic");
  r.ruleSet = "gen4pokemon";
  CHECK(Sanitized(r, noPack).ruleSet == "classic" && Sanitized(r, pack).ruleSet == "gen4pokemon");

  r = DefaultRoom();
  for (int i = 0; i < 2; i++) Cycle(r, "team", 1, pack);
  CHECK(r.team == "free12" && r.level == "all:50");
  CHECK(Find(SettingRows(r, pack), "levelN") != nullptr);
  CHECK(Cycle(r, "levelN", 1, pack) && r.level == "all:51");
  CHECK(Find(SettingRows(r, pack), "team")->Current().value == "free");
  CHECK(Cycle(r, "team", 1, pack) && r.team == "draft");

  r = DefaultRoom();
  CHECK(Cycle(r, "items", 1, pack) && r.items == "kit");
  r.items = "bag";
  r = Sanitized(r, pack);
  CHECK(r.items == "none");

  r = DefaultRoom();
  for (int i = 0; i < 3; i++) Cycle(r, "team", 1, pack);
  CHECK(r.team == "draft");
  std::vector<Row> d = SettingRows(r, pack);
  CHECK(Find(d, "d_size") && Find(d, "d_pool") && Find(d, "d_bans") && Find(d, "d_offer") == nullptr);
  CHECK(Cycle(r, "d_size", -1, pack));
  std::string why;
  RoomRules back;
  CHECK(ParseRules(RulesToText(r), back, &why));
  CHECK(RulesToText(back) == RulesToText(r));
  CHECK(Cycle(r, "team", 1, pack) && r.team == "offer" && Find(SettingRows(r, pack), "d_offer"));

  r = DefaultRoom();
  CHECK(Find(SettingRows(r, pack), "edited") == nullptr);
  CHECK(Cycle(r, "shadow", 1, pack) && r.shadowAllowed && Find(SettingRows(r, pack), "obey"));
  {
    CHECK(Find(SettingRows(r, pack), "edited") == nullptr);
    CHECK(!Cycle(r, "edited", 1, pack) && !r.editedShadows);
  }

  r = DefaultRoom();
  CHECK(Cycle(r, "style", 1, pack) && r.style == "double");
  Fingerprint f;
  f.rules = r;
  Fingerprint g;
  CHECK(Decode(Encode(f), g) && g.rules.style == "double");
  CHECK(ParseRules(RulesToText(r), back, &why) && back.style == "double" && back.timerSeconds == 90);

  const std::vector<std::string> lines = RoomLines(r);
  CHECK(lines.size() >= 7 && lines[0].find("Classic XD") != std::string::npos);
  CHECK(RoomLines(r, "xg")[0].find("Classic XG") != std::string::npos);
  PcInfo xgPc;
  xgPc.edition = "xg";
  CHECK(SettingRows(r, xgPc)[0].options[0].label == "Classic XG");

  xgPc.gen4PackPresent = true;
  xgPc.gen4RulesOff = "XG has its own modern rules.";
  const Row xgRules = SettingRows(r, xgPc)[0];
  CHECK(xgRules.options[1].value == "gen4" && !xgRules.options[1].enabled && xgRules.options[1].why == xgPc.gen4RulesOff);
  CHECK(xgRules.options[2].value == "gen4mt" && !xgRules.options[2].enabled);
  {
    RoomRules x = DefaultRoom();
    x.team = "free12";
    CHECK(Find(SettingRows(x, xgPc), "pool4")->options[1].enabled && Cycle(x, "pool4", 1, xgPc) && x.ruleSet == "gen4pokemon");
  }

  PcInfo fmtPc = pack;
  fmtPc.formats = {{"gen4_singles", "Gen 4 Singles", true, ""}, {"xd_classic", "XD Classic", true, ""}};
  fmtPc.applyFormat = [](RoomRules& room) { room.ruleSet = "gen4"; room.level = "all:50"; room.formatHash = "abcd1234"; return true; };
  fmtPc.formatLine = [](const RoomRules&, const char* what) { return std::string(what) + " line"; };
  RoomRules fr = DefaultRoom();
  CHECK(SettingRows(fr, fmtPc)[0].id == "format" && SettingRows(fr, fmtPc)[0].options.size() == 3 && SettingRows(fr, fmtPc)[0].options[0].label == "Custom (your own rules)");
  CHECK(Find(SettingRows(fr, fmtPc), "clauses") == nullptr);
  CHECK(Cycle(fr, "format", 1, fmtPc) && fr.format == "gen4_singles" && fr.ruleSet == "gen4" && fr.formatHash == "abcd1234");
  CHECK(Find(SettingRows(fr, fmtPc), "clauses") != nullptr && Find(SettingRows(fr, fmtPc), "bans") != nullptr && Find(SettingRows(fr, fmtPc), "preview") != nullptr && Find(SettingRows(fr, fmtPc), "timers") != nullptr);
  fr.sleepClause = true, fr.preview = true, fr.pick = 3, fr.previewSeconds = 90, fr.bankSeconds = 420;
  CHECK(Cycle(fr, "timer", 1, fmtPc) && fr.format.empty() && fr.formatHash.empty());
  CHECK(!fr.sleepClause && !fr.preview && fr.pick == 0 && fr.previewSeconds == 0 && fr.bankSeconds == 0);
  CHECK(!Cycle(fr, "clauses", 1, fmtPc));
  PcInfo fmtNo = noPack;
  fmtNo.formats = {{"gen4_singles", "Gen 4 Singles", false, "Needs the Gen 4 pack."}};
  RoomRules fr2 = DefaultRoom();
  CHECK(!Cycle(fr2, "format", 1, fmtNo) && fr2.format.empty());

  Peer p;
  CHECK(Apply(p, Msg("ACCEPT")) && p.accepted);
  CHECK(Apply(p, Msg("TEAM", "3")) && p.teamCount == 3);
  CHECK(Apply(p, Msg("READY")) && p.ready);
  CHECK(Apply(p, Msg("UNREADY")) && !p.ready);
  CHECK(Apply(p, Msg("READY", "1a2b3c4d")) && p.ready && p.nonce == 0x1a2b3c4du);
  CHECK(!Apply(p, "T 1 abcd") && !Apply(p, "Z 123"));
  CHECK(Apply(p, Msg("LEAVE")) && p.left);
  {
    Peer q;
    CHECK(Apply(q, Msg("PV", "12,45,300,9")) && q.pvTeam && q.pvIds == std::vector<int>({12, 45, 300, 9}));
    CHECK(Apply(q, Msg("PVC", "abcdef0123")) && q.pvCommit && q.pvCommitHex == "abcdef0123");
    CHECK(Apply(q, Msg("PVR", "00ff 2,0,1")) && q.pvReveal && q.pvNonce == "00ff" && q.pvList == "2,0,1");
    CHECK(JoinInts({2, 0, 1}) == "2,0,1" && SplitInts("2,0,1") == std::vector<int>({2, 0, 1}) && SplitInts("").empty() && SplitInts("5,,7") == std::vector<int>({5, 7}));
    CHECK(PickValid({2, 0, 1}, 6, 3) && !PickValid({2, 0}, 6, 3) && !PickValid({2, 2, 1}, 6, 3) && !PickValid({2, 0, 6}, 6, 3) && !PickValid({-1, 0, 1}, 6, 3) && !PickValid({}, 6, 0));

    CHECK(TimeoutPick({}, 6, 3) == std::vector<int>({0, 1, 2}));
    CHECK(TimeoutPick({4}, 6, 3) == std::vector<int>({4, 0, 1}));
    CHECK(TimeoutPick({4, 1, 5, 2}, 6, 3) == std::vector<int>({4, 1, 5}));
    CHECK(TimeoutPick({7, 4, 4}, 6, 3) == std::vector<int>({4, 0, 1}));
    CHECK(TimeoutPick({}, 2, 3) == std::vector<int>({0, 1}));
  }

  CHECK(OutcomeOf(2, true, false) == Outcome::Won && OutcomeOf(2, false, false) == Outcome::Lost);
  CHECK(OutcomeOf(5, true, false) == Outcome::FriendQuit && OutcomeOf(5, false, false) == Outcome::YouQuit);
  CHECK(OutcomeOf(1, true, false) == Outcome::ConnectionLost && OutcomeOf(1, true, true) == Outcome::Desync);
  {
    PcInfo p57 = pack;
    p57.gen57Loaded = true;
    PcInfo here = pack;
    here.gen57Why = "This game has no Gen 5-7 Pokemon loaded.";
    auto has = [](const std::vector<std::string>& v, const char* x) { return std::find(v.begin(), v.end(), x) != v.end(); };
    RoomRules g = DefaultRoom();
    CHECK(Find(SettingRows(g, p57), "pool1") == nullptr);
    CHECK(Cycle(g, "team", 1, p57) && Cycle(g, "team", 1, p57) && g.team == "free12" && g.level == "all:50");
    CHECK(PoolGens(g) == std::vector<int>({1, 2, 3}) && g.pool.empty());
    for (int gen = 1; gen <= 7; gen++) CHECK(Find(SettingRows(g, p57), ("pool" + std::to_string(gen)).c_str()) != nullptr && RowTab("pool" + std::to_string(gen)) == kTabTeams);

    CHECK(!Find(SettingRows(g, noPack), "pool4")->options[1].enabled && Find(SettingRows(g, noPack), "pool4")->options[1].why.find("Ultra Sun") != std::string::npos);
    CHECK(!Find(SettingRows(g, here), "pool5")->options[1].enabled && Find(SettingRows(g, here), "pool5")->options[1].why == here.gen57Why);
    CHECK(Find(SettingRows(g, p57), "pool5")->options[1].enabled);

    CHECK(Cycle(g, "pool4", 1, pack) && g.ruleSet == "gen4pokemon" && g.team == "free14" && g.pool.empty() && g.rs.empty() && g.gens.empty());
    CHECK(RoomNeedsFeatures(g).empty() && RulesToText(g).find("pool=") == std::string::npos);
    CHECK(Find(SettingRows(g, pack), "rules")->Current().value == "classic");

    for (const char* id : {"pool5", "pool6", "pool7"}) CHECK(Cycle(g, id, 1, p57));
    CHECK(RoomGen57Pokemon(g) && g.team == "free14" && g.pool.empty() && PoolGens(g).size() == 7 && RoomNeedsFeatures(g).empty());

    CHECK(Cycle(g, "pool5", 1, p57) && g.pool == "1,2,3,4,6,7" && has(RoomNeedsFeatures(g), "pool") && RoomGen57Pokemon(g));
    CHECK(!PoolAllows(g, 5) && PoolAllows(g, 6) && PoolText(PoolGens(g)) == "Gen 1-4 and 6-7");

    RoomRules h = DefaultRoom();
    h.team = "free12";
    SetPool(h, {1, 4});
    CHECK(h.pool == "1,4" && h.ruleSet == "gen4pokemon" && h.team == "free14" && PoolText(PoolGens(h)) == "Gen 1 and 4" && has(RoomNeedsFeatures(h), "pool"));
    CHECK(Sanitized(h, pack).pool == "1,4");
    CHECK(Sanitized(h, noPack).pool == "1" && Sanitized(h, noPack).ruleSet == "classic" && PoolGens(Sanitized(h, noPack)) == std::vector<int>({1}));

    RoomRules one = DefaultRoom();
    one.team = "free12";
    SetPool(one, {2});
    CHECK(one.pool == "2" && !Cycle(one, "pool2", 1, pack) && !Find(SettingRows(one, pack), "pool2")->options[0].enabled);

    RoomRules k = h;
    CHECK(Cycle(k, "rules", 1, pack) && RoomRuleSetId(k) == "gen4" && k.pool == "1,4");
    CHECK(Cycle(k, "rules", -1, pack) && RoomRuleSetId(k) == "xd" && k.pool == "1,4" && k.ruleSet == "gen4pokemon");
    RoomRules gen4rules = DefaultRoom();
    gen4rules.team = "free12";
    CHECK(Cycle(gen4rules, "rules", 1, pack) && gen4rules.ruleSet == "gen4" && gen4rules.team == "free12" && gen4rules.pool.empty());

    std::string why2;
    RoomRules back2;
    CHECK(ParseRules(RulesToText(h), back2, &why2) && back2.pool == "1,4" && RulesToText(back2) == RulesToText(h));

    RoomRules d2 = DefaultRoom();
    CHECK(Cycle(d2, "team", 1, pack) && Cycle(d2, "team", 1, pack) && Cycle(d2, "team", 1, pack) && d2.team == "draft");
    CHECK(Find(SettingRows(d2, pack), "d_gen") == nullptr);
    CHECK(Cycle(d2, "pool4", 1, pack) && d2.draft.find("gen:4") != std::string::npos && d2.pool.empty());
    CHECK(Cycle(d2, "pool2", -1, pack) && d2.pool == "1,3,4" && d2.draft.find("gen:4") != std::string::npos);

    RoomRules sv = DefaultRoom();
    CHECK(Cycle(sv, "team", 1, p57) && sv.team == "save" && Find(SettingRows(sv, p57), "pool7") != nullptr);
    CHECK(Cycle(sv, "pool7", 1, p57) && RoomGen57Pokemon(sv) && sv.pool == "1,2,3,7");
    CHECK(Cycle(sv, "team", -1, p57) && sv.team == "preset" && sv.pool.empty() && !RoomGen57Pokemon(sv));

    CHECK(SpeciesGenOf(37, false) == 1 && SpeciesGenOf(37, true) == 7 && SpeciesGenOf(387, false) == 4 && SpeciesGenOf(722, false) == 7 && SpeciesGenOf(0, false) == 0);
  }

  {
    PcInfo pc = pack;
    pc.formats = {{"level50_singles", "Level 50 Singles", true, ""}};
    pc.applyFormat = [](RoomRules& room) { room.formatHash = "f0f0f0f0"; return true; };
    pc.formatLine = [](const RoomRules&, const char* what) { return std::string(what); };
    pc.arenaNames = {"Phenac Stadium", "", "", "", "", ""};
    RoomRules c = DefaultRoom();
    const std::vector<Row> rows = SettingRows(c, pc);
    for (const char* id : {"c_species", "c_item", "c_sleep", "c_freeze", "c_ohko", "c_evasion", "c_selfko", "c_dbond", "c_sonic", "c_swap", "c_legend", "c_myth", "c_bsp",
                           "c_bmv", "c_bit", "c_bab", "c_tmin", "c_tmax", "c_preview", "c_clock", "arena"})
      CHECK(Find(rows, id) != nullptr);
    CHECK(Find(rows, "c_pick") == nullptr && Find(rows, "clauses") == nullptr);
    const Row* ar = Find(rows, "arena");
    CHECK(ar && ar->options.size() == 8 && ar->options[0].value.empty() && ar->options[1].label == "Phenac Stadium" && ar->options[2].label == "Arena 2" && ar->options[7].value == "random");

    {
      size_t total = 0;
      for (int t = 0; t < kSettingsTabs; t++) {
        const std::vector<Row> tr = TabRows(rows, t);
        total += tr.size();
        for (const Row& x : tr) CHECK(RowTab(x.id) == t);
      }
      CHECK(total == rows.size());
      CHECK(RowTab("format") == kTabRoom && RowTab("rules") == kTabRoom && RowTab("c_clock") == kTabRoom && RowTab("team") == kTabTeams && RowTab("d_pool") == kTabTeams);
      CHECK(RowTab("c_species") == kTabClauses && RowTab("c_swap") == kTabClauses && RowTab("clauses") == kTabClauses && RowTab("c_bsp") == kTabBans && RowTab("c_legend") == kTabBans);
      CHECK(RowTab("arena") == kTabMore && RowTab("watch") == kTabMore && RowTab("setups") == kTabMore && RowTab("something_new") == kTabRoom);
      CHECK(std::string(TabTitle(kTabClauses)) == "CLAUSES" && std::string(TabTitle(kTabMore)) == "MORE");
      CHECK(ShapeOf(*Find(rows, "c_species")) == RowShape::Two && ShapeOf(*Find(rows, "c_tmin")) == RowShape::Arrows && ShapeOf(*Find(rows, "arena")) == RowShape::Box);
      CHECK(ShapeOf(*Find(rows, "c_bsp")) == RowShape::Link && ShapeOf(*Find(rows, "format")) == RowShape::Box && ShapeOf(*Find(rows, "rules")) == RowShape::Box);
      CHECK(ShapeOf(*Find(rows, "level")) == RowShape::Arrows && ShapeOf(*Find(rows, "c_clock")) == RowShape::Box);
      const std::vector<Row> plainRows = SettingRows(DefaultRoom(), noPack);
      const Row* tm = Find(plainRows, "team");
      CHECK(tm && GreyedWhy(*tm).empty() && GreyedWhy(*Find(rows, "style")).empty());
      RoomRules fr = DefaultRoom();
      fr.team = "free12";
      CHECK(GreyedWhy(*Find(SettingRows(fr, noPack), "pool4")).find("Gen 4 pack") != std::string::npos);
    }
    CHECK(Cycle(c, "c_species", 1, pc) && c.format == kCustomFormat && CustomFormatOf(c).clauses.count("species") && c.formatHash.size() == 8);
    CHECK(Cycle(c, "c_freeze", 1, pc) && c.reg == "freeze" && NeedsExtras(c));
    CHECK(Cycle(c, "c_selfko", 1, pc) && Cycle(c, "c_dbond", 1, pc) && Cycle(c, "c_sonic", 1, pc) && Cycle(c, "c_swap", 1, pc) && c.reg == "dbond,freeze,selfko,sonic,swap");
    CHECK(Cycle(c, "c_sleep", 1, pc) && c.sleepClause);
    CHECK(Cycle(c, "c_ohko", 1, pc) && Cycle(c, "c_evasion", 1, pc) && Cycle(c, "c_item", 1, pc) && CustomClauseTitles(c).size() == 10);
    CHECK(Find(SettingRows(c, pc), "c_sonic")->Current().value == "on");
    CHECK(Cycle(c, "c_sonic", 1, pc) && c.reg == "dbond,freeze,selfko,swap");
    CHECK(Cycle(c, "c_legend", 1, pc) && CustomFormatOf(c).bannedCategories.count("legendary"));
    CHECK(Cycle(c, "c_tmax", -1, pc) && CustomFormatOf(c).teamMax == 5 && Cycle(c, "c_tmin", 1, pc) && CustomFormatOf(c).teamMin == 2);
    CHECK(Cycle(c, "c_preview", 1, pc) && c.preview && c.pick == 3 && Find(SettingRows(c, pc), "c_pick") != nullptr);
    CHECK(Cycle(c, "c_pick", 1, pc) && c.pick == 4 && Cycle(c, "c_ptime", 1, pc) && c.previewSeconds == 30);
    CHECK(Cycle(c, "c_clock", 1, pc) && c.bankSeconds == 300);
    CHECK(Cycle(c, "timer", 1, pc) && c.format == kCustomFormat && c.sleepClause);
    CHECK(ToggleBan(c, 'p', 150) && ToggleBan(c, 'm', 12) && ToggleBan(c, 'i', 21) && ToggleBan(c, 'a', 22) && Bans(c, 'p') == std::vector<int>{150});
    CHECK(Find(SettingRows(c, pc), "c_bsp")->Current().label == "1 on the list");
    CHECK(ToggleBan(c, 'p', 150) && Bans(c, 'p').empty() && !ToggleBan(c, 'x', 1) && !ToggleBan(c, 'p', 0));
    RoomRules back;
    std::string err;
    CHECK(ParseRules(RulesToText(c), back, &err) && back.customFormat == c.customFormat && back.reg == c.reg && back.formatHash == c.formatHash);
    const std::vector<std::string> lines = RoomLines(c);
    bool own = false, bans = false;
    for (const std::string& l : lines) own |= l.find("The host's own rules: Species clause") == 0, bans |= l.find("Bans: no legendary Pokemon, 1 move banned, 1 item banned, 1 ability banned") == 0;
    CHECK(own && bans);
    RoomRules p = DefaultRoom();
    CHECK(Cycle(p, "c_ohko", 1, pc) && p.format == kCustomFormat && Cycle(p, "c_ohko", 1, pc) && p.format.empty() && p.customFormat.empty());
    CHECK(SelectFormat(c, "", pc) && c.format == kCustomFormat);
    CHECK(Cycle(c, "format", 1, pc) && c.format == "level50_singles" && c.customFormat.empty() && c.reg.empty());
    RoomRules a = DefaultRoom();
    CHECK(Cycle(a, "arena", 1, pc) && a.arena == "0" && Cycle(a, "arena", -1, pc) && a.arena.empty() && Cycle(a, "arena", -1, pc) && a.arena == "random");
    a.format = "level50_singles";
    CHECK(Cycle(a, "arena", 1, pc) && a.format == "level50_singles" && a.arena.empty());
    CHECK(Cycle(a, "watch", 1, pc) && a.watch == "seconds" && a.format == "level50_singles" && RoomNeedsFeatures(a).empty());
    {
      RoomRules w2;
      std::string e3;
      CHECK(ParseRules(RulesToText(a), w2, &e3) && w2.watch == "seconds");
      Fingerprint wf;
      wf.rules = a;
      Fingerprint wg;
      CHECK(Decode(Encode(wf), wg) && wg.rules.watch == "seconds");
    }
    Record rec;
    CHECK(RecordText(rec) == "no battles yet");
    Tally(rec, Outcome::Won), Tally(rec, Outcome::Won), Tally(rec, Outcome::Lost), Tally(rec, Outcome::FriendQuit), Tally(rec, Outcome::Draw), Tally(rec, Outcome::Desync);
    CHECK(rec.wins == 3 && rec.losses == 1 && rec.draws == 1 && rec.unfinished == 1 && rec.Battles() == 6);
    CHECK(RecordText(rec) == "3 wins, 1 loss, 1 draw, 1 unfinished" && FriendView(rec).wins == 1 && FriendView(rec).losses == 3);
    Peer pr;
    CHECK(Apply(pr, "L1 REC 3 1 1 1") && pr.haveRecord && pr.record.wins == 3 && pr.record.unfinished == 1);
    {
      Record mine;
      mine.wins = 1, mine.losses = 3, mine.draws = 1, mine.unfinished = 1;
      Peer back;
      CHECK(Apply(back, RecordMsg(mine)) && back.haveRecord && back.record.wins == 1 && back.record.losses == 3);
      CHECK(RecordsAgree(mine, pr.record) && !RecordsAgree(pr.record, pr.record) && RecordMsg(Record()) == Msg("REC", "0 0 0 0"));
    }
    CHECK(Apply(pr, Msg("FMT", EscapeFormatText("id=custom;clauses=sleep"))) && pr.fmtText == "id=custom;clauses=sleep");
  }

  {
    PcInfo pc;
    pc.formats = {{"level50_singles", "Level 50 Singles", true, ""}};
    RoomRules plain = DefaultRoom();
    const std::string code = ShareCode(plain);
    RoomRules got;
    std::string err;
    CHECK(code.compare(0, 4, "XD9-") == 0 && code.size() < 60 && ParseShareCode(code, got, &err) && RulesToText(got) == RulesToText(plain));
    std::printf("  share code of a plain room: %s (%d characters)\n", code.c_str(), static_cast<int>(code.size()));
    RoomRules own = DefaultRoom();
    Cycle(own, "c_species", 1, pc), Cycle(own, "c_sleep", 1, pc), Cycle(own, "c_freeze", 1, pc), Cycle(own, "c_legend", 1, pc), Cycle(own, "arena", -1, pc);
    for (int id : {150, 151, 249, 250, 382, 383, 384, 385, 386, 251}) ToggleBan(own, 'p', id);
    ToggleBan(own, 'm', 12), ToggleBan(own, 'i', 21);
    const std::string code2 = ShareCode(own);
    std::printf("  share code with own rules + 10 bans: %s (%d characters)\n", code2.c_str(), static_cast<int>(code2.size()));
    CHECK(code2.size() < 200 && ParseShareCode(code2, got, &err) && RulesToText(got) == RulesToText(own) && got.formatHash == own.formatHash && got.reg == "freeze");

    std::string typed;
    for (char c : code2) { if (c == '-') { typed += ' '; continue; } char d = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); if (d == '0') d = 'o'; if (d == '1') d = 'l'; typed += d; }
    CHECK(ParseShareCode(typed, got, &err) && RulesToText(got) == RulesToText(own));

    std::string bad = code2;
    bad[bad.size() - 3] = bad[bad.size() - 3] == 'A' ? 'B' : 'A';
    CHECK(!ParseShareCode(bad, got, &err) && !err.empty());
    CHECK(!ParseShareCode("K7M-2PQ", got, &err) && err.find("XD9") != std::string::npos);
    CHECK(!ParseShareCode("XD9-UUUU", got, &err));

    const std::filesystem::path dir = std::filesystem::temp_directory_path() / "online_lobby_test_setups";
    std::filesystem::remove_all(dir);
    CHECK(ListSetups(dir).empty() && NextSetupName(dir) == "Setup 1");
    CHECK(SaveSetup(dir, "My cup!", own, &err) && SaveSetup(dir, "Setup 1", plain, &err) && !SaveSetup(dir, "!!", plain, &err));
    const std::vector<SavedSetup> list = ListSetups(dir);
    CHECK(list.size() == 2 && list[0].name == "My cup" && RulesToText(list[0].rules) == RulesToText(own) && list[1].name == "Setup 1" && NextSetupName(dir) == "Setup 2");
    CHECK(CleanSetupName("  a/b\\c:d  ") == "abcd" && DeleteSetup(dir, "My cup") && ListSetups(dir).size() == 1);
    std::filesystem::remove_all(dir);
  }
  {
    RoomRules two = DefaultRoom();
    CHECK(two.group == 0 && RoomNeedsFeatures(two).empty());

    Fingerprint f2;
    f2.caps.protocol = 3, f2.caps.disc = "GXXE01", f2.caps.features = kThisVersionFeatures;
    f2.rules = two;
    const std::vector<uint8_t> b2 = Encode(f2);
    CHECK(std::string(b2.begin(), b2.end()).find("group") == std::string::npos && RulesToText(two).find("group") == std::string::npos);

    RoomRules g = two;
    PcInfo pc;
    pc.formats = {{"", "Custom"}};
    bool rowThere = false;
    for (const Row& row : SettingRows(g, pc)) {
      if (row.id != "people") continue;
      rowThere = true;
      CHECK(row.options.size() == 3 && row.current == 0);
    }
    CHECK(rowThere && RowTab("people") == kTabMore);
    CHECK(Cycle(g, "people", 1, pc) && g.group == 4);
    CHECK(Cycle(g, "people", 1, pc) && g.group == 8);
    CHECK(RoomNeedsFeatures(g) == std::vector<std::string>{"group"});
    Fingerprint fg = f2;
    fg.rules = g;
    Fingerprint back;
    CHECK(Decode(Encode(fg), back) && back.rules.group == 8);
    RoomRules parsed;
    std::string why;
    CHECK(ParseRules(RulesToText(g), parsed, &why) && parsed.group == 8);
    CHECK(RulesText(g).find("up to 8 people") != std::string::npos);

    Capabilities host = f2.caps, old = f2.caps, now = f2.caps;
    old.features.clear();
    CHECK(Judge(host, two, old, false).Ok());
    CHECK(!Judge(host, g, old, false).Ok());
    CHECK(Judge(host, g, now, false).Ok());

    Group grp;
    CHECK(grp.Join("ANA") == 0 && grp.Join("BEN") == 1 && grp.Join("CY;,x") == 2 && grp.Find(2)->name == "CYx");
    CHECK(grp.Join("BEN") == 3 && grp.Find(3)->name == "BEN 2");
    CHECK(grp.Here() == 4 && grp.Free(1) && grp.Free(2));
    grp.Begin(1, 2, "K7M2PQ");
    CHECK(!grp.Free(1) && !grp.Free(2) && grp.Find(1)->with == 2 && grp.Find(2)->watch == "K7M2PQ" && grp.Free(0));
    CountPair(grp, 1, Outcome::Won, 2, Outcome::Lost);
    CHECK(grp.Find(1)->record.wins == 1 && grp.Find(2)->record.losses == 1);
    CountPair(grp, 1, Outcome::Won, 2, Outcome::Won);
    CHECK(grp.Find(1)->record.unfinished == 1 && grp.Find(2)->record.unfinished == 1 && grp.Find(1)->record.wins == 1);
    CountPair(grp, 2, Outcome::FriendQuit, 1, Outcome::YouQuit);
    CHECK(grp.Find(2)->record.wins == 1 && grp.Find(1)->record.losses == 1);
    CHECK(!ReportsAgree(Outcome::ConnectionLost, Outcome::ConnectionLost) && ReportsAgree(Outcome::Draw, Outcome::Draw));
    grp.End(1);
    CHECK(grp.Free(1) && grp.Free(2) && grp.Find(2)->watch.empty());

    std::string verb;
    std::vector<std::string> args;
    const std::string line = GroupBoardMsg(grp, 2);
    CHECK(SplitLine(line, verb, args) && verb == "GR");
    Group seen;
    int you = -1;
    CHECK(ParseGroupBoard(line.substr(6), you, seen) && you == 2 && seen.members.size() == 4 && seen.Find(1)->record.unfinished == 1 && seen.Find(3)->name == "BEN 2");
    CHECK(!ParseGroupBoard("9 0,0,0,0,0,-1,1,,ANA", you, seen));
    CHECK(BoardText(grp) == "ANA 0-0, BEN 1-1, CYx 1-1, BEN 2 0-0");

    grp.Begin(2, 3, "");
    grp.Leave(2);
    CHECK(grp.Here() == 3 && grp.Free(3) && !grp.Free(2) && grp.Find(2)->record.wins == 1);
    CHECK(grp.Join("CYx") == 2 && grp.Free(2) && grp.Find(2)->record.wins == 1 && grp.Here() == 4);
    CHECK(SplitLine("L1 GGO ABCDEF 1 3", verb, args) && verb == "GGO" && args.size() == 3 && args[2] == "3" && !SplitLine("K 1 2", verb, args));
    CHECK(CleanName("   ") == "Player" && CleanName("ABCDEFGHIJKLMN") == "ABCDEFGHIJ");
  }
  std::printf("%d checks, %d failed\n", sChecks, sFailed);
  return sFailed ? 1 : 0;
}
