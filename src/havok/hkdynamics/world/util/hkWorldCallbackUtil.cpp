// hkWorldCallbackUtil.cpp - Havok library (hkdynamics): the world's callback
// utility (0x001B1E60-0x001B2802): every function calls one slot of each
// listener in one of the world's listener arrays (last to first, skipping
// removed entries, which listeners leave as NULL), then removes the NULL
// entries. No .rdata. Function names follow Havok's callback utility (the
// world's listener lists, HavokLib.h); listener slot names are hypotheses
// except where RTTI names the interface.
#include "havok/hkdynamics/hkdynamics.h"

struct hkWorldCallbackUtil {
    static void fireActionAdded(hkWorld* world, hkAction* action);                                  // 0x001B1E60
    static void fireActionRemoved(hkWorld* world, hkAction* action);                                // 0x001B1ED0
    static void fireEntityAdded(hkWorld* world, hkEntity* entity);                                  // 0x001B1F40
    static void fireEntityRemoved(hkWorld* world, hkEntity* entity);                                // 0x001B1FB0
    static void firePhantomAdded(hkWorld* world, hkPhantom* phantom);                               // 0x001B2020
    static void firePhantomRemoved(hkWorld* world, hkPhantom* phantom);                             // 0x001B2090
    static void fireConstraintAdded(hkWorld* world, hkConstraint* constraint);                      // 0x001B2100
    static void fireConstraintRemoved(hkWorld* world, hkConstraint* constraint);                    // 0x001B2170
    static void fireContactPointAdded(hkWorld* world, void* event);                                 // 0x001B21E0
    static void fireContactPointRemoved(hkWorld* world, void* event);                               // 0x001B2270
    static void fireContactProcess(hkWorld* world, void* event);                                    // 0x001B2300
    static void fireWorldDeleted(hkWorld* world);                                                   // 0x001B2390
    static void fireIslandActivated(hkWorld* world, hkSimulationIsland* island);                    // 0x001B2400
    static void fireIslandDeactivated(hkWorld* world, hkSimulationIsland* island);                  // 0x001B24E0
    static void firePostSimulate(hkWorld* world, const hkStepInfo& info);                           // 0x001B25C0
    static void firePostCollide(hkWorld* world, const hkStepInfo& info);                            // 0x001B2660
    static void fireIslandPostIntegrate(hkWorld* world, hkSimulationIsland* island, const hkStepInfo& info);   // 0x001B26F0
    static void fireIslandPostCollide(hkWorld* world, hkSimulationIsland* island, const hkStepInfo& info);     // 0x001B2780
};

// ---- the listener interfaces as these functions call them ----------------------------------------
class hkActionListenerView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void actionAddedCallback(hkAction* action);       // slot 2
    virtual void actionRemovedCallback(hkAction* action);     // slot 3
};
class hkEntityListenerView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void entityRemovedCallback(hkEntity* entity);     // slot 2
    virtual void entityAddedCallback(hkEntity* entity);       // slot 3
};
class hkPhantomListenerView {
public:
    virtual void vf00();
    virtual void phantomRemovedCallback(hkPhantom* phantom);  // slot 1
    virtual void phantomAddedCallback(hkPhantom* phantom);    // slot 2
};
// RTTI hkConstraintListener (vftable 0x0029F4C0: three slots after the destructor).
class hkConstraintListenerView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void constraintAddedCallback(hkConstraint* constraint);     // slot 2
    virtual void constraintRemovedCallback(hkConstraint* constraint);   // slot 3
};
// RTTI hkCollisionListener (vftable 0x0029F260): the contact point events. The
// contact managers fire slot 1 when a point is removed (0x001B2820, 0x001B2CF0)
// and slot 2 when its process callback delay runs out (0x001B2890, 0x001B2E40).
class hkCollisionListenerView {
public:
    virtual void contactPointAddedCallback(void* event);       // slot 0
    virtual void contactPointRemovedCallback(void* event);     // slot 1
    virtual void contactProcessCallback(void* event);          // slot 2
};
class hkWorldDeletionListenerView {
public:
    virtual void vf00();
    virtual void worldDeletedCallback(hkWorld* world);         // slot 1
};
class hkIslandActivationListenerView {
public:
    virtual void vf00();
    virtual void islandActivatedCallback(hkSimulationIsland* island);     // slot 1
    virtual void islandDeactivatedCallback(hkSimulationIsland* island);   // slot 2
};
// RTTI hkEntityActivationListener (vftable 0x0029F4B0: two slots after the destructor).
class hkEntityActivationListenerView {
public:
    virtual void vf00();
    virtual void entityDeactivatedCallback(hkEntity* entity);  // slot 1
    virtual void entityActivatedCallback(hkEntity* entity);    // slot 2
};
// The step listeners: (world or island, step info).
class hkStepListenerView {
public:
    virtual void vf00();
    virtual void stepCallback(void* object, const hkStepInfo& info);   // slot 1
};

