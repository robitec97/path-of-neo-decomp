// hkMotions.h - the library's view of Havok's rigid body motions
// (src/havok/hkdynamics/motion/hkMotions.cpp, 0x001B3320-0x001B5D2F) and of the
// per-body block they exchange with the constraint solver.
//
// The game declares hkMotion (Matrix/Shared/havok/HavokLib.h) with the slots it
// calls; the library code here uses hkRigidMotion, a view of the same object
// with every slot of hkMotion's vftable (0x002B25A0) and the fields its methods
// use. The concrete classes are named after the MotionType enum strings
// ("MOTION_SPHERE_INERTIA", "MOTION_STABILIZED_SPHERE_INERTIA",
// "MOTION_BOX_INERTIA", "MOTION_STABILIZED_BOX_INERTIA", "MOTION_KEYFRAMED",
// "MOTION_FIXED" at 0x002A2CEC-0x002A2DA0; getType returns 2-7 in that order);
// class, method and field names are hypotheses unless a comment gives evidence.
//
// Float code: vectors are packed SSE (operand order as in the original); the
// scalar step factors are x87 (53-bit), rounded where the original stores them.
#pragma once
#include "havok/hkdynamics/hkdynamics.h"

// ---- the solver's per-body block (0x80 bytes) -------------------------------------------------
// Written by the motions' slot 3 before the solver runs and read back by slot 4
// (docs/findings/hkSolve.md: the accumulators). The solver step 0x001B5D30
// writes one for the fixed world (type 2, all zero) and ends the list with a
// type 3 byte.
struct hkSolverBody {
    u8 m_type;                       // 0x00: 2 a body
    u8 m_01[0x0C - 0x01];
    u8 m_noMatrix;                   // 0x0C: 1 the matrix is the identity (sphere, keyframed)
    u8 m_0D[0x10 - 0x0D];
    hkVector4 m_linearVelocity;      // 0x10
    hkVector4 m_angularVelocity;     // 0x20: in the body's frame (m_matrix * world)
    hkVector4 m_invInertiaAndMass;   // 0x30: diagonal inverse inertia, w the inverse mass
    // Before solving: the centre of mass and the rotation into the body's frame
    // (R^T). Slot 4 reads +0x40 / +0x50 as the velocities to integrate with.
    hkVector4 m_centerOfMass;        // 0x40
    hkMatrix3 m_matrix;              // 0x50
};
PON_SIZE(hkSolverBody, 0x80);
PON_OFFSET(hkSolverBody, m_invInertiaAndMass, 0x30);

