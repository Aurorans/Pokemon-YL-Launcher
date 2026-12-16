#include "xd_data_mods.h"
#include "xd_faces.h"
#include "xd_species.h"
#include "xd_sounds.h"
#include "xd_toc.h"
#include "xd_room_lib.h"
#include "xd_objects.h"
#include "json.h"

#include <gs_formats.h>
#include <mod_layout.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <map>

namespace xd::data {

namespace em = engine::mods;
namespace fs = std::filesystem;

namespace {

uint32_t Be32(const uint8_t* p) { return xd::toc::Be32(p); }
void PutBe32(uint8_t* p, uint32_t v) { xd::toc::PutBe32(p, v); }
constexpr uint32_t kWorldMapFloor = 0x38E;
std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

using Toc = xd::toc::Toc;
inline bool ReadToc(const std::vector<uint8_t>& d, Toc& t) { return xd::toc::Read(d, t); }
inline std::string TocName(const std::vector<uint8_t>& d, const Toc& t, uint32_t id, uint32_t* row = nullptr) { return xd::toc::Name(d, t, id, row); }
inline uint32_t TocTopId(const Toc& t) { return xd::toc::TopId(t); }
inline std::vector<uint8_t> AddToc(const Toc& t, const std::vector<std::pair<uint32_t, std::string>>& rows) { return xd::toc::Add(t, rows); }

std::string Sanitize(const std::string& key) {
  std::string out;
  for (char c : key) out += std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(static_cast<unsigned char>(c))) : '_';
  return out;
}

bool ReadFileBytes(const fs::path& p, std::vector<uint8_t>& out) {
  std::ifstream in(p, std::ios::binary);
  if (!in) return false;
  out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  return true;
}
xd::rooms::ReadPart PartReader(const std::vector<std::pair<std::string, fs::path>>& files) {
  return [&files](const std::string& rel, std::vector<uint8_t>& out) {
    for (const auto& [name, path] : files) {
      if (Lower(name) == Lower(rel)) return ReadFileBytes(path, out);
    }
    return false;
  };
}

bool FindEntryIndex(const FsysArchive& fsys, const std::string& file, uint32_t& index) {
  if (file.size() >= 2 && file[0] == '#') {
    char* end = nullptr;
    const unsigned long n = std::strtoul(file.c_str() + 1, &end, 10);
    if (end != file.c_str() + 1 && (*end == '\0' || *end == '.') && n < fsys.count) {
      index = static_cast<uint32_t>(n);
      return true;
    }
    return false;
  }
  for (uint32_t i = 0; i < fsys.count; i++) {
    FsysEntry e;
    if (Fsys_Entry(&fsys, i, &e) && e.fullName[0] != '\0' && Lower(e.fullName) == Lower(file)) {
      index = i;
      return true;
    }
  }
  return false;
}

}

