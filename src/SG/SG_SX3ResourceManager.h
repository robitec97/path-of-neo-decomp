// SG_SX3ResourceManager.h - Z:\M3\Code\SG\SG_SX3ResourceManager.cpp (0x0016A9E0-0x0016C6A5):
// the platform (scene graph) side of the level streaming resource manager.
//
// Class name from RTTI: SG_SX3ResourceManager (base SX3ResourceManager, vftable
// 0x002AE174, 13 slots: SX3ResourceManager's 12, slots 0, 1, 6, 7, 9, 10 replaced,
// and the scalar deleting destructor). The game's one instance is the static object
// at 0x0033EC00 (constructed by the dynamic initialiser 0x0021A09C), 0x198 bytes:
// the base class, a std::deque of load requests (+0x140), a critical section for
// the deque (+0x154), a quit flag (+0x170), the worker thread (+0x174), a
// critical section for the loading screen (+0x178) and the loading screen thread
// (+0x194).
//
// Method names: "SG_SX3ResourceManager::LoadLevelFileMaterialLibrary()",
// "WorkerThread_LoadClusterGeometry()" and "WorkerThread_LoadActor()" are named by
// their messages; every other name is descriptive (hypothesis).
#pragma once
#include <pon/pon.h>

#include <xbox/xboxkrnl.h>

#include "Matrix/Shared/Streaming/SX3ResourceManager.h"

// A load request for the worker thread (0x8C bytes, copied by value).
struct SGResourceRequest {
    s32 m_type;                    // 0x00: 0 cluster geometry, 1 cluster materials / textures,
                                   //       2 actor, 3 clear bit 0 of 0x002EED30
    SX3StreamCluster* m_cluster;   // 0x04: its 16-bit count at +0x66 counts queued requests
    void* m_geometry;              // 0x08: the level geometry the cluster belongs to
    char m_name[0x80];             // 0x0C: actor file name
};
PON_SIZE(SGResourceRequest, 0x8C);

// std::deque<SGResourceRequest> (VC7.1 Dinkumware; one element per block because
// the element is larger than 8 bytes).
struct SGRequestDeque;
struct SGRequestDequeIter {
    SGRequestDeque* m_cont;        // 0x00
    u32 m_off;                     // 0x04
    SGResourceRequest& operator*() const;          // 0x0016ADE7
};
struct SGRequestDeque {
    u8 m_alval;                    // 0x00: allocators (empty)
    SGResourceRequest** m_map;     // 0x04
    u32 m_mapSize;                 // 0x08
    u32 m_offset;                  // 0x0C
    u32 m_size;                    // 0x10

    static u32 max_size() { return 0xFFFFFFFFu / sizeof(SGResourceRequest); }
    SGResourceRequest& front();                         // 0x0016B4C6
    void pop_front();                                   // 0x0016AFD5
    void push_back(const SGResourceRequest& value);     // 0x0016C400
    void _Growmap(u32 count);                           // 0x0016C2FB
    void _Xlen() const;                                 // 0x0016C2BB
    void _Tidy();                                       // 0x0014C356 (SX3ResourceManager.cpp's instance)
};
PON_SIZE(SGRequestDeque, 0x14);

class SG_SX3ResourceManager : public SX3ResourceManager {
public:
    SG_SX3ResourceManager();                                              // 0x0016C216
    // The destructor (0x0016C0DD) and the scalar deleting destructor (slot 12,
    // 0x0016C29F) are written out as functions: MSVC called the base class's
    // implicit destructor out of line (0x0016C00B), which C++ cannot express.
    void Destruct();                                                      // 0x0016C0DD
    virtual void* DeletingDestructor(u32 flags);                          // 12: 0x0016C29F

