#include <gs_formats.h>
#include <font_compose.h>
#include <hd_maker.h>
#include <port_disc.h>
#include <save_thumbnail.h>

#include "xd_faces.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace h = engine::hdtex;

namespace {

std::vector<uint8_t> ReadAll(const fs::path& file) {
  std::ifstream in(file, std::ios::binary);
  return std::vector<uint8_t>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void AddPackFaces(const fs::path& packs, h::MakerOptions& o) {
  std::error_code ec;
  if (packs.empty() || !fs::is_directory(packs, ec)) return;
  size_t n = 0;
  uint8_t* disc = PortDisc_ReadOriginalFile("poke_face.fsys", &n);
  if (!disc) return;
  auto archive = std::make_shared<std::vector<uint8_t>>(disc, disc + n);
  PortDisc_Free(disc);
  FsysArchive arc{};
  if (!Fsys_Open(archive->data(), archive->size(), &arc)) return;
  const int t = Fsys_Find(&arc, "face133");
  if (t < 0) return;
  std::vector<uint8_t> tpl;
  {
    uint32_t size = 0;
    uint8_t* p = Fsys_Extract(&arc, (uint32_t)t, &size);
    if (!p) return;
    tpl.assign(p, p + size);
    std::free(p);
  }
  uint32_t maxId = 0;
  for (uint32_t i = 0; i < arc.count; i++) {
    FsysEntry e;
    if (Fsys_Entry(&arc, i, &e)) maxId = std::max<uint32_t>(maxId, e.id);
  }
  h::ExtraSource made;
  std::vector<std::string> names;
  std::vector<std::vector<uint8_t>> contents;
  for (const char* sub : {"usum_gen57", "usum_gen4"}) {
    const fs::path dir = packs / sub / "textures" / "faces";
    if (!fs::is_directory(dir, ec)) continue;
    std::vector<fs::path> files;
    for (const auto& f : fs::directory_iterator(dir, ec))
      if (f.path().extension() == ".png") files.push_back(f.path());
    std::sort(files.begin(), files.end());
    for (const fs::path& f : files) {
      engine::memcard::thumbnail::Picture pic;
      std::string error;
      if (!engine::memcard::thumbnail::DecodePng(ReadAll(f), pic, error, true) || pic.width < 8 || pic.height < 8 || pic.width > 4096 ||
          pic.height > 4096)
        continue;
      std::vector<uint8_t> tex = xd::faces::TextureFromPicture(tpl, pic);
      if (tex.empty() || maxId + 1 + names.size() > 0xFFFF) continue;
      names.push_back(std::string(sub) + "_" + f.stem().string());
      contents.push_back(std::move(tex));
      h::Image big;
      if (pic.height == pic.width) {
        big.w = pic.width, big.h = pic.height * 2;
        big.rgba = pic.rgba;
        big.rgba.insert(big.rgba.end(), pic.rgba.begin(), pic.rgba.end());
      } else if (pic.height == pic.width * 2) {
        big.w = pic.width, big.h = pic.height, big.rgba = pic.rgba;
      }
      if (!big.rgba.empty()) made.larger[names.back()] = std::move(big);
    }
  }
  if (!names.empty()) {
    std::vector<FsysAddition> add(names.size());
    for (size_t i = 0; i < names.size(); i++)
      add[i] = {static_cast<uint16_t>(maxId + 1 + i), names[i].c_str(), contents[i].data(), static_cast<uint32_t>(contents[i].size()), (uint32_t)t};
    size_t size = 0;
    uint8_t* built = Fsys_RebuildAdded(archive->data(), archive->size(), add.data(), add.size(), &size);
    if (built) {
      auto faces = std::make_shared<std::vector<uint8_t>>(built, built + size);
      std::free(built);
      made.files.list = [] { return std::vector<std::string>{"pack_faces.fsys"}; };
      made.files.read = [faces](const std::string&, std::vector<uint8_t>& out) { out = *faces; return true; };
      o.extras.push_back(std::move(made));
      std::fprintf(stderr, "[hd maker] pack faces: %zu picture(s) of the installed packs\n", names.size());
    }
  }
  for (const char* sub : {"pbr_gen4", "usum_gen4"}) {
    const fs::path file = packs / sub / "files" / "poke_face.fsys";
    if (!fs::is_regular_file(file, ec)) continue;
    h::ExtraSource own;
    const std::string label = std::string(sub) + "_poke_face.fsys";
    own.files.list = [label] { return std::vector<std::string>{label}; };
    own.files.read = [file](const std::string&, std::vector<uint8_t>& out) { out = ReadAll(file); return !out.empty(); };
    o.extras.push_back(std::move(own));
  }
}

}

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "usage: xd_hd_make <disc> --pack <folder> --tools <folder> [--scale 2|4] [--limit N] [--work <folder>] [--install]\n");
    return 2;
  }
  h::MakerOptions o;
  fs::path tools, packs;
  bool install = false;
  for (int i = 2; i < argc; i++) {
    const std::string a = argv[i];
    auto next = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    if (a == "--pack") o.pack = next();
    else if (a == "--tools") tools = next();
    else if (a == "--work") o.work = next();
    else if (a == "--scale") o.scale = (uint32_t)std::atoi(next().c_str());
    else if (a == "--limit") o.limit = (uint64_t)std::atoll(next().c_str());
    else if (a == "--no-colour-match") o.colourMatch = false;
    else if (a == "--install") install = true;
    else if (a == "--characters") o.includeCharacters = true;
    else if (a == "--effects") o.includeEffects = true;
    else if (a == "--interface") o.includeInterface = true;
    else if (a == "--no-interface") o.includeInterface = false;
    else if (a == "--gpu") o.gpu = next();
    else if (a == "--plan") o.planOnly = true;
    else if (a == "--packs") packs = next();
    else if (a == "--only-list") { std::ifstream in(next()); std::string l; while (std::getline(in, l)) { while (!l.empty() && (l.back() == '\r' || l.back() == '\n' || l.back() == ' ')) l.pop_back(); if (l.size() > 4 && l.substr(l.size() - 4) == ".png") l.resize(l.size() - 4); if (!l.empty()) o.only.push_back(l); } }
  }
  if (const char* lim = std::getenv("XD_HD_MAKE_LIMIT")) o.limit = (uint64_t)std::atoll(lim);
  if (o.pack.empty() || (tools.empty() && !o.planOnly)) { std::fprintf(stderr, "--pack and --tools are needed\n"); return 2; }
  if (o.work.empty()) o.work = o.pack.parent_path() / (o.pack.filename().string() + "_work");
  fs::path exe;
  if (!o.planOnly && !h::ToolInstalled(tools, &exe)) {
    if (!install) { std::fprintf(stderr, "the upscaler is not in %s (use --install)\n", tools.string().c_str()); return 3; }
    std::string err;
    std::fprintf(stderr, "downloading the upscaler...\n");
    if (!h::InstallTool(tools, err, [](uint64_t d, uint64_t t) {
          static auto lastPrint = std::chrono::steady_clock::now();
          const auto now = std::chrono::steady_clock::now();
          if (now - lastPrint > std::chrono::milliseconds(700)) {
            lastPrint = now;
            std::printf("progress %llu %llu downloading the upscaler\n", (unsigned long long)(d / 1024), (unsigned long long)(t / 1024));
            std::fflush(stdout);
          }
          return true;
        })) {
      std::printf("error The upscaler could not be installed: %s\n", err.c_str());
      return 1;
    }
    h::ToolInstalled(tools, &exe);
  }
  o.toolExe = exe;
  if (!tools.empty()) o.models = tools / "models";
  char err[256] = "";
  if (!PortDisc_Open(argv[1], err, sizeof err)) { std::fprintf(stderr, "disc: %s\n", err); return 1; }
  {
    size_t dolSize = 0;
    const uint8_t* dol = PortDisc_Dol(&dolSize);
    const struct { uint32_t address, size; } fonts[] = {{0x8032EE80, 0x48A10}, {0x80377890, 0x730}};
    for (const auto& f : fonts) {
      std::vector<uint8_t> t(f.size);
      if (dol && PortDol_Read(dol, dolSize, f.address, t.data(), f.size)) o.fontTables.push_back(std::move(t));
    }
    if (!o.fontTables.empty()) {
      std::vector<std::pair<const uint8_t*, size_t>> tables;
      for (const std::vector<uint8_t>& t : o.fontTables) tables.push_back({t.data(), t.size()});
      engine::hdtex::ComposedFonts extra = engine::hdtex::ComposeMissingLetters(tables);
      if (!extra.table.empty()) o.fontTables.push_back(std::move(extra.table));
    }
    if (std::getenv("XD_HD_MAKE_NO_TEXT")) o.fontTables.clear();
  }
  o.flatArtUpscaled = {"fight_common.fsys/uv_btl_panel_00", "fight_common.fsys/uv_btl_panel_02", "fight_common.fsys/uv_btl_panel_04"};
  if (o.includeInterface) AddPackFaces(packs, o);
  h::FileSource src;
  src.list = [] {
    std::vector<std::string> v;
    PortDisc_ListFiles([](const char* p, uint32_t, void* u) { static_cast<std::vector<std::string>*>(u)->push_back(p); }, &v);
    return v;
  };
  src.read = [](const std::string& p, std::vector<uint8_t>& out) {
    size_t n = 0;
    uint8_t* d = PortDisc_ReadOriginalFile(p.c_str(), &n);
    if (!d) return false;
    out.assign(d, d + n);
    PortDisc_Free(d);
    return true;
  };
  auto last = std::chrono::steady_clock::now() - std::chrono::seconds(10);
  const h::MakerResult r = h::MakePack(src, o, [&](const h::MakerProgress& p) {
    const auto now = std::chrono::steady_clock::now();
    if (now - last > std::chrono::milliseconds(900)) {
      last = now;
      std::printf("progress %llu %llu %s\n", (unsigned long long)p.done, (unsigned long long)p.total,
                  std::string(p.phase) == "counting" ? "reading the disc" : p.detail.c_str());
      std::fflush(stdout);
    }
    return true;
  });
  std::printf("plan new %llu changed %llu uptodate %llu adopted %llu candidates %llu\n", (unsigned long long)r.toMake,
              (unsigned long long)r.toRemake, (unsigned long long)r.upToDate, (unsigned long long)r.adopted,
              (unsigned long long)r.candidates);
  if (!r.ok) {
    std::printf("error %s\n", r.error.empty() ? "the maker stopped" : r.error.c_str());
  } else if (o.planOnly) {
    std::printf("done %llu %llu 0\n", (unsigned long long)(r.toMake + r.toRemake), (unsigned long long)r.resumed);
  } else {
    std::printf("done %llu %llu %llu\n", (unsigned long long)r.made, (unsigned long long)r.resumed, (unsigned long long)r.packBytes);
  }
  if (r.sharpLetters) std::printf("sharp text %llu letters %s\n", (unsigned long long)r.sharpLetters, r.sharpMade ? "made" : "kept");
  std::fflush(stdout);
  std::fprintf(stderr, "ok=%d cancelled=%d error=\"%s\" candidates=%llu made=%llu resumed=%llu tooSmall=%llu failed=%llu packBytes=%llu (%.1f MB) seconds=%.1f colourChange=%.3f\n",
              r.ok, r.cancelled, r.error.c_str(), (unsigned long long)r.candidates, (unsigned long long)r.made,
              (unsigned long long)r.resumed, (unsigned long long)r.tooSmall, (unsigned long long)r.failed,
              (unsigned long long)r.packBytes, r.packBytes / 1048576.0, r.seconds, r.colourChange);
  std::fprintf(stderr, "  pack faces %llu (from the pack's larger picture %llu)\n", (unsigned long long)r.extraCandidates, (unsigned long long)r.extraLarger);
  for (int c = 0; c < 6; c++) std::fprintf(stderr, "  left out %-13s %llu\n", h::ClassName((h::TexClass)c), (unsigned long long)r.skippedByClass[c]);
  return r.ok ? 0 : 1;
}
