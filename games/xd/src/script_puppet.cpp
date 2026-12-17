#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

#include "xd_pokedex.h"
#include "xd_locomotion.h"
#include "xd_pack_motions.h"

struct GSvec {
  float x, y, z;
};
struct _GSmodel;
struct GSthread;
struct GSbound;

extern "C" {
uint32_t PortVI_GetFlipCount(void);
void* Sequence_LoadPokemon(uint16_t id, uint32_t variant, bool rare);
_GSmodel* Sequence_GetGSmodel(void* seq);
void Sequence_SetVisibility(void* seq, bool visible);
void Sequence_DoAnimation(void* seq, int index);
void Sequence_Free(void* seq);
void GSfsysFreeCache(int32_t group);
uintptr_t pokemonGetStatus(void* pokemon, uint16_t id, uint16_t kind, uint16_t index);
GSthread* GSthreadCreate(uint8_t affinity, uint32_t group, uint32_t stackSize, uint8_t usesFPU, uint8_t autoStart, void* entry);
int32_t GSfloorGetCurrentFloorGroupID(void);
void GSmodelSetPosition(_GSmodel* model, GSvec* pos);
void GSmodelSetRotation(_GSmodel* model, GSvec* rot);
void GSmodelSetScale(_GSmodel* model, GSvec* scale);
void GSmodelSetVisibility(_GSmodel* model, uint8_t visible);
void GSmodelSetBoundCheck(_GSmodel* model, uint8_t enable);
uint32_t GSmodelCanAnimate(_GSmodel* model);
void GSmodelSetAnimIndex(_GSmodel* model, uint32_t index);
void GSmodelSetAnimFrame(_GSmodel* model, float frame);
void GSmodelSetAnimRate(_GSmodel* model, float rate);
void GSmodelStartAnimation(_GSmodel* model);
float GSmodelGetAnimFrameCount(_GSmodel* model, uint32_t index);
float GSmodelGetAnimRate(_GSmodel* model);
float GSmodelGetAnimFrame(_GSmodel* model);
GSbound* GSmodelGetBound(_GSmodel* model);
void GSboundGetMinMax(GSbound* b, GSvec* min, GSvec* max, bool scale, bool rot, bool trans, bool ignoreRoot);
void* GSresGetResource(uint32_t group, uint32_t id);
void peopleGetPos(uint32_t group, uint32_t id, GSvec* pos);
uint32_t PortVI_GetFlipCount(void);
bool GScolsys2HitCollision(GSvec* start, GSvec* end, float radius, GSvec* hitOut);
void* Sequence_LoadWaza(void* seq, uint16_t id, uint8_t kind, uint8_t variation);
void* Sequence_GetWaza(void* seq, uint16_t id, uint16_t kind);
void Sequence_SetDefaultFlags(void* seq);
void WazaSequence_Start(void* waza, bool camera);
bool WazaSequence_IsActive(void* waza);
void WazaSequence_Free(void* waza);
uint32_t itemBallDB_GetInWzxDataId(uint16_t ball);
uint32_t itemBallDB_GetOutWzxDataId(uint16_t ball);
bool wazaSequenceSysLastWazaIsImpactPoint(uint8_t flag);
void GSmodelGetPosition(_GSmodel* model, GSvec* pos);
struct GSlight;
struct FloorData;
void GSmodelSetShadowFlags(_GSmodel* model, uint32_t flags);
void GSmodelSetShadowLight(_GSmodel* model, GSlight* light);
void GSmodelSetShadowSurface(_GSmodel* model, int32_t count, void* surfaces);
GSlight* GSlightCreate(void);
void GSlightSetActive(GSlight* light, uint8_t active);
void GSlightSetPosition(GSlight* light, GSvec* position);
void GSlightSetTarget(GSlight* light, GSvec* target);
void GSlightSetType(GSlight* light, int32_t type);
bool GScolsys2WalkGetLayer(GSvec* pos, uint8_t* layer, uint8_t* subLayer);
FloorData* floorDataBiosGetCurrentPtr(void);
uint32_t floorGetCurrentGroupID(void);
void* floorDataBiosGetShadowLightID(FloorData* floor);
void* floorDataBiosGetShadowReciveID(FloorData* floor, uint32_t idx);
int32_t floorDataBiosGetShadowReciveNum(FloorData* floor);
void GSparticleSetGeneratorPosition(void* gen, GSvec* pos);
struct IconPkxEntry { uint32_t a, b; };
extern IconPkxEntry pokemon_pkx_data[];
extern uint32_t pokemon_pkx_data_number;
}

