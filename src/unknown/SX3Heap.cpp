// SX3Heap.cpp - CSX3Heap, the pool allocator behind SXAlloc's five heaps
// (0x00047391-0x00047C55, between the SX3Collide code and SX3Player).
// See SX3Heap.h for the data layout and what is known and what is hypothesis.
#include "SX3Heap.h"

#include <pon/crt.h>

#include "RimTrace.h"
#include "SXAlloc.h"

// Rounds up to a multiple of align (unsigned). Owned by another file.
u32 AlignUpU32(u32 value, u32 align);
PON_REF(0x00170432, &AlignUpU32);

// Changes the protection of a physical memory range: PAGE_READWRITE, or with
// writeCombine PAGE_READWRITE | PAGE_NOCACHE | PAGE_WRITECOMBINE (0x604), via
// the XAPI function at 0x0017C15B. Name is a hypothesis.
void SetPhysicalWriteCombine(u32 address, u32 size, bool writeCombine);
PON_REF(0x001608A3, &SetPhysicalWriteCombine);

#ifdef PON_PORT
extern "C" void __stdcall OutputDebugStringA(const char* text);   // port diagnostic in release() below
extern "C" int sprintf(char* out, const char* format, ...);
#endif

// ---- test fixtures --------------------------------------------------------------
// `this` is 0x4F000100 in the harness. "holes": six hole records at 0x4E000000
// whose links only point forward (no cycles), blocks at 0x4D00x000 / 0x4D00x040.
// PON_FIXTURE holes: poke=0x4F00012C:0x4E000000 poke=0x4F000130:small
// PON_FIXTURE holes: poke=0x4F000134:{-1|0|1|2} poke=0x4F000138:{-1|0|1|2|3|4|5} poke=0x4F00013C:{-1|0|1|2|3|4|5}
// PON_FIXTURE holes: poke=0x4E000000:{0x4D000000|0x4D000040} poke=0x4E000004:{0x40|0x80|0x1000} poke=0x4E000008:{-1|1|2}
// PON_FIXTURE holes: poke=0x4E00000C:{0x4D001000|0x4D001040} poke=0x4E000010:{0x40|0x80|0x1000} poke=0x4E000014:{-1|2|3}
// PON_FIXTURE holes: poke=0x4E000018:{0x4D002000|0x4D002040} poke=0x4E00001C:{0x40|0x80|0x1000} poke=0x4E000020:{-1|3|4}
// PON_FIXTURE holes: poke=0x4E000024:{0x4D003000|0x4D003040} poke=0x4E000028:{0x40|0x80|0x1000} poke=0x4E00002C:{-1|4|5}
// PON_FIXTURE holes: poke=0x4E000030:{0x4D004000|0x4D004040} poke=0x4E000034:{0x40|0x80|0x1000} poke=0x4E000038:{-1|5}
// PON_FIXTURE holes: poke=0x4E00003C:{0x4D005000|0x4D005040} poke=0x4E000040:{0x40|0x80|0x1000} poke=0x4E000044:-1
// "state": a set-up heap whose pool is 0x4D000000-0x4D00FFFF.
// "vptr": the object's vftable is CSX3Heap's (virtual calls reach the original methods).
// PON_FIXTURE vptr: poke=0x4F000100:0x002840FC
// PON_FIXTURE state: use=vptr poke=0x4F000104:{0|1|1|1} poke=0x4F000110:{4|0x40} poke=0x4F000114:0x4D000000
// PON_FIXTURE state: poke=0x4F000118:0x4D00FFFF poke=0x4F00011C:{0x100|0x10000} poke=0x4F000120:{0|0x80|0xFF00}
// PON_FIXTURE state: poke=0x4F000124:{0|4|8} poke=0x4F000128:{0|4} poke=0x4F000140:{0|0x100} poke=0x4F000144:{0|2|8}

