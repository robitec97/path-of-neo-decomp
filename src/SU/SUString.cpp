// SUString.cpp - SUString (Z:\M3\Code\SU\SUString.cpp), 0x00117479-0x001177CD.
// The next function (0x001177CE) starts red-black tree code of another file.
// See SUString.h for what is known and what is hypothesis.
#include "SUString.h"

#include <pon/crt.h>

#define SUSTRING_FILE "Z:\\M3\\Code\\SU\\SUString.cpp"   // __FILE__ of the original

typedef __builtin_va_list va_list;

extern "C" {
int _vsnprintf(char* buffer, unsigned int count, const char* format, va_list args);   // 0x001FC257
char* strcpy(char* dst, const char* src);       // 0x001FA1D0 (config/symbols.d/SUString.tsv)
int tolower(int c);                             // 0x001FB397 (config/symbols.d/SUString.tsv)
char* strncpy(char* dst, const char* src, unsigned int count);   // 0x001FA350
int _stricmp(const char* a, const char* b);     // 0x001FC68A
}

// Tracked allocation (SXAlloc.cpp, 0x00046D5B); the buffers are plain
// `new char[]` of the original, which MSVC 7.1 sent to this operator.
void* operator new(unsigned int size, const char* file, int line) throw();

// ---- test fixtures --------------------------------------------------------------
// "str": `this` holds a string at 0x4E000000 ("", "a", "abc", "Hello", "HELLOWORLD", "abcdefgh", "HE\xE9\xC9...").
// PON_FIXTURE str: poke=0x4F000100:0x4E000000 poke=0x4E000000:{0|0x61|0x00636261|0x6C6C6548|0x4C4C4548|0x64636261|0xC9E94548}
// PON_FIXTURE str: poke=0x4E000004:{0x0000006F|0x4C524F57|0x68676665} poke=0x4E000008:{0|0x00000044}

// ---- allocation -------------------------------------------------------------------
// PON_TEST: conv=thiscall args={0|1|5|0x40} ret=void poke=0x4F000100:{0|0x4E000000}
// PON_TEST: stub=0x00046D5B:{0x4C000000|0x4C001000}
PON_FUNC(0x00117482) void SUString::Alloc(int length) {
    if (m_str)
        operator delete(m_str);
    m_str = (char*)operator new(length + 1, SUSTRING_FILE, 0xAD);
    m_str[length] = 0;
}

// PON_TEST: conv=thiscall args={0|2|5|10} ret=void seeds=128 use=str stub=0x00046D5B:{0x4C000000|0x4C001000}
PON_FUNC(0x001174B8) void SUString::Resize(int length) {
    char* old = m_str;
    m_str = (char*)operator new(length + 1, SUSTRING_FILE, 0xB7);
    int n = strlen(old);
    if (length < n)
        n = length;
    memcpy(m_str, old, n + 1);
    operator delete(old);
    m_str[length] = 0;
}

// PON_TEST: conv=thiscall args={0|3|8},ptr ret=void poke=0x4F000100:0x4E000000
PON_FUNC(0x00117505) void SUString::Set(int length, const char* s) {
    Alloc(length);
    memcpy(m_str, s, length);
    m_str[length] = 0;
}

// Formats into a buffer that grows by 100 bytes until _vsnprintf fits.
// PON_TEST: args=ptr,str:%d|%s-%d,int,int ret=void seeds=128
// PON_TEST: stub=0x001FC257:{-1|-1|2|0} stub=0x00046D5B:{0x4C000000|0x4C001000}
PON_FUNC(0x0011752D) void SUString::Format(const char* format, ...) {
    va_list args;
    __builtin_va_start(args, format);
    char* buffer = NULL;
    int size = 0;
    do {
        operator delete(buffer);
        size += 100;
        buffer = (char*)operator new(size, SUSTRING_FILE, 0x141);
    } while (_vsnprintf(buffer, size, format, args) < 0);
    Alloc(strlen(buffer));
    strcpy(m_str, buffer);
    operator delete(buffer);
    __builtin_va_end(args);
}

// PON_TEST: conv=thiscall args=str:abc|Hello ret=ptr
PON_FUNC(0x0011758E) SUString& SUString::operator=(const char* s) {
    Set(strlen(s), s);
    return *this;
}

// ---- queries ------------------------------------------------------------------------
// The length is computed and dropped (an assertion compiled out of this build).
// PON_TEST: conv=thiscall args={0|1|3} ret=bool use=str
PON_FUNC(0x001175AD) char SUString::GetAt(int index) {
    strlen(m_str);
    return m_str[index];
}

