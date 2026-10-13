// FightTriangle.h - types of the first part of FightAI.cpp: the cloth (particles,
// links, spans and collision capsules on the skeleton; 0x00056DA5-0x00057F17,
// hypothesis: the coat), and the "fight triangle" of an actor (FightCom): six
// positions around the actor (two triangles of three) that other fighters are
// placed on, kept on the navigation mesh.
//
// FightCom is allocated by the actor (0x000B1110, SX2Actor.cpp, 0x200 bytes,
// debug name "FightCom", pointer at actor+0x4A8); the class name follows that
// label. "Resetting fight triangle g:%d" (0x0005E940) names the arrangement.
// Member names are descriptive; "hypothesis" marks unconfirmed meanings.
#pragma once
#include <pon/pon.h>

#include "AnimEd/FightAI.h"

// ---- views of the actor parts the triangle uses -----------------------------------------
// (The brain and agent views are FightBrain / FightAgent in FightAI.h.)
struct FightComTeam {               // actor+0x1A0
    u32 m_00;
    s32 id;                         // 0x04
};

// The navigation mesh (global object 0x00300830) and its polygons.
struct NavPoly {
    u8 m_00[0x7C];
    s32 m_7C;                       // 0x7C: copied into FightSlot::m_3C (hypothesis: poly id)

    // 0 when the straight path from `from` to `to` stays on the mesh (hypothesis).
    s32 TestPath_000A1DDB(const Vec3* from, const Vec3* to, s32 layer, s32 a4);
    // Returns a point of this polygon for `p` by value (hidden result pointer).
    Vec3* ProjectPoint_000A07FF(Vec3* result, const Vec3* p, s32 a3);
};
PON_OFFSET(NavPoly, m_7C, 0x7C);

struct NavMesh {
    // The polygon of team `team`'s mesh section that contains `pos` (NULL: none).
    NavPoly* FindPoly_000A29C1(s32 team, Vec3 pos, s32 a3, s32 a4);
};

// ---- bone frames (0x00057A47) ----------------------------------------------------------------
// A cloth particle (0x30 bytes): Verlet position and previous position, the y
// axis of the bone built on it, and its position in a capsule's frame.
struct FightPoint {
    Vec3 pos;                       // 0x00
    Vec3 prev;                      // 0x0C: position one step ago (Verlet integration)
    Vec3 m_18;                      // 0x18: y axis of the bone on this point (BuildBoneMatrices);
                                    //       the wind pushes along it (ClothStep)
    Vec3 local;                     // 0x24: position in a capsule's frame (PushBonesOutOfCapsule)
};
PON_SIZE(FightPoint, 0x30);

// A cloth vertex: the particle it drives, how its bone frame is built, and its
// rest position relative to a skeleton bone (0x50 bytes).
struct FightBoneLink {
    s32 point;                      // 0x00: the particle and matrix index (0-based)
    s32 m_04;
    s32 aim;                        // 0x08: 1-based; 0: identity (BuildBoneMatrices)
    s32 aim2;                       // 0x0C: > 0: added direction; < 0: aim from point -aim2 - 1
    s32 up;                         // 0x10
    s32 up2;                        // 0x14
    Vec3 rest;                      // 0x18: position in the bind pose
    u8 m_24[0x48 - 0x24];
    s32 bone;                       // 0x48: skeleton bone it hangs from
    u8 pinned;                      // 0x4C: moves with its bone only (not simulated)
    u8 m_4D[3];
};
PON_SIZE(FightBoneLink, 0x50);

// A constraint between two particles (0x18 bytes); the correction is shared by
// the weights. ClothStep: type (flags & 7) 0 keeps the distance, 1 only stops
// stretching; PushBonesOutOfCapsule tests the spans down to the first with flags.
struct FightBoneSpan {
    u32 flags;                      // 0x00
    f32 w0;                         // 0x04: weight of particle a
    f32 w1;                         // 0x08: weight of particle b
    s32 a;                          // 0x0C: particle indices (0-based)
    s32 b;                          // 0x10
    f32 rest;                       // 0x14: squared rest length (hypothesis)
};
PON_SIZE(FightBoneSpan, 0x18);

// A capsule on the skeleton the cloth collides with (0x2C bytes), its ends in
// the bind pose of two bones.
struct FightCapsule {
    Vec3 a;                         // 0x00
    f32 radius;                     // 0x0C
    Vec3 b;                         // 0x10
    s32 boneA;                      // 0x1C
    s32 boneB;                      // 0x20
    u8 m_24[0x2C - 0x24];
};
PON_SIZE(FightCapsule, 0x2C);

