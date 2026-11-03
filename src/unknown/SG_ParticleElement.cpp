// SG_ParticleElement.cpp - the SG side of the SoGlo particle engine,
// 0x0016616E-0x00168733: sgParticleElement (a render element per visible
// emitter), the immediate-mode particle batch, the particle quad drawers
// (camera-facing, oriented, streaks), the swoosh ribbons and goo decals, and the
// platform hooks of the particle engine ("sgUpdateParticles()").
//
// File name: a hypothesis (no __FILE__; the class is RTTI sgParticleElement and
// its messages name "sgParticleElement::GetMaterial()" and
// "sgSetParticleMaterial()"; the SG files link in ASCII order: after
// SG_NormalizationCubeMap.cpp, before SG_RenderElement.cpp). Bounds (see
// docs/findings/SG_ParticleElement.md): from the Vec4 scale helper 0x0016616E
// (after the cube map's deleting destructor) to 0x00168031; sgRenderElement's
// constructor follows at 0x00168734. .rdata 0x002ADCF8-0x002ADDCF (the marker
// text, the vftable 0x002ADD10, the two messages), .data 0x002E173C, .bss
// 0x0032C6C0-0x0032C713 and the element array / vertex batch
// 0x0032C708-0x0033E9D7. The functions are in link order.
#include <pon/pon.h>

#include "SG/SG_Display.h"
#include "SG/SG_GraphicsDevice.h"
#include "unknown/SG_RenderElement.h"
#include "SG/SG_RenderList.h"
#include "SG/Shaders/SG_ShaderUtility.h"
#include "SoGlo/ParticleEngine/ParticleEffect.h"
#include "SoGlo/particleMain.h"
#include "unknown/RimTrace.h"
#include "unknown/VectorMath.h"

// =====================================================================================
// Externals
// =====================================================================================
// A byte of the display (MG_Display.cpp's .bss): set = no particles are drawn.
extern u8 g_sgParticlesHidden_00312679;
PON_REF(0x00312679, &g_sgParticlesHidden_00312679);

// The particle shader program (SG_Shader_Particle.cpp).
extern u32 g_sgShader_Particle_id;

// The particle texture library (SX3MaterialLibrary, SX3Material.cpp): an entry's
// +0x50 is its sg material (an sgMaterial_Particle, SG_Material.cpp).
class sgParticleMaterial {
public:
    virtual void vf00();
    virtual void Apply(void* object, int pass);                        // 1
    virtual void AddToRenderLists(u32 key, u32 value, void* object);   // 2
    virtual int CountOpaqueLayers();                                   // 3
    virtual void ApplyParticle(int layer);                             // 4

    s32 m_refCount;                     // 0x04
    struct sgParticleSX3Material* m_material;   // 0x08: the SX3 material
};
struct sgParticleLibraryEntry {
    u8 m_00[0x50];
    sgParticleMaterial* m_50;           // 0x50
};
class sgParticleLibrary {
public:
    sgParticleLibraryEntry* GetMaterial_000A8DD9(s32 index, s32 a2);
};
PON_REF(0x000A8DD9, &sgParticleLibrary::GetMaterial_000A8DD9);
// SX3Material's property list (SX3Material.cpp).
struct sgParticleSX3MaterialProp {
    s32 GetType_000A889C();
};
PON_REF(0x000A889C, &sgParticleSX3MaterialProp::GetType_000A889C);
struct sgParticleSX3Material {
    sgParticleSX3MaterialProp* GetProp_000A895E(s32 index);
};
PON_REF(0x000A895E, &sgParticleSX3Material::GetProp_000A895E);

// The engine's texture count (ParticleEngine.cpp) and its texture library pointer.
extern s32 g_pfxNumTextures_0030F7EC;
PON_REF(0x0030F7EC, &g_pfxNumTextures_0030F7EC);
extern void* g_pfxTextures_0030F7E0;
PON_REF(0x0030F7E0, &g_pfxTextures_0030F7E0);

// The bullet trails of the display effects (DisplayEffects.cpp).
struct sgParticleTrails {
    void Reset_0015E246(void* textures);
    void Clear_0015E288();
};
PON_REF(0x0015E246, &sgParticleTrails::Reset_0015E246);
PON_REF(0x0015E288, &sgParticleTrails::Clear_0015E288);
extern sgParticleTrails* g_bulletTrails_00326F48;
PON_REF(0x00326F48, &g_bulletTrails_00326F48);
// A global of the platform layer cleared with the textures (XBRender.cpp's slot table).
extern s32 g_xbPlatform_002EF3A0;
PON_REF(0x002EF3A0, &g_xbPlatform_002EF3A0);

// ColourF::PackARGB (0x00117251): the colour as 0xAARRGGBB.
PON_REF(0x00117251, &ColourF::PackARGB);

// The viewport (SXCamera.cpp's SXViewport) and its transform of a point by the
// world-to-view matrix at +0x238.
extern u8* g_viewport_002EEC5C;
PON_REF(0x002EEC5C, &g_viewport_002EEC5C);
Vec3* __thiscall sgMat4_TransformPoint_00038AF6(const Mat4* m, Vec3* result, const Vec3* v);
PON_REF(0x00038AF6, &sgMat4_TransformPoint_00038AF6);

// =====================================================================================
// The classes and their data
// =====================================================================================
// A render element per visible emitter (RTTI sgParticleElement : sgRenderElement,
// vftable 0x002ADD10, 0xC bytes): the display files it into the particle list
// (0xD, and 0xF for distortion materials) with the emitter's view depth.
class sgParticleElement : public sgRenderElement {
public:
    sgParticleElement();                                 // 0x001665AE
    // 0: the deleting destructor 0x001665C4; the destructor is the jump 0x001661CE.
    ~sgParticleElement();
    virtual void Draw();                                 // 1: 0x0016664B
    virtual suSharedObject* GetMaterial();               // 2: 0x001665E0
    virtual void AddToRenderLists();                     // 4: 0x00167744

    PfxEmitter* m_emitter;   // 0x08
};
PON_SIZE(sgParticleElement, 0x0C);

// A vertex of the particle batch (0x18 bytes; drawn as quads, primitive 5).
struct sgParticleVertex {
    f32 x, y, z;             // 0x00
    u32 colour;              // 0x0C: 0xAARRGGBB
    f32 u, v;                // 0x10
};
PON_SIZE(sgParticleVertex, 0x18);

PON_DATA(0x002E173C) s32 g_sgParticleMaterial = -1;     // the material index set last (-1: none)
PON_DATA(0x0032C6C0) sgParticleLibrary* g_sgParticleTextures;   // the particle WAD's texture library
PON_DATA(0x0032C6C4) u8 g_sgParticleUVDefault;          // the UVs hold the default quad
PON_DATA(0x0032C6C8) s32 g_sgParticleUpdate;            // particleEngineUpdate's arguments (Init)
PON_DATA(0x0032C6CC) s32 g_sgParticleRender;
PON_DATA(0x0032C6D0) f32 g_sgParticleDt;
PON_DATA(0x0032C6D4) s32 g_sgParticleElementCount;      // elements filed this frame
PON_DATA(0x0032C6D8) u8 g_sgParticlesUpdating;          // set around particleEngineUpdate
PON_DATA(0x0032C6DC) s32 g_sgParticleBatchCount;        // vertices in the batch
PON_DATA(0x0032C6E0) s32 g_sgParticleQuadsDrawn;        // oriented quads, streaks, ribbons drawn
PON_DATA(0x0032C6E4) s32 g_sgParticleBillboardsDrawn;   // camera-facing quads drawn
PON_DATA(0x0032C6E8) f32 g_sgParticleUV[8];             // the four corners' (u, v)
// sgParticleElement[6004] (constructed at start-up by 0x00219FFF; the code uses 6000)
PON_DATA(0x0032C708) u32 g_sgParticleElements[6004 * 3];
// 104 vertices (initialised by 0x0021A026); a batch holds 100, the colour of a
// vertex past a full batch goes to slot 100.
PON_DATA(0x0033E078) sgParticleVertex g_sgParticleBatch[104];

