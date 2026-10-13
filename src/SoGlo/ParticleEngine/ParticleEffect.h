// ParticleEffect.h - the SoGlo particle engine's effect TU (0x0012D460-0x00135783):
// ParticleEffect (RTTI, vftable 0x002A7790, base ParticleEngine), its emitters,
// the 2000-particle pool ("particlePnt2k") and the emitter math.
//
// File name: hypothesis (no __FILE__ string). Directory SoGlo\ParticleEngine
// after SpaceWarps.cpp (Z:\M3\Code\SoGlo\ParticleEngine\SpaceWarps.cpp), whose
// code follows at 0x00135784. Class names come from RTTI; all other names are
// descriptive. Layouts are observed from the code; fields are added as they
// are found.
#pragma once
#include <pon/pon.h>

// ---- shared types ----------------------------------------------------------------------
// Keyframed values (part 1, 0x0012DE22-0x0012FAF6). A key list is a count and
// that many (value, time) keys; a value is interpolated from the current key to
// the next with a rate (value per frame) computed when the time of a key is
// reached. Times are frames: for particles the particle's age (+0x60, scaled
// by 0x0012DDC4), for emitters the emitter's time (+0x144) less the def's
// key delay (+0x132).
struct PfxKey {
    f32 value;                    // 0x00
    s32 time;                     // 0x04
};
struct PfxKeyList {
    s32 count;                    // 0x00
    PfxKey keys[1];               // 0x04
};
struct PfxKeyRange {              // only +0x12 / +0x14 are read
    u8 m_00[0x12];
    s16 first;                    // 0x12
    s16 last;                     // 0x14
};
// The emitter's key tables (PfxEmitter::keyTable) with the emitter's own key
// state at the start.
struct PfxKeyTable {
    u8 posKey[3];                 // 0x00: current keys of posKeys (0x0012F8FC)
    u8 driftKey[3];               // 0x03: current keys of driftKeys (0x0012FAF6)
    u8 m_06[2];
    f32 posRate[3];               // 0x08
    f32 driftRate[3];             // 0x14
    s32 numRanges;                // 0x20: searched for the emitter's time, result unused
    PfxKeyRange* ranges;          // 0x24
    PfxKeyList* colourKeys[4];    // 0x28: r, g, b, a (0..255)
    PfxKeyList* velKeys[3];       // 0x38: particle velocity (emitter space)
    PfxKeyList* velSpreadKeys[3]; // 0x44: random velocity ranges
    PfxKeyList* posKeys[3];       // 0x50: emitter movement
    PfxKeyList* driftKeys[3];     // 0x5C: emitter drift (+0x1B0)
    PfxKeyList* spinKeys[3];      // 0x68: particle spin speeds (+0x9E, +0xA2, +0x76)
    PfxKeyList* spinSpreadKeys[3];// 0x74: random spin speed ranges
    PfxKeyList* sizeKeys[2];      // 0x80: particle size x / y (+0x44 / +0x50)
    PfxKeyList* size2Keys[2];     // 0x88: second size keys (rates +0x4C / +0x58)
    PfxKeyList* emitKeys;         // 0x90: emission rate (+0x15C / +0x150)
};
PON_OFFSET(PfxKeyTable, numRanges, 0x20);
PON_OFFSET(PfxKeyTable, colourKeys, 0x28);
PON_OFFSET(PfxKeyTable, posKeys, 0x50);
PON_OFFSET(PfxKeyTable, emitKeys, 0x90);
// A particle's key state (PfxParticle::m_DC, allocated per particle).
struct PfxKeyState {
    u8 velKey[3];                 // 0x00
    u8 sizeKey[2];                // 0x03
    u8 colourKey[4];              // 0x05
    u8 spinKey[3];                // 0x09
    u8 spinSpreadKey[3];          // 0x0C
    u8 velSpreadKey[3];           // 0x0F
    u8 size2Key[2];               // 0x12
    f32 velRate[3];               // 0x14
    f32 velSpreadRate[3];         // 0x20
    f32 spinRate[3];              // 0x2C
    f32 spinSpreadRate[3];        // 0x38
};
PON_OFFSET(PfxKeyState, velRate, 0x14);
PON_OFFSET(PfxKeyState, spinSpreadRate, 0x38);

