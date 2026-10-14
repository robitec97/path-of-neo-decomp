// SX3ResourceManager.h - Z:\M3\Code\Matrix\Shared\Streaming\SX3ResourceManager.cpp
// (0x0014A138-0x0014FF4B): the level streaming resource manager.
//
// Class names from RTTI: SX3ResourceManager (vftable 0x002AB728, 12 slots; the
// platform class SG_SX3ResourceManager derives from it, vftable 0x002AE174, its
// code at 0x0016AACE.. in another file), suCriticalSection (a scoped lock,
// vftable 0x002AB028) and CChain<int> (vftable 0x002AB034). Method names come
// from the messages where they exist (LoadCluster, UnLoadCluster,
// LoadClusterSound, LoadRegion, UnLoadRegion); all other names, and every
// structure and field name below, are descriptive hypotheses.
//
// A level is streamed in "regions" (with load / unload triggers) made of
// "clusters" (animations, actors, sounds, materials); the level's stream data
// file ("levels\<name>.hdr_5", allocation "sx3streamdata") lists both.
#pragma once
#include <pon/pon.h>

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "SU/SU_LinkList.h"
#include "xbox/xboxkrnl.h"

class SX3ResourceManager;

// ---- stream data (".hdr_5" files) ----------------------------------------------------------------

// A cluster (0x74 bytes): a group of resources loaded together. Arrays point into
// the stream data file (set up by SX3StreamData_Setup 0x0014A574).
struct SX3StreamCluster {
    char m_name[0x20];         // 0x00
    u32 m_flags;               // 0x20: 1 unloaded, 4 queued, 8 ..., 0x10 ..., 0x20 sound loaded, 0x80 ...
    u16 m_chunkCount;          // 0x24: entries of m_chunks (0x20 bytes: names)
    u16 m_refCount;            // 0x26
    u16 m_count28;             // 0x28: 0xC-byte entries at m_4C
    u16 m_count2A;             // 0x2A: 0xC-byte entries at m_50
    u16 m_count2C;             // 0x2C: words at m_58
    u16 m_soundCount;          // 0x2E: 0x40-byte WAD names at m_sounds
    u16 m_count30;             // 0x30: 0x40-byte entries at m_40
    u16 m_animCount;           // 0x32: 0x40-byte animation names at m_anims
    u16 m_actorCount;          // 0x34: 0x20-byte actor names at m_actors
    u16 m_count36;             // 0x36: 0x40-byte entries at m_6C
    char* m_chunks;            // 0x38
    char* m_sounds;            // 0x3C
    void* m_40;                // 0x40
    char* m_anims;             // 0x44
    char* m_actors;            // 0x48
    void* m_4C;                // 0x4C
    void* m_50;                // 0x50
    u32 m_54;                  // 0x54: a block freed with the cluster's platform objects
    void* m_58;                // 0x58
    void* m_5C;                // 0x5C: the level that loads it (LoadCluster's third argument)
    u32 m_60;                  // 0x60
    u32 m_64;                  // 0x64: two 16-bit counts of outstanding data (both 0: loaded)
    u32 m_68;                  // 0x68: file offset (".clt" entry of the level's memory map)
    void* m_6C;                // 0x6C
    u32 m_70;                  // 0x70: a block freed on unload
};
PON_SIZE(SX3StreamCluster, 0x74);

// A region (0x54 bytes): its triggers and clusters.
struct SX3StreamRegion {
    char m_name[0x20];         // 0x00
    u32 m_flags;               // 0x20: 1 start region, 2 ..., 4 loading, 8 ..., 0x10 active
    u16 m_loadTriggerCount;    // 0x24
    u16 m_unloadTriggerCount;  // 0x26
    void** m_loadTriggers;     // 0x28: resolved (allocation "loadtriggers" / "sx3streamdata")
    u32* m_loadHandles;        // 0x2C
    void** m_unloadTriggers;   // 0x30
    u32* m_unloadHandles;      // 0x34
    u32 m_clusterCount;        // 0x38
    SX3StreamCluster** m_clusters;   // 0x3C: indices in the file, pointers once set up
    void* m_40;                // 0x40: m_clusterCount 0x20-byte records
    u8 m_44[0x54 - 0x44];
};
PON_SIZE(SX3StreamRegion, 0x54);

