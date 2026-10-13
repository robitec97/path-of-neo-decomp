// DiskManCache.cpp - CDiskManCacheSlot, CDiskManCache and the
// CSingleton<CDiskManCache> members emitted with them (0x000F2E05-0x000F3CB4,
// between CDiskManBack's file and CDiskManRequestBack's). See DiskManCache.h.
//
// The slot lists are CChain<CDiskManCacheSlot*>; its members live in
// DiskManBack.cpp (where the linker placed the instance) or were folded with
// other instances' identical code; getPrev() is the one member placed here.
// The cache calls the lists' virtual members through pointers (MSVC 7.1 did
// not devirtualize calls on member objects; clang would), and their
// non-virtual members directly.
#include "NoisePilot3/unknown/DiskManCache.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/DiskManBack.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
// CChain<CDiskManCacheSlot*> (DiskManBack.cpp, or folded with other instances).
PON_REF(0x000F191E, &CChain<CDiskManCacheSlot*>::getLink);
PON_REF(0x000F1E77, &CChain<CDiskManCacheSlot*>::getNext);
PON_REF(0x00013833, &CChain<CDiskManCacheSlot*>::getFirst);
PON_REF(0x000CA66D, &CChain<CDiskManCacheSlot*>::getLast);
PON_REF(0x0014C59A, &CChain<CDiskManCacheSlot*>::setup);
PON_REF(0x0014BBD5, &CChain<CDiskManCacheSlot*>::shutdown);
// `delete p` through the virtual destructor (identical code for every class, folded).
PON_REF(0x000D8EED, &NP3Delete<CDiskManCacheSlot>);
PON_REF(0x000F099C, &CDiskManBack::getFile);
PON_REF(0x000F3FD1, &CDiskManFile::seek);
PON_REF(0x000F4215, &CDiskManFile::read);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

// NoisePilot3 heap blocks (cdecl; names descriptive): *p = a block of `size`
// bytes from NP3_HeapNew (size 0 counts as 1), reported to CHeap::trackAlloc;
// and its counterpart, which frees *p (if set) and clears it (the flag is not read).
void NP3_AllocBlock_000C7D32(void** p, u32 size);
PON_REF(0x000C7D32, &NP3_AllocBlock_000C7D32);
void NP3_FreeBlock_000E3A19(void** p, BOOL flag);
PON_REF(0x000E3A19, &NP3_FreeBlock_000E3A19);
// Rounds up to a multiple of align.
u32 AlignUpU32(u32 value, u32 align);
PON_REF(0x00170432, &AlignUpU32);

// The constructor and destructor that NP3New / the vector deleting destructor
// pass to the eh vector iterators, by address.
extern "C" void CDiskManCacheSlot_Ctor_000F2E18();
PON_REF(0x000F2E18, &CDiskManCacheSlot_Ctor_000F2E18);
extern "C" void CDiskManCacheSlot_Dtor_000F30E6();
PON_REF(0x000F30E6, &CDiskManCacheSlot_Dtor_000F30E6);
// The out-of-line ~CSingleton<CDiskManCache> (see the scalar deleting destructor).
void __thiscall CSingleton_DiskManCache_Dtor_000F2EFB(void* self);
PON_REF(0x000F2EFB, &CSingleton_DiskManCache_Dtor_000F2EFB);

// value is 0 or a multiple of `multiple` (an inline helper of the original:
// both setups test value == 0 first).
static inline BOOL DiskManCache_IsMultiple(u32 value, u32 multiple) {
    if (value == 0)
        return TRUE;
    return value % multiple == 0;
}

