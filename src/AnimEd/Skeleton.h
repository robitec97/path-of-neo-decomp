// Skeleton.h - AnimEd\Skeleton.cpp (functions from 0x00067607): the
// animation system's math helpers (3x3 matrices, quaternions, packed
// directions), skeletons, animation decompression ("AP_Decomp") and the action
// player ("AP_ActionPlr", the object at actor+0x178 that other files call the
// actor AI). Names are descriptive unless noted.
//
// File: Z:\M3\Code\AnimEd\Skeleton.cpp is the __FILE__ of allocations from
// 0x0006B0B7 on; the header math before it (0x00067607-0x0006B0B6) has no
// strings, but its .bss (0x002FBB2C) is shared with functions after
// 0x0006B0B7, so it is the start of the same object (LipSync.cpp ends at
// 0x00067606).
#pragma once
#include <pon/pon.h>

#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

// A row-major 3x3 rotation (0x24 bytes).
struct SkMat3 {
    f32 m[9];
};
PON_SIZE(SkMat3, 0x24);

// ---- math helpers (0x00067607-) ------------------------------------------------------------
// Unpacks a 10-bit direction: the low 8 bits give the position along one
// quarter of a circle (approximated by a parabola), bits 8-9 the quarter.
void Sk_UnpackDirection(u32 code, f32* a, f32* b);                       // 0x00067607
SkMat3* __thiscall SkMat3_Copy(SkMat3* self, const SkMat3* src);         // 0x000676F4 (returns self)
// this = rotation `r` and translation `t` (row 3), column 3 = (0, 0, 0, 1).
void __thiscall Mat4_FromMat3Trans(Mat4* self, const SkMat3* r, const Vec3* t);   // 0x00067731
void Sk_SinCosDegrees(f32 degrees, f32* s, f32* c);                      // 0x000677A5
// *result = self * b (returned by value: result first, returned in EAX).
SkMat3* __thiscall SkMat3_Mul(const SkMat3* self, SkMat3* result, const SkMat3* b);   // 0x000677D7
SkMat3* __thiscall SkMat3_MulAssign(SkMat3* self, const SkMat3* b);       // 0x00067970: self = self * b
void __thiscall SkMat3_SetIdentity(SkMat3* self);                         // 0x00067994
void __thiscall SkMat3_RotateY(SkMat3* self, f32 degrees);                // 0x000679CC: rows 0 and 2
void __thiscall SkMat3_FromQuat(SkMat3* self, const Quat* q);             // 0x00067A31
Quat* __thiscall Quat_FromMat3(Quat* self, const SkMat3* m);              // 0x00067B45
Quat* __thiscall Quat_FromMat4(Quat* self, const Mat4* m);                // 0x00067D16
// self = self * b (Hamilton product), returns self.
Quat* __thiscall Quat_MulAssign(Quat* self, const Quat* b);              // 0x00067EDA
// *result = self * b (by value).
Quat* __thiscall Quat_Mul(const Quat* self, Quat* result, const Quat* b);   // 0x00067FBE
// Headings of a direction in degrees: atan2(-z, x) and atan2(-x, -z) (ST0).
x87 __thiscall Vec3_HeadingXDegrees(const Vec3* self);                   // 0x000680A4
x87 __thiscall Vec3_HeadingZDegrees(const Vec3* self);                   // 0x000680C7
// Rotations of a Mat4 in degrees: rows (pre-multiplied) and columns.
void __thiscall Mat4_RotateRowsY(Mat4* self, f32 degrees);               // 0x000680F1
void __thiscall Mat4_RotateRowsXYZ(Mat4* self, f32 x, f32 y, f32 z);     // 0x00068156
void __thiscall Mat4_SetIdentity_00068257(Mat4* self);                   // 0x00068257
void __thiscall Mat4_RotateColumnsXYZ(Mat4* self, f32 x, f32 y, f32 z);  // 0x000682C8
// Rotates x/z by an angle through the packed-direction approximation.
void __thiscall Vec3_RotateYApprox(Vec3* self, f32 degrees);             // 0x000683C9
void __thiscall Mat4_RotateColumnsY(Mat4* self, f32 degrees);            // 0x0006842E
// Transposes the rotation and negates the translation (not rotated).
void __thiscall Mat4_InvertRigidApprox(Mat4* self);                      // 0x00068493
// *result = self * inverse(b) for a rigid b: rows dotted with b's rows,
// translation (self.t - b.t) rotated by b transposed (by value).
Mat4* __thiscall Mat4_MulRigidInverse(const Mat4* self, Mat4* result, const Mat4* b);   // 0x000684EB
Mat4* __thiscall Mat4_MulRigidInverseAssign(Mat4* self, const Mat4* b);   // 0x00068733
// *result = self * b (affine; by value).
Mat4* __thiscall Mat4_MulAffine(const Mat4* self, Mat4* result, const Mat4* b);   // 0x00068757
// self = self * b (affine, row by row in place); returns self.
Mat4* __thiscall Mat4_MulAffineAssign(Mat4* self, const Mat4* b);         // 0x0006899E
// Frame of a segment: translation `from`, z axis towards `to`.
void Mat4_FromSegment_00068BB2(Mat4* out, const Vec3* from, const Vec3* to);   // 0x00068BB2
// Rotates the matrix by `degrees` about the axis from the origin to `axis`.
void __thiscall Mat4_RotateAboutAxis(Mat4* self, const Vec3* axis, f32 degrees);   // 0x00068CC1
// Signed angle in degrees between self and b in the XZ plane.
f32 __thiscall Vec3_AngleXZDegrees(const Vec3* self, const Vec3* b);      // 0x00068D46
// Euler angles in degrees (by value).
Vec3* __thiscall Mat4_ToEulerDegrees(const Mat4* self, Vec3* result);     // 0x00068E26
// self = Rx * (Ry * Rz), angles in degrees.
void __thiscall Mat4_SetEulerDegrees(Mat4* self, const Vec3* angles);     // 0x00068EFC
// Rotation from q (identity when q is NULL) and translation t.
void __thiscall Mat4_FromQuatTrans_000690D0(Mat4* self, const Quat* q, const Vec3* t);   // 0x000690D0

