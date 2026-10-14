// SpaceWarps.h - the SoGlo particle engine's space warps (Z:\M3\Code\SoGlo\ParticleEngine\
// SpaceWarps.cpp, 0x00135784-0x00137CFC): force fields (box, sphere, cylinder) made from the
// definitions of common\effects\<name>_SW.wad that push particles, cloth and (through Havok
// phantoms) physics bodies, with Perlin-noise turbulence.
//
// Class names: SpaceWarpEffect from RTTI (.?AVSpaceWarpEffect@@, base ParticleEngine, vftable
// 0x002A7848). "farRange" / "nearRange" come from the message "Invalid fall off (farRange >
// nearRange) for space warp."; every other name is descriptive.
#pragma once
#include <pon/pon.h>

#include "ParticleEffect.h"
#include "unknown/GamePointers.h"
#include "unknown/Perlin.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

// A space warp definition (record of the space warp WAD, Pfx_FindSpaceWarp 0x0012CEAD).
struct PfxWarpDef {
    u8 m_00[0x24];
    u32 flags;                    // 0x24: shape 1 box / 2 sphere / 4 cylinder; 0x20 (spheres) kill
                                  //       particles that crossed the centre on all three axes;
                                  //       0x80 acts on particles; 0x0100 / 0x2000 make a physics
                                  //       phantom (bodies); 0x400 (FightAI's cloth asks for it)
    f32 strength;                 // 0x28
    f32 strengthSpread;           // 0x2C: random extra strength (0..spread)
    f32 farRange;                 // 0x30: full strength within (box: along -z, in units of 1/100)
    f32 nearRange;                // 0x34: no effect beyond (sphere phantom radius)
    f32 life;                     // 0x38: frames
    f32 m_3C[3];                  // 0x3C: copied to SpaceWarp::m_8C (not used here)
    f32 size[3];                  // 0x48: box: x / y extents and depth; cylinder: y = height
    u8 m_54[0x60 - 0x54];
    Mat4 matrix;                  // 0x60: the warp's matrix when the creator gives none
    f32 noiseSpeed;               // 0xA0: noise time per application
    f32 noiseAmp;                 // 0xA4: noise force (0: none)
    s32 lifeSpread;               // 0xA8: random extra life (0..spread frames)
    u8 m_AC[0xB0 - 0xAC];
    s32 delay;                    // 0xB0: frames before the warp acts
    u8 m_B4[0xC0 - 0xB4];
    u8 particleMode;              // 0xC0: copied to the pushed particles' m_72
};
PON_OFFSET(PfxWarpDef, flags, 0x24);
PON_OFFSET(PfxWarpDef, size, 0x48);
PON_OFFSET(PfxWarpDef, matrix, 0x60);
PON_OFFSET(PfxWarpDef, lifeSpread, 0xA8);
PON_OFFSET(PfxWarpDef, delay, 0xB0);
PON_OFFSET(PfxWarpDef, particleMode, 0xC0);

// A running space warp ("newwarp", 0xB4 bytes), chained from SpaceWarpEffect::m_warps.
struct SpaceWarp {
    SpaceWarp** owner;            // 0x00: the creator's handle (cleared when the warp goes)
    Vec3 pos;                     // 0x04
    Mat4* matrix;                 // 0x10: &ownMatrix or the definition's matrix
    Mat4 ownMatrix;               // 0x14
    u8 m_54[0x58 - 0x54];
    f32 life;                     // 0x58: frames left (flag 0x40: renewed when it runs out)
    f32 strength;                 // 0x5C
    f32 age;                      // 0x60: frames
    PfxWarpDef* def;              // 0x64
    u32* state;                   // 0x68: the creator's state word: bit 2 set or bit 0 clear
                                  //       disables the warp for the frame (flag 0x1000)
    SpaceWarp* next;              // 0x6C
    f32 noiseFreq[3];             // 0x70: -1..1
    f32 noisePhase;               // 0x7C: advanced by a random 0..1 every active frame
    f32 noiseTime;                // 0x80: the noise argument (* noiseFreq)
    f32 noiseSpeed;               // 0x84: added to noiseTime per application
    f32 noiseAmp;                 // 0x88
    f32 m_8C[3];                  // 0x8C: the definition's m_3C
    f32 farRange;                 // 0x98: full strength within
    f32 nearRange;                // 0x9C: no effect beyond
    f32 size[3];                  // 0xA0
    u32 flags;                    // 0xAC: the definition's flags; 0x40 persistent (life renewed,
                                  //       0x800 / 0x1000 then pause it); 0x1000 set per frame from
                                  //       `state`; 0x800 / 0x1000 disable Apply / GetForce
    void* phantom;                // 0xB0: the physics phantom (flags 0x2100)

