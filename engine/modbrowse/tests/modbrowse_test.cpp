#include <modbrowse.h>

#include <update.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace mb = engine::modbrowse;
namespace gb = engine::modbrowse::gamebanana;

namespace {

bool sOk = true;
void check(bool cond, const std::string& what) {
  std::printf("%s %s\n", cond ? "ok  " : "FAIL", what.c_str());
  sOk &= cond;
}

const char* kIndex = R"({
  "_aMetadata": {"_nRecordCount": 3, "_bIsComplete": true, "_nPerpage": 50},
  "_aRecords": [
    {"_idRow": 101, "_sModelName": "Mod", "_sName": "Brighter Phenac", "_sProfileUrl": "https:\/\/gamebanana.com\/mods\/101",
     "_tsDateAdded": 1795000000, "_tsDateModified": 1795100000, "_bHasFiles": true, "_nLikeCount": 7, "_nViewCount": 300,
     "_sVersion": "1.2", "_bHasContentRatings": false, "_sInitialVisibility": "show", "_bIsObsolete": false,
     "_aPreviewMedia": {"_aImages": [{"_sType": "screenshot", "_sBaseUrl": "https:\/\/images.gamebanana.com\/img\/ss\/mods",
        "_sFile": "a.jpg", "_sFile220": "220-90_a.jpg", "_sFile530": "530-90_a.jpg", "_sFile100": "100-90_a.jpg"}]},
     "_aSubmitter": {"_idRow": 5, "_sName": "Maker é"}, "_aRootCategory": {"_sName": "Texture packs"}},
    {"_idRow": 102, "_sModelName": "Mod", "_sName": "Rated one", "_tsDateAdded": 1795200000, "_tsDateModified": 1795200000,
     "_bHasContentRatings": true, "_sInitialVisibility": "warn", "_aSubmitter": {"_sName": "B"}},
    {"_idRow": 103, "_sModelName": "Wip", "_sName": "Not a mod"}
  ]
})";

const char* kProfile = R"({
  "_idRow": 101, "_sName": "Brighter Phenac", "_bIsPrivate": false, "_bIsTrashed": false, "_bIsWithheld": false,
  "_tsDateAdded": 1795000000, "_tsDateModified": 1795100000, "_sProfileUrl": "https:\/\/gamebanana.com\/mods\/101",
  "_sDescription": "Phenac City, brighter.", "_sText": "Line <b>one</b><br>Line &amp; two&nbsp;&lt;3<ul><li>a<\/li><li>b<\/li><\/ul>",
  "_sLicense": "Credit me", "_aLicenseChecklist": {"yes": ["Download and install this Mod"], "ask": [], "no": ["Sell it"]},
  "_aCredits": [{"_sGroupName": "Key Authors", "_aAuthors": [{"_sName": "Maker"}]}, {"_sGroupName": "Thanks", "_aAuthors": [{"_sName": "X", "_sRole": "help"}]}],
  "_nDownloadCount": 42, "_nLikeCount": 7, "_sVersion": "1.2", "_bIsObsolete": false,
  "_aSubmitter": {"_sName": "Maker"},
  "_aFiles": [
    {"_idRow": 9001, "_sFile": "pack.zip", "_nFilesize": 12345, "_tsDateAdded": 1795000000, "_sDownloadUrl": "https:\/\/gamebanana.com\/dl\/9001",
     "_sMd5Checksum": "ABCDEF", "_sAnalysisResult": "ok", "_sAvResult": "clean", "_bIsArchived": false},
    {"_idRow": 9002, "_sFile": "save.zip", "_nFilesize": 100, "_tsDateAdded": 1795000000, "_sDownloadUrl": "https:\/\/gamebanana.com\/dl\/9002",
     "_sMd5Checksum": "00", "_sAnalysisResult": "ok", "_sAvResult": "clean"},
    {"_idRow": 9003, "_sFile": "tool.zip", "_nFilesize": 100, "_tsDateAdded": 1795000000, "_sDownloadUrl": "https:\/\/gamebanana.com\/dl\/9003",
     "_sMd5Checksum": "00", "_sAnalysisResult": "ok", "_sAvResult": "clean", "_aAnalysisWarnings": {"contains_exe": ["a.exe"]}},
    {"_idRow": 9004, "_sFile": "pack.7z", "_nFilesize": 100, "_tsDateAdded": 1795000000, "_sDownloadUrl": "https:\/\/gamebanana.com\/dl\/9004",
     "_sMd5Checksum": "00", "_sAnalysisResult": "ok", "_sAvResult": "clean"}
  ]
})";

