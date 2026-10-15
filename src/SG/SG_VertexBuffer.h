// SG_VertexBuffer.h - vertex buffers of the SG library: sgVertexBuffer with its vertex
// format helpers (Z:\M3\Code\SG\SG_VertexBuffer.cpp, 0x001707ED-0x00171086) and the
// Xbox implementation sgVertexBuffer_Xbox
// (Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_VertexBuffer_Xbox.cpp, 0x00171087-0x001711DD).
//
// Class names and the hierarchy are RTTI (sgVertexBuffer_Xbox : sgVertexBuffer :
// suSharedObject); GetVertexAttributeOffset is named by its message; other method and
// field names are descriptive hypotheses.
//
// A vertex holds the elements whose attribute bits are set, in bit order (bit: bytes):
// 0x1 position 12, 0x2 position + w 16, 0x4 normal 12, 0x8 packed normal 4, 0x10 float4 16,
// 0x20 colour 4, 0x40/0x80/0x100/0x200 texture coordinate sets 8, 0x400/0x800 weights 16,
// 0x1000/0x2000/0x4000 frame axes 12, 0x8000 16, 0x10000 second colour 4,
// 0x20000/0x40000/0x80000 packed frame axes 4, 0x100000 packed position 6, 0x200000 8,
// 0x400000 packed texture coordinates 4, 0x800000 8, 0x1000000 8.
#pragma once
#include <pon/pon.h>

#include "SG/SG_MeshDatabase.h"   // sgVertexLock, suSharedObject
#include "unknown/Vec3.h"

class sfSerialiser;

// ---- packed elements (cdecl) ---------------------------------------------------------------------
// A unit normal as 11:11:10 bits (x low); the x87 products are truncated.
u32 sgNormal_Pack(const Vec3* normal);                       // 0x00170861
Vec3 sgNormal_Unpack(u32 packed);                            // 0x001708AA
// Three shorts; the original packs every position as 0 (unimplemented).
struct sgPackedPosition {
    s16 x, y, z;
    sgPackedPosition() {}
};
sgPackedPosition sgPackPosition(const Vec3* position);       // 0x0017091C
// Two shorts: u and v times 65535, truncated.
struct sgPackedTexCoord {
    s16 u, v;
    sgPackedTexCoord() {}
};
sgPackedTexCoord sgPackTexCoord(const Vec2* uv);             // 0x00170940

// Reserves `size` bytes of a resource file for an object built in place at load time:
// the size and that many dummy bytes; returns the file position of the bytes and stores
// what the data serialiser returned in *written.
u32 SG_ReserveBlock(sfSerialiser* s, s32 size, s32* written);   // 0x001707ED

// ---- sgVertexBuffer ------------------------------------------------------------------------------
// vftable 0x002AE97C: slot 0 is the folded deleting destructor 0x0017896E (the implicit
// destructor is suSharedObject's 0x00162D05), slots 2-5 are pure.
class sgVertexBuffer : public suSharedObject {
public:
    sgVertexBuffer(s32 count, u32 attributes);                  // 0x00170B0A
    virtual s32 GetAttributeOffset(u32 attribute);              // 1: 0x00170B35
    virtual u8* GetData() = 0;                                  // 2
    virtual u8* Lock() = 0;                                     // 3
    virtual void Unlock() = 0;                                  // 4
    virtual u8 IsLocked() = 0;                                  // 5

    static s32 GetAttributeSize(u32 attribute);                 // 0x00170979: 0 for unknown bits
    static s32 GetVertexSize(u32 attributes);                   // 0x00170A50
    static s32 GetVertexAttributeOffset(u32 attributes, u32 attribute);   // 0x00170A80
    // A new Xbox buffer with its own memory (SG_VertexBuffer.cpp's line 424).
    static sgVertexBuffer* Create(s32 count, u32 attributes);   // 0x00170AC5
    // Reads (or writes) a vertex buffer block of a resource file and builds the Xbox
    // buffer in the resource block over the vertex data; NULL without room.
    static sgVertexBuffer* Serialise(sfSerialiser* s, sgVertexBuffer* buffer);   // 0x00170B47