// The memory map of preloaded blocks (level +0x68 stream data, +0xFC), relocated
// by SX3MemoryMap_Relocate (0x0014A3EA).
struct SX3MemoryMapBlock {
    u32 m_hash;                // 0x00
    u32 m_offset;              // 0x04: heap offset
    u32 m_size;                // 0x08
};
struct SX3MemoryMapType {
    u32 m_type;                // 0x00
    s32 m_count;               // 0x04: the search reads m_count + 1 blocks
    SX3MemoryMapBlock* m_blocks;   // 0x08
};
struct SX3MemoryMapGroup {
    u32 m_00;
    s32 m_typeCount;           // 0x04
    SX3MemoryMapType* m_types; // 0x08
    u8 m_0C[0x2C - 0x0C];
};
PON_SIZE(SX3MemoryMapGroup, 0x2C);
struct SX3MemoryMap {
    u32 m_00;
    s32 m_groupCount;          // 0x04
    SX3MemoryMapGroup* m_groups;   // 0x08
};

// The stream data of a level (0x118 bytes, list "StreamDataList").
struct SX3StreamData {
    SX3StreamData();                   // 0x0014A138
    ~SX3StreamData();                  // 0x0014A149

    char m_name[0xFC];                 // 0x000
    SX3MemoryMap* m_memoryMap;         // 0x0FC
    u32* m_data;                       // 0x100: the file
    u32 m_clusterCount;                // 0x104
    u32 m_regionCount;                 // 0x108
    SX3StreamCluster* m_clusters;      // 0x10C
    SX3StreamRegion* m_regions;        // 0x110
    void* m_geometry;                  // 0x114: the level geometry the triggers belong to
};
PON_SIZE(SX3StreamData, 0x118);

// A file of the level's memory map ("levels\<name>.mmp"): 0x10-byte records.
struct SX3LevelFile {
    u32 m_hash;                // 0x00
    u32 m_offset;              // 0x04
    u32 m_size;                // 0x08
    u32 m_0C;
};
PON_SIZE(SX3LevelFile, 0x10);

// The particle resources of a level (level +0x70).
class SX3ParticleTextures {
public:
    virtual ~SX3ParticleTextures();
};
struct SX3LevelParticles {
    SX3ParticleTextures* m_textures;   // 0x00
    void* m_wad;                       // 0x04
    void* m_spaceWarpWad;              // 0x08
    u32 m_0C;
};

// A loaded level ("SX3Level", 0x80 bytes from the 64-byte aligned heap; list
// +0x04 "LevelList", the current one at +0x70). The first 0x80 bytes of the
// ".lvl" file are read over it (the header part); the rest is set at run time.
struct SX3Level {
    SX3LevelFile* FindFile(u32 hash);  // 0x0014A1A0
    void Release();                    // 0x0014BC17

    u32 m_00;
    u32 m_fileCount;           // 0x04: entries of the file table (after the 0x80-byte header)
    u16 m_mapVersion;          // 0x08: suffix of the memory map file (".mmp_<n>")
    u8 m_0A[0x34 - 0x0A];
    char m_name[0x20];         // 0x34
    u32 m_hash;                // 0x54: hash of the level file name
    SX3LevelFile* m_files;     // 0x58
    char* m_path;              // 0x5C: full path of the ".lvl" file ("lvlfilename")
    s32 m_level;               // 0x60
    s32 m_loadPoint;           // 0x64
    SX3StreamData* m_streamData;   // 0x68
    u32 m_6C;                  // 0x6C: 2 to preload, 4 preloaded
    struct SX3LevelParticles* m_particles;   // 0x70 ("particlemem")
    s32 m_diskFile;            // 0x74: -1 none
    u32 m_diskOffset;          // 0x78
    u32 m_7C;
};
PON_SIZE(SX3Level, 0x80);
PON_OFFSET(SX3Level, m_name, 0x34);
PON_OFFSET(SX3Level, m_files, 0x58);
PON_OFFSET(SX3Level, m_streamData, 0x68);
PON_OFFSET(SX3Level, m_diskOffset, 0x78);

// ---- list elements ---------------------------------------------------------------------------------

// A loaded cluster (list "Clusters", +0x78).
struct SX3ClusterRef {
    SX3StreamCluster* m_cluster;   // 0x00
    u32 m_time;                    // 0x04
    u32 m_08;
    u32 m_0C;
};
PON_SIZE(SX3ClusterRef, 0x10);

// Common head of the resource records: name hash, kind, owning heap, flags.
// Flags: 2 streamed, 4 not owned, 0x10 ..., 0x20 / 0x40 "streamfast" lists.