static void BuildNewRooms(em::RowsJob& job) {
  std::vector<em::AddedRow>& rows = *job.rows;
  const auto say = [&](em::Message::Level level, const std::string& text) { if (job.say) job.say(level, text); };
  std::vector<size_t> floors;
  for (size_t i = 0; i < rows.size(); i++) {
    if (rows[i].table == "floordata") floors.push_back(i);
  }
  if (floors.empty()) return;

  std::vector<uint8_t> tocBytes;
  std::string tocPath = "GSfsys.toc";
  for (const std::string& f : job.discFiles) {
    if (Lower(f) == "gsfsys.toc") tocPath = f;
  }
  Toc toc;
  if (!job.readFile(tocPath, tocBytes) || !ReadToc(tocBytes, toc)) {
    say(em::Message::Level::Problem, "New rooms: the game's archive list (GSfsys.toc) could not be read; the rooms are not made.");
    return;
  }
  const em::DataTable* doors = job.catalog != nullptr ? job.catalog->FindTable("floor_door_list") : nullptr;
  const em::DataTable* floorTable = job.catalog != nullptr ? job.catalog->FindTable("floordata") : nullptr;
  std::vector<uint8_t> doorBytes;
  if (doors != nullptr && !doors->places.empty()) {
    if (!job.readEntry(doors->places[0].archive, doors->places[0].entry, doorBytes)) doorBytes.clear();
  }
  const em::DataTable* events = job.catalog != nullptr ? job.catalog->FindTable("floor_event_list") : nullptr;
  std::vector<uint8_t> eventBytes;
  if (events != nullptr && !events->places.empty()) {
    if (!job.readEntry(events->places[0].archive, events->places[0].entry, eventBytes)) eventBytes.clear();
  }
  std::vector<uint8_t> floorBytes;
  if (floorTable != nullptr && !floorTable->places.empty()) {
    if (!job.readEntry(floorTable->places[0].archive, floorTable->places[0].entry, floorBytes)) floorBytes.clear();
  }

  std::vector<std::pair<uint32_t, std::string>> newGroups;
  uint32_t nextGroup = std::max(TocTopId(toc), 5000u);
  uint32_t doorCount = doors != nullptr ? doors->count : 0;
  uint32_t eventCount = events != nullptr ? events->count : 0;
  std::string mods;
  std::vector<em::AddedRow> extra;
  std::set<std::string> usedNames;
  for (const std::string& f : job.discFiles) usedNames.insert(Lower(f));

  for (size_t index : floors) {
    em::AddedRow& row = rows[index];
    const std::string what = "The room \"" + row.key + "\" of the mod \"" + row.modName + "\"";
    if (row.bytes.size() != 64 || row.copyOf >= (floorTable != nullptr ? floorTable->count : 0)) {
      say(em::Message::Level::Problem, what + " must copy a room of the game (its \"copy\" is another new room); the room stays a plain copy of the original.");
      continue;
    }
    const uint32_t sourceGroup = Be32(row.bytes.data() + 0x2C);
    const std::string sourceName = TocName(tocBytes, toc, sourceGroup);
    if (sourceName.empty()) {
      say(em::Message::Level::Problem, what + ": the room it copies has no archive in the archive list; the room stays a plain copy of the original.");
      continue;
    }
    std::vector<uint8_t> archive;
    if (!job.readFile(sourceName + ".fsys", archive)) {
      say(em::Message::Level::Problem, what + ": the archive " + sourceName + ".fsys could not be read; the room stays a plain copy of the original.");
      continue;
    }
    FsysArchive fsys;
    if (!Fsys_Open(archive.data(), archive.size(), &fsys)) {
      say(em::Message::Level::Problem, what + ": " + sourceName + ".fsys is not an archive the port can read; the room stays a plain copy of the original.");
      continue;
    }
    std::vector<std::vector<uint8_t>> contents;
    std::vector<FsysReplacement> list;
    const auto folder = job.modFolders.find(row.mod);
    std::vector<std::pair<std::string, fs::path>> files;
    if (folder != job.modFolders.end()) {
      for (em::LayoutFile& f : em::LayoutFiles(folder->second, job.gameId, "rooms/" + row.key, true)) files.emplace_back(f.rel, f.path);
      std::sort(files.begin(), files.end());
    }
    contents.reserve(files.size());
    {
      std::string all;
      for (const auto& [name, path] : files) {
        std::vector<uint8_t> bytes;
        ReadFileBytes(path, bytes);
        all += Lower(name) + '\n' + std::to_string(bytes.size()) + '\n';
        all.append(bytes.begin(), bytes.end());
      }
      if (!files.empty()) xd::rooms::NoteRoomHash(row.key, engine::rooms::RoomSha1(reinterpret_cast<const uint8_t*>(all.data()), all.size()));
    }
    std::set<uint32_t> seen;
    fs::path recipePath;
    for (const auto& [name, path] : files) {
      if (name.find('/') != std::string::npos) continue;
      if (const std::string low = Lower(name); (low.size() > 4 && low.compare(low.size() - 4, 4, ".glb") == 0) ||
                                               (low.size() > 5 && low.compare(low.size() - 5, 5, ".gltf") == 0))
        continue;
      if (Lower(name) == "room.json") {
        recipePath = path;
        continue;
      }
      uint32_t entry = 0;
      if (!FindEntryIndex(fsys, name, entry) || !seen.insert(entry).second) {
        say(em::Message::Level::Problem, what + ": rooms/" + row.key + "/" + name + " names no entry of the archive it copies (" + sourceName +
                                             ".fsys), or an entry twice; ignored.");
        continue;
      }
      std::vector<uint8_t> data;
      if (!ReadFileBytes(path, data) || data.empty()) {
        say(em::Message::Level::Problem, what + ": rooms/" + row.key + "/" + name + " could not be read; ignored.");
        continue;
      }
      FsysEntry old;
      Fsys_Entry(&fsys, entry, &old);
      std::string why;
      if (job.checkEntry && !job.checkEntry(static_cast<int>(old.type), row.mod, data, rows, why)) {
        say(em::Message::Level::Problem, what + ": rooms/" + row.key + "/" + name + " is not usable (" + why + "); the copied room's own file is kept.");
        continue;
      }
      contents.push_back(std::move(data));
      list.push_back({entry, contents.back().data(), static_cast<uint32_t>(contents.back().size())});
    }
    std::vector<uint8_t> recipeEntrances, recipeCamera;
    std::vector<engine::rooms::ShapeDoor> recipeDoors;
    std::vector<std::vector<uint16_t>> doorExitIds;
    engine::rooms::RoomRecipe::WorldMap worldMap;
    uint32_t mapHash = 0;
    std::vector<uint8_t> markerArchive;
    xd::rooms::BuiltRoom recipeEffects;
    if (!recipePath.empty()) {
      std::vector<uint8_t> json;
      xd::rooms::BuiltRoom room;
      bool taken = false;
      if (!ReadFileBytes(recipePath, json)) {
        say(em::Message::Level::Problem, what + ": rooms/" + row.key + "/room.json could not be read; the room stays a plain copy of the original.");
      } else if (!xd::rooms::BuildRoom(std::string(json.begin(), json.end()), sourceName, job.readFile, job.discFiles, room, PartReader(files))) {
        for (const std::string& p : room.problems) say(em::Message::Level::Problem, what + ": rooms/" + row.key + "/room.json: " + p);
        say(em::Message::Level::Problem, what + ": the room recipe is not usable; the room stays a plain copy of the original (no map or collision of the mod is used).");
      } else if (seen.count(room.base.entries[size_t(room.base.map)].index) != 0 ||
                 (room.base.collision >= 0 && seen.count(room.base.entries[size_t(room.base.collision)].index) != 0)) {
        say(em::Message::Level::Problem, what + ": rooms/" + row.key + "/room.json makes the map and collision, but the mod also gives them as files (#N.bin); the recipe is ignored.");
      } else {
        contents.push_back(room.out.map);
        list.push_back({room.base.entries[size_t(room.base.map)].index, contents.back().data(), static_cast<uint32_t>(contents.back().size())});
        if (room.base.collision >= 0) {
          contents.push_back(room.out.collision);
          list.push_back({room.base.entries[size_t(room.base.collision)].index, contents.back().data(), static_cast<uint32_t>(contents.back().size())});
        }
        for (const std::string& line : room.report) say(em::Message::Level::Info, "Room recipe \"" + row.key + "\": " + line);
        if (room.recipe.entrancesGiven) recipeEntrances = engine::rooms::EntranceBytes(room.recipe.entrances);
        if (room.recipe.cameraGiven) recipeCamera = engine::rooms::CameraBytes(room.recipe.camera);
        recipeDoors = room.recipe.shape.given ? room.recipe.shape.doors : room.recipe.exits;
        doorExitIds = room.out.doorExitIds;
        worldMap = room.recipe.worldMap;
        markerArchive = room.out.markerArchive;
        mapHash = 2166136261u;
        for (uint8_t b : room.out.map) mapHash = (mapHash ^ b) * 16777619u;
        recipeEffects.out.particleBank = std::move(room.out.particleBank);
        recipeEffects.out.effects = room.out.effects;
        taken = true;
      }
      (void)taken;
    }
    size_t size = 0;
    uint8_t* built = list.empty() ? nullptr : Fsys_Rebuild(archive.data(), archive.size(), list.data(), list.size(), &size);
    std::vector<uint8_t> out;
    if (built != nullptr) {
      out.assign(built, built + size);
      std::free(built);
    } else {
      if (!list.empty()) {
        say(em::Message::Level::Problem, what + ": the archive could not be made; the room stays a plain copy of the original.");
        continue;
      }
      out = archive;
    }
    if (std::string problem; !xd::rooms::AddParticleEntry(out, recipeEffects, problem)) {
      say(em::Message::Level::Problem, what + ": " + problem + "; the room stays a plain copy of the original.");
      continue;
    }
    const uint32_t group = ++nextGroup;
    if (recipeEffects.out.effects > 0) xd::rooms::NoteEffectsFloor(row.id);
    if (out.size() >= 12) PutBe32(out.data() + 8, group);
    std::string name = "xdmod_" + Sanitize(row.key) + "_" + std::to_string(group);
    if (name.size() > 40) name.resize(40);
    while (usedNames.count(Lower(name + ".fsys")) != 0) name += "_";
    usedNames.insert(Lower(name + ".fsys"));
    newGroups.emplace_back(group, name);
    job.outFiles.push_back({name + ".fsys", std::move(out), row.mod});
    for (int lang = 0; lang < 5; lang++) PutBe32(row.bytes.data() + 0x2C + 4 * lang, group);
    const auto listRow = [&](const char* table, std::vector<uint8_t> bytes) {
      em::AddedRow a;
      a.table = table, a.id = row.id, a.row = row.row, a.copyOf = 0, a.key = row.key + "." + table;
      a.mod = row.mod, a.modName = row.modName, a.where = "rooms/" + row.key + "/room.json";
      a.bytes = std::move(bytes);
      extra.push_back(std::move(a));
    };
    if (!recipeEntrances.empty()) listRow("floor_positions", recipeEntrances);
    if (!recipeCamera.empty()) listRow("floor_camera", recipeCamera);
    const uint32_t newFloor = row.id;
    uint32_t madeDoors = 0;
    if (doors != nullptr && !doorBytes.empty() && floorTable != nullptr && !floorBytes.empty()) {
      const uint32_t sourceId = static_cast<uint32_t>(floorBytes[floorTable->places[0].offset + static_cast<size_t>(row.copyOf) * 64 + 2]) << 8 |
                                floorBytes[floorTable->places[0].offset + static_cast<size_t>(row.copyOf) * 64 + 3];
      for (uint32_t i = 0; i < doors->count; i++) {
        const size_t at = doors->places[0].offset + static_cast<size_t>(i) * doors->entrySize;
        if (at + doors->entrySize > doorBytes.size()) break;
        if ((static_cast<uint32_t>(doorBytes[at + 0x0C]) << 8 | doorBytes[at + 0x0D]) != sourceId) continue;
        em::AddedRow d;
        d.table = "floor_door_list";
        d.row = d.id = doorCount++;
        d.copyOf = i;
        d.key = row.key + ".door" + std::to_string(madeDoors++);
        d.mod = row.mod, d.modName = row.modName, d.where = row.where;
        d.bytes.assign(doorBytes.begin() + at, doorBytes.begin() + at + doors->entrySize);
        d.bytes[0x0C] = static_cast<uint8_t>(newFloor >> 8);
        d.bytes[0x0D] = static_cast<uint8_t>(newFloor);
        extra.push_back(std::move(d));
      }
    }
    uint32_t madeEvents = 0;
    if (events != nullptr && !eventBytes.empty() && floorTable != nullptr && !floorBytes.empty()) {
      const uint32_t sourceId = static_cast<uint32_t>(floorBytes[floorTable->places[0].offset + static_cast<size_t>(row.copyOf) * 64 + 2]) << 8 |
                                floorBytes[floorTable->places[0].offset + static_cast<size_t>(row.copyOf) * 64 + 3];
      for (uint32_t i = 0; i < events->count; i++) {
        const size_t at = events->places[0].offset + static_cast<size_t>(i) * events->entrySize;
        if (at + events->entrySize > eventBytes.size()) break;
        if ((static_cast<uint32_t>(eventBytes[at + 2]) << 8 | eventBytes[at + 3]) != sourceId) continue;
        em::AddedRow e;
        e.table = "floor_event_list";
        e.row = e.id = eventCount++;
        e.copyOf = i;
        e.key = row.key + ".event" + std::to_string(madeEvents++);
        e.mod = row.mod, e.modName = row.modName, e.where = row.where;
        e.bytes.assign(eventBytes.begin() + at, eventBytes.begin() + at + events->entrySize);
        e.bytes[2] = static_cast<uint8_t>(newFloor >> 8);
        e.bytes[3] = static_cast<uint8_t>(newFloor);
        if (std::getenv("XD_ROOMS_LOG") != nullptr) {
          std::string hex;
          char b[4];
          for (uint8_t v : e.bytes) { std::snprintf(b, sizeof b, "%02x", v); hex += b; }
          say(em::Message::Level::Info, "event row " + std::to_string(i) + " copied for " + row.key + ": " + hex);
        }
        extra.push_back(std::move(e));
      }
    }
    const auto floorOf = [&](const std::string& name) -> uint32_t {
      for (const em::AddedRow& r : rows) {
        if (r.table == "floordata" && r.mod == row.mod && Lower(r.key) == Lower(name)) return r.id;
      }
      if (floorTable == nullptr || floorBytes.empty()) return 0;
      for (uint32_t i = 0; i < floorTable->count; i++) {
        const size_t at = floorTable->places[0].offset + static_cast<size_t>(i) * 64;
        if (at + 64 > floorBytes.size()) break;
        if (Lower(TocName(tocBytes, toc, Be32(floorBytes.data() + at + 0x2C))) == Lower(name)) return static_cast<uint32_t>(floorBytes[at + 2]) << 8 | floorBytes[at + 3];
      }
      return 0;
    };
    for (size_t di = 0; di < recipeDoors.size(); di++) {
      const engine::rooms::ShapeDoor& d = recipeDoors[di];
      if (d.to.empty()) continue;
      const bool worldMapExit = Lower(d.to) == "world_map";
      const uint32_t target = worldMapExit ? kWorldMapFloor : floorOf(d.to);
      if (target == 0) {
        say(em::Message::Level::Problem, what + ": a door leads \"to\": \"" + d.to + "\", which is no room of this mod and no room of the disc; it keeps the base room's exit.");
        continue;
      }
      uint32_t changed = 0;
      const std::vector<uint16_t> none;
      const std::vector<uint16_t>& ids = di < doorExitIds.size() ? doorExitIds[di] : none;
      for (em::AddedRow& e : extra) {
        if (e.table != "floor_event_list" || e.key.compare(0, row.key.size() + 6, row.key + ".event") != 0 || e.bytes.size() < 0x1C || e.bytes[0] != 1) continue;
        if (std::find(ids.begin(), ids.end(), static_cast<uint16_t>(Be32(e.bytes.data() + 4))) == ids.end()) continue;
        PutBe32(e.bytes.data() + 8, 0x05960004u);
        PutBe32(e.bytes.data() + 0x0C, target);
        PutBe32(e.bytes.data() + 0x10, worldMapExit ? 0u : static_cast<uint32_t>(d.toEntrance));
        PutBe32(e.bytes.data() + 0x14, worldMapExit ? 0u : 1u);
        PutBe32(e.bytes.data() + 0x18, 0);
        changed++;
      }
      if (changed == 0 && !ids.empty()) {
        for (em::AddedRow& e : extra) {
          if (e.table != "floor_event_list" || e.key.compare(0, row.key.size() + 6, row.key + ".event") != 0 || e.bytes.size() < 0x1C) continue;
          if (std::find(ids.begin(), ids.end(), static_cast<uint16_t>(Be32(e.bytes.data() + 4))) != ids.end()) e.bytes[0] = 0;
        }
        for (uint16_t id : ids) {
          em::AddedRow e;
          e.table = "floor_event_list";
          e.row = e.id = eventCount++;
          e.copyOf = 0;
          e.key = row.key + ".event" + std::to_string(madeEvents++);
          e.mod = row.mod, e.modName = row.modName, e.where = row.where;
          e.bytes.assign(0x1C, 0);
          e.bytes[0] = 1;
          e.bytes[2] = static_cast<uint8_t>(newFloor >> 8), e.bytes[3] = static_cast<uint8_t>(newFloor);
          PutBe32(e.bytes.data() + 4, id);
          PutBe32(e.bytes.data() + 8, 0x05960004u);
          PutBe32(e.bytes.data() + 0x0C, target);
          PutBe32(e.bytes.data() + 0x10, worldMapExit ? 0u : static_cast<uint32_t>(d.toEntrance));
          PutBe32(e.bytes.data() + 0x14, worldMapExit ? 0u : 1u);
          extra.push_back(std::move(e));
          changed++;
        }
      }
      say(changed != 0 ? em::Message::Level::Info : em::Message::Level::Problem,
          what + ": the door " + std::to_string(di) + " leads to " + (worldMapExit ? std::string("the world map") : "\"" + d.to + "\" (floor " + std::to_string(target) + ", entrance " + std::to_string(d.toEntrance) + ")") +
              (changed != 0 ? " (" + std::to_string(changed) + " exit row(s))" : std::string(": no exit plane of the base room is in this door; it leads nowhere new")));
    }
    if (worldMap.given) {
      const uint32_t like = floorOf(worldMap.like);
      if (like == 0 || like == row.id) {
        say(em::Message::Level::Problem, what + ": \"world_map\": \"like\": \"" + worldMap.like + "\" is no room of the disc; the room gets no place on the world map.");
      } else {
        em::AddedRow w;
        w.table = "worldmap_place";
        w.id = row.id, w.row = 0, w.copyOf = 0, w.key = row.key + ".world_map";
        w.mod = row.mod, w.modName = row.modName, w.where = "rooms/" + row.key + "/room.json";
        w.bytes.resize(72);
        const auto putF = [&](size_t at, float v) {
          uint32_t bits;
          std::memcpy(&bits, &v, 4);
          PutBe32(w.bytes.data() + at, bits);
        };
        PutBe32(w.bytes.data(), like);
        for (int k = 0; k < 3; k++) putF(4 + 4 * size_t(k), worldMap.offset[k]);
        uint32_t flag = static_cast<uint32_t>(worldMap.flag);
        if (!worldMap.flagName.empty()) {
          flag = 0;
          for (const em::AddedRow& r : rows) {
            if (r.table == "flag_data" && r.mod == row.mod && r.key == worldMap.flagName) {
              flag = r.id;
              if (!r.bytes.empty() && (r.bytes[0] & 0x3F) < 2)
                say(em::Message::Level::Problem, what + ": \"world_map\": \"flag\": \"@" + worldMap.flagName + "\" has 1 bit; give it \"bits\": 2 (the map sets a place's flag to 2 once it is visited).");
            }
          }
          if (flag == 0) say(em::Message::Level::Problem, what + ": \"world_map\": \"flag\": \"@" + worldMap.flagName + "\" is no story flag of this mod (data/story_flags.json); the place is always shown.");
          else say(em::Message::Level::Info, what + ": the world map place shows once the mod's flag \"" + worldMap.flagName + "\" (" + std::to_string(flag) + ") is set");
        }
        PutBe32(w.bytes.data() + 16, flag);
        PutBe32(w.bytes.data() + 20, worldMap.picture == "none" ? 1u : worldMap.picture == "render" ? 2u : 0u);
        uint32_t markerLike = 0;
        if (!worldMap.markerLike.empty()) {
          markerLike = floorOf(worldMap.markerLike);
          if (markerLike == 0) {
            say(em::Message::Level::Problem, what + ": \"world_map\": \"marker\": \"like\": \"" + worldMap.markerLike + "\" is no room of the disc; the marker is the one of " + worldMap.like + ".");
          }
        }
        PutBe32(w.bytes.data() + 24, markerLike);
        putF(28, worldMap.markerScale);
        PutBe32(w.bytes.data() + 32, uint32_t(worldMap.markerColor[0]) << 24 | uint32_t(worldMap.markerColor[1]) << 16 | uint32_t(worldMap.markerColor[2]) << 8 | 0xFFu);
        PutBe32(w.bytes.data() + 36, mapHash);
        for (int k = 0; k < 3; k++) putF(40 + 4 * size_t(k), worldMap.pictureEye[k]), putF(52 + 4 * size_t(k), worldMap.pictureAt[k]);
        putF(64, worldMap.pictureFov);
        w.bytes.insert(w.bytes.end(), worldMap.name.begin(), worldMap.name.end());
        w.bytes.push_back(0);
        w.bytes.insert(w.bytes.end(), worldMap.text.begin(), worldMap.text.end());
        w.bytes.push_back(0);
        if (!markerArchive.empty()) {
          PutBe32(w.bytes.data() + 68, static_cast<uint32_t>(markerArchive.size()));
          w.bytes.insert(w.bytes.end(), markerArchive.begin(), markerArchive.end());
        }
        extra.push_back(std::move(w));
        say(em::Message::Level::Info, what + ": a place on the world map, \"" + worldMap.name + "\", next to the place of " + worldMap.like);
      }
    }
    char line[256];
    std::snprintf(line, sizeof line, "New room \"%s\" (mod %s): floor %u, archive %s.fsys (group %u), a copy of %s.fsys with %zu entr%s of the mod, %u door row(s), %u event row(s)",
                  row.key.c_str(), row.mod.c_str(), row.id, name.c_str(), group, sourceName.c_str(), list.size(), list.size() == 1 ? "y" : "ies", madeDoors, madeEvents);
    say(em::Message::Level::Info, line);
    if (mods.find(row.mod) == std::string::npos) mods += (mods.empty() ? "" : ", ") + row.mod;
  }
  for (em::AddedRow& d : extra) rows.push_back(std::move(d));
  if (!newGroups.empty()) job.outFiles.push_back({tocPath, AddToc(toc, newGroups), mods});
}

