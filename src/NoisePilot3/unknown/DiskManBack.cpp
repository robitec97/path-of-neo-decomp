// DiskManBack.cpp - the disk manager's back end: CDiskManBackFile, CDiskManBack,
// CSingleton<CDiskManBack>, and the template instances and inline functions the
// linker placed in this file's range (CDiskManRequest's setters,
// CChain<CDiskManCacheSlot*>, CSingleton<CDiskManCache>, NP3New/NP3Delete
// instances) (0x000F0818-0x000F2E04, between Utility.cpp and CDiskManCache's
// file). See DiskManBack.h.
#include "NoisePilot3/unknown/DiskManBack.h"

#include <pon/crt.h>
#include <xbox/xapi.h>

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/DiskManCache.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "NoisePilot3/unknown/Ticker.h"
#include "NoisePilot3/unknown/Utility.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
// CChain<CDiskManRequestBack> (the request list): members compiled with other
// instances' code (identical code folded by the linker) or in the game file
// that instantiated it first. Its constructor is in config/symbols.d/DiskManBack.tsv.
PON_REF(0x000DC59B, &CChain<CDiskManRequestBack>::setup);
PON_REF(0x000D9614, &CChain<CDiskManRequestBack>::shutdown);
PON_REF(0x000DBE33, &CChain<CDiskManRequestBack>::getCapacity);
PON_REF(0x000DBE4C, &CChain<CDiskManRequestBack>::getNext);
PON_REF(0x00013833, &CChain<CDiskManRequestBack>::getFirst);
PON_REF(0x000CA874, &CChain<CDiskManRequestBack>::isEmpty);

// CChain<CDiskManCacheSlot*> members folded with other instances' identical code.
PON_REF(0x0014C59A, &CChain<CDiskManCacheSlot*>::setup);
PON_REF(0x0014BBD5, &CChain<CDiskManCacheSlot*>::shutdown);
PON_REF(0x00015BAC, &CChain<CDiskManCacheSlot*>::allocLink);
PON_REF(0x0014AEF7, &CChain<CDiskManCacheSlot*>::getLinkFast);
PON_REF(0x00013833, &CChain<CDiskManCacheSlot*>::getFirst);
PON_REF(0x000CA66D, &CChain<CDiskManCacheSlot*>::getLast);
PON_REF(0x000CA874, &CChain<CDiskManCacheSlot*>::isEmpty);
PON_REF(0x000E5953, &CChainLink<CDiskManCacheSlot*>::vectorDeletingDestructor);
// NP3Delete<T> (deletes through the virtual destructor) is one folded body.
PON_REF(0x000D8EED, &NP3Delete<CDiskManCache>);

// ---- test fixtures -------------------------------------------------------------------
// "back": a CDiskManBack at `this` (0x4F000100), set up or not, with its courier's vptr.
// PON_FIXTURE back: poke=0x4F000100:0x0029C1F0 poke=0x4F000104:{0|1|1|1} poke=0x4F000140:0x0029AB18
// "files": file slots (at 0x4F000184 + i * 0x84) 0 "a.bin", 3 "c.wad", 58 "a.bin",
// 59 "c.wad", 61 "d.big", set up or not, with real vftables.
// PON_FIXTURE files: poke=0x4F000184:0x0029BA04 poke=0x4F000188:{1|1|0} poke=0x4F000194:{0|1|2}
// PON_FIXTURE files: poke=0x4F000198:0x0029D034 poke=0x4F00019C:3 poke=0x4F0001A0:0x1234
// PON_FIXTURE files: poke=0x4F0001A4:0x69622E61 poke=0x4F0001A8:0x0000006E poke=0x4F000204:{-1|58}
// PON_FIXTURE files: poke=0x4F000310:0x0029BA04 poke=0x4F000314:{1|0} poke=0x4F000324:0x0029D034
// PON_FIXTURE files: poke=0x4F000328:3 poke=0x4F000330:0x61772E63 poke=0x4F000334:0x00000064
// PON_FIXTURE files: poke=0x4F001F6C:0x0029BA04 poke=0x4F001F70:{1|1|0} poke=0x4F001F80:0x0029D034
// PON_FIXTURE files: poke=0x4F001F8C:0x69622E61 poke=0x4F001F90:0x0000006E poke=0x4F001FEC:{-1|0}
// PON_FIXTURE files: poke=0x4F001FF0:0x0029BA04 poke=0x4F001FF4:1 poke=0x4F002010:0x61772E63
// PON_FIXTURE files: poke=0x4F002014:0x00000064 poke=0x4F0020FC:{0|1} poke=0x4F002118:0x69622E64
// PON_FIXTURE files: poke=0x4F00211C:0x00000067
// "request": a CDiskManRequestBack at 0x40000100 (info word: cache type, memory
// type, priority, file 0 / 3 / 58 / none).
// PON_FIXTURE request: poke=0x40000100:0x0029D01C poke=0x40000104:{0|1|2|3} poke=0x40000108:5
// PON_FIXTURE request: poke=0x4000010C:{0x00010000|0x03020001|0x3A010002|0xFF000000} poke=0x40000110:{0|0x800}
// PON_FIXTURE request: poke=0x40000114:0x40800000 poke=0x40000118:{0x1000|0x40} poke=0x4000011C:{0|0x00402000}
// PON_FIXTURE request: poke=0x40000120:0x40900100 poke=0x40000124:7 poke=0x40000128:{1|2|3}
// PON_FIXTURE request: poke=0x4000012C:{0|0x800} poke=0x40000130:{-1|9} poke=0x40000134:{-1|2}
// PON_FIXTURE request: poke=0x40000138:0x40A00000 poke=0x4000013C:{0|0x40|0x800}
// "others": two requests in the list (0x40300100, 0x40400100) of other
// priorities, files, states and offsets.
// PON_FIXTURE others: poke=0x40300100:0x0029D01C poke=0x4030010C:{0x00020000|0x00010000|0x03010000|0|0xFF010000}
// PON_FIXTURE others: poke=0x40300110:{0x1000|0} poke=0x40300128:{1|2} poke=0x40300130:{9|-1}
// PON_FIXTURE others: poke=0x40400100:0x0029D01C poke=0x4040010C:{0x00010000|0x03010000|0|0xFF010000}
// PON_FIXTURE others: poke=0x40400110:{0x800|0x2000} poke=0x40400128:{1|1|3} poke=0x40400130:{5|9}

// ==== CDiskManRequest setters (inline, emitted out of line here) ===========================
// Each rewrites the whole info word with one byte changed.

// PON_TEST: conv=thiscall args={-1|0|5|0x3D|0x1FF} ret=int poke=0x4F00010C:{0|0x12345678|0xFFFFFFFF}
PON_FUNC(0x000F0818) BOOL CDiskManRequest::setFile(s32 file) {
    m_info.m_file = file == -1 ? 0xFF : (u8)file;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|7|0x1FF} ret=int poke=0x4F00010C:{0|0x12345678|0xFFFFFFFF}
PON_FUNC(0x000F0846) BOOL CDiskManRequest::setPriority(u8 priority) {
    m_info.m_priority = priority;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|7|0x1FF} ret=int poke=0x4F00010C:{0|0x12345678|0xFFFFFFFF}
PON_FUNC(0x000F086B) BOOL CDiskManRequest::setMemoryType(u8 type) {
    m_info.m_memoryType = type;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|2|0x1FF} ret=int poke=0x4F00010C:{0|0x12345678|0xFFFFFFFF}
PON_FUNC(0x000F0892) BOOL CDiskManRequest::setCacheType(u8 type) {
    m_info.m_cacheType = type;
    return TRUE;
}

// ==== CDiskManBackFile (1/2) ===============================================================

