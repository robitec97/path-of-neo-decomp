// SX2CollisionFilter.h - the game's Havok collision filter (RTTI
// SX2CollisionFilter, vftables 0x0029EFD4 / CC / C0 / B4 / AC) and the Havok
// filter interfaces it implements (RTTI hkCollidableCollidableFilter,
// hkShapeCollectionFilter, hkRayShapeCollectionFilter, hkRayCollidableFilter,
// hkCollisionFilter). Layouts, slots and argument counts come from this
// file's code; method names are Havok-style hypotheses except the class names.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"

// The 12 x 12 table of collision groups that collide (bytes, symmetric as
// filled by the constructor; indexed [first][second] as the callers do). A
// rigid body's group is its SX2RigidBody type (+0xA0), a phantom's its
// collision filter info.
extern u8 g_sx2CollisionGroups_0030BD90[12][12];
PON_REF(0x0030BD90, &g_sx2CollisionGroups_0030BD90);

// A constraint between two entities (hkConstraint): slot 8 returns its type
// (SX2BreakableHinge's slot 8 is 0x001ACCA0 = 2; 11 is skipped by the filter).
class hkConstraintView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual s32 getType();   // slot 8 (+0x20)

    u8 m_04[0x0C - 0x04];
    hkEntity* m_entityA;     // 0x0C
    hkEntity* m_entityB;     // 0x10
};
PON_OFFSET(hkConstraintView, m_entityB, 0x10);

// The fields of hkEntity this file reads besides HavokLib.h's: the constraints
// the entity takes part in.
struct hkEntityConstraintsView {
    u8 m_00[0x88];
    hkArray<hkConstraintView*> m_constraints;   // 0x88
};

// What a loaded level object's record (+0x80) holds at +0x20: a float whose
// integer value carries flags (bit 1: does not collide with other such objects
// while both are constrained bodies of type 8; meaning hypothesis).
struct SX2ObjectRecordView {
    u8 m_00[0x20];
    f32 m_flags;   // 0x20
};
struct SX2LoadedObjectFilterView {
    u8 m_00[0x80];
    SX2ObjectRecordView* m_80;   // 0x80
};

// The rigid-body subclass field the filter reads at +0xD8 (SX2ObjHeaderBody;
// hypothesis): 0 none, 1 = does not collide with type 5 bodies carrying
// property 0x13B41 = 0x23.
struct SX2RigidBodyFilterView {
    u8 m_00[0xD8];
    s32 m_D8;
};

// The user data of a world ray cast (input +0x24): the filter stores the hit
// object at +8 and asks the object (slot 15) with the word at +4.
struct SX2RayCastUserData {
    u32 m_00;
    s32 m_04;          // passed to SX2RigidBody slot 15
    hkWorldObject* m_08;
};
struct hkWorldRayCastInputView {
    u8 m_00[0x24];
    SX2RayCastUserData* m_userData;   // 0x24
};

// ---- Havok filter interfaces ------------------------------------------------------
// MSVC returns hkBool through a hidden pointer; it is explicit here. The query
// slots are pure virtual in the original (_purecall in the vftables); they are
// declared non-pure because clang compiles the deleting destructor of an
// abstract class to a trap.
class hkCollidableCollidableFilter {
public:
    virtual hkBool* isCollisionEnabled(hkBool* result, const hkCollidable& a, const hkCollidable& b) const;
};

class hkShapeCollectionFilter {
public:
    hkShapeCollectionFilter() {}
    virtual hkBool* isCollisionEnabled(hkBool* result, const void* input, const void* bodyA, const void* bodyB,
                                       const void* collection, u32 key) const;
    virtual ~hkShapeCollectionFilter();   // deleting destructor 0x000FF1C5 (global operator delete)
};
inline hkShapeCollectionFilter::~hkShapeCollectionFilter() {
    ;
}

class hkRayShapeCollectionFilter {
public:
    hkRayShapeCollectionFilter() {}
    virtual hkBool* isCollisionEnabled(hkBool* result, const void* input, const hkShape& collection,
                                       u32 key) const;
    virtual ~hkRayShapeCollectionFilter();   // deleting destructor 0x000FF1E2 (global operator delete)
};
inline hkRayShapeCollectionFilter::~hkRayShapeCollectionFilter() {
    ;
}

class hkRayCollidableFilter {
public:
    virtual hkBool* isCollisionEnabled(hkBool* result, const hkWorldRayCastInputView& input,
                                       const hkCollidable& collidable) const;
};

// hkSerializable at +0, then the four interfaces at +8, +0xC, +0x10, +0x14.
// Allocated in memory class 0x22.
class hkCollisionFilter : public hkSerializable,
                          public hkCollidableCollidableFilter,
                          public hkShapeCollectionFilter,
                          public hkRayShapeCollectionFilter,
                          public hkRayCollidableFilter {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkCollisionFilter();    // 0x000FF2D7
    ~hkCollisionFilter();   // 0x000FF1FF
};
PON_SIZE(hkCollisionFilter, 0x18);

// ---- SX2CollisionFilter -----------------------------------------------------------
// Created by the SX2Physics constructor (0x0010A510, stored at SX2Physics+0x1C).
class SX2CollisionFilter : public hkCollisionFilter {
public:
    SX2CollisionFilter();    // 0x000FF634
    ~SX2CollisionFilter();   // 0x000FF845

    hkBool* isCollisionEnabled(hkBool* result, const hkCollidable& a, const hkCollidable& b) const override;
    hkBool* isCollisionEnabled(hkBool* result, const void* input, const void* bodyA, const void* bodyB,
                               const void* collection, u32 key) const override;
    hkBool* isCollisionEnabled(hkBool* result, const void* input, const hkShape& collection,
                               u32 key) const override;
    hkBool* isCollisionEnabled(hkBool* result, const hkWorldRayCastInputView& input,
                               const hkCollidable& collidable) const override;

    u8 m_enabled;   // 0x18: 1; every query answers false while 0
    u8 m_19[3];
};
PON_OFFSET(SX2CollisionFilter, m_enabled, 0x18);
PON_SIZE(SX2CollisionFilter, 0x1C);
