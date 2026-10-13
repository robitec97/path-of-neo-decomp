// ParticleEffect_part2.cpp - part 2 (0x0012FD07-0x001326BB) of the SoGlo particle
// effect TU (see ParticleEffect.h); merged into ParticleEffect.cpp at the end.
//
// ParticleEffect's virtual slots 1 and 4 and constructor, the emitter state
// helpers (random seeds, planes, position, matrix, scale, colour, stop), the
// particle initialisation (0x00130663) and the emitter's sound and attachment
// updates.
//
// Findings (for docs/findings/ParticleEffect.md):
// - observed: ParticleEffect (vftable 0x002A7790) is the engine object itself
//   (one instance behind 0x0030F894): +0x4C/+0x50 first/last emitter, +0x54/+0x58
//   free particles / pool; the constructor clears +0x10..+0x58 and sets +0x0C = 100.
//   Slots 2/3 are the folded `return 0` 0x000187A3 (config/symbols.d).
// - inferred: PfxEmitter is a running effect (SX2Game.h's SX2Effect, gameRimExeParticle.h's
//   RimParticleFx); PfxParticle is gameRimExeParticle.h's RimParticleEmitter.
// - observed: SetPos (0x00130131) adds the offsets only to unattached emitters (the
//   first component as pos + offset, the others offset + pos); attached ones
//   (flags124 0x800000) move their particles by the change (mode 2, or without a
//   matrix) or from prevMatrix space into the current matrix's.
// - observed: InitParticle (0x00130663, called once by vf00 at 0x00134FDE): random
//   values are the generator's u32 converted exactly on the x87 stack (+2^32 when
//   negative), times a range, times 2^-32 ([0, r)) or 2^-31 minus the range
//   ([-r, r)), rounded once; integer variants truncate with __ftol2. Position drift
//   (emitter +0x1B0) and velocity spread (def +0x1B8) per axis by flags128 bits
//   (3/6, 4/7, 5/8 and 12/15, 13/16, 14/17), normalised (0x100000 / 0x200000) with
//   random (0x800000 / 0x400000) or full length; a cone (def +0x134 roll / +0x138
//   angle in degrees, +0x13C speed) rebuilds the start velocity from the
//   1024-entry sine table (index = angle * 162.97466).
// - original quirks: the roll part of the cone rebuilds only x and y (z keeps the
//   elevation part's value) and reads the table at minus the truncated elevation
//   index; the particle's key block pointer (+0xDC) is cleared by the first memset
//   before it is tested, so a new "pKeyframeInf" block is always allocated (Stop
//   frees blocks before returning particles); +0x90..+0xDF is cleared twice.
// - harness: the sine table is zero in the image (filled at run time): fixture
//   "sintab" pokes the entries the acos stub values (0, 0.5, +-1, 100) reach. Spec
//   lists take numbers only (hex float constants). Mutants that fail: transform
//   sum associations (fixture "cancel": +-1e8 with 1 / 3), early float rounding of
//   the random ranges, life scale rounding, `0 - x` for -x, fabs, `>=` of the size
//   start, the owner test of Stop, the sqrt rounding point of the sound speed.
//   Equivalent survivors: `0 - (a + b) - c` for the plane distance; x87 vs float
//   rounding of the cone's random offsets and of the roll elevation, `>` for `>=`
//   in the 2*pi wrap (they only reach the result through truncated table indices,
//   never on a boundary with these inputs).
#include "ParticleEffect.h"

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include "unknown/VectorMath.h"
#include <pon/crt.h>

// ---- externals -------------------------------------------------------------------------
// The engine's random generator state (two 16-bit multiply-with-carry
// generators; part 1 owns the generator 0x0012D4BA).
extern u32 g_pfxSeedA_002D7D44;
extern u32 g_pfxSeedB_002D7D48;
PON_REF(0x002D7D44, &g_pfxSeedA_002D7D44);
PON_REF(0x002D7D48, &g_pfxSeedB_002D7D48);
// Part 1's emitter methods (declared in ParticleEffect.h).
PON_REF(0x0012D503, &PfxEmitter::Render);
PON_REF(0x0012D460, &PfxEmitter::RemoveParticle);
// Draws an emitter (another module, cdecl).
void Pfx_Draw_00167FF7(PfxEmitter* e);
PON_REF(0x00167FF7, &Pfx_Draw_00167FF7);
// A global flag (byte at 0x00326F4C): set = only emitters with flags130
// 0x08000000 update their render elements in vf01.
extern u8 g_pfx_00326F4C;
PON_REF(0x00326F4C, &g_pfx_00326F4C);
// Vec4 copy (VectorMath.h's Vec4::Copy_00038C0C; thiscall on the destination).
void __thiscall Pfx_Vec4Copy_00038C0C(f32* dst, const f32* src);
PON_REF(0x00038C0C, &Pfx_Vec4Copy_00038C0C);
// The NP3 sound engine (0x002EA6D8, created by 0x00022E10; FlightFight.cpp's
// FlySoundEngine). Positions are passed by value.
struct PfxSoundEngine {
    s32 Play_000CB7B3(s32 id, s32 kind, void (*callback)(s32, s32, s32, PfxEmitter*), PfxEmitter* user,
                      s32 a5, s32* handle);
    s32 Stop_000CB2B9(s32 handle, s32 kind, s32 a3, s32 a4, s32 a5);
    s32 Fn_000CABF9(s32 handle, s32 kind);
    void SetPosition_000CAF7C(s32 handle, s32 kind, f32 x, f32 y, f32 z);
};
PON_REF(0x000CB7B3, &PfxSoundEngine::Play_000CB7B3);
PON_REF(0x000CB2B9, &PfxSoundEngine::Stop_000CB2B9);
PON_REF(0x000CABF9, &PfxSoundEngine::Fn_000CABF9);
PON_REF(0x000CAF7C, &PfxSoundEngine::SetPosition_000CAF7C);
extern PfxSoundEngine* g_pfxSound_002EA6D8;
PON_REF(0x002EA6D8, &g_pfxSound_002EA6D8);
bool Pfx_EnsureSound_00022E10();
PON_REF(0x00022E10, &Pfx_EnsureSound_00022E10);
// A non-positional sound at a position (another module; 3 floats by value,
// the emitter's +0x1AC and a speed-dependent value).
void Pfx_Fn_0010F070(f32 x, f32 y, f32 z, s32 a, f32 b);
PON_REF(0x0010F070, &Pfx_Fn_0010F070);
// The actor's bone matrix (thiscall on the actor; false: no such bone).
bool __thiscall PfxActor_GetBoneMatrix_000AF14C(u8* actor, s32 bone, f32* out, s32 a3);
PON_REF(0x000AF14C, &PfxActor_GetBoneMatrix_000AF14C);
// Mat4::operator= (thiscall on the destination).
void __thiscall Pfx_Mat4Assign_001101ED(f32* dst, const f32* src);
PON_REF(0x001101ED, &Pfx_Mat4Assign_001101ED);

extern "C" double sqrt(double x);
// Vector helpers of another file (thiscall on the vector, results in ST0
// unrounded): x*x + y*y + z*z and the length.
x87 __thiscall Pfx_Vec3LengthSq_00056CF8(const f32* v);
x87 __thiscall Pfx_Vec3Length_00019E36(const f32* v);
PON_REF(0x00056CF8, &Pfx_Vec3LengthSq_00056CF8);
PON_REF(0x00019E36, &Pfx_Vec3Length_00019E36);
// acos of a clamped value (cdecl; result in ST0).
x87 Pfx_Acos_00023F1D(f32 x);
PON_REF(0x00023F1D, &Pfx_Acos_00023F1D);
// Two values of an angle (1024 per turn), cdecl (part 1's declaration).
void Pfx_SinCos_00067607(s32 angle, f32* a, f32* b);
PON_REF(0x00067607, &Pfx_SinCos_00067607);
// Clamps the four components to 0..max (SX2Game.cpp's Colour_Clamp).
void __thiscall Pfx_ColourClamp_0003F9F6(f32* colour, f32 max);
PON_REF(0x0003F9F6, &Pfx_ColourClamp_0003F9F6);
PON_REF(0x0012D4BA, &Pfx_Rand);

// ---- globals ---------------------------------------------------------------------------
// The generator state kept by Pfx_UseEmitterSeeds.
PON_DATA(0x0030F7F4) u32 g_pfxSavedSeedA;
PON_DATA(0x0030F7F8) u32 g_pfxSavedSeedB;

// ---- helpers ---------------------------------------------------------------------------
// The matrix an emitter's particles follow: its own (flags128 0x08000000) or
// the one it points to.
inline f32* PfxEmitter_Matrix(PfxEmitter* e) {
    if (e->flags128 & 0x08000000)
        return e->matrix;
    return e->matrixPtr;
}

