// hkRagdollConstraint.cpp - Havok dynamics library: the ragdoll constraint
// (0x001AD610-0x001ADFEF).
//
// One object: .rdata 0x002B2228-0x002B2413 (pi, the vftables 0x002B222C (+8) /
// 0x002B223C, the construction info's member table 0x002B2268 and cinfo
// function table 0x002B2328, the member names and "hkRagdollConstraint"). The
// code starts with the class's inline slots (results, counts), ends with the
// class functions and the construction info's constructor; the limited hinge
// constraint follows (0x001ADFF0). The class is the game's
// (Matrix/Shared/havok/SX2Constraints.h), its fields hkRagdollConstraintFields.
//
// The joint: a ball and socket at the pivots (three linear rows), the twist
// axes held in a cone, the plane axis of B within a band around A's twist axis,
// the twist angle between limits and, with a friction torque, three angular
// friction rows (the solver's Jacobian builders write the rows).
#include "havok/hkdynamics/constraint/hkConstraints.h"

// The game's out-of-line copy of the inline ~hkRagdollConstraint (only the
// base destructor; SX2Constraints.cpp). The linker kept it for the folded
// deleting destructor of the ragdoll, hinge and ball and socket classes.
void __thiscall hkRagdollConstraint_Destructor(hkRagdollConstraint* self);
PON_REF(0x00100BA4, &hkRagdollConstraint_Destructor);
// hkRigidConstraintCinfo's constructor (outside this block): the bodies and
// user data cleared.
void* __thiscall hkRigidConstraintCinfo_ctor_001B32F0(void* info);
PON_REF(0x001B32F0, &hkRigidConstraintCinfo_ctor_001B32F0);
extern hkClass g_hkRagdollConstraintClass_0037B52C;
PON_REF(0x0037B52C, &g_hkRagdollConstraintClass_0037B52C);

static const f32 HK_FLT_EPSILON = 1.1920929e-07f;   // 0x002B2224

// Slot 5: the nine solver results.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AD610) const hkConstraintSolverResult* hkRagdollConstraint::getSolverResults() {
    return hkRagdollFieldsOf(this).m_solverResults;
}

// Slot 6.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x001AD620) s32 hkRagdollConstraint::getNumSolverResults() {
    return 9;
}

// Slot 8: the constraint type (7). Folded: also the limited hinge's slot 6
// (seven solver results) and the fixed motion's getType (MOTION_FIXED).
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x001AD630) s32 hkRagdollConstraint::getType() {
    return 7;
}

// The ragdoll's own parameters from a construction info.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AD640) void __thiscall hkRagdollConstraint_setParameters_001AD640(hkRagdollConstraint* self,
                                                                               const hkRagdollConstraintCinfo* info) {
    hkRagdollConstraintFields& f = hkRagdollFieldsOf(self);
    f.m_pivotInA.m_quad = info->m_pivotA.m_quad;
    f.m_pivotInB.m_quad = info->m_pivotB.m_quad;
    f.m_twistAxisInA.m_quad = info->m_twistAxisA.m_quad;
    f.m_twistAxisInB.m_quad = info->m_twistAxisB.m_quad;
    f.m_planeAxisInA.m_quad = info->m_planeAxisA.m_quad;
    f.m_planeAxisInB.m_quad = info->m_planeAxisB.m_quad;
    f.m_coneMinAngle = info->m_coneAngle;
    f.m_planeMinAngle = info->m_planeMinAngle;
    f.m_planeMaxAngle = info->m_planeMaxAngle;
    f.m_twistMinAngle = info->m_twistMinAngle;
    f.m_twistMaxAngle = info->m_twistMaxAngle;
    f.m_maxFrictionTorque = info->m_strength;
}

// The construction info of the constraint (the game's hkRagdollData_getCinfo_001AD6C0).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AD6C0) void __thiscall hkRagdollConstraint_getCinfo_001AD6C0(const hkRagdollConstraint* self,
                                                                          hkRagdollConstraintCinfo* info) {
    self->hkConstraint::getCinfo(*(hkConstraintCinfo*)info);
    const hkRagdollConstraintFields& f = hkRagdollFieldsOf(self);
    info->m_pivotA.m_quad = f.m_pivotInA.m_quad;
    info->m_pivotB.m_quad = f.m_pivotInB.m_quad;
    info->m_twistAxisA.m_quad = f.m_twistAxisInA.m_quad;
    info->m_twistAxisB.m_quad = f.m_twistAxisInB.m_quad;
    info->m_planeAxisA.m_quad = f.m_planeAxisInA.m_quad;
    info->m_planeAxisB.m_quad = f.m_planeAxisInB.m_quad;
    info->m_coneAngle = f.m_coneMinAngle;
    info->m_planeMinAngle = f.m_planeMinAngle;
    info->m_planeMaxAngle = f.m_planeMaxAngle;
    info->m_twistMinAngle = f.m_twistMinAngle;
    info->m_twistMaxAngle = f.m_twistMaxAngle;
    info->m_strength = f.m_maxFrictionTorque;
}

