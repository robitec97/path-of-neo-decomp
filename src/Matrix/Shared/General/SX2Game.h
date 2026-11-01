// SX2Game.h - the game layer's level life cycle and frame loop
// (functions 0x0003F9F6-0x0004648C).
//
// File: Z:\M3\Code\Matrix\Shared\General\SX2Game.cpp, the __FILE__ of the
// tracked allocations in 0x00040349, 0x0004293A, 0x00043505 and 0x00043D51.
// Names come from the file's messages where it has them ("SX2GameMain()",
// "SX2FirstTimeEngine()", "InitLevel Check Allocations", "firstTimeGame",
// "SX2UNLOADLEVEL COMPLETE", "SG: LOAD GAME INITIALIZE"); everything else is
// named descriptively. Interpretations marked "hypothesis" are unconfirmed.
//
// Game objects are seen through views named after this file (as WeaponStats.h
// does): the viewport (SXViewport in SXCamera.h), actors (SX2Actor in
// SX3Player.h) and the level data (GamePointers13C in SX3Player.h) are the same
// objects; only the fields used here are named.
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/General/SX3Player.h"
#include "unknown/GamePointers.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

struct CRim;
struct SX2GameActor;
struct SX2Sector;

// ---- the viewport -------------------------------------------------------------------------
// The viewport (SXViewport in SXCamera.h; 0x4CC bytes, current one at
// 0x002EEC5C, list through +0x480 from 0x002EF590). Only the fields used here.
struct SX2Viewport {
    Mat4 viewProj;              // 0x000
    u8 m_040[0x48 - 0x40];
    s32 width;                  // 0x048: pixels
    s32 height;                 // 0x04C
    u8 m_050[0x64 - 0x50];
    f32 centerX;                // 0x064
    f32 centerY;                // 0x068
    u8 m_06C[0x74 - 0x6C];
    f32 farZ;                   // 0x074: 10000 per level
    u8 m_078[0x80 - 0x78];
    f32 halfFov;                // 0x080: camera fov / 2
    u8 m_084[0x8C - 0x84];
    f32 focal;                  // 0x08C
    u8 m_090[0x94 - 0x90];
    Mat4 proj;                  // 0x094
    u8 m_0D4[0x114 - 0xD4];
    // Frustum planes (SXCamera.h): world space +x, -x, -y, +y, near, far.
    Plane worldPlanes[6];       // 0x114
    Plane localPlanes[6];       // 0x174
    Plane safePlanes[6];        // 0x1D4
    // The camera (SXCamera, 0x7C bytes at 0x234).
    void* m_234;                // 0x234
    Mat4 cameraMatrix;          // 0x238: world -> camera
    void* cameraTarget;         // 0x278
    Vec3 cameraPos;             // 0x27C
    struct SX2FightingCam* fightingCam;  // 0x288: CFightingCam
    f32 m_28C;                  // 0x28C: -1 after a level unload
    SX2Sector* cameraSector;    // 0x290: sector of a free camera, NULL = the player's
    u32 cameraFlags;            // 0x294: bit 0: start the walk from cameraPos2, bit 1
    f32 fov;                    // 0x298
    Vec3 cameraPos2;            // 0x29C
    u8 m_2A8[0x2AC - 0x2A8];
    struct SX2CamBlender* blender;  // 0x2AC: CCamBlender
    // Frame time and its slow-motion scaling (0x0004246C).
    f32 dt;                     // 0x2B0: this frame's time step
    f32 dtScale;                // 0x2B4: dt = frameTime * timeScale * dtScale
    f32 dtBlendTime;            // 0x2B8: time left to blend dt
    f32 timeScale;              // 0x2BC
    f32 timeScaleTarget;        // 0x2C0
    f32 timeScaleBlendTime;     // 0x2C4: time left to blend timeScale
    u8 m_2C8[0x2D4 - 0x2C8];
    bool fixedDt;               // 0x2D4: dt is 0.05
    bool noPortals;             // 0x2D5: the visibility walk does not follow portals
    u8 m_2D6[0x2E4 - 0x2D6];
    u32 visibleCount;           // 0x2E4
    SX2Sector* startSector;     // 0x2E8: sector the visibility walk starts in
    SX2Sector* visible[100];    // 0x2EC
    GamePointers* gamePointers; // 0x47C
    SX2Viewport* next;          // 0x480
    f32 m_484[5];               // 0x484
    u8 m_498[0x4B8 - 0x498];
    s32 m_4B8;                  // 0x4B8
    struct SX2ViewExtras* extras;  // 0x4BC: 0xE8 bytes (SX2ViewExtras_Construct)
    s32 m_4C0;                  // 0x4C0
    s32 m_4C4;                  // 0x4C4
    s32 m_4C8;                  // 0x4C8
};
PON_SIZE(SX2Viewport, 0x4CC);
PON_OFFSET(SX2Viewport, proj, 0x94);
PON_OFFSET(SX2Viewport, cameraMatrix, 0x238);
PON_OFFSET(SX2Viewport, cameraPos, 0x27C);
PON_OFFSET(SX2Viewport, fov, 0x298);
PON_OFFSET(SX2Viewport, blender, 0x2AC);
PON_OFFSET(SX2Viewport, dt, 0x2B0);
PON_OFFSET(SX2Viewport, timeScaleBlendTime, 0x2C4);
PON_OFFSET(SX2Viewport, visibleCount, 0x2E4);
PON_OFFSET(SX2Viewport, visible, 0x2EC);
PON_OFFSET(SX2Viewport, gamePointers, 0x47C);
PON_OFFSET(SX2Viewport, m_484, 0x484);
PON_OFFSET(SX2Viewport, extras, 0x4BC);

