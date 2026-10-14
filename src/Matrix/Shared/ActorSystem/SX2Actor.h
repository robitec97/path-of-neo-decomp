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
struct SX2Light;
struct SX2ActorMaterial;
struct SX2ActorMaterialEntry;
struct SX2ActorCollide;
struct SX2ActorFightCom;
// Something the actor owns at +0x470, deleted through its virtual destructor (slot 0).
struct SX2ActorOwned470 {
    virtual void Delete(s32 flags);
};

// One slot of a light set-up (0x40 bytes); slot 0 is the ambient colour. The
// actor holds eight (+0x1B8): four lights, then the shadow lights.
struct SX2LightSlot {
    u32 m_type;                // 0x00: 3 ambient; 1 light, | 0x10 directional, 8 spot, 4 point
    u8 m_04[0x10 - 0x4];
    Vec3 m_pos;                // 0x10
    Vec3 m_dir;                // 0x1C
    f32 m_colour[4];           // 0x28
    SX2Light* m_light;         // 0x38
    u8 m_3C[4];
};
PON_SIZE(SX2LightSlot, 0x40);

// A model file of an actor header record (name first; +0x40 the loaded model).
// A hardpoint of a model (0x94 bytes): id and its matrix in model space.
struct SX2ActorHardpoint {
    s32 m_id;                  // 0x00
    u32 m_04;
    Mat4 m_matrix;             // 0x08
    u8 m_48[0x94 - 0x48];
};
PON_SIZE(SX2ActorHardpoint, 0x94);
struct SX2ActorModelData {
    u8 m_00[0x3C];
    u32* m_3C;                 // 0x3C: extra matrix count
    u16 m_hardpointCount;      // 0x40
    u8 m_42[2];
    SX2ActorHardpoint* m_hardpoints;   // 0x44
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
    void (*m_onCreate)(struct SX2ActorGamePointers* gp, SX2Actor* actor);   // 0x24: called by the creator (0x000B1110); 0 on load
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
    Mat4 m_matrix;             // 0x0C: the actor's placement
    s32 m_type;                // 0x4C: "ActorHeaders" index
    s16 m_zone;                // 0x50
    u16 m_52;
    u32 m_flags;               // 0x54: 1 spawned only when forced, 2 a held item of the marker before,
                               //       4 spawned, 8 no squad brain
    s32 m_id;                  // 0x58: entity id of a named marker
    s32 m_route;               // 0x5C: route planned for a named actor (>= 0)
    u32 m_60, m_64;            // 0x60: copied to the aiheader +0x2D4 / +0x2D8; m_64 0x4000 starts action 0x4048
    char m_name[0x14];         // 0x68: empty for held items
    s32 m_handle;              // 0x7C: copied to the actor (+0x494)
    s32 m_squad;               // 0x80: -1 none
    s32 m_faction;             // 0x84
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
    u8 m_70[0xE0 - 0x70];
    u32 m_ambient;             // 0xE0: ambient colour (bytes) of actors when flag 0x4000 is set
};
PON_OFFSET(SX2ActorZone, m_ambient, 0xE0);

