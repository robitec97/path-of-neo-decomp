// StaticInitializers.cpp - the game's C++ dynamic initializers and their atexit
// destructors: the functions MSVC generates for global objects (`??__E` "dynamic
// initializer for 'x'", `??__F` "dynamic atexit destructor for 'x'"),
// 0x00218D20-0x0021A53B and 0x0021AF00-0x0021BA59.
//
// Observed: _cinit (0x0017FB94) calls every non-null entry of the table
// 0x002CD034-0x002CD57C (.CRT$XCU, link order), once, before main(): the
// game's 281 (0x002CD034-0x002CD494, this file), eight of the XDK libraries
// (D3D, XGRPH, DSOUND, XPP sections; the port replaces them) and Havok's 50
// (0x002CD4B8-0x002CD57C, HavokStaticInitializers.cpp). Each initializer
// constructs one object (or array) and, when the object has a destructor,
// registers the matching `??__F` function with atexit; those follow the
// initializers in the same order (0x0021AF00...). Objects whose constructor
// MSVC could evaluate at compile time are initialised statically (.data) and
// their initializer only registers the destructor: 114 of the 116 std::string
// objects (empty, capacity 15; one in most translation units, e.g. 0x002D8994
// of XBInput.cpp, so probably a static in a common header), arrays and objects
// with inline constructors.
//
// The original source is the global definitions in each file (`RpgInterface
// g_rpgInterface;`); clang would generate these functions inside one
// `_GLOBAL__sub_I` function per file, so they are written out here, one per
// original function, calling the constructors and destructors reconstructed in
// the objects' own files (bound by address; names with the address are local
// to this file). The port runs the original table, so every entry needs a
// function at its original address (port/host/main.c).
//
// Unoptimised code: MG_DripText.cpp's four initializers (0x00219DEB-0x00219E8A)
// and the destructor of its string (0x0021B6C1) have frames and counted loops on
// the stack (the file was compiled without optimisation); only their effects
// are reconstructed.
#include <pon/pon.h>

#include "SU/DkString.h"
#include "SU/SU_DataSet.h"

extern "C" {
int atexit(void (*fn)());      // CRT 0x001F99F2 (config/symbols.tsv)
double sin(double x);          // CRT 0x001FA0A4 (config/symbols.d/VectorMath.tsv)
double cos(double x);          // CRT 0x001F9FF4
}

// The C++ runtime's array helpers (MSVC `eh vector constructor/destructor iterator`).
void __stdcall eh_vector_constructor_iterator_001F93BA(void* p, u32 size, s32 count, void* ctor, void* dtor);
void __stdcall eh_vector_destructor_iterator_001F92F8(void* p, u32 size, s32 count, void* dtor);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// ---- SU_DataSet_Registration.h: the registered data set types -----------------------------
template <class T> suDataSet* suDataSetCreate();   // defined per type in SU_DataSet.cpp
#define SU_DATASET_TYPE(T) \
    class T;               \
    extern suDataSetRegistration g_##T##_registration;   // SU_DataSet.cpp (PON_DATA)
SU_DATASET_TYPE(sgShader_Lit)
SU_DATASET_TYPE(sgShader_Unlit)
SU_DATASET_TYPE(sgShader_Screen)
SU_DATASET_TYPE(sgShader_Screen4x)
SU_DATASET_TYPE(sgShader_DepthMap)
SU_DATASET_TYPE(sgShader_Screen_DOF)
SU_DATASET_TYPE(sgShader_Screen_NormalMap_Pass2)
SU_DATASET_TYPE(sgShader_NeovisionScreenCopy)
SU_DATASET_TYPE(sgShader_ScreenColorConvert)
SU_DATASET_TYPE(sgShader_ScreenColorSaturation)
SU_DATASET_TYPE(sgShader_Filter)
SU_DATASET_TYPE(sgShader_TechnicolorScreenCopy)
SU_DATASET_TYPE(sgShader_Screen_SXColorControl)
SU_DATASET_TYPE(sgShader_Screen_PossessionTextureBlender)
SU_DATASET_TYPE(sgShader_1BoneLit)
SU_DATASET_TYPE(sgShader_2BoneLit)
SU_DATASET_TYPE(sgShader_4BoneLit)
SU_DATASET_TYPE(sgShader_1BoneLitMapped)
SU_DATASET_TYPE(sgShader_2BoneLitMapped)
SU_DATASET_TYPE(sgShader_4BoneLitMapped)
SU_DATASET_TYPE(sgShader_1BoneUnlit)
SU_DATASET_TYPE(sgShader_2BoneUnlit)
SU_DATASET_TYPE(sgShader_4BoneUnlit)
SU_DATASET_TYPE(sgShader_1Bone_DOF)
SU_DATASET_TYPE(sgShader_2Bone_DOF)
SU_DATASET_TYPE(sgShader_4Bone_DOF)
SU_DATASET_TYPE(sgShader_SkeletonFast_Codevision)
SU_DATASET_TYPE(sgShader_1Bone_Ghosted)
SU_DATASET_TYPE(sgShader_2Bone_Ghosted)
SU_DATASET_TYPE(sgShader_4Bone_Ghosted)
SU_DATASET_TYPE(sgShader_1Bone_Possession)
SU_DATASET_TYPE(sgShader_2Bone_Possession)
SU_DATASET_TYPE(sgShader_4Bone_Possession)
SU_DATASET_TYPE(sgShader_1Bone_DepthOnly)
SU_DATASET_TYPE(sgShader_2Bone_DepthOnly)
SU_DATASET_TYPE(sgShader_4Bone_DepthOnly)
SU_DATASET_TYPE(sgShader_1Bone_NM_Pass0)
SU_DATASET_TYPE(sgShader_2Bone_NM_Pass0)
SU_DATASET_TYPE(sgShader_4Bone_NM_Pass0)
SU_DATASET_TYPE(sgShader_1Bone_NM_Pass1)
SU_DATASET_TYPE(sgShader_2Bone_NM_Pass1)
SU_DATASET_TYPE(sgShader_4Bone_NM_Pass1)
SU_DATASET_TYPE(sgShader_1Bone_NM_Pass2)
SU_DATASET_TYPE(sgShader_2Bone_NM_Pass2)
SU_DATASET_TYPE(sgShader_4Bone_NM_Pass2)
SU_DATASET_TYPE(sgShader_1Bone_ShadowReceiver)
SU_DATASET_TYPE(sgShader_2Bone_ShadowReceiver)
SU_DATASET_TYPE(sgShader_4Bone_ShadowReceiver)
SU_DATASET_TYPE(sgShader_1BoneCodevision)
SU_DATASET_TYPE(sgShader_2BoneCodevision)
SU_DATASET_TYPE(sgShader_4BoneCodevision)
SU_DATASET_TYPE(sgShader_1BoneCel)
SU_DATASET_TYPE(sgShader_2BoneCel)
SU_DATASET_TYPE(sgShader_4BoneCel)
SU_DATASET_TYPE(sgShader_Background_Lit)
SU_DATASET_TYPE(sgShader_Background_Unlit)
SU_DATASET_TYPE(sgShader_BackgroundCodeVision)
SU_DATASET_TYPE(sgShader_Background_DOF)
SU_DATASET_TYPE(sgShader_Background_DepthOnly)
SU_DATASET_TYPE(sgShader_Background_ShadowCaster)
SU_DATASET_TYPE(sgShader_Background_ShadowReceiver)
SU_DATASET_TYPE(sgShader_Background_ProjectedVertex)
SU_DATASET_TYPE(sgShader_Background_NM_Pass0)
SU_DATASET_TYPE(sgShader_Background_NM_Pass1)
SU_DATASET_TYPE(sgShader_Background_NM_Specular)
SU_DATASET_TYPE(sgShader_MotionVector)
SU_DATASET_TYPE(sgShader_Particle)
SU_DATASET_TYPE(sgShader_ParticleCodevision)
SU_DATASET_TYPE(sgShader_ParticleVolume)
SU_DATASET_TYPE(sgShader_Particle_BulletTrail)
#undef SU_DATASET_TYPE

// ---- layouts of the objects as far as their initializers touch them ------------------------
struct StaticObject;           // an object seen only through its constructor and destructor
template <u32 N> struct Storage {
    u8 m_bytes[N];
};
struct VptrObject {            // an object whose (inline) destructor only stores a vftable
    const void* m_vptr;
};
struct Vec4Init {
    f32 x, y, z, w;
};
// SX2Attachment (SX2AnimPlayerCallback.h): what its inline constructor sets.
struct SX2AttachmentInit {
    u32 m_flags;               // 0x00
    s32 m_hardpoint;           // 0x04: -1 free
    void* m_object;            // 0x08
    void* m_actor;             // 0x0C
    u8 m_offset[0x40];         // 0x10: Mat4
    u8 m_active;               // 0x50
    u8 m_useOffset;            // 0x51
    u8 m_52[2];
};
PON_SIZE(SX2AttachmentInit, 0x54);
// One code-rain cell (MG_DripText.cpp, 0x14 bytes).
struct mgDripCellInit {
    f32 m_00, m_04, m_08, m_0C;
    u8 m_10;
    u8 m_11[3];
};
PON_SIZE(mgDripCellInit, 0x14);
// A particle vertex (0x18 bytes): position, colour, uv.
struct ParticleVertexInit {
    f32 m_x, m_y, m_z;         // 0x00
    u32 m_colour;              // 0x0C
    f32 m_u, m_v;              // 0x10
};
PON_SIZE(ParticleVertexInit, 0x18);
struct Words3Init {
    u32 m_value[3];
};
struct Words4Init {
    u32 m_value[4];
};
struct Record4CInit {          // 0x4C bytes whose first member is a Vec4
    f32 m_value[4];
    u8 m_10[0x4C - 0x10];
};
PON_SIZE(Record4CInit, 0x4C);
// A clock (0x18 bytes at 0x00374E50; names descriptive).
struct ClockInit {
    u8 m_paused;               // 0x00
    u8 m_01[7];
    u64 m_start;               // 0x08: time stamp counter
    u64 m_elapsed;             // 0x10
};
PON_SIZE(ClockInit, 0x18);

static const f32 kPi = 3.14159265f;

// ---- functions of other files (bound by address) ----------------------------------------------
// the empty function (`ret`; every empty function was folded there) (Matrix/Scripts/MainScript.cpp)
void __thiscall EmptyFunction_00023ECD(void* self);
PON_REF(0x00023ECD, &EmptyFunction_00023ECD);
// ScriptActor::ScriptActor (Matrix/Scripts/ScripterCams.cpp)
void* __thiscall ScriptActor_Ctor_0003967B(void* self);
PON_REF(0x0003967B, &ScriptActor_Ctor_0003967B);
// SaveGame::SaveGame (unknown/LoadSaveManager.cpp)
void* __thiscall SaveGame_Ctor_0003C5E2(void* self);
PON_REF(0x0003C5E2, &SaveGame_Ctor_0003C5E2);
// SU_LinkList<MoviePending>::~SU_LinkList (Matrix/Shared/General/MoviePlayer.cpp)
void __thiscall SU_LinkList_MoviePending_Dtor_0003DEC0(void* self);
PON_REF(0x0003DEC0, &SU_LinkList_MoviePending_Dtor_0003DEC0);
// RpgInterface::~RpgInterface (unknown/RpgInterface.cpp)
void __thiscall RpgInterface_Dtor_0003F4BD(void* self);
PON_REF(0x0003F4BD, &RpgInterface_Dtor_0003F4BD);
// RpgInterface::RpgInterface (unknown/RpgInterface.cpp)
void* __thiscall RpgInterface_Ctor_0003F4C5(void* self);
PON_REF(0x0003F4C5, &RpgInterface_Ctor_0003F4C5);
// CSX3Heap::CSX3Heap (unknown/SX3Heap.cpp)
void* __thiscall CSX3Heap_Ctor_000473CB(void* self);
PON_REF(0x000473CB, &CSX3Heap_Ctor_000473CB);
// CSX3Heap::~CSX3Heap (unknown/SX3Heap.cpp)
void __thiscall CSX3Heap_Dtor_0004740C(void* self);
PON_REF(0x0004740C, &CSX3Heap_Dtor_0004740C);
// CSX3Player::~CSX3Player (Matrix/Shared/General/SX3Player.cpp)
void __thiscall CSX3Player_Dtor_00049070(void* self);
PON_REF(0x00049070, &CSX3Player_Dtor_00049070);
// CSX3Player::CSX3Player (Matrix/Shared/General/SX3Player.cpp)
void* __thiscall CSX3Player_Ctor_000491E5(void* self);
PON_REF(0x000491E5, &CSX3Player_Ctor_000491E5);
// SX3ListSet_002F3200::~SX3ListSet_002F3200 (Matrix/Shared/General/SX3Player.cpp)
void __thiscall SX3ListSet_002F3200_Dtor_0004943A(void* self);
PON_REF(0x0004943A, &SX3ListSet_002F3200_Dtor_0004943A);
// SX3ListSet_002F3200::SX3ListSet_002F3200 (Matrix/Shared/General/SX3Player.cpp)
void* __thiscall SX3ListSet_002F3200_Ctor_00049563(void* self);
PON_REF(0x00049563, &SX3ListSet_002F3200_Ctor_00049563);
// SX3AIOverlord_Dtor_0009CB46 (Matrix/Shared/AI/SX3AIOverlord.cpp)
void __thiscall SX3AIOverlord_Dtor_0009CB46(void* self);
PON_REF(0x0009CB46, &SX3AIOverlord_Dtor_0009CB46);
// SX3AIOverlord::SX3AIOverlord (Matrix/Shared/AI/SX3AIOverlord.cpp)
void* __thiscall SX3AIOverlord_Ctor_0009D53A(void* self);
PON_REF(0x0009D53A, &SX3AIOverlord_Ctor_0009D53A);
// LOSCache::LOSCache (Matrix/Shared/AI/SX3AIOverlord.cpp)
void* __thiscall LOSCache_Ctor_0009DBE1(void* self);
PON_REF(0x0009DBE1, &LOSCache_Ctor_0009DBE1);
// SX3NavMeshManager::SX3NavMeshManager (Matrix/Shared/AI/SX3NavMesh.cpp)
void* __thiscall SX3NavMeshManager_Ctor_0009FEE0(void* self);
PON_REF(0x0009FEE0, &SX3NavMeshManager_Ctor_0009FEE0);
// SX3NavMesh::SX3NavMesh (Matrix/Shared/AI/SX3NavMesh.cpp)
void* __thiscall SX3NavMesh_Ctor_000A0536(void* self);
PON_REF(0x000A0536, &SX3NavMesh_Ctor_000A0536);
// SX3NavMesh::~SX3NavMesh (Matrix/Shared/AI/SX3NavMesh.cpp)
void __thiscall SX3NavMesh_Dtor_000A4F47(void* self);
PON_REF(0x000A4F47, &SX3NavMesh_Dtor_000A4F47);
// SX3TaskList::SX3TaskList (Matrix/Shared/AI/SX3Scheduler.cpp)
void* __thiscall SX3TaskList_Ctor_000A50C3(void* self);
PON_REF(0x000A50C3, &SX3TaskList_Ctor_000A50C3);
// SX3Scheduler::~SX3Scheduler (Matrix/Shared/AI/SX3Scheduler.cpp)
void __thiscall SX3Scheduler_Dtor_000A5367(void* self);
PON_REF(0x000A5367, &SX3Scheduler_Dtor_000A5367);
// SX3Scheduler::SX3Scheduler (Matrix/Shared/AI/SX3Scheduler.cpp)
void* __thiscall SX3Scheduler_Ctor_000A5388(void* self);
PON_REF(0x000A5388, &SX3Scheduler_Ctor_000A5388);
// RenderViewport::RenderViewport (unknown/RenderPlatform.cpp)
void* __thiscall RenderViewport_Ctor_000A68D0(void* self);
PON_REF(0x000A68D0, &RenderViewport_Ctor_000A68D0);
// SX3Material::~SX3Material (Matrix/Shared/Rendering/SX3Material.cpp)
void __thiscall SX3Material_Dtor_000A8B94(void* self);
PON_REF(0x000A8B94, &SX3Material_Dtor_000A8B94);
// SX3LibraryTree::Clear (Matrix/Shared/Rendering/SX3MaterialLibrary.cpp)
void __thiscall SX3LibraryTree_Clear_000A9079(void* self);
PON_REF(0x000A9079, &SX3LibraryTree_Clear_000A9079);
// SX2ActorSoundSlot::SX2ActorSoundSlot (Matrix/Shared/ActorSystem/SX2Actor.cpp)
void* __thiscall SX2ActorSoundSlot_Ctor_000AF589(void* self);
PON_REF(0x000AF589, &SX2ActorSoundSlot_Ctor_000AF589);
// SX3CritterAnimSet::SX3CritterAnimSet (Matrix/Shared/ActorSystem/SX3Critters.cpp)
void* __thiscall SX3CritterAnimSet_Ctor_000BBE27(void* self);
PON_REF(0x000BBE27, &SX3CritterAnimSet_Ctor_000BBE27);
// CTicker::~CTicker (NoisePilot3/unknown/Ticker.cpp)
void __thiscall CTicker_Dtor_000F0620(void* self);
PON_REF(0x000F0620, &CTicker_Dtor_000F0620);
// CTicker::CTicker (NoisePilot3/unknown/Ticker.cpp)
void* __thiscall CTicker_Ctor_000F0657(void* self);
PON_REF(0x000F0657, &CTicker_Ctor_000F0657);
// hkVector4::hkVector4
void* __thiscall hkVector4_Ctor_000FA33B(void* self);
PON_REF(0x000FA33B, &hkVector4_Ctor_000FA33B);
// hkCdPointCollector::~hkCdPointCollector
void __thiscall hkCdPointCollector_Dtor_000FC6A1(void* self);
PON_REF(0x000FC6A1, &hkCdPointCollector_Dtor_000FC6A1);
// SX2AnimatedCollector::SX2AnimatedCollector (Matrix/Shared/havok/SX2CharacterController.cpp)
void* __thiscall SX2AnimatedCollector_Ctor_000FC6A8(void* self);
PON_REF(0x000FC6A8, &SX2AnimatedCollector_Ctor_000FC6A8);
// SX2PhantomLimbCollider::SX2PhantomLimbCollider (Matrix/Shared/havok/SX2CharacterController.cpp)
void* __thiscall SX2PhantomLimbCollider_Ctor_000FC76F(void* self);
PON_REF(0x000FC76F, &SX2PhantomLimbCollider_Ctor_000FC76F);
// SX2PenetrationPointCollector::SX2PenetrationPointCollector (Matrix/Shared/havok/SX2CharacterController.cpp)
void* __thiscall SX2PenetrationPointCollector_Ctor_000FD740(void* self);
PON_REF(0x000FD740, &SX2PenetrationPointCollector_Ctor_000FD740);
// SX2PenetrationPointCollector::~SX2PenetrationPointCollector (Matrix/Shared/havok/SX2CharacterController.cpp)
void __thiscall SX2PenetrationPointCollector_Dtor_000FE41F(void* self);
PON_REF(0x000FE41F, &SX2PenetrationPointCollector_Dtor_000FE41F);
// SX2SurfaceMaterial::SX2SurfaceMaterial (Matrix/Shared/havok/SX2CollisionMesh.cpp)
void* __thiscall SX2SurfaceMaterial_Ctor_000FFAB3(void* self);
PON_REF(0x000FFAB3, &SX2SurfaceMaterial_Ctor_000FFAB3);
// Mat4::Mat4(const Vec4&, x4) (src/unknown/Matrix.cpp)
void* __thiscall Mat4_Ctor_001100F5(void* self, const Vec4Init* row0, const Vec4Init* row1, const Vec4Init* row2, const Vec4Init* row3);
PON_REF(0x001100F5, &Mat4_Ctor_001100F5);
// Mat4::Mat4_0011012B (unknown/Matrix.cpp)
void* __thiscall Mat4_CopyCtor_0011012B(void* self, const void* other);
PON_REF(0x0011012B, &Mat4_CopyCtor_0011012B);
// MatrixTransform::MatrixTransform (unknown/VectorMath.cpp)
void* __thiscall MatrixTransform_Ctor_00113512(void* self);
PON_REF(0x00113512, &MatrixTransform_Ctor_00113512);
// suTimer::suTimer (unknown/RimTrace.cpp)
void* __thiscall suTimer_Ctor_001173B2(void* self);
PON_REF(0x001173B2, &suTimer_Ctor_001173B2);
// suTimer::~suTimer
void __thiscall suTimer_Dtor_001173FF(void* self);
PON_REF(0x001173FF, &suTimer_Dtor_001173FF);
// SU_LinkList<RimLoadData>::~SU_LinkList
void __thiscall SU_LinkList_RimLoadData_Dtor_0012C73F(void* self);
PON_REF(0x0012C73F, &SU_LinkList_RimLoadData_Dtor_0012C73F);
// RimRunTimeManager::~RimRunTimeManager (Matrix/Shared/RIM/rimRunTime.cpp)
void __thiscall RimRunTimeManager_Dtor_0012CD24(void* self);
PON_REF(0x0012CD24, &RimRunTimeManager_Dtor_0012CD24);
// RimRunTimeManager::RimRunTimeManager (Matrix/Shared/RIM/rimRunTime.cpp)
void* __thiscall RimRunTimeManager_Ctor_0012CE48(void* self);
PON_REF(0x0012CE48, &RimRunTimeManager_Ctor_0012CE48);
// LouieNameList_DeleteAll (Louie/LouieFile.cpp)
void __thiscall LouieNameList_DeleteAll_00139211(void* self);
PON_REF(0x00139211, &LouieNameList_DeleteAll_00139211);
// LouieLinkList_Construct (Louie/LouieFile.cpp)
void* __thiscall LouieLinkList_Construct_001397DC(void* self);
PON_REF(0x001397DC, &LouieLinkList_Construct_001397DC);
// LouieHookList::~SUList (Louie/LouieFile.cpp)
void __thiscall LouieHookList_Dtor_0013A654(void* self);
PON_REF(0x0013A654, &LouieHookList_Dtor_0013A654);
// LouieHookList::Clear (Louie/LouieFile.cpp)
void* __thiscall LouieHookList_Clear_0013A7E0(void* self);
PON_REF(0x0013A7E0, &LouieHookList_Clear_0013A7E0);
// LouieFontTree_Destroy (Louie/LouieFile.cpp)
void __thiscall LouieFontTree_Destroy_0013AA2C(void* self);
PON_REF(0x0013AA2C, &LouieFontTree_Destroy_0013AA2C);
// LouieFontSource::LouieFontSource (Louie/LouieFont.cpp)
void* __thiscall LouieFontSource_Ctor_0013CDF8(void* self);
PON_REF(0x0013CDF8, &LouieFontSource_Ctor_0013CDF8);
// LouieTextSource::~LouieTextSource (Louie/LouieTextSource.cpp)
void __thiscall LouieTextSource_Dtor_00147706(void* self);
PON_REF(0x00147706, &LouieTextSource_Dtor_00147706);
// LouieTextSource::LouieTextSource (Louie/LouieTextSource.cpp)
void* __thiscall LouieTextSource_Ctor_00147A5D(void* self);
PON_REF(0x00147A5D, &LouieTextSource_Ctor_00147A5D);
// CChain<int>::shutdown (Matrix/Shared/Streaming/SX3ResourceManager.cpp)
void __thiscall CChainInt_shutdown_0014BBD5(void* self);
PON_REF(0x0014BBD5, &CChainInt_shutdown_0014BBD5);
// XB_ReadTimeStamp (src/unknown/XBInput.cpp): rdtsc
u64 XB_ReadTimeStamp_00155A94();
PON_REF(0x00155A94, &XB_ReadTimeStamp_00155A94);
// XBMemoryMap::XBMemoryMap (unknown/XBMemory.cpp)
void* __thiscall XBMemoryMap_Ctor_00156B69(void* self);
PON_REF(0x00156B69, &XBMemoryMap_Ctor_00156B69);
// XBMemoryMap::~XBMemoryMap (unknown/XBMemory.cpp)
void __thiscall XBMemoryMap_Dtor_00156B7F(void* self);
PON_REF(0x00156B7F, &XBMemoryMap_Dtor_00156B7F);
// XBPackedResource::XBPackedResource (Matrix/xbox/Code/General/XBResource.cpp)
void* __thiscall XBPackedResource_Ctor_00156D4B(void* self);
PON_REF(0x00156D4B, &XBPackedResource_Ctor_00156D4B);
// XBPackedResource::~XBPackedResource (Matrix/xbox/Code/General/XBResource.cpp)
void __thiscall XBPackedResource_Dtor_00156E8C(void* self);
PON_REF(0x00156E8C, &XBPackedResource_Dtor_00156E8C);
// mgDripVertex::mgDripVertex (SG/MG_DripText.cpp)
void* __thiscall mgDripVertex_Ctor_0015D29C(void* self);
PON_REF(0x0015D29C, &mgDripVertex_Ctor_0015D29C);
// mgFxSaved::Construct (unknown/DisplayEffects.cpp)
void* __thiscall mgFxSaved_Construct_0015D6DB(void* self);
PON_REF(0x0015D6DB, &mgFxSaved_Construct_0015D6DB);
// mgFxVec4Array::Construct (unknown/DisplayEffects.cpp)
void* __thiscall mgFxVec4Array_Construct_0015E230(void* self);
PON_REF(0x0015E230, &mgFxVec4Array_Construct_0015E230);
// sgParticleElement::~sgParticleElement (unknown/SG_ParticleElement.cpp)
void __thiscall sgParticleElement_Dtor_001661CE(void* self);
PON_REF(0x001661CE, &sgParticleElement_Dtor_001661CE);
// sgParticleElement::sgParticleElement (unknown/SG_ParticleElement.cpp)
void* __thiscall sgParticleElement_Ctor_001665AE(void* self);
PON_REF(0x001665AE, &sgParticleElement_Ctor_001665AE);
// SG_SX3ResourceManager::Destruct (SG/SG_SX3ResourceManager.cpp)
void __thiscall SG_SX3ResourceManager_Destruct_0016C0DD(void* self);
PON_REF(0x0016C0DD, &SG_SX3ResourceManager_Destruct_0016C0DD);
// SG_SX3ResourceManager::SG_SX3ResourceManager (SG/SG_SX3ResourceManager.cpp)
void* __thiscall SG_SX3ResourceManager_Ctor_0016C216(void* self);
PON_REF(0x0016C216, &SG_SX3ResourceManager_Ctor_0016C216);
// sgMatrixStack_Construct (SG/SG_SceneNode.cpp)
void* __thiscall sgMatrixStack_Construct_0016FC63(void* self);
PON_REF(0x0016FC63, &sgMatrixStack_Construct_0016FC63);
// sgBgVertexConstants::sgBgVertexConstants (SG/Shaders/SG_Shader_Background.cpp)
void* __thiscall sgBgVertexConstants_Ctor_00173440(void* self);
PON_REF(0x00173440, &sgBgVertexConstants_Ctor_00173440);
// sgMat4x2::sgMat4x2 (SG/Shaders/SG_Shader_MotionVector.cpp)
void* __thiscall sgMat4x2_Ctor_001743FF(void* self);
PON_REF(0x001743FF, &sgMat4x2_Ctor_001743FF);
// sgParticleVolumeConstants::sgParticleVolumeConstants (SG/Shaders/SG_Shader_Particle.cpp)
void* __thiscall sgParticleVolumeConstants_Ctor_001744E3(void* self);
PON_REF(0x001744E3, &sgParticleVolumeConstants_Ctor_001744E3);
// XBFont::XBFont (unknown/XBFont.cpp)
void* __thiscall XBFont_Ctor_00177B8F(void* self);
PON_REF(0x00177B8F, &XBFont_Ctor_00177B8F);
// XBFont::~XBFont (unknown/XBFont.cpp)
void __thiscall XBFont_Dtor_00177C7F(void* self);
PON_REF(0x00177C7F, &XBFont_Dtor_00177C7F);

