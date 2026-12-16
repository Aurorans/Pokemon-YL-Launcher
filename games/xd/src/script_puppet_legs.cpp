#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "xd_locomotion.h"

struct _GSmodel;

#ifdef XD_MODEL_AFTER_ANIM
extern "C" void (*PortXD_ModelAfterAnim)(struct _GSmodel* model);
#endif
extern "C" float GSmodelGetAnimFrame(struct _GSmodel* model);
extern "C" int32_t GSfloorGetCurrent(void);

namespace {
struct LegJObj {
  void* class_info;
  uint16_t ref_count, ref_count_individual;
  LegJObj* next;
  LegJObj* parent;
  LegJObj* child;
  uint32_t flags;
  void* u;
  float rotate[4], scale[3], translate[3];
};
struct ModelHead {
  uint32_t flags;
  void* next;
  void* set;
  LegJObj* jobj;
  void* jobj10;
  void* jobj14;
  float position[3], rotation[3], scale[3];
};
constexpr uint32_t kMtxDirty = 1u << 6, kInstance = 1u << 12, kQuat = 1u << 17, kUserMtx = 1u << 23, kIndepParent = 1u << 24, kIndepSrt = 1u << 25;

void MarkDirty(LegJObj* j) {
  if (!(j->flags & kUserMtx) && (j->flags & kMtxDirty)) return;
  j->flags |= kMtxDirty;
  if (j->flags & kInstance) return;
  for (LegJObj* c = j->child; c != nullptr; c = c->next)
    if (!(c->flags & kIndepParent)) MarkDirty(c);
}

struct M3 {
  float m[3][3];
};
M3 Mul(const M3& a, const M3& b) {
  M3 r{};
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
  return r;
}
M3 T(const M3& a) {
  M3 r{};
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) r.m[i][j] = a.m[j][i];
  return r;
}
M3 Ident() { return M3{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}}; }
M3 RotX(float a) {
  const float c = std::cos(a), s = std::sin(a);
  return M3{{{1, 0, 0}, {0, c, -s}, {0, s, c}}};
}
M3 FromEuler(float x, float y, float z) {
  const float sx = std::sin(x), cx = std::cos(x), sy = std::sin(y), cy = std::cos(y), sz = std::sin(z), cz = std::cos(z);
  return M3{{{cy * cz, cz * sx * sy - cx * sz, cz * cx * sy + sx * sz}, {cy * sz, sz * sx * sy + cx * cz, sz * cx * sy - sx * cz}, {-sy, sx * cy, cx * cy}}};
}
void ToEuler(const M3& r, float* x, float* y, float* z) {
  const float s = std::fmax(-1.0f, std::fmin(1.0f, -r.m[2][0]));
  *y = std::asin(s);
  if (std::fabs(s) < 0.9999f) {
    *x = std::atan2(r.m[2][1], r.m[2][2]);
    *z = std::atan2(r.m[1][0], r.m[0][0]);
  } else {
    *x = std::atan2(-r.m[1][2], r.m[1][1]);
    *z = 0.0f;
  }
}
M3 FromQuat(const float* q) {
  const float x = q[0], y = q[1], z = q[2], w = q[3];
  return M3{{{1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)},
             {2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)},
             {2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)}}};
}
void ToQuat(const M3& r, float* q) {
  const float tr = r.m[0][0] + r.m[1][1] + r.m[2][2];
  if (tr > 0) {
    const float s = std::sqrt(tr + 1.0f) * 2;
    q[3] = 0.25f * s, q[0] = (r.m[2][1] - r.m[1][2]) / s, q[1] = (r.m[0][2] - r.m[2][0]) / s, q[2] = (r.m[1][0] - r.m[0][1]) / s;
  } else if (r.m[0][0] > r.m[1][1] && r.m[0][0] > r.m[2][2]) {
    const float s = std::sqrt(1.0f + r.m[0][0] - r.m[1][1] - r.m[2][2]) * 2;
    q[3] = (r.m[2][1] - r.m[1][2]) / s, q[0] = 0.25f * s, q[1] = (r.m[0][1] + r.m[1][0]) / s, q[2] = (r.m[0][2] + r.m[2][0]) / s;
  } else if (r.m[1][1] > r.m[2][2]) {
    const float s = std::sqrt(1.0f + r.m[1][1] - r.m[0][0] - r.m[2][2]) * 2;
    q[3] = (r.m[0][2] - r.m[2][0]) / s, q[0] = (r.m[0][1] + r.m[1][0]) / s, q[1] = 0.25f * s, q[2] = (r.m[1][2] + r.m[2][1]) / s;
  } else {
    const float s = std::sqrt(1.0f + r.m[2][2] - r.m[0][0] - r.m[1][1]) * 2;
    q[3] = (r.m[1][0] - r.m[0][1]) / s, q[0] = (r.m[0][2] + r.m[2][0]) / s, q[1] = (r.m[1][2] + r.m[2][1]) / s, q[2] = 0.25f * s;
  }
}
M3 LocalRot(const LegJObj* j) { return (j->flags & kQuat) ? FromQuat(j->rotate) : FromEuler(j->rotate[0], j->rotate[1], j->rotate[2]); }

struct Joint {
  LegJObj* j;
  int parent, depth, nchild;
  M3 rot;
  M3 aff;
  float p[3];
};
struct Leg {
  int hip = -1, knee = -1, foot = -1, end = -1;
  float phase = 0.0f;
  float bendSide = 1.0f;
  bool front = false, left = false;
};
struct RigJoint {
  int index;
  float base[4], wrote[4];
  bool haveWrote;
};

}

