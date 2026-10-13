// XBBufferAllocator.cpp - the object that hands out D3D vertex/index buffer
// headers for the Xbox graphics device, 0x00177C84-0x00177D70.
//
// File and class names: unknown (descriptive). Evidence: SG_GraphicsDevice_Xbox.cpp
// allocates it (`new`, 0x50 bytes, its line 0x7B8) with the argument 0x3200000
// (not read) and deletes it (0x001620D0); the only instance is 0x00374E00
// (this file's .bss, before XBRender.cpp's critical section 0x00374E08). It
// holds two block pools (another file's class, 0x20 bytes each, constructor
// 0x00156B87, destructor 0x00156C37, allocation 0x00156BAE). The headers it
// fills are 12-byte D3D resource headers {Common, Data, Lock}: Common 0x10001
// (reference count 1, index buffer type) for 0x00162E1A's index buffers and 1
// (vertex buffer) for SG_VertexBuffer_Xbox.cpp's (0x00171087) (hypothesis from
// the XDK's D3DCOMMON layout). See docs/findings/XBBufferAllocator.md.
#include <pon/pon.h>

// A 12-byte D3D resource header.
struct XBBufferHeader {
    u32 common;
    u32 data;                  // physical address (top bit cleared)
    u32 lock;
};
PON_SIZE(XBBufferHeader, 12);

// A block pool (another file): constructor and destructor are mapped in
// config/symbols.d/XBBufferAllocator.tsv.
class XBBlockPool {
public:
    XBBlockPool();             // 0x00156B87: clears +0
    ~XBBlockPool();            // 0x00156C37: frees the pool's memory
    void* Alloc_00156BAE();    // one block, NULL when full
    u32 m_00;
    u8 m_04[0x1C];
};
PON_SIZE(XBBlockPool, 0x20);
PON_REF(0x00156BAE, &XBBlockPool::Alloc_00156BAE);

class XBBufferAllocator {
public:
    XBBufferAllocator(u32 size);                                                  // 0x00177C84
    ~XBBufferAllocator();                                                         // 0x00177CBD
    void InitIndexBuffer(u32 size, u32 address, XBBufferHeader* header);          // 0x00177CF2
    XBBufferHeader* InitVertexBuffer(u32 size, u32 address, XBBufferHeader* header);   // 0x00177D10

    XBBlockPool m_pool0;       // 0x00
    XBBlockPool m_pool1;       // 0x20: vertex buffer headers
    u8 m_40[0x10];
};
PON_SIZE(XBBufferAllocator, 0x50);

PON_DATA(0x00374E00) XBBufferAllocator* g_XBBufferAllocator;

// `size` (0x3200000 from the device) is not read.
// PON_TEST: conv=thiscall args=int ret=ptr
PON_FUNC(0x00177C84) XBBufferAllocator::XBBufferAllocator(u32 size) {
    g_XBBufferAllocator = this;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00177CBD) XBBufferAllocator::~XBBufferAllocator() {}

// `size` is not read.
// PON_TEST: conv=thiscall args=int,int,ptr ret=void
PON_FUNC(0x00177CF2) void XBBufferAllocator::InitIndexBuffer(u32 size, u32 address, XBBufferHeader* header) {
    header->lock = 0;
    header->data = address & 0x7FFFFFFF;
    header->common = 0x10001;
}

// Takes a header from pool 1 when none is given; without an address it
// returns NULL (a header taken from the pool is then lost). `size` is not read.
// PON_TEST: conv=thiscall args=int,{0|0x80123450|0x00654320},{0|0x40200100} ret=ptr seeds=64
// PON_TEST: stub=0x00156BAE:{0x48000000|0x48000100}
PON_FUNC(0x00177D10) XBBufferHeader* XBBufferAllocator::InitVertexBuffer(u32 size, u32 address,
                                                                       XBBufferHeader* header) {
    if (header == NULL)
        header = (XBBufferHeader*)m_pool1.Alloc_00156BAE();
    if (address == 0)
        return NULL;
    header->data = address & 0x7FFFFFFF;
    header->lock = 0;
    header->common = 1;
    return header;
}
