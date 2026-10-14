// particleMain.h - Z:\M3\Code\SoGlo\particleMain.cpp (0x00137CFD-0x001383B2): the SoGlo particle
// engine's C API: start-up, the per-frame update of the particle and space warp engines,
// starting effects and space warps for game code (platform callbacks), removing them, and the
// purge. Names follow the engine's own messages ("particleEngineRemoveEffects",
// "particleEngineRemoveSpaceWarps", "PURGE: Particle Engine", "INIT: Particle Engine");
// the others are descriptive.
#pragma once
#include <pon/pon.h>

#include "SoGlo/ParticleEngine/ParticleEffect.h"
#include "SoGlo/ParticleEngine/SpaceWarps.h"

// The free particle list of the engine's ParticleEffect (used by ParticleEffect.cpp).
PfxParticle* Pfx_FreeParticles_00137CFD();                       // 0x00137CFD
void Pfx_SetFreeParticles_00137D06(PfxParticle* p);               // 0x00137D06

void particleEngineInit();                                        // 0x00137D14
// Per frame (SG's "sgUpdateParticles()"): resets the counters, updates both engines when
// `update` (timing them with the platform frame timer) and draws the particles when `render`.
void particleEngineUpdate(s32 update, s32 render, f32 dt);        // 0x00137E31
// Platform callbacks (0x002EF3E4 / 0x002EF3E0): a space warp / particle effect by WAD id,
// unless *handle already holds one; the handle is stored in the new object.
SpaceWarp* particleEngineCreateSpaceWarp(s32 id, const Vec3* pos, const Mat4* matrix, u32* state,
                                         SpaceWarp** handle);    // 0x00138005
PfxEmitter* particleEngineCreateEffect(s32 id, const f32* pos, const f32* dir, PfxEmitter* parent,
                                       const f32* matrix, u32 flags, s32 sector,
                                       PfxEmitter** handle);     // 0x00138049
// Stops the emitters that follow `actor` (PfxEmitter +0x180).
void particleEngineStopActorEffects(void* actor);                 // 0x00138114
void particleEngineRemoveEffects();                               // 0x00138149
void particleEngineRemoveParticles();                             // 0x0013824D
void particleEngineRemoveSpaceWarps();                            // 0x001382BE
// Removes everything; frees the WADs unless the resource manager is busy, and with
// `freeAll` also the particle pool.
void particleEnginePurge(s32 freeAll);                            // 0x0013830C
