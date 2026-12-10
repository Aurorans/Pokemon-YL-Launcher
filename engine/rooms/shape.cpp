#include "room_shape.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>

namespace engine::rooms {

namespace {

constexpr float kPi = 3.14159265358979f;

struct Mat { float m[3][4]; };
Mat Identity() { Mat r{}; r.m[0][0] = r.m[1][1] = r.m[2][2] = 1; return r; }
Mat Mul(const Mat& a, const Mat& b) {
  Mat r{};
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 4; j++) r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] + (j == 3 ? a.m[i][3] : 0.f);
  }
  return r;
}
Mat Local(const JointInfo& j) {
  const float cx = std::cos(j.rot[0]), sx = std::sin(j.rot[0]), cy = std::cos(j.rot[1]), sy = std::sin(j.rot[1]), cz = std::cos(j.rot[2]), sz = std::sin(j.rot[2]);
  Mat r{};
  r.m[0][0] = cz * cy, r.m[0][1] = cz * sy * sx - sz * cx, r.m[0][2] = cz * sy * cx + sz * sx;
  r.m[1][0] = sz * cy, r.m[1][1] = sz * sy * sx + cz * cx, r.m[1][2] = sz * sy * cx - cz * sx;
  r.m[2][0] = -sy, r.m[2][1] = cy * sx, r.m[2][2] = cy * cx;
  for (int i = 0; i < 3; i++) r.m[i][0] *= j.scale[0], r.m[i][1] *= j.scale[1], r.m[i][2] *= j.scale[2];
  r.m[0][3] = j.trans[0], r.m[1][3] = j.trans[1], r.m[2][3] = j.trans[2];
  return r;
}
Mat World(const ModelInfo& m, int j) {
  Mat w = Identity();
  std::vector<int> chain;
  for (int k = j; k >= 0 && chain.size() < 256; k = m.joints[size_t(k)].parent) chain.push_back(k);
  for (auto it = chain.rbegin(); it != chain.rend(); ++it) w = Mul(w, Local(m.joints[size_t(*it)]));
  return w;
}

struct SrcVert { float p[3] = {}, uv[2] = {}; uint8_t c[4] = {255, 255, 255, 255}; };
struct SrcMesh {
  std::vector<SrcVert> verts;
  std::vector<std::array<uint32_t, 3>> tris;
  bool nrm = false, clr = false, tex = false;
  uint32_t mobj = 0, pobjFlags = 0, jointFlags = 0, renderMode = 0;
  int texW = 0, texH = 0;
};

uint32_t CompBytes(uint32_t t) { return t == 4 ? 4u : (t == 2 || t == 3) ? 2u : 1u; }

float ReadComp(const uint8_t* q, uint32_t comp, uint32_t frac) {
  const float scale = std::ldexp(1.f, -int(frac));
  switch (comp) {
    case 0: return q[0] * scale;
    case 1: return int8_t(q[0]) * scale;
    case 2: return float((q[0] << 8) | q[1]) * scale;
    case 3: return float(int16_t((q[0] << 8) | q[1])) * scale;
    default: {
      const uint32_t u = uint32_t(q[0]) << 24 | uint32_t(q[1]) << 16 | uint32_t(q[2]) << 8 | q[3];
      float f;
      std::memcpy(&f, &u, 4);
      return f;
    }
  }
}

void ReadColor(const uint8_t* q, uint32_t comp, uint8_t out[4]) {
  switch (comp) {
    case 0: { const uint16_t v = uint16_t(q[0] << 8 | q[1]); out[0] = uint8_t(((v >> 11) & 31) * 255 / 31), out[1] = uint8_t(((v >> 5) & 63) * 255 / 63), out[2] = uint8_t((v & 31) * 255 / 31), out[3] = 255; break; }
    case 1: case 2: out[0] = q[0], out[1] = q[1], out[2] = q[2], out[3] = 255; break;
    case 3: { const uint16_t v = uint16_t(q[0] << 8 | q[1]); out[0] = uint8_t((v >> 12) * 17), out[1] = uint8_t(((v >> 8) & 15) * 17), out[2] = uint8_t(((v >> 4) & 15) * 17), out[3] = uint8_t((v & 15) * 17); break; }
    case 4: { const uint32_t v = uint32_t(q[0]) << 16 | uint32_t(q[1]) << 8 | q[2]; out[0] = uint8_t(((v >> 18) & 63) * 255 / 63), out[1] = uint8_t(((v >> 12) & 63) * 255 / 63), out[2] = uint8_t(((v >> 6) & 63) * 255 / 63), out[3] = uint8_t((v & 63) * 255 / 63); break; }
    default: out[0] = q[0], out[1] = q[1], out[2] = q[2], out[3] = q[3];
  }
}

bool ReadMesh(const HsdArchive& a, const ModelInfo& model, int joint, int meshIndex, SrcMesh& out, std::string& why) {
  const JointInfo& j = model.joints[size_t(joint)];
  uint32_t dobj = a.U32(j.offset + 0x10);
  if ((j.flags & 0x4020) != 0) dobj = 0;
  for (int k = 0; k < meshIndex && dobj != 0 && a.InData(dobj, 0x10); k++) dobj = a.U32(dobj + 4);
  if (dobj == 0 || !a.InData(dobj, 0x10)) { why = "that joint has no mesh number " + std::to_string(meshIndex); return false; }
  out.mobj = a.U32(dobj + 8);
  out.jointFlags = j.flags;
  if (out.mobj == 0 || !a.InData(out.mobj, 0x18)) { why = "the mesh has no material"; return false; }
  out.renderMode = a.U32(out.mobj + 4);
  const uint32_t tobj = a.U32(out.mobj + 8);
  if (tobj != 0 && a.InData(tobj, 0x54)) {
    const uint32_t img = a.U32(tobj + 0x4C);
    if (img != 0 && a.InData(img, 8)) out.texW = (a.data[img + 4] << 8) | a.data[img + 5], out.texH = (a.data[img + 6] << 8) | a.data[img + 7];
  }
  const Mat w = World(model, joint);
  bool first = true;
  for (uint32_t pobj = a.U32(dobj + 0xC), guard = 0; pobj != 0 && guard < 256; pobj = a.U32(pobj + 4), guard++) {
    if (!a.InData(pobj, 0x18)) { why = "a mesh piece lies outside the map"; return false; }
    const uint32_t flags = (uint32_t(a.data[pobj + 0xC]) << 8) | a.data[pobj + 0xD];
    if (((flags >> 12) & 3) != 0) { why = "the mesh is skinned or animated (only plain meshes can be a surface)"; return false; }
    if (first) out.pobjFlags = flags;
    first = false;
    const uint32_t blocks = (uint32_t(a.data[pobj + 0xE]) << 8) | a.data[pobj + 0xF], dl = a.U32(pobj + 0x10), desc = a.U32(pobj + 8);
    if (dl == 0 || desc == 0 || !a.InData(dl, size_t(blocks) * 32)) { why = "a mesh piece has no drawing list"; return false; }
    struct Attr { uint32_t attr, type, cnt, comp, frac, stride, base; };
    std::vector<Attr> attrs;
    for (uint32_t at = desc; a.InData(at, 0x18) && a.U32(at) != 0xFF && attrs.size() < 40; at += 0x18) {
      Attr x{a.U32(at), a.U32(at + 4), a.U32(at + 8), a.U32(at + 0xC), a.data[at + 0x10], (uint32_t(a.data[at + 0x12]) << 8) | a.data[at + 0x13], a.U32(at + 0x14)};
      if (x.type == 0) continue;
      if (x.attr != 9 && x.attr != 10 && x.attr != 11 && x.attr != 13) { why = "the mesh uses vertex data a surface can not carry (kind " + std::to_string(x.attr) + ")"; return false; }
      if (x.attr == 10) out.nrm = true;
      if (x.attr == 11) out.clr = true;
      if (x.attr == 13) out.tex = true;
      attrs.push_back(x);
    }
    const auto sizeOf = [&](const Attr& at) -> uint32_t {
      if (at.type == 2) return 1;
      if (at.type == 3) return 2;
      if (at.attr == 9) return (at.cnt == 0 ? 2u : 3u) * CompBytes(at.comp);
      if (at.attr == 10) return (at.cnt == 0 ? 3u : 9u) * CompBytes(at.comp);
      if (at.attr == 11) return at.comp == 0 || at.comp == 3 ? 2u : (at.comp == 1 || at.comp == 4) ? 3u : 4u;
      return (at.cnt == 0 ? 1u : 2u) * CompBytes(at.comp);
    };
    const auto dataOf = [&](const Attr& at, uint32_t pos, uint32_t bytes) -> const uint8_t* {
      if (at.type == 1) return &a.data[pos];
      const uint32_t idx = at.type == 2 ? a.data[pos] : (uint32_t(a.data[pos]) << 8) | a.data[pos + 1];
      const uint32_t off = at.base + idx * at.stride;
      return a.InData(off, bytes) ? &a.data[off] : nullptr;
    };
    uint32_t pos = dl;
    const uint32_t end = dl + blocks * 32;
    while (pos < end) {
      const uint8_t cmd = a.data[pos++];
      if (cmd == 0) continue;
      if ((cmd & 0x80) == 0 || (cmd & 0xF8) > 0xB8 || pos + 2 > end) { why = "the mesh's drawing list holds something unknown"; return false; }
      const uint32_t n = (uint32_t(a.data[pos]) << 8) | a.data[pos + 1];
      pos += 2;
      std::vector<uint32_t> ids;
      for (uint32_t v = 0; v < n; v++) {
        SrcVert sv;
        for (const Attr& at : attrs) {
          const uint32_t size = sizeOf(at);
          if (pos + size > end) { why = "the mesh's drawing list ends too early"; return false; }
          if (at.attr == 9) {
            const uint32_t bytes = (at.cnt == 0 ? 2u : 3u) * CompBytes(at.comp);
            const uint8_t* q = dataOf(at, pos, bytes);
            if (q == nullptr) { why = "a vertex lies outside the map"; return false; }
            float p[3] = {};
            for (uint32_t c = 0; c < (at.cnt == 0 ? 2u : 3u); c++) p[c] = ReadComp(q + c * CompBytes(at.comp), at.comp, at.frac);
            for (int i = 0; i < 3; i++) sv.p[i] = w.m[i][0] * p[0] + w.m[i][1] * p[1] + w.m[i][2] * p[2] + w.m[i][3];
          } else if (at.attr == 11) {
            const uint8_t* q = dataOf(at, pos, 4);
            if (q != nullptr) ReadColor(q, at.comp, sv.c);
          } else if (at.attr == 13) {
            const uint8_t* q = dataOf(at, pos, 2 * CompBytes(at.comp));
            if (q != nullptr) {
              sv.uv[0] = ReadComp(q, at.comp, at.frac);
              if (at.cnt != 0) sv.uv[1] = ReadComp(q + CompBytes(at.comp), at.comp, at.frac);
            }
          }
          pos += size;
        }
        ids.push_back(uint32_t(out.verts.size()));
        out.verts.push_back(sv);
      }
      const uint8_t prim = cmd & 0xF8;
      if (prim == 0x90) for (size_t i = 0; i + 2 < ids.size(); i += 3) out.tris.push_back({ids[i], ids[i + 1], ids[i + 2]});
      else if (prim == 0x98) for (size_t i = 0; i + 2 < ids.size(); i++) out.tris.push_back(i % 2 == 0 ? std::array<uint32_t, 3>{ids[i], ids[i + 1], ids[i + 2]} : std::array<uint32_t, 3>{ids[i + 1], ids[i], ids[i + 2]});
      else if (prim == 0xA0) for (size_t i = 1; i + 1 < ids.size(); i++) out.tris.push_back({ids[0], ids[i], ids[i + 1]});
      else if (prim == 0x80) for (size_t i = 0; i + 3 < ids.size(); i += 4) out.tris.push_back({ids[i], ids[i + 1], ids[i + 2]}), out.tris.push_back({ids[i], ids[i + 2], ids[i + 3]});
    }
  }
  if (out.tris.empty()) { why = "the mesh has no triangles"; return false; }
  return true;
}

