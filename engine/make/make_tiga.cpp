#include "make_tools.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "gs_formats.h"

namespace engine::make {

namespace {

using Bytes = std::vector<uint8_t>;

struct Fail {
  std::string message;
  int code;
};

uint32_t be32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }
uint16_t be16(const uint8_t* p) { return uint16_t((p[0] << 8) | p[1]); }
void put32(Bytes& b, uint32_t v) {
  b.push_back(uint8_t(v >> 24));
  b.push_back(uint8_t(v >> 16));
  b.push_back(uint8_t(v >> 8));
  b.push_back(uint8_t(v));
}
void set16(Bytes& b, size_t at, uint16_t v) {
  b[at] = uint8_t(v >> 8);
  b[at + 1] = uint8_t(v);
}

struct Op {
  enum class Kind { Raw, Plain, Jump, Call, Str, Vec } kind = Kind::Plain;
  uint32_t word = 0;
  bool hasImm = false;
  uint32_t imm = 0;
  int target = -1;
  std::string str;
  std::array<uint32_t, 3> vec{};
  int id = -1;
};

struct Item {
  bool func = false;
  std::string name;
  Op op;
};

struct Array {
  int32_t size;
  uint32_t iter;
  uint8_t flag, r9;
  uint16_t idx;
  uint32_t rc;
  std::vector<std::array<uint32_t, 2>> elems;
};

struct Script {
  uint32_t ftblId = 0;
  std::vector<std::array<uint32_t, 2>> gvars;
  std::vector<std::array<uint32_t, 2>> people;
  std::vector<Array> arrays;
  std::vector<Item> items;
  int nextId = 0;

