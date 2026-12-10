#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct GSgfxLayer;
GSgfxLayer* GSgfxLayerPrerender();
void GSgfxLayerBuildRenderList();
extern "C" {
struct _GScamera;
_GScamera* GScameraGetActiveCamera(void);
float (*GScameraGetMatrixPtr(_GScamera* camera))[4];
uint8_t GScameraIsAnimating(_GScamera* camera);
void GScameraLoadActiveCameraMatrix(int32_t id);
void PortInput_HideSubstick(bool on);
void PortInput_DeliveredSubstick(int port, int* x, int* y);
struct PortOrbitVec { float x, y, z; };
void* peopleGet(uint32_t group, uint32_t id);
void peopleGetPos(int32_t group, int32_t id, PortOrbitVec* out);
}

namespace {
std::atomic<bool> sWanted{false};
std::atomic<bool> sSnap{false};
float sYaw = 0.f, sPitch = 0.f;
constexpr float kYawMax = 45.f, kPitchUp = 30.f, kPitchDown = 12.f;
constexpr float kEase = 7.f;
constexpr int kDead = 24;
constexpr float kPivotUp = 12.f;

bool sTurned = false;
_GScamera* sCam = nullptr;
float sGame[3][4];

bool Log() {
  static const bool on = std::getenv("XD_ARENA_CAMERA_LOG") != nullptr;
  return on;
}

float Axis(int v) {
  if (v > -kDead && v < kDead) return 0.f;
  return std::clamp(static_cast<float>(v) / 100.f, -1.f, 1.f);
}

bool Step() {
  if (sSnap.exchange(false)) sYaw = sPitch = 0.f;
  const bool wanted = sWanted.load(std::memory_order_acquire);
  if (!wanted && sYaw == 0.f && sPitch == 0.f) return false;
  float ty = 0.f, tp = 0.f;
  if (wanted) {
    int x = 0, y = 0;
    PortInput_DeliveredSubstick(0, &x, &y);
    ty = Axis(x) * kYawMax;
    const float up = Axis(y);
    tp = up > 0.f ? up * kPitchUp : up * kPitchDown;
  }
  const float k = 1.f - std::exp(-kEase / 30.f);
  sYaw += (ty - sYaw) * k;
  sPitch += (tp - sPitch) * k;
  if (std::fabs(sYaw - ty) < 0.05f) sYaw = ty;
  if (std::fabs(sPitch - tp) < 0.05f) sPitch = tp;
  return sYaw != 0.f || sPitch != 0.f;
}

void Mul(const float a[3][4], const float b[3][4], float out[3][4]) {
  float r[3][4];
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 4; j++) {
      r[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j] + (j == 3 ? a[i][3] : 0.f);
    }
  }
  std::memcpy(out, r, sizeof(r));
}

void RotAbout(float ax, float ay, float az, float deg, const float p[3], float out[3][4]) {
  const float t = deg * 3.14159265f / 180.f, c = std::cos(t), s = std::sin(t), C = 1.f - c;
  const float R[3][3] = {{c + ax * ax * C, ax * ay * C - az * s, ax * az * C + ay * s},
                         {ay * ax * C + az * s, c + ay * ay * C, ay * az * C - ax * s},
                         {az * ax * C - ay * s, az * ay * C + ax * s, c + az * az * C}};
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) out[i][j] = R[i][j];
    out[i][3] = p[i] - (R[i][0] * p[0] + R[i][1] * p[1] + R[i][2] * p[2]);
  }
}

void Begin() {
  if (!Step()) return;
  _GScamera* cam = GScameraGetActiveCamera();
  if (cam == nullptr || GScameraIsAnimating(cam) || peopleGet(0, 0x64) == nullptr) return;
  PortOrbitVec h{0, 0, 0};
  peopleGetPos(0, 0x64, &h);
  float (*v)[4] = GScameraGetMatrixPtr(cam);
  std::memcpy(sGame, v, sizeof(sGame));
  const float p[3] = {h.x, h.y + kPivotUp, h.z};
  float rx = v[0][0], rz = v[0][2];
  const float rl = std::sqrt(rx * rx + rz * rz);
  if (rl < 1e-4f) return;
  rx /= rl, rz /= rl;
  float yaw[3][4], pitch[3][4], m[3][4], out[3][4];
  RotAbout(0.f, 1.f, 0.f, sYaw, p, yaw);
  RotAbout(rx, 0.f, rz, sPitch, p, pitch);
  Mul(pitch, yaw, m);
  Mul(sGame, m, out);
  std::memcpy(v, out, sizeof(out));
  sCam = cam;
  sTurned = true;
  static bool logged = false;
  if (Log() && !logged) logged = true, std::fprintf(stderr, "[arena camera] the picture is drawn from the turned camera (yaw %.1f, pitch %.1f)\n", sYaw, sPitch);
}

void End() {
  if (!sTurned) return;
  sTurned = false;
  if (GScameraGetActiveCamera() == sCam) {
    std::memcpy(GScameraGetMatrixPtr(sCam), sGame, sizeof(sGame));
    GScameraLoadActiveCameraMatrix(-1);
  }
  sCam = nullptr;
}
}

GSgfxLayer* PortXD_LayerPrerender() {
  Begin();
  return GSgfxLayerPrerender();
}

void PortXD_LayerBuildRenderList() {
  GSgfxLayerBuildRenderList();
  End();
}

extern "C" void PortXD_OrbitCameraSet(bool on, bool snap) {
  PortInput_HideSubstick(on);
  if (sWanted.exchange(on) != on) std::fprintf(stderr, "[arena camera] %s\n", on ? "on: the C stick moves the camera" : "off");
  if (snap) sSnap.store(true);
}

extern "C" float PortXD_OrbitCullWide(void) {
  return sWanted.load(std::memory_order_relaxed) || sYaw != 0.f || sPitch != 0.f ? 2.6f : 1.f;
}
