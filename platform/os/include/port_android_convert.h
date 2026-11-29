#ifndef PORT_ANDROID_CONVERT_H
#define PORT_ANDROID_CONVERT_H

#ifdef __cplusplus
extern "C" {
#endif
int PortAndroid_IsDrawProcess(void);
void PortAndroid_DrawProcessStart(void);
#ifdef __cplusplus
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
int RunDrawGame(const std::map<std::string, std::string>& env, const std::function<bool()>& cancelled, std::string& why);
}
#endif
#endif

#endif
