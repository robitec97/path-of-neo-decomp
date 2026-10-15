// DiskManFront.cpp - the disk manager's front end: CDiskManFrontFile,
// CDiskManFront, CSingleton<CDiskManFront>, and the singleton helpers and
// CChain members the linker placed in this file's range (0x000F43CA-0x000F57EE,
// between CDiskManRequest's file and CDiskManRequestFront's). See DiskManFront.h.
#include "NoisePilot3/unknown/DiskManFront.h"

#include <pon/crt.h>
#include <xbox/xapi.h>

#include "NoisePilot3/unknown/DiskManBack.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"
#include "unknown/XBFile.h"

extern "C" char* strcpy(char* dst, const char* src);   // CRT 0x001FA1D0 (config/symbols.d/DiskManFile.tsv)

// ---- other translation units -------------------------------------------------------------
// CChain<CDiskManFrontFile> and CChain<CDiskManRequestFront>: members compiled in
// the game code that instantiated them first (or folded with identical code).
// Their constructors, and the second symbol of each address shared by both
// instances, are in config/symbols.d/DiskManFront.tsv.
PON_REF(0x00011B37, &CChain<CDiskManFrontFile>::shutdown);
PON_REF(0x000153A2, &CChain<CDiskManFrontFile>::setup);
PON_REF(0x00013833, &CChain<CDiskManFrontFile>::getFirst);
PON_REF(0x000129C9, &CChain<CDiskManFrontFile>::getNext);
PON_REF(0x000129B0, &CChain<CDiskManFrontFile>::getCapacity);
PON_REF(0x00011AF5, &CChain<CDiskManRequestFront>::shutdown);
PON_REF(0x0001526B, &CChain<CDiskManRequestFront>::setup);
PON_REF(0x00012299, &CChain<CDiskManRequestFront>::getNext);
PON_REF(0x00012280, &CChain<CDiskManRequestFront>::getCapacity);

// CDiskManRequestFront (the next file; its constructor and destructor are in
// config/symbols.d/DiskManFront.tsv).
PON_REF(0x000F584B, &CDiskManRequestFront::getFilename);
PON_REF(0x000F588F, &CDiskManRequestFront::setFilename);

// The back end (DiskManBack.cpp).
PON_REF(0x000F2BBF, &CDiskManBack::setup);
PON_REF(0x000F250D, static_cast<BOOL (CDiskManBack::*)()>(&CDiskManBack::update));

// CDiskManRequest's setters (emitted with the back end's code, DiskManBack.cpp).
PON_REF(0x000F0818, &CDiskManRequest::setFile);
PON_REF(0x000F0846, &CDiskManRequest::setPriority);
PON_REF(0x000F086B, &CDiskManRequest::setMemoryType);
PON_REF(0x000F0892, &CDiskManRequest::setCacheType);

// NP3Delete is one folded body for every class with a virtual destructor
// (NP3Delete<CDiskManBack> is mapped in config/symbols.d/DiskManFront.tsv).
PON_REF(0x000D8EED, &NP3Delete<CSleeper>);

// The batch ("WAD") file: names hashed and looked up in its table of contents
// (names descriptive; the entry's size is at +0x0C), and the game's path
// conversion (cdecl).
struct SNP3BatchEntry_000C9B2E {
    u32 m_hash;     // 0x00
    u32 m_04;       // 0x04
    u32 m_08;       // 0x08
    u32 m_size;     // 0x0C
};
u32 NP3Batch_Hash_000C9ABF(const char* name);
PON_REF(0x000C9ABF, &NP3Batch_Hash_000C9ABF);
SNP3BatchEntry_000C9B2E* NP3Batch_Find_000C9B2E(u32 hash);
PON_REF(0x000C9B2E, &NP3Batch_Find_000C9B2E);
// The batch file's name (NULL when the entry cannot be read from it) and the
// entry's offset inside it.
const char* NP3Batch_GetLocation_000F596D(SNP3BatchEntry_000C9B2E* entry, u32* offset, u32* size);
PON_REF(0x000F596D, &NP3Batch_GetLocation_000F596D);
// The game's path conversion into its NoisePilot3 buffer (XBFile.cpp).
PON_REF(0x00157013, &XBFile_FullPathNP3);

// The out-of-line ~CSingleton<CDiskManFront> (below), called by address as the
// original's scalar deleting destructor does.
void __thiscall CSingleton_DiskManFront_Dtor_000F44BB(void* self);
PON_REF(0x000F44BB, &CSingleton_DiskManFront_Dtor_000F44BB);

// One frame at 60 Hz, in microseconds (the update thread's normal period).
#define DISKMAN_FRONT_POLL_US 16666
// While a blocking call waits, the update thread runs every millisecond.
#define DISKMAN_FRONT_FAST_US 1000

// ---- test fixtures -----------------------------------------------------------------------
// "front": a CDiskManFront at `this` with real vftables in its members (request
// chain 0x4F0001C0 with a root at 0x4F000300, file chain 0x4F0001F8 with a root
// at 0x4F000340), set up or not, thread id 0x1234 (the stub of GetCurrentThreadId
// returns it or not).
// PON_FIXTURE front: poke=0x4F000100:0x0029DC34 poke=0x4F000104:{0|1|1|1} poke=0x4F000108:{0|1|1}
// PON_FIXTURE front: poke=0x4F00010C:{0|1} poke=0x4F000110:0x0029B9F8 poke=0x4F000120:{0xFFFFFFFF|0|0x100}
// PON_FIXTURE front: poke=0x4F000124:{0xFFFFFFFF|0x1234|0x1234} poke=0x4F000128:0x0029B8BC poke=0x4F00012C:{0|1|1}
// PON_FIXTURE front: poke=0x4F00014C:0x0029B94C poke=0x4F000158:{16666|1000} poke=0x4F000178:0x0029AB18
// PON_FIXTURE front: poke=0x4F0001BC:{0|7|0xFFFFFFFD} poke=0x4F0001C0:0x0027EAF4 poke=0x4F0001C4:{0|1|1}
// PON_FIXTURE front: poke=0x4F0001DC:{0|0|4} poke=0x4F0001E4:0x4F000300 poke=0x4F00030C:{0|3|8}
// PON_FIXTURE front: poke=0x4F0001F4:{0xFFFFFFFE|0x1000} poke=0x4F0001F8:0x0027EB44 poke=0x4F0001FC:{0|1|1}
// PON_FIXTURE front: poke=0x4F000214:{0|0|2} poke=0x4F00021C:0x4F000340 poke=0x4F00034C:{0|5|58}
// PON_FIXTURE front: poke=0x4F00022C:{0|0x00402000} poke=0x4F000230:{0|0x00402100} poke=0x4F000234:{0|1}
// "file": a CDiskManFrontFile at 0x40500100 (as the stubbed chain returns it)
// named "dat\a.wad", set up or not, in use or not.
// PON_FIXTURE file: poke=0x40500100:0x0029D318 poke=0x40500104:{1|1|0|1} poke=0x40500108:{0|0x100|0x2000}
// PON_FIXTURE file: poke=0x4050010C:{0|1|0xFFFFFFFF|2} poke=0x40500110:0x5C746164 poke=0x40500114:0x61772E61
// PON_FIXTURE file: poke=0x40500118:0x00000064
// "request": a CDiskManRequestFront at 0x40600100 (flags, id 5, info with file
// slot 3 or none, offset, buffer, size, callback, state, file name, bytes read).
// PON_FIXTURE request: poke=0x40600100:0x0029DEA4 poke=0x40600104:{0|1|2|3} poke=0x40600108:5
// PON_FIXTURE request: poke=0x4060010C:{0x03050201|0xFF050201|0xFF000000} poke=0x40600110:0x800
// PON_FIXTURE request: poke=0x40600114:0x40700000 poke=0x40600118:{0x800|0x40}
// PON_FIXTURE request: poke=0x4060011C:{0|0x00402200} poke=0x40600120:0x40710000 poke=0x40600124:{0|9}
// PON_FIXTURE request: poke=0x40600128:{0|1|2|3|4|9} poke=0x4060012C:0x40720000 poke=0x40600130:{0|0x40}
// PON_FIXTURE request: poke=0x40720000:0x5C746164 poke=0x40720004:0x61772E61 poke=0x40720008:0x00000064

