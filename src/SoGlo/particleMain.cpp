// particleMain.cpp - Z:\M3\Code\SoGlo\particleMain.cpp (0x00137CFD-0x001383B2): the particle
// engine's C API (see particleMain.h).
//
// Bounds (observed): SpaceWarps.cpp ends with SpaceWarpEffect's slot 0 at 0x00137CFC. This TU's
// .rdata (no float triplet) runs from "ParticleGen" (0x002A78D0) to "PURGE: Particle Engine\n"
// (0x002A7A24); the language names that follow belong to the Louie file TU (its .data table
// 0x002D7F18 is read by 0x00138460), whose code starts with ScheduleLoadLevel at 0x001383B3.
// The two free-list accessors 0x00137CFD / 0x00137D06 (called by ParticleEffect.cpp) are taken
// as this file's first functions. BSS: 0x0030F880-0x0030F8DB (engine pointers, timers, debug
// switches that nothing sets).
#include "particleMain.h"

#include "SoGlo/ParticleEngine/ParticleEngine.h"
#include "SU/SU_LinkList.h"
#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

#define PARTICLEMAIN_FILE "Z:\\M3\\Code\\SoGlo\\particleMain.cpp"
// MSVC keeps the NULL test of a new-expression whose result is then used as `this`; clang
// would drop it. A compiler barrier (forcing a reload) prevents that.
#define KEEP_NULL_CHECK() __asm__ volatile("" ::: "memory")

// ---- globals ---------------------------------------------------------------------------
// Time spent in the two engines' updates (platform frame timer), summed into
// ParticleEffect +8 at the next update.
PON_DATA(0x0030F880) f32 g_pfxUpdateTime_0030F880;
PON_DATA(0x0030F884) f32 g_pfxWarpTime_0030F884;
PON_DATA(0x0030F888) ParticleEngine* g_pfxEngine_0030F888;
PON_DATA(0x0030F88C) SpaceWarpEffect* g_pfxSpaceWarpEngine_0030F88C;
PON_DATA(0x0030F890) SpaceWarpEffect* g_spaceWarps_0030F890;
PON_DATA(0x0030F894) ParticleEffect* g_particleEffect_0030F894;
PON_DATA(0x0030F898) Perlin* g_pfxPerlin_0030F898;
// Cleared by every update, not read by any code (per-frame statistics, hypothesis).
PON_DATA(0x0030F89C) s32 g_pfxStats_0030F89C[6];
// Debug switches (never set): the engines are updated unless 0x0030F8BC or 0x0030F8D8 is
// set, or always while 0x0030F8C0 is set.
PON_DATA(0x0030F8BC) s32 g_pfxPause_0030F8BC;
PON_DATA(0x0030F8C0) s32 g_pfxForceUpdate_0030F8C0;
PON_DATA(0x0030F8D8) s32 g_pfxPause2_0030F8D8;

