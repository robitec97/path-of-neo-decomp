// DiskManRequestBack.cpp - CDiskManRequestBack (0x000F3CB5-0x000F3D52, between
// CDiskManCache's file and CDiskManFile's). See DiskManRequestBack.h.
#include "NoisePilot3/unknown/DiskManRequestBack.h"

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F3CB5) CDiskManRequestBack::CDiskManRequestBack() {
    m_frontId = -1;
    m_slot = -1;
    m_state = STATE_NONE;
    m_done = 0;
    m_data = NULL;
    m_dataSize = 0;
}

// The empty statement keeps clang from skipping the vptr store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F3CDD) CDiskManRequestBack::~CDiskManRequestBack() {
    ;
}

// The base part through CDiskManRequest::operator=, then the back-end fields.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr
PON_FUNC(0x000F3CE8) CDiskManRequestBack& CDiskManRequestBack::operator=(const CDiskManRequestBack& other) {
    if (this != &other) {
        CDiskManRequest::operator=(other);
        m_state = other.m_state;
        m_done = other.m_done;
        m_frontId = other.m_frontId;
        m_slot = other.m_slot;
        m_data = other.m_data;
        m_dataSize = other.m_dataSize;
    }
    return *this;
}

// PON_TEST: conv=thiscall args=ptr ret=int stub=0x000F439C:{0|1|2}
PON_FUNC(0x000F3D25) BOOL CDiskManRequestBack::operator==(const CDiskManRequestBack& other) {
    return CDiskManRequest::operator==(other) == TRUE;
}