// "files3": two more files: 0x40500200 set up with another name (in use or
// not, released at some time) and 0x40500300 not set up.
// PON_FIXTURE files3: poke=0x40500200:0x0029D318 poke=0x40500204:1 poke=0x40500208:{0|0x50|0x7FFFFFFF}
// PON_FIXTURE files3: poke=0x4050020C:{0|1|0} poke=0x40500210:0x5C746164 poke=0x40500214:0x61772E62 poke=0x40500218:0x64
// PON_FIXTURE files3: poke=0x40500300:0x0029D318 poke=0x40500304:0
// "request2": another queued request (0x40600200) of some priority.
// PON_FIXTURE request2: poke=0x40600200:0x0029DEA4 poke=0x4060020C:{0x00000001|0x00050001|0x00090001}
// "names": file names as the game's path conversion returns them: "dat\a.wad"
// (0x40720000, in the request fixture) and one of 100 characters (0x40730000).
// PON_FIXTURE names: poke=0x40730000:0x65656565 poke=0x40730004:0x65656565 poke=0x40730008:0x65656565 poke=0x4073000C:0x65656565 poke=0x40730010:0x65656565 poke=0x40730014:0x65656565
// PON_FIXTURE names: poke=0x40730018:0x65656565 poke=0x4073001C:0x65656565 poke=0x40730020:0x65656565 poke=0x40730024:0x65656565 poke=0x40730028:0x65656565 poke=0x4073002C:0x65656565
// PON_FIXTURE names: poke=0x40730030:0x65656565 poke=0x40730034:0x65656565 poke=0x40730038:0x65656565 poke=0x4073003C:0x65656565 poke=0x40730040:0x65656565 poke=0x40730044:0x65656565
// PON_FIXTURE names: poke=0x40730048:0x65656565 poke=0x4073004C:0x65656565 poke=0x40730050:0x65656565 poke=0x40730054:0x65656565 poke=0x40730058:0x65656565 poke=0x4073005C:0x65656565
// PON_FIXTURE names: poke=0x40730060:0x65656565 poke=0x40730064:0
// "batch": a batch-file entry (size 0x1234) and the batch file's name.
// PON_FIXTURE batch: poke=0x40300100:0xABCD poke=0x40300104:0x1234 poke=0x40300108:0x8000 poke=0x4030010C:0x1234
// PON_FIXTURE batch: poke=0x40310000:0x5C746164 poke=0x40310004:0x2E6C6C61 poke=0x40310008:0x00646177
// "sleeper": CSleeper::getInstance() runs for real (instance 0x40800100).
// PON_FIXTURE sleeper: execute=0x0002BEFB poke=0x002EB6A4:0x40800100

// ==== CDiskManFrontFile (1/2) ===============================================================

// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0|1|0xFFFFFFFE|0xFFFFFFFF}
PON_FUNC(0x000F43CA) BOOL CDiskManFrontFile::addRef() {
    if (m_users == 0xFFFFFFFF)
        return FALSE;
    m_users++;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F43DD) CDiskManFrontFile::CDiskManFrontFile() {
    m_isSetup = 0;
    m_releaseTime = 0;
    m_name[0] = 0;
    m_users = 0;
}

// ==== CDiskManFront (1/3) ===================================================================

// The last user's release stamps the file for least-recently-used reuse.
// PON_TEST: conv=thiscall args={0|3|57} ret=int seeds=128 use=front use=file
// PON_TEST: stub=0x0001246A:{0|0x40500100|0x40500100|0x40500100}
PON_FUNC(0x000F43FD) BOOL CDiskManFront::releaseFile(s32 handle) {
    CChain<CDiskManFrontFile>& files = m_files;
    CDiskManFrontFile* file = files.getElement(handle);
    if (!file) {
        RimTrace("CDiskManFront::releaseFile():  Failed to get file!\n");
        return FALSE;
    }
    if (file->m_users)
        file->m_users--;
    if (file->m_users == 0)
        file->m_releaseTime = g_np3Ticker_0030ACE4.getTime();
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|4|-1} ret=int use=front stub=0x00011D6C:{0|1|1}
PON_FUNC(0x000F4447) BOOL CDiskManFront::removeRequest(s32 index) {
    BOOL result = TRUE;
    m_cs.enter();
    CChain<Request>& requests = m_requests;
    if (!requests.remove(index, NULL)) {
        RimTrace("CDiskManFront::removeRequest():  Failed to remove request!\n");
        result = FALSE;
    }
    m_cs.leave();
    return result;
}

// Calls the request's callback (bytes read, context, user data).
// PON_TEST: conv=thiscall args=0x40600100 ret=int use=request
PON_FUNC(0x000F448A) BOOL CDiskManFront::notifyCaller(Request* request) {
    if (request->m_callback)
        request->m_callback(request->m_bytesRead, request->m_context, request->m_userData);
    return TRUE;
}

