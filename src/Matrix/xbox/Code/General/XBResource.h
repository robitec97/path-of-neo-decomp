// XBResource.h - the packed resource bundle of Z:\M3\Code\Matrix\xbox\Code\General\XBResource.cpp
// (0x00156D4B-0x00156E90): an .xpr file ("XPR0") read into system memory (the
// resource headers) and contiguous video memory (the data), each D3D resource
// registered against the video block. It follows the XDK samples'
// CXBPackedResource; member names are descriptive.
#pragma once
#include <pon/pon.h>

class XBPackedResource {
public:
    XBPackedResource();                                          // 0x00156D4B
    ~XBPackedResource();                                         // 0x00156E8C
    // 0 (S_OK), E_FAIL when the file cannot be opened, E_INVALIDARG for a bad magic.
    s32 Create(const char* name, u32 count, void* tags);         // 0x00156D5C
    void Destroy();                                              // 0x00156E5C

    u32 m_00;               // 0x00: not touched here
    u8* m_sysMem;           // 0x04: the headers ("XBSysMemData")
    u8* m_vidMem;           // 0x08: contiguous video memory
    u32 m_count;            // 0x0C: resources
    void* m_tags;           // 0x10: name table passed to Create
};
PON_SIZE(XBPackedResource, 0x14);
