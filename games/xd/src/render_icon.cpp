#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincodec.h>
#else
#include <png.h>
#include <unistd.h>
#endif

#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/gx/GXAurora.h>

extern "C" {
void GSlightSetupLights(void* cobj);
void GSlightDeleteCurrentAll(void);
void HSD_LObjAddCurrentAll(void* lobj);
void HSD_LObjSetupInit(void* cobj);
void HSD_LObjGetColor(void* lobj, GXColor* color);
}
enum GSgfxLayerID {};
enum GSgfxLayerType {};
#include <game/gsgfxlayer.h>
struct GSgfxLayer : public GSgfxLayerData {};
#include <game/gsmodellayout.h>
#include <game/effects.h>

#include <port_disc.h>
#include "xd_gen4.h"
#include "xd_pack_motions.h"
extern "C" int PortXD_SpeciesIndexOfNational(int national);
#include <port_user_folder.h>
#ifdef __ANDROID__
#include <port_android_convert.h>
#endif

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <vector>

extern "C" {
void (*PortInput_SetFrameHook(void (*hook)(uint32_t frame)))(uint32_t frame);

struct _GSmodel;
struct GScamera;
struct GSlight;
struct GSbound;
struct GSthread;
void GSmodelDrawModel(_GSmodel* model, GSgfxLayer* layer, int pass);
GSbound* GSmodelGetBound(_GSmodel* model);
void GSboundGetMinMax(GSbound* b, Vec* min, Vec* max, bool scale, bool rot, bool trans, bool ignoreRoot);
void GSmodelSetRenderCamera(_GSmodel* model, GScamera* camera);
void GSmodelSetRenderLayer(_GSmodel* model, s32 count, s32* layers);
void GSmodelSetFogState(_GSmodel* model, u8 opa, u8 xlu);
void GSmodelSetBoundCheck(_GSmodel* model, u8 enable);
u32 GSmodelCanAnimate(_GSmodel* model);
void GSmodelSetAnimIndex(_GSmodel* model, u32 index);
void GSmodelSetAnimFrame(_GSmodel* model, f32 frame);
void GSmodelSetAnimRate(_GSmodel* model, f32 rate);
void GSmodelStopTexAnimation(_GSmodel* model);
void GSmodelSetTexAnimFrame(_GSmodel* model, f32 frame);
void GSmodelSetTexAnimRate(_GSmodel* model, f32 rate);
f32 GSmodelGetAnimFrameCount(_GSmodel* model, u32 index);
void GSmodelStartAnimation(_GSmodel* model);
GScamera* GScameraCreate(void);
void GScameraSetPerspective(GScamera* camera, f32 fov, f32 aspect, f32 nearZ, f32 farZ);
void GScameraSetPosition(GScamera* camera, f32* position);
void GScameraLookAt(GScamera* camera, f32* up, f32* interest);
void GScameraSetViewport(GScamera* camera, u8 enable, f32 x0, f32 y0, f32 x1, f32 y1);
void GScameraSetScissor(GScamera* camera, u8 enable, s16 x, s16 y, s16 w, s16 h);
void GScameraLoadActiveCameraMatrix(int layerId);
GSlight* GSlightCreate(void);
void GSlightSetType(GSlight* light, s32 type);
void GSlightSetColor(GSlight* light, const GXColor* color);
void GSlightSetPosition(GSlight* light, f32* position);
void GSlightSetTarget(GSlight* light, f32* target);
void GSlightSetActive(GSlight* light, u8 active);
void* GSresGetResourceAllGroup(u32 id);
GSthread* GSthreadCreate(u8 affinity, u32 group, u32 stackSize, u8 usesFPU, u8 autoStart, void* entry);
s32 GSfloorGetCurrentFloorGroupID(void);
void* Sequence_LoadPokemon(u16 id, u32 variant, bool rare);
uintptr_t pokemonGetStatus(void* pokemon, u16 id, u16 kind, u16 index);
void* Sequence_LoadTrainer(u16 id);
_GSmodel* Sequence_GetGSmodel(void* seq);
void Sequence_SetVisibility(void* seq, bool visible);
void Sequence_DoAnimation(void* seq, int index);
void Sequence_Free(void* seq);
void GSfsysFreeCache(s32 group);
}

extern "C" {
struct IconPkxEntry {
  u32 a, b;
};
extern IconPkxEntry pokemon_pkx_data[];
extern u32 pokemon_pkx_data_number;
}

namespace {

constexpr int kPassOpa = 0, kPassXlu = 1;
constexpr u32 kTitleModels = 0x22141000;
constexpr s32 kHiddenLayer = 0xFE;
constexpr int kLayerBackground = 0, kLayerFilter = 6, kLayerLast = 7;

enum class Kind { Logo, Title, Pokemon, Trainer, Scene, LugiaSky, DuelSky };
struct Job {
  Kind kind;
  int number = 0;
  bool shiny = false;
  int anim = -1;
  bool face = false;
  float texFrame = 0.f;
  float faceAt[6] = {0.f, 0.f, 0.f, 1.f, 18.f, 6.f};
  bool head = false;
  std::string name;
  void* sequence = nullptr;
  _GSmodel* model = nullptr;
  bool refined = false;
  bool species = false;
  bool offer = false;
  bool row = false;
  bool failed = false;
  bool posed = false;
  bool retried = false;
  int tries = 0;
  u32 fileGroup = 0;
  std::string note;
  std::vector<uint8_t> rgba;
  int width = 0, height = 0;
  bool strip = false;
  int stripLoop = 0, stripStep = 2, stripCount = 0, stripIdx = 0, stripBad = 0;
  float stripWiden = 1.25f;
  bool stripWidened = false;
  std::vector<std::vector<uint8_t>> stripFrames;
  std::string motion;
  float motionFrames = 0.f, motionStride = 0.f;
};

std::vector<Job> sJobs;
void WriteOfferPicture(Job& job);
size_t sCurrent = 0;
u32 sFreeCacheGroup = 0;
void* sFreeLater = nullptr;
std::string sIconDir, sBgDir, sOfferDir;
int sSize = 1024;
void (*sPrevious)(uint32_t) = nullptr;
bool sStarted = false;
uint32_t sTitleSince = 0;
GSthread* sLoader = nullptr;
GScamera* sCamera = nullptr;
GSlight* sLights[3] = {};
AuroraReadbackStream sStreams[3] = {};
std::vector<uint8_t> sPixels[2];
int sMade = 0, sFailed = 0;
FILE* sReport = nullptr;

enum class Step { Boot, Load, Loading, Settle, StripWait, Armed, Drawn, Next } sStep = Step::Boot;
uint32_t sStepFrame = 0;
uint32_t sFrame = 0;
bool sDrawnThisFrame = false;
int sScreenPhase = 0;
int sModelPhase = 0;

struct View {
  Vec target, dir;
  float dist, fov, r;
} sView;

void finish(int code) {
  std::fprintf(stderr, "[render icon] done: %d made, %d failed (exit %d)\n", sMade, sFailed, code);
  if (sReport != nullptr) std::fclose(sReport);
#ifdef __ANDROID__
  PortAndroid_DrawProcessFinished(code);
#endif
  std::fflush(stdout);
  std::fflush(stderr);
  std::_Exit(code);
}

#if defined(_WIN32)
constexpr const char* kSep = "\\";
std::wstring Widen(const std::string& s) {
  std::wstring w(s.size() + 1, L'\0');
  const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), (int)w.size());
  w.resize(n > 0 ? n - 1 : 0);
  return w;
}
std::filesystem::path PathOf(const std::string& utf8) { return std::filesystem::path(Widen(utf8)); }
#else
constexpr const char* kSep = "/";
std::filesystem::path PathOf(const std::string& utf8) {
  return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(utf8.data()), utf8.size()));
}
#endif

