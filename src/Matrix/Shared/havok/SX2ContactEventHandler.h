// SX2ContactEventHandler.h - the physics world's contact listener (RTTI
// SX2ContactEventHandler: hkCollisionListener at +0, vftable 0x0029F27C;
// hkWorldPostSimulationListener at +4, 0x0029F270) and the two Havok listener
// interfaces (RTTI hkCollisionListener 0x0029F260, hkWorldPostSimulationListener
// 0x0029F254). Slot names are hypotheses from their use.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "Matrix/Shared/havok/SX2CollisionMesh.h"

#ifdef SX2_EMIT_CONTACT_COPIES
#define SX2_COPY_CONTACT __attribute__((used))
#else
#define SX2_COPY_CONTACT
#endif

// A contact point: position, normal.
struct hkContactPoint {
    hkVector4 m_position;   // 0x00
    hkVector4 m_normal;     // 0x10
};

// The event of a new contact point between two collision bodies (collidable
// chains: the root, without parent, owns the object).
struct hkContactPointAddedEvent {
    u8 m_00[8];
    hkCollidable* m_bodyA;        // 0x08
    hkCollidable* m_bodyB;        // 0x0C
    u32 m_10;
    hkContactPoint* m_contact;    // 0x14
    u32 m_18;
    f32 m_projectedVelocity;      // 0x1C
    s32 m_status;                 // 0x20: set to 1 to reject (hypothesis), 0 to keep
};
PON_OFFSET(hkContactPointAddedEvent, m_status, 0x20);

// hkCollisionListener: no destructor; slot 0 a contact point was added, slot 1
// (pure, unused here), slot 2 (empty in the game's listener).
class hkCollisionListener {
public:
    virtual void contactPointAddedCallback(hkContactPointAddedEvent& event);   // slot 0
    virtual void contactPointConfirmedCallback(void* event);                   // slot 1
    virtual void contactPointRemovedCallback(void* event);                     // slot 2
};

// hkWorldPostSimulationListener: virtual destructor (deleting destructor
// 0x00100DB4, global operator delete), slot 1 after each simulation step.
class hkWorldPostSimulationListener {
public:
    virtual ~hkWorldPostSimulationListener();                                   // 0x00100DAD (out of line)
    virtual void postSimulationCallback(void* a, void* b);                      // slot 1 (two words popped)
};
// The empty statement keeps clang's vftable store (MSVC restores it).
inline SX2_COPY_CONTACT hkWorldPostSimulationListener::~hkWorldPostSimulationListener() {
    ;
}

// Collects the type 8 bodies whose impacts count during a step and notifies
// them after it (SX2RigidBody slot 9); flattens contacts of type 2-4 bodies
// with the level background's triangles and plays impact sounds.
// 0x110 bytes, created by the SX2Physics constructor (0x0010A453).
class SX2ContactEventHandler : public hkCollisionListener, public hkWorldPostSimulationListener {
public:
    SX2ContactEventHandler(SX2Physics* physics);                               // 0x00100E28
    ~SX2ContactEventHandler();                                                 // 0x00100E70

    void contactPointAddedCallback(hkContactPointAddedEvent& event) override;   // 0x00100FA4
    void postSimulationCallback(void* a, void* b) override;                     // 0x00100DD1

    void AddTouchedBody(SX2RigidBody* body);                                   // 0x00100DFD
    // The normal of a mesh triangle (cross product of its edges, into
    // `normal`) dotted with the contact normal. `this` is not used.
    f32 TriangleNormalDot(const hkContactPoint* contact, u32 triangle, const SX2CollisionMesh* mesh,
                          hkVector4* normal);                                  // 0x00100E82

    SX2Physics* m_physics;          // 0x08
    s32 m_count;                    // 0x0C
    SX2RigidBody* m_touched[64];    // 0x10 (no bound check)
};
PON_OFFSET(SX2ContactEventHandler, m_count, 0x0C);
PON_SIZE(SX2ContactEventHandler, 0x110);
