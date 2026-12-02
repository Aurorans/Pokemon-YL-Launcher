#include "atomic_file.h"

#include <chrono>
#include <fstream>
#include <thread>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <cstdio>
#endif

namespace fs = std::filesystem;

namespace engine::files {

fs::path WithSuffix(const fs::path& path, const char* suffix) {
  fs::path::string_type text = path.native();
  for (const char* c = suffix; c != nullptr && *c != '\0'; ++c) {
    text.push_back(static_cast<fs::path::value_type>(static_cast<unsigned char>(*c)));
  }
  return fs::path(std::move(text));
}

bool Replace(const fs::path& from, const fs::path& to, std::error_code& ec) {
  ec.clear();
#if defined(_WIN32)
  DWORD error = 0;
  for (int attempt = 0; attempt < 8; attempt++) {
    if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    error = GetLastError();
    if (error != ERROR_SHARING_VIOLATION && error != ERROR_LOCK_VIOLATION && error != ERROR_ACCESS_DENIED) break;
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
  }
  ec = std::error_code(static_cast<int>(error), std::system_category());
  return false;
#else
  if (std::rename(from.c_str(), to.c_str()) == 0) return true;
  ec = std::error_code(errno, std::generic_category());
  return false;
#endif
}

bool WriteAtomic(const fs::path& path, const void* data, size_t size, std::error_code& ec, const char* tempSuffix, bool keepFinished) {
  ec.clear();
  const fs::path temp = WithSuffix(path, tempSuffix != nullptr ? tempSuffix : ".tmp");
  {
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    if (out && size > 0) out.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
    out.close();
    if (!out) {
      std::error_code ignored;
      fs::remove(temp, ignored);
      ec = std::make_error_code(std::errc::io_error);
      return false;
    }
  }
  if (Replace(temp, path, ec)) return true;
  if (!keepFinished) {
    std::error_code ignored;
    fs::remove(temp, ignored);
  }
  return false;
}

}