// ---- actors and the action player (local views; only the fields used here) ---------------
struct SkActor;
struct SkAI;

struct SkTypeInfo {             // actor+0x144
    u8 m_00[0x28];
    s32 m_28;                   // 0x28: 10 for the actors the AI looks at (characters, hypothesis)
    s32 m_2C;                   // 0x2C: 0xE1 is skipped
};
PON_OFFSET(SkTypeInfo, m_2C, 0x2C);

// brain+0x5C (SX3Player.h's ActorFaction_0009C2D5).
struct SkFaction {
    // True for the relations the target search skips (another file).
    bool Check_0009C298(SkFaction* other);
};

struct SkBrain {                // actor+0x16C
    u8 m_00[0x5C];
    SkFaction* faction;         // 0x5C

    // Records a hit by `attacker` (another file).
    void NoteHit_00091BCD(SkActor* attacker, s32 damage, s32 flag);
    // SX2AIHeader::EnterMelee (another file).
    void EnterMelee_0008D271(s32 flag);
};
PON_OFFSET(SkBrain, faction, 0x5C);

// actor+0x420 (a vehicle or carried object, hypothesis).
struct SkActorLink {
    u8 m_000[0x88];
    u32 flags88;                // 0x88: 4 (byte test); byte +0x8A |= 0x40 when it hits
    u8 m_08C[0x43C - 0x8C];
    struct SkActorLinkData* m_43C;
};
struct SkActorLinkData {
    u8 m_000[0x12C];
    s32 m_12C;
};
PON_OFFSET(SkActorLink, m_43C, 0x43C);

struct SkActor {
    u8 m_000[0x80];
    SkActor* next;              // 0x80: GamePointers' actor list
    SkActor* m_84;              // 0x84: chain walked by SkAI_IsLinkedTo
    u32 flags88;                // 0x88: 0x40 no damage, 0x20000000 can be targeted (hypothesis)
    u8 m_08C[0x144 - 0x8C];
    SkTypeInfo* typeInfo;       // 0x144
    u8 m_148[0x16C - 0x148];
    SkBrain* brain;             // 0x16C
    u8 m_170[0x178 - 0x170];
    SkAI* ai;                   // 0x178
    u8 m_17C[0x1A4 - 0x17C];
    u8 wasHit;                  // 0x1A4: set by SkAI_TakeHit (hypothesis)
    u8 m_1A5[0x3C0 - 0x1A5];
    f32 health;                 // 0x3C0
    u8 m_3C4[0x420 - 0x3C4];
    SkActorLink* link;          // 0x420

    u8 IsPlayer_000AF083();                     // this == gamepointers->playerActor
    bool Fn_000AF515(SkActor* other);
    void Fn_000B0F7D(f32 amount);
    void Fn_000B2046(f32 amount);
    void SetHealth_000B4C89(f32 amount);         // gameRimExeAI.cpp's name
    void SubtractHealth_000B3F36(f32 amount);    // gameRimExeAI.cpp's name
};
PON_OFFSET(SkActor, wasHit, 0x1A4);
PON_OFFSET(SkActor, health, 0x3C0);
PON_OFFSET(SkActor, link, 0x420);
PON_OFFSET(SkActor, next, 0x80);
PON_OFFSET(SkActor, typeInfo, 0x144);
PON_OFFSET(SkActor, brain, 0x16C);
PON_OFFSET(SkActor, ai, 0x178);

struct SkFightAI {              // ai+0x864 (FightAI.h)
    u8 m_000[0x69];
    s8 m_69;                    // 0x69: a percentage (mood field)
    u8 m_06A[0x7F - 0x6A];
    s8 m_7F;                    // 0x7F: stun length factor (mood field)
    u8 m_080[0x84 - 0x80];
    s16 m_84;                   // 0x84: damage threshold factor (mood field)
    u8 m_086[0x3AC - 0x86];
    u32 flags3AC;               // 0x3AC: 4 cleared when hit
    u8 m_3B0[0x428 - 0x3B0];
    s32 damageTaken;            // 0x428: damage since the last stun

    // FightAI::GetMoveParams (FightAI.cpp).
    s32 GetMoveParams_0005D31A(s32 move, f32* value, f32* b3, f32* b2, bool scaleByPlayer);
    // FightAI::Update (FightAI.cpp): once per frame.
    void Update_000626CE(s32 mode);
    // FightAI::AdaptToDamage (FightAI.cpp).
    void AdaptToDamage_0005A6BD(s32 damageType);
};
PON_OFFSET(SkFightAI, m_84, 0x84);
PON_OFFSET(SkFightAI, flags3AC, 0x3AC);
PON_OFFSET(SkFightAI, damageTaken, 0x428);

// ai+0x6D4: the playing animation (+0x34 -> +2 its id, +0x54 its frame).
struct SkAnimRef {
    u8 m_00[2];
    s16 id;                     // 0x02
};
struct SkAnimState {
    u8 m_00[0x34];
    SkAnimRef* ref;             // 0x34
    u8 m_38[0x54 - 0x38];
    f32 frame;                  // 0x54
};
PON_OFFSET(SkAnimState, frame, 0x54);