// Moves (x, y, z) from `m`'s space: subtract the translation, rotate with the
// columns (or rows with the def's flag 2), add the translation back. The
// association and operand order are the original's (also used by
// 0x00132423).
inline void Pfx_Transform(f32* px, f32* py, f32* pz, const f32* m, bool rows) {
    f32 dy = *py - m[13];
    f32 dx = *px - m[12];
    f32 dz = *pz - m[14];
    f32 x, y, z;
    if (!rows) {
        x = m[8] * dz + m[4] * dy + dx * m[0];
        y = m[9] * dz + m[5] * dy + m[1] * dx;
        z = m[10] * dz + m[6] * dy + m[2] * dx;
    } else {
        x = m[2] * dz + m[1] * dy + dx * m[0];
        y = m[6] * dz + m[5] * dy + m[4] * dx;
        z = m[10] * dz + m[9] * dy + m[8] * dx;
    }
    *px = x + m[12];
    *py = y + m[13];
    *pz = z + m[14];
}

// ---- test fixtures ---------------------------------------------------------------------
// "parts": the emitter `this` (0x4F000100) has three particles 0x40800000..
// (or none) with flags; particle positions are small exact values.
// PON_FIXTURE parts: poke=0x4F00026C:{0x40800000|0x40800000|0} poke=0x40800084:0x40800100
// PON_FIXTURE parts: poke=0x40800184:0x40800200 poke=0x40800284:0
// PON_FIXTURE parts: poke=0x40800070:int poke=0x40800170:int poke=0x40800270:int
// PON_FIXTURE parts: poke=0x40800073:{0|1} poke=0x40800173:{0|0|0x100} poke=0x40800273:{1|0}
// "def": the emitter's definition 0x40700000.
// PON_FIXTURE def: poke=0x4F000214:0x40700000 poke=0x40700188:float poke=0x4070018C:float poke=0x40700190:float
// PON_FIXTURE def: poke=0x40700010:{0|0x20000|0x800000|0x820000}

// ---- ParticleEffect --------------------------------------------------------------------
// Slot 1: marks every emitter as updated and refreshes its render elements
// (all of them, or only those with flags130 0x08000000 while 0x00326F4C is set).
// PON_TEST: conv=thiscall ret=void poke=0x4F00014C:{0|0x40000000|0x40000000} poke=0x40000170:{0|0x40000400}
// PON_TEST: poke=0x40000570:0 poke=0x00326F4C:{0|1|0x100} poke=0x40000130:int poke=0x40000530:int
PON_FUNC(0x0012FD07) void ParticleEffect::vf01() {
    for (PfxEmitter* e = m_emitters; e != NULL; e = e->next) {
        e->m_122 = 1;
        if (g_pfx_00326F4C == 0 || (e->flags130 & 0x08000000))
            e->Render();
    }
}

// Slot 4: draws the emitters that are not hidden (flags12C 0x90): all of them,
// or with `updatedOnly` those vf01 marked.
// PON_TEST: conv=thiscall args={0|1|0x100} ret=void poke=0x4F00014C:{0|0x40000000|0x40000000}
// PON_TEST: poke=0x40000170:{0|0x40000400} poke=0x40000570:0 poke=0x4000012C:int poke=0x4000052C:int
// PON_TEST: poke=0x40000120:int poke=0x40000520:int
PON_FUNC(0x0012FD39) void ParticleEffect::vf04(s32 updatedOnly) {
    for (PfxEmitter* e = m_emitters; e != NULL; e = e->next) {
        if (!(e->flags12C & 0x90) && (updatedOnly == 0 || e->m_122 != 0))
            Pfx_Draw_00167FF7(e);
    }
}

// ---- random state ----------------------------------------------------------------------
// PON_TEST: args=ptr ret=void
PON_FUNC(0x0012FD6D) void Pfx_UseEmitterSeeds(PfxEmitter* e) {
    g_pfxSavedSeedA = g_pfxSeedA_002D7D44;
    g_pfxSavedSeedB = g_pfxSeedB_002D7D48;
    g_pfxSeedA_002D7D44 = e->seed[0];
    g_pfxSeedB_002D7D48 = e->seed[1];
}

// PON_TEST: ret=void
PON_FUNC(0x0012FD9D) void Pfx_RestoreSeeds() {
    g_pfxSeedA_002D7D44 = g_pfxSavedSeedA;
    g_pfxSeedB_002D7D48 = g_pfxSavedSeedB;
}

// ---- emitter state ---------------------------------------------------------------------
// Sets the two clipping planes (normal and a point on it) of emitters with
// planes (flags124 0x300000); a NULL pointer leaves that plane unset.
// PON_TEST: conv=thiscall args={0|0x40000100},{0|0x40100100},{0|0x40200100},{0|0x40300100} ret=void seeds=96
// PON_TEST: poke=0x4F000224:{0|0x100000|0x200000|0x300000} poke=0x4F000228:int
// PON_TEST: poke=0x40000100:float poke=0x40000104:float poke=0x40000108:float
// PON_TEST: poke=0x40100100:float poke=0x40100104:float poke=0x40100108:float
// PON_TEST: poke=0x40200100:{0x3F800000|0x4B800000} poke=0x40200104:float poke=0x40200108:{0x3F800001|0x7FC00000}
// PON_TEST: poke=0x40300100:{0x4B800001|0x3F800000} poke=0x40300104:float poke=0x40300108:{0x3F800000|0xBF800000}
PON_FUNC(0x0012FDB2) void PfxEmitter::SetPlanes(const f32* normal0, const f32* point0, const f32* normal1,
                                                const f32* point1) {
    if (!(flags124 & 0x300000))
        return;
    flags128 &= ~0x03000000;
    if (normal0 != NULL && point0 != NULL) {
        flags128 |= 0x01000000;
        ((u32*)plane0)[0] = ((const u32*)normal0)[0];
        ((u32*)plane0)[1] = ((const u32*)normal0)[1];
        ((u32*)plane0)[2] = ((const u32*)normal0)[2];
        plane0[3] = 0.0f - normal0[0] * point0[0] - point0[1] * normal0[1] - point0[2] * normal0[2];
    }
    if (normal1 != NULL && point1 != NULL) {
        flags128 |= 0x02000000;
        ((u32*)plane1)[0] = ((const u32*)normal1)[0];
        ((u32*)plane1)[1] = ((const u32*)normal1)[1];
        ((u32*)plane1)[2] = ((const u32*)normal1)[2];
        plane1[3] = 0.0f - normal1[0] * point1[0] - point1[1] * normal1[1] - point1[2] * normal1[2];
    }
}

// Places the emitter at `pos` plus its offset (and the def's offset with
// flags12C 0x40000000; z is subtracted).
// PON_TEST: conv=thiscall args=ptr ret=void use=def poke=0x4F00022C:{0|0x40000000|0xBFFFFFFF}
// PON_TEST: poke=0x40000100:float poke=0x40000104:float poke=0x40000108:float
// PON_TEST: poke=0x4F0002BC:float poke=0x4F0002C0:float poke=0x4F0002C4:float
PON_FUNC(0x0012FE9E) void PfxEmitter::SetPosOffset(const f32* p) {
    ((u32*)pos)[0] = ((const u32*)p)[0];
    ((u32*)pos)[1] = ((const u32*)p)[1];
    ((u32*)pos)[2] = ((const u32*)p)[2];
    pos[0] = offset[0] + pos[0];
    pos[1] = offset[1] + pos[1];
    pos[2] = offset[2] + pos[2];
    if (flags12C & 0x40000000) {
        pos[0] = def->offset188[0] + pos[0];
        pos[1] = def->offset188[1] + pos[1];
        pos[2] = pos[2] - def->offset188[2];
    }
}

