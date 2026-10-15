// SG_SX3ResourceManager.cpp - Z:\M3\Code\SG\SG_SX3ResourceManager.cpp (0x0016A9E0-0x0016C6A5).
//
// The platform half of the level streaming resource manager (see
// SG_SX3ResourceManager.h): the table of platform objects (what was loaded for an
// actor or a cluster), the actor (".dcs") chunk loader, the worker thread that
// loads cluster geometry, cluster materials / textures and actors from a queue of
// requests (or directly while no level has finished loading), the loading screen
// thread, and the std::deque of requests.
//
// Bounds: the file follows the render surfaces (sgRenderSurface, ending at
// 0x0016A9DF); its .rdata runs from "BGTextures" / "%s_%s.clt_%d" (0x002ADF94..)
// to "deque<T> too long" and the writeback messages (0x002AE1C8); .data 0x002E1918
// (the asynchronous texture read flag) and 0x002E1920 (the actor chunk handlers);
// BSS 0x0033EBE0-0x00340F98. SG_SXBackground.cpp follows at 0x0016C6A6.
#include "SG/SG_SX3ResourceManager.h"

#include <pon/crt.h>

#include "Matrix/Shared/General/SXCamera.h"
#include "Matrix/Shared/Rendering/SX3MaterialLibrary.h"
#include "NoisePilot3/unknown/DiskManFront.h"
#include "NoisePilot3/unknown/NP3Xapi.h"
#include "SF_FileSystem/SF_File_SXSystem.h"
#include "SF_FileSystem/SF_Serialiser.h"
#include "SU/DkStdexcept.h"
#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include "unknown/XBFile.h"

extern "C" int sprintf(char* buffer, const char* format, ...);
extern "C" char* strstr(const char* s, const char* find);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strcat(char* dst, const char* src);
extern "C" DWORD __stdcall SleepEx(DWORD milliseconds, BOOL alertable);   // XAPI 0x0017C079

// ---- externals ------------------------------------------------------------------------------
// Lower-cases ASCII letters in place (library code).
char* StrLowerAscii_00211E30(char* s);
PON_REF(0x00211E30, &StrLowerAscii_00211E30);
s32 SX3Heap_AlignUp(s32 value, s32 align);                       // SX3Heap.cpp
PON_REF(0x00047495, &SX3Heap_AlignUp);
void* SXAlloc_MemAlignInHeap(int align, u32 size, int name, int heap, s32 offset);   // SXAlloc.cpp
PON_REF(0x00046989, &SXAlloc_MemAlignInHeap);
u32 SX3Resource_Align64(u32 size);                               // SX3ResourceManager.cpp
PON_REF(0x0014A2F4, &SX3Resource_Align64);
// An empty function (folded; here it names an allocation for a debug build).
void SGRes_NameAllocation_00023ECD(void* p, const char* name);
PON_REF(0x00023ECD, &SGRes_NameAllocation_00023ECD);

// Xbox memory helpers (SG_GraphicsDevice_Xbox.cpp).
u32 XBMem_ToPhysical(u32 address);                               // 0x001608C1
u32 XBMem_ToVirtual(u32 address);                                // 0x001608CB
u8 XBMem_IsVirtual(u32 address);                                 // 0x001608D5
void SetPhysicalWriteCombine(u32 address, u32 size, u8 writeCombine);   // 0x001608A3
void sgResourceBlock_Set(u32 base, u32 size);                    // 0x00160881
PON_REF(0x001608C1, &XBMem_ToPhysical);
PON_REF(0x001608CB, &XBMem_ToVirtual);
PON_REF(0x001608D5, &XBMem_IsVirtual);
PON_REF(0x001608A3, &SetPhysicalWriteCombine);
PON_REF(0x00160881, &sgResourceBlock_Set);
// GPU memory labels (SG_GraphicsDevice.cpp).
void sgGpu_SetLabel(const char* label, int line);                // 0x00160231
void sgGpu_ResetLabel();                                         // 0x00160244
PON_REF(0x00160231, &sgGpu_SetLabel);
PON_REF(0x00160244, &sgGpu_ResetLabel);
// The disc read modes of SF_Serialiser.cpp's constants: 5 (read | binary) and 0x45.
extern const int g_sfOpenModeRead_002A0B30;
PON_REF(0x002A0B30, &g_sfOpenModeRead_002A0B30);
extern const int g_sfOpenModeRead45_002A0B40;
PON_REF(0x002A0B40, &g_sfOpenModeRead45_002A0B40);
PON_REF(0x00156FFD, &XBFile_FullPathStatic);
PON_REF(0x001572E0, &XBFile_GetSize);

// sgMaterial_Create (SG_Material.cpp): the renderer of a material.
SX3MaterialRenderer* sgMaterial_Create_001787A7(int kind, SX3Material* material);
PON_REF(0x001787A7, &sgMaterial_Create_001787A7);
// The sgTexture format of an SX3 texture format (SG_Texture.cpp).
void sgTexture_GetFormat(s32* format, s32* flags, u32 sx3Format);
PON_REF(0x0016FD57, &sgTexture_GetFormat);

// The streamed nav / chunk loader (src/unknown/SX3NavStream.cpp): a chunk handler
// table (16-byte records {tag1, tag2, handler}) and the block loaders.
typedef u32 (*SGChunkFn)(u8* data, u32 size);
struct SGChunkHandler {
    u32 m_tag1;
    u32 m_tag2;
    SGChunkFn m_handler;
    u32 m_0C;
};
PON_SIZE(SGChunkHandler, 0x10);
BOOL Nav_LoadBlock(u8* data, u32 size);                         // 0x00150016
PON_REF(0x00150016, &Nav_LoadBlock);
BOOL NavChunks_Process_0014FFA6(u8* data, u32 size, SGChunkHandler* table);
PON_REF(0x0014FFA6, &NavChunks_Process_0014FFA6);

// The loading screen (MG_Display.cpp's mgDisplayGame, 0x003126A8).
struct SGLoadingDisplay {
    void RestartLoadingScreen();                                 // 0x001587C2
    void RenderLoadingScreen();                                  // 0x001587CA
};
PON_REF(0x001587C2, &SGLoadingDisplay::RestartLoadingScreen);
PON_REF(0x001587CA, &SGLoadingDisplay::RenderLoadingScreen);
extern SGLoadingDisplay* g_sgLoadingDisplay_003126A8;
PON_REF(0x003126A8, &g_sgLoadingDisplay_003126A8);
// The graphics device (SG_GraphicsDevice.h's sgGraphicsDevice: slots 47 Clear,
// 57 BeginScene, 58 EndScene).
struct SGResColour {
    f32 r, g, b, a;
};
class SGResDevice {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10(); virtual void vf11(); virtual void vf12(); virtual void vf13(); virtual void vf14();
    virtual void vf15(); virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23(); virtual void vf24();
    virtual void vf25(); virtual void vf26(); virtual void vf27(); virtual void vf28(); virtual void vf29();
    virtual void vf30(); virtual void vf31(); virtual void vf32(); virtual void vf33(); virtual void vf34();
    virtual void vf35(); virtual void vf36(); virtual void vf37(); virtual void vf38(); virtual void vf39();
    virtual void vf40(); virtual void vf41(); virtual void vf42(); virtual void vf43(); virtual void vf44();
    virtual void vf45(); virtual void vf46();
    virtual void Clear(const SGResColour* colour, f32 depth, u32 flags);   // 47
    virtual void vf48(); virtual void vf49(); virtual void vf50(); virtual void vf51(); virtual void vf52();
    virtual void vf53(); virtual void vf54(); virtual void vf55(); virtual void vf56();
    virtual void BeginScene();                                   // 57
    virtual void EndScene();                                     // 58
};
extern SGResDevice* g_sgResDevice_003282D8;                      // sgGraphicsDevice::s_instance
PON_REF(0x003282D8, &g_sgResDevice_003282D8);
extern const SGResColour g_sgLoadingClearColour_002D6F50;
PON_REF(0x002D6F50, &g_sgLoadingClearColour_002D6F50);
extern const u32 g_sgClearAll_002AD45C;                          // 7: colour, z and stencil
PON_REF(0x002AD45C, &g_sgClearAll_002AD45C);
// A game flag word (bit 0 cleared by request 3).
extern u32 g_sgResGameFlags_002EED30;
PON_REF(0x002EED30, &g_sgResGameFlags_002EED30);

// The scene graph loaders of the background (SG_SXBackground.cpp) and of actors
// (SG_SXChar_Export.cpp).
void SG_LoadClusterBackground(sfSerialiser* s, void* pointers, void* key);   // 0x0016E162
PON_REF(0x0016E162, &SG_LoadClusterBackground);
struct SGResActorModel;
SGResActorModel* SG_LoadActorModel(sfSerialiser* s);             // 0x0016F090 (callers push a second 0)
PON_REF(0x0016F090, &SG_LoadActorModel);

// sfFileBase's destructor is inline here: the original destroys its local
// sfFileDataBlocks in place (only the unwind funclets call the out-of-line copy
// 0x000A8DAC, as in SF_File_SXSystem.cpp).
inline sfFileBase::~sfFileBase() {
    ;   // keeps the base vptr store (clang skips it in an empty body)
}

// Placement new (the exception objects of _Xlen).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// The library's pointer-vector size() (shared instance) and the render elements
// of a model (sgRenderElement: slot 2 its material, slot 3 sets it).
class SGResElement;
struct SGResLayerMaterial {      // sgMaterial_SX3LayerMaterial (SG_Material.h)
    void* m_vptr;
    u32 m_04;
    SX3Material* m_material;     // 0x08
};
struct SGResElementVector {
    u8 m_alval;
    SGResElement** m_first;      // 0x04
    SGResElement** m_last;       // 0x08
    SGResElement** m_end;        // 0x0C
    s32 size() const;            // 0x0015E4FC
};
PON_REF(0x0015E4FC, &SGResElementVector::size);
class SGResElement {
public:
    virtual void vf00();
    virtual void vf01();
    virtual SGResLayerMaterial* GetMaterial();      // 2
    virtual void SetMaterial(SX3MaterialRenderer* renderer);     // 3
    u8 m_04[0x18 - 4];
    u32 m_materialHash;          // 0x18
};
// A background or actor model: its render elements.
struct SGResActorModel {
    u32 m_00;
    SGResElementVector m_elements;   // 0x04
};