// ---- the objects (bound by address) ------------------------------------------------------------
// CAudioManVector::`vftable' (RTTI)
extern const void* const CAudioManVector_vftable_0028A95C[];
PON_REF(0x0028A95C, &CAudioManVector_vftable_0028A95C);
// CChain<int>::`vftable' (RTTI)
extern const void* const CChainInt_vftable_002AB034[];
PON_REF(0x002AB034, &CChainInt_vftable_002AB034);
extern DkString g_string_002CD760;
PON_REF(0x002CD760, &g_string_002CD760);
extern DkString g_string_002CD900;
PON_REF(0x002CD900, &g_string_002CD900);
extern DkString g_string_002CD960;
PON_REF(0x002CD960, &g_string_002CD960);
extern DkString g_string_002CD97C;
PON_REF(0x002CD97C, &g_string_002CD97C);
extern DkString g_string_002CDC1C;
PON_REF(0x002CDC1C, &g_string_002CDC1C);
extern DkString g_string_002CDC3C;
PON_REF(0x002CDC3C, &g_string_002CDC3C);
extern DkString g_string_002CE458;
PON_REF(0x002CE458, &g_string_002CE458);
extern DkString g_string_002CE490;
PON_REF(0x002CE490, &g_string_002CE490);
extern DkString g_string_002CE4E4;
PON_REF(0x002CE4E4, &g_string_002CE4E4);
extern DkString g_string_002CE500;
PON_REF(0x002CE500, &g_string_002CE500);
extern DkString g_string_002CE51C;
PON_REF(0x002CE51C, &g_string_002CE51C);
extern DkString g_string_002CED70;
PON_REF(0x002CED70, &g_string_002CED70);
extern DkString g_string_002CEDD8;
PON_REF(0x002CEDD8, &g_string_002CEDD8);
extern DkString g_string_002CF224;
PON_REF(0x002CF224, &g_string_002CF224);
extern DkString g_string_002CF244;
PON_REF(0x002CF244, &g_string_002CF244);
extern DkString g_string_002CFA80;
PON_REF(0x002CFA80, &g_string_002CFA80);
extern DkString g_string_002D0764;
PON_REF(0x002D0764, &g_string_002D0764);
extern DkString g_string_002D07AC;
PON_REF(0x002D07AC, &g_string_002D07AC);
extern DkString g_string_002D0D80;
PON_REF(0x002D0D80, &g_string_002D0D80);
extern DkString g_string_002D0D9C;
PON_REF(0x002D0D9C, &g_string_002D0D9C);
extern DkString g_string_002D0DB8;
PON_REF(0x002D0DB8, &g_string_002D0DB8);
extern DkString g_string_002D0DD8;
PON_REF(0x002D0DD8, &g_string_002D0DD8);
extern StaticObject g_sx3MaterialLibraries_002D0DF4;
PON_REF(0x002D0DF4, &g_sx3MaterialLibraries_002D0DF4);
extern DkString g_string_002D4A98;
PON_REF(0x002D4A98, &g_string_002D4A98);
extern DkString g_string_002D4AF8;
PON_REF(0x002D4AF8, &g_string_002D4AF8);
extern DkString g_string_002D4B24;
PON_REF(0x002D4B24, &g_string_002D4B24);
extern DkString g_string_002D4E30;
PON_REF(0x002D4E30, &g_string_002D4E30);
extern DkString g_string_002D4E88;
PON_REF(0x002D4E88, &g_string_002D4E88);
extern VptrObject g_np3Origin_002D551C;
PON_REF(0x002D551C, &g_np3Origin_002D551C);
extern VptrObject g_np3UnitY_002D552C;
PON_REF(0x002D552C, &g_np3UnitY_002D552C);
extern VptrObject g_np3UnitZ_002D553C;
PON_REF(0x002D553C, &g_np3UnitZ_002D553C);
extern VptrObject g_np3Zero_002D554C;
PON_REF(0x002D554C, &g_np3Zero_002D554C);
extern DkString g_string_002D5CFC;
PON_REF(0x002D5CFC, &g_string_002D5CFC);
extern DkString g_string_002D5D24;
PON_REF(0x002D5D24, &g_string_002D5D24);
extern DkString g_string_002D5EF4;
PON_REF(0x002D5EF4, &g_string_002D5EF4);
extern Vec4Init g_colourWhite_002D6F40;
PON_REF(0x002D6F40, &g_colourWhite_002D6F40);
extern f32 g_mathAxes_002D6FBC[6];
PON_REF(0x002D6FBC, &g_mathAxes_002D6FBC);
extern DkString g_string_002D79D0;
PON_REF(0x002D79D0, &g_string_002D79D0);
extern DkString g_string_002D79EC;
PON_REF(0x002D79EC, &g_string_002D79EC);
extern DkString g_string_002D7A38;
PON_REF(0x002D7A38, &g_string_002D7A38);
extern DkString g_string_002D7A54;
PON_REF(0x002D7A54, &g_string_002D7A54);
extern DkString g_string_002D7A70;
PON_REF(0x002D7A70, &g_string_002D7A70);
extern DkString g_string_002D7B58;
PON_REF(0x002D7B58, &g_string_002D7B58);
extern DkString g_string_002D7B94;
PON_REF(0x002D7B94, &g_string_002D7B94);
extern DkString g_string_002D7BF0;
PON_REF(0x002D7BF0, &g_string_002D7BF0);
extern DkString g_string_002D7C4C;
PON_REF(0x002D7C4C, &g_string_002D7C4C);
extern DkString g_string_002D7E90;
PON_REF(0x002D7E90, &g_string_002D7E90);
extern DkString g_string_002D7F48;
PON_REF(0x002D7F48, &g_string_002D7F48);
extern DkString g_string_002D7F68;
PON_REF(0x002D7F68, &g_string_002D7F68);
extern DkString g_string_002D8018;
PON_REF(0x002D8018, &g_string_002D8018);
extern DkString g_string_002D8034;
PON_REF(0x002D8034, &g_string_002D8034);
extern DkString g_string_002D8064;
PON_REF(0x002D8064, &g_string_002D8064);
extern DkString g_string_002D85BC;
PON_REF(0x002D85BC, &g_string_002D85BC);
extern DkString g_string_002D8620;
PON_REF(0x002D8620, &g_string_002D8620);
extern DkString g_string_002D8644;
PON_REF(0x002D8644, &g_string_002D8644);
extern DkString g_string_002D8660;
PON_REF(0x002D8660, &g_string_002D8660);
extern DkString g_string_002D86B8;
PON_REF(0x002D86B8, &g_string_002D86B8);
extern DkString g_string_002D86D8;
PON_REF(0x002D86D8, &g_string_002D86D8);
extern VptrObject g_chainInt_002D86F4;
PON_REF(0x002D86F4, &g_chainInt_002D86F4);
extern DkString g_string_002D88C8;
PON_REF(0x002D88C8, &g_string_002D88C8);
extern DkString g_string_002D8900;
PON_REF(0x002D8900, &g_string_002D8900);
extern DkString g_string_002D892C;
PON_REF(0x002D892C, &g_string_002D892C);
extern DkString g_string_002D8994;
PON_REF(0x002D8994, &g_string_002D8994);
extern DkString g_string_002D89B8;
PON_REF(0x002D89B8, &g_string_002D89B8);
extern DkString g_string_002D8A48;
PON_REF(0x002D8A48, &g_string_002D8A48);
extern f32 g_mgDripScaleDefault_002E10A0;
PON_REF(0x002E10A0, &g_mgDripScaleDefault_002E10A0);
extern DkString g_string_002E10B8;
PON_REF(0x002E10B8, &g_string_002E10B8);
extern DkString g_string_002E128C;
PON_REF(0x002E128C, &g_string_002E128C);
extern DkString g_string_002E12B0;
PON_REF(0x002E12B0, &g_string_002E12B0);
extern DkString g_string_002E1310;
PON_REF(0x002E1310, &g_string_002E1310);
extern DkString g_string_002E1380;
PON_REF(0x002E1380, &g_string_002E1380);
extern DkString g_string_002E139C;
PON_REF(0x002E139C, &g_string_002E139C);
extern DkString g_string_002E13BC;
PON_REF(0x002E13BC, &g_string_002E13BC);
extern DkString g_string_002E1450;
PON_REF(0x002E1450, &g_string_002E1450);
extern f32 g_nearZDefault_002E1490;
PON_REF(0x002E1490, &g_nearZDefault_002E1490);
extern DkString g_string_002E14A8;
PON_REF(0x002E14A8, &g_string_002E14A8);
extern DkString g_string_002E155C;
PON_REF(0x002E155C, &g_string_002E155C);
extern DkString g_string_002E15E4;
PON_REF(0x002E15E4, &g_string_002E15E4);
extern DkString g_string_002E1604;
PON_REF(0x002E1604, &g_string_002E1604);
extern DkString g_string_002E1640;
PON_REF(0x002E1640, &g_string_002E1640);
extern DkString g_string_002E16F4;
PON_REF(0x002E16F4, &g_string_002E16F4);
extern DkString g_string_002E1744;
PON_REF(0x002E1744, &g_string_002E1744);
extern DkString g_string_002E1780;
PON_REF(0x002E1780, &g_string_002E1780);
extern DkString g_string_002E17A0;
PON_REF(0x002E17A0, &g_string_002E17A0);
extern DkString g_string_002E1838;
PON_REF(0x002E1838, &g_string_002E1838);
extern DkString g_string_002E1858;
PON_REF(0x002E1858, &g_string_002E1858);
extern DkString g_string_002E18FC;
PON_REF(0x002E18FC, &g_string_002E18FC);
extern DkString g_string_002E1960;
PON_REF(0x002E1960, &g_string_002E1960);
extern DkString g_string_002E19A0;
PON_REF(0x002E19A0, &g_string_002E19A0);
extern DkString g_string_002E1A00;
PON_REF(0x002E1A00, &g_string_002E1A00);
extern DkString g_string_002E1A1C;
PON_REF(0x002E1A1C, &g_string_002E1A1C);
extern DkString g_string_002E1A40;
PON_REF(0x002E1A40, &g_string_002E1A40);
extern DkString g_string_002E1AA0;
PON_REF(0x002E1AA0, &g_string_002E1AA0);
extern DkString g_string_002E1AF8;
PON_REF(0x002E1AF8, &g_string_002E1AF8);
extern DkString g_string_002E1B18;
PON_REF(0x002E1B18, &g_string_002E1B18);
extern DkString g_string_002E1B90;
PON_REF(0x002E1B90, &g_string_002E1B90);
extern DkString g_string_002E1C2C;
PON_REF(0x002E1C2C, &g_string_002E1C2C);
extern DkString g_string_002E1C6C;
PON_REF(0x002E1C6C, &g_string_002E1C6C);
extern DkString g_string_002E1CA4;
PON_REF(0x002E1CA4, &g_string_002E1CA4);
extern DkString g_string_002E1CC8;
PON_REF(0x002E1CC8, &g_string_002E1CC8);
extern DkString g_string_002E1D4C;
PON_REF(0x002E1D4C, &g_string_002E1D4C);
extern DkString g_string_002E1D88;
PON_REF(0x002E1D88, &g_string_002E1D88);
extern DkString g_string_002E1E70;
PON_REF(0x002E1E70, &g_string_002E1E70);
extern DkString g_string_002E1FF8;
PON_REF(0x002E1FF8, &g_string_002E1FF8);
extern DkString g_string_002E2030;
PON_REF(0x002E2030, &g_string_002E2030);
extern DkString g_string_002E20A4;
PON_REF(0x002E20A4, &g_string_002E20A4);
extern DkString g_string_002E20F0;
PON_REF(0x002E20F0, &g_string_002E20F0);
extern DkString g_string_002E2158;
PON_REF(0x002E2158, &g_string_002E2158);
extern DkString g_string_002E225C;
PON_REF(0x002E225C, &g_string_002E225C);
extern DkString g_string_002E22C0;
PON_REF(0x002E22C0, &g_string_002E22C0);
extern DkString g_string_002E22E0;
PON_REF(0x002E22E0, &g_string_002E22E0);
extern DkString g_string_002E23E4;
PON_REF(0x002E23E4, &g_string_002E23E4);
extern DkString g_string_002E2498;
PON_REF(0x002E2498, &g_string_002E2498);
extern DkString g_string_002E26B0;
PON_REF(0x002E26B0, &g_string_002E26B0);
extern DkString g_string_002E2750;
PON_REF(0x002E2750, &g_string_002E2750);
extern DkString g_string_002E276C;
PON_REF(0x002E276C, &g_string_002E276C);
extern DkString g_string_002E2788;
PON_REF(0x002E2788, &g_string_002E2788);
extern DkString g_string_002E27A4;
PON_REF(0x002E27A4, &g_string_002E27A4);
extern DkString g_string_002E27C0;
PON_REF(0x002E27C0, &g_string_002E27C0);
extern f32 g_sgSpecularDefaultC_002E27DC;
PON_REF(0x002E27DC, &g_sgSpecularDefaultC_002E27DC);
extern f32 g_sgSpecularDefaultA_002E27E0;
PON_REF(0x002E27E0, &g_sgSpecularDefaultA_002E27E0);
extern f32 g_sgSpecularDefaultB_002E27E4;
PON_REF(0x002E27E4, &g_sgSpecularDefaultB_002E27E4);
extern DkString g_string_002E27E8;
PON_REF(0x002E27E8, &g_string_002E27E8);
extern DkString g_string_002E285C;
PON_REF(0x002E285C, &g_string_002E285C);
extern DkString g_string_002E28AC;
PON_REF(0x002E28AC, &g_string_002E28AC);
extern DkString g_string_002E28E8;
PON_REF(0x002E28E8, &g_string_002E28E8);
extern DkString g_string_002E2928;
PON_REF(0x002E2928, &g_string_002E2928);
extern DkString g_string_002E2948;
PON_REF(0x002E2948, &g_string_002E2948);
extern StaticObject g_b11Doors_002EA5A4;
PON_REF(0x002EA5A4, &g_b11Doors_002EA5A4);
extern StaticObject g_moviesExclusive_002EEBB4;
PON_REF(0x002EEBB4, &g_moviesExclusive_002EEBB4);
extern StaticObject g_moviesPending_002EEBC4;
PON_REF(0x002EEBC4, &g_moviesPending_002EEBC4);
extern StaticObject g_rpgInterface_002EEC14;
PON_REF(0x002EEC14, &g_rpgInterface_002EEC14);
extern StaticObject g_hkVector4_002EFB5C;
PON_REF(0x002EFB5C, &g_hkVector4_002EFB5C);
extern StaticObject g_saveGame_002EFB60;
PON_REF(0x002EFB60, &g_saveGame_002EFB60);
extern StaticObject g_heaps_002F2DC8;
PON_REF(0x002F2DC8, &g_heaps_002F2DC8);
extern StaticObject g_player_002F3040;
PON_REF(0x002F3040, &g_player_002F3040);
extern StaticObject g_listSet_002F3200;
PON_REF(0x002F3200, &g_listSet_002F3200);
extern f32 g_cos60_002F3A30;
PON_REF(0x002F3A30, &g_cos60_002F3A30);
extern f32 g_sin120_002F3A34;
PON_REF(0x002F3A34, &g_sin120_002F3A34);
extern f32 g_sin180_002F3A38;
PON_REF(0x002F3A38, &g_sin180_002F3A38);
extern f32 g_cosMinus120_002F3A3C;
PON_REF(0x002F3A3C, &g_cosMinus120_002F3A3C);
extern f32 g_sin60_002F3A40;
PON_REF(0x002F3A40, &g_sin60_002F3A40);
extern f32 g_sinMinus60_002F3A44;
PON_REF(0x002F3A44, &g_sinMinus60_002F3A44);
extern f32 g_sinMinus120_002F3A48;
PON_REF(0x002F3A48, &g_sinMinus120_002F3A48);
extern f32 g_cosMinus60_002F3A4C;
PON_REF(0x002F3A4C, &g_cosMinus60_002F3A4C);
extern f32 g_cos180_002F3A50;
PON_REF(0x002F3A50, &g_cos180_002F3A50);
extern f32 g_cos120_002F3A54;
PON_REF(0x002F3A54, &g_cos120_002F3A54);
extern StaticObject g_aiOverlord_002FBEA8;
PON_REF(0x002FBEA8, &g_aiOverlord_002FBEA8);
extern StaticObject g_losCache_002FD3C8;
PON_REF(0x002FD3C8, &g_losCache_002FD3C8);
extern StaticObject g_navMeshes_00300830;
PON_REF(0x00300830, &g_navMeshes_00300830);
extern StaticObject g_defaultNavMesh_00303B08;
PON_REF(0x00303B08, &g_defaultNavMesh_00303B08);
extern StaticObject g_taskList_00303BA8;
PON_REF(0x00303BA8, &g_taskList_00303BA8);
extern StaticObject g_scheduler_00303C50;
PON_REF(0x00303C50, &g_scheduler_00303C50);
extern Storage<0x4CC> g_renderViewports_00303E28[8];
PON_REF(0x00303E28, &g_renderViewports_00303E28);
extern StaticObject g_renderViewport8_00306488;
PON_REF(0x00306488, &g_renderViewport8_00306488);
extern StaticObject g_actorScriptActor_003069F0;
PON_REF(0x003069F0, &g_actorScriptActor_003069F0);
extern StaticObject g_actorSoundSlots_00306EE0;
PON_REF(0x00306EE0, &g_actorSoundSlots_00306EE0);
extern SX2AttachmentInit g_attachments_00307130[32];
PON_REF(0x00307130, &g_attachments_00307130);
extern Storage<0x148> g_critterAnimSets_0030A040[8];
PON_REF(0x0030A040, &g_critterAnimSets_0030A040);
extern StaticObject g_np3Ticker_0030ACE4;
PON_REF(0x0030ACE4, &g_np3Ticker_0030ACE4);
extern StaticObject g_promptPending_0030B9C8;
PON_REF(0x0030B9C8, &g_promptPending_0030B9C8);
extern StaticObject g_animatedCollector_0030BC40;
PON_REF(0x0030BC40, &g_animatedCollector_0030BC40);
extern StaticObject g_phantomLimbCollider_0030BCA0;
PON_REF(0x0030BCA0, &g_phantomLimbCollider_0030BCA0);
extern StaticObject g_penetrationCollector_0030BCB0;
PON_REF(0x0030BCB0, &g_penetrationCollector_0030BCB0);
extern StaticObject g_defaultMaterial_0030BE38;
PON_REF(0x0030BE38, &g_defaultMaterial_0030BE38);
extern StaticObject g_mat4Identity_0030BF80;
PON_REF(0x0030BF80, &g_mat4Identity_0030BF80);
extern f32 g_vec3Zero_0030BFC0[3];
PON_REF(0x0030BFC0, &g_vec3Zero_0030BFC0);
extern StaticObject g_matrixTransform_0030BFD0;
PON_REF(0x0030BFD0, &g_matrixTransform_0030BFD0);
extern StaticObject g_rimLoadData_0030F7A4;
PON_REF(0x0030F7A4, &g_rimLoadData_0030F7A4);
extern StaticObject g_rimRunTime_0030F7B4;
PON_REF(0x0030F7B4, &g_rimRunTime_0030F7B4);
extern StaticObject g_louieHooks_0030F8F4;
PON_REF(0x0030F8F4, &g_louieHooks_0030F8F4);
extern StaticObject g_louieTextSource_0030F914;
PON_REF(0x0030F914, &g_louieTextSource_0030F914);
extern StaticObject g_louieFonts_0030F93C;
PON_REF(0x0030F93C, &g_louieFonts_0030F93C);
extern StaticObject g_louieOverlays_0030F960;
PON_REF(0x0030F960, &g_louieOverlays_0030F960);
extern StaticObject g_xbFont_003102DC;
PON_REF(0x003102DC, &g_xbFont_003102DC);
extern StaticObject g_xbResources_00310308;
PON_REF(0x00310308, &g_xbResources_00310308);
extern StaticObject g_xbMemoryMap_0031031C;
PON_REF(0x0031031C, &g_xbMemoryMap_0031031C);
extern StaticObject g_xbFont_00310330;
PON_REF(0x00310330, &g_xbFont_00310330);
extern StaticObject g_mgFrameTimer_003126BC;
PON_REF(0x003126BC, &g_mgFrameTimer_003126BC);
extern f32 g_mgDripScale_003126CC;
PON_REF(0x003126CC, &g_mgDripScale_003126CC);
extern DkString g_mgDripString_0031277C;
PON_REF(0x0031277C, &g_mgDripString_0031277C);
extern mgDripCellInit g_dripCells_00312798[64 * 64];
PON_REF(0x00312798, &g_dripCells_00312798);
extern f32 g_dripColour_00326798[4];
PON_REF(0x00326798, &g_dripColour_00326798);
extern Storage<0x18> g_dripVertices_003267A8[68];
PON_REF(0x003267A8, &g_dripVertices_003267A8);
extern StaticObject g_fxSaved_00326FD0;
PON_REF(0x00326FD0, &g_fxSaved_00326FD0);
extern StaticObject g_fxVec4s_003271D0;
PON_REF(0x003271D0, &g_fxVec4s_003271D0);
extern f32 g_nearZ_0032C570;
PON_REF(0x0032C570, &g_nearZ_0032C570);
extern StaticObject g_surfaceMaterial_0032C5C8;
PON_REF(0x0032C5C8, &g_surfaceMaterial_0032C5C8);
extern f32 g_sgParticleUV_0032C6E8[4][2];
PON_REF(0x0032C6E8, &g_sgParticleUV_0032C6E8);
extern StaticObject g_sgParticleElements_0032C708;
PON_REF(0x0032C708, &g_sgParticleElements_0032C708);
extern ParticleVertexInit g_sgParticleBatch_0033E078[104];
PON_REF(0x0033E078, &g_sgParticleBatch_0033E078);
extern StaticObject g_sgResourceManager_0033EC00;
PON_REF(0x0033EC00, &g_sgResourceManager_0033EC00);
extern Words4Init g_sgPlatformObjects_0033ED98[512];
PON_REF(0x0033ED98, &g_sgPlatformObjects_0033ED98);
extern Record4CInit g_sgRecords_00353B80[1024];
PON_REF(0x00353B80, &g_sgRecords_00353B80);
extern StaticObject g_sgMatrixStack_00366F18;
PON_REF(0x00366F18, &g_sgMatrixStack_00366F18);
extern Words4Init g_sgLightSlots_00367784[2];
PON_REF(0x00367784, &g_sgLightSlots_00367784);
extern Words4Init g_sgLightSlots_003677B8[4];
PON_REF(0x003677B8, &g_sgLightSlots_003677B8);
extern Words4Init g_sgLightSlots_00367848[3];
PON_REF(0x00367848, &g_sgLightSlots_00367848);
extern f32 g_sgBgCodevisionAxes_003678F0[6];
PON_REF(0x003678F0, &g_sgBgCodevisionAxes_003678F0);
extern StaticObject g_sgBgVertexConstants_00367914;
PON_REF(0x00367914, &g_sgBgVertexConstants_00367914);
extern StaticObject g_sgMotionVectorConstants_003679A0;
PON_REF(0x003679A0, &g_sgMotionVectorConstants_003679A0);
extern f32 g_sgParticleVolumeCentre_00367AE8[3];
PON_REF(0x00367AE8, &g_sgParticleVolumeCentre_00367AE8);
extern f32 g_sgParticleVolumeOffset_00367AF4[3];
PON_REF(0x00367AF4, &g_sgParticleVolumeOffset_00367AF4);
extern StaticObject g_sgParticleVolumeConstants_00367B80;
PON_REF(0x00367B80, &g_sgParticleVolumeConstants_00367B80);
extern StaticObject g_sgParticleVolumePrevMatrix_00367CA0;
PON_REF(0x00367CA0, &g_sgParticleVolumePrevMatrix_00367CA0);
extern f32 g_sgBulletTrailTarget_00367CE0[3];
PON_REF(0x00367CE0, &g_sgBulletTrailTarget_00367CE0);
extern StaticObject g_sgMatrix_00367D10;
PON_REF(0x00367D10, &g_sgMatrix_00367D10);
extern Vec4Init g_sgSkinColour_00367D90;
PON_REF(0x00367D90, &g_sgSkinColour_00367D90);
extern StaticObject g_sgObjectMatrix_00367DA0;
PON_REF(0x00367DA0, &g_sgObjectMatrix_00367DA0);
extern f32 g_sgSkinVector_00367E40[3];
PON_REF(0x00367E40, &g_sgSkinVector_00367E40);
extern ParticleVertexInit g_sgParticleVertices_00368DA0[2052];
PON_REF(0x00368DA0, &g_sgParticleVertices_00368DA0);
extern ClockInit g_sgClock_00374E50;
PON_REF(0x00374E50, &g_sgClock_00374E50);
extern f32 g_sgSpecularC_00374E70;
PON_REF(0x00374E70, &g_sgSpecularC_00374E70);
extern f32 g_sgSpecularB_00374E74;
PON_REF(0x00374E74, &g_sgSpecularB_00374E74);
extern f32 g_sgSpecularA_00374E78;
PON_REF(0x00374E78, &g_sgSpecularA_00374E78);
extern Words3Init g_sgSkinnedObjects_00374EB0[1024];
PON_REF(0x00374EB0, &g_sgSkinnedObjects_00374EB0);

