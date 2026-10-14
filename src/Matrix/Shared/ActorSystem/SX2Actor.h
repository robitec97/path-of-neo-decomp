// SX2Actor.h - the actor (Z:\M3\Code\Matrix\Shared\ActorSystem\SX2Actor.cpp).
//
// observed: 0x4EC bytes (allocated by the actor creator 0x000B1110 through the
// platform alloc callback); actors are linked through +0x80 from gamepointers
// +0x14C. Fields are named after what this file's code does with them; names
// are descriptive (hypotheses) unless noted. Other files' views of the actor
// (SX3Player.h, AIHeader.h, WeaponStats.h, gameRimExeAI.h, ...) are partial;
// docs/findings/SX2Actor.md reconciles the field meanings.
#pragma once
#include <pon/pon.h>

#include "unknown/VectorMath.h"

struct SX2Actor;
struct SX2ActorLock;
struct SX2ActorAI;

// A model file of an actor header record (name first; +0x40 the loaded model).
struct SX2ActorModelData {
    u8 m_00[0x3C];
    u32* m_3C;                 // 0x3C: extra matrix count
    u8 m_40[0x48 - 0x40];
    s32 m_boneCount;           // 0x48
    u8 m_4C[0x50 - 0x4C];
    struct SX2ActorBone* m_bones[1];   // 0x50
};
struct SX2ActorBone {
    u8 m_00[0x2C];
    s32 m_2C;                  // 0x2C: >= 0 for bones with a matrix
};
struct SX2ActorModelFile {
    char m_name[0x40];         // 0x00
    SX2ActorModelData* m_model;    // 0x40: also the actor's sort key
    u32 m_flags;               // 0x44: bit 0 do not load; bits 0/1 cleared on free
};

// An "ActorHeaders" record (0x64 bytes, made from the 0x140-byte records of
// common\misc\ActorHeadersV11.Bin by 0x000ADF9E).
struct SX2ActorHeader {
    u32 m_flags;               // 0x00: bit 0 skinned (several matrices); bits 1-9 from the file's flags
    char m_name[0x24 - 0x04];  // 0x04
    u32 m_24;                  // 0x24: 0
    s32 m_category;            // 0x28: 0xF/0x12 bullets, 0x1C/0x1D/3 and 1/2/0xD/0x11/0x13/0x14/0x17-0x19 weapons, 0x1E kept
    s32 m_type;                // 0x2C: weapon / projectile type (Projectile_Register)
    u32 m_30, m_34;            // 0x30
    f32 m_38, m_3C, m_40;      // 0x38
    u32 m_44;                  // 0x44
    SX2ActorModelFile* m_model;    // 0x48
    SX2ActorModelFile* m_model2;   // 0x4C
    SX2ActorModelFile* m_model3;   // 0x50
    f32 m_54;                  // 0x54
    u32 m_58, m_5C, m_60;      // 0x58
};
PON_SIZE(SX2ActorHeader, 0x64);

// An "ActorHeaders" file record (0x140 bytes).
struct SX2ActorHeaderFileRecord {
    char m_models[3][0x40];    // 0x000: model file names
    u32 m_flags;               // 0x0C0
    char m_name[0x28];         // 0x0C4
    s32 m_category;            // 0x0EC
    s32 m_type;                // 0x0F0
    u32 m_F4, m_F8;            // 0x0F4
    f32 m_FC, m_100;           // 0x0FC
    u8 m_104[0x108 - 0x104];
    f32 m_108;                 // 0x108
    u8 m_10C[0x114 - 0x10C];
    u32 m_114;                 // 0x114
    u8 m_118[0x128 - 0x118];
    f32 m_128;                 // 0x128
    u8 m_12C[0x130 - 0x12C];
    u32 m_130, m_134, m_138;   // 0x130
    u8 m_13C[0x140 - 0x13C];
};
PON_SIZE(SX2ActorHeaderFileRecord, 0x140);

// "EventTime" records of an actor (0xC bytes).
struct SX2ActorEventTime {
    s32 m_id;
    s32 m_time;
    SX2ActorEventTime* m_next;
};

