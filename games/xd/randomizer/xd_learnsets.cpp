#include "xd_learnsets.h"

#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace xd::learnsets {

namespace {
struct SpeciesName {
  uint16_t national, gameId;
  const char* name;
};
#include "xd_learnsets_data.inc"

bool FromFlat(const uint16_t* flat, size_t n, bool withEvo, std::vector<Raw>& out) {
  out.clear();
  for (size_t at = 0; at + 1 < n;) {
    Raw r;
    r.national = flat[at];
    if (withEvo) {
      if (at + 2 >= n) return false;
      r.evoLevel = static_cast<uint8_t>(flat[at + 1]);
      at++;
    }
    const size_t count = flat[at + 1];
    at += 2;
    if (at + 2 * count > n) return false;
    for (size_t k = 0; k < count; k++, at += 2) r.entries.push_back({static_cast<uint8_t>(flat[at]), flat[at + 1]});
    out.push_back(std::move(r));
  }
  return true;
}
}

uint32_t GameMove(uint32_t m, const Moves& moves) {
  if (m >= 1 && m <= 354) return m;
  if (m >= 355 && m <= 467) return moves.gen4 ? m + 20 : 0;
  if (m >= 468 && m <= 728) return moves.gen4 && moves.gen57 ? m + 20 : 0;
  return 0;
}

std::vector<std::pair<uint32_t, uint32_t>> Build(const Raw& raw, const Moves& moves) {
  struct E {
    uint32_t level, move;
    size_t index;
  };
  std::vector<E> e;
  for (size_t i = 0; i < raw.entries.size(); i++) {
    uint32_t level = raw.entries[i].first;
    if (level == 0) level = raw.evoLevel != 0 ? raw.evoLevel : 1;
    if (level > 100) continue;
    const uint32_t move = GameMove(raw.entries[i].second, moves);
    if (move == 0) continue;
    e.push_back({level, move, i});
  }
  std::vector<E> kept;
  for (const E& x : e) {
    bool best = true;
    for (const E& y : e) {
      if (y.move == x.move && (y.level > x.level || (y.level == x.level && y.index < x.index))) best = false;
    }
    if (best) kept.push_back(x);
  }
  std::stable_sort(kept.begin(), kept.end(), [](const E& a, const E& b) { return a.level < b.level; });
  if (kept.size() > static_cast<size_t>(kMaxEntries)) kept.erase(kept.begin() + 4, kept.end() - (kMaxEntries - 4));
  std::vector<std::pair<uint32_t, uint32_t>> out;
  for (const E& x : kept) out.push_back({x.level, x.move});
  return out;
}

bool BuiltIn(int gen, std::vector<Raw>& out) {
  if (gen == 4) return FromFlat(kGen4, sizeof kGen4 / sizeof kGen4[0], false, out);
  if (gen == 5) return FromFlat(kGen5, sizeof kGen5 / sizeof kGen5[0], false, out);
  if (gen == 6) return FromFlat(kGen6, sizeof kGen6 / sizeof kGen6[0], false, out);
  if (gen == 7) return FromFlat(kGen7, sizeof kGen7 / sizeof kGen7[0], true, out);
  out.clear();
  return false;
}

bool ParseFile(const std::string& text, const std::string& file, std::vector<Raw>& out, std::string& error) {
  out.clear();
  std::istringstream in(text);
  std::string line;
  bool format = false;
  int lineNo = 0;
  while (std::getline(in, line)) {
    lineNo++;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty() || line[0] == '#') continue;
    if (!format) {
      if (line != "format 1") {
        error = file + ": not format 1 (line " + std::to_string(lineNo) + ")";
        return false;
      }
      format = true;
      continue;
    }
    std::istringstream ls(line);
    long nat = -1, evo = -1;
    ls >> nat >> evo;
    if (!ls || nat < 1 || nat > 1000 || evo < 0 || evo > 100) {
      error = file + ": line " + std::to_string(lineNo) + " is not \"<national> <level> <level>:<move> ...\"";
      return false;
    }
    Raw r;
    r.national = static_cast<uint16_t>(nat);
    r.evoLevel = static_cast<uint8_t>(evo);
    std::string pair;
    while (ls >> pair) {
      const size_t colon = pair.find(':');
      char* end = nullptr;
      const long lv = colon == std::string::npos ? -1 : std::strtol(pair.c_str(), &end, 10);
      const long mv = colon == std::string::npos ? -1 : std::strtol(pair.c_str() + colon + 1, &end, 10);
      if (lv < 0 || lv > 255 || mv < 1 || mv > 65535) {
        error = file + ": line " + std::to_string(lineNo) + " has \"" + pair + "\"";
        return false;
      }
      r.entries.push_back({static_cast<uint8_t>(lv), static_cast<uint16_t>(mv)});
    }
    if (nat <= kLastSpecies) out.push_back(std::move(r));
  }
  if (!format) {
    error = file + " is empty";
    return false;
  }
  if (out.size() < static_cast<size_t>(kLastSpecies)) {
    error = file + " has " + std::to_string(out.size()) + " of the " + std::to_string(kLastSpecies) + " species";
    return false;
  }
  return true;
}

bool ParseGen7(const std::string& text, std::vector<Raw>& out, std::string& error) { return ParseFile(text, "learnsets_gen7.txt", out, error); }

uint16_t GameRow(uint16_t national) {
  if (national < 1 || national > kLastSpecies) return 0;
  return kSpecies[national - 1].gameId;
}

const char* Name(uint16_t national) {
  if (national < 1 || national > kLastSpecies) return "";
  return kSpecies[national - 1].name;
}

Lists BuildAll(const std::vector<Raw>& raw, const Moves& moves) {
  Lists out;
  for (const Raw& r : raw) {
    if (r.national >= 1 && r.national <= kLastSpecies) out[r.national] = Build(r, moves);
  }
  return out;
}

}
