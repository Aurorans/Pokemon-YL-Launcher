#include "data/xd_data_mods.h"
#include "data/common_rel.h"
#include "data/xd_flag_scan.h"
#include "data/xd_room_lib.h"
#include "disc_verify.h"
#include "data/xd_faces.h"
#include "data/xd_species.h"
#include "data/xd_sounds.h"
#include "i18n.h"
#include "xd_battle_models.h"
#include "xd_rulesets.h"
#include "xd_user_folder.h"
#include "xd_xg.h"
#include "xd_xg_restore.h"
#include "xd_playthrough_files.h"
#include "xd_script_effects.h"
#include "xd_randomizer.h"
#include "xd_extra_shadows.h"
#include "xd_starter.h"
#include "xd_added_rows.h"
#include "xd_gen4.h"
#include "xd_gen57.h"
#include "pack_tables.h"
#include "xd_gen_rules.h"
#include "xd_held_items.h"
#include "xd_gen4_xg.h"
//Sleep-Turns Implementation
#include "xd_virtual_sleep.h"
//END
#include "xd_deck_hidden_ability.h"
#include "xd_modern_types.h"
#include "xd_languages.h"
#include "xd_people_rows.h"
#include "xd_scripts.h"
#include "mod_automake.h"
#include "battle_replay.h"
#include "common_script.h"
#include "xd_mod_battle.h"
#include "xd_mod_assets.h"

#include <mods.h>
#include <mod_layout.h>
#include <mods_disc.h>
#include <port_disc.h>
#if defined(__ANDROID__) || defined(__linux__)
#include "../../../platform/os/include/port_low_arena.h"
#include <dlfcn.h>
#endif
#include <port_message.h>
#include <run_status.h>
#include <sdk_port.h>
#include <settings.h>

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>

void xd_heap_model_set_bigger_files(const std::vector<std::string>& list);
void xd_heap_model_pools_outside(bool want, void* (*alloc)(size_t size));
void xd_fsys_overflow(bool want, void* (*alloc)(size_t size));
void xd_layers_set_big_models(bool on);
namespace {
using engine::i18n::Tr;
std::string TrFmt(const char* format, ...) {
  va_list args, again;
  va_start(args, format);
  va_copy(again, args);
  const int n = std::vsnprintf(nullptr, 0, format, args);
  va_end(args);
  std::string out(static_cast<size_t>(n > 0 ? n : 0), '\0');
  if (n > 0) std::vsnprintf(out.data(), out.size() + 1, format, again);
  va_end(again);
  return out;
}
}

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

extern "C" {
struct XdPinPkx { uint32_t a, b; };
extern XdPinPkx pokemon_pkx_data[];
extern uint32_t pokemon_pkx_data_number;
}

#include "xd_hd_packs.h"
#include "xd_mods_reload.h"

namespace xd::pt {
bool BootWorldMods(std::vector<std::string>& ids);
std::map<std::string, std::map<std::string, std::string>> BootModChoices();
std::string BootRandomizer();
std::string RandomizerFixFrom();
void RandomizerFixChecked(bool used, const std::string& what);
bool BootGen4();
bool BootGen4Spots();
bool BootGen57();
int BootMaxGen();
int BootRuleGen();
bool BootHeldBattleItems();
int BootLearnsetGen();
bool BootModernTypes();
bool BootLooks(engine::rulesets::Looks& out);
void LooksMissing(const std::string& names);
void LooksLoaded(const std::string& key);
std::string LooksKeyOfBoot();
void RandomizerMade(const std::string& code);
const std::string& LoadedRandomizer();
std::string BootMoreShadows();
std::vector<std::string> BootEditorShadows();
void MoreShadowsMade(const std::string& text);
void AfterModsLoaded(const engine::mods::LoadResult& result, const std::filesystem::path& modsFolder,
                     const std::filesystem::path& listFile, const engine::mods::DiscView& disc);
}

