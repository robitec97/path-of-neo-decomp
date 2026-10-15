// SX2AnimPlayerCallback.h - views of the objects SX2AnimPlayerCallback.cpp
// (Z:\M3\Code\Matrix\Shared\ActorSystem\SX2AnimPlayerCallback.cpp) uses.
//
// The actor (SX2Actor, 0x4EC bytes), its animation player (the SkAI /
// FightActorAI at actor +0x178, 0x880 bytes), its "aiheader" (+0x16C) and the
// other records are declared here only as far as this file reads or writes
// them; SX2Actor.h, Skeleton.h and AIHeader.h hold fuller views. Field names
// are descriptive (hypotheses) unless a comment gives evidence; m_XXX names
// are offsets whose meaning is unknown. See docs/findings/SX2AnimPlayerCallback.md.
#pragma once
#include <pon/pon.h>

#include "unknown/VectorMath.h"

struct SX2APCAI;
struct SX2APCActor;
struct SX2APCAIHeader;
struct SX2APCLevitateObject;

// The animation player's message handler (AI +0x5F0; 0x000B65AB for actors):
// command `cmd & 0xFF` (bits 8-15 a sub-command), parameters, a result in ST0.
typedef x87 (*SX2APCMessageFn)(u32 cmd, SX2APCAI* ai, f32* params);
// An item's message handler (actor +0x418; 0x000BADBB for every actor made by
// the creator 0x000B1110): 0 test, 1 fire, 2 stop, 3 reload check.
typedef x87 (*SX2APCItemFn)(s32 cmd, SX2APCActor* item, s32 arg);

// An "ActorHeaders" record (SX2Actor.h SX2ActorHeader, 0x64 bytes).
struct SX2APCModelFile {
    u8 m_00[0x40];
    void* m_model;             // 0x40: the loaded model (no model: no ragdoll)
};
struct SX2APCHeader {
    u32 m_flags;               // 0x00: 0x08 (command 0x51), 0x20 aim at the aiheader's +0x334 (command 0x91)
    u8 m_04[0x28 - 0x04];
    s32 m_category;            // 0x28: 1 riot shield, 0xD/0x11/0x13/0x17-0x19 weapons, 0x1E kept (SX2Actor.md)
    s32 m_type;                // 0x2C: 0x2D, 0x5C, 0xB0 (see the commands)
    u8 m_30[0x34 - 0x30];
    s32 m_maxHealth;           // 0x34: command 0x4D returns health * 100 / this
    u8 m_38[0x44 - 0x38];
    s32 m_soundKey;            // 0x44: key of the BodyImpactSounds2.bin records; low byte 0 / 6 (no focus bonus)
    SX2APCModelFile* m_model;  // 0x48
};
PON_OFFSET(SX2APCHeader, m_maxHealth, 0x34);
PON_OFFSET(SX2APCHeader, m_model, 0x48);

// Weapon statistics (WeaponStats.h, 0xF4 bytes each from 0x002EB714).
struct SX2APCWeaponStats {
    u8 m_00[0x30];
    s32 m_clipSize;            // 0x30: the clip's capacity (SX2Actor.md: cap +0x30)
    u8 m_34[0xD4 - 0x34];
    s32 m_pairable;            // 0xD4: a second one can be held beside it (SX2Actor.md)
};
PON_OFFSET(SX2APCWeaponStats, m_pairable, 0xD4);

// An item's weapon state (actor +0x43C, "weaponFX").
struct SX2APCRibbon;
struct SX2APCWeaponFX {
    u8 m_00[0x10];
    f32 m_10;                  // 0x10: > 0 while the weapon may fire (commands 0x11, 0x33/0x34)
    u8 m_14[0x9C - 0x14];
    s16 m_clip;                // 0x9C: rounds in the clip (SX2Actor.md)
    u8 m_9E[0x128 - 0x9E];
    SX2APCWeaponStats* m_stats;    // 0x128
    s32 m_12C;                 // 0x12C: set: no firing (command 0x11)
    SX2APCRibbon* m_ribbon;    // 0x130: "RibbonFX" record (0xE14 bytes, command 0xFD)
};
PON_OFFSET(SX2APCWeaponFX, m_stats, 0x128);
PON_OFFSET(SX2APCWeaponFX, m_ribbon, 0x130);
struct SX2APCRibbon {
    s32 m_a, m_b, m_c, m_d;    // 0x00: the command's parameters 0, 1, 3, 2
    s32 m_anim;                // 0x10: the AI's current animation id
};