// The action player ("AP_ActionPlr", actor+0x178; other files call it the actor AI).
struct SkAI {
    u8 m_000[0x40];
    f32 matrix[12];             // 0x040: rows 0-2 of the placement (a Mat4 with `pos` as row 3)
    Vec3 pos;                   // 0x070
    f32 m_07C;
    u8 m_080[0x20C - 0x80];
    s32 m_20C;                  // 0x20C
    u8 m_210[0x214 - 0x210];
    Vec3 target;                // 0x214: moves with the AI (the flight camera follows it)
    u8 m_220[0x2B8 - 0x220];
    f32 stunTime;               // 0x2B8: > 0 while stunned (hypothesis)
    u8 m_2BC[0x41C - 0x2BC];
    SkActor* actor;             // 0x41C
    struct SkActionTable* actionTable;   // 0x420
    u8 m_424[0x5B8 - 0x424];
    struct SkModelData* model;  // 0x5B8: the actor type's model (typeInfo +0x48 -> +0x40)
    u8 m_5BC[0x5D4 - 0x5BC];
    u32 flags5D4;               // 0x5D4: 0x200 excludes from target searches unless asked, 0x400 stunned
    u32 flags5D8;               // 0x5D8: 0x40000000 moves on its own in a chain
    u8 m_5DC[0x5F0 - 0x5DC];
    x87 (*m_5F0)(s32, SkAI*, s32);   // 0x5F0: called with (100, self, 0) when the health runs out
    f32 height;                 // 0x5F4: heights are measured in units of it
    u8 m_5F8[0x5FC - 0x5F8];
    struct SkSkeletonData* skeleton;   // 0x5FC: the model's skeleton (+0x3C)
    void* boneStates;           // 0x600: 0x30 bytes per bone
    void* m_604;                // 0x604: 0x18 bytes per entry, 2 per skeleton +0x14 -> +8
    s32 m_608;                  // 0x608: 6 after InitSkeleton
    u8 m_60C[0x680 - 0x60C];
    SkAI* chainNext;            // 0x680: AIs moved along with this one (SX3Player.h: AI chain)
    SkAI* chainParent;          // 0x684
    u8 m_688[0x694 - 0x688];
    s32 m_694;                  // 0x694: a state compared with a limit (0: none)
    u8 m_698[0x6D4 - 0x698];
    SkAnimState* anim;          // 0x6D4
    u8 m_6D8[0x6E0 - 0x6D8];
    s32 hitAnim;                // 0x6E0: the animation that hit it last
    s32 hitFrame;               // 0x6E4: and its frame
    u8 m_6E8[0x6EC - 0x6E8];
    u8* m_6EC;                  // 0x6EC: +0xC / +0x10 give the defaults of +0x84C / +0x850
    u8 m_6F0[0x73C - 0x6F0];
    Vec3 m_73C;                 // 0x73C: a point moved with the AI
    u8 m_748[0x84C - 0x748];
    s32 m_84C;                  // 0x84C
    s32 m_850;                  // 0x850
    u8 m_854[0x864 - 0x854];
    SkFightAI* fightAI;         // 0x864
    s32 m_868;                  // 0x868: a move id (0x38 / 0x3B: blocks, hypothesis)
    f32 m_86C;                  // 0x86C
};
PON_OFFSET(SkAI, pos, 0x70);
PON_OFFSET(SkAI, m_20C, 0x20C);
PON_OFFSET(SkAI, actor, 0x41C);
PON_OFFSET(SkAI, flags5D4, 0x5D4);
PON_OFFSET(SkAI, height, 0x5F4);
PON_OFFSET(SkAI, m_694, 0x694);
PON_OFFSET(SkAI, fightAI, 0x864);
PON_OFFSET(SkAI, stunTime, 0x2B8);
PON_OFFSET(SkAI, m_5F0, 0x5F0);
PON_OFFSET(SkAI, anim, 0x6D4);
PON_OFFSET(SkAI, hitFrame, 0x6E4);
PON_OFFSET(SkAI, m_86C, 0x86C);
PON_OFFSET(SkAI, target, 0x214);
PON_OFFSET(SkAI, flags5D8, 0x5D8);
PON_OFFSET(SkAI, chainParent, 0x684);
PON_OFFSET(SkAI, m_73C, 0x73C);
PON_OFFSET(SkAI, actionTable, 0x420);
PON_OFFSET(SkAI, model, 0x5B8);
PON_OFFSET(SkAI, m_608, 0x608);
PON_OFFSET(SkAI, m_6EC, 0x6EC);
PON_OFFSET(SkAI, m_850, 0x850);
static inline Mat4* SkAI_Matrix(SkAI* ai) {
    return (Mat4*)ai->matrix;
}

struct SkGamePointers {         // *0x002EEC54 (GamePointers.h)
    u8 m_000[0x144];
    SkActor* playerActor;       // 0x144
    u8 m_148[0x14C - 0x148];
    SkActor* actors;            // 0x14C
    u8 m_150[0x44C - 0x150];
    u32 rimFlags;               // 0x44C (GamePointers.h)
    u8 m_450[0x45C - 0x450];
    s32 m_45C;                  // 0x45C: hits on the player in the flying fight's first part
    u8 m_460[0x6B0 - 0x460];
    s32 time;                   // 0x6B0: game time in ms (hypothesis)
};
PON_OFFSET(SkGamePointers, rimFlags, 0x44C);

struct SkDebugSettings {        // *0x002EF594 (GamePointers.h)
    u8 m_000[0xB0];
    s32 m_0B0;                  // 0x0B0: the player takes no damage (with the weapons' no-ammo cheat)
    u8 m_0B4[0xD4 - 0xB4];
    s32 m_0D4;                  // 0x0D4: other characters take no damage
    u8 m_0D8[0x2C8 - 0xD8];
    s32 m_2C8;                  // 0x2C8: with 0x000AF515, characters take no damage
    u8 m_2CC[0x314 - 0x2CC];
    s32 levelType;              // 0x314: 4 in the flying levels
};
PON_OFFSET(SkDebugSettings, m_2C8, 0x2C8);
PON_OFFSET(SkDebugSettings, levelType, 0x314);
PON_OFFSET(SkGamePointers, actors, 0x14C);
PON_OFFSET(SkGamePointers, time, 0x6B0);

// The skeleton definition a model points to (+0x4C): bones of 0x7C bytes
// whose name is at +0x14 (the count at +0 overlaps bone 0's first word).
struct SkSkeletonDef {
    s32 numBones;               // 0x00
};
struct SkModel {
    u8 m_00[0x4C];
    SkSkeletonDef* def;         // 0x4C
};

