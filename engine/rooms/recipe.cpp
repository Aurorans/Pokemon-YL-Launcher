#include "room_recipe.h"

#include "json.h"
#include "room_mesh.h"
#include "room_shape.h"
#include "room_particles.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>

namespace engine::rooms {

namespace json = engine::mods::json;

namespace {

using Problems = std::vector<std::string>;

void PutBe32(uint8_t* p, uint32_t v) { p[0] = uint8_t(v >> 24), p[1] = uint8_t(v >> 16), p[2] = uint8_t(v >> 8), p[3] = uint8_t(v); }
void PutBeF(uint8_t* p, float f) {
  uint32_t u;
  std::memcpy(&u, &f, 4);
  PutBe32(p, u);
}

struct Ctx {
  Problems& problems;
  std::string where;
  void Bad(const std::string& s) { problems.push_back("room recipe: " + where + ": " + s); }
};

bool IsObject(const json::Value& v) { return v.kind == json::Value::Kind::Object; }
bool IsArray(const json::Value& v) { return v.kind == json::Value::Kind::Array; }

void Known(const json::Value& o, std::initializer_list<const char*> names, Ctx& c) {
  for (const std::string& k : o.order) {
    bool ok = false;
    for (const char* n : names) ok = ok || k == n;
    if (!ok) c.Bad("unknown field \"" + k + "\" (a typo? it would have been ignored)");
  }
}

const json::Value* Field(const json::Value& o, const char* name) {
  const auto it = o.fields.find(name);
  return it == o.fields.end() ? nullptr : &it->second;
}

bool Num(const json::Value* v, float& out, Ctx& c, const char* name, float lo = -1e6f, float hi = 1e6f) {
  if (v == nullptr) return true;
  if (v->kind != json::Value::Kind::Number || !std::isfinite(v->number)) {
    c.Bad(std::string("\"") + name + "\" must be a number");
    return false;
  }
  if (v->number < lo || v->number > hi) {
    c.Bad(std::string("\"") + name + "\" = " + json::Number(v->number) + " is outside " + json::Number(lo) + " .. " + json::Number(hi));
    return false;
  }
  out = float(v->number);
  return true;
}
bool Int(const json::Value* v, int& out, Ctx& c, const char* name, int lo, int hi) {
  float f = float(out);
  if (v == nullptr) return true;
  if (!Num(v, f, c, name, float(lo), float(hi))) return false;
  if (f != std::floor(f)) {
    c.Bad(std::string("\"") + name + "\" must be a whole number");
    return false;
  }
  out = int(f);
  return true;
}
bool Nums(const json::Value* v, float* out, size_t n, Ctx& c, const char* name) {
  if (v == nullptr) return true;
  if (!IsArray(*v) || v->items.size() != n) {
    c.Bad(std::string("\"") + name + "\" must be a list of " + std::to_string(n) + " numbers");
    return false;
  }
  for (size_t i = 0; i < n; i++) {
    if (v->items[i].kind != json::Value::Kind::Number || !std::isfinite(v->items[i].number) || std::fabs(v->items[i].number) > 1e6) {
      c.Bad(std::string("\"") + name + "\" holds something that is not a usable number");
      return false;
    }
    out[i] = float(v->items[i].number);
  }
  return true;
}
bool Str(const json::Value* v, std::string& out, Ctx& c, const char* name) {
  if (v == nullptr) return true;
  if (v->kind != json::Value::Kind::String) {
    c.Bad(std::string("\"") + name + "\" must be text in quotes");
    return false;
  }
  out = v->text;
  return true;
}

bool NameOk(const std::string& s) {
  if (s.empty() || s.size() > 40) return false;
  for (char ch : s) {
    if (!(std::isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == '-')) return false;
  }
  return true;
}

void ParseShape(const json::Value& sh, RecipeShape& s, Problems& problems);
void ParseSurfaces(const json::Value* sv, std::vector<ShapeSurface>& out, Problems& problems, Ctx& c, const std::string& what);

}

std::vector<std::array<float, 4>> PatchPlaces(const RecipePatch& p) {
  std::vector<std::array<float, 4>> out;
  uint32_t state = uint32_t(p.seed) * 2654435761u + 12345u;
  const auto next = [&]() { state = state * 1664525u + 1013904223u; return float((state >> 8) & 0xFFFF) / 65535.f; };
  const auto finish = [&](float x, float z, float turn) {
    const float t = p.randomTurn && !(p.region == 3 && turn != 0) ? next() * 360.f : (p.region == 3 && turn != 0 ? turn : p.turn);
    const float sc = p.scale * (1.f + p.scaleJitter * (next() * 2.f - 1.f));
    out.push_back({x, z, t, sc});
  };
  if (p.region == 3) {
    for (const auto& a : p.at) if (int(out.size()) < p.max) finish(a[0], a[1], a[2]);
    return out;
  }
  float x0, z0, x1, z1;
  if (p.region == 0) x0 = std::min(p.area[0], p.area[2]), x1 = std::max(p.area[0], p.area[2]), z0 = std::min(p.area[1], p.area[3]), z1 = std::max(p.area[1], p.area[3]);
  else if (p.region == 1) x0 = p.circle[0] - p.circle[2], x1 = p.circle[0] + p.circle[2], z0 = p.circle[1] - p.circle[2], z1 = p.circle[1] + p.circle[2];
  else {
    if (p.outline.size() < 3) return out;
    x0 = x1 = p.outline[0][0], z0 = z1 = p.outline[0][1];
    for (const auto& q : p.outline) x0 = std::min(x0, q[0]), x1 = std::max(x1, q[0]), z0 = std::min(z0, q[1]), z1 = std::max(z1, q[1]);
  }
  const auto inside = [&](float x, float z) {
    if (p.region == 0) return x >= x0 && x <= x1 && z >= z0 && z <= z1;
    if (p.region == 1) return (x - p.circle[0]) * (x - p.circle[0]) + (z - p.circle[1]) * (z - p.circle[1]) <= p.circle[2] * p.circle[2];
    bool in = false;
    for (size_t i = 0, j = p.outline.size() - 1; i < p.outline.size(); j = i++) {
      const auto& a = p.outline[i];
      const auto& b = p.outline[j];
      if ((a[1] > z) != (b[1] > z) && x < (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1]) + a[0]) in = !in;
    }
    return in;
  };
  const float h = p.spacing / 2;
  for (float z = z0 + h; z <= z1 - h * 0.5f + 1e-3f; z += p.spacing) {
    for (float x = x0 + h; x <= x1 - h * 0.5f + 1e-3f; x += p.spacing) {
      const float jx = (next() * 2.f - 1.f) * p.jitter * p.spacing, jz = (next() * 2.f - 1.f) * p.jitter * p.spacing;
      if (!inside(x + jx, z + jz)) continue;
      if (int(out.size()) >= p.max) return out;
      finish(x + jx, z + jz, 0);
    }
  }
  return out;
}