// ---- the level geometry (Level3D2 / SX3NavStream: zones 0xF0 bytes, groups 0xC0) -------------
struct SGResSectionModel {
    u8 m_00[4];
    char m_name[0xBC - 4];       // 0x04
    SGResActorModel* m_model;    // 0xBC
};
struct SGResSectionObject {
    u8 m_00[0x4D];
    u8 m_flags4D;                // 0x4D
};
struct SGResSection {            // 0x90 bytes
    u8 m_00[0x50];
    u32 m_flags;                 // 0x50
    u8 m_54[0x60 - 0x54];
    SGResSectionObject* m_60;    // 0x60
    u8 m_64[0x6C - 0x64];
    SGResSectionModel* m_object; // 0x6C
    u8 m_70[0x7C - 0x70];
    void* m_instance;            // 0x7C
    u8 m_80[0x90 - 0x80];
};
PON_SIZE(SGResSection, 0x90);
struct SGResZone {               // 0xF0 bytes
    u8 m_00[2];
    u8 m_flags;                  // 0x02: 1 loaded
    u8 m_03[0x10 - 3];
    char m_name[0x30 - 0x10];    // 0x10
    s32 m_sectionCount;          // 0x30
    u8 m_34[0x68 - 0x34];
    SGResSection* m_sections;    // 0x68
    u8 m_6C[0xF0 - 0x6C];
};
PON_SIZE(SGResZone, 0xF0);
// A geometry group's material slots (0x24 bytes).
struct SGResGroupMaterial {
    u32 m_00;
    SX3Material* m_material;     // 0x04
    u32 m_08;
    u32 m_hash;                  // 0x0C
    u8 m_10[0x24 - 0x10];
};
PON_SIZE(SGResGroupMaterial, 0x24);
struct SGResGroup {              // 0xC0 bytes
    u8 m_00[0xB4];
    s32 m_materialCount;         // 0xB4
    SGResGroupMaterial* m_materials;   // 0xB8
    void* m_master;              // 0xBC
};
PON_SIZE(SGResGroup, 0xC0);
struct SGResGeometry {
    u8 m_00[0x4C];
    s32 m_zoneCount;             // 0x4C
    u8 m_50[0x9C - 0x50];
    SGResZone* m_zones;          // 0x9C
    u8 m_A0[4];
    SGResGroup* m_groups;        // 0xA4
};
// The cluster's geometry pointers ("ClusterGeometryPointers", 0xBB88 bytes): the
// master objects and the instances made by the background loader.
struct SGResMaster {
    u8 m_00[4];
    SGResElementVector m_elements;   // 0x04
    u8 m_14[0x1C - 0x14];
    s32 m_group;                 // 0x1C
};
struct SGResInstance {
    u8 m_00[8];
    u16 m_section;               // 0x08
    u16 m_zone;                  // 0x0A
};
struct SGResGeometryPointers {
    SGResMaster* m_masters[2000];        // 0x0000
    SGResInstance* m_instances[10000];   // 0x1F40
    s32 m_masterCount;                   // 0xBB80
    s32 m_instanceCount;                 // 0xBB84
};
PON_OFFSET(SGResGeometryPointers, m_instances, 0x1F40);
PON_OFFSET(SGResGeometryPointers, m_masterCount, 0xBB80);
PON_SIZE(SGResGeometryPointers, 0xBB88);

// A cluster's material and texture records ({hash, offset in the cluster file, size}).
struct SGResBlockRecord {
    u32 m_hash;
    u32 m_offset;
    u32 m_size;
};
PON_SIZE(SGResBlockRecord, 0xC);

// The loaded actor data ("SX3ACTOR" chunks): +0x42 bit 0 = ready, +0x4C the model.
struct SGResActorData {
    u8 m_00[0x42];
    u8 m_flags;                  // 0x42
    u8 m_43[0x4C - 0x43];
    SGResActorModel* m_model;    // 0x4C
};

// SU_LinkList instances of SX3ResourceManager.cpp (Clear 0x0014A9F7 is one folded body
// for the lists without element destructors) and of other files.
template <> void SU_LinkList<SX3Level*>::Clear();
template <> void SU_LinkList<SX3StreamRegion*>::Clear();
template <> void SU_LinkList<SX3StreamCluster*>::Clear();
template <> void SU_LinkList<SX3PendingLoad>::Clear();
template <> void SU_LinkList<SX3ClusterRef>::Clear();
template <> void SU_LinkList<SX3MaterialEntry*>::Clear();
template <> void SU_LinkList<SX3TextureEntry*>::Clear();
PON_REF(0x0014A9F7, &SU_LinkList<SX3Level*>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<SX3StreamRegion*>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<SX3StreamCluster*>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<SX3PendingLoad>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<SX3ClusterRef>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<SX3MaterialEntry*>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<SX3TextureEntry*>::Clear);
template <> void SU_LinkList<SX3StreamData>::Clear();
template <> void SU_LinkList<SX3FileResource>::Clear();
template <> void SU_LinkList<SX3MaterialEntry>::Clear();
template <> void SU_LinkList<SX3TextureEntry>::Clear();
template <> void SU_LinkList<SX3ActorEntry>::Clear();
PON_REF(0x0014BA41, &SU_LinkList<SX3StreamData>::Clear);
PON_REF(0x0014BB83, &SU_LinkList<SX3FileResource>::Clear);
PON_REF(0x0014C3DB, &SU_LinkList<SX3MaterialEntry>::Clear);
PON_REF(0x0014C468, &SU_LinkList<SX3TextureEntry>::Clear);
PON_REF(0x0014C4F5, &SU_LinkList<SX3ActorEntry>::Clear);
template <> void SU_LinkList<SX3ActorWriteback>::Remove(SULinkNode<SX3ActorWriteback>* node);
PON_REF(0x0012BEE9, &SU_LinkList<SX3ActorWriteback>::Remove);
template <>
SULinkNode<SX3ActorWriteback>* SU_LinkList<SX3ActorWriteback>::AddTailValue(SX3ActorWriteback value, const char* name);
PON_REF(0x000A90BE, &SU_LinkList<SX3ActorWriteback>::AddTailValue);
template <> BOOL CChain<SX3NP3Resource>::shutdown();
PON_REF(0x0001B564, &CChain<SX3NP3Resource>::shutdown);
PON_REF(0x0014C356, &SGRequestDeque::_Tidy);

// Pointer algorithms of the deque's map (shared instances): uninitialized_copy
// (0x0016D56B, SG_SXBackgroundObject.cpp) and fill_n (0x00150D11, MeshMender.cpp).
SGResourceRequest** SGReq_Uninitialized_copy(SGResourceRequest** first, SGResourceRequest** last,
                                             SGResourceRequest** dest, u8& al);
PON_REF(0x0016D56B, &SGReq_Uninitialized_copy);
void SGReq_fill_n(SGResourceRequest** first, u32 count, SGResourceRequest* const& value);
PON_REF(0x00150D11, &SGReq_fill_n);

// `throw E(message)` as MSVC emits it (see SU_DataSet.cpp).
PON_REF(0x001FC09D, &_CxxThrowException);
PON_REF(0x002C61B4, &g_throwInfo_length_error);
template <class E>
__forceinline void SGResThrow(const char* message, const DkThrowInfo* info) {
    alignas(4) char textStorage[sizeof(DkString)];
    alignas(4) char objectStorage[sizeof(E)];
    DkString* text = new (textStorage) DkString(message);
    E* object = new (objectStorage) E(*text);
    _CxxThrowException(object, info);
}

// ---- data ---------------------------------------------------------------------------------------
extern u8 g_levelLoaded_0033EBE0;                    // requests go to the worker thread when set
PON_REF(0x0033EBE0, &g_levelLoaded_0033EBE0);
PON_DATA(0x0033EBEC) u8 g_sgScreenLocked;           // the loading screen lock is held
PON_DATA(0x0033EBF0) u32 g_sgActorPatchObject;      // "PATCHOBJ" chunk of the actor being loaded
PON_DATA(0x0033EBF4) u32 g_sgActorChunkArg;         // the loader's last argument (not read here)
PON_DATA(0x0033EBF8) u32 g_sgActorHeader;           // first word of the "_HEADER_" chunk
PON_DATA(0x0033ED98) SGPlatformObject g_sgPlatformObjects[0x200];
PON_DATA(0x00340D98) char g_sgClusterPath[0x200];   // GetClusterPath's result without a level
PON_DATA(0x00340F98) u8 g_sgReadMode45;             // read actors / clusters with mode 0x45
extern u8 g_sgAsyncTextures_002E1918;               // texture reads complete through the callback
PON_REF(0x002E1918, &g_sgAsyncTextures_002E1918);
extern SGChunkHandler g_sgActorChunkHandlers_002E1920[4];   // SX3ACTOR, _HEADER_, PATCHOBJ, end
PON_REF(0x002E1920, &g_sgActorChunkHandlers_002E1920);
extern const void* const g_SG_SX3ResourceManager_vftable[13];
PON_REF(0x002AE174, &g_SG_SX3ResourceManager_vftable);

// Keeps clang from devirtualizing a call MSVC made through the vftable.
template <class T>
static inline __attribute__((always_inline)) T* SGResOpaque(T* p) {
    __asm__("" : "+r"(p));
    return p;
}


// ---- the platform object table ----------------------------------------------------------------
// PON_TEST: args={0|0x40000100|0x40100100} ret=ptr seeds=16
// PON_TEST: poke=0x0033ED98:{0x40000100|0} poke=0x0033ED9C:{0|0x40200000}
// PON_TEST: poke=0x0033EDA8:0x40100100 poke=0x0033EDAC:{0x40300000|0} poke=0x00340D88:0x40000100 poke=0x00340D8C:0x40400000
PON_FUNC(0x0016A9E0) void* SGPlatformObject_Find(void* key) {
    void* object = NULL;
    for (SGPlatformObject* o = g_sgPlatformObjects; object == NULL && o < g_sgPlatformObjects + 0x200; o++) {
        if (key == o->m_key)
            object = o->m_object;
    }
    return object;
}