// A level marker (0x94 bytes; gameRimExeAI.h RimMarker): spawn point and parts.
struct SX2ActorMarker {
    Vec3 m_pos;                // 0x00
    Mat4 m_matrix;             // 0x0C
    u32 m_4C;
    u16 m_zone;                // 0x50
    u16 m_52;
    u32 m_54, m_58, m_5C, m_60, m_64;  // 0x54
    char m_name[0x14];         // 0x68
    s32 m_handle;              // 0x7C
    u32 m_80, m_84;            // 0x80
    u32 m_88[3];               // 0x88
    SX2ActorMarker& operator=(const SX2ActorMarker& other);   // 0x000AE1F8 (compiler-generated)
};
PON_SIZE(SX2ActorMarker, 0x94);

// One pad's input record (0x134 bytes at 0x002EED68, SX2Game.cpp).
struct SX2ActorPadInput {
    u32 m_buttons;             // 0x00
    u32 m_04;                  // 0x04
    u8 m_08[2];
    u8 m_0A;                   // 0x0A: bit 2 clears the actor's button 0x40000
    u8 m_0B[0x134 - 0x0B];
};

// A trigger of a zone (0x88 bytes; the RIM trigger records).
struct SX2ActorTrigger {
    u8 m_00[0x30];
    u32 m_flags;               // 0x30: low nibble shape (1 sphere, 2 box, 4 plane); 0x10 grow by the actor's
                               //       radius, 0x40 inside, 0x200 off, 0x800 two-sided, 0x1C000 facing test,
                               //       0x400000 (with type 0xC) skip, 0x800000 hit, 0x1000000 by the player,
                               //       0x40000000 ends the list
    u8 m_34[0x38 - 0x34];
    Plane m_plane;             // 0x38: plane, or the sphere's centre
    Vec3 m_dir;                // 0x48: facing direction
    f32 m_radius;              // 0x54
    u8 m_58[0x5C - 0x58];
    Plane* m_planes;           // 0x5C: 6 (box) or 4 (plane sides)
    u8 m_60[0x64 - 0x60];
    s16 m_type;                // 0x64: 0xE also reports near hits
    s16 m_routine;             // 0x66: 1-based routine of gamepointers +0x1A4
    u8 m_68[0x76 - 0x68];
    s16 m_interact;            // 0x76
    u8 m_78[0x88 - 0x78];
};
PON_SIZE(SX2ActorTrigger, 0x88);
PON_OFFSET(SX2ActorTrigger, m_planes, 0x5C);

struct SX2ActorZone {
    u32 m_flags;               // 0x00
    u8 m_04[0x34 - 4];
    s32 m_triggerCount;        // 0x34
    u8 m_38[0x6C - 0x38];
    SX2ActorTrigger* m_triggers;   // 0x6C
};

// The actor's 0x880-byte object at +0x178 (as far as used here).
// The action player (AnimEd\Skeleton.cpp's SkAI) as far as used here.
struct SX2ActorAI {
    u8 SetAction(s32 action, s32 a2, s32 a3, s32 a4);  // 0x0008016C
    u8 PlayAction(s32 a1, s32 a2, s32 a3, s32 a4);     // 0x0008000B
    void StartAction();                                // 0x00080A50
    u8 m_000[0x30];
    Vec3 m_30;                 // 0x030: moved with the actor
    u8 m_03C[0x70 - 0x3C];
    Vec3 m_pos;                // 0x070: placement translation
    u8 m_07C[0x214 - 0x7C];
    Vec3 m_target;             // 0x214
    u8 m_220[0x2E8 - 0x220];
    f32 m_height;              // 0x2E8: added to the trace point of a held actor
    u8 m_2EC[0x41C - 0x2EC];
    SX2Actor* m_actor;         // 0x41C
    u8 m_420[0x5D4 - 0x420];
    u32 m_flags5D4;            // 0x5D4: 0x400200: triggers test the position (+0xCC) instead of +0xF0
    u32 m_flags5D8;            // 0x5D8: 0x40000000 moves on its own in a chain; 0x2000000 in a trigger
    u8 m_5DC[0x5F0 - 0x5DC];
    x87 (*m_event)(s32 event, SX2ActorAI* ai, s32 a3);   // 0x5F0: event callback (0x23 on inventory purge)
    u8 m_5F4[0x608 - 0x5F4];
    s32 m_608[3];              // 0x608: clamped by SetPosition (0x00056D97)
    u8 m_614[0x680 - 0x614];
    SX2ActorAI* m_chainNext;   // 0x680: AIs moved with this one
    SX2ActorAI* m_chainParent; // 0x684
    u8 m_688[0x6EC - 0x688];
    u32* m_matrixCounts;       // 0x6EC: [0] skinned, [1] single
    u8 m_6F0[0x73C - 0x6F0];
    Vec3 m_73C;                // 0x73C
    u8 m_748[0x754 - 0x748];
    Vec3 m_754[14];            // 0x754
};
PON_OFFSET(SX2ActorAI, m_target, 0x214);
PON_OFFSET(SX2ActorAI, m_actor, 0x41C);
PON_OFFSET(SX2ActorAI, m_event, 0x5F0);
PON_OFFSET(SX2ActorAI, m_chainParent, 0x684);
PON_OFFSET(SX2ActorAI, m_754, 0x754);

