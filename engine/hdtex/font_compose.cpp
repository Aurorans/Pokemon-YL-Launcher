#include "font_compose.h"

#include <algorithm>
#include <cmath>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <map>

namespace engine::hdtex {
namespace {

uint16_t Be16(const uint8_t* p) { return static_cast<uint16_t>(p[0] << 8 | p[1]); }
uint32_t Be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
void Put16(std::vector<uint8_t>& v, uint16_t x) { v.push_back(uint8_t(x >> 8)), v.push_back(uint8_t(x)); }
void Put32(std::vector<uint8_t>& v, uint32_t x) {
  for (int i = 0; i < 4; i++) v.push_back(uint8_t(x >> (24 - 8 * i)));
}

struct Font {
  uint16_t id = 0;
  uint8_t cellW = 0, cellH = 0;
  std::map<uint32_t, FontGlyph> letters;
};

template <class F> bool WalkBlocks(const uint8_t* t, size_t size, F each) {
  if (t == nullptr || size < 24) return false;
  size_t p = 0;
  bool any = false;
  for (int guard = 0; guard < 256 && p + 24 <= size; guard++) {
    if (Be16(t + p) == 0xFFFF) break;
    const uint32_t next = Be32(t + p + 4);
    const size_t info = p + 8;
    const uint16_t count = Be16(t + info);
    const uint32_t dataOff = Be32(t + info + 4);
    if (info + 16 + size_t(count) * 8 > size) return any;
    each(p, Be16(t + p), t[p + 2], t[p + 3], info, count, dataOff);
    any = true;
    if (next == 0) break;
    p += next;
  }
  return any;
}

void ParseInto(std::vector<Font>& fonts, const uint8_t* t, size_t size) {
  WalkBlocks(t, size, [&](size_t, uint16_t id, uint8_t cw, uint8_t ch, size_t info, uint16_t count, uint32_t dataOff) {
    Font* f = nullptr;
    for (Font& x : fonts)
      if (x.id == id) f = &x;
    if (f == nullptr) {
      fonts.push_back(Font{id, cw, ch, {}});
      f = &fonts.back();
    }
    for (uint32_t i = 0; i < count; i++) {
      const uint8_t* e = t + info + 16 + i * 8;
      const uint32_t code = Be16(e), w = e[2], h = e[3], bits = Be32(e + 4);
      const size_t src = info + dataOff + (bits & 0xFFFFFF);
      const uint32_t rb = (w + 1) / 2;
      if (w == 0 || h == 0 || src + size_t(rb) * h > size || f->letters.count(code)) continue;
      FontGlyph g;
      g.w = int(w), g.h = int(h), g.yofs = int(int8_t(uint8_t(bits >> 24)));
      g.px.resize(size_t(w) * h);
      for (uint32_t y = 0; y < h; y++)
        for (uint32_t x = 0; x < w; x++) {
          const uint8_t b = t[src + y * rb + x / 2];
          g.px[size_t(y) * w + x] = (x & 1) ? (b & 15) : (b >> 4);
        }
      f->letters.emplace(code, std::move(g));
    }
  });
}
std::vector<Font> Parse(const uint8_t* t, size_t size) {
  std::vector<Font> fonts;
  ParseInto(fonts, t, size);
  return fonts;
}

struct Ink {
  int x0 = INT_MAX, x1 = INT_MIN, y0 = INT_MAX, y1 = INT_MIN;
  bool Any() const { return x0 <= x1; }
  int W() const { return x1 - x0 + 1; }
  int H() const { return y1 - y0 + 1; }
};
Ink InkOf(const FontGlyph& g, int fromY = INT_MIN, int toY = INT_MAX) {
  Ink k;
  for (int r = 0; r < g.h; r++) {
    const int y = g.yofs + r;
    if (y < fromY || y > toY) continue;
    for (int x = 0; x < g.w; x++)
      if (g.px[size_t(r) * g.w + x] != 0) k.x0 = std::min(k.x0, x), k.x1 = std::max(k.x1, x), k.y0 = std::min(k.y0, y), k.y1 = std::max(k.y1, y);
  }
  return k;
}
int Centre2(const FontGlyph& g, int fromY = INT_MIN, int toY = INT_MAX) {
  long sum = 0, wsum = 0;
  for (int r = 0; r < g.h; r++) {
    const int y = g.yofs + r;
    if (y < fromY || y > toY) continue;
    for (int x = 0; x < g.w; x++) sum += long(g.px[size_t(r) * g.w + x]) * (2 * x), wsum += g.px[size_t(r) * g.w + x];
  }
  return wsum == 0 ? 0 : int((sum + wsum / 2) / wsum);
}
std::vector<std::pair<int, int>> Bands(const FontGlyph& g) {
  std::vector<std::pair<int, int>> out;
  bool in = false;
  for (int r = 0; r < g.h; r++) {
    bool ink = false;
    for (int x = 0; x < g.w; x++) ink = ink || g.px[size_t(r) * g.w + x] != 0;
    const int y = g.yofs + r;
    if (ink && !in) out.push_back({y, y});
    if (ink) out.back().second = y;
    in = ink;
  }
  return out;
}

struct Canvas {
  static constexpr int kX = 64, kY = 128, kW = 192, kH = 256;
  std::vector<uint8_t> px = std::vector<uint8_t>(size_t(kW) * kH, 0);
  void Put(int x, int y, uint8_t v) {
    x += kX, y += kY;
    if (x < 0 || y < 0 || x >= kW || y >= kH) return;
    uint8_t& d = px[size_t(y) * kW + x];
    d = std::max(d, v);
  }
  void Blit(const FontGlyph& g, int dx, int dy, int fromY = INT_MIN, int toY = INT_MAX) {
    for (int r = 0; r < g.h; r++) {
      const int y = g.yofs + r;
      if (y < fromY || y > toY) continue;
      for (int x = 0; x < g.w; x++)
        if (const uint8_t v = g.px[size_t(r) * g.w + x]) Put(x + dx, y + dy, v);
    }
  }
  bool Done(int advance, int cellH, FontGlyph& out) const {
    int x0 = INT_MAX, x1 = INT_MIN, y0 = INT_MAX, y1 = INT_MIN;
    for (int y = 0; y < kH; y++)
      for (int x = 0; x < kW; x++)
        if (px[size_t(y) * kW + x]) x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
    if (x0 > x1) return false;
    x0 -= kX, x1 -= kX, y0 -= kY, y1 -= kY;
    const int shift = x0 < 0 ? -x0 : 0;
    int w = std::max(advance + shift, x1 + shift + 1);
    if (y1 - y0 + 1 > cellH) return false;
    if (w > 255 || y0 < -128 || y0 > 127) return false;
    out.w = w, out.h = y1 - y0 + 1, out.yofs = y0;
    out.px.assign(size_t(out.w) * out.h, 0);
    for (int y = y0; y <= y1; y++)
      for (int x = 0; x < w; x++) {
        const int cx = x - shift + kX, cy = y + kY;
        if (cx >= 0 && cx < kW) out.px[size_t(y - y0) * w + x] = px[size_t(cy) * kW + cx];
      }
    return true;
  }
};

enum class Mark { None, Acute, Grave, Circ, Diaer, Tilde, Cedil };
struct Accented {
  char32_t c, base;
  Mark mark;
};
const Accented kAccented[] = {
    {U'\u00E1', 'a', Mark::Acute}, {U'\u00E9', 'e', Mark::Acute}, {U'\u00ED', 'i', Mark::Acute}, {U'\u00F3', 'o', Mark::Acute}, {U'\u00FA', 'u', Mark::Acute},
    {U'\u00E0', 'a', Mark::Grave}, {U'\u00E8', 'e', Mark::Grave}, {U'\u00EC', 'i', Mark::Grave}, {U'\u00F2', 'o', Mark::Grave}, {U'\u00F9', 'u', Mark::Grave},
    {U'\u00E2', 'a', Mark::Circ},  {U'\u00EA', 'e', Mark::Circ},  {U'\u00EE', 'i', Mark::Circ},  {U'\u00F4', 'o', Mark::Circ},  {U'\u00FB', 'u', Mark::Circ},
    {U'\u00E4', 'a', Mark::Diaer}, {U'\u00EB', 'e', Mark::Diaer}, {U'\u00EF', 'i', Mark::Diaer}, {U'\u00F6', 'o', Mark::Diaer}, {U'\u00FC', 'u', Mark::Diaer},
    {U'\u00F1', 'n', Mark::Tilde}, {U'\u00E7', 'c', Mark::Cedil},
    {U'\u00C1', 'A', Mark::Acute}, {U'\u00C9', 'E', Mark::Acute}, {U'\u00CD', 'I', Mark::Acute}, {U'\u00D3', 'O', Mark::Acute}, {U'\u00DA', 'U', Mark::Acute},
    {U'\u00C0', 'A', Mark::Grave}, {U'\u00C8', 'E', Mark::Grave}, {U'\u00CC', 'I', Mark::Grave}, {U'\u00D2', 'O', Mark::Grave}, {U'\u00D9', 'U', Mark::Grave},
    {U'\u00C2', 'A', Mark::Circ},  {U'\u00CA', 'E', Mark::Circ},  {U'\u00CE', 'I', Mark::Circ},  {U'\u00D4', 'O', Mark::Circ},  {U'\u00DB', 'U', Mark::Circ},
    {U'\u00C4', 'A', Mark::Diaer}, {U'\u00CB', 'E', Mark::Diaer}, {U'\u00CF', 'I', Mark::Diaer}, {U'\u00D6', 'O', Mark::Diaer}, {U'\u00DC', 'U', Mark::Diaer},
    {U'\u00D1', 'N', Mark::Tilde}, {U'\u00C7', 'C', Mark::Cedil},
};
const Accented* AccentedOf(char32_t c) {
  for (const Accented& a : kAccented)
    if (a.c == c) return &a;
  return nullptr;
}
bool Upper(char32_t c) { return (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE); }

const std::vector<char32_t> kChars = [] {
  std::vector<char32_t> v = {U';', U'"', U'\u00B7', U'\u00B0', U'\u2013', U'\u2014', U'\u2026', U'\u00BF', U'\u00A1', U'\u00AB', U'\u00BB', U'\u00DF', U'\u2039', U'\u203A'};
  for (const Accented& a : kAccented) v.push_back(a.c);
  for (char32_t c : {U'\u3001', U'\u301C', U'\uFF08', U'\uFF09'}) v.push_back(c);
  for (char32_t c : {U'\u2605', U'\u2606', U'\u2665', U'\u25CF'}) v.push_back(c);
  return v;
}();

class Maker {
 public:
  explicit Maker(const Font& f) : f_(f) {}

