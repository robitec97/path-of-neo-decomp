// SX3ResourceManager.cpp - Z:\M3\Code\Matrix\Shared\Streaming\SX3ResourceManager.cpp
// (0x0014A138-0x0014FF4B). See SX3ResourceManager.h.
//
// Bounds: the file follows DialogMan.cpp (its .rdata ends with the voice file
// names, then this file's "unloadtriggers" / "loadtriggers" strings, the
// suCriticalSection and CChain<int> vftables, ..., the SX3ResourceManager
// vftable and "RESMAN: [RELOAD]\n"); the nav-table code at 0x0014FF4C (strings
// "SIZE DONT MATCH IN NAV TABLE" ...) starts the next file. The CChain<int> and
// SU_LinkList<T> instances emitted here (COMDATs) are kept with the file.
#include "Matrix/Shared/Streaming/SX3ResourceManager.h"

#include <pon/crt.h>

#include "Matrix/Shared/Dialog/DialogMan.h"
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/Ticker.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

#define SX3RESMAN_FILE "Z:\\M3\\Code\\Matrix\\Shared\\Streaming\\SX3ResourceManager.cpp"

// ---- externals ----------------------------------------------------------------------------------
// The game pointers (0x002EEC54): only the fields used here.
struct ResZoneTrigger {          // 0x88 bytes
    u8 m_00[0x31];
    u8 m_flags;                  // 0x31: 0x20 cleared when a region resolves it
    u8 m_32[2];
    u32 m_handle;                // 0x34
    u8 m_38[0x88 - 0x38];
};
PON_SIZE(ResZoneTrigger, 0x88);
struct ResZone {                 // 0xF0 bytes
    u8 m_00[0x34];
    s32 m_triggerCount;          // 0x34
    u8 m_38[0x6C - 0x38];
    ResZoneTrigger* m_triggers;  // 0x6C
    u8 m_70[0xF0 - 0x70];
};
PON_SIZE(ResZone, 0xF0);
struct ResGeomItem {             // 0x24 bytes
    u32 m_00;
    void* m_material;            // 0x04: cleared when the material library goes
    u32 m_08;
    u32 m_materialId;            // 0x0C
    u8 m_10[0x24 - 0x10];
};
PON_SIZE(ResGeomItem, 0x24);
struct ResGeomGroup {            // 0xC0 bytes
    u8 m_00[0xB4];
    s32 m_itemCount;             // 0xB4
    ResGeomItem* m_items;        // 0xB8
    u8 m_BC[4];
};
PON_SIZE(ResGeomGroup, 0xC0);
struct ResLevelGeometry {        // gamepointers +0x13C
    u8 m_00[0x4C];
    s32 m_zoneCount;             // 0x4C
    u8 m_50[0x58 - 0x50];
    s32 m_groupCount;            // 0x58
    u8 m_5C[0x9C - 0x5C];
    ResZone* m_zones;            // 0x9C
    u8 m_A0[4];
    ResGeomGroup* m_groups;      // 0xA4
};
PON_OFFSET(ResLevelGeometry, m_groups, 0xA4);
struct ResActorModel {           // an actor's model record: its ".dcs" path, the loaded data
    char m_path[0x40];           // 0x00
    u8* m_data;                  // 0x40
    u32 m_flags;                 // 0x44: 1 loaded
};
struct ResActorSlot {            // 100 bytes, gamepointers +0x154
    u8 m_00[0x48];
    ResActorModel* m_models[3];  // 0x48
    u8 m_54[0x64 - 0x54];
};
PON_SIZE(ResActorSlot, 0x64);
struct ResGamePointers {
    u32 m_flags;                 // 0x000
    u8 m_004[0x110 - 0x004];
    s32 m_actorSlotCount;        // 0x110
    u8 m_114[0x13C - 0x114];
    ResLevelGeometry* m_geometry;   // 0x13C
    u8 m_140[0x154 - 0x140];
    ResActorSlot* m_actorSlots;  // 0x154
    u8 m_158[0x160 - 0x158];
    void* m_160;                 // 0x160
};
PON_OFFSET(ResGamePointers, m_actorSlots, 0x154);
extern ResGamePointers* g_resGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_resGamePointers_002EEC54);

// The player (SX3Player.h): its checkpoint name selects the start region.
struct ResPlayer {
    u8 m_00[0x54];
    char m_checkpoint[0x20];     // 0x54
};
extern ResPlayer* g_resPlayer_002CF220;
PON_REF(0x002CF220, &g_resPlayer_002CF220);

// Streaming on (0x002EEC64) and "load blocking" (0x0030B75C).
extern s32 g_streaming_002EEC64;
PON_REF(0x002EEC64, &g_streaming_002EEC64);

// SXAlloc.cpp.
bool SXAlloc_Get2F2DBC();                       // 0x00046552
PON_REF(0x00046552, &SXAlloc_Get2F2DBC);

// CRT.
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strcat(char* dst, const char* src);
extern "C" char* strrchr(const char* s, int c);
extern "C" int sprintf(char* out, const char* format, ...);
extern "C" int _stricmp(const char* a, const char* b);
u32 Hash_String(const char* s);                 // 0x0004C8F1
PON_REF(0x0004C8F1, &Hash_String);
char* StrLowerAscii_00211E30(char* s);
PON_REF(0x00211E30, &StrLowerAscii_00211E30);

// The empty function every empty destructor was folded with.
void ResEmpty_00023ECD(...);
PON_REF(0x00023ECD, &ResEmpty_00023ECD);

// Heap helpers (SX3Heap.cpp's neighbourhood).
u32 Mem_ToPhysical_001608C1(void* p);           // p & 0x7FFFFFFF
PON_REF(0x001608C1, &Mem_ToPhysical_001608C1);
u32 Mem_ToVirtual_001608CB(u32 p);              // p | 0x80000000
PON_REF(0x001608CB, &Mem_ToVirtual_001608CB);
s32 SX3Heap_AlignUp(s32 value, s32 align);      // 0x00047495
PON_REF(0x00047495, &SX3Heap_AlignUp);
void SetPhysicalWriteCombine(u32 address, u32 size, bool writeCombine);
PON_REF(0x001608A3, &SetPhysicalWriteCombine);

// Material libraries (SX3Material code, 0x000A892C): +0x2C id, +0x50 an owned object.
struct ResMaterialLib {
    void Release_000A8B94();                    // thunk to 0x000A892C
    void Release_000A892C();                    // deletes m_50
    u8 m_00[0x2C];
    u32 m_id;                    // 0x2C
};
PON_REF(0x000A8B94, &ResMaterialLib::Release_000A8B94);
PON_REF(0x000A892C, &ResMaterialLib::Release_000A892C);

// Texture libraries: +0x44 the memory, +0x5C an object with a virtual destructor, +0x74 size.
class ResVirtualObject {
public:
    virtual ~ResVirtualObject();
};
struct ResTextureLib {
    u8 m_00[0x44];
    void* m_memory;              // 0x44
    u8 m_48[0x5C - 0x48];
    ResVirtualObject* m_5C;      // 0x5C
    u8 m_60[0x74 - 0x60];
    u32 m_size;                  // 0x74
};
PON_OFFSET(ResTextureLib, m_size, 0x74);

// Actors (+0x4C an object with a virtual destructor).
struct ResActor {
    u8 m_00[0x4C];
    ResVirtualObject* m_4C;      // 0x4C
};

// The platform manager (SG_SX3ResourceManager.cpp, code 0x0016AACE..): what this
// file calls on g_resourceManager.
struct ResPlatformManager {
    bool TryLock_0016AACE(u8 id);               // 0x0016AACE
    void Unlock_0016AB06(u8 id);                // 0x0016AB06
    ResVirtualObject* TakeActorObject_0016ADA9(u8* actor);   // 0x0016ADA9
    void ReleaseActor_0016ADB6(u8* actor);      // 0x0016ADB6
};
PON_REF(0x0016AACE, &ResPlatformManager::TryLock_0016AACE);
PON_REF(0x0016AB06, &ResPlatformManager::Unlock_0016AB06);
PON_REF(0x0016ADA9, &ResPlatformManager::TakeActorObject_0016ADA9);
PON_REF(0x0016ADB6, &ResPlatformManager::ReleaseActor_0016ADB6);

// The particle engine's resources (particleMain.cpp).
extern void* g_pfxWad;                          // 0x0030F7D8
PON_REF(0x0030F7D8, &g_pfxWad);
extern void* g_pfxSpaceWarpWad;                 // 0x0030F7DC
PON_REF(0x0030F7DC, &g_pfxSpaceWarpWad);
extern void* g_pfxTextures;                     // 0x0030F7E0
PON_REF(0x0030F7E0, &g_pfxTextures);
void Pfx_UpdateCounts();                        // 0x0012CE67
PON_REF(0x0012CE67, &Pfx_UpdateCounts);

// AIHeader.cpp.
BOOL AI_GetVoicesOfType(s32 type, s32* voices, s32* count);   // 0x00083242

