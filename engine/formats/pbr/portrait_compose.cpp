#include "pbr_portrait_compose.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

namespace pbr {
namespace portrait {

namespace {

struct Plane {
  int w = 0, h = 0;
  std::vector<float> p;
  Plane(int w_, int h_) : w(w_), h(h_), p(static_cast<size_t>(w_) * h_ * 4, 0.f) {}
  float* at(int x, int y) { return &p[(static_cast<size_t>(y) * w + x) * 4]; }
  const float* at(int x, int y) const { return &p[(static_cast<size_t>(y) * w + x) * 4]; }
};

Plane resample(const Plane& src, float sx0, float sy0, float step, int ow, int oh, float ox0, float oy0) {
  Plane out(ow, oh);
  for (int y = 0; y < oh; y++) {
    const float a0 = sy0 + (y - oy0) * step, a1 = a0 + step;
    for (int x = 0; x < ow; x++) {
      const float b0 = sx0 + (x - ox0) * step, b1 = b0 + step;
      float acc[4] = {0, 0, 0, 0}, wsum = 0.f;
      for (int yy = static_cast<int>(std::floor(a0)); yy < static_cast<int>(std::ceil(a1)); yy++) {
        const float wy = std::min(a1, yy + 1.f) - std::max(a0, static_cast<float>(yy));
        for (int xx = static_cast<int>(std::floor(b0)); xx < static_cast<int>(std::ceil(b1)); xx++) {
          const float wgt = (std::min(b1, xx + 1.f) - std::max(b0, static_cast<float>(xx))) * wy;
          wsum += wgt;
          if (xx < 0 || yy < 0 || xx >= src.w || yy >= src.h) continue;
          const float* q = src.at(xx, yy);
          for (int c = 0; c < 4; c++) acc[c] += q[c] * wgt;
        }
      }
      if (wsum <= 0.f) continue;
      float* o = out.at(x, y);
      for (int c = 0; c < 4; c++) o[c] = acc[c] / wsum;
    }
  }
  return out;
}

std::vector<float> dilate(const std::vector<float>& a, int w, int h, int r) {
  std::vector<float> out(a.size(), 0.f);
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      float m = 0.f;
      for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++) {
          if (dx * dx + dy * dy > r * r + r / 2) continue;
          const int xx = x + dx, yy = y + dy;
          if (xx < 0 || yy < 0 || xx >= w || yy >= h) continue;
          m = std::max(m, a[static_cast<size_t>(yy) * w + xx]);
        }
      out[static_cast<size_t>(y) * w + x] = m;
    }
  return out;
}

std::vector<float> blur_shift(const std::vector<float>& a, int w, int h, float sigma, int dx, int dy) {
  const int rad = std::max(1, static_cast<int>(std::ceil(sigma * 3.f)));
  std::vector<float> k(2 * rad + 1);
  float sum = 0.f;
  for (int i = -rad; i <= rad; i++) sum += (k[i + rad] = std::exp(-0.5f * i * i / (sigma * sigma)));
  for (auto& v : k) v /= sum;
  std::vector<float> t(a.size(), 0.f), o(a.size(), 0.f);
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      float s = 0.f;
      for (int i = -rad; i <= rad; i++) {
        const int xx = x + i - dx;
        if (xx >= 0 && xx < w) s += a[static_cast<size_t>(y) * w + xx] * k[i + rad];
      }
      t[static_cast<size_t>(y) * w + x] = s;
    }
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      float s = 0.f;
      for (int i = -rad; i <= rad; i++) {
        const int yy = y + i - dy;
        if (yy >= 0 && yy < h) s += t[static_cast<size_t>(yy) * w + x] * k[i + rad];
      }
      o[static_cast<size_t>(y) * w + x] = s;
    }
  return o;
}

}

