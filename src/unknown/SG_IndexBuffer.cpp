// SG_IndexBuffer.cpp - index buffers (sgIndexBuffer, sgIndexBuffer_Xbox) and the
// out-of-line suSharedObject destructors, 0x00162CCB-0x00162EAB.
//
// File name: a hypothesis (no __FILE__; the SG files link in ASCII order and the
// class is sgIndexBuffer). Bounds (see docs/findings/SG_IndexBuffer.md): it
// starts after SG_GraphicsDevice_Xbox.cpp's constructor (0x00162C3E) with
// suSharedObject's deleting destructor and ends with sgIndexBuffer_Xbox's
// (0x00162E90); the sgMesh code of SG_MeshDatabase.cpp follows at 0x00162EAC.
// .rdata 0x002AD99C-0x002AD9FF (the suSharedObject, sgIndexBuffer and
// sgIndexBuffer_Xbox vftables, the serialiser labels). The functions are in
// link order.
#include "unknown/SG_IndexBuffer.h"

#include "SF_FileSystem/SF_Serialiser.h"

void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

// Placement new (constructs in given storage; no allocation, no NULL check:
// the caller tests the storage itself, as the original does).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// =====================================================================================
// Externals
// =====================================================================================
// SG_GraphicsDevice_Xbox.cpp: the address of an offset into the resource block being loaded.
u32 sgResourceBlock_Address(u32 offset);
PON_REF(0x00160896, &sgResourceBlock_Address);

// SG_VertexBuffer.cpp (hypothesis; 0x001707ED): reserves `size` bytes of the
// resource file for an object built at load time ("DummyWriteBlockSize: ",
// "DUMMY DATA"); returns the file position of the block and stores what the
// data serialiser returned in *result.
u32 sgSerialiseDummyBlock_001707ED(sfSerialiser* s, s32 size, s32* result);
PON_REF(0x001707ED, &sgSerialiseDummyBlock_001707ED);

// The D3D buffer header allocator (XBBufferAllocator.cpp).
class XBBufferAllocator {
public:
    void InitIndexBuffer(u32 size, u32 address, sgD3DIndexBuffer* header);   // 0x00177CF2
};
PON_REF(0x00177CF2, &XBBufferAllocator::InitIndexBuffer);
extern XBBufferAllocator* g_XBBufferAllocator;
PON_REF(0x00374E00, &g_XBBufferAllocator);

// suSharedObject's vftable (0x002AD9A0), for the deleting destructor below.
extern const void* const g_suSharedObject_vftable[];
PON_REF(0x002AD9A0, &g_suSharedObject_vftable);

// =====================================================================================
// Functions
// =====================================================================================
// 0x00162CCB: suSharedObject's deleting destructor (slot 0 of 0x002AD9A0). The
// original inlines ~suSharedObject here (a vftable store) while every derived
// destructor calls the out-of-line copy 0x00162D05; SG_Material.h declares the
// destructor out of line (weak, never inlined), so this deleting destructor is
// written out by hand: the vftable store, then delete when flags & 1.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x00162CCB) suSharedObject* __thiscall suSharedObject_DeletingDestructor(suSharedObject* self, u32 flags) {
    *(const void* const**)self = g_suSharedObject_vftable;
    if (flags & 1)
        operator delete(self);
    return self;
}

// PON_TEST: conv=thiscall args=int,int ret=ptr
PON_FUNC(0x00162CE8) sgIndexBuffer::sgIndexBuffer(s32 count, s32 type) : m_count(count), m_type(type) {}

// The out-of-line destructor (SU): only the vftable store.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00162D05) suSharedObject::~suSharedObject() {
    ;
}

// The block: version 1, the index count, a dummy block of 0x44 bytes for the
// object, the primitive type (2 when writing) and the indices; the file is moved
// past the indices, the object is built in the resource block (placement new,
// skipped when the block address is NULL) over the indices in place. When
// writing, the buffer is locked (its result is not used).
// The serialiser's file is a real sfFileDataBlock (Tell and Seek read their
// arguments), the buffer a real sgIndexBuffer_Xbox; IsReading decides the
// direction (called twice, values per call), the address stub whether the
// object is built.
// PON_TEST: args=0x40000100,0x40100100 ret=ptr poke=0x40000108:0x41000000 poke=0x41000000:0x002A0B4C
// PON_TEST: poke=0x40100100:0x002AD9EC poke=0x40100108:{0|7|0x123} stub=0x00117B81:{0|0x40|0x1234}
// PON_TEST: stub=0x0011818F:{0|1} stub=0x00160896:{0|0x48000000|0x48000100}
PON_FUNC(0x00162D0C) sgIndexBuffer* sgIndexBuffer::Serialise(sfSerialiser* s, sgIndexBuffer* buffer) {
    u8 reading = s->IsReading();
    s->BeginBlock("sgIndexBuffer");
    s32 version = 1;
    s->Serialise(&version, "Version: ");
    s32 count = 0;
    if (!s->IsReading())
        count = buffer->m_count;
    s->Serialise(&count, "Index Count: ");
    s32 dummy = 0;
    u32 objectOffset = sgSerialiseDummyBlock_001707ED(s, 0x44, &dummy);
    s32 type = 2;
    s->Serialise(&type, "PrimitiveType: ");
    if (!reading)
        buffer->Lock();
    u32 dataOffset = s->m_file->Tell();
    s->m_file->Seek(dataOffset + count * 2, 2);
    void* object = (void*)sgResourceBlock_Address(objectOffset);
    u16* data = (u16*)sgResourceBlock_Address(dataOffset);
    sgIndexBuffer* result = object ? new (object) sgIndexBuffer_Xbox(count, type, data) : NULL;
    s->EndBlock(NULL);
    return result;
}

// The base constructor is called (not inlined); the D3D header at +0x10 points
// at the indices (count * 2 bytes).
// PON_TEST: conv=thiscall args={0|3|0x1000},{1|2},ptr ret=ptr poke=0x00374E00:0x4C000000
PON_FUNC(0x00162E1A) sgIndexBuffer_Xbox::sgIndexBuffer_Xbox(s32 count, s32 type, u16* data)
    : sgIndexBuffer(count, type) {
    m_locked = 0;
    g_XBBufferAllocator->InitIndexBuffer(count * 2, (u32)data, &m_buffer);
    m_data = data;
}

// Slot 1.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00162E74) u16* sgIndexBuffer_Xbox::Lock() {
    m_locked = 1;
    return m_data;
}

// Slot 2.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00162E7C) void sgIndexBuffer_Xbox::Unlock() {
    m_locked = 0;
}

// Slot 3.
// PON_TEST: conv=thiscall ret=bool
PON_FUNC(0x00162E81) u8 sgIndexBuffer_Xbox::IsLocked() {
    return m_locked;
}

// The vftable store, then ~suSharedObject (a tail call; sgIndexBuffer's
// implicit destructor adds nothing).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00162E85) sgIndexBuffer_Xbox::~sgIndexBuffer_Xbox() {
    ;
}

// 0x00162E90: sgIndexBuffer_Xbox's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_IndexBuffer.tsv).