// One particle (0xE0 bytes; pool of 2000 allocated as "particlePnt2k",
// 0x6D600 bytes, by 0x0012D574). Free particles and the particles of an
// emitter are chained through `next`.
struct PfxParticle {
    struct PfxEmitter* owner;     // 0x00: the emitter (NULL: free)
    f32 pos[3];                   // 0x04
    f32 vel[3];                   // 0x10
    f32 colour[4];                // 0x1C: r, g, b, a (0..1, Colour_Clamp)
    f32 colourRate[4];            // 0x2C
    f32 fadeRate0;                // 0x3C: |alpha change| / def->m_156 frames (0x00130663)
    f32 fadeRate1;                // 0x40: |alpha change| / def->m_15C frames
    f32 m_44;                     // 0x44: scaled by 0x00130474 (with m_50); size x (keys 0x0012F48F)
    f32 sizeXRate;                // 0x48 (0x0012F48F)
    f32 sizeX2Rate;               // 0x4C (0x0012F67B)
    f32 m_50;                     // 0x50: size y
    f32 sizeYRate;                // 0x54
    f32 sizeY2Rate;               // 0x58
    s16 sizeStart;                // 0x5C: frame the size starts to change (def->m_15A, random)
    s16 sizeFadeIn;               // 0x5E: frames of the size fade-in (def->m_154, random)
    f32 age;                      // 0x60: frames
    f32 life;                     // 0x64: frames left (hypothesis; frame rate (n - 1) / (life + age))
    f32 frame;                    // 0x68: texture frame
    s16 frameStart;               // 0x6C
    s16 m_6E;                     // 0x6E: def->m_122: child emitters it may still spawn
    u8 flags70;                   // 0x70: 0x02 = positioned by its emitter (0x0012FF28)
    u8 m_71;                      // 0x71: def->m_D4 (random +-m_D5)
    u8 m_72;                      // 0x72: def->m_35
    u8 m_73;                      // 0x73: set = not moved with the emitter
    s16 spin;                     // 0x74: angle (1024 per turn)
    s16 spinSpeed;                // 0x76
    f32 spinSin;                  // 0x78: of the angle before the last step (0x00067607)
    f32 spinCos;                  // 0x7C
    f32 frameTimer;               // 0x80: random frame selection (0x0012DB9A)
    PfxParticle* next;            // 0x84
    f32 m_88;                     // 0x88: 1.0 at the start; child emission timer (0x001333F7)
    u8 m_8C[0x90 - 0x8C];
    f32 startPos[3];              // 0x90: position at the start, then before the last move (the
                                  //        level collision sweeps from it)
    s16 tilt0;                    // 0x9C: angles (1024 per turn) and speeds of two more rotations
    s16 tilt0Speed;               // 0x9E
    s16 tilt1;                    // 0xA0
    s16 tilt1Speed;               // 0xA2
    f32 tiltSin[2];               // 0xA4
    f32 tiltCos[2];               // 0xAC
    f32 wobble[3];                // 0xB4: the wobble offset added last frame
    u16 wobblePhase0;             // 0xC0
    s16 wobbleSpeed0;             // 0xC2
    s16 wobbleAmp0;               // 0xC4
    u16 wobblePhase1;             // 0xC6
    s16 wobbleSpeed1;             // 0xC8
    s16 wobbleAmp1;               // 0xCA
    u16 wobblePhase2;             // 0xCC
    s16 wobbleSpeed2;             // 0xCE
    s16 wobbleAmp2;               // 0xD0
    s16 m_D2;                     // 0x0D2: -1 at the start; counts updates between level collisions
    f32 m_D4;                     // 0xD4: def->m_B8 + random up to def->m_BC (plane emitters): the
                                  //        bounce (velocity kept; below 1e-5 the particle rests)
    f32 timeScale;                // 0xD8: key times are scaled by it (0x0012DDC4)
    void* m_DC;                   // 0xDC: freed with the platform free callback on reset (0x0013054B);
                                  //       the particle's PfxKeyState (part 1)
};
PON_SIZE(PfxParticle, 0xE0);
PON_OFFSET(PfxParticle, pos, 0x04);
PON_OFFSET(PfxParticle, flags70, 0x70);
PON_OFFSET(PfxParticle, next, 0x84);
PON_OFFSET(PfxParticle, m_DC, 0xDC);
PON_OFFSET(PfxParticle, fadeRate1, 0x40);
PON_OFFSET(PfxParticle, sizeFadeIn, 0x5E);
PON_OFFSET(PfxParticle, m_72, 0x72);
PON_OFFSET(PfxParticle, startPos, 0x90);
PON_OFFSET(PfxParticle, m_D4, 0xD4);

