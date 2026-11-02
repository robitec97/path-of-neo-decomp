// hkMotions.cpp - Havok library (hkdynamics): the rigid body motions
// (0x001B3320-0x001B39FF, 0x001B3E40-0x001B5D2F): hkMotion's common methods and
// the keyframed, fixed, sphere-inertia and box-inertia motions with their
// stabilized variants (classes in hkMotions.h; vftables 0x002B25A0,
// 0x002B2620, 0x002B26A0, 0x002B3180, 0x002B3228, 0x002B3328, 0x002B32A8).
//
// Library code reconstructed from the binary (no RTTI, no strings). The
// spatial deactivator code between 0x001B3A50 and 0x001B3E3F is in
// ../entity/hkRigidBodyDeactivators.cpp; the folded `ret 4` 0x001B60D0 that
// several motion slots use is in ../constraint/contact/hkContactConstraint.cpp.
//
// Float code: vectors are packed SSE with the original's operand order; the
// step factors (dt * inverse mass, 1 - dt * damping, the angular distance) are
// x87 at 53-bit precision and rounded where the original stores them.
#include "havok/hkdynamics/motion/hkMotions.h"

// ---- functions of other files ----------------------------------------------------------------
// hkQuaternion::normalize: the game's out-of-line copy (SX2CharacterRigidBody.cpp).
void __thiscall hkQuaternion_normalize_0010A923(hkQuaternion* q);
PON_REF(0x0010A923, &hkQuaternion_normalize_0010A923);

// The vftables the constructors store.
extern const void* const g_hkKeyframedRigidMotionVftable_002B3180[];
PON_REF(0x002B3180, &g_hkKeyframedRigidMotionVftable_002B3180);
extern const void* const g_hkFixedRigidMotionVftable_002B3228[];
PON_REF(0x002B3228, &g_hkFixedRigidMotionVftable_002B3228);
extern const void* const g_hkStabilizedBoxMotionVftable_002B32A8[];
PON_REF(0x002B32A8, &g_hkStabilizedBoxMotionVftable_002B32A8);
extern const void* const g_hkBoxMotionVftable_002B3328[];
PON_REF(0x002B3328, &g_hkBoxMotionVftable_002B3328);