namespace {
void* sSeq = nullptr;
_GSmodel* sModel = nullptr;
int sModelFloor = -1;
void* sModelRoot = nullptr;
GSthread* sLoader = nullptr;
int sSpecies = 0;
int sLoadedModelId = 0;
uint32_t sFileGroup = 0;
float sScale = 1.0f;
float sHoverLift = 0.0f;
bool sHover = false;
bool sUpright = false;
float sYaw = 0.0f;
bool sHaveYaw = false;
float sBank = 0.0f;
float sPush = 0.0f;
bool sLying = false;
float sLyingLift = 0.0f, sLyingMid = 0.0f;
float sRoomK = 1.0f;
int sReact = 0;
int sIdle = 0;
GSvec sReactTo{0, 0, 0};
GSvec sLast{0, 0, 0};
bool sHaveLast = false;
float sHero = 17.0f, sLong = 6.0f;
int sFitHold = 0;
float sWantHist[30];
int sWantAt = -1;
bool sTrailBody = false;
float sMidX = 0.0f, sMidZ = 0.0f, sZLen = 0.0f;
std::vector<GSvec> sHeroTrail;
float sRoomV = 0.0f;
float sHeight = 6.0f;
int sBall = 0;
int sBallT = 0;
GSvec sBallHero{0, 0, 0};
bool sAppearOnLoad = false;
bool sAway = false;
constexpr int kRecallFrames = 14, kSendFrames = 16;
uint16_t sBallItem = 0;
uint16_t sFxId = 0;
void* sFx = nullptr;
GSthread* sFxLoader = nullptr;
int sFxPhase = 0;
int sFxFrames = 0;
int sCry = 0;
bool FxOff() {
  static const bool off = [] { const char* e = std::getenv("XD_FOLLOWER_BALL_FX"); return e != nullptr && e[0] == '0'; }();
  return off;
}
GSvec sFxAt{0, 0, 0}, sFxRot{0, 0, 0};
std::vector<void*> sFxMoved;
int sFxEase = 0;
void FxReset() { sFx = nullptr, sFxId = 0, sFxPhase = 0, sFxFrames = 0, sFxMoved.clear(); }
void FxFree() {
  if (sFx != nullptr && sSeq != nullptr) WazaSequence_Free(sFx);
  FxReset();
}
int32_t FxLoadThread() {
  if (sSeq != nullptr && sFxId != 0) sFx = Sequence_LoadWaza(sSeq, sFxId, 4, 0);
  sFxPhase = sFx != nullptr ? 2 : 0;
  if (sFx == nullptr) std::fprintf(stderr, "[puppet] ball effect 0x%X did not load: the shrink / grow instead\n", sFxId), sFxId = 0;
  sFxLoader = nullptr;
  return 1;
}
bool FxBegin(bool in, bool here) {
  FxFree();
  if (FxOff() || sBallItem == 0 || sSeq == nullptr || sFxLoader != nullptr) return false;
  const uint32_t id = in ? itemBallDB_GetInWzxDataId(sBallItem) : itemBallDB_GetOutWzxDataId(sBallItem);
  if (id == 0 || id > 0xFFFF) return false;
  sFxId = static_cast<uint16_t>(id), sFxPhase = 1;
  if (here) {
    sFxLoader = reinterpret_cast<GSthread*>(1);
    FxLoadThread();
  } else {
    sFxLoader = GSthreadCreate(1, static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), 0x4000, 1, 1, reinterpret_cast<void*>(&FxLoadThread));
    if (sFxLoader == nullptr) { FxReset(); return false; }
  }
  std::fprintf(stderr, "[puppet] ball %u: %s effect 0x%X\n", sBallItem, in ? "back (in)" : "out", sFxId);
  return sFxId != 0;
}
xd::locomotion::Walker sWalker;

constexpr float kHeroMetres = 1.6f;
float SizeRule(float r) {
  if (r < 0.6f) return 0.6f * std::sqrt(r / 0.6f);
  if (r <= 1.5f) return r;
  return 1.5f + (1.0f - std::exp(-(r - 1.5f) / 1.5f));
}
constexpr float kMaxSide = 3.0f;
constexpr float kFloatShare = 0.65f;
constexpr float kFloatMax = 1.2f;
bool OldRule() {
  static const bool old = [] { const char* e = std::getenv("XD_PUPPET_SIZE"); return e != nullptr && std::strcmp(e, "r3") == 0; }();
  return old;
}
float HeroHeight() {
  void* hero = GSresGetResource(0, 0x64);
  if (hero == nullptr) return 17.0f;
  GSvec lo{0, 0, 0}, hi{0, 0, 0};
  GSboundGetMinMax(GSmodelGetBound(static_cast<_GSmodel*>(hero)), &lo, &hi, false, false, false, false);
  const float h = hi.y - lo.y;
  return h > 5.0f && h < 60.0f ? h : 17.0f;
}
float Metres(int species) { return static_cast<float>(static_cast<uint16_t>(pokemonGetStatus(nullptr, static_cast<uint16_t>(species), 0x5e, 0))) / 10.0f; }
bool FlatRule() {
  static const bool on = [] { const char* e = std::getenv("XD_PUPPET_FLAT"); return e == nullptr || e[0] != '0'; }();
  return on;
}
int NationalOf(int species) {
  for (const engine::pokedex::Species& sp : xd::pokedex::All())
    if (static_cast<int>(sp.index) == species) return sp.national;
  return 0;
}
bool TrailSpecies(int species) {
  static const int kTrail[] = {23, 24, 95, 130, 147, 148, 206, 208, 329, 336, 350, 367, 368, 384, 497, 718};
  const int n = NationalOf(species);
  for (int k : kTrail) if (n == k) return true;
  return false;
}
bool LongBody(int species) {
  static const int kLong[] = {23, 24, 95, 147, 148, 206, 208, 329, 336, 350, 367, 368, 384, 497, 718};
  static const int kFlat[] = {
    86,
    118,
    193,
    226,
    278,
    287,
    339,
    347,
    382,
    469,
    564,
    602, 604,
    618,
    746,
  };
  const int n = NationalOf(species);
  if (n == 0) return false;
  for (int k : kLong) if (n == k) return true;
  if (FlatRule()) for (int k : kFlat) if (n == k) return true;
  return false;
}
float ScaleFor(int species, float hero, float h, float len, float wide, bool hover) {
  if (h <= 0.001f) return 1.0f;
  const float m = Metres(species);
  if (OldRule()) {
    float drawn = hero * (m > 0.0f ? std::fmin(0.9f, std::pow(m / kHeroMetres, 0.6f)) : 0.37f);
    if (hover) drawn = std::fmin(0.5f * hero, drawn * 0.55f);
    float sc = drawn / h;
    if (wide * sc > 1.1f * hero) sc = 1.1f * hero / wide;
    return sc;
  }
  const float size = hero * (m > 0.0f ? SizeRule(m / kHeroMetres) : 0.37f);
  float drawn = size;
  if (hover) drawn = std::fmin(kFloatMax * hero, drawn * kFloatShare);
  const bool longBody = LongBody(species) && len > 0.001f;
  float sc = drawn / (longBody && !hover ? len : h);
  if (longBody && hover && FlatRule()) sc = std::fmin(sc, size / len);
  const float side = std::fmax(h, wide);
  if (longBody && FlatRule()) {
    const int n = NationalOf(species);
    if (n == 226 || n == 564) sc *= 1.25f;
  }
  if (side * sc > kMaxSide * hero) sc = kMaxSide * hero / side;
  return sc;
}

