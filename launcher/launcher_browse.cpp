#include "launcher_browse.h"

#include <i18n.h>
#include <mod_layout.h>
#include <mods.h>
#include <modsafety.h>
#include <modupdate.h>
#include <pack_install.h>
#include <update.h>

#include <SDL3/SDL.h>
#include <imgui_internal.h>

#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iterator>
#include <sstream>

namespace launcher::browse {

namespace fs = std::filesystem;
namespace mb = engine::modbrowse;
namespace gb = engine::modbrowse::gamebanana;
namespace ts = engine::modbrowse::thunderstore;
namespace mc = engine::modcheck;
namespace mu = engine::modupdate;
namespace eu = engine::update;
using engine::i18n::Tr;

namespace {

std::string Fmt(const char* fmt, ...) {
  char buf[2048];
  va_list args;
  va_start(args, fmt);
  std::vsnprintf(buf, sizeof buf, fmt, args);
  va_end(args);
  return buf;
}

std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

int64_t Now() { return static_cast<int64_t>(std::time(nullptr)); }

int64_t SteadyMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

std::string ReadText(const fs::path& p, uint64_t max = 64ull << 20) {
  std::ifstream in(p, std::ios::binary);
  if (!in) return {};
  std::string s;
  char buf[65536];
  while (in && s.size() <= max) {
    in.read(buf, sizeof buf);
    s.append(buf, static_cast<size_t>(in.gcount()));
  }
  return s;
}

bool WriteText(const fs::path& p, const std::string& text) {
  std::error_code ec;
  fs::create_directories(p.parent_path(), ec);
  const fs::path part = p.string() + ".part";
  {
    std::ofstream out(part, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << text;
    if (!out) return false;
  }
  fs::rename(part, p, ec);
  if (ec) {
    fs::remove(p, ec);
    fs::rename(part, p, ec);
  }
  return !ec;
}

int64_t ReadTime(const fs::path& p) {
  const std::string t = ReadText(p, 64);
  return t.empty() ? 0 : std::strtoll(t.c_str(), nullptr, 10);
}

std::string Count(uint64_t n) {
  std::string s = std::to_string(n);
  for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<size_t>(i), ",");
  return s;
}

std::string WrapToWidth(const std::string& text, float width) {
  std::string out;
  size_t pos = 0;
  while (pos <= text.size()) {
    size_t end = text.find('\n', pos);
    if (end == std::string::npos) end = text.size();
    std::string line = text.substr(pos, end - pos);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    size_t indent = 0;
    while (indent < line.size() && line[indent] == ' ') indent++;
    const std::string pad(std::min<size_t>(indent, 8), ' ');
    bool first = true;
    while (!line.empty()) {
      const std::string prefix = first ? std::string() : pad + "  ";
      if (ImGui::CalcTextSize((prefix + line).c_str()).x <= width) {
        out += prefix + line;
        line.clear();
        break;
      }
      size_t lo = 1, hi = line.size();
      while (lo < hi) {
        const size_t mid = (lo + hi + 1) / 2;
        if (ImGui::CalcTextSize((prefix + line.substr(0, mid)).c_str()).x <= width) lo = mid;
        else hi = mid - 1;
      }
      size_t cut = lo;
      while (cut < line.size() && (static_cast<unsigned char>(line[cut]) & 0xC0) == 0x80) cut--;
      if (cut == 0) cut = lo;
      const size_t space = line.rfind(' ', cut);
      if (space != std::string::npos && space > indent && cut < line.size()) cut = space + 1;
      out += prefix + line.substr(0, cut) + "\n";
      line.erase(0, cut);
      first = false;
    }
    out += "\n";
    if (end >= text.size()) break;
    pos = end + 1;
  }
  while (!out.empty() && out.back() == '\n') out.pop_back();
  return out;
}

std::string SafeName(const std::string& name) {
  std::string out;
  for (unsigned char c : name) {
    if (std::isalnum(c) || c == ' ' || c == '-' || c == '_') out += static_cast<char>(c);
    else if (c >= 0x80) continue;
    else out += ' ';
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  while (!out.empty() && out.front() == ' ') out.erase(0, 1);
  if (out.size() > 60) out.resize(60);
  return out.empty() ? std::string("Texture pack") : out;
}

std::string DateText(int64_t t) {
  if (t <= 0) return {};
  const std::time_t tt = static_cast<std::time_t>(t);
  std::tm tm{};
#if defined(_WIN32)
  gmtime_s(&tm, &tt);
#else
  gmtime_r(&tt, &tm);
#endif
  char buf[32];
  std::strftime(buf, sizeof buf, "%Y-%m-%d", &tm);
  return buf;
}

std::string AgoText(int64_t then) {
  if (then <= 0) return {};
  const int64_t s = std::max<int64_t>(0, Now() - then);
  if (s < 120) return Tr("just now");
  if (s < 3600) return Fmt(Tr("%d minutes ago"), static_cast<int>(s / 60));
  if (s < 7200) return Tr("an hour ago");
  if (s < 86400) return Fmt(Tr("%d hours ago"), static_cast<int>(s / 3600));
  if (s < 2 * 86400) return Tr("yesterday");
  if (s < 60 * 86400) return Fmt(Tr("%d days ago"), static_cast<int>(s / 86400));
  if (s < 730 * 86400) return Fmt(Tr("%d months ago"), static_cast<int>(s / (30 * 86400)));
  return Fmt(Tr("%d years ago"), static_cast<int>(s / (365 * 86400)));
}

std::string KindsTr(uint32_t bits) {
  std::string out;
  for (uint32_t b = 1; b <= mb::kOtherMod; b <<= 1) {
    if ((bits & b) == 0) continue;
    out += (out.empty() ? "" : ", ") + std::string(Tr(mb::KindName(b)));
  }
  return out;
}

ImU32 U32(const ImVec4& c, float alpha = 1.0f) { return ImGui::GetColorU32(ImVec4(c.x, c.y, c.z, c.w * alpha)); }

const uint32_t kKindChoices[] = {0, mb::kTexturePack, mb::kDataMod, mb::kScriptMod, mb::kModels, mb::kMaps};
const char* const kKindNames[] = {"All kinds", "Texture packs", "Data mods", "Script mods", "Models", "Maps"};
const char* const kKindIds[] = {"all", "textures", "data", "scripts", "models", "maps"};
const mb::Sort kSorts[] = {mb::Sort::Newest, mb::Sort::Updated, mb::Sort::Downloads, mb::Sort::Likes, mb::Sort::Name};
const char* const kSortNames[] = {"Newest", "Recently updated", "Most downloaded", "Most liked", "Name"};
const char* const kSortIds[] = {"newest", "updated", "downloads", "likes", "name"};

constexpr int kApiGapMs = 500;
constexpr int kPictureGapMs = 250;
constexpr int64_t kListFresh = 15 * 60;
constexpr int64_t kProfileFresh = 6 * 3600;
constexpr uint64_t kMaxModZip = 512ull << 20;
constexpr uint64_t kMaxPackZip = 6ull << 30;
constexpr size_t kMaxCachedPictures = 400;

}

icon::Image DecodePicture(const std::string& bytes) {
  icon::Image img;
  if (bytes.size() < 16 || bytes.size() > (32u << 20)) return img;
  const auto* p = reinterpret_cast<const uint8_t*>(bytes.data());
  SDL_Surface* loaded = nullptr;
  if (p[0] == 0x89 && p[1] == 'P' && p[2] == 'N' && p[3] == 'G') {
    loaded = SDL_LoadPNG_IO(SDL_IOFromConstMem(bytes.data(), bytes.size()), true);
  } else if (p[0] == 'B' && p[1] == 'M') {
    loaded = SDL_LoadBMP_IO(SDL_IOFromConstMem(bytes.data(), bytes.size()), true);
  } else if (p[0] == 0xFF && p[1] == 0xD8) {
    int w = 0, h = 0;
    size_t at = 2;
    while (at + 9 < bytes.size()) {
      if (p[at] != 0xFF) break;
      const uint8_t marker = p[at + 1];
      if (marker == 0xFF) {
        at++;
        continue;
      }
      if (marker == 0xD8 || marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7)) {
        at += 2;
        continue;
      }
      const size_t len = static_cast<size_t>(p[at + 2]) << 8 | p[at + 3];
      if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC) {
        h = p[at + 5] << 8 | p[at + 6];
        w = p[at + 7] << 8 | p[at + 8];
        break;
      }
      if (marker == 0xDA || len < 2) break;
      at += 2 + len;
    }
    if (w <= 0 || h <= 0 || w > 8192 || h > 8192) return img;
    img.width = w;
    img.height = h;
    img.rgba.resize(static_cast<size_t>(w) * h * 4);
    if (!SDL_ConvertPixels(w, h, SDL_PIXELFORMAT_MJPG, bytes.data(), static_cast<int>(bytes.size()), SDL_PIXELFORMAT_RGBA32, img.rgba.data(), w * 4)) {
      return icon::Image();
    }
    return img;
  } else {
    return img;
  }
  SDL_Surface* rgba = loaded != nullptr ? SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32) : nullptr;
  if (rgba != nullptr && rgba->w > 0 && rgba->h > 0 && rgba->w <= 8192 && rgba->h <= 8192) {
    img.width = rgba->w;
    img.height = rgba->h;
    img.rgba.resize(static_cast<size_t>(rgba->w) * rgba->h * 4);
    for (int y = 0; y < rgba->h; y++) {
      std::memcpy(&img.rgba[static_cast<size_t>(y) * rgba->w * 4], static_cast<const uint8_t*>(rgba->pixels) + static_cast<size_t>(y) * rgba->pitch,
                  static_cast<size_t>(rgba->w) * 4);
    }
  }
  SDL_DestroySurface(rgba);
  SDL_DestroySurface(loaded);
  return img;
}

icon::Image Shrink(const icon::Image& in, int maxWidth) {
  if (in.Empty() || in.width <= maxWidth || maxWidth <= 0) return in;
  const int w = maxWidth, h = std::max(1, static_cast<int>(static_cast<int64_t>(in.height) * maxWidth / in.width));
  icon::Image out;
  out.width = w;
  out.height = h;
  out.rgba.resize(static_cast<size_t>(w) * h * 4);
  for (int y = 0; y < h; y++) {
    const int y0 = static_cast<int>(static_cast<int64_t>(y) * in.height / h), y1 = std::max(y0 + 1, static_cast<int>(static_cast<int64_t>(y + 1) * in.height / h));
    for (int x = 0; x < w; x++) {
      const int x0 = static_cast<int>(static_cast<int64_t>(x) * in.width / w), x1 = std::max(x0 + 1, static_cast<int>(static_cast<int64_t>(x + 1) * in.width / w));
      uint32_t sum[4] = {0, 0, 0, 0};
      for (int yy = y0; yy < y1; yy++) {
        for (int xx = x0; xx < x1; xx++) {
          const uint8_t* s = &in.rgba[(static_cast<size_t>(yy) * in.width + xx) * 4];
          for (int c = 0; c < 4; c++) sum[c] += s[c];
        }
      }
      const uint32_t n = static_cast<uint32_t>((y1 - y0) * (x1 - x0));
      for (int c = 0; c < 4; c++) out.rgba[(static_cast<size_t>(y) * w + x) * 4 + c] = static_cast<uint8_t>(sum[c] / n);
    }
  }
  return out;
}

Browser::~Browser() {
  stop_ = true;
  installCancel_ = true;
  wake_.notify_all();
  if (thread_.joinable()) thread_.join();
  if (installThread_.joinable()) installThread_.join();
  DropTextures();
}

void Browser::Init(const Host& host) {
  host_ = host;
  section_ = host_.section;
  thunderstore_ = !host_.thunderstoreCommunity.empty() || host_.section == 0;
  const std::string ini = ReadText(host_.stateFolder / "browse.ini", 4096);
  asked_ = ini.find("asked=yes") != std::string::npos;
  always_ = ini.find("always=yes") != std::string::npos;
  startCheck_ = ini.find("startcheck=yes") != std::string::npos ? 1 : ini.find("startcheck=never") != std::string::npos ? 2 : 0;
  LoadOrigins();
}

void Browser::LoadOrigins() { origins_ = mb::LoadOrigins(host_.stateFolder / "installed.json"); }