// The fighting camera (CFightingCam in SXCamera.h).
struct SX2FightingCam {
    u8 m_000[0x2D4];
    s32 mode;                   // 0x2D4: 4 and 5 set GamePointers::m_3EF
    u8 m_2D8[0x314 - 0x2D8];
    bool m_314;                 // 0x314
};
PON_OFFSET(SX2FightingCam, m_314, 0x314);

// The camera blender (CCamBlender in SXCamera.h).
struct SX2CamBlender {
    u8 m_00[0x08];
    Mat4 m_08;                  // 0x08: blended camera placement (hypothesis)
};

// ---- level data (GamePointers::m_13C) ----------------------------------------------------
// A portal between two sectors (0x9C bytes; the sector's portal array is at +0x74).
struct SX2Portal {
    s32 target;                 // 0x00: index of the sector behind the portal, -1 = none
    u32 m_flags;                // 0x04: bit 0: closed (skipped by the visibility walk)
    Vec3 corners[4];            // 0x08: quad, projected by Viewport_ProjectPoint
    Plane plane;                // 0x38: points in front of it are on this sector's side
    Plane edges[4];             // 0x48: side planes through the corners
    u8 m_88[0x8C - 0x88];
    s32 depth;                  // 0x8C: walk depth given to the sector behind it on the first level
    u8 m_90[0x92 - 0x90];
    s16 door;                   // 0x92: door of this sector in the portal, -1 = none
    u32 doorState;              // 0x94: id the door's first object must have for the portal to be closed (hypothesis)
    s16 otherSector;            // 0x98: the sector on the other side
    s16 otherDoor;              // 0x9A: the door's index there
};
PON_SIZE(SX2Portal, 0x9C);
PON_OFFSET(SX2Portal, plane, 0x38);
PON_OFFSET(SX2Portal, edges, 0x48);
PON_OFFSET(SX2Portal, door, 0x92);

// Animation state of a sector object (door leaf, hypothesis).
struct SX2ObjAnim {
    f32 time;                   // 0x00
    u16 start;                  // 0x04: frame where the door starts to move (hypothesis)
    u16 m_06;                   // 0x06
    u32 m_08;                   // 0x08
    u32 flags;                  // 0x0C: 0x40 moving, 0x100/0x200 direction, 0x400 linked, 0xC00 set on mismatch
    u8 m_10[0x20 - 0x10];
    struct SX2Door* door;       // 0x20: the door it was synchronised with
};
PON_OFFSET(SX2ObjAnim, flags, 0x0C);
PON_OFFSET(SX2ObjAnim, door, 0x20);

struct SX2ObjState {
    u16 m_00;
    u16 id;                     // 0x02
    u8 m_04[0x44 - 0x04];
    u32* m_44;                  // 0x44
    u8 m_48[0x4C - 0x48];
    SX2ObjAnim* anim;           // 0x4C
};
PON_OFFSET(SX2ObjState, m_44, 0x44);
PON_OFFSET(SX2ObjState, anim, 0x4C);

// An object of a sector (0x90 bytes, array at sector+0x68).
struct SX2SectorObject {
    u8 m_00[0x40];
    Vec3 pos;                   // 0x40
    f32 radius;                 // 0x4C
    u8 m_50[0x52 - 0x50];
    u8 flags52;                 // 0x52: 4 = solid (hypothesis)
    u8 m_53[0x64 - 0x53];
    SX2ObjState* state;         // 0x64
    u8 m_68[0x90 - 0x68];
};
PON_SIZE(SX2SectorObject, 0x90);
PON_OFFSET(SX2SectorObject, state, 0x64);

