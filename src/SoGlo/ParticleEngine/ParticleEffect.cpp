// ParticleEffect.cpp - the SoGlo particle engine's effect TU (0x0012D460-0x00135783):
// the engine's random generator, the 2000-particle pool ("particlePnt2k"),
// the emitter's particle list, the per-particle updates (wobble, spin, texture
// frames, keyframed velocity / spin / colour / size with random spreads), the
// emitter's keyframed movement and emission rate, ParticleEffect's virtual
// methods and constructor, emitter state helpers, the particle initialisation,
// emitter sounds and attachments, the emitter creator and the effect update.
//
// Bounds (observed): the effect-WAD TU (ParticleEngine.cpp) ends at
// 0x0012D45F; this TU's .rdata starts with the FLT_EPSILON / FLT_MAX / pi
// triplet at 0x002A7724 ("particlePnt2k", "This particle effect demands a
// matrix...", the ParticleEffect vftable 0x002A7790, "EmitKF", "ParticleEffect",
// "You can't have more than 2000 particles...", 32000.0) and its .data with the
// random seeds at 0x002D7D44 (then a 0x50-entry table, a static std::string
// and the generator's multipliers 0x002D7EAC / 0x002D7EB0). ParticleEffect's
// slot 0 (0x0013489A) is its last function; SoGlo\ParticleEngine\SpaceWarps.cpp
// follows at 0x00135784. No __FILE__ string: the file name is a hypothesis
// after the class (RTTI .?AVParticleEffect@@, base ParticleEngine).
//
// The file is in three address ranges (0x0012D460-0x0012FD06,
// 0x0012FD07-0x001326BB, 0x001326BC-0x00135783), each with its externals,
// helpers and test fixtures. Most functions of the first range are
// ParticleEffect methods that do not use `this`; the effect update (0x00133CCC,
// 0x001343FB, 0x0013489A) calls them per particle with the emitter or its
// definition.
// Times are frames; angles are 1024 per turn (2.8444445 per degree).
#include "ParticleEffect.h"

#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include "unknown/VectorMath.h"
#include <pon/crt.h>

// ---- externals -------------------------------------------------------------------------
// The free particle list of the engine (SoGlo\particleMain.cpp): get / set
// g_particleEffect_0030F894->m_freeParticles.
PfxParticle* Pfx_FreeParticles_00137CFD();
void Pfx_SetFreeParticles_00137D06(PfxParticle* p);
PON_REF(0x00137CFD, &Pfx_FreeParticles_00137CFD);
PON_REF(0x00137D06, &Pfx_SetFreeParticles_00137D06);
PON_REF(0x0030F894, &g_particleEffect_0030F894);
// Particle drawing (SG particle elements, cdecl): camera-facing quads, the
// variant used for emitters with flags124 0x08 (drawn twice when flags130
// 0x40000 is set, the first time without it), and the default.
void SgParticle_Fn_00166716(PfxParticle* p);
void SgParticle_Fn_001671C5(PfxParticle* p);
void SgParticle_Fn_00166B30(PfxParticle* p);
PON_REF(0x00166716, &SgParticle_Fn_00166716);
PON_REF(0x001671C5, &SgParticle_Fn_001671C5);
PON_REF(0x00166B30, &SgParticle_Fn_00166B30);
// Two values of an angle (1024 per turn; a polynomial sine / cosine pair,
// hypothesis), cdecl.
void Pfx_SinCos_00067607(s32 angle, f32* a, f32* b);
PON_REF(0x00067607, &Pfx_SinCos_00067607);
// Clamps the four components to 0..max (SX2Game.cpp).
void __thiscall Colour_Clamp(Vec4* colour, f32 max);
PON_REF(0x0003F9F6, &Colour_Clamp);

// ---- globals ---------------------------------------------------------------------------
// The random generator (multiply-with-carry, two 16-bit halves).
PON_DATA(0x002D7D44) u32 g_pfxSeedA_002D7D44 = 0x1F123BB5;
PON_DATA(0x002D7D48) u32 g_pfxSeedB_002D7D48 = 0x159A55E5;
PON_DATA(0x002D7EAC) u32 g_pfxRandMulB = 0x6EA0;
PON_DATA(0x002D7EB0) u32 g_pfxRandMulA = 0x4A82;
// Number of particle pools allocated (only one ever is).
PON_DATA(0x0030F7FC) s32 g_pfxPools;

// ---- helpers ---------------------------------------------------------------------------
static inline PfxKeyState* Keys(PfxParticle* p) {
    return (PfxKeyState*)p->m_DC;
}

// Every key function first searches the key ranges for the time without
// using the result (and always tests the first range): dead code.
static inline void Pfx_FindRange(PfxKeyTable* k, s32 t) {
    for (s32 i = 0; i < k->numRanges; i++) {
        if (k->ranges->first <= t && t <= k->ranges->last)
            break;
    }
}

// Random offsets of the spread keys, computed on the x87 stack (u32 -> x87
// exactly) and rounded once: [0, range), (-range, 0], [-range, range).
static inline f32 Pfx_RandUp(u32 r, f32 range) {
    return (f32)((x87)r * range * 0x1p-32L);
}
static inline f32 Pfx_RandDown(u32 r, f32 range) {
    return (f32) - ((x87)r * range * 0x1p-32L);
}
static inline f32 Pfx_RandAround(u32 r, f32 range) {
    return (f32)((x87)r * range * 0x1p-31L - range);
}

static const f32 kDegreesToAngle = 2.8444445f;   // 1024 / 360

// ---- test fixtures ---------------------------------------------------------------------
// "lists": the key tables 0x40400000 (ranges 0x40410000, 0-3 of them): every
// key list pointer is list A (0x40600000) or B (0x40600100), counts 0-4, keys
// with small times (values: exact ones, 0..255 colours, random floats).
// PON_FIXTURE lists: poke=0x40400020:{0|1|3} poke=0x40400024:0x40410000 poke=0x40600000:{2|3|1|4} poke=0x40600004:{0x3F800000|0x42C80000|0xC1200000|0x3F9D70A4|0xC2F6E979}
// PON_FIXTURE lists: poke=0x40600008:{0|3|12} poke=0x4060000C:{0xC0000000|0x41F00000|0x3F9D70A4|0xC2F6E979} poke=0x40600010:{5|10|200} poke=0x40600014:{0x3E800000|0x3F9D70A4|0xC2F6E979}
// PON_FIXTURE lists: poke=0x40600018:{8|50} poke=0x4060001C:float poke=0x40600020:100 poke=0x40600100:{3|0|2|4}
// PON_FIXTURE lists: poke=0x40600104:{0x40400000|0x3F9D70A4|0xC2F6E979} poke=0x40600108:{1|20} poke=0x4060010C:{0x437F0000|0x3F9D70A4|0xC2F6E979} poke=0x40600110:{6|9|1}
// PON_FIXTURE lists: poke=0x40600114:{0x42000000|0x3F9D70A4|0xC2F6E979} poke=0x40600118:{11|40} poke=0x4060011C:{0xBF800000|0x3F9D70A4|0xC2F6E979} poke=0x40600120:30
// PON_FIXTURE lists: poke=0x40400028:{0x40600000|0x40600100} poke=0x4040002C:{0x40600100|0x40600000} poke=0x40400030:{0x40600000|0x40600100} poke=0x40400034:{0x40600100|0x40600000}
// PON_FIXTURE lists: poke=0x40400038:{0x40600000|0x40600100} poke=0x4040003C:{0x40600100|0x40600000} poke=0x40400040:{0x40600000|0x40600100} poke=0x40400044:{0x40600100|0x40600000}
// PON_FIXTURE lists: poke=0x40400048:{0x40600000|0x40600100} poke=0x4040004C:{0x40600100|0x40600000} poke=0x40400050:{0x40600000|0x40600100} poke=0x40400054:{0x40600100|0x40600000}
// PON_FIXTURE lists: poke=0x40400058:{0x40600000|0x40600100} poke=0x4040005C:{0x40600100|0x40600000} poke=0x40400060:{0x40600000|0x40600100} poke=0x40400064:{0x40600100|0x40600000}
// PON_FIXTURE lists: poke=0x40400068:{0x40600000|0x40600100} poke=0x4040006C:{0x40600100|0x40600000} poke=0x40400070:{0x40600000|0x40600100} poke=0x40400074:{0x40600100|0x40600000}
// PON_FIXTURE lists: poke=0x40400078:{0x40600000|0x40600100} poke=0x4040007C:{0x40600100|0x40600000} poke=0x40400080:{0x40600000|0x40600100} poke=0x40400084:{0x40600100|0x40600000}
// PON_FIXTURE lists: poke=0x40400088:{0x40600000|0x40600100} poke=0x4040008C:{0x40600100|0x40600000} poke=0x40400090:{0x40600000|0x40600100}
// "pkeys": particle 0x40100100 of emitter 0x40200000 (key tables
// 0x40400000), key state 0x40300000 (or none), age, time scale, the emitter's
// time step and flags.
// PON_FIXTURE pkeys: poke=0x40100110:{0|0x3F800000|0xBF800000|0x3F9D70A4} poke=0x40100114:{0|0xBF800000|0x40400000|0} poke=0x40100118:{0|0x3F000000|0xC0000000}
// PON_FIXTURE pkeys: use=lists poke=0x401001DC:{0x40300000|0x40300000|0x40300000|0} poke=0x40100100:0x40200000 poke=0x40100160:{0x41200000|0x40A00000|0x42C80000|0|0x3F000000}
// PON_FIXTURE pkeys: poke=0x401001D8:{0x3F800000|0x3F000000|0x40000000} poke=0x40200144:float poke=0x40200148:{0x3F800000|0x40000000|0x40400000} poke=0x402001C8:0x40400000
// PON_FIXTURE pkeys: poke=0x40200128:{0|0x08000000|0x00038000|0x08007000|0x0803F000|0xFFFFFF9C|0x00012000} poke=0x40200090:{0|0x40500000} poke=0x4020012C:{0|0x40000|8|0x40008} poke=0x40200134:int
// PON_FIXTURE pkeys: poke=0x40200138:int poke=0x40300000:{0|0x01000100|0x00010001|0x02010002} poke=0x40300004:{0|0x00010100|0x01000001} poke=0x40300008:{0|0x01000001|0x00010100}
// PON_FIXTURE pkeys: poke=0x4030000C:{0|0x00010000|0x01010101|0x01000000} poke=0x40300010:{0|0x00010100|0x01000001|0x00000101}
// "spread": the generator's values (0 and the u32 -> float correction edges).
// PON_FIXTURE spread: stub=0x0012D4BA:{0|1|0x80000000|0xFFFFFFFF|0x7FFFFFFF|0x12345678|0xFFFFFF9C|0x80000001|0xC0000000}
// "ekeys": def 0x40000100 (key delay 0 / 5 / -2), emitter 0x40100100 with its
// time and key tables 0x40400000 (its key state: indices 0-2, random rates).
// PON_FIXTURE ekeys: use=lists poke=0x40000130:{0|0x00050000|0xFFFE0000} poke=0x40100244:{0x41200000|0x40A00000|0|0x42C80000|0x3F9D70A4|0xC2F6E979} poke=0x401002C8:0x40400000
// PON_FIXTURE ekeys: poke=0x40400000:{0|0x00010000|0x01000100|0x02010001} poke=0x40400004:{0|0x0100|0x0201} poke=0x4010021C:{0|1|2}
// "render": emitter `this` (flags12C) with three particles of emitters
// 0x40600000 / 0x40610000 / 0x40620000 (flags124 / flags130 combinations).
// PON_FIXTURE render: poke=0x4F00022C:{0|0|0x10|0x80} poke=0x4F00026C:{0|0x40500000|0x40500000} poke=0x40500000:0x40600000 poke=0x40500084:0x40500100
// PON_FIXTURE render: poke=0x40500100:0x40610000 poke=0x40500184:0x40500200 poke=0x40500200:0x40620000 poke=0x40500284:0
// PON_FIXTURE render: poke=0x40600124:{4|5|8|0xC|1|0} poke=0x40600130:{0|0x40000} poke=0x40610124:{8|4|0|0xD} poke=0x40610130:{0x40000|0}
// PON_FIXTURE render: poke=0x40620124:{0xC|4|9|8} poke=0x40620130:{0x40000|0xFFFFFFFF}
// "xform": out 0x40000100, in 0x40100100, emitter 0x40200100 (own matrix,
// followed matrix 0x40300000 or none, no-transform flag).
// PON_FIXTURE xform: poke=0x40200228:{0|0x08000000|0x08000000|0x18000000} poke=0x40200190:{0|0x40300000|0x40300000} poke=0x4020022C:{0|0|8|0xFFFFFFF7}
// "wobble": emitter 0x40000100 (flags124, matrix setup for the executed
// ToWorld), particle 0x40100100 with phases 0x10 / 0x20 / 0x3FE and small
// speeds; the sine table entries those phases reach (the table is filled at
// run time) and dt 0 / 1 / 2.
// PON_FIXTURE wobble: execute=0x0012D625 poke=0x40000224:{0|0x10000|0x70000|0x60000|0xFFFFFFFF} poke=0x40000228:{0|0x08000000} poke=0x40000190:{0|0x40300000}
// PON_FIXTURE wobble: poke=0x4000022C:{0|0|8} poke=0x40100170:{0|2|0xFFFFFFFD|0xFFFFFFFF} poke=0x401001C0:{0x00030010|0xFFFD0010} poke=0x401001C4:{0x00200007|0x0020FFF9}
// PON_FIXTURE wobble: poke=0x401001C8:{0x00070005|0xFFF9FFFB|0x00400005} poke=0x401001CC:{0x000103FE|0x000003FE} poke=0x401001D0:{0x00000007|0x0000FFF9} poke=0x0030C050:{0x3E800000|0x3F9D70A4|0xC2F6E979}
// PON_FIXTURE wobble: poke=0x0030C05C:{0xBF000000|0x3F9D70A4|0xC2F6E979} poke=0x0030C068:{0x3F3504F3|0x3F9D70A4|0xC2F6E979} poke=0x0030C094:{0xBF3504F3|0x3F9D70A4|0xC2F6E979} poke=0x0030C074:{0x3F7FFFFF|0x3F9D70A4|0xC2F6E979} poke=0x0030C080:{0xBE19999A|0x3F9D70A4|0xC2F6E979}
// PON_FIXTURE wobble: poke=0x0030C0A8:{0x3F000000|0x3F9D70A4|0xC2F6E979} poke=0x0030C0BC:{0x3DCCCCCD|0x3F9D70A4|0xC2F6E979} poke=0x0030C0D0:{0xBF800000|0x3F9D70A4|0xC2F6E979} poke=0x0030D420:{0x3F7FFEC4|0x3F9D70A4|0xC2F6E979}
// PON_FIXTURE wobble: poke=0x0030D424:{0x3F7FFFB1|0x3F9D70A4|0xC2F6E979} poke=0x0030C428:{0x3F800000|0x3F9D70A4|0xC2F6E979}
// "spin": flags for the three bounces, limits 90 / 45 / 30 degrees (256 /
// 128 / 85.33 angle units: angles exactly on a limit stay), angles on and
// around the limits, speeds 0 / +-5.
// PON_FIXTURE spin: poke=0x40000228:{0|0x20000000} poke=0x40000224:{0|2|0x100|0x102} poke=0x40000230:{0|0x800} poke=0x40100100:0x40200000
// PON_FIXTURE spin: poke=0x40200044:{0x002D005A|0x005A002D} poke=0x40200048:{0x0000001E|0x00000000} poke=0x4010019C:{0x00050100|0xFFFB0101|0x0000FF00|0x0005FEFF|0x00000010} poke=0x401001A0:{0x00050080|0xFFFB0081|0x0000FF80|0x0005FF7F}
// PON_FIXTURE spin: poke=0x40100174:{0x00050055|0xFFFB0056|0x0000FFAB|0x0005FFAA|0}
// "frames": the three animation modes with frame counts 8 / 16 / 1, first
// frame 3 / 16, the def's rate and random range, frames below / inside /
// past the range, the random frame timer's states and stubbed random values.
// PON_FIXTURE frames: poke=0x40000224:{0x03000000|0x01000000|0x1000|0x4000|0x5000|0x01001000|0x02000000|0x02000000|0x02000000|0|0x02004000|0x02000000|0x02000000|0x02000000} poke=0x40000214:0x40200000 poke=0x402001E4:{0x3F800000|0x3F000000|0|0x40000000|0x7FC00000} poke=0x402001DC:{0x00000010|5|0}
// PON_FIXTURE frames: poke=0x402001E0:{2|0|7|3} poke=0x4000021C:{0x00080000|0x00100000|0x00010000} poke=0x40000218:{3|0x10} poke=0x40100168:{0x40A00000|0x40E00000|0x3F800000|0x41700000|0xBF800000|0x40F00000}
// PON_FIXTURE frames: poke=0x4010016C:{2|0|6} poke=0x40100164:{0x41200000|0x40000000|0} poke=0x40100160:{0x41200000|0|0x3F000000} poke=0x40100180:{0xBF800000|0x3F800000|0x3F000000|0x40000000|0|0x7FC00000|0xBF800000|0x3F800000}
// PON_FIXTURE frames: stub=0x0012D4BA:{0|0x80000000|0xFFFFFFFF|0x12345678|0x7FFFFFFF|0xFFFFFF9C|0x2AAAAAAA|0x7FFFFFFF|0x7FFFFFFF}

// ---- the emitter's particles -----------------------------------------------------------
// Unlinks `p` (after *prev; NULL: the head) and returns it to the free list;
// returns the particle that follows it.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr poke=0x40000100:{0|0x40500000} poke=0x40100184:0x40600000
// PON_TEST: stub=0x00137CFD:0x40700000
PON_FUNC(0x0012D460) PfxParticle* PfxEmitter::RemoveParticle(PfxParticle** prev, PfxParticle* p) {
    p->owner = NULL;
    if (*prev == NULL) {
        particles = p->next;
        p->next = Pfx_FreeParticles_00137CFD();
        Pfx_SetFreeParticles_00137D06(p);
        return particles;
    }
    (*prev)->next = p->next;
    p->next = Pfx_FreeParticles_00137CFD();
    Pfx_SetFreeParticles_00137D06(p);
    return (*prev)->next;
}

