#include "minigame.h"

#include "script_ext.h"
#include "xd_scripts.h"
#include "xd_ui.h"

#include <aurora/imgui.h>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <mod_layout.h>
#include <port_imgui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

extern "C" {
uint32_t PortVI_GetFlipCount(void);
uint16_t PortInput_DeliveredButtons(int port);
int PortInput_DeliveredStickX(int port);
int PortInput_DeliveredStickY(int port);
int PortXD_WalkHelperSteering(void);
void GSthreadSwitch(void);
uint8_t GSsndPlayNow(uint32_t id);
void PortXD_PlayMenuSound(int event);
bool PortSfx_PlayCue(const int16_t* stereo32k, uint32_t frames);
}

namespace xd::minigame {

namespace {

using engine::script::Value;
namespace fs = std::filesystem;

constexpr uint16_t kLeft = 0x01, kRight = 0x02, kDown = 0x04, kUp = 0x08, kZ = 0x10, kR = 0x20, kL = 0x40, kA = 0x100, kB = 0x200, kX = 0x400, kY = 0x800,
                   kStart = 0x1000;
struct ButtonName { const char* name; uint16_t bit; };
constexpr ButtonName kButtons[] = {{"A", kA}, {"B", kB}, {"X", kX}, {"Y", kY}, {"START", kStart}, {"Z", kZ}, {"L", kL}, {"R", kR},
                                   {"UP", kUp}, {"DOWN", kDown}, {"LEFT", kLeft}, {"RIGHT", kRight}};
constexpr int kFadeTicks = 10;
constexpr size_t kMaxCommands = 1500;
constexpr int kExitTicks = 150;

struct Request {
  bool on = false;
  std::string mod, onFrame, onDone;
  uint32_t background = 0x000000;
};
Request sRequest;
bool sRunning = false, sInFrame = false, sEndAsked = false, sRan = false;
int64_t sEndResult = 0, sLastResult = 0;
Last sLast;
std::string sRunMod;
bool sToldNoFrame = false;

std::vector<std::pair<std::string, fs::path>> sFolders;
std::string sTarget;

struct Cmd {
  enum class Kind { Rect, Image, Text, TextC, Window, Button } kind = Kind::Rect;
  float x = 0, y = 0, w = 0, h = 0;
  uint32_t rgb = 0xFFFFFF;
  int alpha = 255;
  std::string text;
  float scale = 1.f;
  int font = 0;
  int sx = 0, sy = 0, sw = 0, sh = 0;
  bool flipX = false;
};
std::vector<Cmd> sBuild;

struct Shown {
  bool on = false;
  float alpha = 1.f;
  uint32_t background = 0;
  std::vector<Cmd> cmds;
};
std::mutex sLock;
Shown sShown;

struct Picture {
  std::vector<uint8_t> rgba;
  int w = 0, h = 0;
  ImTextureID tex{};
  bool uploaded = false;
};
std::map<std::string, Picture> sPictures;

struct Cue {
  std::vector<int16_t> pcm;
  bool bad = false;
};
std::map<std::string, Cue> sCues;

bool GoodName(const std::string& n, const char* ext1, const char* ext2 = nullptr) {
  if (n.empty() || n.size() > 80 || n[0] == '/' || n[0] == '.') return false;
  if (n.find("..") != std::string::npos) return false;
  for (char c : n) {
    if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.' || c == '/')) return false;
  }
  std::string low;
  for (char c : n) low += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  const auto ends = [&](const char* e) { return e != nullptr && low.size() > std::strlen(e) && low.compare(low.size() - std::strlen(e), std::strlen(e), e) == 0; };
  return ends(ext1) || ends(ext2);
}

bool FindFile(const std::string& mod, const std::string& name, fs::path& out) {
  for (const auto& [id, folder] : sFolders) {
    if (id != mod) continue;
    return engine::mods::ResolveLayoutFile(folder, sTarget, "minigame/" + name, out);
  }
  return false;
}

Picture* PictureOf(const std::string& mod, const std::string& name) {
  const std::string key = mod + "|" + name;
  {
    std::lock_guard<std::mutex> lock(sLock);
    auto it = sPictures.find(key);
    if (it != sPictures.end()) return it->second.w > 0 ? &it->second : nullptr;
  }
  Picture pic;
  fs::path path;
  std::error_code ec;
  if (GoodName(name, ".png") && FindFile(mod, name, path) && fs::file_size(path, ec) <= (4u << 20) && !ec) {
    SDL_Surface* loaded = SDL_LoadPNG(path.string().c_str());
    SDL_Surface* rgba = loaded != nullptr ? SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32) : nullptr;
    if (rgba != nullptr && rgba->w > 0 && rgba->h > 0 && rgba->w <= 2048 && rgba->h <= 2048) {
      pic.w = rgba->w, pic.h = rgba->h;
      pic.rgba.resize(static_cast<size_t>(pic.w) * pic.h * 4);
      for (int y = 0; y < pic.h; y++) std::memcpy(&pic.rgba[static_cast<size_t>(y) * pic.w * 4], static_cast<uint8_t*>(rgba->pixels) + static_cast<size_t>(y) * rgba->pitch, static_cast<size_t>(pic.w) * 4);
    }
    if (rgba != nullptr) SDL_DestroySurface(rgba);
    if (loaded != nullptr) SDL_DestroySurface(loaded);
  }
  if (pic.w == 0) std::fprintf(stderr, "[minigame %s] picture \"%s\" is missing or not a usable PNG (minigame/ folder of the mod, up to 2048 x 2048, 4 MB)\n", mod.c_str(), name.c_str());
  std::lock_guard<std::mutex> lock(sLock);
  if (sPictures.size() >= 96) { std::fprintf(stderr, "[minigame %s] too many pictures (96)\n", mod.c_str()); return nullptr; }
  Picture& slot = sPictures[key] = std::move(pic);
  return slot.w > 0 ? &slot : nullptr;
}

bool LoadWav(const fs::path& path, Cue& cue) {
  std::error_code ec;
  const auto size = fs::file_size(path, ec);
  if (ec || size > (2u << 20) || size < 44) return false;
  std::vector<uint8_t> b(size);
  FILE* f = std::fopen(path.string().c_str(), "rb");
  if (f == nullptr) return false;
  const bool read = std::fread(b.data(), 1, b.size(), f) == b.size();
  std::fclose(f);
  if (!read || std::memcmp(b.data(), "RIFF", 4) != 0 || std::memcmp(b.data() + 8, "WAVE", 4) != 0) return false;
  const auto u16 = [&](size_t at) { return static_cast<uint32_t>(b[at] | b[at + 1] << 8); };
  const auto u32 = [&](size_t at) { return u16(at) | u16(at + 2) << 16; };
  uint32_t channels = 0, rate = 0, bits = 0, format = 0;
  size_t dataAt = 0, dataLen = 0;
  for (size_t at = 12; at + 8 <= b.size();) {
    const uint32_t len = u32(at + 4);
    if (std::memcmp(&b[at], "fmt ", 4) == 0 && at + 8 + 16 <= b.size()) {
      format = u16(at + 8), channels = u16(at + 10), rate = u32(at + 12), bits = u16(at + 22);
    } else if (std::memcmp(&b[at], "data", 4) == 0) {
      dataAt = at + 8, dataLen = std::min<size_t>(len, b.size() - dataAt);
      break;
    }
    at += 8 + static_cast<size_t>(len) + (len & 1);
  }
  if (format != 1 || bits != 16 || (channels != 1 && channels != 2) || rate < 4000 || rate > 96000 || dataLen == 0) return false;
  const size_t frames = dataLen / (2 * channels);
  const size_t out = static_cast<size_t>(static_cast<uint64_t>(frames) * 32000 / rate);
  if (out == 0 || out > 32000u * 10) return false;
  cue.pcm.resize(out * 2);
  const auto sample = [&](size_t frame, uint32_t ch) {
    const size_t at = dataAt + (frame * channels + (channels == 1 ? 0 : ch)) * 2;
    return static_cast<int16_t>(b[at] | b[at + 1] << 8);
  };
  for (size_t i = 0; i < out; i++) {
    const double pos = static_cast<double>(i) * rate / 32000.0;
    const size_t i0 = std::min(frames - 1, static_cast<size_t>(pos)), i1 = std::min(frames - 1, i0 + 1);
    const double t = pos - static_cast<double>(i0);
    for (uint32_t ch = 0; ch < 2; ch++) cue.pcm[i * 2 + ch] = static_cast<int16_t>(sample(i0, ch) * (1.0 - t) + sample(i1, ch) * t);
  }
  return true;
}

uint16_t Held() {
  static int dirX = 0, dirY = 0;
  const bool steer = PortXD_WalkHelperSteering() != 0;
  const int x = steer ? 0 : PortInput_DeliveredStickX(0), y = steer ? 0 : PortInput_DeliveredStickY(0);
  if (y >= 56) dirY = 1; else if (y <= -56) dirY = -1; else if (y > -36 && y < 36) dirY = 0;
  if (x >= 56) dirX = 1; else if (x <= -56) dirX = -1; else if (x > -36 && x < 36) dirX = 0;
  uint16_t held = PortInput_DeliveredButtons(0);
  if (dirY > 0) held |= kUp;
  if (dirY < 0) held |= kDown;
  if (dirX > 0) held |= kRight;
  if (dirX < 0) held |= kLeft;
  return held;
}

Value MaskTable(uint16_t mask) {
  Value t = Value::Table();
  for (const ButtonName& b : kButtons) {
    if ((mask & b.bit) != 0) t.Set(b.name, Value::Bool(true));
  }
  return t;
}

bool InFrame(const char* what, const std::string& mod) {
  if (sInFrame) return true;
  std::fprintf(stderr, "[minigame %s] %s refused: only inside the minigame's on_frame function\n", mod.c_str(), what);
  return false;
}
bool Num(const std::vector<Value>& a, size_t i, int64_t& out) {
  if (i >= a.size() || a[i].kind != Value::Kind::Int) return false;
  out = a[i].integer;
  return true;
}
int64_t NumOr(const std::vector<Value>& a, size_t i, int64_t dflt) {
  int64_t v = 0;
  return Num(a, i, v) ? v : dflt;
}
bool Push(const std::string& mod, Cmd&& c) {
  if (sBuild.size() >= kMaxCommands) {
    static bool told = false;
    if (!told) std::fprintf(stderr, "[minigame %s] more than %zu drawing calls in one frame: the rest is dropped\n", mod.c_str(), kMaxCommands);
    told = true;
    return false;
  }
  sBuild.push_back(std::move(c));
  return true;
}

Value ApiMinigame(const std::string& mod, const std::vector<Value>& args, std::string& error) {
  const char* usage = "minigame{ on_frame = \"story function\", on_done = \"story function\", background = 0x000000 }";
  if (args.size() != 1 || args[0].kind != Value::Kind::Table) { error = usage; return Value(); }
  Request r;
  r.mod = mod;
  for (size_t i = 0; i < args[0].fieldNames.size(); i++) {
    const std::string& k = args[0].fieldNames[i];
    const Value& v = args[0].fieldValues[i];
    if (k == "on_frame" && v.kind == Value::Kind::String) r.onFrame = v.text;
    else if (k == "on_done" && v.kind == Value::Kind::String) r.onDone = v.text;
    else if (k == "background" && v.kind == Value::Kind::Int) r.background = static_cast<uint32_t>(v.integer & 0xFFFFFF);
  }
  if (r.onFrame.empty()) { error = usage; return Value(); }
  if (!xd::scriptext::InStoryThread()) {
    std::fprintf(stderr, "[minigame %s] refused: only from a story function (a person's talk, a room event), where the game can wait\n", mod.c_str());
    return Value::Bool(false);
  }
  if (sRunning || sRequest.on) {
    std::fprintf(stderr, "[minigame %s] refused: another minigame is up or already asked for\n", mod.c_str());
    return Value::Bool(false);
  }
  r.on = true;
  sRequest = std::move(r);
  return Value::Bool(true);
}
Value ApiResult(const std::string&, const std::vector<Value>&, std::string&) { return Value::Int(sLastResult); }

Value ApiRect(const std::string& mod, const std::vector<Value>& a, std::string&) {
  int64_t x, y, w, h;
  if (!InFrame("mg_rect", mod)) return Value::Bool(false);
  if (!Num(a, 0, x) || !Num(a, 1, y) || !Num(a, 2, w) || !Num(a, 3, h)) { std::fprintf(stderr, "[minigame %s] mg_rect(x, y, w, h [, color [, alpha]]): whole numbers\n", mod.c_str()); return Value::Bool(false); }
  Cmd c;
  c.kind = Cmd::Kind::Rect, c.x = static_cast<float>(x), c.y = static_cast<float>(y), c.w = static_cast<float>(w), c.h = static_cast<float>(h);
  c.rgb = static_cast<uint32_t>(NumOr(a, 4, 0xFFFFFF) & 0xFFFFFF), c.alpha = static_cast<int>(std::clamp<int64_t>(NumOr(a, 5, 255), 0, 255));
  return Value::Bool(Push(mod, std::move(c)));
}
Value ApiImage(const std::string& mod, const std::vector<Value>& a, std::string&) {
  if (!InFrame("mg_image", mod)) return Value::Bool(false);
  int64_t x, y;
  if (a.empty() || a[0].kind != Value::Kind::String || !Num(a, 1, x) || !Num(a, 2, y)) {
    std::fprintf(stderr, "[minigame %s] mg_image(\"name.png\", x, y [, w, h [, sx, sy, sw, sh [, alpha [, flip]]]])\n", mod.c_str());
    return Value::Bool(false);
  }
  const Picture* p = PictureOf(mod, a[0].text);
  if (p == nullptr) return Value::Bool(false);
  Cmd c;
  c.kind = Cmd::Kind::Image, c.text = mod + "|" + a[0].text, c.x = static_cast<float>(x), c.y = static_cast<float>(y);
  c.sx = static_cast<int>(std::clamp<int64_t>(NumOr(a, 5, 0), 0, p->w - 1)), c.sy = static_cast<int>(std::clamp<int64_t>(NumOr(a, 6, 0), 0, p->h - 1));
  c.sw = static_cast<int>(std::clamp<int64_t>(NumOr(a, 7, p->w - c.sx), 1, p->w - c.sx)), c.sh = static_cast<int>(std::clamp<int64_t>(NumOr(a, 8, p->h - c.sy), 1, p->h - c.sy));
  const int64_t w = NumOr(a, 3, 0), h = NumOr(a, 4, 0);
  c.w = static_cast<float>(w > 0 ? w : c.sw), c.h = static_cast<float>(h > 0 ? h : c.sh);
  c.alpha = static_cast<int>(std::clamp<int64_t>(NumOr(a, 9, 255), 0, 255));
  c.flipX = NumOr(a, 10, 0) != 0 || (a.size() > 10 && a[10].kind == Value::Kind::Bool && a[10].boolean);
  return Value::Bool(Push(mod, std::move(c)));
}
Value ApiImageSize(const std::string& mod, const std::vector<Value>& a, std::string&) {
  if (a.size() != 1 || a[0].kind != Value::Kind::String) return Value();
  const Picture* p = PictureOf(mod, a[0].text);
  if (p == nullptr) return Value();
  Value t = Value::Table();
  t.Set("w", p->w).Set("h", p->h);
  return t;
}
Value TextCommon(const std::string& mod, const std::vector<Value>& a, bool centred) {
  const char* what = centred ? "mg_text_center" : "mg_text";
  if (!InFrame(what, mod)) return Value::Bool(false);
  const size_t t = centred ? 3 : 2;
  int64_t x, y, w = 0;
  if (!Num(a, 0, x) || !Num(a, 1, y) || (centred && !Num(a, 2, w)) || a.size() <= t || a[t].kind != Value::Kind::String) {
    std::fprintf(stderr, "[minigame %s] %s: %s\n", mod.c_str(), what, centred ? "(x, y, width, \"text\" [, color [, scale [, font [, alpha]]]])" : "(x, y, \"text\" [, color [, scale [, font [, alpha]]]])");
    return Value::Bool(false);
  }
  Cmd c;
  c.kind = centred ? Cmd::Kind::TextC : Cmd::Kind::Text, c.x = static_cast<float>(x), c.y = static_cast<float>(y), c.w = static_cast<float>(w);
  c.text = a[t].text.substr(0, 200);
  c.rgb = static_cast<uint32_t>(NumOr(a, t + 1, 0xF0F0F0) & 0xFFFFFF);
  c.scale = static_cast<float>(std::clamp<int64_t>(NumOr(a, t + 2, 100), 20, 400)) / 100.f;
  c.font = NumOr(a, t + 3, 0) == 1 ? 1 : 0;
  c.alpha = static_cast<int>(std::clamp<int64_t>(NumOr(a, t + 4, 255), 0, 255));
  return Value::Bool(Push(mod, std::move(c)));
}
Value ApiText(const std::string& mod, const std::vector<Value>& a, std::string&) { return TextCommon(mod, a, false); }
Value ApiTextCenter(const std::string& mod, const std::vector<Value>& a, std::string&) { return TextCommon(mod, a, true); }
Value ApiWindow(const std::string& mod, const std::vector<Value>& a, std::string&) {
  if (!InFrame("mg_window", mod)) return Value::Bool(false);
  int64_t x, y, w, h;
  if (!Num(a, 0, x) || !Num(a, 1, y) || !Num(a, 2, w) || !Num(a, 3, h)) { std::fprintf(stderr, "[minigame %s] mg_window(x, y, w, h [, \"title\"])\n", mod.c_str()); return Value::Bool(false); }
  Cmd c;
  c.kind = Cmd::Kind::Window, c.x = static_cast<float>(x), c.y = static_cast<float>(y), c.w = static_cast<float>(w), c.h = static_cast<float>(h);
  if (a.size() > 4 && a[4].kind == Value::Kind::String) c.text = a[4].text.substr(0, 40);
  return Value::Bool(Push(mod, std::move(c)));
}
Value ApiButton(const std::string& mod, const std::vector<Value>& a, std::string&) {
  if (!InFrame("mg_button", mod)) return Value::Bool(false);
  int64_t x, y;
  static const char* const kNames[] = {"A", "B", "X", "Y", "Z", "L", "R", "START"};
  std::string name;
  if (!a.empty() && a[0].kind == Value::Kind::String) {
    for (char c : a[0].text) name += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  }
  bool known = false;
  for (const char* n : kNames) known = known || name == n;
  if (!known || !Num(a, 1, x) || !Num(a, 2, y)) {
    std::fprintf(stderr, "[minigame %s] mg_button(\"A\" | \"B\" | \"X\" | \"Y\" | \"Z\" | \"L\" | \"R\" | \"START\", x, y [, size percent])\n", mod.c_str());
    return Value::Bool(false);
  }
  Cmd c;
  c.kind = Cmd::Kind::Button, c.text = name, c.x = static_cast<float>(x), c.y = static_cast<float>(y);
  c.scale = static_cast<float>(std::clamp<int64_t>(NumOr(a, 3, 100), 25, 400)) / 100.f;
  return Value::Bool(Push(mod, std::move(c)));
}
Value ApiSound(const std::string& mod, const std::vector<Value>& a, std::string&) {
  int64_t id;
  if (!Num(a, 0, id) || id < 1 || id > 0xFFFF) { std::fprintf(stderr, "[minigame %s] mg_sound(id): the game's own sound number (GSsnd)\n", mod.c_str()); return Value::Bool(false); }
  GSsndPlayNow(static_cast<uint32_t>(id));
  return Value::Bool(true);
}
Value ApiMenuSound(const std::string& mod, const std::vector<Value>& a, std::string&) {
  int64_t ev;
  if (!Num(a, 0, ev) || ev < 1 || ev > 3) { std::fprintf(stderr, "[minigame %s] mg_menu_sound(1 cursor | 2 chosen | 3 back)\n", mod.c_str()); return Value::Bool(false); }
  PortXD_PlayMenuSound(static_cast<int>(ev));
  return Value::Bool(true);
}
Value ApiCue(const std::string& mod, const std::vector<Value>& a, std::string&) {
  if (a.size() != 1 || a[0].kind != Value::Kind::String) { std::fprintf(stderr, "[minigame %s] mg_cue(\"name.wav\")\n", mod.c_str()); return Value::Bool(false); }
  const std::string key = mod + "|" + a[0].text;
  auto it = sCues.find(key);
  if (it == sCues.end()) {
    Cue cue;
    fs::path path;
    if (!GoodName(a[0].text, ".wav") || !FindFile(mod, a[0].text, path) || !LoadWav(path, cue)) {
      cue.bad = true;
      std::fprintf(stderr, "[minigame %s] cue \"%s\" is missing or not a 16-bit WAV (minigame/ folder, mono or stereo, up to 10 seconds, 2 MB)\n", mod.c_str(), a[0].text.c_str());
    }
    it = sCues.emplace(key, std::move(cue)).first;
  }
  if (it->second.bad) return Value::Bool(false);
  return Value::Bool(PortSfx_PlayCue(it->second.pcm.data(), static_cast<uint32_t>(it->second.pcm.size() / 2)));
}
Value ApiEnd(const std::string& mod, const std::vector<Value>& a, std::string&) {
  if (!InFrame("mg_end", mod)) return Value::Bool(false);
  int64_t r = 0;
  Num(a, 0, r);
  sEndAsked = true;
  sEndResult = std::clamp<int64_t>(r, -2147483647, 2147483647);
  return Value::Bool(true);
}

uint8_t ByteOf(uint32_t rgb, int shift) { return static_cast<uint8_t>((rgb >> shift) & 0xFF); }

void DrawCmds(ImDrawList* dl, const Shown& s) {
  const float A = s.alpha;
  const auto col = [&](uint32_t rgb, int alpha) { return IM_COL32(ByteOf(rgb, 16), ByteOf(rgb, 8), ByteOf(rgb, 0), static_cast<int>(static_cast<float>(alpha) * A)); };
  for (const Cmd& c : s.cmds) {
    const ImVec2 a = xd::ui::At(c.x, c.y), b = xd::ui::At(c.x + c.w, c.y + c.h);
    switch (c.kind) {
    case Cmd::Kind::Rect: dl->AddRectFilled(a, b, col(c.rgb, c.alpha)); break;
    case Cmd::Kind::Image: {
      Picture* p = nullptr;
      {
        std::lock_guard<std::mutex> lock(sLock);
        auto it = sPictures.find(c.text);
        if (it != sPictures.end() && it->second.w > 0) p = &it->second;
        if (p != nullptr && !p->uploaded) {
          p->tex = aurora_imgui_add_texture(static_cast<uint32_t>(p->w), static_cast<uint32_t>(p->h), p->rgba.data());
          p->uploaded = true;
          std::vector<uint8_t>().swap(p->rgba);
        }
      }
      if (p == nullptr || p->tex == ImTextureID{}) break;
      const float u0 = (static_cast<float>(c.sx) + 0.02f) / static_cast<float>(p->w), u1 = (static_cast<float>(c.sx + c.sw) - 0.02f) / static_cast<float>(p->w);
      const float v0 = (static_cast<float>(c.sy) + 0.02f) / static_cast<float>(p->h), v1 = (static_cast<float>(c.sy + c.sh) - 0.02f) / static_cast<float>(p->h);
      dl->AddImage(p->tex, a, b, ImVec2(c.flipX ? u1 : u0, v0), ImVec2(c.flipX ? u0 : u1, v1), col(0xFFFFFF, c.alpha));
      break;
    }
    case Cmd::Kind::Text:
    case Cmd::Kind::TextC: {
      const uint8_t rgba[4] = {ByteOf(c.rgb, 16), ByteOf(c.rgb, 8), ByteOf(c.rgb, 0), static_cast<uint8_t>(static_cast<float>(c.alpha) * A)};
      if (c.kind == Cmd::Kind::Text) xd::ui::Text(dl, c.x, c.y, c.text, rgba, c.scale, 0.f, c.font);
      else xd::ui::TextC(dl, c.x, c.y, c.w, c.text, rgba, c.scale, c.font);
      break;
    }
    case Cmd::Kind::Button: xd::ui::Key(dl, c.x, c.y, c.text, c.scale); break;
    case Cmd::Kind::Window:
      if (c.text.empty()) xd::ui::Window(dl, c.x, c.y, c.x + c.w, c.y + c.h);
      else xd::ui::TitledWindow(dl, c.x, c.y, c.x + c.w, c.y + c.h, c.text);
      break;
    }
  }
}

}

