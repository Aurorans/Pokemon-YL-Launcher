#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

#include "pbr_hsd_read.h"
#include "pbr_hsd_write.h"
#include "pbr_model.h"
#include "pbr_to_xd.h"

using namespace pbr;

static int fails = 0;
#define CHECK(c, ...)                         \
  do {                                        \
    if (!(c)) {                               \
      fails++;                                \
      std::printf("FAILED %s: ", #c);         \
      std::printf(__VA_ARGS__);               \
      std::printf("\n");                      \
    }                                         \
  } while (0)

static Track ramp(int kind, double a, double b, int frames) {
  Track t;
  t.kind = kind;
  t.keys = {{OP_LIN, a, 0.0, frames}, {OP_LIN, b, 0.0, 0}};
  return t;
}

static Model made_up() {
  Model m;
  m.joints.resize(4);
  m.joints[0].name = "root";
  m.joints[1].name = "body"; m.joints[1].parent = 0;
  m.joints[2].name = "leg_l"; m.joints[2].parent = 1; m.joints[2].pos = {0.5, -1.0, 0.0};
  m.joints[3].name = "leg_r"; m.joints[3].parent = 1; m.joints[3].pos = {-0.5, -1.0, 0.0};
  m.skeleton_root = 1;
  for (int a = 0; a < 3; a++) {
    Animation an;
    an.name = "slot" + std::to_string(a);
    AnimObj ao;
    ao.end = 20.0 + a;
    ao.tracks.push_back(ramp(J_ROTX, 0.0, 0.3 * (a + 1), 20 + a));
    an.set_joint(2, ao);
    an.bounds = std::vector<std::array<double, 6>>(21 + a, std::array<double, 6>{-1, 0, -1, 1, 2, 1});
    m.animations.push_back(an);
  }
  m.bound_head = std::vector<int>{0, 0, 0};
  return m;
}

static std::vector<uint8_t> as_pkx(const std::vector<uint8_t>& arc) {
  Pkx p;
  p.header.assign(0x84, 0);
  p.header[0x1B] = 0x0C;
  p.archive = arc;
  return p.build();
}

static int run();
int main() {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  try {
    return run();
  } catch (const std::exception& e) {
    std::printf("FAILED: exception %s\n", e.what());
    return 1;
  }
}

static int run() {
  Model plain = made_up();
  std::vector<uint8_t> a = hsd_write_archive(plain);
  Model with = made_up();
  for (const char* k : {"walk", "run"}) {
    ExtraMotion em;
    em.kind = k;
    em.anim.name = k;
    AnimObj ao;
    ao.end = 32.0;
    ao.tracks.push_back(ramp(J_ROTX, -0.5, 0.5, 32));
    ao.tracks.push_back(ramp(J_TRAZ, 0.0, 0.0, 32));
    em.anim.set_joint(2, ao);
    em.anim.set_joint(3, ao);
    em.stride = std::strcmp(k, "walk") == 0 ? 12.5 : 30.0;
    em.stride_measured = std::strcmp(k, "walk") == 0;
    with.extra_motions.push_back(em);
  }
  std::vector<uint8_t> b = hsd_write_archive(with);
  CHECK(b.size() > a.size(), "with %zu, without %zu bytes", b.size(), a.size());
  {
    Model again = made_up();
    CHECK(hsd_write_archive(again) == a, "writing the same model twice gave other bytes");
  }
  ReadResult ra = hsd_read_pkx(as_pkx(a), false);
  ReadResult rb = hsd_read_pkx(as_pkx(b), false);
  CHECK(ra.model.extra_motions.empty(), "a file without kept motions read %zu", ra.model.extra_motions.size());
  CHECK(ra.model.animations.size() == 3 && rb.model.animations.size() == 3, "animations %zu / %zu (the game's count must stay 3)",
        ra.model.animations.size(), rb.model.animations.size());
  for (size_t i = 0; i < ra.model.animations.size() && i < rb.model.animations.size(); i++) {
    const AnimObj* x = ra.model.animations[i].joint(2);
    const AnimObj* y = rb.model.animations[i].joint(2);
    CHECK(x && y && x->tracks.size() == y->tracks.size() && x->end == y->end, "slot %zu differs", i);
    if (x && y && x->tracks.size() == y->tracks.size())
      for (size_t t = 0; t < x->tracks.size(); t++) {
        const auto& kx = x->tracks[t].keys;
        const auto& ky = y->tracks[t].keys;
        CHECK(kx.size() == ky.size(), "slot %zu track %zu keys %zu / %zu", i, t, kx.size(), ky.size());
        for (size_t q = 0; q < kx.size() && q < ky.size(); q++) CHECK(kx[q].value == ky[q].value, "slot %zu key %zu", i, q);
      }
    CHECK(ra.model.animations[i].bounds && rb.model.animations[i].bounds && ra.model.animations[i].bounds->size() == rb.model.animations[i].bounds->size(),
          "slot %zu bounds", i);
  }
  CHECK(rb.model.extra_motions.size() == 2, "kept motions read back: %zu", rb.model.extra_motions.size());
  if (rb.model.extra_motions.size() == 2) {
    const ExtraMotion& w = rb.model.extra_motions[0];
    const ExtraMotion& r = rb.model.extra_motions[1];
    CHECK(w.kind == "walk" && r.kind == "run", "kinds %s %s", w.kind.c_str(), r.kind.c_str());
    CHECK(std::fabs(w.stride - 12.5) < 1e-4 && w.stride_measured, "walk stride %g measured %d", w.stride, (int)w.stride_measured);
    CHECK(std::fabs(r.stride - 30.0) < 1e-4 && !r.stride_measured, "run stride %g", r.stride);
    const AnimObj* j2 = w.anim.joint(2);
    CHECK(j2 && j2->tracks.size() == 2 && std::fabs(j2->end - 32.0) < 1e-6, "walk joint 2");
    CHECK(w.anim.joint(3) != nullptr, "walk joint 3");
  }
  {
    bool seen = false;
    for (size_t o = 0x20; o + 24 <= b.size(); o += 4) {
      auto rd = [&](size_t p) { return (uint32_t)b[p] << 24 | (uint32_t)b[p + 1] << 16 | (uint32_t)b[p + 2] << 8 | b[p + 3]; };
      if (rd(o + 16) == kExtraMotionMagic && rd(o + 12) == 0 && rd(o) && rd(o + 4) && rd(o + 8)) seen = true;
    }
    CHECK(seen, "no list [a, b, c, 0, XDM1] in the archive");
  }
  {
    auto t = thin_extra_motions(with.extra_motions, 10.0, true);
    CHECK(t.size() == 1 && t[0].kind == "walk", "walk alone: %zu", t.size());
    if (!t.empty()) {
      const AnimObj* j = t[0].anim.joint(2);
      CHECK(j && j->tracks.size() == 2 && std::fabs(track_value(j->tracks[0], 16.0) - 0.0) < 0.01, "thinned walk at frame 16: %g",
            j ? track_value(j->tracks[0], 16.0) : -99.0);
    }
  }
  {
    ExtraMotion em;
    em.kind = "walk";
    AnimObj ao;
    ao.end = 32.0;
    ao.tracks.push_back(ramp(J_ROTX, 0.0, 0.0, 32));
    ao.tracks.push_back(ramp(J_TRAZ, 0.0, 0.0, 32));
    ao.tracks.push_back(ramp(J_ROTY, 0.0, 0.0, 32));
    em.anim.set_joint(3, ao);
    AnimObj ao2;
    ao2.end = 32.0;
    ao2.tracks.push_back(ramp(J_ROTX, 0.0, 0.0, 32));
    em.anim.set_joint(2, ao2);
    std::vector<ExtraMotion> v{em};
    auto pr = prune_extra_motions(v, with, 10.0);
    CHECK(pr.size() == 1 && pr[0].anim.joint(3) == nullptr, "pruned joint 3 gone");
    CHECK(pr.size() == 1 && pr[0].anim.joint(2) && pr[0].anim.joint(2)->tracks.size() == 1, "joint 2's track kept");
  }
  {
    std::vector<double> pts = {-1, 0, -1, 1, 2, 1};
    CHECK(std::fabs(body_stride(pts, 1, 2) - 2.0) < 1e-9, "ball stride %g", body_stride(pts, 1, 2));
    std::vector<double> tall = {0, 0, 0, 0, 3, 0.1};
    CHECK(std::fabs(body_stride(tall, 1, 2) - 2.01) < 1e-6, "tall stride %g", body_stride(tall, 1, 2));
  }
  {
    const int frames = 40, n = 3;
    std::vector<double> pts((size_t)frames * n * 3, 0.0);
    for (int f = 0; f < frames; f++) {
      for (int foot = 0; foot < 2; foot++) {
        int ph = (f + foot * 20) % frames;
        double y, z;
        if (ph < 24) { y = 0.0; z = 3.0 - 6.0 * ph / 23.0; }
        else { y = 1.0; z = -3.0 + 6.0 * (ph - 24) / 15.0; }
        double* p = &pts[((size_t)f * n + foot) * 3];
        p[0] = foot ? -1 : 1, p[1] = y, p[2] = z;
      }
      double* h = &pts[((size_t)f * n + 2) * 3];
      h[0] = 0, h[1] = 5.0, h[2] = 0;
    }
    double s = foot_stride(pts, frames, n);
    CHECK(std::fabs(s - 10.0) < 0.01, "stride %g, wanted 10", s);
  }
  std::printf(fails ? "%d check(s) FAILED\n" : "all passed\n", fails);
  return fails ? 1 : 0;
}