// PON_TEST: ret=int seeds=128 poke=0x002D7D44:int poke=0x002D7D48:int poke=0x002D7EAC:{0x6EA0|0x9069|0xFFFFFFFF} poke=0x002D7EB0:{0x4A82|0x4650|0x80000001}
PON_FUNC(0x0012D4BA) u32 Pfx_Rand() {
    u32 a = (g_pfxSeedA_002D7D44 & 0xFFFF) * g_pfxRandMulA + (g_pfxSeedA_002D7D44 >> 16);
    u32 b = (g_pfxSeedB_002D7D48 & 0xFFFF) * g_pfxRandMulB + (g_pfxSeedB_002D7D48 >> 16);
    g_pfxSeedB_002D7D48 = b;
    g_pfxSeedA_002D7D44 = a;
    return (b & 0xFFFF) + (a << 16);
}

// Draws the particles (unless flags12C 0x10 / 0x80): by their emitter's flags124,
// 0x04 without 0x09 camera-facing (hypothesis), 0x08 the second kind (twice
// with flags130 0x40000, which is cleared for the first call), else the default.
// PON_TEST: conv=thiscall ret=void seeds=96 use=render
PON_FUNC(0x0012D503) void PfxEmitter::Render() {
    if (flags12C & 0x90)
        return;
    for (PfxParticle* p = particles; p != NULL; p = p->next) {
        u32 flags = p->owner->flags124;
        if ((flags & 4) && !(flags & 9)) {
            SgParticle_Fn_00166716(p);
        } else if (flags & 8) {
            if (p->owner->flags130 & 0x40000) {
                p->owner->flags130 &= ~0x40000;
                SgParticle_Fn_001671C5(p);
                p->owner->flags130 |= 0x40000;
            }
            SgParticle_Fn_001671C5(p);
        } else {
            SgParticle_Fn_00166B30(p);
        }
    }
}

// The pool: 2000 particles chained into the free list (the last one's link
// stays 0 from the clear); only the first call allocates.
// PON_TEST: ret=void poke=0x0030F7FC:{0|1|0|-1} poke=0x002EFB00:0x00046B8A stub=0x00046B8A:0x40800000
// PON_TEST: poke=0x0030F894:0x40700000
PON_FUNC(0x0012D574) void Pfx_AllocParticles() {
    if (g_pfxPools >= 1)
        return;
    PfxParticle* pool = (PfxParticle*)g_pfnAlloc(2000 * sizeof(PfxParticle), "particlePnt2k");
    g_particleEffect_0030F894->m_pool = pool;
    memset(pool, 0, 2000 * sizeof(PfxParticle));
    pool->m_DC = NULL;
    PfxParticle* p = pool;
    for (s32 i = 1999; i != 0; i--) {
        p->next = p + 1;
        p[1].m_DC = NULL;
        p++;
    }
    g_particleEffect_0030F894->m_freeParticles = pool;
    g_pfxPools++;
}

// Takes a free particle (allocating the pool the first time) and puts it at
// the head of the emitter's list. The argument is not used.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x0030F894:0x40700000 poke=0x40700054:{0|0x40800000|0x40800000}
// PON_TEST: poke=0x40800084:int poke=0x0030F7FC:{0|1} stub=0x0012D574:int
PON_FUNC(0x0012D5E1) PfxParticle* PfxEmitter::NewParticle(void*) {
    PfxParticle* p = g_particleEffect_0030F894->m_freeParticles;
    if (p == NULL) {
        if (g_pfxPools >= 1)
            return NULL;
        Pfx_AllocParticles();
        p = g_particleEffect_0030F894->m_freeParticles;
    }
    g_particleEffect_0030F894->m_freeParticles = p->next;
    p->next = particles;
    particles = p;
    return p;
}

// ---- transforms ------------------------------------------------------------------------
// Rotates `in` by the emitter's matrix (own one with flags128 0x08000000, else
// the one it follows); copies it without one or with flags12C 0x08.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=xform
PON_FUNC(0x0012D625) void ParticleEffect::ToWorld(f32* out, const f32* in, PfxEmitter* e) {
    const f32* m;
    if (e->flags128 & 0x08000000) {
        m = e->matrix;
    } else {
        m = e->matrixPtr;
        if (m == NULL)
            goto copy;
    }
    if (m != NULL && !(e->flags12C & 8)) {
        out[0] = m[8] * in[2] + m[4] * in[1] + m[0] * in[0];
        out[1] = m[1] * in[0] + m[9] * in[2] + m[5] * in[1];
        out[2] = m[2] * in[0] + m[10] * in[2] + m[6] * in[1];
        return;
    }
copy:
    out[0] = in[0];
    out[1] = in[1];
    out[2] = in[2];
}

// The inverse rotation: by the rows of prevMatrix (when the emitter has a
// matrix at all).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=xform
PON_FUNC(0x0012D6FA) void ParticleEffect::ToEmitter(f32* out, const f32* in, PfxEmitter* e) {
    const f32* m;
    if (e->flags128 & 0x08000000) {
        m = e->matrix;
    } else {
        m = e->matrixPtr;
        if (m == NULL)
            goto copy;
    }
    if (m != NULL && !(e->flags12C & 8)) {
        const f32* r = e->prevMatrix;
        out[0] = r[2] * in[2] + r[1] * in[1] + r[0] * in[0];
        out[1] = r[4] * in[0] + r[6] * in[2] + r[5] * in[1];
        out[2] = r[8] * in[0] + r[10] * in[2] + r[9] * in[1];
        return;
    }
copy:
    out[0] = in[0];
    out[1] = in[1];
    out[2] = in[2];
}

// ---- particle motion -------------------------------------------------------------------
// Advances the three wobble phases and builds the wobble offset (sine table
// for x / y, its cosine part for z, by flags124 0x10000 / 0x20000 / 0x40000)
// in world space: added to the velocity (flags70 0x02), else it replaces last
// frame's offset in the position.
// PON_TEST: conv=thiscall args=ptr,ptr,{0|0x3F800000|0x40000000} ret=void seeds=96 use=wobble
PON_FUNC(0x0012D7EB) void ParticleEffect::Wobble(PfxEmitter* e, PfxParticle* p, f32 dt) {
    f32 in[3];
    f32 out[3];
    in[0] = 0.0f;
    in[1] = 0.0f;
    in[2] = 0.0f;
    f32 s0 = (f32)p->wobbleSpeed0 * dt;
    f32 s1 = (f32)p->wobbleSpeed1 * dt;
    f32 s2 = (f32)p->wobbleSpeed2 * dt;
    p->wobblePhase0 += (s16)(s32)s0;
    u32 phase0 = p->wobblePhase0;
    p->wobblePhase1 += (s16)(s32)s1;
    u32 phase1 = p->wobblePhase1;
    p->wobblePhase2 += (s16)(s32)s2;
    u32 phase2 = p->wobblePhase2;
    u32 flags = e->flags124;
    if (flags & 0x10000)
        in[0] = (f32)p->wobbleAmp0 * g_sinTable[phase0 & 0x3FF];
    if (flags & 0x20000)
        in[1] = (f32)p->wobbleAmp1 * g_sinTable[phase1 & 0x3FF];
    if (flags & 0x40000)
        in[2] = (f32)p->wobbleAmp2 * g_sinTable[0x100 + (phase2 & 0x3FF)];
    ToWorld(out, in, e);
    if (p->flags70 & 2) {
        p->vel[0] = p->vel[0] + out[0];
        p->vel[1] = p->vel[1] + out[1];
        p->vel[2] = p->vel[2] + out[2];
    } else {
        p->pos[0] = p->pos[0] - p->wobble[0];
        p->pos[1] = p->pos[1] - p->wobble[1];
        p->pos[2] = p->pos[2] - p->wobble[2];
        p->wobble[0] = out[0];
        p->wobble[1] = out[1];
        p->wobble[2] = out[2];
    }
}

// Reverses a rotation speed when its angle leaves +-limit degrees.
static inline void Pfx_Bounce(s16 angle, s16 limit, s16* speed) {
    f32 a = (f32)angle;
    s32 l = limit;
    if (a > (f32)l * kDegreesToAngle || (f32)-l * kDegreesToAngle > a)
        *speed = -*speed;
}

// Spins the particle's two tilts and its 2D spin (bouncing at the emitter's
// limits with flags128 0x20000000 / flags124 0x02 / 0x100); each moving
// angle's sine / cosine pair is taken before the step (tilt0 also while
// flags130 0x800 is set).
// PON_TEST: conv=thiscall args=ptr,ptr,{0x3F800000|0x3F000000|0xBF800000|0x40490FDB} ret=void seeds=128 use=spin
PON_FUNC(0x0012D994) void ParticleEffect::Spin(PfxEmitter* e, PfxParticle* p, f32 dt) {
    if (e->flags128 & 0x20000000)
        Pfx_Bounce(p->tilt0, p->owner->spinLimit[0], &p->tilt0Speed);
    if (e->flags124 & 2)
        Pfx_Bounce(p->tilt1, p->owner->spinLimit[1], &p->tilt1Speed);
    if (e->flags124 & 0x100)
        Pfx_Bounce(p->spin, p->owner->spinLimit[2], &p->spinSpeed);
    if (p->tilt0Speed != 0 || (e->flags130 & 0x800)) {
        Pfx_SinCos_00067607(p->tilt0, &p->tiltSin[0], &p->tiltCos[0]);
        p->tilt0 += (s16)(s32)((f32)p->tilt0Speed * dt);
    }
    if (p->tilt1Speed != 0) {
        Pfx_SinCos_00067607(p->tilt1, &p->tiltSin[1], &p->tiltCos[1]);
        p->tilt1 += (s16)(s32)((f32)p->tilt1Speed * dt);
    }
    if (p->spinSpeed != 0) {
        Pfx_SinCos_00067607(p->spin, &p->spinSin, &p->spinCos);
        p->spin += (s16)(s32)((f32)p->spinSpeed * dt);
    }
}

// The 2D spin alone.
// PON_TEST: conv=thiscall args=ptr,ptr,{0x3F800000|0x3F000000|0xBF800000|0x40490FDB} ret=void seeds=96 use=spin
PON_FUNC(0x0012DB1C) void ParticleEffect::SpinOnly(PfxEmitter* e, PfxParticle* p, f32 dt) {
    if (e->flags124 & 0x100)
        Pfx_Bounce(p->spin, p->owner->spinLimit[2], &p->spinSpeed);
    if (p->spinSpeed != 0) {
        Pfx_SinCos_00067607(p->spin, &p->spinSin, &p->spinCos);
        p->spin += (s16)(s32)((f32)p->spinSpeed * dt);
    }
}

// Texture frame animation. flags124 0x1000000 + 0x2000000: the def's rate,
// wrapping (below the start frame: the last frame; past the last: the start);
// 0x1000000 / 0x1000 / 0x4000 (0x4000: the whole range over the particle's
// life): wrapping, or with 0x1000 stepping back instead; 0x2000000 alone:
// a random frame from the emitter's first frame each time the timer passes 1
// (the start of the timer: a negative timer).
// PON_TEST: conv=thiscall args=ptr,ptr,{0x3F800000|0x3F000000|0x40000000|0x3F9D70A4|0xC2F6E979} ret=void seeds=384 use=frames
PON_FUNC(0x0012DB9A) void ParticleEffect::AnimateFrame(PfxEmitter* e, PfxParticle* p, f32 dt) {
    u32 flags = e->flags124;
    if ((flags & 0x1000000) && (flags & 0x2000000)) {
        f32 frame = e->def->frameRate * dt + p->frame;
        s32 start = p->frameStart;
        p->frame = frame;
        s32 i = (s32)(frame + 0.5f);
        if (i < start) {
            p->frame = (f32)(e->numFrames - 1);
            return;
        }
        if (i < e->numFrames)
            return;
        p->frame = (f32)start;
        return;
    }
    if (flags & 0x1005000) {
        f32 rate;
        if (flags & 0x4000)
            rate = (f32)(e->numFrames - 1) / (p->life + p->age);
        else
            rate = e->def->frameRate;
        f32 step = rate * dt;
        s32 start = p->frameStart;
        f32 frame = p->frame + step;
        s32 i = (s32)(frame + 0.5f);
        p->frame = frame;
        if (i < start) {
            if (e->flags124 & 0x1000)
                p->frame = frame - step;
            else
                p->frame = (f32)(e->numFrames - 1);
            return;
        }
        if (i < e->numFrames)
            return;
        if (e->flags124 & 0x1000)
            p->frame = frame - step;
        else
            p->frame = (f32)start;
        return;
    }
    if (flags & 0x2000000) {
        PfxEmitterDef* def = e->def;
        if (def->frameRate == 0.0f)
            return;
        s32 now = (s32)(p->frame + 0.5f);
        u32 r = Pfx_Rand();
        s32 range = def->frameRangeEnd - def->frameRangeStart - 1;
        s32 offset = (s32)((x87)r * (x87)range * 0x1p-32L + 0.5L);
        if (offset < 0)
            offset = 0;
        if (0.0f > p->frameTimer) {
            p->frame = (f32)(s32)(e->firstFrame + offset);
            p->frameStart = (s16)now;
            p->frameTimer = 1.0f;
        } else if (p->frameTimer >= 1.0f) {
            p->frame = (f32)(s32)(e->firstFrame + offset);
            p->frameStart = (s16)now;
            p->frameTimer = 0.0f;
        }
        p->frameTimer = e->def->frameRate * dt + p->frameTimer;
    }
}

// ---- particle keys ---------------------------------------------------------------------
// A key time of the particle: odd times are stretched by the emitter's time
// step when it is above 1, then scaled by the particle's time scale (rounded).
// PON_TEST: args=ptr,int seeds=128 poke=0x40000100:0x40600000 poke=0x40600148:{0x3F800000|0x40400000|0x3FC00000|0x7FC00000|0x40000000}
// PON_TEST: poke=0x400001D8:{0x3F800000|0x3F000000|0x40200000|0x7FC00000|0x3F800001}
PON_FUNC(0x0012DDC4) s32 Pfx_ScaleTime(PfxParticle* p, s32 time) {
    f32 step = p->owner->timeStep;
    if (step > 1.0f && (time & 1))
        time += (s32)(step - 1.0f);
    if (p->timeScale == 1.0f)
        return time;
    return (s32)((f32)time * p->timeScale + 0.5f);
}

// One axis of the velocity keys: when the particle reaches the time of its
// current key, the first key's value is added to the velocity and the rate
// towards the next key is set.
static inline void Pfx_KeyVelAxis(PfxParticle* p, s32 axis, s32 n, s32 age, f32* v) {
    u8 index = Keys(p)->velKey[axis];
    PfxKey* key = &p->owner->keyTable->velKeys[axis]->keys[index];
    if (Pfx_ScaleTime(p, key->time) <= age && index + 1 < n) {
        if (index == 0)
            v[axis] = key->value + v[axis];
        f32 cur = v[axis];
        Keys(p)->velKey[axis]++;
        PfxKey* next = &p->owner->keyTable->velKeys[axis]->keys[Keys(p)->velKey[axis]];
        f32 d = cur - next->value;
        s32 t1 = Pfx_ScaleTime(p, next->time);
        s32 t0 = Pfx_ScaleTime(p, key->time);
        Keys(p)->velRate[axis] = d / (f32)(t0 - t1);
    }
}

// Keyframed velocity, applied in emitter space.
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=160 use=pkeys execute=0x0012DDC4,0x0012D625,0x0012D6FA
PON_FUNC(0x0012DE22) void ParticleEffect::KeyVelocity(PfxEmitterDef*, PfxParticle* p, f32 dt) {
    if (p->m_DC == NULL)
        return;
    s32 age = (s32)(p->age + 0.5f);
    PfxEmitter* e = p->owner;
    PfxKeyTable* k = e->keyTable;
    Pfx_FindRange(k, (s32)(e->time + 0.5f));
    s32 nx = k->velKeys[0]->count;
    s32 ny = k->velKeys[1]->count;
    s32 nz = k->velKeys[2]->count;
    if (nx <= 1 && ny <= 1 && nz <= 1)
        return;
    f32 v[3];
    ToEmitter(v, p->vel, e);
    if (nx > 1)
        Pfx_KeyVelAxis(p, 0, nx, age, v);
    if (ny > 1)
        Pfx_KeyVelAxis(p, 1, ny, age, v);
    if (nz > 1)
        Pfx_KeyVelAxis(p, 2, nz, age, v);
    const f32* rate = Keys(p)->velRate;
    v[0] = rate[0] * dt + v[0];
    v[1] = rate[1] * dt + v[1];
    v[2] = rate[2] * dt + v[2];
    ToWorld(p->vel, v, p->owner);
}

// One axis of the velocity spread keys: the first key adds a random value
// (up / down / around by the emitter's flags128), the rate aims at a random
// value of the next key (around: on the side of the current velocity).
static inline void Pfx_KeyVelSpreadAxis(PfxParticle* p, s32 axis, s32 n, s32 age, f32* v, u32 up, u32 down) {
    u8 index = Keys(p)->velSpreadKey[axis];
    PfxEmitter* e = p->owner;
    PfxKey* key = &e->keyTable->velSpreadKeys[axis]->keys[index];
    if (Pfx_ScaleTime(p, key->time) <= age && index + 1 < n) {
        if (index == 0) {
            u32 flags = e->flags128;
            u32 r = Pfx_Rand();
            f32 add;
            if (flags & up)
                add = Pfx_RandUp(r, key->value);
            else if (flags & down)
                add = Pfx_RandDown(r, key->value);
            else
                add = Pfx_RandAround(r, key->value);
            v[axis] = v[axis] + add;
        }
        f32 cur = v[axis];
        Keys(p)->velSpreadKey[axis]++;
        u32 flags = p->owner->flags128;
        PfxKey* next = &p->owner->keyTable->velSpreadKeys[axis]->keys[Keys(p)->velSpreadKey[axis]];
        f32 r2;
        if (flags & up) {
            r2 = Pfx_RandUp(Pfx_Rand(), next->value);
        } else if (flags & down) {
            r2 = Pfx_RandDown(Pfx_Rand(), next->value);
        } else {
            u32 r = Pfx_Rand();
            if (cur > 0.0f)
                r2 = Pfx_RandUp(r, next->value);
            else if (0.0f > cur)
                r2 = Pfx_RandDown(r, next->value);
            else
                r2 = Pfx_RandAround(r, next->value);
        }
        f32 d = cur - (r2 + cur);
        s32 t1 = Pfx_ScaleTime(p, next->time);
        s32 t0 = Pfx_ScaleTime(p, key->time);
        Keys(p)->velSpreadRate[axis] = d / (f32)(t0 - t1);
    }
}

