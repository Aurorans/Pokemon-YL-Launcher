#include "gc_dsp.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#if defined(_MSC_VER)
#define DSP_INLINE __forceinline
#define DSP_NOINLINE __declspec(noinline)
#else
#define DSP_INLINE inline __attribute__((always_inline))
#define DSP_NOINLINE __attribute__((noinline))
#endif

namespace {

constexpr int64_t kMask40 = 0xFFFFFFFFFFll;
constexpr uint16_t SR_C = 0x0001, SR_O = 0x0002, SR_Z = 0x0004, SR_S = 0x0008, SR_AS = 0x0010, SR_TB = 0x0020,
                   SR_LZ = 0x0040, SR_OS = 0x0080, SR_IE = 0x0200, SR_EIE = 0x0800, SR_AM = 0x2000,
                   SR_SXM = 0x4000, SR_SU = 0x8000;
constexpr uint16_t CTRL_RESET = 0x0001, CTRL_INT = 0x0002, CTRL_HALT = 0x0004, CTRL_INIT = 0x0800;

DSP_INLINE int64_t w40(int64_t v) { return (v << 24) >> 24; }
DSP_INLINE int64_t s16(uint16_t v) { return static_cast<int16_t>(v); }
DSP_INLINE int64_t s8(uint8_t v) { return static_cast<int8_t>(v); }

}

struct GcDsp {
  GcDspHost host{};
  uint16_t iram[0x1000]{};
  uint16_t irom[0x1000]{};
  uint16_t dram[0x1000]{};
  uint16_t coef[0x800]{};
  bool haveIrom = false, haveCoef = false;

  struct RegFile {
    uint16_t ar[4], ix[4], wr[4];
    uint16_t st[4];
    uint16_t accHigh[2];
    uint16_t config, sr;
    uint16_t pl, pm1, ph, pm2;
    uint16_t axl[2], axh[2];
    uint16_t accLowMid[4];
  };
  union {
    RegFile rf{};
    uint16_t rfa[32];
  };
  uint16_t stack[4][32]{};
  uint8_t stackPtr[4]{};
  int64_t ac[2]{};
  uint16_t pc = 0;

  uint16_t hw[256]{};
  uint32_t dspMail = 0, cpuMail = 0;
  uint16_t control = CTRL_INIT | CTRL_HALT;
  uint8_t pending = 0;
  uint32_t acsa = 0, acea = 0, acca = 0;
  bool accStopped = false;
  uint32_t iramGen = 0;

  std::unordered_map<uint16_t, std::pair<GcDspRomRoutine, void*>> romRoutines;
  uint32_t portRomState[16]{};
  bool waitingForCpu = false;
  bool loggedCoef = false;
  bool native = true;
  struct KCache {
    uint16_t start = 0xFFFF, end = 0;
    int16_t kernel = -1;
    uint8_t len = 0;
    uint16_t words[40]{};
  };
  KCache kcache[64];
};

namespace {

void log(GcDsp* d, const std::string& msg) {
  if (d->host.log != nullptr) {
    d->host.log(d->host.user, msg.c_str());
  }
}

DSP_INLINE void push(GcDsp* d, int s, uint16_t v) {
  d->stackPtr[s] = (d->stackPtr[s] + 1) & 31;
  d->stack[s][d->stackPtr[s]] = d->rf.st[s];
  d->rf.st[s] = v;
}
DSP_INLINE uint16_t pop(GcDsp* d, int s) {
  const uint16_t r = d->rf.st[s];
  d->rf.st[s] = d->stack[s][d->stackPtr[s]];
  d->stackPtr[s] = (d->stackPtr[s] - 1) & 31;
  return r;
}

DSP_INLINE uint16_t acc_l(const GcDsp* d, int n) { return static_cast<uint16_t>(d->ac[n]); }
DSP_INLINE uint16_t acc_m(const GcDsp* d, int n) { return static_cast<uint16_t>(d->ac[n] >> 16); }
DSP_INLINE uint16_t acc_h(const GcDsp* d, int n) { return static_cast<uint16_t>(static_cast<int16_t>(d->ac[n] >> 32)); }
DSP_INLINE void set_acc_l(GcDsp* d, int n, uint16_t v) { d->ac[n] = (d->ac[n] & ~0xFFFFll) | v; }
DSP_INLINE void set_acc_m(GcDsp* d, int n, uint16_t v) { d->ac[n] = (d->ac[n] & ~0xFFFF0000ll) | (static_cast<int64_t>(v) << 16); }
DSP_INLINE void set_acc_h(GcDsp* d, int n, uint16_t v) {
  d->ac[n] = (d->ac[n] & 0xFFFFFFFFll) | (s8(static_cast<uint8_t>(v)) << 32);
}
DSP_INLINE bool outside_s32(int64_t v) { return v < -2147483648ll || v > 2147483647ll; }
DSP_INLINE uint16_t acc_m_sat(const GcDsp* d, int n) {
  if ((d->rf.sr & SR_SXM) && outside_s32(d->ac[n])) {
    return d->ac[n] > 0 ? 0x7FFF : 0x8000;
  }
  return acc_m(d, n);
}
DSP_INLINE int64_t ax(const GcDsp* d, int n) { return static_cast<int32_t>((static_cast<uint32_t>(d->rf.axh[n]) << 16) | d->rf.axl[n]); }

DSP_INLINE int64_t prod(const GcDsp* d) {
  return s8(static_cast<uint8_t>(d->rf.ph)) * 0x100000000ll + ((static_cast<int64_t>(d->rf.pm1) + d->rf.pm2) << 16) + d->rf.pl;
}
DSP_INLINE void set_prod(GcDsp* d, int64_t v) {
  const uint64_t u = static_cast<uint64_t>(v) & kMask40;
  d->rf.pl = static_cast<uint16_t>(u);
  d->rf.pm1 = static_cast<uint16_t>(u >> 16);
  d->rf.ph = static_cast<uint16_t>((u >> 32) & 0xFF);
  d->rf.pm2 = 0;
}
DSP_INLINE int64_t round_hm(int64_t p) {
  return (p & 0x10000) ? ((p + 0x8000) & ~0xFFFFll) : ((p + 0x7FFF) & ~0xFFFFll);
}
enum MulMode { MUL_SIGNED, MUL_UNSIGNED, MUL_MIXED };
DSP_INLINE int64_t multiply(const GcDsp* d, uint16_t a, uint16_t b, MulMode mode) {
  int64_t r;
  if ((d->rf.sr & SR_SU) && mode == MUL_UNSIGNED) {
    r = static_cast<int64_t>(a) * b;
  } else if ((d->rf.sr & SR_SU) && mode == MUL_MIXED) {
    r = static_cast<int64_t>(a) * s16(b);
  } else {
    r = s16(a) * s16(b);
  }
  return (d->rf.sr & SR_AM) ? r : r * 2;
}

DSP_INLINE void flags40(GcDsp* d, int64_t r, bool carry, bool overflow) {
  d->rf.sr &= ~0x3F;
  if (carry) d->rf.sr |= SR_C;
  if (overflow) d->rf.sr |= SR_O | SR_OS;
  if (r == 0) d->rf.sr |= SR_Z;
  if (r < 0) d->rf.sr |= SR_S;
  if (outside_s32(r)) d->rf.sr |= SR_AS;
  const int top = static_cast<int>((r >> 30) & 3);
  if (top == 0 || top == 3) d->rf.sr |= SR_TB;
}
DSP_INLINE void flags16(GcDsp* d, uint16_t v, bool as) {
  d->rf.sr &= ~0x3F;
  if (v == 0) d->rf.sr |= SR_Z;
  if (v & 0x8000) d->rf.sr |= SR_S;
  if (as) d->rf.sr |= SR_AS;
  const int top = (v >> 14) & 3;
  if (top == 0 || top == 3) d->rf.sr |= SR_TB;
}
DSP_INLINE bool add_carry(int64_t a, int64_t r) {
  return static_cast<uint64_t>(a & kMask40) > static_cast<uint64_t>(r & kMask40);
}
DSP_INLINE bool add_overflow(int64_t a, int64_t b, int64_t r) { return (a < 0) == (b < 0) && (r < 0) != (a < 0); }
DSP_INLINE void do_add(GcDsp* d, int n, int64_t b) {
  const int64_t a = d->ac[n];
  const int64_t r = w40(a + b);
  d->ac[n] = r;
  flags40(d, r, add_carry(a, r), add_overflow(a, b, r));
}
DSP_INLINE int64_t sub_flags(GcDsp* d, int64_t a, int64_t b) {
  const int64_t r = w40(a - b);
  const bool carry = static_cast<uint64_t>(a & kMask40) >= static_cast<uint64_t>(r & kMask40);
  flags40(d, r, carry, add_overflow(a, -b, r));
  return r;
}
bool condition_of(uint16_t sr, int cc) {
  const bool c = sr & SR_C, o = sr & SR_O, z = sr & SR_Z, s = sr & SR_S, as = sr & SR_AS, tb = sr & SR_TB,
             lz = sr & SR_LZ;
  switch (cc) {
  case 0x0: return o == s;
  case 0x1: return o != s;
  case 0x2: return o == s && !z;
  case 0x3: return o != s || z;
  case 0x4: return !z;
  case 0x5: return z;
  case 0x6: return !c;
  case 0x7: return c;
  case 0x8: return !as;
  case 0x9: return as;
  case 0xA: return !(!(as || tb) || z);
  case 0xB: return !(as || tb) || z;
  case 0xC: return !lz;
  case 0xD: return lz;
  case 0xE: return o;
  default: return true;
  }
}
uint8_t sCondTable[16][128];
DSP_INLINE bool condition(const GcDsp* d, int cc) { return sCondTable[cc & 15][d->rf.sr & 0x7F] != 0; }

DSP_INLINE uint16_t addr_inc(uint16_t ar, uint16_t wr) {
  if (wr == 0xFFFF) return static_cast<uint16_t>(ar + 1);
  const uint32_t m = 2u * (wr | 1u);
  uint32_t n = static_cast<uint32_t>(ar) + 1;
  if ((n ^ ar) > m) n -= static_cast<uint32_t>(wr) + 1;
  return static_cast<uint16_t>(n);
}
DSP_INLINE uint16_t addr_dec(uint16_t ar, uint16_t wr) {
  if (wr == 0xFFFF) return static_cast<uint16_t>(ar - 1);
  const uint32_t m = 2u * (wr | 1u);
  uint32_t n = static_cast<uint32_t>(ar) + wr;
  if (((n ^ ar) & m) > wr) n -= static_cast<uint32_t>(wr) + 1;
  return static_cast<uint16_t>(n);
}
DSP_INLINE uint16_t addr_add(uint16_t ar, uint16_t wr, uint16_t ixv) {
  if (wr == 0xFFFF) return static_cast<uint16_t>(ar + ixv);
  const uint32_t m = 2u * (wr | 1u);
  const uint32_t ix = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(ixv)));
  uint32_t n = static_cast<uint32_t>(ar) + ix;
  const uint32_t carries = (n ^ ar ^ ix) & m;
  if (static_cast<int16_t>(ixv) >= 0) {
    if (carries > wr) n -= static_cast<uint32_t>(wr) + 1;
  } else if ((((n + wr + 1) ^ n) & carries) <= wr) {
    n += static_cast<uint32_t>(wr) + 1;
  }
  return static_cast<uint16_t>(n);
}
DSP_INLINE uint16_t addr_sub(uint16_t ar, uint16_t wr, uint16_t ixv) {
  if (wr == 0xFFFF) return static_cast<uint16_t>(ar - ixv);
  const uint32_t m = 2u * (wr | 1u);
  const uint32_t ix = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(ixv)));
  uint32_t n = static_cast<uint32_t>(ar) - ix;
  const uint32_t carries = (n ^ ar ^ ~ix) & m;
  if (ix > 0xFFFF8000u) {
    if (carries > wr) n -= static_cast<uint32_t>(wr) + 1;
  } else if ((((n + wr + 1) ^ n) & carries) <= wr) {
    n += static_cast<uint32_t>(wr) + 1;
  }
  return static_cast<uint16_t>(n);
}
DSP_INLINE uint16_t ar_inc(const GcDsp* d, int r) { return addr_inc(d->rf.ar[r], d->rf.wr[r]); }
DSP_INLINE uint16_t ar_dec(const GcDsp* d, int r) { return addr_dec(d->rf.ar[r], d->rf.wr[r]); }
DSP_INLINE uint16_t ar_addix(const GcDsp* d, int r, int i) { return addr_add(d->rf.ar[r], d->rf.wr[r], d->rf.ix[i]); }

