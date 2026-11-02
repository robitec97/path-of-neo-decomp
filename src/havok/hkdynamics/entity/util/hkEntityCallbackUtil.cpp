// hkEntityCallbackUtil.cpp - Havok dynamics library: hkWorldObject's
// getClassType (0x001AFAB0), the construction infos' constructors of
// hkWorldObject / hkEntity (0x001AFA90 / 0x001AFAC0, emitted out of line here)
// and the entity's callback utility (0x001AFAE0-0x001AFD4F).
// Every callback calls one slot of each listener of one of the entity's lists;
// the contact point ones then remove the NULL entries (listeners that removed
// themselves). No .rdata. Names follow Havok's entity callback utility (the
// world's version, hkWorldCallbackUtil.cpp, fires the same events); the event
// field +0x10 is the entity the callback is fired from (the world's version
// clears it).
#include "havok/hkdynamics/hkdynamics.h"

// ---- hkWorldObject's class description ---------------------------------------------------------------
// (hkEntity's slot 3, 0x001AFA80, is in src/havok/hkdynamics/entity/hkEntityClass.cpp.)
extern hkClass g_hkWorldObjectClass_0037B61C;   // "hkWorldObject" (src/unknown/HavokStaticInitializers.cpp builds it)
PON_REF(0x0037B61C, &g_hkWorldObjectClass_0037B61C);

// hkWorldObject's slot 3 (vftable 0x002B1E1C): its class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AFAB0) const hkClass* __thiscall hkWorldObject_getClassType_001AFAB0(const hkWorldObject* self) {
    return &g_hkWorldObjectClass_0037B61C;
}

// ---- construction infos ---------------------------------------------------------------------------
// hkWorldObject's: no shape, filter info 0, broad phase type 1 (entity), no properties.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AFAC0) hkWorldObjectCinfo::hkWorldObjectCinfo() {
    hkArray_init(m_properties);
    m_collisionFilterInfo = 0;
    m_shape = 0;
    m_broadPhaseType = 1;
}

// hkEntity's: collision response 1, no contact process callback delay limit (0xFFFF).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AFA90) hkEntityCinfo::hkEntityCinfo() {
    m_collisionResponse = 1;
    m_processContactCallbackDelay = 0xFFFF;
}

// ---- the callback utility ------------------------------------------------------------------------
struct hkEntityCallbackUtil {
    static void fireEntityDeleted(hkEntity* entity);                         // 0x001AFAE0
    static void fireEntityRemoved(hkEntity* entity);                         // 0x001AFB70
    static void fireContactPointAdded(hkEntity* entity, void* event);        // 0x001AFC00
    static void fireContactPointRemoved(hkEntity* entity, void* event);      // 0x001AFC70
    static void fireContactProcess(hkEntity* entity, void* event);           // 0x001AFCE0
};

// The entity listener interface as these functions call it (the entity's
// listeners, and the hkEntityListener part at +8 of its constraints and actions).
class hkEntityListenerSlots {
public:
    virtual void vf00();
    virtual void entityDeletedCallback(hkEntity* entity);   // slot 1
    virtual void entityRemovedCallback(hkEntity* entity);   // slot 2
};
// RTTI hkCollisionListener (vftable 0x0029F260); slot names as in hkWorldCallbackUtil.cpp.
class hkCollisionListenerSlots {
public:
    virtual void contactPointAddedCallback(void* event);     // slot 0
    virtual void contactPointRemovedCallback(void* event);   // slot 1
    virtual void contactProcessCallback(void* event);        // slot 2
};
// The hkEntityListener part (+8) of a constraint or action.
static inline hkEntityListenerSlots* hkListenerPart(void* object) {
    return (hkEntityListenerSlots*)((u8*)object + 8);
}

// Entity listeners last to first (the size read once), then the constraints'
// and the actions' listener parts first to last (NULL entries skipped).
template <class F>
static inline void hkEntityCallbackUtil_fireEntity(hkEntity* entity, F call) {
    for (int i = entity->m_entityListeners.m_size - 1; i >= 0; i--) {
        hkEntityListenerSlots* l = (hkEntityListenerSlots*)entity->m_entityListeners.m_data[i];
        if (l)
            call(l);
    }
    for (int i = 0; i < entity->m_constraints.m_size; i++) {
        hkConstraint* c = entity->m_constraints.m_data[i];
        if (c)
            call(hkListenerPart(c));
    }
    for (int i = 0; i < entity->m_actions.m_size; i++) {
        hkAction* a = entity->m_actions.m_data[i];
        if (a)
            call(hkListenerPart(a));
    }
}