    // One element for all vertices (false when the format lacks it): locks the buffer,
    // element i at data + i * stride.
    inline u8 LockElement(sgVertexLock* lock, u32 attribute);
    u8 LockPositions(sgVertexLock* lock);                       // 0x00170C5B: 0x1
    u8 LockPositionsW(sgVertexLock* lock);                      // 0x00170CA5: 0x2
    u8 LockNormals(sgVertexLock* lock);                         // 0x00170CEF: 0x4
    u8 LockPackedNormals(sgVertexLock* lock);                   // 0x00170D39: 0x8
    u8 LockFloat4(sgVertexLock* lock);                          // 0x00170D83: 0x10
    u8 LockColours(sgVertexLock* lock);                         // 0x00170DCD: 0x20
    u8 LockColours2(sgVertexLock* lock);                        // 0x00170E17: 0x10000
    u8 LockTexCoords(sgVertexLock* lock, s32 set);              // 0x00170E61: 0x40 << set (0..3)
    u8 LockWeights(sgVertexLock* lock, s32 set);                // 0x00170ECE: 0x400 << set (0..1)
    u8 LockFrame(sgVertexLock* lock, s32 axis);                 // 0x00170F29: 0x1000 << axis (0..2)
    u8 LockPackedFrame(sgVertexLock* lock, s32 axis);           // 0x00170F8E: 0x20000 << axis (0..2)
    u8 LockPackedPositions(sgVertexLock* lock);                 // 0x00170FF3: 0x100000
    u8 LockPackedTexCoords(sgVertexLock* lock, s32 set);        // 0x0017103D: 0x400000 (set unused)

    s32 m_count;          // 0x08: vertices
    s32 m_stride;         // 0x0C: bytes per vertex
    u32 m_attributes;     // 0x10
    u32 m_14;
    u32 m_dataOffset;     // 0x18: written to resource files (not set by this code)
};
PON_SIZE(sgVertexBuffer, 0x1C);
PON_OFFSET(sgVertexBuffer, m_attributes, 0x10);

// A 12-byte D3D resource header (D3DVertexBuffer: Common, Data, Lock), filled by
// XBBufferAllocator::InitVertexBuffer (XBBufferAllocator.cpp).
struct sgD3DVertexBuffer {
    u32 common;
    u32 data;
    u32 lock;
};
PON_SIZE(sgD3DVertexBuffer, 12);

// vftable 0x002AEA2C.
class sgVertexBuffer_Xbox : public sgVertexBuffer {
public:
    // `memory` NULL: count * stride + 1 bytes are allocated (heap 2) and cleared; the
    // vertices start at its second byte.
    sgVertexBuffer_Xbox(s32 count, u32 attributes, u8* memory);   // 0x00171087
    virtual ~sgVertexBuffer_Xbox();          // 0: 0x0017118E (deleting 0x001711C2)
    virtual u8* GetData();                   // 2: 0x000F584B (folded getter of +0x2C)
    virtual u8* Lock();                      // 3: 0x0017117D
    virtual void Unlock();                   // 4: 0x00171185
    virtual u8 IsLocked();                   // 5: 0x0017118A

    sgD3DVertexBuffer m_buffer;    // 0x1C
    const void* m_declaration;     // 0x28: the device's declaration for the attributes
    u8* m_data;                    // 0x2C: the header's data | 0x80000000
    u8* m_memory;                  // 0x30: given or allocated
    u8 m_locked;                   // 0x34
    u8 m_35[3];
};
PON_SIZE(sgVertexBuffer_Xbox, 0x38);
PON_OFFSET(sgVertexBuffer_Xbox, m_buffer, 0x1C);
PON_OFFSET(sgVertexBuffer_Xbox, m_memory, 0x30);
