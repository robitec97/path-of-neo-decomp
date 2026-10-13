// SX2AntiGravityAction.cpp - cancels gravity on rigid bodies in anti-gravity
// regions (0x000FA317-0x000FA697).
//
// No __FILE__ string: the file name follows the class (hypothesis). Its .rdata
// starts at 0x0029EA8C (the per-file copy of pi) with the class's vftables. The
// file begins with out-of-line copies of Havok header methods (hkBool,
// hkMemory, hkSimdReal, hkVector4, hkMotion, hkRigidBody, hkWorldObject): this
// is the first object in link order that needed them (whether the four copies
// no Shiny code calls, 0x000FA317-0x000FA33B, came with this file or with
// SX2ActorBody.cpp before it is a guess). See SX2AntiGravityAction.h.
#define HK_EMIT_ANTIGRAVITY_COPIES   // hkBool, hkMemory, hkSimdReal, hkVector4 (see below)
#include "Matrix/Shared/havok/SX2AntiGravityAction.h"

// ---- test fixtures --------------------------------------------------------------
// "mem": the Havok memory manager is the pool allocator (real vftable).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "props": a properties array of three {key, value} pairs at 0x4E100000.
// PON_FIXTURE props: poke=0x4F000130:0x4E100000 poke=0x4F000134:{0|1|2|3|-1}
// PON_FIXTURE props: poke=0x4E100000:{0xE280|5} poke=0x4E100004:{7|-2}
// PON_FIXTURE props: poke=0x4E100008:{0x55C585|0xE280} poke=0x4E10000C:{1|0}
// PON_FIXTURE props: poke=0x4E100010:{0xE280|0xE281} poke=0x4E100014:{3|0x80000000}

// ---- out-of-line copies of Havok header methods ------------------------------------
// hkBool::operator bool (0x000FA317) and hkMemory::getInstance (0x000FA31F) are
// called only by library code; hkSimdReal(float) (0x000FA325) by
// SX2CharacterRigidBody; 0x000FA33B (`return this`) is the folded copy of every
// empty constructor in the game, taken here as hkVector4's (hypothesis). They
// are HavokLib.h's inline definitions, emitted here (HK_EMIT_ANTIGRAVITY_COPIES)
// and validated through config/generated_functions.d/SX2AntiGravityAction.tsv.

// The mass from the inverse mass; 0 stays 0. The quotient is returned unrounded
// in ST0.
// PON_TEST: conv=thiscall ret=double poke=0x4F00012C:{0|0x3F800000|0x3E800000|0x40400000|0x80000000|0x7FC00000|0x00000001}
PON_FUNC(0x000FA33E) x87 hkMotion::getMass() const {
    f32 invMass = m_inertiaAndMassInv.m_quad[3];
    if (invMass == 0.0f)
        return 0.0f;
    return 1.0L / invMass;
}

// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x000FA368) x87 hkRigidBody::getMass() const {
    return m_motion->getMass();
}

// Activates the body when it is inactive and in a simulation island.
// PON_TEST: conv=thiscall ret=void stub=0x001A61F0:0x4E000100 poke=0x4E000100:{0|1|0x100}
// PON_TEST: poke=0x4F000144:{0|0x40100100}
PON_FUNC(0x000FA370) void hkRigidBody::activateIfInIsland() {
    hkBool active;
    if (!*isActive_001A61F0(&active) && m_island)
        activate_001A6210();
}

// SX2AntiGravityAction's operator delete (memory class 0x24), out of line for
// the unwinding of `new SX2AntiGravityAction` (only exception handlers call it).
// PON_TEST: args=ptr ret=void use=mem poke=0x40000104:{0x1C|0xFFFF}
PON_FUNC(0x000FA393) void SX2AntiGravityAction_OperatorDelete(void* p) {
    g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, HK_MEMCLASS_ACTION);
}

// ---- SX2AntiGravityAction -----------------------------------------------------------
// Pushes the body up with mass * -gravity every step (the body is activated
// first; the force goes to its motion).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000118:0x40100100 poke=0x4F00010C:0x40200100
// PON_TEST: poke=0x4010013C:0x40300100 poke=0x40300100:0x002B2620
// PON_TEST: poke=0x402001E0:{0|0x3F800000|0xC11CF5C3} poke=0x402001E4:{0xC11CF5C3|0x3F000001|0x7F800000}
// PON_TEST: poke=0x402001E8:{0x3DCCCCCD|0|0x80000000} poke=0x402001EC:{0|0x3F800000}
// PON_TEST: deref=0x001B4010:0:16
PON_FUNC(0x000FA3AD) void SX2AntiGravityAction::applyAction(const void*) {
    hkRigidBody* body = (hkRigidBody*)m_entity;
    body->activate_001A6210();
    body = (hkRigidBody*)m_entity;
    f32 mass = (f32)(body->m_motion->getMass() * -1.0f);
    hkVector4 force;
    force.m_quad = (hkQuadReal){mass, mass, mass, mass} * m_world->m_gravity.m_quad;
    body->activateIfInIsland();
    body->m_motion->applyForce(force);
}

// The value of a property, 0 if the object has none.
// PON_TEST: conv=thiscall args=ptr,{0xE280|0x55C585|0xE281|5} ret=ptr use=props
PON_FUNC(0x000FA412) hkPropertyValue hkWorldObject::getProperty(u32 key) const {
    for (s32 i = 0; i < m_properties.m_size; i++) {
        if (m_properties.m_data[i].m_key == key)
            return m_properties.m_data[i].m_value;
    }
    hkPropertyValue none;
    none.m_data = 0;
    return none;
}

