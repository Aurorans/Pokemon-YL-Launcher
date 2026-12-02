#include "atomic_file.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace fs = std::filesystem;
namespace ef = engine::files;

static int sFails = 0;
static void Check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
  if (!ok) sFails++;
}

static std::string Read(const fs::path& p) {
  std::ifstream in(p, std::ios::binary);
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
static void Write(const fs::path& p, const std::string& s) {
  std::ofstream out(p, std::ios::binary | std::ios::trunc);
  out << s;
}

#if defined(_WIN32)
static HANDLE Hold(const fs::path& p) {
  return CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
}
#endif

int main(int argc, char** argv) {
  const fs::path base = argc > 1 ? fs::path(argv[1]) : fs::temp_directory_path() / "atomic_file_test";
  std::error_code ec;
  fs::remove_all(base, ec);
#if defined(_WIN32)
  const fs::path dir = base / fs::path(L"profile_\u4e2d\u6587");
#else
  const fs::path dir = base / fs::path("profile_\xe4\xb8\xad\xe6\x96\x87");
#endif
  fs::create_directories(dir, ec);
  Check(fs::is_directory(dir), "a folder named outside the code page");

  bool threw = false;
  try {
    const fs::path file = dir / "save.ext";
    Check(ef::WithSuffix(file, ".tmp").native() == file.native() + fs::path(".tmp").native(), "WithSuffix appends to the native name");
    Check(ef::WriteAtomic(file, std::string("first"), ec) && Read(file) == "first", "a new file written");
    Check(!fs::exists(ef::WithSuffix(file, ".tmp")), "no temporary file left");
    Check(ef::WriteAtomic(file, std::string("second"), ec) && Read(file) == "second", "an existing file replaced");

    Write(dir / "a.new", "NEW");
    Check(ef::Replace(dir / "a.new", file, ec) && Read(file) == "NEW" && !fs::exists(dir / "a.new"), "Replace: the new file in place");
    Check(!ef::Replace(dir / "missing.new", file, ec) && ec && Read(file) == "NEW", "Replace from a missing file: fails, the old one stays");
#if defined(_WIN32)
    {
      Write(dir / "b.new", "NEWER");
      HANDLE h = Hold(file);
      Check(h != INVALID_HANDLE_VALUE, "(the old file is held open)");
      const bool replaced = ef::Replace(dir / "b.new", file, ec);
      CloseHandle(h);
      Check(!replaced && Read(file) == "NEW" && Read(dir / "b.new") == "NEWER", "old file held: fails, both files as they were (" + ec.message() + ")");
    }
    {
      HANDLE h = Hold(dir / "b.new");
      const bool replaced = ef::Replace(dir / "b.new", file, ec);
      CloseHandle(h);
      Check(!replaced && Read(file) == "NEW" && fs::exists(dir / "b.new"), "new file held: fails, the old file is NOT deleted");
      Check(ef::Replace(dir / "b.new", file, ec) && Read(file) == "NEWER", "once let go it works");
    }
    {
      HANDLE h = Hold(file);
      const bool wrote = ef::WriteAtomic(file, "X", 1, ec, ".tmp", true);
      CloseHandle(h);
      Check(!wrote && Read(file) == "NEWER" && Read(ef::WithSuffix(file, ".tmp")) == "X", "WriteAtomic onto a held file: fails, keepFinished keeps the finished temporary");
      Check(!ef::WriteAtomic(dir / "nofolder" / "x.bin", "X", 1, ec) && !fs::exists(dir / "nofolder"), "WriteAtomic into a missing folder: fails cleanly");
    }
#endif
  } catch (const std::exception& e) {
    threw = true;
    std::printf("exception: %s\n", e.what());
  }
  Check(!threw, "no exception");
  fs::remove_all(base, ec);
  std::printf(sFails == 0 ? "atomic_file_test: all passed\n" : "atomic_file_test: %d FAILED\n", sFails);
  return sFails == 0 ? 0 : 1;
}