// Folded SU_LinkList helpers in other files.
template <> SULinkNode<SX3StreamRegion*>* SU_LinkList<SX3StreamRegion*>::AddTailValue(SX3StreamRegion* value, const char* name);
template <> SULinkNode<SX3StreamCluster*>* SU_LinkList<SX3StreamCluster*>::AddTailValue(SX3StreamCluster* value, const char* name);
template <> SULinkNode<SX3MaterialEntry*>* SU_LinkList<SX3MaterialEntry*>::AddTailValue(SX3MaterialEntry* value, const char* name);
template <> SULinkNode<SX3TextureEntry*>* SU_LinkList<SX3TextureEntry*>::AddTailValue(SX3TextureEntry* value, const char* name);
PON_REF(0x000A90BE, &SU_LinkList<SX3StreamRegion*>::AddTailValue);
PON_REF(0x000A90BE, &SU_LinkList<SX3StreamCluster*>::AddTailValue);
PON_REF(0x000A90BE, &SU_LinkList<SX3MaterialEntry*>::AddTailValue);
PON_REF(0x000A90BE, &SU_LinkList<SX3TextureEntry*>::AddTailValue);
template <> void SU_LinkList<SX3PendingLoad>::Remove(SULinkNode<SX3PendingLoad>* node);
template <> void SU_LinkList<SX3MaterialEntry*>::Remove(SULinkNode<SX3MaterialEntry*>* node);
template <> void SU_LinkList<SX3TextureEntry*>::Remove(SULinkNode<SX3TextureEntry*>* node);
template <> void SU_LinkList<SX3StreamRegion*>::Remove(SULinkNode<SX3StreamRegion*>* node);
template <> void SU_LinkList<SX3StreamCluster*>::Remove(SULinkNode<SX3StreamCluster*>* node);
PON_REF(0x0012BEE9, &SU_LinkList<SX3PendingLoad>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<SX3MaterialEntry*>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<SX3TextureEntry*>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<SX3StreamRegion*>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<SX3StreamCluster*>::Remove);
template <> SULinkNode<SX3StreamRegion*>* SU_LinkList<SX3StreamRegion*>::FindValue(SX3StreamRegion* value, SULinkNode<SX3StreamRegion*>* after);
template <> SULinkNode<SX3StreamCluster*>* SU_LinkList<SX3StreamCluster*>::FindValue(SX3StreamCluster* value, SULinkNode<SX3StreamCluster*>* after);
PON_REF(0x0003DF2D, &SU_LinkList<SX3StreamRegion*>::FindValue);
PON_REF(0x0003DF2D, &SU_LinkList<SX3StreamCluster*>::FindValue);

// ---- CChain<int>: declarations (definitions below) ------------------------------------------
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"

typedef CChain<int> IntChain;
typedef CChainLink<int> IntLink;

// MSVC inlined CChainLink<int>::setData into add().
template <>
struct NP3ChainInlineSetData<int> {
    enum { value = 1 };
};

template <> BOOL IntChain::getLink(u32 index, IntLink** out) const;
template <> CChainLink<int>* IntChain::getLinkFast(u32 index) const;
template <> u32 IntChain::getCapacity() const;
template <> s32 IntChain::getNext(s32 index) const;
template <> BOOL IntChain::shutdown();
template <> BOOL IntChain::setup(u32 count, u32 growBy, Compare less, Compare greater);
template <> BOOL IntChain::grow();
template <> IntChain::CChain();
template <> BOOL IntChain::get(u32 index, int** out) const;
template <> BOOL IntChain::remove(s32 index, int* out);
template <> BOOL IntChain::move(s32 index, s32 before);
template <> BOOL IntChain::swap(s32 a, s32 b);
template <> BOOL IntChain::findIndex(const int* key, s32* outIndex, s32 direction, s32 start);
template <> BOOL IntChain::find(const int* key, IntLink** out, s32 direction, s32 start);
template <> BOOL IntChain::operator==(const IntChain& other) const;
template <> BOOL IntChain::allocateLinks(u32 count);
template <> void* IntChain::vectorDeletingDestructor(u32 flags);
template <> IntChain& IntChain::operator=(const IntChain& other);
template <> BOOL IntChain::add(const int* data, s32 before, s32* outIndex);
template <> void NP3New<IntLink>(IntLink*& p, u32 count);
template <> void NP3New<IntChain>(IntChain*& p, u32 count);

// Members folded with other instances (other files).
template <> BOOL IntChain::isEmpty() const;
PON_REF(0x000CA874, &IntChain::isEmpty);
template <> s32 IntChain::getFirst() const;
PON_REF(0x00013833, &IntChain::getFirst);
template <> BOOL IntChain::allocLink(IntLink** out);
PON_REF(0x00015BAC, &IntChain::allocLink);
template <> void NP3Delete<IntLink>(IntLink*& p, BOOL array);
PON_REF(0x000F0F5A, &NP3Delete<IntLink>);
template <> void NP3Delete<IntChain>(IntChain*& p, BOOL array);
PON_REF(0x000D8EED, &NP3Delete<IntChain>);
extern "C" void IntLink_Ctor_000CDF1E();
PON_REF(0x000CDF1E, &IntLink_Ctor_000CDF1E);
void NP3_NameAllocation_00023ECD(const void* p, const char* name);
PON_REF(0x00023ECD, &NP3_NameAllocation_00023ECD);
PON_REF(0x000E6242, &NP3_ClassNew_000E6242);
PON_REF(0x000E449A, &NP3_ClassDelete_000E449A);
// The out-of-line ~CChain<int> (0x0014C58F, generated from the explicit
// instantiation at the end of this file), by address for the vector iterators.
extern "C" void IntChain_Dtor_0014C58F();
PON_REF(0x0014C58F, &IntChain_Dtor_0014C58F);
extern "C" void IntChain_Ctor_0014AA19();
PON_REF(0x0014AA19, &IntChain_Ctor_0014AA19);


// ---- globals --------------------------------------------------------------------------------------
PON_DATA(0x0030FDE8) SX3ResourceManager* g_resourceManager;
// Voices whose default dialog lines are being loaded (statically initialised: the
// vftable is in .data, no constructor runs).
PON_DATA(0x002D86F4) CChain<int> g_loadingVoices;
// One-shot flags of FindPreloadedBlock (initialised to 1, cleared on the first
// size mismatch / miss).
PON_DATA(0x002D8728) u8 g_preloadSizeWarning = 1;
PON_DATA(0x002D8729) u8 g_preloadMissWarning = 1;

// ---- SX3StreamData --------------------------------------------------------------------------------

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0014A138) SX3StreamData::SX3StreamData() {
    m_data = NULL;
    m_level = NULL;
}

// "sd": regions at 0x40100000 (stride 0x54) with trigger arrays set or not.
// PON_FIXTURE sd: poke=0x4F000208:{0|1|3} poke=0x4F000210:0x40100000
// PON_FIXTURE sd: poke=0x40100028:{0|0x40200000} poke=0x40100030:{0x40200100|0}
// PON_FIXTURE sd: poke=0x4010007C:{0x40200200|0} poke=0x40100084:{0|0x40200300}
// PON_FIXTURE sd: poke=0x401000D0:{0x40200400|0} poke=0x401000D8:0x40200500
// PON_TEST: conv=thiscall ret=void use=sd poke=0x4F000200:{0|0x40300000} poke=0x002EFB0C:0x7C100000
PON_FUNC(0x0014A149) SX3StreamData::~SX3StreamData() {
    SX3StreamRegion* region = m_regions;
    for (u32 i = 0; i < m_regionCount; i++, region++) {
        if (region->m_loadTriggers != NULL)
            g_pfnFree(region->m_loadTriggers);
        if (region->m_unloadTriggers != NULL)
            g_pfnFree(region->m_unloadTriggers);
    }
    if (m_data != NULL)
        g_pfnFree(m_data);
}

// The memory map entry of a file (by name hash), or NULL.
// PON_TEST: conv=thiscall args={0x111|0x222|0x333|5} ret=ptr poke=0x4F000104:{0|1|3}
// PON_TEST: poke=0x4F000158:0x40100000 poke=0x40100000:0x111 poke=0x40100010:0x222 poke=0x40100020:0x333
PON_FUNC(0x0014A1A0) SX3LevelFile* SX3Level::FindFile(u32 hash) {
    SX3LevelFile* file = m_files;
    for (u32 i = 0; i < m_fileCount; i++, file++) {
        if (file->m_hash == hash)
            return file;
    }
    return NULL;
}

