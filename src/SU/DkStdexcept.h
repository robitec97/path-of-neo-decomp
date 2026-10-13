// DkStdexcept.h - the C++ library exception classes thrown by the VC7.1
// Dinkumware containers of SU_DataSet.cpp (logic_error, length_error,
// out_of_range), mirrored with their exact layout. Names and namespaces are the
// original ones (RTTI: .?AVexception@@, .?AVlogic_error@std@@, ...), so the
// vftables resolve to the original ones (0x002A0280, 0x002A02D0, 0x002A02DC).
//
// Their members were instantiated in SU_DataSet.cpp (0x00115EC8-0x001166B9);
// the base class `exception` belongs to the C runtime (LIBCMT).
//
// The reconstruction is built without C++ exceptions: `throw x` is written as
// building the object in the thrower's frame and calling _CxxThrowException
// with the type's throw information, which is what MSVC emits.
#pragma once
#include <pon/pon.h>

#include "SU/DkString.h"

// ---- exception (C runtime), 0x0C bytes ------------------------------------------------
class exception {
public:
    exception();                          // 0x001FC0D6
    exception(const exception& other);    // 0x001FC0E7
    virtual ~exception();                 // 0x001FC136
    virtual const char* what() const;     // 0x001FC14C (slot 1)

    const char* m_what;                   // 0x04
    int m_doFree;                         // 0x08
};
PON_SIZE(exception, 0x0C);

namespace std {

// ---- logic_error, 0x28 bytes ------------------------------------------------------------
class logic_error : public exception {
public:
    explicit logic_error(const DkString& message);   // 0x0011611C
    logic_error(const logic_error& other);           // 0x00116208 (throw-info copy constructor)
    virtual ~logic_error();                          // 0x00115EC8; deleting destructor 0x00115EF3
    virtual const char* what() const;                // 0x00115EE5

    DkString m_str;                                  // 0x0C: the message
};
PON_SIZE(logic_error, 0x28);
PON_OFFSET(logic_error, m_str, 0x0C);

// ---- length_error ---------------------------------------------------------------------------
class length_error : public logic_error {
public:
    explicit length_error(const DkString& message) : logic_error(message) {}
    length_error(const length_error& other);         // 0x0011624B
    virtual ~length_error();                         // 0x00116174; deleting destructor 0x00116158
};

// ---- out_of_range ---------------------------------------------------------------------------
class out_of_range : public logic_error {
public:
    explicit out_of_range(const DkString& message) : logic_error(message) {}
    out_of_range(const out_of_range& other);         // 0x001166B9
    virtual ~out_of_range();                         // 0x0011619B; deleting destructor 0x0011617F
};

}  // namespace std

// ---- throwing ---------------------------------------------------------------------------------
struct DkThrowInfo;   // MSVC _ThrowInfo (opaque here)
extern "C" void __stdcall _CxxThrowException(void* object, const DkThrowInfo* info);   // 0x001FC09D
extern const DkThrowInfo g_throwInfo_length_error;     // 0x002C61B4
extern const DkThrowInfo g_throwInfo_out_of_range;     // 0x002C62E0