constexpr uint32_t kPlainRead = 0x0FFC0FFFu, kPlainWrite = 0x0FB00FFFu;
DSP_INLINE uint16_t read_reg(GcDsp* d, int r) {
  if ((kPlainRead >> (r & 31)) & 1) return d->rfa[r & 31];
  switch (r & 31) {
  case 0: case 1: case 2: case 3: return d->rf.ar[r & 3];
  case 4: case 5: case 6: case 7: return d->rf.ix[r & 3];
  case 8: case 9: case 10: case 11: return d->rf.wr[r & 3];
  case 12: case 13: case 14: case 15: return pop(d, r & 3);
  case 16: return acc_h(d, 0);
  case 17: return acc_h(d, 1);
  case 18: return d->rf.config;
  case 19: return d->rf.sr;
  case 20: return d->rf.pl;
  case 21: return d->rf.pm1;
  case 22: return d->rf.ph;
  case 23: return d->rf.pm2;
  case 24: return d->rf.axl[0];
  case 25: return d->rf.axl[1];
  case 26: return d->rf.axh[0];
  case 27: return d->rf.axh[1];
  case 28: return acc_l(d, 0);
  case 29: return acc_l(d, 1);
  case 30: return acc_m_sat(d, 0);
  default: return acc_m_sat(d, 1);
  }
}
DSP_INLINE void write_reg(GcDsp* d, int r, uint16_t v) {
  if ((kPlainWrite >> (r & 31)) & 1) {
    d->rfa[r & 31] = v;
    return;
  }
  switch (r & 31) {
  case 0: case 1: case 2: case 3: d->rf.ar[r & 3] = v; break;
  case 4: case 5: case 6: case 7: d->rf.ix[r & 3] = v; break;
  case 8: case 9: case 10: case 11: d->rf.wr[r & 3] = v; break;
  case 12: case 13: case 14: case 15: push(d, r & 3, v); break;
  case 16: set_acc_h(d, 0, v); break;
  case 17: set_acc_h(d, 1, v); break;
  case 18: d->rf.config = v & 0xFF; break;
  case 19: d->rf.sr = v & ~0x0100; break;
  case 20: d->rf.pl = v; break;
  case 21: d->rf.pm1 = v; break;
  case 22: d->rf.ph = v & 0xFF; break;
  case 23: d->rf.pm2 = v; break;
  case 24: d->rf.axl[0] = v; break;
  case 25: d->rf.axl[1] = v; break;
  case 26: d->rf.axh[0] = v; break;
  case 27: d->rf.axh[1] = v; break;
  case 28: set_acc_l(d, 0, v); break;
  case 29: set_acc_l(d, 1, v); break;
  case 30: set_acc_m(d, 0, v); break;
  default: set_acc_m(d, 1, v); break;
  }
}
DSP_INLINE void load_reg(GcDsp* d, int r, uint16_t v) {
  write_reg(d, r, v);
  if ((r == 30 || r == 31) && (d->rf.sr & SR_SXM)) {
    d->ac[r - 30] = s16(v) << 16;
  }
}

DSP_INLINE uint8_t aram_byte(GcDsp* d, uint32_t byteAddress) {
  return byteAddress < d->host.aramSize && d->host.aram != nullptr ? d->host.aram[byteAddress] : 0;
}
uint16_t acc_raw_sample(GcDsp* d) {
  switch (d->hw[0xD1] & 3) {
  case 0: {
    const uint8_t b = aram_byte(d, (d->acca & 0x3FFFFFFF) >> 1);
    return (d->acca & 1) ? (b & 0xF) : (b >> 4);
  }
  case 1: return aram_byte(d, d->acca & 0x3FFFFFFF);
  case 2: {
    const uint32_t a = (d->acca & 0x3FFFFFFF) * 2;
    return static_cast<uint16_t>(aram_byte(d, a) << 8 | aram_byte(d, a + 1));
  }
  default: return 0;
  }
}
uint16_t acc_read_sample(GcDsp* d) {
  if (d->accStopped) {
    return 0;
  }
  const uint16_t format = d->hw[0xD1];
  const int mode = (format >> 2) & 3;
  const uint16_t raw = (mode == 1 || mode == 3) ? d->hw[0xDF] : acc_raw_sample(d);
  const int idx = (d->hw[0xDA] >> 4) & 7;
  const int64_t c1 = s16(d->hw[0xA0 + 2 * idx]), c2 = s16(d->hw[0xA1 + 2 * idx]);
  const int64_t yn1 = s16(d->hw[0xDB]), yn2 = s16(d->hw[0xDC]);
  int64_t v;
  uint32_t step = 2;
  if (mode == 0) {
    int n = raw & 0xF;
    if (n >= 8) n -= 16;
    const int32_t pred = static_cast<int32_t>(0x400 + c1 * yn1 + c2 * yn2) >> 11;
    v = static_cast<int64_t>(n) * (1 << (d->hw[0xDA] & 0xF)) + pred;
    if (v > 32767) v = 32767;
    if (v < -32768) v = -32768;
    d->hw[0xDC] = d->hw[0xDB];
    d->hw[0xDB] = static_cast<uint16_t>(v);
    d->acca++;
    if ((d->acea & 0xF) == 0 && d->acca == d->acea) {
      d->acca = d->acsa + 1;
    } else if ((d->acea & 0xF) == 1 && d->acca == d->acea - 1) {
      d->acca = d->acsa;
    } else if ((d->acca & 0xF) == 0) {
      d->hw[0xDA] = aram_byte(d, ((d->acca & 0x3FFFFFFF) & ~0xFu) >> 1);
      d->acca += 2;
      step = 4;
    }
  } else {
    const int shifts[4] = {11, 0, 16, 0};
    const int sh = shifts[(format >> 4) & 3];
    v = static_cast<int32_t>((static_cast<int32_t>(s16(d->hw[0xDE])) * static_cast<int32_t>(s16(raw))) >> sh) +
        (static_cast<int32_t>(c1 * yn1) >> sh) + (static_cast<int32_t>(c2 * yn2) >> sh);
    d->hw[0xDC] = d->hw[0xDB];
    d->hw[0xDB] = static_cast<uint16_t>(v);
    if (mode != 1) {
      d->acca++;
    }
  }
  if (d->acca == d->acea + step - 1) {
    d->acca = d->acsa;
    d->accStopped = true;
    d->pending |= 1 << 5;
  }
  d->acca &= 0xBFFFFFFF;
  return static_cast<uint16_t>(v);
}