// Random velocity spread keys; with flags12C 0x40000 the emitter's own random
// state is used (and kept) instead of the engine's.
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=512 use=pkeys use=spread
// PON_TEST: execute=0x0012DDC4,0x0012D625,0x0012D6FA,0x0012D4BA
PON_FUNC(0x0012E14E) void ParticleEffect::KeyVelocitySpread(PfxEmitterDef*, PfxParticle* p, f32 dt) {
    if (p->m_DC == NULL)
        return;
    s32 age = (s32)(p->age + 0.5f);
    PfxEmitter* e = p->owner;
    PfxKeyTable* k = e->keyTable;
    Pfx_FindRange(k, (s32)(e->time + 0.5f));
    s32 nx = k->velSpreadKeys[0]->count;
    s32 ny = k->velSpreadKeys[1]->count;
    s32 nz = k->velSpreadKeys[2]->count;
    if (nx <= 1 && ny <= 1 && nz <= 1)
        return;
    f32 v[3];
    ToEmitter(v, p->vel, e);
    u32 savedA, savedB;
    if (p->owner->flags12C & 0x40000) {
        savedA = g_pfxSeedA_002D7D44;
        g_pfxSeedA_002D7D44 = p->owner->seed[0];
        savedB = g_pfxSeedB_002D7D48;
        g_pfxSeedB_002D7D48 = p->owner->seed[1];
    }
    if (nx > 1)
        Pfx_KeyVelSpreadAxis(p, 0, nx, age, v, 0x1000, 0x8000);
    if (ny > 1)
        Pfx_KeyVelSpreadAxis(p, 1, ny, age, v, 0x2000, 0x10000);
    if (nz > 1)
        Pfx_KeyVelSpreadAxis(p, 2, nz, age, v, 0x4000, 0x20000);
    if (p->owner->flags12C & 0x40000) {
        p->owner->seed[0] = g_pfxSeedA_002D7D44;
        p->owner->seed[1] = g_pfxSeedB_002D7D48;
        g_pfxSeedA_002D7D44 = savedA;
        g_pfxSeedB_002D7D48 = savedB;
    }
    const f32* rate = Keys(p)->velSpreadRate;
    v[0] = rate[0] * dt + v[0];
    v[1] = rate[1] * dt + v[1];
    v[2] = rate[2] * dt + v[2];
    ToWorld(p->vel, v, p->owner);
}

// The particle's rotation speeds: tilt0, tilt1, spin.
static inline s16* Pfx_SpinSpeed(PfxParticle* p, s32 axis) {
    return axis == 0 ? &p->tilt0Speed : axis == 1 ? &p->tilt1Speed : &p->spinSpeed;
}

static inline void Pfx_KeySpinAxis(PfxParticle* p, s32 axis, s32 n, s32 age) {
    u8 index = Keys(p)->spinKey[axis];
    PfxKey* key = &p->owner->keyTable->spinKeys[axis]->keys[index];
    if (Pfx_ScaleTime(p, key->time) <= age && index + 1 < n) {
        s16* speed = Pfx_SpinSpeed(p, axis);
        f32 cur;
        if (Keys(p)->spinKey[axis] == 0) {
            cur = (f32)*speed + key->value;
            *speed = (s16)(s32)cur;
        } else {
            cur = (f32)*speed;
        }
        Keys(p)->spinKey[axis]++;
        PfxKey* next = &p->owner->keyTable->spinKeys[axis]->keys[Keys(p)->spinKey[axis]];
        f32 d = cur - next->value;
        s32 t1 = Pfx_ScaleTime(p, next->time);
        s32 t0 = Pfx_ScaleTime(p, key->time);
        Keys(p)->spinRate[axis] = d / (f32)(t0 - t1);
    }
}

// Keyframed rotation speeds; the rates are added once per call (not scaled by dt).
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=160 use=pkeys execute=0x0012DDC4
PON_FUNC(0x0012E8AB) void ParticleEffect::KeySpin(PfxEmitterDef*, PfxParticle* p, f32) {
    if (p->m_DC == NULL)
        return;
    s32 age = (s32)(p->age + 0.5f);
    PfxKeyTable* k = p->owner->keyTable;
    Pfx_FindRange(k, (s32)(p->owner->time + 0.5f));
    s32 nx = k->spinKeys[0]->count;
    s32 ny = k->spinKeys[1]->count;
    s32 nz = k->spinKeys[2]->count;
    if (nx <= 1 && ny <= 1 && nz <= 1)
        return;
    if (nx > 1)
        Pfx_KeySpinAxis(p, 0, nx, age);
    if (ny > 1)
        Pfx_KeySpinAxis(p, 1, ny, age);
    if (nz > 1)
        Pfx_KeySpinAxis(p, 2, nz, age);
    const f32* rate = Keys(p)->spinRate;
    p->tilt0Speed += (s16)(s32)rate[0];
    p->tilt1Speed += (s16)(s32)rate[1];
    p->spinSpeed += (s16)(s32)rate[2];
}

static inline void Pfx_KeySpinSpreadAxis(PfxParticle* p, s32 axis, s32 n, s32 age) {
    u8 index = Keys(p)->spinSpreadKey[axis];
    PfxKey* key = &p->owner->keyTable->spinSpreadKeys[axis]->keys[index];
    if (Pfx_ScaleTime(p, key->time) <= age && index + 1 < n) {
        s16* speed = Pfx_SpinSpeed(p, axis);
        f32 cur;
        if (index == 0) {
            u32 r = Pfx_Rand();
            cur = (f32)*speed + Pfx_RandAround(r, key->value);
            *speed = (s16)(s32)cur;
        } else {
            cur = (f32)*speed;
        }
        Keys(p)->spinSpreadKey[axis]++;
        PfxKey* next = &p->owner->keyTable->spinSpreadKeys[axis]->keys[Keys(p)->spinSpreadKey[axis]];
        u32 r = Pfx_Rand();
        f32 r2;
        if (cur > 0.0f)
            r2 = Pfx_RandUp(r, next->value);
        else if (0.0f > cur)
            r2 = Pfx_RandDown(r, next->value);
        else
            r2 = Pfx_RandAround(r, next->value);
        f32 d = cur - r2;
        s32 t1 = Pfx_ScaleTime(p, next->time);
        s32 t0 = Pfx_ScaleTime(p, key->time);
        Keys(p)->spinSpreadRate[axis] = d / (f32)(t0 - t1);
    }
}

// Random rotation speed spreads (rates added once per call).
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=192 use=pkeys use=spread execute=0x0012DDC4,0x0012D4BA
PON_FUNC(0x0012EB9A) void ParticleEffect::KeySpinSpread(PfxEmitterDef*, PfxParticle* p, f32) {
    if (p->m_DC == NULL)
        return;
    s32 age = (s32)(p->age + 0.5f);
    PfxKeyTable* k = p->owner->keyTable;
    Pfx_FindRange(k, (s32)(p->owner->time + 0.5f));
    s32 nx = k->spinSpreadKeys[0]->count;
    s32 ny = k->spinSpreadKeys[1]->count;
    s32 nz = k->spinSpreadKeys[2]->count;
    if (nx <= 1 && ny <= 1 && nz <= 1)
        return;
    if (nx > 1)
        Pfx_KeySpinSpreadAxis(p, 0, nx, age);
    if (ny > 1)
        Pfx_KeySpinSpreadAxis(p, 1, ny, age);
    if (nz > 1)
        Pfx_KeySpinSpreadAxis(p, 2, nz, age);
    const f32* rate = Keys(p)->spinSpreadRate;
    p->tilt0Speed += (s16)(s32)rate[0];
    p->tilt1Speed += (s16)(s32)rate[1];
    p->spinSpeed += (s16)(s32)rate[2];
}

// Keyframed colour (key values 0..255). Quirk: on reaching the first key the
// colour is left as it is; later keys set it to their value.
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=160 use=pkeys execute=0x0012DDC4,0x0003F9F6
PON_FUNC(0x0012F08E) void ParticleEffect::KeyColour(PfxEmitterDef*, PfxParticle* p, f32 dt) {
    if (p->m_DC == NULL)
        return;
    s32 age = (s32)(p->age + 0.5f);
    PfxKeyTable* k = p->owner->keyTable;
    Pfx_FindRange(k, (s32)(p->owner->time + 0.5f));
    s32 n[4];
    n[0] = k->colourKeys[0]->count;
    n[1] = k->colourKeys[1]->count;
    n[2] = k->colourKeys[2]->count;
    n[3] = k->colourKeys[3]->count;
    for (s32 i = 0; i < 4; i++) {
        if (n[i] <= 1)
            continue;
        u8 index = Keys(p)->colourKey[i];
        PfxKey* key = &p->owner->keyTable->colourKeys[i]->keys[index];
        if (Pfx_ScaleTime(p, key->time) <= age && index + 1 < n[i]) {
            f32 c;
            if (Keys(p)->colourKey[i] == 0) {
                c = p->colour[i];
            } else {
                c = key->value * 0.003921569f;
                p->colour[i] = c;
            }
            Keys(p)->colourKey[i]++;
            PfxKey* next = &p->owner->keyTable->colourKeys[i]->keys[Keys(p)->colourKey[i]];
            f32 d = c - next->value * 0.003921569f;
            s32 t1 = Pfx_ScaleTime(p, next->time);
            s32 t0 = Pfx_ScaleTime(p, key->time);
            p->colourRate[i] = d / (f32)(t0 - t1);
        }
    }
    p->colour[0] = p->colourRate[0] * dt + p->colour[0];
    p->colour[1] = p->colourRate[1] * dt + p->colour[1];
    p->colour[2] = p->colourRate[2] * dt + p->colour[2];
    p->colour[3] = p->colourRate[3] * dt + p->colour[3];
    Colour_Clamp((Vec4*)p->colour, 1.0f);
}

// Keyframed size: a key sets the size, the rate leads to the next key.
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=160 use=pkeys execute=0x0012DDC4
PON_FUNC(0x0012F48F) void ParticleEffect::KeySize(PfxEmitterDef*, PfxParticle* p, f32 dt) {
    if (p->m_DC == NULL)
        return;
    s32 age = (s32)(p->age + 0.5f);
    PfxKeyTable* k = p->owner->keyTable;
    Pfx_FindRange(k, (s32)(p->owner->time + 0.5f));
    s32 nx = k->sizeKeys[0]->count;
    s32 ny = k->sizeKeys[1]->count;
    if (nx <= 1 && ny <= 1)
        return;
    if (nx > 1) {
        PfxKey* key = &p->owner->keyTable->sizeKeys[0]->keys[Keys(p)->sizeKey[0]];
        if (Pfx_ScaleTime(p, key->time) <= age && Keys(p)->sizeKey[0] + 1 < nx) {
            f32 v = key->value;
            p->m_44 = v;
            Keys(p)->sizeKey[0]++;
            PfxKey* next = &p->owner->keyTable->sizeKeys[0]->keys[Keys(p)->sizeKey[0]];
            f32 d = v - next->value;
            s32 t1 = Pfx_ScaleTime(p, next->time);
            s32 t0 = Pfx_ScaleTime(p, key->time);
            p->sizeXRate = d / (f32)(t0 - t1);
        }
    }
    if (ny > 1) {
        PfxKey* key = &p->owner->keyTable->sizeKeys[1]->keys[Keys(p)->sizeKey[1]];
        if (Pfx_ScaleTime(p, key->time) <= age && Keys(p)->sizeKey[1] + 1 < ny) {
            f32 v = key->value;
            p->m_50 = v;
            Keys(p)->sizeKey[1]++;
            PfxKey* next = &p->owner->keyTable->sizeKeys[1]->keys[Keys(p)->sizeKey[1]];
            f32 d = v - next->value;
            s32 t1 = Pfx_ScaleTime(p, next->time);
            s32 t0 = Pfx_ScaleTime(p, key->time);
            p->sizeYRate = d / (f32)(t0 - t1);
        }
    }
    p->m_44 = p->sizeXRate * dt + p->m_44;
    p->m_50 = p->sizeYRate * dt + p->m_50;
}

// The second size keys: only the rates (+0x4C / +0x58) are set, not applied.
// Quirk: the y axis takes its current key from sizeKeys[1] (0x84) but its
// count and next key from size2Keys[1] (0x8C).
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=160 use=pkeys execute=0x0012DDC4
PON_FUNC(0x0012F67B) void ParticleEffect::KeySize2(PfxEmitterDef*, PfxParticle* p, f32) {
    if (p->m_DC == NULL)
        return;
    s32 age = (s32)(p->age + 0.5f);
    PfxKeyTable* k = p->owner->keyTable;
    Pfx_FindRange(k, (s32)(p->owner->time + 0.5f));
    s32 nx = k->size2Keys[0]->count;
    s32 ny = k->size2Keys[1]->count;
    if (nx > 1) {
        PfxKey* key = &k->size2Keys[0]->keys[Keys(p)->size2Key[0]];
        if (Pfx_ScaleTime(p, key->time) <= age && Keys(p)->size2Key[0] + 1 < nx) {
            f32 v = key->value;
            p->m_44 = v;
            Keys(p)->size2Key[0]++;
            PfxKey* next = &p->owner->keyTable->size2Keys[0]->keys[Keys(p)->size2Key[0]];
            f32 d = v - next->value;
            s32 t1 = Pfx_ScaleTime(p, next->time);
            s32 t0 = Pfx_ScaleTime(p, key->time);
            p->sizeX2Rate = d / (f32)(t0 - t1);
        }
    }
    if (ny > 1) {
        PfxKey* key = &p->owner->keyTable->sizeKeys[1]->keys[Keys(p)->size2Key[1]];
        if (Pfx_ScaleTime(p, key->time) <= age && Keys(p)->size2Key[1] + 1 < ny) {
            f32 v = key->value;
            p->m_50 = v;
            Keys(p)->size2Key[1]++;
            PfxKey* next = &p->owner->keyTable->size2Keys[1]->keys[Keys(p)->size2Key[1]];
            f32 d = v - next->value;
            s32 t1 = Pfx_ScaleTime(p, next->time);
            s32 t0 = Pfx_ScaleTime(p, key->time);
            p->sizeY2Rate = d / (f32)(t0 - t1);
        }
    }
}

// ---- emitter keys ----------------------------------------------------------------------
// Emitter key times count from the def's key delay; the times are not scaled.
// Keyframed emission: a key sets the count and the rate towards the next key.
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=128 use=ekeys
PON_FUNC(0x0012F83F) void ParticleEffect::KeyEmitRate(PfxEmitterDef* def, PfxEmitter* e, f32) {
    s32 t = (s32)(e->time + 0.5f);
    PfxKeyTable* k = e->keyTable;
    Pfx_FindRange(k, t);
    u8 index = e->emitKey;
    PfxKeyList* list = k->emitKeys;
    PfxKey* key = &list->keys[index];
    if (def->keyDelay + key->time <= t && index + 1 < list->count) {
        f32 v = key->value;
        e->emitKey++;
        e->emitCount = v;
        PfxKey* next = &k->emitKeys->keys[e->emitKey];
        e->emitRate = (v - next->value) / (f32)(key->time - next->time);
    }
}

// Keyframed emitter movement: the rates move the position and the offset.
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=160 use=ekeys
PON_FUNC(0x0012F8FC) void ParticleEffect::KeyPosition(PfxEmitterDef* def, PfxEmitter* e, f32 dt) {
    PfxKeyTable* k = e->keyTable;
    s32 t = (s32)(e->time + 0.5f);
    Pfx_FindRange(k, t);
    s32 ny = k->posKeys[1]->count;
    s32 nx = k->posKeys[0]->count;
    s32 nz = k->posKeys[2]->count;
    if (nx <= 1 && ny <= 1 && nz <= 1)
        return;
    s32 n[3];
    n[0] = nx;
    n[1] = ny;
    n[2] = nz;
    for (s32 i = 0; i < 3; i++) {
        if (n[i] <= 1)
            continue;
        PfxKeyTable* kt = e->keyTable;
        PfxKey* key = &kt->posKeys[i]->keys[kt->posKey[i]];
        if (def->keyDelay + key->time <= t && kt->posKey[i] + 1 < n[i]) {
            f32 v = key->value;
            kt->posKey[i]++;
            PfxKeyTable* k2 = e->keyTable;
            PfxKey* next = &k2->posKeys[i]->keys[k2->posKey[i]];
            k2->posRate[i] = (v - next->value) / (f32)(key->time - next->time);
        }
    }
    const f32* rate = e->keyTable->posRate;
    f32 dy = rate[1] * dt;
    f32 dz = rate[2] * dt;
    f32 dx = rate[0] * dt;
    e->pos[0] = e->pos[0] + dx;
    e->pos[1] = dy + e->pos[1];
    e->pos[2] = dz + e->pos[2];
    e->offset[0] = e->offset[0] + dx;
    e->offset[1] = dy + e->offset[1];
    e->offset[2] = dz + e->offset[2];
}