// A material library (+0x88). Destructor 0x0014AB69.
struct SX3MaterialEntry {
    SX3MaterialEntry() : m_hash(0), m_kind(0), m_flags(0), m_material(NULL) {}
    ~SX3MaterialEntry();
    u32 m_hash;                // 0x00
    u8 m_kind;                 // 0x04
    u8 m_heap;                 // 0x05
    u16 m_flags;               // 0x06
    void* m_material;          // 0x08
};
PON_SIZE(SX3MaterialEntry, 0xC);

// A texture library (+0x98). Destructor 0x0014AB07.
struct SX3TextureEntry {
    SX3TextureEntry() : m_hash(0), m_kind(0), m_flags(0), m_texture(NULL), m_0C(0), m_10(0) {}
    ~SX3TextureEntry();
    u32 m_hash;                // 0x00
    u8 m_kind;                 // 0x04
    u8 m_heap;                 // 0x05
    u16 m_flags;               // 0x06
    void* m_texture;           // 0x08
    u32 m_0C;
    u32 m_10;
};
PON_SIZE(SX3TextureEntry, 0x14);

// A loaded actor (".dcs", +0xA8): 0xC4 bytes. Constructor 0x0014B47E, destructor 0x0014ABA7.
struct SX3ActorWriteback {
    u32 m_00;
};
struct SX3ActorEntry {
    SX3ActorEntry();           // 0x0014B47E
    ~SX3ActorEntry();          // 0x0014ABA7
    u32 m_hash;                // 0x00
    u8 m_kind;                 // 0x04
    u8 m_heap;                 // 0x05
    u16 m_flags;               // 0x06
    u8* m_actor;               // 0x08: +0x4C object with a virtual destructor
    u32 m_0C;
    void* m_10;                // 0x10: freed by ReleaseActorEntry
    u32 m_14;
    u8 m_18;
    u8 m_19[0x98 - 0x19];
    void* m_98;                // 0x98
    u32 m_9C;
    u32 m_A0;
    u32 m_A4;
    u32 m_A8;
    u32 m_AC;
    void* m_B0;                // 0xB0
    SU_LinkList<SX3ActorWriteback> m_writebacks;   // 0xB4
};
PON_OFFSET(SX3ActorEntry, m_writebacks, 0xB4);
PON_SIZE(SX3ActorEntry, 0xC4);

// A streamed file (+0xB8; LouieManager.cpp's "LouieResource"). 0x18 bytes.
class SX3FileObject {
public:
    virtual ~SX3FileObject();
};
struct SX3FileResource {
    SX3FileResource();         // 0x0014A1C3
    ~SX3FileResource();        // 0x0014A1DD
    u32 m_hash;                // 0x00
    u8 m_kind;                 // 0x04
    u8 m_heap;                 // 0x05
    u16 m_flags;               // 0x06
    u8* m_data;                // 0x08
    SX3FileObject* m_object;   // 0x0C
    s32 m_size;                // 0x10
    u8 m_ownsObject;           // 0x14
};
PON_SIZE(SX3FileResource, 0x18);

// A load waiting for its data (+0x60).
struct SX3PendingLoad {
    SX3PendingLoad() : m_hash(0), m_04(0), m_result(NULL) {}
    u32 m_hash;                // 0x00
    u32 m_04;                  // 0x04
    void* m_result;            // 0x08
};
PON_SIZE(SX3PendingLoad, 0xC);

// The sound bank of a cluster in the NP3 resource chain (+0x108; ScriptObjects.cpp
// declares the same class).
class SX3NP3Resource {
public:
    // Inline (LoadClusterSound); out of line at 0x0014A2B7 (SX3NP3Resource_Construct)
    // for the chain's link constructor (ScriptObjects.cpp maps ??0 there).
    SX3NP3Resource() : m_00((u32)-1), m_04(0) {}
    ~SX3NP3Resource() {}                                    // out of line: the folded empty 0x00023ECD
    SX3NP3Resource& operator=(const SX3NP3Resource& other); // 0x0014A2C1
    BOOL operator==(const SX3NP3Resource& other) const;     // 0x0014A2D8
    u32 m_00;                  // 0x00: sound bank handle
    u32 m_04;                  // 0x04: the cluster
};
PON_SIZE(SX3NP3Resource, 8);