x87 FModF(f32 x, f32 y);                                                  // 0x0006913B: fmod((double)x, y)
bool __thiscall Vec3_Equal(const Vec3* self, const Vec3* b);              // 0x00069156
x87 __thiscall Vec3_DistanceSq_0006918E(const Vec3* self, const Vec3* b); // 0x0006918E
x87 __thiscall Vec3_DistanceSqXZ_000691BB(const Vec3* self, const Vec3* b);        // 0x000691BB
void __thiscall SkBrain_ExtendTime(SkBrain* self, s32 ms);                // 0x000691DA: brain +0x20C = max(it, game time + ms)
x87 Sk_ActorStat3Scaled(SkActor* actor);                                  // 0x000691FA
s32 Sk_FindBone(SkModel* model, const char* name);                        // 0x0006922F
void Sk_FindFaceBones(SkModel* model);                                    // 0x0006926A
s32 __thiscall SkAI_FindActorsInRange(SkAI* self, const Vec3* pos, f32 radius, s32 maxState, f32 minHeight,
                                      f32 maxHeight, s32 maxCount, u8 includeFlagged, u8 anyFaction,
                                      SkAI** out, SkAI* wanted);          // 0x000692AC
bool __thiscall SkAI_IsLinkedTo(SkAI* self, SkAI* other);                 // 0x000694BB
void AnimEdError(const char* format, ...);                                // 0x00069505
s32 Sk_TypeCategory(u32 type);                                             // 0x00069537
void* Sk_LoadFile(const char* name, s32 a2);                               // 0x000696A2
bool Sk_IsBadId(s32 id);                                                  // 0x000696B5
f32 __thiscall SkAI_MoveDamage(SkAI* self, s32 move, f32 scale, s32* kind);   // 0x000696CB
f32 __thiscall SkAI_TakeHit(SkAI* self, f32 damage, SkAI* attacker, s32 move);   // 0x000697FE
void Sk_RelocateScript(u32 dataBase, u32* p, u32 scriptBase);            // 0x00069B6A

// Loaded animation files (common\animation\<name>_40.asb / .ach): offsets in
// the file are turned into pointers after loading. Fields by offset; the
// version (+0) must be at least 0x28.
#define SK_FIELD(type, p, off) (*(type*)((u8*)(p) + (off)))
void* Sk_FixupSkeleton(void* file, const char* name);                    // 0x00069ED5
void* Sk_FixupActions(void* file, const char* name, u32 scriptBase);     // 0x00069F93
// Actions are registered by id in a table (+0xC8); a slot holds the id of
// the expected variant (< 0x8000) or the action, which chains (+0x2C) the
// action it replaced.
void Sk_RegisterActions(void* file, void* table);                        // 0x0006A0B6
void Sk_UnregisterActions(void* file, void* table);                      // 0x0006A11B
void* Sk_LoadSkeleton(const char* name);                                 // 0x0006A188
void* Sk_LoadActions(const char* name, u32 scriptBase);                  // 0x0006A1E3
// 14-bit packed floats: mantissa bits 3-13 shifted by 2 * (bits 0-2), sign bit 14.
f32 Sk_UnpackFloatA(u32 code);                                           // 0x0006A241
f32 Sk_UnpackFloatB(u32 code);                                           // 0x0006A27F
// Key decoder for raw Vec3 keys (format bits 0-1 clear): copies 12 bytes.
s32 Sk_DecodeRawVec3(void* out, const void* in, s32 a3, u32 format);     // 0x0006A2BD
// Decodes one rotation key (format bits 2-3 after the bone's shift): 0/8 three
// 14-bit floats (Sk_UnpackFloatA/B) plus the sign of the derived component,
// 4 three raw floats wrapped into [-2, 2) (the wraps give the derived
// component's slot), 0xC three 10-bit values and the slot in one word. The
// missing component is sqrt(1 - the others' squares). With `base` the
// 14-bit forms are deltas, else they are halved. Returns the bytes read.
s32 Sk_DecodeQuatKey(f32* out, const void* in, const f32* base, s32 format, s32 bone, const void* skel);   // 0x0006A2DD
// A 4-point path: key frames (s16) at +4..+0xA, points (0x10 apart) from +0xC.
struct SkPath {
    u8 m_00[4];
    s16 key[4];                 // 0x04
    struct {
        Vec3 p;
        f32 pad;
    } point[4];                 // 0x0C
};
PON_OFFSET(SkPath, point, 0xC);
PON_SIZE(SkPath, 0x4C);
// Linear interpolation along the path at frame t.
void Sk_PathLerp(const SkPath* path, Vec3* out, f32 t);                   // 0x0006A7CA
// Spline (quadratic B-spline blend with uneven key spacing) along the path.
void Sk_PathSpline(const SkPath* path, Vec3* out, f32 t);                 // 0x0006A96A
// Turns the AI (and its chain) about its position; the chain's members and
// targets turn about this AI's position.
void __thiscall SkAI_TurnDegrees(SkAI* self, f32 degrees);               // 0x0006ACDD
// Moves the AI (and its chain) by (x, z) in its own frame, scaled by its height.
void __thiscall SkAI_MoveLocal(SkAI* self, f32 x, f32 z);                // 0x0006AEF3
// Moves the chain head of this AI and the chain by d.
void __thiscall SkAI_MoveBy(SkAI* self, const Vec3* d);                  // 0x0006AFF0

// The model of an actor type (typeInfo +0x48 -> +0x40).
struct SkModelData {
    u8 m_00[0x14];
    f32 height;                 // 0x14
    u8 m_18[0x1C - 0x18];
    u8* m_1C;                   // 0x1C: six floats at +0x108 cleared by InitSkeleton
    u8 m_20[0x3C - 0x20];
    struct SkSkeletonData* skeleton;   // 0x3C
};
PON_OFFSET(SkModelData, skeleton, 0x3C);
struct SkSkeletonData {
    s32 numBones;               // 0x00
    s32 m_04;
    s32 m_08;
    u8 m_0C[0x14 - 0x0C];
    s32* m_14;                  // 0x14: [2] counts the 0x18-byte entries / 2
};
// The action table (ai+0x420): slots sorted by action id; a slot holds an
// id (< 0x8000) or an action (its id at +2).
struct SkActionTable {
    u8 m_00[0xC4];
    s32 count;                  // 0xC4
    u32 slot[1];                // 0xC8
};
PON_OFFSET(SkActionTable, slot, 0xC8);