mb::FileEntry withContents(std::vector<std::string> names, const std::string& file = "x.zip") {
  mb::FileEntry f;
  f.name = file;
  f.contentsKnown = true;
  f.contents = std::move(names);
  mb::ClassifyContents(f);
  return f;
}

void testParse() {
  std::vector<mb::ModEntry> mods;
  bool complete = false;
  std::string error;
  check(gb::ParseIndex(kIndex, mods, complete, error) && complete, "index: read (" + error + ")");
  check(mods.size() == 2, "index: two mods (the non-mod record is skipped)");
  if (mods.size() < 2) return;
  check(mods[0].id == 101 && mods[0].name == "Brighter Phenac" && mods[0].author == "Maker \xC3\xA9" && mods[0].likes == 7 &&
            mods[0].category == "Texture packs" && mods[0].version == "1.2",
        "index: fields (names, author with \\u escape, likes, category)");
  check(mods[0].pictures.size() == 1 && mods[0].pictures[0].small == "https://images.gamebanana.com/img/ss/mods/220-90_a.jpg" &&
            mods[0].pictures[0].large == "https://images.gamebanana.com/img/ss/mods/530-90_a.jpg",
        "index: picture addresses (220 and 530 pixel copies)");
  check(!mods[0].rated && mods[1].rated, "index: content ratings (\"warn\" counts as rated)");
  check(gb::ParseProfile(kProfile, mods[0], error), "profile: read (" + error + ")");
  const mb::ModEntry& m = mods[0];
  check(m.detailed && m.summary == "Phenac City, brighter." && m.downloads == 42, "profile: summary, downloads");
  check(m.text == "Line one\nLine & two <3\n- a\n- b", "profile: description as plain text (got \"" + m.text + "\")");
  check(m.allowYes.size() == 1 && m.allowNo.size() == 1 && m.allowAsk.empty(), "profile: licence checklist");
  check(m.credits.size() == 2 && m.credits[0] == "Key Authors: Maker" && m.credits[1] == "Thanks: X (help)", "profile: credits");
  check(m.files.size() == 4 && m.files[0].md5 == "abcdef" && m.files[0].size == 12345 && m.files[2].warnings.size() == 1,
        "profile: files (md5 lower case, sizes, warnings)");
  mb::ModEntry other;
  other.id = 555;
  check(!gb::ParseProfile(kProfile, other, error), "profile: another mod's profile is refused");
  check(!gb::ParseIndex("not json", mods, complete, error) && !error.empty(), "index: broken text is refused");
  check(gb::IndexUrl(gb::kApi, 8519, 2) == "https://gamebanana.com/apiv11/Mod/Index?_nPerpage=50&_nPage=2&_aFilters%5BGeneric_Game%5D=8519",
        "index address");
  check(gb::FileListUrl(gb::kApi, 7) == "https://gamebanana.com/apiv11/File/7/RawFileList", "file list address");
}

void testClassify() {
  check(mb::ParseFileList("a/b.png\r\nc\\d.json\n\nfolder/\n./x.txt").size() == 3, "file list: lines, backslashes, folders dropped");
  {
    const mb::FileEntry f = withContents({"MyMod/mod.json", "MyMod/data/pokemon.json", "MyMod/scripts/main.luau", "MyMod/README.md"});
    check(f.verdict == mb::Verdict::PortMod && f.kinds == (mb::kDataMod | mb::kScriptMod), "a port mod in a folder: data + scripts");
  }
  {
    const mb::FileEntry f = withContents({"mod.json", "rooms/garden/room.json", "fsys/pkx_rinto_0101.fsys/#0.bin", "textures/a.png"});
    check(f.verdict == mb::Verdict::PortMod && f.kinds == (mb::kMaps | mb::kModels | mb::kTexturePack), "a port mod at the top: maps, models, textures");
  }
  {
    const mb::FileEntry f = withContents({"mod.json", "files/common.fsys"});
    check(f.verdict == mb::Verdict::PortMod && f.kinds == mb::kOtherMod, "a port mod that replaces a disc file: Mod");
  }
  {
    const mb::FileEntry f = withContents({"GXXE01/tex1_64x64_abc_5.png", "GXXE01/tex1_32x32_def_5.dds", "preview.jpg"});
    check(f.verdict == mb::Verdict::TexturePack && f.pictures == 2 && f.kinds == mb::kTexturePack, "a Dolphin texture pack (screenshot ignored)");
  }
  check(withContents({"My save/01-GXXE-PokemonXD.gci"}).verdict == mb::Verdict::NotForPort, "a .gci save: not for the port");
  check(withContents({"riivolution/xd.xml", "xd/common.fsys"}).verdict == mb::Verdict::NotForPort, "a Riivolution patch: not for the port");
  check(withContents({"hack.xdelta"}).verdict == mb::Verdict::NotForPort, "a disc patch: not for the port");
  check(withContents({"GXXE01.ini"}).verdict == mb::Verdict::NotForPort, "a Dolphin cheat list: not for the port");
  check(withContents({"screenshot.png"}).verdict == mb::Verdict::NotForPort, "only a screenshot: not for the port");
  check(withContents({"files/common.fsys", "sys/main.dol"}).verdict == mb::Verdict::NotForPort, "emulator-style replaced disc files: not for the port");
  check(withContents({"tex1_1x1_a_1.png", "setup.exe"}).verdict == mb::Verdict::Unsafe, "a program inside: unsafe");
  check(withContents({"mod.json", "data/a.json", "inner.zip"}).verdict == mb::Verdict::NotForPort, "a mod with an archive inside: refused");
  check(withContents({"A/mod.json", "B/data/x.json"}).verdict == mb::Verdict::NotForPort, "a mod.json with files outside its folder: refused");
  check(withContents({"a/b/mod.json", "a/b/data/x.json"}).verdict == mb::Verdict::NotForPort, "a mod.json two folders down: not found");
  check(withContents({"mod.json", "save.gci"}).verdict == mb::Verdict::NotForPort, "a mod with a save inside: refused");
}

