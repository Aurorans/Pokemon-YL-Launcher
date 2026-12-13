#include "i18n.h"
#include <script_host.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

struct GSvec {
  float x, y, z;
};

extern "C" {
void PortInput_SetPadSwapFn(int (*fn)(void));
int PortInput_Pad2Stick(void);
int PortInput_Pad2Present(void);
extern int32_t (*PortXD_HeroMemberPad)(int32_t member);
extern int32_t (*PortXD_PlayerTwoMember)(void);
extern int32_t (*PortXD_FieldCameraTarget)(GSvec* out);
extern float (*PortXD_FieldCameraPullBack)(float distance);
extern int32_t PortXD_TriggeredBy;
float PortXD_HeroMoveRunMember(int32_t member);
int32_t heroGetFollower(void);
void peopleGetPos(uint32_t group, uint32_t id, GSvec* out);
void peopleSetPos(uint32_t group, uint32_t id, GSvec* pos);
int32_t GSfloorGetCurrent(void);
extern int32_t pokecoloFrameCounter;
struct _GScamera;
_GScamera* GScameraGetActiveCamera(void);
float (*GScameraGetMatrixPtr(_GScamera* camera))[4];
float (*GScameraGetProjMatrixPtr(_GScamera* camera))[4];
uint8_t cameraGetType(void);
int32_t floorFieldCameraDataExist(void);
uint8_t floorFieldCameraGetEnabled(void);
uint8_t fightIsFight(void);
}

extern "C" int32_t (*PortXD_FightSidePartnerPkx)(uint32_t side, uint32_t fightKind);
extern "C" int (*PortXD_PeopleAlwaysBlend)(uint32_t infoID, const void* peopleWork);
#define XD_PARTNER_HOOK (&PortXD_FightSidePartnerPkx)
#define XD_BLEND_HOOK (&PortXD_PeopleAlwaysBlend)
extern "C" void* peopleGet(uint32_t group, uint32_t id);

extern "C" {
uintptr_t (*PortXD_ThrowActorSequenceAbsent)(void* trainer, void* fo, uint32_t kind) = nullptr;
void* BattleGridGetPartnerAbsent(void) { return nullptr; }
}
#if defined(_MSC_VER)
extern "C" uintptr_t (*PortXD_ThrowActorSequence)(void* trainer, void* fo, uint32_t kind);
extern "C" void* battleGridGetPartner(void);
#pragma comment(linker, "/alternatename:PortXD_ThrowActorSequence=PortXD_ThrowActorSequenceAbsent")
#pragma comment(linker, "/alternatename:battleGridGetPartner=BattleGridGetPartnerAbsent")
#define XD_THROW_HOOK (&PortXD_ThrowActorSequence)
#define XD_GRID_PARTNER() battleGridGetPartner()
#else
#define XD_THROW_HOOK (&PortXD_ThrowActorSequenceAbsent)
#define XD_GRID_PARTNER() BattleGridGetPartnerAbsent()
#endif
extern "C" int PortXD_CoopOwnerPad(void* fop);
extern "C" void* fightFloor_GetAttackPokemonPtr(void* floor);

namespace xd::follower {
int SetSlot(const std::string& mod, int slot, int row, std::string& why, int species);
int SetPlayer2(const std::string& mod, int slot, int row, std::string& why, int species);
void KeepBeside();
void ClearPlayer2(const std::string& mod);
bool ParseModel(const engine::script::Value& v, int& row, int& species);
void PuppetFrame();
void DescribeSlot(int slot, char* out, size_t size);
void ClearSlot(const std::string& mod);
void ApplyPending();
void Reapply();
void PutLookBackAtRoomReady();
void RoomReady();
}
namespace xd::puppet {
void RoomChanged();
}