void Browser::SaveChoices() {
  if (host_.testRun) return;
  WriteText(host_.stateFolder / "browse.ini", std::string("# The launcher's mod browser (Mods page, Browse): the player's answer to the question before it goes online,\n"
                                                          "# and to \"Check for mod updates when the launcher starts?\" (startcheck: yes / never; not there = ask).\n") +
                                                  "asked=" + (asked_ ? "yes" : "no") + "\nalways=" + (always_ ? "yes" : "no") + "\n" +
                                                  (startCheck_ == 1 ? "startcheck=yes\n" : startCheck_ == 2 ? "startcheck=never\n" : ""));
}

void Browser::SaveStartCheck() { SaveChoices(); }

void Browser::Queue(Job job, bool front) {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (front) jobs_.push_front(std::move(job));
    else jobs_.push_back(std::move(job));
  }
  if (!thread_.joinable()) thread_ = std::thread([this] { Worker(); });
  wake_.notify_all();
}

void Browser::GoOnline(bool remember) {
  online_ = true;
  if (!asked_ || (remember && !always_)) {
    asked_ = true;
    always_ = always_ || remember;
    SaveChoices();
  }
  Log(std::string("going online (") + SiteName() + (thunderstore_ ? ", community " + CommunityNow() : ", section " + std::to_string(section_)) +
      (remember ? ", don't ask again" : "") + ")");
  state_ = State::Loading;
  stateText_.clear();
  checking_.clear();
  Job b;
  b.kind = Job::Kind::BlockList;
  Queue(b);
}

void Browser::Worker() {
  {
    std::error_code ec;
    std::vector<std::pair<fs::file_time_type, fs::path>> files;
    for (const auto& e : fs::directory_iterator(Cache() / "pic", ec)) files.emplace_back(e.last_write_time(ec), e.path());
    if (files.size() > kMaxCachedPictures) {
      std::sort(files.begin(), files.end());
      for (size_t i = 0; i + kMaxCachedPictures < files.size(); i++) fs::remove(files[i].second, ec);
    }
  }
  while (!stop_) {
    Job job;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      wake_.wait(lock, [this] { return stop_ || !jobs_.empty(); });
      if (stop_) break;
      auto it = jobs_.begin();
      for (auto j = jobs_.begin(); j != jobs_.end(); ++j) {
        if (j->kind == Job::Kind::Picture && lastPicture_ <= lastApi_) {
          it = j;
          break;
        }
      }
      job = std::move(*it);
      jobs_.erase(it);
      working_++;
    }
    Result r;
    switch (job.kind) {
    case Job::Kind::BlockList: r = DoBlockList(job.cacheOnly); break;
    case Job::Kind::List: r = DoList(job.force, job.cacheOnly, job.thunderstore); break;
    case Job::Kind::Check: r = DoCheck(std::move(job.mod), job.cacheOnly); break;
    case Job::Kind::Picture: r = DoPicture(job.url, job.thunderstore); break;
    case Job::Kind::Cache: {
      Result b = DoBlockList(true);
      {
        std::lock_guard<std::mutex> lock(mutex_);
        results_.push_back(std::move(b));
      }
      r = DoList(false, true, job.thunderstore);
      if (r.error.empty()) {
        for (mb::ModEntry& m : r.mods) {
          Result c = DoCheck(m, true);
          if (c.error.empty()) m = std::move(c.mod);
        }
      }
      r.offline = true;
      break;
    }
    }
    {
      std::lock_guard<std::mutex> lock(mutex_);
      results_.push_back(std::move(r));
      working_--;
    }
  }
}

bool Browser::Fetch(const std::string& url, std::string& out, std::string& error, uint64_t maxBytes, bool picture, bool thunderstore) {
  if (!mb::SiteUrlAllowed(url, host_.allowLocal, thunderstore ? mb::Site::Thunderstore : mb::Site::GameBanana)) {
    error = "address not allowed: " + url;
    return false;
  }
  int64_t& last = picture ? lastPicture_ : lastApi_;
  const int gap = picture ? kPictureGapMs : kApiGapMs;
  while (!stop_ && SteadyMs() - last < gap) std::this_thread::sleep_for(std::chrono::milliseconds(20));
  if (stop_) {
    error = "stopped";
    return false;
  }
  last = SteadyMs();
  eu::FetchOptions o;
  o.maxBytes = maxBytes;
  o.userAgent = host_.userAgent.empty() ? std::string("PortLauncher/1 (mod browser)") : host_.userAgent;
  o.timeoutMs = 20000;
  o.httpsOnly = Lower(url).rfind("https://", 0) == 0;
  o.progress = [this](uint64_t, uint64_t) { return !stop_.load(); };
  const bool ok = eu::FetchToString(url, o, out, error);
  Log(std::string(ok ? "got " : "FAILED ") + url + (ok ? " (" + std::to_string(out.size()) + " bytes)" : ": " + error));
  return ok;
}

Browser::Result Browser::DoBlockList(bool cacheOnly) {
  Result r;
  r.kind = Result::Kind::BlockList;
  if (host_.feedUrl.empty() || host_.publicKey.empty()) return r;
  const fs::path cached = host_.stateFolder / "update_info.json";
  std::string text, error;
  bool fetched = false;
  if (!cacheOnly) {
    eu::FetchOptions o;
    o.maxBytes = eu::kMaxManifestBytes;
    o.userAgent = host_.userAgent;
    o.timeoutMs = 20000;
    o.httpsOnly = Lower(host_.feedUrl).rfind("https://", 0) == 0;
    o.progress = [this](uint64_t, uint64_t) { return !stop_.load(); };
    fetched = eu::FetchToString(host_.feedUrl, o, text, error);
    Log(std::string("update information ") + (fetched ? "read" : "not read: " + error));
  }
  mb::BlockList block;
  if (fetched && mb::ReadBlockList(text, host_.publicKey, host_.product, block, error)) {
    if (!host_.testRun) WriteText(cached, text);
  } else {
    if (fetched) Log("update information refused: " + error);
    const std::string old = ReadText(cached, eu::kMaxManifestBytes);
    std::string error2;
    if (old.empty() || !mb::ReadBlockList(old, host_.publicKey, host_.product, block, error2)) block = mb::BlockList();
  }
  blockWorker_ = block;
  r.block = block;
  if (block.known) {
    Log("block list from " + block.date + ": " + std::to_string(block.files.size()) + " files, " + std::to_string(block.mods.size()) + " mods" +
        (block.section != 0 ? ", section " + std::to_string(block.section) : std::string()));
  }
  return r;
}

Browser::Result Browser::DoList(bool force, bool cacheOnly, bool thunderstore) {
  Result r;
  r.kind = Result::Kind::List;
  r.thunderstore = thunderstore;
  uint64_t section = 0;
  std::string community;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    section = blockWorker_.section != 0 ? blockWorker_.section : host_.section;
    community = !blockWorker_.thunderstoreCommunity.empty() ? blockWorker_.thunderstoreCommunity : host_.thunderstoreCommunity;
  }
  if (thunderstore ? community.empty() : section == 0) {
    r.error = "no section";
    return r;
  }
  const std::string key = thunderstore ? "ts_list_" + community : "list_" + std::to_string(section);
  const fs::path timeFile = Cache() / (key + ".time");
  const int64_t fetchedAt = ReadTime(timeFile);
  const int64_t age = Now() - fetchedAt;
  const bool useCache = cacheOnly || (!force && fetchedAt > 0 && age < kListFresh);
  const int maxPages = thunderstore ? 1 : 10;
  const auto parse = [&](const std::string& text, std::vector<mb::ModEntry>& mods, bool& complete, std::string& error) {
    complete = true;
    return thunderstore ? ts::ParseList(text, mods, error) : gb::ParseIndex(text, mods, complete, error);
  };
  const auto readPages = [&](std::vector<mb::ModEntry>& mods, std::string& error) {
    for (int page = 1; page <= maxPages; page++) {
      const std::string text = ReadText(Cache() / (key + "_" + std::to_string(page) + ".json"), 20u << 20);
      if (text.empty()) return page > 1;
      bool complete = true;
      if (!parse(text, mods, complete, error)) return false;
      if (complete) return true;
    }
    return true;
  };
  if (!useCache) {
    std::vector<mb::ModEntry> mods;
    std::vector<std::string> pages;
    std::string error;
    bool ok = true;
    for (int page = 1; page <= maxPages && ok; page++) {
      std::string text;
      ok = Fetch(thunderstore ? ts::ListUrl(host_.thunderstoreApi, community) : gb::IndexUrl(host_.api, section, page), text, error, thunderstore ? 16u << 20 : 8u << 20,
                 false, thunderstore);
      bool complete = true;
      if (ok) ok = parse(text, mods, complete, error);
      if (ok) pages.push_back(std::move(text));
      if (ok && complete) break;
    }
    if (ok) {
      if (!host_.testRun) {
        std::error_code ec;
        for (int page = 1; page <= maxPages; page++) fs::remove(Cache() / (key + "_" + std::to_string(page) + ".json"), ec);
        for (size_t i = 0; i < pages.size(); i++) WriteText(Cache() / (key + "_" + std::to_string(i + 1) + ".json"), pages[i]);
        WriteText(timeFile, std::to_string(Now()));
      }
      r.mods = std::move(mods);
      r.listTime = Now();
      return r;
    }
    r.error = error.empty() ? std::string("no answer") : error;
    r.offline = true;
  }
  std::string error;
  std::vector<mb::ModEntry> mods;
  if (fetchedAt > 0 && readPages(mods, error)) {
    r.mods = std::move(mods);
    r.listTime = fetchedAt;
  } else if (r.error.empty()) {
    r.error = cacheOnly ? std::string("nothing cached") : error;
  }
  return r;
}

Browser::Result Browser::DoCheck(mb::ModEntry mod, bool cacheOnly) {
  Result r;
  r.kind = Result::Kind::Check;
  r.thunderstore = mod.source == "thunderstore";
  if (r.thunderstore) {
    mb::JudgeRules rules;
    rules.portSince = 0;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      rules.block = &blockWorker_;
      mb::Judge(mod, rules);
    }
    r.mod = std::move(mod);
    return r;
  }
  const fs::path profile = Cache() / ("mod_" + std::to_string(mod.id) + ".json");
  const fs::path profileTime = Cache() / ("mod_" + std::to_string(mod.id) + ".time");
  const int64_t listModified = mod.modified;
  std::string text = ReadText(profile, 8u << 20), error;
  bool usable = false;
  if (!text.empty()) {
    mb::ModEntry probe = mod;
    usable = gb::ParseProfile(text, probe, error) &&
             (cacheOnly || (probe.modified >= listModified && Now() - ReadTime(profileTime) < kProfileFresh));
    if (usable) mod = std::move(probe);
  }
  if (!usable) {
    if (cacheOnly) {
      r.error = "not cached";
      r.mod = std::move(mod);
      return r;
    }
    text.clear();
    if (!Fetch(gb::ProfileUrl(host_.api, mod.id), text, error, 8u << 20, false) || !gb::ParseProfile(text, mod, error)) {
      r.error = error;
      r.mod = std::move(mod);
      return r;
    }
    if (!host_.testRun) {
      WriteText(profile, text);
      WriteText(profileTime, std::to_string(Now()));
    }
  }
  for (mb::FileEntry& f : mod.files) {
    if (f.contentsKnown || f.archived) continue;
    const fs::path cached = Cache() / ("files_" + std::to_string(f.id) + ".txt");
    std::string list = ReadText(cached, 16u << 20);
    bool have = !list.empty() || fs::exists(cached);
    if (!have && !cacheOnly) {
      if (Fetch(gb::FileListUrl(host_.api, f.id), list, error, 16u << 20, false)) {
        have = true;
        if (!host_.testRun) WriteText(cached, list);
      }
    }
    if (have) {
      f.contentsKnown = true;
      f.contents = mb::ParseFileList(list);
    }
  }
  mb::JudgeRules rules;
  rules.portSince = host_.portSince;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    rules.block = &blockWorker_;
    mb::Judge(mod, rules);
  }
  r.mod = std::move(mod);
  return r;
}

Browser::Result Browser::DoPicture(const std::string& url, bool thunderstore) {
  Result r;
  r.thunderstore = thunderstore;
  r.kind = Result::Kind::Picture;
  r.url = url;
  const std::string ext = url.substr(std::min(url.size(), url.find_last_of('.') == std::string::npos ? url.size() : url.find_last_of('.')));
  const fs::path cached = Cache() / "pic" / mb::CacheName(url, ext);
  std::string bytes = ReadText(cached, 32u << 20), error;
  if (bytes.empty()) {
    if (!Fetch(url, bytes, error, 8u << 20, true, thunderstore)) {
      r.error = error;
      return r;
    }
    if (!host_.testRun) WriteText(cached, bytes);
  }
  r.image = Shrink(DecodePicture(bytes), 640);
  if (r.image.Empty()) r.error = "not a picture the launcher can show";
  return r;
}