// ---- externals -------------------------------------------------------------------------
PON_REF(0x0012CEAD, &Pfx_FindSpaceWarp);
PON_REF(0x0012CEFC, &Pfx_FindParticle);
PON_REF(0x0012CF9E, &Pfx_FreeWads);
PON_REF(0x0012D574, &Pfx_AllocParticles);
PON_REF(0x001322BD, &Pfx_StopSound);
PON_REF(0x0012D460, &PfxEmitter::RemoveParticle);
PON_REF(0x0013054B, &PfxEmitter::Stop);
PON_REF(0x001305F7, &ParticleEffect::SetEmitters);
PON_REF(0x001326BC, &ParticleEffect::CreateEmitter);
PON_REF(0x00112721, &Perlin::Init);
PON_REF(0x001136A0, &SinTable_Init);
extern s32 g_pfxPools;                     // 0x0030F7FC (ParticleEffect.cpp)
// The empty function: called once without arguments by the update (a debug hook compiled
// away), and as the allocation namer.
void Pfx_Empty_00023ECD();
PON_REF(0x00023ECD, &Pfx_Empty_00023ECD);
void NP3_NameAllocation_00023ECD(const void* p, const char* name);
PON_REF(0x00023ECD, &NP3_NameAllocation_00023ECD);
// Platform interface hooks (set by XBRender.cpp): before / after drawing the particles, the
// frame timer.
extern void (*g_pfxPreRender_002EF38C)(GamePointers* gp);
PON_REF(0x002EF38C, &g_pfxPreRender_002EF38C);
extern void (*g_pfxPostRender_002EF390)(GamePointers* gp);
PON_REF(0x002EF390, &g_pfxPostRender_002EF390);
extern x87 (*g_pfxFrameTime_002EFB18)();
PON_REF(0x002EFB18, &g_pfxFrameTime_002EFB18);
// Platform statistics of the particle engine: copies of ParticleEffect +0x18 / +0x20 / +0x24
// and +0x44 / +0x48, with decaying maxima of the last two (every 32 frames: -1 / -3).
extern s32 g_pfxStatUpdated_002EF6A4;
PON_REF(0x002EF6A4, &g_pfxStatUpdated_002EF6A4);
extern s32 g_pfxStatEmitters_002EF6A8;
PON_REF(0x002EF6A8, &g_pfxStatEmitters_002EF6A8);
extern s32 g_pfxStatParticles_002EF6AC;
PON_REF(0x002EF6AC, &g_pfxStatParticles_002EF6AC);
extern s32 g_pfxStat44_002EF6B8;
PON_REF(0x002EF6B8, &g_pfxStat44_002EF6B8);
extern s32 g_pfxStat44Max_002EF6BC;
PON_REF(0x002EF6BC, &g_pfxStat44Max_002EF6BC);
extern s32 g_pfxStat48_002EF6C0;
PON_REF(0x002EF6C0, &g_pfxStat48_002EF6C0);
extern s32 g_pfxStat48Max_002EF6C4;
PON_REF(0x002EF6C4, &g_pfxStat48Max_002EF6C4);
// The platform interface's first word (a frame counter: the maxima decay when its low five
// bits are 0).
extern u8 g_platformFrame_002EEC88;
PON_REF(0x002EEC88, &g_platformFrame_002EEC88);
// Removes a light from the level (0x000A5D28: the emitter's attached light).
void Level_RemoveLight_000A5D28(GamePointers* gp, u8* light);
PON_REF(0x000A5D28, &Level_RemoveLight_000A5D28);
// The resource manager (+0x39: busy loading; the WADs are kept then).
struct PfxResourceManager {
    u8 m_00[0x39];
    u8 busy;                      // 0x39
};
extern PfxResourceManager* g_pfxResources_0030FDE8;
PON_REF(0x0030FDE8, &g_pfxResources_0030FDE8);

// Perlin's constructor is the folded empty constructor 0x000FA33B (config/symbols.d).
struct PfxPerlin : Perlin {
    PfxPerlin();
};

// Fields of the particle definition the effect start uses (ParticleEngine.h's PfxDef /
// ParticleEffect.h's PfxEmitterDef, as raw offsets).
static inline u32& Def_Flags04(PfxDef* d) {
    return *(u32*)((u8*)d + 0x04);
}
static inline u32& Def_Flags0C(PfxDef* d) {
    return *(u32*)((u8*)d + 0x0C);
}

// ---- the free particle list --------------------------------------------------------------
// PON_TEST: ret=ptr poke=0x0030F894:0x40500000
PON_FUNC(0x00137CFD) PfxParticle* Pfx_FreeParticles_00137CFD() {
    return g_particleEffect_0030F894->m_freeParticles;
}

// PON_TEST: args=ptr ret=void poke=0x0030F894:0x40500000
PON_FUNC(0x00137D06) void Pfx_SetFreeParticles_00137D06(PfxParticle* p) {
    g_particleEffect_0030F894->m_freeParticles = p;
}