// The definition an emitter was made from (PfxEmitter::def; fields as used).
struct PfxEmitterDef {
    u8 m_000[4];
    u32 flags04;                  // 0x04: the emitter's flags124 (with creation flags 0xC00000)
    u32 flags08;                  // 0x08: the emitter's flags128 (with creation flags 0x18000000)
    // +0x0C / +0x10 are the emitter's flags12C / flags130 as words (Flags0C / Flags10).
    u8 flags0C;                   // 0x0C: 2 = no positional sound (0x00132327 uses 0x0010F070)
    u8 flags0D;                   // 0x0D: 1 = random first wobble phase 0 (0x00130663)
    u8 m_00E[0x11 - 0x0E];
    u8 flags11;                   // 0x11: 0x04 / 0x80 grey colour / end colour spread (one random
                                  //       value for r, g and b); 0x10 / 0x20 random wobble phases 1 / 2
    u8 flags12;                // 0x12: 2 = transform positions with the matrix's rows (transposed);
                                  //       0x80 = stop the sound with 0x000CABF9 too
    u8 m_013[0x35 - 0x13];
    u8 m_35;                      // 0x35: copied to PfxParticle::m_72
    u8 m_036[0x38 - 0x36];
    f32 colour2Spread[4];         // 0x38: random ranges of the second (end) colour (r, g, b, a)
    f32 viewRange;                // 0x48: * 100: hidden beyond (negative: within) this distance
    f32 lightOffset[3];           // 0x4C: position of the emitter's light (flags10 0x80000)
    f32 lightColour[3];           // 0x58: 0..1
    s8 lightRange;                // 0x64
    u8 m_065[0x6C - 0x65];
    u16 soundId;                  // 0x6C
    s16 soundKind;                // 0x6E
    u8 m_070[0x84 - 0x70];
    s16 spinSpeedInit[3];         // 0x84: the emitter's spinSpeedInit
    s16 spinSpeedSpread[3];       // 0x8A: random ranges of tilt0Speed, tilt1Speed, spinSpeed
    s16 spinLimit[3];             // 0x90: the emitter's spinLimit
    s16 collideEvery;             // 0x96: level collision test every n-th update (0x00133CCC)
    s16 wobbleAmp[3];             // 0x98: wobble amplitudes 0-2 (with random ranges at 0x9E)
    s16 wobbleAmpSpread[3];       // 0x9E
    s16 wobbleSpeed[3];           // 0xA4: wobble speeds 0-2 (with random ranges at 0xAA)
    s16 wobbleSpeedSpread[3];     // 0xAA
    u8 m_0B0[0xB8 - 0xB0];
    f32 m_B8;                     // 0xB8: PfxParticle::m_D4 (plane emitters), plus a random part
    f32 m_BC;                     //       of up to m_BC
    f32 bounceLoss;               // 0xC0: part of the bounce lost per hit (0x00133533)
    u32 emitCount;                // 0xC4: the emitter's emitCount (bits copied)
    s16 life;                     // 0xC8: frames (negative: 0x7FFF)
    s16 lifeSpread;               // 0xCA: random extra frames
    u16 m_0CC;                    // 0xCC: the emitter's m_13C
    u8 m_0CE[0xD0 - 0xCE];
    u8 m_D0;                      // 0xD0: emitters of this definition (counted by vf00 each frame)
    u8 m_0D1[0xD4 - 0xD1];
    u8 m_D4;                      // 0xD4: PfxParticle::m_71, randomised by +-m_D5 when smaller
    u8 m_D5;                      // 0xD5
    s16 lodDistance;              // 0xD6: * 100: distance per emission divisor step (above 0x140: none)
    u8 m_0D8[0x118 - 0xD8];
    f32 childRate;                // 0x118: child emitters per particle and update (0x001333F7)
    s16 maxChildren;              // 0x11C: child emitters of the emitter
    s16 m_11E;                    // 0x11E: end of the child emission window (frames of particle age)
    s16 m_120;                    // 0x120: start of the child emission window
    u16 m_122;                    // 0x122: copied to PfxParticle::m_6E (child emitters it may spawn)
    s16 m_124;                    // 0x124: life scaling (0x00130663)
    s16 m_126;                    // 0x126: emission rate set-up (0x00130663)
    PfxEmitterDef* child;         // 0x128: definition of the child emitters (linked on lookup)
    u16 m_12C;                    // 0x12C: 0 = randomise the start velocity (cone, speed)
    u8 m_12E[0x132 - 0x12E];
    s16 keyDelay;                // 0x132: frames before the emitter's own keys start (0x0012F83F)
    f32 coneRoll;                 // 0x134: degrees; random roll about the start direction (0x00130663)
    f32 coneAngle;                // 0x138: degrees; random deviation of the start direction
    f32 speedSpread;              // 0x13C: random start speed factor 1 +- speedSpread / 2
    u8 m_140[0x144 - 0x140];
    f32 m_144;                    // 0x144: scale of PfxEmitter::m_154 (0x00130474)
    f32 sizeXSpread;              // 0x148: random range of the start size x
    f32 m_14C;                    // 0x14C: scale of PfxEmitter::m_158
    f32 sizeYSpread;              // 0x150: random range of the start size y (x's when equal)
    s16 m_154;                    // 0x154: size fade-in frames (0x00130663; with m_158 as range)
    s16 m_156;                    // 0x156: alpha fade frames (PfxParticle::fadeRate0)
    s16 m_158;                    // 0x158
    s16 m_15A;                    // 0x15A: size change start frame (with m_15E as range)
    s16 m_15C;                    // 0x15C: alpha fade frames (PfxParticle::fadeRate1)
    s16 m_15E;                    // 0x15E
    f32 radius;                   // 0x160: * 100: radius of the visibility test
    s16 m_164;                    // 0x164: base of the emitter's m_140 (negative: 0x7FFF)
    s16 m_166;                    // 0x166: random part of the emitter's m_140
    f32 colour[4];                // 0x168: the emitter's colour
    f32 colour2[4];               // 0x178: the emitter's colour2
    f32 offset188[3];             // 0x188: added to the position (x, y) / subtracted (z) with flag 0x40000000
    f32 dir[3];                   // 0x194: the emitter's direction without one
    f32 drag[3];                  // 0x1A0: * 0.2725 = the emitter's drag (flags128 0x04)
    f32 drift[3];                 // 0x1AC: the emitter's drift
    f32 velSpread[3];             // 0x1B8: random start velocity ranges (flags128 modes)
    f32 colourSpread[4];          // 0x1C4: random ranges of the start colour (r, g, b, a)
    s16 rate;                     // 0x1D4: update speed in percent (100: dt as given)
    u8 m_1D6[0x1DC - 0x1D6];
    s16 frameRangeEnd;            // 0x1DC: random first frames are taken from end - start - 1 (0x0012DB9A)
    u8 m_1DE[0x1E0 - 0x1DE];
    s16 frameRangeStart;          // 0x1E0
    s16 frameMode;                // 0x1E2: > 1: always frame 0 (ParticleEngine.h's PfxDef)
    f32 frameRate;                // 0x1E4: texture frames per frame
    u8 frames[0x80];              // 0x1E8: texture indices
    s32 noKeys;                   // 0x268: no key data follows
    u8 m_26C[0x270 - 0x26C];
    u8 keyData[4];                // 0x270: the key range (0x18 bytes), then 27 key lists