// Places the emitter like SetPosOffset; when active and attached (flags124
// 0x800000) or forced, its particles that follow it (m_73 == 0) move to the
// emitter's position taken out of its matrix's space.
// PON_FIXTURE mat: poke=0x4F000228:{0|0x08000000|0x08000000} poke=0x4F000190:{0|0x40500000}
// "mat": the own matrix (+0x50) and the followed one (0x40500000): rotation
// entries 1 or random, translations 0 or random; with "cancel" positions
// (+-1e8, 1, 3) the association of the sums decides the result.
// PON_FIXTURE mat: poke=0x4F000150:{0x3F800000|0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F000154:{0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x4F000158:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F000160:{0x3F800000|0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x4F000164:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F000168:{0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x4F000170:{0x3F800000|0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F000174:{0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x4F000178:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F000180:{0|0x3DCCCCCD|0xC2F6E979} poke=0x4F000184:{0|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x4F000188:{0|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x40500000:{0x3F800000|0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x40500004:{0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x40500008:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x40500010:{0x3F800000|0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x40500014:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x40500018:{0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x40500020:{0x3F800000|0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x40500024:{0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x40500028:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x40500030:{0|0x3DCCCCCD|0xC2F6E979} poke=0x40500034:{0|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE mat: poke=0x40500038:{0|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE cancel: poke=0x40000100:{0x4CBEBC20|0xCCBEBC20|0x3F800000|0x40400000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE cancel: poke=0x40000104:{0x4CBEBC20|0xCCBEBC20|0x3F800000|0x40400000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE cancel: poke=0x40000108:{0x4CBEBC20|0xCCBEBC20|0x3F800000|0x40400000|0x3DCCCCCD|0xC2F6E979}
// PON_FIXTURE cancel: poke=0x4F0002BC:{0|0|0x3DCCCCCD|0xC2F6E979} poke=0x4F0002C0:{0|0|0x3DCCCCCD|0xC2F6E979} poke=0x4F0002C4:{0|0|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: conv=thiscall args=ptr,{0|1|0x100} ret=void seeds=256 use=def use=parts use=mat use=cancel
// PON_TEST: poke=0x4F00021A:{1|1|0|0x100} poke=0x4F000224:{0|0x800000|0xFF7FFFFF}
// PON_TEST: poke=0x4F00022C:{0|0|0x40000000|8|0x40000008} poke=0x40700188:{0|0x3DCCCCCD|0xC2F6E979} poke=0x4070018C:{0|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: poke=0x40700190:{0|0x3DCCCCCD|0xC2F6E979}
PON_FUNC(0x0012FF28) void PfxEmitter::SetPosAttached(const f32* p, s32 force) {
    ((u32*)pos)[0] = ((const u32*)p)[0];
    ((u32*)pos)[1] = ((const u32*)p)[1];
    ((u32*)pos)[2] = ((const u32*)p)[2];
    pos[0] = offset[0] + pos[0];
    pos[1] = offset[1] + pos[1];
    pos[2] = offset[2] + pos[2];
    if (flags12C & 0x40000000) {
        pos[0] = def->offset188[0] + pos[0];
        pos[1] = def->offset188[1] + pos[1];
        pos[2] = pos[2] - def->offset188[2];
    }
    if (m_11A == 0)
        return;
    if (!(flags124 & 0x800000) && force == 0)
        return;
    f32 x = pos[0], y = pos[1], z = pos[2];
    f32* m = PfxEmitter_Matrix(this);
    if (m != NULL && !(flags12C & 8))
        Pfx_Transform(&x, &y, &z, m, (def->flags12 & 2) != 0);
    for (PfxParticle* part = particles; part != NULL; part = part->next) {
        if (part->m_73 == 0) {
            part->flags70 |= 2;
            part->pos[0] = x;
            part->pos[1] = y;
            part->pos[2] = z;
        }
    }
}

// Places the emitter at `pos`. Not attached (flags124 0x800000 clear): plus
// its offsets, as SetPosOffset (the first component is added the other way
// round). Attached: the offsets are not applied and its particles move with
// it: mode 2 by the position change, else from the previous matrix's space
// into the current matrix's (or by the change without a matrix); particles
// with m_73 set move only when mode != 0.
// PON_TEST: conv=thiscall args=ptr,{0|1|2|2} ret=void seeds=200 use=def use=parts use=mat
// PON_TEST: poke=0x4F00021A:{1|1|1|0x100} poke=0x4F000224:{0|0x800000|0x800000|0x800000|0xFF7FFFFF}
// PON_TEST: poke=0x4F000228:{0|0|0x08000000} use=cancel
// PON_TEST: poke=0x4F00022C:{0|0x40000000|0xBFFFFFFF}
// PON_TEST: poke=0x4F000100:float poke=0x4F000104:float poke=0x4F000108:float
// PON_TEST: poke=0x4F000194:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F000198:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F00019C:{0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: poke=0x4F0001A4:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F0001A8:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F0001AC:{0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: poke=0x4F0001B4:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F0001B8:{0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F0001BC:{0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: poke=0x4F0001C4:{0|0x3DCCCCCD|0xC2F6E979} poke=0x4F0001C8:{0|0x3DCCCCCD|0xC2F6E979} poke=0x4F0001CC:{0|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: poke=0x40800004:{0x4CBEBC20|0xCCBEBC20|0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x40800008:{0x4CBEBC20|0xCCBEBC20|0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: poke=0x4080000C:{0x4CBEBC20|0xCCBEBC20|0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: poke=0x40800104:{0x4CBEBC20|0xCCBEBC20|0x40400000|0x3DCCCCCD|0xC2F6E979} poke=0x40800108:{0x4CBEBC20|0xCCBEBC20|0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: poke=0x4080010C:{0x4CBEBC20|0xCCBEBC20|0x40400000|0x3DCCCCCD|0xC2F6E979}
PON_FUNC(0x00130131) void PfxEmitter::SetPos(const f32* p, s32 mode) {
    f32 d0 = p[0] - pos[0];
    f32 d1 = p[1] - pos[1];
    f32 d2 = p[2] - pos[2];
    ((u32*)pos)[0] = ((const u32*)p)[0];
    ((u32*)pos)[1] = ((const u32*)p)[1];
    ((u32*)pos)[2] = ((const u32*)p)[2];
    if (m_11A == 0)
        return;
    if (!(flags124 & 0x800000)) {
        pos[0] = pos[0] + offset[0];
        pos[1] = offset[1] + pos[1];
        pos[2] = offset[2] + pos[2];
        if (flags12C & 0x40000000) {
            pos[0] = def->offset188[0] + pos[0];
            pos[1] = def->offset188[1] + pos[1];
            pos[2] = pos[2] - def->offset188[2];
        }
        return;
    }
    f32* m = PfxEmitter_Matrix(this);
    for (PfxParticle* part = particles; part != NULL; part = part->next) {
        if (part->m_73 != 0 && mode == 0)
            continue;
        part->flags70 &= ~2;
        if (mode == 2) {
            part->pos[0] = part->pos[0] + d0;
            part->pos[1] = d1 + part->pos[1];
            part->pos[2] = d2 + part->pos[2];
        } else if (m != NULL) {
            part->pos[0] = part->pos[0] - prevMatrix[12];
            part->pos[1] = part->pos[1] - prevMatrix[13];
            f32 z = part->pos[2] - prevMatrix[14];
            part->pos[2] = z;
            f32 a = prevMatrix[2] * z + prevMatrix[1] * part->pos[1] + prevMatrix[0] * part->pos[0];
            f32 b = prevMatrix[6] * z + prevMatrix[5] * part->pos[1] + prevMatrix[4] * part->pos[0];
            f32 c = prevMatrix[10] * z + prevMatrix[9] * part->pos[1] + prevMatrix[8] * part->pos[0];
            part->pos[0] = m[8] * c + m[4] * b + m[0] * a;
            part->pos[1] = m[9] * c + m[5] * b + m[1] * a;
            part->pos[2] = m[10] * c + m[6] * b + m[2] * a;
            part->pos[0] = m[12] + part->pos[0];
            part->pos[1] = m[13] + part->pos[1];
            part->pos[2] = m[14] + part->pos[2];
        } else {
            part->pos[0] = part->pos[0] + d0;
            part->pos[1] = part->pos[1] + d1;
            part->pos[2] = part->pos[2] + d2;
        }
    }
}

// flags 0x08000000: the emitter copies `m` into its own matrix (keeping the
// previous one); else it follows `m` (keeping a copy of the matrix it
// followed).
// PON_TEST: conv=thiscall args={0|0x40000100},{0|0x08000000|0xF7FFFFFF|0x08000001} ret=void
// PON_TEST: poke=0x4F000190:{0|0x40500000} poke=0x4F000228:int
PON_FUNC(0x001303F6) void PfxEmitter::SetMatrix(const f32* m, u32 flags) {
    if (flags & 0x08000000) {
        if (m == NULL) {
            RimTrace("This particle effect demands a matrix and you did not pass it one\n");
            return;
        }
        flags128 |= 0x08000000;
        memcpy(prevMatrix, matrix, 0x40);
        memcpy(matrix, m, 0x40);
    } else {
        flags128 &= ~0x08000000;
        if (matrixPtr != NULL)
            memcpy(prevMatrix, matrixPtr, 0x40);
        matrixPtr = (f32*)m;
    }
}

// Scales the def's sizes (+0x144 / +0x14C) into m_154 / m_158 and sets the
// particles' sizes to them (or multiplies them).
// PON_TEST: conv=thiscall args=float,float,{0|1|0x100} ret=void use=def use=parts
// PON_TEST: poke=0x4F00021A:{1|1|0|0x100} poke=0x40700144:float poke=0x4070014C:float
// PON_TEST: poke=0x40800044:float poke=0x40800050:float poke=0x40800144:float poke=0x40800150:float
PON_FUNC(0x00130474) void PfxEmitter::SetScale(f32 x, f32 y, s32 multiply) {
    if (m_11A == 0)
        return;
    m_154 = def->m_144 * x;
    m_158 = def->m_14C * y;
    if (multiply == 0) {
        for (PfxParticle* part = particles; part != NULL; part = part->next) {
            *(u32*)&part->m_44 = *(u32*)&m_154;
            *(u32*)&part->m_50 = *(u32*)&m_158;
        }
    } else {
        for (PfxParticle* part = particles; part != NULL; part = part->next) {
            part->m_44 = m_154 * part->m_44;
            part->m_50 = part->m_50 * m_158;
        }
    }
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x00130511) void PfxEmitter::SetSector(s32 sector) {
    m_164 = sector;
}

// rgbOnly: copies three components, else all four (Vec4 copy).
// PON_TEST: conv=thiscall args=ptr,{0|1|0x100} ret=void
PON_FUNC(0x0013051E) void PfxEmitter::SetColour(const f32* c, s32 rgbOnly) {
    if (rgbOnly != 0) {
        ((u32*)colour)[0] = ((const u32*)c)[0];
        ((u32*)colour)[1] = ((const u32*)c)[1];
        ((u32*)colour)[2] = ((const u32*)c)[2];
    } else {
        Pfx_Vec4Copy_00038C0C(colour, c);
    }
}

