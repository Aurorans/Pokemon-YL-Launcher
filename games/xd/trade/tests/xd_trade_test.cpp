#include <xd_trade.h>

#include <cstdio>
#include <cstring>
#include <string>

using xd::legality::Rules;
using xd::save::Pokemon;
using xd::trade::ShadowState;
using xd::trade::Trader;

namespace {

bool sOk = true;
void check(bool cond, const std::string& what) {
  std::printf("%s %s\n", cond ? "ok  " : "FAIL", what.c_str());
  sOk &= cond;
}

Rules makeRules() {
  Rules r;
  r.vanillaSpecies = 2;
  r.vanillaMoves = 4;
  r.vanillaItems = 2;
  r.species.resize(2);
  r.moves.resize(4);
  r.items.resize(2);
  r.expCurves.resize(1);
  for (int l = 0; l <= 100; l++) r.expCurves[0][static_cast<size_t>(l)] = static_cast<uint32_t>(l * l * l);
  for (size_t i = 1; i < r.moves.size(); i++) r.moves[i].exists = true;
  r.items[1].exists = true;
  auto& s1 = r.species[1];
  s1.exists = true;
  s1.growth = 0;
  s1.abilities[0] = 5;
  for (int i = 0; i < 6; i++) s1.baseStats[i] = 50;
  s1.levelUp = {{1, 1}, {10, 2}, {30, 3}};
  return r;
}

Pokemon good(const Rules& r) {
  Pokemon p;
  std::memset(p.raw.data(), 0, p.raw.size());
  p.species = 1;
  p.level = 20;
  p.exp = 8000;
  p.pid = 12345;
  p.moves[0].id = 1;
  p.moves[1].id = 2;
  p.metLevel = 5;
  for (int i = 0; i < 6; i++) {
    p.ivs[static_cast<size_t>(i)] = 15;
    p.evs[static_cast<size_t>(i)] = 0;
  }
  std::array<uint16_t, 6> st{};
  xd::legality::ExpectedStats(r, p, st);
  p.stats = st;
  p.hp = st[0];
  return p;
}

Pokemon shinyShadow(const Rules& r, uint16_t row) {
  Pokemon p = good(r);
  p.pid = 0x00070007;
  std::array<uint16_t, 6> st{};
  xd::legality::ExpectedStats(r, p, st);
  p.stats = st;
  p.hp = st[0];
  p.shadowId = row;
  return p;
}

class OpenJudge : public Trader {
 public:
  explicit OpenJudge(const xd::trade::Config& c) : Trader(c) {}
  xd::trade::Verdict For(const Pokemon& p, ShadowState sh, bool note) const { return JudgeFor(p, sh, note); }
};

void show(const char* what, const xd::trade::Verdict& v) { std::printf("     %s: %s%s\n", what, v.ok ? "ok" : "refused: ", v.text.c_str()); }

}

int main() {
  const Rules r = makeRules();
  {
    const Pokemon p = good(r);
    const auto v = Trader::Judge(r, p, ShadowState::Never);
    show("never a Shadow Pokemon", v);
    check(v.ok, "a Pokemon that never was a Shadow Pokemon: may be traded");
  }
  {
    Pokemon p = good(r);
    p.shadowId = 95;
    const auto un = Trader::Judge(r, p, ShadowState::Unpurified);
    show("Shadow row 95, not purified", un);
    check(!un.ok && un.text.find("until it is purified") != std::string::npos, "an un-purified Shadow Pokemon: refused (until it is purified)");
    const auto pu = Trader::Judge(r, p, ShadowState::Purified);
    show("Shadow row 95, purified", pu);
    check(pu.ok, "a purified Shadow Pokemon (row 95): may be traded");
  }
  {
    Pokemon p = good(r);
    p.shadowId = 150;
    const auto pu = Trader::Judge(r, p, ShadowState::Purified);
    show("Shadow row 150, purified", pu);
    check(pu.ok, "a purified More Shadow Pokemon past row 127: may be traded");
    const auto un = Trader::Judge(r, p, ShadowState::Unpurified);
    check(!un.ok, "an un-purified one past row 127: refused");
    const auto never = Trader::Judge(r, p, ShadowState::Never);
    show("Shadow row 150, state unknown", never);
    check(!never.ok, "a row past 127 whose state the sender could not read: refused");
  }
  {
    Pokemon p = good(r);
    p.shadowId = 95;
    p.raw[0] = 0;
    p.species = 0;
    check(!Trader::Judge(r, p, ShadowState::Purified).ok, "an empty place: refused");
  }
  for (const uint16_t row : {uint16_t(95), uint16_t(150)}) {
    const Pokemon p = shinyShadow(r, row);
    const std::string at = " (row " + std::to_string(row) + ")";
    check(p.IsShiny(), "the made-up record is shiny" + at);
    const auto plain = Trader::Judge(r, p, ShadowState::Purified);
    show("purified shiny Shadow, no note", plain);
    check(!plain.ok && plain.text.find("can't be shiny") != std::string::npos, "a purified shiny Shadow Pokemon without the option: refused (the plain rule)" + at);
    const auto withOption = Trader::Judge(r, p, ShadowState::Purified, true);
    show("purified shiny Shadow, option on", withOption);
    check(withOption.ok, "a purified shiny Shadow Pokemon of a playthrough with \"Shadow Pokemon can be shiny\": may be traded" + at);
    const auto unpurified = Trader::Judge(r, p, ShadowState::Unpurified, true);
    check(!unpurified.ok, "an un-purified shiny Shadow Pokemon, option on: still refused" + at);
    check(Trader::Notes(false, true, p, ShadowState::Purified) == xd::trade::kNoteShinyShadow, "notes: purified + shiny + option = kNoteShinyShadow" + at);
    check(Trader::Notes(true, true, p, ShadowState::Purified) == (xd::trade::kNoteShinyShadow | xd::trade::kNoteCheats), "notes: with the cheat mark too" + at);
    check(Trader::Notes(false, false, p, ShadowState::Purified) == 0, "notes: option off = no note" + at);
    check(Trader::Notes(false, true, p, ShadowState::Unpurified) == 0, "notes: not purified = no note" + at);
    xd::trade::Config cfg;
    cfg.rules = &r;
    cfg.originalRules = &r;
    cfg.original = true;
    const OpenJudge original(cfg);
    check(!original.For(p, ShadowState::Purified, true).ok, "a save that plays the original game: refused even with the note" + at);
    xd::trade::Config enhanced;
    enhanced.rules = &r;
    check(OpenJudge(enhanced).For(p, ShadowState::Purified, true).ok, "an Enhanced save: taken with the note" + at);
  }
  check(Trader::Notes(false, true, good(r), ShadowState::Never) == 0, "notes: a Pokemon that never was a Shadow Pokemon = no note");
  {
    const Pokemon p = shinyShadow(r, 95);
    for (int notes = 0; notes < 6; notes++) {
      xd::trade::Bytes w(p.raw.begin(), p.raw.end());
      w.push_back(static_cast<uint8_t>(ShadowState::Purified));
      w.push_back(static_cast<uint8_t>(notes));
      Pokemon out;
      ShadowState sh;
      check(Trader::Parse(w, out, sh) == (notes <= 3), "wire with notes " + std::to_string(notes) + (notes <= 3 ? ": read" : ": refused"));
    }
  }
  std::printf("%s\n", sOk ? "PASS" : "FAILED");
  return sOk ? 0 : 1;
}