// PON_TEST: conv=thiscall ret=int use=str
PON_FUNC(0x001175C5) int SUString::GetLength() {
    return strlen(m_str);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x4E000000 poke=0x4E000000:{0x00420041|0x00000041|0}
// PON_TEST: poke=0x4E000004:{0x00440043|0} poke=0x4E000008:0
PON_FUNC(0x001175CE) int SUString::GetLengthW() {
    int n = 0;
    for (const u16* p = (const u16*)m_str; *p != 0; p++)
        n++;
    return n;
}

// PON_TEST: conv=thiscall ret=bool use=str
PON_FUNC(0x001175DE) bool SUString::IsEmpty() {
    return (int)strlen(m_str) <= 0;
}

// PON_TEST: conv=thiscall args=ptr ret=int use=str poke=0x40000100:0x4D000000
// PON_TEST: poke=0x4D000000:{0x00636261|0x6C6C6548|0} poke=0x4D000004:{0|0x0000006F}
PON_FUNC(0x001175EC) int SUString::Compare(const SUString& other) {
    return strcmp(m_str, other.m_str);
}

// PON_TEST: conv=thiscall args=str:abc|Hello|a ret=int use=str
PON_FUNC(0x001175FE) int SUString::Compare(const char* s) {
    return strcmp(m_str, s);
}

// ---- modification ---------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void use=str
PON_FUNC(0x0011760E) void SUString::MakeLower() {
    int n = strlen(m_str);
    for (int i = 0; i < n; i++)
        m_str[i] = tolower(m_str[i]);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x4E000000
PON_FUNC(0x0011763E) void SUString::Empty() {
    Alloc(1);
    m_str[0] = 0;
}

// PON_TEST: conv=thiscall args={0|1|3|8} ret=ptr poke=0x4F000100:0x4E000000 stub=0x001175CE:{0|2|5}
PON_FUNC(0x0011764F) u16* SUString::GetBufferW(int length) {
    if (length > GetLengthW())
        Resize(length * 2 + 1);
    return (u16*)m_str;
}

// ---- construction ---------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00117671) SUString::SUString() {
    m_str = NULL;
    Alloc(0);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000100:0x4D000000
// PON_TEST: poke=0x4D000000:{0x00636261|0x6C6C6548|0} poke=0x4D000004:{0|0x0000006F}
PON_FUNC(0x00117682) SUString::SUString(const SUString& other) {
    m_str = NULL;
    int length = strlen(other.m_str);
    Alloc(length);
    strncpy(m_str, other.m_str, length);
}

// PON_TEST: conv=thiscall args=str:abc|Hello|x ret=ptr
PON_FUNC(0x001176B5) SUString::SUString(const char* s) {
    m_str = NULL;
    int length = strlen(s);
    Alloc(length);
    strncpy(m_str, s, length);
}

// PON_TEST: conv=thiscall args={0|2|5|9} ret=ptr use=str
PON_FUNC(0x001176E6) char* SUString::GetBuffer(int length) {
    if (length > (int)strlen(m_str))
        Resize(length);
    return m_str;
}

// PON_TEST: conv=thiscall args={0x40000100|0x4F000100} ret=ptr use=str poke=0x40000100:{0x4D000000|0x4E000000}
// PON_TEST: poke=0x4D000000:{0x00636261|0x6C6C6548|0}
PON_FUNC(0x00117708) SUString& SUString::operator=(const SUString& other) {
    if (m_str != other.m_str)
        Set(strlen(other.m_str), other.m_str);
    return *this;
}

// ---- case-insensitive comparison --------------------------------------------------------
// Lower-cased copies of both strings, strcmp, then both buffers deleted (~sb,
// ~sa inline). `this` is not used; the original builds sb in a's argument slot.
// (Added by the leftovers pass: the constructors, Alloc and MakeLower run with
// shallow= so the locals hold real buffers; operator new returns 0x4C000000 or
// 0x4C001000 per call, tolower runs for real.)
// PON_TEST: conv=thiscall args=str:abc|Hello|HELLO|x|,str:ABC|hello|abd|X|zz| ret=int seeds=128
// PON_TEST: shallow=0x001176B5 shallow=0x00117482 shallow=0x0011760E execute=0x001FB397
// PON_TEST: stub=0x00046D5B:{0x4C000000|0x4C001000}
PON_FUNC(0x0011772B) int SUString::CompareNoCase(const char* a, const char* b) {
    SUString sa(a);
    SUString sb(b);
    sa.MakeLower();
    sb.MakeLower();
    return strcmp(sa.m_str, sb.m_str);
}

// PON_TEST: conv=thiscall args=str:abc ret=int use=str
PON_FUNC(0x001177C0) int SUString::CompareNoCase(const char* s) {
    return CompareNoCase(m_str, s);
}

// PON_TEST: args=ptr,ptr ret=int
// PON_TEST: poke=0x40000118:{15|16} poke=0x40000104:{0x00636261|0x4D000000} poke=0x40000108:0
// PON_TEST: poke=0x40100118:{15|16} poke=0x40100104:{0x00434241|0x4D000000|0x00646261} poke=0x40100108:0
// PON_TEST: poke=0x4D000000:{0x6C6C6548|0x00636261} poke=0x4D000004:0
PON_FUNC(0x00117792) int SUString::CompareNoCase(const DkString& a, const DkString& b) {
    return _stricmp(a.c_str(), b.c_str());
}