// The definition's words at +0x1DA / +0x1DE (a texture sub-rectangle's size;
// ParticleEffect.h leaves them unnamed).
static inline s16 sgPfxDefS16(const PfxEmitterDef* def, u32 offset) {
    return *(const s16*)((const u8*)def + offset);
}

// =====================================================================================
// Functions
// =====================================================================================
// A Vec4 scaled (returned by value; used by 0x00168031 for colours).
struct sgParticleVec4 : public Vec4 {
    Vec4 Scaled(f32 s) const;
};
// PON_TEST: conv=thiscall args=ptr,float ret=ptr poke=0x4F000100:float poke=0x4F000104:float
// PON_TEST: poke=0x4F000108:float poke=0x4F00010C:float
PON_FUNC(0x0016616E) Vec4 sgParticleVec4::Scaled(f32 s) const {
    Vec4 r = *this;
    r.x *= s;
    r.y *= s;
    r.z *= s;
    r.w *= s;
    return r;
}

// The destructor (an empty body: no vftable store), a jump to ~sgRenderElement.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001661CE) sgParticleElement::~sgParticleElement() {}

// The engine's per-frame update with the arguments Init stored.
// PON_TEST: ret=void poke=0x0032C6C8:{0|1} poke=0x0032C6CC:{0|1} poke=0x0032C6D0:float
PON_FUNC(0x001661D3) void sgUpdateParticles() {
    sgGpu_Marker(0x50, "sgUpdateParticles()");
    g_sgParticlesUpdating = 1;
    particleEngineUpdate(g_sgParticleUpdate, g_sgParticleRender, g_sgParticleDt);
    g_sgParticleMaterial = -1;
    g_sgParticlesUpdating = 0;
}

// Draws the batch as quads (at least one) and empties it.
// PON_TEST: ret=void poke=0x0032C6DC:{0|3|4|100|-1} poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
PON_FUNC(0x00166215) void sgParticle_Flush() {
    if (g_sgParticleBatchCount > 3) {
        sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
        device->SetTexture(1, NULL);
        device->DrawPrimitiveUP(5, g_sgParticleBatch, g_sgParticleBatchCount, 0);
    }
    g_sgParticleBatchCount = 0;
}

// The texture coordinates of the next vertex (D3DDevice_SetVertexData2f's
// shape: the register, 9 = texture 0, is not read); a full batch is drawn first.
// PON_TEST: args=int,float,float ret=void poke=0x0032C6DC:{0|1|99|100}
PON_FUNC(0x00166255) void sgParticle_SetVertexData2f(s32 reg, f32 u, f32 v) {
    if (g_sgParticleBatchCount >= 100)
        sgParticle_Flush();
    g_sgParticleBatch[g_sgParticleBatchCount].u = u;
    g_sgParticleBatch[g_sgParticleBatchCount].v = v;
}

// The position of the next vertex (SetVertexData4f's shape: register 0 and w
// are not read); completes it.
// PON_TEST: args=int,float,float,float,float ret=void poke=0x0032C6DC:{0|1|99|100}
PON_FUNC(0x0016628C) void sgParticle_SetVertexData4f(s32 reg, f32 x, f32 y, f32 z, f32 w) {
    if (g_sgParticleBatchCount >= 100)
        sgParticle_Flush();
    g_sgParticleBatch[g_sgParticleBatchCount].x = x;
    g_sgParticleBatch[g_sgParticleBatchCount].y = y;
    g_sgParticleBatch[g_sgParticleBatchCount].z = z;
    g_sgParticleBatchCount++;
}

// Platform hook (0x002EF3A8): the particle WAD's textures (also for the bullet trails).
// PON_TEST: args=ptr ret=ptr poke=0x00326F48:0x41000000
PON_FUNC(0x001662DA) void* sgParticles_SetTextures(void* textures) {
    sgParticleTrails* trails = g_bulletTrails_00326F48;
    g_xbPlatform_002EF3A0 = 0;
    g_pfxTextures_0030F7E0 = textures;
    g_sgParticleTextures = (sgParticleLibrary*)textures;
    trails->Reset_0015E246(textures);
    return textures;
}

// Platform hook (0x002EF3A4): clears the bullet trails.
// PON_TEST: ret=int poke=0x00326F48:0x41000000
PON_FUNC(0x00166302) s32 sgParticles_Clear() {
    g_bulletTrails_00326F48->Clear_0015E288();
    return 0;
}

// Platform hook (0x002EF398): the arguments of the per-frame engine update.
// PON_TEST: args=int,int,float ret=int
PON_FUNC(0x00166310) s32 sgParticles_Init(s32 update, s32 render, f32 dt) {
    g_sgParticleMaterial = -1;
    g_sgParticleUpdate = update;
    g_sgParticleRender = render;
    g_sgParticleDt = dt;
    g_sgParticleQuadsDrawn = 0;
    g_sgParticleBillboardsDrawn = 0;
    g_sgParticleElementCount = 0;
    return 0;
}

// The texture coordinates of a particle's quad: a cell of a frame grid
// (frameMode > 1 cells per row) or the definition's sub-rectangle (+0x1DA,
// +0x1DE) for emitters with flag 0x2000, mirrored by flags128 0x40000 (u) and
// 0x80000 (v); else the full texture (set once). Attach-mode emitters
// (flags124 8) swap the v ends, and unless flags124 0x800 is set the v range
// is the part of the particle's life (m_71 frames) left.
// PON_FIXTURE uv: args=0x40000100 ret=void seeds=128 poke=0x40000100:0x41000000 poke=0x41000114:0x42000000
// PON_FIXTURE uv: poke=0x41000124:{0|0x2000|8|0x2008|0x808|0x2808} poke=0x41000128:{0|0x40000|0x80000|0xC0000}
// PON_FIXTURE uv: poke=0x420001E2:{0|1|2|4|5} poke=0x420001DA:{0|3|0x7FFF} poke=0x420001DE:{0|2|-1}
// PON_FIXTURE uv: poke=0x40000168:{0|0x40000000|0x41300000|0x3F000000} poke=0x40000171:{0|7|255}
// PON_FIXTURE uv: poke=0x40000164:float poke=0x0032C6C4:{0|1}
// PON_TEST: use=uv
PON_FUNC(0x00166349) void sgParticle_SetUVs(PfxParticle* p) {
    PfxEmitter* e = p->owner;
    if (e->flags124 & 0x2000) {
        PfxEmitterDef* def = e->def;
        f32 u0, u1, v0, v1;
        if (def->frameMode > 1) {
            s32 n = def->frameMode;
            s32 f = (s32)(p->frame + 0.5f);
            s32 row = f / n;
            f32 fn = (f32)n;
            f32 cell = 1.0f / fn;
            f32 r = (f32)row;
            u0 = (f32)f / fn - r;
            v0 = r * cell;
            v1 = v0 + cell;
            u1 = u0 + cell;
        } else {
            u1 = (f32)sgPfxDefS16(def, 0x1DA);
            v1 = (f32)sgPfxDefS16(def, 0x1DE);
            u0 = 0.0f;
            v0 = 0.0f;
        }
        if (e->flags128 & 0x40000) {
            g_sgParticleUV[0] = u1;
            g_sgParticleUV[6] = u1;
            g_sgParticleUV[2] = u0;
            g_sgParticleUV[4] = u0;
        } else {
            g_sgParticleUV[4] = u1;
            g_sgParticleUV[2] = u1;
            g_sgParticleUV[6] = u0;
            g_sgParticleUV[0] = u0;
        }
        if (p->owner->flags128 & 0x80000) {
            g_sgParticleUV[3] = v0;
            g_sgParticleUV[1] = v0;
            g_sgParticleUV[7] = v1;
            g_sgParticleUV[5] = v1;
        } else {
            g_sgParticleUV[5] = v0;
            g_sgParticleUV[7] = v0;
            g_sgParticleUV[1] = v1;
            g_sgParticleUV[3] = v1;
        }
        g_sgParticleUVDefault = 0;
    } else if (!g_sgParticleUVDefault) {
        g_sgParticleUV[0] = 0.0f;
        g_sgParticleUV[1] = 1.0f;
        g_sgParticleUV[2] = 1.0f;
        g_sgParticleUV[3] = 1.0f;
        g_sgParticleUV[4] = 1.0f;
        g_sgParticleUV[5] = 0.0f;
        g_sgParticleUV[6] = 0.0f;
        g_sgParticleUV[7] = 0.0f;
        g_sgParticleUVDefault = 1;
    }
    if (p->owner->flags124 & 8) {
        f32 t = g_sgParticleUV[5];
        g_sgParticleUV[5] = g_sgParticleUV[1];
        g_sgParticleUV[7] = g_sgParticleUV[1];
        g_sgParticleUV[1] = t;
        g_sgParticleUV[3] = t;
        PfxEmitter* owner = p->owner;
        g_sgParticleUVDefault = 0;
        if (!(owner->flags124 & 0x800)) {
            f32 a = (f32)p->m_71;
            f32 a1 = a + 1.0f;
            f32 inv = 1.0f / a1;
            f32 s0 = (a - p->life) * inv;
            f32 s1 = (a1 - p->life) * inv;
            if (!(owner->flags128 & 0x80000)) {
                g_sgParticleUV[1] = 1.0f - s1;
                g_sgParticleUV[3] = 1.0f - s1;
                g_sgParticleUV[5] = 1.0f - s0;
                g_sgParticleUV[7] = 1.0f - s0;
            } else {
                g_sgParticleUV[7] = s0;
                g_sgParticleUV[5] = s0;
                g_sgParticleUV[3] = s1;
                g_sgParticleUV[1] = s1;
            }
        }
    }
}