// A door of a sector (0x88 bytes, array at sector+0x6C): its objects and the
// direction actors are pushed in (hypothesis).
struct SX2Door {
    u8 m_00[0x30];
    u32 flags;                  // 0x30: 0x800400 open (hypothesis), 0x100 linked, 0x01000000 pushes actors
    u8 m_34[0x48 - 0x34];
    Vec3 pushDir;               // 0x48
    u8 m_54[0x78 - 0x54];
    s16 objectCount;            // 0x78
    u8 m_7A[0x7C - 0x7A];
    u16* objects;               // 0x7C: indices into the sector's objects
    u8 m_80[0x88 - 0x80];
};
PON_SIZE(SX2Door, 0x88);
PON_OFFSET(SX2Door, pushDir, 0x48);
PON_OFFSET(SX2Door, objects, 0x7C);

// A sector (room) of the level (0xF0 bytes, array at level+0x9C; actors keep
// theirs at +0x1A0).
struct SX2Sector {
    u32 m_flags;                // 0x00: 1 visible, 4 queued, 8, 0x10, 0x80, 0x100, 0x8000, 0x10000 ...
    u32 m_04;                   // 0x04: passed as the "team" of items created here
    s32 m_08;                   // 0x08: frames since visible
    u8 m_0C[0x48 - 0x0C];
    s32 portalCount;            // 0x48
    u8 m_4C[0x64 - 0x4C];
    Plane* planes;              // 0x64: 6 screen-rectangle planes (0x60 bytes)
    SX2SectorObject* objects;   // 0x68
    SX2Door* doors;             // 0x6C
    u8 m_70[0x74 - 0x70];
    SX2Portal* portals;         // 0x74
    u8 m_78[0xA0 - 0x78];
    Vec4 rect;                  // 0xA0: screen rectangle (x0, y0, x1, y1)
    u8 m_B0[0xF0 - 0xB0];
};
PON_SIZE(SX2Sector, 0xF0);
PON_OFFSET(SX2Sector, portalCount, 0x48);
PON_OFFSET(SX2Sector, planes, 0x64);
PON_OFFSET(SX2Sector, doors, 0x6C);
PON_OFFSET(SX2Sector, portals, 0x74);
PON_OFFSET(SX2Sector, rect, 0xA0);

struct SX2Level {
    u8 m_00[0x4C];
    s32 sectorCount;            // 0x4C
    u8 m_50[0x64 - 0x50];
    s32 startSector;            // 0x64: the player's start sector, -1 = none
    Vec3 startPos;              // 0x68
    u8 m_74[0x80 - 0x74];
    f32 startYaw;               // 0x80
    u8 m_84[0x9C - 0x84];
    SX2Sector* sectors;         // 0x9C
};
PON_OFFSET(SX2Level, sectorCount, 0x4C);
PON_OFFSET(SX2Level, startSector, 0x64);
PON_OFFSET(SX2Level, startPos, 0x68);
PON_OFFSET(SX2Level, startYaw, 0x80);
PON_OFFSET(SX2Level, sectors, 0x9C);

// The level description returned by LevelInfo_000C1513 (another file).
struct SX2LevelInfo {
    s32 type;                   // 0x00: copied to debugsettings+0x314; 0/3 normal, 4 (hypothesis: mode)
    u8 m_04[0x14 - 0x04];
    const char* pfxWad;         // 0x14: particle wad name, "NONE" = unassigned
    bool m_18;                  // 0x18
    u8 m_19[0x1C - 0x19];
    const char* modules;        // 0x1C: comma list such as "core,shooting"
};
PON_OFFSET(SX2LevelInfo, pfxWad, 0x14);
PON_OFFSET(SX2LevelInfo, modules, 0x1C);

// ---- RIM script executors ------------------------------------------------------------------
// The script runner (RTTI CRimExecute, vftable 0x002A7464) and the game's
// subclass CGameRimExecute (vftable 0x00283B3C, emitted with this file) are
// declared with their reconstruction (unknown/RimExecute.h). SX2Game creates the
// game's runner and registers the command executors (CRimExecuteClass
// subclasses) with it.
#include "unknown/RimExecute.h"

// ---- actors ------------------------------------------------------------------------------
// The class description of an actor (actor+0x144).
struct SX2ActorClass {
    u8 m_00[0x04];
    char name[0x20];            // 0x04: printed by "BRPS ARE BROKEN"
    void (*onLoad)(GamePointers* gp, struct SX2GameActor* actor);   // 0x24
    s32 category;               // 0x28: 0x0D/0x11 attached items, 0x1E, 1 ...
    s32 type;                   // 0x2C
    u8 m_30[0x48 - 0x30];
    u8* m_48;                   // 0x48: model; (+0x40)->+0x40 is a u16 count
};
PON_OFFSET(SX2ActorClass, onLoad, 0x24);
PON_OFFSET(SX2ActorClass, type, 0x2C);