// Keyframed drift (+0x1B0).
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=160 use=ekeys
PON_FUNC(0x0012FAF6) void ParticleEffect::KeyDrift(PfxEmitterDef* def, PfxEmitter* e, f32 dt) {
    s32 t = (s32)(e->time + 0.5f);
    PfxKeyTable* k = e->keyTable;
    Pfx_FindRange(k, t);
    s32 n[3];
    n[1] = k->driftKeys[1]->count;
    n[0] = k->driftKeys[0]->count;
    n[2] = k->driftKeys[2]->count;
    if (n[0] <= 1 && n[1] <= 1 && n[2] <= 1)
        return;
    for (s32 i = 0; i < 3; i++) {
        if (n[i] <= 1)
            continue;
        PfxKeyTable* kt = e->keyTable;
        PfxKey* key = &kt->driftKeys[i]->keys[kt->driftKey[i]];
        if (def->keyDelay + key->time <= t && kt->driftKey[i] + 1 < n[i]) {
            f32 v = key->value;
            e->keyTable->driftKey[i]++;
            PfxKeyTable* k2 = e->keyTable;
            PfxKey* next = &k2->driftKeys[i]->keys[k2->driftKey[i]];
            k2->driftRate[i] = (v - next->value) / (f32)(key->time - next->time);
        }
    }
    const f32* rate = e->keyTable->driftRate;
    f32 d1 = rate[1] * dt;
    f32 d2 = rate[2] * dt;
    f32 d0 = rate[0] * dt;
    e->drift[0] = e->drift[0] + d0;
    e->drift[1] = e->drift[1] + d1;
    e->drift[2] = e->drift[2] + d2;
}

// ======================================================================================
// 0x0012FD07-0x001326BB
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
    Colour_Clamp((Vec4*)p->colour, 1.0f);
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

// ======================================================================================
// 0x001326BC-0x00135783: the emitter creator, child emission, the particle
// collisions against the emitter's planes and the level, the two per-particle
// updates and the effect update (ParticleEffect's vftable slot 0).
//
// ---- externals -------------------------------------------------------------------------
PON_REF(0x0012D4BA, &Pfx_Rand);
PON_REF(0x0030F894, &g_particleEffect_0030F894);
PON_REF(0x0012FDB2, &PfxEmitter::SetPlanes);
// The blend type of a texture (ParticleEngine.cpp).
s32 Pfx_GetTextureType(s32 kind, u32 id);
PON_REF(0x0012D2B7, &Pfx_GetTextureType);
PON_REF(0x00110192, &Mat4::SetIdentity);
PON_REF(0x00111909, &Mat4_RotationZ);
PON_REF(0x00132327, &Pfx_PlaySound);
// The navigation mesh (FightTriangle.h's NavMesh at 0x00300830): the polygon
// of a team's area containing a position, its triangle there and the
// triangle's plane normal.
struct PfxVec3 {
    f32 x, y, z;
};
struct PfxNavTri {
    u8 m_00[0x14];
    u16 vertex;                   // 0x14
    u8 m_16[0x20 - 0x16];
    f32* vertices;                // 0x20: 3 floats each
    void Normal_000A02EC(f32* out);
};
struct PfxNavPoly {
    u8 m_00[4];
    PfxNavTri* tris;              // 0x04: 0x24 bytes each
    s32 FindTri_000A0A75(PfxVec3 pos, s32 a2);
};
struct PfxNavMesh {
    s32 m_00;                     // 0x00: 0 = no mesh
    PfxNavPoly* FindPoly_000A29C1(s32 team, PfxVec3 pos, s32 a3, s32 a4);
};
extern PfxNavMesh g_pfxNavMesh_00300830;
extern s32 g_pfxNavTri_00303AFC;   // a fixed triangle index (< 1: search)
PON_REF(0x00300830, &g_pfxNavMesh_00300830);
PON_REF(0x00303AFC, &g_pfxNavTri_00303AFC);
PON_REF(0x000A29C1, &PfxNavMesh::FindPoly_000A29C1);
PON_REF(0x000A0A75, &PfxNavPoly::FindTri_000A0A75);
PON_REF(0x000A02EC, &PfxNavTri::Normal_000A02EC);
// Creates a light (gameRimExeGlobal.cpp's Fn_000A5B28): position, range,
// colour 0..255, -1, flags 0x48000.
s32 Pfx3_AddLight_000A5B28(GamePointers* gp, s32 sector, const f32* pos, s32 a4, f32 range, f32 a6, s32 r, s32 g,
                           s32 b, s32 a10, s32 flags);
PON_REF(0x000A5B28, &Pfx3_AddLight_000A5B28);
// Two values of an angle (1024 per turn), cdecl (ParticleEffect.cpp's declaration).
void Pfx_SinCos_00067607(s32 angle, f32* a, f32* b);
PON_REF(0x00067607, &Pfx_SinCos_00067607);
// SX3Collide.cpp: the default collider and the sweep (13 words are pushed;
// the sweep reads 9: start, end, radius, 0, 0, iterations 0, collider NULL
// (the default one), 0xF000, 0x1000).
struct PfxCollider {
    u8 m_00[0x64];
    f32 hitPos[3];                // 0x64: SX3Collide::firstHitPos
    f32 hitNormal[3];             // 0x70: SX3Collide::firstHitNormal
    u8 m_7C[0xBC - 0x7C];
    u32 flags;                    // 0xBC: 1 = hit
};
PfxCollider* Pfx3_ColliderDefault_00046D8A();
void* Pfx3_Sweep_00047263(PfxVec3* start, PfxVec3* end, f32 radius, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8, s32 a9,
                         s32 a10, s32 a11, s32 a12, s32 a13);
PON_REF(0x00046D8A, &Pfx3_ColliderDefault_00046D8A);
PON_REF(0x00047263, &Pfx3_Sweep_00047263);
// The team / sector of the player's area: GamePointers +0x144 (the player's
// actor) +0x1A0 +4.
struct PfxTeam {
    u8 m_00[4];
    s32 id;                       // 0x04
};
struct PfxPlayerActor {
    u8 m_000[0x1A0];
    PfxTeam* team;                // 0x1A0
};

// A seed pair for each of 80 effects (the TU's .data at 0x002D7D50).
extern u32 g_pfxSeedTable_002D7D50[0x50];
PON_REF(0x002D7D50, &g_pfxSeedTable_002D7D50);

// MSVC's float-to-int conversion (__ftol2): the low 32 bits of the 64-bit truncation.
static inline s32 Pfx3_Ftol(x87 value) {
    return (s32)(s64)value;
}

// ---- test fixtures ---------------------------------------------------------------------
// "cdef": the definition 0x40000100 (first argument of CreateEmitter): flag words,
// limits, frames, and key data at +0x270: a range, then 27 key lists of one
// key whose words are all 1 (so lists after a longer one still read count 1),
// some with 2 or 3 keys; or no key data (+0x268).
// PON_FIXTURE cdef: poke=0x40000104:{0|0x00300000|0x00300008|0x00800000|0x00F00008}
// PON_FIXTURE cdef: poke=0x40000108:{0|0x08000000|0x10000000|0x00000004|0x0C000000}
// PON_FIXTURE cdef: poke=0x4000010C:{0|0x00020000|0x02000000|8|0x00800002}
// PON_FIXTURE cdef: poke=0x40000110:{0|0|0x00080000|0x00480800|0x00040200|0x00200000|0x000A0000}
// PON_FIXTURE cdef: poke=0x400001C8:{0x8000|5} poke=0x40000264:{0x00030001|0x000D0000|0xFFF90001|0x0007FFFF|0x0000000A}
// PON_FIXTURE cdef: poke=0x40000184:{0|1} poke=0x40000188:{0|0x10000|0|1}
// PON_FIXTURE cdef: poke=0x400002A0:{0|0x3F800000|0|0x7FC00000} poke=0x400002A4:{0|0|0x40000000} poke=0x400002A8:{0|0xC0000000}
// PON_FIXTURE cdef: poke=0x400002E0:{0x00010002|0x00020001|0x00000000} poke=0x40000368:{0|0|1}
// PON_FIXTURE cdef: poke=0x40000388:1 poke=0x4000038C:1 poke=0x40000390:1 poke=0x40000394:1 poke=0x40000398:1 poke=0x4000039C:1
// PON_FIXTURE cdef: poke=0x400003A0:1 poke=0x400003A4:1 poke=0x400003A8:1 poke=0x400003AC:1 poke=0x400003B0:1 poke=0x400003B4:1
// PON_FIXTURE cdef: poke=0x400003B8:1 poke=0x400003BC:1 poke=0x400003C0:1 poke=0x400003C4:1 poke=0x400003C8:1 poke=0x400003CC:1
// PON_FIXTURE cdef: poke=0x400003D0:1 poke=0x400003D4:1 poke=0x400003D8:1 poke=0x400003DC:1 poke=0x400003E0:1 poke=0x400003E4:1
// PON_FIXTURE cdef: poke=0x400003E8:1 poke=0x400003EC:1 poke=0x400003F0:1 poke=0x400003F4:1 poke=0x400003F8:1 poke=0x400003FC:1
// PON_FIXTURE cdef: poke=0x40000400:1 poke=0x40000404:1 poke=0x40000408:1 poke=0x4000040C:1 poke=0x40000410:1 poke=0x40000414:1
// PON_FIXTURE cdef: poke=0x40000418:1 poke=0x4000041C:1 poke=0x40000420:1 poke=0x40000424:1 poke=0x40000428:1 poke=0x4000042C:1
// PON_FIXTURE cdef: poke=0x40000430:1 poke=0x40000434:1 poke=0x40000438:1 poke=0x4000043C:1 poke=0x40000440:1 poke=0x40000444:1
// PON_FIXTURE cdef: poke=0x40000448:1 poke=0x4000044C:1 poke=0x40000450:1 poke=0x40000454:1 poke=0x40000458:1 poke=0x4000045C:1
// PON_FIXTURE cdef: poke=0x40000460:1 poke=0x40000464:1 poke=0x40000468:1 poke=0x4000046C:1 poke=0x40000470:1 poke=0x40000474:1
// PON_FIXTURE cdef: poke=0x40000478:1 poke=0x4000047C:1 poke=0x40000480:1 poke=0x40000484:1 poke=0x40000488:1 poke=0x4000048C:1
// PON_FIXTURE cdef: poke=0x40000490:1 poke=0x40000494:1 poke=0x40000498:1 poke=0x4000049C:1 poke=0x400004A0:1 poke=0x400004A4:1
// PON_FIXTURE cdef: poke=0x400004A8:1 poke=0x400004AC:1 poke=0x400004B0:1 poke=0x400004B4:1 poke=0x400004B8:1 poke=0x400004BC:1
// PON_FIXTURE cdef: poke=0x400004C0:1 poke=0x400004C4:1 poke=0x400004C8:1 poke=0x400004CC:1 poke=0x400004D0:1 poke=0x400004D4:1
// PON_FIXTURE cdef: poke=0x400004D8:1 poke=0x400004DC:1 poke=0x400004E0:1 poke=0x400004E4:1 poke=0x400004E8:1 poke=0x400004EC:1
// PON_FIXTURE cdef: poke=0x400004F0:1 poke=0x400004F4:1 poke=0x400004F8:1 poke=0x400004FC:1
// PON_FIXTURE cdef: poke=0x40000388:{1|2|1} poke=0x400003B8:{1|1|2} poke=0x40000400:{1|2|1} poke=0x40000448:{1|1|3}
// PON_FIXTURE cdef: poke=0x40000490:{1|2|1} poke=0x400004C0:{1|1|2} poke=0x400003DC:{1|1|2} poke=0x40000424:{1|2|1}
// PON_FIXTURE cdef: poke=0x4000046C:{1|1|2} poke=0x400004A8:{1|2|1}
// "nav": the navigation mesh (0x00300830, empty or not), its polygon 0x40800000
// with triangles 0x40810000 (vertex indices, vertices 0x40820000), the fixed
// triangle index 0x00303AFC, the sector argument 0x40900000 and the player's team.
// PON_FIXTURE nav: poke=0x00300830:{0|1|1} stub=0x000A29C1:{0|0x40800000|0x40800000} stub=0x000A0A75:{0|1|3}
// PON_FIXTURE nav: poke=0x00303AFC:{0|0|2} poke=0x40800004:0x40810000 poke=0x40810038:{0|1} poke=0x40810044:0x40820000
// PON_FIXTURE nav: poke=0x4081005C:2 poke=0x40810068:0x40820000 poke=0x40810080:0 poke=0x4081008C:0x40820000
// PON_FIXTURE nav: poke=0x40900004:int poke=0x002EEC54:0x40980000 poke=0x40980144:0x40990000
// PON_FIXTURE nav: poke=0x40990000:0 poke=0x409901A0:0x409A0000 poke=0x409A0004:int
// PON_FIXTURE nav: out=0x000A02EC:0 deref=0x0012FDB2:0:4 deref=0x0012FDB2:1:12

// "kids": the emitter 0x4F000100 (definition 0x40100000: child rate 1, 2.5,
// 0.5, -1 or NaN, children 0-3, child definition or none) and the particle
// 0x40000100 (children left, timer); the creator returns an emitter or NULL.
// PON_FIXTURE kids: poke=0x4F000214:0x40100000 poke=0x4010011C:{3|1|0}
// PON_FIXTURE kids: poke=0x40100118:{0x3F800000|0x40200000|0x3F000000|0xBF800000|0x7FC00000}
// PON_FIXTURE kids: poke=0x40100128:{0|0x40110000|0x40110000} poke=0x4F00023C:{0x00000000|0x00020000|0x00030000}
// PON_FIXTURE kids: poke=0x4F000224:{0|0x40000000|0x60000000} poke=0x4F000230:{0|0x01000000} poke=0x4F000264:int
// PON_FIXTURE kids: poke=0x4000016C:{0x00020000|0x00010000|0x00000000|0xFFFF0000}
// PON_FIXTURE kids: poke=0x40000188:{0|0x3F000000|0x3F7FFFFF} poke=0x0030F894:0x40700000
// PON_FIXTURE kids: stub=0x001326BC:{0|0x40600000|0x40600000} poke=0x40600130:int
// "collide": the effect's test count (0x4F000128), the emitter 0x40000100
// (flags, definition 0x40500000, planes), the particle 0x40100100 (position,
// velocity, spin angles and speeds near the snapping limits, bounce) and the
// movement 0x40200100. Plane 0 is y = 0 or tilted, plane 1 y = 1.
// PON_FIXTURE collide: poke=0x4F000128:{0|0x43960000|0x43968000|0x41C80000|0x41D00000|0x3F800000}
// PON_FIXTURE collide: poke=0x40000228:{0|0x02000000} poke=0x40000224:{0|1|0x00200000|0x08000001|0x08200000}
// PON_FIXTURE collide: poke=0x4000022C:{0|0x00100000} poke=0x40000214:0x40500000 poke=0x4050000C:{0|2}
// PON_FIXTURE collide: poke=0x405000C0:{0x3E800000|0x3F000000} stub=0x001333F7:0
// PON_FIXTURE collide: poke=0x40000284:{0|0x3F3504F3} poke=0x40000288:{0x3F800000|0x3F3504F3} poke=0x4000028C:{0|0x3F800000}
// PON_FIXTURE collide: poke=0x40000290:{0|0xBF800000|0xC0000000} poke=0x40000294:0 poke=0x40000298:0x3F800000
// PON_FIXTURE collide: poke=0x4000029C:0 poke=0x400002A0:0xBF800000
// PON_FIXTURE collide: poke=0x40100104:0x3F000000 poke=0x40100108:{0xBE800000|0x3F800000|0xC0000000|0x3F000000|0xCCBEBC20}
// PON_FIXTURE collide: poke=0x4010010C:{0x40400000|0x4CBEBC20} poke=0x40100110:{0x3F800000|0} poke=0x40100114:{0xC0000000|0x3F000000}
// PON_FIXTURE collide: poke=0x40100118:0x3E800000 poke=0x40100164:0x41200000
// PON_FIXTURE collide: poke=0x40100174:{0x00100010|0xFFF00100|0x00000300|0x8000FFE0|0x00200421}
// PON_FIXTURE collide: poke=0x4010019C:{0x00100100|0xFFF000E0|0x00000121|0xFFFF04DF|0x00000000}
// PON_FIXTURE collide: poke=0x401001A0:{0x00100010|0x00000400|0xFFFF0021|0x0000FFE0}
// PON_FIXTURE collide: poke=0x401001D4:{0|0x3727C5AC|0x3F000000|0x3F800000|0x3727C5AD}
// PON_FIXTURE collide: poke=0x40200100:{0|0x3F800000} poke=0x40200104:{0xBF800000|0x3F800000|0x3F000000} poke=0x40200108:0x3E800000
// "level": the default collider 0x40800000 (hit or not, its first hit's plane)
// and the sectors (the emitter's, the player's team).
// PON_FIXTURE level: stub=0x00046D8A:0x40800000 poke=0x408000BC:{0|1|1|3} poke=0x40800064:{0|0x3F800000}
// PON_FIXTURE level: poke=0x40800068:{0|0x3F000000} poke=0x4080006C:{0|0x3F800000} poke=0x40800070:{0|0x3F3504F3|0x3F800000}
// PON_FIXTURE level: poke=0x40800074:{0x3F800000|0x3F3504F3|0x3F800000} poke=0x40800078:{0|0x3F000000|0x3F800000}
// PON_FIXTURE level: poke=0x40000264:{0|0x40900000} poke=0x002EEC54:0x40980000 poke=0x40980144:0x40990000
// PON_FIXTURE level: poke=0x409901A0:{0|0x409A0000|0x409A0000} poke=0x40100190:int poke=0x40100194:int
// PON_FIXTURE level: deref=0x00047263:0:12 deref=0x00047263:1:12