// The element of the emitter (in the static array; built by the start-up code).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001665AE) sgParticleElement::sgParticleElement() : m_emitter(NULL) {}

// 0x001665C4: the deleting destructor (compiler-generated).

// Slot 2: the material of the emitter's first particle's texture frame (frame 0
// for grid textures); an emitter without particles gets material 0 (and a trace).
// The library entry (stubbed) holds the material at +0x50.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000108:0x40000000 poke=0x4000016C:{0|0x41000000|0x41000000}
// PON_TEST: poke=0x41000000:0x42000000 poke=0x42000114:0x43000000 poke=0x430001E2:{0|1|2}
// PON_TEST: poke=0x41000068:{0|0x40000000|0x40400000|0x3F000000} poke=0x430001E8:{1|2|3}
// PON_TEST: poke=0x0032C6C0:0x44000000 stub=0x000A8DD9:0x45000000
PON_FUNC(0x001665E0) suSharedObject* sgParticleElement::GetMaterial() {
    PfxEmitter* e = m_emitter;
    PfxParticle* p = e->particles;
    s32 material = 0;
    if (p != NULL) {
        PfxParticle* first = e->particles;
        s32 f = (s32)(first->frame + 0.5f);
        if (first->owner->def->frameMode > 1)
            f = 0;
        material = p->owner->def->frames[f];
    } else
        RimTrace("sgParticleElement::GetMaterial() - Particle effect has no particles!?!?!\n");
    return (suSharedObject*)g_sgParticleTextures->GetMaterial_000A8DD9(material, 0)->m_50;
}

// Slot 1: the emitter's particles, then the rest of the batch.
// PON_TEST: conv=thiscall ret=void poke=0x4F000108:0x40000000
PON_FUNC(0x0016664B) void sgParticleElement::Draw() {
    m_emitter->Render();
    sgParticle_Flush();
}

// Applies the current particle material (g_sgParticleMaterial, which the
// callers set to `index`; the index is only checked against the WAD's
// texture count). The material is a real sgMaterial_Particle (slots stubbed).
// PON_TEST: args={0|3|9} ret=void poke=0x0030F7EC:{0|4|10} poke=0x0032C6C0:0x44000000
// PON_TEST: stub=0x000A8DD9:0x45000000 poke=0x45000050:0x46000000 poke=0x46000000:0x002AFAA0
PON_FUNC(0x00166658) void sgSetParticleMaterial(s32 index) {
    if (index >= g_pfxNumTextures_0030F7EC)
        RimTrace("sgSetParticleMaterial() - material index mismatch. Particle wad needs re-exporting.\n");
    sgParticleMaterial* material = g_sgParticleTextures->GetMaterial_000A8DD9(g_sgParticleMaterial, 0)->m_50;
    material->CountOpaqueLayers();
    material->ApplyParticle(0);
}

// The particle shader and the material of the particle's texture frame, set
// when either changed (the batch drawn first); the UVs.
// PON_FIXTURE sm: args=0x40000100 ret=void poke=0x40000100:0x41000000 poke=0x41000114:0x42000000
// PON_FIXTURE sm: poke=0x420001E2:{0|1|2} poke=0x40000168:{0|0x40000000|0x40400000|0x3F000000}
// PON_FIXTURE sm: poke=0x420001E8:{1|2|3} poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
// PON_FIXTURE sm: stub=0x0010CFA7:{0x5A2E210C|0x5A2E210C|7} poke=0x002E210C:0x5A2E210C poke=0x002E173C:{1|2|-1}
// PON_TEST: use=sm
PON_FUNC(0x00166698) void sgParticle_SetMaterial(PfxParticle* p) {
    sgParticle_SetUVs(p);
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    u32 shader = device->GetShader();
    PfxEmitterDef* def = p->owner->def;
    s32 f = (s32)(p->frame + 0.5f);
    if (def->frameMode > 1)
        f = 0;
    s32 material = def->frames[f];
    if (shader != g_sgShader_Particle_id || g_sgParticleMaterial != material) {
        device->SetShader(g_sgShader_Particle_id, 0);
        sgParticle_Flush();
        g_sgParticleMaterial = material;
        sgSetParticleMaterial(material);
    }
}

// The batch vertex helpers as the drawers use them: the colour is stored into
// the next vertex first (before a possible flush, as coded), then the texture
// coordinates and the position.
static inline void sgParticle_Emit(u32 colour, f32 u, f32 v, f32 x, f32 y, f32 z) {
    g_sgParticleBatch[g_sgParticleBatchCount].colour = colour;
    sgParticle_SetVertexData2f(9, u, v);
    sgParticle_SetVertexData4f(0, x, y, z, 1.0f);
}

