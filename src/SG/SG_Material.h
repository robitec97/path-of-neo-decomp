// SG_Material.h - scene-graph materials (Z:\M3\Code\SG\SG_Material.cpp,
// 0x0017841E-0x0017A783): sgMaterial_SX3LayerMaterial and its four kinds
// (Background, Louie, Particle, Skeleton). A material wraps one SX3Material and
// sets the graphics device up for it in each render pass (slot 1) or files an
// object into the display's render lists (slot 2).
//
// Class names and the hierarchy are RTTI; method and field names are
// descriptive hypotheses from what the code does (see
// docs/findings/SG_Material.md). Classes of other files are declared here only
// as far as this file uses them.
#pragma once
#include <pon/pon.h>

class sgTexture;   // SG_Texture.cpp (RTTI); only passed around here

// ---- SX3Material (Matrix\Shared\Rendering\SX3Material.cpp) ----------------------------
// One texture layer (pointer array at SX3Material+0xC0).
struct SX3MaterialLayer {
    u8 m_00[0x20];
    u32 flags;                 // 0x20: 0x40, 0x80, 0x100, 0x400, 0x1000 are tested here
    u8 m_24[0x40 - 0x24];
    u32 mode;                  // 0x40: bits 1/2 blend, 0x10 offset, 0x40 flip, 0x80 mirror (hypotheses)
    u8 m_44[0x5C - 0x44];
    sgTexture* texture;        // 0x5C: set as the stage texture
    s32 m_60;                  // 0x60: + g_sgLodBias -> texture stage state 6 (float)
    f32 alpha;                 // 0x64
};
PON_OFFSET(SX3MaterialLayer, texture, 0x5C);

// A 0x14-byte property at SX3Material+0xD0: a type and four floats.
// Type 0x21: an RGB triple for the colour of SX3LayerMaterial_SetColour;
// 0x22 and 0x24 are tested by the background/skeleton materials.
struct SX3MaterialProp {
    int GetType_000A889C();                  // returns +0
    x87 GetValue_000A889F(int i);            // returns the float at +4 + 4i (fld)
    s32 type;
    f32 value[4];
};
PON_SIZE(SX3MaterialProp, 0x14);

class SX3Material {
public:
    SX3MaterialLayer* GetLayer_000A896F(int i);       // layers[i]
    u8 HasLayerFlag_000A8AE7(u32 mask);               // some non-NULL layer has flags & mask
    SX3MaterialProp* GetProp_000A895E(int i);         // &props[i]
    sgTexture* GetLayerTexture_000A8B99(int i);       // layers[i]->texture

    u8 m_00[0x24];
    u32 flags;                 // 0x24: 0x40 own colour, 0x800 screen texture; layer 0's flags
    u8 m_28[0x30 - 0x28];
    u32 mode;                  // 0x30: low 3 bits are layer 0's mode bits
    u8 m_34[0x3C - 0x34];
    f32 colour[3];             // 0x3C
    u8 m_48[0x4C - 0x48];
    f32 alpha;                 // 0x4C: layer 0's alpha
    u8 m_50[0x54 - 0x50];
    s32 layerCount;            // 0x54
    u8 m_58[0xC0 - 0x58];
    SX3MaterialLayer* layers[4];   // 0xC0
    SX3MaterialProp props[1];      // 0xD0
};
PON_OFFSET(SX3Material, flags, 0x24);
PON_OFFSET(SX3Material, mode, 0x30);
PON_OFFSET(SX3Material, alpha, 0x4C);
PON_OFFSET(SX3Material, layerCount, 0x54);
PON_OFFSET(SX3Material, props, 0xD0);

// ---- materials ------------------------------------------------------------------------
// suSharedObject (SU, RTTI): vftable 0x002AD9A0 (one slot); its destructor
// 0x00162D05 only stores that vftable.
class suSharedObject {
public:
    suSharedObject() : m_04(0) {}
    virtual ~suSharedObject();
    u32 m_04;                  // 0x04: cleared by the constructor (hypothesis: a reference count)
};

// sgMaterial (RTTI base, no vftable of its own in the image): slots 1 and 2
// are empty in the base (folded code 0x0016F111 `ret 8`, 0x0016F108 `ret 0xC`).
class sgMaterial : public suSharedObject {
public:
    // Slot 1: sets the device up for `object` (or an index) in the current render pass.
    virtual void Apply(void* object, int pass);
    // Slot 2: files an entry (key, value, object) into the display's render lists.
    virtual void AddToRenderLists(u32 key, u32 value, void* object);
};

class sgMaterial_SX3LayerMaterial : public sgMaterial {   // vftable 0x002AFA34
public:
    sgMaterial_SX3LayerMaterial(SX3Material* material);   // 0x00178708
    __forceinline ~sgMaterial_SX3LayerMaterial() {}        // implicit in the original
    virtual int CountOpaqueLayers();                       // slot 3: 0x0017898A

    SX3Material* m_material;   // 0x08

    void AddToRenderList(int list, u32 key, u32 value, void* object);   // 0x001786B3
    void MarkPassDone();                                   // 0x001786D9 (`this` unused)
    sgTexture* GetTexture400();                            // 0x0017871E
    sgTexture* GetBaseTexture();                           // 0x0017874B
    sgTexture* GetTexture100();                            // 0x0017877A
    u8 HasLayerFlags100And400();                           // 0x001789C4
    u8 HasLayerFlag100();                                  // 0x001789F1
    u8 HasLayerFlag40();                                   // 0x001789FF
    u8 HasLayerFlag100Combined();                           // 0x00178AC9: flag 0x100, or 0x100 and 0x400
};
PON_SIZE(sgMaterial_SX3LayerMaterial, 0x0C);

