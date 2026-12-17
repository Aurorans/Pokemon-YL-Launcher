#include "xd_spare.h"
#include "xd_data_mods.h"
#include <room_recipe.h>
#include "xd_flag_scan.h"

#include "dol_tables.h"

#include <data_table.h>
#include <port_disc.h>
#include <gs_formats.h>

#include <algorithm>
#include <cstdio>
#include <cctype>
#include <cstring>
#include <map>
#include <memory>
#include <set>

extern "C" size_t PortXD_DescribedTables(const TableDesc* const** out);

namespace xd::data {

namespace em = engine::mods;

namespace {

uint16_t be16(const uint8_t* p) { return static_cast<uint16_t>(p[0] << 8 | p[1]); }
uint32_t be32(const uint8_t* p) {
  return static_cast<uint32_t>(p[0]) << 24 | static_cast<uint32_t>(p[1]) << 16 | static_cast<uint32_t>(p[2]) << 8 | p[3];
}

struct RelGlobal {
  uint32_t address;
  const char* name;
};
const RelGlobal kRelGlobals[] = {
#define RELGLOBAL(addr, name) {addr, #name},
#include "relglobal_vars.inc"
#undef RELGLOBAL
};
const char* relglobal_name(uint32_t address) {
  for (const auto& g : kRelGlobals) {
    if (g.address == address) {
      return g.name;
    }
  }
  return nullptr;
}

struct Alias {
  const char* table;
  const char* alias;
};
uint32_t sFlagRowsTaken = 0;
const Alias kAliases[] = {
    {"pokemon_data", "pokemon"},     {"waza_data", "moves"},    {"item_data_prime", "items"},
    {"zokusei_data", "types"},       {"pokemon_seikaku_data", "natures"},
    {"flag_data", "flags"},          {"floordata", "floors"},  {"fight_encount_data", "battles"},  {"story_trainers", "trainers"},  {"story_pokemon", "trainer_pokemon"}, {"darkpokemon_shadow", "shadow_pokemon"},
    {"mailData", "mails"},
};
struct Values {
  const char* table;
  const char* field;
  const char* list;
};
const Values kValues[] = {
    {"pokemon_data", "zokuseiDataId", "type"},    {"pokemon_data", "itemDataId", "item"},
    {"pokemon_data", "kowaza", "move"},           {"pokemon_data", "waza.dataId", "move"},
    {"pokemon_data", "sinka.pokemonDataId", "species"},
    {"waza_data", "zokuseiDataId", "type"},
    {"esabapokemondata_E1", "id", "species"},     {"esabapokemondata_E2", "id", "species"},
    {"esabapokemondata_E3", "id", "species"},     {"esabapokemondata_EX", "id", "species"},
    {"*_pokemon", "pokemonID", "species"},        {"*_pokemon", "holdItem", "item"},
    {"*_pokemon", "wazaID", "move"},              {"*_pokemon", "seikakuID", "nature"},
    {"*_shadow", "darkWaza", "move"},             {"*_trainers", "trainerItem", "item"},
    {"darkPokemonList", "pokemonID", "species"},  {"item_waza_machine_no", "wazaID", "move"},
    {"shopGoods", "value", "item"},               {"wazaoshie_data", "id", "move"},
    {"floor_tresure_list", "item", "item"},
};
bool matches(const char* pattern, const std::string& table) {
  if (pattern[0] != '*') {
    return table == pattern;
  }
  const size_t n = std::strlen(pattern + 1);
  return table.size() >= n && table.compare(table.size() - n, n, pattern + 1) == 0;
}

em::DataField from_desc(const FieldDesc& d) {
  em::DataField f;
  f.name = d.name;
  f.offset = d.gcOffset;
  f.count = d.count;
  f.stride = d.gcStride;
  switch (d.kind) {
  case FIELD_U8: f.size = 1; break;
  case FIELD_U16: f.size = 2; break;
  case FIELD_U32:
  case FIELD_U32_IN_PTR: f.size = 4; break;
  case FIELD_PTR:
  case FIELD_ADDR32:
    f.size = 4;
    f.editable = false;
    f.note = "an address: the port fills it in";
    break;
  }
  return f;
}

struct Bank {
  const uint8_t* data;
  size_t size;
};

struct CommonRel {
  std::vector<uint8_t> file;
  RelModule rel{};
  bool ok = false;
  ~CommonRel() {
    if (ok) Rel_Free(&rel);
  }
};

size_t section_offset(const CommonRel& c, uint8_t section) {
  return static_cast<size_t>(c.rel.sections[section].data - c.file.data());
}

uint32_t ctrl_arg_bytes(uint8_t ctrl) {
  switch (ctrl) {
  case 7: case 9: case 56: case 82: case 83: case 84: case 91: case 92: return 1;
  case 8: return 4;
  }
  return 0;
}
bool bank_find(const uint8_t* b, size_t room, uint32_t id, uint32_t& index) {
  if (room < 0x10 || be16(b) != id >> 20) return false;
  const uint32_t count = be16(b + 4), sub = id & 0xFFFFF;
  if (0x10 + static_cast<size_t>(count) * 8 > room) return false;
  uint32_t lo = 0, hi = count;
  while (lo < hi) {
    const uint32_t mid = (lo + hi) >> 1, k = be32(b + 0x10 + mid * 8);
    if (k == sub) {
      index = mid;
      return true;
    }
    if (k < sub) lo = mid + 1;
    else hi = mid;
  }
  return false;
}
size_t text_end(const uint8_t* b, size_t room, size_t at) {
  for (size_t p = at; p + 2 <= room;) {
    const uint16_t ch = be16(b + p);
    p += 2;
    if (ch == 0) return p;
    if (ch == 0xFFFF) {
      if (p >= room) return 0;
      p += 1 + ctrl_arg_bytes(b[p]);
    }
  }
  return 0;
}
void put_utf8(std::string& out, uint32_t ch) {
  if (ch < 0x80) {
    out.push_back(static_cast<char>(ch));
  } else if (ch < 0x800) {
    out.push_back(static_cast<char>(0xC0 | ch >> 6));
    out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
  } else {
    out.push_back(static_cast<char>(0xE0 | ch >> 12));
    out.push_back(static_cast<char>(0x80 | (ch >> 6 & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
  }
}
bool bank_read(const uint8_t* b, size_t room, uint32_t id, std::string& out) {
  uint32_t index = 0;
  if (!bank_find(b, room, id, index)) return false;
  const size_t at = be32(b + 0x10 + index * 8 + 4), end = text_end(b, room, at);
  if (end == 0) return false;
  out.clear();
  static const char kHex[] = "0123456789ABCDEF";
  for (size_t p = at; p + 2 < end;) {
    const uint16_t ch = be16(b + p);
    p += 2;
    if (ch == 0xFFFF) {
      const uint32_t n = 1 + ctrl_arg_bytes(b[p]);
      out.push_back('{');
      for (uint32_t k = 0; k < n; k++) {
        if (k != 0) out.push_back(' ');
        out.push_back(kHex[b[p + k] >> 4]);
        out.push_back(kHex[b[p + k] & 15]);
      }
      out.push_back('}');
      p += n;
    } else if (ch == '{') {
      out += "{{";
    } else {
      put_utf8(out, ch);
    }
  }
  return true;
}
bool text_encode(const std::string& text, std::vector<uint8_t>& out) {
  out.clear();
  const auto unit = [&](uint32_t ch) {
    out.push_back(static_cast<uint8_t>(ch >> 8));
    out.push_back(static_cast<uint8_t>(ch));
  };
  for (size_t i = 0; i < text.size();) {
    const unsigned char c = static_cast<unsigned char>(text[i]);
    if (c == '{' && i + 1 < text.size() && text[i + 1] == '{') {
      unit('{');
      i += 2;
    } else if (c == '{') {
      const size_t close = text.find('}', i);
      if (close == std::string::npos) return false;
      std::vector<uint8_t> bytes;
      for (size_t k = i + 1; k < close;) {
        if (text[k] == ' ') {
          k++;
          continue;
        }
        if (k + 1 >= close || !std::isxdigit(static_cast<unsigned char>(text[k])) || !std::isxdigit(static_cast<unsigned char>(text[k + 1]))) return false;
        bytes.push_back(static_cast<uint8_t>(std::stoul(text.substr(k, 2), nullptr, 16)));
        k += 2;
      }
      if (bytes.empty() || bytes.size() != 1 + ctrl_arg_bytes(bytes[0])) return false;
      unit(0xFFFF);
      out.insert(out.end(), bytes.begin(), bytes.end());
      i = close + 1;
    } else if (c < 0x80) {
      unit(c);
      i++;
    } else if ((c & 0xE0) == 0xC0 && i + 1 < text.size()) {
      unit((c & 0x1F) << 6 | (text[i + 1] & 0x3F));
      i += 2;
    } else if ((c & 0xF0) == 0xE0 && i + 2 < text.size()) {
      const uint32_t ch = (c & 0x0F) << 12 | (text[i + 1] & 0x3F) << 6 | (text[i + 2] & 0x3F);
      if (ch == 0xFFFF || ch == 0) return false;
      unit(ch);
      i += 3;
    } else {
      return false;
    }
  }
  unit(0);
  return true;
}
bool bank_write(uint8_t* b, size_t room, const std::map<uint32_t, std::string>& texts, std::vector<uint32_t>& written,
                std::string& error) {
  written.clear();
  if (room < 0x10) return true;
  const uint32_t count = be16(b + 4);
  if (0x10 + static_cast<size_t>(count) * 8 > room) return true;
  std::map<uint32_t, std::vector<uint8_t>> mine;
  std::map<uint32_t, uint32_t> idOf;
  for (const auto& [id, text] : texts) {
    uint32_t index = 0;
    if (!bank_find(b, room, id, index)) continue;
    if (!text_encode(text, mine[index])) {
      error = "message #" + std::to_string(id) + " has a character or a {control code} the game's text can't hold";
      return false;
    }
    idOf[index] = id;
  }
  if (mine.empty()) return true;
  std::vector<std::pair<size_t, size_t>> freed, kept;
  for (uint32_t i = 0; i < count; i++) {
    const size_t at = be32(b + 0x10 + i * 8 + 4), end = text_end(b, room, at);
    if (end == 0) {
      if (mine.count(i) != 0) {
        error = "message #" + std::to_string(idOf[i]) + "'s text on the disc is damaged";
        return false;
      }
      continue;
    }
    (mine.count(i) != 0 ? freed : kept).emplace_back(at, end);
  }
  std::vector<bool> isFree(room, false);
  for (const auto& [a, e] : freed) std::fill(isFree.begin() + a, isFree.begin() + e, true);
  for (const auto& [a, e] : kept) std::fill(isFree.begin() + a, isFree.begin() + e, false);
  std::vector<std::pair<size_t, size_t>> runs;
  size_t total = 0;
  for (size_t p = 0; p < room;) {
    if (!isFree[p]) {
      p++;
      continue;
    }
    size_t e = p;
    while (e < room && isFree[e]) e++;
    runs.emplace_back(p, e - p);
    total += e - p;
    p = e;
  }
  std::vector<uint32_t> order;
  size_t need = 0;
  for (const auto& [index, bytes] : mine) {
    order.push_back(index);
    need += bytes.size();
  }
  std::stable_sort(order.begin(), order.end(), [&](uint32_t x, uint32_t y) { return mine[x].size() > mine[y].size(); });
  std::vector<std::pair<uint32_t, size_t>> placed;
  for (uint32_t index : order) {
    const size_t n = mine[index].size();
    size_t best = runs.size();
    for (size_t r = 0; r < runs.size(); r++) {
      if (runs[r].second >= n && (best == runs.size() || runs[r].second < runs[best].second)) best = r;
    }
    if (best == runs.size()) {
      error = "the new texts need " + std::to_string(need) + " bytes, the messages they replace hold " + std::to_string(total) +
              " (texts can only be as long, together, as the ones they replace)";
      return false;
    }
    placed.emplace_back(index, runs[best].first);
    runs[best].first += n;
    runs[best].second -= n;
  }
  for (const auto& [a, e] : freed) {
    for (size_t p = a; p < e; p++) {
      if (isFree[p]) b[p] = 0;
    }
  }
  for (const auto& [index, at] : placed) {
    std::copy(mine[index].begin(), mine[index].end(), b + at);
    uint8_t* o = b + 0x10 + index * 8 + 4;
    o[0] = static_cast<uint8_t>(at >> 24);
    o[1] = static_cast<uint8_t>(at >> 16);
    o[2] = static_cast<uint8_t>(at >> 8);
    o[3] = static_cast<uint8_t>(at);
    written.push_back(idOf[index]);
  }
  return true;
}

void add_common_rel(CommonRel& c, em::DataCatalog& out, std::vector<Bank>& banks, const char* archive = "common.fsys",
                    const char* entry = "common_rel") {
  RelPrologStore all[512];
  const int n = Rel_ReadPrologStores(&c.rel, all, 512);
  if (n < 0) {
    return;
  }
  std::map<std::string, RelPrologStore> stores;
  for (int i = 0; i < n; i++) {
    const char* name = relglobal_name(all[i].dolAddress);
    if (name != nullptr && all[i].isRelAddress && all[i].section < c.rel.numSections && c.rel.sections[all[i].section].data != nullptr) {
      stores.emplace(name, all[i]);
    }
  }
  const auto count_of = [&](const std::string& table, uint32_t& count) {
    const auto it = stores.find(table + "_number");
    if (it == stores.end()) return false;
    const RelSection& s = c.rel.sections[it->second.section];
    if (it->second.offset + 4 > s.size) return false;
    count = be32(s.data + it->second.offset);
    return true;
  };
  const auto extent_of = [&](const RelPrologStore& at) {
    uint32_t next = c.rel.sections[at.section].size;
    for (const auto& [name, s] : stores) {
      if (s.section == at.section && s.offset > at.offset) next = std::min(next, s.offset);
    }
    return next - at.offset;
  };

  const TableDesc* const* descs = nullptr;
  const size_t numDescs = PortXD_DescribedTables(&descs);
  for (size_t k = 0; k < numDescs; k++) {
    const TableDesc* d = descs[k];
    const auto it = stores.find(d->name);
    if (it == stores.end()) continue;
    em::DataTable t;
    t.name = d->name;
    t.entrySize = d->gcSize;
    if (!count_of(t.name, t.count)) {
      t.count = extent_of(it->second) / d->gcSize;
    }
    if (static_cast<uint64_t>(it->second.offset) + static_cast<uint64_t>(t.count) * t.entrySize > c.rel.sections[it->second.section].size) {
      continue;
    }
    t.places.push_back({archive, entry, static_cast<uint32_t>(section_offset(c, it->second.section) + it->second.offset)});
    bool anyEditable = false;
    for (uint32_t i = 0; i < d->numFields; i++) {
      t.fields.push_back(from_desc(d->fields[i]));
      anyEditable |= t.fields.back().editable;
    }
    if (!anyEditable) continue;
    if (t.name == "pokemon_data") {
      static const char* const kStats[] = {"maxHp", "phyAtk", "phyDef", "speAtk", "speDef", "nimbleness"};
      for (uint32_t set = 0; set < 2; set++) {
        for (uint32_t s = 0; s < 6; s++) {
          em::DataField f;
          f.name = "basisStatus[" + std::to_string(set) + "]." + kStats[s];
          f.size = 2;
          f.offset = 0x8E + set * 12 + s * 2;
          f.note = "the same number as basisStatus[" + std::to_string(set * 6 + s) + "]";
          t.fields.push_back(f);
        }
      }
      t.entryNames = "species";
    } else if (t.name == "waza_data") {
      t.entryNames = "move";
    } else if (t.name == "item_data_prime") {
      t.entryNames = "item_entry";
    } else if (t.name == "zokusei_data") {
      t.entryNames = "type";
    } else if (t.name == "pokemon_seikaku_data") {
      t.entryNames = "nature";
    }
    out.tables.push_back(std::move(t));
  }

  const auto res = stores.find("table_res");
  if (res != stores.end()) {
    const RelReloc* r = Rel_FindReloc(&c.rel, res->second.section, res->second.offset + 4);
    if (r != nullptr && r->type == REL_R_ADDR32 && r->module == c.rel.id && r->targetSection < c.rel.numSections &&
        c.rel.sections[r->targetSection].data != nullptr && r->addend + 0x10 <= c.rel.sections[r->targetSection].size) {
      banks.push_back({c.rel.sections[r->targetSection].data + r->addend, c.rel.sections[r->targetSection].size - r->addend});
      out.text.places.push_back({archive, entry, static_cast<uint32_t>(section_offset(c, r->targetSection) + r->addend)});
      out.text.read = bank_read;
      out.text.write = bank_write;
    }
  }
}

std::string message(const std::vector<Bank>& banks, uint32_t key) {
  if (key == 0) return "";
  const uint32_t group = key >> 20, sub = key & 0xFFFFF;
  for (const Bank& b : banks) {
    if (be16(b.data) != group) continue;
    const uint32_t count = be16(b.data + 4);
    if (b.size != 0 && 0x10 + static_cast<size_t>(count) * 8 > b.size) continue;
    uint32_t lo = 0, hi = count;
    while (lo < hi) {
      const uint32_t mid = (lo + hi) >> 1;
      const uint32_t k = be32(b.data + 0x10 + mid * 8);
      if (k == sub) {
        const uint32_t at = be32(b.data + 0x10 + mid * 8 + 4);
        std::string out;
        bool swapped = false;
        for (size_t i = 0; i < 256; i++) {
          if (b.size != 0 && at + i * 2 + 2 > b.size) break;
          const uint8_t* p = b.data + at + i * 2;
          uint16_t ch = be16(p);
          if (ch == 0xFFFF) {
            swapped = !swapped;
            if (!out.empty() && out.back() != ' ') out.push_back(' ');
            continue;
          }
          if (swapped) ch = static_cast<uint16_t>((ch << 8) | (ch >> 8));
          if (ch == 0) break;
          if (ch < 0x20) ch = ' ';
          if (ch == ' ' && (out.empty() || out.back() == ' ')) continue;
          if (ch < 0x80) {
            out.push_back(static_cast<char>(ch));
          } else if (ch < 0x800) {
            out.push_back(static_cast<char>(0xC0 | ch >> 6));
            out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
          } else {
            out.push_back(static_cast<char>(0xE0 | ch >> 12));
            out.push_back(static_cast<char>(0x80 | (ch >> 6 & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
          }
        }
        while (!out.empty() && out.back() == ' ') out.pop_back();
        return out;
      }
      if (k < sub) lo = mid + 1;
      else hi = mid;
    }
  }
  return "";
}

const em::DataTable* table_named(const em::DataCatalog& c, const char* name) {
  for (const em::DataTable& t : c.tables) {
    if (t.name == name) return &t;
  }
  return nullptr;
}

void add_names(em::DataCatalog& out, const CommonRel& c, const std::vector<Bank>& banks, const char* table,
               uint32_t nameOffset, const char* list, int ppOffset = -1) {
  const em::DataTable* t = table_named(out, table);
  if (t == nullptr || nameOffset + 4 > t->entrySize) return;
  em::NameList names{list, {}};
  for (uint32_t i = 0; i < t->count; i++) {
    const std::string n = message(banks, be32(c.file.data() + t->places[0].offset + i * t->entrySize + nameOffset));
    if (!n.empty()) names.names.emplace_back(n, i);
  }
  if (ppOffset >= 0 && static_cast<uint32_t>(ppOffset) < t->entrySize) {
    auto placeholder = [&](uint32_t row) { return c.file[t->places[0].offset + row * t->entrySize + ppOffset] <= 1; };
    std::map<std::string, std::vector<size_t>> slots;
    for (size_t k = 0; k < names.names.size(); k++) slots[names.names[k].first].push_back(k);
    for (const auto& [name, at] : slots) {
      if (at.size() < 2) continue;
      std::vector<std::pair<std::string, uint32_t>> group;
      for (size_t k : at) group.push_back(names.names[k]);
      std::stable_partition(group.begin(), group.end(), [&](const auto& e) { return !placeholder(e.second); });
      for (size_t g = 0; g < at.size(); g++) names.names[at[g]] = group[g];
    }
  }
  out.lists.push_back(std::move(names));
}

struct DeckChunk {
  std::string id;
  uint32_t offset, size, count;
};
bool read_chunks(const std::vector<uint8_t>& d, std::vector<DeckChunk>& out) {
  if (d.size() < 0x10 || std::memcmp(d.data(), "DECK", 4) != 0) return false;
  const uint32_t end = std::min<uint32_t>(be32(d.data() + 4), static_cast<uint32_t>(d.size()));
  for (uint32_t p = 0x10; p + 0x10 <= end;) {
    const uint32_t size = be32(d.data() + p + 4);
    if (size < 0x10 || p + size > end) return false;
    out.push_back({std::string(reinterpret_cast<const char*>(d.data() + p), 4), p, size, be32(d.data() + p + 8)});
    p += size;
  }
  return true;
}

em::DataField field(const char* name, uint8_t size, uint32_t offset, uint32_t count = 1, uint8_t shift = 0, uint8_t width = 0,
                    const char* note = "") {
  em::DataField f;
  f.name = name;
  f.size = size;
  f.offset = offset;
  f.count = count;
  f.bitShift = shift;
  f.bitWidth = width;
  f.note = note;
  return f;
}

std::vector<em::DataField> trainer_fields() {
  std::vector<em::DataField> f = {
      field("msgOffset", 2, 0x00, 1, 0, 0, "where the trainer's ID text starts (DSTR)"),
      field("unk2", 1, 0x02, 2),
      field("darkPokemonFlags", 1, 0x04, 1, 0, 0, "bit i (1, 2, 4, 8, 16, 32) on: pokemonDataID[i] is a shadow_pokemon number"),
      field("trainerKind", 1, 0x05),
      field("trainerName", 2, 0x06, 1, 0, 0, "a message ID"),
      field("trainerItem", 2, 0x08, 4),
      field("trainerPKX", 2, 0x10),
      field("introWZX", 2, 0x12),
      field("trainerMsg", 2, 0x14, 4, 0, 0, "message IDs"),
      field("pokemonDataID", 2, 0x1C, 6, 0, 0, "the team: entry numbers of this deck's _pokemon table (or shadow_pokemon)"),
      field("aiID", 2, 0x28, 1, 0, 0, "entry number of this deck's _ai table"),
      field("fixedActionID", 2, 0x2A),
      field("comboID", 2, 0x2C, 4),
      field("comboActive", 1, 0x34, 4),
  };
  f[0].editable = false;
  return f;
}
std::vector<em::DataField> pokemon_fields() {
  em::DataField hidden = field("hiddenAbility", 1, 0, 1, 0, 1, "select this individual's hidden ability under Gen 5-7 rules");
  hidden.runtimeBool = true;
  return {
      field("pokemonID", 2, 0x00, 1, 0, 0, "species number"),
      field("level", 1, 0x02),
      field("friendLevel", 1, 0x03),
      field("holdItem", 2, 0x04),
      field("role", 1, 0x06),
      field("keyPlayer", 1, 0x07),
      field("statusRnd", 1, 0x08, 6, 0, 0, "individual values (HP, Atk, Def, SpA, SpD, Spe)"),
      field("statusEffort", 1, 0x0E, 6, 0, 0, "effort values (same order)"),
      field("wazaID", 2, 0x14, 4, 0, 0, "moves"),
      field("unk1C", 1, 0x1C),
      field("comboPartnerAll", 1, 0x1D),
      field("seikakuID", 1, 0x1E, 1, 3, 5, "nature"),
      field("sex", 1, 0x1E, 1, 1, 2),
      field("tokuseiFlag", 1, 0x1E, 1, 0, 1, "which of the species' two abilities"),
      field("randomSetting", 1, 0x1F, 1, 7, 1),
      field("unk1F", 1, 0x1F, 1, 0, 7),
      hidden,
  };
}
std::vector<em::DataField> shadow_fields() {
  return {
      field("worth", 1, 0x00),
      field("snatchRatio", 1, 0x01, 1, 0, 0, "catch rate"),
      field("playerLevel", 1, 0x02),
      field("scenarioPokemon", 1, 0x03, 1, 7, 1),
      field("unk3", 1, 0x03, 1, 0, 7),
      field("deckPokemonID", 4, 0x04, 1, 0, 0, "entry number of the Pokemon in the deck of the trainer using it (story_pokemon...)"),
      field("initDarkPoint", 2, 0x08, 1, 0, 0, "heart gauge at the start"),
      field("bonusExp", 2, 0x0A),
      field("darkWaza", 2, 0x0C, 4, 0, 0, "Shadow moves"),
      field("revers", 1, 0x14),
      field("underTakerFlag", 1, 0x15),
      field("unk16", 1, 0x16, 2),
  };
}
std::vector<em::DataField> ai_fields() {
  std::vector<em::DataField> f;
  static const char* const kByte0[] = {"selectRandomPokemon", "notSameWeekPoint", "order", "selectAceBoss",
                                       "respectKeyPlayer", "attrDetermination", "abilityDetermination", "calcWazaDamage"};
  static const char* const kByte1[] = {"selectRandomDefence", "selectRandomWaza", "respectWazaAssmntVal", "respectRole",
                                       "respectWazaHit", "respectWazaRiskJudge", "respectPokemonCondJuge", "unk1_0"};
  for (int i = 0; i < 8; i++) f.push_back(field(kByte0[i], 1, 0x00, 1, static_cast<uint8_t>(7 - i), 1));
  for (int i = 0; i < 8; i++) f.push_back(field(kByte1[i], 1, 0x01, 1, static_cast<uint8_t>(7 - i), 1));
  f.push_back(field("unk2", 1, 0x02, 2));
  f.push_back(field("statusDetermVal.max", 1, 0x04, 8, 4, 4));
  f.push_back(field("statusDetermVal.min", 1, 0x04, 8, 0, 4));
  static const char* const kRates[] = {"statusDetermValTotalMax", "statusDetermValTotalMin", "pokeChgRate", "itemUseRate",
                                       "hitRate", "annihilateDetermRate", "lowHPDetermRate", "lastPPDetermRate"};
  for (int i = 0; i < 8; i++) f.push_back(field(kRates[i], 1, static_cast<uint32_t>(0x0C + i)));
  f.push_back(field("attrTypeID", 1, 0x14, 2));
  f.push_back(field("attrTypeParam", 1, 0x16, 2));
  f.push_back(field("wazaKindID", 2, 0x18, 2));
  f.push_back(field("wazaKindParam", 1, 0x1C, 2));
  f.push_back(field("totalCorrection", 1, 0x1E));
  f.push_back(field("unk1F", 1, 0x1F));
  return f;
}

const char* const kLanguageIds[] = {"fr", "ge", "it", "sp"};
std::string language_copy_name(const std::string& archive, const char* id) {
  const size_t dot = archive.rfind('.');
  return dot == std::string::npos ? archive + "_" + id : archive.substr(0, dot) + "_" + id + archive.substr(dot);
}
void add_decks(const em::EntryReader& read, em::DataCatalog& out) {
  static const char* const kDecks[] = {"Story", "Colosseum", "Hundred", "Imasugu", "Virtual", "Bingo", "Sample", "DarkPokemon"};
  static const char* const kArchives[] = {"deck_archive.fsys", "common.fsys"};
  struct Kind {
    const char* chunk;
    const char* suffix;
    uint32_t size;
    std::vector<em::DataField> (*fields)();
  };
  static const Kind kKinds[] = {{"DTNR", "_trainers", 0x38, trainer_fields},
                                {"DPKM", "_pokemon", 0x20, pokemon_fields},
                                {"DDPK", "_shadow", 0x18, shadow_fields},
                                {"DTAI", "_ai", 0x20, ai_fields}};
  for (const char* deck : kDecks) {
    std::string lower = deck;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](char ch) { return static_cast<char>(std::tolower(ch)); });
    const std::string entry = std::string("DeckData_") + deck + ".bin";
    std::vector<DeckChunk> first;
    std::vector<uint8_t> firstData;
    std::vector<std::string> places;
    std::vector<std::string> archives(std::begin(kArchives), std::end(kArchives));
    for (const char* id : kLanguageIds) archives.push_back(language_copy_name("deck_archive.fsys", id));
    for (const std::string& archive : archives) {
      std::vector<uint8_t> d;
      std::vector<DeckChunk> chunks;
      if (!read(archive, entry, d) || !read_chunks(d, chunks)) continue;
      if (places.empty()) {
        first = chunks;
        firstData = d;
      } else if (d.size() != firstData.size() || chunks.size() != first.size()) {
        continue;
      } else if (archive.compare(0, 13, "deck_archive_") == 0 && d != firstData) {
        continue;
      }
      places.push_back(archive);
    }
    if (places.empty()) continue;
    for (const Kind& k : kKinds) {
      for (const DeckChunk& c : first) {
        if (c.id != k.chunk || 0x10 + static_cast<uint64_t>(c.count) * k.size > c.size) continue;
        em::DataTable t;
        t.name = lower + k.suffix;
        t.entrySize = k.size;
        t.count = c.count;
        t.fields = k.fields();
        t.note = entry + " (" + k.chunk + ")";
        for (const std::string& a : places) t.places.push_back({a, entry, c.offset + 0x10});
        const bool trainerRows = std::strcmp(k.chunk, "DTNR") == 0, pokemonRows = std::strcmp(k.chunk, "DPKM") == 0;
        if ((trainerRows || pokemonRows) && c.size == 0x10 + static_cast<uint64_t>(c.count) * k.size) {
          t.addable = true;
          t.addInChunk = true;
          t.addMax = 256;
          if (pokemonRows) {
            t.entryNames = lower + "_pokemon_row";
            out.lists.push_back(em::NameList{t.entryNames, {}, 0});
          }
        }
        if (trainerRows) {
          for (em::DataField& f : t.fields) {
            if (f.name == "pokemonDataID") f.values = lower + "_pokemon_row";
          }
        }
        if (std::strcmp(k.chunk, "DDPK") == 0) {
          for (em::DataField& f : t.fields) {
            if (f.name == "deckPokemonID") f.values = "story_pokemon_row";
          }
        }
        if (std::strcmp(k.chunk, "DTNR") == 0) {
          for (const DeckChunk& s : first) {
            if (s.id != "DSTR") continue;
            em::NameList names{lower + "_trainer", {}};
            for (uint32_t i = 0; i < t.count; i++) {
              const uint32_t at = s.offset + 0x10 + be16(firstData.data() + t.places[0].offset + i * t.entrySize);
              std::string text;
              for (uint32_t p = at; p < s.offset + s.size && firstData[p] != 0 && text.size() < 64; p++) {
                text.push_back(static_cast<char>(firstData[p]));
              }
              if (!text.empty()) names.names.emplace_back(text, i);
            }
            t.entryNames = names.name;
            out.lists.push_back(std::move(names));
          }
        }
        out.tables.push_back(std::move(t));
      }
    }
  }
}

struct ProgramTable {
  const char* name;
  const char* alias;
  uint32_t address, size, countAddress, entrySize;
  const char* note;
  std::vector<em::DataField> (*fields)();
};
std::vector<em::DataField> dark_list_fields() {
  return {field("pokemonID", 2, 0, 1, 0, 0,
                "species of the Shadow Pokemon with this number (darkpokemon_shadow entry); copied into the save's "
                "Shadow records at New Game (deck.cpp deckInitDarkPokemon): the P*DA's Shadow list and monitor")};
}
std::vector<em::DataField> tm_fields() {
  return {field("unk0", 4, 0), field("wazaID", 4, 4, 1, 0, 0, "the move this TM teaches (entry 0 = TM01)")};
}
const ProgramTable kProgramTables[] = {
    {"darkPokemonList", "shadow_species", 0x804044E8, 0x100, 0x804E83D8, 2,
     "main.dol: species of each Shadow Pokemon number (darkPokemonList.c)", dark_list_fields},
    {"item_waza_machine_no", "tm_moves", 0x804053A0, 0x1D0, 0x804E8430, 8,
     "main.dol: the move of each TM (itemWazaMachineNo.c, itemDataBiosGetWazaIDByWazaMachineNo)", tm_fields},
};

void add_program_tables(const em::EntryReader& read, em::DataCatalog& out) {
  std::vector<uint8_t> dol;
  if (!read(em::kProgramArchive, "main.dol", dol)) return;
  for (const ProgramTable& p : kProgramTables) {
    uint32_t at = 0, countAt = 0;
    if (!DolAddressToOffset(dol.data(), dol.size(), p.address, p.size, at) ||
        !DolAddressToOffset(dol.data(), dol.size(), p.countAddress, 4, countAt)) {
      continue;
    }
    const uint32_t count = be32(dol.data() + countAt);
    if (count == 0 || static_cast<uint64_t>(count) * p.entrySize > p.size) continue;
    em::DataTable t;
    t.name = p.name;
    t.aliases.push_back(p.alias);
    t.note = p.note;
    t.entrySize = p.entrySize;
    t.count = count;
    t.places.push_back({em::kProgramArchive, "main.dol", at});
    t.fields = p.fields();
    out.tables.push_back(std::move(t));
  }
  uint32_t textAt = 0;
  if (DolAddressToOffset(dol.data(), dol.size(), 0x80377FC0, 0x178BC, textAt)) {
    out.text.places.push_back({em::kProgramArchive, "main.dol", textAt});
    out.text.read = bank_read;
    out.text.write = bank_write;
  }
}

bool bank_write_grow(std::vector<uint8_t>& entry, const std::map<uint32_t, std::string>& texts, std::vector<uint32_t>& written, std::string& error) {
  written.clear();
  if (entry.size() < 0x10) return true;
  const uint32_t count = be16(entry.data() + 4);
  if (0x10 + static_cast<size_t>(count) * 8 > entry.size()) return true;
  std::map<uint32_t, std::vector<uint8_t>> mine;
  for (const auto& [id, text] : texts) {
    uint32_t index = 0;
    if (!bank_find(entry.data(), entry.size(), id, index)) continue;
    if (!text_encode(text, mine[index])) {
      error = "message #" + std::to_string(id) + " has a character or a {control code} the game's text can't hold";
      return false;
    }
    written.push_back(id);
  }
  if (entry.size() % 2 != 0) entry.push_back(0);
  for (const auto& [index, bytes] : mine) {
    const size_t at = entry.size();
    if (at > 0xFFFFFFF0u) {
      error = "the table would be too big";
      return false;
    }
    entry.insert(entry.end(), bytes.begin(), bytes.end());
    uint8_t* slot = entry.data() + 0x10 + index * 8 + 4;
    slot[0] = static_cast<uint8_t>(at >> 24);
    slot[1] = static_cast<uint8_t>(at >> 16);
    slot[2] = static_cast<uint8_t>(at >> 8);
    slot[3] = static_cast<uint8_t>(at);
  }
  while (entry.size() % 4 != 0) entry.push_back(0);
  return true;
}

bool looks_like_messages(const std::vector<uint8_t>& d) {
  if (d.size() < 0x20) return false;
  const uint32_t count = be16(d.data() + 4);
  if (count < 2 || 0x10 + static_cast<size_t>(count) * 8 > d.size()) return false;
  for (uint32_t i = 0; i < count; i++) {
    if (be32(d.data() + 0x10 + i * 8 + 4) >= d.size()) return false;
    if (i != 0 && be32(d.data() + 0x10 + i * 8) <= be32(d.data() + 0x10 + (i - 1) * 8)) return false;
  }
  return true;
}
bool find_entry(const em::EntryReader& read, const char* archive, bool module, std::string& name, std::vector<uint8_t>& bytes) {
  for (int i = 0; i < 4; i++) {
    name = "#" + std::to_string(i);
    if (!read(archive, name, bytes)) return false;
    if (module) {
      RelModule rel{};
      if (bytes.size() > 0x40 && be32(bytes.data()) != 0 && be32(bytes.data()) < 0x1000 && Rel_Parse(bytes.data(), bytes.size(), &rel)) {
        RelPrologStore stores[512];
        const int n = Rel_ReadPrologStores(&rel, stores, 512);
        Rel_Free(&rel);
        if (n > 0) return true;
      }
    } else if (looks_like_messages(bytes)) {
      return true;
    }
  }
  return false;
}

void add_language_places(const em::EntryReader& read, em::DataCatalog& out, size_t first, const char* archive, const std::vector<uint8_t>& module) {
  for (const char* id : kLanguageIds) {
    const std::string lang = language_copy_name(archive, id);
    std::string name;
    std::vector<uint8_t> copy;
    if (!find_entry(read, lang.c_str(), true, name, copy)) continue;
    if (copy != module) {
      std::fprintf(stderr, "[mods] data: %s holds another version of %s's module: the data mods' changes are not made there\n", lang.c_str(), archive);
      continue;
    }
    for (size_t i = first; i < out.tables.size(); i++) out.tables[i].places.push_back({lang, name, out.tables[i].places[0].offset});
  }
}

void add_menu_module(const em::EntryReader& read, em::DataCatalog& out) {
  std::string name, copyName;
  {
    CommonRel c;
    if (find_entry(read, "pocket_menu.fsys", true, name, c.file) && Rel_Parse(c.file.data(), c.file.size(), &c.rel)) {
      c.ok = true;
      const size_t first = out.tables.size();
      std::vector<Bank> none;
      add_common_rel(c, out, none, "pocket_menu.fsys", name.c_str());
      std::vector<uint8_t> copy;
      if (find_entry(read, "colosseumbattle_menu.fsys", true, copyName, copy) && copy == c.file) {
        for (size_t i = first; i < out.tables.size(); i++) {
          out.tables[i].places.push_back({"colosseumbattle_menu.fsys", copyName, out.tables[i].places[0].offset});
        }
        add_language_places(read, out, first, "colosseumbattle_menu.fsys", c.file);
      }
      add_language_places(read, out, first, "pocket_menu.fsys", c.file);
    }
  }
  static const char* const kMenus[] = {"pocket_menu.fsys",       "pcbox_pocket_menu.fsys", "pcbox_menu.fsys",
                                       "pokemonchange_menu.fsys", "waza_menu.fsys",         "battle_disk.fsys",
                                       "colosseumbattle_menu.fsys", "orre_menu.fsys"};
  for (const char* archive : kMenus) {
    std::vector<uint8_t> bytes;
    if (!find_entry(read, archive, false, name, bytes)) continue;
    out.text.places.push_back({archive, name, 0});
    out.text.read = bank_read;
    out.text.write = bank_write;
    out.text.writeGrow = bank_write_grow;
  }
  for (const char* archive : kMenus) {
    for (const char* id : kLanguageIds) {
      const std::string lang = language_copy_name(archive, id);
      std::vector<uint8_t> bytes;
      if (!find_entry(read, lang.c_str(), false, name, bytes)) continue;
      out.text.places.push_back({lang, name, 0, id});
    }
  }
{
    std::vector<uint8_t> bytes;
    if (read("battle_disk.fsys", "#1", bytes) && looks_like_messages(bytes)) {
      out.text.places.push_back({"battle_disk.fsys", "#1", 0});
    }
    if (find_entry(read, "M5_labo_2F.fsys", false, name, bytes)) {
      out.text.places.push_back({"M5_labo_2F.fsys", name, 0});
    }
    for (const char* id : kLanguageIds) {
      const std::string lang = language_copy_name("battle_disk.fsys", id);
      if (read(lang.c_str(), "#1", bytes) && looks_like_messages(bytes)) {
        out.text.places.push_back({lang, "#1", 0, id});
      }
    }
  }
}

}

void AddDeckTables(const em::EntryReader& read, em::DataCatalog& out) { add_decks(read, out); }

bool CheckModEntry(int fsysType, const std::string& mod, std::vector<uint8_t>& data, const std::vector<em::AddedRow>& rows,
                   std::string& why) {
  if (fsysType == 1 || fsysType == 3) {
    std::vector<std::string> problems;
    const bool ok = fsysType == 1 ? engine::rooms::HsdValidateMap(data.data(), data.size(), problems) : engine::rooms::CcdValidate(data.data(), data.size(), problems);
    if (!ok) {
      why = problems.empty() ? std::string("it is not usable") : problems[0];
      if (problems.size() > 1) why += " (and " + std::to_string(problems.size() - 1) + " more problem(s))";
    }
    return ok;
  }
  if (fsysType != 7) return true;
  return CheckModScript(mod, data, rows, why);
}

bool CheckModScript(const std::string& mod, std::vector<uint8_t>& data, const std::vector<em::AddedRow>& rows, std::string& why) {
  char text[160] = "";
  if (!Tiga_Validate(data.data(), data.size(), text, sizeof(text))) {
    why = std::string("it is not a valid script: ") + text;
    return false;
  }
  std::vector<uint32_t> from, to;
  for (const em::AddedRow& r : rows) {
    if (r.table == "flag_data" && r.mod == mod) {
      from.push_back(Tiga_FlagPlaceholder(r.key.c_str()));
      to.push_back(r.id);
    } else if (r.table == "floordata" && r.mod == mod) {
      from.push_back(Tiga_FloorPlaceholder(r.key.c_str()));
      to.push_back(r.id);
    } else if (r.table == "fight_encount_data" && r.mod == mod) {
      from.push_back(Tiga_BattlePlaceholder(r.key.c_str()));
      to.push_back(r.id);
    } else if (r.table == "item_data_prime" && r.mod == mod) {
      from.push_back(Tiga_ItemPlaceholder(r.key.c_str()));
      to.push_back(r.id);
    } else if (r.table == "pokemon_data" && r.mod == mod) {
      from.push_back(Tiga_SpeciesPlaceholder(r.key.c_str()));
      to.push_back(r.id);
    } else if (r.table == "snd_data" && r.mod == mod && r.key.compare(0, 5, "song:") == 0) {
      from.push_back(Tiga_SongPlaceholder(r.key.c_str() + 5));
      to.push_back(r.id);
    }
  }
  if (!from.empty()) {
    const size_t n = Tiga_ReplaceInts(data.data(), data.size(), from.data(), to.data(), from.size());
    std::fprintf(stderr, "[mods] story flags: %zu use(s) of %zu flag(s) of the mod %s given their ids\n", n, from.size(), mod.c_str());
  }
  return true;
}

bool EncodeMessageText(const std::string& text, std::vector<uint8_t>& out) { return text_encode(text, out); }

bool CheckMessageText(const std::string& text, std::string& why) {
  std::vector<uint8_t> out;
  if (text_encode(text, out)) return true;
  for (size_t i = 0; i < text.size();) {
    if (text[i] == '{' && i + 1 < text.size() && text[i + 1] == '{') {
      i += 2;
    } else if (text[i] == '{') {
      const size_t close = text.find('}', i);
      if (close == std::string::npos) {
        why = "a { has no closing } (write {{ for a real { character)";
        return false;
      }
      std::vector<uint8_t> bytes;
      bool hex = true;
      for (size_t k = i + 1; k < close;) {
        if (text[k] == ' ') {
          k++;
          continue;
        }
        if (k + 1 >= close || !std::isxdigit(static_cast<unsigned char>(text[k])) || !std::isxdigit(static_cast<unsigned char>(text[k + 1]))) {
          hex = false;
          break;
        }
        bytes.push_back(static_cast<uint8_t>(std::stoul(text.substr(k, 2), nullptr, 16)));
        k += 2;
      }
      if (!hex || bytes.empty()) {
        why = "the control code " + text.substr(i, close - i + 1) + " must be hex bytes like {00} or {07 05}";
        return false;
      }
      if (bytes.size() != 1 + ctrl_arg_bytes(bytes[0])) {
        why = "the control code " + text.substr(i, close - i + 1) + " needs " + std::to_string(ctrl_arg_bytes(bytes[0])) + " argument byte(s) after its code";
        return false;
      }
      i = close + 1;
    } else {
      i++;
    }
  }
  why = "it has a character the game's text can't hold (only characters up to 16 bits are possible)";
  return false;
}

void add_ability_names(const em::EntryReader& read, const std::vector<Bank>& banks, em::DataCatalog& out) {
  std::vector<uint8_t> dol;
  if (!read(em::kProgramArchive, "main.dol", dol)) return;
  constexpr uint32_t kTable = 0x803FFC50, kSize = 0x3A8, kCount = 0x804E83B8;
  uint32_t at = 0, countAt = 0;
  if (!DolAddressToOffset(dol.data(), dol.size(), kTable, kSize, at) || !DolAddressToOffset(dol.data(), dol.size(), kCount, 4, countAt)) return;
  const bool xg = PortXD_IsXG() != 0;
  const uint32_t stride = xg ? 8 : 12, nameAt = xg ? 0 : 4;
  const uint32_t count = be32(dol.data() + countAt);
  if (count == 0 || static_cast<uint64_t>(count) * stride > kSize) return;
  em::NameList names{"ability", {}};
  for (uint32_t i = 0; i < count; i++) {
    const std::string n = message(banks, be32(dol.data() + at + i * stride + nameAt));
    if (!n.empty()) names.names.emplace_back(n, i);
  }
  out.lists.push_back(std::move(names));
}

void add_flag_names(const em::EntryReader& read, const CommonRel& c, const std::vector<Bank>& banks, em::DataCatalog& out) {
  em::NameList flags{"flag", {}};
  const auto row = [&](const char* table, uint32_t i, uint32_t need) -> const uint8_t* {
    const em::DataTable* t = table_named(out, table);
    if (t == nullptr || t->places.empty() || i >= t->count || t->entrySize < need) return nullptr;
    const size_t at = t->places[0].offset + static_cast<size_t>(i) * t->entrySize;
    return at + t->entrySize <= c.file.size() ? c.file.data() + at : nullptr;
  };
  const auto count = [&](const char* table) {
    const em::DataTable* t = table_named(out, table);
    return t != nullptr ? t->count : 0u;
  };
  const auto hex3 = [](uint32_t v) {
    char b[16];
    std::snprintf(b, sizeof b, "%03X", v);
    return std::string(b);
  };
  for (uint32_t sp = 0, n = count("pokemon_data"); sp < n; sp++) {
    const uint8_t* r = row("pokemon_data", sp, 0x2C);
    if (r == nullptr) break;
    const std::string name = message(banks, be32(r + 0x18));
    const std::string key = name.empty() ? "SPECIES_" + std::to_string(sp) : name;
    if (be32(r + 0x24) != 0) flags.names.emplace_back("SEEN_" + key, be32(r + 0x24));
    if (be32(r + 0x28) != 0) flags.names.emplace_back("CAUGHT_" + key, be32(r + 0x28));
  }
  std::map<uint32_t, uint32_t> chestOfFloor;
  for (uint32_t i = 0, n = count("floor_tresure_list"); i < n; i++) {
    const uint8_t* r = row("floor_tresure_list", i, 8);
    if (r == nullptr) break;
    const uint32_t floor = be16(r + 4), flag = be16(r + 6);
    if (flag != 0) flags.names.emplace_back("CHEST_F" + hex3(floor) + "_" + std::to_string(chestOfFloor[floor]++) + "_OPENED", flag);
  }
  for (uint32_t i = 0, n = count("floor_door_list"); i < n; i++) {
    const uint8_t* r = row("floor_door_list", i, 0x12);
    if (r == nullptr) break;
    const uint32_t floor = be16(r + 0x0C), open = be16(r + 0x0E), close = be16(r + 0x10);
    if (open != 0) flags.names.emplace_back("DOOR_F" + hex3(floor) + "_ROW" + std::to_string(i) + "_OPEN", open);
    if (close != 0) flags.names.emplace_back("DOOR_F" + hex3(floor) + "_ROW" + std::to_string(i) + "_CLOSE", close);
  }
  if (!flags.names.empty()) out.lists.push_back(std::move(flags));

  std::vector<uint8_t> dol;
  uint32_t at = 0;
  if (!read(em::kProgramArchive, "main.dol", dol) || !DolAddressToOffset(dol.data(), dol.size(), 0x8038FBE0, 0x21EB4, at)) return;
  const std::vector<Bank> debug = {{dol.data() + at, 0x21EB4}};
  em::NameList steps{"story_step", {}};
  std::map<uint32_t, std::string> stepText;
  for (uint32_t i = 0, n = count("flag_etc"); i < n; i++) {
    const uint8_t* r = row("flag_etc", i, 0x20);
    if (r == nullptr) break;
    std::string text = message(debug, be32(r + 0x1C));
    size_t digits = 0;
    while (digits < text.size() && text[digits] >= '0' && text[digits] <= '9') digits++;
    if (digits == 0) continue;
    stepText.emplace(be32(r + 8), text);
    while (digits < text.size() && text[digits] == ' ') digits++;
    if (digits < text.size()) steps.names.emplace_back(text.substr(digits), be32(r + 8));
  }
  if (!steps.names.empty()) out.lists.push_back(std::move(steps));

  size_t tocSize = 0;
  uint8_t* toc = PortDisc_ReadOriginalFile("GSfsys.toc", &tocSize);
  if (toc == nullptr) return;
  std::vector<std::string> archives;
  if (tocSize >= 0x20) {
    const uint32_t groups = be32(toc + 8), go = be32(toc + 0x10);
    for (uint32_t i = 0; i < groups && static_cast<uint64_t>(go) + 16ull * (i + 1) <= tocSize; i++) {
      const uint32_t nameAt = be32(toc + go + i * 16 + 4);
      if (nameAt < tocSize) {
        const std::string name = reinterpret_cast<const char*>(toc + nameAt);
        if (!name.empty() && std::find(archives.begin(), archives.end(), name) == archives.end()) archives.push_back(name);
      }
    }
  }
  PortDisc_Free(toc);
  std::set<uint32_t> named;
  if (const em::NameList* f = out.FindList("flag")) {
    for (const auto& [n, v] : f->names) named.insert(v);
  }
  em::NameList autoNames{"flag_auto", {}};
  for (ScannedFlag& s : ScanRoomScriptFlags(read, std::move(archives), named, stepText)) {
    autoNames.names.emplace_back(s.name, s.id);
    autoNames.notes.push_back(s.meaning);
  }
  if (!autoNames.names.empty()) out.lists.push_back(std::move(autoNames));
}

void SetFlagRowsTaken(uint32_t count) { sFlagRowsTaken = count; }

static std::vector<std::pair<std::string, std::string>> OutsideMessageTables(const em::EntryReader& read) {
  std::vector<std::pair<std::string, std::string>> tables;
  size_t tocSize = 0;
  uint8_t* toc = PortDisc_ReadOriginalFile("GSfsys.toc", &tocSize);
  std::vector<std::string> archives;
  if (toc != nullptr && tocSize >= 0x20) {
    const uint32_t groups = be32(toc + 8), go = be32(toc + 0x10);
    for (uint32_t i = 0; i < groups && static_cast<uint64_t>(go) + 16ull * (i + 1) <= tocSize; i++) {
      const uint32_t nameAt = be32(toc + go + i * 16 + 4);
      if (nameAt >= tocSize) continue;
      const std::string name = reinterpret_cast<const char*>(toc + nameAt);
      const size_t n = name.size();
      const bool languageCopy = n > 3 && name[n - 3] == '_' && (name.compare(n - 2, 2, "fr") == 0 || name.compare(n - 2, 2, "ge") == 0 ||
                                                                 name.compare(n - 2, 2, "it") == 0 || name.compare(n - 2, 2, "sp") == 0);
      if (!name.empty() && !languageCopy && std::find(archives.begin(), archives.end(), name) == archives.end()) archives.push_back(name);
    }
  }
  if (toc != nullptr) PortDisc_Free(toc);
  for (const std::string& stem : archives) {
    const std::string archive = stem + ".fsys";
    std::vector<uint8_t> types;
    if (!read(archive, em::kEntryTypes, types)) continue;
    for (size_t k = 0; k < types.size() / 4 && k < 64; k++) {
      uint32_t type = 0;
      std::memcpy(&type, types.data() + 4 * k, 4);
      if (type == 5) tables.emplace_back(archive, "#" + std::to_string(k));
    }
  }
  return tables;
}

bool BuildDataCatalog(const em::EntryReader& read, em::DataCatalog& out, std::string& error) {
  out = em::DataCatalog{};
  out.toolHint = "xd_data_mods <disc> --tables / --fields <table> / --names <list> show what there is";
  CommonRel c;
  if (!read("common.fsys", "common_rel", c.file)) {
    error = "common.fsys has no common_rel";
    return false;
  }
  if (!Rel_Parse(c.file.data(), c.file.size(), &c.rel)) {
    error = "common_rel is not a REL module";
    return false;
  }
  c.ok = true;
  std::vector<Bank> banks;
  if (const uint8_t* t = PortXD_GetDolTable("common_tbl")) {
    banks.push_back({t, 0});
  }
  add_common_rel(c, out, banks);
  if (out.tables.empty()) {
    error = "common_rel's tables weren't found";
    return false;
  }
  add_menu_module(read, out);
  add_decks(read, out);
  add_program_tables(read, out);

  add_names(out, c, banks, "pokemon_data", 0x18, "species");
  add_names(out, c, banks, "waza_data", 0x20, "move", 0x01);
  add_names(out, c, banks, "zokusei_data", 0x08, "type");
  add_names(out, c, banks, "pokemon_seikaku_data", 0x14, "nature");
  add_names(out, c, banks, "fight_encount_data", 0x0C, "battle");
  add_ability_names(read, banks, out);
  add_flag_names(read, c, banks, out);
  const em::DataTable* index = table_named(out, "item_data_index");
  const em::DataTable* items = table_named(out, "item_data_prime");
  if (index != nullptr && items != nullptr) {
    em::NameList byNumber{"item", {}}, byEntry{"item_entry", {}};
    std::set<uint32_t> entries;
    for (uint32_t id = 0; id < index->count; id++) {
      const uint32_t slot = be16(c.file.data() + index->places[0].offset + id * 2);
      if (slot >= items->count) continue;
      const std::string n = message(banks, be32(c.file.data() + items->places[0].offset + slot * items->entrySize + 0x10));
      if (n.empty()) continue;
      byNumber.names.emplace_back(n, id);
      if (entries.insert(slot).second) byEntry.names.emplace_back(n, slot);
    }
    out.lists.push_back(std::move(byNumber));
    out.lists.push_back(std::move(byEntry));
  }

  if (const em::DataTable* ft = table_named(out, "floordata")) {
    size_t tocSize = 0;
    uint8_t* toc = PortDisc_ReadOriginalFile("GSfsys.toc", &tocSize);
    if (toc != nullptr && tocSize >= 0x20) {
      std::map<uint32_t, std::string> groups;
      const uint32_t count = be32(toc + 8), go = be32(toc + 0x10);
      for (uint32_t i = 0; i < count && static_cast<uint64_t>(go) + 16ull * (i + 1) <= tocSize; i++) {
        const uint32_t nameAt = be32(toc + go + i * 16 + 4);
        if (nameAt < tocSize) groups[be32(toc + go + i * 16)] = reinterpret_cast<const char*>(toc + nameAt);
      }
      em::NameList floors{"floor", {}};
      em::NameList rooms{"room", {}};
      for (uint32_t i = 0; i < ft->count; i++) {
        const size_t row = ft->places[0].offset + static_cast<size_t>(i) * ft->entrySize;
        const size_t at = row + 0x2C;
        if (at + 4 > c.file.size()) break;
        const auto g = groups.find(be32(c.file.data() + at));
        if (g != groups.end() && !g->second.empty()) {
          floors.names.emplace_back(g->second, i);
          rooms.names.emplace_back(g->second, static_cast<uint32_t>(c.file[row + 2]) << 8 | c.file[row + 3]);
        }
      }
      out.lists.push_back(std::move(floors));
      out.lists.push_back(std::move(rooms));
    }
    if (toc != nullptr) PortDisc_Free(toc);
  }

  if (table_named(out, "fight_floor_data") != nullptr) out.lists.push_back(em::NameList{"battle_floor", {}});
  if (table_named(out, "peopleInfoData") != nullptr) out.lists.push_back(em::NameList{"people_row", {}});

  {
    em::DataTable t;
    t.name = "mailData";
    t.entrySize = 0x14;
    t.count = 0x100;
    static const char* const kMailFields[] = {"senderName", "subject", "contents", "attachFileGroup", "openFlag"};
    for (uint32_t i = 0; i < 5; i++) {
      em::DataField f;
      f.name = kMailFields[i];
      f.size = 4;
      f.offset = 4 * i;
      f.editable = i < 3;
      t.fields.push_back(f);
    }
    t.addable = true;
    t.addOnly = true;
    t.addMax = 32;
    t.addFirstId = 0x100;
    t.addStart.assign(0x14, 0);
    t.entryNames = "mail";
    t.textFields = {"senderName", "subject", "contents"};
    out.tables.push_back(std::move(t));
  }

  for (em::DataTable& t : out.tables) {
    if (t.name == "pokemon_data") {
      t.addable = true;
      t.addMax = XD_PC_SPARE_SPECIES;
      t.idList = "species";
      t.assetKeys = {"face", "icon", "model", "cry", "dex"};
      t.editAssetKeys = {"face", "icon"};
      t.textFields = {"name", "typeName", "doc"};
      t.primaryText = "name";
    } else if (t.name == "waza_data") {
      t.addable = true;
      t.addFirstId = 375;
      t.addMax = XD_PC_SPARE_MOVES;
      t.idList = "move";
      t.assetKeys = {"animation", "animation_attack", "animation_damage", "animation_status"};
      t.textFields = {"name", "doc"};
      t.primaryText = "name";
    } else if (t.name == "flag_data") {
      t.addable = true;
      t.addMax = 256;
      t.addFirstId = t.count + sFlagRowsTaken;
      t.addStart = {0xC1, 0, 0, 0, 0, 0};
      t.addKeys = {{"bits", 0, 0x3F, 0, 1, 16}};
    } else if (t.name == "floordata") {
      t.addable = true;
      t.addMax = 32;
      t.addKeyOffset = 2;
      t.addKeySize = 2;
      t.entryNames = "floor";
      t.keyNames = "room";
    } else if (t.name == "peopleInfoData") {
      t.addable = true;
      t.addMax = 32;
      t.entryNames = "people_row";
      t.assetKeys = {"model"};
    } else if (t.name == "fight_floor_data") {
      t.addable = true;
      t.addMax = 32;
      t.entryNames = "battle_floor";
      for (em::DataField& f : t.fields) {
        if (f.name == "floorDataId") {
          f.values = "room";
          f.note = "the room shown behind the battle: its floor number, or the name of a room (\"D4_tower_1F_1_bf\", or a room your mod adds)";
        }
      }
	//PR Patch: Add Tutorial Teams New
	} else if (t.name == "deckdata_virtual") {
		  t.addable = true;
		  t.addMax = 64;
//Tutorial Sim Text Additions: Add New Data Rows
             t.textFields = {"title", "explanetion1", "explanetion2"};
//END
		} else if (t.name == "tutorialdata") {
		  t.addable = true;
		  t.addMax = 64;
	//End
    } else if (t.name == "fight_encount_data") {
      t.addable = true;
      t.addMax = 256;
      t.entryNames = "battle";
      for (em::DataField& f : t.fields) {
        if (f.name == "fightFloorDataId") {
          f.values = "battle_floor";
          f.note = "the battle floor row (fight_floor_data) the battle is fought on: a number, or the name of a battle floor your mod adds";
        }
      }
      em::DataField deck;
      deck.name = "deckGroup";
      deck.size = 2;
      deck.offset = 0x1C;
      deck.count = 4;
      deck.stride = 8;
      deck.note = "which trainer deck each side's trainer is in (the high half of trainerInfo.ids): 1 = the story deck";
      t.fields.push_back(deck);
      em::DataField who = deck;
      who.name = "trainerId";
      who.offset = 0x1E;
      who.values = "story_trainer";
      who.note = "the trainer's number in that deck's trainers table (the low half of trainerInfo.ids); a mod can add trainers with an \"add\" block";
      t.fields.push_back(who);
    } else if (t.name == "item_data_prime" && table_named(out, "item_data_index") != nullptr) {
      t.addable = true;
      t.addMax = XD_PC_SPARE_ITEMS;
      t.idList = "item";
      t.idTable = "item_data_index";
      t.textFields = {"name", "doc"};
      t.primaryText = "name";
    }
  }
  for (em::NameList& l : out.lists) {
    const char* table = l.name == "species" ? "pokemon_data" : l.name == "move" ? "waza_data" : l.name == "item" ? "item_data_index" : nullptr;
    if (table != nullptr) {
      if (const em::DataTable* t = table_named(out, table)) l.limit = t->count;
    }
  }
  for (em::DataTable& t : out.tables) {
    if (t.name != "waza_data") continue;
    em::DataField f;
    f.name = "category";
    f.offset = 0x37;
    f.size = 1;
    f.count = 1;
    f.note = "physical or special, used when the physical/special split setting is on (added moves only)";
    f.values = "category";
    t.fields.push_back(f);
    out.lists.push_back(em::NameList{"category", {{"physical", 0x81}, {"special", 0x82}}, 0});
    em::DataField m;
    m.name = "metronome";
    m.offset = 0x0C;
    m.size = 1;
    m.count = 1;
    m.note = "true or false: may Metronome pick this move (added moves only)";
    t.fields.push_back(m);
  }
  out.addedTextGroup = kAddedTextGroup;

  struct Outside {
    bool done = false;
    std::set<uint32_t> keys;
  };
  auto outside = std::make_shared<Outside>();
  out.text.outsideTables = [](const em::EntryReader& read) { return OutsideMessageTables(read); };
  out.text.existsOutside = [outside](const em::EntryReader& read, uint32_t id) {
    if (!outside->done) {
      outside->done = true;
      for (const auto& [archive, entry] : OutsideMessageTables(read)) {
        std::vector<uint8_t> b;
        if (!read(archive, entry, b) || b.size() < 0x10 || be16(b.data()) != 0) continue;
        const uint32_t count = be16(b.data() + 4);
        if (0x10 + static_cast<size_t>(count) * 8 > b.size()) continue;
        for (uint32_t i = 0; i < count; i++) outside->keys.insert(be32(b.data() + 0x10 + i * 8));
      }
    }
    return outside->keys.count(id) != 0;
  };

  for (em::DataTable& t : out.tables) {
    for (const Alias& a : kAliases) {
      if (t.name == a.table) t.aliases.push_back(a.alias);
    }
    for (em::DataField& f : t.fields) {
      for (const Values& v : kValues) {
        if (matches(v.table, t.name) && f.name == v.field) f.values = v.list;
      }
    }
  }
  return true;
}

bool BuildMessageBank(uint32_t group, const std::vector<std::pair<uint32_t, std::string>>& texts, const uint8_t* like,
                      std::vector<uint8_t>& out, std::string& error) {
  std::vector<std::vector<uint8_t>> encoded(texts.size());
  size_t total = 0x10 + texts.size() * 8;
  for (size_t i = 0; i < texts.size(); i++) {
    if (texts[i].first >> 20 != group || (i != 0 && (texts[i].first & 0xFFFFF) <= (texts[i - 1].first & 0xFFFFF))) {
      char at[64];
      std::snprintf(at, sizeof at, " (text 0x%X after 0x%X)", texts[i].first & 0xFFFFF, i != 0 ? texts[i - 1].first & 0xFFFFF : 0u);
      error = "the texts' numbers are not in order in group " + std::to_string(group) + at;
      return false;
    }
    if (!text_encode(texts[i].second, encoded[i])) {
      error = "the text \"" + texts[i].second + "\" has a character or a {control code} the game's text can't hold";
      return false;
    }
    total += encoded[i].size();
  }
  out.assign(total, 0);
  const auto put16 = [&](size_t at, uint32_t v) {
    out[at] = static_cast<uint8_t>(v >> 8);
    out[at + 1] = static_cast<uint8_t>(v);
  };
  const auto put32 = [&](size_t at, uint32_t v) {
    put16(at, v >> 16);
    put16(at + 2, v & 0xFFFF);
  };
  put16(0, group);
  put16(4, static_cast<uint32_t>(texts.size()));
  if (like != nullptr) {
    out[3] = like[3];
    out[6] = like[6], out[7] = like[7];
  }
  size_t at = 0x10 + texts.size() * 8;
  for (size_t i = 0; i < texts.size(); i++) {
    put32(0x10 + i * 8, texts[i].first & 0xFFFFF);
    put32(0x10 + i * 8 + 4, static_cast<uint32_t>(at));
    std::copy(encoded[i].begin(), encoded[i].end(), out.begin() + at);
    at += encoded[i].size();
  }
  return true;
}

bool DolAddressToOffset(const uint8_t* dol, size_t size, uint32_t address, uint32_t bytes, uint32_t& offset) {
  if (size < 0x100) return false;
  for (int i = 0; i < 18; i++) {
    const uint32_t off = be32(dol + 4 * i), addr = be32(dol + 0x48 + 4 * i), len = be32(dol + 0x90 + 4 * i);
    if (len != 0 && address >= addr && static_cast<uint64_t>(address) + bytes <= static_cast<uint64_t>(addr) + len &&
        static_cast<uint64_t>(off) + (address - addr) + bytes <= size) {
      offset = off + (address - addr);
      return true;
    }
  }
  return false;
}

bool DolOffsetToAddress(const uint8_t* dol, size_t size, uint32_t offset, uint32_t& address) {
  if (size < 0x100) return false;
  for (int i = 0; i < 18; i++) {
    const uint32_t off = be32(dol + 4 * i), addr = be32(dol + 0x48 + 4 * i), len = be32(dol + 0x90 + 4 * i);
    if (len != 0 && offset >= off && offset - off < len) {
      address = addr + (offset - off);
      return true;
    }
  }
  return false;
}

}