  Op Make(Op op) {
    op.id = nextId++;
    return op;
  }
};

constexpr std::array<uint8_t, 4> kImmTypes{0, 1, 2, 0x35};
bool IsImmType(uint8_t a) { return std::find(kImmTypes.begin(), kImmTypes.end(), a) != kImmTypes.end(); }
bool IsExpr(uint8_t a) {
  return (a >= 0x10 && a <= 0x19) || (a >= 0x20 && a <= 0x27) || (a >= 0x30 && a <= 0x35);
}

struct Chunk {
  uint32_t count, u14, id;
  const uint8_t* data;
  size_t size;
};

Script Parse(const Bytes& b) {
  if (b.size() < 16 || std::memcmp(b.data(), "TCOD", 4) != 0) throw Fail{"The script is not a TCOD script.", 1};
  const uint32_t size = be32(&b[4]);
  if (size != b.size()) throw Fail{"The script has the wrong size.", 1};
  std::map<std::string, Chunk> ch;
  for (size_t p = 16; p < size;) {
    if (p + 0x20 > size) throw Fail{"A chunk of the script runs past its end.", 1};
    const uint32_t sz = be32(&b[p + 4]);
    if (sz < 0x20 || p + sz > size || be32(&b[p + 8]) || be32(&b[p + 12]) || be32(&b[p + 0x1C])) throw Fail{"A chunk of the script is damaged.", 1};
    ch[std::string(reinterpret_cast<const char*>(&b[p]), 4)] = {be32(&b[p + 0x10]), be32(&b[p + 0x14]), be32(&b[p + 0x18]), &b[p + 0x20], sz - 0x20};
    p += sz;
  }
  for (const char* t : {"FTBL", "HEAD", "CODE", "GVAR", "STRG", "VECT", "GIRI", "ARRY"}) {
    if (!ch.count(t)) throw Fail{std::string("The script has no ") + t + " chunk.", 1};
  }
  Script s;
  s.ftblId = ch["FTBL"].id;
  const Chunk& g = ch["GVAR"];
  for (uint32_t i = 0; i < g.count; i++) s.gvars.push_back({be32(g.data + i * 8), be32(g.data + i * 8 + 4)});
  const Chunk& pp = ch["GIRI"];
  for (uint32_t i = 0; i < pp.count; i++) s.people.push_back({be32(pp.data + i * 8), be32(pp.data + i * 8 + 4)});
  const Chunk& ar = ch["ARRY"];
  for (uint32_t k = 0; k < ar.count; k++) {
    const uint8_t* o = ar.data + be32(ar.data + 4 * k) - 0x10;
    Array a;
    a.size = int32_t(be32(o));
    a.iter = be32(o + 4);
    a.flag = o[8];
    a.r9 = o[9];
    a.idx = be16(o + 10);
    a.rc = be32(o + 12);
    for (int32_t e = 0; e < a.size; e++) a.elems.push_back({be32(o + 16 + 8 * e), be32(o + 20 + 8 * e)});
    s.arrays.push_back(std::move(a));
  }
  const Chunk& ft = ch["FTBL"];
  std::map<uint32_t, std::string> fstart;
  for (uint32_t i = 0; i < ft.count; i++) {
    const uint32_t idx = be32(ft.data + i * 8), off = be32(ft.data + i * 8 + 4) - 0x20;
    fstart[idx] = std::string(reinterpret_cast<const char*>(ft.data + off));
  }
  const Chunk& code = ch["CODE"];
  const uint32_t nwords = code.u14;
  std::vector<uint32_t> words(nwords);
  for (uint32_t i = 0; i < nwords; i++) words[i] = be32(code.data + i * 4);
  std::map<uint32_t, std::string> strs;
  {
    const Chunk& st = ch["STRG"];
    size_t p = 0;
    for (uint32_t i = 0; i < st.count; i++) {
      const size_t e = std::find(st.data + p, st.data + st.size, 0) - st.data;
      strs[uint32_t(p)] = std::string(reinterpret_cast<const char*>(st.data + p), e - p);
      p = e + 1;
    }
  }
  const Chunk& vect = ch["VECT"];
  std::vector<uint32_t> starts;
  for (uint32_t i = 0; i < nwords;) {
    starts.push_back(i);
    const uint8_t op = uint8_t(words[i] >> 24), a = uint8_t(words[i] >> 16);
    i += (op == 2 && IsImmType(a)) ? 2 : 1;
  }
  const std::set<uint32_t> startset(starts.begin(), starts.end());
  if (!starts.empty() && starts[0] == 0 && !fstart.count(0)) throw Fail{"The script has code before its first function.", 1};
  std::map<uint32_t, int> idOfStart;
  std::vector<std::pair<size_t, uint32_t>> fix;
  for (uint32_t i : starts) {
    if (fstart.count(i)) {
      Item f;
      f.func = true;
      f.name = fstart[i];
      s.items.push_back(f);
    }
    const uint32_t w = words[i];
    const uint8_t op = uint8_t(w >> 24), a = uint8_t(w >> 16);
    const uint16_t bb = uint16_t(w);
    Op o;
    o.word = w;
    bool ok = true;
    switch (op) {
    case 0: ok = a == 0 && bb == 0; break;
    case 1: ok = IsExpr(a) && bb == 0; break;
    case 2:
      if (IsImmType(a)) {
        ok = bb == 0;
        o.hasImm = true;
        o.imm = words[i + 1];
      } else if (a == 3) {
        ok = strs.count(bb) != 0;
        if (ok) o.kind = Op::Kind::Str, o.str = strs[bb];
      } else if (a == 4) {
        ok = bb < vect.count;
        if (ok) o.kind = Op::Kind::Vec, o.vec = {be32(vect.data + bb * 12), be32(vect.data + bb * 12 + 4), be32(vect.data + bb * 12 + 8)};
      }
      break;
    case 3: case 4: case 0x11: ok = (a >> 4) == 0; break;
    case 5: break;
    case 6: case 13: case 14: ok = bb == 0; break;
    case 7: case 10: case 11: case 12:
      ok = startset.count((uint32_t(a) << 16) + bb) != 0;
      if (ok) o.kind = op == 7 ? Op::Kind::Call : Op::Kind::Jump;
      break;
    case 8: case 15: ok = a == 0 && bb == 0; break;
    case 9: break;
    case 16: ok = a == 0; break;
    default: ok = false;
    }
    if (!ok) {
      const int n = (op == 2 && IsImmType(a)) ? 2 : 1;
      for (int k = 0; k < n; k++) {
        Item it;
        it.op.kind = Op::Kind::Raw;
        it.op.word = words[i + k];
        it.op = s.Make(it.op);
        if (k == 0) idOfStart[i] = it.op.id;
        s.items.push_back(it);
      }
      continue;
    }
    Item it;
    it.op = s.Make(o);
    idOfStart[i] = it.op.id;
    if (o.kind == Op::Kind::Jump || o.kind == Op::Kind::Call) fix.push_back({s.items.size(), (uint32_t(a) << 16) + bb});
    s.items.push_back(it);
  }
  for (auto& [item, t] : fix) s.items[item].op.target = idOfStart.at(t);
  return s;
}

void Pad16(Bytes& b) {
  while (b.size() % 16) b.push_back(0);
}
void PutChunk(Bytes& out, const char* tag, uint32_t count, uint32_t u14, uint32_t cid, Bytes data) {
  Pad16(data);
  out.insert(out.end(), tag, tag + 4);
  put32(out, uint32_t(0x20 + data.size()));
  put32(out, 0);
  put32(out, 0);
  put32(out, count);
  put32(out, u14);
  put32(out, cid);
  put32(out, 0);
  out.insert(out.end(), data.begin(), data.end());
}

Bytes Build(const Script& s) {
  std::vector<std::pair<std::string, uint32_t>> funcs;
  std::map<int, uint32_t> pcOf;
  uint32_t pc = 0;
  for (const Item& it : s.items) {
    if (it.func) {
      for (auto& f : funcs)
        if (f.first == it.name) throw Fail{"Two functions are called " + it.name + ".", 1};
      funcs.push_back({it.name, pc});
      continue;
    }
    pcOf[it.op.id] = pc;
    pc += (it.op.kind == Op::Kind::Plain && it.op.hasImm) ? 2 : 1;
  }
  const uint32_t nwords = pc;
  if (nwords && (funcs.empty() || funcs[0].second != 0)) throw Fail{"The changed script has code before its first function.", 1};
  Bytes code, strs;
  std::map<std::string, uint32_t> strmap;
  std::vector<std::array<uint32_t, 3>> vecs;
  for (const Item& it : s.items) {
    if (it.func) continue;
    const Op& o = it.op;
    switch (o.kind) {
    case Op::Kind::Raw: put32(code, o.word); break;
    case Op::Kind::Plain:
      put32(code, o.word);
      if (o.hasImm) put32(code, o.imm);
      break;
    case Op::Kind::Jump:
    case Op::Kind::Call: {
      const uint32_t t = pcOf.at(o.target);
      put32(code, (o.word & 0xFF000000u) | ((t >> 16 & 0xFF) << 16) | (t & 0xFFFF));
      break;
    }
    case Op::Kind::Str: {
      auto f = strmap.find(o.str);
      if (f == strmap.end()) {
        f = strmap.emplace(o.str, uint32_t(strs.size())).first;
        strs.insert(strs.end(), o.str.begin(), o.str.end());
        strs.push_back(0);
      }
      put32(code, 0x02030000u | (f->second & 0xFFFF));
      break;
    }
    case Op::Kind::Vec: {
      size_t k = std::find(vecs.begin(), vecs.end(), o.vec) - vecs.begin();
      if (k == vecs.size()) vecs.push_back(o.vec);
      put32(code, 0x02040000u | (uint32_t(k) & 0xFFFF));
      break;
    }
    }
  }
  Bytes ft, names;
  const uint32_t first = uint32_t(0x20 + 8 * funcs.size());
  for (auto& [nm, idx] : funcs) {
    put32(ft, idx);
    put32(ft, first + uint32_t(names.size()));
    names.insert(names.end(), nm.begin(), nm.end());
    names.push_back(0);
  }
  ft.insert(ft.end(), names.begin(), names.end());
  Bytes head;
  for (auto& f : funcs) put32(head, f.second);
  put32(head, 0);
  Bytes gv, giri, vect, arry;
  for (auto& g : s.gvars) put32(gv, g[0]), put32(gv, g[1]);
  for (auto& v : vecs) put32(vect, v[0]), put32(vect, v[1]), put32(vect, v[2]);
  for (auto& p : s.people) put32(giri, p[0]), put32(giri, p[1]);
  if (s.arrays.empty()) {
    put32(arry, 0x10);
    arry.resize(16, 0);
  } else {
    const uint32_t off = uint32_t(0x10 + 4 * s.arrays.size());
    Bytes body;
    for (const Array& a : s.arrays) {
      put32(arry, off + uint32_t(body.size()));
      put32(body, uint32_t(int32_t(a.elems.size())));
      put32(body, a.iter);
      body.push_back(a.flag);
      body.push_back(a.r9);
      body.push_back(uint8_t(a.idx >> 8));
      body.push_back(uint8_t(a.idx));
      put32(body, a.rc);
      for (auto& e : a.elems) put32(body, e[0]), put32(body, e[1]);
    }
    arry.insert(arry.end(), body.begin(), body.end());
  }
  Bytes all;
  PutChunk(all, "FTBL", uint32_t(funcs.size()), first, s.ftblId, ft);
  PutChunk(all, "HEAD", uint32_t(funcs.size()), 0, 0, head);
  PutChunk(all, "CODE", uint32_t(funcs.size()), nwords, 0, code);
  PutChunk(all, "GVAR", uint32_t(s.gvars.size()), 8, 0, gv);
  PutChunk(all, "STRG", uint32_t(strmap.size()), 0, 0, strs);
  PutChunk(all, "VECT", uint32_t(vecs.size()), 12, 0, vect);
  PutChunk(all, "GIRI", uint32_t(s.people.size()), 0, 0, giri);
  PutChunk(all, "ARRY", uint32_t(s.arrays.size()), 0, 0, arry);
  Bytes out{'T', 'C', 'O', 'D'};
  put32(out, uint32_t(16 + all.size()));
  put32(out, 0);
  put32(out, 0);
  out.insert(out.end(), all.begin(), all.end());
  return out;
}

uint32_t Word(uint8_t op, uint8_t a, uint16_t b) { return (uint32_t(op) << 24) | (uint32_t(a) << 16) | b; }
enum Scope : uint8_t { kArg = 1, kReg = 2, kPreset = 3 };
constexpr uint8_t kPeople = 35, kFloor = 38, kHero = 43;
constexpr uint16_t kSpeakStart49 = 73, kSetTalkDistance = 98, kLink16 = 22, kMoveInitEvent = 18, kMoveMain = 17, kLuaCall = 0x100;
constexpr uint8_t kExprEq = 0x30;

struct Code {
  Script& s;
  std::vector<Item> items;
  std::map<std::string, int> labels;
  std::vector<std::pair<size_t, std::string>> pending;
  std::vector<std::string> openLabels;