namespace {
using engine::script::Value;
using engine::i18n::Tr;

constexpr uint32_t kPeople[4] = {0x64, 0x65, 0x68, 0x69};
int sMember = 0;
float sTether = 45.0f;
float sPullBackMax = 0.10f;
float sPullBackFrom = 25.0f;
constexpr float kAimMax = 10.0f;
bool sInTick = false;
GSvec sA{0, 0, 0}, sB{0, 0, 0};
bool sHaveAB = false;
int32_t sABFrame = 0;
constexpr float kJump = 6.0f;
constexpr float kHead = 18.0f;
constexpr float kEdgeX = 0.85f, kEdgeY = 0.82f;
std::string sMod;
int sSettle = 0;
bool sWantTick = false;
constexpr int kSettleFrames = 3;
int sHeldRun = 0;
std::vector<GSvec> sP1Trail;
int sStuckRun = 0;
bool sP2Walked = false;
constexpr int kStuckFrames = 20;
constexpr int kStickWalk = 40;

void CheckP1Step();
bool Pad2Here();
int32_t P2Member() {
  if (sMember == 0) return -1;
  CheckP1Step();
  if (!Pad2Here()) return -1;
  return sMember;
}

bool Shown() { return sMember != 0 && heroGetFollower() == sMember; }

int32_t sTickPass = -1;

bool CameraFollows() {
  if (fightIsFight() != 0 || cameraGetType() != 0) return false;
  if (floorFieldCameraDataExist() == 0 || floorFieldCameraGetEnabled() == 0) return false;
  return pokecoloFrameCounter - sTickPass <= 2;
}

GSvec Aim(const GSvec& a, const GSvec& b, bool follows) {
  if (!follows) return a;
  const GSvec d{0.5f * (b.x - a.x), 0.5f * (b.y - a.y), 0.5f * (b.z - a.z)};
  const float len = std::sqrt(d.x * d.x + d.z * d.z);
  const float k = len > kAimMax ? kAimMax / len : 1.0f;
  return GSvec{a.x + k * d.x, a.y + k * d.y, a.z + k * d.z};
}
bool sCamFollows = false;

bool Pos(int member, GSvec* p) {
  if (GSfloorGetCurrent() <= 0) return false;
  peopleGetPos(0, kPeople[member], p);
  return true;
}

void PlaceBeside() {
  GSvec a;
  if (!Pos(0, &a)) return;
  a.x += 10.0f;
  peopleSetPos(0, kPeople[sMember], &a);
}

float DistXZ(const GSvec& a, const GSvec& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z)); }

bool OnScreen(_GScamera* cam, const GSvec& p, float& sx, float& sy) {
  float (*v)[4] = GScameraGetMatrixPtr(cam);
  float (*pr)[4] = GScameraGetProjMatrixPtr(cam);
  if (v == nullptr || pr == nullptr) return false;
  const float e[4] = {v[0][0] * p.x + v[0][1] * p.y + v[0][2] * p.z + v[0][3], v[1][0] * p.x + v[1][1] * p.y + v[1][2] * p.z + v[1][3],
                      v[2][0] * p.x + v[2][1] * p.y + v[2][2] * p.z + v[2][3], 1.0f};
  float c[4];
  for (int i = 0; i < 4; i++) c[i] = pr[i][0] * e[0] + pr[i][1] * e[1] + pr[i][2] * e[2] + pr[i][3] * e[3];
  if (c[3] <= 0.001f) return false;
  sx = c[0] / c[3], sy = c[1] / c[3];
  return true;
}

GSvec sFramed{0, 0, 0};
GSvec sAimOff{0, 0, 0};
float sExtra = 0.0f;

