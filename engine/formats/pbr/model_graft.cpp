#include "pbr_model_graft.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>

#include "pbr_hsd_read.h"
#include "pbr_hsd_write.h"
#include "pbr_model.h"

namespace pbr::graft {
namespace {

constexpr double kMark[3] = {13, 17, 29};

double Clip(double v, double lo, double hi) { return v < lo ? lo : v > hi ? hi : v; }

std::vector<V3> SkinMesh(const Model& m, const Mesh& me, const std::vector<Mat>& world) {
  std::vector<V3> out;
  std::map<int, Mat> skin;
  for (const Vertex& v : me.verts) {
    V3 sum{0, 0, 0};
    if (!v.weights) { out.push_back(me.rigid ? mat_point(world.at(me.joint), v.pos) : v.pos); continue; }
    for (const auto& w : *v.weights) {
      auto it = skin.find(w.first);
      if (it == skin.end()) {
        const Joint& j = m.joints.at(w.first);
        Mat iv{};
        if (j.inv_bind && j.inv_bind->size() == 12) std::copy(j.inv_bind->begin(), j.inv_bind->end(), iv.begin());
        else iv = mat_inv(world.at(w.first));
        it = skin.emplace(w.first, mat_mul(world.at(w.first), iv)).first;
      }
      const V3 p = mat_point(it->second, v.pos);
      for (int k = 0; k < 3; k++) sum[k] += p[k] * w.second;
    }
    out.push_back(sum);
  }
  return out;
}

Mesh SplitHat(Mesh& body, int expected) {
  std::vector<std::array<long long, 3>> points;
  for (const Vertex& v : body.verts) {
    std::array<long long, 3> p;
    for (int k = 0; k < 3; k++) p[k] = std::llround(v.pos[k] * 1000.0);
    points.push_back(p);
  }
  if (points.empty()) throw std::runtime_error("the body mesh has no vertices");
  std::set<std::array<long long, 3>> hat;
  {
    size_t best = 0;
    for (size_t i = 1; i < points.size(); i++) if (points[i][1] > points[best][1]) best = i;
    hat.insert(points[best]);
  }
  for (bool changed = true; changed;) {
    changed = false;
    for (const auto& t : body.tris) {
      bool touches = false;
      for (int k = 0; k < 3; k++) touches = touches || hat.count(points[t[k]]) != 0;
      if (!touches) continue;
      for (int k = 0; k < 3; k++) changed = hat.insert(points[t[k]]).second || changed;
    }
  }
  int count = 0;
  long long lowest = 1LL << 60;
  for (const auto& p : points) if (hat.count(p)) count++;
  for (const auto& p : hat) lowest = std::min(lowest, p[1]);
  if (count != expected || lowest < 12000) throw std::runtime_error("unexpected hat geometry");
  Mesh cap = body;
  cap.tris.clear();
  std::vector<std::array<int, 3>> rest;
  for (const auto& t : body.tris) (hat.count(points[t[0]]) ? cap.tris : rest).push_back(t);
  body.tris = rest;
  return cap;
}

}

std::vector<uint8_t> graft_hair(const std::vector<uint8_t>& bytes, bool pkx, const std::vector<uint8_t>& donorBytes, int donorMesh, const HairFit& fit) {
  Model donor = hsd_read_archive(donorBytes, true, false).model;
  if (donorMesh < 0 || donorMesh >= (int)donor.meshes.size()) throw std::runtime_error("the donor has no such mesh");
  ReadResult rr = pkx ? hsd_read_pkx(bytes, true, true) : hsd_read_archive(bytes, true, true);
  Model& model = rr.model;
  int head = fit.head;
  if (pkx) {
    if (head < 0) head = rr.pkx.head_joint() + 1;
    if (head < 1 || head >= (int)model.joints.size() || model.joints[head].parent != head - 1) throw std::runtime_error("unexpected head joint in the battle model");
  }
  if (head < 0 || head >= (int)model.joints.size()) throw std::runtime_error("the head joint is not in the model");
  if (!fit.vertices.empty()) {
    bool same = fit.vertices.size() == model.meshes.size();
    for (size_t i = 0; same && i < fit.vertices.size(); i++) same = (int)model.meshes[i].verts.size() == fit.vertices[i];
    if (!same) throw std::runtime_error("unrecognized geometry (not the model this fit was made for)");
  }
  if (!model.joints[head].inv_bind || model.joints[head].inv_bind->size() != 12) throw std::runtime_error("the head joint has no bind matrix");
  Mat inv;
  std::copy(model.joints[head].inv_bind->begin(), model.joints[head].inv_bind->end(), inv.begin());
  const Mat bind = mat_inv(inv);
  const size_t original = model.meshes.size();
  const size_t bodyAt = pkx ? 1 : 0;
  if (fit.hat > 0) {
    if (bodyAt >= model.meshes.size()) throw std::runtime_error("the model has no body mesh");
    Mesh cap = SplitHat(model.meshes[bodyAt], fit.hat);
    model.meshes.push_back(std::move(cap));
  }
  if (fit.replace > 62) throw std::runtime_error("replace is 0 to 62");
  Mesh hair = donor.meshes[donorMesh];
  if (!hair.material || *hair.material < 0 || *hair.material >= (int)donor.materials.size()) throw std::runtime_error("the donor's hair has no material");
  Material material = donor.materials[*hair.material];
  if (material.textures.size() != 1 || !material.textures[0].image) throw std::runtime_error("the donor's hair material is not one picture");
  Texture& tex = material.textures[0];
  model.images.push_back(donor.images.at(*tex.image));
  tex.image = (int)model.images.size() - 1;
  if (tex.tlut) {
    model.tluts.push_back(donor.tluts.at(*tex.tlut));
    tex.tlut = (int)model.tluts.size() - 1;
  }
  material.specular = {kMark[0], kMark[1], kMark[2], fit.hat > 0 ? 42.0 : fit.replace >= 0 ? 64.0 + fit.replace : 41.0};
  model.materials.push_back(material);
  hair.material = (int)model.materials.size() - 1;
  hair.joint = model.skeleton_root;
  hair.rigid = false;
  const std::vector<V3> rest = SkinMesh(donor, donor.meshes[donorMesh], donor.world_static());
  for (size_t i = 0; i < hair.verts.size(); i++) {
    double x = rest[i][0], y = rest[i][1], z = rest[i][2];
    x = (x + 0.02) * 0.54;
    const double h = y - 19.89;
    const double front = Clip((z + 1.55) / 1.55, 0, 1);
    const double rim = Clip(1 - h / 4.5, 0, 1);
    const double brow = std::max(0.0, 1 - (x / 1.32) * (x / 1.32));
    y = h * 0.50 + rim * (0.68 * front * brow - 0.23 * std::fabs(x));
    y -= 0.41 * rim * Clip((-z - 1.6) / 1.8, 0, 1);
    z = (z + 2.68) * 0.48 - 0.64 + rim * 0.51;
    hair.verts[i].pos = mat_point(bind, {x * fit.size, y * fit.size + fit.height, z * fit.size + fit.depth});
    hair.verts[i].weights = Weights{{head, 1.0}};
  }
  model.meshes.push_back(std::move(hair));
  (void)original;
  model.prune_material_trees = true;
  const std::vector<uint8_t> data = hsd_write_archive(model);
  const Model check = hsd_read_archive(data, true, true).model;
  if (check.joints.size() != model.joints.size() || check.animations.size() != model.animations.size() || check.meshes.size() < original + 1)
    throw std::runtime_error("the grafted model does not read back as made");
  std::vector<uint8_t> final = data;
  if (fit.replaceVertices > 0) {
    int at = 0, found = -1;
    for (const Mesh& me : check.meshes) {
      if (me.joint != model.skeleton_root) continue;
      if (found < 0 && (int)me.verts.size() == fit.replaceVertices) found = at;
      at++;
    }
    if (found < 0 || found > 62 || found >= at - 1) throw std::runtime_error("no draw object with that many vertices to replace");
    model.materials.back().specular = {kMark[0], kMark[1], kMark[2], 64.0 + found};
    final = hsd_write_archive(model);
  }
  if (!pkx) return final;
  Pkx out = rr.pkx;
  out.archive = final;
  return out.build();
}

}
