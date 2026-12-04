#if defined(__linux__) || defined(__APPLE__)
#include "run_status.h"

#include "crash_report.h"
#include "port_log.h"
#include "port_user_folder.h"

#include <pthread.h>
#ifdef __APPLE__
#include <crt_externs.h>
#endif
#ifdef __ANDROID__
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_system.h>
#include <fcntl.h>
#include <jni.h>
#include <sys/stat.h>
#endif
#include <time.h>
#include <unistd.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <mutex>
#include <string>

namespace fs = std::filesystem;

namespace {
fs::path sFile;
std::string sLabel;
std::string sStarted;
uint32_t (*sProgress)(void) = nullptr;
unsigned sStuckSeconds = 0;
bool sExitWhenStuck = false;
std::mutex sNoteLock;
std::string sNote;
std::atomic<bool> sStopped{false};
std::atomic<bool> sWaitingForPlayer{false};
std::atomic<int> sMessageWindows{0};

std::string Now() {
  const std::time_t t = std::time(nullptr);
  std::tm tm{};
  localtime_r(&t, &tm);
  char text[32];
  std::strftime(text, sizeof text, "%Y-%m-%d %H:%M:%S", &tm);
  return text;
}

std::string CommandLine() {
  std::string out;
#ifdef __APPLE__
  {
    char** own = *_NSGetArgv();
    const int count = *_NSGetArgc();
    for (int i = 0; i < count; ++i) {
      if (i != 0) out += ' ';
      out += own[i];
    }
    return out;
  }
#endif
  if (std::FILE* f = std::fopen("/proc/self/cmdline", "rb")) {
    char buf[4096];
    for (size_t n; (n = std::fread(buf, 1, sizeof buf, f)) > 0;) {
      out.append(buf, n);
    }
    std::fclose(f);
  }
  while (!out.empty() && out.back() == '\0') out.pop_back();
  for (char& c : out) {
    if (c == '\0') c = ' ';
  }
  return out;
}

unsigned long long TickMs() {
  timespec t{};
  clock_gettime(CLOCK_MONOTONIC, &t);
  return static_cast<unsigned long long>(t.tv_sec) * 1000ull + static_cast<unsigned long long>(t.tv_nsec) / 1000000ull;
}

void SleepMs(unsigned ms) {
  const timespec nap{static_cast<time_t>(ms / 1000), static_cast<long>(ms % 1000) * 1000000L};
  nanosleep(&nap, nullptr);
}

void Write(uint32_t progress, unsigned stillSeconds, const char* state) {
  std::string note;
  {
    std::lock_guard<std::mutex> lock(sNoteLock);
    note = sNote;
  }
  const fs::path tmp = fs::path(sFile).replace_extension(".tmp");
  std::FILE* f = std::fopen(tmp.c_str(), "wb");
  if (f == nullptr) return;
  std::fprintf(f, "pid %lu\nlabel %s\nstarted %s\nupdated %s\nstate %s\nframe %u\nstill_seconds %u\nnote %s\nlog %s\ncommand %s\n",
               static_cast<unsigned long>(getpid()), sLabel.c_str(), sStarted.c_str(), Now().c_str(), state, progress,
               stillSeconds, note.c_str(), PortLog_Path(), CommandLine().c_str());
  std::fclose(f);
  std::error_code ec;
  fs::rename(tmp, sFile, ec);
}

#ifdef __ANDROID__
long ReadNumber(const std::string& path) {
  long v = -1;
  if (std::FILE* f = std::fopen(path.c_str(), "rb")) {
    if (std::fscanf(f, "%ld", &v) != 1) v = -1;
    std::fclose(f);
  }
  return v;
}
struct MemNow {
  long rssMb = -1, peakMb = -1, availMb = -1, totalMb = -1;
};
long KbField(const char* path, const char* name) {
  long kb = -1;
  if (std::FILE* f = std::fopen(path, "rb")) {
    char line[256];
    const size_t n = std::strlen(name);
    while (std::fgets(line, sizeof line, f) != nullptr) {
      if (std::strncmp(line, name, n) == 0 && line[n] == ':') {
        kb = std::strtol(line + n + 1, nullptr, 10);
        break;
      }
    }
    std::fclose(f);
  }
  return kb;
}
MemNow ReadMemory() {
  MemNow m;
  const long rss = KbField("/proc/self/status", "VmRSS"), peak = KbField("/proc/self/status", "VmHWM");
  const long avail = KbField("/proc/meminfo", "MemAvailable"), total = KbField("/proc/meminfo", "MemTotal");
  m.rssMb = rss < 0 ? -1 : rss / 1024;
  m.peakMb = peak < 0 ? -1 : peak / 1024;
  m.availMb = avail < 0 ? -1 : avail / 1024;
  m.totalMb = total < 0 ? -1 : total / 1024;
  return m;
}
std::string MemoryText(const MemNow& m) {
  char text[160];
  std::snprintf(text, sizeof text, "the app uses %ld MB (most so far %ld MB), the phone has %ld MB free of %ld MB", m.rssMb, m.peakMb, m.availMb,
                m.totalMb);
  return text;
}

void LogDeviceState() {
  std::string line = "[device] cpu MHz now/top:";
  for (int c = 0; c < 12; ++c) {
    const std::string base = "/sys/devices/system/cpu/cpu" + std::to_string(c) + "/cpufreq/";
    const long cur = ReadNumber(base + "scaling_cur_freq");
    const long top = ReadNumber(base + "cpuinfo_max_freq");
    if (cur < 0 && top < 0) continue;
    line += " " + (cur >= 0 ? std::to_string(cur / 1000) : std::string("?")) + "/" + (top >= 0 ? std::to_string(top / 1000) : std::string("?"));
  }
  line += " | temps:";
  int shown = 0;
  for (int z = 0; z < 40 && shown < 10; ++z) {
    const std::string base = "/sys/class/thermal/thermal_zone" + std::to_string(z) + "/";
    const long t = ReadNumber(base + "temp");
    if (t < 0) continue;
    std::string type;
    if (std::FILE* f = std::fopen((base + "type").c_str(), "rb")) {
      char buf[64] = {};
      if (std::fgets(buf, sizeof buf, f) != nullptr) type = buf;
      std::fclose(f);
      while (!type.empty() && (type.back() == '\n' || type.back() == '\r')) type.pop_back();
    }
    line += " " + type + "=" + std::to_string(t >= 1000 ? t / 1000 : t) + "C";
    ++shown;
  }
  if (shown == 0) line += " none readable";
  line += " | memory: " + MemoryText(ReadMemory());
  std::fprintf(stderr, "%s\n", line.c_str());
}

bool SDLCALL LowMemoryWatch(void*, SDL_Event* event) {
  if (event->type != SDL_EVENT_LOW_MEMORY) return true;
  static std::atomic<unsigned long long> lastLine{0};
  const unsigned long long tick = TickMs(), last = lastLine.load();
  if (last != 0 && tick - last < 20000ull) return true;
  lastLine.store(tick);
  std::fprintf(stderr, "[device] the system says memory is low: %s\n", MemoryText(ReadMemory()).c_str());
  return true;
}

void WatchMemory(unsigned long long tick) {
  static bool watching = false;
  if (!watching && SDL_WasInit(SDL_INIT_EVENTS) != 0) {
    watching = SDL_AddEventWatch(LowMemoryWatch, nullptr);
  }
  static unsigned long long lastLine = 0;
  const MemNow m = ReadMemory();
  if (m.availMb < 0 || m.totalMb <= 0) return;
  const bool low = m.availMb < 250 || m.availMb * 100 < m.totalMb * 8;
  if (!low || (lastLine != 0 && tick - lastLine < 20000ull)) return;
  lastLine = tick;
  std::fprintf(stderr, "[device] MEMORY LOW: %s. Android may end the app now to free memory (no crash report is possible then; the next "
               "start says so in its log)\n", MemoryText(m).c_str());
}
#endif

void* Watch(void*) {
  uint32_t last = sProgress();
#ifdef __ANDROID__
  unsigned long long nextDevice = TickMs() + 60000ull;
#endif
  unsigned long long lastMove = TickMs();
  const unsigned long long watchStart = lastMove;
  bool reported = false;
  while (!sStopped.load()) {
    SleepMs(2000);
    if (sStopped.load()) break;
    const uint32_t now = sProgress();
    const unsigned long long tick = TickMs();
#ifdef __ANDROID__
    if (tick >= nextDevice) {
      nextDevice = tick + 60000ull;
      LogDeviceState();
    }
    WatchMemory(tick);
#endif
    if (sWaitingForPlayer.load() || sMessageWindows.load() > 0) {
      lastMove = tick;
      Write(now, 0, "waiting for the player");
      continue;
    }
    if (now != last) {
      if (last == 0 && now != 0) {
        std::fprintf(stderr, "[start-up] first game picture %llu s after the watchdog started\n",
                     static_cast<unsigned long long>((tick - watchStart) / 1000));
      }
      last = now;
      lastMove = tick;
      if (reported) {
        std::fprintf(stderr, "[watchdog] moving again at frame %u\n", now);
        reported = false;
      }
    }
    const unsigned still = static_cast<unsigned>((tick - lastMove) / 1000);
    const unsigned limit = (now == 0 && !sExitWhenStuck && std::getenv("XD_STUCK_SECS") == nullptr && sStuckSeconds != 0 && sStuckSeconds < 300)
                               ? 300u : sStuckSeconds;
    const bool stuck = limit != 0 && still >= limit;
    Write(now, still, stuck ? "STUCK" : (still >= 6 ? "slow" : "running"));
    if (stuck && !reported) {
      reported = true;
      std::fprintf(stderr, "\n[watchdog] STUCK: no new game frame for %u s (at frame %u).\n", still, now);
      PortCrash_PrintAllThreadStacks("every thread's calls (most recent first):");
      PortLog_Flush();
      const struct timespec nap = {2, 0};
      nanosleep(&nap, nullptr);
      PortCrash_PrintAllThreadStacks("2 s later:");
      PortLog_Flush();
      if (sExitWhenStuck) {
        std::fprintf(stderr, "[watchdog] test run: ending with exit code 124\n");
        PortLog_Flush();
        Write(now, still, "STUCK (ended)");
        _exit(124);
      }
      char summary[128];
      std::snprintf(summary, sizeof summary, "no new game frame for %u s (at frame %u)", still, now);
      PortCrash_RunReportHook("stuck", summary, nullptr, 60000);
      PortLog_Flush();
    }
  }
  return nullptr;
}

void Remove() {
  sStopped.store(true);
  std::error_code ec;
  fs::remove(sFile, ec);
}
}

