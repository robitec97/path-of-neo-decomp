// SX2PhysicsLib.h - Havok library declarations and views shared by SX2Physics.cpp
// and SX2CharacterRigidBody.cpp (library functions bound to their addresses,
// construction infos, motion / body views and the inline Havok header code both
// files use). Library names and fields are descriptive (hypotheses) unless
// they come from RTTI.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2Physics.h"
#include "unknown/VectorMath.h"

class hkCollisionFilter;
class hkCollisionListener;
class hkWorldPostSimulationListener;
struct hkConstraintPhysicsView;

// ---- library functions and globals --------------------------------------------------------
// Havok's zero vector (library global).
extern hkVector4 g_hkZero_0037B7C0;
PON_REF(0x0037B7C0, &g_hkZero_0037B7C0);
// hkRigidBody method (library): switches the body's motion (keyframed / dynamic;
// meaning hypothesis, as SX2LevitateLaunchAction.h).
void __thiscall hkRigidBody_SetMotionMode_001AEAA0(hkEntity* body, s32 mode);
PON_REF(0x001AEAA0, &hkRigidBody_SetMotionMode_001AEAA0);

// hkVector4 / hkTransform library methods (thiscall, `this` the result).
void __thiscall hkVector4_setTransformedInversePos_001B6A20(hkVector4* out, const hkTransform* t, const hkVector4* v);
PON_REF(0x001B6A20, &hkVector4_setTransformedInversePos_001B6A20);
void __thiscall hkVector4_setRotatedInverseDir_001B6AF0(hkVector4* out, const hkTransform* t, const hkVector4* v);
PON_REF(0x001B6AF0, &hkVector4_setRotatedInverseDir_001B6AF0);
void __thiscall hkVector4_setRotatedDir_001B6AA0(hkVector4* out, const hkTransform* t, const hkVector4* v);
PON_REF(0x001B6AA0, &hkVector4_setRotatedDir_001B6AA0);
void __thiscall hkVector4_setTransformedPos_001B69D0(hkVector4* out, const hkTransform* t, const hkVector4* v);
PON_REF(0x001B69D0, &hkVector4_setTransformedPos_001B69D0);
void __thiscall hkTransform_setInverse_001B67F0(hkTransform* out, const hkTransform* t);
PON_REF(0x001B67F0, &hkTransform_setInverse_001B67F0);

// World methods (library, thiscall).
hkRigidBody* __thiscall hkWorld_getFixedRigidBody_001A6860(hkWorld* world);
PON_REF(0x001A6860, &hkWorld_getFixedRigidBody_001A6860);
void __thiscall hkWorld_removePhantom_001A8D10(hkWorld* world, hkPhantom* phantom);
PON_REF(0x001A8D10, &hkWorld_removePhantom_001A8D10);
void __thiscall hkWorld_activateIsland_001A72B0(hkWorld* world, hkSimulationIsland* island);
PON_REF(0x001A72B0, &hkWorld_activateIsland_001A72B0);

void __thiscall hkWorld_addEntity_001A9A10(hkWorld* world, hkEntity* entity);
PON_REF(0x001A9A10, &hkWorld_addEntity_001A9A10);
hkBool* __thiscall hkWorld_removeEntity_001A9F30(hkWorld* world, hkBool* result, hkEntity* entity);
PON_REF(0x001A9F30, &hkWorld_removeEntity_001A9F30);
hkBool* __thiscall hkWorld_removeConstraint_001A7010(hkWorld* world, hkBool* result, hkConstraintPhysicsView* c);
PON_REF(0x001A7010, &hkWorld_removeConstraint_001A7010);
void __thiscall hkWorld_addConstraint_001A78D0(hkWorld* world, hkConstraintPhysicsView* c);
PON_REF(0x001A78D0, &hkWorld_addConstraint_001A78D0);
void __thiscall hkWorld_addAction_001A8AE0(hkWorld* world, hkAction* action);
PON_REF(0x001A8AE0, &hkWorld_addAction_001A8AE0);
void __thiscall hkWorld_addConstraintListener_001A6440(hkWorld* world, hkConstraintListener* listener);
PON_REF(0x001A6440, &hkWorld_addConstraintListener_001A6440);
// Steps the world (library).
void __thiscall hkWorld_stepDeltaTime_001AB700(hkWorld* world, f32 deltaTime);
PON_REF(0x001AB700, &hkWorld_stepDeltaTime_001AB700);
// Activates the island of an entity (hypothesis; the flag is an hkBool by value).
void __thiscall hkWorld_activateEntityIsland_001A99E0(hkWorld* world, hkEntity* entity, hkBool flag);
PON_REF(0x001A99E0, &hkWorld_activateEntityIsland_001A99E0);
// hkEntity method run on bodies added while the level loads (meaning unknown).
void __thiscall hkEntity_Fn_001A6240(hkEntity* entity);
PON_REF(0x001A6240, &hkEntity_Fn_001A6240);
// hkArray growth (library, cdecl): room for one more element.
void hkArray_reserveMore_00184D90(void* array, int elementSize);
PON_REF(0x00184D90, &hkArray_reserveMore_00184D90);

