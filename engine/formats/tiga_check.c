#include "gs_formats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static int fail(char* why, size_t whySize, const char* text, unsigned a) {
  if (why != NULL && whySize > 0) snprintf(why, whySize, text, a);
  return 0;
}

int Tiga_Validate(const uint8_t* data, size_t size, char* why, size_t whySize) {
  static const char* const kTags[8] = {"FTBL", "HEAD", "CODE", "GVAR", "STRG", "VECT", "GIRI", "ARRY"};
  const uint8_t* at[8] = {0};
  uint32_t len[8] = {0}, count[8] = {0}, u14[8] = {0};
  if (size < 16 || memcmp(data, "TCOD", 4) != 0) return fail(why, whySize, "it does not start with a TCOD chunk%.0u", 0);
  if (be32(data + 4) != size) {
    return fail(why, whySize, "the TCOD size field says %u bytes, the file has a different length", be32(data + 4));
  }
  size_t p = 16;
  while (p < size) {
    if (size - p < 0x20) return fail(why, whySize, "a sub-chunk header at byte %u runs past the end", (unsigned)p);
    const uint32_t sz = be32(data + p + 4);
    if (sz < 0x20 || sz > size - p) return fail(why, whySize, "the sub-chunk at byte %u has a size that does not fit", (unsigned)p);
    for (int i = 0; i < 8; i++) {
      if (memcmp(data + p, kTags[i], 4) != 0) continue;
      if (at[i] != NULL) return fail(why, whySize, "the sub-chunk at byte %u is a second one with the same name", (unsigned)p);
      at[i] = data + p;
      len[i] = sz;
      count[i] = be32(data + p + 0x10);
      u14[i] = be32(data + p + 0x14);
    }
    p += sz;
  }
  for (int i = 0; i < 8; i++) {
    if (at[i] == NULL) {
      if (why != NULL && whySize > 0) snprintf(why, whySize, "the %s sub-chunk is missing", kTags[i]);
      return 0;
    }
  }
  enum { FTBL, HEAD, CODE, GVAR, STRG, VECT, GIRI, ARRY };
  const uint32_t room[8] = {len[0] - 0x20, len[1] - 0x20, len[2] - 0x20, len[3] - 0x20,
                            len[4] - 0x20, len[5] - 0x20, len[6] - 0x20, len[7] - 0x20};
  if (u14[CODE] > room[CODE] / 4 || count[CODE] > 0x10000) return fail(why, whySize, "CODE: %u instructions do not fit its size", u14[CODE]);
  if (count[HEAD] > room[HEAD] / 4) return fail(why, whySize, "HEAD: %u entries do not fit its size", count[HEAD]);
  if (count[GVAR] > room[GVAR] / 8) return fail(why, whySize, "GVAR: %u variables do not fit its size", count[GVAR]);
  if (count[VECT] > room[VECT] / 12) return fail(why, whySize, "VECT: %u vectors do not fit its size", count[VECT]);
  if (count[GIRI] > room[GIRI] / 8) return fail(why, whySize, "GIRI: %u people do not fit its size", count[GIRI]);
  if (count[FTBL] > room[FTBL] / 8) return fail(why, whySize, "FTBL: %u functions do not fit its size", count[FTBL]);
  {
    const uint8_t* s = at[STRG] + 0x20;
    uint32_t used = 0;
    for (uint32_t i = 0; i < count[STRG]; i++) {
      while (used < room[STRG] && s[used] != 0) used++;
      if (used >= room[STRG]) return fail(why, whySize, "STRG: string %u has no end inside the chunk", i);
      used++;
    }
  }
  for (uint32_t i = 0; i < count[FTBL]; i++) {
    const uint8_t* e = at[FTBL] + 0x20 + (size_t)i * 8;
    const uint32_t code = be32(e), name = be32(e + 4);
    if (code >= u14[CODE]) return fail(why, whySize, "FTBL: function %u starts outside the code", i);
    if (name < 0x20 || name >= len[FTBL]) return fail(why, whySize, "FTBL: the name of function %u is outside the chunk", i);
    const uint8_t* n = at[FTBL] + name;
    uint32_t k = name;
    while (k < len[FTBL] && n[k - name] != 0) k++;
    if (k >= len[FTBL]) return fail(why, whySize, "FTBL: the name of function %u has no end", i);
  }
  if (count[ARRY] > 0) {
    if ((uint64_t)count[ARRY] * 4 > room[ARRY]) return fail(why, whySize, "ARRY: %u arrays do not fit its size", count[ARRY]);
    for (uint32_t i = 0; i < count[ARRY]; i++) {
      const uint32_t o = be32(at[ARRY] + 0x20 + (size_t)i * 4);
      if (o < 0x10 || o - 0x10 > room[ARRY] || room[ARRY] - (o - 0x10) < 16) return fail(why, whySize, "ARRY: array %u starts outside the chunk", i);
      const uint32_t n = be32(at[ARRY] + 0x20 + (o - 0x10));
      if (n > (room[ARRY] - (o - 0x10) - 16) / 8) return fail(why, whySize, "ARRY: array %u has more elements than fit", i);
    }
  }
  return 1;
}

