
#include "hd_manifest.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>

namespace h = engine::hdtex;
namespace fs = std::filesystem;
static int sFailed = 0;
#define CHECK(cond)                                                  \
  do {                                                               \
    if (!(cond)) {                                                   \
      std::fprintf(stderr, "FAILED line %d: %s\n", __LINE__, #cond); \
      sFailed++;                                                     \
    }                                                                \
  } while (0)

namespace {

struct FakePack {
  struct F { uint64_t bytes; uint32_t w, h; };
  std::map<std::string, F> files;
  h::PackFiles Files() {
    h::PackFiles p;
    p.fileSize = [this](const std::string& f, uint64_t& b) { auto it = files.find(f); if (it == files.end()) return false; b = it->second.bytes; return true; };
    p.pngSize = [this](const std::string& f, uint32_t& w, uint32_t& hh) { auto it = files.find(f); if (it == files.end()) return false; w = it->second.w; hh = it->second.h; return true; };
    return p;
  }
};
h::PlanInput In(const std::string& stem, const std::string& cls, const std::string& src, const std::string& recipe, uint32_t w = 64, uint32_t hh = 64) {
  h::PlanInput i;
  i.stem = stem; i.cls = cls; i.source = src; i.recipe = recipe; i.outW = w; i.outH = hh;
  return i;
}
}

int main() {
  const std::string R = "esrgan1/realesrgan-x4plus/s2/cm1", R2 = "esrgan2/realesrgan-x4plus/s2/cm1";
  FakePack pack;
  h::Manifest m;


  auto d = h::PlanPicture(In("a", "surface3d", "s1", R), m, R, pack.Files());
  CHECK(d.action == h::PlanAction::Make && d.needsWork);


  pack.files["a.png"] = {1000, 64, 64};
  m.entries["a"] = {"surface3d", "s1", R, "a.png", 1000};
  d = h::PlanPicture(In("a", "surface3d", "s1", R), m, R, pack.Files());
  CHECK(d.action == h::PlanAction::UpToDate && !d.needsWork && d.entry.bytes == 1000);


  d = h::PlanPicture(In("a", "surface3d", "s1b", R), m, R, pack.Files());
  CHECK(d.action == h::PlanAction::Remake && d.needsWork);


  d = h::PlanPicture(In("a", "surface3d", "s1", R2), m, R, pack.Files());
  CHECK(d.action == h::PlanAction::Remake && d.needsWork);


  pack.files["a.png"].bytes = 999;
  d = h::PlanPicture(In("a", "surface3d", "s1", R), m, R, pack.Files());
  CHECK(d.action == h::PlanAction::Remake);
  pack.files.erase("a.png");
  d = h::PlanPicture(In("a", "surface3d", "s1", R), m, R, pack.Files());
  CHECK(d.action == h::PlanAction::Remake);


  h::Manifest empty;
  pack.files["b.png"] = {500, 128, 64};
  d = h::PlanPicture(In("b", "surface3d", "s2", R, 128, 64), empty, R, pack.Files());
  CHECK(d.action == h::PlanAction::Adopt && !d.needsWork && d.entry.recipe == R && d.entry.source == "s2" && d.entry.bytes == 500);

  d = h::PlanPicture(In("b", "surface3d", "s2", "esrgan1/realesrgan-x4plus/s4/cm1", 256, 128), empty, R, pack.Files());
  CHECK(d.action == h::PlanAction::Remake && d.needsWork);
  d = h::PlanPicture(In("b", "surface3d", "s2", R2, 128, 64), empty, R, pack.Files());
  CHECK(d.action == h::PlanAction::Adopt && d.needsWork);

  d = h::PlanPicture(In("b", "surface3d", "s2", R, 64, 64), empty, R, pack.Files());
  CHECK(d.action == h::PlanAction::Remake);


  const fs::path dir = fs::temp_directory_path() / "hd_manifest_test";
  fs::remove_all(dir);
  fs::create_directories(dir);
  CHECK(!h::ReadManifest(dir).existed);
  CHECK(h::LegacyRecipe(dir) == R);
  { std::ofstream st(dir / "maker_state.txt"); st << "scale 4\nmodel realesrgan-x4plus\nmade 3\n"; }
  CHECK(h::LegacyRecipe(dir) == "esrgan1/realesrgan-x4plus/s4/cm1");
  h::Manifest w;
  w.entries["x"] = {"interface", "aa", R, "x.png", 12};
  w.entries["y"] = {"surface3d", "bb", R, "y.png", 34};
  CHECK(h::WriteManifest(dir, w));
  CHECK(h::AppendManifest(dir, "x", {"interface", "cc", R2, "x.png", 56}));
  { std::ofstream cut(dir / h::kManifestFile, std::ios::app | std::ios::binary); cut << "z\tsurface3d\tdd"; }
  h::Manifest r = h::ReadManifest(dir);
  CHECK(r.existed && r.entries.size() == 2);
  CHECK(r.entries["x"].source == "cc" && r.entries["x"].recipe == R2 && r.entries["x"].bytes == 56);
  CHECK(r.entries["y"].bytes == 34);
  { std::ofstream other(dir / h::kManifestFile, std::ios::binary | std::ios::trunc); other << "# xd hd maker manifest 99\nx\ta\tb\tc\td\t1\n"; }
  r = h::ReadManifest(dir);
  CHECK(r.existed && r.entries.empty());

  fs::remove(dir / h::kManifestFile);
  CHECK(h::AppendManifest(dir, "q", {"effect", "ee", R, "q.png", 7}));
  r = h::ReadManifest(dir);
  CHECK(r.entries.size() == 1 && r.entries["q"].cls == "effect");


  {
    std::ofstream png(dir / "p.png", std::ios::binary);
    const unsigned char b[24] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A, 0, 0, 0, 13, 'I', 'H', 'D', 'R', 0, 0, 1, 0, 0, 0, 0, 0x80};
    png.write(reinterpret_cast<const char*>(b), sizeof b);
  }
  uint32_t pw = 0, ph = 0;
  CHECK(h::PngSize(dir / "p.png", pw, ph) && pw == 256 && ph == 128);
  CHECK(!h::PngSize(dir / "maker_state.txt", pw, ph));
  const h::PackFiles disk = h::PackFiles::OnDisk(dir);
  uint64_t bytes = 0;
  CHECK(disk.fileSize("p.png", bytes) && bytes == 24);
  CHECK(!disk.fileSize("none.png", bytes));
  d = h::PlanPicture(In("p", "interface", "s", R, 256, 128), h::Manifest{}, h::LegacyRecipe(dir), disk);
  CHECK(d.action == h::PlanAction::Adopt && d.needsWork);
  fs::remove_all(dir);

  std::printf(sFailed ? "FAILED\n" : "all ok\n");
  return sFailed ? 1 : 0;
}
