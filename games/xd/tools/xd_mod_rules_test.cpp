#include "xd_mod_rules.h"

#include <audio_codec.h>

#include "../src/data/xd_data_mods.h"

#include <modcheck.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <set>
#include <string>

#include "../src/xd_script_effects.h"

namespace fs = std::filesystem;
namespace mc = engine::modcheck;

namespace {
bool sOk = true;
void check(bool cond, const std::string& what) {
  std::printf("%s %s\n", cond ? "ok  " : "FAIL", what.c_str());
  sOk &= cond;
}
const fs::path kFixtures = MODCHECK_FIXTURES;
}

int main() {
  const mc::GameRules rules = xd::modrules::Rules();
  const auto run = [&](const fs::path& folder) {
    mc::Options o;
    o.folder = folder;
    o.rules = &rules;
    return mc::CheckMod(o);
  };

  {
    std::ifstream in(XD_SCRIPT_HOOKS_CPP);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::set<std::string> game;
    const std::regex re(R"re(constexpr const char\* kHook\w+ = "([a-z_.]+)";)re");
    for (std::sregex_iterator it(text.begin(), text.end(), re), end; it != end; ++it) game.insert((*it)[1].str());
    const std::set<std::string> mine(rules.scriptHooks.begin(), rules.scriptHooks.end());
    check(!game.empty() && game == mine, "the checker's script hooks are the ones games/xd/src/script_hooks.cpp offers (" + std::to_string(game.size()) + ")");
  }

  const mc::Report data = run(kFixtures / "good-data");
  check(data.Count(mc::Severity::Problem) == 0 && data.Count(mc::Severity::Warning) == 0, "good-data is clean under XD's rules");
  const mc::Report scripts = run(kFixtures / "good-scripts");
  check(scripts.Count(mc::Severity::Problem) == 0 && scripts.Count(mc::Severity::Warning) == 0, "good-scripts is clean (battle.damage is a real hook)");
  const mc::Report bad = run(kFixtures / "bad-data");
  bool textLine = false;
  for (const mc::Finding& f : bad.findings) textLine |= f.code == "data-text" && f.line == 10 && f.text.find("closing }") != std::string::npos;
  check(textLine, "the game's message rule: \"{00 code\" is refused with its reason, at its line");
  check(run(kFixtures / "bad-lua").Has("lua-unknown-hook"), "bad-lua: battle.dmage is not an XD hook");

  std::string why;
  check(xd::data::CheckMessageText("Sharply raises{00}the ATTACK stat.", why) && xd::data::CheckMessageText("a {{ brace {07}", why) == false, "message text: {00} fine, {07} needs its argument byte");
  check(!xd::data::CheckMessageText("oops {zz}", why) && why.find("hex bytes") != std::string::npos, "message text: not hex says so");
  check(!xd::data::CheckMessageText("open {00", why) && why.find("closing }") != std::string::npos, "message text: unclosed {");
  check(xd::data::CheckMessageText("caf\xC3\xA9 ok", why) && !xd::data::CheckMessageText("emoji \xF0\x9F\x98\x80", why), "message text: 16-bit characters fine, others refused");

  const fs::path d = fs::temp_directory_path() / "xd_mod_rules_test";
  fs::remove_all(d);
  fs::create_directories(d / "rooms/hall");
  {
    std::ofstream(d / "mod.json") << "{ \"id\": \"t\", \"name\": \"T\", \"version\": \"1.0\", \"author\": \"x\", \"description\": \"x\", \"game\": \"GXXE01\" }";
    std::ofstream(d / "rooms/hall/script", std::ios::binary) << "TCOD" << std::string(40, '\0');
    std::ofstream(d / "objects.txt") << "x";
  }
  const mc::Report story = run(d);
  check(story.Has("script-invalid") && story.HasPermission("adds-story"), "a story script that is not laid out as the game reads it is a problem; rooms/ counts as story");
  fs::remove_all(d);

  {
    fs::create_directories(d / "objects");
    std::ofstream(d / "mod.json") << "{ \"id\": \"t\", \"name\": \"T\", \"version\": \"1.0\", \"author\": \"x\", \"description\": \"x\", \"game\": \"GXXE01\" }";
    std::ofstream(d / "objects/D1_labo_1F.json") << "{ \"people\": [ { \"name\": \"guide\", \"model\": 2, \"x\": 1, \"y\": 0, \"z\": 2, \"talk\": \"guide_talk\" } ] }";
    check(run(d).Count(mc::Severity::Problem) == 0 && run(d).HasPermission("adds-story"), "a good objects file is clean and counts as adds-story");
    std::ofstream(d / "objects/D1_labo_2F.json") << "{ \"people\": [ { \"model\": 2, \"bogus_field\": 1 } ] }";
    const mc::Report objs = run(d);
    bool named = false;
    for (const mc::Finding& f : objs.findings) named |= f.code == "objects-invalid" && f.file == "objects/D1_labo_2F.json" && f.line > 0;
    check(named, "a person without a name is reported as objects-invalid with the file and its line");
    std::ofstream(d / "objects/broken.json") << "{ \"people\": [ ";
    check(run(d).Has("json-invalid") || run(d).Has("objects-invalid"), "an objects file that is not JSON is a problem");
    fs::remove_all(d);
  }

  {
    fs::create_directories(d / "games" / "GXX" / "data");
    fs::create_directories(d / "textures" / "faces");
    std::ofstream(d / "mod.json") << "{ \"id\": \"t\", \"name\": \"T\", \"version\": \"1.0\", \"author\": \"x\", \"description\": \"x\", \"game\": [\"GXX\", \"GC6\"], \"scripts\": true }";
    std::ofstream(d / "games" / "GXX" / "data" / "add.json") << "{ \"add\": { \"pokemon\": { \"Zorblat\": { \"copy\": \"Eevee\", \"face\": \"textures/faces/z.png\" }, \"Yak\": { \"copy\": \"Eevee\", \"face\": \"Umbreon\" } } } }";
    const mc::Report missing = run(d);
    bool named = false;
    for (const mc::Finding& f : missing.findings) named |= f.code == "face-missing" && f.file == "games/GXX/data/add.json" && f.line > 0 && f.text.find("Zorblat") != std::string::npos;
    check(named && !missing.Has("manifest-game"), "a face that names a missing picture is a problem (a species name is not looked up here); a mod for XD and Colosseum is fine");
    std::ofstream(d / "textures" / "faces" / "z.png") << "x";
    check(!run(d).Has("face-missing"), "...and clean once the picture is in the mod (the shared textures folder counts)");
    std::ofstream(d / "games" / "GXX" / "data" / "add.json") << "{ \"add\": { \"pokemon\": { \"Zorblat\": { \"copy\": \"Eevee\", \"model\": \"models/z.pkx\", \"cry\": \"sounds/z.wav\" }, \"Yak\": { \"copy\": \"Eevee\", \"model\": \"Umbreon\", \"cry\": \"Umbreon\" } } } }";
    const mc::Report mc2 = run(d);
    check(mc2.Has("model-missing") && mc2.Has("cry-missing"), "a model or cry that names a missing file is a problem (a species name is not looked up here)");
    fs::create_directories(d / "models");
    fs::create_directories(d / "sounds");
    std::ofstream(d / "models" / "z.pkx") << "x";
    std::ofstream(d / "sounds" / "z.wav") << "x";
    check(!run(d).Has("model-missing") && !run(d).Has("cry-missing"), "...and clean once the files are in the mod");
    fs::create_directories(d / "scripts");
    std::ofstream(d / "scripts" / "a.lua") << "local p = position()" << char(10);
    check(run(d).Has("lua-game-only"), "XD-only Lua in the shared scripts of a mod that also names Colosseum is a warning");
    fs::remove_all(d);
  }

  {
    const fs::path d = fs::temp_directory_path() / "xd_mod_rules_sounds";
    fs::remove_all(d);
    fs::create_directories(d / "sounds");
    std::ofstream(d / "mod.json") << "{ \"id\": \"snd\", \"name\": \"S\", \"version\": \"1.0\", \"author\": \"x\", \"description\": \"x\", \"game\": \"GXXE01\", \"applies\": \"any_time\" }";
    std::ofstream(d / "sounds" / "effects.json") << "{ \"effects\": [ { \"fx\": 1, \"file\": \"sounds/blip.wav\" }, { \"file\": \"sounds/blip.wav\" } ] }";
    const mc::Report missing = run(d);
    check(missing.Has("sound-missing") && missing.Has("sounds-invalid"), "an effect naming a missing sound, or naming no effect, is a problem");
    engine::audio::Pcm pcm;
    pcm.rate = 22050;
    pcm.ch.assign(1, std::vector<float>(2205, 0.25f));
    const std::vector<uint8_t> wav = engine::audio::WriteWav(pcm, nullptr);
    std::ofstream(d / "sounds" / "blip.wav", std::ios::binary).write(reinterpret_cast<const char*>(wav.data()), static_cast<std::streamsize>(wav.size()));
    std::ofstream(d / "sounds" / "effects.json") << "{ \"effects\": [ { \"fx\": 1, \"file\": \"sounds/blip.wav\" }, { \"sample\": 24, \"bank\": \"battle\", \"file\": \"blip.wav\", \"volume\": 0.5 } ] }";
    const mc::Report clean = run(d);
    check(!clean.Has("sound-missing") && !clean.Has("sounds-invalid") && !clean.Has("sound-unreadable"), "a good effects file is clean (the sound is looked up in the mod or in its sounds folder)");
    std::ofstream(d / "sounds" / "songs.json") << "{ \"songs\": [ { \"name\": \"a b\", \"file\": \"sounds/blip.wav\" }, { \"name\": \"x\", \"file\": \"sounds/blip.wav\" }, { \"name\": \"x\", \"file\": \"sounds/blip.wav\" } ] }";
    check(run(d).Has("sounds-invalid"), "a song name with a space, or two songs with one name, is a problem");
    std::ofstream(d / "sounds" / "bad.wav") << "not a sound";
    std::ofstream(d / "sounds" / "songs.json") << "{ \"songs\": [ { \"name\": \"x\", \"file\": \"sounds/bad.wav\" } ] }";
    check(run(d).Has("sound-unreadable"), "a sound file the port cannot read is a problem");
    fs::remove_all(d);
  }

  {
    const fs::path d = fs::temp_directory_path() / "xd_mod_rules_models";
    fs::remove_all(d);
    fs::create_directories(d / "fsys" / "pkx_x.fsys");
    std::ofstream(d / "mod.json") << "{ \"id\": \"mdl\", \"name\": \"M\", \"version\": \"1.0\", \"author\": \"x\", \"description\": \"x\", \"game\": \"GXXE01\" }";
    std::vector<char> pkx(0x400, 0);
    pkx[0] = 0x00, pkx[1] = 0x98, pkx[2] = 0x96, pkx[3] = char(0x80);
    pkx[0x1A] = 0x00, pkx[0x1B] = 0x0C;
    std::ofstream(d / "fsys" / "pkx_x.fsys" / "#0.bin", std::ios::binary).write(pkx.data(), static_cast<std::streamsize>(pkx.size()));
    check(run(d).Has("model-invalid"), "a model whose header says its archive is bigger than the file is a problem");
    pkx[0] = 0, pkx[1] = 0, pkx[2] = 0x02, pkx[3] = char(0x30);
    std::ofstream(d / "fsys" / "pkx_x.fsys" / "#0.bin", std::ios::binary).write(pkx.data(), static_cast<std::streamsize>(pkx.size()));
    check(!run(d).Has("model-invalid") && !run(d).Has("model-too-big"), "...and clean when it fits");
    std::vector<char> big(700 * 1024, 0);
    const uint32_t size = static_cast<uint32_t>(big.size());
    big[0] = char(size >> 24), big[1] = char(size >> 16), big[2] = char(size >> 8), big[3] = char(size);
    std::ofstream(d / "fsys" / "pkx_x.fsys" / "#0.bin", std::ios::binary).write(big.data(), static_cast<std::streamsize>(big.size()));
    check(run(d).Has("model-too-big"), "a model bigger than the game's model memory is warned about");
    fs::remove_all(d);
  }

  {
    namespace em = engine::mods;
    const auto read = [](const fs::path& f) {
      std::ifstream in(f, std::ios::binary);
      return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    };
    const fs::path repo = XD_REPO_ROOT;
    const auto judge = [](const std::string& text) { return xd::scripteffects::Judge("scripts/x.luau", text); };
    const fs::path followsMain = repo / "tools/mods/lead-follows/scripts/main.luau", coopMain = repo / "tools/mods/coop-player2/scripts/main.luau";
    if (fs::exists(followsMain)) {
      const em::ScriptVerdict follows = judge(read(followsMain) + read(repo / "tools/mods/lead-follows/scripts/no_follower.luau"));
      check(follows.effect == em::ScriptEffect::LooksOnly, "script judge: lead-follows (a Pokemon walking behind the hero) only reads and draws: " + follows.why);
    } else {
      std::printf("skip script judge: lead-follows (no %s in this copy of the source)\n", followsMain.generic_string().c_str());
    }
    if (fs::exists(coopMain)) {
      const em::ScriptVerdict coop = judge(read(coopMain));
      check(coop.effect == em::ScriptEffect::World, "script judge: the co-op second player changes who answers: a rule (" + coop.why + ")");
    } else {
      std::printf("skip script judge: coop-player2 (no %s in this copy of the source)\n", coopMain.generic_string().c_str());
    }
    check(judge("on_step(function() follower_set(1, {pokemon = 25}) end)").effect == em::ScriptEffect::LooksOnly, "script judge: field hooks and the follower: looks only");
    check(judge("give_item(1, 1) on_flag_changed(function() end)").effect == em::ScriptEffect::Place, "script judge: giving an item is a place's doing");
    em::ScriptVerdict v = judge("on(\"battle.damage\", function(e) return 1 end)");
    check(v.effect == em::ScriptEffect::World && v.why.find("battle.damage") != std::string::npos, "script judge: a battle hook is a rule, named: " + v.why);
    v = judge("battle_rules(\"x\")");
    check(v.effect == em::ScriptEffect::World && v.why.find("battle_rules") != std::string::npos, "script judge: battle_rules() is a rule, named");
    check(judge("-- battle_rules(\"x\") is not called here\nlocal s = \"battle_rules(1)\" --[[ battle_rules() ]]\n").effect == em::ScriptEffect::LooksOnly,
          "script judge: a comment or a message that says battle_rules() is not a call");
    check(judge("_G[\"battle\" .. \"_rules\"](\"x\")").effect == em::ScriptEffect::World, "script judge: a function reached by a name it builds is a rule change");
    check(judge("on(\"field.item_use\", function() return 1 end)").effect == em::ScriptEffect::World, "script judge: an item-use answer changes the game");
    check(judge("local t = {} t.pay = 1 local r = t.battle_rules").effect == em::ScriptEffect::LooksOnly, "script judge: a field named like a function is not a call");
  }

  std::printf(sOk ? "xd_mod_rules_test: all passed\n" : "xd_mod_rules_test: FAILED\n");
  return sOk ? 0 : 1;
}
