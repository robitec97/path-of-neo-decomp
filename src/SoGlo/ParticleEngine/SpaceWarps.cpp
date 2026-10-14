// SpaceWarps.cpp - Z:\M3\Code\SoGlo\ParticleEngine\SpaceWarps.cpp (0x00135784-0x00137CFC):
// the space warp engine (SpaceWarpEffect) and its warps: creation from a WAD definition with
// random strength, life and noise, the per-frame update that pushes particles, the force query
// used by the cloth wind and the physics phantoms, and small setters called by game code.
//
// Bounds (observed): ParticleEffect.cpp's last function is ParticleEffect's slot 0, ending at
// 0x00135783. This TU's .rdata starts with its FLT_EPSILON / FLT_MAX / pi triplet at
// 0x002A7838, then the SpaceWarpEffect locator / vftable (0x002A7848), "newwarp", __FILE__
// (used by the allocation in 0x001358E3, line 185) and "Invalid fall off ..."; SoGlo\
// particleMain.cpp's strings follow at 0x002A78D0. The last function is SpaceWarpEffect's
// slot 0 (0x00136DB2-0x00137CFC); 0x00137CFD / 0x00137D06 (the engine's free particle list)
// are taken as particleMain.cpp's (C API on its globals, like the rest of that file).
// 0x00135784 (a Vec4 set from a point, called by the SG skeleton shader) is a COMDAT the
// linker placed at the start of this TU.
//
// Float code is scalar SSE with the association orders of the original (they differ between
// the copies of the shape tests); random values are converted on the x87 stack and rounded once.
#include "SpaceWarps.h"

#include "unknown/RimTrace.h"
#include "SU/SU_LinkList.h"
#include <pon/crt.h>

#define SPACEWARPS_FILE "Z:\\M3\\Code\\SoGlo\\ParticleEngine\\SpaceWarps.cpp"

// ---- externals -------------------------------------------------------------------------
PON_REF(0x0030F888, &g_pfxEngine_0030F888);
PON_REF(0x0030F88C, &g_pfxSpaceWarpEngine_0030F88C);
PON_REF(0x0030F890, &g_spaceWarps_0030F890);
PON_REF(0x0030F898, &g_pfxPerlin_0030F898);
PON_REF(0x0030F894, &g_particleEffect_0030F894);
PON_REF(0x0012D4BA, &Pfx_Rand);
PON_REF(0x001305F3, &ParticleEffect::FirstEmitter);
PON_REF(0x001127C4, &Perlin::Noise1);
PON_REF(0x001134DC, &Mat4::InvTransformed);
// Names an allocation for the memory tracker (empty in this build; folded with every other
// empty function).
void NP3_NameAllocation_00023ECD(const void* p, const char* name);
PON_REF(0x00023ECD, &NP3_NameAllocation_00023ECD);
// The collision world (GamePointers::collisionWorld): removes a body; makes a box phantom
// (half extents) or a sphere phantom (radius) for a warp at a matrix; moves a warp's phantom to
// a matrix and applies the warp's force (0x001365C2) to the bodies in it.
void __thiscall World_RemoveBody_0010F31C(SXCollisionWorld* world, void* body);
PON_REF(0x0010F31C, &World_RemoveBody_0010F31C);
void* __thiscall World_CreateBoxPhantom_0010F891(SXCollisionWorld* world, SpaceWarp* w, const Mat4* m,
                                                 const Vec3* halfExtents, s32 a4);
PON_REF(0x0010F891, &World_CreateBoxPhantom_0010F891);
void* __thiscall World_CreateSpherePhantom_0010FB2E(SXCollisionWorld* world, SpaceWarp* w, const Mat4* m,
                                                    f32 radius, s32 a4);
PON_REF(0x0010FB2E, &World_CreateSpherePhantom_0010FB2E);
void __thiscall World_UpdatePhantom_0010F4B1(SXCollisionWorld* world, SpaceWarp* w, void* phantom, const Mat4* m);
PON_REF(0x0010F4B1, &World_UpdatePhantom_0010F4B1);

// ---- helpers ---------------------------------------------------------------------------
// The generator's u32 on the x87 stack (exact).
static inline x87 Sw_Rand() {
    return (x87)Pfx_Rand();
}
// -1 that clang cannot see: the original multiplies (mulss keeps a NaN's sign; clang would
// negate).
static inline f32 Sw_MinusOne() {
    f32 m = -1.0f;
    __asm__("" : "+x"(m));
    return m;
}
// The emitter definition's space warp scale (signed byte, percent; 0: not pushed).
static inline s8 Def_WarpScale(const PfxEmitterDef* d) {
    return *((const s8*)d + 0x34);
}

// ---- test fixtures ---------------------------------------------------------------------
// "warp": the warp `this` (0x4F000100) at (0,0,0) / (1.37,2.11,-3.07) with the matrix 0x40800000
// (entries 1 / 0 / 0.6 / -0.8 / 0.3 / 0.7071 ..., one infinity: rounding products), definition 0x40900000, sizes, ranges,
// noise and flags; the engine 0x40A00000 (dt), the Perlin object 0x40B00000.
// PON_FIXTURE warp: poke=0x4F000104:{0x00000000|0x3FAF5C29} poke=0x4F000108:{0x00000000|0x40070A3D} poke=0x4F00010C:{0x00000000|0xC0447AE1} poke=0x4F000110:0x40800000
// PON_FIXTURE warp: poke=0x40800000:{0x3F800000|0x3F19999A|0x3E99999A|0x3F350481} poke=0x40800004:{0x00000000|0xBF4CCCCD|0x3E99999A|0x3DE147AE}
// PON_FIXTURE warp: poke=0x40800008:{0x00000000|0x3F19999A|0xBE99999A|0xBF350481} poke=0x40800010:{0x00000000|0x3F4CCCCD|0x3E99999A|0x3E051EB8}
// PON_FIXTURE warp: poke=0x40800014:{0x3F800000|0x3F19999A|0xBF4CCCCD|0x3F7851EC} poke=0x40800018:{0x00000000|0x3E99999A|0x3F19999A|0x7F800000}
// PON_FIXTURE warp: poke=0x40800020:{0x00000000|0x3F19999A|0xBE99999A|0x3F350481} poke=0x40800024:{0x00000000|0x3E99999A|0x3F4CCCCD|0xBE2E147B}
// PON_FIXTURE warp: poke=0x40800028:{0x3F800000|0x3F19999A|0xBF4CCCCD|0x3F350481} poke=0x4F000158:{0x41200000|0x00000000|0xBF800000}
// PON_FIXTURE warp: poke=0x4F00015C:{0x40200000|0xC0400000|0x00000000|0x3DCCCCCD} poke=0x4F000160:{0x41266666|0x00000000|0x40600000|0x3F000000} poke=0x4F000164:0x40900000
// PON_FIXTURE warp: poke=0x4F000170:{0x3F800000|0xBF19999A} poke=0x4F000174:{0x3E99999A|0x00000000} poke=0x4F000178:{0xBF4CCCCD|0x3F000000} poke=0x4F000180:{0x40200000|0x3DCCCCCD}
// PON_FIXTURE warp: poke=0x4F000184:{0x3E4CCCCD|0x3F800000} poke=0x4F000188:{0x00000000|0x3F000000|0xC0000000} poke=0x4F000198:{0x40000000|0x00000000|0x3F000000|0x41100000}
// PON_FIXTURE warp: poke=0x4F00019C:{0x41100000|0x40800000|0x41700000|0x40000000} poke=0x4F0001A0:{0x41000000|0x40400000} poke=0x4F0001A4:{0x40C00000|0x41A00000}
// PON_FIXTURE warp: poke=0x4F0001A8:{0x40A00000|0x41400000} poke=0x40900024:{1|2|4|0x22|2|4|1|0|0x83} poke=0x409000B0:{0|0|0|5|11} poke=0x4F0001AC:{0|0|0|0x800|0x1000|0x40}
// PON_FIXTURE warp: poke=0x0030F890:0x40A00000 poke=0x40A00008:{0x3F800000|0x3F2AAAAB|0x40000000} poke=0x0030F898:0x40B00000 execute=0x00023E46
// PON_FIXTURE warp: stub=0x001127C4:f{0.25|-0.7|0.3333333333|1.1|-0.123456789}
// "point": the query position (argument 0, 0x40000100) around the warp.
// PON_FIXTURE point: poke=0x40000100:{0x402CCCCD|0xBFA66666|0x3F0CCCCD|0x00000000|0x40FCCCCD|0x7FC00000|0x3FC00000|0xBEB33333}
// PON_FIXTURE point: poke=0x40000104:{0x3F8CCCCD|0xC039999A|0x4089999A|0x3E800000|0x00000000|0x41300000|0x40070A3D}
// PON_FIXTURE point: poke=0x40000108:{0xC0966666|0x40533333|0x00000000|0xBF8CCCCD|0xC0F66666|0x3EB33333|0xC0447AE1}

