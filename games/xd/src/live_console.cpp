#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <port_menu.h>
#ifdef _WIN32
#include <port_window_shot.h>
#endif
#include <aurora/time.hpp>

#include <SDL3/SDL_timer.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

extern "C" {
uint32_t PortVI_GetFlipCount(void);
uint32_t VIGetRetraceCount(void);
bool PortInput_LoadScript(const char* script);
uint32_t PortInput_ScriptNow(void);
void PortInput_StopRecording(void);
void PortLog_Flush(void);
bool PortXD_DevMenuRequest(const char* action);
bool PortXD_DevMenuBusy(void);
const char* PortXD_DevMenuStatus(void);
int PortXD_ProbeRead(const char* path, const char* type, uint32_t count, uint32_t* out, int max);
uint32_t GSflagGet(uint32_t id);
uint8_t fightIsFight(void);
extern void* floordata;
extern uint32_t* flag_data_number;
}

namespace {

#ifdef _WIN32
using Sock = SOCKET;
constexpr Sock kNoSock = INVALID_SOCKET;
void CloseSock(Sock s) { closesocket(s); }
#else
using Sock = int;
constexpr Sock kNoSock = -1;
void CloseSock(Sock s) { close(s); }
#endif
#ifdef MSG_NOSIGNAL
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif

struct Client {
  Sock sock = kNoSock;
  std::mutex sendLock;
  std::atomic<bool> open{true};
  void Send(const std::string& line) {
    if (!open) return;
    std::lock_guard<std::mutex> g(sendLock);
    const std::string text = line + "\n";
    size_t done = 0;
    while (done < text.size()) {
      const int n = send(sock, text.data() + done, static_cast<int>(text.size() - done), kSendFlags);
      if (n <= 0) {
        open = false;
        return;
      }
      done += static_cast<size_t>(n);
    }
  }
};

struct Request {
  std::shared_ptr<Client> client;
  std::string line;
};

struct Waiting {
  std::shared_ptr<Client> client;
  enum Kind { Frame, Paused } kind;
  uint32_t frame;
  std::string extra;
};

bool sOn = false;
Sock sListen = kNoSock;
std::mutex sQueueLock;
std::deque<Request> sQueue;
std::vector<Waiting> sWaiting;
bool sByFrames = false;
bool sPaused = false;
bool sWantPause = false;
bool sStepping = false;
uint32_t sStepTo = 0;
uint32_t sCommands = 0;

std::string Quote(const std::string& s) {
  std::string out = "\"";
  for (unsigned char c : s) {
    if (c == '"' || c == '\\') {
      out += '\\';
      out += static_cast<char>(c);
    } else if (c < 0x20) {
      char b[8];
      std::snprintf(b, sizeof b, "\\u%04x", c);
      out += b;
    } else {
      out += static_cast<char>(c);
    }
  }
  return out + "\"";
}
std::string Ok(const std::string& fields = "") {
  return "{\"ok\":true,\"frame\":" + std::to_string(PortVI_GetFlipCount()) + ",\"field\":" +
         std::to_string(VIGetRetraceCount()) + ",\"paused\":" + (sPaused ? "true" : "false") + fields + "}";
}
std::string Err(const std::string& why) {
  return "{\"ok\":false,\"error\":" + Quote(why) + ",\"frame\":" + std::to_string(PortVI_GetFlipCount()) + "}";
}
std::string Num(const char* key, long long v) { return std::string(",\"") + key + "\":" + std::to_string(v); }
std::string Float(const char* key, float v) {
  char b[64];
  std::snprintf(b, sizeof b, ",\"%s\":%.3f", key, static_cast<double>(v));
  return b;
}

std::vector<std::string> Words(const std::string& s) {
  std::vector<std::string> w;
  size_t i = 0;
  while (i < s.size()) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) i++;
    size_t j = i;
    while (j < s.size() && s[j] != ' ' && s[j] != '\t') j++;
    if (j > i) w.push_back(s.substr(i, j - i));
    i = j;
  }
  return w;
}
std::string Rest(const std::string& line, size_t words) {
  size_t i = 0;
  for (size_t k = 0; k < words; k++) {
    while (i < line.size() && line[i] == ' ') i++;
    while (i < line.size() && line[i] != ' ') i++;
  }
  while (i < line.size() && line[i] == ' ') i++;
  return line.substr(i);
}

