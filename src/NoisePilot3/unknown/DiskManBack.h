// DiskManBack.h - CDiskManBack, the back end of NoisePilot3's disk manager (it
// runs on the disk thread): it receives read requests from the front end
// through a CCourier, keeps them in a priority-sorted CChain, serves them from
// CDiskManCache slots it fills from disk, and reports completions back
// (functions 0x000F0818-0x000F2E04, with CDiskManBackFile, CSingleton<CDiskManBack>
// and the template instances the linker placed here).
//
// Class names and bases from RTTI: CDiskManBack (base CSingleton<CDiskManBack>,
// vftable 0x0029C1F0, whose only slot, the vector deleting destructor 0x000D91ED,
// lies in another file), CSingleton<CDiskManBack> (0x0029BBBC), CDiskManBackFile
// (base CHeapBase, vftable 0x0029BA04: scalar deleting destructor 0x000F0F89,
// operator= 0x000F0FA5, operator== 0x000F0919). Method names from the messages
// ("CDiskManBack::suspend():", getFile, requestStateReady, getFileSizeInternal,
// captureFileFromFront, addRequest, requestReadFromFront, getFileHandle,
// removeRequest, receivePackets, requestStateProcessing, updateCourier,
// update, updateRequests, requestRead, onDiscEject, onDiscError, setup;
// "CDiskManBackFile::setup():", operator=); the others and the members are
// descriptive. File name after the class; directory unknown. Its .rdata (the
// CDiskManBackFile vftable, then the CDiskManBack strings) follows CTicker's
// vftable.
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/Courier.h"
#include "NoisePilot3/unknown/CriticalSection.h"
#include "NoisePilot3/unknown/DiskManFile.h"
#include "NoisePilot3/unknown/DiskManRequestBack.h"
#include "NoisePilot3/unknown/Singleton.h"

// Number of file slots: the front end's files use handles 0..57, the back
// end's own requests 58..61 (DISKMAN_BACK_FILE_FIRST..).
#define DISKMAN_MAX_FILES 62
#define DISKMAN_BACK_FILE_FIRST 58
// Front/back protocol version checked by CDiskManBack::setup.
#define DISKMAN_VERSION 0x6D

// One open file of the back end.
class CDiskManBackFile : public CHeapBase {
public:
    CDiskManBackFile();                                                   // 0x000F08CC
    virtual ~CDiskManBackFile();                                          // 0x000F0D4D: shutdown()
    virtual CDiskManBackFile& operator=(const CDiskManBackFile& other);   // 0x000F0FA5 (slot 1)
    // Slot 2: compares the set-up flags only (identical code is slot 1 of
    // CDiskManCacheSlot and slot 2 of CDiskManFrontFile; the linker kept one).
    virtual BOOL operator==(const CDiskManBackFile& other);               // 0x000F0919

    BOOL setup(const char* name);   // 0x000F0D94: open for reading
    BOOL shutdown();                // 0x000F092B
    BOOL addRef();                  // 0x000F08B9 (emitted out of line)

    u32 m_isSetup;        // 0x04
    u32 m_releaseTime;    // 0x08 clock when the last user let go (least recently used is reused)
    u32 m_setupTime;      // 0x0C
    u32 m_users;          // 0x10 requests using the file (-1 = saturated)
    CDiskManFile m_file;  // 0x14
    s32 m_link;           // 0x80 the same file's slot in the other handle range, -1 = none
};
PON_SIZE(CDiskManBackFile, 0x84);