// Game -> Havok point (SX2CharacterController.cpp).
hkVector4* GameToHavokPoint(hkVector4* result, const hkVector4* v);   // 0x000FCABB

// The rigid body construction info (library constructor 0x001A6110; its
// destructor is the world-object info's 0x000FB18E, SX2BroadPhaseBorder.cpp).
struct hkRigidBodyCinfo {
    hkRigidBodyCinfo();     // 0x001A6110
    ~hkRigidBodyCinfo();    // 0x000FB18E
    u32 m_00;
    hkShape* m_shape;       // 0x04
    u8 m_08[0x20 - 0x08];
    hkVector4 m_position;   // 0x20
    hkVector4 m_rotation;   // 0x30: quaternion (x, y, z, w)
    u8 m_40[0x60 - 0x40];
    hkVector4 m_inertia[3]; // 0x60
    u8 m_90[0xA0 - 0x90];
    f32 m_mass;             // 0xA0
    f32 m_A4;               // 0xA4
    f32 m_A8;               // 0xA8
    f32 m_AC;               // 0xAC: 1.0 for the background (hypothesis: friction)
    f32 m_B0;               // 0xB0: 1.0 for the background (hypothesis: restitution)
    u8 m_motionType;        // 0xB4: 7 for the background
    u8 m_B5[0xC0 - 0xB5];
};
PON_OFFSET(hkRigidBodyCinfo, m_motionType, 0xB4);
PON_SIZE(hkRigidBodyCinfo, 0xC0);

// Mass properties of a solid (library: hkInertiaTensorComputer).
struct hkMassProperties {
    f32 m_volume;           // 0x00
    f32 m_mass;             // 0x04
    u8 m_08[8];
    hkVector4 m_centerOfMass;   // 0x10
    hkVector4 m_inertia[3];     // 0x20
};
PON_SIZE(hkMassProperties, 0x50);
void hkInertiaTensorComputer_computeSphereVolumeMassProperties_001BD9F0(f32 radius, f32 mass, hkMassProperties* out);
PON_REF(0x001BD9F0, &hkInertiaTensorComputer_computeSphereVolumeMassProperties_001BD9F0);
void hkInertiaTensorComputer_computeCylinderVolumeMassProperties_001BDE60(const hkVector4* a, const hkVector4* b,
                                                                          f32 radius, f32 mass,
                                                                          hkMassProperties* out);
PON_REF(0x001BDE60, &hkInertiaTensorComputer_computeCylinderVolumeMassProperties_001BDE60);
// The sector of a level object (another file; gameRimExeAI.h's name differs).
void* Obj_GetSector_000C089E(void* object);
PON_REF(0x000C089E, &Obj_GetSector_000C089E);
void hkInertiaTensorComputer_computeBoxVolumeMassProperties_001BDA80(const hkVector4* halfExtents, f32 mass,
                                                                     hkMassProperties* out);