bool Probe1(const char* path, const char* type, uint32_t* v) { return PortXD_ProbeRead(path, type, 1, v, 1) == 1; }

std::string State() {
  std::string f;
  uint32_t v = 0, floor = 0;
  if (!Probe1("_floorManager->m_stacks->m_stacks->m_floorID", "u32", &floor)) floor = 0;
  f += Num("floor", floor);
  int32_t head = -1;
  float pos[180];
  if (Probe1("HeroMove.logHead", "s32", &v)) head = static_cast<int32_t>(v);
  if (head >= 0 && head < 60 && PortXD_ProbeRead("HeroMove.leaderLog", "f32", 180, reinterpret_cast<uint32_t*>(pos), 180) == 180) {
    f += Float("x", pos[head * 3]) + Float("y", pos[head * 3 + 1]) + Float("z", pos[head * 3 + 2]);
  }
  if (floordata != nullptr && flag_data_number != nullptr && floor != 0) {
    f += Num("story", GSflagGet(0x3C4));
  }
  f += Num("battle", fightIsFight());
  if (Probe1("__hsd_rand_seed_default", "u32", &v)) f += Num("rng", v);
  if (Probe1("now_savedata_ptr->+0xA24", "u32", &v)) f += Num("money", v);
  uint32_t party[18];
  if (PortXD_ProbeRead("now_savedata_ptr->+0x170", "rec:Hx2Hx11Bx178", 6, party, 18) == 18) {
    std::string list;
    for (int i = 0; i < 6; i++) {
      if (party[i * 3] == 0) continue;
      list += std::string(list.empty() ? "" : ",") + "{\"species\":" + std::to_string(party[i * 3]) +
              ",\"hp\":" + std::to_string(party[i * 3 + 1]) + ",\"level\":" + std::to_string(party[i * 3 + 2]) + "}";
    }
    f += ",\"party\":[" + list + "]";
  }
  f += Num("dev_busy", PortXD_DevMenuBusy() ? 1 : 0);
  return f;
}

void Process();

void AnswerPaused() {
  for (auto it = sWaiting.begin(); it != sWaiting.end();) {
    if (it->kind == Waiting::Paused) {
      it->client->Send(Ok(it->extra));
      it = sWaiting.erase(it);
    } else {
      ++it;
    }
  }
}

void PageOpen(void*) {
  sPaused = true;
  sWantPause = false;
  sStepping = false;
  std::fprintf(stderr, "[ctl] paused at game frame %u\n", PortVI_GetFlipCount());
  AnswerPaused();
}
bool PageFrame(void*, const PortMenuInput*) {
  Process();
  if (!sPaused) return false;
  SDL_Delay(10);
  return true;
}
void PageClose(void*) {
  sPaused = false;
  std::fprintf(stderr, "[ctl] the game carries on at game frame %u\n", PortVI_GetFlipCount());
}
const PortMenuPage kPausePage{"ctl", PageOpen, PageFrame, PageClose, nullptr, nullptr, true};