// The actor's brain (actor+0x16C; SX2ActorBrain in SX3Player.h).
struct SX2Brain {
    u8 m_000[0x54];
    s32 m_54;                   // 0x54
    s32 m_58;                   // 0x58: set to m_54 when a loaded weapon is taken
    u8 m_05C[0xB0 - 0x5C];
    u8 m_B0;                    // 0x0B0: bit 0 blocks the pause button
    u8 m_0B1[0xB8 - 0xB1];
    u32 m_B8;                   // 0x0B8: state bits
    u8 m_0BC[0xD8 - 0xBC];
    u8 m_D8;                    // 0x0D8
    u8 m_0D9[0x1B4 - 0xD9];
    struct SX2GameActor* target;    // 0x1B4: actor being aimed at / fought (hypothesis)
    u8 m_1B8[0x334 - 0x1B8];
    Vec3 aimPoint;              // 0x334
    u8 m_340[0x344 - 0x340];
    bool hasAimPoint;           // 0x344
};
PON_OFFSET(SX2Brain, m_B8, 0xB8);
PON_OFFSET(SX2Brain, target, 0x1B4);
PON_OFFSET(SX2Brain, aimPoint, 0x334);
PON_OFFSET(SX2Brain, hasAimPoint, 0x344);

// The actor's AI/animation block (actor+0x178; SX2ActorAI in SX3Player.h).
struct SX2AIAnim {
    u8 m_00[0x34];
    u8* m_34;                   // 0x34: +2 is the animation id (s16)
};
struct SX2AI {
    u8 m_000[0x40];
    Mat4 matrix;                // 0x040: heading source for the pad input
    u8 m_080[0x1F4 - 0x80];
    s32 m_1F4;                  // 0x1F4
    u8 m_1F8[0x260 - 0x1F8];
    f32 m_260;                  // 0x260
    u8 m_264[0x5D4 - 0x264];
    u8 flags5D4;                // 0x5D4: 4
    u8 flags5D5;                // 0x5D5: 1 (slow motion: dt scales the sound)
    u8 flags5D6;                // 0x5D6: 8
    u8 flags5D7;
    u8 m_5D8[0x608 - 0x5D8];
    s32 m_608;                  // 0x608: 3 while paused
    u8 m_60C[0x660 - 0x60C];
    s32 m_660;                  // 0x660
    u8 m_664[0x6D4 - 0x664];
    SX2AIAnim* anim;            // 0x6D4
    u8 m_6D8[0x864 - 0x6D8];
    u8* m_864;                  // 0x864: +0x28 is an int scaled to 0..255
};
PON_OFFSET(SX2AI, matrix, 0x40);
PON_OFFSET(SX2AI, flags5D4, 0x5D4);
PON_OFFSET(SX2AI, anim, 0x6D4);
PON_OFFSET(SX2AI, m_864, 0x864);

