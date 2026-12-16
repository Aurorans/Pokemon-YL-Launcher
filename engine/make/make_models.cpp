#include <cstring>
#include <map>
#include <stdexcept>

#include "disc_textures.h"
#include "hd_textures.h"
#include "make_internal.h"
#include "pbr_body_swap.h"
#include "pbr_model_graft.h"
#include "pbr_portrait_compose.h"

namespace engine::make::detail {
namespace {

using pbr::swap::Bytes;
namespace pp = pbr::portrait;

const Value* Req(const Value& t, const char* fn, const char* name, Value::Kind kind, std::string& error) {
  const Value* v = Field(t, name);
  if (v == nullptr || v->kind != kind) {
    error = std::string(fn) + ": the field \"" + name + "\" is missing or of the wrong kind";
    return nullptr;
  }
  return v;
}

pp::Picture Blob(const std::string& s) { return pp::read_blob(FromBytes(s)); }

}

void RegisterModelTools(engine::script::Host& host, ToolHost& tools) {
  ToolHost* th = &tools;

  host.SetApi("model_retarget", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    if (a.empty() || a[0].kind != Value::Kind::Table) {
      error = "model_retarget: give a table {body, body_name, donor, donor_key, attach, scale, jobs}";
      return Value();
    }
    const Value& t = a[0];
    const Value *body = Req(t, "model_retarget", "body", Value::Kind::String, error), *bodyName = body ? Req(t, "model_retarget", "body_name", Value::Kind::String, error) : nullptr,
                *donor = bodyName ? Req(t, "model_retarget", "donor", Value::Kind::String, error) : nullptr,
                *donorKey = donor ? Req(t, "model_retarget", "donor_key", Value::Kind::String, error) : nullptr;
    if (donorKey == nullptr) return Value();
    pbr::swap::Attach attach = pbr::swap::Attach::None;
    if (const Value* at = Field(t, "attach")) {
      if (at->kind != Value::Kind::String || (at->text != "none" && at->text != "full" && at->text != "arm")) {
        error = "model_retarget: \"attach\" must be \"none\", \"full\" or \"arm\"";
        return Value();
      }
      attach = at->text == "full" ? pbr::swap::Attach::Full : at->text == "arm" ? pbr::swap::Attach::ArmOnly : pbr::swap::Attach::None;
    }
    Bytes attachFrom;
    bool haveAttachFrom = false;
    if (const Value* af = Field(t, "attach_from"); af != nullptr && af->kind == Value::Kind::String) {
      attachFrom = FromBytes(af->text);
      haveAttachFrom = true;
    }
    Bytes restFrom;
    std::string restKey;
    bool haveRest = false;
    if (const Value* rf = Field(t, "rest_from"); rf != nullptr && rf->kind == Value::Kind::String) {
      const Value* rk = Req(t, "model_retarget", "rest_key", Value::Kind::String, error);
      if (rk == nullptr) return Value();
      restFrom = FromBytes(rf->text);
      restKey = rk->text;
      haveRest = true;
    }
    std::string scale = "1.0";
    if (const Value* sc = Field(t, "scale"); sc != nullptr && sc->kind == Value::Kind::String) scale = sc->text;
    std::vector<Bytes> pkx;
    std::vector<pbr::swap::BattleJob> jobs;
    uint64_t cost = body->text.size() + donor->text.size() + attachFrom.size() + restFrom.size();
    if (const Value* js = Field(t, "jobs"); js != nullptr && js->kind == Value::Kind::List) {
      if (js->fieldValues.size() > 16) {
        error = "model_retarget: at most 16 jobs";
        return Value();
      }
      pkx.reserve(js->fieldValues.size());
      for (const Value& j : js->fieldValues) {
        const Value *p = Req(j, "model_retarget", "pkx", Value::Kind::String, error), *k = p ? Req(j, "model_retarget", "key", Value::Kind::String, error) : nullptr;
        if (k == nullptr) return Value();
        pkx.push_back(FromBytes(p->text));
        cost += p->text.size() + donor->text.size();
        pbr::swap::BattleJob job{&pkx.back(), k->text, false, false, {}};
        if (const Value* x = Field(j, "attach"); x != nullptr && x->kind == Value::Kind::Bool) job.attach = x->boolean;
        if (const Value* x = Field(j, "hold_arms"); x != nullptr && x->kind == Value::Kind::Bool) job.hold_arms = x->boolean;
        jobs.push_back(std::move(job));
      }
    }
    if (!th->charge(cost * 8, error)) return Value();
    try {
      pbr::swap::RetargetResult r = pbr::swap::retarget_model(FromBytes(body->text), bodyName->text, FromBytes(donor->text), donorKey->text, attach,
                                                              haveAttachFrom ? &attachFrom : nullptr, scale, &jobs, haveRest ? &restFrom : nullptr, restKey);
      Value out = Value::Table();
      out.Set("model", Value::Text(ToBytes(r.model)));
      Value list = Value::List();
      for (const pbr::swap::BattleJob& j : jobs) list.Add(Value::Text(ToBytes(j.out)));
      out.Set("jobs", list);
      return out;
    } catch (const std::exception& ex) {
      error = std::string("model_retarget: ") + ex.what();
      return Value();
    }
  });

