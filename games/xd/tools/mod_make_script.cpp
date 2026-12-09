#include <make_script.h>
#include <mods.h>
#include <port_disc.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <csignal>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace fs = std::filesystem;
namespace em = engine::mods;

namespace {

void Say(const std::string& s) {
  std::fputs(s.c_str(), stdout);
  std::fputc('\n', stdout);
  std::fflush(stdout);
}

std::string Collapse(std::string s) {
  for (char& c : s) {
    if (c == '\n' || c == '\r') c = ' ';
  }
  return s;
}

void ListCallback(const char* path, uint32_t, void* user) { static_cast<std::vector<std::string>*>(user)->push_back(path); }

std::string g_open;
bool Activate(const std::string& path, std::string* error) {
  if (g_open == path) return true;
  PortDisc_Close();
  g_open.clear();
  char err[512] = {0};
  if (!PortDisc_Open(path.c_str(), err, sizeof err)) {
    if (error != nullptr) *error = err;
    return false;
  }
  g_open = path;
  return true;
}

bool MakeDiscAccess(const std::string& path, engine::make::DiscAccess& out, std::string& error) {
  if (!Activate(path, &error)) return false;
  out.id = PortDisc_GameId();
  size_t n = 0;
  const uint8_t* dol = PortDisc_Dol(&n);
  char sha[41] = {0};
  if (dol != nullptr) PortSha1Hex(dol, n, sha);
  out.dolSha1 = sha;
  out.read = [path](const std::string& name, std::vector<uint8_t>& bytes) {
    if (!Activate(path, nullptr)) return false;
    size_t size = 0;
    uint8_t* raw = PortDisc_ReadOriginalFile(name.c_str(), &size);
    if (raw == nullptr) return false;
    bytes.assign(raw, raw + size);
    PortDisc_Free(raw);
    return true;
  };
  out.list = [path] {
    std::vector<std::string> names;
    if (Activate(path, nullptr)) PortDisc_ListFiles(ListCallback, &names);
    return names;
  };
  return true;
}

#ifdef _WIN32
std::wstring Wide(const std::string& s) {
  const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
  std::wstring w(size_t(n > 0 ? n - 1 : 0), L'\0');
  if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n);
  return w;
}
#endif

bool RunProcess(const fs::path& exe, const std::string& arg, const std::vector<std::pair<std::string, std::string>>& env, const fs::path& logfile, int secs) {
#ifdef _WIN32
  std::wstring block;
  if (wchar_t* cur = GetEnvironmentStringsW()) {
    for (const wchar_t* q = cur; *q; q += wcslen(q) + 1) {
      std::wstring entry = q;
      bool overridden = false;
      for (auto& e : env) {
        std::wstring key = Wide(e.first) + L"=";
        if (entry.size() >= key.size() && _wcsnicmp(entry.c_str(), key.c_str(), key.size()) == 0) overridden = true;
      }
      if (!overridden) block += entry + L'\0';
    }
    FreeEnvironmentStringsW(cur);
  }
  for (auto& e : env) block += Wide(e.first) + L"=" + Wide(e.second) + L'\0';
  block += L'\0';
  SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
  HANDLE lg = CreateFileW(logfile.wstring().c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  STARTUPINFOW si{};
  si.cb = sizeof si;
  si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
  si.wShowWindow = SW_HIDE;
  si.hStdOutput = si.hStdError = lg;
  si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  std::wstring cmd = L"\"" + exe.wstring() + L"\" \"" + Wide(arg) + L"\"";
  PROCESS_INFORMATION pi{};
  const BOOL ok = CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, TRUE, CREATE_UNICODE_ENVIRONMENT | CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, &block[0], nullptr, &si, &pi);
  if (lg != INVALID_HANDLE_VALUE) CloseHandle(lg);
  if (!ok) return false;
  const DWORD w = WaitForSingleObject(pi.hProcess, (DWORD)secs * 1000);
  DWORD code = 1;
  if (w == WAIT_TIMEOUT) TerminateProcess(pi.hProcess, 1);
  else GetExitCodeProcess(pi.hProcess, &code);
  CloseHandle(pi.hProcess);
  CloseHandle(pi.hThread);
  return w != WAIT_TIMEOUT && code == 0;
#else
  const pid_t pid = fork();
  if (pid < 0) return false;
  if (pid == 0) {
    for (auto& e : env) setenv(e.first.c_str(), e.second.c_str(), 1);
    const int fd = open(logfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd >= 0) {
      dup2(fd, 1);
      dup2(fd, 2);
    }
    execl(exe.c_str(), exe.c_str(), arg.c_str(), (char*)nullptr);
    _exit(127);
  }
  for (int waited = 0;; waited++) {
    int st = 0;
    const pid_t r = waitpid(pid, &st, WNOHANG);
    if (r == pid) return WIFEXITED(st) && WEXITSTATUS(st) == 0;
    if (r < 0) return false;
    if (waited >= secs * 5) {
      kill(pid, SIGKILL);
      waitpid(pid, &st, 0);
      return false;
    }
    usleep(200000);
  }
#endif
}