// ---- test fixtures -------------------------------------------------------------------------
// "slot": a CDiskManCacheSlot at `this` (64 KB buffer at 0x4C000000).
// PON_FIXTURE slot: poke=0x4F000100:0x0029C6A8 poke=0x4F000104:{0|1|1|1} poke=0x4F000108:{0|0|1|0xFFFFFFFF}
// PON_FIXTURE slot: poke=0x4F00010C:{0|0x4BFFFFF0} poke=0x4F000110:0x4C000000 poke=0x4F000114:0x10000
// PON_FIXTURE slot: poke=0x4F000118:{0xFFFFFFFF|3|3} poke=0x4F00011C:{0xFFFFFFFF|0x800|0x10000} poke=0x4F000120:{0|0x800|0x10000}
// "cache": the cache at `this`, three slot lists (CChain<CDiskManCacheSlot*>
// vftable, each its own root) sharing the links at 0x4E000000 (stride 0x10:
// index, next, prev, slot pointer) to the slots at 0x4D000100/200/300.
// Execute "walk" to run the original list members.
// PON_FIXTURE cache: poke=0x4F000100:0x0029CB9C poke=0x4F000104:{0|1|1|1} poke=0x4F000108:{0|1|3}
// PON_FIXTURE cache: poke=0x4F00010C:{0|2|3} poke=0x4F000110:{0|3|1}
// PON_FIXTURE cache: poke=0x4F000114:0x0029C05C poke=0x4F000118:{0|1|1|1} poke=0x4F00011C:3 poke=0x4F000120:{3|1|0}
// PON_FIXTURE cache: poke=0x4F000124:{0x4E000000|0x4E000000|0x4E000010|0} poke=0x4F000128:{0x4E000020|0x4E000000}
// PON_FIXTURE cache: poke=0x4F000138:0x4F000114 poke=0x4F00013C:0x4E000000
// PON_FIXTURE cache: poke=0x4F000148:0x0029C05C poke=0x4F00014C:{0|1|1|1} poke=0x4F000150:3 poke=0x4F000154:{3|2|0}
// PON_FIXTURE cache: poke=0x4F000158:{0x4E000000|0x4E000010|0} poke=0x4F00015C:{0x4E000020|0x4E000010}
// PON_FIXTURE cache: poke=0x4F00016C:0x4F000148 poke=0x4F000170:0x4E000000
// PON_FIXTURE cache: poke=0x4F00017C:0x0029C05C poke=0x4F000180:{0|1|1|1} poke=0x4F000184:3 poke=0x4F000188:{3|1|0}
// PON_FIXTURE cache: poke=0x4F00018C:{0x4E000000|0x4E000020|0} poke=0x4F000190:{0x4E000020|0x4E000000}
// PON_FIXTURE cache: poke=0x4F0001A0:0x4F00017C poke=0x4F0001A4:0x4E000000 use=links
// PON_FIXTURE links: poke=0x4E000000:0 poke=0x4E000004:0x4E000010 poke=0x4E000008:0 poke=0x4E00000C:0x4D000100
// PON_FIXTURE links: poke=0x4E000010:1 poke=0x4E000014:0x4E000020 poke=0x4E000018:0x4E000000 poke=0x4E00001C:0x4D000200
// PON_FIXTURE links: poke=0x4E000020:2 poke=0x4E000024:0 poke=0x4E000028:0x4E000010 poke=0x4E00002C:0x4D000300
// PON_FIXTURE links: poke=0x4D000100:0x0029C6A8 poke=0x4D000104:1 poke=0x4D000108:{0|1|0} poke=0x4D000110:0x4C000000
// PON_FIXTURE links: poke=0x4D000114:0x10000 poke=0x4D000118:{0xFFFFFFFF|3|5} poke=0x4D00011C:{0|0x800|0x20000} poke=0x4D000120:{0x10000|0x800}
// PON_FIXTURE links: poke=0x4D000200:0x0029C6A8 poke=0x4D000204:1 poke=0x4D000208:{0|2|0} poke=0x4D000210:0x4C010000
// PON_FIXTURE links: poke=0x4D000214:0x10000 poke=0x4D000218:{3|0xFFFFFFFF|5} poke=0x4D00021C:{0x1000|0x800|0} poke=0x4D000220:{0x8000|0x800}
// PON_FIXTURE links: poke=0x4D000300:0x0029C6A8 poke=0x4D000304:1 poke=0x4D000308:{0|0|3} poke=0x4D000310:0x4C020000
// PON_FIXTURE links: poke=0x4D000314:0x10000 poke=0x4D000318:{5|3|0xFFFFFFFF} poke=0x4D00031C:{0|0x10000|0x800} poke=0x4D000320:{0x800|0x10000}
// PON_FIXTURE walk: execute=0x00013833,0x000CA66D,0x000F1E77,0x000F30B3,0x000F191E,0x00014878,0x000F1956,0x0014AEF7

// ==== CDiskManCacheSlot (1/2) ===============================================================

// One more lock unless the count is saturated (inline, emitted out of line).
// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|1|0xFFFFFFFE|0xFFFFFFFF}
PON_FUNC(0x000F2E05) BOOL CDiskManCacheSlot::lock() {
    if (m_lockCount == 0xFFFFFFFF)
        return FALSE;
    m_lockCount++;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F2E18) CDiskManCacheSlot::CDiskManCacheSlot() {
    m_file = -1;
    m_offset = 0xFFFFFFFF;
    m_isSetup = 0;
    m_lockCount = 0;
    m_alloc = NULL;
    m_buffer = NULL;
    m_size = 0;
    m_used = 0;
}