void Measure(const SrcMesh& m, const float* uvIn, float uv[4], float size[2], float color[4]) {
  if (uvIn != nullptr) std::memcpy(uv, uvIn, 16);
  else {
    uv[0] = uv[1] = 1e30f, uv[2] = uv[3] = -1e30f;
    for (const SrcVert& v : m.verts) uv[0] = std::min(uv[0], v.uv[0]), uv[1] = std::min(uv[1], v.uv[1]), uv[2] = std::max(uv[2], v.uv[0]), uv[3] = std::max(uv[3], v.uv[1]);
  }
  std::vector<float> dens;
  for (const auto& t : m.tris) {
    const SrcVert &a = m.verts[t[0]], &b = m.verts[t[1]], &c = m.verts[t[2]];
    const float ex[3] = {b.p[0] - a.p[0], b.p[1] - a.p[1], b.p[2] - a.p[2]}, fx[3] = {c.p[0] - a.p[0], c.p[1] - a.p[1], c.p[2] - a.p[2]};
    const float cx = ex[1] * fx[2] - ex[2] * fx[1], cy = ex[2] * fx[0] - ex[0] * fx[2], cz = ex[0] * fx[1] - ex[1] * fx[0];
    const float wa = std::sqrt(cx * cx + cy * cy + cz * cz) / 2;
    const float ua = std::fabs((b.uv[0] - a.uv[0]) * (c.uv[1] - a.uv[1]) - (c.uv[0] - a.uv[0]) * (b.uv[1] - a.uv[1])) / 2;
    if (wa > 1e-3f && ua > 1e-9f) dens.push_back(ua / wa);
  }
  float d = 0;
  if (!dens.empty()) {
    std::nth_element(dens.begin(), dens.begin() + long(dens.size() / 2), dens.end());
    d = std::sqrt(dens[dens.size() / 2]);
  }
  size[0] = d > 0 ? std::fabs(uv[2] - uv[0]) / d : 10.f, size[1] = d > 0 ? std::fabs(uv[3] - uv[1]) / d : 10.f;
  std::vector<int> ch[4];
  const float lo0 = std::min(uv[0], uv[2]) - 1e-3f, hi0 = std::max(uv[0], uv[2]) + 1e-3f, lo1 = std::min(uv[1], uv[3]) - 1e-3f, hi1 = std::max(uv[1], uv[3]) + 1e-3f;
  for (const SrcVert& v : m.verts) {
    if (v.uv[0] < lo0 || v.uv[0] > hi0 || v.uv[1] < lo1 || v.uv[1] > hi1) continue;
    for (int k = 0; k < 4; k++) ch[k].push_back(v.c[k]);
  }
  for (int k = 0; k < 4; k++) {
    if (ch[k].empty()) { color[k] = k == 3 ? 255.f : 128.f; continue; }
    std::nth_element(ch[k].begin(), ch[k].begin() + long(ch[k].size() / 2), ch[k].end());
    color[k] = float(ch[k][ch[k].size() / 2]);
  }
}

struct OutVert { float p[3], n[3], uv[2], c[4]; };
struct Surface {
  const ShapeSurface* def = nullptr;
  SrcMesh src;
  float uv[4] = {}, size[2] = {}, color[4] = {};
  uint32_t mobj = 0;
  std::vector<OutVert> verts;
  std::vector<uint32_t> tris;
};

using P2 = std::array<float, 2>;

float Cross2(const P2& o, const P2& a, const P2& b) { return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0]); }

bool Inside(const std::vector<P2>& poly, float x, float z) {
  bool in = false;
  for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
    if ((poly[i][1] > z) != (poly[j][1] > z) && x < (poly[j][0] - poly[i][0]) * (z - poly[i][1]) / (poly[j][1] - poly[i][1]) + poly[i][0]) in = !in;
  }
  return in;
}

float SegDist(float px, float pz, const P2& a, const P2& b) {
  const float dx = b[0] - a[0], dz = b[1] - a[1], l = dx * dx + dz * dz;
  float t = l > 0 ? ((px - a[0]) * dx + (pz - a[1]) * dz) / l : 0;
  t = std::max(0.f, std::min(1.f, t));
  const float x = a[0] + t * dx - px, z = a[1] + t * dz - pz;
  return std::sqrt(x * x + z * z);
}

std::vector<std::array<size_t, 3>> Triangulate(const std::vector<P2>& poly) {
  std::vector<std::array<size_t, 3>> out;
  std::vector<size_t> idx;
  for (size_t i = 0; i < poly.size(); i++) idx.push_back(i);
  double area = 0;
  for (size_t i = 0; i < poly.size(); i++) area += double(poly[i][0]) * poly[(i + 1) % poly.size()][1] - double(poly[(i + 1) % poly.size()][0]) * poly[i][1];
  const float sign = area >= 0 ? 1.f : -1.f;
  size_t guard = 0;
  while (idx.size() > 3 && guard++ < 100000) {
    bool cut = false;
    for (size_t k = 0; k < idx.size(); k++) {
      const size_t ia = idx[(k + idx.size() - 1) % idx.size()], ib = idx[k], ic = idx[(k + 1) % idx.size()];
      const float c = Cross2(poly[ia], poly[ib], poly[ic]) * sign;
      if (c <= 1e-6f) continue;
      bool empty = true;
      for (size_t m : idx) {
        if (m == ia || m == ib || m == ic) continue;
        const float d0 = Cross2(poly[ia], poly[ib], poly[m]) * sign, d1 = Cross2(poly[ib], poly[ic], poly[m]) * sign, d2 = Cross2(poly[ic], poly[ia], poly[m]) * sign;
        if (d0 >= -1e-6f && d1 >= -1e-6f && d2 >= -1e-6f) { empty = false; break; }
      }
      if (!empty) continue;
      out.push_back({ia, ib, ic});
      idx.erase(idx.begin() + long(k));
      cut = true;
      break;
    }
    if (!cut) {
      bool dropped = false;
      for (size_t k = 0; k < idx.size(); k++) {
        const size_t ia = idx[(k + idx.size() - 1) % idx.size()], ib = idx[k], ic = idx[(k + 1) % idx.size()];
        if (std::fabs(Cross2(poly[ia], poly[ib], poly[ic])) <= 1e-6f) { idx.erase(idx.begin() + long(k)); dropped = true; break; }
      }
      if (!dropped) break;
    }
  }
  if (idx.size() == 3 && std::fabs(Cross2(poly[idx[0]], poly[idx[1]], poly[idx[2]])) > 1e-6f) out.push_back({idx[0], idx[1], idx[2]});
  return out;
}