// Stops the emitter: clears flag 1, m_140 = -1, m_13C, its owner's pointer to
// it and the actor it follows; when active and (flags124 0x400000 or forced)
// frees every particle's +0xDC block and returns the particles to the pool.
// PON_TEST: conv=thiscall args={0|1|0x100} ret=void use=parts poke=0x002EFB0C:0x0004696D
// PON_TEST: poke=0x4F000268:{0|0x40000100|0x40000100} poke=0x40000100:{0x4F000100|0x4F000100|0x40990000}
// PON_TEST: poke=0x4F000280:{0|0x40100000} poke=0x4F00021A:{1|1|0|0x100} poke=0x4F000224:{0|0x400000|0xFFBFFFFF}
// PON_TEST: poke=0x408000DC:{0|0x40900000} poke=0x408001DC:{0x40910000|0} poke=0x408002DC:0
// PON_TEST: stub=0x0012D460:{0x40800100|0x40800200|0|0}
PON_FUNC(0x0013054B) void PfxEmitter::Stop(s32 force) {
    flags12C &= ~1;
    m_140 = -1.0f;
    m_13C = 0;
    PfxEmitter** o = owner;
    if (o != NULL && *o == this)
        *o = NULL;
    owner = NULL;
    if (actor != NULL) {
        boneIndex = -1;
        actor = NULL;
    }
    if (m_11A != 0 && ((flags124 & 0x400000) || force != 0)) {
        PfxParticle* prev = NULL;
        for (PfxParticle* part = particles; part != NULL;) {
            if (part->m_DC != NULL) {
                g_pfnFree(part->m_DC);
                part->m_DC = NULL;
            }
            part = RemoveParticle(&prev, part);
        }
    }
}

// ---- ParticleEffect (the engine object) ------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001305F3) PfxEmitter* ParticleEffect::FirstEmitter() {
    return m_emitters;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001305F7) void ParticleEffect::SetEmitters(PfxEmitter* e) {
    m_lastEmitter = e;
    m_emitters = e;
}

// PON_TEST: args={9|8|0|-1},int,int,ptr ret=void
PON_FUNC(0x00130604) void Pfx_SoundCallback(s32 event, s32, s32, PfxEmitter* e) {
    if (event == 9)
        e->sound = -1;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00130617) ParticleEffect::ParticleEffect() {
    for (s32 i = 0; i < 6; i++)
        m_10[i] = 0;
    m_28 = 0.0f;
    m_2C = 0.0f;
    for (s32 i = 0; i < 5; i++)
        m_30[i] = 0;
    m_emitters = NULL;
    m_freeParticles = NULL;
    m_lastEmitter = NULL;
    m_pool = NULL;
    m_0C = 100;
}

// ---- particle initialisation -----------------------------------------------------------
// Random values on the x87 stack: the generator's u32 converted exactly, times
// a range, times 2^-32 or 2^-31, rounded once where the original stores.
static inline x87 Pfx_R() {
    return (x87)Pfx_Rand();
}
static inline f32 Pfx_RUp(f32 range) {
    return (f32)(Pfx_R() * range * 0x1p-32L);
}
static inline f32 Pfx_RDown(f32 range) {
    return (f32) - (Pfx_R() * range * 0x1p-32L);
}
static inline f32 Pfx_RAround(f32 range) {
    return (f32)(Pfx_R() * range * 0x1p-31L - range);
}
// An integer in [-range, range) from a 16-bit range (truncated by __ftol2).
static inline s32 Pfx_RIntAround(s16 range) {
    x87 r = (x87)(s32)range;
    return (s32)(s64)(Pfx_R() * r * 0x1p-31L - r);
}
// A random angle in degrees, 0..359.
static inline s16 Pfx_RDegrees() {
    return (s16)(s32)(s64)(Pfx_R() * (x87)0x1.67p-24f);
}
// A random wobble phase, 0..1023.
static inline u16 Pfx_RPhase() {
    return (u16)(s32)(s64)(Pfx_R() * (x87)0x1p-22f);
}

static const f32 kPfxTwoPi = 0x1.921fb6p+2f;
static const f32 kPfxSinScale = 0x1.45f306p+7f;      // 1024 / (2 pi)
static const f32 kPfxHalfDegree = 0x1.1df46ap-7f;    // pi / 360
static const f32 kPfxDegreesToAngle = 0x1.6c16c2p+1f;   // 1024 / 360

