// SU_DataSet_Registration.h - the registered data set types and their
// creators (z:\m3\code\su\SU_DataSet_Registration.h, the __FILE__ of the
// creators' allocations). Included by SU_DataSet.cpp only.
//
// Observed: 70 creator functions (0x001148B5-0x00115C76) all do
// `new (__FILE__, line) T` for one shader class T and return it; the line
// numbers are 23..115, one per type with a few gaps, in the same order as the
// 70 dynamic initialisers (0x002192AA...) that construct the static
// suDataSetRegistration objects with ("T", creator). So the original header is
// a list with one registration per line (most likely a macro expanding to the
// creator and the static registration; its name is unknown), and every
// creator's `new` carries the line of its entry. The names registered are the
// class names (RTTI).
//
// Reconstruction: the creator is written once (suDataSetNew<T, line>) and
// each instance is an explicit specialization of suDataSetCreate<T> with its
// original address, in SU_DataSet.cpp (link order), followed there by the 70
// registration objects (line order).
//
// The two creator shapes are the same source: when T's constructor is
// out of line (SG code, or the two constructors kept in this file) the creator
// calls it (59 bytes); when it is inline (an empty constructor of a class
// derived from another shader) MSVC inlined it, so the creator calls the
// nearest out-of-line base constructor and stores T's vftable (71 bytes).
//
// The shader classes belong to SG (their code is at 0x00171943-0x00177A22).
// Only what the creators need is declared here: base class, size and
// constructor; slot 2 is declared where a class overrides it (vftables of
// this file's .rdata, 0x0029FEF0-0x002A0270). Field names are unknown.
#pragma once
#include <pon/pon.h>

#include "SU/SU_DataSet.h"

// Tracked allocation (SXAlloc.cpp, 0x00046D5B). MSVC 7.1 null-checks the result
// of every new-expression; `throw()` makes clang do the same.
void* operator new(unsigned int size, const char* file, int line) throw();

#define SU_DATASET_REGISTRATION_FILE "z:\\m3\\code\\su\\SU_DataSet_Registration.h"

// The creator of data set type T (one instance per registered type).
template <class T> suDataSet* suDataSetCreate();

// Its body: `new T` at the line of T's entry in the original header.
template <class T, int LINE> __forceinline suDataSet* suDataSetNew() {
    return new (SU_DATASET_REGISTRATION_FILE, LINE) T;
}

// The static registration of T (a 4-byte suDataSetRegistration in this file's BSS).
#define SU_DATASET_REGISTRATION(addr, T) \
    PON_DATA(addr) suDataSetRegistration g_##T##_registration(#T, suDataSetCreate<T>);

// ---- shader base classes (SG) -----------------------------------------------------
class sgShader : public suDataSet {
public:
    sgShader();                  // 0x00171943 (SG): m_08 = 0xFFFFB000, m_0C = 0
    // Implicit in the original. Every shader's destructor has the same code
    // (only suDataSet's vftable store), kept once at 0x001149DC; it is defined in
    // SU_DataSet.cpp. Declared out of line so that the deleting destructors call
    // it as the original's do (0x00115719).
    virtual ~sgShader();
    virtual void vf01();         // slot 1: 0x00023ECD (empty)
    virtual void vf02() = 0;     // slot 2

    u32 m_08;                    // 0x08
    u32 m_0C;                    // 0x0C
};
PON_SIZE(sgShader, 0x10);

class sgShader_Skeleton : public sgShader {
public:
    sgShader_Skeleton();         // 0x001766FC (SG)
    // Non-virtual helpers of the skinned shaders (SG\Shaders\SG_Shader_Skeleton.cpp).
    void Setup(u32 shaderId);              // 0x001770B1: bones, vertex shader, common constants
    void SetupLighting();                  // 0x0017692E: light constants
    void SetBoneConstants(int unused);     // 0x001767A6
    u8 m_unknown10[0x0C];
};
PON_SIZE(sgShader_Skeleton, 0x1C);

class sgShader_Background : public sgShader {
public:
    sgShader_Background();       // 0x00173606 (SG)
    virtual void vf02();
    u8 m_unknown10[0x10];
};
PON_SIZE(sgShader_Background, 0x20);

