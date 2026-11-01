// hkString.cpp - Havok library (hkbase): string and memory helpers
// (0x00185130-0x00185309). The class name "hkString" is one of hkClass's type
// names (.rdata 0x002B0924); the method names are hypotheses. Several are
// thunks to the C runtime.
#include "havok/hkbase/hkbase.h"

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// PON_TEST: args=ptr,int,str:a%db,ptr ret=int
PON_FUNC(0x00185130) int hkString::vsnprintf(char* buf, int n, const char* fmt, hk_va_list ap) {
    return _vsnprintf(buf, n, fmt, ap);
}

// PON_TEST: args=ptr,int,str:%d-%d,int,int ret=int
PON_FUNC(0x00185140) int hkString::snprintf(char* buf, int n, const char* fmt, ...) {
    hk_va_list ap;
    hk_va_start(ap, fmt);
    int r = _vsnprintf(buf, n, fmt, ap);
    hk_va_end(ap);
    return r;
}

// PON_TEST: args=ptr,str:%d-%d,int,int ret=int
PON_FUNC(0x00185160) int hkString::sprintf(char* buf, const char* fmt, ...) {
    hk_va_list ap;
    hk_va_start(ap, fmt);
    int r = vsprintf(buf, fmt, ap);
    hk_va_end(ap);
    return r;
}

static inline int hkString_toLower(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + 0x20) : c;
}

// Case-insensitive comparison: -1, 0 or 1 (characters compared as signed).
// PON_TEST: args=str:Havok|havok|HAVOK2|hav||Zeta|[q],str:Havok|havok|HAVOK2|hav||ab|{Q}
// PON_TEST: ret=int
PON_FUNC(0x00185180) int hkString::strCasecmp(const char* a, const char* b) {
    for (int i = 0;; i++) {
        if (a[i] == 0 && b[i] == 0)
            return 0;
        if (hkString_toLower(a[i]) < hkString_toLower(b[i]))
            return -1;
        if (hkString_toLower(a[i]) > hkString_toLower(b[i]))
            return 1;
    }
}

// PON_TEST: args=ptr,str:abcdef,{0|1|3|16} ret=void
PON_FUNC(0x00185200) void hkString::strNcpy(char* dst, const char* src, int n) {
    if (n)
        strncpy(dst, src, n);
}

// PON_TEST: args=str:|a|Havok physics ret=int
PON_FUNC(0x00185220) int hkString::strLen(const char* s) {
    const char* p = s;
    while (*p++)
        ;
    return p - s - 1;
}

// PON_TEST: args=str:a/b/c|abc|,{47|99|0} ret=ptr
PON_FUNC(0x00185240) char* hkString::strRchr(const char* s, int c) {
    return strrchr(s, c);
}

// Copies n bytes: whole dwords first, then the rest (rep movsd / movsb).
// PON_TEST: args=ptr,ptr,{0|1|3|4|7|8|33} ret=void
PON_FUNC(0x00185250) void hkString::memCpy(void* dst, const void* src, int n) {
    u32* d = (u32*)dst;
    const u32* s = (const u32*)src;
    for (u32 i = (u32)n >> 2; i != 0; i--)
        *d++ = *s++;
    u8* db = (u8*)d;
    const u8* sb = (const u8*)s;
    for (u32 i = n & 3; i != 0; i--)
        *db++ = *sb++;
}

// PON_TEST: args=ptr,ptr,{0|1|3|4|33} ret=void
PON_FUNC(0x00185270) void hkString::memMove(void* dst, const void* src, int n) {
    memmove(dst, src, n);
}

// Fills n bytes with the low byte of c: whole dwords first, then the rest.
// PON_TEST: args=ptr,{0|0x41|0x1FF|-1},{0|1|3|4|7|8|33} ret=void
PON_FUNC(0x00185280) void hkString::memSet(void* dst, int c, int n) {
    u32 b = (u8)c;
    u32 w = b | b << 8;
    w = w << 16 | w;
    u32* d = (u32*)dst;
    for (u32 i = (u32)n >> 2; i != 0; i--)
        *d++ = w;
    u8* db = (u8*)d;
    for (u32 i = n & 3; i != 0; i--)
        *db++ = (u8)b;
}

// A copy in memory from the manager's slot 0 (memory class 0x11).
// PON_TEST: args=str:|a|Havok physics ret=ptr use=mem stub=0x00182E00:{0x4C000000}
PON_FUNC(0x001852B0) char* hkString::strDup(const char* s) {
    const char* e = s;
    while (*e++)
        ;
    int n = e - s;
    char* p = (char*)g_hkMemory_0037B1A0->allocate(n, HK_MEMCLASS_STRING);
    char* d = p;
    while ((*d++ = *s++) != 0)
        ;
    return p;
}

// The shared representation of a reference-counted string: a 12-byte header
// in front of the characters (length at +4, reference count at +8; callers
// free it when the count goes negative). One block of memory class 0x11.
// Names are hypotheses (the caller is in hkdynamics, 0x001BF6A3).
struct hkStringRep {
    u32 m_00;
    s32 m_length;     // 0x04
    s32 m_refCount;   // 0x08
    void destroy();   // 0x001852F0
};

// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F000104:{0|5|0x100}
PON_FUNC(0x001852F0) void hkStringRep::destroy() {
    g_hkMemory_0037B1A0->deallocateChunk(this, m_length + 0xD, HK_MEMCLASS_STRING);
}