// PON_TEST: conv=thiscall args={3|0|0xFFFFFFFF} ret=int use=slot
PON_FUNC(0x000F2E46) BOOL CDiskManCacheSlot::bind(s32 file) {
    if (!m_isSetup)
        return FALSE;
    if (m_lockCount != 0) {
        RimTrace("CDiskManCacheSlot::bind():  Cannot bind while locked!\n");
        return FALSE;
    }
    if (m_file != -1) {
        RimTrace("CDiskManCacheSlot::bind():  Attempted to bind, but already bound!\n");
        return FALSE;
    }
    m_offset = 0xFFFFFFFF;
    m_used = 0;
    m_file = file;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=slot
PON_FUNC(0x000F2E82) BOOL CDiskManCacheSlot::unbind() {
    if (!m_isSetup)
        return FALSE;
    if (m_lockCount != 0) {
        RimTrace("CDiskManCacheSlot::unbind():  Cannot unbind while locked!\n");
        return FALSE;
    }
    m_file = -1;
    m_offset = 0xFFFFFFFF;
    m_used = 0;
    return TRUE;
}

// ==== CDiskManCache (1/3) ===================================================================

// Locks or unlocks one slot; *lockedCount counts the slots of its type that
// are locked at all.
// PON_TEST: conv=thiscall args=ptr,ptr,{0|1|2} ret=int poke=0x40000108:{0|1|2|0xFFFFFFFF} poke=0x40100100:{0|1|5}
// PON_TEST: execute=0x000F2E05
PON_FUNC(0x000F2EAB) BOOL CDiskManCache::lockSlot(CDiskManCacheSlot* slot, u32* lockedCount, BOOL lock) {
    if (lock == TRUE) {
        if (slot->m_lockCount == 0)
            (*lockedCount)++;
        slot->lock();
    } else {
        if (slot->m_lockCount != 0)
            slot->m_lockCount--;
        if (slot->m_lockCount == 0)
            (*lockedCount)--;
    }
    return TRUE;
}

// ==== CSingleton<CDiskManCache> ============================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000F2EE9) CSingleton<CDiskManCache>::CSingleton() {}

// 0x000F2EFB. Inline: MSVC inlined it into ~CDiskManCache; the out-of-line copy
// (called by the scalar deleting destructor below) is validated as a generated
// function (config/generated_functions.d/DiskManCache.tsv). The empty statement
// keeps clang from skipping the vptr store MSVC makes.
template <> inline __attribute__((used)) CSingleton<CDiskManCache>::~CSingleton() {
    ;
}

// Slot 0 of the CSingleton<CDiskManCache> vftable: MSVC's scalar deleting
// destructor, which calls the destructor out of line. Written out (clang's own
// would inline it); a __thiscall function like the original.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x000F2F06) void* __thiscall CSingleton_DiskManCache_ScalarDeletingDtor_000F2F06(
    CSingleton<CDiskManCache>* self, u32 flags) {
    CSingleton_DiskManCache_Dtor_000F2EFB(self);
    if (flags & 1)
        CHeapBase::operator delete(self);
    return self;
}

// ==== CDiskManCacheSlot (2/2) ===============================================================

// PON_TEST: conv=thiscall ret=int use=slot
PON_FUNC(0x000F2F22) BOOL CDiskManCacheSlot::shutdown() {
    unbind();
    if (m_alloc)
        NP3_FreeBlock_000E3A19(&m_alloc, TRUE);
    m_lockCount = 0;
    m_buffer = NULL;
    m_size = 0;
    m_isSetup = 0;
    return TRUE;
}

// ==== CDiskManCache (2/3) ===================================================================

// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2},{0|1} ret=int seeds=128 use=cache use=walk
// PON_TEST: stub=0x000F2EAB:{0|1}
PON_FUNC(0x000F2F50) BOOL CDiskManCache::lockSlot(u32 type, s32 index, BOOL lock) {
    if (!m_isSetup)
        return FALSE;
    SlotList* list;
    u32* lockedCount;
    if (type == TYPE_SEQUENTIAL) {
        list = &m_sequential;
        lockedCount = &m_locked[0];
    } else if (type == TYPE_RANDOM) {
        list = &m_random;
        lockedCount = &m_locked[1];
    } else if (type == TYPE_SUPER) {
        list = &m_super;
        lockedCount = &m_locked[2];
    } else {
        RimTrace("CDiskManCache::lockSlot():  Invalid cache type!\n");
        return FALSE;
    }
    lockSlot(*(*list)[index], lockedCount, lock);
    return TRUE;
}

