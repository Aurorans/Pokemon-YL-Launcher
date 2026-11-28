#include <xd_learnsets.h>
#include <xd_randomizer.h>

#include <algorithm>
#include <cstdio>
#include <string>

namespace xl = xd::learnsets;

static bool sOk = true;
static void check(bool cond, const std::string& what) {
  std::printf("%s %s\n", cond ? "ok  " : "FAIL", what.c_str());
  if (!cond) sOk = false;
}

using Row = std::vector<std::pair<uint32_t, uint32_t>>;
static bool Has(const Row& r, uint32_t level, uint32_t move) { return std::find(r.begin(), r.end(), std::make_pair(level, move)) != r.end(); }
static bool HasMove(const Row& r, uint32_t move) {
  return std::any_of(r.begin(), r.end(), [&](const auto& e) { return e.second == move; });
}
static const xl::Raw* Find(const std::vector<xl::Raw>& v, uint16_t nat) {
  for (const xl::Raw& r : v) if (r.national == nat) return &r;
  return nullptr;
}

int main() {
  constexpr uint32_t kGrowl = 45, kBite = 44, kSwift = 129, kBabyDollEyes = 608, kQuickAttack = 98, kWaterGun = 55;
  const xl::Moves gen4Only{true, false}, all{true, true}, none{false, false};

  check(xl::GameRow(1) == 1 && xl::GameRow(133) == 133 && xl::GameRow(251) == 251, "species 1-251: the game's row is the national number");
  check(xl::GameRow(252) == 277 && xl::GameRow(386) == 410, "Treecko is row 277, Deoxys row 410 (the Gen 3 internal order)");
  check(xl::GameRow(387) == 0 && std::string(xl::Name(387)) == "Turtwig" && xl::GameRow(494) == 0, "Gen 4 species: by name (pack rows)");
  check(xl::GameRow(438) == 413 && xl::GameRow(446) == 414, "Bonsly and Munchlax: XD's own rows 413 / 414");

  std::vector<xl::Raw> g5, g6, b7, none7;
  check(xl::BuiltIn(5, g5) && g5.size() == 493 && xl::BuiltIn(6, g6) && g6.size() == 493, "Gen 5 and Gen 6: 493 lists each");
  check(xl::BuiltIn(7, b7) && b7.size() == 493, "Gen 7 is built in too (the fallback for a pack without learnsets_gen7.txt): 493 lists");
  check(!xl::BuiltIn(3, none7) && none7.empty(), "Gen 3 has no built-in lists");
  {
    const xl::Raw* charmeleon = Find(b7, 5);
    const xl::Raw* charizard = Find(b7, 6);
    check(charmeleon != nullptr && charmeleon->evoLevel == 16 && charizard != nullptr && charizard->evoLevel == 36 && Find(b7, 1)->evoLevel == 0,
          "built-in Gen 7: the evolution levels (Charmeleon 16, Charizard 36, Bulbasaur none)");
    const xl::Raw* eevee = Find(b7, 133);
    check(eevee != nullptr && Has(xl::Build(*eevee, gen4Only), 1, kGrowl) && !Has(xl::Build(*eevee, gen4Only), 16, kGrowl), "built-in Gen 7 Eevee: Growl at 1, not at 16");
    std::string text = "format 1\n";
    for (const xl::Raw& r : b7) {
      text += std::to_string(r.national) + " " + std::to_string(r.evoLevel);
      for (const auto& e : r.entries) text += " " + std::to_string(e.first) + ":" + std::to_string(e.second);
      text += "\n";
    }
    std::vector<xl::Raw> back;
    std::string err;
    check(xl::ParseGen7(text, back, err) && back.size() == b7.size(), "the built-in Gen 7 table written as a pack file reads back: " + err);
    bool same = back.size() == b7.size();
    for (size_t i = 0; same && i < b7.size(); i++) same = back[i].national == b7[i].national && back[i].evoLevel == b7[i].evoLevel && back[i].entries == b7[i].entries;
    check(same, "...and is the same lists (pack file or built-in table: the same game)");
  }
  for (const auto* list : {&g5, &g6}) {
    const xl::Raw* eevee = Find(*list, 133);
    check(eevee != nullptr, "Eevee has a list");
    if (eevee == nullptr) continue;
    const Row r = xl::Build(*eevee, gen4Only);
    check(!Has(r, 16, kGrowl), "Eevee: no Growl at 16 (that is XD's own list)");
    check(Has(r, 17, kBite), "Eevee: Bite at 17");
    check(r.size() <= 20, "at most 20 entries");
  }
  {
    const Row r6 = xl::Build(*Find(g6, 133), gen4Only);
    check(!HasMove(r6, kBabyDollEyes + 20), "Gen 6 Eevee without the Gen 5-7 moves: Baby-Doll Eyes left out");
    const Row r6all = xl::Build(*Find(g6, 133), all);
    check(Has(r6all, 9, kBabyDollEyes + 20), "...and with them: Baby-Doll Eyes at 9 (game row 628)");
  }

  std::string text = "format 1\n# test\n";
  for (int n = 1; n <= 493; n++) {
    if (n == 133) text += "133 0 1:343 1:270 1:45 1:33 1:39 5:28 9:608 13:98 17:44 17:129 20:287 25:36 29:204 33:226 37:38 41:387 45:376\n";
    else if (n == 134) text += "134 0 0:55 1:55 1:270 1:33 1:39 5:28 9:608 13:98 17:352 20:62 25:392 29:151 33:114 37:330 41:387 45:56\n";
    else if (n == 6) text += "6 36 0:17 1:17 1:394 1:257 1:337 1:421 1:403 1:10 1:45 1:52 7:52 10:108 17:82 21:184 28:424 32:481 41:163 47:53 56:83 62:517 71:257 77:394\r\n";
    else text += std::to_string(n) + " 0 1:33\n";
  }
  text += "494 0 1:33\n";
  std::vector<xl::Raw> g7;
  std::string error;
  check(xl::ParseGen7(text, g7, error) && g7.size() == 493, "the pack file reads (CRLF too; species past 493 skipped): " + error);
  {
    const Row r = xl::Build(*Find(g7, 133), gen4Only);
    check(!Has(r, 16, kGrowl) && Has(r, 1, kGrowl), "Gen 7 Eevee: Growl at 1, not at 16");
    check(Has(r, 17, kBite) && Has(r, 17, kSwift), "Gen 7 Eevee: Bite and Swift at 17");
    check(Has(r, 13, kQuickAttack) && !HasMove(r, kBabyDollEyes + 20), "Gen 7 Eevee: Quick Attack 13; Baby-Doll Eyes left out without the Gen 5-7 moves");
    check(Has(r, 41, 387 + 20) && Has(r, 45, 376 + 20) && Has(r, 37, 38), "Gen 4 moves (Last Resort, Trump Card) become game rows +20, Gen 3 moves (Double-Edge) stay");
  }
  {
    const Row r = xl::Build(*Find(g7, 134), gen4Only);
    check(Has(r, 1, kWaterGun) && std::count_if(r.begin(), r.end(), [](auto& e) { return e.second == 55; }) == 1,
          "Vaporeon: the evolution move (level 0, by a stone) is level 1, listed once");
  }
  {
    const Row r = xl::Build(*Find(g7, 6), all);
    check(Has(r, 36, 17) && !Has(r, 1, 17), "Charizard: Wing Attack (an evolution move, level 0) at 36, Charmeleon's evolution level; its level-1 copy goes");
    check(Has(r, 77, 394 + 20) && !Has(r, 1, 394 + 20), "a move listed twice keeps its highest level (Flare Blitz 77)");
    check(r.size() <= 20, "Charizard: at most 20 entries");
    check(std::is_sorted(r.begin(), r.end(), [](auto& a, auto& b) { return a.first < b.first; }), "the row is in level order");
  }
  check(xl::Build(*Find(g7, 6), none).size() < xl::Build(*Find(g7, 6), all).size(), "fewer moves without the packs' moves");

  {
    xl::Raw big;
    big.national = 1;
    for (int k = 0; k < 6; k++) big.entries.push_back({1, static_cast<uint16_t>(1 + k)});
    for (int k = 0; k < 24; k++) big.entries.push_back({static_cast<uint8_t>(2 + k), static_cast<uint16_t>(10 + k)});
    const Row r = xl::Build(big, none);
    check(r.size() == 20, "30 moves -> 20");
    check(r[0] == std::make_pair(1u, 1u) && r[3] == std::make_pair(1u, 4u), "the first 4 (level 1) stay");
    check(r[4] == std::make_pair(10u, 18u) && r[19] == std::make_pair(25u, 33u), "then the last 16 (the highest levels)");
  }
  {
    xl::Raw odd;
    odd.national = 1;
    odd.entries = {{1, 33}, {5, 999}, {7, 470}, {150, 33}, {9, 0}};
    const Row r = xl::Build(odd, gen4Only);
    check(r.size() == 1 && r[0] == std::make_pair(1u, 33u), "moves past 728, Gen 5-7 moves without their pack, level 150 and move 0 are left out");
  }
  std::vector<xl::Raw> bad;
  check(!xl::ParseGen7("", bad, error), "an empty file is refused");
  check(!xl::ParseGen7("format 2\n1 0 1:33\n", bad, error), "another format is refused");
  check(!xl::ParseGen7("format 1\n1 0 1:33\n", bad, error), "a file without all 493 species is refused");
  check(!xl::ParseGen7("format 1\n1 0 1-33\n", bad, error), "a broken entry is refused");

  const auto& sc = xd::randomizer::GetSchema();
  engine::randomizer::Settings s;
  check(s.Get(sc, "learnsets") == 0, "the randomizer's \"learnsets\" switch is 0 (the game's own lists) by default");
  check(xd::randomizer::CodeFor(xd::randomizer::Style::Classic, 7) == "XDR2-2A22-2222-2222-23ZZ-VQ24-SQ2", "Classic seed 7: the same code as before");
  s.Set(sc, "learnsets", 3);
  const std::string code7 = engine::randomizer::EncodeCode(sc, s);
  check(xd::randomizer::CodeVersionOf(code7) == 10 && xd::randomizer::CodeLearnsetGen(code7) == 7, "a code with the Gen 7 lists is version 10 and says Gen 7");
  check(xd::randomizer::CodeLearnsetGen(xd::randomizer::CodeFor(xd::randomizer::Style::Classic, 7)) == 0, "an older code: the game's own lists");

  std::printf(sOk ? "ALL PASSED\n" : "FAILED\n");
  return sOk ? 0 : 1;
}