void testJudge() {
  std::vector<mb::ModEntry> mods;
  bool complete = false;
  std::string error;
  gb::ParseIndex(kIndex, mods, complete, error);
  gb::ParseProfile(kProfile, mods[0], error);
  mb::ModEntry& m = mods[0];
  m.files[0].contentsKnown = true;
  m.files[0].contents = {"Pack/tex1_8x8_a_1.png"};
  m.files[1].contentsKnown = true;
  m.files[1].contents = {"x.gci"};
  m.files[2].contentsKnown = true;
  m.files[2].contents = {"tex1_8x8_a_1.png"};
  m.files[3].contentsKnown = true;
  m.files[3].contents = {"tex1_8x8_a_1.png"};
  mb::JudgeRules rules;
  mb::Judge(m, rules);
  check(m.judged && m.listed && m.kinds == mb::kTexturePack, "judge: a mod with one usable file is listed");
  check(m.files[0].verdict == mb::Verdict::TexturePack, "judge: the zip pack is usable");
  check(m.files[1].verdict == mb::Verdict::NotForPort, "judge: the save is not");
  check(m.files[2].verdict == mb::Verdict::Unsafe && m.files[2].why.find("program") != std::string::npos, "judge: GameBanana's contains_exe = unsafe");
  check(m.files[3].verdict == mb::Verdict::NotForPort && m.files[3].why.find(".zip") != std::string::npos, "judge: a .7z is offered on the site only");
  m.files[0].avResult = "infected";
  mb::Judge(m, rules);
  check(m.files[0].verdict == mb::Verdict::Unsafe && !m.listed && m.hiddenWhy == "no file for the port", "judge: a failed virus scan hides it");
  m.files[0].avResult = "clean";
  rules.portSince = mb::kPortPublicSince;
  m.files[0].added = mb::kPortPublicSince - 10;
  mb::Judge(m, rules);
  check(m.files[0].verdict == mb::Verdict::NotForPort && !m.listed, "judge: a file from before the port was public is left out");
  m.files[0].added = mb::kPortPublicSince + 10;
  mb::Judge(m, rules);
  check(m.listed, "judge: ... and one from after it is in");
  mb::BlockList block;
  block.files[9001] = "malware found";
  rules.block = &block;
  mb::Judge(m, rules);
  check(!m.listed && m.files[0].verdict == mb::Verdict::Unsafe && m.files[0].blockReason == "malware found",
        "judge: a blocked file is never usable");
  block.files.clear();
  block.mods[101] = "bad";
  mb::Judge(m, rules);
  check(!m.listed && m.hiddenWhy.find("block list") != std::string::npos, "judge: a blocked mod is hidden");
  block.mods.clear();
  m.withheld = true;
  mb::Judge(m, rules);
  check(!m.listed, "judge: a withheld mod is hidden");
  m.withheld = false;
  m.obsolete = true;
  mb::Judge(m, rules);
  check(!m.listed, "judge: an obsolete mod is hidden");
  m.obsolete = false;
  m.files[0].contentsKnown = false;
  mb::Judge(m, rules);
  check(!m.judged && !m.listed && m.hiddenWhy.empty(), "judge: contents not known yet: waits (not listed, not hidden for good)");
}

const uint8_t kSeed[32] = {9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32};