#if !defined(_WIN32)
bool WritePng(const std::string& path, int width, int height, const std::vector<uint8_t>& rgba) {
  const std::filesystem::path final = PathOf(path);
  std::filesystem::path temp = final;
  temp += ".part";
  png_image image{};
  image.version = PNG_IMAGE_VERSION;
  image.width = static_cast<png_uint_32>(width);
  image.height = static_cast<png_uint_32>(height);
  image.format = PNG_FORMAT_RGBA;
  bool ok = png_image_write_to_file(&image, temp.c_str(), 0, rgba.data(), width * 4, nullptr) != 0;
  std::error_code ec;
  if (ok) {
    std::filesystem::rename(temp, final, ec);
    ok = !ec;
  }
  if (!ok) std::filesystem::remove(temp, ec);
  return ok;
}
#else
bool WritePng(const std::string& path, int width, int height, const std::vector<uint8_t>& rgba) {
  std::vector<uint8_t> bgra(rgba.size());
  for (size_t i = 0; i + 3 < rgba.size(); i += 4) {
    bgra[i] = rgba[i + 2], bgra[i + 1] = rgba[i + 1], bgra[i + 2] = rgba[i], bgra[i + 3] = rgba[i + 3];
  }
  const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  IWICImagingFactory* factory = nullptr;
  IWICStream* stream = nullptr;
  IWICBitmapEncoder* encoder = nullptr;
  IWICBitmapFrameEncode* frame = nullptr;
  WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
  const std::wstring final = Widen(path), temp = final + L".part";
  bool ok = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
            SUCCEEDED(factory->CreateStream(&stream)) &&
            SUCCEEDED(stream->InitializeFromFilename(temp.c_str(), GENERIC_WRITE)) &&
            SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
            SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
            SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
            SUCCEEDED(frame->SetSize(width, height)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
            IsEqualGUID(format, GUID_WICPixelFormat32bppBGRA) &&
            SUCCEEDED(frame->WritePixels(height, width * 4, (UINT)bgra.size(), bgra.data())) &&
            SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
  if (frame) frame->Release();
  if (encoder) encoder->Release();
  if (stream) stream->Release();
  if (factory) factory->Release();
  if (SUCCEEDED(com)) CoUninitialize();
  ok = ok && MoveFileExW(temp.c_str(), final.c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE;
  if (!ok) DeleteFileW(temp.c_str());
  return ok;
}
#endif

std::vector<float> Unblend(const std::vector<uint8_t>& black, const std::vector<uint8_t>& white, int n) {
  std::vector<float> out(static_cast<size_t>(n) * 4);
  for (int i = 0; i < n; i++) {
    const uint8_t* b = &black[static_cast<size_t>(i) * 4];
    const uint8_t* w = &white[static_cast<size_t>(i) * 4];
    float a = 0.f;
    for (int c = 0; c < 3; c++) a += 1.f - (w[c] - b[c]) / 255.f;
    a = std::clamp(a / 3.f, 0.f, 1.f);
    float* o = &out[static_cast<size_t>(i) * 4];
    o[0] = std::min(b[0] / 255.f, a), o[1] = std::min(b[1] / 255.f, a), o[2] = std::min(b[2] / 255.f, a), o[3] = a;
  }
  return out;
}

struct Rect {
  int x0, y0, x1, y1;
};

Rect Covered(const std::vector<float>& premul, int width, int rows) {
  Rect r{width, rows, -1, -1};
  for (int y = 0; y < rows; y++) {
    for (int x = 0; x < width; x++) {
      if (premul[(static_cast<size_t>(y) * width + x) * 4 + 3] > 1.5f / 255.f) {
        r.x0 = std::min(r.x0, x), r.y0 = std::min(r.y0, y), r.x1 = std::max(r.x1, x), r.y1 = std::max(r.y1, y);
      }
    }
  }
  return r;
}

std::vector<uint8_t> Resample(const std::vector<float>& premul, int width, int rows, float cx, float cy, float sideX,
                              float sideY, int outW, int outH) {
  std::vector<uint8_t> out(static_cast<size_t>(outW) * outH * 4, 0);
  const float stepX = sideX / outW, stepY = sideY / outH;
  for (int oy = 0; oy < outH; oy++) {
    const float sy0 = cy - sideY * 0.5f + oy * stepY, sy1 = sy0 + stepY;
    for (int ox = 0; ox < outW; ox++) {
      const float sx0 = cx - sideX * 0.5f + ox * stepX, sx1 = sx0 + stepX;
      float acc[4] = {}, wsum = 0.f;
      for (int y = (int)std::floor(sy0); y < (int)std::ceil(sy1); y++) {
        const float wy = std::min(sy1, y + 1.f) - std::max(sy0, (float)y);
        for (int x = (int)std::floor(sx0); x < (int)std::ceil(sx1); x++) {
          const float wgt = (std::min(sx1, x + 1.f) - std::max(sx0, (float)x)) * wy;
          wsum += wgt;
          if (x < 0 || y < 0 || x >= width || y >= rows) continue;
          const float* p = &premul[(static_cast<size_t>(y) * width + x) * 4];
          for (int c = 0; c < 4; c++) acc[c] += p[c] * wgt;
        }
      }
      uint8_t* o = &out[(static_cast<size_t>(oy) * outW + ox) * 4];
      if (wsum <= 0.f) continue;
      const float a = acc[3] / wsum;
      if (a <= 0.f) continue;
      for (int c = 0; c < 3; c++) o[c] = (uint8_t)std::lround(std::clamp(acc[c] / wsum / a, 0.f, 1.f) * 255.f);
      o[3] = (uint8_t)std::lround(std::clamp(a, 0.f, 1.f) * 255.f);
    }
  }
  return out;
}

bool ComposeIcon(const std::vector<float>& premul, int width, int rows, std::vector<uint8_t>& out, std::string& note) {
  const Rect r = Covered(premul, width, rows);
  if (r.x1 < 0) {
    note = "nothing was drawn";
    return false;
  }
  char buf[160];
  std::snprintf(buf, sizeof buf, "drawn area %dx%d of %dx%d%s", r.x1 - r.x0 + 1, r.y1 - r.y0 + 1, width, rows,
                (r.x0 == 0 || r.y0 == 0 || r.x1 == width - 1 || r.y1 == rows - 1) ? " (touches the edge: may be cut off)" : "");
  note = buf;
  const float side = std::max(r.x1 - r.x0 + 1, r.y1 - r.y0 + 1) * 1.06f;
  out = Resample(premul, width, rows, (r.x0 + r.x1 + 1) * 0.5f, (r.y0 + r.y1 + 1) * 0.5f, side, side, sSize, sSize);
  return true;
}

Vec Add(Vec a, Vec b, float s = 1.f) { return Vec{a.x + b.x * s, a.y + b.y * s, a.z + b.z * s}; }
Vec Cross(Vec a, Vec b) { return Vec{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec Normal(Vec v) {
  const float n = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
  return n > 0.f ? Vec{v.x / n, v.y / n, v.z / n} : Vec{0.f, 0.f, 1.f};
}

void ApplyView() {
  const View& v = sView;
  const Vec eye = Add(v.target, v.dir, v.dist);
  f32 e[3] = {eye.x, eye.y, eye.z};
  f32 up[3] = {0.f, 1.f, 0.f};
  f32 at[3] = {v.target.x, v.target.y, v.target.z};
  GScameraSetPerspective(sCamera, v.fov, 1.0f, std::max(v.dist - 2.f * v.r, v.dist * 0.01f), v.dist + 2.f * v.r);
  GScameraSetPosition(sCamera, e);
  GScameraLookAt(sCamera, up, at);
  const Vec right = Normal(Cross(Vec{0.f, 1.f, 0.f}, v.dir));
  const Vec key = Add(Add(Add(v.target, v.dir, v.dist), right, -0.8f * v.dist), Vec{0.f, 1.f, 0.f}, 0.9f * v.dist);
  const Vec rim = Add(Add(Add(v.target, v.dir, -0.6f * v.dist), right, 0.9f * v.dist), Vec{0.f, 1.f, 0.f}, 0.4f * v.dist);
  f32 k[3] = {key.x, key.y, key.z}, m[3] = {rim.x, rim.y, rim.z};
  GSlightSetPosition(sLights[1], k);
  GSlightSetTarget(sLights[1], at);
  GSlightSetPosition(sLights[2], m);
  GSlightSetTarget(sLights[2], at);
}

bool ReadBounds(_GSmodel* model, Vec* mn, Vec* mx) {
#if defined(_WIN32)
  __try {
    GSboundGetMinMax(GSmodelGetBound(model), mn, mx, true, true, true, false);
  } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
    return false;
  }
#else
  GSboundGetMinMax(GSmodelGetBound(model), mn, mx, true, true, true, false);
#endif
  return true;
}
int sBoundsRetries = 0;

bool AimAtBounds(_GSmodel* model, Vec dir) {
  Vec mn, mx;
  if (!ReadBounds(model, &mn, &mx)) return false;
  const float dx = mx.x - mn.x, dy = mx.y - mn.y, dz = mx.z - mn.z;
  if (!(mx.x >= mn.x) || dx + dy + dz < 1e-4f) return false;
  sView.target = Vec{(mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f, (mn.z + mx.z) * 0.5f};
  sView.dir = dir;
  sView.r = std::max(0.5f * std::sqrt(dx * dx + dy * dy + dz * dz), 0.01f);
  sView.fov = 30.f;
  sView.dist = sView.r / std::sin(sView.fov * 0.5f * 3.14159265f / 180.f) * 1.02f;
  ApplyView();
  return true;
}

void AimHead(const std::vector<float>& premul, int width, const Rect& r, int s) {
  View& v = sView;
  const float h = static_cast<float>(r.y1 - r.y0 + 1);
  float sx = 0.f, n = 0.f;
  for (int y = r.y0; y < r.y0 + std::max(1, static_cast<int>(h * 0.14f)); y++)
    for (int x = r.x0; x <= r.x1; x++)
      if (premul[(static_cast<size_t>(y) * width + x) * 4 + 3] > 0.2f) sx += x, n += 1.f;
  const float cx = n > 0.f ? sx / n + 0.5f : (r.x0 + r.x1 + 1) * 0.5f;
  const float cy = r.y0 + h * 0.14f;
  const float side = h * 0.31f;
  const float half = std::tan(v.fov * 0.5f * 3.14159265f / 180.f);
  const float perPixel = 2.f * v.dist * half / s;
  const Vec right = Normal(Cross(Vec{0.f, 1.f, 0.f}, v.dir));
  const Vec up = Cross(v.dir, right);
  v.target = Add(Add(v.target, right, (cx - s * 0.5f) * perPixel), up, -(cy - s * 0.5f) * perPixel);
  v.fov = 2.f * std::atan(half * side / (0.80f * s)) * 180.f / 3.14159265f;
  std::fprintf(stderr, "[render icon] head: figure %d,%d-%d,%d of %d; head at %.1f,%.1f, side %.1f px; view %.2f degrees\n", r.x0, r.y0, r.x1, r.y1, s, cx, cy, side, v.fov);
  ApplyView();
}

void AimTighter(const Rect& r, int s) {
  View& v = sView;
  const float half = std::tan(v.fov * 0.5f * 3.14159265f / 180.f);
  const float perPixel = 2.f * v.dist * half / s;
  const Vec right = Normal(Cross(Vec{0.f, 1.f, 0.f}, v.dir));
  const Vec up = Cross(v.dir, right);
  const float px = (r.x0 + r.x1 + 1) * 0.5f - s * 0.5f, py = (r.y0 + r.y1 + 1) * 0.5f - s * 0.5f;
  v.target = Add(Add(v.target, right, px * perPixel), up, -py * perPixel);
  const float side = (float)std::max(r.x1 - r.x0 + 1, r.y1 - r.y0 + 1);
  v.fov = 2.f * std::atan(half * side / (0.85f * s)) * 180.f / 3.14159265f;
  std::fprintf(stderr, "[render icon] first picture: area %d,%d-%d,%d of %d; view %.2f degrees, dist %.2f, r %.2f\n", r.x0, r.y0, r.x1, r.y1, s, v.fov, v.dist, v.r);
  ApplyView();
}

float PoseFrame();
bool sOnlyOwnLights = false;
void* sOwnLobj[3] = {};
constexpr size_t kLightLobjOffset = 16;
void UseOwnLights(bool on) {
  for (GSlight* l : sLights) {
    if (l != nullptr) GSlightSetActive(l, on ? 1 : 0);
  }
  sOnlyOwnLights = on && PoseFrame() >= 0.f && sOwnLobj[0] != nullptr && sOwnLobj[1] != nullptr && sOwnLobj[2] != nullptr;
}

s32 LoadThread() {
  Job& job = sJobs[sCurrent];
  if (sFreeLater != nullptr) {
    Sequence_Free(sFreeLater);
    if (sFreeCacheGroup != 0) GSfsysFreeCache((s32)sFreeCacheGroup);
    sFreeCacheGroup = 0;
    sFreeLater = nullptr;
  }
  u16 id = (job.offer || job.row) ? (u16)pokemonGetStatus(nullptr, (u16)job.number, 0x66, 0) : (u16)job.number;
  if (job.species) {
    const int index = PortXD_SpeciesIndexOfNational(job.number);
    id = index > 0 ? (u16)pokemonGetStatus(nullptr, (u16)index, 0x66, 0) : (u16)0;
  }
  if (job.row && id == 0) {
    sLoader = nullptr;
    return 1;
  }
  if (job.kind == Kind::Pokemon && id != 0 && id < pokemon_pkx_data_number && !job.shiny) job.fileGroup = pokemon_pkx_data[id].a;
  job.sequence = job.kind == Kind::Pokemon ? Sequence_LoadPokemon(id, 0, job.shiny)
                                           : Sequence_LoadTrainer((u16)job.number);
  if (job.sequence != nullptr) job.model = Sequence_GetGSmodel(job.sequence);
  sLoader = nullptr;
  return 1;
}

_GSmodel* TitleModel(int n) { return static_cast<_GSmodel*>(GSresGetResourceAllGroup(kTitleModels + n)); }

void StopPose(_GSmodel* m) {
  if (m != nullptr && GSmodelCanAnimate(m) != 0) GSmodelSetAnimRate(m, 0.f);
  if (m != nullptr && PoseFrame() >= 0.f) GSmodelStopTexAnimation(m), GSmodelSetTexAnimRate(m, 0.f);
}

float sStripPose = -1.f;
float PoseFrame() {
  if (sStripPose >= 0.f) return sStripPose;
  static const float v = [] {
    const char* e = std::getenv("XD_RENDER_ICON_POSE");
    return (e != nullptr && e[0] != '\0') ? static_cast<float>(std::atof(e)) : -1.f;
  }();
  return v;
}

uint32_t sShownFrame = 0;
extern "C" uint32_t* __hsd_rand_seed_hold;
void FreezeTexAnim(_GSmodel* m, float texFrame) {
  GSmodelStopTexAnimation(m);
  GSmodelSetTexAnimRate(m, 0.f);
  GSmodelSetTexAnimFrame(m, texFrame);
  if (GSmodelCanAnimate(m) != 0) {
    GSmodelSetAnimRate(m, 0.f);
    GSmodelSetAnimFrame(m, PoseFrame());
  }
}
void ReseedEffects(uint32_t frame) {
  if (PoseFrame() < 0.f || __hsd_rand_seed_hold == nullptr || sStep < Step::Settle || sStep > Step::Drawn) return;
  uint32_t h = static_cast<uint32_t>(sCurrent) * 2654435761u + (frame - sShownFrame) * 40503u + 0x6D2B79F5u;
  h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
  *__hsd_rand_seed_hold = h;
  if (sCurrent < sJobs.size() && sJobs[sCurrent].model != nullptr) FreezeTexAnim(sJobs[sCurrent].model, sJobs[sCurrent].texFrame);
}

void PoseLog(const char* what, const Job& job) {
  static const char* base = std::getenv("XD_RENDER_ICON_POSELOG") != nullptr ? std::getenv("XD_RENDER_ICON_POSELOG") : std::getenv("GEN57_POSELOG");
  if (base == nullptr || base[0] == 0 || job.model == nullptr) return;
  static FILE* f = [] {
    std::string name = std::string(base) + "." + std::to_string(
#if defined(_WIN32)
        GetCurrentProcessId()
#else
        getpid()
#endif
    ) + ".txt";
    return std::fopen(name.c_str(), "a");
  }();
  if (f == nullptr) return;
  const GSmodelLayout* m = reinterpret_cast<const GSmodelLayout*>(job.model);
  std::fprintf(f, "%s %s flags=%08x idx=%d f=%.3f rate=%.3f bf=%.3f brate=%.3f tf=%.3f trate=%.3f ttype=%d blend=%.3f u21c=%d frame=%u since=%u model=%p t=%p,%p,%p,%p\n", job.name.c_str(), what, m->flags, m->animIndex, m->animFrame,
               m->animRate, m->blendAnimFrame, m->blendAnimRate, m->texAnimFrame, m->texAnimRate, m->texAnimType, m->blendFactor, (int)m->unk21C, sFrame, sFrame - sShownFrame, (void*)job.model, (void*)TitleModel(0), (void*)TitleModel(1), (void*)TitleModel(2), (void*)TitleModel(3));
  std::fflush(f);
}

Job* FindJob(const char* name) {
  for (Job& j : sJobs) {
    if (j.name == name && !j.failed && !j.rgba.empty()) return &j;
  }
  return nullptr;
}

struct Figure {
  const char* job;
  float x, bottom, height;
  bool mirror;
};
void MakeSky(Job& job, std::initializer_list<Figure> figures) {
  Job* sky = FindJob("title_scene");
  if (sky == nullptr) {
    job.failed = true, job.note = "needs title_scene in the same run";
    return;
  }
  job.width = sky->width, job.height = sky->height, job.rgba = sky->rgba;
  for (const Figure& f : figures) {
    Job* fig = FindJob(f.job);
    if (fig == nullptr) {
      job.failed = true, job.note = std::string("needs ") + f.job + " in the same run";
      return;
    }
    const int side = (int)(job.height * f.height);
    const int ox = (int)(job.width * f.x) - side / 2, oy = (int)(job.height * f.bottom) - side;
    for (int y = 0; y < side; y++) {
      if (oy + y < 0 || oy + y >= job.height) continue;
      for (int x = 0; x < side; x++) {
        if (ox + x < 0 || ox + x >= job.width) continue;
        const float fx0 = (float)(f.mirror ? side - 1 - x : x) * fig->width / side, fy0 = (float)y * fig->height / side;
        const float step = (float)fig->width / side;
        float acc[4] = {}, n = 0.f;
        for (int sy = (int)fy0; sy < std::max((int)fy0 + 1, (int)(fy0 + step)); sy++) {
          for (int sx = (int)fx0; sx < std::max((int)fx0 + 1, (int)(fx0 + step)); sx++) {
            const uint8_t* p = &fig->rgba[(static_cast<size_t>(std::min(sy, fig->height - 1)) * fig->width +
                                           std::min(sx, fig->width - 1)) * 4];
            const float a = p[3] / 255.f;
            acc[0] += p[0] * a, acc[1] += p[1] * a, acc[2] += p[2] * a, acc[3] += a, n += 1.f;
          }
        }
        const float a = acc[3] / n;
        uint8_t* d = &job.rgba[(static_cast<size_t>(oy + y) * job.width + ox + x) * 4];
        for (int c = 0; c < 3; c++) d[c] = (uint8_t)std::lround(acc[c] / n + d[c] * (1.f - a));
      }
    }
  }
  const std::string file = sBgDir + kSep + job.name + ".png";
  if (!WritePng(file, job.width, job.height, job.rgba)) {
    job.failed = true, job.note = "could not write " + file;
  } else {
    job.note = "written";
    std::fprintf(stderr, "[render icon] wrote %s\n", file.c_str());
  }
}
void NoteCurrentPicture(const Job& job) {
  static const bool on = [] { const char* v = std::getenv("XD_RENDER_DRAW_CURRENT"); return v != nullptr && v[0] == '1'; }();
  if (!on) return;
  const std::string path = sIconDir + kSep + "draw.current";
#if defined(_WIN32)
  FILE* f = _wfopen(Widen(path).c_str(), L"wb");
#else
  FILE* f = std::fopen(path.c_str(), "wb");
#endif
  if (f == nullptr) return;
  std::fwrite(job.name.data(), 1, job.name.size(), f);
  std::fputc('\n', f);
  std::fclose(f);
}
void StartJob(uint32_t frame) {
  Job& job = sJobs[sCurrent];
  NoteCurrentPicture(job);
  if ((job.kind != Kind::Logo && job.kind != Kind::Scene) || frame - sTitleSince >= 240) {
    std::fprintf(stderr, "[render icon] game frame %u: %s\n", frame, job.name.c_str());
  }
  sStepFrame = frame;
  switch (job.kind) {
  case Kind::Logo:
  case Kind::Scene:
    if (frame - sTitleSince < 240) {
      sStep = Step::Load;
      return;
    }
    sStep = Step::Armed;
    break;
  case Kind::LugiaSky:
    MakeSky(job, {{"shadow_lugia", 0.36f, 0.93f, 0.78f, false}});
    sStep = Step::Next;
    break;
  case Kind::DuelSky:
    MakeSky(job, {{"shadow_lugia", 0.30f, 0.90f, 0.80f, true}, {"eevee", 0.70f, 0.86f, 0.42f, false}});
    sStep = Step::Next;
    break;
  case Kind::Title:
    job.model = job.number >= 0 && job.number < 4 ? TitleModel(job.number) : nullptr;
    if (job.model == nullptr) {
      job.failed = true, job.note = "that title model isn't loaded";
      sStep = Step::Next;
      return;
    }
    sStep = Step::Settle;
    break;
  case Kind::Pokemon:
  case Kind::Trainer:
    sLoader = GSthreadCreate(1, (u32)GSfloorGetCurrentFloorGroupID(), 0x4000, 1, 1, (void*)&LoadThread);
    if (sLoader == nullptr) {
      job.failed = true, job.note = "no game thread for loading";
      sStep = Step::Next;
      return;
    }
    sStep = Step::Loading;
    break;
  }
}

u64 Key() { return sCurrent * 2 + (sJobs[sCurrent].refined ? 2 : 1) + (sJobs[sCurrent].strip ? (u64)(sJobs[sCurrent].stripIdx * 8 + sJobs[sCurrent].stripBad + 1) * 1000003ull : 0ull); }

void DrawModel(GSgfxLayer* layer, _GSmodel* model, GXColor background, int stream) {
  const u32 s = static_cast<u32>(sSize) * 2;
  GXCreateFrameBuffer(s, s);
  GXClear(GX_TRUE, GX_TRUE, GX_TRUE, background, 0xFFFFFF);
  GSmodelDrawModel(model, layer, kPassOpa);
  GSmodelDrawModel(model, layer, kPassXlu);
  AuroraReadbackCaptureColorInStream(sStreams[stream], Key());
  GXRestoreFrameBuffer();
}

void OnRenderScreen(GSgfxLayer* layer, int pass, bool logo) {
  const int id = (int)layer->id;
  if (logo && id == kLayerBackground && pass == kPassOpa) {
    const GXColor bg = sScreenPhase == 0 ? GXColor{0, 0, 0, 0} : GXColor{255, 255, 255, 255};
    GXClear(GX_TRUE, GX_TRUE, GX_TRUE, bg, 0xFFFFFF);
  } else if (id == (logo ? kLayerLast : kLayerFilter) && pass == kPassXlu) {
    AuroraReadbackCaptureColorInStream(sStreams[sScreenPhase], Key());
    sDrawnThisFrame = true;
    if (!logo || ++sScreenPhase == 2) {
      sScreenPhase = 0;
      sStep = Step::Drawn;
      sStepFrame = sFrame;
    }
  }
}

uint32_t sFirstPictureFrame = 0;

void OnRender(GSgfxLayer* layer, int pass) {
  if (sStep != Step::Armed || sDrawnThisFrame || layer == nullptr) return;
  Job& job = sJobs[sCurrent];
  if (PoseFrame() >= 0.f && job.refined && !job.face && (job.kind == Kind::Pokemon || job.kind == Kind::Trainer) && sFrame < sFirstPictureFrame + 12) return;
  if (job.kind == Kind::Logo || job.kind == Kind::Scene) {
    OnRenderScreen(layer, pass, job.kind == Kind::Logo);
    return;
  }
  if (pass != kPassXlu || (int)layer->type != 0) return;
  const bool own = job.kind == Kind::Pokemon || job.kind == Kind::Trainer;
  GSmodelSetRenderCamera(job.model, sCamera);
  if (own) UseOwnLights(true);
  const bool black = sModelPhase == 0;
  PoseLog(black ? "black" : "white", job);
  DrawModel(layer, job.model, GXColor{0, 0, 0, 0}, 2);
  DrawModel(layer, job.model, black ? GXColor{0, 0, 0, 0} : GXColor{255, 255, 255, 255}, black ? 0 : 1);
  if (own) UseOwnLights(false);
  GSmodelSetRenderCamera(job.model, nullptr);
  GScameraLoadActiveCameraMatrix((int)layer->id);
  sDrawnThisFrame = true;
  if (std::getenv("XD_RENDER_ICON_LOG") != nullptr) {
    const auto& pass = layer->passes[kPassXlu];
    std::fprintf(stderr, "[render icon] layer fifo (xlu pass): %u of %u bytes used so far, highest %u\n", pass.unkB4, pass.size, pass.unkB8);
  }
  if (black) {
    sModelPhase = 1;
    return;
  }
  sModelPhase = 0;
  if (!job.refined) sFirstPictureFrame = sFrame;
  sStep = Step::Drawn;
  sStepFrame = sFrame;
}

class IconEffect : public GSeffect {
public:
  bool _update(f32) override {
    sDrawnThisFrame = false;
    return true;
  }
  void _render(GSgfxLayer* layer, GSgfxLayerPass pass) override { OnRender(layer, (int)pass); }
};

void FinishStrip(Job& job);
void CollectStrip(Job& job, const std::vector<float>& premul, int width, int height, uint32_t frame) {
  std::vector<uint8_t> pic = Resample(premul, width, height, width * 0.5f, height * 0.5f, (float)width, (float)height, sSize, sSize);
  size_t covered = 0, opaque = 0;
  for (size_t i = 3; i < pic.size(); i += 4) covered += pic[i] > 12, opaque += pic[i] >= 242;
  if (covered == 0 || opaque * 10 < covered) {
    if (++job.stripBad >= 4) {
      job.failed = true, job.note = covered == 0 ? "nothing was drawn" : "washed-out pictures";
      sStep = Step::Next;
      return;
    }
    std::fprintf(stderr, "[render icon] %s: picture %d washed out or empty; drawn again\n", job.name.c_str(), job.stripIdx);
    sStep = Step::StripWait, sStepFrame = frame;
    return;
  }
  job.stripBad = 0;
  job.stripFrames.push_back(std::move(pic));
  if (++job.stripIdx < job.stripCount) {
    sStripPose = static_cast<float>(job.stripIdx * job.stripStep);
    sStep = Step::StripWait, sStepFrame = frame;
    return;
  }
  FinishStrip(job);
}

void Collect(uint32_t frame) {
  Job& job = sJobs[sCurrent];
  const bool screen = job.kind == Kind::Logo || job.kind == Kind::Scene;
  const u32 s = static_cast<u32>(sSize) * 2;
  std::vector<std::pair<u32, u32>> sizes{{s, s}};
  if (screen) {
    u32 w = 0, h = 0;
    AuroraGetRenderSize(&w, &h);
    sizes = {{w, h}, {w, w * 3 / 4}, {w, h * 480 / 528}};
  }
  const int pictures = job.kind == Kind::Scene ? 1 : 2;
  u32 width = 0, height = 0;
  for (const auto& [w, h] : sizes) {
    bool all = true;
    for (int i = 0; i < pictures; i++) {
      sPixels[i].resize(static_cast<size_t>(w) * h * 4);
      AuroraReadbackDest dest{Key(), sPixels[i].data(), w * h * 4, GX_FALSE};
      AuroraReadbackGet(sStreams[i], &dest, 1);
      all = all && dest.found != GX_FALSE;
    }
    if (all) {
      width = w, height = h;
      break;
    }
  }
  if (width == 0) {
    if (frame - sStepFrame > 120) {
      job.failed = true, job.note = "the picture never came back from the graphics card";
      sStep = Step::Next;
    }
    return;
  }
  sStep = Step::Next;
  if (job.kind == Kind::Scene) {
    const int outH = (int)width * 9 / 16, top = ((int)height - outH) / 2;
    job.width = (int)width, job.height = outH;
    job.rgba.assign(sPixels[0].begin() + static_cast<size_t>(top) * width * 4,
                    sPixels[0].begin() + static_cast<size_t>(top + outH) * width * 4);
    for (size_t i = 3; i < job.rgba.size(); i += 4) job.rgba[i] = 255;
    const std::string file = sBgDir + kSep + job.name + ".png";
    if (!WritePng(file, job.width, job.height, job.rgba)) {
      job.failed = true, job.note = "could not write " + file;
    } else {
      job.note = "game picture " + std::to_string(width) + "x" + std::to_string(height);
      std::fprintf(stderr, "[render icon] wrote %s\n", file.c_str());
    }
    return;
  }
  if (std::getenv("XD_RENDER_ICON_RAW") != nullptr) {
    WritePng(sIconDir + kSep + job.name + (job.refined ? "_raw2" : "_raw1") + "_black.png", (int)width, (int)height, sPixels[0]);
    WritePng(sIconDir + kSep + job.name + (job.refined ? "_raw2" : "_raw1") + "_white.png", (int)width, (int)height, sPixels[1]);
  }
  const auto premul = Unblend(sPixels[0], sPixels[1], (int)(width * height));
  if (job.strip) {
    CollectStrip(job, premul, (int)width, (int)height, frame);
    return;
  }
  // The logo: only the top of the title picture (PRESS START and the copyright lines are below it).
  const int rows = job.kind == Kind::Logo ? (int)(height * 0.53f) : (int)height;
  if (job.face && !screen) {
    job.width = job.height = sSize;
    job.rgba = Resample(premul, (int)width, (int)height, width * 0.5f, height * 0.5f, (float)width, (float)height, sSize, sSize);
    const std::string file = sIconDir + kSep + job.name + ".png";
    if (WritePng(file, sSize, sSize, job.rgba)) {
      job.note = "face";
      std::fprintf(stderr, "[render icon] wrote %s (face)\n", file.c_str());
      if (std::getenv("XD_RENDER_ICON_RGBA") != nullptr) {
        FILE* raw = std::fopen((sIconDir + kSep + job.name + ".rgba").c_str(), "wb");
        if (raw != nullptr) {
          const uint32_t head[3] = {0x31434146u, static_cast<uint32_t>(sSize), static_cast<uint32_t>(sSize)};
          std::fwrite(head, sizeof head, 1, raw);
          std::fwrite(job.rgba.data(), 1, job.rgba.size(), raw);
          std::fclose(raw);
        }
      }
    } else {
      job.failed = true, job.note = "could not write " + file;
    }
    return;
  }
  if (!screen && !job.refined) {
    const Rect r = Covered(premul, (int)width, rows);
    if (r.x1 < 0) {
      job.failed = true, job.note = "nothing was drawn";
      return;
    }
    job.refined = true;
    if (job.head) {
      job.face = true;
      AimHead(premul, (int)width, r, (int)s);
    } else {
      AimTighter(r, (int)s);
    }
    sStep = Step::Armed;
    sStepFrame = frame;
    return;
  }
  std::string note;
  if (!ComposeIcon(premul, (int)width, rows, job.rgba, note)) {
    job.failed = true, job.note = note;
    return;
  }
  if (PoseFrame() >= 0.f && job.kind == Kind::Pokemon && !job.offer && job.rgba.size() >= 4) {
    size_t covered = 0, opaque = 0;
    for (size_t i = 3; i < job.rgba.size(); i += 4) {
      covered += job.rgba[i] > 12;
      opaque += job.rgba[i] >= 242;
    }
    if (covered > 0 && opaque * 10 < covered) {
      std::fprintf(stderr, "[render icon] %s: washed-out picture (%zu of %zu covered pixels opaque)\n", job.name.c_str(), opaque, covered);
      job.failed = true, job.note = "washed-out picture";
      job.rgba.clear();
      return;
    }
  }
  job.width = job.height = sSize;
  if (job.offer) {
    if (std::getenv("XD_RENDER_ICON_TEST_BAD_OFFER") != nullptr && job.tries == 0 && job.rgba.size() >= 4)
      for (size_t i = 0; i + 3 < job.rgba.size(); i += 4) job.rgba[i] = job.rgba[i + 1] = job.rgba[i + 2] = job.rgba[i + 3] = 255;
    size_t ring = 0, ringOpaque = 0;
    const size_t side = static_cast<size_t>(sSize), edge = std::max<size_t>(2, side / 32);
    if (job.rgba.size() >= side * side * 4) {
      for (size_t y = 0; y < side; y++)
        for (size_t x = 0; x < side; x++) {
          if (x >= edge && x < side - edge && y >= edge && y < side - edge) { x = side - edge - 1; continue; }
          ring++, ringOpaque += job.rgba[(y * side + x) * 4 + 3] >= 200;
        }
    }
    if (ring > 0 && ringOpaque * 2 > ring) {
      std::fprintf(stderr, "[render icon] %s: the background is not see-through (%zu of %zu edge pixels opaque)\n", job.name.c_str(), ringOpaque, ring);
      job.failed = true, job.note = "background not see-through";
      job.rgba.clear();
      return;
    }
    WriteOfferPicture(job);
    return;
  }
  const std::string file = sIconDir + kSep + job.name + ".png";
  if (WritePng(file, sSize, sSize, job.rgba)) {
    job.note = note;
    std::fprintf(stderr, "[render icon] wrote %s (%s)\n", file.c_str(), note.c_str());
  } else {
    job.failed = true, job.note = "could not write " + file;
  }
}

constexpr int kOfferW = 110, kOfferH = 122;

void WriteOfferPicture(Job& job) {
  int w = kOfferW, h = kOfferH;
  const int s = job.width;
  int x0 = s, y0 = s, x1 = -1, y1 = -1;
  std::vector<float> premul(static_cast<size_t>(s) * s * 4);
  for (int y = 0; y < s; y++) {
    for (int x = 0; x < s; x++) {
      const uint8_t* p = &job.rgba[(static_cast<size_t>(y) * s + x) * 4];
      float* o = &premul[(static_cast<size_t>(y) * s + x) * 4];
      const float a = p[3] / 255.f;
      o[0] = p[0] / 255.f * a, o[1] = p[1] / 255.f * a, o[2] = p[2] / 255.f * a, o[3] = a;
      if (p[3] > 8) x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x), y1 = std::max(y1, y);
    }
  }
  if (x1 < 0) {
    job.failed = true, job.note = "nothing was drawn";
    return;
  }
  const float bw = static_cast<float>(x1 - x0 + 1), bh = static_cast<float>(y1 - y0 + 1);
  const float scale = std::min(0.86f * h / bh, 0.88f * w / bw);
  const float cx = (x0 + x1 + 1) * 0.5f;
  const float cy = (y1 + 1) + h / (2.f * scale) - 0.95f * h / scale;
  std::vector<uint8_t> pic = Resample(premul, s, s, cx, cy, w / scale, h / scale, w, h);
  std::vector<uint8_t> out(static_cast<size_t>(w) * h * 4);
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      const float dx = std::max({6.f - x - 0.5f, x + 0.5f - (w - 6.f), 0.f}), dy = std::max({6.f - y - 0.5f, y + 0.5f - (h - 6.f), 0.f});
      const float mask = std::clamp(6.5f - std::sqrt(dx * dx + dy * dy), 0.f, 1.f);
      const uint8_t* p = &pic[(static_cast<size_t>(y) * w + x) * 4];
      const float a = p[3] / 255.f;
      uint8_t* o = &out[(static_cast<size_t>(y) * w + x) * 4];
      for (int c = 0; c < 3; c++) o[c] = static_cast<uint8_t>(std::lround(74.f * (1.f - a) + p[c] * a));
      o[3] = static_cast<uint8_t>(std::lround(mask * 255.f));
    }
  }
  const std::string file = sOfferDir + kSep + job.name + ".rgba";
  const std::string part = file + ".part";
  std::error_code ec;
#if defined(_WIN32)
  FILE* f = _wfopen(Widen(part).c_str(), L"wb");
#else
  FILE* f = std::fopen(part.c_str(), "wb");
#endif
  const uint32_t head[3] = {0x3152464Fu, static_cast<uint32_t>(w), static_cast<uint32_t>(h)};
  bool ok = f != nullptr && std::fwrite(head, 4, 3, f) == 3 && std::fwrite(out.data(), 1, out.size(), f) == out.size();
  if (f != nullptr) std::fclose(f);
  if (ok) {
    std::filesystem::rename(PathOf(part), PathOf(file), ec);
    ok = !ec;
  }
  if (!ok) {
    std::filesystem::remove(PathOf(part), ec);
    job.failed = true, job.note = "could not write " + file;
    return;
  }
  job.note = "offer picture " + std::to_string(w) + "x" + std::to_string(h);
  std::fprintf(stderr, "[render icon] wrote %s\n", file.c_str());
}

void FinishStrip(Job& job) {
  const int s = sSize;
  int x0 = s, y0 = s, x1 = -1, y1 = -1;
  bool clipped = false;
  for (const auto& f : job.stripFrames) {
    for (int y = 0; y < s; y++) {
      for (int x = 0; x < s; x++) {
        if (f[(static_cast<size_t>(y) * s + x) * 4 + 3] <= 8) continue;
        x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x), y1 = std::max(y1, y);
        if (x < 2 || y < 2 || x >= s - 2 || y >= s - 2) clipped = true;
      }
    }
  }
  if (x1 < 0) {
    job.failed = true, job.note = "nothing was drawn";
    sStep = Step::Next;
    return;
  }
  if (clipped && !job.stripWidened) {
    job.stripWidened = true;
    job.stripWiden = 1.0f;
    sView.dist *= 1.35f;
    ApplyView();
    std::fprintf(stderr, "[render icon] %s: the loop touches the edge of the view; drawn again from further away\n", job.name.c_str());
    job.stripFrames.clear(), job.stripIdx = 0, job.stripBad = 0;
    sStripPose = 0.f;
    sStep = Step::StripWait, sStepFrame = sFrame;
    return;
  }
  const int pad = std::max(2, s / 64);
  x0 = std::max(0, x0 - pad), y0 = std::max(0, y0 - pad), x1 = std::min(s - 1, x1 + pad), y1 = std::min(s - 1, y1 + pad);
  const int fw = x1 - x0 + 1, fh = y1 - y0 + 1, n = (int)job.stripFrames.size();
  const float k = std::min(1.f, 16000.f / ((float)fw * n));
  const int ow = std::max(1, (int)std::lround(fw * k)), oh = std::max(1, (int)std::lround(fh * k));
  std::vector<uint8_t> sheet(static_cast<size_t>(ow) * n * oh * 4, 0);
  for (int i = 0; i < n; i++) {
    std::vector<float> premul(static_cast<size_t>(fw) * fh * 4);
    for (int y = 0; y < fh; y++) {
      for (int x = 0; x < fw; x++) {
        const uint8_t* p = &job.stripFrames[i][(static_cast<size_t>(y0 + y) * s + (x0 + x)) * 4];
        float* o = &premul[(static_cast<size_t>(y) * fw + x) * 4];
        const float a = p[3] / 255.f;
        o[0] = p[0] / 255.f * a, o[1] = p[1] / 255.f * a, o[2] = p[2] / 255.f * a, o[3] = a;
      }
    }
    const std::vector<uint8_t> one = Resample(premul, fw, fh, fw * 0.5f, fh * 0.5f, (float)fw, (float)fh, ow, oh);
    for (int y = 0; y < oh; y++) std::memcpy(&sheet[(static_cast<size_t>(y) * ow * n + static_cast<size_t>(i) * ow) * 4], &one[static_cast<size_t>(y) * ow * 4], static_cast<size_t>(ow) * 4);
  }
  const std::string png = sIconDir + kSep + job.name + ".png", txt = sIconDir + kSep + job.name + ".txt";
  const double fps = 30.0 / job.stripStep;
  if (!WritePng(png, ow * n, oh, sheet)) {
    job.failed = true, job.note = "could not write " + png;
    sStep = Step::Next;
    return;
  }
  const std::string part = txt + ".part";
  FILE* f = std::fopen(part.c_str(), "wb");
  bool ok = f != nullptr;
  if (ok) {
    ok = std::fprintf(f, "%d %g %d %d\n", n, fps, ow, oh) > 0;
    std::fclose(f);
  }
  std::error_code ec;
  if (ok) std::filesystem::rename(PathOf(part), PathOf(txt), ec);
  if (!ok || ec) {
    job.failed = true, job.note = "could not write " + txt;
  } else {
    char note[160];
    std::snprintf(note, sizeof note, "idle loop %d frames, %d pictures every %d (%g a second), frame %dx%d", job.stripLoop, n, job.stripStep, fps, ow, oh);
    job.note = note;
    std::fprintf(stderr, "[render icon] wrote %s (%s)\n", png.c_str(), note);
  }
  sStep = Step::Next;
}