mb::ModEntry* Browser::Find(uint64_t id) {
  for (mb::ModEntry& m : mods_) {
    if (m.id == id) return &m;
  }
  return nullptr;
}

mb::ModEntry* Browser::FindByKey(const std::string& key) {
  for (mb::ModEntry& m : mods_) {
    if (!m.key.empty() && Lower(m.key) == Lower(key)) return &m;
  }
  return nullptr;
}

void Browser::ChooseSource(bool thunderstore) {
  if (thunderstore == thunderstore_) return;
  thunderstore_ = thunderstore;
  Log(std::string("source: ") + SiteName());
  mods_.clear();
  checking_.clear();
  open_ = 0;
  listTime_ = 0;
  state_ = State::Loading;
  stateText_.clear();
  Job b;
  b.kind = Job::Kind::BlockList;
  Queue(b);
}

void Browser::DropTextures() {
  for (auto& [url, pic] : pics_) {
    if (pic.tex != nullptr) SDL_DestroyTexture(pic.tex);
    pic.tex = nullptr;
  }
  pics_.clear();
}

void Browser::Poll() {
  SDL_Renderer* renderer = host_.renderer ? host_.renderer() : nullptr;
  if (renderer != picRenderer_) {
    DropTextures();
    picRenderer_ = renderer;
  }
  std::deque<Result> results;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    results.swap(results_);
  }
  for (Result& r : results) {
    switch (r.kind) {
    case Result::Kind::BlockList: {
      block_ = r.block;
      if (block_.section != 0) section_ = block_.section;
      if ((online_ || quiet_) && state_ == State::Loading) {
        const bool tsOpen = !CommunityNow().empty(), gbOpen = section_ != 0;
        if (thunderstore_ && !tsOpen && gbOpen) thunderstore_ = false;
        else if (!thunderstore_ && !gbOpen && tsOpen) thunderstore_ = true;
        if (thunderstore_ ? !tsOpen : !gbOpen) {
          state_ = State::NoSection;
        } else {
          Job j;
          j.kind = Job::Kind::List;
          j.thunderstore = thunderstore_;
          j.force = forceNext_;
          forceNext_ = false;
          Queue(j);
        }
      }
      break;
    }
    case Result::Kind::List: {
      if (r.thunderstore != thunderstore_) break;
      if (r.error == "no section") {
        if (online_ || quiet_) state_ = State::NoSection;
        break;
      }
      if (!r.error.empty() && r.mods.empty()) {
        if (online_ || quiet_) {
          state_ = State::Failed;
          stateText_ = r.error;
        }
        break;
      }
      std::vector<mb::ModEntry> merged;
      for (mb::ModEntry& m : r.mods) {
        const mb::ModEntry* old = Find(m.id);
        if (old != nullptr && old->detailed && old->modified == m.modified) {
          mb::ModEntry keep = *old;
          keep.likes = m.likes;
          keep.views = m.views;
          mb::JudgeRules rules;
          rules.portSince = host_.portSince;
          rules.block = &block_;
          const bool was = keep.listed;
          mb::Judge(keep, rules);
          if (was && !keep.listed) Log("left out: " + std::to_string(keep.id) + " \"" + keep.name + "\": " + keep.hiddenWhy);
          merged.push_back(std::move(keep));
        } else {
          merged.push_back(std::move(m));
        }
      }
      mods_ = std::move(merged);
      listTime_ = r.listTime;
      if (online_ || quiet_) {
        state_ = r.offline ? State::Offline : State::Ready;
        stateText_ = r.error;
        std::vector<const mb::ModEntry*> order;
        for (const mb::ModEntry& m : mods_) {
          if (!online_ && mb::OriginOfMod(origins_, m.id) == nullptr && MatchOf(m) == nullptr) continue;
          order.push_back(&m);
        }
        std::stable_sort(order.begin(), order.end(), [](const mb::ModEntry* a, const mb::ModEntry* b) { return a->added > b->added; });
        for (const mb::ModEntry* m : order) {
          if (m->judged || checking_.count(m->id)) continue;
          checking_.insert(m->id);
          Job j;
          j.kind = Job::Kind::Check;
          j.thunderstore = thunderstore_;
          j.mod = *m;
          j.cacheOnly = r.offline;
          Queue(j);
        }
      }
      cacheLoaded_ = true;
      Log("list: " + std::to_string(mods_.size()) + " mods" + (r.offline ? " (offline: " + r.error + ")" : std::string()));
      break;
    }
    case Result::Kind::Check: {
      if (r.thunderstore != thunderstore_) break;
      checking_.erase(r.mod.id);
      if (mb::ModEntry* m = Find(r.mod.id)) {
        if (r.error.empty() || r.mod.detailed) {
          *m = std::move(r.mod);
          if (!m->hiddenWhy.empty()) Log("left out: " + std::to_string(m->id) + " \"" + m->name + "\": " + m->hiddenWhy);
          else if (m->judged && !m->listed) Log("left out: " + std::to_string(m->id) + " \"" + m->name + "\"");
        } else {
          Log("couldn't check " + std::to_string(r.mod.id) + ": " + r.error);
        }
      }
      break;
    }
    case Result::Kind::Picture: {
      Pic& pic = pics_[r.url];
      picturesWaiting_ = std::max(0, picturesWaiting_ - 1);
      if (r.image.Empty() || renderer == nullptr) {
        pic.failed = true;
        break;
      }
      SDL_Texture* tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, r.image.width, r.image.height);
      if (tex != nullptr) {
        SDL_UpdateTexture(tex, nullptr, r.image.rgba.data(), r.image.width * 4);
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
        pic.tex = tex;
        pic.w = r.image.width;
        pic.h = r.image.height;
      } else {
        pic.failed = true;
      }
      break;
    }
    }
  }
  bool ready = false;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    ready = installResultReady_;
    installResultReady_ = false;
  }
  if (ready) {
    if (installThread_.joinable()) installThread_.join();
    if (installAsk_) {
      Log("install: " + install_.name + " " + install_.version + " waits for the player (it changes what saves depend on)");
    } else {
      InstallDone(installOk_, installMessage_, installDetail_, installLocalId_);
    }
  }
  if (quiet_ && !quietReported_ && state_ != State::Loading && state_ != State::Idle && checking_.empty()) {
    bool waiting = false;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      waiting = !jobs_.empty() || working_ > 0;
    }
    if (!waiting) {
      quietReported_ = true;
      const std::vector<std::string> found = UpdatesFound();
      std::string names;
      for (const std::string& n : found) names += (names.empty() ? "" : "; ") + n;
      Log("update check (" + SiteName() + "): " + (state_ == State::Ready ? std::string() : "list not read now (" + stateText_ + "); ") +
          std::to_string(found.size()) + " mod update(s) available" + (names.empty() ? std::string() : ": " + names));
    }
  }
}

void Browser::RequestPicture(const std::string& url) {
  if (url.empty()) return;
  Pic& pic = pics_[url];
  if (pic.asked) return;
  pic.asked = true;
  picturesWaiting_++;
  Job j;
  j.kind = Job::Kind::Picture;
  j.thunderstore = thunderstore_;
  j.url = url;
  Queue(j);
}

std::string Browser::StatusOf(const mb::ModEntry& m, int& level, const mb::FileEntry** update) {
  const Standing s = StandingOf(m);
  level = s.level;
  if (update != nullptr) *update = s.update;
  return s.text;
}

mb::Installed Browser::InstalledOf(const engine::mods::ModFolder& f) {
  mb::Installed in;
  in.id = f.manifest.id;
  in.name = f.manifest.name;
  in.version = f.manifest.version;
  in.folderName = f.folderName.empty() ? f.folder.filename().string() : f.folderName;
  in.gameTag = engine::mods::GameTag(f.manifest);
  const std::string key = f.folder.string();
  auto it = storePackages_.find(key);
  if (it == storePackages_.end()) {
    std::string name;
    const std::string text = ReadText(f.folder / "manifest.json", 64 * 1024);
    const size_t at = text.find("\"name\"");
    if (at != std::string::npos) {
      const size_t colon = text.find(':', at);
      const size_t q1 = colon == std::string::npos ? colon : text.find('"', colon + 1);
      const size_t q2 = q1 == std::string::npos ? q1 : text.find('"', q1 + 1);
      if (q2 != std::string::npos && q2 - q1 - 1 <= 128) name = text.substr(q1 + 1, q2 - q1 - 1);
      if (!ts::ValidPackageName(name)) name.clear();
    }
    it = storePackages_.emplace(key, name).first;
  }
  in.storePackage = it->second;
  return in;
}

const engine::mods::ModFolder* Browser::MatchOf(const mb::ModEntry& m) {
  if (host_.found == nullptr) return nullptr;
  const engine::mods::ModFolder* best = nullptr;
  mb::Match bestHow = mb::Match::None;
  for (const engine::mods::ModFolder& f : *host_.found) {
    if (f.texturePack) continue;
    if (const mb::Origin* o = mb::OriginOfLocal(origins_, f.manifest.id, false); o != nullptr && o->mod != m.id) continue;
    const mb::Match how = mb::MatchInstalled(m, InstalledOf(f));
    if (static_cast<int>(how) > static_cast<int>(bestHow)) {
      best = &f;
      bestHow = how;
    }
  }
  return best;
}

Browser::Standing Browser::StandingOf(const mb::ModEntry& m) {
  Standing s;
  const std::string port = engine::mods::PortVersionForMods();
  if (const mb::Origin* o = mb::OriginOfMod(origins_, m.id)) {
    bool there = false;
    if (host_.found != nullptr) {
      for (const engine::mods::ModFolder& f : *host_.found) {
        if (f.texturePack == o->pack && Lower(o->pack ? f.folderName : f.manifest.id) == Lower(o->localId)) {
          there = true;
          if (!o->pack) s.local = &f;
        }
      }
    }
    if (there) {
      s.byOrigin = true;
      s.installedVersion = s.local != nullptr ? s.local->manifest.version : o->version;
      if (const mb::FileEntry* newer = mb::NewerFile(m, *o)) {
        s.storeVersion = newer->version;
        const std::string needs = o->pack ? std::string() : mb::NeedsPortOf(m);
        if (!needs.empty() && engine::mods::CompareVersions(needs, port) > 0) {
          s.level = 2;
          s.needsPort = needs;
          s.text = Fmt(Tr("Update needs port %s"), needs.c_str());
        } else {
          s.level = 1;
          s.update = newer;
          s.text = Tr("Update available");
        }
      } else {
        s.text = Tr("Installed");
      }
      return s;
    }
  }
  const engine::mods::ModFolder* f = MatchOf(m);
  if (f == nullptr) return s;
  s.local = f;
  s.installedVersion = f->manifest.version;
  const mb::StoreStatus st = mb::Compare(m, InstalledOf(*f), port);
  s.storeVersion = st.storeVersion;
  switch (st.standing) {
  case mb::Standing::UpToDate: s.text = Tr("Installed (up to date)"); break;
  case mb::Standing::UpdateAvailable:
    s.level = 1;
    s.update = st.file;
    s.text = Tr("Update available");
    break;
  case mb::Standing::UpdateNeedsPort:
    s.level = 2;
    s.needsPort = st.needsPort;
    s.text = Fmt(Tr("Update needs port %s"), st.needsPort.c_str());
    break;
  case mb::Standing::NewerThanStore: s.text = Tr("Installed (newer than the store)"); break;
  case mb::Standing::VersionUnknown: s.text = Tr("Installed (not from the store)"); break;
  }
  return s;
}

std::vector<std::string> Browser::UpdatesFound() {
  std::vector<std::string> out;
  for (const mb::ModEntry& m : mods_) {
    if (!m.hiddenWhy.empty()) continue;
    const Standing s = StandingOf(m);
    if (s.level != 1 || s.local == nullptr) continue;
    out.push_back(Fmt("%s %s -> %s", (s.local->manifest.name.empty() ? s.local->manifest.id : s.local->manifest.name).c_str(), s.installedVersion.c_str(),
                      s.storeVersion.c_str()));
  }
  return out;
}

void Browser::OnStart(bool scripted) {
  if (host_.testRun) return;
  if (host_.thunderstoreCommunity.empty() && host_.section == 0 && host_.feedUrl.empty()) return;
  bool anyMod = false;
  if (host_.found != nullptr) {
    for (const engine::mods::ModFolder& f : *host_.found) anyMod |= !f.texturePack;
  }
  if (!anyMod) return;
  if (startCheck_ == 1) {
    Log("update check at start (the player said yes)");
    StartQuiet();
  } else if (startCheck_ == 0 && (!scripted || std::getenv("XD_LAUNCHER_ASK_MODUPDATES") != nullptr)) {
    askStart_ = true;
  }
}

