// hkBallAndSocketConstraint.cpp - Havok dynamics library: the ball and socket
// constraint (0x001AF810-0x001AFA7F).
//
// One object: .rdata 0x002B2CDC-0x002B2D6B (the construction info's member
// table, the cinfo function table 0x002B2CFC, "hkBallAndSocketConstraint", the
// vftables 0x002B2D30 (+8) / 0x002B2D40). The code starts with the class
// functions and the construction info's constructor (out of line; the
// initCinfo function inlines it), then the class's methods. Slots 6-8 are
// folded copies elsewhere (0x0019A0B0 "return 3", 0x00198BF0 "true",
// 0x001B60E0 "return 0"); slot 0 is the ragdoll's folded deleting destructor
// 0x001AD980, whose hkEntityListener thunk (shared by the three constraint
// classes) ends this object. hkEntity's class functions follow (0x001AFA80).
//
// The game declares the classes too (SX2CharacterRigidBody.cpp: its
// SX2BlendAnimationJoint derives from the constraint); the declarations here
// match them. The joint: the bodies' pivots coincide (three linear rows).
#include "havok/hkdynamics/constraint/hkConstraints.h"

struct hkBallAndSocketConstraintCinfo {
    hkBallAndSocketConstraintCinfo();   // 0x001AF840
    hkRigidBody* m_bodyA;               // 0x00
    hkRigidBody* m_bodyB;               // 0x04
    void* m_userData;                   // 0x08
    u32 m_0C;
    hkVector4 m_pivotA;                 // 0x10 (reflection "pivotInA")
    hkVector4 m_pivotB;                 // 0x20 ("pivotInB")
};
PON_SIZE(hkBallAndSocketConstraintCinfo, 0x30);

class hkBallAndSocketConstraint : public hkRigidConstraint {
public:
    hkBallAndSocketConstraint(const hkBallAndSocketConstraintCinfo& cinfo);   // 0x001AF9F0
    const hkClass* getClassType() override;                          // 0x001AF830
    const hkConstraintSolverResult* getSolverResults() override;     // 0x001AF930
    void vf09(void* in, void* out) override;                         // 0x001AF9A0
    void getConstraintInfo(hkConstraintInfo& info) override;         // 0x001AF970
    u8 m_0C[0x60 - 0x0C];
};
PON_SIZE(hkBallAndSocketConstraint, 0x60);
static inline hkBallAndSocketConstraintFields& hkBallSocketFieldsOf(hkBallAndSocketConstraint* c) {
    return *(hkBallAndSocketConstraintFields*)c;
}
static inline const hkBallAndSocketConstraintFields& hkBallSocketFieldsOf(const hkBallAndSocketConstraint* c) {
    return *(const hkBallAndSocketConstraintFields*)c;
}

void* __thiscall hkRigidConstraintCinfo_ctor_001B32F0(void* info);
PON_REF(0x001B32F0, &hkRigidConstraintCinfo_ctor_001B32F0);
extern hkClass g_hkBallAndSocketConstraintClass_0037B5A4;
PON_REF(0x0037B5A4, &g_hkBallAndSocketConstraintClass_0037B5A4);
// The folded deleting destructor of the constraint classes (hkRagdollConstraint.cpp).
void* __thiscall hkRagdollConstraint_deletingDtor_001AD980(hkRagdollConstraint* self, unsigned int flags);
PON_REF(0x001AD980, &hkRagdollConstraint_deletingDtor_001AD980);

void __thiscall hkBallAndSocketConstraint_getCinfo_001AF940(const hkBallAndSocketConstraint* self,
                                                             hkBallAndSocketConstraintCinfo* info);
void __thiscall hkBallAndSocketConstraint_updateFromCinfo_001AFA50(hkBallAndSocketConstraint* self,
                                                                    const hkBallAndSocketConstraintCinfo* info);

// ---- the class functions (hkClass function table 0x002B2CFC) ----------------------------------
// getCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001AF810) void hkBallAndSocketConstraint_getCinfoFunc(const void* object, void* info) {
    hkBallAndSocketConstraint_getCinfo_001AF940((const hkBallAndSocketConstraint*)object,
                                               (hkBallAndSocketConstraintCinfo*)info);
}

// updateFromCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001AF820) void hkBallAndSocketConstraint_updateFromCinfoFunc(void* object, const void* info) {
    hkBallAndSocketConstraint_updateFromCinfo_001AFA50((hkBallAndSocketConstraint*)object,
                                                      (const hkBallAndSocketConstraintCinfo*)info);
}

// Slot 3: the class description (hkClass "hkBallAndSocketConstraint", 0x0037B5A4).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AF830) const hkClass* hkBallAndSocketConstraint::getClassType() {
    return &g_hkBallAndSocketConstraintClass_0037B5A4;
}