void do_dma(GcDsp* d) {
  const uint16_t dscr = d->hw[0xC9];
  const uint32_t length = d->hw[0xCB];
  const uint32_t mainAddr = static_cast<uint32_t>(d->hw[0xCE]) << 16 | d->hw[0xCF];
  const uint16_t dspAddr = d->hw[0xCD];
  if (d->hw[0xEF] != 0) {
    return;
  }
  uint8_t* mem = d->host.mainMemory != nullptr ? d->host.mainMemory(d->host.user, mainAddr, length) : nullptr;
  if (mem == nullptr) {
    log(d, "DMA to/from unmapped main memory");
    return;
  }
  uint16_t* target = (dscr & 2) ? d->iram : d->dram;
  if (dscr & 2) d->iramGen++;
  const uint32_t words = length / 2;
  const int hi = (!(dscr & 2) && d->host.dramWordsHostOrder) ? 1 : 0, lo = 1 - hi;
  const uint32_t first = dspAddr & 0xFFFu;
  if (words > 0 && first + words <= 0x1000u && !((dscr & 1) && (dscr & 2))) {
    uint16_t* t = target + first;
    if (dscr & 1) {
      for (uint32_t i = 0; i < words; i++) {
        mem[i * 2 + hi] = static_cast<uint8_t>(t[i] >> 8);
        mem[i * 2 + lo] = static_cast<uint8_t>(t[i]);
      }
    } else {
      for (uint32_t i = 0; i < words; i++) {
        t[i] = static_cast<uint16_t>(mem[i * 2 + hi] << 8 | mem[i * 2 + lo]);
      }
    }
    return;
  }
  for (uint32_t i = 0; i < words; i++) {
    const uint16_t a = static_cast<uint16_t>((dspAddr + i) & 0xFFF);
    if (dscr & 1) {
      if (dscr & 2) {
        log(d, "DMA from instruction memory to the CPU isn't supported");
        return;
      }
      mem[i * 2 + hi] = static_cast<uint8_t>(target[a] >> 8);
      mem[i * 2 + lo] = static_cast<uint8_t>(target[a]);
    } else {
      target[a] = static_cast<uint16_t>(mem[i * 2 + hi] << 8 | mem[i * 2 + lo]);
    }
  }
}

uint16_t hw_read(GcDsp* d, uint8_t r) {
  switch (r) {
  case 0xD3: {
    const uint16_t v = acc_raw_sample(d);
    const bool valid = (d->hw[0xD1] & 3) != 3;
    d->acca = valid ? d->acca + 1 : ((d->acca & ~3u) | ((d->acca + 1) & 3u));
    if (d->acca - 1 == d->acea) {
      d->acca = d->acsa;
      d->pending |= 1 << 3;
    }
    d->acca &= 0xBFFFFFFF;
    return v;
  }
  case 0xD4: return static_cast<uint16_t>(d->acsa >> 16);
  case 0xD5: return static_cast<uint16_t>(d->acsa);
  case 0xD6: return static_cast<uint16_t>(d->acea >> 16);
  case 0xD7: return static_cast<uint16_t>(d->acea);
  case 0xD8: return static_cast<uint16_t>(d->acca >> 16);
  case 0xD9: return static_cast<uint16_t>(d->acca);
  case 0xDD: return acc_read_sample(d);
  case 0xFC:
    if (d->dspMail & 0x80000000u) d->waitingForCpu = true;
    return static_cast<uint16_t>(d->dspMail >> 16);
  case 0xFD: return static_cast<uint16_t>(d->dspMail);
  case 0xFE:
    if (!(d->cpuMail & 0x80000000u)) d->waitingForCpu = true;
    return static_cast<uint16_t>(d->cpuMail >> 16);
  case 0xFF: {
    const uint16_t v = static_cast<uint16_t>(d->cpuMail);
    d->cpuMail &= 0x7FFFFFFF;
    return v;
  }
  default: return d->hw[r];
  }
}
void hw_write(GcDsp* d, uint8_t r, uint16_t v) {
  switch (r) {
  case 0xCB:
    d->hw[0xCB] = v;
    do_dma(d);
    d->hw[0xCB] = 0;
    return;
  case 0xD3:
    if (d->acca & 0x80000000u) {
      const uint32_t a = (d->acca & 0x3FFFFFFF) * 2;
      if (a + 1 < d->host.aramSize && d->host.aram != nullptr) {
        d->host.aram[a] = static_cast<uint8_t>(v >> 8);
        d->host.aram[a + 1] = static_cast<uint8_t>(v);
      }
      d->acca++;
      d->pending |= 1 << 4;
    }
    return;
  case 0xD4: d->acsa = ((static_cast<uint32_t>(v) << 16) | (d->acsa & 0xFFFF)) & 0x3FFFFFFF; return;
  case 0xD5: d->acsa = ((d->acsa & 0xFFFF0000) | v) & 0x3FFFFFFF; return;
  case 0xD6: d->acea = ((static_cast<uint32_t>(v) << 16) | (d->acea & 0xFFFF)) & 0x3FFFFFFF; return;
  case 0xD7: d->acea = ((d->acea & 0xFFFF0000) | v) & 0x3FFFFFFF; return;
  case 0xD8: d->acca = ((static_cast<uint32_t>(v) << 16) | (d->acca & 0xFFFF)) & 0xBFFFFFFF; return;
  case 0xD9: d->acca = ((d->acca & 0xFFFF0000) | v) & 0xBFFFFFFF; return;
  case 0xDA: d->hw[0xDA] = v & 0x7F; return;
  case 0xDC: d->hw[0xDC] = v; d->accStopped = false; return;
  case 0xFB:
    if ((v & 1) && d->host.interruptCpu != nullptr) {
      d->host.interruptCpu(d->host.user);
    }
    return;
  case 0xFC: d->dspMail = ((d->dspMail & 0xFFFF) | (static_cast<uint32_t>(v) << 16)) & 0x7FFFFFFF; return;
  case 0xFD: d->dspMail = (d->dspMail & 0xFFFF0000) | v | 0x80000000u; return;
  case 0xFE: d->cpuMail = ((d->cpuMail & 0xFFFF) | (static_cast<uint32_t>(v) << 16)) & 0x7FFFFFFF; return;
  case 0xFF: d->cpuMail = (d->cpuMail & 0xFFFF0000) | v | 0x80000000u; return;
  default: d->hw[r] = v; return;
  }
}
DSP_NOINLINE void log_no_coef(GcDsp* d, uint16_t a) {
  d->loggedCoef = true;
  char buf[96];
  std::snprintf(buf, sizeof(buf), "read from the coefficient ROM (%04X, at pc %04X), which isn't loaded", a, d->pc);
  log(d, buf);
}
DSP_INLINE uint16_t dmem_read(GcDsp* d, uint16_t a) {
  if (a < 0x1000) return d->dram[a];
  switch (a >> 12) {
  case 0x0: return d->dram[a & 0xFFF];
  case 0x1:
    if (!d->haveCoef && !d->loggedCoef) {
      log_no_coef(d, a);
    }
    return d->coef[a & 0x7FF];
  case 0xF: return hw_read(d, static_cast<uint8_t>(a));
  default: return 0;
  }
}
DSP_INLINE void dmem_write(GcDsp* d, uint16_t a, uint16_t v) {
  if (a < 0x1000) {
    d->dram[a] = v;
    return;
  }
  switch (a >> 12) {
  case 0x0: d->dram[a & 0xFFF] = v; break;
  case 0xF: hw_write(d, static_cast<uint8_t>(a), v); break;
  default: break;
  }
}
DSP_INLINE uint16_t imem_read(const GcDsp* d, uint16_t a) {
  switch (a >> 12) {
  case 0x0: return d->iram[a & 0xFFF];
  case 0x8: return d->irom[a & 0xFFF];
  default: return 0;
  }
}