class sgMaterial_Background : public sgMaterial_SX3LayerMaterial {   // vftable 0x002AFA74
public:
    sgMaterial_Background(SX3Material* material);          // 0x00179323
    ~sgMaterial_Background();                              // 0x00179539 (shared by the four kinds)
    virtual void Apply(void* object, int pass);            // 0x001791C4
    virtual void AddToRenderLists(u32 key, u32 value, void* object);   // 0x00179309
    virtual int CountOpaqueLayers();                       // 0x001792DE
    virtual void AddToRenderListsFaded(u32 key, u32 value, void* object, float fade);   // slot 4: 0x0017933B

    void ApplyLit(void* object, int pass);                 // 0x00178AE9
    void ApplyColourPass();                                // 0x00178D0C
    void ApplyPass11();                                    // 0x00178E34
    void ApplyDepth(int layer);                            // 0x00178E4B
    void ApplyFaded();                                     // 0x00178EAC
    void ApplyMotion(void* object);                        // 0x00178FD3
    void ApplyNormalMap();                                 // 0x00178FFD
    void ApplyShadow();                                    // 0x00179112
};

class sgMaterial_Louie : public sgMaterial_SX3LayerMaterial {   // vftable 0x002AFA8C
public:
    sgMaterial_Louie(SX3Material* material);              // 0x00179521
    ~sgMaterial_Louie();                                   // folded into 0x00179539
    virtual void Apply(void* object, int pass);            // 0x001794C8
    virtual void AddToRenderLists(u32 key, u32 value, void* object);   // 0x001794B2
};

class sgMaterial_Particle : public sgMaterial_SX3LayerMaterial {   // vftable 0x002AFAA0
public:
    sgMaterial_Particle(SX3Material* material);           // 0x0017962B
    ~sgMaterial_Particle();                                // folded into 0x00179539
    virtual void ApplyParticle(int layer);                 // slot 4: 0x001795FF

    void ApplyPass15(void* object, int layer);             // 0x0017953E
    void ApplyNormal(void* object, int layer);             // 0x00179599
};

// The skeleton material's object is an index into g_sgSkinnedObjects, except in
// passes 5 and 6, where it is passed on as a pointer.
class sgMaterial_Skeleton : public sgMaterial_SX3LayerMaterial {   // vftable 0x002AFAC4
public:
    sgMaterial_Skeleton(SX3Material* material);           // 0x001799F3
    ~sgMaterial_Skeleton();                                // folded into 0x00179539
    virtual void Apply(void* object, int pass);            // 0x0017A56D (object: an index)
    virtual void AddToRenderLists(u32 key, u32 value, void* object);   // 0x0017A0F9

    u8 IsGhosted();                                        // 0x00179A27 (`this` unused)
    void ApplyPass5(void* object);                         // 0x00179643 (object: a pointer in passes 5/6)
    void ApplyColourPass(void* object);                    // 0x001796D9
    void ApplyGhosted(int unused);                         // 0x00179A73
    void ApplyCodevision(int index);                       // 0x00179B7B
    void ApplyDOF();                                       // 0x00179C27
    void ApplyDepth(int layer);                            // 0x00179C5C
    void ApplyPass3();                                     // 0x00179CDA
    void ApplyNormalMap();                                 // 0x00179D65
    void ApplyPossession();                                // 0x00179F24
    void ApplyShadow();                                    // 0x00179F9D
    void ApplyLit(int index, u8 lit, const f32* colour);   // 0x0017A2BD
    void ApplyPass15(int index);                           // 0x0017A469
};

// Creates the material of kind 0 skeleton, 1 background, 2 particle, 3 Louie (else NULL).
sgMaterial_SX3LayerMaterial* sgMaterial_Create(int kind, SX3Material* material);   // 0x001787A7

// ---- globals of this file used by other files ------------------------------------------------
// Texture coordinate offset and scale for the shaders (0x0017346F, 0x00174447 read them).
extern f32 g_sgMaterialTexOffset;      // 0x00374E68
extern f32 g_sgMaterialTexScale;       // 0x00374E6C
// Set to 1 and back to 0 by 0x0015ED75 around part of its drawing; skeleton pass 0 then uses ApplyPossession.
extern u8 g_sgMaterialPossessionPass;  // 0x00374E9C
// The actor being drawn by the skeleton material (shaders read it: 0x001766F6, 0x001770B1, 0x00177525).
struct sgMaterialActor;
extern sgMaterialActor* g_sgMaterialActor;   // 0x00374EA0
// Cleared by ApplyColourPass of the skeleton material, set by the background's (also read by 0x00159734).
extern u8 g_sgMaterialColourPassFirst;  // 0x002E2944

// The skinned objects of the frame: AddSkinnedObject (0x001797B4, called from
// 0x0015ED75 and 0x0016E8F4) appends one and returns its index (the skeleton
// material's object); ResetSkinnedObjects (0x001797A2, from 0x00159438) clears them.
struct sgSkinnedObject {
    u32 m_00;
    sgMaterialActor* actor;    // 0x04
    u32 m_08;
};
PON_SIZE(sgSkinnedObject, 0x0C);
void sgMaterial_ResetSkinnedObjects();                           // 0x001797A2
int sgMaterial_AddSkinnedObject(const sgSkinnedObject* object);  // 0x001797B4

// The actor's fade (0..1) for the ghosted skeleton pass; also called by 0x00177525.
x87 sgMaterial_GetActorFade(const sgMaterialActor* actor);       // 0x001799B1
