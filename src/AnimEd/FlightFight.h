// FlightFight.h - the flying fight against Mega Smith (functions
// 0x000629AD-0x00066A8A): the player and Smith fly around a moving origin
// that the flight camera (CFlightCam) follows, Smith attacks in patterns,
// spawns "lil' smiths" off his branch points, and repel triggers keep the
// player inside the arena.
//
// File: name and directory are hypotheses. No __FILE__ string, class name
// or allocation name lies in the range. It is a translation unit of its own:
// a header helper (0x000629AD, called from 14 places in other files) starts
// it right after AnimEd\FightAI.cpp's "NEWFightAI" creator (0x00062925), and
// AnimEd\LTFFile.cpp starts with LTFFile.h helpers at 0x00066A8B. In link
// order the AnimEd files are sorted by name (Camera, FightAI, LTFFile,
// LipSync, Skeleton: case-sensitive ASCII), so the name lies between
// "FightAI" and "LTFFile"; "FlightFight" follows the "Flight" of CFlightCam,
// "FlightCamera" (RIM) and the level flag "flying" (B13_Mega_Smith).
//
// The state lives in gamepointers+0x444..0x6A0 (cleared by InitLevel; not
// named in GamePointers.h, so this file overlays its own view of it). Actor
// layouts are the parts of SX2Actor / SX2ActorAI (SX3Player.h) this file
// uses, as local types. Names are descriptive.
#pragma once
#include <pon/pon.h>

#include "AnimEd/Camera.h"
#include "unknown/GamePointers.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

struct FlyActor;

// actor+0x16C->+0x5C (SX3Player.h: ActorFaction_0009C2D5): flags at +8.
struct FlyFaction {
    u8 m_00[8];
    u32 flags;                  // 0x08

    // Sets `mask` (no store when every bit is already set). A header helper
    // emitted here (the first function of this file); 14 callers elsewhere.
    void SetFlags(u32 mask);    // 0x000629AD
};

struct FlyBrain {               // actor+0x16C
    u8 m_00[0x5C];
    FlyFaction* faction;        // 0x5C
    u8 m_60[0xB1 - 0x60];
    u8 m_B1;                    // 0xB1: bit 7 set while the tie-up runs (hypothesis)
};
PON_OFFSET(FlyBrain, faction, 0x5C);
PON_OFFSET(FlyBrain, m_B1, 0xB1);

// actor+0x178->+0x6D4.
struct FlyAnimRef {
    u8 m_00[2];
    s16 anim;                   // 0x02: current animation id
};
struct FlyAnim {
    u8 m_00[0x34];
    FlyAnimRef* ref;            // 0x34
    u8 m_38[0x44 - 0x38];
    u32 flags;                  // 0x44: 8 / 0x10 end a tie-up (won / lost, hypothesis)
};
PON_OFFSET(FlyAnim, flags, 0x44);

// actor+0x178->+0x864 ("NEWFightAI", FightAI.cpp).
struct FlyFightAI {
    u8 m_00[0x28];
    s32 maxHealth;              // 0x28: actor+0x3C0 / maxHealth is the health fraction
};

// SX2ActorAI (actor+0x178), the fields used here.
struct FlyActorAI {
    u8 m_000[0x40];
    Mat4 placement;             // 0x040: row 3 (+0x70) is the position
    u8 m_080[0x1FC - 0x80];
    Vec3 m_1FC;                 // 0x1FC: a lil' smith's goal position
    u8 m_208[0x214 - 0x208];
    Vec3 flightPos;             // 0x214: the flight camera follows this point
    u8 m_220[0x260 - 0x220];
    f32 m_260;                  // 0x260
    f32 m_264;                  // 0x264
    f32 m_268;                  // 0x268
    f32 m_26C;                  // 0x26C
    u8 m_270[0x2B4 - 0x270];
    f32 m_2B4;                  // 0x2B4
    f32 m_2B8;                  // 0x2B8
    u8 m_2BC[0x5D4 - 0x2BC];
    u32 flags5D4;               // 0x5D4
    u8 m_5D8[0x5E0 - 0x5D8];
    u32 flags5E0;               // 0x5E0: move requests (mirrors actor+0xA0)
    u8 m_5E4[0x608 - 0x5E4];
    s32 m_608;                  // 0x608
    u8 m_60C[0x680 - 0x60C];
    FlyActorAI* m_680;          // 0x680/0x684: links of an AI chain (tie-ups)
    FlyActorAI* m_684;
    u8 m_688[0x6D4 - 0x688];
    FlyAnim* anim;              // 0x6D4
    u8 m_6D8[0x864 - 0x6D8];
    FlyFightAI* fightAI;        // 0x864

    // The flight update of this AI (FlightFight.cpp).
    void UpdateFlight();        // 0x000668D6
};
PON_OFFSET(FlyActorAI, placement, 0x40);
PON_OFFSET(FlyActorAI, flightPos, 0x214);
PON_OFFSET(FlyActorAI, flags5D4, 0x5D4);
PON_OFFSET(FlyActorAI, m_608, 0x608);
PON_OFFSET(FlyActorAI, anim, 0x6D4);
PON_OFFSET(FlyActorAI, fightAI, 0x864);

struct FlyActorType {           // actor+0x144
    u8 m_00[0x2C];
    s32 type;                   // 0x2C: 0x34 for a lil' smith (the type SX2AddActor gets)
};