// The most recently used slot of a type: its file, offset and size; FALSE when
// it holds nothing.
// PON_TEST: conv=thiscall args={0|1|2|3},ptr,ptr,ptr ret=int seeds=128 use=cache use=walk
PON_FUNC(0x000F2FC0) BOOL CDiskManCache::getNewHotness(u32 type, s32* file, u32* offset, u32* size) {
    *file = -1;
    *offset = 0xFFFFFFFF;
    *size = 0;
    if (!m_isSetup)
        return FALSE;
    SlotList* list;
    if (type == TYPE_SEQUENTIAL) {
        list = &m_sequential;
    } else if (type == TYPE_RANDOM) {
        list = &m_random;
    } else if (type == TYPE_SUPER) {
        list = &m_super;
    } else {
        RimTrace("CDiskManCache::getNewHotness():  Invalid cache type!\n");
        return FALSE;
    }
    CDiskManCacheSlot* slot = *(*list)[list->getFirst()];
    if (slot->m_file == -1)
        return FALSE;
    *file = slot->m_file;
    *offset = slot->m_offset;
    *size = slot->m_used;
    return TRUE;
}

// Every slot of the type is locked.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=int seeds=128 use=cache
PON_FUNC(0x000F3040) BOOL CDiskManCache::getIsEntireCacheLocked(u32 type) {
    if (m_isSetup) {
        if (type == TYPE_SEQUENTIAL)
            return m_sequential.getCount() == m_locked[0];
        if (type == TYPE_RANDOM)
            return m_random.getCount() == m_locked[1];
        if (type == TYPE_SUPER)
            return m_super.getCount() == m_locked[2];
        RimTrace("CDiskManCache::getIsEntireCacheLocked():  Invalid cache type!\n");
    }
    return FALSE;
}

// ==== CChain<CDiskManCacheSlot*>::getPrev ==================================================
// (The instance's other members are in DiskManBack.cpp.)

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int this=0x4F000114 use=cache execute=0x000F191E
template <> PON_FUNC(0x000F30B3) s32 CChain<CDiskManCacheSlot*>::getPrev(s32 index) const {
    CChainLink<CDiskManCacheSlot*>* link = NULL;
    if (m_isSetup && getLink(index, &link) && link->m_prev)
        return link->m_prev->m_index;
    return -1;
}

// ==== CDiskManCacheSlot (2/2) ===============================================================

// PON_TEST: conv=thiscall ret=void use=slot
PON_FUNC(0x000F30E6) CDiskManCacheSlot::~CDiskManCacheSlot() {
    shutdown();
}

// Allocates the buffer (64-byte aligned, so size + 63 bytes); `size` must be a
// multiple of one sector.
// PON_TEST: conv=thiscall args={0|0x800|0x10000|0x801|0x7FF} ret=int seeds=128 use=slot
// PON_TEST: stub=0x000EF426:{0|1} out=0x000EF426:1:{0|1|1} poke=0x4F00010C:{0x4B000000|0x4B000013}
// PON_TEST: execute=0x00170432
PON_FUNC(0x000F311E) BOOL CDiskManCacheSlot::setup(u32 size) {
    BOOL possible = FALSE;
    BOOL result = FALSE;
    if (m_isSetup == TRUE)
        return TRUE;
    if (!DiskManCache_IsMultiple(size, DISKMAN_SECTOR_SIZE)) {
        RimTrace("CDiskManCacheSlot::setup():  Cache slots must be a multiple of %i bytes in size!\n",
                 DISKMAN_SECTOR_SIZE);
    } else {
        CHeap::getIsAllocationPossible(size + 0x3F, &possible);
        if (possible) {
            NP3_AllocBlock_000C7D32(&m_alloc, size + 0x3F);
            m_buffer = (u8*)AlignUpU32((u32)m_alloc, 0x40);
            m_lockCount = 0;
            m_file = -1;
            m_offset = 0xFFFFFFFF;
            m_used = 0;
            m_size = size;
            m_isSetup = 1;
            return TRUE;
        }
        RimTrace("CDiskManCacheSlot::setup():  Out of memory!\n");
    }
    shutdown();
    return result;
}

// ==== CDiskManCache (3/3) ===================================================================