// "update": the emitter 0x40000100 (flags, fade state, matrix, drag, the
// definition 0x40500000), the particle 0x40100100 (owned by it: position,
// velocity, colour and rates, sizes, age / life, damping, wobble) and the
// viewport 0x40700000. The key, spin, wobble, frame and collision functions
// are stubs (the collisions return "at rest" or not).
// PON_FIXTURE update: poke=0x40000224:{0|0x04000000|0x00300000|0x03005000|0x04070000|0x00300008|0x07371000}
// PON_FIXTURE update: poke=0x40000228:{0|4|0x04000000|0x03000000|0x08000004|0x0C000000}
// PON_FIXTURE update: poke=0x4000022C:{0|0x01000000|0x00800000|0x30400000|0x20000000|0x10400000|0x00204000|0x04000000|0x0FE04000}
// PON_FIXTURE update: poke=0x40000230:{0|0x800} poke=0x40000220:{0|0|0x01000000|0x02000000|0x03000000}
// PON_FIXTURE update: poke=0x40000274:{1|1|3} poke=0x40000190:{0|0x40600000} poke=0x40000214:0x40500000
// PON_FIXTURE update: poke=0x40000170:{0x3F000000|0xBF800000} poke=0x40000174:{0x3F000000|0} poke=0x40000178:{0x3F3504F3|0x3F800000}
// PON_FIXTURE update: poke=0x40600020:{0|0x3F800000} poke=0x40600024:0x3F000000 poke=0x40600028:{0xBF800000|0x3E800000}
// PON_FIXTURE update: poke=0x40000130:{0x3F800000|0x3F4CCCCD|0x3FFFFFFF} poke=0x40000118:{0x3E800000|0} poke=0x4000011C:0x3F000000 poke=0x40000120:{0x3E800000|0x40000000}
// PON_FIXTURE update: poke=0x40500154:{0x00050000|0x00000003} poke=0x4050015C:{8|0|2} poke=0x40500144:0x40400000 poke=0x4050014C:{0x40A00000|0x3F7FFFFF}
// PON_FIXTURE update: poke=0x40500094:{0x00020000|0x00010000|0x00000000}
// PON_FIXTURE update: poke=0x40100100:0x40000100 poke=0x40100104:0x3F800000 poke=0x40100108:0x40000000 poke=0x4010010C:0xC0400000
// PON_FIXTURE update: poke=0x40100110:{0x3F800000|0xBF000000|0} poke=0x40100114:{0x3E800000|0xC0000000} poke=0x40100118:{0xBF800000|0x3F000000}
// PON_FIXTURE update: poke=0x4010011C:0x3F000000 poke=0x40100120:0x3F400000 poke=0x40100124:0x3F800000 poke=0x40100128:{0x3F000000|0x3F7FFFFF|0x3E800000}
// PON_FIXTURE update: poke=0x4010012C:0x3C23D70A poke=0x40100130:0xBC23D70A poke=0x40100134:0x3D4CCCCD poke=0x40100138:0x3C23D70A
// PON_FIXTURE update: poke=0x4010013C:{0x3D4CCCCD|0xBD4CCCCD} poke=0x40100140:{0x3F000000|0x3F800000|0x3E800000}
// PON_FIXTURE update: poke=0x40100144:0x3F800000 poke=0x40100148:0x3DCCCCCD poke=0x4010014C:0x3D4CCCCD poke=0x40100150:0x40000000
// PON_FIXTURE update: poke=0x40100154:0x3DCCCCCD poke=0x40100158:0x3D4CCCCD poke=0x4010015C:{0x00040002|0x00000006|0x00030000|0x00030003}
// PON_FIXTURE update: poke=0x40100160:{0x40400000|0x40200000|0x40A00000|0x40B00000} poke=0x40100164:{0x40000000|0x41000000}
// PON_FIXTURE update: poke=0x40100170:{0|0x00320000|0x00320004|0x01320000|0x00FF0000}
// PON_FIXTURE update: poke=0x401001B4:{0|0x3E800000} poke=0x401001B8:0x3E000000 poke=0x401001BC:{0|0xBE800000}
// PON_FIXTURE update: poke=0x401001D0:{0x00000000|0x00010000|0xFFFF0000} poke=0x40100190:int poke=0x40100198:int
// PON_FIXTURE update: poke=0x002EEC5C:0x40700000 poke=0x40700240:{0|0x3F000000} poke=0x40700250:{0x3F800000|0xBF3504F3}
// PON_FIXTURE update: poke=0x40700260:{0xBF800000|0x3F800000|0x3E800000|0xBF7FFFFD|0xBF555555} poke=0x40700248:0x3F800000 poke=0x4070024C:{0|0x3F800000|0xBF000000|0x3F800000}
// PON_FIXTURE update: poke=0x40700258:0x3F800000 poke=0x4070025C:{0x3F800000|0x40000000|0x3F800000} execute=0x001FA81C
// PON_FIXTURE update: stub=0x00133533:{0|1|0|0} stub=0x0013388C:{0|1|0|0} deref=0x00133533:2:12 deref=0x0013388C:2:12

// "effect": the effect 0x4F000100 (detail level m_08) with up to three emitters
// E1 0x40800000 -> E2 0x40810000 -> E3 0x40820000 (definitions 0x40900000,
// 0x40910000, 0x40920000), their particles (P1 0x40A00000 -> P2 0x40A00100 of E1,
// P3 0x40A10000 of E2), a spawning particle 0x40B00000, a sector 0x40C00000 and
// the viewport 0x40700000. E1 never has time 0 (a looping emitter restarts with
// m_140 = time and would loop forever at 0). All callees are stubs; the
// particle removal returns the end of the list or an alive particle 0x40B10000.
// PON_FIXTURE effect: poke=0x4F000108:{0x3E800000|0x3F400000|0x40000000} poke=0x4F00014C:{0x40800000|0x40800000|0} poke=0x4F000150:0x40820000
// PON_FIXTURE effect: poke=0x002EEC5C:0x40700000 poke=0x002EFB0C:0x0004696D stub=0x00045180:{0|1|1}
// PON_FIXTURE effect: stub=0x0012D5E1:{0|0x40E00000|0x40E00000} poke=0x40B10064:0x3F800000 poke=0x40B10084:0 poke=0x40B10000:0x40810000
// PON_FIXTURE effect: poke=0x40800170:{0x40810000|0x40810000|0} poke=0x4080016C:{0x40A00000|0x40A00000|0} poke=0x40800114:0x40900000 poke=0x40800144:{0x3F000000|0x40000000}
// PON_FIXTURE effect: poke=0x4080012C:{0|0x10|0x90|0x01|0x81|0x4000|0x40000000|0x08000000|0x02000000|0x00180000|0x00080000|0x0A004000|0x4091} poke=0x40800124:{0x0000000C|0x0800000C|0x0000080C|0x00800000|0}
// PON_FIXTURE effect: poke=0x40800128:{0|0x08000000|0x200|0x400} poke=0x40800130:{0|0|0x01000000|0x00200000}
// PON_FIXTURE effect: poke=0x40800118:{0|0x00010000} poke=0x4080013C:{3|0|0xFFFF|2} poke=0x40800140:{0x3F800000|0|0xBF800000|0x3F000000}
// PON_FIXTURE effect: poke=0x4080014C:{0|0x3F800000|0x3FC00000} poke=0x40800150:{0x3F000000|0} poke=0x4080015C:{0|0x40000000|0x3F000000|0xBF800000|0x40800000}
// PON_FIXTURE effect: poke=0x40800160:{0|0x40820000} poke=0x40800164:{0|0|0x40C00000} poke=0x40800168:{0|0x40C10000} poke=0x40800178:{0|0x40C20000}
// PON_FIXTURE effect: poke=0x40800180:{0|1} poke=0x40800174:{1|2} poke=0x408001A4:{0|0x40B00000|0x40A00100} poke=0x408001C8:{0|0x40C30000} poke=0x40800090:{0|0x40C40000}
// PON_FIXTURE effect: poke=0x40800000:0x3F800000 poke=0x40800004:0x40000000 poke=0x40800008:0xC0400000
// PON_FIXTURE effect: poke=0x409001D4:{100|100|50|200} poke=0x40900048:{0x43C80000|0x43C80000|0x41200000|0|0xC0A00000|0x42C80000|0xC2C80000} poke=0x40900160:0x3F800000
// PON_FIXTURE effect: poke=0x409000D4:{0x00010001|0x01450001|0x00010101} poke=0x4090011C:{0x00000000|0x00080000|0x00040000}
// PON_FIXTURE effect: poke=0x40900120:{0|1|3} poke=0x40900130:{0|0x00030000} poke=0x40900004:{0|0x00080000}
// PON_FIXTURE effect: poke=0x40810170:{0x40820000|0} poke=0x4081016C:{0x40A10000|0} poke=0x40810114:0x40910000 poke=0x40810144:{0x3F800000|0x40400000}
// PON_FIXTURE effect: poke=0x4081012C:{0|0x10|0x90|0x80|0x08000000|0x02000000|0x4000|0x00080000|0x0A000000|0x01|0x00800000|0x01000000} poke=0x40810124:{0|0x00800000|0x08000000|0x0800000C|0x00000804|0x0000000C|0x0000080C|0x00000004}
// PON_FIXTURE effect: poke=0x40810128:{0|0x08000000|0x200|0x400} poke=0x40810130:{0|0x01000000|0|0x01000000}
// PON_FIXTURE effect: poke=0x40810118:{0|0x00010000} poke=0x4081013C:{3|0|0xFFFF|2} poke=0x40810140:{0x3F800000|0|0xBF800000|0x3F000000}
// PON_FIXTURE effect: poke=0x4081014C:{0|0x3F800000|0x3FC00000} poke=0x40810150:{0x3F000000|0} poke=0x4081015C:{0|0x40000000|0x3F000000|0xBF800000|0x40800000}
// PON_FIXTURE effect: poke=0x40810160:{0|0x40820000} poke=0x40810164:{0|0x40C00000} poke=0x40810168:{0|0x40C10000} poke=0x40810178:{0|0x40C20000}
// PON_FIXTURE effect: poke=0x40810180:{0|1} poke=0x40810174:{1|2} poke=0x408101A4:{0|0x40B00000|0x40A00100} poke=0x408101C8:{0|0x40C30000} poke=0x40810090:{0|0x40C40000}
// PON_FIXTURE effect: poke=0x40810000:0x3F800000 poke=0x40810004:0x40000000 poke=0x40810008:0xC0400000
// PON_FIXTURE effect: poke=0x409101D4:{100|50|200} poke=0x40910048:{0|0x41200000|0xC0A00000|0x43C80000} poke=0x40910160:0x3F800000
// PON_FIXTURE effect: poke=0x409100D4:{0x00010001|0x01450001|0x00020100|0x00010101} poke=0x4091011C:{0x00000000|0x00080000|0x00040000}
// PON_FIXTURE effect: poke=0x40910120:{0|1|3} poke=0x40910130:{0|0x00030000} poke=0x40910004:{0|0x00080000}
// PON_FIXTURE effect: poke=0x40820170:0 poke=0x4082016C:0 poke=0x40820114:0x40920000 poke=0x40820144:{0|0x40000000}
// PON_FIXTURE effect: poke=0x4082012C:{0|0x90|0x10|0x40000000|0} poke=0x40820124:{0|0x00800000|0x08000000|0x0800000C|0x00000804|0x0000000C|0x0000080C}
// PON_FIXTURE effect: poke=0x40820128:{0|0x08000000|0x200|0x400} poke=0x40820130:{0|0x01000000|0x00200000|0x01000000}
// PON_FIXTURE effect: poke=0x40820118:{0|0x00010000} poke=0x4082013C:{3|0|0xFFFF|2} poke=0x40820140:{0x3F800000|0|0xBF800000|0x3F000000}
// PON_FIXTURE effect: poke=0x4082014C:{0|0x3F800000|0x3FC00000} poke=0x40820150:{0x3F000000|0} poke=0x4082015C:{0|0x40000000|0x3F000000|0xBF800000|0x40800000}
// PON_FIXTURE effect: poke=0x40820160:{0|0x40820000} poke=0x40820164:{0|0x40C00000} poke=0x40820168:{0|0x40C10000} poke=0x40820178:{0|0x40C20000}
// PON_FIXTURE effect: poke=0x40820180:{0|1} poke=0x40820174:{1|2} poke=0x408201A4:{0|0x40B00000|0x40A00100} poke=0x408201C8:{0|0x40C30000} poke=0x40820090:{0|0x40C40000}
// PON_FIXTURE effect: poke=0x40820000:0x3F800000 poke=0x40820004:0x40000000 poke=0x40820008:0xC0400000
// PON_FIXTURE effect: poke=0x409201D4:{100|50|200} poke=0x40920048:{0|0x41200000|0xC0A00000|0x43C80000} poke=0x40920160:0x3F800000
// PON_FIXTURE effect: poke=0x409200D4:{0x00010001|0x01450001|0x00020100|0x00010101} poke=0x4092011C:{0x00000000|0x00080000|0x00040000}
// PON_FIXTURE effect: poke=0x40920120:{0|1|3} poke=0x40920130:{0|0x00030000} poke=0x40920004:{0|0x00080000}
// PON_FIXTURE effect: poke=0x40C00000:{0|1|4|5} poke=0x40C10000:{0x40800000|0|0x40810000}
// PON_FIXTURE effect: poke=0x40B00000:{0|0x40810000|0x40820000} poke=0x40B00004:0x3F000000 poke=0x40B00008:0x3F800000 poke=0x40B0000C:0x40000000
// PON_FIXTURE effect: poke=0x40A00000:0x40800000 poke=0x40A00084:{0x40A00100|0} poke=0x40A00064:{0x41200000|0x447A0000|0x40A00000|0x3F800000|0|0xBF800000}
// PON_FIXTURE effect: poke=0x40A00060:{0|0x40000000|0x41200000|0x3F000000} poke=0x40A00070:{0x00000100|0x00000500|0x00000100|0x01000500|0} poke=0x40A000DC:{0|0x40D00000}
// PON_FIXTURE effect: poke=0x40A00004:0x3F800000 poke=0x40A00090:{0x40400000|0x3F800000} poke=0x40A00094:0 poke=0x40A00098:0x40800000
// PON_FIXTURE effect: poke=0x40A00100:0x40800000 poke=0x40A00184:0 poke=0x40A00164:{0x3F800000|0|0xBF800000|0x40A00000|0x41200000}
// PON_FIXTURE effect: poke=0x40A00160:{0|0x40000000|0x41200000|0x3F000000} poke=0x40A00170:{0|0x00000500|0x01000500|0x00000100|0x00000100} poke=0x40A001DC:{0|0x40D00000}
// PON_FIXTURE effect: poke=0x40A00104:0x3F800000 poke=0x40A00190:{0x40400000|0x3F800000} poke=0x40A00194:0 poke=0x40A00198:0x40800000
// PON_FIXTURE effect: poke=0x40A10000:0x40810000 poke=0x40A10084:0 poke=0x40A10064:{0x3F800000|0|0xBF800000|0x40A00000|0x41200000}
// PON_FIXTURE effect: poke=0x40A10060:{0|0x40000000|0x41200000|0x3F000000} poke=0x40A10070:{0|0x00000500|0x01000500|0x00000100|0x00000100} poke=0x40A100DC:{0|0x40D00000}
// PON_FIXTURE effect: poke=0x40A10004:0x3F800000 poke=0x40A10090:{0x40400000|0x3F800000} poke=0x40A10094:0 poke=0x40A10098:0x40800000
// PON_FIXTURE effect: poke=0x40E00084:0x40E10000 execute=0x0012D460 stub=0x00137CFD:{0|0x40F00000}