// Sets up the skeleton state of the actor's model (bone arrays, height).
void __thiscall SkAI_InitSkeleton(SkAI* self);                           // 0x0006B0B7
// Binary search of the action table for action `id` (NULL with a debug
// message when it is not loaded).
void* __thiscall SkAI_FindAction(SkAI* self, s32 id);                    // 0x0006B2BF
// The point an animation's collision copies from (mode bits 4-7: XZ source,
// 8-11: Y source); errors for unknown modes.
void __thiscall SkAI_CollisionPoint(SkAI* self, u32 mode, Vec3* out, const Vec3* dir);   // 0x0006B3C7

// ---- key decompression caches ("AP_Decomp") -------------------------------------------------
// Blocks of `total` 0x50-byte entries; free entries form a list per block,
// blocks form a global list (g_skDecompFirst/Last). A second list
// (0x002FBD9C/A0, linked at +0x208/+0x20C) is freed with them.
struct SkDecompBlock;
struct SkDecompEntry {
    SkDecompBlock* block;       // 0x00
    SkDecompEntry* prev;        // 0x04
    SkDecompEntry* next;        // 0x08
    u8 m_0C[0x50 - 0x0C];
};
PON_SIZE(SkDecompEntry, 0x50);
struct SkDecompBlock {
    SkDecompBlock* next;        // 0x00
    SkDecompBlock* prev;        // 0x04
    SkDecompEntry* firstFree;   // 0x08
    SkDecompEntry* lastFree;    // 0x0C
    s32 freeCount;              // 0x10
    s32 total;                  // 0x14
    u8 m_18[0x20 - 0x18];
    SkDecompEntry entries[1];   // 0x20
};
PON_OFFSET(SkDecompBlock, entries, 0x20);
struct SkCacheNode {            // the 0x002FBD9C list
    u8 m_000[0x208];
    SkCacheNode* next;          // 0x208
    SkCacheNode* prev;          // 0x20C
};
void Sk_FreeDecompLists();                                               // 0x0006B71A
SkDecompBlock* Sk_NewDecompBlock(s32 count);                             // 0x0006B7B9
// An animation instance: its definition (+0x38 -> +0x1C -> +0xA: track
// count) and one cache entry per track from +0x70.
struct SkAnimInst {
    u8 m_00[0x30];
    SkAI* owner;                // 0x30
    u8 m_34[0x38 - 0x34];
    u8* def;                    // 0x38: +0x1C tracks, +0x30 format, +0x34, +0x38 key stream
    u8 m_3C[0x54 - 0x3C];
    f32 frame;                  // 0x54: the current frame
    u8 m_58[0x64 - 0x58];
    u32 flags64;                // 0x64: 1 frozen (no key streaming)
    s32 keyFrame;               // 0x68: frame the cached keys reach
    u8* keys;                   // 0x6C: key stream position (def +0x34 at the start)
    SkDecompEntry* cache[1];    // 0x70: per track: 4 key frames (u16 at +8) and values (+0x10)
};
PON_OFFSET(SkAnimInst, cache, 0x70);
PON_OFFSET(SkAnimInst, frame, 0x54);
PON_OFFSET(SkAnimInst, keyFrame, 0x68);
// Returns the instance's cache entries to their blocks; frees a block that
// became empty while more than three empty blocks exist.
void __thiscall SkAnimInst_ReleaseCache(SkAnimInst* self);              // 0x0006B85C
// Decodes the next keys of every track from the key stream into the cache
// entries (0xFE: no keys, the entry is released; 0xFF: one key; else four
// keys with 7/15-bit frame deltas, each a delta from the one before).
void __thiscall SkAnimInst_DecodeKeys(SkAnimInst* self);                 // 0x0006B939
// Streams keys up to the current frame (from the start when going back).
void __thiscall SkAnimInst_StreamKeys(SkAnimInst* self);                 // 0x0006BB63
// Ends the AI's slow motion (+0x5D8 bit 0x04000000): its +0x5F0 callback
// (event 0x1D), the viewport's time scale back to the frame time.
void __thiscall SkAI_EndSlowMotion(SkAI* self);                          // 0x0006BCBC
// The AI-side set-up for starting an animation instance `inst` (its action
// definition at +0x34): flags set/cleared by the action, the action kind
// (table 0x002858D0), camera fade-out, slow motion end.
void __thiscall SkAI_PrepareAction(SkAI* self, SkAnimInst* inst, u8 keep);   // 0x0006BD5A
// The action flags (+0x2A word of the action definitions) of the AI's
// animation instances with a non-negative weight (+0x50).
u32 __thiscall SkAI_ActiveAnimFlags(SkAI* self);                         // 0x0006C038
// The animation of `action` whose target condition (entry +0xC record:
// flags, height, offset) matches the AI's target (+0x668): its index, or
// the last one within 50..110 units of reach, else 0 (and +0x5D8 bit 0x100 cleared).
s32 __thiscall SkAI_ChooseAnimForTarget(SkAI* self, u8* action);         // 0x0006C064
// Starts a motion of `move` and `turn` degrees over `frames` frames (velocity
// +0x6B0, turn rate +0x6BC, frames +0x6AC), for the chain too (each member
// moved along the turned offset to this AI); a turning motion is corrected
// to arc around the AI's target point (+0x214).
void __thiscall SkAI_SetMotion(SkAI* self, Vec3 move, f32 turn, s32 frames);   // 0x0006C283
// Moves this AI and `other` into a relative placement (`p`: offset x/z
// p[0]/p[2], angles p[1]/p[3]) over mode & 0xFF frames; mode & 0xE000 picks
// who moves (this, other, both halfway, ...), bits 8/9 stop their turning.
void __thiscall SkAI_AlignWith(SkAI* self, SkAI* other, u32 mode, const f32* p);   // 0x0006C572
// Like SkAI_AlignWith for the two AIs' target points (+0x214); only mode
// 0x8000 (the other moves) and 0 are handled, the other modes do nothing.
void __thiscall SkAI_AlignTargetWith(SkAI* self, SkAI* other, u32 mode, const f32* p);   // 0x0006D1A6
// Detaches the chain member (+0x680): extends both brains' timers, refreshes
// their action states (+0x694) and heights.
void __thiscall SkAI_Unchain(SkAI* self);                                // 0x0006D51F
// Whether the line from this AI to `other` (or, with `offset`, at offset's
// height) is blocked (collision sweeps at +50 and +150); the result is
// cached in the other's +0x5F8 bit 0x10000 for 10 frames.
u8 __thiscall SkAI_IsLineBlocked(SkAI* self, SkAI* other, const Vec3* offset);   // 0x0006D63C
// Turns the AI towards a point (fully, or limited to its turn speed +
// 5 degrees, 10 when far off and offset by +0x858/+0x85C); the limited form
// takes five arguments of which it uses two.
void __thiscall SkAI_TurnTowards(SkAI* self, const Vec3* point);         // 0x0006D93E
void __thiscall SkAI_TurnTowardsLimited(SkAI* self, const Vec3* point, f32 extra, s32 a3, s32 a4, s32 a5);   // 0x0006D9F5
// A priority from the action table's matrix (+0x6C, +0x68 columns per row).
s32 __thiscall SkAI_ActionPriority(SkAI* self, s32 column, s32 row);     // 0x0006DB8C
// The variant (+0x2C chain) of a loaded action with the highest priority for
// the AI's row (+0x5E8); NULL when it has no script (+0x30) or is not loaded.
u8* __thiscall SkAI_BestVariant(SkAI* self, u8* action);                 // 0x0006DBA8
// The best (by priority) of the table's +0x5C records (0x4C bytes, +0x58 of
// them) with key `key`: its +0xC address and +8 word.
void __thiscall SkAI_FindKeyedRecord(SkAI* self, s32 row, void** where, u32* value, s32 key);   // 0x0006DC04
// Makes `other` the chain member of this AI (roots at +0x660/+0x688/+0x68C,
// flags 0x80, height 1, state 11); an ancestor `other` is unchained instead.
void __thiscall SkAI_Chain(SkAI* self, SkAI* other, u8 flag);            // 0x0006DC70
// Turns towards `target` (relative to +0x6A8, which is cleared) over
// `frames` frames, or within the running motion.
void __thiscall SkAI_SetTurn(SkAI* self, s32 frames, f32 target);        // 0x0006DE9C
// The AI's position along its corridor (AIHeader.cpp's AI_GetCorridor): the
// distance from the corner (`along`), or to the next corner (unrounded).
x87 __thiscall SkAI_CorridorDistance(SkAI* self, u8 along);              // 0x0006DF43
// Per-frame physics state: the 0x400000 "ragdoll" flag of +0x5E0, two
// spring-damped offsets (+0x38C, +0x3BC), death handling (ragdoll removal,
// health 0, hurting the actor's attached objects).
void __thiscall SkAI_UpdatePhysicsState(SkAI* self);                     // 0x0006E059
// The wall direction (+0x368, horizontal, normalized) found by collision
// sweeps across the AI's probe point (+0x374) and to its sides; +0x5F8 bits
// 0x400 (done), 0x800 (side), 0x2000 (wall found). Returns it.
Vec3* __thiscall SkAI_ProbeWall(SkAI* self);                             // 0x0006E40F
// Blends `out` towards a focus point of kind 0-4 (0 the AI's origin; 1 its
// target's point +0x760 and 2 the middle of +0x7CC/+0x7D8, both in the
// local frame at +0; 3/4 the offsets +0x2F8/+0x314) by `blend`, keeping
// out.y >= minY (not for 3/4).
void __thiscall SkAI_BlendFocus(SkAI* self, Vec3* out, s32 kind, f32 minY, f32 blend);   // 0x0006E8F0

