#include "xd_people_rows.h"

#include "../../../engine/mods/json.h"
#include <dolphin/types.h>
#include <mods.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <cstring>

namespace xd::people {
namespace {
struct ModelId {
  const char* name;
  uint32_t id;
};
constexpr ModelId kModelIds[] = {{"rinto_0000", 0x16C90400u}, {"rinto_2000", 0x20250400u}, {"rinto_1000", 0x169F0400u},
                                 {"rinto_0100", 0x169E0400u}, {"rinto_2100", 0x1EE20400u}, {"rinto_1100", 0x16A00400u}};
uint32_t IdOf(const std::string& name) {
  for (const ModelId& m : kModelIds) {
    if (name == m.name) return m.id;
  }
  return 0;
}
std::map<uint32_t, std::vector<int>> sParts;

std::string Quote(const std::string& t) {
  std::string out = "\"";
  for (char c : t) {
    if (c == '"' || c == '\\') out.push_back('\\');
    out.push_back(c);
  }
  return out + "\"";
}
std::string Write(const engine::mods::json::Value& v) {
  using K = engine::mods::json::Value::Kind;
  switch (v.kind) {
  case K::Null: return "null";
  case K::Bool: return v.boolean ? "true" : "false";
  case K::Number: return engine::mods::json::Number(v.number);
  case K::String: return Quote(v.text);
  case K::Array: {
    std::string out = "[";
    for (size_t i = 0; i < v.items.size(); i++) out += (i ? ", " : "") + Write(v.items[i]);
    return out + "]";
  }
  case K::Object: {
    std::string out = "{";
    for (size_t i = 0; i < v.order.size(); i++) out += (i ? ", " : "") + Quote(v.order[i]) + ": " + Write(v.fields.at(v.order[i]));
    return out + "}";
  }
  }
  return "null";
}
}

bool UsesModelRows(const std::string& text) {
  return text.find("\"_rows\"") != std::string::npos || text.find("\"_parts\"") != std::string::npos;
}

void Reset() { sParts.clear(); }
bool HasParts() { return !sParts.empty(); }

bool ResolveRows(const engine::mods::DataCatalog& catalog, const EntryReader& read, std::string& text, const std::string& who) {
  namespace json = engine::mods::json;
  json::Value doc;
  json::Reader reader(text);
  if (!reader.Document(doc) || doc.kind != json::Value::Kind::Object) return false;
  if (auto pt = doc.fields.find("_parts"); pt != doc.fields.end() && pt->second.kind == json::Value::Kind::Object) {
    for (const std::string& name : pt->second.order) {
      const uint32_t id = IdOf(name);
      const json::Value& list = pt->second.fields.at(name);
      if (id == 0 || list.kind != json::Value::Kind::Array) continue;
      std::vector<int>& to = sParts[id];
      for (const json::Value& n : list.items) to.push_back(n.kind == json::Value::Kind::Number ? static_cast<int>(n.number) : -1);
    }
  }
  auto rows = doc.fields.find("_rows");
  auto data = doc.fields.find("peopleInfoData");
  if (rows == doc.fields.end() || rows->second.kind != json::Value::Kind::Object || data == doc.fields.end() ||
      data->second.kind != json::Value::Kind::Object) {
    return true;
  }
  const engine::mods::DataTable* table = catalog.FindTable("peopleInfoData");
  const engine::mods::DataField* model = nullptr;
  if (table != nullptr) {
    for (const engine::mods::DataField& f : table->fields) {
      if (f.name == "modelResID") model = &f;
    }
  }
  std::vector<uint8_t> bytes;
  if (table == nullptr || model == nullptr || table->places.empty() || !read(table->places[0].archive, table->places[0].entry, bytes)) {
    std::fprintf(stderr, "[people rows] %s: the people-info table was not found: the file's own row numbers are used\n", who.c_str());
    return true;
  }
  std::map<uint32_t, uint32_t> rowOf;
  for (uint32_t r = 0; r < table->count; r++) {
    const size_t at = table->places[0].offset + static_cast<size_t>(r) * table->entrySize;
    if (at + table->entrySize > bytes.size()) break;
    rowOf.emplace(engine::mods::ReadDataField(bytes.data() + at, *model, 0), r);
  }
  std::string out = "{\"_note\": \"the people-info rows found by model id\", \"peopleInfoData\": {";
  bool first = true;
  int foundRows = 0;
  for (const std::string& key : data->second.order) {
    auto r = rows->second.fields.find(key);
    const bool named = r != rows->second.fields.end() && r->second.kind == json::Value::Kind::String;
    const uint32_t id = named ? IdOf(r->second.text) : 0;
    auto found = rowOf.find(id);
    if (id == 0 || found == rowOf.end()) {
      std::fprintf(stderr, "[people rows] %s: row %s (%s): no row of that model in the game's table: left out\n", who.c_str(), key.c_str(),
                   named ? r->second.text.c_str() : "?");
      continue;
    }
    if (("#" + std::to_string(found->second)) != key) {
      std::fprintf(stderr, "[people rows] %s: row %s (%s) is #%u here\n", who.c_str(), key.c_str(), r->second.text.c_str(), found->second);
    }
    out += std::string(first ? "" : ", ") + "\"#" + std::to_string(found->second) + "\": " + Write(data->second.fields.at(key));
    first = false;
    foundRows++;
  }
  std::fprintf(stderr, "[people rows] %s: people-info rows by model: %d of %zu found, parts of %zu models\n", who.c_str(), foundRows,
               data->second.order.size(), sParts.size());
  text = out + "}}\n";
  return true;
}

int MapPart(uint32_t modelId, int part) {
  if (part < 0) return part;
  auto it = sParts.find(modelId);
  if (it == sParts.end() || part >= static_cast<int>(it->second.size()) || it->second[part] < 0) return part;
  return it->second[part];
}

}

struct Hero {
  static Hero* getHeroPtr();
  u32 getHeroObjID(s32 followerModelLevel, s32 heroStyle);
};
extern "C" {
void peopleAttach(u32 groupID, u32 peopleID, u32 targetGroupID, u32 targetPeopleID, s32 part);
void PortXD_PeopleAttach(s32 groupID, s32 peopleID, s32 targetGroupID, s32 targetPeopleID, s32 part) {
  if (xd::people::HasParts() && targetGroupID == 0 && targetPeopleID == 100) {
    if (Hero* h = Hero::getHeroPtr()) {
      const int to = xd::people::MapPart(h->getHeroObjID(-1, -1), part);
      if (to != part) std::fprintf(stderr, "[people rows] held at part %d -> the new body's %d\n", static_cast<int>(part), to);
      part = to;
    }
  }
  peopleAttach(static_cast<u32>(groupID), static_cast<u32>(peopleID), static_cast<u32>(targetGroupID), static_cast<u32>(targetPeopleID),
               part);
}
}