// The FightAI (AI +0x864, AnimEd\FightAI.cpp) as far as used here.
struct SX2APCFightAI {
    u8 m_000[0x28];
    s32 m_28;                  // 0x028: health above it is reset (command 0x1E)
    u8 m_02C[0x75 - 0x2C];
    u8 m_75;                   // 0x075: 0 lets an AI pick up weapons (commands 6, 7)
    u8 m_076[0x80 - 0x76];
    s8 m_80;                   // 0x080: doubled into the AI's +0x2B4 (command 0xA)
    u8 m_081[0x90 - 0x81];
    s8 m_90, m_91;             // 0x090: delays (command 8)
    u8 m_092[0x3AC - 0x92];
    u8 m_3AC;                  // 0x3AC
    u8 m_3AD[0x3B0 - 0x3AD];
    u8 m_3B0;                  // 0x3B0
    u8 m_3B1[0x430 - 0x3B1];
    u32 m_430;                 // 0x430: animation ids or-ed in (command 0xA)
    // Reconstructed in FightAI.cpp (thiscall).
    s32 GetMoveParams(s32 move, f32* value, f32* b3, f32* b2out, u8 scaleByPlayer);     // 0x0005D31A (bool tested as a byte)
    void AdaptToDamage(s32 type);                                                       // 0x0005A6BD
};
PON_OFFSET(SX2APCFightAI, m_430, 0x430);

// A RIM trigger (0x88 bytes; SX2Actor.h SX2ActorTrigger).
struct SX2APCTrigger {
    u8 m_00[0x30];
    u32 m_flags;               // 0x30: 0x40000000 ends the list; (flags & 0xC0240) == 0x40040: an id trigger
    u8 m_34[0x38 - 0x34];
    Vec3 m_centre;             // 0x38
    u8 m_44[0x5C - 0x44];
    Plane* m_planes;           // 0x5C: the box (6 planes) or plane sides
    u8 m_60[0x64 - 0x60];
    s16 m_id;                  // 0x64
    u8 m_66[0x7A - 0x66];
    s16 m_subCount;            // 0x7A
    u8 m_7C[0x80 - 0x7C];
    SX2APCTrigger** m_sub;     // 0x80: triggers grouped under this one
    u8 m_84[0x88 - 0x84];
};
PON_SIZE(SX2APCTrigger, 0x88);
PON_OFFSET(SX2APCTrigger, m_sub, 0x80);
struct SX2APCZone {
    u8 m_00[0x34];
    s32 m_triggerCount;        // 0x34
    u8 m_38[0x6C - 0x38];
    SX2APCTrigger* m_triggers; // 0x6C
};
PON_OFFSET(SX2APCZone, m_triggers, 0x6C);