void BuildPeopleModels(em::RowsJob& job) {
  if (job.rows == nullptr) return;
  std::vector<em::AddedRow>& rows = *job.rows;
  const auto say = [&](em::Message::Level level, const std::string& text) { if (job.say) job.say(level, text); };
  std::map<std::string, uint32_t> idByFile;
  std::string tocPath = "GSfsys.toc";
  for (const std::string& f : job.discFiles) {
    if (Lower(f) == "gsfsys.toc") tocPath = f;
  }
  for (em::AddedRow& row : rows) {
    if (row.table != "peopleInfoData") continue;
    const auto it = row.assets.find("model");
    const std::string what = "The mod \"" + row.mod + "\", the model of the person row \"" + row.key + "\" (" + row.where + ")";
    if (it == row.assets.end() || row.bytes.size() < 8) continue;
    const auto folder = job.modFolders.find(row.mod);
    fs::path file;
    if (folder == job.modFolders.end() || !em::ResolveLayoutFile(folder->second, job.gameId, it->second, file)) {
      say(em::Message::Level::Problem, what + ": there is no file " + it->second + " in the mod; the row keeps the model of the row it copies.");
      continue;
    }
    std::vector<uint8_t> model;
    if (!ReadFileBytes(file, model) || model.size() < 0x40 || model.size() > 614400) {
      say(em::Message::Level::Problem, what + ": " + it->second + " could not be read, or is not a model file (it must be 64 bytes to 614,400 bytes); the row keeps the model of the row it copies.");
      continue;
    }
    uint32_t id = 0;
    const auto known = idByFile.find(file.generic_string());
    if (known != idByFile.end()) {
      id = known->second;
    } else {
      std::vector<uint8_t> tocBytes;
      Toc toc;
      for (const em::RowsJob::OutFile& o : job.outFiles) {
        if (o.discPath == tocPath) tocBytes = o.data;
      }
      if (tocBytes.empty()) job.readFile(tocPath, tocBytes);
      std::string archiveFile = ReadToc(tocBytes, toc) ? TocName(tocBytes, toc, 0x9A) : std::string();
      if (archiveFile.empty()) {
        say(em::Message::Level::Problem, what + ": the game's shared people archive is not in its archive list; the row keeps the model of the row it copies.");
        continue;
      }
      archiveFile += ".fsys";
      for (const std::string& f : job.discFiles) {
        if (Lower(f) == Lower(archiveFile)) archiveFile = f;
      }
      em::RowsJob::OutFile* made = nullptr;
      for (em::RowsJob::OutFile& o : job.outFiles) {
        if (Lower(o.discPath) == Lower(archiveFile)) made = &o;
      }
      std::vector<uint8_t> archive;
      if (made != nullptr) archive = made->data;
      else if (!job.readFile(archiveFile, archive)) {
        say(em::Message::Level::Problem, what + ": " + archiveFile + " could not be read; the row keeps the model of the row it copies.");
        continue;
      }
      FsysArchive fsys;
      if (!Fsys_Open(archive.data(), archive.size(), &fsys)) {
        say(em::Message::Level::Problem, what + ": " + archiveFile + " is not an archive the port can read; the row keeps the model of the row it copies.");
        continue;
      }
      std::set<uint32_t> ids;
      for (uint32_t i = 0; i < fsys.count; i++) {
        FsysEntry e;
        if (Fsys_Entry(&fsys, i, &e)) ids.insert(e.id);
      }
      id = 0x7C00;
      while (ids.count(id) != 0 || (id & 0xFFFF) == 0) id++;
      for (const auto& [f, used] : idByFile) {
        if (used >= id) id = used + 1;
      }
      size_t size = 0;
      uint8_t* built = Fsys_AddEntry(archive.data(), archive.size(), static_cast<uint16_t>(id), 2, "modperson", model.data(), static_cast<uint32_t>(model.size()), true, &size);
      if (built == nullptr) {
        say(em::Message::Level::Problem, what + ": the shared people archive could not be given a new model; the row keeps the model of the row it copies.");
        continue;
      }
      std::vector<uint8_t> out(built, built + size);
      std::free(built);
      if (made != nullptr) made->data = std::move(out);
      else job.outFiles.push_back({archiveFile, std::move(out), row.mod});
      idByFile[file.generic_string()] = id;
      say(em::Message::Level::Info, what + ": " + it->second + " is a new model (number " + std::to_string(id) + ") in " + archiveFile);
    }
    const uint32_t old = Be32(row.bytes.data() + 4);
    PutBe32(row.bytes.data() + 4, (id << 16) | (old & 0xFFFF));
  }
}

