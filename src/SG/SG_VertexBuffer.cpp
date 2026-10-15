// SG_VertexBuffer.cpp - vertex buffers: the vertex format, packed elements, the element
// locks and the resource file block (Z:\M3\Code\SG\SG_VertexBuffer.cpp, its __FILE__ in
// Create; 0x001707ED-0x00171086).
//
// Bounds: follows SG_Texture_Xbox.cpp (0x001707EC). SG_ReserveBlock (0x001707ED) has no
// __FILE__; its strings ("DUMMY DATA", "DummyWriteBlockSize: ", .rdata 0x002AE8DC) sit
// right before this file's, so it is placed here (hypothesis). .rdata: the packing
// constants 0x002AE900-0x002AE90B, the messages up to 0x002AE9E7 and the sgVertexBuffer
// vftable (0x002AE97C). SG_VertexBuffer_Xbox.cpp follows at 0x00171087.
#include <pon/pon.h>

#include <pon/crt.h>

#include "SF_FileSystem/SF_Serialiser.h"
#include "SG/SG_VertexBuffer.h"
#include "unknown/RimTrace.h"

// Placement new (constructs in given storage; the caller tests the storage itself, as
// the original does).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// SG_GraphicsDevice_Xbox.cpp: the address of an offset into the resource block being loaded.
void* sgResourceBlock_Address(u32 offset);
PON_REF(0x00160896, &sgResourceBlock_Address);

// ---- the resource file block ---------------------------------------------------------------------
// Writing: the size and `size` zero bytes; reading: the stored size and that many bytes
// (into a 2 KB buffer). The position is the file's Tell before the bytes.
// The serialiser's file is an sfFile_SXSystem (Tell is slot 11, 0x000187A3, a stub here).
// PON_TEST: args=0x40000100,{0|0x3C|0xD0},0x40100100 ret=int seeds=64 stub=0x0011818F:{0|1}
// PON_TEST: poke=0x40000108:0x41000000 poke=0x41000000:0x002ABC74
// PON_TEST: stub=0x000187A3:{0|0x1234} stub=0x001185CD:{0|0x3C}
PON_FUNC(0x001707ED) u32 SG_ReserveBlock(sfSerialiser* s, s32 size, s32* written) {
    s32 blockSize = 0;
    u8 dummy[0x800];
    if (!s->IsReading()) {
        blockSize = size;
        memset(dummy, 0, sizeof(dummy));
    }
    s->Serialise(&blockSize, "DummyWriteBlockSize: ");
    u32 position = s->m_file->Tell();
    *written = s->Serialise(dummy, blockSize, "DUMMY DATA");
    return position;
}

// ---- packed elements -----------------------------------------------------------------------------
// The conversions are __ftol2 (64-bit truncation) of the x87 products; only the low
// bits are kept.
// PON_TEST: args=0x40000100 ret=int seeds=96 poke=0x40000100:{0x3F800000|0xBF800000|0|0x3F000000}
// PON_TEST: poke=0x40000104:float poke=0x40000108:{0x3F800000|0xBF800000|0xBF000000|0x3EAAAAAB}
PON_FUNC(0x00170861) u32 sgNormal_Pack(const Vec3* normal) {
    u32 y = (u32)(s64)((x87)normal->y * 1023.0f) & 0x7FF;
    u32 z = (u32)(s64)((x87)normal->z * 511.0f);
    u32 high = ((z << 11) | y) << 11;
    u32 x = (u32)(s64)((x87)normal->x * 1023.0f) & 0x7FF;
    return x | high;
}

// PON_TEST: args=0x40000100,{0|0x7FF|0x400|0x3FF|0xFFFFFFFF|0x80200400|0x12345678|0x9ABCDEF0} ret=ptr seeds=96
PON_FUNC(0x001708AA) Vec3 sgNormal_Unpack(u32 packed) {
    s32 x = (s32)(packed & 0x7FF);
    x |= -(x & 0x400);
    s32 y = (s32)((packed >> 11) & 0x7FF);
    y |= -(y & 0x400);
    s32 z = (s32)(packed >> 22);
    z |= -(z & 0x200);
    Vec3 normal;
    normal.x = (f32)x * (1.0f / 1023.0f);
    normal.y = (f32)y * (1.0f / 1023.0f);
    normal.z = (f32)z * (1.0f / 511.0f);
    return normal;
}

