#include "make_script.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <sstream>

#include "gs_formats.h"
#include <chrono>

#include "make_internal.h"
#include "make_tools.h"
#include "pbr_batch.h"
#include "script_host.h"

namespace fs = std::filesystem;
using engine::script::Value;

namespace engine::make {

bool SafeRelativePath(const std::string& path, std::string& why) {
  if (path.empty()) return why = "the path is empty", false;
  if (path.size() > 200) return why = "the path is too long", false;
  if (path[0] == '/') return why = "the path must be relative (no leading '/')", false;
  size_t i = 0;
  while (i <= path.size()) {
    const size_t j = path.find('/', i);
    const std::string seg = path.substr(i, j == std::string::npos ? std::string::npos : j - i);
    if (seg.empty()) return why = "the path has an empty part (\"//\" or a trailing '/')", false;
    if (seg == "." || seg == "..") return why = "the path has \".\" or \"..\" in it", false;
    if (seg.size() > 80) return why = "a part of the path is too long", false;
    for (unsigned char c : seg) {
      if (c < 0x20 || c == 0x7f || std::strchr("\\:*?\"<>|", c) != nullptr)
        return why = "the path has a character that is not allowed (\\ : * ? \" < > | or a control character)", false;
    }
    if (seg.back() == '.' || seg.back() == ' ') return why = "a part of the path ends with a dot or a space", false;
    std::string stem = seg.substr(0, seg.find('.'));
    std::transform(stem.begin(), stem.end(), stem.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    if (stem == "con" || stem == "prn" || stem == "aux" || stem == "nul" ||
        ((stem.rfind("com", 0) == 0 || stem.rfind("lpt", 0) == 0) && stem.size() == 4 && stem[3] >= '0' && stem[3] <= '9'))
      return why = "a part of the path is a reserved device name", false;
    if (j == std::string::npos) break;
    i = j + 1;
  }
  return true;
}

namespace {

std::string U8(const fs::path& p, bool generic = true);

constexpr const char* kPrelude = R"LUAU(
MAKE_API = 1
disc = {id = disc_id, dol_sha1 = disc_dol_sha1, list = disc_list, read = disc_read}
disc.entries = function(file) return disc2_entries("", file) end
disc.extract = function(file, index) return disc2_extract("", file, index) end
disc.extra = function(name)
  if not disc2_has(name) then fail_no_disc(name) end
  return {
    id = function() return disc2_id(name) end,
    dol_sha1 = function() return disc2_dol_sha1(name) end,
    list = function(prefix) return disc2_list(name, prefix) end,
    read = function(file) return disc2_read(name, file) end,
    entries = function(file) return disc2_entries(name, file) end,
    extract = function(file, index) return disc2_extract(name, file, index) end,
  }
end
disc.has_extra = disc2_has
model = {graft_hair = model_graft_hair, retarget = model_retarget, battle_from_own = model_battle_from_own, battle_aura = model_battle_aura, part_map = model_part_map}
picture = {fit = picture_fit, frames = picture_frames, png = picture_png, size = picture_size}
texture = {find = texture_find, list = texture_list}
render = {pictures = render_pictures}
mod = {read = mod_read, list = mod_list}
out = {write = out_write}
fsys = {open = fsys_open, count = fsys_count, entry = fsys_entry, find = fsys_find, extract = fsys_extract}
tiga = {edit = tiga_edit, plan_texts = tiga_plan_texts}
msgbank = {add = msgbank_add}
function be32(s, off)
  local a, b, c, d = string.byte(s, off + 1, off + 4)
  return ((a * 256 + b) * 256 + c) * 256 + d
end
function put_be32(n)
  return string.char(bit32.rshift(n, 24) % 256, bit32.rshift(n, 16) % 256, bit32.rshift(n, 8) % 256, n % 256)
end
)LUAU";

struct Archive {
  std::vector<uint8_t> data;
  FsysArchive a{};
};

struct Ctx {
  const Env& env;
  fs::path tmp;
  size_t files = 0, total = 0;
  std::map<std::string, size_t> written;
  std::vector<std::unique_ptr<Archive>> archives;
  long long count = -1;
  std::string unit, units, description;
  std::string canonicalMod;
  std::chrono::steady_clock::time_point started = std::chrono::steady_clock::now();
  uint64_t work = 0;
  std::string cacheKey;
  std::vector<uint8_t> cacheData;
  std::vector<pbr::FsysEntry> cacheEntries;
  explicit Ctx(const Env& e) : env(e) {}
  bool Charge(uint64_t units, std::string& error) {
    work += units;
    if (work > env.workBudget) {
      error = "the make script used more native work than a make script may (its model, picture and disc tools handled more than " +
              std::to_string(env.workBudget >> 20) + " MB)";
      return false;
    }
    if (std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count() > env.seconds) {
      error = "the make script ran longer than a make script may (" + std::to_string(int(env.seconds)) + " seconds)";
      return false;
    }
    return true;
  }
  const DiscAccess* Disc(const std::string& name) const {
    if (name.empty()) return &env.disc;
    const auto it = env.extraDiscs.find(name);
    return it == env.extraDiscs.end() ? nullptr : &it->second;
  }
  bool Open(const std::string& disc, const std::string& file, std::string& error) {
    const std::string key = disc + "|" + file;
    if (key == cacheKey) return true;
    const DiscAccess* d = Disc(disc);
    if (d == nullptr || !d->read) {
      error = "no such disc";
      return false;
    }
    std::vector<uint8_t> bytes;
    if (!d->read(file, bytes)) {
      error = file + " is not on the disc";
      return false;
    }
    std::vector<pbr::FsysEntry> entries = pbr::fsys_entries(bytes);
    if (entries.empty()) {
      error = file + " is not an archive (FSYS) the port can read";
      return false;
    }
    cacheKey = key;
    cacheData = std::move(bytes);
    cacheEntries = std::move(entries);
    return true;
  }
};

using detail::FromBytes;
using detail::Number;
using detail::Text;
using detail::ToBytes;

bool ModFile(Ctx& c, const std::string& rel, fs::path& real, std::string& error) {
  if (!SafeRelativePath(rel, error)) return false;
  const fs::path p = c.env.modFolder / fs::u8path(rel);
  std::error_code ec;
  real = fs::weakly_canonical(p, ec);
  if (ec) {
    error = "can't resolve " + rel;
    return false;
  }
  const std::string a = c.canonicalMod, b = U8(real);
  if (b.size() <= a.size() || b.compare(0, a.size(), a) != 0 || b[a.size()] != '/') {
    error = "the path leaves the mod's folder";
    return false;
  }
  return true;
}

Archive* Arch(Ctx& c, int64_t h, const char* fn, std::string& error) {
  if (h < 1 || size_t(h) > c.archives.size()) {
    error = std::string(fn) + ": not an open archive";
    return nullptr;
  }
  return c.archives[size_t(h) - 1].get();
}

std::string U8(const fs::path& p, bool generic) {
  const auto u = generic ? p.generic_u8string() : p.u8string();
  return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}

std::string Lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
  return s;
}

void Register(engine::script::Host& host, Ctx& c) {
  const Env& env = c.env;
  host.SetApi("disc_id", [&](const std::string&, const std::vector<Value>&, std::string&) { return Value::Text(env.disc.id); });
  host.SetApi("disc_dol_sha1", [&](const std::string&, const std::vector<Value>&, std::string&) { return Value::Text(env.disc.dolSha1); });
  host.SetApi("disc_list", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    std::string prefix;
    if (!a.empty()) {
      const std::string* p = nullptr;
      if (!Text(a, 0, "disc_list", "the prefix", error, p)) return Value();
      prefix = Lower(*p);
    }
    const std::vector<std::string> names = env.disc.list ? env.disc.list() : std::vector<std::string>();
    std::vector<std::string> keep;
    for (const std::string& n : names) {
      if (Lower(n).compare(0, prefix.size(), prefix) == 0) keep.push_back(n);
    }
    std::sort(keep.begin(), keep.end());
    if (keep.size() > 20000) keep.resize(20000);
    Value list = Value::List();
    for (const std::string& n : keep) list.Add(Value::Text(n));
    return list;
  });
  host.SetApi("disc_read", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* name = nullptr;
    if (!Text(a, 0, "disc_read", "the file name", error, name)) return Value();
    std::vector<uint8_t> bytes;
    if (!env.disc.read || !env.disc.read(*name, bytes)) return Value();
    if (bytes.size() > c.env.caps.readBytes) {
      error = "disc_read: " + *name + " is bigger than a make script may read";
      return Value();
    }
    if (!c.Charge(bytes.size(), error)) return Value();
    return Value::Text(ToBytes(bytes));
  });
  host.SetApi("fail_no_disc", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string name = a.empty() || a[0].kind != Value::Kind::String ? std::string("another") : a[0].text;
    error = "wrong disc: this mod needs a disc image called \"" + name + "\" besides the game disc, and none was given (the launcher asks for it when the mod is added)";
    return Value();
  });
  host.SetApi("disc2_has", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* name = nullptr;
    if (!Text(a, 0, "disc.has_extra", "the disc's name", error, name)) return Value();
    return Value::Bool(env.extraDiscs.count(*name) != 0);
  });
  auto discOf = [&](const std::vector<Value>& a, const char* fn, std::string& error) -> const DiscAccess* {
    const std::string* name = nullptr;
    if (!Text(a, 0, fn, "the disc's name", error, name)) return nullptr;
    const DiscAccess* d = c.Disc(*name);
    if (d == nullptr) error = std::string(fn) + ": no disc called \"" + *name + "\" was given";
    return d;
  };
  host.SetApi("disc2_id", [&, discOf](const std::string&, const std::vector<Value>& a, std::string& error) {
    const DiscAccess* d = discOf(a, "disc2_id", error);
    return d == nullptr ? Value() : Value::Text(d->id);
  });
  host.SetApi("disc2_dol_sha1", [&, discOf](const std::string&, const std::vector<Value>& a, std::string& error) {
    const DiscAccess* d = discOf(a, "disc2_dol_sha1", error);
    return d == nullptr ? Value() : Value::Text(d->dolSha1);
  });
  host.SetApi("disc2_list", [&, discOf](const std::string&, const std::vector<Value>& a, std::string& error) {
    const DiscAccess* d = discOf(a, "disc2_list", error);
    if (d == nullptr) return Value();
    std::string prefix;
    if (a.size() > 1 && a[1].kind == Value::Kind::String) prefix = Lower(a[1].text);
    const std::vector<std::string> names = d->list ? d->list() : std::vector<std::string>();
    std::vector<std::string> keep;
    for (const std::string& n : names) {
      if (Lower(n).compare(0, prefix.size(), prefix) == 0) keep.push_back(n);
    }
    std::sort(keep.begin(), keep.end());
    if (keep.size() > 20000) keep.resize(20000);
    Value list = Value::List();
    for (const std::string& n : keep) list.Add(Value::Text(n));
    return list;
  });
  host.SetApi("disc2_read", [&, discOf](const std::string&, const std::vector<Value>& a, std::string& error) {
    const DiscAccess* d = discOf(a, "disc2_read", error);
    const std::string* file = nullptr;
    if (d == nullptr || !Text(a, 1, "disc_read", "the file name", error, file)) return Value();
    std::vector<uint8_t> bytes;
    if (!d->read || !d->read(*file, bytes)) return Value();
    if (bytes.size() > c.env.caps.readBytes) {
      error = "disc_read: " + *file + " is bigger than a make script may read";
      return Value();
    }
    if (!c.Charge(bytes.size(), error)) return Value();
    return Value::Text(ToBytes(bytes));
  });
  host.SetApi("disc2_entries", [&, discOf](const std::string&, const std::vector<Value>& a, std::string& error) {
    const DiscAccess* d = discOf(a, "disc2_entries", error);
    const std::string* file = nullptr;
    if (d == nullptr || !Text(a, 1, "disc.entries", "the file name", error, file)) return Value();
    std::string why;
    if (!c.Open(a[0].text, *file, why)) return Value();
    if (!c.Charge(c.cacheData.size() / 8 + 1000, error)) return Value();
    Value list = Value::List();
    for (const pbr::FsysEntry& e : c.cacheEntries) {
      Value t = Value::Table();
      t.Set("index", int64_t(e.index)).Set("id", int64_t(e.id)).Set("type", int64_t(e.type)).Set("size", int64_t(e.size));
      t.Set("name", Value::Text(e.name)).Set("full", Value::Text(e.full));
      list.Add(t);
    }
    return list;
  });
  host.SetApi("disc2_extract", [&, discOf](const std::string&, const std::vector<Value>& a, std::string& error) {
    const DiscAccess* d = discOf(a, "disc2_extract", error);
    const std::string* file = nullptr;
    int64_t k = 0;
    if (d == nullptr || !Text(a, 1, "disc.extract", "the file name", error, file) || !Number(a, 2, "disc.extract", "the entry number", error, k)) return Value();
    std::string why;
    if (!c.Open(a[0].text, *file, why)) return Value();
    if (k < 0 || k >= int64_t(c.cacheEntries.size())) {
      error = "disc.extract: no entry " + std::to_string(k) + " in " + *file;
      return Value();
    }
    std::vector<uint8_t> out = pbr::fsys_extract(c.cacheData, c.cacheEntries[size_t(k)]);
    if (out.size() > c.env.caps.readBytes) {
      error = "disc.extract: the entry is bigger than a make script may handle";
      return Value();
    }
    if (!c.Charge(out.size() + 1000, error)) return Value();
    return Value::Text(ToBytes(out));
  });
  host.SetApi("mod_read", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* rel = nullptr;
    if (!Text(a, 0, "mod_read", "the path", error, rel)) return Value();
    fs::path real;
    std::string why;
    if (!ModFile(c, *rel, real, why)) {
      error = "mod_read: " + *rel + ": " + why;
      return Value();
    }
    std::error_code ec;
    if (!fs::is_regular_file(real, ec)) return Value();
    const auto size = fs::file_size(real, ec);
    if (ec || size > c.env.caps.readBytes) {
      error = "mod_read: " + *rel + " is too big";
      return Value();
    }
    std::ifstream in(real, std::ios::binary);
    std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return Value::Text(data);
  });
  host.SetApi("mod_list", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* rel = nullptr;
    if (!Text(a, 0, "mod_list", "the folder", error, rel)) return Value();
    fs::path real;
    std::string why;
    if (!ModFile(c, *rel, real, why)) {
      error = "mod_list: " + *rel + ": " + why;
      return Value();
    }
    std::vector<std::string> names;
    std::error_code ec;
    for (fs::directory_iterator it(real, ec), end; !ec && it != end; it.increment(ec)) {
      names.push_back(U8(it->path().filename()) + (it->is_directory(ec) ? "/" : ""));
      if (names.size() > 5000) break;
    }
    std::sort(names.begin(), names.end());
    Value list = Value::List();
    for (const std::string& n : names) list.Add(Value::Text(n));
    return list;
  });
  host.SetApi("out_write", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string *rel = nullptr, *data = nullptr;
    if (!Text(a, 0, "out_write", "the path", error, rel) || !Text(a, 1, "out_write", "the contents", error, data)) return Value();
    std::string why;
    if (!SafeRelativePath(*rel, why)) {
      error = "out_write: " + *rel + ": " + why + " (a make script writes only inside its made folder)";
      return Value();
    }
    if (data->size() > c.env.caps.fileBytes) {
      error = "out_write: " + *rel + " is bigger than a make script may write (" + std::to_string(c.env.caps.fileBytes >> 20) + " MB a file)";
      return Value();
    }
    const auto old = c.written.find(*rel);
    const size_t oldSize = old == c.written.end() ? 0 : old->second;
    if (old == c.written.end() && c.files >= c.env.caps.files) {
      error = "out_write: too many files (at most " + std::to_string(c.env.caps.files) + ")";
      return Value();
    }
    if (c.total - oldSize + data->size() > c.env.caps.totalBytes) {
      error = "out_write: more than a make script may write in all (" + std::to_string(c.env.caps.totalBytes >> 20) + " MB)";
      return Value();
    }
    const fs::path file = c.tmp / fs::u8path(*rel);
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    std::ofstream f(file, std::ios::binary | std::ios::trunc);
    f.write(data->data(), std::streamsize(data->size()));
    f.close();
    if (!f) {
      error = "out_write: can't write " + *rel;
      return Value();
    }
    if (old == c.written.end()) c.files++;
    c.total = c.total - oldSize + data->size();
    c.written[*rel] = data->size();
    return Value();
  });
  host.SetApi("progress", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    int64_t done = 0, total = 0;
    if (!Number(a, 0, "progress", "done", error, done) || !Number(a, 1, "progress", "total", error, total)) return Value();
    std::string l = a.size() > 2 && a[2].kind == Value::Kind::String ? a[2].text : std::string();
    for (char& ch : l) {
      if (ch == '\n' || ch == '\r') ch = ' ';
    }
    if (l.size() > 100) l.resize(100);
    if (!c.Charge(0, error)) return Value();
    if (env.say) env.say("progress " + std::to_string(done) + " " + std::to_string(total) + " " + l);
    return Value();
  });
  host.SetApi("result_info", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    if (a.empty() || a[0].kind != Value::Kind::Table) {
      error = "result_info: give a table {count = n, unit = \"room\", units = \"rooms\", description = \"...\"}";
      return Value();
    }
    const Value& t = a[0];
    for (size_t i = 0; i < t.fieldNames.size(); i++) {
      const std::string& k = t.fieldNames[i];
      const Value& v = t.fieldValues[i];
      if (k == "count" && v.kind == Value::Kind::Int) c.count = v.integer;
      else if (k == "unit" && v.kind == Value::Kind::String) c.unit = v.text;
      else if (k == "units" && v.kind == Value::Kind::String) c.units = v.text;
      else if (k == "description" && v.kind == Value::Kind::String) c.description = v.text;
      else {
        error = "result_info: unknown or wrong field \"" + k + "\"";
        return Value();
      }
    }
    return Value();
  });
  host.SetApi("fail", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    error = a.empty() || a[0].kind != Value::Kind::String ? "the make script stopped" : a[0].text;
    return Value();
  });
  host.SetApi("fail_disc", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    error = "wrong disc: " + (a.empty() || a[0].kind != Value::Kind::String ? std::string("this is not the disc this mod needs") : a[0].text);
    return Value();
  });
  host.SetApi("need_make_api", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    int64_t n = 0;
    if (!Number(a, 0, "need_make_api", "the version", error, n)) return Value();
    if (n > kMakeApi) error = "this mod's make script needs make interface " + std::to_string(n) + ", this port has " + std::to_string(kMakeApi) + ": update the port";
    return Value();
  });

  host.SetApi("fsys_open", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* data = nullptr;
    if (!Text(a, 0, "fsys_open", "the archive's bytes", error, data)) return Value();
    if (c.archives.size() >= c.env.caps.openArchives) {
      error = "fsys_open: too many archives open (at most " + std::to_string(c.env.caps.openArchives) + ")";
      return Value();
    }
    auto ar = std::make_unique<Archive>();
    ar->data = FromBytes(*data);
    if (!Fsys_Open(ar->data.data(), ar->data.size(), &ar->a)) {
      error = "fsys_open: this is not an archive (FSYS) the port can read";
      return Value();
    }
    c.archives.push_back(std::move(ar));
    return Value::Int(int64_t(c.archives.size()));
  });
  host.SetApi("fsys_count", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    int64_t h = 0;
    if (!Number(a, 0, "fsys_count", "the archive", error, h)) return Value();
    Archive* ar = Arch(c, h, "fsys_count", error);
    return ar == nullptr ? Value() : Value::Int(ar->a.count);
  });
  host.SetApi("fsys_entry", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    int64_t h = 0, k = 0;
    if (!Number(a, 0, "fsys_entry", "the archive", error, h) || !Number(a, 1, "fsys_entry", "the entry number", error, k)) return Value();
    Archive* ar = Arch(c, h, "fsys_entry", error);
    if (ar == nullptr) return Value();
    FsysEntry e;
    if (k < 0 || k >= int64_t(ar->a.count) || !Fsys_Entry(&ar->a, uint32_t(k), &e)) return Value();
    Value t = Value::Table();
    t.Set("id", int64_t(e.id)).Set("type", int64_t(e.type)).Set("size", int64_t(e.size));
    t.Set("name", Value::Text(e.fullName != nullptr ? e.fullName : ""));
    return t;
  });
  host.SetApi("fsys_find", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    int64_t h = 0;
    const std::string* name = nullptr;
    if (!Number(a, 0, "fsys_find", "the archive", error, h) || !Text(a, 1, "fsys_find", "the name", error, name)) return Value();
    Archive* ar = Arch(c, h, "fsys_find", error);
    return ar == nullptr ? Value() : Value::Int(Fsys_Find(&ar->a, name->c_str()));
  });
  host.SetApi("fsys_extract", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    int64_t h = 0, k = 0;
    if (!Number(a, 0, "fsys_extract", "the archive", error, h) || !Number(a, 1, "fsys_extract", "the entry number", error, k)) return Value();
    Archive* ar = Arch(c, h, "fsys_extract", error);
    if (ar == nullptr) return Value();
    if (k < 0 || k >= int64_t(ar->a.count)) {
      error = "fsys_extract: no entry " + std::to_string(k);
      return Value();
    }
    uint32_t size = 0;
    uint8_t* p = Fsys_Extract(&ar->a, uint32_t(k), &size);
    if (p == nullptr) {
      error = "fsys_extract: entry " + std::to_string(k) + " can't be unpacked";
      return Value();
    }
    std::string s(reinterpret_cast<const char*>(p), size);
    std::free(p);
    if (s.size() > c.env.caps.readBytes) {
      error = "fsys_extract: the entry is bigger than a make script may handle";
      return Value();
    }
    return Value::Text(s);
  });
  host.SetApi("tiga_edit", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string *script = nullptr, *plan = nullptr;
    if (!Text(a, 0, "tiga_edit", "the script's bytes", error, script) || !Text(a, 1, "tiga_edit", "the plan", error, plan)) return Value();
    int64_t base = 900000;
    if (a.size() > 2 && !Number(a, 2, "tiga_edit", "the first message number", error, base)) return Value();
    if (base < 0 || base > 0x7fffffff) {
      error = "tiga_edit: the first message number is out of range";
      return Value();
    }
    std::string why;
    bool wrong = false;
    const std::vector<uint8_t> out = TigaEdit(FromBytes(*script), *plan, uint32_t(base), why, wrong);
    if (!why.empty()) {
      error = (wrong ? "wrong disc: " : "tiga_edit: ") + why;
      return Value();
    }
    return Value::Text(ToBytes(out));
  });
  host.SetApi("tiga_plan_texts", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* plan = nullptr;
    if (!Text(a, 0, "tiga_plan_texts", "the plan", error, plan)) return Value();
    std::vector<std::string> texts;
    std::string why;
    if (!TigaPlanTexts(*plan, texts, why)) {
      error = "tiga_plan_texts: " + why;
      return Value();
    }
    Value list = Value::List();
    for (const std::string& t : texts) list.Add(Value::Text(t));
    return list;
  });
  host.SetApi("msgbank_add", [&](const std::string&, const std::vector<Value>& a, std::string& error) {
    const std::string* bank = nullptr;
    int64_t base = 0;
    if (!Text(a, 0, "msgbank_add", "the bank's bytes", error, bank) || !Number(a, 1, "msgbank_add", "the first message number", error, base)) return Value();
    std::vector<std::string> texts;
    if (a.size() > 2 && a[2].kind == Value::Kind::List) {
      for (const Value& v : a[2].fieldValues) {
        if (v.kind != Value::Kind::String) {
          error = "msgbank_add: every text must be text";
          return Value();
        }
        texts.push_back(v.text);
      }
    } else if (a.size() > 2 && a[2].kind != Value::Kind::Nil && !(a[2].kind == Value::Kind::Table && a[2].fieldNames.empty())) {
      error = "msgbank_add: the texts must be a list of text";
      return Value();
    }
    if (base < 0 || base > 0x7fffffff) {
      error = "msgbank_add: the first message number is out of range";
      return Value();
    }
    std::string why;
    const std::vector<uint8_t> out = MessageBankAdd(FromBytes(*bank), uint32_t(base), texts, why);
    if (!why.empty()) {
      error = "msgbank_add: " + why;
      return Value();
    }
    return Value::Text(ToBytes(out));
  });
}

