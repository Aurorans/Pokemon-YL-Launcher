



#include "launcher_extra.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <thread>

namespace fs = std::filesystem;
namespace ex = launcher::extra;

static int sFailures = 0;
#define CHECK(cond)                                                                                                    \
  do {                                                                                                                 \
    if (!(cond)) {                                                                                                     \
      std::fprintf(stderr, "FAILED line %d: %s\n", __LINE__, #cond);                                                   \
      sFailures++;                                                                                                     \
    }                                                                                                                  \
  } while (0)
#define CHECK_EQ(a, b)                                                                                                 \
  do {                                                                                                                 \
    const std::string _a = (a), _b = (b);                                                                              \
    if (_a != _b) {                                                                                                    \
      std::fprintf(stderr, "FAILED line %d: %s\n  got:      [%s]\n  expected: [%s]\n", __LINE__, #a, _a.c_str(),     \
                   _b.c_str());                                                                                        \
      sFailures++;                                                                                                     \
    }                                                                                                                  \
  } while (0)

static void Write(const fs::path& file, const std::string& data) {
  std::error_code ec;
  fs::create_directories(file.parent_path(), ec);
  std::ofstream out(file, std::ios::binary);
  out << data;
}

static void SetEnv(const char* name, const char* value) {
#ifdef _WIN32
  _putenv_s(name, value);
#else
  setenv(name, value, 1);
#endif
}

static launcher::GameInfo::ExtraSource PbrSource() {
  launcher::GameInfo::ExtraSource s;
  s.id = "pbr";
  s.name = "Pokemon Battle Revolution (USA)";
  s.gameIds = {"RPBE01"};
  s.manifestId = "battle-revolution-models";
  s.converterStem = "pbr_models";
  s.converterFolder = "pbr_models";
  s.converterOverrideEnv = "XD_TEST_CONVERTER_OVERRIDE";
  s.converterArguments = {"--pbr-disc", "{disc}", "--xd-disc", "{game_disc}", "--out", "{out}"};
  return s;
}

static void TestLines() {
  using K = ex::Line::Kind;
  ex::Line l = ex::ParseLine("progress 3 400 Pidgeot (flying)\r");
  CHECK(l.kind == K::Progress && l.done == 3 && l.total == 400 && l.name == "Pidgeot (flying)");
  l = ex::ParseLine("progress 0 12 absol");
  CHECK(l.kind == K::Progress && l.done == 0 && l.total == 12 && l.name == "absol");
  l = ex::ParseLine("progress 5 9");
  CHECK(l.kind == K::Progress && l.name.empty());
  l = ex::ParseLine("done 380 8 123456789012\n");
  CHECK(l.kind == K::Done && l.converted == 380 && l.keptOriginal == 8 && l.totalBytes == 123456789012ull);
  l = ex::ParseLine("error The disc is damaged: read failed at 0x1000 ");
  CHECK(l.kind == K::Error && l.message == "The disc is damaged: read failed at 0x1000");
  CHECK(ex::ParseLine("error").kind == K::Error && ex::ParseLine("error").message.empty());
  CHECK(ex::ParseLine("progress x 3 a").kind == K::None);
  CHECK(ex::ParseLine("progress 1").kind == K::None);
  CHECK(ex::ParseLine("done 1 2").kind == K::None);
  CHECK(ex::ParseLine("progress -1 3 a").kind == K::None);
  CHECK(ex::ParseLine("loading library...").kind == K::None);
  CHECK(ex::ParseLine("").kind == K::None && ex::ParseLine("   ").kind == K::None);
  CHECK(ex::ParseLine("  progress 1 2 b").kind == K::Progress);

  CHECK_EQ(ex::ParseVersionOutput("pbr_models 1.2.0\n"), "1.2.0");
  CHECK_EQ(ex::ParseVersionOutput("1.10\r\n"), "1.10");
  CHECK_EQ(ex::ParseVersionOutput("pbr_models v2.0.1 (build 7)"), "2.0.1");
  CHECK_EQ(ex::ParseVersionOutput("pbr_models (stand-in)"), "");
  CHECK_EQ(ex::ParseVersionOutput(""), "");
}


static void TestGen57Pieces(const fs::path& root) {
  using K = ex::Line::Kind;
  ex::Line l = ex::ParseLine("stage faces 56 80\n");
  CHECK(l.kind == K::Stage && l.name == "faces" && l.done == 56 && l.total == 80);
  CHECK(ex::ParseLine("stage faces 56").kind == K::None);
  CHECK(ex::ParseLine("stage 12 56 80").kind == K::Stage);
  launcher::GameInfo::ExtraSource s = PbrSource();
  s.converterArguments = {"--gen57-pack", "{out3}", "--xd-exe", "{game_program}", "--data-folder", "{data}", "--out", "{out}"};
  const auto args = ex::ConverterArguments(s, "d", "g", fs::path("O1"), fs::path("O2"), fs::path("O3"), "C:\\game\\xd.exe", fs::path("C:\\data"));
  CHECK(args.size() == 8 && args[1] == "O3" && args[3] == "C:\\game\\xd.exe" && args[5] == "C:\\data" && args[7] == "O1");
  const fs::path out = root / "extra_assets" / "usum_gen57";
  CHECK(!ex::HasUnfinishedWork(out));
  Write(fs::path(out.string() + ".work") / "state.json", "{}");
  CHECK(ex::HasUnfinishedWork(out));
  fs::remove_all(fs::path(out.string() + ".work"));

  Write(out / "gen57.json", "{\"id\": \"ultra-sun-moon-gen57\", \"version\": 1, \"species\": 314}");
  ex::SecondStatus st = ex::ComputeSecondStatus(out, "gen57.json", "ultra-sun-moon-gen57", 1, "Gen 5-7 Pokemon", false);
  CHECK(st.kind == ex::SecondStatus::Kind::Ready && st.species == 314);
  st = ex::ComputeSecondStatus(out, "gen57.json", "ultra-sun-moon-gen57", 1, "Gen 5-7 Pokemon", true);
  CHECK(st.kind == ex::SecondStatus::Kind::OutOfDate);
  fs::remove_all(out);
}

static void TestTable() {
  const launcher::GameInfo::ExtraSource s = PbrSource();
  std::vector<launcher::GameInfo::ExtraSource> table{s};
  CHECK(ex::FindSource(table, "pbr") == &table[0] && ex::FindSource(table, "PBR") == &table[0]);
  CHECK(ex::FindSource(table, "colosseum") == nullptr);
  CHECK(ex::AcceptsGameId(s, "RPBE01") && ex::AcceptsGameId(s, "rpbe01"));
  CHECK(!ex::AcceptsGameId(s, "GXXE01") && !ex::AcceptsGameId(s, "RPBP01") && !ex::AcceptsGameId(s, ""));
  const auto args = ex::ConverterArguments(s, "D:\\iso\\pbr.iso", "D:\\iso\\xd.iso", fs::path("C:\\data\\extra_assets\\pbr"));
  CHECK(args.size() == 6 && args[0] == "--pbr-disc" && args[1] == "D:\\iso\\pbr.iso" && args[2] == "--xd-disc" &&
        args[3] == "D:\\iso\\xd.iso" && args[4] == "--out" && args[5].find("pbr") != std::string::npos);
  SetEnv("XD_TEST_CONVERTER_OVERRIDE", "");
  const fs::path normal = ex::ConverterPath(s, fs::path("game"));
  CHECK(normal.parent_path().filename() == "pbr_models" && normal.stem() == "pbr_models");
  SetEnv("XD_TEST_CONVERTER_OVERRIDE", "somewhere/else/tool");
  CHECK(ex::ConverterPath(s, fs::path("game")) == fs::path("somewhere/else/tool"));
  SetEnv("XD_TEST_CONVERTER_OVERRIDE", "");
}

static std::string ModJson(const std::string& id, const std::string& version) {
  return "{\"id\": \"" + id + "\", \"name\": \"m\", \"version\": \"" + version + "\", \"game\": \"GXXE01\"}";
}

static void TestStatus(const fs::path& root) {
  const fs::path mod = root / "status" / "battle-revolution-models";
  using K = ex::Status::Kind;
  ex::Status st = ex::ComputeStatus(mod, "battle-revolution-models", true, "1.0.0");
  CHECK(st.kind == K::NotSetUp && st.text == "Not set up");
  st = ex::ComputeStatus(mod, "battle-revolution-models", false, "");
  CHECK(st.kind == K::ConverterMissing && st.text == "Converter missing" && !st.detail.empty());
  Write(mod / "mod.json", ModJson("battle-revolution-models", "1.0.0"));
  for (int i = 0; i < 3; i++) Write(mod / "fsys" / ("pkx_m" + std::to_string(i) + ".fsys") / "#0", "x");
  st = ex::ComputeStatus(mod, "battle-revolution-models", true, "1.0.0");
  CHECK(st.kind == K::Ready && st.models == 3 && st.text == "Ready: 3 models" && st.version == "1.0.0");
  st = ex::ComputeStatus(mod, "battle-revolution-models", true, "");
  CHECK(st.kind == K::Ready);
  st = ex::ComputeStatus(mod, "battle-revolution-models", true, "1.0.1");
  CHECK(st.kind == K::OutOfDate && st.text == "Out of date: make again");
  st = ex::ComputeStatus(mod, "battle-revolution-models", true, "0.9");
  CHECK(st.kind == K::Ready);
  st = ex::ComputeStatus(mod, "battle-revolution-models", false, "");
  CHECK(st.kind == K::Ready && !st.detail.empty());
  Write(mod / "mod.json", ModJson("battle-revolution-models", "1.10"));
  CHECK(ex::ComputeStatus(mod, "battle-revolution-models", true, "1.9").kind == K::Ready);
  Write(mod / "mod.json", ModJson("another-mod", "1.0.0"));
  st = ex::ComputeStatus(mod, "battle-revolution-models", true, "1.0.0");
  CHECK(st.kind == K::NotSetUp && st.detail.find("another-mod") != std::string::npos);
  Write(mod / "mod.json", "{ this is not json");
  st = ex::ComputeStatus(mod, "battle-revolution-models", true, "1.0.0");
  CHECK(st.kind == K::NotSetUp && !st.detail.empty());
  Write(mod / "mod.json", ModJson("battle-revolution-models", "1.0.0"));
  fs::remove_all(mod / "fsys");
  st = ex::ComputeStatus(mod, "battle-revolution-models", true, "1.0.0");
  CHECK(st.kind == K::Ready && st.models == 0 && st.text == "Ready: 0 models");


  const fs::path colo = root / "status" / "colosseum-characters";
  Write(colo / "mod.json", ModJson("colosseum-characters", "1.0.0"));
  for (const char* n : {"ken_a1", "hizuki_a1"}) Write(colo / "models" / (std::string(n) + ".pkx"), "x");
  st = ex::ComputeStatus(colo, "colosseum-characters", true, "1.0.0", "models");
  CHECK(st.kind == K::Ready && st.models == 2 && st.text == "Ready: 2 models");
  Write(colo / "characters.json",
        "{\n \"id\": \"colosseum-characters\",\n \"version\": 1,\n \"characters\": [\n"
        "  {\"id\": \"ken_a1\", \"name\": \"Wes\", \"group\": \"Hero\"},\n  {\"id\": \"hizuki_a1\", \"name\": \"Rui\", \"group\": \"Hero\"}\n ]\n}\n");
  const std::vector<std::string> names = ex::ListNames(colo / "characters.json");
  CHECK(names.size() == 2 && names[0] == "Wes" && names[1] == "Rui");
  CHECK(ex::ListNames(colo / "nothing.json").empty());
}

static void TestSecond(const fs::path& root) {
  const fs::path pack = root / "second" / "pbr_gen4";
  using K = ex::SecondStatus::Kind;
  ex::SecondStatus st = ex::ComputeSecondStatus(pack, "gen4.json", "battle-revolution-gen4", 1, "Gen 4 Pokemon", false);
  CHECK(st.kind == K::NotMade && st.text == "Gen 4 Pokemon: not made yet" && !st.detail.empty());
  Write(pack / "gen4.json", "{\n \"id\": \"battle-revolution-gen4\",\n \"version\": 1,\n \"species\": 107\n}");
  st = ex::ComputeSecondStatus(pack, "gen4.json", "battle-revolution-gen4", 1, "Gen 4 Pokemon", false);
  CHECK(st.kind == K::Ready && st.species == 107 && st.text == "Gen 4 Pokemon: ready (107 species)");
  st = ex::ComputeSecondStatus(pack, "gen4.json", "battle-revolution-gen4", 2, "Gen 4 Pokemon", false);
  CHECK(st.kind == K::OutOfDate && !st.detail.empty());
  st = ex::ComputeSecondStatus(pack, "gen4.json", "battle-revolution-gen4", 1, "Gen 4 Pokemon", true);
  CHECK(st.kind == K::OutOfDate && st.text.find("out of date") != std::string::npos);
  st = ex::ComputeSecondStatus(pack, "gen4.json", "battle-revolution-gen4", 1, "Gen 4 Pokemon", false, "recipe", 1, "older recipe");
  CHECK(st.kind == K::OutOfDate && st.text.find("make again") != std::string::npos && st.detail == "older recipe");
  Write(pack / "gen4.json", "{\n \"id\": \"battle-revolution-gen4\",\n \"version\": 1,\n \"recipe\": 1,\n \"species\": 107\n}");
  CHECK(ex::ComputeSecondStatus(pack, "gen4.json", "battle-revolution-gen4", 1, "Gen 4 Pokemon", false, "recipe", 1, "older recipe").kind == K::Ready);
  st = ex::ComputeSecondStatus(pack, "gen4.json", "another-pack", 1, "Gen 4 Pokemon", false);
  CHECK(st.kind == K::NotMade);
  Write(pack / "gen4.json", "{ not json");
  CHECK(ex::ComputeSecondStatus(pack, "gen4.json", "battle-revolution-gen4", 1, "Gen 4 Pokemon", false).kind == K::NotMade);
  launcher::GameInfo::ExtraSource s = PbrSource();
  s.converterArguments.push_back("--gen4-pack");
  s.converterArguments.push_back("{out2}");
  const auto args = ex::ConverterArguments(s, "p.iso", "x.iso", fs::path("C:\\data\\extra_assets\\pbr"), fs::path("C:\\data\\extra_assets\\pbr_gen4"));
  CHECK(args.size() == 8 && args[6] == "--gen4-pack" && args[7] == "C:\\data\\extra_assets\\pbr_gen4");
}


static void TestGameDisc() {
  launcher::GameInfo::ExtraSource s = PbrSource();
  const auto there = [](const std::string& p) { return p != "gone.iso"; };
  auto c = ex::ChooseGameDisc(s, "xg.iso", "XG", "xd.iso", there);
  CHECK(c.disc == "xg.iso" && c.message.empty());
  s.needsPlainGameDisc = true;
  c = ex::ChooseGameDisc(s, "xd.iso", "", "other.iso", there);
  CHECK(c.disc == "xd.iso" && c.message.empty());
  c = ex::ChooseGameDisc(s, "xg.iso", "XG", "xd.iso", there);
  CHECK(c.disc == "xd.iso" && c.message.empty());
  c = ex::ChooseGameDisc(s, "xg.iso", "XG", "gone.iso", there);
  CHECK(c.disc.empty() && c.message.find("plain Pokemon XD disc") != std::string::npos);
  c = ex::ChooseGameDisc(s, "xg.iso", "XG", "", there);
  CHECK(c.disc.empty() && !c.message.empty());


  c = ex::ChooseGameDisc(s, "xg2.iso", ex::kChangedDisc, "xd.iso", there);
  CHECK(c.disc == "xd.iso" && c.message.empty());
  c = ex::ChooseGameDisc(s, "xg2.iso", ex::kChangedDisc, "gone.iso", there);
  CHECK(c.disc == "xg2.iso" && c.message.empty());
  c = ex::ChooseGameDisc(s, "xg2.iso", ex::kChangedDisc, "", there);
  CHECK(c.disc == "xg2.iso" && c.message.empty());
}

static void TestDiscCheck() {
  launcher::GameInfo::ExtraAssets assets;
  assets.identifyDisc = [](const std::string& path, std::string& id, std::string& title, std::string& error) {
    if (path == "wii.iso") return id = "RPBE01", title = "Pokemon Battle Revolution", true;
    if (path == "xd.iso") return id = "GXXE01", title = "Pokemon XD: Gale of Darkness", true;
    error = "not a disc image";
    return false;
  };
  const launcher::GameInfo::ExtraSource s = PbrSource();
  const auto wait = [](ex::DiscCheck& c) {
    for (int i = 0; i < 200 && c.state() == ex::DiscCheck::State::Checking; i++) std::this_thread::sleep_for(std::chrono::milliseconds(10));
  };
  ex::DiscCheck c;
  CHECK(c.state() == ex::DiscCheck::State::None);
  c.Start(s, "wii.iso", assets);
  wait(c);
  CHECK(c.state() == ex::DiscCheck::State::Good && c.forPath() == "wii.iso" && c.message().find("RPBE01") != std::string::npos);
  c.Start(s, "xd.iso", assets);
  wait(c);
  CHECK(c.state() == ex::DiscCheck::State::WrongGame);
  CHECK(c.message().find("Pokemon XD: Gale of Darkness") != std::string::npos && c.message().find("GXXE01") != std::string::npos &&
        c.message().find("Pokemon Battle Revolution (USA)") != std::string::npos);
  c.Start(s, "text.txt", assets);
  wait(c);
  CHECK(c.state() == ex::DiscCheck::State::Unreadable && c.message().find("not a disc image") != std::string::npos);
  c.Clear();
  CHECK(c.state() == ex::DiscCheck::State::None && c.forPath().empty());
}


static ex::MakeJob::Snapshot RunStandIn(const fs::path& standin, const fs::path& root, const std::string& pbrDisc,
                                        int cancelAfterMs, ex::MakeJob::Snapshot* midway = nullptr) {
  ex::MakeJob job;
  ex::MakeRequest request;
  request.converter = standin;
  request.outFolder = root / "extra_assets" / "pbr";
  request.logFile = root / "extra" / "pbr.log";
  request.arguments = {"--pbr-disc", pbrDisc, "--xd-disc", (root / "xd.iso").string(), "--out", request.outFolder.string()};
  std::string error;
  CHECK(job.Start(request, error));
  CHECK(job.Running());
  const auto began = std::chrono::steady_clock::now();
  bool cancelled = false;
  while (job.Running()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - began).count();
    if (midway != nullptr && midway->phase == ex::MakeJob::Phase::Idle && job.Get().done >= 2) *midway = job.Get();
    if (cancelAfterMs > 0 && !cancelled && ms >= cancelAfterMs) {
      job.Cancel();
      cancelled = true;
    }
    if (ms > 20000) {
      std::fprintf(stderr, "the stand-in did not finish\n");
      sFailures++;
      break;
    }
  }

  return job.Get();
}