// An actor (SX2Actor in SX3Player.h; "SX2Actor", ActorSystem\SX2Actor.cpp).
struct SX2GameActor {
    u8 m_000[0x40];
    Mat4 matrix;                // 0x040: rows 0-2 axes, row 3 (0x70) position
    SX2GameActor* next;         // 0x080: next actor in GamePointers' lists
    u8 m_084[0x88 - 0x84];
    u8 flags88;                 // 0x088: 4 = inactive (hypothesis), 0x10
    u8 flags89;
    u8 flags8A;                 // 0x08A: 2 = controlled by a pad, 4
    u8 flags8B;                 // 0x08B: 2
    u8 m_08C[0x94 - 0x8C];
    s32 loadCount;              // 0x094: onLoad calls
    f32 loadTime;               // 0x098
    u8 m_09C[0xCC - 0x9C];
    Vec3 pos;                   // 0x0CC
    u8 m_0D8[0xF0 - 0xD8];
    Vec3 m_0F0;                 // 0x0F0
    u8 m_0FC[0x108 - 0xFC];
    Vec3 m_108;                 // 0x108: copy of m_0F0 after a RIM update
    u8 m_114[0x144 - 0x114];
    SX2ActorClass* desc;        // 0x144
    s32 m_148;                  // 0x148: id saved for inventory items
    u8 m_14C[0x16C - 0x14C];
    struct SX2Brain* brain;     // 0x16C
    u8 m_170[0x178 - 0x170];
    struct SX2AI* ai;           // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    SX2Sector* sector;          // 0x1A0
    u8 m_1A4[0x3C0 - 0x1A4];
    f32 m_3C0;                  // 0x3C0: = load record byte 0xF % of m_3C4
    f32 m_3C4;                  // 0x3C4: (hypothesis: maximum health)
    u8 m_3C8[0x3D0 - 0x3C8];
    f32 m_3D0;                  // 0x3D0
    f32 m_3D4;                  // 0x3D4: (hypothesis: maximum of m_3D0)
    u8 m_3D8[0x3E0 - 0x3D8];
    s32 m_3E0;                  // 0x3E0
    s32 m_3E4;                  // 0x3E4
    s32 m_3E8;                  // 0x3E8: weapons: shows the 0x3A5 effect at the aim point while set
    SX2GameActor* children;     // 0x3EC: attached actors, linked through next
    u8 m_3F0[0x3F4 - 0x3F0];
    SX2GameActor* owner;        // 0x3F4
    u8 m_3F8[0x41C - 0x3F8];
    SX2GameActor* leftHand;     // 0x41C (hypothesis)
    SX2GameActor* rightHand;    // 0x420 (hypothesis)
    u8 m_424[0x428 - 0x424];
    SX2GameActor* queued428;    // 0x428
    SX2GameActor* queued42C;    // 0x42C
    u8 m_430[0x438 - 0x430];
    struct SX2BulletFX* fx438;  // 0x438: per-type block (projectiles: "bulletFX")
    struct SX2WeaponFX* fx43C;  // 0x43C: per-type block (weapons: "weaponFX")
    struct SX2Inventory* inventory;  // 0x440: the actor's items (two hands, 4 slots each)
};
// The items of an actor (actor+0x440).
struct SX2Inventory {
    SX2GameActor* GetItem_0003B089(SX2GameActor* owner, s32 slot, bool hand1);   // 0x0003B089 (NULL `this` gives NULL)
};
PON_OFFSET(SX2GameActor, next, 0x80);
PON_OFFSET(SX2GameActor, pos, 0xCC);
PON_OFFSET(SX2GameActor, desc, 0x144);
PON_OFFSET(SX2GameActor, ai, 0x178);
PON_OFFSET(SX2GameActor, sector, 0x1A0);
PON_OFFSET(SX2GameActor, children, 0x3EC);
PON_OFFSET(SX2GameActor, owner, 0x3F4);
PON_OFFSET(SX2GameActor, fx43C, 0x43C);

// ---- effects ------------------------------------------------------------------------------
// A running particle/sound effect (methods in the effect module; names descriptive).
class SX2Effect {
public:
    void SetScale_00130474(f32 x, f32 y, s32 a3);         // 0x00130474
    void SetColour_0013051E(const Vec4* colour, s32 a2);  // 0x0013051E
    void SetMatrix_001303F6(const Mat4* m, s32 a2);       // 0x001303F6
    void SetPos_00130131(const Vec3* pos, s32 mode);      // 0x00130131
    void SetSector_00130511(SX2Sector* sector);           // 0x00130511
    void SetPos_0012FF28(const Vec3* pos, s32 a2);        // 0x0012FF28
    void Stop_0013054B(s32 a);                            // 0x0013054B
    u8 m_000[0x170];
    SX2Effect* next;            // 0x170
    u8 m_174[0x178 - 0x174];
    void* m_178;                // 0x178
    u8 m_17C[0x180 - 0x17C];
    s32 m_180;                  // 0x180
    u8 m_184[0x1AA - 0x184];
    s16 m_1AA;                  // 0x1AA
};
PON_OFFSET(SX2Effect, m_180, 0x180);
PON_OFFSET(SX2Effect, m_1AA, 0x1AA);

// Swoosh ribbon definition (looked up by id through 0x0012CEFC).
struct SX2RibbonDef {
    u8 m_000[0xC8];
    s16 fadeFrames;             // 0xC8
    u8 m_0CA[0x168 - 0xCA];
    Vec4 startColour;           // 0x168
    Vec4 endColour;             // 0x178
};
PON_OFFSET(SX2RibbonDef, startColour, 0x168);

// The swoosh trail of a weapon or projectile ("RibbonFX", 0xE14 bytes; first
// fields in WeaponStats.h): 64 segments between two bone points ("BRPs").
struct SX2RibbonSegment {
    Vec3 a;
    Vec3 b;
};
struct SX2Ribbon {
    s32 brpA;                   // 0x000
    s32 brpB;                   // 0x004
    s32 fadeFrames;             // 0x008: > 0 overrides the definition's
    s32 defId;                  // 0x00C
    s32 anim;                   // 0x010: the owner's animation (hypothesis)
    SX2RibbonSegment segs[64];  // 0x014
    Vec4 colours[64];           // 0x614
    Vec4 fades[64];             // 0xA14
};
PON_SIZE(SX2Ribbon, 0xE14);
PON_OFFSET(SX2Ribbon, colours, 0x614);