// Unbinds every slot that holds a piece of `file`.
// PON_TEST: conv=thiscall args={3|5|0xFFFFFFFF} ret=int seeds=128 use=cache use=walk
// PON_TEST: stub=0x000F2E82:{0|1}
PON_FUNC(0x000F31CA) BOOL CDiskManCache::unbindFile(s32 file) {
    if (!m_isSetup)
        return FALSE;
    SlotList* list = &m_sequential;
    for (s32 i = list->getFirst(); i != -1; i = list->getNext(i)) {
        CDiskManCacheSlot* slot = *(*list)[i];
        if (slot->m_file == file)
            slot->unbind();
    }
    list = &m_random;
    for (s32 i = list->getFirst(); i != -1; i = list->getNext(i)) {
        CDiskManCacheSlot* slot = *(*list)[i];
        if (slot->m_file == file)
            slot->unbind();
    }
    list = &m_super;
    for (s32 i = list->getFirst(); i != -1; i = list->getNext(i)) {
        CDiskManCacheSlot* slot = *(*list)[i];
        if (slot->m_file == file)
            slot->unbind();
    }
    return TRUE;
}

// `p = count ? new CDiskManCacheSlot[count] : new CDiskManCacheSlot` as MSVC 7.1
// compiled it (count cookie, eh vector constructor iterator), reported to
// CHeap::trackAlloc. The class operators are CHeapBase's.
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100|0x40800100}
template <> PON_FUNC(0x000F3284) void NP3New<CDiskManCacheSlot>(CDiskManCacheSlot*& p, u32 count) {
    u32 bytes = count ? count * sizeof(CDiskManCacheSlot) : sizeof(CDiskManCacheSlot);
    if (count == 0) {
        p = new CDiskManCacheSlot;
    } else {
        u32* block = (u32*)CDiskManCacheSlot::operator new[](count * sizeof(CDiskManCacheSlot) + 4);
        CDiskManCacheSlot* array = NULL;
        if (block) {
            *block = count;
            array = (CDiskManCacheSlot*)(block + 1);
            eh_vector_constructor_iterator_001F93BA(array, sizeof(CDiskManCacheSlot), count,
                                                   (void*)&CDiskManCacheSlot_Ctor_000F2E18,
                                                   (void*)&CDiskManCacheSlot_Dtor_000F30E6);
        }
        p = array;
    }
    CHeap::trackAlloc(p, bytes);
}

// Slot 0 of the CDiskManCacheSlot vftable. `delete[]` (flags & 2) destroys the
// array through the eh vector destructor iterator, using the count in front
// of it.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0029C6A8
PON_FUNC(0x000F3326) void* CDiskManCacheSlot::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&CDiskManCacheSlot_Dtor_000F30E6);
        if (flags & 1)
            operator delete[](cookie);
        return cookie;
    }
    this->CDiskManCacheSlot::~CDiskManCacheSlot();
    if (flags & 1)
        operator delete(this);
    return this;
}

// Data at `offset` (at most `size` bytes) from this slot. Unless cachedOnly,
// a slot that does not hold the offset first reads its size from the bound
// file at the sector below the offset.
// PON_TEST: conv=thiscall args={0x800|0x8FF|0x10000|0x123|0x12C40},{0|0x100|0x20000},{0|0|1},ptr,ptr ret=int seeds=256
// PON_TEST: use=slot poke=0x0030ACCC:0x4A000100 stub=0x000F099C:{0|1|1|1} out=0x000F099C:1:0x4B000000
// PON_TEST: stub=0x000F3FD1:{0|1|1|1} stub=0x000F4215:{0|1|1} out=0x000F4215:3:{0|0x800|0x10000}
PON_FUNC(0x000F3371) BOOL CDiskManCacheSlot::fetch(u32 offset, u32 size, BOOL cachedOnly, void** data,
                                                   u32* dataSize) {
    if (!m_isSetup)
        return FALSE;
    *data = NULL;
    *dataSize = 0;
    if (size == 0)
        return TRUE;
    if (m_file == -1) {
        RimTrace("CDiskManCacheSlot::fetch():  Fetch requested, but not bound to cache file!\n");
        return FALSE;
    }
    if (!cachedOnly) {
        if (offset >= m_offset && offset < m_offset + m_used) {
            RimTrace("CDiskManCacheSlot::fetch():  Wanted to fetch from disk, but data is already cached!\n");
        } else {
            CDiskManBackFile* file = NULL;
            if (m_lockCount != 0) {
                RimTrace("CDiskManCacheSlot::fetch():  Cannot fetch from disk while locked!\n");
                return FALSE;
            }
            if (!CSingleton<CDiskManBack>::getInstance()->getFile(m_file, &file)) {
                RimTrace("CDiskManCacheSlot::fetch():  Failed to get file from handle!\n");
                return FALSE;
            }
            u32 start = (offset & (DISKMAN_SECTOR_SIZE - 1)) ? offset - (offset & (DISKMAN_SECTOR_SIZE - 1)) : offset;
            m_used = 0;
            if (!file->m_file.seek(start, 0, 0)) {
                RimTrace("CDiskManCacheSlot::fetch():  Failed to seek to offset %u!\n", start);
                return FALSE;
            }
            if (!file->m_file.read(m_size, m_buffer, FALSE, &m_used)) {
                RimTrace("CDiskManCacheSlot::fetch():  Read failed!\n");
                return FALSE;
            }
            m_offset = start;
        }
    }
    if (offset >= m_offset && offset < m_offset + m_used) {
        u32 skip = offset - m_offset;
        *data = m_buffer + skip;
        u32 available = m_used - skip;
        *dataSize = size < available ? size : available;
    }
    return TRUE;
}

