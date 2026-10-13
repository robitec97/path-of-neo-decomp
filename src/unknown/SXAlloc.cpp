// SXAlloc.cpp - the engine's memory manager: allocator lock, per-thread heap
// selection, deferred frees, and the global operator new/delete.
// See SXAlloc.h for what is known and what is hypothesis.
#include "SXAlloc.h"

#include <pon/crt.h>
#include <xbox/xapi.h>
#include <xbox/xboxkrnl.h>

#include "RimTrace.h"

PON_REF(0x002F2DC8, &g_heaps);
PON_REF(0x00046AC8, &SXAlloc_Alloc);
PON_REF(0x000468FE, &SXAlloc_Free);

extern "C" void* realloc(void* p, unsigned int size);

// ---- data ------------------------------------------------------------------
// Per-thread state, indexed by SXAlloc_ThreadSlot(): 0 = main thread, 1 = any other.
PON_DATA(0x002CEDF4) static s32 s_threadHeap[2] = {-1, -1};        // -1: system heap (malloc)
PON_DATA(0x002CEDFC) static u8 s_threadHeapFlag[2] = {1, 1};
PON_DATA(0x002CEE00) static s32 s_threadHeapOffset[2] = {-1, -1};
PON_DATA(0x002CEE08) static DWORD s_mainThreadId = 0x42424242;       // 'BBBB': not recorded yet
PON_DATA(0x002CEE46) static bool s_warnAllocFailed = true;          // one-shot warnings (trace compiled out)
PON_DATA(0x002CEE47) static bool s_warnAllocAtFailed = true;

PON_DATA(0x002F2D58) static SXPendingFree* s_pendingHead;
PON_DATA(0x002F2D5C) static SXPendingFree* s_pendingTail;
PON_DATA(0x002F2D68) static RTL_CRITICAL_SECTION s_cs;
PON_DATA(0x002F2D85) static bool s_inSystemAlloc;                    // set around malloc/free calls
PON_DATA(0x002F2D88) static u8 s_skipClear[2];                       // skip zero-fill of the next allocation
PON_DATA(0x002F2D94) bool g_sxUsePhysicalAlloc;                     // system allocations via XPhysicalAlloc
PON_DATA(0x002F2DA0) static bool s_2F2DA0;
PON_DATA(0x002F2DA1) static bool s_2F2DA1;
PON_DATA(0x002F2DA4) static s32 s_2F2DA4;
PON_DATA(0x002F2DA8) static s32 s_2F2DA8;
PON_DATA(0x002F2DB0) static s32 s_systemAllocCount;                 // live malloc'd blocks
PON_DATA(0x002F2DBC) static bool s_2F2DBC;
PON_DATA(0x002F2DBD) static bool s_csInitialized;
PON_DATA(0x002F2DC0) static u32 s_2F2DC0;                           // HEAP_STREAMDATA range check (offset)
PON_DATA(0x002F2DC4) static u32 s_2F2DC4;                           // HEAP_STREAMDATA range check (size)
PON_DATA(0x002F2EEC) static s32 s_2F2EEC;

// ---- lock ----------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0004650E) SXAlloc_CriticalSection::SXAlloc_CriticalSection() {
    if (!s_csInitialized) {
        RtlInitializeCriticalSection(&s_cs);
        s_csInitialized = true;
    }
    RtlEnterCriticalSection(&s_cs);
}

// Inlined into every user; the original also has an out-of-line copy (0x00046540)
// that only the C++ unwind tables reference. `used` makes clang emit one too.
inline __attribute__((used)) SXAlloc_CriticalSection::~SXAlloc_CriticalSection() {
    RtlLeaveCriticalSection(&s_cs);
}

// ---- threads -------------------------------------------------------------------
// PON_TEST: ret=void
PON_FUNC(0x000464E3) void SXAlloc_RecordMainThread() {
    s_mainThreadId = GetCurrentThreadId();
}

// PON_TEST: ret=int poke=0x002CEE08:{0x42424242|7|0}
PON_FUNC(0x000464EE) int SXAlloc_ThreadSlot() {
    if (s_mainThreadId != 0x42424242 && s_mainThreadId != GetCurrentThreadId())
        return 1;
    return 0;
}

// PON_TEST: args={-1|0|1|2|3|4|5},bool ret=void
PON_FUNC(0x0004655D) void SXAlloc_SetThreadHeap(int heap, u8 flag) {
    SXAlloc_CriticalSection lock;
    if (heap == -1 || g_heaps[heap].m_isSetup != 0) {
        s_threadHeapFlag[SXAlloc_ThreadSlot()] = flag;
        s_threadHeap[SXAlloc_ThreadSlot()] = heap;
    }
}