// PON_TEST: args={0x80001000|0x80001020|0x8000FFF0|0x80002000},ptr,{0x1000|0x40|0x20} ret=ptr seeds=32
// PON_TEST: poke=0x40100100:{0x2000|0x10000|0x1234|-0x1234|0x80000040}
// PON_TEST: execute=0x001608C1,0x001608CB
PON_FUNC(0x0016AA02) u8* SGResource_AlignBlock(u8* block, s32* size, u32 align) {
    XBMem_ToPhysical((u32)block);
    u32 physical = XBMem_ToPhysical((u32)block);
    if (physical % align != 0) {
        u32 skip = align - physical % align;
        block = (u8*)XBMem_ToVirtual(skip + physical);
        *size -= skip;
    }
    if (*size % (s32)align != 0)
        *size -= *size % (s32)align;
    XBMem_ToPhysical((u32)block);
    return block;
}

// ---- the actor chunk loader --------------------------------------------------------------------
// Chunk handlers return the bytes they used.
// PON_TEST: args=ptr,int ret=int
PON_FUNC(0x0016AA57) u32 SGActorChunk_Skip(u8* data, u32 size) {
    return size;
}

// PON_TEST: args=ptr,int ret=int
PON_FUNC(0x0016AA5C) u32 SGActorChunk_PatchObject(u8* data, u32 size) {
    g_sgActorPatchObject = (u32)data;
    return size;
}

// PON_TEST: args=ptr,int ret=int
PON_FUNC(0x0016AA6A) u32 SGActorChunk_Header(u8* data, u32 size) {
    g_sgActorHeader = *(u32*)data;
    return size;
}

// Loads an actor block: relocates it, runs its chunks, and returns the patch
// object (the "_HEADER_" chunk's first word through outHeader).
// PON_TEST: args=ptr,int,{0|0x40200100},int ret=ptr stub=0x00150016:{0|1|1} stub=0x0014FFA6:{0|1|1}
// PON_TEST: poke=0x0033EBF0:{0|0x40500000} poke=0x0033EBF8:{7|0x1234}
PON_FUNC(0x0016AA7A) void* SGActor_LoadChunks(u8* data, u32 size, u32* outHeader, u32 arg) {
    g_sgActorPatchObject = 0;
    g_sgActorChunkArg = arg;
    if (!Nav_LoadBlock(data, size))
        return NULL;
    if (!NavChunks_Process_0014FFA6(data, size, g_sgActorChunkHandlers_002E1920))
        return NULL;
    if (outHeader != NULL)
        *outHeader = g_sgActorHeader;
    return (void*)g_sgActorPatchObject;
}

// ---- locks --------------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=small ret=bool poke=0x0033EBEC:{0|1} shallow=0x0014A7A0
PON_FUNC(0x0016AACE) bool SG_SX3ResourceManager::TryLock(u8 id) {
    suCriticalSection lock(&m_screenLock);
    bool locked = false;
    if (!g_sgScreenLocked) {
        g_sgScreenLocked = 1;
        locked = true;
    }
    return locked;
}

// PON_TEST: conv=thiscall args=small ret=void poke=0x0033EBEC:{0|1} shallow=0x0014A7A0
PON_FUNC(0x0016AB06) void SG_SX3ResourceManager::Unlock(u8 id) {
    suCriticalSection lock(&m_screenLock);
    g_sgScreenLocked = 0;
}

// PON_TEST: conv=thiscall ret=void shallow=0x0014A7A0
PON_FUNC(0x0016AB2E) void SG_SX3ResourceManager::Quit() {
    suCriticalSection lock(&m_lock);
    m_quit = 1;
}

// Slot 10.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0016AB58) void SG_SX3ResourceManager::ReleaseActorEntryData(SX3ActorEntry* entry) {
    DetachActorData(entry->m_actor);
}

// Slot 1: the base's AddActor under the lock.
// PON_TEST: conv=thiscall args=int ret=ptr shallow=0x0014A7A0
PON_FUNC(0x0016AB67) SX3ActorEntry* SG_SX3ResourceManager::AddActorLocked(u32 hash) {
    suCriticalSection lock(&m_lock);
    return SX3ResourceManager::AddActor(hash);
}

// Slot 0: the base's FindActor under the lock.
// PON_TEST: conv=thiscall args=int,ptr ret=ptr shallow=0x0014A7A0
PON_FUNC(0x0016ABAF) SX3ActorEntry* SG_SX3ResourceManager::FindActorLocked(u32 hash, SULinkNode<SX3ActorEntry>** node) {
    suCriticalSection lock(&m_lock);
    return SX3ResourceManager::FindActor(hash, node);
}

// Whether the named actor's data is loaded (FindActor through the vftable).
// "vptr": this object's vftable is SG_SX3ResourceManager's; FindActor's stub returns an
// entry whose data has the ready bit or not.
// PON_FIXTURE vptr: poke=0x4F000100:0x002AE174
// PON_TEST: conv=thiscall args=str:hero ret=bool use=vptr stub=0x0016ABAF:{0|0x40200000|0x40200000|0x40200000}
// PON_TEST: poke=0x40200008:{0|0x40300000|0x40300000} poke=0x40300040:{0|0x10000|0x30000} shallow=0x0014A7A0
PON_FUNC(0x0016ABFA) bool SG_SX3ResourceManager::IsActorLoaded(const char* name) {
    suCriticalSection lock(&m_lock);
    bool loaded = false;
    SX3ActorEntry* actor = FindActor(Hash_String(name), NULL);
    if (actor != NULL && actor->m_actor != NULL && (actor->m_actor[0x42] & 1))
        loaded = true;
    return loaded;
}

// The file the cluster's data is read from: the level file, or (no level)
// "<name>_<cluster>.clt_63".
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000170:{0|0x40200000} poke=0x4020005C:0x40300000
// PON_TEST: poke=0x40000104:0x40400000 poke=0x4000010C:0x6F726568 poke=0x40000110:0 poke=0x40400000:0x00315A43
PON_FUNC(0x0016AC5D) const char* SG_SX3ResourceManager::GetClusterPath(SGResourceRequest* request) {
    if (m_level != NULL)
        return m_level->m_path;
    sprintf(g_sgClusterPath, "%s_%s.clt_%d", request->m_name, request->m_cluster->m_name, 63);
    RimTrace("Loading %s\n", g_sgClusterPath);
    return g_sgClusterPath;
}

// Files an object in the first free entry; physical memory (type 1) is made
// write-combined.
// PON_TEST: conv=thiscall args=ptr,ptr,int,{0|1|2} ret=void seeds=16
// PON_TEST: poke=0x0033ED98:{0|0x40000100} poke=0x0033EDA8:{0|0x40000100} poke=0x0033EDB8:0 shallow=0x0014A7A0
PON_FUNC(0x0016AC9B) void SG_SX3ResourceManager::Register(void* key, void* object, u32 size, s32 type) {
    suCriticalSection lock(&m_lock);
    bool done = false;
    for (SGPlatformObject* o = g_sgPlatformObjects; !done && o < g_sgPlatformObjects + 0x200; o++) {
        if (o->m_key == NULL) {
            o->m_key = key;
            o->m_object = object;
            o->m_size = size;
            o->m_type = type;
            done = true;
            if (type == 1)
                SetPhysicalWriteCombine((u32)object, size, 1);
        }
    }
}