// ---- the warp --------------------------------------------------------------------------
// A Vec4 set from a point: (x, y, z, 1). Called by the SG skeleton shader (0x00176E6F); a
// COMDAT placed here by the linker.
struct SwVec4 {
    f32 x, y, z, w;
    void SetPoint_00135784(const Vec3* v);
};

// PON_TEST: conv=thiscall this=ptr args=ptr ret=void
PON_FUNC(0x00135784) void SwVec4::SetPoint_00135784(const Vec3* v) {
    x = v->x;
    y = v->y;
    z = v->z;
    w = 1.0f;
}

// Removes the warp's physics phantom.
// PON_TEST: conv=thiscall this=ptr ret=void poke=0x4F0001B0:{0|0x40500000}
PON_FUNC(0x001357A8) SpaceWarp::~SpaceWarp() {
    if (phantom) {
        World_RemoveBody_0010F31C(g_gamePointers->collisionWorld, phantom);
        phantom = NULL;
    }
}

// PON_TEST: conv=thiscall this=ptr args=ptr ret=void
PON_FUNC(0x001357CB) void SpaceWarpEffect::SetWarps(SpaceWarp* first) {
    m_warps = first;
}

// Ends the warp at its next update (also the RIM spacewarp stop command's call): not
// persistent, no life left, and the creator's handle cleared.
// PON_TEST: conv=thiscall this=ptr ret=void poke=0x4F000100:{0|0x40000000|0x40000000} poke=0x40000000:{0x4F000100|0x4F000100|0x12345678}
PON_FUNC(0x001357D5) void SpaceWarp::Stop() {
    flags &= ~0x40u;
    life = 0.0f;
    if (owner != NULL && *owner == this)
        *owner = NULL;
    owner = NULL;
}

// Moves the warp (and the translation of the matrix it uses: the definition's own matrix when
// the creator gave none).
// PON_TEST: conv=thiscall this=ptr args=ptr ret=void poke=0x4F000110:{0|0x40800000|0x4F000114}
PON_FUNC(0x001357F5) void SpaceWarp::SetPos(const Vec3* p) {
    pos = *p;
    if (matrix) {
        matrix->m[12] = pos.x;
        matrix->m[13] = pos.y;
        matrix->m[14] = pos.z;
    }
}

// PON_TEST: conv=thiscall this=ptr args=ptr,int ret=void execute=0x001101ED
PON_FUNC(0x0013582F) void SpaceWarp::SetMatrix(const Mat4* m, s32) {
    ownMatrix = *m;
    matrix = &ownMatrix;
    pos.x = matrix->m[12];
    pos.y = matrix->m[13];
    pos.z = matrix->m[14];
}

// Strength (the definition's times `strengthScale`, plus the scaled random spread) and the
// ranges; a negative far range or a near range below the far one keeps the old value.
// PON_TEST: conv=thiscall this=ptr args={0x3FC00000|0xC0200000|0|0x3DCCCCCD},{0x40000000|0xBF800000|0x7FC00000|0},{0x41100000|0|0x3F000000|0x7FC00000} ret=void
// PON_TEST: poke=0x4F000164:0x40900000 poke=0x40900028:{0x40400000|0x3E99999A|0xC1200000} poke=0x4090002C:{0|0x3F19999A|0x7FC00000|0xC0000000}
// PON_TEST: poke=0x4F000198:{0x40000000|0x41200000|0} stub=0x0012D4BA:{0|1|0x80000000|0xFFFFFFFF|0x12345678|0x7FFFFFFF}
PON_FUNC(0x0013585B) void SpaceWarp::SetParams(f32 strengthScale, f32 far_, f32 near_) {
    strength = def->strength * strengthScale;
    if (def->strengthSpread != 0.0f)
        strength = (f32)(Sw_Rand() * ((x87)strengthScale * def->strengthSpread) * 0x1p-32L + strength);
    if (far_ >= 0.0f)
        farRange = far_;
    if (near_ >= farRange)
        nearRange = near_;
}

// ---- the engine: creating a warp -------------------------------------------------------
// The new warp is linked first; position and matrix are copied (NULL: origin / the
// definition's matrix), strength and life get their random spreads, the noise random
// frequencies (-1..1) and phase (0..1). Definitions with flags 0x2100 get a physics phantom
// (sphere of the near range, else a box of half the definition's size) at the matrix moved
// to the warp's position.
// PON_FIXTURE create: poke=0x40000124:{2|1|0x100|0x2101|0x2002|0x2000|0x4} poke=0x400001A8:{0|0|5|0xFFFFFFFD} poke=0x4000012C:{0|0x3F19999A|0x7FC00000}
// PON_FIXTURE create: poke=0x40000134:{0x41100000|0x3FC00000} poke=0x40000148:{0x41000000|0x3F99999A} poke=0x4000014C:{0x40400000|0x3E99999A}
// PON_FIXTURE create: poke=0x40000150:{0x40A00000|0x3DCCCCCD} poke=0x4F00010C:{0|0x40500000}
// PON_FIXTURE create: stub=0x0012D4BA:{0|1|0x80000000|0xFFFFFFFF|0x12345678|0x7FFFFFFF|0xC0000000} stub=0x00046D5B:{0x40600000|0x40600000|0}
// PON_FIXTURE create: execute=0x0011012B,0x001101ED deref=0x0010FB2E:1:64 deref=0x0010F891:1:64 deref=0x0010F891:2:12
// PON_TEST: conv=thiscall this=ptr args=ptr,{0x40100100|0},{0x40200100|0},ptr ret=ptr use=create seeds=96
PON_FUNC(0x001358E3) SpaceWarp* SpaceWarpEffect::Create(PfxWarpDef* def, const Vec3* pos, const Mat4* matrix,
                                                        u32* state) {
    SpaceWarp* w = new (SPACEWARPS_FILE, 185) SpaceWarp;
    NP3_NameAllocation_00023ECD(w, "newwarp");
    memset(w, 0, sizeof(SpaceWarp));
    w->next = m_warps;
    m_warps = w;
    w->def = def;
    if (pos) {
        m_warps->pos = *pos;
    } else {
        m_warps->pos.x = 0.0f;
        m_warps->pos.y = 0.0f;
        m_warps->pos.z = 0.0f;
    }
    if (matrix) {
        m_warps->ownMatrix = *matrix;
        m_warps->matrix = &m_warps->ownMatrix;
    } else {
        m_warps->matrix = &def->matrix;
    }
    m_warps->state = state;
    m_warps->life = def->life;
    if (def->lifeSpread != 0) {
        SpaceWarp* nw = m_warps;
        nw->life = (f32)(Sw_Rand() * (x87)def->lifeSpread * 0x1p-32L + nw->life);
    }
    m_warps->strength = def->strength;
    if (def->strengthSpread != 0.0f) {
        SpaceWarp* nw = m_warps;
        nw->strength = (f32)(Sw_Rand() * def->strengthSpread * 0x1p-32L + nw->strength);
    }
    m_warps->noiseFreq[0] = (f32)(Sw_Rand() * 0x1p-31L - 1.0f);
    m_warps->noiseFreq[1] = (f32)(Sw_Rand() * 0x1p-31L - 1.0f);
    m_warps->noiseFreq[2] = (f32)(Sw_Rand() * 0x1p-31L - 1.0f);
    m_warps->noisePhase = (f32)(Sw_Rand() * 0x1p-32L);
    m_warps->noiseTime = m_warps->noisePhase;
    m_warps->flags = def->flags;
    m_warps->noiseSpeed = def->noiseSpeed;
    m_warps->noiseAmp = def->noiseAmp;
    m_warps->m_8C[0] = def->m_3C[0];
    m_warps->m_8C[1] = def->m_3C[1];
    m_warps->m_8C[2] = def->m_3C[2];
    m_warps->farRange = def->farRange;
    m_warps->nearRange = def->nearRange;
    m_warps->size[0] = def->size[0];
    m_warps->size[1] = def->size[1];
    m_warps->size[2] = def->size[2];
    if (def->flags & 0x2100) {
        if (def->flags & 2) {
            Mat4 m(*m_warps->matrix);
            f32 radius = def->nearRange;
            m.m[12] = m_warps->pos.x;
            m.m[13] = m_warps->pos.y;
            m.m[14] = m_warps->pos.z;
            m.m[15] = 1.0f;
            m_warps->phantom = World_CreateSpherePhantom_0010FB2E(g_gamePointers->collisionWorld, m_warps, &m, radius, 0);
        } else if (def->flags & 1) {
            Mat4 m(*m_warps->matrix);
            Vec3 half;
            half.x = def->size[0] * 0.5f;
            half.y = def->size[1] * 0.5f;
            half.z = def->size[2] * 0.5f;
            m.m[12] = m_warps->pos.x;
            m.m[13] = m_warps->pos.y;
            m.m[14] = m_warps->pos.z;
            m.m[15] = 1.0f;
            m_warps->phantom = World_CreateBoxPhantom_0010F891(g_gamePointers->collisionWorld, m_warps, &m, &half, 0);
        }
    }
    return m_warps;
}

