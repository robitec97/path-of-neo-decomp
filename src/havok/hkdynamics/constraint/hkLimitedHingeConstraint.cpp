// hkLimitedHingeConstraint.cpp - Havok dynamics library: the limited hinge
// constraint (0x001ADFF0-0x001AE7FF).
//
// One object: .rdata 0x002B2414-0x002B258B (pi, the vftables 0x002B2418 (+8) /
// 0x002B2428, the construction info's member table 0x002B2458 and cinfo
// function table 0x002B24F8, the member names and "hkLimitedHingeConstraint").
// Like the ragdoll's object (which precedes it) it starts with an inline slot
// and ends with the class functions and the construction info's constructor;
// hkRigidBody's object follows (0x001AE800). Slot 6 is the ragdoll's folded
// "return 7" (0x001AD630, seven solver results), slot 8 the folded "return 2"
// 0x001ACCA0. The class is the game's (Matrix/Shared/havok/SX2Constraints.h),
// its fields hkLimitedHingeConstraintFields.
//
// The joint: a ball and socket at the pivots (three linear rows), B's axle
// held perpendicular to A's two perpendicular axes (two angular rows), the
// angle about A's axle between limits and, with a friction torque, a friction
// row about A's axle.
#include "havok/hkdynamics/constraint/hkConstraints.h"

void* __thiscall hkRigidConstraintCinfo_ctor_001B32F0(void* info);
PON_REF(0x001B32F0, &hkRigidConstraintCinfo_ctor_001B32F0);
extern hkClass g_hkLimitedHingeConstraintClass_0037B554;
PON_REF(0x0037B554, &g_hkLimitedHingeConstraintClass_0037B554);

static const f32 HK_PI = 3.14159274f;        // 0x002B2414 (this object's copy)
static const f32 HK_TWO_PI = 6.28318548f;    // 0x00285584
static const f32 HK_EPS = 9.99999975e-06f;   // 0x00284E58

// Slot 5: the seven solver results.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001ADFF0) const hkConstraintSolverResult* hkLimitedHingeConstraint::getSolverResults() {
    return hkHingeFieldsOf(this).m_solverResults;
}

// The hinge's own parameters from a construction info; the angle starts at 0.
// The validity check's result is not used.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000100:0x002B2428
PON_FUNC(0x001AE000) void __thiscall hkLimitedHingeConstraint_setParameters_001AE000(
    hkLimitedHingeConstraint* self, const hkLimitedHingeConstraintCinfo* info) {
    hkLimitedHingeConstraintFields& f = hkHingeFieldsOf(self);
    f.m_minAngle = info->m_minAngle;
    f.m_maxAngle = info->m_maxAngle;
    f.m_maxFrictionTorque = info->m_strength;
    f.m_pivotInA.m_quad = info->m_pivotA.m_quad;
    f.m_axleInA.m_quad = info->m_axisA.m_quad;
    f.m_perpToAxleInA1.m_quad = info->m_perpAxisA.m_quad;
    f.m_perpToAxleInA2.m_quad = info->m_perpAxis2A.m_quad;
    f.m_pivotInB.m_quad = info->m_pivotB.m_quad;
    f.m_axleInB.m_quad = info->m_axisB.m_quad;
    f.m_perpToFreeAxisInB.m_quad = info->m_perpAxis2B.m_quad;
    f.m_previousAngle = 0.0f;
    hkBool valid;
    self->isValid(&valid);
}