// Calls `call` for every listener, last to first (the size is read once, the
// data again for each listener), then removes the NULL entries (listeners that
// removed themselves during the callbacks).
template <class F>
static inline void hkWorldCallbackUtil_fire(hkArray<void*>& listeners, F call) {
    for (int i = listeners.m_size - 1; i >= 0; i--) {
        void* listener = listeners.m_data[i];
        if (listener)
            call(listener);
    }
    for (int i = listeners.m_size - 1; i >= 0; i--) {
        if (listeners.m_data[i] == NULL) {
            int size = --listeners.m_size;
            for (int j = i; j < size; j++)
                listeners.m_data[j] = listeners.m_data[j + 1];
        }
    }
}
static inline hkArray<void*>& hkListeners(void* array) {
    return *(hkArray<void*>*)array;
}

// ---- test fixtures --------------------------------------------------------------
// The world is at 0x4F000100. A listener array holds four entries, some NULL
// (removed listeners), in two patterns (per seed) and 0, 1, 3 or 4 of them are
// in use. One-argument listeners (0x4C700000, 0x4C700100) and two-argument ones
// (0x4C710000, the step listeners) have stub vftables whose slots pop what the
// real ones do (config/stub_stack_bytes.d/hkWorldCallbackUtil.tsv).
// PON_FIXTURE lists: poke=0x4C700000:0x4A700000 poke=0x4C700100:0x4A700000 poke=0x4C710000:0x4A710000
// PON_FIXTURE lists: poke=0x4A700000:0x5A700000 poke=0x4A700004:0x5A700004 poke=0x4A700008:0x5A700008
// PON_FIXTURE lists: poke=0x4A70000C:0x5A70000C poke=0x4A710004:0x5A710004
// PON_FIXTURE lists: poke=0x4D000000:{0x4C700000|0} poke=0x4D000004:{0|0x4C700100}
// PON_FIXTURE lists: poke=0x4D000008:0x4C700000 poke=0x4D00000C:{0|0x4C700100}
// PON_FIXTURE lists: poke=0x4D010000:{0x4C710000|0} poke=0x4D010004:{0|0x4C710000}
// PON_FIXTURE lists: poke=0x4D010008:0x4C710000 poke=0x4D01000C:{0|0x4C710000}
// PON_FIXTURE w3C: poke=0x4F00013C:0x4D000000 poke=0x4F000140:{0|1|3|4}
// PON_FIXTURE w48: poke=0x4F000148:0x4D000000 poke=0x4F00014C:{0|1|3|4}
// PON_FIXTURE w54: poke=0x4F000154:0x4D000000 poke=0x4F000158:{0|1|3|4}
// PON_FIXTURE w60: poke=0x4F000160:0x4D000000 poke=0x4F000164:{0|1|3|4}
// PON_FIXTURE w6C: poke=0x4F00016C:0x4D000000 poke=0x4F000170:{0|1|3|4}
// PON_FIXTURE w78: poke=0x4F000178:0x4D000000 poke=0x4F00017C:{0|1|3|4}
// PON_FIXTURE w84: poke=0x4F000184:0x4D010000 poke=0x4F000188:{0|1|3|4}
// PON_FIXTURE w90: poke=0x4F000190:0x4D010000 poke=0x4F000194:{0|1|3|4}
// PON_FIXTURE w9C: poke=0x4F00019C:0x4D010000 poke=0x4F0001A0:{0|1|3|4}
// PON_FIXTURE wA8: poke=0x4F0001A8:0x4D010000 poke=0x4F0001AC:{0|1|3|4}
// PON_FIXTURE wB4: poke=0x4F0001B4:0x4D000000 poke=0x4F0001B8:{0|1|3|4}