// ---- the initializers in table order, each after its atexit destructor -------------------------

// The atexit destructor of g_b11Doors_002EA5A4: the empty function (`ret`; every empty function was folded there) for each of the 4 elements.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF00) void DynamicDtor_b11Doors_002EA5A4() {
    eh_vector_destructor_iterator_001F92F8(&g_b11Doors_002EA5A4, 0xC, 4, (void*)&EmptyFunction_00023ECD);
}

// Registers the destructor of g_b11Doors_002EA5A4 (initialised statically: trivial constructor).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D20) void DynamicInit_b11Doors_002EA5A4() {
    atexit(DynamicDtor_b11Doors_002EA5A4);
}

// An object whose destructor is empty (`ret`); which one is not known (it is
// registered right after LevelScript_B11's doors).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF14) void DynamicDtor_object_00218D2C() {
    ;   // empty
}

// Registers the empty destructor above (the object is initialised statically).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D2C) void DynamicInit_object_00218D2C() {
    atexit(DynamicDtor_object_00218D2C);
}

// The atexit destructor of the std::string g_string_002CD760 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF15) void DynamicDtor_string_002CD760() {
    g_string_002CD760.~DkString();
}

// Registers the destructor of g_string_002CD760 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D38) void DynamicInit_string_002CD760() {
    atexit(DynamicDtor_string_002CD760);
}

// The atexit destructor of the std::string g_string_002CD900 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF24) void DynamicDtor_string_002CD900() {
    g_string_002CD900.~DkString();
}

// Registers the destructor of g_string_002CD900 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D44) void DynamicInit_string_002CD900() {
    atexit(DynamicDtor_string_002CD900);
}

// The atexit destructor of the std::string g_string_002CD960 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF33) void DynamicDtor_string_002CD960() {
    g_string_002CD960.~DkString();
}

// Registers the destructor of g_string_002CD960 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D50) void DynamicInit_string_002CD960() {
    atexit(DynamicDtor_string_002CD960);
}

// The atexit destructor of the std::string g_string_002CD97C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF42) void DynamicDtor_string_002CD97C() {
    g_string_002CD97C.~DkString();
}

// Registers the destructor of g_string_002CD97C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D5C) void DynamicInit_string_002CD97C() {
    atexit(DynamicDtor_string_002CD97C);
}

// The atexit destructor of the std::string g_string_002CDC1C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF51) void DynamicDtor_string_002CDC1C() {
    g_string_002CDC1C.~DkString();
}

// Registers the destructor of g_string_002CDC1C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D68) void DynamicInit_string_002CDC1C() {
    atexit(DynamicDtor_string_002CDC1C);
}

// The atexit destructor of the std::string g_string_002CDC3C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF60) void DynamicDtor_string_002CDC3C() {
    g_string_002CDC3C.~DkString();
}

// Registers the destructor of g_string_002CDC3C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D74) void DynamicInit_string_002CDC3C() {
    atexit(DynamicDtor_string_002CDC3C);
}

// The atexit destructor of the std::string g_string_002CE458 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF6F) void DynamicDtor_string_002CE458() {
    g_string_002CE458.~DkString();
}

// Registers the destructor of g_string_002CE458 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D80) void DynamicInit_string_002CE458() {
    atexit(DynamicDtor_string_002CE458);
}

// The atexit destructor of the std::string g_string_002CE490 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF7E) void DynamicDtor_string_002CE490() {
    g_string_002CE490.~DkString();
}

// Registers the destructor of g_string_002CE490 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D8C) void DynamicInit_string_002CE490() {
    atexit(DynamicDtor_string_002CE490);
}

// The atexit destructor of the std::string g_string_002CE4E4 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AFA1) void DynamicDtor_string_002CE4E4() {
    g_string_002CE4E4.~DkString();
}

// Registers the destructor of g_string_002CE4E4 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218D98) void DynamicInit_string_002CE4E4() {
    atexit(DynamicDtor_string_002CE4E4);
}

// The atexit destructor of g_moviesExclusive_002EEBB4: SU_LinkList<MoviePending>::~SU_LinkList.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF97) void DynamicDtor_moviesExclusive_002EEBB4() {
    SU_LinkList_MoviePending_Dtor_0003DEC0(&g_moviesExclusive_002EEBB4);
}

// Constructs g_moviesExclusive_002EEBB4 (LouieLinkList_Construct) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218DA4) void DynamicInit_moviesExclusive_002EEBB4() {
    LouieLinkList_Construct_001397DC(&g_moviesExclusive_002EEBB4);
    atexit(DynamicDtor_moviesExclusive_002EEBB4);
}

// The atexit destructor of g_moviesPending_002EEBC4: SU_LinkList<MoviePending>::~SU_LinkList.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AF8D) void DynamicDtor_moviesPending_002EEBC4() {
    SU_LinkList_MoviePending_Dtor_0003DEC0(&g_moviesPending_002EEBC4);
}

// Constructs g_moviesPending_002EEBC4 (LouieLinkList_Construct) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218DBA) void DynamicInit_moviesPending_002EEBC4() {
    LouieLinkList_Construct_001397DC(&g_moviesPending_002EEBC4);
    atexit(DynamicDtor_moviesPending_002EEBC4);
}

// The atexit destructor of the std::string g_string_002CE500 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AFB0) void DynamicDtor_string_002CE500() {
    g_string_002CE500.~DkString();
}

// Registers the destructor of g_string_002CE500 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218DD0) void DynamicInit_string_002CE500() {
    atexit(DynamicDtor_string_002CE500);
}

// The atexit destructor of the std::string g_string_002CE51C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AFBF) void DynamicDtor_string_002CE51C() {
    g_string_002CE51C.~DkString();
}

// Registers the destructor of g_string_002CE51C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218DDC) void DynamicInit_string_002CE51C() {
    atexit(DynamicDtor_string_002CE51C);
}

// The atexit destructor of g_rpgInterface_002EEC14: RpgInterface::~RpgInterface.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AFCE) void DynamicDtor_rpgInterface_002EEC14() {
    RpgInterface_Dtor_0003F4BD(&g_rpgInterface_002EEC14);
}

// Constructs g_rpgInterface_002EEC14 (RpgInterface::RpgInterface) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218DE8) void DynamicInit_rpgInterface_002EEC14() {
    RpgInterface_Ctor_0003F4C5(&g_rpgInterface_002EEC14);
    atexit(DynamicDtor_rpgInterface_002EEC14);
}

// The atexit destructor of the std::string g_string_002CED70 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AFE2) void DynamicDtor_string_002CED70() {
    g_string_002CED70.~DkString();
}

// Registers the destructor of g_string_002CED70 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218DFE) void DynamicInit_string_002CED70() {
    atexit(DynamicDtor_string_002CED70);
}

// The atexit destructor of g_hkVector4_002EFB5C: the empty function (`ret`; every empty function was folded there).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AFD8) void DynamicDtor_hkVector4_002EFB5C() {
    EmptyFunction_00023ECD(&g_hkVector4_002EFB5C);
}

// Constructs g_hkVector4_002EFB5C (hkVector4::hkVector4) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218E0A) void DynamicInit_hkVector4_002EFB5C() {
    hkVector4_Ctor_000FA33B(&g_hkVector4_002EFB5C);
    atexit(DynamicDtor_hkVector4_002EFB5C);
}

// Constructs g_saveGame_002EFB60 (SaveGame::SaveGame); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218E20) void DynamicInit_saveGame_002EFB60() {
    SaveGame_Ctor_0003C5E2(&g_saveGame_002EFB60);
}

// The atexit destructor of the std::string g_string_002CEDD8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AFF1) void DynamicDtor_string_002CEDD8() {
    g_string_002CEDD8.~DkString();
}

// Registers the destructor of g_string_002CEDD8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218E2A) void DynamicInit_string_002CEDD8() {
    atexit(DynamicDtor_string_002CEDD8);
}

// The atexit destructor of g_heaps_002F2DC8: CSX3Heap::~CSX3Heap for each of the 5 elements.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B000) void DynamicDtor_heaps_002F2DC8() {
    eh_vector_destructor_iterator_001F92F8(&g_heaps_002F2DC8, 0x48, 5, (void*)&CSX3Heap_Dtor_0004740C);
}

// Constructs the 5 elements (0x48 bytes) of g_heaps_002F2DC8.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218E36) void DynamicInit_heaps_002F2DC8() {
    eh_vector_constructor_iterator_001F93BA(&g_heaps_002F2DC8, 0x48, 5, (void*)&CSX3Heap_Ctor_000473CB, (void*)&CSX3Heap_Dtor_0004740C);
    atexit(DynamicDtor_heaps_002F2DC8);
}

// The atexit destructor of the std::string g_string_002CF224 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B01E) void DynamicDtor_string_002CF224() {
    g_string_002CF224.~DkString();
}

// Registers the destructor of g_string_002CF224 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218E5A) void DynamicInit_string_002CF224() {
    atexit(DynamicDtor_string_002CF224);
}

// The atexit destructor of g_player_002F3040: CSX3Player::~CSX3Player.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B014) void DynamicDtor_player_002F3040() {
    CSX3Player_Dtor_00049070(&g_player_002F3040);
}

// Constructs g_player_002F3040 (CSX3Player::CSX3Player) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218E66) void DynamicInit_player_002F3040() {
    CSX3Player_Ctor_000491E5(&g_player_002F3040);
    atexit(DynamicDtor_player_002F3040);
}

// The atexit destructor of the std::string g_string_002CF244 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B037) void DynamicDtor_string_002CF244() {
    g_string_002CF244.~DkString();
}

// Registers the destructor of g_string_002CF244 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218E7C) void DynamicInit_string_002CF244() {
    atexit(DynamicDtor_string_002CF244);
}

// The atexit destructor of g_listSet_002F3200: SX3ListSet_002F3200::~SX3ListSet_002F3200.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B02D) void DynamicDtor_listSet_002F3200() {
    SX3ListSet_002F3200_Dtor_0004943A(&g_listSet_002F3200);
}

// Constructs g_listSet_002F3200 (SX3ListSet_002F3200::SX3ListSet_002F3200) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218E88) void DynamicInit_listSet_002F3200() {
    SX3ListSet_002F3200_Ctor_00049563(&g_listSet_002F3200);
    atexit(DynamicDtor_listSet_002F3200);
}

// The atexit destructor of the std::string g_string_002CFA80 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B046) void DynamicDtor_string_002CFA80() {
    g_string_002CFA80.~DkString();
}

// Registers the destructor of g_string_002CFA80 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218E9E) void DynamicInit_string_002CFA80() {
    atexit(DynamicDtor_string_002CFA80);
}

// g_sin120_002F3A34 = sin(120 degrees): the angle is a float constant widened to double for the CRT.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218EAA) void DynamicInit_sin120_002F3A34() {
    g_sin120_002F3A34 = (f32)sin(120.0f * kPi / 180.0f);
}

// g_sinMinus120_002F3A48 = sin(-120 degrees): the angle is a float constant widened to double for the CRT.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218EC3) void DynamicInit_sinMinus120_002F3A48() {
    g_sinMinus120_002F3A48 = (f32)sin(-120.0f * kPi / 180.0f);
}

// g_cos120_002F3A54 = cos(120 degrees): the angle is a float constant widened to double for the CRT.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218EDC) void DynamicInit_cos120_002F3A54() {
    g_cos120_002F3A54 = (f32)cos(120.0f * kPi / 180.0f);
}

// g_cosMinus120_002F3A3C = cos(-120 degrees): the angle is a float constant widened to double for the CRT.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218EF5) void DynamicInit_cosMinus120_002F3A3C() {
    g_cosMinus120_002F3A3C = (f32)cos(-120.0f * kPi / 180.0f);
}

// g_sin60_002F3A40 = sin(60 degrees): the angle is a float constant widened to double for the CRT.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218F0E) void DynamicInit_sin60_002F3A40() {
    g_sin60_002F3A40 = (f32)sin(60.0f * kPi / 180.0f);
}

// g_sinMinus60_002F3A44 = sin(-60 degrees): the angle is a float constant widened to double for the CRT.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218F27) void DynamicInit_sinMinus60_002F3A44() {
    g_sinMinus60_002F3A44 = (f32)sin(-60.0f * kPi / 180.0f);
}

// g_sin180_002F3A38 = sin(180 degrees): the angle is a float constant widened to double for the CRT.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218F40) void DynamicInit_sin180_002F3A38() {
    g_sin180_002F3A38 = (f32)sin(180.0f * kPi / 180.0f);
}

// g_cos60_002F3A30 = cos(60 degrees): the angle is a float constant widened to double for the CRT.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218F59) void DynamicInit_cos60_002F3A30() {
    g_cos60_002F3A30 = (f32)cos(60.0f * kPi / 180.0f);
}

// g_cosMinus60_002F3A4C = cos(-60 degrees): the angle is a float constant widened to double for the CRT.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218F72) void DynamicInit_cosMinus60_002F3A4C() {
    g_cosMinus60_002F3A4C = (f32)cos(-60.0f * kPi / 180.0f);
}

// g_cos180_002F3A50 = cos(180 degrees): the angle is a float constant widened to double for the CRT.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218F8B) void DynamicInit_cos180_002F3A50() {
    g_cos180_002F3A50 = (f32)cos(180.0f * kPi / 180.0f);
}

// The atexit destructor of the std::string g_string_002D0764 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B055) void DynamicDtor_string_002D0764() {
    g_string_002D0764.~DkString();
}

// Registers the destructor of g_string_002D0764 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218FA4) void DynamicInit_string_002D0764() {
    atexit(DynamicDtor_string_002D0764);
}

// The atexit destructor of the std::string g_string_002D07AC (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B064) void DynamicDtor_string_002D07AC() {
    g_string_002D07AC.~DkString();
}

// Registers the destructor of g_string_002D07AC (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218FB0) void DynamicInit_string_002D07AC() {
    atexit(DynamicDtor_string_002D07AC);
}

