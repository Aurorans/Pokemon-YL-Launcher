#ifndef ENGINE_ATOMIC_FILE_H
#define ENGINE_ATOMIC_FILE_H

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace engine::files {

std::filesystem::path WithSuffix(const std::filesystem::path& path, const char* suffix);

bool Replace(const std::filesystem::path& from, const std::filesystem::path& to, std::error_code& ec);

bool WriteAtomic(const std::filesystem::path& path, const void* data, size_t size, std::error_code& ec, const char* tempSuffix = ".tmp",
                 bool keepFinished = false);
inline bool WriteAtomic(const std::filesystem::path& path, const std::vector<uint8_t>& bytes, std::error_code& ec) {
  return WriteAtomic(path, bytes.data(), bytes.size(), ec);
}
inline bool WriteAtomic(const std::filesystem::path& path, const std::string& text, std::error_code& ec) {
  return WriteAtomic(path, text.data(), text.size(), ec);
}

}

#endif
