#include "online_setups.h"

#include "online_lobby.h"

#include <rulesets.h>
#include <zlib.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <system_error>

namespace xd::online {
namespace {

constexpr const char* kAlphabet = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
constexpr const char* kPrefix = "XD9-";
constexpr uint8_t kVersion = 1;
const std::string kDict =
    "id=custom;rs=;gens=;level=asis;clauses=;bsp=;bit=;bmv=;bab=;cat=;style=single;det=;team=1-6;preview=0;pick=0;tp=0;tc=0;tb=0"
    "rules=classic;items=none;timer=90;shadow=off;shadow_obey=story;level=all:50;team=preset;split=off;style=single;format=custom;fmthash=;"
    "sleep_clause=on;reg=dbond,freeze,selfko,sonic,swap;arena=random;fmt_text=id~custom!rs~!gens~!level~asis!clauses~species,sleep,item,ohko,evasion"
    "!bsp~!bit~!bmv~!bab~!cat~legendary,mythical!style~single!det~!team~1-6!preview~0!pick~0!tp~0!tc~0!tb~0";

uint16_t Check(const std::string& text) {
  uint32_t h = 2166136261u;
  for (unsigned char c : text) h = (h ^ c) * 16777619u;
  return static_cast<uint16_t>(h ^ (h >> 16));
}

std::string Base32(const std::vector<uint8_t>& bytes) {
  std::string out;
  uint32_t buf = 0;
  int bits = 0;
  for (uint8_t b : bytes) {
    buf = (buf << 8) | b;
    bits += 8;
    while (bits >= 5) { out += kAlphabet[(buf >> (bits - 5)) & 31]; bits -= 5; }
  }
  if (bits > 0) out += kAlphabet[(buf << (5 - bits)) & 31];
  return out;
}

bool FromBase32(const std::string& text, std::vector<uint8_t>& out) {
  out.clear();
  uint32_t buf = 0;
  int bits = 0;
  for (char c0 : text) {
    char c = static_cast<char>(std::toupper(static_cast<unsigned char>(c0)));
    if (c == 'I' || c == 'L') c = '1';
    if (c == 'O') c = '0';
    const char* p = std::strchr(kAlphabet, c);
    if (p == nullptr || c == 0) return false;
    buf = (buf << 5) | static_cast<uint32_t>(p - kAlphabet);
    bits += 5;
    if (bits >= 8) { out.push_back(static_cast<uint8_t>(buf >> (bits - 8))); bits -= 8; }
  }
  return true;
}

}

std::string ShareCode(const RoomRules& r) {
  const std::string text = RulesToText(r);
  std::vector<uint8_t> packed(compressBound(static_cast<uLong>(text.size())) + 16);
  z_stream z{};
  if (deflateInit2(&z, 9, Z_DEFLATED, -15, 9, Z_DEFAULT_STRATEGY) != Z_OK) return std::string();
  deflateSetDictionary(&z, reinterpret_cast<const Bytef*>(kDict.data()), static_cast<uInt>(kDict.size()));
  z.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(text.data()));
  z.avail_in = static_cast<uInt>(text.size());
  z.next_out = packed.data();
  z.avail_out = static_cast<uInt>(packed.size());
  const int rc = deflate(&z, Z_FINISH);
  const size_t n = packed.size() - z.avail_out;
  deflateEnd(&z);
  if (rc != Z_STREAM_END) return std::string();
  std::vector<uint8_t> bytes = {kVersion, static_cast<uint8_t>(Check(text) >> 8), static_cast<uint8_t>(Check(text) & 0xFF)};
  bytes.insert(bytes.end(), packed.begin(), packed.begin() + static_cast<std::ptrdiff_t>(n));
  const std::string b = Base32(bytes);
  std::string out = kPrefix;
  for (size_t i = 0; i < b.size(); i++) {
    if (i > 0 && i % 4 == 0) out += '-';
    out += b[i];
  }
  return out;
}