void Browser::CheckNow() {
  Log("update check: the player pressed \"Check now\"");
  quietReported_ = false;
  forceNext_ = true;
  if (online_) {
    quiet_ = true;
    state_ = State::Loading;
    Job b;
    b.kind = Job::Kind::BlockList;
    Queue(b);
    return;
  }
  StartQuiet();
}

void Browser::StartQuiet() {
  if (state_ == State::Loading) return;
  quiet_ = true;
  quietReported_ = false;
  state_ = State::Loading;
  stateText_.clear();
  checking_.clear();
  Job b;
  b.kind = Job::Kind::BlockList;
  Queue(b);
}

void Browser::SetStartCheck(bool on) {
  startCheck_ = on ? 1 : 2;
  SaveStartCheck();
  Log(std::string("update check at start: ") + (on ? "yes" : "never"));
}

void Browser::DrawStartQuestion(const Ui& ui) {
  if (askStart_ && !startOpen_ && (!host_.quietMoment || host_.quietMoment())) {
    ImGui::OpenPopup("###modstartask");
    askStart_ = false;
    startOpen_ = true;
    Log("update check at start: asking");
  }
  if (!ImGui::BeginPopupModal((std::string(Tr("Mod updates")) + "###modstartask").c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    startOpen_ = false;
    return;
  }
  ui.headingText(Tr("Check for mod updates when the launcher starts?"));
  ImGui::PushTextWrapPos(ui.W(560));
  ImGui::TextUnformatted(Fmt(Tr("If you say yes, each time the launcher starts it reads the list of mods on %s once and compares it with the mods "
                                "you have, however you installed them. It only looks: when a newer version is there, the Mods page says so, and "
                                "nothing is downloaded or installed until you press \"Update\"."),
                             SiteName().c_str())
                             .c_str());
  ui.dimText(Tr("What the site sees: an ordinary request for its public mod list, with the launcher's name and version. Nothing about you or "
                "your mods is sent. You can change this any time on the Mods page."));
  ImGui::PopTextWrapPos();
  ImGui::Spacing();
  int answer = startAnswer_;
  startAnswer_ = 0;
  if (ui.primary(Tr("Yes, check at start"))) answer = 1;
  ImGui::SameLine();
  if (ImGui::Button(Tr("Not now"))) answer = 2;
  ImGui::SameLine();
  if (ImGui::Button(Tr("Never"))) answer = 3;
  if (answer == 0 && ((ui.back && ui.back()) || (ui.closeNow && ui.closeNow()))) answer = 2;
  if (answer != 0) {
    ImGui::CloseCurrentPopup();
    startOpen_ = false;
    if (answer == 2) {
      Log("update check at start: not now (asked again next start)");
    } else {
      SetStartCheck(answer == 1);
      if (answer == 1) StartQuiet();
    }
  }
  ImGui::EndPopup();
}

std::vector<Browser::Note> Browser::NotesFor(const std::string& localId, bool pack) {
  std::vector<Note> notes;
  if (!cacheLoaded_ && !online_ && !thread_.joinable()) {
    cacheLoaded_ = true;
    Job j;
    j.kind = Job::Kind::Cache;
    j.thunderstore = thunderstore_;
    j.cacheOnly = true;
    Queue(j);
  }
  const mb::Origin* o = mb::OriginOfLocal(origins_, localId, pack);
  if (o == nullptr && !pack) {
    for (const mb::ModEntry& m : mods_) {
      if (!m.hiddenWhy.empty()) continue;
      const engine::mods::ModFolder* f = MatchOf(m);
      if (f == nullptr || Lower(f->manifest.id) != Lower(localId)) continue;
      const Standing s = StandingOf(m);
      const std::string site = m.source == "thunderstore" ? std::string("Thunderstore") : host_.siteName;
      if (s.level == 1) {
        Note n{Fmt(Tr("Update on %s: version %s (you have %s)."), site.c_str(), s.storeVersion.c_str(), s.installedVersion.c_str()), 1};
        if (s.update != nullptr) n.updateMod = m.id, n.updateFile = s.update->id;
        notes.push_back(n);
      } else if (s.level == 2) {
        notes.push_back({Fmt(Tr("Version %s on %s needs Pokemon XD PC %s or newer."), s.storeVersion.c_str(), site.c_str(), s.needsPort.c_str()), 0});
      } else if (!s.text.empty()) {
        notes.push_back({Fmt(Tr("On %s: %s."), site.c_str(), s.text.c_str()), 0});
      }
      break;
    }
    return notes;
  }
  if (o == nullptr) return notes;
  const bool fromTs = o->source == "thunderstore";
  const std::string site = fromTs ? std::string("Thunderstore") : host_.siteName;
  notes.push_back({Fmt(Tr("From %s (file %s, installed %s)."), site.c_str(), o->fileName.c_str(), DateText(o->installedAt).c_str()), 0});
  const std::string* blocked = block_.FileReason(o->file);
  if (blocked == nullptr) blocked = block_.ModReason(o->mod);
  if (blocked == nullptr && fromTs) blocked = block_.PackageReason(o->key);
  if (blocked == nullptr && fromTs && !o->fileName.empty()) blocked = block_.VersionReason(o->fileName.substr(0, o->fileName.size() - (o->fileName.size() > 4 ? 4 : 0)));
  if (fromTs != thunderstore_) return notes;
  if (blocked != nullptr) {
    notes.push_back({Fmt(Tr("On the port's safety block list: %s. Switch it off and remove it."), blocked->c_str()), 2});
    return notes;
  }
  const mb::ModEntry* m = nullptr;
  for (const mb::ModEntry& e : mods_) {
    if (e.id == o->mod) m = &e;
  }
  if (m == nullptr) {
    if (!mods_.empty() && (state_ == State::Ready)) notes.push_back({Fmt(Tr("No longer on %s."), site.c_str()), 0});
    return notes;
  }
  if (!m->hiddenWhy.empty()) {
    notes.push_back({Fmt(Tr("No longer offered on %s."), site.c_str()), 0});
  } else if (const mb::FileEntry* newer = mb::NewerFile(*m, *o)) {
    Note n{Fmt(Tr("Newer on %s: %s (%s)."), site.c_str(), newer->version.empty() ? newer->name.c_str() : newer->version.c_str(),
               DateText(newer->added).c_str()),
           1};
    if (newer->Usable()) n.updateMod = m->id, n.updateFile = newer->id;
    notes.push_back(n);
  }
  return notes;
}

void Browser::OpenMod(uint64_t modId) {
  open_ = modId;
  lastOpened_ = modId;
  picture_ = 0;
  focusDetails_ = true;
  wantTab_ = true;
}

bool Browser::Busy() const {
  if (installBusy_) return true;
  if (working_ > 0) return true;
  std::lock_guard<std::mutex> lock(mutex_);
  return !jobs_.empty() || !results_.empty() || installResultReady_ || !checking_.empty() || picturesWaiting_ > 0;
}

void Browser::StartInstall(uint64_t modId, uint64_t fileId) {
  if (installBusy_ || installOpen_) return;
  const mb::ModEntry* m = Find(modId);
  if (m == nullptr) return;
  const mb::FileEntry* file = nullptr;
  for (const mb::FileEntry& f : m->files) {
    if (f.id == fileId) file = &f;
  }
  if (file == nullptr || !file->Usable()) {
    Log("install " + std::to_string(fileId) + ": not a file that can be installed");
    return;
  }
  if (installThread_.joinable()) installThread_.join();
  install_ = Install();
  install_.mod = *m;
  install_.file = *file;
  install_.work = host_.stateFolder / "tmp" / std::to_string(file->id);
  {
    const Standing st = StandingOf(*m);
    if (st.local != nullptr && !st.byOrigin && file->verdict == mb::Verdict::PortMod) {
      install_.expectId = st.local->manifest.id;
      install_.expectKey = st.local->manifest.authorKey;
      install_.expectGames = engine::mods::GameTag(st.local->manifest);
      Log("install: replaces " + st.local->manifest.id + " " + st.local->manifest.version + " in the folder " + st.local->folderName + " (installed another way)");
    }
  }
  installTitle_ = m->name;
  installOpen_ = true;
  installShown_ = false;
  resultShown_ = false;
  installAsk_ = false;
  installCancel_ = false;
  installDone_ = 0;
  installTotal_ = file->size;
  installStep_ = 0;
  if (host_.testRun) {
    InstallDone(false, Tr("This is a test run on your own files: nothing is installed."), "", "");
    return;
  }
  const std::string* blockWhy = block_.FileReason(file->id) != nullptr ? block_.FileReason(file->id) : block_.ModReason(m->id);
  if (blockWhy == nullptr && !m->key.empty()) blockWhy = block_.VersionReason(file->key) != nullptr ? block_.VersionReason(file->key) : block_.PackageReason(m->key);
  if (const std::string* why = blockWhy) {
    InstallDone(false, Fmt(Tr("Not installed: it is on the port's safety block list (%s)."), why->c_str()), "", "");
    return;
  }
  if (host_.cardRoots) install_.roots = host_.cardRoots();
  installBusy_ = true;
  Log("install: " + m->name + " file " + std::to_string(file->id) + " (" + file->name + ", " + mb::SizeText(file->size) + ")");
  installThread_ = std::thread([this] { InstallThread(); });
}

void Browser::InstallThread() {
  Install& in = install_;
  std::error_code ec;
  bool ok = false;
  std::string message, detail, localId;
  const auto finish = [&] {
    if (!in.staged) fs::remove_all(in.work, ec);
    std::lock_guard<std::mutex> lock(mutex_);
    installOk_ = ok;
    installMessage_ = message;
    installDetail_ = detail;
    installLocalId_ = localId;
    installResultReady_ = true;
    installBusy_ = false;
  };
  const mb::FileEntry& file = in.file;
  const bool pack = file.verdict == mb::Verdict::TexturePack;
  const bool thunder = in.mod.source == "thunderstore";
  if (!mb::SiteUrlAllowed(file.url, host_.allowLocal, thunder ? mb::Site::Thunderstore : mb::Site::GameBanana)) {
    message = thunder ? Tr("Not installed: the download address is not Thunderstore's.") : Tr("Not installed: the download address is not GameBanana's.");
    finish();
    return;
  }
  if (pack && host_.texturesRoot.empty()) {
    message = Tr("Not installed: this game has no place for texture packs.");
    finish();
    return;
  }
  const uint64_t expected = file.sizeUnknown ? kMaxModZip : file.size;
  if ((file.size == 0 && !file.sizeUnknown) || file.size > (pack ? kMaxPackZip : kMaxModZip)) {
    message = Fmt(Tr("Not installed: it is %s, more than the launcher downloads (%s)."), mb::SizeText(file.size).c_str(),
                  mb::SizeText(pack ? kMaxPackZip : kMaxModZip).c_str());
    finish();
    return;
  }
  fs::remove_all(in.work, ec);
  fs::create_directories(in.work, ec);
  const fs::space_info space = fs::space(in.work, ec);
  const uint64_t need = file.sizeUnknown ? (64ull << 20) : file.size * 3;
  if (!ec && space.available < need + (256ull << 20)) {
    message = Fmt(Tr("Not installed: there isn't enough free space on the disk (it needs about %s)."), mb::SizeText(need).c_str());
    finish();
    return;
  }
  const fs::path zip = in.work / "download.zip";
  eu::FetchOptions o;
  o.maxBytes = expected;
  o.userAgent = host_.userAgent;
  o.timeoutMs = 60000;
  o.httpsOnly = Lower(file.url).rfind("https://", 0) == 0;
  o.progress = [this](uint64_t done, uint64_t total) {
    installDone_ = done;
    if (total != 0) installTotal_ = total;
    return !installCancel_.load() && !stop_.load();
  };
  std::string error;
  if (!eu::FetchToFile(file.url, zip, o, error)) {
    message = error == "stopped" ? std::string(Tr("Cancelled. Nothing was installed.")) : Fmt(Tr("The download failed: %s"), error.c_str());
    finish();
    return;
  }
  installStep_ = 1;
  const uint64_t size = fs::file_size(zip, ec);
  if (ec || (!file.sizeUnknown && size != file.size) || size == 0) {
    message = thunder ? Fmt(Tr("Not installed: the download is %s but Thunderstore lists %s."), mb::SizeText(size).c_str(), mb::SizeText(file.size).c_str())
                      : Fmt(Tr("Not installed: the download is %s but GameBanana lists %s."), mb::SizeText(size).c_str(), mb::SizeText(file.size).c_str());
    finish();
    return;
  }
  if (!file.md5.empty()) {
    std::string md5;
    if (!mb::Md5File(zip, md5, error) || md5 != file.md5) {
      message = Tr("Not installed: the download's checksum doesn't match the one GameBanana lists, so it is not the file the author uploaded.");
      finish();
      return;
    }
  }
  const mu::AvResult av = mu::ScanDownload(zip, file.url);
  Log("install: virus scan: " + av.text);
  if (av.blocked) {
    message = Fmt(Tr("Not installed: the system's virus scanner refused it (%s)."), av.text.c_str());
    finish();
    return;
  }
  if (installCancel_) {
    message = Tr("Cancelled. Nothing was installed.");
    finish();
    return;
  }
  installStep_ = 2;
  if (pack) {
    engine::hdtex::PackInstallRequest r;
    r.zip = zip;
    r.zipName = SafeName(in.mod.name) + ".zip";
    r.texturesRoot = host_.texturesRoot;
    r.workFolder = host_.stateFolder / "pack_import";
    r.progress = [this](size_t, size_t, uint64_t bytesDone, uint64_t bytes) {
      installDone_ = bytesDone;
      installTotal_ = bytes;
    };
    r.stop = [this] { return installCancel_.load() || stop_.load(); };
    const engine::hdtex::PackInstallResult res = engine::hdtex::InstallPackZip(r);
    if (!res.ok) {
      message = res.cancelled ? std::string(Tr("Cancelled. Nothing was installed.")) : Fmt(Tr("Not installed: %s"), res.error.c_str());
      finish();
      return;
    }
    ok = true;
    localId = res.name;
    message = Fmt(res.replaced ? Tr("Replaced the texture pack \"%s\" (%llu pictures).")
                               : Tr("Added the texture pack \"%s\" (%llu pictures). It is in your mods, switched on."),
                  res.name.c_str(), static_cast<unsigned long long>(res.pictures));
    finish();
    return;
  }
  std::vector<uint8_t> bytes;
  if (!mc::ReadFileBytes(zip, bytes, kMaxModZip + 1)) {
    message = Tr("Not installed: the download couldn't be read back.");
    finish();
    return;
  }
  mc::Options check;
  check.rules = host_.rules;
  check.modsFolder = host_.modsFolder;
  mc::Report report;
  const bool passed = mc::CheckAndExtractArchive(bytes, in.work / "mod", check, mc::SafetyLimits(), report);
  bytes.clear();
  bytes.shrink_to_fit();
  fs::remove(zip, ec);
  Log(std::string("install: safety scan and checker: ") + (passed ? "passed" : "REFUSED") + "\n" + report.Format());
  if (!passed || !report.manifestOk) {
    message = passed ? std::string(Tr("Not installed: it has no usable mod.json.")) : std::string(Tr("Not installed: the safety scan or the checker found problems in it."));
    detail = report.Format();
    finish();
    return;
  }
  in.id = report.manifest.id;
  in.version = report.manifest.version;
  in.makes = report.manifest.make.Present();
  if (!in.expectId.empty()) {
    const std::string newGames = engine::mods::GameTag(report.manifest);
    std::string why;
    if (Lower(in.id) != Lower(in.expectId)) {
      Log("install: the download is " + in.id + ", not " + in.expectId + " (names alike): added as a mod of its own, " + in.expectId + " untouched");
      in.note = Fmt(Tr("It is not your \"%s\" (only their names are alike): that one was left as it is."), in.expectId.c_str());
      in.expectId.clear();
    } else if (!in.expectKey.empty() && report.manifest.authorKey != in.expectKey) {
      why = Tr("Not installed: this version is signed by another author than the one you have, so it may not be from the same author. Nothing was changed.");
    } else if (!in.expectGames.empty() && !newGames.empty() &&
               ((in.expectGames.find("XD") != std::string::npos && newGames.find("XD") == std::string::npos) ||
                (in.expectGames.find("XG") != std::string::npos && newGames.find("XG") == std::string::npos))) {
      why = Fmt(Tr("Not installed: this version is made for %s, the one you have for %s. Nothing was changed."), newGames.c_str(), in.expectGames.c_str());
    }
    if (!why.empty()) {
      message = why;
      finish();
      return;
    }
  }
  if (thunder && !file.version.empty() && file.version != report.manifest.version) {
    Log("install: Thunderstore lists version " + file.version + " but mod.json says " + report.manifest.version + " (the mod's own is used)");
  }
  in.name = report.manifest.name.empty() ? report.manifest.id : report.manifest.name;
  in.authorKey = report.manifest.authorKey;
  in.stagedRoot = in.work;
  in.stagedFolder = report.folder.empty() ? in.work / "mod" : report.folder;
  if (host_.found != nullptr) {
    for (const engine::mods::ModFolder& f : *host_.found) {
      if (!f.texturePack && Lower(f.manifest.id) == Lower(in.id)) in.existingFolder = f.folder;
    }
  }
  const mu::Folders folders{host_.modsFolder, host_.updatesFolder};
  const std::string pinned = mu::LoadKeys(folders).Pinned(in.id);
  if (!pinned.empty() && in.authorKey != pinned) {
    message = Tr("Not installed: the mod's signing key is not the one kept for it, so it may not be from the same author.");
    finish();
    return;
  }
  if (!in.existingFolder.empty()) {
    const mu::Change change = mu::Analyse(in.existingFolder, in.stagedFolder);
    if (change.worldChanged || change.addedRowsBreak) {
      std::vector<std::string> users;
      for (const mu::Playthrough& p : mu::PlaythroughsUsing(in.roots, in.id)) users.push_back(p.save + ": " + p.label + " (" + p.version + ")");
      in.changes = change.reasons;
      if (!users.empty()) {
        in.users = users;
        in.staged = true;
        std::lock_guard<std::mutex> lock(mutex_);
        installAsk_ = true;
        installResultReady_ = true;
        installBusy_ = false;
        return;
      }
    }
  }
  ok = FinishModInstall(in, message);
  localId = in.id;
  finish();
}

bool Browser::FinishModInstall(Install& in, std::string& message) {
  mu::Staged staged;
  staged.ok = true;
  staged.root = in.stagedRoot;
  staged.folder = in.stagedFolder;
  const mu::Folders folders{host_.modsFolder, host_.updatesFolder};
  const std::string pin = mu::LoadKeys(folders).Pinned(in.id).empty() ? in.authorKey : std::string();
  const mu::InstallResult r = mu::Install(folders, staged, in.id, in.existingFolder, pin);
  in.staged = false;
  if (!r.ok) {
    message = Fmt(Tr("Not installed: %s"), r.error.c_str());
    return false;
  }
  message = r.replaced ? Fmt(Tr("Updated %s to version %s. The old version is kept: \"Roll back\" in your mods puts it back."), in.name.c_str(), in.version.c_str())
                       : Fmt(Tr("Added %s %s. It is switched off: tick it in your mods to use it."), in.name.c_str(), in.version.c_str());
  if (!in.note.empty()) message += " " + in.note;
  if (r.keptMade) message += std::string(" ") + Tr("What your PC made for it (from your discs) was kept; it is made again by itself if the new version needs that.");
  Log("install: " + in.id + " " + in.version + " in " + r.modFolder.string() + (r.replaced ? " (the old version kept for Roll back)" : "") +
      (r.keptMade ? " (made/ kept)" : ""));
  return true;
}

void Browser::InstallDone(bool ok, const std::string& message, const std::string& detail, const std::string& localId) {
  resultOk_ = ok;
  resultMessage_ = message;
  resultDetail_ = detail;
  resultFile_.clear();
  wrappedWidth_ = -1;
  resultSized_ = false;
  if (!detail.empty() && !host_.testRun) {
    std::error_code ec;
    fs::path folder = host_.logsFolder.empty() ? host_.stateFolder.parent_path() / "logs" : host_.logsFolder;
    fs::create_directories(folder, ec);
    char stamp[32] = {};
    const std::time_t now = std::time(nullptr);
    std::tm tmv{};
#if defined(_WIN32)
    localtime_s(&tmv, &now);
#else
    localtime_r(&now, &tmv);
#endif
    std::strftime(stamp, sizeof stamp, "%Y%m%d_%H%M%S", &tmv);
    const fs::path file = folder / (std::string("mod_check_") + SafeName(installTitle_) + "_" + stamp + ".txt");
    std::ofstream out(file, std::ios::binary);
    if (out) {
      out << installTitle_ << "\n" << message << "\n\n" << detail << "\n";
      out.close();
      if (out) {
        const std::u8string u8 = file.u8string();
        resultFile_.assign(reinterpret_cast<const char*>(u8.data()), u8.size());
        Log("install: the check report is saved in " + resultFile_);
      }
    }
  }
  resultShown_ = true;
  installOpen_ = true;
  Log(std::string("install: ") + (ok ? "done: " : "NOT installed: ") + message);
  if (ok && !localId.empty()) {
    mb::Origin o;
    o.localId = localId;
    o.source = install_.mod.source;
    o.key = install_.mod.key;
    o.pack = install_.file.verdict == mb::Verdict::TexturePack;
    o.mod = install_.mod.id;
    o.file = install_.file.id;
    o.md5 = install_.file.md5;
    o.fileName = install_.file.name;
    o.version = install_.file.version.empty() ? install_.mod.version : install_.file.version;
    o.name = install_.mod.name;
    o.fileAdded = install_.file.added;
    o.installedAt = Now();
    mb::PutOrigin(origins_, o);
    if (!host_.testRun) mb::SaveOrigins(host_.stateFolder / "installed.json", origins_);
  }
  if (ok && host_.reload) host_.reload();
  if (ok && !localId.empty() && install_.makes && host_.installedMakes) host_.installedMakes(localId);
}

void Browser::Disclaimer(const Ui& ui) {
  if (thunderstore_) {
    ui.dimText(Tr("Mods on this page are uploaded by their authors to Thunderstore (thunderstore.io), a website the port's makers don't run. "
                  "Thunderstore's rules apply, and it handles reports and copyright notices (the \"Report\" link on the mod's page there). "
                  "The launcher checks every download for programs and for files the port can't use, but no check can prove a mod is "
                  "harmless: install mods from people you trust. Mods never include the game: you always need your own disc."));
    return;
  }
  ui.dimText(Fmt(Tr("Mods on this page are made and uploaded by other players to %s (gamebanana.com), a website the port's makers don't run. "
                    "We don't make, check, host or approve them; GameBanana's rules apply, and it handles reports and copyright notices (the "
                    "\"Report\" link on the mod's page there). The launcher checks every download for programs and for files the port can't "
                    "use, but no check can prove a mod is harmless: install mods from people you trust. Mods never include the game: you "
                    "always need your own disc."),
                 host_.siteName.c_str()));
}

void Browser::DrawAsk(const Ui& ui) {
  if (!ui.beginCard("##browseask")) {
    ui.endCard();
    return;
  }
  ui.headingText(Fmt(Tr("Mods for the PC port, from %s"), SiteName().c_str()).c_str());
  ImGui::Spacing();
  ImGui::PushTextWrapPos(0);
  ImGui::TextUnformatted(thunderstore_ ? Tr("This page reads Thunderstore: the list of mods in the Pokemon XD PC Port community, their pictures, and the "
                                            "files you choose to install. It also reads the port's own update information (on GitHub) for a short safety list.")
                                       : Fmt(Tr("This page reads %s: the list of mods in the Pokemon XD PC Port section, their pictures, and the files you "
                                                "choose to install. It also reads the port's own update information (on GitHub) for a short safety list."),
                                             host_.siteName.c_str())
                                             .c_str());
  ImGui::PopTextWrapPos();
  ui.dimText(Tr("Those sites see your computer's internet address and that this launcher is asking. Nothing else is sent: no account, no "
                "name, no list of your mods or your saves. Nothing goes online until you press one of the buttons below."));
  ImGui::Spacing();
  if (ui.primary(Tr("Show the mods"))) GoOnline(false);
  ImGui::SameLine();
  if (ImGui::Button(Tr("Show them, and don't ask again"))) GoOnline(true);
  ImGui::Spacing();
  Disclaimer(ui);
  ui.endCard();
}

void Browser::DrawKindChips(const Ui& ui, uint32_t kinds) {
  bool first = true;
  for (uint32_t b = 1; b <= mb::kOtherMod; b <<= 1) {
    if ((kinds & b) == 0) continue;
    if (!first) ImGui::SameLine(0, 6 * ui.scale);
    first = false;
    const char* name = Tr(mb::KindName(b));
    const ImVec2 size = ImGui::CalcTextSize(name);
    const ImVec2 pad(7 * ui.scale, 2 * ui.scale);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + size.x + pad.x * 2, p.y + size.y + pad.y * 2), U32(ui.accent, 0.18f), 4 * ui.scale);
    dl->AddText(ImVec2(p.x + pad.x, p.y + pad.y), U32(ui.text, 0.9f), name);
    ImGui::Dummy(ImVec2(size.x + pad.x * 2, size.y + pad.y * 2));
  }
}

