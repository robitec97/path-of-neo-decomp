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
    SX2ActorModelData* m_model;    // 0x40
    u32 m_flags;               // 0x44: bit 0 do not load; bits 0/1 cleared on free
};

// An "ActorHeaders" record (common\misc\ActorHeadersV11.Bin).
struct SX2ActorHeader {
    u32 m_flags;               // 0x00: bit 0 skinned (several matrices)
    u8 m_04[0x48 - 0x04];
    SX2ActorModelFile* m_model;    // 0x48
    SX2ActorModelFile* m_model2;   // 0x4C
    SX2ActorModelFile* m_model3;   // 0x50
};

struct SX2ActorZone {
    u32 m_flags;               // 0x00
};

// The actor's 0x880-byte object at +0x178 (as far as used here).
struct SX2ActorAI {
    u8 m_000[0x6EC];
    u32* m_matrixCounts;       // 0x6EC: [0] skinned, [1] single
};

struct SX2ActorLock {
    u8 m_00[0x6C];
    u32 m_6C;                  // 0x6C: the tie-up's argument
};

struct SX2Actor {
    // ---- SX2Actor fields (generated) ----
    u8 m_pad000[0x80 - 0x0];
    SX2Actor* m_next;   // next actor of the list at gamepointers +0x14C
    u8 m_pad084[0x144 - 0x84];
    SX2ActorHeader* m_header;   // the actor's "ActorHeaders" record
    u8 m_pad148[0x14C - 0x148];
    s32 m_id;   // entity id (Actor_FindById)
    u8 m_pad150[0x16C - 0x150];
    void* m_aiHeader;   // "aiheader" (AIHeader.h)
    u8 m_pad170[0x178 - 0x170];
    SX2ActorAI* m_ai;   // the 0x880-byte object (b1110: new 0x880)
    Mat4* m_matrices;   // current matrix set (m_matrixBuffer)
    Mat4* m_matrixBuffer;   // "actormatrices": two sets of bone matrices
    Mat4* m_matrixBuffer2;   // second half of the buffer
    u8 m_pad188[0x1A0 - 0x188];
    SX2ActorZone* m_zone;   // flags 5 tested by Actor_ZoneActive (hypothesis: level section)
    u8 m_pad1A4[0x3E0 - 0x1A4];
    SX2ActorLock* m_lock;   // lock / aim data (AnimEd camera)
    u8 m_pad3E4[0x3E8 - 0x3E4];
    SX2ActorLock* m_lockStore;   // copied into m_lock by the tie-up
    u8 m_pad3EC[0x498 - 0x3EC];
    u8 m_active;   // set while the actor is in the level's active list
    u8 m_pad499[0x4CC - 0x499];
    u8 m_singleMatrixSet;   // 1 when the model has no bone with index >= 0 (hypothesis)
    u8 m_pad4CD[0x4EC - 0x4CD];
    // ---- end SX2Actor fields ----
};
// ---- SX2Actor offsets ----
PON_SIZE(SX2Actor, 0x4EC);
PON_OFFSET(SX2Actor, m_next, 0x80);
PON_OFFSET(SX2Actor, m_header, 0x144);
PON_OFFSET(SX2Actor, m_id, 0x14C);
PON_OFFSET(SX2Actor, m_aiHeader, 0x16C);
PON_OFFSET(SX2Actor, m_ai, 0x178);
PON_OFFSET(SX2Actor, m_matrices, 0x17C);
PON_OFFSET(SX2Actor, m_matrixBuffer, 0x180);
PON_OFFSET(SX2Actor, m_matrixBuffer2, 0x184);
PON_OFFSET(SX2Actor, m_zone, 0x1A0);
PON_OFFSET(SX2Actor, m_lock, 0x3E0);
PON_OFFSET(SX2Actor, m_lockStore, 0x3E8);
PON_OFFSET(SX2Actor, m_active, 0x498);
PON_OFFSET(SX2Actor, m_singleMatrixSet, 0x4CC);
// ---- end SX2Actor offsets ----