// Slot 10: six rows (three linear, three angular limits), with friction three
// more (hkConstraintInfo: hkConstraints.h).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000194:{0|0x3F800000|0x80000000|0x7FC00000|0xBF000000}
PON_FUNC(0x001AD740) void hkRagdollConstraint::getConstraintInfo(hkConstraintInfo& info) {
    info.m_data[0] = 0;
    info.m_data[2] = 0x54;
    info.m_data[1] = 0xF0;
    info.m_data[3] = 6;
    if (hkRagdollFieldsOf(this).m_maxFrictionTorque != 0.0f) {
        info.m_data[2] = 0x6C;
        info.m_data[1] = 0x150;
        info.m_data[3] = 9;
    }
}

// Slot 7: the four axes are unit length, the cone cosine within [-1, 1] and the
// plane and twist limits ordered.
// PON_FIXTURE axes: poke=0x4F000130:{0x3F800000|0x3F800010|0} poke=0x4F000160:{0x3F800000|0x3F800020|0x3F000000}
// PON_FIXTURE axes: poke=0x4F000140:{0x3F800000|0x3F7FFFC0|0x40000000} poke=0x4F000170:{0x3F800000|0x3F800000|0x3F7FFF00}
// PON_FIXTURE axes: poke=0x4F000134:0 poke=0x4F000138:0 poke=0x4F000164:0 poke=0x4F000168:0
// PON_FIXTURE axes: poke=0x4F000144:0 poke=0x4F000148:0 poke=0x4F000174:0 poke=0x4F000178:0
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=200 use=axes
// PON_TEST: poke=0x4F000180:{0x3F800000|0xBF800000|0x3F800001|0x7FC00000|0x3F000000}
// PON_TEST: poke=0x4F000184:{0xBF000000|0x3F000000|0x7FC00000} poke=0x4F000188:{0x3F000000|0xBF000000}
// PON_TEST: poke=0x4F00018C:{0xBF000000|0x3F000000|0x7FC00000|0xBF000000} poke=0x4F000190:{0x3F000000|0xBF000000|0x3F000000}
PON_FUNC(0x001AD790) hkBool* hkRagdollConstraint::isValid(hkBool* result) {
    const hkRagdollConstraintFields& f = hkRagdollFieldsOf(this);
    if (hkIsUnitLength2(hkDot3(f.m_planeAxisInA.m_quad, f.m_planeAxisInA.m_quad)) &&
        hkIsUnitLength2(hkDot3(f.m_planeAxisInB.m_quad, f.m_planeAxisInB.m_quad)) &&
        hkIsUnitLength2(hkDot3(f.m_twistAxisInA.m_quad, f.m_twistAxisInA.m_quad)) &&
        hkIsUnitLength2(hkDot3(f.m_twistAxisInB.m_quad, f.m_twistAxisInB.m_quad)) &&
        !(__builtin_fabsf(f.m_coneMinAngle) > 1.0f) && !(f.m_planeMinAngle > f.m_planeMaxAngle) &&
        !(f.m_twistMinAngle > f.m_twistMaxAngle)) {
        result->m_bool = 1;
        return result;
    }
    result->m_bool = 0;
    return result;
}

// The constructor: the base (bodies, user data), no solver results yet, the parameters.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001AD8F0) hkRagdollConstraint::hkRagdollConstraint(const void* cinfo)
    : hkRigidConstraint(*(const hkConstraintCinfo*)cinfo) {
    hkRagdollConstraintFields& f = hkRagdollFieldsOf(this);
    for (int i = 0; i < 9; i++) {
        f.m_solverResults[i].m_impulse = 0.0f;
        f.m_solverResults[i].m_04 = 0;
    }
    hkRagdollConstraint_setParameters_001AD640(this, (const hkRagdollConstraintCinfo*)cinfo);
}

// Slot 0 of the ragdoll, limited hinge and ball and socket vftables (folded):
// the game's out-of-line ~hkRagdollConstraint, then the class operator delete
// (memory class 0x27) when flag & 1.
// PON_TEST: conv=thiscall args={0|1} ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000104:{0xE0|0x60}
PON_FUNC(0x001AD980) void* __thiscall hkRagdollConstraint_deletingDtor_001AD980(hkRagdollConstraint* self,
                                                                                unsigned int flags) {
    hkRagdollConstraint_Destructor(self);
    if (flags & 1)
        g_hkMemory_0037B1A0->deallocateChunk(self, self->m_memSizeAndFlags, 0x27);
    return self;
}

