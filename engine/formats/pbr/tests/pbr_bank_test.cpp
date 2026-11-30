#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "pbr_batch.h"
#include "pbr_pack.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
  if (!ok) failures++;
}

class MemDisc : public pbr::DiscSource {
 public:
  explicit MemDisc(std::string id) : id_(std::move(id)) {}
  std::string game_id() const override { return id_; }
  std::vector<std::pair<std::string, uint32_t>> files() const override {
    std::vector<std::pair<std::string, uint32_t>> v;
    for (const auto& f : files_) v.emplace_back(f.first, (uint32_t)f.second.size());
    return v;
  }
  std::vector<uint8_t> read(const std::string& path) const override {
    auto it = files_.find(path);
    if (it == files_.end()) throw std::runtime_error("no file " + path);
    return it->second;
  }
  std::map<std::string, std::vector<uint8_t>> files_;

 private:
  std::string id_;
};

void put32(std::vector<uint8_t>& d, size_t o, uint32_t v) {
  d[o] = (uint8_t)(v >> 24); d[o + 1] = (uint8_t)(v >> 16); d[o + 2] = (uint8_t)(v >> 8); d[o + 3] = (uint8_t)v;
}

std::vector<uint8_t> mesg(const std::vector<std::string>& t) {
  std::vector<uint8_t> d(0x10 + 4 * t.size());
  std::memcpy(d.data(), "MESG", 4);
  put32(d, 4, (uint32_t)t.size());
  for (size_t i = 0; i < t.size(); i++) {
    put32(d, 0x10 + 4 * i, (uint32_t)d.size());
    for (unsigned char c : t[i]) { d.push_back(0); d.push_back(c); }
    d.push_back(0); d.push_back(0);
  }
  return d;
}

std::vector<uint8_t> fsys(const std::vector<std::vector<uint8_t>>& members) {
  std::vector<pbr::FsMember> m;
  for (size_t i = 0; i < members.size(); i++) {
    pbr::FsMember f;
    f.word0 = (uint32_t)((i << 16) | 0x1200);
    f.name = "m" + std::to_string(i);
    f.data = members[i];
    f.size = (uint32_t)members[i].size();
    m.push_back(f);
  }
  return pbr::pack_build_fsys(0x123, m);
}

std::vector<std::string> bank(const std::vector<std::string>& names) {
  std::vector<std::string> t(3200, "word");
  for (int m = 355; m <= 467; m++) t[505 + m] = names[(size_t)(m - 355) % names.size()];
  return t;
}

MemDisc disc_with(const std::string& id, const std::map<std::string, std::vector<std::vector<std::string>>>& banks) {
  MemDisc d(id);
  std::vector<std::vector<uint8_t>> common(33, std::vector<uint8_t>(0x30 + 4 * 100 + 16, 0));
  d.files_["common.fsys"] = fsys(common);
  for (const auto& b : banks) {
    std::vector<std::vector<uint8_t>> members{std::vector<uint8_t>(64, 0)};
    for (const auto& t : b.second) members.push_back(mesg(t));
    d.files_[b.first] = fsys(members);
  }
  return d;
}

std::string bank_line(const pbr::PbrData& p) {
  for (const std::string& f : p.found)
    if (f.rfind("bank ", 0) == 0 && f.find("113/113") != std::string::npos) return f;
  return std::string();
}

}