// ---- the motions ----------------------------------------------------------------------------
// hkMotion's vftable slots (0x002B25A0; derived vftables 0x002B2620 sphere,
// 0x002B26A0 stabilized sphere, 0x002B3180 keyframed, 0x002B3228 fixed,
// 0x002B3328 box, 0x002B32A8 stabilized box). Declared pure here: the objects
// are only built by the constructors below, which store the original vftables.
class hkRigidMotionSlots : public hkBaseObject {
public:
    // Slot 1: positions from the velocities over one step.
    virtual void integrate(const hkStepInfo& info) = 0;
    // Slot 2: velocities from the forces, gravity and damping over one step.
    virtual void integrateVelocity(const hkStepInfo& info, const hkVector4& gravity) = 0;
    // Slot 3: slot 2's work, then this body's solver block; returns the next block.
    virtual hkSolverBody* exportToSolver(const hkStepInfo& info, const hkVector4& gravity, hkSolverBody* body) = 0;
    // Slot 4: the solver's velocities (scaled), then slot 1's work; returns the next block.
    virtual hkSolverBody* importFromSolver(const hkStepInfo& info, f32 scale, hkSolverBody* body) = 0;
    virtual int getSolverBlockSize() = 0;                                  // slot 5: 0x80
    virtual int getType() = 0;                                             // slot 6: MotionType
    virtual void setMass(f32 mass) = 0;                                    // slot 7
    virtual void setMassInv(f32 massInv) = 0;                              // slot 8
    virtual void getInertiaLocal(hkMatrix3& out) = 0;                      // slot 9
    virtual void getInertiaWorld(hkMatrix3& out) = 0;                      // slot 10
    virtual void setInertiaLocal(const hkMatrix3& inertia) = 0;            // slot 11
    virtual void setInertiaInvLocal(const hkMatrix3& inertiaInv) = 0;      // slot 12
    virtual void getInertiaInvLocal(hkMatrix3& out) = 0;                   // slot 13
    virtual void getInertiaInvWorld(hkMatrix3& out) = 0;                   // slot 14
    virtual void setCenterOfMassInLocal(const hkVector4& com) = 0;         // slot 15
    virtual void setPosition(const hkVector4& position) = 0;               // slot 16
    virtual void setRotation(const hkQuaternion& rotation) = 0;            // slot 17
    virtual void setPositionAndRotation(const hkVector4& position, const hkQuaternion& rotation) = 0;   // 18
    virtual void setTransform(const hkTransform& transform) = 0;           // slot 19
    virtual void setLinearVelocity(const hkVector4& v) = 0;                // slot 20
    virtual void setAngularVelocity(const hkVector4& w) = 0;               // slot 21
    virtual void getPointVelocity(const hkVector4& p, hkVector4& out) = 0; // slot 22
    virtual void applyLinearImpulse(const hkVector4& impulse) = 0;         // slot 23
    virtual void applyPointImpulse(const hkVector4& impulse, const hkVector4& p) = 0;   // slot 24
    virtual void applyAngularImpulse(const hkVector4& impulse) = 0;        // slot 25
    virtual void applyForceAtPoint(const hkVector4& force, const hkVector4& p) = 0;     // slot 26
    virtual void applyForce(const hkVector4& force) = 0;                   // slot 27
    virtual void applyTorque(const hkVector4& torque) = 0;                 // slot 28
    // Slot 29: steps back to the start of the step (-b * time) with the saved
    // velocities, then forward by a * b; the time becomes a.
    virtual void restep(f32 a, f32 b) = 0;
    virtual void getMotionStateCopy(class hkRigidMotion* out) = 0;         // slot 30: copies +0x30..+0xBF
};

// The fields every motion has (0xC0 bytes; constructor 0x001AE8E0, part 2).
class hkRigidMotion : public hkRigidMotionSlots {
public:
    // The common methods (vftable 0x002B25A0 and every derived one).
    void setMass(f32 mass) override;                                        // 0x001B3730
    void setMassInv(f32 massInv) override;                                  // 0x001B3770
    void setCenterOfMassInLocal(const hkVector4& com) override;             // 0x001B3780
    void setPosition(const hkVector4& position) override;                   // 0x001B37D0
    void setRotation(const hkQuaternion& rotation) override;                // 0x001B3820
    void setPositionAndRotation(const hkVector4& position, const hkQuaternion& rotation) override;   // 0x001B3870
    void setTransform(const hkTransform& transform) override;               // 0x001B39F0
    void setLinearVelocity(const hkVector4& v) override;                    // 0x001B38C0
    void setAngularVelocity(const hkVector4& w) override;                   // 0x001B38D0
    void getPointVelocity(const hkVector4& p, hkVector4& out) override;     // 0x001B38E0
    void applyLinearImpulse(const hkVector4& impulse) override;             // 0x001B3940
    void getMotionStateCopy(hkRigidMotion* out) override;                   // 0x001B3980

    u16 m_memSizeAndFlags;          // 0x04: the allocation size (class operator new)
    s16 m_referenceCount;           // 0x06 (not set by the constructors)
    u32 m_08;                       // 0x08: cleared by the constructor
    f32 m_angularStepFactor;        // 0x0C: 1.0; +0x6C = it * dt * |w|
    f32 m_inertiaInv;               // 0x10: sphere: the inverse inertia; box -1, keyframed 0
    f32 m_linearDamping;            // 0x14
    f32 m_angularDamping;           // 0x18
    u32 m_1C;
    hkVector4 m_centerOfMassLocal;  // 0x20: w (0x2C) the inverse mass
    hkQuaternion m_rotation;        // 0x30
    hkVector4 m_linearVelocity;     // 0x40
    hkVector4 m_angularVelocity;    // 0x50
    hkVector4 m_previousCenterOfMass;   // 0x60: w (0x6C) the angular distance of the last step
                                        // (teleports add 1000000)
    hkVector4 m_centerOfMassWorld;  // 0x70: w (0x7C) the time within the step (0 after a teleport)
    hkTransform m_transform;        // 0x80: translation (0xB0) = position
};
PON_OFFSET(hkRigidMotion, m_angularStepFactor, 0x0C);
PON_OFFSET(hkRigidMotion, m_centerOfMassLocal, 0x20);
PON_OFFSET(hkRigidMotion, m_previousCenterOfMass, 0x60);
PON_OFFSET(hkRigidMotion, m_transform, 0x80);
PON_SIZE(hkRigidMotion, 0xC0);

