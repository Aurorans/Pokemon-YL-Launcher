#include "xd_xg_restore.h"

#include "xd_gen4_xg.h"
#include "xd_test_run.h"
#include "xd_user_folder.h"
#include "xd_xg.h"
#include "data/common_rel.h"
#include "data/xd_data_mods.h"

#include <gs_formats.h>
#include <port_disc.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <sstream>

namespace em = engine::mods;
namespace fs = std::filesystem;

namespace {

struct Removed {
  uint32_t row;
  const char* archive;
};
constexpr Removed kRemoved[] = {{48, "pkx_kongpang.fsys"}, {97, "pkx_sleeper.fsys"}, {162, "pkx_ootachi.fsys"}, {187, "pkx_hanecco.fsys"}};
constexpr const char* kMod = "xg_restore";

struct Picture {
  std::string member;
  std::vector<uint8_t> bytes;
};
struct Species {
  uint32_t row = 0;
  std::string name, key, label;
  std::string typeNameText;
  std::vector<uint8_t> bytes;
  std::string heldItem[2];
  std::vector<std::string> sinkaTarget;
  std::vector<std::string> sinkaItem;
  std::vector<std::string> eggMoves;
  std::vector<std::string> levelMoveNames;
  uint32_t faceTex[2] = {0, 0};
  std::vector<uint8_t> faceRows[2];
  Picture face;
  Picture icon[2];
  std::vector<uint8_t> sndRow;
  std::string modelFile, faceFile, iconFile;
};
struct PreEvo {
  std::string name;
  uint32_t kind = 0, buff = 0;
  std::string target;
};

struct SpotRow {
  std::string table;
  std::string key;
  std::vector<uint8_t> bytes;
  uint32_t idOffset = 0, idSize = 2;
};

bool sPrepared = false;
std::vector<Species> sSpecies;
std::vector<PreEvo> sPreEvo;
std::vector<SpotRow> sSpots;
std::map<std::string, std::string> sRowName;
std::vector<uint32_t> sSpotSets;
std::vector<std::string> sSpotTables;
fs::path sFolder;
std::string sDisc;

uint32_t Be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
uint32_t Be16(const uint8_t* p) { return uint32_t(p[0]) << 8 | p[1]; }

std::string Title(const std::string& s) {
  std::string out;
  bool start = true;
  for (char c : s) {
    const unsigned char u = static_cast<unsigned char>(c);
    out += static_cast<char>(start ? std::toupper(u) : std::tolower(u));
    start = !std::isalnum(u) && c != '\'';
  }
  return out;
}
bool HasLower(const std::string& s) {
  for (char c : s)
    if (std::islower(static_cast<unsigned char>(c))) return true;
  return false;
}
std::string Slug(const std::string& s) {
  std::string out;
  for (char c : s)
    if (std::isalnum(static_cast<unsigned char>(c))) out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}
std::string Quote(const std::string& s) {
  std::string out = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') out += '\\';
    if (static_cast<unsigned char>(c) < 0x20) continue;
    out += c;
  }
  return out + "\"";
}

struct Archive {
  std::vector<uint8_t> file;
  FsysArchive fsys{};
  bool ok = false;
};
bool Extract(const Archive& a, uint32_t index, std::vector<uint8_t>& out) {
  uint32_t n = 0;
  uint8_t* p = Fsys_Extract(&a.fsys, index, &n);
  if (p == nullptr) return false;
  out.assign(p, p + n);
  std::free(p);
  return true;
}
int FindById(const Archive& a, uint32_t id, std::string* name) {
  for (uint32_t i = 0; i < a.fsys.count; i++) {
    FsysEntry e{};
    if (Fsys_Entry(&a.fsys, i, &e) && e.id == id) {
      if (name != nullptr) *name = e.fullName[0] != 0 ? e.fullName : e.name;
      return static_cast<int>(i);
    }
  }
  return -1;
}

struct PlainDisc {
  PortDiscReader* reader = nullptr;
  std::map<std::string, std::unique_ptr<Archive>> cache;
  std::vector<uint8_t> dol;
  ~PlainDisc() {
    if (reader != nullptr) PortDisc_ReaderClose(reader);
  }
  const Archive* Get(const std::string& name) {
    auto& slot = cache[name];
    if (!slot) {
      slot = std::make_unique<Archive>();
      size_t size = 0;
      if (uint8_t* p = PortDisc_ReaderReadFile(reader, name.c_str(), &size)) {
        slot->file.assign(p, p + size);
        PortDisc_Free(p);
        slot->ok = Fsys_Open(slot->file.data(), slot->file.size(), &slot->fsys);
      }
    }
    return slot->ok ? slot.get() : nullptr;
  }
  bool Read(const std::string& archive, const std::string& entry, std::vector<uint8_t>& out) {
    out.clear();
    if (archive == em::kProgramArchive) {
      out = dol;
      return !dol.empty();
    }
    static const std::set<std::string> kServed = {"common.fsys", "pocket_menu.fsys", "pcbox_pocket_menu.fsys", "pcbox_menu.fsys", "pokemonchange_menu.fsys",
                                                  "waza_menu.fsys", "battle_disk.fsys", "colosseumbattle_menu.fsys", "orre_menu.fsys"};
    if (kServed.count(archive) == 0 || entry.empty() || entry[0] == '?') return false;
    const Archive* a = Get(archive);
    if (a == nullptr) return false;
    if (entry.size() >= 2 && entry[0] == '#') {
      const unsigned long i = std::strtoul(entry.c_str() + 1, nullptr, 10);
      return i < a->fsys.count && Extract(*a, static_cast<uint32_t>(i), out);
    }
    for (uint32_t i = 0; i < a->fsys.count; i++) {
      FsysEntry e{};
      if (Fsys_Entry(&a->fsys, i, &e) && (entry == e.fullName || entry == e.name)) return Extract(*a, i, out);
    }
    return false;
  }
};