// The aiheader (AIHeader.h; actor +0x16C). Held items use the first part as
// their hold pose (SX2Actor.md).
class SX2APCAIHeader {
public:
    Mat4 m_pose;               // 0x000: held items: pose matrix
    s32 m_bone;                // 0x040: held items: the hold record's bone
    s32 m_prevBone;            // 0x044: the previous record's bone (< 0: none)
    f32 m_blend;               // 0x048: blend from the previous record (1: done)
    f32 m_blendStart;          // 0x04C
    f32 m_50;                  // 0x050
    Mat4* m_hold;              // 0x054: the hold record
    Mat4* m_prevHold;          // 0x058: the previous hold record
    void* m_brain;             // 0x05C
    u8 m_060[0x7C - 0x60];
    Vec3 m_7C;                 // 0x07C: a point (command 0x27)
    u8 m_088[0x90 - 0x88];
    s32 m_90, m_94;            // 0x090: states (5: command 0x27 tests more)
    u8 m_098[0xA8 - 0x98];
    s32 m_A8;                  // 0x0A8: set to 8-0x10 (commands 0x97, 0xBC-0xC3)
    u8 m_0AC[0xB0 - 0xAC];
    u32 m_B0;                  // 0x0B0: 0x8000 (commands 0xB, 0x1E, 0x27)
    u32 m_B4;                  // 0x0B4: bits 1, 2 set (commands 0x13, 0x14), 0x10000 tested (0x15)
    u8 m_0B8[0xD8 - 0xB8];
    u8 m_D8;                   // 0x0D8: & 0x32 (command 0x36)
    u8 m_0D9[0x1B4 - 0xD9];
    SX2APCActor* m_target;     // 0x1B4
    u8 m_1B8[0x1C0 - 0x1B8];
    Vec3 m_1C0;                // 0x1C0: a point (command 0x91)
    u8 m_1CC[0x1D8 - 0x1CC];
    SX2APCActor* m_attacker;   // 0x1D8: credited with the kill (CSX3Player::HandleCharacterDeath)
    u8 m_1DC[0x238 - 0x1DC];
    f32 m_238;                 // 0x238
    u8 m_23C[0x248 - 0x23C];
    f32 m_heading;             // 0x248: degrees (command 0x26)
    u8 m_24C[0x25C - 0x24C];
    Vec3 m_25C;                // 0x25C: copied to the AI's +0x1FC (command 0xDE)
    u8 m_268[0x2D4 - 0x268];
    u32 m_2D4;                 // 0x2D4: the marker's +0x60 (SX2Actor.md); 0x40000 tested (command 0x5E)
    u32 m_2D8;                 // 0x2D8: the marker's +0x64; 0x2000: no death RIM (command 0x1E)
    u8 m_2DC[0x32C - 0x2DC];
    s32 m_32C;                 // 0x32C: raised to 1-3 (commands 0x7E-0x80)
    u8 m_330[0x334 - 0x330];
    Vec3 m_334;                // 0x334: a point (command 0x91)
    // Reconstructed in AIHeader.cpp / SX2AI.cpp (thiscall).
    s32 PathNodeId();                                           // 0x0008458A
    bool NextPathNode();                                        // 0x0008459A
    void EnterMelee(SX2APCActor* target);                       // 0x0008D271
    bool TryMelee(SX2APCActor* target);                         // 0x0008D319
    void OnHurt(SX2APCActor* attacker, s32 damage, u32 how);    // 0x00091BCD
};
PON_OFFSET(SX2APCAIHeader, m_hold, 0x54);
PON_OFFSET(SX2APCAIHeader, m_7C, 0x7C);
PON_OFFSET(SX2APCAIHeader, m_target, 0x1B4);
PON_OFFSET(SX2APCAIHeader, m_attacker, 0x1D8);
PON_OFFSET(SX2APCAIHeader, m_25C, 0x25C);
PON_OFFSET(SX2APCAIHeader, m_32C, 0x32C);
PON_OFFSET(SX2APCAIHeader, m_334, 0x334);

// The current animation of an AI (AI +0x6D4).
struct SX2APCAnimDef {
    u8 m_00[2];
    s16 m_id;                  // 0x02
};
struct SX2APCAnimInst {
    u8 m_00[0x34];
    SX2APCAnimDef* m_def;      // 0x34
    u8 m_38[0x54 - 0x38];
    f32 m_frame;               // 0x54
};
// A skeleton bone record (AI +0x6EC, 0x7C bytes): the parent at +0x88 of the
// array (index + 1 based records, as the code addresses them).
struct SX2APCBone {
    u8 m_00[0x7C];
};

// A FightCom (actor +0x4A8): six 0x44-byte slots from +0x1C.
#pragma pack(push, 1)
struct SX2APCFightComSlot {
    s32 m_user;                // 0x00: 0 free
    u8 m_04[0x09 - 0x04];
    u8 m_used;                 // 0x09
    Vec3 m_pos;                // 0x0A (unaligned)
    u8 m_16[0x44 - 0x16];
};
#pragma pack(pop)
PON_SIZE(SX2APCFightComSlot, 0x44);
struct SX2APCFightCom {
    u8 m_00[0x1C];
    SX2APCFightComSlot m_slots[6];     // 0x1C
};

