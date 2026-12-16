#include "xd_extra_sources.h"

#include "xd_battle_models.h"
#ifdef __ANDROID__
#include "xd_builtin_converters.h"
#endif
#include "xd_n3ds_dump.h"
#include "xd_languages.h"
#include "pack_match.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace xd {

namespace {
const char* Tr(const char* english) { return english; }

long long ManifestNumber(const std::filesystem::path& file, const char* key) {
  std::ifstream in(file, std::ios::binary);
  const std::string json((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  const std::string want = std::string("\"") + key + "\"";
  size_t at = json.find(want);
  if (at == std::string::npos) return -1;
  at = json.find(':', at + want.size());
  if (at == std::string::npos) return -1;
  at++;
  while (at < json.size() && (json[at] == ' ' || json[at] == '\t' || json[at] == '\r' || json[at] == '\n')) at++;
  if (at >= json.size() || json[at] < '0' || json[at] > '9') return -1;
  return std::strtoll(json.c_str() + at, nullptr, 10);
}

constexpr int kGen57Make = 16;
std::string Gen57RemakeWhy(const std::filesystem::path& folder) {
  const long long make = ManifestNumber(folder / "gen57.json", "make");
  if (make < 7 || make >= kGen57Make) return {};
  if (ManifestNumber(folder / "gen57.json", "version") != xd::packmatch::kGen57PackVersion) return {};
  if (make == 15)
    return Tr("Your pack was made by an older version: make it again so the Gen 5-7 Pokemon can learn the TMs and tutor moves they can learn in "
              "Ultra Sun / Ultra Moon (until then most of them can learn only the few they also learn by level up). It still works until then.");
  const std::string fix15 = std::string(" ") + Tr("Making it again also lets the Gen 5-7 Pokemon learn the TMs and tutor moves they can learn in Ultra Sun / Ultra Moon.");
  if (make == 14)
    return Tr("Your pack was made by an older version: make it again to add Mega Rayquaza (with the Mega Evolution rule, a Rayquaza that knows "
              "Dragon Ascent can Mega Evolve). It still works until then (the game puts the move tutor's lists right by itself).") + fix15;
  const std::string fix14 = std::string(" ") + Tr("Making it again also adds Mega Rayquaza.") + fix15;
  const std::string fix13 = std::string(" ") + Tr("Making it again also removes the noise heard on Gen 4 to 7 cries and makes Freeze-Dry hit Water Pokemon super effectively.") + fix14;
  if (make >= 12) return Tr("Your pack was made by an older version: make it again to remove the noise heard on the Gen 4 to 7 cries and to make Freeze-Dry hit Water Pokemon super effectively. It still works until then.") + fix14;
  const std::string also = (make < 11 ? std::string(" ") + Tr("Making it again also brings the Gen 7 rule set's own level-up lists.") : std::string()) + fix13;
  std::error_code ec;
  if (!std::filesystem::is_regular_file(folder / "mega" / "usum_mega.bin", ec))
    return Tr("Your pack was made by an older version: make it again for the Mega Evolution light show of the 3DS games and the real shiny "
              "looks (own colours, and own models for Emboar, Shiinotic and others). It still works until then.") + also;
  if (make < 10)
    return Tr("Your pack was made by an older version: make it again for the real shiny looks (own colours, and own models for Emboar, "
              "Shiinotic and others). It still works until then.") + also;
  return Tr("Your pack was made by an older version: make it again for the real shiny models (Emboar, Shiinotic and others whose shiny "
            "is not just other colours). It still works until then.") + also;
}
}

const std::vector<launcher::GameInfo::ExtraSource>& ExtraSources() {
  static const std::vector<launcher::GameInfo::ExtraSource> sources = [] {
    std::vector<launcher::GameInfo::ExtraSource> v;
    launcher::GameInfo::ExtraSource pbr;
    pbr.id = "pbr";
    pbr.name = "Pokemon Battle Revolution (USA or Europe)";
    pbr.gameIds = {"RPBE01", "RPBP01"};
    pbr.provides = Tr("Battle Revolution battle models and Gen 4 Pokemon");
    pbr.makeLabel = Tr("Make models and Gen 4 pack");
    pbr.how = Tr("The program pbr_models, which ships with the game, converts the Pokemon models on that disc into "
                 "extra assets (the folder extra_assets\\pbr in your data folder) made here on your PC; XD keeps its own "
                 "model for any Pokemon without one. The same Make also builds the Gen 4 pack (the folder extra_assets\\pbr_gen4: "
                 "the Diamond/Pearl Pokemon with their models, cries, faces, moves and stats) that the New Game choices "
                 "\"Gen 4 Pokemon\" and \"Gen 4 rules\" use. They are built in, not a mod.");
    pbr.needsPlainGameDisc = true;
    pbr.discSetting = "system.extra_disc.pbr";
    pbr.manifestId = xd::battle_models::kManifestId;
    pbr.switchSetting = xd::battle_models::kSetting;
    pbr.converterStem = "pbr_models";
    pbr.converterFolder = "pbr_models";
    pbr.converterOverrideEnv = "XD_PBR_MODELS_EXE";
    pbr.converterArguments = {"--pbr-disc", "{disc}", "--xd-disc", "{game_disc}", "--out", "{out}", "--gen4-pack", "{out2}"};
    pbr.updateReason = Tr("It was made by an older version of the converter. Made again, the models' attacks and faints play smoothly (they held a pose and then jumped: a fainted Pokemon got up again), they keep their walking and running animations for followers, and the eyes are sharper. It still works as it is; press Make to make it again.");
    pbr.secondFolder = "pbr_gen4";
    pbr.secondManifestFile = "gen4.json";
    pbr.secondManifestId = "battle-revolution-gen4";
    pbr.secondProvides = Tr("Gen 4 Pokemon");
    pbr.secondVersion = 2;
    pbr.secondRecipe = 8;
    pbr.secondRecipeReason = Tr("It was made by an older version of the converter. Made again, the Gen 4 Pokemon's attacks and faints play smoothly (they held a pose and then jumped). It still works as it is; press Make to make it again.");
    pbr.fieldClipsSince = "1.3.0";
    pbr.changesFile = "pbr_changes.json";
    pbr.updateBaseSeconds = 30; pbr.updatePerModelSeconds = 20;
#ifdef __ANDROID__
    pbr.changesLocator = [](const std::filesystem::path&) { return xd::BuiltinListsFolder() / "pbr_changes.json"; };
#endif
    pbr.tab = "models";
    pbr.tabOrder = 1;
    v.push_back(pbr);

    launcher::GameInfo::ExtraSource colo;
    colo.id = "colosseum";
    colo.name = "Pokemon Colosseum (USA or Europe)";
    colo.gameIds = {"GC6E01", "GC6P01"};
    colo.provides = Tr("Colosseum characters");
    colo.makeLabel = Tr("Make characters");
    colo.how = Tr("The program colo_models, which ships with the game, converts the trainer models on that disc (Wes, Rui and the other "
               "Colosseum characters) into XD's model format, in the folder extra_assets\\colosseum in your data folder. Only the "
               "Colosseum disc is needed. Nothing in the game uses them on their own yet: they are the characters the online "
               "battle's trainer card can pick from.");
    colo.discSetting = "system.extra_disc.colosseum";
    colo.manifestId = "colosseum-characters";
    colo.modelsFolder = "models";
    colo.contentsFile = "characters.json";
    colo.needsGameDisc = false;
    colo.converterStem = "colo_models";
    colo.converterFolder = "pbr_models";
    colo.converterOverrideEnv = "XD_COLO_MODELS_EXE";
    colo.converterArguments = {"--disc", "{disc}", "--xd-disc", "{game_disc}", "--out", "{out}"};
    colo.tab = "models";
    colo.tabOrder = 2;
    v.push_back(colo);
    launcher::GameInfo::ExtraSource languages;
    languages.id = xd::languages::kFolderName;
    languages.name = "Pokemon XD (European, PAL)";
    languages.gameIds = {xd::languages::kPalGameId};
    languages.provides = Tr("Languages (from the European disc)");
    languages.makeLabel = Tr("Make the language pack");
    languages.how = Tr("The program xd_languages, which ships with the game, copies the German, French, Italian and Spanish texts, "
                       "menus and pictures from that disc into the folder extra_assets\\languages in your data folder; "
                       "the game itself stays the USA game and only its text and pictures change. Your USA copy (the Disc page) "
                       "is needed too: the game's code comes from it.");
    languages.discSetting = "system.extra_disc.languages";
    languages.manifestId = xd::languages::kManifestId;
    languages.converterStem = "xd_languages";
    languages.converterFolder = "xd_languages";
    languages.converterOverrideEnv = "XD_LANGUAGES_EXE";
    languages.converterArguments = {"--pal-disc", "{disc}", "--xd-disc", "{game_disc}", "--out", "{out}"};
    languages.doneText = Tr("Choose the language on the Play bar (or in the game's SETTINGS): it applies the next time the game starts.");
    languages.tab = "languages";
    languages.tabOrder = 0;
    v.push_back(languages);
    launcher::GameInfo::ExtraSource japanese;
    japanese.id = xd::languages::kJpFolderName;
    japanese.name = "Pokemon XD (Japanese)";
    japanese.gameIds = {xd::languages::kJpGameId};
    japanese.provides = Tr("Japanese (from the Japanese disc)");
    japanese.makeLabel = Tr("Make the Japanese pack");
    japanese.how = Tr("The program xd_languages, which ships with the game, copies the Japanese texts, fonts and pictures with words "
                      "from that disc into the folder extra_assets\\languages_jp in your data folder; the game itself stays the USA "
                      "game and only its text and pictures change. Your USA copy (the Disc page) is needed too: the game's code comes "
                      "from it.");
    japanese.discSetting = "system.extra_disc.languages_jp";
    japanese.manifestId = xd::languages::kJpManifestId;
    japanese.versionArgument = "jp";
    japanese.converterStem = "xd_languages";
    japanese.converterFolder = "xd_languages";
    japanese.converterOverrideEnv = "XD_LANGUAGES_EXE";
    japanese.converterArguments = {"--jp-disc", "{disc}", "--xd-disc", "{game_disc}", "--out", "{out}"};
    japanese.doneText = Tr("Choose Japanese on the Play bar (or in the game's SETTINGS): it applies the next time the game starts.");
    japanese.tab = "languages";
    japanese.tabOrder = 1;
    v.push_back(japanese);
    launcher::GameInfo::ExtraSource usum;
    usum.id = xd::battle_models::kUsumLayerId;
    usum.name = "Pokemon Ultra Sun / Ultra Moon (3DS)";
    usum.gameIds = {"CTR-P-A2A", "CTR-P-A2B"};
    usum.dump = true;
    usum.needsPlainGameDisc = true;
    usum.identify = IdentifyN3dsDump;
    usum.provides = Tr("Ultra Sun / Ultra Moon models, Gen 4 and Gen 5-7 Pokemon");
    usum.makeLabel = Tr("Make models and Gen 4 + Gen 5-7 packs");
    usum.how = Tr("The program usum_models, which ships with the game, converts the Pokemon models in your own Ultra Sun or "
                  "Ultra Moon dump into XD's model format, in the folder extra_assets\\usum in your data folder. The dump must be a "
                  "decrypted copy: a cartridge dump (.3ds or .cci) or a digital copy (.cia). An encrypted copy, an update or DLC .cia, or a folder can't be used. Your "
                  "XD disc (the Disc page) is needed too: it says which models XD has. The models and the Gen 4 pack take about ten minutes; "
                  "the Gen 5, 6 and 7 Pokemon (models, forms, moves, abilities, cries, faces and Pokedex pictures) take much longer, but they are "
                  "made in the background: you can keep using the launcher or play meanwhile. "
                  "Afterwards pick \"Models: Ultra Sun / Ultra Moon\" or the Gen 4 / Gen 5-7 choices in a New Game's setup.");
    usum.discSetting = "system.extra_disc.usum";
    usum.manifestId = "ultra-sun-moon-models";
    usum.converterStem = "usum_models_cpp";
    usum.converterFolder = "usum_models";
    usum.converterOverrideEnv = "XD_USUM_MODELS_EXE";
    usum.converterArguments = {"--rom", "{disc}", "--xd-disc", "{game_disc}", "--out", "{out}", "--gen4-pack", "{out2}",
                               "--gen57-pack", "{out3}", "--xd-exe", "{game_program}", "--data-folder", "{data}"};
    usum.secondFolder = "usum_gen4";
    usum.secondManifestFile = "gen4.json";
    usum.secondManifestId = "usum-gen4";
    usum.secondProvides = Tr("Gen 4 Pokemon");
    usum.secondVersion = 2;
    usum.secondRecipe = 5;
    usum.secondRecipeReason = Tr("It was made by an older version of the converter. It still works as it is (the game puts the move tutor's lists right by itself; a copy from before 0.8.6 has noise on the cries from the 3DS games). Press Make to make it again.");
    usum.thirdFolder = "usum_gen57";
    usum.thirdManifestFile = "gen57.json";
    usum.thirdManifestId = "ultra-sun-moon-gen57";
    usum.thirdProvides = Tr("Gen 5-7 Pokemon");
    usum.thirdVersion = 1;
    usum.thirdRecipe = kGen57Make;
    usum.thirdRecipeWhy = [](const std::filesystem::path& assets) { return Gen57RemakeWhy(assets / "usum_gen57"); };
    usum.thirdRecipeReason = Tr("It was made by an older version of the converter. It still works (the Gen 7 level-up moves then come from the built-in table, the same lists); press Make to make it again.");
    usum.fieldClipsSince = "0.2.11";
    usum.updateReason = std::string(Tr("It was made by an older version of the converter. Made again, Ho-Oh and Articuno stay at their places in battle (not high up in the sky), shiny Gen 4 Pokemon such as Gible, Shinx and Lucario wear their real shiny colours (their own shiny models), Kyogre, Zygarde and Golett / Golurk look right (no dark bands or white patches, Primal Kyogre's own colour), Metagross has its eyes, Cutiefly's face picture shows its head and not only its wings, and the Gen 5-7 Pokemon can learn the TMs and tutor moves they can learn in Ultra Sun / Ultra Moon (also on Pokemon XG). It still works as it is; press Make to make it again.")) + " " + Tr("Also, Pansage, Pansear and a few other Gen 5-7 Pokemon blink with a properly closed eye, and the East Sea Shellos and Gastrodon show their own face.") + " " + Tr("Also, every form has its own face picture (the Alolan forms, the East Sea Shellos and Gastrodon, Rotom's forms ...), and Aegislash's Blade Forme, Mimikyu's Busted Form, Minior's Core and Zygarde's Complete Forme show their own models in battle.") + " " + Tr("Also, Ultra Sun / Ultra Moon models no longer have limbs that flip or twitch, folded bird wings stay hidden, and meshes a move switches on and off (such as Torchic's mouth) follow the move.") + " " + Tr("Also, the flames of Alolan Marowak, Mega Charizard and Mega Blaziken look like flames again (see-through, with their own shape) and no longer like flat orange sheets.");
    usum.thirdWarning = Tr("There are a lot of assets to unpack and convert for the Gen 5, 6 and 7 Pokemon. This may take a while "
                           "(often 45 minutes to 1.5 hours, longer on slower PCs). You can keep using the launcher or play while it works; "
                           "the launcher stays open until it is done. If you close it, it continues where it stopped next time.");
    usum.thirdCheck = [](const std::filesystem::path& assets) -> std::pair<int, std::string> {
      switch (xd::packmatch::CheckGen57(assets)) {
        case xd::packmatch::Problem::LegacyOtherGen4:
          return {1, Tr("These Gen 5-7 files were made together with the Gen 4 files of the Ultra Sun / Ultra Moon dump, so the game uses those "
                        "Gen 4 files whenever Gen 5-7 Pokemon are on. They still work; make them again to use the Battle Revolution Gen 4 files "
                        "with them too.")};
        case xd::packmatch::Problem::LegacyGen4Gone:
          return {2, Tr("These Gen 5-7 files were made together with Gen 4 files that are not installed any more, so the game will not use "
                        "them. Make the Ultra Sun / Ultra Moon files again.")};
        case xd::packmatch::Problem::TocDiffers:
        case xd::packmatch::Problem::TooManyCries:
          return {2, Tr("These Gen 5-7 files do not fit the Gen 4 files that are installed now, so the game will not use them. Make the "
                        "Ultra Sun / Ultra Moon files again.")};
        default: break;
      }
      return {0, std::string()};
    };
    usum.doneText = Tr("Pick \"Models: Ultra Sun / Ultra Moon\" in the New Game setup to play with them.");
#ifdef __ANDROID__
    for (std::string& a : usum.converterArguments) if (a == "{game_program}") a = "android:draw";
    usum.thirdWarning = Tr("This is a lot to convert for the Gen 5, 6 and 7 Pokemon: on a phone it takes a long while (often two hours or more). "
                           "Keep the phone charging. A notification shows the progress and keeps it going with the screen off; now and then "
                           "the game's own screen opens for a minute to draw the faces and pictures. Play is not possible while it works. Cancel "
                           "pauses it: what is made so far is kept and Continue goes on.");
    usum.how = Tr("The converter built into this app turns the Pokemon models in your own Ultra Sun or Ultra Moon dump into XD's model format "
                  "(the folder extra_assets/usum), makes the Gen 4 pack and the Gen 5-7 pack from it (models, forms, moves, abilities, cries, faces and "
                  "Pokedex pictures). The dump must be decrypted: a cartridge dump (.3ds or .cci) or a digital copy (.cia). It is read where it is "
                  "(not copied). Your XD disc (the Disc page) is needed too. The first part takes minutes, the Gen 5-7 pack much longer.");
#endif
    usum.changesFile = "usum_changes.json";
    usum.updateBaseSeconds = 120; usum.updatePerModelSeconds = 60;
#ifdef __ANDROID__
    usum.changesLocator = [](const std::filesystem::path&) { return xd::BuiltinListsFolder() / "usum_changes.json"; };
#endif
    usum.tab = "models";
    usum.tabOrder = 0;
    v.push_back(usum);
    return v;
  }();
  return sources;
}

}
