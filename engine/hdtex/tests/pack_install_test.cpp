

#include "pack_install.h"
#include "update.h"

#include <cstdio>
#include <fstream>
#include <string>

namespace fs = std::filesystem;
namespace h = engine::hdtex;
static int sFailed = 0;
#define CHECK(cond)                                                   \
  do {                                                                \
    if (!(cond)) {                                                    \
      std::fprintf(stderr, "FAILED line %d: %s\n", __LINE__, #cond);  \
      sFailed++;                                                      \
    }                                                                 \
  } while (0)

static void Put(const fs::path& file, const std::string& text) {
  fs::create_directories(file.parent_path());
  std::ofstream(file, std::ios::binary) << text;
}


static fs::path Zip(const fs::path& root, const fs::path& zip) {
  std::vector<std::string> names;
  for (const auto& e : fs::directory_iterator(root)) names.push_back(e.path().filename().string());
  std::string error;
  const bool ok = engine::update::ZipFolderEntries(root, names, zip, error);
  if (!ok) std::fprintf(stderr, "zip: %s\n", error.c_str());
  return zip;
}

static h::PackInstallResult Install(const fs::path& work, const fs::path& zip, const std::string& zipName, uint64_t spare = 0) {
  h::PackInstallRequest r;
  r.zip = zip;
  r.zipName = zipName;
  r.texturesRoot = work / "data" / "textures" / "GXXE01";
  r.workFolder = work / "data" / "texture_import";
  r.spareBytes = spare;
  return h::InstallPackZip(r);
}

int main(int argc, char** argv) {
  const fs::path work = argc > 1 ? fs::path(argv[1]) : fs::temp_directory_path() / "pack_install_test";
  fs::remove_all(work);
  const fs::path textures = work / "data" / "textures" / "GXXE01";
  const std::string a = "tex1_64x64_0123456789abcdef_5.png", b = "tex1_32x32_m_00000000deadbeef_14.dds";

  {
    const fs::path src = work / "src1";
    Put(src / "My Pack" / "GXXE01" / a, "png");
    Put(src / "My Pack" / "GXXE01" / "sub" / b, "dds!");
    Put(src / "My Pack" / "GXXE01" / "GXXE01.txt", "");
    Put(src / "My Pack" / "readme.txt", "hello");
    Put(src / "My Pack" / "GXXE01" / "x.json", "{}");
    Put(src / "My Pack" / "tool.exe", "MZ");
    size_t lastDone = 0, lastTotal = 0;
    h::PackInstallRequest r;
    r.zip = Zip(src, work / "one.zip");
    r.zipName = "one.zip";
    r.texturesRoot = textures;
    r.workFolder = work / "data" / "texture_import";
    r.spareBytes = 0;
    r.progress = [&](size_t done, size_t total, uint64_t, uint64_t) { lastDone = done; lastTotal = total; };
    const h::PackInstallResult res = h::InstallPackZip(r);
    CHECK(res.ok);
    CHECK(res.name == "My Pack");
    CHECK(res.pictures == 2);
    CHECK(res.ddsPictures == 1);
    CHECK(res.skippedFiles == 3);
    CHECK(lastDone == 3 && lastTotal == 3);
    CHECK(fs::is_regular_file(textures / "My Pack" / a));
    CHECK(fs::is_regular_file(textures / "My Pack" / "sub" / b));
    CHECK(!fs::exists(textures / "My Pack" / "readme.txt"));
    CHECK(!fs::exists(textures / "My Pack" / "tool.exe"));
    CHECK(!fs::exists(work / "data" / "texture_import"));

    const h::PackInstallResult again = Install(work, work / "one.zip", "one.zip");
    CHECK(again.ok && again.replaced && again.name == "My Pack");
  }
  {
    const fs::path src = work / "src2";
    Put(src / a, "png");
    const h::PackInstallResult res = Install(work, Zip(src, work / "XG HD.zip"), "XG HD.zip");
    CHECK(res.ok && res.name == "XG HD" && res.pictures == 1);
    CHECK(fs::is_regular_file(textures / "XG HD" / a));
  }
  {
    const fs::path src = work / "src3";
    Put(src / "m" / "mod.json", "{}");
    Put(src / "m" / "textures" / a, "png");
    const h::PackInstallResult res = Install(work, Zip(src, work / "mod.zip"), "mod.zip");
    CHECK(!res.ok && res.looksLikeMod);
  }
  {
    const fs::path src = work / "src4";
    Put(src / "notes" / "picture.png", "png");
    const h::PackInstallResult res = Install(work, Zip(src, work / "none.zip"), "none.zip");
    CHECK(!res.ok && !res.error.empty());
  }
  {
    const fs::path src = work / "src5";
    Put(src / "Big" / a, "png");
    const h::PackInstallResult res = Install(work, Zip(src, work / "big.zip"), "big.zip", 1ull << 62);
    CHECK(!res.ok && res.error.find("MB") != std::string::npos);
    CHECK(!fs::exists(textures / "Big"));
  }
  {
    const fs::path src = work / "src6";
    Put(src / "Stop" / a, "png");
    h::PackInstallRequest r;
    r.zip = Zip(src, work / "stop.zip");
    r.zipName = "stop.zip";
    r.texturesRoot = textures;
    r.workFolder = work / "data" / "texture_import";
    r.stop = [] { return true; };
    const h::PackInstallResult res = h::InstallPackZip(r);
    CHECK(!res.ok && res.cancelled);
    CHECK(!fs::exists(textures / "Stop"));
  }
  {
    Put(work / "bad.zip", "this is not a zip file at all, just text that is long enough");
    const h::PackInstallResult res = Install(work, work / "bad.zip", "bad.zip");
    CHECK(!res.ok && !res.error.empty());
  }
  {
    std::string error;
    CHECK(!h::RemovePackFolder(textures, work / "src1", error));
    CHECK(!h::RemovePackFolder(textures, textures, error));
    CHECK(h::RemovePackFolder(textures, textures / "XG HD", error));
    CHECK(!fs::exists(textures / "XG HD"));
  }
  if (argc > 3) {
    const h::PackInstallResult res = Install(work, argv[2], fs::path(argv[2]).filename().string());
    std::printf("extra zip: ok %d name \"%s\" pictures %llu error \"%s\"\n", res.ok ? 1 : 0, res.name.c_str(),
                static_cast<unsigned long long>(res.pictures), res.error.c_str());
    const std::string want = argv[3];
    if (want.rfind("error:", 0) == 0) {
      CHECK(!res.ok && res.error.find(want.substr(6)) != std::string::npos);
    } else {
      CHECK(res.ok && res.pictures == std::stoull(want));
    }
  }
  fs::remove_all(work);
  std::printf(sFailed == 0 ? "pack_install_test: ALL OK\n" : "pack_install_test: %d FAILED\n", sFailed);
  return sFailed == 0 ? 0 : 1;
}
