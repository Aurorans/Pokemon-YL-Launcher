namespace asb {

constexpr const char* kBadgeLookDefault = "pillball";

enum class Look { Window, Options, Ball, BallText, Strip, Pill, PillBall };

Look CurrentLook() {
  const char* v = std::getenv("XD_AUTO_SAVE_BADGE_LOOK");
  const std::string s = v != nullptr && v[0] != '\0' ? v : kBadgeLookDefault;
  if (s == "options") return Look::Options;
  if (s == "ball") return Look::Ball;
  if (s == "balltext") return Look::BallText;
  if (s == "strip") return Look::Strip;
  if (s == "pill") return Look::Pill;
  if (s == "window") return Look::Window;
  return Look::PillBall;
}

struct Pic {
  ImTextureID id{};
  int w = 0, h = 0;
  bool ok = false;
};

Pic MakePic(const std::vector<uint8_t>& rgba, int tw, int u, int v, int w, int h, int outW, int outH) {
  Pic p;
  if (w <= 0 || h <= 0 || outW <= 0 || outH <= 0) return p;
  std::vector<uint8_t> out(static_cast<size_t>(outW) * outH * 4u);
  constexpr int kS = 6;
  for (int oy = 0; oy < outH; oy++)
    for (int ox = 0; ox < outW; ox++) {
      float acc[4] = {0, 0, 0, 0};
      for (int sy = 0; sy < kS; sy++)
        for (int sx = 0; sx < kS; sx++) {
          const int x = u + std::min(w - 1, static_cast<int>((static_cast<float>(ox) + (static_cast<float>(sx) + 0.5f) / kS) * w / outW));
          const int y = v + std::min(h - 1, static_cast<int>((static_cast<float>(oy) + (static_cast<float>(sy) + 0.5f) / kS) * h / outH));
          const uint8_t* px = &rgba[(static_cast<size_t>(y) * tw + x) * 4u];
          const float a = px[3] / 255.f;
          acc[0] += px[0] * a, acc[1] += px[1] * a, acc[2] += px[2] * a, acc[3] += a;
        }
      uint8_t* o = &out[(static_cast<size_t>(oy) * outW + ox) * 4u];
      for (int c = 0; c < 3; c++) o[c] = acc[3] > 0.f ? static_cast<uint8_t>(std::clamp(acc[c] / acc[3], 0.f, 255.f)) : 0;
      o[3] = static_cast<uint8_t>(std::clamp(acc[3] / (kS * kS) * 255.f + 0.5f, 0.f, 255.f));
    }
  p.id = aurora_imgui_add_texture(static_cast<uint32_t>(outW), static_cast<uint32_t>(outH), out.data());
  p.w = outW, p.h = outH, p.ok = true;
  return p;
}

bool ArchiveTexture(const std::vector<uint8_t>& file, uint16_t id, std::vector<uint8_t>& rgba, int& w, int& h) {
  FsysArchive a{};
  if (file.empty() || !Fsys_Open(file.data(), file.size(), &a)) return false;
  for (uint32_t i = 0; i < a.count; i++) {
    FsysEntry e{};
    if (!Fsys_Entry(&a, i, &e) || e.id != id || e.type != 9) continue;
    uint32_t size = 0;
    uint8_t* data = Fsys_Extract(&a, i, &size);
    if (data == nullptr) return false;
    const bool ok = xd::kit2::DecodeTexture(data, size, rgba, w, h);
    std::free(data);
    return ok;
  }
  return false;
}

struct Pics {
  bool tried = false;
  Pic ball;
  Pic shaded;
  Pic ring;
  Pic pill;
  Pic eevee;
  Pic eeveeBox;
  Pic ballGrey;
  Pic shade;
  Pic gloss;
};

void MakeLight(Pics& p) {
  constexpr int kN = 64;
  std::vector<uint8_t> shade(kN * kN * 4u, 0), gloss(kN * kN * 4u, 0);
  const float lx = -0.46f, ly = -0.58f, lz = 0.67f;
  const float hx = lx, hy = ly, hz = lz + 1.f, hl = std::sqrt(hx * hx + hy * hy + hz * hz);
  constexpr int kS = 4;
  for (int y = 0; y < kN; y++)
    for (int x = 0; x < kN; x++) {
      float sa = 0.f, ga = 0.f;
      for (int sy = 0; sy < kS; sy++)
        for (int sx = 0; sx < kS; sx++) {
          const float u = ((static_cast<float>(x) + (static_cast<float>(sx) + 0.5f) / kS) / kN) * 2.f - 1.f;
          const float v = ((static_cast<float>(y) + (static_cast<float>(sy) + 0.5f) / kS) / kN) * 2.f - 1.f;
          const float rr = (u * u + v * v) / (0.95f * 0.95f);
          if (rr >= 1.f) continue;
          const float nx = u / 0.95f, ny = v / 0.95f, nz = std::sqrt(1.f - rr);
          const float diff = std::max(0.f, nx * lx + ny * ly + nz * lz);
          sa += std::clamp((1.f - (0.28f + 0.72f * diff)) * 0.62f + std::pow(rr, 6.f) * 0.25f, 0.f, 0.85f);
          const float spec = std::max(0.f, (nx * hx + ny * hy + nz * hz) / hl);
          ga += std::clamp(std::pow(spec, 48.f) * 0.95f + std::pow(spec, 6.f) * 0.10f, 0.f, 1.f);
        }
      const size_t i = (static_cast<size_t>(y) * kN + x) * 4u;
      shade[i + 3] = static_cast<uint8_t>(std::clamp(sa / (kS * kS) * 255.f, 0.f, 255.f));
      gloss[i] = gloss[i + 1] = gloss[i + 2] = 255;
      gloss[i + 3] = static_cast<uint8_t>(std::clamp(ga / (kS * kS) * 255.f, 0.f, 255.f));
    }
  p.shade.id = aurora_imgui_add_texture(kN, kN, shade.data());
  p.gloss.id = aurora_imgui_add_texture(kN, kN, gloss.data());
  p.shade.w = p.shade.h = p.gloss.w = p.gloss.h = kN;
  p.shade.ok = p.gloss.ok = true;
}

void MakeEevee(Pics& p) {
  const uint8_t* img = PortXD_GetDolTable("_memcardIconImage");
  if (img == nullptr) return;
  std::vector<uint8_t> rgba(32u * 256u * 4u);
  if (!PortGX_DecodeTexture(img, 32, 256, 9, img + 0x2000, 2, rgba.data())) return;
  p.eeveeBox.id = aurora_imgui_add_texture(32, 256, rgba.data());
  p.eeveeBox.w = 32, p.eeveeBox.h = 256, p.eeveeBox.ok = true;
  for (int f = 0; f < 8; f++) {
    const uint8_t* bg = &rgba[(static_cast<size_t>(f) * 32u * 32u) * 4u];
    const int br = bg[0], bgc = bg[1], bb = bg[2];
    auto dist = [&](int x, int y) {
      const uint8_t* q = &rgba[(static_cast<size_t>(f * 32 + y) * 32u + x) * 4u];
      if (q[3] < 40 || (q[2] > q[0] + 30 && q[2] > 120)) return 0;
      return std::abs(q[0] - br) + std::abs(q[1] - bgc) + std::abs(q[2] - bb);
    };
    std::vector<uint8_t> clear(32u * 32u, 0);
    std::vector<std::pair<int, int>> todo;
    for (int i = 0; i < 32; i++) todo.push_back({i, 0}), todo.push_back({i, 31}), todo.push_back({0, i}), todo.push_back({31, i});
    while (!todo.empty()) {
      const auto [x, y] = todo.back();
      todo.pop_back();
      if (x < 0 || y < 0 || x > 31 || y > 31 || clear[static_cast<size_t>(y) * 32u + x] != 0 || dist(x, y) > 60) continue;
      clear[static_cast<size_t>(y) * 32u + x] = 1;
      todo.push_back({x + 1, y}), todo.push_back({x - 1, y}), todo.push_back({x, y + 1}), todo.push_back({x, y - 1});
    }
    for (int y = 0; y < 32; y++)
      for (int x = 0; x < 32; x++) {
        uint8_t* q = &rgba[(static_cast<size_t>(f * 32 + y) * 32u + x) * 4u];
        if (clear[static_cast<size_t>(y) * 32u + x] != 0) {
          q[3] = 0;
          continue;
        }
        bool edge = false;
        for (int d = 0; d < 4 && !edge; d++) {
          const int nx = x + (d == 0) - (d == 1), ny = y + (d == 2) - (d == 3);
          edge = nx < 0 || ny < 0 || nx > 31 || ny > 31 || clear[static_cast<size_t>(ny) * 32u + nx] != 0;
        }
        if (edge && dist(x, y) < 150) q[3] = 110;
      }
  }
  p.eevee.id = aurora_imgui_add_texture(32, 256, rgba.data());
  p.eevee.w = 32, p.eevee.h = 256, p.eevee.ok = true;
}

const Pics& BadgePics() {
  static Pics p;
  if (p.tried) return p;
  p.tried = true;
  std::vector<uint8_t> rgba;
  int w = 0, h = 0;
  {
    const std::vector<uint8_t> common = xd::kit2::DiscFile("common.fsys");
    if (ArchiveTexture(common, 3772, rgba, w, h)) {
      p.ball = MakePic(rgba, w, 0, 0, w, h, 64, 64);
      for (size_t i = 0; i + 3 < rgba.size(); i += 4) {
        const float lum = 0.30f * rgba[i] + 0.59f * rgba[i + 1] + 0.11f * rgba[i + 2];
        rgba[i] = rgba[i + 1] = rgba[i + 2] = static_cast<uint8_t>(std::clamp(lum * 0.72f + 42.f, 0.f, 255.f));
      }
      p.ballGrey = MakePic(rgba, w, 0, 0, w, h, 64, 64);
    }
    if (ArchiveTexture(common, 6214, rgba, w, h) && w >= 28 && h >= 28) p.shaded = MakePic(rgba, w, 2, 2, 26, 26, 26, 26);
  }
  if (ArchiveTexture(xd::kit2::DiscFile("pcbox_menu.fsys"), 6354, rgba, w, h) && w >= 64 && h >= 64) p.ring = MakePic(rgba, w, 2, 2, 62, 62, 62, 62);
  if (ArchiveTexture(xd::kit2::DiscFile("field_common.fsys"), 6248, rgba, w, h) && w >= 70 && h >= 54) p.pill = MakePic(rgba, w, 2, 2, 68, 52, 68, 52);
  MakeEevee(p);
  MakeLight(p);
  std::fprintf(stderr, "[auto save] badge pictures: ball %d shaded %d ring %d pill %d eevee %d\n", p.ball.ok, p.shaded.ok, p.ring.ok, p.pill.ok,
               p.eevee.ok);
  return p;
}

void Turned(ImDrawList* dl, const Screen& sc, const Pic& p, float cx, float cy, float d, float ang, ImU32 col, ImVec2 uv0 = ImVec2(0, 0),
            ImVec2 uv1 = ImVec2(1, 1)) {
  const float c = std::cos(ang), s = std::sin(ang), r = d / 2.f;
  auto at = [&](float x, float y) { return sc.At(cx + x * c - y * s, cy + x * s + y * c); };
  dl->AddImageQuad(p.id, at(-r, -r), at(r, -r), at(r, r), at(-r, r), uv0, ImVec2(uv1.x, uv0.y), uv1, ImVec2(uv0.x, uv1.y), col);
}

void Ball(ImDrawList* dl, const Screen& sc, const Pic& p, float cx, float cy, float d, float ang, bool grey, uint8_t a) {
  const ImU32 tint = grey ? IM_COL32(0x88, 0x88, 0x88, a) : IM_COL32(0xFF, 0xFF, 0xFF, a);
  if (p.ok) {
    Turned(dl, sc, p, cx, cy, d, ang, tint);
    if (grey) dl->AddCircleFilled(sc.At(cx, cy), d / 2.f * 0.94f * sc.s, IM_COL32(0x78, 0x78, 0x78, a * 150 / 255), 32);
    return;
  }
  const ImVec2 c = sc.At(cx, cy);
  const float r = d / 2.f * sc.s;
  dl->AddCircleFilled(c, r, grey ? IM_COL32(0x60, 0x60, 0x60, a) : IM_COL32(0x10, 0x10, 0x10, a), 32);
  dl->PathArcTo(c, r * 0.86f, ang + 3.14159f, ang + 6.28318f, 24);
  dl->PathFillConvex(grey ? IM_COL32(0x90, 0x90, 0x90, a) : IM_COL32(0xE0, 0x20, 0x28, a));
  dl->PathArcTo(c, r * 0.86f, ang, ang + 3.14159f, 24);
  dl->PathFillConvex(grey ? IM_COL32(0xB0, 0xB0, 0xB0, a) : IM_COL32(0xF4, 0xF4, 0xF4, a));
  dl->AddCircleFilled(c, r * 0.3f, IM_COL32(0x10, 0x10, 0x10, a), 20);
  dl->AddCircleFilled(c, r * 0.18f, IM_COL32(0xF4, 0xF4, 0xF4, a), 16);
}

void Flash(ImDrawList* dl, const Screen& sc, const Pics& p, float cx, float cy, float d, float t, uint8_t a) {
  constexpr float kRing = 0.45f, kLight = 0.16f;
  if (t < kRing) {
    const float e = 1.f - (1.f - t / kRing) * (1.f - t / kRing);
    const float rd = d * (1.05f + 0.9f * e);
    const uint8_t ra = static_cast<uint8_t>(a * (1.f - e));
    if (p.ring.ok) Turned(dl, sc, p.ring, cx, cy, rd, 0.f, IM_COL32(0xFF, 0xF4, 0xC8, ra));
    else dl->AddCircle(sc.At(cx, cy), rd / 2.f * sc.s, IM_COL32(0xFF, 0xF4, 0xC8, ra), 40, 2.f * sc.s);
  }
  if (t < kLight) dl->AddCircleFilled(sc.At(cx, cy), d / 2.f * 0.92f * sc.s, IM_COL32(0xFF, 0xFF, 0xFF, static_cast<int>(a * 0.8f * (1.f - t / kLight))), 32);
}

void Shade(ImDrawList* dl, const Screen& sc, float cx, float cy, float rx, float ry, uint8_t a) {
  for (int i = 0; i < 8; i++) {
    const float k = 1.f - static_cast<float>(i) * 0.09f;
    dl->AddEllipseFilled(sc.At(cx, cy), ImVec2(rx * k * sc.s, ry * k * sc.s), IM_COL32(0, 0, 0, a * 16 / 255), 0.f, 40);
  }
}

void SoftText(ImDrawList* dl, const Screen& sc, float x, float y, const std::string& t, const uint8_t* col, float scale) {
  const uint8_t sh[4] = {0, 0, 0, static_cast<uint8_t>(col[3] * 0.30f)};
  static const float kOff[][2] = {{-1.5f, 0.f}, {1.5f, 0.f}, {0.f, -1.5f}, {0.f, 1.5f}, {-1.f, -1.f}, {1.f, 1.f}, {-1.f, 1.f}, {1.f, -1.f}, {2.f, 2.f}};
  for (const auto& o : kOff) kit::Text(dl, sc, x + o[0], y + o[1], t, sh, scale);
  kit::Text(dl, sc, x, y, t, col, scale);
}

std::vector<std::string> Lines(const std::string& text, float w, float scale, size_t maxLines) {
  std::vector<std::string> lines;
  {
    const UseFont uf(0);
    lines = Wrap(text, w / scale);
  }
  if (lines.size() > maxLines) lines.resize(maxLines);
  return lines;
}

struct Spin {
  float ang = 0.f, last = -1.f, target = -1.f;
  float Step(float now, bool spinning, float turnsPerSecond) {
    const float dt = last < 0.f ? 0.f : std::clamp(now - last, 0.f, 0.1f);
    last = now;
    constexpr float k2Pi = 6.2831853f;
    if (spinning) {
      target = -1.f;
      ang += dt * turnsPerSecond * k2Pi;
      if (ang > 1000.f) ang = std::fmod(ang, k2Pi);
      return ang;
    }
    if (target < 0.f) target = std::ceil(ang / k2Pi + 0.15f) * k2Pi;
    ang += (target - ang) * std::min(1.f, dt * 9.f);
    return ang;
  }
};

using xd::autosave::Badge;

constexpr float kRight = 618.f, kBottom = 458.f;

constexpr float kSockX = 26.f, kSockY = 26.f, kSockD = 40.f, kBallD = 38.f, kPop = 0.06f;

void DrawBall(ImDrawList* dl, const Screen& sc, Badge b, const std::string& text, float age, float in, uint8_t a, bool withText) {
  const Pics& p = BadgePics();
  static Spin spin;
  const float now = xd::autosave::BadgeClock();
  const float ang = spin.Step(now, b == Badge::Saving, 1.1f);
  constexpr float kD = 24.f;
  const float cx = kRight - kD / 2.f, cy = kBottom - kD / 2.f;
  const float d = kD * (0.6f + 0.4f * in);
  std::vector<std::string> lines;
  std::string shown = text;
  constexpr float kScale = 0.85f, kPitch = 22.f;
  if (b == Badge::NotSaved) lines = Lines(text, 300.f, kScale, 3);
  else if (withText) {
    if (b == Badge::Saving) shown += std::string(static_cast<size_t>(static_cast<int>(now * 2.5f) % 4), '.');
    lines = {shown};
  }
  float tw = 0.f;
  if (!lines.empty()) {
    for (const std::string& l : lines) tw = std::max(tw, kit::Width(l, kScale));
    if (b == Badge::Saving) tw = std::max(tw, kit::Width(text + "...", kScale));
  }
  const float textH = kPitch * static_cast<float>(lines.size());
  const float gap = 10.f;
  const float textX1 = cx - kD / 2.f - gap;
  if (lines.empty()) Shade(dl, sc, cx, cy, 26.f, 24.f, static_cast<uint8_t>(a * 0.9f));
  else Shade(dl, sc, (textX1 - tw + kRight) / 2.f, cy - (textH - kPitch) / 2.f, (kRight - textX1 + tw) / 2.f + 26.f, textH / 2.f + 22.f, a);
  Ball(dl, sc, p.ball, cx, cy, d, ang, b == Badge::NotSaved, a);
  if (b == Badge::Saved) Flash(dl, sc, p, cx, cy, kD, age, a);
  const uint8_t white[4] = {kit::kText[0], kit::kText[1], kit::kText[2], a};
  const uint8_t bad[4] = {kit::kBad[0], kit::kBad[1], kit::kBad[2], a};
  for (size_t i = 0; i < lines.size(); i++) {
    const float y = cy - textH / 2.f + kPitch * static_cast<float>(i) + 1.f;
    const float x = b == Badge::Saving ? textX1 - tw : textX1 - kit::Width(lines[i], kScale);
    SoftText(dl, sc, x, y, lines[i], b == Badge::NotSaved && i == 0 ? bad : white, kScale);
  }
}

void DrawStrip(ImDrawList* dl, const Screen& sc, Badge b, const std::string& text, float age, float in, uint8_t a) {
  const Pics& p = BadgePics();
  constexpr float kScale = 0.85f, kPitch = 21.f;
  const std::vector<std::string> lines = Lines(text, 500.f, kScale, 2);
  const float h = 28.f + kPitch * static_cast<float>(lines.size() - 1);
  const float y0 = 480.f - h * in, y1 = y0 + h;
  float l, r;
  kit::WideSpan(sc, l, r);
  if (ItemPicture(kOptMenu, kOptHeader).ok) DrawItem(dl, sc, kOptHeader, l, y0, r - l, h, a);
  else {
    dl->AddRectFilled(sc.At(l, y0), sc.At(r, y1), IM_COL32(0, 0, 0, a * 235 / 255));
    dl->AddLine(sc.At(l, y0 + 2.f), sc.At(r, y0 + 2.f), IM_COL32(0xD0, 0xD0, 0xD0, a), 1.f * sc.s);
  }
  float tw = 0.f;
  for (const std::string& ln : lines) tw = std::max(tw, kit::Width(ln, kScale));
  if (b == Badge::Saving) tw = kit::Width(text + "...", kScale);
  const float x1 = kRight, tx = x1 - tw, cy = (y0 + y1) / 2.f;
  const float now = xd::autosave::BadgeClock();
  const int frame = b == Badge::Saving ? static_cast<int>(now * 15.f) % 8 : 0;
  constexpr float kIcon = 24.f;
  const float ix = tx - 8.f - kIcon, iy = y0 + (28.f - kIcon) / 2.f + 1.f;
  if (p.eevee.ok) {
    const ImU32 tint = b == Badge::NotSaved ? IM_COL32(0x80, 0x80, 0x80, a) : IM_COL32(0xFF, 0xFF, 0xFF, a);
    dl->AddImage(p.eevee.id, sc.At(ix, iy), sc.At(ix + kIcon, iy + kIcon), ImVec2(0.f, static_cast<float>(frame) / 8.f),
                 ImVec2(1.f, static_cast<float>(frame + 1) / 8.f), tint);
  }
  if (b == Badge::Saved && age < 0.5f) {
    const float e = age / 0.5f, hx = r - (r - l + 160.f) * e;
    const int la = static_cast<int>(a * (1.f - e));
    dl->AddRectFilledMultiColor(sc.At(hx, y0), sc.At(hx + 80.f, y0 + 3.f), IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, la),
                                IM_COL32(255, 255, 255, la), IM_COL32(255, 255, 255, 0));
    dl->AddRectFilledMultiColor(sc.At(hx + 80.f, y0), sc.At(hx + 160.f, y0 + 3.f), IM_COL32(255, 255, 255, la), IM_COL32(255, 255, 255, 0),
                                IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, la));
  }
  const uint8_t white[4] = {kit::kText[0], kit::kText[1], kit::kText[2], a};
  const uint8_t gold[4] = {kit::kGold[0], kit::kGold[1], kit::kGold[2], a};
  const uint8_t bad[4] = {kit::kBad[0], kit::kBad[1], kit::kBad[2], a};
  for (size_t i = 0; i < lines.size(); i++) {
    std::string ln = lines[i];
    if (b == Badge::Saving) ln += std::string(static_cast<size_t>(static_cast<int>(now * 2.5f) % 4), '.');
    const uint8_t* col = b == Badge::Saved ? gold : b == Badge::NotSaved && i == 0 ? bad : white;
    kit::Text(dl, sc, b == Badge::NotSaved ? x1 - kit::Width(ln, kScale) : tx, y0 + 5.f + kPitch * static_cast<float>(i), ln, col, kScale);
  }
}