// Bodies remembered for a levitation launch (actor +0x4D4 / +0x4D8).
struct SX2APCLevBody {
    u8 m_00[0x44];
    void* m_44;                // 0x44: set when the body can be launched
};
struct SX2APCLevRef {
    u8 m_00[4];
    SX2APCLevBody* m_body;     // 0x04
};
struct SX2APCLevEntity {
    u8 m_00[0x80];
    SX2APCLevRef** m_ref;      // 0x80: *m_ref is a body reference (0, -1, -2: none)
};
struct SX2APCLevGroup {
    u8 m_00[0x38];
    s16 m_count;               // 0x38
    u8 m_3A[0x58 - 0x3A];
    SX2APCLevEntity** m_entities;  // 0x58
};

// The actor (SX2Actor.h, 0x4EC bytes).
class SX2APCActor {
public:
    u8 m_000[0x40];
    f32 m_matrix[12];          // 0x040: placement rows 0-2
    Vec3 m_placePos;           // 0x070: placement translation
    f32 m_07C;
    SX2APCActor* m_next;       // 0x080: list link (actors; held items from +0x3EC)
    u8 m_084[0x88 - 0x84];
    u32 m_flags;               // 0x088: 0x4 asleep, 0x10, 0x40, 0x2000000 (held items), 0x8000/0x1008000 (item fire),
                               //        0x10000 reload, 0x800000 / 0x40000000 (SX2Actor.md)
    u8 m_08C[0x94 - 0x8C];
    s32 m_94;                  // 0x094: -1 gone
    f32 m_time;                // 0x098: actor time
    u8 m_09C[0xCC - 0x9C];
    Vec3 m_pos;                // 0x0CC
    u8 m_0D8[0xF0 - 0xD8];
    Vec3 m_tracePoint;         // 0x0F0
    u8 m_0FC[0x144 - 0xFC];
    SX2APCHeader* m_header;    // 0x144
    u8 m_148[0x14C - 0x148];
    s32 m_id;                  // 0x14C: entity id
    u8 m_150[0x16C - 0x150];
    SX2APCAIHeader* m_aiHeader;    // 0x16C
    u8 m_170[0x178 - 0x170];
    SX2APCAI* m_ai;            // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    SX2APCZone* m_zone;        // 0x1A0
    u8 m_1A4[0x3C0 - 0x1A4];
    f32 m_health;              // 0x3C0
    u8 m_3C4[0x3D0 - 0x3C4];
    f32 m_focus;               // 0x3D0
    u8 m_3D4[0x3E0 - 0x3D4];
    u8* m_3E0;                 // 0x3E0: its +0xC is a point (commands 0x27, 0x91)
    u8 m_3E4[0x3EC - 0x3E4];
    SX2APCActor* m_items;      // 0x3EC: owned / held items (linked through +0x80)
    u8 m_3F0[0x3F4 - 0x3F0];
    SX2APCActor* m_owner;      // 0x3F4: an item's owner
    u8 m_3F8[0x404 - 0x3F8];
    void* m_floorMaterial;     // 0x404
    u8 m_408[0x40C - 0x408];
    Vec3 m_floorNormal;        // 0x40C
    SX2APCItemFn m_message;    // 0x418
    SX2APCActor* m_left;       // 0x41C: left-hand item
    SX2APCActor* m_right;      // 0x420: right-hand item
    u8 m_424[0x43C - 0x424];
    SX2APCWeaponFX* m_weaponFX;    // 0x43C
    void* m_inventory;         // 0x440
    u8 m_444[0x45C - 0x444];
    f32 m_lastPickUp;          // 0x45C: actor time of the last weapon pick-up
    u8 m_460[0x468 - 0x460];
    struct SX2APCController* m_controller;     // 0x468
    u8 m_46C[0x470 - 0x46C];
    SX2APCLevitateObject* m_levitate;  // 0x470
    u8 m_474;
    u8 m_fireLeft;             // 0x475: the next shot is the left-hand weapon's
    u8 m_476[0x478 - 0x476];
    s32 m_lastShotFrame;       // 0x478
    u8 m_47C;                  // 0x47C
    u8 m_47D[3];
    s32 m_480;                 // 0x480
    u8 m_484;                  // 0x484
    u8 m_485[3];
    s32 m_488;                 // 0x488: frames since the last shot (compared with 5 x 0x002EECB4)
    s32 m_48C;                 // 0x48C
    s32 m_490;                 // 0x490
    u8 m_494[0x4A8 - 0x494];
    SX2APCFightCom* m_fightCom;    // 0x4A8
    u8 m_4AC[0x4C0 - 0x4AC];
    u8 m_4C0;                  // 0x4C0: 0x40 on a floor (commands 0xA4, 0xB8, 0xB9)
    u8 m_4C1[0x4C8 - 0x4C1];
    u32 m_4C8;                 // 0x4C8: 4 levitating (player), 8
    u8 m_4CC[0x4D4 - 0x4CC];
    SX2APCLevGroup* m_levGroup;    // 0x4D4
    SX2APCLevEntity* m_levEntity;  // 0x4D8
    u8 m_4DC[0x4E4 - 0x4DC];
    f32 m_soundDistance;       // 0x4E4: sound distance multiplier
    u8 m_4E8[0x4EC - 0x4E8];

