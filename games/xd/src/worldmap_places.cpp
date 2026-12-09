#include "xd_worldmap_places.h"
#include "xd_added_rows.h"
#include "data/xd_data_mods.h"

#include <sdk_port.h>

#include <dolphin/types.h>
#include <game/gcdata.h>
#include <game/worldMapData.h>
#include <game/pxdvs/app/floor/floorData.h>

#include "xd_test_run.h"
#include "xd_user_folder.h"
#include <hd_textures.h>
#include <save_thumbnail.h>

#include <dolphin/gx.h>
#include <dolphin/gx/GXAurora.h>
enum GSgfxLayerID {};
enum GSgfxLayerType {};
#include <game/gsgfxlayer.h>
struct GSgfxLayer : public GSgfxLayerData {};
#include <game/effects.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

extern "C" {
extern void* worldmapXD_data;
extern s32* worldmapXD_data_number;
extern void* worldmapXD_msgdata;
extern s32* worldmapXD_msgdata_number;
extern WorldMapCameraData* worldmap_cameradata;
extern u32* worldmap_cameradata_number;
void soundStopEnv(u32 time);
s32 GSmsgPrint2(s32 layer, s32 x, s32 y, u32 color, u32 msg);
u32 GSflagGet(s32 id);
s32 menuGetCursor(s32 id);
u8 menuScriptGetOpenWorldMapFlag(void);
void* GSresGetResourceAllGroup(u32 id);
void* GSresGetResource(u32 group, u32 id);
void GSresFreeResource(u32 group, u32 id);
void GSresRegisterResource(void* mem, u32 group, u32 id, u8 (*freeFunc)(void*, u32, u32));
u32 floorGetCurrentGroupID(void);
FloorData* floorDataBiosGetCurrentPtr(void);
u32 floorReadMakeModelResID(u32 id);
void* HSD_ArchiveGetPublicAddress(void* archive, const char* symbol);
s32 HSD_ArchiveParse(void* archive, void* src, u32 size);
void* GSmodelLoad(void* set, void* header);
void GSmodelFree(void* model);
struct PortWmVec { float x, y, z; };
void GSmodelGetPosition(void* model, PortWmVec* position);
void GSmodelSetPosition(void* model, PortWmVec* position);
void GSmodelSetVisibility(void* model, u8 visible);
void GSmodelSetRenderLayer(void* model, s32 count, s32* layers);
u32 GSmodelCanAnimate(void* model);
void GSmodelSetBoundCheck(void* model, u8 enable);
void GSmodelSetScale(void* model, PortWmVec* scale);
void GSmodelEnableModulation(void* model, u8* color);
void GSmodelDrawModel(void* model, GSgfxLayer* layer, int pass);
void GSmodelSetRenderCamera(void* model, void* camera);
void* GScameraCreate(void);
void GScameraSetPerspective(void* camera, f32 fov, f32 aspect, f32 nearZ, f32 farZ);
void GScameraSetPosition(void* camera, f32* position);
void GScameraLookAt(void* camera, f32* up, f32* interest);
void GScameraLoadActiveCameraMatrix(int layerId);
void* GScameraGetMatrixPtr(void* camera);
void GScameraGetPerspective(void* camera, f32* fov, f32* aspect, f32* nearZ, f32* farZ);
s32 GSfloorGetCurrent(void);
int floorGetFloorState(void);
void* GStextureCreate(u16 width, u16 height, s32 format, s32 tlutFormat, u8 mipLevels);
void* GStextureLockImage(void* tex, u8 level);
u32 GStextureUnlockImage(void* tex);
void GStextureFree(void* tex);
void* menuSpriteBiosGetPtr(u32 id);
void* menuSpriteBiosGetValPtr(void* sprite);
void windowDrawSprite(s16 x, s16 y, void* ctx, u16 key, u32 flags, s32 layer);
void (*PortInput_SetFrameHook(void (*hook)(uint32_t frame)))(uint32_t frame);
}