PON_REF(0x001BDA80, &hkInertiaTensorComputer_computeBoxVolumeMassProperties_001BDA80);
// Library methods of the entity: listeners (meaning of 0x001A6440 on an entity:
// the collision listener, hypothesis) and the activation listener.
void __thiscall hkEntity_addCollisionListener_001A6440(hkEntity* entity, void* listener);
PON_REF(0x001A6440, &hkEntity_addCollisionListener_001A6440);
void __thiscall hkEntity_addActivationListener_001A6400(hkEntity* entity, SX2EntityActivationListener* listener);
PON_REF(0x001A6400, &hkEntity_addActivationListener_001A6400);

void __thiscall hkTransform_set4x4ColumnMajor_001B6780(hkTransform* t, const Mat4* m);
PON_REF(0x001B6780, &hkTransform_set4x4ColumnMajor_001B6780);
// Game -> Havok matrix (the next file; translation / 100, axes swapped),
// returned through the hidden result pointer.
Mat4 GameToHavokMatrix_0010A81F(const Mat4* m);
PON_REF(0x0010A81F, &GameToHavokMatrix_0010A81F);

// ---- local views of library objects ----------------------------------------------------------
// The motion fields used here: +0x30 the orientation (a quaternion), +0x80 the
// transform.
struct hkMotionPhysicsView {
    u8 m_00[0x14];
    f32 m_14;                     // 0x14: cleared for ragdoll bodies (hypothesis: linear damping)
    f32 m_18;                     // 0x18: cleared for ragdoll bodies (hypothesis: angular damping)
    u8 m_1C[0x30 - 0x1C];
    hkVector4 m_rotation;         // 0x30: quaternion (x, y, z, w)
    u8 m_40[0x70 - 0x40];
    hkVector4 m_position;         // 0x70
    hkTransform m_transform;      // 0x80
};
static inline hkMotionPhysicsView* MotionOf(const hkEntity* e) {
    return (hkMotionPhysicsView*)e->m_motion;
}

// A rigid body as the inline Havok methods of this file see it: +0x40 a byte
// tested together with the world (meaning unknown).
class hkRigidBodyPhysicsView : public hkRigidBody {
public:
    hkBool* IsNotSimulated(hkBool* result) const;           // 0x00102E25 (name hypothesis)
    void SetTransform(const hkTransform& transform);        // 0x00102E41 (motion slot 19)
    void SetRotation(const hkVector4& q);                   // 0x0010AB4B (motion slot 17; SX2CharacterRigidBody.cpp)
};
struct hkEntityByte40View {
    u8 m_00[0x40];
    u8 m_40;
};

// The motion's slot 19 (+0x4C): sets the transform (0x00102E41's callers pass one).
class hkMotionSlots : public hkReferencedObject {
public:
    virtual void s01();
    virtual void s02();
    virtual void s03();
    virtual void s04();
    virtual void s05();
    virtual s32 s06();
    virtual void s07();
    virtual void s08();
    virtual void s09();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void setRotation(const hkVector4& q);            // slot 17 (+0x44)
    virtual void s18();
    virtual void setTransform(const hkTransform& t);         // slot 19 (+0x4C)
    virtual void setLinearVelocity(const hkVector4& v);      // slot 20 (+0x50)
    virtual void setAngularVelocity(const hkVector4& v);     // slot 21 (+0x54)
    virtual void getPointVelocity(const hkVector4& p, hkVector4& out);   // slot 22
    virtual void applyLinearImpulse(const hkVector4& imp);   // slot 23
    virtual void applyPointImpulse(const hkVector4& imp, const hkVector4& p);   // slot 24 (+0x60)
};

// ---- constraint construction infos (library classes; field names hypotheses) ---------------
// hkRagdollConstraint's construction info (constructor 0x001ADEF0): two bodies,
// two pivots and two pairs of axes in the bodies' spaces, then the limits.
struct hkRagdollConstraintCinfo {
    hkRagdollConstraintCinfo();            // 0x001ADEF0
    hkRigidBody* m_bodyA;                  // 0x00
    hkRigidBody* m_bodyB;                  // 0x04
    u8 m_08[8];
    hkVector4 m_pivotA;                    // 0x10
    hkVector4 m_pivotB;                    // 0x20
    hkVector4 m_planeAxisA;                // 0x30
    hkVector4 m_planeAxisB;                // 0x40
    hkVector4 m_twistAxisA;                // 0x50
    hkVector4 m_twistAxisB;                // 0x60
    f32 m_coneAngle;                       // 0x70: cos(angle)
    f32 m_planeMinAngle;                   // 0x74: sin(angle)
    f32 m_planeMaxAngle;                   // 0x78: sin(angle)
    f32 m_twistMinAngle;                   // 0x7C
    f32 m_twistMaxAngle;                   // 0x80
    f32 m_strength;                        // 0x84 (hypothesis: the angular limits' strength)
    u8 m_88[8];