// ---- SX3FileResource ------------------------------------------------------------------------------

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0014A1C3) SX3FileResource::SX3FileResource() {
    m_hash = 0;
    m_kind = 0;
    m_flags = 0;
    m_data = NULL;
    m_object = NULL;
    m_size = 0;
    m_ownsObject = 0;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000106:{0|4|0x104|0x20} poke=0x4F000114:{0|1|0x100}
// PON_TEST: poke=0x4F000108:{0|0x40100000} poke=0x4F00010C:{0x40200000|0} poke=0x40200000:0x0027EAF4
// PON_TEST: poke=0x002EFB0C:0x7C100000
PON_FUNC(0x0014A1DD) SX3FileResource::~SX3FileResource() {
    if (*(u8*)&m_flags & 4)
        return;
    if (m_ownsObject && m_object != NULL)
        delete m_object;
    if (m_data != NULL)
        g_pfnFree(m_data);
}

// ---- level geometry ---------------------------------------------------------------------------

// Clears the material pointer of every geometry item that uses this library.
// "geo": two groups at 0x40100000 with three items each at 0x40200000 / 0x40210000.
// PON_FIXTURE geo: poke=0x002EEC54:0x40300000 poke=0x4030013C:{0x40400000|0x40400000|0}
// PON_FIXTURE geo: poke=0x40400058:{2|1|0|-1} poke=0x404000A4:0x40100000
// PON_FIXTURE geo: poke=0x401000B4:{3|0|-2} poke=0x401000B8:0x40200000 poke=0x40100174:3 poke=0x40100178:0x40210000
// PON_FIXTURE geo: poke=0x4020000C:7 poke=0x40200030:{8|7} poke=0x40200054:7 poke=0x4021000C:{7|1} poke=0x40210030:7
// PON_TEST: args=ptr ret=void use=geo poke=0x4000012C:7
PON_FUNC(0x0014A20A) void SX3Material_ClearGeometryRefs(ResMaterialLib* material) {
    ResLevelGeometry* geometry = g_resGamePointers_002EEC54->m_geometry;
    if (geometry == NULL)
        return;
    ResGeomGroup* group = geometry->m_groups;
    s32 groups = geometry->m_groupCount;
    if (groups <= 0)
        return;
    do {
        s32 count = group->m_itemCount;
        ResGeomItem* item = group->m_items;
        if (count > 0) {
            do {
                if (item->m_materialId == material->m_id)
                    item->m_material = NULL;
                item++;
            } while (--count);
        }
        group++;
    } while (--groups);
}

// The trigger (of any zone) with this handle; *zoneOut = its zone.
// "zones": two zones at 0x40100000 with triggers at 0x40200000 / 0x40210000.
// PON_FIXTURE zones: poke=0x4010004C:{2|1|0} poke=0x4010009C:0x40300000
// PON_FIXTURE zones: poke=0x40300034:{2|0|-1} poke=0x4030006C:0x40200000 poke=0x40300124:3 poke=0x4030015C:0x40210000
// PON_FIXTURE zones: poke=0x40200034:0x11 poke=0x402000BC:0x22 poke=0x40210034:0x33 poke=0x402100BC:0x22 poke=0x40210144:0x44
// PON_TEST: args={0x11|0x22|0x33|0x44|0x55},0x40100000,{0|0x40400000} ret=ptr use=zones
PON_FUNC(0x0014A25F) ResZoneTrigger* SX3Zones_FindTrigger(u32 handle, ResLevelGeometry* zones, ResZone** zoneOut) {
    ResZone* zone = zones->m_zones;
    for (s32 i = 0; i < zones->m_zoneCount; i++, zone++) {
        ResZoneTrigger* trigger = zone->m_triggers;
        for (s32 j = 0; j < zone->m_triggerCount; j++, trigger++) {
            if (trigger->m_handle == handle) {
                if (zoneOut != NULL)
                    *zoneOut = zone;
                return trigger;
            }
        }
    }
    return NULL;
}

// ---- SX3NP3Resource ---------------------------------------------------------------------------

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0014A2B7) SX3NP3Resource::SX3NP3Resource() {
    m_00 = (u32)-1;
    m_04 = 0;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x40100000} ret=ptr
PON_FUNC(0x0014A2C1) SX3NP3Resource& SX3NP3Resource::operator=(const SX3NP3Resource& other) {
    if (this != &other) {
        m_00 = other.m_00;
        m_04 = other.m_04;
    }
    return *this;
}

// PON_TEST: conv=thiscall args=0x40100000 ret=int poke=0x4F000100:{1|2} poke=0x4F000104:{3|4}
// PON_TEST: poke=0x40100000:{1|1|2} poke=0x40100004:{3|4|4}
PON_FUNC(0x0014A2D8) BOOL SX3NP3Resource::operator==(const SX3NP3Resource& other) const {
    return m_04 == other.m_04 && m_00 == other.m_00;
}

// ---- preloaded blocks -------------------------------------------------------------------------------

// Rounds up to 64 bytes.
// PON_TEST: args={0|1|0x3F|0x40|0x41|0xFFFFFFC1|0x1234} ret=int
PON_FUNC(0x0014A2F4) u32 SX3Resource_Align64(u32 size) {
    if (size & 0x3F)
        size += 0x40 - (size & 0x3F);
    return size;
}

// The heap offset preloaded for (type, hash) in the current level's memory map,
// or 0 (also when the block is smaller than the aligned size; a block 0x80 bytes
// larger is accepted while 0x002F2DBC is set). Each type scans m_count + 1 blocks.
// "mmap": manager 0x40100000, level 0x40110000, stream data 0x40120000, map 0x40130000,
// two groups at 0x40140000 with type lists at 0x40150000 / 0x40151000 and blocks at 0x40160000.
// PON_FIXTURE mmap: poke=0x0030FDE8:0x40100000 poke=0x40100070:{0x40110000|0x40110000|0x40110000|0}
// PON_FIXTURE mmap: poke=0x40110068:{0x40120000|0x40120000|0x40120000|0} poke=0x401200FC:{0x40130000|0x40130000|0x40130000|0}
// PON_FIXTURE mmap: poke=0x40130004:{2|1|0} poke=0x40130008:0x40140000
// PON_FIXTURE mmap: poke=0x40140004:{2|0} poke=0x40140008:0x40150000 poke=0x40140030:2 poke=0x40140034:0x40151000
// PON_FIXTURE mmap: poke=0x40150000:9 poke=0x40150004:{1|0} poke=0x40150008:0x40160000 poke=0x4015000C:0xB poke=0x40150010:0 poke=0x40150014:0x40160100
// PON_FIXTURE mmap: poke=0x40151000:0xB poke=0x40151004:2 poke=0x40151008:0x40160200 poke=0x4015100C:9 poke=0x40151010:-1
// PON_FIXTURE mmap: poke=0x40160000:0x100 poke=0x40160004:0x5000 poke=0x40160008:{0x40|0xC0|0x80}
// PON_FIXTURE mmap: poke=0x4016000C:0x200 poke=0x40160010:0x6000 poke=0x40160014:{0x80|0x40}
// PON_FIXTURE mmap: poke=0x40160100:0x300 poke=0x40160104:0x7000 poke=0x40160108:0x100
// PON_FIXTURE mmap: poke=0x40160200:0x400 poke=0x40160204:0x8000 poke=0x40160208:0x40 poke=0x40160218:0x500 poke=0x4016021C:0x9000 poke=0x40160220:0x40
// PON_TEST: conv=thiscall args=int,{0x100|0x200|0x300|0x400|0x500|0x600},{9|0xB|9|7},{0x40|0x31|0x41|0x80|0|0x7F} ret=int
// PON_TEST: seeds=192 use=mmap stub=0x00046552:{0|1} poke=0x002D8728:{0|1} poke=0x002D8729:{0|1}
// PON_TEST: execute=0x0014A2F4
PON_FUNC(0x0014A307) u32 SX3ResourceManager::FindPreloadedBlock(u32 a1, u32 hash, u32 type, u32 size) {
    SX3Level* level = g_resourceManager->m_level;
    if (level == NULL || level->m_streamData == NULL)
        return 0;
    SX3MemoryMap* map = level->m_streamData->m_memoryMap;
    if (map == NULL)
        return 0;
    s32 groups = map->m_groupCount;
    s32 g = 0;
    if (groups > 0) {
        SX3MemoryMapGroup* group = map->m_groups;
        do {
            size = SX3Resource_Align64(size);
            s32 t = 0;
            if (group->m_typeCount > 0) {
                SX3MemoryMapType* types = group->m_types;
                do {
                    if (types->m_type == type) {
                        SX3MemoryMapType* entry = &group->m_types[t];
                        SX3MemoryMapBlock* block = entry->m_blocks;
                        for (s32 k = entry->m_count; k >= 0; k--, block++) {
                            if (block->m_hash == hash) {
                                if (size != block->m_size && (!SXAlloc_Get2F2DBC() || size + 0x80 != block->m_size) &&
                                    (s32)size > (s32)block->m_size) {
                                    if (g_preloadSizeWarning)
                                        g_preloadSizeWarning = 0;
                                    return 0;
                                }
                                return block->m_offset;
                            }
                        }
                        break;
                    }
                    t++;
                    types++;
                } while (t < group->m_typeCount);
            }
            g++;
            group++;
        } while (g < groups);
    }
    if (g_preloadMissWarning)
        g_preloadMissWarning = 0;
    return 0;
}

