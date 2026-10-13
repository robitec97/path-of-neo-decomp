// SX3Heap.h - CSX3Heap, a pool allocator with a size-sorted free list.
//
// Class and method names are original (RTTI ".?AVCSX3Heap@@" and the method
// names in its RIMTRACE messages: setup, shutdown, capture, captureAt, release,
// addHole, removeHole, removeHoleAt). The file name follows Shiny's convention
// (class name without the "C", e.g. SX3Player.cpp) and is a hypothesis.
// Member names are descriptive.
//
// Pool layout after setup(): an array of `count` SX3HeapHole records at the
// start of the pool, then the allocatable space. Every allocation is preceded
// by an `align`-byte header whose first word holds the allocation's total size
// (header included); the caller gets header + align.
#pragma once
#include <pon/pon.h>

// One free block ("hole") of the pool. Holes form a singly linked list, by
// record index, sorted by size (smallest first); unused records form a second
// list starting at CSX3Heap::m_freeRecord.
struct SX3HeapHole {
    u32 start;   // address of the free block
    u32 size;    // bytes
    s32 next;    // index of the next record in its list, -1 = end

    // Locals are built this way (start and size cleared, next left as is).
    SX3HeapHole() : start(0), size(0) {}
    SX3HeapHole(u32 s, u32 n, s32 nx) : start(s), size(n), next(nx) {}

    BOOL Contains(u32 address);                       // 0x00047391
    SX3HeapHole& operator=(const SX3HeapHole& other); // 0x000473AE
};
PON_SIZE(SX3HeapHole, 12);

class CSX3Heap {
public:
    CSX3Heap();                                                   // 0x000473CB
    virtual ~CSX3Heap();                                          // 0x0004740C (vftable 0x002840FC slot 0: 0x000474D8)
    virtual BOOL setup(s32 id, u32 size, u32 count, u32 align);   // slot 1, 0x000477E3
    virtual BOOL shutdown();                                      // slot 2, 0x000474F4

    BOOL Contains(u32 address) const;                             // 0x000464CB (SXAlloc.cpp)
    BOOL capture(u32 size, void** out);                           // 0x000479AE
    BOOL captureAt(u32 address, u32 size, void** out);            // 0x00047A93
    BOOL release(void* p);                                        // 0x00047C05

    BOOL unlinkHole(s32 index, s32 prev, SX3HeapHole* out);       // 0x0004741E (name descriptive)
    BOOL addHole(u32 start, u32 size);                            // 0x000475B4
    BOOL removeHole(u32 size, SX3HeapHole* out);                  // 0x00047709
    BOOL removeHoleAt(u32 address, u32 size, SX3HeapHole* out);   // 0x0004776D

    u32 m_isSetup;          // 0x04: 1 after a successful setup()
    s32 m_id;               // 0x08: heap number given to setup(); heap 2's pool is write-combined
    u32 m_shutdownPending;  // 0x0C: shutdown() was called with allocations outstanding
    u32 m_align;            // 0x10: allocation alignment = header size
    u32 m_pool;             // 0x14: start of the pool
    u32 m_poolLast;         // 0x18: last byte of the pool
    u32 m_capacity;         // 0x1C: allocatable bytes (pool minus records, aligned down)
    u32 m_used;             // 0x20: bytes captured (headers included)
    u32 m_maxAllocs;        // 0x24: number of hole records = maximum live allocations
    u32 m_allocCount;       // 0x28: live allocations
    SX3HeapHole* m_holes;   // 0x2C: record array (start of the pool)
    s32 m_holeCount;        // 0x30
    s32 m_holeHead;         // 0x34: smallest hole, -1 = none
    s32 m_holeTail;         // 0x38: largest hole, -1 = none
    s32 m_freeRecord;       // 0x3C: first unused record
    u32 m_peakUsed;         // 0x40
    u32 m_peakAllocs;       // 0x44
};
PON_SIZE(CSX3Heap, 0x48);
PON_OFFSET(CSX3Heap, m_isSetup, 0x04);
PON_OFFSET(CSX3Heap, m_align, 0x10);
PON_OFFSET(CSX3Heap, m_pool, 0x14);
PON_OFFSET(CSX3Heap, m_capacity, 0x1C);
PON_OFFSET(CSX3Heap, m_holes, 0x2C);
PON_OFFSET(CSX3Heap, m_freeRecord, 0x3C);
PON_OFFSET(CSX3Heap, m_peakAllocs, 0x44);