void OnFrame(uint32_t frame) {
  if (sPrevious != nullptr) sPrevious(frame);
  sFrame = frame;
  ReseedEffects(frame);
  if (PoseFrame() >= 0.f && sStep >= Step::Settle && sStep <= Step::Drawn && sCurrent < sJobs.size() && sJobs[sCurrent].model != nullptr) {
    for (int t = 0; t < 4; t++) {
      if (sJobs[sCurrent].model == TitleModel(t)) {
        std::fprintf(stderr, "[render icon] %s: the model became the title's own model %d (step %d)\n", sJobs[sCurrent].name.c_str(), t, (int)sStep);
        sJobs[sCurrent].failed = true, sJobs[sCurrent].note = "the model was the title's own";
        sJobs[sCurrent].model = nullptr;
        sStep = Step::Next;
        break;
      }
    }
  }
  switch (sStep) {
  case Step::Boot:
    if (TitleModel(0) != nullptr) {
      if (sTitleSince == 0) {
        sTitleSince = frame;
        std::fprintf(stderr, "[render icon] game frame %u: title screen loaded\n", frame);
      }
      static const uint32_t wait = std::getenv("XD_RENDER_ICON_WAIT") ? (uint32_t)std::atoi(std::getenv("XD_RENDER_ICON_WAIT")) : 60;
      if (frame - sTitleSince >= wait) {
        static IconEffect* effect = new IconEffect();
        effect->Start();
        sCamera = GScameraCreate();
        if (sCamera != nullptr) {
          const float s = sSize * 2.f;
          GScameraSetViewport(sCamera, 1, 0.f, 0.f, s * 0.5f, s * 0.5f);
          GScameraSetScissor(sCamera, 1, 0, 0, (s16)(sSize * 2), (s16)(sSize * 2));
        }
        const GXColor ambient{0x38, 0x36, 0x40, 0xFF}, key{0xFF, 0xF6, 0xE6, 0xFF}, rim{0xB0, 0xA0, 0xE0, 0xFF};
        const GXColor* colors[3] = {&ambient, &key, &rim};
        for (int i = 0; i < 3; i++) {
          sLights[i] = GSlightCreate();
          if (sLights[i] == nullptr) continue;
          GSlightSetType(sLights[i], i == 0 ? 0 : 2);
          GSlightSetColor(sLights[i], colors[i]);
          GSlightSetActive(sLights[i], 0);
        }
        for (int i = 0; i < 3; i++) {
          if (sLights[i] == nullptr) continue;
          void* lobj = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(sLights[i]) + kLightLobjOffset);
          GXColor got{};
          if (lobj != nullptr) HSD_LObjGetColor(lobj, &got);
          if (lobj != nullptr && got.r == colors[i]->r && got.g == colors[i]->g && got.b == colors[i]->b) sOwnLobj[i] = lobj;
        }
        if (PoseFrame() >= 0.f && (sOwnLobj[0] == nullptr || sOwnLobj[1] == nullptr || sOwnLobj[2] == nullptr)) {
          std::fprintf(stderr, "[render icon] could not find the lights' objects: the game's other lights stay on in the pictures\n");
        }
        sStreams[0] = AuroraReadbackCreateStream();
        sStreams[1] = AuroraReadbackCreateStream();
        sStreams[2] = AuroraReadbackCreateStream();
        if (sCamera == nullptr || sLights[1] == nullptr || sLights[2] == nullptr) {
          std::fprintf(stderr, "[render icon] the game has no free camera or lights\n");
          finish(3);
        }
        sStep = Step::Load;
      }
    } else if (frame > 60 * 240) {
      std::fprintf(stderr, "[render icon] the title screen never came (game frame %u)\n", frame);
      finish(3);
    }
    break;
  case Step::Load:
    StartJob(frame);
    break;
  case Step::Loading: {
    Job& job = sJobs[sCurrent];
    if (sLoader == nullptr) {
      for (int t = 0; t < 4 && job.model != nullptr; t++) {
        if (job.model == TitleModel(t)) {
          std::fprintf(stderr, "[render icon] %s: the loaded model is the title's own model %d\n", job.name.c_str(), t);
          job.model = nullptr;
        }
      }
      if (job.model == nullptr) {
        job.failed = true, job.note = "the game could not load this model";
        sStep = Step::Next;
        break;
      }
      Sequence_SetVisibility(job.sequence, true);
      s32 hidden = kHiddenLayer;
      GSmodelSetRenderLayer(job.model, 1, &hidden);
      GSmodelSetBoundCheck(job.model, 0);
      GSmodelSetFogState(job.model, 0, 0);
      Sequence_DoAnimation(job.sequence, 0);
      if (!job.motion.empty()) {
        xd::motions::Info mi;
        if (!xd::motions::Has(job.model, job.motion.c_str(), &mi) || !xd::motions::Play(job.model, job.motion.c_str(), 0.5f)) {
          job.failed = true, job.note = "the model keeps no " + job.motion + " motion";
          job.retried = true;
          sStep = Step::Next;
          break;
        }
        job.motionFrames = mi.frames, job.motionStride = mi.stride;
        std::fprintf(stderr, "[render icon] %s: kept motion %s, %.0f frames, stride %.1f (%s)\n", job.name.c_str(), job.motion.c_str(), mi.frames,
                     mi.stride, mi.measured ? "measured" : "estimated");
      }
      if (job.anim >= 0 && GSmodelCanAnimate(job.model) != 0) {
        GSmodelSetAnimIndex(job.model, (u32)job.anim);
        GSmodelSetAnimFrame(job.model, 0.f);
        GSmodelSetAnimRate(job.model, 0.5f);
        GSmodelStartAnimation(job.model);
      }
      sShownFrame = frame;
      if (job.strip) sStripPose = 0.f;
      sStep = Step::Settle;
      sStepFrame = frame;
    } else if (frame - sStepFrame > 60 * 30) {
      job.failed = true, job.note = "loading took too long";
      sStep = Step::Next;
    }
    break;
  }
  case Step::Settle:
    if (frame - sStepFrame >= 20) {
      Job& job = sJobs[sCurrent];
      const float yaw = 32.f * 3.14159265f / 180.f, pitch = 12.f * 3.14159265f / 180.f;
      Vec dir{std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
      if (job.head) {
        const float yawH = job.faceAt[4] * 3.14159265f / 180.f, pitchH = job.faceAt[5] * 3.14159265f / 180.f;
        dir = Vec{std::sin(yawH) * std::cos(pitchH), std::sin(pitchH), std::cos(yawH) * std::cos(pitchH)};
      }
      StopPose(job.model);
      if (job.face) {
        if (GSmodelCanAnimate(job.model) != 0) GSmodelSetAnimFrame(job.model, 0.f);
        const float yawF = job.faceAt[4] * 3.14159265f / 180.f, pitchF = job.faceAt[5] * 3.14159265f / 180.f;
        sView.target = Vec{job.faceAt[0], job.faceAt[1], job.faceAt[2]};
        sView.dir = Vec{std::sin(yawF) * std::cos(pitchF), std::sin(pitchF), std::cos(yawF) * std::cos(pitchF)};
        sView.r = std::max(job.faceAt[3], 0.01f);
        sView.fov = 30.f;
        sView.dist = sView.r / std::sin(sView.fov * 0.5f * 3.14159265f / 180.f);
        ApplyView();
        sStep = Step::Armed;
        sStepFrame = frame;
        break;
      }
      if (PoseFrame() >= 0.f && !job.posed && GSmodelCanAnimate(job.model) != 0) {
        GSmodelSetAnimFrame(job.model, PoseFrame());
        GSmodelSetTexAnimFrame(job.model, 0.f);
        job.posed = true;
        PoseLog("posed", job);
        sStepFrame = frame - 16;
        break;
      }
      if (!AimAtBounds(job.model, dir)) {
        if (++sBoundsRetries <= 30) {
          sStepFrame = frame - 10;
          break;
        }
        job.failed = true, job.note = "the model has no size";
        sStep = Step::Next;
        break;
      }
      if (job.strip) {
        const GSmodelLayout* layout = reinterpret_cast<const GSmodelLayout*>(job.model);
        const int loop = !job.motion.empty() ? static_cast<int>(job.motionFrames + 0.5f)
                         : GSmodelCanAnimate(job.model) != 0 ? static_cast<int>(GSmodelGetAnimFrameCount(job.model, static_cast<u32>(layout->animIndex)) + 0.5f) : 0;
        std::fprintf(stderr, "[render icon] %s: animation %d has %d frames\n", job.name.c_str(), (int)layout->animIndex, loop);
        if (loop < 4 || loop > 2000) {
          job.failed = true, job.note = "the model has no idle animation (" + std::to_string(loop) + " frames)";
          sStep = Step::Next;
          break;
        }
        job.stripLoop = loop;
        job.stripStep = !job.motion.empty() ? 1 : std::max(2, (loop + 89) / 90);
        job.stripCount = (loop + job.stripStep - 1) / job.stripStep;
        sView.dist *= job.stripWiden;
        ApplyView();
        job.stripFrames.clear();
        job.stripIdx = 0;
        sStep = Step::Armed;
        sStepFrame = frame;
        break;
      }
      sStep = Step::Armed;
      sStepFrame = frame;
    }
    break;
  case Step::StripWait:
    if (frame - sStepFrame >= 5) {
      sStep = Step::Armed;
      sStepFrame = frame;
    }
    break;
  case Step::Armed:
    if (frame - sStepFrame > 120) {
      sJobs[sCurrent].failed = true, sJobs[sCurrent].note = "the layer was never drawn";
      sStep = Step::Next;
    }
    break;
  case Step::Drawn:
    Collect(frame);
    break;
  case Step::Next: {
    if (sJobs[sCurrent].failed && sJobs[sCurrent].kind == Kind::Pokemon && !sJobs[sCurrent].retried) {
      Job copy = sJobs[sCurrent];
      std::fprintf(stderr, "[render icon] %s: %s; will be tried once more at the end\n", copy.name.c_str(), copy.note.c_str());
      copy.stripFrames.clear(), copy.stripIdx = 0, copy.stripBad = 0, copy.stripWidened = false, copy.stripWiden = 1.25f;
      copy.failed = false, copy.tries = copy.tries + 1, copy.retried = copy.tries >= 3, copy.note.clear(), copy.sequence = nullptr, copy.model = nullptr, copy.refined = false;
      sJobs[sCurrent].failed = false, sJobs[sCurrent].retried = true, sJobs[sCurrent].note = "retried";
      sJobs.push_back(copy);
    } else if (sJobs[sCurrent].failed) {
      sFailed++;
      std::fprintf(stderr, "[render icon] %s FAILED: %s\n", sJobs[sCurrent].name.c_str(), sJobs[sCurrent].note.c_str());
    } else if (!sJobs[sCurrent].retried || sJobs[sCurrent].note != "retried") {
      sMade++;
    }
    Job& job = sJobs[sCurrent];
    if (sReport != nullptr) {
      std::fprintf(sReport, "%s %s %s\n", job.name.c_str(), job.failed ? "failed" : "ok", job.note.c_str());
      std::fflush(sReport);
    }
    sStripPose = -1.f;
    job.stripFrames.clear();
    if (job.sequence != nullptr) Sequence_SetVisibility(job.sequence, false);
    sFreeLater = job.sequence;
    sFreeCacheGroup = job.fileGroup;
    job.sequence = nullptr, job.model = nullptr;
    if (++sCurrent >= sJobs.size()) finish(sFailed == 0 ? 0 : 2);
    sBoundsRetries = 0;
    sStep = Step::Load;
    break;
  }
  }
}