std::string signedFile(const std::string& manifest, std::string& pub) {
  uint8_t sig[64], key[32];
  engine::update::SignEd25519(kSeed, std::string(engine::update::kSignedPrefix) + manifest, sig, key);
  pub = engine::update::HexEncode(key, 32);
  return "{\n  \"signature\": \"" + engine::update::HexEncode(sig, 64) + "\",\n  \"manifest\": " + manifest + "\n}\n";
}

void testBlockList() {
  const std::string base = "{\"format\": 1, \"product\": \"pokemon-xd-pc\", \"version\": \"0.9.0\", \"date\": \"2026-12-01\", \"notes\": \"n\", "
                           "\"url\": \"https://example.com/a.zip\", \"size\": 1, \"sha256\": \"" + std::string(64, 'a') + "\"";
  std::string pub, error;
  mb::BlockList b;
  const std::string plain = signedFile(base + "}", pub);
  check(mb::ReadBlockList(plain, pub, "pokemon-xd-pc", b, error) && b.known && b.files.empty() && b.section == 0,
        "block list: an update file without one: genuine, nothing blocked (" + error + ")");
  const std::string with = signedFile(base + ", \"mod_browser\": {\"gamebanana_game\": 23456, \"blocked\": [{\"file\": 77, \"reason\": \"malware\"}, "
                                             "{\"mod\": 88}, "
                                             "{\"package\": \"Evil-Pack\", \"reason\": \"bad\"}, {\"version\": \"Evil-Pack-1.0.0\"}], \"thunderstore_community\": \"pc-port\"}}",
                                      pub);
  check(mb::ReadBlockList(with, pub, "pokemon-xd-pc", b, error) && b.section == 23456 && b.thunderstoreCommunity == "pc-port" && b.PackageReason("evil-PACK") != nullptr && b.VersionReason("Evil-Pack-1.0.0") != nullptr && b.FileReason(77) != nullptr &&
            *b.FileReason(77) == "malware" && b.ModReason(88) != nullptr && b.ModReason(77) == nullptr,
        "block list: section, blocked file with reason, blocked mod");
  std::string tampered = with;
  tampered.replace(tampered.find("\"file\": 77"), 10, "\"file\": 78");
  check(!mb::ReadBlockList(tampered, pub, "pokemon-xd-pc", b, error) && !b.known, "block list: a changed list fails the signature");
  check(!mb::ReadBlockList(with, std::string(64, '1'), "pokemon-xd-pc", b, error), "block list: another key is refused");
  check(!mb::ReadBlockList(with, pub, "other-product", b, error), "block list: another product is refused");
}

void testFilter() {
  std::vector<mb::ModEntry> mods(4);
  const char* names[] = {"Zeta textures", "Alpha randomizer", "Hidden", "Beta rooms"};
  for (size_t i = 0; i < mods.size(); i++) {
    mods[i].name = names[i];
    mods[i].listed = i != 2;
    mods[i].added = static_cast<int64_t>(100 + i);
    mods[i].downloads = 10 * (4 - i);
  }
  mods[0].kinds = mb::kTexturePack;
  mods[1].kinds = mb::kDataMod | mb::kScriptMod;
  mods[3].kinds = mb::kMaps;
  mods[1].summary = "Shuffles the wild Pokemon";
  check(mb::Filter(mods, "", 0, mb::Sort::Newest) == std::vector<size_t>{3, 1, 0}, "filter: listed only, newest first");
  check(mb::Filter(mods, "", 0, mb::Sort::Name) == std::vector<size_t>{1, 3, 0}, "filter: by name");
  check(mb::Filter(mods, "", 0, mb::Sort::Downloads) == std::vector<size_t>{0, 1, 3}, "filter: most downloaded");
  check(mb::Filter(mods, "", mb::kScriptMod, mb::Sort::Newest) == std::vector<size_t>{1}, "filter: by kind");
  check(mb::Filter(mods, "WILD shuffles", 0, mb::Sort::Newest) == std::vector<size_t>{1}, "search: all words, any case, in the summary");
  check(mb::Filter(mods, "maps", 0, mb::Sort::Newest) == std::vector<size_t>{3}, "search: kind names count");
  check(mb::Filter(mods, "nothing", 0, mb::Sort::Newest).empty(), "search: no match");
}