// ---- helpers (the library's inline code) ------------------------------------------------------
// Lane i of a vector in memory, as a float (the original's 4-byte loads and stores).
static inline f32& hkLane(hkVector4& v, int i) {
    return ((f32*)&v)[i];
}
static inline f32 hkLane(const hkVector4& v, int i) {
    return ((const f32*)&v)[i];
}
static inline void hkSetVftable(void* object, const void* const* vftable) {
    *(const void* const**)object = vftable;
}
static inline hkQuadReal hkQuadZero() {
    return (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
}
// x, y and z kept, w cleared (andps with the mask 0x002B3170).
static inline hkQuadReal hkMaskXyz(hkQuadReal v) {
    return (hkQuadReal)((hkQuadInt)v & (hkQuadInt){-1, -1, -1, 0});
}
// a x b, as (a.yzx * b.zxy) - (a.zxy * b.yzx).
static inline hkQuadReal hkCross(hkQuadReal a, hkQuadReal b) {
    return HK_SHUF(a, 1, 2, 0, 3) * HK_SHUF(b, 2, 0, 1, 3) - HK_SHUF(a, 2, 0, 1, 3) * HK_SHUF(b, 1, 2, 0, 3);
}
// |v| over x, y, z: sqrtss of z + (y + x).
static inline f32 hkLength3(hkQuadReal v) {
    hkQuadReal sq = v * v;
    return __builtin_ia32_sqrtss((hkQuadReal){sq[2] + (sq[1] + sq[0]), 0.0f, 0.0f, 0.0f})[0];
}
// A teleport: the angular distance of the step becomes huge (1000000 added).
static inline void hkMarkTeleport(hkRigidMotion* m) {
    hkLane(m->m_previousCenterOfMass, 3) = (f32)((x87)hkLane(m->m_previousCenterOfMass, 3) + 1000000.0f);
}
// 1 - dt * damping, negative values clamped to 0 (NaN kept).
static inline x87 hkDampingFactor(x87 dt, f32 damping) {
    x87 f = 1.0f - dt * damping;
    if (0.0f > f)
        f = 0.0f;
    return f;
}
// The rotation of the transform as a matrix.
static inline const hkMatrix3& hkMotionRotation(const hkRigidMotion* m) {
    return hkGetRotation(m->m_transform);
}

// The position step every integration ends with (inline in the original):
// the centre of mass moves by dt * v, the angular distance of the step is
// factor * dt * |w|, the rotation turns by dt * (0.5 w) * q (normalized), and
// the position follows the centre of mass. `matrixRotate`: the position comes
// from the new matrix (sphere and box motions) instead of the quaternion
// (keyframed and stabilized motions, the out-of-line 0x00103875).
static inline void hkStepPositions(hkRigidMotion* m, const hkStepInfo& info, hkQuadReal v, bool matrixRotate) {
    m->m_previousCenterOfMass = m->m_centerOfMassWorld;
    m->m_centerOfMassWorld.m_quad = m->m_centerOfMassWorld.m_quad + hkQuadSplat(info.m_deltaTime) * v;
    x87 angularStep = (x87)m->m_angularStepFactor * info.m_deltaTime;
    f32 length = hkLength3(m->m_angularVelocity.m_quad);
    hkLane(m->m_previousCenterOfMass, 3) = (f32)(angularStep * length);
    hkQuaternion halfOmega;
    halfOmega.m_vec.m_quad = hkMaskXyz(hkQuadSplat(0.5f) * m->m_angularVelocity.m_quad);
    hkQuaternion dq;
    hkQuaternion_setMul_001B3330(&dq, halfOmega, m->m_rotation);
    m->m_rotation.m_vec.m_quad = m->m_rotation.m_vec.m_quad + hkQuadSplat(info.m_deltaTime) * dq.m_vec.m_quad;
    hkQuaternion_normalize_0010A923(&m->m_rotation);
    hkGetRotation(m->m_transform).setFromQuaternion(m->m_rotation);
    if (matrixRotate) {
        m->m_transform.m_translation.m_quad =
            m->m_centerOfMassWorld.m_quad - hkRotateDir(hkMotionRotation(m), m->m_centerOfMassLocal.m_quad);
    } else {
        hkVector4Rotate r;
        r.setRotatedDir(m->m_rotation.m_vec, m->m_centerOfMassLocal);
        m->m_transform.m_translation.m_quad = m->m_centerOfMassWorld.m_quad - r.m_quad;
    }
    hkLane(m->m_centerOfMassWorld, 3) = 1.0f;
}

// One part of restep: the centre of mass and the rotation move by t (the
// x87 value; tf its float) with the saved velocities.
static inline void hkRestepBy(hkRigidMotion* m, x87 t, f32 tf, const hkVector4& savedV, const hkVector4& savedW) {
    m->m_previousCenterOfMass = m->m_centerOfMassWorld;
    m->m_centerOfMassWorld.m_quad = m->m_centerOfMassWorld.m_quad + hkQuadSplat(tf) * savedV.m_quad;
    f32 length = hkLength3(savedW.m_quad);
    hkLane(m->m_previousCenterOfMass, 3) = (f32)((x87)length * m->m_angularStepFactor * t);
    hkQuaternion halfOmega;
    halfOmega.m_vec.m_quad = hkMaskXyz(hkQuadSplat(0.5f) * savedW.m_quad);
    hkQuaternion dq;
    hkQuaternion_setMul_001B3330(&dq, halfOmega, m->m_rotation);
    m->m_rotation.m_vec.m_quad = m->m_rotation.m_vec.m_quad + hkQuadSplat(tf) * dq.m_vec.m_quad;
    hkQuaternion_normalize_0010A923(&m->m_rotation);
    hkGetRotation(m->m_transform).setFromQuaternion(m->m_rotation);
}

// Slot 29 of the sphere and box motions: back to the start of the step
// (-b * time), then forward by a * b; the time becomes a.
static inline void hkRestep(hkRigidMotion* m, f32 a, f32 b, const hkVector4& savedV, const hkVector4& savedW) {
    x87 t = -((x87)b * hkLane(m->m_centerOfMassWorld, 3));
    hkRestepBy(m, t, (f32)t, savedV, savedW);
    hkVector4Rotate r;
    r.setRotatedDir(m->m_rotation.m_vec, m->m_centerOfMassLocal);
    x87 u = (x87)a * b;
    m->m_transform.m_translation.m_quad = m->m_centerOfMassWorld.m_quad - r.m_quad;
    hkLane(m->m_centerOfMassWorld, 3) = 1.0f;
    hkRestepBy(m, u, (f32)u, savedV, savedW);
    hkVector4Rotate r2;
    r2.setRotatedDir(m->m_rotation.m_vec, m->m_centerOfMassLocal);
    m->m_transform.m_translation.m_quad = m->m_centerOfMassWorld.m_quad - r2.m_quad;
    hkLane(m->m_centerOfMassWorld, 3) = a;
}

// The sphere motion's velocity step (slot 2, inlined into slot 3).
static inline void hkSphereIntegrateVelocity(hkSphereMotion* m, const hkStepInfo& info, const hkVector4& gravity) {
    x87 dt = info.m_deltaTime;
    hkQuadReal force = m->m_force.m_quad;
    f32 linearScale = (f32)(dt * hkLane(m->m_centerOfMassLocal, 3));
    m->m_linearVelocity.m_quad = m->m_linearVelocity.m_quad + hkQuadSplat(linearScale) * force;
    m->m_linearVelocity.m_quad = m->m_linearVelocity.m_quad + hkQuadSplat((f32)dt) * gravity.m_quad;
    f32 linearDamping = (f32)hkDampingFactor(dt, m->m_linearDamping);
    m->m_linearVelocity.m_quad = hkQuadSplat(linearDamping) * m->m_linearVelocity.m_quad;
    f32 angularScale = (f32)(dt * m->m_inertiaInv);
    hkQuadReal torque = m->m_torque.m_quad;
    m->m_force.m_quad = hkQuadZero();
    m->m_angularVelocity.m_quad = m->m_angularVelocity.m_quad + hkQuadSplat(angularScale) * torque;
    m->m_torque.m_quad = hkQuadZero();
    f32 angularDamping = (f32)hkDampingFactor(dt, m->m_angularDamping);
    m->m_angularVelocity.m_quad = hkQuadSplat(angularDamping) * m->m_angularVelocity.m_quad;
}

// The box motion's velocity step (slot 2, inlined into slot 3): the torque is
// applied as an angular impulse (a direct call) when one was set.
static inline void hkBoxIntegrateVelocity(hkBoxMotion* m, const hkStepInfo& info, const hkVector4& gravity) {
    x87 dt = info.m_deltaTime;
    hkQuadReal force = m->m_force.m_quad;
    f32 linearScale = (f32)(dt * hkLane(m->m_centerOfMassLocal, 3));
    m->m_linearVelocity.m_quad = m->m_linearVelocity.m_quad + hkQuadSplat(linearScale) * force;
    m->m_linearVelocity.m_quad = m->m_linearVelocity.m_quad + hkQuadSplat((f32)dt) * gravity.m_quad;
    f32 linearDamping = (f32)hkDampingFactor(dt, m->m_linearDamping);
    m->m_linearVelocity.m_quad = hkQuadSplat(linearDamping) * m->m_linearVelocity.m_quad;
    f32 torqueFlag = hkLane(m->m_torque, 3);
    m->m_force.m_quad = hkQuadZero();
    if (torqueFlag != 0.0f) {
        hkVector4 impulse;
        impulse.m_quad = hkQuadSplat(info.m_deltaTime) * m->m_torque.m_quad;
        m->hkBoxMotion::applyAngularImpulse(impulse);
        m->m_torque.m_quad = hkQuadZero();
    }
    f32 angularDamping = (f32)hkDampingFactor(dt, m->m_angularDamping);
    m->m_angularVelocity.m_quad = hkQuadSplat(angularDamping) * m->m_angularVelocity.m_quad;
}

// The solver block of a body without a matrix (sphere, keyframed).
static inline hkSolverBody* hkExportIdentityBody(hkSolverBody* body, hkQuadReal invInertiaAndMass,
                                                 const hkRigidMotion* m) {
    body->m_type = 2;
    body->m_invInertiaAndMass.m_quad = invInertiaAndMass;
    body->m_centerOfMass = m->m_centerOfMassWorld;
    body->m_angularVelocity = m->m_angularVelocity;
    body->m_linearVelocity = m->m_linearVelocity;
    body->m_matrix.m_col[0].m_quad = hkQuadZero();
    body->m_matrix.m_col[1].m_quad = hkQuadZero();
    body->m_matrix.m_col[2].m_quad = hkQuadZero();
    body->m_matrix(0, 0) = 1.0f;
    body->m_matrix(1, 1) = 1.0f;
    body->m_matrix(2, 2) = 1.0f;
    body->m_noMatrix = 1;
    return body + 1;
}

// ---- test fixtures ------------------------------------------------------------------------
// "motion": `this` is a moving motion: angular factor, inverse inertia,
// damping (0, small, large enough to clamp, NaN), centre of mass with the
// inverse mass, a unit (or slightly denormalized) rotation, velocities, the
// world centre of mass with the time, an identity-like transform.
// PON_FIXTURE motion: poke=0x4F00010C:{0x3F800000|0x3F8CCCCD|0x3E99999A} poke=0x4F000110:{0x40000000|0x3E800000|0}
// PON_FIXTURE motion: poke=0x4F000114:{0|0x3DCCCCCD|0x42C80000|0x7FC00000} poke=0x4F000118:{0x3E4CCCCD|0|0x447A0000}
// PON_FIXTURE motion: poke=0x4F000120:{0x3E800000|0} poke=0x4F000124:{0xBDCCCCCD|0x3F000000} poke=0x4F000128:{0x3D4CCCCD|0}
// PON_FIXTURE motion: poke=0x4F00012C:{0x3E000000|0x3F800000|0}
// PON_FIXTURE motion: poke=0x4F000130:{0|0x3F000000|0x3E2AAAAB} poke=0x4F000134:{0|0x3F000000|0xBE4CCCCD}
// PON_FIXTURE motion: poke=0x4F000138:{0|0x3F000000|0x3DCCCCCD} poke=0x4F00013C:{0x3F800000|0x3F000000|0x3F7AE148}
// PON_FIXTURE motion: poke=0x4F000140:{0x40400000|0xC1200000|0} poke=0x4F000144:{0xBF800000|0x3F000000}
// PON_FIXTURE motion: poke=0x4F000148:{0x41200000|0x3DCCCCCD} poke=0x4F00014C:{0|0x3F800000}
// PON_FIXTURE motion: poke=0x4F000150:{0x3F800000|0|0xC0000000} poke=0x4F000154:{0x3E99999A|0x40490FDB}
// PON_FIXTURE motion: poke=0x4F000158:{0xBF000000|0} poke=0x4F00015C:{0|0x3F800000}
// PON_FIXTURE motion: poke=0x4F000170:{0x40A00000|0xC0000000} poke=0x4F000174:{0x3F800000|0x41200000}
// PON_FIXTURE motion: poke=0x4F000178:{0x3F000000|0} poke=0x4F00017C:{0x3F800000|0x3E99999A|0}
// "step": the step info's delta time (60 Hz, 0.5 s, 0).
// PON_FIXTURE step: poke=0x40000100:{0x3C888889|0x3F000000|0|0x3D4CCCCD}
// "rotation": a rotation matrix in the transform (identity, 90 degrees about z,
// a general one); the translation.
// PON_FIXTURE rotation: poke=0x4F000180:{0x3F800000|0|0x3F441B76} poke=0x4F000184:{0|0x3F800000|0x3F0C4B38}
// PON_FIXTURE rotation: poke=0x4F000188:{0|0|0xBE4CCCCD} poke=0x4F000190:{0|0xBF800000|0xBF0C4B38}
// PON_FIXTURE rotation: poke=0x4F000194:{0x3F800000|0|0x3F441B76} poke=0x4F000198:{0|0|0x3DCCCCCD}
// PON_FIXTURE rotation: poke=0x4F0001A0:{0|0|0x3E4CCCCD} poke=0x4F0001A4:{0|0|0xBDCCCCCD}
// PON_FIXTURE rotation: poke=0x4F0001A8:{0x3F800000|0x3F800000|0x3F7AE148}
// PON_FIXTURE rotation: poke=0x4F0001B0:{0x40000000|0} poke=0x4F0001B4:{0xBF800000|0x41200000}
// "steppers": the pure callees of the integrations run for real.
// PON_FIXTURE steppers: execute=0x001B3330 execute=0x0010A923 execute=0x001B7020 execute=0x00103875

// ---- the solver block size and the quaternion product --------------------------------------

// Slot 5 of every motion's vftable: the size of its solver block.
// PON_TEST: conv=thiscall ret=int seeds=4
PON_FUNC(0x001B3320) int __thiscall hkRigidMotion_getSolverBlockSize_001B3320(const hkRigidMotion* self) {
    return 0x80;
}

// this = q1 * q2: xyz = q1 x q2 + w1 q2 + w2 q1 (four lanes, SSE), then
// w = w1 w2 - q1.q2 (x87). Each partial result is stored (callers that pass
// `this` as an operand see it).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=96
// PON_TEST: poke=0x40000100:{0x3F000000|0|0xBF800000|0x7FC00000} poke=0x40000104:{0x3E800000|0x3F800000}
// PON_TEST: poke=0x40000108:{0xBDCCCCCD|0x40400000} poke=0x4000010C:{0x3F800000|0x3F3504F3|0}
// PON_TEST: poke=0x40100100:{0x3F3504F3|0x3E99999A} poke=0x40100104:{0|0xBF000000|0x3F000000}
// PON_TEST: poke=0x40100108:{0x3F000000|0x3DCCCCCD} poke=0x4010010C:{0x3F3504F3|0x3F800000|0xBF000000}
PON_FUNC(0x001B3330) void __thiscall hkQuaternion_setMul_001B3330(hkQuaternion* self, const hkQuaternion& q1,
                                                                   const hkQuaternion& q2) {
    hkQuadReal c = hkCross(q1.m_vec.m_quad, q2.m_vec.m_quad);
    self->m_vec.m_quad = c;
    c = c + hkQuadSplat(hkLane(q1.m_vec, 3)) * q2.m_vec.m_quad;
    self->m_vec.m_quad = c;
    c = c + hkQuadSplat(hkLane(q2.m_vec, 3)) * q1.m_vec.m_quad;
    self->m_vec.m_quad = c;
    hkQuadReal p = q1.m_vec.m_quad * q2.m_vec.m_quad;
    f32 dot = p[2] + (p[1] + p[0]);
    hkLane(self->m_vec, 3) = (f32)((x87)hkLane(q1.m_vec, 3) * hkLane(q2.m_vec, 3) - dot);
}

// ---- the keyframed motion -----------------------------------------------------------------

// The base constructor, then no inverse inertia, no mass (the direct
// setMassInv call) and the time at the end of the step.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x001B33F0) hkKeyframedRigidMotion* __thiscall hkKeyframedRigidMotion_ctor_001B33F0(
    hkKeyframedRigidMotion* self, const hkVector4& position, const hkQuaternion& rotation) {
    hkRigidMotion_ctor_001AE8E0(self, position, rotation);
    hkSetVftable(self, g_hkKeyframedRigidMotionVftable_002B3180);
    self->m_storedMotion = NULL;
    self->m_inertiaInv = 0.0f;
    self->hkRigidMotion::setMassInv(0.0f);
    hkLane(self->m_centerOfMassWorld, 3) = 1.0f;
    return self;
}