  Op& Add(Op o) {
    Item it;
    it.op = s.Make(o);
    for (const std::string& l : openLabels) labels[l] = it.op.id;
    openLabels.clear();
    items.push_back(it);
    return items.back().op;
  }
  void Plain(uint32_t w) {
    Op o;
    o.word = w;
    Add(o);
  }
  void PushInt(uint32_t v) {
    Op o;
    o.word = Word(2, 1, 0);
    o.hasImm = true;
    o.imm = v;
    Add(o);
  }
  void PushStr(const std::string& t) {
    Op o;
    o.kind = Op::Kind::Str;
    o.word = Word(2, 3, 0);
    o.str = t;
    Add(o);
  }
  void Load(uint8_t scope, int16_t i) { Plain(Word(3, scope, uint16_t(i))); }
  void LoadRef(uint8_t scope, int16_t i) { Plain(Word(0x11, scope, uint16_t(i))); }
  void Method(uint8_t c, uint16_t m) { Plain(Word(9, c, m)); }
  void Pop(uint8_t n) { Plain(Word(6, n, 0)); }
  void Reserve0() { Plain(Word(13, 0, 0)); }
  void ClearTop0() { Plain(Word(14, 0, 0)); }
  void Return() { Plain(Word(8, 0, 0)); }
  void Expr(uint8_t e) { Plain(Word(1, e, 0)); }
  void Jump(uint8_t op, const std::string& label) {
    Op o;
    o.kind = Op::Kind::Jump;
    o.word = Word(op, 0, 0);
    Add(o);
    pending.push_back({items.size() - 1, label});
  }
  void Jz(const std::string& l) { Jump(11, l); }
  void Jmp(const std::string& l) { Jump(12, l); }
  void Label(const std::string& l) { openLabels.push_back(l); }
  void Func(const std::string& name) {
    Item f;
    f.func = true;
    f.name = name;
    items.push_back(f);
  }
  void Lua(const std::string& name, uint32_t a = 0, uint32_t b = 0, uint32_t c = 0) {
    PushInt(c);
    PushInt(b);
    PushInt(a);
    PushStr(name);
    Method(0, kLuaCall);
    Pop(4);
  }
  void Warp(int entrance, const std::string& room) {
    PushInt(uint32_t(entrance));
    PushInt(Tiga_FloorPlaceholder(room.c_str()));
    LoadRef(kPreset, 38);
    Method(kFloor, kLink16);
    Pop(3);
  }
  void WarpOn(uint32_t answerIs, const std::string& room, int entrance, const std::string& label, const std::string& done) {
    Load(kReg, 0);
    PushInt(answerIs);
    Expr(kExprEq);
    Jz(label);
    Warp(entrance, room);
    Jmp(done);
    Label(label);
  }
  std::vector<Item> Finish(int nextId = -1) {
    if (!openLabels.empty() && nextId < 0) throw Fail{"A label of the new code has no instruction after it: " + openLabels[0] + " (" + std::to_string(nextId) + ").", 1};
    for (const std::string& l : openLabels) labels[l] = nextId;
    for (auto& [item, l] : pending) items[item].op.target = labels.at(l);
    return std::move(items);
  }
};

std::set<int> LabelledIds(const Script& s) {
  std::set<int> funcFirst, out;
  for (size_t i = 0; i + 1 < s.items.size(); i++) {
    if (s.items[i].func && !s.items[i + 1].func) funcFirst.insert(s.items[i + 1].op.id);
  }
  for (const Item& it : s.items) {
    if (it.func) continue;
    if (it.op.kind == Op::Kind::Jump) out.insert(it.op.target);
    if (it.op.kind == Op::Kind::Call && !funcFirst.count(it.op.target)) out.insert(it.op.target);
  }
  return out;
}

struct Plan {
  std::vector<std::pair<std::string, std::string>> texts;
  std::vector<std::string> persons;
  std::vector<std::string> reach, funcs, heroLoop, heroHead, afterMove, replace;
};

Plan ParsePlan(const std::string& text) {
  const std::string name = "the plan";
  std::istringstream in(text);
  Plan p;
  std::vector<std::string>* sect = nullptr;
  std::string line;
  bool first = true;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) continue;
    if (first) {
      first = false;
      if (line != "plan 1") throw Fail{name + " is not the format this tool reads.", 1};
      continue;
    }
    if (line == "reach") sect = &p.reach;
    else if (line == "funcs") sect = &p.funcs;
    else if (line == "hero_loop") sect = &p.heroLoop;
    else if (line == "hero_head") sect = &p.heroHead;
    else if (line == "after_move") sect = &p.afterMove;
    else if (line == "replace") sect = &p.replace;
    else if (line == "end") break;
    else if (sect != nullptr) sect->push_back(line);
    else if (line.compare(0, 5, "text ") == 0) {
      const size_t sp = line.find(' ', 5);
      if (sp == std::string::npos) throw Fail{"A text line of " + name + " has no words.", 1};
      p.texts.push_back({line.substr(5, sp - 5), line.substr(sp + 1)});
    } else if (line.compare(0, 7, "person ") == 0)
      p.persons.push_back(line.substr(7));
    else
      throw Fail{"Unexpected line in " + name + ": " + line, 1};
  }
  if (first) throw Fail{name + " is empty.", 1};
  return p;
}