// The "aiheader" (AIHeader.h) and its brain (SX3AIBrain) as far as used here.
class SX2ActorBrain {
public:
    u8 IsCloseAlly(SX2ActorBrain* other);      // 0x0009C312 (SX3AIBrain::IsCloseAlly)
    u8 IsAlly(SX2ActorBrain* other);           // 0x0009C298 (SX3AIBrain::IsAlly)
    u8 Hates(SX2ActorBrain* other);            // 0x0009C2D5 (SX3AIBrain::Hates)
    u8 m_000[0x98];
    s32 m_98;                  // 0x098: 3 (hypothesis: alert) turns towards near bullets
    u8 m_09C[0x330 - 0x9C];
    u32 m_330;                 // 0x330: 0x4000 turns towards near bullets
    u8 m_334[0x33C - 0x334];
    u8 m_33C;                  // 0x33C
    u8 m_33D[0x6CC - 0x33D];
    void* m_6CC;               // 0x6CC: cleared with +0x6D0
    SX2Actor* m_6D0;           // 0x6D0: an actor the brain is busy with (forgotten when it is freed)
    u8 m_6D4[0x6DA - 0x6D4];
    u8 m_6DA;                  // 0x6DA
};
PON_OFFSET(SX2ActorBrain, m_330, 0x330);
struct SX2ActorAIHeader {
    void OnAttacked(SX2Actor* attacker, s32 unused);       // 0x0008D61F (SX2AIHeader::OnAttacked)
    void OnHurt(SX2Actor* attacker, s32 damage, u32 how);  // 0x00091BCD (SX2AIHeader::OnHurt)
    u8 m_00[0x40];             // 0x000: held items: a pose matrix (from the hold record or identity)
    u32 m_40;                  // 0x040: the hold record's value
    u32 m_44;                  // 0x044: copy of m_40
    f32 m_48;                  // 0x048: held items: raised by the owner's ChainMax238, at most 1
    f32 m_4C;                  // 0x04C: 0 when an item is picked up (0x000B5B63)
    f32 m_50;                  // 0x050: 0.1 when an item is picked up
    Mat4* m_holdRecord;        // 0x054: the hold record (SkAI_FindKeyedRecord)
    Mat4* m_58;                // 0x058: copy of m_holdRecord
    SX2ActorBrain* m_brain;    // 0x5C
    u8 m_60[0xB0 - 0x60];
    u32 m_B0;                  // 0x0B0: bit 0 set for actors created with noLift; 0x2000 no trigger tests
    u8 m_B4[0xB8 - 0xB4];
    u32 m_B8;                  // 0x0B8: 0x80010: no trigger handling at all
    u8 m_BC[0xDC - 0xBC];
    s32 m_DC;                  // 0x0DC: count of the 8-byte records at +0xE0 (actor first)
    u8 m_E0[0x1B4 - 0xE0];
    SX2Actor* m_1B4;           // 0x1B4: the flight partner (debug flight mode)
    u8 m_1B8[0x1C0 - 0x1B8];
    Vec3 m_lookPoint;          // 0x1C0
    u8 m_1CC[0x1D8 - 0x1CC];
    SX2Actor* m_lastAttacker;  // 0x1D8: the shooter of the last bullet that hit
    u8 m_1DC[0x2D4 - 0x1DC];
    u32 m_2D4;                 // 0x2D4: the marker's +0x60; 0x80000 for inactive spawns (no flushing)
    u32 m_2D8;                 // 0x2D8: the marker's +0x64
};
PON_OFFSET(SX2ActorAIHeader, m_2D4, 0x2D4);
PON_OFFSET(SX2ActorAIHeader, m_B0, 0xB0);
// FightAI (AnimEd\FightAI.h) as far as used here; +0x10 is the stats block the
// actor hands out (0x000AF102).
struct SX2ActorFightStats {
    u8 m_00[0x18];
    s32 m_maxHealth;           // 0x18 (FightAI +0x28)
    s32 m_safeFall;            // 0x1C (FightAI +0x2C): falls up to this height do not hurt
    s32 m_deadlyFall;          // 0x20 (FightAI +0x30): falls beyond this height kill
    u8 m_24[0x44 - 0x24];
    s8 m_dodge;                // 0x44 (FightAI +0x54): percent of bullets dodged while the AI flag 0x1000000 is set
    u8 m_45[0x4A - 0x45];
    s16 m_4A;                  // 0x4A (FightAI +0x5A): the player's speed in percent (hypothesis)
    s16 m_4C;                  // 0x4C: its percentage while the AI flag 0x100 is set
    u8 m_4E[0x50 - 0x4E];
    s8 m_capLoss;              // 0x50 (FightAI +0x60): percent of the damage the health cap loses
    s8 m_capFloor;             // 0x51: lowest cap, percent of the maximum health
    u8 m_52[0x56 - 0x52];
    s16 m_capShare;            // 0x56: the cap drops once the health is at most this percent of it
    u8 m_58[0x65 - 0x58];
    u8 m_65;                   // 0x65 (FightAI +0x75): may take a second weapon
    u8 m_66[0xA8 - 0x66];
    s16 m_focusCost;           // 0xA8 (FightAI +0xB8): focus needed (x 0.001) to start using it
    s8 m_focusRegenBelow;      // 0xAA: the focus regenerates while below this
    s8 m_focusRegen;           // 0xAB: per frame (times the frame scale)
    u8 m_AC;
    s8 m_focusPerHit;          // 0xAD: focus gained per hit taken (a third for the player)
    s8 m_focusDrainScale;      // 0xAE (FightAI +0xBE)
    s8 m_focusDrain4000;       // 0xAF: drain while the AI flag 0x4000 is set
    s8 m_focusDrain800;        // 0xB0: ... 0x800
    s8 m_focusDrainAnim;       // 0xB1: ... during the animations 0x1E76 / 0x1E81 / 0x1E89
    s8 m_focusDrain;           // 0xB2: otherwise
    s8 m_focusDrain1000000;    // 0xB3: ... 0x1000000
    u8 m_B4[0x38C - 0xB4];
    SX2ActorAI* m_moveTarget;  // 0x38C (FightAI +0x39C): the AI the current move targets
    u8 m_390[0x414 - 0x390];
    f32 m_fallStart;           // 0x414 (FightAI +0x424): height of the last ground contact (0: none)
};
PON_OFFSET(SX2ActorFightStats, m_fallStart, 0x414);
class SX2ActorFightAI {
public:
    void ApplyMood();                          // 0x0005A932
    u8 m_00[0x10];
    SX2ActorFightStats m_stats;    // 0x10
};
PON_OFFSET(SX2ActorFightAI, m_stats.m_focusCost, 0xB8);
class SX2ActorLTF {
public:
    void Release();                            // 0x00066BA6 (LTFFile::Release)
};

// The AI's current animation (+0x6D4) as far as used here.
struct SX2ActorAnimState {
    u8 m_00[0x34];
    struct SX2ActorAnimInfo {
        u16 m_00;
        u16 m_id;              // 0x02
    }* m_info;                 // 0x34
};

