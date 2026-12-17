#ifndef LAUNCHER_BROWSE_H
#define LAUNCHER_BROWSE_H

#include "launcher_icon.h"

#include <modbrowse.h>
#include <modcheck.h>
#include <mods.h>

#include <imgui.h>

#include <atomic>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

struct SDL_Renderer;
struct SDL_Texture;

namespace launcher::browse {

struct Host {
  std::filesystem::path stateFolder;
  std::filesystem::path modsFolder;
  std::filesystem::path updatesFolder;
  std::filesystem::path texturesRoot;
  const engine::modcheck::GameRules* rules = nullptr;
  bool testRun = false;
  std::string api = "https://gamebanana.com/apiv11";
  std::string thunderstoreApi = "https://thunderstore.io";
  std::string thunderstoreCommunity;
  uint64_t section = 0;
  bool allowLocal = false;
  int64_t portSince = engine::modbrowse::kPortPublicSince;
  std::string siteName = "GameBanana";
  std::string userAgent;
  std::string feedUrl, publicKey, product;
  const std::vector<engine::mods::ModFolder>* found = nullptr;
  std::function<void()> reload;
  std::function<void(const std::string&)> log;
  std::filesystem::path logsFolder;
  std::function<void(const std::filesystem::path&)> openFolder;
  std::function<void(const std::string& url)> openUrl;
  std::function<SDL_Renderer*()> renderer;
  std::function<std::vector<std::pair<std::string, std::filesystem::path>>()> cardRoots;
  std::function<void()> showInstalled;
  std::function<bool()> quietMoment;
  std::function<void(const std::string& id)> installedMakes;
};

struct Ui {
  float scale = 1;
  bool controller = false;
  ImVec4 good, warn, bad, dim, faint, accent, panel, panelHigh, line, text;
  ImFont* title = nullptr;
  ImFont* heading = nullptr;
  ImFont* bold = nullptr;
  std::function<void(const char*)> headingText;
  std::function<void(const std::string&)> dimText;
  std::function<bool(const char*)> primary;
  std::function<bool()> back;
  std::function<bool()> closeNow;
  std::function<bool(const char* id)> beginCard;
  std::function<void()> endCard;
  std::function<bool(const char* id, std::string* text)> inputText;
  std::function<bool()> hot;
  bool narrow = false;
  float maxWidth = 0;
  float W(float dp) const { return maxWidth > 0 && dp * scale > maxWidth ? maxWidth : dp * scale; }
};

class Browser {
 public:
  Browser() = default;
  ~Browser();
  void Init(const Host& host);
  void Poll();

  void Draw(const Ui& ui);
  void DrawWindows(const Ui& ui);

  struct Note {
    std::string text;
    int level = 0;
    uint64_t updateMod = 0, updateFile = 0;
  };
  std::vector<Note> NotesFor(const std::string& localId, bool pack);
  void UpdateFromInstalled(uint64_t modId, uint64_t fileId) { StartInstall(modId, fileId); }
  bool InstallRunning() const { return installBusy_ || installOpen_; }
  void OpenMod(uint64_t modId);
  bool InDetails() const { return open_ != 0; }
  bool WantsTab() { const bool w = wantTab_; wantTab_ = false; return w; }
  bool Busy() const;
  void DoStep(const std::string& arg, bool& ok);

  void OnStart(bool scripted);
  void CheckNow();
  bool StartCheckOn() const { return startCheck_ == 1; }
  void SetStartCheck(bool on);
  bool Checking() const { return quiet_ && !quietReported_; }
  int64_t CheckedAt() const { return quiet_ ? listTime_ : 0; }
  std::vector<std::string> UpdatesFound();
  std::string StoreName() const { return SiteName(); }

 private:
  struct Job {
    enum class Kind { BlockList, List, Check, Picture, Cache } kind = Kind::List;
    bool force = false;
    bool cacheOnly = false;
    bool thunderstore = false;
    engine::modbrowse::ModEntry mod;
    std::string url;
  };
  struct Result {
    enum class Kind { BlockList, List, Check, Picture } kind = Kind::List;
    std::vector<engine::modbrowse::ModEntry> mods;
    engine::modbrowse::ModEntry mod;
    bool offline = false;
    bool thunderstore = false;
    int64_t listTime = 0;
    std::string error;
    std::string url;
    icon::Image image;
    engine::modbrowse::BlockList block;
  };
  void Worker();
  void Queue(Job job, bool front = false);
  Result DoList(bool force, bool cacheOnly, bool thunderstore);
  Result DoCheck(engine::modbrowse::ModEntry mod, bool cacheOnly);
  Result DoPicture(const std::string& url, bool thunderstore);
  Result DoBlockList(bool cacheOnly);
  bool Fetch(const std::string& url, std::string& out, std::string& error, uint64_t maxBytes, bool picture, bool thunderstore = false);
  std::filesystem::path Cache() const { return host_.stateFolder / "cache"; }

  struct Install {
    engine::modbrowse::ModEntry mod;
    engine::modbrowse::FileEntry file;
    std::filesystem::path work;
    bool staged = false;
    std::string id, version, name;
    std::filesystem::path stagedRoot, stagedFolder, existingFolder;
    std::string authorKey;
    std::vector<std::pair<std::string, std::filesystem::path>> roots;
    std::vector<std::string> users;
    std::vector<std::string> changes;
    std::string expectId, expectKey, expectGames;
    std::string note;
    bool makes = false;
  };
  void StartInstall(uint64_t modId, uint64_t fileId);
  void InstallThread();
  bool FinishModInstall(Install& in, std::string& message);
  void InstallDone(bool ok, const std::string& message, const std::string& detail, const std::string& localId);
  void LoadOrigins();
  void SaveChoices();