    SpaceWarp() {
        next = NULL;
        phantom = NULL;
    }
    ~SpaceWarp();                                                       // 0x001357A8
    void Stop();                                                        // 0x001357D5
    void SetPos(const Vec3* p);                                         // 0x001357F5
    void SetMatrix(const Mat4* m, s32 unused);                          // 0x0013582F
    void SetParams(f32 strengthScale, f32 farRange, f32 nearRange);     // 0x0013585B
    // Eases `vel` towards the warp's push at `pos` (1% per frame of SpaceWarpEffect::m_dt)
    // and adds noise; 0 when the warp does not act there.
    s32 Apply(const Vec3* pos, f32 unused, f32 scale, Vec3* vel, s32 unused2, u32 mask, s32 noise);  // 0x00135C51
    // The warp's force at `pos` (* 100) for the physics phantom; 0 when it does not act there.
    s32 GetForce(const Vec3* pos, Vec3* out, s32 noise);                // 0x001365C2
};
PON_SIZE(SpaceWarp, 0xB4);
PON_OFFSET(SpaceWarp, ownMatrix, 0x14);
PON_OFFSET(SpaceWarp, life, 0x58);
PON_OFFSET(SpaceWarp, next, 0x6C);
PON_OFFSET(SpaceWarp, noiseAmp, 0x88);
PON_OFFSET(SpaceWarp, farRange, 0x98);
PON_OFFSET(SpaceWarp, flags, 0xAC);

// The space warp engine (one instance, 0x14 bytes, "SpaceWarps", made by SoGlo\particleMain.cpp).
class SpaceWarpEffect : public ParticleEngine {
public:
    SpaceWarpEffect();                                                  // 0x00136DA1
    // Ages the warps, moves their phantoms and pushes the particles of every visible emitter
    // near a warp with flag 0x80; removes expired warps. Returns 0.
    virtual s32 vf00(s32 a1, u8 visible, f32 dt);                       // 0x00136DB2
    virtual void vf01();                                                // 0x00023ECD (empty)
    virtual s32 vf02();                                                 // 0x000187A3 (return 0)
    virtual s32 vf03();                                                 // 0x000187A3
    virtual void vf04(s32 a);                                           // 0x0016F10B (empty, ret 4)

    void SetWarps(SpaceWarp* first);                                    // 0x001357CB
    // The warp list head: folded by the linker with sfFileDataBlock::Tell (0x00117B81, `return
    // m_0C`; config/symbols.d/SpaceWarps.tsv).
    SpaceWarp* GetWarps();
    SpaceWarp* Create(PfxWarpDef* def, const Vec3* pos, const Mat4* matrix, u32* state);   // 0x001358E3
    // Apply of every warp; the results or'ed (FightAI's cloth wind, 0x00057F17).
    s32 Apply(const Vec3* pos, f32 unused, f32 scale, Vec3* vel, s32 unused2, u32 mask, s32 noise);  // 0x00136580

    u8 m_04[0x08 - 0x04];         // 0x04: not set
    f32 m_dt;                     // 0x08: the frame time of the last update
    SpaceWarp* m_warps;           // 0x0C
    s32 m_numActive;              // 0x10: warps that acted in the last update
};
PON_SIZE(SpaceWarpEffect, 0x14);
PON_OFFSET(SpaceWarpEffect, m_warps, 0x0C);

// Globals of SoGlo\particleMain.cpp.
extern ParticleEngine* g_pfxEngine_0030F888;           // the ParticleEffect
extern SpaceWarpEffect* g_pfxSpaceWarpEngine_0030F88C; // the SpaceWarpEffect
extern SpaceWarpEffect* g_spaceWarps_0030F890;         // the SpaceWarpEffect
extern Perlin* g_pfxPerlin_0030F898;                   // "Perlin", Init(100)