// ---- the emitter creator ---------------------------------------------------------------
// PON_TEST: conv=thiscall
// PON_TEST: args=ptr,{0x40100100|0x40100100|0},{0|0x40300100},{0|0x40400100},{0|0x40500100},{0|0x40000000|0x58C00008},{0|0x40900000}
// PON_TEST: ret=ptr seeds=256 use=cdef use=nav poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x40600000|0x40700000}
// PON_TEST: stub=0x0012D2B7:{0|2|3} stub=0x0012D4BA:{0|1|0x80000000|0xFFFFFFFF|0x12345679|0xFFFFFF7F}
// The position (1, 1e8, 1e8) and a matrix whose rows cancel (+-1) expose the
// summation order of the light position; random values pick the frame and
// the x87 rounding of +0x140.
// PON_TEST: poke=0x40100100:0x3F800000 poke=0x40100104:{0x4CBEBC20|0x4CBEBC20|0x3F800000} poke=0x40100108:0x4CBEBC20
// PON_TEST: poke=0x40500100:0x3F800000 poke=0x40500104:0x3F800000 poke=0x40500108:0x3F800000
// PON_TEST: poke=0x40500110:0xBF800000 poke=0x40500114:{0xBF800000|0x3F800000} poke=0x40500118:0xBF800000
// PON_TEST: poke=0x40500120:0x3F800000 poke=0x40500124:0x3F800000 poke=0x40500128:0x3F800000
// PON_TEST: poke=0x40500130:0 poke=0x40500134:{0|0x3F000000} poke=0x40500138:0 deref=0x000A5B28:2:12
PON_FUNC(0x001326BC) PfxEmitter* ParticleEffect::CreateEmitter(PfxEmitterDef* defIn, const f32* pos, const f32* dir,
                                                              PfxEmitter* parent, const f32* matrix, u32 flags,
                                                              s32 sector) {
    PfxEmitterDef* def = defIn;
    // The key table is built in a local first; parts of it that are never
    // assigned are copied to the heap as they are (stale stack in the original).
    // The other locals are declared here so that they never share its stack.
    PfxKeyTable keys;
    f32 point[3];
    f32 normal[3];
    f32 at[3];
    m_10[1] += sizeof(PfxEmitter);
    PfxEmitter* e = (PfxEmitter*)g_pfnAlloc(sizeof(PfxEmitter), "ParticleEffect");
    e->next = m_emitters;
    m_emitters = e;
    m_lastEmitter = e;
    e->def = def;
    if (def->life < 0)
        def->life = 0x7FFF;
    if (def->m_164 < 0)
        def->m_164 = 0x7FFF;
    e->particles = NULL;
    e->spawnedBy = NULL;
    e->m_123 = 0;
    e->m_1AC = 0;
    e->m_164 = sector;
    e->owner = NULL;
    e->m_174 = 1;
    e->parent = parent;
    e->m_11A = 1;
    if (parent != NULL)
        e->parent->m_11A = 1;
    e->flags124 = (flags & 0xC00000) | def->flags04;
    e->flags128 = (flags & 0x18000000) | def->flags08;
    e->flags12C = (flags & 0xC0000008) | def->Flags0C();
    e->flags130 = def->Flags10();
    e->time = 0.0f;
    e->m_14C = 1.0f;
    e->emitRate = 0.0f;
    e->m_11B = 1;
    e->m_11D = 0;
    e->seed[0] = 0x1F123BB5;
    e->seed[1] = 0x159A55E5;
    if (pos != NULL) {
        ((u32*)e->pos)[0] = ((const u32*)pos)[0];
        ((u32*)e->pos)[1] = ((const u32*)pos)[1];
        ((u32*)e->pos)[2] = ((const u32*)pos)[2];
        if ((flags & 0x40000000) && !(e->flags124 & 0x00800000)) {
            e->pos[0] = def->offset188[0] + e->pos[0];
            e->pos[1] = def->offset188[1] + e->pos[1];
            e->pos[2] = e->pos[2] - def->offset188[2];
        }
    } else {
        ((u32*)e->pos)[0] = ((u32*)def->offset188)[0];
        ((u32*)e->pos)[1] = ((u32*)def->offset188)[1];
        ((u32*)e->pos)[2] = ((u32*)def->offset188)[2];
    }
    if (dir != NULL) {
        ((u32*)e->dir)[0] = ((const u32*)dir)[0];
        ((u32*)e->dir)[1] = ((const u32*)dir)[1];
        ((u32*)e->dir)[2] = ((const u32*)dir)[2];
    } else {
        ((u32*)e->dir)[0] = ((u32*)def->dir)[0];
        ((u32*)e->dir)[1] = ((u32*)def->dir)[1];
        ((u32*)e->dir)[2] = ((u32*)def->dir)[2];
    }
    e->m_140 = (f32)def->m_164;
    if (def->m_166 != 0)
        e->m_140 = (f32)((x87)Pfx_Rand() * (s32)def->m_166 * (x87)2.3283064e-10f + e->m_140);
    if (e->flags128 & 0x10000000)
        e->emitCount = 0.0f;
    else
        *(u32*)&e->emitCount = def->emitCount;
    e->m_13C = def->m_0CC;
    e->numChildren = 0;
    e->spinLimit[0] = def->spinLimit[0];
    e->spinLimit[1] = def->spinLimit[1];
    e->spinLimit[2] = def->spinLimit[2];
    e->spinSpeedInit[0] = def->spinSpeedInit[0];
    e->spinSpeedInit[1] = def->spinSpeedInit[1];
    e->spinSpeedInit[2] = def->spinSpeedInit[2];
    if (e->spinSpeedInit[0] != 0 || e->spinSpeedInit[1] != 0 || e->spinSpeedInit[2] != 0 || (def->Flags10() & 0x800))
        e->flags128 |= 0x04000000;
    ((Mat4*)e->matrix)->SetIdentity();
    ((Mat4*)e->prevMatrix)->SetIdentity();
    ((u32*)e->prevMatrix)[12] = ((u32*)e->pos)[0];
    ((u32*)e->matrix)[12] = ((u32*)e->prevMatrix)[12];
    ((u32*)e->prevMatrix)[13] = ((u32*)e->pos)[1];
    ((u32*)e->matrix)[13] = ((u32*)e->prevMatrix)[13];
    ((u32*)e->prevMatrix)[14] = ((u32*)e->pos)[2];
    ((u32*)e->matrix)[14] = ((u32*)e->prevMatrix)[14];
    if (e->flags128 & 0x08000000) {
        if (matrix != NULL) {
            memcpy(e->matrix, matrix, 0x40);
            memcpy(e->prevMatrix, matrix, 0x40);
        } else {
            RimTrace("This particle effect demands a matrix and you did not pass it one\n");
        }
        e->matrixPtr = NULL;
    } else {
        e->matrixPtr = (f32*)matrix;
        if (matrix != NULL)
            memcpy(e->prevMatrix, matrix, 0x40);
    }
    e->firstFrame = def->frameRangeStart;
    e->numFrames = def->frameRangeEnd;
    e->m_154 = def->m_144;
    e->m_158 = def->m_14C;
    Pfx_Vec4Copy_00038C0C(e->colour, def->colour);
    Pfx_Vec4Copy_00038C0C(e->colour2, def->colour2);
    if (def->drag[0] == 0.0f && def->drag[1] == 0.0f && def->drag[2] == 0.0f) {
        e->drag[0] = 0.0f;
        e->drag[1] = 0.0f;
        e->drag[2] = 0.0f;
        e->flags128 &= ~4u;
    } else {
        e->drag[0] = def->drag[0] * 0.2725f;
        e->drag[1] = def->drag[1] * 0.2725f;
        e->drag[2] = def->drag[2] * 0.2725f;
        e->flags128 |= 4;
    }
    ((u32*)e->drift)[0] = ((u32*)def->drift)[0];
    ((u32*)e->drift)[1] = ((u32*)def->drift)[1];
    ((u32*)e->drift)[2] = ((u32*)def->drift)[2];
    e->offset[0] = 0.0f;
    e->offset[1] = 0.0f;
    e->offset[2] = 0.0f;
    e->attached = NULL;
    e->sound = -1;
    e->actor = NULL;
    e->boneIndex = -1;
    e->flags1A8 = 0;
    u32 frame = def->frameMode > 1 ? 0 : e->firstFrame;
    if (Pfx_GetTextureType(2, def->frames[frame]) & 2) {
        Colour_Clamp((Vec4*)e->colour, 1.0f);
        if (e->flags12C & 0x00020000)
            Colour_Clamp((Vec4*)e->colour2, 1.0f);
    }
    if (e->flags130 & 0x00200000) {
        e->seed[0] = g_pfxSeedTable_002D7D50[Pfx3_Ftol((x87)Pfx_Rand() * (x87)1.8393621e-08f)];
        e->seed[1] = g_pfxSeedTable_002D7D50[Pfx3_Ftol((x87)Pfx_Rand() * (x87)1.8393621e-08f)];
        return e;
    }
    if (e->flags124 & 0x00300000) {
        e->flags128 &= ~0x03000000u;
        PfxNavPoly* poly = NULL;
        if (g_pfxNavMesh_00300830.m_00 != 0) {
            PfxVec3 at;
            if (e->m_164 != 0) {
                at.x = e->pos[0];
                at.y = e->pos[1];
                at.z = e->pos[2];
                poly = g_pfxNavMesh_00300830.FindPoly_000A29C1(((PfxTeam*)e->m_164)->id, at, 0, 1);
            }
            if (poly == NULL) {
                at.x = e->pos[0];
                at.y = e->pos[1];
                at.z = e->pos[2];
                PfxPlayerActor* player = (PfxPlayerActor*)g_gamePointers->playerActor;
                poly = g_pfxNavMesh_00300830.FindPoly_000A29C1(player->team->id, at, 0, 1);
            }
            if (poly != NULL) {
                s32 tri = g_pfxNavTri_00303AFC;
                if (tri < 1) {
                    at.x = e->pos[0];
                    at.y = e->pos[1];
                    at.z = e->pos[2];
                    tri = poly->FindTri_000A0A75(at, 1);
                }
                if (tri >= 1) {
                    PfxNavTri* t = &poly->tris[tri];
                    f32* v = &t->vertices[t->vertex * 3];
                    point[0] = v[0];
                    point[1] = v[1];
                    point[2] = v[2];
                    t->Normal_000A02EC(normal);
                    e->SetPlanes(normal, point, NULL, NULL);
                }
            }
        }
        if (poly == NULL)
            e->flags124 &= ~0x00300000u;
    }
    e->keyTable = &keys;
    if (def->noKeys != 0)
        return e;
    e->keyTable->numRanges = 1;
    u8* data = def->keyData;
    for (s32 i = 0; i < e->keyTable->numRanges; i++) {
        e->keyTable->ranges = (PfxKeyRange*)data;
        data += 0x18;
        for (s32 j = 0; j < 27; j++) {
            (&e->keyTable->colourKeys[0])[j] = (PfxKeyList*)data;
            data += 4 + (&e->keyTable->colourKeys[0])[j]->count * 8;
        }
    }
    PfxKeyTable* k = e->keyTable;
    if (k->colourKeys[0]->count != 1 || k->colourKeys[1]->count != 1 || k->colourKeys[2]->count != 1 ||
        k->colourKeys[3]->count != 1)
        e->flags12C |= 0x00800000;
    k = e->keyTable;
    if (k->velKeys[0]->count != 1 || k->velKeys[1]->count != 1 || k->velKeys[2]->count != 1)
        e->flags12C |= 0x01000000;
    k = e->keyTable;
    if (k->posKeys[0]->count != 1 || k->posKeys[1]->count != 1 || k->posKeys[2]->count != 1)
        e->flags12C |= 0x02000000;
    k = e->keyTable;
    if (k->sizeKeys[0]->count != 1 || k->sizeKeys[1]->count != 1)
        e->flags12C |= 0x04000000;
    if (e->keyTable->emitKeys->count != 1) {
        e->emitKey = 0;
        e->flags12C |= 0x08000000;
    }
    k = e->keyTable;
    if (k->spinKeys[0]->count != 1 || k->spinKeys[1]->count != 1 || k->spinKeys[2]->count != 1)
        e->flags12C |= 0x00200000;
    k = e->keyTable;
    if (k->velSpreadKeys[0]->count != 1 || k->velSpreadKeys[1]->count != 1 || k->velSpreadKeys[2]->count != 1)
        e->flags12C |= 0x01000000;
    k = e->keyTable;
    if (k->driftKeys[0]->count != 1 || k->driftKeys[1]->count != 1 || k->driftKeys[2]->count != 1)
        e->flags12C |= 0x02000000;
    k = e->keyTable;
    if (k->spinSpreadKeys[0]->count != 1 || k->spinSpreadKeys[1]->count != 1 || k->spinSpreadKeys[2]->count != 1)
        e->flags12C |= 0x00200000;
    k = e->keyTable;
    if (k->size2Keys[0]->count != 1 || k->size2Keys[1]->count != 1)
        e->flags12C |= 0x04000000;
    if (e->flags12C & 0x0FA00000) {
        e->keyTable = (PfxKeyTable*)g_pfnAlloc(sizeof(PfxKeyTable), "EmitKF");
        memcpy(e->keyTable, &keys, sizeof(PfxKeyTable));
        if (e->flags12C & 0x02000000) {
            e->keyTable->posKey[0] = 0;
            e->keyTable->posKey[1] = 0;
            e->keyTable->posKey[2] = 0;
            e->keyTable->driftKey[0] = 0;
            e->keyTable->driftKey[1] = 0;
            e->keyTable->driftKey[2] = 0;
            e->keyTable->driftRate[0] = 0.0f;
            e->keyTable->driftRate[1] = 0.0f;
            e->keyTable->driftRate[2] = 0.0f;
            e->keyTable->posRate[0] = 0.0f;
            e->keyTable->posRate[1] = 0.0f;
            e->keyTable->posRate[2] = 0.0f;
        }
    } else {
        e->keyTable = NULL;
    }
    if (e->def->Flags10() & 0x00080000) {
        at[0] = pos[0] + e->def->lightOffset[0];
        at[1] = e->def->lightOffset[1] + pos[1];
        at[2] = e->def->lightOffset[2] + pos[2];
        const f32* m = NULL;
        if (e->flags128 & 0x08000000)
            m = e->matrix;
        else if (e->matrixPtr != NULL)
            m = e->matrixPtr;
        if (m != NULL && !(e->flags12C & 8)) {
            f32 dx = e->pos[0] - m[12];
            f32 dy = e->pos[1] - m[13];
            f32 dz = e->pos[2] - m[14];
            if (!(e->def->Flags10() & 0x00020000)) {
                at[0] = m[8] * dz + m[4] * dy + m[0] * dx + m[12];
                at[1] = m[9] * dz + m[5] * dy + m[1] * dx + m[13];
                at[2] = m[10] * dz + m[6] * dy + m[2] * dx + m[14];
            } else {
                at[0] = m[2] * dz + m[1] * dy + m[0] * dx + m[12];
                at[1] = m[6] * dz + m[5] * dy + m[4] * dx + m[13];
                at[2] = m[10] * dz + m[9] * dy + m[8] * dx + m[14];
            }
        }
        e->attached = (u8*)Pfx3_AddLight_000A5B28(g_gamePointers, sector, at, 0, (f32)def->lightRange, 0.0f,
                                          (s32)(def->lightColour[0] * 255.0f), (s32)(def->lightColour[1] * 255.0f),
                                          (s32)(def->lightColour[2] * 255.0f), -1, 0x48000);
    }
    if ((e->def->Flags10() & 0x00400000) && !(e->def->Flags0C() & 2))
        Pfx_PlaySound(e, e->dir, e->pos);
    if ((e->flags124 & 8) && (e->flags130 & 0x40200))
        Mat4_RotationZ(1.5707964f, (Mat4*)e->rotMatrix);
    return e;
}

// ---- child emitters and collisions ---------------------------------------------------------
// Spawns child emitters (definition +0x128) from a particle: the particle's
// timer advances by the definition's rate per whole step of that rate, each
// time it reaches 1 one child is created (at the particle's position /
// velocity with flags124 0x40000000 / 0x20000000) while the particle and the
// emitter still allow children.
// PON_TEST: conv=thiscall args=ptr,float ret=void seeds=128 use=kids
PON_FUNC(0x001333F7) void PfxEmitter::SpawnChildren(PfxParticle* particle, f32) {
    PfxEmitter* e = this;
    PfxParticle* p = particle;
    PfxEmitterDef* def = e->def;
    if (e->numChildren >= def->maxChildren || p->m_6E <= 0)
        return;
    f32 rate = def->childRate;
    f32 n = rate;
    if (!(rate > 0.0f))
        return;
    do {
        p->m_88 = p->m_88 + rate;
        if (p->m_88 >= 1.0f && p->m_6E > 0 && e->numChildren < def->maxChildren) {
            p->m_88 = 0.0f;
            e->numChildren++;
            p->m_6E--;
            const f32* pos = (e->flags124 & 0x40000000) ? p->pos : NULL;
            const f32* vel = (e->flags124 & 0x20000000) ? p->vel : NULL;
            if (def->child != NULL) {
                PfxEmitter* c = g_particleEffect_0030F894->CreateEmitter(def->child, pos, vel, this, NULL, 0x40000000,
                                                                         e->m_164);
                if (c != NULL && (e->flags130 & 0x01000000)) {
                    c->flags130 |= 0x01000000;
                    c->spawnedBy = particle;
                }
            }
        }
        n = n - 1.0f;
    } while (n > 0.0f);
}

// The spin after a bounce: angles kept within a turn, speeds +-0x20, and an
// angle near rest (or tilt0 near half a turn) snaps to it.
static inline void Pfx3_SettleSpin(PfxParticle* p) {
    p->spin &= 0x3FF;
    s16 spin = p->spin;
    p->spinSpeed = p->spinSpeed >= 0 ? 0x20 : -0x20;
    if (spin >= -0x20 && spin <= 0x20) {
        p->spin = 0;
        p->spinSpeed = 0;
        Pfx_SinCos_00067607(0, &p->spinSin, &p->spinCos);
    }
}

// Bounces a particle off the emitter's plane(s) (flags128 0x02000000: two).
// Each test counts in m_28 (none after 300 a frame). Flags124 0x00200000:
// the particle dies on the plane instead.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,float ret=int seeds=192 use=collide
PON_FUNC(0x00133533) s32 ParticleEffect::CollidePlanes(PfxEmitter* emitter, PfxParticle* particle, const f32* move,
                                                       f32 dt) {
    PfxEmitter* e = emitter;
    PfxParticle* p = particle;
    s32 rested = 0;
    if (m_28 > 300.0f)
        return 0;
    s32 n = (e->flags128 & 0x02000000) ? 2 : 1;
    const f32* plane = e->plane0;
    for (; n > 0; n--, plane += 4) {
        m_28 = m_28 + 1.0f;
        f32 nx = plane[0];
        f32 ny = plane[1];
        f32 nz = plane[2];
        f32 dist = p->pos[2] * nz + p->pos[1] * ny + p->pos[0] * nx + plane[3];
        if (!(0.0f > dist))
            continue;
        if (e->flags124 & 0x00200000) {
            if (e->def->Flags0C() & 2)
                Pfx_PlaySound(emitter, p->vel, p->pos);
            p->life = 0.0f;
        } else {
            p->pos[0] = p->pos[0] - dist * nx;
            p->pos[1] = p->pos[1] - dist * ny;
            p->pos[2] = p->pos[2] - dist * nz;
            f32 v = move[2] * nz + move[1] * ny + move[0] * nx;
            if (0.0f > v) {
                if (p->m_D4 - 1e-05f > 0.0f) {
                    f32 k = (0.0f - (p->m_D4 + 1.0f) * v) / dt;
                    p->vel[0] = k * nx + p->vel[0];
                    p->vel[1] = k * ny + p->vel[1];
                    p->vel[2] = k * nz + p->vel[2];
                    p->m_D4 = (1.0f - e->def->bounceLoss) * p->m_D4;
                    if (e->def->Flags0C() & 2)
                        Pfx_PlaySound(emitter, p->vel, p->pos);
                } else {
                    p->vel[0] = 0.0f;
                    p->vel[1] = 0.0f;
                    p->vel[2] = 0.0f;
                    rested = 1;
                    p->wobbleSpeed0 = 0;
                    p->wobbleSpeed1 = 0;
                    p->wobbleSpeed2 = 0;
                }
                if (e->flags124 & 1) {
                    p->tilt0 &= 0x3FF;
                    p->tilt1 &= 0x3FF;
                    s32 tilt0 = p->tilt0;
                    p->tilt0Speed = p->tilt0Speed >= 0 ? 0x20 : -0x20;
                    if (tilt0 >= 0xE0 && tilt0 <= 0x120) {
                        p->tilt0 = 0x100;
                        p->tilt0Speed = 0;
                        Pfx_SinCos_00067607(0x100, &p->tiltSin[0], &p->tiltCos[0]);
                    }
                    p->tilt1Speed = p->tilt1Speed >= 0 ? 0x20 : -0x20;
                    s16 tilt1 = p->tilt1;
                    if (tilt1 >= -0x20 && tilt1 <= 0x20) {
                        p->tilt1 = 0;
                        p->tilt1Speed = 0;
                        Pfx_SinCos_00067607(0, &p->tiltSin[1], &p->tiltCos[1]);
                    }
                }
                Pfx3_SettleSpin(p);
            }
        }
        if ((e->flags124 & 0x08000000) && (e->flags12C & 0x00100000))
            emitter->SpawnChildren(particle, dt);
    }
    return rested;
}