void Run(const Request& r) {
  const std::vector<std::string> w = Words(r.line);
  if (w.empty()) return;
  const std::string& c = w[0];
  auto answer = [&](const std::string& s) { r.client->Send(s); };
  sCommands++;
  if (c == "hello") {
    answer(Ok(std::string(",\"clock\":") + (sByFrames ? "\"frames\"" : "\"fields\"") + Num("script_now", PortInput_ScriptNow())));
  } else if (c == "state") {
    answer(Ok(State()));
  } else if (c == "probe") {
    if (w.size() < 3) return answer(Err("probe <path> <type> [count]"));
    const uint32_t count = w.size() > 3 ? static_cast<uint32_t>(std::strtoul(w[3].c_str(), nullptr, 10)) : 1;
    std::vector<uint32_t> values(4096);
    const int n = PortXD_ProbeRead(w[1].c_str(), w[2].c_str(), count, values.data(), static_cast<int>(values.size()));
    if (n < 0) return answer(Err("not readable now (unknown name, or a null pointer on the way): " + w[1]));
    std::string list;
    for (int i = 0; i < n; i++) list += (i ? "," : "") + std::to_string(values[i]);
    answer(Ok(",\"values\":[" + list + "]"));
  } else if (c == "flag") {
    if (w.size() < 2) return answer(Err("flag <id>"));
    if (floordata == nullptr || flag_data_number == nullptr) return answer(Err("no flags loaded yet (title screen)"));
    const uint32_t id = static_cast<uint32_t>(std::strtoul(w[1].c_str(), nullptr, 0));
    answer(Ok(Num("id", id) + Num("value", GSflagGet(id))));
  } else if (c == "press") {
    if (w.size() < 2) return answer(Err("press <buttons> [held]"));
    const uint32_t held = w.size() > 2 ? static_cast<uint32_t>(std::strtoul(w[2].c_str(), nullptr, 10)) : 10;
    const uint32_t at = PortInput_ScriptNow() + 1;
    const std::string step = std::to_string(at) + ":" + w[1] + ":" + std::to_string(held == 0 ? 1 : held);
    if (w[1] == "exit" || !PortInput_LoadScript(step.c_str())) return answer(Err("not a press: " + w[1]));
    answer(Ok(Num("at", at) + Num("until", at + (held == 0 ? 1 : held)) + ",\"clock\":" + (sByFrames ? "\"frames\"" : "\"fields\"")));
  } else if (c == "dev") {
    const std::string action = Rest(r.line, 1);
    if (action.empty()) return answer(Err("dev <action> (as XD_DEV_ACTIONS: warp 0x64 0, story 5, kit, battle 221...)"));
    if (!PortXD_DevMenuRequest(action.c_str())) return answer(Err("the developer menu is off in this run (start it with XD_DEV_MENU=1, not the Original preset)"));
    answer(Ok(",\"action\":" + Quote(action)));
  } else if (c == "devstatus") {
    answer(Ok(Num("busy", PortXD_DevMenuBusy() ? 1 : 0) + ",\"status\":" + Quote(PortXD_DevMenuStatus())));
  } else if (c == "screenshot") {
    const std::string path = Rest(r.line, 1);
    if (path.empty()) return answer(Err("screenshot <file.png>"));
#ifdef _WIN32
    const float speed = aurora::time::scale();
    aurora::time::set_scale(0.0f);
    if (!sPaused) SDL_Delay(150);
    std::wstring wide(static_cast<size_t>(MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0)), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wide.data(), static_cast<int>(wide.size()));
    const bool saved = PortShot_SaveWindow(wide.c_str());
    aurora::time::set_scale(speed);
    if (!saved) return answer(Err("could not save the picture: " + path));
    answer(Ok(",\"path\":" + Quote(path)));
#else
    answer(Err("screenshot: not on this system yet (Windows only)"));
#endif
  } else if (c == "pause") {
    if (sPaused) return answer(Ok());
    sStepping = false;
    sWantPause = true;
    sWaiting.push_back({r.client, Waiting::Paused, 0, ""});
  } else if (c == "resume") {
    sStepping = false;
    sWantPause = false;
    sPaused = false;
    for (auto it = sWaiting.begin(); it != sWaiting.end();) {
      if (it->kind == Waiting::Paused) {
        it->client->Send(Err("resumed before the pause came"));
        it = sWaiting.erase(it);
      } else {
        ++it;
      }
    }
    answer(Ok(",\"resumed\":true"));
  } else if (c == "step") {
    const uint32_t n = w.size() > 1 ? static_cast<uint32_t>(std::strtoul(w[1].c_str(), nullptr, 10)) : 1;
    if (n == 0) return answer(Err("step <n>: n game frames, 1 or more"));
    const uint32_t from = PortVI_GetFlipCount();
    sStepTo = from + n;
    sStepping = true;
    sWantPause = false;
    sPaused = false;
    sWaiting.push_back({r.client, Waiting::Paused, 0, Num("from", from)});
  } else if (c == "wait" || c == "waitframe") {
    if (w.size() < 2) return answer(Err(c + " <n>"));
    const uint32_t n = static_cast<uint32_t>(std::strtoul(w[1].c_str(), nullptr, 10));
    const uint32_t to = c == "wait" ? PortVI_GetFlipCount() + n : n;
    if (PortVI_GetFlipCount() >= to) return answer(Ok());
    if (sPaused) return answer(Err("the game is paused: resume or step first"));
    sWaiting.push_back({r.client, Waiting::Frame, to, ""});
  } else if (c == "quit") {
    answer(Ok(",\"quit\":true"));
    std::fprintf(stderr, "[ctl] quit at game frame %u\n", PortVI_GetFlipCount());
    PortInput_StopRecording();
    std::fflush(stdout);
    std::fflush(stderr);
    PortLog_Flush();
    std::_Exit(0);
  } else {
    answer(Err("unknown command '" + c + "' (hello state probe flag press dev devstatus screenshot pause resume step wait waitframe quit)"));
  }
}