// ==== CSingleton<CDiskManFront> ==============================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000F44A9) CSingleton<CDiskManFront>::CSingleton() {}

// 0x000F44BB: inline, so that ~CDiskManFront inlines it as MSVC did; its
// out-of-line copy is validated as a generated function. The empty statement
// keeps clang from skipping the vptr store MSVC makes.
template <> inline __attribute__((used)) CSingleton<CDiskManFront>::~CSingleton() {
    ;
}

// Slot 0 of the CSingleton<CDiskManFront> vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
template <> PON_FUNC(0x000F44C6) void* CSingleton<CDiskManFront>::scalarDeletingDestructor(u32 flags) {
    CSingleton_DiskManFront_Dtor_000F44BB(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CDiskManFrontFile (2/2) ===============================================================

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F44E2) CDiskManFrontFile::~CDiskManFrontFile() {
    shutdown();
}

// Copies the name unless already set up.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000104:{0|0|1|2} execute=0x001FA1D0
// PON_TEST: args=str:d:\sound\bank.wad|plain.bin||ddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd|dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd|eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee
PON_FUNC(0x000F44F5) BOOL CDiskManFrontFile::setup(const char* name) {
    BOOL result = FALSE;
    if (m_isSetup == 1)
        return TRUE;
    if (strlen(name) >= DISKMAN_MAX_FILENAME) {
        RimTrace("CDiskManFrontFile::setup():  Filename %s is too long!\n", name);
        shutdown();
    } else {
        strcpy(m_name, name);
        m_users = 1;
        m_isSetup = 1;
        result = TRUE;
    }
    return result;
}

// PON_TEST: conv=thiscall args={0|3|57} ret=int use=front stub=0x000F43FD:{0|1}
PON_FUNC(0x000F454A) BOOL CDiskManFront::closeFile(s32 handle) {
    if (!m_isSetup)
        return FALSE;
    releaseFile(handle);
    return TRUE;
}

// A finished request (done or failed) whose requester does not wait on it:
// releases its file, ends it and calls its callback. 0x000F458A (`or eax,-1`,
// turning file slot 0xFF into -1 for the call) is dead: the code before it
// already branched away for 0xFF.
// PON_TEST: conv=thiscall args=0x40600100 ret=int seeds=128 use=front use=request dead=0x000F458A-0x000F458C
PON_FUNC(0x000F4563) BOOL CDiskManFront::requestStateDone(Request* request) {
    if (!(request->m_flags & CDiskManRequest::FLAG_BLOCKING)) {
        if (request->getFile() != -1) {
            releaseFile(request->getFile());
            request->setFile(-1);
        }
        request->m_state = Request::STATE_NONE;
        notifyCaller(request);
    }
    return TRUE;
}

// ==== CChain members (inline, emitted out of line here) =====================================
// No growth step and every link in use.

// PON_TEST: conv=thiscall ret=int use=front poke=0x4F0001DC:{0|0|0|4} poke=0x4F0001C4:{0|1|1|1}
// PON_TEST: stub=0x00012280:{0|3|8}
template <> PON_FUNC(0x000F45B2) BOOL CChain<CDiskManRequestFront>::isFull() const {
    return m_growBy == 0 && getCount() == getCapacity();
}

// PON_TEST: conv=thiscall ret=int use=front poke=0x4F000214:{0|0|0|2} poke=0x4F0001FC:{0|1|1|1}
// PON_TEST: stub=0x000129B0:{0|5|58}
template <> PON_FUNC(0x000F45D9) BOOL CChain<CDiskManFrontFile>::isFull() const {
    return m_growBy == 0 && getCount() == getCapacity();
}

// ==== CSingleton helpers (inline, emitted out of line here) ==================================

// PON_TEST: ret=int poke=0x002EB6A4:{0|0x40500100}
template <> PON_FUNC(0x000F4600) BOOL CSingleton<CSleeper>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACCC:{0|0x40500100}
template <> PON_FUNC(0x000F461B) BOOL CSingleton<CDiskManBack>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// ==== CDiskManFrontFile operator= ============================================================

// Shuts this file down and sets it up with the other's name and times.
// PON_TEST: conv=thiscall args={0x40500100|0x4F000100} ret=ptr seeds=128 use=file
// PON_TEST: poke=0x4F000104:{0|1} stub=0x000F44F5:{0|1|1|2}
PON_FUNC(0x000F4652) CDiskManFrontFile& CDiskManFrontFile::operator=(const CDiskManFrontFile& other) {
    if (this != &other) {
        shutdown();
        if (other.m_isSetup == 1) {
            if (setup(other.m_name) == TRUE) {
                m_releaseTime = other.m_releaseTime;
                m_users = other.m_users;
            } else {
                RimTrace("CDiskManFrontFile::operator=():  Failed to setup this file!\n");
            }
        }
    }
    return *this;
}

// ==== CDiskManFront (2/3) ===================================================================

// Finds or captures a file handle for the request's file name: a file already
// set up with that name, else an unused slot, else a new one, else the least
// recently used one (whose release is sent to the back end first). The back
// end is told the handle's name.
// PON_TEST: conv=thiscall args=0x40600100,ptr ret=int seeds=512 use=front use=file use=files3 use=request
// PON_TEST: stub=0x000F584B:{0x40720000} stub=0x00013833:{0xFFFFFFFF|0|0|1} stub=0x000129C9:{1|2|0xFFFFFFFF}
// PON_TEST: stub=0x00014878:{0x40500100|0x40500200|0x40500300|0x40500200|0x40500200} stub=0x000F45D9:{0|1|1}
// PON_TEST: stub=0x000F44F5:{0|1|1} stub=0x000F18C8:{0|1|1} out=0x000F18C8:1:{0|4|9} stub=0x000F064A:{0|0x60|0x80000000}
PON_FUNC(0x000F469A) BOOL CDiskManFront::captureFile(Request* request, s32* handle) {
    u32 bestAge = 0;
    s32 oldest = -1;
    s32 unused = -1;
    *handle = -1;
    u32 now = g_np3Ticker_0030ACE4.getTime();
    CChain<CDiskManFrontFile>& files = m_files;
    for (s32 i = files.getFirst(); i != -1; i = files.getNext(i)) {
        CDiskManFrontFile* file = files[i];
        if (file->m_isSetup == 1) {
            if (strcmp(file->m_name, request->getFilename()) == 0) {
                file->addRef();
                *handle = i;
                return TRUE;
            }
            if (file->m_users == 0 && now - file->m_releaseTime > bestAge) {
                oldest = i;
                bestAge = now - file->m_releaseTime;
            }
        } else if (unused == -1) {
            unused = i;
        }
    }
    s32 result = -1;
    if (unused != -1) {
        const char* name = request->getFilename();
        if (!files[unused]->setup(name)) {
            RimTrace("CDiskManFront::captureFile():  Failed to setup file!\n");
            return FALSE;
        }
        result = unused;
    } else if (!files.isFull()) {
        CDiskManFrontFile file;
        if (!files.append(&file, &result)) {
            RimTrace("CDiskManFront::captureFile():  Failed to add file!\n");
            return FALSE;
        }
        const char* name = request->getFilename();
        if (!files[result]->setup(name)) {
            files.remove(result, NULL);
            RimTrace("CDiskManFront::captureFile():  Failed to setup file!\n");
            return FALSE;
        }
    } else {
        if (oldest == -1)
            return FALSE;
        m_courier.enqueuePacketBegin(CCourier::TYPE_REQUEST, 3);
        m_courier.enqueuePacketDataU32(oldest);
        m_courier.enqueuePacketEnd();
        files[oldest]->shutdown();
        const char* name = request->getFilename();
        if (!files[oldest]->setup(name)) {
            files.remove(oldest, NULL);
            RimTrace("CDiskManFront::getFileHandle():  Failed to setup file!\n");
            return FALSE;
        }
        result = oldest;
    }
    char buffer[DISKMAN_MAX_FILENAME] = {0};
    strcpy(buffer, request->getFilename());
    m_courier.enqueuePacketBegin(CCourier::TYPE_REQUEST, 2);
    m_courier.enqueuePacketDataU32(result);
    m_courier.enqueuePacketData(buffer, DISKMAN_MAX_FILENAME);
    m_courier.enqueuePacketEnd();
    *handle = result;
    return TRUE;
}

// Gives the request an id and puts it into the list: behind every request of
// at least its priority when sorting by priority, else at the end.
// PON_TEST: conv=thiscall args=0x40600100,ptr,ptr ret=int seeds=256 use=front use=request use=request2
// PON_TEST: stub=0x000F45B2:{0|0|0|1} stub=0x00013833:{0xFFFFFFFF|0|2} stub=0x00012299:{1|1|0xFFFFFFFF}
// PON_TEST: stub=0x00014878:{0x40600200} stub=0x00015A91:{0|1|1} stub=0x000F18C8:{0|1|1}
PON_FUNC(0x000F4913) BOOL CDiskManFront::addRequest(Request* request, s32* outId, s32* outIndex) {
    BOOL result = TRUE;
    CChain<Request>& requests = m_requests;
    if (requests.isFull() == TRUE) {
        RimTrace("CDiskManFront::addRequest():  Out of requests!\n");
        return FALSE;
    }
    m_cs.enter();
    request->m_id = m_nextRequestId;
    *outId = m_nextRequestId;
    m_nextRequestId++;
    if (m_nextRequestId == -2)
        m_nextRequestId = 0;
    if (m_sortByPriority == 1) {
        s32 i;
        for (i = requests.getFirst(); i != -1; i = requests.getNext(i)) {
            if (requests[i]->m_info.m_priority < request->m_info.m_priority)
                break;
        }
        if (!requests.add(request, i, outIndex)) {
            RimTrace("CDiskManFront::addRequest():  Failed to insert request!\n");
            result = FALSE;
        }
    } else if (!requests.append(request, outIndex)) {
        RimTrace("CDiskManFront::addRequest():  Failed to add request!\n");
        result = FALSE;
    }
    m_cs.leave();
    return result;
}

// A new request: gets (or captures) its file handle and sends it to the back end.
// 0x000F4A63 (`or eax,-1`, turning file slot 0xFF into -1) is dead: the code
// before it already branched away for 0xFF.
// PON_TEST: conv=thiscall args=0x40600100 ret=int seeds=256 use=front use=request use=file dead=0x000F4A63-0x000F4A65
// PON_TEST: stub=0x000F469A:{0|1|1|1} out=0x000F469A:1:{0xFFFFFFFF|7|12} stub=0x00014878:{0x40500100}
PON_FUNC(0x000F49ED) BOOL CDiskManFront::requestStateReady(Request* request) {
    if ((request->m_flags & CDiskManRequest::FLAG_CANCELLED) == CDiskManRequest::FLAG_CANCELLED) {
        request->m_state = Request::STATE_DONE;
        return TRUE;
    }
    if (request->getFile() == -1) {
        s32 handle = -1;
        if (!captureFile(request, &handle)) {
            RimTrace("CDiskManFront::requestStateReady():  Failed to capture file for request!\n");
            return FALSE;
        }
        if (handle == -1)
            return TRUE;
        request->setFile(handle);
        request->setFilename(NULL);
    } else {
        CChain<CDiskManFrontFile>& files = m_files;
        files[request->getFile()]->addRef();
    }
    m_courier.enqueuePacketBegin(CCourier::TYPE_REQUEST, 0);
    m_courier.enqueuePacketDataU32s(5, *(u32*)&request->m_info, request->m_id, request->m_offset,
                                    (u32)request->m_buffer, request->m_size);
    m_courier.enqueuePacketEnd();
    request->m_state = Request::STATE_SENT;
    return TRUE;
}

// PON_TEST: conv=thiscall args={5|6|-1},ptr ret=int seeds=128 use=front use=request use=request2
// PON_TEST: stub=0x00013833:{0xFFFFFFFF|0|2} stub=0x00012299:{1|1|0xFFFFFFFF} stub=0x00014878:{0x40600100|0x40600200}
PON_FUNC(0x000F4AB8) BOOL CDiskManFront::findRequest(s32 id, Request** out) {
    *out = NULL;
    CChain<Request>& requests = m_requests;
    for (s32 i = requests.getFirst(); i != -1; i = requests.getNext(i)) {
        Request* request = requests[i];
        if (request->m_id == id) {
            *out = request;
            break;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=str:dat\a.wad|x.bin,0,{0|1|1},ptr,{0|0x40200100} ret=int seeds=256
// PON_TEST: use=front use=names use=batch stub=0x000C9B2E:{0|0x40300100|0x40300100}
// PON_TEST: stub=0x000F596D:{0|0x40310000|0x40310000} out=0x000F596D:1:{0|0x8000} stub=0x00157013:{0x40720000|0x40720000|0x40730000}
// PON_TEST: stub=0x000F588F:{0|1|1} stub=0x000F469A:{0|1|1}
PON_FUNC(0x000F4AFE) BOOL CDiskManFront::captureFileBatch(const char* name, u32 unused, BOOL batch, s32* handle,
                                                          u32* offset) {
    Request request;
    BOOL result = FALSE;
    if (m_isSetup) {
        if (batch == TRUE) {
            SNP3BatchEntry_000C9B2E* entry = NP3Batch_Find_000C9B2E(NP3Batch_Hash_000C9ABF(name));
            if (entry) {
                u32 batchOffset = 0;
                u32 batchSize = 0;
                const char* batchName = NP3Batch_GetLocation_000F596D(entry, &batchOffset, &batchSize);
                if (batchName)
                    name = batchName;
                if (offset)
                    *offset = batchOffset;
            }
        }
        const char* path = XBFile_FullPathNP3(name);
        if (strlen(path) + 1 > DISKMAN_MAX_FILENAME)
            RimTrace("CDiskManFront::captureFileBatch():  Filename %s is greater than %i characters long!\n", path,
                     DISKMAN_MAX_FILENAME);
        else if (!request.setFilename(path))
            RimTrace("CDiskManFront::captureFileBatch():  Failed to set filename!\n");
        else if (!captureFile(&request, handle))
            RimTrace("CDiskManFront::captureFileBatch():  Failed to capture file!\n");
        else
            result = TRUE;
    }
    return result;
}

// The back end's answer: the request is done when all bytes arrived (or it was
// cancelled), else failed.
// PON_TEST: conv=thiscall args={5|6},{0|0x40|0x800} ret=int seeds=128 use=front use=request
// PON_TEST: stub=0x000F4AB8:{0|1|1|1} out=0x000F4AB8:1:{0|0x40600100|0x40600100}
PON_FUNC(0x000F4BE9) BOOL CDiskManFront::onRequestReadDone(s32 id, u32 bytesRead) {
    BOOL result = FALSE;
    Request* request = NULL;
    if (!m_isSetup)
        return FALSE;
    if (findRequest(id, &request)) {
        if (request) {
            request->m_bytesRead = bytesRead;
            if (bytesRead == request->m_size ||
                (request->m_flags & CDiskManRequest::FLAG_CANCELLED) == CDiskManRequest::FLAG_CANCELLED)
                request->m_state = Request::STATE_DONE;
            else
                request->m_state = Request::STATE_FAILED;
        } else {
            RimTrace("CDiskManFront::onRequestReadDone():  Failed to find completed request in list!\n");
        }
        result = TRUE;
    } else {
        RimTrace("CDiskManFront::onRequestReadDone():  Failed to find request!\n");
    }
    return result;
}

// Notification ids of the back end (descriptive).
enum {
    DISKMAN_NOTIFY_FILE_SIZE = 0,
    DISKMAN_NOTIFY_READ_DONE = 1,
    DISKMAN_NOTIFY_DISC_EJECTED = 2,
    DISKMAN_NOTIFY_DISC_RETURNED = 3,
    DISKMAN_NOTIFY_DISC_ERROR = 4,
    DISKMAN_NOTIFY_DISC_RECOVERED = 5,
    DISKMAN_NOTIFY_THROTTLE = 6,
};

// The stubbed courier delivers packets of every type and notification id
// (type, id and size through the out-parameters), then none.
// PON_TEST: conv=thiscall ret=int seeds=512 use=front stub=0x000EDCF7:{1|1|1|1|0}
// PON_TEST: out=0x000EDCF7:0:{0|1|2|3|3|3|3|3|3|3|3} out=0x000EDCF7:1:{0|1|2|3|4|5|6|7} out=0x000EDCF7:2:{0|0x10}
// PON_TEST: out=0x000EDE03:0:{0|1|0x1234|0xFFFFFFFE} out=0x000EDE2D:2:{5|6} out=0x000EDE2D:3:{0x40|0x800}
PON_FUNC(0x000F4C5D) BOOL CDiskManFront::receivePackets() {
    u32 type = 0;
    u32 id = 0;
    u32 size = 0;
    while (m_courier.receivePacket(&type, &id, &size) == TRUE) {
        switch (type) {
        case CCourier::TYPE_SYSTEM:
            RimTrace("CDiskManFront::receivePackets():  Front End should not receive System commands!\n");
            m_courier.dequeuePacketData(NULL, size);
            break;
        case CCourier::TYPE_REQUEST:
            RimTrace("CDiskManFront::receivePackets():  Request command received!  Skipping...\n");
            m_courier.dequeuePacketData(NULL, size);
            break;
        case CCourier::TYPE_NOTIFY:
            switch (id) {
            case DISKMAN_NOTIFY_FILE_SIZE: {
                u32 fileSize = 0xFFFFFFFE;
                m_courier.dequeuePacketDataU32(&fileSize);
                m_fileSize = fileSize;
                break;
            }
            case DISKMAN_NOTIFY_READ_DONE: {
                u32 requestId = 0;
                u32 bytesRead = 0;
                m_courier.dequeuePacketDataU32s(2, &requestId, &bytesRead);
                onRequestReadDone(requestId, bytesRead);
                break;
            }
            case DISKMAN_NOTIFY_DISC_EJECTED:
                m_discReady = 0;
                if (m_onDiscEject)
                    m_onDiscEject(TRUE);
                break;
            case DISKMAN_NOTIFY_DISC_RETURNED:
                m_discReady = 1;
                if (m_onDiscEject)
                    m_onDiscEject(FALSE);
                break;
            case DISKMAN_NOTIFY_DISC_ERROR:
                m_discReady = 0;
                if (m_onDiscError)
                    m_onDiscError(FALSE);
                break;
            case DISKMAN_NOTIFY_DISC_RECOVERED:
                m_discReady = 1;
                if (m_onDiscError)
                    m_onDiscError(TRUE);
                break;
            case DISKMAN_NOTIFY_THROTTLE: {
                u32 throttled = 0;
                m_courier.dequeuePacketDataU32(&throttled);
                m_throttled = throttled != 0;
                break;
            }
            default:
                RimTrace("CDiskManFront::receivePackets():  Unknown command ID %i encountered!\n", id);
                m_courier.dequeuePacketData(NULL, size);
            }
            break;
        default:
            RimTrace("CDiskManFront::receivePackets():  Unknown command type %i encountered!  Skipping...\n", type);
            m_courier.dequeuePacketData(NULL, size);
        }
    }
    return TRUE;
}

// The update thread's procedure: runs the back end on every wakeup.
// PON_TEST: args=ptr,{0|1|2|2|3} ret=void execute=0x000D92ED poke=0x0030ACCC:0x40500100 stub=0x000F250D:{0|1}
PON_FUNC(0x000F4DCD) void CDiskManFront::procThreadUpdate(void* context, s32 mode) {
    if (mode == 1)
        return;
    if (mode == 2 && !CSingleton<CDiskManBack>::getInstance()->update())
        RimTrace("CDiskManFront::procThreadUpdate():  Failed to update back-end!\n");
}

// PON_TEST: conv=thiscall args={0|1} ret=int use=front stub=0x000EDFBA:{0|1|1|1} out=0x000EDFBA:0:{0|1|1|2}
// PON_TEST: stub=0x000F4C5D:{0|1}
PON_FUNC(0x000F4DFB) BOOL CDiskManFront::updateCourier(BOOL send) {
    BOOL pending = FALSE;
    if (!m_courier.update(&pending, send)) {
        RimTrace("CDiskManFront::updateCourier():  Failed to update courier!\n");
        return FALSE;
    }
    if (pending == TRUE && !receivePackets()) {
        RimTrace("CDiskManFront::updateCourier():  Failed to receive packets!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int seeds=128 use=front stub=0x00013833:{0xFFFFFFFF|0|3}
// PON_TEST: stub=0x000129C9:{0|0xFFFFFFFF|0xFFFFFFFF} stub=0x00014878:{0x40500100}
PON_FUNC(0x000F4E48) BOOL CDiskManFront::shutdown() {
    CChain<CDiskManFrontFile>& files = m_files;
    for (s32 i = files.getFirst(); i != -1; i = files.getNext(i))
        files[i]->shutdown();
    files.shutdown();
    m_thread.shutdown();
    m_courier.shutdown();
    CSingleton<CDiskManBack>::destroy();
    m_requests.shutdown();
    m_cs.shutdown();
    m_threadId = (DWORD)-1;
    CSingleton<CSleeper>::destroy();
    m_waitStart = (u32)-1;
    m_sortByPriority = 0;
    m_throttled = 0;
    m_isSetup = 0;
    m_discReady = 1;
    return TRUE;
}

// Runs every request's state machine until it waits, ends finished requests,
// sends a heartbeat while the disc is ready and exchanges courier packets.
// The stubbed state handlers move the request on (through `out`), so the
// state loop runs again; state 9 is invalid.
// PON_TEST: conv=thiscall args={0|1} ret=int seeds=512 use=front use=request
// PON_TEST: stub=0x000F4DFB:{0|1|1|1|1} stub=0x00013833:{0xFFFFFFFF|0|1} stub=0x00012299:{0xFFFFFFFF|1}
// PON_TEST: stub=0x00014878:{0x40600100} stub=0x000F49ED:{0|1|1|1} out=0x000F49ED:0@0x28:{1|2|3}
// PON_TEST: stub=0x000F4563:{0|1|1} out=0x000F4563:0@0x28:{0|4} stub=0x000F064A:{0|0x3E7|0x3E8|0x500}
PON_FUNC(0x000F4ECB) BOOL CDiskManFront::update(BOOL send) {
    if (!m_isSetup)
        return FALSE;
    if (m_threadId == (DWORD)-1)
        m_threadId = GetCurrentThreadId();
    g_np3Ticker_0030ACE4.update();
    m_ticker.update();
    if (m_waitStart != (u32)-1 && m_ticker.getTime() - m_waitStart >= 1000) {
        m_thread.m_period = DISKMAN_FRONT_POLL_US;
        m_waitStart = (u32)-1;
    }
    if (!updateCourier(FALSE))
        goto failed;
    {
        CChain<Request>& requests = m_requests;
        s32 index = requests.getFirst();
        while (index != -1) {
            Request* request = requests[index];
            u32 state;
            do {
                BOOL ok;
                state = request->m_state;
                switch (state) {
                case Request::STATE_NONE:
                case Request::STATE_SENT:
                    ok = TRUE;
                    break;
                case Request::STATE_READY:
                    ok = requestStateReady(request);
                    break;
                case Request::STATE_DONE:
                case Request::STATE_FAILED:
                    ok = requestStateDone(request);
                    break;
                default:
                    RimTrace("CDiskManFront::update():  Invalid state %i!\n", request->m_state);
                    ok = FALSE;
                }
                if (!ok) {
                    RimTrace("CDiskManFront::update():  Failed to update state for request!\n");
                    if (request->m_state == Request::STATE_FAILED) {
                        RimTrace("CDiskManFront::update():  Request will be purged!\n");
                        request->m_state = Request::STATE_NONE;
                    } else {
                        request->m_state = Request::STATE_FAILED;
                    }
                    break;
                }
            } while (state != request->m_state);
            s32 next = requests.getNext(index);
            if (request->m_state == Request::STATE_NONE)
                removeRequest(index);
            index = next;
        }
    }
    if (m_discReady == 1) {
        m_courier.enqueuePacketBegin(CCourier::TYPE_SYSTEM, 0);
        m_courier.enqueuePacketEnd();
    }
    if (updateCourier(send))
        return TRUE;
failed:
    RimTrace("CDiskManFront::update():  Failed to update courier!\n");
    return FALSE;
}

// Blocking reads wait in CSleeper::sleep(1000), whose stub sets the request's
// state (0x40600128 = 1000 + 0x405FFD40) to done or failed.
// PON_TEST: conv=thiscall args={1|5},str:dat\a.wad,{0|0x800},{0|0|0|1},ptr,{0x40|0x800},{0|2},{0|0x00402200|0},ptr,{0|9},{0|0x40200100},{0|1|1},{0|1}
// PON_TEST: ret=int seeds=512 use=front use=request use=names use=batch use=sleeper
// PON_TEST: stub=0x000C9B2E:{0|0x40300100|0x40300100} stub=0x000F596D:{0|0x40310000|0x40310000} out=0x000F596D:1:{0|0x8000}
// PON_TEST: stub=0x00157013:{0x40720000|0x40720000|0x40720000|0x40730000} stub=0x000F4913:{0|1|1|1|1}
// PON_TEST: out=0x000F4913:1:{5|6} out=0x000F4913:2:{0|3} stub=0x00014878:{0x40600100} stub=0x000F588F:{0|1|1|1|1}
// PON_TEST: stub=0x0017BFA7:{0x1234|0x99} out=0x000F0405:0@0x405FFD40:{3|4}
PON_FUNC(0x000F5044) BOOL CDiskManFront::requestRead(u8 priority, const char* name, u32 offset, u32 memoryType,
                                                     void* buffer, u32 size, u8 cacheType,
                                                     CDiskManRequest::Callback callback, void* context,
                                                     u32 userData, s32* outId, BOOL batch, u32 unused) {
    Request request;
    s32 id = -1;
    s32 index = -1;
    if (!m_isSetup)
        return FALSE;
    if (memoryType != 0) {
        RimTrace("CDiskManFront::requestRead():  Invalid memory type!\n");
        return FALSE;
    }
    if (batch == TRUE) {
        SNP3BatchEntry_000C9B2E* entry = NP3Batch_Find_000C9B2E(NP3Batch_Hash_000C9ABF(name));
        if (entry) {
            u32 batchOffset = 0;
            u32 batchSize = 0;
            const char* batchName = NP3Batch_GetLocation_000F596D(entry, &batchOffset, &batchSize);
            if (batchName) {
                offset += batchOffset;
                name = batchName;
            }
        }
    }
    const char* path = XBFile_FullPathNP3(name);
    if (strlen(path) + 1 > DISKMAN_MAX_FILENAME) {
        RimTrace("CDiskManFront::requestRead():  Filename %s is greater than %i characters long!\n", path,
                 DISKMAN_MAX_FILENAME);
        return FALSE;
    }
    request.m_flags &= ~CDiskManRequest::FLAG_CANCELLED;
    if (callback == NULL)
        request.m_flags |= CDiskManRequest::FLAG_BLOCKING;
    else
        request.m_flags &= ~CDiskManRequest::FLAG_BLOCKING;
    request.setPriority(priority);
    request.m_state = Request::STATE_READY;
    request.m_offset = offset;
    request.setMemoryType(0);
    request.m_buffer = buffer;
    request.m_size = size;
    request.setCacheType(cacheType);
    request.m_context = context;
    request.m_userData = userData;
    request.m_callback = callback;
    request.m_bytesRead = 0;
    if (!addRequest(&request, &id, &index)) {
        RimTrace("CDiskManFront::requestRead():  Failed to add request to list!\n");
        return FALSE;
    }
    CChain<Request>& requests = m_requests;
    if (!requests[index]->setFilename(path)) {
        removeRequest(index);
        RimTrace("CDiskManFront::requestRead():  Failed to set filename (key %u)!\n", id);
        return FALSE;
    }
    if (outId)
        *outId = id;
    if (callback)
        return TRUE;
    // Blocking: speed the update thread up and wait for the answer.
    BOOL ownThread = FALSE;
    m_thread.m_period = DISKMAN_FRONT_FAST_US;
    m_waitStart = m_ticker.getTime();
    if (GetCurrentThreadId() == m_threadId)
        ownThread = TRUE;
    Request* pending = requests[index];
    for (;;) {
        if (ownThread == TRUE)
            update(TRUE);
        if (pending->m_state == Request::STATE_DONE) {
            pending->m_flags &= ~CDiskManRequest::FLAG_BLOCKING;
            return TRUE;
        }
        if (pending->m_state == Request::STATE_FAILED) {
            pending->m_flags &= ~CDiskManRequest::FLAG_BLOCKING;
            return FALSE;
        }
        CSleeper::getInstance()->sleep(DISKMAN_FRONT_FAST_US);
    }
}

// From the batch file's table of contents, else asked from the back end (only
// from the update thread's own thread, which then waits for the answer).
// The back end's answer arrives during the stubbed CSleeper::sleep(1000),
// which writes the file size (0x4F0001F4 = 1000 + 0x4EFFFE0C).
// PON_TEST: conv=thiscall args=str:dat\a.wad|x.bin,ptr ret=int seeds=256 use=front use=names use=batch use=sleeper
// PON_TEST: stub=0x000C9B2E:{0|0|0x40300100} stub=0x00157013:{0x40720000|0x40720000|0x40730000}
// PON_TEST: stub=0x0017BFA7:{0x1234|0x1234|0x99} out=0x000F0405:0@0x4EFFFE0C:{0x2000}
PON_FUNC(0x000F525B) BOOL CDiskManFront::getFileSize(const char* name, u32* size) {
    char buffer[DISKMAN_MAX_FILENAME] = {0};
    if (!m_isSetup)
        return FALSE;
    SNP3BatchEntry_000C9B2E* entry = NP3Batch_Find_000C9B2E(NP3Batch_Hash_000C9ABF(name));
    if (entry) {
        *size = entry->m_size;
        return TRUE;
    }
    const char* path = XBFile_FullPathNP3(name);
    if (strlen(path) + 1 > DISKMAN_MAX_FILENAME) {
        RimTrace("CDiskManFront::getFileSize():  Filename %s is greater than %i characters long!\n", path,
                 DISKMAN_MAX_FILENAME);
        return FALSE;
    }
    if (GetCurrentThreadId() != m_threadId) {
        RimTrace("CDiskManFront::getFileSize():  Cannot call this function from a secondary thread!\n");
        return FALSE;
    }
    strcpy(buffer, path);
    m_courier.enqueuePacketBegin(CCourier::TYPE_FILE, 0);
    m_courier.enqueuePacketData(buffer, DISKMAN_MAX_FILENAME);
    m_courier.enqueuePacketEnd();
    for (;;) {
        m_thread.m_period = DISKMAN_FRONT_FAST_US;
        m_waitStart = m_ticker.getTime();
        update(TRUE);
        if (m_fileSize != 0xFFFFFFFE)
            break;
        CSleeper::getInstance()->sleep(DISKMAN_FRONT_FAST_US);
    }
    *size = m_fileSize;
    m_fileSize = 0xFFFFFFFE;
    return TRUE;
}

// Blocking reads wait in CSleeper::sleep(1000), whose stub sets the request's
// state (0x40600128 = 1000 + 0x405FFD40) to done or failed.
// PON_TEST: conv=thiscall args={1|5},{0|3|0xFFFFFFFF},{0|0x800},{0|0|0|1},ptr,{0x40|0x800},{0|2},{0|0x00402200|0},ptr,{0|9},{0|0x40200100}
// PON_TEST: ret=int seeds=512 use=front use=request use=sleeper stub=0x000F4913:{0|1|1|1|1}
// PON_TEST: out=0x000F4913:1:{5|6} out=0x000F4913:2:{0|3} stub=0x00014878:{0x40600100}
// PON_TEST: stub=0x0017BFA7:{0x1234|0x99} out=0x000F0405:0@0x405FFD40:{3|4}
PON_FUNC(0x000F5365) BOOL CDiskManFront::requestReadBatch(u8 priority, s32 file, u32 offset, u32 memoryType,
                                                          void* buffer, u32 size, u8 cacheType,
                                                          CDiskManRequest::Callback callback, void* context,
                                                          u32 userData, s32* outId) {
    Request request;
    s32 id = -1;
    s32 index = -1;
    if (!m_isSetup)
        return FALSE;
    if (memoryType != 0) {
        RimTrace("CDiskManFront::requestReadBatch():  Invalid memory type!\n");
        return FALSE;
    }
    request.m_flags &= ~CDiskManRequest::FLAG_CANCELLED;
    request.setFile(file);
    if (callback == NULL)
        request.m_flags |= CDiskManRequest::FLAG_BLOCKING;
    else
        request.m_flags &= ~CDiskManRequest::FLAG_BLOCKING;
    request.setPriority(priority);
    request.m_state = Request::STATE_READY;
    request.m_offset = offset;
    request.setMemoryType(0);
    request.m_buffer = buffer;
    request.m_size = size;
    request.setCacheType(cacheType);
    request.m_context = context;
    request.m_callback = callback;
    request.m_userData = userData;
    request.m_bytesRead = 0;
    request.setFilename(NULL);
    if (!addRequest(&request, &id, &index)) {
        RimTrace("CDiskManFront::requestReadBatch():  Failed to add request to list!\n");
        return FALSE;
    }
    if (outId)
        *outId = id;
    if (callback)
        return TRUE;
    BOOL ownThread = FALSE;
    m_thread.m_period = DISKMAN_FRONT_FAST_US;
    m_waitStart = m_ticker.getTime();
    if (GetCurrentThreadId() == m_threadId)
        ownThread = TRUE;
    CChain<Request>& requests = m_requests;
    Request* pending = requests[index];
    for (;;) {
        if (ownThread == TRUE)
            update(TRUE);
        if (pending->m_state == Request::STATE_DONE) {
            pending->m_flags &= ~CDiskManRequest::FLAG_BLOCKING;
            return TRUE;
        }
        if (pending->m_state == Request::STATE_FAILED) {
            pending->m_flags &= ~CDiskManRequest::FLAG_BLOCKING;
            return FALSE;
        }
        CSleeper::getInstance()->sleep(DISKMAN_FRONT_FAST_US);
    }
}

// ==== CDiskManFront (3/3) ===================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F54E8) CDiskManFront::CDiskManFront() {
    m_waitStart = (u32)-1;
    m_threadId = (DWORD)-1;
    m_isSetup = 0;
    m_sortByPriority = 0;
    m_nextRequestId = 0;
    m_onDiscEject = NULL;
    m_onDiscError = NULL;
    m_throttled = 0;
    m_discReady = 1;
    m_fileSize = 0xFFFFFFFE;
}

// PON_TEST: conv=thiscall ret=void use=front
PON_FUNC(0x000F5593) CDiskManFront::~CDiskManFront() {
    shutdown();
}

// PON_TEST: conv=thiscall args=0x4800,{0x1C2|0x1C2|0x40},{0x40|0x40|0x200},2,8,1,{0x60|0x60|0x60|0|0x10},{0x20|0x20|0x20|0|0x40},{0x80|0x80|0x80|0|0x10},{0|0x00402000},{0|0x00402100},{0|1}
// PON_TEST: ret=int seeds=512 use=front use=sleeper poke=0x0030ACCC:0x40400000 execute=0x000D92ED poke=0x4F000104:{0|0|0|1}
// PON_TEST: stub=0x000F0380:{0|1|1|1|1|1} stub=0x0001526B:{0|1|1|1|1} stub=0x000F2BBF:{0|1|1|1}
// PON_TEST: stub=0x000EDA93:{0|1|1|1} stub=0x000F0564:{0|1|1|1} stub=0x000153A2:{0|1|1|1}
PON_FUNC(0x000F562E) BOOL CDiskManFront::setup(u32 courierSize, u32 maxRequests, u32 throttle, u32 seqSlots,
                                               u32 randSlots, u32 superSlots, u32 seqSlotSize, u32 randSlotSize,
                                               u32 superSlotSize, DiscCallback onDiscEject, DiscCallback onDiscError,
                                               BOOL sortByPriority) {
    BOOL result = FALSE;
    const char* error;
    if (m_isSetup == 1)
        return TRUE;
    if (seqSlotSize == 0 || randSlotSize == 0 || superSlotSize == 0) {
        RimTrace("CDiskManFront::setup():  Must be at least 1 of each type of cache slot!\n");
        return FALSE;
    }
    if (seqSlotSize < randSlotSize) {
        RimTrace("CDiskManFront::setup():  Sequential cache slots must not be smaller than random cache slots!\n");
        return FALSE;
    }
    if (superSlotSize < randSlotSize) {
        RimTrace("CDiskManFront::setup():  Super cache slots must not be smaller than random cache slots!\n");
        return FALSE;
    }
    if (throttle > maxRequests) {
        RimTrace("CDiskManBack::setup():  Throttle point is beyond max request count!\n");
        return FALSE;
    }
    if (!m_cs.setup()) {
        error = "CDiskManFront::setup():  Failed to setup critical section!\n";
    } else if (!m_requests.setup(maxRequests, 0, NULL, NULL)) {
        error = "CDiskManFront::setup():  Failed to setup request chain!\n";
    } else if (!CSingleton<CDiskManBack>::getInstance()->setup(DISKMAN_VERSION, courierSize, maxRequests, throttle,
                                                                seqSlots, randSlots, superSlots, seqSlotSize,
                                                                randSlotSize, superSlotSize)) {
        error = "CDiskManFront::setup():  Failed to set up back-end!\n";
    } else if (!m_courier.setup(0, courierSize, &CSingleton<CDiskManBack>::getInstance()->m_courier)) {
        error = "CDiskManFront::setup():  Failed to setup courier!\n";
    } else if (!m_thread.setup(procThreadUpdate, this, 1, DISKMAN_FRONT_FAST_US)) {
        error = "CDiskManFront::update():  Failed to set up update thread!\n";
    } else if (!m_files.setup(DISKMAN_FRONT_MAX_FILES, 0, NULL, NULL)) {
        error = "CDiskManFront::setup():  Failed to setup file chain!\n";
    } else {
        m_sortByPriority = sortByPriority;
        m_onDiscEject = onDiscEject;
        m_waitStart = 0;
        m_discReady = 1;
        m_throttled = 0;
        m_onDiscError = onDiscError;
        m_nextRequestId = 0;
        m_fileSize = 0xFFFFFFFE;
        m_isSetup = 1;
        result = TRUE;
        update(FALSE);
        CSleeper::getInstance()->sleep(2000);
        return result;
    }
    RimTrace(error);
    shutdown();
    return result;
}