    u32 Flags0C() const { return *(const u32*)((const u8*)this + 0x0C); }
    u32 Flags10() const { return *(const u32*)((const u8*)this + 0x10); }
};
PON_OFFSET(PfxEmitterDef, keyDelay, 0x132);
PON_OFFSET(PfxEmitterDef, frameRate, 0x1E4);
PON_OFFSET(PfxEmitterDef, soundKind, 0x6E);
PON_OFFSET(PfxEmitterDef, m_144, 0x144);
PON_OFFSET(PfxEmitterDef, offset188, 0x188);
PON_OFFSET(PfxEmitterDef, lightRange, 0x64);
PON_OFFSET(PfxEmitterDef, collideEvery, 0x96);
PON_OFFSET(PfxEmitterDef, emitCount, 0xC4);
PON_OFFSET(PfxEmitterDef, child, 0x128);
PON_OFFSET(PfxEmitterDef, m_164, 0x164);
PON_OFFSET(PfxEmitterDef, drift, 0x1AC);
PON_OFFSET(PfxEmitterDef, frames, 0x1E8);
PON_OFFSET(PfxEmitterDef, keyData, 0x270);
PON_OFFSET(PfxEmitterDef, colour2Spread, 0x38);
PON_OFFSET(PfxEmitterDef, spinSpeedSpread, 0x8A);
PON_OFFSET(PfxEmitterDef, wobbleSpeedSpread, 0xAA);
PON_OFFSET(PfxEmitterDef, m_BC, 0xBC);
PON_OFFSET(PfxEmitterDef, life, 0xC8);
PON_OFFSET(PfxEmitterDef, m_D5, 0xD5);
PON_OFFSET(PfxEmitterDef, m_126, 0x126);
PON_OFFSET(PfxEmitterDef, m_12C, 0x12C);
PON_OFFSET(PfxEmitterDef, coneRoll, 0x134);
PON_OFFSET(PfxEmitterDef, m_15E, 0x15E);
PON_OFFSET(PfxEmitterDef, velSpread, 0x1B8);
PON_OFFSET(PfxEmitterDef, colourSpread, 0x1C4);