namespace xd::puppet::legs {
struct Rig {
  _GSmodel* sTarget = nullptr;
  int32_t sFloor = -1;
  void* sRoot = nullptr;
  int sSpecies = 0, sNational = 0;
  bool sBuilt = false;
  int sKind = 0;
  std::vector<Joint> sJ;
  std::vector<Leg> sLegs;
  std::vector<RigJoint> sRig;
  float sLegLen = 1.0f, sStride = 1.0f, sLift = 0.2f, sDuty = 0.6f;
  float sMaxStride = 1.0f;
  float sRun = 0.0f;
  static constexpr float kCrouch = 0.04f;
  float sCycle = 0.0f;
  float sBlend = 0.0f;
  bool sUprightHint = false;
  bool sMeasureOnly = false;
  float sHop = 0.0f;
  float sWalked = 0.0f;
  float sFootBack = 0.0f, sBodyFwd = 0.0f;
  int sFootSamples = 0;
  int sPrevLow = -1;
  float sPrevLowZ = 0.0f, sPrevLowX = 0.0f;
  float sMotionLen = 0.0f;
  float sPrevAnim = -1.0f;
  float sGroundBack[2] = {0.0f, 0.0f}, sGroundFrames[2] = {0.0f, 0.0f};
  int sGroundSamples[2] = {0, 0};
  int sSlot = 0;
  float sLowest[2][8] = {};
  bool sWasPlanted[8] = {};
  float sPrevZ[8] = {}, sPrevX[8] = {};
  static constexpr float kStubSwing = 0.55f;

  bool RigLog() {
    static const bool on = [] { const char* e = std::getenv("XD_FOLLOWER_RIG_LOG"); return e != nullptr && e[0] == '1'; }();
    return on;
  }
  bool LegsOff() {
    static const bool off = [] { const char* e = std::getenv("XD_FOLLOWER_LEGS"); return e != nullptr && e[0] == '0'; }();
    return off;
  }

  void Walk(LegJObj* root) {
    sJ.clear();
    struct Item { LegJObj* j; int parent, depth; };
    std::vector<Item> stack{{root, -1, 0}};
    while (!stack.empty() && sJ.size() < 400) {
      Item it = stack.back();
      stack.pop_back();
      Joint n{};
      n.j = it.j, n.parent = it.parent, n.depth = it.depth;
      if (it.parent < 0) n.rot = Ident(), n.aff = Ident();
      else {
        const Joint& par = sJ[static_cast<size_t>(it.parent)];
        const M3 l = LocalRot(it.j);
        n.rot = Mul(par.rot, l);
        M3 ls = l;
        for (int r = 0; r < 3; r++)
          for (int c = 0; c < 3; c++) ls.m[r][c] *= it.j->scale[c];
        n.aff = Mul(par.aff, ls);
        for (int r = 0; r < 3; r++)
          n.p[r] = par.p[r] + par.aff.m[r][0] * it.j->translate[0] + par.aff.m[r][1] * it.j->translate[1] + par.aff.m[r][2] * it.j->translate[2];
        sJ[static_cast<size_t>(it.parent)].nchild++;
      }
      const int me = static_cast<int>(sJ.size());
      sJ.push_back(n);
      std::vector<LegJObj*> kids;
      for (LegJObj* c = it.j->child; c != nullptr && kids.size() < 64; c = c->next) kids.push_back(c);
      for (size_t k = kids.size(); k-- > 0;) stack.push_back({kids[k], me, it.depth + 1});
    }
  }
  void Refresh() {
    for (size_t i = 1; i < sJ.size(); i++) {
      Joint& n = sJ[i];
      const Joint& par = sJ[static_cast<size_t>(n.parent)];
      const M3 l = LocalRot(n.j);
      n.rot = Mul(par.rot, l);
      M3 ls = l;
      for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) ls.m[r][c] *= n.j->scale[c];
      n.aff = Mul(par.aff, ls);
      for (int r = 0; r < 3; r++) n.p[r] = par.p[r] + par.aff.m[r][0] * n.j->translate[0] + par.aff.m[r][1] * n.j->translate[1] + par.aff.m[r][2] * n.j->translate[2];
    }
  }

