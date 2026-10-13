// Ticker.cpp - CTicker (0x000F0620-0x000F0696, between CThread's file and the
// random-number/utility code). See Ticker.h.
#include "NoisePilot3/unknown/Ticker.h"

PON_REF(0x000495C8, &CTicker::update);   // identical code folded with CSX3Ticker::update
PON_REF(0x0030ACE4, &g_np3Ticker_0030ACE4);

// The empty statement keeps clang from skipping the vptr store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F0620) CTicker::~CTicker() {
    ;
}

// Copies the three data members (not the vptr) unless `other` is this object.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr
PON_FUNC(0x000F062B) CTicker& CTicker::operator=(const CTicker& other) {
    if (this != &other) {
        m_lastTick = other.m_lastTick;
        m_tracked = other.m_tracked;
        m_tracking = other.m_tracking;
    }
    return *this;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000F064A) u32 CTicker::getTime() {
    update();
    return m_lastTick;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F0657) CTicker::CTicker() : m_lastTick(0), m_tracked(0), m_tracking(0) {
    update();
}