namespace {

constexpr uint32_t kTextBase = 0xFFC00;
constexpr int kMaxPlaces = 12;
constexpr uint32_t kMarkerBase = 0x80;

constexpr uint32_t kPictureBase = 0xC0;
constexpr size_t kRowHead = 72;

struct Place {
  uint32_t floor = 0, like = 0, flag = 0, picture = 0;
  uint32_t markerLike = 0, color = 0xFFFFFFFFu, mapHash = 0, rowHash = 0;
  float offset[3] = {}, scale = 1.f, eye[3] = {}, at[3] = {}, fov = 50.f;
  std::string name, text, mod;
  std::vector<uint8_t> own;
};

std::vector<Place> sPlaces;
bool sRead = false;
WorldMapData* sTable = nullptr;
s32 sCount = 0, sDiscCount = 0;
void* sDiscTable = nullptr;
uint8_t* sMsgCopy = nullptr;
s32 sMsgCount = 0;
std::vector<int> sLikeRow;
std::vector<int> sMarkerRow;

uint32_t Be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }

const std::vector<Place>& Places() {
  if (sRead) return sPlaces;
  sRead = true;
  for (const engine::mods::AddedRow& r : xd::added::Rows()) {
    if (r.table != "worldmap_place" || r.bytes.size() < kRowHead + 2) continue;
    if (int(sPlaces.size()) >= kMaxPlaces) {
      std::fprintf(stderr, "[world map] %s: more than %d places from mods; this one is left out\n", r.key.c_str(), kMaxPlaces);
      continue;
    }
    Place p;
    p.floor = r.id;
    p.like = Be32(r.bytes.data());
    for (int k = 0; k < 3; k++) {
      const uint32_t bits = Be32(r.bytes.data() + 4 + 4 * k);
      std::memcpy(&p.offset[k], &bits, 4);
    }
    p.flag = Be32(r.bytes.data() + 16);
    p.picture = Be32(r.bytes.data() + 20);
    const auto f32At = [&](size_t at) {
      const uint32_t bits = Be32(r.bytes.data() + at);
      float v;
      std::memcpy(&v, &bits, 4);
      return v;
    };
    p.markerLike = Be32(r.bytes.data() + 24);
    p.scale = f32At(28);
    p.color = Be32(r.bytes.data() + 32);
    p.mapHash = Be32(r.bytes.data() + 36);
    for (int k = 0; k < 3; k++) p.eye[k] = f32At(40 + 4 * size_t(k)), p.at[k] = f32At(52 + 4 * size_t(k));
    p.fov = f32At(64);
    p.rowHash = 2166136261u;
    for (uint8_t b : r.bytes) p.rowHash = (p.rowHash ^ b) * 16777619u;
    const uint32_t ownSize = Be32(r.bytes.data() + 68);
    if (ownSize != 0 && ownSize < r.bytes.size() - kRowHead) p.own.assign(r.bytes.end() - ptrdiff_t(ownSize), r.bytes.end());
    const char* s = reinterpret_cast<const char*>(r.bytes.data() + kRowHead);
    const char* end = reinterpret_cast<const char*>(r.bytes.data() + r.bytes.size() - p.own.size());
    p.name.assign(s, strnlen(s, size_t(end - s)));
    s += p.name.size() + 1;
    if (s < end) p.text.assign(s, strnlen(s, size_t(end - s)));
    p.mod = r.mod;
    sPlaces.push_back(std::move(p));
  }
  return sPlaces;
}

uint32_t NameId(size_t k) { return (xd::data::kAddedTextGroup << 20) | (kTextBase + 2 * uint32_t(k)); }
uint32_t InfoId(size_t k) { return NameId(k) + 1; }