void WriteFile(const fs::path& p, const std::string& text) {
  std::error_code ec;
  fs::create_directories(p.parent_path(), ec);
  std::ofstream f(p, std::ios::binary | std::ios::trunc);
  f << text;
}

std::string U8(const fs::path& p) {
  const auto t = p.u8string();
  return std::string(t.begin(), t.end());
}

std::string JsonText(const std::string& s) {
  std::string o;
  for (unsigned char ch : s) {
    if (ch == '"' || ch == '\\') o += std::string("\\") + char(ch);
    else if (ch < 0x20) o += ' ';
    else o += char(ch);
  }
  return o;
}

struct RenderSetup {
  fs::path self, xdExe, modFolder;
  std::string gameDisc;
  em::Manifest manifest;
};

fs::path FindXd(const RenderSetup& r) {
  std::error_code ec;
  if (!r.xdExe.empty()) return fs::is_regular_file(r.xdExe, ec) ? r.xdExe : fs::path();
  const fs::path dir = r.self.parent_path();
  for (const fs::path& d : {dir, dir.parent_path()}) {
    for (const char* n : {"xd.exe", "xd"}) {
      if (!d.empty() && fs::is_regular_file(d / n, ec)) return d / n;
    }
  }
  return fs::path();
}

bool RenderPictures(const RenderSetup& rs, const engine::make::RenderRequest& rq, std::map<std::string, std::vector<uint8_t>>& out, std::string& why) {
  const fs::path xd = FindXd(rs);
  std::error_code ec;
  if (xd.empty()) {
    why = "the game's program (xd) was not found next to the make program";
    return false;
  }
  const fs::path run = rs.modFolder / "made.render.tmp";
  fs::remove_all(run, ec);
  for (const char* d : {"settings", "card", "cache", "appdata", "pics"}) fs::create_directories(run / d, ec);
  const std::string id = rs.manifest.id;
  const fs::path mod = run / "settings" / "mods" / fs::u8path(id);
  fs::create_directories(mod / "made", ec);
  fs::copy_file(rs.modFolder / "mod.json", mod / "mod.json", fs::copy_options::overwrite_existing, ec);
  if (fs::is_regular_file(rq.made / "mod.json", ec)) {
    fs::copy_file(rq.made / "mod.json", mod / "made" / "mod.json", fs::copy_options::overwrite_existing, ec);
  } else {
    WriteFile(mod / "made" / "mod.json", "{\n  \"id\": \"" + JsonText(id) + "\",\n  \"name\": \"" + JsonText(rs.manifest.name) + "\",\n  \"version\": \"" +
                                             JsonText(rs.manifest.version) + "\",\n  \"game\": \"" + JsonText(rs.manifest.games.empty() ? std::string() : rs.manifest.games[0]) +
                                             "\",\n  \"format\": 1\n}\n");
  }
  std::string choices;
  for (const auto& c : rq.choices) {
    const fs::path src = rq.made / "choices" / fs::u8path(c.first) / fs::u8path(c.second);
    if (c.first.find_first_of("/\\") != std::string::npos || c.second.find_first_of("/\\") != std::string::npos || c.first.find("..") != std::string::npos ||
        c.second.find("..") != std::string::npos) {
      why = "a choice name the picture run can't use";
      return false;
    }
    fs::create_directories(mod / "made" / "choices" / fs::u8path(c.first), ec);
    fs::copy(src, mod / "made" / "choices" / fs::u8path(c.first) / fs::u8path(c.second), fs::copy_options::recursive, ec);
    if (ec) {
      why = "could not copy the choice's folder: " + ec.message();
      return false;
    }
    choices += std::string(choices.empty() ? "" : ", ") + "\"" + JsonText(c.first) + "\": \"" + JsonText(c.second) + "\"";
  }
  WriteFile(run / "settings" / "mods.ini", "[profile default]\n" + id + " = on\n");
  WriteFile(run / "settings" / "settings.ini", "format = 1\n[system]\ndisc_path = \n");
  const std::string setup = "{\"format\": 1, \"engine\": \"enhanced\", \"mods\": [{\"id\": \"" + JsonText(id) + "\", \"name\": \"" + JsonText(rs.manifest.name) +
                            "\", \"version\": \"" + JsonText(rs.manifest.version) + "\", \"applies\": \"" + em::AppliesId(rs.manifest.applies) +
                            "\", \"choices\": {" + choices + "}}], \"challenges\": [], \"options\": [], \"started\": \"2026-12-01 12:00\", "
                            "\"port_version\": \"0.9.0\", \"chosen_by\": \"screen\", \"setup_changed\": []}";
  WriteFile(run / "card" / "playthroughs" / "next_new_game.json", setup);
  std::string items;
  for (const auto& it : rq.items) {
    if (it.second.empty() || it.second.find_first_of("/\\:.,") != std::string::npos || it.first.find(',') != std::string::npos) {
      why = "a picture name or item the picture run can't use";
      return false;
    }
    items += std::string(items.empty() ? "" : ",") + it.first + ":" + it.second;
  }
  const std::vector<std::pair<std::string, std::string>> env = {
      {"XD_SETTINGS_DIR", U8(run / "settings")}, {"XD_CARD_DIR", U8(run / "card")}, {"XD_CACHE_DIR", U8(run / "cache")}, {"APPDATA", U8(run / "appdata")},
      {"XDG_DATA_HOME", U8(run / "appdata")}, {"HOME", U8(run / "appdata")},
      {"XD_NEWGAME_SETUP", U8(run / "card" / "playthroughs" / "next_new_game.json")}, {"XD_PRESET", "enhanced"},
      {"XD_RENDER_ICON", items}, {"XD_RENDER_ICON_DIR", U8(run / "pics")}, {"XD_RENDER_ICON_SIZE", std::to_string(rq.size)}, {"XD_RENDER_ICON_RGBA", "1"},
      {"XD_SKIP_DISC_HASH", "1"}, {"SDL_AUDIODRIVER", "dummy"}, {"SDL_AUDIO_DRIVER", "dummy"}, {"XD_WINDOW_OFFSCREEN", "1"},
      {"SDL_WINDOW_ACTIVATE_WHEN_SHOWN", "0"}, {"XD_NO_MESSAGE_BOXES", "1"}};
  const bool ran = RunProcess(xd, rs.gameDisc, env, run / "run.log", 600);
  bool ok = ran;
  if (!ran) why = "the game's picture program did not finish (" + U8(run / "run.log") + ")";
  if (ran) {
    for (const auto& it : rq.items) {
      std::ifstream in(run / "pics" / fs::u8path(it.second + ".rgba"), std::ios::binary);
      std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      if (bytes.empty()) {
        why = "no picture " + it.second + " came out (" + U8(run / "run.log") + ")";
        ok = false;
        break;
      }
      out[it.second] = std::move(bytes);
    }
  }
  if (std::getenv("MOD_MAKE_KEEP_SCRATCH") == nullptr) fs::remove_all(run, ec);
  return ok;
}

