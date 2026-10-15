// SG_VertexBuffer_Xbox.cpp - the Xbox vertex buffer sgVertexBuffer_Xbox
// (Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_VertexBuffer_Xbox.cpp, its __FILE__ in the
// constructor; 0x00171087-0x001711DD).
//
// The D3D vertex buffer header is set up by the buffer allocator over given memory
// (resource blocks) or over count * stride + 1 bytes from heap 2 (the vertices start
// at the second byte); the vertex declaration comes from the device. Both under the
// device lock.
//
// Bounds: follows SG_VertexBuffer.cpp (0x00171086); .rdata: the file name 0x002AE9E8
// and the sgVertexBuffer_Xbox vftable (0x002AEA2C). SG_WeatherSystem.cpp follows at
// 0x001711DE.
#include <pon/pon.h>

#include <pon/crt.h>

#include "Matrix/Shared/Streaming/SX3ResourceManager.h"   // suCriticalSection
#include "SG/SG_GraphicsDevice.h"
#include "SG/SG_VertexBuffer.h"
#include "unknown/SXAlloc.h"

// The D3D buffer header allocator (XBBufferAllocator.cpp).
class XBBufferAllocator {
public:
    void InitVertexBuffer(u32 size, u32 address, sgD3DVertexBuffer* header);   // 0x00177D10
};
PON_REF(0x00177D10, &XBBufferAllocator::InitVertexBuffer);
extern XBBufferAllocator* g_XBBufferAllocator;
PON_REF(0x00374E00, &g_XBBufferAllocator);

// The base constructor is called (not inlined); the stride is computed again.
// PON_TEST: conv=thiscall args={0|3|0x100},{0|0x25|0x1C5},{0|0|0x40600000} ret=ptr seeds=96
// PON_TEST: poke=0x0032C568:0x40700000 poke=0x00374E00:0x40800000 shallow=0x0014A7A0
// PON_TEST: stub=0x00046D5B:{0x40900000|0x40900003} execute=0x00170A50,0x00170979
// PON_TEST: out=0x00177D10:2@4:{0|0x00123400}
PON_FUNC(0x00171087) sgVertexBuffer_Xbox::sgVertexBuffer_Xbox(s32 count, u32 attributes, u8* memory)
    : sgVertexBuffer(count, attributes) {
    m_declaration = NULL;
    m_locked = 0;
    m_memory = memory;
    m_stride = GetVertexSize(attributes);
    u32 size = m_stride * count;
    u32 data = (u32)m_memory;
    if (data == 0) {
        SXAlloc_SetThreadHeap(2, 1);
        m_memory = (u8*)operator new(size + 1, "Z:\\M3\\Code\\Matrix\\xbox\\Code\\Graphics\\SG_VertexBuffer_Xbox.cpp",
                                     0x2D);
        SXAlloc_SetThreadHeap(-1, 0);
        memset(m_memory, 0, size + 1);
        data = (((u32)m_memory & 0x7FFFFFFF) + 1) | 0x80000000;
    }
    suCriticalSection lock(&sgGraphicsDevice_Xbox::s_instance->m_lock);
    g_XBBufferAllocator->InitVertexBuffer(size, data, &m_buffer);
    m_declaration = sgGraphicsDevice_Xbox::s_instance->GetFVFDeclaration(attributes);
    m_data = (u8*)(m_buffer.data | 0x80000000);
}

// Slot 3.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0017117D) u8* sgVertexBuffer_Xbox::Lock() {
    m_locked = 1;
    return m_data;
}

// Slot 4.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00171185) void sgVertexBuffer_Xbox::Unlock() {
    m_locked = 0;
}

// Slot 5.
// PON_TEST: conv=thiscall ret=bool
PON_FUNC(0x0017118A) u8 sgVertexBuffer_Xbox::IsLocked() {
    return m_locked;
}

// Takes and drops the device lock; frees nothing (memory, header).
// PON_TEST: conv=thiscall ret=void poke=0x0032C568:0x40700000 shallow=0x0014A7A0
PON_FUNC(0x0017118E) sgVertexBuffer_Xbox::~sgVertexBuffer_Xbox() {
    suCriticalSection lock(&sgGraphicsDevice_Xbox::s_instance->m_lock);
}