// PON_TEST: args=int ret=void
PON_FUNC(0x000465A7) void SXAlloc_SetThreadHeapOffset(s32 offset) {
    SXAlloc_CriticalSection lock;
    s_threadHeapOffset[SXAlloc_ThreadSlot()] = offset;
}

// PON_TEST: ret=int
PON_FUNC(0x000465CF) s32 SXAlloc_GetThreadHeap() {
    SXAlloc_CriticalSection lock;
    return s_threadHeap[SXAlloc_ThreadSlot()];
}

// PON_TEST: ret=void
PON_FUNC(0x000465F6) void SXAlloc_SkipNextClear() {
    s_skipClear[SXAlloc_ThreadSlot()] = 1;
}

// ---- heaps ---------------------------------------------------------------------
// PON_TEST: conv=thiscall args=int ret=int
PON_FUNC(0x000464CB) BOOL CSX3Heap::Contains(u32 address) const {
    return address > m_pool && address < m_poolLast;
}

// PON_TEST: args={0|1|2|3|4} ret=int
PON_FUNC(0x00046603) u32 SXAlloc_GetHeap1C(int heap) {
    SXAlloc_CriticalSection lock;
    return g_heaps[heap].m_capacity;
}

// Which heap owns an address; heaps are searched in the order 0, 3, 4, 1, 2.
// PON_TEST: args=int ret=int
PON_FUNC(0x0004662D) int SXAlloc_HeapFromAddress(u32 address) {
    SXAlloc_CriticalSection lock;
    int order[5] = {0, 3, 4, 1, 2};
    for (int i = 0; i < 5; i++) {
        if (g_heaps[order[i]].Contains(address))
            return order[i];
    }
    return -1;
}

// ---- deferred frees ------------------------------------------------------------
// PON_TEST: ret=void poke=0x002F2D58:{0|0x40000100}
PON_FUNC(0x0004648D) void SXAlloc_FreeOnePending() {
    SXPendingFree* entry = s_pendingHead;
    if (entry) {
        s_pendingHead = entry->next;
        if (s_pendingHead)
            s_pendingHead->prev = NULL;
        else
            s_pendingTail = NULL;
        g_pfnFree(entry);
    }
}

// PON_TEST: ret=void poke=0x002F2D58:{0|0x40000100} execute=0x0004648D
PON_FUNC(0x000464BA) void SXAlloc_FreeAllPending() {
    while (s_pendingHead)
        SXAlloc_FreeOnePending();
}

// ---- misc ----------------------------------------------------------------------
// PON_TEST: ret=bool
PON_FUNC(0x00046552) bool SXAlloc_Get2F2DBC() {
    return s_2F2DBC;
}

// Takes and releases the allocator lock.
// PON_TEST: ret=void
PON_FUNC(0x000468BE) void SXAlloc_Sync() {
    SXAlloc_CriticalSection lock;
}

// PON_TEST: ret=void poke=0x002F2DA8:int
PON_FUNC(0x000468D4) void SXAlloc_Reset2F2DA4() {
    SXAlloc_CriticalSection lock;
    s_2F2DA4 = 0;
    if (s_2F2DA8 < 0)
        s_2F2DA8 = 0;
}

// PON_TEST: ret=void poke=0x002F2EEC:{0|1}
PON_FUNC(0x00046A5A) void SXAlloc_46A5A() {
    if (s_2F2EEC)
        SXAlloc_46A1A(4);
}

// ---- allocation ----------------------------------------------------------------
// Allocates from the current thread's heap, falling back to the system heap.
// The block is zero-filled unless SXAlloc_SkipNextClear() was called.
// PON_TEST: args={0|1|16|100|0x1000},ptr,int,ptr,int ret=ptr
PON_FUNC(0x00046AC8) void* SXAlloc_Alloc(u32 size, const char* name, int a3, const char* file, int line) {
    SXAlloc_CriticalSection lock;
    if (size == 0)
        size = 0x10;
    void* p;
    if (SXAlloc_GetThreadHeap() == -1 || (p = SXAlloc_HeapAlloc(size)) == NULL) {
        s_inSystemAlloc = true;
        p = malloc(size);
        s_systemAllocCount++;
        s_inSystemAlloc = false;
    }
    if (p == NULL) {
        Stub_000187A3(1);
        RimTrace("Out of memory: Failed allocating %d bytes for \"%s\" on line %d in file %s\n", size, name, line,
                 file);
    } else if (s_skipClear[SXAlloc_ThreadSlot()]) {
        s_skipClear[SXAlloc_ThreadSlot()] = 0;
    } else {
        memset(p, 0, size);
    }
    SXAlloc_Reset2F2DA4();
    return p;
}