    // vftable slots replaced here (called through the vftable; not C++ overrides
    // so their names and return types can follow the code).
    SX3ActorEntry* FindActorLocked(u32 hash, SULinkNode<SX3ActorEntry>** node);   // 0: 0x0016ABAF
    SX3ActorEntry* AddActorLocked(u32 hash);                              // 1: 0x0016AB67
    bool LoadClusterGeometry(void* level, SX3StreamCluster* cluster, void* geometry);   // 6: 0x0016C58D
    bool LoadClusterMaterials(void* level, SX3StreamCluster* cluster, void* geometry);  // 7: 0x0016C60A
    void* LoadActor(const char* name, u32* outData, SX3StreamCluster* cluster, u32* hash,
                    void* writeback);                                     // 9: 0x0016C4BF
    void ReleaseActorEntryData(SX3ActorEntry* entry);                     // 10: 0x0016AB58

    // Locks of the loading screen (the id is not used).
    bool TryLock(u8 id);                                                  // 0x0016AACE
    void Unlock(u8 id);                                                   // 0x0016AB06
    void Quit();                                                          // 0x0016AB2E
    bool IsActorLoaded(const char* name);                                 // 0x0016ABFA
    const char* GetClusterPath(SGResourceRequest* request);              // 0x0016AC5D
    // The platform object table (0x200 entries at 0x0033ED98).
    void Register(void* key, void* object, u32 size, s32 type);          // 0x0016AC9B
    void Unregister(void* key);                                           // 0x0016AD22
    void* TakeObject(void* key);                                          // 0x0016ADA9
    void ReleaseObject(void* key);                                        // 0x0016ADB6

    __declspec(noreturn) void LoadingScreenThread();                      // 0x0016AF83
    bool HasRequests();                                                   // 0x0016AFA7
    void WorkerThread_LoadMaterials(SGResourceRequest* request);         // 0x0016B001
    void* LoadLevelFileMaterialLibrary(const char* path, bool fromLevel, s32 unused);   // 0x0016B321
    void MarkLoadedZones(SGResourceRequest* request);                    // 0x0016B580
    void SetupClusterGeometry(SX3StreamCluster* cluster, void* geometry, bool bindTextures);   // 0x0016B607
    void WorkerThread_LoadClusterGeometry(SGResourceRequest* request);   // 0x0016B7C0
    void WorkerThread_LoadActor(SGResourceRequest* request);             // 0x0016BA27
    void PopRequest(SGResourceRequest* out);                              // 0x0016C0FE
    void ProcessRequest();                                                // 0x0016C145
    __declspec(noreturn) void WorkerThread();                             // 0x0016C1DE
    void AddRequest(SGResourceRequest* request);                          // 0x0016C45B
    void QueueClearFlag();                                                // 0x0016C673

    SGRequestDeque m_requests;           // 0x140
    RTL_CRITICAL_SECTION m_lock;         // 0x154: the requests and the platform objects
    u8 m_quit;                           // 0x170: the threads end
    u8 m_171[3];
    HANDLE m_workerThread;               // 0x174
    RTL_CRITICAL_SECTION m_screenLock;   // 0x178: the loading screen
    HANDLE m_screenThread;               // 0x194
};
PON_OFFSET(SG_SX3ResourceManager, m_requests, 0x140);
PON_OFFSET(SG_SX3ResourceManager, m_lock, 0x154);
PON_OFFSET(SG_SX3ResourceManager, m_quit, 0x170);
PON_OFFSET(SG_SX3ResourceManager, m_screenLock, 0x178);
PON_SIZE(SG_SX3ResourceManager, 0x198);

// One platform object (0x10 bytes, 0x200 at 0x0033ED98): what was loaded for a
// key (an actor entry, a cluster, cluster + 1, ...), its size and how to free it
// (0: the platform free callback, 1: physical memory made write-combined).
struct SGPlatformObject {
    void* m_key;       // 0x00
    void* m_object;    // 0x04
    u32 m_size;        // 0x08
    s32 m_type;        // 0x0C
};
PON_SIZE(SGPlatformObject, 0x10);

void* SGPlatformObject_Find(void* key);                                  // 0x0016A9E0
// Moves a physical block's start up to `align` (the size shrinks accordingly) and
// rounds the size down to a multiple of `align`.
u8* SGResource_AlignBlock(u8* block, s32* size, u32 align);              // 0x0016AA02