// An emitter of an effect (chained through `next` from ParticleEffect::m_emitters).
struct PfxEmitter {
    f32 pos[3];                   // 0x000
    f32 dir[3];                   // 0x00C: start velocity of its particles
    f32 drag[3];                  // 0x018: velocity lost per frame (flags128 0x04)
    f32 colour[4];                // 0x024: SetColour (0x0013051E)
    f32 colour2[4];               // 0x034: second (end) colour of its particles
    s16 spinLimit[3];             // 0x044: limits of tilt0 / tilt1 / spin in degrees (0x0012D994; *1024/360)
    s16 spinSpeedInit[3];         // 0x04A: start tilt0Speed / tilt1Speed / spinSpeed of its particles
    f32 matrix[16];               // 0x050: own matrix (used with flags128 0x08000000)
    f32* matrixPtr;               // 0x090: else the matrix it follows (NULL: none)
    f32 prevMatrix[16];           // 0x094: the matrix before the last SetMatrix (0x001303F6)
    f32 rotMatrix[16];            // 0x0D4: a quarter turn about z (flags124 0x08 with flags130 0x40200)
    PfxEmitterDef* def;           // 0x114
    u16 firstFrame;               // 0x118: first texture frame (random frames, 0x0012DB9A)
    u8 m_11A;                     // 0x11A: tested before moving particles (active, hypothesis)
    u8 m_11B;
    u8 emitKey;                   // 0x11C: current key of keyTable->emitKeys
    u8 m_11D;
    u16 numFrames;                // 0x11E: texture frames
    u16 index;                    // 0x120: position among the visible emitters (vf00)
    u8 m_122;                     // 0x122: set by ParticleEffect::vf01, tested by vf04
    u8 m_123;
    u32 flags124;                 // 0x124: 0x08 attach mode; 0x300000 (byte +0x126 0x30) planes;
                                  //        0x400000 / 0x800000 (byte +0x126 0x40 / 0x80)
    u32 flags128;                 // 0x128: 0x01000000 plane 0 set; 0x02000000 plane 1 set;
                                  //        0x08000000 own matrix (+0x50)
    u32 flags12C;                 // 0x12C: 0x01; 0x08 no matrix transform; 0x10 / 0x80 skip;
                                  //        0x40000000 add the def's offset
    u32 flags130;                 // 0x130: 0x08000000 (byte +0x133 0x08)
    u32 seed[2];                  // 0x134: random state of the emitter (0x0012FD6D)
    u16 m_13C;                    // 0x13C
    s16 numChildren;              // 0x13E: child emitters spawned (0x001333F7)
    f32 m_140;                    // 0x140: reset to -1
    f32 time;                     // 0x144: frames since the start (key times)
    f32 timeStep;                 // 0x148: frames per update (dt of the emitter keys); key times of
                                  //        particles are stretched by it (0x0012DDC4)
    f32 m_14C;                    // 0x14C
    f32 emitRate;                 // 0x150: per frame, of `emitCount` (keys 0x0012F83F)
    f32 m_154;                    // 0x154: def->m_144 * scale (0x00130474)
    f32 m_158;                    // 0x158: def->m_14C * scale
    f32 emitCount;                // 0x15C: emission value (keyed)
    PfxEmitter* parent;           // 0x160: the emitter that spawned it
    s32 m_164;                    // 0x164: sector / team object (+4 its id) passed to lights and
                                  //        the level collision
    PfxEmitter** owner;           // 0x168: cleared (and *owner when it points here) on reset
    PfxParticle* particles;       // 0x16C
    PfxEmitter* next;             // 0x170
    s32 m_174;                    // 0x174: 1 at creation; particles collide only while < 3
    u8* attached;                 // 0x178: object whose position (+8) follows the emitter (the
                                  //        light 0x000A5B28 made for flags10 0x80000)
    s32 sound;                    // 0x17C: sound handle (-1: none)
    u8* actor;                    // 0x180: actor the emitter follows (thiscall 0x000AF14C gives its
                                  //        bone matrix; +0x40 matrix, +0x94 -1 = gone, +0xCC pos,
                                  //        +0x1A0 sector)
    f32 plane0[4];                // 0x184: normal, d
    f32 plane1[4];                // 0x194: normal, d
    PfxParticle* spawnedBy;       // 0x1A4: the particle it was spawned from (flags130 0x1000000)
    u16 flags1A8;               // 0x1A8: 0x200 (byte +0x1A9 2) keep the own matrix
    s16 boneIndex;                // 0x1AA: bone of `actor` (-1: none)
    s32 m_1AC;                    // 0x1AC
    f32 drift[3];                 // 0x1B0: keyed by driftKeys (0x0012FAF6)
    f32 offset[3];                // 0x1BC: added to the position
    PfxKeyTable* keyTable;        // 0x1C8: key tables and the emitter's key state