int RunMain(const std::vector<std::string>& args, const fs::path& self) {
  const char* usage = "error Wrong command line: use --disc <game disc image> --out <mod folder>/made [--mod <mod folder>] [--disc2 <name>=<image>] [--xd-exe <file>].";
  if (args.size() == 1 && args[0] == "--version") {
    Say(std::string("mod_make_script ") + std::to_string(engine::make::kMakeApi) + ".0.0");
    return 0;
  }
  std::string disc, out, modDir, xdExe;
  std::vector<std::pair<std::string, std::string>> disc2;
  for (size_t i = 0; i < args.size(); i++) {
    if (args[i] == "--disc2" && i + 1 < args.size()) {
      const std::string v = args[++i];
      const size_t eq = v.find('=');
      if (eq == std::string::npos || eq == 0 || eq + 1 >= v.size()) {
        Say(usage);
        return 1;
      }
      disc2.push_back({v.substr(0, eq), v.substr(eq + 1)});
      continue;
    }
    std::string* dst = args[i] == "--disc" ? &disc : args[i] == "--out" ? &out : args[i] == "--mod" ? &modDir : args[i] == "--xd-exe" ? &xdExe : nullptr;
    if (dst == nullptr || i + 1 >= args.size()) {
      Say(usage);
      return 1;
    }
    *dst = args[++i];
  }
  if (disc.empty() || out.empty()) {
    Say(usage);
    return 1;
  }
  const fs::path outPath = fs::absolute(fs::u8path(out));
  const fs::path mod = modDir.empty() ? outPath.parent_path() : fs::absolute(fs::u8path(modDir));
  std::string json;
  {
    std::ifstream in(mod / "mod.json", std::ios::binary);
    if (!in) {
      Say("error The mod's mod.json is not there (" + (mod / "mod.json").string() + ").");
      return 1;
    }
    json.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  }
  em::Manifest manifest;
  std::string error;
  if (!em::ParseManifest(json, manifest, error)) {
    Say("error The mod's mod.json is not usable: " + Collapse(error));
    return 1;
  }
  if (manifest.make.script.empty()) {
    Say("error This mod's make step has no script (mod.json make.script).");
    return 1;
  }
  std::error_code ec;
  if (!fs::is_regular_file(fs::u8path(disc), ec)) {
    Say("error The disc image was not found: " + disc);
    return 2;
  }
  engine::make::Env env;
  if (!MakeDiscAccess(disc, env.disc, error)) {
    Say("error The disc image can't be read: " + Collapse(error));
    return 2;
  }
  for (const auto& d : disc2) {
    if (!fs::is_regular_file(fs::u8path(d.second), ec)) {
      Say("error The disc image for \"" + d.first + "\" was not found: " + d.second);
      return 2;
    }
    engine::make::DiscAccess access;
    if (!MakeDiscAccess(d.second, access, error)) {
      Say("error The disc image for \"" + d.first + "\" can't be read: " + Collapse(error));
      return 2;
    }
    env.extraDiscs[d.first] = std::move(access);
  }
  env.modFolder = mod;
  env.outFolder = outPath;
  env.script = manifest.make.script;
  env.modId = manifest.id;
  env.modVersion = manifest.version;
  env.modName = manifest.name;
  env.modGame = manifest.games.empty() ? std::string() : manifest.games[0];
  env.makeApi = manifest.make.makeApi;
  RenderSetup rs;
  rs.self = self;
  rs.xdExe = xdExe.empty() ? fs::path() : fs::u8path(xdExe);
  rs.modFolder = mod;
  rs.gameDisc = disc;
  rs.manifest = manifest;
  env.render = [&rs](const engine::make::RenderRequest& rq, std::map<std::string, std::vector<uint8_t>>& pictures, std::string& why) {
    return RenderPictures(rs, rq, pictures, why);
  };
  env.say = Say;
  env.log = [](const std::string& line) { std::fprintf(stderr, "%s\n", line.c_str()); };
  const engine::make::Result r = engine::make::Run(env);
  PortDisc_Close();
  if (!r.ok) {
    Say("error " + Collapse(r.error));
    return r.code == 2 ? 2 : 1;
  }
  Say("done " + std::to_string(r.made) + " 0 " + std::to_string(r.bytes));
  return 0;
}

}

#ifdef _WIN32
static std::string Utf8(const wchar_t* w) {
  int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
  std::string s(size_t(n > 0 ? n - 1 : 0), '\0');
  if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
  return s;
}
int wmain(int argc, wchar_t** argv) {
  std::vector<std::string> args;
  for (int i = 1; i < argc; i++) args.push_back(Utf8(argv[i]));
  fs::path self;
  wchar_t buf[4096];
  const DWORD n = GetModuleFileNameW(nullptr, buf, 4096);
  if (n > 0 && n < 4096) self = fs::path(std::wstring(buf, n));
  return RunMain(args, self);
}
#else
int main(int argc, char** argv) {
  std::vector<std::string> args;
  for (int i = 1; i < argc; i++) args.push_back(argv[i]);
  fs::path self;
#if !defined(__APPLE__)
  std::error_code ec;
  self = fs::read_symlink("/proc/self/exe", ec);
#endif
  if (self.empty() && argc > 0 && argv[0][0] != 0) self = fs::absolute(argv[0]);
  return RunMain(args, self);
}
#endif