// "weaponFX" (actor+0x43C, 0x17C bytes; WeaponFX in WeaponStats.h).
struct SX2WeaponFX {
    Vec3 offset;                // 0x000
    u8 m_00C[0x18 - 0x0C];
    s16 effectIds[0x20];        // 0x018: -1 terminated; effects[i] belongs to effectIds[i]
    u8 m_058[0x64 - 0x58];
    SX2Effect* m_64[12];        // 0x064
    u8 m_094[0xA8 - 0x94];
    SX2Effect* effects[0x18];   // 0x0A8
    SX2Effect* m_108[4];        // 0x108
    f32 size;                   // 0x118
    u8 m_11C[0x128 - 0x11C];
    u8* weaponStats;            // 0x128: +0x18 is a distance (WeaponStatsRecord)
    u8 m_12C[0x130 - 0x12C];
    SX2Ribbon* ribbon;          // 0x130
    u8 m_134[0x174 - 0x134];
    SX2Effect* m_174;           // 0x174
    SX2Effect* m_178;           // 0x178
};
PON_OFFSET(SX2WeaponFX, effects, 0xA8);
PON_OFFSET(SX2WeaponFX, m_108, 0x108);
PON_OFFSET(SX2WeaponFX, size, 0x118);
PON_OFFSET(SX2WeaponFX, ribbon, 0x130);
PON_OFFSET(SX2WeaponFX, m_178, 0x178);

// "bulletFX" (actor+0x438 of a projectile; BulletFX in WeaponStats.h). Other
// actors keep two effects at the start of their +0x438 block.
struct SX2BulletFX {
    SX2Effect* m_00;            // 0x00
    SX2Effect* m_04;            // 0x04
    u8 m_08[0x70 - 0x08];
    SX2Ribbon* ribbon;          // 0x70
};
PON_OFFSET(SX2BulletFX, ribbon, 0x70);

// The object at GamePointers::m_140 (virtual methods at +0x50/+0x54).
struct GamePointers140 {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void OnLevelInit();     // slot 20 (0x50): InitLevel
    virtual void OnLevelUnload();   // slot 21 (0x54): SX2UnloadLevel
    u8 m_04[0x14 - 4];
    u32 m_14;                       // 0x14: clamped to 1 on unload
};
PON_OFFSET(GamePointers140, m_14, 0x14);

// Object made by SX2Game_CreateModuleList (0x10 bytes; constructor 0x000733C0,
// destructor 0x000734B9).
class SX2ModuleList {
public:
    SX2ModuleList(const char* list, s32 a2);    // 0x000733C0
    ~SX2ModuleList();                           // 0x000734B9
    u8 m_00[0x10];
};
PON_SIZE(SX2ModuleList, 0x10);

// The 0xE8-byte object at SX2Viewport::extras (constructor 0x00040BD0); the
// members' constructors are in other files.
struct SX2ViewPart_000A9C8B { SX2ViewPart_000A9C8B(); u8 m_00[0x94]; };
struct SX2ViewPart_000A9F38 { SX2ViewPart_000A9F38(); u8 m_00[0x18]; Vec3 m_18; };
struct SX2ViewPart_000FA33B { SX2ViewPart_000FA33B(); u32 m_00; };
struct SX2ViewPart_00156B87 { SX2ViewPart_00156B87(); u32 m_00; };
struct SX2ViewPart_00066A8B { SX2ViewPart_00066A8B(); u32 m_00[3]; };
struct SX2ViewPart_000AABC3 { SX2ViewPart_000AABC3(); u32 m_00[3]; };
struct SX2ViewPart_000AAC83 { SX2ViewPart_000AAC83(); u32 m_00[3]; };
struct SX2ViewExtras {
    SX2ViewExtras();                            // 0x00040BD0
    SX2ViewPart_000A9C8B m_00;
    SX2ViewPart_000A9F38 m_94;                  // 0x94: m_94.m_18 (0xAC) is added to the camera position
    SX2ViewPart_000FA33B m_B8;
    SX2ViewPart_00156B87 m_BC;
    SX2ViewPart_00156B87 m_C0;
    SX2ViewPart_00066A8B m_C4;
    SX2ViewPart_000AABC3 m_D0;
    SX2ViewPart_000AAC83 m_DC;
};
PON_SIZE(SX2ViewExtras, 0xE8);