void Browser::DrawPicture(const Ui& ui, const std::string& url, bool rated, bool revealed, ImVec2 size) {
  const ImVec2 p = ImGui::GetCursorScreenPos();
  ImDrawList* dl = ImGui::GetWindowDrawList();
  const float r = 6 * ui.scale;
  dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), U32(ui.panel), r);
  const auto centered = [&](const char* text, const ImVec4& col) {
    const ImVec2 t = ImGui::CalcTextSize(text, nullptr, false, size.x - 12 * ui.scale);
    ImGui::SetCursorScreenPos(ImVec2(p.x + (size.x - std::min(t.x, size.x - 12 * ui.scale)) / 2, p.y + (size.y - t.y) / 2));
    ImGui::PushStyleColor(ImGuiCol_Text, col);
    ImGui::PushTextWrapPos(p.x + size.x - 6 * ui.scale);
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
  };
  if (rated && !revealed) {
    dl->AddRect(p, ImVec2(p.x + size.x, p.y + size.y), U32(ui.warn, 0.6f), r, 0, 1.5f * ui.scale);
    centered(Tr("Rated"), ui.warn);
  } else if (!url.empty()) {
    RequestPicture(url);
    const Pic& pic = pics_[url];
    if (pic.tex != nullptr && pic.w > 0 && pic.h > 0) {
      const float k = std::min(size.x / pic.w, size.y / pic.h);
      const ImVec2 s(pic.w * k, pic.h * k);
      const ImVec2 a(p.x + (size.x - s.x) / 2, p.y + (size.y - s.y) / 2);
      dl->AddImageRounded(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(pic.tex)), a, ImVec2(a.x + s.x, a.y + s.y), ImVec2(0, 0), ImVec2(1, 1),
                          IM_COL32_WHITE, r);
    } else {
      centered(pic.failed ? Tr("No picture") : "...", ui.faint);
    }
  } else {
    centered(Tr("No picture"), ui.faint);
  }
  ImGui::SetCursorScreenPos(p);
  ImGui::Dummy(size);
}