static uint32_t placeholder_hash(const char* name) {
  uint32_t h = 2166136261u;
  for (const unsigned char* c = (const unsigned char*)name; *c != 0; c++) {
    h ^= *c;
    h *= 16777619u;
  }
  return (h ^ (h >> 24)) & 0x00FFFFFFu;
}

uint32_t Tiga_FlagPlaceholder(const char* name) { return 0x7E000000u | placeholder_hash(name); }

uint32_t Tiga_FloorPlaceholder(const char* name) { return 0x7D000000u | placeholder_hash(name); }
uint32_t Tiga_BattlePlaceholder(const char* name) { return 0x7A000000u | placeholder_hash(name); }
uint32_t Tiga_ItemPlaceholder(const char* name) { return 0x79000000u | placeholder_hash(name); }
uint32_t Tiga_SpeciesPlaceholder(const char* name) { return 0x78000000u | placeholder_hash(name); }
uint32_t Tiga_SongPlaceholder(const char* name) { return 0x77000000u | placeholder_hash(name); }

size_t Tiga_ReplaceInts(uint8_t* data, size_t size, const uint32_t* from, const uint32_t* to, size_t n) {
  size_t code = 0, words = 0, found = 0;
  if (!Tiga_Validate(data, size, NULL, 0)) return 0;
  for (size_t p = 16; p < size;) {
    const uint32_t sz = be32(data + p + 4);
    if (memcmp(data + p, "CODE", 4) == 0) {
      code = p + 0x20;
      words = be32(data + p + 0x14);
      break;
    }
    p += sz;
  }
  for (size_t i = 0; code != 0 && i < words; i++) {
    const uint8_t* w = data + code + i * 4;
    if (w[0] == 2 && (w[1] == 0 || w[1] == 1 || w[1] == 2 || w[1] == 0x35)) {
      if (w[1] == 1 && w[2] == 0 && w[3] == 0 && i + 1 < words) {
        uint8_t* imm = data + code + (i + 1) * 4;
        const uint32_t v = be32(imm);
        for (size_t k = 0; k < n; k++) {
          if (v == from[k]) {
            imm[0] = (uint8_t)(to[k] >> 24), imm[1] = (uint8_t)(to[k] >> 16), imm[2] = (uint8_t)(to[k] >> 8), imm[3] = (uint8_t)to[k];
            found++;
            break;
          }
        }
      }
      i++;
    }
  }
  return found;
}

uint32_t Tiga_PersonPlaceholder(const char* name) { return 0x7B000000u | placeholder_hash(name); }