void RegisterApis(engine::script::Host& host) {
  host.SetApi("minigame", ApiMinigame);
  host.SetApi("minigame_result", ApiResult);
  host.SetApi("mg_rect", ApiRect);
  host.SetApi("mg_image", ApiImage);
  host.SetApi("mg_image_size", ApiImageSize);
  host.SetApi("mg_text", ApiText);
  host.SetApi("mg_text_center", ApiTextCenter);
  host.SetApi("mg_window", ApiWindow);
  host.SetApi("mg_button", ApiButton);
  host.SetApi("mg_sound", ApiSound);
  host.SetApi("mg_menu_sound", ApiMenuSound);
  host.SetApi("mg_cue", ApiCue);
  host.SetApi("mg_end", ApiEnd);
}

void SetModFolders(const std::vector<std::pair<std::string, fs::path>>& folders, const std::string& layoutTarget) {
  sFolders = folders;
  sTarget = layoutTarget;
}

void Reset() {
  sRequest = Request();
  sBuild.clear();
  std::lock_guard<std::mutex> lock(sLock);
  sShown = Shown();
  sPictures.clear();
  sCues.clear();
}

bool Queued() { return sRequest.on; }
bool Running() { return sRunning; }
Last LastRun() { return sLast; }

bool TakeResult(int32_t& out) {
  if (!sRan) return false;
  sRan = false;
  out = static_cast<int32_t>(sLastResult);
  return true;
}