// Slot 3: no velocity step; a block with no inverse mass or inertia.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x001B3460) hkSolverBody* hkKeyframedRigidMotion::exportToSolver(const hkStepInfo& info,
                                                                         const hkVector4& gravity,
                                                                         hkSolverBody* body) {
    return hkExportIdentityBody(body, hkQuadZero(), this);
}

// Slot 4: the solver's velocities are not taken; the position step only.
// PON_TEST: conv=thiscall args=0x40000100,{0x3F800000|0x3F000000},ptr ret=ptr use=motion use=step use=steppers
PON_FUNC(0x001B34C0) hkSolverBody* hkKeyframedRigidMotion::importFromSolver(const hkStepInfo& info, f32 scale,
                                                                           hkSolverBody* body) {
    hkStepPositions(this, info, m_linearVelocity.m_quad, false);
    return body + 1;
}

// Slot 1.
// PON_TEST: conv=thiscall args=0x40000100 ret=void use=motion use=step use=steppers
PON_FUNC(0x001B3600) void hkKeyframedRigidMotion::integrate(const hkStepInfo& info) {
    hkStepPositions(this, info, m_linearVelocity.m_quad, false);
}

// ---- hkMotion's common methods --------------------------------------------------------------

// Slot 7: the inverse mass (0 for 0) through slot 8.
// PON_TEST: conv=thiscall args={0|0x40000000|0x3DCCCCCD|0x80000000|0x7FC00000|0x7F800000} ret=void seeds=32
// PON_TEST: poke=0x4F000100:0x002B3180
PON_FUNC(0x001B3730) void hkRigidMotion::setMass(f32 mass) {
    f32 massInv;
    if (mass == 0.0f)
        massInv = 0.0f;
    else
        massInv = (f32)(1.0f / (x87)mass);
    setMassInv(massInv);
}

// Slot 8.
// PON_TEST: conv=thiscall args=float ret=void seeds=8
PON_FUNC(0x001B3770) void hkRigidMotion::setMassInv(f32 massInv) {
    hkLane(m_centerOfMassLocal, 3) = massInv;
}

// Slot 15: a teleport; the centre of mass (the inverse mass in its w lane
// kept), its world position (the time kept).
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x001B69D0 use=motion use=rotation
PON_FUNC(0x001B3780) void hkRigidMotion::setCenterOfMassInLocal(const hkVector4& com) {
    hkMarkTeleport(this);
    f32 massInv = hkLane(m_centerOfMassLocal, 3);
    m_centerOfMassLocal = com;
    hkLane(m_centerOfMassLocal, 3) = massInv;
    f32 time = hkLane(m_centerOfMassWorld, 3);
    m_centerOfMassWorld.setTransformedPos_001B69D0(m_transform, m_centerOfMassLocal);
    hkLane(m_centerOfMassWorld, 3) = time;
}