// ---- applying a warp -------------------------------------------------------------------
// Box (shape 1): pushes along the matrix's -z inside the box x/y +-size/2, z from -depth to 0
// about the position. Sphere (2): away from the centre (negative strength: towards it), full
// strength within farRange, fading to nearRange. Cylinder (4): away from the axis (the
// matrix's y) within +-height/2, with the sphere's radial fall-off. `vel` moves 1% of the way
// to the push per frame (m_dt of the engine); noise adds the Perlin turbulence.
// The fall-off clamps cannot run (dead=): f = (out2 - r2) / (out2 - in2) is reached only with
// in2 <= r2 <= out2 (a NaN takes neither clamp), and IEEE subtraction is monotonic, so
// 0 <= out2 - r2 <= out2 - in2 and f is in [0, 1] or NaN.
// PON_TEST: conv=thiscall this=ptr args=ptr,float,{0x3F800000|0x3FB33333|0xBF000000|0},ptr,int,{0xFFFFFFFF|0x400|6|1},{1|0|1} ret=int
// PON_TEST: use=warp,point seeds=2000 dead=0x00135DEB-0x00135DEE dead=0x00135DFD dead=0x00136095-0x00136098 dead=0x001360A7 poke=0x40300100:{0x3F800000|0} poke=0x40300104:{0xC0000000|0x3E99999A} poke=0x40300108:{0x40A00000|0}
PON_FUNC(0x00135C51) s32 SpaceWarp::Apply(const Vec3* p, f32, f32 scale, Vec3* vel, s32, u32 mask, s32 noise) {
    s32 result = 0;
    if (flags & 0x1800)
        return 0;
    if ((s32)(age + 0.5f) < def->delay)
        return 0;
    u32 dflags = def->flags;
    if ((mask & dflags) == 0)
        return 0;
    f32 s = strength * scale;
    if (dflags & 4) {
        f32 dx = p->x - pos.x;
        f32 dy = p->y - pos.y;
        f32 dz = p->z - pos.z;
        const f32* m = matrix->m;
        Vec3 v;
        v.x = (m[2] * dz + m[1] * dy) + m[0] * dx + pos.x - pos.x;
        f32 y = (m[6] * dz + m[5] * dy) + m[4] * dx + pos.y - pos.y;
        v.z = (m[10] * dz + m[9] * dy) + m[8] * dx + pos.z - pos.z;
        f32 h = size[1] * 0.5f;
        if (!(y > 0.0f - h) || !(h > y))
            goto done;
        f32 r2 = v.z * v.z + v.x * v.x;
        f32 in2 = farRange * farRange;
        f32 out2 = nearRange * nearRange;
        if (!(in2 > r2)) {
            if (r2 > out2)
                goto done;
            f32 f = (out2 - r2) / (out2 - in2);
            if (0.0f > f)
                f = 0.0f;
            else if (f > 1.0f)
                f = 1.0f;
            s = f * s;
        }
        if (s == 0.0f)
            goto done;
        v.y = 0.0f;
        v.Normalize_00023E46();
        {
            const f32* m2 = matrix->m;
            f32 X = v.x * s, Y = v.y * s, Z = v.z * s;
            f32 tx = (m2[8] * Z + m2[4] * Y) + m2[0] * X;
            f32 ty = (m2[9] * Z + m2[1] * X) + m2[5] * Y;
            f32 tz = (m2[10] * Z + m2[2] * X) + m2[6] * Y;
            f32 dt = g_spaceWarps_0030F890->m_dt;
            vel->x = vel->x + (tx - vel->x) * 0.01f * dt;
            vel->y = vel->y + (ty - vel->y) * 0.01f * dt;
            vel->z = vel->z + (tz - vel->z) * 0.01f * dt;
        }
        if (noiseAmp != 0.0f && noise != 0) {
            f32 n0 = g_pfxPerlin_0030F898->Noise1(noiseFreq[0] * noiseTime);
            f32 n2 = g_pfxPerlin_0030F898->Noise1(noiseFreq[2] * noiseTime);
            const f32* m2 = matrix->m;
            f32 tx = (m2[8] * n2 + m2[0] * n0) + m2[4] * 0.0f;
            f32 ty = (m2[9] * n2 + m2[1] * n0) + m2[5] * 0.0f;
            f32 tz = (m2[10] * n2 + m2[2] * n0) + m2[6] * 0.0f;
            f32 k = g_spaceWarps_0030F890->m_dt * noiseAmp;
            vel->x = k * tx + vel->x;
            vel->y = k * ty + vel->y;
            vel->z = k * tz + vel->z;
        }
    } else if (dflags & 2) {
        Vec3 v;
        v.x = p->x - pos.x;
        v.z = p->z - pos.z;
        v.y = p->y - pos.y;
        f32 r2 = (v.z * v.z + v.y * v.y) + v.x * v.x;
        f32 in2 = farRange * farRange;
        f32 out2 = nearRange * nearRange;
        if (!(in2 > r2)) {
            if (r2 > out2)
                goto done;
            f32 f = (out2 - r2) / (out2 - in2);
            if (0.0f > f)
                f = 0.0f;
            else if (f > 1.0f)
                f = 1.0f;
            s = f * s;
        }
        if (s == 0.0f)
            goto done;
        v.Normalize_00023E46();
        {
            f32 dt = g_spaceWarps_0030F890->m_dt;
            vel->x = vel->x + (v.x * s - vel->x) * 0.01f * dt;
            vel->y = vel->y + (v.y * s - vel->y) * 0.01f * dt;
            vel->z = vel->z + (v.z * s - vel->z) * 0.01f * dt;
        }
        if (noiseAmp != 0.0f && noise != 0) {
            f32 n0 = g_pfxPerlin_0030F898->Noise1(noiseFreq[0] * noiseTime);
            f32 n1 = g_pfxPerlin_0030F898->Noise1(noiseFreq[1] * noiseTime);
            f32 n2 = g_pfxPerlin_0030F898->Noise1(noiseFreq[2] * noiseTime);
            f32 k = g_spaceWarps_0030F890->m_dt * noiseAmp;
            vel->x = k * n0 + vel->x;
            vel->y = k * n1 + vel->y;
            vel->z = k * n2 + vel->z;
        }
    } else if (dflags & 1) {
        if (s == 0.0f)
            goto done;
        f32 hx = size[0] * 0.5f;
        f32 hy = size[1] * 0.5f;
        f32 dy = p->y - pos.y;
        f32 dz = p->z - pos.z;
        f32 zmin = pos.z - size[2];
        f32 dx = p->x - pos.x;
        f32 xmin = pos.x - hx;
        f32 xmax = hx + pos.x;
        f32 ymin = pos.y - hy;
        f32 ymax = hy + pos.y;
        const f32* m = matrix->m;
        f32 X = ((m[1] * dy + m[2] * dz) + m[0] * dx) + pos.x;
        f32 Y = ((m[4] * dx + m[6] * dz) + m[5] * dy) + pos.y;
        f32 Z = ((m[9] * dy + m[10] * dz) + m[8] * dx) + pos.z;
        if (!(X >= xmin) || !(xmax >= X) || !(Y >= ymin) || !(ymax >= Y) || !(Z >= zmin) || !(pos.z >= Z))
            goto done;
        {
            f32 ns = 0.0f - s;
            f32 tx = (m[8] * ns + m[0] * 0.0f) + m[4] * 0.0f;
            f32 ty = (m[9] * ns + m[1] * 0.0f) + m[5] * 0.0f;
            f32 tz = (m[10] * ns + m[6] * 0.0f) + m[2] * 0.0f;
            f32 dt = g_spaceWarps_0030F890->m_dt;
            vel->x = vel->x + (tx - vel->x) * 0.01f * dt;
            vel->y = vel->y + (ty - vel->y) * 0.01f * dt;
            vel->z = vel->z + (tz - vel->z) * 0.01f * dt;
        }
        if (noiseAmp != 0.0f && noise != 0) {
            f32 n0 = g_pfxPerlin_0030F898->Noise1(noiseFreq[0] * noiseTime);
            f32 n1 = g_pfxPerlin_0030F898->Noise1(noiseFreq[1] * noiseTime);
            f32 n2 = g_pfxPerlin_0030F898->Noise1(noiseFreq[2] * noiseTime);
            const f32* m2 = matrix->m;
            f32 tx = (m2[8] * n2 + m2[4] * n1) + m2[0] * n0;
            f32 ty = (m2[9] * n2 + m2[1] * n0) + m2[5] * n1;
            f32 tz = (m2[10] * n2 + m2[2] * n0) + m2[6] * n1;
            f32 k = g_spaceWarps_0030F890->m_dt * noiseAmp;
            vel->x = k * tx + vel->x;
            vel->y = k * ty + vel->y;
            vel->z = k * tz + vel->z;
        }
    } else {
        goto done;
    }
    result = 1;
done:
    noiseTime = noiseSpeed + noiseTime;
    return result;
}

