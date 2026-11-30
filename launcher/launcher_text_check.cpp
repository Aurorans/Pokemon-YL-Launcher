#include "launcher_text_check.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace launcher::textcheck {

TestSwitches TestSwitches::FromEnv() {
  TestSwitches t;
  const char* env = std::getenv("XD_LAUNCHER_TEXT_TEST");
  if (env == nullptr || *env == '\0') return t;
  std::string all(env);
  size_t at = 0;
  while (at <= all.size()) {
    size_t end = all.find(',', at);
    if (end == std::string::npos) end = all.size();
    const std::string item = all.substr(at, end - at);
    const size_t colon = item.find(':');
    const std::string key = item.substr(0, colon);
    const std::string value = colon == std::string::npos ? std::string() : item.substr(colon + 1);
    if (key == "maxtexture") t.maxTexture = std::atoi(value.c_str());
    else if (key == "notexture") t.noTextureBelow = std::atoi(value.c_str());
    else if (key == "noatlas") t.noAtlasBelow = std::atoi(value.c_str());
    else if (key == "nosample") t.noSampleRenderer = value;
    at = end + 1;
  }
  t.any = t.maxTexture > 0 || t.noTextureBelow > 0 || t.noAtlasBelow > 0 || !t.noSampleRenderer.empty();
  return t;
}

int MaxTextureSize(SDL_Renderer* renderer) {
  return static_cast<int>(
      SDL_GetNumberProperty(SDL_GetRendererProperties(renderer), SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 0));
}

std::string RendererInfo(SDL_Renderer* renderer) {
  const char* name = SDL_GetRendererName(renderer);
  std::string text = name != nullptr ? name : "?";
  text += ", textures up to " + std::to_string(MaxTextureSize(renderer)) + " px";
  if (name != nullptr && (std::strcmp(name, "opengles2") == 0 || std::strcmp(name, "opengl") == 0)) {
    using GetString = const unsigned char* (*)(unsigned int);
    if (auto get = reinterpret_cast<GetString>(SDL_GL_GetProcAddress("glGetString"))) {
      const auto str = [&](unsigned int id) {
        const unsigned char* s = get(id);
        return s != nullptr ? std::string(reinterpret_cast<const char*>(s)) : std::string("?");
      };
      text += ", GL: " + str(0x1F00) + " / " + str(0x1F01) + " / " + str(0x1F02);
    }
  }
  return text;
}

bool AtlasFits(int width, int height, int maxTexture, long long texelBudget, std::string* why) {
  if (width <= 0 || height <= 0) {
    if (why) *why = "the letters could not be packed";
    return false;
  }
  if (maxTexture > 0 && (width > maxTexture || height > maxTexture)) {
    if (why) *why = "bigger than the " + std::to_string(maxTexture) + " px the driver takes";
    return false;
  }
  if (texelBudget > 0 && static_cast<long long>(width) * height > texelBudget) {
    if (why) *why = "more than the " + std::to_string(texelBudget / (1024 * 1024)) + " M pixels kept for it on a phone";
    return false;
  }
  return true;
}