// The actor's 0x880-byte object at +0x178 (as far as used here).
// The action player (AnimEd\Skeleton.cpp's SkAI) as far as used here.
struct SX2ActorAI {
    u8 SetAction(s32 action, s32 a2, s32 a3, s32 a4);  // 0x0008016C
    u8 PlayAction(s32 a1, s32 a2, s32 a3, s32 a4);     // 0x0008000B
    void StartAction();                                // 0x00080A50
    u8 GetHardpointMatrix(s32 id, Mat4* out, s32 flags);   // 0x0006FBDE (SkAI)
    u8 GetHardpointPos(s32 id, Vec3* out, s32 flags);      // 0x0006FD17 (SkAI)
    void Reset();                                      // 0x0006FA58 (SkAI_Reset)
    u32 ActiveAnimFlags();                             // 0x0006C038 (SkAI_ActiveAnimFlags)
    void UpdateSkeleton(u8 smooth, s32 lod);           // 0x000760AD (SkAI_UpdateSkeleton)
    void PlayEffect(s32 id, f32 a, f32 b);             // 0x00080328
    void MoveBy(const Vec3* d);                        // 0x0006AFF0 (SkAI_MoveBy)
    x87 TakeHit(f32 damage, SX2ActorAI* attacker, s32 move);   // 0x000697FE (SkAI_TakeHit)
    // The constructor (0x0007AC8F, AnimEd): skeleton, the header's name and model.
    SX2ActorAI(void* skeleton, const char* name, SX2ActorModelData* model, u8 a4);
    ~SX2ActorAI();                                     // 0x0007ADF3
    void SetFightMoodForClass(u32 actorClass);         // 0x0005E7DF (FightActorAI)
    u8 m_000[0x30];
    Vec3 m_30;                 // 0x030: moved with the actor
    u8 m_03C[0x40 - 0x3C];
    union {
        Mat4 m_matrix;         // 0x040: placement
        struct {
            u8 m_040[0x30];
            Vec3 m_pos;        // 0x070: placement translation
        };
    };
    u8 m_080[0x208 - 0x80];
    Vec3 m_208;                // 0x208: turned to follow a slope (0x000AFEA3)
    Vec3 m_target;             // 0x214
    u8 m_220[0x250 - 0x220];
    s32 m_250;                 // 0x250: <= -5 blends a ragdoll back (frames)
    u8 m_254[0x2BC - 0x254];
    f32 m_2BC;                 // 0x2BC: (hypothesis: distance to the player) actors far away are flushed first
    u8 m_2C0[0x2C4 - 0x2C0];
    Vec3 m_2C4;                // 0x2C4: offset of the actor's position (and trace point +0xF0) from the placement
    Vec3 m_2D0;                // 0x2D0: second trace point (+0xFC), in placement space
    u8 m_2DC[0x2E8 - 0x2DC];
    f32 m_height;              // 0x2E8: added to the trace point of a held actor
    u8 m_2EC[0x35C - 0x2EC];
    f32 m_35C;                 // 0x35C: height the fall started from (hypothesis)
    u8 m_360[0x368 - 0x360];
    Vec3 m_wallNormal;         // 0x368: the controller's last wall hit
    Vec3 m_wallPosition;       // 0x374
    s32 m_380;                 // 0x380: action kind (0x002858D0 index)
    u8 m_384[0x414 - 0x384];
    s32 m_animTask;            // 0x414: animation task requested by the AI (0 none)
    f32 m_animTaskTime;        // 0x418
    SX2Actor* m_actor;         // 0x41C
    struct SX2ActorBoneMap {
        u8 m_00[0x70];
        s32 m_points[14];      // 0x70: point of each body point (into m_5B8)
    }* m_boneMap;              // 0x420
    u8 m_424[0x5B8 - 0x424];
    struct SX2ActorPointSet {
        u8 m_00[0x20];
        Vec3* m_points;        // 0x20
    }* m_5B8;                  // 0x5B8: body points of the model (else the skeleton's bones +0x6EC)
    u8 m_5BC[0x5D4 - 0x5BC];
    u32 m_flags5D4;            // 0x5D4: 0x400200: triggers test the position (+0xCC) instead of +0xF0
    u32 m_flags5D8;            // 0x5D8: 0x40000000 moves on its own in a chain; 0x2000000 in a trigger
    u8 m_5DC[0x5E0 - 0x5DC];
    u32 m_buttons;             // 0x5E0: the actor's buttons (+0xA0) of this frame
    u32 m_padWord;             // 0x5E4: the actor's +0xAC
    u32 m_5E8;                 // 0x5E8: the header's +0x30
    u8 m_5EC[0x5F0 - 0x5EC];
    x87 (*m_event)(s32 event, SX2ActorAI* ai, s32 a3);   // 0x5F0: event callback (0x23 on inventory purge)
    u8 m_5F4[0x5F8 - 0x5F4];
    u32 m_flags5F8;            // 0x5F8: 0x8000: the skeleton is updated without the draw preparation
    u8 m_5FC[0x608 - 0x5FC];
    s32 m_608[3];              // 0x608: clamped by SetPosition (0x00056D97)
    u8 m_614[0x660 - 0x614];
    SX2ActorAI* m_660;         // 0x660: AIs this one follows (targets); dropped when their actor gets flag 4
    SX2ActorAI* m_664;
    SX2ActorAI* m_668;
    u8 m_66C[0x674 - 0x66C];
    SX2ActorAI* m_674;
    u8 m_678[0x680 - 0x678];
    SX2ActorAI* m_chainNext;   // 0x680: AIs moved with this one
    SX2ActorAI* m_chainParent; // 0x684
    u8 m_688[0x6D4 - 0x688];
    struct SX2ActorAnimState* m_6D4;   // 0x6D4: current animation (its +0x34 -> +2 the anim id)
    u8 m_6D8[0x6E0 - 0x6D8];
    u32 m_6E0;                 // 0x6E0: cleared when the health changes
    u8 m_6E4[0x6EC - 0x6E4];
    u32* m_matrixCounts;       // 0x6EC: [0] skinned, [1] single
    u8 m_6F0[0x73C - 0x6F0];
    Vec3 m_73C;                // 0x73C
    u8 m_748[0x754 - 0x748];
    Vec3 m_bones[14];          // 0x754: body points (the hit capsules are built from them)
    u8 m_7FC[0x864 - 0x7FC];
    SX2ActorFightAI* m_fightAI;    // 0x864
    u8 m_868[0x880 - 0x868];
};
PON_SIZE(SX2ActorAI, 0x880);
PON_OFFSET(SX2ActorAI, m_boneMap, 0x420);
PON_OFFSET(SX2ActorAI, m_5B8, 0x5B8);
PON_OFFSET(SX2ActorAI, m_5E8, 0x5E8);
PON_OFFSET(SX2ActorAI, m_buttons, 0x5E0);
PON_OFFSET(SX2ActorAI, m_660, 0x660);
PON_OFFSET(SX2ActorAI, m_674, 0x674);
PON_OFFSET(SX2ActorAI, m_matrix, 0x40);
PON_OFFSET(SX2ActorAI, m_pos, 0x70);
PON_OFFSET(SX2ActorAI, m_250, 0x250);
PON_OFFSET(SX2ActorAI, m_2C4, 0x2C4);
PON_OFFSET(SX2ActorAI, m_35C, 0x35C);
PON_OFFSET(SX2ActorAI, m_380, 0x380);
PON_OFFSET(SX2ActorAI, m_animTask, 0x414);
PON_OFFSET(SX2ActorAI, m_6D4, 0x6D4);
PON_OFFSET(SX2ActorAI, m_fightAI, 0x864);
PON_OFFSET(SX2ActorAI, m_target, 0x214);
PON_OFFSET(SX2ActorAI, m_actor, 0x41C);
PON_OFFSET(SX2ActorAI, m_event, 0x5F0);
PON_OFFSET(SX2ActorAI, m_chainParent, 0x684);
PON_OFFSET(SX2ActorAI, m_bones, 0x754);