namespace {

struct ObjectsRoom {
  uint32_t floorId = 0, floorRow = 0, group = 0, sourceGroup = 0;
  bool isNew = false;
  std::string archive;
};

uint32_t CountRows(const std::vector<em::AddedRow>& rows, const std::string& table) {
  uint32_t n = 0;
  for (const em::AddedRow& r : rows) n += r.table == table;
  return n;
}

void BuildObjects(em::RowsJob& job) {
  std::vector<em::AddedRow>& rows = *job.rows;
  const auto say = [&](em::Message::Level level, const std::string& text) { if (job.say) job.say(level, text); };
  std::string tocPath = "GSfsys.toc";
  for (const std::string& f : job.discFiles) {
    if (Lower(f) == "gsfsys.toc") tocPath = f;
  }
  const auto tableBytes = [&](const char* name, const em::DataTable*& t, std::vector<uint8_t>& bytes) {
    t = job.catalog != nullptr ? job.catalog->FindTable(name) : nullptr;
    bytes.clear();
    if (t != nullptr && !t->places.empty() && !job.readEntry(t->places[0].archive, t->places[0].entry, bytes)) bytes.clear();
  };
  const em::DataTable *floorTable = nullptr, *doorTable = nullptr, *soundTable = nullptr, *chestTable = nullptr, *eventTable = nullptr;
  std::vector<uint8_t> floorBytes, doorBytes, soundBytes, ignore;
  tableBytes("floordata", floorTable, floorBytes);
  tableBytes("floor_door_list", doorTable, doorBytes);
  tableBytes("floorsoundTbl", soundTable, soundBytes);
  tableBytes("floor_tresure_list", chestTable, ignore);
  tableBytes("floor_event_list", eventTable, ignore);
  if (floorTable == nullptr || !floorTable->addable) {
    for (const auto& [modId, folder] : job.modFolders) {
      if (em::HasLayoutFolder(folder, job.gameId, "objects")) say(em::Message::Level::Info, "The mod \"" + modId + "\": objects of rooms (people, zones, chests, music, doors) are not used in this edition of the game.");
    }
    return;
  }
  const em::NameList* floorNames = job.catalog != nullptr ? job.catalog->FindList("floor") : nullptr;
  const em::NameList* itemNames = job.catalog != nullptr ? job.catalog->FindList("item") : nullptr;
  struct PeopleOwner {
    bool additive = false;
    uint32_t next = xd::objects::kModPeopleBase;
  };
  std::map<uint32_t, PeopleOwner> peopleOwners;

  for (const auto& [modId, folder] : job.modFolders) {
    std::vector<fs::path> files;
    for (const em::LayoutFile& f : em::LayoutFiles(folder, job.gameId, "objects", false)) {
      if (Lower(fs::path(f.rel).extension().string()) == ".json") files.push_back(f.path);
    }
    std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b) { return a.filename() < b.filename(); });
    for (const fs::path& file : files) {
      const std::string room = file.stem().string();
      const std::string what = "objects/" + file.filename().string() + " of the mod \"" + modId + "\"";
      std::vector<uint8_t> raw;
      if (!ReadFileBytes(file, raw)) { say(em::Message::Level::Problem, what + " could not be read; ignored."); continue; }
      xd::objects::Room spec;
      std::vector<std::string> problems;
      std::string notAdditive;
      const bool additiveFile = em::ObjectsAreAdditive(std::string(raw.begin(), raw.end()), &notAdditive);
      const auto report = [&] {
        for (const std::string& p : problems) say(em::Message::Level::Problem, what + ": " + p);
        problems.clear();
      };
      if (!xd::objects::Parse(std::string(raw.begin(), raw.end()), spec, problems)) { report(); continue; }
      report();

      ObjectsRoom r;
      std::string modName = modId;
      const em::AddedRow* newRow = nullptr;
      for (const em::AddedRow& row : rows) {
        if (row.table == "floordata" && row.mod == modId && row.key == room) newRow = &row;
      }
      if (newRow != nullptr) {
        r.isNew = true;
        r.floorId = newRow->id;
        r.floorRow = newRow->row;
        r.group = Be32(newRow->bytes.data() + 0x2C);
        if (floorTable != nullptr && !floorBytes.empty() && newRow->copyOf < floorTable->count) {
          r.sourceGroup = Be32(floorBytes.data() + floorTable->places[0].offset + static_cast<size_t>(newRow->copyOf) * 64 + 0x2C);
        }
        modName = newRow->modName;
      } else if (floorNames != nullptr && floorTable != nullptr && !floorBytes.empty()) {
        bool found = false;
        for (const auto& [name, number] : floorNames->names) {
          if (Lower(name) != Lower(room)) continue;
          const size_t at = floorTable->places[0].offset + static_cast<size_t>(number) * 64;
          if (at + 64 > floorBytes.size()) continue;
          r.floorRow = number;
          r.floorId = static_cast<uint32_t>(floorBytes[at + 2]) << 8 | floorBytes[at + 3];
          r.group = Be32(floorBytes.data() + at + 0x2C);
          found = true;
          break;
        }
        if (!found) {
          say(em::Message::Level::Problem, what + ": no room of that name (a room the mod adds with newroom, or a disc room's archive name, xd_data_mods <disc> --names floor); ignored.");
          continue;
        }
      } else {
        say(em::Message::Level::Problem, what + ": the game's room table could not be read; ignored.");
        continue;
      }
      std::vector<uint8_t> tocBytes;
      Toc toc;
      for (const em::RowsJob::OutFile& o : job.outFiles) {
        if (o.discPath == tocPath) tocBytes = o.data;
      }
      if (tocBytes.empty()) job.readFile(tocPath, tocBytes);
      if (!ReadToc(tocBytes, toc)) { say(em::Message::Level::Problem, what + ": the archive list could not be read; ignored."); continue; }
      const std::string archiveName = TocName(tocBytes, toc, r.group);
      if (archiveName.empty()) { say(em::Message::Level::Problem, what + ": the room has no archive in the archive list; ignored."); continue; }
      r.archive = archiveName + ".fsys";
      for (const std::string& f : job.discFiles) {
        if (Lower(f) == Lower(r.archive)) r.archive = f;
      }
      em::RowsJob::OutFile* made = nullptr;
      for (em::RowsJob::OutFile& o : job.outFiles) {
        if (Lower(o.discPath) == Lower(r.archive)) made = &o;
      }
      std::vector<uint8_t> archive;
      if (made != nullptr) {
        archive = made->data;
      } else if (!job.readFile(r.archive, archive)) {
        say(em::Message::Level::Problem, what + ": the archive " + r.archive + " could not be read; ignored.");
        continue;
      }
      FsysArchive fsys;
      if (!Fsys_Open(archive.data(), archive.size(), &fsys)) {
        say(em::Message::Level::Problem, what + ": " + r.archive + " is not an archive the port can read; ignored.");
        continue;
      }
      uint32_t scriptEntry = 0xFFFFFFFFu;
      for (uint32_t i = 0; i < fsys.count && scriptEntry == 0xFFFFFFFFu; i++) {
        FsysEntry e;
        if (Fsys_Entry(&fsys, i, &e) && e.type == 7) scriptEntry = i;
      }
      std::vector<uint8_t> script;
      if (scriptEntry != 0xFFFFFFFFu) {
        uint32_t size = 0;
        if (uint8_t* p = Fsys_Extract(&fsys, scriptEntry, &size)) {
          script.assign(p, p + size);
          std::free(p);
        }
        if (!Tiga_Validate(script.data(), script.size(), nullptr, 0)) script.clear();
      }

      xd::objects::Lookups ask;
      ask.floorId = r.floorId;
      std::vector<std::string> luaNames, luaTexts;
      std::vector<TigaLuaCall> luaCalls;
      const uint32_t oldFunctions = script.empty() ? 0 : Tiga_FunctionCount(script.data(), script.size());
      ask.luaFunction = [&](int kind, const std::string& lua, const long args[3]) {
        if (script.empty()) return -1;
        const size_t at = luaCalls.size();
        luaNames.push_back("pxa_" + std::to_string(oldFunctions + at));
        luaTexts.push_back(lua.find(':') != std::string::npos ? lua : modId + ":" + lua);
        TigaLuaCall c{};
        c.kind = kind, c.a = static_cast<int32_t>(args[0]), c.b = static_cast<int32_t>(args[1]), c.c = static_cast<int32_t>(args[2]);
        luaCalls.push_back(c);
        return static_cast<int>(oldFunctions + at);
      };
      ask.peopleRow = [&](const std::string& name, long& row) {
        for (const em::AddedRow& pr : rows) {
          if (pr.table == "peopleInfoData" && pr.mod == modId && Lower(pr.key) == Lower(name)) { row = static_cast<long>(pr.row); return true; }
        }
        return false;
      };
      ask.function = [&](const std::string& fn) {
        return script.empty() ? -1 : static_cast<int>(Tiga_FindFunction(script.data(), script.size(), fn.c_str()));
      };
      ask.flag = [&](const std::string& name, uint32_t& id) {
        for (const em::AddedRow& row : rows) {
          if (row.table == "flag_data" && row.mod == modId && row.key == name) { id = row.id; return true; }
        }
        return false;
      };
      ask.item = [&](const std::string& name, uint32_t& id) {
        char* end = nullptr;
        const unsigned long n = std::strtoul(name.c_str(), &end, 10);
        if (end != name.c_str() && *end == '\0') { id = static_cast<uint32_t>(n); return true; }
        if (itemNames == nullptr) return false;
        const std::string key = em::NameKey(name);
        int hits = 0;
        for (const auto& [nm, number] : itemNames->names) {
          if (em::NameKey(nm) == key) { id = number; hits++; }
        }
        return hits == 1;
      };
      ask.doorRow = [&](long index, std::vector<uint8_t>& out) {
        if (doorTable == nullptr || index < 0 || static_cast<uint32_t>(index) >= doorTable->count) return false;
        const size_t at = doorTable->places[0].offset + static_cast<size_t>(index) * doorTable->entrySize;
        if (at + doorTable->entrySize > doorBytes.size()) return false;
        out.assign(doorBytes.begin() + at, doorBytes.begin() + at + doorTable->entrySize);
        return true;
      };
      ask.song = [](const std::string& name) { return xd::sound::SongNumber(name); };
      ask.musicOf = [&](const std::string& like, std::vector<std::vector<uint8_t>>& out) {
        if (floorNames == nullptr || floorTable == nullptr || soundTable == nullptr || floorBytes.empty() || soundBytes.empty()) return false;
        for (const auto& [name, number] : floorNames->names) {
          if (Lower(name) != Lower(like)) continue;
          const size_t at = floorTable->places[0].offset + static_cast<size_t>(number) * 64;
          if (at + 64 > floorBytes.size()) return false;
          const uint32_t id = static_cast<uint32_t>(floorBytes[at + 2]) << 8 | floorBytes[at + 3];
          for (uint32_t i = 0; i < soundTable->count; i++) {
            const size_t s = soundTable->places[0].offset + static_cast<size_t>(i) * soundTable->entrySize;
            if (s + 12 > soundBytes.size()) break;
            if ((static_cast<uint32_t>(soundBytes[s + 2]) << 8 | soundBytes[s + 3]) == id) out.emplace_back(soundBytes.begin() + s, soundBytes.begin() + s + 12);
          }
          return true;
        }
        return false;
      };
      xd::objects::Built built;
      xd::objects::Build(spec, ask, built, problems);
      report();

      {
        std::set<uint32_t> here, shared;
        for (uint32_t i = 0; i < fsys.count; i++) {
          FsysEntry e;
          if (Fsys_Entry(&fsys, i, &e)) here.insert(e.id);
        }
        bool sharedKnown = false;
        std::string sharedName = TocName(tocBytes, toc, 0x9A);
        if (!sharedName.empty()) {
          sharedName += ".fsys";
          for (const std::string& f : job.discFiles) {
            if (Lower(f) == Lower(sharedName)) sharedName = f;
          }
          std::vector<uint8_t> sb;
          FsysArchive sf;
          if (job.readFile(sharedName, sb) && Fsys_Open(sb.data(), sb.size(), &sf)) {
            for (uint32_t i = 0; i < sf.count; i++) {
              FsysEntry e;
              if (Fsys_Entry(&sf, i, &e)) shared.insert(e.id);
            }
            sharedKnown = true;
          }
        }
        const auto loads = [&](uint32_t resource) { return here.count(resource >> 16) != 0 || shared.count(resource >> 16) != 0; };
        if (sharedKnown) {
          std::vector<uint8_t> peopleBytes;
          const em::DataTable* peopleTable = nullptr;
          tableBytes("peopleInfoData", peopleTable, peopleBytes);
          if (peopleTable != nullptr) {
            for (const xd::objects::Person& pr : spec.people) {
              const size_t at = peopleTable->places[0].offset + static_cast<size_t>(pr.model) * peopleTable->entrySize;
              if (pr.model < 0 || static_cast<uint32_t>(pr.model) >= peopleTable->count || at + 8 > peopleBytes.size()) continue;
              if (!loads(Be32(peopleBytes.data() + at + 4))) {
                say(em::Message::Level::Warning, what + ": the model of person \"" + pr.name + "\" (peopleInfoData row " + std::to_string(pr.model) +
                    ") is not in the shared people archive or this room's archive: the person will be missing (the log says person setup failed).");
              }
            }
          }
          if (!spec.chests.empty()) {
            bool used[3] = {false, false, false};
            for (const xd::objects::Chest& ch : spec.chests) used[ch.look == "pickup" ? 1 : ch.look == "pickup2" ? 2 : 0] = true;
            const uint32_t models[3] = {0x2F80400u, 0x2F90400u, 0x2FA0400u};
            for (int mi = 0; mi < 3; mi++) {
              if (!used[mi]) continue;
              const uint32_t res = models[mi];
              char hex[16];
              std::snprintf(hex, sizeof hex, "0x%X", res);
              if (!loads(res)) say(em::Message::Level::Warning, what + ": the chest model " + hex + " is not in the shared people archive or this room's archive: chests will be missing.");
            }
          }
        }
        const size_t mine = spec.people.size() + spec.chests.size();
        if (mine >= 40) {
          say(em::Message::Level::Warning, what + ": " + std::to_string(spec.people.size()) + " people + " + std::to_string(spec.chests.size()) +
              " chests: the game has ONE pool of 48 people (the hero, up to 3 party members, the room's own people that load on entry, every chest); the room's own + yours + chests must stay at 44 or fewer or some are silently missing.");
        }
      }
      if (!built.people.empty() && script.empty()) {
        say(em::Message::Level::Problem, what + ": the room has no readable script, so its people can not be listed in it (they would never talk); the people are left out.");
        built.people.clear(), built.personNames.clear();
      }
      uint32_t peopleBase = xd::objects::kModPeopleBase;
      if (!built.people.empty() || spec.replacePeople) {
        const bool shareable = additiveFile && !r.isNew;
        const auto owner = peopleOwners.find(r.floorId);
        if (owner != peopleOwners.end() && !(shareable && owner->second.additive)) {
          say(em::Message::Level::Problem, what + ": another mod already adds people to this room" +
              (shareable ? std::string(" and that mod changes more than it adds, so the two can not share the room") : std::string()) + "; these people are left out.");
          built.people.clear(), built.personNames.clear(), built.personTalks.clear();
        } else {
          if (owner != peopleOwners.end()) peopleBase = owner->second.next;
          const uint32_t total = peopleBase + static_cast<uint32_t>(built.personNames.size()) - xd::objects::kModPeopleBase;
          if (total > xd::objects::kMaxPeople) {
            say(em::Message::Level::Problem, what + ": together the mods would add " + std::to_string(total) + " people to this room (at most " +
                std::to_string(xd::objects::kMaxPeople) + "); these people are left out.");
            built.people.clear(), built.personNames.clear(), built.personTalks.clear();
          } else {
            peopleOwners[r.floorId] = {shareable, peopleBase + static_cast<uint32_t>(built.personNames.size())};
            if (peopleBase != xd::objects::kModPeopleBase) say(em::Message::Level::Info, what + ": its people are numbered from " + std::to_string(peopleBase) + " (another mod's people come first)");
          }
        }
      }
      if (!luaCalls.empty() && !script.empty()) {
        for (size_t i = 0; i < luaCalls.size(); i++) luaCalls[i].name = luaNames[i].c_str(), luaCalls[i].lua = luaTexts[i].c_str();
        std::vector<uint32_t> pairs;
        for (size_t i = 0; i < built.personNames.size(); i++) {
          if (i < built.personTalks.size() && built.personTalks[i]) pairs.push_back(r.group), pairs.push_back(peopleBase + static_cast<uint32_t>(i));
        }
        size_t grownSize = 0;
        uint8_t* grown = Tiga_AppendLuaCalls(script.data(), script.size(), luaCalls.data(), luaCalls.size(), pairs.data(), pairs.size() / 2, &grownSize);
        if (grown != nullptr) {
          script.assign(grown, grown + grownSize);
          std::free(grown);
          say(em::Message::Level::Info, "Objects of the room \"" + room + "\": " + std::to_string(luaCalls.size()) + " function(s) added to the room's script for the mod's story functions");
        } else {
          say(em::Message::Level::Problem, what + ": the room's script could not be given the functions for the mod's story functions; they are left out.");
          built.people.clear(), built.personNames.clear(), built.personTalks.clear(), built.areas.clear();
        }
      }

      if (!script.empty()) {
        std::vector<uint32_t> from, to;
        for (size_t i = 0; i < built.personNames.size(); i++) {
          from.push_back(Tiga_PersonPlaceholder(built.personNames[i].c_str()));
          to.push_back(peopleBase + static_cast<uint32_t>(i));
        }
        size_t remapped = from.empty() ? 0 : Tiga_RemapPeople(script.data(), script.size(), 1, from.data(), to.data(), from.size());
        std::vector<uint32_t> gfrom = {TIGA_THIS_ROOM}, gto = {r.group};
        if (r.isNew && r.sourceGroup != 0 && r.sourceGroup != r.group) {
          gfrom.push_back(r.sourceGroup), gto.push_back(r.group);
        }
        const size_t groups = Tiga_RemapPeople(script.data(), script.size(), 0, gfrom.data(), gto.data(), gfrom.size());
        if (!built.personNames.empty() || groups != 0) {
          say(em::Message::Level::Info, "Objects of the room \"" + room + "\": the script's people table: " + std::to_string(remapped) + " person number(s) and " + std::to_string(groups) + " group(s) set (group " + std::to_string(r.group) + ")");
        }
        FsysReplacement rep{scriptEntry, script.data(), static_cast<uint32_t>(script.size())};
        size_t size = 0;
        uint8_t* b = Fsys_Rebuild(archive.data(), archive.size(), &rep, 1, &size);
        if (b != nullptr) {
          std::vector<uint8_t> out(b, b + size);
          std::free(b);
          if (r.isNew && out.size() >= 12) PutBe32(out.data() + 8, r.group);
          if (made != nullptr) made->data = std::move(out);
          else job.outFiles.push_back({r.archive, std::move(out), modId});
        } else {
          say(em::Message::Level::Problem, what + ": the room's archive could not be rebuilt with the people table; the people are left out.");
          built.people.clear(), built.personNames.clear();
        }
      }

      const auto addRow = [&](const std::string& table, uint32_t id, uint32_t row, uint32_t copyOf, const std::string& key, std::vector<uint8_t> bytes) {
        em::AddedRow a;
        a.table = table, a.id = id, a.row = row, a.copyOf = copyOf, a.key = key, a.mod = modId, a.modName = modName;
        a.where = "objects/" + file.filename().string();
        a.bytes = std::move(bytes);
        rows.push_back(std::move(a));
      };
      const auto grow = [&](const char* table, const em::DataTable* t, const std::vector<std::vector<uint8_t>>& list, const std::vector<std::string>& names) {
        for (size_t i = 0; i < list.size(); i++) {
          const uint32_t row = (t != nullptr ? t->count : 0) + CountRows(rows, table);
          addRow(table, row, row, 0, room + "." + (i < names.size() ? names[i] : std::to_string(i)), list[i]);
        }
      };
      if (!built.people.empty() || spec.replacePeople) {
        addRow("floor_chars", peopleBase, r.floorRow, spec.replacePeople ? 1 : 0, room + "." + modId + ".people", built.people);
      }
      grow("floor_tresure_list", chestTable, built.chests, built.chestNames);
      grow("floor_event_list", eventTable, built.events, built.eventNames);
      grow("floor_door_list", doorTable, built.doors, built.doorNames);
      std::vector<std::string> musicNames;
      for (size_t i = 0; i < built.music.size(); i++) musicNames.push_back("music" + std::to_string(i));
      grow("floorsoundTbl", soundTable, built.music, musicNames);
      for (const xd::objects::AreaZone& z : built.areas) {
        std::vector<uint8_t> b(z.script != 0 ? 36 : 16);
        xd::objects::PutBeF32(b.data(), z.x), xd::objects::PutBeF32(b.data() + 4, z.y);
        xd::objects::PutBeF32(b.data() + 8, z.z), xd::objects::PutBeF32(b.data() + 12, z.radius);
        if (z.script != 0) {
          xd::objects::PutBe32(b.data() + 16, z.script);
          for (int k = 0; k < 4; k++) xd::objects::PutBe32(b.data() + 20 + 4 * size_t(k), static_cast<uint32_t>(z.args[k]));
        }
        addRow("floor_zone", r.floorId, CountRows(rows, "floor_zone"), 0, room + "." + z.name, std::move(b));
      }
      char line[320];
      std::snprintf(line, sizeof line,
                    "Objects of the room \"%s\" (floor %u, mod %s): %zu people, %zu chests, %zu event zones, %zu area zones, %zu door rows, %zu music rows",
                    room.c_str(), r.floorId, modId.c_str(), built.personNames.size(), built.chests.size(), built.events.size(),
                    built.areas.size(), built.doors.size(), built.music.size());
      say(em::Message::Level::Info, line);
    }
  }
}

}