static const uint8_t* find_chunk(const uint8_t* data, size_t size, const char* tag, uint32_t* count, uint32_t* length) {
  for (size_t p = 16; p + 0x20 <= size;) {
    const uint32_t sz = be32(data + p + 4);
    if (sz < 0x20 || sz > size - p) return NULL;
    if (memcmp(data + p, tag, 4) == 0) {
      if (count != NULL) *count = be32(data + p + 0x10);
      if (length != NULL) *length = sz;
      return data + p;
    }
    p += sz;
  }
  return NULL;
}

int32_t Tiga_FindFunction(const uint8_t* data, size_t size, const char* name) {
  uint32_t count = 0, len = 0;
  if (!Tiga_Validate(data, size, NULL, 0)) return -1;
  const uint8_t* ftbl = find_chunk(data, size, "FTBL", &count, &len);
  if (ftbl == NULL) return -1;
  for (uint32_t i = 0; i < count; i++) {
    const uint8_t* e = ftbl + 0x20 + (size_t)i * 8;
    if (strcmp((const char*)(ftbl + be32(e + 4)), name) == 0) return (int32_t)i;
  }
  return -1;
}

size_t Tiga_RemapPeople(uint8_t* data, size_t size, int field, const uint32_t* from, const uint32_t* to, size_t n) {
  uint32_t count = 0, len = 0;
  size_t changed = 0;
  if (field < 0 || field > 1 || !Tiga_Validate(data, size, NULL, 0)) return 0;
  const uint8_t* giri = find_chunk(data, size, "GIRI", &count, &len);
  if (giri == NULL) return 0;
  for (uint32_t i = 0; i < count; i++) {
    uint8_t* w = (uint8_t*)giri + 0x20 + (size_t)i * 8 + (size_t)field * 4;
    const uint32_t v = be32(w);
    for (size_t k = 0; k < n; k++) {
      if (v == from[k]) {
        w[0] = (uint8_t)(to[k] >> 24), w[1] = (uint8_t)(to[k] >> 16), w[2] = (uint8_t)(to[k] >> 8), w[3] = (uint8_t)to[k];
        changed++;
        break;
      }
    }
  }
  return changed;
}

typedef struct {
  uint8_t* p;
  size_t n, cap;
} Buf;