// A capsule's ends in the world, now and one step ago (0x30 bytes, ClothStep's
// second argument holds one per capsule).
struct FightCapsuleState {
    Vec3 a;
    Vec3 prevA;
    Vec3 b;
    Vec3 prevB;
};
PON_SIZE(FightCapsuleState, 0x30);

// A piece of cloth (0x80 bytes).
struct FightBoneGroup {
    s32 spanCount;                  // 0x00
    FightBoneSpan* spans;           // 0x04
    s32 capsuleCount;               // 0x08
    FightCapsule* capsules;         // 0x0C
    s32 count;                      // 0x10
    FightBoneLink* links;           // 0x14
    s32 pinnedCount;                // 0x18
    s32* pinned;                    // 0x1C: link indices
    u8 m_20[0x60 - 0x20];
    // 0x60-0x80: read from the first group only, once (ClothStep's statics)
    f32 damping;                    // 0x60
    f32 windStrength;               // 0x64
    f32 blendBase;                  // 0x68
    f32 blendScale;                 // 0x6C
    s32 iterations;                 // 0x70
    Vec3 gravity;                   // 0x74: per iteration
};
PON_SIZE(FightBoneGroup, 0x80);

// The skeleton's bind pose: 3x3 rotations and offsets per bone.
struct FightBind {
    u8 m_00[0x18];
    f32 (*rot)[9];                  // 0x18
    u8 m_1C[0x20 - 0x1C];
    Vec3* offsets;                  // 0x20
};
PON_OFFSET(FightBind, offsets, 0x20);

struct FightSkeleton {
    u8 m_00[0x10];
    s32 count;                      // 0x10
    FightBoneGroup* groups;         // 0x14
};

// The wind (global object 0x0030F890).
struct FightWind {
    s32 Query_00136580(const Vec3* pos, f32 range, f32 strength, Vec3* out, s32 a5, s32 mask, s32 a7);
};

void ClothStep(FightPoint* pts, FightCapsuleState* caps, const FightSkeleton* skel, s32* settle, f32 dt,
               Mat4* prevRoot, Mat4* bones, s32 unused, const FightBind* bind, f32* depth, f32* stretch,
               f32* windWork);                                            // 0x00057F17
void PushBonesOutOfCapsule(const Vec3* start, Vec3* end, f32 radius, const FightBoneGroup* group,
                           FightPoint* pts, f32* depth, u8 anyDirection, s32 spanCount);   // 0x00056DA5
void BuildBoneMatrices(FightPoint* pts, const FightSkeleton* skel, Mat4* out);    // 0x00057A47
void __thiscall Vec3_Normalize_00056D17(Vec3* v);

// ---- the fight triangle --------------------------------------------------------------------
#pragma pack(push, 1)

// One position of the triangle (0x44 bytes, byte-packed: the position sits at +0x0A).
struct FightSlot {
    FightActor* occupant;           // 0x00: the fighter on this position; FightCom::Clear bit 0
    f32 wait;                       // 0x04: frames to wait; counted down per update and frame
    u8 m_08;                        // 0x08: the occupant's FightAI m_450 == 1; FightCom::Clear bit 2
    u8 valid;                       // 0x09: the position is on the mesh and free
    Vec3 pos;                       // 0x0A: FightCom::Clear bit 1
    Vec3 tri[3];                    // 0x16: triangle at the position (drawn when debugging)
    s8 claim;                       // 0x3A: ranking that claims the position in PlaceSlots (-1: none;
                                    //       reset by each nav update)
    s8 claimChoice;                 // 0x3B: which of that ranking's choices it is
    s32 m_3C;                       // 0x3C: nav poly +0x7C
    s32 m_40;                       // 0x40: g_navStamp at the update (hypothesis)
};
PON_SIZE(FightSlot, 0x44);
PON_OFFSET(FightSlot, valid, 0x09);
PON_OFFSET(FightSlot, pos, 0x0A);
PON_OFFSET(FightSlot, tri, 0x16);
PON_OFFSET(FightSlot, m_3C, 0x3C);