bool PrepareTable() {
  if (worldmapXD_data == nullptr || worldmapXD_data_number == nullptr) return false;
  if (sTable != nullptr && worldmapXD_data == sTable) return true;
  const auto& places = Places();
  sDiscTable = worldmapXD_data;
  sDiscCount = *worldmapXD_data_number;
  const auto* disc = static_cast<const WorldMapData*>(sDiscTable);
  sCount = sDiscCount + s32(places.size());
  sTable = static_cast<WorldMapData*>(PortMem_LowAlloc(sizeof(WorldMapData) * size_t(sCount), 16));
  std::memcpy(sTable, disc, sizeof(WorldMapData) * size_t(sDiscCount));
  sLikeRow.assign(places.size(), -1);
  sMarkerRow.clear();
  for (size_t k = 0; k < places.size(); k++) {
    const Place& p = places[k];
    WorldMapData& w = sTable[size_t(sDiscCount) + k];
    for (s32 i = 0; i < sDiscCount; i++) {
      if (disc[i].floorID == p.like) sLikeRow[k] = i;
    }
    if (sLikeRow[k] >= 0) {
      w = disc[sLikeRow[k]];
    } else {
      std::fprintf(stderr, "[world map] %s: the room it is like (floor %u) is no place of the world map; the place is copied from the first\n", p.name.c_str(), p.like);
      w = disc[0];
      sLikeRow[k] = 0;
    }
    w.flag = p.flag;
    w.floorID = p.floor;
    w.msgID = InfoId(k);
    w.pad18 = NameId(k);
    w.model = (w.model & 0xFFFFFF00u) | (kMarkerBase + uint32_t(k));
    if (p.picture == 1) w.snap = 0x33F;
    sMarkerRow.push_back(sLikeRow[k]);
    if (p.markerLike != 0) {
      for (s32 i = 0; i < sDiscCount; i++) {
        if (disc[i].floorID == p.markerLike) sMarkerRow.back() = i;
      }
      if (sMarkerRow.back() == sLikeRow[k] && disc[sLikeRow[k]].floorID != p.markerLike) {
        std::fprintf(stderr, "[world map] %s: the marker's place (floor %u) is no place of the world map; the marker is the like place's\n", p.name.c_str(), p.markerLike);
      }
    }
  }
  worldmapXD_data = sTable;
  static s32 count;
  count = sCount;
  worldmapXD_data_number = &count;
  if (worldmapXD_msgdata != nullptr && worldmapXD_msgdata_number != nullptr) {
    sMsgCount = *worldmapXD_msgdata_number;
    sMsgCopy = static_cast<uint8_t*>(PortMem_LowAlloc(sizeof(WorldMapMsgData) * size_t(sMsgCount + 1), 16));
    std::memset(sMsgCopy, 0, sizeof(WorldMapMsgData) * size_t(sMsgCount + 1));
    std::memcpy(sMsgCopy, worldmapXD_msgdata, sizeof(WorldMapMsgData) * size_t(sMsgCount));
    worldmapXD_msgdata = sMsgCopy;
  }
  std::fprintf(stderr, "[world map] %zu place(s) of mods added after the disc's %d\n", places.size(), sDiscCount);
  if (std::getenv("XD_WORLDMAP_LOG") != nullptr && worldmap_cameradata != nullptr && worldmap_cameradata_number != nullptr) {
    for (u32 i = 0; i < *worldmap_cameradata_number; i++) {
      const WorldMapCameraData& c = worldmap_cameradata[i];
      std::fprintf(stderr, "[world map] camera %u: pos (%.1f %.1f %.1f) a %.1f b %.1f c %.3f fov %.1f\n", i, c.pos.x, c.pos.y, c.pos.z, c.a, c.b, c.c, c.fov);
    }
    for (s32 i = 0; i < sCount; i++) std::fprintf(stderr, "[world map] row %d: floor %u camera %d flag %u\n", int(i), sTable[i].floorID, int(sTable[i].camera), u32(sTable[i].flag));
  }
  return true;
}

u8 UnloadMarker(void* model, u32, u32) {
  GSmodelFree(model);
  return 1;
}

constexpr u32 kJointBytes = 0x40;
constexpr u32 kHidden = 1u << 4, kPtcl = 1u << 5, kSpline = 1u << 14, kPass = 0x1C0000u, kRootPass = 0x70000000u;

struct OwnMarker {
  uint8_t* archive = nullptr;
  u32 dobj = 0, flags = 0;
  bool tried = false;
  uint8_t* copy = nullptr;
  size_t copyBytes = 0;
};
std::vector<OwnMarker> sOwn;

u32 Rd(const void* p, u32 at) { return gc_rd32(static_cast<const u8*>(p) + at); }
void Wr(void* p, u32 at, u32 v) { gc_wr32(static_cast<u8*>(p) + at, v); }
void* At(u32 address) { return address != 0 ? pc_ptr32(address) : nullptr; }

int CountJoints(u32 joint, int depth) {
  if (joint == 0 || depth > 64) return 0;
  return 1 + CountJoints(Rd(At(joint), 8), depth + 1) + CountJoints(Rd(At(joint), 0xC), depth + 1);
}

u32 CopyJoints(u32 joint, uint8_t*& out, int depth) {
  if (joint == 0 || depth > 64) return 0;
  uint8_t* mine = out;
  out += kJointBytes;
  std::memcpy(mine, At(joint), kJointBytes);
  Wr(mine, 8, CopyJoints(Rd(mine, 8), out, depth + 1));
  Wr(mine, 0xC, CopyJoints(Rd(mine, 0xC), out, depth + 1));
  return gc_addr32(mine);
}