bool ParseRecipe(const std::string& text, RoomRecipe& r, Problems& problems) {
  r = RoomRecipe{};
  const size_t before = problems.size();
  json::Value doc;
  json::Reader reader(text);
  if (!reader.Document(doc) || !IsObject(doc)) {
    problems.push_back("room recipe: not a JSON { ... } block (" + reader.Error() + ")");
    return false;
  }
  Ctx c{problems, "the recipe"};
  Known(doc, {"format", "version", "name", "base", "base_hash", "base_transform", "hide", "move", "pieces", "patches", "walls", "entrances", "camera", "shape", "solids", "exits", "world_map", "effects", "comment"}, c);
  std::string format;
  Str(Field(doc, "format"), format, c, "format");
  if (!format.empty() && format != "xd-room") c.Bad("\"format\" must be \"xd-room\"");
  Int(Field(doc, "version"), r.version, c, "version", 0, 1000);
  if (r.version != kRecipeVersion) c.Bad("\"version\" must be 1 (this game reads format version 1; the file says " + std::to_string(r.version) + ")");
  Str(Field(doc, "name"), r.name, c, "name");
  Str(Field(doc, "base"), r.base, c, "base");
  Str(Field(doc, "base_hash"), r.baseHash, c, "base_hash");
  if (!NameOk(r.name)) c.Bad("\"name\" must be letters, digits, _ or - (up to 40)");
  if (r.base.empty()) c.Bad("\"base\" is needed: the archive name of the room of the disc that is the shell");
  if (const json::Value* bt = Field(doc, "base_transform")) {
    Ctx bc{problems, "base_transform"};
    if (!IsObject(*bt)) bc.Bad("must be a { ... } block");
    else {
      Known(*bt, {"mirror", "scale", "turn", "at", "comment"}, bc);
      r.baseTransform.given = true;
      if (const json::Value* m = Field(*bt, "mirror")) {
        if (m->kind != json::Value::Kind::Bool) bc.Bad("\"mirror\" is true or false");
        else r.baseTransform.mirror = m->boolean;
      }
      Num(Field(*bt, "scale"), r.baseTransform.scale, bc, "scale", 0.1f, 10);
      Num(Field(*bt, "turn"), r.baseTransform.turn, bc, "turn", -3600, 3600);
      if (Field(*bt, "at")) Nums(Field(*bt, "at"), r.baseTransform.at, 3, bc, "at");
    }
  }

  const auto list = [&](const char* key, const json::Value& from, auto&& each) {
    const json::Value* v = Field(from, key);
    if (v == nullptr) return;
    if (!IsArray(*v)) { c.Bad(std::string("\"") + key + "\" must be a list [ ... ]"); return; }
    size_t i = 0;
    for (const json::Value& item : v->items) {
      Ctx ic{problems, std::string(key) + " #" + std::to_string(i++)};
      if (!IsObject(item)) { ic.Bad("must be a { ... } block"); continue; }
      each(item, ic);
    }
  };
  list("hide", doc, [&](const json::Value& o, Ctx& ic) {
    Known(o, {"model", "joint", "children"}, ic);
    RecipeHide h;
    Int(Field(o, "model"), h.model, ic, "model", 0, 63);
    if (!Field(o, "joint")) ic.Bad("\"joint\" is needed");
    Int(Field(o, "joint"), h.joint, ic, "joint", 0, 8191);
    if (const json::Value* ch = Field(o, "children")) h.children = ch->kind == json::Value::Kind::Bool ? ch->boolean : true;
    r.hide.push_back(h);
  });
  list("move", doc, [&](const json::Value& o, Ctx& ic) {
    Known(o, {"model", "joint", "by", "turn", "collision"}, ic);
    RecipeMove m;
    Int(Field(o, "model"), m.model, ic, "model", 0, 63);
    if (!Field(o, "joint")) ic.Bad("\"joint\" is needed");
    Int(Field(o, "joint"), m.joint, ic, "joint", 0, 8191);
    Nums(Field(o, "by"), m.by, 3, ic, "by");
    Num(Field(o, "turn"), m.turn, ic, "turn", -3600, 3600);
    if (const json::Value* col = Field(o, "collision")) {
      if (!IsObject(*col)) ic.Bad("\"collision\" must be { \"record\": n } or { \"area\": [x0, z0, x1, z1] }");
      else {
        Known(*col, {"record", "area"}, ic);
        Int(Field(*col, "record"), m.record, ic, "record", 0, 63);
        if (Field(*col, "area")) m.hasArea = true;
        Nums(Field(*col, "area"), m.area, 4, ic, "area");
        if (m.record >= 0 && m.hasArea) ic.Bad("\"collision\" names a record or an area, not both");
      }
    }
    r.move.push_back(m);
  });
  list("pieces", doc, [&](const json::Value& o, Ctx& ic) {
    Known(o, {"from", "model", "joint", "at", "turn", "hash", "collide", "height", "gltf", "scale", "mirror", "scroll", "comment"}, ic);
    RecipePiece p;
    Str(Field(o, "gltf"), p.gltf, ic, "gltf");
    if (const json::Value* sc = Field(o, "scroll")) {
      if (p.gltf.empty()) ic.Bad("\"scroll\" is for your own model (\"gltf\"): a piece of the game moves as the game made it");
      if (!IsObject(*sc)) ic.Bad("\"scroll\" is { \"material name\": [u, v], ... }: picture widths a second across and along");
      else {
        for (const std::string& name : sc->order) {
          const json::Value& uv = sc->fields.at(name);
          std::array<float, 2> s = {0, 0};
          if (name.empty() || !IsArray(uv) || uv.items.size() != 2 || uv.items[0].kind != json::Value::Kind::Number || uv.items[1].kind != json::Value::Kind::Number ||
              !std::isfinite(uv.items[0].number) || !std::isfinite(uv.items[1].number)) {
            ic.Bad("\"scroll\": \"" + name + "\" must be two numbers [u, v], picture widths a second across and along (0 = not that way)");
            continue;
          }
          s = {float(uv.items[0].number), float(uv.items[1].number)};
          if (std::fabs(s[0]) > 8 || std::fabs(s[1]) > 8) ic.Bad("\"scroll\": \"" + name + "\" is faster than 8 picture widths a second");
          else if (s[0] == 0 && s[1] == 0) ic.Bad("\"scroll\": \"" + name + "\" is [0, 0]: leave the material out instead");
          else p.scroll.push_back({name, s});
        }
      }
    }
    if (const json::Value* m = Field(o, "mirror")) {
      if (m->kind != json::Value::Kind::Bool) ic.Bad("\"mirror\" is true or false");
      else p.mirror = m->boolean;
    }
    Num(Field(o, "scale"), p.scale, ic, "scale", 0.0001, 10000);
    if (!p.gltf.empty()) {
      if (p.mirror) ic.Bad("\"mirror\" is for pieces of the game; mirror your own model in your modelling program");
      if (Field(o, "from") || Field(o, "model") || Field(o, "joint") || Field(o, "hash")) ic.Bad("a piece is either \"gltf\" (your own model) or \"from\" + \"joint\" (a piece of a room of the game), not both");
      if (p.gltf.find("..") != std::string::npos || p.gltf[0] == '/' || p.gltf[0] == '\\' || p.gltf.find(':') != std::string::npos) ic.Bad("\"gltf\" is a path below the room's folder (parts/name.glb)");
    } else {
      Str(Field(o, "from"), p.from, ic, "from");
      if (p.from.empty()) ic.Bad("\"from\" is needed: the archive name of the room the piece comes from (or \"gltf\": your own model)");
      Int(Field(o, "model"), p.model, ic, "model", 0, 63);
      if (!Field(o, "joint")) ic.Bad("\"joint\" is needed");
      Int(Field(o, "joint"), p.joint, ic, "joint", 0, 8191);
    }
    Nums(Field(o, "at"), p.at, 3, ic, "at");
    Num(Field(o, "turn"), p.turn, ic, "turn", -3600, 3600);
    Str(Field(o, "hash"), p.hash, ic, "hash");
    Str(Field(o, "collide"), p.collide, ic, "collide");
    if (p.collide != "none" && p.collide != "box" && p.collide != "mesh") ic.Bad("\"collide\" must be \"none\", \"box\" or \"mesh\"");
    Num(Field(o, "height"), p.height, ic, "height", 0, 500);
    r.pieces.push_back(p);
  });
  list("patches", doc, [&](const json::Value& o, Ctx& ic) {
    Known(o, {"from", "model", "joint", "hash", "area", "circle", "outline", "at", "spacing", "jitter", "y", "scale", "scale_jitter", "turn", "seed", "max", "mirror", "comment"}, ic);
    RecipePatch p;
    if (const json::Value* m = Field(o, "mirror")) {
      if (m->kind != json::Value::Kind::Bool) ic.Bad("\"mirror\" is true or false");
      else p.mirror = m->boolean;
    }
    Str(Field(o, "from"), p.from, ic, "from");
    if (p.from.empty()) ic.Bad("\"from\" is needed: the archive name of the room the piece comes from");
    Int(Field(o, "model"), p.model, ic, "model", 0, 63);
    if (!Field(o, "joint")) ic.Bad("\"joint\" is needed");
    Int(Field(o, "joint"), p.joint, ic, "joint", 0, 8191);
    Str(Field(o, "hash"), p.hash, ic, "hash");
    int regions = 0;
    if (Field(o, "area")) regions++, p.region = 0, Nums(Field(o, "area"), p.area, 4, ic, "area");
    if (Field(o, "circle")) regions++, p.region = 1, Nums(Field(o, "circle"), p.circle, 3, ic, "circle");
    if (const json::Value* ol = Field(o, "outline")) {
      regions++, p.region = 2;
      if (!IsArray(*ol) || ol->items.size() < 3 || ol->items.size() > 256) ic.Bad("\"outline\" must be a list of 3 to 256 corners [x, z]");
      else for (const json::Value& q : ol->items) { std::array<float, 2> xz{}; if (Nums(&q, xz.data(), 2, ic, "outline corner")) p.outline.push_back(xz); }
    }
    if (const json::Value* at = Field(o, "at")) {
      regions++, p.region = 3;
      if (!IsArray(*at) || at->items.empty()) ic.Bad("\"at\" must be a list of places [x, z] or [x, z, turn]");
      else for (const json::Value& q : at->items) {
        std::array<float, 3> v{0, 0, 0};
        if (IsArray(q) && q.items.size() == 3) Nums(&q, v.data(), 3, ic, "at place");
        else Nums(&q, v.data(), 2, ic, "at place");
        p.at.push_back(v);
      }
    }
    if (regions != 1) ic.Bad("a patch needs exactly one of \"area\" [x0, z0, x1, z1], \"circle\" [x, z, r], \"outline\" [[x, z], ...] or \"at\" [[x, z], ...]");
    Num(Field(o, "spacing"), p.spacing, ic, "spacing", 0.5f, 500);
    Num(Field(o, "jitter"), p.jitter, ic, "jitter", 0, 1);
    Num(Field(o, "y"), p.y, ic, "y", -1000, 1000);
    Num(Field(o, "scale"), p.scale, ic, "scale", 0.01f, 100);
    Num(Field(o, "scale_jitter"), p.scaleJitter, ic, "scale_jitter", 0, 0.9f);
    if (const json::Value* t = Field(o, "turn")) {
      p.turnGiven = true;
      if (t->kind == json::Value::Kind::String) {
        if (t->text != "random") ic.Bad("\"turn\" is a number of degrees or \"random\"");
        p.randomTurn = true;
      } else {
        p.randomTurn = false;
        Num(t, p.turn, ic, "turn", -3600, 3600);
      }
    }
    Int(Field(o, "seed"), p.seed, ic, "seed", 0, 1000000000);
    Int(Field(o, "max"), p.max, ic, "max", 1, 4000);
    if (PatchPlaces(p).empty()) ic.Bad("no copy fits in that place (a smaller \"spacing\"?)");
    r.patches.push_back(p);
  });
  if (const json::Value* w = Field(doc, "walls")) {
    Ctx wc{problems, "walls"};
    if (!IsObject(*w)) wc.Bad("must be a { ... } block");
    else {
      Known(*w, {"add", "boxes", "remove"}, wc);
      list("add", *w, [&](const json::Value& o, Ctx& ic) {
        Known(o, {"line", "y", "height", "flip"}, ic);
        RecipeWall wl;
        float line[4] = {};
        if (!Field(o, "line")) ic.Bad("\"line\" is needed: [x0, z0, x1, z1]");
        Nums(Field(o, "line"), line, 4, ic, "line");
        wl.x0 = line[0], wl.z0 = line[1], wl.x1 = line[2], wl.z1 = line[3];
        Num(Field(o, "y"), wl.y, ic, "y");
        Num(Field(o, "height"), wl.height, ic, "height", 1, 500);
        if (const json::Value* f = Field(o, "flip")) wl.flip = f->kind == json::Value::Kind::Bool && f->boolean;
        if (wl.x0 == wl.x1 && wl.z0 == wl.z1) ic.Bad("the line has no length");
        r.wallsAdd.push_back(wl);
      });
      list("boxes", *w, [&](const json::Value& o, Ctx& ic) {
        Known(o, {"cx", "cz", "sx", "sz", "y", "height"}, ic);
        RecipeBox b;
        float sx = 10, sz = 10;
        Num(Field(o, "cx"), b.cx, ic, "cx"), Num(Field(o, "cz"), b.cz, ic, "cz");
        Num(Field(o, "sx"), sx, ic, "sx", 0.5f, 2000), Num(Field(o, "sz"), sz, ic, "sz", 0.5f, 2000);
        b.hx = sx / 2, b.hz = sz / 2;
        Num(Field(o, "y"), b.y, ic, "y");
        Num(Field(o, "height"), b.height, ic, "height", 1, 500);
        r.boxes.push_back(b);
      });
      list("remove", *w, [&](const json::Value& o, Ctx& ic) {
        Known(o, {"area"}, ic);
        RecipeArea a;
        float v[4] = {};
        if (!Field(o, "area")) ic.Bad("\"area\" is needed: [x0, z0, x1, z1]");
        Nums(Field(o, "area"), v, 4, ic, "area");
        a.x0 = v[0], a.z0 = v[1], a.x1 = v[2], a.z1 = v[3];
        r.wallsRemove.push_back(a);
      });
    }
  }
  list("entrances", doc, [&](const json::Value& o, Ctx& ic) {
    Known(o, {"x", "y", "z", "angle", "exit_of"}, ic);
    RecipeEntrance e;
    if (Field(o, "exit_of") != nullptr) Str(Field(o, "exit_of"), e.exitOf, ic, "exit_of");
    Num(Field(o, "x"), e.x, ic, "x"), Num(Field(o, "y"), e.y, ic, "y"), Num(Field(o, "z"), e.z, ic, "z");
    Num(Field(o, "angle"), e.angle, ic, "angle", -360, 360);
    r.entrances.push_back(e);
  });
  r.entrancesGiven = Field(doc, "entrances") != nullptr;
  if (const json::Value* wm = Field(doc, "world_map")) {
    Ctx wc{problems, "\"world_map\""};
    if (!IsObject(*wm)) {
      wc.Bad("must be a { ... } block");
    } else {
      Known(*wm, {"like", "name", "text", "picture", "offset", "flag", "marker", "comment"}, wc);
      auto& w = r.worldMap;
      w.given = true;
      Str(Field(*wm, "like"), w.like, wc, "like");
      Str(Field(*wm, "name"), w.name, wc, "name");
      Str(Field(*wm, "text"), w.text, wc, "text");
      if (const json::Value* pic = Field(*wm, "picture"); pic != nullptr && IsObject(*pic)) {
        Ctx pc{problems, "\"world_map\": \"picture\""};
        Known(*pic, {"camera", "comment"}, pc);
        w.picture = "render";
        const json::Value* cam = Field(*pic, "camera");
        if (cam == nullptr || !IsObject(*cam)) {
          pc.Bad("needs \"camera\": { \"eye\": [x, y, z], \"at\": [x, y, z], \"fov\": degrees } (room coordinates)");
        } else {
          Ctx cc{problems, "\"world_map\": \"picture\": \"camera\""};
          Known(*cam, {"eye", "at", "fov", "comment"}, cc);
          Nums(Field(*cam, "eye"), w.pictureEye, 3, cc, "eye");
          Nums(Field(*cam, "at"), w.pictureAt, 3, cc, "at");
          if (Field(*cam, "fov") != nullptr) Num(Field(*cam, "fov"), w.pictureFov, cc, "fov", 5, 120);
          if (Field(*cam, "eye") == nullptr || Field(*cam, "at") == nullptr) cc.Bad("needs \"eye\" and \"at\"");
        }
      } else {
        Str(pic, w.picture, wc, "picture");
      }
      if (const json::Value* mk = Field(*wm, "marker")) {
        Ctx mc{problems, "\"world_map\": \"marker\""};
        if (!IsObject(*mk)) {
          mc.Bad("must be a { ... } block");
        } else {
          Known(*mk, {"like", "model", "scale", "color", "comment"}, mc);
          Str(Field(*mk, "like"), w.markerLike, mc, "like");
          if (Field(*mk, "model") != nullptr) {
            Str(Field(*mk, "model"), w.markerModel, mc, "model");
            const std::string& m = w.markerModel;
            std::string low = m;
            for (char& ch : low) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            if (m.empty() || m.find("..") != std::string::npos || m[0] == '/' || m[0] == '\\' || m.find(':') != std::string::npos)
              mc.Bad("\"model\" is a path below the room's folder (marker/tower.glb)");
            else if (low.size() < 5 || (low.compare(low.size() - 4, 4, ".glb") != 0 && low.compare(low.size() - 5, 5, ".gltf") != 0))
              mc.Bad("\"model\" must be a glTF file (.glb, or .gltf with its data inside)");
          }
          if (Field(*mk, "scale") != nullptr) Num(Field(*mk, "scale"), w.markerScale, mc, "scale", 0.1f, 5.f);
          if (Field(*mk, "color") != nullptr) {
            float c3[3] = {255.f, 255.f, 255.f};
            Nums(Field(*mk, "color"), c3, 3, mc, "color");
            for (int k = 0; k < 3; k++) {
              if (c3[k] < 0.f || c3[k] > 255.f) mc.Bad("\"color\": each of red, green, blue is 0 to 255");
              w.markerColor[k] = static_cast<int>(std::clamp(c3[k], 0.f, 255.f) + 0.5f);
            }
          }
        }
      }
      if (Field(*wm, "offset") != nullptr) Nums(Field(*wm, "offset"), w.offset, 3, wc, "offset");
      if (const json::Value* fl = Field(*wm, "flag"); fl != nullptr && fl->kind == json::Value::Kind::String) {
        Str(fl, w.flagName, wc, "flag");
        if (w.flagName.size() < 2 || w.flagName[0] != '@') wc.Bad("\"flag\" is a number or \"@name\" (a story flag your mod adds)");
        else w.flagName.erase(0, 1);
      } else {
        Int(fl, w.flag, wc, "flag", 0, 0xFFFF);
      }
      if (w.like.empty()) wc.Bad("\"like\" is needed: the room (archive name) of a place of the world map, e.g. \"D2_out\"");
      if (w.name.empty()) wc.Bad("\"name\" is needed: the place's name on the map");
      if (w.picture != "like" && w.picture != "none" && w.picture != "render") wc.Bad("\"picture\" must be \"like\", \"none\" or a { \"camera\": ... } block");
    }
  }
  if (r.entrancesGiven && r.entrances.empty()) c.Bad("\"entrances\" is empty: a room needs at least one entrance");
  if (r.entrances.size() > 32) c.Bad("more than 32 entrances");
  list("camera", doc, [&](const json::Value& o, Ctx& ic) {
    Known(o, {"kind", "x", "y", "z", "distance", "height", "rotY", "radius", "ratio", "angle", "pow", "blend", "fov"}, ic);
    RecipeCamera cz;
    Int(Field(o, "kind"), cz.kind, ic, "kind", 0, 3);
    Num(Field(o, "x"), cz.pos[0], ic, "x"), Num(Field(o, "y"), cz.pos[1], ic, "y"), Num(Field(o, "z"), cz.pos[2], ic, "z");
    Num(Field(o, "distance"), cz.distance, ic, "distance", 1, 2000), Num(Field(o, "height"), cz.height, ic, "height", -500, 2000);
    Num(Field(o, "rotY"), cz.rotY, ic, "rotY", -3600, 3600), Num(Field(o, "radius"), cz.radius, ic, "radius", 1, 5000);
    Num(Field(o, "ratio"), cz.ratio, ic, "ratio", 0.01f, 100), Num(Field(o, "angle"), cz.angle, ic, "angle", -3600, 3600);
    Num(Field(o, "pow"), cz.powValue, ic, "pow", 0.01f, 100), Num(Field(o, "blend"), cz.blendTime, ic, "blend", 0, 1000);
    Num(Field(o, "fov"), cz.fov, ic, "fov", 5, 120);
    r.camera.push_back(cz);
  });
  list("effects", doc, [&](const json::Value& o, Ctx& ic) {
    Known(o, {"bank", "file", "id", "at", "turn", "loop", "comment"}, ic);
    RecipeEffect e;
    Str(Field(o, "bank"), e.bank, ic, "bank");
    if (e.bank.empty()) ic.Bad("\"bank\" is needed: the archive name of the room of the disc whose particle file holds the effect (\"D2_magma_1\")");
    Str(Field(o, "file"), e.file, ic, "file");
    if (!Field(o, "id")) ic.Bad("\"id\" is needed: the effect's number in the particle file");
    Int(Field(o, "id"), e.id, ic, "id", 0, 65535);
    if (!Field(o, "at")) ic.Bad("\"at\" is needed: where the effect starts [x, y, z]");
    Nums(Field(o, "at"), e.at, 3, ic, "at");
    Num(Field(o, "turn"), e.turn, ic, "turn", -3600, 3600);
    if (const json::Value* l = Field(o, "loop")) {
      if (l->kind != json::Value::Kind::Bool) ic.Bad("\"loop\" must be true or false");
      else e.loop = l->boolean;
    }
    r.effects.push_back(e);
  });
  if (r.effects.size() > 256) c.Bad("more than 256 effects");
  r.cameraGiven = Field(doc, "camera") != nullptr;
  if (r.cameraGiven && r.camera.empty()) c.Bad("\"camera\" is empty: a room needs at least one camera zone (the first is the default)");
  if (r.camera.size() > 32) c.Bad("more than 32 camera zones");
  if (const json::Value* sh = Field(doc, "shape")) ParseShape(*sh, r.shape, problems);
  list("exits", doc, [&](const json::Value& o, Ctx& ic) {
    Known(o, {"exit", "to", "entrance", "comment"}, ic);
    ShapeDoor d;
    if (!Field(o, "exit")) ic.Bad("\"exit\" is needed: the base room's n-th exit plane record (from 0)");
    Int(Field(o, "exit"), d.exit, ic, "exit", 0, 63);
    Str(Field(o, "to"), d.to, ic, "to");
    if (d.to.empty()) ic.Bad("\"to\" is needed: a room's name or \"world_map\"");
    Int(Field(o, "entrance"), d.toEntrance, ic, "entrance", 0, 255);
    r.exits.push_back(d);
  });
  if (!r.exits.empty() && Field(doc, "shape")) c.Bad("\"exits\" is for a room without a shape (a shape's doors say where they lead)");
  if (const json::Value* so = Field(doc, "solids")) {
    Ctx sc{problems, "solids"};
    if (!IsObject(*so)) sc.Bad("must be a { \"surfaces\": ..., \"faces\": [ ... ] } block");
    else {
      Known(*so, {"surfaces", "faces", "comment"}, sc);
      r.solids.given = true;
      ParseSurfaces(Field(*so, "surfaces"), r.solids.surfaces, problems, sc, "solids");
      list("faces", *so, [&](const json::Value& o, Ctx& ic) {
        Known(o, {"surface", "points", "u", "shade", "comment"}, ic);
        RecipeSolids::Face f;
        Str(Field(o, "surface"), f.surface, ic, "surface");
        if (f.surface.empty()) ic.Bad("\"surface\" is needed: one of the solids' surfaces");
        const json::Value* pts = Field(o, "points");
        if (pts == nullptr || !IsArray(*pts) || pts->items.size() < 3 || pts->items.size() > 64) ic.Bad("\"points\" must be a list of 3 to 64 corners [x, y, z]");
        else for (const json::Value& q : pts->items) { std::array<float, 3> v{}; if (Nums(&q, v.data(), 3, ic, "point")) f.points.push_back(v); }
        if (Field(o, "u")) f.hasU = Nums(Field(o, "u"), f.u, 3, ic, "u");
        Num(Field(o, "shade"), f.shade, ic, "shade", 0, 2);
        r.solids.faces.push_back(f);
      });
      if (r.solids.faces.empty()) sc.Bad("\"faces\" is empty");
    }
  }
  return problems.size() == before;
}