  bool Make(char32_t c, FontGlyph& out) {
    target_ = c;
    switch (c) {
      case U';': return Semicolon(out);
      case U'"': return Twice(U'\'', out);
      case U'\u00B7': return MiddleDot(out);
      case U'\u00B0': return Degree(out);
      case U'\u2013': return Dash('n', out);
      case U'\u2014': return Dash('M', out);
      case U'\u2026': return Ellipsis(out);
      case U'\u00BF': return Turned(U'?', out);
      case U'\u00A1': return Turned(U'!', out);
      case U'\u00AB': return Guillemet(U'<', out);
      case U'\u00BB': return Guillemet(U'>', out);
      case U'\u2039': return Single(U'<', out);
      case U'\u203A': return Single(U'>', out);
      case U'\u00DF': return SharpS(out);
      case U'\u3001': return Wide(U',', true, out);
      case U'\u301C': return Wide(U'~', false, out, true);
      case U'\uFF08': return Wide(U'(', false, out);
      case U'\uFF09': return Wide(U')', false, out);
      default: break;
    }
    if (c == U'\u2605' || c == U'\u2606' || c == U'\u2665' || c == U'\u25CF') return Symbol(c, out);
    if (const Accented* a = AccentedOf(c)) return AccentLetter(*a, out);
    return false;
  }

