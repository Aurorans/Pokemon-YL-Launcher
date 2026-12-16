#include "xd_mod_looks.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>

#include "script_ext.h"
#include "xd_added_rows.h"

struct _GSmodel;
extern "C" {
void* peopleBiosGetPeopleWork(uint32_t group, uint32_t person);
void* peopleBiosGetModelPtr(void* work);
uint8_t fightIsFight(void);
uint16_t fightGetFightEncountDataId(void);
void* fightFloorGetValidFightSidePtr(void*, uint16_t);
void* fightSide_GetFightTrainerPtr(void*, uint16_t);
void* fightTrainer_GetSequencePtr(void*);
uint16_t fightTrainer_GetFightTrainerDataId(void*);
_GSmodel* Sequence_GetGSmodel(void*);
uint32_t PortVI_GetFlipCount(void);
}

namespace xd::puppet::legs { void SetAlsoHook(void (*hook)(_GSmodel*)); }

namespace xd::modlooks {
namespace {

struct JObj {
  void* classInfo;
  uint16_t refCount, refCountIndividual;
  JObj* next;
  JObj* parent;
  JObj* child;
  uint32_t flags;
  void* u;
};
struct Material { uint8_t ambient[4], diffuse[4], specular[4]; };
struct MObj { void* classInfo; uint32_t renderMode; void* tobj; Material* mat; };
struct DObj { void* classInfo; DObj* next; MObj* mobj; void* pobj; void* aobj; uint32_t flags; };
struct ModelHead { uint32_t flags; void* next; void* set; JObj* jobj; };
constexpr uint32_t kPtcl = 0x20, kSpline = 0x4000, kHidden = 1;
constexpr uint8_t kMark[3] = {13, 17, 29};

std::vector<Set> sSets;
uint32_t sLevelFrame = 0xFFFFFFFFu;
std::map<std::string, int> sLevel;
std::map<uint64_t, int> sLogged;

struct Piece { DObj* piece = nullptr; DObj* before = nullptr; int count = 0, beforeAt = -1; };

Piece MarkOf(JObj* j) {
  Piece out;
  if ((j->flags & (kPtcl | kSpline)) != 0 || j->u == nullptr) return out;
  DObj* d = static_cast<DObj*>(j->u);
  DObj* prior = nullptr;
  int count = 1;
  for (int n = 0; d->next != nullptr && n < 64; n++) prior = d, d = d->next, count++;
  if (d->mobj == nullptr || d->mobj->mat == nullptr) return out;
  const uint8_t* c = d->mobj->mat->specular;
  if (c[0] != kMark[0] || c[1] != kMark[1] || c[2] != kMark[2] || (c[3] != 41 && c[3] != 42 && (c[3] < 64 || c[3] > 126))) return out;
  out.piece = d;
  out.count = count;
  if (c[3] == 42) out.before = prior, out.beforeAt = count - 2;
  if (c[3] >= 64) {
    DObj* k = static_cast<DObj*>(j->u);
    for (int n = c[3] - 64; n > 0 && k != nullptr; n--) k = k->next;
    out.before = k != d ? k : nullptr;
    out.beforeAt = c[3] - 64;
  }
  return out;
}

Piece FindPiece(JObj* root) {
  JObj* stack[96];
  int top = 0, seen = 0;
  stack[top++] = root;
  while (top > 0 && seen++ < 512) {
    JObj* j = stack[--top];
    for (; j != nullptr && seen++ < 512; j = j->next) {
      const Piece p = MarkOf(j);
      if (p.piece != nullptr) return p;
      if (j->child != nullptr && top < 95) stack[top++] = j->child;
      if (j == root) break;
    }
  }
  return Piece{};
}

int LevelOf(const Set& s) {
  const uint32_t frame = PortVI_GetFlipCount();
  if (frame != sLevelFrame) { sLevel.clear(), sLevelFrame = frame; }
  const auto it = sLevel.find(s.mod);
  if (it != sLevel.end()) return it->second;
  int64_t out = 0;
  if (!xd::scriptext::CallStoryInt(s.mod, s.levelFn, out)) out = 0;
  sLevel[s.mod] = static_cast<int>(out);
  return static_cast<int>(out);
}

uint32_t TrainerId(const Trainer& t) {
  if (t.named.empty()) return t.trainer;
  for (const auto& r : xd::added::Rows()) {
    if (r.table != "story_trainers" || r.key != t.named) continue;
    return static_cast<uint32_t>(r.id);
  }
  return 0xFFFFFFFFu;
}

void Hook(_GSmodel* model) {
  if (sSets.empty() || model == nullptr) return;
  JObj* root = reinterpret_cast<ModelHead*>(model)->jobj;
  if (root == nullptr) return;
  const Piece p = FindPiece(root);
  if (p.piece == nullptr) return;
  int need = 0, level = 0;
  uint64_t who = 0;
  for (const Set& s : sSets) {
    for (const Person& q : s.people) {
      void* work = peopleBiosGetPeopleWork(q.group, q.person);
      if (work != nullptr && peopleBiosGetModelPtr(work) == model) { need = q.need, level = LevelOf(s), who = (1ull << 40) | (uint64_t(q.group) << 16) | q.person; break; }
    }
    if (who == 0 && fightIsFight() != 0) {
      void* side = fightFloorGetValidFightSidePtr(nullptr, 1);
      void* trainer = side != nullptr ? fightSide_GetFightTrainerPtr(side, 0) : nullptr;
      void* seq = trainer != nullptr ? fightTrainer_GetSequencePtr(trainer) : nullptr;
      if (seq != nullptr && Sequence_GetGSmodel(seq) == model) {
        const uint16_t id = fightTrainer_GetFightTrainerDataId(trainer), battle = fightGetFightEncountDataId();
        for (const Trainer& t : s.trainers) {
          if (TrainerId(t) == id && battle >= t.firstBattle && battle <= t.lastBattle) { need = t.need, level = LevelOf(s), who = (2ull << 40) | id; break; }
        }
      }
    }
    if (who != 0) break;
  }
  const bool on = who != 0 && need > 0 && level >= need;
  if (p.before != nullptr) {
    if (on) p.before->flags |= kHidden; else p.before->flags &= ~kHidden;
  }
  if (on) p.piece->flags &= ~kHidden; else p.piece->flags |= kHidden;
  if (who != 0) {
    const int sig = level * 8 + (on ? 1 : 0);
    const auto it = sLogged.find(who);
    if (it == sLogged.end() || it->second != sig) {
      if ((who >> 40) == 1) std::fprintf(stderr, "[looks] person %u/%u: level %d, needs %d: piece %s (%d draw objects, replaces %d)\n", unsigned((who >> 16) & 0xFFFFFF), unsigned(who & 0xFFFF), level, need, on ? "on" : "off", p.count, p.beforeAt);
      else std::fprintf(stderr, "[looks] trainer %u: level %d, needs %d: piece %s\n", unsigned(who & 0xFFFFFFFFu), level, need, on ? "on" : "off");
      sLogged[who] = sig;
    }
  }
}

}

std::string Register(const Set& set) {
  if (set.levelFn.empty()) return "level is the name of a story function that answers the current level";
  for (Set& s : sSets) {
    if (s.mod == set.mod) {
      s.levelFn = set.levelFn;
      s.people.insert(s.people.end(), set.people.begin(), set.people.end());
      s.trainers.insert(s.trainers.end(), set.trainers.begin(), set.trainers.end());
      return "";
    }
  }
  sSets.push_back(set);
  xd::puppet::legs::SetAlsoHook(&Hook);
  return "";
}

void Clear() {
  sSets.clear(), sLevel.clear(), sLogged.clear(), sLevelFrame = 0xFFFFFFFFu;
  xd::puppet::legs::SetAlsoHook(nullptr);
}

}