float Overflow(const GSvec& a, const GSvec& b) {
  float over = std::max(0.0f, DistXZ(a, b) - sTether);
  _GScamera* cam = GScameraGetActiveCamera();
  if (cam == nullptr) return over;
  const GSvec mid = Aim(a, b, sCamFollows);
  for (const float h : {0.0f, kHead}) {
    float mx = 0, my = 0, fx = 0, fy = 0;
    if (!OnScreen(cam, GSvec{mid.x, mid.y + h, mid.z}, mx, my) || !OnScreen(cam, GSvec{sFramed.x, sFramed.y + h, sFramed.z}, fx, fy)) continue;
    for (const GSvec* q : {&a, &b}) {
      float x = 0, y = 0;
      if (!OnScreen(cam, GSvec{q->x, q->y + h, q->z}, x, y)) { over += 100.0f; continue; }
      x += fx - mx, y += fy - my;
      over += 100.0f * (std::max(0.0f, std::fabs(x) - kEdgeX) + std::max(0.0f, std::fabs(y) - kEdgeY));
    }
  }
  return over;
}

constexpr float kScreenUnits = 60.0f;
float sLastStep[2] = {0.0f, 0.0f};
constexpr float kEase = 8.0f;
float Room(const GSvec& a, const GSvec& b) {
  float room = sTether - DistXZ(a, b);
  _GScamera* cam = GScameraGetActiveCamera();
  if (cam == nullptr) return room;
  const GSvec mid = Aim(a, b, sCamFollows);
  for (const float h : {0.0f, kHead}) {
    float mx = 0, my = 0, fx = 0, fy = 0;
    if (!OnScreen(cam, GSvec{mid.x, mid.y + h, mid.z}, mx, my) || !OnScreen(cam, GSvec{sFramed.x, sFramed.y + h, sFramed.z}, fx, fy)) continue;
    for (const GSvec* q : {&a, &b}) {
      float x = 0, y = 0;
      if (!OnScreen(cam, GSvec{q->x, q->y + h, q->z}, x, y)) { room = std::min(room, -100.0f); continue; }
      x += fx - mx, y += fy - my;
      room = std::min(room, kScreenUnits * std::min(kEdgeX - std::fabs(x), kEdgeY - std::fabs(y)));
    }
  }
  return room;
}

GSvec Lerp(const GSvec& p, const GSvec& q, float t) { return GSvec{p.x + t * (q.x - p.x), p.y + t * (q.y - p.y), p.z + t * (q.z - p.z)}; }

GSvec Hold(const GSvec& prev, const GSvec& now, const GSvec& other, float lastLen, bool* held) {
  *held = false;
  const float len = DistXZ(prev, now);
  if (len < 1e-4f) return now;
  const float r0 = Room(prev, other), r1 = Room(now, other);
  if (r1 >= r0 || r1 >= kEase) return now;
  const float base = std::min(r0, kEase);
  const float target = base - std::max(0.0f, base) * std::min(1.0f, len / kEase);
  auto longest = [&](const GSvec& to) {
    if (Room(to, other) >= target) return 1.0f;
    float lo = 0.0f, hi = 1.0f;
    for (int i = 0; i < 10; i++) {
      const float mid = 0.5f * (lo + hi);
      (Room(Lerp(prev, to, mid), other) >= target ? lo : hi) = mid;
    }
    return lo;
  };
  GSvec best = prev;
  float bestLen = 0.0f;
  const float tFull = longest(now);
  if (tFull > 0.0f) best = Lerp(prev, now, tFull), bestLen = tFull * len;
  float dx = prev.x - other.x, dz = prev.z - other.z;
  const float sep = std::sqrt(dx * dx + dz * dz);
  if (sep > 0.001f) {
    dx /= sep, dz /= sep;
    const float out = (now.x - prev.x) * dx + (now.z - prev.z) * dz;
    const GSvec side{now.x - out * dx, now.y, now.z - out * dz};
    const float sideLen = DistXZ(prev, side);
    if (out > 0.0f && sideLen > bestLen) {
      const float t = longest(side);
      if (t * sideLen > bestLen) best = Lerp(prev, side, t), bestLen = t * sideLen;
    }
  }
  const float floorLen = std::min(len, 0.55f * lastLen);
  if (bestLen < floorLen) {
    const GSvec& dir = bestLen > 1e-4f ? best : now;
    const float dirLen = DistXZ(prev, dir);
    const GSvec want = Lerp(prev, dir, floorLen / dirLen);
    if (Room(want, other) >= std::min(0.0f, r0)) best = want, bestLen = floorLen;
  }
  *held = true;
  const float share = bestLen / len;
  if (share < 0.35f) return Lerp(prev, best, std::max(0.0f, (share - 0.15f) / 0.2f));
  return best;
}

