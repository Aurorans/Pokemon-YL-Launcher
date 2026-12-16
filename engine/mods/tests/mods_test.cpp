#include <gs_formats.h>
#include <mods.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace engine::mods;

namespace {

bool sOk = true;

void check(bool cond, const std::string& what) {
  std::printf("%s %s\n", cond ? "ok  " : "FAIL", what.c_str());
  sOk &= cond;
}

void write_file(const fs::path& p, const std::string& text) {
  fs::create_directories(p.parent_path());
  std::ofstream(p, std::ios::binary | std::ios::trunc) << text;
}

std::string read_file(const fs::path& p) {
  std::ifstream in(p, std::ios::binary);
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::vector<uint8_t> bytes(const std::string& s) { return std::vector<uint8_t>(s.begin(), s.end()); }

void put32(std::vector<uint8_t>& v, size_t at, uint32_t x) {
  if (v.size() < at + 4) v.resize(at + 4);
  v[at] = uint8_t(x >> 24), v[at + 1] = uint8_t(x >> 16), v[at + 2] = uint8_t(x >> 8), v[at + 3] = uint8_t(x);
}
uint32_t get32(const std::vector<uint8_t>& v, size_t at) {
  return uint32_t(v[at]) << 24 | uint32_t(v[at + 1]) << 16 | uint32_t(v[at + 2]) << 8 | v[at + 3];
}
size_t align32(size_t v) { return (v + 31) & ~size_t(31); }

struct FakeEntry {
  std::string name, fullName, data;
  bool packed;
};
std::vector<uint8_t> make_fsys(const std::vector<FakeEntry>& entries) {
  std::vector<uint8_t> a(0x60, 0);
  std::memcpy(a.data(), "FSYS", 4);
  put32(a, 0x0C, uint32_t(entries.size()));
  put32(a, 0x18, 0x40);
  put32(a, 0x40, 0x60);
  const size_t headers = align32(0x60 + 4 * entries.size());
  size_t names = headers + 0x70 * entries.size();
  a.resize(names, 0);
  std::vector<std::pair<uint32_t, uint32_t>> nameAt;
  for (const FakeEntry& e : entries) {
    const uint32_t n = uint32_t(a.size());
    a.insert(a.end(), e.name.begin(), e.name.end());
    a.push_back(0);
    uint32_t f = 0;
    if (!e.fullName.empty()) {
      f = uint32_t(a.size());
      a.insert(a.end(), e.fullName.begin(), e.fullName.end());
      a.push_back(0);
    }
    nameAt.emplace_back(n, f);
  }
  a.resize(align32(a.size()), 0);
  put32(a, 0x1C, uint32_t(a.size()));
  for (size_t i = 0; i < entries.size(); i++) {
    const FakeEntry& e = entries[i];
    std::vector<uint8_t> stored = bytes(e.data);
    if (e.packed) {
      uint32_t n = 0;
      uint8_t* p = Lzss_Pack(stored.data(), uint32_t(stored.size()), &n);
      stored.assign(p, p + n);
      std::free(p);
    }
    const size_t at = align32(a.size());
    a.resize(at, 0);
    a.insert(a.end(), stored.begin(), stored.end());
    const size_t h = headers + 0x70 * i;
    put32(a, 0x60 + 4 * i, uint32_t(h));
    put32(a, h + 0x00, uint32_t(0x100 + i) << 16);
    put32(a, h + 0x04, uint32_t(at));
    put32(a, h + 0x08, uint32_t(e.data.size()));
    put32(a, h + 0x0C, e.packed ? 0x80000000u : 0);
    put32(a, h + 0x14, uint32_t(stored.size()));
    put32(a, h + 0x1C, nameAt[i].second);
    put32(a, h + 0x24, nameAt[i].first);
  }
  a.resize(align32(a.size()) + 0x20, 0);
  std::memcpy(a.data() + a.size() - 4, "FSYS", 4);
  put32(a, 0x20, uint32_t(a.size()));
  return a;
}

std::string extract(const std::vector<uint8_t>& archive, const char* fullOrShortName, int index = -1) {
  FsysArchive f;
  if (!Fsys_Open(archive.data(), archive.size(), &f)) return "<not fsys>";
  if (index < 0) {
    for (uint32_t i = 0; i < f.count; i++) {
      FsysEntry e;
      if (Fsys_Entry(&f, i, &e) && (std::strcmp(e.fullName, fullOrShortName) == 0 || std::strcmp(e.name, fullOrShortName) == 0)) {
        index = int(i);
        break;
      }
    }
  }
  uint32_t n = 0;
  uint8_t* p = index >= 0 ? Fsys_Extract(&f, uint32_t(index), &n) : nullptr;
  if (p == nullptr) return "<missing>";
  std::string s(reinterpret_cast<char*>(p), n);
  std::free(p);
  return s;
}

bool lzss_round_trip(const std::vector<uint8_t>& data) {
  uint32_t packedSize = 0, unpackedSize = 0;
  uint8_t* packed = Lzss_Pack(data.data(), uint32_t(data.size()), &packedSize);
  if (packed == nullptr) return false;
  uint8_t* back = Lzss_Unpack(packed, packedSize, &unpackedSize);
  const bool ok = back != nullptr && unpackedSize == data.size() && std::memcmp(back, data.data(), data.size()) == 0 &&
                  get32(std::vector<uint8_t>(packed, packed + 16), 8) == packedSize;
  std::free(packed);
  std::free(back);
  return ok;
}

struct FakeDisc {
  std::map<std::string, std::vector<uint8_t>> files;
  DiscView View(const std::string& gameId = "TEST01") const {
    DiscView v;
    v.gameId = gameId;
    for (const auto& [path, data] : files) v.files.push_back(path);
    v.read = [this](const std::string& path, std::vector<uint8_t>& out) {
      auto it = files.find(path);
      if (it == files.end()) return false;
      out = it->second;
      return true;
    };
    return v;
  }
};

std::string manifest(const std::string& id, const std::string& extra = "", const std::string& game = "\"TEST01\"") {
  return "{\n  \"id\": \"" + id + "\",\n  \"name\": \"Mod " + id + "\",\n  \"version\": \"1.0\",\n  \"game\": " + game +
         (extra.empty() ? "" : ",\n  " + extra) + "\n}\n";
}

const Replacement* find(const LoadResult& r, const std::string& discPath) {
  for (const Replacement& f : r.files)
    if (f.discPath == discPath) return &f;
  return nullptr;
}

std::string contents(const Replacement* r) {
  if (r == nullptr) return "<none>";
  if (r->rebuilt) return std::string(r->data.begin(), r->data.end());
  return read_file(r->file);
}

bool has_message(const LoadResult& r, Message::Level level, const std::string& part) {
  for (const Message& m : r.messages)
    if (m.level == level && m.text.find(part) != std::string::npos) return true;
  return false;
}

void dump(const LoadResult& r) {
  for (const Message& m : r.messages) std::printf("      [%d] %s\n", int(m.level), m.text.c_str());
}

}

std::vector<uint8_t> junk_for_people() { return std::vector<uint8_t>(100, 7); }

std::vector<uint8_t> make_script(const std::vector<uint8_t>& code = {0x01, 0, 0, 0}, const std::vector<std::pair<uint32_t, uint32_t>>& people = {}) {
  std::vector<uint8_t> t(16, 0);
  std::memcpy(t.data(), "TCOD", 4);
  auto chunk = [&](const char* tag, uint32_t count, uint32_t u14, const std::vector<uint8_t>& payload) {
    const size_t at = t.size();
    t.resize(at + 0x20 + ((payload.size() + 15) & ~size_t(15)), 0);
    std::memcpy(t.data() + at, tag, 4);
    put32(t, at + 4, uint32_t(t.size() - at));
    put32(t, at + 0x10, count);
    put32(t, at + 0x14, u14);
    std::copy(payload.begin(), payload.end(), t.begin() + std::ptrdiff_t(at + 0x20));
  };
  std::vector<uint8_t> ftbl(8 + 5, 0);
  put32(ftbl, 4, 0x28);
  std::memcpy(ftbl.data() + 8, "main", 4);
  chunk("FTBL", 1, 0x28, ftbl);
  chunk("HEAD", 1, 0, std::vector<uint8_t>(8, 0));
  chunk("CODE", 1, uint32_t(code.size() / 4), code);
  chunk("GVAR", 0, 8, {});
  chunk("STRG", 1, 0, std::vector<uint8_t>{'h', 'i', 0});
  chunk("VECT", 0, 12, {});
  std::vector<uint8_t> giri(people.size() * 8, 0);
  for (size_t i = 0; i < people.size(); i++) put32(giri, i * 8, people[i].first), put32(giri, i * 8 + 4, people[i].second);
  chunk("GIRI", uint32_t(people.size()), 0, giri);
  chunk("ARRY", 0, 0, std::vector<uint8_t>(4, 0));
  put32(t, 4, uint32_t(t.size()));
  return t;
}

int main(int argc, char** argv) {
  const fs::path root = argc >= 2 ? fs::path(argv[1]) : fs::temp_directory_path() / "xd_mods_test";
  std::error_code ec;
  fs::remove_all(root, ec);
  fs::create_directories(root);

  {
    std::vector<uint8_t> random(20000), runs(70000, 'a'), text;
    uint32_t seed = 12345;
    for (auto& b : random) b = uint8_t((seed = seed * 1103515245 + 12345) >> 16);
    for (size_t i = 0; i < runs.size(); i += 7) runs[i] = uint8_t(i / 5000);
    for (int i = 0; i < 3000; i++) text.insert(text.end(), {'P', 'o', 'k', 'e', uint8_t('0' + i % 10), ' '});
    std::vector<uint8_t> far(10000);
    for (size_t i = 0; i < far.size(); i++) far[i] = uint8_t(i % 4095 < 20 ? i % 4095 : (i * 31) & 0xFF);
    check(lzss_round_trip({}), "LZSS: empty data packs and unpacks");
    check(lzss_round_trip({42}), "LZSS: one byte");
    check(lzss_round_trip(random), "LZSS: random bytes");
    check(lzss_round_trip(runs), "LZSS: long runs (overlapping back-references)");
    check(lzss_round_trip(text), "LZSS: repeated text");
    check(lzss_round_trip(far), "LZSS: matches at the far end of the window");
    uint32_t n = 0;
    uint8_t* p = Lzss_Pack(text.data(), uint32_t(text.size()), &n);
    check(p != nullptr && n < text.size() / 4, "LZSS: repeated text gets much smaller");
    std::free(p);
  }

  const std::vector<uint8_t> archive = make_fsys({{"menu", "menu.msg", "original menu text, original menu text", true},
                                                   {"menu", "menu.dat", "model data", true},
                                                   {"raw_entry", "", "stored as it is", false},
                                                   {"(null)", "", "no name", true}});
  {
    check(extract(archive, "menu.msg") == "original menu text, original menu text", "FSYS: the test archive reads back");
    const std::string longer(5000, 'x');
    FsysReplacement r[2] = {{0, reinterpret_cast<const uint8_t*>(longer.data()), uint32_t(longer.size())},
                            {2, reinterpret_cast<const uint8_t*>("new raw"), 7}};
    size_t size = 0;
    uint8_t* out = Fsys_Rebuild(archive.data(), archive.size(), r, 2, &size);
    check(out != nullptr, "FSYS: rebuild with two replaced entries");
    std::vector<uint8_t> rebuilt(out, out + size);
    std::free(out);
    check(extract(rebuilt, "menu.msg") == longer, "FSYS: replaced packed entry reads back (bigger than before)");
    check(extract(rebuilt, "raw_entry") == "new raw", "FSYS: replaced unpacked entry reads back");
    check(extract(rebuilt, "menu.dat") == "model data" && extract(rebuilt, "", 3) == "no name",
          "FSYS: the other entries are unchanged");
    FsysArchive f;
    FsysEntry e0, e2;
    Fsys_Open(rebuilt.data(), rebuilt.size(), &f);
    Fsys_Entry(&f, 0, &e0);
    Fsys_Entry(&f, 2, &e2);
    check(e0.packed && !e2.packed, "FSYS: entries keep being packed / not packed as they were");
    check(e0.offset % 32 == 0 && e2.offset % 32 == 0 && e0.offset >= archive.size() - 0x20,
          "FSYS: new data starts on 32-byte boundaries after the old data");
    check(get32(rebuilt, 0x20) == rebuilt.size() && std::memcmp(rebuilt.data() + rebuilt.size() - 4, "FSYS", 4) == 0 &&
              rebuilt.size() % 32 == 0,
          "FSYS: size field and closing \"FSYS\" block updated");
    check(std::memcmp(rebuilt.data() + 0x60, archive.data() + 0x60, 4 * 4) == 0, "FSYS: entry table unchanged");
    FsysReplacement bad = {9, reinterpret_cast<const uint8_t*>("x"), 1};
    check(Fsys_Rebuild(archive.data(), archive.size(), &bad, 1, &size) == nullptr, "FSYS: an entry number out of range is refused");
    FsysReplacement twice[2] = {{1, reinterpret_cast<const uint8_t*>("a"), 1}, {1, reinterpret_cast<const uint8_t*>("b"), 1}};
    check(Fsys_Rebuild(archive.data(), archive.size(), twice, 2, &size) == nullptr, "FSYS: the same entry twice is refused");
    const uint8_t junk[64] = {'J', 'U', 'N', 'K'};
    check(Fsys_Rebuild(junk, sizeof junk, nullptr, 0, &size) == nullptr, "FSYS: not an archive is refused");
    {
      const std::string words = "a new message bank, a new message bank";
      size_t addedSize = 0;
      uint8_t* added = Fsys_AddEntry(archive.data(), archive.size(), 0x7E00, 5, "mod_text", reinterpret_cast<const uint8_t*>(words.data()),
                                     uint32_t(words.size()), true, &addedSize);
      check(added != nullptr, "FSYS add: one new entry");
      std::vector<uint8_t> grown(added, added + addedSize);
      std::free(added);
      FsysArchive g;
      FsysEntry ne;
      check(Fsys_Open(grown.data(), grown.size(), &g) && g.count == 5 && Fsys_Entry(&g, 4, &ne) && ne.id == 0x7E00 && ne.type == 5 &&
                std::string(ne.name) == "mod_text" && ne.packed,
            "FSYS add: the archive has 5 entries, the new one last with its id, type and name");
      check(extract(grown, "", 4) == words, "FSYS add: the new entry reads back");
      check(extract(grown, "menu.msg") == "original menu text, original menu text" && extract(grown, "menu.dat") == "model data" &&
                extract(grown, "raw_entry") == "stored as it is" && extract(grown, "", 3) == "no name",
            "FSYS add: the old entries read back as before (their data moved)");
      check(get32(grown, 0x20) == grown.size() && std::memcmp(grown.data() + grown.size() - 4, "FSYS", 4) == 0 && grown.size() % 32 == 0 &&
                get32(grown, 0x1C) % 32 == 0 && get32(grown, 0x1C) > get32(archive, 0x1C),
            "FSYS add: size field, closing block and header-block size are right");
      FsysEntry old0;
      Fsys_Entry(&g, 0, &old0);
      check(old0.offset >= get32(grown, 0x1C), "FSYS add: no old entry starts inside the longer header block");
      check(Fsys_AddEntry(archive.data(), archive.size(), 0x100, 5, "x", nullptr, 0, false, &addedSize) == nullptr,
            "FSYS add: an id the archive already has is refused");
      uint8_t* again = Fsys_AddEntry(grown.data(), grown.size(), 0x7E01, 5, "second", reinterpret_cast<const uint8_t*>("two"), 3, false, &addedSize);
      check(again != nullptr, "FSYS add: a second entry on the grown archive");
      if (again != nullptr) {
        std::vector<uint8_t> twice2(again, again + addedSize);
        std::free(again);
        check(extract(twice2, "", 4) == words && extract(twice2, "", 5) == "two" && extract(twice2, "menu.dat") == "model data",
              "FSYS add: both new entries and the old ones read back");
      }
    }
  }

  {
    Manifest m;
    std::string error;
    check(ParseManifest("\xEF\xBB\xBF{ \"id\": \"better-text\", \"name\": \"Better text \\u00e9\\ud83d\\ude00\", "
                        "\"version\": \"1.2\", \"author\": \"A\", \"description\": \"line\\nbreak\", "
                        "\"game\": [\"GXXE01\", \"GXXJ01\"], \"requires\": \"base\", \"conflicts\": [\"other\"], "
                        "\"priority\": -3, \"format\": 1, \"homepage\": {\"unknown\": [1, 2.5e3, true, null]} }",
                        m, error),
          "mod.json: a full manifest reads (" + error + ")");
    check(m.id == "better-text" && m.name == "Better text \xC3\xA9\xF0\x9F\x98\x80" && m.version == "1.2" &&
              m.description == "line\nbreak" && m.games.size() == 2 && m.games[1] == "GXXJ01" && m.required.size() == 1 &&
              m.required[0] == "base" && m.conflicts[0] == "other" && m.priority == -3,
          "mod.json: every field has its value (unicode escapes, lists, single text as list)");
    check(!ParseManifest("{\"name\": \"x\", \"game\": \"G\"}", m, error) && error.find("id") != std::string::npos,
          "mod.json: no id is refused");
    check(!ParseManifest("{\"id\": \"x\"}", m, error) && error.find("game") != std::string::npos, "mod.json: no game is refused");
    check(!ParseManifest("{\"id\": \"has space\", \"game\": \"G\"}", m, error), "mod.json: an id with a space is refused");
    check(!ParseManifest("{\"id\": \"x\", \"game\": 5}", m, error), "mod.json: game must be text");
    check(!ParseManifest("{\"id\": \"x\", \"game\": \"G\", \"priority\": 1.5}", m, error), "mod.json: priority must be whole");
    check(!ParseManifest("{\"id\": \"x\", \"game\": \"G\", \"format\": 2}", m, error) && error.find("newer") != std::string::npos,
          "mod.json: a newer format is refused");
    const bool missingComma = !ParseManifest("{\n\"id\": \"x\",\n\"game\": \"G\"\n\"name\": \"n\"}", m, error);
    check(missingComma && error.find("line 4") != std::string::npos, "mod.json: a missing comma says where (" + error + ")");
    check(ParseManifest("{\"id\":\"x\",\"game\":\"G\"}", m, error) && m.name == "x", "mod.json: name defaults to the id");
  }

  {
    std::vector<std::string> warnings;
    ModList list = ParseModList("; comment\nprofile = run\n[profile default]\na = on\nb = off\n[profile run]\nb = yes\n"
                                "a = no\nnonsense\na = on\n[broken\n",
                                warnings);
    check(list.active == "run" && list.profiles.size() == 2, "mods.ini: profiles and the active one");
    check(list.Active().mods.size() == 2 && list.Active().mods[0] == std::make_pair(std::string("b"), true) &&
              list.Active().mods[1] == std::make_pair(std::string("a"), false),
          "mods.ini: order and on/off kept");
    check(warnings.size() == 3, "mods.ini: three bad lines reported (" + std::to_string(warnings.size()) + ")");
    std::vector<std::string> none;
    const ModList again = ParseModList(FormatModList(list), none);
    check(none.empty() && again.active == "run" && again.profiles.size() == 2 && again.profiles[0].mods == list.profiles[0].mods &&
              again.profiles[1].mods == list.profiles[1].mods,
          "mods.ini: written and read back unchanged");
  }

  FakeDisc disc;
  disc.files["common.fsys"] = archive;
  disc.files["Title.thp"] = bytes("original movie");
  disc.files["sound/se.samp"] = bytes("original sound");
  const fs::path modsDir = root / "user" / "mods";
  const fs::path listFile = root / "user" / "mods.ini";
  LoadOptions opt{modsDir, listFile, disc.View()};

  {
    const LoadResult r = Load(opt);
    check(r.files.empty() && r.active.empty() && !r.HasWarnings() && !fs::exists(listFile),
          "no mods folder: nothing replaced, no list written");
  }

  write_file(modsDir / "Movie Mod" / "mod.json", manifest("movie", "\"priority\": 5"));
  write_file(modsDir / "Movie Mod" / "files" / "TITLE.THP", "movie from mod A");
  write_file(modsDir / "Movie Mod" / "files" / "sound" / "se.samp", "sound from mod A");
  write_file(modsDir / "Movie Mod" / "readme.txt", "not a disc file");
  write_file(modsDir / "other" / "mod.json", manifest("other", "\"priority\": 1"));
  write_file(modsDir / "other" / "files" / "title.thp", "movie from mod B");
  write_file(modsDir / "other" / "files" / "added" / "new.bin", "a new file");
  write_file(modsDir / "other" / "files" / "start.dol", "not allowed");
  {
    LoadOptions ro = opt;
    ro.listReadOnly = true;
    const LoadResult r = Load(ro);
    check(!r.listWritten && r.listWriteSkipped && !fs::exists(listFile) && !fs::exists(fs::path(listFile).concat(".new")),
          "read-only list, new mods: no list file written");
    check(r.files.empty() && r.active.empty() && has_message(r, Message::Level::Info, "New mod found"),
          "read-only list: new mods mentioned and off");
  }
  {
    const LoadResult r = Load(opt);
    check(r.files.empty() && r.active.empty(), "new mods are off: nothing replaced");
    check(r.listWritten && fs::exists(listFile), "new mods: the list is written");
    std::vector<std::string> w;
    ModList list = ParseModList(read_file(listFile), w);
    check(list.Active().mods.size() == 2 && list.Active().mods[0].first == "other" && list.Active().mods[1].first == "movie" &&
              !list.Active().mods[0].second && !list.Active().mods[1].second,
          "new mods: listed off, lower priority first");
    check(has_message(r, Message::Level::Info, "New mod found") && !r.HasWarnings(), "new mods: mentioned, no warning");
    const LoadResult again = Load(opt);
    check(!again.listWritten, "second start: list unchanged, not written again");
    write_file(modsDir / "third" / "mod.json", manifest("third", "\"priority\": 9"));
    const std::string before = read_file(listFile);
    LoadOptions ro = opt;
    ro.listReadOnly = true;
    const LoadResult third = Load(ro);
    check(third.listWriteSkipped && !third.listWritten && read_file(listFile) == before,
          "read-only list, one more mod: the list file is unchanged");
    fs::remove_all(modsDir / "third");
  }

  write_file(listFile, "profile = default\n[profile default]\nother = on\nmovie = on\n");
  {
    const LoadResult r = Load(opt);
    dump(r);
    check(r.active.size() == 2 && r.ActiveText() == "other 1.0, movie 1.0", "both on, in list order");
    check(contents(find(r, "Title.thp")) == "movie from mod A", "path in another case maps to the disc's file; later mod wins");
    check(contents(find(r, "sound/se.samp")) == "sound from mod A", "file in a disc folder");
    const Replacement* added = find(r, "added/new.bin");
    check(added != nullptr && added->added && contents(added) == "a new file", "a file the disc lacks is added");
    check(find(r, "start.dol") == nullptr && has_message(r, Message::Level::Warning, "start.dol"),
          "start.dol is refused with a warning");
    check(find(r, "readme.txt") == nullptr, "files outside files/ and fsys/ are not disc files");
    check(has_message(r, Message::Level::Warning, "Conflict") && r.Report().find("Title.thp") != std::string::npos,
          "the conflict is reported, naming the file");
  }
  {
    LoadResult many;
    for (int i = 0; i < 25; i++) many.messages.push_back({i % 3 == 0 ? Message::Level::Info : Message::Level::Problem, "problem number " + std::to_string(i)});
    many.messages.push_back({Message::Level::Warning, std::string(500, 'x')});
    const std::string capped = many.ReportCapped(10);
    int lines = 1;
    for (size_t at = capped.find("\n\n"); at != std::string::npos; at = capped.find("\n\n", at + 2)) lines++;
    check(lines == 11, "a long report shows 10 messages and one line saying how many more");
    check(capped.find("and 7 more") != std::string::npos && capped.find("problem number 1") != std::string::npos && capped.find("problem number 23") == std::string::npos,
          "the cap counts the messages left out (Info lines are never in the window)");
    check(many.ReportCapped(100).find(std::string(300, 'x')) == std::string::npos, "one very long message is cut");
    check(many.ReportCapped(100).find("more (see the log)") == std::string::npos, "a short report has no 'more' line");
  }

  write_file(listFile, "[profile default]\nmovie = on\nother = on\n");
  {
    const LoadResult r = Load(opt);
    check(contents(find(r, "Title.thp")) == "movie from mod B", "list order decides who wins");
  }

  write_file(listFile, "[profile default]\nmovie = off\nother = on\n");
  {
    const LoadResult r = Load(opt);
    check(r.active.size() == 1 && find(r, "sound/se.samp") == nullptr, "a mod that is off changes nothing");
  }
  {
    LoadOptions wrong = opt;
    wrong.disc = disc.View("GXXP01");
    const LoadResult r = Load(wrong);
    check(r.active.empty() && r.files.empty() && has_message(r, Message::Level::Problem, "Made for"),
          "a mod for another game ID is refused, saying which disc this is");
  }

  write_file(modsDir / "needy" / "mod.json", manifest("needy", "\"requires\": [\"base\"]"));
  write_file(modsDir / "needy" / "files" / "common.fsys", "x");
  write_file(modsDir / "rival" / "mod.json", manifest("rival", "\"conflicts\": \"other\""));
  write_file(modsDir / "rival" / "files" / "Title.thp", "rival");
  write_file(listFile, "[profile default]\nother = on\nneedy = on\nrival = on\n");
  {
    const LoadResult r = Load(opt);
    check(r.active.size() == 1 && r.active[0].id == "other", "missing requirement and declared conflict: those mods are not used");
    check(has_message(r, Message::Level::Problem, "needs the mod \"base\"") &&
              has_message(r, Message::Level::Problem, "can't be used together"),
          "both are explained");
    check(contents(find(r, "Title.thp")) == "movie from mod B", "the mod further up the list is kept");
  }

  write_file(modsDir / "texts" / "mod.json", manifest("texts", "", "[\"OTHER1\", \"test01\"]"));
  write_file(modsDir / "texts" / "fsys" / "common.fsys" / "menu.msg", "new menu text");
  write_file(modsDir / "texts" / "fsys" / "COMMON.fsys" / "raw_entry", "new raw");
  write_file(modsDir / "texts2" / "mod.json", manifest("texts2"));
  write_file(modsDir / "texts2" / "fsys" / "common.fsys" / "#3.bin", "named by number");
  write_file(modsDir / "texts2" / "fsys" / "common.fsys" / "menu.msg", "second mod's menu");
  write_file(modsDir / "texts2" / "fsys" / "common.fsys" / "menu", "ambiguous");
  write_file(modsDir / "texts2" / "fsys" / "common.fsys" / "nothing", "no such entry");
  write_file(modsDir / "texts2" / "fsys" / "missing.fsys" / "x", "no such archive");
  write_file(listFile, "[profile default]\ntexts = on\ntexts2 = on\n");
  {
    const LoadResult r = Load(opt);
    dump(r);
    const Replacement* c = find(r, "common.fsys");
    check(c != nullptr && c->rebuilt, "entry changes: the archive is rebuilt");
    const std::vector<uint8_t> data = c != nullptr ? c->data : std::vector<uint8_t>();
    check(extract(data, "menu.msg") == "second mod's menu", "entry by full name; later mod wins");
    check(extract(data, "raw_entry") == "new raw", "entry by short name, archive folder in another case");
    check(extract(data, "", 3) == "named by number", "entry by number");
    check(extract(data, "menu.dat") == "model data", "untouched entry unchanged");
    check(has_message(r, Message::Level::Problem, "several entries") && has_message(r, Message::Level::Problem, "no entry called nothing") &&
              has_message(r, Message::Level::Problem, "missing.fsys") && has_message(r, Message::Level::Warning, "both replace menu.msg"),
          "ambiguous name, unknown entry, unknown archive and the overlap are reported");
    check(find(r, "missing.fsys") == nullptr, "no file made up for an archive the disc lacks");
  }

  write_file(modsDir / "whole" / "mod.json", manifest("whole"));
  {
    const std::vector<uint8_t> modArchive = make_fsys({{"menu", "menu.msg", "whole mod's menu", false}, {"raw_entry", "", "whole raw", true}});
    fs::create_directories(modsDir / "whole" / "files");
    std::ofstream(modsDir / "whole" / "files" / "common.fsys", std::ios::binary)
        .write(reinterpret_cast<const char*>(modArchive.data()), std::streamsize(modArchive.size()));
  }
  write_file(listFile, "[profile default]\ntexts = on\nwhole = on\n");
  {
    const LoadResult r = Load(opt);
    const Replacement* c = find(r, "common.fsys");
    check(c != nullptr && !c->rebuilt && has_message(r, Message::Level::Warning, "replaces all of common.fsys"),
          "whole file after entry changes: the whole file is used, reported");
  }
  write_file(listFile, "[profile default]\nwhole = on\ntexts = on\n");
  {
    const LoadResult r = Load(opt);
    const Replacement* c = find(r, "common.fsys");
    const std::vector<uint8_t> data = c != nullptr ? c->data : std::vector<uint8_t>();
    check(c != nullptr && c->rebuilt && extract(data, "menu.msg") == "new menu text" && extract(data, "raw_entry") == "new raw",
          "entry changes on top of an earlier mod's whole archive");
    check(!r.HasWarnings(), "no conflict reported for layering in that order");
  }

  write_file(listFile, "profile = vanilla\n[profile default]\nwhole = on\n[profile vanilla]\n");
  {
    const LoadResult r = Load(opt);
    check(r.active.empty() && r.files.empty(), "an empty profile in use: nothing replaced");
    std::vector<std::string> w;
    ModList list = ParseModList(read_file(listFile), w);
    check(list.active == "vanilla" && list.profiles.size() == 2 && list.profiles[1].mods.size() == 7 &&
              list.profiles[0].mods.size() == 1,
          "the profile in use gets the newly found mods (off); the other stays as it was");
  }

  write_file(modsDir / "broken" / "mod.json", "{ \"id\": \"broken\" ");
  write_file(modsDir / "copy" / "mod.json", manifest("whole"));
  write_file(modsDir / "loose" / "files" / "Title.thp", "no manifest");
  write_file(modsDir / "packed.zip", "zip");
  {
    const LoadResult r = Load(opt);
    check(has_message(r, Message::Level::Problem, "\"broken\" can't be used") &&
              has_message(r, Message::Level::Problem, "both hold a mod with the id") &&
              has_message(r, Message::Level::Warning, "has no mod.json") && has_message(r, Message::Level::Warning, "packed.zip"),
          "bad JSON, duplicate id, folder without mod.json and a zip are reported");
  }

  {
    Manifest m;
    std::string error;
    check(ParseManifest(manifest("a"), m, error) && m.applies == Applies::NewPlaythrough && !m.appliesGiven,
          "applies: missing = new_playthrough");
    check(ParseManifest(manifest("a", "\"applies\": \"any_time\""), m, error) && m.applies == Applies::AnyTime &&
              m.appliesGiven,
          "applies: any_time read");
    check(ParseManifest(manifest("a", "\"applies\": \"restart\""), m, error) && m.applies == Applies::Restart,
          "applies: restart read");
    check(!ParseManifest(manifest("a", "\"applies\": \"anytime\""), m, error) && error.find("applies") != std::string::npos,
          "applies: an unknown value is refused, with a message naming the field");

#ifdef _WIN32
    _putenv_s("XD_PORT_VERSION_FOR_MODS", "0.8.17");
#else
    setenv("XD_PORT_VERSION_FOR_MODS", "0.8.17", 1);
#endif
    check(!ParseManifest(manifest("np", "\"needs_port\": \"0.9.0\""), m, error) &&
              error == "This mod needs Pokemon XD PC 0.9.0 or newer; you have 0.8.17.",
          "needs_port: a mod for 0.9.0 is refused by 0.8.17 with the plain message (" + error + ")");
    check(ParseManifest(manifest("np", "\"needs_port\": \"0.8.17\""), m, error) && m.needsPort == "0.8.17", "needs_port: the same version passes");
    check(ParseManifest(manifest("np", "\"needs_port\": \"0.8.2\""), m, error), "needs_port: an older version passes");
    check(ParseManifest(manifest("np"), m, error) && m.needsPort.empty(), "needs_port: missing = any port");
    check(!ParseManifest(manifest("np", "\"needs_port\": \"0.10.0\""), m, error), "needs_port: 0.10.0 is newer than 0.8.17");
    check(!NeedsPortRefusal("0.9.10", "0.9.9").empty() && NeedsPortRefusal("0.9.10", "0.9.10").empty() && NeedsPortRefusal("0.9.9", "0.9.10").empty(), "needs_port: a mod for 0.9.10 is refused by 0.9.9 and accepted by 0.9.10");
    check(NeedsPortRefusal("0.9.0", "").empty(), "needs_port: an unknown port version accepts everything");
#ifdef _WIN32
    _putenv_s("XD_PORT_VERSION_FOR_MODS", "");
#else
    unsetenv("XD_PORT_VERSION_FOR_MODS");
#endif

    const fs::path dir = root / "applies";
    const LooksOrSound looks = [](const std::string& path, int type) {
      if (type == -1) return path.size() > 5 && (path.substr(path.size() - 5) == ".samp" || path.substr(path.size() - 4) == ".thp");
      return type == 9;
    };
    std::vector<uint8_t> typed = archive;
    {
      FsysArchive f;
      Fsys_Open(typed.data(), typed.size(), &f);
      const uint32_t h0 = get32(typed, 0x60);
      put32(typed, h0 + 0x20, 9);
    }
    FakeDisc d2;
    d2.files["common.fsys"] = typed;
    const DiscView view = d2.View();
    const auto folder = [&](const std::string& id, const std::string& applies) {
      ModFolder f;
      f.folder = dir / id;
      f.folderName = id;
      std::string e;
      write_file(f.folder / "mod.json", manifest(id, "\"applies\": \"" + applies + "\""));
      ParseManifest(read_file(f.folder / "mod.json"), f.manifest, e);
      return f;
    };
    ModFolder sound = folder("sound", "any_time");
    write_file(sound.folder / "files" / "sound" / "se.samp", "x");
    write_file(sound.folder / "fsys" / "common.fsys" / "menu.msg", "x");
    AppliesVerdict v = CheckApplies(sound, looks, &view);
    check(v.effective == Applies::AnyTime && !v.Downgraded(), "CheckApplies: sound file + texture entry: any_time kept");
    v = CheckApplies(sound, looks, nullptr);
    check(v.effective == Applies::NewPlaythrough && v.reason.find("without the disc") != std::string::npos,
          "CheckApplies: without the disc an entry can't be checked: new_playthrough, saying why");
    ModFolder data = folder("data", "any_time");
    write_file(data.folder / "data" / "t.json", "{}");
    v = CheckApplies(data, looks, &view);
    check(v.Downgraded() && v.effective == Applies::NewPlaythrough && v.reason.find("tables") != std::string::npos,
          "CheckApplies: any_time with a data folder counts as new_playthrough");
    ModFolder objects = folder("objects", "any_time");
    write_file(objects.folder / "objects" / "room.json", "{}");
    v = CheckApplies(objects, looks, &view);
    check(v.Downgraded() && v.effective == Applies::NewPlaythrough && v.reason.find("objects/") != std::string::npos,
          "CheckApplies: any_time with room objects (people, chests...) counts as new_playthrough");
    ModFolder entry = folder("entry", "any_time");
    write_file(entry.folder / "fsys" / "common.fsys" / "menu.dat", "x");
    v = CheckApplies(entry, looks, &view);
    check(v.Downgraded() && v.reason.find("menu.dat") != std::string::npos,
          "CheckApplies: any_time replacing a data entry counts as new_playthrough");
    ModFolder restart = folder("restart", "restart");
    write_file(restart.folder / "data" / "t.json", "{\"pokemon_data\": {}}");
    v = CheckApplies(restart, looks, &view);
    check(v.Downgraded() && v.effective == Applies::NewPlaythrough && v.reason.find("tables") != std::string::npos,
          "CheckApplies: a restart claim with a data folder counts as new_playthrough too (a world change never waits for a restart)");
    ModFolder translation = folder("translation", "restart");
    write_file(translation.folder / "data" / "t.json", "{\"text\": {\"#1\": \"words\"}}");
    check(!CheckApplies(translation, looks, &view).Downgraded(), "CheckApplies: a restart claim that only brings text (a translation) is taken as it is");
    SetLooksOnlyColumns({{"peopleInfoData", {"neckIndex, chestIndex, unk3", "speakParts, blinkParts, unk33"}}});
    ModFolder heroRows = folder("hero_rows", "restart");
    write_file(heroRows.folder / "data" / "people.json",
               "{\"_note\": \"x\", \"_rows\": {\"#7\": \"rinto_0000\"}, \"_parts\": {\"rinto_0000\": [0, 29]}, \"peopleInfoData\": {\"#7\": {\"neckIndex, chestIndex, unk3\": [31, 30, null]}}}");
    check(!CheckApplies(heroRows, looks, &view).Downgraded(), "CheckApplies: a restart claim that only sets people's head / chest joints (looks columns) is taken as it is");
    ModFolder heroSpeed = folder("hero_speed", "restart");
    write_file(heroSpeed.folder / "data" / "people.json", "{\"peopleInfoData\": {\"#7\": {\"walkLength\": [5]}}}");
    check(CheckApplies(heroSpeed, looks, &view).Downgraded(), "CheckApplies: another column of the same table is a change to the world");
    ModFolder heroOther = folder("hero_other", "restart");
    write_file(heroOther.folder / "data" / "people.json", "{\"pokemon_data\": {\"#7\": {\"neckIndex, chestIndex, unk3\": [1, 2, null]}}}");
    check(CheckApplies(heroOther, looks, &view).Downgraded(), "CheckApplies: the looks columns of another table are not looks");
    SetLooksOnlyColumns({});
    ModFolder restartFiles = folder("restart_files", "restart");
    write_file(restartFiles.folder / "fsys" / "common.fsys" / "menu.dat", "x");
    check(!CheckApplies(restartFiles, looks, &view).Downgraded(), "CheckApplies: a restart claim that only replaces archive entries is taken as it is");
    check(!CheckApplies(folder("none", "new_playthrough"), looks, &view).Downgraded(),
          "CheckApplies: new_playthrough stays");

    SetPlaceTables({"floors", "flags", "mails", "peopleInfoData"});
    const auto folderWith = [&](const std::string& id, const std::string& extra) {
      ModFolder f;
      f.folder = dir / id;
      f.folderName = id;
      std::string e;
      write_file(f.folder / "mod.json", manifest(id, extra));
      ParseManifest(read_file(f.folder / "mod.json"), f.manifest, e);
      return f;
    };
    const std::string placeData = "{\"add\": {\"floors\": {\"safari_x\": {\"copy\": \"M1\"}}, \"flags\": {\"opened\": {\"bits\": 2}}}}";
    ModFolder place = folder("place", "place");
    write_file(place.folder / "data" / "rooms.json", placeData);
    write_file(place.folder / "objects" / "safari_x.json", "{}");
    write_file(place.folder / "rooms" / "safari_x" / "parts" / "a.glb", "x");
    write_file(place.folder / "fsys" / "newroom.fsys" / "entry", "x");
    v = CheckApplies(place, looks, &view);
    check(v.effective == Applies::Place && !v.Downgraded(), "place: only added rows, its own rooms and a new archive: kept as a place");
    v = CheckApplies(place, looks, nullptr);
    check(v.Downgraded() && v.reason.find("without the disc") != std::string::npos, "place: an archive can't be told from the game's without the disc: new_playthrough, saying why");
    ModFolder placeEdit = folder("place_edit", "place");
    write_file(placeEdit.folder / "data" / "t.json", "{\"pokemon_data\": {\"#1\": {}}}");
    v = CheckApplies(placeEdit, looks, &view);
    check(v.Downgraded() && v.reason.find("already has") != std::string::npos, "place: a change to rows the game has counts as new_playthrough");
    ModFolder placeSpecies = folder("place_species", "place");
    write_file(placeSpecies.folder / "data" / "t.json", "{\"add\": {\"species\": {\"x\": {}}}}");
    v = CheckApplies(placeSpecies, looks, &view);
    check(v.Downgraded() && v.reason.find("species") != std::string::npos, "place: new Pokemon are not a place");
    ModFolder placeRoom = folder("place_room", "place");
    write_file(placeRoom.folder / "data" / "rooms.json", placeData);
    write_file(placeRoom.folder / "objects" / "M1_gym_B1.json", "{\"people\": [{\"name\": \"x\", \"model\": 1, \"talk\": \"town_func\"}]}");
    v = CheckApplies(placeRoom, looks, &view);
    check(v.Downgraded() && v.reason.find("room the game already has") != std::string::npos, "place: people who run the room's own script in a room the game already has count as new_playthrough");
    ModFolder placeAdd = folder("place_add", "place");
    write_file(placeAdd.folder / "data" / "rooms.json", placeData);
    write_file(placeAdd.folder / "objects" / "M1_gym_B1.json",
               "{\"people\": [{\"name\": \"x\", \"model\": 1, \"talk_lua\": \"f\"}], \"zones\": [{\"name\": \"z\", \"area\": {\"x\": 0, \"y\": 0, \"z\": 0, \"radius\": 9}, \"run_lua\": \"g\"}], \"chests\": []}");
    write_file(placeAdd.folder / "rooms" / "M1_gym_B1" / "room.json", "{\"format\": \"xd-room\", \"version\": 1, \"name\": \"a\", \"base\": \"M1_gym_B1\", \"pieces\": [], \"entrances\": []}");
    write_file(placeAdd.folder / "rooms" / "M1_gym_B1" / "parts" / "a.glb", "x");
    v = CheckApplies(placeAdd, looks, &view);
    check(!v.Downgraded() && v.effective == Applies::Place, "place: people with talk_lua, area zones with run_lua and a recipe of only pieces and entrances in a room of the game stay a place");
    write_file(placeAdd.folder / "rooms" / "M1_gym_B1" / "room.json", "{\"format\": \"xd-room\", \"version\": 1, \"name\": \"a\", \"base\": \"M1_gym_B1\", \"hide\": []}");
    v = CheckApplies(placeAdd, looks, &view);
    check(v.Downgraded() && v.reason.find("hide") != std::string::npos, "place: a recipe that hides something is not an addition, and the reason names it");
    write_file(placeAdd.folder / "rooms" / "M1_gym_B1" / "room.json", "{\"format\": \"xd-room\", \"version\": 1, \"name\": \"a\", \"base\": \"M1_gym_B1\"}");
    write_file(placeAdd.folder / "objects" / "M1_gym_B1.json", "{\"replace_people\": true}");
    check(CheckApplies(placeAdd, looks, &view).Downgraded(), "place: replace_people is not an addition");
    write_file(placeAdd.folder / "objects" / "M1_gym_B1.json", "{\"zones\": [{\"name\": \"z\", \"event\": 3, \"run\": \"f\"}]}");
    check(CheckApplies(placeAdd, looks, &view).Downgraded(), "place: a zone on the room's own map event is not an addition");
    write_file(placeAdd.folder / "objects" / "M1_gym_B1.json", "{\"music\": \"none\"}");
    check(CheckApplies(placeAdd, looks, &view).Downgraded(), "place: changing the room's music is not an addition");
    ModFolder placeFile = folder("place_file", "place");
    write_file(placeFile.folder / "files" / "x.bin", "x");
    check(CheckApplies(placeFile, looks, &view).Downgraded(), "place: replacing a file of the game counts as new_playthrough");
    ModFolder placeArchive = folder("place_archive", "place");
    write_file(placeArchive.folder / "fsys" / "common.fsys" / "menu.dat", "x");
    v = CheckApplies(placeArchive, looks, &view);
    check(v.Downgraded() && v.reason.find("archive of the game") != std::string::npos, "place: an entry of the game's own archive counts as new_playthrough");

    SetScriptJudge(nullptr);
    ModFolder script = folderWith("script", "\"applies\": \"any_time\", \"scripts\": true");
    write_file(script.folder / "scripts" / "main.luau", "LOOKS");
    v = CheckApplies(script, looks, &view);
    check(v.Downgraded() && v.reason.find("can't look at scripts") != std::string::npos, "scripts: without a judge every script counts as a world change");
    SetScriptJudge([](const std::string&, const std::string& text) {
      ScriptVerdict r;
      r.effect = text.find("WORLD") != std::string::npos ? ScriptEffect::World : text.find("PLACE") != std::string::npos ? ScriptEffect::Place : ScriptEffect::LooksOnly;
      r.why = "it calls battle_rules()";
      return r;
    });
    v = CheckApplies(script, looks, &view);
    check(!v.Downgraded() && v.effective == Applies::AnyTime, "scripts: a script that only reads and draws keeps any_time");
    write_file(script.folder / "scripts" / "main.luau", "PLACE");
    v = CheckApplies(script, looks, &view);
    check(v.Downgraded() && v.reason.find("give things") != std::string::npos, "scripts: giving things is more than any_time");
    write_file(script.folder / "scripts" / "main.luau", "WORLD");
    v = CheckApplies(script, looks, &view);
    check(v.Downgraded() && v.reason.find("battle_rules") != std::string::npos, "scripts: a rule change counts as new_playthrough, naming the call");
    ModFolder placeScript = folderWith("place_script", "\"applies\": \"place\", \"scripts\": true");
    write_file(placeScript.folder / "scripts" / "main.luau", "PLACE");
    v = CheckApplies(placeScript, looks, &view);
    check(!v.Downgraded() && v.effective == Applies::Place, "scripts: a place may give things and start battles");
    write_file(placeScript.folder / "scripts" / "main.luau", "WORLD");
    check(CheckApplies(placeScript, looks, &view).Downgraded(), "scripts: a place may not change rules");
    check(ParseManifest(manifest("p", "\"applies\": \"place\""), m, error) && m.applies == Applies::Place && std::string(AppliesId(m.applies)) == "place",
          "applies: place read");
    SetScriptJudge(nullptr);

    const fs::path mods3 = root / "user3" / "mods";
    const fs::path list3 = root / "user3" / "mods.ini";
    write_file(mods3 / "world" / "mod.json", manifest("world"));
    write_file(mods3 / "world" / "files" / "Title.thp", "world");
    write_file(mods3 / "world2" / "mod.json", manifest("world2"));
    write_file(mods3 / "world2" / "files" / "common.fsys", "world2");
    write_file(mods3 / "music" / "mod.json", manifest("music", "\"applies\": \"any_time\""));
    write_file(mods3 / "music" / "files" / "sound" / "se.samp", "music");
    write_file(list3, "[profile default]\nworld = on\nworld2 = off\nmusic = on\n");
    LoadOptions o3{mods3, list3, disc.View()};
    o3.looksOrSound = looks;
    LoadResult r = Load(o3);
    check(r.active.size() == 2 && r.activeApplies.size() == 2 && r.activeApplies[1].effective == Applies::AnyTime,
          "load: the list decides without a playthrough (world + music), each with its kind");
    o3.usePlaythroughMods = true;
    o3.playthroughMods = {"world2"};
    r = Load(o3);
    check(r.active.size() == 2 && r.active[0].id == "world2" && r.active[1].id == "music",
          "load: a playthrough's mods: its world mod (off in the list) on, the list's other world mod off, music by the list");
    o3.playthroughMods = {};
    r = Load(o3);
    check(r.active.size() == 1 && r.active[0].id == "music", "load: a Vanilla playthrough keeps only the any_time mod");
    o3.playthroughMods = {"gone"};
    r = Load(o3);
    check(has_message(r, Message::Level::Info, "\"gone\""), "load: a playthrough's mod that is gone is said (info)");

    {
      const fs::path layerDir = root / "extra_assets" / "pbr";
      write_file(layerDir / "mod.json", manifest("battle-revolution-models"));
      write_file(layerDir / "files" / "sound" / "se.samp", "layer sound");
      write_file(layerDir / "files" / "Title.thp", "layer movie");
      write_file(layerDir / "fsys" / "common.fsys" / "raw_entry", "layer raw");
      write_file(layerDir / "fsys" / "common.fsys" / "menu.msg", "layer menu");
      write_file(mods3 / "ent" / "mod.json", manifest("ent", "\"applies\": \"any_time\""));
      write_file(mods3 / "ent" / "fsys" / "common.fsys" / "menu.msg", "mod menu");
      write_file(list3, "[profile default]\nmusic = on\nent = on\n");
      LoadOptions lo{mods3, list3, disc.View()};
      lo.looksOrSound = looks;
      lo.extraLayers = {{"pbr", "Battle Revolution models", layerDir}};
      LoadResult r = Load(lo);
      const Replacement* common = find(r, "common.fsys");
      check(r.extraLayers.size() == 1 && r.extraLayers[0].found && r.extraLayers[0].files == 4,
            "extra layer: found, its 4 files counted");
      check(contents(find(r, "sound/se.samp")) == "music", "extra layer: a mod replacing the same file wins");
      check(contents(find(r, "Title.thp")) == "layer movie", "extra layer: above the disc (a file no mod touches)");
      check(common != nullptr && common->rebuilt && extract(common->data, "menu.msg") == "mod menu" &&
                extract(common->data, "raw_entry") == "layer raw" && extract(common->data, "menu.dat") == "model data",
            "extra layer: archive entries: mod over layer over disc");
      check(!r.HasWarnings() && !has_message(r, Message::Level::Warning, "Conflict"),
            "extra layer: a mod over a layer file is no conflict");
      check(r.active.size() == 2 && r.active[0].id == "music" && r.active[1].id == "ent" &&
                r.ActiveText().find("pbr") == std::string::npos && r.ActiveText().find("battle") == std::string::npos,
            "extra layer: never among the mods in use");
      check(read_file(list3).find("pbr") == std::string::npos && read_file(list3).find("battle") == std::string::npos,
            "extra layer: never in the mod list");
      lo.extraLayers.clear();
      r = Load(lo);
      check(r.extraLayers.empty() && find(r, "Title.thp") == nullptr,
            "extra layer: not passed: nothing of it");
      lo.extraLayers = {{"pbr", "Battle Revolution models", root / "extra_assets" / "nothing"}};
      r = Load(lo);
      check(r.extraLayers.size() == 1 && !r.extraLayers[0].found && r.extraLayers[0].files == 0 && !r.HasWarnings() &&
                find(r, "Title.thp") == nullptr,
            "extra layer: folder missing: nothing, no warning");
      write_file(mods3 / "world2" / "files" / "common.fsys", "world2");
      write_file(list3, "[profile default]\nworld2 = on\n");
      lo.extraLayers = {{"pbr", "Battle Revolution models", layerDir}};
      lo.usePlaythroughMods = false;
      r = Load(lo);
      check(contents(find(r, "common.fsys")) == "world2" && !has_message(r, Message::Level::Warning, "replaces all of"),
            "extra layer: a mod's whole archive replaces the layer's entries without a warning");
      const fs::path gone = root / "extra_assets" / "usum_like";
      write_file(gone / "fsys" / "pkx_g4_nothere.fsys" / "#0", "model");
      write_file(mods3 / "badent" / "mod.json", manifest("badent", "\"applies\": \"any_time\""));
      write_file(mods3 / "badent" / "fsys" / "pkx_g4_nothere.fsys" / "#0", "model");
      write_file(list3, "[profile default]\n");
      lo.extraLayers = {{"usum", "Ultra Sun / Ultra Moon models", gone}};
      r = Load(lo);
      check(!has_message(r, Message::Level::Problem, "pkx_g4_nothere") && !r.HasWarnings() &&
                has_message(r, Message::Level::Info, "pkx_g4_nothere.fsys: they belong to a pack that is not loaded"),
            "extra layer: changes inside an archive the game doesn't have: skipped quietly (Info only)");
      write_file(list3, "[profile default]\nbadent = on\n");
      r = Load(lo);
      check(has_message(r, Message::Level::Problem, "but the disc has no pkx_g4_nothere.fsys"),
            "extra layer: a user mod's changes inside a missing archive still get their message");
    }
  }

  {
    const fs::path modsR = root / "mods_review", listR = root / "user_review" / "mods.ini";
    write_file(modsR / "a" / "mod.json", manifest("a"));
    write_file(modsR / "a" / "files" / "Title.thp", "a");
    write_file(modsR / "a" / "fsys" / "common.fsys" / "menu.msg", "a");
    write_file(modsR / "b" / "mod.json", manifest("b", "\"after\": [\"c\"]"));
    write_file(modsR / "b" / "files" / "title.THP", "b");
    write_file(modsR / "c" / "mod.json", manifest("c"));
    write_file(modsR / "c" / "data" / "prices.json", "{}");
    write_file(modsR / "needs" / "mod.json", manifest("needs", "\"requires\": [\"missing-one\"]"));
    write_file(modsR / "other" / "mod.json", manifest("other", "", "\"GXXP01\""));
    write_file(modsR / "arch" / "mod.json", manifest("arch"));
    write_file(modsR / "arch" / "files" / "common.fsys", "all of it");
    write_file(modsR / "foe" / "mod.json", manifest("foe", "\"conflicts\": [\"c\"]"));
    write_file(modsR / "dup1" / "mod.json", manifest("same"));
    write_file(modsR / "dup2" / "mod.json", manifest("same"));
    write_file(modsR / "broken" / "mod.json", "{ not json");
    write_file(modsR / "nomanifest" / "readme.txt", "no mod.json: not a mod, not a row");
    write_file(modsR / "packed.zip", "zip");
    std::vector<Message> msgs;
    std::vector<BrokenFolder> broken;
    const std::vector<ModFolder> found = FindMods(modsR, msgs, broken);
    check(found.size() == 8, "review: the usable mods are found (8 of the folders)");
    bool brokenOk = broken.size() == 3;
    for (const BrokenFolder& b : broken) brokenOk &= !b.reason.empty();
    bool hasDup = false, hasBroken = false, hasZip = false;
    for (const BrokenFolder& b : broken) {
      hasDup |= b.folderName == "dup2" && b.reason.find("same id") != std::string::npos;
      hasBroken |= b.folderName == "broken";
      hasZip |= b.folderName == "packed.zip";
    }
    check(brokenOk && hasDup && hasBroken && hasZip, "review: unusable folders come back with a reason (broken mod.json, packed file, id twice), a folder without mod.json doesn't");
    check(FindMods(modsR, msgs).size() == found.size(), "review: the plain FindMods finds the same mods");

    const ModChanges changes = ChangesOf(*std::find_if(found.begin(), found.end(), [](const ModFolder& f) { return f.manifest.id == "a"; }));
    check(changes.files == std::vector<std::string>{"Title.thp"} && changes.entries == std::vector<std::string>{"common.fsys/menu.msg"} &&
              changes.dataFiles.empty() && DescribeChanges(changes) == "1 game file, 1 archive entry",
          "review: what a mod changes, by name");
    check(DescribeChanges(ModChanges{}) == "nothing", "review: a mod that changes nothing says so");

    ModList::Profile p;
    p.name = "default";
    p.mods = {{"a", true}, {"b", true}, {"c", true}, {"gone", true}, {"other", true}, {"needs", true}, {"c2", false}};
    const Review r = ReviewList(p, found, "TEST01");
    const auto row = [&](const char* id) -> const ReviewRow& {
      for (const ReviewRow& x : r.rows)
        if (x.id == id) return x;
      static ReviewRow none;
      return none;
    };
    const auto mentions = [](const std::vector<std::string>& v, const std::string& part) {
      return std::any_of(v.begin(), v.end(), [&](const std::string& s) { return s.find(part) != std::string::npos; });
    };
    check(r.rows.size() == p.mods.size() && r.rows[0].id == "a" && r.rows[6].id == "c2", "review: one row per listed mod, in list order");
    check(row("a").Usable() && row("b").Usable() && row("c").Usable(), "review: a plain mod that is on is usable");
    check(mentions(row("a").warnings, "Clashes with \"Mod b\"") && mentions(row("b").warnings, "this one, further down the list, wins") &&
              mentions(row("b").warnings, "title.thp"),
          "review: two mods that replace the same file (other spelling too) warn each other, the later one wins");
    check(mentions(row("b").warnings, "after \"Mod c\""), "review: a mod that wants to come after another further down says so");
    check(!row("gone").Usable() && row("gone").mod == nullptr && mentions(row("gone").problems, "Not in the mods folder"),
          "review: a listed mod that isn't there is a row with the reason");
    check(!row("other").Usable() && mentions(row("other").problems, "Made for"), "review: a mod for another game version is not usable, with the reason");
    check(!row("needs").Usable() && mentions(row("needs").problems, "missing-one"), "review: a missing requirement is a reason");
    check(row("c2").mod == nullptr && !row("c2").on, "review: a listed mod that is off stays a row (off)");
    check(mentions(ReviewList(p, found, "").rows[4].problems, "GXXP01") == false, "review: no game ID given: the game isn't checked");

    ModList::Profile q;
    q.mods = {{"c", true}, {"foe", true}};
    const Review rq = ReviewList(q, found, "TEST01");
    check(rq.rows[0].Usable() && !rq.rows[1].Usable() && mentions(rq.rows[1].problems, "Can't be used together"),
          "review: mods that conflict: the one further down isn't used, and says why");
    q.mods = {{"a", true}, {"arch", true}};
    const Review rw = ReviewList(q, found, "TEST01");
    check(mentions(rw.rows[0].warnings, "common.fsys") && mentions(rw.rows[1].warnings, "common.fsys"),
          "review: a whole archive and one of its entries replaced by two mods clash");
    q.mods = {{"a", true}, {"arch", false}};
    check(ReviewList(q, found, "TEST01").rows[0].warnings.empty(), "review: a clash only counts while both are on");

    ModList list;
    list.active = "default";
    list.Active().mods = {{"a", true}, {"b", false}, {"c", true}};
    check(!MoveMod(list.Active(), 0, -1) && !MoveMod(list.Active(), 2, 1) && !MoveMod(list.Active(), 3, -1) && !MoveMod(list.Active(), 1, 2),
          "order: nothing moves past the ends or by more than one");
    check(MoveMod(list.Active(), 2, -1) && list.Active().mods[1].first == "c" && list.Active().mods[2].first == "b" && !list.Active().mods[2].second,
          "order: a mod moves up one place with its on/off");
    list.Active().mods[0].second = false;
    check(WriteModListFile(listR, list), "order: the list is written");
    ModList back;
    std::vector<std::string> warn;
    check(ReadModListFile(listR, back, warn) && back.Active().mods.size() == 3 && back.Active().mods[0] == std::make_pair(std::string("a"), false) &&
              back.Active().mods[1] == std::make_pair(std::string("c"), true) && back.Active().mods[2] == std::make_pair(std::string("b"), false),
          "order: mods.ini holds the new order and the on/off, read back");
    list.profiles.push_back({"second", {{"b", true}}});
    check(WriteModListFile(listR, list) && ReadModListFile(listR, back, warn) && back.profiles.size() == 2 && back.profiles[1].mods.size() == 1,
          "order: other profiles in the file survive");
  }

  {
    Manifest m;
    std::string err;
    check(ParseManifest(manifest("m", "\"needs_assets\": [\"gen57_pack\", \"BR_Models\"], \"recommends_assets\": \"usum_models\""), m, err) &&
              m.needsAssets == std::vector<std::string>{"gen57_pack", "br_models"} && m.recommendsAssets == std::vector<std::string>{"usum_models"},
          "assets: needs_assets / recommends_assets are read (a text or a list, written in lower case)");
    check(ParseManifest(manifest("m"), m, err) && m.needsAssets.empty() && m.recommendsAssets.empty(), "assets: a mod without them has none");
    check(!ParseManifest(manifest("m", "\"needs_assets\": [\"gen9_pack\"]"), m, err) && err.find("gen9_pack") != std::string::npos &&
              err.find("gen57_pack") != std::string::npos,
          "assets: an unknown id is refused, the message names it and the known ones");
    check(!ParseManifest(manifest("m", "\"recommends_assets\": [3]"), m, err), "assets: a list of numbers is refused");
    check(KnownAssets().size() == 4 && FindAsset("usum_models") != nullptr && FindAsset("USUM_MODELS") != nullptr && FindAsset("nothing") == nullptr &&
              AssetNames({"br_models", "gen4_pack"}) == "Battle Revolution models, Gen 4 pack",
          "assets: the one table of ids and names");

    const fs::path modsA = root / "mods_assets", listA = root / "user_assets" / "mods.ini";
    write_file(modsA / "plain" / "mod.json", manifest("plain"));
    write_file(modsA / "needy" / "mod.json", manifest("needy", "\"needs_assets\": [\"gen57_pack\"]"));
    write_file(modsA / "needy" / "files" / "Title.thp", "needy");
    write_file(modsA / "needy2" / "mod.json", manifest("needy2", "\"needs_assets\": [\"gen57_pack\", \"br_models\"], \"recommends_assets\": [\"usum_models\"]"));
    write_file(modsA / "wants" / "mod.json", manifest("wants", "\"recommends_assets\": [\"usum_models\"]"));
    write_file(modsA / "dependent" / "mod.json", manifest("dependent", "\"requires\": [\"needy\"]"));
    std::vector<Message> msgs;
    const std::vector<ModFolder> found = FindMods(modsA, msgs);
    ModList::Profile p;
    p.mods = {{"plain", true}, {"needy", true}, {"needy2", true}, {"wants", true}, {"dependent", true}};
    std::set<std::string> ready;
    const AssetCheck check_fn = [&](const std::string& id) { return ready.count(id) ? std::string() : std::string("not made yet"); };
    const auto mentions = [](const std::vector<std::string>& v, const std::string& part) {
      return std::any_of(v.begin(), v.end(), [&](const std::string& s) { return s.find(part) != std::string::npos; });
    };
    {
      const Review r = ReviewList(p, found, "TEST01", check_fn);
      check(r.rows[0].Usable() && !r.rows[1].Usable() && !r.rows[2].Usable() && r.rows[3].Usable(),
            "assets review: a mod whose asset is not made is not used; one that only recommends is");
      check(mentions(r.rows[1].problems, "Gen 5-7 pack") && mentions(r.rows[1].problems, "not made yet") && mentions(r.rows[1].problems, "Extra assets page") &&
                mentions(r.rows[1].problems, "It is not used"),
            "assets review: the problem names the asset, why, and where to make it");
      check(mentions(r.rows[2].problems, "Gen 5-7 pack") && mentions(r.rows[2].problems, "Battle Revolution models"), "assets review: two missing assets are both named");
      check(mentions(r.rows[3].suggestions, "Ultra Sun / Ultra Moon models") && !mentions(r.rows[3].problems, "Ultra"), "assets review: a recommended asset is only a note");
      check(!r.rows[4].Usable() && mentions(r.rows[4].problems, "needy"), "assets review: a mod that requires the dropped mod is dropped too");
      const Review none = ReviewList(p, found, "TEST01");
      check(none.rows[1].Usable() && none.rows[2].Usable() && none.rows[3].suggestions.empty(), "assets review: no checker given: assets are not looked at");
    }
    ready = {"gen57_pack", "br_models"};
    {
      const Review r = ReviewList(p, found, "TEST01", check_fn);
      check(r.rows[1].Usable() && r.rows[2].Usable() && r.rows[4].Usable() && mentions(r.rows[2].suggestions, "Ultra Sun / Ultra Moon models"),
            "assets review: with the assets made the mods are used (the recommendation stays a note)");
    }
    FakeDisc d;
    d.files["Title.thp"] = bytes("original movie");
    LoadOptions o{modsA, listA, d.View()};
    o.assetCheck = check_fn;
    write_file(listA, "[profile default]\nneedy = on\nneedy2 = on\nplain = on\n");
    ready.clear();
    {
      const LoadResult r = Load(o);
      int problems = 0;
      for (const Message& msg : r.messages) problems += msg.level == Message::Level::Problem && msg.text.find("extra assets") != std::string::npos;
      check(r.active.size() == 1 && r.active[0].id == "plain" && problems == 2 && r.assetBlocked.size() == 2 && r.assetBlocked[0].id == "needy" &&
                r.assetBlocked[0].assets == std::vector<std::string>{"gen57_pack"} && r.assetBlocked[1].assets.size() == 2 && find(r, "Title.thp") == nullptr,
            "assets load: mods whose assets are not ready are left out, one problem message each, named in assetBlocked, their files not used");
    }
    ready = {"gen57_pack", "br_models"};
    {
      const LoadResult r = Load(o);
      check(r.active.size() == 3 && r.assetBlocked.empty() && find(r, "Title.thp") != nullptr, "assets load: with the assets ready the mods are used");
      check(has_message(r, Message::Level::Info, "works best with"), "assets load: a recommended asset that is missing is an info line, not a window");
    }
    o.assetCheck = nullptr;
    ready.clear();
    check(Load(o).active.size() == 3, "assets load: no checker (a tool): assets are not looked at");
  }

  {
    const fs::path sm = root / "scriptsoff";
    write_file(sm / "lua1" / "mod.json", manifest("lua1", "\"scripts\": true"));
    write_file(sm / "lua1" / "scripts" / "a.lua", "-- first");
    write_file(sm / "lua1" / "files" / "extra.bin", "mod file");
    write_file(sm / "lua2" / "mod.json", manifest("lua2", "\"scripts\": true"));
    write_file(sm / "lua2" / "scripts" / "c.lua", "-- other mod");
    write_file(sm / "list.ini", "[profile default]\nlua1 = on, scripts off\nlua2 = on\n");
    std::vector<std::string> warnings;
    const ModList parsed = ParseModList("[profile default]\nlua1 = on, scripts off\nlua2 = off\nlua3 = on\n", warnings);
    check(warnings.empty() && parsed.profiles[0].mods.size() == 3 && parsed.profiles[0].mods[0].second && !parsed.profiles[0].mods[1].second &&
              parsed.profiles[0].scriptsOff.count("lua1") == 1 && parsed.profiles[0].scriptsOff.count("lua2") == 0,
          "scripts off: the mod list reads \"id = on, scripts off\"");
    check(FormatModList(parsed).find("lua1 = on, scripts off\n") != std::string::npos && FormatModList(parsed).find("lua3 = on\n") != std::string::npos,
          "scripts off: and writes it back, other mods' lines unchanged");
    warnings.clear();
    ParseModList("[profile default]\nlua1 = on, nonsense\n", warnings);
    check(warnings.size() == 1, "scripts off: an unknown word after the comma is a warning");
    FakeDisc d;
    LoadOptions so{sm, sm / "list.ini", d.View()};
    const LoadResult r = Load(so);
    check(r.scripts.size() == 1 && r.scripts[0].modId == "lua2" && r.scriptsSwitchedOff == std::vector<std::string>{"lua1"},
          "scripts off: that mod's scripts are skipped, another mod's still run");
    check(find(r, "extra.bin") != nullptr && has_message(r, Message::Level::Info, "running scripts is switched off") && !r.HasWarnings(),
          "scripts off: the rest of the mod (its files) is used, an Info message says so, no warning");
  }

  {
    const fs::path sm = root / "scriptmods";
    write_file(sm / "lua1" / "mod.json", manifest("lua1", "\"scripts\": true, \"applies\": \"any_time\""));
    write_file(sm / "lua1" / "scripts" / "b.lua", "-- second");
    write_file(sm / "lua1" / "scripts" / "a.lua", "-- first");
    write_file(sm / "lua1" / "scripts" / "notes.txt", "not a script");
    write_file(sm / "quiet" / "mod.json", manifest("quiet"));
    write_file(sm / "quiet" / "scripts" / "x.lua", "-- not switched on in mod.json");
    write_file(sm / "future" / "mod.json", manifest("future", "\"scripts\": true, \"script_api\": 99"));
    write_file(sm / "bad" / "mod.json", manifest("bad", "\"scripts\": \"yes\""));
    write_file(sm / "empty" / "mod.json", manifest("empty", "\"scripts\": true"));
    write_file(sm / "list.ini", "[profile default]\nlua1 = on\nquiet = on\nempty = on\n");
    LoadOptions o4{sm, sm / "list.ini", disc.View()};
    const LoadResult r = Load(o4);
    check(r.scripts.size() == 2 && r.scripts[0].name == "scripts/a.lua" && r.scripts[1].name == "scripts/b.lua" &&
              r.scripts[0].modId == "lua1" && r.scripts[0].text == "-- first",
          "scripts: scripts/*.lua of a mod with \"scripts\": true, by name, with their text; .txt left out");
    check(has_message(r, Message::Level::Warning, "only .luau") && has_message(r, Message::Level::Warning, "does not say \"scripts\": true") &&
              has_message(r, Message::Level::Warning, "has no scripts/*.luau"),
          "scripts: a stray file, a scripts folder without the flag and an empty script mod are said");
    check(has_message(r, Message::Level::Problem, "newer script interface") || has_message(r, Message::Level::Warning, "newer script interface"),
          "scripts: a newer script_api is refused");
    Manifest m;
    std::string error;
    check(!ParseManifest(manifest("bad", "\"scripts\": \"yes\""), m, error) && error.find("true or false") != std::string::npos,
          "scripts: \"scripts\" must be true or false");
    check(ParseManifest(manifest("ok", "\"scripts\": true"), m, error) && m.scripts && m.scriptApi == 1, "scripts: manifest fields");
    ModFolder folder;
    folder.manifest = r.active.empty() ? m : r.active[0];
    folder.manifest.applies = Applies::AnyTime;
    folder.manifest.scripts = true;
    folder.folder = sm / "lua1";
    const AppliesVerdict v = CheckApplies(folder, nullptr);
    check(v.Downgraded() && v.effective == Applies::NewPlaythrough && v.reason.find("scripts") != std::string::npos,
          "scripts: a mod that runs scripts is never any_time");
  }

  {
    const std::vector<uint8_t> good = make_script();
    char why[160];
    check(Tiga_Validate(good.data(), good.size(), why, sizeof(why)), "script check: a made-up well formed script passes");
    std::vector<uint8_t> bad = good;
    bad.resize(good.size() - 7);
    check(!Tiga_Validate(bad.data(), bad.size(), why, sizeof(why)) && std::string(why).find("size") != std::string::npos,
          "script check: a cut-off script fails (size field)");
    bad = good;
    bad[0] = 'X';
    check(!Tiga_Validate(bad.data(), bad.size(), why, sizeof(why)), "script check: no TCOD mark fails");
    bad = good;
    std::memcpy(bad.data() + 16 + 0x20 + 16, "HEAX", 4);
    check(!Tiga_Validate(bad.data(), bad.size(), why, sizeof(why)) && std::string(why).find("HEAD") != std::string::npos,
          "script check: a missing sub-chunk is named");
    check((Tiga_BattlePlaceholder("rival") >> 24) == 0x7A && (Tiga_ItemPlaceholder("rival") >> 24) == 0x79 && (Tiga_SpeciesPlaceholder("rival") >> 24) == 0x78 &&
              (Tiga_BattlePlaceholder("rival") & 0xFFFFFF) == (Tiga_FlagPlaceholder("rival") & 0xFFFFFF),
          "script check: battle, item and species stand-ins are the flag's hash with 0x7A / 0x79 / 0x78 in front");
    bad = good;
    put32(bad, 16 + 0x10, 500);
    check(!Tiga_Validate(bad.data(), bad.size(), why, sizeof(why)), "script check: a function count past the chunk fails");
    bad = good;
    put32(bad, 16 + 0x20 + 4, 0x400);
    check(!Tiga_Validate(bad.data(), bad.size(), why, sizeof(why)), "script check: a name offset outside the chunk fails");
    check(!Tiga_Validate(good.data(), 5, why, sizeof(why)) && !Tiga_Validate(nullptr, 0, nullptr, 0), "script check: tiny input fails");
    std::vector<uint8_t> noise(1680);
    uint32_t seed = 99;
    for (auto& b : noise) b = uint8_t((seed = seed * 1103515245 + 12345) >> 16);
    check(!Tiga_Validate(noise.data(), noise.size(), why, sizeof(why)), "script check: random bytes fail");

    {
      check(Tiga_FlagPlaceholder("my_quest_started") == 0x7e7a6aa9u && Tiga_FlagPlaceholder("a") == 0x7e0c29c8u,
            "story flags: the stand-in number of a name (FNV-1a folded to 24 bits, 0x7E in front)");
      const uint32_t standIn = Tiga_FlagPlaceholder("my_quest_started");
      std::vector<uint8_t> code = {2, 1, 0, 0, uint8_t(standIn >> 24), uint8_t(standIn >> 16), uint8_t(standIn >> 8), uint8_t(standIn),
                                   2, 2, 0, 0, uint8_t(standIn >> 24), uint8_t(standIn >> 16), uint8_t(standIn >> 8), uint8_t(standIn),
                                   2, 1, 0, 0, 0, 0, 0, 5,
                                   9, 0, 0, 1};
      std::vector<uint8_t> withFlag = make_script(code);
      check(Tiga_Validate(withFlag.data(), withFlag.size(), why, sizeof(why)), "story flags: the made-up script with pushes is valid");
      const uint32_t from[2] = {standIn, 5}, to[2] = {2400, 7};
      check(Tiga_ReplaceInts(withFlag.data(), withFlag.size(), from, to, 1) == 1, "story flags: one push.int replaced");
      std::vector<uint8_t> expected = make_script({2, 1, 0, 0, 0, 0, 0x09, 0x60, 2, 2, 0, 0, uint8_t(standIn >> 24), uint8_t(standIn >> 16),
                                                    uint8_t(standIn >> 8), uint8_t(standIn), 2, 1, 0, 0, 0, 0, 0, 5, 9, 0, 0, 1});
      check(withFlag == expected, "story flags: only the push.int changed (the push.float with the same bits and the other int stay)");
      check(Tiga_ReplaceInts(withFlag.data(), withFlag.size(), from, to, 2) == 1 && withFlag != expected, "story flags: a second pass changes the 5 only");
      std::vector<uint8_t> junk(100, 7);
      check(Tiga_ReplaceInts(junk.data(), junk.size(), from, to, 2) == 0, "story flags: a file that is no script is left alone");
      check(Tiga_FloorPlaceholder("my_quest_started") == 0x7d7a6aa9u && Tiga_FloorPlaceholder("a") != Tiga_FlagPlaceholder("a"),
            "new rooms: the stand-in number of a room is the flag's with 0x7D in front (same hash)");
    }
    {
      check(Tiga_PersonPlaceholder("guard") == (0x7B000000u | (Tiga_FlagPlaceholder("guard") & 0xFFFFFF)), "people: the stand-in of a person is the flag's hash with 0x7B in front");
      const uint32_t guard = Tiga_PersonPlaceholder("guard");
      std::vector<uint8_t> sc = make_script({0x01, 0, 0, 0}, {{0, 0x64}, {TIGA_THIS_ROOM, guard}, {106, 0}});
      check(Tiga_Validate(sc.data(), sc.size(), why, sizeof(why)), "people: a script with a people table is valid");
      check(Tiga_FindFunction(sc.data(), sc.size(), "main") == 0 && Tiga_FindFunction(sc.data(), sc.size(), "nope") == -1 &&
                Tiga_FindFunction(junk_for_people().data(), 100, "main") == -1,
            "people: a function is found by its name (its number in the table), else -1");
      const uint32_t pf[1] = {guard}, pt[1] = {128};
      check(Tiga_RemapPeople(sc.data(), sc.size(), 1, pf, pt, 1) == 1, "people: the person's stand-in becomes its number in the room's list");
      const uint32_t gf[2] = {TIGA_THIS_ROOM, 106}, gt[2] = {5001, 5001};
      check(Tiga_RemapPeople(sc.data(), sc.size(), 0, gf, gt, 2) == 2, "people: this room's stand-in and the copied room's own group both become the new group");
      check(sc == make_script({0x01, 0, 0, 0}, {{0, 0x64}, {5001, 128}, {5001, 0}}), "people: only the group and object fields asked for changed (the hero's pair stays)");
      std::vector<uint8_t> junk(100, 7);
      check(Tiga_RemapPeople(junk.data(), junk.size(), 0, gf, gt, 2) == 0, "people: a file that is no script is left alone");
    }
    {
      std::vector<uint8_t> sc = make_script({0x01, 0, 0, 0}, {{0, 0x64}});
      const uint32_t before = Tiga_FunctionCount(sc.data(), sc.size());
      const TigaLuaCall calls[2] = {{"pxa_talk_0", "my-mod:host", 0, 0, 0, 0}, {"pxa_zone_0", "my-mod:door", 1, 7, 0, 0}};
      const uint32_t people[2] = {5001, 128};
      size_t grownSize = 0;
      uint8_t* grown = Tiga_AppendLuaCalls(sc.data(), sc.size(), calls, 2, people, 1, &grownSize);
      check(grown != nullptr && Tiga_Validate(grown, grownSize, why, sizeof(why)), "added functions: the grown script is a valid script");
      if (grown != nullptr) {
        check(Tiga_FunctionCount(grown, grownSize) == before + 2 && Tiga_FindFunction(grown, grownSize, "pxa_talk_0") == int32_t(before) &&
                  Tiga_FindFunction(grown, grownSize, "pxa_zone_0") == int32_t(before) + 1 && Tiga_FindFunction(grown, grownSize, "main") == 0,
              "added functions: new ones are numbered after the old ones, the old ones keep their place");
        const uint32_t from[1] = {128}, to[1] = {129};
        check(Tiga_RemapPeople(grown, grownSize, 1, from, to, 1) == 1, "added functions: the person's pair is in the people table");
        std::free(grown);
      }
      check(Tiga_AppendLuaCalls(sc.data(), 50, calls, 2, people, 1, &grownSize) == nullptr, "added functions: a file that is no script is refused");
    }
    std::vector<uint8_t> room = make_fsys({{"room", "room.scd", std::string(good.begin(), good.end()), true},
                                           {"text", "room.msg", "some text", true}});
    put32(room, get32(room, 0x60) + 0x20, 7);
    FakeDisc d2;
    d2.files["room.fsys"] = room;
    const fs::path mods2 = root / "scripts" / "mods";
    const fs::path list2 = root / "scripts" / "mods.ini";
    write_file(mods2 / "goodmod" / "mod.json", manifest("goodmod"));
    write_file(mods2 / "goodmod" / "fsys" / "room.fsys" / "#0.bin", std::string(good.begin(), good.end()));
    write_file(mods2 / "badmod" / "mod.json", manifest("badmod"));
    write_file(mods2 / "badmod" / "fsys" / "room.fsys" / "#0.bin", std::string(noise.begin(), noise.end()));
    write_file(mods2 / "badmod" / "fsys" / "room.fsys" / "#1.bin", "new text");
    write_file(list2, "[profile default]\ngoodmod = on\nbadmod = on\n");
    LoadOptions o2{mods2, list2, d2.View()};
    o2.checkEntry = [](int type, const std::string&, std::vector<uint8_t>& data, const std::vector<AddedRow>&, std::string& w) {
      char buf[160];
      if (type != 7 || Tiga_Validate(data.data(), data.size(), buf, sizeof(buf))) return true;
      w = buf;
      return false;
    };
    {
      write_file(list2, "[profile default]\ngoodmod = on\nbadmod = off\n");
      const LoadResult r = Load(o2);
      check(!r.HasWarnings() && find(r, "room.fsys") != nullptr && extract(find(r, "room.fsys")->data, "room.scd") == std::string(good.begin(), good.end()),
            "script check: a good script is used, no message");
    }
    {
      write_file(list2, "[profile default]\ngoodmod = off\nbadmod = on\n");
      const LoadResult r = Load(o2);
      const Replacement* f = find(r, "room.fsys");
      check(r.HasWarnings() && has_message(r, Message::Level::Problem, "badmod") && has_message(r, Message::Level::Problem, "#0.bin") &&
                has_message(r, Message::Level::Problem, "switched off"),
            "script check: a bad script gives a message naming the mod and the file");
      check(f != nullptr && extract(f->data, "room.scd") == std::string(good.begin(), good.end()) && extract(f->data, "room.msg") == "new text",
            "script check: the original script stays, the mod's other file (text, type 0) is still used");
      check(!r.active.empty() && r.active[0].id == "badmod", "script check: the mod itself stays on");
    }
    {
      write_file(mods2 / "badmod" / "fsys" / "room.fsys" / "#1.bin", "x");
      fs::remove(mods2 / "badmod" / "fsys" / "room.fsys" / "#1.bin");
      const LoadResult r = Load(o2);
      check(find(r, "room.fsys") == nullptr && has_message(r, Message::Level::Problem, "switched off"),
            "script check: when the only file is bad, nothing is replaced");
    }
    LoadOptions o3{mods2, list2, d2.View()};
    write_file(mods2 / "badmod" / "fsys" / "room.fsys" / "#1.bin", "new text");
    check(!Load(o3).HasWarnings(), "script check: without the game's check nothing is refused");
  }

  fs::remove_all(root, ec);
  std::printf(sOk ? "mods_test: all passed\n" : "mods_test: FAILED\n");
  return sOk ? 0 : 1;
}