void DrawPill(ImDrawList* dl, const Screen& sc, Badge b, const std::string& text, float age, float in, uint8_t a) {
  const Pics& p = BadgePics();
  constexpr float kScaleT = 0.8f, kPitch = 19.f;
  const std::vector<std::string> lines = b == Badge::NotSaved ? Lines(text, 330.f, kScaleT, 3) : std::vector<std::string>{text};
  const float k = std::max(0.62f, (kPitch * static_cast<float>(lines.size()) + 12.f) / 52.f);
  const float ph = 52.f * k;
  const float sock = 46.f * k;
  float tw = 0.f;
  for (const std::string& ln : lines) tw = std::max(tw, kit::Width(ln, kScaleT));
  if (b == Badge::Saving) tw = kit::Width(text + "...", kScaleT);
  float l, r;
  kit::WideSpan(sc, l, r);
  const float width = sock + tw + 22.f;
  const float x0 = r - width * in, y1 = kBottom + 4.f, y0 = y1 - ph, cy = (y0 + y1) / 2.f;
  const ImU32 tint = IM_COL32(0xFF, 0xFF, 0xFF, a);
  if (p.pill.ok) {
    const float s22 = 22.f / 68.f;
    dl->AddImage(p.pill.id, sc.At(x0, y0), sc.At(x0 + sock, y1), ImVec2(1.f, 0.f), ImVec2(s22, 1.f), tint);
    dl->AddImage(p.pill.id, sc.At(x0 + sock - 0.5f, y0), sc.At(r + 1.f, y1), ImVec2(s22, 0.f), ImVec2(0.5f / 68.f, 1.f), tint);
  } else {
    dl->AddRectFilled(sc.At(x0, y0), sc.At(r, y1), IM_COL32(0x88, 0x88, 0x8C, a), ph / 2.f * sc.s, ImDrawFlags_RoundCornersLeft);
    dl->AddCircleFilled(sc.At(x0 + ph / 2.f + 1.f, cy), (ph / 2.f - 5.f * k) * sc.s, IM_COL32(0, 0, 0, a), 32);
  }
  const float bx = x0 + kSockX * k, by = y0 + kSockY * k, bd = kBallD * k;
  float ang = 0.f;
  if (b == Badge::Saving) {
    const float t = std::fmod(age, 1.f);
    if (t < 0.6f) ang = 0.42f * std::sin(t / 0.6f * 2.f * 6.2831853f) * std::sin(t / 0.6f * 3.14159f);
  }
  Ball(dl, sc, p.shaded.ok ? p.shaded : p.ball, bx, by, bd, ang, b == Badge::NotSaved, a);
  if (b == Badge::Saved) Flash(dl, sc, p, bx, by, bd, age, a);
  const uint8_t white[4] = {kit::kText[0], kit::kText[1], kit::kText[2], a};
  const uint8_t bad[4] = {kit::kBad[0], kit::kBad[1], kit::kBad[2], a};
  const float textH = kPitch * static_cast<float>(lines.size());
  const float now = xd::autosave::BadgeClock();
  for (size_t i = 0; i < lines.size(); i++) {
    std::string ln = lines[i];
    if (b == Badge::Saving) ln += std::string(static_cast<size_t>(static_cast<int>(now * 2.5f) % 4), '.');
    SoftText(dl, sc, x0 + sock + 6.f, cy - textH / 2.f + kPitch * static_cast<float>(i) + 1.f, ln, b == Badge::NotSaved && i == 0 ? bad : white,
             kScaleT);
  }
}