// ---- start-up --------------------------------------------------------------------------
// Once: the sine table, the Perlin noise ("Perlin", seed 100), the space warp engine
// ("SpaceWarps") and the ParticleEffect ("ParticleGen") with its particle pool. The version
// is printed with %f from an int (7).
// PON_TEST: ret=void poke=0x0030F894:{0|0|0x40500000} stub=0x00046D5B:{0x40600000|0x40610000|0x40620000|0}
// PON_TEST: execute=0x000FA33B,0x00136DA1,0x00130617
PON_FUNC(0x00137D14) void particleEngineInit() {
    if (g_particleEffect_0030F894 != NULL)
        return;
    RimTrace("INIT: Particle Engine V%1.1f\n", 7);
    SinTable_Init();
    g_pfxPerlin_0030F898 = new (PARTICLEMAIN_FILE, 252) PfxPerlin;
    KEEP_NULL_CHECK();
    g_pfxPerlin_0030F898->Init(100);
    NP3_NameAllocation_00023ECD(g_pfxPerlin_0030F898, "Perlin");
    SpaceWarpEffect* warps = new (PARTICLEMAIN_FILE, 281) SpaceWarpEffect;
    g_spaceWarps_0030F890 = warps;
    g_pfxSpaceWarpEngine_0030F88C = warps;
    NP3_NameAllocation_00023ECD(warps, "SpaceWarps");
    ParticleEffect* effect = new (PARTICLEMAIN_FILE, 291) ParticleEffect;
    g_particleEffect_0030F894 = effect;
    NP3_NameAllocation_00023ECD(effect, "ParticleGen");
    Pfx_AllocParticles();
    g_pfxEngine_0030F888 = g_particleEffect_0030F894;
}

// ---- the update ------------------------------------------------------------------------
// PON_FIXTURE update: poke=0x0030F894:{0x40500000|0x40500000|0x40500000|0} poke=0x0030F888:0x40600000 poke=0x40600000:0x002A7790
// PON_FIXTURE update: poke=0x0030F88C:0x40610000 poke=0x40610000:0x002A7848 poke=0x002EF38C:{0|0x00023ECD} poke=0x002EF390:{0x00023ECD|0}
// PON_FIXTURE update: poke=0x002EFB18:0x00177DD3 stub=0x00177DD3:f{0.5|1.25|0.3333333333|-2.7182818} poke=0x0030F880:{0x3F800000|0x3DCCCCCD}
// PON_FIXTURE update: poke=0x0030F884:{0x3E99999A|0} poke=0x4050002C:{0x41200000|0x3F8CCCCD} poke=0x0030F8BC:{0|0|1} poke=0x0030F8D8:{0|0|1} poke=0x0030F8C0:{0|1|0}
// PON_FIXTURE update: poke=0x40500044:{5|100|0xFFFFFFFF} poke=0x40500048:{7|300} poke=0x002EF6BC:{0|50|0xFFFFFFFE} poke=0x002EF6C4:{0xFFFFFFFB|299|0} poke=0x002EEC88:{0|0x20|0x41|0x3F|0x10}
// PON_TEST: args={1|0|1},{1|0},{0x3F800000|0x3F2AAAAB|0x40000000} ret=void use=update seeds=128
PON_FUNC(0x00137E31) void particleEngineUpdate(s32 update, s32 render, f32 dt) {
    ParticleEffect* pe = g_particleEffect_0030F894;
    if (pe == NULL)
        return;
    pe->m_10[2] = 0;
    pe->m_10[3] = 0;
    pe->m_10[4] = 0;
    pe->m_10[5] = 0;
    pe->m_28 = 0.0f;
    pe->m_30[0] = 0;
    pe->m_30[1] = 0;
    pe->m_30[2] = 0;
    pe->m_30[3] = 0;
    pe->m_30[4] = 0;
    *(s32*)&pe->m_44[0] = 0;
    *(s32*)&pe->m_44[4] = 0;
    Pfx_Empty_00023ECD();
    if (render != 0 && g_pfxPreRender_002EF38C != NULL)
        g_pfxPreRender_002EF38C(g_gamePointers);
    if (update != 0) {
        g_pfxStats_0030F89C[5] = 0;
        g_pfxStats_0030F89C[4] = 0;
        g_pfxStats_0030F89C[3] = 0;
        g_pfxStats_0030F89C[2] = 0;
        g_pfxStats_0030F89C[1] = 0;
        g_pfxStats_0030F89C[0] = 0;
        pe->m_2C = pe->m_2C + dt;
        g_particleEffect_0030F894->m_08 = g_pfxWarpTime_0030F884 + g_pfxUpdateTime_0030F880;
        g_pfxUpdateTime_0030F880 = 0.0f;
        g_pfxWarpTime_0030F884 = 0.0f;
        if ((g_pfxPause_0030F8BC == 0 && g_pfxPause2_0030F8D8 == 0) || g_pfxForceUpdate_0030F8C0 != 0) {
            g_pfxUpdateTime_0030F880 = (f32)(g_pfxUpdateTime_0030F880 - g_pfxFrameTime_002EFB18());
            g_pfxEngine_0030F888->vf00(update, (u8)render, dt);
            g_pfxUpdateTime_0030F880 = (f32)(g_pfxFrameTime_002EFB18() + g_pfxUpdateTime_0030F880);
            g_pfxWarpTime_0030F884 = (f32)(g_pfxWarpTime_0030F884 - g_pfxFrameTime_002EFB18());
            g_pfxSpaceWarpEngine_0030F88C->vf00(update, (u8)render, dt);
            g_pfxWarpTime_0030F884 = (f32)(g_pfxFrameTime_002EFB18() + g_pfxWarpTime_0030F884);
        }
    }
    if (render != 0) {
        g_pfxEngine_0030F888->vf04(update);
        if (g_pfxPostRender_002EF390 != NULL)
            g_pfxPostRender_002EF390(g_gamePointers);
        g_pfxStatUpdated_002EF6A4 = pe->m_10[2];
        g_pfxStatEmitters_002EF6A8 = pe->m_10[4];
        g_pfxStatParticles_002EF6AC = pe->m_10[5];
        s32 a = *(s32*)&pe->m_44[0];
        g_pfxStat44_002EF6B8 = a;
        s32 b = *(s32*)&pe->m_44[4];
        g_pfxStat48_002EF6C0 = b;
        if (a > g_pfxStat44Max_002EF6BC)
            g_pfxStat44Max_002EF6BC = a;
        if (b > g_pfxStat48Max_002EF6C4)
            g_pfxStat48Max_002EF6C4 = b;
        if ((g_platformFrame_002EEC88 & 0x1F) == 0) {
            g_pfxStat44Max_002EF6BC--;
            g_pfxStat48Max_002EF6C4 -= 3;
        }
    }
}