struct TableBytes {
  const em::DataTable* t = nullptr;
  std::vector<uint8_t> bytes;
  const uint8_t* Row(uint32_t r) const {
    if (t == nullptr || t->places.empty()) return nullptr;
    const size_t at = t->places[0].offset + static_cast<size_t>(r) * t->entrySize;
    return r < t->count && at + t->entrySize <= bytes.size() ? bytes.data() + at : nullptr;
  }
};
bool OpenTable(const em::DataCatalog& c, const em::EntryReader& read, const char* name, TableBytes& out) {
  out.t = c.FindTable(name);
  return out.t != nullptr && !out.t->places.empty() && read(out.t->places[0].archive, out.t->places[0].entry, out.bytes);
}
const em::DataField* Field(const em::DataTable* t, const char* name) {
  if (t == nullptr) return nullptr;
  for (const em::DataField& f : t->fields)
    if (f.name == name) return &f;
  return nullptr;
}
uint32_t Get(const em::DataTable* t, const uint8_t* row, const char* field, uint32_t element = 0) {
  const em::DataField* f = Field(t, field);
  return f != nullptr && row != nullptr && element < f->count ? em::ReadDataField(row, *f, element) : 0;
}
uint32_t Count(const em::DataTable* t, const char* field) {
  const em::DataField* f = Field(t, field);
  return f != nullptr ? f->count : 0;
}
std::string NameOf(const em::DataCatalog& c, const char* list, uint32_t number) {
  if (const em::NameList* l = c.FindList(list)) {
    for (const auto& [name, n] : l->names)
      if (n == number) return name;
  }
  return "";
}
int NumberOf(const em::DataCatalog& c, const char* list, const std::string& name) {
  if (name.empty()) return -1;
  const std::string want = em::NameKey(name);
  int best = -1;
  if (const em::NameList* l = c.FindList(list)) {
    for (const auto& [n, v] : l->names)
      if (em::NameKey(n) == want && (best < 0 || static_cast<int>(v) < best)) best = static_cast<int>(v);
  }
  return best;
}
std::string TextOf(const em::DataCatalog& c, const em::EntryReader& read, uint32_t id) {
  if (!c.text.read || id == 0) return "";
  std::string out;
  for (const em::DataPlace& p : c.text.places) {
    std::vector<uint8_t> b;
    if (!read(p.archive, p.entry, b) || p.offset >= b.size()) continue;
    if (c.text.read(b.data() + p.offset, b.size() - p.offset, id, out)) return out;
  }
  return "";
}

bool WriteIfChanged(const fs::path& p, const std::vector<uint8_t>& data) {
  std::error_code ec;
  fs::create_directories(p.parent_path(), ec);
  {
    std::ifstream in(p, std::ios::binary);
    if (in) {
      std::vector<uint8_t> old((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      if (old == data) return true;
    }
  }
  std::ofstream out(p, std::ios::binary | std::ios::trunc);
  out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
  return static_cast<bool>(out);
}

std::string PlainDiscPath(std::string& why) {
  if (const char* e = std::getenv("XD_PLAIN_DISC"); e != nullptr && e[0] != 0) {
    if (std::strcmp(e, "0") == 0) {
      why = "XD_PLAIN_DISC=0 (this run)";
      return "";
    }
    return e;
  }
  std::ifstream in(xd::SettingsFolder() / L"plain_game_disc.txt", std::ios::binary);
  std::string line;
  std::getline(in, line);
  while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' ')) line.pop_back();
  if (line.empty()) why = "no plain Pokemon XD disc is known yet (the launcher keeps the last one it checked in plain_game_disc.txt)";
  return line;
}

}