// The base constructor (part 2's range): position, rotation (thiscall, ret 8).
hkRigidMotion* __thiscall hkRigidMotion_ctor_001AE8E0(hkRigidMotion* self, const hkVector4& position,
                                                      const hkQuaternion& rotation);
PON_REF(0x001AE8E0, &hkRigidMotion_ctor_001AE8E0);

// MOTION_KEYFRAMED (vftable 0x002B3180; 0xD0 bytes): no inertia, no mass; the
// solver sees it as an infinitely heavy body moving with its velocities.
class hkKeyframedRigidMotion : public hkRigidMotion {
public:
    void integrate(const hkStepInfo& info) override;                                                   // 0x001B3600
    hkSolverBody* exportToSolver(const hkStepInfo& info, const hkVector4& gravity, hkSolverBody* body) override;   // 0x001B3460
    hkSolverBody* importFromSolver(const hkStepInfo& info, f32 scale, hkSolverBody* body) override;     // 0x001B34C0
    // Slot 31 (keyframed and fixed only): takes the inertia factor, centre of
    // mass and positions of another motion.
    virtual void setStoredMotion(hkRigidMotion* motion);                                               // 0x001B4BE0
    hkRigidMotion* m_storedMotion;   // 0xC0
    u8 m_C4[0xD0 - 0xC4];
};
PON_SIZE(hkKeyframedRigidMotion, 0xD0);

// MOTION_FIXED (vftable 0x002B3228; a keyframed motion that never moves).
class hkFixedRigidMotion : public hkKeyframedRigidMotion {
public:
    hkSolverBody* exportToSolver(const hkStepInfo& info, const hkVector4& gravity, hkSolverBody* body) override;   // 0x001B4BA0
    hkSolverBody* importFromSolver(const hkStepInfo& info, f32 scale, hkSolverBody* body) override;     // 0x001B4AC0
    void getMotionStateCopy(hkRigidMotion* out) override;                                              // 0x001B4C20
};

// MOTION_SPHERE_INERTIA (vftable 0x002B2620; 0x100 bytes): one inverse inertia
// scalar (+0x10).
class hkSphereMotion : public hkRigidMotion {
public:
    void integrate(const hkStepInfo& info) override;                                                   // 0x001B4390
    void integrateVelocity(const hkStepInfo& info, const hkVector4& gravity) override;                  // 0x001B40F0
    hkSolverBody* exportToSolver(const hkStepInfo& info, const hkVector4& gravity, hkSolverBody* body) override;   // 0x001B4210
    hkSolverBody* importFromSolver(const hkStepInfo& info, f32 scale, hkSolverBody* body) override;     // 0x001B44F0
    void getInertiaLocal(hkMatrix3& out) override;            // 0x001B3E40 (also slot 10)
    void setInertiaLocal(const hkMatrix3& inertia) override;  // 0x001B3E70
    void setInertiaInvLocal(const hkMatrix3& inertiaInv) override;   // 0x001B3ED0
    void getInertiaInvLocal(hkMatrix3& out) override;         // 0x001B3F10 (also slot 14)
    void applyPointImpulse(const hkVector4& impulse, const hkVector4& p) override;   // 0x001B3F40
    void applyAngularImpulse(const hkVector4& impulse) override;                     // 0x001B3FD0
    void applyForceAtPoint(const hkVector4& force, const hkVector4& p) override;     // 0x001B4040
    void applyForce(const hkVector4& force) override;                                // 0x001B4010
    void applyTorque(const hkVector4& torque) override;                              // 0x001B40C0
    void restep(f32 a, f32 b) override;                                              // 0x001B46D0
    hkVector4 m_force;              // 0xC0
    hkVector4 m_torque;             // 0xD0: w (0xDC) 1.0 once a torque was applied
    hkVector4 m_savedLinearVelocity;    // 0xE0: the velocities the last step used
    hkVector4 m_savedAngularVelocity;   // 0xF0
};
PON_SIZE(hkSphereMotion, 0x100);