std::vector<P2> ClipRect(const std::vector<P2>& poly, float x0, float z0, float x1, float z1) {
  std::vector<P2> cur = poly;
  for (int side = 0; side < 4 && !cur.empty(); side++) {
    std::vector<P2> next;
    const auto in = [&](const P2& p) { return side == 0 ? p[0] >= x0 : side == 1 ? p[0] <= x1 : side == 2 ? p[1] >= z0 : p[1] <= z1; };
    const auto cut = [&](const P2& a, const P2& b) {
      const float t = side < 2 ? ((side == 0 ? x0 : x1) - a[0]) / (b[0] - a[0]) : ((side == 2 ? z0 : z1) - a[1]) / (b[1] - a[1]);
      return P2{a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t};
    };
    for (size_t i = 0; i < cur.size(); i++) {
      const P2 &a = cur[i], &b = cur[(i + 1) % cur.size()];
      if (in(a)) { next.push_back(a); if (!in(b)) next.push_back(cut(a, b)); }
      else if (in(b)) next.push_back(cut(a, b));
    }
    cur.swap(next);
  }
  std::vector<P2> out;
  for (const P2& p : cur) {
    if (out.empty() || std::fabs(out.back()[0] - p[0]) > 1e-4f || std::fabs(out.back()[1] - p[1]) > 1e-4f) out.push_back(p);
  }
  while (out.size() > 1 && std::fabs(out.front()[0] - out.back()[0]) <= 1e-4f && std::fabs(out.front()[1] - out.back()[1]) <= 1e-4f) out.pop_back();
  return out;
}

void MapUv(const Surface& s, float fu, float fv, float& u, float& v) {
  if (s.def->turn) std::swap(fu, fv);
  u = s.uv[0] + (s.uv[2] - s.uv[0]) * fu, v = s.uv[1] + (s.uv[3] - s.uv[1]) * fv;
}

uint32_t AddVert(Surface& s, const float p[3], const float n[3], float u, float v, const float c[4]) {
  OutVert o;
  std::memcpy(o.p, p, 12), std::memcpy(o.n, n, 12), std::memcpy(o.c, c, 16);
  o.uv[0] = u, o.uv[1] = v;
  s.verts.push_back(o);
  return uint32_t(s.verts.size() - 1);
}
void AddTri(Surface& s, uint32_t a, uint32_t b, uint32_t c, const float want[3]) {
  const float* A = s.verts[a].p; const float* B = s.verts[b].p; const float* C = s.verts[c].p;
  const float e[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]}, f[3] = {C[0] - A[0], C[1] - A[1], C[2] - A[2]};
  const float n[3] = {e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]};
  const float d = n[0] * want[0] + n[1] * want[1] + n[2] * want[2];
  if (std::fabs(n[0]) + std::fabs(n[1]) + std::fabs(n[2]) < 1e-8f) return;
  if (d >= 0) s.tris.insert(s.tris.end(), {a, b, c});
  else s.tris.insert(s.tris.end(), {a, c, b});
}

void Panel(Surface& s, const float o[3], const float du[3], const float dv[3], float lu, float lv, float su, float sv, const float n[3], bool stretchV,
           const float* colorScale = nullptr) {
  if (lu <= 1e-4f || lv <= 1e-4f) return;
  const float tu = std::max(0.5f, s.size[0]), tv = stretchV ? lv : std::max(0.5f, s.size[1]);
  float col[4];
  for (int k = 0; k < 4; k++) col[k] = s.color[k] * (colorScale != nullptr && k < 3 ? *colorScale : 1.f);
  for (float a = 0; a < lu - 1e-4f;) {
    const float ta = std::floor((su + a) / tu + 1e-5f);
    const float aEnd = std::min(lu, (ta + 1) * tu - su);
    for (float b = 0; b < lv - 1e-4f;) {
      const float tb = std::floor((sv + b) / tv + 1e-5f);
      const float bEnd = std::min(lv, (tb + 1) * tv - sv);
      const float fu0 = (su + a) / tu - ta, fu1 = (su + aEnd) / tu - ta, fv0 = (sv + b) / tv - tb, fv1 = (sv + bEnd) / tv - tb;
      uint32_t id[4];
      const float as[4] = {a, aEnd, aEnd, a}, bs[4] = {b, b, bEnd, bEnd}, us[4] = {fu0, fu1, fu1, fu0}, vs[4] = {fv0, fv0, fv1, fv1};
      for (int k = 0; k < 4; k++) {
        const float p[3] = {o[0] + du[0] * as[k] + dv[0] * bs[k], o[1] + du[1] * as[k] + dv[1] * bs[k], o[2] + du[2] * as[k] + dv[2] * bs[k]};
        float u, v;
        MapUv(s, us[k], vs[k], u, v);
        id[k] = AddVert(s, p, n, u, v, col);
      }
      AddTri(s, id[0], id[1], id[2], n), AddTri(s, id[0], id[2], id[3], n);
      b = bEnd;
    }
    a = aEnd;
  }
}

void FloorArea(Surface& s, const std::vector<P2>& poly, float y, const std::vector<P2>* shadeOutline, float shadeMin, float shadeWidth, float grid = 4.f) {
  float x0 = 1e30f, x1 = -1e30f, z0 = 1e30f, z1 = -1e30f;
  for (const P2& p : poly) x0 = std::min(x0, p[0]), x1 = std::max(x1, p[0]), z0 = std::min(z0, p[1]), z1 = std::max(z1, p[1]);
  const float tx = std::max(0.5f, s.size[0]), tz = std::max(0.5f, s.size[1]);
  const int nx = std::max(1, int(std::ceil(tx / grid))), nz = std::max(1, int(std::ceil(tz / grid)));
  const float stepX = tx / float(nx), stepZ = tz / float(nz);
  const float up[3] = {0, 1, 0};
  for (float gx = std::floor(x0 / stepX) * stepX; gx < x1 - 1e-4f; gx += stepX) {
    for (float gz = std::floor(z0 / stepZ) * stepZ; gz < z1 - 1e-4f; gz += stepZ) {
      const std::vector<P2> piece = ClipRect(poly, gx, gz, gx + stepX, gz + stepZ);
      if (piece.size() < 3) continue;
      const float tileX = std::floor((gx + stepX / 2) / tx) * tx, tileZ = std::floor((gz + stepZ / 2) / tz) * tz;
      std::vector<uint32_t> ids;
      for (const P2& p : piece) {
        const float fx = (p[0] - tileX) / tx, fz = (p[1] - tileZ) / tz;
        float u, v;
        MapUv(s, fx, fz, u, v);
        float c[4];
        float k = 1;
        if (shadeOutline != nullptr && shadeWidth > 0) {
          float d = 1e30f;
          for (size_t i = 0; i < shadeOutline->size(); i++) d = std::min(d, SegDist(p[0], p[1], (*shadeOutline)[i], (*shadeOutline)[(i + 1) % shadeOutline->size()]));
          k = 1 - (1 - shadeMin) * (1 - std::min(d, shadeWidth) / shadeWidth);
        }
        for (int q = 0; q < 4; q++) c[q] = s.color[q] * (q < 3 ? k : 1.f);
        const float pos[3] = {p[0], y, p[1]};
        ids.push_back(AddVert(s, pos, up, u, v, c));
      }
      for (const auto& t : Triangulate(piece)) AddTri(s, ids[t[0]], ids[t[1]], ids[t[2]], up);
    }
  }
}

struct Writer {
  HsdArchive& a;
  uint32_t Alloc(size_t bytes, uint32_t align = 4) {
    const uint32_t at = uint32_t((a.data.size() + align - 1) / align * align);
    a.data.resize(size_t(at) + bytes, 0);
    return at;
  }
  void Ptr(uint32_t at, uint32_t to) { a.SetU32(at, to), a.AddSlot(at); }
  void U16(uint32_t at, uint16_t v) { a.data[at] = uint8_t(v >> 8), a.data[at + 1] = uint8_t(v); }
};