bool AddItem(const std::string& item) {
  auto add = [](Kind kind, int number, bool shiny, const std::string& name) {
    Job job;
    job.kind = kind, job.number = number, job.shiny = shiny, job.name = name;
    sJobs.push_back(job);
    return true;
  };
  if (item == "all") {
    return AddItem("shadow_lugia") && AddItem("eevee") && AddItem("michael") && AddItem("logo") &&
           AddItem("title_scene") && AddItem("lugia_sky") && AddItem("duel_sky");
  }
  if (item == "offer") {
    uint32_t species[3] = {0, 0, 0};
    if (!xd::gen4::EeveeOfferSpecies(species[0], species[1], &species[2])) {
      std::fprintf(stderr, "[render icon] offer: the Gen 4 pack is not loaded in this run (XD_CHALLENGES=gen4_rules and the pack)\n");
      return false;
    }
    for (uint32_t s : species) {
      if (s == 0) continue;
      add(Kind::Pokemon, static_cast<int>(s), false, "offer_" + std::to_string(s));
      sJobs.back().offer = true;
    }
    return true;
  }
  if (item.rfind("row:", 0) == 0) {
    const int row = (int)std::strtol(item.c_str() + 4, nullptr, 10);
    const bool shiny = item.size() > 6 && item.compare(item.size() - 6, 6, ":shiny") == 0;
    if (row < 1) return false;
    add(Kind::Pokemon, row, shiny, "pokemon_" + std::to_string(row) + (shiny ? "_shiny" : ""));
    sJobs.back().row = true;
    return true;
  }
  if (item.rfind("strip:", 0) == 0) {
    const int row = (int)std::strtol(item.c_str() + 6, nullptr, 10);
    const bool shiny = item.size() > 6 && item.compare(item.size() - 6, 6, ":shiny") == 0;
    if (row < 1) return false;
    std::string motion;
    for (const char* k : {":walk", ":run"})
      if (item.size() > std::strlen(k) && item.compare(item.size() - std::strlen(k), std::strlen(k), k) == 0) motion = k + 1;
    add(Kind::Pokemon, row, shiny && motion.empty(), std::to_string(row) + (!motion.empty() ? "_" + motion : shiny ? "_idle_shiny" : "_idle"));
    sJobs.back().row = true;
    sJobs.back().strip = true;
    sJobs.back().motion = motion;
    return true;
  }
  if (item.rfind("species:", 0) == 0) {
    const int nat = (int)std::strtol(item.c_str() + 8, nullptr, 10);
    if (nat < 1 || nat > 493) return false;
    add(Kind::Pokemon, nat, false, "looks_" + std::to_string(nat));
    sJobs.back().species = true;
    return true;
  }
  if (item == "logo") return add(Kind::Logo, 0, false, "logo");
  if (item == "title_scene") return add(Kind::Scene, 0, false, "title_scene");
  if (item == "lugia_sky") return add(Kind::LugiaSky, 0, false, "lugia_sky");
  if (item == "duel_sky") return add(Kind::DuelSky, 0, false, "duel_sky");
  if (item == "shadow_lugia") return add(Kind::Pokemon, 417, false, "shadow_lugia");
  if (item == "eevee") return add(Kind::Pokemon, 133, false, "eevee");
  if (item == "michael") {
    add(Kind::Trainer, 1, false, "michael");
    sJobs.back().anim = 2;
    return true;
  }
  std::vector<std::string> parts;
  for (size_t start = 0;;) {
    const size_t colon = item.find(':', start);
    parts.push_back(item.substr(start, colon == std::string::npos ? std::string::npos : colon - start));
    if (colon == std::string::npos) break;
    start = colon + 1;
  }
  if (parts.size() < 2) return false;
  const int number = (int)std::strtol(parts[1].c_str(), nullptr, 0);
  bool shiny = false;
  int anim = -1;
  bool face = false, head = false;
  float texFrame = 0.f;
  float faceAt[6] = {0.f, 0.f, 0.f, 1.f, 18.f, 6.f};
  std::string name;
  for (size_t i = 2; i < parts.size(); i++) {
    if (parts[i] == "shiny") shiny = true;
    else if (parts[i].rfind("tex", 0) == 0 && parts[i].size() > 3 && std::isdigit(static_cast<unsigned char>(parts[i][3]))) texFrame = static_cast<float>(std::atof(parts[i].c_str() + 3));
    else if (parts[i].rfind("anim", 0) == 0) anim = std::atoi(parts[i].c_str() + 4);
    else if (parts[i].rfind("head=", 0) == 0) {
      head = true;
      const char* q = parts[i].c_str() + 5;
      for (int k = 4; k < 6 && *q != 0; k++) {
        char* end = nullptr;
        faceAt[k] = std::strtof(q, &end);
        q = *end == '/' ? end + 1 : end;
      }
    } else if (parts[i].rfind("face=", 0) == 0) {
      face = true;
      const char* q = parts[i].c_str() + 5;
      for (int k = 0; k < 6 && *q != '\0'; k++) {
        char* end = nullptr;
        faceAt[k] = std::strtof(q, &end);
        q = *end == '/' ? end + 1 : end;
      }
    } else name = parts[i];
  }
  if (name.empty()) name = parts[0] + "_" + parts[1] + (shiny ? "_shiny" : "") + (anim >= 0 ? "_anim" + std::to_string(anim) : "");
  if (parts[0] == "pokemon" || parts[0] == "trainer") {
    add(parts[0] == "pokemon" ? Kind::Pokemon : Kind::Trainer, number, shiny, name);
    sJobs.back().anim = anim;
    sJobs.back().face = face && parts[0] == "pokemon";
    sJobs.back().head = head && parts[0] == "trainer";
    sJobs.back().texFrame = texFrame;
    for (int k = 0; k < 6; k++) sJobs.back().faceAt[k] = faceAt[k];
    return true;
  }
  if (parts[0] == "title") return add(Kind::Title, number, false, name);
  return false;
}