// Slot 16: a teleport to the position.
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x001B69D0 use=motion use=rotation
PON_FUNC(0x001B37D0) void hkRigidMotion::setPosition(const hkVector4& position) {
    m_transform.m_translation = position;
    m_centerOfMassWorld.setTransformedPos_001B69D0(m_transform, m_centerOfMassLocal);
    m_previousCenterOfMass = m_centerOfMassWorld;
    hkMarkTeleport(this);
    hkLane(m_centerOfMassWorld, 3) = 0.0f;
}

// Slot 17: a teleport to the rotation (the position kept).
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x001B69D0 execute=0x001B7020 use=motion use=rotation
// PON_TEST: poke=0x40000100:{0|0x3F3504F3} poke=0x40000104:{0|0x3F3504F3} poke=0x40000108:0 poke=0x4000010C:{0x3F800000|0}
PON_FUNC(0x001B3820) void hkRigidMotion::setRotation(const hkQuaternion& rotation) {
    hkMarkTeleport(this);
    m_rotation = rotation;
    hkGetRotation(m_transform).setFromQuaternion(m_rotation);
    m_centerOfMassWorld.setTransformedPos_001B69D0(m_transform, m_centerOfMassLocal);
    hkLane(m_centerOfMassWorld, 3) = 0.0f;
}

// Slot 18.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void execute=0x001B69D0 execute=0x001B7020 use=motion use=rotation
// PON_TEST: poke=0x40100100:{0|0x3F3504F3} poke=0x40100104:{0|0x3F3504F3} poke=0x40100108:0 poke=0x4010010C:{0x3F800000|0}
PON_FUNC(0x001B3870) void hkRigidMotion::setPositionAndRotation(const hkVector4& position,
                                                                const hkQuaternion& rotation) {
    hkMarkTeleport(this);
    m_rotation = rotation;
    hkGetRotation(m_transform).setFromQuaternion(m_rotation);
    m_transform.m_translation = position;
    m_centerOfMassWorld.setTransformedPos_001B69D0(m_transform, m_centerOfMassLocal);
    hkLane(m_centerOfMassWorld, 3) = 0.0f;
}

// Slot 20.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B38C0) void hkRigidMotion::setLinearVelocity(const hkVector4& v) {
    m_linearVelocity = v;
}

// Slot 21.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B38D0) void hkRigidMotion::setAngularVelocity(const hkVector4& w) {
    m_angularVelocity = w;
}

// Slot 22: v + w x (p - centre of mass). The cross product is stored first.
// PON_TEST: conv=thiscall args=ptr,{ptr|0x4F000140} ret=void use=motion
PON_FUNC(0x001B38E0) void hkRigidMotion::getPointVelocity(const hkVector4& p, hkVector4& out) {
    hkQuadReal c = hkCross(m_angularVelocity.m_quad, p.m_quad - m_centerOfMassWorld.m_quad);
    out.m_quad = c;
    out.m_quad = c + m_linearVelocity.m_quad;
}

// Slot 23.
// PON_TEST: conv=thiscall args=ptr ret=void use=motion
PON_FUNC(0x001B3940) void hkRigidMotion::applyLinearImpulse(const hkVector4& impulse) {
    m_linearVelocity.m_quad = m_linearVelocity.m_quad + hkQuadSplat(hkLane(m_centerOfMassLocal, 3)) * impulse.m_quad;
}

// Slot 30: the rotation, velocities, centres of mass and transform into
// another motion.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001B3980) void hkRigidMotion::getMotionStateCopy(hkRigidMotion* out) {
    out->m_rotation = m_rotation;
    out->m_linearVelocity = m_linearVelocity;
    out->m_angularVelocity = m_angularVelocity;
    out->m_previousCenterOfMass = m_previousCenterOfMass;
    out->m_centerOfMassWorld = m_centerOfMassWorld;
    out->m_transform.m_rotation[0] = m_transform.m_rotation[0];
    out->m_transform.m_rotation[1] = m_transform.m_rotation[1];
    out->m_transform.m_rotation[2] = m_transform.m_rotation[2];
    out->m_transform.m_translation = m_transform.m_translation;
}

// Slot 19: a teleport to the transform (the quaternion from the argument's
// rotation).
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x001B6BA0 execute=0x001B69D0 use=motion
// PON_TEST: poke=0x40000100:{0x3F800000|0x3F441B76} poke=0x40000104:{0|0x3F0C4B38} poke=0x40000108:{0|0xBE4CCCCD}
// PON_TEST: poke=0x40000110:{0|0xBF0C4B38} poke=0x40000114:{0x3F800000|0x3F441B76} poke=0x40000118:{0|0x3DCCCCCD}
// PON_TEST: poke=0x40000120:{0|0x3E4CCCCD} poke=0x40000124:{0|0xBDCCCCCD} poke=0x40000128:{0x3F800000|0x3F7AE148}
PON_FUNC(0x001B39F0) void hkRigidMotion::setTransform(const hkTransform& transform) {
    hkMarkTeleport(this);
    m_transform.m_rotation[0] = transform.m_rotation[0];
    m_transform.m_rotation[1] = transform.m_rotation[1];
    m_transform.m_rotation[2] = transform.m_rotation[2];
    m_transform.m_translation = transform.m_translation;
    m_rotation.setFromRotation(hkGetRotation(transform));
    m_centerOfMassWorld.setTransformedPos_001B69D0(m_transform, m_centerOfMassLocal);
    hkLane(m_centerOfMassWorld, 3) = 0.0f;
}

// ---- the sphere motion --------------------------------------------------------------------

// Slots 9 / 10: 1 / inverse inertia on the diagonal.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000110:{0x40000000|0x3E800000|0|0x7FC00000|0x3EAAAAAB}
PON_FUNC(0x001B3E40) void hkSphereMotion::getInertiaLocal(hkMatrix3& out) {
    f32 inertia = (f32)(1.0f / (x87)m_inertiaInv);
    out.m_col[0].m_quad = hkQuadZero();
    out.m_col[1].m_quad = hkQuadZero();
    out.m_col[2].m_quad = hkQuadZero();
    out(0, 0) = inertia;
    out(1, 1) = inertia;
    out(2, 2) = inertia;
}

// Slot 11: the inverse of the largest diagonal element (0 unless positive).
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128
// PON_TEST: poke=0x40000100:{0x40000000|0x3F800000|0x7FC00000|0xBF800000|0} poke=0x40000114:{0x40400000|0x3F800000|0x7FC00000|0}
// PON_TEST: poke=0x40000128:{0x3F000000|0x40800000|0x7FC00000|0xC0000000|0x3F800000}
PON_FUNC(0x001B3E70) void hkSphereMotion::setInertiaLocal(const hkMatrix3& inertia) {
    f32 a = inertia(0, 0);
    f32 b = inertia(1, 1);
    f32 m = (a > b) ? a : b;
    f32 c = inertia(2, 2);
    if (!(m > c))
        m = c;
    if (m > 0.0f)
        m_inertiaInv = (f32)(1.0f / (x87)m);
    else
        m_inertiaInv = 0.0f;
}