    // part 1 (thiscall methods)
    PfxParticle* RemoveParticle(PfxParticle** prev, PfxParticle* p);   // 0x0012D460: returns the next one
    void Render();                                         // 0x0012D503: draws each particle (0x00166716 / 0x001671C5 / 0x00166B30)
    PfxParticle* NewParticle(void* unused);                // 0x0012D5E1: NULL when the pool is used up

    // part 2 (thiscall methods; names descriptive, SX2Game.h's SX2Effect names in brackets)
    void SetPlanes(const f32* normal0, const f32* point0, const f32* normal1, const f32* point1);  // 0x0012FDB2
    void SetPosOffset(const f32* pos);                     // 0x0012FE9E
    void SetPosAttached(const f32* pos, s32 force);        // 0x0012FF28 [SetPos_0012FF28]
    void SetPos(const f32* pos, s32 mode);                 // 0x00130131 [SetPos_00130131]
    void SetMatrix(const f32* m, u32 flags);               // 0x001303F6 [SetMatrix_001303F6]
    void SetScale(f32 x, f32 y, s32 multiply);             // 0x00130474 [SetScale_00130474]
    void SetSector(s32 sector);                            // 0x00130511 [SetSector_00130511]
    void SetColour(const f32* colour, s32 rgbOnly);        // 0x0013051E [SetColour_0013051E]
    void Stop(s32 force);                                  // 0x0013054B [Stop_0013054B]
    void InitParticle(PfxParticle* p, s32 addVelocity);    // 0x00130663: a new particle of this emitter

    // part 3 (thiscall): spawns the definition's child emitters from a
    // particle (the second argument is not used).
    void SpawnChildren(PfxParticle* p, f32 dt);            // 0x001333F7
};
PON_OFFSET(PfxEmitter, matrixPtr, 0x90);
PON_OFFSET(PfxEmitter, def, 0x114);
PON_OFFSET(PfxEmitter, flags124, 0x124);
PON_OFFSET(PfxEmitter, seed, 0x134);
PON_OFFSET(PfxEmitter, m_164, 0x164);
PON_OFFSET(PfxEmitter, attached, 0x178);
PON_OFFSET(PfxEmitter, plane0, 0x184);
PON_OFFSET(PfxEmitter, boneIndex, 0x1AA);
PON_OFFSET(PfxEmitter, offset, 0x1BC);
PON_OFFSET(PfxEmitter, spinLimit, 0x44);
PON_OFFSET(PfxEmitter, numFrames, 0x11E);
PON_OFFSET(PfxEmitter, time, 0x144);
PON_OFFSET(PfxEmitter, emitCount, 0x15C);
PON_OFFSET(PfxEmitter, keyTable, 0x1C8);
PON_OFFSET(PfxEmitter, colour2, 0x34);
PON_OFFSET(PfxEmitter, spinSpeedInit, 0x4A);
PON_OFFSET(PfxEmitter, particles, 0x16C);
PON_OFFSET(PfxEmitter, next, 0x170);
PON_OFFSET(PfxEmitter, rotMatrix, 0xD4);
PON_OFFSET(PfxEmitter, numChildren, 0x13E);
PON_OFFSET(PfxEmitter, parent, 0x160);
PON_OFFSET(PfxEmitter, spawnedBy, 0x1A4);
PON_SIZE(PfxEmitter, 0x1CC);