extern "C" void PortRunStatus_Start(const char* appFolder, const char* label, uint32_t (*progress)(void),
                                    unsigned stuckSeconds, bool exitWhenStuck) {
  static bool started = false;
  if (started || progress == nullptr) return;
  started = true;
  const fs::path folder = PortUser_Folder(appFolder) / "running";
  std::error_code ec;
  fs::create_directories(folder, ec);
  sFile = folder / ("p" + std::to_string(getpid()) + ".txt");
  sLabel = label != nullptr ? label : "";
  sStarted = Now();
  sProgress = progress;
  sStuckSeconds = stuckSeconds;
  sExitWhenStuck = exitWhenStuck;
  Write(progress(), 0, "starting");
  std::atexit(Remove);
  pthread_t thread;
  if (pthread_create(&thread, nullptr, Watch, nullptr) == 0) {
    pthread_detach(thread);
  }
}

extern "C" void PortRunStatus_SetWaitingForPlayer(bool waiting) { sWaitingForPlayer.store(waiting); }
extern "C" void PortRunStatus_MessageWindow(bool open) { sMessageWindows.fetch_add(open ? 1 : -1); }

extern "C" void PortRunStatus_SetNote(const char* note) {
  std::lock_guard<std::mutex> lock(sNoteLock);
  sNote = note != nullptr ? note : "";
}

