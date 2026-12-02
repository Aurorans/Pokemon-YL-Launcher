#ifndef PORT_ANDROID_CONVERT_H
#define PORT_ANDROID_CONVERT_H

#ifdef __cplusplus
extern "C" {
#endif
int PortAndroid_IsDrawProcess(void);
void PortAndroid_DrawProcessStart(void);
void PortAndroid_DrawProcessFinished(int code);
#ifdef __cplusplus
}

#include <cstdlib>
#include <string>

namespace portandroid {
inline bool ParseFinishedCode(const std::string& text, int& code) {
  size_t i = 0;
  while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) i++;
  if (i == text.size()) return false;
  const char* start = text.c_str() + i;
  char* end = nullptr;
  const long v = std::strtol(start, &end, 10);
  if (end == start) return false;
  for (const char* p = end; *p != '\0'; p++) {
    if (*p != '\r' && *p != '\n' && *p != ' ' && *p != '\t') return false;
  }
  if (v < -1000000 || v > 1000000) return false;
  code = static_cast<int>(v);
  return true;
}
}

#ifdef __ANDROID__
#include <functional>
#include <map>
#include <string>

namespace portandroid {
std::string ConvertBegin(const std::string& title, const std::string& text);
void ConvertUpdate(const std::string& text, int percent);
void ConvertEnd(const std::string& finalText);
bool ConvertStopAsked();
constexpr int kDrawCrashed = -2;
int RunDrawGame(const std::map<std::string, std::string>& env, const std::function<bool()>& cancelled, std::string& why);
}
#endif
#endif

#endif