// PON_TEST: conv=thiscall args=ptr,{0xE280|0x55C585|0xE281|5} ret=ptr use=props
PON_FUNC(0x000FA44A) hkBool* hkWorldObject::hasProperty(hkBool* result, u32 key) const {
    for (s32 i = 0; i < m_properties.m_size; i++) {
        if (m_properties.m_data[i].m_key == key) {
            result->m_bool = true;
            return result;
        }
    }
    result->m_bool = false;
    return result;
}

// Leaving a region: the count goes down, or the last region removes the
// action (found among the body's actions by its user data) from the world.
// PON_TEST: args=ptr ret=void out=0x000FA412:0:{0|1|2|5|-1}
// PON_TEST: poke=0x40000194:0x4E200000 poke=0x40000198:{0|1|2|3}
// PON_TEST: poke=0x4E200000:0x40100100 poke=0x4E200004:0x40200100 poke=0x4E200008:0x40300100
// PON_TEST: poke=0x40100114:{0|0xE280} poke=0x40200114:{0xE280|7} poke=0x40300114:0xE280
// PON_TEST: poke=0x4010010C:{0|0x40400100} poke=0x4020010C:{0x40500100|0} poke=0x4030010C:0x40600100
PON_FUNC(0x000FA47B) void SX2AntiGravityAction::RemoveFromBody(hkRigidBody* body) {
    hkPropertyValue count = body->getProperty(SX2_ANTIGRAVITY_PROPERTY);
    if ((s32)count.m_data > 1) {
        count.m_data--;
        hkPropertyValue old;
        body->removeProperty_001AB740(&old, SX2_ANTIGRAVITY_PROPERTY);
        body->addProperty_001AB8D0(SX2_ANTIGRAVITY_PROPERTY, count);
        return;
    }
    for (s32 i = 0; i < body->m_actions.m_size; i++) {
        if (body->m_actions.m_data[i]->m_userData == SX2_ANTIGRAVITY_PROPERTY) {
            hkAction* action = body->m_actions.m_data[i];
            if (action->m_world)
                action->m_world->removeAction_001A6A50(action);
            return;
        }
    }
}

// The action is tagged with the property key; a body gets the count 1 unless
// it already has one.
// PON_TEST: conv=thiscall args=ptr ret=ptr stub=0x000FA44A:0x4E000100 poke=0x4E000100:{0|1|0x100}
PON_FUNC(0x000FA4F8) SX2AntiGravityAction::SX2AntiGravityAction(hkRigidBody* body) : hkUnaryAction(body) {
    m_userData = SX2_ANTIGRAVITY_PROPERTY;
    hkBool has;
    if (!*body->hasProperty(&has, SX2_ANTIGRAVITY_PROPERTY)) {
        hkPropertyValue one;
        one.m_data = 1;
        body->addProperty_001AB8D0(SX2_ANTIGRAVITY_PROPERTY, one);
    }
}

// Removes the count property (whatever its value), then ~hkUnaryAction.
// PON_TEST: conv=thiscall ret=void poke=0x4F000118:0x40100100 stub=0x000FA44A:0x4E000100 poke=0x4E000100:{0|1|0x100}
PON_FUNC(0x000FA565) SX2AntiGravityAction::~SX2AntiGravityAction() {
    hkEntity* body = m_entity;
    hkBool has;
    if (*body->hasProperty(&has, SX2_ANTIGRAVITY_PROPERTY)) {
        hkPropertyValue old;
        body->removeProperty_001AB740(&old, SX2_ANTIGRAVITY_PROPERTY);
    }
}

// Entering a region: counts up when the body already has the action, else
// creates it and adds it to the body's world (through the body's simulation
// island; the world keeps the reference). Returns the new action, else NULL.
// PON_TEST: args=ptr ret=ptr use=mem out=0x000FA412:0:{0|1|2|-1|0}
// PON_TEST: stub=0x00182EE0:0x4D000000 poke=0x4D000000:0x0029EAA8 poke=0x4D000004:{0x00010000|0x00020000}
// PON_TEST: poke=0x40000144:{0x40100100|0} poke=0x40100120:0x40200100
PON_FUNC(0x000FA5CA) SX2AntiGravityAction* SX2AntiGravityAction::AddToBody(hkRigidBody* body) {
    SX2AntiGravityAction* result = NULL;
    hkPropertyValue count = body->getProperty(SX2_ANTIGRAVITY_PROPERTY);
    if ((s32)count.m_data > 0) {
        count.m_data++;
        hkPropertyValue old;
        body->removeProperty_001AB740(&old, SX2_ANTIGRAVITY_PROPERTY);
        body->addProperty_001AB8D0(SX2_ANTIGRAVITY_PROPERTY, count);
        return result;
    }
    SX2AntiGravityAction* action = new SX2AntiGravityAction(body);
    result = action;
    if (body->m_island) {
        body->m_island->m_world->addAction_001A8AE0(action);
        action->removeReference();
    }
    return result;
}
// 0x000FA670 is the scalar deleting destructor (config/generated_functions.d).

// Slot 0 of the hkEntityListener vftable (0x0029EA94): this -= 8, then the
// deleting destructor. Written out: clang's own thunk for that slot inlines a
// vector deleting destructor instead of jumping to the scalar one.
void* __thiscall SX2AntiGravityAction_DeletingDtor_000FA670(SX2AntiGravityAction* self, u32 flags);
PON_REF(0x000FA670, &SX2AntiGravityAction_DeletingDtor_000FA670);
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x000FA55D) void* __thiscall SX2AntiGravityAction_ListenerDeletingDtor(hkEntityListener* listener, u32 flags) {
    return SX2AntiGravityAction_DeletingDtor_000FA670((SX2AntiGravityAction*)((u8*)listener - 8), flags);
}
