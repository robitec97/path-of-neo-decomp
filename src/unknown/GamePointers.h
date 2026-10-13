// GamePointers.h - global blocks allocated by the platform setup (0x000A7D58):
// "debugsettings" (0x424 bytes, cleared) and "gamepointers" (0x9E4 bytes).
// Only fields used by reconstructed code are named; names are descriptive.
#pragma once
#include <pon/pon.h>

struct SX3Collide;
struct Vec3;
struct SX2Actor;
class CGameRimExeAI;
class CGameRimExecute;
class CRimExecuteClass;
struct GamePointers13C;

// Three floats (GamePointers.h only forward-declares Vec3).
struct Vec3Raw {
    f32 x, y, z;
};

// Object at gamepointers+0x1BC that sweeps a collider through the level
// (its 0x001032EE forwards to 0x000FFB56 with its +0x10 member).
class SXCollisionWorld {
public:
    void Sweep(SX3Collide* c, Vec3* start, Vec3* end, int a4, int a5);  // 0x001032EE
};
PON_REF(0x001032EE, &SXCollisionWorld::Sweep);

struct DebugSettings {
    u8 m_000[0x0B0];
    s32 m_0B0;                     // 0x0B0: the player's weapons use no ammo while set (Weapon_Fire)
    u8 m_0B4[0x0D8 - 0x0B4];
    // 0x0D8-0x418: set by SX2FirstTimeEngine (SX2Game.cpp) unless noted; meanings unknown.
    s32 m_0D8;                     // 0x0D8: -1
    s32 m_0DC;                     // 0x0DC: 20
    u8 m_0E0[0x124 - 0x0E0];
    s32 m_124;
    s32 m_128;
    s32 m_12C;
    s32 m_130;
    s32 m_134;
    u8 m_138[0x144 - 0x138];
    s32 m_144;                     // 0x144: no frame catch-up steps while set (SX2Game_FrameSteps)
    u8 m_148[0x150 - 0x148];
    s32 m_150;
    s32 m_154;
    s32 m_158;
    s32 m_15C;
    s32 m_160;
    u8 m_164[0x180 - 0x164];
    s32 drawCollision;             // 0x180: SX3Collide_Sweep draws each sweep
    u8 m_184[0x1A8 - 0x184];
    s32 m_1A8;                     // 0x1A8: 1 after InitLevel / firstTimeGame
    s32 m_1AC;                     // 0x1AC: CSX3Player::Update() sets every flag of its unlock table
    u8 m_1B0[0x1B8 - 0x1B0];
    s32 m_1B8;                     // 0x1B8: FightAI.cpp's 0x00056DA5 draws debug lines while set
    u8 m_1BC[0x1C0 - 0x1BC];
    s32 m_1C0;
    u8 m_1C4[0x1D0 - 0x1C4];
    s32 m_1D0;
    s32 m_1D4;
    u8 m_1D8[0x1F0 - 0x1D8];
    s32 m_1F0;                     // 0x1F0: the fight triangle (FightAI.cpp) draws its slots while set
    u8 m_1F4[0x1F8 - 0x1F4];
    s32 m_1F8;
    u8 m_1FC[0x208 - 0x1FC];
    s32 m_208;
    s32 m_20C;
    s32 m_210;
    u8 m_214[0x2A0 - 0x214];
    s32 m_2A0;
    u8 m_2A4[0x2B4 - 0x2A4];
    s32 m_2B4;                     // 0x2B4: FightAI.cpp logs the moves it picks and performs while set
    s32 m_2B8;
    u8 m_2BC[0x2CC - 0x2BC];
    s32 m_2CC;                     // 0x2CC: 4: FightAI.cpp logs actors leaving / entering FightAI
    u8 m_2D0[0x2DC - 0x2D0];
    s32 m_2DC;                     // 0x2DC: CSX3Player plays effects 0x1CCE-0x1CD0 at deflected actors;
                                   //        SX2Game runs the particle system callbacks only while set
    s32 m_2E0;
    s32 m_2E4;
    s32 m_2E8;                     // 0x2E8: CSX3Player::EnableScore() shows/hides HUD item 0x55
    s32 m_2EC;                     // 0x2EC: SX2GameMain runs the RIM scripts only while set
    u8 m_2F0[0x2FC - 0x2F0];
    s32 m_2FC;                     // 0x2FC: pad input relative to the camera matrix (0x00040C5A)
    u8 m_300[0x314 - 0x300];
    s32 m_314;                     // 0x314: compared with 4 when RIM turns NIM mode on (gameRimExeAI.cpp);
                                   //        InitLevel copies the level's type (SX2LevelInfo +0) here
    u8 m_318[0x31C - 0x318];
    s32 m_31C;
    u8 m_320[0x32C - 0x320];
    s32 m_32C;
    f32 m_330;                     // 0x330: 1.3
    u8 m_334[0x348 - 0x334];
    u8 m_348[0x380 - 0x348];       // 0x348: passed to the level loader by firstTimeGame (hypothesis: level name)
    f32 m_380;                     // 0x380: 1.0
    u8 m_384[0x418 - 0x384];
    s32 m_418;                     // 0x418: LoadLevel calls 0x000B1FE4 on the level data while set
    u8 m_41C[0x424 - 0x41C];
};
PON_SIZE(DebugSettings, 0x424);
PON_OFFSET(DebugSettings, m_2E8, 0x2E8);