namespace {

constexpr uint32_t kRoomTextFirstKey = 900000;
constexpr uint32_t kRoomTextLastKey = 0xFFFFF;

bool LikeBankBytes(em::RowsJob& job, uint8_t out[8]) {
  static const char* const kArchives[] = {"D1_labo_1F.fsys", "D1_garage_1F.fsys", "B1_1.fsys"};
  for (const char* name : kArchives) {
    for (const std::string& f : job.discFiles) {
      if (Lower(f) != Lower(name)) continue;
      std::vector<uint8_t> a;
      if (!job.readFile(f, a)) continue;
      FsysArchive fsys;
      if (!Fsys_Open(a.data(), a.size(), &fsys)) continue;
      for (uint32_t i = 0; i < fsys.count; i++) {
        FsysEntry e;
        if (!Fsys_Entry(&fsys, i, &e) || e.type != 5) continue;
        uint32_t size = 0;
        if (uint8_t* p = Fsys_Extract(&fsys, i, &size)) {
          const bool ok = size >= 8;
          if (ok) std::memcpy(out, p, 8);
          std::free(p);
          if (ok) return true;
        }
      }
    }
  }
  return false;
}

void BuildRoomTexts(em::RowsJob& job) {
  std::vector<em::AddedRow>& rows = *job.rows;
  const auto say = [&](em::Message::Level level, const std::string& text) { if (job.say) job.say(level, text); };
  std::string tocPath = "GSfsys.toc";
  for (const std::string& f : job.discFiles) {
    if (Lower(f) == "gsfsys.toc") tocPath = f;
  }
  const em::DataTable* floorTable = job.catalog != nullptr ? job.catalog->FindTable("floordata") : nullptr;
  const em::NameList* floorNames = job.catalog != nullptr ? job.catalog->FindList("floor") : nullptr;
  std::vector<uint8_t> floorBytes;
  if (floorTable != nullptr && !floorTable->places.empty() && !job.readEntry(floorTable->places[0].archive, floorTable->places[0].entry, floorBytes)) floorBytes.clear();
  for (const auto& [modId, folder] : job.modFolders) {
    std::error_code ec;
    const fs::path dir = folder / "texts";
    if (!fs::is_directory(dir, ec)) continue;
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
      if (e.is_regular_file(ec) && Lower(e.path().extension().string()) == ".json") files.push_back(e.path());
    }
    std::sort(files.begin(), files.end());
    for (const fs::path& file : files) {
      const std::string room = file.stem().string();
      const std::string what = "texts/" + file.filename().string() + " of the mod \"" + modId + "\"";
      if (floorTable == nullptr || !floorTable->addable) {
        say(em::Message::Level::Info, what + ": text for rooms is not used in this edition of the game.");
        continue;
      }
      std::vector<uint8_t> raw;
      if (!ReadFileBytes(file, raw)) { say(em::Message::Level::Problem, what + " could not be read; ignored."); continue; }
      em::json::Value doc;
      em::json::Reader reader(std::string_view(reinterpret_cast<const char*>(raw.data()), raw.size()));
      if (!reader.Document(doc) || doc.kind != em::json::Value::Kind::Object) {
        say(em::Message::Level::Problem, what + " is not a JSON { ... } block (" + reader.Error() + "); ignored.");
        continue;
      }
      const auto tx = doc.fields.find("texts");
      if (tx == doc.fields.end() || tx->second.kind != em::json::Value::Kind::Object || tx->second.order.empty()) {
        say(em::Message::Level::Problem, what + " needs \"texts\": { \"900000\": \"words\", ... }; ignored.");
        continue;
      }
      std::vector<std::pair<uint32_t, std::string>> texts;
      bool bad = false;
      for (const std::string& k : tx->second.order) {
        const em::json::Value& v = tx->second.fields.at(k);
        char* end = nullptr;
        const unsigned long key = std::strtoul(k.c_str(), &end, 10);
        std::string why;
        if (end == k.c_str() || *end != '\0' || key < kRoomTextFirstKey || key > kRoomTextLastKey) {
          say(em::Message::Level::Problem, what + ": the text number \"" + k + "\" must be a whole number from 900000 up (the game's own banks use smaller ones).");
          bad = true;
        } else if (v.kind != em::json::Value::Kind::String) {
          say(em::Message::Level::Problem, what + ": text " + k + " needs its words in quotes.");
          bad = true;
        } else if (!CheckMessageText(v.text, why)) {
          say(em::Message::Level::Problem, what + ": text " + k + ": " + why + ".");
          bad = true;
        } else {
          texts.emplace_back(static_cast<uint32_t>(key), v.text);
        }
      }
      if (bad) continue;
      std::sort(texts.begin(), texts.end());

      std::vector<uint8_t> tocBytes;
      Toc toc;
      for (const em::RowsJob::OutFile& o : job.outFiles) {
        if (o.discPath == tocPath) tocBytes = o.data;
      }
      if (tocBytes.empty()) job.readFile(tocPath, tocBytes);
      if (!ReadToc(tocBytes, toc)) { say(em::Message::Level::Problem, what + ": the archive list could not be read; ignored."); continue; }
      uint32_t group = 0;
      bool found = false;
      for (const em::AddedRow& row : rows) {
        if (row.table == "floordata" && row.mod == modId && row.key == room && row.bytes.size() >= 0x30) {
          group = Be32(row.bytes.data() + 0x2C);
          found = true;
        }
      }
      if (!found && floorNames != nullptr && !floorBytes.empty()) {
        for (const auto& [name, number] : floorNames->names) {
          if (Lower(name) != Lower(room)) continue;
          const size_t at = floorTable->places[0].offset + static_cast<size_t>(number) * 64;
          if (at + 64 > floorBytes.size()) continue;
          group = Be32(floorBytes.data() + at + 0x2C);
          found = true;
          break;
        }
      }
      const std::string archiveName = found ? TocName(tocBytes, toc, group) : std::string();
      if (archiveName.empty()) {
        say(em::Message::Level::Problem, what + ": no room of that name (a room the mod adds with newroom, or a disc room's archive name, xd_data_mods <disc> --names floor); ignored.");
        continue;
      }
      std::string archivePath = archiveName + ".fsys";
      for (const std::string& f : job.discFiles) {
        if (Lower(f) == Lower(archivePath)) archivePath = f;
      }
      em::RowsJob::OutFile* made = nullptr;
      for (em::RowsJob::OutFile& o : job.outFiles) {
        if (Lower(o.discPath) == Lower(archivePath)) made = &o;
      }
      std::vector<uint8_t> archive;
      if (made != nullptr) archive = made->data;
      else if (!job.readFile(archivePath, archive)) { say(em::Message::Level::Problem, what + ": the archive " + archivePath + " could not be read; ignored."); continue; }
      FsysArchive fsys;
      if (!Fsys_Open(archive.data(), archive.size(), &fsys)) { say(em::Message::Level::Problem, what + ": " + archivePath + " is not an archive the port can read; ignored."); continue; }
      std::set<uint32_t> ids;
      bool hasBank = false;
      for (uint32_t i = 0; i < fsys.count; i++) {
        FsysEntry e;
        if (!Fsys_Entry(&fsys, i, &e)) continue;
        ids.insert(e.id);
        hasBank = hasBank || e.type == 5;
      }
      uint32_t id = 0x7E00;
      while (ids.count(id) != 0) id++;
      uint8_t like[8];
      std::vector<uint8_t> bank;
      std::string error;
      if (!LikeBankBytes(job, like) || !BuildMessageBank(0, texts, like, bank, error)) {
        say(em::Message::Level::Problem, what + ": the text bank could not be made (" + (error.empty() ? std::string("no room bank of the disc to take the language from") : error) + "); ignored.");
        continue;
      }
      size_t size = 0;
      uint8_t* built = Fsys_AddEntry(archive.data(), archive.size(), static_cast<uint16_t>(id), 5, "modtext", bank.data(), static_cast<uint32_t>(bank.size()), true, &size);
      if (built == nullptr) { say(em::Message::Level::Problem, what + ": the room's archive could not be given a text bank; ignored."); continue; }
      std::vector<uint8_t> out(built, built + size);
      std::free(built);
      if (made != nullptr) made->data = std::move(out);
      else job.outFiles.push_back({archivePath, std::move(out), modId});
      char line[256];
      std::snprintf(line, sizeof line, "Text of the room \"%s\" (mod %s): %zu message(s) in a new text bank in %s (%s)", room.c_str(), modId.c_str(), texts.size(),
                    archivePath.c_str(), hasBank ? "next to the room's own bank" : "the room had no bank");
      say(em::Message::Level::Info, line);
    }
  }
}

}