 private:
  const Font& f_;
  char32_t target_ = 0;

  const FontGlyph* Get(char32_t c) const {
    if (c == target_) return nullptr;
    const auto it = f_.letters.find(uint32_t(c));
    return it == f_.letters.end() || !InkOf(it->second).Any() ? nullptr : &it->second;
  }
  bool Done(const Canvas& cv, int advance, FontGlyph& out) const { return cv.Done(advance, f_.cellH, out); }

  static bool InStar(double x, double y, double k) {
    double px[10], py[10];
    for (int i = 0; i < 10; i++) {
      const double a = -3.14159265358979 / 2 + i * 3.14159265358979 / 5, r = (i % 2 == 0 ? 1.0 : 0.4) * k;
      px[i] = r * std::cos(a), py[i] = r * std::sin(a);
    }
    bool in = false;
    for (int i = 0, j = 9; i < 10; j = i++)
      if ((py[i] > y) != (py[j] > y) && x < (px[j] - px[i]) * (y - py[i]) / (py[j] - py[i]) + px[i]) in = !in;
    return in;
  }
  bool Symbol(char32_t c, FontGlyph& out) {
    const FontGlyph* h = Get(U'H');
    if (h == nullptr) h = Get(U'A');
    if (h == nullptr) h = Get(U'0');
    if (h == nullptr) return false;
    const Ink k = InkOf(*h);
    const int size = std::max(5, k.H());
    const int bottom = k.y1;
    const double half = size / 2.0;
    Canvas cv;
    for (int py = 0; py < size; py++)
      for (int pxl = 0; pxl < size; pxl++) {
        int hit = 0;
        for (int sy = 0; sy < 4; sy++)
          for (int sx = 0; sx < 4; sx++) {
            const double x = (pxl + (sx + 0.5) / 4 - half) / half, y = (py + (sy + 0.5) / 4 - half) / half;
            bool in = false;
            if (c == U'\u2665') {
              const double hx = x * 1.2, hy = 0.13 - y * 1.15;
              const double t = hx * hx + hy * hy - 1;
              in = t * t * t - hx * hx * hy * hy * hy <= 0;
            } else if (c == U'\u25CF') {
              in = x * x + y * y <= 0.6 * 0.6;
            } else {
              in = InStar(x, y + 0.08, 1.12) && (c == U'\u2605' || !InStar(x, y + 0.08, 0.52));
            }
            hit += in;
          }
        if (hit) cv.Put(pxl, bottom - size + 1 + py, uint8_t((hit * 15 + 8) / 16 ? (hit * 15 + 8) / 16 : 1));
      }
    return Done(cv, size + 1, out);
  }
  bool Semicolon(FontGlyph& out) {
    const FontGlyph* colon = Get(U':');
    const FontGlyph* comma = Get(U',');
    if (colon == nullptr || comma == nullptr) return false;
    const auto bands = Bands(*colon);
    if (bands.size() < 2) return false;
    const auto low = bands.back();
    const Ink k = InkOf(*comma);
    const int headTo = k.y0 + (low.second - low.first);
    Canvas cv;
    cv.Blit(*colon, 0, 0, bands.front().first, bands[bands.size() - 2].second);
    const int dx2 = Centre2(*colon, low.first, low.second) - Centre2(*comma, k.y0, headTo);
    cv.Blit(*comma, dx2 >= 0 ? (dx2 + 1) / 2 : -((-dx2 + 1) / 2), low.first - k.y0);
    return Done(cv, colon->w, out);
  }
  bool Twice(char32_t one, FontGlyph& out) {
    const FontGlyph* g = Get(one);
    if (g == nullptr) return false;
    const Ink k = InkOf(*g);
    const int gap = std::max(1, k.W());
    Canvas cv;
    cv.Blit(*g, 0, 0);
    cv.Blit(*g, k.W() + gap, 0);
    return Done(cv, g->w + k.W() + gap, out);
  }
  bool MiddleDot(FontGlyph& out) {
    const FontGlyph* dot = Get(U'.');
    const FontGlyph* hy = Get(U'-');
    if (dot == nullptr || hy == nullptr) return false;
    const Ink d = InkOf(*dot), h = InkOf(*hy);
    const int dy2 = (h.y0 + h.y1) - (d.y0 + d.y1);
    Canvas cv;
    cv.Blit(*dot, 0, dy2 >= 0 ? dy2 / 2 : -((-dy2 + 1) / 2));
    return Done(cv, dot->w, out);
  }
  bool Degree(FontGlyph& out) {
    const FontGlyph* o = Get(U'\u00BA');
    if (o == nullptr) return false;
    const auto bands = Bands(*o);
    Canvas cv;
    cv.Blit(*o, 0, 0, bands.front().first, bands.front().second);
    return Done(cv, o->w, out);
  }
  bool Dash(char32_t like, FontGlyph& out) {
    const FontGlyph* hy = Get(U'-');
    const FontGlyph* w = Get(like);
    if (hy == nullptr || w == nullptr) return false;
    const Ink h = InkOf(*hy);
    const int want = std::max(h.W(), InkOf(*w).W());
    const int extra = want - h.W(), mid = h.x0 + h.W() / 2;
    Canvas cv;
    for (int r = 0; r < hy->h; r++)
      for (int x = 0; x < hy->w; x++) {
        const uint8_t v = hy->px[size_t(r) * hy->w + x];
        if (v == 0) continue;
        const int y = hy->yofs + r;
        if (x < mid) cv.Put(x, y, v);
        else if (x > mid) cv.Put(x + extra, y, v);
        else
          for (int k = 0; k <= extra; k++) cv.Put(x + k, y, v);
      }
    return Done(cv, hy->w + extra, out);
  }
  bool Ellipsis(FontGlyph& out) {
    const FontGlyph* dot = Get(U'.');
    if (dot == nullptr) return false;
    const Ink d = InkOf(*dot);
    const int step = std::max(d.W() * 2, d.W() + 2);
    Canvas cv;
    for (int i = 0; i < 3; i++) cv.Blit(*dot, i * step, 0);
    return Done(cv, dot->w + 2 * step, out);
  }
  bool Turned(char32_t src, FontGlyph& out) {
    const FontGlyph* g = Get(src);
    const FontGlyph* x = Get(U'x');
    if (g == nullptr || x == nullptr) return false;
    FontGlyph t = *g;
    for (int r = 0; r < g->h; r++)
      for (int c = 0; c < g->w; c++) t.px[size_t(g->h - 1 - r) * g->w + (g->w - 1 - c)] = g->px[size_t(r) * g->w + c];
    t.yofs = 0;
    const Ink k = InkOf(t);
    Canvas cv;
    cv.Blit(t, 0, InkOf(*x).y0 - k.y0);
    return Done(cv, g->w, out);
  }
  bool Guillemet(char32_t src, FontGlyph& out) {
    const FontGlyph* g = Get(src);
    const FontGlyph* x = Get(U'x');
    if (g == nullptr || x == nullptr) return false;
    const Ink k = InkOf(*g), xk = InkOf(*x);
    const int step = (k.W() + 1) / 2 + 1;
    const int dy2 = (xk.y0 + xk.y1) - (k.y0 + k.y1);
    const int dy = dy2 >= 0 ? dy2 / 2 : -((-dy2 + 1) / 2);
    Canvas cv;
    cv.Blit(*g, 0, dy);
    cv.Blit(*g, step, dy);
    return Done(cv, g->w + step, out);
  }
  bool Single(char32_t src, FontGlyph& out) {
    const FontGlyph* g = Get(src);
    const FontGlyph* x = Get(U'x');
    if (g == nullptr || x == nullptr) return false;
    const Ink k = InkOf(*g), xk = InkOf(*x);
    const int dy2 = (xk.y0 + xk.y1) - (k.y0 + k.y1);
    Canvas cv;
    cv.Blit(*g, 0, dy2 >= 0 ? dy2 / 2 : -((-dy2 + 1) / 2));
    return Done(cv, g->w, out);
  }
  bool SharpS(FontGlyph& out) {
    const FontGlyph* s = Get(U's');
    if (s == nullptr) return false;
    const Ink k = InkOf(*s);
    const int step = k.x1 + 1;
    Canvas cv;
    cv.Blit(*s, 0, 0);
    cv.Blit(*s, step - k.x0, 0);
    return Done(cv, s->w + step - k.x0, out);
  }