// The SpaceWarpEffect's query: every warp applied to `vel`, the results or'ed.
// PON_TEST: conv=thiscall this=ptr args=ptr,float,float,ptr,int,int,int ret=int
// PON_TEST: poke=0x4F00010C:{0|0x40500000} poke=0x4050006C:{0|0x40510000} poke=0x4051006C:0 stub=0x00135C51:{0|1|2|0x80}
PON_FUNC(0x00136580) s32 SpaceWarpEffect::Apply(const Vec3* pos, f32 a2, f32 scale, Vec3* vel, s32 a5, u32 mask,
                                                s32 noise) {
    s32 result = 0;
    for (SpaceWarp* w = m_warps; w != NULL; w = w->next)
        result |= w->Apply(pos, a2, scale, vel, a5, mask, noise);
    return result;
}

// The warp's force at `pos` (* 100) for the bodies in its phantom (no easing, no frame time).
// The box pushes along -z in its own frame (InvTransformed), with the fall-off between
// farRange and nearRange measured in 1/100 of the depth.
// The fall-off clamps cannot run, as in Apply (dead=).
// PON_TEST: conv=thiscall this=ptr args=ptr,ptr,{1|0|1} ret=int use=warp,point seeds=2000 dead=0x0013678E-0x00136791 dead=0x001367A0 dead=0x001369F3-0x001369F6 dead=0x00136A05
// PON_TEST: execute=0x001134DC,0x0002DFFA poke=0x40100100:{0x3F800000|0x7FC00000} poke=0x40100104:{0xC0000000|0x3E99999A} poke=0x40100108:{0x40A00000|0}
PON_FUNC(0x001365C2) s32 SpaceWarp::GetForce(const Vec3* p, Vec3* out, s32 noise) {
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    s32 result = 0;
    if (flags & 0x1800)
        return 0;
    if (nearRange - farRange < -0.0001f)
        RimTrace("Invalid fall off (farRange > nearRange) for space warp.\n");
    if ((s32)(age + 0.5f) < def->delay)
        return 0;
    u32 dflags = def->flags;
    f32 s = strength * 100.0f;
    if (dflags & 4) {
        f32 dx = p->x - pos.x;
        f32 dy = p->y - pos.y;
        f32 dz = p->z - pos.z;
        const f32* m = matrix->m;
        Vec3 v;
        v.x = (m[2] * dz + m[1] * dy) + m[0] * dx + pos.x - pos.x;
        f32 y = (m[6] * dz + m[5] * dy) + m[4] * dx + pos.y - pos.y;
        v.z = (m[10] * dz + m[9] * dy) + m[8] * dx + pos.z - pos.z;
        f32 h = size[1] * 0.5f;
        if (!(y > 0.0f - h) || !(h > y))
            goto done;
        f32 r2 = v.z * v.z + v.x * v.x;
        f32 in2 = farRange * farRange;
        f32 out2 = nearRange * nearRange;
        if (!(in2 > r2)) {
            if (r2 > out2)
                goto done;
            f32 f = (out2 - r2) / (out2 - in2);
            if (0.0f > f)
                f = 0.0f;
            else if (f > 1.0f)
                f = 1.0f;
            s = f * s;
        }
        if (s == 0.0f)
            goto done;
        v.y = 0.0f;
        v.Normalize_00023E46();
        {
            const f32* m2 = matrix->m;
            f32 X = v.x * s, Y = v.y * s, Z = v.z * s;
            out->x = (m2[8] * Z + m2[4] * Y) + m2[0] * X;
            out->y = (m2[9] * Z + m2[1] * X) + m2[5] * Y;
            out->z = (m2[10] * Z + m2[2] * X) + m2[6] * Y;
        }
        if (noiseAmp != 0.0f && noise != 0) {
            f32 n0 = g_pfxPerlin_0030F898->Noise1(noiseFreq[0] * noiseTime);
            f32 n2 = g_pfxPerlin_0030F898->Noise1(noiseFreq[2] * noiseTime);
            const f32* m2 = matrix->m;
            f32 tx = (m2[8] * n2 + m2[0] * n0) + m2[4] * 0.0f;
            f32 ty = (m2[9] * n2 + m2[1] * n0) + m2[5] * 0.0f;
            f32 tz = (m2[10] * n2 + m2[2] * n0) + m2[6] * 0.0f;
            f32 k = noiseAmp;
            out->x = k * tx + out->x;
            out->y = k * ty + out->y;
            out->z = k * tz + out->z;
        }
    } else if (dflags & 2) {
        Vec3 v;
        v.x = p->x - pos.x;
        v.z = p->z - pos.z;
        v.y = p->y - pos.y;
        f32 r2 = (v.z * v.z + v.y * v.y) + v.x * v.x;
        f32 in2 = farRange * farRange;
        f32 out2 = nearRange * nearRange;
        if (!(in2 > r2)) {
            if (r2 > out2)
                goto done;
            f32 f = (out2 - r2) / (out2 - in2);
            if (0.0f > f)
                f = 0.0f;
            else if (f > 1.0f)
                f = 1.0f;
            s = f * s;
        }
        if (s == 0.0f)
            goto done;
        v.Normalize_00023E46();
        out->x = v.x * s;
        out->y = v.y * s;
        out->z = v.z * s;
        if (noiseAmp != 0.0f && noise != 0) {
            f32 n0 = g_pfxPerlin_0030F898->Noise1(noiseFreq[0] * noiseTime);
            f32 n1 = g_pfxPerlin_0030F898->Noise1(noiseFreq[1] * noiseTime);
            f32 n2 = g_pfxPerlin_0030F898->Noise1(noiseFreq[2] * noiseTime);
            f32 k = noiseAmp;
            out->x = k * n0 + out->x;
            out->y = k * n1 + out->y;
            out->z = k * n2 + out->z;
        }
    } else if (dflags & 1) {
        if (s == 0.0f)
            goto done;
        Vec3 lo, hi;
        lo.x = size[0] * -0.5f;
        lo.y = size[1] * -0.5f;
        lo.z = size[2] * Sw_MinusOne();
        hi.x = size[0] * 0.5f;
        hi.y = size[1] * 0.5f;
        Vec3 l = matrix->InvTransformed(p);
        if (!(l.x >= lo.x) || !(hi.x >= l.x) || !(l.y >= lo.y) || !(hi.y >= l.y) || !(l.z >= lo.z) || !(0.0f >= l.z))
            goto done;
        f32 d = l.z * -100.0f / size[2];
        f32 f = 1.0f;
        if (d > nearRange)
            f = 0.0f;
        else if (d > farRange)
            f = (nearRange - d) / (nearRange - farRange);
        f32 k = f * s * Sw_MinusOne();
        const f32* m = matrix->m;
        Vec3 r;
        r.x = k * m[8];
        r.y = m[9] * k;
        r.z = m[10] * k;
        if (noiseAmp != 0.0f && noise != 0) {
            Vec3 n;
            n.x = (f32)(g_pfxPerlin_0030F898->Noise1(noiseFreq[0] * noiseTime) * noiseAmp);
            n.y = (f32)(g_pfxPerlin_0030F898->Noise1(noiseFreq[1] * noiseTime) * noiseAmp);
            n.z = (f32)(g_pfxPerlin_0030F898->Noise1(noiseFreq[2] * noiseTime) * noiseAmp);
            Vec3 t;
            const Vec3* tn = matrix->InvTransform_0002DFFA(&t, &n);
            r.x = r.x + tn->x;
            r.y = r.y + tn->y;
            r.z = r.z + tn->z;
        }
        out->y = r.y;
        out->x = r.x;
        out->z = r.z;
    } else {
        goto done;
    }
    result = 1;
done:
    noiseTime = noiseSpeed + noiseTime;
    return result;
}

