#include "xd_builtin_converters.h"

#include "launcher_sys.h"

#include "i18n.h"
#include <port_android_convert.h>

#include <port_android_fd.h>

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_system.h>

#include <fcntl.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <map>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

int pbr_models_entry(int argc, char** argv);
int colo_models_entry(int argc, char** argv);
int xd_languages_entry(int argc, char** argv);
int usum_models_entry(int argc, char** argv);
int xd_data_mods_entry(int argc, char** argv);
int mod_make_script_entry(int argc, char** argv);
extern std::atomic<bool> g_usum_cancel;
extern std::function<int(const std::vector<std::string>&, const std::map<std::string, std::string>&, const std::string&)> g_usum_game_run;
extern std::function<int(const std::string&, const std::vector<std::string>&, std::string&)> g_usum_builtin_run;

extern "C" __attribute__((weak)) void PortLowMalloc_SetOutside(int on);

namespace fs = std::filesystem;

namespace xd {
namespace {

struct Program {
  const char* name;
  int (*entry)(int, char**);
};
const Program kPrograms[] = {
    {"pbr_models", pbr_models_entry},
    {"colo_models", colo_models_entry},
    {"xd_languages", xd_languages_entry},
    {"usum_models_cpp", usum_models_entry},
    {"xd_data_mods", xd_data_mods_entry},
    {"mod_make_script", mod_make_script_entry},
};

const Program* Find(const std::string& name) {
  for (const Program& p : kPrograms) {
    if (name == p.name) return &p;
  }
  return nullptr;
}

std::mutex sRunning;

fs::path DataFolder() {
  static const char* const kFiles[] = {"usum_gen4_plan.json",      "gen57_forms.json",  "gen57_model_numbers.json", "gen57_cry_waves.json",
                                       "gen57_speed_numbers.json", "usum_dex_map.json", "gen57_tables.json",        "gen4_tables.json",
                                       "usum_changes.json",        "pbr_changes.json"};
  const char* internal = SDL_GetAndroidInternalStoragePath();
  const fs::path root = fs::path(internal != nullptr ? internal : "/data/data/net.pokemonxdpc.port/files");
  std::error_code ec;
  fs::remove_all(root / "n3ds_data", ec);
  const fs::path folder = root / "n3ds_lists";
  fs::create_directories(folder, ec);
  for (const char* f : kFiles) {
    size_t size = 0;
    void* data = SDL_LoadFile((std::string("n3ds_data/") + f).c_str(), &size);
    const fs::path target = folder / f;
    if (data == nullptr) {
      std::fprintf(stderr, "[convert] n3ds_data/%s could not be read from the app; removing the old copy\n", f);
      fs::remove(target, ec);
      continue;
    }
    bool same = false;
    {
      std::ifstream in(target, std::ios::binary);
      if (in) {
        std::string old((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        same = old.size() == size && std::memcmp(old.data(), data, size) == 0;
      }
    }
    if (!same) {
      const fs::path tmp = folder / (std::string(f) + ".new");
      bool ok = false;
      {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
        out.flush();
        ok = static_cast<bool>(out);
      }
      if (ok) {
        fs::rename(tmp, target, ec);
        ok = !ec;
      }
      if (!ok) {
        std::fprintf(stderr, "[convert] n3ds_data/%s could not be written; removing the old copy\n", f);
        fs::remove(tmp, ec);
        fs::remove(target, ec);
      }
    }
    SDL_free(data);
  }
  return folder;
}

int RunRedirected(const Program& program, std::vector<std::string> args, const fs::path& file) {
  std::fflush(stdout);
  std::fflush(stderr);
  const int savedOut = dup(1), savedErr = dup(2);
  const int target = open(file.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (target >= 0) {
    dup2(target, 1);
    dup2(target, 2);
    close(target);
  }
  std::vector<std::string> store;
  store.push_back(program.name);
  for (std::string& a : args) store.push_back(std::move(a));
  std::vector<char*> argv;
  for (std::string& s : store) argv.push_back(s.data());
  argv.push_back(nullptr);
  int code = 1;
  try {
    code = program.entry(static_cast<int>(store.size()), argv.data());
  } catch (const XdLanguagesExit& e) {
    code = e.code;
  } catch (const std::exception& e) {
    std::printf("error %s\n", e.what());
    code = 1;
  } catch (...) {
    std::printf("error the converter stopped unexpectedly\n");
    code = 1;
  }
  std::fflush(stdout);
  std::fflush(stderr);
  if (savedOut >= 0) {
    dup2(savedOut, 1);
    close(savedOut);
  }
  if (savedErr >= 0) {
    dup2(savedErr, 2);
    close(savedErr);
  }
  return code;
}

bool Has(const std::string& name) { return Find(name) != nullptr && name != "xd_data_mods"; }
bool CanStop(const std::string& name) { return name == "usum_models_cpp"; }
void Stop(const std::string& name) {
  if (CanStop(name)) g_usum_cancel = true;
}

void NotificationFrom(const fs::path& file, std::string& text, int& percent) {
  std::ifstream in(file, std::ios::binary);
  if (!in) return;
  in.seekg(0, std::ios::end);
  const std::streamoff size = in.tellg();
  in.seekg(size > 16384 ? size - 16384 : 0);
  std::string chunk((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::string stage, progress;
  int from = 0, to = 100;
  for (size_t at = 0; at < chunk.size();) {
    size_t nl = chunk.find('\n', at);
    if (nl == std::string::npos) break;
    std::string line = chunk.substr(at, nl - at);
    at = nl + 1;
    if (line.compare(0, 6, "stage ") == 0) {
      char id[64] = {};
      int a = 0, b = 0;
      if (std::sscanf(line.c_str() + 6, "%63s %d %d", id, &a, &b) >= 1) { stage = id; from = a; to = b; progress.clear(); }
    } else if (line.compare(0, 9, "progress ") == 0) {
      progress = line.substr(9);
    }
  }
  if (stage.empty()) return;
  static const std::pair<const char*, const char*> kWords[] = {
      {"base", "Unpacking the dump, converting Gen 1-4 models"}, {"tables", "Reading the game's tables"}, {"models", "Converting models"},
      {"data", "Writing Pokemon, moves and abilities"}, {"forms", "Converting forms and Mega Evolutions"}, {"faces", "Rendering faces"},
      {"entries", "Writing Pokedex entries"}, {"pictures", "Drawing Pokedex pictures"}, {"check", "Checking the pack"}};
  std::string words = stage;
  for (const auto& w : kWords) if (stage == w.first) words = engine::i18n::Tr(w.second);
  long long d = 0, t = 0;
  if (!progress.empty() && std::sscanf(progress.c_str(), "%lld %lld", &d, &t) == 2 && t > 0) {
    percent = static_cast<int>(from + (to - from) * (static_cast<double>(d) / static_cast<double>(t)));
    text = words + " " + std::to_string(d) + "/" + std::to_string(t);
  } else {
    percent = from;
    text = words;
  }
  if (stage == "faces" || stage == "pictures") text += " - " + std::string(engine::i18n::Tr("keep the app open and the screen on"));
}

std::string LeftOutNote(const fs::path& file) {
  std::ifstream in(file, std::ios::binary);
  if (!in) return std::string();
  std::string line, last;
  while (std::getline(in, line)) if (line.compare(0, 11, "faces_left ") == 0) last = line;
  int forms = 0, species = 0;
  if (last.empty() || std::sscanf(last.c_str() + 11, "%d %d", &forms, &species) != 2) return std::string();
  std::string note;
  char buf[256];
  if (forms > 0) {
    std::snprintf(buf, sizeof buf, engine::i18n::Tr("%d form pictures could not be drawn; they use the species' picture."), forms);
    note += std::string(" ") + buf;
  }
  if (species > 0) {
    std::snprintf(buf, sizeof buf, engine::i18n::Tr("%d Pokemon pictures could not be drawn; they use the box icon."), species);
    note += std::string(" ") + buf;
  }
  return note;
}

std::mutex sResolvedLock;
std::map<std::string, std::string> sResolvedFrom;

int Run(const std::string& name, const std::vector<std::string>& arguments, const fs::path& outputFile) {
  const Program* program = Find(name);
  if (program == nullptr) return 1;
  const bool versionOnly = !arguments.empty() && arguments[0] == "--version";
  std::unique_lock<std::mutex> lock(sRunning, std::defer_lock);
  if (versionOnly) {
    if (!lock.try_lock()) return 1;
  } else {
    lock.lock();
  }
  std::vector<std::string> args = arguments;
  std::vector<int> openFds;
  for (size_t i = 0; i + 1 < args.size(); i++) {
    if (args[i].compare(0, 2, "--") == 0 && args[i + 1].compare(0, 10, "content://") == 0) {
      int fd = -1;
      const std::string real = PortAndroid_ResolveContent(args[i + 1], fd);
      if (real.empty()) {
        for (int held : openFds) PortAndroid_CloseResolved(held);
        {
          std::lock_guard<std::mutex> g(sResolvedLock);
          sResolvedFrom.clear();
        }
        std::ofstream(outputFile, std::ios::binary | std::ios::trunc)
            << (args[i] == "--rom" ? "error The dump file can't be opened (the file window's permission is gone: choose it again).\n"
                                   : "error A disc image can't be opened (the file window's permission is gone: choose it again).\n");
        return 1;
      }
      {
        std::lock_guard<std::mutex> g(sResolvedLock);
        sResolvedFrom[real] = args[i + 1];
      }
      args[i + 1] = real;
      openFds.push_back(fd);
    }
  }
  if (name == "usum_models_cpp" && !versionOnly) {
    args.push_back("--data");
    args.push_back(DataFolder().string());
    args.push_back("--pbr-models");
    args.push_back("pbr_models");
    const unsigned hw = std::thread::hardware_concurrency();
    args.push_back("--jobs");
    args.push_back(std::to_string(std::max(2u, std::min(4u, hw))));
  }
  g_usum_cancel = false;
  const bool service = !versionOnly;
  std::atomic<bool> helperStop{false};
  std::thread helper;
  if (service) {
    const std::string why = portandroid::ConvertBegin(engine::i18n::Tr("Making the packs"), engine::i18n::Tr("starting..."));
    if (!why.empty()) std::fprintf(stderr, "[convert] no service: %s\n", why.c_str());
    helper = std::thread([&] {
      std::string last;
      while (!helperStop) {
        if (portandroid::ConvertStopAsked()) g_usum_cancel = true;
        std::string text;
        int percent = -1;
        NotificationFrom(outputFile, text, percent);
        if (!text.empty() && text != last) { last = text; portandroid::ConvertUpdate(text, percent); }
        for (int i = 0; i < 10 && !helperStop; i++) std::this_thread::sleep_for(std::chrono::milliseconds(100));
      }
    });
  }
  if (!versionOnly && PortLowMalloc_SetOutside != nullptr) PortLowMalloc_SetOutside(1);
  const int code = RunRedirected(*program, args, outputFile);
  if (!versionOnly && PortLowMalloc_SetOutside != nullptr) PortLowMalloc_SetOutside(0);
  if (service) {
    helperStop = true;
    helper.join();
    portandroid::ConvertEnd(g_usum_cancel ? engine::i18n::Tr("Stopped. Open the app and press Continue to go on.")
                            : code == 0   ? std::string(engine::i18n::Tr("Finished: the packs are made.")) + LeftOutNote(outputFile)
                                          : engine::i18n::Tr("It stopped. Open the app to see why."));
  }
  for (int fd : openFds) PortAndroid_CloseResolved(fd);
  {
    std::lock_guard<std::mutex> g(sResolvedLock);
    sResolvedFrom.clear();
  }
  return code;
}

int RunNested(const std::string& name, const std::vector<std::string>& args, std::string& output) {
  const Program* program = Find(name);
  if (program == nullptr) return 127;
  const char* cache = SDL_GetAndroidCachePath();
  const fs::path temp = fs::path(cache != nullptr ? cache : "/data/data/net.pokemonxdpc.port/cache") / "xd_builtin_nested.txt";
  const int code = RunRedirected(*program, args, temp);
  std::ifstream in(temp, std::ios::binary);
  output.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::error_code ec;
  fs::remove(temp, ec);
  return code;
}

int RunGame(const std::vector<std::string>& args, const std::map<std::string, std::string>& env, const std::string& logfile) {
  std::map<std::string, std::string> e = env;
  if (!args.empty()) {
    e["XD_DISC"] = args[0];
    std::lock_guard<std::mutex> g(sResolvedLock);
    const auto from = sResolvedFrom.find(args[0]);
    if (from != sResolvedFrom.end()) e["XD_DISC"] = from->second;
  }
  size_t batch = 60;
  if (const char* b = std::getenv("GEN57_DRAW_BATCH")) if (std::atoi(b) > 0) batch = static_cast<size_t>(std::atoi(b));
  std::vector<std::string> items;
  const auto it = env.find("XD_RENDER_ICON");
  if (it != env.end()) {
    std::stringstream list(it->second);
    std::string one;
    while (std::getline(list, one, ',')) if (!one.empty()) items.push_back(one);
  }
  if (items.empty()) items.push_back(std::string());
  int result = 0;
  for (size_t at = 0; at < items.size(); at += batch) {
    if (g_usum_cancel) { result = -1; break; }
    if (it != env.end()) {
      std::string piece;
      for (size_t i = at; i < items.size() && i < at + batch; i++) piece += (i > at ? "," : "") + items[i];
      e["XD_RENDER_ICON"] = piece;
    }
    std::string why;
    const int rc = portandroid::RunDrawGame(e, [] { return g_usum_cancel.load(); }, why);
    if (rc != 0) {
      if (!logfile.empty()) std::ofstream(logfile, std::ios::app) << "draw process: " << why << "\n";
      std::fprintf(stderr, "[convert] draw process: %s\n", why.c_str());
      result = rc;
      if (g_usum_cancel) break;
      if (rc == portandroid::kDrawCrashed) break;
    }
  }
  return result;
}

}

std::filesystem::path BuiltinListsFolder() { return DataFolder(); }

void RegisterBuiltinConverters() {
  launcher::sys::BuiltinPrograms programs;
  programs.has = Has;
  programs.run = Run;
  programs.stop = Stop;
  programs.canStop = CanStop;
  launcher::sys::SetBuiltinPrograms(programs);
  g_usum_builtin_run = RunNested;
  g_usum_game_run = RunGame;
}

}
