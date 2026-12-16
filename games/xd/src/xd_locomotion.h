#ifndef XD_LOCOMOTION_H
#define XD_LOCOMOTION_H

#include "xd_pack_motions.h"

struct _GSmodel;

namespace xd::puppet::legs {
struct Rig;
Rig* Create();
void Destroy(Rig* rig);
void Attach(Rig* rig, _GSmodel* model, int species, int national, bool upright, bool measureOnly);
void Detach(Rig* rig);
int Kind(const Rig* rig);
float Step(Rig* rig, float walkedModel, float blend, float scale);
void HopPhase(Rig* rig, float phase);
float RootScale(_GSmodel* model);
void CrossFade(Rig* rig, int frames);
float PackFootRatio(Rig* rig, bool reset);
void MotionPlaying(Rig* rig, float frames, int slot);
float PackGroundPerFrame(Rig* rig, int slot);
bool Pending(const Rig* rig);
}

namespace xd::locomotion {

struct Vec3 {
  float x, y, z;
};

class Walker {
 public:
  Walker();
  ~Walker();
  Walker(const Walker&) = delete;
  Walker& operator=(const Walker&) = delete;

  void Attach(_GSmodel* model, int species, int national, float scale, float height, float hero, bool upright, bool hover, const char* who);
  void Detach();
  void SetSize(float scale, float height) { scale_ = scale, height_ = height; }
  void Step(float d, Vec3& pos, Vec3& rot, Vec3& scale, bool oldRule = false);

  bool HasWalk() const { return hasWalk_; }
  bool HasRun() const { return hasRun_; }
  int Playing() const { return playing_; }
  float Move() const { return move_; }
  float Speed() const { return speed_; }
  _GSmodel* Model() const { return model_; }

 private:
  xd::puppet::legs::Rig* rig_ = nullptr;
  _GSmodel* model_ = nullptr;
  int species_ = 0;
  const char* who_ = "";
  float scale_ = 1.0f, height_ = 6.0f, hero_ = 17.0f, rootScale_ = 1.0f;
  bool upright_ = false, hover_ = false;
  int national_ = 0;
  int gait_ = -1;
  float roll_ = 0.0f;
  float phase_ = 0.0f, move_ = 0.0f, speed_ = 0.0f, time_ = 0.0f, rate_ = 1.0f;
  bool hasWalk_ = false, hasRun_ = false;
  xd::motions::Info walk_, run_;
  int playing_ = 0;
  int still_ = 0;
  float waitRate_ = 0.5f;
  float packRate_ = 0.5f;
  int runVote_ = 0;
  float runMix_ = 0.0f;
  float strideFix_[2] = {1.0f, 1.0f};
  int floor_ = -1;
  void* root_ = nullptr;
};

bool ModelStillThere(_GSmodel* model, int floor, void* root);
int CurrentFloor();
void* RootJoint(_GSmodel* model);

}

#endif