// The atexit destructor of g_aiOverlord_002FBEA8: SX3AIOverlord_Dtor_0009CB46.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B073) void DynamicDtor_aiOverlord_002FBEA8() {
    SX3AIOverlord_Dtor_0009CB46(&g_aiOverlord_002FBEA8);
}

// Constructs g_aiOverlord_002FBEA8 (SX3AIOverlord::SX3AIOverlord) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218FBC) void DynamicInit_aiOverlord_002FBEA8() {
    SX3AIOverlord_Ctor_0009D53A(&g_aiOverlord_002FBEA8);
    atexit(DynamicDtor_aiOverlord_002FBEA8);
}

// Constructs g_losCache_002FD3C8 (LOSCache::LOSCache); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218FD2) void DynamicInit_losCache_002FD3C8() {
    LOSCache_Ctor_0009DBE1(&g_losCache_002FD3C8);
}

// The atexit destructor of g_defaultNavMesh_00303B08: SX3NavMesh::~SX3NavMesh.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B07D) void DynamicDtor_defaultNavMesh_00303B08() {
    SX3NavMesh_Dtor_000A4F47(&g_defaultNavMesh_00303B08);
}

// Constructs g_defaultNavMesh_00303B08 (SX3NavMesh::SX3NavMesh) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218FDC) void DynamicInit_defaultNavMesh_00303B08() {
    SX3NavMesh_Ctor_000A0536(&g_defaultNavMesh_00303B08);
    atexit(DynamicDtor_defaultNavMesh_00303B08);
}

// Constructs g_navMeshes_00300830 (SX3NavMeshManager::SX3NavMeshManager); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218FF2) void DynamicInit_navMeshes_00300830() {
    SX3NavMeshManager_Ctor_0009FEE0(&g_navMeshes_00300830);
}

// Constructs g_taskList_00303BA8 (SX3TaskList::SX3TaskList); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00218FFC) void DynamicInit_taskList_00303BA8() {
    SX3TaskList_Ctor_000A50C3(&g_taskList_00303BA8);
}

// The atexit destructor of g_scheduler_00303C50: SX3Scheduler::~SX3Scheduler.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B087) void DynamicDtor_scheduler_00303C50() {
    SX3Scheduler_Dtor_000A5367(&g_scheduler_00303C50);
}

// Constructs g_scheduler_00303C50 (SX3Scheduler::SX3Scheduler) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219006) void DynamicInit_scheduler_00303C50() {
    SX3Scheduler_Ctor_000A5388(&g_scheduler_00303C50);
    atexit(DynamicDtor_scheduler_00303C50);
}

// The atexit destructor of the std::string g_string_002D0D80 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B091) void DynamicDtor_string_002D0D80() {
    g_string_002D0D80.~DkString();
}

// Registers the destructor of g_string_002D0D80 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021901C) void DynamicInit_string_002D0D80() {
    atexit(DynamicDtor_string_002D0D80);
}

// The atexit destructor of the std::string g_string_002D0D9C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B0A0) void DynamicDtor_string_002D0D9C() {
    g_string_002D0D9C.~DkString();
}

// Registers the destructor of g_string_002D0D9C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219028) void DynamicInit_string_002D0D9C() {
    atexit(DynamicDtor_string_002D0D9C);
}

// Constructs the eight render-target viewports (RenderViewport, 0x4CC bytes; trivial destructor).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219034) void DynamicInit_renderViewports_00303E28() {
    for (s32 i = 0; i < 8; i++)
        RenderViewport_Ctor_000A68D0(&g_renderViewports_00303E28[i]);
}

// Constructs g_renderViewport8_00306488 (RenderViewport::RenderViewport); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219051) void DynamicInit_renderViewport8_00306488() {
    RenderViewport_Ctor_000A68D0(&g_renderViewport8_00306488);
}

// The atexit destructor of the std::string g_string_002D0DB8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B0AF) void DynamicDtor_string_002D0DB8() {
    g_string_002D0DB8.~DkString();
}

// Registers the destructor of g_string_002D0DB8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021905B) void DynamicInit_string_002D0DB8() {
    atexit(DynamicDtor_string_002D0DB8);
}

// The atexit destructor of the std::string g_string_002D0DD8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B0C8) void DynamicDtor_string_002D0DD8() {
    g_string_002D0DD8.~DkString();
}

// Registers the destructor of g_string_002D0DD8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219067) void DynamicInit_string_002D0DD8() {
    atexit(DynamicDtor_string_002D0DD8);
}

// The atexit destructor of g_sx3MaterialLibraries_002D0DF4: SX3LibraryTree::Clear.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B0BE) void DynamicDtor_sx3MaterialLibraries_002D0DF4() {
    SX3LibraryTree_Clear_000A9079(&g_sx3MaterialLibraries_002D0DF4);
}

// Constructs g_sx3MaterialLibraries_002D0DF4 (SX3LibraryTree::Clear) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219073) void DynamicInit_sx3MaterialLibraries_002D0DF4() {
    SX3LibraryTree_Clear_000A9079(&g_sx3MaterialLibraries_002D0DF4);
    atexit(DynamicDtor_sx3MaterialLibraries_002D0DF4);
}

// The atexit destructor of the std::string g_string_002D4A98 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B0D7) void DynamicDtor_string_002D4A98() {
    g_string_002D4A98.~DkString();
}

// Registers the destructor of g_string_002D4A98 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219089) void DynamicInit_string_002D4A98() {
    atexit(DynamicDtor_string_002D4A98);
}

// The atexit destructor of the std::string g_string_002D4AF8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B0FA) void DynamicDtor_string_002D4AF8() {
    g_string_002D4AF8.~DkString();
}

// Registers the destructor of g_string_002D4AF8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219095) void DynamicInit_string_002D4AF8() {
    atexit(DynamicDtor_string_002D4AF8);
}

// The atexit destructor of g_actorSoundSlots_00306EE0: the empty function (`ret`; every empty function was folded there) for each of the 48 elements.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B0E6) void DynamicDtor_actorSoundSlots_00306EE0() {
    eh_vector_destructor_iterator_001F92F8(&g_actorSoundSlots_00306EE0, 0xC, 48, (void*)&EmptyFunction_00023ECD);
}

// Constructs the 48 elements (0xC bytes) of g_actorSoundSlots_00306EE0.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002190A1) void DynamicInit_actorSoundSlots_00306EE0() {
    eh_vector_constructor_iterator_001F93BA(&g_actorSoundSlots_00306EE0, 0xC, 48, (void*)&SX2ActorSoundSlot_Ctor_000AF589, (void*)&EmptyFunction_00023ECD);
    atexit(DynamicDtor_actorSoundSlots_00306EE0);
}

// Constructs g_actorScriptActor_003069F0 (ScriptActor::ScriptActor); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002190C5) void DynamicInit_actorScriptActor_003069F0() {
    ScriptActor_Ctor_0003967B(&g_actorScriptActor_003069F0);
}

// The atexit destructor of the std::string g_string_002D4B24 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B109) void DynamicDtor_string_002D4B24() {
    g_string_002D4B24.~DkString();
}

// Registers the destructor of g_string_002D4B24 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002190CF) void DynamicInit_string_002D4B24() {
    atexit(DynamicDtor_string_002D4B24);
}

// The 32 attachment records (SX2AnimPlayerCallback.cpp): SX2Attachment's inline constructor.
// PON_TEST: ret=void seeds=8 poke=0x00307134:int poke=0x00307138:int poke=0x0030713C:int poke=0x00307B60:int poke=0x00307B64:int poke=0x00307B68:int poke=0x00307180:0x0101FFFF poke=0x00307BAC:0x0101FFFF
PON_FUNC(0x002190E0) void DynamicInit_attachments_00307130() {
    for (s32 i = 0; i < 32; i++) {
        SX2AttachmentInit& at = g_attachments_00307130[i];
        at.m_active = 0;
        at.m_hardpoint = -1;
        at.m_object = NULL;
        at.m_actor = NULL;
        at.m_useOffset = 1;
    }
}

// Constructs the eight critter animation sets (SX3CritterAnimSet, 0x148 bytes; trivial destructor).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021910A) void DynamicInit_critterAnimSets_0030A040() {
    for (s32 i = 0; i < 8; i++)
        SX3CritterAnimSet_Ctor_000BBE27(&g_critterAnimSets_0030A040[i]);
}

// The atexit destructor of the std::string g_string_002D4E30 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B118) void DynamicDtor_string_002D4E30() {
    g_string_002D4E30.~DkString();
}

// Registers the destructor of g_string_002D4E30 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219127) void DynamicInit_string_002D4E30() {
    atexit(DynamicDtor_string_002D4E30);
}

// The atexit destructor of the std::string g_string_002D4E88 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B127) void DynamicDtor_string_002D4E88() {
    g_string_002D4E88.~DkString();
}

// Registers the destructor of g_string_002D4E88 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219133) void DynamicInit_string_002D4E88() {
    atexit(DynamicDtor_string_002D4E88);
}

// The atexit destructor of g_np3Origin_002D551C.
// PON_TEST: ret=void seeds=8 poke=0x002D551C:0
PON_FUNC(0x0021B136) void DynamicDtor_np3Origin_002D551C() {
    g_np3Origin_002D551C.m_vptr = CAudioManVector_vftable_0028A95C;   // inline ~CAudioManVector: only its vftable store
}

// Registers the destructor of g_np3Origin_002D551C (initialised statically: vftable and contents in .data).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021913F) void DynamicInit_np3Origin_002D551C() {
    atexit(DynamicDtor_np3Origin_002D551C);
}

// The atexit destructor of g_np3UnitY_002D552C.
// PON_TEST: ret=void seeds=8 poke=0x002D552C:0
PON_FUNC(0x0021B141) void DynamicDtor_np3UnitY_002D552C() {
    g_np3UnitY_002D552C.m_vptr = CAudioManVector_vftable_0028A95C;   // inline ~CAudioManVector: only its vftable store
}

// Registers the destructor of g_np3UnitY_002D552C (initialised statically: vftable and contents in .data).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021914B) void DynamicInit_np3UnitY_002D552C() {
    atexit(DynamicDtor_np3UnitY_002D552C);
}

// The atexit destructor of g_np3UnitZ_002D553C.
// PON_TEST: ret=void seeds=8 poke=0x002D553C:0
PON_FUNC(0x0021B14C) void DynamicDtor_np3UnitZ_002D553C() {
    g_np3UnitZ_002D553C.m_vptr = CAudioManVector_vftable_0028A95C;   // inline ~CAudioManVector: only its vftable store
}

// Registers the destructor of g_np3UnitZ_002D553C (initialised statically: vftable and contents in .data).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219157) void DynamicInit_np3UnitZ_002D553C() {
    atexit(DynamicDtor_np3UnitZ_002D553C);
}

// The atexit destructor of g_np3Zero_002D554C.
// PON_TEST: ret=void seeds=8 poke=0x002D554C:0
PON_FUNC(0x0021B157) void DynamicDtor_np3Zero_002D554C() {
    g_np3Zero_002D554C.m_vptr = CAudioManVector_vftable_0028A95C;   // inline ~CAudioManVector: only its vftable store
}

// Registers the destructor of g_np3Zero_002D554C (initialised statically: vftable and contents in .data).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219163) void DynamicInit_np3Zero_002D554C() {
    atexit(DynamicDtor_np3Zero_002D554C);
}

// The atexit destructor of g_np3Ticker_0030ACE4: CTicker::~CTicker.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B162) void DynamicDtor_np3Ticker_0030ACE4() {
    CTicker_Dtor_000F0620(&g_np3Ticker_0030ACE4);
}

// Constructs g_np3Ticker_0030ACE4 (CTicker::CTicker) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021916F) void DynamicInit_np3Ticker_0030ACE4() {
    CTicker_Ctor_000F0657(&g_np3Ticker_0030ACE4);
    atexit(DynamicDtor_np3Ticker_0030ACE4);
}

// The atexit destructor of the std::string g_string_002D5CFC (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B16C) void DynamicDtor_string_002D5CFC() {
    g_string_002D5CFC.~DkString();
}

// Registers the destructor of g_string_002D5CFC (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219185) void DynamicInit_string_002D5CFC() {
    atexit(DynamicDtor_string_002D5CFC);
}

// The atexit destructor of the std::string g_string_002D5D24 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B17B) void DynamicDtor_string_002D5D24() {
    g_string_002D5D24.~DkString();
}

// Registers the destructor of g_string_002D5D24 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219191) void DynamicInit_string_002D5D24() {
    atexit(DynamicDtor_string_002D5D24);
}

// The atexit destructor of the std::string g_string_002D5EF4 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B194) void DynamicDtor_string_002D5EF4() {
    g_string_002D5EF4.~DkString();
}

// Registers the destructor of g_string_002D5EF4 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021919D) void DynamicInit_string_002D5EF4() {
    atexit(DynamicDtor_string_002D5EF4);
}

// The atexit destructor of g_promptPending_0030B9C8: SU_LinkList<MoviePending>::~SU_LinkList.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B18A) void DynamicDtor_promptPending_0030B9C8() {
    SU_LinkList_MoviePending_Dtor_0003DEC0(&g_promptPending_0030B9C8);
}

// Constructs g_promptPending_0030B9C8 (LouieLinkList_Construct) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002191A9) void DynamicInit_promptPending_0030B9C8() {
    LouieLinkList_Construct_001397DC(&g_promptPending_0030B9C8);
    atexit(DynamicDtor_promptPending_0030B9C8);
}

// The atexit destructor of g_animatedCollector_0030BC40: hkCdPointCollector::~hkCdPointCollector.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B1A3) void DynamicDtor_animatedCollector_0030BC40() {
    hkCdPointCollector_Dtor_000FC6A1(&g_animatedCollector_0030BC40);
}

// Constructs g_animatedCollector_0030BC40 (SX2AnimatedCollector::SX2AnimatedCollector) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002191BF) void DynamicInit_animatedCollector_0030BC40() {
    SX2AnimatedCollector_Ctor_000FC6A8(&g_animatedCollector_0030BC40);
    atexit(DynamicDtor_animatedCollector_0030BC40);
}

// The atexit destructor of g_phantomLimbCollider_0030BCA0: hkCdPointCollector::~hkCdPointCollector.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B1AD) void DynamicDtor_phantomLimbCollider_0030BCA0() {
    hkCdPointCollector_Dtor_000FC6A1(&g_phantomLimbCollider_0030BCA0);
}

// Constructs g_phantomLimbCollider_0030BCA0 (SX2PhantomLimbCollider::SX2PhantomLimbCollider) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002191D5) void DynamicInit_phantomLimbCollider_0030BCA0() {
    SX2PhantomLimbCollider_Ctor_000FC76F(&g_phantomLimbCollider_0030BCA0);
    atexit(DynamicDtor_phantomLimbCollider_0030BCA0);
}

// The atexit destructor of g_penetrationCollector_0030BCB0: SX2PenetrationPointCollector::~SX2PenetrationPointCollector.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B1B7) void DynamicDtor_penetrationCollector_0030BCB0() {
    SX2PenetrationPointCollector_Dtor_000FE41F(&g_penetrationCollector_0030BCB0);
}

// Constructs g_penetrationCollector_0030BCB0 (SX2PenetrationPointCollector::SX2PenetrationPointCollector) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002191EB) void DynamicInit_penetrationCollector_0030BCB0() {
    SX2PenetrationPointCollector_Ctor_000FD740(&g_penetrationCollector_0030BCB0);
    atexit(DynamicDtor_penetrationCollector_0030BCB0);
}

// The atexit destructor of g_defaultMaterial_0030BE38: SX3Material::~SX3Material.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B1C1) void DynamicDtor_defaultMaterial_0030BE38() {
    SX3Material_Dtor_000A8B94(&g_defaultMaterial_0030BE38);
}

// Constructs g_defaultMaterial_0030BE38 (SX2SurfaceMaterial::SX2SurfaceMaterial) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219201) void DynamicInit_defaultMaterial_0030BE38() {
    SX2SurfaceMaterial_Ctor_000FFAB3(&g_defaultMaterial_0030BE38);
    atexit(DynamicDtor_defaultMaterial_0030BE38);
}

// The identity matrix (Matrix.cpp): Mat4(row0, row1, row2, row3) with the four rows
// built on the stack (each passed by address).
// PON_TEST: ret=void seeds=8 deref=0x001100F5:0:16 deref=0x001100F5:1:16 deref=0x001100F5:2:16 deref=0x001100F5:3:16
PON_FUNC(0x00219217) void DynamicInit_mat4Identity_0030BF80() {
    Vec4Init row0 = {1.0f, 0.0f, 0.0f, 0.0f};
    Vec4Init row1 = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4Init row2 = {0.0f, 0.0f, 1.0f, 0.0f};
    Vec4Init row3 = {0.0f, 0.0f, 0.0f, 1.0f};
    Mat4_Ctor_001100F5(&g_mat4Identity_0030BF80, &row0, &row1, &row2, &row3);
}

// Constructs g_matrixTransform_0030BFD0 (MatrixTransform::MatrixTransform); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219294) void DynamicInit_matrixTransform_0030BFD0() {
    MatrixTransform_Ctor_00113512(&g_matrixTransform_0030BFD0);
}

// The atexit destructor of the std::string g_string_002D79D0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B1CB) void DynamicDtor_string_002D79D0() {
    g_string_002D79D0.~DkString();
}

// Registers the destructor of g_string_002D79D0 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021929E) void DynamicInit_string_002D79D0() {
    atexit(DynamicDtor_string_002D79D0);
}

// The atexit destructor of g_sgShader_Lit_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B1E4) void DynamicDtor_sgShader_Lit_registration() {
    g_sgShader_Lit_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Lit (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002192AA) void DynamicInit_sgShader_Lit_registration() {
    new (&g_sgShader_Lit_registration) suDataSetRegistration("sgShader_Lit", suDataSetCreate<sgShader_Lit>);
    atexit(DynamicDtor_sgShader_Lit_registration);
}

// The atexit destructor of g_sgShader_Unlit_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B1EE) void DynamicDtor_sgShader_Unlit_registration() {
    g_sgShader_Unlit_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Unlit (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002192CA) void DynamicInit_sgShader_Unlit_registration() {
    new (&g_sgShader_Unlit_registration) suDataSetRegistration("sgShader_Unlit", suDataSetCreate<sgShader_Unlit>);
    atexit(DynamicDtor_sgShader_Unlit_registration);
}

// The atexit destructor of g_sgShader_Screen_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B1F8) void DynamicDtor_sgShader_Screen_registration() {
    g_sgShader_Screen_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Screen (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002192EA) void DynamicInit_sgShader_Screen_registration() {
    new (&g_sgShader_Screen_registration) suDataSetRegistration("sgShader_Screen", suDataSetCreate<sgShader_Screen>);
    atexit(DynamicDtor_sgShader_Screen_registration);
}

// The atexit destructor of g_sgShader_Screen4x_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B202) void DynamicDtor_sgShader_Screen4x_registration() {
    g_sgShader_Screen4x_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Screen4x (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021930A) void DynamicInit_sgShader_Screen4x_registration() {
    new (&g_sgShader_Screen4x_registration) suDataSetRegistration("sgShader_Screen4x", suDataSetCreate<sgShader_Screen4x>);
    atexit(DynamicDtor_sgShader_Screen4x_registration);
}

// The atexit destructor of g_sgShader_DepthMap_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B20C) void DynamicDtor_sgShader_DepthMap_registration() {
    g_sgShader_DepthMap_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_DepthMap (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021932A) void DynamicInit_sgShader_DepthMap_registration() {
    new (&g_sgShader_DepthMap_registration) suDataSetRegistration("sgShader_DepthMap", suDataSetCreate<sgShader_DepthMap>);
    atexit(DynamicDtor_sgShader_DepthMap_registration);
}

// The atexit destructor of g_sgShader_Screen_DOF_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B216) void DynamicDtor_sgShader_Screen_DOF_registration() {
    g_sgShader_Screen_DOF_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Screen_DOF (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021934A) void DynamicInit_sgShader_Screen_DOF_registration() {
    new (&g_sgShader_Screen_DOF_registration) suDataSetRegistration("sgShader_Screen_DOF", suDataSetCreate<sgShader_Screen_DOF>);
    atexit(DynamicDtor_sgShader_Screen_DOF_registration);
}

// The atexit destructor of g_sgShader_Screen_NormalMap_Pass2_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B220) void DynamicDtor_sgShader_Screen_NormalMap_Pass2_registration() {
    g_sgShader_Screen_NormalMap_Pass2_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Screen_NormalMap_Pass2 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021936A) void DynamicInit_sgShader_Screen_NormalMap_Pass2_registration() {
    new (&g_sgShader_Screen_NormalMap_Pass2_registration) suDataSetRegistration("sgShader_Screen_NormalMap_Pass2", suDataSetCreate<sgShader_Screen_NormalMap_Pass2>);
    atexit(DynamicDtor_sgShader_Screen_NormalMap_Pass2_registration);
}

// The atexit destructor of g_sgShader_NeovisionScreenCopy_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B22A) void DynamicDtor_sgShader_NeovisionScreenCopy_registration() {
    g_sgShader_NeovisionScreenCopy_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_NeovisionScreenCopy (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021938A) void DynamicInit_sgShader_NeovisionScreenCopy_registration() {
    new (&g_sgShader_NeovisionScreenCopy_registration) suDataSetRegistration("sgShader_NeovisionScreenCopy", suDataSetCreate<sgShader_NeovisionScreenCopy>);
    atexit(DynamicDtor_sgShader_NeovisionScreenCopy_registration);
}

// The atexit destructor of g_sgShader_ScreenColorConvert_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B234) void DynamicDtor_sgShader_ScreenColorConvert_registration() {
    g_sgShader_ScreenColorConvert_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_ScreenColorConvert (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002193AA) void DynamicInit_sgShader_ScreenColorConvert_registration() {
    new (&g_sgShader_ScreenColorConvert_registration) suDataSetRegistration("sgShader_ScreenColorConvert", suDataSetCreate<sgShader_ScreenColorConvert>);
    atexit(DynamicDtor_sgShader_ScreenColorConvert_registration);
}

// The atexit destructor of g_sgShader_ScreenColorSaturation_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B23E) void DynamicDtor_sgShader_ScreenColorSaturation_registration() {
    g_sgShader_ScreenColorSaturation_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_ScreenColorSaturation (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002193CA) void DynamicInit_sgShader_ScreenColorSaturation_registration() {
    new (&g_sgShader_ScreenColorSaturation_registration) suDataSetRegistration("sgShader_ScreenColorSaturation", suDataSetCreate<sgShader_ScreenColorSaturation>);
    atexit(DynamicDtor_sgShader_ScreenColorSaturation_registration);
}