// PON_TEST: args={0|0x40000100},int ret=void
PON_FUNC(0x000468FE) void SXAlloc_Free(void* p, int a2) {
    SXAlloc_CriticalSection lock;
    if (p) {
        int heap = SXAlloc_HeapFromAddress((u32)p);
        if (heap == -1) {
            s_inSystemAlloc = true;
            free(p);
            s_systemAllocCount--;
            s_inSystemAlloc = false;
        } else {
            g_heaps[heap].release(p);
        }
    }
}

// Allocates from the current thread's heap: at the requested offset if one
// was set (SXAlloc_SetThreadHeapOffset), otherwise anywhere in the heap.
// The repeated SXAlloc_GetThreadHeap() calls on failure are the arguments of
// a trace that is compiled out; the calls themselves remain.
// PON_TEST: args={0|16|0x1000} ret=ptr poke=0x002CEE00:{-1|0|0x40} poke=0x002F2DC0:{0|0x100} poke=0x002F2DC4:{0|0x100000} out=0x000479AE:1 out=0x00047A93:2 seeds=512
PON_FUNC(0x000466E9) void* SXAlloc_HeapAlloc(u32 size) {
    SXAlloc_CriticalSection lock;
    void* p;
    if (s_threadHeapOffset[SXAlloc_ThreadSlot()] != -1) {
        u32 base = g_heaps[SXAlloc_GetThreadHeap()].m_pool;
        u32 address = s_threadHeapOffset[SXAlloc_ThreadSlot()] + base;
        bool ok = g_heaps[SXAlloc_GetThreadHeap()].captureAt(address, size, &p) != 0;
        if (!ok && s_warnAllocAtFailed) {
            s_warnAllocAtFailed = false;
            SXAlloc_GetThreadHeap();
        }
        s_threadHeapOffset[SXAlloc_ThreadSlot()] = -1;
        if (ok) {
            int heap = SXAlloc_GetThreadHeap();
            if (s_2F2DC0 != 0 && heap == 1) {
                u32 high = (u32)p + size;
                u32 low = s_2F2DC0 + g_heaps[1].m_pool;
                if (high >= low && high < low + s_2F2DC4)
                    RimTrace("HEAP_STREAMDATA - TestAddressRange() - allocation high crosses over low by %d bytes\n",
                             high - low);
            }
        }
        SXAlloc_SetThreadHeap(-1, 1);
    } else if (!g_heaps[SXAlloc_GetThreadHeap()].capture(size, &p)) {
        if (s_threadHeapFlag[SXAlloc_ThreadSlot()] && s_warnAllocFailed) {
            s_warnAllocFailed = false;
            SXAlloc_GetThreadHeap();
        }
    }
    return p;
}

// PON_TEST: args={0|1|2|3|4},int,int,int ret=void
PON_FUNC(0x0004669F) void SXAlloc_InitHeap(int heap, int size, int count, int align) {
    SXAlloc_CriticalSection lock;
    g_heaps[heap].CSX3Heap::setup(heap, size, count, align);
}

// PON_TEST: args=int ret=void poke=0x002F2DA1:{0|1}
PON_FUNC(0x0004682F) void SXAlloc_4682F(u32 used) {
    SXAlloc_CriticalSection lock;
    int space = (int)SXAlloc_GetHeap1C(1) - (int)used;
    if (space > 0x2000 && !s_2F2DA1) {
        SXAlloc_SetThreadHeap(1, 1);
        SXAlloc_SetThreadHeapOffset(used + 0x40);
        int size = space - 0x80;
        SXAlloc_InitHeap(0, size, size / 0x100, 0x40);
        SXAlloc_SetThreadHeap(-1, 1);
        s_2F2DA1 = true;
    }
}

// PON_TEST: args=int,int,int,{-1|0|1|4},{0|0x40} ret=ptr
PON_FUNC(0x00046989) void* SXAlloc_MemAlignInHeap(int a1, u32 size, int name, int heap, s32 offset) {
    SXAlloc_CriticalSection lock;
    SXAlloc_SetThreadHeap(heap, 1);
    if (offset != 0)
        SXAlloc_SetThreadHeapOffset(offset);
    void* p = g_pfnMemAlign(0x40, size, (const char*)name);
    SXAlloc_SetThreadHeap(-1, 1);
    return p;
}