void LogHeld(const char* who, const GSvec& a, const GSvec& b) {
  static const bool log = std::getenv("XD_PLAYER2_LOG") != nullptr;
  static int n[2] = {0, 0};
  const int i = who[1] == '1' ? 0 : 1;
  if (!log || n[i]++ % 30 != 0) return;
  std::fprintf(stderr, "[player2] edge: %s's step stopped (apart %.1f, tether %.0f, past the edges %.2f)\n", who, DistXZ(a, b), sTether, Overflow(a, b));
}

FILE* TraceFile() {
  static FILE* f = [] { const char* e = std::getenv("XD_PLAYER2_TRACE"); return e != nullptr && e[0] != 0 ? std::fopen(e, "w") : nullptr; }();
  return f;
}
void Trace(const char* tag, int call) {
  FILE* f = TraceFile();
  if (f == nullptr) return;
  GSvec a{0, 0, 0}, b{0, 0, 0};
  Pos(0, &a);
  if (sMember != 0) Pos(sMember, &b);
  std::fprintf(f, "%d %s %d %.3f %.3f %.3f %.3f %.3f %.3f\n", pokecoloFrameCounter, tag, call, a.x, a.y, a.z, b.x, b.y, b.z);
  std::fflush(f);
}

bool Pad2Here() {
  const bool here = PortInput_Pad2Present() != 0;
  static int said = -1;
  if (sMember != 0 && said != (here ? 1 : 0)) {
    said = here ? 1 : 0;
    std::fprintf(stderr, "[player2] controller 2 %s\n", here ? "is plugged in: both players walk by their own controllers (the tether holds both)"
                                                             : "is not plugged in: Player 1 walks freely, Player 2 is brought along behind");
  }
  return here;
}
GSvec sP1From{0, 0, 0};
int32_t sP1Pass = -1;
void CheckP1Step() {
  if (sInTick || !Shown() || sTickPass != pokecoloFrameCounter || sP1Pass == pokecoloFrameCounter || !sHaveAB) return;
  GSvec a, b;
  if (!Pos(0, &a) || !Pos(sMember, &b)) return;
  const float step = DistXZ(a, sP1From);
  if (step < 1e-4f) return;
  const float lastLen = sP1Pass == pokecoloFrameCounter - 1 ? sLastStep[0] : 0.0f;
  sP1Pass = pokecoloFrameCounter;
  if (step >= kJump) return;
  if (!Pad2Here()) {
    sLastStep[0] = step;
    sA = a;
    return;
  }
  bool held = false;
  const GSvec to = Hold(sP1From, a, b, lastLen, &held);
  if (held) LogHeld("P1", to, b);
  if (to.x != a.x || to.z != a.z) {
    GSvec put = to;
    peopleSetPos(0, kPeople[0], &put);
  }
  sLastStep[0] = DistXZ(sP1From, to);
  sA = to;
}

void LogCamera() {
  static const bool log = std::getenv("XD_PLAYER2_LOG") != nullptr;
  static int last = -1;
  if (!log || sMember == 0) return;
  const int now = sCamFollows ? 1 : 0;
  if (now == last) return;
  last = now;
  std::fprintf(stderr, "[player2] camera: %s (room 0x%X, camera kind %u, zones %d, zones on %u)\n", now ? "co-op aims it (light)" : "the game's own",
               static_cast<unsigned>(GSfloorGetCurrent()), cameraGetType(), floorFieldCameraDataExist(), floorFieldCameraGetEnabled());
}

void EndStaleTrigger(const char* why) {
  if (PortXD_TriggeredBy == 0) return;
  std::fprintf(stderr, "[player2] %s: the script Player 2 started (member %d) ended with the old room: controllers 1 and 2 drive their own players again\n",
               why, static_cast<int>(PortXD_TriggeredBy));
  PortXD_TriggeredBy = 0;
}