// Makes the memory map's offsets (groups, type lists, block lists) pointers.
// "rawmap": a map at 0x40100000 with offsets 0x100 (groups), 0x200 / 0x300 (types), 0x400.. (blocks).
// PON_FIXTURE rawmap: poke=0x40100004:{2|1|0|-1} poke=0x40100008:0x100
// PON_FIXTURE rawmap: poke=0x40100104:{2|0|1} poke=0x40100108:0x200 poke=0x40100130:{1|3} poke=0x40100134:0x300
// PON_FIXTURE rawmap: poke=0x40100208:0x400 poke=0x40100214:0x500 poke=0x40100308:0x600 poke=0x40100314:0x700 poke=0x40100320:0x800
// PON_TEST: args=0x40100000 ret=void use=rawmap
PON_FUNC(0x0014A3EA) void SX3MemoryMap_Relocate(SX3MemoryMap* map) {
    u32 base = (u32)map;
    map->m_groups = (SX3MemoryMapGroup*)((u32)map->m_groups + base);
    for (s32 g = 0; g < map->m_groupCount; g++) {
        SX3MemoryMapGroup* group = (SX3MemoryMapGroup*)((u8*)map->m_groups + g * sizeof(SX3MemoryMapGroup));
        group->m_types = (SX3MemoryMapType*)((u32)group->m_types + base);
        for (s32 t = 0; t < group->m_typeCount; t++) {
            SX3MemoryMapType* type = (SX3MemoryMapType*)((u8*)group->m_types + t * sizeof(SX3MemoryMapType));
            type->m_blocks = (SX3MemoryMapBlock*)((u32)type->m_blocks + base);
        }
    }
}

// Looks up the triggers of every region by handle (arrays allocated on first use;
// unknown handles give NULL and a message), and enables the triggers found
// (clears their 0x20 flag). Does not use `this`.
// "trig": stream data 0x40100000, regions at 0x40110000, handles at 0x40120000 / 0x40120100.
// PON_FIXTURE trig: poke=0x40100108:{1|2|0} poke=0x40100110:0x40110000
// PON_FIXTURE trig: poke=0x40110024:{2|0|1} poke=0x40110026:{1|0|3} poke=0x40110028:{0|0x40130000} poke=0x4011002C:0x40120000
// PON_FIXTURE trig: poke=0x40110030:{0x40130100|0} poke=0x40110034:0x40120100
// PON_FIXTURE trig: poke=0x40110078:{1|0} poke=0x4011007A:{0|2} poke=0x4011007C:0 poke=0x40110080:0x40120200 poke=0x40110084:0 poke=0x40110088:0x40120300
// PON_TEST: conv=thiscall args=0x40100000 ret=void use=trig seeds=96 poke=0x002EEC54:0x40140000 poke=0x4014013C:0x40150000
// PON_TEST: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x40160000|0x40160100|0x40160200}
// PON_TEST: stub=0x0014A25F:{0x40170000|0|0x40170100|0x40170200|0}
PON_FUNC(0x0014A436) void SX3ResourceManager::ResolveRegionTriggers(SX3StreamData* data) {
    ResLevelGeometry* geometry = g_resGamePointers_002EEC54->m_geometry;
    SX3StreamRegion* region = data->m_regions;
    for (u32 i = 0; i < data->m_regionCount; i++, region++) {
        if (region->m_loadTriggerCount != 0) {
            if (region->m_loadTriggers == NULL)
                region->m_loadTriggers = (void**)g_pfnAlloc(region->m_loadTriggerCount << 2, "loadtriggers");
            void** out = region->m_loadTriggers;
            for (s32 j = 0; j < region->m_loadTriggerCount; j++) {
                u32 handle = region->m_loadHandles[j];
                ResZoneTrigger* trigger = SX3Zones_FindTrigger(handle, geometry, NULL);
                if (trigger == NULL)
                    RimTrace("RESMAN ERROR: unable to find load trigger with handle %x\n", handle);
                else
                    trigger->m_flags &= ~0x20;
                *out++ = trigger;
            }
        }
        if (region->m_unloadTriggerCount != 0) {
            if (region->m_unloadTriggers == NULL)
                region->m_unloadTriggers = (void**)g_pfnAlloc(region->m_unloadTriggerCount << 2, "unloadtriggers");
            void** out = region->m_unloadTriggers;
            for (s32 j = 0; j < region->m_unloadTriggerCount; j++) {
                u32 handle = region->m_unloadHandles[j];
                ResZoneTrigger* trigger = SX3Zones_FindTrigger(handle, geometry, NULL);
                if (trigger == NULL)
                    RimTrace("RESMAN ERROR: unable to find unload trigger with handle %x\n", handle);
                else
                    trigger->m_flags &= ~0x20;
                *out++ = trigger;
            }
        }
    }
}

// Sets up a stream data file read into m_data: header {cluster count, region
// count}, the clusters, their arrays, the regions, their arrays (cluster indices
// become pointers).
// "hdr": a file at 0x40100000 with two clusters and two regions.
// PON_FIXTURE hdr: poke=0x4F000200:0x40100000 poke=0x40100000:{2|1|0} poke=0x40100004:{2|1|0}
// PON_FIXTURE hdr: poke=0x4010002C:{1|0} poke=0x4010002E:{0|2} poke=0x40100030:{3|0|1} poke=0x40100032:{0|1}
// PON_FIXTURE hdr: poke=0x40100034:{1|0} poke=0x40100036:{2|0} poke=0x40100038:{0|1} poke=0x4010003A:{1|0}
// PON_FIXTURE hdr: poke=0x4010003C:{0|3} poke=0x4010003E:{1|0}
// PON_FIXTURE hdr: poke=0x401000A0:{0|1} poke=0x401000A2:{1|0} poke=0x401000A4:{2|0} poke=0x401000A6:{0|1}
// PON_FIXTURE hdr: poke=0x401000A8:{1|1} poke=0x401000AA:{0|2} poke=0x401000AC:{4|0} poke=0x401000AE:{0|1}
// PON_FIXTURE hdr: poke=0x401000B0:{1|0} poke=0x401000B2:{0|3}
// PON_TEST: args=0x4F000100 ret=void use=hdr seeds=96
PON_FUNC(0x0014A574) void SX3StreamData_Setup(SX3StreamData* data) {
    u32* file = data->m_data;
    data->m_clusterCount = file[0];
    data->m_regionCount = file[1];
    data->m_clusters = (SX3StreamCluster*)(file + 2);
    u8* next = (u8*)(file + 2) + data->m_clusterCount * sizeof(SX3StreamCluster);
    SX3StreamCluster* cluster = data->m_clusters;
    for (u32 i = 0; i < data->m_clusterCount; i++, cluster++) {
        if (cluster->m_chunkCount != 0) {
            cluster->m_chunks = (char*)next;
            next += cluster->m_chunkCount * 0x20;
        }
        if (cluster->m_soundCount != 0) {
            cluster->m_sounds = (char*)next;
            next += cluster->m_soundCount * 0x40;
        }
        if (cluster->m_count30 != 0) {
            cluster->m_40 = next;
            next += cluster->m_count30 * 0x40;
        }
        if (cluster->m_animCount != 0) {
            cluster->m_anims = (char*)next;
            next += cluster->m_animCount * 0x40;
        }
        if (cluster->m_actorCount != 0) {
            cluster->m_actors = (char*)next;
            next += cluster->m_actorCount * 0x20;
        }
        if (cluster->m_count36 != 0) {
            cluster->m_6C = next;
            next += cluster->m_count36 * 0x40;
        }
        if (cluster->m_count28 != 0) {
            cluster->m_4C = next;
            next += cluster->m_count28 * 0xC;
        }
        if (cluster->m_count2A != 0) {
            cluster->m_50 = next;
            next += cluster->m_count2A * 0xC;
        }
        if (cluster->m_count2C != 0) {
            cluster->m_58 = next;
            next += cluster->m_count2C * 4;
        }
    }
    u32 regions = data->m_regionCount;
    data->m_regions = (SX3StreamRegion*)next;
    SX3StreamRegion* region = data->m_regions;
    next += regions * sizeof(SX3StreamRegion);
    for (u32 i = 0; i < data->m_regionCount; i++, region++) {
        if (region->m_loadTriggerCount != 0) {
            region->m_loadHandles = (u32*)next;
            next += region->m_loadTriggerCount * 4;
        }
        if (region->m_unloadTriggerCount != 0) {
            region->m_unloadHandles = (u32*)next;
            next += region->m_unloadTriggerCount * 4;
        }
        u32 count = region->m_clusterCount;
        if (count != 0) {
            region->m_40 = next;
            next += count * 0x20;
            region->m_clusters = (SX3StreamCluster**)next;
            next += count * 4;
            for (u32 k = 0; k < region->m_clusterCount; k++)
                region->m_clusters[k] = (SX3StreamCluster*)((u32)region->m_clusters[k] * sizeof(SX3StreamCluster) +
                                                            (u32)data->m_clusters);
        }
    }
}

// The region of that name, or NULL.
// PON_TEST: conv=stdcall args=str:abc|start|zz,0x40100000 ret=ptr poke=0x40100108:{0|1|3}
// PON_TEST: poke=0x40100110:0x40110000 poke=0x40110000:0x00636261 poke=0x40110054:0x72617473 poke=0x40110058:0x74
// PON_TEST: poke=0x401100A8:0
PON_FUNC(0x0014A713) SX3StreamRegion* __stdcall SX3StreamData_FindRegion(const char* name, SX3StreamData* data) {
    SX3StreamRegion* region = data->m_regions;
    for (u32 i = 0; i < data->m_regionCount; i++, region++) {
        if (strcmp(region->m_name, name) == 0)
            return region;
    }
    return NULL;
}

// Asks the platform manager (slots 7, then 6) to load a cluster's data.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=bool poke=0x4F000100:0x002AE174
// PON_TEST: stub=0x0016C60A:{0|1|1|2} stub=0x0016C58D:{0|1|0x100|1}
PON_FUNC(0x0014A752) bool SX3ResourceManager::RequestCluster(void* level, SX3StreamCluster* cluster, void* owner) {
    bool ok = vf07(level, cluster, owner);
    if (ok)
        ok = vf06(level, cluster, owner);
    return ok;
}