void testOrigins(const fs::path& tmp) {
  std::vector<mb::Origin> list;
  mb::Origin a;
  a.localId = "brighter-phenac";
  a.mod = 101;
  a.file = 9001;
  a.md5 = "abc";
  a.name = "Brighter \"Phenac\"";
  a.fileAdded = 1795000000;
  a.installedAt = 5;
  mb::PutOrigin(list, a);
  mb::Origin p = a;
  p.localId = "Pack";
  p.pack = true;
  mb::PutOrigin(list, p);
  a.file = 9005;
  mb::PutOrigin(list, a);
  const fs::path file = tmp / "installed.json";
  check(mb::SaveOrigins(file, list), "origins: saved");
  const std::vector<mb::Origin> back = mb::LoadOrigins(file);
  check(back.size() == 2 && mb::OriginOfLocal(back, "BRIGHTER-PHENAC", false) != nullptr &&
            mb::OriginOfLocal(back, "brighter-phenac", false)->file == 9005 && mb::OriginOfLocal(back, "brighter-phenac", false)->name == a.name &&
            mb::OriginOfLocal(back, "pack", true) != nullptr && mb::OriginOfLocal(back, "pack", false) == nullptr,
        "origins: read back (quotes kept, mods and packs apart)");
  check(mb::LoadOrigins(tmp / "none.json").empty(), "origins: no file = none");
  mb::ModEntry m;
  m.id = 101;
  mb::FileEntry f1, f2, f3;
  f1.id = 9001; f1.added = 100; f1.verdict = mb::Verdict::PortMod;
  f2.id = 9002; f2.added = 200; f2.verdict = mb::Verdict::PortMod;
  f3.id = 9003; f3.added = 300; f3.verdict = mb::Verdict::TexturePack;
  m.files = {f1, f2, f3};
  mb::Origin o;
  o.mod = 101; o.file = 9001; o.fileAdded = 100;
  check(mb::NewerFile(m, o) != nullptr && mb::NewerFile(m, o)->id == 9002, "update: the newer port-mod file (the pack is not one)");
  o.file = 9002; o.fileAdded = 200;
  check(mb::NewerFile(m, o) == nullptr, "update: none when the newest is installed");
  o.file = 9999; o.fileAdded = 400;
  check(mb::NewerFile(m, o) != nullptr && mb::NewerFile(m, o)->id == 9002, "update: the installed file is gone: the newest usable one");
  o.pack = true;
  o.file = 9003; o.fileAdded = 300;
  check(mb::NewerFile(m, o) == nullptr, "update: packs compare with packs");
}

void testHelpers(const fs::path& tmp) {
  check(mb::Md5Hex("", 0) == "d41d8cd98f00b204e9800998ecf8427e", "md5 of nothing");
  check(mb::Md5Hex("The quick brown fox jumps over the lazy dog", 43) == "9e107d9d372bb6826bd81d3542a419d6", "md5 of the fox");
  std::string big(1000000, 'a');
  check(mb::Md5Hex(big.data(), big.size()) == "7707d6ae4e027c70eea2a935c2296f21", "md5 of a million a's");
  std::ofstream(tmp / "f.bin", std::ios::binary) << big;
  std::string hex, error;
  check(mb::Md5File(tmp / "f.bin", hex, error) && hex == "7707d6ae4e027c70eea2a935c2296f21", "md5 of a file");
  check(mb::SiteUrlAllowed("https://gamebanana.com/dl/1", false) && mb::SiteUrlAllowed("https://images.gamebanana.com/a.jpg", false) &&
            mb::SiteUrlAllowed("https://files.gamebanana.com/x", false),
        "addresses: GameBanana's (https)");
  check(!mb::SiteUrlAllowed("http://gamebanana.com/dl/1", false) && !mb::SiteUrlAllowed("https://gamebanana.com.evil.net/", false) &&
            !mb::SiteUrlAllowed("https://evil.net/gamebanana.com", false) && !mb::SiteUrlAllowed("https://x@gamebanana.com/", false) &&
            !mb::SiteUrlAllowed("https://gamebanana.com:8080/", false) && !mb::SiteUrlAllowed("http://127.0.0.1:5/", false),
        "addresses: others refused");
  check(mb::SiteUrlAllowed("http://127.0.0.1:5000/x", true), "addresses: a local test site when allowed");
  check(mb::Ago(1000, 1000 + 3 * 86400) == "3 days ago" && mb::Ago(1000, 1030) == "just now" && mb::Ago(0, 5).empty(), "ago");
  check(mb::SizeText(1536) == "2 KB" && mb::SizeText(5 * 1048576 + 1048576 / 2) == "5.5 MB", "sizes");
  check(mb::CacheName("https://a/b.jpg", ".jpg").size() == 36 && mb::CacheName("k", "../x").find("..") == std::string::npos, "cache names");
  check(mb::PlainText("<p>a</p><p>b</p><script>x</script>  c &#233;") == "a\n\nb\n\nc \xC3\xA9" || mb::PlainText("<p>a</p><p>b</p><script>x</script>  c &#233;") == "a\nb\nc \xC3\xA9",
        "plain text: paragraphs, scripts out, numbered entities (got \"" + mb::PlainText("<p>a</p><p>b</p><script>x</script>  c &#233;") + "\")");
  check(mb::KindsText(mb::kDataMod | mb::kMaps) == "Data mod, Maps", "kind names");
}