// A camera-facing quad: the corners (size m_44 x m_50) spun about the view
// axis, into world space by the inverse view (sgShaderUtility), around the
// particle; v flipped (1 - v).
// The view matrix is the real one (InvTransform executed).
// PON_FIXTURE bb: args=0x40000100 ret=void seeds=128 poke=0x00312679:{0|0|0|1} stub=0x00166698:0
// PON_FIXTURE bb: poke=0x40000104:float poke=0x40000108:float poke=0x4000010C:float poke=0x40000144:float
// PON_FIXTURE bb: poke=0x40000150:float poke=0x40000174:{0|0|5} poke=0x40000178:float poke=0x4000017C:float
// PON_FIXTURE bb: poke=0x00367894:0x41000000 execute=0x0002DFFA poke=0x4100005C:float poke=0x41000060:float
// PON_FIXTURE bb: poke=0x41000064:float poke=0x4100006C:float poke=0x41000070:float poke=0x41000074:float
// PON_FIXTURE bb: poke=0x4100007C:float poke=0x41000080:float poke=0x41000084:float
// PON_FIXTURE bb: poke=0x0032C6DC:{0|0|98|100} stub=0x00117251:{0xFF102030|0x80FFFFFF}
// PON_FIXTURE bb: poke=0x0032C6E8:float poke=0x0032C6EC:float poke=0x0032C6F0:float poke=0x0032C6F4:float
// PON_FIXTURE bb: poke=0x0032C6F8:float poke=0x0032C6FC:float poke=0x0032C700:float poke=0x0032C704:float
// PON_TEST: use=bb
PON_FUNC(0x00166716) void sgParticle_DrawBillboard(PfxParticle* p) {
    if (g_sgParticlesHidden_00312679)
        return;
    sgParticle_SetMaterial(p);
    Vec3 pos;
    pos.x = p->pos[0];
    pos.y = p->pos[1];
    pos.z = p->pos[2];
    f32 hx = p->m_44 * 0.5f;
    f32 hy = p->m_50 * 0.5f;
    Vec3 c[4];
    c[0].x = 0.0f - hx;
    c[0].y = 0.0f - hy;
    c[0].z = 0.0f;
    c[1].x = hx;
    c[1].y = 0.0f - hy;
    c[1].z = 0.0f;
    c[2].x = hx;
    c[2].y = hy;
    c[2].z = 0.0f;
    c[3].x = 0.0f - hx;
    c[3].y = hy;
    c[3].z = 0.0f;
    if (p->spin != 0) {
        for (int i = 0; i < 4; i++) {
            f32 x = c[i].x;
            f32 y = c[i].y;
            c[i].x = p->spinCos * x - p->spinSin * y;
            c[i].y = p->spinSin * x + p->spinCos * y;
        }
    }
    const Mat4* view = &sgShaderUtility::s_instance->m_invView;
    Vec3 tmp;
    for (int i = 0; i < 4; i++)
        c[i] = *view->InvTransform_0002DFFA(&tmp, &c[i]);
    u32 colour = ((ColourF*)p->colour)->PackARGB();
    sgParticle_Emit(colour, g_sgParticleUV[0], 1.0f - g_sgParticleUV[1], pos.x + c[0].x, pos.y + c[0].y, pos.z + c[0].z);
    sgParticle_Emit(colour, g_sgParticleUV[2], 1.0f - g_sgParticleUV[3], pos.x + c[1].x, pos.y + c[1].y, pos.z + c[1].z);
    sgParticle_Emit(colour, g_sgParticleUV[4], 1.0f - g_sgParticleUV[5], pos.x + c[2].x, pos.y + c[2].y, pos.z + c[2].z);
    sgParticle_Emit(colour, g_sgParticleUV[6], 1.0f - g_sgParticleUV[7], pos.x + c[3].x, pos.y + c[3].y, pos.z + c[3].z);
    g_sgParticleBillboardsDrawn++;
}

// The emitter's matrix: its own (flags128 0x08000000) or the one it follows.
static inline const Mat4* sgParticle_EmitterMatrix(const PfxEmitter* e) {
    if (e->flags128 & 0x8000000)
        return (const Mat4*)e->matrix;
    if (e->matrixPtr != NULL)
        return (const Mat4*)e->matrixPtr;
    return NULL;
}

// An oriented quad: the corners spun about z, tilted about y (tilt1; with
// flags130 0x20000 by the emitter matrix's first row instead) and about x
// (tilt0), into world space by the emitter's matrix (unless the definition's
// flags10 0x20000), around the particle; v flipped.
// PON_FIXTURE or: args=0x40000100 ret=void seeds=192 poke=0x00312679:{0|0|0|1} stub=0x00166698:0
// PON_FIXTURE or: poke=0x40000100:0x42000000 poke=0x42000114:0x43000000 poke=0x43000010:{0|0x20000}
// PON_FIXTURE or: poke=0x42000128:{0|0x8000000} poke=0x42000090:{0|0x44000000} poke=0x42000130:{0|0x20000}
// PON_FIXTURE or: poke=0x42000050:float poke=0x42000058:float poke=0x44000000:float poke=0x44000008:float
// PON_FIXTURE or: poke=0x40000104:float poke=0x40000108:float poke=0x4000010C:float poke=0x40000144:float
// PON_FIXTURE or: poke=0x40000150:float poke=0x40000174:{0|0|5} poke=0x40000178:float poke=0x4000017C:float
// PON_FIXTURE or: poke=0x4000019C:{0|3} poke=0x400001A0:{0|0|7} poke=0x400001A4:float poke=0x400001A8:float
// PON_FIXTURE or: poke=0x400001AC:float poke=0x400001B0:float execute=0x0002DFFA
// PON_FIXTURE or: poke=0x0032C6DC:{0|0|98|100} stub=0x00117251:{0xFF102030|0x80FFFFFF}
// PON_FIXTURE or: poke=0x0032C6E8:float poke=0x0032C6EC:float poke=0x0032C6F0:float poke=0x0032C6F4:float
// PON_FIXTURE or: poke=0x0032C6F8:float poke=0x0032C6FC:float poke=0x0032C700:float poke=0x0032C704:float
// PON_TEST: use=or
PON_FUNC(0x00166B30) void sgParticle_DrawOriented(PfxParticle* p) {
    if (g_sgParticlesHidden_00312679)
        return;
    sgParticle_SetMaterial(p);
    PfxEmitter* e = p->owner;
    const Mat4* m = sgParticle_EmitterMatrix(e);
    Vec3 pos;
    pos.x = p->pos[0];
    pos.y = p->pos[1];
    pos.z = p->pos[2];
    f32 hx = p->m_44 * 0.5f;
    f32 hy = p->m_50 * 0.5f;
    Vec3 c[4];
    c[0].x = 0.0f - hx;
    c[0].y = 0.0f - hy;
    c[0].z = 0.0f;
    c[1].x = hx;
    c[1].y = 0.0f - hy;
    c[1].z = 0.0f;
    c[2].x = hx;
    c[2].y = hy;
    c[2].z = 0.0f;
    c[3].x = 0.0f - hx;
    c[3].y = hy;
    c[3].z = 0.0f;
    if (p->spin != 0) {
        for (int i = 0; i < 4; i++) {
            f32 x = c[i].x;
            f32 y = c[i].y;
            c[i].x = p->spinCos * x - p->spinSin * y;
            c[i].y = p->spinSin * x + p->spinCos * y;
        }
    }
    if (p->tilt1 != 0 || (e->flags130 & 0x20000)) {
        f32 s1 = p->tiltSin[1];
        f32 c1 = p->tiltCos[1];
        if (m != NULL && (e->flags130 & 0x20000)) {
            c1 = m->m[0];
            s1 = m->m[2];
        }
        for (int i = 0; i < 4; i++) {
            f32 x = c[i].x;
            f32 z = c[i].z;
            c[i].x = c1 * x + s1 * z;
            c[i].z = c1 * z - s1 * x;
        }
    }
    if (p->tilt0 != 0) {
        f32 s0 = p->tiltSin[0];
        f32 c0 = p->tiltCos[0];
        for (int i = 0; i < 4; i++) {
            f32 y = c[i].y;
            f32 z = c[i].z;
            c[i].y = c0 * y - s0 * z;
            c[i].z = s0 * y + c0 * z;
        }
    }
    const Mat4* mat = sgParticle_EmitterMatrix(e);
    if (mat != NULL && !(e->def->Flags10() & 0x20000)) {
        Vec3 tmp;
        for (int i = 0; i < 4; i++)
            c[i] = *mat->InvTransform_0002DFFA(&tmp, &c[i]);
    }
    u32 colour = ((ColourF*)p->colour)->PackARGB();
    sgParticle_Emit(colour, g_sgParticleUV[0], 1.0f - g_sgParticleUV[1], pos.x + c[0].x, pos.y + c[0].y, pos.z + c[0].z);
    sgParticle_Emit(colour, g_sgParticleUV[2], 1.0f - g_sgParticleUV[3], pos.x + c[1].x, pos.y + c[1].y, pos.z + c[1].z);
    sgParticle_Emit(colour, g_sgParticleUV[4], 1.0f - g_sgParticleUV[5], pos.x + c[2].x, pos.y + c[2].y, pos.z + c[2].z);
    sgParticle_Emit(colour, g_sgParticleUV[6], 1.0f - g_sgParticleUV[7], pos.x + c[3].x, pos.y + c[3].y, pos.z + c[3].z);
    g_sgParticleQuadsDrawn++;
}