// The atexit destructor of g_sgShader_Filter_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B248) void DynamicDtor_sgShader_Filter_registration() {
    g_sgShader_Filter_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Filter (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002193EA) void DynamicInit_sgShader_Filter_registration() {
    new (&g_sgShader_Filter_registration) suDataSetRegistration("sgShader_Filter", suDataSetCreate<sgShader_Filter>);
    atexit(DynamicDtor_sgShader_Filter_registration);
}

// The atexit destructor of g_sgShader_TechnicolorScreenCopy_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B252) void DynamicDtor_sgShader_TechnicolorScreenCopy_registration() {
    g_sgShader_TechnicolorScreenCopy_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_TechnicolorScreenCopy (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021940A) void DynamicInit_sgShader_TechnicolorScreenCopy_registration() {
    new (&g_sgShader_TechnicolorScreenCopy_registration) suDataSetRegistration("sgShader_TechnicolorScreenCopy", suDataSetCreate<sgShader_TechnicolorScreenCopy>);
    atexit(DynamicDtor_sgShader_TechnicolorScreenCopy_registration);
}

// The atexit destructor of g_sgShader_Screen_SXColorControl_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B25C) void DynamicDtor_sgShader_Screen_SXColorControl_registration() {
    g_sgShader_Screen_SXColorControl_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Screen_SXColorControl (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021942A) void DynamicInit_sgShader_Screen_SXColorControl_registration() {
    new (&g_sgShader_Screen_SXColorControl_registration) suDataSetRegistration("sgShader_Screen_SXColorControl", suDataSetCreate<sgShader_Screen_SXColorControl>);
    atexit(DynamicDtor_sgShader_Screen_SXColorControl_registration);
}

// The atexit destructor of g_sgShader_Screen_PossessionTextureBlender_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B266) void DynamicDtor_sgShader_Screen_PossessionTextureBlender_registration() {
    g_sgShader_Screen_PossessionTextureBlender_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Screen_PossessionTextureBlender (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021944A) void DynamicInit_sgShader_Screen_PossessionTextureBlender_registration() {
    new (&g_sgShader_Screen_PossessionTextureBlender_registration) suDataSetRegistration("sgShader_Screen_PossessionTextureBlender", suDataSetCreate<sgShader_Screen_PossessionTextureBlender>);
    atexit(DynamicDtor_sgShader_Screen_PossessionTextureBlender_registration);
}

// The atexit destructor of g_sgShader_1BoneLit_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B270) void DynamicDtor_sgShader_1BoneLit_registration() {
    g_sgShader_1BoneLit_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1BoneLit (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021946A) void DynamicInit_sgShader_1BoneLit_registration() {
    new (&g_sgShader_1BoneLit_registration) suDataSetRegistration("sgShader_1BoneLit", suDataSetCreate<sgShader_1BoneLit>);
    atexit(DynamicDtor_sgShader_1BoneLit_registration);
}

// The atexit destructor of g_sgShader_2BoneLit_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B27A) void DynamicDtor_sgShader_2BoneLit_registration() {
    g_sgShader_2BoneLit_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2BoneLit (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021948A) void DynamicInit_sgShader_2BoneLit_registration() {
    new (&g_sgShader_2BoneLit_registration) suDataSetRegistration("sgShader_2BoneLit", suDataSetCreate<sgShader_2BoneLit>);
    atexit(DynamicDtor_sgShader_2BoneLit_registration);
}

// The atexit destructor of g_sgShader_4BoneLit_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B284) void DynamicDtor_sgShader_4BoneLit_registration() {
    g_sgShader_4BoneLit_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4BoneLit (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002194AA) void DynamicInit_sgShader_4BoneLit_registration() {
    new (&g_sgShader_4BoneLit_registration) suDataSetRegistration("sgShader_4BoneLit", suDataSetCreate<sgShader_4BoneLit>);
    atexit(DynamicDtor_sgShader_4BoneLit_registration);
}

// The atexit destructor of g_sgShader_1BoneLitMapped_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B28E) void DynamicDtor_sgShader_1BoneLitMapped_registration() {
    g_sgShader_1BoneLitMapped_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1BoneLitMapped (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002194CA) void DynamicInit_sgShader_1BoneLitMapped_registration() {
    new (&g_sgShader_1BoneLitMapped_registration) suDataSetRegistration("sgShader_1BoneLitMapped", suDataSetCreate<sgShader_1BoneLitMapped>);
    atexit(DynamicDtor_sgShader_1BoneLitMapped_registration);
}

// The atexit destructor of g_sgShader_2BoneLitMapped_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B298) void DynamicDtor_sgShader_2BoneLitMapped_registration() {
    g_sgShader_2BoneLitMapped_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2BoneLitMapped (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002194EA) void DynamicInit_sgShader_2BoneLitMapped_registration() {
    new (&g_sgShader_2BoneLitMapped_registration) suDataSetRegistration("sgShader_2BoneLitMapped", suDataSetCreate<sgShader_2BoneLitMapped>);
    atexit(DynamicDtor_sgShader_2BoneLitMapped_registration);
}

// The atexit destructor of g_sgShader_4BoneLitMapped_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B2A2) void DynamicDtor_sgShader_4BoneLitMapped_registration() {
    g_sgShader_4BoneLitMapped_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4BoneLitMapped (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021950A) void DynamicInit_sgShader_4BoneLitMapped_registration() {
    new (&g_sgShader_4BoneLitMapped_registration) suDataSetRegistration("sgShader_4BoneLitMapped", suDataSetCreate<sgShader_4BoneLitMapped>);
    atexit(DynamicDtor_sgShader_4BoneLitMapped_registration);
}

// The atexit destructor of g_sgShader_1BoneUnlit_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B2AC) void DynamicDtor_sgShader_1BoneUnlit_registration() {
    g_sgShader_1BoneUnlit_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1BoneUnlit (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021952A) void DynamicInit_sgShader_1BoneUnlit_registration() {
    new (&g_sgShader_1BoneUnlit_registration) suDataSetRegistration("sgShader_1BoneUnlit", suDataSetCreate<sgShader_1BoneUnlit>);
    atexit(DynamicDtor_sgShader_1BoneUnlit_registration);
}

// The atexit destructor of g_sgShader_2BoneUnlit_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B2B6) void DynamicDtor_sgShader_2BoneUnlit_registration() {
    g_sgShader_2BoneUnlit_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2BoneUnlit (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021954A) void DynamicInit_sgShader_2BoneUnlit_registration() {
    new (&g_sgShader_2BoneUnlit_registration) suDataSetRegistration("sgShader_2BoneUnlit", suDataSetCreate<sgShader_2BoneUnlit>);
    atexit(DynamicDtor_sgShader_2BoneUnlit_registration);
}

// The atexit destructor of g_sgShader_4BoneUnlit_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B2C0) void DynamicDtor_sgShader_4BoneUnlit_registration() {
    g_sgShader_4BoneUnlit_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4BoneUnlit (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021956A) void DynamicInit_sgShader_4BoneUnlit_registration() {
    new (&g_sgShader_4BoneUnlit_registration) suDataSetRegistration("sgShader_4BoneUnlit", suDataSetCreate<sgShader_4BoneUnlit>);
    atexit(DynamicDtor_sgShader_4BoneUnlit_registration);
}

// The atexit destructor of g_sgShader_1Bone_DOF_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B2CA) void DynamicDtor_sgShader_1Bone_DOF_registration() {
    g_sgShader_1Bone_DOF_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1Bone_DOF (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021958A) void DynamicInit_sgShader_1Bone_DOF_registration() {
    new (&g_sgShader_1Bone_DOF_registration) suDataSetRegistration("sgShader_1Bone_DOF", suDataSetCreate<sgShader_1Bone_DOF>);
    atexit(DynamicDtor_sgShader_1Bone_DOF_registration);
}

// The atexit destructor of g_sgShader_2Bone_DOF_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B2D4) void DynamicDtor_sgShader_2Bone_DOF_registration() {
    g_sgShader_2Bone_DOF_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2Bone_DOF (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002195AA) void DynamicInit_sgShader_2Bone_DOF_registration() {
    new (&g_sgShader_2Bone_DOF_registration) suDataSetRegistration("sgShader_2Bone_DOF", suDataSetCreate<sgShader_2Bone_DOF>);
    atexit(DynamicDtor_sgShader_2Bone_DOF_registration);
}

// The atexit destructor of g_sgShader_4Bone_DOF_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B2DE) void DynamicDtor_sgShader_4Bone_DOF_registration() {
    g_sgShader_4Bone_DOF_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4Bone_DOF (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002195CA) void DynamicInit_sgShader_4Bone_DOF_registration() {
    new (&g_sgShader_4Bone_DOF_registration) suDataSetRegistration("sgShader_4Bone_DOF", suDataSetCreate<sgShader_4Bone_DOF>);
    atexit(DynamicDtor_sgShader_4Bone_DOF_registration);
}

// The atexit destructor of g_sgShader_SkeletonFast_Codevision_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B2E8) void DynamicDtor_sgShader_SkeletonFast_Codevision_registration() {
    g_sgShader_SkeletonFast_Codevision_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_SkeletonFast_Codevision (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002195EA) void DynamicInit_sgShader_SkeletonFast_Codevision_registration() {
    new (&g_sgShader_SkeletonFast_Codevision_registration) suDataSetRegistration("sgShader_SkeletonFast_Codevision", suDataSetCreate<sgShader_SkeletonFast_Codevision>);
    atexit(DynamicDtor_sgShader_SkeletonFast_Codevision_registration);
}

// The atexit destructor of g_sgShader_1Bone_Ghosted_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B2F2) void DynamicDtor_sgShader_1Bone_Ghosted_registration() {
    g_sgShader_1Bone_Ghosted_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1Bone_Ghosted (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021960A) void DynamicInit_sgShader_1Bone_Ghosted_registration() {
    new (&g_sgShader_1Bone_Ghosted_registration) suDataSetRegistration("sgShader_1Bone_Ghosted", suDataSetCreate<sgShader_1Bone_Ghosted>);
    atexit(DynamicDtor_sgShader_1Bone_Ghosted_registration);
}

// The atexit destructor of g_sgShader_2Bone_Ghosted_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B2FC) void DynamicDtor_sgShader_2Bone_Ghosted_registration() {
    g_sgShader_2Bone_Ghosted_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2Bone_Ghosted (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021962A) void DynamicInit_sgShader_2Bone_Ghosted_registration() {
    new (&g_sgShader_2Bone_Ghosted_registration) suDataSetRegistration("sgShader_2Bone_Ghosted", suDataSetCreate<sgShader_2Bone_Ghosted>);
    atexit(DynamicDtor_sgShader_2Bone_Ghosted_registration);
}

// The atexit destructor of g_sgShader_4Bone_Ghosted_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B306) void DynamicDtor_sgShader_4Bone_Ghosted_registration() {
    g_sgShader_4Bone_Ghosted_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4Bone_Ghosted (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021964A) void DynamicInit_sgShader_4Bone_Ghosted_registration() {
    new (&g_sgShader_4Bone_Ghosted_registration) suDataSetRegistration("sgShader_4Bone_Ghosted", suDataSetCreate<sgShader_4Bone_Ghosted>);
    atexit(DynamicDtor_sgShader_4Bone_Ghosted_registration);
}

// The atexit destructor of g_sgShader_1Bone_Possession_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B310) void DynamicDtor_sgShader_1Bone_Possession_registration() {
    g_sgShader_1Bone_Possession_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1Bone_Possession (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021966A) void DynamicInit_sgShader_1Bone_Possession_registration() {
    new (&g_sgShader_1Bone_Possession_registration) suDataSetRegistration("sgShader_1Bone_Possession", suDataSetCreate<sgShader_1Bone_Possession>);
    atexit(DynamicDtor_sgShader_1Bone_Possession_registration);
}

// The atexit destructor of g_sgShader_2Bone_Possession_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B31A) void DynamicDtor_sgShader_2Bone_Possession_registration() {
    g_sgShader_2Bone_Possession_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2Bone_Possession (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021968A) void DynamicInit_sgShader_2Bone_Possession_registration() {
    new (&g_sgShader_2Bone_Possession_registration) suDataSetRegistration("sgShader_2Bone_Possession", suDataSetCreate<sgShader_2Bone_Possession>);
    atexit(DynamicDtor_sgShader_2Bone_Possession_registration);
}

// The atexit destructor of g_sgShader_4Bone_Possession_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B324) void DynamicDtor_sgShader_4Bone_Possession_registration() {
    g_sgShader_4Bone_Possession_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4Bone_Possession (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002196AA) void DynamicInit_sgShader_4Bone_Possession_registration() {
    new (&g_sgShader_4Bone_Possession_registration) suDataSetRegistration("sgShader_4Bone_Possession", suDataSetCreate<sgShader_4Bone_Possession>);
    atexit(DynamicDtor_sgShader_4Bone_Possession_registration);
}

// The atexit destructor of g_sgShader_1Bone_DepthOnly_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B32E) void DynamicDtor_sgShader_1Bone_DepthOnly_registration() {
    g_sgShader_1Bone_DepthOnly_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1Bone_DepthOnly (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002196CA) void DynamicInit_sgShader_1Bone_DepthOnly_registration() {
    new (&g_sgShader_1Bone_DepthOnly_registration) suDataSetRegistration("sgShader_1Bone_DepthOnly", suDataSetCreate<sgShader_1Bone_DepthOnly>);
    atexit(DynamicDtor_sgShader_1Bone_DepthOnly_registration);
}

// The atexit destructor of g_sgShader_2Bone_DepthOnly_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B338) void DynamicDtor_sgShader_2Bone_DepthOnly_registration() {
    g_sgShader_2Bone_DepthOnly_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2Bone_DepthOnly (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002196EA) void DynamicInit_sgShader_2Bone_DepthOnly_registration() {
    new (&g_sgShader_2Bone_DepthOnly_registration) suDataSetRegistration("sgShader_2Bone_DepthOnly", suDataSetCreate<sgShader_2Bone_DepthOnly>);
    atexit(DynamicDtor_sgShader_2Bone_DepthOnly_registration);
}

// The atexit destructor of g_sgShader_4Bone_DepthOnly_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B342) void DynamicDtor_sgShader_4Bone_DepthOnly_registration() {
    g_sgShader_4Bone_DepthOnly_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4Bone_DepthOnly (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021970A) void DynamicInit_sgShader_4Bone_DepthOnly_registration() {
    new (&g_sgShader_4Bone_DepthOnly_registration) suDataSetRegistration("sgShader_4Bone_DepthOnly", suDataSetCreate<sgShader_4Bone_DepthOnly>);
    atexit(DynamicDtor_sgShader_4Bone_DepthOnly_registration);
}

// The atexit destructor of g_sgShader_1Bone_NM_Pass0_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B34C) void DynamicDtor_sgShader_1Bone_NM_Pass0_registration() {
    g_sgShader_1Bone_NM_Pass0_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1Bone_NM_Pass0 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021972A) void DynamicInit_sgShader_1Bone_NM_Pass0_registration() {
    new (&g_sgShader_1Bone_NM_Pass0_registration) suDataSetRegistration("sgShader_1Bone_NM_Pass0", suDataSetCreate<sgShader_1Bone_NM_Pass0>);
    atexit(DynamicDtor_sgShader_1Bone_NM_Pass0_registration);
}

// The atexit destructor of g_sgShader_2Bone_NM_Pass0_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B356) void DynamicDtor_sgShader_2Bone_NM_Pass0_registration() {
    g_sgShader_2Bone_NM_Pass0_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2Bone_NM_Pass0 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021974A) void DynamicInit_sgShader_2Bone_NM_Pass0_registration() {
    new (&g_sgShader_2Bone_NM_Pass0_registration) suDataSetRegistration("sgShader_2Bone_NM_Pass0", suDataSetCreate<sgShader_2Bone_NM_Pass0>);
    atexit(DynamicDtor_sgShader_2Bone_NM_Pass0_registration);
}

// The atexit destructor of g_sgShader_4Bone_NM_Pass0_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B360) void DynamicDtor_sgShader_4Bone_NM_Pass0_registration() {
    g_sgShader_4Bone_NM_Pass0_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4Bone_NM_Pass0 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021976A) void DynamicInit_sgShader_4Bone_NM_Pass0_registration() {
    new (&g_sgShader_4Bone_NM_Pass0_registration) suDataSetRegistration("sgShader_4Bone_NM_Pass0", suDataSetCreate<sgShader_4Bone_NM_Pass0>);
    atexit(DynamicDtor_sgShader_4Bone_NM_Pass0_registration);
}

// The atexit destructor of g_sgShader_1Bone_NM_Pass1_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B36A) void DynamicDtor_sgShader_1Bone_NM_Pass1_registration() {
    g_sgShader_1Bone_NM_Pass1_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1Bone_NM_Pass1 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021978A) void DynamicInit_sgShader_1Bone_NM_Pass1_registration() {
    new (&g_sgShader_1Bone_NM_Pass1_registration) suDataSetRegistration("sgShader_1Bone_NM_Pass1", suDataSetCreate<sgShader_1Bone_NM_Pass1>);
    atexit(DynamicDtor_sgShader_1Bone_NM_Pass1_registration);
}

// The atexit destructor of g_sgShader_2Bone_NM_Pass1_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B374) void DynamicDtor_sgShader_2Bone_NM_Pass1_registration() {
    g_sgShader_2Bone_NM_Pass1_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2Bone_NM_Pass1 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002197AA) void DynamicInit_sgShader_2Bone_NM_Pass1_registration() {
    new (&g_sgShader_2Bone_NM_Pass1_registration) suDataSetRegistration("sgShader_2Bone_NM_Pass1", suDataSetCreate<sgShader_2Bone_NM_Pass1>);
    atexit(DynamicDtor_sgShader_2Bone_NM_Pass1_registration);
}

// The atexit destructor of g_sgShader_4Bone_NM_Pass1_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B37E) void DynamicDtor_sgShader_4Bone_NM_Pass1_registration() {
    g_sgShader_4Bone_NM_Pass1_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4Bone_NM_Pass1 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002197CA) void DynamicInit_sgShader_4Bone_NM_Pass1_registration() {
    new (&g_sgShader_4Bone_NM_Pass1_registration) suDataSetRegistration("sgShader_4Bone_NM_Pass1", suDataSetCreate<sgShader_4Bone_NM_Pass1>);
    atexit(DynamicDtor_sgShader_4Bone_NM_Pass1_registration);
}

// The atexit destructor of g_sgShader_1Bone_NM_Pass2_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B388) void DynamicDtor_sgShader_1Bone_NM_Pass2_registration() {
    g_sgShader_1Bone_NM_Pass2_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1Bone_NM_Pass2 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002197EA) void DynamicInit_sgShader_1Bone_NM_Pass2_registration() {
    new (&g_sgShader_1Bone_NM_Pass2_registration) suDataSetRegistration("sgShader_1Bone_NM_Pass2", suDataSetCreate<sgShader_1Bone_NM_Pass2>);
    atexit(DynamicDtor_sgShader_1Bone_NM_Pass2_registration);
}

// The atexit destructor of g_sgShader_2Bone_NM_Pass2_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B392) void DynamicDtor_sgShader_2Bone_NM_Pass2_registration() {
    g_sgShader_2Bone_NM_Pass2_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2Bone_NM_Pass2 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021980A) void DynamicInit_sgShader_2Bone_NM_Pass2_registration() {
    new (&g_sgShader_2Bone_NM_Pass2_registration) suDataSetRegistration("sgShader_2Bone_NM_Pass2", suDataSetCreate<sgShader_2Bone_NM_Pass2>);
    atexit(DynamicDtor_sgShader_2Bone_NM_Pass2_registration);
}

// The atexit destructor of g_sgShader_4Bone_NM_Pass2_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B39C) void DynamicDtor_sgShader_4Bone_NM_Pass2_registration() {
    g_sgShader_4Bone_NM_Pass2_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4Bone_NM_Pass2 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021982A) void DynamicInit_sgShader_4Bone_NM_Pass2_registration() {
    new (&g_sgShader_4Bone_NM_Pass2_registration) suDataSetRegistration("sgShader_4Bone_NM_Pass2", suDataSetCreate<sgShader_4Bone_NM_Pass2>);
    atexit(DynamicDtor_sgShader_4Bone_NM_Pass2_registration);
}

// The atexit destructor of g_sgShader_1Bone_ShadowReceiver_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B3A6) void DynamicDtor_sgShader_1Bone_ShadowReceiver_registration() {
    g_sgShader_1Bone_ShadowReceiver_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1Bone_ShadowReceiver (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021984A) void DynamicInit_sgShader_1Bone_ShadowReceiver_registration() {
    new (&g_sgShader_1Bone_ShadowReceiver_registration) suDataSetRegistration("sgShader_1Bone_ShadowReceiver", suDataSetCreate<sgShader_1Bone_ShadowReceiver>);
    atexit(DynamicDtor_sgShader_1Bone_ShadowReceiver_registration);
}

// The atexit destructor of g_sgShader_2Bone_ShadowReceiver_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B3B0) void DynamicDtor_sgShader_2Bone_ShadowReceiver_registration() {
    g_sgShader_2Bone_ShadowReceiver_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2Bone_ShadowReceiver (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021986A) void DynamicInit_sgShader_2Bone_ShadowReceiver_registration() {
    new (&g_sgShader_2Bone_ShadowReceiver_registration) suDataSetRegistration("sgShader_2Bone_ShadowReceiver", suDataSetCreate<sgShader_2Bone_ShadowReceiver>);
    atexit(DynamicDtor_sgShader_2Bone_ShadowReceiver_registration);
}

// The atexit destructor of g_sgShader_4Bone_ShadowReceiver_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B3BA) void DynamicDtor_sgShader_4Bone_ShadowReceiver_registration() {
    g_sgShader_4Bone_ShadowReceiver_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4Bone_ShadowReceiver (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021988A) void DynamicInit_sgShader_4Bone_ShadowReceiver_registration() {
    new (&g_sgShader_4Bone_ShadowReceiver_registration) suDataSetRegistration("sgShader_4Bone_ShadowReceiver", suDataSetCreate<sgShader_4Bone_ShadowReceiver>);
    atexit(DynamicDtor_sgShader_4Bone_ShadowReceiver_registration);
}