// Scoped lock on a critical section (RTTI suCriticalSection).
class suCriticalSection {
public:
    suCriticalSection(RTL_CRITICAL_SECTION* section);      // 0x0014A7A0
    // Out of line at 0x0014A7BD (suCriticalSection_Destroy); inlined elsewhere,
    // e.g. in the deleting destructor 0x0014A7CD.
    virtual ~suCriticalSection() { RtlLeaveCriticalSection(m_section); }
    RTL_CRITICAL_SECTION* m_section;                        // 0x04
};
PON_SIZE(suCriticalSection, 8);

// Waits for and holds one of the platform manager's locks. The destructor is
// inline (out of line at 0x0014AAF6, SX3ResourceLock_Destroy).
struct SX3ResourceLock {
    SX3ResourceLock(u8 id);    // 0x0014AACF
    inline ~SX3ResourceLock();
    u8 m_id;
};

// ---- the manager ---------------------------------------------------------------------------------

class SX3ResourceManager {
public:
    SX3ResourceManager();                                                          // 0x0014DF7B

    virtual SX3ActorEntry* FindActor(u32 hash, SULinkNode<SX3ActorEntry>** node);  // 0  0x0014AC8D
    virtual SX3ActorEntry* AddActor(u32 hash);                                     // 1  0x0014E72A
    virtual bool UnLoadCluster(SX3StreamCluster* cluster, bool force);             // 2  0x0014CBFD
    virtual void UnLoadClusterSound(SX3StreamCluster* cluster);                    // 3  0x0014C121
    virtual void ReleaseStreamedMaterials();                                       // 4  0x0014CB80
    virtual bool LoadCluster(void* data, SX3StreamCluster* cluster, void* geometry);   // 5  0x0014C705
    virtual bool vf06(void* level, SX3StreamCluster* cluster, void* owner);        // 6  0x0014A784
    virtual bool vf07(void* level, SX3StreamCluster* cluster, void* owner);        // 7  0x0014A784
    virtual bool LoadClusterSound(void* level, SX3StreamCluster* cluster, void* owner);   // 8  0x0014C019
    virtual void vf09(const char* name, s32 a2, void* a3, void* a4, s32 a5);       // 9  0x000AB706 (other file)
    virtual void ReleaseActorEntry(SX3ActorEntry* entry);                          // 10 0x0014AD05
    virtual u32 GetCluster38(SX3StreamCluster* cluster);                           // 11 0x0014A834

    // SG_SX3ResourceManager's lock release (0x0016AB06), called on the base.
    void PlatformUnlock_0016AB06(u8 id);
    bool RequestCluster(void* level, SX3StreamCluster* cluster, void* owner);      // 0x0014A752
    void ResolveRegionTriggers(SX3StreamData* data);                                // 0x0014A436
    void SetParticleResources(SX3Level* level);                                     // 0x0014A8B5
    void UnloadAllClusters(SX3StreamData* data);                                    // 0x0014A7F3
    void DetachActorData(u8* data);                                                 // 0x0014A83E
    bool IsActorLoaded(s32 actor);                                                  // 0x0014A943
    u32 FindPreloadedBlock(u32 a1, u32 hash, u32 type, u32 size);                   // 0x0014A307
    SX3StreamRegion* GetStartRegion(SX3StreamData* data);                           // 0x0014AC4E
    SX3FileResource* FindFile(u32 hash, SULinkNode<SX3FileResource>** node);        // 0x0014ACC9
    SX3Level* FindLevel(s32 level, s32 loadPoint);                                  // 0x0014AD29
    SX3StreamRegion* GetOnlyActiveRegion();                                         // 0x0014AD50
    bool IsStreamingDone();                                                         // 0x0014AD60
    SULinkNode<SX3ClusterRef>* FindClusterRef(SX3StreamCluster* cluster);          // 0x0014AE7E
    SX3MaterialEntry* FindMaterial(u32 hash, SULinkNode<SX3MaterialEntry>** node, u32 flags);   // 0x0014B4CD
    SX3TextureEntry* FindTexture(u32 hash, SULinkNode<SX3TextureEntry>** node, u32 flags);      // 0x0014B59D
    void LoadRegion(SX3StreamData* data, SX3StreamRegion* region, void* level);    // 0x0014B658
    void* TakePendingLoad(u32 hash);                                                // 0x0014B6C1
    void* TakePendingLoadBy04(u32 key);                                             // 0x0014B6EF
    SX3StreamData* GetStreamData(const char* name, void* geometry);                 // 0x0014BC92
    SX3FileResource* AddFile(u32 hash);                                             // 0x0014BFEE
    void WaitForRequests();                                                         // 0x0014C1A3
    void Reset();                                                                   // 0x0014E7DD
    void QueueRegion(SX3StreamRegion* region, s32 unused);                          // 0x0014E967
    bool StartStreaming(const char* name, void* geometry, SX3StreamData* data);     // 0x0014EC52
    void QueueCluster(SX3StreamCluster* cluster);                                   // 0x0014CFED
    SX3MaterialEntry* AddMaterial(u32 hash, u32 flags);                             // 0x0014CAC2
    SX3TextureEntry* AddTexture(u32 hash, u32 flags);                               // 0x0014CB21
    void RemoveFile(SX3FileResource* file);                                         // 0x0014CBD6
    bool UnLoadRegion(SX3StreamRegion* region, bool force);                         // 0x0014D1AE
    void PreloadNextLevel();                                                        // 0x0014D25A
    SX3Level* LoadLevel(const char* name, bool keep);                               // 0x0014E0CC
    void Update();                                                                  // 0x0014ECBF
    SX3Level* Load(const char* name, bool keep);                                    // 0x0014F196
    bool SwitchLevel();                                                             // 0x0014FC0E
    bool RequestRead(const char* path, SX3Level* level, u32 offset, void* buffer, u32 size, void* callback,
                     void* context, u32 userData);                                  // 0x0014C2CD