int32_t sTickFloor = -1;
void Tick() {
  if (sInTick || sTickPass == pokecoloFrameCounter) return;
  sTickPass = pokecoloFrameCounter;
  if (const int32_t floor = GSfloorGetCurrent(); floor != sTickFloor) {
    if (sTickFloor > 0 && floor > 0) EndStaleTrigger("room change seen by the walk");
    sTickFloor = floor;
  }
  sCamFollows = CameraFollows();
  LogCamera();
  Trace("tick", 0);
  xd::follower::PuppetFrame();
  if (sSettle > 0 && --sSettle == 0) {
    xd::follower::ApplyPending();
    if (sMember != 0) xd::follower::Reapply();
    if (sMember != 0 && Shown()) PlaceBeside();
  } else if (sSettle == 0 && sMember != 0) {
    xd::follower::KeepBeside();
  }
  if (!Shown()) return;
  sInTick = true;
  GSvec a, b;
  const bool both = Pos(0, &a) && Pos(sMember, &b);
  if (both) sFramed = GSvec{a.x + sAimOff.x, a.y + sAimOff.y, a.z + sAimOff.z};
  const bool pad2 = Pad2Here();
  if (!pad2) {
    if (both) sA = a, sB = b, sHaveAB = true, sABFrame = pokecoloFrameCounter, sP1From = a;
    else sHaveAB = false;
  }
  if (pad2) PortXD_HeroMoveRunMember(sMember);
  GSvec b2;
  if (pad2 && both && Pos(sMember, &b2)) {
    const float rawStep = DistXZ(b, b2);
    if (DistXZ(b2, b) < kJump) {
      bool held = false;
      const GSvec to = Hold(b, b2, a, sLastStep[1], &held);
      if (held) LogHeld("P2", a, to);
      if (held && DistXZ(b, b2) > 0.3f) sHeldRun++;
      if (to.x != b2.x || to.z != b2.z) {
        b2 = to;
        peopleSetPos(0, kPeople[sMember], &b2);
      }
    }
    if (DistXZ(a, b2) > 2.0f * sTether) {
      b2 = a, b2.x += 10.0f;
      peopleSetPos(0, kPeople[sMember], &b2);
    }
    if (rawStep > 0.3f) sP2Walked = true;
    if (!sP2Walked && PortInput_Pad2Stick() >= kStickWalk && rawStep < 0.05f) {
      if (++sStuckRun >= kStuckFrames) {
        sStuckRun = 0;
        for (auto it = sP1Trail.rbegin(); it != sP1Trail.rend(); ++it) {
          if (DistXZ(*it, a) < 10.0f || DistXZ(*it, b2) < 3.0f) continue;
          std::fprintf(stderr, "[player2] stuck: Player 2 could not move for %d field frames; put on Player 1's path (%.1f %.1f -> %.1f %.1f)\n", kStuckFrames,
                       b2.x, b2.z, it->x, it->z);
          b2 = *it;
          peopleSetPos(0, kPeople[sMember], &b2);
          break;
        }
      }
    } else {
      sStuckRun = 0;
    }
    if (sP1Trail.empty() || DistXZ(sP1Trail.back(), a) > 1.0f) {
      sP1Trail.push_back(a);
      if (sP1Trail.size() > 200) sP1Trail.erase(sP1Trail.begin());
    }
    sLastStep[1] = DistXZ(b, b2);
    sA = a, sB = b2, sHaveAB = true, sABFrame = pokecoloFrameCounter;
    sP1From = a;
  } else if (pad2) {
    sHaveAB = false;
  }
  if (Pos(0, &a) && Pos(sMember, &b)) {
    static const bool log = std::getenv("XD_PLAYER2_LOG") != nullptr;
    static int n = 0;
    if (log && ++n % 30 == 0) {
      char desc[96];
      xd::follower::DescribeSlot(sMember, desc, sizeof desc);
      float s[4] = {9, 9, 9, 9};
      if (_GScamera* cam = GScameraGetActiveCamera(); cam != nullptr) OnScreen(cam, a, s[0], s[1]), OnScreen(cam, b, s[2], s[3]);
      std::fprintf(stderr, "[player2] P1 %.1f %.1f  P2 %.1f %.1f  picture P1 %.2f %.2f P2 %.2f %.2f (%s)\n", a.x, a.z, b.x, b.z, s[0], s[1], s[2], s[3], desc);
    }
  }
  sInTick = false;
}