// Bounces a particle off the level: sweeps from its previous to its current
// position (default collider) and uses the first hit's plane. Each sweep
// counts in m_28 (none after 25 a frame); needs a sector (the emitter's or the
// player's).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,float ret=int seeds=192 use=collide use=level
PON_FUNC(0x0013388C) s32 ParticleEffect::CollideLevel(PfxEmitter* emitter, PfxParticle* particle, const f32* move,
                                                      f32 dt) {
    PfxEmitter* e = emitter;
    PfxParticle* p = particle;
    s32 rested = 0;
    if (m_28 > 25.0f)
        return 0;
    if (e->m_164 == 0 && ((PfxPlayerActor*)g_gamePointers->playerActor)->team == NULL)
        return 0;
    PfxVec3 from;
    PfxVec3 to;
    from.x = p->startPos[0];
    from.y = p->startPos[1];
    from.z = p->startPos[2];
    to.x = p->pos[0];
    to.y = p->pos[1];
    to.z = p->pos[2];
    Pfx3_Sweep_00047263(&from, &to, 0.0f, 0, 0, 0, 0, 0xF000, 0x1000, 0, 0, 0, 0);
    m_28 = m_28 + 1.0f;
    if (!(Pfx3_ColliderDefault_00046D8A()->flags & 1))
        return rested;
    f32 nx = Pfx3_ColliderDefault_00046D8A()->hitNormal[0];
    f32 ny = Pfx3_ColliderDefault_00046D8A()->hitNormal[1];
    f32 nz = Pfx3_ColliderDefault_00046D8A()->hitNormal[2];
    f32 d = 0.0f - Pfx3_ColliderDefault_00046D8A()->hitPos[0] * nx;
    d = d - Pfx3_ColliderDefault_00046D8A()->hitPos[1] * ny;
    d = d - Pfx3_ColliderDefault_00046D8A()->hitPos[2] * nz;
    f32 dist = p->pos[2] * nz + p->pos[1] * ny + p->pos[0] * nx + d;
    if (!(0.0f > dist))
        return rested;
    if (e->flags124 & 0x00200000) {
        p->life = 0.0f;
        if (e->def->Flags0C() & 2)
            Pfx_PlaySound(emitter, p->vel, p->pos);
    } else {
        p->pos[0] = p->pos[0] - dist * nx;
        p->pos[1] = p->pos[1] - dist * ny;
        p->pos[2] = p->pos[2] - dist * nz;
        f32 v = move[2] * nz + move[1] * ny + move[0] * nx;
        if (0.0f > v) {
            if (p->m_D4 - 1e-05f > 0.0f) {
                f32 k = (0.0f - (p->m_D4 + 1.0f) * v) / dt;
                p->vel[0] = k * nx + p->vel[0];
                p->vel[1] = k * ny + p->vel[1];
                p->vel[2] = k * nz + p->vel[2];
                p->m_D4 = (1.0f - e->def->bounceLoss) * p->m_D4;
                if (e->def->Flags0C() & 2)
                    Pfx_PlaySound(emitter, p->vel, p->pos);
            } else {
                p->vel[0] = 0.0f;
                p->vel[1] = 0.0f;
                p->vel[2] = 0.0f;
                rested = 1;
                p->wobbleSpeed0 = 0;
                p->wobbleSpeed1 = 0;
                p->wobbleSpeed2 = 0;
            }
            p->spin &= 0x3FF;
            p->tilt0 &= 0x3FF;
            p->tilt1 &= 0x3FF;
            s16 spin = p->spin;
            p->spinSpeed = p->spinSpeed >= 0 ? 0x20 : -0x20;
            if (spin >= -0x20 && spin <= 0x20) {
                p->spin = 0;
                p->spinSpeed = 0;
                Pfx_SinCos_00067607(0, &p->spinSin, &p->spinCos);
            }
            if (0.0f > (f32)p->tilt0Speed)
                p->tilt0Speed = -0x20;
            else
                p->tilt0Speed = 0x20;
            s32 tilt0 = p->tilt0;
            if (tilt0 >= 0xE0 && tilt0 <= 0x120) {
                p->tilt0 = 0x100;
                p->tilt0Speed = 0;
                Pfx_SinCos_00067607(0x100, &p->tiltSin[0], &p->tiltCos[0]);
            }
            p->tilt1Speed = p->tilt1Speed >= 0 ? 0x20 : -0x20;
            s16 tilt1 = p->tilt1;
            if (tilt1 >= -0x20 && tilt1 <= 0x20) {
                p->tilt1 = 0;
                p->tilt1Speed = 0;
                Pfx_SinCos_00067607(0, &p->tiltSin[1], &p->tiltCos[1]);
            }
        }
    }
    if ((e->flags124 & 0x08000000) && (e->flags12C & 0x00100000))
        emitter->SpawnChildren(particle, dt);
    return rested;
}

// ---- the particle updates ------------------------------------------------------------------
// The current viewport's camera axes (SXCamera.h's viewport, 0x002EEC5C): the
// x87 view direction column at +0x240 / +0x250 / +0x260 and the facing tilt.
struct PfxViewport {
    u8 m_000[0x240];
    f32 m_240;                    // 0x240
    u8 m_244[0x248 - 0x244];
    f32 m_248;                    // 0x248
    f32 m_24C;                    // 0x24C
    f32 m_250;                    // 0x250
    u8 m_254[0x258 - 0x254];
    f32 m_258;                    // 0x258
    f32 m_25C;                    // 0x25C
    f32 m_260;                    // 0x260
};
extern PfxViewport* g_pfxViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_pfxViewport_002EEC5C);
// The CRT atan through its thunk (SXCamera.cpp's Crt_atan_001FA81C): result in ST0.
x87 Crt_atan_001FA81C(double x);
PON_REF(0x001FA81C, &Crt_atan_001FA81C);
PON_REF(0x0012DE22, &ParticleEffect::KeyVelocity);
PON_REF(0x0012E14E, &ParticleEffect::KeyVelocitySpread);
PON_REF(0x0012E8AB, &ParticleEffect::KeySpin);
PON_REF(0x0012EB9A, &ParticleEffect::KeySpinSpread);
PON_REF(0x0012F08E, &ParticleEffect::KeyColour);
PON_REF(0x0012F48F, &ParticleEffect::KeySize);
PON_REF(0x0012F67B, &ParticleEffect::KeySize2);
PON_REF(0x0012D994, &ParticleEffect::Spin);
PON_REF(0x0012DB1C, &ParticleEffect::SpinOnly);
PON_REF(0x0012D7EB, &ParticleEffect::Wobble);
PON_REF(0x0012DB9A, &ParticleEffect::AnimateFrame);
PON_REF(0x001322BD, &Pfx_StopSound);

// The matrix an emitter follows: its own (flags128 0x08000000) or the one
// it was given (NULL: none).
static inline const f32* Pfx3_Matrix(PfxEmitter* e) {
    if (e->flags128 & 0x08000000)
        return e->matrix;
    return e->matrixPtr != NULL ? e->matrixPtr : NULL;
}

// How much the emitter's z axis faces the camera (0..1, clamped).
static inline f32 Pfx3_Facing(PfxEmitter* e) {
    const f32* m = Pfx3_Matrix(e);
    PfxViewport* vp = g_pfxViewport_002EEC5C;
    f32 vx = vp->m_240;
    f32 vy = vp->m_250;
    f32 vz = vp->m_260;
    f32 mx = 0.0f;
    f32 my = 0.0f;
    f32 mz = 1.0f;
    if (m != NULL) {
        mx = m[8];
        my = m[9];
        mz = m[10];
    }
    f32 facing = 0.0f - (mz * vz + my * vy + mx * vx);
    if (0.0f > facing)
        facing = 0.0f;
    if (facing > 1.0f)
        facing = 1.0f;
    return facing;
}

// The alpha fade of the emitter's fade in / out (m_123 bit 1: up to fadeRate1,
// bit 0: down to it) and the colour fades of the particle (rates per frame,
// flags12C 0x10000000 / 0x00400000 alpha fades over def->m_156 / m_15C frames
// at the start / end, 0x20000000 a constant one).
static inline void Pfx3_Fade(PfxEmitter* e, PfxParticle* p, s32 age, f32 dt) {
    if (e->m_123 & 3) {
        f32 a = p->fadeRate0 * dt + p->colour[3];
        p->colour[3] = a;
        if (e->m_123 & 2) {
            if (a >= p->fadeRate1) {
                *(u32*)&p->colour[3] = *(u32*)&p->fadeRate1;
                e->m_123 &= ~2;
            }
        } else if (p->fadeRate1 >= a) {
            *(u32*)&p->colour[3] = *(u32*)&p->fadeRate1;
            e->m_123 &= ~1;
        }
        return;
    }
    if (!(e->flags12C & 0x30400000))
        return;
    p->colour[0] = p->colour[0] - p->colourRate[0] * dt;
    p->colour[1] = p->colour[1] - p->colourRate[1] * dt;
    p->colour[2] = p->colour[2] - p->colourRate[2] * dt;
    if (e->flags12C & 0x20000000) {
        p->colour[3] = p->colour[3] - p->colourRate[3] * dt;
    } else {
        if ((e->flags12C & 0x10000000) && age < e->def->m_156)
            p->colour[3] = p->fadeRate0 * dt + p->colour[3];
        if ((e->flags12C & 0x00400000) && (f32)age >= p->life + p->age - (f32)e->def->m_15C)
            p->colour[3] = p->colour[3] - p->fadeRate1 * dt;
    }
    Colour_Clamp((Vec4*)p->colour, 1.0f);
}

// The size fade-in (until sizeFadeIn frames) and fade (from sizeStart frames).
static inline void Pfx3_Size(PfxParticle* p, s32 age, f32 dt) {
    if (p->sizeFadeIn != 0 && age <= p->sizeFadeIn) {
        p->m_44 = p->sizeXRate * dt + p->m_44;
        p->m_50 = p->sizeYRate * dt + p->m_50;
    }
    if (p->sizeStart != 0 && age >= p->sizeStart) {
        p->m_44 = p->m_44 - p->sizeX2Rate * dt;
        p->m_50 = p->m_50 - p->sizeY2Rate * dt;
    }
}

// The drag of the emitter: x and z towards 0, y down.
static inline void Pfx3_Drag(PfxEmitter* e, PfxParticle* p, f32 dt) {
    f32 k = e->drag[0] * dt;
    if (0.0f > p->vel[0])
        p->vel[0] = k + p->vel[0];
    else
        p->vel[0] = p->vel[0] - k;
    p->vel[1] = p->vel[1] - e->drag[1] * dt;
    k = e->drag[2] * dt;
    if (0.0f > p->vel[2])
        p->vel[2] = k + p->vel[2];
    else
        p->vel[2] = p->vel[2] - k;
}

// The particle's damping (m_72 percent per frame, less for steps below one
// frame) unless flags70 0x04 skips it once.
static inline void Pfx3_Damp(PfxParticle* p, f32 dt) {
    if (p->m_72 != 0 && !(p->flags70 & 4)) {
        f32 f = (f32)p->m_72 * 0.01f;
        if (1.0f > dt)
            f = f * dt;
        f32 dx = p->vel[0] * f;
        f32 dy = p->vel[1] * f;
        f32 dz = p->vel[2] * f;
        p->vel[0] = p->vel[0] - dx;
        p->vel[1] = p->vel[1] - dy;
        p->vel[2] = p->vel[2] - dz;
    }
    p->flags70 &= ~4;
}

// Updates a particle of an emitter with keys, spin, wobble, drag and
// collisions (the effect update's full path).
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=256 use=update
PON_FUNC(0x00133CCC) void ParticleEffect::UpdateParticle(PfxEmitter* e, PfxParticle* p, f32 dt) {
    s32 age = (s32)(p->age + 0.5f);
    PfxEmitterDef* def = e->def;
    if ((e->flags12C & 0x01000000) && p->m_73 == 0) {
        KeyVelocitySpread(def, p, dt);
        KeyVelocity(def, p, dt);
    }
    if ((e->flags12C & 0x00800000) && p->m_73 == 0)
        KeyColour(def, p, dt);
    else
        Pfx3_Fade(e, p, age, dt);
    if (e->flags124 & 0x04000000) {
        f32 facing = Pfx3_Facing(e);
        double a = fabs((double)facing);
        f32 af = (f32)a;
        p->colour[3] = (f32)((x87)a * (x87)e->colour[3]);
        f32 scale = af * 0.5f + 0.5f;
        p->m_44 = e->def->m_144 * scale;
        p->m_50 = e->def->m_14C * scale;
    }
    if ((e->flags12C & 0x00200000) && p->m_73 == 0) {
        KeySpinSpread(def, p, dt);
        KeySpin(def, p, dt);
        Spin(e, p, dt);
    } else if (e->flags128 & 0x04000000) {
        if (e->flags130 & 0x00000800) {
            PfxViewport* vp = g_pfxViewport_002EEC5C;
            f32 x = (vp->m_250 + vp->m_248) * 0.0f + vp->m_24C;
            f32 y = (vp->m_260 + vp->m_258) * 0.0f + vp->m_25C;
            if (x == 0.0f)
                x = 1e-05f;
            p->tilt0 = (s16)Pfx3_Ftol(Crt_atan_001FA81C((double)((x87)y / (x87)x)) * (x87)162.97466f);
        }
        Spin(e, p, dt);
    }
    if ((e->flags12C & 0x00004000) && p->m_73 == 0 && (e->flags124 & 0x00070000))
        Wobble(e, p, dt);
    if ((e->flags12C & 0x04000000) && p->m_73 == 0) {
        KeySize(def, p, dt);
        KeySize2(def, p, dt);
    } else {
        Pfx3_Size(p, age, dt);
    }
    if ((e->flags128 & 4) && p->m_73 == 0) {
        p->vel[0] = p->wobble[0] + p->vel[0];
        p->vel[1] = p->wobble[1] + p->vel[1];
        p->vel[2] = p->wobble[2] + p->vel[2];
        Pfx3_Drag(e, p, dt);
        p->vel[0] = p->vel[0] - p->wobble[0];
        p->vel[1] = p->vel[1] - p->wobble[1];
        p->vel[2] = p->vel[2] - p->wobble[2];
    }
    Pfx3_Damp(p, dt);
    f32 move[3];
    move[0] = p->wobble[0] + p->vel[0] * dt;
    move[1] = p->wobble[1] + p->vel[1] * dt;
    move[2] = p->wobble[2] + p->vel[2] * dt;
    p->pos[0] = p->pos[0] + move[0];
    p->pos[1] = p->pos[1] + move[1];
    p->pos[2] = p->pos[2] + move[2];
    if (p->m_73 == 0 && e->m_174 < 3) {
        s32 rested;
        if (e->flags128 & 0x03000000) {
            rested = CollidePlanes(e, p, move, dt);
        } else {
            if (!(e->flags124 & 0x00300000))
                goto frames;
            p->m_D2++;
            if (p->m_D2 >= def->collideEvery)
                p->m_D2 = 0;
            if (p->m_D2 != 0)
                goto frames;
            rested = CollideLevel(e, p, move, dt);
            if (!(p->owner->flags124 & 8)) {
                ((u32*)p->startPos)[0] = ((u32*)p->pos)[0];
                ((u32*)p->startPos)[1] = ((u32*)p->pos)[1];
                ((u32*)p->startPos)[2] = ((u32*)p->pos)[2];
            }
        }
        if (rested != 0) {
            Pfx_StopSound(e);
            return;
        }
    }
frames:
    if (e->flags124 & 0x03005000)
        AnimateFrame(e, p, dt);
}

// Updates a particle of a simple emitter: fades, facing, spin, size, drag and
// the planes only (the effect update's other path). The previous position is
// kept for the level collision.
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=256 use=update
PON_FUNC(0x001343FB) void ParticleEffect::UpdateParticle2(PfxEmitter* e, PfxParticle* p, f32 dt) {
    ((u32*)p->startPos)[0] = ((u32*)p->pos)[0];
    ((u32*)p->startPos)[1] = ((u32*)p->pos)[1];
    ((u32*)p->startPos)[2] = ((u32*)p->pos)[2];
    s32 age = (s32)(p->age + 0.5f);
    Pfx3_Fade(e, p, age, dt);
    if (e->flags124 & 0x04000000) {
        f32 facing = Pfx3_Facing(e);
        x87 a = fabs((double)facing);
        x87 scale = a * (x87)0.5f + (x87)0.5f;
        p->colour[3] = (f32)(scale * (x87)e->colour[3]);
        p->m_44 = (f32)(scale * (x87)e->def->m_144);
        p->m_50 = (f32)(scale * (x87)e->def->m_14C);
    }
    if (e->flags128 & 0x04000000)
        SpinOnly(e, p, dt);
    Pfx3_Size(p, age, dt);
    if (e->flags128 & 4)
        Pfx3_Drag(e, p, dt);
    Pfx3_Damp(p, dt);
    f32 move[3];
    move[0] = p->vel[0] * dt;
    move[1] = p->vel[1] * dt;
    move[2] = p->vel[2] * dt;
    p->pos[0] = p->pos[0] + move[0];
    p->pos[1] = p->pos[1] + move[1];
    p->pos[2] = p->pos[2] + move[2];
    if ((e->flags128 & 0x03000000) && e->m_174 < 3 && CollidePlanes(e, p, move, dt) != 0) {
        Pfx_StopSound(e);
        return;
    }
    if (e->flags124 & 0x03005000)
        AnimateFrame(e, p, dt);
}

