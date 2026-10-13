// DkString.h - std::string as instantiated by the original (VC7.1 Dinkumware
// basic_string<char>), mirrored with its exact layout because the
// reconstruction has no STL. The out-of-line members of this instance that the
// linker kept in SU_DataSet.cpp (0x00114CD1, 0x00115CBD-0x001161A6) are
// reconstructed there; _Eos and _Tidy (0x0001B3D9, 0x0001B51B) live in an
// earlier file. See SU_DataSet.h for the conventions.
#pragma once
#include <pon/pon.h>

// ---- std::string (basic_string<char>, VC7.1), 0x1C bytes -----------------------
struct DkString {
    enum { BUF_SIZE = 16 };      // short strings live in m_bx.buf (m_res < BUF_SIZE)
    enum { ALLOC_MASK = 15 };    // capacities are rounded up to ALLOC_MASK
    static const u32 npos = ~0u;

    u8 m_alval;                  // 0x00: allocator (empty)
    union {
        char buf[16];            // short strings (m_res < 16)
        char* ptr;
    } m_bx;                      // 0x04
    u32 m_size;                  // 0x14
    u32 m_res;                   // 0x18: capacity

    DkString();                             // 0x0001B5A6 (another file): empty string
    DkString(const char* s);                // 0x001161A6
    DkString(const DkString& other);        // 0x001160BE
    ~DkString() { _Tidy(true, 0); }
    // Members instantiated in SG\Shaders\SG_ShaderManager_Xbox.cpp (0x00172BFB-0x00172DEF)
    // and in an earlier file (0x0016CBCC).
    DkString& append(const DkString& right, u32 pos, u32 count);   // 0x0016CBCC (another file)
    DkString& append(const char* s, u32 count);                    // 0x00172D5F
    DkString& append(const char* s);                               // 0x00172DEF
    int compare(u32 pos, u32 count, const char* s, u32 sCount) const;   // 0x00172BFB
    int compare(const DkString& right) const;                      // 0x00172D1A
    u32 find(const char* s, u32 pos, u32 count) const;             // 0x00172C7F
    u32 find(const char* s, u32 pos) const;                        // 0x00172D3E
    DkString& erase(u32 pos, u32 count);                           // 0x00115CBD
    DkString& assign(const DkString& right, u32 pos, u32 count);   // 0x00115F6E
    DkString& assign(const char* s, u32 count);                    // 0x0011601D
    DkString& assign(const char* s);                               // 0x001160E4
    void _Copy(u32 newSize, u32 oldLength);  // 0x00115D29: reallocates (catch handlers not reconstructed)
    bool _Grow(u32 newSize, bool trim);      // 0x00115E4E
    bool _Inside(const char* p);             // 0x00114CD1: p points into the current contents
    void _Eos(u32 newSize);                  // 0x0001B3D9 (another file): sets the size and terminates
    void _Tidy(bool built, u32 newSize);     // 0x0001B51B (another file)
    void _Xlen() const;                      // 0x001F9154 (LIBCPMT): throws length_error
    void _Xran() const;                      // 0x001F9114 (LIBCPMT): throws out_of_range
    static u32 max_size() { return 0xFFFFFFFE; }   // (size_t)-1 - 1, as compared by _Grow/_Copy
    char* _Myptr() { return BUF_SIZE <= m_res ? m_bx.ptr : m_bx.buf; }
    const char* c_str() const { return 16 <= m_res ? m_bx.ptr : m_bx.buf; }
};
PON_SIZE(DkString, 0x1C);
PON_OFFSET(DkString, m_size, 0x14);
PON_OFFSET(DkString, m_res, 0x18);