  void DrawAsk(const Ui& ui);
  void DrawToolbar(const Ui& ui);
  void DrawList(const Ui& ui);
  void DrawRow(const Ui& ui, engine::modbrowse::ModEntry& m, float width);
  void DrawDetails(const Ui& ui, engine::modbrowse::ModEntry& m);
  void DrawFiles(const Ui& ui, engine::modbrowse::ModEntry& m);
  void DrawPicture(const Ui& ui, const std::string& url, bool rated, bool revealed, ImVec2 size);
  void DrawKindChips(const Ui& ui, uint32_t kinds);
  void Disclaimer(const Ui& ui);
  void GoOnline(bool remember);
  void RequestPicture(const std::string& url);
  void AskReveal(uint64_t modId, bool openAfter);
  bool Revealed(const engine::modbrowse::ModEntry& m) const { return !m.rated || revealed_.count(m.id) != 0; }
  engine::modbrowse::ModEntry* Find(uint64_t id);
  engine::modbrowse::ModEntry* FindByKey(const std::string& key);
  bool Thunder() const { return thunderstore_; }
  std::string SiteName() const { return thunderstore_ ? std::string("Thunderstore") : host_.siteName; }
  std::string CommunityNow() const { return !block_.thunderstoreCommunity.empty() ? block_.thunderstoreCommunity : host_.thunderstoreCommunity; }
  void ChooseSource(bool thunderstore);
  std::string StatusOf(const engine::modbrowse::ModEntry& m, int& level, const engine::modbrowse::FileEntry** update);
  struct Standing {
    std::string text;
    int level = 0;
    const engine::modbrowse::FileEntry* update = nullptr;
    const engine::mods::ModFolder* local = nullptr;
    bool byOrigin = false;
    std::string installedVersion, storeVersion, needsPort;
  };
  Standing StandingOf(const engine::modbrowse::ModEntry& m);
  const engine::mods::ModFolder* MatchOf(const engine::modbrowse::ModEntry& m);
  engine::modbrowse::Installed InstalledOf(const engine::mods::ModFolder& f);
  void StartQuiet();
  void DrawStartQuestion(const Ui& ui);
  void SaveStartCheck();
  void Log(const std::string& text) const { if (host_.log) host_.log("mod browser: " + text); }
  void DropTextures();

  Host host_;
  std::thread thread_;
  mutable std::mutex mutex_;
  std::condition_variable wake_;
  std::deque<Job> jobs_;
  std::deque<Result> results_;
  std::atomic<bool> stop_{false};
  std::atomic<int> working_{0};
  int64_t lastApi_ = 0, lastPicture_ = 0;
  engine::modbrowse::BlockList blockWorker_;
  std::thread installThread_;
  std::atomic<bool> installBusy_{false}, installCancel_{false};
  std::atomic<uint64_t> installDone_{0}, installTotal_{0};
  std::atomic<int> installStep_{0};
  Install install_;
  bool installResultReady_ = false;
  bool installOk_ = false, installAsk_ = false;
  std::string installMessage_, installDetail_, installLocalId_;

  bool asked_ = false, always_ = false, online_ = false, started_ = false;
  bool cacheLoaded_ = false;
  bool forceNext_ = false;
  enum class State { Idle, Loading, Ready, Offline, NoSection, Failed } state_ = State::Idle;
  std::string stateText_;
  int64_t listTime_ = 0;
  std::vector<engine::modbrowse::ModEntry> mods_;
  std::set<uint64_t> checking_;
  engine::modbrowse::BlockList block_;
  uint64_t section_ = 0;
  bool thunderstore_ = true;
  std::vector<engine::modbrowse::Origin> origins_;
  std::string search_;
  int kind_ = 0, sort_ = 0;
  uint64_t open_ = 0;
  uint64_t lastOpened_ = 0;
  int picture_ = 0;
  std::set<uint64_t> revealed_;
  uint64_t askReveal_ = 0;
  bool revealOpens_ = false;
  bool focusList_ = false, focusDetails_ = false;
  bool wantTab_ = false;
  struct Pic {
    SDL_Texture* tex = nullptr;
    int w = 0, h = 0;
    bool asked = false, failed = false;
  };
  std::map<std::string, Pic> pics_;
  SDL_Renderer* picRenderer_ = nullptr;
  int picturesWaiting_ = 0;
  bool installOpen_ = false, installShown_ = false;
  std::string installTitle_;
  bool resultShown_ = false;
  std::string resultMessage_, resultDetail_;
  std::string resultFile_;
  std::string wrapped_;
  float wrappedWidth_ = -1;
  bool resultSized_ = false;
  bool resultOk_ = false;
  int scriptAnswer_ = 0;
  int startCheck_ = 0;
  bool askStart_ = false;
  bool startOpen_ = false;
  int startAnswer_ = 0;
  bool quiet_ = false;
  bool quietReported_ = false;
  std::map<std::string, std::string> storePackages_;
};

icon::Image DecodePicture(const std::string& bytes);
icon::Image Shrink(const icon::Image& in, int maxWidth);

}

#endif
