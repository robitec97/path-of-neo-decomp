// string.c - LIBCMT's memory and string functions.
//
// Results follow the original code where callers can see them: LIBCMT's
// strcmp, strncmp, memcmp and _stricmp (the ASCII version: the "C" locale)
// return -1, 0 or 1 (unsigned byte order), not a difference. memcpy is
// LIBCMT's memcpy, which is memmove (overlap-safe); both become wasm's
// memory.copy (bulk memory), memset memory.fill.
#include "pon_libc.h"

void* PON_NAME(memset)(void* dst, int c, size_t n) {
    __builtin_memset(dst, c, n);
    return dst;
}

void* PON_NAME(memcpy)(void* dst, const void* src, size_t n) {
    __builtin_memmove(dst, src, n);
    return dst;
}

void* PON_NAME(memmove)(void* dst, const void* src, size_t n) {
    __builtin_memmove(dst, src, n);
    return dst;
}

int PON_NAME(memcmp)(const void* a, const void* b, size_t n) {
    const u8* p = a;
    const u8* q = b;
    for (; n; n--, p++, q++)
        if (*p != *q) return *p < *q ? -1 : 1;
    return 0;
}

void* PON_NAME(memchr)(const void* s, int c, size_t n) {
    const u8* p = s;
    for (; n; n--, p++)
        if (*p == (u8)c) return (void*)p;
    return NULL;
}

size_t PON_NAME(strlen)(const char* s) {
    const char* p = s;
    while (*p) p++;
    return (size_t)(p - s);
}

size_t PON_NAME(wcslen)(const wchar16* s) {
    const wchar16* p = s;
    while (*p) p++;
    return (size_t)(p - s);
}

char* PON_NAME(strcpy)(char* dst, const char* src) {
    char* d = dst;
    while ((*d++ = *src++) != 0) {
    }
    return dst;
}

char* PON_NAME(strncpy)(char* dst, const char* src, size_t n) {
    char* d = dst;
    while (n && (*d++ = *src++) != 0) n--;
    if (n)
        while (--n) *d++ = 0;
    return dst;
}

char* PON_NAME(strcat)(char* dst, const char* src) {
    char* d = dst;
    while (*d) d++;
    while ((*d++ = *src++) != 0) {
    }
    return dst;
}

int PON_NAME(strcmp)(const char* a, const char* b) {
    const u8* p = (const u8*)a;
    const u8* q = (const u8*)b;
    for (;; p++, q++) {
        if (*p != *q) return *p < *q ? -1 : 1;
        if (!*p) return 0;
    }
}

int PON_NAME(strncmp)(const char* a, const char* b, size_t n) {
    const u8* p = (const u8*)a;
    const u8* q = (const u8*)b;
    for (; n; n--, p++, q++) {
        if (*p != *q) return *p < *q ? -1 : 1;
        if (!*p) return 0;
    }
    return 0;
}

// ___ascii_stricmp (0x00200CD0): only 'A'-'Z' fold.
int PON_NAME(_stricmp)(const char* a, const char* b) {
    const u8* p = (const u8*)a;
    const u8* q = (const u8*)b;
    for (;; p++, q++) {
        u8 x = *p, y = *q;
        if (x == y) {
            if (!x) return 0;
            continue;
        }
        if (x >= 'A' && x <= 'Z') x += 0x20;
        if (y >= 'A' && y <= 'Z') y += 0x20;
        if (x != y) return x < y ? -1 : 1;
    }
}

char* PON_NAME(strchr)(const char* s, int c) {
    for (;; s++) {
        if (*s == (char)c) return (char*)s;
        if (!*s) return NULL;
    }
}

char* PON_NAME(strrchr)(const char* s, int c) {
    const char* hit = NULL;
    for (;; s++) {
        if (*s == (char)c) hit = s;
        if (!*s) return (char*)hit;
    }
}

char* PON_NAME(strstr)(const char* s, const char* sub) {
    if (!*sub) return (char*)s;
    for (; *s; s++) {
        const char* p = s;
        const char* q = sub;
        while (*p && *p == *q) p++, q++;
        if (!*q) return (char*)s;
    }
    return NULL;
}

// strtok keeps its position per thread (LIBCMT: _getptd()->_token).
char* PON_NAME(strtok)(char* string, const char* control) {
    u8 map[32];
    struct pon_ptd* ptd = host_ptd();
    for (int i = 0; i < 32; i++) map[i] = 0;
    const u8* ctrl = (const u8*)control;
    do {
        map[*ctrl >> 3] |= (u8)(1 << (*ctrl & 7));
    } while (*ctrl++);
    u8* str = string ? (u8*)string : (u8*)ptd->token;
    while ((map[*str >> 3] & (1 << (*str & 7))) && *str) str++;
    u8* start = str;
    for (; *str; str++) {
        if (map[*str >> 3] & (1 << (*str & 7))) {
            *str++ = 0;
            break;
        }
    }
    ptd->token = (char*)str;
    return start == str ? NULL : (char*)start;
}

// The game's own ASCII lower-casing (0x00211E30, next to zlib in the XBE): in place,
// returns the string.
char* PON_NAME(StrLowerAscii_00211E30)(char* s) {
    for (char* p = s; *p; p++)
        if (*p >= 'A' && *p <= 'Z') *p += 0x20;
    return s;
}
