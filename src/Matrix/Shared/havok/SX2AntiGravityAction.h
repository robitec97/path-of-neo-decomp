// SX2AntiGravityAction.h - the action that cancels gravity on a rigid body (RTTI
// SX2AntiGravityAction: hkUnaryAction; vftables 0x0029EAA8, at +8 0x0029EA94).
//
// A body inside one or more anti-gravity regions (SX2AntiGravityRegion.cpp)
// carries the property 0xE280: the number of regions it is in. The first region
// creates the action, the others only count; leaving decrements the count and
// the last one removes the action. Names other than the class are descriptive.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"

// The property key (also the action's m_userData, by which it is found again).
enum { SX2_ANTIGRAVITY_PROPERTY = 0xE280 };

class SX2AntiGravityAction : public hkUnaryAction {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_ACTION)

    SX2AntiGravityAction(hkRigidBody* body);           // 0x000FA4F8
    ~SX2AntiGravityAction();                           // 0x000FA565
    void applyAction(const void* stepInfo) override;   // 0x000FA3AD

    // A body enters / leaves an anti-gravity region (cdecl).
    static SX2AntiGravityAction* AddToBody(hkRigidBody* body);   // 0x000FA5CA
    static void RemoveFromBody(hkRigidBody* body);               // 0x000FA47B
};
PON_SIZE(SX2AntiGravityAction, 0x1C);