// ---- the engine ------------------------------------------------------------------------
// PON_TEST: conv=thiscall this=ptr ret=ptr
PON_FUNC(0x00136DA1) SpaceWarpEffect::SpaceWarpEffect() {
    m_warps = NULL;
    m_numActive = 0;
}

// The particle counters of the ParticleEffect (+0x30 .. +0x40): warps updated, warps active,
// particles tested, particles pushed, noise samples.
static inline s32* Sw_Counters(ParticleEffect* pe) {
    return pe->m_30;
}

// Hit tests of an emitter (its position, grown by its definition's radius * 100) against a
// warp, with the shape tests of the warp. The cylinder's distance to its caps is computed the
// wrong way round (inside the height it is measured to a cap; outside it is 0), as in the
// original.
static inline bool Sw_EmitterNearCylinder(const SpaceWarp* w, const PfxEmitter* e, f32 radius) {
    const f32* m = w->matrix->m;
    f32 dy = e->pos[1] - w->pos.y;
    f32 dz = e->pos[2] - w->pos.z;
    f32 dx = e->pos[0] - w->pos.x;
    f32 X = (m[2] * dz + m[1] * dy) + m[0] * dx + w->pos.x - w->pos.x;
    f32 Y = (m[6] * dz + m[5] * dy) + m[4] * dx + w->pos.y - w->pos.y;
    f32 Z = (m[10] * dz + m[9] * dy) + m[8] * dx + w->pos.z - w->pos.z;
    f32 h = w->size[1] * 0.5f;
    f32 d2 = 0.0f;
    if (h > Y) {
        f32 t = Y - h;
        d2 = t * t;
    } else {
        f32 nh = 0.0f - h;
        if (Y > nh) {
            f32 t = Y - nh;
            d2 = t * t;
        }
    }
    if (!(radius * radius > d2))
        return false;
    f32 rr = w->nearRange + radius;
    return rr * rr > Z * Z + X * X;
}

static inline bool Sw_EmitterNearSphere(const SpaceWarp* w, const PfxEmitter* e, f32 radius) {
    f32 dz = e->pos[2] - w->pos.z;
    f32 dy = e->pos[1] - w->pos.y;
    f32 dx = e->pos[0] - w->pos.x;
    f32 rr = w->nearRange + radius;
    return rr * rr > (dz * dz + dy * dy) + dx * dx;
}

static inline bool Sw_EmitterNearBox(const SpaceWarp* w, const PfxEmitter* e, f32 radius) {
    const f32* m = w->matrix->m;
    f32 hx = w->size[0] * 0.5f;
    f32 hy = w->size[1] * 0.5f;
    f32 dx = e->pos[0] - w->pos.x;
    f32 zmin = w->pos.z - w->size[2];
    f32 xmin = w->pos.x - hx;
    f32 xmax = hx + w->pos.x;
    f32 ymin = w->pos.y - hy;
    f32 ymax = hy + w->pos.y;
    f32 dy = e->pos[1] - w->pos.y;
    f32 dz = e->pos[2] - w->pos.z;
    f32 X = ((m[2] * dz + m[1] * dy) + m[0] * dx) + w->pos.x;
    f32 Y = ((m[6] * dz + m[5] * dy) + m[4] * dx) + w->pos.y;
    f32 Z = ((m[10] * dz + m[9] * dy) + m[8] * dx) + w->pos.z;
    f32 d2 = 0.0f;
    if (xmin > X) {
        f32 t = X - xmin;
        d2 = t * t;
    } else if (X > xmax) {
        f32 t = X - xmax;
        d2 = t * t;
    }
    if (ymin > Y) {
        f32 t = Y - ymin;
        d2 = t * t + d2;
    } else if (Y > ymax) {
        f32 t = Y - ymax;
        d2 = t * t + d2;
    }
    if (zmin > Z) {
        f32 t = Z - zmin;
        d2 = t * t + d2;
    } else if (Z > w->pos.z) {
        f32 t = Z - w->pos.z;
        d2 = t * t + d2;
    }
    return radius * radius > d2;
}