    // 0x000 vftable
    SU_LinkList<SX3Level*> m_levels;                         // 0x004
    SU_LinkList<SX3StreamData> m_streamData;                 // 0x014 "StreamDataList"
    s32 m_streamedMaterialCount;                             // 0x024
    s32 m_pendingRequests;                                   // 0x028: outstanding disk / sound requests
    u32 m_heap;                                              // 0x02C: heap of new resources (1)
    u32 m_diskPriority;                                      // 0x030 (8)
    u32 m_34;                                                // 0x034
    u8 m_38;                                                 // 0x038 (1)
    u8 m_busy;                                               // 0x039: loading; particle WADs are kept
    u8 m_3A;                                                 // 0x03A
    u8 m_reloading;                                          // 0x03B: reloading into the loaded level
    u8 m_3C;                                                 // 0x03C
    u8 m_soundEnabled;                                       // 0x03D
    u8 m_3E[2];
    SU_LinkList<SX3StreamRegion*> m_activeRegions;           // 0x040 "activeregion"
    SU_LinkList<SX3StreamCluster*> m_activeClusters;         // 0x050 "activecluster"
    SU_LinkList<SX3PendingLoad> m_pendingLoads;              // 0x060
    SX3Level* m_level;                                       // 0x070: current level
    u32 m_74;                                                // 0x074
    SU_LinkList<SX3ClusterRef> m_clusters;                   // 0x078 "Clusters"
    SU_LinkList<SX3MaterialEntry> m_materials;               // 0x088
    SU_LinkList<SX3TextureEntry> m_textures;                 // 0x098
    SU_LinkList<SX3ActorEntry> m_actors;                     // 0x0A8
    SU_LinkList<SX3FileResource> m_files;                    // 0x0B8
    SU_LinkList<SX3MaterialEntry*> m_fastMaterials20;        // 0x0C8
    SU_LinkList<SX3MaterialEntry*> m_fastMaterials40;        // 0x0D8
    SU_LinkList<SX3TextureEntry*> m_fastTextures20;          // 0x0E8
    SU_LinkList<SX3TextureEntry*> m_fastTextures40;          // 0x0F8
    CChain<SX3NP3Resource> m_sounds;                         // 0x108
    u32 m_13C;                                               // 0x13C
};
PON_OFFSET(SX3ResourceManager, m_levels, 0x04);
PON_OFFSET(SX3ResourceManager, m_streamedMaterialCount, 0x24);
PON_OFFSET(SX3ResourceManager, m_activeRegions, 0x40);
PON_OFFSET(SX3ResourceManager, m_level, 0x70);
PON_OFFSET(SX3ResourceManager, m_clusters, 0x78);
PON_OFFSET(SX3ResourceManager, m_files, 0xB8);
PON_OFFSET(SX3ResourceManager, m_sounds, 0x108);
PON_SIZE(SX3ResourceManager, 0x140);

extern SX3ResourceManager* g_resourceManager;   // 0x0030FDE8

inline SX3ResourceLock::~SX3ResourceLock() {
    g_resourceManager->PlatformUnlock_0016AB06(m_id);
}