int ModelIdOf(int species) { return species > 0 ? static_cast<int>(pokemonGetStatus(nullptr, static_cast<uint16_t>(species), 0x66, 0)) : 0; }

float SitDirection() {
  static const float d = [] { const char* e = std::getenv("XD_FOLLOWER_SIT"); return e == nullptr ? 1.0f : static_cast<float>(std::atof(e)); }();
  return d;
}
bool LyingBody(int species) {
  static const int kLying[] = {143};
  for (const engine::pokedex::Species& sp : xd::pokedex::All()) {
    if (static_cast<int>(sp.index) != species) continue;
    for (int n : kLying) if (sp.national == n) return true;
    return false;
  }
  return false;
}

bool LoadOnce() {
  const int id = sLoadedModelId;
  uint32_t group = 0;
  if (id > 0 && static_cast<uint32_t>(id) < pokemon_pkx_data_number) sFileGroup = group = pokemon_pkx_data[id].a;
  void* seq = Sequence_LoadPokemon(static_cast<uint16_t>(id), 0, false);
  if (seq != nullptr && (sSpecies == 0 || sLoadedModelId != id)) {
    if (_GSmodel* old = Sequence_GetGSmodel(seq); old != nullptr) GSmodelSetVisibility(old, 0);
    Sequence_Free(seq);
    if (group != 0) GSfsysFreeCache(static_cast<int32_t>(group));
    std::fprintf(stderr, "[puppet] model %d was replaced while it loaded: given back unseen\n", id);
    sFileGroup = 0;
    return sSpecies != 0 && sLoadedModelId > 0;
  }
  if (seq != nullptr) {
    _GSmodel* m = Sequence_GetGSmodel(seq);
    if (m != nullptr) {
      Sequence_SetVisibility(seq, true);
      Sequence_DoAnimation(seq, 0);
      if (const char* e = std::getenv("XD_PUPPET_ANIM"); e != nullptr && e[0] != 0 && GSmodelCanAnimate(m) != 0) {
        const unsigned idx = static_cast<unsigned>(std::atoi(e));
        const char* colon = std::strchr(e, ':');
        const float rate = colon != nullptr ? static_cast<float>(std::atof(colon + 1)) : 0.5f;
        GSmodelSetAnimIndex(m, idx);
        GSmodelSetAnimFrame(m, 0.f);
        GSmodelSetAnimRate(m, rate);
        GSmodelStartAnimation(m);
        std::fprintf(stderr, "[puppet] test motion %u (%.1f frames) rate %.2f\n", idx, GSmodelGetAnimFrameCount(m, idx), rate);
      }
      GSmodelSetBoundCheck(m, 0);
      GSvec lo{0, 0, 0}, hi{0, 0, 0};
      GSboundGetMinMax(GSmodelGetBound(m), &lo, &hi, false, false, false, false);
      float h = hi.y - lo.y;
      float zext = hi.z - lo.z;
      sLying = SitDirection() != 0.0f && LyingBody(sSpecies) && zext > 1.4f * h && !xd::motions::Has(m, "walk") && !xd::motions::Has(m, "run");
      if (sLying) {
        sLyingLift = SitDirection() > 0 ? hi.z : -lo.z, sLyingMid = 0.5f * (hi.y + lo.y);
        std::swap(h, zext);
      }
      const float hero = HeroHeight();
      const bool fixed = std::getenv("XD_PUPPET_HEIGHT") != nullptr;
      sHover = !sLying && h > 0.001f && lo.y > 0.15f * h;
      const float wide = std::fmax(hi.x - lo.x, zext);
      sScale = fixed ? static_cast<float>(std::atof(std::getenv("XD_PUPPET_HEIGHT"))) / std::fmax(h, 0.001f) : ScaleFor(sSpecies, hero, h, zext, wide, sHover);
      if (sScale > 8.0f) sScale = 8.0f;
      sHeight = h * sScale;
      sHero = hero, sLong = std::fmax(wide, h) * sScale;
      static const bool trailOn = [] { const char* e = std::getenv("XD_FOLLOWER_TRAIL"); return e == nullptr || e[0] != '0'; }();
      sMidX = 0.5f * (hi.x + lo.x), sMidZ = 0.5f * (hi.z + lo.z), sZLen = hi.z - lo.z;
      sTrailBody = trailOn && !sLying && TrailSpecies(sSpecies), sHeroTrail.clear();
      sUpright = h > 1.15f * zext;
      sHoverLift = sHover ? 0.2f * hero - lo.y * sScale : 0.0f;
      std::fprintf(stderr, "[puppet] species %d: model %d loaded, model height %.2f, long %.2f, hero %.2f, drawn %.2f = %.2f heroes (scale %.3f, %.1f m), lowest %.2f%s%s%s%s (front-back %.2f, side to side %.2f)\n", sSpecies, id, h, wide,
                   hero, sHeight, sHeight / hero, sScale, Metres(sSpecies), lo.y, sHover ? ", floats" : "", sUpright ? ", upright" : "", sLying ? ", sits up (lies on its back)" : "", OldRule() ? " (round-3 rule)" : "",
                   zext, hi.x - lo.x);
      sSeq = seq, sModel = m;
      sModelFloor = xd::locomotion::CurrentFloor(), sModelRoot = xd::locomotion::RootJoint(m);
      int national = 0;
      for (const engine::pokedex::Species& sp : xd::pokedex::All())
        if (static_cast<int>(sp.index) == sSpecies) national = sp.national;
      sWalker.Attach(m, sSpecies, national, sScale, sHeight, sHero, sUpright, sHover, "puppet");
      if (sAppearOnLoad) sAppearOnLoad = false, sBall = 2, sBallT = 0, FxBegin(false, true);
    }
  }
  if (sSeq == nullptr) std::fprintf(stderr, "[puppet] species %d: the model could not be loaded\n", sSpecies);
  return false;
}
int32_t LoadThread() {
  while (LoadOnce()) {}
  sLoader = nullptr;
  return 1;
}
bool ModelGone() {
  if (sModel == nullptr || xd::locomotion::ModelStillThere(sModel, sModelFloor, sModelRoot)) return false;
  std::fprintf(stderr, "[puppet] species %d: its model went with its room (room 0x%X, now 0x%X): let go untouched\n", sSpecies,
               static_cast<unsigned>(sModelFloor), static_cast<unsigned>(xd::locomotion::CurrentFloor()));
  sWalker.Detach();
  sSeq = nullptr, sModel = nullptr, sFileGroup = 0, sHaveLast = false, sHaveYaw = false;
  FxReset();
  return true;
}
struct Cycle { bool on = false; uint32_t start = 0, every = 0; std::vector<int> list; size_t next = 0; };
Cycle& TheCycle() {
  static Cycle c = [] {
    Cycle c;
    const char* e = std::getenv("XD_PUPPET_CYCLE");
    if (e == nullptr || e[0] == 0) return c;
    char* q = nullptr;
    c.start = static_cast<uint32_t>(std::strtoul(e, &q, 10));
    if (q == nullptr || *q != ':') return c;
    c.every = static_cast<uint32_t>(std::strtoul(q + 1, &q, 10));
    if (q == nullptr || *q != ':' || c.every == 0) return c;
    for (q++; *q != 0;) {
      const long v = std::strtol(q, &q, 10);
      for (const engine::pokedex::Species& sp : xd::pokedex::All()) {
        if (v > 0 && sp.formOf == 0 && sp.national == v) { c.list.push_back(static_cast<int>(sp.index)); break; }
      }
      if (*q == ',') q++; else if (*q != 0) break;
    }
    c.on = !c.list.empty();
    return c;
  }();
  return c;
}
bool CycleOn() { return TheCycle().on; }
}