// ---- the animation library ------------------------------------------------------------------
// Loaded skeleton files (list: first +0, last +4; links +0x28/+0x2C, name +8)
// and action sets (an action table with its name at +8, files listed at
// +0x30/+0x34, a reference count at +0x38); action files keep their own
// reference count at +0x30. Names are case-insensitive.
void* __thiscall SkLib_FindSkeleton(void* self, const char* name);      // 0x0006EE26
// Adds a skeleton from `file` (relocated) or loads common\animation\<name>.asb
// (the library's default name +0xC through Identity_00040344).
void* __thiscall SkLib_AddSkeleton(void* self, const char* name, void* file);   // 0x0006EE4F
// Drops a reference to an action set; frees it and its files at 0.
void __thiscall SkLib_ReleaseSet(void* self, u8* set);                   // 0x0006EF17
u8* __thiscall SkLib_FindActionFile(void* self, u8* set, const char* name);    // 0x0006EFA6
// Adds a reference to the action file `name` of `set`, loading
// common\animation\<set>_<name>.ach (or relocating `file`) the first time.
void __thiscall SkLib_AddActionFile(void* self, u8* set, const char* name, void* file);   // 0x0006EFD0
void __thiscall SkLib_ReleaseActionFile(void* self, u8* set, const char* name);   // 0x0006F0AF
// Frames: translation `from`, y axis normalize(from - to), x = y x up, z = x x y.
void Mat4_FromYAxis(Mat4* out, const Vec3* from, const Vec3* to, const Vec3* up);   // 0x0006F11F
// z axis normalize(dir), x = up x z, y = z x x (identity translation).
void Mat4_FromZAxis(Mat4* out, const Vec3* dir, const Vec3* up);         // 0x0006F22C
// Turns bones[bone] towards `target` (yaw limited to +-40, pitch to +-8 degrees,
// relative to `ref`), carrying bones[parent] and bones[child] along with it.
void __stdcall Sk_AimBone(Mat4* bones, const Vec3* target, s32 bone, s32 parent, s32 child,
                          s32 unused, const Mat4* ref);                    // 0x0006F30A