// Slot 12: the smallest diagonal element of the inverse.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128
// PON_TEST: poke=0x40000100:{0x40000000|0x3F800000|0x7FC00000|0xBF800000|0} poke=0x40000114:{0x40400000|0x3F800000|0x7FC00000|0}
// PON_TEST: poke=0x40000128:{0x3F000000|0x40800000|0x7FC00000|0xC0000000|0x3F800000}
PON_FUNC(0x001B3ED0) void hkSphereMotion::setInertiaInvLocal(const hkMatrix3& inertiaInv) {
    f32 a = inertiaInv(0, 0);
    f32 b = inertiaInv(1, 1);
    f32 m = (a < b) ? a : b;
    f32 c = inertiaInv(2, 2);
    m_inertiaInv = (m < c) ? m : c;
}

// Slots 13 / 14: the inverse inertia on the diagonal.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B3F10) void hkSphereMotion::getInertiaInvLocal(hkMatrix3& out) {
    f32 inertiaInv = m_inertiaInv;
    out.m_col[0].m_quad = hkQuadZero();
    out.m_col[1].m_quad = hkQuadZero();
    out.m_col[2].m_quad = hkQuadZero();
    out(0, 0) = inertiaInv;
    out(1, 1) = inertiaInv;
    out(2, 2) = inertiaInv;
}

// Slot 24: linear part with the inverse mass, angular part (p - centre of
// mass) x impulse with the inverse inertia. The impulse and the point are
// read again after the linear velocity is stored.
// PON_TEST: conv=thiscall args={ptr|0x4F000140},ptr ret=void use=motion
PON_FUNC(0x001B3F40) void hkSphereMotion::applyPointImpulse(const hkVector4& impulse, const hkVector4& p) {
    m_linearVelocity.m_quad = m_linearVelocity.m_quad + hkQuadSplat(hkLane(m_centerOfMassLocal, 3)) * impulse.m_quad;
    hkQuadReal r = p.m_quad - m_centerOfMassWorld.m_quad;
    hkQuadReal c = hkCross(r, impulse.m_quad);
    m_angularVelocity.m_quad = m_angularVelocity.m_quad + hkQuadSplat(m_inertiaInv) * c;
}

// Slot 25.
// PON_TEST: conv=thiscall args=ptr ret=void use=motion
PON_FUNC(0x001B3FD0) void hkSphereMotion::applyAngularImpulse(const hkVector4& impulse) {
    m_angularVelocity.m_quad = m_angularVelocity.m_quad + hkQuadSplat(m_inertiaInv) * impulse.m_quad;
}

// Slot 27: forces accumulate until the next step.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B4010) void hkSphereMotion::applyForce(const hkVector4& force) {
    m_force.m_quad = m_force.m_quad + force.m_quad;
}

// Slot 26: the force and its torque about the centre of mass.
// PON_TEST: conv=thiscall args={ptr|0x4F0001C0},ptr ret=void use=motion
PON_FUNC(0x001B4040) void hkSphereMotion::applyForceAtPoint(const hkVector4& force, const hkVector4& p) {
    m_force.m_quad = m_force.m_quad + force.m_quad;
    hkQuadReal r = p.m_quad - m_centerOfMassWorld.m_quad;
    m_torque.m_quad = m_torque.m_quad + hkCross(r, force.m_quad);
    hkLane(m_torque, 3) = 1.0f;
}

// Slot 28.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B40C0) void hkSphereMotion::applyTorque(const hkVector4& torque) {
    m_torque.m_quad = m_torque.m_quad + torque.m_quad;
    hkLane(m_torque, 3) = 1.0f;
}

// Slot 2.
// PON_TEST: conv=thiscall args=0x40000100,ptr ret=void use=motion use=step
PON_FUNC(0x001B40F0) void hkSphereMotion::integrateVelocity(const hkStepInfo& info, const hkVector4& gravity) {
    hkSphereIntegrateVelocity(this, info, gravity);
}

// Slot 3: slot 2, then a block with the inverse inertia in x, y, z and the
// inverse mass in w, no matrix.
// PON_TEST: conv=thiscall args=0x40000100,ptr,ptr ret=ptr use=motion use=step
PON_FUNC(0x001B4210) hkSolverBody* hkSphereMotion::exportToSolver(const hkStepInfo& info, const hkVector4& gravity,
                                                                 hkSolverBody* body) {
    hkSphereIntegrateVelocity(this, info, gravity);
    hkQuadReal invInertiaAndMass = hkQuadSplat(m_inertiaInv);
    invInertiaAndMass[3] = hkLane(m_centerOfMassLocal, 3);
    return hkExportIdentityBody(body, invInertiaAndMass, this);
}

// Slot 1: the velocities are saved for restep.
// PON_TEST: conv=thiscall args=0x40000100 ret=void use=motion use=step use=steppers use=rotation
PON_FUNC(0x001B4390) void hkSphereMotion::integrate(const hkStepInfo& info) {
    hkQuadReal v = m_linearVelocity.m_quad;
    m_savedLinearVelocity.m_quad = v;
    m_savedAngularVelocity = m_angularVelocity;
    hkStepPositions(this, info, v, true);
}

// Slot 4: integrates with the solver's scaled velocities (+0x40 / +0x50),
// then takes its final velocities (+0x10 / +0x20, w cleared).
// PON_TEST: conv=thiscall args=0x40000100,{0x3F800000|0x3F000000|0x40000000},ptr ret=ptr use=motion use=step
// PON_TEST: use=steppers use=rotation
PON_FUNC(0x001B44F0) hkSolverBody* hkSphereMotion::importFromSolver(const hkStepInfo& info, f32 scale,
                                                                   hkSolverBody* body) {
    m_linearVelocity.m_quad = hkQuadSplat(scale) * body->m_centerOfMass.m_quad;
    hkQuadReal v = m_linearVelocity.m_quad;
    m_angularVelocity.m_quad = hkQuadSplat(scale) * body->m_matrix.m_col[0].m_quad;
    m_savedLinearVelocity.m_quad = v;
    m_savedAngularVelocity = m_angularVelocity;
    hkStepPositions(this, info, v, true);
    m_linearVelocity = body->m_linearVelocity;
    m_angularVelocity = body->m_angularVelocity;
    m_linearVelocity.m_quad = hkMaskXyz(m_linearVelocity.m_quad);
    m_angularVelocity.m_quad = hkMaskXyz(m_angularVelocity.m_quad);
    return body + 1;
}

// Slot 29.
// PON_TEST: conv=thiscall args={0x3F800000|0x3F000000|0|0x3F400000|0x3E4CCCCD},{0x3C888889|0x3F000000|0x3F800000|0x3DCCCCCD} ret=void seeds=96
// PON_TEST: use=motion use=steppers use=rotation
// PON_TEST: poke=0x4F0001E0:{0x3F800000|0xC0000000} poke=0x4F0001E4:{0x3E800000|0} poke=0x4F0001E8:{0xBF000000|0x40400000}
// PON_TEST: poke=0x4F0001F0:{0x3F000000|0|0x40000000} poke=0x4F0001F4:{0xBE800000|0} poke=0x4F0001F8:{0x3E000000|0x3F800000}
PON_FUNC(0x001B46D0) void hkSphereMotion::restep(f32 a, f32 b) {
    hkRestep(this, a, b, m_savedLinearVelocity, m_savedAngularVelocity);
}