void Browser::DrawToolbar(const Ui& ui) {
  const auto next = [](float width) {
    const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + width <= right) ImGui::SameLine();
  };
  const auto buttonW = [](const char* label) { return ImGui::CalcTextSize(label, nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2; };
  if (!CommunityNow().empty() && section_ != 0) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(Tr("Source"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150 * ui.scale);
    if (ImGui::BeginCombo("##browsesource", thunderstore_ ? "Thunderstore" : host_.siteName.c_str())) {
      if (ImGui::Selectable("Thunderstore", thunderstore_)) ChooseSource(true);
      if (ImGui::Selectable(host_.siteName.c_str(), !thunderstore_)) ChooseSource(false);
      ImGui::EndCombo();
    }
    ImGui::SameLine();
  }
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted(Tr("Search"));
  ImGui::SameLine();
  ImGui::SetNextItemWidth(220 * ui.scale);
  ui.inputText("##browsesearch", &search_);
  next(150 * ui.scale);
  ImGui::SetNextItemWidth(150 * ui.scale);
  if (ImGui::BeginCombo("##browsekind", Tr(kKindNames[kind_]))) {
    for (int i = 0; i < static_cast<int>(std::size(kKindNames)); i++) {
      if (ImGui::Selectable(Tr(kKindNames[i]), i == kind_)) kind_ = i;
    }
    ImGui::EndCombo();
  }
  next(170 * ui.scale);
  ImGui::SetNextItemWidth(170 * ui.scale);
  if (ImGui::BeginCombo("##browsesort", Tr(kSortNames[sort_]))) {
    for (int i = 0; i < static_cast<int>(std::size(kSortNames)); i++) {
      if (ImGui::Selectable(Tr(kSortNames[i]), i == sort_)) sort_ = i;
    }
    ImGui::EndCombo();
  }
  next(buttonW(Tr("Look again")));
  const bool loading = state_ == State::Loading;
  if (loading) ImGui::BeginDisabled();
  if (ImGui::Button(Tr("Look again"))) {
    state_ = State::Loading;
    checking_.clear();
    forceNext_ = true;
    Job j;
    j.kind = Job::Kind::BlockList;
    Queue(j);
  }
  if (loading) ImGui::EndDisabled();
  const std::string open = Fmt(Tr("Open %s"), SiteName().c_str());
  next(buttonW(open.c_str()));
  if (ImGui::Button(open.c_str()) && host_.openUrl) {
    if (thunderstore_) host_.openUrl(!CommunityNow().empty() ? "https://thunderstore.io/c/" + CommunityNow() + "/" : std::string("https://thunderstore.io"));
    else host_.openUrl(section_ != 0 ? "https://gamebanana.com/games/" + std::to_string(section_) : std::string("https://gamebanana.com"));
  }
  size_t listed = 0, waiting = 0;
  for (const mb::ModEntry& m : mods_) {
    listed += m.listed;
    waiting += !m.judged && m.hiddenWhy.empty();
  }
  std::string line;
  ImVec4 col = ui.dim;
  if (state_ == State::Loading) {
    line = Fmt(Tr("Reading the list from %s..."), SiteName().c_str());
  } else if (state_ == State::Offline) {
    col = ui.warn;
    line = Fmt(Tr("Can't reach %s (%s). This is the list from %s; installing needs the internet."), SiteName().c_str(), stateText_.c_str(),
               AgoText(listTime_).c_str());
  } else {
    const size_t shown = mb::Filter(mods_, search_, kKindChoices[std::clamp(kind_, 0, static_cast<int>(std::size(kKindChoices)) - 1)], mb::Sort::Name).size();
    line = shown == listed ? Fmt(Tr("%d mods for the PC port. List from %s."), static_cast<int>(listed), AgoText(listTime_).c_str())
                           : Fmt(Tr("%d of %d mods for the PC port shown. List from %s."), static_cast<int>(shown), static_cast<int>(listed),
                                 AgoText(listTime_).c_str());
    if (waiting > 0) line += " " + Fmt(Tr("Checking %d more..."), static_cast<int>(waiting));
  }
  ImGui::PushStyleColor(ImGuiCol_Text, col);
  ImGui::TextWrapped("%s", line.c_str());
  ImGui::PopStyleColor();
}

void Browser::DrawRow(const Ui& ui, mb::ModEntry& m, float width) {
  ImGui::PushID(static_cast<int>(m.id));
  const float h = 104 * ui.scale, pad = 10 * ui.scale;
  const ImVec2 p = ImGui::GetCursorScreenPos();
  const bool clicked = ImGui::InvisibleButton("##row", ImVec2(width, h), ImGuiButtonFlags_EnableNav);
  const bool hot = ui.hot ? ui.hot() : ImGui::IsItemHovered();
  if (focusList_ && open_ == 0 && m.id == lastOpened_) {
    ImGui::SetKeyboardFocusHere(-1);
    ImGui::SetScrollHereY(0.4f);
    focusList_ = false;
  }
  ImDrawList* dl = ImGui::GetWindowDrawList();
  dl->AddRectFilled(p, ImVec2(p.x + width, p.y + h), U32(hot ? ui.panelHigh : ui.panel), 8 * ui.scale);
  dl->AddRect(p, ImVec2(p.x + width, p.y + h), U32(hot ? ui.accent : ui.line, hot ? 0.9f : 1.0f), 8 * ui.scale, 0, 1.0f * ui.scale);
  const ImVec2 picSize((ui.narrow ? 96 : 150) * ui.scale, h - 2 * pad);
  ImGui::SetCursorScreenPos(ImVec2(p.x + pad, p.y + pad));
  DrawPicture(ui, m.pictures.empty() ? std::string() : m.pictures.front().small, m.rated, Revealed(m), picSize);
  const float x = p.x + pad * 2 + picSize.x;
  int level = 0;
  const std::string status = StatusOf(m, level, nullptr);
  const float statusW = status.empty() ? 0 : ImGui::CalcTextSize(status.c_str()).x + 16 * ui.scale;
  const float right = p.x + width - pad - statusW;
  float y = p.y + pad;
  ImGui::PushFont(ui.bold != nullptr ? ui.bold : ImGui::GetFont());
  ImGui::RenderTextEllipsis(dl, ImVec2(x, y), ImVec2(right, y + ImGui::GetTextLineHeight()), right, right, m.name.c_str(), nullptr, nullptr);
  y += ImGui::GetTextLineHeight() + 2 * ui.scale;
  ImGui::PopFont();
  std::string by = Fmt(Tr("by %s"), m.author.c_str());
  if (!m.version.empty()) by += "  \xC2\xB7  " + Fmt(Tr("version %s"), m.version.c_str());
  by += "  \xC2\xB7  " + Fmt(Tr("updated %s"), AgoText(m.modified).c_str());
  ImGui::PushStyleColor(ImGuiCol_Text, ui.dim);
  ImGui::RenderTextEllipsis(dl, ImVec2(x, y), ImVec2(p.x + width - pad, y + ImGui::GetTextLineHeight()), p.x + width - pad, p.x + width - pad, by.c_str(),
                            nullptr, nullptr);
  ImGui::PopStyleColor();
  y += ImGui::GetTextLineHeight() + 2 * ui.scale;
  std::string summary = m.summary;
  ImVec4 sumCol = ui.text;
  if (m.rated && !Revealed(m)) {
    std::string labels;
    for (const std::string& l : m.ratings) labels += (labels.empty() ? "" : ", ") + l;
    summary = labels.empty() ? std::string(Tr("Content rating on GameBanana. Shown after a warning: choose it to see it."))
                             : Fmt(Tr("Content rating: %s. Shown after a warning: choose it to see it."), labels.c_str());
    sumCol = ui.warn;
  } else if (summary.empty()) {
    summary = m.category;
  }
  ImGui::PushStyleColor(ImGuiCol_Text, sumCol);
  ImGui::RenderTextEllipsis(dl, ImVec2(x, y), ImVec2(p.x + width - pad, y + ImGui::GetTextLineHeight()), p.x + width - pad, p.x + width - pad,
                            summary.c_str(), nullptr, nullptr);
  ImGui::PopStyleColor();
  y += ImGui::GetTextLineHeight() + 6 * ui.scale;
  ImGui::SetCursorScreenPos(ImVec2(x, y));
  DrawKindChips(ui, m.kinds);
  std::string stats = Fmt(Tr("%s downloads"), Count(m.downloads).c_str()) + "  \xC2\xB7  " + Fmt(Tr("%s likes"), Count(m.likes).c_str());
  ImGui::SameLine(0, 12 * ui.scale);
  ImGui::PushStyleColor(ImGuiCol_Text, ui.faint);
  ImGui::TextUnformatted(stats.c_str());
  ImGui::PopStyleColor();
  if (!status.empty()) {
    const ImVec2 s = ImGui::CalcTextSize(status.c_str());
    const ImVec2 a(p.x + width - pad - s.x - 12 * ui.scale, p.y + pad);
    const ImVec4 c = level == 1 ? ui.accent : level == 2 ? ui.warn : ui.good;
    dl->AddRectFilled(a, ImVec2(a.x + s.x + 12 * ui.scale, a.y + s.y + 6 * ui.scale), U32(c, 0.2f), 4 * ui.scale);
    dl->AddText(ImVec2(a.x + 6 * ui.scale, a.y + 3 * ui.scale), U32(c), status.c_str());
  }
  ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h));
  ImGui::Dummy(ImVec2(width, 8 * ui.scale));
  if (clicked) {
    if (m.rated && !Revealed(m)) {
      AskReveal(m.id, true);
    } else {
      OpenMod(m.id);
      wantTab_ = false;
    }
  }
  ImGui::PopID();
}

