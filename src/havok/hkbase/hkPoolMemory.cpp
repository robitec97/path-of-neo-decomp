// hkPoolMemory.cpp - Havok library (hkbase): the pool memory manager the game
// installs as Havok's memory (0x00182D70-0x001834F0). See SX2BaseSystem.h for
// the layout. vftable 0x002B045C (no RTTI): slots 0-7 below, 8 the deleting
// destructor 0x001834F0, 9 / 10 hkMemory's stack allocator (hkMemory.cpp).
// The name "hkPoolMemory" is the game's (SX2BaseSystem.h, a hypothesis); the
// statistics message names hkbase/config/hkConfigMemoryStats.h.
//
// Ghidra missed the slots 0-3 and 5-7 (reached only through the vftable):
// config/function_overrides.d/hkPoolMemory.tsv.
#include "havok/hkbase/hkbase.h"

// Header words of slot 0's blocks: a marker, the size and the memory class;
// a freed block's marker becomes 0xDEADBEEF.
enum { HK_MEMORY_MAGIC = 0x02345656, HK_MEMORY_FREED = 0xDEADBEEF };

extern const char g_hkPoolStatsDisabled_002B0488[];   // "Statistics are disabled, please enable them in ..."
PON_REF(0x002B0488, &g_hkPoolStatsDisabled_002B0488);

// ---- test fixtures --------------------------------------------------------------
// "self": `this` has the pool's vftable, so the slot calls go to the original.
// PON_FIXTURE self: poke=0x4F000100:0x002B045C
// "pool": a pool after construction (the free-list indices and block sizes of
// 0x00183180), some free lists filled, a current block at 0x4C000040.
// PON_FIXTURE pool: poke=0x4F0001B1:0x01010101 poke=0x4F0001B8:0x01010101 poke=0x4F0001C8:0x03030303
// PON_FIXTURE pool: poke=0x4F0001F1:0x06060606 poke=0x4F000250:0x08080808 poke=0x4F0002B0:0x0A0A0A0A
// PON_FIXTURE pool: poke=0x4F0003B0:0x0C0C0C0C
// PON_FIXTURE pool: poke=0x4F0003B4:13 poke=0x4F0003B8:14 poke=0x4F0003BC:15 poke=0x4F0003C0:15
// PON_FIXTURE pool: poke=0x4F0003C4:16 poke=0x4F0003C8:16 poke=0x4F0003CC:16 poke=0x4F0003D0:16
// PON_FIXTURE pool: poke=0x4F000170:8 poke=0x4F000174:0x10 poke=0x4F000178:0x20 poke=0x4F00017C:0x30
// PON_FIXTURE pool: poke=0x4F000180:0x40 poke=0x4F000184:0x60 poke=0x4F000188:0x80 poke=0x4F00018C:0xA0
// PON_FIXTURE pool: poke=0x4F000190:0xC0 poke=0x4F000194:0x100 poke=0x4F000198:0x140 poke=0x4F00019C:0x200
// PON_FIXTURE pool: poke=0x4F0001A0:0x400 poke=0x4F0001A4:0x800 poke=0x4F0001A8:0x1000 poke=0x4F0001AC:0x2000
// PON_FIXTURE pool: poke=0x4F00012C:{0|0x4D000000} poke=0x4F000130:{0|0x4D000100} poke=0x4F00013C:{0|0x4D000300}
// PON_FIXTURE pool: poke=0x4F000158:{0|0x4D001000} poke=0x4F000168:{0|0x4D002000}
// PON_FIXTURE pool: poke=0x4D000000:0 poke=0x4D000100:0 poke=0x4D000300:0 poke=0x4D001000:0 poke=0x4D002000:0
// PON_FIXTURE pool: poke=0x4F000118:{0|0x4B000000} poke=0x4B000000:0
// PON_FIXTURE pool: poke=0x4F00011C:0x4C000040 poke=0x4F000120:0x4C002040 poke=0x4F000124:{0x4C000040|0x4C001F80|0x4C002000|0x4C002040}
// PON_FIXTURE pool: poke=0x4F0003D4:{0|3} poke=0x4F0003F0:{0|5} poke=0x4F000400:{0|2}