std::vector<std::string> Split(const std::string& l) {
  std::vector<std::string> out;
  size_t i = 0;
  while (i < l.size()) {
    const size_t j = l.find(' ', i);
    out.push_back(l.substr(i, j == std::string::npos ? std::string::npos : j - i));
    if (j == std::string::npos) break;
    i = j + 1;
  }
  return out;
}

std::vector<std::pair<int, std::string>> gCallNames;
uint32_t gTextBase = 900000;

void Emit(Code& c, const std::vector<std::string>& lines, int own, const std::map<std::string, uint32_t>& textNo) {
  for (const std::string& line : lines) {
    const std::vector<std::string> t = Split(line);
    const std::string& w = t[0];
    auto num = [&](size_t i) { return uint32_t(std::stoll(t.at(i))); };
    if (w.back() == ':') c.Label(w.substr(0, w.size() - 1));
    else if (w == "func") c.Func(t.at(1));
    else if (w == "push.int") {
      if (t.at(1)[0] == '@') {
        const auto it = textNo.find(t[1].substr(1));
        if (it == textNo.end()) throw Fail{"A plan names the text " + t[1] + ", which it does not hold.", 1};
        c.PushInt(gTextBase + it->second);
      } else
        c.PushInt(num(1));
    } else if (w == "push.float") {
      Op o;
      o.word = Word(2, 2, 0);
      o.hasImm = true;
      o.imm = num(1);
      c.Add(o);
    } else if (w == "push.str")
      c.PushStr(line.substr(9));
    else if (w == "load" || w == "loadref") {
      const int idx = t.at(2).compare(0, 2, "P+") == 0 ? 128 + own + std::stoi(t[2].substr(2)) : std::stoi(t[2]);
      if (w == "load") c.Load(uint8_t(num(1)), int16_t(idx));
      else c.LoadRef(uint8_t(num(1)), int16_t(idx));
    } else if (w == "method") c.Method(uint8_t(num(1)), uint16_t(num(2)));
    else if (w == "pop") c.Pop(uint8_t(num(1)));
    else if (w == "reserve") c.Plain(Word(13, uint8_t(num(1)), 0));
    else if (w == "cleartop") c.Plain(Word(14, uint8_t(num(1)), 0));
    else if (w == "return") c.Return();
    else if (w == "expr") c.Expr(uint8_t(num(1)));
    else if (w == "store") {
      const int idx = t.at(2).compare(0, 2, "P+") == 0 ? 128 + own + std::stoi(t[2].substr(2)) : std::stoi(t[2]);
      c.Plain(Word(4, uint8_t(num(1)), uint16_t(int16_t(idx))));
    } else if (w == "jnz") c.Jump(10, t.at(1));
    else if (w == "jz") c.Jz(t.at(1));
    else if (w == "jmp") c.Jmp(t.at(1));
    else if (w == "call") {
      Op o;
      o.kind = Op::Kind::Call;
      o.word = Word(7, 0, 0);
      gCallNames.push_back({c.Add(o).id, t.at(1)});
    } else if (w == "floor") c.PushInt(Tiga_FloorPlaceholder(t.at(1).c_str()));
    else throw Fail{"Unknown instruction in a plan: " + line, 1};
  }
}