// PON_TEST: args=0x40000100,ptr ret=ptr
PON_FUNC(0x0017091C) sgPackedPosition sgPackPosition(const Vec3* position) {
    sgPackedPosition packed;
    packed.x = 0;
    packed.y = 0;
    packed.z = 0;
    return packed;
}

// PON_TEST: args=0x40000100,0x40100100 ret=ptr poke=0x40100100:float poke=0x40100104:{0x3F800000|0x3F000000|0x47800000|0}
PON_FUNC(0x00170940) sgPackedTexCoord sgPackTexCoord(const Vec2* uv) {
    sgPackedTexCoord packed;
    packed.u = (s16)(s32)(uv->x * 65535.0f);
    packed.v = (s16)(s32)(uv->y * 65535.0f);
    return packed;
}

// ---- the vertex format ---------------------------------------------------------------------------
// PON_TEST: args={0|1|2|3|4|8|0x10|0x20|0x40|0x80|0x100|0x200|0x400|0x800|0x1000|0x2000|0x4000|0x8000|0x10000|0x20000|0x40000|0x80000|0x100000|0x200000|0x400000|0x800000|0x1000000|0x2000000|0x41|0x3000|0x90000|-1}
// PON_TEST: ret=int seeds=320
PON_FUNC(0x00170979) s32 sgVertexBuffer::GetAttributeSize(u32 attribute) {
    switch (attribute) {
    case 0x8: case 0x20: case 0x10000: case 0x20000: case 0x40000: case 0x80000: case 0x400000:
        return 4;
    case 0x100000:
        return 6;
    case 0x40: case 0x80: case 0x100: case 0x200: case 0x200000: case 0x800000: case 0x1000000:
        return 8;
    case 0x1: case 0x4: case 0x1000: case 0x2000: case 0x4000:
        return 12;
    case 0x2: case 0x10: case 0x400: case 0x800: case 0x8000:
        return 16;
    }
    return 0;
}

// The sum of the element sizes of every set bit. (The original keeps the bit in EDX
// across GetAttributeSize, which /GL knows does not touch it: the test runs it.)
// PON_TEST: args={0|1|0x25|0x1C5|0xFFFFFFFF|0x80000000|0x500041|0x12345678} ret=int seeds=96 execute=0x00170979
PON_FUNC(0x00170A50) s32 sgVertexBuffer::GetVertexSize(u32 attributes) {
    s32 size = 0;
    for (s32 bit = 0; attributes != 0; bit++) {
        u32 mask = 1u << bit;
        if (attributes & mask) {
            size += GetAttributeSize(mask);
            attributes &= ~mask;
        }
    }
    return size;
}

// The offset of an element in the vertex: the sizes of the attributes before it (bits
// up to 29 are searched).
// PON_TEST: args={0|0x25|0x1C5|0xFFFFFFFF|0x500041|0x12345678},{1|4|0x20|0x40|0x400000|0x40000000|0x20000000|8}
// PON_TEST: ret=int seeds=128 execute=0x00170979
PON_FUNC(0x00170A80) s32 sgVertexBuffer::GetVertexAttributeOffset(u32 attributes, u32 attribute) {
    s32 offset = 0;
    s32 bit = 0;
    u32 mask = 1;
    do {
        if (attribute & mask)
            return offset;
        if (attributes & mask)
            offset += GetAttributeSize(mask);
        bit++;
        mask = 1 << bit;
    } while ((s32)mask < 0x40000000);
    RimTrace("sgVertexBuffer::GetVertexAttributeOffset() - attribute %d not found", attribute);
    return 0;
}

// ---- sgVertexBuffer ------------------------------------------------------------------------------
// PON_TEST: args=int,int ret=ptr stub=0x00046D5B:{0|0x40300000|0x40300000}
PON_FUNC(0x00170AC5) sgVertexBuffer* sgVertexBuffer::Create(s32 count, u32 attributes) {
    return new ("Z:\\M3\\Code\\SG\\SG_VertexBuffer.cpp", 0x1A8) sgVertexBuffer_Xbox(count, attributes, NULL);
}