// The character controller (havok\SX2CharacterController.cpp).
class SX2ActorController {
public:
    void SetPositionFromActor();               // 0x000FCF5A
};

// The weapon inventory (unknown/Inventory.h) as far as used here.
class SX2ActorInventory {
public:
    SX2Actor* GetItem(SX2Actor* owner, s32 slot, u8 right);                             // 0x0003B089
    u8 RemoveItem(SX2Actor* owner, SX2Actor* item, u8 reselect, u8 drop, u8 keepPair);  // 0x0003B4D0
};

// "bulletFX" (0x74 bytes, WeaponStats.h BulletFX).
struct SX2ActorBulletFX {
    u8 m_00[0x10];
    s32 m_10;                  // 0x10: -1
    u8 m_14[0x74 - 0x14];
};
// The weapon / grenade stats records (WeaponStats.h).
struct SX2ActorWeaponStats {
    u8 m_00[0x2C];
    s32 m_2C;                  // 0x2C: 3 for throwables other than 0xB0, else 1
    s32 m_30;                  // 0x30
    u8 m_34[0xCC - 0x34];
    s16 m_CC;                  // 0xCC
};
struct SX2ActorGrenadeStats {
    u8 m_00[0x24];
    s32 m_24;                  // 0x24
};
// "weaponFX" (0x17C bytes, WeaponStats.h WeaponFX).
struct SX2ActorWeaponFX {
    u8 m_000[0x0C];
    s16 m_0C, m_0E;            // 0x0C: -1
    u8 m_010[0x18 - 0x10];
    s16 m_18;                  // 0x18: -1
    u8 m_01A[0x4A - 0x1A];
    s16 m_4A, m_4C, m_4E, m_50;    // 0x4A: -1
    u8 m_052[0x54 - 0x52];
    s16 m_54, m_56, m_58, m_5A, m_5C, m_5E;  // 0x54: -1
    s32 m_60;                  // 0x60: -1
    u8 m_064[0x9C - 0x64];
    s16 m_ammo;                // 0x9C: the stats' +0x30
    s16 m_9E;                  // 0x9E: the stats' +0x2C
    f32 m_A0;                  // 0xA0: -1
    u8 m_0A4[0x11C - 0xA4];
    s16 m_11C;                 // 0x11C: 0
    s16 m_11E, m_120;          // 0x11E: 1
    u8 m_122[0x126 - 0x122];
    s16 m_126;                 // 0x126: the stats' +0xCC
    SX2ActorWeaponStats* m_weaponStats;    // 0x128
    SX2ActorGrenadeStats* m_grenadeStats;  // 0x12C
    u8 m_130[0x17C - 0x130];
};

struct SX2ActorLock {
    u8 m_00[0x6C];
    u32 m_6C;                  // 0x6C: the tie-up's argument
};