// ---- starting effects ------------------------------------------------------------------
// PON_TEST: args={1|7|0xFFFF},ptr,ptr,ptr,{0x40400100|0} ret=ptr poke=0x40400100:{0|0|0x40700000} poke=0x0030F890:0x40500000
// PON_TEST: stub=0x0012CEAD:{0x40600000|0x40600000|0} stub=0x001358E3:{0x40800000|0x40800000|0}
PON_FUNC(0x00138005) SpaceWarp* particleEngineCreateSpaceWarp(s32 id, const Vec3* pos, const Mat4* matrix,
                                                              u32* state, SpaceWarp** handle) {
    if (handle != NULL) {
        if (*handle != NULL)
            return *handle;
        *handle = NULL;
    }
    PfxWarpDef* def = (PfxWarpDef*)Pfx_FindSpaceWarp(id);
    if (def == NULL)
        return NULL;
    SpaceWarp* w = g_spaceWarps_0030F890->Create(def, pos, matrix, state);
    if (w != NULL)
        w->owner = handle;
    if (handle != NULL)
        *handle = w;
    return w;
}

// Clears the definition's flags 0C bit 0x10 and 04 bits 0x30 and records the id (+0x1D6).
// Effects without flag 0C bit 0 are limited to +0xD1 running copies (+0xD0) and every effect
// to one start per +0xCE frames of ParticleEffect +0x2C (time of the last start at +0xD2);
// flags04 bit 0x080000 blocks it. The flags-0C bit 0x10 test after the clear cannot succeed.
// PON_FIXTURE start: poke=0x40800100:{0|0|0x40700000} stub=0x0012CEFC:{0x40600000|0x40600000|0} poke=0x0030F894:0x40500000
// PON_FIXTURE start: poke=0x40600004:{0|0x30|0x80000|0x80030} poke=0x4060000C:{0|1|0x10|0x11}
// PON_FIXTURE start: poke=0x406000CC:{0x00050000|0x00000000|0x00640000|0xFFFF0000} poke=0x406000D0:{0x00140102|0x01000201|0xFFF60303|0}
// PON_FIXTURE start: poke=0x4050002C:{0x41200000|0x41A3D70A|0|0x3F000000} stub=0x001326BC:{0x40900000|0x40900000|0}
// PON_TEST: args={1|0x1234|0xFFFF},ptr,ptr,ptr,ptr,int,int,{0x40800100|0} ret=ptr use=start seeds=128
PON_FUNC(0x00138049) PfxEmitter* particleEngineCreateEffect(s32 id, const f32* pos, const f32* dir,
                                                            PfxEmitter* parent, const f32* matrix, u32 flags,
                                                            s32 sector, PfxEmitter** handle) {
    if (handle != NULL) {
        if (*handle != NULL)
            return *handle;
        *handle = NULL;
    }
    PfxDef* def = Pfx_FindParticle(id);
    if (def == NULL)
        return NULL;
    Def_Flags0C(def) &= ~0x10u;
    Def_Flags04(def) &= ~0x30u;
    u32 f0C = Def_Flags0C(def);
    u8* d = (u8*)def;
    *(u16*)(d + 0x1D6) = (u16)id;
    if (!(f0C & 1) && d[0xD0] > d[0xD1])
        return NULL;
    s32 now = (s32)(g_particleEffect_0030F894->m_2C + 0.5f);
    if (now - *(s16*)(d + 0xD2) < *(s16*)(d + 0xCE))
        return NULL;
    *(s16*)(d + 0xD2) = (s16)now;
    if (f0C & 0x10)
        return NULL;
    if (d[6] & 8)
        return NULL;
    PfxEmitter* e = g_particleEffect_0030F894->CreateEmitter((PfxEmitterDef*)def, pos, dir, parent, matrix, flags,
                                                             sector);
    if (e != NULL)
        e->owner = handle;
    if (handle != NULL)
        *handle = e;
    return e;
}

