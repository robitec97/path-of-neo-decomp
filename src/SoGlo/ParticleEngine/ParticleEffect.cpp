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
// Part 1 (0x0012D460-0x0012FD06). Most functions here are ParticleEffect
// methods that do not use `this`; the effect update (0x00133CCC, 0x001343FB,
// 0x0013489A) calls them per particle with the emitter or its definition.
// Times are frames; angles are 1024 per turn (2.8444445 per degree).
#include "ParticleEffect.h"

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