std::string Folder(const char* env, const char* fallback) {
  const char* dir = std::getenv(env);
  std::string path = dir != nullptr && dir[0] != '\0' ? dir : std::string(PortUser_FolderUtf8("Pokemon XD")) + fallback;
  std::error_code error;
  std::filesystem::create_directories(PathOf(path), error);
  return path;
}

}

extern "C" void PortXD_ModelLights(void* cobj) {
  if (!sOnlyOwnLights) {
    GSlightSetupLights(cobj);
    return;
  }
  GSlightDeleteCurrentAll();
  for (int i = 0; i < 3; i++) {
    *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(sOwnLobj[i]) + 0x18) = i < 2 ? sOwnLobj[i + 1] : nullptr;
  }
  HSD_LObjAddCurrentAll(sOwnLobj[0]);
  HSD_LObjSetupInit(cobj);
}

extern "C" void PortXD_BackgroundGuardStart(void);

extern "C" bool PortXD_RenderIconPrepare(void) {
  const char* spec = std::getenv("XD_RENDER_ICON");
  if (spec == nullptr || spec[0] == '\0') return false;
  auto setDefault = [](const char* name, const char* value) {
    const char* now = std::getenv(name);
#if defined(_WIN32)
    if (now == nullptr || now[0] == '\0') _putenv_s(name, value);
#else
    if (now == nullptr || now[0] == '\0') setenv(name, value, 1);
#endif
  };
  setDefault("XD_NO_MESSAGE_BOXES", "1");
  setDefault("XD_WINDOW_OFFSCREEN", "1");
#ifndef __APPLE__
  setDefault("XD_WINDOW_HIDDEN", "1");
#endif
  setDefault("SDL_WINDOW_ACTIVATE_WHEN_SHOWN", "0");
  setDefault("XD_RECORD", "0");
  setDefault("XD_DISC_TIMING", "fast");
  setDefault("XD_TURBO", "4");
  setDefault("SDL_AUDIO_DRIVER", "dummy");
  setDefault("XD_RUN_LABEL", "render icon");
  PortXD_BackgroundGuardStart();
  return true;
}

