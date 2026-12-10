#ifndef XD_AUTO_SAVE_H
#define XD_AUTO_SAVE_H

#include <cstdint>
#include <string>

namespace xd::autosave {

void Frame();
void BattleEnded(unsigned battle);
void SaveWritten();
bool Enabled(std::string* why = nullptr);

enum class Badge { None, Saving, Saved, NotSaved };
Badge BadgeNow(std::string& text, float& alpha);
Badge BadgeNow(std::string& text, float& alpha, float& age);
void BadgeTick();
float BadgeClock();
bool BadgeWanted();

}

extern "C" void PortXD_AutoSaveCaught(void);

#endif