constexpr uint32_t kAppendedEntranceBase = 32;
static void AppendDiscEntrances(em::RowsJob& job, const std::string& archiveName, const std::string& modId, const std::vector<engine::rooms::RecipeEntrance>& entrances) {
  const auto say = [&](em::Message::Level level, const std::string& text) { if (job.say) job.say(level, text); };
  const std::string what = "The recipe rooms/" + archiveName + "/room.json of the mod \"" + modId + "\"";
  const em::DataTable* floorTable = job.catalog != nullptr ? job.catalog->FindTable("floordata") : nullptr;
  std::vector<uint8_t> floorBytes, tocBytes;
  std::string tocPath = "GSfsys.toc";
  for (const std::string& f : job.discFiles) {
    if (Lower(f) == "gsfsys.toc") tocPath = f;
  }
  Toc toc;
  if (floorTable == nullptr || floorTable->places.empty() || !job.readEntry(floorTable->places[0].archive, floorTable->places[0].entry, floorBytes) ||
      !job.readFile(tocPath, tocBytes) || !ReadToc(tocBytes, toc)) {
    say(em::Message::Level::Problem, what + ": the room table or the archive list could not be read; its entrances are not added.");
    return;
  }
  uint32_t floorId = 0;
  for (uint32_t i = 0; i < floorTable->count && floorId == 0; i++) {
    const size_t at = floorTable->places[0].offset + static_cast<size_t>(i) * 64;
    if (at + 64 > floorBytes.size()) break;
    if (Lower(TocName(tocBytes, toc, Be32(floorBytes.data() + at + 0x2C))) == Lower(archiveName)) floorId = static_cast<uint32_t>(floorBytes[at + 2]) << 8 | floorBytes[at + 3];
  }
  if (floorId == 0) {
    say(em::Message::Level::Problem, what + ": no room of the game uses this archive; its entrances are not added.");
    return;
  }
  uint32_t next = 0;
  for (const em::AddedRow& r : *job.rows) {
    if (r.table == "floor_positions_append") next = std::max(next, r.row + 1);
  }
  const uint32_t firstNew = next;
  for (const engine::rooms::RecipeEntrance& e : entrances) {
    em::AddedRow a;
    a.table = "floor_positions_append";
    a.id = floorId, a.row = next++, a.copyOf = 0, a.key = archiveName + ".entrance" + std::to_string(a.row);
    a.mod = modId, a.modName = modId, a.where = "rooms/" + archiveName + "/room.json";
    a.bytes = engine::rooms::EntranceBytes({e});
    if (!e.exitOf.empty()) {
      uint32_t found = 0;
      for (em::AddedRow& r : *job.rows) {
        if (r.table != "floor_event_list" || r.mod != modId || r.bytes.size() < 0x1C || r.bytes[0] != 1) continue;
        if (r.key.compare(0, e.exitOf.size() + 6, e.exitOf + ".event") != 0) continue;
        if (Be32(r.bytes.data() + 0x0C) != floorId) continue;
        PutBe32(r.bytes.data() + 0x10, kAppendedEntranceBase + (a.row - firstNew));
        found++;
      }
      if (found == 0) say(em::Message::Level::Problem, what + ": exit_of \"" + e.exitOf + "\": that room has no exit going to this room; the entrance is added, nothing uses it.");
    }
    job.rows->push_back(std::move(a));
  }
  say(em::Message::Level::Info, what + ": " + std::to_string(entrances.size()) + " entrance(s) added after the room's own");
}