// Finds `size` bytes at `offset` of `file` in the slots of a type (only slot
// *slot unless that is -1): a slot bound to the file (or to the same file's
// other handle) that holds the offset is used and moved to the front. Unless
// cachedOnly, the first unbound slot, else the least recently used unlocked
// one, is (re)bound and filled from disk. *fromDisk tells which happened.
// PON_TEST: conv=thiscall args={3|5|7},{0x800|0x10000|0x12345},{0|0x100|0x8000},{0|1|2|3},{0|1|0},ptr,{0|1|1},ptr,ptr,{0|0x40900100}
// PON_TEST: seeds=512 use=cache use=walk poke=0x40500100:{0xFFFFFFFF|0xFFFFFFFF|0|1|2} poke=0x0030ACCC:0x4A000100
// PON_TEST: stub=0x000F099C:{0|1|1} out=0x000F099C:1:0x4B000000 poke=0x4B000080:{0xFFFFFFFF|5|3}
// PON_TEST: stub=0x000F3371:{0|1|1|1|1} out=0x000F3371:3:{0x4C000000|0x4C000800} out=0x000F3371:4:{0|0x100|0x800}
// PON_TEST: stub=0x000F2E46:{0|1|1|1} stub=0x000F2E82:{0|1|1|1} stub=0x000F1A90:{0|1|1|1}
PON_FUNC(0x000F34B4) BOOL CDiskManCache::fetch(s32 file, u32 offset, u32 size, u32 type, BOOL cachedOnly, s32* slot,
                                               BOOL lock, void** data, u32* dataSize, BOOL* fromDisk) {
    s32 freeSlot = -1;
    if (!m_isSetup)
        return FALSE;
    *data = NULL;
    *dataSize = 0;
    if (size == 0)
        return TRUE;
    SlotList* list;
    u32* lockedCount;
    if (type == TYPE_SEQUENTIAL) {
        list = &m_sequential;
        lockedCount = &m_locked[0];
    } else if (type == TYPE_RANDOM) {
        list = &m_random;
        lockedCount = &m_locked[1];
    } else if (type == TYPE_SUPER) {
        list = &m_super;
        lockedCount = &m_locked[2];
    } else {
        RimTrace("CDiskManCache::fetch():  Invalid cache type!\n");
        return FALSE;
    }

    // A slot that already holds the data.
    for (s32 i = list->getFirst(); i != -1; i = list->getNext(i)) {
        CDiskManCacheSlot* s = *(*list)[i];
        if (*slot != -1 && i != *slot)
            continue;
        if (s->m_file == -1) {
            if (freeSlot == -1)
                freeSlot = i;
            continue;
        }
        CDiskManBackFile* backFile = NULL;
        s32 link = -1;
        if (CSingleton<CDiskManBack>::getInstance()->getFile(file, &backFile) == TRUE)
            link = backFile->m_link;
        if (file != s->m_file && link != s->m_file)
            continue;
        void* d = NULL;
        u32 n = 0;
        if (!s->fetch(offset, size, TRUE, &d, &n)) {
            RimTrace("CDiskManCache::fetch():  Failed to fetch data from cache slot!\n");
            return FALSE;
        }
        if (n == 0)
            continue;
        *slot = i;
        *data = d;
        *dataSize = n;
        if (lock == TRUE)
            lockSlot(s, lockedCount, TRUE);
        list->move(i, list->getFirst());
        if (fromDisk)
            *fromDisk = FALSE;
        return TRUE;
    }
    if (cachedOnly == TRUE)
        return TRUE;

    // Read it into a free slot, else into the least recently used unlocked one.
    s32 i = freeSlot;
    if (i == -1) {
        for (i = list->getLast(); i != -1; i = list->getPrev(i)) {
            CDiskManCacheSlot* s = *(*list)[i];
            if (s->m_lockCount == 0) {
                if (!s->unbind()) {
                    RimTrace("CDiskManCache::fetch():  Failed to unbind cache slot!\n");
                    return FALSE;
                }
                break;
            }
        }
        if (i == -1)
            return TRUE;
    }
    CDiskManCacheSlot* s = *(*list)[i];
    if (!s->bind(file)) {
        RimTrace("CDiskManCache::fetch():  Failed to bind cache slot!\n");
        return FALSE;
    }
    void* d = NULL;
    u32 n = 0;
    if (!s->fetch(offset, size, FALSE, &d, &n)) {
        RimTrace("CDiskManCache::fetch():  Failed to fetch data from cache slot!\n");
        return FALSE;
    }
    if (n == 0) {
        RimTrace("CDiskManCache::fetch():  No data fetched from cache slot!\n");
        return TRUE;
    }
    *slot = i;
    *data = d;
    *dataSize = n;
    if (lock == TRUE)
        lockSlot(s, lockedCount, TRUE);
    if (!list->move(i, list->getFirst())) {
        RimTrace("CDiskManCache::fetch():  Failed to move slot to top of list!\n");
        return FALSE;
    }
    if (fromDisk)
        *fromDisk = TRUE;
    return TRUE;
}

