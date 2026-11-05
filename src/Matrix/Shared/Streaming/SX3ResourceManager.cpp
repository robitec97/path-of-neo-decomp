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
#include "NoisePilot3/unknown/DiskManFront.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "NoisePilot3/unknown/Ticker.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

#define SX3RESMAN_FILE "Z:\\M3\\Code\\Matrix\\Shared\\Streaming\\SX3ResourceManager.cpp"

// ---- externals ----------------------------------------------------------------------------------
// The game pointers (0x002EEC54): only the fields used here.
struct ResZoneTrigger {          // 0x88 bytes
    u8 m_00[0x30];
    u32 m_state;                 // 0x30: 0x200 off, 0x2000 fired (cleared when a region resolves it),
                                 //       0x4000000 fired by RIM, 0x20000000 one-shot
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
void SXAlloc_SetThreadHeapOffset(s32 offset);   // 0x000465A7
PON_REF(0x000465A7, &SXAlloc_SetThreadHeapOffset);
void SXAlloc_SkipNextClear();                   // 0x000465F6
PON_REF(0x000465F6, &SXAlloc_SkipNextClear);
u32 SXAlloc_GetHeap1C(int heap);                // 0x00046603
PON_REF(0x00046603, &SXAlloc_GetHeap1C);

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

// Sets up a level's loaded geometry block (relocation; level code, 0x000C337A);
// returns the geometry (zones +0x4C/+0x9C).
void* Level_SetupGeometry_000C337A(u8* data);
PON_REF(0x000C337A, &Level_SetupGeometry_000C337A);

// Actors (+0x4C an object with a virtual destructor).
struct ResActor {
    u8 m_00[0x4C];
    ResVirtualObject* m_4C;      // 0x4C
};

// A Dinkumware std::deque<T> (T trivially destructible; the element type is not
// known): _Tidy() is emitted here (0x0014C356).
struct ResDeque {
    void _Tidy();
    u32 m_alloc;                 // 0x00
    void** m_map;                // 0x04
    u32 m_mapSize;               // 0x08
    u32 m_offset;                // 0x0C
    u32 m_size;                  // 0x10
};
PON_SIZE(ResDeque, 0x14);

// The platform manager (SG_SX3ResourceManager.cpp, code 0x0016AACE..): what this
// file calls on g_resourceManager, and the members after the base class.
struct ResPlatformManager {
    u8 m_base[0x140];
    ResDeque m_queue;            // 0x140
    RTL_CRITICAL_SECTION m_lock; // 0x154
    bool TryLock_0016AACE(u8 id);               // 0x0016AACE
    void Unlock_0016AB06(u8 id);                // 0x0016AB06
    ResVirtualObject* TakeActorObject_0016ADA9(void* key);   // 0x0016ADA9: the platform objects of an actor / cluster
    void ReleaseKey_0016AD22(void* key);        // 0x0016AD22
    void ReleaseActor_0016ADB6(u8* actor);      // 0x0016ADB6
};
PON_REF(0x0016AACE, &ResPlatformManager::TryLock_0016AACE);
PON_REF(0x0016AB06, &ResPlatformManager::Unlock_0016AB06);
PON_REF(0x0016AB06, &SX3ResourceManager::PlatformUnlock_0016AB06);
PON_REF(0x0016ADA9, &ResPlatformManager::TakeActorObject_0016ADA9);
PON_REF(0x0016ADB6, &ResPlatformManager::ReleaseActor_0016ADB6);
PON_REF(0x0016AD22, &ResPlatformManager::ReleaseKey_0016AD22);
PON_OFFSET(ResPlatformManager, m_lock, 0x154);
// Other platform objects flushed with the manager (0x003126A8, 0x0032C568).
struct ResPlatform3126A8 {
    void Flush_0015F349();                      // 0x0015F349
};
PON_REF(0x0015F349, &ResPlatform3126A8::Flush_0015F349);
extern ResPlatform3126A8* g_resPlatform_003126A8;
PON_REF(0x003126A8, &g_resPlatform_003126A8);
struct ResPlatform32C568 {
    void Flush_00160964();                      // 0x00160964
};
PON_REF(0x00160964, &ResPlatform32C568::Flush_00160964);
extern ResPlatform32C568* g_resPlatform_0032C568;
PON_REF(0x0032C568, &g_resPlatform_0032C568);
// The graphics device (0x003282D8): a hook that is empty in this build.
struct ResGraphicsDevice {
    void Hook_00023ECD();
};
PON_REF(0x00023ECD, &ResGraphicsDevice::Hook_00023ECD);
extern ResGraphicsDevice* g_resDevice_003282D8;
PON_REF(0x003282D8, &g_resDevice_003282D8);
// The object at gamepointers +0x160 (its destructor, 0x000734B9).
struct ResGame160 {
    void Destroy_000734B9();
};
PON_REF(0x000734B9, &ResGame160::Destroy_000734B9);
extern u8 g_resGameFlags_002EED30;
PON_REF(0x002EED30, &g_resGameFlags_002EED30);

// The animation library (gamepointers +0x160, Skeleton.cpp's SkLib): action files by name.
struct ResAnimLibrary {
    void* FindActionFile_0006EFA6(void* set, const char* name);              // 0x0006EFA6
    void AddActionFile_0006EFD0(void* set, const char* name, void* data);    // 0x0006EFD0
    void ReleaseActionFile_0006F0AF(void* set, const char* name);            // 0x0006F0AF
    u32 m_00;
    void* m_set;                 // 0x04
};
PON_REF(0x0006EFA6, &ResAnimLibrary::FindActionFile_0006EFA6);
PON_REF(0x0006EFD0, &ResAnimLibrary::AddActionFile_0006EFD0);
PON_REF(0x0006F0AF, &ResAnimLibrary::ReleaseActionFile_0006F0AF);
// Set when every animation module is loaded up front (SX2Game.cpp's g_allModules).
extern s32 g_allModules_0030B75C;
PON_REF(0x0030B75C, &g_allModules_0030B75C);
u32 File_GetSize_001572E0(const char* name, bool inWad);
PON_REF(0x001572E0, &File_GetSize_001572E0);

// The level table entry for (level, load point) (level code, 0x000C1513): +0x1C
// the animation module's name, +0x24 the bytes the level needs.
u8* Level_GetInfo_000C1513(void* gamePointers, s32 level, s32 loadPoint, s32 a4);
PON_REF(0x000C1513, &Level_GetInfo_000C1513);
// The animation module list (SX2Game.cpp's SX2ModuleList, 0x10 bytes; the object at
// gamepointers +0x160).
struct ResModuleList {
    ResModuleList(const char* name, void* data);   // 0x000733C0
    u8 m_00[0x10];
};
// Reserves the level's share of the heap (SXAlloc.cpp; reads only the first argument).
void SXAlloc_Reserve_0004682F(u32 mapSize, u32 levelSize);
PON_REF(0x0004682F, &SXAlloc_Reserve_0004682F);
extern "C" char* strchr(const char* s, int c);
extern "C" char* strstr(const char* s, const char* find);

// Material libraries (SX3MaterialLibrary code): the platform id (always 2), the
// constructor, two loaders that only return true in this build.
s32 Platform_Id_000D778F();
PON_REF(0x000D778F, &Platform_Id_000D778F);
struct ResMaterialLibrary {
    bool LoadFromData_000A8E30(s32 a1, void* data);         // 0x000A8E30 (returns true)
    bool LoadFromFile_000A8E2B(const char* path);           // 0x000A8E2B (returns true)
};
PON_REF(0x000A8E30, &ResMaterialLibrary::LoadFromData_000A8E30);
PON_REF(0x000A8E2B, &ResMaterialLibrary::LoadFromFile_000A8E2B);
ResMaterialLibrary* SX3MaterialLibrary_Create_000A9277(s32 platform);
PON_REF(0x000A9277, &SX3MaterialLibrary_Create_000A9277);
// The platform manager's material library loader (SG_SX3ResourceManager).
struct ResLibraryLoader {
    void* LoadMaterials_0016B321(const char* path, s32 a2, s32 flags);   // 0x0016B321
};
PON_REF(0x0016B321, &ResLibraryLoader::LoadMaterials_0016B321);
void Particles_SetTextures_001662DA(void* textures);
PON_REF(0x001662DA, &Particles_SetTextures_001662DA);
// Level loading (level code): the geometry and the RIM pack.
void Level_Load_000C43E0(const char* name, s32 a2, bool a3, s32 a4, bool a5, void* geometry, bool a7);
PON_REF(0x000C43E0, &Level_Load_000C43E0);
void Level_LoadRims_000C25AE(void* geometry);
PON_REF(0x000C25AE, &Level_LoadRims_000C25AE);
extern void* g_rimPack;                         // 0x0030F7A0 (rimRunTime.cpp)
PON_REF(0x0030F7A0, &g_rimPack);
// Set once a level load has finished (0x0033EBE0).
extern u8 g_levelLoaded_0033EBE0;
PON_REF(0x0033EBE0, &g_levelLoaded_0033EBE0);
// The Louie UI manager (LouieManager.cpp).
struct ResLouieManager {
    void LoadFileByName_0014592A(const char* name);   // 0x0014592A
};
PON_REF(0x0014592A, &ResLouieManager::LoadFileByName_0014592A);
extern ResLouieManager* g_resLouieManager_002EFB4C;
PON_REF(0x002EFB4C, &g_resLouieManager_002EFB4C);

// The level switch (SX2Game.cpp / Louie): requested level and load point (-1 none),
// the game state, frame hooks.
extern s32 g_nextLevel_002EED4C;
PON_REF(0x002EED4C, &g_nextLevel_002EED4C);
extern s32 g_nextLoadPoint_002EED50;
PON_REF(0x002EED50, &g_nextLoadPoint_002EED50);
extern s32 g_gameState_002EF238;
PON_REF(0x002EF238, &g_gameState_002EF238);
extern void (*g_onLevelSwitch_002EF2E4)();
PON_REF(0x002EF2E4, &g_onLevelSwitch_002EF2E4);
extern void (*g_particlesReset_002EF39C)(s32 a1);
PON_REF(0x002EF39C, &g_particlesReset_002EF39C);
extern u8 g_rim2FBE08_002FBE08;
PON_REF(0x002FBE08, &g_rim2FBE08_002FBE08);
void SX2UnloadLevel_000442BF(s32 keepPlayer);
PON_REF(0x000442BF, &SX2UnloadLevel_000442BF);
void SX2Game_CreateRimExecutors_0004293A();
PON_REF(0x0004293A, &SX2Game_CreateRimExecutors_0004293A);
void SX2Game_ResumeFrame_00043F53(s32 a1, s32 a2);
PON_REF(0x00043F53, &SX2Game_ResumeFrame_00043F53);
void SXAlloc_46A5A();
PON_REF(0x00046A5A, &SXAlloc_46A5A);
// The level table (gamepointers +0x180 count, +0x18C entries of 0xC bytes: load
// point count, ?, load points of 0x34 bytes with the level file name at +0x10).
struct ResLoadPoint {
    u8 m_00[0x10];
    const char* m_file;          // 0x10
    u8 m_14[0x34 - 0x14];
};
PON_SIZE(ResLoadPoint, 0x34);
struct ResLevelEntry {
    s32 m_loadPointCount;        // 0x00
    u32 m_04;
    ResLoadPoint* m_loadPoints;  // 0x08
};
PON_SIZE(ResLevelEntry, 0xC);

// The particle engine's resources (particleMain.cpp).
extern void* g_pfxWad;                          // 0x0030F7D8
PON_REF(0x0030F7D8, &g_pfxWad);
extern void* g_pfxSpaceWarpWad;                 // 0x0030F7DC
PON_REF(0x0030F7DC, &g_pfxSpaceWarpWad);
extern void* g_pfxTextures;                     // 0x0030F7E0
PON_REF(0x0030F7E0, &g_pfxTextures);
void Pfx_UpdateCounts();                        // 0x0012CE67
PON_REF(0x0012CE67, &Pfx_UpdateCounts);

// gameRimExeTrigger.cpp: whether the actor is inside the trigger's volume.
bool Rim_IsActorInTrigger_0012A113(void* actor, void* trigger);
PON_REF(0x0012A113, &Rim_IsActorInTrigger_0012A113);

// AIHeader.cpp.
BOOL AI_GetVoicesOfType(s32 type, s32* voices, s32* count);   // 0x00083242
// DialogMan.cpp's voice files ("common\Dialog\DefaultLines\<voice>_1.bin").
extern const char* const g_resVoiceFiles_002AA188[DIALOG_VOICE_COUNT];
PON_REF(0x002AA188, &g_resVoiceFiles_002AA188);

// Folded SU_LinkList helpers in other files.
template <> SULinkNode<SX3StreamRegion*>* SU_LinkList<SX3StreamRegion*>::AddTailValue(SX3StreamRegion* value, const char* name);
template <> SULinkNode<SX3StreamCluster*>* SU_LinkList<SX3StreamCluster*>::AddTailValue(SX3StreamCluster* value, const char* name);
template <> SULinkNode<SX3MaterialEntry*>* SU_LinkList<SX3MaterialEntry*>::AddTailValue(SX3MaterialEntry* value, const char* name);
template <> SULinkNode<SX3TextureEntry*>* SU_LinkList<SX3TextureEntry*>::AddTailValue(SX3TextureEntry* value, const char* name);
PON_REF(0x000A90BE, &SU_LinkList<SX3StreamRegion*>::AddTailValue);
PON_REF(0x000A90BE, &SU_LinkList<SX3StreamCluster*>::AddTailValue);
PON_REF(0x000A90BE, &SU_LinkList<SX3MaterialEntry*>::AddTailValue);
PON_REF(0x000A90BE, &SU_LinkList<SX3TextureEntry*>::AddTailValue);
template <> SULinkNode<SX3Level*>* SU_LinkList<SX3Level*>::AddTailValue(SX3Level* value, const char* name);
PON_REF(0x000A90BE, &SU_LinkList<SX3Level*>::AddTailValue);
template <> void SU_LinkList<SX3PendingLoad>::Remove(SULinkNode<SX3PendingLoad>* node);
template <> void SU_LinkList<SX3MaterialEntry*>::Remove(SULinkNode<SX3MaterialEntry*>* node);
template <> void SU_LinkList<SX3TextureEntry*>::Remove(SULinkNode<SX3TextureEntry*>* node);
template <> void SU_LinkList<SX3StreamRegion*>::Remove(SULinkNode<SX3StreamRegion*>* node);
template <> void SU_LinkList<SX3StreamCluster*>::Remove(SULinkNode<SX3StreamCluster*>* node);
template <> void SU_LinkList<SX3Level*>::Remove(SULinkNode<SX3Level*>* node);
PON_REF(0x0012BEE9, &SU_LinkList<SX3Level*>::Remove);
template <> void SU_LinkList<SX3ClusterRef>::Remove(SULinkNode<SX3ClusterRef>* node);
// The node-of-element lookup is one folded body for every list (0x0014A9DB, below).
SULinkNode<SX3FileResource>* __thiscall SX3FileList_NodeOf(SU_LinkList<SX3FileResource>* list, SX3FileResource* data);
PON_REF(0x0012BEE9, &SU_LinkList<SX3ClusterRef>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<SX3PendingLoad>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<SX3MaterialEntry*>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<SX3TextureEntry*>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<SX3StreamRegion*>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<SX3StreamCluster*>::Remove);
template <> SULinkNode<SX3StreamRegion*>* SU_LinkList<SX3StreamRegion*>::FindValue(SX3StreamRegion* value, SULinkNode<SX3StreamRegion*>* after);
template <> SULinkNode<SX3StreamCluster*>* SU_LinkList<SX3StreamCluster*>::FindValue(SX3StreamCluster* value, SULinkNode<SX3StreamCluster*>* after);
PON_REF(0x0003DF2D, &SU_LinkList<SX3StreamRegion*>::FindValue);
PON_REF(0x0003DF2D, &SU_LinkList<SX3StreamCluster*>::FindValue);
// Clear() of the pointer lists: the folded body defined below (0x0014A9F7).
template <> void SU_LinkList<SX3StreamRegion*>::Clear();
template <> void SU_LinkList<SX3StreamCluster*>::Clear();
template <> void SU_LinkList<SX3MaterialEntry*>::Clear();
template <> void SU_LinkList<SX3TextureEntry*>::Clear();
PON_REF(0x0014A9F7, &SU_LinkList<SX3StreamRegion*>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<SX3StreamCluster*>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<SX3MaterialEntry*>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<SX3TextureEntry*>::Clear);

// The NoisePilot3 sound engine (CNP3 singleton 0x002EA6D8, created by 0x00022E10).
typedef void (*ResSoundCallback)(s32 event);
struct ResSoundEngine {
    BOOL LoadBank_000CC2C6(const char* path, ResSoundCallback callback, s32 a3, s32 a4, s32* handle);   // 0x000CC2C6
    BOOL UnloadBank_000CC316(s32 handle);                    // 0x000CC316
    BOOL PauseCategory_000CB998(s32 category);               // 0x000CB998
    BOOL ResumeCategory_000CBB4A(s32 category, s32 a2);      // 0x000CBB4A
    BOOL Update_000CEFF0(f32 a1, f32 a2);                    // 0x000CEFF0
};
PON_REF(0x000CC2C6, &ResSoundEngine::LoadBank_000CC2C6);
PON_REF(0x000CC316, &ResSoundEngine::UnloadBank_000CC316);
PON_REF(0x000CB998, &ResSoundEngine::PauseCategory_000CB998);
PON_REF(0x000CBB4A, &ResSoundEngine::ResumeCategory_000CBB4A);
PON_REF(0x000CEFF0, &ResSoundEngine::Update_000CEFF0);
s32 NP3_Create_00022E10();
PON_REF(0x00022E10, &NP3_Create_00022E10);
extern ResSoundEngine* g_resSound_002EA6D8;
PON_REF(0x002EA6D8, &g_resSound_002EA6D8);
// Debug settings (+0x2E0: sound on).
extern u8* g_resDebugSettings_002EF594;
PON_REF(0x002EF594, &g_resDebugSettings_002EF594);
// Game files (SF_File_SXSystem.cpp's neighbourhood).
const char* File_FullPath_00156FFD(const char* name);
PON_REF(0x00156FFD, &File_FullPath_00156FFD);
u8 File_Exists_00157291(const char* name, u8 inWad);
PON_REF(0x00157291, &File_Exists_00157291);
u32* File_Load_001576CD(const char* name, u8 inWad, s32 a3);
PON_REF(0x001576CD, &File_Load_001576CD);
// Frame helpers called while waiting for the disk.
void Pads_StopRumble_0003AC87();
PON_REF(0x0003AC87, &Pads_StopRumble_0003AC87);
void SX2Game_RestorePausedFlag_00042419();
PON_REF(0x00042419, &SX2Game_RestorePausedFlag_00042419);
PON_REF(0x0002CD82, &CSingleton<CDiskManFront>::create);
PON_REF(0x002EB708, &CSingleton<CDiskManFront>::s_instance);
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);