    // SX2Actor.cpp (thiscall).
    u8 IsPlayer();                                     // 0x000AF083
    u8 IsCloseAlly(SX2APCActor* other);                // 0x000AF515
    void RefillFocus();                                // 0x000AF0E5
    void ResetHealth();                                // 0x000B0F00
    void UseFocus(f32 amount);                         // 0x000B0F7D
    void AddFocus(f32 amount);                         // 0x000B2046
    void Hurt(f32 amount);                             // 0x000B3F36
    u8 GetHardpointMatrix(s32 id, Mat4* out, s32 flags);   // 0x000AF14C
};
PON_SIZE(SX2APCActor, 0x4EC);
PON_OFFSET(SX2APCActor, m_flags, 0x88);
PON_OFFSET(SX2APCActor, m_pos, 0xCC);
PON_OFFSET(SX2APCActor, m_header, 0x144);
PON_OFFSET(SX2APCActor, m_aiHeader, 0x16C);
PON_OFFSET(SX2APCActor, m_zone, 0x1A0);
PON_OFFSET(SX2APCActor, m_health, 0x3C0);
PON_OFFSET(SX2APCActor, m_message, 0x418);
PON_OFFSET(SX2APCActor, m_weaponFX, 0x43C);
PON_OFFSET(SX2APCActor, m_levitate, 0x470);
PON_OFFSET(SX2APCActor, m_lastShotFrame, 0x478);
PON_OFFSET(SX2APCActor, m_fightCom, 0x4A8);
PON_OFFSET(SX2APCActor, m_4C8, 0x4C8);
PON_OFFSET(SX2APCActor, m_soundDistance, 0x4E4);

struct SX2APCController {
    u8 m_00[0x40];
    void* m_40;                // 0x40: set: no ragdoll (command 0x95)
};