  bool Wide(char32_t src, bool likeStop, FontGlyph& out, bool onDash = false) {
    const FontGlyph* g = Get(src);
    const FontGlyph* stop = Get(U'\u3002');
    if (g == nullptr || stop == nullptr) return false;
    const Ink k = InkOf(*g), sk = InkOf(*stop);
    Canvas cv;
    if (likeStop) cv.Blit(*g, sk.x0 - k.x0, sk.y1 - k.y1);
    else {
      int dy = 0;
      const FontGlyph* hy = onDash ? Get(U'-') : nullptr;
      if (hy != nullptr) {
        const Ink h = InkOf(*hy);
        const int d2 = (h.y0 + h.y1) - (k.y0 + k.y1);
        dy = d2 >= 0 ? d2 / 2 : -((-d2 + 1) / 2);
      }
      cv.Blit(*g, (stop->w - k.W()) / 2 - k.x0, dy);
    }
    return Done(cv, stop->w, out);
  }

  bool Base(char32_t c, FontGlyph& out) const {
    const FontGlyph* g = Get(c);
    if (g == nullptr) return false;
    out = *g;
    if (c == U'i' || c == U'j') {
      const auto bands = Bands(*g);
      if (bands.size() >= 2)
        for (int r = 0; r < out.h; r++)
          if (out.yofs + r <= bands.front().second) std::fill(out.px.begin() + size_t(r) * out.w, out.px.begin() + size_t(r + 1) * out.w, 0);
    }
    return true;
  }
  struct Cut {
    FontGlyph donor;
    int fromY, toY;
    int dx2, dy;
  };
  bool CutMark(const Accented& donorA, const FontGlyph& target, Cut& cut) const {
    const FontGlyph* d = Get(donorA.c);
    FontGlyph b;
    if (d == nullptr || !Base(donorA.base, b)) return false;
    const Ink bk = InkOf(b), dk = InkOf(*d);
    if (!bk.Any() || !dk.Any()) return false;
    const bool below = donorA.mark == Mark::Cedil;
    int bestSx = 0, bestSy = 0;
    long best = LONG_MAX;
    const int sy0 = below ? dk.y0 - bk.y0 : dk.y1 - bk.y1;
    for (int sy = sy0 - 2; sy <= sy0 + 2; sy++)
      for (int sx = -4; sx <= 4; sx++) {
        long diff = 0;
        for (int y = bk.y0; y <= bk.y1; y++)
          for (int x = bk.x0; x <= bk.x1; x++) {
            const int bv = b.px[size_t(y - b.yofs) * b.w + x];
            const int X = x + sx, R = y + sy - d->yofs;
            const int dv = (X >= 0 && X < d->w && R >= 0 && R < d->h) ? d->px[size_t(R) * d->w + X] : 0;
            diff += std::abs(bv - dv);
          }
        if (diff < best || (diff == best && std::abs(sx) + std::abs(sy - sy0) < std::abs(bestSx) + std::abs(bestSy - sy0)))
          best = diff, bestSx = sx, bestSy = sy;
      }
    cut.donor = *d;
    if (below) cut.fromY = bk.y1 + bestSy + 1, cut.toY = INT_MAX;
    else cut.fromY = INT_MIN, cut.toY = bk.y0 + bestSy - 1;
    if (!InkOf(*d, cut.fromY, cut.toY).Any()) return false;
    const Ink tk = InkOf(target);
    const int donorMid2 = bk.x0 + bk.x1 + 2 * bestSx, targetMid2 = tk.x0 + tk.x1;
    cut.dx2 = targetMid2 - donorMid2;
    cut.dy = below ? tk.y1 - (bk.y1 + bestSy) : tk.y0 - (bk.y0 + bestSy);
    return true;
  }
  static FontGlyph Squash(const FontGlyph& g, int n) {
    FontGlyph s = g;
    for (int k = 0; k < n; k++) {
      const Ink ink = InkOf(s);
      int bestRow = -1;
      long best = LONG_MAX;
      for (int y = ink.y0 + 1; y < ink.y1; y++) {
        const int r = y - s.yofs;
        long diff = 0;
        for (int x = 0; x < s.w; x++) diff += std::abs(int(s.px[size_t(r) * s.w + x]) - int(s.px[size_t(r - 1) * s.w + x]));
        if (diff < best) best = diff, bestRow = r;
      }
      if (bestRow < 0) break;
      s.px.erase(s.px.begin() + size_t(bestRow) * s.w, s.px.begin() + size_t(bestRow + 1) * s.w);
      s.h--, s.yofs++;
    }
    return s;
  }
  bool AccentLetter(const Accented& a, FontGlyph& out) {
    FontGlyph b;
    if (!Base(a.base, b)) return false;
    std::vector<const Accented*> donors;
    for (const Accented& d : kAccented)
      if (d.mark == a.mark && d.c != a.c && Upper(d.c) == Upper(a.c)) donors.push_back(&d);
    const int bw = InkOf(b).W();
    std::stable_sort(donors.begin(), donors.end(), [&](const Accented* x, const Accented* y) {
      const FontGlyph* gx = Get(x->base);
      const FontGlyph* gy = Get(y->base);
      const int wx = gx ? std::abs(InkOf(*gx).W() - bw) : 99, wy = gy ? std::abs(InkOf(*gy).W() - bw) : 99;
      return wx < wy;
    });
    std::vector<const Accented*> other;
    for (const Accented& d : kAccented)
      if (d.mark == a.mark && d.c != a.c && Upper(d.c) != Upper(a.c)) other.push_back(&d);
    donors.insert(donors.end(), other.begin(), other.end());
    const bool below = a.mark == Mark::Cedil;
    for (const Accented* d : donors) {
      FontGlyph base = b;
      for (int pass = 0; pass < 2; pass++) {
        Cut cut;
        if (!CutMark(*d, base, cut)) break;
        const int dx = cut.dx2 >= 0 ? (cut.dx2 + 1) / 2 : -((-cut.dx2 + 1) / 2);
        const Ink bk = InkOf(base), mk = InkOf(cut.donor, cut.fromY, cut.toY);
        const int top = below ? bk.y0 : mk.y0 + cut.dy, bottom = below ? mk.y1 + cut.dy : bk.y1;
        const int gap = below ? (mk.y0 + cut.dy) - bk.y1 - 1 : bk.y0 - (mk.y1 + cut.dy) - 1;
        const int over = (bottom - top + 1) - f_.cellH;
        const int move = std::min(std::max(0, over), std::max(0, gap));
        if (over - move > 0) {
          if (pass == 1 || below) break;
          base = Squash(b, over - move);
          continue;
        }
        Canvas cv;
        cv.Blit(base, 0, 0);
        cv.Blit(cut.donor, dx, cut.dy + (below ? -move : move), cut.fromY, cut.toY);
        if (Done(cv, b.w, out)) return true;
        break;
      }
    }
    return false;
  }
};

const Font* FindFont(const std::vector<Font>& fonts, uint16_t id) {
  for (const Font& f : fonts)
    if (f.id == id) return &f;
  return nullptr;
}

std::string Utf8(char32_t c) {
  std::string s;
  if (c < 0x80) s += char(c);
  else if (c < 0x800) s += char(0xC0 | (c >> 6)), s += char(0x80 | (c & 0x3F));
  else s += char(0xE0 | (c >> 12)), s += char(0x80 | ((c >> 6) & 0x3F)), s += char(0x80 | (c & 0x3F));
  return s;
}

}

const std::vector<char32_t>& ComposableChars() { return kChars; }

std::vector<uint16_t> FontIds(const uint8_t* table, size_t size) {
  std::vector<uint16_t> ids;
  for (const Font& f : Parse(table, size)) ids.push_back(f.id);
  return ids;
}

bool FontLetter(const uint8_t* table, size_t size, uint16_t fontId, char32_t c, FontGlyph& out) {
  const std::vector<Font> fonts = Parse(table, size);
  const Font* f = FindFont(fonts, fontId);
  if (f == nullptr) return false;
  const auto it = f->letters.find(uint32_t(c));
  if (it == f->letters.end()) return false;
  out = it->second;
  return true;
}

bool ComposeLetter(const uint8_t* table, size_t size, uint16_t fontId, char32_t c, FontGlyph& out) {
  const std::vector<Font> fonts = Parse(table, size);
  const Font* f = FindFont(fonts, fontId);
  if (f == nullptr) return false;
  Maker m(*f);
  return m.Make(c, out);
}

size_t FontTableExtent(const uint8_t* table, size_t limit) {
  size_t end = 0;
  const bool ok = WalkBlocks(table, limit, [&](size_t, uint16_t, uint8_t, uint8_t, size_t info, uint16_t count, uint32_t dataOff) {
    end = std::max(end, info + 16 + size_t(count) * 8);
    for (uint32_t i = 0; i < count; i++) {
      const uint8_t* e = table + info + 16 + i * 8;
      const size_t src = info + dataOff + (Be32(e + 4) & 0xFFFFFF);
      end = std::max(end, src + size_t((e[2] + 1) / 2) * e[3]);
    }
  });
  return ok ? std::min(end, limit) : 0;
}

ComposedFonts ComposeMissingLetters(const uint8_t* table, size_t size) { return ComposeMissingLetters({{table, size}}); }

ComposedFonts ComposeMissingLetters(const std::vector<std::pair<const uint8_t*, size_t>>& tables) {
  ComposedFonts res;
  std::vector<Font> fonts;
  for (const auto& t : tables) ParseInto(fonts, t.first, t.second);
  if (fonts.empty()) return res;
  struct Made {
    uint16_t code;
    FontGlyph g;
  };
  std::vector<std::vector<Made>> per(fonts.size());
  std::vector<std::string> made(fonts.size()), cannot(fonts.size());
  for (size_t i = 0; i < kChars.size(); i++) {
    const char32_t c = kChars[i];
    const uint16_t code = uint16_t(kExtraCodeBase + i);
    bool missing = false, taken = false;
    for (const Font& f : fonts) missing = missing || !f.letters.count(uint32_t(c)), taken = taken || f.letters.count(code);
    if (!missing || taken) continue;
    bool any = false;
    std::vector<Made> these(fonts.size());
    std::vector<bool> have(fonts.size(), false);
    for (size_t k = 0; k < fonts.size(); k++) {
      const auto own = fonts[k].letters.find(uint32_t(c));
      if (own != fonts[k].letters.end()) {
        these[k] = {code, own->second}, have[k] = true;
        continue;
      }
      Maker m(fonts[k]);
      if (m.Make(c, these[k].g)) {
        these[k].code = code, have[k] = true, any = true;
        made[k] += Utf8(c);
      } else {
        cannot[k] += Utf8(c);
      }
    }
    if (!any) continue;
    for (size_t k = 0; k < fonts.size(); k++)
      if (have[k]) per[k].push_back(std::move(these[k]));
    res.map.push_back({c, code});
  }
  std::vector<size_t> starts;
  for (size_t k = 0; k < fonts.size(); k++) {
    if (per[k].empty()) continue;
    const size_t start = res.table.size();
    starts.push_back(start);
    std::vector<uint8_t>& t = res.table;
    Put16(t, fonts[k].id), t.push_back(fonts[k].cellW), t.push_back(fonts[k].cellH), Put32(t, 0);
    const uint32_t count = uint32_t(per[k].size()), dataOff = 16 + count * 8;
    Put16(t, uint16_t(count)), Put16(t, 0), Put32(t, dataOff), Put32(t, 0), Put32(t, 0);
    std::vector<uint8_t> pixels;
    for (const Made& m : per[k]) {
      Put16(t, m.code), t.push_back(uint8_t(m.g.w)), t.push_back(uint8_t(m.g.h));
      Put32(t, uint32_t(uint8_t(int8_t(m.g.yofs))) << 24 | uint32_t(pixels.size()));
      const int rb = (m.g.w + 1) / 2;
      for (int y = 0; y < m.g.h; y++)
        for (int x = 0; x < rb * 2; x += 2) {
          const uint8_t hi = m.g.px[size_t(y) * m.g.w + x];
          const uint8_t lo = x + 1 < m.g.w ? m.g.px[size_t(y) * m.g.w + x + 1] : 0;
          pixels.push_back(uint8_t(hi << 4 | lo));
        }
    }
    t.insert(t.end(), pixels.begin(), pixels.end());
    while (t.size() % 32) t.push_back(0);
    char line[512];
    std::snprintf(line, sizeof line, "font %u: made %s%s%s", unsigned(fonts[k].id), made[k].empty() ? "(none)" : made[k].c_str(),
                  cannot[k].empty() ? "" : "; cannot make ", cannot[k].c_str());
    res.notes.push_back(line);
  }
  for (size_t i = 0; i + 1 < starts.size(); i++) {
    const uint32_t next = uint32_t(starts[i + 1] - starts[i]);
    for (int b = 0; b < 4; b++) res.table[starts[i] + 4 + b] = uint8_t(next >> (24 - 8 * b));
  }
  return res;
}

}