const char* kThunderList = R"([
  {"name": "Battle_Tower", "full_name": "PortTeam-Battle_Tower", "owner": "PortTeam", "package_url": "https://thunderstore.io/c/pc-port/p/PortTeam/Battle_Tower/",
   "date_created": "2026-12-01T10:00:00.000000Z", "date_updated": "2026-12-05T10:30:00.123456Z", "uuid4": "a", "rating_score": 4,
   "is_pinned": false, "is_deprecated": false, "has_nsfw_content": false, "categories": ["Mods", "Maps"],
   "versions": [
     {"name": "Battle_Tower", "full_name": "PortTeam-Battle_Tower-1.1.0", "description": "Climb the tower.", "icon": "https://gcdn.thunderstore.io/live/repository/icons/PortTeam-Battle_Tower-1.1.0.png",
      "version_number": "1.1.0", "dependencies": [], "download_url": "https://thunderstore.io/package/download/PortTeam/Battle_Tower/1.1.0/",
      "downloads": 30, "date_created": "2026-12-05T10:30:00.123456Z", "website_url": "", "is_active": true, "uuid4": "v2", "file_size": 38000},
     {"name": "Battle_Tower", "full_name": "PortTeam-Battle_Tower-1.0.0", "description": "Climb.", "icon": "https://gcdn.thunderstore.io/x.png",
      "version_number": "1.0.0", "dependencies": [], "download_url": "https://thunderstore.io/package/download/PortTeam/Battle_Tower/1.0.0/",
      "downloads": 12, "date_created": "2026-12-01T10:00:00.000000Z", "website_url": "", "is_active": true, "uuid4": "v1", "file_size": 37000}]},
  {"name": "Old_Thing", "full_name": "Someone-Old_Thing", "owner": "Someone", "date_created": "2026-12-01T10:00:00Z", "date_updated": "2026-12-01T10:00:00Z",
   "is_deprecated": true, "has_nsfw_content": true, "categories": [],
   "versions": [{"full_name": "Someone-Old_Thing-0.1.0", "version_number": "0.1.0", "download_url": "https://thunderstore.io/package/download/Someone/Old_Thing/0.1.0/", "downloads": 1}]},
  {"name": "Blocked_Pack", "full_name": "Evil-Blocked_Pack", "owner": "Evil", "date_created": "2026-12-02T10:00:00Z", "date_updated": "2026-12-02T10:00:00Z",
   "versions": [{"full_name": "Evil-Blocked_Pack-1.0.0", "version_number": "1.0.0", "download_url": "https://thunderstore.io/package/download/Evil/Blocked_Pack/1.0.0/", "file_size": 5}]}
])";