// PON_TEST: conv=thiscall args=int,int ret=ptr
PON_FUNC(0x00170B0A) sgVertexBuffer::sgVertexBuffer(s32 count, u32 attributes) {
    m_count = count;
    m_attributes = attributes;
    m_stride = GetVertexSize(attributes);
}

// PON_TEST: conv=thiscall args=int ret=int
PON_FUNC(0x00170B35) s32 sgVertexBuffer::GetAttributeOffset(u32 attribute) {
    return GetVertexAttributeOffset(m_attributes, attribute);
}

// The block: version 1, the vertex count, attributes and size, the data offset (0 when
// reading), a dummy block of 0x3C bytes for the object; the object is built in the
// resource block over the data (placement new, skipped when the block address is NULL).
// IsReading decides the direction (called twice, values per call).
// PON_TEST: args=0x40000100,0x40100100 ret=ptr seeds=96 stub=0x0011818F:{0|1}
// PON_TEST: poke=0x40100108:{0|7|0x123} poke=0x4010010C:{12|36} poke=0x40100110:{0x24|0x1C4}
// PON_TEST: poke=0x40100118:{0|0x400} stub=0x001707ED:{0|0x80} stub=0x00160896:{0|0x48000000|0x48000100}
// PON_TEST: out=0x001184D9:0:{0|5} deref=0x001184D9:0:4 deref=0x0011849C:0:4
PON_FUNC(0x00170B47) sgVertexBuffer* sgVertexBuffer::Serialise(sfSerialiser* s, sgVertexBuffer* buffer) {
    s->BeginBlock("sgVertexBuffer");
    s32 version = 1;
    s->Serialise(&version, "Version: ");
    s32 count = 0;
    u32 attributes = 0;
    s32 size = 0;
    if (!s->IsReading()) {
        count = buffer->m_count;
        attributes = buffer->m_attributes;
        size = buffer->m_stride;
    }
    s->Serialise(&count, "Vertex Count: ");
    s->Serialise(&attributes, "Vertex Attributes: ");
    s->Serialise(&size, "Vertex Size");
    u32 dataOffset;
    if (s->IsReading())
        dataOffset = 0;
    else
        dataOffset = buffer->m_dataOffset;
    s->Serialise(&dataOffset, "VertexData Offset: ");
    s32 written;
    void* object = sgResourceBlock_Address(SG_ReserveBlock(s, 0x3C, &written));
    u8* data = (u8*)sgResourceBlock_Address(dataOffset);
    sgVertexBuffer* result = object ? new (object) sgVertexBuffer_Xbox(count, attributes, data) : NULL;
    s->EndBlock(NULL);
    return result;
}

// ---- element locks -------------------------------------------------------------------------------
inline u8 sgVertexBuffer::LockElement(sgVertexLock* lock, u32 attribute) {
    if (!(m_attributes & attribute))
        return 0;
    Lock();
    s32 offset = GetAttributeOffset(attribute);
    u8* data = GetData();
    lock->m_0C = 0;
    lock->data = data + offset;
    lock->count = m_count;
    lock->stride = m_stride;
    return 1;
}

// The buffer has the Xbox vftable (its slots 1-3 are stubs here).
// PON_FIXTURE vb: poke=0x4F000100:0x002AEA2C poke=0x4F000108:{0|9} poke=0x4F00010C:{12|0x20}