namespace {
void ParseSurfaces(const json::Value* sv, std::vector<ShapeSurface>& out, Problems& problems, Ctx& c, const std::string& what) {
  if (sv == nullptr) return;
  if (!IsObject(*sv)) c.Bad("\"surfaces\" must be a { \"name\": { ... }, ... } block");
    else {
      for (const std::string& name : sv->order) {
        const json::Value& o = sv->fields.at(name);
        Ctx ic{problems, what + " surface \"" + name + "\""};
        if (!IsObject(o)) { ic.Bad("must be a { ... } block"); continue; }
        Known(o, {"from", "model", "joint", "mesh", "uv", "size", "color", "turn", "opaque", "hash", "comment"}, ic);
        ShapeSurface f;
        f.name = name;
        if (!NameOk(name)) ic.Bad("a surface's name must be letters, digits, _ or - (up to 40)");
        Str(Field(o, "from"), f.from, ic, "from");
        if (f.from.empty()) ic.Bad("\"from\" is needed: the room of the disc whose mesh gives the look");
        Int(Field(o, "model"), f.model, ic, "model", 0, 63);
        if (!Field(o, "joint")) ic.Bad("\"joint\" is needed");
        Int(Field(o, "joint"), f.joint, ic, "joint", 0, 8191);
        Int(Field(o, "mesh"), f.mesh, ic, "mesh", 0, 255);
        f.hasUv = Field(o, "uv") != nullptr, f.hasSize = Field(o, "size") != nullptr;
        Nums(Field(o, "uv"), f.uv, 4, ic, "uv");
        Nums(Field(o, "size"), f.size, 2, ic, "size");
        if (f.hasSize && (f.size[0] < 0.5f || f.size[1] < 0.5f)) ic.Bad("\"size\" must be at least 0.5 units each way");
        if (const json::Value* col = Field(o, "color")) {
          float v[4] = {0, 0, 0, 255};
          if (IsArray(*col) && col->items.size() == 3) {
            Nums(col, v, 3, ic, "color");
          } else Nums(col, v, 4, ic, "color");
          for (float& x : v) x = std::max(0.f, std::min(255.f, x));
          std::memcpy(f.color, v, sizeof v);
          f.hasColor = true;
        }
        if (const json::Value* t = Field(o, "turn")) f.turn = t->kind == json::Value::Kind::Bool ? t->boolean : (t->kind == json::Value::Kind::Number && std::fmod(std::fabs(t->number), 180.0) == 90.0);
        if (const json::Value* op = Field(o, "opaque")) f.opaque = op->kind == json::Value::Kind::Bool && op->boolean;
        Str(Field(o, "hash"), f.hash, ic, "hash");
        out.push_back(f);
      }
    }
}

void ParseShape(const json::Value& sh, RecipeShape& s, Problems& problems) {
  Ctx c{problems, "shape"};
  s.given = true;
  if (!IsObject(sh)) { c.Bad("must be a { ... } block"); return; }
  Known(sh, {"surfaces", "outline", "floor", "walls", "doors", "ground", "inlays", "extra_walls", "keep_models", "comment"}, c);
  if (const json::Value* km = Field(sh, "keep_models")) {
    if (!IsArray(*km)) c.Bad("\"keep_models\" must be a list of the base room's model numbers [2, ...]");
    else {
      for (const json::Value& m : km->items) {
        int n = -1;
        Int(&m, n, c, "keep_models", 0, 63);
        if (n >= 0) s.keepModels.push_back(n);
      }
    }
  }
  ParseSurfaces(Field(sh, "surfaces"), s.surfaces, problems, c, "shape");
  if (const json::Value* ol = Field(sh, "outline")) {
    if (!IsArray(*ol)) c.Bad("\"outline\" must be a list of corners [[x, z], ...]");
    else {
      for (const json::Value& p : ol->items) {
        float v[2] = {};
        if (!Nums(&p, v, 2, c, "outline corner")) break;
        s.outline.push_back({v[0], v[1]});
      }
    }
  }
  if (s.outline.size() < 3) c.Bad("\"outline\" is needed: the floor's corners [[x, z], ...] (at least 3) in order round the room");
  if (s.outline.size() > 256) c.Bad("\"outline\" has more than 256 corners");
  if (const json::Value* fl = Field(sh, "floor")) {
    Ctx fc{problems, "shape floor"};
    if (!IsObject(*fl)) fc.Bad("must be a { ... } block");
    else {
      Known(*fl, {"surface", "y", "edge_shade", "edge_shade_width", "grid"}, fc);
      Num(Field(*fl, "grid"), s.floorGrid, fc, "grid", 1, 200);
      Str(Field(*fl, "surface"), s.floorSurface, fc, "surface");
      Num(Field(*fl, "y"), s.floorY, fc, "y");
      Num(Field(*fl, "edge_shade"), s.edgeShade, fc, "edge_shade", 0, 2);
      Num(Field(*fl, "edge_shade_width"), s.edgeShadeWidth, fc, "edge_shade_width", 0, 200);
    }
  }
  const auto bands = [](const json::Value& bl, std::vector<ShapeBand>& out, Ctx& wc) {
    if (!IsArray(bl)) { wc.Bad("\"bands\" must be a list [ { \"surface\": ..., \"to\": height }, ... ] from the floor up"); return; }
    float last = 0;
    for (const json::Value& b : bl.items) {
      if (!IsObject(b)) { wc.Bad("a band must be a { ... } block"); continue; }
      Known(b, {"surface", "to"}, wc);
      ShapeBand band;
      Str(Field(b, "surface"), band.surface, wc, "surface");
      if (!Field(b, "to")) wc.Bad("a band needs \"to\": the height its top reaches");
      Num(Field(b, "to"), band.to, wc, "to", 0.1f, 500);
      if (band.to <= last) wc.Bad("the bands must go up: each \"to\" higher than the one before");
      last = band.to;
      out.push_back(band);
    }
  };
  if (const json::Value* wl = Field(sh, "walls")) {
    Ctx wc{problems, "shape walls"};
    if (!IsObject(*wl)) wc.Bad("must be a { ... } block");
    else {
      Known(*wl, {"height", "front_height", "thickness", "bands", "top", "outside", "ends"}, wc);
      Num(Field(*wl, "height"), s.wallHeight, wc, "height", 1, 500);
      Num(Field(*wl, "front_height"), s.frontHeight, wc, "front_height", 0, 500);
      Num(Field(*wl, "thickness"), s.thickness, wc, "thickness", 0.1f, 50);
      Str(Field(*wl, "top"), s.topSurface, wc, "top");
      Str(Field(*wl, "outside"), s.outsideSurface, wc, "outside");
      Str(Field(*wl, "ends"), s.endsSurface, wc, "ends");
      if (const json::Value* bl = Field(*wl, "bands")) bands(*bl, s.bands, wc);
    }
  }
  const auto list = [&](const char* key, auto&& each) {
    const json::Value* v = Field(sh, key);
    if (v == nullptr) return;
    if (!IsArray(*v)) { c.Bad(std::string("\"") + key + "\" must be a list [ ... ]"); return; }
    size_t i = 0;
    for (const json::Value& item : v->items) {
      Ctx ic{problems, std::string("shape ") + key + " #" + std::to_string(i++)};
      if (!IsObject(item)) { ic.Bad("must be a { ... } block"); continue; }
      each(item, ic);
    }
  };
  list("doors", [&](const json::Value& o, Ctx& ic) {
    Known(o, {"at", "width", "exit", "step", "step_surface", "to", "entrance"}, ic);
    ShapeDoor d;
    if (!Field(o, "at")) ic.Bad("\"at\" is needed: [x, z], a point on a wall of the outline");
    Nums(Field(o, "at"), d.at, 2, ic, "at");
    Num(Field(o, "width"), d.width, ic, "width", 2, 500);
    Int(Field(o, "exit"), d.exit, ic, "exit", 0, 63);
    Num(Field(o, "step"), d.step, ic, "step", 0, 100);
    Str(Field(o, "step_surface"), d.stepSurface, ic, "step_surface");
    Str(Field(o, "to"), d.to, ic, "to");
    Int(Field(o, "entrance"), d.toEntrance, ic, "entrance", 0, 63);
    if (!d.to.empty() && d.exit < 0) ic.Bad("\"to\" needs an \"exit\": only an exit plane moved into the door leads somewhere");
    s.doors.push_back(d);
  });
  list("extra_walls", [&](const json::Value& o, Ctx& ic) {
    Known(o, {"line", "y", "height", "thickness", "bands", "top", "outside", "ends", "flip", "collide"}, ic);
    ShapeExtraWall w;
    if (!Field(o, "line")) ic.Bad("\"line\" is needed: [x0, z0, x1, z1]");
    Nums(Field(o, "line"), w.line, 4, ic, "line");
    if (std::hypot(w.line[2] - w.line[0], w.line[3] - w.line[1]) < 0.5f) ic.Bad("the line must be at least 0.5 long");
    if (Field(o, "y")) w.hasY = true, Num(Field(o, "y"), w.y, ic, "y", -500, 500);
    if (!Field(o, "height")) ic.Bad("\"height\" is needed");
    Num(Field(o, "height"), w.height, ic, "height", 0.5f, 500);
    if (Field(o, "thickness")) w.hasThickness = true, Num(Field(o, "thickness"), w.thickness, ic, "thickness", 0.1f, 50);
    if (const json::Value* bl = Field(o, "bands")) w.hasBands = true, bands(*bl, w.bands, ic);
    if (Field(o, "top")) w.hasTop = true, Str(Field(o, "top"), w.top, ic, "top");
    if (Field(o, "outside")) w.hasOutside = true, Str(Field(o, "outside"), w.outside, ic, "outside");
    if (Field(o, "ends")) w.hasEnds = true, Str(Field(o, "ends"), w.ends, ic, "ends");
    if (const json::Value* f = Field(o, "flip")) w.flip = f->kind == json::Value::Kind::Bool && f->boolean;
    if (const json::Value* f = Field(o, "collide")) w.collide = !(f->kind == json::Value::Kind::Bool && !f->boolean);
    s.extraWalls.push_back(w);
  });
  const auto area = [&](const json::Value& o, Ctx& ic, bool inlay) {
    Known(o, {"area", "circle", "surface", "y"}, ic);
    ShapeArea a;
    a.inlay = inlay;
    float v[4] = {};
    if (Field(o, "circle")) {
      if (Field(o, "area")) ic.Bad("give \"area\" or \"circle\", not both");
      float cc[3] = {};
      Nums(Field(o, "circle"), cc, 3, ic, "circle");
      if (!(cc[2] >= 0.5f)) ic.Bad("a circle's radius must be at least 0.5");
      a.circle = true, a.cx = cc[0], a.cz = cc[1], a.r = cc[2];
      a.x0 = cc[0] - cc[2], a.x1 = cc[0] + cc[2], a.z0 = cc[1] - cc[2], a.z1 = cc[1] + cc[2];
    } else {
      if (!Field(o, "area")) ic.Bad("\"area\" is needed: [x0, z0, x1, z1] (or \"circle\": [x, z, radius])");
      Nums(Field(o, "area"), v, 4, ic, "area");
      a.x0 = std::min(v[0], v[2]), a.x1 = std::max(v[0], v[2]), a.z0 = std::min(v[1], v[3]), a.z1 = std::max(v[1], v[3]);
    }
    Str(Field(o, "surface"), a.surface, ic, "surface");
    if (Field(o, "y")) a.hasY = true, Num(Field(o, "y"), a.y, ic, "y", -500, 500);
    if (inlay && a.surface.empty()) ic.Bad("an inlay needs a \"surface\"");
    s.ground.push_back(a);
  };
  list("ground", [&](const json::Value& o, Ctx& ic) { area(o, ic, false); });
  list("inlays", [&](const json::Value& o, Ctx& ic) { area(o, ic, true); });
}
}