// The angle of the streak's quarter turn (pi / 2).
extern const f32 g_sgHalfPi_00284C1C;
PON_REF(0x00284C1C, &g_sgHalfPi_00284C1C);

// A streak from the particle's position back to its start position: a
// segment of the particle's width across the direction of travel (flags130
// 0x200: a matrix from the direction, turned a quarter about z with
// 0x40000), else along x (or z with 0x40000) spun, tilted and through the
// emitter's matrix like the oriented quads (no transform with the
// definition's flags12 2). Only particles that moved (m_73); v not flipped.
// PON_FIXTURE st: args=0x40000100 ret=void seeds=192 poke=0x00312679:{0|0|0|0|1} stub=0x00166698:0
// PON_FIXTURE st: poke=0x40000173:{1|1|1|0} poke=0x40000100:0x42000000 poke=0x42000114:0x43000000
// PON_FIXTURE st: poke=0x43000012:{0|0|2} poke=0x42000128:{0|0x8000000} poke=0x42000090:{0|0x44000000}
// PON_FIXTURE st: poke=0x42000130:{0|0x200|0x40000|0x40200} poke=0x40000104:float poke=0x40000108:float
// PON_FIXTURE st: poke=0x4000010C:float poke=0x40000190:float poke=0x40000194:float poke=0x40000198:float
// PON_FIXTURE st: poke=0x40000144:float poke=0x40000174:{0|0|5} poke=0x40000178:float poke=0x4000017C:float
// PON_FIXTURE st: poke=0x4000019C:{0|3} poke=0x400001A0:{0|0|7} poke=0x400001A4:float poke=0x400001A8:float
// PON_FIXTURE st: poke=0x400001AC:float poke=0x400001B0:float
// PON_FIXTURE st: execute=0x0002DFFA,0x001138EA,0x00111909,0x0011132E stub=0x00023E46:f{1.0}
// PON_FIXTURE st: poke=0x0032C6DC:{0|0|98|100} stub=0x00117251:{0xFF102030|0x80FFFFFF}
// PON_FIXTURE st: poke=0x0032C6E8:float poke=0x0032C6EC:float poke=0x0032C6F0:float poke=0x0032C6F4:float
// PON_FIXTURE st: poke=0x0032C6F8:float poke=0x0032C6FC:float poke=0x0032C700:float poke=0x0032C704:float
// PON_TEST: use=st
PON_FUNC(0x001671C5) void sgParticle_DrawStreak(PfxParticle* p) {
    if (g_sgParticlesHidden_00312679)
        return;
    if (p->m_73 == 0)
        return;
    sgParticle_SetMaterial(p);
    PfxEmitter* e = p->owner;
    const Mat4* m = sgParticle_EmitterMatrix(e);
    u32 flags130 = e->flags130;
    f32 hw = p->m_44 * 0.5f;
    Vec3 pos;
    pos.x = p->pos[0];
    pos.y = p->pos[1];
    pos.z = p->pos[2];
    Vec3 start;
    start.x = p->startPos[0];
    start.y = p->startPos[1];
    start.z = p->startPos[2];
    Vec3 v0, v1;
    Mat4 dirMatrix;
    Mat4 turn;
    Mat4 turned;
    if (flags130 & 0x200) {
        Vec3 dir;
        dir.x = start.x - pos.x;
        dir.y = start.y - pos.y;
        dir.z = start.z - pos.z;
        dir.Normalize_00023E46();
        Mat4_FromDirection(&dir, &dirMatrix);
        m = &dirMatrix;
        if (p->owner->flags130 & 0x40000) {
            Mat4_RotationZ(g_sgHalfPi_00284C1C, &turn);
            Mat4_Multiply3x3(&turn, m, &turned);
            m = &turned;
        }
        v0.x = 0.0f - hw;
        v0.y = 0.0f;
        v0.z = 0.0f;
        v1.x = hw;
        v1.y = 0.0f;
        v1.z = 0.0f;
    } else {
        v0.y = 0.0f;
        v1.y = 0.0f;
        if (flags130 & 0x40000) {
            v0.x = 0.0f;
            v0.z = 0.0f - hw;
            v1.x = 0.0f;
            v1.z = hw;
        } else {
            v0.x = 0.0f - hw;
            v0.z = 0.0f;
            v1.x = hw;
            v1.z = 0.0f;
        }
        if (p->spin != 0) {
            f32 x = v0.x;
            f32 y = v0.y;
            v0.x = p->spinCos * x - p->spinSin * y;
            v0.y = p->spinSin * x + p->spinCos * y;
            x = v1.x;
            y = v1.y;
            v1.x = p->spinCos * x - p->spinSin * y;
            v1.y = p->spinSin * x + p->spinCos * y;
        }
        if (p->tilt1 != 0) {
            f32 s1 = p->tiltSin[1];
            f32 c1 = p->tiltCos[1];
            f32 x = v0.x;
            f32 z = v0.z;
            v0.x = c1 * x + s1 * z;
            v0.z = c1 * z - s1 * x;
            x = v1.x;
            z = v1.z;
            v1.x = c1 * x + s1 * z;
            v1.z = c1 * z - s1 * x;
        }
        if (p->tilt0 != 0) {
            f32 s0 = p->tiltSin[0];
            f32 c0 = p->tiltCos[0];
            f32 y = v0.y;
            f32 z = v0.z;
            v0.y = c0 * y - s0 * z;
            v0.z = s0 * y + c0 * z;
            y = v1.y;
            z = v1.z;
            v1.y = c0 * y - s0 * z;
            v1.z = s0 * y + c0 * z;
        }
        if (e->flags128 & 0x8000000)
            m = (const Mat4*)e->matrix;
        else if (e->matrixPtr != NULL)
            m = (const Mat4*)e->matrixPtr;
    }
    if (m != NULL && !(p->owner->def->flags12 & 2)) {
        Vec3 tmp;
        v0 = *m->InvTransform_0002DFFA(&tmp, &v0);
        v1 = *m->InvTransform_0002DFFA(&tmp, &v1);
    }
    Vec3 w0 = v0;
    Vec3 w1 = v1;
    u32 colour = ((ColourF*)p->colour)->PackARGB();
    sgParticle_Emit(colour, g_sgParticleUV[2], g_sgParticleUV[3], pos.x + v0.x, pos.y + v0.y, pos.z + v0.z);
    sgParticle_Emit(colour, g_sgParticleUV[0], g_sgParticleUV[1], pos.x + v1.x, pos.y + v1.y, pos.z + v1.z);
    sgParticle_Emit(colour, g_sgParticleUV[6], g_sgParticleUV[7], start.x + w1.x, start.y + w1.y, start.z + w1.z);
    sgParticle_Emit(colour, g_sgParticleUV[4], g_sgParticleUV[5], start.x + w0.x, start.y + w0.y, start.z + w0.z);
    g_sgParticleQuadsDrawn++;
}