// PON_TEST: args={0x40700000|0} ret=void poke=0x0030F894:{0x40500000|0x40500000|0} stub=0x001305F3:0x40600000
// PON_TEST: poke=0x40600180:{0x40700000|0} poke=0x40600170:{0x40610000|0} poke=0x40610180:{0x40700000|1} poke=0x40610170:0
PON_FUNC(0x00138114) void particleEngineStopActorEffects(void* actor) {
    ParticleEffect* pe = g_particleEffect_0030F894;
    if (pe == NULL)
        return;
    for (PfxEmitter* e = pe->FirstEmitter(); e != NULL; e = e->next) {
        if (e->actor == actor)
            e->Stop(0);
    }
}

// ---- removing ----------------------------------------------------------------------------
// Every emitter: its light removed, sound stopped, actor link and owner handle cleared, then
// unlinked (the list restarts at the next one) and freed with its key tables; the emitter
// memory counter (+0x14) drops by 0x1CC each. Then the counters are cleared.
// PON_FIXTURE remove: poke=0x0030F894:{0x40500000|0x40500000|0} stub=0x001305F3:{0x40600000|0x40610000|0}
// PON_FIXTURE remove: poke=0x40600178:{0|0x40700000} poke=0x40600180:{0|0x40710000} poke=0x40600168:{0|0x40720000|0x40720100} poke=0x40720000:0x40600000
// PON_FIXTURE remove: poke=0x40720100:5 poke=0x406001C8:{0|0x40730000} poke=0x40600170:0x40610000
// PON_FIXTURE remove: poke=0x40610178:{0x40740000|0} poke=0x40610180:{0x40750000|0} poke=0x40610168:{0x40720200|0} poke=0x40720200:0x40610000 poke=0x406101C8:{0x40760000|0}
// PON_TEST: ret=void use=remove seeds=96 poke=0x002EFB0C:0x0004696D
PON_FUNC(0x00138149) void particleEngineRemoveEffects() {
    RimTrace("*** ALL PARTICLE EFFECTS REMOVED\n");
    if (g_particleEffect_0030F894 == NULL)
        return;
    PfxEmitter* e = g_particleEffect_0030F894->FirstEmitter();
    ParticleEffect* pe = g_particleEffect_0030F894;
    while (e != NULL) {
        if (e->attached != NULL) {
            Level_RemoveLight_000A5D28(g_gamePointers, e->attached);
            e->attached = NULL;
        }
        Pfx_StopSound(e);
        if (e->actor != NULL) {
            e->boneIndex = -1;
            e->actor = NULL;
        }
        PfxEmitter** owner = e->owner;
        if (owner != NULL && *owner == e)
            *owner = NULL;
        PfxEmitter* next = e->next;
        e->owner = NULL;
        g_particleEffect_0030F894->SetEmitters(next);
        if (e->keyTable != NULL)
            g_pfnFree(e->keyTable);
        g_pfnFree(e);
        e = g_particleEffect_0030F894->FirstEmitter();
        pe->m_10[1] += -0x1CC;
    }
    g_particleEffect_0030F894->SetEmitters(NULL);
    for (s32 i = 0; i < 6; i++)
        pe->m_10[i] = 0;
    pe->m_28 = 0.0f;
    for (s32 i = 0; i < 5; i++)
        pe->m_30[i] = 0;
}