static void TestMake(const fs::path& standin, const fs::path& root) {
  using P = ex::MakeJob::Phase;
  fs::create_directories(root / "extra_assets");
  Write(root / "xd.iso", "GXXE01 xd");
  Write(root / "pbr.iso", "RPBE01 a made-up header only");
  Write(root / "xd2.iso", "GXXE01 not pbr");
  SetEnv("XD_STANDIN_COUNT", "6");
  SetEnv("XD_STANDIN_DELAY_MS", "20");
  SetEnv("XD_STANDIN_VERSION", "2.3.4");
  const fs::path out = root / "extra_assets" / "pbr";


  Write(fs::path(out.string() + ".tmp") / "junk", "x");
  ex::MakeJob::Snapshot mid;
  ex::MakeJob::Snapshot s = RunStandIn(standin, root, (root / "pbr.iso").string(), 0, &mid);
  CHECK(s.phase == P::Done);
  CHECK(s.converted == 6 && s.keptOriginal == 0 && s.totalBytes > 0 && s.total == 6 && s.done == 5);
  CHECK(mid.done >= 2 && !mid.current.empty());
  CHECK(fs::is_regular_file(out / "mod.json") && fs::is_directory(out / "fsys" / "pkx_model1.fsys") &&
        !fs::exists(fs::path(out.string() + ".tmp")));
  ex::Status st = ex::ComputeStatus(out, "battle-revolution-models", true, ex::QueryVersion(standin, root / "extra" / "ver.log", 5000));
  CHECK(st.kind == ex::Status::Kind::Ready && st.models == 6 && st.version == "2.3.4");
  CHECK_EQ(ex::QueryVersion(standin, root / "extra" / "ver.log", 5000), "2.3.4");
  CHECK_EQ(ex::QueryVersion(root / "nothing-here.exe", root / "extra" / "ver.log", 1000), "");
  SetEnv("XD_STANDIN_VERSION", "3.0.0");
  st = ex::ComputeStatus(out, "battle-revolution-models", true, ex::QueryVersion(standin, root / "extra" / "ver.log", 5000));
  CHECK(st.kind == ex::Status::Kind::OutOfDate);
  SetEnv("XD_STANDIN_VERSION", "2.3.4");


  SetEnv("XD_STANDIN_COUNT", "3");
  s = RunStandIn(standin, root, (root / "pbr.iso").string(), 0);
  CHECK(s.phase == P::Done && s.converted == 3);
  int folders = 0;
  for (auto& e : fs::directory_iterator(out / "fsys")) folders += e.is_directory() ? 1 : 0;
  CHECK(folders == 3);


  s = RunStandIn(standin, root, (root / "xd2.iso").string(), 0);
  CHECK(s.phase == P::WrongDisc && s.message.find("Battle Revolution") != std::string::npos);
  CHECK(fs::is_regular_file(out / "mod.json") && !fs::exists(fs::path(out.string() + ".tmp")));


  SetEnv("XD_STANDIN_COUNT", "8");
  SetEnv("XD_STANDIN_FAIL", "the disc is damaged near the Pokemon models");
  s = RunStandIn(standin, root, (root / "pbr.iso").string(), 0);
  CHECK(s.phase == P::Failed && s.message.find("the disc is damaged near the Pokemon models") == 0);
  CHECK(s.message.find((root / "extra" / "pbr.log").string()) != std::string::npos);
  CHECK(fs::is_regular_file(root / "extra" / "pbr.log"));
  CHECK(!fs::exists(fs::path(out.string() + ".tmp")) && fs::is_regular_file(out / "mod.json"));
  SetEnv("XD_STANDIN_FAIL", "");



  SetEnv("XD_STANDIN_CRASH", "1");
  s = RunStandIn(standin, root, (root / "pbr.iso").string(), 0);
  #ifdef _WIN32
  CHECK(s.phase == P::Failed && s.message.find("exit code -1073741819") != std::string::npos);
#else
  CHECK(s.phase == P::Failed && s.message.find("exit code ") != std::string::npos);
#endif
  CHECK(s.message.find((root / "extra" / "pbr.log").string()) != std::string::npos);
  {
    std::ifstream log(root / "extra" / "pbr.log", std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(log)), std::istreambuf_iterator<char>());
    CHECK(text.find("progress 0 8 ") != std::string::npos);
  }
  CHECK(!fs::exists(fs::path(out.string() + ".tmp")) && fs::is_regular_file(out / "mod.json"));
  SetEnv("XD_STANDIN_CRASH", "");
  fs::remove(root / "extra" / "pbr.log");


  SetEnv("XD_STANDIN_COUNT", "40");
  SetEnv("XD_STANDIN_DELAY_MS", "100");
  const auto began = std::chrono::steady_clock::now();
  s = RunStandIn(standin, root, (root / "pbr.iso").string(), 500);
  const auto took = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - began).count();
  CHECK(s.phase == P::Cancelled);
  CHECK(took < 3000);
  CHECK(!fs::exists(fs::path(out.string() + ".tmp")) && fs::is_regular_file(out / "mod.json"));

  fs::remove_all(out);
  s = RunStandIn(standin, root, (root / "pbr.iso").string(), 500);
  CHECK(s.phase == P::Cancelled && !fs::exists(out) && !fs::exists(fs::path(out.string() + ".tmp")));
  CHECK(!fs::exists(root / "extra" / "pbr.log"));


  ex::MakeJob job;
  ex::MakeRequest request;
  request.converter = root / "no-such-converter.exe";
  request.outFolder = out;
  request.logFile = root / "extra" / "pbr.log";
  std::string error;
  CHECK(!job.Start(request, error) && !error.empty() && !job.Running());


  Write(fs::path(out.string() + ".tmp") / "a", "1");
  Write(out / "keep", "2");
  ex::RemoveLeftovers(out);
  CHECK(!fs::exists(fs::path(out.string() + ".tmp")) && fs::exists(out / "keep"));
}