struct PillBall {
  bool fresh = true;
  float savingStart = -1.f;
  bool ended = false;
  float clickAt = 0.f;
  float endAng = 0.f, stopDist = 0.f, stopDur = 0.f;
  float last = -1.f, width = 0.f, k = 0.f;
};
PillBall sPB;

constexpr float kTwoPi = 6.2831853f, kTurns = 1.25f, kAccel = 0.25f, kStop = 0.45f, kHold = 1.0f;

float Spun(float ts) {
  const float w = kTurns * kTwoPi;
  ts = std::max(0.f, ts);
  return ts < kAccel ? w * ts * ts / (2.f * kAccel) : w * (ts - kAccel / 2.f);
}
float StartAngle() {
  const float x = Spun(kHold) + kTurns * kTwoPi * kStop / 2.f;
  return std::ceil(x / kTwoPi) * kTwoPi - x;
}

void DrawPillBall(ImDrawList* dl, const Screen& sc, Badge b, const std::string& text, float age, float in, float alpha) {
  const Pics& p = BadgePics();
  PillBall& st = sPB;
  const float now = xd::autosave::BadgeClock();
  if (b == Badge::Saving && st.ended) st = PillBall{};
  const bool fresh = st.fresh;
  st.fresh = false;
  const float dt = st.last < 0.f ? 0.f : std::clamp(now - st.last, 0.f, 0.1f);
  st.last = now;
  if (b == Badge::Saving) {
    st.savingStart = now - age;
  } else if (!st.ended) {
    st.ended = true;
    if (st.savingStart < 0.f) {
      st.clickAt = now;
    } else {
      const float w = kTurns * kTwoPi;
      const float endTs = now - st.savingStart;
      const float endVel = endTs < kAccel ? w * endTs / kAccel : w;
      st.endAng = StartAngle() + Spun(endTs);
      if (endVel > 0.5f) {
        const float minDist = endVel * kStop / 2.f - 0.02f;
        st.stopDist = std::ceil((st.endAng + minDist) / kTwoPi) * kTwoPi - st.endAng;
        st.stopDur = std::min(1.4f, 2.f * st.stopDist / endVel);
      } else {
        st.stopDist = std::ceil(st.endAng / kTwoPi) * kTwoPi - st.endAng;
        st.stopDur = 0.35f;
      }
      st.clickAt = now + st.stopDur;
    }
  }
  float turned = 0.f;
  if (!st.ended) turned = StartAngle() + Spun(now - st.savingStart);
  else if (st.savingStart >= 0.f && now < st.clickAt) {
    const float t = std::clamp(1.f - (st.clickAt - now) / st.stopDur, 0.f, 1.f);
    turned = st.endAng + st.stopDist * (1.f - (1.f - t) * (1.f - t));
  }
  const bool clicked = st.ended && now >= st.clickAt;
  const float tc = now - st.clickAt;

  constexpr float kScaleT = 0.8f, kPitch = 19.f;
  const std::string savingWord = Tr("Saving");
  std::vector<std::string> lines;
  if (!clicked) lines = {savingWord};
  else lines = b == Badge::NotSaved ? Lines(text, 330.f, kScaleT, 3) : std::vector<std::string>{text};
  const float kTarget = std::max(0.62f, (kPitch * static_cast<float>(lines.size()) + 12.f) / 52.f);
  float tw = kit::Width(savingWord + "...", kScaleT);
  if (clicked && b == Badge::NotSaved)
    for (const std::string& ln : lines) tw = std::max(tw, kit::Width(ln, kScaleT));
  const float wTarget = 46.f * kTarget + tw + 22.f;
  if (fresh || st.width <= 0.f) st.width = wTarget, st.k = kTarget;
  else {
    const float f = std::min(1.f, dt * 11.f);
    st.width += (wTarget - st.width) * f;
    st.k += (kTarget - st.k) * f;
  }
  const float k = st.k, ph = 52.f * k, sock = 46.f * k;
  float l, r;
  kit::WideSpan(sc, l, r);
  const float u = 1.f - std::clamp(alpha, 0.f, 1.f);
  const float pos = std::min(in, 1.f - u * u);
  const uint8_t a = static_cast<uint8_t>(std::clamp(in * 1.6f, 0.f, 1.f) * 255.f);
  const float x0 = r - st.width * pos, y1 = kBottom + 4.f, y0 = y1 - ph, cy = (y0 + y1) / 2.f;
  const ImU32 tint = IM_COL32(0xFF, 0xFF, 0xFF, a);
  if (p.pill.ok) {
    const float s22 = 22.f / 68.f;
    dl->AddImage(p.pill.id, sc.At(x0, y0), sc.At(x0 + sock, y1), ImVec2(1.f, 0.f), ImVec2(s22, 1.f), tint);
    dl->AddImage(p.pill.id, sc.At(x0 + sock - 0.5f, y0), sc.At(r + 1.f, y1), ImVec2(s22, 0.f), ImVec2(0.5f / 68.f, 1.f), tint);
  } else {
    dl->AddRectFilled(sc.At(x0, y0), sc.At(r, y1), IM_COL32(0x88, 0x88, 0x8C, a), ph / 2.f * sc.s, ImDrawFlags_RoundCornersLeft);
    dl->AddCircleFilled(sc.At(x0 + ph / 2.f + 1.f, cy), (ph / 2.f - 5.f * k) * sc.s, IM_COL32(0, 0, 0, a), 32);
  }

  float bx = x0 + kSockX * k;
  const float by = y0 + kSockY * k;
  float bd = kBallD * k;
  float grey = 0.f;
  if (clicked && b == Badge::Saved && tc < 0.22f) bd *= 1.f + kPop * std::sin(3.14159265f * tc / 0.22f);
  float ang = -turned;
  if (clicked && b == Badge::NotSaved) {
    grey = std::clamp(tc / 0.3f, 0.f, 1.f);
    if (tc < 0.7f) {
      const float no = std::sin(kTwoPi * tc / 0.14f) * std::exp(-tc / 0.22f);
      bx += (kSockD - kBallD) / 2.f * k * no;
      ang += 0.32f * no;
    }
  }
  if (p.ball.ok) {
    Turned(dl, sc, p.ball, bx, by, bd, ang, tint);
    if (grey > 0.f && p.ballGrey.ok) Turned(dl, sc, p.ballGrey, bx, by, bd, ang, IM_COL32(0xFF, 0xFF, 0xFF, static_cast<int>(a * grey)));
  } else {
    Ball(dl, sc, p.ball, bx, by, bd, ang, grey > 0.5f, a);
  }
  if (p.shade.ok) {
    const float d = bd / 2.f * sc.s;
    const ImVec2 c = sc.At(bx, by);
    dl->AddImage(p.shade.id, ImVec2(c.x - d, c.y - d), ImVec2(c.x + d, c.y + d), ImVec2(0, 0), ImVec2(1, 1), tint);
    dl->AddImage(p.gloss.id, ImVec2(c.x - d, c.y - d), ImVec2(c.x + d, c.y + d), ImVec2(0, 0), ImVec2(1, 1),
                 IM_COL32(0xFF, 0xFF, 0xFF, static_cast<int>(a * (1.f - 0.5f * grey))));
  }
  if (clicked && b == Badge::Saved) Flash(dl, sc, p, bx, by, kBallD * k, tc, a);

  const uint8_t white[4] = {kit::kText[0], kit::kText[1], kit::kText[2], a};
  const uint8_t bad[4] = {kit::kBad[0], kit::kBad[1], kit::kBad[2], a};
  const float tx = x0 + sock + 6.f;
  auto words = [&](const std::vector<std::string>& ls, bool result, float fade) {
    const float textH = kPitch * static_cast<float>(ls.size());
    for (size_t i = 0; i < ls.size(); i++) {
      const uint8_t* c = result && b == Badge::NotSaved && i == 0 ? bad : white;
      const uint8_t col[4] = {c[0], c[1], c[2], static_cast<uint8_t>(c[3] * fade)};
      SoftText(dl, sc, tx, cy - textH / 2.f + kPitch * static_cast<float>(i) + 1.f, ls[i], col, kScaleT);
    }
  };
  const float since = st.savingStart >= 0.f ? now - st.savingStart : 0.f;
  const std::string saving = savingWord + std::string(static_cast<size_t>(static_cast<int>(since * 3.f) % 4), '.');
  constexpr float kOut = 0.07f, kIn = 0.12f;
  if (!clicked) words({saving}, false, 1.f);
  else if (st.savingStart >= 0.f && tc < kOut) words({saving}, false, 1.f - tc / kOut);
  else words(lines, true, st.savingStart >= 0.f ? std::clamp((tc - kOut) / kIn, 0.f, 1.f) : 1.f);
}