const char* const kRoomNames[] = {"tower_lobby", "tower_wait", "tower_floor"};

Bytes MakeRoom(const Script& house, const Plan& plan) {
  Script s = house;
  const int own = int(s.people.size());
  std::map<std::string, uint32_t> textNo;
  for (size_t i = 0; i < plan.texts.size(); i++) textNo[plan.texts[i].first] = uint32_t(i);
  for (const std::string& p : plan.persons) s.people.push_back({TIGA_THIS_ROOM, Tiga_PersonPlaceholder(p.c_str())});
  gCallNames.clear();
  std::vector<Item> reach, added, loop, head, move;
  {
    Code c{s};
    Emit(c, plan.funcs, own, textNo);
    added = c.Finish();
  }
  const std::set<int> labelled = LabelledIds(s);
  size_t pre = SIZE_MAX, hero = SIZE_MAX;
  for (size_t i = 0; i + 1 < s.items.size(); i++) {
    if (s.items[i].func && s.items[i].name == "preprocess") pre = i;
    if (s.items[i].func && s.items[i].name == "hero_main") hero = i;
  }
  if (!plan.reach.empty()) {
  if (pre == SIZE_MAX || s.items[pre + 1].func || s.items[pre + 1].op.kind != Op::Kind::Plain || s.items[pre + 1].op.word != Word(13, 0, 0) ||
      labelled.count(s.items[pre + 1].op.id))
    throw Fail{"The script does not start its function preprocess as expected: is this the right disc?", 2};
  if (pre + 2 >= s.items.size() || s.items[pre + 2].func) throw Fail{"The script is too short after preprocess: is this the right disc?", 2};
  }
  if (!plan.reach.empty()) {
    Code c{s};
    Emit(c, plan.reach, own, textNo);
    reach = c.Finish(s.items[pre + 2].op.id);
  }
  size_t loopAt = SIZE_MAX, headAt = SIZE_MAX;
  if (!plan.heroLoop.empty() || !plan.heroHead.empty()) {
    if (hero == SIZE_MAX) throw Fail{"The script has no hero_main: is this the right disc?", 2};
    int found = 0;
    for (size_t n = hero + 1; n + 1 < s.items.size() && !s.items[n].func; n++) {
      const Item& a = s.items[n];
      const Item& b = s.items[n + 1];
      if (!b.func && a.op.kind == Op::Kind::Plain && a.op.word == Word(6, 1, 0) && b.op.kind == Op::Kind::Jump && (b.op.word >> 24) == 12) {
        found++;
        loopAt = n + 1;
      }
    }
    if (!plan.heroLoop.empty() && found != 1)
      throw Fail{"The script has " + std::to_string(found) + " places for the hall's watch in hero_main, not one: is this the right disc?", 2};
    if (!plan.heroHead.empty()) {
      const Item& r = s.items[hero + 1];
      if (r.func || r.op.kind != Op::Kind::Plain || r.op.word != Word(13, 1, 0) || labelled.count(r.op.id) || hero + 2 >= s.items.size() ||
          s.items[hero + 2].func)
        throw Fail{"The script does not start hero_main as expected: is this the right disc?", 2};
      headAt = hero + 2;
    }
  }
  if (!plan.heroLoop.empty()) {
    Code c{s};
    Emit(c, plan.heroLoop, own, textNo);
    loop = c.Finish(s.items[loopAt].op.id);
  }
  if (!plan.heroHead.empty()) {
    Code c{s};
    Emit(c, plan.heroHead, own, textNo);
    head = c.Finish(s.items[headAt].op.id);
  }
  size_t moveAt = SIZE_MAX;
  if (!plan.afterMove.empty()) {
    int found = 0;
    for (size_t n = 1; n + 1 < s.items.size(); n++) {
      const Item& it = s.items[n];
      if (it.func || it.op.kind != Op::Kind::Plain || it.op.word != Word(9, kHero, kMoveMain) || labelled.count(it.op.id)) continue;
      const Item& prev = s.items[n - 1];
      const Item& next = s.items[n + 1];
      const uint8_t pop = uint8_t(prev.op.word >> 24);
      if (prev.func || prev.op.kind != Op::Kind::Plain || (pop != 3 && pop != 0x11) || (prev.op.word & 0x00FFFFFF) != 0x0001FFFF) continue;
      if (next.func || next.op.kind != Op::Kind::Plain || next.op.word != Word(6, 1, 0) || labelled.count(next.op.id)) continue;
      found++;
      moveAt = n + 2;
    }
    if (found != 1)
      throw Fail{"The script moves the hero " + std::to_string(found) + " times, not once: is this the right disc?", 2};
    Code c{s};
    Emit(c, plan.afterMove, own, textNo);
    move = c.Finish(moveAt < s.items.size() && !s.items[moveAt].func ? s.items[moveAt].op.id : -1);
  }
  std::vector<Item> repl;
  if (!plan.replace.empty()) {
    Code c{s};
    Emit(c, plan.replace, own, textNo);
    repl = c.Finish();
    if (repl.empty() || !repl[0].func) throw Fail{"A plan's replace section does not start with a func line.", 1};
    if (!plan.reach.empty()) throw Fail{"A plan has both a reach and a replace section (not supported together).", 1};
  }
  std::map<std::string, int> funcFirst;
  for (size_t i = 0; i + 1 < s.items.size(); i++)
    if (s.items[i].func && !s.items[i + 1].func) funcFirst[s.items[i].name] = s.items[i + 1].op.id;
  for (size_t i = 0; i + 1 < repl.size(); i++)
    if (repl[i].func && !repl[i + 1].func) funcFirst[repl[i].name] = repl[i + 1].op.id;
  for (size_t i = 0; i + 1 < added.size(); i++)
    if (added[i].func && !added[i + 1].func) funcFirst[added[i].name] = added[i + 1].op.id;
  for (auto& [id, name] : gCallNames) {
    const auto it = funcFirst.find(name);
    if (it == funcFirst.end()) throw Fail{"A plan calls the function " + name + ", which it does not make.", 1};
    for (std::vector<Item>* v : {&reach, &added, &loop, &head, &move, &repl})
      for (Item& x : *v)
        if (!x.func && x.op.id == id) x.op.target = it->second;
  }
  std::vector<Item> items = s.items;
  struct Put {
    size_t at;
    const std::vector<Item>* what;
  };
  std::vector<Put> puts;
  if (!reach.empty()) puts.push_back({pre + 2, &reach});
  if (!loop.empty()) puts.push_back({loopAt, &loop});
  if (!head.empty()) puts.push_back({headAt, &head});
  if (!move.empty()) puts.push_back({moveAt, &move});
  std::sort(puts.begin(), puts.end(), [](const Put& a, const Put& b) { return a.at > b.at; });
  for (const Put& p : puts) items.insert(items.begin() + std::ptrdiff_t(p.at), p.what->begin(), p.what->end());
  if (!repl.empty()) {
    std::map<int, int> moved;
    std::set<int> removed;
    std::vector<Item> appended;
    for (size_t g = 0; g < repl.size();) {
      size_t e = g + 1;
      while (e < repl.size() && !repl[e].func) e++;
      const std::string& name = repl[g].name;
      size_t at = SIZE_MAX;
      for (size_t i = 0; i < items.size(); i++)
        if (items[i].func && items[i].name == name) at = i;
      if (at == SIZE_MAX) {
        appended.insert(appended.end(), repl.begin() + std::ptrdiff_t(g), repl.begin() + std::ptrdiff_t(e));
      } else {
        size_t end = at + 1;
        while (end < items.size() && !items[end].func) end++;
        for (size_t i = at + 1; i < end; i++) removed.insert(items[i].op.id);
        if (at + 1 < end && g + 1 < e) moved[items[at + 1].op.id] = repl[g + 1].op.id;
        items.erase(items.begin() + std::ptrdiff_t(at + 1), items.begin() + std::ptrdiff_t(end));
        items.insert(items.begin() + std::ptrdiff_t(at + 1), repl.begin() + std::ptrdiff_t(g + 1), repl.begin() + std::ptrdiff_t(e));
      }
      g = e;
    }
    items.insert(items.end(), appended.begin(), appended.end());
    for (Item& it : items) {
      if (it.func || (it.op.kind != Op::Kind::Jump && it.op.kind != Op::Kind::Call)) continue;
      if (const auto m = moved.find(it.op.target); m != moved.end() && it.op.kind == Op::Kind::Call) it.op.target = m->second;
      else if (removed.count(it.op.target))
        throw Fail{"The script jumps into a function the plan replaces: is this the right disc?", 2};
    }
  }
  items.insert(items.end(), added.begin(), added.end());
  s.items = std::move(items);
  return Build(s);
}