// Sets up a new particle of the emitter: position (with the emitter's random
// drift, modes in flags128 bits 3-8, normalised with 0x100000, random length
// with 0x800000), start velocity (random speed and cone when the def asks for
// it, random spread with bits 12-17 / 0x200000 / 0x400000), both moved out of
// the emitter's matrix space, life, colours and their rates, sizes, texture
// frame, spin, tilt and wobble. With flags12C 0x40000 the emitter's own random
// state is used.
// "spawn": the emitter (pos, dir, colours, angles, drift, flag words), its
// def 0x40700000 (spreads, life, frames, angles; some ranges zero) and the
// generator's outputs (both halves of the u32 range).
// PON_FIXTURE spawn: poke=0x4F000214:0x40700000 poke=0x4F000100:{0x3F800000|0xC2F6E979} poke=0x4F000104:{0x40000000|0x3DCCCCCD}
// PON_FIXTURE spawn: poke=0x4F000108:{0xC0400000|0x4CBEBC20} poke=0x4F00010C:{0|0x3F800000|0x3E800000}
// PON_FIXTURE spawn: poke=0x4F000110:{0|0x3F000000|0xBF800000} poke=0x4F000114:{0x3F800000|0|0x40400000}
// PON_FIXTURE spawn: poke=0x4F000124:{0x3F800000|0x3F000000} poke=0x4F000128:{0x3E800000|0x3F800000}
// PON_FIXTURE spawn: poke=0x4F00012C:{0|0x3F400000} poke=0x4F000130:{0x3F800000|0x3F333333}
// PON_FIXTURE spawn: poke=0x4F000134:{0|0x3F800000} poke=0x4F000138:{0x3F000000|0} poke=0x4F00013C:{0x3E800000|0x3F800000|0}
// PON_FIXTURE spawn: poke=0x4F000140:{0|0x3F400000} poke=0x4F000144:{0|0x002D005A|0x0000FFF6}
// PON_FIXTURE spawn: poke=0x4F000148:{0|0x0005010E|0xFFFD0000} poke=0x4F00014C:{0|0x0007FFFE|0x00030000}
// PON_FIXTURE spawn: poke=0x4F000218:{0x00010005|0xFF000000|0x0001000C} poke=0x4F000234:int poke=0x4F000238:int
// PON_FIXTURE spawn: poke=0x4F000240:{0|0x41200000|0x3F800000|0x42C80000} poke=0x4F000248:{0x3F800000|0x40000000|0x42480000}
// PON_FIXTURE spawn: poke=0x4F000250:{0|0x3F800000} poke=0x4F000254:{0x40000000|0x3F000000} poke=0x4F000258:{0x40400000|0}
// PON_FIXTURE spawn: poke=0x4F00025C:{0x41200000|0x3F9D70A4|0} poke=0x4F0002B0:{0|0x3F800000|0x40A00000}
// PON_FIXTURE spawn: poke=0x4F0002B4:{0x3E800000|0|0x41200000} poke=0x4F0002B8:{0x3F800000|0x3DCCCCCD}
// PON_FIXTURE spawn: poke=0x4070000C:{0|0x100|0xFFFFFFFF} poke=0x40700010:{0|0x00020000|0x0000B400|0x00023000|0x00008400}
// PON_FIXTURE spawn: poke=0x40700034:int poke=0x40700038:{0|0x3E800000} poke=0x4070003C:{0x3DCCCCCD|0}
// PON_FIXTURE spawn: poke=0x40700040:{0x3E800000|0x3F800000|0} poke=0x40700044:{0|0x3DCCCCCD}
// PON_FIXTURE spawn: poke=0x40700088:{0|0x00050000|0x00640000} poke=0x4070008C:{0|0x00030007|0x00000010}
// PON_FIXTURE spawn: poke=0x40700098:{0|0x00030010} poke=0x4070009C:{0x00050002|0} poke=0x407000A0:{0|0x00040006}
// PON_FIXTURE spawn: poke=0x407000A4:{0x00100020|0} poke=0x407000A8:{0|0x00030001} poke=0x407000AC:{0x00080002|0}
// PON_FIXTURE spawn: poke=0x407000B8:{0x3F800000|0x41200000} poke=0x407000BC:{0|0x40000000|0x3F9D70A4}
// PON_FIXTURE spawn: poke=0x407000C8:{0x0000001E|0x000A0032|0x00000001|0x00030004} poke=0x407000D4:{0x00000310|0x00002005|0x0000FFFF}
// PON_FIXTURE spawn: poke=0x40700120:int poke=0x40700124:{0|0x00050000|0x00000010|0x00640064|0x0000000A}
// PON_FIXTURE spawn: poke=0x4070012C:{0|0|0|1} poke=0x40700134:{0|0|0x41F00000|0x43340000|0x40490FDB|0x43B40000}
// PON_FIXTURE spawn: poke=0x40700138:{0|0|0x41F00000|0x43340000|0x40490FDB|0x43B40000} poke=0x4070013C:{0|0|0x3F000000|0x3E99999A}
// PON_FIXTURE spawn: poke=0x40700148:{0|0x40000000|0x3F9D70A4} poke=0x40700150:{0x40000000|0|0x3DCCCCCD}
// PON_FIXTURE spawn: poke=0x40700154:{0|0x00050003|0x000A0000} poke=0x40700158:{0|0x00000014|0x00020005}
// PON_FIXTURE spawn: poke=0x4070015C:{0|0x00050003|0x00000014} poke=0x40700188:{0|0x3F800000} poke=0x4070018C:{0x3E800000|0}
// PON_FIXTURE spawn: poke=0x40700190:{0|0x40000000} poke=0x407001B8:{0|0x3F800000|0x3E4CCCCD|0x40A00000}
// PON_FIXTURE spawn: poke=0x407001BC:{0x3F800000|0|0x3E4CCCCD} poke=0x407001C0:{0|0x40A00000|0x3E4CCCCD}
// PON_FIXTURE spawn: poke=0x407001C4:{0|0x3E800000|0x3DCCCCCD} poke=0x407001C8:{0x3E800000|0} poke=0x407001CC:{0x3DCCCCCD|0}
// PON_FIXTURE spawn: poke=0x407001D0:{0|0x3E800000} poke=0x407001DC:{0x10|0x8|0} poke=0x407001E0:{0|2|0x10}
// PON_FIXTURE spawn: poke=0x40000184:int poke=0x002EFB00:0x00046B8A stub=0x00046B8A:0x40900000 execute=0x00038C0C
// PON_FIXTURE spawn: stub=0x0012D4BA:{0|1|0x80000000|0xFFFFFFFF|0x12345678|0x9ABCDEF0|0x7FFFFFFF|0x00010000}
// "sintab": the sine table entries (and their cosines, +0x100) the cone code
// reads for the angles the acos stub values give (0, 0.5, +-1, 100; the table
// is filled at run time and zero in the image).
// PON_FIXTURE sintab: poke=0x0030C028:{0x3F000000|0xBF400000|0x3F7FFFB1} poke=0x0030C428:{0xBF000000|0x3F400000|0x3E800000} poke=0x0030C16C:{0x3F000000|0xBF400000|0x3F7FFFB1} poke=0x0030C56C:{0xBF000000|0x3F400000|0x3E800000}
// PON_FIXTURE sintab: poke=0x0030C2B0:{0x3F000000|0xBF400000|0x3F7FFFB1} poke=0x0030C6B0:{0xBF000000|0x3F400000|0x3E800000} poke=0x0030CD9C:{0x3F000000|0xBF400000|0x3F7FFFB1} poke=0x0030D19C:{0xBF000000|0x3F400000|0x3E800000}
// PON_FIXTURE sintab: poke=0x0030CECC:{0x3F000000|0xBF400000|0x3F7FFFB1} poke=0x0030D2CC:{0xBF000000|0x3F400000|0x3E800000} poke=0x0030CEE0:{0x3F000000|0xBF400000|0x3F7FFFB1} poke=0x0030D2E0:{0xBF000000|0x3F400000|0x3E800000}
// PON_FIXTURE sintab: poke=0x0030D028:{0x3F000000|0xBF400000|0x3F7FFFB1} poke=0x0030D428:{0xBF000000|0x3F400000|0x3E800000} poke=0x0030D2B0:{0x3F000000|0xBF400000|0x3F7FFFB1} poke=0x0030D6B0:{0xBF000000|0x3F400000|0x3E800000}
// PON_TEST: conv=thiscall args=ptr,{0|1|0x100} ret=void seeds=256 use=spawn use=mat use=sintab
// PON_TEST: poke=0x4F000224:{0|0x5A3C96F1|0x00800004|0x01000608|0x02300C04|0x00070000|0x03F70E0D}
// PON_TEST: poke=0x4F000228:{0|0xC3A1B5E7|0x00100048|0x00200090|0x00B0F138|0x44E0E100|0x08700000|0x00038000|0x00630040}
// PON_TEST: poke=0x4F00022C:{0|0x1E6F2D49|0x00020000|0x00840000|0x04023000|0x40013000|0x0FA00008|0x00860000}
PON_FUNC(0x00130663) void PfxEmitter::InitParticle(PfxParticle* p, s32 addVelocity) {
    PfxParticle* keepNext = p->next;
    memset(p, 0, sizeof(PfxParticle));
    p->next = keepNext;
    memset(p->startPos, 0, 0x50);
    PfxEmitterDef* d = def;
    p->owner = this;
    ((u32*)p->pos)[0] = ((u32*)pos)[0];
    ((u32*)p->pos)[1] = ((u32*)pos)[1];
    ((u32*)p->pos)[2] = ((u32*)pos)[2];
    ((u32*)p->vel)[0] = ((u32*)dir)[0];
    ((u32*)p->vel)[1] = ((u32*)dir)[1];
    ((u32*)p->vel)[2] = ((u32*)dir)[2];
    p->m_6E = d->m_122;
    u32 savedA = 0, savedB = 0;
    if (flags12C & 0x40000) {
        savedA = g_pfxSeedA_002D7D44;
        savedB = g_pfxSeedB_002D7D48;
        g_pfxSeedA_002D7D44 = seed[0];
        g_pfxSeedB_002D7D48 = seed[1];
    }

    // position
    f32 v[3];
    if (flags128 & 0x08)
        v[0] = Pfx_RUp(drift[0]);
    else if (flags128 & 0x40)
        v[0] = Pfx_RDown(drift[0]);
    else
        v[0] = Pfx_RAround(drift[0]);
    if (flags128 & 0x10)
        v[1] = Pfx_RUp(drift[1]);
    else if (flags128 & 0x80)
        v[1] = Pfx_RDown(drift[1]);
    else
        v[1] = Pfx_RAround(drift[1]);
    if (flags128 & 0x20)
        v[2] = Pfx_RUp(drift[2]);
    else if (flags128 & 0x100)
        v[2] = Pfx_RDown(drift[2]);
    else
        v[2] = Pfx_RAround(drift[2]);
    if (flags128 & 0x100000) {
        ((Vec3*)v)->Normalize_00023E46();
        if (flags128 & 0x800000) {
            v[0] = (f32)(Pfx_R() * drift[0] * 0x1p-32L * v[0]);
            v[1] = (f32)(Pfx_R() * drift[1] * 0x1p-32L * v[1]);
            v[2] = (f32)(Pfx_R() * drift[2] * 0x1p-32L * v[2]);
        } else {
            v[0] = drift[0] * v[0];
            v[1] = drift[1] * v[1];
            v[2] = drift[2] * v[2];
        }
    }
    p->pos[0] = p->pos[0] + v[0];
    p->pos[1] = v[1] + p->pos[1];
    p->pos[2] = v[2] + p->pos[2];

    // start speed and direction
    if (d->m_12C == 0 && Pfx_Vec3LengthSq_00056CF8(p->vel) > 0) {
        bool cone = true;
        if (d->speedSpread != 0.0f) {
            x87 s = (x87)d->speedSpread * 0.5f;
            x87 t = Pfx_R() * s * 0x1p-31L - s + 1.0f;
            p->vel[0] = (f32)(t * p->vel[0]);
            p->vel[1] = (f32)(t * p->vel[1]);
            p->vel[2] = (f32)(t * p->vel[2]);
        } else if (0x1.921fb6p+1f >= d->coneAngle && 0x1.921fb6p+1f >= d->coneRoll) {
            cone = false;
        }
        if (cone) {
            // elevation: the angle to +z, changed by a random amount
            x87 a = (x87)d->coneAngle * kPfxHalfDegree;
            x87 t1 = Pfx_R() * a * 0x1p-31L - a;
            x87 t2 = t1 * Pfx_R() * 0x1p-31L;
            x87 t3 = Pfx_R() * a * 0x1p-31L - a;
            f32 dElev = (f32)(t2 - t3);
            f32 elev = 0.0f;
            x87 len = Pfx_Vec3Length_00019E36(p->vel);
            f32 lenF = (f32)len;
            if (len != 0)
                elev = (f32)Pfx_Acos_00023F1D((f32)(p->vel[2] / len));
            f32 theta = dElev + elev;
            while (theta >= kPfxTwoPi)
                theta -= kPfxTwoPi;
            while (theta < 0.0f)
                theta += kPfxTwoPi;
            f32 xy2 = p->vel[0] * p->vel[0] + p->vel[1] * p->vel[1];
            f32 az = 0.0f;
            if (xy2 != 0.0f)
                az = (f32)Pfx_Acos_00023F1D((f32)(p->vel[0] / sqrt((f64)xy2)));
            if (p->vel[1] < 0.0f)
                az = kPfxTwoPi - az;
            if (lenF != 0.0f) {
                s32 i = (s32)(theta * kPfxSinScale);
                s32 j = (s32)(az * kPfxSinScale);
                f32 sl = g_sinTable[i] * lenF;
                p->vel[0] = g_sinTable[0x100 + j] * sl;
                p->vel[1] = g_sinTable[j] * sl;
                p->vel[2] = g_sinTable[0x100 + i] * lenF;
            } else {
                p->vel[0] = 0.0f;
                p->vel[1] = 0.0f;
                p->vel[2] = 0.0f;
            }

            // roll: the angle about z, changed by a random amount
            x87 b = (x87)d->coneRoll * kPfxHalfDegree;
            x87 u1 = Pfx_R() * b * 0x1p-31L - b;
            x87 u2 = u1 * Pfx_R() * 0x1p-31L;
            x87 u3 = Pfx_R() * b * 0x1p-31L - b;
            f32 xy2b = p->vel[0] * p->vel[0] + p->vel[1] * p->vel[1];
            f32 dRoll = (f32)(u2 - u3);
            f32 az2 = 0.0f;
            if (xy2b != 0.0f)
                az2 = (f32)Pfx_Acos_00023F1D((f32)(p->vel[0] / sqrt((f64)xy2b)));
            if (p->vel[1] < 0.0f)
                az2 = kPfxTwoPi - az2;
            az2 = az2 + dRoll;
            while (az2 >= kPfxTwoPi)
                az2 -= kPfxTwoPi;
            while (az2 < 0.0f)
                az2 += kPfxTwoPi;
            x87 len2 = Pfx_Vec3Length_00019E36(p->vel);
            f32 len2F = (f32)len2;
            if (len2 != 0) {
                x87 el = Pfx_Acos_00023F1D((f32)(p->vel[2] / len2)) * (x87)-0x1.45f306p+7f;
                s32 j = (s32)(az2 * kPfxSinScale);
                s32 ie = (s32)(s64)el;
                f32 sl = g_sinTable[-ie] * len2F;
                p->vel[0] = g_sinTable[0x100 + j] * sl;
                p->vel[1] = g_sinTable[j] * sl;
            } else {
                p->vel[0] = 0.0f;
                p->vel[1] = 0.0f;
            }
        }
    }

    // velocity spread
    f32 w[3];
    if (flags128 & 0x1000)
        w[0] = Pfx_RUp(d->velSpread[0]);
    else if (flags128 & 0x8000)
        w[0] = Pfx_RDown(d->velSpread[0]);
    else
        w[0] = Pfx_RAround(d->velSpread[0]);
    if (flags128 & 0x2000)
        w[1] = Pfx_RUp(d->velSpread[1]);
    else if (flags128 & 0x10000)
        w[1] = Pfx_RDown(d->velSpread[1]);
    else
        w[1] = Pfx_RAround(d->velSpread[1]);
    if (flags128 & 0x4000)
        w[2] = Pfx_RUp(d->velSpread[2]);
    else if (flags128 & 0x20000)
        w[2] = Pfx_RDown(d->velSpread[2]);
    else
        w[2] = Pfx_RAround(d->velSpread[2]);
    if (flags128 & 0x200000) {
        ((Vec3*)w)->Normalize_00023E46();
        if (flags128 & 0x400000) {
            w[0] = (f32)(Pfx_R() * d->velSpread[0] * 0x1p-32L * w[0]);
            w[1] = (f32)(Pfx_R() * d->velSpread[1] * 0x1p-32L * w[1]);
            w[2] = (f32)(Pfx_R() * d->velSpread[2] * 0x1p-32L * w[2]);
        } else {
            w[0] = d->velSpread[0] * w[0];
            w[1] = d->velSpread[1] * w[1];
            w[2] = w[2] * d->velSpread[2];
        }
    }
    p->vel[0] = p->vel[0] + w[0];
    p->vel[1] = w[1] + p->vel[1];
    p->vel[2] = w[2] + p->vel[2];

    // out of the emitter's space
    f32* m = PfxEmitter_Matrix(this);
    if (m != NULL && !(flags12C & 8)) {
        f32 dx = p->pos[0] - m[12];
        f32 dy = p->pos[1] - m[13];
        f32 dz = p->pos[2] - m[14];
        if ((flags124 & 0x800000) && (flags12C & 0x40000000)) {
            dz = dz - d->offset188[2];
            dx = d->offset188[0] + dx;
            dy = d->offset188[1] + dy;
        }
        if (!(def->flags12 & 2)) {
            p->pos[0] = m[4] * dy + m[8] * dz + m[0] * dx + m[12];
            p->pos[1] = m[9] * dz + dy * m[5] + m[1] * dx + m[13];
            p->pos[2] = dz * m[10] + dx * m[2] + m[6] * dy + m[14];
            f32 v1 = p->vel[1];
            f32 v2 = p->vel[2];
            f32 v0 = p->vel[0];
            p->vel[0] = m[4] * v1 + m[8] * v2 + m[0] * v0;
            p->vel[1] = m[9] * v2 + v1 * m[5] + m[1] * v0;
            p->vel[2] = v2 * m[10] + v0 * m[2] + m[6] * v1;
        } else {
            p->pos[0] = m[2] * dz + m[1] * dy + m[0] * dx + m[12];
            p->pos[1] = m[6] * dz + m[5] * dy + m[4] * dx + m[13];
            p->pos[2] = m[10] * dz + m[9] * dy + m[8] * dx + m[14];
        }
    } else if ((flags124 & 0x800000) && (flags12C & 0x40000000)) {
        p->pos[0] = d->offset188[0] + p->pos[0];
        p->pos[1] = d->offset188[1] + p->pos[1];
        p->pos[2] = p->pos[2] - d->offset188[2];
    }
    if (addVelocity != 0) {
        p->pos[0] = p->vel[0] + p->pos[0];
        p->pos[1] = p->vel[1] + p->pos[1];
        p->pos[2] = p->vel[2] + p->pos[2];
    }
    ((u32*)p->startPos)[0] = ((u32*)p->pos)[0];
    ((u32*)p->startPos)[1] = ((u32*)p->pos)[1];
    ((u32*)p->startPos)[2] = ((u32*)p->pos)[2];

    // life
    p->life = (f32)d->life;
    if (timeStep > 1.0f && timeStep >= p->life)
        p->life = timeStep + 1.0f;
    if (d->lifeSpread != 0) {
        x87 t = Pfx_R() * (x87)(s32)d->lifeSpread * 0x1p-32L + p->life;
        p->life = (f32)t;
        p->timeScale = (f32)(t / (x87)(s32)d->life);
    } else {
        p->timeScale = 1.0f;
    }
    if (d->m_124 != 0) {
        f32 n = (f32)d->m_124;
        if (n > m_140) {
            f32 l = m_140 / n * p->life;
            p->life = l;
            if (2.0f > l)
                p->life = 2.0f;
        }
    }
    if (d->m_126 != 0 && (f32)d->m_126 >= m_140 && emitRate == 0.0f)
        emitRate = 0.0f - emitCount / m_140;
    if (flags12C & 0x40000) {
        seed[0] = g_pfxSeedA_002D7D44;
        seed[1] = g_pfxSeedB_002D7D48;
        g_pfxSeedA_002D7D44 = savedA;
        g_pfxSeedB_002D7D48 = savedB;
    }
    p->m_71 = d->m_D4;
    if (d->m_D5 < d->m_D4) {
        x87 r = (x87)(s32)d->m_D5;
        p->m_71 += (u8)(s32)(s64)(Pfx_R() * r * 0x1p-31L - r);
    }

    // colours
    Pfx_Vec4Copy_00038C0C(p->colour, colour);
    Pfx_Vec4Copy_00038C0C(p->colourRate, colour2);
    f32 c0 = Pfx_RAround(d->colourSpread[0]);
    f32 c3 = Pfx_RAround(d->colourSpread[3]);
    f32 c1, c2;
    if (d->flags11 & 4) {
        c1 = c0;
        c2 = c0;
    } else {
        c1 = Pfx_RAround(d->colourSpread[1]);
        c2 = Pfx_RAround(d->colourSpread[2]);
    }
    p->colour[0] = c0 + p->colour[0];
    p->colour[1] = p->colour[1] + c1;
    p->colour[2] = p->colour[2] + c2;
    p->colour[3] = p->colour[3] + c3;
    Pfx_ColourClamp_0003F9F6(p->colour, 1.0f);
    if (!(flags12C & 0x800000)) {
        f32 e0 = Pfx_RAround(d->colour2Spread[0]);
        f32 e3 = Pfx_RAround(d->colour2Spread[3]);
        f32 e1, e2;
        if (d->flags11 & 0x80) {
            e1 = e0;
            e2 = e0;
        } else {
            e1 = Pfx_RAround(d->colour2Spread[1]);
            e2 = Pfx_RAround(d->colour2Spread[2]);
        }
        p->colourRate[0] = p->colourRate[0] + e0;
        p->colourRate[1] = p->colourRate[1] + e1;
        p->colourRate[2] = p->colourRate[2] + e2;
        p->colourRate[3] = p->colourRate[3] + e3;
    }
    u32 f = flags12C;
    if (f & 0x20000) {
        // the second colour becomes a per-frame rate over the life (or m_71 frames)
        flags12C = f | 0x20000000;
        if (!(f & 0x800000)) {
            if (d->m_15C != 0) {
                f32 n = (f32)d->m_15C;
                if (n > p->life)
                    p->fadeRate1 = (p->colourRate[3] - p->colour[3]) / p->life;
                else
                    p->fadeRate1 = (p->colourRate[3] - p->colour[3]) / n;
                p->fadeRate1 = (f32)fabs((f64)p->fadeRate1);
                flags12C = (flags12C & ~0x20000000) | 0x400000;
            }
            if (d->m_156 != 0) {
                f32 n = (f32)d->m_156;
                if (n > p->life)
                    p->fadeRate0 = (p->colourRate[3] - p->colour[3]) / p->life;
                else
                    p->fadeRate0 = (p->colourRate[3] - p->colour[3]) / n;
                p->fadeRate0 = (f32)fabs((f64)p->fadeRate0);
                flags12C = (flags12C & ~0x20000000) | 0x10000000;
            }
        }
        f32 r0 = p->colourRate[0] - p->colour[0];
        f32 r1 = p->colourRate[1] - p->colour[1];
        f32 r2 = p->colourRate[2] - p->colour[2];
        p->colourRate[0] = r0;
        p->colourRate[1] = r1;
        p->colourRate[2] = r2;
        if (flags12C & 0x20000000)
            p->colourRate[3] = p->colourRate[3] - p->colour[3];
        f32 inv;
        if ((flags124 & 8) && (flags124 & 0x800))
            inv = 1.0f / (f32)p->m_71;
        else
            inv = 1.0f / p->life;
        f32 k = 0.0f - inv;
        p->colourRate[0] = r0 * k;
        p->colourRate[1] = r1 * k;
        p->colourRate[2] = r2 * k;
        if (flags12C & 0x20000000)
            p->colourRate[3] = k * p->colourRate[3];
    } else if (p->colourRate[0] != 0.0f || p->colourRate[1] != 0.0f || p->colourRate[2] != 0.0f ||
               p->colourRate[3] != 0.0f) {
        flags12C = f | 0x20000000;
    }

    // size
    if (flags12C & 0x04000000) {
        *(u32*)&p->m_44 = *(u32*)&m_154;
        *(u32*)&p->m_50 = *(u32*)&m_158;
    } else {
        f32 sx = Pfx_RAround(d->sizeXSpread);
        f32 sy = sx;
        if (d->sizeXSpread != d->sizeYSpread)
            sy = Pfx_RAround(d->sizeYSpread);
        p->m_44 = m_154 + sx;
        if (1.0f > p->m_44)
            p->m_44 = 1.0f;
        p->m_50 = m_158 + sy;
        if (1.0f > p->m_50)
            p->m_50 = 1.0f;
        if (d->m_15A != 0 || d->m_15E != 0) {
            x87 r = (x87)(s32)d->m_15E;
            p->sizeStart = (s16)(s32)(s64)(Pfx_R() * r * 0x1p-31L - r + (x87)(s32)d->m_15A);
            if (p->sizeStart < 1)
                p->sizeStart = 1;
            if ((f32)p->sizeStart >= p->life)
                p->sizeStart = (s16)(s32)(p->life - 1.0f);
            p->sizeX2Rate = p->m_44 / (p->life - (f32)p->sizeStart + 0.5f);
            p->sizeY2Rate = p->m_50 / (p->life - (f32)p->sizeStart + 0.5f);
        }
        if (d->m_154 != 0 || d->m_158 != 0) {
            x87 r = (x87)(s32)d->m_158;
            p->sizeFadeIn = (s16)(s32)(s64)(Pfx_R() * r * 0x1p-31L - r + (x87)(s32)d->m_154);
            if (p->sizeFadeIn < 1)
                p->sizeFadeIn = 1;
            p->sizeXRate = p->m_44 / (f32)p->sizeFadeIn;
            p->m_44 = 0.0f;
            p->sizeYRate = p->m_50 / (f32)p->sizeFadeIn;
            p->m_50 = 0.0f;
        }
    }
    if (flags124 & 0x300000) {
        *(u32*)&p->m_D4 = *(u32*)&d->m_B8;
        if (d->m_BC != 0.0f)
            p->m_D4 = (f32)(Pfx_R() * d->m_BC * 0x1p-32L + p->m_D4);
    }

    // texture frame
    p->frameStart = firstFrame;
    u32 g = flags124;
    if (g & 0x1000000) {
        if (g & 0x2000000) {
            s32 n = (s32)(s64)(Pfx_R() * (x87)(s32)(d->frameRangeEnd - d->frameRangeStart - 1) * 0x1p-32L + 0.5f);
            if (n < 0)
                n = 0;
            p->frame = (f32)(s32)(firstFrame + n);
        } else {
            p->frame = (f32)(s32)firstFrame;
        }
    } else if (g & 0x2000000) {
        s32 n = (s32)(s64)(Pfx_R() * (x87)(s32)(d->frameRangeEnd - d->frameRangeStart - 1) * 0x1p-32L + 0.5f);
        if (n < 0)
            n = 0;
        f32 fr = (f32)(s32)(firstFrame + n);
        p->frame = fr;
        p->frameStart = (s16)(s32)(fr + 0.5f);
    } else {
        p->frame = (f32)(s32)firstFrame;
    }

    // rotations
    flags12C |= 0x4000;
    p->m_D2 = -1;
    p->m_88 = 1.0f;
    p->m_72 = d->m_35;
    u32 h = flags124;
    bool keys;
    if ((h & 4) && !(h & 0x70009)) {
        if (!(flags12C & 0x0FA00000)) {
            // spin only
            p->spin = spinLimit[2];
            p->spinSpeed = spinSpeedInit[2];
            if (((flags128 & 0x04000000) || (flags12C & 0x2000)) && (flags12C & 0x2000))
                p->spin = Pfx_RDegrees();
            if (d->spinSpeedSpread[2] != 0) {
                p->spinSpeed += (s16)Pfx_RIntAround(d->spinSpeedSpread[2]);
                flags128 |= 0x04000000;
            }
            if (flags124 & 0x400) {
                s8 sign = -(s8)m_11B;
                m_11B = (u8)sign;
                p->spinSpeed = (s16)(sign * p->spinSpeed);
            }
            goto spin;
        }
        keys = true;
    } else {
        keys = (flags12C & 0x0FA00000) != 0;
    }
    if (keys) {
        if (p->m_DC == NULL)
            p->m_DC = g_pfnAlloc(0x44, "pKeyframeInf");
        memset(p->m_DC, 0, 0x44);
    }
    if (flags124 & 0x70000) {
        if (def->flags0D & 1)
            p->wobblePhase0 = Pfx_RPhase();
        if (def->flags11 & 0x10)
            p->wobblePhase1 = Pfx_RPhase();
        if (def->flags11 & 0x20)
            p->wobblePhase2 = Pfx_RPhase();
        if (flags124 & 0x10000) {
            p->wobbleAmp0 = d->wobbleAmp[0];
            if (d->wobbleAmpSpread[0] != 0)
                p->wobbleAmp0 += (s16)Pfx_RIntAround(d->wobbleAmpSpread[0]);
            p->wobbleSpeed0 = d->wobbleSpeed[0];
            if (d->wobbleSpeedSpread[0] != 0)
                p->wobbleSpeed0 += (s16)Pfx_RIntAround(d->wobbleSpeedSpread[0]);
        }
        if (flags124 & 0x20000) {
            p->wobbleAmp1 = d->wobbleAmp[1];
            if (d->wobbleAmpSpread[1] != 0)
                p->wobbleAmp1 += (s16)Pfx_RIntAround(d->wobbleAmpSpread[1]);
            p->wobbleSpeed1 = d->wobbleSpeed[1];
            if (d->wobbleSpeedSpread[1] != 0)
                p->wobbleSpeed1 += (s16)Pfx_RIntAround(d->wobbleSpeedSpread[1]);
        }
        if (flags124 & 0x40000) {
            p->wobbleAmp2 = d->wobbleAmp[2];
            if (d->wobbleAmpSpread[2] != 0)
                p->wobbleAmp2 += (s16)Pfx_RIntAround(d->wobbleAmpSpread[2]);
            p->wobbleSpeed2 = d->wobbleSpeed[2];
            if (d->wobbleSpeedSpread[2] != 0)
                p->wobbleSpeed2 += (s16)Pfx_RIntAround(d->wobbleSpeedSpread[2]);
        }
    }
    if (flags12C & 0x800000) {
        p->colourRate[0] = p->colourRate[0] * -1.0f;
        p->colourRate[1] = p->colourRate[1] * -1.0f;
        p->colourRate[2] = p->colourRate[2] * -1.0f;
        p->colourRate[3] = p->colourRate[3] * -1.0f;
    }
    p->tilt0 = spinLimit[0];
    p->tilt1 = spinLimit[1];
    p->spin = spinLimit[2];
    p->tilt0Speed = spinSpeedInit[0];
    p->tilt1Speed = spinSpeedInit[1];
    p->tilt1 = -p->tilt1;
    p->spinSpeed = spinSpeedInit[2];
    if ((flags128 & 0x04000000) || (flags12C & 0x13000)) {
        if (flags12C & 0x10000)
            p->tilt0 = Pfx_RDegrees();
        if (flags12C & 0x1000)
            p->tilt1 = Pfx_RDegrees();
        if (flags12C & 0x2000)
            p->spin = Pfx_RDegrees();
    }
    if (d->spinSpeedSpread[0] != 0) {
        p->tilt0Speed += (s16)Pfx_RIntAround(d->spinSpeedSpread[0]);
        flags128 |= 0x04000000;
    }
    if (d->spinSpeedSpread[1] != 0) {
        p->tilt1Speed += (s16)Pfx_RIntAround(d->spinSpeedSpread[1]);
        flags128 |= 0x04000000;
    }
    if (d->spinSpeedSpread[2] != 0) {
        p->spinSpeed += (s16)Pfx_RIntAround(d->spinSpeedSpread[2]);
        flags128 |= 0x04000000;
    }
    if ((flags124 & 0x600) || (flags128 & 0x40000000)) {
        s8 sign = -(s8)m_11B;
        m_11B = (u8)sign;
        if (flags128 & 0x40000000)
            p->tilt0Speed = (s16)(sign * p->tilt0Speed);
        if (flags124 & 0x200)
            p->tilt1Speed = (s16)((s8)m_11B * p->tilt1Speed);
        if (flags124 & 0x400)
            p->spinSpeed = (s16)((s8)m_11B * p->spinSpeed);
    }
    if (p->tilt0 != 0) {
        p->tilt0 = (s16)(s32)((f32)p->tilt0 * kPfxDegreesToAngle);
        Pfx_SinCos_00067607(p->tilt0, &p->tiltSin[0], &p->tiltCos[0]);
    }
    if (p->tilt1 != 0) {
        p->tilt1 = (s16)(s32)((f32)p->tilt1 * kPfxDegreesToAngle);
        Pfx_SinCos_00067607(p->tilt1, &p->tiltSin[1], &p->tiltCos[1]);
    }
spin:
    if (p->spin != 0) {
        p->spin = (s16)(s32)((f32)p->spin * kPfxDegreesToAngle);
        Pfx_SinCos_00067607(p->spin, &p->spinSin, &p->spinCos);
    }
}

