#include "xd_exp_share.h"
#include "xd_gen_rules.h"

#include <settings.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" int PortXD_ModTeamShare(void);

namespace {
std::vector<std::string> sActive;
bool sOn = false;

int SettingMode() {
  const char* o = std::getenv("XD_REQUIRE_ORIGINAL");
  if (o != nullptr && std::strcmp(o, "1") == 0) return 0;
  namespace es = engine::settings;
  const es::Registry& reg = es::Global();
  if (reg.IsOriginal()) return 0;
  const size_t i = reg.Find("gameplay.team_exp_share");
  if (i == es::kNoSetting) return 0;
  switch (reg.ValueOf(i).i) {
  case 0: return 2;
  case 2: return 1;
  default: return 0;
  }
}
}

namespace xd::expshare {

std::vector<std::string> OptionsOf(bool on) {
  std::vector<std::string> o;
  if (on) o.push_back(kOption);
  return o;
}

bool OnIn(const std::vector<std::string>& options) {
  return std::find(options.begin(), options.end(), std::string(kOption)) != options.end();
}

std::vector<std::string> TestSwitch() {
  const char* env = std::getenv("XD_EXP_SHARE_ALL");
  if (env == nullptr || std::strcmp(env, "1") != 0) return {};
  if (const char* o = std::getenv("XD_REQUIRE_ORIGINAL"); o != nullptr && std::strcmp(o, "1") == 0) return {};
  return OptionsOf(true);
}

void SetActive(const std::vector<std::string>& options, const char* why) {
  sActive = options;
  sOn = OnIn(options);
  if (sOn) std::fprintf(stderr, "[exp share] %s: Pokemon that did not battle get half the experience\n", why);
}

bool Active() {
  if (PortXD_ModTeamShare() == 1) return true;
  const int mode = SettingMode();
  if (mode == 2) return false;
  if (mode == 1) return true;
  return sOn || xd::rulegen::AtLeast(6);
}

}

extern "C" {
int PortXD_ExpAllOn(void) { return xd::expshare::Active() ? 1 : 0; }

unsigned PortXD_ExpAllBench(unsigned base, int metCount) {
  const unsigned each = metCount > 0 ? base / static_cast<unsigned>(metCount) : base;
  const unsigned half = std::max(1u, each / 2u);
  std::fprintf(stderr, "[exp share] a Pokemon that did not battle: %u (a participant's share: %u)\n", half, std::max(1u, each));
  return half;
}
}