// ---- registered shaders (base, constructor, size) -------------------------------------
class sgShader_Lit : public sgShader { public: sgShader_Lit(); virtual void vf02(); };  // ctor 0x00174321, 0x10 bytes
class sgShader_Unlit : public sgShader { public: sgShader_Unlit(); virtual void vf02(); };  // ctor 0x00174333, 0x10 bytes
class sgShader_Screen : public sgShader { public: sgShader_Screen(); virtual void vf02(); };  // ctor 0x00176289, 0x10 bytes
class sgShader_Screen4x : public sgShader_Screen { public: sgShader_Screen4x() {} };  // inline ctor, 0x10 bytes
class sgShader_DepthMap : public sgShader_Screen { public: sgShader_DepthMap() {} virtual void vf02(); };  // inline ctor, 0x10 bytes
class sgShader_Screen_DOF : public sgShader_Screen { public: sgShader_Screen_DOF() {} virtual void vf02(); };  // inline ctor, 0x10 bytes
class sgShader_Screen_NormalMap_Pass2 : public sgShader_Screen { public: sgShader_Screen_NormalMap_Pass2() {} virtual void vf02(); };  // inline ctor, 0x10 bytes
class sgShader_NeovisionScreenCopy : public sgShader_Screen { public: sgShader_NeovisionScreenCopy(); };  // ctor 0x00176325, 0x10 bytes
class sgShader_ScreenColorConvert : public sgShader_Screen { public: sgShader_ScreenColorConvert() {} virtual void vf02(); };  // inline ctor, 0x10 bytes
class sgShader_ScreenColorSaturation : public sgShader_Screen { public: sgShader_ScreenColorSaturation() {} virtual void vf02(); };  // inline ctor, 0x10 bytes
class sgShader_Filter : public sgShader_Screen { public: sgShader_Filter() {} virtual void vf02(); };  // inline ctor, 0x10 bytes
class sgShader_TechnicolorScreenCopy : public sgShader_Screen { public: sgShader_TechnicolorScreenCopy(); virtual void vf02(); };  // ctor 0x00176468, 0x10 bytes
class sgShader_Screen_SXColorControl : public sgShader_Screen { public: sgShader_Screen_SXColorControl() {} virtual void vf02(); };  // inline ctor, 0x10 bytes
class sgShader_Screen_PossessionTextureBlender : public sgShader_Screen { public: sgShader_Screen_PossessionTextureBlender() {} virtual void vf02(); };  // inline ctor, 0x10 bytes
class sgShader_1BoneLit : public sgShader_Skeleton { public: sgShader_1BoneLit() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2BoneLit : public sgShader_1BoneLit { public: sgShader_2BoneLit() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_4BoneLit : public sgShader_1BoneLit { public: sgShader_4BoneLit() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_1BoneLitMapped : public sgShader_Skeleton { public: sgShader_1BoneLitMapped() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2BoneLitMapped : public sgShader_1BoneLitMapped { public: sgShader_2BoneLitMapped() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_4BoneLitMapped : public sgShader_1BoneLitMapped { public: sgShader_4BoneLitMapped() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_1BoneUnlit : public sgShader_Skeleton { public: sgShader_1BoneUnlit() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2BoneUnlit : public sgShader_1BoneUnlit { public: sgShader_2BoneUnlit() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_4BoneUnlit : public sgShader_1BoneUnlit { public: sgShader_4BoneUnlit() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_1Bone_DOF : public sgShader_Skeleton { public: sgShader_1Bone_DOF(); virtual void vf02(); u32 m_1C; };  // ctor 0x00114DA1 (this file), 0x20 bytes
class sgShader_2Bone_DOF : public sgShader_1Bone_DOF { public: sgShader_2Bone_DOF() {} };  // inline ctor, 0x20 bytes
class sgShader_4Bone_DOF : public sgShader_1Bone_DOF { public: sgShader_4Bone_DOF() {} };  // inline ctor, 0x20 bytes
class sgShader_SkeletonFast_Codevision : public sgShader_Skeleton { public: sgShader_SkeletonFast_Codevision() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_1Bone_Ghosted : public sgShader_Skeleton { public: sgShader_1Bone_Ghosted() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2Bone_Ghosted : public sgShader_1Bone_Ghosted { public: sgShader_2Bone_Ghosted() {} };  // inline ctor, 0x1C bytes
class sgShader_4Bone_Ghosted : public sgShader_1Bone_Ghosted { public: sgShader_4Bone_Ghosted() {} };  // inline ctor, 0x1C bytes
class sgShader_1Bone_Possession : public sgShader_Skeleton { public: sgShader_1Bone_Possession() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2Bone_Possession : public sgShader_1Bone_Possession { public: sgShader_2Bone_Possession() {} };  // inline ctor, 0x1C bytes
class sgShader_4Bone_Possession : public sgShader_1Bone_Possession { public: sgShader_4Bone_Possession() {} };  // inline ctor, 0x1C bytes
class sgShader_1Bone_DepthOnly : public sgShader_Skeleton { public: sgShader_1Bone_DepthOnly() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2Bone_DepthOnly : public sgShader_1Bone_DOF { public: sgShader_2Bone_DepthOnly() {} virtual void vf02(); };  // inline ctor, 0x20 bytes
class sgShader_4Bone_DepthOnly : public sgShader_1Bone_DepthOnly { public: sgShader_4Bone_DepthOnly() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_1Bone_NM_Pass0 : public sgShader_Skeleton { public: sgShader_1Bone_NM_Pass0() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2Bone_NM_Pass0 : public sgShader_1Bone_NM_Pass0 { public: sgShader_2Bone_NM_Pass0() {} };  // inline ctor, 0x1C bytes
class sgShader_4Bone_NM_Pass0 : public sgShader_1Bone_NM_Pass0 { public: sgShader_4Bone_NM_Pass0() {} };  // inline ctor, 0x1C bytes
class sgShader_1Bone_NM_Pass1 : public sgShader_Skeleton { public: sgShader_1Bone_NM_Pass1() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2Bone_NM_Pass1 : public sgShader_1Bone_NM_Pass1 { public: sgShader_2Bone_NM_Pass1() {} };  // inline ctor, 0x1C bytes
class sgShader_4Bone_NM_Pass1 : public sgShader_1Bone_NM_Pass1 { public: sgShader_4Bone_NM_Pass1() {} };  // inline ctor, 0x1C bytes
class sgShader_1Bone_NM_Pass2 : public sgShader_Skeleton { public: sgShader_1Bone_NM_Pass2() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2Bone_NM_Pass2 : public sgShader_1Bone_NM_Pass2 { public: sgShader_2Bone_NM_Pass2() {} };  // inline ctor, 0x1C bytes
class sgShader_4Bone_NM_Pass2 : public sgShader_1Bone_NM_Pass2 { public: sgShader_4Bone_NM_Pass2() {} };  // inline ctor, 0x1C bytes
class sgShader_1Bone_ShadowReceiver : public sgShader_Skeleton { public: sgShader_1Bone_ShadowReceiver(); virtual void vf02(); u32 m_1C, m_20, m_24, m_28, m_2C, m_30; };  // ctor 0x0011488F (this file), 0x34 bytes
class sgShader_2Bone_ShadowReceiver : public sgShader_1Bone_ShadowReceiver { public: sgShader_2Bone_ShadowReceiver() {} };  // inline ctor, 0x34 bytes
class sgShader_4Bone_ShadowReceiver : public sgShader_1Bone_ShadowReceiver { public: sgShader_4Bone_ShadowReceiver() {} };  // inline ctor, 0x34 bytes
class sgShader_1BoneCodevision : public sgShader_Skeleton { public: sgShader_1BoneCodevision() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2BoneCodevision : public sgShader_1BoneCodevision { public: sgShader_2BoneCodevision() {} };  // inline ctor, 0x1C bytes
class sgShader_4BoneCodevision : public sgShader_1BoneCodevision { public: sgShader_4BoneCodevision() {} };  // inline ctor, 0x1C bytes
class sgShader_1BoneCel : public sgShader_Skeleton { public: sgShader_1BoneCel() {} virtual void vf02(); };  // inline ctor, 0x1C bytes
class sgShader_2BoneCel : public sgShader_1BoneCel { public: sgShader_2BoneCel() {} };  // inline ctor, 0x1C bytes
class sgShader_4BoneCel : public sgShader_1BoneCel { public: sgShader_4BoneCel() {} };  // inline ctor, 0x1C bytes
class sgShader_Background_Lit : public sgShader_Background { public: sgShader_Background_Lit(); virtual void vf02(); void SetupLighting(); };  // ctor 0x00173B72, 0x20 bytes; SetupLighting 0x00173618 (SG_Shader_Background.cpp)
class sgShader_Background_Unlit : public sgShader_Background { public: sgShader_Background_Unlit(); virtual void vf02(); };  // ctor 0x00173F02, 0x20 bytes
class sgShader_BackgroundCodeVision : public sgShader_Background { public: sgShader_BackgroundCodeVision(); virtual void vf02(); };  // ctor 0x00174048, 0x20 bytes
class sgShader_Background_DOF : public sgShader_Background { public: sgShader_Background_DOF() {} virtual void vf02(); u8 m_unknown20[0x4]; };  // inline ctor, 0x24 bytes
class sgShader_Background_DepthOnly : public sgShader_Background { public: sgShader_Background_DepthOnly() {} };  // inline ctor, 0x20 bytes
class sgShader_Background_ShadowCaster : public sgShader_Background { public: sgShader_Background_ShadowCaster(); virtual void vf02(); };  // ctor 0x00173F14, 0x20 bytes
class sgShader_Background_ShadowReceiver : public sgShader_Background { public: sgShader_Background_ShadowReceiver(); virtual void vf02(); u8 m_unknown20[0x18]; };  // ctor 0x00173F26, 0x38 bytes
class sgShader_Background_ProjectedVertex : public sgShader_Background { public: sgShader_Background_ProjectedVertex(); virtual void vf02(); };  // ctor 0x0017415B, 0x20 bytes
class sgShader_Background_NM_Pass0 : public sgShader_Background { public: sgShader_Background_NM_Pass0() {} virtual void vf02(); };  // inline ctor, 0x20 bytes
class sgShader_Background_NM_Pass1 : public sgShader_Background { public: sgShader_Background_NM_Pass1() {} virtual void vf02(); };  // inline ctor, 0x20 bytes
class sgShader_Background_NM_Specular : public sgShader_Background { public: sgShader_Background_NM_Specular() {} virtual void vf02(); };  // inline ctor, 0x20 bytes
class sgShader_MotionVector : public sgShader { public: sgShader_MotionVector(); virtual void vf02(); };  // ctor 0x00174415, 0x10 bytes
class sgShader_Particle : public sgShader { public: sgShader_Particle(); virtual void vf02(); u8 m_unknown10[0x10]; };  // ctor 0x00174427, 0x20 bytes
class sgShader_ParticleCodevision : public sgShader { public: sgShader_ParticleCodevision(); virtual void vf02(); };  // ctor 0x00174480, 0x10 bytes
class sgShader_ParticleVolume : public sgShader { public: sgShader_ParticleVolume(); virtual void vf02(); };  // ctor 0x001749FA, 0x10 bytes
class sgShader_Particle_BulletTrail : public sgShader { public: sgShader_Particle_BulletTrail(); virtual void vf02(); };  // ctor 0x00174770, 0x10 bytes

// Allocation sizes passed by the creators.
PON_SIZE(sgShader_Lit, 0x10);
PON_SIZE(sgShader_Unlit, 0x10);
PON_SIZE(sgShader_Screen, 0x10);
PON_SIZE(sgShader_Screen4x, 0x10);
PON_SIZE(sgShader_DepthMap, 0x10);
PON_SIZE(sgShader_Screen_DOF, 0x10);
PON_SIZE(sgShader_Screen_NormalMap_Pass2, 0x10);
PON_SIZE(sgShader_NeovisionScreenCopy, 0x10);
PON_SIZE(sgShader_ScreenColorConvert, 0x10);
PON_SIZE(sgShader_ScreenColorSaturation, 0x10);
PON_SIZE(sgShader_Filter, 0x10);
PON_SIZE(sgShader_TechnicolorScreenCopy, 0x10);
PON_SIZE(sgShader_Screen_SXColorControl, 0x10);
PON_SIZE(sgShader_Screen_PossessionTextureBlender, 0x10);
PON_SIZE(sgShader_1BoneLit, 0x1C);
PON_SIZE(sgShader_2BoneLit, 0x1C);
PON_SIZE(sgShader_4BoneLit, 0x1C);
PON_SIZE(sgShader_1BoneLitMapped, 0x1C);
PON_SIZE(sgShader_2BoneLitMapped, 0x1C);
PON_SIZE(sgShader_4BoneLitMapped, 0x1C);
PON_SIZE(sgShader_1BoneUnlit, 0x1C);
PON_SIZE(sgShader_2BoneUnlit, 0x1C);
PON_SIZE(sgShader_4BoneUnlit, 0x1C);
PON_SIZE(sgShader_1Bone_DOF, 0x20);
PON_SIZE(sgShader_2Bone_DOF, 0x20);
PON_SIZE(sgShader_4Bone_DOF, 0x20);
PON_SIZE(sgShader_SkeletonFast_Codevision, 0x1C);
PON_SIZE(sgShader_1Bone_Ghosted, 0x1C);
PON_SIZE(sgShader_2Bone_Ghosted, 0x1C);
PON_SIZE(sgShader_4Bone_Ghosted, 0x1C);
PON_SIZE(sgShader_1Bone_Possession, 0x1C);
PON_SIZE(sgShader_2Bone_Possession, 0x1C);
PON_SIZE(sgShader_4Bone_Possession, 0x1C);
PON_SIZE(sgShader_1Bone_DepthOnly, 0x1C);
PON_SIZE(sgShader_2Bone_DepthOnly, 0x20);
PON_SIZE(sgShader_4Bone_DepthOnly, 0x1C);
PON_SIZE(sgShader_1Bone_NM_Pass0, 0x1C);
PON_SIZE(sgShader_2Bone_NM_Pass0, 0x1C);
PON_SIZE(sgShader_4Bone_NM_Pass0, 0x1C);
PON_SIZE(sgShader_1Bone_NM_Pass1, 0x1C);
PON_SIZE(sgShader_2Bone_NM_Pass1, 0x1C);
PON_SIZE(sgShader_4Bone_NM_Pass1, 0x1C);
PON_SIZE(sgShader_1Bone_NM_Pass2, 0x1C);
PON_SIZE(sgShader_2Bone_NM_Pass2, 0x1C);
PON_SIZE(sgShader_4Bone_NM_Pass2, 0x1C);
PON_SIZE(sgShader_1Bone_ShadowReceiver, 0x34);
PON_SIZE(sgShader_2Bone_ShadowReceiver, 0x34);
PON_SIZE(sgShader_4Bone_ShadowReceiver, 0x34);
PON_SIZE(sgShader_1BoneCodevision, 0x1C);
PON_SIZE(sgShader_2BoneCodevision, 0x1C);
PON_SIZE(sgShader_4BoneCodevision, 0x1C);
PON_SIZE(sgShader_1BoneCel, 0x1C);
PON_SIZE(sgShader_2BoneCel, 0x1C);
PON_SIZE(sgShader_4BoneCel, 0x1C);
PON_SIZE(sgShader_Background_Lit, 0x20);
PON_SIZE(sgShader_Background_Unlit, 0x20);
PON_SIZE(sgShader_BackgroundCodeVision, 0x20);
PON_SIZE(sgShader_Background_DOF, 0x24);
PON_SIZE(sgShader_Background_DepthOnly, 0x20);
PON_SIZE(sgShader_Background_ShadowCaster, 0x20);
PON_SIZE(sgShader_Background_ShadowReceiver, 0x38);
PON_SIZE(sgShader_Background_ProjectedVertex, 0x20);
PON_SIZE(sgShader_Background_NM_Pass0, 0x20);
PON_SIZE(sgShader_Background_NM_Pass1, 0x20);
PON_SIZE(sgShader_Background_NM_Specular, 0x20);
PON_SIZE(sgShader_MotionVector, 0x10);
PON_SIZE(sgShader_Particle, 0x20);
PON_SIZE(sgShader_ParticleCodevision, 0x10);
PON_SIZE(sgShader_ParticleVolume, 0x10);
PON_SIZE(sgShader_Particle_BulletTrail, 0x10);
