// SX2Constraints.h - breakable Havok constraints (RTTI SX2BreakableBallSocket,
// vftables 0x0029F1D0 / +8 0x0029F1BC, and SX2BreakableHinge, 0x0029F214 /
// +8 0x0029F200) and the Havok constraint classes they derive from.
//
// Havok's constraint classes are library code: only what this file needs is
// declared; slot names are hypotheses from their use here.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"

// One solver result of a constraint (8 bytes): the impulse first.
struct hkConstraintSolverResult {
    f32 m_impulse;
    u32 m_04;
};

// hkConstraint: hkSerializable, hkEntityListener at +8; memory class 0x27.
class hkConstraint : public hkSerializable, public hkEntityListener {
public:
    HK_DECLARE_ALLOCATOR(0x27)
    ~hkConstraint();                                              // 0x001AD3B0 (library)
    virtual const hkConstraintSolverResult* getSolverResults();   // slot 5 (+0x14)
    virtual s32 getNumSolverResults();                            // slot 6 (+0x18)
    virtual void vf07();
    virtual s32 getType();                                        // slot 8 (+0x20)
    virtual void vf09(void* a, void* b);                          // slot 9 (+0x24): after a solver step (hypothesis)
    virtual void getConstraintInfo(struct hkConstraintInfo& info);   // slot 10 (+0x28): what its island needs to know (hypothesis)
};

class hkRigidConstraint : public hkConstraint {};

class hkRagdollConstraint : public hkRigidConstraint {
public:
    hkRagdollConstraint(const void* cinfo);   // 0x001AD8F0 (library)
    void vf09(void* a, void* b) override;     // 0x001ADBB0 (library)
    u8 m_0C[0xE0 - 0x0C];
};
PON_SIZE(hkRagdollConstraint, 0xE0);

class hkLimitedHingeConstraint : public hkRigidConstraint {
public:
    hkLimitedHingeConstraint(const void* cinfo);   // 0x001AE130 (library)
    void vf09(void* a, void* b) override;          // 0x001AE3F0 (library)
    u8 m_0C[0xE0 - 0x0C];
};
PON_SIZE(hkLimitedHingeConstraint, 0xE0);

// SX2Physics::RemoveConstraint (0x00104370, SX2Physics.cpp): queues a broken
// constraint for removal (descriptive name).
void __thiscall SX2Physics_RemoveConstraint_00104370(SX2Physics* physics, hkConstraint* constraint);
PON_REF(0x00104370, &SX2Physics_RemoveConstraint_00104370);

// The game's breakable constraints (0x100 bytes each, created by
// 0x0010989A): after each solver step, an impulse of at least m_breakImpulse
// breaks the joint; while m_breaksLeft >= 0 a break only weakens the joint
// (impulse * 0.9, one break less), then the joint is removed.
class SX2BreakableBallSocket : public hkRagdollConstraint {
public:
    SX2BreakableBallSocket(const void* cinfo, SX2Physics* physics);   // 0x00100CF7
    ~SX2BreakableBallSocket();                                       // 0x00100BA9
    void vf09(void* a, void* b) override;                            // 0x00100BBB

    SX2Physics* m_physics;   // 0xE0
    s32 m_E4;                // 0xE4: 1
    s32 m_breaksLeft;        // 0xE8
    u32 m_EC;
    f32 m_breakImpulse;      // 0xF0
    u8 m_F4[0x100 - 0xF4];
};
PON_OFFSET(SX2BreakableBallSocket, m_breakImpulse, 0xF0);
PON_SIZE(SX2BreakableBallSocket, 0x100);

class SX2BreakableHinge : public hkLimitedHingeConstraint {
public:
    SX2BreakableHinge(const void* cinfo, SX2Physics* physics);   // 0x00100D52
    ~SX2BreakableHinge();                                       // 0x00100C48
    void vf09(void* a, void* b) override;                       // 0x00100C5A

    SX2Physics* m_physics;   // 0xE0
    s32 m_E4;                // 0xE4: 1
    s32 m_breaksLeft;        // 0xE8
    u32 m_EC;
    f32 m_breakImpulse;      // 0xF0
    u8 m_F4[0x100 - 0xF4];
};
PON_OFFSET(SX2BreakableHinge, m_breakImpulse, 0xF0);
PON_SIZE(SX2BreakableHinge, 0x100);