// Pushes one particle (alive, not pinned: m_73 == 0) by the warp; `s` is the warp's strength
// times the emitter definition's scale. Spheres with flag 0x20 and a pulling strength kill a
// particle whose position and previous position lie on opposite sides of the centre on all
// three axes.
static inline void Sw_PushParticle(SpaceWarp* w, PfxParticle* p, f32 s, f32 dt, s32* counters) {
    if ((w->def->flags & 0x20) && (w->def->flags & 2) && 0.0f > s) {
        f32 a = 0.0f, b = 0.0f, c = 0.0f;
        f32 dx = p->pos[0] - w->pos.x;
        f32 dy = p->pos[1] - w->pos.y;
        f32 dz = p->pos[2] - w->pos.z;
        f32 px = p->startPos[0] - w->pos.x;
        f32 py = p->startPos[1] - w->pos.y;
        f32 pz = p->startPos[2] - w->pos.z;
        if (0.0f > dx)
            a = 1.0f;
        if (0.0f > dy)
            b = 1.0f;
        if (0.0f > dz)
            c = 1.0f;
        f32 a2 = 0.0f, b2 = 0.0f, c2 = 0.0f;
        if (0.0f > px)
            a2 = 1.0f;
        if (0.0f > py)
            b2 = 1.0f;
        if (0.0f > pz)
            c2 = 1.0f;
        if (a != a2 && b != b2 && c != c2)
            p->life = 0.0f;
    }
    if (!(p->life > 0.0f))
        return;
    u32 dflags = w->def->flags;
    if (dflags & 4) {
        f32 dy = p->pos[1] - w->pos.y;
        f32 dz = p->pos[2] - w->pos.z;
        f32 dx = p->pos[0] - w->pos.x;
        const f32* m = w->matrix->m;
        Vec3 v;
        v.x = (m[2] * dz + m[1] * dy) + m[0] * dx + w->pos.x - w->pos.x;
        f32 y = (m[6] * dz + m[5] * dy) + m[4] * dx + w->pos.y - w->pos.y;
        v.z = (m[10] * dz + m[9] * dy) + m[8] * dx + w->pos.z - w->pos.z;
        f32 h = w->size[1] * 0.5f;
        if (!(y > 0.0f - h) || !(h > y))
            return;
        f32 r2 = v.z * v.z + v.x * v.x;
        f32 in2 = w->farRange * w->farRange;
        f32 out2 = w->nearRange * w->nearRange;
        if (!(in2 > r2)) {
            if (r2 > out2)
                return;
            f32 f = (out2 - r2) / (out2 - in2);
            if (0.0f > f)
                f = 0.0f;
            else if (f > 1.0f)
                f = 1.0f;
            s = f * s;
        }
        if (s == 0.0f)
            return;
        counters[3]++;
        v.y = 0.0f;
        v.Normalize_00023E46();
        const f32* m2 = w->matrix->m;
        f32 X = v.x * s, Y = v.y * s, Z = v.z * s;
        f32 tx = (m2[8] * Z + m2[4] * Y) + m2[0] * X;
        f32 ty = (m2[9] * Z + m2[1] * X) + m2[5] * Y;
        f32 tz = (m2[10] * Z + m2[2] * X) + m2[6] * Y;
        p->vel[0] = (tx - p->vel[0]) * 0.01f * dt + p->vel[0];
        p->vel[1] = (ty - p->vel[1]) * 0.01f * dt + p->vel[1];
        p->vel[2] = (tz - p->vel[2]) * 0.01f * dt + p->vel[2];
        p->flags70 |= 4;
        p->m_72 = w->def->particleMode;
        if (w->noiseAmp != 0.0f) {
            f32 n0 = g_pfxPerlin_0030F898->Noise1(w->noiseFreq[0] * w->noiseTime);
            f32 n2 = g_pfxPerlin_0030F898->Noise1(w->noiseFreq[2] * w->noiseTime);
            counters[4] += 2;
            const f32* m3 = w->matrix->m;
            f32 nx = (m3[8] * n2 + m3[4] * 0.0f) + m3[0] * n0;
            f32 ny = (m3[9] * n2 + m3[1] * n0) + m3[5] * 0.0f;
            f32 nz = (m3[10] * n2 + m3[2] * n0) + m3[6] * 0.0f;
            f32 k = w->noiseAmp * dt;
            p->vel[0] = k * nx + p->vel[0];
            p->vel[1] = k * ny + p->vel[1];
            p->vel[2] = k * nz + p->vel[2];
        }
    } else if (dflags & 2) {
        Vec3 v;
        v.y = p->pos[1] - w->pos.y;
        v.z = p->pos[2] - w->pos.z;
        v.x = p->pos[0] - w->pos.x;
        f32 r2 = (v.z * v.z + v.y * v.y) + v.x * v.x;
        f32 in2 = w->farRange * w->farRange;
        f32 out2 = w->nearRange * w->nearRange;
        if (!(in2 > r2)) {
            if (r2 > out2)
                return;
            f32 f = (out2 - r2) / (out2 - in2);
            if (0.0f > f)
                f = 0.0f;
            else if (f > 1.0f)
                f = 1.0f;
            s = f * s;
        }
        if (s == 0.0f)
            return;
        counters[3]++;
        v.Normalize_00023E46();
        p->vel[0] = (v.x * s - p->vel[0]) * 0.01f * dt + p->vel[0];
        p->vel[1] = (v.y * s - p->vel[1]) * 0.01f * dt + p->vel[1];
        p->vel[2] = (v.z * s - p->vel[2]) * 0.01f * dt + p->vel[2];
        p->flags70 |= 4;
        p->m_72 = w->def->particleMode;
        if (w->noiseAmp != 0.0f) {
            f32 n0 = g_pfxPerlin_0030F898->Noise1(w->noiseFreq[0] * w->noiseTime);
            f32 n1 = g_pfxPerlin_0030F898->Noise1(w->noiseFreq[1] * w->noiseTime);
            f32 n2 = g_pfxPerlin_0030F898->Noise1(w->noiseFreq[2] * w->noiseTime);
            counters[4] += 3;
            f32 k = w->noiseAmp * dt;
            p->vel[0] = k * n0 + p->vel[0];
            p->vel[1] = k * n1 + p->vel[1];
            p->vel[2] = k * n2 + p->vel[2];
        }
    } else if (dflags & 1) {
        if (s == 0.0f)
            return;
        f32 hx = w->size[0] * 0.5f;
        f32 hy = w->size[1] * 0.5f;
        f32 ymin = w->pos.y - hy;
        f32 ymax = hy + w->pos.y;
        f32 zmin = w->pos.z - w->size[2];
        f32 xmin = w->pos.x - hx;
        f32 xmax = hx + w->pos.x;
        f32 dx = p->pos[0] - w->pos.x;
        f32 dy = p->pos[1] - w->pos.y;
        f32 dz = p->pos[2] - w->pos.z;
        const f32* m = w->matrix->m;
        f32 X = ((m[2] * dz + m[1] * dy) + dx * m[0]) + w->pos.x;
        f32 Y = ((m[6] * dz + m[5] * dy) + m[4] * dx) + w->pos.y;
        f32 Z = ((m[10] * dz + m[9] * dy) + m[8] * dx) + w->pos.z;
        if (!(X >= xmin) || !(xmax >= X) || !(Y >= ymin) || !(ymax >= Y) || !(Z >= zmin) || !(w->pos.z >= Z))
            return;
        counters[3]++;
        const f32* m2 = w->matrix->m;
        f32 ns = 0.0f - s;
        f32 tx = (m2[8] * ns + m2[4] * 0.0f) + m2[0] * 0.0f;
        f32 ty = (m2[9] * ns + m2[5] * 0.0f) + m2[1] * 0.0f;
        f32 tz = (m2[10] * ns + m2[6] * 0.0f) + m2[2] * 0.0f;
        p->vel[0] = (tx - p->vel[0]) * 0.01f * dt + p->vel[0];
        p->vel[1] = (ty - p->vel[1]) * 0.01f * dt + p->vel[1];
        p->vel[2] = (tz - p->vel[2]) * 0.01f * dt + p->vel[2];
        p->flags70 |= 4;
        p->m_72 = w->def->particleMode;
        if (w->noiseAmp != 0.0f) {
            f32 n0 = g_pfxPerlin_0030F898->Noise1(w->noiseFreq[0] * w->noiseTime);
            f32 n1 = g_pfxPerlin_0030F898->Noise1(w->noiseFreq[1] * w->noiseTime);
            f32 n2 = g_pfxPerlin_0030F898->Noise1(w->noiseFreq[2] * w->noiseTime);
            counters[4] += 3;
            const f32* m3 = w->matrix->m;
            f32 nx = (m3[8] * n2 + m3[4] * n1) + m3[0] * n0;
            f32 ny = (m3[9] * n2 + m3[1] * n0) + m3[5] * n1;
            f32 nz = (m3[10] * n2 + m3[2] * n0) + m3[6] * n1;
            f32 k = w->noiseAmp * dt;
            p->vel[0] = k * nx + p->vel[0];
            p->vel[1] = k * ny + p->vel[1];
            p->vel[2] = k * nz + p->vel[2];
        }
    }
}

