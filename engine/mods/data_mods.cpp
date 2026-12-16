#include "labels.h"
#include "data_mods.h"

#include "i18n.h"
#include "json.h"
#include "mods.h"

#include <algorithm>
#include <charconv>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <set>
#include <tuple>

namespace engine::mods {

namespace {

using json::Value;
using engine::i18n::Tr;

std::string Fmt(const char* format, ...) {
  char buf[2048];
  va_list args;
  va_start(args, format);
  std::vsnprintf(buf, sizeof(buf), format, args);
  va_end(args);
  return buf;
}

std::string Lower(std::string_view s) {
  std::string out(s);
  for (char& c : out) {
    c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
  }
  return out;
}

bool ParseNumberText(std::string_view s, uint32_t& out) {
  if (!s.empty() && s[0] == '#') {
    s.remove_prefix(1);
  }
  int base = 10;
  if (s.size() > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
    s.remove_prefix(2);
    base = 16;
  }
  if (s.empty()) {
    return false;
  }
  const auto r = std::from_chars(s.data(), s.data() + s.size(), out, base);
  return r.ec == std::errc() && r.ptr == s.data() + s.size();
}

std::string Quote(std::string_view s) { return "\"" + std::string(s) + "\""; }

class Applier {
public:
  Applier(const DataCatalog& catalog, const EntryReader& read, std::vector<Message>& messages)
      : mCatalog(catalog), mRead(read), mMessages(messages) {}

  void MarkBuiltIn(const std::string& id) { mBuiltIn.insert(id); }

  void File(const DataModFile& file) {
    Value root;
    json::Reader reader(file.text);
    if (!reader.Document(root)) {
      Problem(file, 0, "is not valid JSON (" + reader.Error() + "); none of it is used");
      return;
    }
    if (root.kind != Value::Kind::Object) {
      Problem(file, root.line, "must be one { ... } block with tables in it; none of it is used");
      return;
    }
    for (const std::string& key : root.order) {
      const Value& v = root.fields.at(key);
      if (key.empty() || key[0] == '_') {
        continue;
      }
      if (key == "format") {
        if (v.kind != Value::Kind::Number || v.number > 1) {
          Problem(file, v.line, "is made for a newer version of the port (\"format\"); none of it is used");
          return;
        }
        continue;
      }
      const DataTable* table = mCatalog.FindTable(key);
      if (table == nullptr && key == "text") {
        Texts(file, v);
        continue;
      }
      if (table == nullptr && key == "add") {
        AddRows(file, v);
        continue;
      }
      if (table == nullptr) {
        Problem(file, v.line, "names the table " + Quote(key) + ", which the game doesn't have" + Hint());
        continue;
      }
      if (!Usable(*table)) {
        Problem(file, v.line, "changes " + Quote(table->name) + ", which can't be read from this disc");
        continue;
      }
      if (v.kind != Value::Kind::Object) {
        Problem(file, v.line, Quote(key) + " must be a { ... } block of entries, like { \"#1\": { ... } }");
        continue;
      }
      for (const std::string& entryKey : v.order) {
        if (entryKey.empty() || entryKey[0] == '_') {
          continue;
        }
        const Value& ev = v.fields.at(entryKey);
        uint32_t entry = 0;
        if (!FindEntry(file, *table, entryKey, ev.line, entry)) {
          continue;
        }
        if (ev.kind != Value::Kind::Object) {
          Problem(file, ev.line, EntryText(*table, entry) + " must be a { ... } block of fields, like { \"field\": 5 }");
          continue;
        }
        for (const std::string& fieldKey : ev.order) {
          if (fieldKey.empty() || fieldKey[0] == '_') {
            continue;
          }
          if (EditAsset(file, *table, entry, fieldKey, ev.fields.at(fieldKey))) {
            continue;
          }
          Field(file, *table, entry, fieldKey, ev.fields.at(fieldKey));
        }
      }
    }
  }

  bool EditAsset(const DataModFile& file, const DataTable& t, uint32_t entry, const std::string& key, const Value& v) {
    const auto asset = std::find_if(t.editAssetKeys.begin(), t.editAssetKeys.end(), [&](const std::string& a) { return Lower(a) == Lower(key); });
    if (asset == t.editAssetKeys.end()) {
      return false;
    }
    if (v.kind != Value::Kind::String || v.text.empty()) {
      Problem(file, v.line, Quote(key) + " of " + EntryText(t, entry) + " must be a text in quotes (a picture file of the mod, or a name)");
    } else if (v.text.find("..") != std::string::npos || v.text.find('\\') != std::string::npos || v.text[0] == '/' || (v.text.find(':') == 1 && v.text.size() > 2)) {
      Problem(file, v.line, Quote(key) + " of " + EntryText(t, entry) + " must be a path inside the mod with '/' (no \"..\", no drive letter)");
    } else if (entry >= t.count) {
      if (Decl* d = AddedAt(t.name, entry)) {
        d->row.assets[*asset] = v.text;
      }
    } else {
      mModNames[file.mod] = file.modName;
      EditedAsset a;
      a.table = t.name;
      a.entry = entry;
      a.key = *asset;
      a.text = v.text;
      a.mod = file.mod;
      a.modName = file.modName;
      a.where = Where(file, v.line);
      a.builtIn = file.builtIn;
      mEditedAssets.push_back(std::move(a));
    }
    return true;
  }

  void Texts(const DataModFile& file, const Value& v) {
    if (mCatalog.text.places.empty() || !mCatalog.text.write) {
      Problem(file, v.line, "changes message text, which can't be changed on this disc");
      return;
    }
    if (v.kind != Value::Kind::Object) {
      Problem(file, v.line, "\"text\" must be a { ... } block of messages, like { \"#1234\": \"new words\" }");
      return;
    }
    for (const std::string& key : v.order) {
      if (key.empty() || key[0] == '_') {
        continue;
      }
      const Value& tv = v.fields.at(key);
      uint32_t id = 0;
      std::string language;
      std::string_view number = key;
      if (const size_t dot = key.rfind('.'); dot != std::string::npos && dot + 1 < key.size()) {
        language = Lower(key.substr(dot + 1));
        number = std::string_view(key).substr(0, dot);
      }
      if (!ParseNumberText(number, id)) {
        Problem(file, tv.line, "messages are named by number, like \"#1234\" (not " + Quote(key) + ")");
        continue;
      }
      if (tv.kind != Value::Kind::String) {
        Problem(file, tv.line, "message #" + std::to_string(id) + " needs its new text in quotes");
        continue;
      }
      const auto it = mTexts.find({language, id});
      if (it != mTexts.end() && !file.builtIn && it->second.mod != file.mod && mBuiltIn.count(it->second.mod) != 0) {
        NoteOverride(it->second.mod, file, "message #" + std::to_string(id));
      } else if (it != mTexts.end() && it->second.mod != file.mod && !BothBuiltIn(it->second.mod, file)) {
        Say(Message::Level::Warning, Fmt(Tr("Conflict: the mods %s and %s both change message #%d. %s (further down the list) is "
                                           "used."),
                                         Quote(ModName(it->second.mod)).c_str(), Quote(file.modName).c_str(), static_cast<int>(id),
                                         Quote(file.modName).c_str()));
      }
      mModNames[file.mod] = file.modName;
      mTexts[{language, id}] = {id, tv.text, language, file.mod, Where(file, tv.line)};
      mTextFiles[{language, id}] = file.modName;
    }
  }

