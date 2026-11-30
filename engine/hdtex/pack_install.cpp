#include "pack_install.h"

#include "hd_textures.h"
#include "i18n.h"
#include "update.h"

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <vector>

namespace engine::hdtex {
namespace fs = std::filesystem;
using engine::i18n::Tr;

namespace {

std::string Utf8(const fs::path& p) {
  const auto u = p.u8string();
  return std::string(u.begin(), u.end());
}
fs::path PathOf(const std::string& s) { return fs::u8path(s); }

std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

std::string Fmt(const char* format, ...) {
  char buffer[1024];
  va_list args;
  va_start(args, format);
  std::vsnprintf(buffer, sizeof buffer, format, args);
  va_end(args);
  return buffer;
}

std::string Mb(uint64_t bytes) { return std::to_string((bytes + (1u << 20) - 1) >> 20); }

bool IsPackFile(const std::string& name) {
  const size_t slash = name.find_last_of('/');
  const std::string base = Lower(slash == std::string::npos ? name : name.substr(slash + 1));
  const size_t dot = base.find_last_of('.');
  if (dot == std::string::npos) return false;
  const std::string ext = base.substr(dot + 1);
  if (ext == "txt") return base.size() <= 12 && base != "readme.txt";
  return (ext == "png" || ext == "dds") && base.rfind("tex1_", 0) == 0;
}

bool IsModJson(const std::string& name) {
  const size_t depth = static_cast<size_t>(std::count(name.begin(), name.end(), '/'));
  const size_t slash = name.find_last_of('/');
  return depth <= 1 && Lower(slash == std::string::npos ? name : name.substr(slash + 1)) == "mod.json";
}

std::string CleanName(std::string name) {
  std::string out;
  for (char c : name) {
    const unsigned char u = static_cast<unsigned char>(c);
    if (u < 32 || std::string_view("<>:\"/\\|?*").find(c) != std::string_view::npos) out += '_';
    else out += c;
  }
  while (!out.empty() && (out.back() == '.' || out.back() == ' ')) out.pop_back();
  while (!out.empty() && (out.front() == '.' || out.front() == ' ')) out.erase(out.begin());
  if (out.size() > 80) out.resize(80);
  return out;
}

}

std::string PackNameFor(const fs::path& unpacked, const std::string& zipName, const std::string& gameId, fs::path& content) {
  const std::string id = Lower(gameId), id3 = id.substr(0, 3);
  std::string name;
  content = unpacked;
  for (int depth = 0; depth < 8; depth++) {
    std::vector<fs::path> entries;
    std::error_code ec;
    bool files = false;
    for (fs::directory_iterator it(content, ec), end; !ec && it != end; it.increment(ec)) {
      std::error_code e2;
      if (it->is_directory(e2)) entries.push_back(it->path());
      else files = true;
    }
    if (files || entries.size() != 1) break;
    content = entries[0];
    const std::string folder = Utf8(content.filename());
    const std::string low = Lower(folder);
    if (low != id && low != id3 && low != "textures" && low != "load") name = folder;
  }
  if (name.empty()) {
    name = zipName;
    const size_t slash = name.find_last_of("/\\");
    if (slash != std::string::npos) name = name.substr(slash + 1);
    if (Lower(name).size() > 4 && Lower(name).compare(name.size() - 4, 4, ".zip") == 0) name.resize(name.size() - 4);
    else name.clear();
  }
  name = CleanName(name);
  if (name.empty() || Lower(name) == id || Lower(name) == id3) name = "Texture pack";
  return name;
}

PackInstallResult InstallPackZip(const PackInstallRequest& r) {
  PackInstallResult out;
  std::error_code ec;
  fs::remove_all(r.workFolder, ec);
  ec.clear();
  fs::create_directories(r.workFolder, ec);
  fs::create_directories(r.texturesRoot, ec);
  const fs::path unpacked = r.workFolder / "unpacked";
  const std::string gameId = Utf8(r.texturesRoot.filename());

  engine::update::ZipExtractOptions o;
  o.allowZip64 = true;
  o.maxUnpacked = 64ull << 30;
  o.stop = r.stop;
  o.progress = r.progress;
  bool mod = false;
  o.keep = [&](const std::string& name) {
    if (IsModJson(name)) mod = true;
    const bool keep = IsPackFile(name);
    if (!keep) out.skippedFiles++;
    return keep;
  };
  o.plan = [&](size_t files, uint64_t bytes, std::string& error) {
    if (mod) {
      error = "mod";
      return false;
    }
    if (files == 0) {
      error = Tr("There are no texture pictures in this zip (files named tex1_....png or .dds, as Dolphin names them).");
      return false;
    }
    std::error_code e2;
    const fs::space_info space = fs::space(r.workFolder, e2);
    if (!e2 && space.available < bytes + r.spareBytes) {
      error = Fmt(Tr("Not enough free space: the pack needs %s MB and %s MB are free."), Mb(bytes + r.spareBytes).c_str(), Mb(space.available).c_str());
      return false;
    }
    out.bytes = bytes;
    return true;
  };
  std::string error;
  const bool unpackedOk = engine::update::ExtractZip(r.zip, unpacked, error, o);
  if (!unpackedOk) {
    fs::remove_all(r.workFolder, ec);
    if (error == "mod") {
      out.looksLikeMod = true;
      out.error = Tr("This zip is a mod (it has a mod.json): add it with \"Add a mod (.zip)...\" on the Mods page.");
    } else if (error == "stopped") {
      out.cancelled = true;
      out.error = Tr("Stopped. Nothing was added.");
    } else {
      out.error = error.empty() ? std::string(Tr("The zip could not be unpacked.")) : error;
    }
    return out;
  }
  fs::path content;
  out.name = PackNameFor(unpacked, r.zipName, gameId, content);
  const PackInfo info = ScanPack(content);
  if (info.textures == 0) {
    fs::remove_all(r.workFolder, ec);
    out.error = Tr("There are no texture pictures in this zip (files named tex1_....png or .dds, as Dolphin names them).");
    return out;
  }
  out.pictures = info.textures;
  for (fs::recursive_directory_iterator it(content, ec), end; !ec && it != end; it.increment(ec)) {
    std::error_code e2;
    if (it->is_regular_file(e2) && Lower(Utf8(it->path().extension())) == ".dds") out.ddsPictures++;
  }
  ec.clear();
  out.folder = r.texturesRoot / PathOf(out.name);
  const fs::path old = r.workFolder / "previous";
  if (fs::exists(out.folder, ec)) {
    out.replaced = true;
    fs::rename(out.folder, old, ec);
    if (ec) {
      fs::remove_all(r.workFolder, ec);
      out.error = Tr("A pack of that name is there and could not be replaced.");
      return out;
    }
  }
  fs::rename(content, out.folder, ec);
  if (ec) {
    ec.clear();
    fs::copy(content, out.folder, fs::copy_options::recursive, ec);
  }
  if (ec) {
    std::error_code e2;
    fs::remove_all(out.folder, e2);
    if (out.replaced) fs::rename(old, out.folder, e2);
    fs::remove_all(r.workFolder, e2);
    out.error = Tr("The pack could not be put in the textures folder.");
    return out;
  }
  fs::remove_all(r.workFolder, ec);
  out.ok = true;
  return out;
}

bool RemovePackFolder(const fs::path& texturesRoot, const fs::path& folder, std::string& error) {
  std::error_code ec;
  const fs::path root = fs::weakly_canonical(texturesRoot, ec);
  const fs::path f = fs::weakly_canonical(folder, ec);
  const fs::path rel = f.lexically_relative(root);
  if (ec || rel.empty() || rel.begin()->string() == ".." || rel.begin()->string() == "." || f == root) {
    error = Tr("That pack is not in the textures folder.");
    return false;
  }
  fs::remove_all(f, ec);
  if (ec || fs::exists(f)) {
    error = Tr("The pack could not be removed.");
    return false;
  }
  return true;
}

}