// ---- construction --------------------------------------------------------------------------
// The free list of a block size (an inline helper; sizes above 0x2000 do not
// occur, the original's fall-through there writes to address 0).
static inline int hkPoolMemory_getListIndex(int size) {
    if (size <= 0x8)
        return 1;
    if (size <= 0x10)
        return 2;
    if (size <= 0x20)
        return 3;
    if (size <= 0x30)
        return 4;
    if (size <= 0x40)
        return 5;
    if (size <= 0x60)
        return 6;
    if (size <= 0x80)
        return 7;
    if (size <= 0xA0)
        return 8;
    if (size <= 0xC0)
        return 9;
    if (size <= 0x100)
        return 10;
    if (size <= 0x140)
        return 11;
    if (size <= 0x200)
        return 12;
    if (size <= 0x400)
        return 13;
    if (size <= 0x800)
        return 14;
    if (size <= 0x1000)
        return 15;
    if (size <= 0x2000)
        return 16;
    return -1;
}

// Dead code of the inlined index function (the loops ask for sizes 0..0x200
// and 0x400..0x2000 only): in the first loop everything after the size-0x200
// test (0x0018330A-0x0018334E: the tests for 0x400..0x2000 and the
// `mov [0], edi` fall-through); in the second loop the results 1..12 for sizes
// up to 0x200 (each `mov eax, n; jmp`) and the fall-through
// (0x00183468-0x00183470).
// PON_TEST: conv=thiscall ret=ptr seeds=8 dead=0x0018330A-0x0018334E dead=0x00183468-0x00183470
// PON_TEST: dead=0x00183377-0x0018337C dead=0x00183386-0x0018338B dead=0x00183395-0x0018339A
// PON_TEST: dead=0x001833A4-0x001833A9 dead=0x001833B3-0x001833B8 dead=0x001833C2-0x001833C7
// PON_TEST: dead=0x001833D4-0x001833D9 dead=0x001833E6-0x001833EB dead=0x001833F8-0x001833FD
// PON_TEST: dead=0x00183407-0x0018340C dead=0x00183416-0x0018341B dead=0x00183425-0x0018342A
PON_FUNC(0x00183180) hkPoolMemory::hkPoolMemory() {
    m_referenceCount = 1;
    m_stackCurrent = NULL;
    m_stackFree = 0;
    m_stackBlock = NULL;
    m_stackData = (u8*)-1;
    for (int i = 0; i < 17; i++)
        m_numInUse[i] = 0;
    m_currentBlock = NULL;
    m_currentBlockEnd = NULL;
    m_currentPos = NULL;
    m_systemBlocks = NULL;
    for (int i = 16; i >= 0; i--)
        m_freeList[i] = NULL;
    for (int size = 0; size <= 0x200; size++) {
        int list = hkPoolMemory_getListIndex(size);
        m_smallIndex[size] = (s8)list;
        m_blockSize[list] = size;
    }
    for (int size = 0x400, i = 0; size < 0x2400; size += 0x400, i++) {
        int list = hkPoolMemory_getListIndex(size);
        m_largeIndex[i] = list;
        m_blockSize[list] = size;
    }
    m_numSystemBlocks = 0;
    m_2D8 = 0;
    m_2DC = 0;
    m_2E0 = 0;
    m_systemBlockSize = 0x2000;
    m_systemBlockOverhead = 0x40;
    setStackBuffer((void*)((u32)((u8*)this + 0x33F) & ~0xFu), 0x4000);
}

