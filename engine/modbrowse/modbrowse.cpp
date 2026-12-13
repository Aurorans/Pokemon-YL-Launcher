#include "modbrowse.h"

#include "json.h"

#include <mods.h>
#include <modsafety.h>
#include <update.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <sstream>

namespace engine::modbrowse {

namespace fs = std::filesystem;
namespace json = engine::mods::json;

namespace {

std::string Lower(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

bool EndsWith(std::string_view s, std::string_view tail) {
  return s.size() >= tail.size() && s.substr(s.size() - tail.size()) == tail;
}

const json::Value* Field(const json::Value& v, const char* name) {
  if (v.kind != json::Value::Kind::Object) return nullptr;
  const auto it = v.fields.find(name);
  return it == v.fields.end() ? nullptr : &it->second;
}

std::string Str(const json::Value& v, const char* name) {
  const json::Value* f = Field(v, name);
  if (f == nullptr) return {};
  if (f->kind == json::Value::Kind::String) return f->text;
  if (f->kind == json::Value::Kind::Number) return json::Number(f->number);
  return {};
}

int64_t Int(const json::Value& v, const char* name) {
  const json::Value* f = Field(v, name);
  if (f == nullptr) return 0;
  if (f->kind == json::Value::Kind::Number) return static_cast<int64_t>(f->number);
  if (f->kind == json::Value::Kind::String) {
    char* end = nullptr;
    const long long n = std::strtoll(f->text.c_str(), &end, 10);
    return end != f->text.c_str() ? n : 0;
  }
  return 0;
}

bool Bool(const json::Value& v, const char* name) {
  const json::Value* f = Field(v, name);
  return f != nullptr && ((f->kind == json::Value::Kind::Bool && f->boolean) || (f->kind == json::Value::Kind::Number && f->number != 0));
}

bool ReadDoc(std::string_view text, json::Value& out, std::string& error) {
  json::Reader r(text);
  if (!r.Document(out)) {
    error = "not readable: " + r.Error();
    return false;
  }
  if (out.kind != json::Value::Kind::Object) {
    error = "not readable: not an object";
    return false;
  }
  return true;
}

void ReadPictures(const json::Value& record, std::vector<Picture>& out) {
  out.clear();
  const json::Value* media = Field(record, "_aPreviewMedia");
  const json::Value* images = media != nullptr ? Field(*media, "_aImages") : nullptr;
  if (images == nullptr || images->kind != json::Value::Kind::Array) return;
  for (const json::Value& im : images->items) {
    const std::string base = Str(im, "_sBaseUrl"), file = Str(im, "_sFile");
    if (base.empty() || file.empty()) continue;
    std::string small = Str(im, "_sFile220"), large = Str(im, "_sFile530");
    if (small.empty()) small = Str(im, "_sFile100");
    Picture p;
    p.small = base + "/" + (small.empty() ? file : small);
    p.large = base + "/" + (large.empty() ? file : large);
    out.push_back(std::move(p));
    if (out.size() >= 12) break;
  }
}

void ReadRecord(const json::Value& r, ModEntry& m) {
  m.id = static_cast<uint64_t>(Int(r, "_idRow"));
  m.name = Str(r, "_sName");
  if (const json::Value* sub = Field(r, "_aSubmitter")) m.author = Str(*sub, "_sName");
  m.version = Str(r, "_sVersion");
  if (const json::Value* cat = Field(r, "_aRootCategory")) m.category = Str(*cat, "_sName");
  if (m.category.empty()) {
    if (const json::Value* cat = Field(r, "_aCategory")) m.category = Str(*cat, "_sName");
  }
  m.pageUrl = Str(r, "_sProfileUrl");
  m.added = Int(r, "_tsDateAdded");
  m.modified = Int(r, "_tsDateModified");
  if (m.modified == 0) m.modified = m.added;
  if (Field(r, "_nLikeCount") != nullptr) m.likes = static_cast<uint64_t>(Int(r, "_nLikeCount"));
  if (Field(r, "_nViewCount") != nullptr) m.views = static_cast<uint64_t>(Int(r, "_nViewCount"));
  if (Field(r, "_nDownloadCount") != nullptr) m.downloads = static_cast<uint64_t>(Int(r, "_nDownloadCount"));
  ReadPictures(r, m.pictures);
  const std::string vis = Lower(Str(r, "_sInitialVisibility"));
  m.rated = Bool(r, "_bHasContentRatings") || (!vis.empty() && vis != "show");
  if (const json::Value* cr = Field(r, "_aContentRatings")) {
    m.ratings.clear();
    if (cr->kind == json::Value::Kind::Object) {
      for (const std::string& k : cr->order) {
        const json::Value& v = cr->fields.at(k);
        m.ratings.push_back(v.kind == json::Value::Kind::String && !v.text.empty() ? v.text : k);
      }
    } else if (cr->kind == json::Value::Kind::Array) {
      for (const json::Value& v : cr->items) {
        if (v.kind == json::Value::Kind::String) m.ratings.push_back(v.text);
      }
    }
    if (!m.ratings.empty()) m.rated = true;
  }
  m.obsolete = Bool(r, "_bIsObsolete");
  m.withheld = Bool(r, "_bIsWithheld");
  m.trashed = Bool(r, "_bIsTrashed");
  m.isPrivate = Bool(r, "_bIsPrivate");
}

void ReadStringList(const json::Value* v, std::vector<std::string>& out) {
  out.clear();
  if (v == nullptr || v->kind != json::Value::Kind::Array) return;
  for (const json::Value& s : v->items) {
    if (s.kind == json::Value::Kind::String) out.push_back(s.text);
  }
}

void ReadFile(const json::Value& f, FileEntry& e) {
  e.id = static_cast<uint64_t>(Int(f, "_idRow"));
  e.name = Str(f, "_sFile");
  e.size = static_cast<uint64_t>(Int(f, "_nFilesize"));
  e.md5 = Lower(Str(f, "_sMd5Checksum"));
  e.added = Int(f, "_tsDateAdded");
  e.version = Str(f, "_sVersion");
  e.description = Str(f, "_sDescription");
  e.url = Str(f, "_sDownloadUrl");
  e.avResult = Lower(Str(f, "_sAvResult"));
  e.analysisResult = Lower(Str(f, "_sAnalysisResult"));
  e.archived = Bool(f, "_bIsArchived");
  e.warnings.clear();
  if (const json::Value* w = Field(f, "_aAnalysisWarnings")) {
    if (w->kind == json::Value::Kind::Object) {
      for (const std::string& k : w->order) e.warnings.push_back(k);
    } else if (w->kind == json::Value::Kind::Array) {
      for (const json::Value& s : w->items) {
        if (s.kind == json::Value::Kind::String) e.warnings.push_back(s.text);
      }
    }
  }
}

std::string BaseName(const std::string& path) {
  const size_t slash = path.find_last_of('/');
  return Lower(slash == std::string::npos ? path : path.substr(slash + 1));
}

std::string Extension(const std::string& path) {
  const std::string base = BaseName(path);
  const size_t dot = base.find_last_of('.');
  return dot == std::string::npos ? std::string() : base.substr(dot);
}

bool DolphinPicture(const std::string& path) {
  const std::string base = BaseName(path);
  return base.rfind("tex1_", 0) == 0 && (EndsWith(base, ".png") || EndsWith(base, ".dds"));
}

bool HasPart(const std::string& lowerPath, std::string_view part) {
  return lowerPath.rfind(std::string(part) + "/", 0) == 0 || lowerPath.find("/" + std::string(part) + "/") != std::string::npos;
}

}

const char* KindName(uint32_t bit) {
  switch (bit) {
  case kTexturePack: return "Texture pack";
  case kDataMod: return "Data mod";
  case kScriptMod: return "Script mod";
  case kModels: return "Models";
  case kMaps: return "Maps";
  case kOtherMod: return "Mod";
  default: return "";
  }
}

std::string KindsText(uint32_t bits) {
  std::string out;
  for (uint32_t b = 1; b <= kOtherMod; b <<= 1) {
    if ((bits & b) == 0) continue;
    if (!out.empty()) out += ", ";
    out += KindName(b);
  }
  return out;
}

namespace gamebanana {

std::string IndexUrl(const std::string& api, uint64_t section, int page, int perPage) {
  return api + "/Mod/Index?_nPerpage=" + std::to_string(std::clamp(perPage, 1, 50)) + "&_nPage=" + std::to_string(std::max(page, 1)) +
         "&_aFilters%5BGeneric_Game%5D=" + std::to_string(section);
}

std::string ProfileUrl(const std::string& api, uint64_t modId) { return api + "/Mod/" + std::to_string(modId) + "/ProfilePage"; }

std::string FileListUrl(const std::string& api, uint64_t fileId) { return api + "/File/" + std::to_string(fileId) + "/RawFileList"; }

bool ParseIndex(std::string_view text, std::vector<ModEntry>& out, bool& complete, std::string& error) {
  json::Value doc;
  if (!ReadDoc(text, doc, error)) return false;
  const json::Value* records = Field(doc, "_aRecords");
  if (records == nullptr || records->kind != json::Value::Kind::Array) {
    error = "not a list of mods";
    return false;
  }
  complete = true;
  if (const json::Value* meta = Field(doc, "_aMetadata")) complete = Bool(*meta, "_bIsComplete");
  for (const json::Value& r : records->items) {
    if (r.kind != json::Value::Kind::Object) continue;
    if (!Str(r, "_sModelName").empty() && Str(r, "_sModelName") != "Mod") continue;
    ModEntry m;
    ReadRecord(r, m);
    if (m.id == 0 || m.name.empty()) continue;
    out.push_back(std::move(m));
  }
  return true;
}

bool ParseProfile(std::string_view text, ModEntry& mod, std::string& error) {
  json::Value doc;
  if (!ReadDoc(text, doc, error)) return false;
  if (static_cast<uint64_t>(Int(doc, "_idRow")) != mod.id && mod.id != 0) {
    error = "the profile is of another mod";
    return false;
  }
  const std::vector<Picture> keepPictures = mod.pictures;
  ReadRecord(doc, mod);
  if (mod.pictures.empty()) mod.pictures = keepPictures;
  mod.summary = Str(doc, "_sDescription");
  mod.text = PlainText(Str(doc, "_sText"));
  mod.license = PlainText(Str(doc, "_sLicense"));
  if (const json::Value* lc = Field(doc, "_aLicenseChecklist")) {
    ReadStringList(Field(*lc, "yes"), mod.allowYes);
    ReadStringList(Field(*lc, "ask"), mod.allowAsk);
    ReadStringList(Field(*lc, "no"), mod.allowNo);
  }
  mod.credits.clear();
  if (const json::Value* cr = Field(doc, "_aCredits"); cr != nullptr && cr->kind == json::Value::Kind::Array) {
    for (const json::Value& group : cr->items) {
      std::string names;
      if (const json::Value* authors = Field(group, "_aAuthors"); authors != nullptr && authors->kind == json::Value::Kind::Array) {
        for (const json::Value& a : authors->items) {
          std::string n = Str(a, "_sName");
          const std::string role = Str(a, "_sRole");
          if (!role.empty()) n += " (" + role + ")";
          if (n.empty()) continue;
          names += (names.empty() ? "" : ", ") + n;
        }
      }
      if (names.empty()) continue;
      const std::string g = Str(group, "_sGroupName");
      mod.credits.push_back(g.empty() ? names : g + ": " + names);
    }
  }
  std::vector<FileEntry> old = std::move(mod.files);
  mod.files.clear();
  if (const json::Value* files = Field(doc, "_aFiles"); files != nullptr && files->kind == json::Value::Kind::Array) {
    for (const json::Value& f : files->items) {
      FileEntry e;
      ReadFile(f, e);
      if (e.id == 0) continue;
      for (const FileEntry& o : old) {
        if (o.id == e.id && o.contentsKnown) {
          e.contentsKnown = true;
          e.contents = o.contents;
        }
      }
      mod.files.push_back(std::move(e));
    }
  }
  mod.detailed = true;
  mod.judged = false;
  return true;
}

}

namespace thunderstore {

bool ValidCommunity(const std::string& slug) {
  if (slug.empty() || slug.size() > 64) return false;
  for (unsigned char c : slug) {
    if (!std::isalnum(c) && c != '-' && c != '_') return false;
  }
  return true;
}

bool ValidPackageName(const std::string& name) {
  if (name.empty() || name.size() > 128) return false;
  for (unsigned char c : name) {
    if (!std::isalnum(c) && c != '_') return false;
    if (c >= 0x80) return false;
  }
  return true;
}

bool ValidVersion(const std::string& v) {
  int parts = 0;
  size_t i = 0;
  while (i <= v.size()) {
    size_t j = i;
    while (j < v.size() && std::isdigit(static_cast<unsigned char>(v[j]))) j++;
    if (j == i || j - i > 9) return false;
    parts++;
    if (j == v.size()) break;
    if (v[j] != '.') return false;
    i = j + 1;
  }
  return parts == 3;
}

std::string ListUrl(const std::string& api, const std::string& community) { return api + "/c/" + community + "/api/v1/package/"; }

uint64_t StableId(const std::string& name) {
  const std::string low = Lower(name);
  const std::string hex = Md5Hex(low.data(), low.size());
  const uint64_t id = std::strtoull(hex.substr(0, 16).c_str(), nullptr, 16);
  return id == 0 ? 1 : id;
}

int64_t ParseTime(const std::string& t) {
  int y = 0, mo = 0, d = 0, h = 0, mi = 0, sec = 0;
  if (std::sscanf(t.c_str(), "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &sec) < 6) return 0;
  if (y < 1970 || mo < 1 || mo > 12 || d < 1 || d > 31) return 0;
  const int yy = y - (mo <= 2 ? 1 : 0);
  const int era = yy / 400;
  const int yoe = yy - era * 400;
  const int doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  const int64_t days = static_cast<int64_t>(era) * 146097 + doe - 719468;
  return days * 86400 + h * 3600 + mi * 60 + sec;
}

bool ParseList(std::string_view text, std::vector<ModEntry>& out, std::string& error) {
  json::Value doc;
  json::Reader reader(text);
  if (!reader.Document(doc)) {
    error = "not readable: " + reader.Error();
    return false;
  }
  if (doc.kind != json::Value::Kind::Array) {
    error = "not a package list";
    return false;
  }
  for (const json::Value& p : doc.items) {
    if (p.kind != json::Value::Kind::Object) continue;
    ModEntry m;
    m.source = "thunderstore";
    m.author = Str(p, "owner");
    const std::string name = Str(p, "name");
    m.key = Str(p, "full_name");
    if (m.key.empty() && !m.author.empty() && !name.empty()) m.key = m.author + "-" + name;
    if (m.key.empty()) continue;
    m.id = StableId(m.key);
    m.name = name;
    for (char& c : m.name) {
      if (c == '_') c = ' ';
    }
    m.pageUrl = Str(p, "package_url");
    m.added = ParseTime(Str(p, "date_created"));
    m.modified = ParseTime(Str(p, "date_updated"));
    if (m.modified == 0) m.modified = m.added;
    if (const int64_t r = Int(p, "rating_score"); r > 0) m.likes = static_cast<uint64_t>(r);
    m.obsolete = Bool(p, "is_deprecated");
    if (Bool(p, "has_nsfw_content")) {
      m.rated = true;
      m.ratings.push_back("NSFW");
    }
    if (const json::Value* cats = Field(p, "categories"); cats != nullptr && cats->kind == json::Value::Kind::Array) {
      for (const json::Value& c : cats->items) {
        if (c.kind == json::Value::Kind::String && !c.text.empty()) m.category += (m.category.empty() ? "" : ", ") + c.text;
      }
    }
    const json::Value* versions = Field(p, "versions");
    bool first = true;
    if (versions != nullptr && versions->kind == json::Value::Kind::Array) {
      for (const json::Value& v : versions->items) {
        FileEntry f;
        f.key = Str(v, "full_name");
        const std::string number = Str(v, "version_number");
        if (f.key.empty()) f.key = m.key + "-" + number;
        f.id = StableId(f.key);
        f.name = f.key + ".zip";
        f.version = number;
        f.description = Str(v, "description");
        f.url = Str(v, "download_url");
        f.size = static_cast<uint64_t>(std::max<int64_t>(0, Int(v, "file_size")));
        f.sizeUnknown = f.size == 0;
        f.added = ParseTime(Str(v, "date_created"));
        f.contentsKnown = true;
        f.contents = {"mod.json"};
        f.archived = !first || (Field(v, "is_active") != nullptr && !Bool(v, "is_active"));
        m.downloads += static_cast<uint64_t>(std::max<int64_t>(0, Int(v, "downloads")));
        if (first) {
          m.version = number;
          m.summary = f.description;
          m.text = f.description;
          const std::string icon = Str(v, "icon");
          if (!icon.empty()) m.pictures.push_back({icon, icon});
        }
        first = false;
        m.files.push_back(std::move(f));
      }
    }
    m.detailed = true;
    out.push_back(std::move(m));
  }
  return true;
}

}

std::vector<std::string> ParseFileList(std::string_view text) {
  std::vector<std::string> out;
  size_t at = 0;
  while (at < text.size() && out.size() < 100000) {
    size_t end = text.find('\n', at);
    if (end == std::string_view::npos) end = text.size();
    std::string line(text.substr(at, end - at));
    at = end + 1;
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
    std::replace(line.begin(), line.end(), '\\', '/');
    while (line.rfind("./", 0) == 0) line.erase(0, 2);
    if (line.empty() || line.back() == '/') continue;
    out.push_back(std::move(line));
  }
  return out;
}

void ClassifyContents(FileEntry& f) {
  f.kinds = 0;
  f.pictures = 0;
  f.why.clear();
  f.blockReason.clear();
  if (!f.contentsKnown) {
    f.verdict = Verdict::Unknown;
    return;
  }
  for (const std::string& p : f.contents) {
    const std::string why = engine::modcheck::ExecutableNameReason(p);
    if (!why.empty()) {
      f.verdict = Verdict::Unsafe;
      f.why = "It holds a program.";
      return;
    }
  }
  int modJsonDepth = -1;
  std::string root;
  for (const std::string& p : f.contents) {
    const std::string low = Lower(p);
    const int depth = static_cast<int>(std::count(low.begin(), low.end(), '/'));
    if (BaseName(low) == "mod.json" && depth <= 1 && (modJsonDepth < 0 || depth < modJsonDepth)) {
      modJsonDepth = depth;
      root = depth == 0 ? std::string() : low.substr(0, low.find('/') + 1);
    }
  }
  static const char* const kSaves[] = {".gci", ".sav", ".raw", ".gcs", ".sav2"};
  static const char* const kDisc[] = {".iso", ".gcm", ".rvz", ".ciso", ".wbfs", ".gcz", ".nkit", ".dol", ".elf"};
  static const char* const kPatches[] = {".xdelta", ".ips", ".bps", ".ppf", ".ups", ".vcdiff"};
  static const char* const kArchives[] = {".zip", ".7z", ".rar", ".tar", ".gz", ".xz", ".bz2"};
  uint64_t pictures = 0, others = 0;
  bool saves = false, disc = false, patch = false, cheats = false, archive = false, riivolution = false, gameFiles = false;
  for (const std::string& p : f.contents) {
    const std::string low = Lower(p);
    const std::string ext = Extension(low), base = BaseName(low);
    for (const char* e : kSaves) saves |= ext == e;
    for (const char* e : kDisc) disc |= ext == e;
    for (const char* e : kPatches) patch |= ext == e;
    for (const char* e : kArchives) archive |= ext == e;
    cheats |= ext == ".ini" && (base.rfind("gxx", 0) == 0 || base.rfind("gc6", 0) == 0);
    cheats |= ext == ".gct";
    riivolution |= ext == ".xml" && HasPart(low, "riivolution");
    if (DolphinPicture(low)) {
      pictures++;
    } else if (modJsonDepth < 0) {
      gameFiles |= ext == ".fsys" || ext == ".rel" || ext == ".msg" || ext == ".thp" || (HasPart(low, "sys") && (base == "main.dol" || base == "boot.bin"));
      others++;
    }
  }
  if (modJsonDepth >= 0) {
    if (saves || disc || patch) {
      f.verdict = Verdict::NotForPort;
      f.why = saves ? "It holds a memory card save." : disc ? "It holds a disc image or a game program." : "It holds a patch file.";
      return;
    }
    if (archive) {
      f.verdict = Verdict::NotForPort;
      f.why = "It holds another packed archive (the launcher unpacks only one zip).";
      return;
    }
    if (modJsonDepth == 1) {
      for (const std::string& p : f.contents) {
        if (Lower(p).rfind(root, 0) != 0) {
          f.verdict = Verdict::NotForPort;
          f.why = "It has a mod.json but also files outside the mod's folder.";
          return;
        }
      }
    }
    for (const std::string& p : f.contents) {
      std::string low = Lower(p);
      if (!root.empty()) low = low.substr(root.size());
      if (low.rfind("games/", 0) == 0) {
        const size_t next = low.find('/', 6);
        low = next == std::string::npos ? std::string() : low.substr(next + 1);
      }
      if (DolphinPicture(low) || low.rfind("textures/", 0) == 0) f.kinds |= kTexturePack;
      else if (low.rfind("data/", 0) == 0 && EndsWith(low, ".json")) f.kinds |= kDataMod;
      else if (low.rfind("scripts/", 0) == 0) f.kinds |= kScriptMod;
      else if (low.rfind("rooms/", 0) == 0) f.kinds |= kMaps;
      else if (low.rfind("models/", 0) == 0 || EndsWith(low, ".glb") || EndsWith(low, ".gltf") || EndsWith(low, ".pkx") ||
               low.find("pkx_") != std::string::npos)
        f.kinds |= kModels;
      else if (low != "mod.json" && (low.rfind("files/", 0) == 0 || low.rfind("fsys/", 0) == 0 || low.rfind("sound/", 0) == 0 ||
                                      low.rfind("text/", 0) == 0 || low.rfind("story/", 0) == 0))
        f.kinds |= kOtherMod;
    }
    if (f.kinds == 0) f.kinds = kOtherMod;
    f.pictures = pictures;
    f.verdict = Verdict::PortMod;
    return;
  }
  if (saves) {
    f.verdict = Verdict::NotForPort;
    f.why = "It is a memory card save, not a mod.";
  } else if (disc) {
    f.verdict = Verdict::NotForPort;
    f.why = "It holds a disc image or a game program.";
  } else if (patch) {
    f.verdict = Verdict::NotForPort;
    f.why = "It is a patch for a disc image.";
  } else if (riivolution) {
    f.verdict = Verdict::NotForPort;
    f.why = "It is a Riivolution patch for an emulator.";
  } else if (cheats) {
    f.verdict = Verdict::NotForPort;
    f.why = "It is a list of cheat codes for an emulator.";
  } else if (archive) {
    f.verdict = Verdict::NotForPort;
    f.why = "It holds another packed archive (the launcher unpacks only one zip).";
  } else if (pictures > 0 && !gameFiles) {
    f.verdict = Verdict::TexturePack;
    f.kinds = kTexturePack;
    f.pictures = pictures;
  } else if (gameFiles) {
    f.verdict = Verdict::NotForPort;
    f.why = "It replaces the disc's files the emulator way (no mod.json).";
  } else {
    f.verdict = Verdict::NotForPort;
    f.why = "It is neither a port mod (no mod.json) nor a texture pack (no Dolphin-named pictures).";
  }
  (void)others;
}

const std::string* BlockList::FileReason(uint64_t id) const {
  const auto it = files.find(id);
  return it == files.end() ? nullptr : &it->second;
}

const std::string* BlockList::ModReason(uint64_t id) const {
  const auto it = mods.find(id);
  return it == mods.end() ? nullptr : &it->second;
}

const std::string* BlockList::PackageReason(const std::string& key) const {
  const auto it = packages.find(Lower(key));
  return it == packages.end() ? nullptr : &it->second;
}

const std::string* BlockList::VersionReason(const std::string& key) const {
  const auto it = versions.find(Lower(key));
  return it == versions.end() ? nullptr : &it->second;
}

bool ReadBlockList(std::string_view text, std::string_view publicKey, std::string_view product, BlockList& out, std::string& error) {
  out = BlockList();
  engine::update::Manifest m;
  if (!engine::update::ParseSignedManifest(text, publicKey, product, m, error)) return false;
  json::Value doc;
  if (!ReadDoc(text, doc, error)) return false;
  const json::Value* manifest = Field(doc, "manifest");
  if (manifest == nullptr) {
    error = "no manifest";
    return false;
  }
  out.known = true;
  out.date = m.date;
  const json::Value* mb = Field(*manifest, "mod_browser");
  if (mb == nullptr || mb->kind != json::Value::Kind::Object) return true;
  out.section = static_cast<uint64_t>(std::max<int64_t>(0, Int(*mb, "gamebanana_game")));
  if (const std::string community = Str(*mb, "thunderstore_community"); thunderstore::ValidCommunity(community)) out.thunderstoreCommunity = community;
  if (const json::Value* list = Field(*mb, "blocked"); list != nullptr && list->kind == json::Value::Kind::Array) {
    for (const json::Value& b : list->items) {
      std::string reason = Str(b, "reason");
      if (reason.empty()) reason = "removed for safety";
      if (const int64_t f = Int(b, "file"); f > 0) out.files[static_cast<uint64_t>(f)] = reason;
      if (const int64_t mo = Int(b, "mod"); mo > 0) out.mods[static_cast<uint64_t>(mo)] = reason;
      if (const std::string pk = Str(b, "package"); !pk.empty()) out.packages[Lower(pk)] = reason;
      if (const std::string vk = Str(b, "version"); !vk.empty()) out.versions[Lower(vk)] = reason;
    }
  }
  return true;
}

void Judge(ModEntry& mod, const JudgeRules& rules) {
  mod.kinds = 0;
  mod.listed = false;
  mod.hiddenWhy.clear();
  const std::string* modBlocked = rules.block != nullptr ? rules.block->ModReason(mod.id) : nullptr;
  if (modBlocked == nullptr && rules.block != nullptr && !mod.key.empty()) modBlocked = rules.block->PackageReason(mod.key);
  bool unknown = false;
  for (FileEntry& f : mod.files) {
    ClassifyContents(f);
    const std::string* fileBlocked = rules.block != nullptr ? rules.block->FileReason(f.id) : nullptr;
    if (fileBlocked == nullptr && rules.block != nullptr && !f.key.empty()) fileBlocked = rules.block->VersionReason(f.key);
    if (modBlocked != nullptr || fileBlocked != nullptr) {
      f.verdict = Verdict::Unsafe;
      f.why = "On the port's safety block list.";
      f.blockReason = *(modBlocked != nullptr ? modBlocked : fileBlocked);
      continue;
    }
    if (!f.avResult.empty() && f.avResult != "clean") {
      f.verdict = Verdict::Unsafe;
      f.why = "GameBanana's virus scan did not pass it.";
      continue;
    }
    if (!f.analysisResult.empty() && f.analysisResult != "ok") {
      f.verdict = Verdict::Unsafe;
      f.why = "GameBanana's file analysis did not pass it.";
      continue;
    }
    if (std::find(f.warnings.begin(), f.warnings.end(), "contains_exe") != f.warnings.end()) {
      f.verdict = Verdict::Unsafe;
      f.why = "GameBanana found a program in it.";
      continue;
    }
    const std::string ext = Extension(Lower(f.name));
    if (ext != ".zip") {
      if (f.verdict == Verdict::PortMod || f.verdict == Verdict::TexturePack || f.verdict == Verdict::Unknown) {
        f.verdict = Verdict::NotForPort;
        f.why = "The launcher installs .zip files only. Get it from its page on GameBanana.";
      }
      continue;
    }
    if (rules.portSince > 0 && f.added > 0 && f.added < rules.portSince && f.verdict != Verdict::Unknown) {
      f.verdict = Verdict::NotForPort;
      f.why = "It was uploaded before the PC port was released.";
      continue;
    }
    if (f.verdict == Verdict::Unknown) unknown = true;
    if (f.Usable() && !f.archived) {
      mod.listed = true;
      mod.kinds |= f.kinds;
    }
  }
  mod.judged = !unknown;
  if (modBlocked != nullptr) mod.hiddenWhy = "on the safety block list: " + *modBlocked;
  else if (mod.withheld || mod.trashed || mod.isPrivate) mod.hiddenWhy = "withheld, removed or private on GameBanana";
  else if (mod.obsolete) mod.hiddenWhy = "marked obsolete by its author";
  else if (!mod.listed && !unknown) mod.hiddenWhy = mod.files.empty() ? "no files" : "no file for the port";
  if (!mod.hiddenWhy.empty()) mod.listed = false;
}

bool Matches(const ModEntry& mod, const std::string& search) {
  const std::string hay = Lower(mod.name + "\n" + mod.author + "\n" + mod.summary + "\n" + KindsText(mod.kinds) + "\n" + mod.category);
  std::istringstream words(Lower(search));
  std::string w;
  while (words >> w) {
    if (hay.find(w) == std::string::npos) return false;
  }
  return true;
}

std::vector<size_t> Filter(const std::vector<ModEntry>& mods, const std::string& search, uint32_t kinds, Sort sort) {
  std::vector<size_t> out;
  for (size_t i = 0; i < mods.size(); i++) {
    const ModEntry& m = mods[i];
    if (!m.listed) continue;
    if (kinds != 0 && (m.kinds & kinds) == 0) continue;
    if (!Matches(m, search)) continue;
    out.push_back(i);
  }
  std::stable_sort(out.begin(), out.end(), [&](size_t a, size_t b) {
    const ModEntry &x = mods[a], &y = mods[b];
    switch (sort) {
    case Sort::Newest: return x.added > y.added;
    case Sort::Updated: return x.modified > y.modified;
    case Sort::Downloads: return x.downloads > y.downloads;
    case Sort::Likes: return x.likes > y.likes;
    case Sort::Name: return Lower(x.name) < Lower(y.name);
    }
    return false;
  });
  return out;
}

namespace {

std::string Quote(const std::string& s) {
  std::string out = "\"";
  for (unsigned char c : s) {
    if (c == '"' || c == '\\') {
      out += '\\';
      out += static_cast<char>(c);
    } else if (c < 0x20) {
      char buf[8];
      std::snprintf(buf, sizeof buf, "\\u%04x", c);
      out += buf;
    } else {
      out += static_cast<char>(c);
    }
  }
  return out + "\"";
}

}

std::vector<Origin> LoadOrigins(const fs::path& file) {
  std::vector<Origin> out;
  std::ifstream in(file, std::ios::binary);
  if (!in) return out;
  std::stringstream ss;
  ss << in.rdbuf();
  json::Value doc;
  std::string error;
  if (!ReadDoc(ss.str(), doc, error)) return out;
  const json::Value* list = Field(doc, "installed");
  if (list == nullptr || list->kind != json::Value::Kind::Array) return out;
  for (const json::Value& v : list->items) {
    Origin o;
    o.localId = Str(v, "local_id");
    o.pack = Bool(v, "pack");
    o.source = Str(v, "source");
    o.key = Str(v, "key");
    o.mod = static_cast<uint64_t>(Int(v, "mod"));
    o.file = static_cast<uint64_t>(Int(v, "file"));
    o.md5 = Str(v, "md5");
    o.fileName = Str(v, "file_name");
    o.version = Str(v, "version");
    o.name = Str(v, "name");
    o.fileAdded = Int(v, "file_added");
    o.installedAt = Int(v, "installed_at");
    if (o.localId.empty() || o.mod == 0) continue;
    out.push_back(std::move(o));
  }
  return out;
}

bool SaveOrigins(const fs::path& file, const std::vector<Origin>& origins) {
  std::error_code ec;
  fs::create_directories(file.parent_path(), ec);
  std::string text = "{\n  \"format\": 1,\n  \"installed\": [";
  for (size_t i = 0; i < origins.size(); i++) {
    const Origin& o = origins[i];
    text += std::string(i ? "," : "") + "\n    {\"local_id\": " + Quote(o.localId) + ", \"pack\": " + (o.pack ? "true" : "false") +
            ", \"source\": " + Quote(o.source) + ", \"key\": " + Quote(o.key) + ", \"mod\": " + std::to_string(o.mod) + ", \"file\": " + std::to_string(o.file) +
            ", \"md5\": " + Quote(o.md5) + ", \"file_name\": " + Quote(o.fileName) + ", \"version\": " + Quote(o.version) +
            ", \"name\": " + Quote(o.name) + ", \"file_added\": " + std::to_string(o.fileAdded) +
            ", \"installed_at\": " + std::to_string(o.installedAt) + "}";
  }
  text += "\n  ]\n}\n";
  const fs::path part = file.string() + ".part";
  {
    std::ofstream out(part, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << text;
    if (!out) return false;
  }
  fs::rename(part, file, ec);
  if (ec) {
    fs::remove(file, ec);
    fs::rename(part, file, ec);
  }
  return !ec;
}

const Origin* OriginOfMod(const std::vector<Origin>& origins, uint64_t modId) {
  const Origin* best = nullptr;
  for (const Origin& o : origins) {
    if (o.mod == modId && (best == nullptr || o.installedAt >= best->installedAt)) best = &o;
  }
  return best;
}

const Origin* OriginOfLocal(const std::vector<Origin>& origins, const std::string& localId, bool pack) {
  for (const Origin& o : origins) {
    if (o.pack == pack && Lower(o.localId) == Lower(localId)) return &o;
  }
  return nullptr;
}

void PutOrigin(std::vector<Origin>& origins, const Origin& o) {
  origins.erase(std::remove_if(origins.begin(), origins.end(),
                               [&](const Origin& x) { return x.pack == o.pack && Lower(x.localId) == Lower(o.localId); }),
                origins.end());
  origins.push_back(o);
}

const FileEntry* NewerFile(const ModEntry& mod, const Origin& installed) {
  const Verdict want = installed.pack ? Verdict::TexturePack : Verdict::PortMod;
  bool stillThere = false;
  for (const FileEntry& f : mod.files) stillThere |= f.id == installed.file && !f.archived;
  const FileEntry* best = nullptr;
  for (const FileEntry& f : mod.files) {
    if (f.verdict != want || f.archived || f.id == installed.file) continue;
    if (stillThere && f.added <= installed.fileAdded) continue;
    if (best == nullptr || f.added > best->added) best = &f;
  }
  return best;
}

std::string Squash(std::string_view text) {
  std::string out;
  for (unsigned char c : text) {
    if (std::isalnum(c)) out += static_cast<char>(std::tolower(c));
  }
  return out;
}

std::string StoreGame(const ModEntry& m) {
  bool xd = false, xg = false;
  std::string_view rest = m.category;
  while (!rest.empty()) {
    const size_t comma = rest.find(',');
    const std::string word = Squash(rest.substr(0, comma));
    rest = comma == std::string_view::npos ? std::string_view() : rest.substr(comma + 1);
    xd |= word == "xd" || word == "pokemonxd";
    xg |= word == "xg" || word == "pokemonxg";
  }
  return xd == xg ? std::string() : xd ? std::string("XD") : std::string("XG");
}

Match MatchInstalled(const ModEntry& m, const Installed& in) {
  const std::string game = StoreGame(m);
  if (!game.empty() && !in.gameTag.empty() && in.gameTag.find(game) == std::string::npos) return Match::None;
  if (!m.key.empty()) {
    const size_t dash = m.key.find('-');
    const std::string package = dash == std::string::npos ? m.key : m.key.substr(dash + 1);
    if (Lower(in.folderName) == Lower(m.key)) return Match::Package;
    if (!in.storePackage.empty()) return Squash(in.storePackage) == Squash(package) ? Match::Package : Match::None;
    const std::string p = Squash(package);
    if (p.size() >= 3 && (p == Squash(in.id) || p == Squash(in.name))) return Match::Name;
    return Match::None;
  }
  const std::string n = Squash(m.name);
  if (n.size() >= 3 && (n == Squash(in.id) || n == Squash(in.name))) return Match::Name;
  return Match::None;
}

std::string NeedsPortOf(const ModEntry& m) {
  static const std::string kNeeds = "Needs Pokemon XD PC ";
  for (const std::string* t : {&m.summary, &m.text}) {
    if (t->compare(0, kNeeds.size(), kNeeds) != 0) continue;
    size_t end = kNeeds.size();
    while (end < t->size() && (std::isdigit(static_cast<unsigned char>((*t)[end])) || (*t)[end] == '.')) end++;
    std::string v = t->substr(kNeeds.size(), end - kNeeds.size());
    while (!v.empty() && v.back() == '.') v.pop_back();
    return v;
  }
  return std::string();
}

const FileEntry* NewestModFile(const ModEntry& m) {
  const FileEntry* best = nullptr;
  for (const FileEntry& f : m.files) {
    if (f.verdict != Verdict::PortMod || f.archived) continue;
    if (best == nullptr || f.added > best->added) best = &f;
  }
  return best;
}

StoreStatus Compare(const ModEntry& m, const Installed& in, std::string_view portVersion) {
  StoreStatus s;
  s.file = NewestModFile(m);
  if (s.file != nullptr && !s.file->version.empty()) s.storeVersion = s.file->version;
  else s.storeVersion = m.version;
  if (s.storeVersion.empty() || in.version.empty()) {
    s.standing = Standing::VersionUnknown;
    return s;
  }
  const int c = engine::mods::CompareVersions(s.storeVersion, in.version);
  if (c == 0) {
    s.standing = Standing::UpToDate;
  } else if (c < 0) {
    s.standing = Standing::NewerThanStore;
  } else {
    const std::string needs = NeedsPortOf(m);
    if (!needs.empty() && !portVersion.empty() && engine::mods::CompareVersions(needs, portVersion) > 0) {
      s.standing = Standing::UpdateNeedsPort;
      s.needsPort = needs;
    } else {
      s.standing = s.file != nullptr ? Standing::UpdateAvailable : Standing::VersionUnknown;
    }
  }
  return s;
}

std::string PlainText(std::string_view html) {
  std::string out;
  out.reserve(html.size());
  size_t i = 0;
  const auto newline = [&](bool soft) {
    while (!out.empty() && out.back() == ' ') out.pop_back();
    if (soft && (out.empty() || out.back() == '\n')) return;
    out += '\n';
  };
  while (i < html.size()) {
    const char c = html[i];
    if (c == '<') {
      const size_t end = html.find('>', i);
      if (end == std::string_view::npos) break;
      std::string tag = Lower(html.substr(i + 1, end - i - 1));
      i = end + 1;
      const bool closing = !tag.empty() && tag.front() == '/';
      while (!tag.empty() && (tag.front() == '/' || tag.front() == ' ')) tag.erase(0, 1);
      const std::string name = tag.substr(0, tag.find_first_of(" /\t\n"));
      if (name == "br") {
        newline(false);
      } else if (name == "p" || name == "div" || name == "tr" || name == "h1" || name == "h2" || name == "h3" || name == "h4" ||
                 name == "hr" || name == "ul" || name == "ol") {
        newline(true);
      } else if (name == "li") {
        newline(true);
        if (!closing) out += "- ";
      } else if ((name == "script" || name == "style") && !closing) {
        const size_t close = Lower(html.substr(i)).find("</" + name);
        i = close == std::string::npos ? html.size() : i + close;
      }
      continue;
    }
    if (c == '&') {
      const size_t semi = html.find(';', i);
      if (semi != std::string_view::npos && semi - i <= 10) {
        const std::string ent(html.substr(i + 1, semi - i - 1));
        uint32_t cp = 0;
        if (ent == "amp") cp = '&';
        else if (ent == "lt") cp = '<';
        else if (ent == "gt") cp = '>';
        else if (ent == "quot") cp = '"';
        else if (ent == "apos" || ent == "#39") cp = '\'';
        else if (ent == "nbsp") cp = ' ';
        else if (!ent.empty() && ent[0] == '#') {
          cp = static_cast<uint32_t>(ent.size() > 1 && (ent[1] == 'x' || ent[1] == 'X') ? std::strtoul(ent.c_str() + 2, nullptr, 16)
                                                                                         : std::strtoul(ent.c_str() + 1, nullptr, 10));
        }
        if (cp != 0 && cp < 0x110000) {
          if (cp < 0x80) out += static_cast<char>(cp);
          else if (cp < 0x800) {
            out += static_cast<char>(0xC0 | cp >> 6);
            out += static_cast<char>(0x80 | (cp & 0x3F));
          } else if (cp < 0x10000) {
            out += static_cast<char>(0xE0 | cp >> 12);
            out += static_cast<char>(0x80 | (cp >> 6 & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
          } else {
            out += static_cast<char>(0xF0 | cp >> 18);
            out += static_cast<char>(0x80 | (cp >> 12 & 0x3F));
            out += static_cast<char>(0x80 | (cp >> 6 & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
          }
          i = semi + 1;
          continue;
        }
      }
    }
    if (c == '\r') {
      i++;
      continue;
    }
    if (c == '\n' || c == '\t') {
      if (!out.empty() && out.back() != ' ' && out.back() != '\n') out += ' ';
      i++;
      continue;
    }
    if (c == ' ' && !out.empty() && (out.back() == ' ' || out.back() == '\n')) {
      i++;
      continue;
    }
    out += c;
    i++;
  }
  std::string squeezed;
  int newlines = 0;
  for (char ch : out) {
    if (ch == '\n') {
      if (++newlines > 2) continue;
      while (!squeezed.empty() && squeezed.back() == ' ') squeezed.pop_back();
    } else if (ch != ' ' || newlines == 0) {
      newlines = 0;
    } else {
      continue;
    }
    squeezed += ch;
  }
  while (!squeezed.empty() && (squeezed.front() == '\n' || squeezed.front() == ' ')) squeezed.erase(0, 1);
  while (!squeezed.empty() && (squeezed.back() == '\n' || squeezed.back() == ' ')) squeezed.pop_back();
  return squeezed;
}

namespace {
struct Md5 {
  uint32_t a = 0x67452301, b = 0xefcdab89, c = 0x98badcfe, d = 0x10325476;
  uint64_t length = 0;
  uint8_t buffer[64] = {};
  size_t used = 0;
  static uint32_t Rol(uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }
  void Block(const uint8_t* p) {
    static const uint32_t K[64] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501, 0x698098d8, 0x8b44f7af, 0xffff5bb1,
        0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821, 0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453,
        0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a, 0xfffa3942,
        0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70, 0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
        0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665, 0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d,
        0x85845dd1, 0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
    static const int S[64] = {7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20,
                              4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21};
    uint32_t m[16];
    for (int i = 0; i < 16; i++) {
      m[i] = static_cast<uint32_t>(p[i * 4]) | static_cast<uint32_t>(p[i * 4 + 1]) << 8 | static_cast<uint32_t>(p[i * 4 + 2]) << 16 |
             static_cast<uint32_t>(p[i * 4 + 3]) << 24;
    }
    uint32_t A = a, B = b, C = c, D = d;
    for (int i = 0; i < 64; i++) {
      uint32_t F;
      int g;
      if (i < 16) {
        F = (B & C) | (~B & D);
        g = i;
      } else if (i < 32) {
        F = (D & B) | (~D & C);
        g = (5 * i + 1) % 16;
      } else if (i < 48) {
        F = B ^ C ^ D;
        g = (3 * i + 5) % 16;
      } else {
        F = C ^ (B | ~D);
        g = (7 * i) % 16;
      }
      const uint32_t t = D;
      D = C;
      C = B;
      B = B + Rol(A + F + K[i] + m[g], S[i]);
      A = t;
    }
    a += A;
    b += B;
    c += C;
    d += D;
  }
  void Add(const uint8_t* p, size_t n) {
    length += n;
    while (n > 0) {
      const size_t take = std::min(n, sizeof buffer - used);
      std::memcpy(buffer + used, p, take);
      used += take;
      p += take;
      n -= take;
      if (used == sizeof buffer) {
        Block(buffer);
        used = 0;
      }
    }
  }
  std::string Hex() {
    const uint64_t bits = length * 8;
    const uint8_t one = 0x80, zero = 0;
    Add(&one, 1);
    while (used != 56) Add(&zero, 1);
    uint8_t len[8];
    for (int i = 0; i < 8; i++) len[i] = static_cast<uint8_t>(bits >> (8 * i));
    Add(len, 8);
    std::string out;
    char buf[3];
    for (uint32_t v : {a, b, c, d}) {
      for (int i = 0; i < 4; i++) {
        std::snprintf(buf, sizeof buf, "%02x", (v >> (8 * i)) & 0xFF);
        out += buf;
      }
    }
    return out;
  }
};
}

std::string Md5Hex(const void* data, size_t size) {
  Md5 m;
  m.Add(static_cast<const uint8_t*>(data), size);
  return m.Hex();
}

bool Md5File(const fs::path& file, std::string& hex, std::string& error) {
  std::ifstream in(file, std::ios::binary);
  if (!in) {
    error = "can't open the file";
    return false;
  }
  Md5 m;
  std::vector<char> buf(1 << 16);
  while (in) {
    in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
    const std::streamsize got = in.gcount();
    if (got > 0) m.Add(reinterpret_cast<const uint8_t*>(buf.data()), static_cast<size_t>(got));
  }
  if (in.bad()) {
    error = "can't read the file";
    return false;
  }
  hex = m.Hex();
  return true;
}

std::string Ago(int64_t then, int64_t now) {
  if (then <= 0) return {};
  const int64_t s = std::max<int64_t>(0, now - then);
  const auto n = [](int64_t v, const char* one, const char* many) { return std::to_string(v) + " " + (v == 1 ? one : many) + " ago"; };
  if (s < 3600) return s < 120 ? "just now" : n(s / 60, "minute", "minutes");
  if (s < 86400) return n(s / 3600, "hour", "hours");
  if (s < 86400 * 60) return n(s / 86400, "day", "days");
  if (s < 86400 * 730) return n(s / (86400 * 30), "month", "months");
  return n(s / (86400 * 365), "year", "years");
}

std::string SizeText(uint64_t bytes) {
  char buf[32];
  if (bytes < 1024) std::snprintf(buf, sizeof buf, "%llu bytes", static_cast<unsigned long long>(bytes));
  else if (bytes < (1ull << 20)) std::snprintf(buf, sizeof buf, "%.0f KB", bytes / 1024.0);
  else if (bytes < (1ull << 30)) std::snprintf(buf, sizeof buf, "%.1f MB", bytes / 1048576.0);
  else std::snprintf(buf, sizeof buf, "%.2f GB", bytes / 1073741824.0);
  return buf;
}

bool SiteUrlAllowed(const std::string& url, bool allowLocal, Site site) {
  const std::string low = Lower(url);
  if (allowLocal && (low.rfind("http://127.0.0.1:", 0) == 0 || low.rfind("http://127.0.0.1/", 0) == 0 ||
                     low.rfind("http://localhost:", 0) == 0 || low.rfind("http://localhost/", 0) == 0)) {
    return true;
  }
  if (low.rfind("https://", 0) != 0) return false;
  const size_t hostEnd = low.find_first_of("/?#:", 8);
  const std::string host = low.substr(8, hostEnd == std::string::npos ? std::string::npos : hostEnd - 8);
  if (host.find('@') != std::string::npos) return false;
  if (hostEnd != std::string::npos && low[hostEnd] == ':') return false;
  if (site == Site::Thunderstore) return host == "thunderstore.io" || EndsWith(host, ".thunderstore.io");
  return host == "gamebanana.com" || EndsWith(host, ".gamebanana.com");
}

std::string CacheName(const std::string& key, const std::string& ext) {
  std::string e = Lower(ext);
  if (e.empty() || e.size() > 6 || e.find_first_not_of(".abcdefghijklmnopqrstuvwxyz0123456789") != std::string::npos) e = ".bin";
  if (e[0] != '.') e = "." + e;
  return Md5Hex(key.data(), key.size()) + e;
}

}