// PON_TEST: conv=thiscall ret=int poke=0x4F000110:{0|1|0xFFFFFFFE|0xFFFFFFFF}
PON_FUNC(0x000F08B9) BOOL CDiskManBackFile::addRef() {
    if (m_users == 0xFFFFFFFF)
        return FALSE;
    m_users++;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F08CC) CDiskManBackFile::CDiskManBackFile() {
    m_link = -1;
    m_isSetup = 0;
    m_releaseTime = 0;
    m_setupTime = 0;
    m_users = 0;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=int poke=0x4F000104:{0|1|2} poke=0x40000104:{0|1|1}
PON_FUNC(0x000F0919) BOOL CDiskManBackFile::operator==(const CDiskManBackFile& other) {
    return m_isSetup == other.m_isSetup;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000F092B) BOOL CDiskManBackFile::shutdown() {
    m_file.close();
    m_file.shutdown();
    m_link = -1;
    m_users = 0;
    m_releaseTime = 0;
    m_setupTime = 0;
    m_isSetup = 0;
    return TRUE;
}

// ==== CDiskManBack (1/4) ===================================================================

// PON_TEST: conv=thiscall args={0|1|1|2} ret=int use=back poke=0x4F000110:{0|1|0xFFFFFFFF}
PON_FUNC(0x000F0959) BOOL CDiskManBack::suspend(BOOL suspend) {
    if (!m_isSetup)
        return FALSE;
    if (suspend == TRUE) {
        if (m_suspendCount == 0xFFFFFFFF) {
            RimTrace("CDiskManBack::suspend():  Suspend count is maxed at %u!\n", m_suspendCount);
            return FALSE;
        }
        m_suspendCount++;
    } else {
        if (m_suspendCount == 0) {
            RimTrace("CDiskManBack::suspend():  Cannot unsuspend when not already suspended!\n");
            return FALSE;
        }
        m_suspendCount--;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|3|58|-1},ptr ret=int use=back use=files
PON_FUNC(0x000F099C) BOOL CDiskManBack::getFile(s32 handle, CDiskManBackFile** out) {
    if (!m_isSetup)
        return FALSE;
    CDiskManBackFile* file = &getFiles()[handle];
    if (!file->m_isSetup) {
        RimTrace("CDiskManBack::getFile():  Target file is shut down!  Failure!\n");
        return FALSE;
    }
    *out = file;
    return TRUE;
}

// The last user's release stamps the file for least-recently-used reuse.
// PON_TEST: conv=thiscall args={0|1|58} ret=int use=back use=files poke=0x4F000194:{0|1|2} poke=0x4F000218:{0|1|2}
PON_FUNC(0x000F09D0) BOOL CDiskManBack::releaseFile(s32 handle) {
    CDiskManBackFile* file = &getFiles()[handle];
    if (file->m_users)
        file->m_users--;
    if (file->m_users == 0)
        file->m_releaseTime = g_np3Ticker_0030ACE4.getTime();
    return TRUE;
}

// ---- request states ------------------------------------------------------------------
// PON_TEST: conv=thiscall args=0x40000100 ret=int use=back use=files use=request
PON_FUNC(0x000F0A03) BOOL CDiskManBack::requestStateReady(Request* request) {
    if ((request->m_flags & CDiskManRequest::FLAG_CANCELLED) == CDiskManRequest::FLAG_CANCELLED) {
        request->m_state = Request::STATE_DONE;
    } else if (!getFiles()[request->getFile()].m_isSetup) {
        RimTrace("CDiskManBack::requestStateReady():  File is invalid!  Request is terminating...\n");
        request->m_state = Request::STATE_FAILED;
    } else {
        request->m_state = Request::STATE_PROCESSING;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=int use=request
PON_FUNC(0x000F0A5B) BOOL CDiskManBack::requestStateFetched(Request* request) {
    if ((request->m_flags & CDiskManRequest::FLAG_CANCELLED) == CDiskManRequest::FLAG_CANCELLED)
        request->m_state = Request::STATE_DONE;
    else
        request->m_state = Request::STATE_COPYING;
    return TRUE;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=int use=request
PON_FUNC(0x000F0A7E) BOOL CDiskManBack::requestStateCopying(Request* request) {
    if ((request->m_flags & CDiskManRequest::FLAG_CANCELLED) == CDiskManRequest::FLAG_CANCELLED) {
        request->m_state = Request::STATE_DONE;
    } else {
        NP3_MemCopy((u8*)request->m_buffer + request->m_done, request->m_data, request->m_dataSize);
        request->m_state = Request::STATE_COPIED;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=int use=request
PON_FUNC(0x000F0AB9) BOOL CDiskManBack::notifyCaller(Request* request) {
    if (request->m_callback)
        request->m_callback(request->m_done, request->m_context, request->m_userData);
    return TRUE;
}

// Notification packet: request done (front-end id, bytes read).
// PON_TEST: conv=thiscall args=0x40000100 ret=int use=request
PON_FUNC(0x000F0AD8) BOOL CDiskManBack::notifyFront(Request* request) {
    m_courier.enqueuePacketBegin(CCourier::TYPE_NOTIFY, 1);
    m_courier.enqueuePacketDataU32s(2, request->m_frontId, request->m_done);
    m_courier.enqueuePacketEnd();
    return TRUE;
}

// Size of the named file: from an open slot, else through a temporary file.
// (A temporary file that fails to open counts as success, size -1.)
// PON_TEST: conv=thiscall args=str:a.bin|c.wad|zz.bin,ptr ret=int seeds=128 use=back use=files
// PON_TEST: stub=0x000F408D:{0|1|1} stub=0x000F3DDC:{0|1|1} stub=0x000F3E87:{0|1|1|2}
PON_FUNC(0x000F0B0A) BOOL CDiskManBack::getFileSizeInternal(const char* name, u32* size) {
    if (!m_isSetup)
        return FALSE;
    *size = 0xFFFFFFFF;
    for (u32 i = 0; i < DISKMAN_MAX_FILES; i++) {
        CDiskManBackFile* file = &getFiles()[i];
        if (file->m_isSetup == 1 && strcmp(file->m_file.m_name, name) == 0) {
            if (!file->m_file.getSize(size)) {
                RimTrace("CDiskManBack::getFileSizeInternal():  Failed to get size of file %s!\n", name);
                return FALSE;
            }
            return TRUE;
        }
    }
    CDiskManFile file;
    BOOL result = FALSE;
    if (!file.setup(name)) {
        RimTrace("CDiskManBack::getFileSizeInternal():  Failed to setup file %s!\n", name);
    } else {
        if (file.open(TRUE, FALSE, FALSE) == TRUE && !file.getSize(size))
            RimTrace("CDiskManBack::getFileSizeInternal():  Failed to get size of file %s!\n", name);
        else
            result = TRUE;
        file.shutdown();
    }
    return result;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|1|2}
PON_FUNC(0x000F0C00) BOOL CDiskManBack::setIdle() {
    if (m_idle != 1)
        m_idle = 1;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|1|2}
PON_FUNC(0x000F0C0C) BOOL CDiskManBack::clearIdle() {
    if (m_idle != 0)
        m_idle = 0;
    return TRUE;
}

// ==== CSingleton<CDiskManBack> ===============================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000F0C18) CSingleton<CDiskManBack>::CSingleton() {}

// 0x000F0C2A: inline, so that ~CDiskManBack inlines it as MSVC did; its
// out-of-line copy is validated as a generated function. The empty statement
// keeps clang from skipping the vptr store MSVC makes.
template <> inline __attribute__((used)) CSingleton<CDiskManBack>::~CSingleton() {
    ;
}

// The out-of-line destructor above, called by address as the original does.
void __thiscall CSingleton_DiskManBack_Dtor_000F0C2A(void* self);
PON_REF(0x000F0C2A, &CSingleton_DiskManBack_Dtor_000F0C2A);

// Slot 0 of the CSingleton<CDiskManBack> vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
template <> PON_FUNC(0x000F0C35) void* CSingleton<CDiskManBack>::scalarDeletingDestructor(u32 flags) {
    CSingleton_DiskManBack_Dtor_000F0C2A(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CDiskManCache allocation (template instances placed here) ==============================

extern "C" void CDiskManCache_Ctor_000F3807();
PON_REF(0x000F3807, &CDiskManCache_Ctor_000F3807);
extern "C" void CDiskManCache_Dtor_000F383F();
PON_REF(0x000F383F, &CDiskManCache_Dtor_000F383F);

// `p = count ? new T[count] : new T` as MSVC 7.1 compiled it (see Heap.cpp's
// NP3NewImpl): the array form stores the count in front of the elements and
// constructs them through the runtime's eh vector constructor iterator.
template <class T>
inline void DiskManNewImpl(T*& p, u32 count, void* ctor, void* dtor) {
    u32 bytes = count ? count * sizeof(T) : sizeof(T);
    if (count == 0) {
        p = new T;
    } else {
        u32* block = (u32*)T::operator new[](count * sizeof(T) + 4);
        T* array = NULL;
        if (block) {
            *block = count;
            array = (T*)(block + 1);
            eh_vector_constructor_iterator_001F93BA(array, sizeof(T), count, ctor, dtor);
        }
        p = array;
    }
    CHeap::trackAlloc(p, bytes);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000F0C51) void NP3New<CDiskManCache>(CDiskManCache*& p, u32 count) {
    DiskManNewImpl(p, count, (void*)&CDiskManCache_Ctor_000F3807, (void*)&CDiskManCache_Dtor_000F383F);
}

// Slot 0 of the CDiskManCache vftable: MSVC's vector deleting destructor.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0029CB9C
PON_FUNC(0x000F0CFF) void* CDiskManCache::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&CDiskManCache_Dtor_000F383F);
        if (flags & 1)
            CHeapBase::operator delete[](cookie);
        return cookie;
    }
    this->CDiskManCache::~CDiskManCache();
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CDiskManBackFile (2/2) ===============================================================

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F0D4D) CDiskManBackFile::~CDiskManBackFile() {
    shutdown();
}

// Opens the named file for reading.
// PON_TEST: conv=thiscall args=str:a.bin|d:/x.wad ret=int poke=0x4F000104:{0|0|0|1}
// PON_TEST: stub=0x000F3DDC:{0|1|1} stub=0x000F3E87:{0|1|1}
PON_FUNC(0x000F0D94) BOOL CDiskManBackFile::setup(const char* name) {
    BOOL result = FALSE;
    const char* error;
    if (m_isSetup == 1)
        return TRUE;
    if (!m_file.setup(name)) {
        error = "CDiskManBackFile::setup():  Failed to set up file %s!\n";
    } else if (!m_file.open(TRUE, FALSE, FALSE)) {
        error = "CDiskManBackFile::setup():  Failed to open file %s!\n";
    } else {
        m_releaseTime = 0;
        m_users = 1;
        m_setupTime = g_np3Ticker_0030ACE4.getTime();
        m_link = -1;
        m_isSetup = 1;
        return TRUE;
    }
    RimTrace(error, name);
    shutdown();
    return result;
}

// ==== CDiskManBack (2/4) ===================================================================

// PON_TEST: conv=thiscall args=str:a.bin,ptr ret=int
PON_FUNC(0x000F0E17) BOOL CDiskManBack::getFileSize(const char* name, u32* size) {
    return getFileSizeInternal(name, size);
}

// Answers the front end's file-size query (notification 0).
// PON_TEST: conv=thiscall args=str:a.bin ret=int out=0x000F0B0A:1:{0|0x1234}
PON_FUNC(0x000F0E1C) BOOL CDiskManBack::sendFileSize(const char* name) {
    u32 size = 0xFFFFFFFF;
    getFileSizeInternal(name, &size);
    m_courier.enqueuePacketBegin(CCourier::TYPE_NOTIFY, 0);
    m_courier.enqueuePacketDataU32(size);
    m_courier.enqueuePacketEnd();
    return TRUE;
}

// Opens the front end's file `handle` and links it with a back-end slot that
// has the same file open.
// PON_TEST: conv=thiscall args=str:a.bin|c.wad|d.big|zz.bin,{0|3|7} ret=int seeds=128 use=back use=files
// PON_TEST: stub=0x000F0D94:{0|1|1|1}
PON_FUNC(0x000F0E5A) BOOL CDiskManBack::captureFileFromFront(const char* name, s32 handle) {
    CDiskManBackFile* file = &getFiles()[handle];
    if (!file->setup(name)) {
        RimTrace("CDiskManBack::captureFileFromFront():  Failed to setup file %s!\n", name);
        return FALSE;
    }
    for (u32 i = DISKMAN_BACK_FILE_FIRST; i < DISKMAN_MAX_FILES; i++) {
        CDiskManBackFile* other = &getFiles()[i];
        if (other->m_isSetup == 1 && strcmp(other->m_file.m_name, name) == 0) {
            other->m_link = handle;
            file->m_link = i;
            break;
        }
    }
    return TRUE;
}

// Reports a finished request (callback or notification) unless its requester waits for it.
// PON_TEST: conv=thiscall args=0x40000100 ret=int use=request
PON_FUNC(0x000F0ED1) BOOL CDiskManBack::requestStateDone(Request* request) {
    if (!(request->m_flags & CDiskManRequest::FLAG_BLOCKING)) {
        if (request->m_frontId == -1)
            notifyCaller(request);
        else
            notifyFront(request);
        request->m_state = Request::STATE_NONE;
    }
    return TRUE;
}

// ==== template instances placed here ==========================================================

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} poke=0x4F00011C:{0|0|2} poke=0x4F000124:0x4F000100
// PON_TEST: poke=0x4F00010C:{0|3|4} stub=0x000DBE33:{0|3|4}
template <> PON_FUNC(0x000F0EFD) BOOL CChain<CDiskManRequestBack>::isFull() const {
    return m_growBy == 0 && getCount() == getCapacity();
}

// PON_TEST: ret=int poke=0x0030B6C0:{0|0x40000100}
template <> PON_FUNC(0x000F0F24) BOOL CSingleton<CDiskManCache>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030B6C0:{0|0x40000100}
template <> PON_FUNC(0x000F0F3F) BOOL CSingleton<CDiskManCache>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100}
template <> PON_FUNC(0x000F0F5A) void NP3Delete<CChainLink<CDiskManCacheSlot*> >(CChainLink<CDiskManCacheSlot*>*& p,
                                                                                 BOOL array) {
    if (p) {
        if (!array)
            delete p;
        else
            p->vectorDeletingDestructor(3);
        CHeap::trackFree(p);
        p = NULL;
    }
}

// ==== CDiskManBackFile operator= ==============================================================

// Reopens the other's file and copies its state (CDiskManFile::operator= is a
// virtual call through the member's vptr in the original).
// PON_TEST: conv=thiscall args={0x40000100|0x4F000100} ret=ptr poke=0x4F000114:0x0029D034
// PON_TEST: poke=0x40000100:0x0029BA04 poke=0x40000104:{0|1|1|2} poke=0x40000114:0x0029D034
// PON_TEST: poke=0x40000120:0x69622E61 poke=0x40000124:0x0000006E stub=0x000F0D94:{0|1|1|2}
PON_FUNC(0x000F0FA5) CDiskManBackFile& CDiskManBackFile::operator=(const CDiskManBackFile& other) {
    if (this != &other) {
        shutdown();
        if (other.m_isSetup == 1) {
            if (setup(other.m_file.m_name) == TRUE) {
                m_releaseTime = other.m_releaseTime;
                m_setupTime = other.m_setupTime;
                m_file = other.m_file;
                m_users = other.m_users;
                m_link = other.m_link;
            } else {
                RimTrace("CDiskManBackFile::operator=():  Failed to setup this file!\n");
            }
        }
    }
    return *this;
}

// ==== CDiskManBack (3/4) ===================================================================
// The request list's virtual methods are called through its vptr (as MSVC
// did); `requests` pointers keep clang from resolving them statically.

// Inserts a copy of the request, sorted: higher priority first; within one
// priority, requests of one file stay together, new ones in file order.
// PON_TEST: conv=thiscall args=0x40000100,{0|0x40100100},{0|0x40200100} ret=int seeds=256 use=back use=request
// PON_TEST: poke=0x4F002180:0x00292CD4 poke=0x4F00217C:{5|0xFFFFFFFD|0x7FFFFFFF}
// PON_TEST: execute=0x000F3CB5,0x000F42FB,0x000F0243,0x000F0818,0x000F0846,0x000F086B,0x000F0892
// PON_TEST: execute=0x000F3CE8,0x000F4359 stub=0x000F0EFD:{0|0|0|1} stub=0x00013833:{-1|0|0|0} stub=0x000DBE4C:{-1|1|2|-1}
// PON_TEST: stub=0x00014878:{0x40300100|0x40300100|0x40400100} use=others
PON_FUNC(0x000F100A) BOOL CDiskManBack::addRequest(const Request& request, s32* outId, s32* outIndex) {
    BOOL result = FALSE;
    Request copy;
    s32 index = -1;
    CChain<Request>* requests = &m_requests;
    if (requests->isFull() == TRUE) {
        RimTrace("CDiskManBack::addRequest():  Out of requests!\n");
        return FALSE;
    }
    copy = request;
    m_cs.enter();
    copy.m_id = m_nextRequestId;
    if (outId)
        *outId = m_nextRequestId;
    m_nextRequestId++;
    if (m_nextRequestId == -2)
        m_nextRequestId = 0;
    s32 i = requests->getFirst();
    Request* prev = NULL;
    while (i != -1) {
        Request* r = (*requests)[i];
        if (r->m_info.m_priority < copy.m_info.m_priority)
            break;
        if (r->m_info.m_priority == copy.m_info.m_priority) {
            if (prev && copy.getFile() == prev->getFile() && copy.getFile() != r->getFile())
                break;
            if (r->getFile() == copy.getFile() && r->m_state == Request::STATE_READY && r->m_offset > copy.m_offset)
                break;
        }
        prev = r;
        i = requests->getNext(i);
    }
    if (requests->add(&copy, i, &index)) {
        if (outIndex)
            *outIndex = index;
        result = TRUE;
    } else {
        RimTrace("CDiskManBack::addRequest():  Failed to insert request!\n");
    }
    m_cs.leave();
    return result;
}

// A read request from the front end (whose id comes back with the result).
// PON_TEST: conv=thiscall args=int,int,ptr,int,int ret=int use=back stub=0x000F100A:{0|1|1}
// PON_TEST: execute=0x000F3CB5,0x000F42FB,0x000F0243,0x000F0818,0x000F0846,0x000F086B,0x000F0892
PON_FUNC(0x000F11B2) BOOL CDiskManBack::requestReadFromFront(SDiskManRequestInfo info, u32 offset, void* buffer, u32 size,
                                                          s32 frontId) {
    BOOL result = FALSE;
    Request request;
    if (m_isSetup) {
        request.m_flags &= ~(CDiskManRequest::FLAG_CANCELLED | CDiskManRequest::FLAG_BLOCKING);
        request.m_slot = -1;
        request.m_info = info;
        request.m_offset = offset;
        request.m_buffer = buffer;
        request.m_size = size;
        request.m_frontId = frontId;
        request.m_callback = NULL;
        request.m_context = NULL;
        request.m_userData = 0;
        request.m_state = Request::STATE_READY;
        request.m_done = 0;
        request.m_data = NULL;
        request.m_dataSize = 0;
        if (!addRequest(request, NULL, NULL))
            RimTrace("CDiskManBack::requestReadFromFront():  Failed to add request to list!\n");
        else
            result = TRUE;
    }
    return result;
}

// Marks the front end's request cancelled; its state machine then ends it.
// PON_TEST: conv=thiscall args={9|5|-1} ret=int use=back poke=0x4F002180:0x00292CD4
// PON_TEST: stub=0x00013833:{-1|0|0} stub=0x000DBE4C:{-1|1|2|-1} stub=0x00014878:{0x40000100|0x40300100} use=request use=others
PON_FUNC(0x000F1253) BOOL CDiskManBack::cancelRequest(s32 frontId) {
    if (!m_isSetup)
        return FALSE;
    CChain<Request>* requests = &m_requests;
    for (s32 i = requests->getFirst(); i != -1; i = requests->getNext(i)) {
        Request* r = (*requests)[i];
        if (frontId == r->m_frontId) {
            r->m_flags |= CDiskManRequest::FLAG_CANCELLED;
            break;
        }
    }
    return TRUE;
}

// A back-end file slot (58..61) for the named file: the one that has it open,
// else a free one, else the least recently released one (its cached data is
// dropped). The slot is linked with a front-end slot of the same file.
// PON_TEST: conv=thiscall args=str:a.bin|c.wad|d.big|zz.bin,ptr ret=int seeds=256 use=back use=files
// PON_TEST: poke=0x4F001F7C:{1|1|1|0} poke=0x4F002000:{1|1|1|0} poke=0x4F001F74:{0|5} poke=0x4F001FF8:{3|0x100}
// PON_TEST: poke=0x4F001F70:{1|1|1|0} poke=0x4F001FF4:{1|1|1|0} poke=0x4F002078:{1|1|1|0} poke=0x4F002084:{1|1|1|0}
// PON_TEST: poke=0x4F0020FC:{1|1|1|0} poke=0x4F002108:{1|1|1|0} poke=0x4F00207C:{0x500|0xF00}
// PON_TEST: stub=0x000F064A:{0x1000|0x2000} stub=0x000F0D94:{0|1|1|1} execute=0x000F0F3F poke=0x0030B6C0:0x4D000000
PON_FUNC(0x000F129C) BOOL CDiskManBack::getFileHandle(const char* name, s32* handle) {
    s32 lru = -1;
    u32 lruAge = 0;
    s32 freeSlot = -1;
    *handle = -1;
    u32 now = g_np3Ticker_0030ACE4.getTime();
    u32 i;
    for (i = DISKMAN_BACK_FILE_FIRST; i < DISKMAN_MAX_FILES; i++) {
        CDiskManBackFile* file = &getFiles()[i];
        if (file->m_isSetup == 1) {
            if (strcmp(file->m_file.m_name, name) == 0) {
                file->addRef();
                *handle = i;
                break;
            }
            if (file->m_users == 0 && now - file->m_releaseTime > lruAge) {
                lru = i;
                lruAge = now - file->m_releaseTime;
            }
        } else if (freeSlot == -1) {
            freeSlot = i;
        }
    }
    if (i >= DISKMAN_MAX_FILES) {
        if (freeSlot != -1) {
            if (!getFiles()[freeSlot].setup(name))
                goto setupFailed;
            *handle = freeSlot;
        } else {
            if (lru == -1) {
                RimTrace("CDiskManBack::getFileHandle():  File list is full!\n");
                return FALSE;
            }
            CSingleton<CDiskManCache>::getInstance()->unbindFile(lru);
            for (u32 j = 0; j < DISKMAN_BACK_FILE_FIRST; j++) {
                CDiskManBackFile* file = &getFiles()[j];
                if (file->m_isSetup == 1 && file->m_link == lru) {
                    file->m_link = -1;
                    break;
                }
            }
            CDiskManBackFile* file = &getFiles()[lru];
            file->shutdown();
            if (!file->setup(name))
                goto setupFailed;
            *handle = lru;
        }
    }
    if (*handle != -1) {
        CDiskManBackFile* file = &getFiles()[*handle];
        if (file->m_link == -1) {
            for (u32 j = 0; j < DISKMAN_BACK_FILE_FIRST; j++) {
                CDiskManBackFile* other = &getFiles()[j];
                if (other->m_isSetup == 1 && strcmp(other->m_file.m_name, name) == 0) {
                    other->m_link = *handle;
                    file->m_link = j;
                    break;
                }
            }
        }
    }
    return TRUE;
setupFailed:
    RimTrace("CDiskManBack::getFileHandle():  Failed to setup file!\n");
    return FALSE;
}

// Unlocks the request's cache slot, releases its back-end file and takes it
// off the list.
// PON_TEST: conv=thiscall args=0x40000100,{0|3} ret=int use=back use=request poke=0x4F002180:0x00292CD4
// PON_TEST: poke=0x4000010C:{0x00010000|0x3A010002|0x3D000001|0x3E000000|0xFF000000} stub=0x000DB91F:{0|1|1}
// PON_TEST: execute=0x000F0F3F poke=0x0030B6C0:0x4D000000 dead=0x000F14A3-0x000F14A5
// (dead: MSVC evaluates getFile() == 0xFF ? -1 : file again for the call; that
// `or ecx, -1` only runs for 0xFF, which the first test already sent away.)
PON_FUNC(0x000F1443) BOOL CDiskManBack::removeRequest(Request* request, s32 index) {
    BOOL result = TRUE;
    s32 slot = request->m_slot;
    if (slot != -1) {
        CSingleton<CDiskManCache>::getInstance()->lockSlot(request->m_info.m_cacheType, slot, FALSE);
        request->m_slot = -1;
    }
    m_cs.enter();
    u32 file = (u32)request->getFile();
    if (file != (u32)-1 && file >= DISKMAN_BACK_FILE_FIRST && file < DISKMAN_MAX_FILES)
        releaseFile(request->getFile());
    CChain<Request>* requests = &m_requests;
    if (!requests->remove(index, NULL)) {
        RimTrace("CDiskManBack::removeRequest():  Failed to remove request!\n");
        result = FALSE;
    }
    m_cs.leave();
    return result;
}

// The front end closed its file `handle`: unlink it, drop its cached data, shut it down.
// PON_TEST: conv=thiscall args={0|3|7} ret=int use=back use=files execute=0x000F0F3F poke=0x0030B6C0:0x4D000000
// PON_TEST: poke=0x4F001FEC:{0|3|-1} poke=0x4F002070:{3|0|-1}
PON_FUNC(0x000F14E2) BOOL CDiskManBack::releaseFileFromFront(s32 handle) {
    CDiskManBackFile* file = &getFiles()[handle];
    for (u32 i = DISKMAN_BACK_FILE_FIRST; i < DISKMAN_MAX_FILES; i++) {
        CDiskManBackFile* other = &getFiles()[i];
        if (other->m_isSetup == 1 && other->m_link == handle) {
            other->m_link = -1;
            break;
        }
    }
    CSingleton<CDiskManCache>::getInstance()->unbindFile(handle);
    file->shutdown();
    return TRUE;
}

// Handles every packet the front end sent: read / cancel requests, file
// capture / release, file-size queries.
// PON_TEST: conv=thiscall ret=int seeds=256 use=back
// (The type and id lists differ in length class so that every combination comes up.)
// PON_TEST: stub=0x000EDCF7:{0|1|1|1} out=0x000EDCF7:0:{0|1|1|1|2|3|4} out=0x000EDCF7:1:{0|1|2|3|0|4|0|1}
// PON_TEST: out=0x000EDCF7:2:{0|8|0x64} stub=0x000F11B2:{0|1} stub=0x000F1253:{0|1} stub=0x000F0E5A:{0|1}
// PON_TEST: stub=0x000F14E2:{0|1} out=0x000EDE2D:2:{0x3A010002|0x00020001} out=0x000EDE2D:3:{9|5}
// PON_TEST: out=0x000EDE2D:4:{0x800|0x1800} out=0x000EDE2D:5:{0x40800000|0x40810000} out=0x000EDE2D:6:{0x1000|0x40}
// PON_TEST: out=0x000EDE03:0:{3|7|60}
PON_FUNC(0x000F1536) BOOL CDiskManBack::receivePackets() {
    u32 type = 0;
    u32 id = 0;
    u32 size = 0;
    while (m_courier.receivePacket(&type, &id, &size) == TRUE) {
        switch (type) {
        case CCourier::TYPE_SYSTEM:
            if (id != 0)
                goto unknownId;
            break;
        case CCourier::TYPE_REQUEST:
            switch (id) {
            case 0: {   // read
                u32 info = 0;
                u32 frontId = 0;
                u32 offset = 0;
                u32 buffer = 0;
                u32 bytes = 0;
                m_courier.dequeuePacketDataU32s(5, &info, &frontId, &offset, &buffer, &bytes);
                if (!requestReadFromFront(*(SDiskManRequestInfo*)&info, offset, (void*)buffer, bytes, frontId)) {
                    RimTrace("CDiskManBack::receivePackets():  Failed to request read!\n");
                    m_courier.enqueuePacketBegin(CCourier::TYPE_NOTIFY, 1);
                    m_courier.enqueuePacketDataU32s(2, frontId, 0);
                    m_courier.enqueuePacketEnd();
                }
                break;
            }
            case 1: {   // cancel
                u32 frontId = 0;
                m_courier.dequeuePacketDataU32(&frontId);
                if (!cancelRequest(frontId))
                    RimTrace("CDiskManBack::receivePackets():  Failed to cancel request!\n");
                break;
            }
            case 2: {   // capture a file
                u32 handle = 0xFFFFFFFF;
                char name[DISKMAN_MAX_FILENAME] = {0};
                m_courier.dequeuePacketDataU32(&handle);
                m_courier.dequeuePacketData(name, DISKMAN_MAX_FILENAME);
                if (!captureFileFromFront(name, handle))
                    RimTrace("CDiskManBack::receivePackets():  Failed to capture file!\n");
                break;
            }
            case 3: {   // release a file
                u32 handle = 0xFFFFFFFF;
                m_courier.dequeuePacketDataU32(&handle);
                if (!releaseFileFromFront(handle))
                    RimTrace("CDiskManBack::receivePackets():  Failed to release file!\n");
                break;
            }
            default:
                goto unknownId;
            }
            break;
        case CCourier::TYPE_FILE: {
            if (id != 0)
                goto unknownId;
            char name[DISKMAN_MAX_FILENAME] = {0};
            m_courier.dequeuePacketData(name, DISKMAN_MAX_FILENAME);
            sendFileSize(name);
            break;
        }
        case CCourier::TYPE_NOTIFY:
            RimTrace("CDiskManBack::receivePackets():  Back End should not receive notifications!\n");
            m_courier.dequeuePacketData(NULL, size);
            break;
        default:
            RimTrace("CDiskManBack::receivePackets():  Unknown command type %i encountered!  Skipping...\n", type);
            m_courier.dequeuePacketData(NULL, size);
            break;
        unknownId:
            RimTrace("CDiskManBack::receivePackets():  Unknown command ID %i encountered!\n", id);
            m_courier.dequeuePacketData(NULL, size);
            break;
        }
    }
    return TRUE;
}

// Fetches the next piece of the request into a cache slot (locking it).
// PON_TEST: conv=thiscall args=0x40000100 ret=int seeds=128 use=back use=request poke=0x4F0021B4:{0|1}
// PON_TEST: execute=0x000F0F3F poke=0x0030B6C0:0x4D000000 stub=0x000F34B4:{0|1|1|1} out=0x000F34B4:5:{-1|3}
// PON_TEST: out=0x000F34B4:7:{0|0x40A00000} out=0x000F34B4:8:{0|0x800|0} out=0x000F34B4:9:{0|1|2} stub=0x000F3040:{0|1}
PON_FUNC(0x000F1755) BOOL CDiskManBack::requestStateProcessing(Request* request) {
    s32 slot = -1;
    void* data = NULL;
    u32 dataSize = 0;
    BOOL fromDisk = FALSE;
    if ((request->m_flags & CDiskManRequest::FLAG_CANCELLED) == CDiskManRequest::FLAG_CANCELLED) {
        request->m_state = Request::STATE_DONE;
        return TRUE;
    }
    u32 offset = request->m_offset + request->m_done;
    u32 size = request->m_size - request->m_done;
    s32 file = request->getFile();
    if (!CSingleton<CDiskManCache>::getInstance()->fetch(file, offset, size, request->m_info.m_cacheType, m_cacheOnly,
                                                         &slot, TRUE, &data, &dataSize, &fromDisk)) {
        RimTrace("CDiskManBack::requestStateProcessing():  Fetch failed!\n");
        return FALSE;
    }
    if (dataSize == 0) {
        if (m_cacheOnly == 0 && !CSingleton<CDiskManCache>::getInstance()->getIsEntireCacheLocked(request->m_info.m_cacheType)) {
            RimTrace("CDiskManBack::requestStateProcessing():  Fetch impossible!\n");
            return FALSE;
        }
    } else {
        if (fromDisk == TRUE)
            m_diskRead = 1;
        request->m_dataSize = dataSize;
        request->m_data = data;
        request->m_slot = slot;
        request->m_state = Request::STATE_FETCHED;
    }
    return TRUE;
}

// Advances past the copied piece and unlocks its slot: done, or fetch the next piece.
// PON_TEST: conv=thiscall args=0x40000100 ret=int use=request execute=0x000F0F3F poke=0x0030B6C0:0x4D000000
// PON_TEST: poke=0x4000012C:{0|0x7C0|0x800} poke=0x40000118:{0x800|0x1000}
PON_FUNC(0x000F1857) BOOL CDiskManBack::requestStateCopied(Request* request) {
    if ((request->m_flags & CDiskManRequest::FLAG_CANCELLED) == CDiskManRequest::FLAG_CANCELLED) {
        request->m_state = Request::STATE_DONE;
    } else {
        request->m_done += request->m_dataSize;
        s32 slot = request->m_slot;
        if (slot != -1)
            CSingleton<CDiskManCache>::getInstance()->lockSlot(request->m_info.m_cacheType, slot, FALSE);
        request->m_slot = -1;
        request->m_data = NULL;
        request->m_dataSize = 0;
        request->m_state = request->m_done == request->m_size ? Request::STATE_DONE : Request::STATE_PROCESSING;
    }
    return TRUE;
}

// ==== CChain<CDiskManCacheSlot*> (CDiskManCache's slot lists) ===============================
// The template's code (see Heap.cpp, whose CHeapRecord instance has the same
// bodies) instantiated for slot pointers; the linker placed these copies here.
// Links are 0x10 bytes: index, next, prev, slot pointer.

typedef CDiskManCacheSlot* SlotPtr;
typedef CChain<SlotPtr> SlotChain;
typedef CChainLink<SlotPtr> SlotLink;

// The specializations defined below, declared before their first use.
template <> BOOL SlotChain::getLink(u32 index, SlotLink** out) const;
template <> u32 SlotChain::getCapacity() const;
template <> s32 SlotChain::getNext(s32 index) const;
template <> BOOL SlotChain::add(const SlotPtr* data, s32 before, s32* outIndex);
template <> BOOL SlotChain::grow();
template <> SlotChain::CChain();
template <> void NP3New<SlotLink>(SlotLink*& p, u32 count);
template <> void NP3New<SlotChain>(SlotChain*& p, u32 count);

// Compiled-out allocation-naming hook (the empty function every link class's
// destructor was folded with); see Heap.cpp.
void NP3_NameAllocation_00023ECD(const void* p, const char* name);
PON_REF(0x00023ECD, &NP3_NameAllocation_00023ECD);
// The out-of-line CChainLink constructor the array form passes (folded with
// the identical one of CChainLink<u16>, whose copy NP3.cpp's range keeps; same
// name there).
extern "C" void CChainLink_u16_Ctor_000CDF1E();
PON_REF(0x000CDF1E, &CChainLink_u16_Ctor_000CDF1E);
// The out-of-line ~CChain<CDiskManCacheSlot*> (0x000F18BD, generated from the
// explicit instantiation at the end of this file) and the constructor, by address.
extern "C" void SlotChain_Dtor_000F18BD();
PON_REF(0x000F18BD, &SlotChain_Dtor_000F18BD);
extern "C" void SlotChain_Ctor_000F2AC2();
PON_REF(0x000F2AC2, &SlotChain_Ctor_000F2AC2);
PON_REF(0x000D8EED, &NP3Delete<SlotChain>);

// "chain": a CChain<CDiskManCacheSlot*> at `this` that is its own root, with
// four links at 0x4E000000 (stride 0x10) listed 0 -> 1 -> 2 -> 3, holding
// slot pointers 0x4D000100.. ("links").
// PON_FIXTURE chain: poke=0x4F000100:0x0029C05C poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:4 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE chain: poke=0x4F000110:{0x4E000000|0x4E000000|0x4E000010|0} poke=0x4F000114:{0x4E000030|0x4E000030|0x4E000000|0}
// PON_FIXTURE chain: poke=0x4F000118:{0|0x4E000040} poke=0x4F00011C:{0|2} poke=0x4F000120:0 poke=0x4F000124:0x4F000100
// PON_FIXTURE chain: poke=0x4F000128:0x4E000000 poke=0x4F00012C:0 poke=0x4F000130:0 use=links
// PON_FIXTURE links: poke=0x4E000000:0 poke=0x4E000004:0x4E000010 poke=0x4E000008:0 poke=0x4E00000C:{0x4D000100|0x4D000300}
// PON_FIXTURE links: poke=0x4E000010:1 poke=0x4E000014:0x4E000020 poke=0x4E000018:0x4E000000 poke=0x4E00001C:{0x4D000200|0x4D000100}
// PON_FIXTURE links: poke=0x4E000020:2 poke=0x4E000024:0x4E000030 poke=0x4E000028:0x4E000010 poke=0x4E00002C:{0x4D000300|0x4D000200}
// PON_FIXTURE links: poke=0x4E000030:3 poke=0x4E000034:0 poke=0x4E000038:0x4E000020 poke=0x4E00003C:{0x4D000400|0x4D000100}
// "other": a second chain at 0x4F800100 (links at 0x4E800000) like "chain".
// PON_FIXTURE other: poke=0x4F800100:0x0029C05C poke=0x4F800104:{1|1|1|0} poke=0x4F800108:4 poke=0x4F80010C:{4|4|4|3}
// PON_FIXTURE other: poke=0x4F800110:0x4E800000 poke=0x4F800114:0x4E800030 poke=0x4F800118:0 poke=0x4F80011C:{0|0|0|2}
// PON_FIXTURE other: poke=0x4F800120:0 poke=0x4F800124:0x4F800100 poke=0x4F800128:0x4E800000
// PON_FIXTURE other: poke=0x4F80012C:0 poke=0x4F800130:0
// PON_FIXTURE other: poke=0x4E800000:0 poke=0x4E800004:0x4E800010 poke=0x4E800008:0 poke=0x4E80000C:{0x4D000100|0x4D000300}
// PON_FIXTURE other: poke=0x4E800010:1 poke=0x4E800014:0x4E800020 poke=0x4E800018:0x4E800000 poke=0x4E80001C:{0x4D000200|0x4D000100}
// PON_FIXTURE other: poke=0x4E800020:2 poke=0x4E800024:0x4E800030 poke=0x4E800028:0x4E800010 poke=0x4E80002C:{0x4D000300|0x4D000200}
// PON_FIXTURE other: poke=0x4E800030:3 poke=0x4E800034:0 poke=0x4E800038:0x4E800020 poke=0x4E80003C:{0x4D000400|0x4D000400}
// "heapnone": CHeap::s_heap is 0 or a heap that is set up or not.
// PON_FIXTURE heapnone: poke=0x0030ACF4:{0|0x4F900100|0x4F900100} poke=0x4F900104:{0|1} execute=0x000EED20,0x000EE4AE

// Slot 6 of every CChain vftable (the linker kept this one copy).
// PON_TEST: conv=thiscall args=ptr,{0|0x40100100} ret=int poke=0x4F000104:{0|1|1} poke=0x4F000100:0x0029C05C
// PON_TEST: stub=0x000F280E:{0|1|2}
template <> PON_FUNC(0x000F18C8) BOOL SlotChain::append(const SlotPtr* data, s32* outIndex) {
    if (!m_isSetup)
        return FALSE;
    return add(data, -1, outIndex) != 0;
}

// PON_TEST: conv=thiscall args={0|2|4|-1},ptr ret=int use=chain execute=0x000F191E
template <> PON_FUNC(0x000F18EA) BOOL SlotChain::get(u32 index, SlotPtr** out) const {
    SlotLink* link = NULL;
    if (m_isSetup && getLink(index, &link)) {
        *out = &link->m_data;
        return TRUE;
    }
    return FALSE;
}

// Link `index`, counted over this block and the ones after it.
// PON_TEST: conv=thiscall args={0|3|4|5|9|-1},ptr ret=int use=chain
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <> PON_FUNC(0x000F191E) BOOL SlotChain::getLink(u32 index, SlotLink** out) const {
    if (index < m_count) {
        *out = &m_links[index];
        return TRUE;
    }
    if (m_next && m_next->getLink(index - m_count, out))
        return TRUE;
    return FALSE;
}

// PON_TEST: conv=thiscall args=int ret=ptr
template <> PON_FUNC(0x000F1956) SlotPtr* SlotChain::getElement(u32 index) {
    return &getLinkFast(index)->m_data;
}

// Moves link `index` (all used links for -1) to the free list; copies the
// element to *out first.
// PON_TEST: conv=thiscall args={-1|0|1|2|3|-1},{0|0x40100100|0x4E000014} ret=int seeds=256 use=chain
// (In this instance MSVC inlined isEmpty() as the count test.)
// PON_TEST: execute=0x000F191E
template <> PON_FUNC(0x000F1965) BOOL SlotChain::remove(s32 index, SlotPtr* out) {
    if (!m_isSetup)
        return FALSE;
    if (index == -1) {
        if (getCount() != 0) {
            m_root->m_tail->m_next = m_root->m_free;
            if (m_root->m_free)
                m_root->m_free->m_prev = m_root->m_tail;
            m_root->m_free = m_root->m_head;
            m_root->m_head = NULL;
            m_root->m_tail = NULL;
            m_root->m_used = 0;
        }
        return TRUE;
    }
    SlotLink* link = NULL;
    if (!getLink(index, &link))
        return FALSE;
    if (out)
        *out = link->m_data;
    if (m_root->m_head == link) {
        if (link->m_next)
            link->m_next->m_prev = NULL;
        m_root->m_head = m_root->m_head->m_next;
    }
    if (m_root->m_tail == link) {
        if (link->m_prev)
            link->m_prev->m_next = NULL;
        m_root->m_tail = m_root->m_tail->m_prev;
    }
    if (link->m_prev)
        link->m_prev->m_next = link->m_next;
    if (link->m_next)
        link->m_next->m_prev = link->m_prev;
    link->m_prev = NULL;
    if (m_root->m_free == NULL) {
        link->m_next = NULL;
    } else {
        link->m_next = m_root->m_free;
        m_root->m_free->m_prev = link;
    }
    m_root->m_free = link;
    m_root->m_used--;
    return TRUE;
}

// Moves link `index` in front of link `before` (-1 = to the end).
// PON_TEST: conv=thiscall args={0|1|2|3},{-1|0|1|2|3|7} ret=int seeds=256 use=chain execute=0x000F191E
template <> PON_FUNC(0x000F1A90) BOOL SlotChain::move(s32 index, s32 before) {
    SlotLink* link = NULL;
    SlotLink* target = NULL;
    if (!m_isSetup)
        return FALSE;
    if (index == before || m_root->m_head == m_root->m_tail)
        return TRUE;
    if (!getLink(index, &link))
        return FALSE;
    if (link->m_next && link->m_next->m_index == before)
        return TRUE;
    if (before != -1 && !getLink(before, &target))
        return FALSE;
    if (m_root->m_head == link) {
        m_root->m_head->m_next->m_prev = NULL;
        m_root->m_head = m_root->m_head->m_next;
    }
    if (m_root->m_tail == link) {
        m_root->m_tail->m_prev->m_next = NULL;
        m_root->m_tail = m_root->m_tail->m_prev;
    }
    if (link->m_prev)
        link->m_prev->m_next = link->m_next;
    if (link->m_next)
        link->m_next->m_prev = link->m_prev;
    if (before == -1) {
        link->m_prev = m_root->m_tail;
        link->m_next = NULL;
        m_root->m_tail->m_next = link;
        m_root->m_tail = link;
    } else {
        link->m_prev = target->m_prev;
        link->m_next = target;
        if (target->m_prev)
            target->m_prev->m_next = link;
        target->m_prev = link;
        if (target == m_root->m_head)
            m_root->m_head = link;
    }
    return TRUE;
}

// Exchanges the list positions of links a and b.
// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3|7} ret=int seeds=256 use=chain execute=0x000F191E
template <> PON_FUNC(0x000F1BD6) BOOL SlotChain::swap(s32 a, s32 b) {
    SlotLink* la = NULL;
    SlotLink* lb = NULL;
    if (!m_isSetup)
        return FALSE;
    if (a == b || m_root->m_head == m_root->m_tail)
        return TRUE;
    if (!getLink(a, &la) || !getLink(b, &lb))
        return FALSE;
    SlotLink* aNext = la->m_next;
    SlotLink* aPrev = la->m_prev;
    if (la == lb->m_next) {
        la->m_next = lb;
    } else {
        la->m_next = lb->m_next;
        if (lb->m_next)
            lb->m_next->m_prev = la;
    }
    if (la == lb->m_prev) {
        la->m_prev = lb;
    } else {
        la->m_prev = lb->m_prev;
        if (lb->m_prev)
            lb->m_prev->m_next = la;
    }
    if (lb == aNext) {
        lb->m_next = la;
    } else {
        lb->m_next = aNext;
        if (aNext)
            aNext->m_prev = lb;
    }
    if (lb == aPrev) {
        lb->m_prev = la;
    } else {
        lb->m_prev = aPrev;
        if (aPrev)
            aPrev->m_next = lb;
    }
    SlotLink* head = m_root->m_head;
    if (head == la)
        m_root->m_head = lb;
    else if (head == lb)
        m_root->m_head = la;
    SlotLink* tail = m_root->m_tail;
    if (tail == la)
        m_root->m_tail = lb;
    else if (tail == lb)
        m_root->m_tail = la;
    return TRUE;
}

// Linear search from link `start` (-1: from the head, or the tail when
// direction != 1) for the slot pointer *key.
// PON_TEST: conv=thiscall args=ptr,ptr,{1|0|-1},{-1|-1|0|2|9} ret=int seeds=256 use=chain
// (In this instance MSVC inlined isEmpty() as the count test.)
// PON_TEST: poke=0x40000100:{0x4D000100|0x4D000200|0x4D000400|0x4D000500} execute=0x000F191E
template <> PON_FUNC(0x000F1CFD) BOOL SlotChain::find(const SlotPtr* key, SlotLink** out, s32 direction, s32 start) {
    SlotLink* link = NULL;
    *out = NULL;
    if (getCount() == 0)
        return TRUE;
    if (start == -1) {
        link = direction == 1 ? m_root->m_head : m_root->m_tail;
    } else if (!getLink(start, &link)) {
        return FALSE;
    }
    if (direction == 1) {
        while (link && !(link->m_data == *key))
            link = link->m_next;
    } else {
        while (link && !(link->m_data == *key))
            link = link->m_prev;
    }
    *out = link;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=int seeds=256 use=chain use=other
// PON_TEST: execute=0x000F1E5E,0x00013833,0x000F191E,0x000F1E77 argmask=0x000F1E5E:0:0 argmask=0x000F1E5E:1:0
// (argmask: the harness counts the original's register saves `push edi`, scheduled
// after the first body instruction, as an argument of the first getCapacity() call.)
template <> PON_FUNC(0x000F1D8A) BOOL SlotChain::operator==(const CChain& other) const {
    if (m_isSetup != other.m_isSetup || getCount() != other.getCount())
        return FALSE;
    u32 otherCapacity = other.getCapacity();
    if (getCapacity() != otherCapacity || m_growBy != other.m_growBy)
        return FALSE;
    SlotLink* la = NULL;
    SlotLink* lb = NULL;
    s32 i = getFirst();
    s32 j = other.getFirst();
    while (i != -1) {
        if (j == -1)
            return TRUE;
        if (!getLink(i, &la) || !other.getLink(j, &lb) || !(la->m_data == lb->m_data))
            return FALSE;
        i = getNext(i);
        j = other.getNext(j);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|4|0x10} poke=0x4F000120:{0|0x4F800100}
template <> PON_FUNC(0x000F1E5E) u32 SlotChain::getCapacity() const {
    if (!m_next)
        return m_count;
    return m_next->getCapacity() + m_count;
}

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int use=chain execute=0x000F191E
template <> PON_FUNC(0x000F1E77) s32 SlotChain::getNext(s32 index) const {
    SlotLink* link = NULL;
    if (m_isSetup && getLink(index, &link) && link->m_next)
        return link->m_next->m_index;
    return -1;
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=heapnone
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <> PON_FUNC(0x000F1EAA) BOOL SlotChain::allocateLinks(u32 count) {
    BOOL possible = FALSE;
    CHeap::getIsAllocationPossible(count * sizeof(SlotLink) + 4, &possible);
    if (!possible)
        return FALSE;
    NP3New(m_links, count);
    if (!CHeap::s_heap || !CHeap::getInstance()->m_isSetup)
        NP3_NameAllocation_00023ECD(m_links, "CChainLinks");
    return TRUE;
}

// The harness counts the original's `push edi` (a register save scheduled after
// the first body instruction) as a second argument of 0x000E6242: argmask hides it.
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000F1F0C) void NP3New<SlotLink>(SlotLink*& p, u32 count) {
    u32 bytes = count ? count * sizeof(SlotLink) : sizeof(SlotLink);
    if (count == 0) {
        p = new SlotLink;
    } else {
        u32* block = (u32*)SlotLink::operator new[](count * sizeof(SlotLink) + 4);
        SlotLink* array = NULL;
        if (block) {
            *block = count;
            array = (SlotLink*)(block + 1);
            eh_vector_constructor_iterator_001F93BA(array, sizeof(SlotLink), count, (void*)&CChainLink_u16_Ctor_000CDF1E,
                                                    (void*)&NP3_NameAllocation_00023ECD);
        }
        p = array;
    }
    CHeap::trackAlloc(p, bytes);
}

// Slot 0 of the CChain<CDiskManCacheSlot*> vftable: MSVC's vector deleting destructor.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0029C05C
template <> PON_FUNC(0x000F1FA3) void* SlotChain::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&SlotChain_Dtor_000F18BD);
        if (flags & 1)
            operator delete[](cookie);
        return cookie;
    }
    this->CChain::~CChain();
    if (flags & 1)
        operator delete(this);
    return this;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr use=other execute=0x00013833,0x000F1E77,0x000F191E
// PON_TEST: poke=0x4F800104:{0|1|1} stub=0x0014C59A:{0|1|1} execute=0x000F18EA,0x000F1E5E poke=0x4F800100:0x0029C05C
// PON_TEST: poke=0x4F000100:0x0029C05C argmask=0x00013833:0:0
// (argmask: the harness counts the original's `push edi`, a register save right
// before the getFirst() call, as an argument of that call.)
template <> PON_FUNC(0x000F235C) SlotChain& SlotChain::operator=(const CChain& other) {
    if (this != &other) {
        shutdown();
        if (other.m_isSetup == 1 && setup(other.getCapacity(), other.m_growBy, other.m_less, other.m_greater) == 1) {
            for (s32 i = other.getFirst(); i != -1; i = other.getNext(i)) {
                SlotPtr* data = NULL;
                if (other.get(i, &data) == 1)
                    append(data, NULL);
            }
        }
    }
    return *this;
}

// Takes a free link (growing the chain if needed), copies *data into it and
// links it in front of `before` (-1 = at the end).
// PON_TEST: conv=thiscall args={0x40000100|0x4E000040},{-1|-1|0|2|3|9},{0|0x40200100} ret=int seeds=256 use=chain
// PON_TEST: poke=0x4E00004C:0x4D000700 poke=0x40000100:0x4D000600
// PON_TEST: stub=0x000F292D:{0|1|1|1} stub=0x00015BAC:{0|1|1|1} out=0x00015BAC:0:{0x4E000040|0x4E000040|0x4E000044}
// PON_TEST: execute=0x000F191E poke=0x4E000040:4 poke=0x4E000044:{0|0x4E000010} poke=0x4E000048:{0|0x4E000020}
// PON_TEST: dead=0x000F284A-0x000F2875
// (dead: the copy check reloads *data right after storing it into the link: a
// 4-byte pointer compares equal even when data points at the link itself, so
// the failure branch cannot run in this instance.)
template <> PON_FUNC(0x000F280E) BOOL SlotChain::add(const SlotPtr* data, s32 before, s32* outIndex) {
    SlotLink* link = NULL;
    if (!m_isSetup || !grow() || !allocLink(&link))
        return FALSE;
    link->m_data = *data;
    if (!(link->m_data == *data)) {
        if (m_root->m_free == NULL) {
            link->m_next = NULL;
        } else {
            link->m_next = m_root->m_free;
            m_root->m_free->m_prev = link;
        }
        m_root->m_free = link;
        return FALSE;
    }
    if (outIndex)
        *outIndex = link->m_index;
    if (before == -1) {
        if (m_root->m_tail == NULL) {
            m_root->m_head = link;
        } else {
            link->m_prev = m_root->m_tail;
            m_root->m_tail->m_next = link;
        }
        m_root->m_tail = link;
    } else {
        SlotLink* target = NULL;
        if (!getLink(before, &target))
            return FALSE;
        link->m_prev = target->m_prev;
        link->m_next = target;
        if (target->m_prev)
            target->m_prev->m_next = link;
        target->m_prev = link;
        if (m_root->m_head == NULL) {
            m_root->m_head = link;
            m_root->m_tail = link;
        } else if (target == m_root->m_head) {
            m_root->m_head = link;
        }
    }
    m_root->m_used++;
    return TRUE;
}

// Makes sure a free link exists: when every block is full, appends a block of
// m_growBy links (numbered after the last block's) whose links become the free list.
// PON_TEST: conv=thiscall ret=int seeds=256 use=chain poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{4|4|3|6} poke=0x4F00011C:{0|2|2|2} poke=0x4F000120:{0|0|0x4F800100}
// PON_TEST: execute=0x000F1E5E stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
// PON_TEST: out=0x000F2A23:0:0x4F900100 stub=0x0014C59A:{0|1|1} poke=0x4F80011C:{0|2}
// PON_TEST: poke=0x4F800104:1 poke=0x4F800108:2 poke=0x4F80010C:2 poke=0x4F800124:0x4F000100 poke=0x4F800120:0
// PON_TEST: poke=0x4F900108:{0|2} poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000F292D) BOOL SlotChain::grow() {
    CChain* chain = this;
    while (chain->m_root->getCount() == chain->m_root->getCapacity()) {
        if (chain->m_growBy == 0)
            return FALSE;
        if (chain->m_next) {
            chain = chain->m_next;
            continue;
        }
        if (chain->m_root->getCapacity() > 0xFFFFFFFFu - chain->m_growBy)
            return FALSE;
        BOOL possible = FALSE;
        CHeap::getIsAllocationPossible(sizeof(CChain), &possible);
        if (!possible)
            return FALSE;
        NP3New(chain->m_next, 0);
        if (!chain->m_next->setup(chain->m_growBy, chain->m_growBy, NULL, NULL)) {
            NP3Delete(chain->m_next, FALSE);
            return TRUE;
        }
        s32 base = chain->m_links[chain->m_count - 1].m_index + 1;
        for (u32 i = 0; i < chain->m_next->m_count; i++)
            chain->m_next->m_links[i].m_index = base + i;
        chain->m_next->m_used = 0;
        chain->m_next->m_head = NULL;
        chain->m_next->m_tail = NULL;
        chain->m_next->m_free = NULL;
        chain->m_next->m_root = chain->m_root;
        chain->m_root->m_free = chain->m_next->m_links;
        return TRUE;
    }
    return TRUE;
}

// The harness counts the original's `push edi` (a register save scheduled after
// the first body instruction) as a second argument of 0x000E6242: argmask hides it.
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000F2A23) void NP3New<SlotChain>(SlotChain*& p, u32 count) {
    u32 bytes = count ? count * sizeof(SlotChain) : sizeof(SlotChain);
    if (count == 0) {
        p = new SlotChain;
    } else {
        u32* block = (u32*)SlotChain::operator new[](count * sizeof(SlotChain) + 4);
        SlotChain* array = NULL;
        if (block) {
            *block = count;
            array = (SlotChain*)(block + 1);
            eh_vector_constructor_iterator_001F93BA(array, sizeof(SlotChain), count, (void*)&SlotChain_Ctor_000F2AC2,
                                                    (void*)&SlotChain_Dtor_000F18BD);
        }
        p = array;
    }
    CHeap::trackAlloc(p, bytes);
}

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000F2AC2) SlotChain::CChain() {
    m_isSetup = 0;
    m_links = NULL;
    m_count = 0;
    m_used = 0;
    m_head = NULL;
    m_tail = NULL;
    m_free = NULL;
    m_growBy = 0;
    m_next = NULL;
    m_root = NULL;
    m_less = NULL;
    m_greater = NULL;
}

// ==== CDiskManBack (4/4) ===================================================================

PON_DATA(0x0030B6B8) u32 g_np3AudioStreaming_0030B6B8;
PON_DATA(0x0030B6BC) u32 g_diskManReadyPasses_0030B6BC;

// The front end's singleton (its courier is the back end's partner); declared
// here by address, its class lives in DiskManFront.cpp.
class CDiskManFront;
PON_REF(0x0002CD82, &CSingleton<CDiskManFront>::create);
PON_REF(0x002EB708, &CSingleton<CDiskManFront>::s_instance);
#define DISKMAN_FRONT_COURIER_OFFSET 0x78

void SX2Game_HoldStreaming(s32 hold);   // 0x00043246 (SX2Game.cpp)

// PON_TEST: conv=thiscall ret=int use=back
PON_FUNC(0x000F1FF4) BOOL CDiskManBack::shutdown() {
    m_courier.shutdown();
    CSingleton<CDiskManCache>::destroy();
    for (u32 i = 0; i < DISKMAN_MAX_FILES; i++)
        getFiles()[i].shutdown();
    m_requests.shutdown();
    m_cs.shutdown();
    m_threadId = 0xFFFFFFFF;
    m_idle = 0;
    m_lastReadyUpdate = 0;
    m_suspendCount = 0;
    m_lastPacketTime = 0;
    m_20B8 = 0;
    m_diskRead = 0;
    m_throttle = 0;
    m_throttled = 0;
    m_isSetup = 0;
    return TRUE;
}

// Sends (send == 1) and receives (receive == 1) courier packets; marks the
// back end idle after 200 ms without packets.
// PON_TEST: conv=thiscall args={0|1},{0|1|1} ret=int seeds=256 use=back poke=0x4F000108:{0|1|0|2} poke=0x4F000114:0x1000
// PON_TEST: stub=0x000EDFBA:{0|1|1|1} out=0x000EDFBA:0:{0|1|0|2} stub=0x000F064A:{0x10C8|0x10C9|0x1000}
// PON_TEST: stub=0x000F1536:{0|1|1}
PON_FUNC(0x000F2064) BOOL CDiskManBack::updateCourier(BOOL send, BOOL receive) {
    BOOL pending = FALSE;
    u32 now = g_np3Ticker_0030ACE4.getTime();
    if (!m_courier.update(&pending, send)) {
        RimTrace("CDiskManBack::updateCourier():  Failed to update courier!\n");
        return FALSE;
    }
    if (receive == TRUE) {
        if (pending == TRUE) {
            m_lastPacketTime = now;
            if (m_idle == 1)
                clearIdle();
            if (!receivePackets()) {
                RimTrace("CDiskManBack::updateCourier():  Failed to receive packets!\n");
                return FALSE;
            }
        } else if (m_idle == 0 && now - m_lastPacketTime > 200) {
            setIdle();
        }
    }
    return TRUE;
}

// Runs the request's state machine (see DiskManRequestBack.h) until it reaches
// `state` (with orBeyond: or a later one) or stops changing. A failing state
// fails the request; a failing failed request is purged.
// PON_TEST: conv=thiscall args=0x40000100,{0|3|6},{0|1|1} ret=int seeds=256 use=request
// PON_TEST: poke=0x40000128:{0|1|2|3|4|5|6|7|8} stub=0x000F0A03:{0|1|1} stub=0x000F1755:{0|1|1}
// PON_TEST: stub=0x000F0A5B:{0|1|1} stub=0x000F0A7E:{0|1|1} stub=0x000F1857:{0|1|1} stub=0x000F0ED1:{0|1|1}
// PON_TEST: out=0x000F0A03:0@0x28:{1|2|7} out=0x000F1755:0@0x28:{2|3} out=0x000F0A5B:0@0x28:{4|6}
// PON_TEST: out=0x000F0A7E:0@0x28:{5|6} out=0x000F1857:0@0x28:{2|6} out=0x000F0ED1:0@0x28:{0|6|7}
PON_FUNC(0x000F20ED) BOOL CDiskManBack::update(Request* request, u32 state, BOOL orBeyond) {
    BOOL ok;
    u32 current;
    do {
        if (state != 0 && (request->m_state == state || (orBeyond == TRUE && request->m_state > state))) {
            ok = TRUE;
            break;
        }
        current = request->m_state;
        switch (current) {
        case Request::STATE_NONE:
            ok = TRUE;
            break;
        case Request::STATE_READY:
            ok = requestStateReady(request);
            break;
        case Request::STATE_PROCESSING:
            ok = requestStateProcessing(request);
            break;
        case Request::STATE_FETCHED:
            ok = requestStateFetched(request);
            break;
        case Request::STATE_COPYING:
            ok = requestStateCopying(request);
            break;
        case Request::STATE_COPIED:
            ok = requestStateCopied(request);
            break;
        case Request::STATE_DONE:
            ok = requestStateDone(request);
            break;
        case Request::STATE_FAILED:
            ok = requestStateDone(request);
            break;
        default:
            RimTrace("CDiskManBack::update():  Invalid state %i!\n", current);
            ok = FALSE;
            break;
        }
        if (!ok)
            break;
    } while (current != request->m_state);
    if (!ok) {
        RimTrace("CDiskManBack::update():  Failed to update state for request!\n");
        if (request->m_state == Request::STATE_FAILED) {
            RimTrace("CDiskManBack::update():  Request will be purged!\n");
            request->m_state = Request::STATE_NONE;
        } else {
            request->m_state = Request::STATE_FAILED;
        }
    }
    return TRUE;
}

// One pass over the request list (UPDATE_*), counting the requests updated;
// finished requests are removed. UPDATE_FETCH stops after the first request
// that read from disk or still needs more data.
// PON_TEST: conv=thiscall args={0|1|2|3|4|5},ptr ret=int seeds=256 use=back poke=0x4F002180:0x00292CD4
// PON_TEST: stub=0x00013833:{-1|0|0|0} stub=0x000DBE4C:{-1|1|-1|2|-1} stub=0x00014878:{0x40000100|0x40300100}
// PON_TEST: use=request use=others poke=0x4F0021BC:{0|1|1} execute=0x000F0F3F poke=0x0030B6C0:0x4D000000
// PON_TEST: out=0x000F2FC0:1:{0|3|-1} out=0x000F2FC0:2:{0|0x800} out=0x000F2FC0:3:{0x1000|0x100}
// PON_TEST: out=0x000F20ED:0@0x28:{0|2|6}
PON_FUNC(0x000F21E5) BOOL CDiskManBack::updateRequests(u32 mode, u32* count) {
    BOOL stop = FALSE;
    s32 hotFile[3];
    u32 hotOffset[3];
    u32 hotSize[3];
    *count = 0;
    if (mode == UPDATE_CACHED) {
        for (u32 type = 0; type <= 2; type++)
            CSingleton<CDiskManCache>::getInstance()->getNewHotness(type, &hotFile[type], &hotOffset[type],
                                                                   &hotSize[type]);
    }
    CChain<Request>* requests = &m_requests;
    s32 i = m_requests.getFirst();
    while (i != -1) {
        Request* r = (*requests)[i];
        switch (mode) {
        case UPDATE_ALL:
            update(r, 0, TRUE);
            (*count)++;
            break;
        case UPDATE_READY:
            if (r->m_state == Request::STATE_READY) {
                update(r, Request::STATE_FETCHED, TRUE);
                (*count)++;
            } else if ((r->m_flags & CDiskManRequest::FLAG_CANCELLED) == CDiskManRequest::FLAG_CANCELLED) {
                update(r, 0, TRUE);
                (*count)++;
            }
            break;
        case UPDATE_FINISHED:
            if (r->m_state > Request::STATE_PROCESSING) {
                update(r, 0, TRUE);
                (*count)++;
            }
            break;
        case UPDATE_FETCH:
            update(r, Request::STATE_FETCHED, TRUE);
            (*count)++;
            if (m_diskRead == 1 || r->m_dataSize + r->m_done < r->m_size)
                stop = TRUE;
            break;
        case UPDATE_CACHED:
            if (r->m_state == Request::STATE_PROCESSING) {
                u32 position = r->m_done + r->m_offset;
                u32 type = r->m_info.m_cacheType;
                if (r->getFile() == hotFile[type] && position >= hotOffset[type] &&
                    position < hotSize[type] + hotOffset[type]) {
                    update(r, Request::STATE_FETCHED, FALSE);
                    (*count)++;
                }
            }
            break;
        default:
            RimTrace("CDiskManBack::updateRequests():  Unknown update mode %i!\n", mode);
            break;
        }
        s32 next = m_requests.getNext(i);
        if (r->m_state == Request::STATE_NONE)
            removeRequest(r, i);
        if (stop == TRUE)
            break;
        i = next;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F23D6) CDiskManBack::CDiskManBack() {
    m_threadId = 0xFFFFFFFF;
    m_isSetup = 0;
    m_idle = 0;
    m_lastReadyUpdate = 0;
    m_suspendCount = 0;
    m_lastPacketTime = 0;
    m_nextRequestId = 0;
    m_20B8 = 0;
    m_diskRead = 0;
    m_throttle = 0;
    m_throttled = 0;
    m_cacheOnly = 1;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F2483) CDiskManBack::~CDiskManBack() {
    shutdown();
}

// The back end's tick: receive packets, run the request passes (unless
// suspended), tell the front end when the request list crosses the throttle
// point, send packets.
// PON_TEST: conv=thiscall ret=int seeds=256 use=back poke=0x4F000118:{-1|5} poke=0x4F000110:{0|0|1}
// PON_TEST: poke=0x4F00010C:{0|0x1000} poke=0x4F0021BC:{0|1|1} poke=0x4F002184:{0|1|1} poke=0x4F0021A4:0x4F002180
// PON_TEST: poke=0x4F00218C:{0|3|4} poke=0x4F0021C0:{0|3|8} poke=0x4F0021C4:{0|1}
// PON_TEST: stub=0x000F2064:{0|1|1|1|1} stub=0x000CA874:{0|1} stub=0x000F064A:{0x1000|0x1021|0x1022}
PON_FUNC(0x000F250D) BOOL CDiskManBack::update() {
    if (!m_isSetup)
        return FALSE;
    if (m_threadId == 0xFFFFFFFF)
        m_threadId = GetCurrentThreadId();
    g_np3Ticker_0030ACE4.update();
    if (!updateCourier(FALSE, TRUE))
        goto failed;
    if (m_suspendCount == 0) {
        u32 count = 0;
        u32 now = g_np3Ticker_0030ACE4.getTime();
        if (!m_requests.isEmpty()) {
            m_cacheOnly = 1;
            updateRequests(UPDATE_FINISHED, &count);
        }
        if (now - m_lastReadyUpdate > 33 && !m_requests.isEmpty()) {
            m_cacheOnly = 1;
            updateRequests(UPDATE_READY, &count);
            m_lastReadyUpdate = now;
            g_diskManReadyPasses_0030B6BC++;
        }
        if (!m_requests.isEmpty()) {
            m_cacheOnly = 0;
            m_diskRead = 0;
            updateRequests(UPDATE_FETCH, &count);
        }
        if (!m_requests.isEmpty() && m_diskRead == 1) {
            m_cacheOnly = 1;
            updateRequests(UPDATE_CACHED, &count);
        }
    }
    if (m_requests.getCount() >= m_throttle) {
        if (m_throttled == 0) {
            m_throttled = 1;
            goto notify;
        }
    } else if (m_throttled == 1) {
        m_throttled = 0;
    notify:
        m_courier.enqueuePacketBegin(CCourier::TYPE_NOTIFY, 6);
        m_courier.enqueuePacketDataU32(m_throttled);
        m_courier.enqueuePacketEnd();
    }
    if (updateCourier(TRUE, TRUE))
        return TRUE;
failed:
    RimTrace("CDiskManBack::update():  Failed to update courier!\n");
    return FALSE;
}

// A read request of the back end's own (file by name). Without a callback the
// caller waits for the result, running update() itself when it is the disk
// thread.
// PON_TEST: conv=thiscall args=int,str:a.bin,int,int,ptr,int,int,{0|0x00402000},ptr,int,{0|0x40600100}
// PON_TEST: ret=int seeds=128 use=back poke=0x4F002180:0x00292CD4 stub=0x000F129C:{0|1|1|1} out=0x000F129C:1:{3|58}
// PON_TEST: stub=0x000F100A:{0|1|1|1} out=0x000F100A:1:{5|9} out=0x000F100A:2:{0|1}
// PON_TEST: stub=0x00014878:0x40300100 poke=0x40300128:{6|7|2} poke=0x40300104:{2|3}
// PON_TEST: stub=0x0017BFA7:{5|7} poke=0x4F000118:{5|-1} stub=0x000F250D:0
// PON_TEST: execute=0x000F3CB5,0x000F42FB,0x000F0243,0x000F0818,0x000F0846,0x000F086B,0x000F0892
// PON_TEST: execute=0x0002BEFB poke=0x002EB6A4:0x40700100 out=0x000F0405:0@0x402FC00E:{6|7}
PON_FUNC(0x000F2686) BOOL CDiskManBack::requestRead(u8 priority, const char* name, u32 offset, u8 memoryType,
                                                 void* buffer, u32 size, u8 cacheType,
                                                 CDiskManRequest::Callback callback, void* context, u32 userData,
                                                 s32* outId) {
    BOOL result = FALSE;
    Request request;
    s32 id = -1;
    s32 handle = -1;
    s32 index = -1;
    if (!m_isSetup)
        return FALSE;
    if (!getFileHandle(name, &handle)) {
        RimTrace("CDiskManBack::requestRead():  Failed to get file handle!\n");
        return FALSE;
    }
    request.m_flags &= ~CDiskManRequest::FLAG_CANCELLED;
    if (callback == NULL)
        request.m_flags |= CDiskManRequest::FLAG_BLOCKING;
    else
        request.m_flags &= ~CDiskManRequest::FLAG_BLOCKING;
    request.setPriority(priority);
    request.m_offset = offset;
    request.setMemoryType(memoryType);
    request.m_buffer = buffer;
    request.m_size = size;
    request.setCacheType(cacheType);
    request.m_context = context;
    request.m_callback = callback;
    request.m_userData = userData;
    request.m_state = Request::STATE_READY;
    request.setFile(handle);
    request.m_frontId = -1;
    request.m_slot = -1;
    request.m_done = 0;
    request.m_data = NULL;
    request.m_dataSize = 0;
    if (!addRequest(request, &id, &index)) {
        RimTrace("CDiskManBack::requestRead():  Failed to add request to list!\n");
        return FALSE;
    }
    if (outId)
        *outId = id;
    if (callback == NULL) {
        BOOL diskThread = FALSE;
        if (GetCurrentThreadId() == m_threadId)
            diskThread = TRUE;
        CChain<Request>* requests = &m_requests;
        Request* r = (*requests)[index];
        for (;;) {
            if (diskThread == TRUE)
                update();
            if (r->m_state == Request::STATE_DONE)
                break;
            if (r->m_state == Request::STATE_FAILED) {
                r->m_flags &= ~CDiskManRequest::FLAG_BLOCKING;
                return result;
            }
            CSleeper::getInstance()->sleep(16666);
        }
        r->m_flags &= ~CDiskManRequest::FLAG_BLOCKING;
    }
    result = TRUE;
    return result;
}

// CDiskManFile's disc-eject callback: tells the front end (notification 2
// ejected / 3 returned) and sends at once.
// PON_TEST: args={0|1|2} ret=void execute=0x000D92ED poke=0x0030ACCC:{0|0x4F000100} use=back
PON_FUNC(0x000F2AF1) void CDiskManBack::onDiscEject(BOOL ejected) {
    CDiskManBack* back = CSingleton<CDiskManBack>::getInstance();
    if (!back->m_isSetup)
        return;
    u32 id;
    if (ejected == TRUE) {
        RimTrace("CDiskManBack::onDiscEject():  Disc ejected!\n");
        id = 2;
    } else {
        RimTrace("CDiskManBack::onDiscEject():  Disc returned!\n");
        id = 3;
    }
    back->m_courier.enqueuePacketBegin(CCourier::TYPE_NOTIFY, id);
    back->m_courier.enqueuePacketEnd();
    back->updateCourier(TRUE, FALSE);
}

// CDiskManFile's disc-error callback: with the audio engine streaming, holds
// the game's streaming; otherwise tells the front end (4 error / 5 recovered).
// PON_TEST: args={0|1|2} ret=void execute=0x000D92ED poke=0x0030ACCC:{0|0x4F000100} use=back
// PON_TEST: poke=0x0030B6B8:{0|1|2} argmask=0x00117227:1:0 seeds=256
// (argmask: the original's RimTrace argument is cleaned up only after the flag
// test, so the harness also compares the next stack word, a saved register.)
PON_FUNC(0x000F2B48) void CDiskManBack::onDiscError(BOOL recovered) {
    CDiskManBack* back = CSingleton<CDiskManBack>::getInstance();
    if (!back->m_isSetup)
        return;
    u32 id;
    if (recovered == FALSE) {
        RimTrace("CDiskManBack::onDiscError():  Disc error detected!\n");
        if (g_np3AudioStreaming_0030B6B8 == 1) {
            SX2Game_HoldStreaming(1);
            return;
        }
        id = 4;
    } else {
        RimTrace("CDiskManBack::onDiscError():  Disc error recovery!\n");
        if (g_np3AudioStreaming_0030B6B8 == 1) {
            SX2Game_HoldStreaming(0);
            return;
        }
        id = 5;
    }
    back->m_courier.enqueuePacketBegin(CCourier::TYPE_NOTIFY, id);
    back->m_courier.enqueuePacketEnd();
    back->updateCourier(TRUE, FALSE);
}

// Checks the protocol version, sets up the critical section, the request list,
// the cache and the courier (partnered with the front end's), prints the
// configuration and installs the disc callbacks.
// PON_TEST: conv=thiscall args={0x6D|0x6D|0x6D|0x6C},{0x8000|0x10000},{8|32},{4|8|40},{1|4},{1|2},{1|3},{32|64},{2|4},{128|256}
// PON_TEST: ret=int seeds=256 use=back poke=0x4F000104:{0|0|0|1} execute=0x000F0F3F poke=0x0030B6C0:0x4D000000
// PON_TEST: execute=0x0002CD82 poke=0x002EB708:0x4C000100
// PON_TEST: stub=0x000F0380:{0|1|1|1|1} stub=0x000DC59B:{0|1|1|1} stub=0x000F38B1:{0|1|1|1} stub=0x000EDA93:{0|1|1}
PON_FUNC(0x000F2BBF) BOOL CDiskManBack::setup(u32 version, u32 courierSize, u32 maxRequests, u32 throttle, u32 seqSlots,
                                           u32 randSlots, u32 superSlots, u32 seqSlotSize, u32 randSlotSize,
                                           u32 superSlotSize) {
    BOOL result = FALSE;
    const char* error;
    if (m_isSetup == 1)
        return TRUE;
    if (version != DISKMAN_VERSION) {
        RimTrace("================================================================================\n");
        RimTrace("================================================================================\n");
        RimTrace("CDiskManBack::setup():  DISKMAN version mismatch (Front:  %i, Back:  %i)!\n", version,
                 DISKMAN_VERSION);
        RimTrace("\t\t\t\t\t\t  Please get latest Z:\\M3\\Code\\NoisePilot3\\!\n");
        RimTrace("================================================================================\n");
        RimTrace("================================================================================\n");
        return FALSE;
    }
    if (throttle > maxRequests) {
        RimTrace("CDiskManBack::setup():  Throttle point is beyond max request count!\n");
        return FALSE;
    }
    if (!m_cs.setup()) {
        error = "CDiskManBack::setup():  Failed to setup critical section!\n";
    } else if (!m_requests.setup(maxRequests, 0, NULL, NULL)) {
        error = "CDiskManBack::setup():  Failed to setup request chain!\n";
    } else if (!CSingleton<CDiskManCache>::getInstance()->setup(seqSlots, randSlots, superSlots, seqSlotSize,
                                                                randSlotSize, superSlotSize)) {
        error = "CDiskManBack::setup():  Failed to setup cache!\n";
    } else if (!m_courier.setup(1, courierSize,
                                (CCourier*)((u8*)CSingleton<CDiskManFront>::getInstance() +
                                            DISKMAN_FRONT_COURIER_OFFSET))) {
        error = "CDiskManBack::setup():  Failed to setup courier!\n";
    } else {
        m_idle = 0;
        m_lastReadyUpdate = 0;
        m_suspendCount = 0;
        m_lastPacketTime = 0;
        m_nextRequestId = 0;
        m_cacheOnly = 1;
        m_20B8 = 0;
        m_diskRead = 0;
        m_throttle = throttle;
        m_throttled = 0;
        RimTrace("\n=====================================================\n");
        RimTrace("DISKMAN for %s (%s)\n", "XBOX", "RELEASE");
        RimTrace("-----------------------------------------------------\n");
        RimTrace("Courier buffer size:               %4i KB\n", courierSize >> 10);
        RimTrace("Max number of requests:            %4i\n", maxRequests);
        RimTrace("Request throttle point:            %4i\n", throttle);
        RimTrace("Sequential cache slots:            %4i\n", seqSlots);
        RimTrace("Super cache slots:                 %4i\n", superSlots);
        RimTrace("Random cache slots:                %4i\n", randSlots);
        RimTrace("Sequential cache slot size:        %4i KB\n", seqSlotSize);
        RimTrace("Random cache slot size:            %4i KB\n", randSlotSize);
        RimTrace("Super cache slot size:             %4i KB\n", superSlotSize);
        RimTrace("Total memory used for cache:       %4i KB\n",
                 seqSlots * seqSlotSize + randSlots * randSlotSize + superSlots * superSlotSize);
        RimTrace("=====================================================\n\n");
        CDiskManFile::s_onDiscEject = onDiscEject;
        CDiskManFile::s_onDiscError = onDiscError;
        m_isSetup = 1;
        return TRUE;
    }
    RimTrace(error);
    shutdown();
    return result;
}

// ==== explicit instantiation ===================================================================
// Emits the inline members of the slot-list instance, among them the out-of-line
// ~CChain validated from config/generated_functions.d/DiskManBack.tsv.
template class CChain<CDiskManCacheSlot*>;