// Slots 6 and 7 of the base class (one body).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=bool
PON_FUNC(0x0014A784) bool SX3ResourceManager::vf06(void* level, SX3StreamCluster* cluster, void* owner) {
    return true;
}

// Sound bank load callback: events 0 and 1 end a request.
// PON_TEST: args={0|1|2|-1},int,int ret=void poke=0x0030FDE8:0x40100000 poke=0x40100028:{5|0}
PON_FUNC(0x0014A789) void SX3ResourceManager_SoundLoaded(s32 event) {
    if (event == 0 || event == 1)
        g_resourceManager->m_pendingRequests--;
}

// ---- suCriticalSection ------------------------------------------------------------------------

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0014A7A0) suCriticalSection::suCriticalSection(RTL_CRITICAL_SECTION* section) {
    m_section = section;
    RtlEnterCriticalSection(section);
}

// The out-of-line destructor (only the unwind tables refer to it).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0014A7BD) void __thiscall suCriticalSection_Destroy(suCriticalSection* lock) {
    lock->suCriticalSection::~suCriticalSection();
}

// ---- the manager (1) ------------------------------------------------------------------------

// Unloads every cluster of the stream data (UnLoadCluster with force until the
// reference count is 0).
// "clus": three clusters at 0x40100000 with reference counts 0..2.
// PON_TEST: conv=thiscall args=0x40200000 ret=void poke=0x40200104:{0|1|3} poke=0x4020010C:0x40100000
// PON_TEST: poke=0x40100026:{0|1} poke=0x4010009A:{2|0} poke=0x4010010E:{1|0}
// PON_TEST: poke=0x4F000100:0x002AB728 out=0x0014CBFD:0@0x26:0
PON_FUNC(0x0014A7F3) void SX3ResourceManager::UnloadAllClusters(SX3StreamData* data) {
    SX3StreamCluster* cluster = data->m_clusters;
    for (u32 i = 0; i < data->m_clusterCount; i++, cluster++) {
        while (cluster->m_refCount != 0)
            UnLoadCluster(cluster, true);
    }
}

// PON_TEST: conv=thiscall args=ptr ret=int
PON_FUNC(0x0014A834) u32 SX3ResourceManager::GetCluster38(SX3StreamCluster* cluster) {
    return (u32)cluster->m_chunks;
}

// Detaches an actor's loaded data from every actor slot's three model records.
// Does not use `this`.
// "slots": two slots at 0x40100000 whose models are at 0x40200000.. and point to 0x40300000 or not.
// PON_FIXTURE slots: poke=0x002EEC54:0x40400000 poke=0x40400110:{2|1|0} poke=0x40400154:0x40100000
// PON_FIXTURE slots: poke=0x40100048:{0x40200000|0} poke=0x4010004C:0x40200100 poke=0x40100050:{0|0x40200200}
// PON_FIXTURE slots: poke=0x401000AC:0x40200300 poke=0x401000B0:{0x40200400|0} poke=0x401000B4:0x40200500
// PON_FIXTURE slots: poke=0x40200040:0x40300000 poke=0x40200140:{0x40300000|7} poke=0x40200240:0x40300000
// PON_FIXTURE slots: poke=0x40200340:{1|0x40300000} poke=0x40200440:0x40300000 poke=0x40200540:{0x40300000|0}
// PON_TEST: conv=thiscall args={0x40300000|0} ret=void use=slots
PON_FUNC(0x0014A83E) void SX3ResourceManager::DetachActorData(u8* data) {
    if (data != NULL)
        data[0x42] &= ~1;
    ResActorSlot* slot = g_resGamePointers_002EEC54->m_actorSlots;
    for (s32 i = 0; i < g_resGamePointers_002EEC54->m_actorSlotCount; i++, slot++) {
        for (s32 m = 0; m < 3; m++) {
            ResActorModel* model = slot->m_models[m];
            if (model != NULL && model->m_data == data) {
                model->m_flags &= ~1;
                model->m_data = NULL;
            }
        }
    }
}

// Points the particle engine at the level's particle resources. Does not use `this`.
// PON_TEST: conv=thiscall args={0|0x40100000} ret=void poke=0x40100070:{0|0x40200000} poke=0x40200000:0x11
// PON_TEST: poke=0x40200004:0x22 poke=0x40200008:0x33
PON_FUNC(0x0014A8B5) void SX3ResourceManager::SetParticleResources(SX3Level* level) {
    if (level != NULL && level->m_particles != NULL) {
        g_pfxWad = level->m_particles->m_wad;
        g_pfxSpaceWarpWad = level->m_particles->m_spaceWarpWad;
        g_pfxTextures = level->m_particles->m_textures;
        Pfx_UpdateCounts();
    }
}

// Disk request callback: one request fewer.
// PON_TEST: ret=void poke=0x0030FDE8:0x40100000 poke=0x40100028:{5|0}
PON_FUNC(0x0014A8EC) void SX3ResourceManager_RequestDone() {
    g_resourceManager->m_pendingRequests--;
}

// Unloads the default dialog lines of every voice of an AI actor's type (actor
// kind 10). Returns 1.
// PON_TEST: args=0x40100000 ret=int poke=0x40100028:{10|10|3} poke=0x4010002C:{4|5}
// PON_TEST: stub=0x00083242:1 out=0x00083242:2:{0|1|3} out=0x00083242:1@0:7 out=0x00083242:1@4:8 out=0x00083242:1@8:9
PON_FUNC(0x0014A8F5) s32 SX3ResourceManager_UnloadActorVoices(u8* actor) {
    if (*(s32*)(actor + 0x28) == 10) {
        u32 count = 0;
        s32 voices[8];
        CDialogMan* dialog = CDialogMan::GetInstance();
        AI_GetVoicesOfType(*(s32*)(actor + 0x2C), voices, (s32*)&count);
        for (u32 i = 0; i < count; i++)
            dialog->unloadLines(voices[i]);
    }
    return 1;
}

// Whether the actor slot's model (its ".dcs_11" file) is loaded.
// PON_TEST: conv=thiscall args={-1|0|1|2|5} ret=bool poke=0x002EEC54:0x40100000 poke=0x40100110:{3|2}
// PON_TEST: poke=0x40100154:0x40200000 poke=0x40200048:{0x40300000|0} poke=0x402000AC:0x40300100
// PON_TEST: poke=0x40300000:0x6D2E6F6E poke=0x40300004:0x6C6564 poke=0x40300100:0x612E6278 poke=0x40300104:0x62632E
// PON_TEST: poke=0x4F000100:0x002AE174 stub=0x0014AC8D:{0|0x40400000} stub=0x001FA320:{0x40500000}
PON_FUNC(0x0014A943) bool SX3ResourceManager::IsActorLoaded(s32 slot) {
    char path[0x80];
    char suffix[0x10];
    if (slot < 0 || slot >= g_resGamePointers_002EEC54->m_actorSlotCount)
        return false;
    ResActorModel* model = g_resGamePointers_002EEC54->m_actorSlots[slot].m_models[0];
    if (model == NULL)
        return false;
    strcpy(path, model->m_path);
    *strrchr(path, '.') = 0;
    sprintf(suffix, ".dcs_%d", 0xB);
    strcat(path, suffix);
    StrLowerAscii_00211E30(path);
    return FindActor(Hash_String(path), NULL) != NULL;
}

// ---- list instances (SU_LinkList.h) -------------------------------------------------------------

// The node holding this element (the list of streamed files).
// PON_TEST: conv=thiscall args={0x40100008|0x40100028|0x40100018|0x40100000} ret=ptr
// PON_TEST: poke=0x4F000100:{0x40100000|0} poke=0x40100000:0x40100020 poke=0x40100020:0
PON_FUNC(0x0014A9DB) SULinkNode<SX3FileResource>* __thiscall SX3FileList_NodeOf(SU_LinkList<SX3FileResource>* list,
                                                                              SX3FileResource* data) {
    for (SULinkNode<SX3FileResource>* node = list->m_head; node != NULL; node = node->m_next) {
        if (&node->m_data == data)
            return node;
    }
    return NULL;
}

// Clear() of lists of plain elements: one body shared by identical-code folding
// (MoviePlayer.cpp, RimExecute.cpp, LouieManager.cpp, ... refer to it).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40100000} poke=0x40100000:{0|0x40100100}
// PON_TEST: poke=0x40100100:0 poke=0x4F000108:3
template <> PON_FUNC(0x0014A9F7) void SU_LinkList<SX3ActorWriteback>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40100000}
template <> PON_FUNC(0x0014AA48) SULinkNode<SX3ClusterRef>* SU_LinkList<SX3ClusterRef>::NewNode(SULinkNode<SX3ClusterRef>* prev,
                                                                                   SULinkNode<SX3ClusterRef>* next,
                                                                                   const char* name) {
    return NewNodeBody(prev, next, name);
}