// Returns every system block.
// (The free hook is a jmp thunk: only its one argument word is compared.)
// PON_TEST: conv=thiscall ret=void poke=0x4F000118:{0|0x4B000000} poke=0x4B000000:{0|0x4B100000}
// PON_TEST: poke=0x4B100000:0 argmask=0x00182BD0:1:0 argmask=0x00182BD0:2:0 argmask=0x00182BD0:3:0
// PON_TEST: argmask=0x00182BD0:4:0
PON_FUNC(0x00182D70) hkPoolMemory::~hkPoolMemory() {
    while (m_systemBlocks) {
        u8* block = m_systemBlocks;
        m_systemBlocks = *(u8**)block;
        g_hkSystemFree_002E4708(block);
    }
}
// 0x001834F0 is the deleting destructor (global operator delete: the game
// allocates the pool with its own operator new): config/generated_functions.d.

// ---- slots 0-3: blocks with a header ----------------------------------------------------------
// Slot 0: a chunk 16 bytes larger, the header {magic, size, class} in front.
// PON_TEST: conv=thiscall args=int,int ret=ptr use=self stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00182E00) void* hkPoolMemory::allocate(int nbytes, int memClass) {
    u32* p = (u32*)allocateChunk(nbytes + 0x10, memClass);
    p[1] = nbytes;
    p[2] = memClass;
    p[0] = HK_MEMORY_MAGIC;
    return p + 4;
}

// Slot 1.
// PON_TEST: conv=thiscall args={0|0x40000110} ret=void use=self
PON_FUNC(0x00182E30) void hkPoolMemory::deallocate(void* p) {
    if (p) {
        u32* header = (u32*)p - 4;
        header[0] = HK_MEMORY_FREED;
        deallocateChunk(header, header[1] + 0x10, header[2]);
    }
}

// Slot 2: the block aligned within a larger chunk; the header in front of the
// aligned address also keeps the offset to the chunk.
// PON_TEST: conv=thiscall args={4|0x10|0x40|0x80},int,int ret=ptr use=self stub=0x00182EE0:{0x4C000000|0x4C000004|0x4C00003C}
PON_FUNC(0x00182E60) void* hkPoolMemory::alignedAllocate(int alignment, int nbytes, int memClass) {
    int total = alignment + nbytes;
    u8* chunk = (u8*)allocateChunk(total + 0x10, memClass);
    u8* p = (u8*)((u32)(chunk + alignment + 0xF) & ~(u32)(alignment - 1));
    u32* header = (u32*)p - 4;
    header[1] = total;
    header[2] = memClass;
    header[0] = HK_MEMORY_MAGIC;
    header[3] = p - chunk;
    return p;
}

// Slot 3.
// PON_TEST: conv=thiscall args={0|0x40000110} ret=void use=self
PON_FUNC(0x00182EB0) void hkPoolMemory::alignedDeallocate(void* p) {
    if (p) {
        u32* header = (u32*)p - 4;
        int memClass = header[2];
        int offset = header[3];
        int size = header[1] + 0x10;
        header[0] = HK_MEMORY_FREED;
        deallocateChunk((u8*)p - offset, size, memClass);
    }
}

// ---- slots 4 / 5: chunks -------------------------------------------------------------------------
static inline int hkPoolMemory_listOf(const hkPoolMemory* pool, int nbytes) {
    if (nbytes <= 0x200)
        return pool->m_smallIndex[nbytes];
    return pool->m_largeIndex[(nbytes - 1) >> 10];
}

