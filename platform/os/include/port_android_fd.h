#ifndef PORT_ANDROID_FD_H
#define PORT_ANDROID_FD_H

#ifdef __ANDROID__
#include <SDL3/SDL_iostream.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <string>

inline std::string PortAndroid_ResolveContent(const std::string& uri, int& fd) {
  fd = -1;
  if (uri.compare(0, 10, "content://") != 0) {
    return uri;
  }
  SDL_IOStream* io = SDL_IOFromFile(uri.c_str(), "rb");
  if (io == nullptr) {
    return std::string();
  }
  std::string result;
  const SDL_PropertiesID props = SDL_GetIOProperties(io);
  std::FILE* fp = props != 0 ? static_cast<std::FILE*>(SDL_GetPointerProperty(props, SDL_PROP_IOSTREAM_STDIO_FILE_POINTER, nullptr)) : nullptr;
  if (fp != nullptr) {
    const int copy = dup(fileno(fp));
    if (copy >= 0) {
      fd = copy;
      result = "/proc/self/fd/" + std::to_string(copy);
    }
  }
  SDL_CloseIO(io);
  return result;
}
inline void PortAndroid_CloseResolved(int fd) {
  if (fd >= 0) {
    close(fd);
  }
}

#include <sys/stat.h>
#include <streambuf>
class PortAndroid_FdStreamBuf : public std::streambuf {
 public:
  explicit PortAndroid_FdStreamBuf(int fd) : fd_(fd) {
    struct stat st;
    size_ = (fd >= 0 && fstat(fd, &st) == 0) ? static_cast<long long>(st.st_size) : -1;
  }
  long long size() const { return size_; }

 protected:
  int_type underflow() override {
    if (gptr() < egptr()) return traits_type::to_int_type(*gptr());
    const long long at = pos_ + (egptr() - eback());
    const ssize_t n = fd_ >= 0 ? pread(fd_, buf_, sizeof buf_, static_cast<off_t>(at)) : -1;
    if (n <= 0) return traits_type::eof();
    pos_ = at;
    setg(buf_, buf_, buf_ + n);
    return traits_type::to_int_type(*gptr());
  }
  pos_type seekoff(off_type off, std::ios_base::seekdir dir, std::ios_base::openmode) override {
    const long long cur = pos_ + (gptr() - eback());
    const long long to = dir == std::ios_base::beg ? off : dir == std::ios_base::cur ? cur + off : size_ + off;
    return seekpos(static_cast<pos_type>(to), std::ios_base::in);
  }
  pos_type seekpos(pos_type p, std::ios_base::openmode) override {
    const long long to = static_cast<long long>(p);
    if (to < 0) return pos_type(off_type(-1));
    pos_ = to;
    setg(buf_, buf_, buf_);
    return p;
  }

 private:
  int fd_ = -1;
  long long size_ = -1, pos_ = 0;
  char buf_[65536];
};
#endif

#endif