namespace xd::xg::restore {

std::string PlainDiscFile(std::string& why) { return PlainDiscPath(why); }

bool Prepared() { return sPrepared; }

std::string LayerText() {
  if (!sPrepared) return "";
  std::string names;
  for (const Species& s : sSpecies) names += (names.empty() ? "" : ", ") + s.key;
  return "XG: " + names + " from the plain XD disc";
}

void Prepare(em::LoadOptions& options) {
  sPrepared = false;
  sSpecies.clear();
  sPreEvo.clear();
  sSpots.clear();
  sRowName.clear();
  if (!xd::xg::On()) return;
  std::string why;
  sDisc = PlainDiscPath(why);
  const auto skip = [](const std::string& reason) {
    std::fprintf(stderr, "[xg restore] Venonat, Hypno, Furret and Hoppip are not put back: %s. XG plays as it is.\n", reason.c_str());
  };
  if (sDisc.empty()) return skip(why);
  PortDiscInfo info{};
  char error[512] = {};
  if (PortDisc_Probe(sDisc.c_str(), &info, error, sizeof error) != PORT_DISC_GAMECUBE || std::strcmp(info.gameId, "GXXE01") != 0) {
    return skip("the remembered plain disc " + sDisc + " can't be read as the USA Pokemon XD disc" + (error[0] ? std::string(" (") + error + ")" : ""));
  }
  PlainDisc disc;
  disc.reader = PortDisc_ReaderOpen(sDisc.c_str());
  if (disc.reader == nullptr) return skip("the remembered plain disc " + sDisc + " could not be opened");
  {
    size_t size = 0;
    if (uint8_t* d = PortDisc_ReaderDol(disc.reader, &size)) {
      disc.dol.assign(d, d + size);
      PortDisc_Free(d);
    }
    char sha1[41] = {};
    PortSha1Hex(disc.dol.data(), disc.dol.size(), sha1);
    if (std::strcmp(sha1, XD_DOL_SHA1_GXXE01) != 0) return skip("the remembered disc " + sDisc + " is not the plain, unchanged Pokemon XD disc (its main.dol is another)");
  }
  const em::EntryReader read = [&disc](const std::string& a, const std::string& e, std::vector<uint8_t>& out) { return disc.Read(a, e, out); };
  em::DataCatalog cat;
  std::string err;
  if (!xd::data::BuildDataCatalog(read, cat, err)) return skip("the plain disc's tables can't be read (" + err + ")");
  TableBytes species, faces, snd;
  if (!OpenTable(cat, read, "pokemon_data", species) || species.t->entrySize < 0x120) return skip("the plain disc's species table can't be read");
  OpenTable(cat, read, "poke_face", faces);
  OpenTable(cat, read, "snd_data", snd);
  const em::DataTable* t = species.t;
  if (const uint8_t* r = species.Row(253); r == nullptr || Get(t, r, "numPokemon") != 0) return skip("the remembered disc " + sDisc + " is not the plain Pokemon XD disc");
  const Archive* faceArc = disc.Get("poke_face.fsys");
  const Archive* danceArc = disc.Get("poke_dance.fsys");
  std::error_code ec;
  sFolder = xd::PlayerFilesReadOnly() ? fs::temp_directory_path(ec) / L"PokemonXD_xg_restore" : xd::SettingsFolder() / L"cache" / L"xg_restore";
  std::set<uint32_t> restoredRows;
  for (const Removed& r : kRemoved) restoredRows.insert(r.row);
  std::map<uint32_t, std::string> keyOfRow;
  for (const Removed& rm : kRemoved) {
    const uint8_t* row = species.Row(rm.row);
    if (row == nullptr || Get(t, row, "numPokemon") != rm.row || Get(t, row, "pkxDataId") != rm.row) return skip("the plain disc's row " + std::to_string(rm.row) + " is not what the plain game has");
    Species s;
    s.row = rm.row;
    s.bytes.assign(row, row + t->entrySize);
    s.name = NameOf(cat, "species", rm.row);
    if (s.name.empty()) return skip("the plain disc's species " + std::to_string(rm.row) + " has no name");
    s.key = Title(s.name);
    s.label = Slug(s.name);
    s.typeNameText = TextOf(cat, read, Get(t, row, "typeName"));
    if (s.typeNameText.empty() && cat.text.read) {
      if (const Archive* pda = disc.Get("pda_menu.fsys")) {
        for (uint32_t i = 0; i < pda->fsys.count && s.typeNameText.empty(); i++) {
          std::vector<uint8_t> b;
          if (Extract(*pda, i, b) && !b.empty()) cat.text.read(b.data(), b.size(), Get(t, row, "typeName"), s.typeNameText);
        }
      }
    }
    if (s.typeNameText.empty())
      std::fprintf(stderr, "[xg restore] %s: the plain disc's category text %u was not found (%zu text tables)\n", s.name.c_str(), Get(t, row, "typeName"),
                   cat.text.places.size());
    for (int k = 0; k < 2; k++) s.heldItem[k] = NameOf(cat, "item", Get(t, row, "itemDataId", k));
    for (uint32_t k = 0; k < Count(t, "kowaza"); k++) {
      const uint32_t m = Get(t, row, "kowaza", k);
      if (m != 0) s.eggMoves.push_back(NameOf(cat, "move", m).empty() ? xd::gen4::xg::XdMoveName(m) : NameOf(cat, "move", m));
    }
    for (uint32_t k = 0; k < Count(t, "waza.dataId"); k++) {
      const uint32_t m = Get(t, row, "waza.dataId", k);
      if (m != 0) s.levelMoveNames.push_back(xd::gen4::xg::XdMoveName(m));
    }
    for (uint32_t k = 0; k < Count(t, "sinka.kind"); k++) {
      const uint32_t kind = Get(t, row, "sinka.kind", k), target = Get(t, row, "sinka.pokemonDataId", k);
      s.sinkaTarget.push_back(kind != 0 ? NameOf(cat, "species", target) : "");
      s.sinkaItem.push_back(kind == 6 || kind == 7 ? NameOf(cat, "item", Get(t, row, "sinka.buff", k)) : "");
    }
    for (int k = 0; k < 2; k++) {
      if (const uint8_t* f = faces.Row(Get(t, row, "cgData.spriteId", k))) {
        s.faceRows[k].assign(f, f + faces.t->entrySize);
        s.faceTex[k] = Be32(f + 4);
      }
    }
    if (faceArc != nullptr && s.faceTex[0] != 0) {
      const int i = FindById(*faceArc, s.faceTex[0] >> 16, &s.face.member);
      if (i >= 0) Extract(*faceArc, static_cast<uint32_t>(i), s.face.bytes);
    }
    for (int k = 0; k < 2 && danceArc != nullptr; k++) {
      const int i = FindById(*danceArc, Get(t, row, "cgData.pokebodyId", k) >> 16, &s.icon[k].member);
      if (i >= 0) Extract(*danceArc, static_cast<uint32_t>(i), s.icon[k].bytes);
    }
    if (const uint8_t* v = snd.Row(Get(t, row, "voice"))) s.sndRow.assign(v, v + snd.t->entrySize);
    const Archive* pkx = disc.Get(rm.archive);
    std::vector<uint8_t> model;
    if (pkx == nullptr || pkx->fsys.count < 1 || !Extract(*pkx, 0, model) || model.empty()) return skip(std::string("the plain disc's ") + rm.archive + " can't be read");
    s.modelFile = "models/" + s.label + ".pkx";
    bool ok = WriteIfChanged(sFolder / s.modelFile, model);
    if (!s.face.bytes.empty()) {
      s.faceFile = "faces/" + s.label + ".face";
      ok = ok && WriteIfChanged(sFolder / s.faceFile, s.face.bytes);
    }
    if (!s.icon[0].bytes.empty() && !s.icon[1].bytes.empty()) {
      s.iconFile = "icons/" + s.label + ".ant";
      ok = ok && WriteIfChanged(sFolder / s.iconFile, s.icon[0].bytes) && WriteIfChanged(sFolder / ("icons/" + s.label + "_c.ant"), s.icon[1].bytes);
    }
    if (!ok) return skip("its files could not be written into " + sFolder.string());
    keyOfRow[rm.row] = s.key;
    sSpecies.push_back(std::move(s));
  }
  for (uint32_t r = 1; r < t->count; r++) {
    if (restoredRows.count(r) != 0) continue;
    const uint8_t* row = species.Row(r);
    for (uint32_t k = 0; row != nullptr && k < Count(t, "sinka.kind"); k++) {
      const uint32_t kind = Get(t, row, "sinka.kind", k), target = Get(t, row, "sinka.pokemonDataId", k);
      if (kind == 0 || keyOfRow.count(target) == 0) continue;
      sPreEvo.push_back({NameOf(cat, "species", r), kind, Get(t, row, "sinka.buff", k), keyOfRow[target]});
    }
  }
  for (const char* spot : {"esabapokemondata_E1", "esabapokemondata_E2", "esabapokemondata_E3"}) {
    TableBytes sp;
    const em::DataField* idField = nullptr;
    if (!OpenTable(cat, read, spot, sp) || (idField = Field(sp.t, "id")) == nullptr) continue;
    for (uint32_t r = 0; r < sp.t->count; r++) {
      const uint8_t* row = sp.Row(r);
      const uint32_t id = Get(sp.t, row, "id");
      if (row == nullptr || keyOfRow.count(id) == 0) continue;
      sSpots.push_back({spot, keyOfRow[id], std::vector<uint8_t>(row, row + sp.t->entrySize), idField->offset, idField->size});
    }
  }
  options.builtInFolders[kMod] = sFolder;
  sPrepared = true;
  std::fprintf(stderr, "[xg restore] %s from the plain disc %s (files in %s)\n", LayerText().c_str(), sDisc.c_str(), sFolder.string().c_str());
}

bool MakeData(const em::DataCatalog& catalog, const em::EntryReader& read, std::vector<em::DataModFile>& out, std::string& error) {
  (void)error;
  if (!sPrepared) return true;
  const auto leave = [](const std::string& reason) {
    std::fprintf(stderr, "[xg restore] not put back: %s\n", reason.c_str());
    return true;
  };
  TableBytes species, faces, snd;
  if (!OpenTable(catalog, read, "pokemon_data", species) || species.t->entrySize < 0x120) return leave("XG's species table can't be read");
  OpenTable(catalog, read, "poke_face", faces);
  OpenTable(catalog, read, "snd_data", snd);
  const em::DataTable* t = species.t;
  xd::gen4::xg::Tables tables;
  std::string why;
  if (!xd::gen4::xg::BuildTables(catalog, read, tables, why)) return leave("XG's tables: " + why);
  tables.packAbilities.assign(124, "");
  const xd::gen4::xg::Translator tr(tables);
  const auto xgMove = [&](const std::string& name) { return NumberOf(catalog, "move", name); };
  std::set<uint32_t> usedFlags;
  for (uint32_t r = 0; r < t->count; r++) {
    if (const uint8_t* row = species.Row(r)) usedFlags.insert({Get(t, row, "mitaFlag"), Get(t, row, "tukamaetaFlag")});
  }
  static constexpr int kMark[12] = {3, 5, 2, 7, 6, 4, 8, 0, 11, 9, 1, 10};
  std::string xgTutorByMark[12];
  for (size_t r = 0; r < tables.tutorMoves.size() && r < 12; r++) {
    const uint16_t m = tables.tutorMoves[r];
    if (m < tables.moves.size()) xgTutorByMark[kMark[r]] = em::NameKey(tables.moves[m]);
  }
  const auto xgEntry = [&](const char* archive, const std::string& member, std::vector<uint8_t>& outBytes) {
    outBytes.clear();
    return !member.empty() && read(archive, member, outBytes);
  };

  std::ostringstream add, edits;
  std::vector<std::string> made;
  std::map<std::string, std::string> keyOf;
  for (const Species& s : sSpecies) {
    const uint8_t* xgRow = species.Row(s.row);
    if (xgRow == nullptr || Get(t, xgRow, "numPokemon") != 0 || Get(t, xgRow, "name") != 0) {
      std::fprintf(stderr, "[xg restore] %s: XG's row %u holds a species of its own: left out\n", s.key.c_str(), s.row);
      continue;
    }
    std::string key = s.key;
    if (NumberOf(catalog, "species", key) >= 0) key += " (XD)";
    keyOf[s.key] = key;
  }
  for (const Species& s : sSpecies) {
    if (keyOf.count(s.key) == 0) continue;
    const uint8_t* p = s.bytes.data();
    std::vector<std::string> notes;
    int copy = -1;
    for (const std::string& n : s.sinkaTarget) copy = copy < 0 ? NumberOf(catalog, "species", n) : copy;
    for (const PreEvo& e : sPreEvo) copy = copy < 0 && e.target == s.key ? NumberOf(catalog, "species", e.name) : copy;
    if (copy < 0) copy = 1;
    std::ostringstream f;
    const auto num = [&](const char* field, uint32_t v) { f << ",\n    " << Quote(field) << ": " << v; };
    const auto arr = [&](const char* field, const std::vector<std::string>& values) {
      f << ",\n    " << Quote(field) << ": [";
      for (size_t i = 0; i < values.size(); i++) f << (i ? ", " : "") << values[i];
      f << "]";
    };
    const auto plainArr = [&](const char* field) {
      std::vector<std::string> v;
      for (uint32_t k = 0; k < Count(t, field); k++) v.push_back(std::to_string(Get(t, p, field, k)));
      arr(field, v);
    };
    f << "   " << Quote(keyOf[s.key]) << ": {\n    \"copy\": " << copy << ",\n    \"label\": " << Quote(s.label);
    for (const char* n : {"growDataId", "get", "sexRatio", "unk0", "giveExp", "initFriend", "height", "weight", "shout", "numPokemon", "numZukan"}) num(n, Get(t, p, n));
    plainArr("unk2");
    const uint32_t voice = Get(t, p, "voice");
    const uint8_t* xgSnd = snd.Row(voice);
    if (xgSnd != nullptr && !s.sndRow.empty() && std::equal(s.sndRow.begin(), s.sndRow.end(), xgSnd)) {
      num("voice", voice);
      num("nakigoeId", Get(t, p, "nakigoeId"));
    } else {
      notes.push_back("XG changed its cry row " + std::to_string(voice) + ": it has the cry of the species it copies");
    }
    const uint32_t mita = Get(t, p, "mitaFlag"), tuka = Get(t, p, "tukamaetaFlag");
    if (usedFlags.count(mita) == 0 && usedFlags.count(tuka) == 0) {
      num("mitaFlag", mita);
      num("tukamaetaFlag", tuka);
    } else {
      f << ",\n    \"dex\": \"own\"";
      notes.push_back("XG uses its Pokedex flags: it has two new ones");
    }
    plainArr("zokuseiDataId");
    {
      std::vector<std::string> v;
      for (uint32_t k = 0; k < Count(t, "tokuseiDataId"); k++) {
        const uint32_t a = Get(t, p, "tokuseiDataId", k) != 0 ? tr.MapAbility(Get(t, p, "tokuseiDataId", k)) : 0;
        v.push_back(std::to_string(k > 0 && !v.empty() && v[0] == std::to_string(a) ? 0 : a));
      }
      arr("tokuseiDataId", v);
    }
    uint32_t level[20] = {}, move[20] = {};
    for (uint32_t k = 0; k < 20 && k < Count(t, "waza.level"); k++) level[k] = Get(t, p, "waza.level", k), move[k] = Get(t, p, "waza.dataId", k);
    tr.MapLearnset(level, move);
    std::set<std::string> can;
    for (const std::string& n : s.levelMoveNames) can.insert(em::NameKey(n));
    for (uint32_t j = 0; j < Count(t, "wazaMcn"); j++)
      if (Get(t, p, "wazaMcn", j) != 0) can.insert(em::NameKey(xd::gen4::xg::XdMoveName(xd::gen4::xg::XdMachineMove(j))));
    for (uint32_t m = 0; m < Count(t, "teachWaza"); m++)
      if (Get(t, p, "teachWaza", m) != 0) can.insert(em::NameKey(xd::gen4::xg::XdMoveName(xd::gen4::xg::XdTutorMoveByMark(m))));
    for (uint32_t k = 0; k < 20; k++)
      if (move[k] != 0 && move[k] < tables.moves.size()) can.insert(em::NameKey(tables.moves[move[k]]));
    {
      std::vector<std::string> v;
      for (uint32_t j = 0; j < Count(t, "wazaMcn"); j++) {
        const bool tm = j < 50 && j < tables.machineMoves.size() && tables.machineMoves[j] < tables.moves.size();
        v.push_back(tm && can.count(em::NameKey(tables.moves[tables.machineMoves[j]])) != 0 ? "1" : "0");
      }
      arr("wazaMcn", v);
    }
    {
      std::vector<std::string> v;
      for (uint32_t m = 0; m < Count(t, "teachWaza"); m++) v.push_back(m < 12 && !xgTutorByMark[m].empty() && can.count(xgTutorByMark[m]) != 0 ? "1" : "0");
      arr("teachWaza", v);
    }
    {
      std::vector<std::string> v;
      for (int k = 0; k < 2; k++) {
        const int id = NumberOf(catalog, "item", s.heldItem[k]);
        if (!s.heldItem[k].empty() && id < 0) notes.push_back("XG has no item " + s.heldItem[k] + " (held by it in XD)");
        v.push_back(std::to_string(id < 0 ? 0 : id));
      }
      arr("itemDataId", v);
    }
    {
      std::vector<std::string> v;
      for (const std::string& n : s.eggMoves) {
        const int id = xgMove(n);
        if (id > 0 && v.size() < Count(t, "kowaza")) v.push_back(std::to_string(id));
      }
      while (v.size() < Count(t, "kowaza")) v.push_back("0");
      arr("kowaza", v);
    }
    plainArr("basisStatus");
    {
      std::vector<std::string> kind, buff, target;
      for (uint32_t k = 0; k < Count(t, "sinka.kind"); k++) {
        uint32_t kd = Get(t, p, "sinka.kind", k), bf = Get(t, p, "sinka.buff", k);
        std::string to = "0";
        if (kd != 0) {
          const std::string& n = s.sinkaTarget[k];
          const auto restored = keyOf.find(Title(n));
          const int xgNumber = NumberOf(catalog, "species", n);
          if (restored != keyOf.end()) to = Quote(restored->second);
          else if (xgNumber > 0) to = std::to_string(xgNumber);
          if (!s.sinkaItem[k].empty()) {
            const int item = NumberOf(catalog, "item", s.sinkaItem[k]);
            bf = item < 0 ? 0 : static_cast<uint32_t>(item);
          }
          if (to == "0" || (!s.sinkaItem[k].empty() && bf == 0)) {
            notes.push_back("its evolution into " + n + " is left out (XG has no such " + (to == "0" ? "species" : "item") + ")");
            kd = bf = 0, to = "0";
          }
        }
        kind.push_back(std::to_string(kd)), buff.push_back(std::to_string(bf)), target.push_back(to);
      }
      arr("sinka.kind", kind);
      arr("sinka.buff", buff);
      arr("sinka.pokemonDataId", target);
    }
    {
      std::vector<std::string> lv, mv;
      for (int k = 0; k < 20; k++) lv.push_back(std::to_string(level[k])), mv.push_back(std::to_string(move[k]));
      arr("waza.level", lv);
      arr("waza.dataId", mv);
    }
    plainArr("cgData.color");
    {
      std::vector<uint8_t> xgFace;
      bool same = !s.face.bytes.empty() && xgEntry("poke_face.fsys", s.face.member, xgFace) && xgFace == s.face.bytes;
      for (int k = 0; k < 2 && same; k++) {
        const uint8_t* xr = faces.Row(Get(t, p, "cgData.spriteId", k));
        same = xr != nullptr && !s.faceRows[k].empty() && std::equal(s.faceRows[k].begin(), s.faceRows[k].end(), xr);
      }
      if (same) plainArr("cgData.spriteId");
      else if (!s.faceFile.empty()) f << ",\n    \"face\": " << Quote(s.faceFile);
      else notes.push_back("no face picture on the plain disc");
    }
    {
      bool same = true;
      for (int k = 0; k < 2 && same; k++) {
        std::vector<uint8_t> xgIcon;
        same = !s.icon[k].bytes.empty() && xgEntry("poke_dance.fsys", s.icon[k].member, xgIcon) && xgIcon == s.icon[k].bytes;
      }
      if (same) plainArr("cgData.pokebodyId");
      else if (!s.iconFile.empty()) f << ",\n    \"icon\": " << Quote(s.iconFile);
      else notes.push_back("no box picture on the plain disc");
    }
    f << ",\n    \"model\": " << Quote(s.modelFile);
    const uint32_t typeName = Get(t, p, "typeName");
    bool typeShared = false;
    for (uint32_t r = 0; r < t->count && !typeShared; r++) {
      const uint8_t* row = species.Row(r);
      typeShared = row != nullptr && Get(t, row, "numPokemon") != 0 && Get(t, row, "typeName") == typeName;
    }
    const std::string relative = NameOf(catalog, "species", static_cast<uint32_t>(copy));
    const bool lower = HasLower(relative);
    const std::string name = lower ? Title(s.name) : s.name;
    f << ",\n    \"doc\": 0";
    if (typeShared) num("typeName", typeName);
    f << ",\n    \"text\": {\"name\": " << Quote(name);
    if (!typeShared && !s.typeNameText.empty()) f << ", \"typeName\": " << Quote(lower ? Title(s.typeNameText) : s.typeNameText);
    f << "}\n   }";
    add << (made.empty() ? "" : ",\n") << f.str();
    std::string line = keyOf[s.key] + " (XD's row " + std::to_string(s.row) + ", starts from XG's " + std::to_string(copy) + ")";
    for (const std::string& n : notes) line += "; " + n;
    made.push_back(line);
  }
  if (made.empty()) return leave("XG's rows of the four are not empty on this disc");
  sRowName = keyOf;
  std::ostringstream deckEdits;
  size_t deckEdited = 0;
  std::map<uint32_t, std::string> keyOfPlainRow;
  for (const Species& s : sSpecies)
    if (keyOf.count(s.key) != 0) keyOfPlainRow[s.row] = keyOf[s.key];
  for (const em::DataTable& dt : catalog.tables) {
    const std::string& n = dt.name;
    if (n.size() < 8 || n.compare(n.size() - 8, 8, "_pokemon") != 0 || Field(&dt, "pokemonID") == nullptr || Field(&dt, "wazaID") == nullptr) continue;
    TableBytes deck;
    if (!OpenTable(catalog, read, n.c_str(), deck)) continue;
    std::ostringstream rows;
    size_t here = 0;
    for (uint32_t r = 0; r < dt.count; r++) {
      const uint8_t* row = deck.Row(r);
      const uint32_t sp = Get(&dt, row, "pokemonID");
      const auto restored = keyOfPlainRow.find(sp);
      const uint8_t* xgSpecies = species.Row(sp);
      if (row == nullptr || restored == keyOfPlainRow.end() || xgSpecies == nullptr || Get(t, xgSpecies, "numPokemon") != 0) continue;
      uint32_t level[20] = {}, move[20] = {};
      for (uint32_t k = 0; k < 4 && k < Count(&dt, "wazaID"); k++) move[k] = Get(&dt, row, "wazaID", k), level[k] = move[k] != 0 ? 1 : 0;
      tr.MapLearnset(level, move);
      rows << (here ? ",\n" : "") << "  \"#" << r << "\": {\"pokemonID\": " << Quote(restored->second) << ", \"wazaID\": [" << move[0] << ", " << move[1]
           << ", " << move[2] << ", " << move[3] << "]}";
      std::fprintf(stderr, "[xg restore] %s row %u: XG left it on the empty row %u: now %s (moves %u %u %u %u)\n", n.c_str(), r, sp, restored->second.c_str(),
                   move[0], move[1], move[2], move[3]);
      here++;
    }
    if (here != 0) {
      deckEdits << (deckEdited ? ",\n" : "") << " " << Quote(n) << ": {\n" << rows.str() << "\n }";
      deckEdited++;
    }
  }
  size_t edited = 0;
  for (const PreEvo& e : sPreEvo) {
    const auto target = keyOf.find(e.target);
    const int x = NumberOf(catalog, "species", e.name);
    const uint8_t* row = x > 0 ? species.Row(static_cast<uint32_t>(x)) : nullptr;
    if (target == keyOf.end() || row == nullptr) continue;
    const uint32_t slots = Count(t, "sinka.kind");
    int freeSlot = -1;
    for (uint32_t k = 0; k < slots && freeSlot < 0; k++) freeSlot = Get(t, row, "sinka.kind", k) == 0 ? static_cast<int>(k) : -1;
    if (freeSlot < 0 || (e.kind == 6 || e.kind == 7)) {
      std::fprintf(stderr, "[xg restore] %s: no free evolution slot on XG's row %d (or it evolves by an item): it does not evolve into %s\n", e.name.c_str(), x, e.target.c_str());
      continue;
    }
    std::ostringstream kind, buff, to;
    for (uint32_t k = 0; k < slots; k++) {
      const bool here = static_cast<int>(k) == freeSlot;
      kind << (k ? ", " : "") << (here ? e.kind : Get(t, row, "sinka.kind", k));
      buff << (k ? ", " : "") << (here ? e.buff : Get(t, row, "sinka.buff", k));
      to << (k ? ", " : "") << (here ? Quote(target->second) : std::to_string(Get(t, row, "sinka.pokemonDataId", k)));
    }
    edits << (edited ? ",\n" : "") << "  \"#" << x << "\": {\"sinka.kind\": [" << kind.str() << "], \"sinka.buff\": [" << buff.str()
          << "], \"sinka.pokemonDataId\": [" << to.str() << "]}";
    std::fprintf(stderr, "[xg restore] %s (XG's row %d) evolves into %s again (kind %u, %u)\n", e.name.c_str(), x, target->second.c_str(), e.kind, e.buff);
    edited++;
  }
  em::DataModFile file;
  file.mod = kMod;
  file.modName = "XG: Venonat, Hypno, Furret and Hoppip";
  file.label = "xg_restore/species.json";
  file.builtIn = true;
  file.text = "{\n \"add\": {\n  \"pokemon\": {\n" + add.str() + "\n  }\n }" + (edited ? ",\n \"pokemon\": {\n" + edits.str() + "\n }" : std::string()) +
              (deckEdited ? ",\n" + deckEdits.str() : std::string()) + "\n}\n";
  if (std::getenv("XD_XG_RESTORE_LOG") != nullptr) std::fprintf(stderr, "[xg restore] data file:\n%s", file.text.c_str());
  for (const std::string& line : made) std::fprintf(stderr, "[xg restore] new row: %s\n", line.c_str());
  out.push_back(std::move(file));
  return true;
}

void AfterLoad(const em::LoadResult& result) {
  sSpotSets.clear();
  sSpotTables.clear();
  std::vector<std::pair<size_t, size_t>> ranges;
  if (sPrepared) {
    for (const SpotRow& s : sSpots) {
      const auto name = sRowName.find(s.key);
      uint32_t id = 0;
      for (const auto& r : result.addedRows)
        if (name != sRowName.end() && r.table == "pokemon_data" && r.mod == kMod && r.key == name->second) id = r.id;
      if (id == 0) {
        std::fprintf(stderr, "[xg restore] %s: no number, not added to %s\n", s.key.c_str(), s.table.c_str());
        continue;
      }
      const size_t first = sSpotSets.size();
      for (uint32_t b = 0; b < s.bytes.size(); b++) {
        if (b >= s.idOffset && b < s.idOffset + s.idSize) continue;
        sSpotSets.insert(sSpotSets.end(), {b, 1, s.bytes[b]});
      }
      sSpotSets.insert(sSpotSets.end(), {s.idOffset, s.idSize, id});
      ranges.emplace_back(first, (sSpotSets.size() - first) / 3);
      sSpotTables.push_back(s.table);
      std::fprintf(stderr, "[xg restore] %s (number %u) added to the Poke Spot list %s (the plain disc's row: levels %u-%u, steps and the plain chance %u)\n",
                   name->second.c_str(), id, s.table.c_str(), s.bytes.size() >= 8 ? s.bytes[0] : 0, s.bytes.size() >= 8 ? s.bytes[1] : 0,
                   s.bytes.size() >= 8 ? Be32(s.bytes.data() + 4) : 0);
    }
  }
  std::vector<XDExtraRow> rows;
  for (size_t i = 0; i < ranges.size(); i++)
    rows.push_back({sSpotTables[i].c_str(), 0xFFFFFFFFu, 1, -1, sSpotSets.data() + ranges[i].first * 3, ranges[i].second});
  PortXD_SetLateExtraRows(rows.data(), rows.size());
  constexpr uint32_t kSpotShare = 10;
  for (const char* spot : {"esabapokemondata_E1", "esabapokemondata_E2", "esabapokemondata_E3"}) {
    const bool has = std::find(sSpotTables.begin(), sSpotTables.end(), spot) != sSpotTables.end();
    PortXD_SetLateSpotShare(spot, has ? kSpotShare : 0);
  }
}

}