void ClearMeshes(u32 joint, int depth) {
  if (joint == 0 || depth > 64) return;
  void* j = At(joint);
  if ((Rd(j, 4) & (kPtcl | kSpline)) == 0) Wr(j, 0x10, 0);
  for (u32 c = Rd(j, 8); c != 0; c = Rd(At(c), 0xC)) ClearMeshes(c, depth + 1);
}

void* JoinOwnMarker(size_t k, void* likeSet) {
  const Place& p = sPlaces[k];
  if (sOwn.size() < sPlaces.size()) sOwn.resize(sPlaces.size());
  OwnMarker& o = sOwn[k];
  if (!o.tried) {
    o.tried = true;
    constexpr size_t kRecord = 0x80;
    o.archive = static_cast<uint8_t*>(PortMem_LowAlloc(kRecord + p.own.size(), 32));
    std::memcpy(o.archive + kRecord, p.own.data(), p.own.size());
    void* scene = nullptr;
    if (HSD_ArchiveParse(o.archive, o.archive + kRecord, u32(p.own.size())) == 0) scene = HSD_ArchiveGetPublicAddress(o.archive, "scene_data");
    void* sets = scene != nullptr ? At(Rd(scene, 0)) : nullptr;
    void* set = sets != nullptr ? At(Rd(sets, 0)) : nullptr;
    void* joint = set != nullptr ? At(Rd(set, 0)) : nullptr;
    if (joint == nullptr || Rd(joint, 0x10) == 0) {
      std::fprintf(stderr, "[world map] %s: its own marker model can not be read; the like place's marker is used\n", p.name.c_str());
      o.dobj = 0;
    } else {
      o.dobj = Rd(joint, 0x10), o.flags = Rd(joint, 4);
    }
  }
  if (o.dobj == 0 || likeSet == nullptr) return nullptr;
  const u32 root = Rd(likeSet, 0);
  const int joints = CountJoints(root, 0);
  if (joints == 0) return nullptr;
  const size_t need = 16 + size_t(joints) * kJointBytes;
  if (o.copyBytes < need) {
    o.copy = static_cast<uint8_t*>(PortMem_LowAlloc(need, 32));
    o.copyBytes = need;
  }
  std::memcpy(o.copy, likeSet, 16);
  uint8_t* next = o.copy + 16;
  const u32 newRoot = CopyJoints(root, next, 0);
  Wr(o.copy, 0, newRoot);
  u32 base = 0;
  for (u32 c = Rd(At(newRoot), 8); c != 0 && base == 0; c = Rd(At(c), 0xC)) {
    if (Rd(At(c), 0x10) != 0 && Rd(At(c), 8) != 0 && (Rd(At(c), 4) & (kPtcl | kSpline)) == 0) base = c;
  }
  if (base == 0) {
    std::fprintf(stderr, "[world map] %s: the like marker has no base with a building on it; the like place's marker is used\n", p.name.c_str());
    return nullptr;
  }
  const u32 building = Rd(At(base), 8);
  void* b = At(building);
  if ((Rd(b, 4) & (kPtcl | kSpline)) != 0) return nullptr;
  ClearMeshes(building, 0);
  Wr(b, 0x10, o.dobj);
  Wr(b, 4, (Rd(b, 4) & ~kHidden) | (o.flags & kPass));
  Wr(At(newRoot), 4, Rd(At(newRoot), 4) | (o.flags & kRootPass));
  return o.copy;
}

