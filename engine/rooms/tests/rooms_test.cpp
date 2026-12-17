#include "room_recipe.h"
#include "room_c_api.h"
#include "room_mesh.h"
#include "room_shape.h"
#include "room_particles.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace engine::rooms;

namespace {
int sFail = 0;
void Check(bool c, const std::string& what) {
  std::printf("%s %s\n", c ? "ok  " : "FAIL", what.c_str());
  if (!c) sFail++;
}
void Put32(std::vector<uint8_t>& d, size_t at, uint32_t v) { d[at] = uint8_t(v >> 24), d[at + 1] = uint8_t(v >> 16), d[at + 2] = uint8_t(v >> 8), d[at + 3] = uint8_t(v); }

HsdArchive TinyMap() {
  HsdArchive a;
  a.data.assign(0x1C0, 0);
  a.SetU32(0x00, 0x20), a.SetU32(0x04, 0x40), a.SetU32(0x08, 0x60);
  a.SetU32(0x20, 0x80);
  a.SetU32(0x60, 0x100);
  a.SetU32(0x80, 0xA0);
  a.SetU32(0xA0 + 8, 0x140);
  a.SetF32(0xA0 + 0x20, 1), a.SetF32(0xA0 + 0x24, 1), a.SetF32(0xA0 + 0x28, 1);
  a.SetF32(0xA0 + 0x2C, 5);
  a.SetF32(0x140 + 0x20, 1), a.SetF32(0x140 + 0x24, 1), a.SetF32(0x140 + 0x28, 1);
  for (uint32_t s : {0x00u, 0x04u, 0x08u, 0x20u, 0x60u, 0x80u, 0xA8u}) a.AddSlot(s);
  a.publics.emplace_back("scene_data", 0);
  return a;
}

std::vector<uint8_t> MakePng(int w, int h, const uint8_t* rgb) {
  std::vector<uint8_t> raw;
  for (int y = 0; y < h; y++) {
    raw.push_back(0);
    raw.insert(raw.end(), rgb + y * w * 3, rgb + (y + 1) * w * 3);
  }
  const uint16_t n = uint16_t(raw.size()), nn = uint16_t(~n);
  std::vector<uint8_t> z{0x78, 0x01, 0x01, uint8_t(n & 255), uint8_t(n >> 8), uint8_t(nn & 255), uint8_t(nn >> 8)};
  z.insert(z.end(), raw.begin(), raw.end());
  z.insert(z.end(), 4, 0);
  std::vector<uint8_t> png{0x89, 'P', 'N', 'G', 13, 10, 26, 10};
  const auto chunk = [&](const char* t, const std::vector<uint8_t>& d) {
    for (int i = 3; i >= 0; i--) png.push_back(uint8_t(d.size() >> (8 * i)));
    png.insert(png.end(), t, t + 4);
    png.insert(png.end(), d.begin(), d.end());
    png.insert(png.end(), 4, 0);
  };
  chunk("IHDR", {0, 0, 0, uint8_t(w), 0, 0, 0, uint8_t(h), 8, 2, 0, 0, 0});
  chunk("IDAT", z);
  chunk("IEND", {});
  return png;
}
std::vector<uint8_t> MakeGlb(const std::vector<float>& pos, const std::vector<float>& uv, const std::vector<uint16_t>& idx, const std::vector<uint8_t>& png) {
  std::vector<uint8_t> bin;
  const auto add = [&](const void* d, size_t n) {
    while (bin.size() % 4) bin.push_back(0);
    const size_t at = bin.size();
    bin.insert(bin.end(), static_cast<const uint8_t*>(d), static_cast<const uint8_t*>(d) + n);
    return at;
  };
  const size_t pOff = add(pos.data(), pos.size() * 4), uOff = uv.empty() ? 0 : add(uv.data(), uv.size() * 4), iOff = add(idx.data(), idx.size() * 2),
               imOff = png.empty() ? 0 : add(png.data(), png.size());
  std::string views = "{\"buffer\":0,\"byteOffset\":" + std::to_string(pOff) + ",\"byteLength\":" + std::to_string(pos.size() * 4) + "},{\"buffer\":0,\"byteOffset\":" +
                      std::to_string(iOff) + ",\"byteLength\":" + std::to_string(idx.size() * 2) + "}";
  std::string accs = "{\"bufferView\":0,\"componentType\":5126,\"count\":" + std::to_string(pos.size() / 3) + ",\"type\":\"VEC3\"},{\"bufferView\":1,\"componentType\":5123,\"count\":" +
                     std::to_string(idx.size()) + ",\"type\":\"SCALAR\"}";
  std::string attrs = "\"POSITION\":0";
  std::string extra;
  if (!uv.empty()) {
    views += ",{\"buffer\":0,\"byteOffset\":" + std::to_string(uOff) + ",\"byteLength\":" + std::to_string(uv.size() * 4) + "}";
    accs += ",{\"bufferView\":2,\"componentType\":5126,\"count\":" + std::to_string(uv.size() / 2) + ",\"type\":\"VEC2\"}";
    attrs += ",\"TEXCOORD_0\":2";
  }
  std::string mat = "\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorFactor\":[1,0.5,0.25,1]";
  if (!png.empty()) {
    views += ",{\"buffer\":0,\"byteOffset\":" + std::to_string(imOff) + ",\"byteLength\":" + std::to_string(png.size()) + "}";
    mat += ",\"baseColorTexture\":{\"index\":0}";
    extra = ",\"images\":[{\"bufferView\":" + std::string(uv.empty() ? "2" : "3") + ",\"mimeType\":\"image/png\"}],\"textures\":[{\"source\":0}]";
  }
  mat += "}}]";
  std::string j = "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0,\"translation\":[0,1,0]}],\"meshes\":[{\"primitives\":[{\"attributes\":{" +
                  attrs + "},\"indices\":1,\"material\":0}]}]," + mat + extra + ",\"accessors\":[" + accs + "],\"bufferViews\":[" + views + "],\"buffers\":[{\"byteLength\":" +
                  std::to_string(bin.size()) + "}]}";
  while (j.size() % 4) j += ' ';
  std::vector<uint8_t> out;
  const auto le = [&](uint32_t v) { for (int i = 0; i < 4; i++) out.push_back(uint8_t(v >> (8 * i))); };
  while (bin.size() % 4) bin.push_back(0);
  out.insert(out.end(), {'g', 'l', 'T', 'F'});
  le(2), le(uint32_t(12 + 8 + j.size() + 8 + bin.size()));
  le(uint32_t(j.size())), le(0x4E4F534A);
  out.insert(out.end(), j.begin(), j.end());
  le(uint32_t(bin.size())), le(0x004E4942);
  out.insert(out.end(), bin.begin(), bin.end());
  return out;
}
}