// The animation player (SkAI; the FightActorAI of actors, 0x880 bytes).
class SX2APCAI {
public:
    u8 m_000[0x20];
    Vec3 m_20;                 // 0x020: a direction (commands 0xF1, 0xF3)
    u8 m_02C[0x30 - 0x2C];
    Vec3 m_30;                 // 0x030: a position (commands 0xF1, 0xF3)
    u8 m_03C[0x40 - 0x3C];
    f32 m_matrix[12];          // 0x040: placement rows 0-2 (0x40 right, 0x50 up, 0x60 forward)
    Vec3 m_pos;                // 0x070: placement translation
    f32 m_07C;
    u8 m_080[0x1F8 - 0x80];
    s32 m_boneCount;           // 0x1F8: bones at or above it are mapped to their parents
    Vec3 m_1FC;                // 0x1FC
    u8 m_208[0x248 - 0x208];
    f32 m_248;                 // 0x248
    f32 m_24C;                 // 0x24C
    s32 m_250;                 // 0x250: 0 starts a ragdoll (SX2Actor.md: <= -5 blends it back)
    u8 m_254[0x264 - 0x254];
    f32 m_264;                 // 0x264: 0 (command 0xC)
    u8 m_268[0x298 - 0x268];
    f32 m_298;                 // 0x298
    SX2APCTrigger* m_trigger;  // 0x29C: command 0x2A
    u8 m_2A0[0x2A4 - 0x2A0];
    SX2APCTrigger* m_hitTrigger;   // 0x2A4: command 0x28
    f32 m_2A8;                 // 0x2A8
    u8 m_2AC[0x2B0 - 0x2AC];
    f32 m_2B0;                 // 0x2B0
    f32 m_2B4;                 // 0x2B4
    u8 m_2B8[0x41C - 0x2B8];
    SX2APCActor* m_actor;      // 0x41C
    u8 m_420[0x5D4 - 0x420];
    u32 m_5D4;                 // 0x5D4: 0x4 has a target (+0x660), 0x200, 0x400000 dead
    u32 m_5D8;                 // 0x5D8: 0x200 / 0x8000; 0x20000-0x800000 and 0x4000 hands (SX2Actor.md);
                               //        0x2000000 in a trigger
    u32 m_5DC;                 // 0x5DC
    u8 m_5E0[0x5E8 - 0x5E0];
    s32 m_holdRow;             // 0x5E8: the header's +0x30 (SX2Actor.md): row of the keyed records
    u8 m_5EC[0x5F0 - 0x5EC];
    SX2APCMessageFn m_message; // 0x5F0
    u8 m_5F4[0x5F8 - 0x5F4];
    u32 m_5F8;                 // 0x5F8
    u8 m_5FC[0x650 - 0x5FC];
    SX2APCAI* m_650;           // 0x650
    u8 m_654[0x660 - 0x654];
    SX2APCAI* m_target;        // 0x660
    SX2APCAI* m_664;           // 0x664
    SX2APCAI* m_668;           // 0x668
    u8 m_66C[0x680 - 0x66C];
    SX2APCAI* m_chainNext;     // 0x680
    SX2APCAI* m_chainParent;   // 0x684
    SX2APCAI* m_688;           // 0x688
    u8 m_68C[0x6D4 - 0x68C];
    SX2APCAnimInst* m_anim;    // 0x6D4
    u8 m_6D8[0x6E0 - 0x6D8];
    s32 m_hitAnim;             // 0x6E0: animation id when last hurt
    s32 m_hitFrame;            // 0x6E4: its frame
    void* m_6E8;               // 0x6E8: passed to sound and hit effects (an animation instance)
    SX2APCBone* m_bones;       // 0x6EC
    u8 m_6F0[0x754 - 0x6F0];
    Vec3 m_points[14];         // 0x754: body points
    u8 m_7FC[0x864 - 0x7FC];
    SX2APCFightAI* m_fightAI;  // 0x864
    s32 m_hitMove;             // 0x868: last hit taken: move
    f32 m_86C;                 // 0x86C
    f32 m_hitDamage;           // 0x870: its damage
    s32 m_hitBy;               // 0x874: the attacker's entity id (-1 none)
    f32 m_878;                 // 0x878: a game time (commands 5, 8)
    s32 m_87C;                 // 0x87C: frame of the last 0x20152326 RIM (command 0xF6)

