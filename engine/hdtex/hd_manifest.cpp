#include "hd_manifest.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

namespace fs = std::filesystem;

namespace engine::hdtex {

namespace {
constexpr const char* kHeader = "# xd hd maker manifest 1";
constexpr const char* kColumns = "name\tclass\tsource\trecipe\tfile\tbytes";

std::vector<std::string> SplitTabs(const std::string& line) {
  std::vector<std::string> out;
  size_t start = 0;
  for (;;) {
    const size_t t = line.find('\t', start);
    out.push_back(line.substr(start, t == std::string::npos ? std::string::npos : t - start));
    if (t == std::string::npos) break;
    start = t + 1;
  }
  return out;
}
}

std::string ManifestLine(const std::string& stem, const ManifestEntry& e) {
  return stem + '\t' + e.cls + '\t' + e.source + '\t' + e.recipe + '\t' + e.file + '\t' + std::to_string(e.bytes);
}

Manifest ReadManifest(const fs::path& pack) {
  Manifest m;
  std::ifstream in(pack / kManifestFile, std::ios::binary);
  if (!in) return m;
  m.existed = true;
  std::string line;
  bool first = true;
  while (std::getline(in, line)) {
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
    if (first) {
      first = false;
      if (line != kHeader) { m.entries.clear(); return m; }
      continue;
    }
    if (line.empty() || line[0] == '#' || line.rfind("name\t", 0) == 0) continue;
    const std::vector<std::string> f = SplitTabs(line);
    if (f.size() < 6 || f[0].empty()) continue;
    ManifestEntry e;
    e.cls = f[1]; e.source = f[2]; e.recipe = f[3]; e.file = f[4];
    e.bytes = std::strtoull(f[5].c_str(), nullptr, 10);
    m.entries[f[0]] = e;
  }
  return m;
}

bool WriteManifest(const fs::path& pack, const Manifest& m) {
  std::error_code ec;
  fs::create_directories(pack, ec);
  const fs::path tmp = pack / (std::string(kManifestFile) + ".tmp");
  {
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << kHeader << '\n' << kColumns << '\n';
    for (const auto& [stem, e] : m.entries) out << ManifestLine(stem, e) << '\n';
    if (!out.good()) return false;
  }
  fs::rename(tmp, pack / kManifestFile, ec);
  if (ec) { fs::remove(tmp, ec); return false; }
  return true;
}

bool AppendManifest(const fs::path& pack, const std::string& stem, const ManifestEntry& e) {
  const fs::path file = pack / kManifestFile;
  std::error_code ec;
  const bool fresh = !fs::exists(file, ec);
  std::ofstream out(file, std::ios::binary | std::ios::app);
  if (!out) return false;
  if (fresh) out << kHeader << '\n' << kColumns << '\n';
  out << ManifestLine(stem, e) << '\n';
  out.flush();
  return out.good();
}

std::string LegacyRecipe(const fs::path& pack) {
  uint32_t scale = 2;
  std::string model = "realesrgan-x4plus";
  std::ifstream in(pack / "maker_state.txt", std::ios::binary);
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream ss(line);
    std::string k, v;
    ss >> k >> v;
    if (k == "scale" && (v == "2" || v == "4")) scale = (uint32_t)std::stoul(v);
    else if (k == "model" && !v.empty()) model = v;
  }
  return "esrgan1/" + model + "/s" + std::to_string(scale) + "/cm1";
}

bool PngSize(const fs::path& file, uint32_t& w, uint32_t& h) {
  std::ifstream in(file, std::ios::binary);
  unsigned char b[24];
  if (!in.read(reinterpret_cast<char*>(b), sizeof b)) return false;
  static const unsigned char sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  for (int i = 0; i < 8; i++) if (b[i] != sig[i]) return false;
  if (b[12] != 'I' || b[13] != 'H' || b[14] != 'D' || b[15] != 'R') return false;
  w = (uint32_t)b[16] << 24 | (uint32_t)b[17] << 16 | (uint32_t)b[18] << 8 | b[19];
  h = (uint32_t)b[20] << 24 | (uint32_t)b[21] << 16 | (uint32_t)b[22] << 8 | b[23];
  return w > 0 && h > 0;
}

const char* PlanActionName(PlanAction a) {
  switch (a) {
    case PlanAction::UpToDate: return "up to date";
    case PlanAction::Adopt: return "adopted";
    case PlanAction::Make: return "new";
    case PlanAction::Remake: return "changed";
  }
  return "?";
}

PackFiles PackFiles::OnDisk(const fs::path& pack) {
  PackFiles f;
  f.fileSize = [pack](const std::string& file, uint64_t& bytes) {
    std::error_code ec;
    const fs::path p = pack / fs::u8path(file);
    if (!fs::is_regular_file(p, ec)) return false;
    bytes = fs::file_size(p, ec);
    return !ec;
  };
  f.pngSize = [pack](const std::string& file, uint32_t& w, uint32_t& h) { return PngSize(pack / fs::u8path(file), w, h); };
  return f;
}

PlanDecision PlanPicture(const PlanInput& in, const Manifest& m, const std::string& legacyRecipe, const PackFiles& files) {
  PlanDecision d;
  const std::string file = in.stem + ".png";
  uint64_t bytes = 0;
  const bool there = files.fileSize && files.fileSize(file, bytes);
  const auto it = m.entries.find(in.stem);
  if (it != m.entries.end()) {
    const ManifestEntry& e = it->second;
    uint64_t eb = 0;
    const bool eThere = files.fileSize && files.fileSize(e.file, eb);
    if (e.source == in.source && e.recipe == in.recipe && eThere && eb == e.bytes) {
      d.action = PlanAction::UpToDate;
      d.needsWork = false;
      d.entry = e;
      d.entry.cls = in.cls;
      return d;
    }
    d.action = PlanAction::Remake;
    return d;
  }
  if (there) {
    uint32_t w = 0, h = 0;
    if (files.pngSize && files.pngSize(file, w, h) && w == in.outW && h == in.outH) {
      d.action = PlanAction::Adopt;
      d.entry.cls = in.cls;
      d.entry.source = in.source;
      d.entry.recipe = legacyRecipe;
      d.entry.file = file;
      d.entry.bytes = bytes;
      d.needsWork = legacyRecipe != in.recipe;
      return d;
    }
    d.action = PlanAction::Remake;
    return d;
  }
  d.action = PlanAction::Make;
  return d;
}

}
