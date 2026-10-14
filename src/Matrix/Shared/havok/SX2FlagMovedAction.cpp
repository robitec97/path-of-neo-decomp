// SX2FlagMovedAction.cpp - flags a body once it has moved or turned far enough
// from where the action started (0x00101236-0x0010132E).
//
// No __FILE__ string: the file name follows the class (hypothesis). Bounds:
// .rdata 0x0029F288 (the per-file FLT_EPSILON / FLT_MAX / pi copies, then the
// class's vftables 0x0029F2AC / +8 0x0029F298) up to the next file's pi
// 0x0029F2C8 (SX2KeyframeBodyAction.cpp, code from 0x0010132F); the contact
// event handler file ends at 0x00101235. The deleting destructor and its +8
// thunk are SX2BuoyancyAction's (0x000FBDE9 / 0x000FBDE1, folded); the
// destructor is ~hkUnaryAction.
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"

extern "C" double cos(double x);

// The motion state fields the action compares (hkMotion; hypotheses):
// +0x30 the orientation quaternion, +0xB0 the position.
struct hkMotionStateView {
    u8 m_00[0x30];
    hkVector4 m_rotation;   // 0x30
    u8 m_40[0xB0 - 0x40];
    hkVector4 m_position;   // 0xB0
};
// The flag the action sets in the body (SX2ObjHeaderBody +0xD4, hypothesis).
struct SX2MovedBodyView {
    u8 m_00[0xD4];
    u8 m_moved;   // 0xD4
};

// SX2Physics method (0x0010439E, SX2Physics.cpp) called with the action when
// it fires (descriptive name; it removes the action, hypothesis).
void __thiscall SX2Physics_ActionFired_0010439E(SX2Physics* physics, hkAction* action);
PON_REF(0x0010439E, &SX2Physics_ActionFired_0010439E);

class SX2FlagMovedAction : public hkUnaryAction {
public:
    SX2FlagMovedAction(SX2Physics* physics, hkRigidBody* body, f32 distance, f32 angle);   // 0x00101236
    void applyAction(const void* stepInfo) override;                                    // 0x0010129A

    hkVector4 m_position;    // 0x20: the body's position at the start
    hkVector4 m_rotation;    // 0x30: and orientation
    f32 m_distance2;         // 0x40: distance^2 that counts as moved
    f32 m_cosAngle;          // 0x44: cos of the angle that counts as turned
    SX2Physics* m_physics;   // 0x48
};
PON_OFFSET(SX2FlagMovedAction, m_position, 0x20);
PON_OFFSET(SX2FlagMovedAction, m_physics, 0x48);

// PON_TEST: conv=thiscall args=ptr,ptr,float,float ret=ptr poke=0x4010013C:0x40200100
// PON_TEST: stub=0x001F9FF4:f{0.5|1|-1|0.866}
PON_FUNC(0x00101236) SX2FlagMovedAction::SX2FlagMovedAction(SX2Physics* physics, hkRigidBody* body, f32 distance,
                                                           f32 angle)
    : hkUnaryAction(body) {
    m_physics = physics;
    m_position = ((hkMotionStateView*)body->m_motion)->m_position;
    m_rotation = ((hkMotionStateView*)body->m_motion)->m_rotation;
    m_cosAngle = (f32)cos((double)angle);
    m_distance2 = distance * distance;
}

// Fires once the body is more than the distance away or turned by more than
// the angle (quaternion dot below the cosine): flags the body and reports to
// the physics manager.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=200 poke=0x4F000118:0x40100100 poke=0x4010013C:0x40200100
// PON_TEST: poke=0x4F000148:0x40300100
// PON_TEST: poke=0x402001B0:{0x3F800000|0x41200000|0} poke=0x402001B4:{0|0x40000000} poke=0x402001B8:{0x3F000000|0xC0400000}
// PON_TEST: poke=0x4F000120:{0x3F800000|0x40000000} poke=0x4F000124:{0|0x3F800000} poke=0x4F000128:{0x3F000000|0}
// PON_TEST: poke=0x4F000140:{0x40800000|0x3F800000|0x41C80000|0x7FC00000}
// PON_TEST: poke=0x40200130:{0x3F800000|0|0x3F3504F3} poke=0x40200134:{0|0x3F3504F3} poke=0x40200138:{0|0x3E800000}
// PON_TEST: poke=0x4020013C:{0|0x3F800000|0x3F3504F3} poke=0x4F000130:{0x3F800000|0x3F3504F3} poke=0x4F000134:{0|0x3E000000}
// PON_TEST: poke=0x4F000138:{0|0x3F000000} poke=0x4F00013C:{0|0x3F3504F3|0x3F800000}
// PON_TEST: poke=0x4F000144:{0x3F7FBE77|0x3F000000|0x3F800000|0x7FC00000}
PON_FUNC(0x0010129A) void SX2FlagMovedAction::applyAction(const void*) {
    hkEntity* body = m_entity;
    hkMotionStateView* motion = (hkMotionStateView*)body->m_motion;
    hkQuadReal d = motion->m_position.m_quad - m_position.m_quad;
    d = d * d;
    f32 distance2 = d[2] + (d[1] + d[0]);
    bool fired = distance2 > m_distance2;
    if (!fired) {
        hkQuadReal q = motion->m_rotation.m_quad * m_rotation.m_quad;
        f32 dot = (q[2] + q[0]) + (q[3] + q[1]);
        fired = m_cosAngle > dot;
    }
    if (fired) {
        ((SX2MovedBodyView*)body)->m_moved = 1;
        SX2Physics_ActionFired_0010439E(m_physics, this);
    }
}