// The engine's global state (pointer at 0x0030F894; also used by
// SoGlo\particleMain.cpp and SpaceWarps.cpp).
struct PfxGlobals {
    u8 m_00[0x54];
    PfxParticle* freeParticles;   // 0x54
    PfxParticle* pool;            // 0x58: "particlePnt2k"
};
PON_OFFSET(PfxGlobals, freeParticles, 0x54);
PON_OFFSET(PfxGlobals, pool, 0x58);

// ---- classes ---------------------------------------------------------------------------
// The engine's effect interface (RTTI ParticleEngine: abstract, no vftable of
// its own in the binary). Slots as in ParticleEffect's vftable.
class ParticleEngine {
public:
    // Updates the effect (dt in frames; the first argument is not used by
    // either implementation, `visible` is kept per emitter); returns 0.
    virtual s32 vf00(s32 a1, u8 visible, f32 dt) = 0;   // ParticleEffect: 0x0013489A; SpaceWarpEffect: 0x00136DB2
    virtual void vf01() = 0;      // ParticleEffect: 0x0012FD07
    virtual s32 vf02() = 0;       // 0x000187A3 (returns 0) in both
    virtual s32 vf03() = 0;       // 0x000187A3
    virtual void vf04(s32 a) = 0; // ParticleEffect: 0x0012FD39
};

class ParticleEffect : public ParticleEngine {
public:
    ParticleEffect();             // 0x00130617
    virtual s32 vf00(s32 a1, u8 visible, f32 dt);   // 0x0013489A: emitters, particles, trails
    virtual void vf01();
    virtual s32 vf02();
    virtual s32 vf03();
    virtual void vf04(s32 a);

    PfxEmitter* FirstEmitter();                     // 0x001305F3 (SX2Game.cpp's SX2EffectManager::First)

    // part 1: particle and emitter updates (thiscall; `this` is not used, the
    // emitter or its def and the particle are arguments; dt in frames).
    void ToWorld(f32* out, const f32* in, PfxEmitter* e);          // 0x0012D625: by the emitter's matrix
    void ToEmitter(f32* out, const f32* in, PfxEmitter* e);        // 0x0012D6FA: by the transposed prevMatrix
    void Wobble(PfxEmitter* e, PfxParticle* p, f32 dt);            // 0x0012D7EB
    void Spin(PfxEmitter* e, PfxParticle* p, f32 dt);              // 0x0012D994
    void SpinOnly(PfxEmitter* e, PfxParticle* p, f32 dt);          // 0x0012DB1C
    void AnimateFrame(PfxEmitter* e, PfxParticle* p, f32 dt);      // 0x0012DB9A
    void KeyVelocity(PfxEmitterDef* def, PfxParticle* p, f32 dt);  // 0x0012DE22
    void KeyVelocitySpread(PfxEmitterDef* def, PfxParticle* p, f32 dt);   // 0x0012E14E
    void KeySpin(PfxEmitterDef* def, PfxParticle* p, f32 dt);      // 0x0012E8AB
    void KeySpinSpread(PfxEmitterDef* def, PfxParticle* p, f32 dt);       // 0x0012EB9A
    void KeyColour(PfxEmitterDef* def, PfxParticle* p, f32 dt);    // 0x0012F08E
    void KeySize(PfxEmitterDef* def, PfxParticle* p, f32 dt);      // 0x0012F48F
    void KeySize2(PfxEmitterDef* def, PfxParticle* p, f32 dt);     // 0x0012F67B
    void KeyEmitRate(PfxEmitterDef* def, PfxEmitter* e, f32 dt);   // 0x0012F83F
    void KeyPosition(PfxEmitterDef* def, PfxEmitter* e, f32 dt);   // 0x0012F8FC
    void KeyDrift(PfxEmitterDef* def, PfxEmitter* e, f32 dt);      // 0x0012FAF6
    void SetEmitters(PfxEmitter* e);                // 0x001305F7: first = last = e

