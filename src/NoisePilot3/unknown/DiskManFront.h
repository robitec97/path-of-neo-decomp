// DiskManFront.h - CDiskManFront, the front end of NoisePilot3's disk manager
// (a singleton the game calls): it keeps the game's read requests in a CChain,
// captures file handles for them (CDiskManFrontFile), sends them to the back end
// (CDiskManBack, run by its own CThread) through a CCourier and hands the
// answers to the callers (functions 0x000F43CA-0x000F57EE, with
// CDiskManFrontFile, CSingleton<CDiskManFront> and the singleton helpers the
// linker placed here).
//
// Class names and bases from RTTI: CDiskManFront (base CSingleton<CDiskManFront>,
// vftable 0x0029DC34, whose only slot, the vector deleting destructor 0x0002CD34,
// lies in the game code that first allocates it), CSingleton<CDiskManFront>
// (0x0029D398), CDiskManFrontFile (base CHeapBase, vftable 0x0029D318: scalar
// deleting destructor 0x000F4636, operator= 0x000F4652, operator== 0x000F0919
// folded with CDiskManBackFile's). Method names from the messages
// ("CDiskManFront::releaseFile():", removeRequest, getFileHandle, captureFile,
// addRequest, requestStateReady, captureFileBatch, onRequestReadDone,
// receivePackets, procThreadUpdate, updateCourier, update, requestRead,
// getFileSize, requestReadBatch, setup; "CDiskManFrontFile::setup():",
// operator=); the others and the members are descriptive. File name after the
// class; directory unknown. Its .rdata (the CDiskManFrontFile vftable, then the
// CDiskManFront strings) follows CDiskManRequest's vftable.
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/Courier.h"
#include "NoisePilot3/unknown/CriticalSection.h"
#include "NoisePilot3/unknown/DiskManFile.h"
#include "NoisePilot3/unknown/DiskManRequestFront.h"
#include "NoisePilot3/unknown/Singleton.h"
#include "NoisePilot3/unknown/Thread.h"
#include "NoisePilot3/unknown/Ticker.h"

// The front end's file handles 0..57 (the back end's own requests use 58..61).
#define DISKMAN_FRONT_MAX_FILES 0x3A

// One file the front end has captured: a name and its users.
class CDiskManFrontFile : public CHeapBase {
public:
    CDiskManFrontFile();                                                   // 0x000F43DD
    virtual ~CDiskManFrontFile();                                          // 0x000F44E2: shutdown()
    virtual CDiskManFrontFile& operator=(const CDiskManFrontFile& other);  // 0x000F4652 (slot 1)
    // Slot 2: compares the set-up flags (0x000F0919, identical code folded with
    // CDiskManBackFile::operator==; mapped in config/symbols.d/DiskManFront.tsv).
    virtual BOOL operator==(const CDiskManFrontFile& other);

    BOOL setup(const char* name);   // 0x000F44F5
    // Inlined everywhere (no copy of its own).
    BOOL shutdown() {
        m_users = 0;
        m_isSetup = 0;
        return TRUE;
    }
    BOOL addRef();                  // 0x000F43CA (emitted out of line)

    u32 m_isSetup;                       // 0x04
    u32 m_releaseTime;                   // 0x08 clock when the last user let go (least recently used is reused)
    u32 m_users;                         // 0x0C requests using the file (-1 = saturated)
    char m_name[DISKMAN_MAX_FILENAME];   // 0x10
};
PON_SIZE(CDiskManFrontFile, 0x70);

class CDiskManFront;
template <> CSingleton<CDiskManFront>::CSingleton();   // 0x000F44A9 (destructor: DiskManFront.cpp)

class CDiskManFront : public CSingleton<CDiskManFront> {
public:
    typedef CDiskManRequestFront Request;
    // Disc callbacks (cdecl): ejected / returned (TRUE / FALSE), and error
    // recovered / detected (TRUE / FALSE).
    typedef void (*DiscCallback)(BOOL flag);

    CDiskManFront();            // 0x000F54E8
    virtual ~CDiskManFront();   // 0x000F5593: shutdown()