// PON_TEST: args={0|1|2|3|4} ret=void
PON_FUNC(0x00046A1A) void SXAlloc_46A1A(int heap) {
    SXAlloc_CriticalSection lock;
    g_heaps[heap].CSX3Heap::shutdown();
}

// PON_TEST: ret=void poke=0x002F2DA0:{0|1} poke=0x002F2DA1:{0|1}
PON_FUNC(0x00046A6C) void SXAlloc_46A6C() {
    SXAlloc_CriticalSection lock;
    if (s_2F2DA0) {
        SXAlloc_46A1A(3);
        s_2F2DA0 = false;
    }
    if (s_2F2DA1) {
        SXAlloc_46A1A(0);
        s_2F2DA1 = false;
    }
}

// Warns (RIMTRACE "horelort") when a caller did not name its allocation.
// PON_TEST: args={0|16|100},str:Unknown|SX3Collide ret=ptr
PON_FUNC(0x00046B8A) void* SXAlloc_AllocNamed(u32 size, const char* name) {
    SXAlloc_CriticalSection lock;
    if (strcmp(name, "Unknown") == 0)
        RimTrace("horelort\n");
    return SXAlloc_Alloc(size, name, 0, 0, 0);
}

// System-heap realloc; a zero size returns NULL without freeing the block.
// PON_TEST: args=ptr,{0|16|0x1000} ret=ptr
PON_FUNC(0x00046D17) void* SXAlloc_Realloc(void* p, u32 size) {
    SXAlloc_CriticalSection lock;
    if (size == 0)
        return NULL;
    s_inSystemAlloc = true;
    void* result = realloc(p, size);
    s_inSystemAlloc = false;
    return result;
}

// System-heap allocation for SXAlloc_MemAlign: physical memory (page aligned)
// when enabled, else malloc. The original compiler passed `size` in EDI
// (whole-program optimisation); see config/custom_conventions.tsv.
// PON_TEST: args={0|16|0x1000} ret=ptr poke=0x002F2D94:{0|1}
PON_FUNC(0x00046BEE) void* SXAlloc_SystemAlloc(u32 size) {
    if (!g_sxUsePhysicalAlloc)
        return malloc(size);
    void* p = XPhysicalAlloc(size, 0xFFFFFFFF, 0x1000, PAGE_READWRITE);
    if (p == NULL)
        return NULL;
    if (s_skipClear[SXAlloc_ThreadSlot()])
        s_skipClear[SXAlloc_ThreadSlot()] = 0;
    else
        memset(p, 0, size);
    return p;
}

// Aligned allocation: from the current thread's heap if its alignment matches,
// else from the system heap.
// PON_TEST: args={0|16|0x40|0x1000},{0|16|0x1000},ptr ret=ptr seeds=256
PON_FUNC(0x00046C44) void* SXAlloc_MemAlign(u32 align, u32 size, const char* name) {
    SXAlloc_CriticalSection lock;
    void* p = NULL;
    if (size != 0) {
        if (SXAlloc_GetThreadHeap() != -1) {
            if (align == g_heaps[SXAlloc_GetThreadHeap()].m_align) {
                p = SXAlloc_HeapAlloc(size);
            } else {
                SXAlloc_GetThreadHeap();  // arguments of a compiled-out trace
                SXAlloc_GetThreadHeap();
            }
        }
        if (p == NULL) {
            p = SXAlloc_SystemAlloc(size);
            s_systemAllocCount++;
            if (p == NULL) {
                Stub_000187A3(1);
                RimTrace("Out of memory: Failed memaligning %d bytes for \"%s\"\n", size, name);
            }
        }
        if (p != NULL) {
            if (s_skipClear[SXAlloc_ThreadSlot()])
                s_skipClear[SXAlloc_ThreadSlot()] = 0;
            else
                memset(p, 0, size);
        }
    }
    SXAlloc_Reset2F2DA4();
    return p;
}

// ---- global operators ------------------------------------------------------------
// The source line is accepted but not passed on.
// PON_TEST: args=int,ptr,int ret=ptr
PON_FUNC(0x00046D5B) void* operator new(unsigned int size, const char* file, int line) {
    return SXAlloc_Alloc(size, file, 1, 0, 0);
}

// PON_TEST: args=int ret=ptr
PON_FUNC(0x00046D72) void* operator new(unsigned int size) {
    return SXAlloc_Alloc(size, "new", 1, 0, 0);
}

// The platform interface's free callback.
// PON_TEST: args=ptr ret=void
PON_FUNC(0x0004696D) void SXAlloc_FreeCallback(void* p) {
    SXAlloc_Free(p, 0);
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x0004697B) void operator delete(void* p) {
    SXAlloc_Free(p, 1);
}