std::string RecipeToJson(const RoomRecipe& r) {
  const auto f = [](float v) { return json::Number(std::round(double(v) * 1000.0) / 1000.0); };
  std::string s = "{\n  \"format\": \"xd-room\",\n  \"version\": 1,\n  \"name\": \"" + r.name + "\",\n  \"base\": \"" + r.base + "\"";
  if (!r.baseHash.empty()) s += ",\n  \"base_hash\": \"" + r.baseHash + "\"";
  if (r.baseTransform.given) s += ",\n  \"base_transform\": { \"mirror\": " + std::string(r.baseTransform.mirror ? "true" : "false") + ", \"scale\": " + f(r.baseTransform.scale) + ", \"turn\": " + f(r.baseTransform.turn) + ", \"at\": [" + f(r.baseTransform.at[0]) + ", " + f(r.baseTransform.at[1]) + ", " + f(r.baseTransform.at[2]) + "] }";
  const auto sep = [&](bool& first) { s += first ? "\n    " : ",\n    "; first = false; };
  if (!r.hide.empty()) {
    s += ",\n  \"hide\": [";
    bool first = true;
    for (const auto& h : r.hide) sep(first), s += "{ \"model\": " + std::to_string(h.model) + ", \"joint\": " + std::to_string(h.joint) + (h.children ? "" : ", \"children\": false") + " }";
    s += "\n  ]";
  }
  if (!r.move.empty()) {
    s += ",\n  \"move\": [";
    bool first = true;
    for (const auto& m : r.move) {
      sep(first);
      s += "{ \"model\": " + std::to_string(m.model) + ", \"joint\": " + std::to_string(m.joint) + ", \"by\": [" + f(m.by[0]) + ", " + f(m.by[1]) + ", " + f(m.by[2]) + "]";
      if (m.turn != 0) s += ", \"turn\": " + f(m.turn);
      if (m.record >= 0) s += ", \"collision\": { \"record\": " + std::to_string(m.record) + " }";
      if (m.hasArea) s += ", \"collision\": { \"area\": [" + f(m.area[0]) + ", " + f(m.area[1]) + ", " + f(m.area[2]) + ", " + f(m.area[3]) + "] }";
      s += " }";
    }
    s += "\n  ]";
  }
  if (!r.pieces.empty()) {
    s += ",\n  \"pieces\": [";
    bool first = true;
    for (const auto& p : r.pieces) {
      sep(first);
      if (!p.gltf.empty()) s += "{ \"gltf\": \"" + p.gltf + "\"" + (p.scale != 1 ? ", \"scale\": " + f(p.scale) : std::string()) + ", \"at\": [" + f(p.at[0]) + ", " + f(p.at[1]) + ", " + f(p.at[2]) + "]";
      else s += "{ \"from\": \"" + p.from + "\", \"model\": " + std::to_string(p.model) + ", \"joint\": " + std::to_string(p.joint) + ", \"at\": [" + f(p.at[0]) + ", " + f(p.at[1]) + ", " + f(p.at[2]) + "]" + (p.scale != 1 ? ", \"scale\": " + f(p.scale) : std::string());
      if (p.turn != 0) s += ", \"turn\": " + f(p.turn);
      if (p.mirror) s += ", \"mirror\": true";
      if (!p.scroll.empty()) {
        s += ", \"scroll\": {";
        for (size_t i = 0; i < p.scroll.size(); i++) s += (i ? ", \"" : " \"") + p.scroll[i].first + "\": [" + f(p.scroll[i].second[0]) + ", " + f(p.scroll[i].second[1]) + "]";
        s += " }";
      }
      if (p.collide != "none") s += ", \"collide\": \"" + p.collide + "\", \"height\": " + f(p.height);
      if (!p.hash.empty()) s += ", \"hash\": \"" + p.hash + "\"";
      s += " }";
    }
    s += "\n  ]";
  }
  if (!r.patches.empty()) {
    s += ",\n  \"patches\": [";
    bool first = true;
    for (const auto& p : r.patches) {
      sep(first);
      s += "{ \"from\": \"" + p.from + "\", \"model\": " + std::to_string(p.model) + ", \"joint\": " + std::to_string(p.joint);
      if (p.region == 0) s += ", \"area\": [" + f(p.area[0]) + ", " + f(p.area[1]) + ", " + f(p.area[2]) + ", " + f(p.area[3]) + "]";
      else if (p.region == 1) s += ", \"circle\": [" + f(p.circle[0]) + ", " + f(p.circle[1]) + ", " + f(p.circle[2]) + "]";
      else {
        s += p.region == 2 ? ", \"outline\": [" : ", \"at\": [";
        const size_t n = p.region == 2 ? p.outline.size() : p.at.size();
        for (size_t i = 0; i < n; i++) {
          s += std::string(i ? ", [" : "[") + f(p.region == 2 ? p.outline[i][0] : p.at[i][0]) + ", " + f(p.region == 2 ? p.outline[i][1] : p.at[i][1]);
          if (p.region == 3 && p.at[i][2] != 0) s += ", " + f(p.at[i][2]);
          s += "]";
        }
        s += "]";
      }
      s += ", \"spacing\": " + f(p.spacing) + ", \"jitter\": " + f(p.jitter) + ", \"y\": " + f(p.y) + ", \"scale\": " + f(p.scale) + ", \"scale_jitter\": " + f(p.scaleJitter);
      s += p.randomTurn ? std::string(", \"turn\": \"random\"") : ", \"turn\": " + f(p.turn);
      s += ", \"seed\": " + std::to_string(p.seed) + ", \"max\": " + std::to_string(p.max);
      if (p.mirror) s += ", \"mirror\": true";
      if (!p.hash.empty()) s += ", \"hash\": \"" + p.hash + "\"";
      s += " }";
    }
    s += "\n  ]";
  }
  if (!r.wallsAdd.empty() || !r.boxes.empty() || !r.wallsRemove.empty()) {
    s += ",\n  \"walls\": {";
    bool any = false;
    if (!r.wallsAdd.empty()) {
      s += "\n    \"add\": [";
      bool first = true;
      for (const auto& w : r.wallsAdd) {
        s += first ? "\n      " : ",\n      ", first = false;
        s += "{ \"line\": [" + f(w.x0) + ", " + f(w.z0) + ", " + f(w.x1) + ", " + f(w.z1) + "], \"y\": " + f(w.y) + ", \"height\": " + f(w.height) + (w.flip ? ", \"flip\": true" : "") + " }";
      }
      s += "\n    ]", any = true;
    }
    if (!r.boxes.empty()) {
      s += any ? ",\n    \"boxes\": [" : "\n    \"boxes\": [";
      bool first = true;
      for (const auto& b : r.boxes) {
        s += first ? "\n      " : ",\n      ", first = false;
        s += "{ \"cx\": " + f(b.cx) + ", \"cz\": " + f(b.cz) + ", \"sx\": " + f(b.hx * 2) + ", \"sz\": " + f(b.hz * 2) + ", \"y\": " + f(b.y) + ", \"height\": " + f(b.height) + " }";
      }
      s += "\n    ]", any = true;
    }
    if (!r.wallsRemove.empty()) {
      s += any ? ",\n    \"remove\": [" : "\n    \"remove\": [";
      bool first = true;
      for (const auto& a : r.wallsRemove) {
        s += first ? "\n      " : ",\n      ", first = false;
        s += "{ \"area\": [" + f(a.x0) + ", " + f(a.z0) + ", " + f(a.x1) + ", " + f(a.z1) + "] }";
      }
      s += "\n    ]";
    }
    s += "\n  }";
  }
  if (r.entrancesGiven) {
    s += ",\n  \"entrances\": [";
    bool first = true;
    for (const auto& e : r.entrances) sep(first), s += "{ \"x\": " + f(e.x) + ", \"y\": " + f(e.y) + ", \"z\": " + f(e.z) + ", \"angle\": " + f(e.angle) + (e.exitOf.empty() ? std::string() : ", \"exit_of\": \"" + e.exitOf + "\"") + " }";
    s += "\n  ]";
  }
  if (r.worldMap.given) {
    const auto q = [](const std::string& t) {
      std::string o = "\"";
      for (char ch : t) {
        if (ch == '"' || ch == '\\') o += '\\', o += ch;
        else if (ch == '\n') o += "\\n";
        else o += ch;
      }
      return o + "\"";
    };
    const auto& w = r.worldMap;
    s += ",\n  \"world_map\": { \"like\": " + q(w.like) + ", \"name\": " + q(w.name);
    if (!w.text.empty()) s += ", \"text\": " + q(w.text);
    if (w.picture == "render") {
      s += ", \"picture\": { \"camera\": { \"eye\": [" + f(w.pictureEye[0]) + ", " + f(w.pictureEye[1]) + ", " + f(w.pictureEye[2]) + "], \"at\": [" + f(w.pictureAt[0]) + ", " +
           f(w.pictureAt[1]) + ", " + f(w.pictureAt[2]) + "], \"fov\": " + f(w.pictureFov) + " } }";
    } else if (w.picture != "like") {
      s += ", \"picture\": " + q(w.picture);
    }
    if (!w.markerLike.empty() || !w.markerModel.empty() || w.markerScale != 1.f || w.markerColor[0] != 255 || w.markerColor[1] != 255 || w.markerColor[2] != 255) {
      s += ", \"marker\": { ";
      if (!w.markerLike.empty()) s += "\"like\": " + q(w.markerLike) + ", ";
      if (!w.markerModel.empty()) s += "\"model\": " + q(w.markerModel) + ", ";
      s += "\"scale\": " + f(w.markerScale) + ", \"color\": [" + std::to_string(w.markerColor[0]) + ", " + std::to_string(w.markerColor[1]) + ", " + std::to_string(w.markerColor[2]) + "] }";
    }
    s += ", \"offset\": [" + f(w.offset[0]) + ", " + f(w.offset[1]) + ", " + f(w.offset[2]) + "]";
    if (w.flag != 0) s += ", \"flag\": " + std::to_string(w.flag);
    s += " }";
  }
  if (r.solids.given) {
    s += ",\n  \"solids\": { \"surfaces\": {";
    bool first = true;
    for (const ShapeSurface& d : r.solids.surfaces) {
      s += std::string(first ? " " : ", ") + "\"" + d.name + "\": { \"from\": \"" + d.from + "\", \"model\": " + std::to_string(d.model) + ", \"joint\": " +
           std::to_string(d.joint) + ", \"mesh\": " + std::to_string(d.mesh);
      if (d.hasUv) s += ", \"uv\": [" + f(d.uv[0]) + ", " + f(d.uv[1]) + ", " + f(d.uv[2]) + ", " + f(d.uv[3]) + "]";
      if (d.hasSize) s += ", \"size\": [" + f(d.size[0]) + ", " + f(d.size[1]) + "]";
      if (d.hasColor) s += ", \"color\": [" + f(d.color[0]) + ", " + f(d.color[1]) + ", " + f(d.color[2]) + ", " + f(d.color[3]) + "]";
      if (d.turn) s += ", \"turn\": true";
      if (d.opaque) s += ", \"opaque\": true";
      s += " }";
      first = false;
    }
    s += " }, \"faces\": [";
    first = true;
    for (const auto& fc : r.solids.faces) {
      s += std::string(first ? "\n    " : ",\n    ") + "{ \"surface\": \"" + fc.surface + "\", \"points\": [";
      for (size_t i = 0; i < fc.points.size(); i++) s += std::string(i ? ", [" : "[") + f(fc.points[i][0]) + ", " + f(fc.points[i][1]) + ", " + f(fc.points[i][2]) + "]";
      s += "]";
      if (fc.hasU) s += ", \"u\": [" + f(fc.u[0]) + ", " + f(fc.u[1]) + ", " + f(fc.u[2]) + "]";
      if (fc.shade != 1) s += ", \"shade\": " + f(fc.shade);
      s += " }";
      first = false;
    }
    s += " ] }";
  }
  if (!r.exits.empty()) {
    s += ",\n  \"exits\": [";
    for (size_t i = 0; i < r.exits.size(); i++) {
      s += std::string(i ? ", " : " ") + "{ \"exit\": " + std::to_string(r.exits[i].exit) + ", \"to\": \"" + r.exits[i].to + "\", \"entrance\": " +
           std::to_string(r.exits[i].toEntrance) + " }";
    }
    s += " ]";
  }
  if (r.cameraGiven) {
    s += ",\n  \"camera\": [";
    bool first = true;
    for (const auto& c : r.camera) {
      sep(first);
      s += "{ \"kind\": " + std::to_string(c.kind) + ", \"x\": " + f(c.pos[0]) + ", \"y\": " + f(c.pos[1]) + ", \"z\": " + f(c.pos[2]) + ", \"distance\": " + f(c.distance) + ", \"height\": " + f(c.height) +
           ", \"rotY\": " + f(c.rotY) + ", \"radius\": " + f(c.radius) + ", \"ratio\": " + f(c.ratio) + ", \"angle\": " + f(c.angle) + ", \"pow\": " + f(c.powValue) + ", \"blend\": " + f(c.blendTime) +
           ", \"fov\": " + f(c.fov) + " }";
    }
    s += "\n  ]";
  }
  if (r.shape.given) {
    const RecipeShape& h = r.shape;
    s += ",\n  \"shape\": {\n    \"surfaces\": {";
    bool first = true;
    for (const ShapeSurface& sf : h.surfaces) {
      s += first ? "\n      " : ",\n      ", first = false;
      s += "\"" + sf.name + "\": { \"from\": \"" + sf.from + "\", \"model\": " + std::to_string(sf.model) + ", \"joint\": " + std::to_string(sf.joint);
      if (sf.mesh != 0) s += ", \"mesh\": " + std::to_string(sf.mesh);
      if (sf.hasUv) s += ", \"uv\": [" + f(sf.uv[0]) + ", " + f(sf.uv[1]) + ", " + f(sf.uv[2]) + ", " + f(sf.uv[3]) + "]";
      if (sf.hasSize) s += ", \"size\": [" + f(sf.size[0]) + ", " + f(sf.size[1]) + "]";
      if (sf.hasColor) s += ", \"color\": [" + f(sf.color[0]) + ", " + f(sf.color[1]) + ", " + f(sf.color[2]) + ", " + f(sf.color[3]) + "]";
      if (sf.turn) s += ", \"turn\": true";
      if (sf.opaque) s += ", \"opaque\": true";
      if (!sf.hash.empty()) s += ", \"hash\": \"" + sf.hash + "\"";
      s += " }";
    }
    s += "\n    },\n    \"outline\": [";
    for (size_t i = 0; i < h.outline.size(); i++) s += (i ? ", [" : "[") + f(h.outline[i][0]) + ", " + f(h.outline[i][1]) + "]";
    s += "],\n    \"floor\": { \"surface\": \"" + h.floorSurface + "\", \"y\": " + f(h.floorY) + ", \"edge_shade\": " + f(h.edgeShade) + ", \"edge_shade_width\": " + f(h.edgeShadeWidth) + " }";
    s += ",\n    \"walls\": { \"height\": " + f(h.wallHeight) + (h.frontHeight >= 0 ? ", \"front_height\": " + f(h.frontHeight) : std::string()) + ", \"thickness\": " + f(h.thickness);
    if (!h.topSurface.empty()) s += ", \"top\": \"" + h.topSurface + "\"";
    if (!h.outsideSurface.empty()) s += ", \"outside\": \"" + h.outsideSurface + "\"";
    if (!h.endsSurface.empty()) s += ", \"ends\": \"" + h.endsSurface + "\"";
    s += ", \"bands\": [";
    for (size_t i = 0; i < h.bands.size(); i++) s += std::string(i ? ", " : "") + "{ \"surface\": \"" + h.bands[i].surface + "\", \"to\": " + f(h.bands[i].to) + " }";
    s += "] }";
    if (!h.doors.empty()) {
      s += ",\n    \"doors\": [";
      for (size_t i = 0; i < h.doors.size(); i++) {
        const ShapeDoor& d = h.doors[i];
        s += std::string(i ? ", " : "") + "{ \"at\": [" + f(d.at[0]) + ", " + f(d.at[1]) + "], \"width\": " + f(d.width);
        if (d.exit >= 0) s += ", \"exit\": " + std::to_string(d.exit);
        if (d.step > 0) s += ", \"step\": " + f(d.step);
        if (!d.stepSurface.empty()) s += ", \"step_surface\": \"" + d.stepSurface + "\"";
        if (!d.to.empty()) s += ", \"to\": \"" + d.to + "\"" + (d.toEntrance != 0 ? ", \"entrance\": " + std::to_string(d.toEntrance) : std::string());
        s += " }";
      }
      s += "]";
    }
    for (int inl = 0; inl < 2; inl++) {
      bool first = true;
      for (const ShapeArea& g : h.ground) {
        if (g.inlay != (inl == 1)) continue;
        s += first ? (inl ? ",\n    \"inlays\": [" : ",\n    \"ground\": [") : ", ";
        first = false;
        s += g.circle ? "{ \"circle\": [" + f(g.cx) + ", " + f(g.cz) + ", " + f(g.r) + "]" : "{ \"area\": [" + f(g.x0) + ", " + f(g.z0) + ", " + f(g.x1) + ", " + f(g.z1) + "]";
        s += (g.surface.empty() ? std::string() : ", \"surface\": \"" + g.surface + "\"") + (g.hasY ? ", \"y\": " + f(g.y) : std::string()) + " }";
      }
      if (!first) s += "]";
    }
    if (!h.extraWalls.empty()) {
      s += ",\n    \"extra_walls\": [";
      for (size_t i = 0; i < h.extraWalls.size(); i++) {
        const ShapeExtraWall& w = h.extraWalls[i];
        s += std::string(i ? ", " : "") + "{ \"line\": [" + f(w.line[0]) + ", " + f(w.line[1]) + ", " + f(w.line[2]) + ", " + f(w.line[3]) + "], \"height\": " + f(w.height);
        if (w.hasY) s += ", \"y\": " + f(w.y);
        if (w.hasThickness) s += ", \"thickness\": " + f(w.thickness);
        if (w.hasBands) {
          s += ", \"bands\": [";
          for (size_t k = 0; k < w.bands.size(); k++) s += std::string(k ? ", " : "") + "{ \"surface\": \"" + w.bands[k].surface + "\", \"to\": " + f(w.bands[k].to) + " }";
          s += "]";
        }
        if (w.hasTop) s += ", \"top\": \"" + w.top + "\"";
        if (w.hasOutside) s += ", \"outside\": \"" + w.outside + "\"";
        if (w.hasEnds) s += ", \"ends\": \"" + w.ends + "\"";
        if (w.flip) s += ", \"flip\": true";
        if (!w.collide) s += ", \"collide\": false";
        s += " }";
      }
      s += "]";
    }
    if (!h.keepModels.empty()) {
      s += ",\n    \"keep_models\": [";
      for (size_t i = 0; i < h.keepModels.size(); i++) s += (i ? ", " : "") + std::to_string(h.keepModels[i]);
      s += "]";
    }
    s += "\n  }";
  }
  if (!r.effects.empty()) {
    s += ",\n  \"effects\": [";
    bool first = true;
    for (const auto& e : r.effects) {
      sep(first);
      s += "{ \"bank\": \"" + e.bank + "\"" + (e.file.empty() ? std::string() : ", \"file\": \"" + e.file + "\"") + ", \"id\": " + std::to_string(e.id) + ", \"at\": [" + f(e.at[0]) + ", " +
           f(e.at[1]) + ", " + f(e.at[2]) + "]" + (e.turn != 0 ? ", \"turn\": " + f(e.turn) : std::string()) + (e.loop ? std::string() : ", \"loop\": false") + " }";
    }
    s += "\n  ]";
  }
  return s + "\n}\n";
}