void Run() {
  if (!sRequest.on) return;
  const Request req = sRequest;
  sRequest = Request();
  struct Cleanup {
    ~Cleanup() {
      sRunning = false, sInFrame = false;
      std::lock_guard<std::mutex> lock(sLock);
      sShown = Shown();
    }
  } cleanup;
  sRunning = true, sEndAsked = false, sEndResult = 0, sRunMod = req.mod;
  uint32_t last = PortVI_GetFlipCount();
  uint16_t prev = Held();
  int heldDir[4] = {0, 0, 0, 0};
  uint32_t tick = 0;
  int endTicks = -1, exitHeld = 0, how = 0;
  int64_t result = 0;
  std::fprintf(stderr, "[minigame %s] up: on_frame \"%s\" (game frame %u)\n", req.mod.c_str(), req.onFrame.c_str(), last);
  for (;;) {
    GSthreadSwitch();
    const uint32_t flip = PortVI_GetFlipCount();
    if (flip == last) continue;
    last = flip;
    const uint16_t held = Held();
    const uint16_t pressed = static_cast<uint16_t>(held & ~prev);
    uint16_t again = pressed & (kUp | kDown | kLeft | kRight);
    const uint16_t dirs[4] = {kUp, kDown, kLeft, kRight};
    for (int i = 0; i < 4; i++) {
      heldDir[i] = (held & dirs[i]) != 0 ? heldDir[i] + 1 : 0;
      if (heldDir[i] > 15 && (heldDir[i] - 15) % 5 == 0) again |= dirs[i];
    }
    prev = held;
    exitHeld = (held & (kL | kR | kStart)) == (kL | kR | kStart) ? exitHeld + 1 : 0;
    if (endTicks < 0 && exitHeld >= kExitTicks) {
      std::fprintf(stderr, "[minigame %s] the player left with L + R + START\n", req.mod.c_str());
      result = -1, how = 1, endTicks = 0;
    }
    xd::scripts::NotifyInputChanged();
    if (endTicks < 0) {
      Value input = Value::Table();
      input.Set("tick", static_cast<int64_t>(tick));
      input.Set("pressed", MaskTable(pressed)).Set("held", MaskTable(held)).Set("repeated", MaskTable(again));
      input.Set("stick_x", static_cast<int64_t>(PortXD_WalkHelperSteering() ? 0 : PortInput_DeliveredStickX(0)));
      input.Set("stick_y", static_cast<int64_t>(PortXD_WalkHelperSteering() ? 0 : PortInput_DeliveredStickY(0)));
      sBuild.clear();
      sEndAsked = false;
      sInFrame = true;
      const bool ok = xd::scriptext::CallStory(req.mod, req.onFrame, {input});
      sInFrame = false;
      if (!ok) {
        std::fprintf(stderr, "[minigame %s] the function \"%s\" is not a story_function of this mod (or it failed): the screen is closed\n", req.mod.c_str(), req.onFrame.c_str());
        result = -1, how = 2, endTicks = 0;
      } else if (sEndAsked) {
        result = sEndResult, how = 0, endTicks = 0;
      }
      if (tick == 0) std::fprintf(stderr, "[minigame %s] first frame drawn: %zu drawing call(s)\n", req.mod.c_str(), sBuild.size());
      tick++;
      std::lock_guard<std::mutex> lock(sLock);
      sShown.on = true, sShown.background = req.background, sShown.cmds = sBuild;
    } else {
      endTicks++;
    }
    {
      std::lock_guard<std::mutex> lock(sLock);
      const float in = std::min(1.f, static_cast<float>(tick) / kFadeTicks);
      const float out = endTicks < 0 ? 1.f : std::max(0.f, 1.f - static_cast<float>(endTicks) / kFadeTicks);
      sShown.alpha = std::min(in, out);
    }
    if (endTicks >= kFadeTicks) break;
  }
  {
    std::lock_guard<std::mutex> lock(sLock);
    sShown = Shown();
  }
  for (int tries = 0; tries < 300 && (Held() & (kA | kB | kX | kY | kStart | kUp | kDown | kLeft | kRight)) != 0; tries++) {
    const uint32_t before = PortVI_GetFlipCount();
    while (PortVI_GetFlipCount() == before) GSthreadSwitch();
  }
  sLastResult = result, sRan = true;
  sLast = Last{result, tick, how};
  std::fprintf(stderr, "[minigame %s] ended: result %lld after %u frame(s) (%s)\n", req.mod.c_str(), static_cast<long long>(result), tick,
               how == 0 ? "mg_end" : how == 1 ? "the player's exit" : "the function failed");
  sRunning = false;
  if (!req.onDone.empty() && !xd::scriptext::CallStory(req.mod, req.onDone, {Value::Int(result)})) {
    std::fprintf(stderr, "[minigame %s] on_done \"%s\" is not a story_function of this mod (or it failed)\n", req.mod.c_str(), req.onDone.c_str());
  }
}

void Draw() {
  Shown s;
  {
    std::lock_guard<std::mutex> lock(sLock);
    if (!sShown.on) return;
    s = sShown;
  }
  if (ImGui::GetCurrentContext() == nullptr) return;
  ImDrawList* dl = port_imgui::Foreground();
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  const int bgAlpha = static_cast<int>(255.f * s.alpha);
  dl->AddRectFilled(ImVec2(0, 0), size, IM_COL32(ByteOf(s.background, 16), ByteOf(s.background, 8), ByteOf(s.background, 0), bgAlpha));
  dl->PushClipRect(xd::ui::At(0, 0), xd::ui::At(640, 480), true);
  DrawCmds(dl, s);
  dl->PopClipRect();
}

}

extern "C" int32_t PortXD_MinigameTakeResult(int32_t* out) { return xd::minigame::TakeResult(*out) ? 1 : 0; }