// ---- the emitter's sound and attachments -----------------------------------------------
// "sound": the emitter's def (sound id 0x1234, kind {-1|3}) and the NP3 engine
// 0x40600000 (created on demand).
// PON_FIXTURE sound: poke=0x4F000214:0x40700000 poke=0x4070006C:{0xFFFF1234|0x00031234|0x00030001}
// PON_FIXTURE sound: poke=0x002EA6D8:0x40600000

// Stops the emitter's sound (and with the def's flag 0x80 also through
// 0x000CABF9).
// PON_TEST: args=0x4F000100 ret=void use=sound poke=0x4F00027C:{-1|5|0x123} poke=0x40700010:{0|0x800000|0x7F0000}
PON_FUNC(0x001322BD) void Pfx_StopSound(PfxEmitter* e) {
    if (e->sound == -1)
        return;
    Pfx_EnsureSound_00022E10();
    g_pfxSound_002EA6D8->Stop_000CB2B9(e->sound, e->def->soundKind, 0, 0, 0);
    if (e->def->flags12 & 0x80) {
        Pfx_EnsureSound_00022E10();
        g_pfxSound_002EA6D8->Fn_000CABF9(e->sound, e->def->soundKind);
    }
    e->sound = -1;
}

// Starts the emitter's sound at `pos` (when it has none playing), or for defs
// with flag 2 calls 0x0010F070 with 30 * |velocity| (sqrt in double, rounded
// to float once).
// PON_TEST: args=0x4F000100,ptr,ptr ret=void use=sound poke=0x4F00027C:{-1|-1|5} poke=0x4070000C:{0|2|0xFD|0x200}
// PON_TEST: poke=0x4F0002AC:int stub=0x000CB7B3:{1|0|1|2}
// PON_TEST: poke=0x40100100:{0x3F800000|0x40400000|0x3DCCCCCD} poke=0x40100104:{0x40800000|0x3F000000}
// PON_TEST: poke=0x40100108:{0|0x41200000|0xBF800000}
// PON_TEST: poke=0x40200100:{0x3F800000|0x42C80000} poke=0x40200104:{0xC0000000|0} poke=0x40200108:{0x3E800000|0x45000000}
PON_FUNC(0x00132327) void Pfx_PlaySound(PfxEmitter* e, const f32* velocity, const f32* pos) {
    if (e->def->flags0C & 2) {
        f32 len2 = velocity[0] * velocity[0] + velocity[1] * velocity[1] + velocity[2] * velocity[2];
        Pfx_Fn_0010F070(pos[0], pos[1], pos[2], e->m_1AC, (f32)(sqrt((f64)len2) * 30.0f));
    } else if (e->sound == -1) {
        Pfx_EnsureSound_00022E10();
        if (g_pfxSound_002EA6D8->Play_000CB7B3(e->def->soundId, e->def->soundKind, Pfx_SoundCallback, e, 0,
                                                &e->sound) == 1) {
            Pfx_EnsureSound_00022E10();
            g_pfxSound_002EA6D8->SetPosition_000CAF7C(e->sound, e->def->soundKind, pos[0], pos[1], pos[2]);
        }
    }
}

