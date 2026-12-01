#include "pack_tables.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <utility>

namespace xd::pack {

std::map<uint32_t, uint32_t>& TocGroupRemap() {
  static std::map<uint32_t, uint32_t> remap;
  return remap;
}

std::vector<LooksShiny>& LooksShinyModels() {
  static std::vector<LooksShiny> list;
  return list;
}

bool ReadText(const std::filesystem::path& p, std::string& out) {
  std::ifstream f(p, std::ios::binary);
  if (!f) return false;
  std::stringstream ss;
  ss << f.rdbuf();
  out = ss.str();
  return true;
}

bool TutorBitsByMark(const std::string& manifest) {
  size_t at = manifest.find("\"tutor_order\"");
  if (at == std::string::npos) return false;
  at = manifest.find(':', at);
  if (at == std::string::npos) return false;
  const size_t q = manifest.find('"', at + 1);
  return q != std::string::npos && manifest.compare(q, 6, "\"mark\"") == 0;
}

int TutorRowsToMarks(std::string& text, int* skipped) {
  static const int kRowToMark[12] = {3, 5, 2, 7, 6, 4, 8, 0, 11, 9, 1, 10};
  static const std::string kKey = "\"teachWaza\"";
  const auto space = [&](size_t& p) {
    while (p < text.size() && (text[p] == ' ' || text[p] == '\t' || text[p] == '\r' || text[p] == '\n')) p++;
  };
  int changed = 0;
  size_t pos = 0;
  while ((pos = text.find(kKey, pos)) != std::string::npos) {
    size_t p = pos + kKey.size();
    pos = p;
    space(p);
    if (p >= text.size() || text[p] != ':') continue;
    p++;
    space(p);
    if (p >= text.size() || text[p] != '[') continue;
    p++;
    std::vector<std::pair<size_t, size_t>> tokens;
    while (p < text.size() && text[p] != ']') {
      if (text[p] == ',' || text[p] == ' ' || text[p] == '\t' || text[p] == '\r' || text[p] == '\n') {
        p++;
        continue;
      }
      const size_t start = p;
      while (p < text.size() && text[p] != ',' && text[p] != ']' && text[p] != ' ' && text[p] != '\t' && text[p] != '\r' && text[p] != '\n') p++;
      tokens.emplace_back(start, p - start);
    }
    if (tokens.size() != 12) {
      if (skipped) (*skipped)++;
      continue;
    }
    std::string byMark[12];
    for (int r = 0; r < 12; r++) byMark[kRowToMark[r]] = text.substr(tokens[static_cast<size_t>(r)].first, tokens[static_cast<size_t>(r)].second);
    for (int i = 11; i >= 0; i--) text.replace(tokens[static_cast<size_t>(i)].first, tokens[static_cast<size_t>(i)].second, byMark[i]);
    changed++;
  }
  return changed;
}

bool ParseTables(const std::string& text, PackTables& out, std::string& error) {
  std::istringstream in(text);
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream ls(line);
    std::string key;
    ls >> key;
    if (key == "format") {
      int v = 0;
      ls >> v;
      if (v != 1) {
        error = "tables.txt has format " + std::to_string(v) + ", this game reads 1";
        return false;
      }
    } else if (key == "pkx") {
      PkxRow r{};
      ls >> r.row >> r.group >> r.res;
      out.pkx.push_back(r);
    } else if (key == "pkxcount") {
      ls >> out.pkxExpect;
    } else if (key == "row") {
      RowSpec r;
      ls >> r.table >> r.row >> r.count >> r.copyOf;
      std::string s;
      while (ls >> s) {
        unsigned a = 0, b = 0, c = 0;
        if (std::sscanf(s.c_str(), "%u:%u:%u", &a, &b, &c) != 3) {
          error = "tables.txt: \"" + s + "\" is not offset:size:value";
          return false;
        }
        r.sets.push_back(a), r.sets.push_back(b), r.sets.push_back(c);
      }
      out.rows.push_back(std::move(r));
    } else if (key == "wave") {
      std::string hex;
      unsigned dex = 0;
      ls >> dex >> hex;
      std::vector<uint8_t> w;
      for (size_t k = 0; k + 1 < hex.size(); k += 2) w.push_back(static_cast<uint8_t>(std::strtoul(hex.substr(k, 2).c_str(), nullptr, 16)));
      if (w.empty() || w.size() != static_cast<size_t>(w[0]) + 1) {
        error = "tables.txt: the wave of species " + std::to_string(dex) + " has the wrong length";
        return false;
      }
      out.waves.push_back(std::move(w));
    } else if (key == "face") {
    } else if (key == "goods") {
      GoodsRow g;
      ls >> g.item;
      out.goods.push_back(std::move(g));
    } else if (key == "goodscopy") {
      GoodsRow g;
      ls >> g.copyOf;
      out.goods.push_back(std::move(g));
    } else if (key == "species") {
      SpeciesRef r;
      ls >> r.dex >> r.id >> r.key;
      out.species.push_back(r);
    } else {
      error = "tables.txt: unknown line \"" + key + "\"";
      return false;
    }
  }
  return true;
}

}