// Poses a three-bone aiming rig (bones 0, 2 and 6): pitch and yaw towards the
// brain's target object (+0x1B4) from the actor's position; follows the mount
// matrix (actor +0x170) when there is one (hypothesis: a turret).
void __thiscall SkAI_PoseAimRig(SkAI* self, Mat4* bones);                   // 0x0006F578
// Same rig posed from stored angles (state +0xE8 pitch, +0xEC yaw, +0xF0 bone 6's
// turn); stores bone 2 into state +0xA5 with rows 1 and 2 swapped, all negated.
void __thiscall SkAI_PoseAimRigFrom(SkAI* self, Mat4* bones, u8* state);   // 0x0006F810
void __thiscall SkAI_ClampMin608(SkAI* self);                             // 0x0006FA41: +0x608 >= 3 when there is a skeleton
// Back to the starting state: skeleton for the current model, no ragdoll,
// identity +0x100 quaternion, and (outside the flying levels) the 14 points
// at +0x754 reset to the position raised by each action's height.
void __thiscall SkAI_Reset(SkAI* self);                                   // 0x0006FA58
void __thiscall SkAI_UpdateFightAI(SkAI* self, s32 mode);                 // 0x0006FB8A
// The model's hardpoint `id` (0x94-byte records at model +0x44, count u16 at +0x40):
// +0 id, +4 bone, +8 offset matrix.
s32* __thiscall SkAI_FindHardpoint(SkAI* self, s32 id);                   // 0x0006FBAA
// World matrix of hardpoint `id` (flags & 1: translation only); false without one.
bool __thiscall SkAI_GetHardpointMatrix(SkAI* self, s32 id, Mat4* out, u8 flags);   // 0x0006FBDE
// World position of hardpoint `id` (flags & 1: offset translation only).
bool __thiscall SkAI_GetHardpointPos(SkAI* self, s32 id, Vec3* out, u8 flags);   // 0x0006FD17
// The nearest (or with `first` the first) of the actor's points (actor +0x1A0:
// +0x34 count, +0x6C 0x88-byte records) of the query's type (+0x28) inside the
// query's distance, height, bearing and heading windows; NULL if none.
u8* __thiscall SkAI_FindPoint(SkAI* self, const u8* query, u8 first);   // 0x0006FE57
// The first AI (or `only`) passing the query's tests (faction, chain, flag mask
// +0x24/+0x28, priority +0, distance, height, bearing, heading windows, line of
// sight); with a preferred one (+0x660) keeps looking for it.
SkAI* __thiscall SkAI_FindTarget(SkAI* self, const u8* query, SkAI* only);   // 0x00070144
// Rotation of a four-key track at time t: s16 key times at +4..+0xA, quaternions
// at +0xC/+0x1C/+0x2C/+0x3C, slerped within the key span holding t.
void Sk_SampleQuatTrack4(const u8* track, Quat* out, f32 t);              // 0x0007056D
// The same track sampled smoothly: spline weights for the four key rotations
// (span ratios adjust the parameter), blended by successive slerps; a key whose
// weight is exactly 1 is copied.
void Sk_SampleQuatTrack4Smooth(const u8* track, Quat* out, f32 t);        // 0x000705FA
// Per frame: re-normalizes one row or column of the placement (cycling with the
// animation frame), then places the AI at its anchor (+0x214) plus the
// animation's root motion (scaled by the height) and sets +0x234 (root height).
void __thiscall SkAI_ApplyRootMotion(SkAI* self);                         // 0x00070A4C
// Moves the owner's anchor (+0x214) by the animation's root motion so far (the
// whole animation's at its last frame), or back with `undo`.
void __thiscall SkAnimInst_CommitRootMotion(SkAnimInst* self, u8 undo);   // 0x00070E37
// SkAI_BestVariant of *list (NULL without a list).
u8* __thiscall SkAI_BestVariantOf(SkAI* self, u8** list);                // 0x00071193
// Restarts the animation with motion variant `variant` (-1: chosen by the
// target's position or at random by the variants' weights; -2: keeps the
// current motion): commits the root motion so far, decodes the first keys.
void __thiscall SkAnimInst_Restart(SkAnimInst* self, s32 variant);        // 0x000711A9
// Stops an animation instance: commits its root motion, unlinks it from the
// AI's list (+0x6D4 first, +0x6D8 last, +0x6DC count), releases its cache and
// recycles it (deleted when more than 20 are spare).
void __thiscall SkAI_StopAnim(SkAI* self, SkAnimInst* inst);              // 0x00071332
// Runs an animation's event program (action +0x30) for the frames crossed
// (`prevFrame` to `frame`); `flags` collects state bits (0x80: the AI's main
// update, moves and turns are applied at the end).
void __thiscall SkAI_RunEvents(SkAI* self, SkAnimInst* inst, u8* events, s32 frame, s32 prevFrame, u32* flags);   // 0x0007AF15
// Advances one animation instance by a frame: its four fades (+4..+0x20), the
// frame (speed +0x40), the blend in/out (+0x4C, stops the animation below 0),
// the action's turn (+0x214), then its events. Nested calls are limited to 7.
void __thiscall SkAI_UpdateAnim(SkAI* self, SkAnimInst* inst);            // 0x000713E4
// Strike event: while its window lasts turns (and steps) the AI towards its
// target (+0x668); when its frames are crossed sweeps the strike point
// (physics impulse) and hits the AIs found in reach (blocked strikes, damage,
// hit reactions).
void __thiscall SkAI_EventStrike(SkAI* self, u8* ev, SkAnimInst* inst, s32 from, s32 to, s32 unused, u8* state,
                                 u8* flags);                              // 0x0007184D
// Starts a "hide node" interpolation over `frames` frames: turns by the angle
// between the placement's z axis (turned by `turn`) and the corridor normal, and
// moves onto the corridor line (`offset` from it, kept `margin` inside its ends;
// mode 1/2 select the end). Warns when the character is not hiding.
void __thiscall SkAI_StartHideInterpolate(SkAI* self, f32 frames, f32 turn, f32 offset, f32 margin,
                                          u32 mode);                      // 0x000729EE