  void Declare(const DataModFile& file) {
    Value root;
    json::Reader reader(file.text);
    if (!reader.Document(root) || root.kind != Value::Kind::Object || mCatalog.FindTable("add") != nullptr) {
      return;
    }
    const auto it = root.fields.find("add");
    if (it == root.fields.end()) {
      return;
    }
    const Value& add = it->second;
    if (add.kind != Value::Kind::Object) {
      Problem(file, add.line, "\"add\" must be a { ... } block of tables, like { \"pokemon\": { \"Name\": { ... } } }");
      return;
    }
    for (const std::string& tableKey : add.order) {
      if (tableKey.empty() || tableKey[0] == '_') {
        continue;
      }
      const Value& tv = add.fields.at(tableKey);
      const DataTable* t = mCatalog.FindTable(tableKey);
      if (t == nullptr) {
        Problem(file, tv.line, "adds rows to the table " + Quote(tableKey) + ", which the game doesn't have" + Hint());
        continue;
      }
      if (!(t->addable || (t->addableBuiltIn && file.builtIn)) || !Usable(*t)) {
        Problem(file, tv.line, "adds rows to " + Quote(t->name) + ", which can't get new rows (new rows work for the Pokemon, move, item, flag, room, battle, battle floor and trainer-deck tables)");
        continue;
      }
      if (tv.kind != Value::Kind::Object) {
        Problem(file, tv.line, Quote(tableKey) + " must be a { ... } block of new rows, like { \"Name\": { \"copy\": \"Eevee\" } }");
        continue;
      }
      for (const std::string& rowKey : tv.order) {
        if (rowKey.empty() || rowKey[0] == '_') {
          continue;
        }
        const Value& rv = tv.fields.at(rowKey);
        if (rv.kind != Value::Kind::Object) {
          Problem(file, rv.line, "the new row " + Quote(rowKey) + " must be a { ... } block, like { \"copy\": \"Eevee\", ... }");
          continue;
        }
        DeclareRow(file, *t, rowKey, rv);
      }
    }
  }

  void AddRows(const DataModFile& file, const Value& add) {
    if (add.kind != Value::Kind::Object) {
      return;
    }
    for (const std::string& tableKey : add.order) {
      if (tableKey.empty() || tableKey[0] == '_') {
        continue;
      }
      const DataTable* t = mCatalog.FindTable(tableKey);
      const Value& tv = add.fields.at(tableKey);
      if (t == nullptr || tv.kind != Value::Kind::Object) {
        continue;
      }
      for (const std::string& rowKey : tv.order) {
        const auto d = mDeclByFile.find(DeclKey(file, t->name, rowKey));
        if (d != mDeclByFile.end()) {
          BuildRow(file, *t, d->second, tv.fields.at(rowKey));
        }
      }
    }
  }

