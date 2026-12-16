
#include "../src/online_room.h"

#include <rulesets.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

using namespace xd::online;

static int sFailed = 0, sChecks = 0;
#define CHECK(c)                                                                  \
  do {                                                                            \
    sChecks++;                                                                    \
    if (!(c)) {                                                                   \
      sFailed++;                                                                  \
      std::printf("FAILED line %d: %s\n", __LINE__, #c);                          \
    }                                                                             \
  } while (0)

static bool Has(const std::vector<std::string>& v, const char* part) {
  for (const std::string& s : v) {
    if (s.find(part) != std::string::npos) return true;
  }
  return false;
}

int main(int argc, char** argv) {
  if (argc >= 3 && std::string(argv[1]) == "--digest") {
    bool g57 = false, legacy = false;
    for (int i = 3; i < argc; i++) g57 = g57 || std::string(argv[i]) == "gen57", legacy = legacy || std::string(argv[i]) == "legacy";
    std::printf("%s\n", (legacy ? PackLegacyDigest(argv[2], g57) : PackBattleDigest(argv[2], g57)).c_str());
    return 0;
  }
  RoomRules r;
  std::string err;
  CHECK(ParseRules("", r, &err));
  CHECK(r.ruleSet == "classic" && r.items == "none" && r.timerSeconds == 0 && !r.shadowAllowed);
  CHECK(ParseRules("rules=gen4;items=kit;timer=60;shadow=on;shadow_obey=purified;level=all:50;team=free14", r, &err));
  CHECK(r.ruleSet == "gen4" && r.items == "kit" && r.timerSeconds == 60 && r.shadowAllowed && r.level == "all:50" && r.team == "free14");
  CHECK(!ParseRules("rules=gen9", r, &err));

  CHECK(ParseRules("shadow=on", r, &err) && r.shadowAllowed && !r.editedShadows);
  CHECK(ParseRules("shadow=on;shadow_edited=on", r, &err) && r.editedShadows && RulesKeyText(r).find("shadow_edited=on") != std::string::npos);
  RoomRules edited = r;
  CHECK(ParseRules(RulesKeyText(edited), r, &err) && r.editedShadows);
  r.editedShadows = false;
  CHECK(RulesKeyText(r).find("shadow_edited") == std::string::npos && RulesText(edited, "xd").find("save editor") != std::string::npos && RulesText(r, "xd").find("save editor") == std::string::npos);
  {
    Fingerprint a, b;
    a.rules = edited;
    CHECK(Decode(Encode(a), b) && b.rules.editedShadows);
    a.rules.editedShadows = false;
    const std::vector<uint8_t> enc = Encode(a);
    CHECK(Decode(enc, b) && !b.rules.editedShadows && std::string(enc.begin(), enc.end()).find("r.edsh") == std::string::npos);
  }

  CHECK(ParseRules("rules=gen4pokemon;team=free14", r, &err) && r.ruleSet == "gen4pokemon");
  CHECK(RoomGen4Pokemon("gen4pokemon") && !RoomGen4Rules("gen4pokemon"));
  CHECK(RoomGen4Pokemon("gen4") && RoomGen4Rules("gen4") && RoomGen4Pokemon("gen4mt") && RoomGen4Rules("gen4mt"));
  CHECK(!RoomGen4Pokemon("classic") && !RoomGen4Rules("classic"));
  CHECK(RulesText(r).find("Gen 4 Pokemon with the classic XD rules") != std::string::npos);
  CHECK(!ParseRules("timer=45", r, &err));
  CHECK(!ParseRules("items=balls", r, &err));
  CHECK(!ParseRules("level=cap:0", r, &err));
  CHECK(!ParseRules("level=all:101", r, &err));
  CHECK(!ParseRules("colour=red", r, &err) && err.find("colour") != std::string::npos);
  CHECK(!ParseRules("rules=classic;team=free14", r, &err));
  CHECK(ParseRules("rules=gen4mt;items=bag;timer=120", r, &err));
  CHECK(!RulesText(r).empty());

  Fingerprint host;
  host.caps.ruleSet = "gen4";
  host.caps.gen4Pack = "00ff00ff00ff00ff";
  host.caps.mods = "alpha,beta";
  host.caps.tables = 0x1234;
  host.rules.ruleSet = "gen4";
  host.rules.items = "kit";
  host.rules.timerSeconds = 90;
  host.rules.shadowAllowed = true;
  host.rules.level = "cap:50";
  host.rules.team = "free12";
  std::vector<uint8_t> blob = Encode(host);
  CHECK(blob.size() <= 400);
  Fingerprint back;
  CHECK(Decode(blob, back));
  CHECK(back.caps.ruleSet == "gen4" && back.caps.gen4Pack == host.caps.gen4Pack && back.caps.mods == "alpha,beta" && back.caps.tables == 0x1234);
  CHECK(back.rules.items == "kit" && back.rules.timerSeconds == 90 && back.rules.shadowAllowed && back.rules.level == "cap:50" && back.rules.team == "free12");
  std::vector<uint8_t> bad = blob;
  bad[0] = 'Y';
  CHECK(!Decode(bad, back));
  CHECK(!Decode({}, back));


  CHECK(Judge(back.caps, back.rules, host.caps, true).Ok() && !Judge(back.caps, back.rules, host.caps, true).NeedsRestart());
  CHECK(Judge(host.caps, host.rules, host.caps, false).Ok());


  Capabilities plain;
  Verdict v = Judge(back.caps, back.rules, plain, true);
  CHECK(!v.Ok() && Has(v.refuse, "Gen 4 pack from your Pokemon Battle Revolution disc"));
  CHECK(Has(Judge(host.caps, host.rules, plain, false).refuse, "does not have the Gen 4 pack"));


  Capabilities noData = host.caps;
  noData.ruleSet = "classic";
  v = Judge(back.caps, back.rules, noData, true);
  CHECK(v.Ok() && v.NeedsRestart() && Has(v.restart, "restarts with the Gen 4"));


  Capabilities otherPack = host.caps;
  otherPack.gen4Pack = "aaaaaaaaaaaaaaaa";
  CHECK(Has(Judge(back.caps, back.rules, otherPack, true).refuse, "different version"));

  {

    Capabilities newPbr = host.caps, newUsum = host.caps, oldPbr = host.caps, oldUsum = host.caps;
    newPbr.packFormat = newUsum.packFormat = 2;
    newPbr.gen4Pack = newUsum.gen4Pack = "N1N1N1N1N1N1N1N1";
    newPbr.gen4PackLegacy = "L1L1L1L1L1L1L1L1";
    newUsum.gen4PackLegacy = "L2L2L2L2L2L2L2L2";
    oldPbr.packFormat = oldUsum.packFormat = 1;
    oldPbr.gen4Pack = "L1L1L1L1L1L1L1L1";
    oldUsum.gen4Pack = "L2L2L2L2L2L2L2L2";
    const RoomRules& rr = back.rules;

    CHECK(Judge(newPbr, rr, newUsum, true).Ok() && Judge(newUsum, rr, newPbr, false).Ok());

    CHECK(Judge(oldPbr, rr, newPbr, true).Ok() && Judge(newPbr, rr, oldPbr, true).Ok() && Judge(oldPbr, rr, newPbr, false).Ok());

    CHECK(Has(Judge(oldPbr, rr, newUsum, true).refuse, "checks the Gen 4 pack another way"));
    CHECK(Has(Judge(newUsum, rr, oldPbr, true).refuse, "checks the Gen 4 pack another way"));
    CHECK(Has(Judge(newUsum, rr, oldPbr, false).refuse, "checks the Gen 4 pack another way"));
    CHECK(!Has(Judge(oldPbr, rr, newUsum, true).refuse, "Make the pack again"));

    CHECK(Judge(oldPbr, rr, oldPbr, true).Ok());
    CHECK(Has(Judge(oldPbr, rr, oldUsum, true).refuse, "different version") && !Has(Judge(oldPbr, rr, oldUsum, true).refuse, "another way"));

    Fingerprint f, g, h;
    f.caps = newPbr;
    const std::vector<uint8_t> blob = Encode(f);
    std::string text(blob.begin(), blob.end());
    CHECK(text.find("pack=L1L1L1L1L1L1L1L1\n") != std::string::npos && text.find("packd=N1N1N1N1N1N1N1N1\n") != std::string::npos && text.find("packfmt=2\n") != std::string::npos);
    CHECK(Decode(blob, g) && g.caps.packFormat == 2 && g.caps.gen4Pack == newPbr.gen4Pack && g.caps.gen4PackLegacy == newPbr.gen4PackLegacy);
    Fingerprint o;
    o.caps = oldPbr;
    const std::vector<uint8_t> oblob = Encode(o);
    std::string otext(oblob.begin(), oblob.end());
    otext.erase(otext.find("packfmt=1\n"), 11);
    CHECK(otext.find("packd=") == std::string::npos && Decode(std::vector<uint8_t>(otext.begin(), otext.end()), h) && h.caps.packFormat == 1 && h.caps.gen4Pack == oldPbr.gen4Pack);

    RoomRules classicRoom2;
    CHECK(Judge(oldUsum, classicRoom2, newPbr, true).Ok());

    newPbr.gen4Pack += "+g57AAAAAAAAAAAAAAAA";
    newPbr.gen4PackLegacy += "+g57BBBBBBBBBBBBBBBB";
    oldPbr.gen4Pack += "+g57BBBBBBBBBBBBBBBB";
    RoomRules r57 = rr;
    SetRoomGen57(r57, true);
    CHECK(Judge(oldPbr, r57, newPbr, true).Ok());
    oldPbr.gen4Pack = "L1L1L1L1L1L1L1L1+g57CCCCCCCCCCCCCCCC";
    CHECK(Has(Judge(oldPbr, r57, newPbr, true).refuse, "another way"));
  }


  RoomRules classicRoom;
  Capabilities classicHost;
  classicHost.mods = host.caps.mods;
  CHECK(Judge(classicHost, classicRoom, host.caps, true).Ok() && !Judge(classicHost, classicRoom, host.caps, true).NeedsRestart());


  Capabilities mods = host.caps;
  mods.mods = "alpha";
  v = Judge(back.caps, back.rules, mods, true);
  CHECK(!v.Ok() && Has(v.refuse, "beta"));
  mods.mods = "alpha,beta,gamma";
  v = Judge(back.caps, back.rules, mods, true);
  CHECK(v.Ok() && v.NeedsRestart() && Has(v.restart, "gamma"));

  {
    Capabilities mine = host.caps;
    mine.mods = "alpha";
    mine.modsBlocked = {"beta"};
    mine.modAssets = {{"beta", "Gen 5-7 pack"}};
    v = Judge(back.caps, back.rules, mine, true);
    CHECK(!v.Ok() && Has(v.refuse, "needs extra assets") && Has(v.refuse, "Gen 5-7 pack") && Has(v.refuse, "Extra assets page") && !Has(v.refuse, "does not have"));
    Capabilities guest = host.caps;
    guest.mods = "alpha";
    Capabilities hostCaps = back.caps;
    hostCaps.modAssets = {{"beta", "Gen 5-7 pack"}};
    v = Judge(hostCaps, back.rules, guest, false);
    CHECK(!v.Ok() && Has(v.refuse, "beta needs your own Gen 5-7 pack"));
    v = Judge(back.caps, back.rules, guest, false);
    CHECK(!v.Ok() && Has(v.refuse, "does not have: beta") && !Has(v.refuse, "needs your own"));
  }


  Capabilities c = host.caps;
  c.randomizer = "classic:5";
  v = Judge(back.caps, back.rules, c, true);
  CHECK(v.Ok() && v.NeedsRestart() && Has(v.restart, "randomizer"));

  {

    Capabilities rg = host.caps;
    rg.ruleSet = "gen4";
    rg.randomizer = "classic:5";
    RoomRules classic;
    classic.ruleSet = "classic";
    Capabilities room = host.caps;
    room.ruleSet = "classic";
    room.gen4Pack = "";
    Verdict before = Judge(room, classic, rg, true);
    CHECK(before.Ok() && before.NeedsRestart() && Has(before.restart, "randomizer"));
    Capabilities after = rg;
    after.ruleSet = classic.ruleSet != "classic" ? "gen4" : "classic";
    after.randomizer.clear();
    Verdict cured = Judge(room, classic, after, true);
    CHECK(cured.Ok() && !cured.NeedsRestart());

    after.mods = room.mods + ",zzz";
    CHECK(Judge(room, classic, after, true).NeedsRestart());
  }

  RoomRules withSplit = back.rules;
  withSplit.split = true;
  CHECK(Judge(back.caps, withSplit, host.caps, true).Ok() && !Judge(back.caps, withSplit, host.caps, true).NeedsRestart());
  CHECK(ParseRules("split=on", r, &err) && r.split);
  CHECK(Encode(host).size() <= 400);
  host.rules.split = true;
  CHECK(Decode(Encode(host), back) && back.rules.split);


  c = host.caps;
  c.disc = "GXXP01";
  CHECK(Has(Judge(back.caps, back.rules, c, true).refuse, "GXXP01"));
  c = host.caps;
  c.protocol = kBattleProtocol + 1;
  v = Judge(back.caps, back.rules, c, true);
  CHECK(v.refuse.size() == 1 && Has(v.refuse, "another version"));


  c = host.caps;
  c.tables = 0x9999;
  CHECK(Has(Judge(back.caps, back.rules, c, true).refuse, "game data"));
  c.tables = 0;
  CHECK(Judge(back.caps, back.rules, c, true).Ok());


  Fingerprint big = host;
  big.caps.mods.clear();
  for (int i = 0; i < 60; i++) big.caps.mods += (i ? "," : "") + std::string("some-long-mod-name-") + std::to_string(i);
  std::vector<uint8_t> blob2 = Encode(big);
  CHECK(blob2.size() <= 400);
  CHECK(Decode(blob2, back));
  Capabilities same = big.caps;
  CHECK(Judge(back.caps, back.rules, same, true).refuse.empty());
  same.mods += ",extra";
  CHECK(!Judge(back.caps, back.rules, same, true).refuse.empty());

  {
    RoomRules d;
    CHECK(ParseRules("rules=gen4;team=draft;timer=60;draft=size:3,pool:24,bans:1,gen:4,evo:full", d, &err));
    CHECK(d.team == "draft" && d.draft == "size:3,pool:24,bans:1,gen:4,evo:full");
    Fingerprint f;
    f.rules = d;
    Fingerprint g;
    CHECK(Decode(Encode(f), g) && g.rules.team == "draft" && g.rules.draft == d.draft && g.rules.split == d.split);
    CHECK(ParseRules("team=offer;draft=size:6,offer:3", d, &err) && d.team == "offer");
    CHECK(!ParseRules("team=draft;draft=size 3", d, &err));
    CHECK(RulesText(d).find("random offers") != std::string::npos);
  }
  {
    Fingerprint xd, xg;
    xg.caps.edition = "xg";
    ParseRules("rules=classic", xd.rules, &err);
    xg.rules = xd.rules;
    Fingerprint back;
    CHECK(Decode(Encode(xg), back) && back.caps.edition == "xg");
    CHECK(Decode(Encode(xd), back) && back.caps.edition == "xd");
    CHECK(Has(Judge(xd.caps, xd.rules, xg.caps, true).refuse, "cannot battle or trade"));
    CHECK(Has(Judge(xg.caps, xg.rules, xd.caps, false).refuse, "cannot battle or trade"));
    CHECK(Judge(xg.caps, xg.rules, xg.caps, true).Ok());
  }
  {
    RoomRules legacy;
    CHECK(ParseRules("rules=gen4", legacy, &err) && !NeedsNewProtocol(legacy));
    Fingerprint f;
    f.rules = legacy;
    std::vector<uint8_t> blob = Encode(f);
    const std::string text(blob.begin(), blob.end());
    CHECK(text.find("proto=1\n") != std::string::npos && text.find("r.rs=") == std::string::npos);

    RoomRules a;
    SetRuleChoice(a, "gen4", "3,4", "");
    CHECK(a.ruleSet == "gen4" && a.rs.empty() && a.gens.empty() && !NeedsNewProtocol(a));
    SetRuleChoice(a, "gen4", "3,4", "modern_types:on");
    CHECK(a.ruleSet == "gen4mt" && a.rs.empty());
    SetRuleChoice(a, "xd", "3", "modern_types:on");
    CHECK(a.ruleSet == "classic" && a.rs == "xd" && a.details == "modern_types:on" && NeedsNewProtocol(a));
    CHECK(RoomRuleSetId(a) == "xd" && RoomGens(a) == "3" && RoomDetails(a) == "modern_types:on");
    CHECK(RoomRuleSetId(legacy) == "gen4" && RoomGens(legacy) == "3,4" && RoomDetails(legacy).empty());
    RoomRules mt;
    ParseRules("rules=gen4mt", mt, &err);
    CHECK(RoomDetails(mt) == "modern_types:on");

    Fingerprint nf;
    nf.rules = a;
    nf.rules.format = "gen4_singles";
    nf.rules.formatHash = "ab12cd34";
    Fingerprint back2;
    CHECK(Decode(Encode(nf), back2) && back2.rules.rs == "xd" && back2.rules.gens == "3" && back2.rules.details == "modern_types:on" &&
          back2.rules.format == "gen4_singles" && back2.rules.formatHash == "ab12cd34");
    CHECK(Encode(nf).size() <= 400);
    CHECK(ParseRules("rules=classic;rs=xd;gens=3;details=modern_types:on;format=gen4_singles;fmthash=ab12cd34", r, &err) && r.format == "gen4_singles");
    CHECK(!ParseRules("rs=Gen 5", r, &err));

    Capabilities mine;
    mine.protocol = 3;
    Capabilities roomCaps;
    roomCaps.protocol = 1;
    CHECK(Judge(roomCaps, legacy, mine, true).refuse.empty() || !Has(Judge(roomCaps, legacy, mine, true).refuse, "another version"));
    roomCaps.protocol = 2;
    mine.knownFormats = "gen4_singles:ab12cd34";
    CHECK(!Has(Judge(roomCaps, nf.rules, mine, true).refuse, "rule set"));
    roomCaps.protocol = 1;
    CHECK(Has(Judge(roomCaps, nf.rules, mine, true).refuse, "another version"));
    roomCaps.protocol = 2;
    RoomRules later = nf.rules;
    later.rs = "gen9";
    CHECK(Has(Judge(roomCaps, later, mine, true).refuse, "rule set \"gen9\""));

    {
      RoomRules g6 = nf.rules;
      SetRuleChoice(g6, "gen6", "3,4", "");
      g6.format.clear();
      g6.formatHash.clear();
      CHECK(g6.rs == "gen6" && g6.ruleSet == "gen4" && NeedsNewProtocol(g6));
      CHECK(RoomNumbers(g6) == "6f" && RoomNumbers(nf.rules) == "3");
      CHECK(!Has(Judge(roomCaps, g6, mine, true).refuse, "rule set"));
      Capabilities oldGame = mine;
      oldGame.knownRuleSets = "xd,gen4";
      CHECK(Has(Judge(roomCaps, g6, oldGame, true).refuse, "rule set \"gen6\""));
      {
        Fingerprint wf;
        wf.caps = roomCaps;
        wf.rules = g6;
        const std::vector<uint8_t> wire = Encode(wf);
        const std::string text(wire.begin(), wire.end());
        CHECK(text.find("r.rs=gen6b" + std::string(1, 10)) != std::string::npos && text.find("r.rs=gen6" + std::string(1, 10)) == std::string::npos);
        Fingerprint wb;
        CHECK(Decode(wire, wb) && wb.rules.rs == "gen6" && !wb.rules.oldAbilities && !Has(Judge(roomCaps, wb.rules, mine, true).refuse, "older version"));
        CHECK(RulesKeyText(g6).find("rs=gen6b") != std::string::npos);
        RoomRules fromOld;
        std::string perr;
        CHECK(ParseRules("rules=gen4;rs=gen6;gens=3,4", fromOld, &perr) && fromOld.oldAbilities);
        CHECK(Has(Judge(roomCaps, fromOld, mine, true).refuse, "older version") && Has(Judge(roomCaps, fromOld, mine, false).refuse, "older version"));
        CHECK(!Judge(roomCaps, fromOld, mine, true).refuse.empty());

        Capabilities v015 = mine;
        RoomRules seenBy015 = g6;
        seenBy015.rs = "gen6b";
        CHECK(Has(Judge(roomCaps, seenBy015, v015, true).refuse, "rule set \"gen6b\"") && Has(Judge(roomCaps, seenBy015, v015, false).refuse, "rule set \"gen6b\""));

        for (const char* rs : {"classic", "gen4pokemon", "gen4", "gen4mt"}) {
          RoomRules c = nf.rules;
          c.ruleSet = rs;
          c.rs.clear(), c.gens.clear(), c.details.clear();
          Fingerprint cf;
          cf.caps = roomCaps;
          cf.rules = c;
          const std::vector<uint8_t> cw = Encode(cf);
          const std::string ct(cw.begin(), cw.end());
          Fingerprint cb;
          CHECK(ct.find("gen5b") == std::string::npos && ct.find("gen6b") == std::string::npos && ct.find("gen7b") == std::string::npos);
          CHECK(Decode(cw, cb) && !cb.rules.oldAbilities && !Has(Judge(roomCaps, cb.rules, mine, true).refuse, "rule set") && !Has(Judge(roomCaps, cb.rules, mine, true).refuse, "older version"));
        }
      }
      Capabilities has3 = mine, has6 = mine;
      has3.numbers = "3";
      has6.numbers = "6f";
      CHECK(Has(Judge(roomCaps, g6, has3, true).restart, "numbers of this room"));
      CHECK(!Has(Judge(roomCaps, g6, has6, true).restart, "numbers of this room"));
      CHECK(Has(Judge(roomCaps, g6, has6, false).restart, "numbers of this room") == false);
      has6.numbers = "6";
      CHECK(Has(Judge(roomCaps, g6, has6, true).restart, "numbers of this room"));
      Fingerprint f;
      f.caps = has6;
      f.caps.numbers = "7f";
      f.rules = g6;
      Fingerprint back;
      CHECK(Decode(Encode(f), back) && back.caps.numbers == "7f" && back.rules.rs == "gen6");
    }
    later = nf.rules;
    later.gens = "3,4,5";
    {
      Capabilities olderGame = mine;
      olderGame.knownMaxGen = 4;
      CHECK(Has(Judge(roomCaps, later, olderGame, true).refuse, "generation 5"));
    }
    later = nf.rules;
    later.formatHash = "ffffffff";
    CHECK(Has(Judge(roomCaps, later, mine, true).refuse, "another version"));
    later.format = "nonsense";
    CHECK(Has(Judge(roomCaps, later, mine, true).refuse, "not in this version"));
    CHECK(Has(Judge(roomCaps, later, mine, false).refuse, "does not have the format"));
  }
  {
    RoomRules x;
    CHECK(ParseRules("rules=classic;rs=xd;gens=3;format=gen4_singles;fmthash=ab12cd34;sleep_clause=on;preview=on;pick=3;preview_timer=90;bank=420", x, &err));
    CHECK(x.sleepClause && x.preview && x.pick == 3 && x.previewSeconds == 90 && x.bankSeconds == 420 && NeedsExtras(x) && NeedsNewProtocol(x));
    Fingerprint f;
    f.rules = x;
    const std::vector<uint8_t> blob = Encode(f);
    const std::string text(blob.begin(), blob.end());
    CHECK(text.find("proto=3\n") != std::string::npos && text.find("r.ex=sleep:1,pv:1,pick:3,pvt:90,bank:420") != std::string::npos);
    CHECK(blob.size() <= 400);
    Fingerprint back2;
    CHECK(Decode(blob, back2) && back2.rules.sleepClause && back2.rules.preview && back2.rules.pick == 3 && back2.rules.previewSeconds == 90 && back2.rules.bankSeconds == 420);
    CHECK(ExtrasKeyText(back2.rules).find("sleep_clause=on") != std::string::npos && ExtrasKeyText(back2.rules).find("bank=420") != std::string::npos);
    RoomRules again;
    CHECK(ParseRules("rules=classic" + ExtrasKeyText(x), again, &err) && again.sleepClause && again.pick == 3 && again.format == "gen4_singles");
    Capabilities mine;
    mine.protocol = 3;
    mine.knownFormats = "gen4_singles:ab12cd34";
    Capabilities roomCaps;
    roomCaps.protocol = 3;
    CHECK(Judge(roomCaps, x, mine, true).refuse.empty());
    mine.protocol = 1;
    Verdict old1 = Judge(roomCaps, x, mine, true);
    CHECK(!old1.Ok() && Has(old1.refuse, "format rules") && Has(old1.refuse, "Update the game"));
    mine.protocol = 2;
    CHECK(Has(Judge(roomCaps, x, mine, true).refuse, "format rules"));
    CHECK(Has(Judge(roomCaps, x, mine, false).refuse, "does not know this room's format rules"));
    RoomRules plainFormat = x;
    plainFormat.sleepClause = plainFormat.preview = false, plainFormat.pick = plainFormat.previewSeconds = plainFormat.bankSeconds = 0;
    CHECK(!NeedsExtras(plainFormat) && NeedsNewProtocol(plainFormat));
    Fingerprint pf;
    pf.rules = plainFormat;
    const std::vector<uint8_t> pb = Encode(pf);
    CHECK(std::string(pb.begin(), pb.end()).find("proto=2\n") != std::string::npos && std::string(pb.begin(), pb.end()).find("r.ex=") == std::string::npos);
    CHECK(!ParseRules("pick=3", again, &err));
    CHECK(!ParseRules("preview=on;pick=9", again, &err));
    CHECK(RulesText(x).find("Sleep clause") != std::string::npos && RulesText(x).find("team preview") != std::string::npos);
  }
  {
    CHECK(ActionNumbers("1 0 19 5 1 0 0 0 0 0") == 9);
    CHECK(ActionNumbers("1 0 19 5 1 0 0 0 0") == 8);
    CHECK(ActionNumbers("2 0 19 5 1 0 0 0 0 1 19 6 2 0 0 0 0") == 8);
    CHECK(ActionNumbers("2 0 19 5 1 0 0 0 0 0 1 19 6 2 0 0 0 0 1") == 9);
    CHECK(ActionNumbers("2 0 19 5 1 0 0 0 0 0 1 19 6 2 0 0 0 0") == 0);
    CHECK(ActionNumbers("") == 0 && ActionNumbers("x 1 2") == 0);
    CHECK(ActionNumbers("1 0 8 0 0 0 0 0 0 0") == 9);
  }


  {
    Fingerprint casual;
    Fingerprint formatRoom;
    formatRoom.rules.format = "gen4_singles";
    formatRoom.rules.formatHash = "ab12cd34";
    formatRoom.rules.rs = "gen4";
    formatRoom.rules.gens = "3,4";
    {
      namespace fs = std::filesystem;
      const fs::path root = fs::temp_directory_path() / "xd_pack_digest_test";
      std::error_code ec;
      fs::remove_all(root, ec);
      fs::create_directories(root / "data", ec);
      fs::create_directories(root / "battle", ec);
      const auto write = [&](const char* rel, const std::string& text) { std::ofstream(root / rel, std::ios::binary) << text; };
      CHECK(PackBattleDigest(root) == "unknown");
      write("data/02_species.json", "{\"add\":{\"pokemon\":{\"A\":{\"zokuseiDataId\":[1,1]}}}}");
      write("data/01_moves.json", "{}");
      write("battle/moves.json", "{\"moves\":{}}");
      write("tables.txt", "format 1\n");
      write("gen57.json", "{\"version\": 1, \"converter\": \"0.2.0\", \"dump\": \"x-1\", \"make\": 5}");
      const std::string first = PackBattleDigest(root);
      CHECK(first != "unknown" && first.size() == 16);
      write("gen57.json", "{\"version\": 1, \"converter\": \"0.2.2\", \"dump\": \"y-2\", \"make\": 7, \"recipe\": 2}");
      write("gen4.json", "{\"recipe\": 2}");
      CHECK(PackBattleDigest(root) == first);
      write("data/02_species.json", "{\"add\":{\"pokemon\":{\"A\":{\"zokuseiDataId\":[1,2]}}}}");
      CHECK(PackBattleDigest(root) != first);
      write("data/02_species.json", "{\"add\":{\"pokemon\":{\"A\":{\"zokuseiDataId\":[1,1]}}}}");
      CHECK(PackBattleDigest(root) == first);
      write("battle/moves.json", "{\"moves\":{\"B\":{}}}");
      CHECK(PackBattleDigest(root) != first);
      fs::remove_all(root, ec);
    }
    {

      namespace fs = std::filesystem;
      const fs::path a = fs::temp_directory_path() / "xd_pack_digest_a", b = fs::temp_directory_path() / "xd_pack_digest_b";
      std::error_code ec;
      for (const fs::path& root : {a, b}) {
        fs::remove_all(root, ec);
        fs::create_directories(root / "data", ec);
      }
      const auto write = [&](const fs::path& root, const char* rel, const std::string& text) { std::ofstream(root / rel, std::ios::binary) << text; };
      const char* kMoves = "{\"add\":{\"moves\":{\"Roost\":{\"copy\":\"RECOVER\",\"pp\":10,\"rangeId\":%d,\"animation\":\"%s\",\"text\":{\"name\":\"ROOST\"}},"
                           "\"Feint\":{\"copy\":\"QUICK ATTACK\",\"pp\":10,\"oumugaesi\":%d}}}}";
      const auto moves = [&](int range, const char* anim, int mirror) {
        char t[600];
        std::snprintf(t, sizeof t, kMoves, range, anim, mirror);
        return std::string(t);
      };
      const auto species = [&](const char* extra) {
        return std::string("{\"add\":{\"pokemon\":{\"Turtwig\":{\"zokuseiDataId\":[12,12],\"waza.level\":[1,5]") + extra + "}}}}";
      };

      write(a, "data/01_moves.json", moves(5, "Recover", 0));
      write(a, "data/02_species.json", species(",\"cgData.spriteId\":[838,839],\"voice\":1,\"nakigoeId\":4"));
      write(a, "machines.txt", "format 1\nmachine 58 51 Roost\n");
      write(a, "tables.txt", "format 1\nrow snd_file 516\n");
      write(b, "data/01_moves.json", moves(0, "Mist", 1));
      write(b, "data/02_species.json", species(",\"face\":\"textures/faces/387.png\",\"icon\":\"x.png\",\"voice\":7"));
      write(b, "machines.txt", "format 1\nmachine 58 51 Roost\n");
      write(b, "tables.txt", "format 1\nrow snd_file 999\n");

      CHECK(PackBattleDigest(a) == PackBattleDigest(b));
      write(b, "data/02_species.json", species(",\"face\":\"textures/faces/387.png\",\"voice\":7,\"tokuseiDataId\":[5,6]"));
      CHECK(PackBattleDigest(a) != PackBattleDigest(b));
      write(b, "data/02_species.json", species(",\"voice\":7"));
      CHECK(PackBattleDigest(a) == PackBattleDigest(b));
      write(b, "machines.txt", "format 1\nmachine 58 52 Roost\n");
      CHECK(PackBattleDigest(a) != PackBattleDigest(b));
      write(b, "machines.txt", "format 1\nmachine 58 51 Roost\n");
      write(b, "data/01_moves.json", moves(0, "Mist", 1) + " ");
      CHECK(PackBattleDigest(a) == PackBattleDigest(b));
      fs::remove_all(a, ec);
      fs::remove_all(b, ec);
    }
    {
    CHECK(kBattleProtocol == 14);
    Fingerprint cur;
    cur.caps.protocol = kBattleProtocol;
    const std::vector<uint8_t> blob = Encode(cur);
    CHECK(std::string(blob.begin(), blob.end()).find("cap=14\n") != std::string::npos);
    Fingerprint back4;
    CHECK(Decode(blob, back4) && back4.caps.protocol == 14);
    Capabilities now, old3;
    now.protocol = 14;
    old3.protocol = 3;
    RoomRules classic;
    for (const char* rs : {"classic", "gen4pokemon", "gen4", "gen4mt"}) {
      classic.ruleSet = rs;
      const Verdict joinOld = Judge(old3, classic, now, true), hostOld = Judge(now, classic, old3, false), joinNew = Judge(now, classic, old3, true), hostNew = Judge(old3, classic, now, false);
      CHECK(Has(joinOld.refuse, "same game version") && Has(hostOld.refuse, "same game version") && Has(joinNew.refuse, "same game version") && Has(hostNew.refuse, "same game version"));
      CHECK(joinOld.refuse.size() == 1 && hostOld.refuse.size() == 1);
    }
    classic.ruleSet = "classic";
    Capabilities now2 = now;
    CHECK(Judge(now, classic, now2, true).refuse.empty() && Judge(now, classic, now2, false).refuse.empty());
    Capabilities rev4 = now;
    rev4.protocol = 4;
    CHECK(Has(Judge(rev4, classic, now, true).refuse, "same game version") && Has(Judge(now, classic, rev4, false).refuse, "same game version"));
    Capabilities rev5 = now;
    rev5.protocol = 5;
    CHECK(Has(Judge(rev5, classic, now, true).refuse, "same game version") && Has(Judge(now, classic, rev5, false).refuse, "same game version"));
    Capabilities rev6 = now;
    rev6.protocol = 6;
    rev6.version = "0.8.6";
    CHECK(Has(Judge(rev6, classic, now, true).refuse, "same game version") && Has(Judge(now, classic, rev6, false).refuse, "same game version"));
    Capabilities rev7 = now;
    rev7.protocol = 7;
    rev7.version = "0.8.7";
    CHECK(Has(Judge(rev7, classic, now, true).refuse, "same game version") && Has(Judge(now, classic, rev7, false).refuse, "same game version"));
    Capabilities rev8 = now;
    rev8.protocol = 8;
    rev8.version = "0.8.9";
    CHECK(Has(Judge(rev8, classic, now, true).refuse, "same game version") && Has(Judge(now, classic, rev8, false).refuse, "same game version"));
    Capabilities rev9 = now;
    rev9.protocol = 9;
    rev9.version = "0.8.10";
    CHECK(Has(Judge(rev9, classic, now, true).refuse, "same game version") && Has(Judge(now, classic, rev9, false).refuse, "same game version"));
    Capabilities rev10 = now;
    rev10.protocol = 10;
    rev10.version = "0.8.13";
    CHECK(Has(Judge(rev10, classic, now, true).refuse, "same game version") && Has(Judge(now, classic, rev10, false).refuse, "same game version"));
    Capabilities rev13 = now;
    rev13.protocol = 13;
    rev13.version = "0.9.11";
    CHECK(Has(Judge(rev13, classic, now, true).refuse, "same game version") && Has(Judge(now, classic, rev13, false).refuse, "same game version"));
    Capabilities rev11 = now;
    rev11.protocol = 11;
    rev11.version = "0.9.6";
    for (bool joining : {false, true}) {
      CHECK(Has(Judge(rev11, classic, now, joining).refuse, "same game version"));
      CHECK(Has(Judge(now, classic, rev11, joining).refuse, "same game version"));
    }
    {
      Capabilities me = now, they = now;
      me.version = "0.8.0";
      they.protocol = 5;
      CHECK(Has(Judge(they, classic, me, true).refuse, "This room's game is another version (0.7.7). You have 0.8.0. Both players need the same game version."));
      CHECK(Has(Judge(me, classic, they, false).refuse, "Your friend's game is another version (0.7.7). You have 0.8.0. Both players need the same game version."));
      they.protocol = 4;
      CHECK(Has(Judge(they, classic, me, true).refuse, "(0.7.5 or 0.7.6). You have 0.8.0"));
      Fingerprint f;
      f.caps = me;
      Fingerprint g;
      CHECK(Decode(Encode(f), g) && g.caps.version == "0.8.0");
      f.caps.version.clear();
      const std::vector<uint8_t> noVer = Encode(f);
      CHECK(std::string(noVer.begin(), noVer.end()).find("ver=") == std::string::npos && Decode(noVer, g) && g.caps.version.empty());
    }
    Capabilities old1 = old3, old2 = old3;
    old1.protocol = 1, old2.protocol = 2;
    CHECK(Has(Judge(old1, classic, now, true).refuse, "same game version") && Has(Judge(old2, classic, now, true).refuse, "same game version"));
  }
  Capabilities cheater = casual.caps;
    cheater.cheats = true;
    const std::vector<uint8_t> plainBytes = Encode(casual);
    const std::string plainBlob(plainBytes.begin(), plainBytes.end());
    CHECK(plainBlob.find("cheats") == std::string::npos);
    Fingerprint withCheats = casual;
    withCheats.caps.cheats = true;
    const std::vector<uint8_t> blob = Encode(withCheats);
    Fingerprint back;
    CHECK(Decode(blob, back) && back.caps.cheats);
    Fingerprint backPlain;
    CHECK(Decode(Encode(casual), backPlain) && !backPlain.caps.cheats);
    const Verdict casualVerdict = Judge(casual.caps, casual.rules, cheater, true);
    CHECK(casualVerdict.Ok() && Has(casualVerdict.notes, "marked"));
    const Verdict competitive = Judge(formatRoom.caps, formatRoom.rules, cheater, true);
    CHECK(!competitive.Ok() && Has(competitive.refuse, "used cheats"));
    CHECK(Has(Judge(formatRoom.caps, formatRoom.rules, cheater, false).refuse, "used cheats"));
    CHECK(Judge(formatRoom.caps, formatRoom.rules, formatRoom.caps, true).notes.empty());
  }
  {

    Capabilities fresh;
    fresh.gen4Pack = "aaaa1111bbbb2222";
    RoomRules g7;
    SetRuleChoice(g7, "gen7", "3,4", "");
    const RoomRestart plan = RestartPlan(g7);
    CHECK(plan.gen4 && plan.gen4Rules && plan.ruleSet == "gen7");
    const Verdict own = Judge(fresh, g7, fresh, true);
    CHECK(own.Ok() && own.NeedsRestart() && Has(own.restart, "Gen 7"));
    const Capabilities after = AfterRoomRestart(fresh, g7);
    CHECK(after.ruleSet == "gen4" && after.numbers == "7f" && after.gen4Pack == fresh.gen4Pack);
    CHECK(NotCuredByRestart(after, g7, after).empty());
    for (const char* rs : {"gen5", "gen6"}) {
      RoomRules g;
      SetRuleChoice(g, rs, "3,4", "");
      const Capabilities a = AfterRoomRestart(fresh, g);
      CHECK(a.numbers == RoomNumbers(g) && NotCuredByRestart(a, g, a).empty());
    }

    const Capabilities hostCaps = after;
    CHECK(Judge(hostCaps, g7, fresh, true).Ok() && Judge(hostCaps, g7, fresh, true).NeedsRestart());
    CHECK(NotCuredByRestart(hostCaps, g7, AfterRoomRestart(fresh, g7)).empty());

    Capabilities with57 = fresh;
    with57.gen4Pack = "aaaa1111bbbb2222+g57cccc3333dddd4444+xg2";
    CHECK(AfterRoomRestart(with57, g7).gen4Pack == "aaaa1111bbbb2222+xg2");

    Capabilities rando = fresh;
    rando.randomizer = "classic:5";
    CHECK(NotCuredByRestart(hostCaps, g7, AfterRoomRestart(rando, g7)).empty());
    Capabilities modded = fresh;
    modded.mods = "my.extra";
    const std::vector<std::string> left = NotCuredByRestart(hostCaps, g7, AfterRoomRestart(modded, g7));
    CHECK(left.size() == 1 && Has(left, "my.extra") && Has(left, "MODS page") && !Has(left, "my.extra.."));

    Capabilities roomWithMod = hostCaps;
    roomWithMod.mods = "my.needed";
    CHECK(Has(NotCuredByRestart(roomWithMod, g7, AfterRoomRestart(fresh, g7)), "my.needed"));

    Capabilities noPack;
    const std::vector<std::string> np = NotCuredByRestart(hostCaps, g7, AfterRoomRestart(noPack, g7));
    CHECK(!np.empty() && Has(np, "Gen 4 pack"));
    CHECK(AfterRoomRestart(noPack, g7).numbers == "3");

    Capabilities xg = fresh;
    xg.edition = "xg";
    CHECK(AfterRoomRestart(xg, g7).numbers == "3");

    RoomRules classic;
    CHECK(AfterRoomRestart(rando, classic).ruleSet == "classic" && AfterRoomRestart(rando, classic).numbers == "3");
  }
  {
    RoomRules g;
    g.ruleSet = "gen4pokemon";
    CHECK(!RoomGen57Pokemon(g));
    SetRoomGen57(g, true);
    CHECK(RoomGen57Pokemon(g) && g.gens == "3,4,5,6,7" && g.rs == "xd" && g.ruleSet == "gen4pokemon" && RoomOldRuleSet(g) == "gen4pokemon" && NeedsNewProtocol(g));
    SetRoomGen57(g, false);
    CHECK(!RoomGen57Pokemon(g) && g.ruleSet == "gen4pokemon" && g.rs.empty() && g.gens.empty() && !NeedsNewProtocol(g));
    RoomRules mt;
    mt.ruleSet = "gen4mt";
    SetRoomGen57(mt, true);
    CHECK(RoomGen57Pokemon(mt) && RoomOldRuleSet(mt) == "gen4mt" && RoomGen4Rules(mt.ruleSet) && RoomDetails(mt) == "modern_types:on");
    SetRoomGen57(mt, false);
    CHECK(mt.ruleSet == "gen4mt" && mt.rs.empty());
    RoomRules g6;
    SetRuleChoice(g6, "gen6", "3,4", "");
    SetRoomGen57(g6, true);
    CHECK(RoomGen57Pokemon(g6) && g6.rs == "gen6" && RoomNumbers(g6) == "6f" && RoomGen4Rules(g6.ruleSet));
    CHECK(RestartPlan(g6).gen57 && RestartPlan(g6).ruleSet == "gen6");
    RoomRules cl;
    SetRoomGen57(cl, true);
    CHECK(!RoomGen57Pokemon(cl) && cl.ruleSet == "classic");
    g.team = "free14";
    SetRoomGen57(g, true);
    CHECK(RulesText(g).find("free pick, Gen 1-7") != std::string::npos);
    RoomRules again;
    CHECK(ParseRules(RulesKeyText(g), again, &err) && RoomGen57Pokemon(again) && again.team == "free14");


    Fingerprint host;
    host.caps.gen4Pack = "aaaa1111bbbb2222+g57cccc3333dddd4444";
    host.caps.ruleSet = "gen4";
    host.rules = g;
    const std::vector<uint8_t> blob = Encode(host);
    const std::string text(blob.begin(), blob.end());
    CHECK(text.find("maxgen=7\n") != std::string::npos && text.find("r.gens=3,4,5,6,7\n") != std::string::npos && text.find("g57here") == std::string::npos && blob.size() <= 400);
    Fingerprint back;
    CHECK(Decode(blob, back) && back.caps.knownMaxGen == 7 && RoomGen57Pokemon(back.rules) && back.caps.gen4Pack == host.caps.gen4Pack);
    std::string oldText = text;
    oldText.erase(oldText.find("maxgen=7\n"), 9);
    Fingerprint oldBack;
    CHECK(Decode(std::vector<uint8_t>(oldText.begin(), oldText.end()), oldBack) && oldBack.caps.knownMaxGen == 4);
    Fingerprint here = host;
    here.caps.gen4Pack = "aaaa1111bbbb2222";
    here.caps.gen57Here = "cccc3333dddd4444";
    Fingerprint hereBack;
    CHECK(Decode(Encode(here), hereBack) && hereBack.caps.gen57Here == "cccc3333dddd4444");
    CHECK(PackPart57("a+g57b+xg3") == "b" && PackWithout57("a+g57b+xg3") == "a+xg3" && PackPart57("a+xg3").empty() && PackWithout57("a") == "a");


    const Capabilities room = host.caps;
    Capabilities same = room;
    CHECK(Judge(room, g, same, true).Ok() && !Judge(room, g, same, true).NeedsRestart() && Judge(room, g, same, false).Ok());
    Capabilities notLoaded = room;
    notLoaded.gen4Pack = "aaaa1111bbbb2222";
    notLoaded.gen57Here = "cccc3333dddd4444";
    Verdict v = Judge(room, g, notLoaded, true);
    CHECK(v.Ok() && Has(v.restart, "restarts with the Gen 5-7 Pokemon"));
    CHECK(Has(Judge(room, g, notLoaded, false).restart, "Your friend's game restarts with the Gen 5-7 Pokemon"));
    Capabilities none = room;
    none.gen4Pack = "aaaa1111bbbb2222";
    v = Judge(room, g, none, true);
    CHECK(!v.Ok() && Has(v.refuse, "You need the Gen 5-7 pack") && !Has(v.refuse, "different version"));
    CHECK(Has(Judge(room, g, none, false).refuse, "Your friend does not have the Gen 5-7 pack"));
    Capabilities other = room;
    other.gen4Pack = "aaaa1111bbbb2222+g57eeee5555ffff6666";
    CHECK(Has(Judge(room, g, other, true).refuse, "Gen 5-7 pack is a different version"));
    other.gen4Pack = "aaaa1111bbbb2222";
    other.gen57Here = "eeee5555ffff6666";
    CHECK(Has(Judge(room, g, other, true).refuse, "Gen 5-7 pack is a different version"));
    Capabilities other4 = room;
    other4.gen4Pack = "9999111bbbb2222+g57cccc3333dddd4444";
    CHECK(Has(Judge(room, g, other4, true).refuse, "Gen 4 pack is a different version"));
    Capabilities noGen4;
    CHECK(Has(Judge(room, g, noGen4, true).refuse, "Gen 4 pack from your Pokemon Battle Revolution"));
    Capabilities old = same;
    old.knownMaxGen = 4;
    CHECK(Has(Judge(room, g, old, true).refuse, "up to generation 7") && Has(Judge(room, g, old, true).refuse, "Update the game"));
    CHECK(Has(Judge(room, g, oldBack.caps, false).refuse, "does not have the Pokemon of generation 7"));
    CHECK(Judge(room, g, back.caps, false).Ok());

    Capabilities xgRoom = room, xgMine = room;
    xgRoom.edition = xgMine.edition = "xg";
    xgRoom.gen4Pack = xgMine.gen4Pack = "aaaa1111bbbb2222+g57cccc3333dddd4444+xg3";
    CHECK(Judge(xgRoom, g, xgMine, true).Ok());
    xgMine.gen4Pack = "aaaa1111bbbb2222+xg3";
    xgMine.gen57Here = "cccc3333dddd4444";
    CHECK(Judge(xgRoom, g, xgMine, true).Ok() && Has(Judge(xgRoom, g, xgMine, true).restart, "Gen 5-7 Pokemon"));
    xgMine.gen4Pack = "aaaa1111bbbb2222+xg2";
    CHECK(Has(Judge(xgRoom, g, xgMine, true).refuse, "Gen 4 pack is a different version"));

    RoomRules g4;
    g4.ruleSet = "gen4pokemon";
    CHECK(Judge(room, g4, same, true).Ok());
    CHECK(Has(Judge(room, g4, notLoaded, true).refuse, "Gen 5-7 pack is a different version"));
    CHECK(!Has(Judge(room, g4, same, true).restart, "Gen 5-7"));


    const RoomRestart plan = RestartPlan(g);
    CHECK(plan.gen4 && !plan.gen4Rules && plan.gen57);
    CHECK(!RestartPlan(g4).gen57);
    const Capabilities after = AfterRoomRestart(notLoaded, g);
    CHECK(after.gen4Pack == room.gen4Pack && after.gen57Here.empty() && after.ruleSet == "gen4");
    CHECK(NotCuredByRestart(room, g, after).empty());
    CHECK(AfterRoomRestart(notLoaded, g4).gen4Pack == "aaaa1111bbbb2222" && AfterRoomRestart(notLoaded, g4).gen57Here == "cccc3333dddd4444");
    CHECK(AfterRoomRestart(same, g4).gen4Pack == "aaaa1111bbbb2222" && AfterRoomRestart(same, g4).gen57Here == "cccc3333dddd4444");
    Capabilities xgNot = xgMine;
    xgNot.gen4Pack = "aaaa1111bbbb2222+xg3";
    CHECK(AfterRoomRestart(xgNot, g).gen4Pack == "aaaa1111bbbb2222+g57cccc3333dddd4444+xg3");
    const std::vector<std::string> left = NotCuredByRestart(room, g, AfterRoomRestart(none, g));
    CHECK(!left.empty() && Has(left, "Gen 5-7 pack"));
    Capabilities fresh;
    fresh.gen4Pack = "aaaa1111bbbb2222";
    fresh.gen57Here = "cccc3333dddd4444";
    v = Judge(room, g, fresh, true);
    CHECK(v.Ok() && Has(v.restart, "Gen 4 Pokemon") && Has(v.restart, "Gen 5-7 Pokemon") && NotCuredByRestart(room, g, AfterRoomRestart(fresh, g)).empty());
  }

  {
    namespace er = engine::rulesets;
    RoomRules c;
    er::Format f = CustomFormatOf(c);
    CHECK(f.id == kCustomFormat && CustomIsBlank(f));
    f.clauses = {er::kClauseSpecies, er::kClauseFreeze, er::kClauseSonicBoom, er::kClauseSleep};
    f.bannedSpecies = {150, 151};
    f.bannedMoves = {12};
    SetCustom(c, f);
    CHECK(c.format == kCustomFormat && !c.customFormat.empty() && c.formatHash == er::Digest(CustomFormatOf(c)) && c.formatHash.size() == 8);
    CHECK(c.sleepClause && c.reg == "freeze,sonic" && NeedsExtras(c) && NeedsNewProtocol(c));
    CHECK(CustomFormatOf(c).bannedSpecies.count(150) && CustomFormatOf(c).clauses.count(er::kClauseSpecies));

    RoomRules back;
    std::string e2;
    CHECK(ParseRules(RulesKeyText(c), back, &e2) && back.customFormat == c.customFormat && back.reg == c.reg && back.format == kCustomFormat && back.formatHash == c.formatHash);
    CHECK(EscapeFormatText(c.customFormat).find(';') == std::string::npos && UnescapeFormatText(EscapeFormatText(c.customFormat)) == c.customFormat);

    Fingerprint fp;
    fp.rules = c;
    Fingerprint got;
    CHECK(Decode(Encode(fp), got) && got.rules.format == kCustomFormat && got.rules.formatHash == c.formatHash && got.rules.reg == "freeze,sonic" && got.rules.sleepClause &&
          got.rules.customFormat.empty() && got.caps.features == kThisVersionFeatures);
    CHECK(Encode(fp).size() <= 400);

    SetCustom(c, CustomFormatOf(RoomRules()));
    CHECK(c.format.empty() && c.customFormat.empty() && c.reg.empty() && !c.sleepClause && !NeedsExtras(c));

    SetCustom(c, f);
    Capabilities host, newGuest, oldGuest;
    oldGuest.features.clear();
    oldGuest.version = "0.8.16";
    CHECK(RoomNeedsFeatures(c) == std::vector<std::string>{"custom"});
    Verdict v = Judge(host, c, oldGuest, false);
    CHECK(!v.Ok() && Has(v.refuse, "own rules") && Has(v.refuse, "0.8.16"));
    CHECK(Judge(host, c, newGuest, false).Ok() && Judge(host, c, newGuest, true).Ok());
    CHECK(Judge(host, RoomRules(), oldGuest, false).Ok());
    RoomRules plain;
    plain.format = "level50_singles";
    plain.formatHash = "12345678";
    host.formatsDigest = oldGuest.formatsDigest = "same";
    CHECK(Judge(host, plain, oldGuest, false).Ok());
    {
      Fingerprint o;
      o.caps.features.clear();
      Fingerprint r2;
      const std::vector<uint8_t> blob = Encode(o);
      CHECK(Decode(blob, r2) && r2.caps.features.empty() && std::string(blob.begin(), blob.end()).find("feat=") == std::string::npos);
    }

    RoomRules a;
    CHECK(ArenaFloor(a, 0x12345678) == 0x24 && RoomNeedsFeatures(a).empty() && ResolveArena(a, 7).empty());
    a.arena = "3";
    CHECK(ArenaFloor(a, 0) == 0x3C && RoomNeedsFeatures(a) == std::vector<std::string>{"arena"} && NeedsNewProtocol(a));
    CHECK(!Judge(host, a, oldGuest, false).Ok() && Judge(host, a, newGuest, false).Ok());
    a.arena = "random";
    const uint32_t seeds[] = {0x00000000u, 0x00010000u, 0x00050000u, 0xFFFF1234u};
    for (uint32_t s : seeds) { const std::string pick = ResolveArena(a, s); CHECK(pick.size() == 1 && ArenaFloor(a, s) == kArenaFloors[pick[0] - '0']); }
    CHECK(ResolveArena(a, 0x00010000u) == "1" && ResolveArena(a, 0x00050000u) == "5");
    {
      Fingerprint af;
      af.rules = a;
      Fingerprint ag;
      CHECK(Decode(Encode(af), ag) && ag.rules.arena == "random");
      RoomRules ar;
      CHECK(ParseRules(RulesKeyText(a), ar, &e2) && ar.arena == "random");
    }
    a.arena = "6";
    CHECK(!RulesValid(a, &e2));
    RoomRules bad;
    CHECK(!ParseRules("reg=freeze,nope", bad, &e2) && !ParseRules("fmt_text=id~x", bad, &e2));
    CHECK(ParseRules("format=custom;fmthash=00000000;reg=dbond,selfko,swap", bad, &e2) && bad.reg == "dbond,selfko,swap");
  }
  {
    namespace er = engine::rulesets;
    Fingerprint big;
    big.caps.version = "0.9.0";
    big.caps.gen4Pack = "0123456789abcdef+g570123456789abcdef";
    big.caps.numbers = "7f";
    big.caps.mods = "abc.some_mod,abc.other_mod";
    big.caps.tables = 0x0123456789abcdefull;
    big.caps.formatsDigest = "0123456789abcdef";

    big.caps.mods = "abc.some_mod";
    big.rules.ruleSet = "gen4mt";
    SetRuleChoice(big.rules, "gen7", "3,4,5,6,7", "modern_types:on");
    big.rules.team = "free14";

    big.rules.level = "all:100";
    big.rules.shadowAllowed = true, big.rules.editedShadows = true, big.rules.shadowObey = "purified", big.rules.split = true, big.rules.style = "double";
    er::Format f;
    f.clauses = {er::kClauseSpecies, er::kClauseSleep, er::kClauseFreeze, er::kClauseSelfKo, er::kClauseDestinyBond, er::kClauseSonicBoom, er::kClauseSkillSwap};
    f.teamPreview = true, f.pick = 4, f.timerPreview = 90, f.timerPerBattle = 1200;
    SetCustom(big.rules, f);
    big.rules.arena = "random", big.rules.watch = "seconds";
    const std::vector<uint8_t> blob = Encode(big);
    std::printf("  biggest room blob: %d bytes\n", static_cast<int>(blob.size()));
    Fingerprint back;
    CHECK(!EncodeFits(big));
    big.rules.details.clear(), big.caps.mods.clear(), big.rules.editedShadows = false;
    SetRuleChoice(big.rules, "gen7", "3,4,5,6,7", "");
    CHECK(EncodeFits(big));
    const std::vector<uint8_t> blob2 = Encode(big);
    CHECK(blob2.size() <= 400 && Decode(blob2, back) && back.rules.arena == "random" &&
          back.rules.formatHash == big.rules.formatHash && back.rules.rs == "gen7" && back.caps.features == kThisVersionFeatures);

    Fingerprint real = big;
    real.caps.gen4PackLegacy = "fedcba9876543210+g57fedcba9876543210";
    const bool realFits = EncodeFits(real);
    const std::vector<uint8_t> blob3 = Encode(real);
    std::printf("  the same room with both pack digests: %d bytes, fits %d\n", static_cast<int>(blob3.size()), realFits ? 1 : 0);
    Fingerprint back3;

    CHECK(realFits && blob3.size() <= 400 && Decode(blob3, back3) && back3.caps.packFormat == 2 && back3.caps.gen4Pack == real.caps.gen4Pack &&
          back3.caps.gen4PackLegacy.empty() && back3.rules.formatHash == real.rules.formatHash && back3.rules.arena == "random");

    Fingerprint plain;
    plain.caps.version = "0.9.0";
    plain.caps.gen4Pack = real.caps.gen4Pack, plain.caps.gen4PackLegacy = real.caps.gen4PackLegacy;
    plain.rules.ruleSet = "gen4";
    Fingerprint back4;
    const std::vector<uint8_t> blob4 = Encode(plain);
    CHECK(RoomNeedsFeatures(plain.rules).empty() && Decode(blob4, back4) && back4.caps.gen4Pack == plain.caps.gen4Pack && back4.caps.gen4PackLegacy == plain.caps.gen4PackLegacy);
  }
  std::printf("online_room_test: %d checks, %d failed\n", sChecks, sFailed);
  return sFailed ? 1 : 0;
}