// MSVC 7.1 builds and destroys a member array of a class with a constructor
// and destructor (CDiskManBack's `CDiskManBackFile m_files[62]`) through the
// runtime's eh vector iterators, at the member's place in the construction
// order; clang inlines loops instead. This storage class makes the same calls
// (its inline constructor and destructor run where the array's would).
extern "C" void CDiskManBackFile_Ctor_000F08CC();
extern "C" void CDiskManBackFile_Dtor_000F0D4D();
class CDiskManBackFileArray {
public:
    CDiskManBackFileArray() {
        eh_vector_constructor_iterator_001F93BA(m_storage, sizeof(CDiskManBackFile), DISKMAN_MAX_FILES,
                                                (void*)&CDiskManBackFile_Ctor_000F08CC,
                                                (void*)&CDiskManBackFile_Dtor_000F0D4D);
    }
    ~CDiskManBackFileArray() {
        eh_vector_destructor_iterator_001F92F8(m_storage, sizeof(CDiskManBackFile), DISKMAN_MAX_FILES,
                                               (void*)&CDiskManBackFile_Dtor_000F0D4D);
    }
    CDiskManBackFile* get() { return (CDiskManBackFile*)m_storage; }

    u32 m_storage[DISKMAN_MAX_FILES * sizeof(CDiskManBackFile) / 4];
};
PON_SIZE(CDiskManBackFileArray, 0x84 * DISKMAN_MAX_FILES);
PON_REF(0x000F08CC, &CDiskManBackFile_Ctor_000F08CC);
PON_REF(0x000F0D4D, &CDiskManBackFile_Dtor_000F0D4D);

class CDiskManBack;

// Explicit specialization of the singleton's constructor for this instance
// (its destructor, 0x000F0C2A, is defined inline in DiskManBack.cpp).
template <> CSingleton<CDiskManBack>::CSingleton();    // 0x000F0C18

class CDiskManBack : public CSingleton<CDiskManBack> {
public:
    typedef CDiskManRequestBack Request;

    // updateRequests() modes (descriptive).
    enum {
        UPDATE_ALL = 0,          // run every request until it waits
        UPDATE_READY = 1,        // new and cancelled requests
        UPDATE_FINISHED = 2,     // requests past the fetch stage
        UPDATE_FETCH = 3,        // fetch from disk, one request at a time
        UPDATE_CACHED = 4,       // requests whose data is in the newest cache slots
    };

    CDiskManBack();             // 0x000F23D6
    virtual ~CDiskManBack();    // 0x000F2483

    BOOL setup(u32 version, u32 courierSize, u32 maxRequests, u32 throttle, u32 seqSlots, u32 randSlots,
               u32 superSlots, u32 seqSlotSize, u32 randSlotSize, u32 superSlotSize);   // 0x000F2BBF
    BOOL shutdown();                                                       // 0x000F1FF4
    BOOL update();                                                         // 0x000F250D
    BOOL suspend(BOOL suspend);                                            // 0x000F0959
    BOOL getFile(s32 handle, CDiskManBackFile** out);                      // 0x000F099C
    BOOL releaseFile(s32 handle);                                          // 0x000F09D0
    BOOL getFileSizeInternal(const char* name, u32* size);                 // 0x000F0B0A
    BOOL getFileSize(const char* name, u32* size);                         // 0x000F0E17 (tail call)
    BOOL sendFileSize(const char* name);                                   // 0x000F0E1C
    BOOL captureFileFromFront(const char* name, s32 handle);               // 0x000F0E5A
    BOOL releaseFileFromFront(s32 handle);                                 // 0x000F14E2
    BOOL getFileHandle(const char* name, s32* handle);                     // 0x000F129C
    BOOL addRequest(const Request& request, s32* outId, s32* outIndex);    // 0x000F100A
    BOOL requestRead(u8 priority, const char* name, u32 offset, u8 memoryType, void* buffer, u32 size,
                     u8 cacheType, CDiskManRequest::Callback callback, void* context, u32 userData,
                     s32* outId);                                          // 0x000F2686
    BOOL requestReadFromFront(SDiskManRequestInfo info, u32 offset, void* buffer, u32 size,
                              s32 frontId);                                // 0x000F11B2
    BOOL cancelRequest(s32 frontId);                                       // 0x000F1253
    BOOL removeRequest(Request* request, s32 index);                       // 0x000F1443
    BOOL receivePackets();                                                 // 0x000F1536
    BOOL updateCourier(BOOL send, BOOL receive);                           // 0x000F2064
    BOOL updateRequests(u32 mode, u32* count);                             // 0x000F21E5
    // Runs the request's state machine until it reaches `state` (or, with
    // orBeyond, any later state) or stops changing.
    BOOL update(Request* request, u32 state, BOOL orBeyond);               // 0x000F20ED
    BOOL requestStateReady(Request* request);                              // 0x000F0A03
    BOOL requestStateProcessing(Request* request);                         // 0x000F1755
    BOOL requestStateFetched(Request* request);                            // 0x000F0A5B
    BOOL requestStateCopying(Request* request);                            // 0x000F0A7E
    BOOL requestStateCopied(Request* request);                             // 0x000F1857
    BOOL requestStateDone(Request* request);                               // 0x000F0ED1: states 6 and 7
    BOOL notifyCaller(Request* request);                                   // 0x000F0AB9: callback
    BOOL notifyFront(Request* request);                                    // 0x000F0AD8: courier packet
    // Idle flag: set when the courier brought nothing for 200 ms (emitted out of line).
    BOOL setIdle();                                                        // 0x000F0C00
    BOOL clearIdle();                                                      // 0x000F0C0C