Picture fit_head(const Picture& head, int width, int height, float cut_fraction) {
  Picture none;
  if (head.w <= 0 || head.h <= 0 || head.rgba.size() < static_cast<size_t>(head.w) * head.h * 4) return none;
  Plane src(head.w, head.h);
  const int cut = static_cast<int>(head.h * cut_fraction);
  int x0 = head.w, y0 = head.h, x1 = -1, y1 = -1;
  for (int y = 0; y < head.h; y++)
    for (int x = 0; x < head.w; x++) {
      const uint8_t* q = &head.rgba[(static_cast<size_t>(y) * head.w + x) * 4];
      const float a = y < cut ? q[3] / 255.f : 0.f;
      float* o = src.at(x, y);
      o[0] = q[0] / 255.f * a, o[1] = q[1] / 255.f * a, o[2] = q[2] / 255.f * a, o[3] = a;
      if (a > 0.16f) x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x), y1 = std::max(y1, y);
    }
  if (x1 < 0) return none;
  const float bw = static_cast<float>(x1 - x0 + 1), bh = static_cast<float>(y1 - y0 + 1);
  const float scale = std::min(0.90f * height / bh, 0.76f * width / bw);
  const float cw = bw * scale;
  const float left = 0.49f * width - cw * 0.5f, top = 0.025f * height;
  Plane pic = resample(src, static_cast<float>(x0), static_cast<float>(y0), 1.f / scale, width, height, left, top);
  const size_t n = static_cast<size_t>(width) * height;
  std::vector<float> alpha(n);
  for (size_t i = 0; i < n; i++) alpha[i] = pic.p[i * 4 + 3];
  const int r = std::max(1, static_cast<int>(std::lround(0.005f * width)));
  std::vector<float> ring = dilate(alpha, width, height, r);
  const float sigma = std::max(1.f, 0.010f * width);
  std::vector<float> shadow =
      blur_shift(ring, width, height, sigma, -static_cast<int>(std::lround(0.012f * width)), static_cast<int>(std::lround(0.016f * width)));
  Picture out;
  out.w = width, out.h = height, out.rgba.assign(n * 4, 0);
  const float oc[3] = {30.f / 255.f, 14.f / 255.f, 10.f / 255.f};
  for (size_t i = 0; i < n; i++) {
    const float* h = &pic.p[i * 4];
    const float d = ring[i], sh = 0.60f * shadow[i];
    float c[4];
    for (int k = 0; k < 3; k++) c[k] = h[k] + (1.f - h[3]) * (oc[k] * d);
    c[3] = h[3] + (1.f - h[3]) * (d + (1.f - d) * sh);
    uint8_t* o = &out.rgba[i * 4];
    if (c[3] <= 0.f) continue;
    for (int k = 0; k < 3; k++) o[k] = static_cast<uint8_t>(std::lround(std::clamp(c[k] / c[3], 0.f, 1.f) * 255.f));
    o[3] = static_cast<uint8_t>(std::lround(std::clamp(c[3], 0.f, 1.f) * 255.f));
  }
  return out;
}

Picture read_blob(const std::vector<uint8_t>& file) {
  Picture p;
  if (file.size() < 12) return p;
  uint32_t head[3];
  std::memcpy(head, file.data(), 12);
  if (head[0] != 0x31434146u || head[1] == 0 || head[2] == 0 || head[1] > 8192 || head[2] > 8192) return p;
  const size_t bytes = static_cast<size_t>(head[1]) * head[2] * 4;
  if (file.size() < 12 + bytes) return p;
  p.w = static_cast<int>(head[1]), p.h = static_cast<int>(head[2]);
  p.rgba.assign(file.begin() + 12, file.begin() + 12 + bytes);
  return p;
}

std::vector<uint8_t> write_blob(const Picture& p) {
  std::vector<uint8_t> out(12 + p.rgba.size());
  const uint32_t head[3] = {0x31434146u, static_cast<uint32_t>(p.w), static_cast<uint32_t>(p.h)};
  std::memcpy(out.data(), head, 12);
  if (!p.rgba.empty()) std::memcpy(out.data() + 12, p.rgba.data(), p.rgba.size());
  return out;
}