// ---- actions, entities, phantoms, constraints --------------------------------------------------
// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=w3C
PON_FUNC(0x001B1E60) void hkWorldCallbackUtil::fireActionAdded(hkWorld* world, hkAction* action) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_actionListeners),
                             [&](void* l) { ((hkActionListenerView*)l)->actionAddedCallback(action); });
}

// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=w3C
PON_FUNC(0x001B1ED0) void hkWorldCallbackUtil::fireActionRemoved(hkWorld* world, hkAction* action) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_actionListeners),
                             [&](void* l) { ((hkActionListenerView*)l)->actionRemovedCallback(action); });
}

// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=w48
PON_FUNC(0x001B1F40) void hkWorldCallbackUtil::fireEntityAdded(hkWorld* world, hkEntity* entity) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_entityListeners),
                             [&](void* l) { ((hkEntityListenerView*)l)->entityAddedCallback(entity); });
}

// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=w48
PON_FUNC(0x001B1FB0) void hkWorldCallbackUtil::fireEntityRemoved(hkWorld* world, hkEntity* entity) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_entityListeners),
                             [&](void* l) { ((hkEntityListenerView*)l)->entityRemovedCallback(entity); });
}

// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=w54
PON_FUNC(0x001B2020) void hkWorldCallbackUtil::firePhantomAdded(hkWorld* world, hkPhantom* phantom) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_phantomListeners),
                             [&](void* l) { ((hkPhantomListenerView*)l)->phantomAddedCallback(phantom); });
}

// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=w54
PON_FUNC(0x001B2090) void hkWorldCallbackUtil::firePhantomRemoved(hkWorld* world, hkPhantom* phantom) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_phantomListeners),
                             [&](void* l) { ((hkPhantomListenerView*)l)->phantomRemovedCallback(phantom); });
}

// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=w60
PON_FUNC(0x001B2100) void hkWorldCallbackUtil::fireConstraintAdded(hkWorld* world, hkConstraint* constraint) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_constraintListeners), [&](void* l) {
        ((hkConstraintListenerView*)l)->constraintAddedCallback(constraint);
    });
}

// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=w60
PON_FUNC(0x001B2170) void hkWorldCallbackUtil::fireConstraintRemoved(hkWorld* world, hkConstraint* constraint) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_constraintListeners), [&](void* l) {
        ((hkConstraintListenerView*)l)->constraintRemovedCallback(constraint);
    });
}

// ---- contact points (the event's +0x10 is cleared first) ---------------------------------------
// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=wB4
PON_FUNC(0x001B21E0) void hkWorldCallbackUtil::fireContactPointAdded(hkWorld* world, void* event) {
    ((u32*)event)[4] = 0;
    hkWorldCallbackUtil_fire(hkListeners(&world->m_collisionListeners), [&](void* l) {
        ((hkCollisionListenerView*)l)->contactPointAddedCallback(event);
    });
}

// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=wB4
PON_FUNC(0x001B2270) void hkWorldCallbackUtil::fireContactPointRemoved(hkWorld* world, void* event) {
    ((u32*)event)[4] = 0;
    hkWorldCallbackUtil_fire(hkListeners(&world->m_collisionListeners), [&](void* l) {
        ((hkCollisionListenerView*)l)->contactPointRemovedCallback(event);
    });
}

// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=wB4
PON_FUNC(0x001B2300) void hkWorldCallbackUtil::fireContactProcess(hkWorld* world, void* event) {
    ((u32*)event)[4] = 0;
    hkWorldCallbackUtil_fire(hkListeners(&world->m_collisionListeners), [&](void* l) {
        ((hkCollisionListenerView*)l)->contactProcessCallback(event);
    });
}

// ---- the world and its islands -----------------------------------------------------------------
// PON_TEST: args=0x4F000100 ret=void use=lists use=w6C
PON_FUNC(0x001B2390) void hkWorldCallbackUtil::fireWorldDeleted(hkWorld* world) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_worldDeletionListeners),
                             [&](void* l) { ((hkWorldDeletionListenerView*)l)->worldDeletedCallback(world); });
}