// ---- hole records ---------------------------------------------------------------
// PON_TEST: conv=thiscall args={0xFFF|0x1000|0x10FF|0x1100|0} ret=int
// PON_TEST: poke=0x4F000100:{0x1000|0} poke=0x4F000104:{0x100|0}
PON_FUNC(0x00047391) BOOL SX3HeapHole::Contains(u32 address) {
    if (address < start || address >= start + size)
        return FALSE;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr
PON_FUNC(0x000473AE) SX3HeapHole& SX3HeapHole::operator=(const SX3HeapHole& other) {
    if (this != &other) {
        start = other.start;
        size = other.size;
        next = other.next;
    }
    return *this;
}

// ---- construction ---------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000473CB) CSX3Heap::CSX3Heap() {
    m_id = -1;
    m_holeHead = -1;
    m_holeTail = -1;
    m_isSetup = 0;
    m_shutdownPending = 0;
    m_align = 0;
    m_pool = 0;
    m_poolLast = 0;
    m_capacity = 0;
    m_used = 0;
    m_maxAllocs = 0;
    m_allocCount = 0;
    m_holes = NULL;
    m_holeCount = 0;
    m_freeRecord = 0;
    m_peakUsed = 0;
    m_peakAllocs = 0;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004740C) CSX3Heap::~CSX3Heap() {
    RimTrace("CSX3Heap::~CSX3Heap():  Heap has been destroyed!\n");
}

// ---- hole list --------------------------------------------------------------------
// Unlinks hole `index` (whose predecessor is `prev`, -1 = head), copies it to
// *out and returns its record to the unused list.
// PON_TEST: conv=thiscall args={0|1|2|3|4|5},{-1|0|1|2},ptr ret=int use=holes execute=0x000473AE
PON_FUNC(0x0004741E) BOOL CSX3Heap::unlinkHole(s32 index, s32 prev, SX3HeapHole* out) {
    SX3HeapHole* hole = &m_holes[index];
    *out = *hole;
    if (prev != -1)
        m_holes[prev].next = hole->next;
    else
        m_holeHead = hole->next;
    hole->next = m_freeRecord;
    m_freeRecord = index;
    hole->start = 0;
    hole->size = 0;
    if (m_holeTail == index)
        m_holeTail = prev;
    m_holeCount--;
    return TRUE;
}

// PON_TEST: args=int,{1|4|0x40|0x1000} ret=int
PON_FUNC(0x00047480) u32 SX3Heap_AlignDown(u32 value, u32 align) {
    if (value % align != 0)
        value -= value % align;
    return value;
}

// PON_TEST: args=int,{1|4|0x40|0x1000|-4} ret=int
PON_FUNC(0x00047495) s32 SX3Heap_AlignUp(s32 value, s32 align) {
    if (value % align != 0)
        value = value - value % align + align;
    return value;
}

// PON_TEST: args={0|1|0x40|0x41|0x1000|0x4D000040},{0|4|0x40} ret=int
PON_FUNC(0x000474AD) BOOL SX3Heap_IsAligned(u32 value, u32 align) {
    if (align == 0)
        return value == 0;
    if (value == 0)
        return TRUE;
    return value % align == 0;
}

// Inserts a free block, keeping the list sorted by size. A hole adjacent to an
// existing one is merged with it (the old hole is unlinked and the combined
// block re-added).
// PON_TEST: conv=thiscall ret=int seeds=256 use=holes execute=0x000473AE out=0x0004741E:2:{0x4D000000|0x4D001000|0x4D000040|-1|0} stub=0x0004741E:{0|1|1|1}
// PON_TEST: args={0x4D000040|0x4D000080|0x4D000000|0x4D001080|0x4D010000},{0x40|0x80|0x1000}
PON_FUNC(0x000475B4) BOOL CSX3Heap::addHole(u32 start, u32 size) {
    s32 prev = -1;
    s32 insertPrev = -1;
    s32 insertAt = -1;
    s32 i;
    for (i = m_holeHead; i != -1; i = m_holes[i].next) {
        SX3HeapHole* hole = &m_holes[i];
        if (start + size == hole->start || start == hole->start + hole->size)
            break;
        if (insertAt == -1 && hole->size > size) {
            insertPrev = prev;
            insertAt = i;
        }
        prev = i;
    }

    if (i != -1) {
        SX3HeapHole adjacent;
        if (!unlinkHole(i, prev, &adjacent)) {
            RimTrace("CSX3Heap::addHole():  Failed to remove combine hole!\n");
            return FALSE;
        }
        if (addHole(adjacent.start < start ? adjacent.start : start, size + adjacent.size))
            return TRUE;
        RimTrace("CSX3Heap::addHole():  Could not add combined hole!\n");
        if (!addHole(adjacent.start, adjacent.size))
            RimTrace("CSX3Heap::addHole():  Could not add old hole, either!\n");
        return FALSE;
    }

    SX3HeapHole hole(start, size, insertAt);
    if (insertAt == -1) {
        if (prev != -1)
            m_holes[prev].next = m_freeRecord;
        m_holeTail = m_freeRecord;
    } else if (insertPrev != -1) {
        m_holes[insertPrev].next = m_freeRecord;
    }
    if (insertAt == m_holeHead)
        m_holeHead = m_freeRecord;
    s32 nextFree = m_holes[m_freeRecord].next;
    m_holes[m_freeRecord] = hole;
    m_holeCount++;
    m_freeRecord = nextFree;
    return TRUE;
}