// ---- save game ---------------------------------------------------------------------------
// Per-level save record ("SaveGameLevelSpecific", 0x8C bytes).
struct SaveGameLevelSpecific {
    s16 m_00;                   // 0x00: level of the pending load, -1 = none
    s16 m_02;                   // 0x02: its load point
    s16 m_04;                   // 0x04
    s16 m_06;                   // 0x06
    s32 m_08;                   // 0x08: CSX3Player::m_40
    s32 m_0C;                   // 0x0C: CSX3Player::m_44
    Flags_0003A3E1 flags98;     // 0x10: copy of CSX3Player::m_flags98
    Flags_0003A3E1 flagsC0;     // 0x24: copy of CSX3Player::m_flagsC0
    s32 items1[4];              // 0x38: ids (+0x148) of the inventory items of hand 1 (hypothesis)
    s32 items0[4];              // 0x48: same, hand 0
    s16 ammo1[4];               // 0x58: weaponFX ammo (+0x9C) of items1
    s16 ammo0[4];               // 0x60: same for items0
    s16 reserve1[4];            // 0x68: weaponFX +0x9E of items1
    s16 reserve0[4];            // 0x70: same for items0
    f32 m_78;                   // 0x78: actor+0x3D0
    f32 m_7C;                   // 0x7C: actor+0x3C4
    s16 m_80;                   // 0x80: weapons saved
    s16 m_82;                   // 0x82: health saved
    s32 m_84;                   // 0x84: id (+0x148) of the item in the player's hand
    s32 m_88;                   // 0x88
};
PON_SIZE(SaveGameLevelSpecific, 0x8C);
PON_OFFSET(SaveGameLevelSpecific, flagsC0, 0x24);
PON_OFFSET(SaveGameLevelSpecific, m_78, 0x78);

// The save game (0x2570 bytes at 0x002EFB60), written by 0x00144831.
struct SaveGame {
    u8 m_000[0x170];
    s32 m_170;                  // 0x170: CSX3Player::m_bits24 while m_178
    s32 m_174;                  // 0x174: CSX3Player::m_bits28 while m_178
    s32 m_178;                  // 0x178
    Flags_0003A3E1 flags98All;  // 0x17C: every CSX3Player::m_flags98 bit ever set (merged)
    s32 m_190;                  // 0x190: index of the level record being saved
    u8 m_194[0x19C - 0x194];
    s32 m_19C;                  // 0x19C
    s32 nimSeen[300];           // 0x1A0: ids of the NIM scripts seen (hypothesis)
    s32 m_650[100];             // 0x650
    s32 m_7E0[100];             // 0x7E0
    s32 m_970;                  // 0x970: CSX3Player::m_bits24
    s32 m_974;                  // 0x974: CSX3Player::m_bits28
    Flags_0003A3E1 flagsAC;     // 0x978: copy of CSX3Player::m_flagsAC
    SaveGameLevelSpecific levels[51];  // 0x98C
};
PON_SIZE(SaveGame, 0x2570);
PON_OFFSET(SaveGame, flags98All, 0x17C);
PON_OFFSET(SaveGame, nimSeen, 0x1A0);
PON_OFFSET(SaveGame, m_970, 0x970);
PON_OFFSET(SaveGame, levels, 0x98C);