enum ExtKind { K_NONE, K_DR, K_IR, K_NR, K_MV, K_S, K_SN, K_L, K_LN, K_LS, K_SL, K_LDAX, K_LD, K_COUNT };
struct ExtOut {
  uint16_t v0 = 0, v1 = 0;
  uint16_t a0 = 0, a1 = 0;
  bool wide = false;
};
DSP_INLINE uint16_t ext_src(GcDsp* d, int ss) {
  return ss < 2 ? acc_l(d, ss) : acc_m_sat(d, ss - 2);
}
DSP_INLINE void write_ax_reg(GcDsp* d, int idx, uint16_t v) {
  d->rfa[24 + (idx & 3)] = v;
}
template <int K> DSP_INLINE void ext_before(GcDsp* d, uint8_t e, ExtOut& x) {
  switch (K) {
  case K_DR: x.a0 = ar_dec(d, e & 3); break;
  case K_IR: x.a0 = ar_inc(d, e & 3); break;
  case K_NR: x.a0 = ar_addix(d, e & 3, e & 3); break;
  case K_MV: x.v0 = ext_src(d, e & 3); break;
  case K_S:
  case K_SN: {
    const int dr = e & 3, ss = (e >> 3) & 3;
    dmem_write(d, d->rf.ar[dr], ext_src(d, ss));
    x.a0 = K == K_S ? ar_inc(d, dr) : ar_addix(d, dr, dr);
    break;
  }
  case K_L:
  case K_LN: {
    const int sr = e & 3, dd = (e >> 3) & 7;
    x.v0 = dmem_read(d, d->rf.ar[sr]);
    const int reg = 0x18 + dd;
    x.wide = (reg == 30 || reg == 31) && (d->rf.sr & SR_SXM);
    x.a0 = K == K_L ? ar_inc(d, sr) : ar_addix(d, sr, sr);
    break;
  }
  case K_LS:
  case K_SL: {
    const int s = e & 1;
    const bool load0 = K == K_LS;
    const bool n0 = (e >> 2) & 1, m3 = (e >> 3) & 1;
    dmem_write(d, d->rf.ar[load0 ? 3 : 0], acc_m_sat(d, s));
    x.v0 = dmem_read(d, d->rf.ar[load0 ? 0 : 3]);
    x.a0 = n0 ? ar_addix(d, 0, 0) : ar_inc(d, 0);
    x.a1 = m3 ? ar_addix(d, 3, 3) : ar_inc(d, 3);
    break;
  }
  case K_LDAX:
  case K_LD: {
    const int s = K == K_LDAX ? (e >> 5) & 1 : e & 3;
    const bool n = (e >> 2) & 1, m = (e >> 3) & 1;
    const uint16_t a = d->rf.ar[s], b = d->rf.ar[3];
    x.v0 = dmem_read(d, a);
    x.v1 = (a >> 10) == (b >> 10) ? x.v0 : dmem_read(d, b);
    x.a0 = n ? ar_addix(d, s, s) : ar_inc(d, s);
    x.a1 = m ? ar_addix(d, 3, 3) : ar_inc(d, 3);
    break;
  }
  default: break;
  }
}
template <int K> DSP_INLINE void ext_after(GcDsp* d, uint8_t e, const ExtOut& x) {
  switch (K) {
  case K_DR:
  case K_IR:
  case K_NR:
  case K_S:
  case K_SN: d->rf.ar[e & 3] = x.a0; break;
  case K_MV: write_ax_reg(d, (e >> 2) & 3, x.v0); break;
  case K_L:
  case K_LN: {
    const int sr = e & 3, reg = 0x18 + ((e >> 3) & 7);
    if (x.wide) {
      const int n = reg - 30;
      write_reg(d, 16 + n, (x.v0 & 0x8000) ? 0xFFFF : 0);
      write_reg(d, reg, x.v0);
      write_reg(d, 28 + n, 0);
    } else {
      write_reg(d, reg, x.v0);
    }
    d->rf.ar[sr] = x.a0;
    break;
  }
  case K_LS:
  case K_SL:
    write_ax_reg(d, (e >> 4) & 3, x.v0);
    d->rf.ar[0] = x.a0;
    d->rf.ar[3] = x.a1;
    break;
  case K_LDAX: {
    const int s = (e >> 5) & 1, r = (e >> 4) & 1;
    write_ax_reg(d, 2 + r, x.v0);
    write_ax_reg(d, r, x.v1);
    d->rf.ar[s] = x.a0;
    d->rf.ar[3] = x.a1;
    break;
  }
  case K_LD: {
    const int s = e & 3, dsel = (e >> 5) & 1, rsel = (e >> 4) & 1;
    write_ax_reg(d, dsel ? 2 : 0, x.v0);
    write_ax_reg(d, rsel ? 3 : 1, x.v1);
    d->rf.ar[s] = x.a0;
    d->rf.ar[3] = x.a1;
    break;
  }
  default: break;
  }
}
ExtKind ext_kind_for(const char* name) {
  auto is = [&](const char* n) { return std::strcmp(name, n) == 0; };
  if (is("'NOP")) return K_NONE;
  if (is("'DR")) return K_DR;
  if (is("'IR")) return K_IR;
  if (is("'NR")) return K_NR;
  if (is("'MV")) return K_MV;
  if (is("'S")) return K_S;
  if (is("'SN")) return K_SN;
  if (is("'L")) return K_L;
  if (is("'LN")) return K_LN;
  if (name[1] == 'L' && name[2] == 'S') return K_LS;
  if (name[1] == 'S' && name[2] == 'L') return K_SL;
  if (std::strncmp(name, "'LDAX", 5) == 0) return K_LDAX;
  if (std::strncmp(name, "'LD", 3) == 0) return K_LD;
  return K_NONE;
}

using Handler = void (*)(GcDsp*, uint16_t);
struct Decoded {
  Handler fn;
  uint8_t size;
  uint8_t simple;
};
Decoded sDecoded[0x10000];

DSP_INLINE uint16_t fetch(GcDsp* d) { return imem_read(d, d->pc++); }
DSP_INLINE void skip_next(GcDsp* d) { d->pc += sDecoded[imem_read(d, d->pc)].size; }
DSP_INLINE int64_t sel_ax_part(const GcDsp* d, int sel) {
  return s16(d->rfa[24 + sel]);
}
DSP_INLINE void store_mul(GcDsp* d, int r, int64_t newProd, int kind) {
  const int64_t old = prod(d);
  int64_t acc;
  if (kind == 0) {
    acc = w40(d->ac[r] + old);
  } else if (kind == 1) {
    acc = w40(old);
  } else {
    acc = w40(round_hm(old));
  }
  d->ac[r] = acc;
  set_prod(d, newProd);
  flags40(d, acc, false, false);
}
DSP_INLINE int64_t shift_logical(int64_t acc, int amount, bool left) {
  uint64_t u = static_cast<uint64_t>(acc) & kMask40;
  if (left) {
    u = amount >= 40 ? 0 : (u << amount);
  } else {
    u = amount >= 40 ? 0 : (u >> amount);
  }
  return w40(static_cast<int64_t>(u));
}
DSP_INLINE int64_t shift_arith(int64_t acc, int amount, bool left) {
  if (left) {
    return amount >= 40 ? 0 : w40(static_cast<int64_t>(static_cast<uint64_t>(acc) << amount));
  }
  return acc >> (amount > 63 ? 63 : amount);
}
DSP_INLINE int shift_k(uint16_t src) {
  const int v = src & 0x7F;
  if ((v & 0x3F) == 0) return 0;
  return (v & 0x40) ? (v & 0x3F) - 64 : (v & 0x3F);
}

void op_unknown(GcDsp* d, uint16_t opc) {
  char buf[96];
  std::snprintf(buf, sizeof(buf), "unknown instruction %04X at %04X", opc, static_cast<unsigned>(d->pc - 1));
  log(d, buf);
}

void register_handlers();

}