// The construction info into the constraint (the game's hkRagdollData_setCinfo_001AD9B0).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AD9B0) void __thiscall hkRagdollConstraint_updateFromCinfo_001AD9B0(hkRagdollConstraint* self,
                                                                                 const hkRagdollConstraintCinfo* info) {
    self->hkConstraint::updateFromCinfo(*(const hkConstraintCinfo*)info);
    hkRagdollConstraint_setParameters_001AD640(self, info);
}

// The cone and plane limit rows (world space axes): the twist axes' angle (its
// cosine, at least the cone limit) about their normalized cross product, and
// A's twist axis against B's plane axis (the sine, between the plane limits)
// about theirs. Nearly parallel axes give no row.
// PON_FIXTURE twist: poke=0x40000100:{0x3F800000|0|0x3F800000} poke=0x40000104:{0|0x3F800000|0x3F000000}
// PON_FIXTURE twist: poke=0x40100100:{0x3F800000|0x3F000000|0x3F800000} poke=0x40100104:{0|0x3F000000|0x3F000000}
// PON_FIXTURE twist: poke=0x40200100:{0|0x3F800000|0x3F800000} poke=0x40200108:{0x3F800000|0|0x3F000000}
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr ret=void seeds=96 use=twist
// PON_TEST: deref=0x0020F160:0:0x1C
PON_FUNC(0x001AD9D0) void __thiscall hkRagdollConstraint_buildLimits_001AD9D0(const hkRagdollConstraint* self,
                                                                             const hkVector4& twistA,
                                                                             const hkVector4& twistB,
                                                                             const hkVector4& planeB, const void* in,
                                                                             void* out) {
    const hkRagdollConstraintFields& f = hkRagdollFieldsOf(self);
    hkQuadReal c = hkCross(twistA.m_quad, twistB.m_quad);
    f32 len2 = hkDot3(c, c);
    if (!(len2 < HK_FLT_EPSILON)) {
        hkAngularLimitInput cone;
        cone.m_min = f.m_coneMinAngle;
        cone.m_max = 100.0f;
        cone.m_current = hkDot3(twistA.m_quad, twistB.m_quad);
        f32 inv = (f32)(1.0L / hkFsqrt(len2));
        cone.m_axis.m_quad = hkQuadSplat(inv) * c;
        hkJacobianBuilder_angularRowHalf_0020F160(&cone, in, out);
    }
    c = hkCross(twistA.m_quad, planeB.m_quad);
    len2 = hkDot3(c, c);
    if (!(len2 < HK_FLT_EPSILON)) {
        hkAngularLimitInput plane;
        plane.m_current = hkDot3(twistA.m_quad, planeB.m_quad);
        plane.m_min = f.m_planeMinAngle;
        plane.m_max = f.m_planeMaxAngle;
        f32 inv = (f32)(1.0L / hkFsqrt(len2));
        plane.m_axis.m_quad = hkQuadSplat(inv) * c;
        hkJacobianBuilder_angularRowHalf_0020F160(&plane, in, out);
    }
}