void MakeMarkers() {
  const auto& places = Places();
  FloorData* fd = floorDataBiosGetCurrentPtr();
  const u32 group = floorGetCurrentGroupID();
  if (fd == nullptr) return;
  const u32 base = floorReadMakeModelResID(fd->mapResID);
  void* archive = GSresGetResource(group, fd->mapResID);
  struct Scene { gc_ptr32(gc_ptr32(void)) models; };
  auto* scene = archive != nullptr ? static_cast<Scene*>(HSD_ArchiveGetPublicAddress(archive, "scene_data")) : nullptr;
  static bool listed = false;
  if (!listed) {
    listed = true;
    for (s32 i = 0; i < sDiscCount; i++) {
      void* model = GSresGetResourceAllGroup(sTable[i].model);
      PortWmVec at = {0, 0, 0};
      if (model != nullptr) GSmodelGetPosition(model, &at);
      std::fprintf(stderr, "[world map] place %d: floor %u, marker at (%.1f %.1f %.1f)\n", int(i), sTable[i].floorID, at.x, at.y, at.z);
    }
  }
  for (size_t k = 0; k < places.size(); k++) {
    const WorldMapData& like = sTable[size_t(sLikeRow[k])];
    const WorldMapData& look = sTable[size_t(sMarkerRow[k])];
    const WorldMapData& mine = sTable[size_t(sDiscCount) + k];
    void* likeModel = GSresGetResourceAllGroup(like.model);
    if (scene == nullptr || likeModel == nullptr || (like.model & 0xFFFFFF00u) != base || (look.model & 0xFFFFFF00u) != base) {
      std::fprintf(stderr, "[world map] %s: the marker could not be made (model 0x%08X of the map not found)\n", places[k].name.c_str(), look.model);
      continue;
    }
    void* set = GC_AT(void*, scene->models, 4 * (look.model & 0xFFu));
    GSresFreeResource(group, mine.model);
    bool own = false;
    if (!places[k].own.empty()) {
      if (void* joined = JoinOwnMarker(k, set); joined != nullptr) set = joined, own = true;
    }
    void* m = set != nullptr ? GSmodelLoad(set, nullptr) : nullptr;
    if (m == nullptr) {
      std::fprintf(stderr, "[world map] %s: the marker could not be loaded\n", places[k].name.c_str());
      continue;
    }
    GSresRegisterResource(m, group, mine.model, UnloadMarker);
    s32 layer[1] = {0};
    GSmodelSetVisibility(m, 1);
    if (!GSmodelCanAnimate(m)) GSmodelSetBoundCheck(m, 1);
    GSmodelSetRenderLayer(m, 1, layer);
    PortWmVec pos;
    GSmodelGetPosition(likeModel, &pos);
    pos.x += places[k].offset[0], pos.y += places[k].offset[1], pos.z += places[k].offset[2];
    GSmodelSetPosition(m, &pos);
    if (places[k].scale != 1.f && places[k].scale > 0.f) {
      PortWmVec scale = {places[k].scale, places[k].scale, places[k].scale};
      GSmodelSetScale(m, &scale);
    }
    if (places[k].color != 0xFFFFFFFFu) {
      u8 rgba[4] = {u8(places[k].color >> 24), u8(places[k].color >> 16), u8(places[k].color >> 8), 255};
      GSmodelEnableModulation(m, rgba);
    }
    std::fprintf(stderr, "[world map] %s: marker 0x%08X at (%.1f %.1f %.1f), %s 0x%08X, scale %.2f, colour %08X; takes the hero to floor %u\n", places[k].name.c_str(),
                 mine.model, pos.x, pos.y, pos.z, own ? "the mod's own model on the base and motions of" : "a copy of", look.model, places[k].scale, places[k].color,
                 mine.floorID);
  }
}

int RowUnderCursor() {
  const s32 cursor = menuGetCursor(0x54);
  if (cursor < 0 || sTable == nullptr) return -1;
  s32 n = 0;
  for (s32 i = 0; i < sCount; i++) {
    if (sTable[i].flag == 0 || GSflagGet(s32(sTable[i].flag)) != 0) {
      if (n == cursor) return i;
      n++;
    }
  }
  return -1;
}

constexpr u32 kPicW = 512, kPicH = 384;

