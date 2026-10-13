// CriticalSection.cpp - CCriticalSection (0x000F030F-0x000F03B9, between
// CHeapBase's file and CSleeper's). See CriticalSection.h.
#include "NoisePilot3/unknown/CriticalSection.h"

#include "unknown/RimTrace.h"

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F030F) CCriticalSection::CCriticalSection() : m_isSetup(0) {}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000F0325) BOOL CCriticalSection::shutdown() {
    m_isSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|2}
PON_FUNC(0x000F032D) BOOL CCriticalSection::enter() {
    if (!m_isSetup) {
        RimTrace("CCriticalSection::enter():  Critical section not set up!\n");
        return FALSE;
    }
    RtlEnterCriticalSection(&m_section);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|2}
PON_FUNC(0x000F034F) BOOL CCriticalSection::leave() {
    if (!m_isSetup) {
        RimTrace("CCriticalSection::leave():  Critical section not set up!\n");
        return FALSE;
    }
    RtlLeaveCriticalSection(&m_section);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F0371) CCriticalSection::~CCriticalSection() {
    m_isSetup = 0;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|2}
PON_FUNC(0x000F0380) BOOL CCriticalSection::setup() {
    if (m_isSetup != 1) {
        RtlInitializeCriticalSection(&m_section);
        m_isSetup = 1;
    }
    return TRUE;
}
