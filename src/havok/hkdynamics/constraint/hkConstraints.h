// hkConstraints.h - Havok dynamics library: the constraint classes' fields and
// the solver's Jacobian builders as the constraint objects use them
// (src/havok/hkdynamics/constraint/, 0x001AD360-0x001AE7FF and the ball and
// socket constraint 0x001AF810-0x001AFA7F).
//
// The classes themselves are declared by the game (Matrix/Shared/havok/
// SX2Constraints.h): their fields after hkConstraint's two vftables are seen
// through the views below (the game's declarations keep them as padding, and
// SX2CharacterRigidBody.cpp declares hkBallAndSocketConstraint with the same
// padding). Member names follow the construction infos' reflection members
// (.rdata: "pivotInA", "planeAxisInA", "twistMinAngle", "axleInA",
// "perpToAxleInA1", "maxFrictionTorque", ...; hkConstraint's "bodyA", "bodyB",
// "userData" at 0x002B30BC); the rest are descriptive (hypotheses).
#pragma once
#include "havok/hkdynamics/hkdynamics.h"

// hkConstraint's construction info (the head of every constraint cinfo; its
// constructor 0x001B3270 lies outside this block).
struct hkConstraintCinfo {
    hkRigidBody* m_bodyA;   // 0x00
    hkRigidBody* m_bodyB;   // 0x04
    void* m_userData;       // 0x08 (the game: its constraint descriptor)
};
PON_SIZE(hkConstraintCinfo, 0x0C);

// hkConstraint's fields (after the vftable, size, reference count and the
// hkEntityListener vftable at +8).
struct hkConstraintFields {
    u8 m_00[0x0C];
    hkRigidBody* m_entityA;         // 0x0C: holds a reference
    hkRigidBody* m_entityB;         // 0x10: holds a reference
    hkSimulationIsland* m_owner;    // 0x14: the island the constraint is in (its constraint owner)
    void* m_userData;               // 0x18
};
PON_OFFSET(hkConstraintFields, m_userData, 0x18);
static inline hkConstraintFields& hkConstraintFieldsOf(hkConstraint* c) {
    return *(hkConstraintFields*)c;
}
static inline const hkConstraintFields& hkConstraintFieldsOf(const hkConstraint* c) {
    return *(const hkConstraintFields*)c;
}

// The motion transform of a constraint's body (the motion's +0x80).
static inline const hkTransform& hkBodyTransform(const hkRigidBody* body) {
    return *(const hkTransform*)((const u8*)body->m_motion + 0x80);
}

// ---- hkRagdollConstraint (0xE0 bytes) ------------------------------------------------------
struct hkRagdollConstraintFields : public hkConstraintFields {
    hkVector4 m_pivotInA;           // 0x20
    hkVector4 m_planeAxisInA;       // 0x30
    hkVector4 m_twistAxisInA;       // 0x40
    hkVector4 m_pivotInB;           // 0x50
    hkVector4 m_planeAxisInB;       // 0x60
    hkVector4 m_twistAxisInB;       // 0x70
    f32 m_coneMinAngle;             // 0x80: a cosine (the cone row's lower limit)
    f32 m_planeMinAngle;            // 0x84: sines (the plane row's limits)
    f32 m_planeMaxAngle;            // 0x88
    f32 m_twistMinAngle;            // 0x8C: angles (the twist row's limits)
    f32 m_twistMaxAngle;            // 0x90
    f32 m_maxFrictionTorque;        // 0x94: 0 = no friction rows
    hkConstraintSolverResult m_solverResults[9];   // 0x98: 3 linear, cone, plane, twist, 3 friction
};
PON_OFFSET(hkRagdollConstraintFields, m_pivotInA, 0x20);
PON_OFFSET(hkRagdollConstraintFields, m_maxFrictionTorque, 0x94);
PON_SIZE(hkRagdollConstraintFields, 0xE0);
static inline hkRagdollConstraintFields& hkRagdollFieldsOf(hkRagdollConstraint* c) {
    return *(hkRagdollConstraintFields*)c;
}
static inline const hkRagdollConstraintFields& hkRagdollFieldsOf(const hkRagdollConstraint* c) {
    return *(const hkRagdollConstraintFields*)c;
}

// ---- hkLimitedHingeConstraint (0xE0 bytes) ---------------------------------------------------
struct hkLimitedHingeConstraintFields : public hkConstraintFields {
    hkVector4 m_pivotInA;           // 0x20
    hkVector4 m_axleInA;            // 0x30
    hkVector4 m_perpToAxleInA1;     // 0x40
    hkVector4 m_perpToAxleInA2;     // 0x50
    hkVector4 m_pivotInB;           // 0x60
    hkVector4 m_axleInB;            // 0x70
    hkVector4 m_perpToFreeAxisInB;  // 0x80 (reflection name "perpToFreeAxisInB")
    hkConstraintSolverResult m_solverResults[7];   // 0x90: 3 linear, 2 angular, limit, friction
    f32 m_minAngle;                 // 0xC8
    f32 m_maxAngle;                 // 0xCC
    f32 m_maxFrictionTorque;        // 0xD0: 0 = no friction row
    f32 m_previousAngle;            // 0xD4: the last step's angle (kept within pi of the new one)
    u8 m_D8[0xE0 - 0xD8];
};
PON_OFFSET(hkLimitedHingeConstraintFields, m_solverResults, 0x90);
PON_OFFSET(hkLimitedHingeConstraintFields, m_previousAngle, 0xD4);
PON_SIZE(hkLimitedHingeConstraintFields, 0xE0);
static inline hkLimitedHingeConstraintFields& hkHingeFieldsOf(hkLimitedHingeConstraint* c) {
    return *(hkLimitedHingeConstraintFields*)c;
}
static inline const hkLimitedHingeConstraintFields& hkHingeFieldsOf(const hkLimitedHingeConstraint* c) {
    return *(const hkLimitedHingeConstraintFields*)c;
}

