// hkError.cpp - Havok library (hkbase): .\error\hkError.cpp (__FILE__ string
// at 0x002B0448), one function at 0x00182D00: reports a fatal error text
// through the error handler singleton (slot 2) as an "Error" with id
// 0x2636FE25 from line 27. Called with constant texts from library code at
// 0x0020CEFE-0x0020D031 (cdecl). Name hypothesis.
#include "havok/hkbase/hkbase.h"

extern const char g_hkErrorType_002B0440[];   // "Error"
extern const char g_hkErrorFile_002B0448[];   // ".\error\hkError.cpp"
PON_REF(0x002B0440, &g_hkErrorType_002B0440);
PON_REF(0x002B0448, &g_hkErrorFile_002B0448);
template <> hkError* hkSingleton<hkError>::s_instance;
PON_REF(0x0037B1A4, &hkSingleton<hkError>::s_instance);

void hkErrorReport(const char* text);

// The text goes through a string stream into a 0x200-byte buffer first.
// PON_TEST: args=str:bad thing ret=void poke=0x0037B1A4:0x4C000000 poke=0x4C000000:0x4A5E0000
// PON_TEST: poke=0x4A5E0008:0x5A5E0008 stub=0x00184510:this stub=0x00184310:this argmask=0x00184510:2:0xFF
// PON_TEST: argmask=0x00184290:0:0 argmask=0x00184290:1:0
PON_FUNC(0x00182D00) void hkErrorReport(const char* text) {
    char buf[0x200];
    hkOstream os(buf, 0x200, true);
    os << text;
    hkSingleton<hkError>::s_instance->errorMessage(g_hkErrorType_002B0440, 0x2636FE25, buf, g_hkErrorFile_002B0448,
                                                   27);
}
