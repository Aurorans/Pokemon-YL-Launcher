#pragma once

#include <SDL3/SDL.h>

#include <string>

namespace launcher::textcheck {

enum class Probe { kPass, kFail, kCannot };

struct TestSwitches {
  int maxTexture = 0;
  int noTextureBelow = 0;
  int noAtlasBelow = 0;
  std::string noSampleRenderer;
  bool any = false;
  static TestSwitches FromEnv();
};

std::string RendererInfo(SDL_Renderer* renderer);
int MaxTextureSize(SDL_Renderer* renderer);
bool AtlasFits(int width, int height, int maxTexture, long long texelBudget, std::string* why);

Probe DrawCheck(SDL_Renderer* renderer, SDL_Texture* texture, float uClear, float vClear, float uSolid, float vSolid,
                std::string* detail, float halfU, float halfV);
Probe SampleCheck(SDL_Renderer* renderer, std::string* detail);
bool FindSpot(const unsigned char* rgba, int width, int height, unsigned char alpha, float* u, float* v);

}