int CtrlArgs(int c) {
  if (c == 7 || c == 9 || c == 56 || c == 82 || c == 83 || c == 84 || c == 91 || c == 92) return 1;
  return c == 8 ? 4 : 0;
}

Bytes EncodeText(const std::string& text) {
  Bytes out;
  for (size_t i = 0; i < text.size();) {
    if (text[i] == '{') {
      if (i + 1 < text.size() && text[i + 1] == '{') {
        out.push_back(0);
        out.push_back('{');
        i += 2;
        continue;
      }
      const size_t j = text.find('}', i);
      if (j == std::string::npos) throw Fail{"A text has \"{\" without \"}\".", 1};
      Bytes bs;
      size_t p = i + 1;
      while (p < j) {
        while (p < j && text[p] == ' ') p++;
        if (p >= j) break;
        size_t q = p;
        while (q < j && text[q] != ' ') q++;
        bs.push_back(uint8_t(std::strtoul(text.substr(p, q - p).c_str(), nullptr, 16)));
        p = q;
      }
      if (bs.empty() || int(bs.size()) != 1 + CtrlArgs(bs[0])) throw Fail{"A text's control code has the wrong number of bytes.", 1};
      out.push_back(0xFF);
      out.push_back(0xFF);
      out.insert(out.end(), bs.begin(), bs.end());
      i = j + 1;
      continue;
    }
    uint32_t c = uint8_t(text[i]);
    int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    if (n > 1) c &= (0x3F >> (n - 1));
    for (int k = 1; k < n; k++) c = (c << 6) | (uint8_t(text[i + k]) & 0x3F);
    if (c == 0 || c > 0xFFFE) throw Fail{"A text has a character the game can't show.", 1};
    out.push_back(uint8_t(c >> 8));
    out.push_back(uint8_t(c));
    i += size_t(n);
  }
  out.push_back(0);
  out.push_back(0);
  return out;
}