static int buf_put(Buf* b, const void* d, size_t len) {
  if (b->n + len > b->cap) {
    size_t cap = b->cap == 0 ? 4096 : b->cap;
    while (cap < b->n + len) cap *= 2;
    uint8_t* q = (uint8_t*)realloc(b->p, cap);
    if (q == NULL) return 0;
    b->p = q, b->cap = cap;
  }
  if (len != 0) memcpy(b->p + b->n, d, len);
  b->n += len;
  return 1;
}
static int buf_be32(Buf* b, uint32_t v) {
  const uint8_t w[4] = {(uint8_t)(v >> 24), (uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v};
  return buf_put(b, w, 4);
}
static int put_chunk(Buf* out, const char* tag, const Buf* payload, uint32_t count, uint32_t u14, uint32_t id) {
  size_t padded = payload->n;
  while (padded % 16 != 0) padded++;
  if (!buf_put(out, tag, 4) || !buf_be32(out, (uint32_t)(0x20 + padded)) || !buf_be32(out, 0) || !buf_be32(out, 0) || !buf_be32(out, count) ||
      !buf_be32(out, u14) || !buf_be32(out, id) || !buf_be32(out, 0) || !buf_put(out, payload->p, payload->n)) {
    return 0;
  }
  for (size_t i = payload->n; i < padded; i++) {
    const uint8_t z = 0;
    if (!buf_put(out, &z, 1)) return 0;
  }
  return 1;
}

#define TALK_WORDS 12u
#define ZONE_WORDS 23u
static int code_words(Buf* code, const TigaLuaCall* c, uint32_t strOffset) {
  if (!buf_be32(code, c->kind == 0 ? 0x0D010000u : 0x0D000000u)) return 0;
  if (c->kind != 0 && (!buf_be32(code, 0x1103002Bu) || !buf_be32(code, 0x092B0012u) || !buf_be32(code, 0x06010000u))) return 0;
  const int32_t args[3] = {c->c, c->b, c->a};
  for (int i = 0; i < 3; i++) {
    if (!buf_be32(code, 0x02010000u) || !buf_be32(code, (uint32_t)args[i])) return 0;
  }
  if (!buf_be32(code, 0x02030000u | (strOffset & 0xFFFFu)) || !buf_be32(code, 0x09000100u) || !buf_be32(code, 0x06040000u)) return 0;
  if (c->kind != 0) {
    const uint32_t jnz = (uint32_t)(code->n / 4) + 4;
    if (!buf_be32(code, 0x03020000u) || !buf_be32(code, 0x02010000u) || !buf_be32(code, 0) || !buf_be32(code, 0x01310000u)) return 0;
    if (!buf_be32(code, 0x0A000000u | (jnz + 4)) || !buf_be32(code, 0x1103002Bu) || !buf_be32(code, 0x092B0013u) || !buf_be32(code, 0x06010000u)) return 0;
  }
  return buf_be32(code, c->kind == 0 ? 0x0E010000u : 0x0E000000u) && buf_be32(code, 0x08000000u);
}

uint8_t* Tiga_AppendLuaCalls(const uint8_t* data, size_t size, const TigaLuaCall* calls, size_t nCalls, const uint32_t* people, size_t nPeople,
                             size_t* outSize) {
  enum { FTBL, HEAD, CODE, STRG, GIRI, N };
  static const char* const kTags[N] = {"FTBL", "HEAD", "CODE", "STRG", "GIRI"};
  const uint8_t* at[N] = {0};
  uint32_t count[N] = {0}, u14[N] = {0}, id[N] = {0};
  if (outSize != NULL) *outSize = 0;
  if (!Tiga_Validate(data, size, NULL, 0)) return NULL;
  for (size_t p = 16; p < size; p += be32(data + p + 4)) {
    for (int i = 0; i < N; i++) {
      if (memcmp(data + p, kTags[i], 4) != 0) continue;
      at[i] = data + p, count[i] = be32(data + p + 0x10), u14[i] = be32(data + p + 0x14), id[i] = be32(data + p + 0x18);
    }
  }
  for (int i = 0; i < N; i++) {
    if (at[i] == NULL) return NULL;
  }
  Buf out = {0}, payload = {0};
  uint8_t* result = NULL;
  uint32_t used = 0;
  for (uint32_t i = 0; i < count[STRG]; i++) {
    while (at[STRG][0x20 + used] != 0) used++;
    used++;
  }
  uint32_t* strAt = (uint32_t*)calloc(nCalls + 1, sizeof(uint32_t));
  if (strAt == NULL) return NULL;
  size_t extra = 0;
  for (size_t i = 0; i < nCalls; i++) {
    strAt[i] = used + (uint32_t)extra;
    extra += strlen(calls[i].lua) + 1;
  }
  if (used + extra >= 0x10000u || !buf_put(&out, data, 16)) goto done;
  for (size_t p = 16; p < size;) {
    const uint32_t sz = be32(data + p + 4);
    const uint8_t* c = data + p;
    payload.n = 0;
    if (memcmp(c, "FTBL", 4) == 0) {
      const uint32_t namesAt = u14[FTBL];
      uint32_t namesEnd = namesAt;
      for (uint32_t i = 0; i < count[FTBL]; i++) {
        uint32_t k = be32(c + 0x20 + (size_t)i * 8 + 4);
        while (c[k] != 0) k++;
        if (k + 1 > namesEnd) namesEnd = k + 1;
      }
      const uint32_t shift = (uint32_t)(8 * nCalls);
      for (uint32_t i = 0; i < count[FTBL]; i++) {
        if (!buf_be32(&payload, be32(c + 0x20 + (size_t)i * 8)) || !buf_be32(&payload, be32(c + 0x20 + (size_t)i * 8 + 4) + shift)) goto done;
      }
      uint32_t code = u14[CODE], nameAt = namesEnd + shift;
      for (size_t i = 0; i < nCalls; i++) {
        if (!buf_be32(&payload, code) || !buf_be32(&payload, nameAt)) goto done;
        code += calls[i].kind == 0 ? TALK_WORDS : ZONE_WORDS;
        nameAt += (uint32_t)strlen(calls[i].name) + 1;
      }
      if (namesEnd > namesAt && !buf_put(&payload, c + namesAt, namesEnd - namesAt)) goto done;
      for (size_t i = 0; i < nCalls; i++) {
        if (!buf_put(&payload, calls[i].name, strlen(calls[i].name) + 1)) goto done;
      }
      if (!put_chunk(&out, "FTBL", &payload, count[FTBL] + (uint32_t)nCalls, 0x20 + 8 * (count[FTBL] + (uint32_t)nCalls), id[FTBL])) goto done;
    } else if (memcmp(c, "HEAD", 4) == 0) {
      uint32_t code = u14[CODE];
      for (uint32_t i = 0; i < count[HEAD]; i++) {
        if (!buf_be32(&payload, be32(c + 0x20 + (size_t)i * 4))) goto done;
      }
      for (size_t i = 0; i < nCalls; i++) {
        if (!buf_be32(&payload, code)) goto done;
        code += calls[i].kind == 0 ? TALK_WORDS : ZONE_WORDS;
      }
      if (!buf_be32(&payload, 0) || !put_chunk(&out, "HEAD", &payload, count[HEAD] + (uint32_t)nCalls, u14[HEAD], id[HEAD])) goto done;
    } else if (memcmp(c, "CODE", 4) == 0) {
      uint32_t words = u14[CODE];
      if (!buf_put(&payload, c + 0x20, (size_t)words * 4)) goto done;
      for (size_t i = 0; i < nCalls; i++) {
        const size_t before = payload.n;
        if (!code_words(&payload, &calls[i], strAt[i])) goto done;
        words += (uint32_t)((payload.n - before) / 4);
      }
      if (!put_chunk(&out, "CODE", &payload, count[CODE] + (uint32_t)nCalls, words, id[CODE])) goto done;
    } else if (memcmp(c, "STRG", 4) == 0) {
      if (!buf_put(&payload, c + 0x20, used)) goto done;
      for (size_t i = 0; i < nCalls; i++) {
        if (!buf_put(&payload, calls[i].lua, strlen(calls[i].lua) + 1)) goto done;
      }
      if (!put_chunk(&out, "STRG", &payload, count[STRG] + (uint32_t)nCalls, u14[STRG], id[STRG])) goto done;
    } else if (memcmp(c, "GIRI", 4) == 0) {
      if (!buf_put(&payload, c + 0x20, (size_t)count[GIRI] * 8)) goto done;
      for (size_t i = 0; i < nPeople * 2; i++) {
        if (!buf_be32(&payload, people[i])) goto done;
      }
      if (!put_chunk(&out, "GIRI", &payload, count[GIRI] + (uint32_t)nPeople, u14[GIRI], id[GIRI])) goto done;
    } else if (!buf_put(&out, c, sz)) {
      goto done;
    }
    p += sz;
  }
  out.p[4] = (uint8_t)(out.n >> 24), out.p[5] = (uint8_t)(out.n >> 16), out.p[6] = (uint8_t)(out.n >> 8), out.p[7] = (uint8_t)out.n;
  if (Tiga_Validate(out.p, out.n, NULL, 0)) {
    result = out.p;
    out.p = NULL;
    if (outSize != NULL) *outSize = out.n;
  }
done:
  free(strAt);
  free(out.p);
  free(payload.p);
  return result;
}

uint32_t Tiga_FunctionCount(const uint8_t* data, size_t size) {
  uint32_t count = 0;
  if (!Tiga_Validate(data, size, NULL, 0) || find_chunk(data, size, "FTBL", &count, NULL) == NULL) return 0;
  return count;
}