std::filesystem::path PicturePath(const Place& p) {
  std::string mod;
  for (char c : p.mod) mod += (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_') ? c : '_';
  char name[64];
  std::snprintf(name, sizeof name, "_%u_%08x.png", p.floor, p.rowHash);
  return xd::UserFolder() / "mod_pictures" / (mod + name);
}

void OnRenderPicture(GSgfxLayer* layer, int pass);

class PictureEffect : public GSeffect {
public:
  bool _update(f32) override { return true; }
  void _render(GSgfxLayer* layer, GSgfxLayerPass pass) override { OnRenderPicture(layer, (int)pass); }
};

enum class PicStep { Idle, Armed, Waiting };
PicStep sPicStep = PicStep::Idle;
int sPicPlace = -1;
uint32_t sPicSince = 0, sPicStable = 0, sPicLastFrame = 0;
void* sPicCamera = nullptr;
AuroraReadbackStream sPicStream = 0, sPicThrowaway = 0;
PictureEffect* sPicEffect = nullptr;
u64 sPicKey = 1000;
std::vector<bool> sPicTried;
void (*sPrevHook)(uint32_t) = nullptr;

void OnRenderPicture(GSgfxLayer* layer, int pass) {
  if (sPicStep != PicStep::Armed || layer == nullptr || pass != 1 || (int)layer->type != 0 || sPicPlace < 0) return;
  const Place& p = sPlaces[size_t(sPicPlace)];
  FloorData* fd = floorDataBiosGetCurrentPtr();
  if (fd == nullptr) return;
  const u32 group = floorGetCurrentGroupID();
  const u32 base = floorReadMakeModelResID(fd->mapResID);
  std::vector<void*> models;
  for (u32 i = 0; i < 64; i++) {
    void* m = GSresGetResource(group, base | i);
    if (m == nullptr) break;
    models.push_back(m);
  }
  if (models.empty()) return;
  f32 eye[3] = {p.eye[0], p.eye[1], p.eye[2]}, at[3] = {p.at[0], p.at[1], p.at[2]}, up[3] = {0.f, 1.f, 0.f};
  GScameraSetPerspective(sPicCamera, p.fov, float(kPicW) / float(kPicH), 1.f, 5000.f);
  GScameraSetPosition(sPicCamera, eye);
  GScameraLookAt(sPicCamera, up, at);
  for (void* m : models) GSmodelSetRenderCamera(m, sPicCamera);
  GXCreateFrameBuffer(kPicW, kPicH);
  GXClear(GX_TRUE, GX_TRUE, GX_TRUE, GXColor{0, 0, 0, 255}, 0xFFFFFF);
  GSmodelDrawModel(models[0], layer, 0);
  AuroraReadbackCaptureColorInStream(sPicThrowaway, sPicKey);
  GXRestoreFrameBuffer();
  GXCreateFrameBuffer(kPicW, kPicH);
  GXClear(GX_TRUE, GX_TRUE, GX_TRUE, GXColor{0, 0, 0, 255}, 0xFFFFFF);
  for (void* m : models) GSmodelDrawModel(m, layer, 0);
  for (void* m : models) GSmodelDrawModel(m, layer, 1);
  AuroraReadbackCaptureColorInStream(sPicStream, sPicKey);
  GXRestoreFrameBuffer();
  for (void* m : models) GSmodelSetRenderCamera(m, nullptr);
  GScameraLoadActiveCameraMatrix((int)layer->id);
  sPicStep = PicStep::Waiting;
  sPicSince = sPicLastFrame;
  std::fprintf(stderr, "[world map] %s: drawing its picture from the room (%zu map models, camera at (%.1f %.1f %.1f) looking at (%.1f %.1f %.1f), fov %.0f)\n", p.name.c_str(),
               models.size(), p.eye[0], p.eye[1], p.eye[2], p.at[0], p.at[1], p.at[2], p.fov);
}

void PictureFrame(uint32_t frame) {
  if (sPrevHook != nullptr) sPrevHook(frame);
  sPicLastFrame = frame;
  if (sPicStep == PicStep::Waiting) {
    std::vector<uint8_t> pixels(size_t(kPicW) * kPicH * 4);
    AuroraReadbackDest dest{sPicKey, pixels.data(), kPicW * kPicH * 4, GX_FALSE};
    AuroraReadbackGet(sPicStream, &dest, 1);
    const Place& p = sPlaces[size_t(sPicPlace)];
    if (dest.found != GX_FALSE) {
      for (size_t i = 3; i < pixels.size(); i += 4) pixels[i] = 255;
      const std::filesystem::path file = PicturePath(p);
      std::error_code ec;
      std::filesystem::create_directories(file.parent_path(), ec);
      const bool ok = engine::hdtex::WritePngRgba(file, kPicW, kPicH, pixels.data());
      std::fprintf(stderr, "[world map] %s: picture %s %s\n", p.name.c_str(), ok ? "made:" : "could NOT be written:", file.u8string().c_str());
    } else if (frame - sPicSince < 120) {
      return;
    } else {
      std::fprintf(stderr, "[world map] %s: no picture came back from the graphics (readback not available: anti-aliasing on?); the map shows its empty picture\n", p.name.c_str());
    }
    if (sPicEffect != nullptr) sPicEffect->Stop();
    sPicStep = PicStep::Idle;
    sPicPlace = -1;
    sPicKey++;
    return;
  }
  if (sPicStep != PicStep::Idle) return;
  const s32 floor = floorGetFloorState() != 0 ? GSfloorGetCurrent() : -1;
  int want = -1;
  for (size_t k = 0; k < sPlaces.size(); k++) {
    if (sPlaces[k].picture == 2 && s32(sPlaces[k].floor) == floor && !sPicTried[k]) want = int(k);
  }
  if (want < 0) {
    sPicStable = 0;
    return;
  }
  if (++sPicStable < 30) return;
  sPicTried[size_t(want)] = true;
  std::error_code ec;
  if (std::filesystem::exists(PicturePath(sPlaces[size_t(want)]), ec)) return;
  if (sPicEffect == nullptr) {
    sPicEffect = new PictureEffect();
    sPicCamera = GScameraCreate();
    sPicStream = AuroraReadbackCreateStream();
    sPicThrowaway = AuroraReadbackCreateStream();
  }
  if (sPicCamera == nullptr) return;
  sPicEffect->Start();
  sPicPlace = want;
  sPicStep = PicStep::Armed;
}

struct SpriteVal { s16 u, v, w, h; u32 tex; };
u8 UnloadPicture(void* tex, u32, u32) {
  GStextureFree(tex);
  return 1;
}

u32 PictureTexture(size_t k, int w, int h) {
  const u32 id = (sTable[size_t(sLikeRow[k])].model & 0xFFFFFF00u) | (kPictureBase + u32(k));
  if (GSresGetResourceAllGroup(id) != nullptr) return id;
  if (w < 4 || h < 4 || w > 1024 || h > 1024) return 0;
  std::ifstream in(PicturePath(sPlaces[k]), std::ios::binary);
  if (!in) return 0;
  std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  engine::memcard::thumbnail::Picture pic;
  std::string error;
  if (!engine::memcard::thumbnail::DecodePng(bytes, pic, error, true) || pic.Empty()) {
    std::fprintf(stderr, "[world map] %s: its picture could not be read (%s)\n", sPlaces[k].name.c_str(), error.c_str());
    return 0;
  }
  const int tw = (w + 3) & ~3, th = (h + 3) & ~3;
  void* tex = GStextureCreate(u16(tw), u16(th), 0x45, 0, 0);
  if (tex == nullptr) return 0;
  auto* data = static_cast<uint8_t*>(GStextureLockImage(tex, 0));
  const double sw = double(pic.width), sh = double(pic.height);
  double cw = sw, ch = sw * h / w;
  if (ch > sh) ch = sh, cw = sh * w / h;
  const double x0 = (sw - cw) / 2, y0 = (sh - ch) / 2;
  for (int y = 0; y < th; y++) {
    for (int x = 0; x < tw; x++) {
      const int cx = std::min(x, w - 1), cy = std::min(y, h - 1);
      const int sx0 = int(x0 + cw * cx / w), sx1 = std::max(sx0 + 1, int(x0 + cw * (cx + 1) / w));
      const int sy0 = int(y0 + ch * cy / h), sy1 = std::max(sy0 + 1, int(y0 + ch * (cy + 1) / h));
      uint32_t sum[3] = {}, n = 0;
      for (int yy = sy0; yy < sy1 && yy < int(pic.height); yy++) {
        for (int xx = sx0; xx < sx1 && xx < int(pic.width); xx++) {
          const uint8_t* q = &pic.rgba[(size_t(yy) * pic.width + size_t(xx)) * 4];
          sum[0] += q[0], sum[1] += q[1], sum[2] += q[2], n++;
        }
      }
      if (n == 0) n = 1;
      uint8_t* b = data + (size_t(y / 4) * size_t(tw / 4) + size_t(x / 4)) * 64;
      const int i = (y % 4) * 4 + (x % 4);
      b[2 * i] = 255, b[2 * i + 1] = uint8_t(sum[0] / n), b[32 + 2 * i] = uint8_t(sum[1] / n), b[32 + 2 * i + 1] = uint8_t(sum[2] / n);
    }
  }
  GStextureUnlockImage(tex);
  const u32 group = floorGetCurrentGroupID();
  GSresFreeResource(group, id);
  GSresRegisterResource(tex, group, id, UnloadPicture);
  std::fprintf(stderr, "[world map] %s: its picture (%ux%u) shown in the info box as %dx%d\n", sPlaces[k].name.c_str(), pic.width, pic.height, w, h);
  return id;
}
}