// The defaults: no bodies, the pivots at the origins (out-of-line copy of the
// inline constructor; SX2CharacterRigidBody.cpp calls it).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AF840) hkBallAndSocketConstraintCinfo::hkBallAndSocketConstraintCinfo() {
    hkRigidConstraintCinfo_ctor_001B32F0(this);
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    m_pivotA.m_quad = zero;
    m_pivotB.m_quad = zero;
}

// createFunc: a new constraint (memory class 0x27, 0x60 bytes).
// PON_TEST: args=ptr ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
PON_FUNC(0x001AF860) void* hkBallAndSocketConstraint_createFunc(const void* info) {
    return new hkBallAndSocketConstraint(*(const hkBallAndSocketConstraintCinfo*)info);
}

// initCinfoFunc: constructs the info in place (MSVC tests the pointer and
// inlines the constructor here).
// PON_TEST: args={0|ptr} ret=void
PON_FUNC(0x001AF8C0) void hkBallAndSocketConstraint_initCinfoFunc(void* info) {
    if (info != NULL) {
        hkBallAndSocketConstraintCinfo* c = (hkBallAndSocketConstraintCinfo*)info;
        hkRigidConstraintCinfo_ctor_001B32F0(c);
        hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
        c->m_pivotA.m_quad = zero;
        c->m_pivotB.m_quad = zero;
    }
}

// ---- the constraint -----------------------------------------------------------------------------
// Slot 5: the three solver results.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AF930) const hkConstraintSolverResult* hkBallAndSocketConstraint::getSolverResults() {
    return hkBallSocketFieldsOf(this).m_solverResults;
}

// The construction info of the constraint.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AF940) void __thiscall hkBallAndSocketConstraint_getCinfo_001AF940(const hkBallAndSocketConstraint* self,
                                                                                hkBallAndSocketConstraintCinfo* info) {
    self->hkConstraint::getCinfo(*(hkConstraintCinfo*)info);
    const hkBallAndSocketConstraintFields& f = hkBallSocketFieldsOf(self);
    info->m_pivotA.m_quad = f.m_pivotInA.m_quad;
    info->m_pivotB.m_quad = f.m_pivotInB.m_quad;
}

// Slot 10: three linear rows (hkConstraintInfo: hkConstraints.h).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AF970) void hkBallAndSocketConstraint::getConstraintInfo(hkConstraintInfo& info) {
    info.m_data[0] = 0;
    info.m_data[2] = 0x24;
    info.m_data[1] = 0x90;
    info.m_data[3] = 3;
}

// Slot 9: the schema header and the three ball and socket rows from the
// bodies' motion transforms and the pivots.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x4F00010C:0x40500100 poke=0x4F000110:0x40600100
// PON_TEST: poke=0x4050013C:0x40700100 poke=0x4060013C:0x40800100
PON_FUNC(0x001AF9A0) void hkBallAndSocketConstraint::vf09(void* in, void* out) {
    hkBallAndSocketConstraintFields& f = hkBallSocketFieldsOf(this);
    hkJacobianSchema_writeHeader_0020EE40(in, out, f.m_solverResults, 8);
    hkJacobianBuilder_ballSocket_0020F2C0(&hkBodyTransform(f.m_entityA), &hkBodyTransform(f.m_entityB), &f.m_pivotInA,
                                          &f.m_pivotInB, in, out);
}

// The constructor: the base (bodies, user data), no solver results, the pivots.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001AF9F0) hkBallAndSocketConstraint::hkBallAndSocketConstraint(const hkBallAndSocketConstraintCinfo& cinfo)
    : hkRigidConstraint(*(const hkConstraintCinfo*)&cinfo) {
    hkBallAndSocketConstraintFields& f = hkBallSocketFieldsOf(this);
    for (int i = 0; i < 3; i++) {
        f.m_solverResults[i].m_impulse = 0.0f;
        f.m_solverResults[i].m_04 = 0;
    }
    f.m_pivotInA.m_quad = cinfo.m_pivotA.m_quad;
    f.m_pivotInB.m_quad = cinfo.m_pivotB.m_quad;
}

// Slot 0 of the ragdoll's, limited hinge's and ball and socket's
// hkEntityListener vftables (+8): this - 8, then the folded deleting destructor.
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x001AFA40) void* __thiscall hkConstraint_listenerDeletingDtor_001AFA40(hkEntityListener* listener,
                                                                                unsigned int flags) {
    return hkRagdollConstraint_deletingDtor_001AD980((hkRagdollConstraint*)((u8*)listener - 8), flags);
}

// The construction info into the constraint.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AFA50) void __thiscall hkBallAndSocketConstraint_updateFromCinfo_001AFA50(
    hkBallAndSocketConstraint* self, const hkBallAndSocketConstraintCinfo* info) {
    self->hkConstraint::updateFromCinfo(*(const hkConstraintCinfo*)info);
    hkBallAndSocketConstraintFields& f = hkBallSocketFieldsOf(self);
    f.m_pivotInA.m_quad = info->m_pivotA.m_quad;
    f.m_pivotInB.m_quad = info->m_pivotB.m_quad;
}