namespace dspops {
#define OP(name)                                                                                                       \
  struct name {                                                                                                        \
    static DSP_INLINE void run(GcDsp* d, uint16_t o);                                                                  \
  };                                                                                                                   \
  DSP_INLINE void name::run(GcDsp* d, uint16_t o)
OP(NOP) { (void)d, (void)o; }
OP(DAR) { d->rf.ar[o & 3] = ar_dec(d, o & 3); }
OP(IAR) { d->rf.ar[o & 3] = ar_inc(d, o & 3); }
OP(SUBARN) { d->rf.ar[o & 3] = addr_sub(d->rf.ar[o & 3], d->rf.wr[o & 3], d->rf.ix[o & 3]); }
OP(ADDARN) { d->rf.ar[o & 3] = ar_addix(d, o & 3, (o >> 2) & 3); }
OP(HALT) { d->control |= CTRL_HALT; d->pc--; }
OP(LOOP) {
  const uint16_t count = read_reg(d, o & 31);
  if (count != 0) { push(d, 0, d->pc); push(d, 2, d->pc); push(d, 3, count); } else { skip_next(d); }
}
OP(LOOPI) {
  const uint16_t count = o & 0xFF;
  if (count != 0) { push(d, 0, d->pc); push(d, 2, d->pc); push(d, 3, count); } else { skip_next(d); }
}
static DSP_INLINE void bloop(GcDsp* d, uint16_t count) {
  const uint16_t end = fetch(d);
  if (count != 0) { push(d, 0, d->pc); push(d, 2, end); push(d, 3, count); } else { d->pc = end; skip_next(d); }
}
OP(BLOOP) { bloop(d, read_reg(d, o & 31)); }
OP(BLOOPI) { bloop(d, o & 0xFF); }
OP(LRI) { load_reg(d, o & 31, fetch(d)); }
OP(LR) { const uint16_t a = fetch(d); load_reg(d, o & 31, dmem_read(d, a)); }
OP(SR) { const uint16_t a = fetch(d); dmem_write(d, a, read_reg(d, o & 31)); }
OP(IF) { if (!condition(d, o & 15)) skip_next(d); }
OP(J) { const uint16_t a = fetch(d); if (condition(d, o & 15)) d->pc = a; }
OP(CALL) { const uint16_t a = fetch(d); if (condition(d, o & 15)) { push(d, 0, d->pc); d->pc = a; } }
OP(RET) { if (condition(d, o & 15)) d->pc = pop(d, 0); }
OP(RTI) { if (condition(d, o & 15)) { d->rf.sr = pop(d, 1); d->pc = pop(d, 0); } }
OP(JR) { if (condition(d, o & 15)) d->pc = read_reg(d, (o >> 5) & 7); }
OP(CALLR) {
  if (condition(d, o & 15)) { const uint16_t t = read_reg(d, (o >> 5) & 7); push(d, 0, d->pc); d->pc = t; }
}
OP(LSRN) { const int k = shift_k(acc_m(d, 1)); d->ac[0] = k > 0 ? shift_logical(d->ac[0], k, false) : shift_logical(d->ac[0], -k, true); flags40(d, d->ac[0], false, false); }
OP(ASRN) { const int k = shift_k(acc_m(d, 1)); d->ac[0] = k > 0 ? shift_arith(d->ac[0], k, false) : shift_arith(d->ac[0], -k, true); flags40(d, d->ac[0], false, false); }
OP(ADDI) { do_add(d, (o >> 8) & 1, s16(fetch(d)) << 16); }
static DSP_INLINE void logic_imm(GcDsp* d, uint16_t o, int kind) {
  const int n = (o >> 8) & 1;
  const uint16_t imm = fetch(d);
  uint16_t m = acc_m(d, n);
  m = kind == 0 ? (m ^ imm) : kind == 1 ? (m & imm) : (m | imm);
  set_acc_m(d, n, m);
  flags16(d, m, outside_s32(d->ac[n]));
}
OP(XORI) { logic_imm(d, o, 0); }
OP(ANDI) { logic_imm(d, o, 1); }
OP(ORI) { logic_imm(d, o, 2); }
OP(CMPI) { const int n = (o >> 8) & 1; sub_flags(d, d->ac[n], s16(fetch(d)) << 16); }
OP(ANDF) { const int n = (o >> 8) & 1; const uint16_t imm = fetch(d); d->rf.sr = ((acc_m(d, n) & imm) == 0) ? (d->rf.sr | SR_LZ) : (d->rf.sr & ~SR_LZ); }
OP(ANDCF) { const int n = (o >> 8) & 1; const uint16_t imm = fetch(d); d->rf.sr = ((acc_m(d, n) & imm) == imm) ? (d->rf.sr | SR_LZ) : (d->rf.sr & ~SR_LZ); }
static DSP_INLINE void ilrr(GcDsp* d, uint16_t o, int update) {
  const int s = o & 3, n = (o >> 8) & 1;
  load_reg(d, 30 + n, imem_read(d, d->rf.ar[s]));
  if (update == 1) d->rf.ar[s] = ar_dec(d, s);
  if (update == 2) d->rf.ar[s] = ar_inc(d, s);
  if (update == 3) d->rf.ar[s] = ar_addix(d, s, s);
}
OP(ILRR) { ilrr(d, o, 0); }
OP(ILRRD) { ilrr(d, o, 1); }
OP(ILRRI) { ilrr(d, o, 2); }
OP(ILRRN) { ilrr(d, o, 3); }
OP(ADDIS) { do_add(d, (o >> 8) & 1, s8(static_cast<uint8_t>(o)) << 16); }
OP(CMPIS) { const int n = (o >> 8) & 1; sub_flags(d, d->ac[n], s8(static_cast<uint8_t>(o)) << 16); }
OP(LRIS) { load_reg(d, 0x18 + ((o >> 8) & 7), static_cast<uint16_t>(s8(static_cast<uint8_t>(o)))); }
OP(SBCLR) { d->rf.sr &= ~(1 << ((o & 7) + 6)); }
OP(SBSET) { d->rf.sr |= 1 << ((o & 7) + 6); }
OP(LSL) { const int n = (o >> 8) & 1; d->ac[n] = shift_arith(d->ac[n], o & 0x3F, true); flags40(d, d->ac[n], false, false); }
OP(ASL) { const int n = (o >> 8) & 1; d->ac[n] = shift_arith(d->ac[n], o & 0x3F, true); flags40(d, d->ac[n], false, false); }
OP(LSR) { const int n = (o >> 8) & 1; const int i = o & 0x3F; d->ac[n] = shift_logical(d->ac[n], i ? 64 - i : 0, false); flags40(d, d->ac[n], false, false); }
OP(ASR) { const int n = (o >> 8) & 1; const int i = o & 0x3F; d->ac[n] = shift_arith(d->ac[n], i ? 64 - i : 0, false); flags40(d, d->ac[n], false, false); }
OP(SI) { const uint16_t v = fetch(d); dmem_write(d, static_cast<uint16_t>(s8(static_cast<uint8_t>(o))), v); }
static DSP_INLINE void lrr(GcDsp* d, uint16_t o, int update) {
  const int s = (o >> 5) & 3;
  load_reg(d, o & 31, dmem_read(d, d->rf.ar[s]));
  if (update == 1) d->rf.ar[s] = ar_dec(d, s);
  if (update == 2) d->rf.ar[s] = ar_inc(d, s);
  if (update == 3) d->rf.ar[s] = ar_addix(d, s, s);
}
OP(LRR) { lrr(d, o, 0); }
OP(LRRD) { lrr(d, o, 1); }
OP(LRRI) { lrr(d, o, 2); }
OP(LRRN) { lrr(d, o, 3); }
static DSP_INLINE void srr(GcDsp* d, uint16_t o, int update) {
  const int dr = (o >> 5) & 3;
  dmem_write(d, d->rf.ar[dr], read_reg(d, o & 31));
  if (update == 1) d->rf.ar[dr] = ar_dec(d, dr);
  if (update == 2) d->rf.ar[dr] = ar_inc(d, dr);
  if (update == 3) d->rf.ar[dr] = ar_addix(d, dr, dr);
}
OP(SRR) { srr(d, o, 0); }
OP(SRRD) { srr(d, o, 1); }
OP(SRRI) { srr(d, o, 2); }
OP(SRRN) { srr(d, o, 3); }
OP(MRR) { load_reg(d, (o >> 5) & 31, read_reg(d, o & 31)); }
OP(LRS) { load_reg(d, 0x18 + ((o >> 8) & 7), dmem_read(d, static_cast<uint16_t>((d->rf.config << 8) | (o & 0xFF)))); }
OP(SRSH) { dmem_write(d, static_cast<uint16_t>((d->rf.config << 8) | (o & 0xFF)), acc_h(d, (o >> 8) & 1)); }
OP(SRS) { dmem_write(d, static_cast<uint16_t>((d->rf.config << 8) | (o & 0xFF)), ext_src(d, (o >> 8) & 3)); }
static DSP_INLINE void logic_reg(GcDsp* d, int n, uint16_t operand, int kind) {
  uint16_t m = acc_m(d, n);
  m = kind == 0 ? (m ^ operand) : kind == 1 ? (m & operand) : (m | operand);
  set_acc_m(d, n, m);
  flags16(d, m, outside_s32(d->ac[n]));
}
OP(XORR) { logic_reg(d, (o >> 8) & 1, d->rf.axh[(o >> 9) & 1], 0); }
OP(ANDR) { logic_reg(d, (o >> 8) & 1, d->rf.axh[(o >> 9) & 1], 1); }
OP(ORR) { logic_reg(d, (o >> 8) & 1, d->rf.axh[(o >> 9) & 1], 2); }
OP(XORC) { const int n = (o >> 8) & 1; logic_reg(d, n, acc_m(d, 1 - n), 0); }
OP(ANDC) { const int n = (o >> 8) & 1; logic_reg(d, n, acc_m(d, 1 - n), 1); }
OP(ORC) { const int n = (o >> 8) & 1; logic_reg(d, n, acc_m(d, 1 - n), 2); }
OP(NOT) { const int n = (o >> 8) & 1; logic_reg(d, n, 0xFFFF, 0); }
static DSP_INLINE void shift_var(GcDsp* d, int n, uint16_t src, bool logical) {
  const int k = shift_k(src);
  if (logical) {
    d->ac[n] = k > 0 ? shift_logical(d->ac[n], k, true) : shift_logical(d->ac[n], -k, false);
  } else {
    d->ac[n] = k > 0 ? shift_arith(d->ac[n], k, true) : shift_arith(d->ac[n], -k, false);
  }
  flags40(d, d->ac[n], false, false);
}
OP(LSRNRX) { shift_var(d, (o >> 8) & 1, d->rf.axh[(o >> 9) & 1], true); }
OP(ASRNRX) { shift_var(d, (o >> 8) & 1, d->rf.axh[(o >> 9) & 1], false); }
OP(LSRNR) { const int n = (o >> 8) & 1; shift_var(d, n, acc_m(d, 1 - n), true); }
OP(ASRNR) { const int n = (o >> 8) & 1; shift_var(d, n, acc_m(d, 1 - n), false); }
OP(ADDR) { do_add(d, (o >> 8) & 1, sel_ax_part(d, (o >> 9) & 3) << 16); }
OP(ADDAX) { do_add(d, (o >> 8) & 1, ax(d, (o >> 9) & 1)); }
OP(ADD) { const int n = (o >> 8) & 1; do_add(d, n, d->ac[1 - n]); }
OP(ADDP) { do_add(d, (o >> 8) & 1, prod(d)); }
static DSP_INLINE void do_sub(GcDsp* d, int n, int64_t b) { d->ac[n] = sub_flags(d, d->ac[n], b); }
OP(SUBR) { do_sub(d, (o >> 8) & 1, sel_ax_part(d, (o >> 9) & 3) << 16); }
OP(SUBAX) { do_sub(d, (o >> 8) & 1, ax(d, (o >> 9) & 1)); }
OP(SUB) { const int n = (o >> 8) & 1; do_sub(d, n, d->ac[1 - n]); }
OP(SUBP) { do_sub(d, (o >> 8) & 1, prod(d)); }
OP(MOVR) { const int n = (o >> 8) & 1; d->ac[n] = sel_ax_part(d, (o >> 9) & 3) << 16; flags40(d, d->ac[n], false, false); }
OP(MOVAX) { const int n = (o >> 8) & 1; d->ac[n] = ax(d, (o >> 9) & 1); flags40(d, d->ac[n], false, false); }
OP(MOV) { const int n = (o >> 8) & 1; d->ac[n] = d->ac[1 - n]; flags40(d, d->ac[n], false, false); }
OP(MOVP) { const int n = (o >> 8) & 1; const int64_t p = prod(d); d->ac[n] = w40(p); flags40(d, p, false, false); }
OP(ADDAXL) { do_add(d, (o >> 8) & 1, d->rf.axl[(o >> 9) & 1]); }
OP(INCM) { do_add(d, (o >> 8) & 1, 0x10000); }
OP(INC) { do_add(d, (o >> 8) & 1, 1); }
OP(DECM) { do_sub(d, (o >> 8) & 1, 0x10000); }
OP(DEC) { do_sub(d, (o >> 8) & 1, 1); }
OP(NEG) {
  const int n = (o >> 8) & 1;
  const int64_t a = d->ac[n];
  const int64_t r = w40(-a);
  d->ac[n] = r;
  flags40(d, r, a == 0, a == -0x8000000000ll);
}
OP(MOVNP) { const int n = (o >> 8) & 1; const int64_t p = -prod(d); d->ac[n] = w40(p); flags40(d, p, false, false); }
OP(NX) { (void)d, (void)o; }
OP(CLR) { const int n = (o >> 11) & 1; d->ac[n] = 0; flags40(d, 0, false, false); }
OP(CMP) { (void)o; sub_flags(d, d->ac[0], d->ac[1]); }
OP(MULAXH) { (void)o; set_prod(d, multiply(d, d->rf.axh[0], d->rf.axh[0], MUL_SIGNED)); }
OP(CLRP) { (void)o; d->rf.pl = 0; d->rf.pm1 = 0xFFF0; d->rf.ph = 0x00FF; d->rf.pm2 = 0x0010; }
OP(TSTPROD) { (void)o; flags40(d, prod(d), false, false); }
OP(TSTAXH) { flags16(d, d->rf.axh[(o >> 8) & 1], false); }
static DSP_INLINE void mode_bits(GcDsp* d, uint16_t o) {
  switch ((o >> 8) & 7) {
  case 2: d->rf.sr &= ~SR_AM; break;
  case 3: d->rf.sr |= SR_AM; break;
  case 4: d->rf.sr &= ~SR_SU; break;
  case 5: d->rf.sr |= SR_SU; break;
  case 6: d->rf.sr &= ~SR_SXM; break;
  case 7: d->rf.sr |= SR_SXM; break;
  default: break;
  }
}
OP(M2) { mode_bits(d, o); }
OP(M0) { mode_bits(d, o); }
OP(CLR15) { mode_bits(d, o); }
OP(SET15) { mode_bits(d, o); }
OP(SET16) { mode_bits(d, o); }
OP(SET40) { mode_bits(d, o); }
OP(MUL) { const int s = (o >> 11) & 1; set_prod(d, multiply(d, d->rf.axl[s], d->rf.axh[s], MUL_SIGNED)); }
OP(ASR16) { const int n = (o >> 11) & 1; d->ac[n] = d->ac[n] >> 16; flags40(d, d->ac[n], false, false); }
OP(MULMVZ) { const int s = (o >> 11) & 1; store_mul(d, (o >> 8) & 1, multiply(d, d->rf.axl[s], d->rf.axh[s], MUL_SIGNED), 2); }
OP(MULAC) { const int s = (o >> 11) & 1; store_mul(d, (o >> 8) & 1, multiply(d, d->rf.axl[s], d->rf.axh[s], MUL_SIGNED), 0); }
OP(MULMV) { const int s = (o >> 11) & 1; store_mul(d, (o >> 8) & 1, multiply(d, d->rf.axl[s], d->rf.axh[s], MUL_SIGNED), 1); }
static DSP_INLINE int64_t mulx_product(const GcDsp* d, uint16_t o) {
  const int s = (o >> 12) & 1, t = (o >> 11) & 1;
  if (s == 0 && t == 0) return multiply(d, d->rf.axl[0], d->rf.axl[1], MUL_UNSIGNED);
  if (s == 0 && t == 1) return multiply(d, d->rf.axl[0], d->rf.axh[1], MUL_MIXED);
  if (s == 1 && t == 0) return multiply(d, d->rf.axl[1], d->rf.axh[0], MUL_MIXED);
  return multiply(d, d->rf.axh[0], d->rf.axh[1], MUL_SIGNED);
}
OP(MULX) { set_prod(d, mulx_product(d, o)); }
OP(ABS) {
  const int n = (o >> 11) & 1;
  if (d->ac[n] < 0) d->ac[n] = w40(-d->ac[n]);
  flags40(d, d->ac[n], false, false);
}
OP(TST) { flags40(d, d->ac[(o >> 11) & 1], false, false); }
OP(MULXMVZ) { store_mul(d, (o >> 8) & 1, mulx_product(d, o), 2); }
OP(MULXAC) { store_mul(d, (o >> 8) & 1, mulx_product(d, o), 0); }
OP(MULXMV) { store_mul(d, (o >> 8) & 1, mulx_product(d, o), 1); }
static DSP_INLINE int64_t mulc_product(const GcDsp* d, uint16_t o) {
  const int s = (o >> 12) & 1, t = (o >> 11) & 1;
  return multiply(d, acc_m(d, s), d->rf.axh[t], MUL_SIGNED);
}
OP(MULC) { set_prod(d, mulc_product(d, o)); }
OP(CMPAXH) { const int r = (o >> 12) & 1, s = (o >> 11) & 1; sub_flags(d, d->ac[s], s16(d->rf.axh[r]) << 16); }
OP(MULCMVZ) { store_mul(d, (o >> 8) & 1, mulc_product(d, o), 2); }
OP(MULCAC) { store_mul(d, (o >> 8) & 1, mulc_product(d, o), 0); }
OP(MULCMV) { store_mul(d, (o >> 8) & 1, mulc_product(d, o), 1); }
static DSP_INLINE uint16_t reg18(const GcDsp* d, int idx) {
  return idx == 0 ? d->rf.axl[0] : idx == 1 ? d->rf.axl[1] : idx == 2 ? d->rf.axh[0] : d->rf.axh[1];
}
OP(MADDX) { const int s = (o >> 9) & 1, t = (o >> 8) & 1; set_prod(d, prod(d) + multiply(d, reg18(d, s * 2), reg18(d, 1 + t * 2), MUL_SIGNED)); }
OP(MSUBX) { const int s = (o >> 9) & 1, t = (o >> 8) & 1; set_prod(d, prod(d) - multiply(d, reg18(d, s * 2), reg18(d, 1 + t * 2), MUL_SIGNED)); }
OP(MADDC) { const int s = (o >> 9) & 1, t = (o >> 8) & 1; set_prod(d, prod(d) + multiply(d, acc_m(d, s), d->rf.axh[t], MUL_SIGNED)); }
OP(MSUBC) { const int s = (o >> 9) & 1, t = (o >> 8) & 1; set_prod(d, prod(d) - multiply(d, acc_m(d, s), d->rf.axh[t], MUL_SIGNED)); }
OP(LSL16) { const int n = (o >> 8) & 1; d->ac[n] = shift_arith(d->ac[n], 16, true); flags40(d, d->ac[n], false, false); }
OP(MADD) { const int s = (o >> 8) & 1; set_prod(d, prod(d) + multiply(d, d->rf.axl[s], d->rf.axh[s], MUL_SIGNED)); }
OP(LSR16) { const int n = (o >> 8) & 1; d->ac[n] = shift_logical(d->ac[n], 16, false); flags40(d, d->ac[n], false, false); }
OP(MSUB) { const int s = (o >> 8) & 1; set_prod(d, prod(d) - multiply(d, d->rf.axl[s], d->rf.axh[s], MUL_SIGNED)); }
OP(ADDPAXZ) {
  const int n = (o >> 8) & 1, s = (o >> 9) & 1;
  const int64_t p = prod(d);
  const int64_t r = w40(round_hm(p) + (ax(d, s) & ~0xFFFFll));
  d->ac[n] = r;
  flags40(d, r, static_cast<uint64_t>(p & kMask40) > static_cast<uint64_t>(r & kMask40), false);
}
OP(CLRL) { const int n = (o >> 8) & 1; const int64_t r = round_hm(d->ac[n]); d->ac[n] = w40(r); flags40(d, r, false, false); }
OP(MOVPZ) { const int n = (o >> 8) & 1; const int64_t r = round_hm(prod(d)); d->ac[n] = w40(r); flags40(d, r, false, false); }
#undef OP

template <class M, int K> void run_op(GcDsp* d, uint16_t o) {
  ExtOut x;
  ext_before<K>(d, static_cast<uint8_t>(o), x);
  M::run(d, o);
  ext_after<K>(d, static_cast<uint8_t>(o), x);
}
template <class M> void run_plain(GcDsp* d, uint16_t o) { M::run(d, o); }

struct Named {
  const char* name;
  Handler byKind[K_COUNT];
};
#define N0(x) {#x, {run_plain<x>}}
#define NX(x)                                                                                                          \
  {#x,                                                                                                                 \
   {run_plain<x>, run_op<x, K_DR>, run_op<x, K_IR>, run_op<x, K_NR>, run_op<x, K_MV>, run_op<x, K_S>, run_op<x, K_SN>, \
    run_op<x, K_L>, run_op<x, K_LN>, run_op<x, K_LS>, run_op<x, K_SL>, run_op<x, K_LDAX>, run_op<x, K_LD>}}
const Named kNamed[] = {
    N0(NOP), N0(DAR), N0(IAR), N0(SUBARN), N0(ADDARN), N0(HALT), N0(LOOP), N0(BLOOP), N0(LRI), N0(LR), N0(SR),
    N0(IF), N0(J), N0(CALL), N0(RET), N0(RTI), N0(LSRN), N0(ASRN), N0(ADDI), N0(XORI), N0(ANDI), N0(ORI), N0(CMPI),
    N0(ANDF), N0(ANDCF), N0(ILRR), N0(ILRRD), N0(ILRRI), N0(ILRRN), N0(ADDIS), N0(CMPIS), N0(LRIS), N0(LOOPI),
    N0(BLOOPI), N0(SBCLR), N0(SBSET), N0(LSL), N0(LSR), N0(ASL), N0(ASR), N0(SI), N0(JR), N0(CALLR), N0(LRR),
    N0(LRRD), N0(LRRI), N0(LRRN), N0(SRR), N0(SRRD), N0(SRRI), N0(SRRN), N0(MRR), N0(LRS), N0(SRSH), N0(SRS),
    NX(XORR), NX(ANDR), NX(ORR), NX(ANDC), NX(ORC), NX(XORC), NX(NOT), NX(LSRNRX), NX(ASRNRX), NX(LSRNR), NX(ASRNR),
    NX(ADDR), NX(ADDAX), NX(ADD), NX(ADDP), NX(SUBR), NX(SUBAX), NX(SUB), NX(SUBP), NX(MOVR), NX(MOVAX), NX(MOV),
    NX(MOVP), NX(ADDAXL), NX(INCM), NX(INC), NX(DECM), NX(DEC), NX(NEG), NX(MOVNP), NX(NX), NX(CLR), NX(CMP),
    NX(MULAXH), NX(CLRP), NX(TSTPROD), NX(TSTAXH), NX(M2), NX(M0), NX(CLR15), NX(SET15), NX(SET16), NX(SET40),
    NX(MUL), NX(ASR16), NX(MULMVZ), NX(MULAC), NX(MULMV), NX(MULX), NX(ABS), NX(TST), NX(MULXMVZ), NX(MULXAC),
    NX(MULXMV), NX(MULC), NX(CMPAXH), NX(MULCMVZ), NX(MULCAC), NX(MULCMV), NX(MADDX), NX(MSUBX), NX(MADDC),
    NX(MSUBC), NX(LSL16), NX(MADD), NX(LSR16), NX(MSUB), NX(ADDPAXZ), NX(CLRL), NX(MOVPZ),
};
#undef N0
#undef NX
}