int main() {
  {
    Ccd c;
    CcdRecord r = CcdNewRecord();
    CcdTri g[2];
    CcdMakeGround(-30, -30, 30, 30, 0, g);
    r.block[kCcdWalk].tris = {g[0], g[1]};
    CcdAddBox(r, 0, 0, 5, 5, -2, 20);
    c.records.push_back(r);
    const std::vector<uint8_t> bytes = CcdWrite(c);
    std::vector<std::string> p;
    Check(CcdValidate(bytes.data(), bytes.size(), p), "a collision file written by the library passes the check");
    Ccd back;
    std::string why;
    Check(CcdRead(bytes.data(), bytes.size(), back, why) && back.records.size() == 1 && back.records[0].block[kCcdHit].tris.size() == 8, "it reads back with its 8 wall triangles");
    Check(CcdWrite(back) == bytes, "written again it is byte for byte the same");
    std::vector<uint8_t> broken = bytes;
    Put32(broken, 4, 65);
    p.clear();
    Check(!CcdValidate(broken.data(), broken.size(), p), "65 records are refused");
    broken = bytes;
    Put32(broken, 0x10 + 0x24, uint32_t(bytes.size() + 100));
    p.clear();
    Check(!CcdValidate(broken.data(), broken.size(), p), "a block pointer outside the file is refused");
    broken = bytes;
    broken.resize(bytes.size() - 40);
    p.clear();
    Check(!CcdValidate(broken.data(), broken.size(), p), "a file cut short is refused");
    broken = bytes;
    Put32(broken, 0x10 + 0, 0x7FC00000u);
    p.clear();
    Check(!CcdValidate(broken.data(), broken.size(), p), "NaN in a record is refused");
    CcdRemoveHitIn(back, -6, -6, 6, 6);
    Check(back.records[0].block[kCcdHit].tris.empty(), "walls can be removed by area");
  }
  {
    uint32_t seed = 12345;
    const auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return seed >> 8; };
    Ccd c;
    CcdRecord r = CcdNewRecord();
    CcdTri g[2];
    CcdMakeGround(-30, -30, 30, 30, 0, g);
    r.block[kCcdWalk].tris = {g[0], g[1]};
    CcdAddBox(r, 0, 0, 5, 5, -2, 20);
    c.records.push_back(r);
    const std::vector<uint8_t> ccdBytes = CcdWrite(c), mapBytes = HsdWrite(TinyMap());
    int accepted = 0;
    for (int i = 0; i < 20000; i++) {
      std::vector<uint8_t> a = ccdBytes, b = mapBytes;
      for (int k = 0; k < 1 + int(rnd() % 4); k++) a[rnd() % a.size()] = uint8_t(rnd()), b[rnd() % b.size()] = uint8_t(rnd());
      if (i % 7 == 0) a.resize(rnd() % a.size()), b.resize(rnd() % b.size());
      std::vector<std::string> p;
      accepted += CcdValidate(a.data(), a.size(), p);
      p.clear();
      accepted += HsdValidateMap(b.data(), b.size(), p);
    }
    Check(true, "20000 damaged collision and map files were answered without a crash (" + std::to_string(accepted) + " still passed the check)");
  }
  {
    const char* abc = "abc";
    Check(RoomSha1(reinterpret_cast<const uint8_t*>(abc), 3) == "a9993e364706816aba3e25717850c26c9cd0d89d", "SHA-1 of \"abc\"");
  }
  {
    HsdArchive a = TinyMap();
    std::vector<uint8_t> bytes = HsdWrite(a);
    std::vector<std::string> p;
    SceneInfo s;
    Check(HsdValidateMap(bytes.data(), bytes.size(), p, &s), "a small made-up map passes the check");
    Check(s.models.size() == 1 && s.models[0].joints.size() == 2 && s.lights == 1 && s.camera, "its scene lists 1 model, 2 joints, 1 light, a camera");
    Check(s.models[0].joints[1].parent == 0 && s.models[0].joints[1].number == 1, "joint 1 is the child of joint 0");
    HsdArchive noCam = a;
    noCam.SetU32(0x04, 0);
    noCam.RemoveSlot(0x04);
    bytes = HsdWrite(noCam);
    p.clear();
    Check(!HsdValidateMap(bytes.data(), bytes.size(), p), "a map without a camera is refused");
    bytes = HsdWrite(a);
    HsdArchive parsed;
    p.clear();
    Check(HsdParse(bytes.data(), bytes.size(), parsed, p) && HsdWrite(parsed) == bytes, "the container reads and writes back byte for byte");
    std::vector<uint8_t> loop = bytes;
    Put32(loop, 0x20 + 0x140 + 8, 0xA0);
    HsdArchive l;
    p.clear();
    SceneInfo s2;
    Check(HsdParse(loop.data(), loop.size(), l, p) && !HsdListScene(l, s2, p), "a joint tree that loops is refused");
    std::vector<uint8_t> shortf(bytes.begin(), bytes.begin() + bytes.size() - 5);
    p.clear();
    Check(!HsdValidateMap(shortf.data(), shortf.size(), p), "a file cut short is refused");
    HsdSetTranslation(parsed, s.models[0].joints[0].offset, 1, 2, 3);
    Check(parsed.F32(0xA0 + 0x30) == 2, "a joint can be moved");
    HsdArchive donor = TinyMap();
    std::string problem;
    uint32_t root = 0, added = 0;
    Check(HsdAddPiece(parsed, donor, 0xA0, 10, 0, 20, 90, problem, &root, &added), "a piece (joint tree) of a map is copied into another: " + problem);
    const std::vector<uint8_t> out = HsdWrite(parsed);
    p.clear();
    SceneInfo s3;
    Check(HsdValidateMap(out.data(), out.size(), p, &s3) && s3.models.size() == 2 && s3.models[1].joints.size() == 2, "the result is a valid map with 2 models");
    Check(std::fabs(parsed.F32(root + 0x2C) - 10.f) < 1e-6f, "the copy stands where it was put");
    const float sx = parsed.F32(root + 0x20);
    HsdMirrorX(parsed, root);
    Check(parsed.F32(root + 0x20) == -sx, "a mirrored copy has its x scale negated");
    const std::vector<uint8_t> out2 = HsdWrite(parsed);
    p.clear();
    Check(HsdValidateMap(out2.data(), out2.size(), p), "the map with a mirrored piece is still valid");
  }
  {
    const std::vector<float> pos = {-5, 4, 0, -5, 0, 12, 5, 0, 12, 5, 4, 0,
                                    -5, 0, 0, -5, 4, 0, 5, 4, 0, 5, 0, 0};
    const std::vector<uint16_t> idx = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7};
    const std::vector<uint8_t> glb = MakeGlb(pos, {}, idx, {});
    MeshModel m;
    std::string why;
    Check(GltfRead(glb.data(), glb.size(), m, why) && m.prims.size() == 1 && m.prims[0].idx.size() == 12, "a .glb with one mesh is read: " + why);
    Check(m.prims[0].pos.size() == 24 && std::fabs(m.prims[0].pos[1] - 5.f) < 1e-5f, "the node's translation is applied");
    Check(std::fabs(m.materials[0].color[1] - 0.5f) < 1e-6f, "the base colour is read");
    const std::vector<uint8_t> cut(glb.begin(), glb.begin() + glb.size() / 2);
    MeshModel m2;
    Check(!GltfRead(cut.data(), cut.size(), m2, why) && !why.empty(), "a .glb cut short is refused: " + why);
    {
      std::vector<uint8_t> arc;
      HsdArchive back;
      SceneInfo one;
      std::vector<std::string> pr;
      Check(HsdMakeModelArchive(m, 1.f, arc, why) && HsdParse(arc.data(), arc.size(), back, pr) && HsdListScene(back, one, pr) && one.models.size() == 1 &&
                one.models[0].joints.size() == 1 && one.models[0].joints[0].dobjs == 1 && back.FindPublic("scene_data") >= 0,
            "a model alone is written as an archive of its own (one model set, one joint, its mesh): " + why);
    }
    HsdArchive map = TinyMap();
    std::vector<std::string> p;
    SceneInfo sc;
    uint32_t root = 0, added = 0;
    Check(HsdAddMeshModel(map, m, 1, 90, 3, 0, 4, why, &root, &added), "the model is written into a map: " + why);
    const std::vector<uint8_t> out = HsdWrite(map);
    Check(HsdValidateMap(out.data(), out.size(), p, &sc) && sc.models.size() == 2 && sc.models[1].joints.size() == 1 && sc.models[1].dobjs == 1,
          "the map with the model passes the check (a new model, 1 joint, 1 mesh)");
    float lo[3], hi[3];
    Check(HsdSubtreeBounds(map, root, lo, hi) && std::fabs(hi[1] - 5.f) < 1e-4f && std::fabs(hi[0] - 12.f) < 1e-4f,
          "the vertices read back from the written display list are where the file put them");
    const uint8_t rgb[4 * 4 * 3] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 9, 9, 9, 255, 0, 0, 0, 255, 0, 0, 0, 255, 9, 9, 9,
                                    255, 0, 0, 0, 255, 0, 0, 0, 255, 9, 9, 9, 255, 0, 0, 0, 255, 0, 0, 0, 255, 9, 9, 9};
    const std::vector<uint8_t> glb2 = MakeGlb({0, 0, 0, 4, 0, 0, 4, 4, 0, 0, 4, 0}, {0, 1, 1, 1, 1, 0, 0, 0}, {0, 1, 2, 0, 2, 3}, MakePng(4, 4, rgb));
    MeshModel t;
    Check(GltfRead(glb2.data(), glb2.size(), t, why) && t.images.size() == 1 && t.images[0].width == 4 && t.images[0].rgba[0] == 255 && t.images[0].rgba[5] == 255,
          "a picture inside the .glb (PNG) is decoded: " + why);
    HsdArchive map2 = TinyMap();
    Check(HsdAddMeshModel(map2, t, 2, 0, 0, 0, 0, why, &root, &added), "a textured model is written: " + why);
    const std::vector<uint8_t> out2 = HsdWrite(map2);
    p.clear();
    SceneInfo sc2;
    Check(HsdValidateMap(out2.data(), out2.size(), p, &sc2) && sc2.models.size() == 2 && sc2.models[1].textures == 1, "the map with the textured model passes the check (1 texture)");
    {
      t.materials[0].name = "water";
      HsdArchive still = TinyMap();
      std::vector<std::string> notes;
      Check(HsdAddMeshModel(still, t, 2, 0, 0, 0, 0, why, &root, &added), "a model without scroll: " + why);
      HsdArchive still2 = TinyMap();
      std::vector<MeshScroll> none;
      HsdAddMeshModel(still2, t, 2, 0, 0, 0, 0, why, &root, &added, &none, &notes);
      Check(HsdWrite(still) == out2 && HsdWrite(still2) == out2 && notes.empty(), "no scroll: the bytes are exactly the same as before");
      HsdArchive wet = TinyMap();
      const std::vector<MeshScroll> flow = {MeshScroll{"water", 0.5f, 0.f}};
      Check(HsdAddMeshModel(wet, t, 2, 0, 0, 0, 0, why, &root, &added, &flow, &notes), "a model with a scroll is written: " + why);
      const std::vector<uint8_t> outw = HsdWrite(wet);
      std::vector<std::string> pw;
      SceneInfo scw;
      Check(HsdValidateMap(outw.data(), outw.size(), pw, &scw) && scw.models.size() == 2, "the map with the sliding model passes the check");
      HsdArchive back;
      HsdParse(outw.data(), outw.size(), back, pw);
      SceneInfo li;
      HsdListScene(back, li, pw);
      const uint32_t set = li.models[1].set;
      const uint32_t list = back.U32(set + 8);
      Check(back.U32(set + 4) == 0 && list != 0 && back.U32(list) != 0 && back.U32(list + 4) == 0, "the model set holds a list of one material animation tree (and no joint animation)");
      const uint32_t tree = back.U32(list), ma = back.U32(tree + 8), tex = back.U32(ma + 8), ao = back.U32(tex + 8), fo = back.U32(ao + 8);
      Check(back.U32(tree) == 0 && back.U32(tree + 4) == 0 && back.U32(ma) == 0 && back.U32(tex + 4) == 0, "one joint, one mesh, texture number 0");
      Check(std::fabs(back.F32(ao + 4) - 60.f) < 1e-6f, "0.5 picture widths a second: the loop is 2 seconds = 60 frames");
      Check(fo != 0 && back.data[fo + 0xC] == 2 && back.U32(fo) == 0, "one track: translate u (2), no track for v");
      const uint32_t dat = back.U32(fo + 0x10), len = back.U32(fo + 4);
      float last = 0;
      std::memcpy(&last, &back.data[dat + 1 + 4 + 1 + 1], 4);
      Check(len == 1 + 4 + 1 + 1 + 4 && back.data[dat] == 0x02 && back.data[dat + 5] == 60 && back.data[dat + 6] == 0x01 && std::fabs(last - 1.f) < 1e-6f,
            "the track bytes: ramp from 0 over 60 frames to one picture width, once");
      const uint32_t dobj = back.U32(li.models[1].joints[0].offset + 0x10), mobj = back.U32(dobj + 8), tobj = back.U32(mobj + 8);
      Check(back.U32(tobj + 0x34) == 1 && back.U32(tobj + 0x38) == 1, "the picture repeats (wrap 1)");
      bool said = false;
      for (const std::string& n : notes) said = said || n.find("flows") != std::string::npos;
      Check(said, "the report says what flows");
      HsdArchive wet2 = TinyMap();
      notes.clear();
      const std::vector<MeshScroll> both = {MeshScroll{"water", 0.3f, -0.1f}};
      Check(HsdAddMeshModel(wet2, t, 2, 0, 0, 0, 0, why, &root, &added, &both, &notes), "u 0.3 and v -0.1: " + why);
      HsdArchive b2;
      const std::vector<uint8_t> o2 = HsdWrite(wet2);
      HsdParse(o2.data(), o2.size(), b2, pw);
      SceneInfo l2;
      HsdListScene(b2, l2, pw);
      const uint32_t ao2 = b2.U32(b2.U32(b2.U32(b2.U32(b2.U32(l2.models[1].set + 8)) + 8) + 8) + 8);
      const uint32_t f1 = b2.U32(ao2 + 8), f2 = b2.U32(f1);
      Check(std::fabs(b2.F32(ao2 + 4) - 300.f) < 1e-6f && b2.data[f1 + 0xC] == 2 && f2 != 0 && b2.data[f2 + 0xC] == 3 && b2.U32(f2) == 0,
            "a loop of 10 seconds (3 and -1 picture widths), a track for u and one for v");
      bool warned = false;
      for (const std::string& n : notes) warned = warned || n.find("warning") != std::string::npos;
      Check(!warned, "exact speeds give no warning");
      HsdArchive bad = TinyMap();
      const std::vector<MeshScroll> wrongName = {MeshScroll{"lava", 1.f, 0.f}};
      Check(!HsdAddMeshModel(bad, t, 2, 0, 0, 0, 0, why, &root, &added, &wrongName) && why.find("\"water\"") != std::string::npos, "a material name that is not in the model is refused and the names are listed: " + why);
      HsdArchive bad2 = TinyMap();
      const std::vector<MeshScroll> flat = {MeshScroll{"", 1.f, 0.f}};
      Check(!HsdAddMeshModel(bad2, m, 1, 0, 0, 0, 0, why, &root, &added, &flat) && why.find("no picture") != std::string::npos, "a material without a picture can not slide: " + why);
      std::vector<uint8_t> rgb12(12 * 12 * 3, 80);
      const std::vector<uint8_t> glb12 = MakeGlb({0, 0, 0, 4, 0, 0, 4, 4, 0, 0, 4, 0}, {0, 1, 1, 1, 1, 0, 0, 0}, {0, 1, 2, 0, 2, 3}, MakePng(12, 12, rgb12.data()));
      MeshModel odd;
      GltfRead(glb12.data(), glb12.size(), odd, why);
      odd.materials[0].name = "water";
      HsdArchive oddMap = TinyMap();
      notes.clear();
      Check(HsdAddMeshModel(oddMap, odd, 1, 0, 0, 0, 0, why, &root, &added, &flow, &notes), "a 12 x 12 picture is still written: " + why);
      bool powerWarning = false;
      for (const std::string& n : notes) powerWarning = powerWarning || n.find("power of two") != std::string::npos;
      Check(powerWarning, "and the report warns that a picture of 12 x 12 can not repeat");
      RoomRecipe rs;
      std::vector<std::string> ps;
      const std::string sj = "{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"pieces\":[{\"gltf\":\"parts/creek.glb\",\"at\":[0,0,10],\"scroll\":{\"water\":[0.5,-0.25]}}]}";
      Check(ParseRecipe(sj, rs, ps) && rs.pieces.size() == 1 && rs.pieces[0].scroll.size() == 1 && rs.pieces[0].scroll[0].first == "water" && rs.pieces[0].scroll[0].second[1] == -0.25f,
            "a recipe piece with \"scroll\" is read");
      const std::string sagain = RecipeToJson(rs);
      RoomRecipe rs2;
      Check(ParseRecipe(sagain, rs2, ps) && RecipeToJson(rs2) == sagain, "and written back");
      Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"pieces\":[{\"from\":\"M1\",\"joint\":1,\"at\":[0,0,0],\"scroll\":{\"w\":[1,0]}}]}", rs, ps),
            "\"scroll\" on a piece of the game is refused");
      Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"pieces\":[{\"gltf\":\"a.glb\",\"at\":[0,0,0],\"scroll\":{\"w\":[1]}}]}", rs, ps),
            "\"scroll\" with one number is refused");
    }
    const auto tris = MeshWorldTriangles(m, 1, 0, 0, 0, 0);
    Check(tris.size() == 4, "the model's 4 triangles");
    CcdRecord rec = CcdNewRecord();
    const MeshCollisionCount mc = CcdAddMeshTriangles(rec, tris);
    Check(mc.floor == 2 && mc.walls == 2, "the slope (normal up) goes to the ground, the back to the walls");
    Check(rec.block[kCcdWalk].tris[0].n[1] > 0.9f && rec.block[kCcdHit].tris[0].n[2] < -0.9f, "the ground faces up and the back wall faces north (-z)");
    Check(rec.block[kCcdHit].tris[0].tail[1] != 0, "the free edges of a wall are tested (edge flags set)");
    const std::string rj = "{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"pieces\":[{\"gltf\":\"parts/w.glb\",\"at\":[0,0,10],\"collide\":\"mesh\"}]}";
    RoomRecipe rr;
    p.clear();
    Check(ParseRecipe(rj, rr, p) && rr.pieces.size() == 1 && rr.pieces[0].gltf == "parts/w.glb" && rr.pieces[0].collide == "mesh", "a recipe piece with \"gltf\" is read");
    const std::string again = RecipeToJson(rr);
    RoomRecipe r2;
    Check(ParseRecipe(again, r2, p) && RecipeToJson(r2) == again, "and written back");
    Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"pieces\":[{\"gltf\":\"../w.glb\",\"at\":[0,0,0]}]}", rr, p),
          "a path leading out of the room's folder is refused");
    Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"pieces\":[{\"gltf\":\"a.glb\",\"from\":\"M1\",\"joint\":1,\"at\":[0,0,0]}]}", rr, p),
          "\"gltf\" together with \"from\" is refused");
  }
  {
    std::vector<std::string> p;
    RoomRecipe r;
    Check(ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a_room\",\"base\":\"M3_houseA_1F\",\"hide\":[{\"model\":0,\"joint\":1}],\"walls\":{\"boxes\":[{\"cx\":0,\"cz\":0,\"sx\":4,\"sz\":4}]},\"entrances\":[{\"x\":0,\"y\":0,\"z\":10,\"angle\":0}]}", r, p) &&
              r.hide.size() == 1 && r.boxes.size() == 1 && r.entrances.size() == 1,
          "a good recipe is read");
    const std::string again = RecipeToJson(r);
    RoomRecipe r2;
    p.clear();
    Check(ParseRecipe(again, r2, p) && RecipeToJson(r2) == again, "a recipe written by the library reads back the same");
    p.clear();
    Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"hid\":[]}", r, p), "a misspelt field is reported, not ignored");
    p.clear();
    Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":2,\"name\":\"a\",\"base\":\"x\"}", r, p), "another format version is refused");
    p.clear();
    Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"hide\":[{\"model\":0}]}", r, p), "a hide without a joint is reported");
    HsdArchive m = TinyMap();
    Ccd c;
    CcdRecord rec = CcdNewRecord();
    CcdTri g[2];
    CcdMakeGround(-30, -30, 30, 30, 0, g);
    rec.block[kCcdWalk].tris = {g[0], g[1]};
    CcdAddWall(rec, -30, -30, 30, -30, -2, 20, false);
    c.records.push_back(rec);
    RoomInputs in;
    in.map = HsdWrite(m), in.collision = CcdWrite(c);
    RoomRecipe good;
    p.clear();
    ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"t\",\"base\":\"b\",\"hide\":[{\"model\":0,\"joint\":1}],\"move\":[{\"model\":0,\"joint\":0,\"by\":[3,0,0]}],\"walls\":{\"add\":[{\"line\":[0,20,30,20]}],\"boxes\":[{\"cx\":0,\"cz\":0,\"sx\":4,\"sz\":4}],\"remove\":[{\"area\":[-31,-31,31,-29]}]}}", good, p);
    RoomOutputs out;
    p.clear();
    const bool ok = ApplyRecipe(good, in, out, p);
    for (const std::string& s : p) std::printf("  %s\n", s.c_str());
    Check(ok, "a recipe with hide, move, walls, a box and a removed wall is applied");
    Ccd back;
    std::string why;
    Check(ok && CcdRead(out.collision.data(), out.collision.size(), back, why) && back.records[0].block[kCcdHit].tris.size() == 2 + 8, "the wall was removed and 1 wall + 1 box added (2 + 8 triangles)");
    RoomRecipe bad = good;
    bad.hide[0].joint = 99;
    p.clear();
    RoomOutputs o2;
    Check(!ApplyRecipe(bad, in, o2, p) && !p.empty(), "a joint that does not exist is reported: " + (p.empty() ? std::string() : p[0]));
    RoomInputs big = in;
    big.maxArchiveBytes = 100, big.baseArchiveBytes = 90;
    p.clear();
    Check(!ApplyRecipe(good, big, o2, p), "a room over the size limit is refused");
    xdr_result res;
    const char* rj = "{\"format\":\"xd-room\",\"version\":1,\"name\":\"t\",\"base\":\"b\",\"walls\":{\"boxes\":[{\"cx\":0,\"cz\":0,\"sx\":4,\"sz\":4}]}}";
    Check(xdr_build(rj, in.map.data(), in.map.size(), in.collision.data(), in.collision.size(), nullptr, nullptr, 0, 0, &res) == 1 && res.map_size && res.collision_size && std::strstr(res.report_json, "\"ok\": true"), "C interface: a recipe is built");
    size_t pn = 0;
    uint8_t* png = xdr_collision_png(res.collision, res.collision_size, 64, &pn);
    Check(png && pn > 8 && png[1] == 'P', "C interface: a top view PNG");
    xdr_free(png);
    char* parts = xdr_map_parts(res.map, res.map_size, nullptr);
    Check(parts && std::strstr(parts, "\"models\""), "C interface: the joint list");
    xdr_free(parts);
    xdr_result_free(&res);
    char* chk = xdr_recipe_check("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"hid\":[]}");
    Check(std::strstr(chk, "\"ok\": false"), "C interface: a misspelt field is reported");
    xdr_free(chk);
    Check(xdr_build("not json", in.map.data(), in.map.size(), in.collision.data(), in.collision.size(), nullptr, nullptr, 0, 0, &res) == 0 && res.report_json, "C interface: a broken recipe is refused");
    xdr_result_free(&res);
  }
  {
    std::string why;
    const uint8_t rgb[4 * 4 * 3] = {200, 100, 50, 200, 100, 50, 200, 100, 50, 200, 100, 50, 200, 100, 50, 200, 100, 50, 200, 100, 50, 200, 100, 50,
                                    200, 100, 50, 200, 100, 50, 200, 100, 50, 200, 100, 50, 200, 100, 50, 200, 100, 50, 200, 100, 50, 200, 100, 50};
    const std::vector<uint8_t> glb = MakeGlb({0, 0, 0, 4, 0, 0, 4, 4, 0, 0, 4, 0}, {0, 1, 1, 1, 1, 0, 0, 0}, {0, 1, 2, 0, 2, 3}, MakePng(4, 4, rgb));
    MeshModel t;
    GltfRead(glb.data(), glb.size(), t, why);
    HsdArchive base = TinyMap();
    HsdAddMeshModel(base, t, 2, 0, 0, 0, 0, why);
    Ccd c;
    CcdRecord door = CcdNewRecord();
    door.block[kCcdWalk].present = door.block[kCcdHit].present = door.block[kCcdHit34].present = false;
    CcdTri dt[2];
    CcdMakeWall(-8, 32, 8, 32, -2, 20, false, dt);
    dt[0].tail[3] = 7;
    door.block[kCcdThru].present = true, door.block[kCcdThru].tris = {dt[0], dt[1]};
    c.records.push_back(door);
    CcdRecord rec = CcdNewRecord();
    CcdTri g[2];
    CcdMakeGround(-30, -30, 30, 30, 0, g);
    rec.block[kCcdWalk].tris = {g[0], g[1]};
    CcdAddWall(rec, -30, -30, 30, -30, -2, 20, false);
    c.records.push_back(rec);
    RoomInputs in;
    in.map = HsdWrite(base), in.collision = CcdWrite(c);
    const std::string rj =
        "{\"format\":\"xd-room\",\"version\":1,\"name\":\"t\",\"base\":\"b\",\"shape\":{\"surfaces\":{\"wood\":{\"from\":\"b\",\"model\":1,\"joint\":0,\"size\":[10,10]},"
        "\"wall\":{\"from\":\"b\",\"model\":1,\"joint\":0,\"uv\":[0,0,0.5,0.5],\"size\":[12,20],\"color\":[90,90,90]}},"
        "\"outline\":[[-40,33],[40,33],[40,-6],[20,-6],[20,-34],[-20,-34],[-20,-6],[-40,-6]],\"floor\":{\"surface\":\"wood\"},"
        "\"walls\":{\"height\":20,\"bands\":[{\"surface\":\"wall\",\"to\":20}],\"top\":\"wall\",\"outside\":\"wall\"},"
        "\"doors\":[{\"at\":[0,33],\"width\":14,\"exit\":0,\"step\":10,\"to\":\"world_map\"}]},"
        "\"world_map\":{\"like\":\"D2_out\",\"name\":\"TOWER\",\"text\":\"Line one\\nline \\\"two\\\"\",\"offset\":[40,0,-25]}}";
    RoomRecipe r;
    std::vector<std::string> p;
    Check(ParseRecipe(rj, r, p) && r.shape.given && r.shape.outline.size() == 8 && r.shape.surfaces.size() == 2 && r.shape.doors.size() == 1, "a recipe with a shape is read");
    Check(r.shape.doors.size() == 1 && r.shape.doors[0].to == "world_map" && r.worldMap.given && r.worldMap.like == "D2_out" && r.worldMap.text == "Line one\nline \"two\"" &&
              r.worldMap.offset[0] == 40 && r.worldMap.offset[2] == -25,
          "a door's \"to\" and the room's \"world_map\" are read");
    RoomRecipe r2;
    const std::string again = RecipeToJson(r);
    Check(ParseRecipe(again, r2, p) && RecipeToJson(r2) == again, "and written back the same");
    RoomOutputs out;
    const bool ok = ApplyRecipe(r, in, out, p);
    for (const std::string& s : p) std::printf("  %s\n", s.c_str());
    Check(ok, "the shape is built");
    SceneInfo sc;
    p.clear();
    Check(ok && HsdValidateMap(out.map.data(), out.map.size(), p, &sc) && sc.models.size() == 3 && sc.models[2].joints.size() == 3 && sc.models[2].dobjs == 2,
          "the result passes the map check: a new model, a root and one joint per surface");
    HsdArchive back;
    HsdParse(out.map.data(), out.map.size(), back, p);
    Check(back.U32(sc.models[0].joints[0].offset + 0x10) == 0 && back.U32(sc.models[1].joints[0].offset + 0x10) == 0, "the base room's models are hidden");
    float lo[3] = {}, hi[3] = {};
    const bool haveBounds = HsdSubtreeBounds(back, sc.models[2].joints[0].offset, lo, hi);
    Check(haveBounds && std::fabs(lo[0] + 42) < 0.01f && std::fabs(hi[2] - 35) < 0.01f && std::fabs(hi[1] - 20) < 0.01f,
          "the new model reaches from the outer face of the west wall (-42) to the outer face of the south wall (35), 20 high (" + std::to_string(lo[0]) + " " +
              std::to_string(hi[2]) + " " + std::to_string(hi[1]) + ")");
    Ccd cc;
    Check(ok && CcdRead(out.collision.data(), out.collision.size(), cc, why) && cc.records.size() == 3, "the collision keeps the base room's records and adds one");
    Check(cc.records[1].block[kCcdHit].tris.empty() && cc.records[1].block[kCcdWalk].tris.empty(), "the base room's ground and walls are taken out");
    const CcdBlock& th = cc.records[0].block[kCcdThru];
    Check(th.tris.size() == 2 && th.tris[0].tail[3] == 7 && std::fabs(th.tris[0].v[2] - 33) < 1e-4f && th.tris[0].n[2] < -0.9f,
          "the exit plane moved to the door (z 33), facing into the room, with its marks");
    Check(out.doorExitIds.size() == 1 && !out.doorExitIds[0].empty() && out.doorExitIds[0][0] == uint16_t(th.tris[0].tail[2] << 8 | th.tris[0].tail[3]),
          "the door reports the event number of the exit plane moved into it (for its \"to\")");
    {
      std::vector<std::string> q;
      RoomRecipe bad;
      Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"world_map\":{\"name\":\"X\"}}", bad, q), "a world_map without \"like\" is refused");
      {
        RoomRecipe m, m2;
        q.clear();
        const std::string mj = "{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"world_map\":{\"like\":\"D2_out\",\"name\":\"T\","
                               "\"marker\":{\"like\":\"D4_out_2\",\"scale\":0.6,\"color\":[255,200,60]},\"picture\":{\"camera\":{\"eye\":[0,30,70],\"at\":[0,8,-10],\"fov\":45}}}}";
        Check(ParseRecipe(mj, m, q) && m.worldMap.markerLike == "D4_out_2" && std::fabs(m.worldMap.markerScale - 0.6f) < 1e-6f && m.worldMap.markerColor[1] == 200 &&
                  m.worldMap.picture == "render" && m.worldMap.pictureEye[2] == 70 && m.worldMap.pictureAt[2] == -10 && m.worldMap.pictureFov == 45,
              "the world_map's \"marker\" and \"picture\": { \"camera\" } are read");
        const std::string back = RecipeToJson(m);
        Check(ParseRecipe(back, m2, q) && RecipeToJson(m2) == back, "and written back the same");
        q.clear();
        Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"world_map\":{\"like\":\"D2_out\",\"name\":\"T\",\"picture\":{\"camera\":{\"eye\":[0,1,2]}}}}", m2, q),
              "a picture camera without \"at\" is refused");
        q.clear();
        Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"world_map\":{\"like\":\"D2_out\",\"name\":\"T\",\"marker\":{\"scale\":9}}}", m2, q),
              "a marker scale out of range is refused");
        q.clear();
        RoomRecipe mm, mm2;
        const std::string oj = "{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"world_map\":{\"like\":\"D2_out\",\"name\":\"T\",\"marker\":{\"model\":\"marker/tower.glb\"}}}";
        Check(ParseRecipe(oj, mm, q) && mm.worldMap.markerModel == "marker/tower.glb" && ParseRecipe(RecipeToJson(mm), mm2, q) && mm2.worldMap.markerModel == "marker/tower.glb",
              "the marker's own \"model\" is read and written back");
        q.clear();
        Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"world_map\":{\"like\":\"D2_out\",\"name\":\"T\",\"marker\":{\"model\":\"../x.glb\"}}}", mm2, q) &&
                  !ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"world_map\":{\"like\":\"D2_out\",\"name\":\"T\",\"marker\":{\"model\":\"x.png\"}}}", mm2, q),
              "a marker model outside the room's folder or not a glTF file is refused");
      }
      q.clear();
      Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"shape\":{\"outline\":[[0,0],[10,0],[0,10]],\"doors\":[{\"at\":[5,0],\"to\":\"x\"}]}}", bad, q),
            "a door with \"to\" but no \"exit\" is refused");
    }
    const CcdRecord& nr = cc.records[2];
    float area = 0;
    for (const CcdTri& tr : nr.block[kCcdWalk].tris) {
      area += std::fabs((tr.v[3] - tr.v[0]) * (tr.v[8] - tr.v[2]) - (tr.v[6] - tr.v[0]) * (tr.v[5] - tr.v[2])) / 2;
      Check(tr.n[1] > 0.99f, "ground faces up");
    }
    Check(std::fabs(area - (80 * 39 + 40 * 28 + 14 * 10)) < 0.5f, "the ground covers the outline and the door step exactly (" + std::to_string(area) + ")");
    int inside = 0, walls = 0;
    for (const CcdTri& tr : nr.block[kCcdHit].tris) {
      const float mx = (tr.v[0] + tr.v[3] + tr.v[6]) / 3 + tr.n[0], mz = (tr.v[2] + tr.v[5] + tr.v[8]) / 3 + tr.n[2];
      const bool in1 = (mx > -40 && mx < 40 && mz > -6 && mz < 33) || (mx > -20 && mx < 20 && mz > -34 && mz < 33) || (mx > -7.1f && mx < 7.1f && mz < 44);
      inside += in1 ? 1 : 0, walls++;
    }
    Check(walls > 0 && inside == walls, "every wall stops the hero on the room's side (" + std::to_string(inside) + " of " + std::to_string(walls) + ")");
    RoomRecipe crossing = r;
    crossing.shape.outline = {{0, 0}, {10, 10}, {10, 0}, {0, 10}};
    p.clear();
    const bool refused_crossing = !ApplyRecipe(crossing, in, out, p);
    Check(refused_crossing && !p.empty(), "an outline whose edges cross is refused: " + (p.empty() ? std::string() : p[0]));
    RoomRecipe farDoor = r;
    farDoor.shape.doors[0].at[1] = 20;
    p.clear();
    const bool refused_farDoor = !ApplyRecipe(farDoor, in, out, p);
    Check(refused_farDoor && !p.empty(), "a door that is not on a wall is refused: " + (p.empty() ? std::string() : p[0]));
    RoomRecipe noSurf = r;
    noSurf.shape.floorSurface = "stone";
    p.clear();
    const bool refused_noSurf = !ApplyRecipe(noSurf, in, out, p);
    Check(refused_noSurf && !p.empty(), "a surface name that is not defined is refused: " + (p.empty() ? std::string() : p[0]));
    p.clear();
    Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"a\",\"base\":\"x\",\"shape\":{\"outline\":[[0,0],[1,0],[0,1]],\"flor\":{}}}", r2, p), "a misspelt shape field is reported");
    {
      const std::string sj =
          "{\"format\":\"xd-room\",\"version\":1,\"name\":\"s\",\"base\":\"b\",\"shape\":{\"surfaces\":{\"wood\":{\"from\":\"b\",\"model\":1,\"joint\":0,\"opaque\":true}},"
          "\"outline\":[[-40,40],[40,40],[40,-40],[-40,-40]],\"floor\":{\"surface\":\"wood\"},\"walls\":{\"bands\":[{\"surface\":\"wood\",\"to\":20}]},"
          "\"inlays\":[{\"circle\":[0,0,10],\"surface\":\"wood\"},{\"area\":[-5,-5,5,5],\"surface\":\"wood\"}]}}";
      RoomRecipe sr, sr2;
      p.clear();
      Check(ParseRecipe(sj, sr, p) && sr.shape.ground.size() == 2 && sr.shape.ground[0].circle && sr.shape.ground[0].inlay && sr.shape.surfaces[0].opaque, "inlays (a circle, a rectangle) and an opaque surface are read");
      Check(ParseRecipe(RecipeToJson(sr), sr2, p) && RecipeToJson(sr2) == RecipeToJson(sr), "and written back the same");
      {
        const std::string ej =
            "{\"format\":\"xd-room\",\"version\":1,\"name\":\"e\",\"base\":\"b\",\"shape\":{\"surfaces\":{\"wood\":{\"from\":\"b\",\"model\":1,\"joint\":0}},"
            "\"outline\":[[-40,40],[40,40],[40,-40],[-40,-40]],\"floor\":{\"surface\":\"wood\"},\"walls\":{\"bands\":[{\"surface\":\"wood\",\"to\":20}],\"ends\":\"bands\"},"
            "\"ground\":[{\"area\":[-60,-5,-40,5],\"surface\":\"wood\",\"y\":-20}],"
            "\"extra_walls\":[{\"line\":[-40,-5,-60,-5],\"y\":-30,\"height\":60,\"thickness\":3,\"bands\":[{\"surface\":\"wood\",\"to\":60}]},{\"line\":[-60,5,-40,5],\"height\":9,\"collide\":false,\"flip\":true}]}}";
        RoomRecipe er, er2;
        p.clear();
        Check(ParseRecipe(ej, er, p) && er.shape.extraWalls.size() == 2 && er.shape.extraWalls[0].hasY && er.shape.extraWalls[0].y == -30 &&
                  er.shape.extraWalls[0].bands.size() == 1 && !er.shape.extraWalls[1].collide && er.shape.extraWalls[1].flip && er.shape.endsSurface == "bands" &&
                  er.shape.ground.size() == 1 && er.shape.ground[0].hasY && er.shape.ground[0].y == -20,
              "extra walls, a ground of its own height and \"ends\" are read");
        Check(ParseRecipe(RecipeToJson(er), er2, p) && RecipeToJson(er2) == RecipeToJson(er), "and written back the same");
      }
      RoomInputs stage = in;
      stage.collision.clear();
      RoomOutputs so;
      p.clear();
      const bool built = ApplyRecipe(sr, stage, so, p);
      for (const std::string& s : p) std::printf("  %s\n", s.c_str());
      SceneInfo ss;
      std::vector<std::string> vp;
      Check(built && so.collision.empty() && HsdValidateMap(so.map.data(), so.map.size(), vp, &ss), "a base without collision (a battle stage) gets its map only");
      HsdArchive sa;
      HsdParse(so.map.data(), so.map.size(), sa, vp);
      const uint32_t wood = sa.U32(sa.U32(ss.models.back().joints[1].offset + 0x10) + 8);
      Check((sa.U32(wood + 4) & 0x40000000u) == 0 && (ss.models.back().joints[1].flags & 0x00080000u) == 0, "the opaque surface's material and joint are not see-through");
      float lo[3], hi[3];
      Check(HsdSubtreeBounds(sa, ss.models.back().joints[0].offset, lo, hi) && hi[1] >= 20 - 1e-3f, "the stage's walls are drawn");
    }
    HsdArchive bp;
    SceneInfo bs;
    HsdParse(in.map.data(), in.map.size(), bp, p), HsdListScene(bp, bs, p);
    std::vector<SurfaceInfo> list;
    ShapeListSurfaces(bp, bs, list);
    const auto it = std::find_if(list.begin(), list.end(), [](const SurfaceInfo& s) { return s.model == 1 && s.usable; });
    Check(it != list.end() && it->texture && it->colors && std::fabs(it->size[0] - 8) < 0.01f && std::fabs(it->uv[2] - 1) < 1e-4f,
          "the surface list measures a mesh: its picture part and 8 units for a 4-unit quad scaled by 2");
  }
  {
    std::vector<uint8_t> bank(0x100, 0);
    Put32(bank, 0, 0x47505431), Put32(bank, 4, 0x20), Put32(bank, 8, 0x80), Put32(bank, 12, 4), Put32(bank, 16, 0x84);
    bank[0x20] = 0, bank[0x21] = 0x43;
    Put32(bank, 0x24, 5), Put32(bank, 0x28, 2), Put32(bank, 0x2C, 0x14), Put32(bank, 0x30, 0x54);
    bank[0x20 + 0x54 + 4] = 0, bank[0x20 + 0x54 + 5] = 30;
    ParticleBankInfo info;
    std::string why;
    Check(ParticleBankRead(bank.data(), bank.size(), info, why) && info.generators.size() == 2 && info.Find(5) && info.Find(5)->genLife == 0 && info.Find(6)->genLife == 30 &&
              !info.Find(0),
          "a particle file's effects are read (numbers from 5, one runs for ever): " + why);
    std::vector<uint8_t> other = bank;
    other[0x21] = 0x42;
    Check(!ParticleBankRead(other.data(), other.size(), info, why), "another particle file version is refused: " + why);
    const std::vector<float> pos = {-5, 0, -5, -5, 0, 5, 5, 0, 5, 5, 0, -5};
    const std::vector<uint16_t> idx = {0, 1, 2, 0, 2, 3};
    const std::vector<uint8_t> glb = MakeGlb(pos, {}, idx, {});
    MeshModel mm;
    Check(GltfRead(glb.data(), glb.size(), mm, why), "(the floor model for the effects test)");
    HsdArchive map = TinyMap();
    uint32_t root = 0, added = 0;
    HsdAddMeshModel(map, mm, 1, 0, 3, 0, 4, why, &root, &added);
    HsdArchive withFx = map;
    std::string problem;
    int host = -1;
    Check(HsdAddParticleModel(withFx, {{5, 10, 2, 20, 0}, {5, -10, 2, 20, 45}}, problem, &added, &host) && host == 1, "particle joints are added under the model that has a mesh: " + problem);
    std::vector<std::string> p;
    SceneInfo sc;
    const std::vector<uint8_t> out = HsdWrite(withFx);
    Check(HsdValidateMap(out.data(), out.size(), p, &sc) && sc.models.size() == 2 && sc.models[1].joints.size() == 3, "the map with them passes the check (its model has 2 more joints)");
    const JointInfo& j = sc.models[1].joints[1];
    Check((j.flags & 0x20) && withFx.U32(withFx.U32(j.offset + 0x10) + 4) == (5u << 6) && std::fabs(j.trans[0] - 7.f) < 1e-5f && std::fabs(j.trans[2] - 16.f) < 1e-5f,
          "a particle joint holds effect 5 and stands where it was asked (less its model's own place)");
    HsdArchive turned = TinyMap();
    HsdAddMeshModel(turned, mm, 2, 90, 3, 0, 4, why, &root, &added);
    HsdSetScale(turned, root, 2, 2, 2);
    host = -1;
    Check(HsdAddParticleModel(turned, {{5, 10, 2, 20, 0}}, problem, &added, &host) && host == 1, "particle joints under a turned, scaled root: " + problem);
    SceneInfo st;
    HsdListScene(turned, st, p);
    const JointInfo& tj = st.models[1].joints.back();
    Check(std::fabs(tj.trans[0] + 8.f) < 1e-4f && std::fabs(tj.trans[1] - 1.f) < 1e-4f && std::fabs(tj.trans[2] - 3.5f) < 1e-4f && std::fabs(tj.scale[0] - 0.5f) < 1e-5f,
          "... at the root's (-8, 1, 3.5), which the root's turn and scale bring to (10, 2, 20); its scale 1/2");
    const std::string fj = "{\"format\":\"xd-room\",\"version\":1,\"name\":\"t\",\"base\":\"b\",\"effects\":[{\"bank\":\"D2_x\",\"id\":5,\"at\":[1,2,3],\"turn\":30}]}";
    RoomRecipe fr;
    p.clear();
    Check(ParseRecipe(fj, fr, p) && fr.effects.size() == 1 && fr.effects[0].id == 5 && fr.effects[0].turn == 30 && fr.effects[0].loop, "a recipe with effects is read");
    RoomRecipe fr2;
    Check(ParseRecipe(RecipeToJson(fr), fr2, p) && RecipeToJson(fr2) == RecipeToJson(fr), "and written back");
    Check(!ParseRecipe("{\"format\":\"xd-room\",\"version\":1,\"name\":\"t\",\"base\":\"b\",\"effects\":[{\"bank\":\"D2_x\",\"at\":[1,2,3]}]}", fr2, p), "an effect without \"id\" is reported");
    Ccd c;
    CcdRecord rec = CcdNewRecord();
    CcdTri g[2];
    CcdMakeGround(-30, -30, 30, 30, 0, g);
    rec.block[kCcdWalk].tris = {g[0], g[1]};
    c.records.push_back(rec);
    RoomInputs in;
    in.map = HsdWrite(map), in.collision = CcdWrite(c);
    in.particleFiles = [&](const std::string& room, std::vector<RoomInputs::NamedFile>& files) {
      if (room != "D2_x") return false;
      files.emplace_back("fx", bank);
      return true;
    };
    RoomOutputs fo;
    p.clear();
    const bool ok = ApplyRecipe(fr, in, fo, p);
    for (const std::string& s : p) std::printf("  %s\n", s.c_str());
    Check(ok && fo.effects == 1 && fo.particleBank == bank && fo.particleBankName == "fx", "a recipe with effects is applied: the room gets that particle file");
    RoomRecipe once = fr;
    once.effects[0].id = 6;
    p.clear();
    Check(!ApplyRecipe(once, in, fo, p), "an effect that stops by itself is refused with \"loop\" true");
    once.effects[0].loop = false;
    p.clear();
    Check(ApplyRecipe(once, in, fo, p), "... and placed with \"loop\": false");
    once.effects[0].id = 9;
    p.clear();
    Check(!ApplyRecipe(once, in, fo, p) && !p.empty(), "an effect the file does not have is reported: " + (p.empty() ? std::string() : p[0]));
    RoomInputs same = in;
    same.baseParticleFiles.emplace_back("fx_base", bank);
    p.clear();
    Check(ApplyRecipe(fr, same, fo, p) && fo.particleBank.empty(), "the base room's own copy of the file is used (no second file)");
    RoomInputs own = in;
    own.baseParticleFiles.emplace_back("fx_base", other);
    p.clear();
    Check(ApplyRecipe(fr, own, fo, p) && fo.particleBank == bank, "a base room with another particle file gets this one in its place");
  }
  std::printf("%s\n", sFail == 0 ? "ALL OK" : "FAILED");
  return sFail == 0 ? 0 : 1;
}