#ifdef __ANDROID__
namespace {
const char* ExitReasonText(int reason) {
  switch (reason) {
  case 1: return "the app ended itself";
  case 2: return "ended by a signal from outside the app";
  case 3: return "Android ended the app to free memory (the phone ran out of memory; no crash report is possible then)";
  case 4: return "a crash in the app's Java part";
  case 5: return "a crash in the program's own code that our crash report did not catch";
  case 6: return "the app stopped responding (Android's \"app isn't responding\")";
  case 7: return "the app failed while starting";
  case 8: return "a permission was taken away";
  case 9: return "Android ended the app for using too much (excessive resource use)";
  case 10: return "ended by the player (swiped away or closed from the system)";
  case 11: return "stopped by the player (Force stop in the system settings)";
  case 12: return "a part it depends on ended";
  case 13: return "ended by Android (other reason)";
  case 14: return "frozen and ended by Android";
  case 15: return "ended because the app's install changed";
  case 16: return "ended because the app was updated";
  default: return "ended, Android does not say why";
  }
}

bool JavaFailed(JNIEnv* env) {
  if (!env->ExceptionCheck()) return false;
  env->ExceptionClear();
  return true;
}

std::string JavaText(JNIEnv* env, jobject s) {
  std::string out;
  if (s == nullptr) return out;
  const char* chars = env->GetStringUTFChars(static_cast<jstring>(s), nullptr);
  if (chars != nullptr) {
    out = chars;
    env->ReleaseStringUTFChars(static_cast<jstring>(s), chars);
  }
  return out;
}

fs::path LogOfProcess(const fs::path& folder, long pid, long long endMs) {
  const std::string tail = "_p" + std::to_string(pid) + ".log";
  fs::path best;
  long long bestTime = 0;
  std::error_code ec;
  for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
    const std::string name = it->path().filename().string();
    if (name.size() <= tail.size() || name.compare(name.size() - tail.size(), tail.size(), tail) != 0) continue;
    struct stat st {};
    if (stat(it->path().c_str(), &st) != 0) continue;
    const long long modified = static_cast<long long>(st.st_mtime) * 1000;
    if (modified > endMs + 60000 || modified < endMs - 24ll * 3600 * 1000) continue;
    if (modified > bestTime) best = it->path(), bestTime = modified;
  }
  return best;
}
}