// ---- the effect update (vftable slot 0) -----------------------------------------------------
// Cleared each update (0x80 bytes; not used here otherwise).
extern u8 g_pfxFrameTable_0030F800[0x80];
PON_REF(0x0030F800, &g_pfxFrameTable_0030F800);
// Visibility of a sphere in the viewport (SX2Game.cpp's Vis_SphereVisible).
u8 Pfx3_SphereVisible_00045180(void* sector, const f32* center, f32 radius, PfxViewport* vp);
PON_REF(0x00045180, &Pfx3_SphereVisible_00045180);
// Squared distance of two points (thiscall), signed distance of a point to a
// plane: both x87 results returned in ST0.
x87 __thiscall Pfx3_DistSq_0006918E(const f32* a, const f32* b);
x87 Pfx3_PlaneDist_00023EAD(const f32* point, const f32* plane);
PON_REF(0x0006918E, &Pfx3_DistSq_0006918E);
PON_REF(0x00023EAD, &Pfx3_PlaneDist_00023EAD);
// Removes a light made by 0x000A5B28.
void Pfx3_LightRemove_000A5D28(GamePointers* gp, u8* light);
PON_REF(0x000A5D28, &Pfx3_LightRemove_000A5D28);
// Draws / builds the shared geometry of an effect whose emitters share one set
// of particles (flags130 0x200000), with the first emitter's seeds (SG, cdecl).
void Pfx3_Fn_00168031(PfxEmitter* e);
PON_REF(0x00168031, &Pfx3_Fn_00168031);
PON_REF(0x0012FD6D, &Pfx_UseEmitterSeeds);
PON_REF(0x0012FD9D, &Pfx_RestoreSeeds);
PON_REF(0x00132423, &Pfx_UpdateAttachments);
PON_REF(0x0012D460, &PfxEmitter::RemoveParticle);
PON_REF(0x0012D5E1, &PfxEmitter::NewParticle);
PON_REF(0x00130663, &PfxEmitter::InitParticle);
PON_REF(0x001303F6, &PfxEmitter::SetMatrix);
PON_REF(0x00130131, &PfxEmitter::SetPos);
PON_REF(0x0012FE9E, &PfxEmitter::SetPosOffset);
PON_REF(0x0012F83F, &ParticleEffect::KeyEmitRate);
PON_REF(0x0012F8FC, &ParticleEffect::KeyPosition);
PON_REF(0x0012FAF6, &ParticleEffect::KeyDrift);
// The vector length helper (x87 result, thiscall; ParticleEffect_part2.cpp's declaration).
x87 __thiscall Pfx_Vec3Length_00019E36(const f32* v);
PON_REF(0x00019E36, &Pfx_Vec3Length_00019E36);

// The viewport fields the update reads (beyond PfxViewport): the camera plane
// (+0x154) and position (+0x27C).
static inline const f32* Pfx3_ViewPlane() {
    return (const f32*)((u8*)g_pfxViewport_002EEC5C + 0x154);
}
static inline const f32* Pfx3_ViewPos() {
    return (const f32*)((u8*)g_pfxViewport_002EEC5C + 0x27C);
}

// The key state an emitter restarts with (positions, drift and their rates).
static inline void Pfx3_ResetKeys(PfxEmitter* e) {
    e->emitKey = 0;
    if (e->keyTable != NULL) {
        e->keyTable->posKey[0] = 0;
        e->keyTable->posKey[1] = 0;
        e->keyTable->posKey[2] = 0;
        e->keyTable->driftKey[0] = 0;
        e->keyTable->driftKey[1] = 0;
        e->keyTable->driftKey[2] = 0;
        e->keyTable->posRate[0] = 0.0f;
        e->keyTable->posRate[1] = 0.0f;
        e->keyTable->posRate[2] = 0.0f;
        e->keyTable->driftRate[0] = 0.0f;
        e->keyTable->driftRate[1] = 0.0f;
        e->keyTable->driftRate[2] = 0.0f;
    }
    e->offset[0] = 0.0f;
    e->offset[1] = 0.0f;
    e->offset[2] = 0.0f;
    ((u32*)e->drift)[0] = ((u32*)e->def->drift)[0];
    ((u32*)e->drift)[1] = ((u32*)e->def->drift)[1];
    ((u32*)e->drift)[2] = ((u32*)e->def->drift)[2];
}

// Updates every emitter (following the particle that spawned it, visibility
// and distance, emission, end of life: restart, stop or removal), then every
// particle (age, life, the two particle updates, child emitters, removal of
// dead ones), then the trails (particles with m_71 leave copies behind).
// PON_TEST: conv=thiscall args=int,{0|1|0x101},{0x3F800000|0x40000000|0x3F000000|0x40400000|0|0xBF800000|0x41200000|0x3E99999A|0x3FD9999A} ret=int seeds=512 use=effect
PON_FUNC(0x0013489A) s32 ParticleEffect::vf00(s32, u8 visible, f32 dt) {
    memset(g_pfxFrameTable_0030F800, 0, sizeof(g_pfxFrameTable_0030F800));
    PfxEmitter* prev = NULL;
    u8 poolFull = 0;
    PfxEmitter* e = m_emitters;
    if (e != NULL) {
        do {
            e->def->m_D0 = 0;
            s16 rate = e->def->rate;
            if (rate == 100)
                e->timeStep = dt;
            else
                e->timeStep = (f32)rate * 0.01f * dt;
            m_10[2]++;
            PfxParticle* from = e->spawnedBy;
            e->flags12C &= ~0x80u;
            if (from == NULL || from->owner == NULL) {
                e->spawnedBy = NULL;
            } else if (e->flags130 & 0x01000000) {
                PfxEmitter* o = from->owner;
                if (e->flags124 & 0x00800000) {
                    f32 at[3];
                    const f32* m;
                    if (e->flags128 & 0x08000000)
                        m = o->matrix;
                    else if (e->matrixPtr != NULL)
                        m = o->matrixPtr;
                    else
                        m = NULL;
                    if (m != NULL) {
                        const f32* pm = o->prevMatrix;
                        f32 d1 = from->pos[1] - pm[13];
                        f32 d2 = from->pos[2] - pm[14];
                        f32 d0 = from->pos[0] - pm[12];
                        at[0] = pm[2] * d2 + pm[1] * d1 + d0 * pm[0] + pm[12];
                        at[1] = pm[6] * d2 + pm[5] * d1 + pm[4] * d0 + pm[13];
                        at[2] = pm[10] * d2 + pm[9] * d1 + pm[8] * d0 + pm[14];
                    } else {
                        at[0] = from->pos[0];
                        at[1] = from->pos[1];
                        at[2] = from->pos[2];
                    }
                    const f32* om = (o->flags128 & 0x08000000) ? o->matrix : o->matrixPtr;
                    if (om != NULL)
                        e->SetMatrix(om, 0x08000000);
                    memcpy(e->prevMatrix, e->spawnedBy->owner->prevMatrix, 0x40);
                    e->SetPos(at, 0);
                } else {
                    e->SetPosOffset(from->pos);
                }
            }
            u32 f = e->flags12C;
            if (!(f & 0x10)) {
                f32 radius = e->def->radius * 100.0f;
                void* sector = (void*)e->m_164;
                f32 center[3];
                center[0] = e->pos[0];
                center[1] = e->pos[1];
                center[2] = e->pos[2];
                if (((e->flags124 & 0x00800000) || (f & 0x40000000)) && e->particles != NULL) {
                    center[0] = e->particles->pos[0];
                    center[1] = e->particles->pos[1];
                    center[2] = e->particles->pos[2];
                }
                if (sector != NULL && ((*(u32*)sector & 4) || !(*(u32*)sector & 1))) {
                    e->flags12C = f | 0x80;
                } else if (!Pfx3_SphereVisible_00045180(sector, center, radius, g_pfxViewport_002EEC5C)) {
                    e->flags12C |= 0x80;
                } else {
                    f32 range = e->def->viewRange * 100.0f;
                    f32 distSq = (f32)Pfx3_DistSq_0006918E(center, Pfx3_ViewPos());
                    f32 rangeSq = range * range;
                    if (0.0f > range) {
                        if (rangeSq > distSq)
                            e->flags12C |= 0x80;
                    } else if (distSq > rangeSq) {
                        e->flags12C |= 0x80;
                    }
                    if (fabs((double)range) > 32000.0)
                        e->flags12C &= ~0x80u;
                }
                s32 lod = Pfx3_Ftol(Pfx3_PlaneDist_00023EAD(e->pos, Pfx3_ViewPlane()));
                e->m_174 = lod;
                if (lod < 0)
                    e->m_174 = -lod;
                if (e->m_174 != 0) {
                    e->m_174 = e->m_174 / (e->def->lodDistance * 100) + 1;
                    if (e->def->lodDistance > 0x140)
                        e->m_174 = 1;
                }
                if (e->m_174 == 0)
                    e->m_174 = 1;
            }
            u32 g = e->flags12C;
            e->m_122 = visible;
            if (g & 0x90) {
                if (!(g & 1)) {
                    if (e->time == 0.0f)
                        e->m_140 = 1.0f;
                    e->flags12C = g & ~0x90u;
                    goto active;
                }
                s32* sector = (s32*)e->m_164;
                if (e->flags128 & 0x200) {
                    if (sector != NULL && (*(u8*)sector & 1)) {
                        e->flags12C = g & ~0x90u;
                        e->m_122 = 0;
                        goto active;
                    }
                } else if ((e->flags128 & 0x400) && sector != NULL && (*(u8*)sector & 1)) {
                    e->m_122 = 0;
                    goto active;
                }
                Pfx_UpdateAttachments(e);
                PfxParticle* before = NULL;
                PfxParticle* p = e->particles;
                while (p != NULL) {
                    if ((e->flags12C & 0x4000) && p->m_73 == 0)
                        e->m_13C++;
                    if (p->m_DC != NULL) {
                        g_pfnFree(p->m_DC);
                        p->m_DC = NULL;
                    }
                    p = e->RemoveParticle(&before, p);
                }
                goto next;
            }
        active:
            m_10[3]++;
            if (e->m_140 > 0.0f) {
                PfxEmitterDef* def = e->def;
                if (e->flags130 & 0x00200000) {
                    e->time = e->time + e->timeStep;
                    e->m_140 = e->m_140 - e->timeStep;
                    goto next;
                }
                if (e->time != 0.0f) {
                    if (e->flags12C & 0x08000000)
                        KeyEmitRate(def, e, e->timeStep);
                    e->emitCount = e->emitRate * e->timeStep + e->emitCount;
                    if (e->flags12C & 0x02000000) {
                        KeyPosition(def, e, e->timeStep);
                        KeyDrift(def, e, e->timeStep);
                    }
                }
                f32 t = e->time;
                if (e->timeStep != 1.0f)
                    t = e->timeStep * 0.5f + t;
                s32 t0 = (s32)(t + 0.5f);
                s32 t1 = (s32)(e->timeStep + t + 0.5f);
                f32 count = e->emitCount;
                if (!((e->flags124 & 0x08000000) && !(e->flags12C & 0x00180000) && def->m_11E != 0) &&
                    !(def->flags04 & 0x00080000)) {
                    count = count / (f32)e->m_174;
                    if (m_08 > 1.0f)
                        count = count * 0.25f;
                    else if (m_08 > 0.5f)
                        count = count * 0.5f;
                }
                if (!(e->flags12C & 0x90) && (t0 < t1 || e->time == 0.0f) && t0 >= def->keyDelay) {
                    f32 step = 1.0f;
                    f32 left = count;
                    s32 alternate = 0;
                    if (e->timeStep > 1.0f && 1.0f > m_08)
                        step = 0.5f;
                    if (left > 0.0f) {
                        do {
                            if (e->m_14C >= 1.0f && (s16)e->m_13C > 0) {
                                e->m_13C--;
                                e->m_14C = 0.0f;
                                PfxParticle* np = e->NewParticle(&dt);
                                if (np != NULL)
                                    e->InitParticle(np, alternate);
                                else
                                    poolFull = 1;
                                if (step != 1.0f)
                                    alternate ^= 1;
                            }
                            e->m_14C = e->m_14C + count;
                            left = left - step;
                        } while (left > 0.0f);
                    }
                }
                Pfx_UpdateAttachments(e);
                e->time = e->time + e->timeStep;
                e->m_140 = e->m_140 - e->timeStep;
                goto next;
            }
            if (e->flags12C & 1) {
                // Loops: restart (and run again at once).
                Pfx3_ResetKeys(e);
                *(u32*)&e->m_140 = *(u32*)&e->time;
                if (!(m_emitters->flags130 & 0x00200000))
                    e->time = 0.0f;
                continue;
            }
            if (e->m_11A == 0) {
                // Nothing left of it: remove the emitter.
                if (e->attached != NULL) {
                    Pfx3_LightRemove_000A5D28(g_gamePointers, e->attached);
                    e->attached = NULL;
                }
                Pfx_StopSound(e);
                if (e->actor != NULL) {
                    e->boneIndex = -1;
                    e->actor = NULL;
                }
                if (e->owner != NULL && *e->owner == e)
                    *e->owner = NULL;
                e->owner = NULL;
                PfxEmitter* after = e->next;
                if (prev == NULL) {
                    m_lastEmitter = after;
                    m_emitters = after;
                    if (e->keyTable != NULL)
                        g_pfnFree(e->keyTable);
                    g_pfnFree(e);
                    e = m_emitters;
                } else {
                    prev->next = after;
                    if (e->keyTable != NULL)
                        g_pfnFree(e->keyTable);
                    g_pfnFree(e);
                    e = prev->next;
                }
                m_10[1] -= sizeof(PfxEmitter);
                continue;
            }
            // Its particles are still alive: stop emitting.
            Pfx3_ResetKeys(e);
            if (e->flags12C & 0x08000000) {
                e->flags12C &= ~0x08000000u;
                e->emitRate = 0.0f;
            }
            e->flags12C &= ~0x02000000u;
            Pfx_UpdateAttachments(e);
            e->m_11A = 0;
        next:
            prev = e;
            e = e->next;
        } while (e != NULL);
        if (poolFull == 1)
            RimTrace("You can't have more than 2000 particles at once sucka, tweak yo shit!!!\n");
    }

    s32 index = 0;
    for (e = m_emitters; e != NULL; e = e->next) {
        e->def->m_D0++;
        if (e->flags12C & 0x90)
            continue;
        e->index = (u16)index++;
        if ((e->flags130 & 0x00200000) && m_emitters->time >= (f32)m_emitters->def->keyDelay) {
            Pfx_UseEmitterSeeds(m_emitters);
            Pfx3_Fn_00168031(e);
            Pfx_RestoreSeeds();
        }
        PfxParticle* before = NULL;
        PfxParticle* p = e->particles;
        while (p != NULL) {
            if (p->life > 0.0f) {
                PfxEmitter* o = p->owner;
                o->m_11A = 1;
                if (o->parent != NULL)
                    o->parent->m_11A = 1;
                u32 of = p->owner->flags124;
                if ((of & 4) && !(of & 0x70009) && !(o->flags12C & 0x05A00000))
                    UpdateParticle2(o, p, o->timeStep);
                else
                    UpdateParticle(o, p, o->timeStep);
                m_10[4]++;
                if ((o->flags124 & 0x08000000) && !(o->flags12C & 0x00180000)) {
                    s16 end = o->def->m_11E;
                    if (end != 0) {
                        f32 a = p->age;
                        f32 b = (f32)end;
                        if (o->timeStep != 1.0f) {
                            f32 h = o->timeStep * 0.5f;
                            a = h + a;
                            b = h + b;
                        }
                        s32 ia = (s32)(a + 0.5f);
                        s32 ib = (s32)(a + o->timeStep + 0.5f);
                        if (ia < ib && ia >= o->def->m_120 && ia < (s32)(b + 0.5f))
                            o->SpawnChildren(p, o->timeStep);
                    }
                }
                p->age = p->age + o->timeStep;
                p->life = p->life - o->timeStep;
                before = p;
                p = p->next;
            } else {
                u32 ef = e->flags12C;
                if ((ef & 0x4000) && p->m_73 == 0)
                    e->m_13C++;
                if ((e->flags124 & 0x08000000) && (ef & 0x00080000))
                    e->SpawnChildren(p, e->timeStep);
                if (p->m_DC != NULL) {
                    g_pfnFree(p->m_DC);
                    p->m_DC = NULL;
                }
                p = e->RemoveParticle(&before, p);
            }
        }
    }

    for (e = m_emitters; e != NULL; e = e->next) {
        if (e->spawnedBy != NULL && e->spawnedBy->owner == NULL)
            e->spawnedBy = NULL;
        if ((e->flags12C & 0x90) || e->def->m_D4 == 0 || (e->flags130 & 0x00200000))
            continue;
        for (PfxParticle* p = e->particles; p != NULL; p = p->next) {
            if (p->m_71 == 0 || !(p->life > 0.0f))
                continue;
            PfxEmitter* o = p->owner;
            if (!(o->flags124 & 0xC) || p->m_73 != 0)
                continue;
            f32 d[3];
            d[0] = p->startPos[0] - p->pos[0];
            d[1] = p->startPos[1] - p->pos[1];
            d[2] = p->startPos[2] - p->pos[2];
            x87 len = Pfx_Vec3Length_00019E36(d);
            if (!(len * (x87)o->timeStep >= (x87)(s32)p->m_71 / len))
                continue;
            f32 old[3];
            old[0] = p->startPos[0];
            old[1] = p->startPos[1];
            old[2] = p->startPos[2];
            ((u32*)p->startPos)[0] = ((u32*)p->pos)[0];
            ((u32*)p->startPos)[1] = ((u32*)p->pos)[1];
            ((u32*)p->startPos)[2] = ((u32*)p->pos)[2];
            if (o->flags124 & 0x800)
                Pfx_Vec4Copy_00038C0C(p->colour, o->colour);
            PfxParticle* np = o->NewParticle(&dt);
            if (np == NULL)
                continue;
            PfxParticle* keep = np->next;
            memcpy(np, p, sizeof(PfxParticle));
            memcpy(np->startPos, p->startPos, 0x50);
            np->wobble[0] = 0.0f;
            np->wobble[1] = 0.0f;
            np->wobble[2] = 0.0f;
            np->m_DC = NULL;
            np->next = keep;
            np->m_73 = 1;
            f32 life = (f32)p->m_71;
            np->life = life;
            f32 step = np->owner->timeStep;
            if (step > 1.0f && step > life)
                *(u32*)&np->life = *(u32*)&np->owner->timeStep;
            np->vel[0] = 0.0f;
            np->vel[1] = 0.0f;
            np->vel[2] = 0.0f;
            np->age = 0.0f;
            np->startPos[0] = old[0];
            np->startPos[1] = old[1];
            np->startPos[2] = old[2];
        }
    }
    return 0;
}
