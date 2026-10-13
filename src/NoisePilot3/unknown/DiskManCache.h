// DiskManCache.h - CDiskManCache, the disk manager's read cache (a singleton):
// three lists of CDiskManCacheSlots (sequential, random and "super" slots),
// each kept in most-recently-used order; a slot holds one 2 KB-aligned piece of
// one back-end file (functions 0x000F2E05-0x000F3CB4).
//
// Class names and bases from RTTI: CDiskManCache (base CSingleton<CDiskManCache>,
// vftable 0x0029CB9C, slot 0 the vector deleting destructor 0x000F0CFF, which
// the linker placed with CDiskManBack's code), CSingleton<CDiskManCache>
// (0x0029C76C), CDiskManCacheSlot (base CHeapBase, vftable 0x0029C6A8: vector
// deleting destructor 0x000F3326, operator== 0x000F0919 folded with
// CDiskManBackFile's). Method names from the messages (CDiskManCacheSlot::bind,
// unbind, setup, fetch; CDiskManCache::lockSlot, getNewHotness,
// getIsEntireCacheLocked, fetch, setup); the others and the members are
// descriptive. File name after the classes; directory unknown. Its .rdata
// follows CDiskManBack's strings.
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/Singleton.h"

// Slot sizes are multiples of one DVD sector.
#define DISKMAN_SECTOR_SIZE 0x800

class CDiskManCacheSlot : public CHeapBase {
public:
    CDiskManCacheSlot();             // 0x000F2E18
    virtual ~CDiskManCacheSlot();    // 0x000F30E6
    virtual BOOL operator==(const CDiskManCacheSlot& other);   // 0x000F0919 (slot 1, folded)

    BOOL setup(u32 size);            // 0x000F311E
    BOOL shutdown();                 // 0x000F2F22
    BOOL lock();                     // 0x000F2E05: ++m_lockCount unless saturated (emitted out of line)
    BOOL bind(s32 file);             // 0x000F2E46
    BOOL unbind();                   // 0x000F2E82
    // Data at `offset` (at most `size` bytes): from the slot when it holds it,
    // else (cachedOnly == 0) read from the bound file first.
    BOOL fetch(u32 offset, u32 size, BOOL cachedOnly, void** data, u32* dataSize);   // 0x000F3371

    // Slot 0 of the vftable: `delete` / `delete[]` as MSVC 7.1 compiles them
    // (compiler-generated vector deleting destructor; written out, see DiskManCache.cpp).
    void* vectorDeletingDestructor(u32 flags);   // 0x000F3326

    u32 m_isSetup;     // 0x04
    u32 m_lockCount;   // 0x08
    void* m_alloc;     // 0x0C
    u8* m_buffer;      // 0x10 64-byte aligned inside m_alloc
    u32 m_size;        // 0x14
    s32 m_file;        // 0x18 bound back-end file handle, -1 = none
    u32 m_offset;      // 0x1C file position of m_buffer[0], -1 = none
    u32 m_used;        // 0x20 bytes held
};
PON_SIZE(CDiskManCacheSlot, 0x24);

class CDiskManCache;
template <> CSingleton<CDiskManCache>::CSingleton();   // 0x000F2EE9

class CDiskManCache : public CSingleton<CDiskManCache> {
public:
    typedef CChain<CDiskManCacheSlot*> SlotList;

    enum {
        TYPE_SEQUENTIAL = 0,
        TYPE_RANDOM = 1,
        TYPE_SUPER = 2,
    };

    CDiskManCache();             // 0x000F3807
    virtual ~CDiskManCache();    // 0x000F383F

    // Slot counts (1..32 each) and slot sizes in KB.
    BOOL setup(u32 seqSlots, u32 randSlots, u32 superSlots, u32 seqSize, u32 randSize, u32 superSize);  // 0x000F38B1
    BOOL shutdown();                                                    // 0x000F3748
    BOOL lockSlot(u32 type, s32 index, BOOL lock);                      // 0x000F2F50
    BOOL lockSlot(CDiskManCacheSlot* slot, u32* lockedCount, BOOL lock);  // 0x000F2EAB
    // The most recently used slot of a type: its file, offset and size.
    BOOL getNewHotness(u32 type, s32* file, u32* offset, u32* size);    // 0x000F2FC0
    BOOL getIsEntireCacheLocked(u32 type);                              // 0x000F3040
    BOOL unbindFile(s32 file);                                          // 0x000F31CA
    BOOL fetch(s32 file, u32 offset, u32 size, u32 type, BOOL cachedOnly, s32* slot, BOOL lock, void** data,
               u32* dataSize, BOOL* fromDisk);                          // 0x000F34B4

    void* vectorDeletingDestructor(u32 flags);                         // 0x000F0CFF (slot 0)

    u32 m_isSetup;          // 0x04
    u32 m_locked[3];        // 0x08 locked slots per type
    SlotList m_sequential;  // 0x14 the slots of each type, most recently used first
    SlotList m_random;      // 0x48
    SlotList m_super;       // 0x7C
};
PON_SIZE(CDiskManCache, 0xB0);

// The singleton's instance (create() 0x000F0F3F and destroy() 0x000F0F24 are
// defined in DiskManBack.cpp, where the linker placed them).
PON_REF(0x0030B6C0, &CSingleton<CDiskManCache>::s_instance);