void Process() {
  std::deque<Request> todo;
  {
    std::lock_guard<std::mutex> g(sQueueLock);
    todo.swap(sQueue);
  }
  for (const Request& r : todo) Run(r);
  const uint32_t frame = PortVI_GetFlipCount();
  for (auto it = sWaiting.begin(); it != sWaiting.end();) {
    if (!it->client->open) {
      it = sWaiting.erase(it);
    } else if (it->kind == Waiting::Frame && frame >= it->frame) {
      it->client->Send(Ok(it->extra));
      it = sWaiting.erase(it);
    } else {
      ++it;
    }
  }
}

void ReadClient(std::shared_ptr<Client> client) {
  std::string buffer;
  char chunk[4096];
  for (;;) {
    const int n = recv(client->sock, chunk, sizeof chunk, 0);
    if (n <= 0) break;
    buffer.append(chunk, static_cast<size_t>(n));
    size_t nl;
    while ((nl = buffer.find('\n')) != std::string::npos) {
      std::string line = buffer.substr(0, nl);
      buffer.erase(0, nl + 1);
      if (!line.empty() && line.back() == '\r') line.pop_back();
      if (line.empty()) continue;
      std::lock_guard<std::mutex> g(sQueueLock);
      sQueue.push_back({client, line});
    }
  }
  client->open = false;
  CloseSock(client->sock);
}

void Listen() {
  for (;;) {
    const Sock s = accept(sListen, nullptr, nullptr);
    if (s == kNoSock) continue;
    auto client = std::make_shared<Client>();
    client->sock = s;
    std::thread(ReadClient, client).detach();
  }
}

bool Set(const char* name) {
  const char* v = std::getenv(name);
  return v != nullptr && v[0] != '\0';
}

}

extern "C" {

bool PortXD_CtlInit(void) {
  const char* v = std::getenv("XD_CTL");
  if (v == nullptr || v[0] == '\0') return false;
  if (!Set("XD_CARD_DIR") || !Set("XD_SETTINGS_DIR")) {
    std::fprintf(stderr, "[ctl] XD_CTL is set but the run has no card / settings folder of its own (XD_CARD_DIR, "
                         "XD_SETTINGS_DIR): the console stays closed (it never drives a game on a player's saves)\n");
    return false;
  }
  const long port = std::strtol(v, nullptr, 10);
  if (port <= 0 || port > 65535) {
    std::fprintf(stderr, "[ctl] XD_CTL=%s: not a port number (1..65535); the console stays closed\n", v);
    return false;
  }
#ifdef _WIN32
  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    std::fprintf(stderr, "[ctl] no network library (WSAStartup); the console stays closed\n");
    return false;
  }
#endif
  sListen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(static_cast<uint16_t>(port));
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (sListen == kNoSock || bind(sListen, reinterpret_cast<sockaddr*>(&addr), sizeof addr) != 0 || listen(sListen, 4) != 0) {
    std::fprintf(stderr, "[ctl] can't listen on 127.0.0.1:%ld (in use?); the console stays closed\n", port);
    if (sListen != kNoSock) CloseSock(sListen);
    sListen = kNoSock;
    return false;
  }
  const char* clock = std::getenv("XD_INPUT_CLOCK");
  sByFrames = clock != nullptr && std::strcmp(clock, "frames") == 0;
  sOn = true;
  std::thread(Listen).detach();
  std::fprintf(stderr, "[ctl] live test console on 127.0.0.1:%ld (presses count %s; docs/LIVE_CONSOLE.md)\n", port,
               sByFrames ? "game frames" : "video fields");
  return true;
}

void PortXD_CtlFrame(void) {
  if (!sOn) return;
  Process();
  if (sStepping && PortVI_GetFlipCount() >= sStepTo) {
    sStepping = false;
    sWantPause = true;
  }
  if (sWantPause && !sPaused && !PortMenu_Active()) {
    PortMenu_Open(&kPausePage);
  }
}

}