// Slot 4: files the element into the display's particle list (0xD) with the
// emitter's view depth (the viewport's world-to-view matrix +0x238), and into
// list 0xF too when the material's first property is of type 0x22 (a
// distortion layer, hypothesis).
// The display, its lists and the material (slots) are stubbed; GetMaterial is
// the element's own slot 2.
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x002ADD10 poke=0x4F000108:0x40000000
// PON_TEST: stub=0x0015F1CC:0x41000000 stub=0x0015F39B:0x42000000 poke=0x42000000:0x002ADE80
// PON_TEST: poke=0x002EEC5C:0x43000000 out=0x00038AF6:0@8:float stub=0x001665E0:0x44000000
// PON_TEST: poke=0x44000008:0x45000000 stub=0x000A895E:0x46000000 stub=0x000A889C:{0x22|0x21|0}
PON_FUNC(0x00167744) void sgParticleElement::AddToRenderLists() {
    sgDisplay* display = sgDisplay::GetCurrent();
    sgRenderList* list = display->GetRenderList(0xD);
    Vec3 viewPos;
    sgMat4_TransformPoint_00038AF6((const Mat4*)(g_viewport_002EEC5C + 0x238), &viewPos,
                                   (const Vec3*)m_emitter->pos);
    g_sgRenderDepth = viewPos.z;
    list->Add(0, (u32)this, NULL);
    sgParticleMaterial* material = (sgParticleMaterial*)GetMaterial();
    if (material->m_material->GetProp_000A895E(0)->GetType_000A889C() == 0x22)
        display->GetRenderList(0xF)->Add(0, (u32)this, NULL);
}

// ---- goo decals (Goo.cpp's sorted decals) ------------------------------------------------------
// A decal (Goo.cpp's GooEntry, as used here).
struct sgGooEntry {
    u8 m_00[0x0C];
    s32 particle;            // 0x0C: the particle definition (size, texture frames)
    u8 m_10[0x1C - 0x10];
    Vec3 pos;                // 0x1C
    Vec3 normal;             // 0x28
    u8 color[4];             // 0x34: the light at the point
};
PON_SIZE(sgGooEntry, 0x38);
// The sorted list's item: the decal's frame and the decal.
struct sgGooItem {
    s32 frame;
    sgGooEntry* entry;
};
// The particle definition of an id (ParticleEffect.cpp).
PfxEmitterDef* sgPfx_FindDef_0012CEFC(s32 id);
PON_REF(0x0012CEFC, &sgPfx_FindDef_0012CEFC);

// The particle shader and the material of the decal's frame (when either changed).
// PON_FIXTURE gm: args=0x40000100,{0|1|2} ret=void poke=0x40000104:0x41000000 poke=0x4000010C:0x41000000
// PON_FIXTURE gm: poke=0x40000114:0x41000000 poke=0x40000100:{0|1|3} poke=0x40000108:{0|2|3}
// PON_FIXTURE gm: poke=0x40000110:{0|1|3} stub=0x0012CEFC:0x42000000 poke=0x420001E2:{0|1|2}
// PON_FIXTURE gm: poke=0x420001E8:{1|2|3} poke=0x420001E9:{4|5} poke=0x420001EB:{6|7}
// PON_FIXTURE gm: poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
// PON_FIXTURE gm: stub=0x0010CFA7:{0x5A2E210C|0x5A2E210C|7} poke=0x002E210C:0x5A2E210C poke=0x002E173C:{1|4|-1}
// PON_TEST: use=gm
PON_FUNC(0x001677CA) void sgGoo_SetMaterial(sgGooItem* items, s32 index) {
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    u32 shader = device->GetShader();
    sgGooItem* item = &items[index];
    s32 f = item->frame;
    PfxEmitterDef* def = sgPfx_FindDef_0012CEFC(item->entry->particle);
    if (def->frameMode > 1)
        f = 0;
    s32 material = def->frames[f];
    if (shader != g_sgShader_Particle_id || g_sgParticleMaterial != material) {
        device->SetShader(g_sgShader_Particle_id, 0);
        sgParticle_Flush();
        g_sgParticleMaterial = material;
        sgSetParticleMaterial(material);
    }
}

// ---- swooshes (SX2Game.cpp's ribbons) -----------------------------------------------------------
// A ribbon segment (two edge points) and its texture coordinates.
struct sgSwooshSegment {
    Vec3 p[2];
};
PON_SIZE(sgSwooshSegment, 0x18);
struct sgSwooshUV {
    f32 u0, v0, u1, v1;
};

// Draws `count` - 1 quads between consecutive segments of a ring buffer,
// starting at `newest` (wrapping at `count`), each with the colour of its
// first segment and the texture of the definition's first frame; v flipped.
// The definition is a particle definition (texture frames).
// PON_FIXTURE sw: args={0|1|2|4},0x40000100,0x40100100,0x40200100,0x40300100,{0|1|3} ret=void seeds=128
// PON_FIXTURE sw: poke=0x00312679:{0|0|0|1} poke=0x403001E2:{0|1|2} poke=0x403001E0:{0|1|2}
// PON_FIXTURE sw: poke=0x403001E8:{1|2} poke=0x403001E9:{3|4} poke=0x403001EA:{5|6}
// PON_FIXTURE sw: poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C poke=0x0032C6DC:{0|0|98|100}
// PON_FIXTURE sw: stub=0x00117251:{0xFF102030|0x80FFFFFF}
// PON_TEST: use=sw
PON_FUNC(0x00167840) void sgSwoosh_Draw(s32 count, sgSwooshSegment* segs, ColourF* colours, sgSwooshUV* uvs,
                                        PfxEmitterDef* def, s32 newest) {
    if (g_sgParticlesHidden_00312679)
        return;
    g_sgParticleMaterial = -1;
    g_sgParticleElementCount = 0;
    sgSwooshSegment* a = &segs[newest];
    ColourF* colour = &colours[newest];
    sgSwooshUV* uv = &uvs[newest];
    sgSwooshUV* uvNext = uv + 1;
    sgSwooshSegment* end = &segs[count];
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    sgSwooshSegment* b = a + 1;
    device->GetShader();
    s32 f = def->frameRangeStart;
    if (def->frameMode > 1)
        f = 0;
    s32 material = def->frames[f];
    device->SetShader(g_sgShader_Particle_id, 0);
    sgParticle_Flush();
    g_sgParticleMaterial = material;
    sgSetParticleMaterial(material);
    for (s32 n = count - 1; n > 0; n--) {
        if (a >= end) {
            colour = colours;
            a = segs;
            uv = uvs;
        }
        sgSwooshUV* uvb;
        if (b >= end) {
            b = segs;
            uvb = uvs;
        } else
            uvb = uvNext;
        g_sgParticleUV[0] = uv->u0;
        g_sgParticleUV[1] = uv->v0;
        g_sgParticleUV[6] = uv->u1;
        g_sgParticleUV[7] = uv->v1;
        g_sgParticleUV[2] = uvb->u0;
        g_sgParticleUV[3] = uvb->v0;
        g_sgParticleUV[4] = uvb->u1;
        g_sgParticleUV[5] = uvb->v1;
        Vec3 p0 = a->p[0];
        Vec3 p1 = a->p[1];
        Vec3 q0 = b->p[0];
        Vec3 q1 = b->p[1];
        uvNext = uvb + 1;
        uv++;
        u32 c = colour->PackARGB();
        a++;
        b++;
        colour++;
        sgParticle_Emit(c, g_sgParticleUV[0], 1.0f - g_sgParticleUV[1], p0.x, p0.y, p0.z);
        sgParticle_Emit(c, g_sgParticleUV[2], 1.0f - g_sgParticleUV[3], q0.x, q0.y, q0.z);
        sgParticle_Emit(c, g_sgParticleUV[4], 1.0f - g_sgParticleUV[5], q1.x, q1.y, q1.z);
        sgParticle_Emit(c, g_sgParticleUV[6], 1.0f - g_sgParticleUV[7], p1.x, p1.y, p1.z);
        g_sgParticleQuadsDrawn++;
    }
    sgParticle_Flush();
    g_sgParticleMaterial = -1;
}