static void TestUnfinishedLogs(const fs::path& root) {
  const fs::path dir = root / "extra_assets";
  std::error_code ec;
  fs::create_directories(dir, ec);
  Write(dir / "cut.log", "stage models 0 50\nprogress 1 106 absol\nprogress 2 106 darkrai\n");
  Write(dir / "good.log", "progress 1 2 a\ndone 388 0 131537536\n");
  Write(dir / "bad.log", "progress 1 2 a\nerror The disc is damaged\n");
  Write(dir / "empty.log", "");
  Write(dir / "other.txt", "progress 1 2 a\n");
  Write(dir / "crlf.log", "progress 1 2 a\r\ndone 1 0 5\r\n");
  CHECK(!ex::LogFinished(dir / "cut.log"));
  CHECK(ex::LogFinished(dir / "good.log"));
  CHECK(ex::LogFinished(dir / "bad.log"));
  CHECK(ex::LogFinished(dir / "crlf.log"));
  CHECK(!ex::LogFinished(dir / "empty.log"));
  CHECK(!ex::LogFinished(dir / "missing.log"));
  auto found = ex::UnfinishedLogs(dir);
  CHECK(found.size() == 1 && found[0].filename() == "cut.log");
  ex::MarkLogSeen(dir / "cut.log");
  CHECK(ex::UnfinishedLogs(dir).empty());
  Write(dir / "cut.log", "stage models 0 50\nprogress 1 106 absol\nprogress 2 106 darkrai\nprogress 3 106 more\n");
  CHECK(ex::UnfinishedLogs(dir).size() == 1);
  CHECK(ex::UnfinishedLogs(dir / "none").empty());
}


