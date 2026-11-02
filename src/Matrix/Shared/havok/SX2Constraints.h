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
    // Library (src/havok/hkdynamics/constraint/hkConstraint.cpp; the fields
    // +0x0C-+0x1B are seen through hkConstraintFields there).
    hkConstraint(const struct hkConstraintCinfo& info);          // 0x001AD530
    ~hkConstraint();                                              // 0x001AD3B0 (library)
    void updateFromCinfo(const struct hkConstraintCinfo& info);   // 0x001AD360
    void getCinfo(struct hkConstraintCinfo& info) const;          // 0x001AD370
    void setBodyA(hkRigidBody* body);                             // 0x001AD460
    void setBodyB(hkRigidBody* body);                             // 0x001AD4B0
    void listener_vf02(hkEntity* entity) override;                // 0x001AD390: tells the owner (island)
    virtual const hkConstraintSolverResult* getSolverResults();   // slot 5 (+0x14)
    virtual s32 getNumSolverResults();                            // slot 6 (+0x18)
    virtual hkBool* isValid(hkBool* result);                      // slot 7 (+0x1C): the parameters are consistent (hypothesis)
    virtual s32 getType();                                        // slot 8 (+0x20)
    virtual void vf09(void* a, void* b);                          // slot 9 (+0x24): after a solver step (hypothesis)
    virtual void getConstraintInfo(struct hkConstraintInfo& info);   // slot 10 (+0x28): what its island needs to know (hypothesis)
};

class hkRigidConstraint : public hkConstraint {
public:
    hkRigidConstraint(const struct hkConstraintCinfo& info) : hkConstraint(info) {}
};

class hkRagdollConstraint : public hkRigidConstraint {
public:
    hkRagdollConstraint(const void* cinfo);   // 0x001AD8F0 (library)
    // Library (src/havok/hkdynamics/constraint/hkRagdollConstraint.cpp; the
    // fields are seen through hkRagdollConstraintFields there).
    const hkClass* getClassType() override;                          // 0x001ADEE0
    const hkConstraintSolverResult* getSolverResults() override;     // 0x001AD610
    s32 getNumSolverResults() override;                              // 0x001AD620
    hkBool* isValid(hkBool* result) override;                        // 0x001AD790
    s32 getType() override;                                          // 0x001AD630 (folded "return 7")
    void vf09(void* a, void* b) override;     // 0x001ADBB0 (library)
    void getConstraintInfo(struct hkConstraintInfo& info) override;  // 0x001AD740
    u8 m_0C[0xE0 - 0x0C];
};
PON_SIZE(hkRagdollConstraint, 0xE0);

class hkLimitedHingeConstraint : public hkRigidConstraint {
public:
    hkLimitedHingeConstraint(const void* cinfo);   // 0x001AE130 (library)
    // Library (src/havok/hkdynamics/constraint/hkLimitedHingeConstraint.cpp).
    // Slot 6 is the folded "return 7" 0x001AD630, slot 8 0x001ACCA0 ("return 2").
    const hkClass* getClassType() override;                          // 0x001AE700
    const hkConstraintSolverResult* getSolverResults() override;     // 0x001ADFF0
    hkBool* isValid(hkBool* result) override;                        // 0x001AE1D0
    void vf09(void* a, void* b) override;          // 0x001AE3F0 (library)
    void getConstraintInfo(struct hkConstraintInfo& info) override;  // 0x001AE100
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