// The construction info of the constraint (the game's hkHingeData_getCinfo_001AE080).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AE080) void __thiscall hkLimitedHingeConstraint_getCinfo_001AE080(
    const hkLimitedHingeConstraint* self, hkLimitedHingeConstraintCinfo* info) {
    self->hkConstraint::getCinfo(*(hkConstraintCinfo*)info);
    const hkLimitedHingeConstraintFields& f = hkHingeFieldsOf(self);
    info->m_pivotA.m_quad = f.m_pivotInA.m_quad;
    info->m_pivotB.m_quad = f.m_pivotInB.m_quad;
    info->m_axisA.m_quad = f.m_axleInA.m_quad;
    info->m_axisB.m_quad = f.m_axleInB.m_quad;
    info->m_perpAxisA.m_quad = f.m_perpToAxleInA1.m_quad;
    info->m_perpAxis2A.m_quad = f.m_perpToAxleInA2.m_quad;
    info->m_perpAxis2B.m_quad = f.m_perpToFreeAxisInB.m_quad;
    info->m_minAngle = f.m_minAngle;
    info->m_maxAngle = f.m_maxAngle;
    info->m_strength = f.m_maxFrictionTorque;
}

// Slot 10: seven rows (three linear, three angular, the friction row).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AE100) void hkLimitedHingeConstraint::getConstraintInfo(hkConstraintInfo& info) {
    info.m_data[0] = 0;
    info.m_data[2] = 0x44;
    info.m_data[1] = 0x110;
    info.m_data[3] = 7;
}

// The constructor: the base (bodies, user data), no solver results yet, the parameters.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001AE130) hkLimitedHingeConstraint::hkLimitedHingeConstraint(const void* cinfo)
    : hkRigidConstraint(*(const hkConstraintCinfo*)cinfo) {
    hkLimitedHingeConstraintFields& f = hkHingeFieldsOf(this);
    for (int i = 0; i < 7; i++) {
        f.m_solverResults[i].m_impulse = 0.0f;
        f.m_solverResults[i].m_04 = 0;
    }
    hkLimitedHingeConstraint_setParameters_001AE000(this, (const hkLimitedHingeConstraintCinfo*)cinfo);
}

// Slot 7: A's two perpendicular axes and B's axle and perpendicular axis are
// perpendicular pairs, the four axes unit length and the angle range at most
// 2 pi (both limits <= 0: |min| + max, else max - min; x87, unrounded).
// PON_FIXTURE hax: poke=0x4F000130:{0x3F800000|0x3F800010|0} poke=0x4F000140:{0|0x3F800000|0x3F800000}
// PON_FIXTURE hax: poke=0x4F000144:{0x3F800000|0|0x3A000000} poke=0x4F000150:{0|0|0x3F7FFFC0}
// PON_FIXTURE hax: poke=0x4F000158:{0x3F800000|0x3F800000|0} poke=0x4F000170:{0x3F800000|0x3F800000|0x3F000000}
// PON_FIXTURE hax: poke=0x4F000184:{0x3F800000|0x3F800000|0x3F800000} poke=0x4F000180:{0|0x36000000|0}
// PON_FIXTURE hax: poke=0x4F000134:0 poke=0x4F000138:0 poke=0x4F000148:0 poke=0x4F000154:0
// PON_FIXTURE hax: poke=0x4F000174:0 poke=0x4F000178:0 poke=0x4F000188:0
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=300 use=hax
// PON_TEST: poke=0x4F0001C8:{0xC0490FDB|0x3F000000|0|0xC0400000|0x7FC00000|0xBF800000|0xB22BCC77}
// PON_TEST: poke=0x4F0001CC:{0x40490FDB|0xBF000000|0x40490FDC|0|0x40A00000|0x40C90FDB|0x40C90FDC}
PON_FUNC(0x001AE1D0) hkBool* hkLimitedHingeConstraint::isValid(hkBool* result) {
    const hkLimitedHingeConstraintFields& f = hkHingeFieldsOf(this);
    if (__builtin_fabsf(hkDot3(f.m_perpToAxleInA1.m_quad, f.m_perpToAxleInA2.m_quad)) < HK_EPS &&
        __builtin_fabsf(hkDot3(f.m_perpToFreeAxisInB.m_quad, f.m_axleInB.m_quad)) < HK_EPS &&
        hkIsUnitLength2(hkDot3(f.m_perpToAxleInA1.m_quad, f.m_perpToAxleInA1.m_quad)) &&
        hkIsUnitLength2(hkDot3(f.m_perpToAxleInA2.m_quad, f.m_perpToAxleInA2.m_quad)) &&
        hkIsUnitLength2(hkDot3(f.m_axleInB.m_quad, f.m_axleInB.m_quad)) &&
        hkIsUnitLength2(hkDot3(f.m_axleInA.m_quad, f.m_axleInA.m_quad))) {
        x87 range;
        if (f.m_minAngle <= 0.0f && f.m_maxAngle <= 0.0f)
            range = __builtin_fabsl((x87)f.m_minAngle) + f.m_maxAngle;
        else
            range = (x87)f.m_maxAngle - f.m_minAngle;
        if (!(range > (x87)HK_TWO_PI)) {
            result->m_bool = 1;
            return result;
        }
    }
    result->m_bool = 0;
    return result;
}