  host.SetApi("model_graft_hair", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    if (a.empty() || a[0].kind != Value::Kind::Table) { error = "model_graft_hair: give a table {model, donor, pkx, donor_mesh, head, height, depth, size, hat}"; return Value(); }
    const Value& t = a[0];
    const Value *model = Req(t, "model_graft_hair", "model", Value::Kind::String, error), *donor = model ? Req(t, "model_graft_hair", "donor", Value::Kind::String, error) : nullptr;
    if (donor == nullptr) return Value();
    pbr::graft::HairFit fit;
    bool pkx = false;
    int64_t donorMesh = 2;
    const auto number = [&](const char* name, double& out) {
      const Value* v = Field(t, name);
      if (v == nullptr) return true;
      try {
        if (v->kind == Value::Kind::String) { out = std::stod(v->text); return true; }
        if (v->kind == Value::Kind::Int) { out = static_cast<double>(v->integer); return true; }
      } catch (const std::exception&) {}
      error = std::string("model_graft_hair: \"") + name + "\" is a number (text for one with a point)";
      return false;
    };
    if (!number("height", fit.height) || !number("depth", fit.depth) || !number("size", fit.size)) return Value();
    if (const Value* v = Field(t, "pkx"); v != nullptr && v->kind == Value::Kind::Bool) pkx = v->boolean;
    if (const Value* v = Field(t, "donor_mesh"); v != nullptr && v->kind == Value::Kind::Int) donorMesh = v->integer;
    if (const Value* v = Field(t, "head"); v != nullptr && v->kind == Value::Kind::Int) fit.head = static_cast<int>(v->integer);
    if (const Value* v = Field(t, "hat"); v != nullptr && v->kind == Value::Kind::Int) fit.hat = static_cast<int>(v->integer);
    if (const Value* v = Field(t, "replace"); v != nullptr && v->kind == Value::Kind::Int) fit.replace = static_cast<int>(v->integer);
    if (const Value* v = Field(t, "replace_vertices"); v != nullptr && v->kind == Value::Kind::Int) fit.replaceVertices = static_cast<int>(v->integer);
    if (const Value* v = Field(t, "vertices"); v != nullptr && v->kind == Value::Kind::List) {
      for (const Value& e : v->fieldValues) fit.vertices.push_back(e.kind == Value::Kind::Int ? static_cast<int>(e.integer) : -1);
    }
    if (!th->charge((model->text.size() + donor->text.size()) * 8, error)) return Value();
    try {
      return Value::Text(ToBytes(pbr::graft::graft_hair(FromBytes(model->text), pkx, FromBytes(donor->text), static_cast<int>(donorMesh), fit)));
    } catch (const std::exception& ex) {
      if (const Value* o = Field(t, "optional"); o != nullptr && o->kind == Value::Kind::Bool && o->boolean) return Value();
      error = std::string("model_graft_hair: ") + ex.what();
      return Value();
    }
  });

  host.SetApi("model_battle_from_own", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string *own = nullptr, *donor = nullptr, *extra = nullptr;
    if (!Text(a, 0, "model_battle_from_own", "the own model", error, own) || !Text(a, 1, "model_battle_from_own", "the donor model", error, donor) ||
        !Text(a, 2, "model_battle_from_own", "the header model", error, extra))
      return Value();
    std::map<int, int> places;
    if (a.size() > 3 && a[3].kind == Value::Kind::List) {
      const auto& v = a[3].fieldValues;
      if (v.size() % 2 != 0) {
        error = "model_battle_from_own: the places must come in pairs";
        return Value();
      }
      for (size_t i = 0; i + 1 < v.size(); i += 2) {
        if (v[i].kind != Value::Kind::Int || v[i + 1].kind != Value::Kind::Int) {
          error = "model_battle_from_own: the places must be numbers";
          return Value();
        }
        places[int(v[i].integer)] = int(v[i + 1].integer);
      }
    }
    if (!th->charge((own->size() + donor->size() + extra->size()) * 8, error)) return Value();
    try {
      return Value::Text(ToBytes(pbr::swap::battle_from_own(FromBytes(*own), FromBytes(*donor), FromBytes(*extra), places)));
    } catch (const std::exception& ex) {
      error = std::string("model_battle_from_own: ") + ex.what();
      return Value();
    }
  });

  host.SetApi("model_battle_aura", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string *own = nullptr, *donor = nullptr;
    if (!Text(a, 0, "model_battle_aura", "the own model", error, own) || !Text(a, 1, "model_battle_aura", "the donor model", error, donor)) return Value();
    if (!th->charge((own->size() + donor->size()) * 8, error)) return Value();
    try {
      return Value::Text(ToBytes(pbr::swap::battle_aura(FromBytes(*own), FromBytes(*donor))));
    } catch (const std::exception& ex) {
      error = std::string("model_battle_aura: ") + ex.what();
      return Value();
    }
  });

  host.SetApi("model_part_map", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string *body = nullptr, *name = nullptr, *donor = nullptr, *key = nullptr;
    if (!Text(a, 0, "model_part_map", "the body", error, body) || !Text(a, 1, "model_part_map", "the body's name", error, name) ||
        !Text(a, 2, "model_part_map", "the donor model", error, donor) || !Text(a, 3, "model_part_map", "the donor's key", error, key))
      return Value();
    if (!th->charge((body->size() + donor->size()) * 8, error)) return Value();
    try {
      const std::vector<long long> v = pbr::swap::part_map(FromBytes(*body), *name, FromBytes(*donor), *key);
      Value list = Value::List();
      for (long long n : v) list.Add(Value::Int(n));
      return list;
    } catch (const std::exception& ex) {
      error = std::string("model_part_map: ") + ex.what();
      return Value();
    }
  });

  host.SetApi("picture_fit", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* head = nullptr;
    int64_t w = 0, h = 0, cut = 840;
    if (!Text(a, 0, "picture_fit", "the head picture", error, head) || !Number(a, 1, "picture_fit", "the width", error, w) ||
        !Number(a, 2, "picture_fit", "the height", error, h))
      return Value();
    if (a.size() > 3 && !Number(a, 3, "picture_fit", "the cut (thousandths of the height)", error, cut)) return Value();
    if (w < 1 || h < 1 || w > 4096 || h > 4096 || cut < 100 || cut > 1000) {
      error = "picture_fit: the size or the cut is out of range";
      return Value();
    }
    if (!th->charge(uint64_t(w) * uint64_t(h) * 64 + head->size(), error)) return Value();
    const pp::Picture out = pp::fit_head(Blob(*head), int(w), int(h), float(cut) / 1000.f);
    return Value::Text(ToBytes(pp::write_blob(out)));
  });

  host.SetApi("picture_frames", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* original = nullptr;
    if (!Text(a, 0, "picture_frames", "the original picture", error, original)) return Value();
    if (a.size() < 2 || a[1].kind != Value::Kind::List || a[1].fieldValues.size() != 3) {
      error = "picture_frames: give a list of three head pictures";
      return Value();
    }
    pp::Picture heads[3];
    uint64_t cost = original->size() * 16;
    for (int i = 0; i < 3; i++) {
      if (a[1].fieldValues[size_t(i)].kind != Value::Kind::String) {
        error = "picture_frames: every head picture must be text (a picture)";
        return Value();
      }
      heads[i] = Blob(a[1].fieldValues[size_t(i)].text);
      cost += a[1].fieldValues[size_t(i)].text.size() * 16;
    }
    if (!th->charge(cost, error)) return Value();
    return Value::Text(ToBytes(pp::write_blob(pp::fill_frames(Blob(*original), heads))));
  });

  host.SetApi("picture_png", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* pic = nullptr;
    if (!Text(a, 0, "picture_png", "the picture", error, pic)) return Value();
    const pp::Picture p = Blob(*pic);
    if (p.w == 0) return Value();
    if (!th->charge(p.rgba.size() * 4, error)) return Value();
    return Value::Text(ToBytes(engine::hdtex::EncodePngRgba(uint32_t(p.w), uint32_t(p.h), p.rgba.data())));
  });
  host.SetApi("picture_size", [](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* pic = nullptr;
    if (!Text(a, 0, "picture_size", "the picture", error, pic)) return Value();
    const pp::Picture p = Blob(*pic);
    Value t = Value::Table();
    t.Set("width", int64_t(p.w)).Set("height", int64_t(p.h));
    return t;
  });

  host.SetApi("texture_find", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string *name = nullptr, *bytes = nullptr, *stem = nullptr;
    int64_t w = 0, h = 0;
    if (!Text(a, 0, "texture_find", "the archive's name", error, name) || !Text(a, 1, "texture_find", "the archive's bytes", error, bytes) ||
        !Text(a, 2, "texture_find", "the texture's name", error, stem) || !Number(a, 3, "texture_find", "the width", error, w) ||
        !Number(a, 4, "texture_find", "the height", error, h))
      return Value();
    if (!th->charge(bytes->size() * 16, error)) return Value();
    pp::Picture pic;
    try {
      engine::hdtex::FileSource fsrc;
      fsrc.list = [&] { return std::vector<std::string>{*name}; };
      fsrc.read = [&](const std::string&, std::vector<uint8_t>& out) {
        out = FromBytes(*bytes);
        return true;
      };
      engine::hdtex::ForEachDiscTexture(
          fsrc,
          [&](engine::hdtex::DiscTexture& t) {
            std::vector<uint8_t> rgba;
            if (pic.w == 0 && t.stem == *stem && int64_t(t.width) == w && int64_t(t.height) == h && engine::hdtex::DecodeRgba(t, rgba)) {
              pic.w = int(t.width), pic.h = int(t.height), pic.rgba = std::move(rgba);
            }
          },
          {}, nullptr);
    } catch (...) {
      pic = pp::Picture();
    }
    if (pic.w == 0) return Value();
    return Value::Text(ToBytes(pp::write_blob(pic)));
  });

  host.SetApi("texture_list", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string *name = nullptr, *bytes = nullptr;
    if (!Text(a, 0, "texture_list", "the archive's name", error, name) || !Text(a, 1, "texture_list", "the archive's bytes", error, bytes)) return Value();
    if (!th->charge(bytes->size() * 16, error)) return Value();
    Value list = Value::List();
    try {
      engine::hdtex::FileSource fsrc;
      fsrc.list = [&] { return std::vector<std::string>{*name}; };
      fsrc.read = [&](const std::string&, std::vector<uint8_t>& out) {
        out = FromBytes(*bytes);
        return true;
      };
      int count = 0;
      engine::hdtex::ForEachDiscTexture(
          fsrc,
          [&](engine::hdtex::DiscTexture& t) {
            if (count++ >= 4000) return;
            Value row = Value::Table();
            row.Set("stem", Value::Text(t.stem)).Set("member", Value::Text(t.member)).Set("width", int64_t(t.width)).Set("height", int64_t(t.height));
            list.Add(row);
          },
          {}, nullptr);
    } catch (...) {
    }
    return list;
  });

  host.SetApi("render_pictures", [th](const std::string&, const std::vector<Value>& a, std::string& error) {
    if (a.empty() || a[0].kind != Value::Kind::Table) {
      error = "render_pictures: give a table {choices, items, size}";
      return Value();
    }
    if (!th->render) {
      error = "render_pictures: this program can't draw the game's pictures (a make script may ask, and carry on without them)";
      return Value();
    }
    if (!th->charge(uint64_t(1) << 26, error)) return Value();
    Value pictures, out = Value::Table();
    std::string why;
    const bool ok = th->render(a[0], pictures, why);
    out.Set("ok", Value::Bool(ok));
    if (ok) out.Set("pictures", pictures);
    else out.Set("why", Value::Text(why));
    return out;
  });
}

}
