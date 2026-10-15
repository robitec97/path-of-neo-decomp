// SG_IndexBuffer.h - index buffers of the SG library (sgIndexBuffer and its
// Xbox implementation sgIndexBuffer_Xbox), code 0x00162CCB-0x00162EAB
// (file name a hypothesis: SG/SG_IndexBuffer.cpp; see docs/findings/SG_IndexBuffer.md).
//
// Class names and the hierarchy are RTTI (sgIndexBuffer_Xbox : sgIndexBuffer :
// suSharedObject); method and field names are descriptive hypotheses.
#pragma once
#include <pon/pon.h>

#include "SG/SG_Material.h"   // suSharedObject (SU; its destructor 0x00162D05 is defined in SG_IndexBuffer.cpp)

class sfSerialiser;

// A 12-byte D3D resource header (D3DIndexBuffer: Common, Data, Lock), filled by
// XBBufferAllocator::InitIndexBuffer (XBBufferAllocator.cpp).
struct sgD3DIndexBuffer {
    u32 common;
    u32 data;
    u32 lock;
};
PON_SIZE(sgD3DIndexBuffer, 12);

// An index buffer: a shared (reference-counted) object; 16-bit indices.
// vftable 0x002AD9A8: slot 0 is the folded deleting destructor 0x0017896E,
// slots 1-3 are pure (_purecall).
class sgIndexBuffer : public suSharedObject {
public:
    sgIndexBuffer(s32 count, s32 type);                  // 0x00162CE8
    virtual u16* Lock() = 0;                             // 1
    virtual void Unlock() = 0;                           // 2
    virtual u8 IsLocked() = 0;                           // 3

    // Reads (or writes) an index buffer block of a resource file and builds the
    // Xbox buffer in the resource block; NULL when the block has no room.
    static sgIndexBuffer* Serialise(sfSerialiser* s, sgIndexBuffer* buffer);   // 0x00162D0C

    s32 m_count;               // 0x08: indices
    s32 m_type;                // 0x0C: primitive type (the file always says 2, a strip)
};
PON_SIZE(sgIndexBuffer, 0x10);

// vftable 0x002AD9EC.
class sgIndexBuffer_Xbox : public sgIndexBuffer {
public:
    sgIndexBuffer_Xbox(s32 count, s32 type, u16* data);  // 0x00162E1A
    virtual ~sgIndexBuffer_Xbox();                       // 0: 0x00162E85 (deleting 0x00162E90)
    virtual u16* Lock();                                 // 1: 0x00162E74
    virtual void Unlock();                               // 2: 0x00162E7C
    virtual u8 IsLocked();                               // 3: 0x00162E81

    sgD3DIndexBuffer m_buffer; // 0x10
    u16* m_data;               // 0x1C
    u8 m_locked;               // 0x20
    u8 m_21[3];
};
PON_SIZE(sgIndexBuffer_Xbox, 0x24);
PON_OFFSET(sgIndexBuffer_Xbox, m_buffer, 0x10);
PON_OFFSET(sgIndexBuffer_Xbox, m_data, 0x1C);
PON_OFFSET(sgIndexBuffer_Xbox, m_locked, 0x20);