static void TestUpdatePlan() {
  const std::string json = R"({
    "0.2.18": {"all": true},
    "0.2.19": {"models": ["Alolan Marowak", "Mega Blaziken"], "files": ["usum_gen57/files/pkx_n3f_105_1.fsys", "usum_gen57/files/pkx_n3f_257_1.fsys"]},
    "0.2.20": {"models": ["Primal Kyogre", "Torracat"], "files": ["usum_gen57/files/pkx_n3f_382_1.fsys", "usum_gen57/files/pkx_n3_726.fsys", "usum_gen57/files/pkx_n3f_257_1.fsys"]},
    "0.2.21": {"all": true}
  })";
  ex::UpdatePlan p = ex::PlanUpdate(json, "0.2.19", "0.2.20");
  CHECK(p.possible && p.files.size() == 3 && p.models.size() == 2 && p.Count() == 2);
  p = ex::PlanUpdate(json, "0.2.18", "0.2.20");
  CHECK(p.possible && p.files.size() == 4 && p.models.size() == 4);
  p = ex::PlanUpdate(json, "0.2.18", "0.2.21");
  CHECK(!p.possible && !p.why.empty());
  p = ex::PlanUpdate(json, "0.2.17", "0.2.20");
  CHECK(!p.possible);
  p = ex::PlanUpdate(json, "0.2.19", "0.2.22");
  CHECK(!p.possible);
  p = ex::PlanUpdate(json, "0.2.20", "0.2.20");
  CHECK(!p.possible);
  CHECK(!ex::PlanUpdate("{ not json", "0.2.19", "0.2.20").possible && !ex::PlanUpdate("", "0.2.19", "0.2.20").possible);
  CHECK(ex::PlanUpdate(R"({"1.6.0": {"all": true}, "1.6.1": {"files": []}})", "1.6.0", "1.6.1").possible == false);
  CHECK(ex::UpdateMinutes(2, 120, 60) == 4 && ex::UpdateMinutes(0, 10, 10) == 1);
}

int main(int argc, char** argv) {
  const fs::path self = fs::absolute(argv[0]);
  const fs::path root = argc > 1 ? fs::absolute(argv[1]) : self.parent_path() / "launcher_extra_test_work";
  std::error_code ec;
  fs::remove_all(root, ec);
  fs::create_directories(root, ec);
  fs::path standin = self.parent_path() / "pbr_models_standin";
#ifdef _WIN32
  standin += ".exe";
#endif
  TestLines();
  TestUpdatePlan();
  TestTable();
  TestGen57Pieces(root);
  TestStatus(root);
  TestSecond(root);
  TestGameDisc();
  TestDiscCheck();
  TestUnfinishedLogs(root);
  if (fs::is_regular_file(standin, ec)) {
    TestMake(standin, root);
  } else {
    std::fprintf(stderr, "FAILED: %s is not next to this program\n", standin.string().c_str());
    sFailures++;
  }
  fs::remove_all(root, ec);
  std::printf(sFailures == 0 ? "launcher_extra_test: all passed\n" : "launcher_extra_test: %d FAILED\n", sFailures);
  return sFailures == 0 ? 0 : 1;
}