    // Sets up the back end too (slot sizes in KB; see CDiskManBack::setup) and
    // starts the update thread.
    BOOL setup(u32 courierSize, u32 maxRequests, u32 throttle, u32 seqSlots, u32 randSlots, u32 superSlots,
               u32 seqSlotSize, u32 randSlotSize, u32 superSlotSize, DiscCallback onDiscEject,
               DiscCallback onDiscError, BOOL sortByPriority);                        // 0x000F562E
    BOOL shutdown();                                                                  // 0x000F4E48
    BOOL update(BOOL send);                                                           // 0x000F4ECB
    BOOL updateCourier(BOOL send);                                                    // 0x000F4DFB
    BOOL receivePackets();                                                            // 0x000F4C5D
    // CThread procedure of the update thread: runs the back end (mode 2).
    static void procThreadUpdate(void* context, s32 mode);                            // 0x000F4DCD

    // Reads `size` bytes at `offset` of the named file (from the batch file when
    // `batch` and the name is in it). Without a callback the call blocks until
    // the read is done. The last argument is not used.
    BOOL requestRead(u8 priority, const char* name, u32 offset, u32 memoryType, void* buffer, u32 size,
                     u8 cacheType, CDiskManRequest::Callback callback, void* context, u32 userData,
                     s32* outId, BOOL batch, u32 unused);                             // 0x000F5044
    // The same for a file handle returned by captureFileBatch().
    BOOL requestReadBatch(u8 priority, s32 file, u32 offset, u32 memoryType, void* buffer, u32 size,
                          u8 cacheType, CDiskManRequest::Callback callback, void* context, u32 userData,
                          s32* outId);                                                // 0x000F5365
    BOOL getFileSize(const char* name, u32* size);                                    // 0x000F525B
    // Captures a file handle for later requestReadBatch() calls; *offset gets
    // the file's position inside the batch file. The second argument is not used.
    BOOL captureFileBatch(const char* name, u32 unused, BOOL batch, s32* handle, u32* offset);  // 0x000F4AFE
    BOOL closeFile(s32 handle);                                                       // 0x000F454A

    BOOL captureFile(Request* request, s32* handle);                                  // 0x000F469A
    BOOL releaseFile(s32 handle);                                                     // 0x000F43FD
    BOOL addRequest(Request* request, s32* outId, s32* outIndex);                     // 0x000F4913
    BOOL removeRequest(s32 index);                                                    // 0x000F4447
    BOOL findRequest(s32 id, Request** out);                                          // 0x000F4AB8
    BOOL onRequestReadDone(s32 id, u32 bytesRead);                                    // 0x000F4BE9
    BOOL requestStateReady(Request* request);                                         // 0x000F49ED
    BOOL requestStateDone(Request* request);                                          // 0x000F4563: states 3 and 4
    BOOL notifyCaller(Request* request);                                              // 0x000F448A: callback

    u32 m_isSetup;                         // 0x04
    u32 m_discReady;                       // 0x08 0 while the disc is out or failing
    u32 m_sortByPriority;                  // 0x0C setup()'s last argument
    CTicker m_ticker;                      // 0x10
    u32 m_waitStart;                       // 0x20 clock when a blocking call sped up the update thread, -1 = none
    DWORD m_threadId;                      // 0x24 the thread that runs update(), -1 = none yet
    CCriticalSection m_cs;                 // 0x28 guards m_requests
    CThread m_thread;                      // 0x4C runs procThreadUpdate
    CCourier m_courier;                    // 0x78
    s32 m_nextRequestId;                   // 0xBC
    CChain<Request> m_requests;            // 0xC0
    u32 m_fileSize;                        // 0xF4 the back end's answer to getFileSize(), -2 = none yet
    CChain<CDiskManFrontFile> m_files;     // 0xF8
    DiscCallback m_onDiscEject;            // 0x12C
    DiscCallback m_onDiscError;            // 0x130
    u32 m_throttled;                       // 0x134 the back end has too many requests
};
PON_SIZE(CDiskManFront, 0x138);
PON_OFFSET(CDiskManFront, m_ticker, 0x10);
PON_OFFSET(CDiskManFront, m_cs, 0x28);
PON_OFFSET(CDiskManFront, m_thread, 0x4C);
PON_OFFSET(CDiskManFront, m_courier, 0x78);
PON_OFFSET(CDiskManFront, m_requests, 0xC0);
PON_OFFSET(CDiskManFront, m_files, 0xF8);
PON_OFFSET(CDiskManFront, m_throttled, 0x134);

// The singleton (create() is in the game code that first uses it).
PON_REF(0x0002CD82, &CSingleton<CDiskManFront>::create);
PON_REF(0x002EB708, &CSingleton<CDiskManFront>::s_instance);