Bytes AddTexts(const Bytes& orig, const std::vector<std::pair<uint32_t, std::string>>& add) {
  if (orig.size() < 0x10) throw Fail{"The message bank of " + std::string("this script") + " is too short.", 1};
  const uint16_t count = be16(&orig[4]);
  const int64_t last = count ? int64_t(be32(&orig[0x10 + 8 * (count - 1)])) : -1;
  if (!add.empty() && int64_t(add[0].first) <= last) throw Fail{"The new message numbers are not above the bank's own.", 1};
  const uint32_t shift = uint32_t(8 * add.size());
  Bytes head(orig.begin(), orig.begin() + 0x10);
  set16(head, 4, uint16_t(count + add.size()));
  Bytes table;
  for (uint32_t i = 0; i < count; i++) {
    put32(table, be32(&orig[0x10 + 8 * i]));
    put32(table, be32(&orig[0x14 + 8 * i]) + shift);
  }
  Bytes body(orig.begin() + 0x10 + 8 * count, orig.end());
  if ((body.size() + 0x10 + table.size() + shift) % 2) body.push_back(0);
  const uint32_t at = uint32_t(0x10 + table.size() + shift + body.size());
  Bytes newtab, texts;
  for (auto& [k, t] : add) {
    put32(newtab, k);
    put32(newtab, at + uint32_t(texts.size()));
    Bytes e = EncodeText(t);
    texts.insert(texts.end(), e.begin(), e.end());
  }
  Bytes out = head;
  for (const Bytes* b : {&table, &newtab, &body, &texts}) out.insert(out.end(), b->begin(), b->end());
  return out;
}

}