namespace {

bool is_simple_word(const char* name, uint16_t o) {
  static const char* const kNo[] = {"HALT", "LOOP", "LOOPI", "BLOOP", "BLOOPI", "IF", "J", "CALL", "RET", "RTI", "JR", "CALLR"};
  for (const char* n : kNo) {
    if (std::strcmp(name, n) == 0) return false;
  }
  auto stack_reg = [](unsigned r) { return (r & 31) >= 12 && (r & 31) <= 15; };
  static const char* const kReg[] = {"LRI", "LR", "SR", "LRR", "LRRD", "LRRI", "LRRN", "SRR", "SRRD", "SRRI", "SRRN"};
  for (const char* n : kReg) {
    if (std::strcmp(name, n) == 0) return !stack_reg(o);
  }
  if (std::strcmp(name, "MRR") == 0) return !stack_reg(o) && !stack_reg(o >> 5);
  return true;
}

void make_decoded() {
  for (int cc = 0; cc < 16; cc++) {
    for (int sr = 0; sr < 128; sr++) sCondTable[cc][sr] = condition_of(static_cast<uint16_t>(sr), cc) ? 1 : 0;
  }
  int count = 0, extCount = 0;
  const DspOpInfo* ops = GcDsp_MainOps(&count);
  const DspOpInfo* extOps = GcDsp_ExtOps(&extCount);
  for (int w = 0; w < 0x10000; w++) {
    const uint16_t word = static_cast<uint16_t>(w);
    Decoded& dec = sDecoded[w];
    const int op = GcDsp_DecodeMain(word);
    dec.size = static_cast<uint8_t>(GcDsp_Size(word));
    dec.fn = nullptr;
    if (op < 0) continue;
    const int ext = GcDsp_DecodeExt(word);
    const ExtKind kind = ext >= 0 ? ext_kind_for(extOps[ext].name) : K_NONE;
    dec.fn = op_unknown;
    dec.simple = 0;
    for (const auto& n : dspops::kNamed) {
      if (std::strcmp(n.name, ops[op].name) == 0 && n.byKind[kind] != nullptr) {
        dec.fn = n.byKind[kind];
      }
    }
    dec.simple = (dec.fn != op_unknown && is_simple_word(ops[op].name, word)) ? 1 : 0;
  }
}
void register_handlers() {
  static const bool made = (make_decoded(), true);
  (void)made;
}

DSP_NOINLINE void check_exceptions(GcDsp* d) {
  if (d->control & CTRL_INT) {
    if (d->rf.sr & SR_EIE) {
      d->pending |= 1 << 7;
      d->control &= ~CTRL_INT;
    }
  }
  for (int i = 7; i >= 1; i--) {
    if ((d->pending & (1 << i)) && ((d->rf.sr & SR_IE) || i == 7)) {
      push(d, 0, d->pc);
      push(d, 1, d->rf.sr);
      d->pc = static_cast<uint16_t>(2 * i);
      d->pending &= ~(1 << i);
      d->rf.sr &= i == 7 ? ~SR_EIE : ~SR_IE;
      return;
    }
  }
}

DSP_NOINLINE void rom_step(GcDsp* d) {
  auto it = d->romRoutines.find(d->pc);
  if (it == d->romRoutines.end()) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "the program called ROM address %04X, which the port doesn't implement", d->pc);
    log(d, buf);
    d->control |= CTRL_HALT;
    return;
  }
  if (it->second.first(d, it->second.second) == GCDSP_ROM_RETURN) {
    d->pc = pop(d, 0);
  }
}

