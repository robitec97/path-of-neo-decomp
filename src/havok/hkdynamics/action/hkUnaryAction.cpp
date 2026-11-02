// hkUnaryAction.cpp - Havok dynamics library: the action on one entity
// (0x001AB9D0-0x001ABBBF).
//
// One object: its .rdata holds hkEntityListener's vftable (0x002B1FCC; its
// inline destructor and deleting destructor are emitted here), hkUnaryAction's
// hkEntityListener vftable (0x002B1FDC) and primary vftable (0x002B1FEC), the
// class's member description ("body", 0x002B2008) and its name
// "hkUnaryAction" (0x002B2020). The game's actions (SX2AntiGravityAction,
// SX2BuoyancyAction, ...) derive from it. Declarations: HavokLib.h.
//
// Not reconstructed (reached only from exception-unwind funclets): the
// out-of-line ~hkEntityListener 0x001AB9D0 (funclets 0x0021828A, 0x002182AE)
// and ~hkAction 0x001ABA00 (funclet 0x002180B0, the constructor's unwind).
#include "havok/hkdynamics/hkdynamics.h"

// The class description (hkClass "hkUnaryAction").
extern hkClass g_hkUnaryActionClass_0037B48C;
PON_REF(0x0037B48C, &g_hkUnaryActionClass_0037B48C);

// 0x001AB9E0 is hkEntityListener's scalar deleting destructor (global operator
// delete; config/generated_functions.d).

// The scalar deleting destructor (0x001ABB40, compiler-generated) by address.
void* __thiscall hkUnaryAction_deletingDtor_001ABB40(hkUnaryAction* action, u32 flags);
PON_REF(0x001ABB40, &hkUnaryAction_deletingDtor_001ABB40);

// Slot 0 of the hkEntityListener vftable (0x002B1FDC): this - 8, then the
// deleting destructor. Written out instead of clang's `??_E` thunk, which the
// port does not export.
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x001ABA20) void* __thiscall hkUnaryAction_deletingDtorThunk_001ABA20(hkEntityListener* listener, u32 flags) {
    return hkUnaryAction_deletingDtor_001ABB40((hkUnaryAction*)((u8*)listener - 8), flags);
}

// hkEntityListener slot 2 (the entity is being removed): the action leaves
// its world. `this` is the listener (action + 8).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000104:{0|0x40200100}
PON_FUNC(0x001ABA30) void hkUnaryAction::listener_vf02(hkEntity*) {
    if (m_world != NULL)
        m_world->removeAction_001A6A50(this);
}

// Leaves the entity (its action slot, the reference), then ~hkAction:
// hkEntityListener's vftable, ~hkSerializable.
// The entity 0x40200100 (hkEntity's vftable 0x002B1E30) has 1 or 2 references.
// PON_TEST: conv=thiscall ret=void poke=0x4F000118:{0|0x40200100} poke=0x40200100:0x002B1E30
// PON_TEST: poke=0x40200106:{1|2|0x101}
PON_FUNC(0x001ABA50) hkUnaryAction::~hkUnaryAction() {
    if (m_entity != NULL) {
        m_entity->removeAction(this);
        m_entity->removeReference();
        m_entity = NULL;
    }
}

// A new action (reference count 1, no world, user data 0) on the entity,
// which lists it and gains a reference. The island field (+0x10) is not set.
// PON_TEST: conv=thiscall args={0|0x40200100} ret=ptr poke=0x40200106:{1|5}
PON_FUNC(0x001ABAD0) hkUnaryAction::hkUnaryAction(hkEntity* entity) {
    m_world = NULL;
    m_userData = 0;
    m_entity = entity;
    if (entity != NULL) {
        entity->addAction(this);
        entity->addReference();
    }
}

// 0x001ABB40 is the scalar deleting destructor (memory class 0x24;
// config/generated_functions.d).

// Slot 6: appends the entity (hkArray::pushBack).
// PON_TEST: conv=thiscall args=0x40000100 ret=void poke=0x4F000118:0x40200100
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x40000100:0x40300100 poke=0x40000104:{0|1|3} poke=0x40000108:{1|3|4|0x80000003}
PON_FUNC(0x001ABB70) void hkUnaryAction::getEntities(hkArray<hkEntity*>& entities) {
    hkArray_pushBack(entities, m_entity);
}

// Slot 3: the class description (0x0037B48C).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001ABBB0) const hkClass* hkUnaryAction::getClassType() {
    return &g_hkUnaryActionClass_0037B48C;
}
