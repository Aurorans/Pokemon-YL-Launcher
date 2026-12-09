#include "save_backups.h"

#include "gc_memcard.h"
#include "saveext.h"
#include "atomic_file.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <system_error>

#ifndef _WIN32
#define localtime_s(tmOut, timeIn) localtime_r((timeIn), (tmOut))
#define gmtime_s(tmOut, timeIn) gmtime_r((timeIn), (tmOut))
#endif

namespace fs = std::filesystem;

namespace engine::memcard::backups {
namespace {

std::string Utf8(const fs::path& p) {
  const std::u8string s = p.u8string();
  return std::string(s.begin(), s.end());
}

fs::path PathOf(const std::string& utf8) { return fs::path(std::u8string(utf8.begin(), utf8.end())); }

bool IsBackupName(const std::string& name) {
  static const char kPattern[] = "dddd-dd-dd_dd-dd-dd";
  if (name.size() < sizeof(kPattern) - 1) return false;
  for (size_t i = 0; i + 1 < sizeof(kPattern); i++) {
    const bool digit = std::isdigit(static_cast<unsigned char>(name[i])) != 0;
    if (kPattern[i] == 'd' ? !digit : name[i] != kPattern[i]) return false;
  }
  const std::string rest = name.substr(sizeof(kPattern) - 1);
  if (rest.empty()) return true;
  if (rest.size() < 2 || rest[0] != '_') return false;
  return std::all_of(rest.begin() + 1, rest.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); });
}

bool Older(const std::string& a, const std::string& b) {
  const std::string ab = a.substr(0, 19), bb = b.substr(0, 19);
  if (ab != bb) return ab < bb;
  const int an = a.size() > 20 ? std::atoi(a.c_str() + 20) : 1, bn = b.size() > 20 ? std::atoi(b.c_str() + 20) : 1;
  return an < bn;
}

std::vector<fs::path> Folders(const fs::path& cardBackups) {
  std::vector<fs::path> out;
  std::error_code ec;
  for (const auto& e : fs::directory_iterator(cardBackups, ec)) {
    if (e.is_directory(ec) && IsBackupName(Utf8(e.path().filename()))) {
      out.push_back(e.path());
    }
  }
  std::sort(out.begin(), out.end(),
            [](const fs::path& a, const fs::path& b) { return Older(Utf8(a.filename()), Utf8(b.filename())); });
  return out;
}

bool ReadAll(const fs::path& path, std::vector<uint8_t>& out) {
  std::error_code ec;
  if (!fs::is_regular_file(path, ec)) return false;
  std::ifstream in(path, std::ios::binary);
  if (!in) return false;
  in.seekg(0, std::ios::end);
  const std::streamoff size = in.tellg();
  if (size < 0) return false;
  in.seekg(0);
  out.resize(static_cast<size_t>(size));
  if (size > 0) in.read(reinterpret_cast<char*>(out.data()), size);
  return static_cast<bool>(in);
}

bool WriteAll(const fs::path& path, const std::vector<uint8_t>& bytes) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) return false;
  out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  out.close();
  return static_cast<bool>(out);
}

void Describe(const std::vector<uint8_t>& bytes, File& f) {
  if (bytes.size() < kDirEntrySize) return;
  const DirEntry e = ParseDirEntry(bytes.data());
  f.savedAt = e.modTime;
  if (e.commentOffset != 0xFFFFFFFFu && kDirEntrySize + static_cast<size_t>(e.commentOffset) + 32 <= bytes.size()) {
    const uint8_t* c = bytes.data() + kDirEntrySize + e.commentOffset;
    std::string line;
    bool printable = c[0] != 0;
    for (size_t i = 0; i < 32 && c[i] != 0; i++) {
      if (c[i] >= 0x20 && c[i] < 0x7F) {
        line += static_cast<char>(c[i]);
      } else if (c[i] >= 0xA0) {
        line += static_cast<char>(0xC0 | (c[i] >> 6));
        line += static_cast<char>(0x80 | (c[i] & 0x3F));
      } else {
        printable = false;
      }
    }
    while (!line.empty() && line.back() == ' ') line.pop_back();
    if (printable) f.comment = line;
  }
}