// The character controller (havok\SX2CharacterController.cpp).
class SX2ActorController {
public:
    void SetPositionFromActor();               // 0x000FCF5A
    u8 IsRagdollIdle();                        // 0x000FC9BB
    void GetRagdollPosition(Vec3* out);        // 0x000FD6C0
    u8 m_00[0x40];
    void* m_40;                // 0x40: set while the controller is in the world (hypothesis)
};

// The weapon inventory (unknown/Inventory.h) as far as used here.
class SX2ActorInventory {
public:
    SX2Actor* GetItem(SX2Actor* owner, s32 slot, u8 right);                             // 0x0003B089
    u8 Find(SX2Actor* item, s32* slot, s32* hand);                                       // 0x0003B0E9
    BOOL CanPairWith(s32 slot, SX2Actor* item);                                          // 0x0003B167
    s32 SetAtNextEmptySlot(SX2Actor* owner, SX2Actor* item, u8 useSpare);                // 0x0003B1C0
    u8 RemoveItem(SX2Actor* owner, SX2Actor* item, u8 reselect, u8 drop, u8 keepPair);  // 0x0003B4D0
    u8 m_00[0x28];
    s32 m_count;               // 0x28: right-hand items in slots 0-2
    u8 m_2C[0x30 - 0x2C];
    u8 m_30;                   // 0x30: set when a traded-in weapon should be wielded (0x000B5B63)
    u8 m_31[0x34 - 0x31];
};
PON_SIZE(SX2ActorInventory, 0x34);