  float Dist2(const float* a, const float* b) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[2] - b[2]) * (a[2] - b[2])); }

  void Build(LegJObj* root) {
    sBuilt = true, sKind = 0;
    sLegs.clear(), sRig.clear();
    Walk(root);
    const size_t n = sJ.size();
    if (n < 4) {
      if (RigLog()) std::fprintf(stderr, "[follower rig] species %d (#%d): %zu joints - no rig\n", sSpecies, sNational, n);
      return;
    }
    if (const char* dir = std::getenv("XD_FOLLOWER_RIG_DUMP"); dir != nullptr && dir[0] != 0) {
      char path[512];
      std::snprintf(path, sizeof(path), "%s/rig_%03d.txt", dir, sNational);
      if (FILE* f = std::fopen(path, "w")) {
        for (size_t i = 0; i < n; i++) {
          const Joint& q = sJ[i];
          std::fprintf(f, "%zu %d %d %08x %.4f %.4f %.4f %d %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.3f %.3f %.3f\n", i, q.parent, q.depth, q.j->flags, q.p[0], q.p[1], q.p[2], q.nchild,
                       q.j->translate[0], q.j->translate[1], q.j->translate[2], q.j->rotate[0], q.j->rotate[1], q.j->rotate[2], q.j->rotate[3], q.j->scale[0], q.j->scale[1], q.j->scale[2]);
        }
        std::fclose(f);
      }
    }
    std::vector<char> sk(n, 0);
    std::vector<std::vector<int>> ch(n);
    for (size_t i = 0; i < n; i++) sk[i] = (sJ[i].j->flags & 1u) != 0;
    for (size_t i = 1; i < n; i++) ch[static_cast<size_t>(sJ[i].parent)].push_back(static_cast<int>(i));
    auto Y = [&](int i) { return sJ[static_cast<size_t>(i)].p[1]; };
    auto DXZ = [&](int a, int b) { return Dist2(sJ[static_cast<size_t>(a)].p, sJ[static_cast<size_t>(b)].p); };
    float hi = 0.0f;
    int nsk = 0;
    for (size_t i = 1; i < n; i++)
      if (sk[i]) hi = std::fmax(hi, sJ[i].p[1]), nsk++;
    const float h = std::fmax(hi, 1e-3f);
    std::vector<float> subMax(n);
    for (size_t i = 0; i < n; i++) subMax[i] = sJ[i].p[1];
    for (size_t i = n; i-- > 1;) {
      const size_t par = static_cast<size_t>(sJ[i].parent);
      subMax[par] = std::fmax(subMax[par], subMax[i]);
    }
    std::vector<int> low1(n), skLow(n, -1);
    for (size_t i = 0; i < n; i++) low1[i] = static_cast<int>(i);
    for (size_t i = 1; i < n; i++) {
      const int par = sJ[i].parent;
      if (!sk[i] && sk[static_cast<size_t>(par)] && ch[i].empty() && sJ[i].p[1] < Y(low1[static_cast<size_t>(par)]) && DXZ(static_cast<int>(i), par) < 0.15f * h)
        low1[static_cast<size_t>(par)] = static_cast<int>(i);
    }
    for (size_t i = 0; i < n; i++)
      if (sk[i]) skLow[i] = low1[i];
    for (size_t i = n; i-- > 1;) {
      const size_t par = static_cast<size_t>(sJ[i].parent);
      if (skLow[i] >= 0 && (skLow[par] < 0 || Y(skLow[i]) < Y(skLow[par]))) skLow[par] = skLow[i];
    }
    const float thr = 0.1f * h;
    struct Found { int hip, foot, end; };
    std::vector<Found> found;
    for (size_t fi = 1; fi < n && nsk >= 4; fi++) {
      const int f = static_cast<int>(fi);
      if (!sk[fi] || Y(low1[fi]) > thr || Y(low1[fi]) < -0.1f * h) continue;
      const int e = low1[fi];
      int cur = f;
      for (int guard = 0; guard < 128; guard++) {
        const int par = sJ[static_cast<size_t>(cur)].parent;
        if (par <= 0) break;
        const size_t P = static_cast<size_t>(par);
        if (!sk[P]) {
          const float* a = sJ[P].p;
          const float* b = sJ[static_cast<size_t>(cur)].p;
          const float dd = std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
          if (ch[P].size() == 1 && dd < 0.02f * h) { cur = par; continue; }
          break;
        }
        bool body = false;
        for (int o : ch[P]) {
          if (o == cur) continue;
          const size_t O = static_cast<size_t>(o);
          if (subMax[O] > sJ[P].p[1] + 0.08f * h) body = true;
          if (skLow[O] >= 0 && Y(skLow[O]) < thr && DXZ(skLow[O], e) > 0.06f * h && sJ[O].p[1] - Y(skLow[O]) > 0.2f * h) body = true;
        }
        if (body) break;
        cur = par;
      }
      int hip = cur;
      while (!sk[static_cast<size_t>(hip)] && !ch[static_cast<size_t>(hip)].empty()) hip = ch[static_cast<size_t>(hip)][0];
      const float drop = Y(hip) - Y(e), side = DXZ(hip, e);
      const bool ok = drop > 0.08f * h && side < 1.2f * drop + 0.05f * h && (hip != f || f != e);
      if (!ok) continue;
      bool merged = false;
      for (Found& g : found) {
        if (g.hip != hip) continue;
        merged = true;
        if (Y(e) < Y(g.end) - 0.06f * h || (std::fabs(Y(e) - Y(g.end)) <= 0.06f * h && sJ[fi].depth < sJ[static_cast<size_t>(g.foot)].depth)) g.foot = f, g.end = e;
      }
      if (!merged) found.push_back({hip, f, e});
    }
    if (found.size() > 4 || found.size() == 3) {
      std::vector<Found> real;
      for (const Found& g : found)
        if (g.hip != g.foot) real.push_back(g);
      if (real.size() >= 2) found = real;
    }
    for (const Found& g : found) {
      Leg l;
      l.hip = g.hip, l.foot = g.foot, l.end = g.end;
      const Joint& hp = sJ[static_cast<size_t>(l.hip)];
      const Joint& ft = sJ[static_cast<size_t>(l.end)];
      const float drop = hp.p[1] - ft.p[1];
      if (RigLog())
        std::fprintf(stderr, "[follower rig]   leg: hip %d (%.2f %.2f %.2f) foot %d end %d (%.2f %.2f %.2f) drop %.2f\n", l.hip, hp.p[0], hp.p[1], hp.p[2], l.foot, l.end, ft.p[0], ft.p[1],
                     ft.p[2], drop);
      float best = -1.0f;
      for (int c = l.hip == l.foot ? 0 : sJ[static_cast<size_t>(l.foot)].parent; c > 0 && c != l.hip; c = sJ[static_cast<size_t>(c)].parent) {
        if (!sk[static_cast<size_t>(c)]) continue;
        const Joint& k = sJ[static_cast<size_t>(c)];
        if (std::sqrt((k.p[0] - hp.p[0]) * (k.p[0] - hp.p[0]) + (k.p[1] - hp.p[1]) * (k.p[1] - hp.p[1]) + (k.p[2] - hp.p[2]) * (k.p[2] - hp.p[2])) < 0.1f * drop) continue;
        const float ay = ft.p[1] - hp.p[1], az = ft.p[2] - hp.p[2];
        const float by = k.p[1] - hp.p[1], bz = k.p[2] - hp.p[2];
        const float len = std::sqrt(ay * ay + az * az);
        const float off = len > 1e-4f ? (ay * bz - az * by) / len : 0.0f;
        if (std::fabs(off) > best) {
          best = std::fabs(off), l.knee = c;
          const float turn = std::remainder(std::atan2(az, ay) - std::atan2(bz, by), 6.2831853f);
          l.bendSide = std::fabs(off) < 0.03f * drop ? 0.0f : (turn > 0.0f ? 1.0f : -1.0f);
        }
      }
      if (l.knee < 0 && l.foot != l.hip && l.end != l.foot) l.knee = l.foot;
      sLegs.push_back(l);
    }
    auto X = [&](const Leg& l) { return sJ[static_cast<size_t>(l.hip)].p[0]; };
    auto Z = [&](const Leg& l) { return sJ[static_cast<size_t>(l.foot)].p[2]; };
    const char* why = "";
    if (sLegs.size() == 4) {
      std::vector<Leg> s = sLegs;
      for (size_t a = 0; a < 4; a++)
        for (size_t b = a + 1; b < 4; b++)
          if (Z(s[b]) > Z(s[a])) std::swap(s[a], s[b]);
      const bool sidesOk = std::fabs(X(s[0]) - X(s[1])) > 0.05f * h && std::fabs(X(s[2]) - X(s[3])) > 0.05f * h;
      const bool apart = 0.5f * (Z(s[0]) + Z(s[1])) - 0.5f * (Z(s[2]) + Z(s[3])) > 0.12f * h;
      if (sidesOk && apart) {
        sKind = 4;
        s[0].front = s[1].front = true;
        const bool fl0 = X(s[0]) > X(s[1]), bl2 = X(s[2]) > X(s[3]);
        s[0].left = fl0, s[1].left = !fl0, s[2].left = bl2, s[3].left = !bl2;
        for (Leg& l : s) l.phase = (l.left == l.front) ? 0.0f : 0.5f;
        sLegs = s;
      } else why = sidesOk ? " (front and back legs not apart)" : " (not one of each pair on each side)";
    } else if (sLegs.size() == 2) {
      bool tailed = false;
      const char* tailWhy = " (two one-bone legs: not a two-legged walker)";
      if (sLegs[0].hip != sLegs[0].foot && sLegs[1].hip != sLegs[1].foot) {
        tailed = !sUprightHint;
        tailWhy = "";
        const float fz = std::fmin(sJ[static_cast<size_t>(sLegs[0].end)].p[2], sJ[static_cast<size_t>(sLegs[1].end)].p[2]);
        for (size_t i = 1; i < n && tailed; i++) {
          const float* q = sJ[i].p;
          if (q[1] >= 0.05f * h) continue;
          bool inLeg = false;
          for (const Leg& l : sLegs)
            for (int c = static_cast<int>(i); c > 0 && !inLeg; c = sJ[static_cast<size_t>(c)].parent) inLeg = c == l.hip;
          if (inLeg) continue;
          if (std::fabs(q[0]) < 0.03f * h && std::fabs(q[2]) < 0.03f * h) continue;
          bool byFoot = false;
          for (const Leg& l : sLegs) byFoot = byFoot || Dist2(q, sJ[static_cast<size_t>(l.end)].p) < 0.1f * h;
          if (byFoot) continue;
          if (std::fabs(q[0]) < 0.05f * h && q[2] < fz) continue;
          tailed = false, tailWhy = " (two legs found and the body is not upright, but something else touches the ground: not a two-legged walker)";
        }
      }
      const bool stubs = sLegs[0].hip == sLegs[0].foot || sLegs[1].hip == sLegs[1].foot;
      if (stubs || (!sUprightHint && !tailed)) why = tailWhy;
      else if (std::fabs(X(sLegs[0]) - X(sLegs[1])) > 0.05f * h && std::fabs(Z(sLegs[0]) - Z(sLegs[1])) < 0.25f * h) {
        sKind = 2;
        sLegs[0].left = X(sLegs[0]) > X(sLegs[1]), sLegs[1].left = !sLegs[0].left;
        sLegs[0].phase = 0.0f, sLegs[1].phase = 0.5f;
      } else why = " (not side by side)";
    } else if (!sLegs.empty()) why = " (not 2 or 4 legs)";
    if (sKind == 4) {
      bool allStub = true;
      for (const Leg& l : sLegs) allStub = allStub && l.hip == l.foot;
      if (allStub) sKind = 3;
    }
    if (sKind == 0) sLegs.clear();
    for (Leg& l : sLegs)
      if (l.bendSide == 0.0f) l.bendSide = (sKind == 4 && !l.front) ? -1.0f : 1.0f;
    float sum = 0.0f;
    for (const Leg& l : sLegs) sum += sJ[static_cast<size_t>(l.hip)].p[1] - sJ[static_cast<size_t>(l.end)].p[1];
    sLegLen = sLegs.empty() ? 1.0f : sum / static_cast<float>(sLegs.size());
    float half = 1e9f;
    for (const Leg& l : sLegs) {
      const Joint& hp = sJ[static_cast<size_t>(l.hip)];
      const Joint& ft = sJ[static_cast<size_t>(l.end)];
      const float drop = hp.p[1] - ft.p[1] - kCrouch * sLegLen;
      float reach = std::sqrt((ft.p[1] - hp.p[1]) * (ft.p[1] - hp.p[1]) + (ft.p[2] - hp.p[2]) * (ft.p[2] - hp.p[2]));
      if (l.knee >= 0) {
        const Joint& kn = sJ[static_cast<size_t>(l.knee)];
        reach = std::sqrt((kn.p[1] - hp.p[1]) * (kn.p[1] - hp.p[1]) + (kn.p[2] - hp.p[2]) * (kn.p[2] - hp.p[2])) +
                std::sqrt((ft.p[1] - kn.p[1]) * (ft.p[1] - kn.p[1]) + (ft.p[2] - kn.p[2]) * (ft.p[2] - kn.p[2]));
        half = std::fmin(half, std::sqrt(std::fmax(0.0f, 0.97f * 0.97f * reach * reach - drop * drop)));
      } else half = std::fmin(half, 0.3f * reach);
    }
    sMaxStride = std::fmin(std::fmax(2.0f * half, 0.8f * sLegLen), 1.2f * sLegLen);
    sDuty = 0.6f, sRun = 0.0f;
    sStride = std::fmin(0.7f * sLegLen, sMaxStride);
    sLift = 0.2f * sLegLen;
    for (const Leg& l : sLegs) {
      for (int idx : {l.hip, l.knee}) {
        if (idx <= 0) continue;
        bool have = false;
        for (const RigJoint& r : sRig) have = have || r.index == idx;
        if (have) continue;
        RigJoint r{};
        r.index = idx;
        std::memcpy(r.base, sJ[static_cast<size_t>(idx)].j->rotate, sizeof(r.base));
        sRig.push_back(r);
      }
    }
    for (const RigJoint& r : sRig) {
      const uint32_t f = sJ[static_cast<size_t>(r.index)].j->flags;
      if (f & (kUserMtx | kIndepSrt)) { sKind = 0, why = " (a leg joint has a fixed matrix)"; }
    }
    if (sKind == 0) sLegs.clear(), sRig.clear();
    if (RigLog()) {
      const LegJObj* r = root;
      std::fprintf(stderr, "[follower rig] species %d (#%d): %zu joints, height %.2f (root turn %.2f %.2f %.2f scale %.2f %.2f %.2f) -> %s%s\n", sSpecies, sNational, n, h, r->rotate[0],
                   r->rotate[1], r->rotate[2], r->scale[0], r->scale[1], r->scale[2], sKind == 4 ? "FOUR LEGS" : sKind == 2 ? "TWO LEGS" : sKind == 3 ? "STUB LEGS (hop-trot)" : "no rig (whole-body motion)", why);
      for (const Leg& l : sLegs) {
        const Joint& hp = sJ[static_cast<size_t>(l.hip)];
        const Joint& ft = sJ[static_cast<size_t>(l.foot)];
        std::fprintf(stderr, "[follower rig]   %s %s: hip %d (depth %d) knee %d foot %d (depth %d), length %.2f, knee %s, step phase %.1f\n",
                     sKind >= 3 ? (l.front ? "front" : "back ") : "leg", l.left ? "left " : "right", l.hip, hp.depth, l.knee, l.foot, ft.depth, hp.p[1] - sJ[static_cast<size_t>(l.end)].p[1],
                     l.bendSide > 0 ? "+" : "-", l.phase);
      }
      if (sKind != 0) std::fprintf(stderr, "[follower rig]   leg %.2f, longest step %.2f (model units)\n", sLegLen, sMaxStride);
    }
  }

  float SmoothStep(float t) { return t * t * (3.0f - 2.0f * t); }

  void FootOffset(float u, float* dz, float* dy) {
    u -= std::floor(u);
    if (u < sDuty) {
      *dz = sStride * (0.5f - u / sDuty), *dy = 0.0f;
    } else {
      const float s = (u - sDuty) / (1.0f - sDuty);
      *dz = sStride * (-0.5f + SmoothStep(s)), *dy = sLift * std::sin(3.14159265f * s);
    }
  }
  float BodyBob() {
    return -0.035f * sLegLen * std::cos(4.0f * 3.14159265f * (sCycle - 0.5f * sDuty));
  }

  float Angle(float y, float z) { return std::atan2(z, y); }

  void TurnAboutX(int idx, const M3& parentRot, float a) {
    LegJObj* j = sJ[static_cast<size_t>(idx)].j;
    const M3 l = LocalRot(j);
    const M3 nl = Mul(Mul(T(parentRot), Mul(RotX(a), parentRot)), l);
    if (j->flags & kQuat) ToQuat(nl, j->rotate);
    else ToEuler(nl, &j->rotate[0], &j->rotate[1], &j->rotate[2]);
    MarkDirty(j);
  }

  void MeasureFeet(_GSmodel* model) {
    if (sLegs.empty() || sWalked < 0.05f * sLegLen || sWalked > 3.0f * sLegLen) {
      sPrevLow = -1, sPrevAnim = -1.0f;
      return;
    }
    Refresh();
    if (sMotionLen > 0.0f && sLegs.size() <= 8) {
      const float anim = GSmodelGetAnimFrame(model);
      float dm = -1.0f;
      if (sPrevAnim >= 0.0f) {
        dm = anim - sPrevAnim;
        if (dm < -0.5f * sMotionLen) dm += sMotionLen;
      }
      sPrevAnim = anim;
      const bool okFrame = dm > 0.02f && dm < 0.4f * sMotionLen;
      for (size_t i = 0; i < sLegs.size(); i++) {
        const float* e = sJ[static_cast<size_t>(sLegs[i].end)].p;
        float& lowest = sLowest[sSlot][i];
        lowest = std::fmin(lowest, e[1]);
        const bool planted = e[1] < lowest + 0.1f * sLegLen;
        if (planted && sWasPlanted[i] && okFrame) {
          const float back = sPrevZ[i] - e[2];
          if (std::fabs(e[0] - sPrevX[i]) < 0.5f * sLegLen && back > -0.5f * sLegLen && back < 2.0f * sLegLen)
            sGroundBack[sSlot] += back, sGroundFrames[sSlot] += dm, sGroundSamples[sSlot]++;
        }
        sWasPlanted[i] = planted, sPrevZ[i] = e[2], sPrevX[i] = e[0];
      }
    }
    int low = -1;
    float lowY = 1e9f;
    for (size_t i = 0; i < sLegs.size(); i++) {
      const float y = sJ[static_cast<size_t>(sLegs[i].end)].p[1];
      if (y < lowY) lowY = y, low = static_cast<int>(i);
    }
    const float* e = sJ[static_cast<size_t>(sLegs[static_cast<size_t>(low)].end)].p;
    if (low == sPrevLow) {
      const float back = sPrevLowZ - e[2];
      if (std::fabs(e[0] - sPrevLowX) < sLegLen && std::fabs(back) < 3.0f * sLegLen) sFootBack += back, sBodyFwd += sWalked, sFootSamples++;
    }
    sPrevLow = low, sPrevLowZ = e[2], sPrevLowX = e[0];
  }
  void Apply(_GSmodel* model) {
    LegJObj* root = reinterpret_cast<ModelHead*>(model)->jobj;
    if (root == nullptr) return;
    if (!sBuilt) Build(root);
    if (sKind == 0) return;
    if (sMeasureOnly) {
      MeasureFeet(model);
      LogFeet(model);
      return;
    }
    for (RigJoint& r : sRig) {
      LegJObj* j = sJ[static_cast<size_t>(r.index)].j;
      if (r.haveWrote && std::memcmp(j->rotate, r.wrote, sizeof(r.wrote)) == 0) {
        std::memcpy(j->rotate, r.base, sizeof(r.base));
        MarkDirty(j);
      } else std::memcpy(r.base, j->rotate, sizeof(r.base));
    }
    if (sBlend < 0.002f) {
      for (RigJoint& r : sRig) r.haveWrote = false;
      MeasureFeet(model);
      LogFeet(model);
      return;
    }
    Refresh();
    const float bob = BodyBob() * sBlend;
    for (const Leg& l : sLegs) {
      float dz = 0.0f, dy = 0.0f;
      if (sKind == 3) {
        const float w = std::cos(2.0f * sHop);
        dz = (l.front ? 1.0f : -1.0f) * kStubSwing * sLegLen * w * sBlend;
        dy = 0.15f * sLegLen * std::fmax(0.0f, -w) * sBlend;
        const Joint& hp = sJ[static_cast<size_t>(l.hip)];
        const Joint& ft = sJ[static_cast<size_t>(l.end)];
        const float fy = ft.p[1] - hp.p[1], fz = ft.p[2] - hp.p[2];
        TurnAboutX(l.hip, sJ[static_cast<size_t>(hp.parent)].rot, Angle(fy + dy, fz + dz) - Angle(fy, fz));
        continue;
      }
      FootOffset(sCycle + l.phase, &dz, &dy);
      dz *= sBlend, dy = dy * sBlend - bob - kCrouch * sLegLen * sBlend;
      const Joint& hp = sJ[static_cast<size_t>(l.hip)];
      const Joint& ft = sJ[static_cast<size_t>(l.end)];
      const float hy = hp.p[1], hz = hp.p[2];
      const float fy = ft.p[1] - hy, fz = ft.p[2] - hz;
      const float ty = fy + dy, tz = fz + dz;
      const M3 hipParent = sJ[static_cast<size_t>(hp.parent)].rot;
      if (l.knee < 0) {
        const float a = Angle(ty, tz) - Angle(fy, fz);
        TurnAboutX(l.hip, hipParent, a);
        continue;
      }
      const Joint& kn = sJ[static_cast<size_t>(l.knee)];
      const float ky = kn.p[1] - hy, kz = kn.p[2] - hz;
      const float l1 = std::sqrt(ky * ky + kz * kz), l2 = std::sqrt((fy - ky) * (fy - ky) + (fz - kz) * (fz - kz));
      if (l1 < 1e-4f || l2 < 1e-4f) continue;
      float d = std::sqrt(ty * ty + tz * tz);
      d = std::fmax(std::fabs(l1 - l2) + 1e-3f, std::fmin(l1 + l2 - 1e-3f, d));
      const float cosA = std::fmax(-1.0f, std::fmin(1.0f, (l1 * l1 + d * d - l2 * l2) / (2.0f * l1 * d)));
      const float side = l.bendSide >= 0.0f ? 1.0f : -1.0f;
      const float kAng = Angle(ty, tz) - side * std::acos(cosA);
      const float nky = l1 * std::cos(kAng), nkz = l1 * std::sin(kAng);
      const float a1 = std::remainder(kAng - Angle(ky, kz), 6.2831853f);
      const float a2 = std::remainder(Angle(ty - nky, tz - nkz) - Angle(fy - ky, fz - kz) - a1, 6.2831853f);
      TurnAboutX(l.hip, hipParent, a1);
      const M3 kneeParent = Mul(RotX(a1), sJ[static_cast<size_t>(kn.parent)].rot);
      TurnAboutX(l.knee, kneeParent, a2);
    }
    for (RigJoint& r : sRig) {
      std::memcpy(r.wrote, sJ[static_cast<size_t>(r.index)].j->rotate, sizeof(r.wrote));
      r.haveWrote = true;
    }
    LogFeet(model);
  }

  void LogFeet(_GSmodel* model) {
    static const bool legLog = [] { const char* e = std::getenv("XD_FOLLOWER_LEG_LOG"); return e != nullptr && e[0] == '1'; }();
    if (legLog) {
      Refresh();
      const ModelHead* mh = reinterpret_cast<const ModelHead*>(model);
      const float cy = std::cos(mh->rotation[1]), sy = std::sin(mh->rotation[1]), sc = mh->scale[0];
      std::fprintf(stderr, "[follower legs] body %.2f %.2f cycle %.3f blend %.2f run %.2f step %.2f duty %.2f", mh->position[0], mh->position[2], sCycle, sBlend, sRun, sStride, sDuty);
      for (const Leg& l : sLegs) {
        const float* e = sJ[static_cast<size_t>(l.end)].p;
        const float wx = mh->position[0] + sc * (cy * e[0] + sy * e[2]), wz = mh->position[2] + sc * (-sy * e[0] + cy * e[2]);
        const float u = sCycle + l.phase - std::floor(sCycle + l.phase);
        std::fprintf(stderr, " | %c%c %s x %.2f z %.2f y %.2f", l.front ? 'F' : 'B', l.left ? 'L' : 'R', u < sDuty ? "down" : "up  ", wx, wz, mh->position[1] + sc * e[1]);
      }
      std::fprintf(stderr, "\n");
    }
  }

  struct FadeJoint {
    LegJObj* j;
    float snapQ[4], snapT[3], snapS[3];
    float pre[10], wrote[10];
    bool have;
  };
  std::vector<FadeJoint> sFade;
  int sFadeLeft = 0, sFadeLen = 0;
  bool sFadeRestore = false;
  void Pack(const LegJObj* j, float* v) { std::memcpy(v, j->rotate, 16), std::memcpy(v + 4, j->translate, 12), std::memcpy(v + 7, j->scale, 12); }
  void Unpack(LegJObj* j, const float* v) { std::memcpy(j->rotate, v, 16), std::memcpy(j->translate, v + 4, 12), std::memcpy(j->scale, v + 7, 12); }
  void FadeStart(LegJObj* root, int frames) {
    sFade.clear();
    std::vector<LegJObj*> stack;
    for (LegJObj* c = root->child; c != nullptr; c = c->next) stack.push_back(c);
    while (!stack.empty() && sFade.size() < 400) {
      LegJObj* j = stack.back();
      stack.pop_back();
      FadeJoint f{};
      f.j = j;
      ToQuat(LocalRot(j), f.snapQ);
      std::memcpy(f.snapT, j->translate, 12), std::memcpy(f.snapS, j->scale, 12);
      sFade.push_back(f);
      for (LegJObj* c = j->child; c != nullptr; c = c->next) stack.push_back(c);
    }
    sFadeLeft = sFadeLen = frames;
    sFadeRestore = false;
  }
  void FadeBefore() {
    if (sFadeLeft <= 0 && !sFadeRestore) return;
    for (FadeJoint& f : sFade) {
      if (!f.have) continue;
      float now[10];
      Pack(f.j, now);
      if (std::memcmp(now, f.wrote, sizeof(now)) == 0) Unpack(f.j, f.pre), MarkDirty(f.j);
    }
    if (sFadeLeft <= 0) sFadeRestore = false, sFade.clear();
  }
  void FadeAfter() {
    if (sFadeLeft <= 0) return;
    const float x = 1.0f - static_cast<float>(sFadeLeft) / static_cast<float>(sFadeLen + 1);
    const float w = x * x * (3.0f - 2.0f * x);
    for (FadeJoint& f : sFade) {
      LegJObj* j = f.j;
      Pack(j, f.pre);
      float q[4];
      ToQuat(LocalRot(j), q);
      float dot = 0.0f;
      for (int k = 0; k < 4; k++) dot += q[k] * f.snapQ[k];
      const float sg = dot < 0.0f ? -1.0f : 1.0f;
      float b[4], n = 0.0f;
      for (int k = 0; k < 4; k++) b[k] = f.snapQ[k] * sg * (1.0f - w) + q[k] * w, n += b[k] * b[k];
      n = n > 1e-12f ? 1.0f / std::sqrt(n) : 1.0f;
      for (float& v : b) v *= n;
      if (j->flags & kQuat) std::memcpy(j->rotate, b, 16);
      else ToEuler(FromQuat(b), &j->rotate[0], &j->rotate[1], &j->rotate[2]);
      for (int k = 0; k < 3; k++) j->translate[k] = f.snapT[k] + (j->translate[k] - f.snapT[k]) * w, j->scale[k] = f.snapS[k] + (j->scale[k] - f.snapS[k]) * w;
      Pack(j, f.wrote);
      f.have = true;
      MarkDirty(j);
    }
    if (--sFadeLeft <= 0) sFadeRestore = true;
  }
  float StepFrame(float walkedModel, float blend, float scale) {
    sBlend = blend;
    sWalked = walkedModel;
    if (sKind == 0) return 0.0f;
    const float v = walkedModel / std::fmax(sLegLen, 1e-3f);
    sRun += (std::fmax(0.0f, std::fmin(1.0f, (v - 0.12f) / 0.15f)) - sRun) * 0.1f;
    sDuty = 0.6f - 0.22f * sRun;
    sStride = std::fmin((0.7f + 0.4f * sRun) * sLegLen, sMaxStride);
    sLift = (0.2f + 0.1f * sRun) * sLegLen;
    const float cycleLen = sStride / sDuty * std::fmax(blend, 0.33f);
    const float legDrawn = std::fmax(sLegLen * scale, 0.1f);
    const float maxRate = std::fmin(0.25f, std::fmax(0.125f, 0.125f * std::sqrt(6.0f / legDrawn)));
    if (cycleLen > 1e-4f) sCycle += std::fmin(walkedModel / cycleLen, maxRate);
    sCycle -= std::floor(sCycle);
    return BodyBob() * sBlend;
  }
};
}