// Takes the smallest hole of at least `size` bytes out of the list.
// PON_TEST: conv=thiscall args={0x40|0x41|0x80|0x1000|0x2000},ptr ret=int use=holes
PON_FUNC(0x00047709) BOOL CSX3Heap::removeHole(u32 size, SX3HeapHole* out) {
    s32 prev = -1;
    s32 i;
    for (i = m_holeHead; i != -1; i = m_holes[i].next) {
        if (m_holes[i].size >= size)
            break;
        prev = i;
    }
    if (i == -1) {
        RimTrace("CSX3Heap::removeHole():  Could not find large enough hole!\n");
        return FALSE;
    }
    if (!unlinkHole(i, prev, out)) {
        RimTrace("CSX3Heap::removeHole():  Could not remove hole!\n");
        return FALSE;
    }
    return TRUE;
}

// Takes the smallest hole of at least `size` bytes that contains `address`.
// PON_TEST: conv=thiscall ret=int use=holes execute=0x00047391
// PON_TEST: args={0x4D000000|0x4D000040|0x4D001000|0x4D001050|0x4D010000},{0x40|0x80|0x1000},ptr
PON_FUNC(0x0004776D) BOOL CSX3Heap::removeHoleAt(u32 address, u32 size, SX3HeapHole* out) {
    s32 prev = -1;
    s32 i;
    for (i = m_holeHead; i != -1; i = m_holes[i].next) {
        SX3HeapHole* hole = &m_holes[i];
        if (hole->size >= size && hole->Contains(address) == TRUE)
            break;
        prev = i;
    }
    if (i == -1) {
        RimTrace("CSX3Heap::removeHoleAt():  Could not find large enough hole that contains target address!\n");
        return FALSE;
    }
    if (!unlinkHole(i, prev, out)) {
        RimTrace("CSX3Heap::removeHole():  Could not remove hole!\n");
        return FALSE;
    }
    return TRUE;
}

// ---- setup / shutdown ---------------------------------------------------------
// PON_TEST: conv=thiscall ret=int seeds=256 use=vptr poke=0x4F000104:{0|0|0|1}
// PON_TEST: args={0|1|2|3},{0|0x100|0x1000|0x10000},{0|1|4|16|0x100},{0|2|4|0x40|0x80}
// PON_TEST: execute=0x00047480,0x00047495,0x00170432
PON_FUNC(0x000477E3) BOOL CSX3Heap::setup(s32 id, u32 size, u32 count, u32 align) {
    BOOL result = FALSE;
    const char* error;
    if (m_isSetup == 1)
        return TRUE;
    if (align < 4) {
        RimTrace("CSX3Heap::setup():  Align factor must be %i or greater!\n", 4);
        return FALSE;
    }
    if (size == 0) {
        RimTrace("CSX3Heap::setup():  Cannot setup Heap for 0 bytes!\n");
        return FALSE;
    }
    if (count == 0) {
        RimTrace("CSX3Heap::setup():  Cannot setup Heap for 0 allocations!\n");
        return FALSE;
    }

    m_id = id;
    m_align = align;
    m_maxAllocs = count;
    g_sxUsePhysicalAlloc = true;
    u8* pool = (u8*)g_pfnMemAlign(align, size, "SX3Heap");
    g_sxUsePhysicalAlloc = false;
    if (pool == NULL) {
        error = "CSX3Heap::setup():  Could not allocate memory pool!\n";
    } else {
        m_pool = (u32)pool;
        m_poolLast = (u32)pool + size - 1;
        m_capacity = size;
        memset(pool, 0, size);
        u32 recordBytes = m_maxAllocs * sizeof(SX3HeapHole);
        if (m_capacity < recordBytes) {
            error = "CSX3Heap::setup():  Pool too small for recordkeeping!\n";
        } else {
            m_holes = (SX3HeapHole*)pool;
            for (u32 i = 0; i < m_maxAllocs; i++) {
                m_holes[i].start = 0;
                m_holes[i].size = 0;
                m_holes[i].next = i == count - 1 ? -1 : (s32)(i + 1);
            }
            m_holeHead = -1;
            m_holeTail = -1;
            m_freeRecord = 0;
            m_used = 0;
            m_allocCount = 0;
            m_holeCount = 0;
            m_capacity = SX3Heap_AlignDown(m_capacity - recordBytes, m_align);
            if (m_capacity <= m_align) {
                error = "CSX3Heap::setup():  After space for recordkeeping, pool is too small for even 1 allocation!\n";
            } else if (!addHole(AlignUpU32((u32)pool + recordBytes, m_align), m_capacity)) {
                error = "CSX3Heap::setup():  Could not add initial hole!\n";
            } else {
                m_peakUsed = 0;
                m_peakAllocs = 0;
                m_shutdownPending = 0;
                m_isSetup = 1;
                result = TRUE;
                goto protect;
            }
        }
    }
    RimTrace(error);
    shutdown();

protect:
    // The pool's pages, through the uncached 0x80000000 view of physical memory.
    SetPhysicalWriteCombine(((m_pool & 0x7FFFFFFF) & ~0xFFFu) | 0x80000000, SX3Heap_AlignUp(m_capacity, 0x1000),
                            id == 2);
    return result;
}