struct GamePointers {
    u32 m_000;                     // 0x000: flags; SX2Game uses 0x10, 0x800, 0x2000 (set while paused), 0x8000
    s32 m_004;                     // 0x004: a clock; CSX3Player stores it as the time of kills
    f32 m_008;                     // 0x008: cleared with m_004 by LoadLevel
    u8 m_00C[0x10C - 0x00C];
    s32 actorCount;                // 0x10C: SX2UnloadLevel frees the first actor of m_14C until it is 0
    s32 m_110;                     // 0x110: number of 100-byte records at m_154
    u8 m_114[0x120 - 0x114];
    s32 level;                     // 0x120: "Level %d, Loadpoint %d" (0x0014487A, 0x0014FC0E)
    s32 loadpoint;                 // 0x124
    s32 prevLoadpoint;             // 0x128: SX2UnloadLevel copies loadpoint here
    s32 prevLevel;                 // 0x12C: and level here
    u8 m_130[0x134 - 0x130];
    void* loadGameRecord;          // 0x134: record of the last "SG: LOAD GAME INITIALIZE"
    u8 m_138[0x13C - 0x138];
    GamePointers13C* m_13C;        // 0x13C: layout in Matrix/Shared/General/SX3Player.h
    struct GamePointers140* m_140; // 0x140: object with virtual methods; layout in SX2Game.h
    SX2Actor* playerActor;         // 0x144: the player's actor (CSX3Player::SetPlayerByActor)
    u32 m_148;
    SX2Actor* m_14C;               // 0x14C: actor list, linked through actor+0x80
    SX2Actor* m_150;               // 0x150: second actor list, linked the same way
    u8* m_154;                     // 0x154: m_110 records of 100 bytes
    u8 m_158[0x160 - 0x158];
    void* m_160;                   // 0x160: 0x10-byte object (constructor 0x000733C0) made by 0x00040349
    s32 m_164;
    u8 m_168[0x170 - 0x168];
    u8* m_170;                     // 0x170: block freed with its +0x48/+0x8C blocks by SX2UnloadLevel
    u8 m_174[0x184 - 0x174];
    s32 m_184;
    u8 m_188[0x1B0 - 0x188];
    s32 m_1B0;
    u8 m_1B4[0x1B8 - 0x1B4];
    u8* m_1B8;                     // 0x1B8: object whose +0x8/+0x214/+0x428 firstTimeGame clears
    SXCollisionWorld* collisionWorld;   // 0x1BC
    u8 m_1C0[0x1D0 - 0x1C0];
    u32 m_1D0;                     // 0x1D0: bit 0: the player's weapons use no ammo (Weapon_Fire)
    s32 m_1D4;
    u8 m_1D8[0x1FC];               // 0x1D8: cleared by SX2FirstTimeEngine
    s32 m_3D4;                     // 0x3D4: -1 at engine start
    u8 m_3D8[0x3E8 - 0x3D8];
    // 0x3E8-0x40B: the player's status, updated every frame by 0x000426A1 (SX2Game.cpp).
    s32 m_3E8;
    u8 m_3EC;                      // 0x3EC: 0x80
    u8 m_3ED;                      // 0x3ED: actor+0x3C0 / (AI(+0x864)->+0x28 * 255)
    u8 m_3EE;                      // 0x3EE: actor+0x3D0 / (actor+0x3D4 * 255)
    u8 m_3EF;                      // 0x3EF: fighting camera in mode 4 or 5
    s32 m_3F0[7];                  // 0x3F0: frame counters, some reset by the fight target's state
    s32* m_40C;
    // 0x410-0x440: the RIM executors created by 0x0004293A (names: their debug names).
    CGameRimExecute* rimExecute;   // 0x410: "RimExecute"
    CRimExecuteClass* rimExeGlobal;     // 0x414: "RimExeGlobal"
    CRimExecuteClass* rimExeGeom;       // 0x418: "RimExeGeom"
    CRimExecuteClass* rimExeGroup;      // 0x41C: "RimExeGroup"
    CRimExecuteClass* rimExeSound;      // 0x420: "RimExeSound"
    CGameRimExeAI* rimExeAI;       // 0x424: the RIM AI command executor (created by 0x00042AF3); originator of RIM locks
    CRimExecuteClass* rimExeParticle;   // 0x428: "RimExeParticle"
    CRimExecuteClass* rimExeSpacewarp;  // 0x42C: "RimExeSpacewarp"
    CRimExecuteClass* rimExeRim;        // 0x430: "RimExeRim"
    CRimExecuteClass* rimExeCamera;     // 0x434: "RimExeCamera"
    CRimExecuteClass* rimExeLight;      // 0x438: "RimExeLight"
    CRimExecuteClass* rimExeTrigger;    // 0x43C: "RimExeTrigger"
    CRimExecuteClass* rimExePathNode;   // 0x440: "RimExePathNode"
    u8 m_444[0x44C - 0x444];       // 0x444: InitLevel clears 0x25C bytes from here (to 0x6A0)
    u32 rimFlags;                  // 0x44C: bits set / cleared / tested by RIM GLOBAL commands 0x57, 0x58,
                                   //        0xBE; 0x8000 tested and cleared by 0x59 (gameRimExeGlobal.cpp)
    u8 m_450[0x45C - 0x450];
    s32 m_45C;                     // 0x45C: returned by RIM GLOBAL command 0xD5
    s32 m_460[4];                  // 0x460: indexed by m_474 (command 0xD3)
    s32 rimCounter;                // 0x470: RIM GLOBAL commands 0x6E (get) / 0x6F (increment)
    s32 m_474;                     // 0x474
    f32 rimFaceHeading;            // 0x478: last heading of RIM BGOBJ command 0x2C (gameRimExeBgObj.cpp)
    f32 rimFaceJitter1;            // 0x47C: its random headings (-1: none drawn yet)
    f32 rimFaceJitter2;            // 0x480
    u8 m_484[0x51C - 0x484];       // 0x484: passed as a pointer by RIM GLOBAL command 0x29
    SX2Actor* tieUpActor;          // 0x51C: actor of a flight "tie-up" (IsFlightActorInTieUp, hypothesis)
    u32 tieUpFlags;                // 0x520: bit 0: the tie-up is active (hypothesis); cleared by RIM GLOBAL 0x62,
                                   //        bits 0x3D8 by 0x70
    // 0x524-0x5B4: state reset by RIM GLOBAL commands 0x62 / 0x70 (gameRimExeGlobal.cpp; meanings unknown).
    Vec3Raw m_524;                 // 0x524: set to m_53C by 0x62
    Vec3Raw m_530;                 // 0x530: cleared
    Vec3Raw m_53C;                 // 0x53C
    u8 m_548[0x560 - 0x548];
    s32 m_560;                     // 0x560: cleared
    u8 m_564[0x570 - 0x564];
    s32 m_570;                     // 0x570: RIM GLOBAL commands 0x68 / 0x69 use m_574 only while set
    u32 m_574;                     // 0x574: flag bits (0x68 / 0x69); bit 16 tested by 0xD3
    Vec3Raw m_578;                 // 0x578: set to m_590 by 0x62
    Vec3Raw m_584;                 // 0x584: cleared by 0x62
    Vec3Raw m_590;                 // 0x590
    u8 m_59C[0x5B4 - 0x59C];
    s32 m_5B4;                     // 0x5B4: cleared by 0x62
    s32 m_5B8;                     // 0x5B8: 1 / 4 keep FightAI from entering a fight in level type 4
    u8 m_5BC[0x6AC - 0x5BC];
    s32 nimMode;                   // 0x6AC: "Turning NIM mode ***ON***" sets 1, OFF clears it
    u8 m_6B0[0x6B4 - 0x6B0];
    s32 rimRandomInt;              // 0x6B4: last random integer of RIM GLOBAL command 0x19 (0x21 returns it)
    f32 rimRandomFloat;            // 0x6B8: last random float of RIM GLOBAL command 0x18 (0x22 returns it)
    s32 m_6BC;                     // 0x6BC: cleared by InitLevel and SX2UnloadLevel
    u8 m_6C0[0x9E4 - 0x6C0];
};
PON_SIZE(GamePointers, 0x9E4);
PON_OFFSET(GamePointers, level, 0x120);
PON_OFFSET(GamePointers, playerActor, 0x144);
PON_OFFSET(GamePointers, collisionWorld, 0x1BC);
PON_OFFSET(GamePointers, m_1D0, 0x1D0);
PON_OFFSET(GamePointers, rimExeAI, 0x424);
PON_OFFSET(GamePointers, rimFaceHeading, 0x478);
PON_OFFSET(GamePointers, rimFlags, 0x44C);
PON_OFFSET(GamePointers, rimCounter, 0x470);
PON_OFFSET(GamePointers, m_524, 0x524);
PON_OFFSET(GamePointers, m_560, 0x560);
PON_OFFSET(GamePointers, m_578, 0x578);
PON_OFFSET(GamePointers, m_5B4, 0x5B4);
PON_OFFSET(GamePointers, rimRandomInt, 0x6B4);
PON_OFFSET(GamePointers, tieUpActor, 0x51C);
PON_OFFSET(GamePointers, nimMode, 0x6AC);
PON_OFFSET(GamePointers, actorCount, 0x10C);
PON_OFFSET(GamePointers, prevLevel, 0x12C);
PON_OFFSET(GamePointers, m_160, 0x160);
PON_OFFSET(GamePointers, m_1D8, 0x1D8);
PON_OFFSET(GamePointers, m_3D4, 0x3D4);
PON_OFFSET(GamePointers, rimExecute, 0x410);
PON_OFFSET(GamePointers, rimExePathNode, 0x440);
PON_OFFSET(GamePointers, m_6BC, 0x6BC);
PON_OFFSET(DebugSettings, m_144, 0x144);
PON_OFFSET(DebugSettings, m_2FC, 0x2FC);
PON_OFFSET(DebugSettings, m_348, 0x348);
PON_OFFSET(DebugSettings, m_418, 0x418);
PON_OFFSET(DebugSettings, m_314, 0x314);
PON_OFFSET(DebugSettings, m_0B0, 0x0B0);

extern DebugSettings* g_debugSettings;
PON_REF(0x002EF594, &g_debugSettings);
extern GamePointers* g_gamePointers;
PON_REF(0x002EEC54, &g_gamePointers);
