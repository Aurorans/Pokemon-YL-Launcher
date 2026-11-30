



#include "launcher_text_check.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace tc = launcher::textcheck;

static int sFailures = 0;
#define CHECK(cond)                                                                                                    \
  do {                                                                                                                 \
    if (!(cond)) {                                                                                                     \
      std::fprintf(stderr, "FAILED line %d: %s\n", __LINE__, #cond);                                                   \
      sFailures++;                                                                                                     \
    }                                                                                                                  \
  } while (0)

static SDL_Texture* MakeTexture(SDL_Renderer* r, bool leftOpaque) {
  constexpr int kSide = 8;
  std::vector<Uint8> px(kSide * kSide * 4);
  for (int y = 0; y < kSide; y++) {
    for (int x = 0; x < kSide; x++) {
      Uint8* p = &px[(y * kSide + x) * 4];
      p[0] = p[1] = p[2] = 255;
      p[3] = (x < kSide / 2 && !leftOpaque) ? 0 : 255;
    }
  }
  SDL_Texture* t = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, kSide, kSide);
  if (t == nullptr) return nullptr;
  SDL_UpdateTexture(t, nullptr, px.data(), kSide * 4);
  SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
  SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
  return t;
}

int main(int, char**) {

  std::string why;
  CHECK(tc::AtlasFits(4096, 8192, 8192, 0, &why));
  CHECK(!tc::AtlasFits(4096, 16384, 8192, 0, &why));
  CHECK(why.find("8192") != std::string::npos);
  CHECK(tc::AtlasFits(4096, 16384, 16384, 0, &why));
  CHECK(!tc::AtlasFits(4096, 16384, 16384, 4096LL * 4096, &why));
  CHECK(tc::AtlasFits(4096, 4096, 0, 4096LL * 4096, &why));
  CHECK(!tc::AtlasFits(0, 0, 0, 0, &why));


  {
    std::vector<unsigned char> px(16 * 16 * 4, 255);
    float u = 0, v = 0;
    CHECK(!tc::FindSpot(px.data(), 16, 16, 0, &u, &v));
    CHECK(tc::FindSpot(px.data(), 16, 16, 255, &u, &v));
    for (int y = 10; y < 13; y++)
      for (int x = 4; x < 7; x++) px[(y * 16 + x) * 4 + 3] = 0;
    CHECK(tc::FindSpot(px.data(), 16, 16, 0, &u, &v));
    CHECK(u > 5.0f / 16 && u < 6.0f / 16 && v > 11.0f / 16 && v < 12.0f / 16);
  }


#if defined(_WIN32)
  _putenv_s("XD_LAUNCHER_TEXT_TEST", "maxtexture:2048,notexture:2,noatlas:1,nosample:direct3d11");
#else
  setenv("XD_LAUNCHER_TEXT_TEST", "maxtexture:2048,notexture:2,noatlas:1,nosample:direct3d11", 1);
#endif
  const tc::TestSwitches t = tc::TestSwitches::FromEnv();
  CHECK(t.any && t.maxTexture == 2048 && t.noTextureBelow == 2 && t.noAtlasBelow == 1 && t.noSampleRenderer == "direct3d11");

  if (!SDL_Init(SDL_INIT_VIDEO)) {
    std::fprintf(stderr, "no SDL video: %s (renderer checks skipped)\n", SDL_GetError());
    return sFailures;
  }
  SDL_Window* window = SDL_CreateWindow("text check test", 64, 64, SDL_WINDOW_HIDDEN);
  int renderers = 0;
  for (int i = 0; window != nullptr && i < SDL_GetNumRenderDrivers(); i++) {
    const char* name = SDL_GetRenderDriver(i);
    SDL_Renderer* r = SDL_CreateRenderer(window, name);
    if (r == nullptr) {
      std::printf("%-12s not made here: %s\n", name, SDL_GetError());
      continue;
    }
    renderers++;
    std::string detail;
    const tc::Probe good = tc::SampleCheck(r, &detail);
    std::printf("%-12s %s | good texture: %s (%s)\n", name, tc::RendererInfo(r).c_str(),
                good == tc::Probe::kPass ? "pass" : good == tc::Probe::kFail ? "FAIL" : "cannot", detail.c_str());
    CHECK(good == tc::Probe::kPass);
    if (SDL_Texture* bad = MakeTexture(r, true)) {
      const tc::Probe p = tc::DrawCheck(r, bad, 0.25f, 0.5f, 0.75f, 0.5f, &detail, 0.125f, 0.125f);
      std::printf("%-12s blocks texture: %s (%s)\n", name, p == tc::Probe::kFail ? "caught" : "NOT caught", detail.c_str());
      CHECK(p == tc::Probe::kFail);
      SDL_DestroyTexture(bad);
    }

    const tc::Probe none = tc::DrawCheck(r, nullptr, 0.25f, 0.5f, 0.75f, 0.5f, &detail, 0.125f, 0.125f);
    std::printf("%-12s no texture:     %s (%s)\n", name, none == tc::Probe::kFail ? "caught" : "NOT caught", detail.c_str());
    CHECK(none == tc::Probe::kFail);
    SDL_DestroyRenderer(r);
  }
  CHECK(renderers > 0);
  if (window != nullptr) SDL_DestroyWindow(window);
  SDL_Quit();
  std::printf("%s (%d failures)\n", sFailures == 0 ? "ALL OK" : "FAILED", sFailures);
  return sFailures;
}
