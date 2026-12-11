#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <mutex>
#include <utility>
#include <vector>

extern "C" void* GSmemAllocHeap(int32_t heap, uint32_t size);
extern "C" void GSmemFreeHeap(int32_t heap, void* ptr);

namespace {
constexpr size_t kChunk = 1u << 20;
constexpr size_t kAlign = 32;
constexpr size_t kMaxChunks = 16;

struct Chunk {
  uintptr_t lo = 0, hi = 0;
  std::map<uintptr_t, size_t> free;
};

std::mutex sLock;
void* (*sAlloc)(size_t size) = nullptr;
std::vector<Chunk> sChunks;
std::map<uintptr_t, size_t> sUsed;
unsigned sTold = 0;
size_t sUsedBytes = 0, sPeakBytes = 0;

void* take(Chunk& c, size_t size) {
  for (auto it = c.free.begin(); it != c.free.end(); ++it) {
    if (it->second < size) continue;
    const uintptr_t at = it->first;
    const size_t left = it->second - size;
    c.free.erase(it);
    if (left != 0) c.free.emplace(at + size, left);
    sUsed.emplace(at, size);
    return reinterpret_cast<void*>(at);
  }
  return nullptr;
}

void* spare_alloc(size_t size) {
  size = (size + kAlign - 1) & ~(kAlign - 1);
  for (Chunk& c : sChunks) {
    if (void* p = take(c, size)) return p;
  }
  if (sChunks.size() >= kMaxChunks || size > kChunk) return nullptr;
  void* block = sAlloc(kChunk);
  if (block == nullptr) return nullptr;
  Chunk c;
  c.lo = reinterpret_cast<uintptr_t>(block);
  c.hi = c.lo + kChunk;
  c.free.emplace(c.lo, kChunk);
  sChunks.push_back(std::move(c));
  return take(sChunks.back(), size);
}

bool spare_free(void* ptr) {
  const uintptr_t at = reinterpret_cast<uintptr_t>(ptr);
  auto used = sUsed.find(at);
  if (used == sUsed.end()) return false;
  const size_t size = used->second;
  sUsed.erase(used);
  sUsedBytes -= size;
  for (Chunk& c : sChunks) {
    if (at < c.lo || at >= c.hi) continue;
    auto next = c.free.lower_bound(at);
    uintptr_t start = at;
    size_t len = size;
    if (next != c.free.begin()) {
      auto prev = std::prev(next);
      if (prev->first + prev->second == at) { start = prev->first; len += prev->second; c.free.erase(prev); }
    }
    if (next != c.free.end() && at + size == next->first) { len += next->second; c.free.erase(next); }
    c.free.emplace(start, len);
    break;
  }
  return true;
}
}

void xd_fsys_overflow(bool want, void* (*alloc)(size_t size)) {
  const char* e = std::getenv("XD_FSYS_OVERFLOW");
  if (e != nullptr && e[0] == '0') want = false;
  if (e != nullptr && e[0] == '1') want = true;
  std::lock_guard<std::mutex> g(sLock);
  sAlloc = want ? alloc : nullptr;
}

extern "C" void* PortXD_FsysAllocHeap(int32_t heap, uint32_t size) {
  void* p = GSmemAllocHeap(heap, size);
  if (p != nullptr) return p;
  std::lock_guard<std::mutex> g(sLock);
  if (sAlloc == nullptr) return nullptr;
  p = spare_alloc(size);
  if (p == nullptr) return nullptr;
  sUsedBytes += sUsed[reinterpret_cast<uintptr_t>(p)];
  if (sUsedBytes > sPeakBytes) sPeakBytes = sUsedBytes;
  if (sTold < 8) {
    sTold++;
    std::fprintf(stderr, "[fsys] header of %u bytes did not fit the loader's heap: from the port's spare room (%zu bytes there now, peak %zu;"
                 " extra-assets archives are bigger than the disc's)\n", size, sUsedBytes, sPeakBytes);
  }
  return p;
}

extern "C" void PortXD_FsysFreeHeap(int32_t heap, void* ptr) {
  {
    std::lock_guard<std::mutex> g(sLock);
    if (!sUsed.empty() && spare_free(ptr)) return;
  }
  GSmemFreeHeap(heap, ptr);
}