extern "C" void PortXD_WorldMapStart(u32 time) {
  soundStopEnv(time);
  if (Places().empty() || !PrepareTable()) return;
  MakeMarkers();
}

static void LogScreenPlaces(int row) {
  static int last = -2;
  if (row == last || std::getenv("XD_WORLDMAP_LOG") == nullptr) return;
  last = row;
  void* camera = GSresGetResource(0, 0);
  if (camera == nullptr) return;
  const f32* m = static_cast<const f32*>(GScameraGetMatrixPtr(camera));
  f32 fov = 0, aspect = 0, nearZ = 0, farZ = 0;
  GScameraGetPerspective(camera, &fov, &aspect, &nearZ, &farZ);
  const f32 k = -240.f / std::tan(0.017453292f * fov / 2.f);
  std::fprintf(stderr, "[world map] cursor on row %d; camera fov %.1f view [%.3f %.3f %.3f %.2f | %.3f %.3f %.3f %.2f | %.3f %.3f %.3f %.2f]\n", row, fov, m[0], m[1],
               m[2], m[3], m[4], m[5], m[6], m[7], m[8], m[9], m[10], m[11]);
  for (s32 i = 0; i < sCount; i++) {
    void* model = GSresGetResourceAllGroup(sTable[i].model);
    PortWmVec p = {0, 0, 0};
    if (model == nullptr) continue;
    GSmodelGetPosition(model, &p);
    const f32 vx = m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3], vy = m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7];
    const f32 vz = m[8] * p.x + m[9] * p.y + m[10] * p.z + m[11];
    std::fprintf(stderr, "[world map]   row %d floor %u at (%.0f %.0f %.0f): screen %.0f %.0f%s\n", int(i), sTable[i].floorID, p.x, p.y, p.z, 320.f + k * vx / vz,
                 240.f - k * vy / vz, (sTable[i].flag == 0 || GSflagGet(s32(sTable[i].flag)) != 0) ? "" : " (closed)");
  }
}