extern "C" void PortXD_RenderIconStart(void) {
  const char* spec = std::getenv("XD_RENDER_ICON");
  if (spec == nullptr || spec[0] == '\0') return;
  const std::string list = spec;
  for (size_t start = 0;;) {
    const size_t comma = list.find(',', start);
    const std::string item = list.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
    if (!item.empty() && !AddItem(item)) std::fprintf(stderr, "[render icon] unknown item \"%s\"\n", item.c_str());
    if (comma == std::string::npos) break;
    start = comma + 1;
  }
  if (sJobs.empty()) {
    std::fprintf(stderr, "[render icon] nothing to render\n");
    finish(2);
  }
  const char* size = std::getenv("XD_RENDER_ICON_SIZE");
  if (size != nullptr && size[0] != '\0') sSize = std::clamp(std::atoi(size), 16, 2048);
  sIconDir = Folder("XD_RENDER_ICON_DIR", (std::string(kSep) + "icons" + kSep + "rendered").c_str());
  sBgDir = Folder("XD_RENDER_BG_DIR", (std::string(kSep) + "backgrounds" + kSep + "rendered").c_str());
  sOfferDir = Folder("XD_RENDER_OFFER_DIR", (std::string(kSep) + "icons" + kSep + "offer").c_str());
#if defined(_WIN32)
  sReport = _wfopen(Widen(sIconDir + kSep + "render_icon.txt").c_str(), L"w");
#else
  sReport = std::fopen((sIconDir + kSep + "render_icon.txt").c_str(), "w");
#endif
  if (sReport != nullptr) {
    std::fprintf(sReport, "# Pictures rendered from the game on this PC (xd.exe, XD_RENDER_ICON).\n"
                          "game %s\nsize %d (models drawn at %d)\n", PortDisc_GameId(), sSize, sSize * 2);
  }
  std::fprintf(stderr, "[render icon] %zu pictures, icons %dx%d into %s, backgrounds into %s\n", sJobs.size(), sSize,
               sSize, sIconDir.c_str(), sBgDir.c_str());
  sPrevious = PortInput_SetFrameHook(OnFrame);
}

extern "C" void* GSgfxLayerFindByID(intptr_t id);
extern "C" void PortXD_LayerFifoReport(unsigned frame) {
  static const bool on = [] { const char* v = std::getenv("XD_LAYER_FIFO_LOG"); return v != nullptr && v[0] == '1'; }();
  if (!on) return;
  for (int id = 0; id < 16; id++) {
    const GSgfxLayer* layer = static_cast<const GSgfxLayer*>(GSgfxLayerFindByID(id));
    if (layer == nullptr || (layer->passes[0].unkB8 == 0 && layer->passes[1].unkB8 == 0)) continue;
    std::fprintf(stderr, "[layer fifo] frame %u layer %d [%.31s]: opaque highest %u of %u bytes, translucent highest %u of %u bytes\n", frame, id,
                 layer->name, layer->passes[0].unkB8, layer->passes[0].size, layer->passes[1].unkB8, layer->passes[1].size);
  }
}