int32_t HeroMemberPad(int32_t member) {
  if (member == 0) Tick();
  return member == sMember && member != 0 ? 2 : 1;
}

constexpr int kHoldPasses = 45;
constexpr float kCamEase = 0.2f;
int32_t sEasePass = -1;
bool CameraOurs() {
  if (fightIsFight() != 0 || cameraGetType() != 0) return false;
  return floorFieldCameraDataExist() != 0 && floorFieldCameraGetEnabled() != 0;
}
float WantExtra(const GSvec& a, const GSvec& b) {
  const float sep = std::sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
  return std::min(sPullBackMax, std::max(0.0f, sep - sPullBackFrom) * 0.005f);
}
bool EaseCamera(GSvec* p1) {
  GSvec a, b;
  if (!Shown() || !CameraOurs() || !Pos(0, &a) || !Pos(sMember, &b)) {
    sAimOff = GSvec{0, 0, 0}, sExtra = 0.0f, sEasePass = pokecoloFrameCounter;
    return false;
  }
  if (p1 != nullptr) *p1 = a;
  if (sEasePass != pokecoloFrameCounter) {
    sEasePass = pokecoloFrameCounter;
    const int since = pokecoloFrameCounter - sTickPass;
    static int32_t lastTick = -1;
    static const bool log = std::getenv("XD_PLAYER2_LOG") != nullptr;
    if (log && since <= 2 && lastTick >= 0 && sTickPass - lastTick > 3 && sTickPass - lastTick <= kHoldPasses) {
      std::fprintf(stderr, "[player2] camera: the walk paused %d field frames (a door opening, a wait): the co-op aim was held, no jump\n",
                   static_cast<int>(sTickPass - lastTick));
    }
    lastTick = sTickPass;
    if (since <= kHoldPasses) {
      if (since <= 2) {
        const GSvec aim = Aim(a, b, true);
        sAimOff.x += kCamEase * (aim.x - a.x - sAimOff.x), sAimOff.y += kCamEase * (aim.y - a.y - sAimOff.y), sAimOff.z += kCamEase * (aim.z - a.z - sAimOff.z);
        sExtra += kCamEase * (WantExtra(a, b) - sExtra);
      }
    } else {
      sAimOff.x -= kCamEase * sAimOff.x, sAimOff.y -= kCamEase * sAimOff.y, sAimOff.z -= kCamEase * sAimOff.z;
      sExtra -= kCamEase * sExtra;
    }
  }
  return sExtra > 1e-5f || std::fabs(sAimOff.x) + std::fabs(sAimOff.y) + std::fabs(sAimOff.z) > 1e-3f || pokecoloFrameCounter - sTickPass <= kHoldPasses;
}

int32_t CameraTarget(GSvec* out) {
  Trace("cam", 0);
  GSvec a;
  if (!EaseCamera(&a)) return 0;
  *out = GSvec{a.x + sAimOff.x, a.y + sAimOff.y, a.z + sAimOff.z};
  if (FILE* f = TraceFile()) std::fprintf(f, "%d aim 0 %.3f %.3f %.3f %.4f\n", pokecoloFrameCounter, out->x, out->y, out->z, sExtra), std::fflush(f);
  return 1;
}