// Draws the sorted goo decals: each a quad of the definition's size in the
// plane of the decal's normal (Mat4_FromDirectionTransposed's rows), coloured
// by half the light at the point (alpha: half the definition's), textured with
// the decal's frame cell (or the definition's sub-rectangle); v not flipped.
// The batch is not drawn here (the caller does).
// PON_FIXTURE gd: args={0|1|2},0x40000100 ret=void seeds=128 poke=0x40000100:{0|3|5}
// PON_FIXTURE gd: poke=0x40000104:0x41000000 poke=0x40000108:{1|4} poke=0x4000010C:0x41000000
// PON_FIXTURE gd: poke=0x4100000C:7 poke=0x4100001C:float poke=0x41000020:float poke=0x41000024:float
// PON_FIXTURE gd: poke=0x41000034:{0|0xFF|0x80} poke=0x41000035:{0|0x7F|0xFF} poke=0x41000036:{0x40|0xFF}
// PON_FIXTURE gd: stub=0x0012CEFC:0x42000000 poke=0x420001E2:{0|1|2|4} poke=0x420001DA:{0|3}
// PON_FIXTURE gd: poke=0x420001DE:{0|2} poke=0x42000144:float poke=0x4200014C:float poke=0x42000174:float
// PON_FIXTURE gd: execute=0x00113B87 poke=0x41000028:float poke=0x4100002C:float poke=0x41000030:float
// PON_FIXTURE gd: poke=0x0032C6DC:{0|0|98|100} stub=0x00117251:{0xFF102030|0x80FFFFFF} deref=0x00117251:ecx:16
// PON_TEST: use=gd
PON_FUNC(0x00167BAF) void sgGoo_Draw(s32 count, sgGooItem* items) {
    g_sgParticleMaterial = -1;
    g_sgParticleElementCount = 0;
    for (s32 i = 0; i < count; i++) {
        sgGooEntry* entry = items[i].entry;
        PfxEmitterDef* def = sgPfx_FindDef_0012CEFC(entry->particle);
        sgGoo_SetMaterial(items, i);
        f32 u0, u1, v0, v1;
        s32 n = def->frameMode;
        if (n > 1) {
            s32 row = items[i].frame / n;
            f32 fn = (f32)n;
            f32 cell = 1.0f / fn;
            f32 r = (f32)row;
            f32 x = (f32)items[i].frame / fn;
            v0 = r * cell;
            u0 = x - r;
            v1 = v0 + cell;
            u1 = u0 + cell;
        } else {
            u0 = 0.0f;
            v0 = 0.0f;
            u1 = (f32)sgPfxDefS16(def, 0x1DA);
            v1 = (f32)sgPfxDefS16(def, 0x1DE);
        }
        f32 hx = def->m_144 * 0.5f;
        f32 hy = def->m_14C * 0.5f;
        Mat4 basis;
        Mat4_FromDirectionTransposed(&entry->normal, &basis);
        ColourF colour;
        f32 red = (f32)((x87)entry->color[0] * 0.5);
        colour.r = (f32)((x87)red * (x87)(1.0f / 255.0f));
        colour.g = (f32)((x87)entry->color[1] * 0.5 * (x87)(1.0f / 255.0f));
        colour.b = (f32)((x87)entry->color[2] * 0.5 * (x87)(1.0f / 255.0f));
        colour.a = (f32)((x87)def->colour[3] * 0.5);
        u32 c = colour.PackARGB();
        f32 rx = basis.m[0] * hx;
        f32 ry = basis.m[1] * hx;
        f32 rz = basis.m[2] * hx;
        f32 ux = basis.m[4] * hy;
        f32 uy = basis.m[5] * hy;
        f32 uz = basis.m[6] * hy;
        f32 nrx = 0.0f - rx;
        f32 nry = 0.0f - ry;
        f32 nrz = 0.0f - rz;
        f32 nux = 0.0f - ux;
        f32 nuy = 0.0f - uy;
        f32 nuz = 0.0f - uz;
        Vec3 c0, c1, c2, c3;
        c0.x = nrx + nux + entry->pos.x;
        c0.y = nry + nuy + entry->pos.y;
        c0.z = nrz + nuz + entry->pos.z;
        c1.x = rx + nux + entry->pos.x;
        c1.y = ry + nuy + entry->pos.y;
        c1.z = rz + nuz + entry->pos.z;
        c2.x = nrx + ux + entry->pos.x;
        c2.y = nry + uy + entry->pos.y;
        c2.z = nrz + uz + entry->pos.z;
        c3.x = rx + ux + entry->pos.x;
        c3.y = ry + uy + entry->pos.y;
        c3.z = rz + uz + entry->pos.z;
        g_sgParticleUV[4] = u1;
        g_sgParticleUV[2] = u1;
        g_sgParticleUV[6] = u0;
        g_sgParticleUV[0] = u0;
        g_sgParticleUV[5] = v0;
        g_sgParticleUV[7] = v0;
        g_sgParticleUV[3] = v1;
        g_sgParticleUV[1] = v1;
        sgParticle_Emit(c, u0, v1, c0.x, c0.y, c0.z);
        sgParticle_Emit(c, g_sgParticleUV[2], g_sgParticleUV[3], c1.x, c1.y, c1.z);
        sgParticle_Emit(c, g_sgParticleUV[4], g_sgParticleUV[5], c2.x, c2.y, c2.z);
        sgParticle_Emit(c, g_sgParticleUV[6], g_sgParticleUV[7], c3.x, c3.y, c3.z);
    }
    g_sgParticleMaterial = -1;
}

// ParticleEffect::vf04's per-emitter draw: an element (of 6000) for an
// emitter with particles, filed into the lists (its slot 4, called directly).
// PON_TEST: args=0x40000000 ret=void poke=0x0032C6D4:{0|1|5999|6000|-1} poke=0x4000016C:{0|0x41000000}
PON_FUNC(0x00167FF7) void sgParticles_AddEmitter(PfxEmitter* e) {
    s32 n = g_sgParticleElementCount;
    if (n >= 6000)
        return;
    if (e->particles == NULL)
        return;
    sgParticleElement* element = (sgParticleElement*)g_sgParticleElements + n;
    element->m_emitter = e;
    g_sgParticleElementCount = n + 1;
    element->sgParticleElement::AddToRenderLists();
}

// ---- emitters sharing one set of particles ------------------------------------------------------
// The particle generator's random numbers (ParticleEffect.cpp).
u32 Pfx_Rand_0012D4BA();
PON_REF(0x0012D4BA, &Pfx_Rand_0012D4BA);
PON_REF(0x0030F894, &g_particleEffect_0030F894);

// The random scales of the generator's 32-bit values (2^-31, 2^-32).
#define SG_PFX_2POW_M31 4.656612873077393e-10f
#define SG_PFX_2POW_M32 2.3283064365386963e-10f