void Browser::DrawList(const Ui& ui) {
  const mb::Sort sort = kSorts[std::clamp(sort_, 0, static_cast<int>(std::size(kSorts)) - 1)];
  const std::vector<size_t> shown = mb::Filter(mods_, search_, kKindChoices[std::clamp(kind_, 0, static_cast<int>(std::size(kKindChoices)) - 1)], sort);
  ImGui::BeginChild("##browselist", ImVec2(0, 0), ImGuiChildFlags_NavFlattened);
  const float width = ImGui::GetContentRegionAvail().x;
  if (shown.empty()) {
    ImGui::Spacing();
    size_t listed = 0, waiting = 0;
    for (const mb::ModEntry& m : mods_) {
      listed += m.listed;
      waiting += !m.judged && m.hiddenWhy.empty();
    }
    if (state_ == State::Loading || (listed == 0 && waiting > 0)) ui.dimText(Tr("Looking at the mods..."));
    else if (listed == 0) ui.dimText(Fmt(Tr("No mods for the PC port on %s yet."), SiteName().c_str()));
    else ui.dimText(Tr("No mod matches the search and the kind chosen."));
  }
  for (size_t i : shown) DrawRow(ui, mods_[i], width);
  ImGui::Spacing();
  Disclaimer(ui);
  ImGui::EndChild();
}

void Browser::DrawFiles(const Ui& ui, mb::ModEntry& m) {
  ui.headingText(Tr("Files"));
  const mb::Origin* origin = mb::OriginOfMod(origins_, m.id);
  const Standing standing = StandingOf(m);
  const int level = standing.level;
  const mb::FileEntry* update = standing.update;
  const std::string& status = standing.text;
  bool any = false;
  for (const mb::FileEntry& f : m.files) {
    if (f.archived) continue;
    any = true;
    ImGui::PushID(static_cast<int>(f.id));
    ui.beginCard("##file");
    ImGui::PushFont(ui.bold != nullptr ? ui.bold : ImGui::GetFont());
    ImGui::TextUnformatted(f.name.c_str());
    ImGui::PopFont();
    ImGui::SameLine();
    std::string meta = mb::SizeText(f.size) + "  \xC2\xB7  " + Fmt(Tr("added %s"), AgoText(f.added).c_str());
    if (!f.version.empty()) meta += "  \xC2\xB7  " + Fmt(Tr("version %s"), f.version.c_str());
    ImGui::TextColored(ui.dim, "%s", meta.c_str());
    if (!f.description.empty()) ui.dimText(f.description);
    if (f.Usable()) {
      std::string what = f.verdict == mb::Verdict::TexturePack ? std::string(Tr("Texture pack")) : Fmt(Tr("Port mod: %s"), KindsTr(f.kinds).c_str());
      if (f.pictures > 0) what += "  \xC2\xB7  " + Fmt(Tr("%s pictures"), Count(f.pictures).c_str());
      ImGui::TextColored(ui.good, "%s", what.c_str());
      const bool installed = (origin != nullptr && standing.byOrigin && origin->file == f.id && level == 0 && !status.empty()) ||
                             (!standing.byOrigin && standing.local != nullptr && f.verdict == mb::Verdict::PortMod && !f.version.empty() &&
                              engine::mods::CompareVersions(f.version, standing.installedVersion) == 0);
      const bool isUpdate = update != nullptr && update->id == f.id;
      const bool busy = installBusy_ || installOpen_;
      if (installed) {
        ImGui::TextColored(ui.good, "%s", Tr("Installed"));
      } else {
        if (busy) ImGui::BeginDisabled();
        const bool press = isUpdate ? ui.primary(Tr("Update")) : (status.empty() ? ui.primary(Tr("Install")) : ImGui::Button(Tr("Install this file")));
        if (busy) ImGui::EndDisabled();
        if (press) StartInstall(m.id, f.id);
        ImGui::SameLine();
        ui.dimText(f.verdict == mb::Verdict::TexturePack ? Tr("Added switched on, like texture packs you add yourself.")
                                                         : Tr("Checked like \"Add a mod (.zip)\", then added switched off."));
      }
    } else {
      const ImVec4 c = f.verdict == mb::Verdict::Unsafe ? ui.bad : ui.warn;
      ImGui::PushStyleColor(ImGuiCol_Text, c);
      std::string why = f.verdict == mb::Verdict::Unknown ? std::string(Tr("Not checked yet.")) : std::string(Tr(f.why.c_str()));
      if (!f.blockReason.empty()) why += " " + f.blockReason;
      ImGui::TextWrapped("%s %s", Tr("Not offered:"), why.c_str());
      ImGui::PopStyleColor();
    }
    ui.endCard();
    ImGui::PopID();
  }
  if (!any) ui.dimText(Tr("This mod has no files."));
}

void Browser::DrawDetails(const Ui& ui, mb::ModEntry& m) {
  if (ImGui::Button(Tr("< Back to the list")) || (ui.back && ui.back() && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId))) {
    open_ = 0;
    focusList_ = true;
    return;
  }
  if (focusDetails_) {
    ImGui::SetItemDefaultFocus();
    ImGui::SetKeyboardFocusHere(-1);
    focusDetails_ = false;
  }
  ImGui::SameLine();
  if (ImGui::Button(Fmt(Tr("Open on %s"), SiteName().c_str()).c_str()) && host_.openUrl) {
    host_.openUrl(!m.pageUrl.empty() ? m.pageUrl : thunderstore_ ? std::string("https://thunderstore.io") : "https://gamebanana.com/mods/" + std::to_string(m.id));
  }
  ImGui::BeginChild("##browsedetails", ImVec2(0, 0), ImGuiChildFlags_NavFlattened);
  const float picW = ui.narrow ? ImGui::GetContentRegionAvail().x : std::min(420 * ui.scale, ImGui::GetContentRegionAvail().x * 0.48f), picH = picW * 0.62f;
  const ImVec2 top = ImGui::GetCursorScreenPos();
  const int count = static_cast<int>(m.pictures.size());
  picture_ = count == 0 ? 0 : std::clamp(picture_, 0, count - 1);
  DrawPicture(ui, count == 0 ? std::string() : m.pictures[static_cast<size_t>(picture_)].large, m.rated, Revealed(m), ImVec2(picW, picH));
  if (count > 1) {
    if (ImGui::ArrowButton("##picprev", ImGuiDir_Left)) picture_ = (picture_ + count - 1) % count;
    ImGui::SameLine();
    ImGui::Text("%d / %d", picture_ + 1, count);
    ImGui::SameLine();
    if (ImGui::ArrowButton("##picnext", ImGuiDir_Right)) picture_ = (picture_ + 1) % count;
    for (int i = 0; i < count; i++) RequestPicture(Revealed(m) ? m.pictures[static_cast<size_t>(i)].large : std::string());
  }
  const float bottomLeft = ImGui::GetCursorScreenPos().y;
  if (ui.narrow) ImGui::SetCursorScreenPos(ImVec2(top.x, bottomLeft + 8 * ui.scale));
  else ImGui::SetCursorScreenPos(ImVec2(top.x + picW + 18 * ui.scale, top.y));
  ImGui::BeginGroup();
  ImGui::PushTextWrapPos(ImGui::GetContentRegionMax().x);
  ImGui::PushFont(ui.title != nullptr ? ui.title : ImGui::GetFont());
  ImGui::TextWrapped("%s", m.name.c_str());
  ImGui::PopFont();
  ImGui::TextColored(ui.dim, "%s", Fmt(Tr("by %s"), m.author.c_str()).c_str());
  ImGui::Spacing();
  if (!m.version.empty()) ImGui::Text("%s", Fmt(Tr("Version %s"), m.version.c_str()).c_str());
  ImGui::Text("%s", Fmt(Tr("Added %s, updated %s"), DateText(m.added).c_str(), AgoText(m.modified).c_str()).c_str());
  ImGui::Text("%s", (Fmt(Tr("%s downloads"), Count(m.downloads).c_str()) + "  \xC2\xB7  " + Fmt(Tr("%s likes"), Count(m.likes).c_str()) +
                     (thunderstore_ ? std::string() : "  \xC2\xB7  " + Fmt(Tr("%s views"), Count(m.views).c_str())))
                        .c_str());
  if (!m.category.empty()) ImGui::TextColored(ui.dim, "%s", Fmt(Tr("Category: %s"), m.category.c_str()).c_str());
  DrawKindChips(ui, m.kinds);
  if (m.rated) {
    std::string labels;
    for (const std::string& l : m.ratings) labels += (labels.empty() ? "" : ", ") + l;
    ImGui::TextColored(ui.warn, "%s", Fmt(Tr("Content rating: %s"), labels.empty() ? "?" : labels.c_str()).c_str());
  }
  const Standing standing = StandingOf(m);
  if (!standing.text.empty()) ImGui::TextColored(standing.level == 1 ? ui.accent : standing.level == 2 ? ui.warn : ui.good, "%s", standing.text.c_str());
  if (standing.local != nullptr && !standing.byOrigin) {
    ui.dimText(Fmt(Tr("You have version %s, installed another way (folder \"%s\"). \"Update\" replaces it in that folder; the old version is kept for "
                      "\"Roll back\", and what your PC made for it stays."),
                   standing.installedVersion.empty() ? "?" : standing.installedVersion.c_str(), standing.local->folderName.c_str()));
  }
  {
    const std::string need = mb::NeedsPortOf(m);
    const std::string why = engine::mods::NeedsPortRefusal(need, engine::mods::PortVersionForMods());
    if (!why.empty()) ImGui::TextColored(ui.warn, "%s", (why + " " + Tr("Installing it would be refused here.")).c_str());
  }
  if (!m.summary.empty()) {
    ImGui::Spacing();
    ImGui::TextWrapped("%s", m.summary.c_str());
  }
  ImGui::PopTextWrapPos();
  ImGui::EndGroup();
  ImGui::SetCursorScreenPos(ImVec2(top.x, std::max(bottomLeft, ImGui::GetItemRectMax().y) + 12 * ui.scale));
  if (!m.judged && m.hiddenWhy.empty()) ui.dimText(Tr("Still being checked..."));
  DrawFiles(ui, m);
  ImGui::Spacing();
  if (!m.text.empty()) {
    ui.headingText(Tr("About this mod"));
    ImGui::PushTextWrapPos(0);
    ImGui::TextUnformatted(m.text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
  }
  if (!m.credits.empty()) {
    ui.headingText(Tr("Credits"));
    for (const std::string& c : m.credits) ImGui::TextWrapped("%s", c.c_str());
    ImGui::Spacing();
  }
  if (!m.allowYes.empty() || !m.allowAsk.empty() || !m.allowNo.empty() || !m.license.empty()) {
    ui.headingText(Tr("What the author allows"));
    for (const std::string& s : m.allowYes) ImGui::TextColored(ui.good, "%s  %s", Tr("Yes:"), s.c_str());
    for (const std::string& s : m.allowAsk) ImGui::TextColored(ui.warn, "%s  %s", Tr("Ask first:"), s.c_str());
    for (const std::string& s : m.allowNo) ImGui::TextColored(ui.bad, "%s  %s", Tr("No:"), s.c_str());
    if (!m.license.empty()) ui.dimText(m.license);
    ImGui::Spacing();
  }
  Disclaimer(ui);
  ImGui::EndChild();
}

void Browser::Draw(const Ui& ui) {
  if (!online_) {
    if (always_) {
      GoOnline(false);
    } else {
      DrawAsk(ui);
      return;
    }
  }
  if (state_ == State::NoSection) {
    if (ui.beginCard("##browsenosection")) {
      if (thunderstore_) {
        ui.headingText(Tr("The PC port's community isn't open on Thunderstore yet"));
        ui.dimText(Tr("The list on this page comes from the Pokemon XD PC Port community on Thunderstore. It isn't open yet: when it is, this page "
                      "shows its mods (a launcher update or the port's update information tells it where). Until then, mods can be added with "
                      "\"Add a mod (.zip)...\" on the Installed tab."));
      } else {
        ui.headingText(Tr("The PC port's section isn't open yet"));
        ui.dimText(Fmt(Tr("The list on this page comes from the Pokemon XD PC Port section on %s. It isn't there yet: when it is, this page shows "
                          "its mods (a launcher update or the port's update information tells it where). Until then, mods can be added with "
                          "\"Add a mod (.zip)...\" on the Installed tab."),
                       host_.siteName.c_str()));
      }
    }
    ui.endCard();
    return;
  }
  if (state_ == State::Failed) {
    ImGui::PushStyleColor(ImGuiCol_Text, ui.bad);
    ImGui::TextWrapped("%s", Fmt(Tr("Can't reach %s: %s."), SiteName().c_str(), stateText_.c_str()).c_str());
    ImGui::PopStyleColor();
    if (ImGui::Button(Tr("Try again"))) GoOnline(false);
    return;
  }
  if (open_ != 0) {
    if (mb::ModEntry* m = Find(open_)) {
      if (m->rated && !Revealed(*m)) {
        AskReveal(m->id, true);
        open_ = 0;
      } else {
        DrawDetails(ui, *m);
        return;
      }
    } else {
      open_ = 0;
    }
  }
  DrawToolbar(ui);
  ImGui::Spacing();
  DrawList(ui);
}

