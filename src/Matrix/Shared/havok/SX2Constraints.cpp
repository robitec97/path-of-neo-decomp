// SX2Constraints.cpp - breakable ball-and-socket and hinge joints
// (0x00100BA4-0x00100DAC).
//
// No __FILE__ string: the file name is a hypothesis (alphabetical between
// SX2CollisionMesh and SX2ContactEventHandler). Bounds: .rdata 0x0029F1AC (the
// per-file FLT_EPSILON / FLT_MAX / pi copies) - 0x0029F23F with the two
// classes' vftables; SX2CollisionMesh.cpp ends at 0x00100BA3 and the contact
// event handler file (.rdata 0x0029F240) starts at 0x00100DAD. The code
// starts with an out-of-line copy of ~hkRagdollConstraint. See SX2Constraints.h.
#include "Matrix/Shared/havok/SX2Constraints.h"

extern "C" double fabs(double x);

// ---- test fixtures --------------------------------------------------------------
// "joint": three solver results at 0x4E100000 (impulses), returned by
// slot 5 (stubbed real function), the count by slot 6.
// PON_FIXTURE joint: conv=thiscall args=ptr,ptr ret=void seeds=300
// PON_FIXTURE joint: poke=0x4F000100:0x4E000000 poke=0x4E000014:0x001B60E0 poke=0x4E000018:0x000FA179
// PON_FIXTURE joint: stub=0x001B60E0:0x4E100000 stub=0x000FA179:{0|1|3|-1}
// PON_FIXTURE joint: argmask=0x001B60E0:0:0 argmask=0x000FA179:0:0
// PON_FIXTURE joint: stub=0x001F9F1B:f{0|0.5|2|100|-1|nan|1.5|3} poke=0x4E100000:{0x3F000000|0x40000000|0xC2C80000}
// PON_FIXTURE joint: poke=0x4E100008:{0x3F800000|0xBF800000} poke=0x4E100010:{0x41200000|0}
// PON_FIXTURE joint: poke=0x4F0001F0:{0x3FC00000|0x40000000|0x7FC00000|0x3F800000} poke=0x4F0001E8:{0|1|2|-1|-2}
// PON_FIXTURE joint: poke=0x4F0001E0:0x40500100

// ~hkRagdollConstraint, out of line (inline in the joints' destructors): only
// the base destructor (0x001AD3B0); the library's deleting destructor
// 0x001AD980 calls this copy. Written out: clang replaces an empty inline
// destructor by its base's and emits no copy.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00100BA4) void __thiscall hkRagdollConstraint_Destructor(hkRagdollConstraint* self) {
    self->hkConstraint::~hkConstraint();
}

// The empty statement keeps clang's vftable stores (MSVC restores both).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00100BA9) SX2BreakableBallSocket::~SX2BreakableBallSocket() {
    ;
}

// After the library's own step: the first result whose |impulse| reaches the
// threshold breaks the joint (weakens it while breaks are left, else asks
// the physics manager to remove it).
// PON_TEST: use=joint
PON_FUNC(0x00100BBB) void SX2BreakableBallSocket::vf09(void* a, void* b) {
    hkRagdollConstraint::vf09(a, b);
    const hkConstraintSolverResult* results = getSolverResults();
    s32 count = getNumSolverResults();
    for (s32 i = 0; i < count; i++) {
        if (fabs(results[i].m_impulse) >= m_breakImpulse) {
            if (m_breaksLeft < 0) {
                SX2Physics_RemoveConstraint_00104370(m_physics, this);
            } else {
                m_breakImpulse = m_breakImpulse * 0.9f;
                m_breaksLeft--;
            }
            return;
        }
    }
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00100C48) SX2BreakableHinge::~SX2BreakableHinge() {
    ;
}

// As the ball-and-socket joint's.
// PON_TEST: use=joint
PON_FUNC(0x00100C5A) void SX2BreakableHinge::vf09(void* a, void* b) {
    hkLimitedHingeConstraint::vf09(a, b);
    const hkConstraintSolverResult* results = getSolverResults();
    s32 count = getNumSolverResults();
    for (s32 i = 0; i < count; i++) {
        if (fabs(results[i].m_impulse) >= m_breakImpulse) {
            if (m_breaksLeft < 0) {
                SX2Physics_RemoveConstraint_00104370(m_physics, this);
            } else {
                m_breakImpulse = m_breakImpulse * 0.9f;
                m_breaksLeft--;
            }
            return;
        }
    }
}

// Slot 0 of the hkEntityListener vftables (+8): this adjustment, then the
// deleting destructor (written out: clang's thunk inlines a vector deleting
// destructor).
void* __thiscall SX2BreakableHinge_DeletingDtor_00100D85(SX2BreakableHinge* self, u32 flags);
PON_REF(0x00100D85, &SX2BreakableHinge_DeletingDtor_00100D85);
void* __thiscall SX2BreakableBallSocket_DeletingDtor_00100D2A(SX2BreakableBallSocket* self, u32 flags);
PON_REF(0x00100D2A, &SX2BreakableBallSocket_DeletingDtor_00100D2A);
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x00100CE7) void* __thiscall SX2BreakableHinge_ListenerDeletingDtor(hkEntityListener* listener, u32 flags) {
    return SX2BreakableHinge_DeletingDtor_00100D85((SX2BreakableHinge*)((u8*)listener - 8), flags);
}
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x00100CEF) void* __thiscall SX2BreakableBallSocket_ListenerDeletingDtor(hkEntityListener* listener,
                                                                                 u32 flags) {
    return SX2BreakableBallSocket_DeletingDtor_00100D2A((SX2BreakableBallSocket*)((u8*)listener - 8), flags);
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x00100CF7) SX2BreakableBallSocket::SX2BreakableBallSocket(const void* cinfo, SX2Physics* physics)
    : hkRagdollConstraint(cinfo), m_physics(physics), m_E4(1) {}
// 0x00100D2A / 0x00100D85 are the deleting destructors (memory class 0x27,
// generated_functions.d).

// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x00100D52) SX2BreakableHinge::SX2BreakableHinge(const void* cinfo, SX2Physics* physics)
    : hkLimitedHingeConstraint(cinfo), m_physics(physics), m_E4(1) {}