int main() {
  check(pbr::pbr_disc_accepted("RPBE01") && pbr::pbr_disc_accepted("RPBP01"), "Battle Revolution: USA and Europe taken");
  check(!pbr::pbr_disc_accepted("RPBJ01") && !pbr::pbr_disc_accepted("GXXE01") && !pbr::pbr_disc_accepted(""),
        "Battle Revolution: Japan, other games and nothing refused");

  const std::vector<std::string> english = pbr::gen4_lang_keys("move_name");
  check(english.size() == 113, "the converter knows 113 English Gen 4 move names (" + std::to_string(english.size()) + ")");
  std::vector<std::string> other;
  for (size_t i = 0; i < 113; i++) other.push_back("MOT" + std::to_string(i));
  std::vector<std::string> empty(113, "");

  {
    MemDisc d = disc_with("RPBE01", {{"mes_common.fsys", {bank(english)}}, {"mes_common_f.fsys", {bank(empty)}}});
    pbr::PbrData p(d);
    check(bank_line(p).find("mes_common.fsys#1 ") != std::string::npos, "USA layout: mes_common.fsys member 1 (" + bank_line(p) + ")");
    check(p.move_name(355) == english[0] && p.species_name(1) == "word", "USA layout: names read from that bank");
  }
  {
    MemDisc d = disc_with("RPBP01", {{"mes_common.fsys", {bank(other)}}, {"mes_common_e.fsys", {bank(english)}},
                                    {"mes_common_g.fsys", {bank(other)}}});
    pbr::PbrData p(d);
    check(bank_line(p).find("mes_common_e.fsys#1 ") != std::string::npos, "English in mes_common_e.fsys: taken (" + bank_line(p) + ")");
  }
  {
    MemDisc d = disc_with("RPBP01", {{"mes_common.fsys", {bank(other), bank(other), bank(english)}}});
    pbr::PbrData p(d);
    check(bank_line(p).find("mes_common.fsys#3 ") != std::string::npos, "English as member 3: taken (" + bank_line(p) + ")");
  }
  {
    MemDisc d = disc_with("RPBP01", {{"mes_common_f.fsys", {bank(other)}}, {"mes_common_uk.fsys", {bank(english)}}});
    pbr::PbrData p(d);
    check(bank_line(p).find("mes_common_uk.fsys#1 ") != std::string::npos, "English in another mes_common_*.fsys: taken");
  }
  {
    std::vector<std::string> almost = english;
    almost[7] = "Not A Move";
    MemDisc d = disc_with("RPBP01", {{"mes_common.fsys", {bank(almost)}}});
    bool refused = false;
    std::string msg;
    try {
      pbr::PbrData p(d);
    } catch (const pbr::Fail& f) {
      refused = f.code == 2;
      msg = f.what();
    }
    check(refused && msg.find("112 of 113") != std::string::npos && msg.find("Not A Move") != std::string::npos,
          "112 of 113 English names: refused (exit code 2), the message lists what was found: " + msg);
  }
  {
    MemDisc d = disc_with("RPBJ01", {{"mes_common.fsys", {bank(other), std::vector<std::string>(100, "x")}}});
    bool refused = false;
    std::string msg;
    try {
      pbr::PbrData p(d);
    } catch (const pbr::Fail& f) {
      refused = f.code == 2;
      msg = f.what();
    }
    check(refused && msg.find("0 of 113") != std::string::npos && msg.find("too few") != std::string::npos,
          "no English bank: refused, the message lists every bank: " + msg);
  }
  {
    MemDisc d = disc_with("RPBP01", {});
    bool refused = false;
    try {
      pbr::PbrData p(d);
    } catch (const pbr::Fail& f) {
      refused = f.code == 2 && std::string(f.what()).find("no mes_common") != std::string::npos;
    }
    check(refused, "no message bank: refused");
  }
  auto refused_with = [](const std::string& sha1, const char* words) {
    try {
      pbr::require_plain_xd_dol(sha1);
    } catch (const pbr::Fail& f) {
      return f.code == 2 && std::string(f.what()).find(words) != std::string::npos;
    }
    return false;
  };
  {
    bool ok = true;
    try {
      pbr::require_plain_xd_dol(pbr::XD_MAIN_DOL_SHA1);
      pbr::require_plain_xd_dol("");
    } catch (const std::exception&) {
      ok = false;
    }
    check(ok, "XD disc: the plain game's main.dol (and a source without one) taken");
  }
  check(refused_with(pbr::XG_MAIN_DOL_SHA1, "is Pokemon XG") && refused_with(pbr::XG_MAIN_DOL_SHA1, "choose it on the Disc page"),
        "XD disc: XG's main.dol refused, the message says what to do");
  check(refused_with("0123456789abcdef0123456789abcdef01234567", "not the plain, unchanged Pokemon XD") &&
            refused_with("0123456789abcdef0123456789abcdef01234567", "choose it on the Disc page"),
        "XD disc: any other main.dol (another XG version, a changed copy) refused, the message says what to do");
  {
    MemDisc xd("GXXE01");
    pbr::FsMember m;
    m.word0 = 0x1200;
    m.type = 15;
    m.name = "made_up";
    m.packed = true;
    m.size = 100;
    m.data = std::vector<uint8_t>(18, 0);
    std::memcpy(m.data.data(), "LZSS", 4);
    put32(m.data, 4, 100);
    m.data[16] = 0xFF;
    m.data[17] = 0x41;
    xd.files_["pkx_made_up.fsys"] = pbr::pack_build_fsys(0x77, {m});
    MemDisc br("RPBE01");
    std::string msg;
    bool refused = false;
    try {
      pbr::read_pairs(br, xd);
    } catch (const pbr::Fail& f) {
      refused = f.code == 2;
      msg = f.what();
    }
    check(refused && msg.find("not the plain, unchanged Pokemon XD") != std::string::npos && msg.find("pkx_made_up.fsys") != std::string::npos,
          "XD disc: a model archive that does not unpack is a changed disc (exit code 2): " + msg);
  }
  std::printf("%s (%d failed)\n", failures ? "FAILED" : "ALL OK", failures);
  return failures ? 1 : 0;
}
