// hkMemory.cpp - Havok library (hkbase): the system allocator hooks, the
// memory manager singleton and hkMemory's stack allocator
// (0x00182BC0-0x00182CEF). hkMemory is an RTTI name (vftable 0x0029F854,
// slots 0-7 pure); see HavokLib.h for the layout. Names other than hkMemory
// are hypotheses.
#include "havok/hkbase/hkbase.h"

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// The default system hooks (stored in 0x002E4704 / 0x002E4708).
// PON_TEST: args={0x2040|0x10},{0x40|0x10} ret=ptr
PON_FUNC(0x00182BC0) void* hkSystemMalloc(int nbytes, int alignment) {
    return _aligned_malloc(nbytes, alignment);
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x00182BD0) void hkSystemFree(void* p) {
    _aligned_free(p);
}

// The initial stack buffer (the pool memory's constructor passes its own).
// PON_TEST: conv=thiscall args=ptr,int ret=void
PON_FUNC(0x00182BE0) void hkMemory::setStackBuffer(void* buffer, int nbytes) {
    m_stackCurrent = (u8*)buffer;
    m_stackFree = nbytes;
}

// Installs a new memory manager; the old one is deleted when its reference
// count drops to 0.
// PON_TEST: args={0|0x40000100} ret=void poke=0x0037B1A0:{0|0x4E000000} poke=0x4E000000:0x4A540000
// PON_TEST: poke=0x4A540020:0x5A540000 poke=0x4E000004:{1|2|0}
PON_FUNC(0x00182C00) void hkMemory::replaceInstance(hkMemory* memory) {
    if (g_hkMemory_0037B1A0) {
        if (--g_hkMemory_0037B1A0->m_referenceCount == 0)
            delete g_hkMemory_0037B1A0;
    }
    g_hkMemory_0037B1A0 = memory;
}

// The 16 bytes of the stack state saved at the start of a new stack chunk.
struct hkMemoryStackState {
    u8* m_current;
    s32 m_free;
    u8* m_block;
    u8* m_data;
};

// Slot 9: a stack block of at least 0x1000 bytes from the memory manager
// (memory class 0x12); the previous state is saved in its first 16 bytes.
// PON_TEST: conv=thiscall args={0|0x10|0x1000|0x1001|0x8000} ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00182C40) void* hkMemory::allocateStack(int nbytes) {
    int size = nbytes;
    if (size <= 0x1000)
        size = 0x1000;
    u8* block = (u8*)g_hkMemory_0037B1A0->allocateChunk(size + 0x10, HK_MEMCLASS_ARRAY);
    hkMemoryStackState* saved = (hkMemoryStackState*)block;
    saved->m_current = m_stackCurrent;
    saved->m_free = m_stackFree;
    saved->m_block = m_stackBlock;
    saved->m_data = m_stackData;
    u8* data = block + 0x10;
    m_stackFree = size - nbytes;
    m_stackBlock = block;
    m_stackData = data;
    m_stackCurrent = data + nbytes;
    return data;
}

// Slot 10: frees the current stack chunk and restores the saved state.
// PON_TEST: conv=thiscall args=ptr,{0|0x10|0x1000} ret=void use=mem poke=0x4F000114:0x4D000010
// PON_TEST: poke=0x4F00010C:{0|0x20|0xFF0}
PON_FUNC(0x00182CB0) void hkMemory::deallocateStack(void*, int nbytes) {
    u8* block = m_stackData - 0x10;
    int size = m_stackFree + nbytes + 0x10;
    hkMemoryStackState* saved = (hkMemoryStackState*)block;
    m_stackCurrent = saved->m_current;
    m_stackFree = saved->m_free;
    m_stackBlock = saved->m_block;
    m_stackData = saved->m_data;
    g_hkMemory_0037B1A0->deallocateChunk(block, size, HK_MEMCLASS_ARRAY);
}