// The update. Warps whose creator's state disables them (or with 0x800 / 0x1000) are skipped
// while persistent, else re-enabled; a warp past its delay counts as active, advances its noise
// phase, moves its phantom and, with flag 0x80, pushes the particles of every emitter near it
// (emitters whose definition has a warp scale and that are not hidden by flags130 0x200000);
// expired warps are renewed when persistent (and processed again at once) or removed.
// "emitters": two emitters (the second hidden for some seeds) with three particles; their
// definitions 0x40D00000 / 0x40D10000 (warp scale, radius).
// PON_FIXTURE emitters: stub=0x001305F3:{0x40C00000|0x40C00000|0x40C00000|0} poke=0x40C00170:{0x40C10000|0} poke=0x40C10170:0 poke=0x40C00130:0 poke=0x40C10130:{0|0x200000}
// PON_FIXTURE emitters: poke=0x40C00114:0x40D00000 poke=0x40C10114:0x40D10000 poke=0x40D00034:{0x64|0x9C|0|0x32} poke=0x40D10034:{0x64|0xCE} poke=0x40D00160:{0x3D4CCCCD|0x3C23D70A|0x3E99999A} poke=0x40D10160:{0x3C23D70A|0x3E19999A}
// PON_FIXTURE emitters: poke=0x40C00000:{0x3F800000|0x41200000|0xC1800000} poke=0x40C00004:{0x40000000|0xBF800000|0x41F00000} poke=0x40C00008:{0xC0400000|0x40800000|0}
// PON_FIXTURE emitters: poke=0x40C10000:{0x40400000|0xC1200000} poke=0x40C10004:{0x3F000000|0x40A00000} poke=0x40C10008:{0|0xC1100000}
// PON_FIXTURE emitters: poke=0x40C0016C:{0x40E00000|0x40E00000|0} poke=0x40C1016C:0x40E00200
// PON_FIXTURE emitters: poke=0x40E00084:0x40E00100 poke=0x40E00184:0x40E00200 poke=0x40E00284:0
// PON_FIXTURE emitters: poke=0x40E00073:{0|0|0x101} poke=0x40E00173:{0|0|0|0x100} poke=0x40E00273:0 poke=0x40E00064:{0x41200000|0|0x3F000000} poke=0x40E00164:{0x41200000|0xBF800000} poke=0x40E00264:0x41200000
// PON_FIXTURE emitters: poke=0x40E00004:{0x40400000|0xC0000000|0x3F000000|0x41100000|0x3F8CCCCD} poke=0x40E00008:{0x3F800000|0xC0400000|0x40A00000|0x3FD9999A} poke=0x40E0000C:{0xC0A00000|0x40800000|0|0xBF800000|0xC0866666}
// PON_FIXTURE emitters: poke=0x40E00104:{0x3F800000|0x40B00000|0xC0A00000} poke=0x40E00108:{0xBF800000|0x40C00000|0xC0C00000} poke=0x40E0010C:{0x40000000|0xC0E00000|0x40E00000}
// PON_FIXTURE emitters: poke=0x40E00204:{0x3E800000|0xC1000000} poke=0x40E00208:{0|0x40400000} poke=0x40E0020C:{0xBF800000|0x40000000}
// PON_FIXTURE emitters: poke=0x40E00190:{0xC0A00000|0x40A00000} poke=0x40E00194:{0x40C00000|0xC0C00000} poke=0x40E00198:{0xC0E00000|0x40E00000}
// PON_FIXTURE emitters: poke=0x40E00090:{0xC0400000|0x40000000} poke=0x40E00094:{0x3F800000|0xC0000000} poke=0x40E00098:{0x40A00000|0xBF800000}
// PON_FIXTURE emitters: poke=0x40E00010:{0x3F800000|0|0} poke=0x40E00014:{0|0x3E99999A|0} poke=0x40E00018:{0x40A00000|0|0}
// PON_FIXTURE emitters: poke=0x40E00110:{0|0xBF000000} poke=0x40E00114:{0|0x3DCCCCCD} poke=0x40E00118:0 poke=0x40E00210:0 poke=0x40E00214:{0|0x40400000} poke=0x40E00218:0
// "warpA" / "warpB": the warps 0x41000100 and 0x40F00000 of the engine `this` (as "warp", with
// the matrix 0x41100000 and the definition 0x41200000), their creators' handles (0x41300000 /
// 0x41300200) and state word (0x41300100), persistence and pause flags, phantoms; the
// definition's flags with 0x80 / 0x2100, life, spread, delay and particle mode.
// PON_FIXTURE warpA: poke=0x41000104:{0x00000000|0x3FAF5C29} poke=0x41000108:{0x00000000|0x40070A3D} poke=0x4100010C:{0x00000000|0xC0447AE1} poke=0x41000110:0x41100000
// PON_FIXTURE warpA: poke=0x41100000:{0x3F800000|0x3F800000|0x3F800000|0x3F19999A|0x3F350481} poke=0x41100004:{0x00000000|0x00000000|0x00000000|0xBF4CCCCD|0x3DE147AE}
// PON_FIXTURE warpA: poke=0x41100008:{0x00000000|0x00000000|0x00000000|0x3F19999A|0xBF350481} poke=0x41100010:{0x00000000|0x00000000|0x00000000|0x3F4CCCCD|0x3E051EB8}
// PON_FIXTURE warpA: poke=0x41100014:{0x3F800000|0x3F800000|0x3F800000|0x3F19999A|0x3F7851EC} poke=0x41100018:{0x00000000|0x00000000|0x00000000|0x3E99999A|0xBDE147AE}
// PON_FIXTURE warpA: poke=0x41100020:{0x00000000|0x00000000|0x00000000|0x3F19999A|0x3F350481} poke=0x41100024:{0x00000000|0x00000000|0x00000000|0x3E99999A|0xBE2E147B}
// PON_FIXTURE warpA: poke=0x41100028:{0x3F800000|0x3F800000|0x3F800000|0xBF4CCCCD|0x3F350481} poke=0x41000158:{0x41200000|0x00000000|0xBF800000}
// PON_FIXTURE warpA: poke=0x4100015C:{0x40200000|0xC0400000|0x00000000|0x3DCCCCCD} poke=0x41000160:{0x41266666|0x00000000|0x40600000|0x3F000000} poke=0x41000164:0x41200000
// PON_FIXTURE warpA: poke=0x41000170:{0x3F800000|0xBF19999A} poke=0x41000174:{0x3E99999A|0x00000000} poke=0x41000178:{0xBF4CCCCD|0x3F000000} poke=0x41000180:{0x40200000|0x3DCCCCCD}
// PON_FIXTURE warpA: poke=0x41000184:{0x3E4CCCCD|0x3F800000} poke=0x41000188:{0x00000000|0x3F000000|0xC0000000} poke=0x41000198:{0x40000000|0x00000000|0x3F000000|0x41100000}
// PON_FIXTURE warpA: poke=0x4100019C:{0x41100000|0x40800000|0x41700000|0x40000000} poke=0x410001A0:{0x41000000|0x40400000} poke=0x410001A4:{0x40C00000|0x41A00000}
// PON_FIXTURE warpA: poke=0x410001A8:{0x40A00000|0x41400000}
// PON_FIXTURE warpB: poke=0x40F00004:{0x00000000|0x3FAF5C29} poke=0x40F00008:{0x00000000|0x40070A3D} poke=0x40F0000C:{0x00000000|0xC0447AE1} poke=0x40F00010:0x41100000
// PON_FIXTURE warpB: poke=0x40F00058:{0x41200000|0x00000000|0xBF800000} poke=0x40F0005C:{0x40200000|0xC0400000|0x00000000|0x3DCCCCCD}
// PON_FIXTURE warpB: poke=0x40F00060:{0x41266666|0x00000000|0x40600000|0x3F000000} poke=0x40F00064:0x41200000 poke=0x40F00070:{0x3F800000|0xBF19999A} poke=0x40F00074:{0x3E99999A|0x00000000}
// PON_FIXTURE warpB: poke=0x40F00078:{0xBF4CCCCD|0x3F000000} poke=0x40F00080:{0x40200000|0x3DCCCCCD} poke=0x40F00084:{0x3E4CCCCD|0x3F800000}
// PON_FIXTURE warpB: poke=0x40F00088:{0x00000000|0x3F000000|0xC0000000} poke=0x40F00098:{0x40000000|0x00000000|0x3F000000|0x41100000}
// PON_FIXTURE warpB: poke=0x40F0009C:{0x41100000|0x40800000|0x41700000|0x40000000} poke=0x40F000A0:{0x41000000|0x40400000} poke=0x40F000A4:{0x40C00000|0x41A00000}
// PON_FIXTURE warpB: poke=0x40F000A8:{0x40A00000|0x41400000}
// PON_FIXTURE warps: use=warpA,warpB,emitters poke=0x4F00010C:0x41000100 poke=0x4100016C:{0x40F00000|0x40F00000|0} poke=0x40F0006C:0
// PON_FIXTURE warps: poke=0x41000100:{0|0x41300000} poke=0x41300000:{0x41000100|1} poke=0x41000168:{0|0|0x41300100} poke=0x41300100:{1|4|0|5}
// PON_FIXTURE warps: poke=0x410001AC:{0|0|0|0x40|0x840|0x1000} poke=0x410001B0:{0|0x40500000}
// PON_FIXTURE warps: poke=0x40F00000:{0|0x41300200} poke=0x41300200:{0x40F00000|0} poke=0x40F00068:{0|0x41300100} poke=0x40F000AC:{0|0x40|0x840|0x1000}
// PON_FIXTURE warps: poke=0x40F000B0:{0|0x40510000} poke=0x41200024:{0x81|0x82|0x84|0xA2|0x2182|0x2101|0x80|0x83|0xA2|0x84|0x2184|0x84|0xA2|0xA2} poke=0x41200038:{0x41200000|0x40000000}
// PON_FIXTURE warps: poke=0x412000A8:{0|7} poke=0x412000B0:{0|0|5|11} poke=0x412000C0:{0x0102|0x0201} poke=0x0030F898:0x40B00000
// PON_FIXTURE warps: stub=0x0012D4BA:{0|1|0x80000000|0xFFFFFFFF|0x12345678|0x7FFFFFFF} stub=0x001127C4:f{0.25|-0.7|0.3333333333|1.1|-0.123456789}
// PON_FIXTURE warps: execute=0x00023E46,0x0011012B deref=0x0010F4B1:2:64 stub=0x001357A8:this
// The fall-off clamps of the particle push cannot run, as in Apply (dead=).
// PON_TEST: conv=thiscall this=ptr args=int,bool,{0x3F800000|0x3F2AAAAB|0x40000000|0x3E99999A|0x3F333333|0x3F2AAAAB} ret=int use=warps seeds=1500 dead=0x001374B1-0x001374B4 dead=0x001374BB dead=0x00137736-0x00137739 dead=0x00137740
PON_FUNC(0x00136DB2) s32 SpaceWarpEffect::vf00(s32, u8, f32 dt) {
    ParticleEffect* pe = g_particleEffect_0030F894;
    s32* counters = Sw_Counters(pe);
    SpaceWarp* prev = NULL;
    SpaceWarp* w = m_warps;
    counters[0] = 0;
    m_numActive = 0;
    m_dt = dt;
    while (w != NULL) {
        w->flags &= ~0x1000u;
        if (w->state != NULL && ((*w->state & 4) || !(*w->state & 1)))
            w->flags |= 0x1000;
        if (w->flags & 0x1800) {
            if (w->flags & 0x40) {
                prev = w;
                w = w->next;
                continue;
            }
            w->flags &= ~0x1800u;
        }
        if (!(w->life > 0.0f)) {
            if (w->flags & 0x40) {
                w->life = w->def->life;
                if (w->def->lifeSpread != 0)
                    w->life = (f32)(Sw_Rand() * (x87)w->def->lifeSpread * 0x1p-32L + w->life);
                continue;
            }
            if (w->owner != NULL && *w->owner == w)
                *w->owner = NULL;
            w->owner = NULL;
            if (prev == NULL) {
                m_warps = w->next;
                delete w;
                w = m_warps;
            } else {
                prev->next = w->next;
                delete w;
                w = prev->next;
            }
            continue;
        }
        if ((s32)(w->age + 0.5f) >= w->def->delay) {
            m_numActive++;
            counters[0]++;
            counters[1]++;
            w->noisePhase = (f32)(Sw_Rand() * 0x1p-32L + w->noisePhase);
            w->noiseTime = w->noisePhase;
            if ((w->def->flags & 0x2100) && w->phantom != NULL) {
                Mat4 m(*w->matrix);
                World_UpdatePhantom_0010F4B1(g_gamePointers->collisionWorld, w, w->phantom, &m);
            }
            if (w->def->flags & 0x80) {
                for (PfxEmitter* e = g_particleEffect_0030F894->FirstEmitter(); e != NULL; e = e->next) {
                    if (e->flags130 & 0x200000)
                        continue;
                    if (Def_WarpScale(e->def) == 0)
                        continue;
                    f32 radius = e->def->radius * 100.0f;
                    u32 dflags = w->def->flags;
                    bool near_;
                    if (dflags & 4)
                        near_ = Sw_EmitterNearCylinder(w, e, radius);
                    else if (dflags & 2)
                        near_ = Sw_EmitterNearSphere(w, e, radius);
                    else if (dflags & 1)
                        near_ = Sw_EmitterNearBox(w, e, radius);
                    else
                        near_ = false;
                    if (!near_)
                        continue;
                    for (PfxParticle* p = e->particles; p != NULL; p = p->next) {
                        if (p->m_73 != 0)
                            continue;
                        counters[2]++;
                        f32 s = (f32)Def_WarpScale(e->def) * 0.01f * w->strength;
                        Sw_PushParticle(w, p, s, dt, counters);
                        w->noiseTime = w->noiseSpeed + w->noiseTime;
                    }
                }
            }
            w->life = w->life - dt;
        }
        w->age = dt + w->age;
        prev = w;
        w = w->next;
    }
    return 0;
}