void DrawWindow(ImDrawList* dl, const Screen& sc, Badge b, const std::string& text, float in, uint8_t a, bool options) {
  const float slide = 24.f * (1.f - in);
  constexpr float kScale = 0.9f, kPitch = 24.f;
  const std::vector<std::string> lines = Lines(text, 320.f, kScale, 3);
  float w = 0.f;
  for (const std::string& l : lines) w = std::max(w, kit::Width(l, kScale));
  const float textH = kPitch * static_cast<float>(lines.size());
  const float h = std::max(52.f, textH + 26.f);
  const float x1 = 618.f + slide, y1 = 458.f, x0 = x1 - w - 112.f, y0 = y1 - h;
  if (options) kit::Window(dl, sc, x0, y0, x1, y1, false, a);
  else if (!kit::Nine(dl, sc, kit::kMsgMenu, kit::kMsgFirst, kit::kMsgLast, x0, y0, x1, y1, a, 171)) kit::Window(dl, sc, x0, y0, x1, y1, false, a);
  const float cy = (y0 + y1) / 2.f, ix = x0 + 24.f;
  const Pics& p = BadgePics();
  if (p.eeveeBox.ok) {
    const int frame = b == Badge::Saving ? static_cast<int>(xd::autosave::BadgeClock() * 15.f) % 8 : 0;
    const ImU32 tint = b == Badge::NotSaved ? IM_COL32(0x80, 0x80, 0x80, a) : IM_COL32(0xFF, 0xFF, 0xFF, a);
    dl->AddImage(p.eeveeBox.id, sc.At(ix, cy - 16.f), sc.At(ix + 32.f, cy + 16.f), ImVec2(0.f, static_cast<float>(frame) / 8.f),
                 ImVec2(1.f, static_cast<float>(frame + 1) / 8.f), tint);
  }
  const uint8_t white[4] = {kit::kText[0], kit::kText[1], kit::kText[2], a};
  const uint8_t gold[4] = {kit::kGold[0], kit::kGold[1], kit::kGold[2], a};
  const uint8_t* col = options && b != Badge::NotSaved ? gold : white;
  const float ty = cy - textH / 2.f + 2.f;
  for (size_t i = 0; i < lines.size(); i++) kit::Text(dl, sc, ix + 46.f, ty + kPitch * static_cast<float>(i), lines[i], col, kScale);
}