uint32_t WriteMesh(Writer& w, const Surface& s, std::string& why) {
  const uint32_t nvert = uint32_t(s.verts.size());
  if (nvert == 0 || s.tris.empty()) return 0;
  if (nvert > 65535) { why = "the surface needs more than 65535 corners (make its rectangles bigger)"; return 0; }
  const uint32_t posAt = w.Alloc(size_t(nvert) * 12, 32);
  for (uint32_t i = 0; i < nvert; i++) for (int k = 0; k < 3; k++) w.a.SetF32(posAt + 12 * i + 4 * uint32_t(k), s.verts[i].p[k]);
  uint32_t nrmAt = 0, clrAt = 0, uvAt = 0;
  if (s.src.nrm) {
    nrmAt = w.Alloc(size_t(nvert) * 12, 32);
    for (uint32_t i = 0; i < nvert; i++) for (int k = 0; k < 3; k++) w.a.SetF32(nrmAt + 12 * i + 4 * uint32_t(k), s.verts[i].n[k]);
  }
  if (s.src.clr) {
    clrAt = w.Alloc(size_t(nvert) * 4, 32);
    for (uint32_t i = 0; i < nvert; i++) for (int k = 0; k < 4; k++) w.a.data[clrAt + 4 * i + uint32_t(k)] = uint8_t(std::lround(std::min(255.f, std::max(0.f, s.verts[i].c[k]))));
  }
  if (s.src.tex) {
    uvAt = w.Alloc(size_t(nvert) * 8, 32);
    for (uint32_t i = 0; i < nvert; i++) w.a.SetF32(uvAt + 8 * i, s.verts[i].uv[0]), w.a.SetF32(uvAt + 8 * i + 4, s.verts[i].uv[1]);
  }
  std::vector<uint8_t> dl;
  const size_t per = 3 * 0 + 1 + (s.src.nrm ? 1 : 0) + (s.src.clr ? 1 : 0) + (s.src.tex ? 1 : 0);
  for (size_t at = 0; at < s.tris.size();) {
    const size_t n = std::min<size_t>(s.tris.size() - at, 65535 / 3 * 3);
    dl.push_back(0x90), dl.push_back(uint8_t(n >> 8)), dl.push_back(uint8_t(n));
    for (size_t k = 0; k < n; k += 3) {
      const uint32_t t[3] = {s.tris[at + k], s.tris[at + k + 2], s.tris[at + k + 1]};
      for (uint32_t v : t) for (size_t r = 0; r < per; r++) dl.push_back(uint8_t(v >> 8)), dl.push_back(uint8_t(v));
    }
    at += n;
  }
  while (dl.size() % 32 != 0) dl.push_back(0);
  if (dl.size() / 32 > 65535) { why = "the surface has too many triangles"; return 0; }
  const uint32_t dlAt = w.Alloc(dl.size(), 32);
  std::memcpy(&w.a.data[dlAt], dl.data(), dl.size());
  const int nattr = int(per);
  const uint32_t descAt = w.Alloc(size_t(nattr + 1) * 0x18, 4);
  int i = 0;
  const auto attr = [&](uint32_t at, uint32_t cnt, uint32_t comp, uint16_t stride, uint32_t base) {
    const uint32_t o = descAt + uint32_t(i++) * 0x18;
    w.a.SetU32(o, at), w.a.SetU32(o + 4, 3), w.a.SetU32(o + 8, cnt), w.a.SetU32(o + 0xC, comp);
    w.U16(o + 0x12, stride);
    w.Ptr(o + 0x14, base);
  };
  attr(9, 1, 4, 12, posAt);
  if (s.src.nrm) attr(10, 0, 4, 12, nrmAt);
  if (s.src.clr) attr(11, 1, 5, 4, clrAt);
  if (s.src.tex) attr(13, 1, 4, 8, uvAt);
  {
    const uint32_t o = descAt + uint32_t(nattr) * 0x18;
    w.a.SetU32(o, 0xFF), w.a.SetU32(o + 4, 2), w.a.SetU32(o + 8, 0), w.a.SetU32(o + 0xC, 4);
  }
  const uint32_t pobj = w.Alloc(0x18, 4);
  w.Ptr(pobj + 8, descAt);
  w.U16(pobj + 0xC, uint16_t(s.src.pobjFlags & ~0x3000u));
  w.U16(pobj + 0xE, uint16_t(dl.size() / 32));
  w.Ptr(pobj + 0x10, dlAt);
  const uint32_t dobj = w.Alloc(0x10, 4);
  w.Ptr(dobj + 8, s.mobj);
  w.Ptr(dobj + 0xC, pobj);
  return dobj;
}

}

bool ShapeListSurfaces(const HsdArchive& a, const SceneInfo& scene, std::vector<SurfaceInfo>& out) {
  for (size_t mi = 0; mi < scene.models.size(); mi++) {
    const ModelInfo& m = scene.models[mi];
    for (size_t ji = 0; ji < m.joints.size(); ji++) {
      for (int k = 0; k < m.joints[ji].dobjs; k++) {
        SurfaceInfo si;
        si.model = int(mi), si.joint = int(ji), si.mesh = k;
        SrcMesh sm;
        std::string why;
        if (!ReadMesh(a, m, int(ji), k, sm, why)) {
          si.usable = false, si.why = why;
          out.push_back(si);
          continue;
        }
        Measure(sm, nullptr, si.uv, si.size, si.color);
        si.triangles = int(sm.tris.size()), si.normals = sm.nrm, si.colors = sm.clr, si.texture = sm.tex, si.renderMode = sm.renderMode;
        si.textureWidth = sm.texW, si.textureHeight = sm.texH;
        out.push_back(si);
      }
    }
  }
  return true;
}