// Slot 4: from the free list of the size; an empty list of small blocks is
// refilled with up to 0x100 bytes of blocks from the current system block (a
// new one when it is used up), a list of big blocks with a whole new system
// block. Chunks above 0x2000 bytes come from the system allocator.
// PON_TEST: conv=thiscall args={1|8|0x18|0x41|0xA0|0x100|0x200|0x201|0x800|0x1800|0x2000|0x2001} ret=ptr
// PON_TEST: use=pool seeds=256 stub=0x00182BC0:{0x4A000000|0x4A100000}
PON_FUNC(0x00182EE0) void* hkPoolMemory::allocateChunk(int nbytes, int) {
    if (nbytes > 0x2000)
        return g_hkSystemMalloc_002E4704(nbytes, 0x40);
    int list = hkPoolMemory_listOf(this, nbytes);
    m_numInUse[list]++;
    void* p = m_freeList[list];
    if (p) {
        m_freeList[list] = *(void**)p;
        return p;
    }
    int blockSize = m_blockSize[list];
    if (nbytes <= 0x200) {
        if (m_currentPos + blockSize > m_currentBlockEnd) {
            u8* block = (u8*)g_hkSystemMalloc_002E4704(0x2040, 0x40);
            *(u8**)block = m_systemBlocks;
            m_systemBlocks = block;
            block += 0x40;
            m_currentBlock = block;
            m_currentPos = block;
            m_currentBlockEnd = block + 0x2000;
            m_numSystemBlocks++;
        }
        u8* result = m_currentPos;
        m_currentPos = result + blockSize;
        int inUse = m_numInUse[list];
        for (int total = blockSize; total < 0x100; total += blockSize) {
            u8* q = m_currentPos;
            if (q + blockSize >= m_currentBlockEnd)
                break;
            m_numInUse[list]--;
            *(void**)q = m_freeList[list];
            m_freeList[list] = q;
            m_currentPos = q + blockSize;
        }
        m_numInUse[list] = inUse;
        return result;
    }
    u8* block = (u8*)g_hkSystemMalloc_002E4704(0x2040, 0x40);
    if (m_systemBlocks) {
        *(u8**)block = *(u8**)m_systemBlocks;
        *(u8**)m_systemBlocks = block;
    } else {
        *(u8**)block = NULL;
        m_systemBlocks = block;
    }
    m_numSystemBlocks++;
    int inUse = m_numInUse[list];
    u8* result = block + 0x40;
    for (int total = blockSize; total < 0x2000; total += blockSize) {
        u8* q = result + total;
        m_numInUse[list]--;
        *(void**)q = m_freeList[list];
        m_freeList[list] = q;
    }
    m_numInUse[list] = inUse;
    return result;
}

// Slot 5: back onto the free list of its size (or to the system).
// PON_TEST: conv=thiscall args={0|0x40000100},{1|8|0x41|0x200|0x201|0x2000|0x2001},int ret=void use=pool
PON_FUNC(0x001830A0) void hkPoolMemory::deallocateChunk(void* p, int nbytes, int) {
    if (!p)
        return;
    if (nbytes > 0x2000) {
        g_hkSystemFree_002E4708(p);
        return;
    }
    int list = hkPoolMemory_listOf(this, nbytes);
    m_numInUse[list]--;
    *(void**)p = m_freeList[list];
    m_freeList[list] = p;
}

// ---- slots 6 / 7: statistics -------------------------------------------------------------------
// Slot 6: statistics are compiled out.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00182DE0) void hkPoolMemory::printStatistics(hkOstream* os) {
    os->printf(g_hkPoolStatsDisabled_002B0488);
}

// Slot 7: the system bytes and the bytes of the chunks in use.
// PON_TEST: conv=thiscall args=ptr ret=void use=pool poke=0x4F0003E4:{0|0x2000} poke=0x4F0003E8:{0|0x40}
PON_FUNC(0x001830F0) void hkPoolMemory::calculateStatistics(hkMemoryStatistics& stats) {
    stats.m_08 = m_2DC;
    stats.m_0C = m_2E0;
    s32 used = 0;
    for (int i = 1; i < 17; i++)
        used += m_numInUse[i] * m_blockSize[i];
    stats.m_allocated = (m_systemBlockSize + m_systemBlockOverhead) * m_numSystemBlocks;
    stats.m_used = used;
}