std::string Stamp(std::time_t now, const char* format) {
  std::tm tm{};
  localtime_s(&tm, &now);
  char buf[32];
  std::strftime(buf, sizeof buf, format, &tm);
  return buf;
}

}

std::vector<Backup> List(const fs::path& backupsFolder) {
  std::vector<Backup> out;
  std::error_code ec;
  for (const auto& card : fs::directory_iterator(backupsFolder, ec)) {
    if (!card.is_directory(ec)) continue;
    for (const fs::path& folder : Folders(card.path())) {
      Backup b;
      b.folder = folder;
      b.card = Utf8(card.path().filename());
      b.name = Utf8(folder.filename());
      b.when = b.name.substr(0, 10) + " " + b.name.substr(11, 2) + ":" + b.name.substr(14, 2) + ":" + b.name.substr(17, 2);
      for (const auto& e : fs::directory_iterator(folder, ec)) {
        if (!e.is_regular_file(ec)) continue;
        File f;
        f.name = Utf8(e.path().filename());
        if (f.name == kAutoMark) {
          b.autoSave = true;
          continue;
        }
        if (f.name.size() > 4 && f.name.compare(f.name.size() - 4, 4, ".ext") == 0) {
          f.size = e.file_size(ec);
          b.size += f.size;
          b.companions.push_back(std::move(f));
          continue;
        }
        f.size = e.file_size(ec);
        std::vector<uint8_t> bytes;
        if (ReadAll(e.path(), bytes)) Describe(bytes, f);
        b.size += f.size;
        b.files.push_back(std::move(f));
      }
      std::sort(b.files.begin(), b.files.end(), [](const File& x, const File& y) { return x.name < y.name; });
      if (!b.files.empty()) out.push_back(std::move(b));
    }
  }
  std::sort(out.begin(), out.end(), [](const Backup& a, const Backup& b) {
    if (a.name != b.name) return Older(b.name, a.name);
    return a.card < b.card;
  });
  return out;
}

void Prune(const fs::path& cardBackups, size_t keep, size_t keepAuto) {
  std::error_code ec;
  std::vector<fs::path> own, autos;
  for (const fs::path& f : Folders(cardBackups)) (fs::exists(f / PathOf(kAutoMark), ec) ? autos : own).push_back(f);
  for (size_t i = 0; i + keep < own.size(); i++) fs::remove_all(own[i], ec);
  for (size_t i = 0; i + keepAuto < autos.size(); i++) fs::remove_all(autos[i], ec);
}

fs::path Add(const fs::path& backupsFolder, const std::string& card, const std::string& fileName,
             const std::vector<uint8_t>& bytes, std::time_t now, size_t keep, std::string* error) {
  return AddWith(backupsFolder, card, fileName, bytes, {}, now, keep, error);
}

