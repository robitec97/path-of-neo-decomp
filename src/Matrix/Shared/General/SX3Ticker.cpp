// SX3Ticker.cpp - CSX3Ticker (0x000495C8-0x0004968D, between SX3Player.cpp and
// the weapon code before SXCamera.cpp). See SX3Ticker.h for the evidence.
#include "SX3Ticker.h"

#include "unknown/RimTrace.h"

// XAPI GetTickCount (0x0017C2D8: returns *KeTickCount; config/symbols.d/SX3Ticker.tsv).
extern "C" DWORD __stdcall GetTickCount(void);

// Adds the time since the last update to the tracked time while tracking.
// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0|1|2|0xFFFFFFFF}
PON_FUNC(0x000495C8) BOOL CSX3Ticker::update() {
    u32 last = m_lastTick;
    m_lastTick = GetTickCount();
    if (m_tracking == 1)
        m_tracked += m_lastTick - last;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0|1} execute=0x000495C8
PON_FUNC(0x000495E8) BOOL CSX3Ticker::reset() {
    update();
    m_tracked = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0|1|2} execute=0x000495C8
PON_FUNC(0x000495F9) BOOL CSX3Ticker::beginTracking() {
    if (m_tracking == 1) {
        RimTrace("CSX3Ticker::beginTracking():  Requested double-tracking!\n");
    } else {
        update();
        m_tracking = 1;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0|1|2} execute=0x000495C8
PON_FUNC(0x00049621) BOOL CSX3Ticker::endTracking() {
    if (m_tracking == 0) {
        RimTrace("CSX3Ticker::endTracking():  Requested double-untracking!\n");
    } else {
        update();
        m_tracking = 0;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0|1} execute=0x000495C8
PON_FUNC(0x00049647) u32 CSX3Ticker::getTrackedTime() {
    update();
    return m_tracked;
}

// PON_TEST: conv=thiscall ret=ptr execute=0x000495C8
PON_FUNC(0x00049654) CSX3Ticker::CSX3Ticker() : m_lastTick(0), m_tracked(0), m_tracking(0) {
    update();
}

// Inline: only the compiler-generated deleting destructor (0x00049671, vftable
// slot 0) contains it. The empty statement keeps clang from skipping the vptr
// store MSVC makes.
inline __attribute__((used)) CSX3Ticker::~CSX3Ticker() {
    ;
}