// "bulletFX" (0x74 bytes, WeaponStats.h BulletFX).
class SX2ActorEmitter;
struct SX2ActorFXLink {            // a record that points back at the FX (+0x0C: -1 once released)
    u8 m_00[0x0C];
    s32 m_0C;
};
struct SX2ActorBulletFX {
    SX2ActorEmitter* m_trail[2];   // 0x00: stopped at once
    SX2ActorEmitter* m_glow[2];    // 0x08: stopped to fade out
    s32 m_10;                  // 0x10: sound handle (-1 none)
    u8 m_14[0x36 - 0x14];
    s16 m_36;                  // 0x36: 6 gives the player focus for hits on enemies
    u8 m_38[0x3C - 0x38];
    Vec3 m_hitPos;             // 0x3C: where it hit an actor
    u8 m_48[0x60 - 0x48];
    u32 m_flags60;             // 0x60: 0xC no actor hits; 0x40 stopped by a riot shield
    u8 m_64[0x68 - 0x64];
    u8* m_stats;               // 0x68: the weapon stats record (0xF4 bytes) of the shot
    u8 m_6C[0x70 - 0x6C];
    SX2ActorFXLink* m_70;      // 0x70: freed with the FX
};
PON_SIZE(SX2ActorBulletFX, 0x74);
// The weapon / grenade stats records (WeaponStats.h).
struct SX2ActorWeaponStats {
    u8 m_00[0x2C];
    s32 m_2C;                  // 0x2C: 3 for throwables other than 0xB0, else 1
    s32 m_30;                  // 0x30
    u8 m_34[0xCC - 0x34];
    s16 m_CC;                  // 0xCC
    u8 m_CE[0xD4 - 0xCE];
    s32 m_D4;                  // 0xD4: may be held with a second weapon (dual wielding, hypothesis)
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
    s16 m_effects[(0x4A - 0x18) / 2];  // 0x18: effect ids, -1 ends the list (one emitter each at +0xA8)
    s16 m_4A, m_4C, m_4E, m_50;    // 0x4A: -1
    u8 m_052[0x54 - 0x52];
    s16 m_54, m_56, m_58, m_5A, m_5C, m_5E;  // 0x54: -1
    s32 m_60;                  // 0x60: sound handle (-1 none)
    SX2ActorEmitter* m_emitters[12];   // 0x64
    u16 m_soundFlags;          // 0x94: 8 stop the sound on release, 4 its kind 2 (else 1)
    u8 m_096[2];
    f32 m_98;                  // 0x98: 300 when the weapon falls out of the world
    s16 m_ammo;                // 0x9C: the stats' +0x30
    s16 m_9E;                  // 0x9E: the stats' +0x2C
    f32 m_A0;                  // 0xA0: -1
    u8 m_0A4[0xA8 - 0xA4];
    SX2ActorEmitter* m_effectEmitters[0x18];   // 0xA8: of m_effects
    SX2ActorEmitter* m_emitters108[4]; // 0x108
    u8 m_118[0x11C - 0x118];
    s16 m_11C;                 // 0x11C: 0
    s16 m_11E, m_120;          // 0x11E: 1
    u8 m_122[0x126 - 0x122];
    s16 m_126;                 // 0x126: the stats' +0xCC
    SX2ActorWeaponStats* m_weaponStats;    // 0x128
    SX2ActorGrenadeStats* m_grenadeStats;  // 0x12C
    SX2ActorFXLink* m_130;     // 0x130: freed with the FX
    u8 m_134[0x174 - 0x134];
    SX2ActorEmitter* m_174;    // 0x174
    SX2ActorEmitter* m_178;    // 0x178
};
PON_SIZE(SX2ActorWeaponFX, 0x17C);
PON_OFFSET(SX2ActorWeaponFX, m_effectEmitters, 0xA8);
PON_OFFSET(SX2ActorWeaponFX, m_130, 0x130);

struct SX2ActorLock {
    u8 m_00[0x08];
    SX2Actor* m_target;        // 0x08: the locked-on actor
    u8 m_0C[0x60 - 0x0C];
    f32 m_60;                  // 0x60: < 0 stops the owner's bullets hitting actors
    u8 m_64[0x6C - 0x64];
    u32 m_6C;                  // 0x6C: the tie-up's argument
};

struct SX2Actor {
    u8 IsPlayer();                                         // 0x000AF083
    u32 Button20();                                        // 0x000AF095
    u8 BrainFlag33C();                                     // 0x000AF0A2
    void RefillFocus();                                    // 0x000AF0E5
    SX2ActorFightStats* FightStats();                      // 0x000AF102
    SX2ActorHardpoint* FindHardpoint(s32 id);              // 0x000AF112
    u8 GetHardpointMatrix(s32 id, Mat4* out, s32 flags);   // 0x000AF14C
    u8 GetHardpointPos(s32 id, Vec3* out, s32 flags);      // 0x000AF258
    u8 HasGun();                                           // 0x000AF374
    void SetLTF(SX2ActorLTF* ltf);                         // 0x000AF4A7
    u8 RequestAnimTask(s32 task, f32 time);                // 0x000AF4C3
    u8 IsCloseAlly(SX2Actor* other);                       // 0x000AF515
    void ApplyMood();                                      // 0x000AF54C
    void ResetHealth();                                    // 0x000B0F00
    void AddHealth(f32 amount);                            // 0x000B0F2A
    void UseFocus(f32 amount);                             // 0x000B0F7D
    void DrainFocus();                                     // 0x000B0FC2
    u8 IsFocusRecovering();                                // 0x000B10D5
    void AddFocus(f32 amount);                             // 0x000B2046
    void RegenFocus();                                     // 0x000B20BA
    void Hurt(f32 amount);                                 // 0x000B3F36
    void ChangeHealth(f32 delta);                          // 0x000B4C89
    // The compiler-generated copy (out of line in ScripterCams.cpp as ScriptActor::operator=).
    SX2Actor& operator=(const SX2Actor& other);            // 0x00039697