// The construction info into the constraint (the game's hkHingeData_setCinfo_001AE3D0).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AE3D0) void __thiscall hkLimitedHingeConstraint_updateFromCinfo_001AE3D0(
    hkLimitedHingeConstraint* self, const hkLimitedHingeConstraintCinfo* info) {
    self->hkConstraint::updateFromCinfo(*(const hkConstraintCinfo*)info);
    hkLimitedHingeConstraint_setParameters_001AE000(self, info);
}

// Slot 9: the constraint's Jacobian rows for this step: pivots and axes in
// world space; B's axle perpendicular to A's second perpendicular axis
// (about the first) and to the first (about the second); the angle of B's perpendicular axis about A's axle (kept within pi of
// the last step's, so it can leave +-pi) between the limits; the ball and
// socket rows; with a friction torque, the friction row about A's axle.
// PON_FIXTURE hin: poke=0x4F00010C:0x40500100 poke=0x4F000110:0x40600100 poke=0x4050013C:0x40700100
// PON_FIXTURE hin: poke=0x4060013C:0x40800100 poke=0x4F0001D0:{0x3F800000|0|0xBF800000|0x7FC00000}
// PON_FIXTURE hin: poke=0x4F0001D4:{0|0x40400000|0xC0400000|0x40C00000|0xC0C00000|0x7FC00000}
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=160 use=hin
// PON_TEST: stub=0x001B6F80:f{0.5|-3|3.1|1.0000001|0|-0.25|-3.0999999|-3.1234567891|2.9876543219|-2.718281828}
// PON_TEST: deref=0x0020EE80:0:0x30 deref=0x0020F160:0:0x1C deref=0x0020F540:0:16 deref=0x0020F540:1:16
// PON_TEST: deref=0x0020EFD0:0:16
PON_FUNC(0x001AE3F0) void hkLimitedHingeConstraint::vf09(void* in, void* out) {
    hkLimitedHingeConstraintFields& f = hkHingeFieldsOf(this);
    hkJacobianSchema_writeHeader_0020EE40(in, out, f.m_solverResults, 8);
    const hkTransform& tA = hkBodyTransform(f.m_entityA);
    hkVector4 a[4];   // pivot, axle, perpendicular axes 1 and 2 of A in world space
    for (int i = 0; i < 4; i++)
        a[i].m_quad = hkRotateDir(hkGetRotation(tA), (&f.m_pivotInA)[i].m_quad);
    a[0].m_quad = a[0].m_quad + tA.m_translation.m_quad;
    const hkTransform& tB = hkBodyTransform(f.m_entityB);
    hkVector4 b[3];   // pivot, axle, perpendicular axis of B
    for (int i = 0; i < 3; i++)
        b[i].m_quad = hkRotateDir(hkGetRotation(tB), (&f.m_pivotInB)[i].m_quad);
    b[0].m_quad = b[0].m_quad + tB.m_translation.m_quad;

    hkAngularRowInput row;
    row.m_axis.m_quad = a[2].m_quad;
    row.m_dir.m_quad = a[3].m_quad;
    row.m_other.m_quad = b[1].m_quad;
    hkJacobianBuilder_angularRow_0020EE80(&row, in, out);
    row.m_axis.m_quad = a[3].m_quad;
    row.m_dir.m_quad = a[2].m_quad;
    row.m_other.m_quad = hkQuadNeg(b[1].m_quad);
    hkJacobianBuilder_angularRow_0020EE80(&row, in, out);

    hkAngularLimitInput limit;
    limit.m_axis.m_quad = a[1].m_quad;
    limit.m_min = f.m_minAngle;
    limit.m_max = f.m_maxAngle;
    x87 angle = hkMath::atan2fApproximation(hkDot3(b[2].m_quad, a[2].m_quad),
                                            hkDot3(hkCross(b[2].m_quad, b[1].m_quad), a[2].m_quad));
    limit.m_current = (f32)angle;
    if ((x87)f.m_previousAngle - angle > (x87)HK_PI) {
        angle = angle + (x87)HK_TWO_PI;
        limit.m_current = (f32)angle;
    } else if (angle - f.m_previousAngle > (x87)HK_PI) {
        angle = angle - (x87)HK_TWO_PI;
        limit.m_current = (f32)angle;
    }
    f.m_previousAngle = (f32)angle;
    hkJacobianBuilder_angularRowHalf_0020F160(&limit, in, out);
    hkJacobianBuilder_linear3_0020F540(&a[0], &b[0], in, out);
    if (f.m_maxFrictionTorque != 0.0f) {
        hkAngularFrictionInput friction;
        friction.m_axes = &a[1];
        friction.m_maxFrictionTorque = f.m_maxFrictionTorque;
        friction.m_count = 1;
        friction.m_results = &f.m_solverResults[6];
        hkJacobianBuilder_angularRows_0020EFD0(&friction, in, out);
    }
}