// The atexit destructor of g_sgShader_1BoneCodevision_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B3C4) void DynamicDtor_sgShader_1BoneCodevision_registration() {
    g_sgShader_1BoneCodevision_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1BoneCodevision (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002198AA) void DynamicInit_sgShader_1BoneCodevision_registration() {
    new (&g_sgShader_1BoneCodevision_registration) suDataSetRegistration("sgShader_1BoneCodevision", suDataSetCreate<sgShader_1BoneCodevision>);
    atexit(DynamicDtor_sgShader_1BoneCodevision_registration);
}

// The atexit destructor of g_sgShader_2BoneCodevision_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B3CE) void DynamicDtor_sgShader_2BoneCodevision_registration() {
    g_sgShader_2BoneCodevision_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2BoneCodevision (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002198CA) void DynamicInit_sgShader_2BoneCodevision_registration() {
    new (&g_sgShader_2BoneCodevision_registration) suDataSetRegistration("sgShader_2BoneCodevision", suDataSetCreate<sgShader_2BoneCodevision>);
    atexit(DynamicDtor_sgShader_2BoneCodevision_registration);
}

// The atexit destructor of g_sgShader_4BoneCodevision_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B3D8) void DynamicDtor_sgShader_4BoneCodevision_registration() {
    g_sgShader_4BoneCodevision_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4BoneCodevision (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002198EA) void DynamicInit_sgShader_4BoneCodevision_registration() {
    new (&g_sgShader_4BoneCodevision_registration) suDataSetRegistration("sgShader_4BoneCodevision", suDataSetCreate<sgShader_4BoneCodevision>);
    atexit(DynamicDtor_sgShader_4BoneCodevision_registration);
}

// The atexit destructor of g_sgShader_1BoneCel_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B3E2) void DynamicDtor_sgShader_1BoneCel_registration() {
    g_sgShader_1BoneCel_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_1BoneCel (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021990A) void DynamicInit_sgShader_1BoneCel_registration() {
    new (&g_sgShader_1BoneCel_registration) suDataSetRegistration("sgShader_1BoneCel", suDataSetCreate<sgShader_1BoneCel>);
    atexit(DynamicDtor_sgShader_1BoneCel_registration);
}

// The atexit destructor of g_sgShader_2BoneCel_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B3EC) void DynamicDtor_sgShader_2BoneCel_registration() {
    g_sgShader_2BoneCel_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_2BoneCel (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021992A) void DynamicInit_sgShader_2BoneCel_registration() {
    new (&g_sgShader_2BoneCel_registration) suDataSetRegistration("sgShader_2BoneCel", suDataSetCreate<sgShader_2BoneCel>);
    atexit(DynamicDtor_sgShader_2BoneCel_registration);
}

// The atexit destructor of g_sgShader_4BoneCel_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B3F6) void DynamicDtor_sgShader_4BoneCel_registration() {
    g_sgShader_4BoneCel_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_4BoneCel (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021994A) void DynamicInit_sgShader_4BoneCel_registration() {
    new (&g_sgShader_4BoneCel_registration) suDataSetRegistration("sgShader_4BoneCel", suDataSetCreate<sgShader_4BoneCel>);
    atexit(DynamicDtor_sgShader_4BoneCel_registration);
}

// The atexit destructor of g_sgShader_Background_Lit_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B400) void DynamicDtor_sgShader_Background_Lit_registration() {
    g_sgShader_Background_Lit_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Background_Lit (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021996A) void DynamicInit_sgShader_Background_Lit_registration() {
    new (&g_sgShader_Background_Lit_registration) suDataSetRegistration("sgShader_Background_Lit", suDataSetCreate<sgShader_Background_Lit>);
    atexit(DynamicDtor_sgShader_Background_Lit_registration);
}

// The atexit destructor of g_sgShader_Background_Unlit_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B40A) void DynamicDtor_sgShader_Background_Unlit_registration() {
    g_sgShader_Background_Unlit_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Background_Unlit (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021998A) void DynamicInit_sgShader_Background_Unlit_registration() {
    new (&g_sgShader_Background_Unlit_registration) suDataSetRegistration("sgShader_Background_Unlit", suDataSetCreate<sgShader_Background_Unlit>);
    atexit(DynamicDtor_sgShader_Background_Unlit_registration);
}

// The atexit destructor of g_sgShader_BackgroundCodeVision_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B414) void DynamicDtor_sgShader_BackgroundCodeVision_registration() {
    g_sgShader_BackgroundCodeVision_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_BackgroundCodeVision (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002199AA) void DynamicInit_sgShader_BackgroundCodeVision_registration() {
    new (&g_sgShader_BackgroundCodeVision_registration) suDataSetRegistration("sgShader_BackgroundCodeVision", suDataSetCreate<sgShader_BackgroundCodeVision>);
    atexit(DynamicDtor_sgShader_BackgroundCodeVision_registration);
}

// The atexit destructor of g_sgShader_Background_DOF_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B41E) void DynamicDtor_sgShader_Background_DOF_registration() {
    g_sgShader_Background_DOF_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Background_DOF (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002199CA) void DynamicInit_sgShader_Background_DOF_registration() {
    new (&g_sgShader_Background_DOF_registration) suDataSetRegistration("sgShader_Background_DOF", suDataSetCreate<sgShader_Background_DOF>);
    atexit(DynamicDtor_sgShader_Background_DOF_registration);
}

// The atexit destructor of g_sgShader_Background_DepthOnly_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B428) void DynamicDtor_sgShader_Background_DepthOnly_registration() {
    g_sgShader_Background_DepthOnly_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Background_DepthOnly (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x002199EA) void DynamicInit_sgShader_Background_DepthOnly_registration() {
    new (&g_sgShader_Background_DepthOnly_registration) suDataSetRegistration("sgShader_Background_DepthOnly", suDataSetCreate<sgShader_Background_DepthOnly>);
    atexit(DynamicDtor_sgShader_Background_DepthOnly_registration);
}

// The atexit destructor of g_sgShader_Background_ShadowCaster_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B432) void DynamicDtor_sgShader_Background_ShadowCaster_registration() {
    g_sgShader_Background_ShadowCaster_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Background_ShadowCaster (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219A0A) void DynamicInit_sgShader_Background_ShadowCaster_registration() {
    new (&g_sgShader_Background_ShadowCaster_registration) suDataSetRegistration("sgShader_Background_ShadowCaster", suDataSetCreate<sgShader_Background_ShadowCaster>);
    atexit(DynamicDtor_sgShader_Background_ShadowCaster_registration);
}

// The atexit destructor of g_sgShader_Background_ShadowReceiver_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B43C) void DynamicDtor_sgShader_Background_ShadowReceiver_registration() {
    g_sgShader_Background_ShadowReceiver_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Background_ShadowReceiver (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219A2A) void DynamicInit_sgShader_Background_ShadowReceiver_registration() {
    new (&g_sgShader_Background_ShadowReceiver_registration) suDataSetRegistration("sgShader_Background_ShadowReceiver", suDataSetCreate<sgShader_Background_ShadowReceiver>);
    atexit(DynamicDtor_sgShader_Background_ShadowReceiver_registration);
}

// The atexit destructor of g_sgShader_Background_ProjectedVertex_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B446) void DynamicDtor_sgShader_Background_ProjectedVertex_registration() {
    g_sgShader_Background_ProjectedVertex_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Background_ProjectedVertex (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219A4A) void DynamicInit_sgShader_Background_ProjectedVertex_registration() {
    new (&g_sgShader_Background_ProjectedVertex_registration) suDataSetRegistration("sgShader_Background_ProjectedVertex", suDataSetCreate<sgShader_Background_ProjectedVertex>);
    atexit(DynamicDtor_sgShader_Background_ProjectedVertex_registration);
}

// The atexit destructor of g_sgShader_Background_NM_Pass0_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B450) void DynamicDtor_sgShader_Background_NM_Pass0_registration() {
    g_sgShader_Background_NM_Pass0_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Background_NM_Pass0 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219A6A) void DynamicInit_sgShader_Background_NM_Pass0_registration() {
    new (&g_sgShader_Background_NM_Pass0_registration) suDataSetRegistration("sgShader_Background_NM_Pass0", suDataSetCreate<sgShader_Background_NM_Pass0>);
    atexit(DynamicDtor_sgShader_Background_NM_Pass0_registration);
}

// The atexit destructor of g_sgShader_Background_NM_Pass1_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B45A) void DynamicDtor_sgShader_Background_NM_Pass1_registration() {
    g_sgShader_Background_NM_Pass1_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Background_NM_Pass1 (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219A8A) void DynamicInit_sgShader_Background_NM_Pass1_registration() {
    new (&g_sgShader_Background_NM_Pass1_registration) suDataSetRegistration("sgShader_Background_NM_Pass1", suDataSetCreate<sgShader_Background_NM_Pass1>);
    atexit(DynamicDtor_sgShader_Background_NM_Pass1_registration);
}

// The atexit destructor of g_sgShader_Background_NM_Specular_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B464) void DynamicDtor_sgShader_Background_NM_Specular_registration() {
    g_sgShader_Background_NM_Specular_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Background_NM_Specular (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219AAA) void DynamicInit_sgShader_Background_NM_Specular_registration() {
    new (&g_sgShader_Background_NM_Specular_registration) suDataSetRegistration("sgShader_Background_NM_Specular", suDataSetCreate<sgShader_Background_NM_Specular>);
    atexit(DynamicDtor_sgShader_Background_NM_Specular_registration);
}

// The atexit destructor of g_sgShader_MotionVector_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B46E) void DynamicDtor_sgShader_MotionVector_registration() {
    g_sgShader_MotionVector_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_MotionVector (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219ACA) void DynamicInit_sgShader_MotionVector_registration() {
    new (&g_sgShader_MotionVector_registration) suDataSetRegistration("sgShader_MotionVector", suDataSetCreate<sgShader_MotionVector>);
    atexit(DynamicDtor_sgShader_MotionVector_registration);
}

// The atexit destructor of g_sgShader_Particle_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B478) void DynamicDtor_sgShader_Particle_registration() {
    g_sgShader_Particle_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Particle (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219AEA) void DynamicInit_sgShader_Particle_registration() {
    new (&g_sgShader_Particle_registration) suDataSetRegistration("sgShader_Particle", suDataSetCreate<sgShader_Particle>);
    atexit(DynamicDtor_sgShader_Particle_registration);
}

// The atexit destructor of g_sgShader_ParticleCodevision_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B482) void DynamicDtor_sgShader_ParticleCodevision_registration() {
    g_sgShader_ParticleCodevision_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_ParticleCodevision (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219B0A) void DynamicInit_sgShader_ParticleCodevision_registration() {
    new (&g_sgShader_ParticleCodevision_registration) suDataSetRegistration("sgShader_ParticleCodevision", suDataSetCreate<sgShader_ParticleCodevision>);
    atexit(DynamicDtor_sgShader_ParticleCodevision_registration);
}

// The atexit destructor of g_sgShader_ParticleVolume_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B48C) void DynamicDtor_sgShader_ParticleVolume_registration() {
    g_sgShader_ParticleVolume_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_ParticleVolume (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219B2A) void DynamicInit_sgShader_ParticleVolume_registration() {
    new (&g_sgShader_ParticleVolume_registration) suDataSetRegistration("sgShader_ParticleVolume", suDataSetCreate<sgShader_ParticleVolume>);
    atexit(DynamicDtor_sgShader_ParticleVolume_registration);
}

// The atexit destructor of g_sgShader_Particle_BulletTrail_registration: suDataSetRegistration::~suDataSetRegistration.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B496) void DynamicDtor_sgShader_Particle_BulletTrail_registration() {
    g_sgShader_Particle_BulletTrail_registration.suDataSetRegistration::~suDataSetRegistration();
}

// Registers the data set type sgShader_Particle_BulletTrail (SU_DataSet_Registration.h).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219B4A) void DynamicInit_sgShader_Particle_BulletTrail_registration() {
    new (&g_sgShader_Particle_BulletTrail_registration) suDataSetRegistration("sgShader_Particle_BulletTrail", suDataSetCreate<sgShader_Particle_BulletTrail>);
    atexit(DynamicDtor_sgShader_Particle_BulletTrail_registration);
}

// The atexit destructor of suDataSetManager::s_dataSets: DataSetMap::~DataSetMap.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B4A0) void DynamicDtor_suDataSetManager_s_dataSets() {
    suDataSetManager::s_dataSets.~DataSetMap();
}

// Constructs the data set map.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219B6A) void DynamicInit_suDataSetManager_s_dataSets() {
    new (&suDataSetManager::s_dataSets) DataSetMap;
    atexit(DynamicDtor_suDataSetManager_s_dataSets);
}

// The atexit destructor of suDataSetManager::s_records: DataSetRecordVector::_Tidy.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B1DA) void DynamicDtor_suDataSetManager_s_records() {
    suDataSetManager::s_records.~DataSetRecordVector();
}

// Registers the destructor of suDataSetManager::s_records (initialised statically: zeros).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219B80) void DynamicInit_suDataSetManager_s_records() {
    atexit(DynamicDtor_suDataSetManager_s_records);
}

// The atexit destructor of the std::string g_string_002D79EC (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B4AA) void DynamicDtor_string_002D79EC() {
    g_string_002D79EC.~DkString();
}

// Registers the destructor of g_string_002D79EC (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219B8C) void DynamicInit_string_002D79EC() {
    atexit(DynamicDtor_string_002D79EC);
}

// The atexit destructor of the std::string g_string_002D7A38 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B4B9) void DynamicDtor_string_002D7A38() {
    g_string_002D7A38.~DkString();
}

// Registers the destructor of g_string_002D7A38 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219B98) void DynamicInit_string_002D7A38() {
    atexit(DynamicDtor_string_002D7A38);
}

// The atexit destructor of the std::string g_string_002D7A54 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B4C8) void DynamicDtor_string_002D7A54() {
    g_string_002D7A54.~DkString();
}

// Registers the destructor of g_string_002D7A54 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219BA4) void DynamicInit_string_002D7A54() {
    atexit(DynamicDtor_string_002D7A54);
}

// The atexit destructor of the std::string g_string_002D7A70 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B4D7) void DynamicDtor_string_002D7A70() {
    g_string_002D7A70.~DkString();
}

// Registers the destructor of g_string_002D7A70 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219BB0) void DynamicInit_string_002D7A70() {
    atexit(DynamicDtor_string_002D7A70);
}

// The atexit destructor of the std::string g_string_002D7B58 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B4E6) void DynamicDtor_string_002D7B58() {
    g_string_002D7B58.~DkString();
}

// Registers the destructor of g_string_002D7B58 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219BBC) void DynamicInit_string_002D7B58() {
    atexit(DynamicDtor_string_002D7B58);
}

// The atexit destructor of the std::string g_string_002D7B94 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B4F5) void DynamicDtor_string_002D7B94() {
    g_string_002D7B94.~DkString();
}

// Registers the destructor of g_string_002D7B94 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219BC8) void DynamicInit_string_002D7B94() {
    atexit(DynamicDtor_string_002D7B94);
}

// The atexit destructor of the std::string g_string_002D7BF0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B504) void DynamicDtor_string_002D7BF0() {
    g_string_002D7BF0.~DkString();
}

// Constructs the std::string g_string_002D7BF0: its capacity (15) is in .data, the code sets the size.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219BD4) void DynamicInit_string_002D7BF0() {
    g_string_002D7BF0._Eos(0);   // the rest of std::string() is initialised statically
    atexit(DynamicDtor_string_002D7BF0);
}

// The atexit destructor of the std::string g_string_002D7C4C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B513) void DynamicDtor_string_002D7C4C() {
    g_string_002D7C4C.~DkString();
}

// Registers the destructor of g_string_002D7C4C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219BEC) void DynamicInit_string_002D7C4C() {
    atexit(DynamicDtor_string_002D7C4C);
}

// The atexit destructor of g_rimRunTime_0030F7B4: RimRunTimeManager::~RimRunTimeManager.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B52C) void DynamicDtor_rimRunTime_0030F7B4() {
    RimRunTimeManager_Dtor_0012CD24(&g_rimRunTime_0030F7B4);
}

// Constructs g_rimRunTime_0030F7B4 (RimRunTimeManager::RimRunTimeManager) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219BF8) void DynamicInit_rimRunTime_0030F7B4() {
    RimRunTimeManager_Ctor_0012CE48(&g_rimRunTime_0030F7B4);
    atexit(DynamicDtor_rimRunTime_0030F7B4);
}

// The atexit destructor of g_rimLoadData_0030F7A4: SU_LinkList<RimLoadData>::~SU_LinkList.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B522) void DynamicDtor_rimLoadData_0030F7A4() {
    SU_LinkList_RimLoadData_Dtor_0012C73F(&g_rimLoadData_0030F7A4);
}

// Constructs g_rimLoadData_0030F7A4 (LouieLinkList_Construct) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219C0E) void DynamicInit_rimLoadData_0030F7A4() {
    LouieLinkList_Construct_001397DC(&g_rimLoadData_0030F7A4);
    atexit(DynamicDtor_rimLoadData_0030F7A4);
}

// The atexit destructor of the std::string g_string_002D7E90 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B536) void DynamicDtor_string_002D7E90() {
    g_string_002D7E90.~DkString();
}

// Registers the destructor of g_string_002D7E90 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219C24) void DynamicInit_string_002D7E90() {
    atexit(DynamicDtor_string_002D7E90);
}

// The atexit destructor of the std::string g_string_002D7F48 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B545) void DynamicDtor_string_002D7F48() {
    g_string_002D7F48.~DkString();
}

// Registers the destructor of g_string_002D7F48 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219C30) void DynamicInit_string_002D7F48() {
    atexit(DynamicDtor_string_002D7F48);
}

// The atexit destructor of the std::string g_string_002D7F68 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B568) void DynamicDtor_string_002D7F68() {
    g_string_002D7F68.~DkString();
}

// Registers the destructor of g_string_002D7F68 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219C3C) void DynamicInit_string_002D7F68() {
    atexit(DynamicDtor_string_002D7F68);
}

// The atexit destructor of g_louieHooks_0030F8F4: LouieHookList::~SUList.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B577) void DynamicDtor_louieHooks_0030F8F4() {
    LouieHookList_Dtor_0013A654(&g_louieHooks_0030F8F4);
}

// Constructs g_louieHooks_0030F8F4 (LouieHookList::Clear) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219C48) void DynamicInit_louieHooks_0030F8F4() {
    LouieHookList_Clear_0013A7E0(&g_louieHooks_0030F8F4);
    atexit(DynamicDtor_louieHooks_0030F8F4);
}

// The atexit destructor of g_louieFonts_0030F93C: LouieFontTree_Destroy.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B581) void DynamicDtor_louieFonts_0030F93C() {
    LouieFontTree_Destroy_0013AA2C(&g_louieFonts_0030F93C);
}

// Constructs g_louieFonts_0030F93C (LouieFontSource::LouieFontSource) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219C5E) void DynamicInit_louieFonts_0030F93C() {
    LouieFontSource_Ctor_0013CDF8(&g_louieFonts_0030F93C);
    atexit(DynamicDtor_louieFonts_0030F93C);
}

// The atexit destructor of g_louieTextSource_0030F914: LouieTextSource::~LouieTextSource.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B554) void DynamicDtor_louieTextSource_0030F914() {
    LouieTextSource_Dtor_00147706(&g_louieTextSource_0030F914);
}

// Constructs g_louieTextSource_0030F914 (LouieTextSource::LouieTextSource) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219C74) void DynamicInit_louieTextSource_0030F914() {
    LouieTextSource_Ctor_00147A5D(&g_louieTextSource_0030F914);
    atexit(DynamicDtor_louieTextSource_0030F914);
}

// The atexit destructor of g_louieOverlays_0030F960: LouieNameList_DeleteAll.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B55E) void DynamicDtor_louieOverlays_0030F960() {
    LouieNameList_DeleteAll_00139211(&g_louieOverlays_0030F960);
}

// Constructs g_louieOverlays_0030F960 (LouieLinkList_Construct) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219C8A) void DynamicInit_louieOverlays_0030F960() {
    LouieLinkList_Construct_001397DC(&g_louieOverlays_0030F960);
    atexit(DynamicDtor_louieOverlays_0030F960);
}

// The atexit destructor of the std::string g_string_002D8018 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B58B) void DynamicDtor_string_002D8018() {
    g_string_002D8018.~DkString();
}

// Registers the destructor of g_string_002D8018 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219CA0) void DynamicInit_string_002D8018() {
    atexit(DynamicDtor_string_002D8018);
}

// The atexit destructor of the std::string g_string_002D8034 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B59A) void DynamicDtor_string_002D8034() {
    g_string_002D8034.~DkString();
}

// Registers the destructor of g_string_002D8034 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219CAC) void DynamicInit_string_002D8034() {
    atexit(DynamicDtor_string_002D8034);
}

// The atexit destructor of the std::string g_string_002D8064 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B5A9) void DynamicDtor_string_002D8064() {
    g_string_002D8064.~DkString();
}

// Registers the destructor of g_string_002D8064 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219CB8) void DynamicInit_string_002D8064() {
    atexit(DynamicDtor_string_002D8064);
}

// The atexit destructor of the std::string g_string_002D85BC (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B5B8) void DynamicDtor_string_002D85BC() {
    g_string_002D85BC.~DkString();
}

// Registers the destructor of g_string_002D85BC (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219CC4) void DynamicInit_string_002D85BC() {
    atexit(DynamicDtor_string_002D85BC);
}

// The atexit destructor of the std::string g_string_002D8620 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B5C7) void DynamicDtor_string_002D8620() {
    g_string_002D8620.~DkString();
}

// Registers the destructor of g_string_002D8620 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219CD0) void DynamicInit_string_002D8620() {
    atexit(DynamicDtor_string_002D8620);
}

// The atexit destructor of the std::string g_string_002D8644 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B5D6) void DynamicDtor_string_002D8644() {
    g_string_002D8644.~DkString();
}

// Registers the destructor of g_string_002D8644 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219CDC) void DynamicInit_string_002D8644() {
    atexit(DynamicDtor_string_002D8644);
}

// The atexit destructor of the std::string g_string_002D8660 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B5E5) void DynamicDtor_string_002D8660() {
    g_string_002D8660.~DkString();
}

// Registers the destructor of g_string_002D8660 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219CE8) void DynamicInit_string_002D8660() {
    atexit(DynamicDtor_string_002D8660);
}