    // AnimEd\Skeleton.cpp (thiscall).
    void AddSound(s32 handle, s32 type);                   // 0x0007AE65
    u32 ActiveAnimFlags();                                 // 0x0006C038
    void Unchain();                                        // 0x0006D51F
    void TurnDegrees(f32 degrees);                         // 0x0006ACDD
    x87 MoveDamage(s32 move, f32 scale, s32* kind);        // 0x000696CB
    x87 TakeHit(f32 damage, SX2APCAI* attacker, s32 move); // 0x000697FE
    bool GetHardpointMatrix(s32 id, Mat4* out, u8 flags);  // 0x0006FBDE
    bool GetHardpointPos(s32 id, Vec3* out, u8 flags);     // 0x0006FD17
    SX2APCAI* FindTarget(const void* query, SX2APCAI* only);   // 0x00070144
    void FindKeyedRecord(s32 row, Mat4** where, s32* value, s32 key);  // 0x0006DC04
    void* StartAction(s32 id, s32 variant, u8 unchain, u8 checked);    // 0x0008016C
};
PON_SIZE(SX2APCAI, 0x880);
PON_OFFSET(SX2APCAI, m_boneCount, 0x1F8);
PON_OFFSET(SX2APCAI, m_250, 0x250);
PON_OFFSET(SX2APCAI, m_2B4, 0x2B4);
PON_OFFSET(SX2APCAI, m_actor, 0x41C);
PON_OFFSET(SX2APCAI, m_5D4, 0x5D4);
PON_OFFSET(SX2APCAI, m_message, 0x5F0);
PON_OFFSET(SX2APCAI, m_target, 0x660);
PON_OFFSET(SX2APCAI, m_chainNext, 0x680);
PON_OFFSET(SX2APCAI, m_anim, 0x6D4);
PON_OFFSET(SX2APCAI, m_points, 0x754);
PON_OFFSET(SX2APCAI, m_fightAI, 0x864);
PON_OFFSET(SX2APCAI, m_87C, 0x87C);

// The query of SkAI_FindTarget (0x00070144) built by command 0x71 (0x2C bytes).
struct SX2APCTargetQuery {
    s16 m_00;                  // 0x00
    s16 m_02;                  // 0x02: bit 2 lets a chained AI search
    f32 m_04;                  // 0x04
    f32 m_rangeSq;             // 0x08
    f32 m_angle;               // 0x0C
    f32 m_10, m_14, m_18, m_1C, m_20;  // 0x10
    s32 m_24, m_28;            // 0x24
};
PON_SIZE(SX2APCTargetQuery, 0x2C);

// ---- attachments (0x000BAF00-0x000BB380) ------------------------------------
// A background object attached to an actor's hardpoint (RIM commands
// RimBg_AttachToActorPart / RimBg_AttachToHeldPart): 32 records at 0x00307130.
struct SX2APCBgObjectFlags {
    u8 m_00[0xC];
    u32 m_flags;               // 0x0C: 0x200000 while attached
};
struct SX2APCBgObjectInfo {
    u8 m_00[0x4C];
    SX2APCBgObjectFlags* m_4C; // 0x4C
};
struct SX2APCBgObject {
    Mat4 m_matrix;             // 0x00
    Vec3 m_pos;                // 0x40
    u8 m_4C[0x50 - 0x4C];
    u32 m_flags;               // 0x50: 0x80 the owner is asleep
    u8 m_54[0x64 - 0x54];
    SX2APCBgObjectInfo* m_info;    // 0x64
};
PON_OFFSET(SX2APCBgObject, m_info, 0x64);
struct SX2APCLevelSector {
    u32 m_flags;               // 0x00: 0x80000 dirty
};
struct SX2Attachment {
    u32 m_flags;               // 0x00: 1 keep the sector flags, 2 keep the object's own position
    s32 m_hardpoint;           // 0x04: -1 free
    SX2APCBgObject* m_object;  // 0x08
    SX2APCActor* m_actor;      // 0x0C
    Mat4 m_offset;             // 0x10: object relative to the hardpoint
    u8 m_active;               // 0x50
    u8 m_useOffset;            // 0x51
    u8 m_52[2];

    void Update();             // 0x000BAF00
};
PON_SIZE(SX2Attachment, 0x54);
PON_OFFSET(SX2Attachment, m_active, 0x50);

// The part (hardpoint) of an actor a background object is attached to
// (gameRimExeBgObj.cpp RimBgPart: thiscall, the hardpoint id first).
struct SX2ActorPart {
    s32 m_hardpoint;           // 0x00

    void Detach(SX2APCBgObject* obj, SX2APCActor* actor);                        // 0x000BB230
    void Attach(SX2APCBgObject* obj, SX2APCActor* actor, u8 noOffset, u8 flags);  // 0x000BB380
};

// A Vec3 and w (0x000BAED0, used by SG_Shader_Skeleton.cpp).
struct SX2APCVec4 {
    f32 x, y, z, w;
    SX2APCVec4* Set(const Vec3* v, f32 w);    // 0x000BAED0
};
