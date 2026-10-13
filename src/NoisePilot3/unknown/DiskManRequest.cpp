// DiskManRequest.cpp - CDiskManRequest (0x000F42FB-0x000F43C9, between
// CDiskManFile's file and CDiskManFront's). See DiskManRequest.h; its setters
// are defined in DiskManBack.cpp, where the linker placed them.
#include "NoisePilot3/unknown/DiskManRequest.h"

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F42FB) CDiskManRequest::CDiskManRequest() {
    m_id = -1;
    m_flags = 0;
    *(u32*)&m_info = 0;
    setFile(-1);
    setPriority(0);
    m_offset = 0;
    setMemoryType(0);
    m_buffer = NULL;
    m_size = 0;
    setCacheType(0);
    m_callback = NULL;
    m_context = NULL;
    m_userData = 0;
}

// The empty statement keeps clang from skipping the vptr store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F434E) CDiskManRequest::~CDiskManRequest() {
    ;
}

// Copies every data member (not the vptr) unless `other` is this object.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr
PON_FUNC(0x000F4359) CDiskManRequest& CDiskManRequest::operator=(const CDiskManRequest& other) {
    if (this != &other) {
        m_flags = other.m_flags;
        m_id = other.m_id;
        m_info = other.m_info;
        m_offset = other.m_offset;
        m_buffer = other.m_buffer;
        m_size = other.m_size;
        m_callback = other.m_callback;
        m_context = other.m_context;
        m_userData = other.m_userData;
    }
    return *this;
}

// Requests are identified by their id.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=int poke=0x4F000108:{-1|5|7} poke=0x40000108:{-1|5|5}
PON_FUNC(0x000F439C) BOOL CDiskManRequest::operator==(const CDiskManRequest& other) {
    return other.m_id == m_id;
}