// MOTION_STABILIZED_SPHERE_INERTIA (vftable 0x002B26A0): the solver's
// velocities are kept as they are integrated.
class hkStabilizedSphereMotion : public hkSphereMotion {
public:
    hkSolverBody* importFromSolver(const hkStepInfo& info, f32 scale, hkSolverBody* body) override;     // 0x001B4920
};

// MOTION_BOX_INERTIA (vftable 0x002B3328; 0x110 bytes): a diagonal inverse
// inertia in the body's frame.
class hkBoxMotion : public hkRigidMotion {
public:
    void integrate(const hkStepInfo& info) override;                                                   // 0x001B5440
    void integrateVelocity(const hkStepInfo& info, const hkVector4& gravity) override;                  // 0x001B55A0
    hkSolverBody* exportToSolver(const hkStepInfo& info, const hkVector4& gravity, hkSolverBody* body) override;   // 0x001B56E0
    hkSolverBody* importFromSolver(const hkStepInfo& info, f32 scale, hkSolverBody* body) override;     // 0x001B58A0
    void setMass(f32 mass) override;                          // 0x001B4E90
    void setMassInv(f32 massInv) override;                    // 0x001B5060
    void getInertiaLocal(hkMatrix3& out) override;            // 0x001B4EB0
    void getInertiaWorld(hkMatrix3& out) override;            // 0x001B5000
    void setInertiaLocal(const hkMatrix3& inertia) override;  // 0x001B51D0
    void setInertiaInvLocal(const hkMatrix3& inertiaInv) override;   // 0x001B5220
    void getInertiaInvLocal(hkMatrix3& out) override;         // 0x001B4F10
    void getInertiaInvWorld(hkMatrix3& out) override;         // 0x001B4F60
    void applyPointImpulse(const hkVector4& impulse, const hkVector4& p) override;   // 0x001B5250
    void applyAngularImpulse(const hkVector4& impulse) override;                     // 0x001B5370
    void applyForceAtPoint(const hkVector4& force, const hkVector4& p) override;     // 0x001B50B0
    void applyForce(const hkVector4& force) override;                                // 0x001B5080
    void applyTorque(const hkVector4& torque) override;                              // 0x001B5130
    void restep(f32 a, f32 b) override;                                              // 0x001B5AE0
    hkVector4 m_savedLinearVelocity;    // 0xC0
    hkVector4 m_savedAngularVelocity;   // 0xD0
    hkVector4 m_inertiaInvLocal;    // 0xE0: diagonal; w (0xEC) the inverse mass again
    hkVector4 m_force;              // 0xF0
    hkVector4 m_torque;             // 0x100: w (0x10C) 1.0 once a torque was applied
};
PON_SIZE(hkBoxMotion, 0x110);

// MOTION_STABILIZED_BOX_INERTIA (vftable 0x002B32A8).
class hkStabilizedBoxMotion : public hkBoxMotion {
public:
    hkSolverBody* importFromSolver(const hkStepInfo& info, f32 scale, hkSolverBody* body) override;     // 0x001B4CB0
};

// Constructors (thiscall: position, rotation; ret 8) and the fixed motion's
// destructors.
hkKeyframedRigidMotion* __thiscall hkKeyframedRigidMotion_ctor_001B33F0(hkKeyframedRigidMotion* self,
                                                                        const hkVector4& position,
                                                                        const hkQuaternion& rotation);
hkFixedRigidMotion* __thiscall hkFixedRigidMotion_ctor_001B4AE0(hkFixedRigidMotion* self, const hkVector4& position,
                                                                const hkQuaternion& rotation);
hkBoxMotion* __thiscall hkBoxMotion_ctor_001B5160(hkBoxMotion* self, const hkVector4& position,
                                                  const hkQuaternion& rotation);
hkStabilizedBoxMotion* __thiscall hkStabilizedBoxMotion_ctor_001B4C90(hkStabilizedBoxMotion* self,
                                                                      const hkVector4& position,
                                                                      const hkQuaternion& rotation);

// The quaternion product this = q1 * q2 (an out-of-line copy of the inline
// hkQuaternion::setMul).
void __thiscall hkQuaternion_setMul_001B3330(hkQuaternion* self, const hkQuaternion& q1, const hkQuaternion& q2);