fs::path AddWith(const fs::path& backupsFolder, const std::string& card, const std::string& fileName,
                 const std::vector<uint8_t>& bytes, const std::vector<Companion>& companions, std::time_t now, size_t keep,
                 std::string* error, bool autoSave) {
  const fs::path cardBackups = backupsFolder / PathOf(card);
  const fs::path file = PathOf(fileName);
  std::error_code ec;
  const std::vector<fs::path> folders = Folders(cardBackups);
  for (auto it = folders.rbegin(); it != folders.rend(); ++it) {
    if (fs::is_regular_file(*it / file, ec)) {
      std::vector<uint8_t> newest;
      if (ReadAll(*it / file, newest) && newest == bytes) {
        size_t there = 0;
        for (const auto& e : fs::directory_iterator(*it, ec)) {
          const std::string n = Utf8(e.path().filename());
          if (n.size() > 4 && n.compare(n.size() - 4, 4, ".ext") == 0) there++;
        }
        bool same = there == companions.size();
        for (const Companion& comp : companions) {
          std::vector<uint8_t> old;
          if (!same || !ReadAll(*it / PathOf(comp.name), old) || old != comp.bytes) same = false;
        }
        if (same) return {};
      }
      break;
    }
  }
  const std::string base = Stamp(now, "%Y-%m-%d_%H-%M-%S");
  fs::path folder = cardBackups / PathOf(base);
  for (int n = 2; fs::exists(folder, ec); n++) {
    folder = cardBackups / PathOf(base + "_" + std::to_string(n));
  }
  fs::create_directories(folder, ec);
  bool wrote = !ec && WriteAll(folder / file, bytes);
  for (const Companion& comp : companions) wrote = wrote && WriteAll(folder / PathOf(comp.name), comp.bytes);
  if (autoSave) {
    const std::string text = "This backup was taken just before an auto save. The newest " + std::to_string(kKeepAuto) +
                             " of these are kept apart from the backups taken before your own saves.\n";
    wrote = wrote && WriteAll(folder / PathOf(kAutoMark), std::vector<uint8_t>(text.begin(), text.end()));
  }
  if (!wrote) {
    if (error != nullptr) *error = "can't write " + Utf8(folder / file);
    fs::remove_all(folder, ec);
    return {};
  }
  Prune(cardBackups, keep);
  return folder;
}

namespace {

bool Install(const fs::path& tmp, const fs::path& at, std::string& why) {
  std::error_code ec;
  if (engine::files::Replace(tmp, at, ec)) return true;
  why = ec.message();
  std::error_code ec2;
  fs::remove(tmp, ec2);
  return false;
}

struct Before {
  fs::path at;
  bool existed = false;
  std::vector<uint8_t> bytes;
};

bool PutBack(const Before& b) {
  std::error_code ec;
  if (!b.existed) {
    fs::remove(b.at, ec);
    return !fs::exists(b.at, ec);
  }
  fs::path tmp = b.at;
  tmp += PathOf(".restoring");
  std::string why;
  if (WriteAll(tmp, b.bytes) && Install(tmp, b.at, why)) return true;
  fs::remove(tmp, ec);
  return WriteAll(b.at, b.bytes);
}

}