struct SX2Actor {
    // ---- SX2Actor fields (generated) ----
    u8 m_pad000[0x40 - 0x0];
    Mat4 m_world;   // world matrix; its translation (+0x70) is the position
    SX2Actor* m_next;   // next actor of the list at gamepointers +0x14C
    SX2Actor* m_prev;   // previous actor of the list
    u32 m_flags;   // 8 in the second list (gamepointers +0x150), 0x400 holds an item (+0x41C/+0x420)
    u8 m_pad08C[0x94 - 0x8C];
    s32 m_94;   // set to 100 when positive on a change of owner; -1 = not a projectile
    u8 m_pad098[0xA0 - 0x98];
    u32 m_buttons;   // pad buttons of this frame
    u32 m_prevButtons;
    u32 m_A8;
    u32 m_padAC;   // the pad's +4 word
    u32 m_B0;
    u32 m_B4;
    u32 m_B8;
    u32 m_BC;
    u32 m_C0;
    u32 m_C4;
    SX2ActorPadInput* m_pad;   // the pad input record used this frame
    Vec3 m_pos;   // position (copied from the owner)
    Vec3 m_D8;
    Vec3 m_E4;
    Vec3 m_F0;   // trace point (raised by the AI's height + 1.1)
    Vec3 m_FC;
    Vec3 m_108;
    u8 m_pad114[0x144 - 0x114];
    SX2ActorHeader* m_header;   // the actor's "ActorHeaders" record
    u8 m_pad148[0x14C - 0x148];
    s32 m_id;   // entity id (Actor_FindById)
    u8 m_pad150[0x168 - 0x150];
    SX2ActorEventTime* m_eventTimes;   // "EventTime" records (id, time)
    void* m_aiHeader;   // "aiheader" (AIHeader.h)
    void* m_170;   // (set: SetPosition also moves the world matrix of an actor without AI)
    u8 m_pad174[0x178 - 0x174];
    SX2ActorAI* m_ai;   // the 0x880-byte object (b1110: new 0x880)
    Mat4* m_matrices;   // current matrix set (m_matrixBuffer)
    Mat4* m_matrixBuffer;   // "actormatrices": two sets of bone matrices
    Mat4* m_matrixBuffer2;   // second half of the buffer
    u8 m_pad188[0x1A0 - 0x188];
    SX2ActorZone* m_zone;   // flags 5 tested by Actor_ZoneActive (hypothesis: level section)
    u8 m_pad1A4[0x1AC - 0x1A4];
    f32 m_radius;   // collision radius (trigger tests grow/shrink by it)
    u8 m_pad1B0[0x3E0 - 0x1B0];
    SX2ActorLock* m_lock;   // lock / aim data (AnimEd camera)
    u32 m_3E4;
    SX2ActorLock* m_lockStore;   // copied into m_lock by the tie-up
    SX2Actor* m_childHead;   // actors owned by this one (weapons), linked through +0x80/+0x84
    SX2Actor* m_childTail;
    SX2Actor* m_owner;   // the actor holding this one
    u8 m_pad3F8[0x41C - 0x3F8];
    SX2Actor* m_heldLeft;
    SX2Actor* m_heldRight;
    SX2Actor* m_424;
    SX2Actor* m_428;
    SX2Actor* m_42C;   // cleared with +0x428
    SX2Actor* m_430;
    u8 m_pad434[0x438 - 0x434];
    SX2ActorBulletFX* m_bulletFX;   // "bulletFX" (0x74 bytes) of bullets
    SX2ActorWeaponFX* m_weaponFX;   // "weaponFX" (0x17C bytes) of weapons
    SX2ActorInventory* m_inventory;
    u8 m_pad444[0x468 - 0x444];
    SX2ActorController* m_controller;   // the character controller (havok\\SX2CharacterController.cpp)
    u8 m_pad46C[0x498 - 0x46C];
    u8 m_active;   // set while the actor is in the level's active list
    u8 m_pad499[0x4AC - 0x499];
    u32 m_4AC;
    u8 m_4B0;
    u8 m_pad4B1[0x4B4 - 0x4B1];
    u32 m_4B4;
    u32 m_4B8;
    u32 m_4BC;
    u32 m_4C0;
    u8 m_pad4C4[0x4CC - 0x4C4];
    u8 m_singleMatrixSet;   // 1 when the model has no bone with index >= 0 (hypothesis)
    u8 m_pad4CD[0x4EC - 0x4CD];
    // ---- end SX2Actor fields ----
};
// ---- SX2Actor offsets ----
PON_SIZE(SX2Actor, 0x4EC);
PON_OFFSET(SX2Actor, m_world, 0x40);
PON_OFFSET(SX2Actor, m_next, 0x80);
PON_OFFSET(SX2Actor, m_prev, 0x84);
PON_OFFSET(SX2Actor, m_flags, 0x88);
PON_OFFSET(SX2Actor, m_94, 0x94);
PON_OFFSET(SX2Actor, m_buttons, 0xA0);
PON_OFFSET(SX2Actor, m_prevButtons, 0xA4);
PON_OFFSET(SX2Actor, m_A8, 0xA8);
PON_OFFSET(SX2Actor, m_padAC, 0xAC);
PON_OFFSET(SX2Actor, m_B0, 0xB0);
PON_OFFSET(SX2Actor, m_B4, 0xB4);
PON_OFFSET(SX2Actor, m_B8, 0xB8);
PON_OFFSET(SX2Actor, m_BC, 0xBC);
PON_OFFSET(SX2Actor, m_C0, 0xC0);
PON_OFFSET(SX2Actor, m_C4, 0xC4);
PON_OFFSET(SX2Actor, m_pad, 0xC8);
PON_OFFSET(SX2Actor, m_pos, 0xCC);
PON_OFFSET(SX2Actor, m_D8, 0xD8);
PON_OFFSET(SX2Actor, m_E4, 0xE4);
PON_OFFSET(SX2Actor, m_F0, 0xF0);
PON_OFFSET(SX2Actor, m_FC, 0xFC);
PON_OFFSET(SX2Actor, m_108, 0x108);
PON_OFFSET(SX2Actor, m_header, 0x144);
PON_OFFSET(SX2Actor, m_id, 0x14C);
PON_OFFSET(SX2Actor, m_eventTimes, 0x168);
PON_OFFSET(SX2Actor, m_aiHeader, 0x16C);
PON_OFFSET(SX2Actor, m_170, 0x170);
PON_OFFSET(SX2Actor, m_ai, 0x178);
PON_OFFSET(SX2Actor, m_matrices, 0x17C);
PON_OFFSET(SX2Actor, m_matrixBuffer, 0x180);
PON_OFFSET(SX2Actor, m_matrixBuffer2, 0x184);
PON_OFFSET(SX2Actor, m_zone, 0x1A0);
PON_OFFSET(SX2Actor, m_radius, 0x1AC);
PON_OFFSET(SX2Actor, m_lock, 0x3E0);
PON_OFFSET(SX2Actor, m_3E4, 0x3E4);
PON_OFFSET(SX2Actor, m_lockStore, 0x3E8);
PON_OFFSET(SX2Actor, m_childHead, 0x3EC);
PON_OFFSET(SX2Actor, m_childTail, 0x3F0);
PON_OFFSET(SX2Actor, m_owner, 0x3F4);
PON_OFFSET(SX2Actor, m_heldLeft, 0x41C);
PON_OFFSET(SX2Actor, m_heldRight, 0x420);
PON_OFFSET(SX2Actor, m_424, 0x424);
PON_OFFSET(SX2Actor, m_428, 0x428);
PON_OFFSET(SX2Actor, m_42C, 0x42C);
PON_OFFSET(SX2Actor, m_430, 0x430);
PON_OFFSET(SX2Actor, m_bulletFX, 0x438);
PON_OFFSET(SX2Actor, m_weaponFX, 0x43C);
PON_OFFSET(SX2Actor, m_inventory, 0x440);
PON_OFFSET(SX2Actor, m_controller, 0x468);
PON_OFFSET(SX2Actor, m_active, 0x498);
PON_OFFSET(SX2Actor, m_4AC, 0x4AC);
PON_OFFSET(SX2Actor, m_4B0, 0x4B0);
PON_OFFSET(SX2Actor, m_4B4, 0x4B4);
PON_OFFSET(SX2Actor, m_4B8, 0x4B8);
PON_OFFSET(SX2Actor, m_4BC, 0x4BC);
PON_OFFSET(SX2Actor, m_4C0, 0x4C0);
PON_OFFSET(SX2Actor, m_singleMatrixSet, 0x4CC);
// ---- end SX2Actor offsets ----