void testThunderstore() {
  namespace ts = mb::thunderstore;
  check(ts::ValidCommunity("pokemon-xd-pc-port") && !ts::ValidCommunity("") && !ts::ValidCommunity("a/b") && !ts::ValidCommunity("a b") && !ts::ValidCommunity("a..b"),
        "thunderstore: community slugs");
  check(ts::ListUrl("https://thunderstore.io", "pc-port") == "https://thunderstore.io/c/pc-port/api/v1/package/", "thunderstore: list address");
  check(ts::ParseTime("1970-01-02T00:00:01Z") == 86401 && ts::ParseTime("2026-12-05T10:30:00.123456Z") == 1796466600 && ts::ParseTime("garbage") == 0, "thunderstore: dates");
  check(ts::ValidPackageName("Battle_Tower2") && !ts::ValidPackageName("battle-tower") && !ts::ValidPackageName("a b") && !ts::ValidPackageName(""), "thunderstore: package names");
  check(ts::ValidVersion("1.4.0") && !ts::ValidVersion("1.4") && !ts::ValidVersion("1.4.0.1") && !ts::ValidVersion("1.x.0") && !ts::ValidVersion("1..0"), "thunderstore: versions");
  check(ts::StableId("A-b") == ts::StableId("a-B") && ts::StableId("A-b") != ts::StableId("A-c") && ts::StableId("x") != 0, "thunderstore: stable numbers");
  std::vector<mb::ModEntry> mods;
  std::string error;
  check(ts::ParseList(kThunderList, mods, error) && mods.size() == 3, "thunderstore: list read (" + error + ")");
  if (mods.size() != 3) return;
  const mb::ModEntry& t = mods[0];
  check(t.source == "thunderstore" && t.key == "PortTeam-Battle_Tower" && t.name == "Battle Tower" && t.author == "PortTeam" && t.version == "1.1.0" && t.detailed,
        "thunderstore: names, version of the newest");
  check(t.downloads == 42 && t.likes == 4 && t.category == "Mods, Maps" && t.summary == "Climb the tower." && t.pictures.size() == 1 &&
            t.pictures[0].large.find("gcdn.thunderstore.io") != std::string::npos,
        "thunderstore: counts, categories, summary, icon");
  check(t.files.size() == 2 && !t.files[0].archived && t.files[1].archived && t.files[0].size == 38000 && t.files[0].name == "PortTeam-Battle_Tower-1.1.0.zip",
        "thunderstore: versions are files, older ones archived");
  check(mods[1].obsolete && mods[1].rated && mods[1].ratings.size() == 1 && mods[1].files[0].sizeUnknown, "thunderstore: deprecated, NSFW, no file size");
  mb::BlockList block;
  block.packages["evil-blocked_pack"] = "test: harms PCs";
  block.versions["portteam-battle_tower-1.0.0"] = "test: old version broken";
  mb::JudgeRules rules;
  rules.block = &block;
  for (mb::ModEntry& m : mods) mb::Judge(m, rules);
  check(mods[0].listed && mods[0].files[0].Usable() && (mods[0].kinds & mb::kOtherMod), "thunderstore: a package is listed as a port mod");
  check(!mods[1].listed && mods[1].hiddenWhy.find("obsolete") != std::string::npos, "thunderstore: a deprecated one is left out");
  check(!mods[2].listed && mods[2].hiddenWhy.find("block list") != std::string::npos && mods[2].files[0].verdict == mb::Verdict::Unsafe, "thunderstore: a blocked package is left out");
  check(mods[0].files[1].verdict == mb::Verdict::Unsafe && mods[0].files[1].blockReason == "test: old version broken", "thunderstore: a blocked version");
  mb::Origin o;
  o.localId = "battle-tower";
  o.source = "thunderstore";
  o.key = mods[0].key;
  o.mod = mods[0].id;
  o.file = mods[0].files[1].id;
  o.fileAdded = mods[0].files[1].added;
  const mb::FileEntry* newer = mb::NewerFile(mods[0], o);
  check(newer != nullptr && newer->version == "1.1.0", "thunderstore: the newest version is the update of an older install");
  o.file = mods[0].files[0].id;
  o.fileAdded = mods[0].files[0].added;
  check(mb::NewerFile(mods[0], o) == nullptr, "thunderstore: nothing newer when the newest is installed");
  const fs::path file = fs::temp_directory_path() / "modbrowse_ts_origins.json";
  check(mb::SaveOrigins(file, {o}) && mb::LoadOrigins(file).size() == 1 && mb::LoadOrigins(file)[0].key == "PortTeam-Battle_Tower" && mb::LoadOrigins(file)[0].source == "thunderstore",
        "thunderstore: origin kept with its key");
  std::error_code ec;
  fs::remove(file, ec);
  check(!ts::ParseList("{}", mods, error) && !ts::ParseList("[", mods, error), "thunderstore: not a list refused");
  check(mb::SiteUrlAllowed("https://thunderstore.io/c/x/api/v1/package/", false, mb::Site::Thunderstore) &&
            mb::SiteUrlAllowed("https://gcdn.thunderstore.io/live/a.png", false, mb::Site::Thunderstore) &&
            !mb::SiteUrlAllowed("https://gamebanana.com/x", false, mb::Site::Thunderstore) && !mb::SiteUrlAllowed("https://thunderstore.io/x", false) &&
            !mb::SiteUrlAllowed("https://thunderstore.io.evil.net/", false, mb::Site::Thunderstore) && !mb::SiteUrlAllowed("http://thunderstore.io/", false, mb::Site::Thunderstore),
        "thunderstore: each source reaches only its own site");
}

