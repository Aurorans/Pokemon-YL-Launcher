#include "mod_automake.h"

#include "xd_xg.h"
#include "xd_xg_restore.h"

#include <SDL3/SDL_filesystem.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

extern "C" const char* PortXD_DiscPath(void);

namespace fs = std::filesystem;

namespace {

fs::path ProgramFile(const engine::mods::Manifest& m, const fs::path& modFolder) {
  const engine::mods::MakeStep& mk = m.make;
#ifdef _WIN32
  const std::string name = mk.program + ".exe";
#else
  const std::string name = mk.program;
#endif
  const char* base = SDL_GetBasePath();
  fs::path dir = base != nullptr ? fs::u8path(base) : fs::current_path();
  if (!mk.programFolder.empty()) dir /= fs::u8path(mk.programFolder);
  return dir / fs::u8path(name);
}

int Run(const fs::path& exe, const std::vector<std::string>& args) {
#ifdef _WIN32
  auto quote = [](const std::string& a) { return "\"" + a + "\""; };
  std::string cmd = quote(exe.string());
  for (const std::string& a : args) cmd += " " + quote(a);
  const int n = MultiByteToWideChar(CP_UTF8, 0, cmd.c_str(), -1, nullptr, 0);
  std::wstring w(size_t(n > 0 ? n : 1), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, cmd.c_str(), -1, w.data(), n);
  STARTUPINFOW si{};
  si.cb = sizeof si;
  PROCESS_INFORMATION pi{};
  if (!CreateProcessW(nullptr, w.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return -1;
  WaitForSingleObject(pi.hProcess, 120000);
  DWORD code = 1;
  GetExitCodeProcess(pi.hProcess, &code);
  CloseHandle(pi.hProcess);
  CloseHandle(pi.hThread);
  return int(code);
#else
  const pid_t pid = fork();
  if (pid < 0) return -1;
  if (pid == 0) {
    std::vector<std::string> all{exe.string()};
    all.insert(all.end(), args.begin(), args.end());
    std::vector<char*> argv;
    for (std::string& s : all) argv.push_back(s.data());
    argv.push_back(nullptr);
    execv(argv[0], argv.data());
    _exit(127);
  }
  int status = 0;
  waitpid(pid, &status, 0);
  return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
#endif
}

}

namespace xd {

bool AutoMakeMod(const engine::mods::Manifest& m, const fs::path& modFolder, std::string& error) {
  const engine::mods::MakeStep& mk = m.make;
  if (!mk.Present() || !mk.discGames.empty()) {
    error = "the make step reads another disc: use the launcher's Extra assets page";
    return false;
  }
  const fs::path exe = ProgramFile(m, modFolder);
  std::error_code ec;
  if (!fs::is_regular_file(exe, ec)) {
    error = "the program " + mk.program + " is not there (" + exe.string() + ")";
    return false;
  }
  const char* disc = PortXD_DiscPath();
  if (disc == nullptr || *disc == 0) {
    error = "no game disc is chosen yet";
    return false;
  }
  std::string plain;
  if (mk.needsPlainGameDisc && xd::xg::On()) {
    std::string why;
    plain = xd::xg::restore::PlainDiscFile(why);
    if (plain.empty()) {
      error = "the make step needs the plain Pokemon XD disc and this is XG: " + why;
      return false;
    }
    disc = plain.c_str();
    std::fprintf(stderr, "[mods] preparing %s on XG: made from the plain Pokemon XD disc %s\n", m.name.c_str(), disc);
  }
  std::vector<std::string> args;
  for (const std::string& a : mk.arguments) {
    if (a == "{game_disc}") args.push_back(disc);
    else if (a == "{out}") args.push_back((modFolder / engine::mods::kMadeFolder).string());
    else if (!a.empty() && a[0] == '{') {
      error = "the make step needs " + a + ", which only the launcher can give";
      return false;
    } else
      args.push_back(a);
  }
  std::fprintf(stderr, "[mods] preparing %s: running %s\n", m.name.c_str(), exe.string().c_str());
  const auto t0 = std::chrono::steady_clock::now();
  const int rc = Run(exe, args);
  std::fprintf(stderr, "[mods] %s: the make step ended with %d after %.1f s\n", m.name.c_str(), rc,
               std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
  if (rc != 0) {
    error = "the program " + mk.program + " stopped with code " + std::to_string(rc);
    return false;
  }
  return true;
}

bool MakeStaleMod(const engine::mods::Manifest& m, const fs::path& modFolder, const std::string& madeVersion) {
  const engine::mods::MakeStep& mk = m.make;
  if (!mk.Present() || !mk.discGames.empty() || madeVersion.empty()) return false;
  if (!mk.script.empty()) {
    const bool old = engine::mods::CompareVersions(madeVersion, m.version) < 0;
    if (old) std::fprintf(stderr, "[mods] %s: made by version %s, the mod is %s now: making it again\n", m.name.c_str(), madeVersion.c_str(), m.version.c_str());
    return old;
  }
  const fs::path exe = ProgramFile(m, modFolder);
  std::error_code ec;
  if (!fs::is_regular_file(exe, ec)) return false;
  std::string cmd = "\"" + exe.string() + "\" --version";
#ifdef _WIN32
  FILE* pipe = _popen(("\"" + cmd + "\"").c_str(), "r");
#else
  FILE* pipe = popen(cmd.c_str(), "r");
#endif
  if (pipe == nullptr) return false;
  std::string out;
  char buf[256];
  while (std::fgets(buf, sizeof buf, pipe) != nullptr && out.size() < 1024) out += buf;
#ifdef _WIN32
  const int rc = _pclose(pipe);
#else
  const int rc = pclose(pipe);
#endif
  if (rc != 0) return false;
  std::string version;
  auto space = [](char c) { return c == ' ' || c == 9 || c == 13 || c == 10; };
  size_t i = 0;
  while (i < out.size()) {
    while (i < out.size() && space(out[i])) i++;
    size_t j = i;
    while (j < out.size() && !space(out[j])) j++;
    if (j > i && out[i] >= '0' && out[i] <= '9') {
      version = out.substr(i, j - i);
      break;
    }
    i = j;
  }
  if (version.empty()) return false;
  const bool stale = engine::mods::CompareVersions(madeVersion, version) < 0;
  if (stale) std::fprintf(stderr, "[mods] %s: made by version %s, the program is %s now: making it again\n", m.name.c_str(), madeVersion.c_str(), version.c_str());
  return stale;
}

}
