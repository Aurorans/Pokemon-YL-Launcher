#ifndef XD_PLAYTHROUGH_H
#define XD_PLAYTHROUGH_H

#include "xd_save_picker.h"

#include <mods.h>
#include <playthrough.h>
#include <rulesets.h>

#include <dolphin/pad.h>

#include <map>
#include <string>
#include <vector>

namespace xd::pt {

bool HeldBattleItemsActive();
bool HeldBattleItemsShopAvailable();

struct ChoiceState {
  engine::mods::ChoiceDef def;
  std::vector<bool> offered;
  std::string value;
};

struct ModChoice {
  std::string id, name, version, description;
  engine::mods::Applies applies = engine::mods::Applies::NewPlaythrough;
  std::string reason;
  bool on = false;
  std::vector<ChoiceState> choices;
};

struct Defaults {
  engine::playthrough::Engine engine = engine::playthrough::Engine::Faithful;
  std::vector<ModChoice> mods;
  bool restarted = false;
  std::string randomizer;
  std::string moreShadows;
  std::vector<std::string> challenges;
  std::vector<std::string> options;
  engine::rulesets::Choice rules;
  bool fromLast = false;
  int pcBoxes = 0;
  bool hasSpeedrun = false;
  engine::playthrough::Speedrun speedrun;
};

Defaults NewGameDefaults();
engine::playthrough::Setup SetupOf(engine::playthrough::Engine engine, const std::vector<ModChoice>& mods,
                                   const std::string& randomizer = {}, const std::vector<std::string>& challenges = {},
                                   const std::vector<std::string>& options = {});
const std::vector<std::string>& CurrentOptions();
void OptionsChanged(const std::vector<std::string>& options, const std::string& note);
const std::string& LoadedRandomizer();
std::string BootRandomizer();
void RandomizerMade(const std::string& code);
std::string RandomizerFixFrom();
void RandomizerFixChecked(bool used, const std::string& what);
std::string BootMoreShadows();
void MoreShadowsMade(const std::string& text);
const std::string& LoadedMoreShadows();
bool NeedsRestart(const engine::playthrough::Setup& setup);
bool LooksChangeAvailable(std::string* why);
engine::rulesets::Looks CurrentLooks();
engine::rulesets::Choice CurrentChoice();
bool ChangeLooks(const std::vector<std::string>& order, const std::map<int, std::string>& pins, std::string& error);
bool LooksNeedRestart();
bool ModChoiceChangeAvailable();
std::string ModChoiceNow(const std::string& modId, const std::string& choiceId);
bool ChangeModChoice(const engine::playthrough::ModUse& use, const std::string& choiceId, const std::string& value, std::string& error);
void Begin(const engine::playthrough::Setup& setup, const std::string& settingsChanged);
void NewGameBack();

bool WorldModsFixed(std::vector<std::string>& ids);
std::vector<std::string> LoadedModIds();
engine::mods::AppliesVerdict ModApplies(const engine::mods::ModFolder& mod);
void RestartForMods(const std::vector<engine::playthrough::ModUse>& use);
void RestartNow(const char* why);
void RestartToTitle();
bool PickerPossible();
void PickerAnswer(const xd::picker::Row* row);

bool RestartForRoom(bool gen4, bool gen4Rules, const std::string& ruleSet = "", bool gen57 = false);

const std::vector<std::string>& ContinueProblems();
void ContinueAnswer(bool carryOn);
void ContinueGoOn();
bool EngineQuestionPossible();
engine::playthrough::Engine EngineQuestionSave();
void EngineAnswer(int answer);
void ApplySplit(const char* why);
std::string SplitNow(engine::playthrough::Engine engine);
std::vector<std::string> EngineQuestionSettings();

bool TitleInput(PADStatus* status, int select, u16 newButtons);
void PadPoll(PADStatus* status);
bool ScreenEnabled();
std::string RestartLabel();
bool TimerWatch();
bool ContinueWatch();
void NoteTitleSeen();
void NoteNewGameCreated();
void LateContinueNet();
void TimerPersist();
bool ChallengesPossible();
void RuleNote(const std::string& what);

}

bool PortXD_OpenNewGameSetup();
bool PortXD_OpenSavePicker();
bool PortXD_OpenContinueQuestion();
bool PortXD_ContinueNoteReal(const std::string& text);
bool PortXD_OpenContinueRefusal(const std::string& head, const std::string& red, const std::string& soft, const std::string& who);
bool PortXD_OpenEngineQuestion();
bool PortXD_ShowRuleMessage(const std::string& text);
void PortXD_ShowNote(const std::string& text, float seconds);

#endif