// The stabilized sphere's slot 4: the scaled solver velocities (w cleared)
// are integrated and kept.
// PON_TEST: conv=thiscall args=0x40000100,{0x3F800000|0x3F000000|0x40000000},ptr ret=ptr use=motion use=step
// PON_TEST: use=steppers
PON_FUNC(0x001B4920) hkSolverBody* hkStabilizedSphereMotion::importFromSolver(const hkStepInfo& info, f32 scale,
                                                                             hkSolverBody* body) {
    m_linearVelocity.m_quad = hkQuadSplat(scale) * body->m_centerOfMass.m_quad;
    m_angularVelocity.m_quad = hkQuadSplat(scale) * body->m_matrix.m_col[0].m_quad;
    m_linearVelocity.m_quad = hkMaskXyz(m_linearVelocity.m_quad);
    m_angularVelocity.m_quad = hkMaskXyz(m_angularVelocity.m_quad);
    hkQuadReal v = m_linearVelocity.m_quad;
    m_savedLinearVelocity.m_quad = v;
    m_savedAngularVelocity = m_angularVelocity;
    hkStepPositions(this, info, v, false);
    return body + 1;
}

// ---- the fixed motion and the keyframed motion's empty slots ---------------------------------

// The fixed motion's slot 4: nothing to take.
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=ptr seeds=8
PON_FUNC(0x001B4AC0) hkSolverBody* hkFixedRigidMotion::importFromSolver(const hkStepInfo& info, f32 scale,
                                                                       hkSolverBody* body) {
    return body + 1;
}

// The keyframed and fixed motions' slots 2, 24, 26 and 29: nothing to do
// (two arguments; the linker folded them).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=4
PON_FUNC(0x001B4AD0) void __thiscall hkRigidMotion_ignoreTwoArguments_001B4AD0(hkRigidMotion* self, const void* a,
                                                                                const void* b) {
}

// The keyframed constructor, then the fixed motion's vftable, no inertia and
// no mass again.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x001B4AE0) hkFixedRigidMotion* __thiscall hkFixedRigidMotion_ctor_001B4AE0(hkFixedRigidMotion* self,
                                                                                    const hkVector4& position,
                                                                                    const hkQuaternion& rotation) {
    hkKeyframedRigidMotion_ctor_001B33F0(self, position, rotation);
    hkSetVftable(self, g_hkFixedRigidMotionVftable_002B3228);
    self->m_inertiaInv = 0.0f;
    self->hkRigidMotion::setMassInv(0.0f);
    hkLane(self->m_centerOfMassWorld, 3) = 1.0f;
    return self;
}

// The fixed motion's destructor: hkBaseObject's (a jump to the folded 0x001835D0).
// PON_TEST: conv=thiscall ret=void seeds=4
PON_FUNC(0x001B4B70) void __thiscall hkFixedRigidMotion_dtor_001B4B70(hkFixedRigidMotion* self) {
    hkBaseObject_emptyDestructor_001835D0(self);
}

// The fixed motion's deleting destructor (slot 0 of 0x002B3228): memory class 0x29.
// PON_TEST: conv=thiscall args={0|1} ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000104:{0xD0|0x80D0}
PON_FUNC(0x001B4B40) void* __thiscall hkFixedRigidMotion_deletingDtor_001B4B40(hkFixedRigidMotion* self,
                                                                               unsigned int flags) {
    hkFixedRigidMotion_dtor_001B4B70(self);
    if (flags & 1)
        g_hkMemory_0037B1A0->deallocateChunk(self, self->m_memSizeAndFlags, HK_MEMCLASS_MOTION);
    return self;
}

// The keyframed and fixed motions' slots 9, 10, 13 and 14: no inertia.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=4
PON_FUNC(0x001B4B80) void __thiscall hkRigidMotion_getZeroInertia_001B4B80(hkRigidMotion* self, hkMatrix3& out) {
    out.m_col[0].m_quad = hkQuadZero();
    out.m_col[1].m_quad = hkQuadZero();
    out.m_col[2].m_quad = hkQuadZero();
}

// The fixed motion's slot 3: an all-zero block (the matrix flag not written).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x001B4BA0) hkSolverBody* hkFixedRigidMotion::exportToSolver(const hkStepInfo& info,
                                                                     const hkVector4& gravity, hkSolverBody* body) {
    body->m_type = 2;
    body->m_invInertiaAndMass.m_quad = hkQuadZero();
    body->m_linearVelocity.m_quad = hkQuadZero();
    body->m_angularVelocity.m_quad = hkQuadZero();
    body->m_centerOfMass.m_quad = hkQuadZero();
    body->m_matrix.m_col[0].m_quad = hkQuadZero();
    body->m_matrix.m_col[1].m_quad = hkQuadZero();
    body->m_matrix.m_col[2].m_quad = hkQuadZero();
    return body + 1;
}

// Slot 31: the angular factor, centre of mass (without mass) and the world
// centres of mass of another motion.
// PON_TEST: conv=thiscall args={ptr|0} ret=void
PON_FUNC(0x001B4BE0) void hkKeyframedRigidMotion::setStoredMotion(hkRigidMotion* motion) {
    m_storedMotion = motion;
    if (motion != NULL) {
        m_angularStepFactor = motion->m_angularStepFactor;
        m_centerOfMassLocal = motion->m_centerOfMassLocal;
        hkLane(m_centerOfMassLocal, 3) = 0.0f;
        m_centerOfMassWorld = motion->m_centerOfMassWorld;
        m_previousCenterOfMass = motion->m_previousCenterOfMass;
    }
}

// The fixed motion's slot 30: as hkMotion's, with zero velocities.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001B4C20) void hkFixedRigidMotion::getMotionStateCopy(hkRigidMotion* out) {
    out->m_rotation = m_rotation;
    out->m_linearVelocity.m_quad = hkQuadZero();
    out->m_angularVelocity.m_quad = hkQuadZero();
    out->m_previousCenterOfMass = m_previousCenterOfMass;
    out->m_centerOfMassWorld = m_centerOfMassWorld;
    out->m_transform.m_rotation[0] = m_transform.m_rotation[0];
    out->m_transform.m_rotation[1] = m_transform.m_rotation[1];
    out->m_transform.m_rotation[2] = m_transform.m_rotation[2];
    out->m_transform.m_translation = m_transform.m_translation;
}

// ---- the box motion -------------------------------------------------------------------------

// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x001B4C90) hkStabilizedBoxMotion* __thiscall hkStabilizedBoxMotion_ctor_001B4C90(
    hkStabilizedBoxMotion* self, const hkVector4& position, const hkQuaternion& rotation) {
    hkBoxMotion_ctor_001B5160(self, position, rotation);
    hkSetVftable(self, g_hkStabilizedBoxMotionVftable_002B32A8);
    return self;
}

// The stabilized box's slot 4: the scaled solver velocities (the angular one
// rotated into the world, w cleared) are integrated and kept.
// PON_TEST: conv=thiscall args=0x40000100,{0x3F800000|0x3F000000|0x40000000},ptr ret=ptr use=motion use=step
// PON_TEST: use=steppers use=rotation
PON_FUNC(0x001B4CB0) hkSolverBody* hkStabilizedBoxMotion::importFromSolver(const hkStepInfo& info, f32 scale,
                                                                          hkSolverBody* body) {
    m_linearVelocity.m_quad = hkQuadSplat(scale) * body->m_centerOfMass.m_quad;
    m_angularVelocity.m_quad =
        hkQuadSplat(scale) * hkRotateDir(hkMotionRotation(this), body->m_matrix.m_col[0].m_quad);
    m_linearVelocity.m_quad = hkMaskXyz(m_linearVelocity.m_quad);
    m_angularVelocity.m_quad = hkMaskXyz(m_angularVelocity.m_quad);
    hkQuadReal v = m_linearVelocity.m_quad;
    m_savedLinearVelocity.m_quad = v;
    m_savedAngularVelocity = m_angularVelocity;
    hkStepPositions(this, info, v, false);
    return body + 1;
}