void Draw() {
  xd::autosave::BadgeTick();
  if (xd::autosave::BadgeWanted() && port_imgui::FrameOpen()) BadgePics();
  std::string text;
  float alpha = 1.f, age = 0.f;
  const Badge b = xd::autosave::BadgeNow(text, alpha, age);
  static float shownSince = 0.f;
  static bool wasShown = false;
  if (b == Badge::None || !port_imgui::FrameOpen()) {
    wasShown = false;
    sPB = PillBall{};
    return;
  }
  const float now = xd::autosave::BadgeClock();
  if (std::getenv("XD_AUTO_SAVE_BADGE_DEBUG") != nullptr) std::fprintf(stderr, "[badge] clock %.3f state %d age %.3f\n", now, static_cast<int>(b), age);
  if (!wasShown) shownSince = now, wasShown = true;
  float in = std::clamp((now - shownSince) * 30.f / 9.f, 0.f, 1.f);
  in = 1.f - (1.f - in) * (1.f - in);
  const uint8_t a = static_cast<uint8_t>(std::clamp(alpha, 0.f, 1.f) * in * 255.f);
  ImDrawList* dl = port_imgui::Foreground();
  const Screen sc = ScreenNow();
  switch (CurrentLook()) {
  case Look::Ball: DrawBall(dl, sc, b, text, age, in, a, false); break;
  case Look::BallText: DrawBall(dl, sc, b, text, age, in, a, true); break;
  case Look::Strip: DrawStrip(dl, sc, b, text, age, in, a); break;
  case Look::Pill: DrawPill(dl, sc, b, text, age, in, a); break;
  case Look::PillBall: DrawPillBall(dl, sc, b, text, age, in, alpha); break;
  case Look::Options: DrawWindow(dl, sc, b, text, in, a, true); break;
  case Look::Window: DrawWindow(dl, sc, b, text, in, a, false); break;
  }
}

}