// Frees the pool once no allocation is outstanding; otherwise only marks the
// heap so that the last release() shuts it down.
// PON_TEST: conv=thiscall ret=int use=vptr poke=0x4F000128:{0|1} poke=0x4F000114:{0|0x4D000000}
// PON_TEST: poke=0x4F000104:{0|1|2} poke=0x4F000120:{0|0x40}
PON_FUNC(0x000474F4) BOOL CSX3Heap::shutdown() {
    if (m_allocCount != 0) {
        m_shutdownPending = 1;
        if (m_used != 0)
            RimTrace("CSX3Heap::shutdown():  Possible leak of %i bytes found!\n", m_used);
        return TRUE;
    }
    m_holes = NULL;
    if (m_pool != 0) {
        s32 heap = SXAlloc_GetThreadHeap();
        SXAlloc_SetThreadHeap(-1, 1);
        SXAlloc_Free((void*)m_pool, 0);
        SXAlloc_SetThreadHeap(heap, 1);
        m_pool = 0;
    }
    m_poolLast = 0;
    if (m_isSetup == 1) {
        if (m_used != 0)
            RimTrace("CSX3Heap::shutdown():  Leak of %i bytes found!\n", m_used);
        else
            RimTrace("CSX3Heap::shutdown():  No Heap leaks detected!\n");
    }
    m_id = -1;
    m_holeHead = -1;
    m_holeTail = -1;
    m_align = 0;
    m_capacity = 0;
    m_used = 0;
    m_maxAllocs = 0;
    m_allocCount = 0;
    m_holeCount = 0;
    m_freeRecord = 0;
    m_peakUsed = 0;
    m_peakAllocs = 0;
    m_isSetup = 0;
    this->~CSX3Heap();
    return TRUE;
}

// ---- allocation -----------------------------------------------------------------
// PON_TEST: conv=thiscall args={0|0x10|0x40|0x100|0x1000|0xFFFFFFC0},ptr ret=int seeds=256
// PON_TEST: use=state execute=0x00170432 out=0x00047709:1
PON_FUNC(0x000479AE) BOOL CSX3Heap::capture(u32 size, void** out) {
    BOOL result = FALSE;
    SX3HeapHole hole;
    if (!m_isSetup)
        return FALSE;
    *out = NULL;
    u32 align = m_align;
    u32 total = AlignUpU32(size, align) + align;
    u32 available = m_capacity - m_used;
    if (total > available) {
        RimTrace("CSX3Heap::capture():  Out of memory!  Requested %i bytes, but only %i bytes free!\n", total,
                 available);
    } else if (m_allocCount >= m_maxAllocs) {
        RimTrace("CSX3Heap::capture():  Out of allocations!\n");
    } else if (!removeHole(total, &hole)) {
        RimTrace("CSX3Heap::capture():  Failed to retrieve hole for allocation!\n");
    } else if (hole.size != total && !addHole(hole.start + total, hole.size - total)) {
        addHole(hole.start, hole.size);
        RimTrace("CSX3Heap::capture():  Failed to add leftover hole!\n");
    } else {
        m_used += total;
        *out = (void*)(m_align + hole.start);
        *(u32*)hole.start = total;
        m_allocCount++;
        if (m_used > m_peakUsed)
            m_peakUsed = m_used;
        if (m_allocCount > m_peakAllocs)
            m_peakAllocs = m_allocCount;
        result = TRUE;
    }
    return result;
}