// ---- functions of this file --------------------------------------------------------------
void __thiscall Colour_Clamp(Vec4* colour, f32 max);              // 0x0003F9F6
bool IsPal50Hz();                                                 // 0x0003FA81
bool SaveGame_RecordNim();                                        // 0x0003FA9A
void SX2Game_UpdateHint(s32 reset);                               // 0x0003FACB
void SX2Game_SetTargetFps(bool inLevel);                          // 0x0003FB71
f32 SX2Game_FrameScale();                                         // 0x0003FBB4
void SX2Game_SetSlots(s32 mode);                                  // 0x0003FC23
void LoadMoodSheet();                                             // 0x0003FC81
void LoadDifficultySettings();                                    // 0x0003FCBF
void LoadFightStrat();                                            // 0x0003FCE7
void LoadFightStyles();                                           // 0x0003FD23
void LoadEffectBins();                                            // 0x0003FD5F
void SX2Game_InitRegion();                                        // 0x000402E5
void SX2Game_EnterLevel19();                                      // 0x000402FA
s32 Identity_00040344(s32 value);                                 // 0x00040344
void SX2Game_CreateModuleList();                                  // 0x00040349
void SX2Game_LoadLevel(const char* name);                         // 0x0004047C
void SX2Game_ApplyLoadpointFlags(bool skip);                      // 0x00040636
void SX2Game_ApplyEndingFlags(bool skip);                         // 0x00040696
u8 LoadpointKeepsWeapons(s32 unused);                             // 0x00040713
u8 LoadpointKeepsHealth(s32 unused);                              // 0x0004075D
s32 LevelProgress();                                              // 0x000407A7
void SaveGame_RedirectLevel(s32* levelIndex);                     // 0x0004097E
void SaveGame_StoreLevel();                                       // 0x00040A9C
void SaveGameLevel_Reset();                                       // 0x00040AEA
void SaveGame_RestoreLevel(s32 level, s32 loadpoint, s32 level2, s32 loadpoint2);   // 0x00040B1D
void SX2Game_ClearPadInput();                                     // 0x00040C29
void SX2Game_UpdatePadInput(SX2GameActor* actor, s32 pad);        // 0x00040C5A
s32 SX2Game_FrameSteps(bool noCatchUp, s32* steps);               // 0x00040D80
s32 Swoosh_Update(SX2GameActor* actor, s32 mode);                 // 0x00040EC2
void SX2Game_ClearEffectLinks();                                  // 0x0004134C
void SX2Game_UpdateActorEffects();                                // 0x00041375
void SX2Game_UpdateSwooshes();                                    // 0x00041D82
bool SX2Game_PausePressed();                                      // 0x00041DE0
s32 SX2Game_Letterbox(s32 op);                                    // 0x00041EEC
void SX2Game_Fn41F7F();                                           // 0x00041F7F
void SX2Game_UpdateViewport();                                    // 0x00041F84
void SX2Game_StepPrePhysics(s32 firstStep, s32 lastStep);        // 0x00042244
void SX2Game_StepPostPhysics(s32 firstStep, s32 lastStep);       // 0x00042257
void SX2Game_GetHudItems(s32* items);                             // 0x0004226A
void SX2Game_CreateHudItems();                                    // 0x000422AC
BOOL SX2Game_CreateMenuItems();                                   // 0x0004230F
void SX2Game_InitLouie();                                         // 0x00042370
void SX2Game_UpdateLouie(s32 steps);                              // 0x000423E9
void SX2Game_RestorePausedFlag();                                 // 0x00042419
void SX2Game_ResetPlayerStatus(GamePointers* gp);                 // 0x0004243B
void SX2Game_UpdateTimeScale();                                   // 0x0004246C
void SX2Game_UpdatePlayerStatus(GamePointers* gp);                // 0x000426A1
void SaveGameLevel_Create();                                      // 0x0004284E
void SaveGame_Init();                                             // 0x00042878
s32 SX2Game_CheckpointNumber();                                   // 0x000428FE
void SX2Game_CreateRimExecutors();                                // 0x0004293A
void SX2Game_ResetCameraMode();                                   // 0x00042E7B
void SaveGame_StoreLevelState(bool final);                        // 0x00042EA1
void SX2Game_HoldStreaming(s32 hold);                             // 0x00043246
void SX2Game_FreeRimExecutors();                                  // 0x0004334A
void SX2FirstTimeEngine();                                        // 0x00043505
bool SX2Game_InitLevel();                                         // 0x00043913
bool SX2Game_FirstTimeGame();                                     // 0x00043D51
void SX2Game_SetSoundState(s32 a, s32 b, s32 c);                  // 0x00043ECE
void SX2Game_RestoreSoundState();                                 // 0x00043F15
void SX2Game_PauseFrame(s32 a, s32 b);                            // 0x00043F2D
void SX2Game_ResumeFrame(s32 a, s32 b);                           // 0x00043F53
void SX2Game_TogglePause();                                       // 0x00043F84
void SX2Game_CheckPause();                                        // 0x00043FA0
s32 SX2Game_FadeOutSound();                                       // 0x00043FCE
s32 SX2Game_FadeInSound();                                        // 0x0004402C
void SX2Game_SetPaused(bool pause);                               // 0x00044046
void SX2Game_PauseWithSound(s32 pause);                           // 0x000440C9
void SX2Game_SuspendForMenu(s32 leave);                           // 0x000440FC
void SX2Game_UpdatePause();                                       // 0x00044154
void SX2UnloadLevel(bool freeAll);                                // 0x000442BF
void SX2GameMain();                                               // 0x00044A41
void SX2Game_Frame();                                             // 0x00044EC5
SX2Sector* Vis_TraceSegment(const Vec3* a, const Vec3* b, SX2Sector* sector, s32 depth);              // 0x00044F93
bool Vis_SphereVisible(SX2Sector* sector, const Vec3* center, f32 radius, SX2Viewport* vp);       // 0x00045180
bool Vis_LinkDoor(SX2Viewport* vp, SX2Sector* sector, SX2Portal* portal);                         // 0x000452DB
void Vis_Walk(SX2Viewport* vp, SX2Sector* start, bool first);                                     // 0x00045739
SX2Sector* Vis_FindSector(SX2Viewport* vp, SX2Sector* sector, const Vec3* from, const Vec3* to, s32 depth);  // 0x00045ECE
void Vis_MarkSectors(SX2Viewport* vp, SX2Sector* sectors, s32 count);                                       // 0x00045DB0
bool SX2Game_LoadGameInitialize();                                                                         // 0x00046152