namespace xd::puppet {
void Start(int species);
void Stop();

void Start(int species) {
  if (species <= 0 || species == sSpecies) return;
  sWalker.Detach();
  sSpecies = species;
  sSeq = nullptr, sModel = nullptr;
  sLoadedModelId = ModelIdOf(species);
  if (sLoadedModelId <= 0) {
    std::fprintf(stderr, "[puppet] species %d has no model\n", species);
    sSpecies = 0;
    return;
  }
  if (sLoader == nullptr) sLoader = GSthreadCreate(1, static_cast<uint32_t>(GSfloorGetCurrentFloorGroupID()), 0x4000, 1, 1, reinterpret_cast<void*>(&LoadThread));
  sHaveLast = false;
}

void Stop() {
  ModelGone();
  sWalker.Detach();
  if (sLoader == nullptr) FxFree();
  if (sSeq != nullptr && sLoader == nullptr) {
    _GSmodel* m = sModel;
    if (m != nullptr) GSmodelSetVisibility(m, 0);
    Sequence_Free(sSeq);
    if (sFileGroup != 0) GSfsysFreeCache(static_cast<int32_t>(sFileGroup));
  }
  sRoomK = 1.0f, sRoomV = 0.0f, sWantAt = -1, sFitHold = 0, sSeq = nullptr, sModel = nullptr, sSpecies = 0, sFileGroup = 0, sHaveLast = false;
  if (sBall != 3) sBall = 0;
}

void RoomChanged() {
  const int s = sSpecies;
  sWalker.Detach();
  sRoomK = 1.0f, sRoomV = 0.0f, sWantAt = -1, sFitHold = 0, sSeq = nullptr, sModel = nullptr, sSpecies = 0, sFileGroup = 0, sHaveLast = false, sHaveYaw = false;
  sBall = 0, sAppearOnLoad = false;
  FxReset();
  if (s > 0) Start(s);
}

bool Wanted() { return sSpecies != 0; }
int Species() { return sModel != nullptr ? sSpecies : 0; }
float DrawnHeight() { return sHeight; }

void React(const GSvec& hero) { sReact = 24, sReactTo = hero; }

void Recall() {
  ModelGone();
  if (sModel != nullptr && sBall != 3) sBall = 1, sBallT = 0, FxBegin(true, false);
  else sBall = 3;
  sAppearOnLoad = false;
}
void SetBallItem(int ball) {
  static const int test = [] { const char* e = std::getenv("XD_FOLLOWER_BALL"); return e != nullptr ? std::atoi(e) : 0; }();
  if (test > 0) ball = test;
  sBallItem = static_cast<uint16_t>(ball > 0 && ball < 0x100 ? ball : 0);
}
bool RecallDone() { return sBall == 3 || (sModel == nullptr && sLoader == nullptr); }
void SendOut(bool cry) {
  sHaveLast = false;
  sCry = cry ? 1 : 0;
  ModelGone();
  if (sModel != nullptr) sBall = 2, sBallT = 0, sAppearOnLoad = false, FxBegin(false, false);
  else sBall = 0, sAppearOnLoad = true;
}
bool BallBusy() { return sBall == 1 || sBall == 2 || sAppearOnLoad; }
bool OutSpot(GSvec* at) {
  static const bool hold = [] { const char* e = std::getenv("XD_FOLLOWER_FX_HOLD"); return e == nullptr || e[0] != '0'; }();
  if (!hold || sBall != 2 || sFxPhase != 3 || sModel == nullptr) return false;
  *at = sFxAt;
  return true;
}
bool TakeCry() {
  if (sCry != 2) return false;
  sCry = 0;
  return true;
}

struct FxEntryView {
  void* vtable;
  uint8_t unk04, unk05, unk06, unk07, unk08, unk09;
  uint16_t unk0A;
  int32_t type;
  uint8_t unk10, unk11;
  uint16_t unk12;
  uint8_t* params;
  int32_t state;
  float start, nextTime;
  FxEntryView* next;
  int32_t unk28;
  void* seq;
  union {
    struct { int32_t unk30, unk34, unk38, unk3C, unk40, unk44; int16_t unk48; int8_t unk4A, unk4B; _GSmodel* model; } m;
    struct { int32_t unk30, unk34; void* bank; void* generator; int32_t unk40; } p;
  };
};
struct FxWazaView {
  float time, duration;
  uint32_t flags;
  uint16_t wazaID;
  uint8_t kind, error;
  uint16_t resID;
  uint8_t numEntries, section, active, started, partKind, finished;
  float distortion;
  uint32_t camera;
  FxEntryView* entries;
};
void FxLog(const GSvec& drawnBefore, const GSvec& person) {
  static const bool on = std::getenv("XD_FOLLOWER_FX_LOG") != nullptr;
  if (!on || sFx == nullptr) return;
  auto* w = static_cast<FxWazaView*>(sFx);
  GSvec h{0, 0, 0};
  peopleGetPos(0, 0x64, &h);
  std::fprintf(stderr, "[fxlog] flip %u fx 0x%X t %.2f/%.2f model at %.2f %.2f %.2f (person %.2f %.2f %.2f, hero %.2f %.2f %.2f)\n", PortVI_GetFlipCount(), sFxId,
               w->time, w->duration, drawnBefore.x, drawnBefore.y, drawnBefore.z, person.x, person.y, person.z, h.x, h.y, h.z);
  static uint16_t listed = 0;
  int i = 0;
  for (FxEntryView* e = w->entries; e != nullptr && i < 64; e = e->next, i++) {
    char extra[160] = "";
    if (e->type == 2 && e->m.model != nullptr) {
      GSvec mp{0, 0, 0};
      GSmodelGetPosition(e->m.model, &mp);
      std::snprintf(extra, sizeof extra, " model joint %d u48 0x%X u4A %d u4B %d at %.2f %.2f %.2f", e->m.unk44, static_cast<uint16_t>(e->m.unk48), e->m.unk4A, e->m.unk4B, mp.x, mp.y, mp.z);
    } else if (e->type == 3) {
      std::snprintf(extra, sizeof extra, " particle gen %s u34 0x%X attached %d", e->p.generator != nullptr ? "yes" : "no", static_cast<uint32_t>(e->p.unk34), e->p.unk40);
    }
    if (listed != sFxId || e->state == 1)
      std::fprintf(stderr, "[fxlog]   entry %d id %u type %d state %d start %.2f u05 %u u0A 0x%X u10 %u u11 %u u12 %u%s\n", i, e->unk04, e->type, e->state, e->start, e->unk05,
                   e->unk0A, e->unk10, e->unk11, e->unk12, extra);
  }
  listed = sFxId;
}

GSlight* sShadowLight = nullptr;
uint32_t sShadowSaid = 0xFFFFFFFFu;
void ShadowFrame(const GSvec& at) {
  static const bool off = [] { const char* e = std::getenv("XD_PUPPET_SHADOW"); return e != nullptr && e[0] == '0'; }();
  if (off || sModel == nullptr) return;
  FloorData* floor = floorDataBiosGetCurrentPtr();
  if (floor == nullptr) return;
  const uint32_t group = floorGetCurrentGroupID();
  const bool say = group != sShadowSaid;
  sShadowSaid = group;
  GSlight* light = nullptr;
  if (void* lightId = floorDataBiosGetShadowLightID(floor); lightId != nullptr)
    light = static_cast<GSlight*>(GSresGetResource(group, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(lightId))));
  if (light == nullptr) {
    if (sShadowLight == nullptr) {
      sShadowLight = GSlightCreate();
      GSlightSetType(sShadowLight, 2);
      GSlightSetActive(sShadowLight, 0);
    }
    GSvec t{at.x, 0.0f, at.z};
    GSlightSetTarget(sShadowLight, &t);
    t.y = 2500.0f;
    GSlightSetPosition(sShadowLight, &t);
    light = sShadowLight;
  }
  GSvec pos = at;
  uint8_t layer = 0, subLayer = 0;
  if (!GScolsys2WalkGetLayer(&pos, &layer, &subLayer)) layer = 0, subLayer = 0;
  const int32_t num = floorDataBiosGetShadowReciveNum(floor);
  if (layer >= num || subLayer >= num) {
    if (say) std::fprintf(stderr, "[puppet] shadow: none, floor 0x%X has %d receiver(s), the Pokemon stands on layer %u/%u\n", group, num, layer, subLayer);
    return;
  }
  void* surfaces[9];
  int32_t count = 1;
  surfaces[0] = GSresGetResource(group, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(floorDataBiosGetShadowReciveID(floor, layer))));
  if (layer != subLayer) {
    count = 2;
    surfaces[1] = GSresGetResource(group, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(floorDataBiosGetShadowReciveID(floor, subLayer))));
  }
  GSmodelSetShadowFlags(sModel, 1);
  GSmodelSetShadowLight(sModel, light);
  GSmodelSetShadowSurface(sModel, count, surfaces);
  if (say) std::fprintf(stderr, "[puppet] shadow: light %s, %d receiver(s), layer %u/%u, floor 0x%X\n", light == sShadowLight ? "own" : "floor's", count, layer, subLayer, group);
}