Picture fill_frames(const Picture& original, const Picture heads[3]) {
  Picture none;
  constexpr int W = 130, H = 320, FH = 106;
  if (original.w != W || original.h != H || original.rgba.size() < static_cast<size_t>(W) * H * 4) return none;
  for (int i = 0; i < 3; i++)
    if (heads[i].w <= 0 || heads[i].rgba.size() < static_cast<size_t>(heads[i].w) * heads[i].h * 4) return none;
  auto px = [&](int x, int y) { return &original.rgba[(static_cast<size_t>(y) * W + x) * 4]; };
  auto outer_colour = [](const uint8_t* q) {
    if (q[3] < 255) return true;
    return (q[0] == 8 && q[1] == 123 && q[2] == 132) || (q[0] == 34 && q[1] == 136 && q[2] == 136) || (q[0] == 68 && q[1] == 153 && q[2] == 170) ||
           (q[0] == 136 && q[1] == 204 && q[2] == 204);
  };
  std::vector<uint8_t> outer(static_cast<size_t>(W) * FH * 4, 0), has_outer(static_cast<size_t>(W) * FH, 0), inner(static_cast<size_t>(W) * FH, 0);
  for (int f = 0; f < 3; f++)
    for (int y = 0; y < FH; y++)
      for (int x = 0; x < W; x++) {
        const uint8_t* q = px(x, f * FH + y);
        const size_t i = static_cast<size_t>(y) * W + x;
        if (outer_colour(q) && !has_outer[i]) {
          has_outer[i] = 1;
          std::memcpy(&outer[i * 4], q, 4);
        }
        if (q[0] == 0 && q[1] == 82 && q[2] == 90) inner[i] = 1;
      }
  for (int y = 0; y < FH; y++) {
    int n = 0, a = W, b = -1;
    for (int x = 0; x < W; x++)
      if (inner[static_cast<size_t>(y) * W + x]) n++, a = std::min(a, x), b = std::max(b, x);
    if (n >= 40)
      for (int x = a; x <= b; x++) inner[static_cast<size_t>(y) * W + x] = 1;
  }
  for (int x = 0; x < W; x++) {
    int n = 0, a = FH, b = -1;
    for (int y = 0; y < FH; y++)
      if (inner[static_cast<size_t>(y) * W + x]) n++, a = std::min(a, y), b = std::max(b, y);
    if (n >= 30)
      for (int y = a; y <= b; y++) inner[static_cast<size_t>(y) * W + x] = 1;
  }
  Picture out;
  out.w = W * 2, out.h = H * 2;
  out.rgba.assign(static_cast<size_t>(out.w) * out.h * 4, 0);
  for (int y = 0; y < out.h; y++) {
    const int oy = y / 2, f = std::min(oy / FH, 2), ty = oy - f * FH;
    for (int x = 0; x < out.w; x++) {
      uint8_t* o = &out.rgba[(static_cast<size_t>(y) * out.w + x) * 4];
      const int ox = x / 2;
      if (oy >= 3 * FH) {
        std::memcpy(o, px(ox, oy), 4);
        continue;
      }
      const size_t i = static_cast<size_t>(ty) * W + ox;
      if (has_outer[i]) {
        std::memcpy(o, &outer[i * 4], 4);
        continue;
      }
      o[0] = o[1] = o[2] = 0, o[3] = 255;
      if (inner[i]) o[0] = 0, o[1] = 82, o[2] = 90;
    }
  }
  for (int f = 0; f < 3; f++) {
    const Picture& hp = heads[f];
    int x0 = hp.w, y0 = hp.h, x1 = -1, y1 = -1;
    for (int y = 0; y < hp.h; y++)
      for (int x = 0; x < hp.w; x++)
        if (hp.rgba[(static_cast<size_t>(y) * hp.w + x) * 4 + 3] > 40) x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x), y1 = std::max(y1, y);
    if (x1 < 0) return none;
    const float bw = static_cast<float>(x1 - x0 + 1), bh = static_cast<float>(y1 - y0 + 1);
    const float fw = 2.f * W, fh = 2.f * FH;
    const float scale = std::min(0.74f * fw / bw, 0.90f * fh / bh);
    const float left = 0.5f * fw - bw * scale * 0.5f, top = fh - bh * scale;
    Plane src(hp.w, hp.h);
    for (int y = 0; y < hp.h; y++)
      for (int x = 0; x < hp.w; x++) {
        const uint8_t* q = &hp.rgba[(static_cast<size_t>(y) * hp.w + x) * 4];
        const float a = q[3] / 255.f;
        float* s = src.at(x, y);
        s[0] = q[0] / 255.f * a, s[1] = q[1] / 255.f * a, s[2] = q[2] / 255.f * a, s[3] = a;
      }
    const Plane pic = resample(src, static_cast<float>(x0), static_cast<float>(y0), 1.f / scale, static_cast<int>(fw), static_cast<int>(fh), left, top);
    for (int y = 0; y < static_cast<int>(fh); y++)
      for (int x = 0; x < static_cast<int>(fw); x++) {
        if (has_outer[static_cast<size_t>(y / 2) * W + x / 2]) continue;
        const float* s = pic.at(x, y);
        if (s[3] <= 0.f) continue;
        uint8_t* o = &out.rgba[(static_cast<size_t>(f * FH * 2 + y) * out.w + x) * 4];
        for (int k = 0; k < 3; k++) o[k] = static_cast<uint8_t>(std::lround(std::clamp(s[k] + (1.f - s[3]) * o[k] / 255.f, 0.f, 1.f) * 255.f));
      }
  }
  return out;
}

}
}
