// gameRimExeTrigger.h - CGameRimExeTrigger, the RIM command executor for
// triggers ("TRIGGER"), and the views of the objects its command handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExeTrigger@@, vftable 0x002A6B1C, base CRimExecuteClass);
// handler names come from their RIM log messages where they have one, else
// from what they do. Field names are descriptive.
#pragma once
#include <pon/pon.h>

#include "unknown/gameRimExeAI.h"

class CGameRimExeTrigger : public CRimExecuteClass {
public:
    CGameRimExeTrigger();                                  // 0x0012A0F5
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x0012B457
};

// ---- views ------------------------------------------------------------------------------
// A trigger (gameRimExeAI.h's RimTrigger, 0x88 bytes) with the volume fields
// the trigger commands use. The low four bits of the flags give the shape:
// 1 sphere (pos, radius), 2 box (six planes), 4 one-way plane (the plane at
// pos/d, bounded by four edge planes).
enum {
    TRIG_SPHERE = 1,
    TRIG_BOX = 2,
    TRIG_PLANE = 4,
    TRIG_ADD_RADIUS = 0x10,        // the actor's radius widens the volume (else it must be inside)
    TRIG_LINKED = 0x20,            // follows a background object (with m_60)
    TRIG_NO_FACING = 0x100,        // no facing test although one of 0x1C000 is set
    TRIG_OFF = 0x200,              // "IsTriggerOn" is false; MakeActive / ToggleTrigger
    TRIG_TWO_SIDED = 0x800,        // facing: either way; plane: crossing back also counts
    TRIG_FACING = 0x1C000,         // the actor must face along dir (dot >= 0.9)
    TRIG_RIMFLAGGED = 0x2000000,   // "_TRIGrimflagged" (TriggerTouchedGroup / ClearRimFlagGroup)
    TRIG_STREAMER = 0x4000000,     // "SetStreamerFlag"
    TRIG_TOUCHED = 0x8000000,      // tested by command 0x1F (set by another module)
};

struct RimTrigVolume {
    char name[0x20];              // 0x00: printed with %s
    s32 values[4];                // 0x20: "Set/Get/IncrementTriggerValue" (index not checked)
    u32 flags;                    // 0x30
    s32 handle;                   // 0x34
    Vec3 pos;                     // 0x38: centre; the plane normal of a one-way plane
    f32 d;                        // 0x44: the plane's distance term of a one-way plane
    Vec3 dir;                     // 0x48: the direction actors must face (TRIG_FACING)
    f32 radius;                   // 0x54
    u8 m_58[0x5C - 0x58];
    Plane* planes;                // 0x5C: six box planes, or the four edges of a one-way plane
    s32 m_60;                     // 0x60: tested with TRIG_LINKED
    u8 m_64[0x84 - 0x64];
    RimTriggerLink** link;        // 0x84: the background object it follows (RimTrigger::m_84)
};
PON_SIZE(RimTrigVolume, 0x88);
PON_OFFSET(RimTrigVolume, values, 0x20);
PON_OFFSET(RimTrigVolume, flags, 0x30);
PON_OFFSET(RimTrigVolume, pos, 0x38);
PON_OFFSET(RimTrigVolume, d, 0x44);
PON_OFFSET(RimTrigVolume, dir, 0x48);
PON_OFFSET(RimTrigVolume, radius, 0x54);
PON_OFFSET(RimTrigVolume, planes, 0x5C);
PON_OFFSET(RimTrigVolume, m_60, 0x60);
PON_OFFSET(RimTrigVolume, link, 0x84);

// The actor seen by the volume test (gameRimExeAI.h's RimActor; 0x1AC is
// gameRimExeRim.h's "reach").
struct RimTrigActor {
    u8 m_000[0x40];
    Mat4 matrix;                  // 0x40: m[2] / m[6] / m[10] (0x48 / 0x58 / 0x68) face the trigger's dir
    u8 m_080[0xF0 - 0x80];
    Vec3 pos;                     // 0xF0: tested position (RimActor::m_0F0)
    Vec3 m_0FC;                   // 0xFC
    Vec3 prevPos;                 // 0x108: previous position (one-way planes test the crossing)
    u8 m_114[0x1AC - 0x114];
    f32 radius;                   // 0x1AC
};
PON_OFFSET(RimTrigActor, matrix, 0x40);
PON_OFFSET(RimTrigActor, pos, 0xF0);
PON_OFFSET(RimTrigActor, prevPos, 0x108);
PON_OFFSET(RimTrigActor, radius, 0x1AC);