extern "C" void PortRunStatus_NotePreviousExits(const char* appFolder) {
  static bool done = false;
  static std::string sTold;
  if (done) {
    if (!sTold.empty()) std::fprintf(stderr, "%s", sTold.c_str());
    return;
  }
  done = true;
  const int api = SDL_GetAndroidSDKVersion();
  if (api < 30) {
    sTold = "[android] how earlier runs ended: Android " + std::to_string(api) + " does not tell (needs Android 11)\n";
    std::fprintf(stderr, "%s", sTold.c_str());
    return;
  }
  const char* logPath = PortLog_Path();
  const fs::path folder = PortUser_Folder(appFolder) / "logs";
  JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
  if (env == nullptr || env->PushLocalFrame(64) != 0) return;
  const fs::path seenFile = folder / ".exits_told";
  long long seen = 0;
  if (std::FILE* f = std::fopen(seenFile.c_str(), "rb")) {
    if (std::fscanf(f, "%lld", &seen) != 1) seen = 0;
    std::fclose(f);
  }
  long long newest = seen;
  int told = 0;
  do {
    jobject activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (activity == nullptr) break;
    jclass context = env->FindClass("android/content/Context");
    if (JavaFailed(env) || context == nullptr) break;
    jmethodID getService = env->GetMethodID(context, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
    if (JavaFailed(env) || getService == nullptr) break;
    jobject manager = env->CallObjectMethod(activity, getService, env->NewStringUTF("activity"));
    if (JavaFailed(env) || manager == nullptr) break;
    jclass managerClass = env->FindClass("android/app/ActivityManager");
    if (JavaFailed(env) || managerClass == nullptr) break;
    jmethodID history = env->GetMethodID(managerClass, "getHistoricalProcessExitReasons", "(Ljava/lang/String;II)Ljava/util/List;");
    if (JavaFailed(env) || history == nullptr) break;
    jobject list = env->CallObjectMethod(manager, history, static_cast<jstring>(nullptr), 0, 8);
    if (JavaFailed(env) || list == nullptr) break;
    jclass listClass = env->FindClass("java/util/List");
    jclass infoClass = env->FindClass("android/app/ApplicationExitInfo");
    if (JavaFailed(env) || listClass == nullptr || infoClass == nullptr) break;
    jmethodID size = env->GetMethodID(listClass, "size", "()I");
    jmethodID get = env->GetMethodID(listClass, "get", "(I)Ljava/lang/Object;");
    jmethodID getPid = env->GetMethodID(infoClass, "getPid", "()I");
    jmethodID getReason = env->GetMethodID(infoClass, "getReason", "()I");
    jmethodID getStatus = env->GetMethodID(infoClass, "getStatus", "()I");
    jmethodID getImportance = env->GetMethodID(infoClass, "getImportance", "()I");
    jmethodID getPss = env->GetMethodID(infoClass, "getPss", "()J");
    jmethodID getRss = env->GetMethodID(infoClass, "getRss", "()J");
    jmethodID getTime = env->GetMethodID(infoClass, "getTimestamp", "()J");
    jmethodID getDescription = env->GetMethodID(infoClass, "getDescription", "()Ljava/lang/String;");
    jmethodID getProcess = env->GetMethodID(infoClass, "getProcessName", "()Ljava/lang/String;");
    if (JavaFailed(env) || size == nullptr || get == nullptr || getPid == nullptr || getReason == nullptr || getStatus == nullptr ||
        getImportance == nullptr || getPss == nullptr || getRss == nullptr || getTime == nullptr || getDescription == nullptr || getProcess == nullptr) {
      break;
    }
    const jint count = env->CallIntMethod(list, size);
    if (JavaFailed(env)) break;
    for (jint i = count - 1; i >= 0; --i) {
      jobject info = env->CallObjectMethod(list, get, i);
      if (JavaFailed(env) || info == nullptr) continue;
      const long long when = env->CallLongMethod(info, getTime);
      const long pid = env->CallIntMethod(info, getPid);
      const int reason = env->CallIntMethod(info, getReason);
      const int status = env->CallIntMethod(info, getStatus);
      const int importance = env->CallIntMethod(info, getImportance);
      const long long pssKb = env->CallLongMethod(info, getPss), rssKb = env->CallLongMethod(info, getRss);
      const std::string description = JavaText(env, env->CallObjectMethod(info, getDescription));
      const std::string process = JavaText(env, env->CallObjectMethod(info, getProcess));
      if (JavaFailed(env)) {
        env->DeleteLocalRef(info);
        continue;
      }
      env->DeleteLocalRef(info);
      if (when <= seen || process.find(':') != std::string::npos) continue;
      if (when > newest) newest = when;
      const std::time_t t = static_cast<std::time_t>(when / 1000);
      std::tm tm{};
      localtime_r(&t, &tm);
      char stamp[32];
      std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", &tm);
      const fs::path old = LogOfProcess(folder, pid, when);
      bool planned = false;
      if (!old.empty()) {
        if (std::FILE* f = std::fopen(old.c_str(), "rb")) {
          char tailText[4097] = {};
          std::fseek(f, 0, SEEK_END);
          const long length = std::ftell(f);
          std::fseek(f, length > 4096 ? length - 4096 : 0, SEEK_SET);
          tailText[std::fread(tailText, 1, 4096, f)] = 0;
          std::fclose(f);
          planned = std::strstr(tailText, "[android restart] the app starts again") != nullptr;
        }
      }
      char line[900];
      std::snprintf(line, sizeof line,
                    "[android] the run of process %ld ended at %s: %s (reason %d, status %d%s; the app %s; it used %lld MB, %lld MB counted by "
                    "Android)%s%s\n",
                    pid, stamp,
                    planned                    ? "the game started itself again (planned: New Game setup or soft reset)"
                    : reason == 1 && status == 3 ? "the app ended itself after its own crash or stop report (its log says which)"
                                               : ExitReasonText(reason),
                    reason,
                    status, reason == 2 || reason == 5 ? " = the signal" : "", importance <= 200 ? "was on screen" : "was in the background",
                    rssKb / 1024, pssKb / 1024, description.empty() ? "" : ": ", description.c_str());
      std::fputs(line, stderr);
      sTold += line;
      ++told;
      if (!old.empty() && (logPath == nullptr || old.string() != logPath)) {
        struct stat before {};
        const bool haveTimes = stat(old.c_str(), &before) == 0;
        if (std::FILE* f = std::fopen(old.c_str(), "ab")) {
          std::fprintf(f, "\n[told at the next start] %s", line + std::strlen("[android] "));
          std::fclose(f);
          if (haveTimes) {
            const struct timespec times[2] = {before.st_atim, before.st_mtim};
            utimensat(AT_FDCWD, old.c_str(), times, 0);
          }
        }
      }
    }
  } while (false);
  JavaFailed(env);
  env->PopLocalFrame(nullptr);
  if (told == 0) {
    sTold = "[android] how earlier runs ended: nothing new since the last start\n";
    std::fprintf(stderr, "%s", sTold.c_str());
  }
  if (newest > seen) {
    if (std::FILE* f = std::fopen(seenFile.c_str(), "wb")) {
      std::fprintf(f, "%lld\n", newest);
      std::fclose(f);
    }
  }
}
#endif
#endif