DSP_INLINE void step(GcDsp* d) {
  if ((d->control & CTRL_INT) || d->pending != 0) {
    check_exceptions(d);
  }
  const uint16_t pc = d->pc;
  uint16_t opc;
  if (pc < 0x1000) {
    opc = d->iram[pc];
  } else {
    if (pc >= 0x8000 && !d->haveIrom) {
      rom_step(d);
      return;
    }
    opc = imem_read(d, pc);
  }
  d->pc = static_cast<uint16_t>(pc + 1);
  const Decoded& dec = sDecoded[opc];
  if (dec.fn == nullptr) {
    op_unknown(d, opc);
    return;
  }
  dec.fn(d, opc);
  const uint16_t p = d->pc;
  if (static_cast<uint16_t>(p - 1) == d->rf.st[2] && d->rf.st[2] != 0 && d->rf.st[3] != 0) {
    d->rf.st[3]--;
    if (d->rf.st[3] > 0) {
      d->pc = d->rf.st[0];
    } else {
      pop(d, 0);
      pop(d, 2);
      pop(d, 3);
    }
  }
}

#include "dsp_kernels.inl"

DSP_NOINLINE int run_body(GcDsp* d, int budget, bool idle) {
  struct Entry {
    Handler fn;
    uint16_t op;
    uint16_t next;
  };
  Entry e[32];
  const uint16_t start = d->pc, endWord = d->rf.st[2];
  if (start >= 0x1000) return 0;
  const uint16_t count = d->rf.st[3];
  int len = 0;
  for (uint16_t a = start;;) {
    if (len >= 32) return 0;
    const uint16_t op = d->iram[a];
    const Decoded& dc = sDecoded[op];
    if (!dc.simple) return 0;
    const unsigned last = static_cast<unsigned>(a) + dc.size - 1;
    if (last >= 0x1000) return 0;
    e[len++] = {dc.fn, op, static_cast<uint16_t>(a + 1)};
    if (last == endWord) break;
    if (last > endWord) return 0;
    a = static_cast<uint16_t>(a + dc.size);
  }
  int iters = budget / len;
  if (iters > count) iters = count;
  if (iters < 2) return 0;
  const uint32_t gen0 = d->iramGen;
  int used = 0, finished = 0;
  bool bailed = false;
  if (len == 1 && (e[0].op & 0xFF80) == 0x1B00) {
    const int dr = (e[0].op >> 5) & 3;
    const unsigned reg = e[0].op & 31;
    const unsigned at = d->rf.ar[dr];
    if (reg >= 4 && d->rf.wr[dr] == 0xFFFF && at + static_cast<unsigned>(iters) <= 0x1000) {
      const uint16_t v = read_reg(d, static_cast<int>(reg));
      std::fill(d->dram + at, d->dram + at + iters, v);
      d->rf.ar[dr] = static_cast<uint16_t>(at + iters);
      d->pc = static_cast<uint16_t>(start + 1);
      used = finished = iters;
      const uint16_t left = static_cast<uint16_t>(count - finished);
      if (left > 0) {
        d->rf.st[3] = left;
        d->pc = d->rf.st[0];
      } else {
        d->rf.st[3] = 0;
        pop(d, 0);
        pop(d, 2);
        pop(d, 3);
      }
      return used;
    }
  }
  for (int it = 0; it < iters && !bailed; it++) {
    int j = 0;
    for (; j < len; j++) {
      d->pc = e[j].next;
      e[j].fn(d, e[j].op);
      if (d->pending != 0 || (idle && d->waitingForCpu) || d->iramGen != gen0) {
        bailed = true;
        j++;
        break;
      }
    }
    used += j;
    if (j == len) finished++;
  }
  const uint16_t left = static_cast<uint16_t>(count - finished);
  if (used % len != 0) {
    d->rf.st[3] = left;
  } else if (left > 0) {
    d->rf.st[3] = left;
    d->pc = d->rf.st[0];
  } else {
    d->rf.st[3] = 0;
    pop(d, 0);
    pop(d, 2);
    pop(d, 3);
  }
  return used;
}

template <bool kIdle> DSP_INLINE int run_steps(GcDsp* d, int steps) {
  int n = 0;
  while (n < steps && !(d->control & CTRL_HALT) && (!kIdle || !d->waitingForCpu)) {
    if (d->rf.st[3] >= 2 && d->pc == d->rf.st[0] && d->rf.st[2] != 0 && d->pending == 0 && !(d->control & CTRL_INT)) {
      int used = d->native ? try_kernel(d, steps - n) : 0;
      if (used == 0) used = run_body(d, steps - n, kIdle);
      if (used != 0) {
        n += used;
        continue;
      }
    }
    step(d);
    n++;
  }
  return n;
}

bool native_default() {
  static const bool on = [] {
    const char* v = std::getenv("XD_DSP_NATIVE");
    return v == nullptr || std::strcmp(v, "0") != 0;
  }();
  return on;
}

void power_on(GcDsp* d) {
  std::memset(d->rf.ar, 0, sizeof(d->rf.ar));
  std::memset(d->rf.ix, 0, sizeof(d->rf.ix));
  for (auto& w : d->rf.wr) w = 0xFFFF;
  std::memset(d->rf.st, 0, sizeof(d->rf.st));
  std::memset(d->stack, 0, sizeof(d->stack));
  std::memset(d->stackPtr, 0, sizeof(d->stackPtr));
  d->ac[0] = d->ac[1] = 0;
  std::memset(d->rf.axl, 0, sizeof(d->rf.axl));
  std::memset(d->rf.axh, 0, sizeof(d->rf.axh));
  d->rf.config = 0;
  d->rf.sr = SR_IE | SR_EIE;
  d->rf.pl = d->rf.pm1 = d->rf.ph = d->rf.pm2 = 0;
  d->pc = 0;
  for (auto& w : d->iram) w = 0x0021;
  std::memset(d->dram, 0, sizeof(d->dram));
  std::memset(d->hw, 0, sizeof(d->hw));
  d->dspMail = d->cpuMail = 0;
  d->control = CTRL_INIT | CTRL_HALT;
  d->pending = 0;
  d->acsa = d->acea = d->acca = 0;
  d->accStopped = false;
  std::memset(d->portRomState, 0, sizeof(d->portRomState));
}

}