    void setInWorldSpace(hkRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot,
                         const hkVector4& twistAxis, const hkVector4& planeAxis);   // 0x00102F0C
    void setPlaneMaxAngularLimit(f32 angle);   // 0x0010314E
    void setPlaneMinAngularLimit(f32 angle);   // 0x00103168
    void setConeAngularLimit(f32 angle);       // 0x00103182
};
PON_SIZE(hkRagdollConstraintCinfo, 0x90);

// hkLimitedHingeConstraint's construction info (constructor 0x001AE710).
struct hkLimitedHingeConstraintCinfo {
    hkLimitedHingeConstraintCinfo();       // 0x001AE710
    hkRigidBody* m_bodyA;                  // 0x00
    hkRigidBody* m_bodyB;                  // 0x04
    u8 m_08[8];
    hkVector4 m_pivotA;                    // 0x10
    hkVector4 m_pivotB;                    // 0x20
    hkVector4 m_axisA;                     // 0x30
    hkVector4 m_axisB;                     // 0x40
    hkVector4 m_perpAxisA;                 // 0x50
    hkVector4 m_perpAxis2A;                // 0x60: axis x perp
    hkVector4 m_perpAxis2B;                // 0x70
    f32 m_minAngle;                        // 0x80
    f32 m_maxAngle;                        // 0x84
    f32 m_strength;                        // 0x88 (hypothesis)
    u8 m_8C[4];

    void setInWorldSpace(hkRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot,
                         const hkVector4& axis);   // 0x00103A4F
};
PON_SIZE(hkLimitedHingeConstraintCinfo, 0x90);

// The constraint data objects' library methods (thiscall).
void __thiscall hkRagdollData_getCinfo_001AD6C0(void* data, hkRagdollConstraintCinfo* out);
PON_REF(0x001AD6C0, &hkRagdollData_getCinfo_001AD6C0);
void __thiscall hkRagdollData_setCinfo_001AD9B0(void* data, const hkRagdollConstraintCinfo* in);
PON_REF(0x001AD9B0, &hkRagdollData_setCinfo_001AD9B0);
void __thiscall hkHingeData_getCinfo_001AE080(void* data, hkLimitedHingeConstraintCinfo* out);
PON_REF(0x001AE080, &hkHingeData_getCinfo_001AE080);
void __thiscall hkHingeData_setCinfo_001AE3D0(void* data, const hkLimitedHingeConstraintCinfo* in);
PON_REF(0x001AE3D0, &hkHingeData_setCinfo_001AE3D0);
// Body setters of the construction infos (hypothesis: body A / body B).
void __thiscall hkConstraintCinfo_setBodyA_001AD460(void* cinfo, hkRigidBody* body);
PON_REF(0x001AD460, &hkConstraintCinfo_setBodyA_001AD460);
void __thiscall hkConstraintCinfo_setBodyB_001AD4B0(void* cinfo, hkRigidBody* body);
PON_REF(0x001AD4B0, &hkConstraintCinfo_setBodyB_001AD4B0);

// The descriptor of a constraint's data (constraint +0x18): the data object
// (through one more pointer) and its type: 0x64 a limited hinge, 0x65 a ragdoll.
struct hkConstraintDataRef {
    void** m_data;      // 0x00
    s32 m_type;         // 0x04
};
// The constraint fields used here (hkConstraint).
struct hkConstraintPhysicsView {
    u8 m_00[0x0C];
    hkRigidBody* m_entityA;       // 0x0C
    hkRigidBody* m_entityB;       // 0x10
    hkWorld* m_world;             // 0x14
    hkConstraintDataRef* m_data;  // 0x18
};