// A random value in [-spread, spread) (x87, unrounded / rounded once).
static inline x87 sgPfx_RandSpreadRaw(f32 spread) {
    x87 r = (x87)Pfx_Rand_0012D4BA();
    return r * (x87)spread * (x87)SG_PFX_2POW_M31 - (x87)spread;
}
static inline f32 sgPfx_RandSpread(f32 spread) {
    return (f32)sgPfx_RandSpreadRaw(spread);
}
// A random value of a random range: b - c with b = r * a * 2^-31 and c a
// second spread value (unrounded).
static inline f32 sgPfx_RandSpread2(f32 spread) {
    f32 a = sgPfx_RandSpread(spread);
    x87 r = (x87)Pfx_Rand_0012D4BA();
    f32 b = (f32)(r * (x87)a * (x87)SG_PFX_2POW_M31);
    x87 r2 = (x87)Pfx_Rand_0012D4BA();
    return (f32)((x87)b - (r2 * (x87)spread * (x87)SG_PFX_2POW_M31 - (x87)spread));
}

// The particles of an emitter whose effect's emitters share one set of
// particles (ParticleEffect.cpp, flags130 0x200000) are not simulated: each
// of (m_0CC / m_174) particles is placed from the emitter's state at its age
// (the time since the keys started, modulo a random life): position + random
// drift + (direction + random velocity) * age + 0.5 - drag * age^2, colour
// from colour to colour2 and size from the random start size to the random
// end size over the life; drawn camera-facing, one per emission step back in
// time. The emitter's +0x11A is set when more than one was drawn. The four
// flag words are written back unchanged (as coded; not reproduced).
// PON_FIXTURE sh: args=0x40000000 ret=void seeds=128 poke=0x40000114:0x41000000 poke=0x40000118:{0|3}
// PON_FIXTURE sh: poke=0x40000144:{0x41200000|0x41F00000|0x3F800000|0} poke=0x40000154:float poke=0x40000158:float
// PON_FIXTURE sh: poke=0x4000015C:{0x40000000|0x41200000|0x3F000000} poke=0x40000174:{1|2|3}
// PON_FIXTURE sh: poke=0x40000000:float poke=0x40000004:float poke=0x40000008:float poke=0x4000000C:float
// PON_FIXTURE sh: poke=0x40000010:float poke=0x40000014:float poke=0x40000018:float poke=0x4000001C:float
// PON_FIXTURE sh: poke=0x40000020:float poke=0x40000024:float poke=0x40000028:float poke=0x4000002C:float
// PON_FIXTURE sh: poke=0x40000030:float poke=0x40000034:float poke=0x40000038:float poke=0x4000003C:float
// PON_FIXTURE sh: poke=0x40000040:float poke=0x41000132:{0|5|20} poke=0x41000148:float poke=0x41000150:float
// PON_FIXTURE sh: poke=0x410001AC:float poke=0x410001B0:float poke=0x410001B4:float poke=0x410001B8:float
// PON_FIXTURE sh: poke=0x410001BC:float poke=0x410001C0:float poke=0x410000C8:{10|60|1}
// PON_FIXTURE sh: poke=0x410000CA:{0|5|-3} poke=0x410000CC:{0|3|8} poke=0x0030F894:0x42000000
// PON_FIXTURE sh: execute=0x0016616E deref=0x00166716:0@0:16 deref=0x00166716:0@0x1C:32
// PON_FIXTURE sh: deref=0x00166716:0@0x44:4 deref=0x00166716:0@0x50:4 deref=0x00166716:0@0x68:4
// PON_FIXTURE sh: deref=0x00166716:0@0x74:2 deref=0x00166716:0@0x9C:2 deref=0x00166716:0@0xA0:2
// PON_TEST: use=sh
PON_FUNC(0x00168031) void sgParticles_DrawShared(PfxEmitter* e) {
    PfxParticle p;
    p.spin = 0;
    p.tilt0 = 0;
    p.tilt1 = 0;
    for (int i = 0; i < 4; i++) {
        p.colour[i] = 0.0f;
        p.colourRate[i] = 0.0f;
    }
    p.frame = (f32)e->firstFrame;
    s32* counters = g_particleEffect_0030F894->m_10;
    f32 t = e->time - (f32)e->def->keyDelay;
    p.owner = e;
    f32 sizeX = (f32)((x87)sgPfx_RandSpreadRaw(e->def->sizeXSpread) + (x87)e->m_154);
    PfxEmitterDef* def = e->def;
    f32 sizeDelta = (f32)((x87)sgPfx_RandSpreadRaw(def->sizeYSpread) + (x87)e->m_158 - (x87)sizeX);
    Vec4 colour;
    colour.x = e->colour[0];
    colour.y = e->colour[1];
    colour.z = e->colour[2];
    colour.w = e->colour[3];
    sgParticleVec4 colourDelta;
    colourDelta.x = e->colour2[0];
    colourDelta.y = e->colour2[1];
    colourDelta.z = e->colour2[2];
    colourDelta.w = e->colour2[3];
    colourDelta.x = colourDelta.x - colour.x;
    colourDelta.y = colourDelta.y - colour.y;
    colourDelta.z = colourDelta.z - colour.z;
    colourDelta.w = colourDelta.w - colour.w;
    Vec3 velSpread;
    velSpread.x = def->velSpread[0];
    velSpread.y = def->velSpread[1];
    velSpread.z = def->velSpread[2];
    Vec3 driftSpread;
    driftSpread.x = def->drift[0];
    driftSpread.y = def->drift[1];
    driftSpread.z = def->drift[2];
    f32 life = (f32)def->life;
    s32 n = (s32)(s16)def->m_0CC / e->m_174;
    Vec3 pos;
    pos.x = e->pos[0];
    pos.y = e->pos[1];
    pos.z = e->pos[2];
    Vec3 dir;
    dir.x = e->dir[0];
    dir.y = e->dir[1];
    dir.z = e->dir[2];
    Vec3 drag;
    drag.x = e->drag[0];
    drag.y = e->drag[1];
    drag.z = e->drag[2];
    f32 step = 1.0f / (e->emitCount / (f32)e->m_174);
    u8 drawn = 0;
    for (s32 i = 0; i < n; i++) {
        x87 r = (x87)Pfx_Rand_0012D4BA();
        f32 lifeT = (f32)(r * (x87)(s32)e->def->lifeSpread * (x87)SG_PFX_2POW_M32 + (x87)life);
        f32 inv = 1.0f / lifeT;
        s32 k = (s32)(inv * t);
        f32 age = t - (f32)k * lifeT;
        f32 vx = sgPfx_RandSpread2(velSpread.x);
        f32 vy = sgPfx_RandSpread2(velSpread.y);
        f32 vz = sgPfx_RandSpread2(velSpread.z);
        f32 dx = sgPfx_RandSpread2(driftSpread.x);
        f32 dy = sgPfx_RandSpread2(driftSpread.y);
        f32 dz = sgPfx_RandSpread2(driftSpread.z);
        f32 age2 = age * age;
        f32 gz = drag.z * age2;
        f32 gx = drag.x * age2;
        f32 gy = drag.y * age2;
        p.pos[0] = (pos.x + dx) + (dir.x + vx) * age + 0.5f - gx;
        p.pos[1] = (pos.y + dy) + (dir.y + vy) * age + 0.5f - gy;
        p.pos[2] = (pos.z + dz) + (dir.z + vz) * age + 0.5f - gz;
        f32 f = inv * age;
        Vec4 c = colourDelta.Scaled(f);
        p.colour[0] = colour.x + c.x;
        p.colour[1] = c.y + colour.y;
        p.colour[2] = c.z + colour.z;
        p.colour[3] = c.w + colour.w;
        f32 size = f * sizeDelta + sizeX;
        p.m_50 = size;
        p.m_44 = size;
        sgParticle_DrawBillboard(&p);
        t = t - step;
        if (0.0f > t)
            break;
        counters[4]++;
        drawn = 1;
    }
    e->m_11A = drawn;
}