bool ParseShareCode(const std::string& code, RoomRules& out, std::string* error) {
  auto fail = [&](const char* m) { if (error) *error = m; return false; };
  std::string clean;
  for (char c : code) if (std::isalnum(static_cast<unsigned char>(c))) clean += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  if (clean.compare(0, 3, "XD9") != 0) return fail("That is not a room setup code (it starts with XD9).");
  std::vector<uint8_t> bytes;
  if (!FromBase32(clean.substr(3), bytes) || bytes.size() < 4) return fail("That setup code has a letter it can't have. Check it and try again.");
  if (bytes[0] != kVersion) return fail("That setup code is from another version of the game.");
  std::string text(4096, '\0');
  z_stream z{};
  if (inflateInit2(&z, -15) != Z_OK) return fail("That setup code can't be read.");
  inflateSetDictionary(&z, reinterpret_cast<const Bytef*>(kDict.data()), static_cast<uInt>(kDict.size()));
  z.next_in = bytes.data() + 3;
  z.avail_in = static_cast<uInt>(bytes.size() - 3);
  z.next_out = reinterpret_cast<Bytef*>(&text[0]);
  z.avail_out = static_cast<uInt>(text.size());
  const int rc = inflate(&z, Z_FINISH);
  text.resize(text.size() - z.avail_out);
  inflateEnd(&z);
  if (rc != Z_STREAM_END || Check(text) != static_cast<uint16_t>(bytes[1] << 8 | bytes[2])) return fail("That setup code is damaged. Check it and try again.");
  RoomRules r;
  std::string why;
  if (!ParseRules(text, r, &why)) {
    if (error) *error = "The setup in that code can't be used: " + why;
    return false;
  }
  if (r.format == kCustomFormat) SetCustom(r, CustomFormatOf(r));
  out = r;
  return true;
}

std::string CleanSetupName(const std::string& name) {
  std::string out;
  for (char c : name) {
    if (std::isalnum(static_cast<unsigned char>(c)) || c == ' ' || c == '-' || c == '_') out += c;
    if (out.size() >= 24) break;
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  while (!out.empty() && out.front() == ' ') out.erase(out.begin());
  return out;
}

std::vector<SavedSetup> ListSetups(const std::filesystem::path& folder) {
  std::vector<SavedSetup> out;
  std::error_code ec;
  for (const auto& e : std::filesystem::directory_iterator(folder / "room_setups", ec)) {
    if (!e.is_regular_file() || e.path().extension() != ".txt") continue;
    std::ifstream in(e.path(), std::ios::binary);
    std::string line;
    std::getline(in, line);
    SavedSetup s;
    s.name = CleanSetupName(e.path().stem().string());
    if (s.name.empty() || !ParseRules(line, s.rules, nullptr)) continue;
    if (s.rules.format == kCustomFormat) SetCustom(s.rules, CustomFormatOf(s.rules));
    out.push_back(s);
  }
  std::sort(out.begin(), out.end(), [](const SavedSetup& a, const SavedSetup& b) { return a.name < b.name; });
  return out;
}

bool SaveSetup(const std::filesystem::path& folder, const std::string& name0, const RoomRules& r, std::string* error) {
  const std::string name = CleanSetupName(name0);
  if (name.empty()) { if (error) *error = "The setup needs a name."; return false; }
  std::error_code ec;
  std::filesystem::create_directories(folder / "room_setups", ec);
  std::ofstream out(folder / "room_setups" / (name + ".txt"), std::ios::binary | std::ios::trunc);
  out << RulesToText(r) << "\n";
  if (!out) { if (error) *error = "The setup could not be written."; return false; }
  return true;
}

bool DeleteSetup(const std::filesystem::path& folder, const std::string& name) {
  std::error_code ec;
  return std::filesystem::remove(folder / "room_setups" / (CleanSetupName(name) + ".txt"), ec);
}

std::string NextSetupName(const std::filesystem::path& folder) {
  const std::vector<SavedSetup> have = ListSetups(folder);
  for (int n = 1;; n++) {
    const std::string name = "Setup " + std::to_string(n);
    if (std::none_of(have.begin(), have.end(), [&](const SavedSetup& s) { return s.name == name; })) return name;
  }
}

}