    // part 3: emitter creation, collisions and the particle / effect updates.
    // Creates an emitter from a definition (thiscall, ret 0x1C): position and
    // direction (NULL: the definition's), the parent emitter, the matrix it
    // follows (or copies, flags128 0x08000000), creation flags (0xC00000 /
    // 0x18000000 / 0xC0000008 are merged into the emitter's flags, 0x40000000
    // adds the definition's offset) and the sector-like value kept at +0x164.
    PfxEmitter* CreateEmitter(PfxEmitterDef* def, const f32* pos, const f32* dir, PfxEmitter* parent,
                              const f32* matrix, u32 flags, s32 sector);   // 0x001326BC
    // Bounce a particle off the emitter's planes / the level; 1 when it came to rest.
    s32 CollidePlanes(PfxEmitter* e, PfxParticle* p, const f32* move, f32 dt);    // 0x00133533
    s32 CollideLevel(PfxEmitter* e, PfxParticle* p, const f32* move, f32 dt);     // 0x0013388C
    void UpdateParticle(PfxEmitter* e, PfxParticle* p, f32 dt);                   // 0x00133CCC
    void UpdateParticle2(PfxEmitter* e, PfxParticle* p, f32 dt);                  // 0x001343FB

    // Fields as the constructor (0x00130617) sets them; the object at
    // 0x0030F894 is the engine's one instance (PfxGlobals is the same view).
    u8 m_04[0x08 - 0x04];         // 0x04: not set by the constructor
    f32 m_08;                     // 0x08: not set by the constructor; emission is quartered above 1,
                                  //       halved above 0.5 (detail level, hypothesis)
    s32 m_0C;                     // 0x0C: 100
    s32 m_10[6];                  // 0x10-0x24: 0; [1] emitter memory (+-0x1CC), [2] emitters updated,
                                  //            [3] emitters active, [4] particles updated (vf00)
    f32 m_28;                     // 0x28: 0.0
    f32 m_2C;                     // 0x2C: 0.0
    s32 m_30[5];                  // 0x30-0x40: 0
    u8 m_44[0x4C - 0x44];         // 0x44, 0x48: not set by the constructor
    PfxEmitter* m_emitters;       // 0x4C
    PfxEmitter* m_lastEmitter;    // 0x50
    PfxParticle* m_freeParticles; // 0x54 (PfxGlobals::freeParticles)
    PfxParticle* m_pool;          // 0x58 (PfxGlobals::pool)
};
PON_SIZE(ParticleEffect, 0x5C);
PON_OFFSET(ParticleEffect, m_emitters, 0x4C);

// ---- part 1 (0x0012D460-0x0012FD06) -------------------------------------------------------
// The engine's random generator: two 16-bit multiply-with-carry generators
// (seeds 0x002D7D44 / 0x002D7D48, multipliers 0x002D7EB0 / 0x002D7EAC).
u32 Pfx_Rand();                                             // 0x0012D4BA
extern u32 g_pfxSeedA_002D7D44;
extern u32 g_pfxSeedB_002D7D48;
// Allocates the 2000-particle pool once and makes it the free list.
void Pfx_AllocParticles();                                  // 0x0012D574
// A key time of a particle scaled by its time scale (+0xD8; odd times also
// stretched by the emitter's time step above 1).
s32 Pfx_ScaleTime(PfxParticle* p, s32 time);                // 0x0012DDC4
// The engine's ParticleEffect (its pool and free particle list at +0x54 / +0x58).
extern ParticleEffect* g_particleEffect_0030F894;

// ---- part 2 (0x0012FD07-0x001326BB) -------------------------------------------------------
// The emitter's random state: 0x0012FD6D makes the generator (0x002D7D44 /
// 0x002D7D48) use the emitter's seeds and keeps the old ones; 0x0012FD9D
// restores them.
void Pfx_UseEmitterSeeds(PfxEmitter* e);                    // 0x0012FD6D
void Pfx_RestoreSeeds();                                    // 0x0012FD9D
// NP3 sound callback of an emitter's sound (event 9: the sound ended).
void Pfx_SoundCallback(s32 event, s32 a2, s32 a3, PfxEmitter* e);   // 0x00130604
void Pfx_StopSound(PfxEmitter* e);                          // 0x001322BD
void Pfx_PlaySound(PfxEmitter* e, const f32* velocity, const f32* pos);   // 0x00132327
void Pfx_UpdateAttachments(PfxEmitter* e);                  // 0x00132423

// ---- part 3 (0x001326BC-0x00135783) -------------------------------------------------------
