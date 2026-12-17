
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "n3ds_draw.h"

namespace fs = std::filesystem;
using namespace n3ds;

static int g_fail = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); g_fail++; } } while (0)


static std::string item_of(int n) { return "pokemon:" + std::to_string(n) + ":" + std::to_string(n); }
static int num_of(const std::string& item) { return std::atoi(item.c_str() + 8); }

struct World {
  fs::path out;
  std::set<int> crash;
  std::set<int> fail;
  std::set<int> flaky;
  std::vector<std::vector<int>> calls;
  int asked(int n) const { int c = 0; for (auto& v : calls) for (int x : v) if (x == n) c++; return c; }
  int run(const std::vector<std::string>& items, const std::string&) {
    std::vector<int> ns;
    for (auto& i : items) ns.push_back(num_of(i));
    calls.push_back(ns);
    bool failed = false;
    for (int n : ns) {
      std::ofstream(out / "draw.current", std::ios::binary | std::ios::trunc) << n << "\n";
      if (crash.count(n) || (flaky.count(n) && ns.size() > 1)) return 139;
      if (fail.count(n)) { failed = true; continue; }
      std::ofstream(out / (std::to_string(n) + ".png"), std::ios::binary) << "x";
    }
    return failed ? 2 : 0;
  }
};

static DrawArgs args_for(World& w, const fs::path& dir, int rounds) {
  DrawArgs d;
  d.out = w.out.string();
  d.giveup_file = (dir / "giveup.txt").string();
  d.crash_note = (dir / "draw_crash.txt").string();
  d.max_rounds = rounds;
  d.run = [&w](const std::vector<std::string>& items, const std::string& tag) { return w.run(items, tag); };
  return d;
}

static void make_list(int count, std::vector<std::string>& items, std::vector<std::string>& names) {
  for (int n = 1; n <= count; n++) { items.push_back(item_of(n)); names.push_back(std::to_string(n) + ".png"); }
}

int main(int argc, char** argv) {
  const fs::path root = fs::path(argc > 1 ? argv[1] : "usum_draw_test_work");
  std::error_code ec;
  fs::remove_all(root, ec);


  {
    const fs::path dir = root / "a";
    World w;
    w.out = dir / "render";
    fs::create_directories(w.out);
    w.crash = {5, 17, 33};
    w.fail = {8};
    w.flaky = {20};
    std::vector<std::string> items, names;
    make_list(40, items, names);
    DrawArgs d = args_for(w, dir, 10);
    auto missing = draw_items(d, items, names, "f", 1);
    std::set<std::string> m(missing.begin(), missing.end());
    CHECK(m == std::set<std::string>({"5.png", "8.png", "17.png", "33.png"}));
    CHECK(fs::exists(w.out / "20.png"));
    auto g = read_giveup(d.giveup_file);
    CHECK(g.size() == 4 && g["5.png"] == 'x' && g["8.png"] == 'x' && g["17.png"] == 'x' && g["33.png"] == 'x');
    for (int n : {5, 8, 17, 20, 33}) { int alone = 0; for (auto& v : w.calls) if (v.size() == 1 && v[0] == n) alone++; CHECK(alone == 1); }
    CHECK(w.asked(5) == 2 && w.asked(17) == 3 && w.asked(33) == 5);
    CHECK(w.calls.size() < 16);
    CHECK(fs::exists(dir / "draw_crash.txt"));

    World w2;
    w2.out = w.out;
    w2.crash = w.crash; w2.fail = w.fail;
    DrawArgs d2 = args_for(w2, dir, 10);
    auto missing2 = draw_items(d2, items, names, "f", 1);
    CHECK(w2.calls.empty());
    CHECK(missing2.size() == 4);
  }


  {
    const fs::path dir = root / "b";
    World w;
    w.out = dir / "render";
    fs::create_directories(w.out);
    w.crash = {3};
    std::ofstream(dir / "giveup.txt", std::ios::binary) << "3.png\t1\n4.png\t1\n";
    std::vector<std::string> items, names;
    make_list(6, items, names);
    DrawArgs d = args_for(w, dir, 10);
    auto missing = draw_items(d, items, names, "f", 1);
    CHECK(missing.size() == 1 && missing[0] == "3.png");
    CHECK(w.calls.size() == 3);
    CHECK(w.calls[0] == (std::vector<int>{1, 2, 5, 6}));
    CHECK(w.asked(3) == 1 && w.asked(4) == 1);
    auto g = read_giveup(d.giveup_file);
    CHECK(g.size() == 1 && g["3.png"] == 'x');
  }


  {
    const fs::path dir = root / "c";
    World w;
    w.out = dir / "render";
    fs::create_directories(w.out);
    for (int n = 3; n <= 90; n += 3) w.crash.insert(n);
    std::vector<std::string> items, names;
    make_list(90, items, names);
    DrawArgs d = args_for(w, dir, 400);
    auto missing = draw_items(d, items, names, "f", 1);
    CHECK(missing.size() == 30);
    for (int n = 1; n <= 90; n++) CHECK(fs::exists(w.out / (std::to_string(n) + ".png")) == (n % 3 != 0));
    auto g = read_giveup(d.giveup_file);
    CHECK(g.size() == 30);
    for (auto& kv : g) CHECK(kv.second == 'x');
    CHECK(w.calls.size() == 30 + 30);
  }


  {
    const fs::path dir = root / "d";
    World w;
    w.out = dir / "render";
    fs::create_directories(w.out);
    w.crash = {2};
    std::vector<std::string> items, names;
    make_list(10, items, names);
    DrawArgs d = args_for(w, dir, 10);
    d.cancelled = [&w]() { return !w.calls.empty(); };
    draw_items(d, items, names, "f", 1);
    CHECK(w.calls.size() == 1);
  }


  {
    const fs::path dir = root / "e";
    World w;
    w.out = dir / "render";
    fs::create_directories(w.out);
    w.crash = {2};
    std::vector<std::string> items, names;
    make_list(10, items, names);
    DrawArgs d = args_for(w, dir, 1);
    d.max_chars = 3 * (item_of(1).size() + 1);
    auto missing = draw_items(d, items, names, "f", 1);
    CHECK(w.calls.size() == 4);
    CHECK(w.calls[0] == (std::vector<int>{1, 2, 3}) && w.calls[3] == (std::vector<int>{10}));
    CHECK(!fs::exists(dir / "giveup.txt") && !fs::exists(dir / "draw_crash.txt"));
    CHECK(missing.size() == 2 && missing[0] == "2.png" && missing[1] == "3.png");
  }

  std::printf(g_fail == 0 ? "usum_draw_test: all passed\n" : "usum_draw_test: %d FAILED\n", g_fail);
  fs::remove_all(root, ec);
  return g_fail == 0 ? 0 : 1;
}