// Slot 9: the constraint's Jacobian rows for this step: the pivots and axes
// in world space (each body's motion transform), the cone and plane limits,
// the twist (the angle of B's plane axis about the mean twist axis, against
// A's plane axis), the ball and socket rows and the friction rows about A's
// axes.
// PON_FIXTURE rag: poke=0x4F00010C:0x40500100 poke=0x4F000110:0x40600100 poke=0x4050013C:0x40700100
// PON_FIXTURE rag: poke=0x4060013C:0x40800100 poke=0x4F000194:{0x3F800000|0|0xBF800000|0x7FC00000}
// PON_FIXTURE rag: poke=0x4F000140:{0x3F800000|0|0x3F000000} poke=0x4F000144:{0|0x3F800000|0}
// PON_FIXTURE rag: poke=0x4F000170:{0x3F800000|0xBF800000|0x3F000000} poke=0x4F000174:{0|0|0x3F000000}
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=128 use=rag
// PON_TEST: stub=0x001B6F80:f{0.5|-3|1.25|0} deref=0x001AD9D0:0:16 deref=0x001AD9D0:1:16 deref=0x001AD9D0:2:16
// PON_TEST: deref=0x0020F160:0:0x1C deref=0x0020F540:0:16 deref=0x0020F540:1:16 deref=0x0020EFD0:0:16
PON_FUNC(0x001ADBB0) void hkRagdollConstraint::vf09(void* in, void* out) {
    hkRagdollConstraintFields& f = hkRagdollFieldsOf(this);
    hkJacobianSchema_writeHeader_0020EE40(in, out, f.m_solverResults, 8);
    hkRigidBody* bodyA = f.m_entityA;
    const hkTransform& tA = hkBodyTransform(bodyA);
    hkVector4 a[3];   // pivot, plane axis, twist axis of A in world space
    for (int i = 0; i < 3; i++)
        a[i].m_quad = hkRotateDir(hkGetRotation(tA), (&f.m_pivotInA)[i].m_quad);
    a[0].m_quad = a[0].m_quad + tA.m_translation.m_quad;
    const hkTransform& tB = hkBodyTransform(f.m_entityB);
    hkVector4 b[3];
    for (int i = 0; i < 3; i++)
        b[i].m_quad = hkRotateDir(hkGetRotation(tB), (&f.m_pivotInB)[i].m_quad);
    b[0].m_quad = b[0].m_quad + tB.m_translation.m_quad;
    hkRagdollConstraint_buildLimits_001AD9D0(this, a[2], b[2], b[1], in, out);

    hkAngularLimitInput twist;
    hkQuadReal n = Normalized3(b[2].m_quad + a[2].m_quad);
    hkQuadReal c = hkCross(n, b[1].m_quad);
    hkQuadReal d = hkCross(c, n);
    twist.m_min = f.m_twistMinAngle;
    twist.m_max = f.m_twistMaxAngle;
    twist.m_current = (f32)hkMath::atan2fApproximation(hkDot3(c, a[1].m_quad), hkDot3(d, a[1].m_quad));
    twist.m_axis.m_quad = n;
    hkJacobianBuilder_angularRowHalf_0020F160(&twist, in, out);
    hkJacobianBuilder_linear3_0020F540(&a[0], &b[0], in, out);
    if (f.m_maxFrictionTorque > 0.0f) {
        hkAngularFrictionInput friction;
        friction.m_maxFrictionTorque = f.m_maxFrictionTorque;
        friction.m_axes = hkBodyTransform(bodyA).m_rotation;
        friction.m_count = 3;
        friction.m_results = &f.m_solverResults[6];
        hkJacobianBuilder_angularRows_0020EFD0(&friction, in, out);
    }
}

// ---- the class functions (hkClass function table 0x002B2328) ----------------------------------
// getCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001ADEC0) void hkRagdollConstraint_getCinfoFunc(const void* object, void* info) {
    hkRagdollConstraint_getCinfo_001AD6C0((const hkRagdollConstraint*)object, (hkRagdollConstraintCinfo*)info);
}

// updateFromCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001ADED0) void hkRagdollConstraint_updateFromCinfoFunc(void* object, const void* info) {
    hkRagdollConstraint_updateFromCinfo_001AD9B0((hkRagdollConstraint*)object, (const hkRagdollConstraintCinfo*)info);
}

// Slot 3: the class description (hkClass "hkRagdollConstraint", 0x0037B52C).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001ADEE0) const hkClass* hkRagdollConstraint::getClassType() {
    return &g_hkRagdollConstraintClass_0037B52C;
}

// The defaults: no bodies, zero pivots and axes, cone cosine 1, plane limits
// +-0.025, twist limits +-0.5236, no friction.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001ADEF0) hkRagdollConstraintCinfo::hkRagdollConstraintCinfo() {
    hkRigidConstraintCinfo_ctor_001B32F0(this);
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    m_pivotA.m_quad = zero;
    m_pivotB.m_quad = zero;
    m_planeAxisA.m_quad = zero;
    m_planeAxisB.m_quad = zero;
    m_twistAxisA.m_quad = zero;
    m_twistAxisB.m_quad = zero;
    m_coneAngle = 1.0f;
    m_planeMinAngle = -0.025f;
    m_planeMaxAngle = 0.025f;
    m_twistMinAngle = -0.5236f;
    m_twistMaxAngle = 0.5236f;
    m_strength = 0.0f;
}

// createFunc: a new constraint (memory class 0x27, 0xE0 bytes).
// PON_TEST: args=ptr ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
PON_FUNC(0x001ADF50) void* hkRagdollConstraint_createFunc(const void* info) {
    return new hkRagdollConstraint(info);
}

// initCinfoFunc: constructs the info in place (MSVC tests the pointer).
// PON_TEST: args={0|ptr} ret=void
PON_FUNC(0x001ADFB0) void hkRagdollConstraint_initCinfoFunc(void* info) {
    if (info != NULL)
        new (info) hkRagdollConstraintCinfo;
}