// Per-frame attachments of an emitter: the attached object (+8) gets the
// emitter's position out of its matrix's space (and is released when its
// flag +2 bit 0 is set: +1 bit 7 cleared); the sound follows the emitter; an
// emitter that follows an actor's bone takes the bone's matrix (or the
// actor's matrix and position when the bone is missing) and position, and
// stops when the actor is gone (+0x94 == -1).
// PON_FIXTURE attach: poke=0x4F000278:{0|0x40400000|0x40400000} poke=0x40400000:{0|0x10000|0x1FF00}
// PON_FIXTURE attach: poke=0x4F000280:{0|0x40500100|0x40500100} poke=0x4F0002A8:{0xFFFF0200|0x00030000|0x00020200}
// PON_FIXTURE attach: poke=0x40500194:{-1|0|0|5} poke=0x405002A0:int
// PON_FIXTURE attach: poke=0x405001CC:float poke=0x405001D0:float poke=0x405001D4:float
// PON_TEST: args=0x4F000100 ret=void seeds=192 use=sound use=def use=mat use=attach
// PON_TEST: poke=0x4F00022C:{0|8|0x40000000} poke=0x4F000224:{0|8|0xFFFFFFF7} poke=0x4F00027C:{-1|7}
// PON_TEST: poke=0x4F000100:{0x4CBEBC20|0xCCBEBC20|0x3F800000|0x3DCCCCCD|0xC2F6E979} poke=0x4F000104:{0x4CBEBC20|0xCCBEBC20|0x3F800000|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: poke=0x4F000108:{0x4CBEBC20|0xCCBEBC20|0x40400000|0x3DCCCCCD|0xC2F6E979}
// PON_TEST: stub=0x000AF14C:{0|1|0x100} out=0x000AF14C:1@0x30:float out=0x000AF14C:1@0x34:float out=0x000AF14C:1@0x38:float
// PON_TEST: deref=0x0012FF28:0:12 deref=0x00130131:0:12
PON_FUNC(0x00132423) void Pfx_UpdateAttachments(PfxEmitter* e) {
    if (e->attached != NULL) {
        f32* m = NULL;
        if (e->flags128 & 0x08000000)
            m = e->matrix;
        else if (e->matrixPtr != NULL)
            m = e->matrixPtr;
        f32 x = e->pos[0], y = e->pos[1], z = e->pos[2];
        if (m != NULL && !(e->flags12C & 8))
            Pfx_Transform(&x, &y, &z, m, (e->def->flags12 & 2) != 0);
        f32* target = (f32*)(e->attached + 8);
        target[0] = x;
        target[1] = y;
        target[2] = z;
        if (e->attached[2] & 1) {
            e->attached[1] &= 0x7F;
            e->attached = NULL;
        }
    }
    if (e->sound != -1) {
        Pfx_EnsureSound_00022E10();
        g_pfxSound_002EA6D8->SetPosition_000CAF7C(e->sound, e->def->soundKind, e->pos[0], e->pos[1], e->pos[2]);
    }
    if (e->actor == NULL || e->boneIndex == -1)
        return;
    if (*(s32*)(e->actor + 0x94) == -1) {
        e->Stop(0);
        return;
    }
    f32 mat[16];
    f32 v[3];
    if (PfxActor_GetBoneMatrix_000AF14C(e->actor, e->boneIndex, mat, 0)) {
        v[0] = mat[12];
        v[1] = mat[13];
        v[2] = mat[14];
    } else {
        Pfx_Mat4Assign_001101ED(mat, (f32*)(e->actor + 0x40));
        const f32* p = (const f32*)(e->actor + 0xCC);
        v[0] = p[0];
        v[1] = p[1];
        v[2] = p[2];
    }
    e->m_164 = *(s32*)(e->actor + 0x1A0);
    if (!(e->flags1A8 & 0x200))
        e->SetMatrix(mat, 0x08000000);
    if (e->flags124 & 8)
        e->SetPosAttached(v, 1);
    else
        e->SetPos(v, 0);
}