static void BuildDiscRooms(em::RowsJob& job) {
  const auto say = [&](em::Message::Level level, const std::string& text) { if (job.say) job.say(level, text); };
  std::set<std::string> added;
  for (const em::AddedRow& r : *job.rows) {
    if (r.table == "floordata") added.insert(r.mod + "/" + Lower(r.key));
  }
  std::set<std::string> done;
  for (const auto& [modId, folder] : job.modFolders) {
    std::set<std::string> names;
    for (const em::LayoutFile& f : em::LayoutFiles(folder, job.gameId, "rooms", true)) {
      if (Lower(fs::path(f.rel).filename().string()) != "room.json") continue;
      const fs::path parent = fs::path(f.rel).parent_path();
      if (parent.empty() || parent.has_parent_path()) continue;
      names.insert(parent.string());
    }
    for (const std::string& name : names) {
      if (added.count(modId + "/" + Lower(name)) != 0) continue;
      const std::string archiveFile = xd::rooms::FindArchiveFile(job.discFiles, name);
      if (archiveFile.empty()) continue;
      const std::string what = "The recipe rooms/" + name + "/room.json of the mod \"" + modId + "\"";
      if (!done.insert(Lower(name)).second) {
        say(em::Message::Level::Problem, what + ": another mod already changes the room " + name + " (its pieces and entrances would have to be built on each other's); this one is ignored. "
            "Only one mod can give a room of the game pieces or entrances; several mods can still add people, zones and chests to it.");
        continue;
      }
      std::vector<uint8_t> json;
      std::vector<std::pair<std::string, fs::path>> files;
      for (em::LayoutFile& f : em::LayoutFiles(folder, job.gameId, "rooms/" + name, true)) files.emplace_back(f.rel, f.path);
      std::sort(files.begin(), files.end());
      fs::path recipePath;
      for (const auto& [rel, path] : files) {
        if (Lower(rel) == "room.json") recipePath = path;
      }
      if (recipePath.empty() || !ReadFileBytes(recipePath, json)) continue;
      xd::rooms::BuiltRoom room;
      if (!xd::rooms::BuildRoom(std::string(json.begin(), json.end()), name, job.readFile, job.discFiles, room, PartReader(files))) {
        for (const std::string& p : room.problems) say(em::Message::Level::Problem, what + ": " + p);
        say(em::Message::Level::Problem, what + " is not usable; the room stays as the disc has it.");
        continue;
      }
      {
        std::string all;
        for (const auto& [rel, path] : files) {
          std::vector<uint8_t> bytes;
          ReadFileBytes(path, bytes);
          all += Lower(rel) + '\n' + std::to_string(bytes.size()) + '\n';
          all.append(bytes.begin(), bytes.end());
        }
        if (!em::RecipeIsAdditive(std::string(json.begin(), json.end()), nullptr)) {
          xd::rooms::NoteRoomHash(name, engine::rooms::RoomSha1(reinterpret_cast<const uint8_t*>(all.data()), all.size()));
        }
      }
      for (const std::string& line : room.report) say(em::Message::Level::Info, "Room recipe \"" + name + "\": " + line);
      if (room.recipe.cameraGiven) say(em::Message::Level::Info, what + ": 'camera' is not used for a room of the disc: it keeps its own.");
      if (room.recipe.entrancesGiven) AppendDiscEntrances(job, name, modId, room.recipe.entrances);
      if (room.out.effects > 0 && room.archive.size() >= 12) {
        const uint32_t group = Be32(room.archive.data() + 8);
        const em::DataTable* floorTable = job.catalog != nullptr ? job.catalog->FindTable("floordata") : nullptr;
        std::vector<uint8_t> floorBytes;
        if (floorTable != nullptr && !floorTable->places.empty() && job.readEntry(floorTable->places[0].archive, floorTable->places[0].entry, floorBytes)) {
          for (uint32_t i = 0; i < floorTable->count; i++) {
            const size_t at = floorTable->places[0].offset + size_t(i) * 64;
            if (at + 64 > floorBytes.size()) break;
            if (Be32(floorBytes.data() + at + 0x2C) == group) xd::rooms::NoteEffectsFloor(uint32_t(floorBytes[at + 2]) << 8 | floorBytes[at + 3]);
          }
        }
      }
      job.outFiles.push_back({archiveFile, std::move(room.archive), modId});
      say(em::Message::Level::Info, "Room of the disc \"" + name + "\" (mod " + modId + "): changed by its recipe; " + archiveFile + " is replaced");
    }
  }
}

void BuildRooms(em::RowsJob& job) {
  xd::rooms::ClearEffectsFloors();
  BuildNewRooms(job);
  BuildDiscRooms(job);
  xd::faces::BuildPictures(job);
  xd::species::BuildSpecies(job);
  xd::sound::BuildSounds(job);
  BuildPeopleModels(job);
  BuildObjects(job);
  BuildRoomTexts(job);
}

}