std::vector<uint8_t> EntranceBytes(const std::vector<RecipeEntrance>& e) {
  std::vector<uint8_t> out(e.size() * 16, 0);
  for (size_t i = 0; i < e.size(); i++) {
    uint8_t* p = out.data() + i * 16;
    const int a = int(std::lround(e[i].angle));
    p[0] = uint8_t((a >> 8) & 0xFF), p[1] = uint8_t(a & 0xFF);
    PutBeF(p + 4, e[i].x), PutBeF(p + 8, e[i].y), PutBeF(p + 12, e[i].z);
  }
  return out;
}

std::vector<uint8_t> CameraBytes(const std::vector<RecipeCamera>& c) {
  std::vector<uint8_t> out(c.size() * 0x34, 0);
  for (size_t i = 0; i < c.size(); i++) {
    uint8_t* p = out.data() + i * 0x34;
    p[0] = uint8_t(c[i].kind);
    const float v[11] = {c[i].pos[0], c[i].pos[1], c[i].pos[2], c[i].distance, c[i].height, c[i].rotY, c[i].radius, c[i].ratio, c[i].angle, c[i].powValue, c[i].blendTime};
    for (int k = 0; k < 11; k++) PutBeF(p + 4 + 4 * k, v[k]);
    PutBeF(p + 0x30, c[i].fov);
  }
  return out;
}

