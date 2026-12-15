#include <playthrough.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;
namespace ep = engine::playthrough;
namespace em = engine::mods;

namespace {

bool sOk = true;

void check(bool cond, const std::string& what) {
  std::printf("%s %s\n", cond ? "ok  " : "FAIL", what.c_str());
  sOk &= cond;
}

em::ModFolder Found(const std::string& id, const std::string& version) {
  em::ModFolder f;
  f.manifest.id = id;
  f.manifest.name = "Mod " + id;
  f.manifest.version = version;
  return f;
}

}

int main(int argc, char** argv) {
  const fs::path root = argc >= 2 ? fs::path(argv[1]) : fs::temp_directory_path() / "xd_playthrough_test";
  std::error_code ec;
  fs::remove_all(root, ec);
  fs::create_directories(root);

  ep::Setup vanilla;
  check(ep::Label(vanilla) == "Faithful \xC2\xB7 Vanilla", "label: Faithful · Vanilla");
  ep::Setup modded;
  modded.engine = ep::Engine::Enhanced;
  modded.mods = {{"harder", "Harder trainers", "1.2", em::Applies::NewPlaythrough},
                 {"music", "New music", "2.0", em::Applies::AnyTime}};
  check(ep::Label(modded) == "Enhanced \xC2\xB7 Mods: harder 1.2", "label: only world mods are named");
  ep::Setup looks = vanilla;
  looks.mods = {{"music", "New music", "2.0", em::Applies::AnyTime}};
  check(ep::Label(looks) == "Faithful \xC2\xB7 Vanilla", "label: a looks-and-sound mod keeps a playthrough Vanilla");
  ep::Setup changed = modded;
  changed.setupChanged = {"2026-11-09 20:00: harder 1.2 missing"};
  check(ep::Label(changed).find("setup changed") != std::string::npos, "label: says \"setup changed\"");

  modded.started = "2026-11-08 14:03";
  modded.portVersion = "0.3.0";
  modded.chosenBy = "screen";
  modded.trainer = "Mich\xC3\xA9l \"Q\"";
  modded.trainerId = 12345;
  modded.secretId = 54321;
  modded.setupChanged = {"a \\ b"};
  const fs::path file = ep::FileFor(root / "playthroughs" / "Card A", "pt_0000abcd/x y");
  check(file.filename() == "pt_0000abcd_x_y.json", "file name: only safe letters");
  check(ep::WriteFile(file, modded), "write the file (folders made)");
  ep::Setup back;
  std::string error;
  check(ep::ReadFile(file, back, error), "read it back");
  check(back.engine == ep::Engine::Enhanced && back.mods.size() == 2 && back.mods[0].id == "harder" &&
            back.mods[0].version == "1.2" && back.mods[1].applies == em::Applies::AnyTime &&
            back.started == modded.started && back.portVersion == "0.3.0" && back.chosenBy == "screen" && back.trainer == modded.trainer &&
            back.trainerId == 12345 && back.secretId == 54321 && back.setupChanged == modded.setupChanged,
        "round trip: every field (quotes, accents and backslashes too)");
  check(ep::ToJson(back) == ep::ToJson(modded), "round trip: the same text again");
  {
    check(ep::ToJson(modded).find("\"choices\"") == std::string::npos, "mod choices: none, nothing written (as before 0.9.0)");
    ep::Setup ch = modded;
    ch.mods[0].choices = {{"hero", "wes"}, {"size", "full"}};
    ep::Setup again;
    std::string err;
    check(ep::FromJson(ep::ToJson(ch), again, err) && again.mods[0].choices == ch.mods[0].choices && again.mods[1].choices.empty(),
          "mod choices: written and read back, in order");
    check(ep::TablesStamp(ch) != ep::TablesStamp(modded) || ch.mods[0].applies != em::Applies::NewPlaythrough, "mod choices: part of the tables stamp");
  }
  {
    check(ep::ToJson(modded).find("room_recipes") == std::string::npos, "room recipes: none given, nothing written");
    ep::Setup rooms = modded;
    rooms.roomRecipes = {{"reading_room", "0123456789abcdef0123456789abcdef01234567"}, {"M3_out", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"}};
    ep::Setup again;
    std::string err;
    check(ep::FromJson(ep::ToJson(rooms), again, err) && again.roomRecipes == rooms.roomRecipes, "room recipes: written and read back, in order");
    check(ep::ToJson(again) == ep::ToJson(rooms), "room recipes: the same text again");
    ep::Setup old;
    check(ep::FromJson(ep::ToJson(modded), old, err) && old.roomRecipes.empty(), "room recipes: a file from before them reads with none");
    const std::vector<std::pair<std::string, std::string>> saved = {{"reading_room", "aaaa"}, {"M3_out", "bbbb"}};
    check(ep::RoomRecipeChanges(saved, saved).empty(), "room guard: the same recipes and part files, no question");
    check(ep::RoomRecipeChanges(saved, {{"M3_out", "bbbb"}, {"reading_room", "aaaa"}, {"other_room", "cccc"}}).empty(), "room guard: another order and a new room of the mods, no question");
    const auto changed = ep::RoomRecipeChanges(saved, {{"reading_room", "aaab"}, {"M3_out", "bbbb"}});
    check(changed.size() == 1 && changed[0].room == "reading_room" && !changed[0].gone, "room guard: a changed recipe (or a changed model file: it is in the number) is named");
    const auto gone = ep::RoomRecipeChanges(saved, {{"M3_out", "bbbb"}});
    check(gone.size() == 1 && gone[0].room == "reading_room" && gone[0].gone, "room guard: a room the mods do not give any more is named as gone");
    check(ep::RoomRecipeChanges({}, {{"reading_room", "aaaa"}}).empty(), "room guard: a save made without rooms asks nothing, whatever the mods give now");
    check(ep::RoomRecipeChanges(saved, {}).size() == 2, "room guard: all mods off, both rooms named");
  }
  {
    ep::Setup bound = modded;
    bound.addedRows = {{"zorb", "pokemon_data", "Zorblat \"Z\"", 415}, {"zorb", "waza_data", "Zap Test", 375}};
    ep::Setup again;
    std::string err;
    check(ep::FromJson(ep::ToJson(bound), again, err) && again.addedRows == bound.addedRows, "added rows: written and read back (quotes too)");
    check(ep::BoundProblems(bound, bound.addedRows).empty() && ep::BoundProblems(modded, {}).empty(), "added rows: the same rows, or none needed: no problem");
    const auto missing = ep::BoundProblems(bound, {});
    check(missing.size() == 2 && missing[0].find("is not on") != std::string::npos, "added rows: the mod is not on: refused, one reason per row");
    const auto moved = ep::BoundProblems(bound, {{"zorb", "pokemon_data", "Zorblat \"Z\"", 416}, {"zorb", "waza_data", "Zap Test", 375}});
    check(moved.size() == 1 && moved[0].find("now gives") != std::string::npos, "added rows: another number (another load order): refused");
    {
      ep::Setup faces = modded;
      faces.addedRows = {{"gen57", "poke_face", "face of Victini", 838, "face:gen57/victini"}, {"gen57", "pokemon_data", "Victini", 600, "species:gen57/victini"}};
      const std::vector<ep::AddedRowRef> shiftedFaces = {{"gen57", "poke_face", "face of Victini", 1050, "face:gen57/victini"}, {"gen57", "pokemon_data", "Victini", 600, "species:gen57/victini"}};
      check(ep::BoundProblems(faces, shiftedFaces).empty(), "added rows: a moved face row is no problem");
      check(!ep::CheckBound(faces, shiftedFaces).plan.Refused() && !ep::CheckBound(faces, shiftedFaces).plan.Needed(), "labels: a moved face row: nothing to remap, nothing refused");
      const std::vector<ep::AddedRowRef> movedSpecies = {{"gen57", "poke_face", "face of Victini", 1050, "face:gen57/victini"}, {"gen57", "pokemon_data", "Victini", 601, "species:gen57/victini"}};
      check(ep::BoundProblems(faces, movedSpecies).size() == 1, "added rows: a moved species row is still a problem");
      check(ep::CheckBound(faces, movedSpecies).plan.Needed(), "labels: a moved species row is still remapped");
    }
    const auto gone = ep::BoundProblems(bound, {{"zorb", "waza_data", "Zap Test", 375}});
    check(gone.size() == 1 && gone[0].find("no longer adds") != std::string::npos, "added rows: the mod is on but the row is gone: refused");
    ep::Setup labelled = modded;
    labelled.addedRows = {{"zorb", "pokemon_data", "Zorblat \"Z\"", 415, "species:ada.zorb/zorblat"}, {"zorb", "waza_data", "Zap Test", 375, "move:ada.zorb/zap-test"}};
    ep::Setup readBack;
    check(ep::FromJson(ep::ToJson(labelled), readBack, err) && readBack.addedRows == labelled.addedRows &&
              ep::ToJson(labelled).find("\"label\": \"species:ada.zorb/zorblat\"") != std::string::npos,
          "labels: written next to the numbers and read back");
    check(!ep::CheckBound(labelled, labelled.addedRows).plan.Refused() && !ep::CheckBound(labelled, labelled.addedRows).plan.Needed(), "labels: same rows: nothing to do");
    const auto shifted = ep::CheckBound(labelled, {{"x", "pokemon_data", "Other", 415, "species:x.y/other"}, {"zorb", "pokemon_data", "Zorblat \"Z\"", 416, "species:ada.zorb/zorblat"},
                                                  {"zorb", "waza_data", "Zap Test", 375, "move:ada.zorb/zap-test"}});
    check(shifted.plan.Needed() && shifted.plan.Map("species").at(415) == 416 && shifted.plan.Map("move").empty(), "labels: another mod before it: the save's number is remapped, not refused");
    const auto lost = ep::CheckBound(labelled, {{"zorb", "waza_data", "Zap Test", 375, "move:ada.zorb/zap-test"}});
    check(lost.plan.Refused() && lost.plan.problems[0].find("no longer adds") != std::string::npos, "labels: a label that is gone: refused, with the reason");
    const auto none = ep::CheckBound(labelled, {});
    check(none.plan.Refused() && none.plan.problems.size() == 2 && none.plan.problems[0].find("is not on") != std::string::npos, "labels: no mods on: refused, one reason per row");
    const auto legacy = ep::CheckBound(bound, labelled.addedRows);
    check(!legacy.plan.Refused() && !legacy.plan.Needed(), "labels: a file from before labels, the same numbers: loads as before");
    const auto legacyMoved = ep::CheckBound(bound, {{"zorb", "pokemon_data", "Zorblat \"Z\"", 416, "species:ada.zorb/zorblat"}, {"zorb", "waza_data", "Zap Test", 375, "move:ada.zorb/zap-test"}});
    check(legacyMoved.plan.Needed() && legacyMoved.plan.Map("species").at(415) == 416, "labels: a file from before labels, a number that moved: matched by mod + name, remapped");
    check(ep::CheckBound(bound, {}).plan.Refused() && ep::CheckBound(bound, {{"zorb", "pokemon_data", "Zorblat \"Z\"", 416}, {"zorb", "waza_data", "Zap Test", 375}}).plan.Refused(),
          "labels: from before labels and mods without labels: the old rule (a moved number is refused)");
  }
  {
    ep::Setup run = modded;
    check(!run.Failed() && ep::ToJson(run).find("challenge_log") == std::string::npos, "no challenge log: not failed, not written");
    run.challengeLog = {"2026-11-09 18:40: lost: species 135 fainted (Nuzlocke), moved to the PC"};
    check(!run.Failed() && ep::Label(run).find("run failed") == std::string::npos, "a lost Pokemon is not a failed run");
    run.challengeLog.push_back("2026-11-09 18:55: failed: every party Pokemon fainted (Nuzlocke)");
    check(run.Failed() && ep::Label(run).find("run failed") != std::string::npos, "label: says \"run failed\"");
    ep::Setup again;
    check(ep::FromJson(ep::ToJson(run), again, error) && again.challengeLog == run.challengeLog && again.Failed(),
          "challenge log: round trip");
    check(ep::ToJson(run).find("challenge_state") == std::string::npos, "no challenge state: not written");
    run.challengeState = {"lost 135 1a2b3c4d 0001e240", "area 15400 \"Cipher Lab\""};
    check(ep::FromJson(ep::ToJson(run), again, error) && again.challengeState == run.challengeState &&
              again.challengeLog == run.challengeLog,
          "challenge state: round trip");
    run.challengeState.clear();
    check(ep::FromJson(ep::ToJson(run), again, error) && again.challengeState.empty(), "challenge state: emptied again");
    check(ep::ToJson(run).find("battles_won") == std::string::npos && !again.battlesWonKept, "battles won not kept: not written");
    check(ep::ToJson(run).find("ext_required") == std::string::npos && again.extRequired.empty(), "no required extension sections: not written");
    run.extRequired = {"shadow", "bag"};
    check(ep::FromJson(ep::ToJson(run), again, error) && again.extRequired == run.extRequired, "required extension sections: round trip");
    run.extRequired.clear();
    run.battlesWonKept = true;
    check(ep::ToJson(run).find("\"battles_won\": []") != std::string::npos, "battles won kept, none yet: an empty list is written");
    check(ep::FromJson(ep::ToJson(run), again, error) && again.battlesWonKept && again.battlesWon.empty(), "battles won: empty round trip");
    run.battlesWon = {216, 375, 393};
    check(ep::FromJson(ep::ToJson(run), again, error) && again.battlesWonKept && again.battlesWon == run.battlesWon,
          "battles won: round trip");
    check(ep::ToJson(run).find("pokedex") == std::string::npos && !again.dexKept, "pokedex not kept: not written");
    run.dexKept = true;
    run.dexCaught = "1,4,133";
    run.dexShiny = "133";
    check(ep::FromJson(ep::ToJson(run), again, error) && again.dexKept && again.dexCaught == "1,4,133" && again.dexShiny == "133", "pokedex lists: round trip");
    run.dexKept = false;
    ep::Setup timed;
    check(ep::ToJson(timed).find("speedrun") == std::string::npos && ep::ToJson(timed).find("stats") == std::string::npos,
          "no timer, no stats: nothing written");
    timed.speedrun.present = timed.speedrun.on = true;
    timed.speedrun.withoutLoads = true;
    timed.speedrun.rtaMs = 4000123;
    timed.speedrun.loadMs = 90500;
    timed.speedrun.splits = {{"kidnapper", 600000, 20000}, {"elder", 1200500, 41000}};
    timed.stats = {true, 12, 3, 1};
    ep::Setup back;
    check(ep::FromJson(ep::ToJson(timed), back, error) && back.speedrun.on && back.speedrun.withoutLoads &&
              back.speedrun.rtaMs == 4000123 && back.speedrun.loadMs == 90500 && back.speedrun.splits.size() == 2 &&
              back.speedrun.splits[1].id == "elder" && back.speedrun.splits[1].rtaMs == 1200500 && !back.speedrun.finished &&
              back.stats.kept && back.stats.battlesWon == 12 && back.stats.battlesLost == 3 && back.stats.battlesOther == 1,
          "speedrun timer and stats: round trip");
    timed.speedrun.finished = true;
    timed.speedrun.finalRtaMs = 9000000;
    check(ep::FromJson(ep::ToJson(timed), back, error) && back.speedrun.finished && back.speedrun.finalRtaMs == 9000000,
          "speedrun timer: finished round trip");
    check(timed.PureFaithful() && timed.Vanilla() && ep::Label(timed) == ep::Label(ep::Setup{}),
          "the timer does not change Faithful / Vanilla or the label");
    ep::Setup rules;
    rules.challenges = {"gen4_rules", "gen7_rules"};
    check(ep::Label(rules).find("gen7 rules") != std::string::npos && ep::Label(rules).find("gen4") == std::string::npos,
          "label: a Gen 7 rule set does not also say gen4 rules");
    check(ep::DisplayLabel(rules).find("gen4") == std::string::npos && ep::ToJson(rules).find("gen4_rules") != std::string::npos,
          "display label too; the setup data keeps both ids");
    rules.challenges = {"gen4_rules"};
    check(ep::Label(rules).find("gen4 rules") != std::string::npos, "label: Gen 4 rules alone are named");
    ep::Setup plain, more, moreBack;
    check(ep::ToJson(plain).find("more_shadows") == std::string::npos && plain.moreShadows.empty(), "no More Shadow Pokemon: nothing written");
    more.moreShadows = "few:123456789";
    check(ep::ToJson(more).find("\"more_shadows\": \"few:123456789\"") != std::string::npos, "More Shadow Pokemon: written");
    check(ep::FromJson(ep::ToJson(more), moreBack, error) && moreBack.moreShadows == "few:123456789", "More Shadow Pokemon: round trip");
    { ep::Setup boxes = plain; boxes.pcBoxes = 12; ep::Setup back; check(ep::FromJson(ep::ToJson(boxes), back, error) && back.pcBoxes == 12 && !boxes.Vanilla(), "PC boxes: 12 round trip, not vanilla");
      check(ep::ToJson(plain).find("pc_boxes") == std::string::npos, "8 boxes: nothing written"); }
    {
      ep::Setup made, madeBack;
      check(ep::ToJson(made).find("saveedit_shadows") == std::string::npos && made.Vanilla(), "no Shadow Pokemon of the save editor: nothing written, still Vanilla");
      made.editorShadows = {"127:25:30:4000:357,0,0,0:2", "126:415:20:2000:357,370,0,0:0"};
      check(!made.Vanilla() && ep::FromJson(ep::ToJson(made), madeBack, error) && madeBack.editorShadows == made.editorShadows, "Shadow Pokemon of the save editor: round trip, not Vanilla");
      check(ep::TablesStamp(made) == ep::TablesStamp(ep::Setup{}), "Shadow Pokemon of the save editor: the tables stamp does not change (no species, move or item table changes)");
    }
    check(!more.Vanilla() && ep::Label(more).find("More Shadow Pokemon: few") != std::string::npos && ep::Label(more).find("Vanilla") == std::string::npos,
          "More Shadow Pokemon: not Vanilla, the label names the amount (not the seed)");
    more.moreShadows = "own:50:123456789";
    check(ep::Label(more).find("More Shadow Pokemon: 50%") != std::string::npos && ep::Label(more).find("123456789") == std::string::npos, "More Shadow Pokemon: a percentage text is labelled \"50%\"");
    more.moreShadows = "own2:25:5";
    check(ep::Label(more).find("More Shadow Pokemon: 25%") != std::string::npos, "More Shadow Pokemon: the Mt. Battle percentage text (own2) is labelled \"25%\" too");
    more.moreShadows = "pct:75:42";
    check(ep::Label(more).find("More Shadow Pokemon: 75%") != std::string::npos, "More Shadow Pokemon: the older percentage text is labelled \"75%\" too");
  }
  {
    ep::Setup old;
    check(ep::FromJson("{\"format\": 1, \"engine\": \"faithful\"}", old, error) && old.chosenBy.empty() &&
              ep::ToJson(old).find("chosen_by") == std::string::npos,
          "an older file (no chosen_by): read, and not written back with one");
  }
  {
    ep::Setup quiet;
    quiet.chosenBy = "run";
    quiet.started = "2026-11-09 10:00";
    check(ep::EngineQuestionDue(quiet, ep::Engine::Enhanced), "question: a Faithful save + Enhanced settings: asked");
    check(!ep::EngineQuestionDue(quiet, ep::Engine::Faithful), "question: not when both are Faithful");
    ep::Setup other = quiet;
    other.chosenBy = "screen";
    check(ep::EngineQuestionDue(other, ep::Engine::Enhanced), "question: also for a setup chosen on the screen");
    other.chosenBy.clear();
    check(ep::EngineQuestionDue(other, ep::Engine::Enhanced), "question: also for an older file (no chosen_by)");
    other.engine = ep::Engine::Enhanced;
    check(ep::EngineQuestionDue(other, ep::Engine::Faithful) && !ep::EngineQuestionDue(other, ep::Engine::Enhanced),
          "question: an Enhanced save + Faithful settings: asked; both Enhanced: not");
    check(quiet.PureFaithful() && quiet.StartedAs() == ep::Engine::Faithful && !other.PureFaithful() &&
              other.StartedAs() == ep::Engine::Enhanced,
          "pure Faithful: a Faithful save never switched; an Enhanced one is not");
    check(ep::ToJson(quiet).find("engine_changed") == std::string::npos && ep::ToJson(quiet).find("engine_started") == std::string::npos,
          "never switched: no engine_changed / engine_started in the file");
    const std::string before = ep::ToJson(quiet);
    check(before.find("cheats") == std::string::npos, "no cheats: nothing about them in the file");
    {
      ep::Setup cheated = quiet;
      cheated.cheatsUsed = {"2026-11-23 14:03: experience multiplier x5", "2026-11-23 14:05: every ball catches"};
      cheated.cheatState = {"exp=x5", "catch_always=on"};
      cheated.cheatWarned = true;
      const fs::path cfile = ep::FileFor(root / "playthroughs" / "Card A", "pt_cheated");
      ep::Setup back;
      check(ep::WriteFile(cfile, cheated) && ep::ReadFile(cfile, back, error) && back.cheatsUsed == cheated.cheatsUsed && back.cheatState == cheated.cheatState &&
                back.cheatWarned && ep::ToJson(back) == ep::ToJson(cheated),
            "cheats: used list, choices and the warning's flag survive a write and a read");
      check(ep::Label(cheated).find("cheats used") != std::string::npos && ep::Label(quiet).find("cheats used") == std::string::npos,
            "cheats: the label says \"cheats used\" only then");
    }

    ep::Setup switched = quiet;
    ep::SwitchEngine(switched, ep::Engine::Enhanced, "2026-11-09 20:15");
    check(switched.engine == ep::Engine::Enhanced && switched.chosenBy == "run" && switched.StartedAs() == ep::Engine::Faithful &&
              switched.engineChanged == std::vector<std::string>{"2026-11-09 20:15: switched from Faithful to Enhanced at Continue"},
          "switch forward: Enhanced, started as Faithful, dated note (chosen_by untouched)");
    check(ep::Label(switched) == "Enhanced \xC2\xB7 Vanilla \xC2\xB7 was Faithful", "switch forward: label ends \"was Faithful\"");
    check(!switched.PureFaithful(), "switch forward: not pure Faithful");
    check(!ep::EngineQuestionDue(switched, ep::Engine::Enhanced) && ep::EngineQuestionDue(switched, ep::Engine::Faithful),
          "switch forward: no question with Enhanced settings; asked again with Faithful ones");
    ep::Setup again;
    const fs::path qfile = ep::FileFor(root / "playthroughs" / "Card A", "pt_question");
    check(ep::WriteFile(qfile, switched) && ep::ReadFile(qfile, again, error) && again.engine == ep::Engine::Enhanced &&
              again.chosenBy == "run" && again.engineChanged == switched.engineChanged && again.started == quiet.started &&
              again.StartedAs() == ep::Engine::Faithful && ep::Label(again) == ep::Label(switched) && ep::ToJson(again) == ep::ToJson(switched),
          "switch forward: file round trip");
    check(ep::ToJson(switched).find("\"engine_started\": \"faithful\"") != std::string::npos, "switch forward: the file says what it began with");
    ep::SwitchEngine(switched, ep::Engine::Enhanced, "2026-11-10 08:00");
    check(switched.engineChanged.size() == 1, "switching to the engine it has adds no note");

    ep::SwitchEngine(switched, ep::Engine::Faithful, "2026-11-12 18:02");
    check(switched.engine == ep::Engine::Faithful && switched.engineChanged.size() == 2 &&
              switched.engineChanged[1] == "2026-11-12 18:02: switched from Enhanced to Faithful at Continue" &&
              switched.StartedAs() == ep::Engine::Faithful,
          "switch back: Faithful, both notes kept, started as Faithful");
    check(ep::Label(switched) == "Faithful \xC2\xB7 Vanilla \xC2\xB7 was Enhanced", "switch back: label ends \"was Enhanced\"");
    check(!switched.PureFaithful(), "switch back: Faithful now, but not pure Faithful");
    check(ep::EngineQuestionDue(switched, ep::Engine::Enhanced) && !ep::EngineQuestionDue(switched, ep::Engine::Faithful),
          "switch back: no question with Faithful settings");
    check(ep::FromJson(ep::ToJson(switched), again, error) && again.engineChanged == switched.engineChanged && !again.PureFaithful() &&
              again.StartedAs() == ep::Engine::Faithful && ep::Label(again) == ep::Label(switched) && ep::ToJson(again) == ep::ToJson(switched),
          "switch back: round trip (history kept)");
    {
      ep::Setup fixed;
      fixed.randomizer = "XD", fixed.seed = "XDR10-TEST", fixed.randomizerVersion = "10";
      const std::string plain = ep::ToJson(fixed);
      check(plain.find("randomizer_changed") == std::string::npos, "randomizer fix: no key without a fix");
      fixed.randomizerChanged = {"2026-11-28 20:15: randomizer fix: XG TM and tutor moves of every kind (code was XDR9-A, now XDR10-TEST)"};
      ep::Setup back;
      check(ep::FromJson(ep::ToJson(fixed), back, error) && back.randomizerChanged == fixed.randomizerChanged && ep::ToJson(back) == ep::ToJson(fixed) &&
                ep::Label(back).find("setup changed") == std::string::npos,
            "randomizer fix: round trip, not \"setup changed\"");
    }
    switched.setupChanged = {"2026-11-13 09:00: harder 1.2 missing"};
    switched.mods = {{"harder", "Harder trainers", "1.2", em::Applies::NewPlaythrough}};
    check(ep::Label(switched) == "Faithful \xC2\xB7 Mods: harder 1.2 \xC2\xB7 was Enhanced \xC2\xB7 setup changed",
          "label with mods, the marker and \"setup changed\"");

    ep::Setup began;
    began.engine = ep::Engine::Enhanced;
    ep::SwitchEngine(began, ep::Engine::Faithful, "2026-11-12 18:02");
    check(ep::Label(began) == "Faithful \xC2\xB7 Vanilla \xC2\xB7 was Enhanced" && !began.PureFaithful() &&
              began.StartedAs() == ep::Engine::Enhanced && ep::FromJson(ep::ToJson(began), again, error) &&
              again.StartedAs() == ep::Engine::Enhanced,
          "begun Enhanced, switched to Faithful: marker, not pure, started as Enhanced (round trip)");
    std::string text = ep::ToJson(began);
    const size_t at = text.find("  \"engine_started\"");
    text.erase(at, text.find('\n', at) + 1 - at);
    check(ep::FromJson(text, again, error) && again.StartedAs() == ep::Engine::Enhanced, "engine_started missing: worked out");
    check(ep::ToJson(quiet) == before, "keeping: the setup is untouched");
  }
  check(!ep::FromJson("{\"format\": 1, \"engine\": \"turbo\"}", back, error), "a bad engine is refused");
  check(!ep::FromJson("{\"format\": 9, \"engine\": \"faithful\"}", back, error), "a newer format is refused");
  check(!ep::FromJson("not json", back, error), "not JSON is refused");
  check(!fs::exists(fs::path(file).concat(".tmp")), "no temporary file left");

  ep::Check c = ep::Compare(modded, {Found("harder", "1.2"), Found("music", "2.0")});
  check(c.Ok(), "check: everything there");
  c = ep::Compare(modded, {Found("music", "2.0")});
  check(c.worldProblems.size() == 1 && c.worldProblems[0].find("not in the mods folder") != std::string::npos &&
            c.notes.empty(),
        "check: a missing world mod is a problem");
  c = ep::Compare(modded, {Found("HARDER", "1.3"), Found("music", "2.0")});
  check(c.worldProblems.size() == 1 && c.worldProblems[0].find("now version 1.3") != std::string::npos,
        "check: a world mod in another version is a problem (ids ignore case)");
  c = ep::Compare(modded, {Found("harder", "1.2")});
  check(c.worldProblems.empty() && c.notes.size() == 1, "check: a missing looks-and-sound mod is only a note");
  c = ep::Compare(modded, {Found("harder", "1.2.0"), Found("music", "9")});
  check(c.Ok(), "check: 1.2.0 = 1.2; another version of a looks-and-sound mod is fine");
  check(ep::WorldModIds(modded) == std::vector<std::string>{"harder"}, "world mod ids");

  {
    ep::Setup withPlace = modded;
    withPlace.mods.push_back({"safari-zone", "Safari Zone", "1.0", engine::mods::Applies::Place, {}});
    check(withPlace.PlaceMods().size() == 1 && withPlace.WorldMods().size() == 1, "place: counted as a place, not as a world mod");
    check(ep::WorldModIds(withPlace) == std::vector<std::string>{"harder"}, "place: not in the world mod ids (the mod list decides whether it is on)");
    check(ep::Label(withPlace).find("safari-zone 1.0") != std::string::npos, "place: named in the label");
    ep::Setup onlyPlace;
    onlyPlace.mods.push_back({"safari-zone", "Safari Zone", "1.0", engine::mods::Applies::Place, {}});
    check(!onlyPlace.Vanilla() && ep::Label(onlyPlace).find("Vanilla") == std::string::npos, "place: a playthrough with a place is not Vanilla");
    ep::Setup back;
    std::string error;
    check(ep::FromJson(ep::ToJson(withPlace), back, error) && back.PlaceMods().size() == 1 && back.PlaceMods()[0]->applies == engine::mods::Applies::Place,
          "place: written and read back as a place");
    ep::Check pc = ep::Compare(withPlace, {Found("harder", "1.2"), Found("music", "2.0"), Found("safari-zone", "1.0")});
    check(pc.Ok(), "place: there, nothing to say");
    pc = ep::Compare(withPlace, {Found("harder", "1.2"), Found("music", "2.0")});
    check(pc.worldProblems.size() == 1 && pc.worldProblems[0].find("place Safari Zone 1.0") != std::string::npos,
          "place: gone = a question at Continue, naming the place");
    pc = ep::Compare(withPlace, {Found("harder", "1.2"), Found("music", "2.0"), Found("safari-zone", "1.1")});
    check(pc.Ok(), "place: another version of a place that is on says nothing (no false 'carries on without it')");
    {
      ep::Setup upd = withPlace;
      const std::vector<std::string> said = ep::AdoptPlaceVersions(upd, {Found("safari-zone", "1.1")}, {"safari-zone"});
      check(said.size() == 1 && said[0].find("1.0 -> 1.1") != std::string::npos && upd.PlaceMods()[0]->version == "1.1", "place: the setup takes the new version");
      check(ep::AdoptPlaceVersions(upd, {Found("safari-zone", "1.1")}, {"safari-zone"}).empty(), "place: nothing to write the second time");
      ep::Setup off = withPlace;
      check(ep::AdoptPlaceVersions(off, {Found("safari-zone", "1.1")}, {}).empty() && off.PlaceMods()[0]->version == "1.0", "place: switched off = version kept (PlacesMissing asks)");
      pc = ep::Compare(withPlace, {Found("harder", "1.2")});
      check(pc.worldProblems.size() == 1, "place: really missing still asks");
      ep::Setup missingAny = modded;
      missingAny.mods.push_back({"hero", "Hero", "1.0", engine::mods::Applies::AnyTime, {}});
      check(ep::Compare(missingAny, {Found("harder", "1.2"), Found("music", "2.0")}).notes.size() == 1, "any_time mod really missing: the note stays");
    }
    check(ep::TablesStamp(onlyPlace) != ep::TablesStamp(ep::Setup()), "place: the tables stamp knows the place (its rows are in the tables)");

    ep::Setup going = modded;
    const ep::ModUse zone{"safari-zone", "Safari Zone", "1.0", engine::mods::Applies::Place, {}};
    const std::vector<ep::AddedRowRef> zoneRows = {{"safari-zone", "flag_data", "safari_open", 2000, "flag:safari-zone/safari_open"}};
    const std::vector<std::pair<std::string, std::string>> zoneRooms = {{"safari_gate", "abc"}, {"safari_field", "def"}};
    check(ep::AddPlace(going, zone, zoneRows, zoneRooms, "2026-12-04 20:15") && going.PlaceMods().size() == 1 && going.addedRows.size() == 1 && going.roomRecipes.size() == 2,
          "place: added to a going playthrough with its rows and rooms");
    check(!ep::AddPlace(going, zone, zoneRows, zoneRooms, "2026-12-04 20:16") && going.placesChanged.size() == 1, "place: adding it again changes nothing");
    check(going.setupChanged == modded.setupChanged, "place: adding it is not a \"setup changed\"");
    ep::Setup saved;
    std::string error2;
    check(ep::FromJson(ep::ToJson(going), saved, error2) && saved.placesChanged.size() == 1 && saved.placesChanged[0].find("added Safari Zone 1.0") != std::string::npos,
          "place: the history of places is kept in the setup file");
    check(ep::PlacesMissing(going, {"harder", "SAFARI-ZONE"}).empty() && ep::PlacesMissing(going, {"harder"}).size() == 1, "place: a recorded place that is not loaded is found (ids ignore case)");
    check(ep::RemovePlace(going, "safari-zone", {"safari_gate", "safari_field"}, "2026-12-05 09:00") && going.PlaceMods().empty() && going.addedRows.empty() && going.roomRecipes.empty(),
          "place: taking it out forgets the place, its rows and its rooms");
    check(going.placesChanged.size() == 2 && going.placesChanged[1].find("removed Safari Zone 1.0") != std::string::npos && going.WorldMods().size() == 1,
          "place: the removal is in the history, the world mods are untouched");
    check(!ep::RemovePlace(going, "safari-zone", {}, "x") && !ep::RemovePlace(going, "harder", {}, "x"), "place: nothing to take out twice, and a world mod is never taken out this way");
  }

  {
    ep::Setup going;
    const ep::ModUse hero{"hero-looks", "Hero looks", "1.4.0", engine::mods::Applies::Restart, {}};
    check(ep::ModChoiceOf(going, "hero-looks", "hero").empty(), "choice: none recorded in a plain setup");
    check(ep::SetModChoice(going, hero, "hero", "may", "2026-12-04 21:00") && going.mods.size() == 1 && ep::ModChoiceOf(going, "HERO-looks", "hero") == "may",
          "choice: a mod the setup lacks is recorded with its choice (ids ignore case)");
    check(going.mods[0].applies == engine::mods::Applies::Restart && going.WorldMods().empty(), "choice: it is a restart mod, never a world mod");
    check(!ep::SetModChoice(going, hero, "hero", "may", "x") && going.setupChanged.size() == 1, "choice: the same value changes nothing");
    check(ep::SetModChoice(going, hero, "hero", "wes", "2026-12-04 21:05") && going.mods.size() == 1 && ep::ModChoiceOf(going, "hero-looks", "hero") == "wes" &&
              going.setupChanged.size() == 2 && going.setupChanged[1].find("may -> wes") != std::string::npos,
          "choice: another value replaces it and the history says so");
    ep::Setup saved;
    std::string error3;
    check(ep::FromJson(ep::ToJson(going), saved, error3) && ep::ModChoiceOf(saved, "hero-looks", "hero") == "wes" && saved.setupChanged.size() == 2, "choice: kept in the setup file");
  }

  {
    engine::settings::Registry reg;
    reg.SetWarningSink([](const std::string&) {});
    engine::settings::RegisterStandardSettings(reg);
    check(ep::DefaultEngine(reg) == ep::Engine::Faithful, "engine: the Original preset defaults to Faithful");
    reg.ApplyPreset(engine::settings::Preset::Enhanced);
    check(ep::DefaultEngine(reg) == ep::Engine::Enhanced, "engine: the Enhanced preset defaults to Enhanced");
    reg.Override("system.card_timing", "gamecube");
    const std::string changed = ep::ApplyEngine(reg, ep::Engine::Faithful);
    check(reg.Text("gameplay.text_speed").empty() && reg.ValueText(reg.Find("gameplay.text_speed")) == "original" &&
              reg.ValueText(reg.Find("system.disc_timing")) == "gamecube",
          "engine: Faithful holds text speed and disc timing at the GameCube's");
    check(reg.Bool("video.widescreen").Get(), "engine: Faithful leaves the picture alone (widescreen stays on)");
    check(changed.find("gameplay.text_speed=original") != std::string::npos &&
              changed.find("system.card_timing") == std::string::npos,
          "engine: what changed is listed (not the setting the environment holds)");
    check(reg.TextOf(reg.Find("gameplay.text_speed"), reg.SavedValueOf(reg.Find("gameplay.text_speed"))) == "2x",
          "engine: the player's own value is kept (for settings.ini)");
    check(ep::DefaultEngine(reg) == ep::Engine::Enhanced, "engine: held Faithful, the player's own settings still say Enhanced");
    const std::string back2 = ep::ApplyEngine(reg, ep::Engine::Enhanced);
    check(reg.ValueText(reg.Find("gameplay.text_speed")) == "2x" && reg.ValueText(reg.Find("system.card_timing")) == "gamecube",
          "engine: Enhanced gives the player's values back; the environment's override stays");
    check(back2.find("gameplay.text_speed=2x") != std::string::npos && back2.find("system.disc_timing=fast") != std::string::npos &&
              back2.find("video.widescreen") == std::string::npos && back2.find("audio.") == std::string::npos,
          "engine: the switch back lists what changed for the game (no picture setting)");
    const std::vector<std::string> names = ep::EngineSettingNames(reg);
    const auto has = [&](const char* n) { return std::find(names.begin(), names.end(), n) != names.end(); };
    check(has("Text speed") && has("Fast-forward key") && has("Fast battle animations") && has("Loading speed") &&
              has("Memory card speed") && !has("Widescreen") && !has("Resolution") && !has("Volume") && !has("Fast-forward speed"),
          "engine setting names: the speed-ups and timings, no picture / sound / preference");
  }

  {
    ep::Setup s;
    s.mods.push_back({"tower", "Tower", "1.0", em::Applies::AnyTime});
    em::ModValueSet d;
    d.mod = "tower";
    d.version = "1.0";
    d.values["streak"] = 48;
    d.values["currency:bp"] = 123456789;
    s.modData.push_back(d);
    ep::Setup back;
    std::string err;
    check(ep::FromJson(ep::ToJson(s), back, err) && back.modData.size() == 1 && back.modData[0] == d, "mod data: written and read back");
    em::ModFolder f;
    f.manifest.id = "tower";
    f.manifest.version = "1.0";
    check(ep::Compare(back, {f}).Ok(), "mod data: the same version, nothing to say");
    f.manifest.version = "1.1";
    const ep::Check c = ep::Compare(back, {f});
    check(c.notes.size() == 1 && c.notes[0].find("1.0") != std::string::npos && c.notes[0].find("1.1") != std::string::npos, "mod data: another version is said plainly: " + (c.notes.empty() ? std::string() : c.notes[0]));
    check(ep::Compare(back, {}).notes.size() >= 1, "mod data: a mod that is not on is said");
    check(ep::FromJson("{\"format\": 1, \"engine\": \"faithful\", \"mods\": []}", back, err) && back.modData.empty(), "mod data: a file without it has none");
  }

  fs::remove_all(root, ec);
  std::printf(sOk ? "playthrough_test: all passed\n" : "playthrough_test: FAILED\n");
  return sOk ? 0 : 1;
}