void testInstalledAnyWay() {
  mb::ModEntry ts;
  ts.source = "thunderstore";
  ts.key = "Port_Team-Safari_Zone";
  ts.name = "Safari Zone";
  ts.category = "Mods, Maps";
  mb::FileEntry f1, f2, old;
  f1.id = 1;
  f1.version = "1.2.0";
  f1.added = 300;
  f1.verdict = mb::Verdict::PortMod;
  f2.id = 2;
  f2.version = "1.1.0";
  f2.added = 200;
  f2.verdict = mb::Verdict::PortMod;
  old.id = 3;
  old.version = "9.0.0";
  old.added = 400;
  old.verdict = mb::Verdict::PortMod;
  old.archived = true;
  ts.files = {f2, f1, old};
  check(mb::Squash("Safari_Zone") == "safarizone" && mb::Squash("safari-zone") == "safarizone" && mb::Squash("Co-op: Player 2") == "coopplayer2",
        "installed: names squashed");
  mb::Installed in;
  in.id = "safari-zone";
  in.name = "Safari Zone";
  in.version = "1.1.0";
  in.folderName = "safari-zone";
  in.gameTag = "XD";
  check(mb::MatchInstalled(ts, in) == mb::Match::Name, "installed: by id / name (an unzipped xd_mod_pack zip)");
  in.storePackage = "Safari_Zone";
  check(mb::MatchInstalled(ts, in) == mb::Match::Package, "installed: by Thunderstore's own manifest.json (a store zip unzipped by hand)");
  in.storePackage = "Some_Other_Mod";
  check(mb::MatchInstalled(ts, in) == mb::Match::None, "installed: its own manifest.json names another package: not this one");
  in.storePackage.clear();
  in.folderName = "Port_Team-Safari_Zone";
  in.id = "zone-of-safari";
  in.name = "Zone";
  check(mb::MatchInstalled(ts, in) == mb::Match::Package, "installed: a mod manager's folder name Owner-Name");
  in.folderName = "elsewhere";
  check(mb::MatchInstalled(ts, in) == mb::Match::None, "installed: nothing in common: no match");
  in.id = "safari-zone";
  in.name = "Safari Zone";
  in.folderName = "safari-zone";
  mb::ModEntry xg = ts;
  xg.category = "Mods, XG";
  check(mb::StoreGame(xg) == "XG" && mb::StoreGame(ts).empty(), "installed: the store's game from its categories");
  check(mb::MatchInstalled(xg, in) == mb::Match::None, "installed: a store mod for XG is not an XD-only mod's update");
  in.gameTag = "XD + XG";
  check(mb::MatchInstalled(xg, in) == mb::Match::Name, "installed: ... but it is for a mod made for both");
  in.gameTag = "XD";
  mb::ModEntry gb;
  gb.name = "Safari Zone";
  gb.files = ts.files;
  check(mb::MatchInstalled(gb, in) == mb::Match::Name, "installed: GameBanana by name");
  gb.name = "SZ";
  check(mb::MatchInstalled(gb, in) == mb::Match::None, "installed: too short a name never matches");

  check(mb::NewestModFile(ts) != nullptr && mb::NewestModFile(ts)->id == 1, "installed: the newest usable file (archived ones left out)");
  mb::StoreStatus s = mb::Compare(ts, in, "0.9.3");
  check(s.standing == mb::Standing::UpdateAvailable && s.file != nullptr && s.file->id == 1 && s.storeVersion == "1.2.0", "status: older installed -> update available");
  in.version = "1.2";
  check(mb::Compare(ts, in, "0.9.3").standing == mb::Standing::UpToDate, "status: 1.2 = 1.2.0 -> up to date");
  in.version = "1.10.0";
  check(mb::Compare(ts, in, "0.9.3").standing == mb::Standing::NewerThanStore, "status: 1.10.0 > 1.2.0 -> newer than the store");
  in.version = "";
  check(mb::Compare(ts, in, "0.9.3").standing == mb::Standing::VersionUnknown, "status: no installed version -> unknown");
  in.version = "1.1.0";
  ts.text = "Needs Pokemon XD PC 0.9.5 or newer. A meadow.";
  check(mb::NeedsPortOf(ts) == "0.9.5", "needs port: read from the description");
  s = mb::Compare(ts, in, "0.9.3");
  check(s.standing == mb::Standing::UpdateNeedsPort && s.needsPort == "0.9.5", "status: an update for a newer port -> needs port 0.9.5");
  check(mb::Compare(ts, in, "0.9.5").standing == mb::Standing::UpdateAvailable, "status: ... available with that port");
  ts.summary = "Needs Pokemon XD PC 1.0.0.";
  check(mb::NeedsPortOf(ts) == "1.0.0", "needs port: the summary first, the sentence's dot left out");
  mb::ModEntry none = ts;
  none.files.clear();
  none.version.clear();
  check(mb::Compare(none, in, "0.9.3").standing == mb::Standing::VersionUnknown, "status: the store says no version -> unknown");
}

}

int main(int argc, char** argv) {
  const fs::path tmp = argc > 1 ? fs::path(argv[1]) : fs::temp_directory_path() / "modbrowse_test";
  std::error_code ec;
  fs::remove_all(tmp, ec);
  fs::create_directories(tmp);
  testParse();
  testClassify();
  testJudge();
  testBlockList();
  testFilter();
  testOrigins(tmp);
  testHelpers(tmp);
  testThunderstore();
  testInstalledAnyWay();
  fs::remove_all(tmp, ec);
  std::printf("%s\n", sOk ? "ALL OK" : "FAILED");
  return sOk ? 0 : 1;
}
