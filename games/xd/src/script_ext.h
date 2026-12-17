#ifndef XD_SCRIPT_EXT_H
#define XD_SCRIPT_EXT_H

#include <mod_values.h>
#include <script_host.h>

#include <cstdint>
#include <map>
#include <functional>
#include <string>
#include <vector>

struct PortMenuPage;
struct PortMenuInput;

namespace xd::scriptext {

engine::mods::ModValues& Values();
void SetVersions(const std::map<std::string, std::string>& versionOf);
void LoadValues(const std::vector<engine::mods::ModValueSet>& sets, const char* why);
void ClearValues(const char* why);

std::vector<engine::mods::ModValueSet> ExportValues();
bool ValuesChanged(const std::vector<engine::mods::ModValueSet>& kept);

void Reset();
void RegisterApis(engine::script::Host& host);
engine::script::Value BattleRulesTable(const std::string& mod, const std::vector<engine::script::Value>& args, std::string& error);

using StoryCaller = bool (*)(const std::string& mod, const std::string& name, const std::vector<engine::script::Value>& args);
void SetStoryCaller(StoryCaller caller);
void SetUsesNameEntry(bool on);
void AppendNameEntryTexts(std::vector<std::pair<uint32_t, std::string>>& out);
using IntCaller = bool (*)(const std::string& mod, const std::string& name, const std::vector<engine::script::Value>& args, int64_t& out);
void SetIntCaller(IntCaller caller);
bool CallStoryInt(const std::string& mod, const std::string& name, int64_t& out);
void SetInStoryCall(bool on);
bool CallStory(const std::string& mod, const std::string& name, const std::vector<engine::script::Value>& args);
bool TalkStrip();
bool StoryRunning();
bool InStoryThread();
void SetArming(bool on);

void RunPending();
void AppendTalkTexts(std::vector<std::pair<uint32_t, std::string>>& out);
struct PcPickMarkNative { int box = 0, place = 0; std::string text; };
void PcPickNative(bool on, const std::function<int(int, int)>& choose, const std::string& header, const std::string& note, int count, int total,
                  const std::vector<PcPickMarkNative>& marks);
void DrawPage();
bool PageUp();
void DrawHud(bool gameWindowUp);

bool HasMenuEntries();
size_t MenuEntryCount();
const char* MenuEntryLabel(size_t i);
const char* MenuEntryMod(size_t i);
void MenuEntryRun(size_t i);
bool EntryPageUp();
void EntryPageFrame(const PortMenuInput* in);
void EntryPageReset();

void BattleStarted();
void BattleEnded();

}

extern "C" {
void PortXD_ScriptRunPending(void);
}

#endif