    // CDiskManFile's disc callbacks (installed by setup()).
    static void onDiscEject(BOOL ejected);                                 // 0x000F2AF1
    static void onDiscError(BOOL recovered);                               // 0x000F2B48

    CDiskManBackFile* getFiles() { return m_files.get(); }

    u32 m_isSetup;                          // 0x04
    u32 m_idle;                             // 0x08 see setIdle()
    u32 m_lastReadyUpdate;                  // 0x0C clock of the last UPDATE_READY pass
    u32 m_suspendCount;                     // 0x10 update() does no request work while > 0
    u32 m_lastPacketTime;                   // 0x14
    DWORD m_threadId;                       // 0x18 the thread that runs update(), -1 = none yet
    CCriticalSection m_cs;                  // 0x1C guards m_requests
    CCourier m_courier;                     // 0x40
    CDiskManBackFileArray m_files;          // 0x84
    s32 m_nextRequestId;                    // 0x207C
    CChain<Request> m_requests;             // 0x2080
    u32 m_cacheOnly;                        // 0x20B4 fetches may not read the disk
    u32 m_20B8;                             // 0x20B8 cleared by setup()/shutdown(), otherwise unused here
    u32 m_diskRead;                         // 0x20BC a fetch read from the disk this pass
    u32 m_throttle;                         // 0x20C0 request count at which the front end is told to wait
    u32 m_throttled;                        // 0x20C4 last throttle state sent to the front end
};
PON_SIZE(CDiskManBack, 0x20C8);
PON_OFFSET(CDiskManBack, m_cs, 0x1C);
PON_OFFSET(CDiskManBack, m_courier, 0x40);
PON_OFFSET(CDiskManBack, m_files, 0x84);
PON_OFFSET(CDiskManBack, m_requests, 0x2080);
PON_OFFSET(CDiskManBack, m_throttled, 0x20C4);

// Set to 1 by CAudioManFront::setup (0x000EA4B8): with the audio engine
// streaming, a disc error makes CDiskManBack::onDiscError hold the game's
// streaming (SX2Game_HoldStreaming) instead of notifying the front end.
// Name descriptive.
extern u32 g_np3AudioStreaming_0030B6B8;
// Counts CDiskManBack::update's UPDATE_READY passes (written only). Name descriptive.
extern u32 g_diskManReadyPasses_0030B6BC;

// The singleton (create() is in the game code that first uses it).
PON_REF(0x000D92ED, &CSingleton<CDiskManBack>::create);
PON_REF(0x0030ACCC, &CSingleton<CDiskManBack>::s_instance);
