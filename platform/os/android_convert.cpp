#ifdef __ANDROID__
#include "port_android_convert.h"

#include <SDL3/SDL_system.h>

#include <jni.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/file.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <thread>

namespace {

const char* const kDir = "/data/data/net.pokemonxdpc.port/files/";
std::string File(const char* name) { return std::string(kDir) + name; }

jobject CallApp(const char* className, const char* method, const char* signature, bool needsActivity, const std::string& s1, const std::string& s2, int n, bool* ok) {
  *ok = false;
  JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
  jobject activity = static_cast<jobject>(SDL_GetAndroidActivity());
  if (env == nullptr || activity == nullptr) return nullptr;
  if (env->PushLocalFrame(16) != 0) {
    env->ExceptionClear();
    return nullptr;
  }
  jobject result = nullptr;
  bool done = false;
  do {
    jclass activityClass = env->GetObjectClass(activity);
    jmethodID getLoader = env->GetMethodID(activityClass, "getClassLoader", "()Ljava/lang/ClassLoader;");
    jobject loader = env->CallObjectMethod(activity, getLoader);
    if (env->ExceptionCheck() || loader == nullptr) break;
    jclass loaderClass = env->GetObjectClass(loader);
    jmethodID loadClass = env->GetMethodID(loaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
    jstring name = env->NewStringUTF(className);
    jclass cls = static_cast<jclass>(env->CallObjectMethod(loader, loadClass, name));
    if (env->ExceptionCheck() || cls == nullptr) break;
    jmethodID m = env->GetStaticMethodID(cls, method, signature);
    if (m == nullptr) break;
    jstring j1 = env->NewStringUTF(s1.c_str()), j2 = env->NewStringUTF(s2.c_str());
    if (std::strcmp(signature, "(Landroid/app/Activity;Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;") == 0)
      result = env->CallStaticObjectMethod(cls, m, activity, j1, j2);
    else if (std::strcmp(signature, "(Landroid/content/Context;)Ljava/lang/String;") == 0)
      result = env->CallStaticObjectMethod(cls, m, activity);
    else if (std::strcmp(signature, "(Ljava/lang/String;I)V") == 0)
      env->CallStaticVoidMethod(cls, m, j1, static_cast<jint>(n));
    else if (std::strcmp(signature, "(Ljava/lang/String;)V") == 0)
      env->CallStaticVoidMethod(cls, m, j1);
    if (env->ExceptionCheck()) {
      result = nullptr;
      break;
    }
    done = true;
  } while (false);
  (void)needsActivity;
  if (env->ExceptionCheck()) env->ExceptionClear();
  *ok = done;
  return env->PopLocalFrame(done ? result : nullptr);
}

bool AppVisible() {
  JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
  jobject activity = static_cast<jobject>(SDL_GetAndroidActivity());
  if (env == nullptr || activity == nullptr) return false;
  if (env->PushLocalFrame(16) != 0) {
    env->ExceptionClear();
    return true;
  }
  bool v = true;
  do {
    jclass activityClass = env->GetObjectClass(activity);
    jmethodID getLoader = env->GetMethodID(activityClass, "getClassLoader", "()Ljava/lang/ClassLoader;");
    jobject loader = env->CallObjectMethod(activity, getLoader);
    if (env->ExceptionCheck() || loader == nullptr) break;
    jclass loaderClass = env->GetObjectClass(loader);
    jmethodID loadClass = env->GetMethodID(loaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
    jstring name = env->NewStringUTF("net.pokemonxdpc.port.Convert");
    jclass cls = static_cast<jclass>(env->CallObjectMethod(loader, loadClass, name));
    if (env->ExceptionCheck() || cls == nullptr) break;
    jmethodID m = env->GetStaticMethodID(cls, "visible", "()Z");
    if (m == nullptr) break;
    const bool answer = env->CallStaticBooleanMethod(cls, m) == JNI_TRUE;
    if (env->ExceptionCheck()) break;
    v = answer;
  } while (false);
  if (env->ExceptionCheck()) env->ExceptionClear();
  env->PopLocalFrame(nullptr);
  return v;
}

std::string TextOf(jobject s) {
  if (s == nullptr) return std::string();
  JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
  const char* chars = env->GetStringUTFChars(static_cast<jstring>(s), nullptr);
  std::string r = chars != nullptr ? chars : "";
  if (chars != nullptr) env->ReleaseStringUTFChars(static_cast<jstring>(s), chars);
  env->DeleteLocalRef(s);
  return r;
}

}

extern "C" int PortAndroid_IsDrawProcess(void) {
  static int answer = -1;
  if (answer < 0) {
    answer = 0;
    std::FILE* f = std::fopen("/proc/self/cmdline", "rb");
    if (f != nullptr) {
      char buf[256] = {};
      const size_t n = std::fread(buf, 1, sizeof(buf) - 1, f);
      std::fclose(f);
      const std::string name(buf, strnlen(buf, n));
      answer = name.size() > 5 && name.compare(name.size() - 5, 5, ":draw") == 0 ? 1 : 0;
    }
  }
  return answer;
}

extern "C" void PortAndroid_DrawProcessStart(void) {
  if (!PortAndroid_IsDrawProcess()) return;
  const int lock = open(File("draw.lock").c_str(), O_RDWR | O_CREAT, 0600);
  if (lock >= 0) flock(lock, LOCK_EX);
  std::ifstream in(File("xd_draw_env.txt"), std::ios::binary);
  std::string line;
  int n = 0;
  while (std::getline(in, line)) {
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
    const size_t eq = line.find('=');
    if (line.empty() || line[0] == '#' || eq == std::string::npos || eq == 0) continue;
    setenv(line.substr(0, eq).c_str(), line.c_str() + eq + 1, 1);
    n++;
  }
  in.close();
  std::remove(File("xd_draw_env.txt").c_str());
  unsetenv("XD_LAUNCHER_SCRIPT");
  std::fprintf(stderr, "[android draw] the drawing process: %d settings taken, pid %d\n", n, static_cast<int>(getpid()));
  const std::string tmp = File("draw.started.tmp");
  if (std::FILE* f = std::fopen(tmp.c_str(), "wb")) {
    std::fprintf(f, "%d\n", static_cast<int>(getpid()));
    std::fclose(f);
    std::rename(tmp.c_str(), File("draw.started").c_str());
  }
}

extern "C" void PortAndroid_DrawProcessFinished(int code) {
  if (!PortAndroid_IsDrawProcess()) return;
  const std::string tmp = File("draw.finished.tmp");
  if (std::FILE* f = std::fopen(tmp.c_str(), "wb")) {
    std::fprintf(f, "%d\n", code);
    std::fclose(f);
    std::rename(tmp.c_str(), File("draw.finished").c_str());
  }
}

namespace portandroid {

std::string ConvertBegin(const std::string& title, const std::string& text) {
  bool ok = false;
  jobject r = CallApp("net.pokemonxdpc.port.Convert", "begin", "(Landroid/app/Activity;Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;", true, title, text, 0, &ok);
  if (!ok) return "the conversion service is not in this app";
  return TextOf(r);
}

void ConvertUpdate(const std::string& text, int percent) {
  bool ok = false;
  CallApp("net.pokemonxdpc.port.Convert", "update", "(Ljava/lang/String;I)V", false, text, "", percent, &ok);
}

void ConvertEnd(const std::string& finalText) {
  bool ok = false;
  CallApp("net.pokemonxdpc.port.Convert", "end", "(Ljava/lang/String;)V", false, finalText, "", 0, &ok);
}

bool ConvertStopAsked() { return access(File("convert_cancel").c_str(), F_OK) == 0; }

int RunDrawGame(const std::map<std::string, std::string>& env, const std::function<bool()>& cancelled, std::string& why) {
  std::remove(File("draw.started").c_str());
  std::remove(File("draw.finished").c_str());
  std::string text = "XD_NO_LAUNCHER=1\nXD_ANDROID_DRAW=1\n";
  for (const auto& kv : env) {
    const std::string& k = kv.first;
    const bool wanted = k.compare(0, 3, "XD_") == 0 || k == "SDL_AUDIODRIVER" || k == "SDL_AUDIO_DRIVER" || k == "SDL_WINDOW_ACTIVATE_WHEN_SHOWN" || k == "APPDATA";
    if (wanted && kv.second.find('\n') == std::string::npos) text += k + "=" + kv.second + "\n";
  }
  if (std::FILE* f = std::fopen(File("xd_draw_env.txt").c_str(), "wb")) {
    std::fwrite(text.data(), 1, text.size(), f);
    std::fclose(f);
  } else {
    why = "cannot write the drawing settings";
    return -1;
  }
  const auto t0 = std::chrono::steady_clock::now();
  auto open_screen = [&]() -> std::string {
    bool ok = false;
    jobject r = CallApp("net.pokemonxdpc.port.Draw", "begin", "(Landroid/content/Context;)Ljava/lang/String;", true, "", "", 0, &ok);
    return ok ? TextOf(r) : std::string("the drawing screen is not in this app");
  };
  for (int i = 0; i < 100 && !AppVisible() && !cancelled(); i++) std::this_thread::sleep_for(std::chrono::milliseconds(200));
  {
    const std::string started = open_screen();
    if (!started.empty()) {
      why = started;
      return -1;
    }
  }
  double next_try = 6.0;
  bool asked = false;
  while (access(File("draw.started").c_str(), F_OK) != 0) {
    if (cancelled()) {
      std::remove(File("xd_draw_env.txt").c_str());
      why = "stopped";
      return -1;
    }
    const double waited = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    if (waited > next_try && !asked) {
      next_try = waited + 6.0;
      if (AppVisible()) open_screen();
    }
    if (!asked && waited > 40.0) {
      asked = true;
      bool ok2 = false;
      CallApp("net.pokemonxdpc.port.Convert", "askTap", "(Ljava/lang/String;)V", false, "Tap to go on: the game's screen has to open to draw the pictures", "", 0, &ok2);
    }
    if (waited > 1800.0) {
      std::remove(File("xd_draw_env.txt").c_str());
      why = "the drawing screen did not open";
      return -1;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }
  int pid = 0;
  if (std::FILE* f = std::fopen(File("draw.started").c_str(), "rb")) {
    if (std::fscanf(f, "%d", &pid) != 1) pid = 0;
    std::fclose(f);
  }
  const int lock = open(File("draw.lock").c_str(), O_RDWR | O_CREAT, 0600);
  int result = 0;
  auto alive = [&]() { return pid > 1 ? (kill(pid, 0) == 0 || errno == EPERM) : (lock >= 0 && flock(lock, LOCK_EX | LOCK_NB) != 0); };
  while (alive()) {
    if (cancelled() && pid > 1) {
      kill(pid, SIGKILL);
      result = -1;
      why = "stopped";
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }
  if (lock >= 0) {
    flock(lock, LOCK_UN);
    close(lock);
  }
  std::remove(File("draw.started").c_str());
  if (result == 0) {
    if (access(File("draw.finished").c_str(), F_OK) != 0) {
      why = "the drawing game ended before it had finished (it crashed, or Android closed it): stopped here; the Reports page has a crash report if it crashed";
      result = kDrawCrashed;
    } else {
      std::string text;
      if (std::FILE* f = std::fopen(File("draw.finished").c_str(), "rb")) {
        char buf[64] = {};
        const size_t n = std::fread(buf, 1, sizeof(buf) - 1, f);
        std::fclose(f);
        text.assign(buf, n);
      }
      int code = 0;
      if (!ParseFinishedCode(text, code)) {
        why = "the drawing game's end mark could not be read (an end that was not completed): stopped here";
        result = kDrawCrashed;
      } else if (code != 0) {
        why = "the drawing game ended with exit code " + std::to_string(code) + (code == 2 ? " (some pictures could not be drawn)" : "");
        result = code > 0 ? code : kDrawCrashed;
      }
    }
  }
  std::remove(File("draw.finished").c_str());
  return result;
}

}
#endif