bool BuildShape(const RecipeShape& s, HsdArchive& map, const SceneInfo& baseScene, Ccd& ccd, const std::function<ShapeSource(const std::string&)>& source,
                std::vector<std::string>& report, std::vector<std::string>& problems, HsdPieceCache* cache, uint32_t* bytesAdded,
                std::vector<std::vector<uint16_t>>* doorExitIds) {
  const size_t before = problems.size();
  const auto bad = [&](const std::string& t) { problems.push_back("shape: " + t); };
  char line[400];
  const uint32_t startSize = uint32_t(map.data.size());
  std::vector<P2> poly(s.outline.begin(), s.outline.end());
  if (poly.size() < 3) { bad("\"outline\" needs at least 3 corners"); return false; }
  for (size_t i = 0; i < poly.size(); i++) {
    const P2 &a = poly[i], &b = poly[(i + 1) % poly.size()];
    if (std::fabs(a[0] - b[0]) + std::fabs(a[1] - b[1]) < 0.5f) { bad("corners " + std::to_string(i) + " and " + std::to_string((i + 1) % poly.size()) + " of the outline are the same place"); return false; }
    for (size_t j = 0; j < poly.size(); j++) {
      if (j == i || (j + 1) % poly.size() == i || (i + 1) % poly.size() == j) continue;
      const P2 &c = poly[j], &d = poly[(j + 1) % poly.size()];
      const float d1 = Cross2(a, b, c), d2 = Cross2(a, b, d), d3 = Cross2(c, d, a), d4 = Cross2(c, d, b);
      if (((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0)) && std::fabs(d1) > 1e-4f && std::fabs(d2) > 1e-4f && std::fabs(d3) > 1e-4f && std::fabs(d4) > 1e-4f) {
        bad("edges " + std::to_string(i) + " and " + std::to_string(j) + " of the outline cross each other");
        return false;
      }
    }
  }
  std::map<std::string, Surface> surf;
  for (const ShapeSurface& d : s.surfaces) {
    const std::string what = "surface \"" + d.name + "\" (" + d.from + " model " + std::to_string(d.model) + " joint " + std::to_string(d.joint) + " mesh " + std::to_string(d.mesh) + ")";
    const ShapeSource src = source(d.from);
    if (src.arc == nullptr) { bad(what + ": no room of the disc is called " + d.from); continue; }
    if (d.model < 0 || size_t(d.model) >= src.scene->models.size() || d.joint < 0 || size_t(d.joint) >= src.scene->models[size_t(d.model)].joints.size()) {
      bad(what + ": that room has no such model or joint");
      continue;
    }
    Surface sf;
    sf.def = &d;
    std::string why;
    if (!ReadMesh(*src.arc, src.scene->models[size_t(d.model)], d.joint, d.mesh, sf.src, why)) { bad(what + ": " + why); continue; }
    if (!sf.src.tex) { bad(what + ": the mesh has no texture (a surface needs one)"); continue; }
    Measure(sf.src, d.hasUv ? d.uv : nullptr, sf.uv, sf.size, sf.color);
    if (d.hasSize) sf.size[0] = d.size[0], sf.size[1] = d.size[1];
    if (d.hasColor) std::memcpy(sf.color, d.color, sizeof sf.color);
    if (!HsdCopyObject(map, *src.arc, sf.src.mobj, ~0u, sf.mobj, why, cache)) { bad(what + ": its material could not be copied (" + why + ")"); continue; }
    if (d.opaque) {
      map.SetU32(sf.mobj + 4, map.U32(sf.mobj + 4) & ~0x60000000u);
      const uint32_t colors = map.U32(sf.mobj + 0xC);
      if (colors != 0 && map.InData(colors, 0x14)) map.SetF32(colors + 0xC, 1.0f);
      sf.src.jointFlags = (sf.src.jointFlags & ~0x00180000u) | 0x00040000u;
    }
    std::snprintf(line, sizeof line, "surface \"%s\": %s model %d joint %d mesh %d, picture part (%.3f, %.3f)-(%.3f, %.3f) every %.1f x %.1f units, colour (%.0f, %.0f, %.0f)%s",
                  d.name.c_str(), d.from.c_str(), d.model, d.joint, d.mesh, sf.uv[0], sf.uv[1], sf.uv[2], sf.uv[3], sf.size[0], sf.size[1], sf.color[0], sf.color[1], sf.color[2],
                  sf.src.nrm ? ", lit by the room's lights" : sf.src.clr ? ", light painted in its colours" : "");
    report.push_back(line);
    surf.emplace(d.name, std::move(sf));
  }
  const auto need = [&](const std::string& name, const char* use) -> Surface* {
    if (name.empty()) return nullptr;
    auto it = surf.find(name);
    if (it == surf.end()) {
      if (std::none_of(s.surfaces.begin(), s.surfaces.end(), [&](const ShapeSurface& d) { return d.name == name; })) bad(std::string(use) + " names the surface \"" + name + "\", which \"surfaces\" does not define");
      return nullptr;
    }
    return &it->second;
  };
  Surface* floorS = need(s.floorSurface, "\"floor\"");
  Surface* topS = need(s.topSurface, "\"walls\".\"top\"");
  Surface* outS = need(s.outsideSurface, "\"walls\".\"outside\"");
  std::vector<std::pair<Surface*, float>> bands;
  for (const ShapeBand& b : s.bands) bands.emplace_back(need(b.surface, "a wall band"), b.to);
  const bool endsBands = s.endsSurface == "bands";
  Surface* endsS = endsBands ? nullptr : need(s.endsSurface, "\"walls\".\"ends\"");
  struct ExtraLook { std::vector<std::pair<Surface*, float>> bands; Surface *top = nullptr, *out = nullptr, *ends = nullptr; bool endsBands = false; };
  std::vector<ExtraLook> extraLooks;
  for (const ShapeExtraWall& ew : s.extraWalls) {
    ExtraLook l;
    if (ew.hasBands) {
      for (const ShapeBand& b : ew.bands) l.bands.emplace_back(need(b.surface, "an extra wall's band"), b.to);
    } else {
      l.bands = bands;
    }
    l.top = ew.hasTop ? need(ew.top, "an extra wall's \"top\"") : topS;
    l.out = ew.hasOutside ? need(ew.outside, "an extra wall's \"outside\"") : outS;
    if (ew.hasEnds) l.endsBands = ew.ends == "bands", l.ends = l.endsBands ? nullptr : need(ew.ends, "an extra wall's \"ends\"");
    else l.endsBands = endsBands, l.ends = endsS;
    extraLooks.push_back(l);
  }
  if (problems.size() != before) return false;
  const auto endFace = [&](const float P[3], const P2& Q, float bot, float wallBot, const float nrm[3], Surface* es, bool useBands,
                           const std::vector<std::pair<Surface*, float>>& bl, Surface* top) {
    const float across[3] = {Q[0] - P[0], 0, Q[1] - P[2]};
    const float al = std::hypot(across[0], across[2]);
    if (al <= 1e-4f || P[1] - bot <= 1e-4f) return;
    const float dir[3] = {across[0] / al, 0, across[2] / al}, down[3] = {0, -1, 0};
    const float o[3] = {P[0], P[1], P[2]};
    if (useBands) {
      float yb = 0;
      for (const auto& b : bl) {
        const float lo = std::max(wallBot + yb, bot), hi = std::min(wallBot + b.second, P[1]);
        if (hi > lo + 1e-4f && b.first != nullptr) {
          const float ob[3] = {P[0], hi, P[2]};
          Panel(*b.first, ob, dir, down, al, hi - lo, std::max(0.f, (b.first->size[0] - al) / 2), wallBot + b.second - hi, nrm, false);
        }
        yb = b.second;
      }
    } else if (es != nullptr) {
      Panel(*es, o, dir, down, al, P[1] - bot, 0, 0, nrm, false);
    } else if (top != nullptr) {
      Panel(*top, o, down, dir, P[1] - bot, al, 0, 0, nrm, true);
    }
  };

  const size_t n = poly.size();
  struct Edge { P2 a, b; float d[2], in[2], len; float height; std::vector<std::pair<float, float>> gaps; };
  std::vector<Edge> edges(n);
  for (size_t i = 0; i < n; i++) {
    Edge& e = edges[i];
    e.a = poly[i], e.b = poly[(i + 1) % n];
    e.len = std::hypot(e.b[0] - e.a[0], e.b[1] - e.a[1]);
    e.d[0] = (e.b[0] - e.a[0]) / e.len, e.d[1] = (e.b[1] - e.a[1]) / e.len;
    e.in[0] = -e.d[1], e.in[1] = e.d[0];
    const float mx = (e.a[0] + e.b[0]) / 2, mz = (e.a[1] + e.b[1]) / 2;
    if (!Inside(poly, mx + e.in[0] * 0.05f, mz + e.in[1] * 0.05f)) e.in[0] = -e.in[0], e.in[1] = -e.in[1];
    e.height = (s.frontHeight >= 0 && e.in[1] < -0.7f) ? s.frontHeight : s.wallHeight;
  }
  struct DoorAt { size_t edge; float s0, s1; const ShapeDoor* d; };
  std::vector<DoorAt> doors;
  for (size_t di = 0; di < s.doors.size(); di++) {
    const ShapeDoor& d = s.doors[di];
    size_t best = n;
    float bestDist = 1.5f, along = 0;
    for (size_t i = 0; i < n; i++) {
      const float dist = SegDist(d.at[0], d.at[1], edges[i].a, edges[i].b);
      if (dist < bestDist) bestDist = dist, best = i, along = (d.at[0] - edges[i].a[0]) * edges[i].d[0] + (d.at[1] - edges[i].a[1]) * edges[i].d[1];
    }
    if (best == n) {
      std::snprintf(line, sizeof line, "door #%zu at (%g, %g) is not on an edge of the outline (it must lie on a wall, within 1.5 units)", di, d.at[0], d.at[1]);
      bad(line);
      continue;
    }
    const float s0 = along - d.width / 2, s1 = along + d.width / 2;
    if (s0 < s.thickness || s1 > edges[best].len - s.thickness) { bad("door #" + std::to_string(di) + " does not fit on its wall (too near a corner)"); continue; }
    edges[best].gaps.emplace_back(s0, s1);
    doors.push_back({best, s0, s1, &d});
  }
  if (problems.size() != before) return false;
  std::vector<P2> outer(n);
  for (size_t i = 0; i < n; i++) {
    const Edge &p = edges[(i + n - 1) % n], &q = edges[i];
    const float n1[2] = {-p.in[0], -p.in[1]}, n2[2] = {-q.in[0], -q.in[1]};
    const float dot = std::max(-0.9f, n1[0] * n2[0] + n1[1] * n2[1]);
    outer[i] = {poly[i][0] + (n1[0] + n2[0]) / (1 + dot) * s.thickness, poly[i][1] + (n1[1] + n2[1]) / (1 + dot) * s.thickness};
  }

  const float y0 = s.floorY;
  if (floorS != nullptr) FloorArea(*floorS, poly, y0, &poly, s.edgeShade, s.edgeShadeWidth, s.floorGrid);
  for (size_t i = 0; i < n; i++) {
    Edge& e = edges[i];
    std::sort(e.gaps.begin(), e.gaps.end());
    std::vector<std::pair<float, float>> solid;
    float at = 0;
    for (const auto& g : e.gaps) { if (g.first > at) solid.emplace_back(at, g.first); at = std::max(at, g.second); }
    if (at < e.len) solid.emplace_back(at, e.len);
    const float in3[3] = {e.in[0], 0, e.in[1]}, out3[3] = {-e.in[0], 0, -e.in[1]}, up[3] = {0, 1, 0}, du[3] = {e.d[0], 0, e.d[1]}, dy[3] = {0, 1, 0}, dn[3] = {0, -1, 0};
    const float h = e.height;
    for (const auto& seg : solid) {
      const float A[3] = {e.a[0] + e.d[0] * seg.first, y0, e.a[1] + e.d[1] * seg.first};
      const float L = seg.second - seg.first;
      float yb = 0;
      for (const auto& b : bands) {
        const float top = std::min(b.second, h);
        if (top > yb && b.first != nullptr) {
          const float o[3] = {A[0], y0 + top, A[2]};
          Panel(*b.first, o, du, dn, L, top - yb, seg.first, 0, in3, false);
        }
        yb = std::max(yb, std::min(b.second, h));
      }
      const P2 oa = seg.first <= 1e-4f ? outer[i] : P2{A[0] - e.in[0] * s.thickness, A[2] - e.in[1] * s.thickness};
      const P2 ob = seg.second >= e.len - 1e-4f ? outer[(i + 1) % n] : P2{A[0] + e.d[0] * L - e.in[0] * s.thickness, A[2] + e.d[1] * L - e.in[1] * s.thickness};
      if (outS != nullptr) {
        const float lo = std::hypot(ob[0] - oa[0], ob[1] - oa[1]);
        const float o[3] = {oa[0], y0 + h, oa[1]};
        Panel(*outS, o, du, dn, lo, h, 0, 0, out3, false);
      }
      if (topS != nullptr) {
        const float B[3] = {A[0] + e.d[0] * L, y0 + h, A[2] + e.d[1] * L};
        const float c[4] = {topS->color[0], topS->color[1], topS->color[2], topS->color[3]};
        const float tu = std::max(0.5f, topS->size[0]);
        const float A2[3] = {A[0], y0 + h, A[2]};
        const float lo = std::hypot(ob[0] - oa[0], ob[1] - oa[1]);
        (void)lo;
        for (float a = 0; a < L - 1e-4f;) {
          const float t = std::floor((seg.first + a) / tu + 1e-5f), aEnd = std::min(L, (t + 1) * tu - seg.first);
          const float f0 = a / L, f1 = aEnd / L;
          const float p0[3] = {A2[0] + (B[0] - A2[0]) * f0, y0 + h, A2[2] + (B[2] - A2[2]) * f0}, p1[3] = {A2[0] + (B[0] - A2[0]) * f1, y0 + h, A2[2] + (B[2] - A2[2]) * f1};
          const float q0[3] = {oa[0] + (ob[0] - oa[0]) * f0, y0 + h, oa[1] + (ob[1] - oa[1]) * f0}, q1[3] = {oa[0] + (ob[0] - oa[0]) * f1, y0 + h, oa[1] + (ob[1] - oa[1]) * f1};
          float uv0[2], uv1[2], uv2[2], uv3[2];
          MapUv(*topS, (seg.first + a) / tu - t, 0, uv0[0], uv0[1]), MapUv(*topS, (seg.first + aEnd) / tu - t, 0, uv1[0], uv1[1]);
          MapUv(*topS, (seg.first + aEnd) / tu - t, 1, uv2[0], uv2[1]), MapUv(*topS, (seg.first + a) / tu - t, 1, uv3[0], uv3[1]);
          const uint32_t k0 = AddVert(*topS, p0, up, uv0[0], uv0[1], c), k1 = AddVert(*topS, p1, up, uv1[0], uv1[1], c), k2 = AddVert(*topS, q1, up, uv2[0], uv2[1], c),
                         k3 = AddVert(*topS, q0, up, uv3[0], uv3[1], c);
          AddTri(*topS, k0, k1, k2, up), AddTri(*topS, k0, k2, k3, up);
          a = aEnd;
        }
      }
      for (int end = 0; end < 2; end++) {
        const bool atGap = end == 0 ? seg.first > 1e-4f : seg.second < e.len - 1e-4f;
        if (!atGap) continue;
        const float P[3] = {A[0] + (end == 0 ? 0.f : e.d[0] * L), y0 + h, A[2] + (end == 0 ? 0.f : e.d[1] * L)};
        const P2 Q = end == 0 ? oa : ob;
        const float nrm[3] = {end == 0 ? -e.d[0] : e.d[0], 0, end == 0 ? -e.d[1] : e.d[1]};
        endFace(P, Q, y0, y0, nrm, endsS, endsBands, bands, topS);
      }
    }
    const Edge& nx = edges[(i + 1) % n];
    if (nx.height < h - 1e-3f) {
      const float P[3] = {e.b[0], y0 + h, e.b[1]};
      const float nrm[3] = {e.d[0], 0, e.d[1]};
      endFace(P, outer[(i + 1) % n], y0 + nx.height, y0, nrm, endsS, endsBands, bands, topS);
    }
    const Edge& pv = edges[(i + n - 1) % n];
    if (pv.height < h - 1e-3f) {
      const float P[3] = {e.a[0], y0 + h, e.a[1]};
      const float nrm[3] = {-e.d[0], 0, -e.d[1]};
      endFace(P, outer[i], y0 + pv.height, y0, nrm, endsS, endsBands, bands, topS);
    }
    (void)dy;
  }
  for (size_t wi = 0; wi < s.extraWalls.size(); wi++) {
    const ShapeExtraWall& ew = s.extraWalls[wi];
    const ExtraLook& lk = extraLooks[wi];
    const float L = std::hypot(ew.line[2] - ew.line[0], ew.line[3] - ew.line[1]);
    const float d[2] = {(ew.line[2] - ew.line[0]) / L, (ew.line[3] - ew.line[1]) / L};
    float in[2] = {d[1], -d[0]};
    if (ew.flip) in[0] = -in[0], in[1] = -in[1];
    const float yb = ew.hasY ? ew.y : y0, h = ew.height, t = ew.hasThickness ? ew.thickness : s.thickness;
    const float in3[3] = {in[0], 0, in[1]}, out3[3] = {-in[0], 0, -in[1]}, up[3] = {0, 1, 0}, du[3] = {d[0], 0, d[1]}, down[3] = {0, -1, 0};
    const float back[3] = {-in[0], 0, -in[1]};
    float lo = 0;
    for (const auto& b : lk.bands) {
      const float top = std::min(b.second, h);
      if (top > lo && b.first != nullptr) {
        const float o[3] = {ew.line[0], yb + top, ew.line[1]};
        Panel(*b.first, o, du, down, L, top - lo, 0, 0, in3, false);
      }
      lo = std::max(lo, std::min(b.second, h));
    }
    const P2 oa{ew.line[0] - in[0] * t, ew.line[1] - in[1] * t}, ob{ew.line[2] - in[0] * t, ew.line[3] - in[1] * t};
    if (lk.out != nullptr) {
      const float o[3] = {oa[0], yb + h, oa[1]};
      Panel(*lk.out, o, du, down, L, h, 0, 0, out3, false);
    }
    if (lk.top != nullptr) {
      const float o[3] = {ew.line[0], yb + h, ew.line[1]};
      Panel(*lk.top, o, du, back, L, t, 0, 0, up, true);
    }
    for (int end = 0; end < 2; end++) {
      const float P[3] = {ew.line[end * 2], yb + h, ew.line[end * 2 + 1]};
      const float nrm[3] = {end == 0 ? -d[0] : d[0], 0, end == 0 ? -d[1] : d[1]};
      endFace(P, end == 0 ? oa : ob, yb, yb, nrm, lk.ends, lk.endsBands, lk.bands, lk.top);
    }
  }
  std::vector<std::pair<std::vector<P2>, float>> extraGround;
  for (const DoorAt& d : doors) {
    if (d.d->step <= 0) continue;
    const Edge& e = edges[d.edge];
    const P2 a{e.a[0] + e.d[0] * d.s0, e.a[1] + e.d[1] * d.s0}, b{e.a[0] + e.d[0] * d.s1, e.a[1] + e.d[1] * d.s1};
    std::vector<P2> q = {a, b, {b[0] - e.in[0] * d.d->step, b[1] - e.in[1] * d.d->step}, {a[0] - e.in[0] * d.d->step, a[1] - e.in[1] * d.d->step}};
    extraGround.emplace_back(q, y0);
    if (Surface* st = need(d.d->stepSurface, "a door's \"step_surface\"")) {
      const float o[3] = {a[0], y0 + 0.02f, a[1]};
      const float du[3] = {e.d[0], 0, e.d[1]}, dv[3] = {-e.in[0], 0, -e.in[1]}, up[3] = {0, 1, 0};
      Panel(*st, o, du, dv, d.s1 - d.s0, d.d->step, 0, 0, up, false);
    }
  }
  for (const ShapeArea& g : s.ground) {
    std::vector<P2> q = {{g.x0, g.z0}, {g.x1, g.z0}, {g.x1, g.z1}, {g.x0, g.z1}};
    if (g.circle) {
      q.clear();
      const int sides = std::max(16, std::min(64, int(g.r * 1.5f)));
      for (int k = 0; k < sides; k++) q.push_back({g.cx + g.r * std::cos(2 * kPi * float(k) / float(sides)), g.cz + g.r * std::sin(2 * kPi * float(k) / float(sides))});
    }
    const float gy = g.hasY ? g.y : y0;
    if (!g.inlay) extraGround.emplace_back(q, gy);
    const float lift = g.inlay ? 0.04f + 0.02f * float(&g - &s.ground[0]) : 0.f;
    if (Surface* gs = need(g.surface, g.inlay ? "an inlay" : "a \"ground\" area")) FloorArea(*gs, q, gy + lift, g.inlay ? nullptr : nullptr, 1, 0, s.floorGrid);
  }
  if (problems.size() != before) return false;

  int hidden = 0;
  for (size_t mi = 0; mi < baseScene.models.size(); mi++) {
    const ModelInfo& m = baseScene.models[mi];
    if (std::find(s.keepModels.begin(), s.keepModels.end(), int(mi)) != s.keepModels.end()) continue;
    if (!m.joints.empty()) hidden += HsdHideJoint(map, m.joints[0].offset, true);
  }
  Writer w{map};
  const uint32_t root = w.Alloc(0x40, 32);
  map.SetF32(root + 0x20, 1), map.SetF32(root + 0x24, 1), map.SetF32(root + 0x28, 1);
  uint32_t rootFlags = 0, lastJoint = 0;
  size_t triangles = 0;
  for (const ShapeSurface& d : s.surfaces) {
    auto it = surf.find(d.name);
    if (it == surf.end()) continue;
    Surface& sf = it->second;
    if (sf.tris.empty()) continue;
    std::string why;
    const uint32_t dobj = WriteMesh(w, sf, why);
    if (dobj == 0) { bad("surface \"" + d.name + "\": " + why); continue; }
    triangles += sf.tris.size() / 3;
    const uint32_t j = w.Alloc(0x40, 32);
    uint32_t flags = sf.src.jointFlags & 0x001F0180u;
    if ((flags & 0x001C0000u) == 0) flags |= 0x00040000u;
    if (flags & 0x00040000u) rootFlags |= 0x10000000u;
    if (flags & 0x00080000u) rootFlags |= 0x20000000u;
    if (flags & 0x00100000u) rootFlags |= 0x40000000u;
    map.SetU32(j + 4, flags);
    map.SetF32(j + 0x20, 1), map.SetF32(j + 0x24, 1), map.SetF32(j + 0x28, 1);
    w.Ptr(j + 0x10, dobj);
    if (lastJoint == 0) w.Ptr(root + 8, j);
    else w.Ptr(lastJoint + 0xC, j);
    lastJoint = j;
  }
  map.SetU32(root + 4, rootFlags);
  map.data.resize((map.data.size() + 31) / 32 * 32, 0);
  if (lastJoint == 0) bad("nothing to draw: give \"floor\" a surface or the walls bands");
  std::string why;
  if (problems.size() == before && !HsdAddModelSet(map, root, why)) bad(why);
  if (problems.size() != before) {
    map.data.resize(startSize);
    map.slots.erase(std::lower_bound(map.slots.begin(), map.slots.end(), startSize), map.slots.end());
    return false;
  }
  std::snprintf(line, sizeof line, "shape: the base room's models hidden (%d mesh lists), a new model of %zu triangles in %zu surface(s), %u bytes", hidden, triangles, surf.size(),
                uint32_t(map.data.size()) - startSize);
  report.push_back(line);
  if (bytesAdded != nullptr) *bytesAdded = uint32_t(map.data.size()) - startSize;

  std::vector<size_t> exitRecords;
  for (size_t r = 0; r < ccd.records.size(); r++) {
    CcdRecord& rec = ccd.records[r];
    for (int k : {int(kCcdWalk), int(kCcdHit), int(kCcdHit34), int(kCcdCheck), int(kCcdSun)}) rec.block[k].tris.clear(), rec.block[k].present = false;
    if (rec.block[kCcdThru].present && !rec.block[kCcdThru].tris.empty()) exitRecords.push_back(r);
  }
  int moved = 0;
  for (const DoorAt& d : doors) {
    if (d.d->exit < 0) continue;
    if (size_t(d.d->exit) >= exitRecords.size()) { bad("a door names exit " + std::to_string(d.d->exit) + "; the base room has " + std::to_string(exitRecords.size()) + " exit plane record(s)"); continue; }
    CcdBlock& thru = ccd.records[exitRecords[size_t(d.d->exit)]].block[kCcdThru];
    if (doorExitIds != nullptr) {
      const size_t di = size_t(d.d - s.doors.data());
      if (doorExitIds->size() < s.doors.size()) doorExitIds->resize(s.doors.size());
      for (size_t ti = 0; ti < thru.tris.size() && ti < 2; ti++) {
        const CcdTri& t = thru.tris[ti];
        const uint16_t id = uint16_t(t.tail[2] << 8 | t.tail[3]);
        auto& ids = (*doorExitIds)[di];
        if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
      }
    }
    const Edge& e = edges[d.edge];
    const float ax = e.a[0] + e.d[0] * d.s0, az = e.a[1] + e.d[1] * d.s0, bx = e.a[0] + e.d[0] * d.s1, bz = e.a[1] + e.d[1] * d.s1;
    CcdTri t[2];
    const bool flip = ((bz - az) * e.in[0] + (-(bx - ax)) * e.in[1]) < 0;
    CcdMakeWall(ax, az, bx, bz, y0 - 2, y0 + std::max(e.height, 22.f), flip, t);
    const uint8_t tail0[4] = {thru.tris[0].tail[0], thru.tris[0].tail[1], thru.tris[0].tail[2], thru.tris[0].tail[3]};
    const uint8_t tail1[4] = {thru.tris.size() > 1 ? thru.tris[1].tail[0] : tail0[0], thru.tris.size() > 1 ? thru.tris[1].tail[1] : tail0[1], thru.tris.size() > 1 ? thru.tris[1].tail[2] : tail0[2],
                              thru.tris.size() > 1 ? thru.tris[1].tail[3] : tail0[3]};
    std::memcpy(t[0].tail, tail0, 4), std::memcpy(t[1].tail, tail1, 4);
    thru.tris.assign(t, t + 2);
    moved++;
  }
  if (ccd.records.size() >= kCcdMaxRecords) bad("the base room's collision already has 64 records");
  if (problems.size() != before) return false;
  CcdRecord rec = CcdNewRecord();
  const auto ground = [&](const std::vector<P2>& q, float gy) {
    for (const auto& t : Triangulate(q)) {
      CcdTri ct;
      const P2* pts[3] = {&q[t[0]], &q[t[1]], &q[t[2]]};
      if ((((*pts[2])[0] - (*pts[0])[0]) * ((*pts[1])[1] - (*pts[0])[1]) - ((*pts[1])[0] - (*pts[0])[0]) * ((*pts[2])[1] - (*pts[0])[1])) < 0) std::swap(pts[1], pts[2]);
      for (int k = 0; k < 3; k++) ct.v[k * 3] = (*pts[k])[0], ct.v[k * 3 + 1] = gy, ct.v[k * 3 + 2] = (*pts[k])[1];
      ct.n[0] = 0, ct.n[1] = 1, ct.n[2] = 0;
      ct.tail[0] = 0xFF;
      rec.block[kCcdWalk].tris.push_back(ct);
    }
  };
  ground(poly, y0);
  for (const auto& q : extraGround) ground(q.first, q.second);
  size_t wallPieces = 0;
  for (size_t i = 0; i < n; i++) {
    const Edge& e = edges[i];
    std::vector<std::pair<float, float>> solid;
    float at = 0;
    for (const auto& g : e.gaps) { if (g.first > at) solid.emplace_back(at, g.first); at = std::max(at, g.second); }
    if (at < e.len) solid.emplace_back(at, e.len);
    const float top = y0 + std::max(e.height, 22.f);
    for (const auto& seg : solid) {
      const float ax = e.a[0] + e.d[0] * seg.first, az = e.a[1] + e.d[1] * seg.first, bx = e.a[0] + e.d[0] * seg.second, bz = e.a[1] + e.d[1] * seg.second;
      const bool flip = ((bz - az) * e.in[0] + (-(bx - ax)) * e.in[1]) < 0;
      CcdAddWall(rec, ax, az, bx, bz, y0 - 2, top, flip);
      wallPieces++;
      for (int end = 0; end < 2; end++) {
        const bool atGap = end == 0 ? seg.first > 1e-4f : seg.second < e.len - 1e-4f;
        if (!atGap) continue;
        const float px = end == 0 ? ax : bx, pz = end == 0 ? az : bz;
        const float qx = px - e.in[0] * s.thickness, qz = pz - e.in[1] * s.thickness;
        const float face[2] = {end == 0 ? -e.d[0] : e.d[0], end == 0 ? -e.d[1] : e.d[1]};
        const bool fl = ((qz - pz) * face[0] + (-(qx - px)) * face[1]) < 0;
        CcdAddWall(rec, px, pz, qx, qz, y0 - 2, top, fl);
      }
    }
  }
  for (const DoorAt& d : doors) {
    if (d.d->step <= 0) continue;
    const Edge& e = edges[d.edge];
    for (int end = 0; end < 2; end++) {
      const float s = end == 0 ? d.s0 : d.s1;
      const float px = e.a[0] + e.d[0] * s - e.in[0] * 0.f, pz = e.a[1] + e.d[1] * s;
      const float qx = px - e.in[0] * d.d->step, qz = pz - e.in[1] * d.d->step;
      const float face[2] = {end == 0 ? e.d[0] : -e.d[0], end == 0 ? e.d[1] : -e.d[1]};
      const bool fl = ((qz - pz) * face[0] + (-(qx - px)) * face[1]) < 0;
      CcdAddWall(rec, px, pz, qx, qz, y0 - 2, y0 + 22, fl);
    }
  }
  for (const ShapeExtraWall& ew : s.extraWalls) {
    if (!ew.collide) continue;
    const float yb = ew.hasY ? ew.y : y0;
    CcdAddWall(rec, ew.line[0], ew.line[1], ew.line[2], ew.line[3], yb - 2, yb + std::max(ew.height, 22.f), ew.flip);
    wallPieces++;
  }
  ccd.records.push_back(rec);
  std::snprintf(line, sizeof line, "shape: collision record %zu = %zu ground triangle(s) and %zu wall piece(s); %d exit plane(s) moved to a door; the base room's ground, walls and event triangles taken out",
                ccd.records.size() - 1, rec.block[kCcdWalk].tris.size(), wallPieces, moved);
  report.push_back(line);
  return problems.size() == before;
}

