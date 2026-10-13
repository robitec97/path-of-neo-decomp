// Heap.h - CHeap, NoisePilot3's (audio engine) heap: one pool from SXAlloc,
// carved into allocations; free blocks ("holes") are CHeapRecords kept in a
// CTrain, i.e. a list sorted by address (for coalescing) that is also a tree
// ordered by size (for best fit).
//
// Path from __FILE__ ("Z:\M3\Code\NoisePilot3\Engine\Extras\Common\Source\Heap\Heap.cpp");
// class names from RTTI; method names from RIMTRACE messages: ~CHeap, setup,
// shutdown, addHole, removeHole, release, coalesce, capture,
// getIsAllocationPossible, update. Other names are descriptive.
//
// Every allocation is preceded by an `align`-byte header whose first word
// holds the allocation's total size (header included); the caller gets
// header + align. The heap is a singleton (s_heap), created on first use.
#pragma once
#include <pon/pon.h>

#include "Train.h"

// A free block of the pool.
class CHeapRecord {
public:
    CHeapRecord() : m_start(0), m_size(0) {}
    CHeapRecord& operator=(const CHeapRecord& other) {
        if (this != &other) {
            m_start = other.m_start;
            m_size = other.m_size;
        }
        return *this;
    }
    // Records are identified by their address.
    bool operator==(const CHeapRecord& other) const { return m_start == other.m_start; }

    u32 m_start;   // 0x00
    u32 m_size;    // 0x04
};
PON_SIZE(CHeapRecord, 8);
// (The template instances' layout checks are in Heap.cpp, after their members.)

// ---- classes of the next translation units (CHeapBase 0x000F0243.., CCriticalSection
// 0x000F030F..): their full declarations, with the same layout ---------------------------
#include "NoisePilot3/unknown/CriticalSection.h"

class CHeap {
public:
    CHeap();                                               // 0x000EE2D6
    virtual BOOL setup(u32 size, u32 count, u32 align);    // slot 0, 0x000EFD17
    virtual BOOL shutdown();                               // slot 1, 0x000EFB2A
    virtual ~CHeap();                                      // slot 2 (0x000EE50B); 0x000EE315

    static BOOL create();                                  // 0x000EE4AE
    static CHeap* getInstance();                           // 0x000EED20
    static BOOL trackAlloc(void* p, u32 size);             // 0x000EED2B (empty in this build)
    static BOOL trackFree(void* p);                        // folded with trackAlloc
    static BOOL getIsAllocationPossible(u32 size, BOOL* possible);  // 0x000EF426

    BOOL addHole(u32 start, u32 size);                     // 0x000EED47
    BOOL removeHole(u32 size, CHeapRecord* out);           // 0x000EEE62
    BOOL release(void* p);                                 // 0x000EF117
    BOOL coalesce();                                       // 0x000EF1E2
    BOOL capture(u32 size, void** out);                    // 0x000EF31B
    BOOL update();                                         // 0x000EF5FB

    static CHeap* s_heap;              // 0x0030ACF4

    u32 m_isSetup;                     // 0x04
    u32 m_shutdownPending;             // 0x08 shutdown() was called with allocations outstanding
    u32 m_align;                       // 0x0C allocation alignment = header size
    u8* m_pool;                        // 0x10
    u8* m_poolLast;                    // 0x14 last byte of the pool
    u32 m_capacity;                    // 0x18 allocatable bytes
    u32 m_used;                        // 0x1C bytes captured (headers included)
    u32 m_maxAllocs;                   // 0x20 = number of hole records
    u32 m_allocCount;                  // 0x24 live allocations
    CTrain<CHeapRecord>* m_holes;      // 0x28
    u32 m_coalesced;                   // 0x2C 1 after setup()/coalesce(); nothing here clears it
    CCriticalSection m_cs;             // 0x30
    u32 m_peakUsed;                    // 0x54
    u32 m_peakAllocs;                  // 0x58
};
PON_SIZE(CHeap, 0x5C);
PON_OFFSET(CHeap, m_holes, 0x28);
PON_OFFSET(CHeap, m_cs, 0x30);
PON_OFFSET(CHeap, m_peakAllocs, 0x58);

// The NoisePilot3 allocation entry points of this file (names descriptive; the
// callers pass 0 for the four trailing arguments, which are not used).
void* NP3_HeapNew(u32 size, int a2, int a3, int a4, int a5);      // 0x000EF5A1
void NP3_HeapDelete(void* p, int a2, int a3, int a4, int a5);     // 0x000EF1A1