// ---- the world construction info ---------------------------------------------------------
// Full size 0x90: the library constructor writes every field up to +0x8C (e.g. +0x74 =
// 0.999f, +0x8C = 10.0f). Declared at 0x50 it overran SX2Physics's stack frame when the
// game ran (the harness stubs the constructor, so only the boot test showed it).
// Members after the game's names: the class description's member names
// (reflection strings 0x002B2940-0x002B2BB4, table 0x002B2788).
struct hkWorldCinfo {
    hkWorldCinfo();            // 0x001AF730
    hkVector4 m_gravity;       // 0x00
    u8 m_enableSimulationIslands;   // 0x10
    s32 m_broadPhaseQuerySize;      // 0x14
    u8 m_18[0x20 - 0x18];
    hkVector4 m_broadPhaseMin; // 0x20 (broadPhaseWorldMin)
    hkVector4 m_broadPhaseMax; // 0x30 (broadPhaseWorldMax)
    s32 m_broadPhaseNumMarkers;     // 0x40
    f32 m_solverTau;           // 0x44
    f32 m_solverDamp;          // 0x48
    s32 m_solverIterations;    // 0x4C
    // Set by the constructor, not read by the game.
    u8 m_enableBackstepping;              // 0x50
    u8 m_cullPenetratingPoints;           // 0x51
    f32 m_backstepAllowPenetrationDepth;  // 0x54
    f32 m_backstepIncrementalPenetration; // 0x58
    f32 m_minimumDivisibleDeltaTime;      // 0x5C
    f32 m_collisionTolerance;             // 0x60
    u8 m_useTims;                         // 0x64
    f32 m_convexManifoldWeldTolerance;    // 0x68
    f32 m_convexManifoldDriftTolerance;   // 0x6C
    f32 m_convexWelderCullingPlaneTolerance;   // 0x70
    f32 m_convexWelderAcosTolerance;      // 0x74
    u8 m_boxBoxUseAggresiveCompletion;    // 0x78
    f32 m_iterativeLinearCastEarlyOutDistance;   // 0x7C
    s32 m_iterativeLinearCastMaxIterations;      // 0x80
    u8 m_enableDeactivation;              // 0x84
    f32 m_highFrequencyDeactivationPeriod;   // 0x88
    f32 m_lowFrequencyDeactivationPeriod;    // 0x8C
    void setupSolverInfo(s32 type);   // 0x0010319C
};
PON_OFFSET(hkWorldCinfo, m_broadPhaseNumMarkers, 0x40);
PON_OFFSET(hkWorldCinfo, m_enableBackstepping, 0x50);
PON_OFFSET(hkWorldCinfo, m_useTims, 0x64);
PON_OFFSET(hkWorldCinfo, m_iterativeLinearCastMaxIterations, 0x80);
PON_OFFSET(hkWorldCinfo, m_lowFrequencyDeactivationPeriod, 0x8C);
PON_SIZE(hkWorldCinfo, 0x90);

// ---- Havok header code ---------------------------------------------------------------------
static inline f32 Rsqrt(f32 x) {
    return __builtin_ia32_rsqrtss((hkQuadReal){x, 0.0f, 0.0f, 0.0f})[0];
}
// hkVector4::normalize3: one Newton step on rsqrtss; all four lanes scaled.
static inline hkQuadReal Normalized3(hkQuadReal v) {
    hkQuadReal sq = v * v;
    f32 len2 = sq[2] + (sq[1] + sq[0]);
    f32 r = Rsqrt(len2);
    f32 s = (0.5f * r) * (3.0f - len2 * r * r);
    return (hkQuadReal){s, s, s, s} * v;
}
#define HK_SHUF(v, a, b, c, d) __builtin_shufflevector((v), (v), a, b, c, d)

// Quaternion rotation of a direction (inline Havok code, out of line here).
struct hkVector4Rotate : public hkVector4 {
    void setRotatedDir(const hkVector4& q, const hkVector4& v);          // 0x00103875
    void setRotatedInverseDir(const hkVector4& q, const hkVector4& v);   // 0x00103947
};