bool BuildSolids(const RecipeSolids& so, HsdArchive& map, const std::function<ShapeSource(const std::string&)>& source, std::vector<std::string>& report,
                 std::vector<std::string>& problems, HsdPieceCache* cache, uint32_t* bytesAdded) {
  const size_t before = problems.size();
  const auto bad = [&](const std::string& t) { problems.push_back("solids: " + t); };
  char line[400];
  const uint32_t startSize = uint32_t(map.data.size());
  std::map<std::string, Surface> surf;
  for (const ShapeSurface& d : so.surfaces) {
    const std::string what = "surface \"" + d.name + "\" (" + d.from + " model " + std::to_string(d.model) + " joint " + std::to_string(d.joint) + " mesh " + std::to_string(d.mesh) + ")";
    const ShapeSource src = source(d.from);
    if (src.arc == nullptr) { bad(what + ": no room of the disc is called " + d.from); continue; }
    if (d.model < 0 || size_t(d.model) >= src.scene->models.size() || d.joint < 0 || size_t(d.joint) >= src.scene->models[size_t(d.model)].joints.size()) {
      bad(what + ": that room has no such model or joint");
      continue;
    }
    Surface sf;
    sf.def = &d;
    std::string why;
    if (!ReadMesh(*src.arc, src.scene->models[size_t(d.model)], d.joint, d.mesh, sf.src, why)) { bad(what + ": " + why); continue; }
    if (!sf.src.tex) { bad(what + ": the mesh has no texture (a surface needs one)"); continue; }
    Measure(sf.src, d.hasUv ? d.uv : nullptr, sf.uv, sf.size, sf.color);
    if (d.hasSize) sf.size[0] = d.size[0], sf.size[1] = d.size[1];
    if (d.hasColor) std::memcpy(sf.color, d.color, sizeof sf.color);
    if (!HsdCopyObject(map, *src.arc, sf.src.mobj, ~0u, sf.mobj, why, cache)) { bad(what + ": its material could not be copied (" + why + ")"); continue; }
    if (d.opaque) {
      map.SetU32(sf.mobj + 4, map.U32(sf.mobj + 4) & ~0x60000000u);
      const uint32_t colors = map.U32(sf.mobj + 0xC);
      if (colors != 0 && map.InData(colors, 0x14)) map.SetF32(colors + 0xC, 1.0f);
      sf.src.jointFlags = (sf.src.jointFlags & ~0x00180000u) | 0x00040000u;
    }
    surf.emplace(d.name, std::move(sf));
  }
  if (problems.size() != before) return false;
  size_t faceNo = 0;
  for (const RecipeSolids::Face& f : so.faces) {
    const std::string what = "face #" + std::to_string(faceNo++);
    auto it = surf.find(f.surface);
    if (it == surf.end()) { bad(what + " names the surface \"" + f.surface + "\", which \"surfaces\" does not define"); continue; }
    Surface& s = it->second;
    const auto& P = f.points;
    float n[3] = {0, 0, 0};
    for (size_t i = 0; i < P.size(); i++) {
      const auto &a = P[i], &b = P[(i + 1) % P.size()];
      n[0] += (a[1] - b[1]) * (a[2] + b[2]), n[1] += (a[2] - b[2]) * (a[0] + b[0]), n[2] += (a[0] - b[0]) * (a[1] + b[1]);
    }
    const float nl = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (nl < 1e-6f) { bad(what + ": its corners have no area"); continue; }
    for (float& c : n) c /= nl;
    float du[3] = {f.u[0], f.u[1], f.u[2]};
    if (!f.hasU) for (int k = 0; k < 3; k++) du[k] = P[1][size_t(k)] - P[0][size_t(k)];
    const float d = du[0] * n[0] + du[1] * n[1] + du[2] * n[2];
    for (int k = 0; k < 3; k++) du[k] -= d * n[k];
    const float ul = std::sqrt(du[0] * du[0] + du[1] * du[1] + du[2] * du[2]);
    if (ul < 1e-6f) { bad(what + ": \"u\" runs across the face, not along it"); continue; }
    for (float& c : du) c /= ul;
    const float dv[3] = {du[1] * n[2] - du[2] * n[1], du[2] * n[0] - du[0] * n[2], du[0] * n[1] - du[1] * n[0]};
    std::vector<P2> poly;
    for (const auto& p : P) {
      const float q[3] = {p[0] - P[0][0], p[1] - P[0][1], p[2] - P[0][2]};
      poly.push_back({q[0] * du[0] + q[1] * du[1] + q[2] * du[2], q[0] * dv[0] + q[1] * dv[1] + q[2] * dv[2]});
    }
    float a0 = 1e30f, a1 = -1e30f, b0 = 1e30f, b1 = -1e30f;
    for (const P2& p : poly) a0 = std::min(a0, p[0]), a1 = std::max(a1, p[0]), b0 = std::min(b0, p[1]), b1 = std::max(b1, p[1]);
    const float tu = std::max(0.5f, s.size[0]), tv = std::max(0.5f, s.size[1]);
    float col[4];
    for (int k = 0; k < 4; k++) col[k] = std::min(255.f, s.color[k] * (k < 3 ? f.shade : 1.f));
    for (float ga = std::floor(a0 / tu) * tu; ga < a1 - 1e-4f; ga += tu) {
      for (float gb = std::floor(b0 / tv) * tv; gb < b1 - 1e-4f; gb += tv) {
        const std::vector<P2> piece = ClipRect(poly, ga, gb, ga + tu, gb + tv);
        if (piece.size() < 3) continue;
        std::vector<uint32_t> ids;
        for (const P2& p : piece) {
          float u, v;
          MapUv(s, (p[0] - ga) / tu, (p[1] - gb) / tv, u, v);
          const float pos[3] = {P[0][0] + du[0] * p[0] + dv[0] * p[1], P[0][1] + du[1] * p[0] + dv[1] * p[1], P[0][2] + du[2] * p[0] + dv[2] * p[1]};
          ids.push_back(AddVert(s, pos, n, u, v, col));
        }
        for (const auto& t : Triangulate(piece)) AddTri(s, ids[t[0]], ids[t[1]], ids[t[2]], n);
      }
    }
  }
  if (problems.size() != before) return false;
  Writer w{map};
  const uint32_t root = w.Alloc(0x40, 32);
  map.SetF32(root + 0x20, 1), map.SetF32(root + 0x24, 1), map.SetF32(root + 0x28, 1);
  uint32_t rootFlags = 0, lastJoint = 0;
  size_t triangles = 0;
  for (const ShapeSurface& d : so.surfaces) {
    auto it = surf.find(d.name);
    if (it == surf.end() || it->second.tris.empty()) continue;
    Surface& sf = it->second;
    std::string why;
    const uint32_t dobj = WriteMesh(w, sf, why);
    if (dobj == 0) { bad("surface \"" + d.name + "\": " + why); continue; }
    triangles += sf.tris.size() / 3;
    const uint32_t j = w.Alloc(0x40, 32);
    uint32_t flags = sf.src.jointFlags & 0x001F0180u;
    if ((flags & 0x001C0000u) == 0) flags |= 0x00040000u;
    if (flags & 0x00040000u) rootFlags |= 0x10000000u;
    if (flags & 0x00080000u) rootFlags |= 0x20000000u;
    if (flags & 0x00100000u) rootFlags |= 0x40000000u;
    map.SetU32(j + 4, flags);
    map.SetF32(j + 0x20, 1), map.SetF32(j + 0x24, 1), map.SetF32(j + 0x28, 1);
    w.Ptr(j + 0x10, dobj);
    if (lastJoint == 0) w.Ptr(root + 8, j);
    else w.Ptr(lastJoint + 0xC, j);
    lastJoint = j;
  }
  map.SetU32(root + 4, rootFlags);
  map.data.resize((map.data.size() + 31) / 32 * 32, 0);
  if (lastJoint == 0) bad("nothing to draw");
  std::string why;
  if (problems.size() == before && !HsdAddModelSet(map, root, why)) bad(why);
  if (problems.size() != before) {
    map.data.resize(startSize);
    map.slots.erase(std::lower_bound(map.slots.begin(), map.slots.end(), startSize), map.slots.end());
    return false;
  }
  std::snprintf(line, sizeof line, "solids: a new model of %zu triangles from %zu face(s) in %zu surface(s), %u bytes", triangles, so.faces.size(), surf.size(),
                uint32_t(map.data.size()) - startSize);
  report.push_back(line);
  if (bytesAdded != nullptr) *bytesAdded = uint32_t(map.data.size()) - startSize;
  return true;
}

}