// DeleteNode() of lists of plain elements (folded; RimExecute.cpp, LouieManager.cpp).
// PON_TEST: conv=thiscall args=ptr ret=void
template <> PON_FUNC(0x0014AA73) void SU_LinkList<SX3ActorWriteback>::DeleteNode(SULinkNode<SX3ActorWriteback>* node) {
    operator delete(node);
    m_count--;
}

// The out-of-line node destructors (the element's destructor).
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0014AABF) SULinkNode<SX3StreamData>::~SULinkNode() {
}

// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0014AAC7) SULinkNode<SX3FileResource>::~SULinkNode() {
}

// ---- SX3ResourceLock ----------------------------------------------------------------------------

// Spins until the platform manager grants lock `id`.
// PON_TEST: conv=thiscall args={0|1|0x1FF} ret=ptr poke=0x0030FDE8:0x40100000 stub=0x0016AACE:{0|0|1}
PON_FUNC(0x0014AACF) SX3ResourceLock::SX3ResourceLock(u8 id) {
    m_id = id;
    ResPlatformManager* manager = (ResPlatformManager*)g_resourceManager;
    while (!manager->TryLock_0016AACE(m_id)) {
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|1|0x7F01} poke=0x0030FDE8:0x40100000
PON_FUNC(0x0014AAF6) SX3ResourceLock::~SX3ResourceLock() {
    ((ResPlatformManager*)g_resourceManager)->Unlock_0016AB06(m_id);
}

// ---- resource records ---------------------------------------------------------------------------

// Frees a streamed texture library (flag 0x20): its object, the pages after the
// 0x1080-byte header go back to plain read/write, then the memory.
// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|0x40100000|0x40100000} poke=0x4F000106:{0x20|0|0x20|0x120}
// PON_TEST: poke=0x4010005C:{0|0x40200000} poke=0x40200000:0x0027EAF4 poke=0x40100044:0x40300000 poke=0x40100074:0x8000
// PON_TEST: poke=0x002EFB0C:0x7C100000
PON_FUNC(0x0014AB07) SX3TextureEntry::~SX3TextureEntry() {
    if (m_texture == NULL || !(*(u8*)&m_flags & 0x20))
        return;
    ResTextureLib* lib = (ResTextureLib*)m_texture;
    if (lib->m_5C != NULL)
        delete lib->m_5C;
    void* memory = ((ResTextureLib*)m_texture)->m_memory;
    u32 pages = Mem_ToVirtual_001608CB(SX3Heap_AlignUp(Mem_ToPhysical_001608C1(memory) + 0x1080, 0x1000));
    SetPhysicalWriteCombine(pages, ((ResTextureLib*)m_texture)->m_size, false);
    g_pfnFree(memory);
    m_texture = NULL;
}

// Releases a material library: unless not owned (4), its object (unless flag 1);
// a streamed one (0x20) is also detached from the level geometry and freed.
// PON_TEST: conv=thiscall ret=void poke=0x4F000106:{0|4|1|0x20|0x21|0x24} poke=0x4F000108:{0x40100000|0}
// PON_TEST: poke=0x002EFB0C:0x7C100000
PON_FUNC(0x0014AB69) SX3MaterialEntry::~SX3MaterialEntry() {
    u16 flags = m_flags;
    if (flags & 4)
        return;
    if (m_material != NULL && !(flags & 1))
        ((ResMaterialLib*)m_material)->Release_000A8B94();
    if (*(u8*)&m_flags & 0x20) {
        SX3Material_ClearGeometryRefs((ResMaterialLib*)m_material);
        ((ResMaterialLib*)m_material)->Release_000A892C();
        g_pfnFree(m_material);
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000108:0x40100000 poke=0x4010004C:0x40200000 poke=0x40200000:0x0027EAF4
// PON_TEST: poke=0x0030FDE8:0x40300000 stub=0x0016ADA9:{0|0x40400000} poke=0x40400000:0x0027EAF4
// PON_TEST: poke=0x4F000198:{0|0x40500000} poke=0x4F0001B0:{0x40600000|0} poke=0x4F0001BC:{0|2}
// PON_TEST: poke=0x4F0001B4:0 poke=0x002EFB0C:0x7C100000
PON_FUNC(0x0014ABA7) SX3ActorEntry::~SX3ActorEntry() {
    ((ResActor*)m_actor)->m_4C->~ResVirtualObject();
    ResPlatformManager* manager = (ResPlatformManager*)g_resourceManager;
    ResVirtualObject* object = manager->TakeActorObject_0016ADA9(m_actor);
    if (object != NULL)
        delete object;
    manager->ReleaseActor_0016ADB6(m_actor);
    if (m_98 != NULL)
        g_pfnFree(m_98);
    if (m_B0 != NULL)
        g_pfnFree(m_B0);
    if (m_writebacks.m_count != 0) {
        RimTrace("RESMAN: actor %x was removed when it had writebacks\n", m_hash);
        m_writebacks.Clear();
    }
}

// ---- the manager (2) ------------------------------------------------------------------------

// The region to start in: the player's checkpoint region, else the last region
// flagged as a start region (1). Does not use `this`.
// PON_TEST: conv=thiscall args=0x40100000 ret=ptr poke=0x002CF220:0x40200000 poke=0x40200054:{0|0x41|0}
// PON_TEST: poke=0x40100108:{0|1|3} poke=0x40100110:0x40300000 poke=0x40300020:{0|1} poke=0x40300074:{1|0} poke=0x403000C8:{2|1}
PON_FUNC(0x0014AC4E) SX3StreamRegion* SX3ResourceManager::GetStartRegion(SX3StreamData* data) {
    if (g_resPlayer_002CF220->m_checkpoint[0] != 0)
        return SX3StreamData_FindRegion(g_resPlayer_002CF220->m_checkpoint, data);
    SX3StreamRegion* found = NULL;
    SX3StreamRegion* region = data->m_regions;
    for (u32 n = data->m_regionCount; n != 0; n--, region++) {
        if (region->m_flags & 1)
            found = region;
    }
    return found;
}

// "actors": three nodes 0x40100000/+0x100/+0x200 (hash at +8, heap byte at +0xD).
// PON_FIXTURE actors: poke=0x4F0001A8:{0x40100000|0} poke=0x40100000:0x40100100 poke=0x40100100:0x40100200 poke=0x40100200:0
// PON_FIXTURE actors: poke=0x40100008:0x11 poke=0x40100108:0x22 poke=0x40100208:0x22 poke=0x4010000D:1 poke=0x4010010D:{2|1} poke=0x4010020D:1
// PON_TEST: conv=thiscall args={0x11|0x22|0x33},{0|0x40300000} ret=ptr use=actors poke=0x4F00012C:{1|0x201}
PON_FUNC(0x0014AC8D) SX3ActorEntry* SX3ResourceManager::FindActor(u32 hash, SULinkNode<SX3ActorEntry>** nodeOut) {
    for (SULinkNode<SX3ActorEntry>* node = m_actors.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_hash == hash && node->m_data.m_heap == (u8)m_heap) {
            if (nodeOut != NULL)
                *nodeOut = node;
            return &node->m_data;
        }
    }
    return NULL;
}

// PON_TEST: conv=thiscall args={0x11|0x22|0x33},{0|0x40300000} ret=ptr poke=0x4F00012C:{1|0x201}
// PON_TEST: poke=0x4F0001B8:{0x40100000|0} poke=0x40100000:0x40100100 poke=0x40100100:0x40100200 poke=0x40100200:0
// PON_TEST: poke=0x40100008:0x11 poke=0x40100108:0x22 poke=0x40100208:0x22 poke=0x4010000D:1 poke=0x4010010D:{2|1} poke=0x4010020D:1
PON_FUNC(0x0014ACC9) SX3FileResource* SX3ResourceManager::FindFile(u32 hash, SULinkNode<SX3FileResource>** nodeOut) {
    for (SULinkNode<SX3FileResource>* node = m_files.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_hash == hash && node->m_data.m_heap == (u8)m_heap) {
            if (nodeOut != NULL)
                *nodeOut = node;
            return &node->m_data;
        }
    }
    return NULL;
}

// Slot 10: detaches the actor's data and frees its block.
// PON_TEST: conv=thiscall args=0x40100000 ret=void poke=0x40100010:{0|0x40200000} poke=0x002EFB0C:0x7C100000
PON_FUNC(0x0014AD05) void SX3ResourceManager::ReleaseActorEntry(SX3ActorEntry* entry) {
    DetachActorData(entry->m_actor);
    if (entry->m_10 != NULL) {
        g_pfnFree(entry->m_10);
        entry->m_10 = NULL;
    }
}

// The loaded level for (level, load point), or NULL.
// PON_TEST: conv=thiscall args={1|2|3},{0|1|5} ret=ptr poke=0x4F000104:{0x40100000|0}
// PON_TEST: poke=0x40100000:0x40100100 poke=0x40100100:0 poke=0x40100008:0x40200000 poke=0x40100108:0x40300000
// PON_TEST: poke=0x40200060:1 poke=0x40200064:{0|5} poke=0x40300060:{2|1} poke=0x40300064:{1|0}
PON_FUNC(0x0014AD29) SX3Level* SX3ResourceManager::FindLevel(s32 level, s32 loadPoint) {
    for (SULinkNode<SX3Level*>* node = m_levels.m_head; node != NULL; node = node->m_next) {
        SX3Level* l = node->m_data;
        if (l->m_level == level && l->m_loadPoint == loadPoint)
            return l;
    }
    return NULL;
}

// The active region when exactly one is active.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000148:{0|1|2} poke=0x4F000140:0x40100000 poke=0x40100008:0x40200000
PON_FUNC(0x0014AD50) SX3StreamRegion* SX3ResourceManager::GetOnlyActiveRegion() {
    if (m_activeRegions.m_count == 1)
        return m_activeRegions.m_head->m_data;
    return NULL;
}

// Whether every background chunk ("zone") of every active region's clusters is
// loaded (zone flag 1); always true without streaming.
// "act": two active-region nodes; region 0x40200000 with clusters 0x40300000 /
// 0x40300100 whose chunk names match zones of the geometry 0x40400000.
// PON_FIXTURE act: poke=0x4F000140:{0x40100000|0} poke=0x40100000:{0x40100100|0} poke=0x40100100:0
// PON_FIXTURE act: poke=0x40100008:{0x40200000|0} poke=0x40100108:0x40200000
// PON_FIXTURE act: poke=0x40200038:{2|1|0} poke=0x4020003C:0x40210000 poke=0x40210000:0x40300000 poke=0x40210004:0x40300100
// PON_FIXTURE act: poke=0x40300024:{2|1|0} poke=0x40300038:0x40310000 poke=0x4030005C:0x40400000
// PON_FIXTURE act: poke=0x40300124:1 poke=0x40300138:0x40310100 poke=0x4030015C:0x40400000
// PON_FIXTURE act: poke=0x40310000:0x61 poke=0x40310020:0x62 poke=0x40310100:0x63
// PON_FIXTURE act: poke=0x4040004C:{2|0|3} poke=0x4040009C:0x40500000
// PON_FIXTURE act: poke=0x40500010:0x62 poke=0x40500002:{1|0|1} poke=0x40500100:0x63 poke=0x405000F2:{1|1|0}
// PON_FIXTURE act: poke=0x405001F0:0x61 poke=0x405001E2:1
// PON_TEST: conv=thiscall ret=bool use=act seeds=128 poke=0x002EEC64:{0|1|1|1}
PON_FUNC(0x0014AD60) bool SX3ResourceManager::IsStreamingDone() {
    if (g_streaming_002EEC64 == 0)
        return true;
    SULinkNode<SX3StreamRegion*>* node = m_activeRegions.m_head;
    if (node == NULL)
        return true;
    do {
        SX3StreamRegion* region = node->m_data;
        node = node->m_next;
        if (region != NULL) {
            for (u32 c = 0; c < region->m_clusterCount; c++) {
                SX3StreamCluster* cluster = region->m_clusters[c];
                char* chunk = cluster->m_chunks;
                for (s32 k = 0; k < cluster->m_chunkCount; k++, chunk += 0x20) {
                    ResLevelGeometry* geometry = (ResLevelGeometry*)cluster->m_5C;
                    ResZone* zone = geometry->m_zones;
                    s32 zones = geometry->m_zoneCount;
                    for (s32 z = 0; z < zones; z++, zone++) {
                        if (_stricmp((char*)zone + 0x10, chunk) == 0 && !(((u8*)zone)[2] & 1))
                            return false;
                    }
                }
            }
        }
    } while (node != NULL);
    return true;
}

// Disk callback of a level's geometry ("asbchunk2"): sets the geometry up and
// requests the start region's clusters with it.
// PON_TEST: args=int,ptr,0x40100000 ret=void poke=0x40100068:0x40200000 poke=0x0030FDE8:0x4F000100
// PON_TEST: stub=0x000C337A:{0x40300000} stub=0x0014AC4E:{0x40400000} poke=0x40400038:{2|0|-1}
// PON_TEST: poke=0x4040003C:0x40500000 poke=0x40500000:0x40600000 poke=0x40500004:0x40600100 poke=0x4F000128:5
PON_FUNC(0x0014AE21) void SX3ResourceManager_GeometryLoaded(s32 a1, u8* data, SX3Level* level) {
    void* geometry = Level_SetupGeometry_000C337A(data);
    SX3StreamRegion* region = g_resourceManager->GetStartRegion(level->m_streamData);
    SX3StreamCluster** clusters = region->m_clusters;
    s32 count = (s32)region->m_clusterCount;
    if (count > 0) {
        do {
            SX3StreamCluster* cluster = *clusters++;
            cluster->m_flags |= 0x10;
            cluster->m_5C = geometry;
            g_resourceManager->RequestCluster(level->m_streamData, cluster, geometry);
        } while (--count);
    }
    g_resourceManager->m_pendingRequests--;
}

// The "Clusters" node of a cluster, or NULL.
// PON_TEST: conv=thiscall args={0x111|0x222|0x333} ret=ptr poke=0x4F000178:{0x40100000|0} poke=0x40100000:0x40100100
// PON_TEST: poke=0x40100100:0 poke=0x40100008:0x111 poke=0x40100108:0x222
PON_FUNC(0x0014AE7E) SULinkNode<SX3ClusterRef>* SX3ResourceManager::FindClusterRef(SX3StreamCluster* cluster) {
    for (SULinkNode<SX3ClusterRef>* node = m_clusters.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_cluster == cluster)
            return node;
    }
    return NULL;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x0014AA48:{0x40100000|0x40200000}
template <> PON_FUNC(0x0014AE9B) SX3ClusterRef* SU_LinkList<SX3ClusterRef>::AddTail(const char* name) {
    return AddTailBody(name);
}

// ==== CChain<int> (NoisePilot3 Heap\Chain.h; links of 0x10 bytes) ==================================
// The instance's members are emitted here (vftable 0x002AB034). The linker also
// folded CChain<CDiskManCacheSlot*>'s identical getLinkFast, shutdown and setup
// onto these copies (DiskManBack.cpp / DiskManCache.cpp refer to them). Bodies are
// NP3ChainImpl's (Heap\ChainImpl.h) except where MSVC called isEmpty() out of line
// (remove, find: 0x000CA874, folded) and findIndex (not in ChainImpl).

// "ichain": a CChain<int> at `this` that is its own root, with four links at
// 0x4E000000 (stride 0x10) listed 0 -> 1 -> 2 -> 3 holding 10, 20, 30, 40.
// PON_FIXTURE ichain: poke=0x4F000100:0x002AB034 poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:4 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE ichain: poke=0x4F000110:{0x4E000000|0x4E000000|0x4E000010|0} poke=0x4F000114:{0x4E000030|0x4E000030|0x4E000000|0}
// PON_FIXTURE ichain: poke=0x4F000118:{0|0x4E000040} poke=0x4F00011C:{0|2} poke=0x4F000120:0 poke=0x4F000124:0x4F000100
// PON_FIXTURE ichain: poke=0x4F000128:0x4E000000 poke=0x4F00012C:0 poke=0x4F000130:0
// PON_FIXTURE ichain: poke=0x4E000000:0 poke=0x4E000004:0x4E000010 poke=0x4E000008:0 poke=0x4E00000C:{10|30}
// PON_FIXTURE ichain: poke=0x4E000010:1 poke=0x4E000014:0x4E000020 poke=0x4E000018:0x4E000000 poke=0x4E00001C:{20|10}
// PON_FIXTURE ichain: poke=0x4E000020:2 poke=0x4E000024:0x4E000030 poke=0x4E000028:0x4E000010 poke=0x4E00002C:{30|20}
// PON_FIXTURE ichain: poke=0x4E000030:3 poke=0x4E000034:0 poke=0x4E000038:0x4E000020 poke=0x4E00003C:{40|10}
// "iother": a second chain at 0x4F800100 (links at 0x4E800000) like "ichain".
// PON_FIXTURE iother: poke=0x4F800100:0x002AB034 poke=0x4F800104:{1|1|1|0} poke=0x4F800108:4 poke=0x4F80010C:{4|4|4|3}
// PON_FIXTURE iother: poke=0x4F800110:0x4E800000 poke=0x4F800114:0x4E800030 poke=0x4F800118:0 poke=0x4F80011C:{0|0|0|2}
// PON_FIXTURE iother: poke=0x4F800120:0 poke=0x4F800124:0x4F800100 poke=0x4F800128:0x4E800000
// PON_FIXTURE iother: poke=0x4F80012C:0 poke=0x4F800130:0
// PON_FIXTURE iother: poke=0x4E800000:0 poke=0x4E800004:0x4E800010 poke=0x4E800008:0 poke=0x4E80000C:{10|30}
// PON_FIXTURE iother: poke=0x4E800010:1 poke=0x4E800014:0x4E800020 poke=0x4E800018:0x4E800000 poke=0x4E80001C:{20|10}
// PON_FIXTURE iother: poke=0x4E800020:2 poke=0x4E800024:0x4E800030 poke=0x4E800028:0x4E800010 poke=0x4E80002C:{30|20}
// PON_FIXTURE iother: poke=0x4E800030:3 poke=0x4E800034:0 poke=0x4E800038:0x4E800020 poke=0x4E80003C:{40|40}
// "iheap": CHeap::s_heap is 0 or a heap that is set up or not.
// PON_FIXTURE iheap: poke=0x0030ACF4:{0|0x4F900100|0x4F900100} poke=0x4F900104:{0|1} execute=0x000EED20,0x000EE4AE

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x0014AA19) IntChain::CChain() {
    NP3ChainImpl::construct(this);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1},ptr ret=int use=ichain
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <> PON_FUNC(0x0014AA87) BOOL IntChain::getLink(u32 index, IntLink** out) const {
    return NP3ChainImpl::getLink(this, index, out);
}

