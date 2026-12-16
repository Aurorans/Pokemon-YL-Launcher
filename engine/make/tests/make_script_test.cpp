#include <make_script.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace engine::make;

namespace {

bool sOk = true;

void check(bool cond, const std::string& what) {
  std::printf("%s %s\n", cond ? "ok  " : "FAIL", what.c_str());
  sOk &= cond;
}

bool Contains(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

std::string ReadAll(const fs::path& p) {
  std::ifstream in(p, std::ios::binary);
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

void WriteAll(const fs::path& p, const std::string& text) {
  fs::create_directories(p.parent_path());
  std::ofstream f(p, std::ios::binary);
  f << text;
}

struct Fixture {
  fs::path root;
  std::vector<std::string> said, logged;
  explicit Fixture(const std::string& name) {
    root = fs::temp_directory_path() / ("make_script_test_" + name);
    fs::remove_all(root);
    fs::create_directories(root / "mod" / "make");
  }
  ~Fixture() {
    std::error_code ec;
    fs::remove_all(root, ec);
  }
  Env MakeEnv(const std::string& code, const std::string& outName = "made") {
    WriteAll(root / "mod" / "make" / "make.luau", code);
    WriteAll(root / "mod" / "make" / "plan.txt", "plan text\n");
    WriteAll(root / "secret.txt", "not the mod's");
    Env e;
    e.modFolder = root / "mod";
    e.outFolder = root / "mod" / outName;
    e.script = "make/make.luau";
    e.modId = "test-mod";
    e.modVersion = "1.2";
    e.modName = "Test mod";
    e.modGame = "GXXE01";
    e.disc.id = "GXXE01";
    e.disc.dolSha1 = "abcd";
    e.disc.read = [](const std::string& name, std::vector<uint8_t>& bytes) {
      if (name == "a.bin") {
        bytes = {0, 1, 2, 3, 255, 0, 9};
        return true;
      }
      return false;
    };
    e.disc.list = [] { return std::vector<std::string>{"b/two.bin", "a.bin", "b/one.bin"}; };
    e.say = [this](const std::string& l) { said.push_back(l); };
    e.log = [this](const std::string& l) { logged.push_back(l); };
    return e;
  }
};

Result RunCode(Fixture& f, const std::string& code, Env* envOut = nullptr) {
  Env e = f.MakeEnv(code);
  if (envOut != nullptr) *envOut = e;
  return Run(e);
}

}

int main() {
  {
    Fixture f("good");
    const Result r = RunCode(f, R"(
need_make_api(1)
local d = disc.read("a.bin")
assert(d ~= nil and #d == 7)
assert(disc.read("nothing.bin") == nil)
assert(disc.id() == "GXXE01" and disc.dol_sha1() == "abcd")
local names = disc.list("b/")
assert(#names == 2 and names[1] == "b/one.bin")
assert(mod.read("make/plan.txt") == "plan text\n")
assert(mod.read("make/absent.txt") == nil)
assert(be32(d, 0) == 0x00010203)
assert(put_be32(0x01020304) == "\1\2\3\4")
progress(1, 2, "first")
out.write("rooms/x/#5.bin", d)
progress(2, 2, "second")
out.write("rooms/x/#5.bin", d .. d)
result_info{count = 1, unit = "room", units = "rooms", description = "made by the test"}
)");
    check(r.ok, "a good make script runs: " + r.error);
    check(r.made == 2, "two files made (the file and mod.json)");
    check(ReadAll(f.root / "mod" / "made" / "rooms" / "x" / "#5.bin").size() == 14, "the second write replaced the first");
    const std::string mj = ReadAll(f.root / "mod" / "made" / "mod.json");
    check(Contains(mj, "\"version\": \"1.2\"") && Contains(mj, "\"count\": 1") && Contains(mj, "made by the test"), "mod.json made with the mod's version and the info");
    check(f.said.size() == 2 && f.said[0] == "progress 1 2 first", "progress lines come through");
    check(!fs::exists(f.root / "mod" / "made.tmp"), "no .tmp folder left");
  }
  {
    Fixture f("det");
    const std::string code = "out.write('a.bin', disc.read('a.bin') .. 'x')\nfor i = 1, 5 do out.write('d/' .. i, string.rep('z', i)) end";
    Env a = f.MakeEnv(code, "made1");
    Env b = f.MakeEnv(code, "made2");
    check(Run(a).ok && Run(b).ok, "two runs");
    bool same = true;
    for (const char* n : {"a.bin", "d/1", "d/5", "mod.json"}) same &= ReadAll(f.root / "mod" / "made1" / n) == ReadAll(f.root / "mod" / "made2" / n);
    check(same, "same disc + same script = same bytes");
  }
  for (const char* bad : {"../evil.txt", "/abs.txt", "C:/x.txt", "C:x", "a\\b", "a/../../b", "a//b", ".", "nul", "con.txt", "a/", "", "x.", "d:\\y"}) {
    Fixture f("w");
    const std::string code = std::string("out.write(\"") + (std::string(bad) == "d:\\y" ? "d:\\\\y" : std::string(bad) == "a\\b" ? "a\\\\b" : bad) + "\", 'x')";
    const Result r = RunCode(f, code);
    check(!r.ok && r.code == 1, std::string("out.write refuses \"") + bad + "\": " + r.error);
    check(!fs::exists(f.root / "evil.txt") && !fs::exists(f.root / "mod" / "evil.txt") && !fs::exists(f.root / "mod" / "made"), "nothing written for the refused path");
  }
  for (const char* bad : {"../secret.txt", "/etc/passwd", "make/../../secret.txt", "C:/Windows/win.ini", "make\\\\plan.txt"}) {
    Fixture f("r");
    const Result r = RunCode(f, std::string("local s = mod.read('") + bad + "')\nout.write('x', 'y')");
    check(!r.ok, std::string("mod.read refuses \"") + bad + "\"");
  }
  {
    Fixture f("r2");
    const Result r = RunCode(f, "assert(disc.read('../../secret.txt') == nil)\nassert(disc.read('/etc/passwd') == nil)\nout.write('x','y')");
    check(r.ok, "the disc has no such file: nil, no way to the PC's files: " + r.error);
  }
  {
    Fixture f("sandbox");
    const Result r = RunCode(f, R"(
for _, n in ipairs({"io", "os", "require", "loadstring", "load", "dofile", "getfenv", "setfenv", "debug", "coroutine", "package", "newproxy", "pcall", "collectgarbage", "utf8", "buffer"}) do
  if _G[n] ~= nil or getfenv ~= nil then fail("sandbox leak: " .. n) end
end
if math.random ~= nil or os ~= nil then fail("clock or random") end
out.write("x", "y")
)");
    check(r.ok, "no io, os, require, load, debug, pcall, random: " + r.error);
  }
  {
    Fixture f("cap1");
    Env e = f.MakeEnv("out.write('big', string.rep('x', 2000))");
    e.caps.fileBytes = 1000;
    const Result r = Run(e);
    check(!r.ok && Contains(r.error, "bigger than"), "a file over the cap is refused: " + r.error);
  }
  {
    Fixture f("cap2");
    Env e = f.MakeEnv("for i = 1, 10 do out.write('f' .. i, string.rep('x', 400)) end");
    e.caps.totalBytes = 2000;
    const Result r = Run(e);
    check(!r.ok && Contains(r.error, "in all"), "more than the total cap is refused: " + r.error);
    check(!fs::exists(f.root / "mod" / "made"), "a refused run leaves no made folder");
  }
  {
    Fixture f("cap3");
    Env e = f.MakeEnv("for i = 1, 10 do out.write('f' .. i, 'x') end");
    e.caps.files = 5;
    const Result r = Run(e);
    check(!r.ok && Contains(r.error, "too many files"), "too many files is refused: " + r.error);
  }
  {
    Fixture f("cap4");
    const Result r = RunCode(f, "local s = 'x'\nfor i = 1, 40 do s = s .. s end\nout.write('big', s)");
    check(!r.ok, "a huge output is stopped (memory): " + r.error);
  }
  {
    Fixture f("loop");
    Env e = f.MakeEnv("while true do end");
    e.steps = 200000;
    const Result r = Run(e);
    check(!r.ok && Contains(r.error, "ran too long"), "an endless loop is stopped by the work budget: " + r.error);
    Env e2 = f.MakeEnv("local function f() return f() + 1 end\nf()");
    e2.steps = 200000;
    check(!Run(e2).ok, "endless recursion is stopped");
  }
  {
    Fixture f("mem");
    Env e = f.MakeEnv("local t = {}\nfor i = 1, 10000000 do t[i] = i end");
    e.memoryBytes = 4u << 20;
    const Result r = Run(e);
    check(!r.ok && Contains(r.error, "memory"), "too much memory is stopped: " + r.error);
  }
  {
    Fixture f("keep");
    Env ok = f.MakeEnv("out.write('old', 'old')");
    check(Run(ok).ok, "first make");
    Env bad = f.MakeEnv("out.write('new', 'new')\nerror('boom')");
    const Result r = Run(bad);
    check(!r.ok && Contains(r.error, "boom"), "an error stops the step: " + r.error);
    check(fs::exists(f.root / "mod" / "made" / "old") && !fs::exists(f.root / "mod" / "made" / "new") && !fs::exists(f.root / "mod" / "made.tmp"),
          "the old result is kept, nothing half made, no .tmp left");
  }
  {
    Fixture f("syntax");
    const Result r = RunCode(f, "this is not lua (");
    check(!r.ok && r.code == 1, "a syntax error is refused: " + r.error);
    const Result r2 = RunCode(f, std::string("\x1b") + "LuaQ binary");
    check(!r2.ok, "precompiled code is refused: " + r2.error);
  }
  {
    Fixture f("wrong");
    const Result r = RunCode(f, "if disc.id() ~= 'XXXX' then fail_disc('this is not XXXX') end");
    check(!r.ok && r.code == 2 && Contains(r.error, "not XXXX"), "fail_disc = code 2 (wrong disc): " + r.error);
    const Result r2 = RunCode(f, "fail('plain failure')");
    check(!r2.ok && r2.code == 1 && Contains(r2.error, "plain failure"), "fail = code 1");
  }
  {
    Fixture f("api");
    check(!RunCode(f, "need_make_api(99)").ok, "a script that needs a newer make interface stops");
    check(kMakeApi == 5 && RunCode(f, "need_make_api(5)\nout.write('x', 'y')").ok && RunCode(f, "need_make_api(4)\nout.write('x', 'y')").ok && RunCode(f, "need_make_api(3)\nout.write('x', 'y')").ok && RunCode(f, "need_make_api(2)\nout.write('x', 'y')").ok, "make interface 5 is offered and 1 / 2 scripts still run");
    check(RunCode(f, "need_make_api(5)\nlocal l = texture.list('x.fsys', 'garbage')\nout.write('n', tostring(#l))").ok, "texture.list of bytes that are no archive gives an empty list");
    Env e = f.MakeEnv("out.write('x', 'y')");
    e.makeApi = kMakeApi + 1;
    const Result r = Run(e);
    check(!r.ok && Contains(r.error, "update the port"), "mod.json make_api newer than the port's: refused: " + r.error);
  }
  {
    Fixture f("tools");
    check(!RunCode(f, "fsys.open('not an archive')").ok, "fsys.open refuses garbage");
    const Result r = RunCode(f, "tiga.edit('not a script', 'plan 1\\nend\\n')");
    check(!r.ok && r.error.find("tiga_edit") != std::string::npos, "tiga.edit refuses garbage: " + r.error);
    const Result r2 = RunCode(f, R"(
local bank = string.rep("\0", 16)
local b2 = msgbank.add(bank, 900000, {"Hello", "World {0}"})
assert(#b2 > #bank)
local texts = tiga.plan_texts("plan 1\ntext hello Hi there\ntext bye Bye\nend\n")
assert(#texts == 2 and texts[2] == "Bye")
out.write("bank", b2)
)");
    check(r2.ok, "msgbank.add and tiga.plan_texts work: " + r2.error);
  }
  {
    Fixture f("disc2");
    const std::string code = R"(
need_make_api(2)
assert(disc.has_extra("other") and not disc.has_extra("nothing"))
local o = disc.extra("other")
assert(o.id() == "GC6E01" and o.dol_sha1() == "ef01")
assert(o.read("o.bin") == "other disc" and o.read("a.bin") == nil)
assert(#o.list("") == 1 and o.list("")[1] == "o.bin")
assert(o.entries("o.bin") == nil)
assert(disc.read("a.bin") ~= nil)
out.write("x", o.read("o.bin"))
)";
    Env e = f.MakeEnv(code);
    DiscAccess other;
    other.id = "GC6E01";
    other.dolSha1 = "ef01";
    other.read = [](const std::string& name, std::vector<uint8_t>& bytes) {
      if (name != "o.bin") return false;
      bytes = {'o', 't', 'h', 'e', 'r', ' ', 'd', 'i', 's', 'c'};
      return true;
    };
    other.list = [] { return std::vector<std::string>{"o.bin"}; };
    e.extraDiscs["other"] = other;
    const Result r = Run(e);
    check(r.ok && ReadAll(f.root / "mod" / "made" / "x") == "other disc", "disc.extra: a named second disc, read only: " + r.error);
    Fixture g("disc2b");
    Env e2 = g.MakeEnv("local o = disc.extra('colosseum')\nout.write('x', 'y')");
    const Result r2 = Run(e2);
    check(!r2.ok && r2.code == 2 && Contains(r2.error, "colosseum") && Contains(r2.error, "none was given"), "disc.extra without that disc: wrong disc (code 2), a plain message: " + r2.error);
    Env e3 = g.MakeEnv("out.write('x', disc.extra('other').read('o.bin'))");
    e3.extraDiscs["other"] = other;
    check(Run(e3).ok, "the same script runs when the disc is given");
  }
  {
    Fixture f("work");
    Env e = f.MakeEnv("for i = 1, 100 do local d = disc.read('a.bin') end\nout.write('x', 'y')");
    e.workBudget = 300;
    const Result r = Run(e);
    check(!r.ok && Contains(r.error, "native work"), "reads past the native work budget are stopped: " + r.error);
    Env e2 = f.MakeEnv("for i = 1, 100 do local d = disc.read('a.bin') end\nout.write('x', 'y')");
    check(Run(e2).ok, "the default budget is plenty for the same script");
    Env e3 = f.MakeEnv("local s = string.rep('x', 4000)\nfor i = 1, 100 do local p = picture.fit(s, 10, 10) end\nout.write('x', 'y')");
    e3.workBudget = 1000;
    check(!Run(e3).ok, "a model / picture tool is charged too");
    Env e4 = f.MakeEnv("progress(1, 2, 'a')\nout.write('x', 'y')");
    e4.seconds = -1;
    const Result r4 = Run(e4);
    check(!r4.ok && Contains(r4.error, "ran longer"), "the time limit stops a run (a backstop): " + r4.error);
  }
  {
    Fixture f("pics");
    const std::string code = R"(
need_make_api(2)
local head = "FAC1" .. "\64\0\0\0" .. "\64\0\0\0" .. string.rep("\200\40\30\255", 64 * 64)
local pic = picture.fit(head, 40, 30, 840)
local size = picture.size(pic)
assert(size.width == 40 and size.height == 30)
local png = picture.png(pic)
assert(string.sub(png, 2, 4) == "PNG")
local empty = picture.fit("FAC1" .. "\4\0\0\0" .. "\4\0\0\0" .. string.rep("\0", 64), 40, 30)
assert(picture.size(empty).width == 0 and picture.png(empty) == nil)
assert(picture.size("garbage").width == 0)
assert(texture.find("x.fsys", "not an archive", "tex1_1x1_a_9", 1, 1) == nil)
local r = render.pictures{choices = {hero = "x"}, items = {{spec = "a:1", name = "p"}}, size = 128}
out.write("never", "1")
)";
    Env e = f.MakeEnv(code);
    const Result r = Run(e);
    check(!r.ok && Contains(r.error, "can't draw"), "picture tools work; render.pictures where the program can't draw: a plain message: " + r.error);
    Fixture g("pics2");
    const std::string code2 = R"(
local r = render.pictures{choices = {pick = "b"}, items = {{spec = "t:1", name = "a"}, {spec = "t:2", name = "b"}}, size = 128}
assert(r.ok and r.pictures.a == "pic-a" and r.pictures.b == "pic-b")
out.write("done", "1")
local bad = render.pictures{choices = {}, items = {{spec = "fail", name = "z"}}, size = 128}
assert(bad.ok == false and bad.why == "it did not draw")
local none = render.pictures{items = {}, size = 128}
assert(none.ok == false and none.why ~= nil)
)";
    Env e2 = g.MakeEnv(code2);
    std::vector<std::string> asked;
    e2.render = [&asked](const RenderRequest& rq, std::map<std::string, std::vector<uint8_t>>& pictures, std::string& why) {
      asked.push_back(rq.choices.empty() ? std::string() : rq.choices[0].first + "=" + rq.choices[0].second);
      if (rq.items[0].first == "fail") {
        why = "it did not draw";
        return false;
      }
      for (const auto& it : rq.items) {
        const std::string text = it.second == "a" ? "pic-a" : "pic-b";
        pictures[it.second] = std::vector<uint8_t>(text.begin(), text.end());
      }
      return true;
    };
    const Result r2 = Run(e2);
    check(r2.ok && asked.size() == 2 && asked[0] == "pick=b" && fs::exists(g.root / "mod" / "made" / "done"),
          "render.pictures hands the request to the program; a failure or a bad request is a result, not an end: " + r2.error);
  }
  {
    Fixture f("models");
    check(!RunCode(f, "model.retarget{body = 'x', body_name = 'b', donor = 'y', donor_key = '0000'}").ok, "model.retarget refuses garbage bytes");
    check(!RunCode(f, "model.retarget{body = 'x'}").ok, "model.retarget wants its fields");
    check(!RunCode(f, "need_make_api(4)\nmodel.graft_hair{model = 'x', donor = 'y'}").ok, "model.graft_hair refuses garbage bytes");
    check(RunCode(f, "need_make_api(4)\nmodel.graft_hair{model = 'x', donor = 'y', optional = true}\nout.write('x', 'y')").ok, "model.graft_hair with optional = true gives nil for a model it can not take apart");
    check(!RunCode(f, "need_make_api(4)\nmodel.graft_hair{model = 'x'}").ok, "model.graft_hair wants its fields");
    check(!RunCode(f, "model.part_map('x', 'b', 'y', '0000')").ok, "model.part_map refuses garbage bytes");
    check(!RunCode(f, "model.battle_aura('x', 'y')").ok, "model.battle_aura refuses garbage bytes");
    check(!RunCode(f, "model.battle_from_own('x', 'y', 'z', {1, 2, 3})").ok, "model.battle_from_own wants pairs");
  }
  std::printf("%s\n", sOk ? "ALL OK" : "FAILED");
  return sOk ? 0 : 1;
}