// Slot 7: no test for 0.
// PON_TEST: conv=thiscall args={0x40000000|0x3DCCCCCD|0|0x7FC00000} ret=void seeds=16 poke=0x4F000100:0x002B3328
PON_FUNC(0x001B4E90) void hkBoxMotion::setMass(f32 mass) {
    setMassInv((f32)(1.0f / (x87)mass));
}

// Slot 9: the inverse of the diagonal inverse inertia.
// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F0001E0:{0x40000000|0|0x3EAAAAAB} poke=0x4F0001E4:{0x3F800000|0x7FC00000} poke=0x4F0001E8:{0x3E800000|0x41200000}
PON_FUNC(0x001B4EB0) void hkBoxMotion::getInertiaLocal(hkMatrix3& out) {
    x87 a = 1.0f / (x87)hkLane(m_inertiaInvLocal, 0);
    x87 b = 1.0f / (x87)hkLane(m_inertiaInvLocal, 1);
    x87 c = 1.0f / (x87)hkLane(m_inertiaInvLocal, 2);
    out.m_col[0].m_quad = hkQuadZero();
    out.m_col[1].m_quad = hkQuadZero();
    out.m_col[2].m_quad = hkQuadZero();
    out(0, 0) = (f32)a;
    out(1, 1) = (f32)b;
    out(2, 2) = (f32)c;
}

// Slot 13.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B4F10) void hkBoxMotion::getInertiaInvLocal(hkMatrix3& out) {
    f32 c = hkLane(m_inertiaInvLocal, 2);
    f32 a = hkLane(m_inertiaInvLocal, 0);
    f32 b = hkLane(m_inertiaInvLocal, 1);
    out.m_col[0].m_quad = hkQuadZero();
    out.m_col[1].m_quad = hkQuadZero();
    out.m_col[2].m_quad = hkQuadZero();
    out(0, 0) = a;
    out(1, 1) = b;
    out(2, 2) = c;
}

// Slot 14: R * diag(inverse inertia) * R^T (the scaled columns built in the
// frame, then hkMatrix3::setMulInverse).
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x001B6EA0 use=rotation
// PON_TEST: poke=0x4F0001E0:{0x40000000|0x3EAAAAAB} poke=0x4F0001E4:{0x3F800000|0x3E800000} poke=0x4F0001E8:{0x3E800000|0x41200000}
PON_FUNC(0x001B4F60) void hkBoxMotion::getInertiaInvWorld(hkMatrix3& out) {
    const hkMatrix3& r = hkMotionRotation(this);
    hkMatrix3 scaled;
    scaled.m_col[0].m_quad = hkQuadSplat(hkLane(m_inertiaInvLocal, 0)) * r.m_col[0].m_quad;
    scaled.m_col[1].m_quad = hkQuadSplat(hkLane(m_inertiaInvLocal, 1)) * r.m_col[1].m_quad;
    scaled.m_col[2].m_quad = hkQuadSplat(hkLane(m_inertiaInvLocal, 2)) * r.m_col[2].m_quad;
    out.setMulInverse(scaled, r);
}

// Slot 10: the local inertia in the world frame (hkMatrix3::changeBasis).
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x001B6F50 use=rotation
// PON_TEST: poke=0x4F0001E0:{0x40000000|0x3EAAAAAB} poke=0x4F0001E4:{0x3F800000|0x3E800000} poke=0x4F0001E8:{0x3E800000|0x41200000}
PON_FUNC(0x001B5000) void hkBoxMotion::getInertiaWorld(hkMatrix3& out) {
    x87 a = 1.0f / (x87)hkLane(m_inertiaInvLocal, 0);
    x87 b = 1.0f / (x87)hkLane(m_inertiaInvLocal, 1);
    x87 c = 1.0f / (x87)hkLane(m_inertiaInvLocal, 2);
    out.m_col[0].m_quad = hkQuadZero();
    out.m_col[1].m_quad = hkQuadZero();
    out.m_col[2].m_quad = hkQuadZero();
    out(0, 0) = (f32)a;
    out(1, 1) = (f32)b;
    out(2, 2) = (f32)c;
    out.changeBasis(hkMotionRotation(this));
}

// Slot 8: the inverse mass is kept in the inertia's w lane too.
// PON_TEST: conv=thiscall args=float ret=void seeds=8
PON_FUNC(0x001B5060) void hkBoxMotion::setMassInv(f32 massInv) {
    hkLane(m_centerOfMassLocal, 3) = massInv;
    hkLane(m_inertiaInvLocal, 3) = massInv;
}

// Slot 27.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B5080) void hkBoxMotion::applyForce(const hkVector4& force) {
    m_force.m_quad = m_force.m_quad + force.m_quad;
}

// Slot 26.
// PON_TEST: conv=thiscall args={ptr|0x4F0001F0},ptr ret=void use=motion
PON_FUNC(0x001B50B0) void hkBoxMotion::applyForceAtPoint(const hkVector4& force, const hkVector4& p) {
    m_force.m_quad = m_force.m_quad + force.m_quad;
    hkQuadReal r = p.m_quad - m_centerOfMassWorld.m_quad;
    m_torque.m_quad = m_torque.m_quad + hkCross(r, force.m_quad);
    hkLane(m_torque, 3) = 1.0f;
}

// Slot 28.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B5130) void hkBoxMotion::applyTorque(const hkVector4& torque) {
    m_torque.m_quad = m_torque.m_quad + torque.m_quad;
    hkLane(m_torque, 3) = 1.0f;
}

// The base constructor, then unit inverse inertia, no forces and the box's
// inverse inertia marker -1.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x001B5160) hkBoxMotion* __thiscall hkBoxMotion_ctor_001B5160(hkBoxMotion* self, const hkVector4& position,
                                                                      const hkQuaternion& rotation) {
    hkRigidMotion_ctor_001AE8E0(self, position, rotation);
    hkSetVftable(self, g_hkBoxMotionVftable_002B3328);
    self->m_inertiaInvLocal.m_quad = hkQuadSplat(1.0f);
    self->m_force.m_quad = hkQuadZero();
    self->m_torque.m_quad = hkQuadZero();
    self->m_savedLinearVelocity.m_quad = hkQuadZero();
    self->m_savedAngularVelocity.m_quad = hkQuadZero();
    self->m_inertiaInv = -1.0f;
    return self;
}

// Slot 11: the inverses of the diagonal (the w lane kept).
// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x40000100:{0x40000000|0|0x3EAAAAAB} poke=0x40000114:{0x3F800000|0x7FC00000} poke=0x40000128:{0x3E800000|0x41200000}
PON_FUNC(0x001B51D0) void hkBoxMotion::setInertiaLocal(const hkMatrix3& inertia) {
    x87 b = 1.0f / (x87)inertia(1, 1);
    f32 massInv = hkLane(m_inertiaInvLocal, 3);
    x87 c = 1.0f / (x87)inertia(2, 2);
    x87 a = 1.0f / (x87)inertia(0, 0);
    hkLane(m_inertiaInvLocal, 0) = (f32)a;
    hkLane(m_inertiaInvLocal, 1) = (f32)b;
    hkLane(m_inertiaInvLocal, 2) = (f32)c;
    hkLane(m_inertiaInvLocal, 3) = massInv;
}

// Slot 12: the diagonal (the w lane kept).
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B5220) void hkBoxMotion::setInertiaInvLocal(const hkMatrix3& inertiaInv) {
    f32 c = inertiaInv(2, 2);
    f32 b = inertiaInv(1, 1);
    hkLane(m_inertiaInvLocal, 0) = inertiaInv(0, 0);
    hkLane(m_inertiaInvLocal, 1) = b;
    hkLane(m_inertiaInvLocal, 2) = c;
}