  void FinishTexts(DataApplyResult& out) {
    if (mTexts.empty()) {
      return;
    }
    std::map<std::string, std::map<uint32_t, std::string>> texts;
    for (const auto& [key, t] : mTexts) {
      texts[key.first].emplace(key.second, t.text);
    }
    std::set<std::pair<std::string, uint32_t>> taken, runtime;
    for (const DataPlace& p : mCatalog.text.places) {
      const auto mine = texts.find(p.language);
      if (mine == texts.end()) {
        continue;
      }
      Work& w = WorkFor(p);
      if (!w.ok || p.offset >= w.now.size()) {
        continue;
      }
      std::vector<uint32_t> written;
      std::string error;
      std::vector<uint8_t> copy = w.now;
      bool ok = mCatalog.text.write(copy.data() + p.offset, copy.size() - p.offset, mine->second, written, error);
      if (!ok && p.offset == 0 && mCatalog.text.writeGrow) {
        copy = w.now;
        std::string growError;
        ok = mCatalog.text.writeGrow(copy, mine->second, written, growError);
        if (!ok) error = growError;
      } else if (!ok && p.language.empty() && mCatalog.text.existsOutside) {
        std::vector<std::pair<int64_t, uint32_t>> growth;
        for (const auto& [id, text] : mine->second) {
          std::string was;
          const int64_t old = mCatalog.text.read(w.now.data() + p.offset, w.now.size() - p.offset, id, was) ? static_cast<int64_t>(was.size()) : -1;
          if (old >= 0) growth.emplace_back(static_cast<int64_t>(text.size()) - old, id);
        }
        std::stable_sort(growth.begin(), growth.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        const auto tryDrop = [&](size_t k, std::vector<uint8_t>& out, std::vector<uint32_t>& got) {
          std::map<uint32_t, std::string> keep = mine->second;
          for (size_t i = 0; i < k; i++) keep.erase(growth[i].second);
          out = w.now;
          std::string e;
          got.clear();
          return mCatalog.text.write(out.data() + p.offset, out.size() - p.offset, keep, got, e);
        };
        size_t lo = 1, hi = growth.size();
        std::vector<uint8_t> best;
        std::vector<uint32_t> bestWritten;
        if (!growth.empty() && tryDrop(hi, best, bestWritten)) {
          while (lo < hi) {
            const size_t mid = (lo + hi) / 2;
            std::vector<uint8_t> c;
            std::vector<uint32_t> g;
            if (tryDrop(mid, c, g)) hi = mid;
            else lo = mid + 1;
          }
          tryDrop(hi, best, bestWritten);
          for (size_t i = 0; i < hi; i++) {
            taken.insert({p.language, growth[i].second});
            runtime.insert({p.language, growth[i].second});
          }
          copy = std::move(best);
          written = std::move(bestWritten);
          ok = true;
        }
      }
      if (!ok) {
        Say(Message::Level::Problem, Fmt(Tr("The mod %s: its message texts can't be used (%s)."),
                                         Quote(mTextFiles.begin()->second).c_str(), error.c_str()));
        continue;
      }
      w.now = std::move(copy);
      for (uint32_t id : written) taken.insert({p.language, id});
    }
    for (const auto& [key, t] : mTexts) {
      if (taken.count(key) != 0) {
        out.texts.push_back(t);
        if (runtime.count(key) != 0) out.longTexts.push_back(t);
      } else if (!key.first.empty()) {
        out.longTexts.push_back(t);
      } else if (mCatalog.text.existsOutside && mRead && mCatalog.text.existsOutside(mRead, key.second)) {
        out.texts.push_back(t);
        out.longTexts.push_back(t);
      } else {
        Say(Message::Level::Problem, Fmt(Tr("The mod %s, %s: the game has no message #%d that can be changed."),
                                         Quote(mTextFiles.at(key)).c_str(), t.where.c_str(), static_cast<int>(key.second)));
      }
    }
  }

  void FinishChunkRows() {
    struct Job {
      const DataTable* table;
      DataPlace place;
    };
    std::map<std::pair<std::string, std::string>, std::vector<Job>> perFile;
    for (const Decl& d : mDecl) {
      if (!d.table->addInChunk || d.row.bytes.empty()) {
        continue;
      }
      for (const DataPlace& p : d.table->places) {
        std::vector<Job>& jobs = perFile[{p.archive, p.entry}];
        const bool have = std::any_of(jobs.begin(), jobs.end(), [&](const Job& j) { return j.table == d.table && j.place.offset == p.offset; });
        if (!have) {
          jobs.push_back({d.table, p});
        }
      }
    }
    for (auto& [file, jobs] : perFile) {
      std::sort(jobs.begin(), jobs.end(), [](const Job& a, const Job& b) { return a.place.offset > b.place.offset; });
      for (const Job& job : jobs) {
        Work& w = WorkFor(job.place);
        const DataTable& t = *job.table;
        std::vector<const Decl*> rows;
        for (const Decl& d : mDecl) {
          if (d.table == &t && !d.row.bytes.empty()) {
            rows.push_back(&d);
          }
        }
        std::sort(rows.begin(), rows.end(), [](const Decl* a, const Decl* b) { return a->row.row < b->row.row; });
        const size_t head = job.place.offset >= 0x10 ? job.place.offset - 0x10 : 0;
        const auto be32 = [&](size_t at) {
          return static_cast<uint32_t>(w.now[at]) << 24 | static_cast<uint32_t>(w.now[at + 1]) << 16 | static_cast<uint32_t>(w.now[at + 2]) << 8 | w.now[at + 3];
        };
        const auto put32 = [&](size_t at, uint32_t v) {
          for (int b = 0; b < 4; b++) {
            w.now[at + b] = static_cast<uint8_t>(v >> (8 * (3 - b)));
          }
        };
        const size_t rowsEnd = static_cast<size_t>(job.place.offset) + static_cast<size_t>(t.count) * t.entrySize;
        if (!w.ok || job.place.offset < 0x10 || head + 0x10 > w.now.size() || be32(head + 8) != t.count || be32(head + 4) != 0x10 + t.count * t.entrySize ||
            rowsEnd > w.now.size() || w.now.size() < 0x10 || std::memcmp(w.now.data(), "DECK", 4) != 0 || be32(4) != w.now.size()) {
          Say(Message::Level::Problem, Fmt(Tr("The new rows of %s can't be put into %s: its layout is not the one this knows. They are left out."),
                                           Quote(t.name).c_str(), job.place.entry.c_str()));
          continue;
        }
        std::vector<uint8_t> add;
        for (const Decl* d : rows) {
          add.insert(add.end(), d->row.bytes.begin(), d->row.bytes.end());
        }
        w.now.insert(w.now.begin() + static_cast<std::ptrdiff_t>(rowsEnd), add.begin(), add.end());
        put32(head + 4, be32(head + 4) + static_cast<uint32_t>(add.size()));
        put32(head + 8, t.count + static_cast<uint32_t>(rows.size()));
        put32(4, static_cast<uint32_t>(w.now.size()));
      }
    }
    for (Decl& d : mDecl) {
      if (d.table->addInChunk) {
        d.row.inFile = true;
      }
    }
  }

  DataApplyResult Finish() {
    DataApplyResult out;
    SayOverrides();
    for (auto& [key, o] : mOverrides) out.overrides.push_back(std::move(o));
    FinishTexts(out);
    FinishChunkRows();
    for (auto& [key, w] : mWork) {
      if (w.now != w.before) {
        out.entries.emplace(key, std::move(w.now));
      }
    }
    for (auto& [key, change] : mChanges) {
      out.changes.push_back(std::move(change));
    }
    for (Decl& d : mDecl) {
      if (d.row.bytes.empty()) {
        continue;
      }
      out.added.push_back(std::move(d.row));
    }
    std::sort(out.added.begin(), out.added.end(), [](const AddedRow& a, const AddedRow& b) {
      return a.table != b.table ? a.table < b.table : a.row < b.row;
    });
    out.addedTexts = std::move(mAddedTexts);
    for (EditedAsset& a : mEditedAssets) {
      const auto same = std::find_if(out.editedAssets.begin(), out.editedAssets.end(), [&](const EditedAsset& o) { return o.table == a.table && o.entry == a.entry && o.key == a.key; });
      if (same != out.editedAssets.end()) {
        *same = std::move(a);
      } else {
        out.editedAssets.push_back(std::move(a));
      }
    }
    return out;
  }

private:
  const DataCatalog& mCatalog;
  const EntryReader& mRead;
  std::vector<Message>& mMessages;

  struct Work {
    bool ok = false;
    std::vector<uint8_t> before, now;
  };
  std::map<std::pair<std::string, std::string>, Work> mWork;
  std::map<std::string, bool> mUsable;
  struct Owner {
    std::string mod, where;
    uint8_t bits = 0;
  };
  std::map<std::tuple<std::string, uint32_t, uint32_t, std::string>, std::vector<Owner>> mOwners;
  std::map<std::tuple<std::string, uint32_t, uint32_t, uint8_t, std::string>, DataChange> mChanges;
  std::set<std::string> mSaid;
  std::map<std::pair<std::string, uint32_t>, TextChange> mTexts;
  std::map<std::pair<std::string, uint32_t>, std::string> mTextFiles;
  std::map<std::string, std::map<uint32_t, std::string>> mReverse;

  std::string Hint() const { return mCatalog.toolHint.empty() ? "" : " (" + mCatalog.toolHint + ")"; }

  struct Decl {
    AddedRow row;
    const DataTable* table = nullptr;
    bool built = false;
  };
  std::vector<Decl> mDecl;
  std::map<std::string, size_t> mDeclByFile;
  std::map<std::pair<std::string, uint32_t>, size_t> mDeclByRow;
  std::map<std::string, uint32_t> mAddedCount;
  uint32_t mTextNext = 1;
  std::vector<AddedText> mAddedTexts;
  std::set<std::string> mNoTextSaid;
  std::vector<EditedAsset> mEditedAssets;

  static std::string DeclKey(const DataModFile& f, const std::string& table, const std::string& key) {
    return f.mod + "\n" + f.label + "\n" + table + "\n" + key;
  }

  Decl* AddedAt(const std::string& table, uint32_t row) {
    const auto it = mDeclByRow.find({table, row});
    return it != mDeclByRow.end() ? &mDecl[it->second] : nullptr;
  }

  bool AddedByName(const DataTable& t, const std::string& key, uint32_t& row) {
    std::string name = key;
    const size_t colon = name.find(':');
    if (colon != std::string::npos && colon > 0) {
      name = name.substr(colon + 1);
    }
    const std::string want = NameKey(name);
    for (const Decl& d : mDecl) {
      if (d.table == &t && NameKey(d.row.key) == want) {
        row = d.row.row;
        return true;
      }
    }
    return false;
  }

  bool ListAccepts(const std::string& listName, uint32_t n) {
    const NameList* list = mCatalog.FindList(listName);
    if (list == nullptr || list->limit == 0 || n < list->limit) {
      return true;
    }
    for (const Decl& d : mDecl) {
      if (d.table->idList == listName && d.row.id == n) {
        return true;
      }
    }
    return false;
  }

  bool MakeLabel(const DataModFile& file, const DataTable& t, const std::string& key, const Value& rv, size_t line, std::string& out) {
    std::string ns = file.builtIn ? std::string(kBaseNamespace) : file.labelNamespace;
    if (ns.empty()) {
      const std::string id = Slugify(file.mod);
      ns = "local." + (id.empty() ? std::string("mod") : id);
    }
    std::string slug;
    const auto lv = rv.fields.find("label");
    if (lv != rv.fields.end()) {
      if (lv->second.kind != Value::Kind::String) {
        Problem(file, lv->second.line, "\"label\" of the new row " + Quote(key) + " must be a text in quotes, like \"zorblat\"");
        out.clear();
        return true;
      }
      std::string text = lv->second.text;
      if (LooksLikeLabel(text)) {
        Label parsed;
        std::string why;
        if (!ParseLabel(text, parsed, why)) {
          Problem(file, lv->second.line, "\"label\" of the new row " + Quote(key) + ": " + why);
          out.clear();
        return true;
        }
        if (parsed.kind != t.idList || parsed.ns != ns) {
          Problem(file, lv->second.line, "\"label\" of the new row " + Quote(key) + " must start with " + t.idList + ":" + ns + "/ (the label namespace of this mod)");
          out.clear();
        return true;
        }
        slug = parsed.slug;
      } else {
        slug = text;
        if (!ValidSlug(slug)) {
          Problem(file, lv->second.line, "\"label\" of the new row " + Quote(key) + " is lower case letters, digits, - and _ (like \"zorb-berry\")");
          out.clear();
        return true;
        }
      }
    } else {
      slug = Slugify(key);
      if (!ValidSlug(slug)) {
        Problem(file, line, "the new row " + Quote(key) + " has no name a label can be made from; give it a \"label\": \"some-name\"");
        out.clear();
        return true;
      }
    }
    out = Label{t.idList, ns, slug}.Text();
    for (const Decl& d : mDecl) {
      if (d.row.label == out) {
        Problem(file, line, "the new row " + Quote(key) + " has the label " + out + ", which the row " + Quote(d.row.key) + " of the mod " +
                                Quote(d.row.modName) + " (" + d.row.where + ") has already; give it another \"label\"");
        out.clear();
        return true;
      }
    }
    return true;
  }

  const BaseLabels& BaseFor(const std::string& listName) {
    auto it = mBase.find(listName);
    if (it == mBase.end()) {
      const NameList* list = mCatalog.FindList(listName);
      std::string kind = listName;
      if (kind.size() > 6 && kind.compare(kind.size() - 6, 6, "_entry") == 0) kind.resize(kind.size() - 6);
      it = mBase.emplace(listName, list != nullptr ? BaseLabels(kind, list->names) : BaseLabels(kind, {})).first;
    }
    return it->second;
  }
  std::map<std::string, BaseLabels> mBase;

  bool LookupLabel(const DataModFile& file, size_t line, const std::string& listName, const std::string& text, uint32_t& out) {
    Label l;
    std::string why;
    if (!ParseLabel(text, l, why)) {
      Problem(file, line, Quote(text) + " is not a label: " + why);
      return false;
    }
    std::string kind = listName;
    if (kind.size() > 6 && kind.compare(kind.size() - 6, 6, "_entry") == 0) kind.resize(kind.size() - 6);
    if (l.kind != kind) {
      Problem(file, line, "the label " + Quote(text) + " is a " + l.kind + ", but a " + kind + " is wanted here");
      return false;
    }
    for (const Decl& d : mDecl) {
      if (d.row.label != text) continue;
      if (d.table->idList == listName) { out = d.row.id; return true; }
      if (d.table->entryNames == listName) { out = d.row.row; return true; }
    }
    if (l.ns == kBaseNamespace && BaseFor(listName).Find(l.slug, out)) {
      return true;
    }
    Problem(file, line, "no row has the label " + Quote(text) + (l.ns == kBaseNamespace ? " on this disc" : " (is the mod that adds it on, and before this one?)"));
    return false;
  }

  void DeclareRow(const DataModFile& file, const DataTable& t, const std::string& key, const Value& rowValue) {
    const size_t line = rowValue.line;
    const std::string nk = NameKey(key);
    if (nk.empty()) {
      Problem(file, line, "the new row " + Quote(key) + " needs a name with letters or digits in it");
      return;
    }
    if (!t.idList.empty()) {
      if (const NameList* list = mCatalog.FindList(t.idList)) {
        for (const auto& [n, number] : list->names) {
          if (NameKey(n) == nk) {
            Problem(file, line, "the new row " + Quote(key) + " has the name of " + t.idList + " #" + std::to_string(number) +
                                    " that the game already has; pick another name");
            return;
          }
        }
      }
    }
    for (const Decl& d : mDecl) {
      if (d.table == &t && NameKey(d.row.key) == nk && (t.addStart.empty() || d.row.mod == file.mod)) {
        Problem(file, line, "the new row " + Quote(key) + " is also added by the mod " + Quote(d.row.modName) +
                                " (" + d.row.where + "); only the first is used");
        return;
      }
    }
    std::string label;
    if (!t.idList.empty() && !MakeLabel(file, t, key, rowValue, line, label)) {
      return;
    }
    uint32_t& n = mAddedCount[t.name];
    if (n >= t.addMax) {
      Problem(file, line, "mods can add at most " + std::to_string(t.addMax) + " rows to " + t.name + "; " + Quote(key) + " is left out");
      return;
    }
    Decl d;
    d.table = &t;
    d.row.table = t.name;
    d.row.key = key;
    d.row.label = label;
    d.row.mod = file.mod;
    d.row.modName = file.modName;
    d.row.where = Where(file, line);
    if (!t.idTable.empty()) {
      const DataTable* idt = mCatalog.FindTable(t.idTable);
      d.row.row = t.count + n;
      d.row.id = std::max(idt != nullptr ? idt->count : 0u, t.addFirstId) + n;
    } else if (t.addKeySize != 0) {
      d.row.row = t.count + n;
      uint32_t top = 0;
      if (!t.places.empty()) {
        const Work& w = WorkFor(t.places[0]);
        for (uint32_t i = 0; i < t.count; i++) {
          const size_t at = t.places[0].offset + static_cast<size_t>(i) * t.entrySize + t.addKeyOffset;
          if (at + t.addKeySize > w.before.size()) break;
          uint32_t v = 0;
          for (uint32_t b = 0; b < t.addKeySize; b++) v = (v << 8) | w.before[at + b];
          top = std::max(top, v);
        }
      }
      d.row.id = std::max(top + 1, t.addFirstId) + n;
      if (t.addKeySize < 4 && d.row.id >= (1u << (8 * t.addKeySize))) {
        Problem(file, line, "no number left for the new row " + Quote(key) + " in " + t.name);
        return;
      }
    } else {
      d.row.row = d.row.id = std::max(t.count, t.addFirstId) + n;
    }
    n++;
    mDeclByFile[DeclKey(file, t.name, key)] = mDecl.size();
    mDeclByRow[{t.name, d.row.row}] = mDecl.size();
    mDecl.push_back(std::move(d));
  }

  void BuildRow(const DataModFile& file, const DataTable& t, size_t index, const Value& rv) {
    Decl& d = mDecl[index];
    d.built = true;
    AddedRow& r = d.row;
    mModNames[file.mod] = file.modName;
    const size_t size = t.entrySize;
    bool startOnly = false;
    if (!t.addStart.empty()) {
      r.bytes = t.addStart;
      r.bytes.resize(size, 0);
      r.copyOf = 0;
      for (const std::string& k : rv.order) {
        if (k.empty() || k[0] == '_' || (k == "text" && !t.textFields.empty())) {
          continue;
        }
        const auto key = std::find_if(t.addKeys.begin(), t.addKeys.end(), [&](const DataTable::AddKey& a) { return Lower(a.name) == Lower(k); });
        const Value& v = rv.fields.at(k);
        if (key == t.addKeys.end()) {
          Problem(file, v.line, "the new row " + Quote(r.key) + " has no setting " + Quote(k) + "; its settings are: " +
                                    [&] { std::string l; for (const auto& a : t.addKeys) l += (l.empty() ? "" : ", ") + a.name; return l; }());
        } else if (v.kind != Value::Kind::Number || v.number < key->min || v.number > key->max ||
                   v.number != static_cast<double>(static_cast<uint32_t>(v.number))) {
          Problem(file, v.line, Quote(k) + " must be a number from " + std::to_string(key->min) + " to " + std::to_string(key->max));
        } else if (key->offset < r.bytes.size()) {
          uint8_t& b = r.bytes[key->offset];
          b = static_cast<uint8_t>((b & ~(key->mask << key->shift)) | ((static_cast<uint32_t>(v.number) & key->mask) << key->shift));
        }
      }
      if (t.textFields.empty()) return;
      startOnly = true;
    }
    if (!startOnly) {
    uint32_t source = 0;
    bool haveSource = false;
    const auto cp = rv.fields.find("copy");
    if (cp == rv.fields.end()) {
      Problem(file, rv.line, "the new row " + Quote(r.key) + " needs \"copy\": the row it starts from, like \"copy\": \"Eevee\"");
    } else if (cp->second.kind == Value::Kind::Number) {
      haveSource = FindEntry(file, t, "#" + json::Number(cp->second.number), cp->second.line, source);
    } else if (cp->second.kind == Value::Kind::String) {
      haveSource = FindEntry(file, t, cp->second.text, cp->second.line, source);
    } else {
      Problem(file, cp->second.line, "\"copy\" must be the name or number of the row to start from");
    }
    if (haveSource && source >= t.count) {
      const Decl* s = AddedAt(t.name, source);
      if (s == nullptr || !s->built || s->row.bytes.empty() || s->row.row >= r.row) {
        Problem(file, cp->second.line, "\"copy\" names a new row that isn't made yet; a row can only copy rows above it");
        haveSource = false;
      }
    }
    if (!haveSource) {
      source = 0;
      Problem(file, rv.line, "the new row " + Quote(r.key) + " can't be made; it is added as a plain copy of #0 so the numbers after it keep their place");
    }
    if (source < t.count) {
      const DataPlace& p = t.places[0];
      const Work& w = WorkFor(p);
      const size_t at = p.offset + static_cast<size_t>(source) * size;
      if (at + size > w.before.size()) {
        Problem(file, rv.line, "the row to copy is outside the table");
        r.bytes.assign(size, 0);
      } else {
        r.bytes.assign(w.before.begin() + at, w.before.begin() + at + size);
      }
      r.copyOf = source;
    } else {
      const Decl* s = AddedAt(t.name, source);
      r.bytes = s->row.bytes;
      r.copyOf = s->row.copyOf;
      r.copiedAdded = source;
    }
    if (t.addKeySize != 0) {
      for (uint32_t b = 0; b < t.addKeySize && t.addKeyOffset + b < r.bytes.size(); b++) {
        r.bytes[t.addKeyOffset + b] = static_cast<uint8_t>(r.id >> (8 * (t.addKeySize - 1 - b)));
      }
    }
    for (const std::string& k : rv.order) {
      if (k.empty() || k[0] == '_' || k == "copy" || k == "text" || (k == "label" && !t.idList.empty())) {
        continue;
      }
      if (const auto asset = std::find_if(t.assetKeys.begin(), t.assetKeys.end(), [&](const std::string& a) { return Lower(a) == Lower(k); });
          asset != t.assetKeys.end()) {
        const Value& av = rv.fields.at(k);
        if (av.kind != Value::Kind::String || av.text.empty()) {
          Problem(file, av.line, Quote(k) + " of the new row " + Quote(r.key) + " must be a text in quotes (a picture file of the mod, or a name)");
        } else if (av.text.find("..") != std::string::npos || av.text.find('\\') != std::string::npos || av.text[0] == '/' || (av.text.find(':') == 1 && av.text.size() > 2)) {
          Problem(file, av.line, Quote(k) + " of the new row " + Quote(r.key) + " must be a path inside the mod with '/' (no \"..\", no drive letter)");
        } else {
          r.assets[*asset] = av.text;
        }
        continue;
      }
      Field(file, t, r.row, k, rv.fields.at(k));
    }
    }
    std::map<std::string, std::string> texts;
    std::map<std::string, std::map<std::string, std::string>> langTexts;
    const auto tx = rv.fields.find("text");
    if (tx != rv.fields.end()) {
      if (tx->second.kind != Value::Kind::Object) {
        Problem(file, tx->second.line, "\"text\" of the new row must be a { ... } block, like { \"name\": \"words\" }");
      } else {
        for (const std::string& k : tx->second.order) {
          if (k.empty() || k[0] == '_') {
            continue;
          }
          const Value& v = tx->second.fields.at(k);
          std::string base = k, langCode;
          if (const size_t dot = k.rfind('.'); dot != std::string::npos) {
            const std::string suffix = Lower(k.substr(dot + 1));
            if (suffix == "sp" || suffix == "fr" || suffix == "ge" || suffix == "it" || suffix == "jp") {
              base = k.substr(0, dot);
              langCode = suffix;
            }
          }
          const auto f = std::find_if(t.textFields.begin(), t.textFields.end(), [&](const std::string& n) { return Lower(n) == Lower(base); });
          if (f == t.textFields.end()) {
            Problem(file, v.line, t.name + " has no text field " + Quote(k));
          } else if (v.kind != Value::Kind::String) {
            Problem(file, v.line, "the text " + Quote(k) + " needs its words in quotes");
          } else if (!langCode.empty()) {
            langTexts[*f][langCode] = v.text;
          } else {
            texts[*f] = v.text;
          }
        }
      }
    }
    if (!t.primaryText.empty() && texts.find(t.primaryText) == texts.end() && rv.fields.find(t.primaryText) == rv.fields.end()) {
      texts[t.primaryText] = r.key;
    }
    for (const auto& [fieldName, text] : texts) {
      const DataField* f = FindField(t, fieldName);
      if (f == nullptr || f->size != 4 || f->offset + 4 > size) {
        continue;
      }
      if (mCatalog.addedTextGroup == 0) {
        if (mNoTextSaid.insert(file.mod).second) {
          Say(Message::Level::Warning, Fmt(Tr("The mod %s: texts for new rows can't be added on this disc; they keep the text of the "
                                             "row they copy."),
                                           Quote(file.modName).c_str()));
        }
        continue;
      }
      const uint32_t key = (mCatalog.addedTextGroup << 20) | mTextNext++;
      for (int b = 0; b < 4; b++) {
        r.bytes[f->offset + b] = static_cast<uint8_t>(key >> (8 * (3 - b)));
      }
      mAddedTexts.push_back({key, text, file.mod, t.name + " " + r.key + " " + fieldName, langTexts[fieldName]});
    }
  }

  void Say(Message::Level level, const std::string& text) {
    if (mSaid.insert(text).second) {
      mMessages.push_back({level, text});
    }
  }
  static std::string Where(const DataModFile& file, size_t line) {
    return line != 0 ? Fmt(Tr("%s line %d"), file.label.c_str(), static_cast<int>(line)) : file.label;
  }
  void Problem(const DataModFile& file, size_t line, const std::string& what) {
    Say(Message::Level::Problem, Fmt(Tr("The mod %s, %s: %s."), Quote(file.modName).c_str(), Where(file, line).c_str(), what.c_str()));
  }

  Work& WorkFor(const DataPlace& p) {
    auto key = std::make_pair(p.archive, p.entry);
    auto it = mWork.find(key);
    if (it == mWork.end()) {
      Work w;
      w.ok = mRead && mRead(p.archive, p.entry, w.before);
      w.now = w.before;
      it = mWork.emplace(std::move(key), std::move(w)).first;
    }
    return it->second;
  }

  bool Usable(const DataTable& t) {
    const auto it = mUsable.find(t.name);
    if (it != mUsable.end()) {
      return it->second;
    }
    bool ok = (!t.places.empty() || t.addOnly) && t.entrySize != 0;
    for (const DataPlace& p : t.places) {
      const Work& w = WorkFor(p);
      ok = ok && w.ok && static_cast<uint64_t>(p.offset) + static_cast<uint64_t>(t.count) * t.entrySize <= w.before.size();
    }
	//Original Code
/*     for (const DataField& f : t.fields) {
      ok = ok && (f.size == 1 || f.size == 2 || f.size == 4) && f.count != 0 &&
           f.offset + static_cast<uint64_t>(f.count - 1) * f.Stride() + f.size <= t.entrySize;
    } */
	//Sleep turns implementation
    for (const DataField& f : t.fields) {
      ok = ok && (f.size == 1 || f.size == 2 || f.size == 4) && f.count != 0 &&
           (f.IsRuntime() || f.offset + static_cast<uint64_t>(f.count - 1) * f.Stride() + f.size <= t.entrySize);
    }
	//END
    mUsable[t.name] = ok;
    return ok;
  }

  const std::map<uint32_t, std::string>& Reverse(const std::string& listName) {
    auto it = mReverse.find(listName);
    if (it == mReverse.end()) {
      std::map<uint32_t, std::string> m;
      if (const NameList* list = mCatalog.FindList(listName)) {
        for (const auto& [name, number] : list->names) {
          m.emplace(number, name);
        }
      }
      for (const Decl& d : mDecl) {
        if (d.table->idList == listName) m.emplace(d.row.id, d.row.key);
        if (d.table->entryNames == listName) m.emplace(d.row.row, d.row.key);
        if (!d.table->keyNames.empty() && d.table->keyNames == listName) m.emplace(d.row.id, d.row.key);
      }
      it = mReverse.emplace(listName, std::move(m)).first;
    }
    return it->second;
  }

  std::string NameOf(const std::string& listName, uint32_t number) {
    if (listName.empty()) {
      return "";
    }
    const auto& m = Reverse(listName);
    const auto it = m.find(number);
    return it != m.end() ? it->second : "";
  }

  std::string EntryText(const DataTable& t, uint32_t entry) {
    const std::string name = NameOf(t.entryNames, entry);
    return t.name + " #" + std::to_string(entry) + (name.empty() ? "" : " (" + name + ")");
  }

  bool Lookup(const DataModFile& file, size_t line, const std::string& listName, const std::string& name, uint32_t& out,
              const std::string& what) {
    if (LooksLikeLabel(name)) {
      return LookupLabel(file, line, listName, name, out);
    }
    const NameList* list = mCatalog.FindList(listName);
    if (list == nullptr) {
      Problem(file, line, what + " can only be given as a number (no names for it on this disc)");
      return false;
    }
    const std::string key = NameKey(name);
    std::set<uint32_t> found;
    for (const auto& [n, number] : list->names) {
      if (!key.empty() && NameKey(n) == key) {
        found.insert(number);
      }
    }
    for (const Decl& d : mDecl) {
      std::string bare = name;
      const size_t colon = bare.find(':');
      if (colon != std::string::npos && colon > 0 && NameKey(bare.substr(0, colon)) == NameKey(d.row.mod)) bare = bare.substr(colon + 1);
      if (NameKey(d.row.key) != NameKey(bare) || key.empty()) continue;
      if (d.table->idList == listName) found.insert(d.row.id);
      if (d.table->entryNames == listName) found.insert(d.row.row);
      if (!d.table->keyNames.empty() && d.table->keyNames == listName) found.insert(d.row.id);
    }
    if (found.size() == 1) {
      out = *found.begin();
      return true;
    }
    if (found.empty()) {
      Problem(file, line, "no " + listName + " is called " + Quote(name) + " on this disc" + Hint());
    } else {
      std::string numbers;
      for (uint32_t n : found) {
        numbers += (numbers.empty() ? "#" : ", #") + std::to_string(n);
      }
      Problem(file, line, "several " + listName + " numbers are called " + Quote(name) + " (" + numbers +
                              "); write the number meant, like \"#" + std::to_string(*found.begin()) + "\"");
    }
    return false;
  }

  bool FindEntry(const DataModFile& file, const DataTable& t, const std::string& key, size_t line, uint32_t& entry) {
    bool ok = ParseNumberText(key, entry);
    if (!ok && AddedByName(t, key, entry)) {
      return true;
    }
    if (!ok && !t.entryNames.empty()) {
      ok = Lookup(file, line, t.entryNames, key, entry, "an entry of " + t.name);
      if (!ok) {
        return false;
      }
    } else if (!ok) {
      Problem(file, line, "the entries of " + t.name + " are named by number, like \"#3\" (not " + Quote(key) + ")");
      return false;
    }
    if (entry >= t.count && AddedAt(t.name, entry) != nullptr) {
      return true;
    }
    if (entry >= t.count) {
      Problem(file, line, t.name + " has entries #0 to #" + std::to_string(t.count == 0 ? 0 : t.count - 1) + ", no #" +
                              std::to_string(entry));
      return false;
    }
    return true;
  }

  const DataField* FindField(const DataTable& t, std::string_view name) const {
    for (const DataField& f : t.fields) {
      if (f.name == name) {
        return &f;
      }
    }
    const std::string lower = Lower(name);
    for (const DataField& f : t.fields) {
      if (Lower(f.name) == lower) {
        return &f;
      }
    }
    return nullptr;
  }

  void Field(const DataModFile& file, const DataTable& t, uint32_t entry, const std::string& key, const Value& v) {
    const DataField* f = FindField(t, key);
    int element = -1;
    if (f == nullptr && key.size() > 3 && key.back() == ']') {
      const size_t open = key.rfind('[');
      uint32_t i = 0;
      if (open != std::string::npos && open > 0 && ParseNumberText(std::string_view(key).substr(open + 1, key.size() - open - 2), i)) {
        f = FindField(t, std::string_view(key).substr(0, open));
        if (f != nullptr && i >= f->count) {
          Problem(file, v.line, f->name + " has " + std::to_string(f->count) + " values, [0] to [" +
                                    std::to_string(f->count - 1) + "]; there is no " + key);
          return;
        }
        element = static_cast<int>(i);
      }
    }
    if (f == nullptr) {
      Problem(file, v.line, t.name + " has no field " + Quote(key) + Hint());
      return;
    }
    if (!f->editable) {
      Problem(file, v.line, f->name + " in " + t.name + " can't be changed by mods" +
                                (f->note.empty() ? std::string(" (the game program fills it in or relies on it)") : " (" + f->note + ")"));
      return;
    }
    if (element >= 0) {
      Set(file, t, entry, *f, static_cast<uint32_t>(element), v);
      return;
    }
    if (f->count == 1) {
      if (v.kind == Value::Kind::Array) {
        Problem(file, v.line, f->name + " is one value, not a list");
        return;
      }
      Set(file, t, entry, *f, 0, v);
      return;
    }
    if (v.kind != Value::Kind::Array) {
      Problem(file, v.line, f->name + " has " + std::to_string(f->count) + " values: write a list like [1, 2] (null for " +
                                "one to leave as it is), or one of them as " + f->name + "[0]");
      return;
    }
    if (v.items.size() > f->count) {
      Problem(file, v.line, f->name + " has " + std::to_string(f->count) + " values, the list has " +
                                std::to_string(v.items.size()));
      return;
    }
    for (size_t i = 0; i < v.items.size(); i++) {
      if (v.items[i].kind != Value::Kind::Null) {
        Set(file, t, entry, *f, static_cast<uint32_t>(i), v.items[i]);
      }
    }
  }

  bool ToNumber(const DataModFile& file, const DataField& f, const std::string& label, const Value& v, uint32_t& out) {
    if (!ToNumberRaw(file, f, label, v, out)) {
      return false;
    }
    if (!f.values.empty() && !ListAccepts(f.values, out)) {
      const NameList* list = mCatalog.FindList(f.values);
      Problem(file, v.line, label + " is " + f.values + " #" + std::to_string(out) + ", but the game's " + f.values + " numbers end at #" +
                                std::to_string(list->limit - 1) + " (a mod can add rows with an \"add\" block)");
      return false;
    }
    return true;
  }

  bool ToNumberRaw(const DataModFile& file, const DataField& f, const std::string& label, const Value& v, uint32_t& out) {
    const uint32_t max = f.MaxValue();
    if (v.kind == Value::Kind::Bool) {
      out = v.boolean ? 1 : 0;
      return true;
    }
    if (f.runtimeBool) {
      Problem(file, v.line, label + " needs a boolean (true or false)");
      return false;
    }
    if (v.kind == Value::Kind::Number) {
      if (v.number < 0 || v.number != static_cast<double>(static_cast<uint64_t>(v.number)) || v.number > max) {
        Problem(file, v.line, label + " must be a whole number from 0 to " + std::to_string(max) + " (not " +
                                  json::Number(v.number) + ")");
        return false;
      }
      out = static_cast<uint32_t>(v.number);
      return true;
    }
    if (v.kind == Value::Kind::String) {
      uint32_t n = 0;
      if (ParseNumberText(v.text, n) && (v.text[0] == '#' || v.text.rfind("0x", 0) == 0 || v.text.rfind("0X", 0) == 0)) {
        out = n;
      } else if (f.values.empty()) {
        Problem(file, v.line, label + " is a number; " + Quote(v.text) + " isn't one");
        return false;
      } else if (!Lookup(file, v.line, f.values, v.text, out, label)) {
        return false;
      }
      if (out > max) {
        Problem(file, v.line, label + " must be from 0 to " + std::to_string(max) + " (" + Quote(v.text) + " is " +
                                  std::to_string(out) + ")");
        return false;
      }
      return true;
    }
    Problem(file, v.line, label + " needs a number" + (f.values.empty() ? std::string() : " or a " + f.values + " name"));
    return false;
  }

  void Set(const DataModFile& file, const DataTable& t, uint32_t entry, const DataField& f, uint32_t element, const Value& v) {
    const std::string label = f.count > 1 ? f.name + "[" + std::to_string(element) + "]" : f.name;
    uint32_t value = 0;
    if (!ToNumber(file, f, label, v, value)) {
      return;
    }
    Decl* added = AddedAt(t.name, entry);
    if (added != nullptr && added->row.bytes.size() != t.entrySize) {
      Problem(file, v.line, "changes the new row " + Quote(added->row.key) + " before the file that adds it; put the \"add\" first");
      return;
    }
    const uint32_t at = f.offset + element * f.Stride();
    const uint32_t full = f.size == 4 ? 0xFFFFFFFFu : (1u << (8 * f.size)) - 1;
    const uint32_t mask = f.bitWidth != 0 ? f.MaxValue() << f.bitShift : full;
    const std::string where = Where(file, v.line);

    for (uint32_t b = 0; b < f.size; b++) {
      const uint8_t bits = static_cast<uint8_t>(mask >> (8 * (f.size - 1 - b)));
      if (bits == 0) {
        continue;
      }
	  //Original Code
      // auto& owners = mOwners[{t.name, entry, at + b, f.runtimeBool ? f.name : std::string()}];
	  //Sleep=Turns Implementation
      auto& owners = mOwners[{t.name, entry, at + b, f.IsRuntime() ? f.name : std::string()}];
      //END
	  for (auto it = owners.begin(); it != owners.end();) {
        if ((it->bits & bits) == 0) {
          ++it;
          continue;
        }
        if (BothBuiltIn(it->mod, file)) {
        } else if (!file.builtIn && it->mod != file.mod && mBuiltIn.count(it->mod) != 0) {
          NoteOverride(it->mod, file, label + " of " + EntryText(t, entry));
        } else if (it->mod != file.mod) {
          Say(Message::Level::Warning, Fmt(Tr("Conflict: the mods %s and %s both change %s of %s. %s (further down the list) is used."),
                                           Quote(ModName(it->mod)).c_str(), Quote(file.modName).c_str(), label.c_str(),
                                           EntryText(t, entry).c_str(), Quote(file.modName).c_str()));
        } else if (it->where != where) {
          Say(Message::Level::Warning, Fmt(Tr("The mod %s sets %s of %s twice (%s and %s); the second is used."),
                                           Quote(file.modName).c_str(), label.c_str(), EntryText(t, entry).c_str(),
                                           it->where.c_str(), where.c_str()));
        }
        it->bits &= static_cast<uint8_t>(~bits);
        it = it->bits == 0 ? owners.erase(it) : it + 1;
      }
      owners.push_back({file.mod, where, bits});
    }
    mModNames[file.mod] = file.modName;

	//Original Code
/*     if (f.runtimeBool) {
      RecordChange(file, t, entry, f, label, at, 0, value, where);
      return;
    }
	 */
	//Sleep-Turns Implementation
    if (f.IsRuntime()) {
      RecordChange(file, t, entry, f, label, at, 0, value, where);
      return;
    }
	//END

    if (added != nullptr) {
      uint8_t* e = added->row.bytes.data();
      uint32_t raw = 0;
      for (uint32_t b = 0; b < f.size; b++) {
        raw = raw << 8 | e[at + b];
      }
      raw = (raw & ~mask) | ((f.bitWidth != 0 ? value << f.bitShift : value) & mask);
      for (uint32_t b = 0; b < f.size; b++) {
        e[at + b] = static_cast<uint8_t>(raw >> (8 * (f.size - 1 - b)));
      }
      return;
    }

    uint32_t before = 0;
    bool first = true;
    for (const DataPlace& p : t.places) {
      Work& w = WorkFor(p);
      uint8_t* e = w.now.data() + p.offset + static_cast<size_t>(entry) * t.entrySize;
      if (first) {
        before = ReadDataField(w.before.data() + p.offset + static_cast<size_t>(entry) * t.entrySize, f, element);
        first = false;
      }
      uint32_t raw = 0;
      for (uint32_t b = 0; b < f.size; b++) {
        raw = raw << 8 | e[at + b];
      }
      raw = (raw & ~mask) | ((f.bitWidth != 0 ? value << f.bitShift : value) & mask);
      for (uint32_t b = 0; b < f.size; b++) {
        e[at + b] = static_cast<uint8_t>(raw >> (8 * (f.size - 1 - b)));
      }
    }
    RecordChange(file, t, entry, f, label, at, before, value, where);
  }

  void RecordChange(const DataModFile& file, const DataTable& t, uint32_t entry, const DataField& f, const std::string& label,
                    uint32_t at, uint32_t before, uint32_t value, const std::string& where) {
//Original Code
//    DataChange& c = mChanges[{t.name, entry, at, f.bitShift, f.runtimeBool ? f.name : std::string()}];
//Sleep-Turns Implementation
  DataChange& c = mChanges[{t.name, entry, at, f.bitShift, f.IsRuntime() ? f.name : std::string()}];
//END
    if (c.mod.empty()) {
      c.table = t.name;
      c.entry = entry;
      c.entryName = NameOf(t.entryNames, entry);
      c.offset = at;
      c.size = f.size;
      c.bitShift = f.bitShift;
      c.bitWidth = f.bitWidth;
      c.before = before;
      c.runtimeBool = f.runtimeBool;
//Sleep-Turns Implementation
	  c.runtimeOnly = f.runtimeOnly;
//END	
    }
    c.field = label;
    c.after = value;
    c.mod = file.mod;
    c.where = where;
  }

  std::map<std::pair<std::string, std::string>, ModOverride> mOverrides;
  void NoteOverride(const std::string& layerMod, const DataModFile& file, const std::string& what) {
    ModOverride& o = mOverrides[{layerMod, file.mod}];
    if (o.count++ == 0) {
      o.layerMod = layerMod;
      o.layerName = ModName(layerMod);
      o.mod = file.mod;
      o.modName = file.modName;
    }
    if (o.examples.size() < 3) o.examples.push_back(what);
  }
  void SayOverrides() {
    for (auto& [key, o] : mOverrides) {
      std::string list;
      for (const std::string& e : o.examples) list += (list.empty() ? "" : ", ") + e;
      Say(Message::Level::Info, Fmt(Tr("The mod %s changes %d number(s) that the built-in layer %s also sets (for example %s): the mod's values are used (a mod comes after every built-in layer)."),
                                    Quote(o.modName).c_str(), static_cast<int>(o.count), Quote(o.layerName).c_str(), list.c_str()));
    }
  }

  std::set<std::string> mBuiltIn;
  bool BothBuiltIn(const std::string& earlierMod, const DataModFile& file) const {
    return file.builtIn && mBuiltIn.count(earlierMod) != 0;
  }
  std::map<std::string, std::string> mModNames;
  std::string ModName(const std::string& id) const {
    const auto it = mModNames.find(id);
    return it != mModNames.end() ? it->second : id;
  }
};

}

uint32_t DataField::MaxValue() const {
  if (bitWidth != 0) {
    return bitWidth >= 32 ? 0xFFFFFFFFu : (1u << bitWidth) - 1;
  }
  return size >= 4 ? 0xFFFFFFFFu : (1u << (8 * size)) - 1;
}


//Sleep-Turns Implementation
uint32_t ReadDataField(const uint8_t* entry, const DataField& f, uint32_t element) {
  if (f.IsRuntime()) return 0;
  //END
//Original Code
// uint32_t ReadDataField(const uint8_t* entry, const DataField& f, uint32_t element) {
  if (f.runtimeBool) return 0;
  const uint8_t* p = entry + f.offset + element * f.Stride();
  uint32_t raw = 0;
  for (uint32_t b = 0; b < f.size; b++) {
    raw = raw << 8 | p[b];
  }
  return f.bitWidth != 0 ? (raw >> f.bitShift) & f.MaxValue() : raw;
}

std::string NameKey(std::string_view name) {
  std::string out;
  for (char c : name) {
    const unsigned char u = static_cast<unsigned char>(c);
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || u >= 0x80) {
      out.push_back(c);
    } else if (c >= 'A' && c <= 'Z') {
      out.push_back(static_cast<char>(c - 'A' + 'a'));
    }
  }
  return out;
}

const DataTable* DataCatalog::FindTable(std::string_view name) const {
  const std::string lower = Lower(name);
  for (const DataTable& t : tables) {
    if (Lower(t.name) == lower) {
      return &t;
    }
  }
  for (const DataTable& t : tables) {
    for (const std::string& a : t.aliases) {
      if (Lower(a) == lower) {
        return &t;
      }
    }
  }
  return nullptr;
}

const NameList* DataCatalog::FindList(std::string_view name) const {
  for (const NameList& l : lists) {
    if (l.name == name) {
      return &l;
    }
  }
  return nullptr;
}

DataApplyResult ApplyDataMods(const DataCatalog& catalog, const std::vector<DataModFile>& files, const EntryReader& read,
                              std::vector<Message>& messages) {
  Applier a(catalog, read, messages);
  for (const DataModFile& f : files) {
    if (f.builtIn) a.MarkBuiltIn(f.mod);
  }
  for (const DataModFile& f : files) {
    if (f.builtIn) a.Declare(f);
  }
  for (const DataModFile& f : files) {
    if (!f.builtIn) a.Declare(f);
  }
  for (const DataModFile& f : files) {
    if (f.builtIn) a.File(f);
  }
  for (const DataModFile& f : files) {
    if (!f.builtIn) a.File(f);
  }
  return a.Finish();
}

namespace {

void Fnv(uint64_t& h, const void* data, size_t n) {
  const auto* p = static_cast<const uint8_t*>(data);
  for (size_t i = 0; i < n; i++) {
    h = (h ^ p[i]) * 1099511628211ull;
  }
}
void FnvText(uint64_t& h, const std::string& s) {
  Fnv(h, s.data(), s.size());
  const uint8_t zero = 0;
  Fnv(h, &zero, 1);
}
void FnvNumber(uint64_t& h, uint32_t n) {
  const uint8_t b[4] = {static_cast<uint8_t>(n >> 24), static_cast<uint8_t>(n >> 16), static_cast<uint8_t>(n >> 8), static_cast<uint8_t>(n)};
  Fnv(h, b, 4);
}
std::string JsonText(std::string_view s) {
  std::string out = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') {
      out += '\\';
      out += c;
    } else if (static_cast<unsigned char>(c) < 0x20) {
      out += ' ';
    } else {
      out += c;
    }
  }
  return out + "\"";
}

}