namespace {
using xd::puppet::legs::Rig;
constexpr int kMaxRigs = 16;
Rig* sRigs[kMaxRigs] = {};
#ifdef XD_MODEL_AFTER_ANIM
void (*sAlso)(_GSmodel*) = nullptr;
void Hook(_GSmodel* model) {
  if (model == nullptr) return;
  if (sAlso != nullptr) sAlso(model);
  for (Rig* r : sRigs) {
    if (r == nullptr || r->sTarget != model) continue;
    if (GSfloorGetCurrent() != r->sFloor || reinterpret_cast<ModelHead*>(model)->jobj != r->sRoot) {
      std::fprintf(stderr, "[legs] species %d: its model went with its room: let go\n", r->sSpecies);
      xd::puppet::legs::Detach(r);
      return;
    }
    r->FadeBefore();
    r->Apply(model);
    r->FadeAfter();
    return;
  }
}
#endif
void Register(Rig* r, bool on) {
  int freeAt = -1;
  for (int i = 0; i < kMaxRigs; i++) {
    if (sRigs[i] == r) {
      if (!on) sRigs[i] = nullptr;
      freeAt = -2;
      break;
    }
    if (sRigs[i] == nullptr && freeAt == -1) freeAt = i;
  }
  if (on && freeAt >= 0) sRigs[freeAt] = r;
  else if (on && freeAt == -1) std::fprintf(stderr, "[legs] more than %d models with legs at once: this one walks without\n", kMaxRigs);
#ifdef XD_MODEL_AFTER_ANIM
  bool any = false;
  for (Rig* x : sRigs) any = any || x != nullptr;
  any = any || sAlso != nullptr;
  if (any) PortXD_ModelAfterAnim = &Hook;
  else if (PortXD_ModelAfterAnim == &Hook) PortXD_ModelAfterAnim = nullptr;
#endif
}
}

