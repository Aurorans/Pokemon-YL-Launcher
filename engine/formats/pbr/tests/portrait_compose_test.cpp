

#include <cmath>
#include <cstdio>
#include <vector>

#include "pbr_portrait_compose.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

int main() {
  pbr::portrait::Picture head;
  head.w = head.h = 512;
  head.rgba.assign(512 * 512 * 4, 0);
  for (int y = 0; y < 512; y++)
    for (int x = 0; x < 512; x++) {
      const float dx = (x - 256) / 150.f, dy = (y - 200) / 180.f;
      uint8_t* p = &head.rgba[(y * 512 + x) * 4];
      if (dx * dx + dy * dy <= 1.f && y < 480) {
        p[0] = 200, p[1] = 40, p[2] = 30, p[3] = 255;
        if (std::fabs(dx) < 0.3f && std::fabs(dy) < 0.3f) p[0] = 240, p[1] = 220, p[2] = 20;
      }
    }
  for (auto& s : {std::pair<int, int>{400, 300}, std::pair<int, int>{206, 150}}) {
    const pbr::portrait::Picture out = pbr::portrait::fit_head(head, s.first, s.second);
    CHECK(out.w == s.first && out.h == s.second && out.rgba.size() == (size_t)s.first * s.second * 4);
    int x0 = out.w, y0 = out.h, x1 = -1, y1 = -1;
    long dark = 0, solid = 0;
    for (int y = 0; y < out.h; y++)
      for (int x = 0; x < out.w; x++) {
        const uint8_t* p = &out.rgba[(y * out.w + x) * 4];
        if (p[3] > 200) {
          x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y), solid++;
          if (p[0] < 60 && p[1] < 40) dark++;
        }
      }
    CHECK(x1 > 0);
    CHECK(y0 <= (int)(0.06f * out.h));
    CHECK(y1 - y0 + 1 >= (int)(0.80f * out.h));
    CHECK(x1 - x0 + 1 <= (int)(0.80f * out.w));
    CHECK(dark > 0 && dark < solid / 4);

    long shadow = 0;
    for (int y = y1; y < out.h; y++)
      for (int x = 0; x < out.w; x++) {
        const uint8_t* p = &out.rgba[(y * out.w + x) * 4];
        if (p[3] > 10 && p[3] < 200 && p[0] < 20) shadow++;
      }
    CHECK(shadow > 0 || y1 >= out.h - 2);
  }
  CHECK(pbr::portrait::fit_head(pbr::portrait::Picture{}, 400, 300).w == 0);
  std::vector<uint8_t> raw(12 + 4 * 4 * 4, 7);
  const uint32_t hd[3] = {0x31434146u, 4, 4};
  for (int i = 0; i < 12; i++) raw[i] = reinterpret_cast<const uint8_t*>(hd)[i];
  CHECK(pbr::portrait::read_blob(raw).w == 4);
  CHECK(pbr::portrait::read_blob(std::vector<uint8_t>(8, 0)).w == 0);
  CHECK(pbr::portrait::write_blob(pbr::portrait::read_blob(raw)).size() == raw.size());
  std::printf(fails ? "portrait_compose_test: %d FAILED\n" : "portrait_compose_test: ok\n", fails);
  return fails ? 1 : 0;
}