// Deletes every slot, then shuts the lists down.
// PON_TEST: conv=thiscall ret=int seeds=128 use=cache use=walk
PON_FUNC(0x000F3748) BOOL CDiskManCache::shutdown() {
    SlotList* list = &m_sequential;
    for (s32 i = list->getFirst(); i != -1; i = list->getNext(i))
        NP3Delete(*(*list)[i], FALSE);
    list = &m_random;
    for (s32 i = list->getFirst(); i != -1; i = list->getNext(i))
        NP3Delete(*(*list)[i], FALSE);
    list = &m_super;
    for (s32 i = list->getFirst(); i != -1; i = list->getNext(i))
        NP3Delete(*(*list)[i], FALSE);
    m_sequential.shutdown();
    m_random.shutdown();
    m_super.shutdown();
    m_locked[0] = 0;
    m_locked[1] = 0;
    m_locked[2] = 0;
    m_isSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F3807) CDiskManCache::CDiskManCache() {
    m_isSetup = 0;
    m_locked[0] = 0;
    m_locked[1] = 0;
    m_locked[2] = 0;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F383F) CDiskManCache::~CDiskManCache() {
    shutdown();
}

// Slot counts (1..32 of each type) and slot sizes in KB (even: whole sectors).
// The first slot of each type must be set up; more are added round-robin
// (random, sequential, super) until each type has its count. A random slot
// that fails to set up ends the additions; the others are skipped.
// The size checks test `size < 2` before the inline multiple-of helper, whose
// `size == 0` result (mov eax, ebx at 0x000F3927, 0x000F3948, 0x000F3969) can
// therefore not be reached. The lists' counts are poked to match the
// requested ones in some seeds (the summary message is then skipped).
// PON_TEST: conv=thiscall args={0|1|4|4|4|33},{0|1|3|3|3},{1|2|4|40},{0|1|2|4|8},{2|3|8|16},{2|4|64|5} ret=int seeds=1024
// PON_TEST: use=cache poke=0x4F000104:{0|0|0|0|1} stub=0x0014C59A:{0|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x000F311E:{0|1|1|1|1|1} stub=0x000F18C8:{0|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: out=0x000F3284:0:{0|0x4D000100|0x4D000200|0x4D000300|0x4D000300}
// PON_TEST: poke=0x4F000118:{0|1|1} poke=0x4F00014C:{0|1|1} poke=0x4F000180:{0|1|1}
// PON_TEST: poke=0x4F000120:{1|4|4} poke=0x4F000154:{1|3|3} poke=0x4F000188:{1|2|4}
// PON_TEST: dead=0x000F3927-0x000F3928 dead=0x000F3948-0x000F3949 dead=0x000F3969-0x000F396A
PON_FUNC(0x000F38B1) BOOL CDiskManCache::setup(u32 seqSlots, u32 randSlots, u32 superSlots, u32 seqSize, u32 randSize,
                                               u32 superSize) {
    BOOL result = FALSE;
    CDiskManCacheSlot* slot = NULL;
    const char* error;
    if (m_isSetup == TRUE)
        return TRUE;
    if (!seqSlots || !randSlots || !superSlots) {
        RimTrace("CDiskManCache::setup():  Must have at least 1 slot for each type of cache!\n");
        return FALSE;
    }
    if (seqSlots > 32 || randSlots > 32 || superSlots > 32) {
        RimTrace("CDiskManCache::setup():  Too many slots requested!\n");
        return FALSE;
    }
    if (seqSize < 2 || !DiskManCache_IsMultiple(seqSize, 2)) {
        RimTrace("CDiskManCache::setup():  Sequential cache slot size %i is not a multiple of %i!\n", seqSize, 2);
        return FALSE;
    }
    if (randSize < 2 || !DiskManCache_IsMultiple(randSize, 2)) {
        RimTrace("CDiskManCache::setup():  Random cache slot size %i is not a multiple of %i!\n", randSize, 2);
        return FALSE;
    }
    if (superSize < 2 || !DiskManCache_IsMultiple(superSize, 2)) {
        RimTrace("CDiskManCache::setup():  Super cache slot size %i is not a multiple of %i!\n", superSize, 2);
        return FALSE;
    }
    SlotList* seq = &m_sequential;
    SlotList* rand = &m_random;
    SlotList* super = &m_super;
    if (!m_sequential.setup(seqSlots, 0, NULL, NULL)) {
        error = "CDiskManCache::setup():  Failed to setup sequential slot list!\n";
    } else if (!m_random.setup(randSlots, 0, NULL, NULL)) {
        error = "CDiskManCache::setup():  Failed to setup random slot list!\n";
    } else if (!m_super.setup(superSlots, 0, NULL, NULL)) {
        error = "CDiskManCache::setup():  Failed to setup super slot list!\n";
    } else {
        u32 seqBytes = seqSize << 10;
        u32 randBytes = randSize << 10;
        u32 superBytes = superSize << 10;
        NP3New(slot, 0);
        if (!slot->setup(seqBytes)) {
            error = "CDiskManCache::setup():  Failed to set up first sequential cache slot!\n";
        } else if (!seq->append(&slot, NULL)) {
            error = "CDiskManCache::setup():  Failed to add first sequential cache slot!\n";
        } else {
            slot = NULL;
            NP3New(slot, 0);
            if (!slot->setup(randBytes)) {
                error = "CDiskManCache::setup():  Failed to set up first random cache slot!\n";
            } else if (!rand->append(&slot, NULL)) {
                error = "CDiskManCache::setup():  Failed to add first random cache slot!\n";
            } else {
                slot = NULL;
                NP3New(slot, 0);
                if (!slot->setup(superBytes)) {
                    error = "CDiskManCache::setup():  Failed to set up first super cache slot!\n";
                } else if (!super->append(&slot, NULL)) {
                    error = "CDiskManCache::setup():  Failed to add first super cache slot!\n";
                } else {
                    u32 count = seqSlots > randSlots ? seqSlots : randSlots;
                    if (count <= superSlots)
                        count = superSlots;
                    slot = NULL;
                    if (count > 1) {
                        for (u32 i = 1; i < count; i++) {
                            if (i < randSlots) {
                                NP3New(slot, 0);
                                if (slot->setup(randBytes) != TRUE)
                                    goto cleanup;
                                if (!rand->append(&slot, NULL))
                                    goto addFailed;
                                slot = NULL;
                            }
                            if (i < seqSlots) {
                                NP3New(slot, 0);
                                if (slot->setup(seqBytes) == TRUE) {
                                    if (!seq->append(&slot, NULL))
                                        goto addFailed;
                                    slot = NULL;
                                } else {
                                    NP3Delete(slot, FALSE);
                                }
                            }
                            if (i < superSlots) {
                                NP3New(slot, 0);
                                if (slot->setup(superBytes) == TRUE) {
                                    if (!super->append(&slot, NULL))
                                        goto addFailed;
                                    slot = NULL;
                                } else {
                                    NP3Delete(slot, FALSE);
                                }
                            }
                        }
                        goto cleanup;
                    addFailed:
                        RimTrace("CDiskManCache::setup():  Failed to add slot!\n");
                    cleanup:
                        if (slot)
                            NP3Delete(slot, FALSE);
                    }
                    if (m_sequential.getCount() != seqSlots || m_random.getCount() != randSlots ||
                        m_super.getCount() != superSlots)
                        RimTrace("CDiskManCache::setup():  Could only set up %i/%i/%i sequential/random/super cache "
                                 "slots (%i/%i/%i requested)\n",
                                 m_sequential.getCount(), m_random.getCount(), m_super.getCount(), seqSlots,
                                 randSlots, superSlots);
                    m_locked[0] = 0;
                    m_locked[1] = 0;
                    m_locked[2] = 0;
                    m_isSetup = 1;
                    result = TRUE;
                    return result;
                }
            }
        }
    }
    RimTrace(error);
    shutdown();
    return result;
}