// Slot 24: the angular part through the local inverse inertia,
// R (I^-1 (R^T ((p - centre of mass) x impulse))).
// PON_TEST: conv=thiscall args={ptr|0x4F000140},ptr ret=void use=motion use=rotation
// PON_TEST: poke=0x4F0001E0:{0x40000000|0x3EAAAAAB} poke=0x4F0001E4:{0x3F800000|0x3E800000} poke=0x4F0001E8:{0x3E800000|0x41200000}
PON_FUNC(0x001B5250) void hkBoxMotion::applyPointImpulse(const hkVector4& impulse, const hkVector4& p) {
    m_linearVelocity.m_quad = m_linearVelocity.m_quad + hkQuadSplat(hkLane(m_centerOfMassLocal, 3)) * impulse.m_quad;
    hkQuadReal r = p.m_quad - m_centerOfMassWorld.m_quad;
    hkQuadReal c = hkCross(r, impulse.m_quad);
    const hkMatrix3& rot = hkMotionRotation(this);
    hkQuadReal rx, ry, rz;
    hkTranspose3(rot.m_col[0].m_quad, rot.m_col[1].m_quad, rot.m_col[2].m_quad, rx, ry, rz);
    hkQuadReal local = m_inertiaInvLocal.m_quad * hkRotateInverseDir(rx, ry, rz, c);
    m_angularVelocity.m_quad = m_angularVelocity.m_quad + hkRotateDir(rot, local);
}

// Slot 25.
// PON_TEST: conv=thiscall args={ptr|0x4F000150} ret=void use=motion use=rotation
// PON_TEST: poke=0x4F0001E0:{0x40000000|0x3EAAAAAB} poke=0x4F0001E4:{0x3F800000|0x3E800000} poke=0x4F0001E8:{0x3E800000|0x41200000}
PON_FUNC(0x001B5370) void hkBoxMotion::applyAngularImpulse(const hkVector4& impulse) {
    const hkMatrix3& rot = hkMotionRotation(this);
    hkQuadReal rx, ry, rz;
    hkTranspose3(rot.m_col[0].m_quad, rot.m_col[1].m_quad, rot.m_col[2].m_quad, rx, ry, rz);
    hkQuadReal local = m_inertiaInvLocal.m_quad * hkRotateInverseDir(rx, ry, rz, impulse.m_quad);
    m_angularVelocity.m_quad = m_angularVelocity.m_quad + hkRotateDir(rot, local);
}

// Slot 1.
// PON_TEST: conv=thiscall args=0x40000100 ret=void use=motion use=step use=steppers use=rotation
PON_FUNC(0x001B5440) void hkBoxMotion::integrate(const hkStepInfo& info) {
    hkQuadReal v = m_linearVelocity.m_quad;
    m_savedLinearVelocity.m_quad = v;
    m_savedAngularVelocity = m_angularVelocity;
    hkStepPositions(this, info, v, true);
}

// Slot 2 (the angular impulse runs for real: the original keeps ECX and the
// x87 step across that call).
// PON_TEST: conv=thiscall args=0x40000100,ptr ret=void use=motion use=step use=rotation execute=0x001B5370
// PON_TEST: poke=0x4F0001E0:{0x40000000|0x3EAAAAAB} poke=0x4F0001E4:{0x3F800000|0x3E800000} poke=0x4F0001E8:{0x3E800000|0x41200000}
// PON_TEST: poke=0x4F00020C:{0|0x3F800000|0x7FC00000|0x80000000}
PON_FUNC(0x001B55A0) void hkBoxMotion::integrateVelocity(const hkStepInfo& info, const hkVector4& gravity) {
    hkBoxIntegrateVelocity(this, info, gravity);
}

// Slot 3: slot 2, then a block with the diagonal inverse inertia, R^T as its
// matrix and the angular velocity in the body's frame.
// PON_TEST: conv=thiscall args=0x40000100,ptr,ptr ret=ptr use=motion use=step use=rotation
// PON_TEST: execute=0x001B5370 execute=0x001B6CC0
// PON_TEST: poke=0x4F0001E0:{0x40000000|0x3EAAAAAB} poke=0x4F0001E4:{0x3F800000|0x3E800000} poke=0x4F0001E8:{0x3E800000|0x41200000}
// PON_TEST: poke=0x4F00020C:{0|0x3F800000|0x7FC00000}
PON_FUNC(0x001B56E0) hkSolverBody* hkBoxMotion::exportToSolver(const hkStepInfo& info, const hkVector4& gravity,
                                                              hkSolverBody* body) {
    hkBoxIntegrateVelocity(this, info, gravity);
    body->m_matrix.setTranspose(hkMotionRotation(this));
    body->m_type = 2;
    body->m_invInertiaAndMass = m_inertiaInvLocal;
    body->m_linearVelocity = m_linearVelocity;
    body->m_centerOfMass = m_centerOfMassWorld;
    body->m_angularVelocity.m_quad = hkRotateDir(body->m_matrix, m_angularVelocity.m_quad);
    body->m_noMatrix = 0;
    return body + 1;
}

// Slot 4: as the sphere's, with the angular velocities rotated into the world.
// PON_TEST: conv=thiscall args=0x40000100,{0x3F800000|0x3F000000|0x40000000},ptr ret=ptr use=motion use=step
// PON_TEST: use=steppers use=rotation
PON_FUNC(0x001B58A0) hkSolverBody* hkBoxMotion::importFromSolver(const hkStepInfo& info, f32 scale,
                                                                hkSolverBody* body) {
    m_linearVelocity.m_quad = hkQuadSplat(scale) * body->m_centerOfMass.m_quad;
    hkQuadReal v = m_linearVelocity.m_quad;
    m_angularVelocity.m_quad =
        hkQuadSplat(scale) * hkRotateDir(hkMotionRotation(this), body->m_matrix.m_col[0].m_quad);
    m_savedLinearVelocity.m_quad = v;
    m_savedAngularVelocity = m_angularVelocity;
    hkStepPositions(this, info, v, true);
    m_linearVelocity = body->m_linearVelocity;
    m_angularVelocity.m_quad = hkRotateDir(hkMotionRotation(this), body->m_angularVelocity.m_quad);
    m_linearVelocity.m_quad = hkMaskXyz(m_linearVelocity.m_quad);
    m_angularVelocity.m_quad = hkMaskXyz(m_angularVelocity.m_quad);
    return body + 1;
}

// Slot 29.
// PON_TEST: conv=thiscall args={0x3F800000|0x3F000000|0|0x3F400000|0x3E4CCCCD},{0x3C888889|0x3F000000|0x3F800000|0x3DCCCCCD} ret=void seeds=96
// PON_TEST: use=motion use=steppers use=rotation
// PON_TEST: poke=0x4F0001C0:{0x3F800000|0xC0000000} poke=0x4F0001C4:{0x3E800000|0} poke=0x4F0001C8:{0xBF000000|0x40400000}
// PON_TEST: poke=0x4F0001D0:{0x3F000000|0|0x40000000} poke=0x4F0001D4:{0xBE800000|0} poke=0x4F0001D8:{0x3E000000|0x3F800000}
PON_FUNC(0x001B5AE0) void hkBoxMotion::restep(f32 a, f32 b) {
    hkRestep(this, a, b, m_savedLinearVelocity, m_savedAngularVelocity);
}