// Frees the key's object (type 0: the platform free callback; type 1: physical
// memory back to read/write) and clears its entry.
// PON_TEST: conv=thiscall args={0x40000100|0x40100100|0x40200100} ret=void seeds=24
// PON_TEST: poke=0x0033ED98:{0x40000100|0} poke=0x0033ED9C:0x40500000 poke=0x0033EDA4:{0|1|2}
// PON_TEST: poke=0x0033EDA8:0x40100100 poke=0x0033EDAC:0x40600000 poke=0x0033EDB0:0x2000 poke=0x0033EDB4:{1|0|5}
// PON_TEST: poke=0x0033EDB8:0x40100100 poke=0x0033EDBC:0x40700000 shallow=0x0014A7A0
PON_FUNC(0x0016AD22) void SG_SX3ResourceManager::Unregister(void* key) {
    suCriticalSection lock(&m_lock);
    bool done = false;
    for (SGPlatformObject* o = g_sgPlatformObjects; !done && o < g_sgPlatformObjects + 0x200; o++) {
        if (key == o->m_key) {
            if (o->m_type == 0)
                g_pfnFree(o->m_object);
            else if (o->m_type == 1)
                SetPhysicalWriteCombine((u32)o->m_object, o->m_size, 0);
            o->m_key = NULL;
            o->m_object = NULL;
            done = true;
        }
    }
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=ptr execute=0x0016A9E0
// PON_TEST: poke=0x0033ED98:{0x40000100|0} poke=0x0033ED9C:0x40200000
PON_FUNC(0x0016ADA9) void* SG_SX3ResourceManager::TakeObject(void* key) {
    return SGPlatformObject_Find(key);
}

// Clears the key's entry without freeing (no lock).
// PON_TEST: conv=thiscall args={0x40000100|0x40100100|0} ret=void
// PON_TEST: poke=0x0033ED98:{0x40000100|0} poke=0x0033ED9C:0x40200000 poke=0x0033EDA8:0x40100100 poke=0x0033EDAC:0x40300000
PON_FUNC(0x0016ADB6) void SG_SX3ResourceManager::ReleaseObject(void* key) {
    for (s32 i = 0; i < 0x200; i++) {
        if (key == g_sgPlatformObjects[i].m_key) {
            g_sgPlatformObjects[i].m_key = NULL;
            g_sgPlatformObjects[i].m_object = NULL;
            return;
        }
    }
}

// ---- the request deque -------------------------------------------------------------------------
// deque iterator operator*: the element's block (one element per block).
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000100:0x40000100 poke=0x4F000104:{0|1|5|9}
// PON_TEST: poke=0x40000108:{4|8|16} poke=0x40000104:0x40100000
PON_FUNC(0x0016ADE7) SGResourceRequest& SGRequestDequeIter::operator*() const {
    u32 block = m_off;
    if (m_cont->m_mapSize <= block)
        block -= m_cont->m_mapSize;
    return m_cont->m_map[block][0];
}

// std::_Construct: copies a request into its storage (MSVC's placement new tests
// the storage for NULL; written out because clang assumes it is not NULL).
// PON_TEST: args={0x40000100|0},ptr ret=void
PON_FUNC(0x0016AE08) void SGRequest_Construct(SGResourceRequest* where, const SGResourceRequest& value) {
    if (where != NULL)
        *where = value;
}

// ---- the loading screen ------------------------------------------------------------------------
// Draws one frame of the loading screen when the game is loading (game flag
// 0x2000); otherwise restarts it.
// "screen": a display, the game pointers and a resource manager with its vftable;
// the device at 0x40600000 has sgGraphicsDevice_Xbox's vftable.
// PON_FIXTURE screen: poke=0x003126A8:{0|0x40100000|0x40100000|0x40100000} poke=0x002EEC54:{0x40200000|0x40200000|0}
// PON_FIXTURE screen: poke=0x40200000:{0|0x2000|0x2000} poke=0x0030FDE8:0x40300000 poke=0x003282D8:0x40600000
// PON_FIXTURE screen: poke=0x40600000:0x002AD89C
// PON_TEST: ret=void use=screen stub=0x0016AACE:{0|1|1}
PON_FUNC(0x0016AE1E) void SG_UpdateLoadingScreen() {
    SGLoadingDisplay* display = g_sgLoadingDisplay_003126A8;
    if (display == NULL || g_gamePointers == NULL)
        return;
    if (!(((u8*)g_gamePointers)[1] & 0x20)) {
        display->RestartLoadingScreen();
        return;
    }
    SG_SX3ResourceManager* manager = (SG_SX3ResourceManager*)g_resourceManager;
    if (!manager->TryLock(0))
        return;
    SGResDevice* device = g_sgResDevice_003282D8;
    device->BeginScene();
    device->Clear(&g_sgLoadingClearColour_002D6F50, 1.0f, g_sgClearAll_002AD45C);
    display->RenderLoadingScreen();
    device->EndScene();
    manager->Unlock(0);
    SleepEx(26, FALSE);
}

// ---- texture loading -----------------------------------------------------------------------------
// Disk read callback of a cluster texture: the file is an SX3Texture (0x80 bytes)
// followed by the pixels, which the sgTexture uses in place from the next page.
// PON_TEST: args=int,ptr,ptr ret=void seeds=32 poke=0x0030FDE8:0x40500000
// PON_TEST: stub=0x001608C1:{0x00012000|0x00012080|0x00013FFF} stub=0x00046D5B:{0x40600000|0x40600000|0} out=0x0017044B:ecx@0x14:{0x1000|0x2345}
// PON_TEST: poke=0x40200010:{0|0x40300000} out=0x0016FD57:0:{0x12|6} out=0x0016FD57:1:{0|1}
PON_FUNC(0x0016AEA9) void SG_TextureLoaded(u32 bytesRead, void* data, SX3TextureEntry* entry) {
    SX3Texture* texture = (SX3Texture*)data;
    s32 physical = (s32)XBMem_ToPhysical((u32)texture + 0x80);
    if (physical % 0x1000 > 0)
        physical += 0x1000 - physical % 0x1000;
    void* pixels = (void*)XBMem_ToVirtual((u32)physical);
    texture->m_vramAddr = entry->m_0C;
    s32 format, flags;
    sgTexture_GetFormat(&format, &flags, texture->m_format);
    sgTexture* sgTex = new ("Z:\\M3\\Code\\SG\\SG_SX3ResourceManager.cpp", 0x572)
        sgTexture(texture->m_width, texture->m_height, texture->m_mipCount, format, flags, pixels);
    texture->m_texture = sgTex;
    u32 size = (u32)SX3Heap_AlignUp(*(s32*)((u8*)sgTex + 0x14), 0x1000);
    SetPhysicalWriteCombine((u32)pixels, size, 1);
    texture->m_pixelDataSize = size;
    if (entry->m_10 != 0)
        ((u16*)((u8*)entry->m_10 + 0x64))[0]--;
    g_resourceManager->m_pendingRequests--;
}

// ---- the loading screen thread -----------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void poke=0x4F000270:{0|1} stub=0x0016AE1E:{0} out=0x0017C079:*0x4F000270:{1}
PON_FUNC(0x0016AF83) void SG_SX3ResourceManager::LoadingScreenThread() {
    while (!m_quit) {
        SG_UpdateLoadingScreen();
        SleepEx(25, FALSE);
    }
    ExitThread(0);
    __builtin_unreachable();
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000250:{0|1|0x80000000} shallow=0x0014A7A0
PON_FUNC(0x0016AFA7) bool SG_SX3ResourceManager::HasRequests() {
    suCriticalSection lock(&m_lock);
    u32 size = m_requests.m_size;
    return size > 0;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{1|4|8} poke=0x4F00010C:{0|3|7} poke=0x4F000110:{0|1|2}
PON_FUNC(0x0016AFD5) void SGRequestDeque::pop_front() {
    if (m_size != 0) {
        if (m_mapSize <= ++m_offset)
            m_offset = 0;
        if (--m_size == 0)
            m_offset = 0;
    }
}

// The loading screen thread's start routine.
// PON_TEST: conv=stdcall args=ptr ret=int
PON_FUNC(0x0016AFF7) DWORD __stdcall SG_LoadingScreenThreadProc(void* parameter) {
    ((SG_SX3ResourceManager*)parameter)->LoadingScreenThread();
}

// ---- the worker thread's loaders ---------------------------------------------------------------
// Request 1: the cluster's materials (one block of the cluster file, copied into
// "SX3LayerMaterial"s) and its textures ("BGTextures", read in place; through the
// disk callback when 0x002E1918 is set).
// "mat": a cluster at 0x40100000 with two material records (0x40200000) and two
// texture records (0x40300000); the manager at 0x40500000 (g_resourceManager).
// PON_FIXTURE mat: poke=0x40000104:0x40100000 poke=0x40100028:{0|2|1} poke=0x4010002A:{0|2|1}
// PON_FIXTURE mat: poke=0x4010004C:0x40200000 poke=0x40100050:0x40300000 poke=0x40100068:0x800
// PON_FIXTURE mat: poke=0x40200000:0x1111 poke=0x40200004:0x100 poke=0x40200008:0xE4 poke=0x4020000C:0x2222
// PON_FIXTURE mat: poke=0x40200010:0x1E4 poke=0x40200014:0xE4 poke=0x40300000:0x3333 poke=0x40300004:0x1000
// PON_FIXTURE mat: poke=0x40300008:0x2400 poke=0x4030000C:0x4444 poke=0x40300010:0x4000 poke=0x40300014:0x800
// PON_FIXTURE mat: poke=0x0030FDE8:0x40500000 poke=0x40500074:{0|1} poke=0x4F000170:0 poke=0x002E1918:{0|1}
// PON_FIXTURE mat: poke=0x002EFB0C:0x7C200000
// PON_TEST: conv=thiscall args=0x40000100 ret=void seeds=64 use=mat
// PON_TEST: stub=0x0014AE7E:{0|0x40600000} stub=0x0014B4CD:{0|0x40700000|0x40700000} stub=0x0014CAC2:{0x40710000}
// PON_TEST: stub=0x0014B59D:{0|0x40800000|0x40800000} stub=0x0014CB21:{0x40810000} poke=0x40700006:{0|8} poke=0x40800006:{0|8}
// PON_TEST: stub=0x00046989:{0x40900000|0x40900000|0x40A00000} stub=0x001608D5:{1|1|1|0} stub=0x0016AA02:{0x40B00000}
PON_FUNC(0x0016B001) void SG_SX3ResourceManager::WorkerThread_LoadMaterials(SGResourceRequest* request) {
    SX3StreamCluster* cluster = request->m_cluster;
    const char* path = GetClusterPath(request);
    SULinkNode<SX3ClusterRef>* refNode = g_resourceManager->FindClusterRef(cluster);
    SX3ClusterRef* ref = NULL;
    if (refNode != NULL)
        ref = &refNode->m_data;
    SGResBlockRecord* record = (SGResBlockRecord*)cluster->m_4C;
    u32 first = record->m_offset;
    if (cluster->m_count28 != 0) {
        SGResBlockRecord* last = &record[cluster->m_count28 - 1];
        u32 size = SX3Resource_Align64(last->m_size + last->m_offset - first);
        u8* block = (u8*)SXAlloc_MemAlignInHeap(0x40, size, (int)"MaterialBlock", -1, 0);
        request->m_cluster->m_54 = (u32)block;
        CDiskManFront::getInstance()->requestRead(m_diskPriority, path, cluster->m_68 + first, 0, block, size, 0, NULL,
                                                  NULL, 0, NULL, 1, 0);
        for (s32 i = 0; i < cluster->m_count28; i++, record++) {
            u8* data = block + (record->m_offset - first);
            SX3MaterialEntry* entry = g_resourceManager->FindMaterial(record->m_hash, NULL, 0x20);
            if (entry == NULL) {
                entry = g_resourceManager->AddMaterial(record->m_hash, 0x20);
            } else if (!(entry->m_flags & 8)) {
                if (g_resourceManager->m_74 != 0)
                    entry->m_kind++;
                goto counted;
            }
            entry->m_flags = (entry->m_flags & 0xFFF7) | 1;
            entry->m_material = SXAlloc_MemAlignInHeap(0x40, 0xE4, (int)"SX3LayerMaterial", -1, 0);
            memcpy(entry->m_material, data, 0xE4);
            SGRes_NameAllocation_00023ECD(entry->m_material, "SX3LayerMaterial");
            ((SX3Material*)entry->m_material)->m_renderer = sgMaterial_Create_001787A7(1, (SX3Material*)entry->m_material);
            for (s32 offset = 0xC0; offset < 0xD0; offset += 4)
                *(u32*)((u8*)entry->m_material + offset) = 0;
        counted:
            if (ref != NULL) {
                ref->m_0C += size;
                ref->m_08++;
            }
        }
        g_pfnFree(block);
    }
    SGResBlockRecord* texture = (SGResBlockRecord*)cluster->m_50;
    for (s32 i = 0; i < cluster->m_count2A; i++, texture++) {
        SX3TextureEntry* entry = FindTexture(texture->m_hash, NULL, 0x20);
        if (entry == NULL) {
            entry = AddTexture(texture->m_hash, 0x20);
        } else if (!(entry->m_flags & 8)) {
            if (g_resourceManager->m_74 != 0)
                entry->m_kind++;
            continue;
        }
        {
            u32 preloaded = FindPreloadedBlock((u32)cluster, texture->m_hash, 0xE, texture->m_size);
            u8* memory = (u8*)SXAlloc_MemAlignInHeap(0x40, texture->m_size, (int)"BGTextures", 1, preloaded);
            if (!XBMem_IsVirtual((u32)memory)) {
                SXAlloc_Free(memory, 0);
                return;
            }
            s32 size = texture->m_size;
            u8* aligned = SGResource_AlignBlock(memory, &size, 0x1000);
            m_pendingRequests++;
            entry->m_0C = (u32)memory;
            entry->m_10 = (u32)cluster;
            ((u16*)&cluster->m_64)[0]++;
            *(u8*)&entry->m_flags |= 1;
            entry->m_texture = aligned;
            if (g_sgAsyncTextures_002E1918) {
                CDiskManFront::getInstance()->requestRead(m_diskPriority, path, texture->m_offset + cluster->m_68, 0,
                                                          aligned, size, 0,
                                                          (CDiskManRequest::Callback)SG_TextureLoaded, aligned,
                                                          (u32)entry, NULL, 1, 0);
            } else {
                CDiskManFront::getInstance()->requestRead(m_diskPriority, path, texture->m_offset + cluster->m_68, 0,
                                                          aligned, size, 0, NULL, NULL, 0, NULL, 1, 0);
                SG_TextureLoaded(size, aligned, entry);
            }
            *(u8*)&entry->m_flags &= ~8;
        }
    }
}

// Loads a material library from the level file (fromLevel) or from the disc.
// PON_TEST: conv=thiscall args=str:a\b.mlb,{0|1},int ret=ptr seeds=48
// PON_TEST: poke=0x4F000170:0x40100000 poke=0x4010005C:0x40200000 poke=0x0030FDE8:0x40300000
// PON_TEST: stub=0x0014A1A0:{0|0x40400000} poke=0x40400004:0x1800 poke=0x40400008:0x2000 stub=0x0014A307:{0|0x8000}
// PON_TEST: stub=0x00046989:{0|0x40500000|0x40500000|0x40500000} stub=0x001608D5:{0|1|1} stub=0x0016AA02:{0x40600000}
// PON_TEST: stub=0x000A9277:{0x40700000} poke=0x40700000:0x00288DEC stub=0x00156FFD:{0x40800000} poke=0x40800000:0x003A445C
PON_FUNC(0x0016B321) void* SG_SX3ResourceManager::LoadLevelFileMaterialLibrary(const char* path, bool fromLevel, s32) {
    StrLowerAscii_00211E30((char*)path);
    u32 hash = Hash_String(path);
    SX3LevelFile* file = m_level->FindFile(hash);
    s32 size;
    u8* memory;
    const char* readPath;
    u32 offset;
    if (file == NULL) {
        if (fromLevel) {
            RimTrace("SG_SX3ResourceManager::LoadLevelFileMaterialLibrary() - %s not in lvl file\n", path);
            return NULL;
        }
        goto disc;
    }
    if (!fromLevel)
        goto disc;
    {
        u32 preloaded = g_resourceManager->FindPreloadedBlock(0, hash, 0xB, file->m_size);
        size = file->m_size;
        memory = (u8*)SXAlloc_MemAlignInHeap(0x40, size, (int)path, preloaded != 0, preloaded);
        offset = file->m_offset;
        readPath = m_level->m_path;
    }
    goto read;
disc:
    readPath = XBFile_FullPathStatic(path);
    size = XBFile_GetSize(readPath, 1);
    memory = (u8*)SXAlloc_MemAlignInHeap(0x40, size, (int)path, 0, 0);
    offset = 0;
read:
    if (memory == NULL || !XBMem_IsVirtual((u32)memory)) {
        SXAlloc_Free(memory, 0);
        return NULL;
    }
    {
        u8* raw = memory;
        u8* aligned = SGResource_AlignBlock(memory, &size, 0x1000);
        CDiskManFront::getInstance()->requestRead(m_diskPriority, readPath, offset, 0, aligned, size, 0, NULL, NULL, 0,
                                                  NULL, 1, 0);
        sgResourceBlock_Set((u32)aligned, size);
        sfFileDataBlock block;
        block.Open(aligned, size, g_sfOpenModeRead_002A0B30);
        sfSerialiser s(&block, 0, 0);
        SX3MaterialLibrary* library = SX3MaterialLibrary_Create(-1);
        library->Serialise(&s, NULL, 0);
        library->m_30 = raw;
        return library;
    }
}

// std::deque::front().
// PON_TEST: conv=thiscall ret=ptr poke=0x4F00010C:{0|3} stub=0x0016ADE7:{0x40000100}
PON_FUNC(0x0016B4C6) SGResourceRequest& SGRequestDeque::front() {
    SGRequestDequeIter it;
    it.m_cont = this;
    it.m_off = m_offset;
    return *it;
}

// Marks the materials of a zone's background models with property type 0x24 (bit
// 0x800 of their flags) and the sections that use them.
// "zone": two sections (0x40100000), models 0x40200000 / 0x40210000 with two elements
// whose materials (0x40400000 / 0x40410000) have property type 0x24 or not.
// PON_FIXTURE zone: poke=0x40000130:{0|1|2} poke=0x40000168:0x40100000
// PON_FIXTURE zone: poke=0x4010006C:0x40150000 poke=0x401000FC:0x40160000 poke=0x40100060:{0|0x40170000}
// PON_FIXTURE zone: poke=0x401000F0:0x40170000 poke=0x401500BC:{0x40200000|0} poke=0x401600BC:0x40210000
// PON_FIXTURE zone: poke=0x40200008:0x40300000 poke=0x40210008:0x40300000 poke=0x4020000C:0x40300008
// PON_FIXTURE zone: poke=0x4021000C:0x40300004 poke=0x40300000:0x40310000 poke=0x40300004:0x40320000
// PON_FIXTURE zone: poke=0x40310000:0x002AE4E0 poke=0x40320000:0x002AE4E0
// PON_TEST: args=0x40000100 ret=void seeds=48 use=zone execute=0x0015E4FC,0x000A889C
// PON_TEST: stub=0x00162EFA:{0x40380000|0x40390000|0x403A0000} poke=0x40380008:{0x40400000|0}
// PON_TEST: poke=0x40390008:0x40410000 poke=0x403A0008:0x40400000 poke=0x404000D0:{0x24|0x21} poke=0x404100D0:{0x24|0}
PON_FUNC(0x0016B4DE) void SG_MarkZoneSections(SGResZone* zone) {
    for (s32 i = 0; i < zone->m_sectionCount; i++) {
        SGResSection* section = &zone->m_sections[i];
        SGResActorModel* model = section->m_object->m_model;
        if (model == NULL)
            continue;
        s32 count = model->m_elements.size();
        for (s32 j = 0; j < count; j++) {
            SX3Material* material = model->m_elements.m_first[j]->GetMaterial()->m_material;
            if (material != NULL && material->m_props[0].GetType() == 0x24) {
                ((u8*)material)[0x25] |= 8;
                section->m_flags |= 1;
                if (section->m_60 != NULL)
                    section->m_60->m_flags4D |= 4;
            }
        }
    }
}

// Marks the geometry's zones that the cluster's chunks name as loaded.
// PON_TEST: conv=thiscall args=0x40000100 ret=void seeds=32 poke=0x40000104:0x40100000 poke=0x40000108:0x40200000
// PON_TEST: poke=0x40100024:{0|1|2} poke=0x40100038:0x40300000 poke=0x40300000:0x0041315A poke=0x40300020:0x0042315A
// PON_TEST: poke=0x4020004C:{0|1|2} poke=0x4020009C:0x40400000 poke=0x40400010:{0x0042315A|0x0041315A}
// PON_TEST: poke=0x40400100:{0x0041315A|0x0043315A} execute=0x001FA580
PON_FUNC(0x0016B580) void SG_SX3ResourceManager::MarkLoadedZones(SGResourceRequest* request) {
    SGResGeometry* geometry = (SGResGeometry*)request->m_geometry;
    for (s32 i = 0; i < geometry->m_zoneCount; i++) {
        SGResZone* zone = &geometry->m_zones[i];
        for (s32 j = 0; j < request->m_cluster->m_chunkCount; j++) {
            if (strcmp(request->m_cluster->m_chunks + j * 0x20, zone->m_name) == 0) {
                SG_MarkZoneSections(zone);
                zone->m_flags |= 1;
                break;
            }
        }
    }
}

// Links the cluster's master objects into the geometry's groups (resolving the
// groups' materials) and its instances into the zone sections; with bindTextures
// the masters' elements get their materials and the materials their textures.
// "geo": geometry pointers (0x40100000) with masters / instances; the geometry's groups at
// 0x40300000 and zones at 0x40400000.
// PON_FIXTURE geo: poke=0x4010BB80:{0|1|2} poke=0x4010BB84:{0|1|2} poke=0x40100000:0x40110000 poke=0x40100004:0x40120000
// PON_FIXTURE geo: poke=0x4011001C:{0|1} poke=0x4012001C:1 poke=0x40101F40:0x40130000 poke=0x40101F44:0x40140000
// PON_FIXTURE geo: poke=0x40130008:0x00010002 poke=0x40140008:0x00000001
// PON_FIXTURE geo: poke=0x402000A4:0x40300000 poke=0x4020009C:0x40400000
// PON_FIXTURE geo: poke=0x403000B4:{0|1|2} poke=0x403000B8:0x40310000 poke=0x40310004:{0|0x40320000}
// PON_FIXTURE geo: poke=0x40300174:{0|1} poke=0x40300178:0x40330000 poke=0x40330004:0
// PON_FIXTURE geo: poke=0x40400068:0x40410000 poke=0x40400158:0x40420000
// PON_FIXTURE geo: poke=0x40110008:0x40500000 poke=0x4011000C:0x40500008 poke=0x40500000:0x40510000
// PON_FIXTURE geo: poke=0x40500004:0x40520000 poke=0x40510000:0x002AE4E0 poke=0x40520000:0x002AE4E0
// PON_FIXTURE geo: poke=0x40120008:0x40500004 poke=0x4012000C:0x40500008
// PON_TEST: conv=thiscall args=0x40000100,0x40200000,{0|1} ret=void seeds=64 use=geo
// PON_TEST: stub=0x0016A9E0:{0|0x40100000|0x40100000|0x40100000} poke=0x0030FDE8:0x40600000
// PON_TEST: stub=0x0014B4CD:{0x40700000|0x40700000|0x40700000|0} poke=0x40700008:0x40800000 poke=0x40800054:{0|1|2}
// PON_TEST: stub=0x0014B59D:{0|0x40900000|0x40900000} poke=0x40900008:{0|0x40A00000} execute=0x0015E4FC
PON_FUNC(0x0016B607) void SG_SX3ResourceManager::SetupClusterGeometry(SX3StreamCluster* cluster, void* geometryArg,
                                                                      bool bindTextures) {
    SGResGeometry* geometry = (SGResGeometry*)geometryArg;
    SGResGeometryPointers* pointers = (SGResGeometryPointers*)SGPlatformObject_Find(cluster);
    if (pointers == NULL)
        return;
    for (s32 i = 0; i < pointers->m_masterCount; i++) {
        SGResMaster* master = pointers->m_masters[i];
        geometry->m_groups[master->m_group].m_master = master;
        SGResGroup* group = &geometry->m_groups[master->m_group];
        s32 n = group->m_materialCount;
        SGResGroupMaterial* slot = group->m_materials;
        for (; n > 0; n--, slot++) {
            if (slot->m_material == NULL) {
                SX3MaterialEntry* entry = g_resourceManager->FindMaterial(slot->m_hash, NULL, 0x20);
                if (entry == NULL)
                    return;
                slot->m_material = (SX3Material*)entry->m_material;
            }
        }
        if (bindTextures) {
            s32 count = master->m_elements.size();
            for (s32 j = 0; j < count; j++) {
                SGResElement* element = master->m_elements.m_first[j];
                SX3MaterialEntry* entry = g_resourceManager->FindMaterial(element->m_materialHash, NULL, 0x20);
                if (entry == NULL)
                    continue;
                SX3Material* material = (SX3Material*)entry->m_material;
                element->SetMaterial(material->m_renderer);
                for (u32 k = 0; k < (u32)material->m_layerCount; k++) {
                    SX3TextureEntry* texture =
                        g_resourceManager->FindTexture(((u32*)material->m_60)[k], NULL, 0x20);
                    if (texture != NULL && texture->m_texture != NULL)
                        material->m_textures[k] = (SX3Texture*)texture->m_texture;
                }
            }
        }
    }
    for (s32 i = 0; i < pointers->m_instanceCount; i++) {
        SGResInstance* instance = pointers->m_instances[i];
        SGResSection* section = &geometry->m_zones[instance->m_zone].m_sections[instance->m_section];
        strstr("LOB_Pillar_Bottom", section->m_object->m_name);
        section->m_instance = instance;
    }
}

// Request 0: reads the cluster's geometry block (from the level file, or the
// cluster file on the disc) and builds its background objects.
// PON_TEST: conv=thiscall args=0x40000100 ret=void seeds=48 poke=0x40000104:0x40100000 poke=0x40000108:0x40200000
// PON_TEST: poke=0x40100000:0x0041315A poke=0x40100060:0x3000 poke=0x4F000170:{0|0x40300000|0x40300000}
// PON_TEST: poke=0x0030FDE8:0x40500000 poke=0x00340F98:{0|1} stub=0x0016AC5D:{0x40600000}
// PON_TEST: stub=0x0014A307:{0|0x8000} stub=0x0014A1A0:{0x40400000} poke=0x40400004:0x1800
// PON_TEST: stub=0x00046989:{0x40700000} stub=0x001608D5:{0|1|1|1} stub=0x0016AA02:{0x40800000}
// PON_TEST: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x40900000} shallow=0x001551B9
PON_FUNC(0x0016B7C0) void SG_SX3ResourceManager::WorkerThread_LoadClusterGeometry(SGResourceRequest* request) {
    const char* path = GetClusterPath(request);
    sfFileDataBlock block;
    sfFile_Xbox file;
    sfFileBase* source;
    if (m_level != NULL) {
        char name[256];
        sprintf(name, request->m_cluster->m_name);
        StrLowerAscii_00211E30(name);
        u32 preloaded = FindPreloadedBlock((u32)request->m_cluster, Hash_String(name), 2, request->m_cluster->m_60);
        if (preloaded == 0)
            SXAlloc_SetThreadHeap(0, 1);
        sprintf(name, "levels\\%s_%s.clt_%d", m_level->m_name, request->m_cluster->m_name, 63);
        StrLowerAscii_00211E30(name);
        SX3LevelFile* levelFile = m_level->FindFile(Hash_String(name));
        s32 size = request->m_cluster->m_60;
        u8* memory = (u8*)SXAlloc_MemAlignInHeap(0x40, size, (int)name, 1, preloaded);
        if (!XBMem_IsVirtual((u32)memory)) {
            SXAlloc_Free(memory, 0);
            return;
        }
        request->m_cluster->m_54 = (u32)memory;
        u8* aligned = SGResource_AlignBlock(memory, &size, 0x1000);
        SetPhysicalWriteCombine((u32)aligned, size, 0);
        CDiskManFront::getInstance()->requestRead(m_diskPriority, path, levelFile->m_offset, 0, aligned, size, 0, NULL,
                                                  NULL, 0, NULL, 1, 0);
        source = &block;
        block.Open(aligned, size, g_sfOpenModeRead_002A0B30);
        sgResourceBlock_Set((u32)aligned, size);
        RimTrace("WorkerThread_LoadClusterGeometry() - Loaded %s\n", name);
    } else {
        source = SGResOpaque<sfFileBase>(&file);
        source->Open(path, g_sgReadMode45 ? g_sfOpenModeRead45_002A0B40 : g_sfOpenModeRead_002A0B30);
    }
    {
        sfSerialiser s(source, 0, 0);
        sgGpu_SetLabel("GPU: Geometry-Background", 0x4C1);
        void* pointers = g_pfnAlloc(0xBB88, "ClusterGeometryPointers");
        Register(request->m_cluster, pointers, 0, 0);
        SG_LoadClusterBackground(&s, pointers, (u8*)request->m_cluster + 1);
        sgGpu_ResetLabel();
        SetupClusterGeometry(request->m_cluster, request->m_geometry, true);
        MarkLoadedZones(request);
    }
}

// Request 2: loads an actor (".dcs": a 0x40-byte header, the model chunks, then the
// "<name>x" texture / model library) from the level file, or from the disc ("<name>X").
// "act": the request names "hero"; the level's files and FindActor's entry (0x40300000).
// PON_FIXTURE act: poke=0x40000104:0x40100000 poke=0x4000010C:0x6F726568 poke=0x40000110:0
// PON_FIXTURE act: poke=0x4F000100:0x002AE174 poke=0x0030FDE8:0x40500000 stub=0x0016AC5D:{0x40600000}
// PON_FIXTURE act: stub=0x0016ABAF:{0x40300000} poke=0x403000B4:{0|0x40310000} poke=0x40310000:{0|0x40320000}
// PON_FIXTURE act: poke=0x40310008:0x40330000 poke=0x40320000:0 poke=0x40320008:0x40340000
// PON_FIXTURE act: stub=0x0016F090:{0x40800000} poke=0x40800008:0x40810000 poke=0x4080000C:0x40810008 poke=0x40810000:0x40820000
// PON_FIXTURE act: poke=0x40810004:0x40830000 poke=0x40820000:0x002AE4E0 poke=0x40830000:0x002AE4E0
// PON_FIXTURE act: execute=0x0015E4FC stub=0x000A8DD9:{0x40900000} stub=0x000A9277:{0x40A00000} poke=0x40A00000:0x00288DEC
// PON_TEST: conv=thiscall args=0x40000100 ret=void seeds=128 use=act poke=0x4F000170:{0|0x40200000|0x40200000}
// PON_TEST: stub=0x0014A1A0:{0|0x40400000|0x40400000|0x40400000} poke=0x40400004:0x800 poke=0x40400008:0x4000
// PON_TEST: stub=0x0014A307:{0|0x8000} stub=0x00046989:{0x40700000|0x40700000|0x40700000|0} poke=0x40700000:0x1234
// PON_TEST: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x40700000|0x40700000|0x40700000|0}
// PON_TEST: stub=0x0016AA7A:{0|0x40B00000|0x40B00000} stub=0x001608D5:{0|1|1|1} stub=0x0016AA02:{0x40C00000}
// PON_TEST: stub=0x00154EF4:{0|1|1|1} shallow=0x001551B9 shallow=0x0014A7A0
PON_FUNC(0x0016BA27) void SG_SX3ResourceManager::WorkerThread_LoadActor(SGResourceRequest* request) {
    const char* path = GetClusterPath(request);
    if (m_level != NULL) {
        char* name = request->m_name;
        u32 hash = Hash_String(name);
        SX3LevelFile* levelFile = m_level->FindFile(hash);
        if (levelFile == NULL)
            return;
        u32 size = levelFile->m_size;
        u32 preloaded = g_resourceManager->FindPreloadedBlock((u32)request->m_cluster, hash, 3, size);
        SX3ActorEntry* actor = FindActor(hash, NULL);
        u32* header = (u32*)SXAlloc_MemAlignInHeap(0x40, size, (int)"dcshdr", preloaded != 0, preloaded);
        actor->m_98 = header;
        actor->m_A8 = (u32)request->m_cluster;
        actor->m_AC = (u32)levelFile;
        CDiskManFront::getInstance()->requestRead(m_diskPriority, path, levelFile->m_offset, 0, header, 0x40, 0, NULL,
                                                  NULL, 0, NULL, 1, 0);
        u32 modelSize = SX3Resource_Align64(*header);
        actor->m_10 = (u8*)actor->m_98 + 0x40;
        CDiskManFront::getInstance()->requestRead(m_diskPriority, path, levelFile->m_offset + 0x40, 0, actor->m_10,
                                                  modelSize, 0, NULL, NULL, 0, NULL, 1, 0);
        SGResActorData* data = (SGResActorData*)SGActor_LoadChunks((u8*)actor->m_10, *header, NULL, 0);
        if (data == NULL)
            return;
        actor->m_0C = 0;
        SXAlloc_SetThreadHeap(-1, 1);
        RimTrace("WorkerThread_LoadActor() - Loaded %s\n", name);
        strcat(name, "x");
        u32 libraryHash = Hash_String(name);
        SX3LevelFile* libraryFile = m_level->FindFile(libraryHash);
        u32 libraryPreloaded =
            g_resourceManager->FindPreloadedBlock((u32)request->m_cluster, libraryHash, 0xD, libraryFile->m_size);
        s32 librarySize = libraryFile->m_size;
        u8* memory = (u8*)SXAlloc_MemAlignInHeap(0x40, librarySize, (int)name, libraryPreloaded != 0, libraryPreloaded);
        if (memory == NULL || !XBMem_IsVirtual((u32)memory)) {
            SXAlloc_Free(memory, 0);
            return;
        }
        actor->m_B0 = memory;
        u8* aligned = SGResource_AlignBlock(memory, &librarySize, 0x1000);
        CDiskManFront::getInstance()->requestRead(m_diskPriority, path, libraryFile->m_offset, 0, aligned, librarySize,
                                                  0, NULL, NULL, 0, NULL, 1, 0);
        sgResourceBlock_Set((u32)aligned, librarySize);
        sfFileDataBlock block;
        block.Open(aligned, librarySize, g_sfOpenModeRead_002A0B30);
        {
            sfSerialiser s(&block, 0, 0);
            SX3MaterialLibrary* library = SX3MaterialLibrary_Create(-1);
            Register(data, library, 0, 0);
            sgGpu_SetLabel("GPU: Textures-Character", 0x703);
            library->Serialise(&s, NULL, 0);
            sgGpu_SetLabel("GPU: Geometry-Character", 0x706);
            SGResActorModel* model = SG_LoadActorModel(&s);
            sgGpu_ResetLabel();
            s32 count = model->m_elements.size();
            for (s32 i = 0; i < count; i++) {
                SGResElement* element = model->m_elements.m_first[i];
                element->SetMaterial(library->GetMaterial(element->m_materialHash, 0)->m_renderer);
            }
            data->m_model = model;
            RimTrace("WorkerThread_LoadActor() - Loaded %s\n", name);
        }
        suCriticalSection lock(&m_lock);
        actor->m_actor = (u8*)data;
        data->m_flags |= 1;
        for (SULinkNode<SX3ActorWriteback>* node = actor->m_writebacks.m_head; node != NULL;) {
            SULinkNode<SX3ActorWriteback>* next = node->m_next;
            void** target = (void**)node->m_data.m_00;
            RimTrace("RESMAN: writing %x back to %x for %x\n", actor->m_actor, target, actor->m_hash);
            *target = actor->m_actor;
            actor->m_writebacks.Remove(node);
            node = next;
        }
        return;
    }
    sfFile_Xbox file;
    char* name = request->m_name;
    file.Open(name, g_sfOpenModeRead_002A0B30);
    if (!file.Open(name, g_sfOpenModeRead45_002A0B40))
        return;
    StrLowerAscii_00211E30(name);
    SX3ActorEntry* actor = FindActor(Hash_String(name), NULL);
    u32* header = (u32*)g_pfnAlloc(0x40, "DCSHeader");
    actor->m_98 = header;
    file.Read(header, 0x40);
    u32 modelSize = SX3Resource_Align64(*header);
    actor->m_10 = g_pfnAlloc(modelSize, "ActorModel");
    if (actor->m_10 == NULL)
        return;
    file.Read(actor->m_10, modelSize);
    SGResActorData* data = (SGResActorData*)SGActor_LoadChunks((u8*)actor->m_10, *header, NULL, 0);
    if (data == NULL)
        return;
    actor->m_0C = 0;
    strcat(name, "X");
    {
        sfFile_Xbox libraryFile;
        if (!libraryFile.Open(name, g_sfOpenModeRead45_002A0B40))
            return;
        sfSerialiser s(&libraryFile, 0, 1);
        SX3MaterialLibrary* library = SX3MaterialLibrary_Create(-1);
        sgGpu_SetLabel("GPU: Textures-Character", 0x772);
        library->Serialise(&s, NULL, 0);
        sgGpu_SetLabel("GPU: Geometry-Character", 0x775);
        SGResActorModel* model = SG_LoadActorModel(&s);
        sgGpu_ResetLabel();
        s32 count = model->m_elements.size();
        for (s32 i = 0; i < count; i++) {
            SGResElement* element = model->m_elements.m_first[i];
            element->SetMaterial(library->GetMaterial(element->m_materialHash, 0)->m_renderer);
        }
        data->m_model = model;
    }
    suCriticalSection lock(&m_lock);
    actor->m_actor = (u8*)data;
    data->m_flags |= 1;
}

// ---- destruction ----------------------------------------------------------------------------------
// SX3ResourceManager's implicit destructor, emitted here (its only user): the
// members in reverse order (CChain's inline destructor, the lists' Clear()).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0016C00B) void __thiscall SX3ResourceManager_DestroyMembers(SX3ResourceManager* manager) {
    manager->m_sounds.CChain<SX3NP3Resource>::~CChain();
    manager->m_fastTextures40.~SU_LinkList();
    manager->m_fastTextures20.~SU_LinkList();
    manager->m_fastMaterials40.~SU_LinkList();
    manager->m_fastMaterials20.~SU_LinkList();
    manager->m_files.~SU_LinkList();
    manager->m_actors.~SU_LinkList();
    manager->m_textures.~SU_LinkList();
    manager->m_materials.~SU_LinkList();
    manager->m_clusters.~SU_LinkList();
    manager->m_pendingLoads.~SU_LinkList();
    manager->m_activeClusters.~SU_LinkList();
    manager->m_activeRegions.~SU_LinkList();
    manager->m_streamData.~SU_LinkList();
    manager->m_levels.~SU_LinkList();
}

// ~SG_SX3ResourceManager: stops the threads (they end on their own), frees the
// queue and destroys the base class.
// PON_TEST: conv=thiscall ret=void stub=0x0016AB2E:{0}
PON_FUNC(0x0016C0DD) void SG_SX3ResourceManager::Destruct() {
    *(const void* const**)this = g_SG_SX3ResourceManager_vftable;
    Quit();
    m_requests._Tidy();
    SX3ResourceManager_DestroyMembers(this);
}

// Takes the first request off the queue.
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x0016B4C6:{0x40100000} stub=0x0016AFD5:{0} shallow=0x0014A7A0
PON_FUNC(0x0016C0FE) void SG_SX3ResourceManager::PopRequest(SGResourceRequest* out) {
    suCriticalSection lock(&m_lock);
    *out = m_requests.front();
    m_requests.pop_front();
}

// Runs the next request, if any.
// PON_TEST: conv=thiscall ret=void seeds=48 stub=0x0016AFA7:{0|1|1|1} out=0x0016C0FE:0@0:{0|1|2|3|4|-1}
// PON_TEST: out=0x0016C0FE:0@4:{0|0x40100000} poke=0x40100064:0x00030002 shallow=0x0014A7A0
PON_FUNC(0x0016C145) void SG_SX3ResourceManager::ProcessRequest() {
    if (!HasRequests())
        return;
    SGResourceRequest request;
    PopRequest(&request);
    switch (request.m_type) {
    case 0:
        WorkerThread_LoadClusterGeometry(&request);
        break;
    case 1:
        WorkerThread_LoadMaterials(&request);
        break;
    case 2:
        WorkerThread_LoadActor(&request);
        break;
    case 3:
        g_sgResGameFlags_002EED30 &= ~1u;
        break;
    }
    suCriticalSection lock(&m_lock);
    m_pendingRequests--;
    if (request.m_type >= 0 && request.m_type <= 2 && request.m_cluster != NULL)
        ((u16*)&request.m_cluster->m_64)[1]--;
}

// The worker thread: runs requests until the queue is empty, sleeps 1 ms, until
// told to quit.
// PON_TEST: conv=thiscall ret=void stub=0x0016AFA7:{0|1|0} poke=0x4F000270:{0|1} out=0x0017C079:*0x4F000270:{1}
PON_FUNC(0x0016C1DE) void SG_SX3ResourceManager::WorkerThread() {
    for (;;) {
        do
            ProcessRequest();
        while (HasRequests());
        if (m_quit)
            ExitThread(0);
        SleepEx(1, FALSE);
    }
}

// The worker thread's start routine.
// PON_TEST: conv=stdcall args=ptr ret=int
PON_FUNC(0x0016C20C) DWORD __stdcall SG_WorkerThreadProc(void* parameter) {
    ((SG_SX3ResourceManager*)parameter)->WorkerThread();
}

// The constructor: the base class, the queue, both critical sections and both
// threads. Original bug: the loading screen thread's priority is set on the
// start routine's address instead of the thread handle.
// PON_TEST: conv=thiscall ret=ptr stub=0x0017BF39:{0x1234|0x5678}
PON_FUNC(0x0016C216) SG_SX3ResourceManager::SG_SX3ResourceManager() {
    m_requests.m_map = NULL;
    m_requests.m_mapSize = 0;
    m_requests.m_offset = 0;
    m_requests.m_size = 0;
    m_quit = 0;
    g_resourceManager = this;
    RtlInitializeCriticalSection(&m_lock);
    m_workerThread = CreateThread(NULL, 0, SG_WorkerThreadProc, this, 0, NULL);
    SetThreadPriority(m_workerThread, 1);
    RtlInitializeCriticalSection(&m_screenLock);
    m_screenThread = CreateThread(NULL, 0, SG_LoadingScreenThreadProc, this, 0, NULL);
    SetThreadPriority((HANDLE)&SG_LoadingScreenThreadProc, 1);
}

// Slot 12: the scalar deleting destructor.
// PON_TEST: conv=thiscall args={0|1} ret=ptr stub=0x0016C0DD:{0}
PON_FUNC(0x0016C29F) void* SG_SX3ResourceManager::DeletingDestructor(u32 flags) {
    Destruct();
    if (flags & 1)
        operator delete(this);
    return this;
}

// ---- the request deque (2) -------------------------------------------------------------------------
// _CxxThrowException never returns: the run ends at that call.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0016C2BB) void SGRequestDeque::_Xlen() const {
    SGResThrow<std::length_error>("deque<T> too long", &g_throwInfo_length_error);
}

// Grows the map of blocks by at least `count` (by half, at least 8). The copies and
// fills are stubbed (their arguments are compared) so that a map near max_size
// (the _Xlen path; _Xlen's stub returns) costs nothing.
// PON_TEST: conv=thiscall args={1|2|9} ret=void seeds=64 poke=0x4F000104:{0|0x40100000|0x40100000}
// PON_TEST: poke=0x4F000108:{0|4|8|20|0x1D41D40|0x1D41D41} poke=0x4F00010C:{0|1|3|7|19} stub=0x00046D72:{0x40200000}
PON_FUNC(0x0016C2FB) void SGRequestDeque::_Growmap(u32 count) {
    if (max_size() - m_mapSize < count)
        _Xlen();
    u32 inc = m_mapSize / 2;
    if (inc < 8)
        inc = 8;
    if (count < inc && m_mapSize <= max_size() - inc)
        count = inc;
    u32 blockOffset = m_offset;
    SGResourceRequest** newMap = (SGResourceRequest**)operator new((m_mapSize + count) * sizeof(SGResourceRequest*));
    SGResourceRequest** ptr =
        SGReq_Uninitialized_copy(m_map + blockOffset, m_map + m_mapSize, newMap + blockOffset, m_alval);
    if (blockOffset <= count) {
        ptr = SGReq_Uninitialized_copy(m_map, m_map + blockOffset, ptr, m_alval);
        SGReq_fill_n(ptr, count - blockOffset, NULL);
        SGReq_fill_n(newMap, blockOffset, NULL);
    } else {
        SGReq_Uninitialized_copy(m_map, m_map + count, ptr, m_alval);
        ptr = SGReq_Uninitialized_copy(m_map + count, m_map + blockOffset, newMap, m_alval);
        SGReq_fill_n(ptr, count, NULL);
    }
    if (m_map != NULL)
        operator delete(m_map);
    m_map = newMap;
    m_mapSize += count;
}

// PON_TEST: conv=thiscall args=ptr ret=void seeds=48 poke=0x4F000104:0x40100000 poke=0x4F000108:{1|4|8}
// PON_TEST: poke=0x4F00010C:{0|1|3} poke=0x4F000110:{0|1|2|7} poke=0x40100000:{0|0x40200000} poke=0x40100004:{0|0x40210000}
// PON_TEST: poke=0x40100008:{0|0x40220000} poke=0x4010000C:{0|0x40230000} stub=0x0016C2FB:{0} stub=0x00046D72:{0x40300000}
PON_FUNC(0x0016C400) void SGRequestDeque::push_back(const SGResourceRequest& value) {
    if (m_mapSize <= m_size + 1)
        _Growmap(1);
    u32 offset = m_offset + m_size;
    u32 block = offset;
    if (m_mapSize <= block)
        block -= m_mapSize;
    if (m_map[block] == NULL)
        m_map[block] = (SGResourceRequest*)operator new(sizeof(SGResourceRequest));
    SGRequest_Construct(m_map[block], value);
    ++m_size;
}

// Queues a request (counting it on the manager and on its cluster).
// PON_TEST: conv=thiscall args=0x40000100 ret=void poke=0x40000100:{0|1|2|3|-1} poke=0x40000104:{0|0x40100000} shallow=0x0014A7A0
PON_FUNC(0x0016C45B) void SG_SX3ResourceManager::AddRequest(SGResourceRequest* request) {
    suCriticalSection lock(&m_lock);
    m_pendingRequests++;
    if (request->m_type >= 0 && request->m_type <= 2 && request->m_cluster != NULL)
        ((u16*)&request->m_cluster->m_64)[1]++;
    m_requests.push_back(*request);
}

// ---- the vftable slots that queue requests ------------------------------------------------------
// Slot 9: the actor's data, or NULL after queueing (or doing) its load; a
// writeback (an address to store the data in) waits on the entry until it is loaded.
// PON_TEST: conv=thiscall args=str:hero,{0|0x40100000},ptr,{0|0x40200000},{0|0x40300000} ret=ptr seeds=48
// PON_TEST: poke=0x4F000100:0x002AE174 stub=0x0016ABAF:{0|0x40400000|0x40400000} poke=0x40400008:{0|0x40500000}
// PON_TEST: poke=0x0033EBE0:{0|1} stub=0x0016AB67:{0x40600000}
PON_FUNC(0x0016C4BF) void* SG_SX3ResourceManager::LoadActor(const char* name, u32* outData, SX3StreamCluster* cluster,
                                                           u32* hashIn, void* writeback) {
    u32 hash;
    if (hashIn != NULL) {
        hash = *hashIn;
    } else {
        StrLowerAscii_00211E30((char*)name);
        hash = Hash_String(name);
    }
    SX3ActorEntry* actor = FindActor(hash, NULL);
    if (actor == NULL) {
        AddActor(hash);
        SGResourceRequest request;
        request.m_type = 2;
        strcpy(request.m_name, name);
        request.m_cluster = cluster;
        if (g_levelLoaded_0033EBE0)
            AddRequest(&request);
        else
            WorkerThread_LoadActor(&request);
        return NULL;
    }
    if (outData != NULL)
        *outData = actor->m_0C;
    if (actor->m_actor == NULL && writeback != NULL) {
        RimTrace("RESMAN: storing writeback %x for %x\n", writeback, actor->m_hash);
        actor->m_writebacks.AddTailValue(*(SX3ActorWriteback*)&writeback, "ahwriteback");
    }
    return actor->m_actor;
}

// Slot 6: queues (or does) the geometry load of a cluster with chunks; while the
// level is reloaded in place, an already loaded cluster (flag 8) is only relinked.
// PON_TEST: conv=thiscall args=str:lvl,0x40100000,0x40200000 ret=bool seeds=32 poke=0x40100024:{0|1}
// PON_TEST: poke=0x4F000139:{0|1} poke=0x40100020:{0|8} poke=0x0033EBE0:{0|1}
PON_FUNC(0x0016C58D) bool SG_SX3ResourceManager::LoadClusterGeometry(void* levelName, SX3StreamCluster* cluster,
                                                                     void* geometry) {
    if (cluster->m_chunkCount != 0) {
        SGResourceRequest request;
        request.m_type = 0;
        strcpy(request.m_name, (const char*)levelName);
        request.m_cluster = cluster;
        request.m_geometry = geometry;
        if (m_busy && (cluster->m_flags & 8)) {
            SetupClusterGeometry(cluster, geometry, false);
            MarkLoadedZones(&request);
        } else if (g_levelLoaded_0033EBE0) {
            AddRequest(&request);
        } else {
            WorkerThread_LoadClusterGeometry(&request);
        }
    }
    return true;
}

// Slot 7: queues (or does) the material / texture load of a cluster with chunks,
// unless the level is reloaded in place and the cluster is loaded (flag 8).
// PON_TEST: conv=thiscall args=str:lvl,0x40100000,0x40200000 ret=bool seeds=32 poke=0x40100024:{0|1}
// PON_TEST: poke=0x4F000139:{0|1} poke=0x40100020:{0|8} poke=0x0033EBE0:{0|1}
PON_FUNC(0x0016C60A) bool SG_SX3ResourceManager::LoadClusterMaterials(void* levelName, SX3StreamCluster* cluster,
                                                                      void* geometry) {
    if (cluster->m_chunkCount != 0 && !(m_busy && (cluster->m_flags & 8))) {
        SGResourceRequest request;
        request.m_type = 1;
        strcpy(request.m_name, (const char*)levelName);
        request.m_geometry = geometry;
        request.m_cluster = cluster;
        if (g_levelLoaded_0033EBE0)
            AddRequest(&request);
        else
            WorkerThread_LoadMaterials(&request);
    }
    return true;
}

// Request 3: clears bit 0 of the game flags once the queue gets there.
// PON_TEST: conv=thiscall ret=void poke=0x0033EBE0:{0|1} poke=0x002EED30:{0|1|3}
PON_FUNC(0x0016C673) void SG_SX3ResourceManager::QueueClearFlag() {
    SGResourceRequest request;
    request.m_type = 3;
    if (g_levelLoaded_0033EBE0)
        AddRequest(&request);
    else
        g_sgResGameFlags_002EED30 &= ~1u;
}
