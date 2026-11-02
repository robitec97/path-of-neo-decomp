// hkKeyFrameUtility.cpp - Havok library (hkutilities): the hard keyframe
// (0x001BD840): the velocities that move a rigid body to a position and
// orientation in one step. No __FILE__ string; the class and method names are
// descriptive (Havok's keyframe utility; hypothesis). The game calls it as
// hkKeyFrameUtility_applyHardKeyFrame_001BD840 (SX2KeyframeBodyAction.cpp).
//
// Float code: SSE for the vectors; the rotation angle is x87 (the inline
// hkMath::acos with the CRT's _CIacos, argument and result on the x87 stack).
#include "havok/hkdynamics/hkdynamics.h"

// Havok's inline quaternion code, out of line in the game
// (SX2CharacterRigidBody.cpp): q0 * q1^-1; normalize; the rotation axis.
void __thiscall hkQuaternion_setMulInverse_0010A9A1(hkQuaternion* q, const hkQuaternion* q0, const hkQuaternion* q1);
PON_REF(0x0010A9A1, &hkQuaternion_setMulInverse_0010A9A1);
void __thiscall hkQuaternion_normalize_0010A923(hkQuaternion* q);
PON_REF(0x0010A923, &hkQuaternion_normalize_0010A923);
void __thiscall hkQuaternion_getAxis_0010AAA7(const hkQuaternion* q, hkVector4* axis);
PON_REF(0x0010AAA7, &hkQuaternion_getAxis_0010AAA7);

// The motion state fields read here (docs/findings/hkMotions.md: +0x20 centre
// of mass in body space, +0x30 rotation, +0x70 centre of mass in world space).
struct hkMotionStateView {
    u8 m_00[0x20];
    hkVector4 m_centerOfMassLocal;   // 0x20
    hkQuaternion m_rotation;         // 0x30
    u8 m_40[0x70 - 0x40];
    hkVector4 m_centerOfMassWorld;   // 0x70
};
PON_OFFSET(hkMotionStateView, m_centerOfMassWorld, 0x70);

#ifdef PON_PORT
extern "C" double acos(double x);
#endif
// The CRT's acos with its argument and result on the x87 stack (_CIacos,
// 0x001F9E50: stores ST0 as a double, then LIBCMT's acos core). The port
// computes it with libm's acos (port/libc).
static inline x87 hkCIacos(x87 x) {
#ifdef PON_PORT
    return acos((double)x);
#else
    __asm__("call __CIacos" : "+t"(x) : : "eax", "ecx", "edx", "cc");
    return x;
#endif
}

struct hkKeyFrameUtility {
    static void applyHardKeyFrame(const hkVector4& nextPosition, const hkQuaternion& nextOrientation,
                                  f32 invDeltaTime, hkRigidBody* body);   // 0x001BD840
};

// The body's activation as hkRigidBody::activateIfInIsland (inlined here).
static inline void hkActivateIfInIsland(hkRigidBody* body) {
    hkBool active;
    if (body->isActive_001A61F0(&active)->m_bool == 0 && body->m_island != NULL)
        body->activate_001A6210();
}

// Linear velocity = (position + R(next) * centre of mass local - centre of mass
// world) / dt; angular velocity = axis * angle / dt of next * current^-1 (none
// below an angle of 0.001). The inline hkMath::acos's pi branch is dead: its
// argument is |w|, and it is taken only for |w| >= 1 (0 for w > 0).
// PON_TEST: args=ptr,ptr,float,ptr ret=void seeds=128
// PON_TEST: execute=0x00103875,0x0010A9A1,0x0010A923,0x0010AAA7,0x001A61F0,0x001F9E50
// PON_TEST: dead=0x001BD90C-0x001BD913
// PON_TEST: poke=0x4030013C:0x40400100 poke=0x40400100:0x002B32A8 poke=0x40300144:{0|0x40500100|0x40500100}
// PON_TEST: poke=0x40500129:{0|1|0|1}
// PON_TEST: poke=0x40000100:{0x3F800000|0xC0000000|0x42C80000} poke=0x40000104:{0x40000000|0x3E800000}
// PON_TEST: poke=0x40000108:{0xBF800000|0x41200000} poke=0x4000010C:{0|0x3F800000}
// PON_TEST: poke=0x40100100:{0|0|0|0x3F3504F3|0x3A000000} poke=0x40100104:{0|0|0x3F000000}
// PON_TEST: poke=0x40100108:{0|0|0x3F3504F3|0x39D1B717} poke=0x4010010C:{0x3F800000|0x3F800000|0x3F3504F3|0xBF5DB3D7}
// PON_TEST: poke=0x40400120:{0x3F000000|0|0xBE800000} poke=0x40400124:{0|0x3F800000} poke=0x40400128:{0x3E800000|0xC0000000}
// PON_TEST: poke=0x4040012C:{0|0x3F800000}
// PON_TEST: poke=0x40400130:{0|0|0|0x3F000000} poke=0x40400134:{0|0|0|0x3F000000}
// PON_TEST: poke=0x40400138:{0|0|0|0xBE800000} poke=0x4040013C:{0x3F800000|0x3F800000|0x3F800000|0x3F000000}
// PON_TEST: poke=0x40400170:{0x3F800000|0x40400000|0} poke=0x40400174:{0x40000000|0xBF800000}
// PON_TEST: poke=0x40400178:{0|0x41000000|0x3DCCCCCD} poke=0x4040017C:{0x3F800000|0}
// PON_TEST: deref=0x001B38C0:0:16 deref=0x001B38D0:0:16
PON_FUNC(0x001BD840) void hkKeyFrameUtility::applyHardKeyFrame(const hkVector4& nextPosition,
                                                               const hkQuaternion& nextOrientation,
                                                               f32 invDeltaTime, hkRigidBody* body) {
    hkMotionStateView* motion = (hkMotionStateView*)body->m_motion;
    hkVector4Rotate com;
    com.setRotatedDir(nextOrientation.m_vec, motion->m_centerOfMassLocal);
    hkVector4 linearVelocity;
    linearVelocity.m_quad =
        hkQuadSplat(invDeltaTime) * ((com.m_quad + nextPosition.m_quad) - motion->m_centerOfMassWorld.m_quad);
    hkActivateIfInIsland(body);
    body->m_motion->setLinearVelocity(linearVelocity);

    hkQuaternion q;
    hkQuaternion_setMulInverse_0010A9A1(&q, &nextOrientation, &((hkMotionStateView*)body->m_motion)->m_rotation);
    hkQuaternion_normalize_0010A923(&q);
    // q.getAngle() with the inline hkMath::acos.
    f32 w = __builtin_fabsf(q.m_vec.m_quad[3]);
    x87 angle;
    if (!(__builtin_fabsf(w) >= 1.0f))
        angle = hkCIacos(w);
    else
        angle = w > 0.0f ? 0.0f : 3.14159274f;
    x87 angle2 = angle + angle;
    f32 a = (f32)angle2;
    hkVector4 angularVelocity;
    if (angle2 < (x87)0.001f) {
        angularVelocity.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    } else {
        hkQuaternion_getAxis_0010AAA7(&q, &angularVelocity);
        f32 s = (f32)((x87)a * invDeltaTime);
        angularVelocity.m_quad = hkQuadSplat(s) * angularVelocity.m_quad;
    }
    hkActivateIfInIsland(body);
    body->m_motion->setAngularVelocity(angularVelocity);
}