// Allocates at a given (aligned) address; the header goes just below it.
// PON_TEST: conv=thiscall ret=int seeds=256 use=state execute=0x00170432,0x000474AD,0x000464CB out=0x0004776D:2
// PON_TEST: args={0x4D000040|0x4D000044|0x4D000080|0x4D00FFC0|0x4C000000|0x4D000041},{0x10|0x40|0x100|0xFFFFFFC0|0x10000},ptr
PON_FUNC(0x00047A93) BOOL CSX3Heap::captureAt(u32 address, u32 size, void** out) {
    BOOL result = FALSE;
    SX3HeapHole hole;
    if (!m_isSetup)
        return FALSE;
    *out = NULL;
    u32 align = m_align;
    if (!SX3Heap_IsAligned(address, align)) {
        RimTrace("CSX3Heap::captureAt():  Target address 0x%x is not %u-byte-aligned!\n", address, align);
        return FALSE;
    }
    u32 block = address - align;
    u32 total;
    if (!Contains(block) || !Contains(block + (total = AlignUpU32(size, align) + m_align))) {
        RimTrace("CSC3Heap::captureAt():  Heap cannot allocate at target address 0x%x because header would fall "
                 "outside!\n",
                 address);
        return FALSE;
    }
    u32 available = m_capacity - m_used;
    if (total > available) {
        RimTrace("CSX3Heap::captureAt():  Out of memory!  Requested %i bytes, but only %i bytes free!\n", total,
                 available);
        return result;
    }
    if (m_allocCount >= m_maxAllocs) {
        RimTrace("CSX3Heap::captureAt():  Out of allocations!\n");
        return result;
    }
    if (!removeHoleAt(block, total, &hole)) {
        RimTrace("CSX3Heap::captureAt():  Failed to retrieve hole for allocation!\n");
        return result;
    }
    if (hole.size == total) {
        block = hole.start;
    } else if ((block > hole.start && !addHole(hole.start, block - hole.start)) ||
               (block + total < hole.start + hole.size &&
                !addHole(block + total, hole.start + hole.size - block - total))) {
        addHole(hole.start, hole.size);
        RimTrace("CSX3Heap::captureAt():  Failed to add leftover hole!\n");
        return result;
    }
    m_used += total;
    *out = (void*)(m_align + block);
    *(u32*)block = total;
    m_allocCount++;
    if (m_used > m_peakUsed)
        m_peakUsed = m_used;
    if (m_allocCount > m_peakAllocs)
        m_peakAllocs = m_allocCount;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0x4D000040|0x4D000080} ret=int
// PON_TEST: use=vptr poke=0x4F000104:{0|1|1} poke=0x4F000110:{4|0x40} poke=0x4F00010C:{0|1|2}
PON_FUNC(0x00047C05) BOOL CSX3Heap::release(void* p) {
    BOOL result = FALSE;
    if (!m_isSetup)
        return FALSE;
    u32 block = (u32)p - m_align;
    u32 size = *(u32*)block;
#ifdef PON_PORT
    // Port diagnostic (lv-late, 2026-11-05; found the B13_Street trap): a release of a block that was not captured
    // (zero size header, or no live allocation left) is logged; the host adds the native stack.
    if (size == 0 || m_allocCount == 0) {
        static char s_msg[160];
        sprintf(s_msg, "PON-BT CSX3Heap::release: heap %d block %08X size %u count %u", m_id, block, size, m_allocCount);
        OutputDebugStringA(s_msg);
    }
#endif
    if (addHole(block, size)) {
        m_used -= size;
        m_allocCount--;
        result = TRUE;
    } else {
        RimTrace("CSX3Heap::release():  Could not add hole for removed allocation!\n");
    }
    if (m_shutdownPending == 1)
        shutdown();
    return result;
}