// Hides an object's address from clang so that calls through it stay virtual
// (MSVC did not devirtualize calls on the manager's CChain member).
template <class T>
static inline __attribute__((always_inline)) T* ResOpaque(T* p) {
    __asm__("" : "+r"(p));
    return p;
}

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
template <> BOOL IntChain::append(const int* data, s32* outIndex);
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
// The memory map entry LoadCluster makes up for an animation file read without
// streaming ("common\animation\chicken2_<name>.ach_40": offset 0, its size).
PON_DATA(0x0030FDEC) SX3LevelFile g_localAnimFile;

// ---- SX3StreamData --------------------------------------------------------------------------------

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0014A138) SX3StreamData::SX3StreamData() {
    m_data = NULL;
    m_geometry = NULL;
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

// The out-of-line constructor.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0014A2B7) SX3NP3Resource* __thiscall SX3NP3Resource_Construct(SX3NP3Resource* resource) {
    resource->m_00 = (u32)-1;
    resource->m_04 = 0;
    return resource;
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
                    ((u8*)&trigger->m_state)[1] &= ~0x20;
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
                    ((u8*)&trigger->m_state)[1] &= ~0x20;
                *out++ = trigger;
            }
        }
    }
}

// Sets up the clusters of a stream data file read into m_data (the code
// SX3StreamData_Setup and GetStreamData share); returns the end of the arrays.
static inline __attribute__((always_inline)) u8* SX3StreamData_SetupClusters(SX3StreamData* data) {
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
    return next;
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
    u8* next = SX3StreamData_SetupClusters(data);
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

#ifdef PON_PORT
extern "C" void __stdcall Sleep(DWORD milliseconds);   // XAPI 0x0017C0DD: the port gives the guest lock up
#endif

// Spins until the platform manager grants lock `id`.
// PON_TEST: conv=thiscall args={0|1|0x1FF} ret=ptr poke=0x0030FDE8:0x40100000 stub=0x0016AACE:{0|0|1}
PON_FUNC(0x0014AACF) SX3ResourceLock::SX3ResourceLock(u8 id) {
    m_id = id;
    ResPlatformManager* manager = (ResPlatformManager*)g_resourceManager;
    while (!manager->TryLock_0016AACE(m_id)) {
#ifdef PON_PORT
        // The lock is a flag (0x0033EBEC) the loading screen thread holds while it draws
        // (SG_UpdateLoadingScreen 0x0016AE1E). On the Xbox the scheduler preempts this spin and
        // the holder gets to its Unlock. In the port only the thread holding the guest lock runs
        // guest code, and this spin never gave it up: level switches froze for good when the
        // loading screen thread was in its present (docs/findings/port_levels_b5.md). Wait 1 ms
        // with the guest lock released instead.
        Sleep(1);
#else
#endif
    }
}

// The out-of-line destructor (unwind tables).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|1|0x7F01} poke=0x0030FDE8:0x40100000
PON_FUNC(0x0014AAF6) void __thiscall SX3ResourceLock_Destroy(SX3ResourceLock* lock) {
    lock->~SX3ResourceLock();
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
// PON_FIXTURE act: poke=0x4F000140:{0x40100000|0x40100000|0} poke=0x40100000:{0x40100100|0} poke=0x40100100:0
// PON_FIXTURE act: poke=0x40100008:{0x40200000|0x40200000|0} poke=0x40100108:0x40200000
// PON_FIXTURE act: poke=0x40200038:{2|2|1|0} poke=0x4020003C:0x40210000 poke=0x40210000:0x40300000 poke=0x40210004:0x40300100
// PON_FIXTURE act: poke=0x40300024:{2|2|1|0} poke=0x40300038:0x40310000 poke=0x4030005C:0x40400000
// PON_FIXTURE act: poke=0x40300124:1 poke=0x40300138:0x40310100 poke=0x4030015C:0x40400000
// PON_FIXTURE act: poke=0x40310000:0x61 poke=0x40310020:0x62 poke=0x40310100:0x63
// PON_FIXTURE act: poke=0x4040004C:{2|0|3|3} poke=0x4040009C:0x40500000
// PON_FIXTURE act: poke=0x40500010:0x62 poke=0x40500002:{1|0} poke=0x40500100:0x63 poke=0x405000F2:{1|0}
// PON_FIXTURE act: poke=0x405001F0:0x61 poke=0x405001E2:1
// PON_TEST: conv=thiscall ret=bool use=act seeds=256 poke=0x002EEC64:{0|1|1|1}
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

// ---- list instances (2) -----------------------------------------------------------------------

// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0014B38D) SULinkNode<SX3MaterialEntry>::~SULinkNode() {
}

// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0014B395) SULinkNode<SX3TextureEntry>::~SULinkNode() {
}

// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0014B39D) SULinkNode<SX3ActorEntry>::~SULinkNode() {
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40100000|0}
template <> PON_FUNC(0x0014B3A5) SULinkNode<SX3StreamData>* SU_LinkList<SX3StreamData>::NewNode(SULinkNode<SX3StreamData>* prev,
                                                                                   SULinkNode<SX3StreamData>* next,
                                                                                   const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40100000|0}
template <> PON_FUNC(0x0014B401) SULinkNode<SX3PendingLoad>* SU_LinkList<SX3PendingLoad>::NewNode(SULinkNode<SX3PendingLoad>* prev,
                                                                                     SULinkNode<SX3PendingLoad>* next,
                                                                                     const char* name) {
    return NewNodeBody(prev, next, name);
}

// The element constructor keeps EDX (the node), so it runs for real.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40100000|0} execute=0x0014A1C3
template <> PON_FUNC(0x0014B43F) SULinkNode<SX3FileResource>* SU_LinkList<SX3FileResource>::NewNode(SULinkNode<SX3FileResource>* prev,
                                                                                       SULinkNode<SX3FileResource>* next,
                                                                                       const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0014B47E) SX3ActorEntry::SX3ActorEntry() : m_hash(0), m_kind(0), m_flags(0) {
    m_actor = NULL;
    m_10 = NULL;
    m_9C = 0;
    m_A0 = 0;
    m_18 = 0;
    m_A4 = 0;
    m_98 = NULL;
    m_14 = 0;
    m_AC = 0;
    m_B0 = NULL;
}

// ---- the manager (3) ------------------------------------------------------------------------

// A material library by name hash, of this manager's heap: in a "streamfast"
// list (flags 0x20 / 0x40; a one-shot entry, kind 1, leaves it and *node gets its
// main list node), else in the main list with any of `flags` set.
// "mats": main list nodes 0x40100000/+0x100 (hash +8, kind +0xC, heap +0xD, flags +0xE),
// fast lists 0x40200000 / 0x40210000 pointing to the elements.
// PON_FIXTURE mats: poke=0x4F000188:0x40100000 poke=0x40100000:0x40100100 poke=0x40100100:0
// PON_FIXTURE mats: poke=0x40100008:0x11 poke=0x4010000C:{0x00010101|0x00020100|0x00010100} poke=0x40100108:0x22 poke=0x4010010C:{0x00040101|0x00010001}
// PON_FIXTURE mats: poke=0x4F0001C8:{0x40200000|0} poke=0x40200000:0x40200100 poke=0x40200100:0 poke=0x40200008:0x40100008 poke=0x40200108:0x40100108
// PON_FIXTURE mats: poke=0x4F0001D8:{0x40210000|0} poke=0x40210000:0 poke=0x40210008:0x40100108
// PON_TEST: conv=thiscall args={0x11|0x22|0x33},{0|0x40300000},{0x20|0x40|1|2|4|0x10001} ret=ptr use=mats seeds=192
// PON_TEST: poke=0x4F00012C:{1|0x101}
PON_FUNC(0x0014B4CD) SX3MaterialEntry* SX3ResourceManager::FindMaterial(u32 hash, SULinkNode<SX3MaterialEntry>** nodeOut, u32 flags) {
    SU_LinkList<SX3MaterialEntry*>* list;
    if (flags & 0x20)
        list = &m_fastMaterials20;
    else if (flags & 0x40)
        list = &m_fastMaterials40;
    else {
        for (SULinkNode<SX3MaterialEntry>* node = m_materials.m_head; node != NULL; node = node->m_next) {
            SX3MaterialEntry* entry = &node->m_data;
            if (entry->m_hash == hash && entry->m_heap == (u8)m_heap && (u16)(entry->m_flags & flags) != 0) {
                if (nodeOut != NULL)
                    *nodeOut = node;
                return entry;
            }
        }
        return NULL;
    }
    for (SULinkNode<SX3MaterialEntry*>* node = list->m_head; node != NULL; node = node->m_next) {
        SX3MaterialEntry* entry = node->m_data;
        if (entry->m_hash == hash && entry->m_heap == (u8)m_heap) {
            if (nodeOut != NULL) {
                if (entry->m_kind == 1)
                    list->Remove(node);
                *nodeOut = (SULinkNode<SX3MaterialEntry>*)((u8*)entry - 8);
            }
            return entry;
        }
    }
    return NULL;
}

// The same for texture libraries (the main list search ignores the flags).
// PON_FIXTURE texs: poke=0x4F000198:0x40100000 poke=0x40100000:0x40100100 poke=0x40100100:0
// PON_FIXTURE texs: poke=0x40100008:0x11 poke=0x4010000C:{0x00010101|0x00020100} poke=0x40100108:0x22 poke=0x4010010C:{0x00040101|0x00010001}
// PON_FIXTURE texs: poke=0x4F0001E8:{0x40200000|0} poke=0x40200000:0x40200100 poke=0x40200100:0 poke=0x40200008:0x40100008 poke=0x40200108:0x40100108
// PON_FIXTURE texs: poke=0x4F0001F8:{0x40210000|0} poke=0x40210000:0 poke=0x40210008:0x40100108
// PON_TEST: conv=thiscall args={0x11|0x22|0x33},{0|0x40300000},{0x20|0x40|1|0} ret=ptr use=texs seeds=192
// PON_TEST: poke=0x4F00012C:{1|0x101}
PON_FUNC(0x0014B59D) SX3TextureEntry* SX3ResourceManager::FindTexture(u32 hash, SULinkNode<SX3TextureEntry>** nodeOut, u32 flags) {
    SU_LinkList<SX3TextureEntry*>* list;
    if (flags & 0x20)
        list = &m_fastTextures20;
    else if (flags & 0x40)
        list = &m_fastTextures40;
    else {
        for (SULinkNode<SX3TextureEntry>* node = m_textures.m_head; node != NULL; node = node->m_next) {
            SX3TextureEntry* entry = &node->m_data;
            if (entry->m_hash == hash && entry->m_heap == (u8)m_heap) {
                if (nodeOut != NULL)
                    *nodeOut = node;
                return entry;
            }
        }
        return NULL;
    }
    for (SULinkNode<SX3TextureEntry*>* node = list->m_head; node != NULL; node = node->m_next) {
        SX3TextureEntry* entry = node->m_data;
        if (entry->m_hash == hash && entry->m_heap == (u8)m_heap) {
            if (nodeOut != NULL) {
                if (entry->m_kind == 1)
                    list->Remove(node);
                *nodeOut = (SULinkNode<SX3TextureEntry>*)((u8*)entry - 8);
            }
            return entry;
        }
    }
    return NULL;
}

// Activates a region (unless flag 2) and loads its clusters.
// PON_TEST: conv=thiscall args=ptr,0x40100000,ptr ret=void poke=0x40100020:{0|2|6|0x15} poke=0x40100038:{0|1|3}
// PON_TEST: poke=0x4010003C:0x40200000 poke=0x4F000100:0x002AB728
PON_FUNC(0x0014B658) void SX3ResourceManager::LoadRegion(SX3StreamData* data, SX3StreamRegion* region, void* geometry) {
    region->m_flags &= ~4;
    u32 flags = region->m_flags;
    if (!(flags & 2)) {
        region->m_flags = flags | 0x10;
        m_activeRegions.AddTailValue(region, "activeregion");
    }
    RimTrace("LoadRegion: %s, time %d\n", region, g_np3Ticker_0030ACE4.getTime());
    for (u32 i = 0; i < region->m_clusterCount; i++)
        LoadCluster(data, region->m_clusters[i], geometry);
}

// The result of the pending load with this hash (the entry is removed), or NULL.
// PON_TEST: conv=thiscall args={0x11|0x22|0x33} ret=ptr poke=0x4F000160:{0x40100000|0} poke=0x40100000:0x40100100
// PON_TEST: poke=0x40100100:0 poke=0x40100008:0x11 poke=0x40100010:0x111 poke=0x40100108:0x22 poke=0x40100110:0x222
PON_FUNC(0x0014B6C1) void* SX3ResourceManager::TakePendingLoad(u32 hash) {
    for (SULinkNode<SX3PendingLoad>* node = m_pendingLoads.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_hash == hash) {
            void* result = node->m_data.m_result;
            m_pendingLoads.Remove(node);
            return result;
        }
    }
    return NULL;
}

// The same by the second key.
// PON_TEST: conv=thiscall args={0x11|0x22|0x33} ret=ptr poke=0x4F000160:{0x40100000|0} poke=0x40100000:0x40100100
// PON_TEST: poke=0x40100100:0 poke=0x4010000C:0x11 poke=0x40100010:0x111 poke=0x4010010C:0x22 poke=0x40100110:0x222
PON_FUNC(0x0014B6EF) void* SX3ResourceManager::TakePendingLoadBy04(u32 key) {
    for (SULinkNode<SX3PendingLoad>* node = m_pendingLoads.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_04 == key) {
            void* result = node->m_data.m_result;
            m_pendingLoads.Remove(node);
            return result;
        }
    }
    return NULL;
}