namespace xd::puppet::legs {
void SetAlsoHook(void (*hook)(_GSmodel*)) {
#ifdef XD_MODEL_AFTER_ANIM
  sAlso = hook;
  Register(nullptr, false);
#else
  (void)hook;
#endif
}
Rig* Create() { return new Rig(); }
void Destroy(Rig* r) {
  if (r == nullptr) return;
  Detach(r);
  delete r;
}
void Attach(Rig* r, _GSmodel* model, int species, int national, bool upright, bool measureOnly) {
#ifdef XD_MODEL_AFTER_ANIM
  if (r == nullptr || r->LegsOff()) return;
  r->sMeasureOnly = measureOnly;
  r->sTarget = model, r->sSpecies = species, r->sNational = national, r->sUprightHint = upright;
  r->sFloor = GSfloorGetCurrent(), r->sRoot = model != nullptr ? reinterpret_cast<ModelHead*>(model)->jobj : nullptr;
  r->sBuilt = false, r->sKind = 0, r->sCycle = 0.0f, r->sBlend = 0.0f, r->sMotionLen = 0.0f;
  for (int s = 0; s < 2; s++) {
    r->sGroundBack[s] = r->sGroundFrames[s] = 0.0f, r->sGroundSamples[s] = 0;
    for (float& y : r->sLowest[s]) y = 1e9f;
  }
  for (bool& w : r->sWasPlanted) w = false;
  r->sJ.clear(), r->sLegs.clear(), r->sRig.clear(), r->sFade.clear(), r->sFadeLeft = 0, r->sFadeRestore = false;
  Register(r, true);
#else
  (void)r, (void)model, (void)species, (void)national, (void)upright, (void)measureOnly;
#endif
}
void Detach(Rig* r) {
  if (r == nullptr) return;
  Register(r, false);
  r->sTarget = nullptr, r->sBuilt = false, r->sKind = 0;
  r->sJ.clear(), r->sLegs.clear(), r->sRig.clear(), r->sFade.clear(), r->sFadeLeft = 0, r->sFadeRestore = false;
}
void CrossFade(Rig* r, int frames) {
#ifdef XD_MODEL_AFTER_ANIM
  LegJObj* root = r != nullptr && r->sTarget != nullptr ? reinterpret_cast<ModelHead*>(r->sTarget)->jobj : nullptr;
  if (root != nullptr && frames > 0) r->FadeStart(root, frames);
#else
  (void)r, (void)frames;
#endif
}
int Kind(const Rig* r) { return r != nullptr && r->sTarget != nullptr && r->sBuilt && !r->sMeasureOnly ? r->sKind : 0; }
void HopPhase(Rig* r, float phase) {
  if (r != nullptr) r->sHop = phase;
}
float RootScale(_GSmodel* model) {
  const LegJObj* j = model != nullptr ? reinterpret_cast<const ModelHead*>(model)->jobj : nullptr;
  return j != nullptr && j->scale[0] > 0.01f && j->scale[0] < 100.0f ? j->scale[0] : 1.0f;
}
bool Pending(const Rig* r) { return r != nullptr && r->sTarget != nullptr && !r->sBuilt; }
void MotionPlaying(Rig* r, float frames, int slot) {
  if (r == nullptr) return;
  r->sMotionLen = frames > 0.0f ? frames : 0.0f;
  r->sSlot = slot == 1 ? 1 : 0;
  r->sPrevAnim = -1.0f;
  for (bool& w : r->sWasPlanted) w = false;
}
float PackGroundPerFrame(Rig* r, int slot) {
  const int s = slot == 1 ? 1 : 0;
  if (r == nullptr || r->sKind == 0 || r->sGroundSamples[s] < 12 || r->sGroundFrames[s] < 6.0f) return 0.0f;
  const float g = r->sGroundBack[s] / r->sGroundFrames[s];
  r->sGroundBack[s] = r->sGroundFrames[s] = 0.0f, r->sGroundSamples[s] = 0;
  return g;
}
float PackFootRatio(Rig* r, bool reset) {
  if (r == nullptr) return 0.0f;
  if (reset || r->sKind == 0) {
    r->sFootBack = r->sBodyFwd = 0.0f, r->sFootSamples = 0, r->sPrevLow = -1;
    return 0.0f;
  }
  if (r->sBodyFwd < 4.0f * r->sLegLen || r->sFootSamples < 12) return 0.0f;
  const float k = r->sFootBack / r->sBodyFwd;
  r->sFootBack = r->sBodyFwd = 0.0f, r->sFootSamples = 0;
  return k;
}
float Step(Rig* r, float walkedModel, float blend, float scale) { return r != nullptr ? r->StepFrame(walkedModel, blend, scale) : 0.0f; }
}