// The atexit destructor of the std::string g_string_002D86B8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B5F4) void DynamicDtor_string_002D86B8() {
    g_string_002D86B8.~DkString();
}

// Registers the destructor of g_string_002D86B8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219CF4) void DynamicInit_string_002D86B8() {
    atexit(DynamicDtor_string_002D86B8);
}

// The atexit destructor of the std::string g_string_002D86D8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B603) void DynamicDtor_string_002D86D8() {
    g_string_002D86D8.~DkString();
}

// Registers the destructor of g_string_002D86D8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D00) void DynamicInit_string_002D86D8() {
    atexit(DynamicDtor_string_002D86D8);
}

// The atexit destructor of the CChain<int> g_chainInt_002D86F4: its inline destructor.
// PON_TEST: ret=void seeds=8 poke=0x002D86F4:0
PON_FUNC(0x0021B612) void DynamicDtor_chainInt_002D86F4() {
    g_chainInt_002D86F4.m_vptr = CChainInt_vftable_002AB034;   // inline ~CChain<int>
    CChainInt_shutdown_0014BBD5(&g_chainInt_002D86F4);
}

// Registers the destructor of the CChain<int> g_chainInt_002D86F4 (initialised statically).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D0C) void DynamicInit_chainInt_002D86F4() {
    atexit(DynamicDtor_chainInt_002D86F4);
}

// The atexit destructor of the std::string g_string_002D88C8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B626) void DynamicDtor_string_002D88C8() {
    g_string_002D88C8.~DkString();
}

// Registers the destructor of g_string_002D88C8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D18) void DynamicInit_string_002D88C8() {
    atexit(DynamicDtor_string_002D88C8);
}

// The atexit destructor of the std::string g_string_002D8900 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B635) void DynamicDtor_string_002D8900() {
    g_string_002D8900.~DkString();
}

// Registers the destructor of g_string_002D8900 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D24) void DynamicInit_string_002D8900() {
    atexit(DynamicDtor_string_002D8900);
}

// The atexit destructor of the std::string g_string_002D892C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B644) void DynamicDtor_string_002D892C() {
    g_string_002D892C.~DkString();
}

// Registers the destructor of g_string_002D892C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D30) void DynamicInit_string_002D892C() {
    atexit(DynamicDtor_string_002D892C);
}

// The atexit destructor of the std::string g_string_002D8994 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B653) void DynamicDtor_string_002D8994() {
    g_string_002D8994.~DkString();
}

// Registers the destructor of g_string_002D8994 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D3C) void DynamicInit_string_002D8994() {
    atexit(DynamicDtor_string_002D8994);
}

// The atexit destructor of the std::string g_string_002D89B8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B662) void DynamicDtor_string_002D89B8() {
    g_string_002D89B8.~DkString();
}

// Registers the destructor of g_string_002D89B8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D48) void DynamicInit_string_002D89B8() {
    atexit(DynamicDtor_string_002D89B8);
}

// The atexit destructor of the std::string g_string_002D8A48 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B68F) void DynamicDtor_string_002D8A48() {
    g_string_002D8A48.~DkString();
}

// Registers the destructor of g_string_002D8A48 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D54) void DynamicInit_string_002D8A48() {
    atexit(DynamicDtor_string_002D8A48);
}

// The atexit destructor of g_xbResources_00310308: XBPackedResource::~XBPackedResource.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B671) void DynamicDtor_xbResources_00310308() {
    XBPackedResource_Dtor_00156E8C(&g_xbResources_00310308);
}

// Constructs g_xbResources_00310308 (XBPackedResource::XBPackedResource) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D60) void DynamicInit_xbResources_00310308() {
    XBPackedResource_Ctor_00156D4B(&g_xbResources_00310308);
    atexit(DynamicDtor_xbResources_00310308);
}

// The atexit destructor of g_xbFont_00310330: XBFont::~XBFont.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B67B) void DynamicDtor_xbFont_00310330() {
    XBFont_Dtor_00177C7F(&g_xbFont_00310330);
}

// Constructs g_xbFont_00310330 (XBFont::XBFont) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D76) void DynamicInit_xbFont_00310330() {
    XBFont_Ctor_00177B8F(&g_xbFont_00310330);
    atexit(DynamicDtor_xbFont_00310330);
}

// The atexit destructor of g_xbFont_003102DC: XBFont::~XBFont.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B685) void DynamicDtor_xbFont_003102DC() {
    XBFont_Dtor_00177C7F(&g_xbFont_003102DC);
}

// Constructs g_xbFont_003102DC (XBFont::XBFont) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219D8C) void DynamicInit_xbFont_003102DC() {
    XBFont_Ctor_00177B8F(&g_xbFont_003102DC);
    atexit(DynamicDtor_xbFont_003102DC);
}

// The atexit destructor of g_xbMemoryMap_0031031C: XBMemoryMap::~XBMemoryMap.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B69E) void DynamicDtor_xbMemoryMap_0031031C() {
    XBMemoryMap_Dtor_00156B7F(&g_xbMemoryMap_0031031C);
}

// Constructs g_xbMemoryMap_0031031C (XBMemoryMap::XBMemoryMap) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219DA2) void DynamicInit_xbMemoryMap_0031031C() {
    XBMemoryMap_Ctor_00156B69(&g_xbMemoryMap_0031031C);
    atexit(DynamicDtor_xbMemoryMap_0031031C);
}

// The atexit destructor of the std::string g_string_002E10B8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B6B2) void DynamicDtor_string_002E10B8() {
    g_string_002E10B8.~DkString();
}

// Registers the destructor of g_string_002E10B8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219DB8) void DynamicInit_string_002E10B8() {
    atexit(DynamicDtor_string_002E10B8);
}

// The atexit destructor of g_mgFrameTimer_003126BC: suTimer::~suTimer.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B6A8) void DynamicDtor_mgFrameTimer_003126BC() {
    suTimer_Dtor_001173FF(&g_mgFrameTimer_003126BC);
}

// Constructs g_mgFrameTimer_003126BC (suTimer::suTimer) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219DC4) void DynamicInit_mgFrameTimer_003126BC() {
    suTimer_Ctor_001173B2(&g_mgFrameTimer_003126BC);
    atexit(DynamicDtor_mgFrameTimer_003126BC);
}

// Copies g_mgDripScale_003126CC from another (non-constant) global.
// PON_TEST: ret=void seeds=8 poke=0x002E10A0:float
PON_FUNC(0x00219DDA) void DynamicInit_mgDripScale_003126CC() {
    g_mgDripScale_003126CC = g_mgDripScaleDefault_002E10A0;
}

// The atexit destructor of the std::string g_mgDripString_0031277C (unoptimised: an unused
// 0x10-byte frame).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B6C1) void DynamicDtor_mgDripString_0031277C() {
    g_mgDripString_0031277C.~DkString();
}

// The header std::string of MG_DripText.cpp (unoptimised: the inline constructor
// calls _Tidy(false, 0), in an unused 0x18-byte frame).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219DEB) void DynamicInit_mgDripString_0031277C() {
    g_mgDripString_0031277C._Tidy(false, 0);   // std::string(): the unoptimised inline constructor
    atexit(DynamicDtor_mgDripString_0031277C);
}

// Constructs the 0x44 code-rain vertices (mgDripVertex, 0x18 bytes). Unoptimised code
// (MG_DripText.cpp is compiled without optimisation): a counted loop on the stack.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219E0C) void DynamicInit_dripVertices_003267A8() {
    for (s32 i = 0; i < 68; i++)
        mgDripVertex_Ctor_0015D29C(&g_dripVertices_003267A8[i]);
}

// The code-rain colour (MG_DripText.cpp, unoptimised): {90/255, 1, 65/255, 0}.
// PON_TEST: ret=void seeds=8 poke=0x003267A4:float
PON_FUNC(0x00219E45) void DynamicInit_dripColour_00326798() {
    g_dripColour_00326798[0] = 90.0f / 255.0f;
    g_dripColour_00326798[1] = 1.0f;
    g_dripColour_00326798[2] = 65.0f / 255.0f;
    g_dripColour_00326798[3] = 0.0f;
}

// The 64x64 code-rain cells (MG_DripText.cpp, unoptimised): the inline constructor of
// each 0x14-byte cell, in a counted loop.
// PON_TEST: ret=void seeds=8 poke=0x00312798:int poke=0x0031279C:int poke=0x003127A0:int poke=0x003127A4:int poke=0x003127A8:int poke=0x00326784:int poke=0x00326788:int poke=0x0032678C:int poke=0x00326790:int poke=0x00326794:int
PON_FUNC(0x00219E8A) void DynamicInit_dripCells_00312798() {
    for (s32 i = 0; i < 64 * 64; i++) {
        mgDripCellInit& cell = g_dripCells_00312798[i];
        cell.m_0C = 0.0f;
        cell.m_08 = 1.0f;
        cell.m_04 = 0.0f;
        cell.m_00 = 0.0f;
        cell.m_10 = 0;
    }
}

// The atexit destructor of the std::string g_string_002E128C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B6D7) void DynamicDtor_string_002E128C() {
    g_string_002E128C.~DkString();
}

// Registers the destructor of g_string_002E128C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F01) void DynamicInit_string_002E128C() {
    atexit(DynamicDtor_string_002E128C);
}

// The atexit destructor of the std::string g_string_002E12B0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B6E6) void DynamicDtor_string_002E12B0() {
    g_string_002E12B0.~DkString();
}

// Registers the destructor of g_string_002E12B0 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F0D) void DynamicInit_string_002E12B0() {
    atexit(DynamicDtor_string_002E12B0);
}

// Constructs g_fxSaved_00326FD0 (mgFxSaved::Construct); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F19) void DynamicInit_fxSaved_00326FD0() {
    mgFxSaved_Construct_0015D6DB(&g_fxSaved_00326FD0);
}

// Constructs g_fxVec4s_003271D0 (mgFxVec4Array::Construct); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F23) void DynamicInit_fxVec4s_003271D0() {
    mgFxVec4Array_Construct_0015E230(&g_fxVec4s_003271D0);
}

// The atexit destructor of the std::string g_string_002E1310 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B6F5) void DynamicDtor_string_002E1310() {
    g_string_002E1310.~DkString();
}

// Registers the destructor of g_string_002E1310 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F2D) void DynamicInit_string_002E1310() {
    atexit(DynamicDtor_string_002E1310);
}

// The atexit destructor of the std::string g_string_002E1380 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B704) void DynamicDtor_string_002E1380() {
    g_string_002E1380.~DkString();
}

// Registers the destructor of g_string_002E1380 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F39) void DynamicInit_string_002E1380() {
    atexit(DynamicDtor_string_002E1380);
}

// The atexit destructor of the std::string g_string_002E139C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B713) void DynamicDtor_string_002E139C() {
    g_string_002E139C.~DkString();
}

// Registers the destructor of g_string_002E139C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F45) void DynamicInit_string_002E139C() {
    atexit(DynamicDtor_string_002E139C);
}

// The atexit destructor of the std::string g_string_002E13BC (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B722) void DynamicDtor_string_002E13BC() {
    g_string_002E13BC.~DkString();
}

// Registers the destructor of g_string_002E13BC (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F51) void DynamicInit_string_002E13BC() {
    atexit(DynamicDtor_string_002E13BC);
}

// The atexit destructor of the std::string g_string_002E1450 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B731) void DynamicDtor_string_002E1450() {
    g_string_002E1450.~DkString();
}

// Registers the destructor of g_string_002E1450 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F5D) void DynamicInit_string_002E1450() {
    atexit(DynamicDtor_string_002E1450);
}

// The atexit destructor of the std::string g_string_002E14A8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B740) void DynamicDtor_string_002E14A8() {
    g_string_002E14A8.~DkString();
}

// Registers the destructor of g_string_002E14A8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F69) void DynamicInit_string_002E14A8() {
    atexit(DynamicDtor_string_002E14A8);
}

// Copies g_nearZ_0032C570 from another (non-constant) global.
// PON_TEST: ret=void seeds=8 poke=0x002E1490:float
PON_FUNC(0x00219F75) void DynamicInit_nearZ_0032C570() {
    g_nearZ_0032C570 = g_nearZDefault_002E1490;
}

// The atexit destructor of the std::string g_string_002E155C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B74F) void DynamicDtor_string_002E155C() {
    g_string_002E155C.~DkString();
}

// Registers the destructor of g_string_002E155C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F86) void DynamicInit_string_002E155C() {
    atexit(DynamicDtor_string_002E155C);
}

// The atexit destructor of the std::string g_string_002E15E4 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B75E) void DynamicDtor_string_002E15E4() {
    g_string_002E15E4.~DkString();
}

// Registers the destructor of g_string_002E15E4 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F92) void DynamicInit_string_002E15E4() {
    atexit(DynamicDtor_string_002E15E4);
}

// The atexit destructor of the std::string g_string_002E1604 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B76D) void DynamicDtor_string_002E1604() {
    g_string_002E1604.~DkString();
}

// Registers the destructor of g_string_002E1604 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219F9E) void DynamicInit_string_002E1604() {
    atexit(DynamicDtor_string_002E1604);
}

// The atexit destructor of the std::string g_string_002E1640 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B786) void DynamicDtor_string_002E1640() {
    g_string_002E1640.~DkString();
}

// Registers the destructor of g_string_002E1640 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219FAA) void DynamicInit_string_002E1640() {
    atexit(DynamicDtor_string_002E1640);
}

// The atexit destructor of g_surfaceMaterial_0032C5C8: SX3Material::~SX3Material.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B77C) void DynamicDtor_surfaceMaterial_0032C5C8() {
    SX3Material_Dtor_000A8B94(&g_surfaceMaterial_0032C5C8);
}

// Constructs g_surfaceMaterial_0032C5C8 (SX2SurfaceMaterial::SX2SurfaceMaterial) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219FB6) void DynamicInit_surfaceMaterial_0032C5C8() {
    SX2SurfaceMaterial_Ctor_000FFAB3(&g_surfaceMaterial_0032C5C8);
    atexit(DynamicDtor_surfaceMaterial_0032C5C8);
}

// The atexit destructor of the std::string g_string_002E16F4 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B795) void DynamicDtor_string_002E16F4() {
    g_string_002E16F4.~DkString();
}

// Registers the destructor of g_string_002E16F4 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219FCC) void DynamicInit_string_002E16F4() {
    atexit(DynamicDtor_string_002E16F4);
}

// The atexit destructor of the std::string g_string_002E1744 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B7BB) void DynamicDtor_string_002E1744() {
    g_string_002E1744.~DkString();
}

// Registers the destructor of g_string_002E1744 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219FD8) void DynamicInit_string_002E1744() {
    atexit(DynamicDtor_string_002E1744);
}

// The four particle UV pairs (SG_ParticleElement.cpp): a zeroing inline constructor.
// PON_TEST: ret=void seeds=8 poke=0x0032C6E8:int poke=0x0032C6EC:int poke=0x0032C700:int poke=0x0032C704:int
PON_FUNC(0x00219FE4) void DynamicInit_sgParticleUV_0032C6E8() {
    for (s32 i = 0; i < 4; i++) {
        g_sgParticleUV_0032C6E8[i][0] = 0.0f;
        g_sgParticleUV_0032C6E8[i][1] = 0.0f;
    }
}

// The atexit destructor of g_sgParticleElements_0032C708: sgParticleElement::~sgParticleElement for each of the 6004 elements.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B7A4) void DynamicDtor_sgParticleElements_0032C708() {
    eh_vector_destructor_iterator_001F92F8(&g_sgParticleElements_0032C708, 0xC, 6004, (void*)&sgParticleElement_Dtor_001661CE);
}

// Constructs the 6004 elements (0xC bytes) of g_sgParticleElements_0032C708.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x00219FFF) void DynamicInit_sgParticleElements_0032C708() {
    eh_vector_constructor_iterator_001F93BA(&g_sgParticleElements_0032C708, 0xC, 6004, (void*)&sgParticleElement_Ctor_001665AE, (void*)&sgParticleElement_Dtor_001661CE);
    atexit(DynamicDtor_sgParticleElements_0032C708);
}

// The particle vertex batch (SG_ParticleElement.cpp): 104 vertices of 0x18 bytes (position
// 0, colour 0xFFFFFFFF, uv 0); SG_ParticleElement.cpp declares 100.
// PON_TEST: ret=void seeds=8 poke=0x0033E078:int poke=0x0033E07C:int poke=0x0033E080:int poke=0x0033E084:int poke=0x0033E088:int poke=0x0033E08C:int poke=0x0033EA20:int poke=0x0033EA24:int poke=0x0033EA28:int poke=0x0033EA2C:int poke=0x0033EA30:int poke=0x0033EA34:int
PON_FUNC(0x0021A026) void DynamicInit_sgParticleBatch_0033E078() {
    for (s32 i = 0; i < 104; i++) {
        ParticleVertexInit& v = g_sgParticleBatch_0033E078[i];
        v.m_colour = 0xFFFFFFFF;   // MSVC: or -1
        v.m_x = 0.0f;
        v.m_y = 0.0f;
        v.m_z = 0.0f;
        v.m_u = 0.0f;
        v.m_v = 0.0f;
    }
}

// The atexit destructor of the std::string g_string_002E1780 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B7CA) void DynamicDtor_string_002E1780() {
    g_string_002E1780.~DkString();
}

// Registers the destructor of g_string_002E1780 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A054) void DynamicInit_string_002E1780() {
    atexit(DynamicDtor_string_002E1780);
}

// The atexit destructor of the std::string g_string_002E17A0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B7D9) void DynamicDtor_string_002E17A0() {
    g_string_002E17A0.~DkString();
}

// Registers the destructor of g_string_002E17A0 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A060) void DynamicInit_string_002E17A0() {
    atexit(DynamicDtor_string_002E17A0);
}

// The atexit destructor of the std::string g_string_002E1838 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B7E8) void DynamicDtor_string_002E1838() {
    g_string_002E1838.~DkString();
}

// Registers the destructor of g_string_002E1838 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A06C) void DynamicInit_string_002E1838() {
    atexit(DynamicDtor_string_002E1838);
}

// The atexit destructor of the std::string g_string_002E1858 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B7F7) void DynamicDtor_string_002E1858() {
    g_string_002E1858.~DkString();
}

// Registers the destructor of g_string_002E1858 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A078) void DynamicInit_string_002E1858() {
    atexit(DynamicDtor_string_002E1858);
}

// The atexit destructor of the std::string g_string_002E18FC (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B806) void DynamicDtor_string_002E18FC() {
    g_string_002E18FC.~DkString();
}

// Registers the destructor of g_string_002E18FC (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A084) void DynamicInit_string_002E18FC() {
    atexit(DynamicDtor_string_002E18FC);
}

// The atexit destructor of the std::string g_string_002E1960 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B815) void DynamicDtor_string_002E1960() {
    g_string_002E1960.~DkString();
}

// Registers the destructor of g_string_002E1960 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A090) void DynamicInit_string_002E1960() {
    atexit(DynamicDtor_string_002E1960);
}

// The atexit destructor of g_sgResourceManager_0033EC00: SG_SX3ResourceManager::Destruct.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B824) void DynamicDtor_sgResourceManager_0033EC00() {
    SG_SX3ResourceManager_Destruct_0016C0DD(&g_sgResourceManager_0033EC00);
}

// Constructs g_sgResourceManager_0033EC00 (SG_SX3ResourceManager::SG_SX3ResourceManager) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A09C) void DynamicInit_sgResourceManager_0033EC00() {
    SG_SX3ResourceManager_Ctor_0016C216(&g_sgResourceManager_0033EC00);
    atexit(DynamicDtor_sgResourceManager_0033EC00);
}

// The 0x200 platform objects (SG_SX3ResourceManager.cpp, 0x10 bytes): all four fields 0.
// PON_TEST: ret=void seeds=8 poke=0x0033ED98:int poke=0x0033ED9C:int poke=0x0033EDA0:int poke=0x0033EDA4:int poke=0x00340D88:int poke=0x00340D8C:int poke=0x00340D90:int poke=0x00340D94:int
PON_FUNC(0x0021A0B2) void DynamicInit_sgPlatformObjects_0033ED98() {
    for (s32 i = 0; i < 512; i++)
        for (s32 j = 0; j < 4; j++)
            g_sgPlatformObjects_0033ED98[i].m_value[j] = 0;
}

// The atexit destructor of the std::string g_string_002E19A0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B82E) void DynamicDtor_string_002E19A0() {
    g_string_002E19A0.~DkString();
}

// Registers the destructor of g_string_002E19A0 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A0D0) void DynamicInit_string_002E19A0() {
    atexit(DynamicDtor_string_002E19A0);
}

// The atexit destructor of the std::string g_string_002E1A00 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B83D) void DynamicDtor_string_002E1A00() {
    g_string_002E1A00.~DkString();
}

// Registers the destructor of g_string_002E1A00 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A0DC) void DynamicInit_string_002E1A00() {
    atexit(DynamicDtor_string_002E1A00);
}

// The atexit destructor of the std::string g_string_002E1A1C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B84C) void DynamicDtor_string_002E1A1C() {
    g_string_002E1A1C.~DkString();
}

// Registers the destructor of g_string_002E1A1C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A0E8) void DynamicInit_string_002E1A1C() {
    atexit(DynamicDtor_string_002E1A1C);
}

// The atexit destructor of the std::string g_string_002E1A40 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B85B) void DynamicDtor_string_002E1A40() {
    g_string_002E1A40.~DkString();
}

// Registers the destructor of g_string_002E1A40 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A0F4) void DynamicInit_string_002E1A40() {
    atexit(DynamicDtor_string_002E1A40);
}

// The atexit destructor of the std::string g_string_002E1AA0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B86A) void DynamicDtor_string_002E1AA0() {
    g_string_002E1AA0.~DkString();
}

// Registers the destructor of g_string_002E1AA0 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A100) void DynamicInit_string_002E1AA0() {
    atexit(DynamicDtor_string_002E1AA0);
}

// 0x400 records of 0x4C bytes whose first four floats are zeroed (a Vec4 member's inline constructor).
// PON_TEST: ret=void seeds=8 poke=0x00353B80:int poke=0x00353B84:int poke=0x00353B88:int poke=0x00353B8C:int poke=0x00366B34:int poke=0x00366B38:int poke=0x00366B3C:int poke=0x00366B40:int
PON_FUNC(0x0021A10C) void DynamicInit_sgRecords_00353B80() {
    for (s32 i = 0; i < 1024; i++)
        for (s32 j = 0; j < 4; j++)
            g_sgRecords_00353B80[i].m_value[j] = 0.0f;
}