// Disk callback of a voice's default dialog lines (user data: voice << 16 | size):
// hands the buffer to the dialog manager, forgets the voice, frees the buffer.
// PON_TEST: args={0x40|0x80},ptr,{0x00030040|0x00050080} ret=void poke=0x0030FDE8:0x40200000
// PON_TEST: stub=0x0014932A:{0|1} stub=0x0014B2B4:{1} out=0x0014B2B4:1:{-1|2} poke=0x002EFB0C:0x7C100000
PON_FUNC(0x0014B71D) void SX3ResourceManager_DialogLinesLoaded(u32 bytesRead, u8* buffer, u32 user) {
    s32 index = -1;
    u32 size = (u16)user;
    s32 voice = user >> 16;
    if (bytesRead != size)
        RimTrace("RESMAN: Only read %u of %u bytes for default dialog, VoiceID %u!", bytesRead, size, voice);
    else if (!CDialogMan::GetInstance()->loadLines(voice, buffer, size))
        RimTrace("RESMAN: Failed to load default dialog lines for VoiceID %u!\n", voice);
    g_loadingVoices.findIndex(&voice, &index, 1, -1);
    if (index != -1)
        g_loadingVoices.remove(index, NULL);
    g_pfnFree(buffer);
    g_resourceManager->m_pendingRequests--;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x0014B3A5:{0x40100000|0x40200000}
template <> PON_FUNC(0x0014B7B0) SX3StreamData* SU_LinkList<SX3StreamData>::AddTail(const char* name) {
    return AddTailBody(name);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x0014B401:{0x40100000|0x40200000}
template <> PON_FUNC(0x0014B7D8) SX3PendingLoad* SU_LinkList<SX3PendingLoad>::AddTail(const char* name) {
    return AddTailBody(name);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x0014B43F:{0x40100000|0x40200000}
template <> PON_FUNC(0x0014B800) SX3FileResource* SU_LinkList<SX3FileResource>::AddTail(const char* name) {
    return AddTailBody(name);
}

// "nodes": three nodes 0x40100000 -> +0x100 -> +0x200.
// PON_FIXTURE nodes: poke=0x4F000100:{0x40100000|0} poke=0x40100000:0x40100100 poke=0x40100100:0x40100200 poke=0x40100200:0
// PON_FIXTURE nodes: poke=0x4F000108:3
// PON_TEST: conv=thiscall ret=void use=nodes
template <> PON_FUNC(0x0014BA41) void SU_LinkList<SX3StreamData>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall args={0x40100000|0} ret=void
template <> PON_FUNC(0x0014BA71) void SU_LinkList<SX3StreamData>::DeleteNode(SULinkNode<SX3StreamData>* node) {
    delete node;
    m_count--;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40100000|0}
template <> PON_FUNC(0x0014BA93) SULinkNode<SX3MaterialEntry>* SU_LinkList<SX3MaterialEntry>::NewNode(SULinkNode<SX3MaterialEntry>* prev,
                                                                                         SULinkNode<SX3MaterialEntry>* next,
                                                                                         const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: conv=thiscall args={0x40100000|0} ret=void
template <> PON_FUNC(0x0014BAD5) void SU_LinkList<SX3MaterialEntry>::DeleteNode(SULinkNode<SX3MaterialEntry>* node) {
    delete node;
    m_count--;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40100000|0}
template <> PON_FUNC(0x0014BAF7) SULinkNode<SX3TextureEntry>* SU_LinkList<SX3TextureEntry>::NewNode(SULinkNode<SX3TextureEntry>* prev,
                                                                                       SULinkNode<SX3TextureEntry>* next,
                                                                                       const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: conv=thiscall args={0x40100000|0} ret=void
template <> PON_FUNC(0x0014BB3F) void SU_LinkList<SX3TextureEntry>::DeleteNode(SULinkNode<SX3TextureEntry>* node) {
    delete node;
    m_count--;
}

// PON_TEST: conv=thiscall args={0x40100000|0} ret=void
template <> PON_FUNC(0x0014BB61) void SU_LinkList<SX3ActorEntry>::DeleteNode(SULinkNode<SX3ActorEntry>* node) {
    delete node;
    m_count--;
}

// PON_TEST: conv=thiscall ret=void use=nodes
template <> PON_FUNC(0x0014BB83) void SU_LinkList<SX3FileResource>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall args={0x40100000|0} ret=void
template <> PON_FUNC(0x0014BBB3) void SU_LinkList<SX3FileResource>::DeleteNode(SULinkNode<SX3FileResource>* node) {
    delete node;
    m_count--;
}

// ---- SX3Level ---------------------------------------------------------------------------------

// Frees what a level owns: the file table, +0x5C, the particle resources, the
// stream data's memory map; closes its disk file.
// PON_TEST: conv=thiscall ret=void poke=0x4F000158:{0|0x40100000} poke=0x4F00015C:{0x40200000|0}
// PON_TEST: poke=0x4F000170:{0|0x40300000} poke=0x40300000:{0x40400000|0} poke=0x40400000:0x0027EAF4
// PON_TEST: poke=0x4F000168:0x40500000 poke=0x405000FC:{0|0x40600000} poke=0x4F000174:{-1|7}
// PON_TEST: poke=0x002EFB0C:0x7C100000 poke=0x002EB708:0x40700000
PON_FUNC(0x0014BC17) void SX3Level::Release() {
    if (m_files != NULL) {
        g_pfnFree(m_files);
        m_files = NULL;
    }
    if (m_path != NULL) {
        g_pfnFree(m_path);
        m_path = NULL;
    }
    if (m_particles != NULL) {
        if (m_particles->m_textures != NULL)
            delete m_particles->m_textures;
        operator delete(m_particles);
        m_particles = NULL;
    }
    if (m_streamData->m_memoryMap != NULL)
        g_pfnFree(m_streamData->m_memoryMap);
    if (m_diskFile != -1)
        CDiskManFront::getInstance()->closeFile(m_diskFile);
}

// The stream data of a level file (by name without extension): from the list,
// else loaded from "<name>.hdr_5" and set up, its region triggers resolved
// against `geometry` (no message for a missing file: NULL).
// PON_TEST: conv=thiscall args=str:levels\a.lvl|levels\b|x.y,0x40400000 ret=ptr seeds=96 execute=0x001FA1D0,0x001FA1E0
// PON_TEST: poke=0x4F000114:{0|0x40100000} poke=0x40100000:{0|0x40100200} poke=0x40100200:0
// PON_TEST: poke=0x40100008:0x6576656C poke=0x4010000C:0x625C736C poke=0x40100010:0
// PON_TEST: stub=0x001FC68A:{1|0|1} stub=0x00157291:{0|1|1} stub=0x0014B7B0:{0x40500000}
// PON_TEST: stub=0x001576CD:{0x40600000} poke=0x40600000:{1|0|2} poke=0x40600004:{2|1|0}
// PON_TEST: poke=0x4060002C:{1|0} poke=0x4060002E:{0|1} poke=0x40600030:{2|0} poke=0x40600032:{0|1} poke=0x40600034:{1|0}
// PON_TEST: poke=0x40600036:{0|2} poke=0x40600038:{2|1} poke=0x4060003A:{0|1} poke=0x4060003C:{1|0} poke=0x4060003E:{2|0}
// PON_TEST: poke=0x406000A0:0 poke=0x406000A4:0 poke=0x406000A8:0 poke=0x406000AC:0 poke=0x406000B0:0
// PON_TEST: poke=0x40600114:0 poke=0x40600118:0 poke=0x4060011C:0 poke=0x40600120:0 poke=0x40600124:0
// PON_TEST: poke=0x40600188:{2|0|1} poke=0x4060018A:{1|0|2} poke=0x4060019C:{2|0|1}
// PON_TEST: poke=0x406001DC:{0|1} poke=0x406001DE:{1|0} poke=0x406001F0:{0|1}
// PON_TEST: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x40700000|0x40710000|0x40720000|0x40730000}
// PON_TEST: stub=0x0014A25F:{0x40800000|0|0x40800100}
PON_FUNC(0x0014BC92) SX3StreamData* SX3ResourceManager::GetStreamData(const char* name, void* geometry) {
    char path[0x100];
    char suffix[0x10];
    strcpy(path, name);
    char* dot = strrchr(path, '.');
    if (dot != NULL)
        *dot = 0;
    for (SULinkNode<SX3StreamData>* node = m_streamData.m_head; node != NULL;) {
        SX3StreamData* data = &node->m_data;
        node = node->m_next;
        if (_stricmp(data->m_name, path) == 0)
            return data;
    }
    sprintf(suffix, ".hdr_%d", 5);
    strcat(path, suffix);
    if (!File_Exists_00157291(path, 1))
        return NULL;
    SX3StreamData* data = m_streamData.AddTail("StreamDataList");
    data->m_data = File_Load_001576CD(path, 1, 0);
    u8* next = SX3StreamData_SetupClusters(data);
    u32 regions = data->m_regionCount;
    data->m_regions = (SX3StreamRegion*)next;
    SX3StreamRegion* region = data->m_regions;
    next += regions * sizeof(SX3StreamRegion);
    for (u32 i = 0; i < data->m_regionCount; i++, region++) {
        if (region->m_loadTriggerCount != 0) {
            region->m_loadHandles = (u32*)next;
            next += region->m_loadTriggerCount * 4;
            void** out = (void**)g_pfnAlloc(region->m_loadTriggerCount * 4, "sx3streamdata");
            region->m_loadTriggers = out;
            u32* handles = region->m_loadHandles;
            for (s32 j = 0; j < region->m_loadTriggerCount; j++) {
                u32 handle = *handles++;
                ResZoneTrigger* trigger = SX3Zones_FindTrigger(handle, (ResLevelGeometry*)geometry, NULL);
                if (trigger == NULL)
                    RimTrace("RESOURCE ERROR, unable to find load trigger with handle %x\n", handle);
                *out++ = trigger;
            }
        }
        if (region->m_unloadTriggerCount != 0) {
            region->m_unloadHandles = (u32*)next;
            next += region->m_unloadTriggerCount * 4;
            void** out = (void**)g_pfnAlloc(region->m_unloadTriggerCount * 4, "sx3streamdata");
            region->m_unloadTriggers = out;
            u32* handles = region->m_unloadHandles;
            for (s32 j = 0; j < region->m_unloadTriggerCount; j++) {
                u32 handle = *handles++;
                ResZoneTrigger* trigger = SX3Zones_FindTrigger(handle, (ResLevelGeometry*)geometry, NULL);
                if (trigger == NULL)
                    RimTrace("RESOURCE ERROR, unable to find unload trigger with handle %x\n", handle);
                *out++ = trigger;
            }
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
    if (dot != NULL)
        *dot = 0;
    strcpy(data->m_name, path);
    return data;
}

// Registers a streamed file (slot 1's twin for the file list).
// PON_TEST: conv=thiscall args=int ret=ptr stub=0x0014B800:{0x40100000} poke=0x4F00012C:{1|0x205}
// PON_TEST: poke=0x40100004:{0|0xFFFFFFFF}
PON_FUNC(0x0014BFEE) SX3FileResource* SX3ResourceManager::AddFile(u32 hash) {
    SX3FileResource* file = m_files.AddTail("StreamMaterials");
    file->m_hash = hash;
    u8 heap = (u8)m_heap;
    *(u8*)&file->m_flags |= 2;
    file->m_heap = heap;
    file->m_kind = 1;
    return file;
}

// Requests the cluster's sound banks ("Sound/<name>.WAD"; once, flag 0x20) and
// adds them to the NP3 resource chain.
// PON_TEST: conv=thiscall args=ptr,0x40100000,ptr ret=bool poke=0x4F00013D:{0|1|1|1} poke=0x40100020:{0|0x20|1}
// PON_TEST: poke=0x4010002E:{0|1|3} poke=0x4010003C:0x40200000 poke=0x002EF594:0x40300000 poke=0x403002E0:{0|1|1}
// PON_TEST: poke=0x4F000208:0x0027F00C stub=0x000CC2C6:{0|1|1} out=0x000CC2C6:4:{5|6} stub=0x000F18C8:{0|1|1}
// PON_TEST: seeds=96
PON_FUNC(0x0014C019) bool SX3ResourceManager::LoadClusterSound(void* level, SX3StreamCluster* cluster, void* owner) {
    if (!m_soundEnabled || (cluster->m_flags & 0x20))
        return false;
    s32 handle = -1;
    SX3NP3Resource resource;
    cluster->m_flags |= 0x20;
    char path[0x60] = "";
    NP3_Create_00022E10();
    if (*(s32*)(g_resDebugSettings_002EF594 + 0x2E0) != 0) {
        ResSoundEngine* engine = g_resSound_002EA6D8;
        for (u16 i = 0; i < cluster->m_soundCount; i++) {
            sprintf(path, "Sound/%s.WAD", cluster->m_sounds + i * 0x40);
            if (!engine->LoadBank_000CC2C6(File_FullPath_00156FFD(path), (ResSoundCallback)SX3ResourceManager_SoundLoaded, 0, 0,
                                           &handle)) {
                RimTrace("SX3ResourceManager::LoadClusterSound():  Failed to request load of WAD %s!\n", path);
            } else {
                m_pendingRequests++;
                resource.m_00 = handle;
                resource.m_04 = (u32)cluster;
                if (!ResOpaque(&m_sounds)->append(&resource, NULL))
                    RimTrace("SX3ResourceManager::LoadClusterSound():  Failed to add NP3 resource for WAD %s!\n", path);
            }
        }
    }
    return true;
}

// Releases the cluster's sound banks (flag 0x20): every NP3 resource of the
// cluster is unloaded and removed from the chain.
// "snd": the chain at +0x108 with the instance vftable (slots 3 get, 8 remove).
// PON_TEST: conv=thiscall args=0x40100000 ret=void poke=0x40100020:{0|0x20|0x21} poke=0x4F000208:0x0027F00C
// PON_TEST: stub=0x00013833:{-1|0|1} stub=0x0001BB88:{1|-1|2|-1} stub=0x00014878:{0x40200000|0x40200100|0x40200200}
// PON_TEST: poke=0x40200004:0x40100000 poke=0x40200104:{0x40100000|7} poke=0x40200204:0x40100000 seeds=96
PON_FUNC(0x0014C121) void SX3ResourceManager::UnLoadClusterSound(SX3StreamCluster* cluster) {
    if (!(cluster->m_flags & 0x20))
        return;
    cluster->m_flags &= ~0x20;
    NP3_Create_00022E10();
    ResSoundEngine* engine = g_resSound_002EA6D8;
    s32 index = m_sounds.getFirst();
    while (index != -1) {
        SX3NP3Resource* resource = (*ResOpaque(&m_sounds))[index];
        s32 next = m_sounds.getNext(index);
        if (resource->m_04 == (u32)cluster) {
            engine->UnloadBank_000CC316(resource->m_00);
            ResOpaque(&m_sounds)->remove(index, NULL);
        }
        index = next;
    }
}

// Blocks until every outstanding request is done: pauses the game (unless it is)
// and the sound categories, keeps the sound engine and the disk manager running.
// PON_TEST: conv=thiscall ret=void poke=0x4F000128:{0|1} poke=0x002EEC54:0x40100000 poke=0x40100000:{0|0x2000}
// PON_TEST: out=0x0002BEFB:*0x4F000128:0 poke=0x002EB6A4:0x40200000 poke=0x002EB708:0x40300000
PON_FUNC(0x0014C1A3) void SX3ResourceManager::WaitForRequests() {
    if (*(volatile s32*)&m_pendingRequests == 0)
        return;
    u32 flags = g_resGamePointers_002EEC54->m_flags;
    u8 paused = (flags >> 13) & 1;
    if (!paused)
        g_resGamePointers_002EEC54->m_flags = flags | 0x2000;
    NP3_Create_00022E10();
    ResSoundEngine* engine = g_resSound_002EA6D8;
    engine->PauseCategory_000CB998(0);
    engine->PauseCategory_000CB998(4);
    engine->PauseCategory_000CB998(1);
    engine->PauseCategory_000CB998(5);
    engine->PauseCategory_000CB998(6);
    engine->PauseCategory_000CB998(3);
    engine->PauseCategory_000CB998(2);
    Pads_StopRumble_0003AC87();
    while (*(volatile s32*)&m_pendingRequests != 0) {
        NP3_Create_00022E10();
        g_resSound_002EA6D8->Update_000CEFF0(1.0f, 1.0f);
        CDiskManFront::getInstance()->update(1);
        CSleeper::getInstance()->sleep(0x411A);
    }
    if (!paused)
        SX2Game_RestorePausedFlag_00042419();
    engine->ResumeCategory_000CBB4A(0, 0);
    engine->ResumeCategory_000CBB4A(4, 0);
    engine->ResumeCategory_000CBB4A(1, 0);
    engine->ResumeCategory_000CBB4A(5, 0);
    engine->ResumeCategory_000CBB4A(6, 0);
    engine->ResumeCategory_000CBB4A(3, 0);
    engine->ResumeCategory_000CBB4A(2, 0);
}

// Requests a read of `size` bytes at `offset` of a file: of the level's disk file
// (batch read) while streaming, else of the named file.
// PON_TEST: conv=thiscall args=ptr,{0|0x40100000},int,ptr,int,ptr,ptr,int ret=bool poke=0x002EEC64:{0|1|1}
// PON_TEST: poke=0x40100074:7 poke=0x40100078:0x1000 poke=0x002EB708:0x40200000 stub=0x000F5365:{0|1} stub=0x000F5044:{0|1}
// PON_TEST: poke=0x4F000130:{8|0x108} poke=0x4F000134:{0|0x101}
PON_FUNC(0x0014C2CD) bool SX3ResourceManager::RequestRead(const char* path, SX3Level* level, u32 offset, void* buffer, u32 size,
                                                          void* callback, void* context, u32 userData) {
    if (g_streaming_002EEC64 != 0 && level != NULL)
        return CDiskManFront::getInstance()->requestReadBatch(m_diskPriority, level->m_diskFile, level->m_diskOffset + offset, 0,
                                                              buffer, size, m_34, (CDiskManRequest::Callback)callback, context,
                                                              userData, NULL) != 0;
    return CDiskManFront::getInstance()->requestRead(m_diskPriority, path, offset, 0, buffer, size, m_34,
                                                     (CDiskManRequest::Callback)callback, context, userData, NULL, 1, 1) != 0;
}

// ---- list instances (3) -----------------------------------------------------------------------

// PON_TEST: conv=thiscall args={0x40100000|0x40100100|0x40100200} ret=void use=nodes
// PON_TEST: poke=0x4F000104:0x40100200 poke=0x40100004:0 poke=0x40100104:0x40100000 poke=0x40100204:0x40100100
template <> PON_FUNC(0x0014C3A6) void SU_LinkList<SX3StreamData>::Remove(SULinkNode<SX3StreamData>* node) {
    RemoveBody(node);
}

// PON_TEST: conv=thiscall ret=void use=nodes
template <> PON_FUNC(0x0014C3DB) void SU_LinkList<SX3MaterialEntry>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall args={0x40100000|0x40100100|0x40100200} ret=void use=nodes
// PON_TEST: poke=0x4F000104:0x40100200 poke=0x40100004:0 poke=0x40100104:0x40100000 poke=0x40100204:0x40100100
template <> PON_FUNC(0x0014C40B) void SU_LinkList<SX3MaterialEntry>::Remove(SULinkNode<SX3MaterialEntry>* node) {
    RemoveBody(node);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x0014BA93:{0x40100000|0x40200000}
template <> PON_FUNC(0x0014C440) SX3MaterialEntry* SU_LinkList<SX3MaterialEntry>::AddTail(const char* name) {
    return AddTailBody(name);
}

// PON_TEST: conv=thiscall ret=void use=nodes
template <> PON_FUNC(0x0014C468) void SU_LinkList<SX3TextureEntry>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall args={0x40100000|0x40100100|0x40100200} ret=void use=nodes
// PON_TEST: poke=0x4F000104:0x40100200 poke=0x40100004:0 poke=0x40100104:0x40100000 poke=0x40100204:0x40100100
template <> PON_FUNC(0x0014C498) void SU_LinkList<SX3TextureEntry>::Remove(SULinkNode<SX3TextureEntry>* node) {
    RemoveBody(node);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x0014BAF7:{0x40100000|0x40200000}
template <> PON_FUNC(0x0014C4CD) SX3TextureEntry* SU_LinkList<SX3TextureEntry>::AddTail(const char* name) {
    return AddTailBody(name);
}

// PON_TEST: conv=thiscall ret=void use=nodes
template <> PON_FUNC(0x0014C4F5) void SU_LinkList<SX3ActorEntry>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall args={0x40100000|0x40100100|0x40100200} ret=void use=nodes
// PON_TEST: poke=0x4F000104:0x40100200 poke=0x40100004:0 poke=0x40100104:0x40100000 poke=0x40100204:0x40100100
template <> PON_FUNC(0x0014C525) void SU_LinkList<SX3ActorEntry>::Remove(SULinkNode<SX3ActorEntry>* node) {
    RemoveBody(node);
}

// PON_TEST: conv=thiscall args={0x40100000|0x40100100|0x40100200} ret=void use=nodes
// PON_TEST: poke=0x4F000104:0x40100200 poke=0x40100004:0 poke=0x40100104:0x40100000 poke=0x40100204:0x40100100
template <> PON_FUNC(0x0014C55A) void SU_LinkList<SX3FileResource>::Remove(SULinkNode<SX3FileResource>* node) {
    RemoveBody(node);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40100000|0}
template <> PON_FUNC(0x0014C657) SULinkNode<SX3ActorEntry>* SU_LinkList<SX3ActorEntry>::NewNode(SULinkNode<SX3ActorEntry>* prev,
                                                                                   SULinkNode<SX3ActorEntry>* next,
                                                                                   const char* name) {
    return NewNodeBody(prev, next, name);
}

// The out-of-line list destructors (jumps to Clear).
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0014C6EC) SU_LinkList<SX3StreamData>::~SU_LinkList() {
    Clear();
}

// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0014C6F1) SU_LinkList<SX3MaterialEntry>::~SU_LinkList() {
    Clear();
}

// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0014C6F6) SU_LinkList<SX3TextureEntry>::~SU_LinkList() {
    Clear();
}

// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0014C6FB) SU_LinkList<SX3ActorEntry>::~SU_LinkList() {
    Clear();
}

// Only an EH unwind funclet calls it (m_files, +0xB8, when the constructor
// unwinds: 0x00215F30), so Ghidra never made it a function.
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0014C700) SU_LinkList<SX3FileResource>::~SU_LinkList() {
    Clear();
}

// std::deque<T>::_Tidy(): pops every element, frees the blocks and the map.
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x40100000} poke=0x4F000108:{0|1|3} poke=0x4F000110:{0|2|5}
// PON_TEST: poke=0x40100000:{0|0x40200000} poke=0x40100004:0x40200100 poke=0x40100008:{0x40200200|0}
PON_FUNC(0x0014C356) void ResDeque::_Tidy() {
    while (m_size != 0) {
        if (m_size != 0 && --m_size == 0)
            m_offset = 0;
    }
    for (u32 count = m_mapSize; count > 0;) {
        count--;
        if (m_map[count] != NULL)
            operator delete(m_map[count]);
    }
    if (m_map != NULL)
        operator delete(m_map);
    m_mapSize = 0;
    m_map = NULL;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F0001AC:{0|0x40300000} stub=0x0014C657:{0x40100000|0x40200000}
template <> PON_FUNC(0x0014DED9) SX3ActorEntry* SU_LinkList<SX3ActorEntry>::AddTail(const char* name) {
    return AddTailBody(name);
}

// PON_TEST: conv=thiscall ret=ptr stub=0x0001C138:this
PON_FUNC(0x0014DF7B) SX3ResourceManager::SX3ResourceManager() {
    m_busy = 0;
    m_3A = 0;
    m_reloading = 0;
    m_3C = 0;
    m_soundEnabled = 0;
    m_streamedMaterialCount = 0;
    m_level = NULL;
    m_38 = 1;
    m_heap = 1;
    m_diskPriority = 8;
    m_34 = 0;
    m_sounds.setup(0x40, 0, NULL, NULL);
    m_pendingRequests = 0;
    m_13C = 0;
}

// Slot 1: registers an actor.
// PON_TEST: conv=thiscall args=int ret=ptr stub=0x0014DED9:{0x40100000} poke=0x4F00012C:{1|0x205}
// PON_TEST: poke=0x40100004:{0|0xFFFFFFFF}
PON_FUNC(0x0014E72A) SX3ActorEntry* SX3ResourceManager::AddActor(u32 hash) {
    SX3ActorEntry* actor = m_actors.AddTail("StreamMaterials");
    actor->m_hash = hash;
    u8 heap = (u8)m_heap;
    *(u8*)&actor->m_flags |= 2;
    actor->m_heap = heap;
    actor->m_kind = 1;
    return actor;
}

// Flushes the platform manager's queue (when empty) and two platform objects
// under the manager's lock.
// PON_TEST: ret=void poke=0x0030FDE8:0x40100000 poke=0x40100250:{0|1} stub=0x0016AACE:{1}
PON_FUNC(0x0014E755) void SX3ResourceManager_FlushPlatform() {
    suCriticalSection lock(&((ResPlatformManager*)g_resourceManager)->m_lock);
    if (((ResPlatformManager*)g_resourceManager)->m_queue.m_size == 0)
        ((ResPlatformManager*)g_resourceManager)->m_queue._Tidy();
    g_resPlatform_003126A8->Flush_0015F349();
    SX3ResourceLock resourceLock(1);
    g_resPlatform_0032C568->Flush_00160964();
}

// Unloads the level's resources (when the next level is another one, the loaded
// level, its stream data, actors and libraries are kept: "reloading").
// "rst": levels list 0x40100000/+0x100 holding levels 0x40200000/0x40210000, stream data
// nodes 0x40300000/+0x200, actor nodes 0x40400000/+0x100.
// PON_FIXTURE rst: poke=0x4F000104:{0x40100000|0} poke=0x40100000:{0x40100100|0} poke=0x40100100:0
// PON_FIXTURE rst: poke=0x40100008:0x40200000 poke=0x40100108:0x40210000 poke=0x4020006C:{0|4} poke=0x4021006C:{4|0}
// PON_FIXTURE rst: poke=0x4F000114:{0x40300000|0} poke=0x40300000:{0x40300200|0} poke=0x40300200:0
// PON_FIXTURE rst: poke=0x4030011C:{0|1} poke=0x4030031C:{1|0}
// PON_FIXTURE rst: poke=0x4F0001A8:{0x40400000|0} poke=0x40400000:{0x40400100|0} poke=0x40400100:0
// PON_TEST: conv=thiscall ret=void use=rst seeds=128 poke=0x4F000100:0x002AB728 poke=0x4F000174:{0|0x40500000|0x40600000}
// PON_TEST: poke=0x4F000170:{0|0x40500000|0x40700000} poke=0x002EED30:{0|2} poke=0x002EEC64:{0|1}
// PON_TEST: poke=0x002EEC54:0x40800000 poke=0x40800160:{0|0x40900000}
PON_FUNC(0x0014E7DD) void SX3ResourceManager::Reset() {
    SX3ResourceManager_FlushPlatform();
    m_reloading = 0;
    if (m_74 != 0 && m_level != NULL && (SX3Level*)m_74 != m_level && !(g_resGameFlags_002EED30 & 2))
        m_reloading = 1;
    if (g_streaming_002EEC64 != 0) {
        for (SULinkNode<SX3Level*>* node = m_levels.m_head; node != NULL;) {
            SULinkNode<SX3Level*>* current = node;
            SX3Level* level = node->m_data;
            node = node->m_next;
            if (!m_reloading || !(level->m_6C & 4)) {
                level->Release();
                g_pfnFree(level);
                m_levels.Remove(current);
            }
        }
    }
    for (SULinkNode<SX3StreamData>* node = m_streamData.m_head; node != NULL;) {
        SULinkNode<SX3StreamData>* current = node;
        SX3StreamData* data = &node->m_data;
        node = node->m_next;
        if (!m_reloading || data->m_geometry != NULL) {
            UnloadAllClusters(data);
            m_streamData.Remove(current);
        }
    }
    if (!m_reloading) {
        for (SULinkNode<SX3ActorEntry>* node = m_actors.m_head; node != NULL;) {
            SX3ActorEntry* actor = &node->m_data;
            node = node->m_next;
            ReleaseActorEntry(actor);
        }
        m_actors.Clear();
    }
    ReleaseStreamedMaterials();
    if (g_streaming_002EEC64 != 0) {
        ResGame160* object = (ResGame160*)g_resGamePointers_002EEC54->m_160;
        if (object != NULL) {
            object->Destroy_000734B9();
            operator delete(object);
            g_resGamePointers_002EEC54->m_160 = NULL;
        }
    }
    m_activeRegions.Clear();
    m_activeClusters.Clear();
    if (!m_reloading) {
        m_materials.Clear();
        m_textures.Clear();
        m_fastMaterials20.Clear();
        m_fastMaterials40.Clear();
        m_fastTextures20.Clear();
        m_fastTextures40.Clear();
    }
    if (g_streaming_002EEC64 != 0)
        CDialogMan::GetInstance()->unloadLines(-1);
    g_resDevice_003282D8->Hook_00023ECD();
}

// Queues the region's clusters once (flag 4; clusters with flag 8 are skipped).
// PON_TEST: conv=thiscall args=0x40100000,int ret=void poke=0x40100020:{0|4|1} poke=0x40100038:{0|1|3}
// PON_TEST: poke=0x4010003C:0x40200000 poke=0x40200000:0x40300000 poke=0x40200004:0x40300100 poke=0x40200008:0x40300200
// PON_TEST: poke=0x40300020:{0|8} poke=0x40300120:{8|0} poke=0x40300220:0
PON_FUNC(0x0014E967) void SX3ResourceManager::QueueRegion(SX3StreamRegion* region, s32 unused) {
    if (region->m_flags & 4)
        return;
    region->m_flags |= 4;
    SX3StreamCluster** clusters = region->m_clusters;
    for (u32 i = 0; i < region->m_clusterCount; i++) {
        SX3StreamCluster* cluster = *clusters++;
        if (!(cluster->m_flags & 8))
            QueueCluster(cluster);
    }
}

// Starts streaming a level: its stream data (given or by file name), then the
// start region is queued and loaded. False without a start region (geometry
// flag 4 cleared).
// PON_TEST: conv=thiscall args=ptr,0x40100000,{0|0x40200000} ret=bool stub=0x0014BC92:{0|0x40200000}
// PON_TEST: stub=0x0014AC4E:{0|0x40300000|0x40300000}
PON_FUNC(0x0014EC52) bool SX3ResourceManager::StartStreaming(const char* name, void* geometry, SX3StreamData* data) {
    if (data == NULL) {
        data = GetStreamData(name, geometry);
        if (data == NULL)
            return false;
    }
    data->m_geometry = geometry;
    SX3StreamRegion* region = GetStartRegion(data);
    if (region == NULL) {
        *(u32*)((u8*)geometry + 0xC0) &= ~4;
        return false;
    }
    *(u32*)((u8*)geometry + 0xC0) |= 4;
    QueueRegion(region, 1);
    LoadRegion(data, region, geometry);
    return true;
}

// ---- loading and unloading clusters ------------------------------------------------------------

// Slot 5: loads a cluster: registers it ("Clusters", "activecluster"), requests
// its data block (the level's ".clt_63" entry), marks its background chunks
// (zones) wanted, loads its animations (".ach_40"; without streaming from
// common\animation\chicken2_<name>) and actors (".dcs_11", slot 9). While
// reloading, data already loaded is taken over instead.
// "lc": cluster 0x40100000 (chunks 0x40110000, anims 0x40120000, actors 0x40130000), level 0x40200000,
// geometry 0x40300000 with zones at 0x40310000, animation library 0x40400000.
// PON_FIXTURE lc: poke=0x40100020:{0|1|8|9} poke=0x40100024:{0|1|2} poke=0x40100026:3 poke=0x40100032:{0|1|2} poke=0x40100034:{0|2|1}
// PON_FIXTURE lc: poke=0x40100038:0x40110000 poke=0x40100044:{0x40120000|0x40120000|0} poke=0x40100048:{0x40130000|0x40130000|0}
// PON_FIXTURE lc: poke=0x40100060:{0|1|1} poke=0x40110000:0x61 poke=0x40110020:0x62 poke=0x40120000:0x6E61 poke=0x40120040:0x6E62
// PON_FIXTURE lc: poke=0x40130000:0x6361 poke=0x40130020:0x6362
// PON_FIXTURE lc: poke=0x4F000170:{0x40200000|0x40200000|0} poke=0x40200034:0x766C
// PON_FIXTURE lc: poke=0x4030004C:{2|0|3} poke=0x4030009C:0x40310000 poke=0x40310002:{0|1} poke=0x40310010:0x62
// PON_FIXTURE lc: poke=0x403100F2:{0|1} poke=0x40310100:0x61 poke=0x403101E2:0 poke=0x403101F0:0x63
// PON_FIXTURE lc: poke=0x002EEC54:0x40500000 poke=0x40500160:{0x40400000|0x40400000|0} poke=0x40400004:0x40410000
// PON_TEST: conv=thiscall args=ptr,{0x40100000|0x40100000|0},0x40300000 ret=bool use=lc seeds=256
// PON_TEST: poke=0x4F000100:0x002AB728 poke=0x4F000139:{0|1} poke=0x4F00013B:{0|0|1} poke=0x002EEC64:{0|1|1}
// PON_TEST: poke=0x0030B75C:{0|0|0|1} stub=0x0014AE7E:{0|0x40600000} stub=0x0014A1A0:{0|0x40700000|0x40700000}
// PON_TEST: stub=0x0014A752:{0|1|1} stub=0x0006EFA6:{0|0|1} stub=0x0014A307:{0|0x1000} stub=0x0014AC8D:{0|0|0x40800000}
// PON_TEST: stub=0x0014AE9B:{0x40900000} poke=0x40700000:0x123 poke=0x40700004:0x456 poke=0x40700008:0x789
// PON_TEST: execute=0x001FC68A
PON_FUNC(0x0014C705) bool SX3ResourceManager::LoadCluster(void* data, SX3StreamCluster* cluster, void* geometry) {
    char path[0x80];
    if (cluster == NULL)
        return false;
    RimTrace("LoadCluster: %s, refcount %d, time %d\n", cluster, cluster->m_refCount, g_np3Ticker_0030ACE4.getTime());
    if (FindClusterRef(cluster) != NULL) {
        if (!m_busy)
            return true;
    } else {
        SX3ClusterRef* ref = m_clusters.AddTail("Clusters");
        ref->m_0C = 0;
        ref->m_08 = 0;
        ref->m_cluster = cluster;
        ref->m_time = g_np3Ticker_0030ACE4.getTime();
    }
    cluster->m_flags &= ~1;
    cluster->m_5C = geometry;
    if (!(cluster->m_flags & 8))
        m_activeClusters.AddTailValue(cluster, "activecluster");
    if (m_level != NULL) {
        if (m_reloading)
            goto requested;
        sprintf(path, "levels\\%s_%s.clt_%d", m_level->m_name, cluster->m_name, 0x3F);
        SX3LevelFile* file = m_level->FindFile(Hash_String(path));
        if (file == NULL)
            goto requested;
        cluster->m_68 = file->m_offset;
    }
    if (!m_reloading && !RequestCluster(data, cluster, geometry))
        return false;
requested:
    if (cluster->m_60 != 0 && !(cluster->m_flags & 1)) {
        cluster->m_flags |= 0x80;
        char* chunk = cluster->m_chunks;
        for (s32 k = 0; k < cluster->m_chunkCount; k++, chunk += 0x20) {
            ResLevelGeometry* g = (ResLevelGeometry*)cluster->m_5C;
            ResZone* zone = g->m_zones;
            s32 zones = g->m_zoneCount;
            for (s32 z = 0; z < zones; z++, zone++) {
                if (!(((u8*)zone)[2] & 1) && _stricmp((char*)zone + 0x10, chunk) == 0) {
                    ((u8*)zone)[2] |= 0x20;
                    break;
                }
            }
        }
    }
    {
        char* anim = cluster->m_anims;
        if (anim != NULL && g_allModules_0030B75C == 0) {
            ResAnimLibrary* library = (ResAnimLibrary*)g_resGamePointers_002EEC54->m_160;
            if (library != NULL) {
                void* set = library->m_set;
                for (s32 i = 0; i < cluster->m_animCount; i++, anim += 0x40) {
                    if (library->FindActionFile_0006EFA6(set, anim) != NULL)
                        continue;
                    sprintf(path, "animation\\%s.ach_%d", anim, 0x28);
                    SX3LevelFile* file;
                    const char* source;
                    u32 hash;
                    if (g_streaming_002EEC64 != 0) {
                        hash = Hash_String(path);
                        file = m_level->FindFile(hash);
                        source = m_level->m_path;
                    } else {
                        hash = Hash_String(path);
                        sprintf(path, "common\\animation\\chicken2_%s.ach_%d", anim, 0x28);
                        g_localAnimFile.m_offset = 0;
                        source = path;
                        g_localAnimFile.m_hash = hash;
                        g_localAnimFile.m_size = File_GetSize_001572E0(path, true);
                        file = &g_localAnimFile;
                    }
                    void* block;
                    if (m_reloading) {
                        block = TakePendingLoad(hash);
                    } else {
                        if (file != NULL)
                            RimTrace("RESMAN: Loading %s...\n", path);
                        u32 offset = FindPreloadedBlock(0, file->m_hash, 9, file->m_size);
                        if (offset != 0) {
                            SXAlloc_SetThreadHeap(m_heap, 1);
                            SXAlloc_SetThreadHeapOffset(offset);
                        }
                        SXAlloc_SkipNextClear();
                        block = g_pfnMemAlign(0x40, file->m_size, "asbchunk");
                        SXAlloc_SetThreadHeap(-1, 1);
                        RequestRead(source, m_level, file->m_offset, block, file->m_size, NULL, NULL, 0);
                    }
                    library->AddActionFile_0006EFD0(set, anim, block);
                }
            }
        }
    }
    if (!m_reloading) {
        char* actor = cluster->m_actors;
        if (actor != NULL) {
            for (s32 i = 0; i < cluster->m_actorCount; i++, actor += 0x20) {
                sprintf(path, "actors\\%s.dcs_%d", actor, 0xB);
                if (g_streaming_002EEC64 != 0) {
                    u32 hash = Hash_String(path);
                    if (FindActor(hash, NULL) == NULL) {
                        SX3LevelFile* file = m_level->FindFile(hash);
                        if (file != NULL)
                            RimTrace("RESMAN: Loading %s...\n", path);
                        vf09(path, 0, cluster, file, 0);
                    }
                } else {
                    vf09(path, 0, NULL, NULL, 0);
                }
            }
        }
    }
    return true;
}

// Registers a streamed material library (and in a "streamfast" list for flags
// 0x20 / 0x40).
// PON_TEST: conv=thiscall args=int,{0|0x20|0x40|0x60|0x10|0x10020} ret=ptr stub=0x0014C440:{0x40100000}
// PON_TEST: poke=0x40100006:{0|0x1000} poke=0x4F00012C:{1|0x205}
PON_FUNC(0x0014CAC2) SX3MaterialEntry* SX3ResourceManager::AddMaterial(u32 hash, u32 flags) {
    SX3MaterialEntry* entry = m_materials.AddTail("StreamMaterials");
    entry->m_hash = hash;
    entry->m_heap = (u8)m_heap;
    entry->m_flags |= (u16)(flags | 2);
    entry->m_kind = 1;
    if (flags & 0x20)
        m_fastMaterials20.AddTailValue(entry, "streamfast");
    else if (flags & 0x40)
        m_fastMaterials40.AddTailValue(entry, "streamfast");
    return entry;
}

// The same for texture libraries.
// PON_TEST: conv=thiscall args=int,{0|0x20|0x40|0x60|0x10|0x10020} ret=ptr stub=0x0014C4CD:{0x40100000}
// PON_TEST: poke=0x40100006:{0|0x1000} poke=0x4F00012C:{1|0x205}
PON_FUNC(0x0014CB21) SX3TextureEntry* SX3ResourceManager::AddTexture(u32 hash, u32 flags) {
    SX3TextureEntry* entry = m_textures.AddTail("StreamMaterials");
    entry->m_hash = hash;
    entry->m_heap = (u8)m_heap;
    entry->m_flags |= (u16)(flags | 2);
    entry->m_kind = 1;
    if (flags & 0x20)
        m_fastTextures20.AddTailValue(entry, "streamfast");
    else if (flags & 0x40)
        m_fastTextures40.AddTailValue(entry, "streamfast");
    return entry;
}

// Slot 4: removes the materials registered by index (hashes 1..count, flag 0x10)
// on heap 0; entries not owned (4) lose their pointer first.
// PON_TEST: conv=thiscall ret=void poke=0x4F000124:{0|1|3|-1} poke=0x4F00012C:{1|2}
// PON_TEST: stub=0x0014B4CD:{0|0x40100000|0x40100000} out=0x0014B4CD:1:{0x40200000} poke=0x40100006:{0|4|0x104}
PON_FUNC(0x0014CB80) void SX3ResourceManager::ReleaseStreamedMaterials() {
    u32 heap = m_heap;
    m_heap = 0;
    if (m_streamedMaterialCount > 0) {
        s32 i = 0;
        do {
            i++;
            SULinkNode<SX3MaterialEntry>* node;
            SX3MaterialEntry* entry = FindMaterial(i, &node, 0x10);
            if (entry != NULL) {
                if (*(u8*)&entry->m_flags & 4)
                    entry->m_material = NULL;
                m_materials.Remove(node);
            }
        } while (i < m_streamedMaterialCount);
    }
    m_streamedMaterialCount = 0;
    m_heap = heap;
}

// Removes a streamed file's record (streaming only).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x002EEC64:{0|1} stub=0x0014A9DB:{0x40100000}
PON_FUNC(0x0014CBD6) void SX3ResourceManager::RemoveFile(SX3FileResource* file) {
    if (g_streaming_002EEC64 != 0)
        m_files.Remove(SX3FileList_NodeOf(&m_files, file));
}

// The zone (background chunk) of the geometry named `chunk`: its "loaded" flag
// is cleared (the two loops of UnLoadCluster).
static inline __attribute__((always_inline)) void SX3Cluster_ReleaseChunks(SX3StreamCluster* cluster) {
    char* chunk = cluster->m_chunks;
    for (s32 k = 0; k < cluster->m_chunkCount; k++, chunk += 0x20) {
        ResLevelGeometry* g = (ResLevelGeometry*)cluster->m_5C;
        ResZone* zone = g->m_zones;
        s32 zones = g->m_zoneCount;
        if (zones > 0) {
            s32 z = 0;
            for (; z < zones; z++, zone++) {
                if (_stricmp((char*)zone + 0x10, chunk) == 0)
                    break;
            }
            if (z < zones)
                ((u8*)zone)[2] &= ~1;
        }
    }
}

// Slot 2: drops a reference to a cluster (with the platform manager's mode 1:
// only once, flag 2). Without `force` the cluster is only marked unloaded (2) and
// its chunks released; with it everything it loaded goes: platform objects,
// textures and materials (by reference count), Louie files, actors, animations,
// sounds and its "Clusters" entry.
// "uc": cluster 0x40100000 with chunk names, textures/materials hashes (0x40140000 /
// 0x40150000), actors 0x40130000, animations 0x40120000, Louie files 0x40160000.
// PON_FIXTURE uc: poke=0x40100020:{0|2|0x22|0x2A} poke=0x40100024:{0|1|2} poke=0x40100026:{0|1|2}
// PON_FIXTURE uc: poke=0x40100028:{0|1|2} poke=0x4010002A:{0|2|1} poke=0x40100032:{0|1} poke=0x40100034:{0|1|2}
// PON_FIXTURE uc: poke=0x40100036:{0|1|2} poke=0x40100038:0x40110000 poke=0x40100044:{0x40120000|0}
// PON_FIXTURE uc: poke=0x40100048:0x40130000 poke=0x4010004C:0x40150000 poke=0x40100050:0x40140000
// PON_FIXTURE uc: poke=0x40100054:{0|0x40170000} poke=0x4010005C:{0x40300000|0} poke=0x4010006C:0x40160000
// PON_FIXTURE uc: poke=0x40110000:0x61 poke=0x40110020:0x62 poke=0x40120000:0x6E61 poke=0x40130000:0x6361 poke=0x40130020:0x6362
// PON_FIXTURE uc: poke=0x40140000:0x11 poke=0x4014000C:0x12 poke=0x40150000:0x21 poke=0x4015000C:0x22
// PON_FIXTURE uc: poke=0x40160000:0x6C61 poke=0x40160040:0x6C62
// PON_FIXTURE uc: poke=0x4030004C:{2|0|3} poke=0x4030009C:0x40310000 poke=0x40310010:0x62 poke=0x40310100:0x61 poke=0x403101F0:0x63
// PON_FIXTURE uc: poke=0x002EEC54:0x40500000 poke=0x40500160:{0x40400000|0} poke=0x40400004:0x40410000
// PON_TEST: conv=thiscall args=0x40100000,{0|1|1} ret=bool use=uc seeds=256 poke=0x4F00023C:{0|1|0|0}
// PON_TEST: poke=0x4F000100:0x002AB728 poke=0x002EEC64:{0|1|1} poke=0x0030B75C:{0|0|1} poke=0x002EFB0C:0x7C100000
// PON_TEST: execute=0x001FA1D0 stub=0x0016ADA9:{0|0x40600000} poke=0x4060BB80:{0|2|-1} poke=0x40600000:{0|0x40610000}
// PON_TEST: poke=0x40600004:0x40610000 poke=0x40610000:0x0027EAF4
// PON_TEST: stub=0x0014B59D:{0|0x40700000|0x40700100} stub=0x0014B4CD:{0|0x40710000|0x40710100}
// PON_TEST: out=0x0014B59D:1:{0x40780000|0x40780100} out=0x0014B4CD:1:{0x40790000|0x40790100}
// PON_TEST: poke=0x40700004:{1|2} poke=0x40700104:{1|5} poke=0x40710004:{1|3} poke=0x40710104:{1|0}
// PON_TEST: stub=0x0014ACC9:{0|0x40720000|0x40720100} poke=0x40720004:{0|1|2} poke=0x40720104:{1|0}
// PON_TEST: stub=0x0014AC8D:{0|0x40730000|0x40730100} out=0x0014AC8D:1:{0|0x40740000} poke=0x40730004:{0|1|2} poke=0x40730104:{1|1}
PON_FUNC(0x0014CBFD) bool SX3ResourceManager::UnLoadCluster(SX3StreamCluster* cluster, bool force) {
    char path[0x80];
    cluster->m_flags &= ~8;
    u32 flags = cluster->m_flags;
    if (m_13C == 1) {
        if (!(flags & 2))
            return false;
    } else {
        if (cluster->m_refCount == 0)
            return false;
        cluster->m_refCount--;
        RimTrace("UnLoadCluster: %s, refcount %d\n", cluster, cluster->m_refCount);
        if (cluster->m_refCount != 0)
            return false;
    }
    if (!force) {
        cluster->m_flags |= 2;
        if (cluster->m_5C != NULL)
            SX3Cluster_ReleaseChunks(cluster);
        return true;
    }
    m_activeClusters.Remove(m_activeClusters.FindValue(cluster, NULL));
    cluster->m_flags &= 0x20;
    if (cluster->m_5C != NULL)
        SX3Cluster_ReleaseChunks(cluster);
    if (cluster->m_54 != 0) {
        u8* objects = (u8*)((ResPlatformManager*)this)->TakeActorObject_0016ADA9(cluster);
        if (objects != NULL) {
            for (s32 i = 0; i < *(s32*)(objects + 0xBB80); i++) {
                ResVirtualObject* object = ((ResVirtualObject**)objects)[i];
                if (object != NULL)
                    object->~ResVirtualObject();
            }
        }
        g_pfnFree((void*)cluster->m_54);
        cluster->m_54 = 0;
        ((ResPlatformManager*)this)->ReleaseKey_0016AD22(cluster);
        ((ResPlatformManager*)this)->ReleaseKey_0016AD22((u8*)cluster + 1);
    }
    u32* texture = (u32*)cluster->m_50;
    for (s32 i = 0; i < cluster->m_count2A; i++, texture += 3) {
        SULinkNode<SX3TextureEntry>* node;
        SX3TextureEntry* entry = FindTexture(*texture, &node, 0x20);
        if (entry != NULL && --entry->m_kind == 0)
            m_textures.Remove(node);
    }
    u32* material = (u32*)cluster->m_4C;
    for (s32 i = 0; i < cluster->m_count28; i++, material += 3) {
        SULinkNode<SX3MaterialEntry>* node;
        SX3MaterialEntry* entry = FindMaterial(*material, &node, 0x20);
        if (entry != NULL && --entry->m_kind == 0)
            m_materials.Remove(node);
    }
    g_pfnFree((void*)cluster->m_70);
    cluster->m_70 = 0;
    if (g_streaming_002EEC64 != 0) {
        if (cluster->m_count36 != 0) {
            strcpy(path, "louie\\matlib.msb");
            SX3FileResource* file = FindFile(Hash_String(path), NULL);
            if (file != NULL && file->m_kind != 0 && --file->m_kind == 0)
                RemoveFile(file);
            char* name = (char*)cluster->m_6C;
            for (s32 i = 0; i < cluster->m_count36; i++, name += 0x40) {
                file = FindFile(Hash_String(name), NULL);
                if (file != NULL && file->m_kind != 0 && --file->m_kind == 0)
                    RemoveFile(file);
            }
        }
        char* actor = cluster->m_actors;
        for (s32 i = 0; i < cluster->m_actorCount; i++, actor += 0x20) {
            sprintf(path, "actors\\%s.dcs_%d", actor, 0xB);
            SULinkNode<SX3ActorEntry>* node = NULL;
            SX3ActorEntry* entry = FindActor(Hash_String(path), &node);
            if (entry != NULL && entry->m_kind != 0 && --entry->m_kind == 0) {
                ReleaseActorEntry(entry);
                if (node != NULL)
                    m_actors.Remove(node);
            }
        }
    }
    char* anim = cluster->m_anims;
    if (anim != NULL && g_allModules_0030B75C == 0) {
        ResAnimLibrary* library = (ResAnimLibrary*)g_resGamePointers_002EEC54->m_160;
        if (library != NULL) {
            void* set = library->m_set;
            for (s32 i = 0; i < cluster->m_animCount; i++, anim += 0x40)
                library->ReleaseActionFile_0006F0AF(set, anim);
        }
    }
    UnLoadClusterSound(cluster);
    m_clusters.Remove(FindClusterRef(cluster));
    return true;
}

// Adds a reference to a cluster; the first time (no "Clusters" entry yet) its
// materials (looked up once into "clustermatlookup"), textures, animations and
// actors gain a reference too (new materials / textures are registered with
// flag 8). While reloading the references are not counted again.
// "qc": cluster 0x40100000, material hashes 0x40150000, texture hashes 0x40140000, lookup 0x40160000.
// PON_FIXTURE qc: poke=0x40100026:3 poke=0x40100028:{0|1|2} poke=0x4010002A:{0|2|1} poke=0x40100032:{0|1|2}
// PON_FIXTURE qc: poke=0x40100034:{0|1|2} poke=0x40100044:{0x40120000|0} poke=0x40100048:{0x40130000|0}
// PON_FIXTURE qc: poke=0x4010004C:0x40150000 poke=0x40100050:0x40140000 poke=0x40100070:{0|0x40160000}
// PON_FIXTURE qc: poke=0x40150000:0x21 poke=0x4015000C:0x22 poke=0x40140000:0x11 poke=0x4014000C:0x12
// PON_FIXTURE qc: poke=0x40160000:{0|0x40170000} poke=0x40160004:0x40170100 poke=0x40120000:0x6E61 poke=0x40120040:0x6E62
// PON_FIXTURE qc: poke=0x40130000:0x6361 poke=0x40130020:0x6362
// PON_TEST: conv=thiscall args=0x40100000 ret=void use=qc seeds=192 poke=0x4F000100:0x002AB728 poke=0x4F00013B:{0|1|0}
// PON_TEST: stub=0x0014AE7E:{0|0|0|0x40200000} poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x40180000}
// PON_TEST: stub=0x0014B4CD:{0|0x40300000} stub=0x0014B59D:{0x40310000|0} poke=0x0030FDE8:0x4F000100
// PON_TEST: stub=0x0014CAC2:{0x40320000} stub=0x0014CB21:{0x40330000} poke=0x0030B75C:{0|0|1}
// PON_TEST: poke=0x002EEC54:0x40500000 poke=0x40500160:{0x40400000|0} poke=0x40400004:0x40410000
// PON_TEST: stub=0x0006EFA6:{0|0x40340000} stub=0x0014AC8D:{0|0x40350000}
PON_FUNC(0x0014CFED) void SX3ResourceManager::QueueCluster(SX3StreamCluster* cluster) {
    char path[0x80];
    cluster->m_refCount++;
    if (FindClusterRef(cluster) != NULL)
        return;
    SX3MaterialEntry** lookup = NULL;
    if (cluster->m_70 != 0)
        lookup = (SX3MaterialEntry**)cluster->m_70;
    else if (cluster->m_count28 != 0)
        cluster->m_70 = (u32)g_pfnAlloc(cluster->m_count28 << 2, "clustermatlookup");
    u32* material = (u32*)cluster->m_4C;
    for (s32 i = 0; i < cluster->m_count28; i++, material += 3) {
        SX3MaterialEntry* entry;
        if (lookup != NULL)
            entry = lookup[i];
        else
            entry = FindMaterial(*material, NULL, 0x20);
        if (entry != NULL) {
            if (!m_reloading)
                entry->m_kind++;
        } else {
            entry = g_resourceManager->AddMaterial(*material, 0x20);
            *(u8*)&entry->m_flags |= 8;
        }
        if (lookup == NULL)
            ((SX3MaterialEntry**)cluster->m_70)[i] = entry;
    }
    u32* texture = (u32*)cluster->m_50;
    for (s32 i = 0; i < cluster->m_count2A; i++, texture += 3) {
        SX3TextureEntry* entry = FindTexture(*texture, NULL, 0x20);
        if (entry != NULL) {
            if (!m_reloading)
                entry->m_kind++;
        } else {
            entry = g_resourceManager->AddTexture(*texture, 0x20);
            *(u8*)&entry->m_flags |= 8;
        }
    }
    char* anim = cluster->m_anims;
    if (anim != NULL && g_allModules_0030B75C == 0) {
        ResAnimLibrary* library = (ResAnimLibrary*)g_resGamePointers_002EEC54->m_160;
        if (library != NULL) {
            void* set = library->m_set;
            for (s32 i = 0; i < cluster->m_animCount; i++, anim += 0x40) {
                u8* file = (u8*)library->FindActionFile_0006EFA6(set, anim);
                if (file != NULL && !m_reloading)
                    (*(s32*)(file + 0x30))++;
            }
        }
    }
    char* actor = cluster->m_actors;
    if (actor != NULL) {
        for (s32 i = 0; i < cluster->m_actorCount; i++, actor += 0x20) {
            sprintf(path, "actors\\%s.dcs_%d", actor, 0xB);
            SX3ActorEntry* entry = FindActor(Hash_String(path), NULL);
            if (entry != NULL && !m_reloading)
                entry->m_kind++;
        }
    }
}

// Unloads a region's clusters (waits first when the region is still loading);
// returns whether any cluster was unloaded. Without `force` the region is then
// marked unloaded (8).
// PON_TEST: conv=thiscall args=0x40100000,{0|1|0x100} ret=bool poke=0x40100020:{0|0x10|8|2|0x1A} poke=0x40100038:{0|1|3}
// PON_TEST: poke=0x4010003C:0x40200000 poke=0x4F000100:0x002AB728 stub=0x0014CBFD:{0|1|0|0}
PON_FUNC(0x0014D1AE) bool SX3ResourceManager::UnLoadRegion(SX3StreamRegion* region, bool force) {
    if (region->m_flags & 0x10) {
        RimTrace("RESMAN: WARNING! UnLoadRegion was requested for %s while it was still loading!\n", region);
        WaitForRequests();
        region->m_flags &= ~0x10;
    }
    if (!(region->m_flags & 8)) {
        RimTrace("UnLoadRegion: %s\n", region);
        if (!(region->m_flags & 2))
            m_activeRegions.Remove(m_activeRegions.FindValue(region, NULL));
    }
    bool unloaded = false;
    SX3StreamCluster** clusters = region->m_clusters;
    for (u32 i = 0; i < region->m_clusterCount; i++) {
        if (UnLoadCluster(*clusters++, force))
            unloaded = true;
    }
    if (!force && unloaded)
        region->m_flags |= 8;
    else
        region->m_flags &= ~8;
    return unloaded;
}

// ---- preloading the next level -----------------------------------------------------------------

// Allocates the block for a level file: on its preloaded heap block when the
// memory map has one (type: 4 geometry, 5 collision, 9 animation, 0xB textures,
// 0xC particle WADs), not cleared.
static inline __attribute__((always_inline)) void* SX3Resource_AllocBlock(SX3ResourceManager* manager, SX3LevelFile* file,
                                                                          u32 type, const char* name) {
    u32 offset = manager->FindPreloadedBlock(0, file->m_hash, type, file->m_size);
    if (offset != 0) {
        SXAlloc_SetThreadHeap(manager->m_heap, 1);
        SXAlloc_SetThreadHeapOffset(offset);
    }
    SXAlloc_SkipNextClear();
    void* block = g_pfnMemAlign(0x40, file->m_size, name);
    SXAlloc_SetThreadHeap(-1, 1);
    return block;
}

// Starts reading the next level (the first loaded level flagged 2) in the
// background: the start region's cluster files (".clt_63" offsets, animations,
// actors, Louie files and texture libraries, particle WADs), then the level's
// geometry (".3d2_63", set up by SX3ResourceManager_GeometryLoaded), collision
// (".mop_63") and RIM pack (".rmp_5"). Each block is remembered as a pending load
// ("preloadfile1".."7") for LoadCluster / the level load to take over. The level
// becomes the current one (the previous one is kept at +0x74) and gets flag 4.
// "pl": levels list node 0x40100000 -> level 0x40200000 (memory map lookups stubbed), start
// region 0x40300000 with clusters 0x40400000 / 0x40400100.
// PON_FIXTURE pl: poke=0x4F000104:{0|0x40100000|0x40100000} poke=0x40100000:{0|0x40100100} poke=0x40100100:0
// PON_FIXTURE pl: poke=0x40100008:0x40200000 poke=0x40100108:0x40210000 poke=0x4020006C:{2|3|0} poke=0x4021006C:2
// PON_FIXTURE pl: poke=0x40200034:0x766C poke=0x4020005C:0x40250000 poke=0x40210034:0x7776 poke=0x4021005C:0x40250000
// PON_FIXTURE pl: poke=0x40300038:{1|2|0} poke=0x4030003C:0x40310000 poke=0x40310000:0x40400000 poke=0x40310004:0x40400100
// PON_FIXTURE pl: poke=0x40400030:{0|1} poke=0x40400032:{0|2|1} poke=0x40400034:{0|1|2} poke=0x40400036:{0|1|2}
// PON_FIXTURE pl: poke=0x40400040:0x40410000 poke=0x40400044:{0x40420000|0} poke=0x40400048:0x40430000 poke=0x4040006C:0x40440000
// PON_FIXTURE pl: poke=0x40400130:1 poke=0x40400132:0 poke=0x40400134:0 poke=0x40400136:1
// PON_FIXTURE pl: poke=0x40400140:0x40410000 poke=0x40400144:0 poke=0x40400148:0x40430000 poke=0x4040016C:0x40440000
// PON_FIXTURE pl: poke=0x40410000:0x6170 poke=0x40420000:0x6E61 poke=0x40420040:0x6E62 poke=0x40430000:0x6361 poke=0x40430020:0x6362
// PON_FIXTURE pl: poke=0x40440000:0x6C61 poke=0x40440040:0x6C62
// PON_FIXTURE pl: poke=0x40600000:0x111 poke=0x40600004:0x2000 poke=0x40600008:0x800
// PON_TEST: conv=thiscall ret=void use=pl seeds=256 poke=0x4F000100:0x002AB728 poke=0x002EEC64:{0|1|1|1}
// PON_TEST: poke=0x0030B75C:{0|0|1} poke=0x002EF594:0x40500000 poke=0x405002E8:{0|1|1} poke=0x405002DC:{0|1|0}
// PON_TEST: poke=0x405002EC:{0|1} stub=0x0014AC4E:{0x40300000} stub=0x0014A1A0:{0x40600000|0x40600000|0x40600000|0}
// PON_TEST: stub=0x0014A307:{0|0x1000} stub=0x0014AC8D:{0|0x40700000} stub=0x00046D5B:{0x40800000}
// PON_TEST: stub=0x0014B7D8:{0x40900000|0x40900100} poke=0x4F000170:{0|0x40200000}
PON_FUNC(0x0014D25A) void SX3ResourceManager::PreloadNextLevel() {
    char path[0x100];
    if (g_streaming_002EEC64 == 0)
        return;
    SULinkNode<SX3Level*>* node = m_levels.m_head;
    if (node == NULL)
        return;
    SX3Level* level;
    for (;;) {
        level = node->m_data;
        node = node->m_next;
        if (level->m_6C & 2)
            break;
        if (node == NULL)
            return;
    }
    m_heap = 1;
    m_74 = (u32)m_level;
    m_level = level;
    level->m_6C &= ~2;
    SX3StreamRegion* region = GetStartRegion(level->m_streamData);
    SX3StreamCluster** clusters = region->m_clusters;
    s32 count = (s32)region->m_clusterCount;
    if (count > 0) {
        do {
            SX3StreamCluster* cluster = *clusters++;
            if (m_level != NULL) {
                sprintf(path, "levels\\%s_%s.clt_%d", m_level->m_name, cluster->m_name, 0x3F);
                SX3LevelFile* file = m_level->FindFile(Hash_String(path));
                if (file != NULL)
                    cluster->m_68 = file->m_offset;
            }
            char* anim = cluster->m_anims;
            if (anim != NULL && g_allModules_0030B75C == 0 && cluster->m_animCount != 0) {
                s32 i = 0;
                do {
                    sprintf(path, "animation\\%s.ach_%d", anim, 0x28);
                    u32 hash = Hash_String(path);
                    SX3LevelFile* file = m_level->FindFile(hash);
                    const char* source = (const char*)m_level->m_path;
                    if (file != NULL)
                        RimTrace("RESMAN: Loading %s...\n", path);
                    void* block = SX3Resource_AllocBlock(this, file, 9, "asbchunk2");
                    m_pendingRequests++;
                    RequestRead(source, m_level, file->m_offset, block, file->m_size, (void*)SX3ResourceManager_RequestDone, NULL, 0);
                    SX3PendingLoad* pending = m_pendingLoads.AddTail("preloadfile1");
                    anim += 0x40;
                    i++;
                    pending->m_hash = hash;
                    pending->m_result = block;
                } while (i < cluster->m_animCount);
            }
            char* actor = cluster->m_actors;
            s32 actors = cluster->m_actorCount;
            if (actors > 0) {
                do {
                    sprintf(path, "actors\\%s.dcs_%d", actor, 0xB);
                    u32 hash = Hash_String(path);
                    if (FindActor(hash, NULL) == NULL) {
                        SX3LevelFile* file = m_level->FindFile(hash);
                        if (file != NULL)
                            RimTrace("RESMAN: Loading %s...\n", path);
                        vf09((const char*)m_level->m_path, 0, cluster, file, 0);
                    }
                    actor += 0x20;
                } while (--actors);
            }
            if (*(s32*)(g_resDebugSettings_002EF594 + 0x2E8) != 0 && cluster->m_count36 != 0) {
                u8 materials = 0;
                strcpy(path, "louie\\matlib.msb");
                u32 hash = Hash_String(path);
                SX3LevelFile* file = level->FindFile(hash);
                if (file != NULL) {
                    materials = 1;
                    RimTrace("RESMAN: Loading %s...\n", path);
                    void* block = SX3Resource_AllocBlock(this, file, 0xB, "louietex");
                    m_pendingRequests++;
                    RequestRead((const char*)level->m_path, level, file->m_offset, block, file->m_size,
                                (void*)SX3ResourceManager_RequestDone, NULL, 0);
                    SX3PendingLoad* pending = m_pendingLoads.AddTail("preloadfile3");
                    pending->m_hash = hash;
                    pending->m_result = block;
                }
                char* name = (char*)cluster->m_6C;
                for (s32 i = 0; i < cluster->m_count36; i++, name += 0x40) {
                    sprintf(path, "louie\\%s.lou", name);
                    hash = Hash_String(path);
                    file = level->FindFile(hash);
                    if (file != NULL)
                        RimTrace("RESMAN: Loading %s...\n", path);
                    SXAlloc_SetThreadHeap(0, 0);
                    SXAlloc_SkipNextClear();
                    void* block = g_pfnMemAlign(0x40, file->m_size, "louiefile");
                    SXAlloc_SetThreadHeap(-1, 1);
                    m_pendingRequests++;
                    RequestRead((const char*)level->m_path, level, file->m_offset, block, file->m_size,
                                (void*)SX3ResourceManager_RequestDone, NULL, 0);
                    SX3PendingLoad* pending = m_pendingLoads.AddTail("preloadfile2");
                    pending->m_hash = hash;
                    pending->m_result = block;
                    if (!materials) {
                        sprintf(path, "louie\\%s.mib_lep%d", name, 0x1C);
                        if (level->FindFile(Hash_String(path)) == NULL) {
                            sprintf(path, "louie\\%s.msb_lep%d", name, 0x1C);
                            hash = Hash_String(path);
                            file = level->FindFile(hash);
                            if (file != NULL) {
                                RimTrace("RESMAN: Loading %s...\n", path);
                                block = SX3Resource_AllocBlock(this, file, 0xB, "louietex");
                                m_pendingRequests++;
                                RequestRead((const char*)level->m_path, level, file->m_offset, block, file->m_size,
                                            (void*)SX3ResourceManager_RequestDone, NULL, 0);
                                pending = m_pendingLoads.AddTail("preloadfile3");
                                pending->m_hash = hash;
                                pending->m_result = block;
                            }
                        }
                    }
                }
            }
            if (*(s32*)(g_resDebugSettings_002EF594 + 0x2DC) != 0) {
                char* name = (char*)cluster->m_40;
                for (s32 i = 0; i < cluster->m_count30; i++, name += 0x40) {
                    level->m_particles = (SX3LevelParticles*)operator new(0x10, SX3RESMAN_FILE, 0x110E);
                    NP3_NameAllocation_00023ECD(level->m_particles, "particlemem");
                    sprintf(path, "particles\\%s.wad", name);
                    SX3LevelFile* file = level->FindFile(Hash_String(path));
                    if (file != NULL)
                        RimTrace("RESMAN: Loading %s...\n", path);
                    level->m_particles->m_wad = SX3Resource_AllocBlock(this, file, 0xC, "particlewad");
                    m_pendingRequests++;
                    RequestRead((const char*)level->m_path, level, file->m_offset, level->m_particles->m_wad, file->m_size,
                                (void*)SX3ResourceManager_RequestDone, NULL, 0);
                    sprintf(path, "particles\\%s_sw.wad", name, 7);
                    file = level->FindFile(Hash_String(path));
                    if (file != NULL)
                        RimTrace("RESMAN: Loading %s...\n", path);
                    level->m_particles->m_spaceWarpWad = SX3Resource_AllocBlock(this, file, 0xC, "particlewadsw");
                    m_pendingRequests++;
                    RequestRead((const char*)level->m_path, level, file->m_offset, level->m_particles->m_spaceWarpWad,
                                file->m_size, (void*)SX3ResourceManager_RequestDone, NULL, 0);
                    sprintf(path, "particles\\%s_tex.msb_sop%d", name, 7);
                    u32 hash = Hash_String(path);
                    file = level->FindFile(hash);
                    if (file != NULL)
                        RimTrace("RESMAN: Loading %s...\n", path);
                    void* block = SX3Resource_AllocBlock(this, file, 0xB, "particletex");
                    m_pendingRequests++;
                    RequestRead((const char*)level->m_path, level, file->m_offset, block, file->m_size,
                                (void*)SX3ResourceManager_RequestDone, NULL, 0);
                    SX3PendingLoad* pending = m_pendingLoads.AddTail("preloadfile4");
                    pending->m_hash = hash;
                    pending->m_result = block;
                    pending->m_04 = 4;
                }
            }
        } while (--count);
    }
    sprintf(path, "levels\\%s.3d2_%d", level->m_name, 0x3F);
    u32 hash = Hash_String(path);
    SX3LevelFile* file = level->FindFile(hash);
    if (file != NULL)
        RimTrace("RESMAN: Loading %s...\n", path);
    void* block = SX3Resource_AllocBlock(this, file, 4, "3d2file");
    m_pendingRequests++;
    RequestRead((const char*)level->m_path, level, file->m_offset, block, file->m_size, (void*)SX3ResourceManager_GeometryLoaded, block,
                (u32)level);
    SX3PendingLoad* pending = m_pendingLoads.AddTail("preloadfile5");
    pending->m_hash = hash;
    pending->m_result = block;
    pending->m_04 = 1;
    sprintf(path, "levels\\%s.mop_%d", level->m_name, 0x3F);
    hash = Hash_String(path);
    file = level->FindFile(hash);
    if (file != NULL)
        RimTrace("RESMAN: Loading %s...\n", path);
    block = SX3Resource_AllocBlock(this, file, 5, "mop_static");
    m_pendingRequests++;
    RequestRead((const char*)level->m_path, level, file->m_offset, block, file->m_size, (void*)SX3ResourceManager_RequestDone, NULL, 0);
    pending = m_pendingLoads.AddTail("preloadfile6");
    pending->m_hash = hash;
    pending->m_result = block;
    pending->m_04 = 2;
    if (*(s32*)(g_resDebugSettings_002EF594 + 0x2EC) != 0) {
        sprintf(path, "levels\\%s.rmp_%d", level->m_name, 5);
        hash = Hash_String(path);
        file = level->FindFile(hash);
        if (file != NULL)
            RimTrace("RESMAN: Loading %s...\n", path);
        SXAlloc_SkipNextClear();
        block = g_pfnMemAlign(0x40, file->m_size, "rimpack");
        m_pendingRequests++;
        RequestRead((const char*)level->m_path, level, file->m_offset, block, file->m_size, (void*)SX3ResourceManager_RequestDone, NULL,
                    0);
        pending = m_pendingLoads.AddTail("preloadfile7");
        pending->m_hash = hash;
        pending->m_result = block;
        pending->m_04 = 3;
    }
    level->m_6C |= 4;
}

// Loads the default dialog lines of an AI actor's (kind 10) voices that are not
// loaded yet: while streaming from the level's memory map ("Sound<file>", in the
// background, each voice once: g_loadingVoices), else (or when the file is not
// in the map) blocking through the dialog manager. A file whose size is neither
// a multiple of 64 nor of a line (0x14) is skipped. Returns 1.
// PON_TEST: args=0x40100000,{0|0x40200000} ret=int poke=0x40100028:{10|10|3} poke=0x4010002C:4 seeds=128
// PON_TEST: stub=0x00083242:1 out=0x00083242:2:{1|2} out=0x00083242:1@0:{3|0x42} out=0x00083242:1@4:5
// PON_TEST: stub=0x00148B11:{0|1|0} poke=0x002EEC64:{0|1|1} stub=0x0014A1A0:{0|0x40300000|0x40300000}
// PON_TEST: poke=0x40300004:0x1000 poke=0x40300008:{0x400|0x28|0x13} poke=0x002D86F8:{0|1}
// PON_TEST: stub=0x0014B2B4:{1} out=0x0014B2B4:1:{-1|-1|2} stub=0x0014C2CD:{0|1|1} poke=0x0030FDE8:0x40400000
// PON_TEST: execute=0x001FA320
PON_FUNC(0x0014DD0F) s32 SX3ResourceManager_LoadActorVoices(u8* actor, SX3Level* level) {
    char path[0x40];
    s32 voices[8];
    u32 count;
    if (*(s32*)(actor + 0x28) != 10)
        return 1;
    count = 0;
    CDialogMan* dialog = CDialogMan::GetInstance();
    AI_GetVoicesOfType(*(s32*)(actor + 0x2C), voices, (s32*)&count);
    s32* voice = voices;
    for (u32 i = 0; i < count; i++, voice++) {
        s32 id = *voice;
        if (dialog->IsVoiceLoaded(id) == 1)
            continue;
        if (g_streaming_002EEC64 != 0 && level != NULL) {
            sprintf(path, "Sound%s", strrchr(g_resVoiceFiles_002AA188[id], '\\'));
            StrLowerAscii_00211E30(path);
            SX3LevelFile* file = level->FindFile(Hash_String(path));
            if (file != NULL) {
                if ((file->m_size & 0x3F) && file->m_size % 0x14 != 0)
                    continue;
                s32 index = -1;
                if (!g_loadingVoices.m_isSetup)
                    g_loadingVoices.setup(DIALOG_VOICE_COUNT, 0, NULL, NULL);
                g_loadingVoices.findIndex(voice, &index, 1, -1);
                if (index != -1)
                    continue;
                RimTrace("RESMAN: Async-loading lines for %s, VoiceID %u...\n", actor + 4, *voice);
                SXAlloc_SetThreadHeap(-1, 1);
                SXAlloc_SkipNextClear();
                void* buffer = g_pfnMemAlign(0x40, file->m_size, "dialogbin");
                if (g_resourceManager->RequestRead((const char*)level->m_path, level, file->m_offset, buffer, file->m_size,
                                                   (void*)SX3ResourceManager_DialogLinesLoaded, buffer,
                                                   (*voice << 16) | (u16)file->m_size) == 1) {
                    g_resourceManager->m_pendingRequests++;
                    g_loadingVoices.append(voice, NULL);
                } else {
                    RimTrace("RESMAN:  Load failed!\n");
                }
                continue;
            }
            id = *voice;
        }
        RimTrace("RESMAN: Block-loading lines for %s, VoiceID %u...\n", actor + 4, id);
        dialog->loadLines(*voice);
    }
    return 1;
}

// Loads a level ("<name>.lvl"): its 0x80-byte header (a level struct is reused
// when the same file was preloaded), the file table, the stream data (".hdr_5")
// and the memory map (".mmp_<n>", "mmpdebug" with 0x002F2DBC), the animation
// module ("animation\chicken2.asb_40") once, a reference on the start region's
// Louie files; then the dialog lines of the AI actors named by the clusters.
// With `keep` only that last step runs; while reloading the files are not read.
// "ll": no loaded level (or one at 0x40200000 with the same hash), table entries stubbed.
// PON_FIXTURE ll: poke=0x4F000104:{0|0x40100000} poke=0x40100000:0 poke=0x40100008:0x40200000
// PON_FIXTURE ll: poke=0x40200054:{0x111|0x222} poke=0x4020006C:{0|4} poke=0x40200034:0x766C
// PON_FIXTURE ll: poke=0x40200068:0x40300000 poke=0x40300104:{0|2} poke=0x4030010C:0x40310000
// PON_FIXTURE ll: poke=0x40310034:{0|0x00010001|0x00020002|0x00010000} poke=0x40310048:0x40320000 poke=0x403100A8:1
// PON_FIXTURE ll: poke=0x403100BC:0x40320000 poke=0x4031006C:0x40330000 poke=0x403100E0:0
// PON_FIXTURE ll: poke=0x40320000:0x6361 poke=0x40320020:0x6362
// PON_FIXTURE ll: poke=0x002EEC54:0x40400000 poke=0x40400110:{0|2|1} poke=0x40400154:0x40410000
// PON_FIXTURE ll: poke=0x40410048:{0x40420000|0} poke=0x40410028:{10|3} poke=0x404100AC:0x40420100 poke=0x4041008C:10
// PON_FIXTURE ll: poke=0x40420000:0x616E poke=0x40420100:0x626E
// PON_TEST: conv=thiscall args=str:levels\a.lvl,{0|0|1} ret=ptr use=ll seeds=192 poke=0x4F000100:0x002AB728
// PON_TEST: stub=0x0004C8F1:{0x111} poke=0x4F00013B:{0|0|1} poke=0x002EEC64:{0|1} poke=0x0030B75C:{0|0|1}
// PON_TEST: poke=0x002EFB04:0x7C100000 stub=0x7C100000:{0x40200000|0x40500000|0x40510000|0x40520000}
// PON_TEST: stub=0x000C1513:{0x40600000} poke=0x4060001C:{0x40610000|0x40620000} poke=0x40610000:0x61 poke=0x40620000:0
// PON_TEST: poke=0x40600024:0x8000 stub=0x0014A1A0:{0x40700000|0|0x40700000} poke=0x40700004:0x100 poke=0x40700008:0x200
// PON_TEST: stub=0x001572E0:{-1|0x40} stub=0x0014AC4E:{0x40800000} poke=0x40800038:{0|1|2} poke=0x4080003C:0x40810000
// PON_TEST: poke=0x40810000:0x40310000 poke=0x40810004:0x40310074 poke=0x40330000:0x6C61
// PON_TEST: stub=0x00046603:{0x1000|0x100000} poke=0x40520004:0 poke=0x4052000C:0x200
// PON_TEST: stub=0x0014ACC9:{0|0x40900000} stub=0x00046D5B:{0|0x40A00000} stub=0x001FA490:{0|1} stub=0x0014B7B0:{0x40300000}
// PON_TEST: poke=0x002EB708:0x40B00000 stub=0x00046552:{0|1} execute=0x001FB120,0x001FA1D0,0x001FA2C8
PON_FUNC(0x0014E0CC) SX3Level* SX3ResourceManager::LoadLevel(const char* name, bool keep) {
    char path[0x80];
    char mapPath[0x100];
    m_diskPriority = 8;
    u32 hash = Hash_String(name);
    SX3Level* level;
    for (SULinkNode<SX3Level*>* node = m_levels.m_head; node != NULL; node = node->m_next) {
        level = node->m_data;
        if (level->m_hash == hash) {
            if (!(level->m_6C & 4))
                return level;
            goto found;
        }
    }
    SXAlloc_SkipNextClear();
    level = (SX3Level*)g_pfnMemAlign(0x40, sizeof(SX3Level), "SX3Level");
    m_levels.AddTailValue(level, "LevelList");
found:
    m_level = level;
    if (!keep) {
        u8* info;
        if (m_reloading) {
            info = Level_GetInfo_000C1513(g_resGamePointers_002EEC54, level->m_level, level->m_loadPoint, 0);
        } else {
            const char* file = File_FullPath_00156FFD(name);
            s32 handle = -1;
            u32 offset = 0;
            if (g_streaming_002EEC64 != 0) {
                CDiskManFront::getInstance()->captureFileBatch(file, 1, 1, &handle, &offset);
                CDiskManFront::getInstance()->requestReadBatch(m_diskPriority, handle, offset, 0, level, sizeof(SX3Level), 0, NULL,
                                                               NULL, 0, NULL);
            } else {
                CDiskManFront::getInstance()->requestRead(m_diskPriority, file, 0, 0, level, sizeof(SX3Level), 0, NULL, NULL, 0, NULL, 1,
                                                          1);
            }
            level->m_hash = hash;
            level->m_level = *(s32*)((u8*)g_resGamePointers_002EEC54 + 0x120);
            level->m_loadPoint = *(s32*)((u8*)g_resGamePointers_002EEC54 + 0x124);
            level->m_diskFile = handle;
            level->m_streamData = NULL;
            level->m_diskOffset = offset;
            info = Level_GetInfo_000C1513(g_resGamePointers_002EEC54, level->m_level, level->m_loadPoint, 0);
            level->m_path = (char*)g_pfnAlloc(strlen(file) + 1, "lvlfilename");
            strcpy(level->m_path, file);
            u32 size = SX3Resource_Align64(level->m_fileCount << 4);
            SXAlloc_SkipNextClear();
            level->m_files = (SX3LevelFile*)g_pfnMemAlign(0x40, size, "SX3LevelFiles");
            RequestRead(file, level, sizeof(SX3Level), level->m_files, size, NULL, NULL, 0);
            sprintf(path, "levels\\%s.hdr_%d", level->m_name, 5);
            SX3LevelFile* header = level->FindFile(Hash_String(path));
            SX3StreamData* data = m_streamData.AddTail("StreamDataList");
            SXAlloc_SkipNextClear();
            data->m_data = (u32*)g_pfnMemAlign(0x40, header->m_size, "streamdatahdr");
            strcpy(data->m_name, path);
            char* dot = strchr(data->m_name, '.');
            if (dot != NULL)
                *dot = 0;
            RequestRead(file, level, header->m_offset, data->m_data, header->m_size, NULL, NULL, 0);
            SX3StreamData_Setup(data);
            level->m_streamData = data;
            strcpy(mapPath, name);
            char* extension = strchr(mapPath, '.');
            sprintf(extension + 1, SXAlloc_Get2F2DBC() ? "mmpdebug_%d" : "mmp_%d", level->m_mapVersion);
            const char* mapFile = File_FullPath_00156FFD(mapPath);
            s32 mapSize = File_GetSize_001572E0(mapFile, true);
            if (mapSize >= 0) {
                SXAlloc_SkipNextClear();
                level->m_streamData->m_memoryMap = (SX3MemoryMap*)g_pfnMemAlign(0x40, mapSize, "memoryMapFile");
                CDiskManFront::getInstance()->requestRead(m_diskPriority, mapFile, 0, 0, level->m_streamData->m_memoryMap, mapSize, 0,
                                                          NULL, NULL, 0, NULL, 1, 1);
                SX3MemoryMap_Relocate(level->m_streamData->m_memoryMap);
                s32 capacity = SXAlloc_GetHeap1C(m_heap);
                if ((s32)(((u32*)level->m_streamData->m_memoryMap)[3] + *(u32*)(info + 0x24) + 0x40) > capacity)
                    SXAlloc_GetHeap1C(m_heap);
                if (m_heap != 4)
                    SXAlloc_Reserve_0004682F(((u32*)level->m_streamData->m_memoryMap)[3], *(u32*)(info + 0x24));
            } else {
                level->m_streamData->m_memoryMap = NULL;
            }
        }
        SX3StreamRegion* region = GetStartRegion(level->m_streamData);
        if (g_resGamePointers_002EEC54->m_160 == NULL && **(char**)(info + 0x1C) != 0 && g_allModules_0030B75C == 0) {
            sprintf(path, "animation\\chicken2.asb_%d", 0x28);
            SX3LevelFile* file = level->FindFile(Hash_String(path));
            if (file != NULL)
                RimTrace("RESMAN: Loading %s...\n", path);
            void* data = SX3Resource_AllocBlock(this, file, 8, "asbfile");
            RequestRead(level->m_path, level, file->m_offset, data, file->m_size, NULL, NULL, 0);
            g_resGamePointers_002EEC54->m_160 = new (SX3RESMAN_FILE, 0x2D6) ResModuleList("chicken2:", data);
        }
        if (!m_reloading) {
            SX3StreamCluster** clusters = region->m_clusters;
            for (u32 c = 0; c < region->m_clusterCount; c++) {
                SX3StreamCluster* cluster = *clusters++;
                char* louie = (char*)cluster->m_6C;
                if (louie == NULL)
                    continue;
                for (s32 i = 0; i < cluster->m_count36; i++, louie += 0x40) {
                    SX3FileResource* resource = FindFile(Hash_String(louie), NULL);
                    if (resource != NULL)
                        resource->m_kind++;
                }
            }
        }
    }
    SX3StreamData* data = level->m_streamData;
    SX3StreamCluster* clusters = data->m_clusters;
    ResActorSlot* slot = g_resGamePointers_002EEC54->m_actorSlots;
    for (s32 i = 0; i < g_resGamePointers_002EEC54->m_actorSlotCount; i++, slot++) {
        if (slot->m_models[0] != NULL)
            StrLowerAscii_00211E30(slot->m_models[0]->m_path);
    }
    for (u32 c = 0; c < data->m_clusterCount; c++) {
        SX3StreamCluster* cluster = &clusters[c];
        char* actor = cluster->m_actors;
        for (s32 i = 0; i < cluster->m_actorCount; i++, actor += 0x20) {
            ResActorSlot* s = g_resGamePointers_002EEC54->m_actorSlots;
            for (s32 j = 0; j < g_resGamePointers_002EEC54->m_actorSlotCount; j++, s++) {
                ResActorModel* model = s->m_models[0];
                if (model != NULL && *(s32*)((u8*)s + 0x28) == 10 && strstr(model->m_path, actor) != NULL) {
                    SX3ResourceManager_LoadActorVoices((u8*)s, level);
                    break;
                }
            }
        }
    }
    return level;
}

// ---- the frame update ----------------------------------------------------------------------------

// Fired triggers of a list (the region load / unload loops of Update): "from rim"
// triggers (0x4000000) always, others when enabled and the player is inside.
static inline __attribute__((always_inline)) bool SX3Trigger_Fired(ResZoneTrigger* trigger, void* player, u8* fromRim) {
    u32 state = trigger->m_state;
    *fromRim = (state >> 26) & 1;
    if (!(state & 0x4000000)) {
        if (state & 0x200)
            return false;
        if (!Rim_IsActorInTrigger_0012A113(player, trigger))
            return false;
    }
    return true;
}

// Re-arms fired triggers (0x2000; RIM state 0x4000000 cleared; a one-shot
// trigger, 0x20000000, is switched off).
static inline __attribute__((always_inline)) void SX3Triggers_Rearm(void** triggers, s32 count) {
    for (s32 i = 0; i < count; i++) {
        ResZoneTrigger* trigger = (ResZoneTrigger*)*triggers++;
        u32 state = trigger->m_state;
        if (state & 0x2000) {
            state &= 0xFBFFDFFF;
            trigger->m_state = state;
            if (state & 0x20000000)
                trigger->m_state = state | 0x200;
        }
    }
}

// Per frame: active regions whose clusters have all arrived are finished (their
// sounds loaded, their background chunks shown); load / unload triggers queue or
// unload regions (an unload is completed with force on the next frame: m_13C);
// queued regions are loaded and fired triggers re-armed.
// "upd": player 0x40100000; active region node 0x40200000 -> region 0x40300000 (clusters
// 0x40400000 / +0x100); stream data node 0x40500000 whose regions (0x40600000, two) have
// triggers 0x40700000.. (pointer arrays at 0x40800000..).
// PON_FIXTURE upd: poke=0x002EEC54:0x40000000 poke=0x40000144:{0x40100000|0x40100000|0x40100000|0} poke=0x401001A0:{1|1|1|0}
// PON_FIXTURE upd: poke=0x4F000140:{0x40200000|0} poke=0x40200000:0 poke=0x40200008:{0x40300000|0}
// PON_FIXTURE upd: poke=0x40300020:{0x10|0|0x13} poke=0x40300038:{2|1|0} poke=0x4030003C:0x40310000
// PON_FIXTURE upd: poke=0x40310000:0x40400000 poke=0x40310004:0x40400100 poke=0x40400064:{0|0|1|0x10000}
// PON_FIXTURE upd: poke=0x40400164:0 poke=0x40400024:{1|0|2|3} poke=0x40400038:0x40410000 poke=0x4040005C:0x40420000
// PON_FIXTURE upd: poke=0x40410040:0x63
// PON_FIXTURE upd: poke=0x40400124:0 poke=0x4040015C:0x40420000 poke=0x40410000:0x61 poke=0x40410020:0x62
// PON_FIXTURE upd: poke=0x4042004C:{2|0} poke=0x4042009C:0x40430000 poke=0x40430010:0x62 poke=0x40430100:0x61
// PON_FIXTURE upd: poke=0x40430000:{0x200000|0x10000} poke=0x404300F0:0x200000
// PON_FIXTURE upd: poke=0x4F000114:{0x40500000|0x40500000|0} poke=0x40500000:{0|0x40510000} poke=0x4050011C:0x40420000
// PON_FIXTURE upd: poke=0x40510000:0 poke=0x4051011C:0 poke=0x40510110:0
// PON_FIXTURE upd: poke=0x40500110:{2|2|1|0} poke=0x40500118:0x40600000
// PON_FIXTURE upd: poke=0x40600020:{0|4|8|0xC} poke=0x40600024:{0x00010002|0x00020001|0} poke=0x40600028:0x40800000 poke=0x40600030:0x40800100
// PON_FIXTURE upd: poke=0x40600074:{8|4|0} poke=0x40600078:{0x00010001|0} poke=0x4060007C:0x40800200 poke=0x40600084:0x40800300
// PON_FIXTURE upd: poke=0x40800000:0x40700000 poke=0x40800004:0x40700100 poke=0x40800100:0x40700200 poke=0x40800104:0x40700300
// PON_FIXTURE upd: poke=0x40800200:0x40700100 poke=0x40800300:0x40700300
// PON_FIXTURE upd: poke=0x40700030:{0|0x200|0x4000000|0x2000|0x22002000} poke=0x40700130:{0x2000|0|0x4002000}
// PON_FIXTURE upd: poke=0x40700230:{0x4000000|0x2000|0x20002000} poke=0x40700330:{0x200|0|0x2000|0x20002000}
// PON_TEST: conv=thiscall ret=void use=upd seeds=768 poke=0x4F000100:0x002AB728 poke=0x002EEC64:{0|1|1|1|2}
// PON_TEST: poke=0x4F000138:{0|0x100} poke=0x4F00023C:{0|0|0|1|2} poke=0x4F000174:{0|0|1} poke=0x4F000150:{0|0x40900000}
// PON_TEST: poke=0x40900000:0 stub=0x0012A113:{0|1} stub=0x0014D1AE:{0|0|1}
PON_FUNC(0x0014ECBF) void SX3ResourceManager::Update() {
    if (g_streaming_002EEC64 == 2)
        return;
    ResGamePointers* gp = g_resGamePointers_002EEC54;
    if (gp == NULL)
        return;
    u8* player = *(u8**)((u8*)gp + 0x144);
    if (player == NULL || *(u32*)(player + 0x1A0) == 0)
        return;
    for (SULinkNode<SX3StreamRegion*>* node = m_activeRegions.m_head; node != NULL;) {
        SX3StreamRegion* region = node->m_data;
        node = node->m_next;
        if (region == NULL || !(region->m_flags & 0x10))
            continue;
        u32 clusters = region->m_clusterCount;
        u32 done = 0;
        SX3StreamCluster** cluster = region->m_clusters;
        for (; done < region->m_clusterCount; done++) {
            SX3StreamCluster* c = *cluster++;
            if (((u16*)&c->m_64)[0] != 0 || ((u16*)&c->m_64)[1] != 0)
                break;
        }
        if (done != clusters)
            continue;
        RimTrace("RESMAN: %s has finished loading all background/actors, time %d\n", region, g_np3Ticker_0030ACE4.getTime());
        cluster = region->m_clusters;
        for (u32 i = 0; i < region->m_clusterCount; i++) {
            SX3StreamCluster* c = *cluster++;
            if (!m_busy && m_74 == 0)
                LoadClusterSound((void*)"donthaveit", c, c->m_5C);
            char* chunk = c->m_chunks;
            for (s32 k = 0; k < c->m_chunkCount; k++, chunk += 0x20) {
                ResLevelGeometry* g = (ResLevelGeometry*)c->m_5C;
                ResZone* zone = g->m_zones;
                s32 zones = g->m_zoneCount;
                for (s32 z = 0; z < zones; z++, zone++) {
                    if (_stricmp((char*)zone + 0x10, chunk) == 0) {
                        *(u32*)zone = (*(u32*)zone & 0xFFDFFFFF) | 0x10000;
                        break;
                    }
                }
            }
        }
        region->m_flags &= ~0x10;
    }
    player = *(u8**)((u8*)g_resGamePointers_002EEC54 + 0x144);
    if (m_13C == 0) {
        for (SULinkNode<SX3StreamData>* node = m_streamData.m_head; node != NULL;) {
            SX3StreamData* data = &node->m_data;
            node = node->m_next;
            if (data->m_geometry == NULL)
                continue;
            SX3StreamRegion* region = data->m_regions;
            for (u32 r = 0; r < data->m_regionCount; r++, region++) {
                void** triggers = region->m_loadTriggers;
                for (s32 t = 0; t < region->m_loadTriggerCount; t++) {
                    ResZoneTrigger* trigger = (ResZoneTrigger*)*triggers++;
                    u8 fromRim;
                    if (!SX3Trigger_Fired(trigger, player, &fromRim))
                        continue;
                    RimTrace("RESMAN: \"%s\" 0x%x triggered load of \"%s\" %s", trigger, trigger->m_handle, region,
                             fromRim ? "from rim\n" : "by player\n");
                    ((u8*)&trigger->m_state)[1] |= 0x20;
                    QueueRegion(region, 0);
                }
            }
        }
        u8 unloaded = 0;
        for (SULinkNode<SX3StreamData>* node = m_streamData.m_head; node != NULL;) {
            SX3StreamData* data = &node->m_data;
            node = node->m_next;
            if (data->m_geometry == NULL)
                continue;
            SX3StreamRegion* region = data->m_regions;
            for (u32 r = 0; r < data->m_regionCount; r++, region++) {
                void** triggers = region->m_unloadTriggers;
                for (s32 t = 0; t < region->m_unloadTriggerCount; t++) {
                    ResZoneTrigger* trigger = (ResZoneTrigger*)*triggers++;
                    u8 fromRim;
                    if (!SX3Trigger_Fired(trigger, player, &fromRim))
                        continue;
                    RimTrace("RESMAN: \"%s\" 0x%x triggered unload of \"%s\" %s", trigger, trigger->m_handle, region,
                             fromRim ? "from rim\n" : "by player\n");
                    ((u8*)&trigger->m_state)[1] |= 0x20;
                    if (UnLoadRegion(region, false))
                        unloaded = 1;
                }
            }
        }
        if (unloaded)
            m_13C = 1;
    } else if (m_13C == 1) {
        SULinkNode<SX3StreamData>* node = m_streamData.m_head;
        while (node != NULL) {
            SX3StreamData* data = &node->m_data;
            node = node->m_next;
            if (data->m_geometry == NULL)
                continue;
            SX3StreamRegion* region = data->m_regions;
            for (u32 r = 0; r < data->m_regionCount; r++, region++) {
                if (region->m_flags & 8)
                    UnLoadRegion(region, true);
            }
        }
        m_13C = 0;
    }
    if (m_13C == 0) {
        for (SULinkNode<SX3StreamData>* node = m_streamData.m_head; node != NULL;) {
            SX3StreamData* data = &node->m_data;
            node = node->m_next;
            if (data->m_geometry == NULL)
                continue;
            SX3StreamRegion* region = data->m_regions;
            for (u32 r = 0; r < data->m_regionCount; r++, region++) {
                if (region->m_flags & 4)
                    LoadRegion(data, region, data->m_geometry);
                SX3Triggers_Rearm(region->m_loadTriggers, region->m_loadTriggerCount);
                SX3Triggers_Rearm(region->m_unloadTriggers, region->m_unloadTriggerCount);
            }
        }
    }
    // An empty walk over the active clusters (streaming mode 1) is left in the
    // original; it has no effect.
}

// ---- loading a level ---------------------------------------------------------------------------

// Loads a level and the resources its start region needs, blocking: the level
// (LoadLevel), per start-region cluster its particle WADs and texture library
// and its Louie files (registered as streamed files, with their texture
// libraries), the geometry (".3d2_63", handed to the level loader 0x000C43E0),
// collision (".mop_63"), the RIM pack; then the regions are queued / loaded, the
// requests and the start clusters' sounds waited for and the triggers resolved.
// While reloading the preloaded blocks are taken over instead. A level already
// loaded (flag 1) is only reused: while busy, clusters outside its start region
// are unloaded and the others kept (8). With `keep` only LoadLevel runs.
// "ld": no loaded level or a loaded one (0x40200000, flag 1) with the name's hash;
// LoadLevel stubbed to that level; start region 0x40300000 with one or two clusters.
// PON_FIXTURE ld: poke=0x4F000104:{0|0x40100000} poke=0x40100000:0 poke=0x40100008:0x40200000
// PON_FIXTURE ld: poke=0x40200054:{0x111|0x222} poke=0x4020006C:{1|0|5} poke=0x40200034:0x766C
// PON_FIXTURE ld: poke=0x40200068:0x40210000 poke=0x40200070:{0|0x40220000} poke=0x4020005C:0x40230000
// PON_FIXTURE ld: poke=0x40210108:{0|1|2} poke=0x40210110:0x40240000 poke=0x40240020:{0|2} poke=0x40240074:{2|0}
// PON_FIXTURE ld: poke=0x40300038:{0|1|2} poke=0x4030003C:0x40310000 poke=0x40310000:0x40400000 poke=0x40310004:0x40400100
// PON_FIXTURE ld: poke=0x40400030:{0|1|2} poke=0x40400036:{0|1|2} poke=0x40400040:{0|0x40410000} poke=0x4040006C:0x40420000
// PON_FIXTURE ld: poke=0x40400130:0 poke=0x40400136:{1|0} poke=0x40400140:0 poke=0x4040016C:0x40420000
// PON_FIXTURE ld: poke=0x40410000:0x6170 poke=0x40420000:0x6C61 poke=0x40420040:0x6C62
// PON_FIXTURE ld: poke=0x4F000178:{0|0x40500000} poke=0x40500000:{0|0x40500100} poke=0x40500100:0
// PON_FIXTURE ld: poke=0x40500008:0x40400000 poke=0x40500108:0x40600000
// PON_TEST: conv=thiscall args=str:levels\a.lvl,{0|0|1} ret=ptr use=ld seeds=256 poke=0x4F000100:0x002AB728
// PON_TEST: stub=0x0004C8F1:{0x111|0x333} stub=0x0014E0CC:{0x40200000} poke=0x4F000139:{0|1|0} poke=0x4F00013B:{0|0|1}
// PON_TEST: poke=0x002EF594:0x40700000 poke=0x407002DC:{0|1|1} poke=0x407002E8:{0|1|1} poke=0x407002EC:{0|1}
// PON_TEST: stub=0x0014AC4E:{0x40300000} stub=0x0014A1A0:{0x40800000|0|0x40800000} poke=0x40800004:0x100 poke=0x40800008:0x200
// PON_TEST: stub=0x0014ACC9:{0|0|0x40900000} stub=0x0014BFEE:{0x40A00000} stub=0x0014A307:{0|0x1000}
// PON_TEST: poke=0x002EEC54:0x40B00000 poke=0x40B0013C:0x40C00000 poke=0x40C00058:{0|2} poke=0x40C000A4:0x40D00000
// PON_TEST: poke=0x002EEC64:{0|1|2} poke=0x4F000128:3 poke=0x002EFB0C:0x7C100000 poke=0x0030F7A0:0
// PON_TEST: stub=0x00046D5B:{0x40E00000} poke=0x002EFB4C:0x40F00000 stub=0x0014B6C1:{0|0x41000000}
PON_FUNC(0x0014F196) SX3Level* SX3ResourceManager::Load(const char* name, bool keep) {
    char path[0x80];
    g_levelLoaded_0033EBE0 = 0;
    RimTrace("RESMAN: Loading %s\n", name);
    m_34 = 0;
    u32 hash = Hash_String(name);
    SX3Level* level;
    for (SULinkNode<SX3Level*>* node = m_levels.m_head; node != NULL;) {
        level = node->m_data;
        node = node->m_next;
        if (level->m_hash == hash && (level->m_6C & 1)) {
            if (!m_busy) {
                m_34 = 0;
                goto done;
            }
            SX3StreamRegion* start = GetStartRegion(level->m_streamData);
            RimTrace("RESMAN: Reloading into %s\n", start);
            for (SULinkNode<SX3ClusterRef>* ref = m_clusters.m_head; ref != NULL;) {
                SX3StreamCluster* cluster = ref->m_data.m_cluster;
                ref = ref->m_next;
                u32 count = start->m_clusterCount;
                u32 i = 0;
                SX3StreamCluster** clusters = start->m_clusters;
                for (; i < count; i++) {
                    if (*clusters++ == cluster)
                        break;
                }
                if (i == count) {
                    cluster->m_refCount = 1;
                    UnLoadCluster(cluster, true);
                } else {
                    cluster->m_flags |= 8;
                }
            }
            goto loaded;
        }
    }
    level = LoadLevel(name, keep);
loaded:
    if (!keep) {
        SX3StreamData* data = level->m_streamData;
        SX3StreamRegion* region = GetStartRegion(data);
        SX3StreamCluster** clusters = region->m_clusters;
        for (u32 c = 0; c < region->m_clusterCount; c++) {
            SX3StreamCluster* cluster = *clusters++;
            RimTrace("RESMAN: Loading %s...\n", cluster);
            if (*(s32*)(g_resDebugSettings_002EF594 + 0x2DC) != 0) {
                if (m_reloading) {
                    if (level->m_particles != NULL && cluster->m_40 != NULL) {
                        void* textures = TakePendingLoadBy04(4);
                        level->m_particles->m_textures =
                            (SX3ParticleTextures*)SX3MaterialLibrary_Create_000A9277(Platform_Id_000D778F());
                        ((ResMaterialLibrary*)level->m_particles->m_textures)->LoadFromData_000A8E30(0, textures);
                    }
                } else {
                    char* particles = (char*)cluster->m_40;
                    for (s32 i = 0; i < cluster->m_count30; i++, particles += 0x40) {
                        if (m_busy)
                            continue;
                        if (level->m_particles == NULL) {
                            level->m_particles = (SX3LevelParticles*)operator new(0x10, SX3RESMAN_FILE, 0x3EB);
                            NP3_NameAllocation_00023ECD(level->m_particles, "particlemem");
                        }
                        sprintf(path, "particles\\%s.wad", particles);
                        SX3LevelFile* file = level->FindFile(Hash_String(path));
                        if (file != NULL)
                            RimTrace("RESMAN: Loading %s...\n", path);
                        level->m_particles->m_wad = SX3Resource_AllocBlock(this, file, 0xC, "particlewad");
                        RequestRead(level->m_path, level, file->m_offset, level->m_particles->m_wad, file->m_size, NULL, NULL, 0);
                        sprintf(path, "particles\\%s_sw.wad", particles, 7);
                        file = level->FindFile(Hash_String(path));
                        if (file != NULL)
                            RimTrace("RESMAN: Loading %s...\n", path);
                        level->m_particles->m_spaceWarpWad = SX3Resource_AllocBlock(this, file, 0xC, "particlewadsw");
                        RequestRead(level->m_path, level, file->m_offset, level->m_particles->m_spaceWarpWad, file->m_size, NULL,
                                    NULL, 0);
                        sprintf(path, "particles\\%s_tex.mlb_sox%d", particles, 7);
                        level->m_particles->m_textures =
                            (SX3ParticleTextures*)((ResLibraryLoader*)this)->LoadMaterials_0016B321(path, 1, 0x4000);
                        Particles_SetTextures_001662DA(level->m_particles->m_textures);
                    }
                }
            }
            if (*(s32*)(g_resDebugSettings_002EF594 + 0x2E8) != 0 && cluster->m_count36 != 0) {
                char* louie = (char*)cluster->m_6C;
                for (s32 i = 0; i < cluster->m_count36; i++, louie += 0x40) {
                    u32 key = Hash_String(louie);
                    if (FindFile(key, NULL) != NULL)
                        continue;
                    sprintf(path, "louie\\%s.lou", louie);
                    u32 fileHash = Hash_String(path);
                    SX3LevelFile* file = level->FindFile(fileHash);
                    if (file != NULL)
                        RimTrace("RESMAN: Loading %s...\n", path);
                    SX3FileResource* resource = AddFile(key);
                    if (m_reloading) {
                        resource->m_data = (u8*)TakePendingLoad(fileHash);
                    } else {
                        SXAlloc_SetThreadHeap(0, 0);
                        SXAlloc_SkipNextClear();
                        resource->m_data = (u8*)g_pfnMemAlign(0x40, file->m_size, "louiefile");
                        SXAlloc_SetThreadHeap(-1, 1);
                        RequestRead(level->m_path, level, file->m_offset, resource->m_data, file->m_size, NULL, NULL, 0);
                    }
                    resource->m_size = file->m_size;
                    sprintf(path, "louie\\%s.mib_lep%d", louie, 0x1C);
                    if (level->FindFile(Hash_String(path)) != NULL) {
                        RimTrace("RESMAN: Loading %s...\n", path);
                        ResMaterialLibrary* library = SX3MaterialLibrary_Create_000A9277(Platform_Id_000D778F());
                        resource->m_object = (SX3FileObject*)library;
                        library->LoadFromFile_000A8E2B(path);
                    } else {
                        sprintf(path, "louie\\%s.msb_lep%d", louie, 0x1C);
                        u32 textureHash = Hash_String(path);
                        file = level->FindFile(textureHash);
                        if (file == NULL)
                            goto louie;
                        void* textures;
                        if (m_reloading) {
                            textures = TakePendingLoad(textureHash);
                        } else {
                            RimTrace("RESMAN: Loading %s...\n", path);
                            textures = SX3Resource_AllocBlock(this, file, 0xB, "louietex");
                            RequestRead(level->m_path, level, file->m_offset, textures, file->m_size, NULL, NULL, 0);
                        }
                        ResMaterialLibrary* library = SX3MaterialLibrary_Create_000A9277(Platform_Id_000D778F());
                        resource->m_object = (SX3FileObject*)library;
                        library->LoadFromData_000A8E30(0, textures);
                    }
                    resource->m_ownsObject = 1;
                louie:
                    g_resLouieManager_002EFB4C->LoadFileByName_0014592A(louie);
                    if (resource->m_data != NULL) {
                        g_pfnFree(resource->m_data);
                        resource->m_data = NULL;
                    }
                }
            }
        }
        if (m_reloading) {
            Level_Load_000C43E0(name, 1, false, 0, true, TakePendingLoadBy04(1), true);
        } else {
            sprintf(path, "levels\\%s.3d2_%d", level->m_name, 0x3F);
            SX3LevelFile* file = level->FindFile(Hash_String(path));
            if (file != NULL)
                RimTrace("RESMAN: Loading %s...\n", path);
            void* geometry;
            if (m_busy)
                geometry = g_resGamePointers_002EEC54->m_geometry;
            else
                geometry = SX3Resource_AllocBlock(this, file, 4, "3d2file");
            RequestRead(level->m_path, level, file->m_offset, geometry, file->m_size, NULL, NULL, 0);
            Level_Load_000C43E0(name, 1, false, 0, true, geometry, false);
        }
        *(u32*)((u8*)g_resGamePointers_002EEC54->m_geometry + 0xC0) |= 4;
        for (s32 i = 0; i < g_resGamePointers_002EEC54->m_geometry->m_groupCount; i++)
            *(u32*)&g_resGamePointers_002EEC54->m_geometry->m_groups[i].m_BC = 0;
        if (m_reloading) {
            *(void**)((u8*)g_resGamePointers_002EEC54->m_geometry + 0xE0) = TakePendingLoadBy04(2);
        } else {
            sprintf(path, "levels\\%s.mop_%d", level->m_name, 0x3F);
            SX3LevelFile* file = level->FindFile(Hash_String(path));
            if (file != NULL)
                RimTrace("RESMAN: Loading %s...\n", path);
            void* collision = SX3Resource_AllocBlock(this, file, 5, "mop_static");
            RequestRead(level->m_path, level, file->m_offset, collision, file->m_size, NULL, NULL, 0);
            *(void**)((u8*)g_resGamePointers_002EEC54->m_geometry + 0xE0) = collision;
        }
        if (*(s32*)(g_resDebugSettings_002EF594 + 0x2EC) != 0) {
            if (m_reloading) {
                g_rimPack = TakePendingLoadBy04(3);
            } else {
                sprintf(path, "levels\\%s.rmp_%d", level->m_name, 5);
                SX3LevelFile* file = level->FindFile(Hash_String(path));
                if (file != NULL)
                    RimTrace("RESMAN: Loading %s...\n", path);
                SXAlloc_SkipNextClear();
                g_rimPack = g_pfnMemAlign(0x40, file->m_size, "rimpack");
                RequestRead(level->m_path, level, file->m_offset, g_rimPack, file->m_size, NULL, NULL, 0);
            }
            Level_LoadRims_000C25AE(g_resGamePointers_002EEC54->m_geometry);
            if (g_rimPack != NULL) {
                g_pfnFree(g_rimPack);
                g_rimPack = NULL;
            }
        }
        m_soundEnabled = 0;
        if (g_streaming_002EEC64 == 2) {
            SX3StreamRegion* r = data->m_regions;
            for (u32 i = 0; i < data->m_regionCount; i++, r++) {
                if (r->m_flags & 2)
                    continue;
                QueueRegion(r, i == 0);
                LoadRegion(data, r, g_resGamePointers_002EEC54->m_geometry);
            }
        } else {
            StartStreaming(NULL, g_resGamePointers_002EEC54->m_geometry, data);
        }
        RimTrace("RESMAN: waiting for %d level/actor requests...\n", m_pendingRequests);
        WaitForRequests();
        m_34 = 0;
        m_soundEnabled = 1;
        if (!m_busy) {
            SX3StreamRegion* start = GetStartRegion(level->m_streamData);
            SX3StreamCluster** startClusters = start->m_clusters;
            for (u32 i = 0; i < start->m_clusterCount; i++)
                LoadClusterSound((void*)"dontneedit", *startClusters++, g_resGamePointers_002EEC54->m_geometry);
        }
        RimTrace("RESMAN: waiting for %d sound requests...\n", m_pendingRequests);
        WaitForRequests();
        ResolveRegionTriggers(data);
        for (SULinkNode<SX3ClusterRef>* ref = m_clusters.m_head; ref != NULL; ref = ref->m_next)
            ref->m_data.m_cluster->m_flags &= ~8;
        level->m_6C |= 1;
        RimTrace("RESMAN: done loading lvl file...\n");
    }
    m_3C = m_reloading;
    m_reloading = 0;
    level->m_6C &= ~4;
done:
    g_levelLoaded_0033EBE0 = 1;
    return level;
}

// Switches to the requested level / load point (0x002EED4C / 0x002EED50):
// the same level is reloaded in place ("RESMAN: [RELOAD]": libraries released,
// the level loaded again, kept data reused), another one unloads the current
// level first (the next level's preloaded heap is given up). Returns false for
// an invalid request or when the current level is not loaded.
// "sw": level table 0x40100000 (two load points of level 0 at 0x40110000), current / target
// levels from FindLevel (stubbed), stream data nodes 0x40300000.
// PON_FIXTURE sw: poke=0x002EEC54:0x40000000 poke=0x40000180:{1|2|0} poke=0x4000018C:0x40100000
// PON_FIXTURE sw: poke=0x40100000:2 poke=0x40100008:0x40110000 poke=0x40110010:0x40120000 poke=0x40110044:0x40120100
// PON_FIXTURE sw: poke=0x40120000:0x6C2E61 poke=0x40120100:0x62
// PON_FIXTURE sw: poke=0x002EED4C:{0|0|1|-1} poke=0x002EED50:{1|0|2|5}
// PON_FIXTURE sw: poke=0x4F000114:{0|0x40300000} poke=0x40300000:0 poke=0x40300110:{2|0} poke=0x40300118:0x40310000
// PON_FIXTURE sw: poke=0x4F000104:{0|0x40400000} poke=0x40400000:{0|0x40400100} poke=0x40400100:0
// PON_FIXTURE sw: poke=0x40400008:{0x40500000|0x40600000} poke=0x40400108:0x40500000 poke=0x40500068:{0|0x40700000}
// PON_TEST: conv=thiscall ret=bool use=sw seeds=256 poke=0x4F000100:0x002AB728 poke=0x0030FDE8:0x4F000100
// PON_TEST: stub=0x0014AD29:{0x40500000|0x40500000|0x40600000|0} poke=0x002EF2E4:{0|0x7C100000}
// PON_TEST: poke=0x4F000139:{0|1} poke=0x4F000174:{0|0x40800000} poke=0x002EF594:0x40900000 poke=0x409002DC:{0|1}
// PON_TEST: poke=0x002EF39C:0x7C110000 stub=0x0014E0CC:{0|0x40A00000} poke=0x002CF220:0x40B00000
// PON_TEST: execute=0x001FA1D0,0x001FA140 out=0x000442BF:*0x4F000138:{0x100|0}
PON_FUNC(0x0014FC0E) bool SX3ResourceManager::SwitchLevel() {
    char path[0x100];
    s32 next = g_nextLevel_002EED4C;
    g_gameState_002EF238 = 3;
    if (next < 0 || next >= *(s32*)((u8*)g_resGamePointers_002EEC54 + 0x180))
        return false;
    ResLevelEntry* entry = &(*(ResLevelEntry**)((u8*)g_resGamePointers_002EEC54 + 0x18C))[next];
    s32 loadPoint = g_nextLoadPoint_002EED50;
    if (loadPoint < 0 || loadPoint >= entry->m_loadPointCount)
        return false;
    strcpy(path, entry->m_loadPoints[loadPoint].m_file);
    char* dot = strrchr(path, '.');
    if (dot != NULL)
        *dot = 0;
    sprintf(path + strlen(path), ".lvl_%d", 3);
    SX3Level* target = FindLevel(g_nextLevel_002EED4C, g_nextLoadPoint_002EED50);
    SX3Level* current = FindLevel(*(s32*)((u8*)g_resGamePointers_002EEC54 + 0x120), *(s32*)((u8*)g_resGamePointers_002EEC54 + 0x124));
    if (current == NULL)
        return false;
    WaitForRequests();
    if (g_onLevelSwitch_002EF2E4 != NULL)
        g_onLevelSwitch_002EF2E4();
    if (current != target) {
        u8* player = (u8*)g_resPlayer_002CF220;
        *(s32*)(player + 0x50) = -1;
        *(u32*)(player + 0x4C) = 0;
        player[0x54] = 0;
        m_3A = 0;
        m_busy = 0;
        m_38 = 1;
        if (m_74 != 0)
            m_heap = 4;
        SX2UnloadLevel_000442BF(1);
        if (m_74 != 0) {
            SXAlloc_46A5A();
            m_74 = 0;
            m_heap = 1;
        }
        *(s32*)((u8*)g_resGamePointers_002EEC54 + 0x124) = g_nextLoadPoint_002EED50;
        *(s32*)((u8*)g_resGamePointers_002EEC54 + 0x120) = g_nextLevel_002EED4C;
        g_nextLevel_002EED4C = -1;
        g_nextLoadPoint_002EED50 = -1;
        return true;
    }
    RimTrace("RESMAN: [RELOAD]\n");
    g_rim2FBE08_002FBE08 = 0;
    ReleaseStreamedMaterials();
    m_3A = 1;
    m_busy = 1;
    m_38 = 0;
    for (SULinkNode<SX3StreamData>* node = m_streamData.m_head; node != NULL;) {
        SX3StreamData* data = &node->m_data;
        node = node->m_next;
        for (u32 i = 0; i < data->m_regionCount; i++)
            data->m_regions[i].m_flags &= ~4;
    }
    m_activeRegions.Clear();
    SX3Level* loaded = g_resourceManager->LoadLevel(path, false);
    if (loaded != NULL) {
        RimTrace("RESMAN: level %d, loadpoint %d waiting for %d requests...\n", g_nextLevel_002EED4C, g_nextLoadPoint_002EED50,
                 m_pendingRequests);
        WaitForRequests();
    }
    SX3StreamData* data = current->m_streamData;
    if (data == NULL)
        return false;
    if (m_busy)
        SX2UnloadLevel_000442BF(0);
    if (*(s32*)(g_resDebugSettings_002EF594 + 0x2DC) != 0)
        g_particlesReset_002EF39C(0);
    if (m_busy) {
        SX2Game_CreateRimExecutors_0004293A();
        Load(path, false);
        SetParticleResources(loaded);
        if (m_busy)
            goto finished;
    }
    for (SULinkNode<SX3Level*>* node = m_levels.m_head; node != NULL;) {
        SULinkNode<SX3Level*>* level = node;
        node = node->m_next;
        if (level->m_data == current) {
            current->Release();
            m_levels.Remove(level);
            break;
        }
    }
    m_streamData.Remove((SULinkNode<SX3StreamData>*)SX3FileList_NodeOf((SU_LinkList<SX3FileResource>*)&m_streamData,
                                                                     (SX3FileResource*)data));
    loaded = g_resourceManager->LoadLevel(path, false);
    RimTrace("RESMAN: %s hasn't been streamed, performing blocking load\n", path);
    WaitForRequests();
    SX2Game_CreateRimExecutors_0004293A();
    Load(path, false);
    SetParticleResources(loaded);
finished:
    *(s32*)((u8*)g_resGamePointers_002EEC54 + 0x124) = g_nextLoadPoint_002EED50;
    *(s32*)((u8*)g_resGamePointers_002EEC54 + 0x120) = g_nextLevel_002EED4C;
    g_nextLevel_002EED4C = -1;
    g_nextLoadPoint_002EED50 = -1;
    SX2Game_ResumeFrame_00043F53(0, 0);
    m_38 = 1;
    m_busy = 0;
    return true;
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