std::string AddedRowsJson(const std::vector<AddedRow>& rows) {
  std::string out = "{\n  \"format\": 1,\n  \"rows\": [";
  for (size_t i = 0; i < rows.size(); i++) {
    const AddedRow& r = rows[i];
    out += (i == 0 ? "\n    " : ",\n    ");
    out += "{\"mod\": " + JsonText(r.mod) + ", \"table\": " + JsonText(r.table) + ", \"name\": " + JsonText(r.key) +
           ", \"id\": " + std::to_string(r.id) + ", \"row\": " + std::to_string(r.row) + ", \"copy_of\": " + std::to_string(r.copyOf) +
           (r.label.empty() ? "" : ", \"label\": " + JsonText(r.label)) + "}";
  }
  out += rows.empty() ? "]\n}\n" : "\n  ]\n}\n";
  return out;
}

std::map<std::string, uint64_t> AddedRowsDigests(const std::vector<AddedRow>& rows) {
  std::map<std::string, uint64_t> out;
  for (const AddedRow& r : rows) {
    if (r.unbound) continue;
    uint64_t& h = out.try_emplace(r.mod, 14695981039346656037ull).first->second;
    FnvText(h, r.table);
    FnvText(h, r.key);
    FnvNumber(h, r.id);
    FnvNumber(h, r.row);
  }
  return out;
}

}