// PON_TEST: conv=thiscall args={0|2|4|-1},ptr ret=int use=ichain execute=0x0014AA87
template <> PON_FUNC(0x0014AEC3) BOOL IntChain::get(u32 index, int** out) const {
    return NP3ChainImpl::get(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9} ret=ptr use=ichain
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <> PON_FUNC(0x0014AEF7) IntLink* IntChain::getLinkFast(u32 index) const {
    return NP3ChainImpl::getLinkFast(this, index);
}

// Moves link `index` (all used links for -1) to the free list.
// PON_TEST: conv=thiscall args={-1|0|1|2|3|-1|7},{0|0x40100100} ret=int seeds=256 use=ichain
// PON_TEST: execute=0x0014AA87,0x000CA874
template <> PON_FUNC(0x0014AF1A) BOOL IntChain::remove(s32 index, int* out) {
    if (!m_isSetup)
        return FALSE;
    if (index == -1) {
        if (!isEmpty()) {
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
    IntLink* link = NULL;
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

// PON_TEST: conv=thiscall args={0|1|2|3|9},{-1|0|1|3|2|8} ret=int seeds=256 use=ichain execute=0x0014AA87
template <> PON_FUNC(0x0014B047) BOOL IntChain::move(s32 index, s32 before) {
    return NP3ChainImpl::move(this, index, before);
}

// PON_TEST: conv=thiscall args={0|1|2|3|9},{0|1|3|2|8} ret=int seeds=256 use=ichain execute=0x0014AA87
template <> PON_FUNC(0x0014B18D) BOOL IntChain::swap(s32 a, s32 b) {
    return NP3ChainImpl::swap(this, a, b);
}

// The index of the link found by find() (slot 14), -1 when none.
// PON_TEST: conv=thiscall args=ptr,0x40100100,{1|0|-1},{-1|0|2} ret=int use=ichain
// PON_TEST: stub=0x0014B2F9:{0|1|1} out=0x0014B2F9:1:{0|0x4E000020}
template <> PON_FUNC(0x0014B2B4) BOOL IntChain::findIndex(const int* key, s32* outIndex, s32 direction, s32 start) {
    IntLink* link = NULL;
    if (!m_isSetup || !find(key, &link, direction, start))
        return FALSE;
    if (link == NULL)
        *outIndex = -1;
    else
        *outIndex = link->m_index;
    return TRUE;
}

// Linear search from link `start` (-1: the head, or the tail when direction != 1).
// PON_TEST: conv=thiscall args=0x40100100,ptr,{1|0|-1},{-1|0|2|3|9} ret=int seeds=256 use=ichain
// PON_TEST: poke=0x40100100:{10|20|40|5} execute=0x0014AA87,0x000CA874
template <> PON_FUNC(0x0014B2F9) BOOL IntChain::find(const int* key, IntLink** out, s32 direction, s32 start) {
    IntLink* link = NULL;
    *out = NULL;
    if (isEmpty())
        goto done;
    if (start == -1) {
        link = direction == 1 ? m_root->m_head : m_root->m_tail;
    } else if (!getLink(start, &link)) {
        return FALSE;
    }
    if (direction == 1) {
        while (link && link->m_data != *key)
            link = link->m_next;
    } else {
        while (link && link->m_data != *key)
            link = link->m_prev;
    }
done:
    *out = link;
    return TRUE;
}

// PON_TEST: conv=thiscall args=0x4F800100 ret=int seeds=256 use=ichain,iother
// PON_TEST: execute=0x0014B8FC,0x0014AA87,0x0014B915,0x00013833
template <> PON_FUNC(0x0014B828) BOOL IntChain::operator==(const IntChain& other) const {
    return NP3ChainImpl::equals(this, other);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|4|7} poke=0x4F000120:{0|0x4F800100} poke=0x4F800108:3
// PON_TEST: poke=0x4F800120:{0|0x4F900100} poke=0x4F900108:2 poke=0x4F900120:0
template <> PON_FUNC(0x0014B8FC) u32 IntChain::getCapacity() const {
    return NP3ChainImpl::getCapacity(this);
}

// PON_TEST: conv=thiscall args={0|1|3|9|-1} ret=int use=ichain execute=0x0014AA87
template <> PON_FUNC(0x0014B915) s32 IntChain::getNext(s32 index) const {
    return NP3ChainImpl::getNext(this, index);
}

// PON_TEST: conv=thiscall args={1|4|0x100} ret=int use=iheap stub=0x000EF426:{0|1|1|1}
// PON_TEST: out=0x000EF426:1:{0|1|1|1}
template <> PON_FUNC(0x0014B948) BOOL IntChain::allocateLinks(u32 count) {
    return NP3ChainImpl::allocateLinks(this, count);
}

// PON_TEST: args=ptr,{0|1|4} ret=void stub=0x000E6242:{0x40100000|0|0x40200000}
template <> PON_FUNC(0x0014B9AA) void NP3New<IntLink>(IntLink*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&IntLink_Ctor_000CDF1E, (void*)&ResEmpty_00023ECD);
}

// PON_TEST: conv=thiscall ret=int
template <> PON_FUNC(0x0014BBD5) BOOL IntChain::shutdown() {
    return NP3ChainImpl::shutdown(this);
}

// PON_TEST: conv=thiscall args={0|1|3|4},{0|2|0xFFFFFFFE|0xFFFFFFFC},ptr,ptr ret=int poke=0x4F000100:0x002AB034
// PON_TEST: poke=0x4F000104:{0|0|0|1} poke=0x4F000128:0x4E000000 stub=0x0014B948:{0|1|1|1}
template <> PON_FUNC(0x0014C59A) BOOL IntChain::setup(u32 count, u32 growBy, Compare less, Compare greater) {
    return NP3ChainImpl::setup(this, count, growBy, less, greater);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
template <> PON_FUNC(0x0014C69B) void* IntChain::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::vectorDeletingDestructor(this, flags, (void*)&IntChain_Dtor_0014C58F);
}

// PON_TEST: conv=thiscall args={0x4F800100|0x4F000100} ret=ptr use=ichain,iother
// PON_TEST: stub=0x0014C59A:{0|1|1|2} stub=0x0014AEC3:{0|1|1|1|2} poke=0x4F000100:0x002AB034
template <> PON_FUNC(0x0014DF01) IntChain& IntChain::operator=(const IntChain& other) {
    return NP3ChainImpl::assign(this, other);
}

// Takes a free link (growing the chain), stores the value, links it in front of
// `before` (-1 = at the end). The inlined setData() stores the value and compares
// the stored value with *data again: for an int both are the same value, so the
// failure branch (return the link to the free list) cannot run:
// PON_TEST: dead=0x0014E9E4-0x0014EA0F
// PON_TEST: conv=thiscall args=0x40100100,{-1|0|1|3|9},{0|0x40200000} ret=int seeds=256 use=ichain
// PON_TEST: poke=0x40100100:{77|5} stub=0x0014EAC7:{0|1|1|1|1} out=0x00015BAC:0:{0x4E000040|0x4E000050}
// PON_TEST: stub=0x00015BAC:{0|1|1|1|1} execute=0x0014AA87 poke=0x4E000040:4 poke=0x4E000050:5
template <> PON_FUNC(0x0014E9A8) BOOL IntChain::add(const int* data, s32 before, s32* outIndex) {
    return NP3ChainImpl::add(this, data, before, outIndex);
}

// Makes sure a free link exists (appends a block of m_growBy links when full).
// PON_TEST: conv=thiscall ret=int seeds=256 use=ichain,iheap poke=0x4F00011C:{0|2|0xFFFFFFFE}
// PON_TEST: poke=0x4F000120:{0|0|0x4F800100} use=iother poke=0x4F800124:0x4F000100 poke=0x4F80011C:{0|2}
// PON_TEST: stub=0x000EF426:{0|1} out=0x000EF426:1:{0|1|1} out=0x0014EBBD:0:{0x4F900200|0x4FA00100}
// PON_TEST: stub=0x0014C59A:{0|1|1} poke=0x4F900208:{2|3} poke=0x4F900228:0x4E900000 poke=0x4FA00108:2 poke=0x4FA00128:0x4EA00000
// PON_TEST: execute=0x0014B8FC poke=0x4F00010C:{4|8|8|4}
template <> PON_FUNC(0x0014EAC7) BOOL IntChain::grow() {
    return NP3ChainImpl::grow(this);
}

// PON_TEST: args=ptr,{0|1|3} ret=void stub=0x000E6242:{0x40100000|0|0x40200000}
template <> PON_FUNC(0x0014EBBD) void NP3New<IntChain>(IntChain*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&IntChain_Ctor_0014AA19, (void*)&IntChain_Dtor_0014C58F);
}

// ==== end of file ===============================================================================
// Emits the inline members of CChain<int>, among them the out-of-line ~CChain
// validated from config/generated_functions.d/SX3ResourceManager.tsv.
template class CChain<int>;