void Frame(const GSvec& pos, const GSvec& rot, bool shown) {
  if (Cycle& c = TheCycle(); c.on && c.next < c.list.size() && sLoader == nullptr && PortVI_GetFlipCount() >= c.start + static_cast<uint32_t>(c.next) * c.every) {
    std::fprintf(stderr, "[puppet] size sheet: species %d (national %d) at flip %u\n", c.list[c.next], NationalOf(c.list[c.next]), PortVI_GetFlipCount());
    Stop();
    Start(c.list[c.next++]);
    return;
  }
  if (sModel == nullptr || ModelGone()) return;
  if (sFxPhase == 3) {
    GSvec before{0, 0, 0};
    GSmodelGetPosition(sModel, &before);
    FxLog(before, pos);
  }
  float d = 0.0f;
  if (sHaveLast) {
    const float dx = pos.x - sLast.x, dz = pos.z - sLast.z;
    d = std::sqrt(dx * dx + dz * dz);
  }
  const bool moving = d > 0.05f;
  const bool first = !sHaveLast;
  sLast = pos, sHaveLast = true;
  GSvec p = pos;
  GSvec r = rot;
  float want = rot.y;
  if (sReact > 0) want = std::atan2(sReactTo.x - pos.x, sReactTo.z - pos.z);
  static const bool life = [] { const char* e = std::getenv("XD_FOLLOWER_LIFE"); return e == nullptr || e[0] != '0'; }();
  sIdle = moving ? 0 : sIdle + 1;
  if (life && sReact <= 0 && sIdle > 30 && sBall == 0) {
    GSvec h{0, 0, 0};
    peopleGetPos(0, 0x64, &h);
    if ((h.x - pos.x) * (h.x - pos.x) + (h.z - pos.z) * (h.z - pos.z) > 1.0f) want = std::atan2(h.x - pos.x, h.z - pos.z);
    const int t = (sIdle - 360) % 1200;
    if (sIdle >= 360 && t < 120) want += 0.7f * std::sin(6.2831853f * static_cast<float>(t) / 120.0f);
  }
  float turn = 0.0f;
  if (first || !sHaveYaw) sYaw = want, sHaveYaw = true;
  else {
    float diff = std::remainder(want - sYaw, 6.2831853f);
    turn = diff * 0.33f;
    sYaw += turn;
    sYaw = std::remainder(sYaw, 6.2831853f);
  }
  r.y = sYaw;
  sBank += (OldRule() ? -sBank : (std::fmax(-0.14f, std::fmin(0.14f, -turn * 1.2f)) * sWalker.Move() - sBank) * 0.15f);
  r.z += sBank;
  GSvec s{sScale, sScale, sScale};
  sWalker.Step(d, reinterpret_cast<xd::locomotion::Vec3&>(p), reinterpret_cast<xd::locomotion::Vec3&>(r), reinterpret_cast<xd::locomotion::Vec3&>(s), OldRule());
  if (sLying) {
    r.x += SitDirection() * 1.5707963f;
    p.y += sLyingLift * sScale * sRoomK;
    p.x -= std::sin(r.y) * sLyingMid * sScale * sRoomK, p.z -= std::cos(r.y) * sLyingMid * sScale * sRoomK;
  }
  if (sReact > 0) {
    const int t = 24 - sReact;
    if (t >= 0 && t < 14) p.y += 0.12f * std::fmin(sHeight, sHero) * std::sin(3.14159265f * static_cast<float>(t) / 14.0f);
    sReact--;
  }
  if (!OldRule() && !CycleOn()) {
    static const bool roomOff = [] { const char* e = std::getenv("XD_FOLLOWER_ROOM"); return e != nullptr && e[0] == '0'; }();
    GSvec h{0, 0, 0};
    peopleGetPos(0, 0x64, &h);
    const float dx = p.x - h.x, dz = p.z - h.z;
    const float dist = std::sqrt(dx * dx + dz * dz);
    if (roomOff) {
      const float need = 0.5f * sLong + 0.35f * sHero;
      sPush += (std::fmax(0.0f, need - dist) - sPush) * 0.2f;
      if (dist > 0.01f && sPush > 0.01f) p.x += dx / dist * sPush, p.z += dz / dist * sPush;
    } else if (dist > 0.01f) {
      const float ux = dx / dist, uz = dz / dist;
      const float extra = 0.6f * std::fmax(0.0f, sHeight - 0.5f * sHero);
      const float fullNeed = 0.5f * sLong + 0.35f * sHero + extra;
      const float reach = std::fmax(0.0f, fullNeed - dist) + 0.5f * sLong;
      const float radius = 0.2f * sHero;
      GSvec from{p.x, p.y + 0.6f * sHero, p.z};
      GSvec to{p.x + ux * (reach + radius), from.y, p.z + uz * (reach + radius)};
      GSvec hit{0, 0, 0};
      float free = reach;
      bool wall = false;
      if (reach > 0.5f && GScolsys2HitCollision(&from, &to, radius, &hit)) {
        free = std::fmax(0.0f, std::sqrt((hit.x - p.x) * (hit.x - p.x) + (hit.z - p.z) * (hit.z - p.z)) - radius);
        wall = true;
      }
      const float avail = dist + free - 0.35f * sHero;
      const float kWant = wall ? std::fmax(0.45f, std::fmin(1.0f, avail / std::fmax(sLong + extra, 0.001f))) : 1.0f;
      const float kFit = wall ? std::fmax(0.45f, std::fmin(1.0f, avail / std::fmax(sLong, 0.001f))) : 1.0f;
      static const char* fitEnv = std::getenv("XD_FOLLOWER_FIT");
      static const bool fitR10 = fitEnv != nullptr && std::strcmp(fitEnv, "r10") == 0;
      static const bool fitR11 = fitEnv != nullptr && std::strcmp(fitEnv, "r11") == 0;
      constexpr int kPersist = 30;
      static_assert(sizeof(sWantHist) / sizeof(sWantHist[0]) == kPersist, "sWantHist");
      if (sWantAt < 0) {
        for (float& w : sWantHist) w = 1.0f;
        sWantAt = 0;
      }
      sWantHist[sWantAt] = kFit, sWantAt = (sWantAt + 1) % kPersist;
      float kStay = kFit;
      for (const float w : sWantHist) kStay = std::fmax(kStay, w);
      if (kStay > (moving ? 0.95f : 0.85f)) kStay = 1.0f;
      auto ease = [](float cur, float target, float* vel, float smoothSecs) {
        constexpr float dt = 1.0f / 30.0f;
        const float omega = 2.0f / smoothSecs, x = omega * dt;
        const float k = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
        const float change = cur - target, temp = (*vel + omega * change) * dt;
        *vel = (*vel - omega * temp) * k;
        const float out = target + (change + temp) * k;
        if ((target > cur) == (out > target) || std::fabs(out - target) < 0.002f) return *vel = 0.0f, target;
        return out;
      };
      if (fitR10) sRoomK += (kWant - sRoomK) * (kWant < sRoomK ? 0.15f : 0.05f);
      else if (fitR11) {
        if (kWant < sRoomK - 0.001f) sRoomK += (kWant - sRoomK) * 0.15f, sFitHold = 90;
        else if (kWant > sRoomK + 0.001f) {
          if (sFitHold > 0) sFitHold--;
          else if (moving) sRoomK = std::fmin(kWant, sRoomK + 0.01f);
        }
      } else if (kStay < sRoomK - 0.001f) {
        if (sRoomV > 0.0f) sRoomV = 0.0f;
        sRoomK = ease(sRoomK, kStay, &sRoomV, 0.12f), sFitHold = 45;
      } else if (kFit > sRoomK + 0.001f) {
        if (sRoomV < 0.0f) sRoomV = 0.0f;
        if (sFitHold > 0) sFitHold--, sRoomV = 0.0f;
        else if (moving) sRoomK = ease(sRoomK, kFit, &sRoomV, 0.3f);
        else sRoomV *= 0.7f, sRoomK = std::fmin(kFit, sRoomK + sRoomV / 30.0f);
      } else if (kStay >= sRoomK - 0.001f && sRoomV < 0.0f) sRoomV = 0.0f;
      static const bool wantLog = std::getenv("XD_FOLLOWER_ROOM_PROBE") != nullptr;
      if (wantLog)
        std::fprintf(stderr, "[puppet] fit frame %u fit-want %.2f stay %.2f fit %.3f moving %d free %.1f%s\n", static_cast<unsigned>(PortVI_GetFlipCount()), kFit,
                     kStay, sRoomK, moving ? 1 : 0, free, wall ? " wall" : "");
      const float need = 0.5f * sLong * sRoomK + 0.35f * sHero + extra * sRoomK;
      const float pushMax = wall ? std::fmax(0.0f, free - 0.5f * sLong * sRoomK) : 1e9f;
      sPush += (std::fmin(std::fmax(0.0f, need - dist), pushMax) - sPush) * 0.2f;
      if (sPush > 0.01f) p.x += ux * sPush, p.z += uz * sPush;
      static const bool log = std::getenv("XD_FOLLOWER_ROOM_LOG") != nullptr;
      static int logN = 0;
      if (log && ++logN % 20 == 0)
        std::fprintf(stderr, "[puppet] room: dist %.1f free %.1f%s -> fit %.2f (want %.2f), push %.1f\n", dist, free, wall ? " (wall)" : "", sRoomK, kWant, sPush);
    }
    s.x *= sRoomK, s.y *= sRoomK, s.z *= sRoomK;
  }
  if (sTrailBody && !CycleOn() && sBall == 0) {
    GSvec h{0, 0, 0};
    peopleGetPos(0, 0x64, &h);
    if (!sHeroTrail.empty()) {
      const GSvec& last = sHeroTrail.back();
      const float jx = h.x - last.x, jz = h.z - last.z;
      if (first || jx * jx + jz * jz > 80.0f * 80.0f) sHeroTrail.clear();
    }
    if (sHeroTrail.empty()) {
      float ux = pos.x - h.x, uz = pos.z - h.z;
      const float ul = std::sqrt(ux * ux + uz * uz);
      if (ul > 1.0f) ux /= ul, uz /= ul;
      else ux = -std::sin(rot.y), uz = -std::cos(rot.y);
      for (int k = 200; k >= 1; k--) sHeroTrail.push_back({h.x + ux * static_cast<float>(k), h.y, h.z + uz * static_cast<float>(k)});
      sHeroTrail.push_back(h);
    } else {
      const GSvec& last = sHeroTrail.back();
      if ((h.x - last.x) * (h.x - last.x) + (h.z - last.z) * (h.z - last.z) >= 1.5f * 1.5f) {
        sHeroTrail.push_back(h);
        if (sHeroTrail.size() > 400) sHeroTrail.erase(sHeroTrail.begin(), sHeroTrail.begin() + 100);
      }
    }
    auto back = [&](float dist) {
      GSvec prev = h;
      float left = dist;
      float dx = 0.0f, dz = 0.0f;
      for (size_t i = sHeroTrail.size(); i-- > 0;) {
        const GSvec& q = sHeroTrail[i];
        dx = q.x - prev.x, dz = q.z - prev.z;
        const float seg = std::sqrt(dx * dx + dz * dz);
        if (seg >= left && seg > 1e-4f) {
          const float t = left / seg;
          return GSvec{prev.x + dx * t, prev.y + (q.y - prev.y) * t, prev.z + dz * t};
        }
        left -= seg, prev = q;
      }
      const float dl = std::sqrt(dx * dx + dz * dz);
      if (dl > 1e-4f) prev.x += dx / dl * left, prev.z += dz / dl * left;
      return prev;
    };
    const float extra = 0.6f * std::fmax(0.0f, sHeight - 0.5f * sHero);
    const float bodyScale = sScale * sRoomK;
    const float boxLen = sZLen > 0.001f ? sZLen * bodyScale : sLong * sRoomK;
    const float gap = (0.6f + 0.6f * std::fmin(1.0f, boxLen / sHero)) * sHero + extra * sRoomK, halfLen = 0.5f * boxLen;
    const GSvec front = back(gap), mid = back(gap + halfLen);
    p.y += mid.y - pos.y;
    const float chord = std::hypot(front.x - mid.x, front.z - mid.z);
    if (sReact <= 0 && chord > 0.6f * halfLen) {
      const float yaw = std::atan2(front.x - mid.x, front.z - mid.z);
      sYaw += std::remainder(yaw - sYaw, 6.2831853f) * 0.5f;
      sYaw = std::remainder(sYaw, 6.2831853f);
      r.y = sYaw;
    }
    const float mx = sMidX * bodyScale, mz = sMidZ * bodyScale, cy = std::cos(r.y), sy = std::sin(r.y);
    p.x = mid.x - (mx * cy + mz * sy), p.z = mid.z - (-mx * sy + mz * cy);
    static const bool tlog = std::getenv("XD_FOLLOWER_TRAIL_LOG") != nullptr;
    static int tn = 0;
    if (tlog && ++tn % 10 == 0)
      std::fprintf(stderr, "[puppet] trail: hero %.1f %.1f, body middle %.1f %.1f (%.1f from him), front end %.1f %.1f (%.1f from him), long %.1f, yaw %.0f\n", h.x, h.z, mid.x, mid.z,
                   std::hypot(mid.x - h.x, mid.z - h.z), front.x, front.z, std::hypot(front.x - h.x, front.z - h.z), sLong * sRoomK, r.y * 57.29578f);
  }
  if (CycleOn()) {
    GSvec h{0, 0, 0};
    peopleGetPos(0, 0x64, &h);
    p.x = h.x + 0.35f * sHero + 0.5f * sLong, p.z = h.z, p.y = h.y + (p.y - pos.y);
    r.y = 1.5707963f, r.x = 0.0f, r.z = 0.0f;
  }
  if (sHover) p.y += sHoverLift;
  if ((sBall == 1 || sBall == 2) && sFxId != 0) {
    sFxFrames++;
    if (sFxPhase == 2) {
      GSmodelSetPosition(sModel, &p);
      GSmodelSetRotation(sModel, &r);
      GSmodelSetScale(sModel, &s);
      sFxAt = p, sFxRot = r;
      Sequence_SetDefaultFlags(sSeq);
      WazaSequence_Start(sFx, false);
      sFxPhase = 3, sFxFrames = 0;
      std::fprintf(stderr, "[puppet] ball effect 0x%X started (flip %u)\n", sFxId, PortVI_GetFlipCount());
    } else if (sFxPhase == 3 && sBall == 2 && sCry == 1 && (wazaSequenceSysLastWazaIsImpactPoint(0) || !WazaSequence_IsActive(sFx))) {
      sCry = 2;
      std::fprintf(stderr, "[puppet] ball effect 0x%X impact point after %d frames: the cry\n", sFxId, sFxFrames);
    }
    if (sFxPhase == 3 && (!WazaSequence_IsActive(sFx) || sFxFrames > 300)) {
      std::fprintf(stderr, "[puppet] ball effect 0x%X ended after %d frames\n", sFxId, sFxFrames);
      FxFree();
      if (sBall == 2) sFxEase = 10;
      sBall = sBall == 1 ? 3 : 0, sBallT = 0;
    } else if (sFxPhase == 1 && sFxFrames > 120) {
      std::fprintf(stderr, "[puppet] ball effect 0x%X still loading after 2 s: the shrink / grow instead\n", sFxId);
      sFxId = 0;
    }
  }
  if ((sBall == 1 || sBall == 2) && sFxId == 0) {
    if (sBall == 2 && sCry == 1) sCry = 2;
    const int len = sBall == 1 ? kRecallFrames : kSendFrames;
    const float t = std::fmin(1.0f, static_cast<float>(++sBallT) / static_cast<float>(len));
    const auto smooth = [](float x) { return x * x * (3.0f - 2.0f * x); };
    float k = 1.0f;
    if (sBall == 1) {
      GSvec h{0, 0, 0};
      peopleGetPos(0, 0x64, &h);
      const float e = smooth(t);
      k = 1.0f - e;
      p.x += (h.x - p.x) * 0.45f * e, p.z += (h.z - p.z) * 0.45f * e, p.y += 0.4f * sHero * e;
      r.y += 6.2831853f * e * e;
    } else {
      k = t < 0.7f ? 1.12f * smooth(t / 0.7f) : 1.12f - 0.12f * smooth((t - 0.7f) / 0.3f);
      p.y += 0.15f * std::fmin(sHeight, sHero) * std::sin(3.14159265f * t);
    }
    k = std::fmax(k, 0.001f);
    s.x *= k, s.y *= k, s.z *= k;
    if (t >= 1.0f) sBall = sBall == 1 ? 3 : 0, sBallT = 0;
  }
  static const bool hold = [] { const char* e = std::getenv("XD_FOLLOWER_FX_HOLD"); return e == nullptr || e[0] != '0'; }();
  bool fxOwns = hold && sFxPhase == 3;
  if (fxOwns && sFx != nullptr) {
    bool held = false, turnHeld = false;
    for (auto* e = static_cast<FxWazaView*>(sFx)->entries; e != nullptr; e = e->next)
      if (e->type == 2 && e->m.unk4A != 0 && e->m.unk4B != 0) {
        held = true;
        if (e->unk11 != 1 && e->unk11 != 3 && e->unk11 != 6) turnHeld = true;
      }
    if (held && !turnHeld) GSmodelSetRotation(sModel, &sFxRot);
    if (!held) {
      GSmodelSetPosition(sModel, &sFxAt);
      GSmodelSetRotation(sModel, &sFxRot);
      GSmodelSetScale(sModel, &s);
    }
  }
  if (!fxOwns && sFxEase > 0) {
    const float k = static_cast<float>(sFxEase--) / 11.0f;
    p.x += (sFxAt.x - p.x) * k, p.y += (sFxAt.y - p.y) * k, p.z += (sFxAt.z - p.z) * k;
  }
  if (!fxOwns) {
    GSmodelSetPosition(sModel, &p);
    GSmodelSetRotation(sModel, &r);
    GSmodelSetScale(sModel, &s);
    sFxAt = p, sFxRot = r;
  } else if (sFx != nullptr) {
    for (auto* e = static_cast<FxWazaView*>(sFx)->entries; e != nullptr; e = e->next) {
      if (e->type != 3 || (e->unk0A & 4) == 0 || e->p.generator == nullptr) continue;
      if (std::find(sFxMoved.begin(), sFxMoved.end(), e->p.generator) != sFxMoved.end()) continue;
      sFxMoved.push_back(e->p.generator);
      GSparticleSetGeneratorPosition(e->p.generator, &sFxAt);
      static const bool log = std::getenv("XD_FOLLOWER_FX_LOG") != nullptr;
      if (log) std::fprintf(stderr, "[fxlog] flip %u: entry id %u (a field-middle piece) moved to the follower %.2f %.2f %.2f\n", PortVI_GetFlipCount(), e->unk04, sFxAt.x, sFxAt.y, sFxAt.z);
    }
  }
  const bool waitingToComeOut = sBall == 2 && sFxId != 0 && sFxPhase != 3;
  GSmodelSetVisibility(sModel, shown && sBall != 3 && !waitingToComeOut ? 1 : 0);
  ShadowFrame(p);
}

}