// The collision listeners last to first, then the NULL entries removed (an
// ordered removal for each).
template <class F>
static inline void hkEntityCallbackUtil_fireCollision(hkEntity* entity, F call) {
    hkArray<void*>& listeners = entity->m_collisionListeners;
    for (int i = listeners.m_size - 1; i >= 0; i--) {
        hkCollisionListenerSlots* l = (hkCollisionListenerSlots*)listeners.m_data[i];
        if (l)
            call(l);
    }
    for (int i = listeners.m_size - 1; i >= 0; i--) {
        if (listeners.m_data[i] == NULL) {
            listeners.m_size--;
            for (int j = i; j < listeners.m_size; j++)
                listeners.m_data[j] = listeners.m_data[j + 1];
        }
    }
}

// ---- test fixtures --------------------------------------------------------------------------------
// The entity is 0x40000100. Its listener arrays hold four entries, some NULL,
// in two patterns per seed; 0, 1, 3 or 4 of them are in use. Listeners
// (0x4C700000, 0x4C700100) have stub vftables (0x4A740000) whose slots pop one
// word (config/stub_stack_bytes.d/hkEntityCallbackUtil.tsv); constraints and
// actions (0x4C800000, 0x4C800100) have theirs at +8.
// PON_FIXTURE lists: poke=0x4C700000:0x4A740000 poke=0x4C700100:0x4A740000
// PON_FIXTURE lists: poke=0x4C800008:0x4A740000 poke=0x4C800108:0x4A740000
// PON_FIXTURE lists: poke=0x4A740000:0x5C1A0000 poke=0x4A740004:0x5C1A0004 poke=0x4A740008:0x5C1A0008
// PON_FIXTURE lists: poke=0x4D000000:{0x4C700000|0} poke=0x4D000004:{0|0x4C700100}
// PON_FIXTURE lists: poke=0x4D000008:0x4C700000 poke=0x4D00000C:{0|0x4C700100}
// PON_FIXTURE lists: poke=0x4D010000:{0x4C800000|0} poke=0x4D010004:{0|0x4C800100}
// PON_FIXTURE lists: poke=0x4D010008:0x4C800000 poke=0x4D01000C:{0|0x4C800100}
// PON_FIXTURE entity: poke=0x4000017C:0x4D000000 poke=0x40000180:{0|1|3|4}
// PON_FIXTURE entity: poke=0x40000188:0x4D010000 poke=0x4000018C:{0|1|3|4}
// PON_FIXTURE entity: poke=0x40000194:0x4D010000 poke=0x40000198:{4|3|0|1}
// PON_FIXTURE collision: poke=0x40000160:0x4D000000 poke=0x40000164:{0|1|3|4}

// ---- entity events --------------------------------------------------------------------------------
// PON_TEST: args=0x40000100 ret=void use=lists use=entity
PON_FUNC(0x001AFAE0) void hkEntityCallbackUtil::fireEntityDeleted(hkEntity* entity) {
    hkEntityCallbackUtil_fireEntity(entity, [&](hkEntityListenerSlots* l) { l->entityDeletedCallback(entity); });
}

// PON_TEST: args=0x40000100 ret=void use=lists use=entity
PON_FUNC(0x001AFB70) void hkEntityCallbackUtil::fireEntityRemoved(hkEntity* entity) {
    hkEntityCallbackUtil_fireEntity(entity, [&](hkEntityListenerSlots* l) { l->entityRemovedCallback(entity); });
}

// ---- contact point events (the event's +0x10 is set to the entity first) ---------------------------
// PON_TEST: args=0x40000100,ptr ret=void use=lists use=collision
PON_FUNC(0x001AFC00) void hkEntityCallbackUtil::fireContactPointAdded(hkEntity* entity, void* event) {
    ((hkEntity**)event)[4] = entity;
    hkEntityCallbackUtil_fireCollision(entity,
                                       [&](hkCollisionListenerSlots* l) { l->contactPointAddedCallback(event); });
}

// PON_TEST: args=0x40000100,ptr ret=void use=lists use=collision
PON_FUNC(0x001AFC70) void hkEntityCallbackUtil::fireContactPointRemoved(hkEntity* entity, void* event) {
    ((hkEntity**)event)[4] = entity;
    hkEntityCallbackUtil_fireCollision(entity,
                                       [&](hkCollisionListenerSlots* l) { l->contactPointRemovedCallback(event); });
}

// PON_TEST: args=0x40000100,ptr ret=void use=lists use=collision
PON_FUNC(0x001AFCE0) void hkEntityCallbackUtil::fireContactProcess(hkEntity* entity, void* event) {
    ((hkEntity**)event)[4] = entity;
    hkEntityCallbackUtil_fireCollision(entity,
                                       [&](hkCollisionListenerSlots* l) { l->contactProcessCallback(event); });
}
