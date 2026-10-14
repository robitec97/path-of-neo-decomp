// SX2LevitateLaunchAction.h - the action that pulls a levitated body (RTTI
// SX2LevitateLaunchAction, vftables 0x0029F31C / +8 0x0029F308); see
// SX2LevitateLaunchAction.cpp.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"

class SX2LevitateSystemController;

// Havok's zero vector (library global).
extern hkVector4 g_hkZero_0037B7C0;
PON_REF(0x0037B7C0, &g_hkZero_0037B7C0);

// hkRigidBody method (library): switches the body's motion (1 while levitated,
// 2 afterwards; meaning hypothesis).
void __thiscall hkRigidBody_SetMotionMode_001AEAA0(hkEntity* body, s32 mode);
PON_REF(0x001AEAA0, &hkRigidBody_SetMotionMode_001AEAA0);

// The motion's +0x70: the body's position (centre of mass, hypothesis).
struct hkMotionPositionView {
    u8 m_00[0x70];
    hkVector4 m_position;   // 0x70
};
// The step information: +0 is the step time.
struct hkStepInfoTimeView {
    f32 m_deltaTime;
};

class SX2LevitateLaunchAction : public hkUnaryAction {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_ACTION)
    SX2LevitateLaunchAction(hkRigidBody* body, SX2LevitateSystemController* controller, const hkVector4* target,
                            f32 strength, s32 mode);   // 0x00101467
    ~SX2LevitateLaunchAction();                        // 0x001014DB
    void applyAction(const void* stepInfo) override;   // 0x0010151F
    void listener_vf02(hkEntity* entity) override;     // 0x00101785

    hkVector4 m_target;          // 0x20
    f32 m_strength;              // 0x30
    s32 m_mode;                  // 0x34: 0 spring, 1 attraction
    hkVector4 m_dampAxis;        // 0x40: zero; damping along it while m_damp
    u8 m_damp;                   // 0x50
    SX2LevitateSystemController* m_controller;   // 0x54
};
PON_OFFSET(SX2LevitateLaunchAction, m_target, 0x20);
PON_OFFSET(SX2LevitateLaunchAction, m_controller, 0x54);

