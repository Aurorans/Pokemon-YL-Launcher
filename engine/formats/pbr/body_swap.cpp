#include "pbr_body_swap.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>

#include "detmath.h"
#include "pbr_hsd_read.h"
#include "pbr_hsd_write.h"
#include "pbr_model.h"

namespace pbr {
namespace swap {
namespace {

[[noreturn]] void fail(const std::string& m) { throw std::runtime_error(m); }

using M4 = std::array<double, 16>;
using V3d = std::array<double, 3>;
using M3 = std::array<double, 9>;

M4 eye() { return {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; }
M4 m44(const Mat& m) {
  M4 r{};
  for (int k = 0; k < 12; k++) r[k] = m[k];
  r[12] = r[13] = r[14] = 0.0;
  r[15] = 1.0;
  return r;
}
Mat to12(const M4& a) {
  Mat r;
  for (int k = 0; k < 12; k++) r[k] = a[k];
  return r;
}
M4 mm(const M4& a, const M4& b) {
  M4 r;
  for (int i = 0; i < 4; i++) {
    double a0 = a[i * 4], a1 = a[i * 4 + 1], a2 = a[i * 4 + 2], a3 = a[i * 4 + 3];
    for (int j = 0; j < 4; j++) r[i * 4 + j] = a0 * b[j] + a1 * b[4 + j] + a2 * b[8 + j] + a3 * b[12 + j];
  }
  return r;
}
M4 inv(const M4& a) {
  double a0 = a[0], b0 = a[1], c0 = a[2], d0 = a[4], e0 = a[5], f0 = a[6], g0 = a[8], h0 = a[9], i0 = a[10];
  double det = a0 * (e0 * i0 - f0 * h0) - b0 * (d0 * i0 - f0 * g0) + c0 * (d0 * h0 - e0 * g0);
  if (std::fabs(det) < 1e-30) fail("matrix cannot be inverted");
  double k = 1.0 / det;
  M4 r = {(e0 * i0 - f0 * h0) * k, (c0 * h0 - b0 * i0) * k, (b0 * f0 - c0 * e0) * k, 0.0,
          (f0 * g0 - d0 * i0) * k, (a0 * i0 - c0 * g0) * k, (c0 * d0 - a0 * f0) * k, 0.0,
          (d0 * h0 - e0 * g0) * k, (b0 * g0 - a0 * h0) * k, (a0 * e0 - b0 * d0) * k, 0.0,
          0.0, 0.0, 0.0, 1.0};
  double tx = a[3], ty = a[7], tz = a[11];
  r[3] = -(r[0] * tx + r[1] * ty + r[2] * tz);
  r[7] = -(r[4] * tx + r[5] * ty + r[6] * tz);
  r[11] = -(r[8] * tx + r[9] * ty + r[10] * tz);
  return r;
}
V3d col(const M4& a, int c) { return {a[c], a[4 + c], a[8 + c]}; }
V3d posv(const M4& a) { return {a[3], a[7], a[11]}; }
void set_col(M4& a, int c, const V3d& v) { a[c] = v[0]; a[4 + c] = v[1]; a[8 + c] = v[2]; }
void set_pos(M4& a, const V3d& v) { set_col(a, 3, v); }
double dot(const V3d& a, const V3d& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
double norm(const V3d& a) { return std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); }
V3d add(const V3d& a, const V3d& b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
V3d sub(const V3d& a, const V3d& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
V3d mul(const V3d& a, double s) { return {a[0] * s, a[1] * s, a[2] * s}; }
V3d cross(const V3d& a, const V3d& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
M3 rot3(const M4& W) {
  M3 R = {W[0], W[1], W[2], W[4], W[5], W[6], W[8], W[9], W[10]};
  for (int c = 0; c < 3; c++) {
    double n = std::sqrt(R[c] * R[c] + R[3 + c] * R[3 + c] + R[6 + c] * R[6 + c]);
    R[c] /= n;
    R[3 + c] /= n;
    R[6 + c] /= n;
  }
  return R;
}
M3 m3m3(const M3& a, const M3& b) {
  M3 r;
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) r[i * 3 + j] = a[i * 3] * b[j] + a[i * 3 + 1] * b[3 + j] + a[i * 3 + 2] * b[6 + j];
  return r;
}
M3 m3t(const M3& a) { return {a[0], a[3], a[6], a[1], a[4], a[7], a[2], a[5], a[8]}; }
V3d m3v(const M3& a, const V3d& v) {
  return {a[0] * v[0] + a[1] * v[1] + a[2] * v[2], a[3] * v[0] + a[4] * v[1] + a[5] * v[2], a[6] * v[0] + a[7] * v[1] + a[8] * v[2]};
}
void set3(M4& W, const M3& R) {
  W[0] = R[0]; W[1] = R[1]; W[2] = R[2];
  W[4] = R[3]; W[5] = R[4]; W[6] = R[5];
  W[8] = R[6]; W[9] = R[7]; W[10] = R[8];
}
V3d m4v(const M4& a, const V3d& v) {
  return {a[0] * v[0] + a[1] * v[1] + a[2] * v[2] + a[3], a[4] * v[0] + a[5] * v[1] + a[6] * v[2] + a[7],
          a[8] * v[0] + a[9] * v[1] + a[10] * v[2] + a[11]};
}

double py_sum3(double a, double b, double c) {
  double v[3] = {a, b, c};
  double f = 0.0, cc = 0.0;
  for (double x : v) {
    double t = f + x;
    if (std::fabs(f) >= std::fabs(x)) cc += (f - t) + x;
    else cc += (x - t) + f;
    f = t;
  }
  if (cc != 0.0 && std::isfinite(cc)) f += cc;
  return f;
}
double pmin(double a, double b) { return b < a ? b : a; }
double pmax(double a, double b) { return b > a ? b : a; }

float f32_of(const uint8_t* p) {
  uint32_t u = (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
  float f;
  memcpy(&f, &u, 4);
  return f;
}
void put_f32(uint8_t* p, double v) {
  float f = (float)v;
  if (std::isinf(f) && !std::isinf(v)) fail("float too large to pack with f format");
  uint32_t u;
  memcpy(&u, &f, 4);
  p[0] = (uint8_t)(u >> 24); p[1] = (uint8_t)(u >> 16); p[2] = (uint8_t)(u >> 8); p[3] = (uint8_t)u;
}

enum { IK_NONE = 0, IK_J1 = 1, IK_J2 = 2, IK_EFF = 3 };
int ik_kind(const Joint& j) { return (int)(((j.flags ? *j.flags : 0u) >> 21) & 3); }
struct Hint { double bl, rx; uint32_t fl; bool ok; };
Hint ik_hint(const Joint& j) {
  for (const Robj& r : j.robj)
    if (r.kind == Robj::IK) return {(double)f32_of(&r.data[0]), (double)f32_of(&r.data[4]), r.flags, true};
  return {0, 0, 0, false};
}
int ref_joint(const Joint& j, uint32_t subtype) {
  for (const Robj& r : j.robj)
    if (r.kind == Robj::JOINT && (r.flags & 0xFFFFFFFu) == subtype) return r.joint;
  return -1;
}
V3d nz(const V3d& v) {
  double k = std::sqrt(1.0 / (1e-10 + dot(v, v)));
  return {v[0] * k, v[1] * k, v[2] * k};
}

void local_srt(const Joint& joint, int idx, const Animation* anim, double frame, V3* s, V3* r, V3* p) {
  *s = joint.scale;
  *r = joint.rot;
  *p = joint.pos;
  const AnimObj* a = anim ? anim->joint(idx) : nullptr;
  if (!a) return;
  double f = pmin(frame, a->end);
  for (const Track& tr : a->tracks) {
    if (tr.keys.empty()) continue;
    double v = track_value(tr, f);
    int k = tr.kind;
    if (J_ROTX <= k && k <= J_ROTZ) (*r)[k - J_ROTX] = v;
    else if (J_TRAX <= k && k <= J_TRAZ) (*p)[k - J_TRAX] = v;
    else if (J_SCAX <= k && k <= J_SCAZ) (*s)[k - J_SCAX] = v;
  }
}

using Overrides = std::map<int, M4>;
std::vector<M4> pose_ik(const Model& model, const Animation* anim, double frame, const Overrides* locals_override = nullptr) {
  const auto& J = model.joints;
  int n = (int)J.size();
  std::vector<M4> L;
  L.reserve(n);
  for (int i = 0; i < n; i++) {
    if (locals_override && locals_override->count(i)) {
      L.push_back(locals_override->at(i));
    } else {
      V3 s, r, p;
      local_srt(J[i], i, anim, frame, &s, &r, &p);
      L.push_back(m44(mat_srt(s, r, p)));
    }
  }
  std::vector<M4> W1(n);
  for (int i = 0; i < n; i++) W1[i] = J[i].parent < 0 ? L[i] : mm(W1[J[i].parent], L[i]);
  std::vector<M4> W(n);
  std::vector<char> have(n, 0);
  std::map<int, V3d> effector_target;
  std::map<int, std::vector<int>> kids;
  for (int i = 0; i < n; i++) kids[J[i].parent].push_back(i);
  auto kid_of = [&](int p, int kind) {
    auto it = kids.find(p);
    if (it == kids.end()) return -1;
    for (int c : it->second)
      if (ik_kind(J[c]) == kind) return c;
    return -1;
  };
  auto Wor1 = [&](int t) -> const M4& { return have[t] ? W[t] : W1[t]; };
  for (int i = 0; i < n; i++) {
    const Joint& j = J[i];
    M4 P = j.parent < 0 ? eye() : W[j.parent];
    M4 M = mm(P, L[i]);
    int k = ik_kind(j);
    if (k == IK_J1) {
      Hint hint = ik_hint(j);
      if (!hint.ok) fail("TypeError: IK joint without a hint");
      double a = hint.bl;
      int j2 = kid_of(i, IK_J2);
      double b = 0.0;
      bool flip = false;
      int eff;
      if (j2 >= 0) {
        Hint h2 = ik_hint(J[j2]);
        b = h2.bl;
        flip = (h2.fl & 4) != 0;
        eff = kid_of(j2, IK_EFF);
      } else {
        eff = kid_of(i, IK_EFF);
      }
      if (eff >= 0) {
        V3d origin = posv(P);
        int tj = ref_joint(J[eff], 1);
        V3d tgt = tj >= 0 ? posv(Wor1(tj)) : posv(W1[eff]);
        effector_target[eff] = tgt;
        V3d d = sub(tgt, origin);
        double dd = dot(d, d);
        V3d zax, side;
        double f1, h, b2, hh;
        if (dd > 1e-8) {
          int pj = ref_joint(j, 3);
          V3d s5c, s50;
          if (pj >= 0) {
            V3d pw = posv(Wor1(pj));
            s5c = sub(pw, origin);
            if (hint.rx != 0.0) {
              V3d ax = nz(d);
              double c = dm::cos(hint.rx), sn = dm::sin(hint.rx);
              s5c = add(add(mul(s5c, c), mul(cross(ax, s5c), sn)), mul(ax, dot(ax, s5c) * (1 - c)));
            }
            s50 = cross(d, s5c);
            s5c = cross(s50, d);
          } else {
            V3d z = col(M, 2);
            s5c = cross(z, d);
            s50 = cross(d, s5c);
          }
          zax = nz(s50);
          side = nz(s5c);
          double a2 = a * a;
          b2 = b * b;
          hh = 0.25 * ((2 * (a2 + b2) - dd) - ((a2 - b2) * (a2 - b2)) / dd);
          if (hh < 0) hh = 0.0;
          double t = (a2 - hh) / dd;
          f1 = t * std::sqrt(1.0 / (1e-10 + t));
          h = hh * std::sqrt(1.0 / (1e-10 + hh));
        } else {
          zax = nz(col(M, 2));
          side = {0.0, 0.0, 0.0};
          f1 = 0.0;
          h = a;
          b2 = b * b;
          hh = 0.0;
        }
        if (flip) h = -h;
        V3d x = (b2 - hh) < dd ? mul(d, f1) : mul(d, -f1);
        x = nz(add(x, mul(side, h)));
        V3d y = cross(zax, x);
        M = eye();
        set_col(M, 0, x); set_col(M, 1, y); set_col(M, 2, zax); set_pos(M, origin);
      }
    } else if (k == IK_J2) {
      int eff = kid_of(i, IK_EFF);
      if (eff >= 0 && j.parent >= 0) {
        Hint hp = ik_hint(J[j.parent]);
        if (!hp.ok) fail("TypeError: IK joint without a hint");
        double bl = hp.bl;
        V3d knee = add(posv(P), mul(nz(col(P, 0)), bl));
        V3d tgt;
        auto et = effector_target.find(eff);
        if (et != effector_target.end()) {
          tgt = et->second;
        } else {
          int tj = ref_joint(J[eff], 1);
          if (tj < 0) fail("TypeError: effector without a target");
          tgt = posv(W1[tj]);
        }
        V3d x = nz(sub(tgt, knee));
        V3d z = col(P, 2);
        V3d y = nz(cross(z, x));
        V3d z2 = cross(x, y);
        M = eye();
        set_col(M, 0, x); set_col(M, 1, y); set_col(M, 2, z2); set_pos(M, knee);
      }
    } else if (k == IK_EFF) {
      if (j.parent >= 0) {
        Hint h = ik_hint(J[j.parent]);
        if (h.ok) set_pos(M, add(posv(P), mul(nz(col(P, 0)), h.bl)));
      }
    }
    W[i] = M;
    have[i] = 1;
  }
  return W;
}

struct Donor {
  int hips;
  std::array<int, 3> spine;
  std::array<int, 6> arms;
  std::array<int, 2> thighs, feet;
  std::vector<std::pair<int, std::string>> attach;
};
const std::map<std::string, Donor>& DONOR() {
  static const std::map<std::string, Donor> m = {
      {"0000", {14, {14, 18, 30}, {25, 26, 28, 38, 39, 41}, {50, 45}, {53, 48}, {}}},
      {"b0101", {16, {16, 20, 36}, {27, 28, 30, 59, 60, 62}, {75, 69}, {79, 73},
                 {{5, "wristA"}, {6, "wristA"}, {7, "wristB"}, {8, "wristB"}}}},
      {"b2101", {13, {13, 17, 33}, {24, 25, 27, 64, 65, 67}, {80, 74}, {84, 78}, {{5, "wristA"}, {6, "wristA"}, {7, "wristB"}}}},
      {"b2102", {13, {13, 17, 33}, {24, 25, 27, 64, 65, 67}, {80, 74}, {84, 78}, {{5, "wristA"}, {6, "wristA"}, {7, "wristB"}}}},
      {"2000", {14, {14, 18, 30}, {25, 26, 28, 39, 40, 42}, {51, 46}, {54, 49}, {}}},
      {"b1102", {14, {14, 18, 38}, {25, 26, 28, 69, 70, 72}, {85, 79}, {89, 83},
                 {{38, "head"}, {39, "head"}, {41, "head"}, {42, "head"}, {18, "chest"}, {21, "chest"}, {5, "wristA"}, {7, "wristB"},
                  {89, "footA"}, {91, "footA"}, {83, "footB"}, {85, "footB"}}}},
      {"b1101", {14, {14, 18, 38}, {25, 26, 28, 69, 70, 72}, {85, 79}, {89, 83},
                 {{38, "head"}, {39, "head"}, {41, "head"}, {42, "head"}, {18, "chest"}, {21, "chest"}, {5, "wristA"}, {7, "wristB"},
                  {89, "footA"}, {91, "footA"}, {83, "footB"}, {85, "footB"}}}},
      {"0100", {16, {16, 20, 36}, {27, 28, 30, 59, 60, 62}, {76, 70}, {79, 73}, {}}},
      {"1100", {14, {14, 18, 38}, {25, 26, 28, 69, 70, 72}, {86, 80}, {89, 83}, {}}},
      {"2100", {13, {13, 17, 33}, {24, 25, 27, 64, 65, 67}, {81, 75}, {84, 78}, {}}},
      {"1000", {14, {14, 18, 32}, {25, 26, 28, 41, 42, 44}, {53, 48}, {56, 51}, {}}},
  };
  return m;
}
const int DONOR_1000_HEAD = 32;

struct BodySpec {
  int hips;
  std::array<int, 3> spine;
  std::array<int, 6> arms;
  std::array<int, 2> thighs;
};
const std::vector<std::pair<std::string, BodySpec>>& BODIES() {
  static const std::vector<std::pair<std::string, BodySpec>> b = {
      {"hizuki_b1", {3, {4, 5, 6}, {13, 14, 15, 16, 17, 18}, {19, 24}}},
      {"ken_b1", {2, {16, 17, 18}, {19, 20, 21, 22, 23, 24}, {25, 30}}},
      {"agb_f_b1", {3, {4, 5, 6}, {11, 12, 13, 14, 15, 16}, {17, 22}}},
      {"agb_m_b1", {3, {4, 5, 6}, {8, 9, 10, 11, 12, 13}, {14, 19}}},
  };
  return b;
}
const std::array<int, 2> FOOT_NUMBERS = {48, 53};
const std::array<int, 2> HEAD_CHEST = {31, 30};

struct Leg { int thigh, j1, j2, j3, foot, target; };
struct Insert { int at, parent, n; };

struct Map {
  int hips = 0, leg_top = 0;
  std::map<int, int> spine, arms, thigh, foot, ankle;
};

struct Body {
  std::string name;
  int hips, head, chest, leg_top;
  std::array<int, 3> spine;
  std::array<int, 6> arms;
  std::array<int, 2> thighs;
  std::vector<Leg> legs;
  std::set<int> ik;
  std::array<int, 2> feet{}, targets{};
  std::vector<Insert> inserts;

  Body(const Model& R, const std::string& nm) : name(nm) {
    const BodySpec* spec = nullptr;
    for (auto& p : BODIES())
      if (p.first == nm) spec = &p.second;
    if (!spec) fail("KeyError: body " + nm);
    hips = spec->hips; spine = spec->spine; arms = spec->arms; thighs = spec->thighs;
    head = spine[2]; chest = spine[1];
    auto kids = [&](int p) {
      std::vector<int> v;
      for (int c = 0; c < (int)R.joints.size(); c++)
        if (R.joints[c].parent == p) v.push_back(c);
      return v;
    };
    auto first = [&](int p, int kind) {
      for (int c : kids(p))
        if (ik_kind(R.joints[c]) == kind) return c;
      fail("StopIteration: body leg chain");
    };
    for (int t : thighs) {
      int j1 = first(t, IK_J1), j2 = first(j1, IK_J2), j3 = first(j2, 3), foot = first(j2, 0);
      int target = -1;
      for (const Robj& r : R.joints[j3].robj)
        if (r.kind == Robj::JOINT) { target = r.joint; break; }
      if (target < 0) fail("StopIteration: IK target");
      legs.push_back({t, j1, j2, j3, foot, target});
    }
    for (auto& lg : legs) { ik.insert(lg.j1); ik.insert(lg.j2); ik.insert(lg.j3); }
    feet = {legs[0].foot, legs[1].foot};
    targets = {legs[0].target, legs[1].target};
    leg_top = legs[0].j1;
    if (feet[1] - feet[0] != FOOT_NUMBERS[1] - FOOT_NUMBERS[0]) fail("feet not 5 apart");
    if (head != chest + 1) fail("AssertionError: head");
    int n1 = HEAD_CHEST[1] - chest;
    int n2 = FOOT_NUMBERS[0] - (feet[0] + n1);
    if (n1 < 0 || n2 < 0) fail("AssertionError: padding");
    if (n1) inserts.push_back({spine[0], R.joints[spine[0]].parent, n1});
    if (n2) inserts.push_back({thighs[0], hips, n2});
  }
  Map mp(const std::string& mk) const {
    const Donor& m = DONOR().at(mk);
    Map r;
    r.hips = m.hips;
    for (int k = 0; k < 3; k++) r.spine[spine[k]] = m.spine[k];
    for (int k = 0; k < 6; k++) r.arms[arms[k]] = m.arms[k];
    for (int k = 0; k < 2; k++) r.thigh[thighs[k]] = m.thighs[k];
    for (int k = 0; k < 2; k++) r.foot[feet[k]] = m.feet[k];
    for (int k = 0; k < 2; k++) r.ankle[targets[k]] = m.feet[k];
    r.leg_top = m.thighs[0];
    return r;
  }
  std::map<int, int> attach(const std::string& mk, const Model* M = nullptr) const {
    std::map<std::string, int> role = {{"head", head}, {"chest", chest}, {"wristA", arms[2]}, {"wristB", arms[5]},
                                       {"footA", feet[0]}, {"footB", feet[1]}};
    std::map<int, int> out;
    const Donor& m = DONOR().at(mk);
    for (auto& p : m.attach) out[p.first] = role.at(p.second);
    if (M) {
      std::map<int, int> roles;
      roles[m.hips] = hips;
      for (int k = 0; k < 3; k++) roles[m.spine[k]] = spine[k];
      for (int k = 0; k < 6; k++) roles[m.arms[k]] = arms[k];
      for (int k = 0; k < 2; k++) roles[m.thighs[k]] = thighs[k];
      for (int k = 0; k < 2; k++) roles[m.feet[k]] = feet[k];
      for (int j = 0; j < (int)M->joints.size(); j++) {
        if (out.count(j)) continue;
        int k = j;
        while (k >= 0 && !roles.count(k)) k = M->joints[k].parent;
        out[j] = k >= 0 ? roles[k] : 0;
      }
    }
    return out;
  }
  int num(int i) const {
    int r = i;
    for (auto& in : inserts)
      if (i >= in.at) r += in.n;
    return r;
  }
};

const double kPi = 3.141592653589793;
const double LATERAL = 0.5, GROUND_TOL = 0.08, REACH_MAX = 0.995;

struct Euler { double v[3]; };
Euler closest(const std::optional<Euler>& prev, const V3& r) {
  Euler cand[2] = {{{r[0], r[1], r[2]}}, {{r[0] + kPi, kPi - r[1], r[2] + kPi}}};
  bool have = false;
  double best_d = 0;
  Euler best{};
  for (auto c : cand) {
    double d = 0;
    if (prev) {
      for (int k = 0; k < 3; k++) c.v[k] += 2 * kPi * std::nearbyint((prev->v[k] - c.v[k]) / (2 * kPi));
      double e0 = c.v[0] - prev->v[0], e1 = c.v[1] - prev->v[1], e2 = c.v[2] - prev->v[2];
      d = py_sum3(e0 * e0, e1 * e1, e2 * e2);
    }
    if (!have || d < best_d) {
      have = true;
      best_d = d;
      best = c;
    }
  }
  return best;
}

std::vector<int> simplify(const std::vector<double>& vals, double tol) {
  int n = (int)vals.size();
  std::set<int> keep = {0, n - 1};
  std::vector<std::pair<int, int>> stack = {{0, n - 1}};
  while (!stack.empty()) {
    auto [a, b] = stack.back();
    stack.pop_back();
    if (b - a < 2) continue;
    double worst = 0.0;
    int wi = -1;
    for (int i = a + 1; i < b; i++) {
      double v = vals[a] + (vals[b] - vals[a]) * (double)(i - a) / (double)(b - a);
      double e = std::fabs(vals[i] - v);
      if (e > worst) { worst = e; wi = i; }
    }
    if (worst > tol) {
      keep.insert(wi);
      stack.push_back({a, wi});
      stack.push_back({wi, b});
    }
  }
  return std::vector<int>(keep.begin(), keep.end());
}

Track make_track(int kind, const std::vector<double>& vals, double tol) {
  Track t;
  t.kind = kind;
  double mx = vals[0], mn = vals[0];
  for (double v : vals) { mx = pmax(mx, v); mn = pmin(mn, v); }
  if (mx - mn < tol) {
    t.keys = {{OP_CON, vals[0], 0.0, (long long)vals.size() - 1}, {OP_CON, vals[0], 0.0, 0}};
    return t;
  }
  std::vector<int> idx = simplify(vals, tol);
  for (size_t q = 0; q + 1 < idx.size(); q++) t.keys.push_back({OP_LIN, vals[idx[q]], 0.0, (long long)(idx[q + 1] - idx[q])});
  t.keys.push_back({OP_LIN, vals[idx.back()], 0.0, 0});
  return t;
}

struct LegR { int rt, tj, mt, ma; double reach, Lm, Lr; };

Animation retarget(const Model& R, const Model& M, const Animation& MA, const Map& mp, const std::set<int>& own_joints,
                   const std::vector<M4>& rest_L, double k_leg, const Body& body, double fz, bool hold_arms = false,
                   const std::map<int, M4>* rest_over = nullptr) {
  double end = MA.end();
  int nf = (int)std::ceil(end) + 1;
  std::vector<M4> Wm0 = pose_ik(M, nullptr, 0.0);
  if (rest_over)
    for (const auto& ro : *rest_over) Wm0[ro.first] = ro.second;
  std::vector<M4> Wr0;
  for (auto& x : R.world_static()) Wr0.push_back(m44(x));
  std::map<int, int> mapped;
  for (auto& p : mp.spine) mapped[p.first] = p.second;
  for (auto& p : mp.arms) mapped[p.first] = p.second;
  for (auto& p : mp.thigh) mapped[p.first] = p.second;
  mapped[body.hips] = mp.hips;
  std::map<int, M3> Rm0;
  for (auto& p : mapped) Rm0[p.second] = rot3(Wm0[p.second]);
  for (auto& p : mp.foot) Rm0[p.second] = rot3(Wm0[p.second]);
  std::map<int, std::vector<std::pair<V3, Euler>>> series;
  std::map<int, Euler> prev_rot;
  std::vector<LegR> legs;
  for (auto& lg : body.legs) {
    int mt = mp.thigh.at(lg.thigh), ma = mp.ankle.at(lg.target);
    double reach = ik_hint(R.joints[lg.j1]).bl + ik_hint(R.joints[lg.j2]).bl;
    double Lm = norm(sub(posv(Wm0[mt]), posv(Wm0[ma])));
    double Lr = norm(sub(posv(Wr0[lg.thigh]), posv(Wr0[lg.target])));
    legs.push_back({lg.thigh, lg.target, mt, ma, reach, Lm, Lr});
  }
  std::set<int> which = own_joints;
  which.insert(body.hips);
  for (int t : body.targets) which.insert(t);
  for (int f : body.feet) which.insert(f);
  int nj = (int)R.joints.size();
  std::map<int, M3> D0;
  for (int f = 0; f < nf; f++) {
    double t = pmin((double)f, end);
    std::vector<M4> Wm = pose_ik(M, &MA, t);
    std::map<int, M3> D;
    for (auto& p : Rm0) D[p.first] = m3m3(rot3(Wm[p.first]), m3t(p.second));
    if (hold_arms) {
      if (f == 0) D0 = D;
      int ch = mp.spine.at(body.chest);
      M3 turn = m3m3(D.at(ch), m3t(D0.at(ch)));
      for (auto& p : mp.arms) D[p.second] = m3m3(turn, D0.at(p.second));
    }
    V3d hip_d = sub(posv(Wm[mp.hips]), posv(Wm0[mp.hips]));
    std::map<int, V3d> T;
    for (auto& lg : legs) {
      V3d dm0 = sub(posv(Wm[lg.ma]), posv(Wm0[lg.ma]));
      V3d dm = {dm0[0] * LATERAL * k_leg, dm0[1] * 1.0 * k_leg, dm0[2] * 1.0 * fz};
      double lift = Wm[lg.ma][7] - Wm0[lg.ma][7];
      dm[1] = lift > GROUND_TOL ? pmax(0.0, lift - GROUND_TOL) * k_leg : 0.0;
      T[lg.tj] = add(posv(Wr0[lg.tj]), dm);
    }
    std::vector<M4> W(nj);
    std::vector<char> has(nj, 0);
    for (int i = 0; i < nj; i++) {
      const Joint& j = R.joints[i];
      M4 P;
      if (j.parent < 0) P = eye();
      else if (!has[j.parent]) continue;
      else P = W[j.parent];
      if (body.ik.count(i)) continue;
      M4 M4v = mm(P, rest_L[i]);
      auto mi = mapped.find(i);
      if (mi != mapped.end()) {
        set3(M4v, m3m3(D.at(mi->second), rot3(Wr0[i])));
        if (i == body.hips) {
          int pv = body.spine[0];
          const M4& L4 = rest_L[pv];
          V3d p4 = add(posv(Wr0[pv]), V3d{hip_d[0] * fz, hip_d[1] * k_leg, hip_d[2] * fz});
          M3 R3 = {M4v[0], M4v[1], M4v[2], M4v[4], M4v[5], M4v[6], M4v[8], M4v[9], M4v[10]};
          set_pos(M4v, sub(p4, m3v(R3, posv(L4))));
          std::map<int, V3d> tops;
          for (auto& lg : legs) tops[lg.rt] = posv(mm(M4v, rest_L[lg.rt]));
          auto need = [&](const LegR& leg, std::pair<double, double>* out) {
            double e = pmin(1.0, norm(sub(posv(Wm[leg.mt]), posv(Wm[leg.ma]))) / leg.Lm);
            double want = pmin(e * leg.Lr, leg.reach * REACH_MAX);
            V3d dx = sub(tops[leg.rt], T[leg.tj]);
            double h2 = dx[0] * dx[0] + dx[2] * dx[2];
            double v = std::sqrt(pmax(0.0, want * want - h2));
            out->first = T[leg.tj][1] + v - tops[leg.rt][1];
            double rm = leg.reach * REACH_MAX;
            out->second = T[leg.tj][1] + std::sqrt(pmax(0.0, rm * rm - h2)) - tops[leg.rt][1];
          };
          const LegR* sup = &legs[0];
          for (auto& lg : legs)
            if (T[lg.tj][1] < T[sup->tj][1]) sup = &lg;
          std::pair<double, double> r;
          need(*sup, &r);
          double hip_dy = r.first;
          for (auto& lg : legs) {
            need(lg, &r);
            hip_dy = pmin(hip_dy, r.second);
          }
          M4v[3] += 0.0;
          M4v[7] += hip_dy;
          M4v[11] += 0.0;
        }
      } else if (T.count(i)) {
        set_pos(M4v, T[i]);
      }
      W[i] = M4v;
      has[i] = 1;
    }
    Overrides loc;
    for (int i = 0; i < nj; i++) {
      if (!has[i]) continue;
      const Joint& j = R.joints[i];
      M4 P = j.parent < 0 ? eye() : W[j.parent];
      loc[i] = mm(inv(P), W[i]);
    }
    std::vector<M4> WI = pose_ik(R, nullptr, 0.0, &loc);
    for (auto& p : mp.foot) {
      int fj = p.first, mj = p.second;
      const M4& P = WI[R.joints[fj].parent];
      M4 want = mm(P, rest_L[fj]);
      set3(want, m3m3(D.at(mj), rot3(Wr0[fj])));
      loc[fj] = mm(inv(P), want);
    }
    for (int i : which) {
      auto li = loc.find(i);
      if (li == loc.end()) continue;
      V3 s, r, p;
      mat_decompose(to12(li->second), &s, &r, &p);
      auto pr = prev_rot.find(i);
      Euler e = closest(pr == prev_rot.end() ? std::nullopt : std::optional<Euler>(pr->second), r);
      prev_rot[i] = e;
      series[i].push_back({p, e});
    }
  }
  Animation an;
  for (auto& sp : series) {
    AnimObj ao;
    ao.flags = 0;
    ao.end = end;
    const double rot_tol = 0.003, pos_tol = 0.004;
    for (int k = 0; k < 3; k++) {
      std::vector<double> v;
      for (auto& x : sp.second) v.push_back(x.second.v[k]);
      ao.tracks.push_back(make_track(J_ROTX + k, v, rot_tol));
    }
    for (int k = 0; k < 3; k++) {
      std::vector<double> v;
      for (auto& x : sp.second) v.push_back(x.first[k]);
      ao.tracks.push_back(make_track(J_TRAX + k, v, pos_tol));
    }
    an.set_joint(sp.first, std::move(ao));
  }
  for (int i = 0; i < nj; i++) an.set_joint_flags(i, 0);
  return an;
}

void pad(Model& R, const std::vector<Insert>& inserts) {
  auto nw = [&](int i) {
    int r = i;
    for (auto& in : inserts)
      if (i >= in.at) r += in.n;
    return r;
  };
  std::vector<Joint> nu;
  for (int i = 0; i < (int)R.joints.size(); i++) {
    for (auto& in : inserts) {
      if (i != in.at) continue;
      for (int q = 0; q < in.n; q++) {
        Joint d;
        d.parent = nw(in.parent);
        d.flags = 0u;
        nu.push_back(d);
      }
    }
    Joint j = R.joints[i];
    j.parent = j.parent >= 0 ? nw(j.parent) : -1;
    for (Robj& r : j.robj)
      if (r.kind == Robj::JOINT) r.joint = nw(r.joint);
    nu.push_back(std::move(j));
  }
  R.joints = std::move(nu);
  R.skeleton_root = nw(R.skeleton_root);
  for (Mesh& me : R.meshes) {
    me.joint = nw(me.joint);
    if (!me.rigid)
      for (Vertex& v : me.verts)
        if (v.weights)
          for (auto& w : *v.weights) w.first = nw(w.first);
  }
  for (Animation& an : R.animations) {
    for (auto& p : an.joints) p.first = nw(p.first);
    an.joint_flags.clear();
    for (int i = 0; i < (int)R.joints.size(); i++) an.joint_flags.emplace_back(i, 0u);
  }
}

const double RADIAL = 1.08;

struct SnagOut {
  std::vector<Mesh> meshes;
  std::vector<int> mesh_mat;
  std::vector<Material> mats;
  std::vector<int> mat_img_new;
  std::vector<Image> imgs;
};

SnagOut snag_pieces(const Model& R, const Model& M, const std::vector<int>& which, const Body& body) {
  std::vector<M4> Wm0, Wr0;
  std::vector<Mat> mws = M.world_static();
  for (auto& x : mws) Wm0.push_back(m44(x));
  for (auto& x : R.world_static()) Wr0.push_back(m44(x));
  int a0 = body.arms[0], a1 = body.arms[1], a2 = body.arms[2];
  struct Arm { int rj, me_end, re_end; };
  std::map<int, Arm> arm = {{25, {a0, 26, a1}}, {26, {a1, 28, a2}}, {28, {a2, -1, -1}}, {29, {a1, 28, a2}}, {30, {a0, 26, a1}},
                            {18, {body.chest, -1, -1}}};
  auto head_box = [&](const Model& model, int hj, V3d* lo, V3d* hi) {
    bool any = false;
    for (const Mesh& me : model.meshes) {
      if (me.rigid) continue;
      for (const Vertex& v : me.verts) {
        if (v.weights && !v.weights->empty() && (*v.weights)[0].first == hj && (*v.weights)[0].second > 0.9) {
          for (int k = 0; k < 3; k++) {
            if (!any) { (*lo)[k] = v.pos[k]; (*hi)[k] = v.pos[k]; }
            else { (*lo)[k] = pmin((*lo)[k], v.pos[k]); (*hi)[k] = pmax((*hi)[k], v.pos[k]); }
          }
          any = true;
        }
      }
    }
    if (!any) fail("ValueError: no head vertices");
  };
  V3d mlo, mhi, rlo, rhi;
  head_box(M, DONOR_1000_HEAD, &mlo, &mhi);
  head_box(R, body.head, &rlo, &rhi);
  double s_head = (rhi[0] - rlo[0]) / (mhi[0] - mlo[0]);
  auto fit = [&](int mj, const V3d& p, int* rj_out) -> V3d {
    if (mj == 38 || mj == DONOR_1000_HEAD) {
      V3d c_m = {mhi[0], (mlo[1] + mhi[1]) / 2, (mlo[2] + mhi[2]) / 2};
      V3d c_r = {rhi[0], (rlo[1] + rhi[1]) / 2, (rlo[2] + rhi[2]) / 2};
      *rj_out = body.head;
      return add(c_r, mul(sub(p, c_m), s_head));
    }
    auto it = arm.find(mj);
    if (it == arm.end()) fail("KeyError: Snag Machine joint " + std::to_string(mj));
    const Arm& A = it->second;
    int base = (mj == 29) ? 26 : (mj == 30) ? 25 : mj;
    V3d o_m = posv(Wm0[base]);
    V3d o_r = posv(Wr0[A.rj]);
    M3 Am;
    if (A.me_end >= 0) {
      V3d dm = sub(posv(Wm0[A.me_end]), o_m);
      V3d dr = sub(posv(Wr0[A.re_end]), o_r);
      double f = norm(dr) / norm(dm);
      double nm = norm(dm);
      V3d a = {dm[0] / nm, dm[1] / nm, dm[2] / nm};
      for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) Am[r * 3 + c] = (r == c ? RADIAL : 0.0) + (f - RADIAL) * (a[r] * a[c]);
    } else {
      for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) Am[r * 3 + c] = r == c ? RADIAL : 0.0;
    }
    *rj_out = A.rj;
    return add(o_r, m3v(Am, sub(p, o_m)));
  };
  SnagOut out;
  std::map<int, int> mats, imgs;
  for (int k : which) {
    Mesh me = M.meshes.at(k);
    std::vector<Vertex> nv;
    for (const Vertex& v : me.verts) {
      V3d p;
      Weights ws;
      std::optional<V3> nrm;
      if (me.rigid) {
        M4 wm = m44(mws[me.joint]);
        V3d wp = m4v(wm, {v.pos[0], v.pos[1], v.pos[2]});
        int rj;
        p = fit(me.joint, wp, &rj);
        ws = {{rj, 1.0}};
        if (v.nrm) {
          V3d n3 = m3v(rot3(wm), {(*v.nrm)[0], (*v.nrm)[1], (*v.nrm)[2]});
          nrm = V3{n3[0], n3[1], n3[2]};
        }
      } else {
        V3d acc = {0.0, 0.0, 0.0};
        std::vector<std::pair<int, double>> wsd;
        if (!v.weights) fail("TypeError: vertex without weights");
        for (auto& w : *v.weights) {
          int rj;
          V3d p1 = fit(w.first, {v.pos[0], v.pos[1], v.pos[2]}, &rj);
          acc = add(acc, mul(p1, w.second));
          bool found = false;
          for (auto& q : wsd)
            if (q.first == rj) { q.second = q.second + w.second; found = true; }
          if (!found) wsd.emplace_back(rj, 0 + w.second);
        }
        p = acc;
        std::stable_sort(wsd.begin(), wsd.end(), [](const std::pair<int, double>& x, const std::pair<int, double>& y) { return -x.second < -y.second; });
        ws = wsd;
        nrm = v.nrm;
      }
      Vertex o = v;
      o.pos = {p[0], p[1], p[2]};
      o.nrm = nrm;
      o.weights = ws;
      nv.push_back(o);
    }
    me.verts = std::move(nv);
    me.rigid = false;
    me.joint = R.skeleton_root;
    if (!me.material) fail("material None");
    int mk = *me.material;
    if (!mats.count(mk)) {
      Material ma = M.materials.at(mk);
      for (Texture& t : ma.textures) {
        if (t.image) {
          int oi = *t.image;
          if (!imgs.count(oi)) {
            imgs[oi] = (int)out.imgs.size();
            out.imgs.push_back(M.images.at(oi));
          }
          t.image = -1 - imgs[oi];
        }
      }
      mats[mk] = (int)out.mats.size();
      out.mats.push_back(ma);
    }
    out.mesh_mat.push_back(mats[mk]);
    out.meshes.push_back(std::move(me));
  }
  return out;
}

void scale_model(Model& R, double s) {
  for (Joint& j : R.joints) {
    j.pos = {j.pos[0] * s, j.pos[1] * s, j.pos[2] * s};
    if (j.inv_bind && !j.inv_bind->empty()) {
      auto& ib = *j.inv_bind;
      ib[3] *= s; ib[7] *= s; ib[11] *= s;
    }
    for (Robj& r : j.robj)
      if (r.kind == Robj::IK) put_f32(&r.data[0], (double)f32_of(&r.data[0]) * s);
  }
  for (Mesh& me : R.meshes)
    for (Vertex& v : me.verts) v.pos = {v.pos[0] * s, v.pos[1] * s, v.pos[2] * s};
  for (Animation& a : R.animations)
    for (auto& jp : a.joints)
      for (Track& t : jp.second.tracks)
        if (5 <= t.kind && t.kind <= 7) {
          for (Key& k : t.keys) { k.value = k.value * s; k.slope = k.slope * s; }
          t.src_format.reset();
        }
}

const std::vector<int> SNAG_FULL = {1, 2, 3, 4, 5, 8, 9}, SNAG_ARM = {1, 2, 3, 8, 9};
enum Snag { SNAG_NONE = 0, SNAG_ON = 1, SNAG_ARMONLY = 2 };

std::vector<uint8_t> finish(Model R, const Model& M, const std::vector<Animation>& anims, Snag snag, std::optional<double> scale,
                            const Body& body, int* njoints = nullptr) {
  R.animations = anims;
  if (snag) {
    SnagOut sp = snag_pieces(R, M, snag == SNAG_ARMONLY ? SNAG_ARM : SNAG_FULL, body);
    int base_m = (int)R.materials.size(), base_i = (int)R.images.size();
    for (Material& ma : sp.mats)
      for (Texture& t : ma.textures)
        if (t.image && *t.image < 0) t.image = base_i + (-1 - *t.image);
    for (size_t q = 0; q < sp.meshes.size(); q++) sp.meshes[q].material = base_m + sp.mesh_mat[q];
    for (auto& ma : sp.mats) R.materials.push_back(ma);
    for (auto& im : sp.imgs) R.images.push_back(im);
    std::set<int> used;
    for (auto& me : sp.meshes)
      for (auto& v : me.verts)
        if (v.weights)
          for (auto& w : *v.weights) used.insert(w.first);
    for (auto& me : sp.meshes) R.meshes.push_back(std::move(me));
    for (int j : used) {
      if (!R.joints[j].inv_bind || R.joints[j].inv_bind->empty()) {
        Mat iv = mat_inv(R.world_static()[j]);
        R.joints[j].inv_bind = std::vector<double>(iv.begin(), iv.end());
      }
    }
    R.joints[0].flags = *R.joints[0].flags | (*M.joints[0].flags & 0xF0000000u);
    R.joints[1].flags = *R.joints[1].flags | (*M.joints[1].flags & 0xF0000000u);
  }
  if (scale) scale_model(R, *scale);
  pad(R, body.inserts);
  if (snag) {
    uint32_t add = M.joints.size() > 58 ? (*M.joints[58].flags & 0x1C000000u) : 0u;
    R.joints[R.skeleton_root].flags = *R.joints[R.skeleton_root].flags | add;
  }
  R.prune_material_trees = true;
  for (Animation& a : R.animations) {
    a.materials.clear();
    a.has_material_tree = false;
    a.bounds.reset();
    a.joint_flags.clear();
    for (int i = 0; i < (int)R.joints.size(); i++) a.joint_flags.emplace_back(i, 0u);
  }
  R.bound_head.reset();
  if (njoints) *njoints = (int)R.joints.size();
  return hsd_write_archive(R);
}

struct BJob {
  const std::vector<uint8_t>* pkx;
  std::string key;
  bool snag;
  bool aura_arms;
  std::vector<uint8_t> out;
};
const int AURA_SLOT = 63;

std::vector<uint8_t> build_own(const std::vector<uint8_t>& body_file, const std::string& body_name, const std::vector<uint8_t>& mich_file,
                               const std::string& mkey, Snag snag, const std::vector<uint8_t>* snag_from, std::optional<double> scale,
                               std::vector<BJob>* battles, std::string* log, const std::vector<uint8_t>* rest_file = nullptr,
                               const std::string& rest_key = std::string()) {
  Model R = hsd_read_archive(body_file, true, true).model;
  Body body(R, body_name);
  Map mp = body.mp(mkey);
  ReadResult rm = hsd_read_archive(mich_file, snag && !snag_from, true);
  Model& M = rm.model;
  Model S;
  if (snag_from) S = hsd_read_archive(*snag_from, true, true).model;
  const Model& Sref = snag_from ? S : M;
  const std::vector<uint32_t>& ptrs = rm.anim_ptrs;
  std::vector<M4> Wr0;
  for (auto& x : R.world_static()) Wr0.push_back(m44(x));
  std::vector<M4> rest_L;
  for (int i = 0; i < (int)R.joints.size(); i++)
    rest_L.push_back(R.joints[i].parent < 0 ? Wr0[i] : mm(inv(Wr0[R.joints[i].parent]), Wr0[i]));
  std::vector<Mat> Wm0 = M.world_static();
  std::map<int, M4> rest_over;
  double k_leg_rest = Wm0[mp.leg_top][7];
  if (rest_file) {
    Model T = hsd_read_archive(*rest_file, false, true).model;
    Map tmp = body.mp(rest_key);
    std::vector<M4> Wt = pose_ik(T, nullptr, 0.0);
    rest_over[mp.hips] = Wt[tmp.hips];
    for (auto& p : mp.spine) rest_over[p.second] = Wt[tmp.spine.at(p.first)];
    for (auto& p : mp.arms) rest_over[p.second] = Wt[tmp.arms.at(p.first)];
    for (auto& p : mp.thigh) rest_over[p.second] = Wt[tmp.thigh.at(p.first)];
    for (auto& p : mp.foot) rest_over[p.second] = Wt[tmp.foot.at(p.first)];
    for (auto& p : mp.ankle) rest_over[p.second] = Wt[tmp.ankle.at(p.first)];
    k_leg_rest = T.world_static()[tmp.leg_top][7];
  }
  double k_leg = Wr0[body.leg_top][7] / k_leg_rest;
  double fz = 1.0 / (scale ? *scale : 1.0);
  std::set<int> own_joints;
  for (auto& a : R.animations)
    for (auto& p : a.joints) own_joints.insert(p.first);
  std::map<long long, int> first;
  std::vector<Animation> anims;
  Animation empty;
  std::string retargeted;
  for (int s = 0; s < (int)M.animations.size(); s++) {
    long long p = s < (int)ptrs.size() ? (long long)ptrs[s] : -1;
    const Animation& ma = M.animations[s];
    if (ma.joints.empty()) {
      anims.push_back(empty);
      continue;
    }
    auto fi = first.find(p);
    if (fi != first.end()) {
      anims.push_back(anims[fi->second]);
      continue;
    }
    first[p] = s;
    anims.push_back(retarget(R, M, ma, mp, own_joints, rest_L, k_leg, body, fz, false, rest_file ? &rest_over : nullptr));
    char b[32];
    snprintf(b, sizeof b, "%s(%d, %d)", retargeted.empty() ? "" : ", ", s, (int)std::nearbyint(ma.end()));
    retargeted += b;
  }
  int nj = 0;
  std::vector<uint8_t> data = finish(R, Sref, anims, snag, scale, body, &nj);
  if (log) *log += "written " + std::to_string(data.size()) + " bytes, " + std::to_string(nj) + " joints, retargeted [" + retargeted + "]\n";
  std::vector<BJob> none;
  for (BJob& job : battles ? *battles : none) {
    Pkx pk = Pkx::parse(*job.pkx);
    ReadResult rb = hsd_read_archive(pk.archive, false, true);
    Model& B = rb.model;
    Map bm = body.mp(job.key);
    std::vector<Mat> Wb0 = B.world_static();
    double kb = Wr0[body.leg_top][7] / Wb0[bm.leg_top][7];
    std::vector<Animation> banims;
    std::map<long long, int> bfirst;
    for (int s = 0; s < (int)B.animations.size(); s++) {
      const Animation& ba = B.animations[s];
      if (ba.joints.empty()) {
        banims.push_back(empty);
        continue;
      }
      long long q = s < (int)rb.anim_ptrs.size() ? (long long)rb.anim_ptrs[s] : -1;
      auto fi = bfirst.find(q);
      if (fi != bfirst.end()) {
        banims.push_back(banims[fi->second]);
        continue;
      }
      bfirst[q] = s;
      bool hold = job.aura_arms && (job.key == "b1102" || job.key == "b2102") && s == AURA_SLOT;
      banims.push_back(retarget(R, B, ba, bm, own_joints, rest_L, kb, body, fz, hold));
    }
    std::vector<uint8_t> bdata = finish(R, Sref, banims, job.snag ? snag : SNAG_NONE, scale, body);
    pk.set_head_joint(body.num(body.head));
    std::map<int, int> jmap = body.attach(job.key, &B);
    for (size_t sct = 0; sct < pk.sections.size(); sct++) {
      std::vector<int> js = pk.section_joints(sct);
      for (int& jv : js)
        if (jv > 0) {
          auto it = jmap.find(jv);
          jv = body.num(it == jmap.end() ? 0 : it->second);
        }
      pk.set_section_joints(sct, js);
    }
    pk.archive = bdata;
    job.out = pk.build();
  }
  return data;
}

const int N_BATTLE_SLOTS = 155;

std::vector<std::pair<int, int>> sec_motions(const Pkx& pk, size_t s) {
  int n = 0;
  std::vector<std::pair<int, int>> pairs = pk.section_motions(s, &n);
  pairs.resize((size_t)std::max(0, std::min(n, 8)));
  return pairs;
}

void remap_sections(Pkx& out, const std::map<int, int>& places) {
  for (size_t sct = 0; sct < out.sections.size(); sct++) {
    std::vector<int> js = out.section_joints(sct);
    for (size_t k = 0; k < js.size(); k++)
      if (js[k] > 0) {
        auto it = places.find((int)k);
        js[k] = it == places.end() ? 0 : it->second;
      }
    out.set_section_joints(sct, js);
  }
}

uint32_t be32(const std::vector<uint8_t>& b, size_t o) {
  if (o + 4 > b.size()) fail("archive too short");
  return (uint32_t)b[o] << 24 | (uint32_t)b[o + 1] << 16 | (uint32_t)b[o + 2] << 8 | b[o + 3];
}
void put_be32(std::vector<uint8_t>& b, size_t o, uint32_t v) {
  b[o] = (uint8_t)(v >> 24); b[o + 1] = (uint8_t)(v >> 16); b[o + 2] = (uint8_t)(v >> 8); b[o + 3] = (uint8_t)v;
}

uint32_t joint_anim_table(const std::vector<uint8_t>& a) {
  uint32_t ds = be32(a, 4), nr = be32(a, 8), npub = be32(a, 12), next_ = be32(a, 16);
  size_t o = 0x20 + (size_t)ds + (size_t)nr * 4, strs = o + ((size_t)npub + next_) * 8;
  long long scene = -1;
  for (uint32_t i = 0; i < npub; i++) {
    size_t nm = strs + be32(a, o + (size_t)i * 8 + 4);
    if (nm < a.size() && std::strcmp((const char*)&a[nm], "scene_data") == 0) scene = be32(a, o + (size_t)i * 8);
  }
  if (scene < 0) fail("archive has no scene_data");
  uint32_t ms = be32(a, 0x20 + be32(a, 0x20 + (size_t)scene));
  return be32(a, 0x20 + (size_t)ms + 4);
}

float tree_end(std::vector<uint8_t>& a, uint32_t node, float to, int depth = 0) {
  float e = 0.0f;
  while (node) {
    if (depth > 200) fail("animation tree too deep");
    uint32_t ao = be32(a, 0x20 + (size_t)node + 8);
    if (ao) {
      uint32_t bits = be32(a, 0x20 + (size_t)ao + 4);
      float f;
      std::memcpy(&f, &bits, 4);
      if (to > f) {
        f = to;
        std::memcpy(&bits, &f, 4);
        put_be32(a, 0x20 + (size_t)ao + 4, bits);
      }
      e = std::max(e, f);
    }
    e = std::max(e, tree_end(a, be32(a, 0x20 + (size_t)node), to, depth + 1));
    node = be32(a, 0x20 + (size_t)node + 4);
  }
  return e;
}

double donor_slot_length(const std::vector<uint8_t>& donor_archive, int slot) {
  std::vector<uint8_t> a = donor_archive;
  uint32_t aj = joint_anim_table(a);
  if (!aj) return 0.0;
  return tree_end(a, be32(a, 0x20 + (size_t)aj + 4 * (size_t)slot), 0.0f);
}

std::vector<uint8_t> own_aura(const std::vector<uint8_t>& own, const std::vector<uint8_t>& mich) {
  Pkx pk = Pkx::parse(own), pm = Pkx::parse(mich);
  std::vector<uint8_t> a = pk.archive;
  uint32_t ds = be32(a, 4), nr = be32(a, 8), npub = be32(a, 12), next_ = be32(a, 16);
  size_t o = 0x20 + (size_t)ds + (size_t)nr * 4, strs = o + ((size_t)npub + next_) * 8;
  long long scene = -1;
  for (uint32_t i = 0; i < npub; i++) {
    size_t nm = strs + be32(a, o + (size_t)i * 8 + 4);
    if (nm < a.size() && std::strcmp((const char*)&a[nm], "scene_data") == 0) scene = be32(a, o + (size_t)i * 8);
  }
  if (scene < 0) fail("archive has no scene_data");
  auto u = [&](size_t off) { return be32(a, 0x20 + off); };
  uint32_t ms = u(u((size_t)scene));
  std::vector<uint32_t> tables;
  for (uint32_t t : {u(ms + 4), u(ms + 8)})
    if (t) tables.push_back(t);
  std::set<int> named;
  for (size_t k = 0; k < pk.sections.size(); k++)
    for (auto& pr : sec_motions(pk, k)) named.insert(pr.second);
  int wait = sec_motions(pk, 0).at(0).second;
  double need = 0.0;
  for (size_t k = 0; k < pm.sections.size(); k++)
    for (auto& pr : sec_motions(pm, k))
      if (!named.count(pr.second)) {
        for (uint32_t t : tables) put_be32(a, 0x20 + t + 4 * (size_t)pr.second, u(t + 4 * (size_t)wait));
        need = std::max(need, donor_slot_length(pm.archive, pr.second));
      }
  if (need > 0.0) {
    uint32_t aj = joint_anim_table(a);
    if (aj) tree_end(a, be32(a, 0x20 + (size_t)aj + 4 * (size_t)wait), (float)need);
  }
  std::map<int, int> places;
  std::vector<int> js0 = pk.section_joints(0);
  for (size_t k = 0; k < js0.size(); k++)
    if (js0[k] > 0) places[(int)k] = js0[k];
  Pkx out = pm;
  out.header = pk.header;
  remap_sections(out, places);
  out.archive = a;
  out.particles = pm.particles;
  return out.build();
}

std::vector<uint8_t> trainer_battle(const std::vector<uint8_t>& trainer, const std::vector<uint8_t>& mich, const std::vector<uint8_t>& head,
                                    const std::map<int, int>& places) {
  Pkx tk = Pkx::parse(trainer), pm = Pkx::parse(mich), ph = Pkx::parse(head);
  std::map<int, int> slots = {{0, 0}, {1, 0}};
  int wait = sec_motions(tk, 0).at(0).second;
  for (size_t k = 0; k < pm.sections.size(); k++) {
    std::vector<std::pair<int, int>> own;
    if (k < tk.sections.size()) own = sec_motions(tk, k);
    std::vector<std::pair<int, int>> mine = sec_motions(pm, k);
    for (size_t i = 0; i < mine.size(); i++) {
      int s = mine[i].second;
      if (slots.count(s)) continue;
      slots[s] = i < own.size() ? own[i].second : !own.empty() ? own[0].second : wait;
    }
  }
  Model R = hsd_read_archive(tk.archive, true, true).model;
  std::vector<Animation> anims = R.animations;
  Animation empty;
  R.animations.clear();
  for (int s = 0; s < N_BATTLE_SLOTS; s++) {
    auto it = slots.find(s);
    Animation an = it != slots.end() ? anims.at(it->second) : empty;
    if (it != slots.end() && s >= 2) {
      double want = donor_slot_length(pm.archive, s);
      for (auto& j : an.joints) j.second.end = std::max(j.second.end, want);
    }
    R.animations.push_back(std::move(an));
  }
  R.prune_material_trees = true;
  for (Animation& a : R.animations) {
    a.materials.clear();
    a.has_material_tree = false;
    a.bounds.reset();
  }
  R.bound_head.reset();
  std::vector<uint8_t> data = hsd_write_archive(R);
  Pkx out = pm;
  out.header = ph.header;
  out.set_head_joint(tk.head_joint());
  remap_sections(out, places);
  out.archive = data;
  out.particles = pm.particles;
  return out.build();
}

}

namespace {
struct DetMath {
  double (*s)(double) = mat_rot_sin, (*c)(double) = mat_rot_cos, (*as)(double) = mat_dec_asin;
  double (*at)(double, double) = mat_dec_atan2;
  DetMath() {
    mat_rot_sin = [](double x) { return dm::sin(x); };
    mat_rot_cos = [](double x) { return dm::cos(x); };
    mat_dec_asin = [](double x) { return dm::asin(x); };
    mat_dec_atan2 = [](double y, double x) { return dm::atan2(y, x); };
  }
  ~DetMath() { mat_rot_sin = s, mat_rot_cos = c, mat_dec_asin = as, mat_dec_atan2 = at; }
};
}

RetargetResult retarget_model(const Bytes& body, const std::string& body_name, const Bytes& donor, const std::string& donor_key, Attach attach,
                              const Bytes* attach_from, const std::string& scale_text, std::vector<BattleJob>* jobs, const Bytes* rest_from,
                              const std::string& rest_key) {
  DetMath detMath;
  const Snag snag = attach == Attach::Full ? SNAG_ON : attach == Attach::ArmOnly ? SNAG_ARMONLY : SNAG_NONE;
  const double scale = strtod(scale_text.c_str(), nullptr);
  std::vector<BJob> mine;
  if (jobs)
    for (const BattleJob& j : *jobs) mine.push_back({j.pkx, j.key, j.attach, j.hold_arms, {}});
  RetargetResult r;
  r.model = build_own(body, body_name, donor, donor_key, snag, attach_from, scale, jobs ? &mine : nullptr, &r.log, rest_from, rest_key);
  if (jobs)
    for (size_t k = 0; k < mine.size(); k++) (*jobs)[k].out = std::move(mine[k].out);
  return r;
}

Bytes battle_from_own(const Bytes& own, const Bytes& donor, const Bytes& extra, const std::map<int, int>& places) {
  DetMath detMath;
  return trainer_battle(own, donor, extra, places);
}

Bytes battle_aura(const Bytes& own, const Bytes& donor) {
  DetMath detMath;
  return own_aura(own, donor);
}

std::vector<long long> part_map(const Bytes& body, const std::string& body_name, const Bytes& donor, const std::string& donor_key) {
  DetMath detMath;
  Model Rb = hsd_read_archive(body, false, true).model;
  Body B(Rb, body_name);
  Model M = hsd_read_archive(donor, false, true).model;
  std::map<int, int> mp = B.attach(donor_key, &M);
  std::vector<long long> v;
  for (int q = 0; q < (int)M.joints.size(); q++) v.push_back(B.num(mp.at(q)));
  return v;
}

}
}