std::vector<uint8_t> TigaEdit(const std::vector<uint8_t>& script, const std::string& plan, uint32_t textBase, std::string& error, bool& wrongDisc) {
  wrongDisc = false;
  try {
    gTextBase = textBase;
    const Script house = Parse(script);
    if (Build(house) != script) throw Fail{"The script does not read back as it is: is this the right disc?", 2};
    const Plan p = ParsePlan(plan);
    return MakeRoom(house, p);
  } catch (const Fail& f) {
    error = f.message;
    wrongDisc = f.code == 2;
  } catch (const std::exception& ex) {
    error = std::string("Error: ") + ex.what();
  }
  return {};
}

bool TigaPlanTexts(const std::string& plan, std::vector<std::string>& texts, std::string& error) {
  try {
    texts.clear();
    for (const auto& t : ParsePlan(plan).texts) texts.push_back(t.second);
    return true;
  } catch (const Fail& f) {
    error = f.message;
  }
  return false;
}

std::vector<uint8_t> MessageBankAdd(const std::vector<uint8_t>& bank, uint32_t firstKey, const std::vector<std::string>& texts, std::string& error) {
  try {
    std::vector<std::pair<uint32_t, std::string>> add;
    for (size_t k = 0; k < texts.size(); k++) add.push_back({firstKey + uint32_t(k), texts[k]});
    return AddTexts(bank, add);
  } catch (const Fail& f) {
    error = f.message;
  }
  return {};
}

}
