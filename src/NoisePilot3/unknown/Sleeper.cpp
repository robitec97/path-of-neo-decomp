// Sleeper.cpp - CSleeper and the CSingleton<CSleeper> members emitted with it
// (0x000F03BA-0x000F0429, between CCriticalSection's file and CThread's).
// See Sleeper.h.
#include "NoisePilot3/unknown/Sleeper.h"

#include "NoisePilot3/unknown/NP3Xapi.h"

// The singleton's create() (in the game file that first uses it) and instance.
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000F03BA) CSingleton<CSleeper>::CSingleton() {}

// Out of line: the scalar deleting destructor 0x000F03CC (generated) and
// CSleeper's vector deleting destructor call it. The empty statement keeps
// clang from skipping the vptr store MSVC makes.
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x000F03FA) CSingleton<CSleeper>::~CSingleton() {
    ;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F03E8) CSleeper::CSleeper() {}

// Sleeps max(us / 1000, 1) milliseconds; nothing for 0.
// PON_TEST: conv=thiscall args={0|1|999|1000|1999|2000|16666|0xFFFFFFFF} ret=int
PON_FUNC(0x000F0405) BOOL CSleeper::sleep(u32 microseconds) {
    if (microseconds) {
        u32 ms = microseconds / 1000;
        Sleep(ms > 1 ? ms : 1);
    }
    return TRUE;
}