// ---- the class functions (hkClass function table 0x002B24F8) ----------------------------------
// getCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001AE6E0) void hkLimitedHingeConstraint_getCinfoFunc(const void* object, void* info) {
    hkLimitedHingeConstraint_getCinfo_001AE080((const hkLimitedHingeConstraint*)object,
                                              (hkLimitedHingeConstraintCinfo*)info);
}

// updateFromCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001AE6F0) void hkLimitedHingeConstraint_updateFromCinfoFunc(void* object, const void* info) {
    hkLimitedHingeConstraint_updateFromCinfo_001AE3D0((hkLimitedHingeConstraint*)object,
                                                     (const hkLimitedHingeConstraintCinfo*)info);
}

// Slot 3: the class description (hkClass "hkLimitedHingeConstraint", 0x0037B554).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AE700) const hkClass* hkLimitedHingeConstraint::getClassType() {
    return &g_hkLimitedHingeConstraintClass_0037B554;
}

// The defaults: no bodies, zero pivots and axes, limits -pi / pi, no friction.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AE710) hkLimitedHingeConstraintCinfo::hkLimitedHingeConstraintCinfo() {
    hkRigidConstraintCinfo_ctor_001B32F0(this);
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    m_pivotA.m_quad = zero;
    m_pivotB.m_quad = zero;
    m_axisA.m_quad = zero;
    m_axisB.m_quad = zero;
    m_perpAxisA.m_quad = zero;
    m_perpAxis2A.m_quad = zero;
    m_perpAxis2B.m_quad = zero;
    m_minAngle = -HK_PI;
    m_maxAngle = HK_PI;
    m_strength = 0.0f;
}

// createFunc: a new constraint (memory class 0x27, 0xE0 bytes).
// PON_TEST: args=ptr ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
PON_FUNC(0x001AE760) void* hkLimitedHingeConstraint_createFunc(const void* info) {
    return new hkLimitedHingeConstraint(info);
}

// initCinfoFunc: constructs the info in place (MSVC tests the pointer).
// PON_TEST: args={0|ptr} ret=void
PON_FUNC(0x001AE7C0) void hkLimitedHingeConstraint_initCinfoFunc(void* info) {
    if (info != NULL)
        new (info) hkLimitedHingeConstraintCinfo;
}