// PON_TEST: conv=thiscall args=0x40000100 ret=bool use=vb poke=0x4F000110:{0|1|0xFFFFFFFE|0xFFFFFFFF}
PON_FUNC(0x00170C5B) u8 sgVertexBuffer::LockPositions(sgVertexLock* lock) {
    return LockElement(lock, 0x1);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=bool use=vb poke=0x4F000110:{0|2|0xFFFFFFFD|0xFFFFFFFF}
PON_FUNC(0x00170CA5) u8 sgVertexBuffer::LockPositionsW(sgVertexLock* lock) {
    return LockElement(lock, 0x2);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=bool use=vb poke=0x4F000110:{0|4|0xFFFFFFFB|0xFFFFFFFF}
PON_FUNC(0x00170CEF) u8 sgVertexBuffer::LockNormals(sgVertexLock* lock) {
    return LockElement(lock, 0x4);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=bool use=vb poke=0x4F000110:{0|8|0xFFFFFFF7|0xFFFFFFFF}
PON_FUNC(0x00170D39) u8 sgVertexBuffer::LockPackedNormals(sgVertexLock* lock) {
    return LockElement(lock, 0x8);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=bool use=vb poke=0x4F000110:{0|0x10|0xFFFFFFEF|0xFFFFFFFF}
PON_FUNC(0x00170D83) u8 sgVertexBuffer::LockFloat4(sgVertexLock* lock) {
    return LockElement(lock, 0x10);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=bool use=vb poke=0x4F000110:{0|0x20|0xFFFFFFDF|0xFFFFFFFF}
PON_FUNC(0x00170DCD) u8 sgVertexBuffer::LockColours(sgVertexLock* lock) {
    return LockElement(lock, 0x20);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=bool use=vb poke=0x4F000110:{0|0x10000|0xFFFEFFFF|0xFFFFFFFF}
PON_FUNC(0x00170E17) u8 sgVertexBuffer::LockColours2(sgVertexLock* lock) {
    return LockElement(lock, 0x10000);
}

// PON_TEST: conv=thiscall args=0x40000100,{0|1|2|3|4|-1} ret=bool seeds=96 use=vb
// PON_TEST: poke=0x4F000110:{0|0x40|0x80|0x100|0x200|0x3C0}
PON_FUNC(0x00170E61) u8 sgVertexBuffer::LockTexCoords(sgVertexLock* lock, s32 set) {
    u32 attribute = 0x40;
    switch (set) {
    case 1: attribute = 0x80; break;
    case 2: attribute = 0x100; break;
    case 3: attribute = 0x200; break;
    }
    return LockElement(lock, attribute);
}

// PON_TEST: conv=thiscall args=0x40000100,{0|1|2|-1} ret=bool seeds=96 use=vb poke=0x4F000110:{0|0x400|0x800|0xC00}
PON_FUNC(0x00170ECE) u8 sgVertexBuffer::LockWeights(sgVertexLock* lock, s32 set) {
    u32 attribute = 0x400;
    if (set == 1)
        attribute = 0x800;
    return LockElement(lock, attribute);
}

// PON_TEST: conv=thiscall args=0x40000100,{0|1|2|3|-1} ret=bool seeds=96 use=vb
// PON_TEST: poke=0x4F000110:{0|0x1000|0x2000|0x4000|0x7000}
PON_FUNC(0x00170F29) u8 sgVertexBuffer::LockFrame(sgVertexLock* lock, s32 axis) {
    u32 attribute = 0x1000;
    switch (axis) {
    case 1: attribute = 0x2000; break;
    case 2: attribute = 0x4000; break;
    }
    return LockElement(lock, attribute);
}

// PON_TEST: conv=thiscall args=0x40000100,{0|1|2|3|-1} ret=bool seeds=96 use=vb
// PON_TEST: poke=0x4F000110:{0|0x20000|0x40000|0x80000|0xE0000}
PON_FUNC(0x00170F8E) u8 sgVertexBuffer::LockPackedFrame(sgVertexLock* lock, s32 axis) {
    u32 attribute = 0x20000;
    switch (axis) {
    case 1: attribute = 0x40000; break;
    case 2: attribute = 0x80000; break;
    }
    return LockElement(lock, attribute);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=bool use=vb poke=0x4F000110:{0|0x100000|0xFFEFFFFF|0xFFFFFFFF}
PON_FUNC(0x00170FF3) u8 sgVertexBuffer::LockPackedPositions(sgVertexLock* lock) {
    return LockElement(lock, 0x100000);
}

// PON_TEST: conv=thiscall args=0x40000100,int ret=bool use=vb poke=0x4F000110:{0|0x400000|0xFFBFFFFF|0xFFFFFFFF}
PON_FUNC(0x0017103D) u8 sgVertexBuffer::LockPackedTexCoords(sgVertexLock* lock, s32 set) {
    return LockElement(lock, 0x400000);
}
