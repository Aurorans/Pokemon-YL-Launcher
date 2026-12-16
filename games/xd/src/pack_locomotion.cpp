#include "xd_locomotion.h"
#include "xd_pokedex.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

extern "C" {
void GSmodelSetAnimRate(_GSmodel* model, float rate);
float GSmodelGetAnimRate(_GSmodel* model);
float GSmodelGetAnimFrame(_GSmodel* model);
uint32_t PortVI_GetFlipCount(void);
int32_t GSfloorGetCurrent(void);
}

namespace xd::locomotion {

namespace {
struct ModelHead {
  uint32_t flags;
  void* next;
  void* set;
  void* jobj;
};
}

int CurrentFloor() { return static_cast<int>(GSfloorGetCurrent()); }
void* RootJoint(_GSmodel* model) {
  return model != nullptr ? reinterpret_cast<const ModelHead*>(model)->jobj : nullptr;
}
bool ModelStillThere(_GSmodel* model, int floor, void* root) {
  return model != nullptr && CurrentFloor() == floor && RootJoint(model) == root;
}

namespace {
constexpr int kSlither[] = {23, 24, 95, 147, 148, 206, 208, 336, 350, 384, 497, 602, 603, 604, 0};
constexpr int kRoll[] = {100, 101, 204, 205, 363, 364, 0};
bool Listed(const int* table, int national) {
  for (; *table != 0; table++)
    if (*table == national) return true;
  return false;
}
struct KeptFix { float fix[2] = {1.0f, 1.0f}; int seen[2] = {0, 0}; };
std::map<int, KeptFix>& KeptFixes() {
  static std::map<int, KeptFix> m;
  return m;
}
}

Walker::Walker() = default;
Walker::~Walker() {
  Detach();
  xd::puppet::legs::Destroy(rig_);
}

void Walker::Attach(_GSmodel* model, int species, int national, float scale, float height, float hero, bool upright, bool hover, const char* who) {
  Detach();
  if (national <= 0)
    for (const engine::pokedex::Species& sp : xd::pokedex::All())
      if (static_cast<int>(sp.index) == species) national = sp.national;
  national_ = national;
  model_ = model, species_ = species, who_ = who != nullptr ? who : "";
  floor_ = CurrentFloor(), root_ = RootJoint(model);
  scale_ = scale, height_ = height, hero_ = hero, upright_ = upright, hover_ = hover, roll_ = 0.0f;
  phase_ = move_ = speed_ = time_ = 0.0f, rate_ = 1.0f;
  waitRate_ = GSmodelGetAnimRate(model);
  static const bool packOff = [] { const char* e = std::getenv("XD_FOLLOWER_PACK_MOTIONS"); return e != nullptr && e[0] == '0'; }();
  hasWalk_ = !packOff && xd::motions::Has(model, "walk", &walk_);
  hasRun_ = !packOff && xd::motions::Has(model, "run", &run_);
  playing_ = 0, still_ = 0, packRate_ = 0.5f, runVote_ = 0, runMix_ = 0.0f, strideFix_[0] = strideFix_[1] = 1.0f;
  if (const auto k = KeptFixes().find(species); k != KeptFixes().end()) strideFix_[0] = k->second.fix[0], strideFix_[1] = k->second.fix[1];
  rootScale_ = xd::puppet::legs::RootScale(model);
  if (hasWalk_ || hasRun_)
    std::fprintf(stderr, "[%s] species %d: the pack model keeps its own%s%s (walk %.1f frames stride %.2f, run %.1f frames stride %.2f, root scale %.2f)%s\n", who_, species,
                 hasWalk_ ? " walk" : "", hasRun_ ? " run" : "", walk_.frames, walk_.stride, run_.frames, run_.stride, rootScale_,
                 hasWalk_ ? ": played instead of the legs" : ": the run only while it runs, the port's legs while it walks");
  if (rig_ == nullptr) rig_ = xd::puppet::legs::Create();
  xd::puppet::legs::Attach(rig_, model, species, national, upright, hasWalk_);
}

void Walker::Detach() {
  xd::puppet::legs::Detach(rig_);
  model_ = nullptr, hasWalk_ = hasRun_ = false, playing_ = 0;
}

void Walker::Step(float d, Vec3& p, Vec3& r, Vec3& s, bool oldRule) {
  if (model_ == nullptr) return;
  if (!ModelStillThere(model_, floor_, root_)) {
    std::fprintf(stderr, "[%s] species %d: its model went with its room (room 0x%X, now 0x%X): let go\n", who_, species_,
                 static_cast<unsigned>(floor_), static_cast<unsigned>(CurrentFloor()));
    Detach();
    return;
  }
  static const bool hop = [] { const char* e = std::getenv("XD_PUPPET_GAIT"); return e != nullptr && std::strcmp(e, "hop") == 0; }();
  const bool moving = d > 0.05f;
  if (hop) {
    if (moving) phase_ += d * 0.45f * std::sqrt(11.0f / height_);
    else phase_ = 0.0f;
    p.y += moving ? 1.6f * (height_ / 11.0f) * std::fabs(std::sin(phase_)) : 0.0f;
  } else {
    move_ += ((moving ? 1.0f : 0.0f) - move_) * 0.2f;
    speed_ += (std::fmin(d / 2.0f, 1.0f) - speed_) * 0.2f;
    const float heavy = oldRule ? 0.0f : std::fmax(0.0f, std::fmin(1.0f, height_ / hero_ - 1.0f));
    const float lift = 1.0f - 0.75f * heavy;
    phase_ += d * 0.9f * std::sqrt(6.0f / height_);
    time_ += 1.0f;
    const float c = std::cos(2.0f * phase_);
    const bool packWalk = hasWalk_ && !hover_;
    const bool runOnly = hasRun_ && !hasWalk_ && !hover_;
    static const float tune = [] { const char* e = std::getenv("XD_PACK_RATE_SCALE"); return e != nullptr ? static_cast<float>(std::atof(e)) : 1.0f; }();
    if (packWalk || runOnly) {
      still_ = moving ? 0 : still_ + 1;
      int want = playing_;
      if (still_ >= 4) want = 0;
      else if (d > 3.0f) want = playing_;
      else if (packWalk && moving) {
        static const bool bySpeed = [] { const char* e = std::getenv("XD_PACK_PICK"); return e == nullptr || std::strcmp(e, "rate") != 0; }();
        if (bySpeed) {
          if (hasRun_ && d > 1.15f) want = 2;
          else if (!hasRun_ || d < 0.95f || playing_ == 0) want = 1;
        } else if (!hasRun_) want = 1;
        else {
          const float sc = scale_ * rootScale_;
          const float rw = strideFix_[0] * tune * xd::motions::RateFor(walk_, std::fmax(d, 0.2f), sc);
          const float rr = strideFix_[1] * tune * xd::motions::RateFor(run_, std::fmax(d, 0.2f), sc);
          const float cw = std::fabs(std::log(std::fmax(rw, 1e-3f) / 0.5f)), cr = std::fabs(std::log(std::fmax(rr, 1e-3f) / 0.5f));
          const int better = cr < cw ? 2 : 1;
          if (playing_ == 0) want = better, runVote_ = 0;
          else if (better != playing_ && std::fabs(cw - cr) > 0.25f) {
            want = ++runVote_ >= 4 ? better : playing_;
          } else runVote_ = 0, want = playing_;
          if (want != playing_) runVote_ = 0;
        }
      } else if (runOnly) {
        const float r0 = strideFix_[1] * tune * xd::motions::RateFor(run_, std::fmax(d, 0.2f), scale_ * rootScale_);
        const bool natural = playing_ == 2 ? (d >= 0.95f && r0 >= 0.26f && r0 <= 1.2f) : (d > 1.1f && r0 >= 0.32f && r0 <= 1.05f);
        runVote_ = natural ? runVote_ + 1 : 0;
        static const bool speedLog = std::getenv("XD_PACK_LOG") != nullptr;
        if (speedLog) std::fprintf(stderr, "[%s] run-only flip %u speed %.3f run rate %.3f%s\n", who_, PortVI_GetFlipCount(), d, r0, natural ? " (in range)" : "");
        want = playing_ == 2 ? (natural || runVote_ > 0 ? 2 : 0) : (runVote_ >= 6 ? 2 : 0);
        static const bool round6 = [] { const char* e = std::getenv("XD_PACK_RUN_AT_WALK"); return e != nullptr && e[0] == '1'; }();
        if (round6) want = moving ? 2 : (playing_ == 2 && still_ < 4 ? 2 : 0);
      }
      if (want != playing_) {
        xd::puppet::legs::CrossFade(rig_, want == 0 || playing_ == 0 ? 10 : 8);
        xd::puppet::legs::PackFootRatio(rig_, true);
        if (want == 0) xd::motions::Stop(model_, 0), GSmodelSetAnimRate(model_, waitRate_), rate_ = -1.0f;
        else xd::motions::Play(model_, want == 2 ? "run" : "walk", packRate_);
        xd::puppet::legs::MotionPlaying(rig_, want == 0 ? 0.0f : want == 2 ? run_.frames : walk_.frames, want == 2 ? 1 : 0);
        std::fprintf(stderr, "[%s] pack motion: %s (speed %.2f a frame)\n", who_, want == 0 ? (runOnly ? "legs / wait" : "wait") : want == 2 ? "run" : "walk", d);
        playing_ = want;
      }
      if (playing_ != 0) {
        const xd::motions::Info& info = playing_ == 2 ? run_ : walk_;
        float& fix = strideFix_[playing_ == 2 ? 1 : 0];
        static const bool fixOff = [] { const char* e = std::getenv("XD_PACK_STRIDE_FIX"); return e != nullptr && e[0] == '0'; }();
        static const bool fixOld = [] { const char* e = std::getenv("XD_PACK_STRIDE_FIX"); return e != nullptr && std::strcmp(e, "old") == 0; }();
        if (const float g = fixOff || fixOld ? 0.0f : xd::puppet::legs::PackGroundPerFrame(rig_, playing_ == 2 ? 1 : 0); g > 0.0f && info.stride > 0.0f && info.frames > 0.0f) {
          KeptFix& kept = KeptFixes()[species_];
          const int i = playing_ == 2 ? 1 : 0;
          const float now = std::fmax(0.33f, std::fmin(3.0f, info.stride / (g * info.frames)));
          static const bool runFirst = [] { const char* e = std::getenv("XD_PACK_RUN_FIRST"); return e == nullptr || e[0] != '0'; }();
          if (kept.seen[i] == 1 || (runFirst && i == 1 && kept.seen[i] == 0)) fix = now;
          else if (kept.seen[i] > 1) fix = 0.6f * fix + 0.4f * now;
          kept.fix[i] = fix, kept.seen[i]++;
          std::fprintf(stderr, "[%s] pack %s: ground %.3f a motion frame (stride %.2f, stored %.2f): rate fix now %.2f\n", who_, playing_ == 2 ? "run" : "walk", g,
                       g * info.frames, info.stride, fix);
        }
        if (const float k = fixOld ? xd::puppet::legs::PackFootRatio(rig_, false) : 0.0f; k > 0.0f) {
          const float step = std::sqrt(1.0f / std::fmax(0.2f, std::fmin(5.0f, k)));
          fix = std::fmax(0.33f, std::fmin(3.0f, fix * step));
          std::fprintf(stderr, "[%s] pack %s: planted feet at %.2f of the body's speed: rate fix now %.2f\n", who_, playing_ == 2 ? "run" : "walk", k, fix);
        }
        const float want_rate = std::fmax(0.1f, std::fmin(5.0f, fix * tune * xd::motions::RateFor(info, std::fmax(d, 0.2f), scale_ * rootScale_)));
        packRate_ += (want_rate - packRate_) * 0.25f;
        GSmodelSetAnimRate(model_, packRate_);
        static const bool packLog = std::getenv("XD_PACK_LOG") != nullptr;
        if (packLog) std::fprintf(stderr, "[%s] pack %s frame %.2f rate %.3f speed %.3f\n", who_, playing_ == 2 ? "run" : "walk", GSmodelGetAnimFrame(model_), packRate_, d);
      }
    }
    runMix_ += ((runOnly && playing_ == 2 ? 1.0f : 0.0f) - runMix_) * 0.2f;
    const bool pack = packWalk || (runOnly && playing_ == 2);
    const float mv = packWalk ? 0.0f : move_ * (1.0f - runMix_);
    const int legKind = xd::puppet::legs::Kind(rig_);
    const bool legless = legKind == 0 && !hover_ && !pack && !xd::puppet::legs::Pending(rig_);
    xd::puppet::legs::HopPhase(rig_, phase_);
    const float legBob = hover_ ? 0.0f : xd::puppet::legs::Step(rig_, d / std::fmax(scale_, 1e-3f), pack ? 0.0f : mv, scale_);
    if (pack) r.x += move_ * 0.03f * speed_ * (packWalk ? 1.0f : runMix_);
    {
      const int gait = packWalk ? -2 : (!hover_ && legKind != 0 && legKind != 3) ? -3 : hover_ ? 1
                       : (legless && Listed(kSlither, national_)) ? 2
                       : (legless && Listed(kRoll, national_)) ? 3 : 0;
      if (gait != gait_ && !(legKind == 0 && xd::puppet::legs::Pending(rig_))) {
        gait_ = gait;
        std::fprintf(stderr, "[%s] species %d: gait %s (legs kind %d, national %d)\n", who_, species_,
                     gait == -2 ? "the pack's walk" : gait == -3 ? "the legs" : gait == 1 ? "glide (floats)" : gait == 2 ? "slither (legless snake / worm)" : gait == 3 ? "roll (ball)" : "whole-body trot", legKind, national_);
      }
    }
    if (packWalk) {
    } else if (!hover_ && legKind != 0 && legKind != 3) {
      if (!pack) p.y += legBob * scale_;
      r.x += mv * 0.03f * speed_;
    } else if (hover_) {
      p.y += height_ * (0.04f + 0.015f * speed_ * move_) * std::sin(time_ * 0.1f);
      r.x += 0.18f * speed_ * move_;
      r.z += 0.05f * move_ * std::sin(time_ * 0.07f);
    } else if (legless && Listed(kSlither, national_)) {
      const float sw = std::sin(phase_ * 1.3f);
      r.y += mv * (0.16f + 0.08f * speed_) * sw;
      s.z *= 1.0f + mv * 0.03f * std::cos(phase_ * 2.6f);
      s.x *= 1.0f - mv * 0.015f * std::cos(phase_ * 2.6f);
    } else if (legless && Listed(kRoll, national_)) {
      const float cy = 0.5f * height_;
      roll_ += d / std::fmax(cy, 1e-3f);
      const float a = std::fmod(roll_, 6.2831853f);
      static const bool rollLog = std::getenv("XD_PACK_LOG") != nullptr;
      if (rollLog) std::fprintf(stderr, "[%s] roll: moved %.3f, turned %.3f rad\n", who_, d, a);
      r.x += a;
      const float ly = cy * (1.0f - std::cos(a)), lz = -cy * std::sin(a);
      const float yaw = r.y, sy = std::sin(yaw), cyw = std::cos(yaw);
      p.y += ly;
      p.x += sy * lz;
      p.z += cyw * lz;
    } else {
      const float arc = std::sin(phase_) * std::sin(phase_);
      if (upright_ && legKind != 3) {
        p.y += lift * mv * height_ * (0.035f + 0.025f * speed_) * arc;
        r.x += mv * 0.05f * speed_;
        r.z += mv * 0.05f * std::sin(phase_);
      } else if (legKind == 3) {
        p.y += lift * mv * height_ * (0.07f + 0.04f * speed_) * arc;
        r.x += mv * 0.04f * speed_ + lift * mv * 0.07f * std::sin(2.0f * phase_);
        s.y *= 1.0f + lift * mv * 0.05f * c;
        s.x *= 1.0f - lift * mv * 0.025f * c;
        s.z *= 1.0f - lift * mv * 0.025f * c;
      } else {
        p.y += lift * mv * height_ * (0.04f + 0.03f * speed_) * arc;
        r.x += mv * 0.05f * speed_ + lift * mv * 0.04f * std::sin(2.0f * phase_);
        s.y *= 1.0f + lift * mv * 0.03f * c;
        s.x *= 1.0f - lift * mv * 0.015f * c;
        s.z *= 1.0f - lift * mv * 0.015f * c;
      }
    }
    const float rate = 1.0f + (0.4f - 0.25f * heavy) * speed_ * mv;
    if (!pack && std::fabs(rate - rate_) > 0.03f) GSmodelSetAnimRate(model_, rate_ = rate);
  }
}

}