Probe DrawCheck(SDL_Renderer* renderer, SDL_Texture* texture, float uClear, float vClear, float uSolid, float vSolid,
                std::string* detail, float halfU, float halfV) {
  constexpr int kW = 12, kH = 4;
  SDL_Texture* target = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, kW, kH);
  if (target == nullptr) {
    if (detail) *detail = std::string("no render target: ") + SDL_GetError();
    return Probe::kCannot;
  }
  SDL_Texture* oldTarget = SDL_GetRenderTarget(renderer);
  Uint8 r = 0, g = 0, b = 0, a = 0;
  SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
  Probe result = Probe::kCannot;
  if (SDL_SetRenderTarget(renderer, target)) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_Vertex v[8];
    const float spots[2][2] = {{uClear, vClear}, {uSolid, vSolid}};
    for (int q = 0; q < 2; q++) {
      const float x0 = q * 4.0f, x1 = x0 + 4.0f;
      const float xs[4] = {x0, x1, x1, x0}, ys[4] = {0, 0, 4, 4};
      for (int k = 0; k < 4; k++) {
        SDL_Vertex& p = v[q * 4 + k];
        p.position = {xs[k], ys[k]};
        p.color = {1.0f, 1.0f, 1.0f, 1.0f};
        p.tex_coord = {spots[q][0] + (k == 1 || k == 2 ? halfU : -halfU), spots[q][1] + (k >= 2 ? halfV : -halfV)};
      }
    }
    const int idx[12] = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7};
    SDL_Vertex w[4];
    for (int k = 0; k < 4; k++) {
      w[k] = v[k];
      w[k].position.x += 8.0f;
    }
    const bool drawn = SDL_RenderGeometry(renderer, texture, v, 8, idx, 12) && SDL_RenderGeometry(renderer, nullptr, w, 4, idx, 6);
    SDL_Surface* got = drawn ? SDL_RenderReadPixels(renderer, nullptr) : nullptr;
    SDL_Surface* rgba = got != nullptr ? SDL_ConvertSurface(got, SDL_PIXELFORMAT_RGBA32) : nullptr;
    if (rgba != nullptr && rgba->w >= kW && rgba->h >= kH) {
      const auto px = [&](int x, int y) { return static_cast<const Uint8*>(rgba->pixels) + y * rgba->pitch + x * 4; };
      const Uint8* clear = px(1, 1);
      const Uint8* solid = px(6, 2);
      const Uint8* plain = px(10, 1);
      const bool clearOk = clear[0] < 48 && clear[1] < 48 && clear[2] < 48;
      const bool solidOk = solid[0] > 200 && solid[1] > 200 && solid[2] > 200;
      const bool plainOk = plain[0] > 200 && plain[1] > 200 && plain[2] > 200;
      char buf[220];
      std::snprintf(buf, sizeof buf,
                    "transparent spot drew %d,%d,%d (want dark), white spot drew %d,%d,%d (want white), untextured %d,%d,%d (want white)",
                    clear[0], clear[1], clear[2], solid[0], solid[1], solid[2], plain[0], plain[1], plain[2]);
      if (detail) *detail = buf;
      result = !plainOk ? Probe::kCannot : clearOk && solidOk ? Probe::kPass : Probe::kFail;
    } else if (detail) {
      *detail = std::string(drawn ? "no read-back: " : "no drawing: ") + SDL_GetError();
    }
    if (rgba != nullptr) SDL_DestroySurface(rgba);
    if (got != nullptr) SDL_DestroySurface(got);
  } else if (detail) {
    *detail = std::string("render target refused: ") + SDL_GetError();
  }
  SDL_SetRenderTarget(renderer, oldTarget);
  SDL_SetRenderDrawColor(renderer, r, g, b, a);
  SDL_DestroyTexture(target);
  return result;
}

Probe SampleCheck(SDL_Renderer* renderer, std::string* detail) {
  constexpr int kSide = 8;
  std::vector<Uint8> pixels(kSide * kSide * 4);
  for (int y = 0; y < kSide; y++) {
    for (int x = 0; x < kSide; x++) {
      Uint8* p = &pixels[(y * kSide + x) * 4];
      p[0] = p[1] = p[2] = 255;
      p[3] = x < kSide / 2 ? 0 : 255;
    }
  }
  SDL_Texture* tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, kSide, kSide);
  if (tex == nullptr) {
    if (detail) *detail = std::string("no texture: ") + SDL_GetError();
    return Probe::kCannot;
  }
  SDL_UpdateTexture(tex, nullptr, pixels.data(), kSide * 4);
  SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
  SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
  const Probe p = DrawCheck(renderer, tex, 0.25f, 0.5f, 0.75f, 0.5f, detail, 1.0f / kSide, 1.0f / kSide);
  SDL_DestroyTexture(tex);
  return p;
}

bool FindSpot(const unsigned char* rgba, int width, int height, unsigned char alpha, float* u, float* v) {
  if (rgba == nullptr || width < 3 || height < 3) return false;
  for (int y = height - 2; y >= 1; y--) {
    for (int x = width - 2; x >= 1; x--) {
      bool clear = true;
      for (int dy = -1; dy <= 1 && clear; dy++) {
        for (int dx = -1; dx <= 1 && clear; dx++) {
          clear = rgba[((y + dy) * width + (x + dx)) * 4 + 3] == alpha;
        }
      }
      if (clear) {
        *u = (x + 0.5f) / width;
        *v = (y + 0.5f) / height;
        return true;
      }
    }
  }
  return false;
}

}