// The player's AI only, once per actor stamp (+0x94): turns away from the wall
// found by SkAI_ProbeWall, relative to the input direction `mode & 0xF`
// (mode 0x20/0x40: one side only, 0x80: turn to the wall's tangent).
void __thiscall SkAI_SteerFromWall(SkAI* self, f32 rate, u32 mode);       // 0x00072E21
// Per frame: moves by the chain mover's velocity (+0x208), slides it along a
// wall (player-like AIs), applies gravity (+0x230) for falling action kinds
// and limits the fall speed (to 200, or 0 while damped by 0.8).
void __thiscall SkAI_ApplyVelocity(SkAI* self);                           // 0x0007304B
// The skeleton library from a spec "skel:action;action;skel2:..." (names of
// letters, digits and '_'; any other character separates): keeps a copy of the
// spec (+8) and of the first skeleton name (+0xC), adds the skeletons and their
// action files (reference counted). Returns self.
void* __thiscall SkLib_Construct(void* self, const char* spec, void* file);   // 0x000733C0
// Releases what the spec added, then every remaining set, and frees the copies.
void __thiscall SkLib_Destruct(void* self);                               // 0x000734B9
// Two-bone IK: bends `knee` about the limb's plane normal so that the end
// (foot's translation) reaches foot + move, then swings the whole limb at
// `hip` onto the goal; the foot's translation follows the knee.
void __stdcall Sk_SolveTwoBoneIK(Mat4* hip, Mat4* knee, Mat4* foot, const Vec3* move);   // 0x00073565
// Adds the face poses of the actor's lip-sync (actor +0x4DC, an LTFFile) into
// the bone rotations/translations: one face action frame per curve, weighted
// by the curve value (faded in/out over 250 ms) and summed weights (x100).
void __thiscall SkAI_ApplyLipSync(SkAI* self, Quat* rots, Vec3* trans, f32* rotWeights,
                                  f32* transWeights);                     // 0x00073ACF
// Builds the bone matrices (`bones`, `count` of them; `segments` enables the
// skeleton's extra bone segments) from the playing animations: blended per-slot
// rotations/translations (additive animations second), lip sync, the root's
// tilt and turn, bend bones, foot aiming and leg IK, grabbing hands, the head
// look (callback 0x27's point), the ragdoll; debug lines.
void __thiscall SkAI_BuildPose(SkAI* self, s32 count, u32 segments, Mat4* bones, s32 unused1, s32 unused2,
                               f32 unused3);                              // 0x00073EC5
// Per frame: picks the samplers (smooth: splines), the bone segments in use
// (+0x6F0 mask, +0x6F4 bases), poses the bones (rig, aim rig or SkAI_BuildPose)
// into the shared buffer, follows the root bone (+0x738), records velocities and
// the 14 tracked points, runs cloth, converts to skinning matrices (inverse bind
// pose) and copies them to +0x7FC. `lod` drops bones above the detail level.
void __thiscall SkAI_UpdateSkeleton(SkAI* self, u8 smooth, s32 lod);      // 0x000760AD
// Starts `action` (motion `variant`) on the AI: a recycled or new "AP_ActionPlr"
// instance, added in front (blending in, replacing the target) or at the back;
// the instances it supersedes start fading out. Returns the instance.
SkAnimInst* __thiscall SkAI_StartAnim(SkAI* self, u8* action, s32 variant, u8 front);   // 0x00076DD4
// Back to a neutral state: clears targets, IK offsets and flags, applies the
// root motion, stops the animations (`keep`: not the looping ones, +0x64 bit 8)
// and anchors the AI where it stands.
void __thiscall SkAI_ResetState(SkAI* self, u8 keep);                     // 0x00077168
// SkAI_ResetState after unchaining the AI from both sides.
void __thiscall SkAI_ResetUnchained(SkAI* self, u8 keep);                 // 0x000772C9
// Stops the AI's sound `index` (u16 id/sub pairs at +0x3EC, 7 slots) and
// moves the later ones down.
void __thiscall SkAI_StopSound(SkAI* self, u32 index);                    // 0x000772F8
// Stops all eight sound slots.
void __thiscall SkAI_StopAllSounds(SkAI* self);                           // 0x0007736C
// (Re)initializes an AI: limits, grabs, targets, placement, fight AI, chain
// links, the 14 points, head look, gravity; frees and reallocates the cloth
// buffers for the model's skeleton; resets unchained.
void __thiscall SkAI_Reinit(SkAI* self);                                  // 0x000773CD
// The AI side of the animation scripts: command `cmd & 0xFF` (bits 8-11 pick
// a chain member for some) with its parameters; returns the test or query
// result, 0 or 1 for actions.
x87 SkAI_ScriptCommand(u32 cmd, SkAI* self, f32* params);                 // 0x00077B79
// Constructs the AI for an action table (its +0x4C bone definitions): the
// skinning matrices (+0x7FC, 64 bytes per bone), empty sound slots, name
// (+0x840, 11 chars), flag bit 1 of +0x5F8; InitSkeleton and Reinit.
SkAI* __thiscall SkAI_Construct(SkAI* self, SkActionTable* table, const char* name, s32 unused, u8 flag);   // 0x0007AC8F
// Frees the matrices and cloth buffers, drops the camera focus, the fight AI.
void __thiscall SkAI_Destruct(SkAI* self);                                // 0x0007ADF3
// Records a playing sound (id, sub) in a free slot; when all eight are used,
// stops the first and puts it in the last.
void __thiscall SkAI_AddSound(SkAI* self, s32 id, s32 sub);               // 0x0007AE65
// Stops the slot holding (id, sub).
void __thiscall SkAI_StopSoundById(SkAI* self, s32 id, s32 sub);          // 0x0007AEC5
// Sound callback: event 9 (finished) frees the AI's slot.
void Sk_SoundEvent(s32 event, s32 sub, s32 id, SkAI* ai);                 // 0x0007AEF6
// Starts action `id` through its events (checked: refused while busy, else
// unchaining first); returns false when it could not.
u8 __thiscall SkAI_SetAction(SkAI* self, s32 id, u8 checked, u8 main, u8 stopAll);   // 0x0008000B
// Starts action `id` now (its animation, or its events) and records it in the
// action history; returns the playing animation.
SkAnimInst* __thiscall SkAI_StartAction(SkAI* self, s32 id, s32 variant, u8 unchain, u8 checked);   // 0x0008016C
// Hit reaction `id` from the angle and height given.
u8 __thiscall SkAI_HitReaction(SkAI* self, s32 id, f32 height, f32 angle);   // 0x00080328
// Turning to the target and the crowd pushes once a frame.
void __thiscall SkAI_UpdateCrowd(SkAI* self);                             // 0x000803C3
// The AI's update once a frame.
void __thiscall SkAI_Update(SkAI* self);                                  // 0x00080A50