int TalkSwap() {
  if (sMember == 0 || PortXD_TriggeredBy != sMember) return 0;
  if (fightIsFight() != 0) {
    static bool said = false;
    if (!said) {
      said = true;
      std::fprintf(stderr, "[player2] a battle Player 2 started: controller 1 chooses for the first Pokemon, controller 2 for the second (not who started it)\n");
    }
    return 0;
  }
  return 1;
}

float PullBack(float distance) {
  if (!EaseCamera(nullptr) || sExtra <= 1e-5f) return 0.0f;
  return distance * (1.0f + sExtra);
}

int32_t sPartnerPkx = 0;
int32_t PartnerPkx(uint32_t side, uint32_t fightKind) {
  static const bool log = std::getenv("XD_PLAYER2_LOG") != nullptr;
  if (log) std::fprintf(stderr, "[player2] battle: partner model %d beside the player (side %u, fight kind %u)\n", sPartnerPkx, side, fightKind);
  return side == 0 ? sPartnerPkx : 0;
}

uintptr_t ThrowActor(void* trainer, void* fo, uint32_t kind) {
  static const bool log = std::getenv("XD_PLAYER2_LOG") != nullptr;
  (void)trainer;
  void* partner = XD_GRID_PARTNER();
  if (partner == nullptr) return 0;
  void* actor = (kind == 1 || kind == 2 || fo == nullptr) ? fightFloor_GetAttackPokemonPtr(nullptr) : fo;
  const int pad = actor != nullptr ? PortXD_CoopOwnerPad(actor) : 0;
  if (log) std::fprintf(stderr, "[player2] motion kind %u: controller %d's Pokemon -> %s does it\n", kind, pad, pad == 2 ? "Player 2" : "Michael");
  return pad == 2 ? reinterpret_cast<uintptr_t>(partner) : 0;
}

int sBlendSlot = 0;
int AlwaysBlend(uint32_t, const void* peopleWork) {
  return sBlendSlot >= 1 && sBlendSlot <= 3 && peopleWork != nullptr && peopleWork == peopleGet(0, kPeople[sBlendSlot]) ? 1 : 0;
}

void HooksOn() {
  PortXD_FieldCameraPullBack = PullBack;
  PortInput_SetPadSwapFn(TalkSwap);
  PortXD_HeroMemberPad = HeroMemberPad;
  PortXD_PlayerTwoMember = P2Member;
  PortXD_FieldCameraTarget = CameraTarget;
}

void HooksOff() {
  PortXD_FieldCameraPullBack = nullptr;
  PortInput_SetPadSwapFn(nullptr);
  PortXD_HeroMemberPad = nullptr;
  PortXD_PlayerTwoMember = nullptr;
  PortXD_FieldCameraTarget = nullptr;
  PortXD_TriggeredBy = 0;
}

Value Status(const char* s) {
  Value v = Value::Table();
  v.Set("status", Value::Text(s)).Set("slot", static_cast<int64_t>(sMember));
  return v;
}
}