std::string Json(const std::string& s) {
  std::string o;
  for (unsigned char ch : s) {
    if (ch == '"' || ch == '\\') o += std::string("\\") + char(ch);
    else if (ch == '\n') o += "\\n";
    else if (ch < 0x20) o += ' ';
    else o += char(ch);
  }
  return o;
}

Result Failed(int code, const std::string& message) {
  Result r;
  r.code = code;
  r.error = message;
  return r;
}

}

Result Run(const Env& env) {
  if (env.makeApi > kMakeApi)
    return Failed(1, "this mod's make script needs make interface " + std::to_string(env.makeApi) + ", this port has " + std::to_string(kMakeApi) + ": update the port");
  std::string why;
  if (!SafeRelativePath(env.script, why)) return Failed(1, "the make script's name " + env.script + ": " + why);
  Ctx c(env);
  std::error_code ec;
  const fs::path modReal = fs::weakly_canonical(env.modFolder, ec);
  c.canonicalMod = U8(modReal);
  fs::path scriptReal;
  if (!ModFile(c, env.script, scriptReal, why)) return Failed(1, "the make script " + env.script + ": " + why);
  if (!fs::is_regular_file(scriptReal, ec)) return Failed(1, "the make script " + env.script + " is not in the mod");
  if (fs::file_size(scriptReal, ec) > 256 * 1024) return Failed(1, "the make script " + env.script + " is bigger than 256 KB");
  std::string source;
  {
    std::ifstream in(scriptReal, std::ios::binary);
    source.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  }

  const fs::path out = fs::absolute(env.outFolder);
  c.tmp = out;
  c.tmp += ".tmp";
  fs::remove_all(c.tmp, ec);
  fs::create_directories(c.tmp, ec);
  if (ec) return Failed(1, "can't make the folder " + c.tmp.string());

  engine::script::Limits limits;
  limits.callInstructions = env.steps;
  limits.loadInstructions = env.steps;
  limits.frameInstructions = 0;
  limits.memoryBytes = env.memoryBytes;
  limits.logLinesPerCall = 200;
  limits.logLinesTotal = 2000;
  engine::script::Host host({}, limits, [&](const std::string& line) {
    if (env.log) env.log(line);
  });
  Register(host, c);
  detail::ToolHost tools;
  tools.charge = [&c](uint64_t units, std::string& error) { return c.Charge(units, error); };
  if (env.render) {
    tools.render = [&c, &env](const Value& request, Value& pictures, std::string& why) {
      RenderRequest rq;
      rq.made = c.tmp;
      if (const Value* ch = detail::Field(request, "choices")) {
        for (size_t i = 0; i < ch->fieldNames.size(); i++) {
          if (ch->fieldValues[i].kind == Value::Kind::String) rq.choices.push_back({ch->fieldNames[i], ch->fieldValues[i].text});
        }
      }
      if (const Value* it = detail::Field(request, "items"); it != nullptr && it->kind == Value::Kind::List) {
        for (const Value& row : it->fieldValues) {
          const Value *spec = detail::Field(row, "spec"), *name = detail::Field(row, "name");
          if (spec == nullptr || name == nullptr || spec->kind != Value::Kind::String || name->kind != Value::Kind::String) {
            why = "render_pictures: every item needs a \"spec\" and a \"name\"";
            return false;
          }
          rq.items.push_back({spec->text, name->text});
        }
      }
      if (const Value* sz = detail::Field(request, "size"); sz != nullptr && sz->kind == Value::Kind::Int) rq.size = int(sz->integer);
      if (rq.items.empty() || rq.items.size() > 32 || rq.size < 64 || rq.size > 4096) {
        why = "render_pictures: give 1 to 32 items and a size from 64 to 4096";
        return false;
      }
      std::map<std::string, std::vector<uint8_t>> out;
      if (!env.render(rq, out, why)) return false;
      pictures = Value::Table();
      for (const auto& p : out) pictures.Set(p.first, Value::Text(ToBytes(p.second)));
      return true;
    };
  }
  detail::RegisterModelTools(host, tools);
  host.SetPrelude(kPrelude);
  std::string error;
  const bool ok = host.AddMod(env.modId.empty() ? "mod" : env.modId, {{env.script, source}}, error);
  if (!ok) {
    fs::remove_all(c.tmp, ec);
    int code = 1;
    const size_t at = error.find("wrong disc: ");
    if (at != std::string::npos) {
      code = 2;
      error = error.substr(at + 12);
    }
    return Failed(code, error.empty() ? "the make script failed" : error);
  }
  if (c.files == 0) {
    fs::remove_all(c.tmp, ec);
    return Failed(1, "the make script wrote nothing");
  }
  if (!c.written.count("mod.json")) {
    std::string mj = "{\n  \"id\": \"" + Json(env.modId) + "\",\n  \"name\": \"" + Json(env.modName) + "\",\n  \"version\": \"" + Json(env.modVersion) +
                     "\",\n  \"author\": \"made on your PC from your own disc\",\n  \"description\": \"" +
                     Json(c.description.empty() ? "What the mod's make script made." : c.description) + "\",\n  \"game\": \"" + Json(env.modGame) +
                     "\",\n  \"format\": 1";
    if (c.count >= 0) mj += ",\n  \"count\": " + std::to_string(c.count);
    if (!c.unit.empty()) mj += ",\n  \"unit\": \"" + Json(c.unit) + "\"";
    if (!c.units.empty()) mj += ",\n  \"units\": \"" + Json(c.units) + "\"";
    mj += "\n}\n";
    std::ofstream f(c.tmp / "mod.json", std::ios::binary | std::ios::trunc);
    f << mj;
    f.close();
    c.files++;
    c.total += mj.size();
  }
  fs::path old = out;
  old += ".old";
  fs::remove_all(old, ec);
  if (fs::is_directory(out, ec)) fs::rename(out, old, ec);
  fs::rename(c.tmp, out, ec);
  if (ec) {
    if (fs::is_directory(old)) fs::rename(old, out, ec);
    return Failed(1, "can't put the result in place: " + out.string());
  }
  fs::remove_all(old, ec);
  Result r;
  r.ok = true;
  r.made = int(c.files);
  r.bytes = (long long)c.total;
  return r;
}

}