// A ranking of the free slots by squared distance (FightCom::RankFreeSlots).
struct FightSlotRank {
    s32 index;                      // -1: none
    f32 distSq;
};
struct FightSlotRanking {
    FightActor* actor;              // 0x00: the fighter (set by PlaceSlots)
    FightSlotRank e[6];             // 0x04: nearest first, inner triangle (0-2) before outer
    f32 average;                    // 0x34: mean distance of the ranked slots
    u8 placed;                      // 0x38: PlaceSlots gave the fighter a position
    u8 m_39[3];
};
PON_SIZE(FightSlotRanking, 0x3C);
PON_OFFSET(FightSlotRanking, e, 0x04);
PON_OFFSET(FightSlotRanking, average, 0x34);

class FightCom {
public:
    FightCom(FightActor* actor);                            // 0x0005E854

    // Clears fields of every slot: bit 0 the occupant, bit 1 the position, bit 2
    // m_08 and m_04[i]; -1 clears the slots completely.
    void Clear(u32 mask);                                   // 0x0005965D
    void BuildSlotTriangle(s32 i, f32 width, f32 depth);    // 0x00059952
    s32 CountObstacles(Vec3 pos, f32 radius);               // 0x00059CDA (does not use this)
    bool IsTargetOfOthers();                                // 0x00059D1C
    void UpdateSlot(s32 i, NavPoly* actorPoly);             // 0x00059D9A
    void SlotOffset(Vec3* out, s32 i, f32 x, f32 y, f32 z); // 0x00059F89 (does not use this)
    bool IsOffAxis(Vec3 dir);                               // 0x0005A073
    void CompactSlots();                                    // 0x0005A0C3
    void RotateSlots(s32 first, FightActor* unused);        // 0x0005A260
    s32 FindSlot(FightActor* occupant);                     // 0x0005A4BB
    f32 RankFreeSlots(FightActor* actor, FightSlotRanking* out);   // 0x0005A4D7
    bool Rebuild();                                         // 0x0005E940: "Resetting fight triangle"
    void PlaceSlots();                                      // 0x0005F0B2
    void DirectFighters();                                  // 0x0005F719
    void Update();                                          // 0x00061373

    FightActor* m_actor;            // 0x000: owner
    FightActor* m_waiting[6];       // 0x004: fighters without a position (PlaceSlots); Clear bit 2
    FightSlot slots[6];             // 0x01C: 0-2 inner triangle, 3-5 outer
    f32 m_slotRange[6];             // 0x1B4: 140, 180, 180, 240, 250, 260: a fighter in range of its slot stays
    u8 m_1CC;
    s8 m_navWait[6];                // 0x1CD: updates until a slot's obstacles are counted again
    u8 m_1D3;
    f32 m_1D4;                      // 0x1D4: heading of the triangle relative to the target's (degrees)
    f32 m_1D8;                      // 0x1D8: copy of m_1D4 while m_1E8 is set (rotates an unused side vector)
    f32 m_1DC;                      // 0x1DC: heading of the target direction (degrees)
    f32 m_1E0;                      // 0x1E0: 6: degrees turned per update
    f32 m_1E4;                      // 0x1E4: 25: heading difference that starts a turn
    u8 m_1E8;                       // 0x1E8: 1: keep m_1D8 = m_1D4
    u8 m_1E9[3];
    s32 m_1EC;                      // 0x1EC: next slot to re-place; -1: all
    u8 m_1F0;                       // 0x1F0: 1: face the target at once (no turning)
    Vec3 m_1F1;                     // 0x1F1: direction IsOffAxis measures against
    u8 m_1FD[3];
};
PON_OFFSET(FightCom, slots, 0x1C);
PON_OFFSET(FightCom, m_slotRange, 0x1B4);
PON_OFFSET(FightCom, m_navWait, 0x1CD);
PON_OFFSET(FightCom, m_1D4, 0x1D4);
PON_OFFSET(FightCom, m_1EC, 0x1EC);
PON_OFFSET(FightCom, m_1F1, 0x1F1);
PON_SIZE(FightCom, 0x200);

#pragma pack(pop)

// Quaternion slerp (0x00057DBB, thiscall; an out-of-line math helper).
void __thiscall Quat_Slerp_00057DBB(Quat* self, const Quat* a, const Quat* b, f32 t);

// The slot's default constructor (0x00059644): constructs the three triangle
// corners through the array constructor helper (Vec3 has an empty out-of-line
// constructor). Written as a function because FightCom constructs its slot
// array through the same helper, by address.
FightSlot* __thiscall FightSlot_Construct(FightSlot* self);