bool ApplyRecipe(const RoomRecipe& r, const RoomInputs& in, RoomOutputs& out, Problems& problems) {
  const size_t before = problems.size();
  out = RoomOutputs{};
  const auto bad = [&](const std::string& s) { problems.push_back("room \"" + r.name + "\": " + s); };
  HsdArchive map;
  if (!HsdParse(in.map.data(), in.map.size(), map, problems)) return false;
  SceneInfo scene;
  if (!HsdListScene(map, scene, problems)) return false;
  if (!r.baseHash.empty() && in.hashOf) {
    const std::string h = in.hashOf(in.map);
    if (h != r.baseHash) bad("the base room's map is not the one the recipe was made for (its hash is " + h + ", the recipe says " + r.baseHash + "): a different disc version?");
  }
  Ccd ccd;
  std::string why;
  const bool noCollision = in.collision.empty();
  if (!noCollision && !CcdRead(in.collision.data(), in.collision.size(), ccd, why)) {
    bad("the base room's collision can not be read (" + why + ")");
    return false;
  }
  if (noCollision) out.report.push_back("the base room has no collision (a battle stage): only its map is made; walls, boxes and exits are left out");
  const auto joint = [&](int model, int j, const char* what) -> const JointInfo* {
    if (model < 0 || size_t(model) >= scene.models.size()) {
      bad(std::string(what) + ": the base map has " + std::to_string(scene.models.size()) + " model(s); there is no model " + std::to_string(model));
      return nullptr;
    }
    const ModelInfo& m = scene.models[size_t(model)];
    if (j < 0 || size_t(j) >= m.joints.size()) {
      bad(std::string(what) + ": model " + std::to_string(model) + " has " + std::to_string(m.joints.size()) + " joints; there is no joint " + std::to_string(j));
      return nullptr;
    }
    return &m.joints[size_t(j)];
  };
  char line[300];
  if (r.baseTransform.given && !r.shape.given) {
    const RoomRecipe::BaseTransform& t = r.baseTransform;
    const float a = t.turn * 3.14159265358979f / 180.f, ca = std::cos(a), sa = std::sin(a), k = t.scale;
    int tops = 0;
    for (const ModelInfo& m : scene.models) {
      for (const JointInfo& j : m.joints) {
        if (j.parent >= 0) continue;
        if (std::fabs(j.rot[0]) > 1e-4f || std::fabs(j.rot[2]) > 1e-4f) {
          bad("base_transform: a top joint of the base map is turned about x or z; only rooms whose top joints turn about y can be transformed");
          continue;
        }
        if (t.mirror) HsdMirrorX(map, j.offset);
        const float sx = map.F32(j.offset + 0x20), sy = map.F32(j.offset + 0x24), sz = map.F32(j.offset + 0x28);
        HsdSetScale(map, j.offset, sx * k, sy * k, sz * k);
        float x = (t.mirror ? -j.trans[0] : j.trans[0]) * k, z = j.trans[2] * k;
        HsdSetTranslation(map, j.offset, x * ca + z * sa + t.at[0], j.trans[1] * k + t.at[1], -x * sa + z * ca + t.at[2]);
        map.SetF32(j.offset + 0x18, (t.mirror ? -j.rot[1] : j.rot[1]) + a);
        tops++;
      }
    }
    size_t tris = 0;
    for (CcdRecord& rec : ccd.records) {
      for (int kind = 0; kind < kCcdKinds; kind++) {
        for (CcdTri& tr : rec.block[kind].tris) {
          for (int i = 0; i < 3; i++) {
            const float x = (t.mirror ? -tr.v[i * 3] : tr.v[i * 3]) * k, z = tr.v[i * 3 + 2] * k;
            tr.v[i * 3] = x * ca + z * sa + t.at[0], tr.v[i * 3 + 1] = tr.v[i * 3 + 1] * k + t.at[1], tr.v[i * 3 + 2] = -x * sa + z * ca + t.at[2];
          }
          const float nx = t.mirror ? -tr.n[0] : tr.n[0], nz = tr.n[2];
          tr.n[0] = nx * ca + nz * sa, tr.n[2] = -nx * sa + nz * ca;
          if (t.mirror) {
            for (int c = 0; c < 3; c++) std::swap(tr.v[3 + c], tr.v[6 + c]);
            if (kind == kCcdHit || kind == kCcdHit34) {
              const uint16_t e = uint16_t((tr.tail[0] << 8) | tr.tail[1]);
              const uint16_t f2 = uint16_t((e & ~5u) | ((e & 1u) << 2) | ((e >> 2) & 1u));
              tr.tail[0] = uint8_t(f2 >> 8), tr.tail[1] = uint8_t(f2);
            }
          }
          tris++;
        }
      }
    }
    std::snprintf(line, sizeof line, "the base room transformed (mirror %s, scale %g, turn %g, at %g %g %g): %d top joint(s), %zu collision triangle(s)",
                  t.mirror ? "yes" : "no", double(k), double(t.turn), double(t.at[0]), double(t.at[1]), double(t.at[2]), tops, tris);
    out.report.push_back(line);
  } else if (r.baseTransform.given) {
    bad("base_transform: not together with \"shape\" (a room of its own shape hides the base's models and replaces its collision)");
  }
  if (!r.exits.empty() && !r.shape.given) {
    std::vector<size_t> exitRecords;
    for (size_t i = 0; i < ccd.records.size(); i++) {
      if (ccd.records[i].block[kCcdThru].present && !ccd.records[i].block[kCcdThru].tris.empty()) exitRecords.push_back(i);
    }
    out.doorExitIds.assign(r.exits.size(), {});
    for (size_t di = 0; di < r.exits.size(); di++) {
      const ShapeDoor& d = r.exits[di];
      if (size_t(d.exit) >= exitRecords.size()) {
        bad("exits #" + std::to_string(di) + " names exit " + std::to_string(d.exit) + "; the base room has " + std::to_string(exitRecords.size()) + " exit plane record(s)");
        continue;
      }
      for (const CcdTri& t : ccd.records[exitRecords[size_t(d.exit)]].block[kCcdThru].tris) {
        const uint16_t id = uint16_t(t.tail[2] << 8 | t.tail[3]);
        auto& ids = out.doorExitIds[di];
        if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
      }
      std::snprintf(line, sizeof line, "exit %d (collision record %zu, %zu mark(s)) leads to %s", d.exit, exitRecords[size_t(d.exit)], out.doorExitIds[di].size(), d.to.c_str());
      out.report.push_back(line);
    }
  }
  for (const RecipeHide& h : r.hide) {
    const JointInfo* j = joint(h.model, h.joint, "hide");
    if (j == nullptr) continue;
    const int n = HsdHideJoint(map, j->offset, h.children);
    std::snprintf(line, sizeof line, "hid joint %d of model %d (%d mesh list%s cleared)", h.joint, h.model, n, n == 1 ? "" : "s");
    out.report.push_back(line);
  }
  for (const RecipeMove& m : r.move) {
    const JointInfo* j = joint(m.model, m.joint, "move");
    if (j == nullptr) continue;
    HsdSetTranslation(map, j->offset, j->trans[0] + m.by[0], j->trans[1] + m.by[1], j->trans[2] + m.by[2]);
    if (m.turn != 0) HsdAddTurnY(map, j->offset, m.turn);
    size_t moved = 0;
    if (m.record >= 0) {
      if (size_t(m.record) >= ccd.records.size()) {
        bad("move: the collision has " + std::to_string(ccd.records.size()) + " record(s); there is no record " + std::to_string(m.record));
      } else {
        CcdRecord& rec = ccd.records[size_t(m.record)];
        float cx = 0, cz = 0;
        size_t n = 0;
        for (const CcdBlock& b : rec.block) {
          for (const CcdTri& t : b.tris) cx += t.v[0] + t.v[3] + t.v[6], cz += t.v[2] + t.v[5] + t.v[8], n += 3;
        }
        if (n != 0) cx /= float(n), cz /= float(n);
        CcdTransform(rec, 0, -cx, 0, -cz);
        CcdTransform(rec, m.turn, cx + m.by[0], m.by[1], cz + m.by[2]);
        for (const CcdBlock& b : rec.block) moved += b.tris.size();
      }
    } else if (m.hasArea) {
      const float x0 = std::min(m.area[0], m.area[2]), x1 = std::max(m.area[0], m.area[2]), z0 = std::min(m.area[1], m.area[3]), z1 = std::max(m.area[1], m.area[3]);
      const float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
      for (CcdRecord& rec : ccd.records) {
        for (int kind = 0; kind < kCcdKinds; kind++) {
          if (kind == kCcdSun || kind == kCcdThru || kind == kCcdCheck) continue;
          for (CcdTri& t : rec.block[kind].tris) {
            bool inside = true;
            for (int i = 0; i < 3; i++) inside = inside && t.v[i * 3] >= x0 - 0.01f && t.v[i * 3] <= x1 + 0.01f && t.v[i * 3 + 2] >= z0 - 0.01f && t.v[i * 3 + 2] <= z1 + 0.01f;
            if (!inside) continue;
            CcdRecord tmp;
            tmp.block[0].present = true;
            tmp.block[0].tris.push_back(t);
            CcdTransform(tmp, 0, -cx, 0, -cz);
            CcdTransform(tmp, m.turn, cx + m.by[0], m.by[1], cz + m.by[2]);
            t = tmp.block[0].tris[0];
            moved++;
          }
        }
      }
    }
    std::snprintf(line, sizeof line, "moved joint %d of model %d by (%g, %g, %g)%s%s", m.joint, m.model, m.by[0], m.by[1], m.by[2], m.turn != 0 ? " and turned it" : "",
                  moved != 0 ? (", with " + std::to_string(moved) + " collision triangle(s)").c_str() : "");
    out.report.push_back(line);
  }
  std::map<std::string, std::vector<uint8_t>> sources;
  struct ParsedSource { HsdArchive arc; SceneInfo scene; };
  std::map<std::string, ParsedSource> parsedSources;
  HsdPieceCache pieceCache;
  std::vector<RecipeBox> pendingBoxes;
  std::vector<std::array<float, 9>> pendingTris;
  std::map<std::string, MeshModel> parts;
  std::map<std::string, std::string> hashes;
  for (const ShapeSurface& f : r.shape.surfaces) if (!f.hash.empty()) hashes[f.from] = f.hash;
  for (const ShapeSurface& f : r.solids.surfaces) if (!f.hash.empty()) hashes[f.from] = f.hash;
  const auto getSource = [&](const std::string& name) -> ShapeSource {
      auto parsed = parsedSources.find(name);
      if (parsed == parsedSources.end()) {
        std::vector<uint8_t> bytes;
        if (name == r.base) bytes = in.map;
        else if (!in.sourceMap || !in.sourceMap(name, bytes)) return {};
        if (hashes.count(name) && in.hashOf && in.hashOf(bytes) != hashes[name]) {
          bad("shape: the room " + name + "'s map is not the one the recipe was made for (a different disc version?)");
          return {};
        }
        ParsedSource ps;
        std::vector<std::string> sp;
        if (!HsdParse(bytes.data(), bytes.size(), ps.arc, sp) || !HsdListScene(ps.arc, ps.scene, sp)) return {};
        sources.emplace(name, std::move(bytes));
        parsed = parsedSources.emplace(name, std::move(ps)).first;
      }
      return {&parsed->second.arc, &parsed->second.scene};
    };
  if (r.shape.given) {
    uint32_t added = 0;
    if (BuildShape(r.shape, map, scene, ccd, getSource, out.report, problems, &pieceCache, &added, &out.doorExitIds)) out.textureBytesAdded += added;
    for (std::string& s : problems) if (s.rfind("shape: ", 0) == 0) s = "room \"" + r.name + "\": " + s;
  }
  if (r.solids.given) {
    uint32_t added = 0;
    if (BuildSolids(r.solids, map, getSource, out.report, problems, &pieceCache, &added)) out.textureBytesAdded += added;
    for (std::string& s : problems) if (s.rfind("solids: ", 0) == 0) s = "room \"" + r.name + "\": " + s;
  }
  for (const RecipePiece& p : r.pieces) {
    if (!p.gltf.empty()) {
      const std::string what = "own model " + p.gltf;
      auto pit = parts.find(p.gltf);
      if (pit == parts.end()) {
        std::vector<uint8_t> bytes;
        if (!in.readPart || !in.readPart(p.gltf, bytes)) {
          bad(what + ": the file is not in the room's folder");
          continue;
        }
        MeshModel mm;
        std::string why;
        if (!GltfRead(bytes.data(), bytes.size(), mm, why)) {
          bad(what + ": " + why);
          continue;
        }
        pit = parts.emplace(p.gltf, std::move(mm)).first;
      }
      std::string problem;
      uint32_t added = 0;
      std::vector<MeshScroll> scrolls;
      for (const auto& sc : p.scroll) scrolls.push_back(MeshScroll{sc.first, sc.second[0], sc.second[1]});
      std::vector<std::string> notes;
      const bool built = HsdAddMeshModel(map, pit->second, p.scale, p.turn, p.at[0], p.at[1], p.at[2], problem, nullptr, &added, scrolls.empty() ? nullptr : &scrolls, &notes);
      for (const std::string& n : notes) out.report.push_back(what + ": " + n);
      if (!built) {
        bad(what + ": " + problem);
        continue;
      }
      out.pieces++;
      out.textureBytesAdded += added;
      size_t ntri = 0;
      for (const MeshPrim& mp : pit->second.prims) ntri += mp.idx.size() / 3;
      std::snprintf(line, sizeof line, "added your model %s at (%g, %g, %g): %zu triangles, %u bytes", p.gltf.c_str(), p.at[0], p.at[1], p.at[2], ntri, added);
      out.report.push_back(line);
      if (p.collide != "none") {
        const auto tris = MeshWorldTriangles(pit->second, p.scale, p.turn, p.at[0], p.at[1], p.at[2]);
        if (p.collide == "mesh") {
          pendingTris.insert(pendingTris.end(), tris.begin(), tris.end());
        } else {
          float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
          for (const auto& t : tris) {
            for (int i = 0; i < 3; i++) {
              for (int k = 0; k < 3; k++) lo[k] = std::min(lo[k], t[size_t(i * 3 + k)]), hi[k] = std::max(hi[k], t[size_t(i * 3 + k)]);
            }
          }
          const float h = p.height > 0 ? p.height : std::max(hi[1] - lo[1], 2.f);
          pendingBoxes.push_back({(lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2, (hi[0] - lo[0]) / 2, (hi[2] - lo[2]) / 2, lo[1], h});
          std::snprintf(line, sizeof line, "  its collision: a box %.1f x %.1f around (%.1f, %.1f), %.1f high", hi[0] - lo[0], hi[2] - lo[2], (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2, h);
          out.report.push_back(line);
        }
      }
      continue;
    }
    const std::string what = "piece from " + p.from + " (model " + std::to_string(p.model) + ", joint " + std::to_string(p.joint) + ")";
    if (!in.sourceMap) {
      bad(what + ": this tool can not read other rooms");
      continue;
    }
    auto it = sources.find(p.from);
    if (it == sources.end()) {
      std::vector<uint8_t> bytes;
      if (!in.sourceMap(p.from, bytes)) {
        bad(what + ": no room of the disc is called " + p.from);
        continue;
      }
      it = sources.emplace(p.from, std::move(bytes)).first;
    }
    if (!p.hash.empty() && in.hashOf && in.hashOf(it->second) != p.hash) {
      bad(what + ": that room's map is not the one the recipe was made for (a different disc version?)");
      continue;
    }
    auto parsed = parsedSources.find(p.from);
    if (parsed == parsedSources.end()) {
      ParsedSource ps;
      std::vector<std::string> sp;
      if (!HsdParse(it->second.data(), it->second.size(), ps.arc, sp) || !HsdListScene(ps.arc, ps.scene, sp)) {
        bad(what + ": the source map can not be read" + (sp.empty() ? "" : " (" + sp[0] + ")"));
        continue;
      }
      parsed = parsedSources.emplace(p.from, std::move(ps)).first;
    }
    const HsdArchive& src = parsed->second.arc;
    const SceneInfo& ss = parsed->second.scene;
    if (p.model < 0 || size_t(p.model) >= ss.models.size() || p.joint < 0 || size_t(p.joint) >= ss.models[size_t(p.model)].joints.size()) {
      bad(what + ": no such model or joint in that room");
      continue;
    }
    std::string problem;
    uint32_t added = 0;
    const uint32_t pieceRoot = ss.models[size_t(p.model)].joints[size_t(p.joint)].offset;
    float lo[3] = {}, hi[3] = {};
    const bool haveBounds = HsdSubtreeBounds(src, pieceRoot, lo, hi);
    const float ta = p.turn * 3.14159265358979f / 180.f, tc = std::cos(ta), ts = std::sin(ta);
    float place[3] = {p.at[0], p.at[1], p.at[2]};
    const float k = p.scale;
    if (haveBounds) {
      for (int a = 0; a < 3; a++) lo[a] *= k, hi[a] *= k;
      if (p.mirror) { const float l = lo[0]; lo[0] = -hi[0], hi[0] = -l; }
      const float mx = (lo[0] + hi[0]) / 2, mz = (lo[2] + hi[2]) / 2;
      place[0] = p.at[0] - (mx * tc + mz * ts), place[1] = p.at[1] - lo[1], place[2] = p.at[2] - (-mx * ts + mz * tc);
    }
    uint32_t newRoot = 0;
    if (!HsdAddPiece(map, src, pieceRoot, place[0], place[1], place[2], p.turn, problem, &newRoot, &added, &pieceCache)) {
      bad(what + ": " + problem);
      continue;
    }
    if (k != 1.f) HsdSetScale(map, newRoot, map.F32(newRoot + 0x20) * k, map.F32(newRoot + 0x24) * k, map.F32(newRoot + 0x28) * k);
    if (p.mirror) HsdMirrorX(map, newRoot);
    out.pieces++;
    out.textureBytesAdded += added;
    std::snprintf(line, sizeof line, "added a piece from %s (model %d, joint %d) at (%g, %g, %g): %u bytes", p.from.c_str(), p.model, p.joint, p.at[0], p.at[1], p.at[2], added);
    out.report.push_back(line);
    if (p.collide == "mesh") {
      bad(what + ": \"collide\": \"mesh\" is not built yet; use \"box\" (a box round the piece) or \"none\" and your own walls");
    } else if (p.collide == "box") {
      if (!haveBounds) {
        bad(what + ": no vertices could be read from the piece, so no box can be made round it; use \"collide\": \"none\"");
      } else {
        float x0 = 1e30f, x1 = -1e30f, z0 = 1e30f, z1 = -1e30f;
        const float mx = (lo[0] + hi[0]) / 2, mz = (lo[2] + hi[2]) / 2;
        for (int k = 0; k < 4; k++) {
          const float x = ((k & 1) ? hi[0] : lo[0]) - mx, z = ((k & 2) ? hi[2] : lo[2]) - mz;
          const float rx = x * tc + z * ts, rz = -x * ts + z * tc;
          x0 = std::min(x0, rx), x1 = std::max(x1, rx), z0 = std::min(z0, rz), z1 = std::max(z1, rz);
        }
        const float h = p.height > 0 ? p.height : std::max(hi[1] - lo[1], 2.f);
        pendingBoxes.push_back({p.at[0], p.at[2], (x1 - x0) / 2, (z1 - z0) / 2, p.at[1], h});
        std::snprintf(line, sizeof line, "  its collision: a box %.1f x %.1f around (%.1f, %.1f), %.1f high", x1 - x0, z1 - z0, p.at[0], p.at[2], h);
        out.report.push_back(line);
      }
    }
  }
  for (size_t pi = 0; pi < r.patches.size(); pi++) {
    const RecipePatch& p = r.patches[pi];
    const std::string what = "patch #" + std::to_string(pi) + " (" + p.from + " model " + std::to_string(p.model) + ", joint " + std::to_string(p.joint) + ")";
    if (!in.sourceMap) { bad(what + ": this tool can not read other rooms"); continue; }
    auto it = sources.find(p.from);
    if (it == sources.end()) {
      std::vector<uint8_t> bytes;
      if (!in.sourceMap(p.from, bytes)) { bad(what + ": no room of the disc is called " + p.from); continue; }
      it = sources.emplace(p.from, std::move(bytes)).first;
    }
    if (!p.hash.empty() && in.hashOf && in.hashOf(it->second) != p.hash) { bad(what + ": that room's map is not the one the recipe was made for (a different disc version?)"); continue; }
    auto parsed = parsedSources.find(p.from);
    if (parsed == parsedSources.end()) {
      ParsedSource ps;
      std::vector<std::string> sp;
      if (!HsdParse(it->second.data(), it->second.size(), ps.arc, sp) || !HsdListScene(ps.arc, ps.scene, sp)) { bad(what + ": the source map can not be read"); continue; }
      parsed = parsedSources.emplace(p.from, std::move(ps)).first;
    }
    const SceneInfo& ss = parsed->second.scene;
    if (size_t(p.model) >= ss.models.size() || size_t(p.joint) >= ss.models[size_t(p.model)].joints.size()) { bad(what + ": no such model or joint in that room"); continue; }
    const uint32_t pieceRoot = ss.models[size_t(p.model)].joints[size_t(p.joint)].offset;
    float lo[3] = {}, hi[3] = {};
    const bool haveBounds = HsdSubtreeBounds(parsed->second.arc, pieceRoot, lo, hi);
    if (haveBounds && p.mirror) { const float l = lo[0]; lo[0] = -hi[0], hi[0] = -l; }
    std::vector<std::array<float, 5>> places;
    for (const auto& q : PatchPlaces(p)) {
      const float ta = q[2] * 3.14159265358979f / 180.f, tc = std::cos(ta), ts = std::sin(ta), k = q[3];
      float x = q[0], y = p.y, z = q[1];
      if (haveBounds) {
        const float mx = (lo[0] + hi[0]) / 2 * k, mz = (lo[2] + hi[2]) / 2 * k;
        x -= mx * tc + mz * ts, y -= lo[1] * k, z -= -mx * ts + mz * tc;
      }
      places.push_back({x, y, z, q[2], k});
    }
    std::string problem;
    uint32_t added = 0;
    if (!HsdAddCopies(map, parsed->second.arc, pieceRoot, places, problem, &added, &pieceCache, p.mirror)) { bad(what + ": " + problem); continue; }
    out.pieces++;
    out.textureBytesAdded += added;
    std::snprintf(line, sizeof line, "%s: %zu copies in one model, %u bytes", what.c_str(), places.size(), added);
    out.report.push_back(line);
  }
  if (!r.effects.empty()) {
    const auto lower = [](std::string s) {
      for (char& ch : s) ch = char(std::tolower(static_cast<unsigned char>(ch)));
      return s;
    };
    const RecipeEffect& e0 = r.effects[0];
    bool oneFile = true;
    for (const RecipeEffect& e : r.effects) oneFile = oneFile && lower(e.bank) == lower(e0.bank) && lower(e.file) == lower(e0.file);
    std::vector<RoomInputs::NamedFile> files;
    const RoomInputs::NamedFile* chosen = nullptr;
    if (!oneFile) {
      bad("effects: all effects of a room come from ONE particle file (the game gives a room one); these name more than one (\"bank\" / \"file\")");
    } else if (!in.particleFiles || !in.particleFiles(e0.bank, files)) {
      bad("effects: \"" + e0.bank + "\" is not a room (archive) of the disc");
    } else if (files.empty()) {
      bad("effects: the room " + e0.bank + " has no particle file");
    } else {
      std::string names;
      for (const auto& f : files) names += (names.empty() ? "" : ", ") + f.first;
      if (!e0.file.empty()) {
        for (const auto& f : files) if (lower(f.first) == lower(e0.file)) chosen = &f;
        if (chosen == nullptr) bad("effects: the room " + e0.bank + " has no particle file \"" + e0.file + "\" (it has: " + names + ")");
      } else {
        bool allSame = true;
        for (const auto& f : files) allSame = allSame && f.second == files[0].second;
        if (allSame) chosen = &files[0];
        else bad("effects: the room " + e0.bank + " has " + std::to_string(files.size()) + " particle files (" + names + "): say which with \"file\"");
      }
    }
    ParticleBankInfo info;
    if (chosen != nullptr) {
      std::string why;
      if (!ParticleBankRead(chosen->second.data(), chosen->second.size(), info, why)) {
        bad("effects: the particle file " + chosen->first + " of " + e0.bank + " can not be used (" + why + ")");
        chosen = nullptr;
      }
    }
    if (chosen != nullptr) {
      std::vector<HsdParticleJoint> joints;
      std::string ids;
      for (const ParticleGenerator& g : info.generators) ids += (ids.empty() ? "" : ", ") + std::to_string(g.id);
      size_t k = 0;
      for (const RecipeEffect& e : r.effects) {
        const std::string what = "effects #" + std::to_string(k++);
        const ParticleGenerator* g = info.Find(e.id);
        if (g == nullptr) {
          bad(what + ": the particle file " + chosen->first + " of " + e0.bank + " has no effect " + std::to_string(e.id) + " (it has: " + ids + ")");
          continue;
        }
        if (e.loop && g->genLife != 0) {
          bad(what + ": effect " + std::to_string(e.id) + " of " + chosen->first + " stops by itself after " + std::to_string(g->genLife) +
              " frames (a one-time effect); with \"loop\": false it is placed anyway and plays once when the room is entered");
          continue;
        }
        joints.push_back({e.id, e.at[0], e.at[1], e.at[2], e.turn});
      }
      bool baseHasIt = false;
      std::string baseNames;
      for (const auto& f : in.baseParticleFiles) {
        baseNames += (baseNames.empty() ? "" : ", ") + f.first;
        baseHasIt = f.second == chosen->second;
      }
      if (problems.size() == before) {
        std::string problem;
        uint32_t added = 0;
        if (!in.baseParticleFiles.empty() && !baseHasIt) {
          int emptied = 0;
          for (const ModelInfo& m : scene.models) {
            for (const JointInfo& j : m.joints) {
              if (!(j.flags & 0x20) || map.U32(j.offset + 0x10) == 0) continue;
              map.SetU32(j.offset + 0x10, 0);
              map.RemoveSlot(j.offset + 0x10);
              emptied++;
            }
          }
          std::snprintf(line, sizeof line, "the base room's own particle file (%s) is replaced by %s: its %d effect joint(s) are emptied", baseNames.c_str(), chosen->first.c_str(), emptied);
          out.report.push_back(line);
        }
        int host = -1;
        if (!HsdAddParticleModel(map, joints, problem, &added, &host)) {
          bad("effects: " + problem);
        } else {
          out.effects = int(joints.size());
          if (!baseHasIt) out.particleBank = chosen->second, out.particleBankName = chosen->first;
          std::snprintf(line, sizeof line, "placed %zu effect(s) of the particle file %s of %s (joints after the last of model %d of the map, %u bytes)%s", joints.size(), chosen->first.c_str(),
                        e0.bank.c_str(), host, added, baseHasIt ? "; the base room's own copy of that file is used" : "");
          out.report.push_back(line);
          if (!baseHasIt) {
            std::snprintf(line, sizeof line, "  the room's archive gets the particle file %s (%zu bytes)%s", chosen->first.c_str(), chosen->second.size(),
                          in.baseParticleFiles.empty() ? "" : " in place of the base room's last one");
            out.report.push_back(line);
          }
        }
      }
    }
  }
  size_t removed = 0;
  for (const RecipeArea& a : r.wallsRemove) removed += CcdRemoveHitIn(ccd, a.x0, a.z0, a.x1, a.z1);
  if (!r.wallsRemove.empty()) out.report.push_back("removed " + std::to_string(removed) + " wall triangle(s)");
  std::vector<RecipeBox> allBoxes = r.boxes;
  allBoxes.insert(allBoxes.end(), pendingBoxes.begin(), pendingBoxes.end());
  if (!noCollision && (!r.wallsAdd.empty() || !allBoxes.empty() || !pendingTris.empty())) {
    size_t best = 0, bestN = 0;
    bool found = false;
    for (size_t i = 0; i < ccd.records.size(); i++) {
      if (ccd.records[i].block[kCcdHit].present && (!found || ccd.records[i].block[kCcdHit].tris.size() > bestN)) best = i, bestN = ccd.records[i].block[kCcdHit].tris.size(), found = true;
    }
    if (!found) {
      if (ccd.records.size() >= kCcdMaxRecords) bad("walls: the collision already has 64 records");
      else ccd.records.push_back(CcdNewRecord()), best = ccd.records.size() - 1;
    }
    CcdRecord& rec = ccd.records[best];
    for (const RecipeWall& w : r.wallsAdd) CcdAddWall(rec, w.x0, w.z0, w.x1, w.z1, w.y, w.y + w.height, w.flip);
    for (const RecipeBox& b : allBoxes) CcdAddBox(rec, b.cx, b.cz, b.hx, b.hz, b.y, b.y + b.height);
    out.report.push_back("added " + std::to_string(r.wallsAdd.size()) + " wall(s) and " + std::to_string(allBoxes.size()) + " box(es) to collision record " + std::to_string(best));
    if (!pendingTris.empty()) {
      if (!rec.block[kCcdWalk].present) rec.block[kCcdWalk].present = true;
      const MeshCollisionCount mc = CcdAddMeshTriangles(rec, pendingTris);
      out.report.push_back("added the collision of your model(s) to record " + std::to_string(best) + ": " + std::to_string(mc.walls) + " wall triangle(s), " + std::to_string(mc.floor) +
                           " ground triangle(s)" + (mc.skipped != 0 ? ", " + std::to_string(mc.skipped) + " empty one(s) left out" : std::string()));
    }
  }
  if (problems.size() != before) return false;
  out.map = HsdWrite(map);
  if (!noCollision) out.collision = CcdWrite(ccd);
  std::vector<std::string> v;
  if (!HsdValidateMap(out.map.data(), out.map.size(), v) || (!noCollision && !CcdValidate(out.collision.data(), out.collision.size(), v))) {
    for (const std::string& s : v) bad("the result is not usable: " + s);
    return false;
  }
  out.mapBytes = uint32_t(out.map.size()), out.collisionBytes = uint32_t(out.collision.size());
  if (in.maxArchiveBytes != 0 && in.baseArchiveBytes != 0) {
    const uint64_t total = uint64_t(in.baseArchiveBytes) + out.map.size() + out.collision.size() + out.particleBank.size();
    if (total > in.maxArchiveBytes) {
      bad("the room would be " + std::to_string(total) + " bytes; the largest room of the game is " + std::to_string(in.maxArchiveBytes) + " (too much for the game's memory)");
      return false;
    }
  }
  if (r.worldMap.given && !r.worldMap.markerModel.empty()) {
    const std::string what = "\"world_map\": \"marker\": \"model\": " + r.worldMap.markerModel;
    std::vector<uint8_t> bytes;
    MeshModel mm;
    std::string why;
    if (!in.readPart || !in.readPart(r.worldMap.markerModel, bytes)) {
      bad(what + ": the file is not in the room's folder");
      return false;
    }
    if (!GltfRead(bytes.data(), bytes.size(), mm, why) || !HsdMakeModelArchive(mm, 1.f, out.markerArchive, why)) {
      bad(what + ": " + why);
      out.markerArchive.clear();
      return false;
    }
    size_t ntri = 0;
    for (const MeshPrim& mp : mm.prims) ntri += mp.idx.size() / 3;
    std::snprintf(line, sizeof line, "the world map marker's own model %s: %zu triangles, %zu bytes", r.worldMap.markerModel.c_str(), ntri, out.markerArchive.size());
    out.report.push_back(line);
  }
  return true;
}

}