// The camera effects of the viewport (viewport +0x4BC; gameRimExeAI.h's
// RimCameraSet, gameRimExeGlobal.h's RimViewExtras): +0x94 a camera shake
// (hypothesis), +0xBC the 3D ripple ("Ripple3DBRPAxis" in the GLOBAL file),
// +0xC4 the heat haze masks ("HeatHazeMask").
struct RimTrigShake {
    void Fn_000A9FDA(f32 a, f32 b, f32 c, s32 d);
};
struct RimTrigRipple {
    void Fn_000AAF4E(const Vec3* pos, const Mat4* m, f32 a, f32 b, f32 c, f32 d, f32 e, f32 f);
};
struct RimTrigHeatHaze {
    void Add_000AB265(RimTrigVolume* trigger, Vec3 pos, f32 a, f32 b, s32 c, f32 d, s32 e);
    void Remove_000AAA03(RimTrigVolume* trigger);
};
struct RimTrigEffects {
    u8 m_00[0x94];
    RimTrigShake shake;           // 0x94
    u8 m_95[0xBC - 0x95];
    RimTrigRipple ripple;         // 0xBC
    u8 m_BD[0xC4 - 0xBD];
    RimTrigHeatHaze heatHaze;     // 0xC4
};
PON_OFFSET(RimTrigEffects, shake, 0x94);
PON_OFFSET(RimTrigEffects, ripple, 0xBC);
PON_OFFSET(RimTrigEffects, heatHaze, 0xC4);

// A record of common\misc\GrenadeStats6.bin (WeaponStats.h's
// GrenadeStatsRecord, 0x90 bytes) with the fields InstantExplosion uses.
struct RimTrigExplosion {
    u8 m_00[0x10];
    s32 m_10;                     // 0x10: impulse b (as a float); the BG impulse's c is a sixth of it
    f32 m_14;                     // 0x14: impulse a / 100
    f32 m_18;                     // 0x18-0x20: impulse e, f, g
    f32 m_1C;
    f32 m_20;
    u8 m_24[0x58 - 0x24];
    s32 m_58;                     // 0x58-0x64: 0x0003A682 arguments (scaled by the impulse result)
    f32 m_5C;
    s32 m_60;
    s32 m_64;
    s32 effects[10];              // 0x68: particle effects spawned at the explosion
};
PON_SIZE(RimTrigExplosion, 0x90);
PON_OFFSET(RimTrigExplosion, m_58, 0x58);
PON_OFFSET(RimTrigExplosion, effects, 0x68);

// The sound ids at the pointer 0x003069D0 (detpack explosions: +0x6B2, +0x6B4
// while the player is in focus).
struct RimTrigSoundIds {
    u8 m_000[0x6B2];
    u16 detpack;                  // 0x6B2
    u16 detpackFocus;             // 0x6B4
};
PON_OFFSET(RimTrigSoundIds, detpackFocus, 0x6B4);

// The NP3 sound engine (0x002EA6D8; RpgInterface.cpp's RpgSoundEngine).
struct RimTrigSound {
    s32 Play_000CB7B3(u16 id, s32 a2, void* callback, void* user, s32 a5, s32* handle);
    void SetPosition_000CAF7C(s32 handle, s32 a2, f32 x, f32 y, f32 z);
};

// The collision world (GamePointers::collisionWorld): an anti-gravity box.
struct RimTrigCollision {
    void AntiGravity_00108BAE(const Vec3* centre, const Vec3* halfSize);
};

// GamePointers fields of the flight offset command (GamePointers.h names
// +0x53C as m_53C; +0x484 is a position passed by RIM GLOBAL command 0x29).
struct RimTrigGamePointers {
    u8 m_000[0x484];
    Vec3Raw m_484;                // 0x484
    u8 m_490[0x53C - 0x490];
    Vec3Raw flightOffset;         // 0x53C: y = trigger height - m_484.y
};
PON_OFFSET(RimTrigGamePointers, m_484, 0x484);
PON_OFFSET(RimTrigGamePointers, flightOffset, 0x53C);

// ---- helpers of this file ---------------------------------------------------------------
// Whether the actor is inside (or, for a one-way plane, crossed) the trigger.
bool Rim_IsActorInTrigger(RimActor* actor, RimTrigVolume* trigger);   // 0x0012A113