void Browser::AskReveal(uint64_t modId, bool openAfter) {
  askReveal_ = modId;
  revealOpens_ = openAfter;
}

void Browser::DrawWindows(const Ui& ui) {
  DrawStartQuestion(ui);
  if (askReveal_ != 0 && !ImGui::IsPopupOpen("###browsereveal")) ImGui::OpenPopup("###browsereveal");
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  if (ImGui::BeginPopupModal((std::string(Tr("This mod has a content rating")) + "###browsereveal").c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    const mb::ModEntry* m = Find(askReveal_);
    std::string labels;
    if (m != nullptr) {
      for (const std::string& l : m->ratings) labels += (labels.empty() ? "" : ", ") + l;
    }
    ImGui::PushTextWrapPos(ui.W(500));
    ImGui::TextUnformatted(Fmt(Tr("\"%s\" is rated on %s: %s."), m != nullptr ? m->name.c_str() : "?", SiteName().c_str(),
                               labels.empty() ? Tr("not suitable for everyone") : labels.c_str())
                               .c_str());
    ui.dimText(Tr("Its pictures and description may show things that are not meant for children. They are not fetched until you choose to see them."));
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    bool show = false, hide = false;
    if (ImGui::Button(Tr("Show it"))) show = true;
    ImGui::SameLine();
    if (ui.primary(Tr("Go back")) || (ui.back && ui.back())) hide = true;
    ImGui::SetItemDefaultFocus();
    if (scriptAnswer_ == 5) show = true;
    if (scriptAnswer_ == 6 || (ui.closeNow && ui.closeNow())) hide = true;
    if (show || hide) {
      scriptAnswer_ = 0;
      if (show && m != nullptr) {
        revealed_.insert(m->id);
        Log("rated mod shown after the warning: " + std::to_string(m->id));
        if (revealOpens_) {
          open_ = m->id;
          lastOpened_ = m->id;
          picture_ = 0;
          focusDetails_ = true;
        }
      } else {
        Log("rated mod not shown: " + std::to_string(askReveal_));
      }
      askReveal_ = 0;
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (installOpen_ && !ImGui::IsPopupOpen("###browseinstall")) ImGui::OpenPopup("###browseinstall");
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  const bool bigResult = resultShown_ && !installBusy_ && !installAsk_ && !resultDetail_.empty();
  if (bigResult) {
    const ImVec2 vp = ImGui::GetMainViewport()->Size;
    ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(vp.x * 0.95f, 420 * ui.scale), std::min(vp.y * 0.95f, 320 * ui.scale)), ImVec2(vp.x * 0.98f, vp.y * 0.98f));
    if (!resultSized_) {
      resultSized_ = true;
      ImGui::SetNextWindowSize(ImVec2(std::min(vp.x * 0.9f, 900 * ui.scale), std::min(vp.y * 0.9f, 600 * ui.scale)), ImGuiCond_Always);
    }
  }
  if (ImGui::BeginPopupModal((Fmt(Tr("Installing %s"), installTitle_.c_str()) + "###browseinstall").c_str(), nullptr, bigResult ? ImGuiWindowFlags_None : ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::PushTextWrapPos(bigResult ? 0.0f : ui.W(540));
    if (installBusy_) {
      const int step = installStep_;
      const uint64_t done = installDone_, total = installTotal_;
      ImGui::TextUnformatted(step == 0 ? Tr("Downloading...") : step == 1 ? Tr("Checking the download...") : Tr("Installing..."));
      const float frac = total == 0 ? 0.0f : static_cast<float>(static_cast<double>(done) / static_cast<double>(total));
      ImGui::ProgressBar(std::clamp(frac, 0.0f, 1.0f), ImVec2(ui.W(520), 0),
                         (mb::SizeText(done) + " / " + mb::SizeText(total)).c_str());
      if (ImGui::Button(Tr("Cancel")) || (ui.back && ui.back()) || scriptAnswer_ == 4) {
        scriptAnswer_ = 0;
        installCancel_ = true;
        Log("install: cancel pressed");
      }
    } else if (installAsk_) {
      ImGui::TextColored(ui.warn, "%s", Fmt(Tr("Version %s of %s changes things your saves depend on."), install_.version.c_str(), install_.name.c_str()).c_str());
      for (const std::string& c : install_.changes) ui.dimText("- " + c);
      ImGui::TextUnformatted(Tr("These playthroughs were started with the version you have:"));
      for (const std::string& u : install_.users) ui.dimText("- " + u);
      ui.dimText(Tr("With the update they may not continue as they were. The old version is kept either way (\"Roll back\")."));
      ImGui::Spacing();
      bool replace = false, keep = false;
      if (ImGui::Button(Tr("Install it anyway"))) replace = true;
      ImGui::SameLine();
      if (ui.primary(Tr("Keep the version I have")) || (ui.back && ui.back())) keep = true;
      ImGui::SetItemDefaultFocus();
      if (scriptAnswer_ == 1) replace = true;
      if (scriptAnswer_ == 2) keep = true;
      if (replace || keep) {
        scriptAnswer_ = 0;
        installAsk_ = false;
        std::string message;
        bool ok = false;
        if (replace) {
          ok = FinishModInstall(install_, message);
        } else {
          std::error_code ec;
          fs::remove_all(install_.work, ec);
          install_.staged = false;
          message = Fmt(Tr("Kept the version you have. Version %s was not installed."), install_.version.c_str());
        }
        InstallDone(ok, message, "", ok ? install_.id : std::string());
        std::error_code ec;
        fs::remove_all(install_.work, ec);
      }
    } else if (resultShown_) {
      ImGui::TextColored(resultOk_ ? ui.good : ui.bad, "%s", resultMessage_.c_str());
      if (!resultDetail_.empty()) {
        const float footer = ImGui::GetFrameHeightWithSpacing() + ImGui::GetTextLineHeightWithSpacing() * (resultFile_.empty() ? 1 : 3) + 14 * ui.scale;
        const ImVec2 box(-1, std::max(80 * ui.scale, ImGui::GetContentRegionAvail().y - footer));
        const float textWidth = std::max(100.0f, box.x < 0 ? ImGui::GetContentRegionAvail().x : box.x) - 2 * ImGui::GetStyle().FramePadding.x - ImGui::GetStyle().ScrollbarSize - 4 * ui.scale;
        if (std::abs(textWidth - wrappedWidth_) > 0.5f) {
          wrapped_ = WrapToWidth(resultDetail_, textWidth);
          wrappedWidth_ = textWidth;
        }
        ImGui::InputTextMultiline("##installdetail", wrapped_.data(), wrapped_.size() + 1, box, ImGuiInputTextFlags_ReadOnly);
        if (!resultFile_.empty()) {
          ImGui::PushStyleColor(ImGuiCol_Text, ui.dim);
          ImGui::TextWrapped("%s", (std::string(Tr("The whole report is saved here: ")) + resultFile_).c_str());
          ImGui::PopStyleColor();
        }
        if (ImGui::Button(Tr("Copy the report"))) ImGui::SetClipboardText(resultDetail_.c_str());
        if (!resultFile_.empty() && host_.openFolder) {
          ImGui::SameLine();
          if (ImGui::Button(Tr("Open the folder"))) host_.openFolder(fs::path(std::u8string(reinterpret_cast<const char8_t*>(resultFile_.data()), resultFile_.size())).parent_path());
        }
        ImGui::Spacing();
      }
      bool close = false;
      if (resultOk_ && host_.showInstalled) {
        if (ui.primary(Tr("See it in your mods"))) {
          close = true;
          host_.showInstalled();
        }
        ImGui::SameLine();
      }
      if (ImGui::Button(Tr("Close")) || (ui.back && ui.back()) || scriptAnswer_ == 3 || (ui.closeNow && ui.closeNow())) close = true;
      if (!resultOk_) ImGui::SetItemDefaultFocus();
      if (close) {
        scriptAnswer_ = 0;
        resultShown_ = false;
        installOpen_ = false;
        ImGui::CloseCurrentPopup();
      }
    }
    ImGui::PopTextWrapPos();
    ImGui::EndPopup();
  }
}

void Browser::DoStep(const std::string& arg, bool& ok) {
  ok = true;
  const size_t eq = arg.find('=');
  const std::string verb = Lower(arg.substr(0, eq)), value = eq == std::string::npos ? std::string() : arg.substr(eq + 1);
  if (verb == "open") {
    wantTab_ = true;
  } else if (verb == "yes" || verb == "always") {
    wantTab_ = true;
    GoOnline(verb == "always");
  } else if (verb == "no") {
    wantTab_ = false;
  } else if (verb == "refresh") {
    checking_.clear();
    state_ = State::Loading;
    forceNext_ = true;
    Job b;
    b.kind = Job::Kind::BlockList;
    Queue(b);
  } else if (verb == "search") {
    search_ = value;
  } else if (verb == "kind") {
    kind_ = 0;
    for (int i = 0; i < static_cast<int>(std::size(kKindIds)); i++) {
      if (Lower(value) == kKindIds[i]) kind_ = i;
    }
  } else if (verb == "sort") {
    for (int i = 0; i < static_cast<int>(std::size(kSortIds)); i++) {
      if (Lower(value) == kSortIds[i]) sort_ = i;
    }
  } else if (verb == "source") {
    const std::string v = Lower(value);
    if (v != "thunderstore" && v != "gamebanana") ok = false;
    else ChooseSource(v == "thunderstore");
  } else if (verb == "mod") {
    uint64_t id = std::strtoull(value.c_str(), nullptr, 10);
    if (id == 0) {
      if (const mb::ModEntry* byKey = FindByKey(value)) id = byKey->id;
    }
    const mb::ModEntry* m = Find(id);
    if (m == nullptr) {
      ok = false;
      Log("script: no mod " + value + " in the list");
      return;
    }
    if (m->rated && !Revealed(*m)) AskReveal(id, true);
    else OpenMod(id);
  } else if (verb == "back") {
    open_ = 0;
  } else if (verb == "show") {
    scriptAnswer_ = 5;
  } else if (verb == "hide") {
    scriptAnswer_ = 6;
  } else if (verb == "picture") {
    picture_ = std::atoi(value.c_str());
  } else if (verb == "install") {
    uint64_t id = std::strtoull(value.c_str(), nullptr, 10);
    if (id == 0) id = ts::StableId(value);
    for (const mb::ModEntry& m : mods_) {
      for (const mb::FileEntry& f : m.files) {
        if (f.id == id) {
          open_ = m.id;
          StartInstall(m.id, id);
          return;
        }
      }
    }
    ok = false;
    Log("script: no file " + value);
  } else if (verb == "cancel") {
    scriptAnswer_ = 4;
  } else if (verb == "replace") {
    scriptAnswer_ = 1;
  } else if (verb == "keep") {
    scriptAnswer_ = 2;
  } else if (verb == "done") {
    scriptAnswer_ = 3;
  } else if (verb == "startyes" || verb == "startnotnow" || verb == "startnever") {
    startAnswer_ = verb == "startyes" ? 1 : verb == "startnotnow" ? 2 : 3;
    if (!startOpen_ && !askStart_) Log("script: the start-up question is not due (the answer waits for it)");
  } else if (verb == "checknow") {
    CheckNow();
  } else if (verb == "status") {
    uint64_t id = std::strtoull(value.c_str(), nullptr, 10);
    if (id == 0) {
      if (const mb::ModEntry* byKey = FindByKey(value)) id = byKey->id;
    }
    const mb::ModEntry* m = Find(id);
    if (m == nullptr) {
      ok = false;
      Log("script: no mod " + value + " in the list");
      return;
    }
    const Standing s = StandingOf(*m);
    Log("status of " + value + ": " + (s.text.empty() ? std::string("not installed") : s.text) +
        (s.local != nullptr ? " (folder " + s.local->folderName + ", installed " + s.installedVersion + ", store " + s.storeVersion +
                                  (s.byOrigin ? ", from here)" : ", installed another way)")
                            : std::string()));
  } else {
    ok = false;
  }
}

}