extern "C" {

GcDsp* GcDsp_Create(const GcDspHost* host) {
  register_handlers();
  auto* d = new GcDsp();
  if (host != nullptr) d->host = *host;
  d->native = native_default();
  power_on(d);
  return d;
}
void GcDsp_Destroy(GcDsp* dsp) { delete dsp; }
GcDsp* GcDsp_Clone(const GcDsp* dsp) { return new GcDsp(*dsp); }
namespace {
struct DspRaw {
  uint16_t iram[0x1000], dram[0x1000];
  GcDsp::RegFile rf;
  uint16_t stack[4][32];
  uint8_t stackPtr[4];
  int64_t ac[2];
  uint16_t pc;
  uint16_t hw[256];
  uint32_t dspMail, cpuMail;
  uint16_t control;
  uint8_t pending;
  uint32_t acsa, acea, acca;
  bool accStopped;
  uint32_t iramGen;
  uint32_t portRomState[16];
  bool waitingForCpu;
};
}
size_t GcDsp_StateSize(void) { return sizeof(DspRaw); }
void GcDsp_StateGet(const GcDsp* d, uint8_t* out) {
  DspRaw r;
  std::memset(&r, 0, sizeof r);
  std::memcpy(r.iram, d->iram, sizeof r.iram);
  std::memcpy(r.dram, d->dram, sizeof r.dram);
  r.rf = d->rf;
  std::memcpy(r.stack, d->stack, sizeof r.stack);
  std::memcpy(r.stackPtr, d->stackPtr, sizeof r.stackPtr);
  r.ac[0] = d->ac[0];
  r.ac[1] = d->ac[1];
  r.pc = d->pc;
  std::memcpy(r.hw, d->hw, sizeof r.hw);
  r.dspMail = d->dspMail;
  r.cpuMail = d->cpuMail;
  r.control = d->control;
  r.pending = d->pending;
  r.acsa = d->acsa;
  r.acea = d->acea;
  r.acca = d->acca;
  r.accStopped = d->accStopped;
  r.iramGen = d->iramGen;
  std::memcpy(r.portRomState, d->portRomState, sizeof r.portRomState);
  r.waitingForCpu = d->waitingForCpu;
  std::memcpy(out, &r, sizeof r);
}
bool GcDsp_StateSet(GcDsp* d, const uint8_t* in, size_t size) {
  if (size != sizeof(DspRaw)) return false;
  DspRaw r;
  std::memcpy(&r, in, sizeof r);
  std::memcpy(d->iram, r.iram, sizeof r.iram);
  std::memcpy(d->dram, r.dram, sizeof r.dram);
  d->rf = r.rf;
  std::memcpy(d->stack, r.stack, sizeof r.stack);
  std::memcpy(d->stackPtr, r.stackPtr, sizeof r.stackPtr);
  d->ac[0] = r.ac[0];
  d->ac[1] = r.ac[1];
  d->pc = r.pc;
  std::memcpy(d->hw, r.hw, sizeof r.hw);
  d->dspMail = r.dspMail;
  d->cpuMail = r.cpuMail;
  d->control = r.control;
  d->pending = r.pending;
  d->acsa = r.acsa;
  d->acea = r.acea;
  d->acca = r.acca;
  d->accStopped = r.accStopped;
  d->iramGen = r.iramGen + 1;
  std::memcpy(d->portRomState, r.portRomState, sizeof r.portRomState);
  d->waitingForCpu = r.waitingForCpu;
  for (auto& k : d->kcache) k = GcDsp::KCache{};
  return true;
}
void GcDsp_SetHost(GcDsp* dsp, const GcDspHost* host) { dsp->host = *host; }
void GcDsp_SetNative(GcDsp* dsp, bool on) { dsp->native = on; }
bool GcDsp_NativeOn(const GcDsp* dsp) { return dsp->native; }
int GcDsp_KernelCount(void) { return static_cast<int>(sizeof(kKernels) / sizeof(kKernels[0])); }
const char* GcDsp_KernelName(int index, uint64_t* hash, int* instructions) {
  if (index < 0 || index >= GcDsp_KernelCount()) return nullptr;
  *hash = kKernels[index].hash;
  *instructions = kKernels[index].instructions;
  return kKernels[index].name;
}
uint64_t GcDsp_LoopHash(const uint16_t* words, int count) { return loop_hash(words, count); }
uint64_t GcDsp_KernelUses(int index) { return index >= 0 && index < 16 ? gKernelUses[index].load() : 0; }
void GcDsp_LoadIrom(GcDsp* dsp, const uint16_t* words) {
  std::memcpy(dsp->irom, words, sizeof(dsp->irom));
  dsp->haveIrom = true;
}
void GcDsp_LoadCoef(GcDsp* dsp, const uint16_t* words) {
  std::memcpy(dsp->coef, words, sizeof(dsp->coef));
  dsp->haveCoef = true;
}
void GcDsp_SetRomRoutine(GcDsp* dsp, uint16_t address, GcDspRomRoutine routine, void* user) {
  dsp->romRoutines[address] = {routine, user};
}
int GcDsp_Run(GcDsp* dsp, int steps) {
  return run_steps<false>(dsp, steps);
}
void GcDsp_WriteControl(GcDsp* dsp, uint16_t value) {
  const bool wasInit = dsp->control & CTRL_INIT;
  if (value & CTRL_RESET) {
    dsp->pc = 0x8000;
    for (auto& w : dsp->rf.wr) w = 0xFFFF;
  }
  dsp->control = static_cast<uint16_t>((dsp->control & ~(CTRL_INT | CTRL_HALT | CTRL_INIT)) |
                                       (value & (CTRL_INT | CTRL_HALT | CTRL_INIT)));
  if (wasInit && !(value & CTRL_INIT)) {
    dsp->pc = 0;
  }
}
uint16_t GcDsp_ReadControl(const GcDsp* dsp) { return dsp->control; }
void GcDsp_CpuSendMail(GcDsp* dsp, uint32_t mail) { dsp->cpuMail = mail | 0x80000000u; }
uint32_t GcDsp_CpuMailToDsp(const GcDsp* dsp) { return dsp->cpuMail; }
uint32_t GcDsp_CpuPeekMail(const GcDsp* dsp) { return dsp->dspMail; }
uint32_t GcDsp_CpuTakeMail(GcDsp* dsp) {
  const uint32_t m = dsp->dspMail;
  dsp->dspMail &= 0x7FFFFFFF;
  return m;
}
bool GcDsp_IsHalted(const GcDsp* dsp) { return dsp->control & CTRL_HALT; }
uint16_t GcDsp_ReadReg(GcDsp* dsp, int reg) { return read_reg(dsp, reg); }
void GcDsp_WriteReg(GcDsp* dsp, int reg, uint16_t value) { write_reg(dsp, reg, value); }
uint16_t GcDsp_ReadDmem(GcDsp* dsp, uint16_t address) { return dmem_read(dsp, address); }
void GcDsp_WriteDmem(GcDsp* dsp, uint16_t address, uint16_t value) { dmem_write(dsp, address, value); }
uint16_t GcDsp_Pc(const GcDsp* dsp) { return dsp->pc; }
void GcDsp_SetPc(GcDsp* dsp, uint16_t pc) { dsp->pc = pc; }
int64_t GcDsp_Acc(const GcDsp* dsp, int n) { return dsp->ac[n & 1]; }
void GcDsp_SetAcc(GcDsp* dsp, int n, int64_t value) { dsp->ac[n & 1] = w40(value); }
uint16_t GcDsp_Sr(const GcDsp* dsp) { return dsp->rf.sr; }
uint16_t* GcDsp_Iram(GcDsp* dsp) { return dsp->iram; }
uint16_t* GcDsp_Dram(GcDsp* dsp) { return dsp->dram; }
uint32_t* GcDsp_PortRomState(GcDsp* dsp) { return dsp->portRomState; }
int GcDsp_RunUntilIdle(GcDsp* dsp, int maxSteps) {
  dsp->waitingForCpu = false;
  return run_steps<true>(dsp, maxSteps);
}
void GcDsp_Log(GcDsp* dsp, const char* message) { log(dsp, message); }
size_t GcDsp_SaveState(const GcDsp* d, uint8_t* out, size_t size, bool memories) {
  size_t n = 0;
  auto put = [&](const void* p, size_t bytes) {
    if (out != nullptr && n + bytes <= size) std::memcpy(out + n, p, bytes);
    n += bytes;
  };
  put(d->rf.ar, sizeof(d->rf.ar));
  put(d->rf.ix, sizeof(d->rf.ix));
  put(d->rf.wr, sizeof(d->rf.wr));
  put(d->rf.st, sizeof(d->rf.st));
  put(d->stack, sizeof(d->stack));
  put(d->stackPtr, sizeof(d->stackPtr));
  put(d->ac, sizeof(d->ac));
  put(d->rf.axl, sizeof(d->rf.axl));
  put(d->rf.axh, sizeof(d->rf.axh));
  const uint16_t words[] = {d->rf.config, d->rf.sr, d->rf.pl, d->rf.pm1, d->rf.ph, d->rf.pm2, d->pc, d->control};
  put(words, sizeof(words));
  put(d->hw, sizeof(d->hw));
  const uint32_t longs[] = {d->dspMail, d->cpuMail, d->acsa, d->acea, d->acca};
  put(longs, sizeof(longs));
  const uint8_t bytes[] = {d->pending, static_cast<uint8_t>(d->accStopped), static_cast<uint8_t>(d->waitingForCpu),
                           0};
  put(bytes, sizeof(bytes));
  put(d->portRomState, sizeof(d->portRomState));
  if (memories) {
    put(d->iram, sizeof(d->iram));
    put(d->dram, sizeof(d->dram));
  }
  return n;
}

}