// Every particle of every emitter: its key block freed, then removed (to the free list).
// The `prev` the removal gets is set once for all emitters.
// PON_FIXTURE parts: poke=0x0030F894:{0x40500000|0x40500000|0} stub=0x001305F3:{0x40600000|0} poke=0x40600170:{0x40610000|0} poke=0x40610170:0
// PON_FIXTURE parts: poke=0x4060016C:{0x40700000|0} poke=0x4061016C:{0x40700100|0x40700000} poke=0x407000DC:{0|0x40800000} poke=0x407001DC:{0x40800100|0}
// PON_TEST: ret=void use=parts seeds=96 stub=0x0012D460:{0x40700100|0|0} deref=0x0012D460:0:4 poke=0x002EFB0C:0x0004696D
PON_FUNC(0x0013824D) void particleEngineRemoveParticles() {
    RimTrace("*** ALL PARTICLES REMOVED\n");
    if (g_particleEffect_0030F894 == NULL)
        return;
    PfxEmitter* e = g_particleEffect_0030F894->FirstEmitter();
    if (e == NULL)
        return;
    PfxParticle* prev = NULL;
    do {
        PfxParticle* p = e->particles;
        while (p != NULL) {
            if (p->m_DC != NULL) {
                g_pfnFree(p->m_DC);
                p->m_DC = NULL;
            }
            p = e->RemoveParticle(&prev, p);
        }
        e->particles = p;
        e = e->next;
    } while (e != NULL);
}

// PON_TEST: ret=void poke=0x0030F890:0x40500000 stub=0x00117B81:{0x40600000|0x40610000|0} stub=0x001357A8:this
// PON_TEST: poke=0x40600000:{0|0x40700000} poke=0x40700000:{0x40600000|0} poke=0x40610000:{0x40700100|0} poke=0x40700100:0x40610000
PON_FUNC(0x001382BE) void particleEngineRemoveSpaceWarps() {
    SpaceWarp* w;
    while ((w = g_spaceWarps_0030F890->GetWarps()) != NULL) {
        if (w->owner != NULL && *w->owner == w)
            *w->owner = NULL;
        w->owner = NULL;
        g_spaceWarps_0030F890->SetWarps(w->next);
        delete w;
    }
    g_spaceWarps_0030F890->SetWarps(w);
}

// PON_TEST: args={1|0} ret=void poke=0x0030F894:{0x40500000|0x40500000|0} poke=0x0030FDE8:{0|0x40600000} poke=0x40600038:{0|0x100|0xFF00}
// PON_TEST: poke=0x40500058:{0|0x40700000} poke=0x002EFB0C:0x0004696D
PON_FUNC(0x0013830C) void particleEnginePurge(s32 freeAll) {
    if (g_particleEffect_0030F894 == NULL)
        return;
    RimTrace("PURGE: Particle Engine\n");
    particleEngineRemoveParticles();
    RimTrace("-- particleEngineRemoveEffects\n");
    particleEngineRemoveEffects();
    RimTrace("-- particleEngineRemoveSpaceWarps\n");
    particleEngineRemoveSpaceWarps();
    if (g_pfxResources_0030FDE8 == NULL || g_pfxResources_0030FDE8->busy == 0) {
        RimTrace("-- PlatformFreeParticles\n");
        Pfx_FreeWads();
    }
    if (freeAll != 0) {
        RimTrace("-- Particle Engine Free All Particle Allocations\n");
        if (g_particleEffect_0030F894->m_pool != NULL)
            g_pfnFree(g_particleEffect_0030F894->m_pool);
        g_particleEffect_0030F894->m_pool = NULL;
        g_pfxPools = 0;
        g_particleEffect_0030F894->m_freeParticles = NULL;
    }
    RimTrace("PURGED: Particle Engine\n");
}
