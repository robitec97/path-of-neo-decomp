// SUString.h - SUString, a heap string of one pointer (Z:\M3\Code\SU\SUString.cpp,
// 0x00117479-0x001177CD).
//
// The class name is a hypothesis taken from the file name; method names are
// descriptive (CString-like). The buffer is always allocated: the default
// constructor allocates an empty string. Lengths are signed ints.
#pragma once
#include <pon/pon.h>

#include "SU/DkString.h"

void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

class SUString {
public:
    SUString();                                  // 0x00117671
    SUString(const SUString& other);             // 0x00117682
    SUString(const char* s);                     // 0x001176B5
    // Inline (callers such as CompareNoCase delete the buffer themselves); the
    // out-of-line copy is 0x00117479.
    inline __attribute__((used)) ~SUString() { operator delete(m_str); }

    void Alloc(int length);                      // 0x00117482: new buffer of length + 1, terminated at length
    void Resize(int length);                     // 0x001174B8: keeps the old contents (truncated)
    void Set(int length, const char* s);         // 0x00117505
    void Format(const char* format, ...);        // 0x0011752D
    SUString& operator=(const char* s);          // 0x0011758E
    char GetAt(int index);                       // 0x001175AD
    int GetLength();                             // 0x001175C5
    int GetLengthW();                            // 0x001175CE: length in 16-bit characters
    bool IsEmpty();                              // 0x001175DE
    int Compare(const SUString& other);          // 0x001175EC
    int Compare(const char* s);                  // 0x001175FE
    void MakeLower();                            // 0x0011760E
    void Empty();                                // 0x0011763E
    u16* GetBufferW(int length);                 // 0x0011764F: room for length 16-bit characters
    char* GetBuffer(int length);                 // 0x001176E6
    SUString& operator=(const SUString& other);  // 0x00117708
    int CompareNoCase(const char* a, const char* b);   // 0x0011772B (does not use `this`)
    int CompareNoCase(const char* s);            // 0x001177C0
    // Case-insensitive order of std::strings (the suDataSetManager map's key
    // order, through 0x00114857). Static member or free function: unknown.
    static int CompareNoCase(const DkString& a, const DkString& b);   // 0x00117792

    char* m_str;
};
PON_SIZE(SUString, 4);