// ---- hkBallAndSocketConstraint (0x60 bytes; the game declares the class in
// SX2CharacterRigidBody.cpp, the library in hkBallAndSocketConstraint.cpp) -----------------------
struct hkBallAndSocketConstraintFields : public hkConstraintFields {
    hkVector4 m_pivotInA;           // 0x20
    hkVector4 m_pivotInB;           // 0x30
    hkConstraintSolverResult m_solverResults[3];   // 0x40
    u8 m_58[0x60 - 0x58];
};
PON_OFFSET(hkBallAndSocketConstraintFields, m_solverResults, 0x40);
PON_SIZE(hkBallAndSocketConstraintFields, 0x60);

// ---- what a constraint tells its island (slot 10; hkConstraintInfo in hkdynamics.h) ------------
// m_data[0] 0, [1] the bytes of its Jacobian rows, [2] the bytes of its schema,
// [3] the number of its solver results (meanings from the values: 0x30 per
// linear row, 0x20 per angular row; a 0x18-byte schema header and 4 to 0x10
// bytes per row; hypotheses).

// ---- the Jacobian builders (src/havok/hkconstraintsolver/, cdecl; names
// config/names.manual.d/hkJacobianBuilder.tsv, hypotheses) --------------------------------------
// `in` is the solver's query input (the two bodies' solver data, the step
// factors), `out` the write pointers of the Jacobian and schema buffers: the
// constraints only pass them on.
//
// An angular row keeping two directions perpendicular (their dot product is
// the error) about an axis.
struct hkAngularRowInput {
    hkVector4 m_dir;      // 0x00
    hkVector4 m_other;    // 0x10
    hkVector4 m_axis;     // 0x20
};
// An angular limit row: the axis, the limits and the current value.
struct hkAngularLimitInput {
    hkVector4 m_axis;     // 0x00
    f32 m_min;            // 0x10
    f32 m_max;            // 0x14
    f32 m_current;        // 0x18
};
// Angular friction rows about m_count axes.
struct hkAngularFrictionInput {
    const hkVector4* m_axes;                   // 0x00
    hkConstraintSolverResult* m_results;       // 0x04
    f32 m_maxFrictionTorque;                   // 0x08
    s32 m_count;                               // 0x0C
};
void hkJacobianSchema_writeHeader_0020EE40(const void* in, void* out, hkConstraintSolverResult* results,
                                           int resultSize);
PON_REF(0x0020EE40, &hkJacobianSchema_writeHeader_0020EE40);
void hkJacobianBuilder_angularRow_0020EE80(const hkAngularRowInput* row, const void* in, void* out);
PON_REF(0x0020EE80, &hkJacobianBuilder_angularRow_0020EE80);
void hkJacobianBuilder_angularRows_0020EFD0(const hkAngularFrictionInput* rows, const void* in, void* out);
PON_REF(0x0020EFD0, &hkJacobianBuilder_angularRows_0020EFD0);
void hkJacobianBuilder_angularRowHalf_0020F160(const hkAngularLimitInput* limit, const void* in, void* out);
PON_REF(0x0020F160, &hkJacobianBuilder_angularRowHalf_0020F160);
void hkJacobianBuilder_ballSocket_0020F2C0(const hkTransform* transformA, const hkTransform* transformB,
                                           const hkVector4* pivotInA, const hkVector4* pivotInB, const void* in,
                                           void* out);
PON_REF(0x0020F2C0, &hkJacobianBuilder_ballSocket_0020F2C0);
void hkJacobianBuilder_linear3_0020F540(const hkVector4* pointA, const hkVector4* pointB, const void* in, void* out);
PON_REF(0x0020F540, &hkJacobianBuilder_linear3_0020F540);

// ---- inline vector code of the constraints ------------------------------------------------------
// a x b as the library computes it: a.yzx * b.zxy - a.zxy * b.yzx (w lane a.w*b.w - a.w*b.w).
static inline hkQuadReal hkCross(hkQuadReal a, hkQuadReal b) {
    return HK_SHUF(a, 1, 2, 0, 3) * HK_SHUF(b, 2, 0, 1, 3) - HK_SHUF(a, 2, 0, 1, 3) * HK_SHUF(b, 1, 2, 0, 3);
}
// The three-lane dot product, summed z + (y + x).
static inline f32 hkDot3(hkQuadReal a, hkQuadReal b) {
    hkQuadReal p = a * b;
    return p[2] + (p[1] + p[0]);
}
// t * v (rotation, then the translation).
static inline hkQuadReal hkTransformPos(const hkTransform& t, hkQuadReal v) {
    return hkRotateDir(hkGetRotation(t), v) + t.m_translation.m_quad;
}
// The x87 test |x - 1| < 1e-5 of a squared length (hkVector4::isNormalized3).
static inline bool hkIsUnitLength2(f32 len2) {
    x87 d = (x87)len2 - 1.0L;
    return __builtin_fabsl(d) < (x87)9.99999975e-06f;
}
