// hkConstraint.cpp - Havok dynamics library: the constraint base class
// (0x001AD360-0x001AD60F).
//
// One object: its .rdata is hkConstraint's two vftables (the hkEntityListener
// part 0x002B21E8, the primary 0x002B21F8 with slots 5-10 _purecall) and the
// per-file FLT_EPSILON (0x002B2224, read by the ragdoll constraint's code);
// hkRagdollConstraint's object follows (code 0x001AD610, .rdata 0x002B2228).
// The class is the game's (Matrix/Shared/havok/SX2Constraints.h); its fields
// are hkConstraintFields (hkConstraints.h). A constraint holds a reference on
// both bodies and is in their constraint lists.
#include "havok/hkdynamics/constraint/hkConstraints.h"

// The test object: bodies with real vftables (hkRigidBody 0x002B258C, whose
// slot 0 pops one word), an owner island (0x002B2FDC) and the memory manager.
// PON_FIXTURE bodies: poke=0x4F00010C:{0|0x40100100|0x40100100} poke=0x4F000110:{0|0x40200100|0}
// PON_FIXTURE bodies: poke=0x40100100:0x002B258C poke=0x40200100:0x002B258C
// PON_FIXTURE bodies: poke=0x40100106:{1|2|5} poke=0x40200106:{2|1|1}

// Copies the construction info's user data (the bodies are set with setBodyA / setBodyB).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AD360) void hkConstraint::updateFromCinfo(const hkConstraintCinfo& info) {
    hkConstraintFieldsOf(this).m_userData = info.m_userData;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AD370) void hkConstraint::getCinfo(hkConstraintCinfo& info) const {
    const hkConstraintFields& f = hkConstraintFieldsOf(this);
    info.m_bodyA = f.m_entityA;
    info.m_bodyB = f.m_entityB;
    info.m_userData = f.m_userData;
}

// hkEntityListener slot 2 (`this` is the listener at +8): a body is being
// removed, so the constraint leaves its island (the owner's slot 1).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F00010C:{0|0x40100100} poke=0x40100100:0x002B2FDC
PON_FUNC(0x001AD390) void hkConstraint::listener_vf02(hkEntity* entity) {
    hkSimulationIsland* owner = hkConstraintFieldsOf(this).m_owner;
    if (owner != NULL)
        owner->removeConstraint(this);
}

// One end of the constraint: a new body gets a reference and the constraint;
// the old one loses both (its last reference deletes it). Inline in the
// constructor.
static inline void hkSetConstraintBody(hkConstraint* c, hkRigidBody*& end, hkRigidBody* body) {
    if (body != NULL) {
        body->addReference();
        body->addConstraint(c);
    }
    if (end != NULL) {
        end->removeConstraint(c);
        end->removeReference();
    }
    end = body;
}

// Leaves both bodies (the hkEntityListener and hkSerializable parts are
// destroyed after the body: the listener vftable 0x002B1FCC is stored, then
// ~hkSerializable 0x000FF158 runs).
// PON_TEST: conv=thiscall ret=void use=bodies
PON_FUNC(0x001AD3B0) hkConstraint::~hkConstraint() {
    hkConstraintFields& f = hkConstraintFieldsOf(this);
    if (f.m_entityA != NULL) {
        f.m_entityA->removeConstraint(this);
        f.m_entityA->removeReference();
    }
    if (f.m_entityB != NULL) {
        f.m_entityB->removeConstraint(this);
        f.m_entityB->removeReference();
    }
}

// PON_TEST: conv=thiscall args={0|0x40300100|0x40100100} ret=void use=bodies
// PON_TEST: poke=0x40300100:0x002B258C poke=0x40300106:{1|3}
PON_FUNC(0x001AD460) void hkConstraint::setBodyA(hkRigidBody* body) {
    hkSetConstraintBody(this, hkConstraintFieldsOf(this).m_entityA, body);
}

// PON_TEST: conv=thiscall args={0|0x40300100|0x40200100} ret=void use=bodies
// PON_TEST: poke=0x40300100:0x002B258C poke=0x40300106:{1|3}
PON_FUNC(0x001AD4B0) void hkConstraint::setBodyB(hkRigidBody* body) {
    hkSetConstraintBody(this, hkConstraintFieldsOf(this).m_entityB, body);
}

// No owner yet; the bodies from the info (the stored fields are cleared first
// and tested again by the inline setters), then the user data.
// PON_TEST: conv=thiscall args=ptr ret=ptr
// PON_TEST: poke=0x40000100:{0|0x40100100|0x40100100} poke=0x40000104:{0|0x40200100|0}
// PON_TEST: poke=0x40100100:0x002B258C poke=0x40200100:0x002B258C
// PON_TEST: out=0x001A63C0:*0x4F00010C:{0|0x40300100} out=0x001A63C0:*0x4F000110:{0x40300100|0}
// PON_TEST: poke=0x40300100:0x002B258C poke=0x40300106:{1|2}
PON_FUNC(0x001AD530) hkConstraint::hkConstraint(const hkConstraintCinfo& info) {
    hkConstraintFields& f = hkConstraintFieldsOf(this);
    f.m_owner = NULL;
    f.m_entityA = NULL;
    f.m_entityB = NULL;
    hkSetConstraintBody(this, f.m_entityA, info.m_bodyA);
    hkSetConstraintBody(this, f.m_entityB, info.m_bodyB);
    f.m_userData = info.m_userData;
}
// 0x001AD500 is the deleting destructor (memory class 0x27,
// config/generated_functions.d/hkConstraint.tsv).
void* __thiscall hkConstraint_deletingDtor_001AD500(hkConstraint* self, unsigned int flags);
PON_REF(0x001AD500, &hkConstraint_deletingDtor_001AD500);

// Slot 0 of hkConstraint's hkEntityListener vftable (+8): this - 8, then the
// deleting destructor (written out: the port keeps no symbol for clang's
// adjustor thunk).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x001AD450) void* __thiscall hkConstraint_listenerDeletingDtor_001AD450(hkEntityListener* listener,
                                                                                unsigned int flags) {
    return hkConstraint_deletingDtor_001AD500((hkConstraint*)((u8*)listener - 8), flags);
}