namespace xd::player2 {

Value ApiBattlePartner(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  if (args.size() != 1 || args[0].kind != Value::Kind::Int) { error = "battle_partner(model): a battle trainer model number, 0 = none"; return Value(); }
  const int64_t pkx = args[0].integer;
  if (pkx < 0 || pkx == 10 || pkx > 0x43) return Status("bad");
  sPartnerPkx = static_cast<int32_t>(pkx);
  *XD_PARTNER_HOOK = pkx > 0 ? PartnerPkx : nullptr;
  *XD_THROW_HOOK = pkx > 0 ? ThrowActor : nullptr;
  std::fprintf(stderr, "[script %s] battle_partner: trainer model %d beside the hero in battles\n", mod.c_str(), sPartnerPkx);
  return Status(pkx > 0 ? "ok" : "off");
}

void OnRoomReady(int32_t mode) {
  if (mode != 2) EndStaleTrigger("room change");
  xd::puppet::RoomChanged();
  xd::follower::RoomReady();
  if (sMember != 0) xd::follower::PutLookBackAtRoomReady();
  sSettle = kSettleFrames;
  if (mode != 2) sAimOff = GSvec{0, 0, 0}, sExtra = 0.0f;
  sHaveAB = false;
  sHeldRun = 0;
  sP1Trail.clear();
  sStuckRun = 0;
  sP2Walked = false;
}
bool Settling() { return sSettle > 0; }
int Member() { return sMember; }
void BattleOver() { PortXD_TriggeredBy = 0; }
void WantTick() {
  sWantTick = true;
  PortXD_HeroMemberPad = HeroMemberPad;
  if (sSettle == 0) sSettle = kSettleFrames;
}

Value ApiEnable(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  int row = 0, species = 0;
  if (args.size() < 2 || args.size() > 3 || args[0].kind != Value::Kind::Int || !xd::follower::ParseModel(args[1], row, species) ||
      (args.size() == 3 && args[2].kind != Value::Kind::Int)) {
    error = "player2_enable(slot, model [, tether]): slot 1 to 3, model = a row of the people table or {pokemon = species}";
    return Value();
  }
  std::string why;
  sBlendSlot = static_cast<int>(args[0].integer);
  *XD_BLEND_HOOK = AlwaysBlend;
  const int r = xd::follower::SetPlayer2(mod, static_cast<int>(args[0].integer), row, why, species);
  if (r != 0) {
    sBlendSlot = sMember;
    if (sMember == 0) *XD_BLEND_HOOK = nullptr;
    return Status(why.c_str());
  }
  sMember = static_cast<int>(args[0].integer);
  sMod = mod;
  sWantTick = true;
  if (args.size() == 3 && args[2].integer >= 10) sTether = static_cast<float>(args[2].integer);
  HooksOn();
  std::fprintf(stderr, "[script %s] player2_enable: Player 2 is member %d (controller 2), tether %.0f\n", mod.c_str(), sMember, sTether);
  return Status(why == "later" ? "later" : "ok");
}

Value ApiDisable(const std::string& mod, const std::vector<Value>&, std::string&) {
  if (sMember == 0) return Status("none");
  HooksOff();
  sMember = 0;
  sBlendSlot = 0;
  *XD_BLEND_HOOK = nullptr;
  xd::follower::ClearPlayer2(mod);
  std::fprintf(stderr, "[script %s] player2_disable\n", mod.c_str());
  return Status("ok");
}

Value ApiGet(const std::string&, const std::vector<Value>&, std::string&) {
  Value v = Value::Table();
  GSvec a, b;
  const bool shown = Shown() && Pos(0, &a) && Pos(sMember, &b);
  v.Set("on", static_cast<int64_t>(shown ? 1 : 0)).Set("slot", static_cast<int64_t>(sMember));
  if (shown) {
    v.Set("x", static_cast<int64_t>(b.x)).Set("y", static_cast<int64_t>(b.y)).Set("z", static_cast<int64_t>(b.z));
    v.Set("distance", static_cast<int64_t>(std::sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z))));
  }
  return v;
}

Value ApiToPlayer1(const std::string&, const std::vector<Value>&, std::string&) {
  GSvec a;
  if (!Shown() || !Pos(0, &a)) return Status("none");
  a.x += 10.0f;
  peopleSetPos(0, kPeople[sMember], &a);
  return Status("ok");
}

Value ApiTriggeredBy(const std::string&, const std::vector<Value>&, std::string&) {
  Value v = Value::Table();
  v.Set("player", static_cast<int64_t>(PortXD_TriggeredBy == 0 ? 1 : 2));
  return v;
}

void Reset() {
  HooksOff();
  sPartnerPkx = 0;
  *XD_PARTNER_HOOK = nullptr;
  *XD_THROW_HOOK = nullptr;
  sBlendSlot = 0;
  *XD_BLEND_HOOK = nullptr;
  sSettle = 0, sWantTick = false;
  sMember = 0;
  sTether = 45.0f;
  sInTick = false;
  sHaveAB = false;
  sMod.clear();
}

}