// SX2Actor, the fields used here.
struct FlyActor {
    u8 m_000[0x40];
    Vec3 right;                 // 0x040: row 0 of the actor's matrix
    u8 m_04C[0x60 - 0x4C];
    Vec3 dir;                   // 0x060: row 2
    u8 m_06C[0x80 - 0x6C];
    FlyActor* next;             // 0x080: next actor in gamepointers' lists
    u8 m_084[0x88 - 0x84];
    u32 flags88;                // 0x088
    u8 m_08C[0x94 - 0x8C];
    s32 m_094;                  // 0x094
    u8 m_098[0xA0 - 0x98];
    u32 moveFlags;              // 0x0A0: move requests (1 / 2 / 4 / 8 ...)
    u8 m_0A4[0xB8 - 0xA4];
    s32 m_0B8;
    s32 m_0BC;
    u8 m_0C0[0xCC - 0xC0];
    Vec3 pos;                   // 0x0CC
    u8 m_0D8[0x144 - 0xD8];
    FlyActorType* typeInfo;     // 0x144
    u8 m_148[0x14C - 0x148];
    s32 id;                     // 0x14C
    u8 m_150[0x16C - 0x150];
    FlyBrain* brain;            // 0x16C
    u8 m_170[0x178 - 0x170];
    FlyActorAI* ai;             // 0x178
    u8 m_17C[0x3C0 - 0x17C];
    f32 health;                 // 0x3C0
};
PON_OFFSET(FlyActor, next, 0x80);
PON_OFFSET(FlyActor, moveFlags, 0xA0);
PON_OFFSET(FlyActor, pos, 0xCC);
PON_OFFSET(FlyActor, typeInfo, 0x144);
PON_OFFSET(FlyActor, brain, 0x16C);
PON_OFFSET(FlyActor, ai, 0x178);
PON_OFFSET(FlyActor, health, 0x3C0);

// One side of the flight (0x54 bytes): gamepointers+0x51C is the player
// (FlightFight_UpdatePlayer reads the pad), +0x570 Smith.
struct FlightActor {
    FlyActor* actor;            // 0x00
    u32 flags;                  // 0x04
    Vec3 offset;                // 0x08: position relative to the flight origin
    Vec3 speed;                 // 0x14: x sideways, z forwards
    Vec3 startOffset;           // 0x20
    Vec3 lastPos;               // 0x2C: the AI's flightPos at the last update
    u8 m_38[0x40 - 0x38];
    f32 m_40;                   // 0x40: compared with the limit of FlightFight_Move
    s32 m_44;                   // 0x44: updates spent stunned
    s32 state;                  // 0x48: Smith's attack state
    s32 band;                   // 0x4C: Smith's distance band (0 far, 1, 2 near)
    s32 prevState;              // 0x50
};
PON_SIZE(FlightActor, 0x54);

// The flight origin and its orientation (0x4C bytes).
struct FlightView {
    Vec3 pos;
    Mat4 m;
};
PON_SIZE(FlightView, 0x4C);

// A lil' smith spawned off a branch point (0x14 bytes).
struct LilSmith {
    FlyActor* actor;            // 0x00
    Vec3 offset;                // 0x04: from Smith's position
    u8 free;                    // 0x10: flies on its own (no longer follows Smith)
    u8 m_11[3];
};
PON_SIZE(LilSmith, 0x14);

// gamepointers+0x5C4 (0xDC bytes, cleared by each spawn).
struct LilSmithSet {
    void* sounds[3];            // 0x00: level sound objects started / stopped with Smith's state
    u8 soundsOn;                // 0x0C
    u8 m_0D[3];
    s32 count;                  // 0x10
    LilSmith smiths[10];        // 0x14
};
PON_SIZE(LilSmithSet, 0xDC);

// gamepointers as this file sees it.
struct FlightGamePointers {
    u32 flags;                  // 0x000: 0x10 = paused (hypothesis)
    s32 clock;                  // 0x004
    u8 m_008[0x144 - 0x008];
    FlyActor* playerActor;      // 0x144
    u8 m_148[0x14C - 0x148];
    FlyActor* actors;           // 0x14C: linked through FlyActor::next
    u8 m_150[0x444 - 0x150];
    f32 sideInput;              // 0x444
    f32 forwardInput;           // 0x448
    u32 flightFlags;            // 0x44C (GamePointers::rimFlags)
    s32 tieUpTimer;             // 0x450: updates left in a tie-up
    s32 tieUpPresses;           // 0x454: buttons pressed during the tie-up
    f32 attackTimer;            // 0x458
    s32 m_45C;
    s32 attacks[3];             // 0x460: Smith's attack pattern
    s32 attackCount;            // 0x46C
    s32 m_470;                  // 0x470 (GamePointers::rimCounter)
    s32 attackIndex;            // 0x474
    u8 m_478[0x484 - 0x478];
    FlightView view;            // 0x484: the flight origin
    FlightView camView;         // 0x4D0: published by CFlightCam
    FlightActor player;         // 0x51C
    FlightActor smith;          // 0x570
    LilSmithSet lilSmiths;      // 0x5C4
    u8 m_6A0[0x9E4 - 0x6A0];
};
PON_SIZE(FlightGamePointers, 0x9E4);
PON_OFFSET(FlightGamePointers, flightFlags, 0x44C);
PON_OFFSET(FlightGamePointers, view, 0x484);
PON_OFFSET(FlightGamePointers, player, 0x51C);
PON_OFFSET(FlightGamePointers, lilSmiths, 0x5C4);

static inline FlightGamePointers* FlightGP() {
    return (FlightGamePointers*)g_gamePointers;
}