namespace {
void TmTextsInLanguage(xd::randomizer::TextFix& fix, const engine::mods::DataCatalog& catalog, const engine::mods::EntryReader& read) {
  const xd::languages::Language* l = xd::languages::Active();
  if (fix.sources.empty() || l == nullptr || std::strcmp(l->id, "us") == 0 || !catalog.text.read) return;
  const std::string lang = l->id;
  const bool jp = lang == xd::languages::kJpId;
  std::vector<std::vector<uint8_t>> banks;
  for (const engine::mods::DataPlace& p : catalog.text.places) {
    if (p.language != (jp ? std::string() : lang) || p.archive == engine::mods::kProgramArchive) continue;
    std::vector<uint8_t> bytes;
    if (read(p.archive, p.entry, bytes) && p.offset < bytes.size()) banks.emplace_back(bytes.begin() + p.offset, bytes.end());
  }
  for (const std::string base : {"common_tbl", "table_res"}) {
    const std::string name = base + "_" + lang;
    const auto& pack = xd::languages::LoadedPack();
    std::ifstream in(jp ? xd::languages::JpTableFile(pack, name) : xd::languages::TableFile(pack, name), std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (!bytes.empty()) banks.push_back(std::move(bytes));
  }
  const auto text = [&](uint32_t id, std::string& out) {
    for (const auto& b : banks) {
      if (catalog.text.read(b.data(), b.size(), id, out)) return true;
    }
    return false;
  };
  std::map<uint32_t, std::string> made;
  size_t english = 0, fitted = 0;
  for (const auto& s : fix.sources) {
    std::string words;
    bool have;
    if (s.source == 0) {
      const auto w = s.words.find(lang);
      have = w != s.words.end() && !w->second.empty();
      if (have) words = w->second;
    } else {
      have = text(s.source, words) && !words.empty();
    }
    if (!have) {
      const auto e = fix.messages.find(s.own);
      if (e == fix.messages.end()) continue;
      made[s.own] = e->second;
      english++;
      std::fprintf(stderr, "[randomizer] TM text #%u: %s has no text #%u (the new move's): the English one\n", s.own, l->name, s.source);
      continue;
    }
    if (s.fit && !jp) {
      if (const std::string f = s.source == 0 ? xd::randomizer::FitPackMoveLines(words) : xd::randomizer::FitTmLines(words); !f.empty()) words = f, fitted++;
    }
    made[s.own] = words;
  }
  if (jp) {
    for (auto& [id, words] : made) fix.messages[id] = words;
  } else {
    fix.byLanguage[lang] = made;
  }
  std::fprintf(stderr, "[randomizer] TM texts in %s: %zu of %zu from its own words (%zu made to fit), %zu English\n", l->name, made.size() - english,
               fix.sources.size(), fitted, english);
}

bool MakeMoreShadows(const engine::mods::DataCatalog& catalog, const engine::mods::EntryReader& read, const std::string& text, const xd::randomizer::Result* rando,
                     std::vector<engine::mods::DataModFile>& out, std::string& error, std::set<uint32_t>& takenRows) {
  if (rando != nullptr) {
    const auto ti = rando->mod.tables.find("darkpokemon_shadow");
    if (ti != rando->mod.tables.end()) for (const auto& e : ti->second) takenRows.insert(e.first);
  }
  if (text.empty()) return true;
  namespace xr = xd::randomizer;
  xr::MoreShadowsPlan plan;
  if (!xr::ParseMoreShadows(text, plan)) {
    error = "More Shadow Pokemon: \"" + text + "\" is not an amount and a seed";
    return false;
  }
  const bool gen4 = xd::xg::Off(xd::xg::Feature::Gen4Pokemon) == nullptr && xd::gen4::Loaded();
  if (gen4 && !xr::LoadGen4Species(xd::gen4::PackFolder() / L"randomizer.txt", error)) return false;
  if (gen4) {
    if (const auto* tr = xd::gen4::xg::Active()) xr::TranslateGen4Species([tr](xr::Gen4Species& g) {
      tr->MapLearnset(g.level, g.move);
      for (uint32_t& a : g.abilities) a = tr->MapAbility(a);
      tr->MapTypes(g.name, g.types);
    });
  }
  const bool gen57 = gen4 && xd::gen57::Loaded();
  if (gen57 && !xr::LoadGen57Species(xd::gen57::PackFolder() / L"randomizer.txt", error)) return false;
  if (gen57) {
    if (const auto* tr = xd::gen4::xg::Active()) xr::TranslateGen57Species([tr](xr::Gen4Species& g) {
      tr->MapLearnset(g.level, g.move);
      for (uint32_t& a : g.abilities) a = tr->MapAbility(a);
      tr->MapTypes57(g.dex, g.types);
    });
  }
  engine::randomizer::ModOutput mod;
  if (!xr::GenerateMoreShadows(catalog, read, plan, rando, gen4, mod, error, gen57, nullptr, xd::rulegen::LearnsetsLoaded() >= 4 ? xd::rulegen::LearnsetsLoaded() : 0)) return false;
  if (const auto ti = mod.tables.find("darkpokemon_shadow"); ti != mod.tables.end()) for (const auto& e : ti->second) takenRows.insert(e.first);
  {
    const std::vector<xd::randomizer::ExtraShadowRow> extra = xd::randomizer::TakeExtraShadowRows(mod);
    for (const auto& r : extra) takenRows.insert(r.row);
    xd::shadowrows::Add(extra);
  }
  out.push_back({"more_shadows", "More Shadow Pokemon", "data/more_shadows.json", mod.ToJson("more shadows " + text), true});
  const std::filesystem::path folder = xd::CardRoot() / L"playthroughs" / L"more_shadows" / std::filesystem::path(text);
  std::error_code ec;
  if (!std::filesystem::exists(folder / "spoiler.txt", ec)) {
    std::filesystem::create_directories(folder, ec);
    std::string spoiler = "More Shadow Pokemon spoiler log\n\n";
    for (const std::string& line : mod.spoiler) spoiler += line + "\n";
    std::FILE* f = std::fopen((folder / "spoiler.txt").string().c_str(), "wb");
    if (f != nullptr) {
      std::fwrite(spoiler.data(), 1, spoiler.size(), f);
      std::fclose(f);
    }
  }
  std::fprintf(stderr, "[more shadows] %s: %zu number(s) changed (%s)\n", text.c_str(), mod.Count(), mod.spoiler.empty() ? "" : mod.spoiler.front().c_str());
  xd::pt::MoreShadowsMade(text);
  return true;
}

bool MakeEditorShadows(const engine::mods::DataCatalog& catalog, const engine::mods::EntryReader& read, const std::vector<std::string>& texts, const std::set<uint32_t>& takenRows,
                       std::vector<engine::mods::DataModFile>& out, std::string& error) {
  if (texts.empty()) return true;
  std::vector<xd::save::ShadowOrder> orders;
  for (const std::string& text : texts) {
    xd::save::ShadowOrder o;
    if (xd::save::ParseShadowOrder(text, o)) orders.push_back(o);
    else std::fprintf(stderr, "[saveedit shadows] \"%s\" is not a Shadow Pokemon order: left out\n", text.c_str());
  }
  engine::randomizer::ModOutput mod;
  std::vector<std::string> skipped;
  if (!xd::randomizer::GenerateEditorShadows(catalog, read, orders, takenRows, mod, error, &skipped)) return false;
  for (const std::string& s : skipped) std::fprintf(stderr, "[saveedit shadows] %s: left out\n", s.c_str());
  xd::shadowrows::Add(xd::randomizer::TakeExtraShadowRows(mod));
  if (mod.Count() == 0) return true;
  out.push_back({"saveedit_shadows", "Shadow Pokemon made by the save editor", "data/saveedit_shadows.json", mod.ToJson("save editor shadows"), true});
  for (const std::string& line : mod.spoiler) std::fprintf(stderr, "[saveedit shadows] %s\n", line.c_str());
  return true;
}

bool MakeLater(const engine::mods::DataCatalog& catalog, const engine::mods::EntryReader& read, const std::string& moreShadowsText, const xd::randomizer::Result* rando,
               const std::vector<std::string>& editorShadows, std::vector<engine::mods::DataModFile>& out, std::string& error) {
  std::set<uint32_t> taken;
  xd::shadowrows::Clear();
  if (!MakeMoreShadows(catalog, read, moreShadowsText, rando, out, error, taken)) return false;
  return MakeEditorShadows(catalog, read, editorShadows, taken, out, error);
}
}

namespace {
std::string sActive;
std::string sBattleMods;
std::string sBattleModsWhy;

bool BlocksReplay(const engine::mods::Manifest& m, const engine::mods::AppliesVerdict& v, std::string* why) {
  if (m.scripts && v.effective != engine::mods::Applies::AnyTime) {
    if (why) *why = "its scripts run in battles";
    return true;
  }
  if (v.effective != engine::mods::Applies::AnyTime) {
    if (why) *why = v.reason.empty() ? std::string("it changes game data a battle reads (tables, rules, added rows)") : v.reason;
    return true;
  }
  return false;
}
std::string sActiveBase;
std::string sExtraText;

bool ApplyProgramChanges(const std::vector<uint8_t>& program) {
  size_t size = 0;
  const uint8_t* dol = PortDisc_Dol(&size);
  uint8_t* mem1 = PortMem_MEM1();
  if (dol == nullptr || mem1 == nullptr || program.size() != size) return false;
  size_t changed = 0;
  for (size_t i = 0; i < size; i++) {
    if (program[i] == dol[i]) continue;
    uint32_t address = 0;
    if (!xd::data::DolOffsetToAddress(dol, size, static_cast<uint32_t>(i), address) || address < 0x80000000u ||
        address - 0x80000000u >= 0x01800000u) {
      return false;
    }
    mem1[address - 0x80000000u] = program[i];
    changed++;
  }
  std::fprintf(stderr, "[mods] main.dol: %zu byte(s) of its tables changed by data mods\n", changed);
  return true;
}
}

namespace {
uint32_t TocBe32(const uint8_t* p) {
  return static_cast<uint32_t>(p[0]) << 24 | static_cast<uint32_t>(p[1]) << 16 | static_cast<uint32_t>(p[2]) << 8 | p[3];
}
void TocPut32(uint8_t* p, uint32_t v) {
  p[0] = static_cast<uint8_t>(v >> 24), p[1] = static_cast<uint8_t>(v >> 16), p[2] = static_cast<uint8_t>(v >> 8), p[3] = static_cast<uint8_t>(v);
}
bool TocValid(const std::vector<uint8_t>& d, uint32_t& count, uint32_t& groups) {
  if (d.size() < 0x20) return false;
  count = TocBe32(d.data() + 8);
  groups = TocBe32(d.data() + 0x10);
  return groups >= 0x20 && groups <= d.size() && static_cast<uint64_t>(groups) + 16ull * count <= d.size();
}
bool ReadAll(const std::filesystem::path& p, std::vector<uint8_t>& out) {
  std::FILE* f = std::fopen(p.string().c_str(), "rb");
  if (f == nullptr) return false;
  uint8_t buf[65536];
  out.clear();
  for (size_t n; (n = std::fread(buf, 1, sizeof buf, f)) > 0;) out.insert(out.end(), buf, buf + n);
  std::fclose(f);
  return true;
}
std::vector<uint8_t> MergeToc(const std::vector<uint8_t>& lang, const std::vector<uint8_t>& other) {
  uint32_t lc = 0, lg = 0, oc = 0, og = 0;
  if (!TocValid(lang, lc, lg) || !TocValid(other, oc, og)) return {};
  std::vector<uint32_t> have;
  for (uint32_t i = 0; i < lc; i++) have.push_back(TocBe32(lang.data() + lg + 16 * i));
  std::vector<uint8_t> names(lang.begin() + 0x20, lang.begin() + lg), rows;
  uint32_t added = 0;
  for (uint32_t i = 0; i < oc; i++) {
    const uint8_t* g = other.data() + og + 16 * i;
    const uint32_t id = TocBe32(g), at = TocBe32(g + 4);
    if (std::find(have.begin(), have.end(), id) != have.end() || at >= other.size()) continue;
    uint8_t row[16] = {0};
    TocPut32(row, id);
    TocPut32(row + 4, static_cast<uint32_t>(0x20 + names.size()));
    for (size_t k = at; k < other.size() && other[k] != 0; k++) names.push_back(other[k]);
    names.push_back(0);
    rows.insert(rows.end(), row, row + 16);
    added++;
  }
  if (added == 0) return {};
  while (names.size() % 16 != 0) names.push_back(0);
  std::vector<uint8_t> out(lang.begin(), lang.begin() + 0x20);
  TocPut32(out.data() + 8, lc + added);
  TocPut32(out.data() + 0x10, static_cast<uint32_t>(0x20 + names.size()));
  out.insert(out.end(), names.begin(), names.end());
  out.insert(out.end(), lang.begin() + lg, lang.begin() + lg + 16 * lc);
  out.insert(out.end(), rows.begin(), rows.end());
  out.insert(out.end(), lang.begin() + lg + 16 * lc, lang.end());
  return out;
}
void MergeLanguageToc(engine::mods::LoadResult& result) {
  const xd::languages::Language* l = xd::languages::Active();
  if (std::strcmp(l->id, "us") == 0 || std::strcmp(l->id, "jp") == 0) return;
  if (const char* off = std::getenv("XD_LANGUAGE_TOC_MERGE"); off != nullptr && std::strcmp(off, "0") == 0) return;
  std::vector<uint8_t> lang;
  if (!ReadAll(xd::languages::LoadedPack().folder / (std::string("lang_") + l->id) / "files" / "GSfsys.toc", lang)) return;
  for (engine::mods::Replacement& r : result.files) {
    std::string lower = r.discPath;
    for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (lower != "gsfsys.toc") continue;
    std::vector<uint8_t> other;
    if (r.rebuilt ? (other = r.data, true) : ReadAll(r.file, other)) {
      if (other == lang) return;
      std::vector<uint8_t> merged = MergeToc(lang, other);
      if (merged.empty()) merged = lang;
      r.data = std::move(merged);
      r.rebuilt = true;
      r.file.clear();
      r.entries.clear();
      r.generated.clear();
      std::fprintf(stderr, "[languages] archive list: the language's, with the rows of %s added (%zu bytes)\n", r.from.empty() ? "the mods" : r.from.c_str(), r.data.size());
    }
    return;
  }
}

void RepairDuplicateTocIds(engine::mods::LoadResult& result) {
  xd::pack::TocGroupRemap().clear();
  for (engine::mods::Replacement& r : result.files) {
    std::string lower = r.discPath;
    for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (lower != "gsfsys.toc") continue;
    std::vector<uint8_t> d;
    if (r.rebuilt ? (d = r.data, true) : ReadAll(r.file, d)) {
      uint32_t count = 0, groups = 0;
      if (!TocValid(d, count, groups)) return;
      auto nameOf = [&](uint32_t i) {
        const uint32_t at = TocBe32(d.data() + groups + 16 * i + 4);
        std::string n;
        for (size_t k = at; at < d.size() && k < d.size() && d[k] != 0; k++) n.push_back(static_cast<char>(std::tolower(d[k])));
        return n;
      };
      auto isModel = [](const std::string& n) { return n.rfind("pkx_", 0) == 0; };
      uint32_t highest = 0;
      for (uint32_t i = 0; i < count; i++) highest = std::max(highest, TocBe32(d.data() + groups + 16 * i));
      std::map<uint32_t, uint32_t> firstOf;
      bool changed = false;
      for (uint32_t i = 0; i < count; i++) {
        const uint32_t id = TocBe32(d.data() + groups + 16 * i);
        const auto it = firstOf.find(id);
        if (it == firstOf.end()) {
          firstOf[id] = i;
          continue;
        }
        if (!isModel(nameOf(i)) || isModel(nameOf(it->second)) || xd::pack::TocGroupRemap().count(id) != 0) continue;
        const uint32_t fresh = ++highest;
        TocPut32(d.data() + groups + 16 * i, fresh);
        xd::pack::TocGroupRemap()[id] = fresh;
        changed = true;
        std::fprintf(stderr, "[mods] archive list: number %u was there twice (%s hid %s); the model archive now has %u\n", id,
                     nameOf(it->second).c_str(), nameOf(i).c_str(), fresh);
      }
      if (!changed) return;
      r.data = std::move(d);
      r.rebuilt = true;
      r.file.clear();
      r.entries.clear();
      r.generated.clear();
    }
    return;
  }
}
void AddLooksShinyArchives(engine::mods::LoadResult& result) {
  auto& noted = xd::pack::LooksShinyModels();
  noted.clear();
  auto lower = [](std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
  };
  auto bytesOf = [](const engine::mods::Replacement& r, std::vector<uint8_t>& out) { return r.rebuilt ? (out = r.data, true) : ReadAll(r.file, out); };
  engine::mods::Replacement* tocFile = nullptr;
  std::map<std::string, const engine::mods::Replacement*> byName;
  for (engine::mods::Replacement& r : result.files) {
    const std::string l = lower(r.discPath);
    if (l == "gsfsys.toc") tocFile = &r;
    byName[l] = &r;
  }
  if (tocFile == nullptr) return;
  std::vector<std::pair<std::string, const engine::mods::Replacement*>> shinies;
  for (const auto& [name, r] : byName) {
    if (name.rfind("pkx_g4_", 0) == 0 && name.size() > 14 && name.compare(name.size() - 7, 7, "_s.fsys") == 0 && r->from.rfind("extra-assets:", 0) == 0)
      shinies.push_back({name, r});
  }
  if (shinies.empty()) return;
  std::vector<uint8_t> d;
  uint32_t count = 0, groups = 0;
  if (!bytesOf(*tocFile, d) || !TocValid(d, count, groups)) return;
  std::map<std::string, uint32_t> idOf;
  std::set<uint32_t> ids;
  for (uint32_t i = 0; i < count; i++) {
    const uint32_t id = TocBe32(d.data() + groups + 16 * i), at = TocBe32(d.data() + groups + 16 * i + 4);
    std::string n;
    for (size_t k = at; k < d.size() && d[k] != 0; k++) n.push_back(static_cast<char>(std::tolower(d[k])));
    idOf[n] = id;
    ids.insert(id);
  }
  std::vector<uint8_t> names(d.begin() + 0x20, d.begin() + groups), rows;
  for (const auto& [name, r] : shinies) {
    const std::string stem = name.substr(0, name.size() - 7);
    const auto normal = byName.find(stem + ".fsys");
    const auto normalId = idOf.find(stem);
    const std::string layer = r->from.substr(0, r->from.find(','));
    std::vector<uint8_t> a;
    const char* why = nullptr;
    if (normal == byName.end() || normalId == idOf.end()) why = "the Gen 4 pack has no such species";
    else if (normal->second->from.find(layer) == std::string::npos) why = "another source shows this species";
    else if (!bytesOf(*r, a) || a.size() < 0x60 || std::memcmp(a.data(), "FSYS", 4) != 0) why = "not an archive";
    uint32_t group = 0, res = 0;
    if (why == nullptr) {
      group = TocBe32(a.data() + 8);
      const uint32_t table = TocBe32(a.data() + 0x40);
      const uint32_t hdr = table + 4 <= a.size() ? TocBe32(a.data() + table) : 0;
      res = hdr != 0 && hdr + 4 <= a.size() ? TocBe32(a.data() + hdr) : 0;
      if (group == 0 || res == 0) why = "no group or resource in it";
      else if (ids.count(group) != 0) why = "its group number is taken";
    }
    if (why != nullptr) {
      std::fprintf(stderr, "[looks] own shiny model %s: not used (%s)\n", name.c_str(), why);
      continue;
    }
    uint8_t row[16] = {0};
    TocPut32(row, group);
    TocPut32(row + 4, static_cast<uint32_t>(0x20 + names.size()));
    names.insert(names.end(), stem.begin(), stem.end());
    names.push_back('_'), names.push_back('s'), names.push_back(0);
    rows.insert(rows.end(), row, row + 16);
    ids.insert(group);
    noted.push_back({normalId->second, group, res, name});
  }
  if (noted.empty()) return;
  while (names.size() % 16 != 0) names.push_back(0);
  std::vector<uint8_t> out(d.begin(), d.begin() + 0x20);
  TocPut32(out.data() + 8, count + static_cast<uint32_t>(noted.size()));
  TocPut32(out.data() + 0x10, static_cast<uint32_t>(0x20 + names.size()));
  out.insert(out.end(), names.begin(), names.end());
  out.insert(out.end(), d.begin() + groups, d.begin() + groups + 16 * count);
  out.insert(out.end(), rows.begin(), rows.end());
  out.insert(out.end(), d.begin() + groups + 16 * count, d.end());
  tocFile->data = std::move(out);
  tocFile->rebuilt = true;
  tocFile->file.clear();
  tocFile->entries.clear();
  tocFile->generated.clear();
  std::fprintf(stderr, "[looks] own shiny models: %zu archive(s) added to the archive list (%s ...)\n", noted.size(), noted.front().archive.c_str());
}
}

extern "C" const char* PortXD_LanguageText(void);
extern "C" bool PortXD_LanguageMenuTable(void);

extern "C" const char* PortXD_DiscPath(void);

static void LogLowMemory(const char* when) {
#if defined(__ANDROID__) || defined(__linux__)
  PortLowStats st{};
  bool have = false;
#if defined(__ANDROID__)
  PortLow_GetStats(&st);
  have = true;
#else
  using StatsFn = void (*)(PortLowStats*);
  if (auto fn = reinterpret_cast<StatsFn>(dlsym(RTLD_DEFAULT, "PortLow_GetStats"))) fn(&st), have = true;
#endif
  if (have) {
    std::fprintf(stderr, "[low memory] %s: %llu MB in use below 4 GB in %llu blocks (the highest so far %llu MB); address space held %llu MB (highest %llu MB)\n",
                 when, static_cast<unsigned long long>(st.used >> 20), static_cast<unsigned long long>(st.blocks),
                 static_cast<unsigned long long>(st.usedPeak >> 20), static_cast<unsigned long long>(st.reserved >> 20),
                 static_cast<unsigned long long>(st.reservedPeak >> 20));
  }
#else
  (void)when;
#endif
}

extern "C" bool PortXD_LoadMods(void) {
  xd::helditems::AfterLoad({});
  //Sleep-Turns Implementation
  xd::deckhidden::Load({});  
  //END
  xd::virtualsleep::Load({});
  namespace em = engine::mods;
  const char* off = std::getenv("XD_MODS");
  if (off != nullptr && std::strcmp(off, "0") == 0) {
    std::fprintf(stderr, "[mods] XD_MODS=0: no mods\n");
    return true;
  }
  if (const char* why = xd::xg::Off(xd::xg::Feature::Mods)) {
    std::fprintf(stderr, "[mods] XG mode: no mods (%s)\n", why);
    return true;
  }
  const std::filesystem::path user = xd::SettingsFolder();
  em::LoadOptions options;
  options.modsFolder = user / L"mods";
  options.listFile = user / em::kListFile;
  const bool playerFilesReadOnly = xd::PlayerFilesReadOnly();
  options.listReadOnly = playerFilesReadOnly;
  options.disc = em::OpenDiscView();
  options.makeStale = xd::MakeStaleMod;
  options.autoMake = xd::AutoMakeMod;
  options.disc.gameId = em::MakeTarget(options.disc.gameId, xd::xg::Edition());
  {
    char key[2400];
    const bool haveKey = PortXD_DiscCacheKey(PortXD_DiscPath(), key, sizeof(key));
    xd::data::SetFlagScanCache(playerFilesReadOnly ? std::filesystem::path() : user / L"cache" / L"flag_scan.txt", haveKey ? key : "");
  }
  std::vector<em::LoadOptions::ExtraLayer> lookLayers;
  const std::filesystem::path modelsFolder = user / L"extra_assets" / xd::battle_models::kLayerId;
  bool modelsOn = false;
  std::vector<std::string> modelSources;
  {
    const engine::settings::BoolSetting models = engine::settings::Global().Bool(xd::battle_models::kSetting);
    engine::rulesets::Looks looks;
    const bool says = xd::pt::BootLooks(looks);
    modelSources = xd::rulesets::LayerOrderOf(looks, models.Valid() && models.Get());
    xd::pt::LooksLoaded(xd::pt::LooksKeyOfBoot());
    std::fprintf(stderr, "[looks] %s: %s%s\n", says ? "this playthrough" : "the player's setting", xd::rulesets::RankedText(looks, models.Valid() && models.Get()).c_str(),
                 looks.overrides.empty() ? "" : " (with pins for some species)");
    modelsOn = !modelSources.empty();
    std::set<std::string> xgOwn;
    if (xd::xg::On()) {
      for (const char* a : xd::xg::kOwnModelArchives) xgOwn.insert(a);
      if (modelsOn) std::fprintf(stderr, "[looks] XG: %zu model archives hold XG's own Pokemon (RoboGroudn, RoboKyogre, the Alolan Ninetales and Marowak): XG's own models kept\n", xgOwn.size());
    }
    {
      std::map<std::string, std::string> winner;
      std::map<std::string, size_t> perSource;
      for (const std::string& id : modelSources) {
        const xd::rulesets::SourceFolder* f = xd::rulesets::SourceLayer(id);
        if (f == nullptr) continue;
        std::error_code ec;
        for (const auto& e : std::filesystem::directory_iterator(user / L"extra_assets" / f->layerId / L"fsys", ec)) {
          if (e.is_directory(ec) && xgOwn.count(e.path().filename().string()) == 0) winner[e.path().filename().string()] = id;
        }
      }
      for (const auto& w : winner) perSource[w.second]++;
      std::string counts;
      for (const std::string& id : modelSources) counts += (counts.empty() ? "" : ", ") + id + " " + std::to_string(perSource[id]);
      if (!modelSources.empty()) std::fprintf(stderr, "[looks] model archives by source: %s (every other model: xd's own)\n", counts.c_str());
      if (std::getenv("XD_LOOKS_LOG") != nullptr) {
        for (const auto& w : winner) std::fprintf(stderr, "[looks] %s -> %s\n", w.first.c_str(), w.second.c_str());
      }
    }
    std::set<std::string> pinned;
    std::map<std::string, std::set<std::string>> pinBySource;
    if (!looks.overrides.empty()) {
      std::map<uint32_t, std::string> toc;
      size_t tocSize = 0;
      if (uint8_t* data = PortDisc_ReadOriginalFile("GSfsys.toc", &tocSize)) {
        auto be32 = [&](size_t o) { return o + 4 <= tocSize ? (uint32_t(data[o]) << 24 | uint32_t(data[o + 1]) << 16 | uint32_t(data[o + 2]) << 8 | data[o + 3]) : 0u; };
        const uint32_t n = be32(8), go = be32(0x10);
        for (uint32_t k = 0; k < n && go + 16 * (k + 1) <= tocSize; k++) {
          const uint32_t no = be32(go + 16 * k + 4);
          if (no < tocSize) toc[be32(go + 16 * k)] = std::string(reinterpret_cast<const char*>(data + no), strnlen(reinterpret_cast<const char*>(data + no), tocSize - no));
        }
        PortDisc_Free(data);
      }
      size_t dolSize = 0;
      const uint8_t* dol = PortDisc_Dol(&dolSize);
      std::map<int, uint32_t> modelRowOf;
      {
        std::vector<uint16_t> nats(1024);
        std::vector<uint32_t> pkx(1024);
        const int n = PortXD_DiscSpeciesModelRows(nats.data(), pkx.data(), 1024);
        for (int r = 1; r < n; r++) {
          const int d = nats[r];
          const bool home = (d >= 1 && d <= 251 && r == d) || (d >= 252 && d <= 386 && r >= 277 && r <= 411);
          if (home && modelRowOf.find(d) == modelRowOf.end()) modelRowOf[d] = pkx[r];
        }
        if (n < 0) std::fprintf(stderr, "[looks] pins: the disc's species table could not be read; pins not applied\n");
      }
      for (const auto& pin : looks.overrides) {
        const int nat = pin.first;
        std::string archive;
        uint32_t group = 0;
        uint8_t row[8] = {};
        const auto mr = modelRowOf.find(nat);
        if (nat >= 1 && nat <= 386 && mr != modelRowOf.end() && mr->second < 419 && dol != nullptr &&
            PortDol_Read(dol, dolSize, 0x8040D0A8u + 8u * mr->second, row, 8)) {
          group = uint32_t(row[0]) << 24 | uint32_t(row[1]) << 16 | uint32_t(row[2]) << 8 | row[3];
          const auto it = toc.find(group);
          if (it != toc.end()) { archive = it->second; for (char& c : archive) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); if (archive.size() < 5 || archive.compare(archive.size() - 5, 5, ".fsys") != 0) archive += ".fsys"; }
        }
        if (archive.empty()) { std::fprintf(stderr, "[looks] pin for species %d: no model archive known (group %u, toc entries %zu); not applied\n", nat, group, toc.size()); continue; }
        if (xgOwn.count(archive) != 0) { std::fprintf(stderr, "[looks] pin for species %d: %s holds an XG Pokemon's own model; not applied\n", nat, archive.c_str()); continue; }
        pinned.insert(archive);
        if (pin.second != "xd") pinBySource[pin.second].insert(archive);
        std::fprintf(stderr, "[looks] pin: species %d -> %s from %s\n", nat, archive.c_str(), pin.second.c_str());
      }
    }
    for (const std::string& id : modelSources) {
      const xd::rulesets::SourceFolder* f = xd::rulesets::SourceLayer(id);
      if (f == nullptr) continue;
      std::set<std::string> skip = pinned;
      skip.insert(xgOwn.begin(), xgOwn.end());
      em::LoadOptions::ExtraLayer layer{f->layerId, f->name, user / L"extra_assets" / f->layerId, {}, skip};
      lookLayers.push_back(layer);
    }
    for (const auto& pb : pinBySource) {
      const xd::rulesets::SourceFolder* f = xd::rulesets::SourceLayer(pb.first);
      if (f == nullptr) continue;
      em::LoadOptions::ExtraLayer layer{std::string("pins-") + f->layerId, std::string(f->name) + " (pinned species)", user / L"extra_assets" / f->layerId, pb.second, {}};
      lookLayers.push_back(layer);
      modelsOn = true;
    }
  }
  if (std::strcmp(xd::languages::Active()->id, "us") != 0) {
    const std::string name = std::string("Languages (") + xd::languages::Active()->name + ")";
    const std::string id = xd::languages::Active()->id;
    options.extraLayers.push_back({"languages", name, xd::languages::LoadedPack().FolderOf(id)});
    if (id != xd::languages::kJpId) {
      options.extraLayers.push_back({"languages-list", name + ", archive list",
                                     xd::languages::LoadedPack().folder / (std::string("lang_") + id)});
    }
    if (!PortXD_LanguageMenuTable()) {
      std::fprintf(stderr, "[languages] problem: the menu picture table of the pack could not be used\n");
    }
  }
  if (std::strcmp(xd::languages::Active()->id, "us") != 0) {
    const std::filesystem::path packFiles = xd::languages::LoadedPack().FolderOf(xd::languages::Active()->id) / "files";
    xd::rooms::SetSizeMeasure([packFiles](const std::string& file, const std::vector<uint8_t>& read, std::vector<uint8_t>& measure) {
      std::ifstream in(packFiles / file, std::ios::binary);
      if (!in) return false;
      const std::vector<uint8_t> pack((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      if (pack != read) return false;
      size_t size = 0;
      uint8_t* disc = PortDisc_ReadOriginalFile(file.c_str(), &size);
      if (disc == nullptr) return false;
      measure.assign(disc, disc + size);
      PortDisc_Free(disc);
      return true;
    });
  } else {
    xd::rooms::SetSizeMeasure(nullptr);
  }
  options.catalogForScripts = true;
  options.checkEntry = xd::data::CheckModEntry;
  options.finishRows = xd::data::BuildRooms;
  xd::people::Reset();
  options.prepareData = [](const em::DataCatalog& catalog, const em::EntryReader& read, em::DataModFile& file) {
    if (!file.builtIn && xd::people::UsesModelRows(file.text)) xd::people::ResolveRows(catalog, read, file.text, file.mod + " " + file.label);
  };
  options.dataCatalog = [](const em::EntryReader& read, em::DataCatalog& out, std::string& error) {
    if (!xd::data::BuildDataCatalog(read, out, error)) return false;
    if (const char* why = xd::xg::Off(xd::xg::Feature::DataAddRows)) {
      for (em::DataTable& t : out.tables) {
        t.addableBuiltIn = t.addable;
        if (t.name == "pokemon_data") {
          std::vector<std::string> kept;
          for (const std::string& k : t.assetKeys) {
            if (k == "face" || k == "icon" || k == "model") kept.push_back(k);
          }
          t.assetKeys = std::move(kept);
        } else if (t.name == "waza_data" || t.name == "item_data_prime") {
          t.assetKeys.clear();
        }
      }
      std::fprintf(stderr, "[mods] data mods: in this edition a new row's own %s\n", why);
    }
    return true;
  };
  options.looksOrSound = xd::playthrough::LooksOrSound;
  xd::scripteffects::Install();
  options.usePlaythroughMods = xd::pt::BootWorldMods(options.playthroughMods);
  {
    const char* inStory = std::getenv("XD_TEST_MODE_MOD_IN_STORY");
    options.skipModeOnly = !(inStory != nullptr && inStory[0] == '1' && std::getenv("XD_SETTINGS_DIR") != nullptr);
    if (const char* v = std::getenv("XD_MOD_MODE")) { options.modeMod = v; options.modeMod = options.modeMod.substr(0, options.modeMod.find('/')); }
  }
  em::SetChoiceValues(xd::pt::BootModChoices());
  {
    xd::modassets::Context assets;
    assets.assets = user / L"extra_assets";
    assets.playthrough = true;
    assets.gen57On = xd::pt::BootGen57();
    assets.gen4On = xd::pt::BootGen4() || assets.gen57On;
    options.assetCheck = xd::modassets::Checker(assets);
  }
  const std::string randomizerCode = xd::pt::BootRandomizer();
  const std::string moreShadowsText = xd::pt::BootMoreShadows();
  const std::vector<std::string> editorShadows = xd::pt::BootEditorShadows();
  xd::starter::SetPlan({});
  std::vector<em::DataModFile> gen4Files;
  xd::gen4::SetGen57Wanted(xd::pt::BootGen57());
  xd::gen4::Prepare(xd::pt::BootGen4(), xd::pt::BootGen4Spots(), options, gen4Files);
  xd::gen57::SetSpotsMaxGen(xd::pt::BootMaxGen());
  xd::gen57::Prepare(xd::pt::BootGen57(), xd::pt::BootGen4Spots(), options, gen4Files);
  xd::xg::restore::Prepare(options);
  for (em::LoadOptions::ExtraLayer& layer : lookLayers) options.extraLayers.push_back(std::move(layer));
  xd::faces::SetFaceRowsTaken(xd::gen4::ExtraRowCount("poke_face") + xd::gen57::ExtraRowCount("poke_face"));
  xd::data::SetFlagRowsTaken(xd::gen4::ExtraRowCount("flag_data") + xd::gen57::ExtraRowCount("flag_data"));
  {
    xd::species::Taken taken;
    taken.models = xd::gen4::ModelRowsTaken() + xd::gen57::ModelRowsTaken(), taken.waves = xd::gen4::WaveRowsTaken() + xd::gen57::WaveRowsTaken();
    taken.sndFiles = xd::gen4::ExtraRowCount("snd_file") + xd::gen57::ExtraRowCount("snd_file"), taken.sndData = xd::gen4::ExtraRowCount("snd_data") + xd::gen57::ExtraRowCount("snd_data");
    taken.flags = xd::gen4::ExtraRowCount("flag_data") + xd::gen57::ExtraRowCount("flag_data");
    xd::species::SetTaken(taken);
    xd::sound::SetTaken(taken.sndFiles, taken.sndData);
    {
      const char* cacheDir = std::getenv("XD_CACHE_DIR");
      const std::filesystem::path base = cacheDir != nullptr && cacheDir[0] != 0 ? std::filesystem::path(cacheDir) : xd::UserFolder();
      xd::sound::SetSongCache(base / L"song_cache");
      xd::sound::SetBusyHook([](bool busy) {
        PortRunStatus_SetWaitingForPlayer(busy);
        PortRunStatus_SetNote(busy ? "converting the mods' songs" : "");
      });
    }
  }
  xd::modern::Prepare(xd::pt::BootModernTypes(), xd::gen4::Loaded(), gen4Files);
  xd::rulegen::PrepareNumbers(xd::gen4::Loaded() ? xd::pt::BootRuleGen() : 3, gen4Files);
  {
    const char* file = std::getenv("XD_TEST_LAYER_DATA");
    if (file != nullptr && file[0] != 0 && std::getenv("XD_SETTINGS_DIR") != nullptr) {
      std::ifstream in(file, std::ios::binary);
      const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      if (!text.empty()) {
        gen4Files.push_back({"test_layer", "Test layer", "data/test_layer.json", text, true});
        std::fprintf(stderr, "[mods] test layer: %s\n", file);
      }
    }
  }
  xd::rulegen::PrepareLearnsets(xd::gen4::Loaded() ? xd::pt::BootLearnsetGen() : 3, gen4Files);

  if (xd::gen4::Loaded() && xd::pt::BootHeldBattleItems()) xd::helditems::Prepare(gen4Files);
  {
    std::string layers = "base disc";
    if (std::strcmp(xd::languages::Active()->id, "us") != 0) layers += std::string(" > Languages (") + xd::languages::Active()->name + ")";
    if (xd::gen4::Loaded()) layers += " > Gen 4 pack";
    if (xd::gen4::SpotsLoaded()) layers += " > Gen 4 Poke Spots";
    if (xd::gen57::SpotsLoaded()) layers += " > Gen 5-7 Poke Spots";
    if (xd::gen57::Loaded()) layers += " > Gen 5-7 pack";
    if (xd::xg::restore::Prepared()) layers += " > " + xd::xg::restore::LayerText();
    for (const std::string& id : modelSources) {
      if (const xd::rulesets::SourceFolder* f = xd::rulesets::SourceLayer(id)) layers += std::string(" > ") + f->name;
    }
    if (xd::modern::Loaded()) layers += " > Modern types (Fairy)";
    if (xd::rulegen::NumbersLoaded() >= 4) layers += " > Generation numbers (Gen " + std::to_string(xd::rulegen::NumbersLoaded()) + ")";
    if (xd::rulegen::LearnsetsLoaded() >= 4) layers += " > Level-up moves (Gen " + std::to_string(xd::rulegen::LearnsetsLoaded()) + ")";
    if (!randomizerCode.empty()) layers += " > Randomizer " + randomizerCode;
    std::fprintf(stderr, "[mods] built-in layers: %s (the player's data mods are applied AFTER all of them, the randomizer included, and win where they set the same number)\n",
                 layers.c_str());
  }
  if (!randomizerCode.empty() || !gen4Files.empty() || !moreShadowsText.empty() || !editorShadows.empty() || xd::xg::restore::Prepared()) {
    options.generateData = [randomizerCode, gen4Files, moreShadowsText, editorShadows](const em::DataCatalog& catalog, const em::EntryReader& read,
                                                       std::vector<em::DataModFile>& out, std::string& error) {
      namespace xr = xd::randomizer;
      if (xd::xg::On() && xd::gen4::Loaded()) {
        std::vector<em::DataModFile> packFiles = gen4Files;
        if (!xd::gen4::TranslateForXG(catalog, read, packFiles, error)) {
          error = "the Gen 4 Pokemon cannot be used on this XG disc: " + error;
          return false;
        }
        for (em::DataModFile& f : packFiles) out.push_back(std::move(f));
      } else {
        for (const em::DataModFile& f : gen4Files) out.push_back(f);
      }
      if (xd::xg::restore::Prepared()) {
        std::string why;
        if (!xd::xg::restore::MakeData(catalog, read, out, why)) std::fprintf(stderr, "[xg restore] not put back: %s\n", why.c_str());
      }
      {
        const int own = xd::rulegen::LearnsetsLoaded(), coded = randomizerCode.empty() ? 0 : xr::CodeLearnsetGen(randomizerCode);
        const int want = coded != 0 ? coded : own;
        xr::SetLearnsets(0, {});
        xr::SetPlaythroughLearnsets(coded == 0 && own >= 4 && !randomizerCode.empty());
        if (coded == 0 && own >= 4 && !randomizerCode.empty())
          std::fprintf(stderr, "[randomizer] the code names no level-up lists: natural moves from the playthrough's Gen %d lists\n", own);
        if (want >= 4) {
          xd::learnsets::Lists lists;
          std::string why;
          if (!xd::rulegen::LoadLearnsets(want, lists, &why)) {
            if (coded != 0) {
              error = "this randomizer code takes the Gen " + std::to_string(coded) + " level-up moves, but " + why;
              return false;
            }
          } else {
            xr::SetLearnsets(want, std::move(lists));
          }
        }
      }
      if (randomizerCode.empty()) return MakeLater(catalog, read, moreShadowsText, nullptr, editorShadows, out, error);
      engine::randomizer::Settings s;
      xr::ApplyStyle(s, xr::Style::Classic);
      bool seedOnly = false;
      if (!engine::randomizer::DecodeCode(xr::GetSchema(), randomizerCode, s, seedOnly, error)) return false;
      if (xd::xg::Off(xd::xg::Feature::Gen4Pokemon) != nullptr) { s.Set(xr::GetSchema(), "gen4", 0); s.Set(xr::GetSchema(), "gen57", 0); }
      if (xr::CodeIncludesGen4(randomizerCode) && xd::xg::Off(xd::xg::Feature::Gen4Pokemon) == nullptr) {
        if (!xd::gen4::Loaded()) {
          error = "this randomizer code includes the Gen 4 Pokemon, but their files are not available (made from your Pokemon "
                  "Battle Revolution disc on the launcher's Extra assets page)";
          return false;
        }
        if (!xr::LoadGen4Species(xd::gen4::PackFolder() / L"randomizer.txt", error)) return false;
        if (const auto* tr = xd::gen4::xg::Active()) xr::TranslateGen4Species([tr](xr::Gen4Species& g) {
          tr->MapLearnset(g.level, g.move);
          for (uint32_t& a : g.abilities) a = tr->MapAbility(a);
          tr->MapTypes(g.name, g.types);
        });
      }
      if (xr::CodeIncludesGen57(randomizerCode) && xd::xg::Off(xd::xg::Feature::Gen4Pokemon) == nullptr) {
        if (!xd::gen57::Loaded()) {
          error = "this randomizer code includes the Gen 5-7 Pokemon, but their files are not available (made from your Ultra Sun / Ultra "
                  "Moon dump on the launcher's Extra assets page)";
          return false;
        }
        if (!xr::LoadGen57Species(xd::gen57::PackFolder() / L"randomizer.txt", error)) return false;
        if (const auto* tr = xd::gen4::xg::Active()) xr::TranslateGen57Species([tr](xr::Gen4Species& g) {
          tr->MapLearnset(g.level, g.move);
          for (uint32_t& a : g.abilities) a = tr->MapAbility(a);
          tr->MapTypes57(g.dex, g.types);
        });
      }
      xr::Result r;
      std::string madeCode = randomizerCode;
      const xr::StarterBase* starterBase = xd::xg::On() ? &xr::kXGStarterBase : nullptr;
      if (const std::string fixFrom = xd::pt::RandomizerFixFrom(); !fixFrom.empty()) {
        engine::randomizer::Settings old;
        xr::ApplyStyle(old, xr::Style::Classic);
        bool oldSeedOnly = false;
        std::string oldError, fixError;
        xr::Result before;
        bool usable = engine::randomizer::DecodeCode(xr::GetSchema(), fixFrom, old, oldSeedOnly, oldError);
        if (usable && xd::xg::Off(xd::xg::Feature::Gen4Pokemon) != nullptr) { old.Set(xr::GetSchema(), "gen4", 0); old.Set(xr::GetSchema(), "gen57", 0); }
        usable = usable && xr::Generate(catalog, read, old, before, oldError, starterBase);
        if (!usable) {
          xd::pt::RandomizerFixChecked(false, "the old code could not be made: " + oldError);
          error = oldError;
          return false;
        }
        const bool fixedMade = xr::Generate(catalog, read, s, r, fixError, starterBase);
        const xr::MoveKindsFixDiff d = fixedMade ? xr::CompareMoveKindsFix(before, r) : xr::MoveKindsFixDiff{};
        if (fixedMade && d.ok) {
          const xr::MoveKindCount was = xr::CountMoveKinds(catalog, read, before), now = xr::CountMoveKinds(catalog, read, r);
          char line[512];
          std::snprintf(line, sizeof line,
                        "%s -> %s: %u TM move(s), %u TM description(s), %u TM text(s), %u tutor move(s) changed; the other %u number(s) and the "
                        "starter identical. TMs damaging/status %u/%u -> %u/%u, tutor %u/%u -> %u/%u",
                        fixFrom.c_str(), r.code.c_str(), d.tmMoves, d.tmDocs, d.texts, d.tutorMoves, d.same, was.tmDamaging, was.tmStatus,
                        now.tmDamaging, now.tmStatus, was.tutorDamaging, was.tutorStatus, now.tutorDamaging, now.tutorStatus);
          xd::pt::RandomizerFixChecked(true, line);
        } else {
          std::string why = fixedMade ? "it would change more than the TMs and the tutor:" : "the fixed code could not be made: " + fixError;
          for (const std::string& o : d.others) why += " " + o + ";";
          xd::pt::RandomizerFixChecked(false, why);
          r = std::move(before);
          s = old;
          madeCode = fixFrom;
        }
      } else if (!xr::Generate(catalog, read, s, r, error, starterBase)) {
        return false;
      }
      xd::starter::SetPlan(r.starter);
      TmTextsInLanguage(r.text, catalog, read);
      out.push_back({xr::kModId, "Randomizer", "data/randomizer.json", r.GameJson("randomizer " + r.code), true});
      const std::filesystem::path folder = xd::CardRoot() / L"playthroughs" / L"randomizer" / r.code;
      std::string writeError;
      std::error_code ec;
      if (!std::filesystem::exists(folder / "spoiler.txt", ec) && !xr::WriteMod(r, s, folder, writeError)) {
        std::fprintf(stderr, "[randomizer] could not write the spoiler log: %s\n", writeError.c_str());
      }
      std::fprintf(stderr, "[randomizer] %s: %zu number(s) changed (spoiler log: %ls)\n", r.code.c_str(), r.mod.Count(),
                   (folder / "spoiler.txt").wstring().c_str());
      xd::pt::RandomizerMade(madeCode);
      return MakeLater(catalog, read, moreShadowsText, &r, editorShadows, out, error);
    };
  }
  std::error_code ec;
  if (!playerFilesReadOnly) {
    std::filesystem::create_directories(options.modsFolder, ec);
  }

  em::LoadResult result = em::Load(options);
  {
    size_t rebuilt = 0, count = 0;
    for (const em::Replacement& r : result.files) rebuilt += r.data.size(), count += r.data.empty() ? 0 : 1;
    char when[160];
    std::snprintf(when, sizeof(when), "after the mods were loaded (%zu archive(s) rebuilt in memory, %zu MB)", count, rebuilt >> 20);
    LogLowMemory(when);
  }
  xd::modassets::Blocked() = result.assetBlocked;
  xd::modassets::NeededBy().clear();
  for (const em::Manifest& m : result.active) {
    if (!m.needsAssets.empty()) xd::modassets::NeededBy()[m.id] = em::AssetNames(m.needsAssets);
  }
  for (const em::LoadResult::AssetBlock& b : result.assetBlocked) xd::modassets::NeededBy()[b.id] = em::AssetNames(b.assets);
  xd_layers_set_big_models(result.biggerAny);
  xd_heap_model_set_bigger_files(result.biggerBuiltIn);
  xd_heap_model_pools_outside(!result.active.empty() || !result.files.empty(), [](size_t size) { return PortMem_LowAlloc(size, 32); });
  xd_fsys_overflow(!result.active.empty() || !result.files.empty(), [](size_t size) { return PortMem_LowAlloc(size, 32); });
  MergeLanguageToc(result);
  RepairDuplicateTocIds(result);
  AddLooksShinyArchives(result);
  xd::pt::AfterModsLoaded(result, options.modsFolder, options.listFile, options.disc);
  for (const em::Message& m : result.messages) {
    static const char* const kLabel[] = {"", "warning: ", "problem: "};
    std::fprintf(stderr, "[mods] %s%s\n", kLabel[static_cast<int>(m.level)], m.text.c_str());
  }
  for (const em::DataChange& c : result.dataChanges) {
    if (c.mod == xd::randomizer::kModId) continue;
    if (c.mod == "gen_learnsets") continue;
    std::fprintf(stderr, "[mods] data: %s #%u%s%s%s %s = %u (was %u; %s, %s)\n", c.table.c_str(), c.entry,
                 c.entryName.empty() ? "" : " (", c.entryName.c_str(), c.entryName.empty() ? "" : ")", c.field.c_str(), c.after,
                 c.before, c.mod.c_str(), c.where.c_str());
  }
  {
    size_t things = 0;
    std::string names;
    for (const em::ModOverride& o : result.dataOverrides) {
      if (o.layerMod != xd::randomizer::kModId && o.layerMod != "more_shadows" && o.layerMod != "saveedit_shadows") continue;
      things += o.count;
      if (names.find(o.modName) == std::string::npos) names += (names.empty() ? "" : ", ") + o.modName;
    }
    if (things != 0) {
      const std::string note = "Mods change " + std::to_string(things) + " thing(s) the randomizer set: " + names +
                               "; share the code together with these mods for the same game.";
      std::fprintf(stderr, "[randomizer] %s\n", note.c_str());
      const std::string code = xd::pt::LoadedRandomizer();
      if (!code.empty() && !playerFilesReadOnly) {
        const std::filesystem::path spoiler = xd::CardRoot() / L"playthroughs" / L"randomizer" / std::filesystem::path(code) / L"spoiler.txt";
        std::string text;
        if (std::ifstream in(spoiler, std::ios::binary); in) text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        if (!text.empty()) {
          static const std::string kMark = "\n== MODS CHANGE THE RANDOMIZER'S NUMBERS ==\n";
          if (const size_t at = text.find(kMark); at != std::string::npos) text.resize(at);
          text += kMark + note + "\n";
          if (std::ofstream out(spoiler, std::ios::binary | std::ios::trunc); out) { out << text; std::fprintf(stderr, "[randomizer] the note is in the spoiler log too: %ls\n", spoiler.wstring().c_str()); }
        }
      }
    }
  }
  if (result.listWritten) {
    std::fprintf(stderr, "[mods] wrote %ls\n", options.listFile.wstring().c_str());
  }
  if (result.listWriteSkipped) {
    std::fprintf(stderr, "[mods] %s (mods.ini)\n", xd::kPlayerFilesReadOnlyNote);
  }
  if (result.HasWarnings()) {
    PortMessage_Show(PORT_MESSAGE_WARNING, Tr("Pokemon XD - mods"),
                     TrFmt(Tr("Please check your mods:\n\n%s\n\nThe game starts with the mods that can be used. Mods are in %s, the "
                              "list of mods that are on in mods.ini next to it."),
                           result.ReportCapped(10).c_str(), reinterpret_cast<const char*>(options.modsFolder.u8string().c_str()))
                         .c_str());
  }
  if (!result.program.empty() && !ApplyProgramChanges(result.program)) {
    std::fprintf(stderr, "[mods] problem: the data mods' changes to main.dol's tables could not be used\n");
    PortMessage_Show(PORT_MESSAGE_WARNING, Tr("Pokemon XD - mods"),
                     Tr("The mods' changes to the game program's tables could not be used. The game starts without mods."));
    PortDisc_SetOverlay(nullptr, 0);
    return false;
  }
  if (!em::InstallOverlay(result)) {
    PortMessage_Show(PORT_MESSAGE_WARNING, Tr("Pokemon XD - mods"),
                     Tr("The mods' files could not be prepared (was a mod changed while the game started?). "
                        "The game starts without mods."));
    return false;
  }
  
  xd::deckhidden::Load(result.dataChanges);
//Sleep-Turns Implementatiom
  xd::virtualsleep::Load(result.dataChanges);
//END
  sActive = result.ActiveText();
  sBattleMods.clear();
  sBattleModsWhy.clear();
  for (size_t i = 0; i < result.active.size(); i++) {
    std::string why;
    const em::AppliesVerdict v = i < result.activeApplies.size() ? result.activeApplies[i] : em::AppliesVerdict{};
    if (!BlocksReplay(result.active[i], v, &why)) continue;
    const std::string id = result.active[i].id + (result.active[i].version.empty() ? "" : " " + result.active[i].version);
    sBattleMods += (sBattleMods.empty() ? "" : ", ") + id;
    sBattleModsWhy += (sBattleModsWhy.empty() ? "" : "; ") + id + " (" + why + ")";
  }
  xd::hd::SetPacks(xd::modreload::TexturePacksOf(result, options));
  {
    std::vector<em::Message> ignored;
    std::vector<std::string> notes;
    xd::common_script::Install(result, em::FindMods(options.modsFolder, ignored), options.disc.gameId, notes);
    for (const std::string& n : notes) std::fprintf(stderr, "[mods] warning: %s\n", n.c_str());
  }
  std::fprintf(stderr, "[mods] in use: %s\n", sActive.empty() ? "none" : sActive.c_str());
  if (!modelsOn) {
    sExtraText = "Battle Revolution models: off";
  } else {
    sExtraText.clear();
    std::string missing;
    for (auto it = modelSources.rbegin(); it != modelSources.rend(); ++it) {
      const xd::rulesets::SourceFolder* f = xd::rulesets::SourceLayer(*it);
      if (f == nullptr) continue;
      const em::LoadResult::LayerResult* layer = nullptr;
      for (const auto& l : result.extraLayers) if (l.id == f->layerId) layer = &l;
      const std::string name = f->name;
      std::string one;
      if (layer == nullptr || !layer->found) {
        one = name + ": on, but not made yet (no folder " + (user / L"extra_assets" / f->layerId).string() + ")";
        missing += (missing.empty() ? "" : ", ") + name;
      } else if (layer->files == 0) {
        one = name + ": on, but its folder has no files";
        missing += (missing.empty() ? "" : ", ") + name;
      } else {
        one = name + ": on, " + std::to_string(layer->files) + " files";
      }
      sExtraText += (sExtraText.empty() ? "" : "; ") + one;
    }
    if (!missing.empty()) {
      std::fprintf(stderr, "[looks] not found, skipped: %s (the next source in this playthrough's list shows instead)\n", missing.c_str());
      xd::pt::LooksMissing(missing);
    }
  }
  sExtraText += std::string("; ") + PortXD_LanguageText();
  for (const auto& layer : result.extraLayers) {
    if (layer.id == "languages") sExtraText += " (" + std::to_string(layer.files) + " files from the pack)";
  }
  std::fprintf(stderr, "[extra assets] %s\n", sExtraText.c_str());
  xd::gen4::AfterLoad(result);
  xd::gen57::AfterLoad(result);
  xd::helditems::AfterLoad(result);
  xd::xg::restore::AfterLoad(result);
  xd::added::Install(result);
  {
    std::vector<em::Message> ignored;
    std::vector<std::string> notes;
    xd::modbattle::Load(result, em::FindMods(options.modsFolder, ignored), options.disc.gameId, notes);
    for (const std::string& n : notes) std::fprintf(stderr, "[mods] problem: battle effects: %s\n", n.c_str());
  }
  xd::scripts::Install(result);
  xd::replay::HookBattles();
  sActiveBase = sActive;
  if (const std::string scripts = xd::scripts::ActiveText(); !scripts.empty()) {
    sActive += (sActive.empty() ? "" : "; ") + scripts;
    sBattleMods += (sBattleMods.empty() ? "" : "; ") + scripts;
  }
  if (const std::string battle = xd::modbattle::ActiveText(); !battle.empty()) {
    sActive += (sActive.empty() ? "" : "; ") + battle;
    sActiveBase += (sActiveBase.empty() ? "" : "; ") + battle;
    sBattleMods += (sBattleMods.empty() ? "" : "; ") + battle;
    sBattleModsWhy += (sBattleModsWhy.empty() ? "" : "; ") + std::string("battle effects (") + battle + ": their files change what a battle computes)";
  }
  xd::modreload::Remember(options, result);
  return true;
}

namespace xd::modreload {
std::vector<xd::hd::Pack> TexturePacksOf(const engine::mods::LoadResult& result, const engine::mods::LoadOptions& options) {
  namespace em = engine::mods;
  std::vector<em::Message> ignored;
  const std::vector<em::ModFolder> found = em::FindMods(options.modsFolder, ignored);
  std::vector<xd::hd::Pack> packs;
  for (const em::Manifest& m : result.active) {
    for (const em::ModFolder& f : found) {
      if (f.manifest.id != m.id) continue;
      if (f.texturePack) {
        packs.push_back({f.folder, f.manifest.name, f.looseFiles});
      } else {
        for (const std::filesystem::path& t : em::LayoutFolders(f.folder, options.disc.gameId, "textures")) {
          packs.push_back({t, f.manifest.name + " (textures)", false});
        }
      }
    }
  }
  return packs;
}
}

extern "C" void PortXD_SetActiveMods(const char* scriptsText) {
  sActive = sActiveBase;
  if (scriptsText != nullptr && scriptsText[0] != '\0') sActive += (sActive.empty() ? "" : "; ") + std::string(scriptsText);
}

extern "C" bool PortXD_BattleModelsFound(void) {
  static int found = -1;
  if (found < 0) {
    std::error_code ec;
    found = std::filesystem::is_directory(xd::SettingsFolder() / L"extra_assets" / xd::battle_models::kLayerId, ec) ? 1 : 0;
  }
  return found == 1;
}

extern "C" const char* PortXD_ExtraAssetsText(void) { return sExtraText.c_str(); }

extern "C" const char* PortXD_ActiveMods(void) { return sActive.c_str(); }
extern "C" const char* PortXD_BattleMods(void) { return sBattleMods.c_str(); }
extern "C" const char* PortXD_BattleModsWhy(void) { return sBattleModsWhy.c_str(); }