// The atexit destructor of the std::string g_string_002E1AF8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B879) void DynamicDtor_string_002E1AF8() {
    g_string_002E1AF8.~DkString();
}

// Registers the destructor of g_string_002E1AF8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A133) void DynamicInit_string_002E1AF8() {
    atexit(DynamicDtor_string_002E1AF8);
}

// Constructs g_sgMatrixStack_00366F18 (sgMatrixStack_Construct); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A13F) void DynamicInit_sgMatrixStack_00366F18() {
    sgMatrixStack_Construct_0016FC63(&g_sgMatrixStack_00366F18);
}

// The atexit destructor of the std::string g_string_002E1B18 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B888) void DynamicDtor_string_002E1B18() {
    g_string_002E1B18.~DkString();
}

// Registers the destructor of g_string_002E1B18 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A149) void DynamicInit_string_002E1B18() {
    atexit(DynamicDtor_string_002E1B18);
}

// The atexit destructor of the std::string g_string_002E1B90 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B897) void DynamicDtor_string_002E1B90() {
    g_string_002E1B90.~DkString();
}

// Registers the destructor of g_string_002E1B90 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A155) void DynamicInit_string_002E1B90() {
    atexit(DynamicDtor_string_002E1B90);
}

// The atexit destructor of the std::string g_string_002E1C2C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B8A6) void DynamicDtor_string_002E1C2C() {
    g_string_002E1C2C.~DkString();
}

// Registers the destructor of g_string_002E1C2C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A161) void DynamicInit_string_002E1C2C() {
    atexit(DynamicDtor_string_002E1C2C);
}

// Four 0x10-byte records, all fields 0.
// PON_TEST: ret=void seeds=8 poke=0x003677B8:int poke=0x003677BC:int poke=0x003677C0:int poke=0x003677C4:int poke=0x003677E8:int poke=0x003677EC:int poke=0x003677F0:int poke=0x003677F4:int
PON_FUNC(0x0021A16D) void DynamicInit_sgLightSlots_003677B8() {
    for (s32 i = 0; i < 4; i++)
        for (s32 j = 0; j < 4; j++)
            g_sgLightSlots_003677B8[i].m_value[j] = 0;
}

// Two 0x10-byte records, all fields 0.
// PON_TEST: ret=void seeds=8 poke=0x00367784:int poke=0x00367788:int poke=0x0036778C:int poke=0x00367790:int poke=0x00367794:int poke=0x00367798:int poke=0x0036779C:int poke=0x003677A0:int
PON_FUNC(0x0021A189) void DynamicInit_sgLightSlots_00367784() {
    for (s32 i = 0; i < 2; i++)
        for (s32 j = 0; j < 4; j++)
            g_sgLightSlots_00367784[i].m_value[j] = 0;
}

// Three 0x10-byte records, all fields 0.
// PON_TEST: ret=void seeds=8 poke=0x00367848:int poke=0x0036784C:int poke=0x00367850:int poke=0x00367854:int poke=0x00367868:int poke=0x0036786C:int poke=0x00367870:int poke=0x00367874:int
PON_FUNC(0x0021A1A5) void DynamicInit_sgLightSlots_00367848() {
    for (s32 i = 0; i < 3; i++)
        for (s32 j = 0; j < 4; j++)
            g_sgLightSlots_00367848[i].m_value[j] = 0;
}

// The atexit destructor of the std::string g_string_002E1C6C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B8B5) void DynamicDtor_string_002E1C6C() {
    g_string_002E1C6C.~DkString();
}

// Registers the destructor of g_string_002E1C6C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A1C1) void DynamicInit_string_002E1C6C() {
    atexit(DynamicDtor_string_002E1C6C);
}

// The atexit destructor of the std::string g_string_002E1CA4 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B8C4) void DynamicDtor_string_002E1CA4() {
    g_string_002E1CA4.~DkString();
}

// Registers the destructor of g_string_002E1CA4 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A1CD) void DynamicInit_string_002E1CA4() {
    atexit(DynamicDtor_string_002E1CA4);
}

// The atexit destructor of the std::string g_string_002E1CC8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B8D3) void DynamicDtor_string_002E1CC8() {
    g_string_002E1CC8.~DkString();
}

// Registers the destructor of g_string_002E1CC8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A1D9) void DynamicInit_string_002E1CC8() {
    atexit(DynamicDtor_string_002E1CC8);
}

// The atexit destructor of the std::string g_string_002E1D4C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B8E2) void DynamicDtor_string_002E1D4C() {
    g_string_002E1D4C.~DkString();
}

// Registers the destructor of g_string_002E1D4C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A1E5) void DynamicInit_string_002E1D4C() {
    atexit(DynamicDtor_string_002E1D4C);
}

// The atexit destructor of the std::string g_string_002E1D88 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B8F1) void DynamicDtor_string_002E1D88() {
    g_string_002E1D88.~DkString();
}

// Registers the destructor of g_string_002E1D88 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A1F1) void DynamicInit_string_002E1D88() {
    atexit(DynamicDtor_string_002E1D88);
}

// The atexit destructor of the std::string g_string_002E1E70 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B900) void DynamicDtor_string_002E1E70() {
    g_string_002E1E70.~DkString();
}

// Registers the destructor of g_string_002E1E70 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A1FD) void DynamicInit_string_002E1E70() {
    atexit(DynamicDtor_string_002E1E70);
}

// Constructs g_sgBgVertexConstants_00367914 (sgBgVertexConstants::sgBgVertexConstants); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A209) void DynamicInit_sgBgVertexConstants_00367914() {
    sgBgVertexConstants_Ctor_00173440(&g_sgBgVertexConstants_00367914);
}

// Copies g_sgBgCodevisionAxes_003678F0[0], g_sgBgCodevisionAxes_003678F0[1], g_sgBgCodevisionAxes_003678F0[2], g_sgBgCodevisionAxes_003678F0[3], g_sgBgCodevisionAxes_003678F0[4], g_sgBgCodevisionAxes_003678F0[5] from another (non-constant) global.
// PON_TEST: ret=void seeds=8 poke=0x002D6FBC:float poke=0x002D6FC0:float poke=0x002D6FC4:float poke=0x002D6FC8:float poke=0x002D6FCC:float poke=0x002D6FD0:float
PON_FUNC(0x0021A213) void DynamicInit_sgBgCodevisionAxes_003678F0() {
    g_sgBgCodevisionAxes_003678F0[0] = g_mathAxes_002D6FBC[0];
    g_sgBgCodevisionAxes_003678F0[1] = g_mathAxes_002D6FBC[1];
    g_sgBgCodevisionAxes_003678F0[2] = g_mathAxes_002D6FBC[2];
    g_sgBgCodevisionAxes_003678F0[3] = g_mathAxes_002D6FBC[3];
    g_sgBgCodevisionAxes_003678F0[4] = g_mathAxes_002D6FBC[4];
    g_sgBgCodevisionAxes_003678F0[5] = g_mathAxes_002D6FBC[5];
}

// The atexit destructor of the std::string g_string_002E1FF8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B90F) void DynamicDtor_string_002E1FF8() {
    g_string_002E1FF8.~DkString();
}

// Registers the destructor of g_string_002E1FF8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A274) void DynamicInit_string_002E1FF8() {
    atexit(DynamicDtor_string_002E1FF8);
}

// The atexit destructor of the std::string g_string_002E2030 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B91E) void DynamicDtor_string_002E2030() {
    g_string_002E2030.~DkString();
}

// Registers the destructor of g_string_002E2030 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A280) void DynamicInit_string_002E2030() {
    atexit(DynamicDtor_string_002E2030);
}

// The atexit destructor of the std::string g_string_002E20A4 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B92D) void DynamicDtor_string_002E20A4() {
    g_string_002E20A4.~DkString();
}

// Registers the destructor of g_string_002E20A4 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A28C) void DynamicInit_string_002E20A4() {
    atexit(DynamicDtor_string_002E20A4);
}

// Constructs g_sgMotionVectorConstants_003679A0 (sgMat4x2::sgMat4x2); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A298) void DynamicInit_sgMotionVectorConstants_003679A0() {
    sgMat4x2_Ctor_001743FF(&g_sgMotionVectorConstants_003679A0);
}

// The atexit destructor of the std::string g_string_002E20F0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B93C) void DynamicDtor_string_002E20F0() {
    g_string_002E20F0.~DkString();
}

// Registers the destructor of g_string_002E20F0 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A2A2) void DynamicInit_string_002E20F0() {
    atexit(DynamicDtor_string_002E20F0);
}

// The atexit destructor of the std::string g_string_002E2158 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B94B) void DynamicDtor_string_002E2158() {
    g_string_002E2158.~DkString();
}

// Registers the destructor of g_string_002E2158 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A2AE) void DynamicInit_string_002E2158() {
    atexit(DynamicDtor_string_002E2158);
}

// Copies g_sgParticleVolumeCentre_00367AE8[0], g_sgParticleVolumeCentre_00367AE8[1], g_sgParticleVolumeCentre_00367AE8[2] from another (non-constant) global.
// PON_TEST: ret=void seeds=8 poke=0x0030BFC0:float poke=0x0030BFC4:float poke=0x0030BFC8:float
PON_FUNC(0x0021A2BA) void DynamicInit_sgParticleVolumeCentre_00367AE8() {
    g_sgParticleVolumeCentre_00367AE8[0] = g_vec3Zero_0030BFC0[0];
    g_sgParticleVolumeCentre_00367AE8[1] = g_vec3Zero_0030BFC0[1];
    g_sgParticleVolumeCentre_00367AE8[2] = g_vec3Zero_0030BFC0[2];
}

// Copies g_sgParticleVolumeOffset_00367AF4[0], g_sgParticleVolumeOffset_00367AF4[1], g_sgParticleVolumeOffset_00367AF4[2] from another (non-constant) global.
// PON_TEST: ret=void seeds=8 poke=0x0030BFC0:float poke=0x0030BFC4:float poke=0x0030BFC8:float
PON_FUNC(0x0021A2EB) void DynamicInit_sgParticleVolumeOffset_00367AF4() {
    g_sgParticleVolumeOffset_00367AF4[0] = g_vec3Zero_0030BFC0[0];
    g_sgParticleVolumeOffset_00367AF4[1] = g_vec3Zero_0030BFC0[1];
    g_sgParticleVolumeOffset_00367AF4[2] = g_vec3Zero_0030BFC0[2];
}

// Constructs g_sgParticleVolumeConstants_00367B80 (sgParticleVolumeConstants::sgParticleVolumeConstants); its destructor is trivial (no atexit).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A31C) void DynamicInit_sgParticleVolumeConstants_00367B80() {
    sgParticleVolumeConstants_Ctor_001744E3(&g_sgParticleVolumeConstants_00367B80);
}

// Copy-constructs g_sgParticleVolumePrevMatrix_00367CA0 from g_mat4Identity_0030BF80 (Mat4 copy constructor); no destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A326) void DynamicInit_sgParticleVolumePrevMatrix_00367CA0() {
    Mat4_CopyCtor_0011012B(&g_sgParticleVolumePrevMatrix_00367CA0, &g_mat4Identity_0030BF80);
}

// Copies g_sgBulletTrailTarget_00367CE0[0], g_sgBulletTrailTarget_00367CE0[1], g_sgBulletTrailTarget_00367CE0[2] from another (non-constant) global.
// PON_TEST: ret=void seeds=8 poke=0x0030BFC0:float poke=0x0030BFC4:float poke=0x0030BFC8:float
PON_FUNC(0x0021A336) void DynamicInit_sgBulletTrailTarget_00367CE0() {
    g_sgBulletTrailTarget_00367CE0[0] = g_vec3Zero_0030BFC0[0];
    g_sgBulletTrailTarget_00367CE0[1] = g_vec3Zero_0030BFC0[1];
    g_sgBulletTrailTarget_00367CE0[2] = g_vec3Zero_0030BFC0[2];
}

// The atexit destructor of the std::string g_string_002E225C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B95A) void DynamicDtor_string_002E225C() {
    g_string_002E225C.~DkString();
}

// Registers the destructor of g_string_002E225C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A367) void DynamicInit_string_002E225C() {
    atexit(DynamicDtor_string_002E225C);
}

// Copy-constructs g_sgMatrix_00367D10 from g_mat4Identity_0030BF80 (Mat4 copy constructor); no destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A373) void DynamicInit_sgMatrix_00367D10() {
    Mat4_CopyCtor_0011012B(&g_sgMatrix_00367D10, &g_mat4Identity_0030BF80);
}

// The atexit destructor of the std::string g_string_002E22C0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B969) void DynamicDtor_string_002E22C0() {
    g_string_002E22C0.~DkString();
}

// Registers the destructor of g_string_002E22C0 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A383) void DynamicInit_string_002E22C0() {
    atexit(DynamicDtor_string_002E22C0);
}

// The atexit destructor of the std::string g_string_002E22E0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B978) void DynamicDtor_string_002E22E0() {
    g_string_002E22E0.~DkString();
}

// Registers the destructor of g_string_002E22E0 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A38F) void DynamicInit_string_002E22E0() {
    atexit(DynamicDtor_string_002E22E0);
}

// The atexit destructor of the std::string g_string_002E23E4 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B987) void DynamicDtor_string_002E23E4() {
    g_string_002E23E4.~DkString();
}

// Registers the destructor of g_string_002E23E4 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A39B) void DynamicInit_string_002E23E4() {
    atexit(DynamicDtor_string_002E23E4);
}

// The atexit destructor of the std::string g_string_002E2498 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B996) void DynamicDtor_string_002E2498() {
    g_string_002E2498.~DkString();
}

// Registers the destructor of g_string_002E2498 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A3A7) void DynamicInit_string_002E2498() {
    atexit(DynamicDtor_string_002E2498);
}

// The atexit destructor of the std::string g_string_002E26B0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B9A5) void DynamicDtor_string_002E26B0() {
    g_string_002E26B0.~DkString();
}

// Registers the destructor of g_string_002E26B0 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A3B3) void DynamicInit_string_002E26B0() {
    atexit(DynamicDtor_string_002E26B0);
}

// The skin colour (SG_Shader_Skeleton.cpp): a copy of the white colour (a 16-byte struct copy).
// PON_TEST: ret=void seeds=8 poke=0x002D6F40:float poke=0x002D6F44:float poke=0x002D6F48:float poke=0x002D6F4C:float
PON_FUNC(0x0021A3BF) void DynamicInit_sgSkinColour_00367D90() {
    g_sgSkinColour_00367D90 = g_colourWhite_002D6F40;
}

// Copies g_sgSkinVector_00367E40[0], g_sgSkinVector_00367E40[1], g_sgSkinVector_00367E40[2] from another (non-constant) global.
// PON_TEST: ret=void seeds=8 poke=0x0030BFC0:float poke=0x0030BFC4:float poke=0x0030BFC8:float
PON_FUNC(0x0021A3D2) void DynamicInit_sgSkinVector_00367E40() {
    g_sgSkinVector_00367E40[0] = g_vec3Zero_0030BFC0[0];
    g_sgSkinVector_00367E40[1] = g_vec3Zero_0030BFC0[1];
    g_sgSkinVector_00367E40[2] = g_vec3Zero_0030BFC0[2];
}

// Copy-constructs g_sgObjectMatrix_00367DA0 from g_mat4Identity_0030BF80 (Mat4 copy constructor); no destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A403) void DynamicInit_sgObjectMatrix_00367DA0() {
    Mat4_CopyCtor_0011012B(&g_sgObjectMatrix_00367DA0, &g_mat4Identity_0030BF80);
}

// The atexit destructor of the std::string g_string_002E2750 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B9B4) void DynamicDtor_string_002E2750() {
    g_string_002E2750.~DkString();
}

// Registers the destructor of g_string_002E2750 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A413) void DynamicInit_string_002E2750() {
    atexit(DynamicDtor_string_002E2750);
}

// 0x804 particle vertices of 0x18 bytes (position 0, colour 0xFFFFFFFF, uv 0).
// PON_TEST: ret=void seeds=8 poke=0x00368DA0:int poke=0x00368DA4:int poke=0x00368DA8:int poke=0x00368DAC:int poke=0x00368DB0:int poke=0x00368DB4:int poke=0x00374DE8:int poke=0x00374DEC:int poke=0x00374DF0:int poke=0x00374DF4:int poke=0x00374DF8:int poke=0x00374DFC:int
PON_FUNC(0x0021A41F) void DynamicInit_sgParticleVertices_00368DA0() {
    for (s32 i = 0; i < 2052; i++) {
        ParticleVertexInit& v = g_sgParticleVertices_00368DA0[i];
        v.m_colour = 0xFFFFFFFF;   // MSVC: or -1
        v.m_x = 0.0f;
        v.m_y = 0.0f;
        v.m_z = 0.0f;
        v.m_u = 0.0f;
        v.m_v = 0.0f;
    }
}

// The atexit destructor of the std::string g_string_002E276C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B9C3) void DynamicDtor_string_002E276C() {
    g_string_002E276C.~DkString();
}

// Registers the destructor of g_string_002E276C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A44F) void DynamicInit_string_002E276C() {
    atexit(DynamicDtor_string_002E276C);
}

// The atexit destructor of the std::string g_string_002E2788 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B9D2) void DynamicDtor_string_002E2788() {
    g_string_002E2788.~DkString();
}

// Registers the destructor of g_string_002E2788 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A45B) void DynamicInit_string_002E2788() {
    atexit(DynamicDtor_string_002E2788);
}

// The atexit destructor of the std::string g_string_002E27A4 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B9E1) void DynamicDtor_string_002E27A4() {
    g_string_002E27A4.~DkString();
}

// Registers the destructor of g_string_002E27A4 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A467) void DynamicInit_string_002E27A4() {
    atexit(DynamicDtor_string_002E27A4);
}

// A clock (name descriptive): the time stamp counter at start-up, nothing elapsed, not paused.
// PON_TEST: ret=void seeds=8 poke=0x00374E50:int poke=0x00374E60:int poke=0x00374E64:int
PON_FUNC(0x0021A473) void DynamicInit_sgClock_00374E50() {
    g_sgClock_00374E50.m_start = XB_ReadTimeStamp_00155A94();
    g_sgClock_00374E50.m_elapsed = 0;
    g_sgClock_00374E50.m_paused = 0;
}

// The atexit destructor of the std::string g_string_002E27C0 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B9F0) void DynamicDtor_string_002E27C0() {
    g_string_002E27C0.~DkString();
}

// Registers the destructor of g_string_002E27C0 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A495) void DynamicInit_string_002E27C0() {
    atexit(DynamicDtor_string_002E27C0);
}

// The atexit destructor of the std::string g_string_002E27E8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021B9FF) void DynamicDtor_string_002E27E8() {
    g_string_002E27E8.~DkString();
}

// Registers the destructor of g_string_002E27E8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A4A1) void DynamicInit_string_002E27E8() {
    atexit(DynamicDtor_string_002E27E8);
}

// Copies g_sgSpecularC_00374E70 from another (non-constant) global.
// PON_TEST: ret=void seeds=8 poke=0x002E27DC:float
PON_FUNC(0x0021A4AD) void DynamicInit_sgSpecularC_00374E70() {
    g_sgSpecularC_00374E70 = g_sgSpecularDefaultC_002E27DC;
}

// Copies g_sgSpecularA_00374E78 from another (non-constant) global.
// PON_TEST: ret=void seeds=8 poke=0x002E27E0:float
PON_FUNC(0x0021A4BE) void DynamicInit_sgSpecularA_00374E78() {
    g_sgSpecularA_00374E78 = g_sgSpecularDefaultA_002E27E0;
}

// Copies g_sgSpecularB_00374E74 from another (non-constant) global.
// PON_TEST: ret=void seeds=8 poke=0x002E27E4:float
PON_FUNC(0x0021A4CF) void DynamicInit_sgSpecularB_00374E74() {
    g_sgSpecularB_00374E74 = g_sgSpecularDefaultB_002E27E4;
}

// The atexit destructor of the std::string g_string_002E285C (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BA0E) void DynamicDtor_string_002E285C() {
    g_string_002E285C.~DkString();
}

// Registers the destructor of g_string_002E285C (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A4E0) void DynamicInit_string_002E285C() {
    atexit(DynamicDtor_string_002E285C);
}

// The atexit destructor of the std::string g_string_002E28AC (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BA1D) void DynamicDtor_string_002E28AC() {
    g_string_002E28AC.~DkString();
}

// Registers the destructor of g_string_002E28AC (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A4EC) void DynamicInit_string_002E28AC() {
    atexit(DynamicDtor_string_002E28AC);
}

// The atexit destructor of the std::string g_string_002E28E8 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BA2C) void DynamicDtor_string_002E28E8() {
    g_string_002E28E8.~DkString();
}

// Registers the destructor of g_string_002E28E8 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A4F8) void DynamicInit_string_002E28E8() {
    atexit(DynamicDtor_string_002E28E8);
}

// The atexit destructor of the std::string g_string_002E2928 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BA3B) void DynamicDtor_string_002E2928() {
    g_string_002E2928.~DkString();
}

// Registers the destructor of g_string_002E2928 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A504) void DynamicInit_string_002E2928() {
    atexit(DynamicDtor_string_002E2928);
}

// The atexit destructor of the std::string g_string_002E2948 (~basic_string: _Tidy(true, 0)).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BA4A) void DynamicDtor_string_002E2948() {
    g_string_002E2948.~DkString();
}

// Registers the destructor of g_string_002E2948 (initialised statically: an empty std::string, capacity 15).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A510) void DynamicInit_string_002E2948() {
    atexit(DynamicDtor_string_002E2948);
}

// The 1024 skinned-object records (SG_Material.cpp, 0xC bytes): all three fields 0.
// PON_TEST: ret=void seeds=8 poke=0x00374EB0:int poke=0x00374EB4:int poke=0x00374EB8:int poke=0x00377EA4:int poke=0x00377EA8:int poke=0x00377EAC:int
PON_FUNC(0x0021A51C) void DynamicInit_sgSkinnedObjects_00374EB0() {
    for (s32 i = 0; i < 1024; i++)
        for (s32 j = 0; j < 3; j++)
            g_sgSkinnedObjects_00374EB0[i].m_value[j] = 0;
}