    // ---- SX2Actor fields (generated) ----
    Mat4 m_reflection;   // floor reflection (y mirrored about the floor height; drawFlags 1)
    Mat4 m_world;   // world matrix; its translation (+0x70) is the position
    SX2Actor* m_next;   // next actor of the list at gamepointers +0x14C
    SX2Actor* m_prev;   // previous actor of the list
    u32 m_flags;   // 8 in the second list (gamepointers +0x150), 0x400 holds an item (+0x41C/+0x420)
    u32 m_drawFlags;   // 0x20 prepared this frame, 2 / 4 detail choice (hypothesis), 0x100 not drawn, 0x200 from the owner, 0x400 fading
    u32 m_90;   // cleared by the marker spawn
    s32 m_94;   // set to 100 when positive on a change of owner; -1 = not a projectile
    f32 m_98;   // -1.0 when flushed (with +0x94 = -1)
    u32 m_9C;   // the buttons before this frame's update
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
    u8 m_pad114[0x120 - 0x114];
    Vec3 m_centre;   // bounding centre (lights are gathered 20 above it)
    f32 m_12C;
    f32 m_viewDepth;   // depth in front of the camera (the owner's for held actors, else 1e8)
    f32 m_distanceFade;   // 0.5-1: lowered by 0.125 per frame inside 120 (0x002D4B20)
    f32 m_fadeFrames;   // frames left of the fade
    f32 m_fade;
    f32 m_fadeTarget;
    SX2ActorHeader* m_header;   // the actor's "ActorHeaders" record
    s32 m_148;   // 0xB9: (category 0xF) +0x12C = 50
    s32 m_id;   // entity id (Actor_FindById)
    f32 m_lodNear;
    f32 m_lodFar;
    f32 m_lod;   // 0-2 by depth between m_lodNear and m_lodFar, clamped to [m_lodMin, m_lodMax]
    f32 m_lodMin;
    f32 m_lodMax;
    s32 m_164;   // kept when the script actor copies the player (0x000B19EC)
    SX2ActorEventTime* m_eventTimes;   // "EventTime" records (id, time)
    SX2ActorAIHeader* m_aiHeader;   // "aiheader" (AIHeader.h)
    void* m_170;   // (set: SetPosition also moves the world matrix of an actor without AI)
    u8 m_pad174[0x178 - 0x174];
    SX2ActorAI* m_ai;   // the 0x880-byte object (b1110: new 0x880)
    Mat4* m_matrices;   // current matrix set (m_matrixBuffer)
    Mat4* m_matrixBuffer;   // "actormatrices": two sets of bone matrices
    Mat4* m_matrixBuffer2;   // second half of the buffer
    u8 m_pad188[0x19C - 0x188];
    SX2ActorZone* m_homeZone;   // the zone it was created in
    SX2ActorZone* m_zone;   // flags 5 tested by Actor_ZoneActive (hypothesis: level section)
    u8 m_1A4;
    u8 m_pad1A5[0x1A8 - 0x1A5];
    f32 m_1A8;
    f32 m_radius;   // collision radius (trigger tests grow/shrink by it)
    struct SX2ActorCollide* m_collide;   // sweep record (SX3Collide) of bullets and dropped weapons
    u8 m_ambient[4];   // ambient colour for the light set-up
    struct /*0x40*/ SX2LightSlot m_lights[8];   // light set-up (SX2Light_Gather)
    f32 m_3B8;   // copied from the owner
    u8 m_pad3BC[0x3BE - 0x3BC];
    u16 m_3BE;
    f32 m_health;   // health (hypothesis; FightAI::ApplyMood lowers it to HpMax), at most m_healthCap
    f32 m_healthCap;   // at most the FightAI stats' maximum (+0x18)
    u16 m_hitHeading;   // heading of the last bullet hit relative to the actor's facing
    u16 m_hitPart;   // body part of the last hit (| 0x2000 bullet, | 0x4000 from category 0x11)
    u32 m_3CC;   // cleared on a hit
    f32 m_focus;   // drained while the AI flag 0x100 is set (hypothesis: focus), at most m_focusMax
    f32 m_focusMax;
    u8 m_pad3D8[0x3E0 - 0x3D8];
    SX2ActorLock* m_lock;   // lock / aim data (AnimEd camera)
    SX2ActorLock* m_lock2;   // a second lock (cleared with m_lock)
    SX2ActorLock* m_lockStore;   // copied into m_lock by the tie-up
    SX2Actor* m_childHead;   // actors owned by this one (weapons), linked through +0x80/+0x84
    SX2Actor* m_childTail;
    SX2Actor* m_owner;   // the actor holding this one
    SX2Actor* m_shooter;   // the actor that fired this one (projectiles)
    SX2Actor* m_weapon;   // the weapon that fired this projectile
    SX2Actor* m_hitActor;   // bullets: the actor hit this frame
    SX2ActorMaterial* m_floorMaterial;   // (SX2DecodeMaterial's material)
    SX2ActorMaterialEntry* m_floorEntry;   // the floor's material entry (0 in the air)
    Vec3 m_floorNormal;
    void* m_418;   // the function 0x000BADBB (set by the creator)
    SX2Actor* m_heldLeft;
    SX2Actor* m_heldRight;
    SX2Actor* m_424;
    SX2Actor* m_428;
    SX2Actor* m_42C;   // cleared with +0x428
    SX2Actor* m_430;
    u8 m_434;   // set when a second item is taken while the AI flags 0xFE4000 are set
    u8 m_pad435[0x438 - 0x435];
    SX2ActorBulletFX* m_bulletFX;   // "bulletFX" (0x74 bytes) of bullets
    SX2ActorWeaponFX* m_weaponFX;   // "weaponFX" (0x17C bytes) of weapons
    SX2ActorInventory* m_inventory;
    u32 m_444;
    u8 m_pad448[0x44C - 0x448];
    f32 m_44C;   // counted down by the frame time (0 below 45)
    u32 m_450;   // skips one countdown
    u32 m_454;   // the hitting call's argument
    u8 m_pad458[0x45C - 0x458];
    f32 m_lastPickupTime;   // the actor time (+0x98) of the last weapon pick-up (0x000B5B63)
    u8 m_pad460[0x464 - 0x460];
    f32 m_464;
    SX2ActorController* m_controller;   // the character controller (havok\\SX2CharacterController.cpp)
    u32 m_46C;   // set for physics actors (the fall-out trace says PHYSICS ACTOR)
    SX2ActorOwned470* m_470;   // deleted (virtual slot 0, flag 1) when the actor is freed
    u8 m_474;
    u8 m_475;
    u8 m_pad476[0x478 - 0x476];
    u32 m_478;
    u8 m_47C;
    u8 m_pad47D[0x480 - 0x47D];
    u32 m_480;
    u8 m_484;
    u8 m_pad485[0x488 - 0x485];
    u32 m_488;
    u32 m_48C;
    u8 m_pad490[0x494 - 0x490];
    s32 m_markerHandle;   // the spawning marker's handle (+1, +2 for its held items)
    u8 m_active;   // set while the actor is in the level's active list
    u8 m_pad499[0x49C - 0x499];
    s32 m_goneFrames;   // frames the actor has been gone (+0x94 == -1); freed after 2 (sleeping) / 3
    s32 m_4A0;   // -1
    s32 m_4A4;   // -1
    struct SX2ActorFightCom* m_fightCom;   // FightCom (0x200 bytes) of actors with header flag 0x40
    u32 m_4AC;
    u8 m_4B0;
    u8 m_pad4B1[0x4B4 - 0x4B1];
    u32 m_4B4;
    u32 m_4B8;
    u32 m_floorFlags;   // the floor material word >> 16
    u32 m_floorMaterial2;   // the floor material word (0x40: slope)
    struct SX2ActorHitObject* m_linkedObject;   // an object whose health (+0x70) the actor mirrors
    u32 m_flags4C8;   // 0x200 being flushed; 0x20 cleared every frame
    u8 m_singleMatrixSet;   // 1 when the model has no bone with index >= 0 (hypothesis)
    u8 m_pad4CD[0x4DC - 0x4CD];
    SX2ActorLTF* m_ltf;   // released (LTFFile::Release) when replaced
    u8 m_pad4E0[0x4E4 - 0x4E0];
    f32 m_4E4;   // 1.0
    s32 m_4E8;   // 1; 2 with header flag 0x100, 3 with 0x200
    // ---- end SX2Actor fields ----
};
// ---- SX2Actor offsets ----
PON_SIZE(SX2Actor, 0x4EC);
PON_OFFSET(SX2Actor, m_reflection, 0x0);
PON_OFFSET(SX2Actor, m_world, 0x40);
PON_OFFSET(SX2Actor, m_next, 0x80);
PON_OFFSET(SX2Actor, m_prev, 0x84);
PON_OFFSET(SX2Actor, m_flags, 0x88);
PON_OFFSET(SX2Actor, m_drawFlags, 0x8C);
PON_OFFSET(SX2Actor, m_90, 0x90);
PON_OFFSET(SX2Actor, m_94, 0x94);
PON_OFFSET(SX2Actor, m_98, 0x98);
PON_OFFSET(SX2Actor, m_9C, 0x9C);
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
PON_OFFSET(SX2Actor, m_centre, 0x120);
PON_OFFSET(SX2Actor, m_12C, 0x12C);
PON_OFFSET(SX2Actor, m_viewDepth, 0x130);
PON_OFFSET(SX2Actor, m_distanceFade, 0x134);
PON_OFFSET(SX2Actor, m_fadeFrames, 0x138);
PON_OFFSET(SX2Actor, m_fade, 0x13C);
PON_OFFSET(SX2Actor, m_fadeTarget, 0x140);
PON_OFFSET(SX2Actor, m_header, 0x144);
PON_OFFSET(SX2Actor, m_148, 0x148);
PON_OFFSET(SX2Actor, m_id, 0x14C);
PON_OFFSET(SX2Actor, m_lodNear, 0x150);
PON_OFFSET(SX2Actor, m_lodFar, 0x154);
PON_OFFSET(SX2Actor, m_lod, 0x158);
PON_OFFSET(SX2Actor, m_lodMin, 0x15C);
PON_OFFSET(SX2Actor, m_lodMax, 0x160);
PON_OFFSET(SX2Actor, m_164, 0x164);
PON_OFFSET(SX2Actor, m_eventTimes, 0x168);
PON_OFFSET(SX2Actor, m_aiHeader, 0x16C);
PON_OFFSET(SX2Actor, m_170, 0x170);
PON_OFFSET(SX2Actor, m_ai, 0x178);
PON_OFFSET(SX2Actor, m_matrices, 0x17C);
PON_OFFSET(SX2Actor, m_matrixBuffer, 0x180);
PON_OFFSET(SX2Actor, m_matrixBuffer2, 0x184);
PON_OFFSET(SX2Actor, m_homeZone, 0x19C);
PON_OFFSET(SX2Actor, m_zone, 0x1A0);
PON_OFFSET(SX2Actor, m_1A4, 0x1A4);
PON_OFFSET(SX2Actor, m_1A8, 0x1A8);
PON_OFFSET(SX2Actor, m_radius, 0x1AC);
PON_OFFSET(SX2Actor, m_collide, 0x1B0);
PON_OFFSET(SX2Actor, m_ambient, 0x1B4);
PON_OFFSET(SX2Actor, m_lights, 0x1B8);
PON_OFFSET(SX2Actor, m_3B8, 0x3B8);
PON_OFFSET(SX2Actor, m_3BE, 0x3BE);
PON_OFFSET(SX2Actor, m_health, 0x3C0);
PON_OFFSET(SX2Actor, m_healthCap, 0x3C4);
PON_OFFSET(SX2Actor, m_hitHeading, 0x3C8);
PON_OFFSET(SX2Actor, m_hitPart, 0x3CA);
PON_OFFSET(SX2Actor, m_3CC, 0x3CC);
PON_OFFSET(SX2Actor, m_focus, 0x3D0);
PON_OFFSET(SX2Actor, m_focusMax, 0x3D4);
PON_OFFSET(SX2Actor, m_lock, 0x3E0);
PON_OFFSET(SX2Actor, m_lock2, 0x3E4);
PON_OFFSET(SX2Actor, m_lockStore, 0x3E8);
PON_OFFSET(SX2Actor, m_childHead, 0x3EC);
PON_OFFSET(SX2Actor, m_childTail, 0x3F0);
PON_OFFSET(SX2Actor, m_owner, 0x3F4);
PON_OFFSET(SX2Actor, m_shooter, 0x3F8);
PON_OFFSET(SX2Actor, m_weapon, 0x3FC);
PON_OFFSET(SX2Actor, m_hitActor, 0x400);
PON_OFFSET(SX2Actor, m_floorMaterial, 0x404);
PON_OFFSET(SX2Actor, m_floorEntry, 0x408);
PON_OFFSET(SX2Actor, m_floorNormal, 0x40C);
PON_OFFSET(SX2Actor, m_418, 0x418);
PON_OFFSET(SX2Actor, m_heldLeft, 0x41C);
PON_OFFSET(SX2Actor, m_heldRight, 0x420);
PON_OFFSET(SX2Actor, m_424, 0x424);
PON_OFFSET(SX2Actor, m_428, 0x428);
PON_OFFSET(SX2Actor, m_42C, 0x42C);
PON_OFFSET(SX2Actor, m_430, 0x430);
PON_OFFSET(SX2Actor, m_434, 0x434);
PON_OFFSET(SX2Actor, m_bulletFX, 0x438);
PON_OFFSET(SX2Actor, m_weaponFX, 0x43C);
PON_OFFSET(SX2Actor, m_inventory, 0x440);
PON_OFFSET(SX2Actor, m_444, 0x444);
PON_OFFSET(SX2Actor, m_44C, 0x44C);
PON_OFFSET(SX2Actor, m_450, 0x450);
PON_OFFSET(SX2Actor, m_454, 0x454);
PON_OFFSET(SX2Actor, m_lastPickupTime, 0x45C);
PON_OFFSET(SX2Actor, m_464, 0x464);
PON_OFFSET(SX2Actor, m_controller, 0x468);
PON_OFFSET(SX2Actor, m_46C, 0x46C);
PON_OFFSET(SX2Actor, m_470, 0x470);
PON_OFFSET(SX2Actor, m_474, 0x474);
PON_OFFSET(SX2Actor, m_475, 0x475);
PON_OFFSET(SX2Actor, m_478, 0x478);
PON_OFFSET(SX2Actor, m_47C, 0x47C);
PON_OFFSET(SX2Actor, m_480, 0x480);
PON_OFFSET(SX2Actor, m_484, 0x484);
PON_OFFSET(SX2Actor, m_488, 0x488);
PON_OFFSET(SX2Actor, m_48C, 0x48C);
PON_OFFSET(SX2Actor, m_markerHandle, 0x494);
PON_OFFSET(SX2Actor, m_active, 0x498);
PON_OFFSET(SX2Actor, m_goneFrames, 0x49C);
PON_OFFSET(SX2Actor, m_4A0, 0x4A0);
PON_OFFSET(SX2Actor, m_4A4, 0x4A4);
PON_OFFSET(SX2Actor, m_fightCom, 0x4A8);
PON_OFFSET(SX2Actor, m_4AC, 0x4AC);
PON_OFFSET(SX2Actor, m_4B0, 0x4B0);
PON_OFFSET(SX2Actor, m_4B4, 0x4B4);
PON_OFFSET(SX2Actor, m_4B8, 0x4B8);
PON_OFFSET(SX2Actor, m_floorFlags, 0x4BC);
PON_OFFSET(SX2Actor, m_floorMaterial2, 0x4C0);
PON_OFFSET(SX2Actor, m_linkedObject, 0x4C4);
PON_OFFSET(SX2Actor, m_flags4C8, 0x4C8);
PON_OFFSET(SX2Actor, m_singleMatrixSet, 0x4CC);
PON_OFFSET(SX2Actor, m_ltf, 0x4DC);
PON_OFFSET(SX2Actor, m_4E4, 0x4E4);
PON_OFFSET(SX2Actor, m_4E8, 0x4E8);
// ---- end SX2Actor offsets ----
