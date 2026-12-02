#ifdef __ANDROID__
#include <settings.h>

#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_system.h>
#include <SDL3/SDL_video.h>

#include <android/api-level.h>
#include <android/native_window.h>
#include <dlfcn.h>
#include <jni.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

bool switched_off(const char* name) {
  const char* v = std::getenv(name);
  return v != nullptr && v[0] == '0' && v[1] == '\0';
}

std::string call_screen(const char* method, const char* signature, bool withRate, float rate) {
  JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
  jobject activity = static_cast<jobject>(SDL_GetAndroidActivity());
  if (env == nullptr || activity == nullptr) return "";
  jclass activityClass = env->GetObjectClass(activity);
  jmethodID getLoader = env->GetMethodID(activityClass, "getClassLoader", "()Ljava/lang/ClassLoader;");
  jobject loader = env->CallObjectMethod(activity, getLoader);
  jclass loaderClass = env->GetObjectClass(loader);
  jmethodID loadClass = env->GetMethodID(loaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
  jstring name = env->NewStringUTF("net.pokemonxdpc.port.Screen");
  jclass screen = static_cast<jclass>(env->CallObjectMethod(loader, loadClass, name));
  std::string text;
  if (env->ExceptionCheck() || screen == nullptr) {
    env->ExceptionClear();
    text = "";
  } else {
    jmethodID m = env->GetStaticMethodID(screen, method, signature);
    jstring result = nullptr;
    if (m != nullptr && !env->ExceptionCheck()) {
      result = static_cast<jstring>(withRate ? env->CallStaticObjectMethod(screen, m, activity, static_cast<jfloat>(rate))
                                             : env->CallStaticObjectMethod(screen, m, activity));
    }
    if (env->ExceptionCheck()) {
      env->ExceptionClear();
      result = nullptr;
    }
    if (result != nullptr) {
      const char* chars = env->GetStringUTFChars(result, nullptr);
      if (chars != nullptr) {
        text = chars;
        env->ReleaseStringUTFChars(result, chars);
      }
      env->DeleteLocalRef(result);
    }
    env->DeleteLocalRef(screen);
  }
  env->DeleteLocalRef(name);
  env->DeleteLocalRef(loaderClass);
  env->DeleteLocalRef(loader);
  env->DeleteLocalRef(activityClass);
  env->DeleteLocalRef(activity);
  return text;
}

int api_level() {
  static int level = -1;
  if (level < 0) {
    level = android_get_device_api_level();
  }
  return level;
}

float wanted_rate() {
  namespace es = engine::settings;
  const es::Registry& r = es::Global();
  const int32_t choice = r.Enum("video.frame_rate").Get();
  if (choice == r.ChoiceIndex("video.frame_rate", "monitor")) return 0.f;
  for (int hz : {120, 144, 165, 180, 240}) {
    if (choice == r.ChoiceIndex("video.frame_rate", std::to_string(hz).c_str()) && !r.Bool("video.performance").Get()) {
      return static_cast<float>(hz);
    }
  }
  return 60.f;
}

using SetFrameRateFn = int32_t (*)(ANativeWindow*, float, int8_t);
using SetFrameRateStrategyFn = int32_t (*)(ANativeWindow*, float, int8_t, int8_t);

ANativeWindow* sVoted = nullptr;
float sVotedRate = -1.f;
bool sRefreshOff = false;

float screen_hz(SDL_Window* window) {
  const SDL_DisplayID display = window != nullptr ? SDL_GetDisplayForWindow(window) : 0;
  const SDL_DisplayMode* mode = display != 0 ? SDL_GetCurrentDisplayMode(display) : nullptr;
  return mode != nullptr ? mode->refresh_rate : 0.f;
}

void ask_refresh(SDL_Window* window, const char* when, bool force) {
  if (sRefreshOff || window == nullptr) return;
  const float want = wanted_rate();
  auto* surface = static_cast<ANativeWindow*>(
      SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, nullptr));
  if (!force && surface == sVoted && want == sVotedRate) return;
  sVoted = surface;
  sVotedRate = want;
  const float now = screen_hz(window);
  if (api_level() >= 30) {
    if (surface == nullptr) {
      std::fprintf(stderr, "[android] refresh rate (%s): no window surface yet; the screen is at %.2f Hz\n", when,
                   static_cast<double>(now));
      sVoted = nullptr;
      return;
    }
    void* lib = dlopen("libandroid.so", RTLD_NOW);
    auto strategy = lib != nullptr ? reinterpret_cast<SetFrameRateStrategyFn>(dlsym(lib, "ANativeWindow_setFrameRateWithChangeStrategy"))
                                   : nullptr;
    auto plain = lib != nullptr ? reinterpret_cast<SetFrameRateFn>(dlsym(lib, "ANativeWindow_setFrameRate")) : nullptr;
    int32_t result = -1;
    if (strategy != nullptr) {
      result = strategy(surface, want, 1, 0);
    } else if (plain != nullptr) {
      result = plain(surface, want, 1);
    }
    if (want > 0.f) {
      std::fprintf(stderr, "[android] refresh rate (%s): asked for %.0f Hz or a whole multiple (fixed-rate pictures, only if the "
                           "switch is seamless): %s; the screen is at %.2f Hz now\n",
                   when, static_cast<double>(want), result == 0 ? "accepted" : "refused", static_cast<double>(now));
    } else {
      std::fprintf(stderr, "[android] refresh rate (%s): no request (\"Match the monitor\"): %s; the screen is at %.2f Hz\n", when,
                   result == 0 ? "cleared" : "not cleared", static_cast<double>(now));
    }
    return;
  }
  const std::string said = call_screen("preferMode", "(Landroid/app/Activity;F)Ljava/lang/String;", true, want);
  std::fprintf(stderr, "[android] refresh rate (%s, Android API %d): %s\n", when, api_level(),
               said.empty() ? "the helper is not in this app" : said.c_str());
}

}

extern "C" {

void PortAndroid_DisplayStart(SDL_Window* window) {
  if (switched_off("XD_ANDROID_SUSTAINED")) {
    std::fprintf(stderr, "[android] sustained performance: not asked (XD_ANDROID_SUSTAINED=0)\n");
  } else {
    const std::string said = call_screen("sustained", "(Landroid/app/Activity;)Ljava/lang/String;", false, 0.f);
    std::fprintf(stderr, "[android] sustained performance: %s\n", said.empty() ? "unsupported (the helper is not in this app)" : said.c_str());
  }
  sRefreshOff = switched_off("XD_ANDROID_REFRESH");
  if (sRefreshOff) {
    std::fprintf(stderr, "[android] refresh rate: not asked (XD_ANDROID_REFRESH=0); the screen is at %.2f Hz\n",
                 static_cast<double>(screen_hz(window)));
  }
  ask_refresh(window, "start", true);
  std::fflush(stderr);
}

void PortAndroid_DisplayCheck(SDL_Window* window, const char* when) {
  ask_refresh(window, when, false);
  std::fflush(stderr);
}

void PortAndroid_DisplayModeChanged(SDL_Window* window) {
  std::fprintf(stderr, "[android] refresh rate: the screen is at %.2f Hz now\n", static_cast<double>(screen_hz(window)));
  std::fflush(stderr);
}

}
#endif