extern "C" s32 PortXD_WorldMapPrint2(s32 layer, s32 x, s32 y, u32 color, u32 msg) {
  if (!sPlaces.empty() && sTable != nullptr && menuScriptGetOpenWorldMapFlag() == 0) {
    const int row = RowUnderCursor();
    LogScreenPlaces(row);
    if (row >= sDiscCount) msg = sTable[row].msgID;
  }
  return GSmsgPrint2(layer, x, y, color, msg);
}

extern "C" void PortXD_WorldMapDrawSprite(s16 x, s16 y, void* ctx, u16 key, u32 flags, s32 layer) {
  if (!sPlaces.empty() && sTable != nullptr && menuScriptGetOpenWorldMapFlag() == 0) {
    const int row = RowUnderCursor();
    if (row >= sDiscCount && row < sCount && sPlaces[size_t(row - sDiscCount)].picture == 2 && key == sTable[row].snap) {
      const size_t k = size_t(row - sDiscCount);
      auto* val = static_cast<SpriteVal*>(menuSpriteBiosGetValPtr(menuSpriteBiosGetPtr(key)));
      const u32 id = val != nullptr ? PictureTexture(k, val->w, val->h) : 0;
      if (id == 0) {
        windowDrawSprite(x, y, ctx, 0x33F, flags, layer);
        return;
      }
      const SpriteVal keep = *val;
      val->u = 0, val->v = 0, val->tex = id;
      windowDrawSprite(x, y, ctx, key, flags, layer);
      *val = keep;
      return;
    }
  }
  windowDrawSprite(x, y, ctx, key, flags, layer);
}

namespace xd::worldmap {

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& out) {
  const auto& places = Places();
  static bool hooked = false;
  const char* pictures = std::getenv("XD_WORLDMAP_PICTURE");
  if (!hooked && (pictures == nullptr || std::strcmp(pictures, "0") != 0)) {
    for (const Place& p : places) {
      if (p.picture == 2 && !hooked) {
        hooked = true;
        sPicTried.assign(places.size(), false);
        sPrevHook = PortInput_SetFrameHook(&PictureFrame);
        std::fprintf(stderr, "[world map] %s: its picture is drawn from its room the first time the hero is there (kept in %s)\n", p.name.c_str(), PicturePath(p).u8string().c_str());
      }
    }
  }
  for (size_t k = 0; k < places.size(); k++) {
    out.emplace_back(NameId(k), places[k].name);
    std::string info = places[k].text.empty() ? places[k].name : places[k].text, game;
    for (char ch : info) game += ch == '\n' ? std::string("{00}") : std::string(1, ch);
    out.emplace_back(InfoId(k), game);
  }
}

std::string PlaceNameOfFloor(uint32_t floor) {
  for (const Place& p : Places()) {
    if (p.floor == floor) return p.name;
  }
  return std::string();
}

}