// The island's entities' activation listeners follow the world's island listeners.
// The island (0x40100100) has 0-2 entities (0x4C800000, 0x4C800100), each with
// its own activation listener array.
// PON_FIXTURE island: poke=0x4010013C:0x4D100000 poke=0x40100140:{0|1|2}
// PON_FIXTURE island: poke=0x4D100000:0x4C800000 poke=0x4D100004:0x4C800100
// PON_FIXTURE island: poke=0x4C800070:0x4D020000 poke=0x4C800074:{1|4|3|4|0}
// PON_FIXTURE island: poke=0x4C800170:0x4D030000 poke=0x4C800174:{3|0|4}
// PON_FIXTURE island: poke=0x4D020000:{0x4C700000|0} poke=0x4D020004:{0|0x4C700100}
// PON_FIXTURE island: poke=0x4D020008:0x4C700000 poke=0x4D02000C:{0|0x4C700100}
// PON_FIXTURE island: poke=0x4D030000:{0|0x4C700100|0x4C700000} poke=0x4D030004:{0x4C700100|0}
// PON_FIXTURE island: poke=0x4D030008:{0|0x4C700000} poke=0x4D03000C:0x4C700100
// PON_TEST: args=0x4F000100,0x40100100 ret=void use=lists use=w78 use=island
PON_FUNC(0x001B2400) void hkWorldCallbackUtil::fireIslandActivated(hkWorld* world, hkSimulationIsland* island) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_islandActivationListeners), [&](void* l) {
        ((hkIslandActivationListenerView*)l)->islandActivatedCallback(island);
    });
    for (int i = 0; i < island->m_entities.m_size; i++) {
        hkArray<void*>& listeners = hkListeners(&island->m_entities.m_data[i]->m_activationListeners);
        hkWorldCallbackUtil_fire(listeners, [&](void* l) {
            ((hkEntityActivationListenerView*)l)->entityActivatedCallback(island->m_entities.m_data[i]);
        });
    }
}

// PON_TEST: args=0x4F000100,0x40100100 ret=void use=lists use=w78 use=island
PON_FUNC(0x001B24E0) void hkWorldCallbackUtil::fireIslandDeactivated(hkWorld* world, hkSimulationIsland* island) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_islandActivationListeners), [&](void* l) {
        ((hkIslandActivationListenerView*)l)->islandDeactivatedCallback(island);
    });
    for (int i = 0; i < island->m_entities.m_size; i++) {
        hkArray<void*>& listeners = hkListeners(&island->m_entities.m_data[i]->m_activationListeners);
        hkWorldCallbackUtil_fire(listeners, [&](void* l) {
            ((hkEntityActivationListenerView*)l)->entityDeactivatedCallback(island->m_entities.m_data[i]);
        });
    }
}

// The post-simulation listeners, then the world's +0xC0 object (slot 1) if any.
// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=w84 stub=0x001A6870:{0|0x4C710000|0x4C710000}
PON_FUNC(0x001B25C0) void hkWorldCallbackUtil::firePostSimulate(hkWorld* world, const hkStepInfo& info) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_worldPostSimulationListeners),
                             [&](void* l) { ((hkStepListenerView*)l)->stepCallback(world, info); });
    hkStepListenerView* extra = (hkStepListenerView*)world->getC0();
    if (extra)
        extra->stepCallback(world, info);
}

// PON_TEST: args=0x4F000100,ptr ret=void use=lists use=w90
PON_FUNC(0x001B2660) void hkWorldCallbackUtil::firePostCollide(hkWorld* world, const hkStepInfo& info) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_worldPostCollideListeners),
                             [&](void* l) { ((hkStepListenerView*)l)->stepCallback(world, info); });
}

// PON_TEST: args=0x4F000100,ptr,ptr ret=void use=lists use=w9C
PON_FUNC(0x001B26F0) void hkWorldCallbackUtil::fireIslandPostIntegrate(hkWorld* world, hkSimulationIsland* island,
                                                                     const hkStepInfo& info) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_islandPostIntegrateListeners),
                             [&](void* l) { ((hkStepListenerView*)l)->stepCallback(island, info); });
}

// PON_TEST: args=0x4F000100,ptr,ptr ret=void use=lists use=wA8
PON_FUNC(0x001B2780) void hkWorldCallbackUtil::fireIslandPostCollide(hkWorld* world, hkSimulationIsland* island,
                                                                   const hkStepInfo& info) {
    hkWorldCallbackUtil_fire(hkListeners(&world->m_islandPostCollideListeners),
                             [&](void* l) { ((hkStepListenerView*)l)->stepCallback(island, info); });
}