bool Restore(const Backup& backup, const std::string& fileName, const fs::path& cardFolder,
             const fs::path& backupsFolder, size_t keep, std::string& error, const fs::path& companionFolder) {
  const fs::path file = PathOf(fileName);
  std::vector<uint8_t> bytes;
  if (!ReadAll(backup.folder / file, bytes)) {
    error = "The backup's file can't be read: " + Utf8(backup.folder / file);
    return false;
  }
  std::vector<Companion> back;
  if (!companionFolder.empty()) {
    for (const File& c : backup.companions) {
      Companion comp;
      comp.name = c.name;
      if (!ReadAll(backup.folder / PathOf(c.name), comp.bytes)) {
        error = "The backup's extension file can't be read: " + Utf8(backup.folder / PathOf(c.name));
        return false;
      }
      back.push_back(std::move(comp));
    }
  }
  std::error_code ec;
  const fs::path target = cardFolder / file;
  Before mainBefore;
  mainBefore.at = target;
  std::vector<Before> compBefore;
  for (const Companion& comp : back) {
    Before b;
    b.at = companionFolder / PathOf(comp.name);
    b.existed = fs::exists(b.at, ec);
    if (b.existed && !ReadAll(b.at, b.bytes)) {
      error = "The save's extension file " + Utf8(b.at) +
              " can't be read (is another program using it?), so the save can't be restored with it: nothing was changed.";
      return false;
    }
    compBefore.push_back(std::move(b));
  }
  if (fs::exists(target, ec)) {
    std::vector<uint8_t> current;
    if (!ReadAll(target, current)) {
      error = "The current save can't be read, so it can't be backed up first: nothing was changed.";
      return false;
    }
    std::vector<Companion> now;
    if (!companionFolder.empty()) {
      for (const auto& e : fs::directory_iterator(companionFolder, ec)) {
        const std::string n = Utf8(e.path().filename());
        std::vector<uint8_t> ext;
        if (n.size() > 4 && n.compare(n.size() - 4, 4, ".ext") == 0 && ReadAll(e.path(), ext) &&
            engine::saveext::PairsWithGci(ext, current)) {
          now.push_back({n, std::move(ext)});
        }
      }
    }
    std::string why;
    if (AddWith(backupsFolder, backup.card, fileName, current, now, std::time(nullptr), keep, &why).empty() && !why.empty()) {
      error = "The current save couldn't be backed up (" + why + "): nothing was changed.";
      return false;
    }
    mainBefore.existed = true;
    mainBefore.bytes = std::move(current);
  }
  fs::create_directories(cardFolder, ec);
  const fs::path temp = cardFolder / PathOf(fileName + ".restoring");
  std::vector<fs::path> temps;
  const auto dropTemps = [&] {
    std::error_code e2;
    fs::remove(temp, e2);
    for (const fs::path& t : temps) fs::remove(t, e2);
  };
  if (!WriteAll(temp, bytes)) {
    dropTemps();
    error = "Can't write into the memory card's folder: " + Utf8(cardFolder) + ". Nothing was changed.";
    return false;
  }
  if (!back.empty()) fs::create_directories(companionFolder, ec);
  for (const Companion& comp : back) {
    temps.push_back(companionFolder / PathOf(comp.name + ".restoring"));
    if (!WriteAll(temps.back(), comp.bytes)) {
      dropTemps();
      error = "The save's extension file can't be written into " + Utf8(companionFolder) + ". Nothing was changed.";
      return false;
    }
  }
  std::string why;
  if (!Install(temp, target, why)) {
    dropTemps();
    if (!PutBack(mainBefore)) {
      error = "Can't replace the save (" + why + "), and the save as it was couldn't be put back either: it is kept in " +
              Utf8(backupsFolder / PathOf(backup.card)) + " (the newest backup).";
      return false;
    }
    error = "Can't replace the save (" + why + "): nothing was changed.";
    return false;
  }
  for (size_t i = 0; i < back.size(); i++) {
    if (Install(temps[i], compBefore[i].at, why)) continue;
    bool undone = PutBack(mainBefore);
    for (size_t j = 0; j < i; j++) undone = PutBack(compBefore[j]) && undone;
    for (size_t j = i; j < temps.size(); j++) fs::remove(temps[j], ec);
    if (!undone) {
      error = "The save's extension file " + Utf8(compBefore[i].at) + " could not be replaced (" + why +
              "), and the save as it was couldn't be put back fully either. The save as it was is kept in " +
              Utf8(backupsFolder / PathOf(backup.card)) + " (the newest backup): restore that one once nothing uses the files.";
      return false;
    }
    error = "The save's extension file " + Utf8(compBefore[i].at) + " could not be replaced (" + why +
            "). Is another program using it? The save was left as it was: nothing was changed.";
    return false;
  }
  for (const Companion& comp : back) fs::remove(companionFolder / PathOf(comp.name + ".new"), ec);
  return true;
}

std::string SizeText(uint64_t bytes) {
  char buf[32];
  if (bytes >= 1024 * 1024) {
    std::snprintf(buf, sizeof buf, "%.1f MB", bytes / (1024.0 * 1024.0));
  } else if (bytes >= 1024) {
    std::snprintf(buf, sizeof buf, "%llu KB", static_cast<unsigned long long>((bytes + 512) / 1024));
  } else {
    std::snprintf(buf, sizeof buf, "%llu bytes", static_cast<unsigned long long>(bytes));
  }
  return buf;
}

std::string CardTimeText(uint32_t secondsSince2000) {
  if (secondsSince2000 == 0) return {};
  const std::time_t t = static_cast<std::time_t>(946684800) + secondsSince2000;
  std::tm tm{};
  gmtime_s(&tm, &t);
  char buf[32];
  std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M", &tm);
  return buf;
}

}
