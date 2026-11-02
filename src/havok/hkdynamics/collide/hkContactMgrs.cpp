// hkContactMgrs.cpp - Havok dynamics library: the contact managers the world
// gives the collision dispatcher for collision qualities 1 and 2, their
// factories, and small out-of-line functions that follow them
// (0x001B2810-0x001B32FF).
//
// A contact manager receives an agent's contact points: addContactPoint
// (slot 1) gives each new point an id, removeContactPoint (slot 2) frees it,
// processContact (slot 3) handles the points of one step; both managers fire
// the world's and the entities' contact point events (hkWorldCallbackUtil.cpp,
// hkEntityCallbackUtil.cpp) and the process event only every n steps (n: the
// smaller process contact callback delay of the two entities, plus one).
// - The report manager (quality 2; vftable 0x002B304C, 0x18 bytes) keeps no
//   points: every id is 0.
// - The simple constraint manager (quality 1; vftable 0x002B3080, 0x120
//   bytes) embeds the contact constraint (+0x10;
//   src/havok/hkdynamics/constraint/contact/hkContactConstraint.cpp), which
//   the world simulates while it has points; it computes the points'
//   friction, restitution and solver properties.
// Class and member names are hypotheses (the code has no strings; quality
// numbers from the world's factory setup 0x001A6DA0).
#include "havok/hkdynamics/hkdynamics.h"

// ---- events (locals of the managers; the callbacks set +0x10 to the entity they fire from) -------
struct hkContactPointAddedEventView {
    u16 m_contactPointId;                 // 0x00
    u16 m_02;
    void* m_contactMgr;                   // 0x04
    const hkCdBody* m_bodyA;              // 0x08
    const hkCdBody* m_bodyB;              // 0x0C
    hkEntity* m_callbackFiredFrom;        // 0x10
    hkContactPoint* m_contactPoint;       // 0x14
    void* m_contactPointProperties;       // 0x18
    f32 m_projectedVelocity;              // 0x1C
    s32 m_status;                         // 0x20: 1 rejects the point (the simple manager removes it)
};
PON_SIZE(hkContactPointAddedEventView, 0x24);
struct hkContactPointRemovedEventView {
    u16 m_contactPointId;                 // 0x00
    u16 m_02;
    void* m_contactMgr;                   // 0x04
    hkEntity* m_entityA;                  // 0x08
    hkEntity* m_entityB;                  // 0x0C
    hkEntity* m_callbackFiredFrom;        // 0x10
};
PON_SIZE(hkContactPointRemovedEventView, 0x14);
struct hkContactProcessEventView {
    void* m_contactMgr;                   // 0x00
    const hkCdBody* m_bodyA;              // 0x04
    const hkCdBody* m_bodyB;              // 0x08
    hkProcessCollisionOutput* m_output;   // 0x0C
    hkEntity* m_callbackFiredFrom;        // 0x10
};
PON_SIZE(hkContactProcessEventView, 0x14);

// ---- other files' functions -------------------------------------------------------------------------
void hkWorldCallbackUtil_fireContactPointAdded_001B21E0(hkWorld* world, void* event);
PON_REF(0x001B21E0, &hkWorldCallbackUtil_fireContactPointAdded_001B21E0);
void hkWorldCallbackUtil_fireContactPointRemoved_001B2270(hkWorld* world, void* event);
PON_REF(0x001B2270, &hkWorldCallbackUtil_fireContactPointRemoved_001B2270);
void hkWorldCallbackUtil_fireContactProcess_001B2300(hkWorld* world, void* event);
PON_REF(0x001B2300, &hkWorldCallbackUtil_fireContactProcess_001B2300);
void hkEntityCallbackUtil_fireContactPointAdded_001AFC00(hkEntity* entity, void* event);
PON_REF(0x001AFC00, &hkEntityCallbackUtil_fireContactPointAdded_001AFC00);
void hkEntityCallbackUtil_fireContactPointRemoved_001AFC70(hkEntity* entity, void* event);
PON_REF(0x001AFC70, &hkEntityCallbackUtil_fireContactPointRemoved_001AFC70);
void hkEntityCallbackUtil_fireContactProcess_001AFCE0(hkEntity* entity, void* event);
PON_REF(0x001AFCE0, &hkEntityCallbackUtil_fireContactProcess_001AFCE0);

// The contact constraint (hkContactConstraint.cpp): constructor, a new point
// (its id; the point and its properties through the arguments), a point
// removed by id. The id is passed on as the full register the original holds.
void* __thiscall hkContactConstraint_construct_001B6470(void* constraint);
PON_REF(0x001B6470, &hkContactConstraint_construct_001B6470);
u32 __thiscall hkContactConstraint_newContactPoint_001B62F0(void* constraint, hkContactPoint** point,
                                                           void** properties);
PON_REF(0x001B62F0, &hkContactConstraint_newContactPoint_001B62F0);
void __thiscall hkContactConstraint_freeContactPoint_001B6100(void* constraint, u32 id);
PON_REF(0x001B6100, &hkContactConstraint_freeContactPoint_001B6100);

// Class descriptions (the library's initializers build them).
extern hkClass g_hkShapePhantomClass_0037B6BC;
PON_REF(0x0037B6BC, &g_hkShapePhantomClass_0037B6BC);

// Constants (.rdata).
extern const f32 g_hkRestitutionVelocityFactor_00283CE4;   // 1.3f
PON_REF(0x00283CE4, &g_hkRestitutionVelocityFactor_00283CE4);
extern const f32 g_hkContactMassEpsilon_002B3074;          // 1e-10f
PON_REF(0x002B3074, &g_hkContactMassEpsilon_002B3074);
extern const f32 g_hkContactImpulseFactor_002828DC;        // 0.2f
PON_REF(0x002828DC, &g_hkContactImpulseFactor_002828DC);

// ---- the contact manager interface ---------------------------------------------------------------
// Laid out like an hkReferencedObject whose count is never set (the class
// operator new writes the size). Slots after the deleting destructor.
class hkContactMgrInterface : public hkUncountedObject {
public:
    virtual u16 addContactPoint(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                const hkContactPoint& point);                                     // 1
    virtual void removeContactPoint(u32 id);                                                     // 2
    virtual void processContact(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                hkProcessCollisionOutput& output);                               // 3
    virtual void cleanup();                                                                      // 4
    virtual void* getContactPointProperties(u16 id);                                             // 5
    virtual hkContactPoint* getContactPoint(u16 id);                                             // 6
    virtual void getAllContactPointIds(hkArray<u16>& ids);                                       // 7
};

// The entity owning a body's root collidable.
static inline hkEntity* hkRootEntity(const hkCdBody* body) {
    while (body->m_parent != NULL)
        body = body->m_parent;
    return (hkEntity*)((const hkCollidable*)body)->m_owner;
}
// The process callback delay: the smaller of the entities' delays, plus one.
static inline s32 hkProcessDelay(const hkEntity* a, const hkEntity* b) {
    u16 da = a->m_processContactCallbackDelay;
    u16 db = b->m_processContactCallbackDelay;
    return (u16)(da < db ? da : db) + 1;
}
// The relative velocity of the bodies at the point, along its normal:
// ((vB - vA) * n), summed y + x, then z.
static inline f32 hkProjectedVelocity(hkEntity* entityA, hkEntity* entityB, const hkContactPoint& point) {
    hkVector4 velA;
    hkVector4 velB;
    entityA->m_motion->getPointVelocity(point.m_position, velA);
    entityB->m_motion->getPointVelocity(point.m_position, velB);
    hkQuadReal d = (velB.m_quad - velA.m_quad) * point.m_separatingNormal.m_quad;
    return d[2] + (d[1] + d[0]);
}
// The process event, every n-th call (the counter restarts with n).
template <class Mgr>
static inline void hkFireContactProcess(Mgr* mgr, s32& counter, const hkCdBody& bodyA, const hkCdBody& bodyB,
                                        hkProcessCollisionOutput& output) {
    if (--counter != 0)
        return;
    hkEntity* entityB = (hkEntity*)((const hkCollidable*)&bodyB)->m_owner;
    hkEntity* entityA = (hkEntity*)((const hkCollidable*)&bodyA)->m_owner;
    counter = hkProcessDelay(entityA, entityB);
    hkContactProcessEventView event;
    event.m_contactMgr = mgr;
    event.m_bodyA = &bodyA;
    event.m_bodyB = &bodyB;
    event.m_output = &output;
    hkWorldCallbackUtil_fireContactProcess_001B2300(mgr->m_world, &event);
    if (entityA->m_collisionListeners.m_size != 0)
        hkEntityCallbackUtil_fireContactProcess_001AFCE0(entityA, &event);
    if (entityB->m_collisionListeners.m_size != 0)
        hkEntityCallbackUtil_fireContactProcess_001AFCE0(entityB, &event);
}
// The removal event.
static inline void hkFireContactPointRemoved(void* mgr, hkWorld* world, hkEntity* entityA, hkEntity* entityB, u16 id) {
    hkContactPointRemovedEventView event;
    event.m_contactPointId = id;
    event.m_contactMgr = mgr;
    event.m_entityA = entityA;
    event.m_entityB = entityB;
    hkWorldCallbackUtil_fireContactPointRemoved_001B2270(world, &event);
    if (entityA->m_collisionListeners.m_size != 0)
        hkEntityCallbackUtil_fireContactPointRemoved_001AFC70(entityA, &event);
    if (entityB->m_collisionListeners.m_size != 0)
        hkEntityCallbackUtil_fireContactPointRemoved_001AFC70(entityB, &event);
}

// ---- the report contact manager (quality 2) --------------------------------------------------------
class hkReportContactMgr : public hkContactMgrInterface {
public:
    static void* operator new(unsigned int nbytes) {
        hkUncountedObject* b = (hkUncountedObject*)g_hkMemory_0037B1A0->allocateChunk(nbytes, 0x1D);
        b->m_memSizeAndFlags = (u16)nbytes;
        return b;
    }
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, ((hkUncountedObject*)p)->m_memSizeAndFlags, 0x1D);
    }
    hkReportContactMgr(hkWorld* world, hkEntity* entityA, hkEntity* entityB)
        : m_world(world), m_entityA(entityA), m_entityB(entityB),
          m_processCallbackDelay(hkProcessDelay(entityA, entityB)) {}
    // The library's folded empty destructor (hkBaseObject's vftable store,
    // 0x001835D0; config/symbols.d/hkContactMgrs.tsv).
    ~hkReportContactMgr();
    u16 addContactPoint(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                        const hkContactPoint& point) override;                                      // 0x001B2920
    void removeContactPoint(u32 id) override;                                                     // 0x001B2820
    void processContact(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                        hkProcessCollisionOutput& output) override;                               // 0x001B2890
    void cleanup() override;                                         // 0x001B30F0 (the simple manager's, folded)
    void* getContactPointProperties(u16 id) override;                // 0x001B2810: NULL
    hkContactPoint* getContactPoint(u16 id) override;                // 0x001B2810 (folded)
    void getAllContactPointIds(hkArray<u16>& ids) override;          // 0x001B60D0 (`ret 4`, folded)

    hkWorld* m_world;                 // 0x08
    hkEntity* m_entityA;              // 0x0C
    hkEntity* m_entityB;              // 0x10
    s32 m_processCallbackDelay;       // 0x14: steps until the next process event
};
PON_SIZE(hkReportContactMgr, 0x18);

// Slots 5 / 6 (folded): the manager keeps no points.
// PON_TEST: conv=thiscall args=int ret=ptr
PON_FUNC(0x001B2810) void* hkReportContactMgr::getContactPointProperties(u16 id) {
    return NULL;
}

// The point is removed: the removal event (world, then each entity with
// collision listeners).
// The test: the world 0x40800100; entities 0x41200100 / 0x41200200 with 0-2
// collision listeners; the event (a local) is compared at each callback.
// PON_FIXTURE rm: poke=0x4F000108:0x40800100 poke=0x4F00010C:0x41200100 poke=0x4F000110:0x41200200
// PON_FIXTURE rm: poke=0x41200164:{0|1|2} poke=0x41200264:{1|0|3}
// PON_TEST: conv=thiscall args=int ret=void use=rm
// PON_TEST: deref=0x001B2270:1:2 deref=0x001B2270:1@4:12 deref=0x001AFC70:1:2 deref=0x001AFC70:1@4:12
PON_FUNC(0x001B2820) void hkReportContactMgr::removeContactPoint(u32 id) {
    hkFireContactPointRemoved(this, m_world, m_entityA, m_entityB, (u16)id);
}

// The process event every n-th step.
// The test: bodies (collidables) 0x40000100 / 0x40100100 owned by the
// entities 0x41200100 / 0x41200200 (process callback delays at +0x5C).
// PON_FIXTURE pr: poke=0x40000120:0x41200100 poke=0x40100120:0x41200200
// PON_FIXTURE pr: poke=0x4120015C:{0|3|0xFFFF|7} poke=0x4120025C:{5|0|2|0xFFFF}
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=rm use=pr poke=0x4F000114:{1|2|0|5}
// PON_TEST: deref=0x001B2300:1:16 deref=0x001AFCE0:1:16
PON_FUNC(0x001B2890) void hkReportContactMgr::processContact(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                             const hkCollisionInput& input,
                                                             hkProcessCollisionOutput& output) {
    hkFireContactProcess(this, m_processCallbackDelay, bodyA, bodyB, output);
}

// A new point: the added event with its projected velocity; the id is 0.
// The test: the entities' motions 0x41400100 / 0x41400200 (hkMotion's
// vftable; getPointVelocity stubbed, writing the velocities); the point
// 0x40300100 (position, normal).
// PON_FIXTURE ad: poke=0x4120013C:0x41400100 poke=0x4120023C:0x41400200 poke=0x41400100:0x002B32A8 poke=0x41400200:0x002B32A8
// PON_FIXTURE ad: out=0x001B38E0:1@0:float out=0x001B38E0:1@4:float out=0x001B38E0:1@8:float out=0x001B38E0:1@12:float
// PON_FIXTURE ad: poke=0x40300110:{0x3F800000|0|0x3F3504F3} poke=0x40300114:{0|0x3F800000|0x3F3504F3}
// PON_FIXTURE ad: poke=0x40300118:{0x3F000000|0xBF800000|0} poke=0x4030011C:{0|0x7FC00000}
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,0x40300100 ret=int16 use=rm use=ad
// PON_TEST: deref=0x001B21E0:1:2 deref=0x001B21E0:1@4:12 deref=0x001B21E0:1@0x18:8
// PON_TEST: deref=0x001AFC00:1:2 deref=0x001AFC00:1@4:12 deref=0x001AFC00:1@0x18:8
PON_FUNC(0x001B2920) u16 hkReportContactMgr::addContactPoint(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                             const hkCollisionInput& input, const hkContactPoint& point) {
    hkEntity* entityA = m_entityA;
    hkEntity* entityB = m_entityB;
    f32 projected = hkProjectedVelocity(entityA, entityB, point);
    hkContactPoint copy = point;
    hkContactPointAddedEventView event;
    event.m_contactPointId = 0;
    event.m_contactMgr = this;
    event.m_bodyA = &bodyA;
    event.m_bodyB = &bodyB;
    event.m_contactPoint = &copy;
    event.m_contactPointProperties = NULL;
    event.m_projectedVelocity = projected;
    hkWorldCallbackUtil_fireContactPointAdded_001B21E0(m_world, &event);
    if (entityA->m_collisionListeners.m_size != 0)
        hkEntityCallbackUtil_fireContactPointAdded_001AFC00(entityA, &event);
    if (entityB->m_collisionListeners.m_size != 0)
        hkEntityCallbackUtil_fireContactPointAdded_001AFC00(entityB, &event);
    return 0;
}

// ---- its factory (quality 2) -------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001B2A20) hkContactMgrFactory2::hkContactMgrFactory2(hkWorld* world) {
    m_world = world;
}

// A report manager for the two bodies' owners (memory class 0x1D; no NULL test).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=pr poke=0x4F000108:0x40800100
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
PON_FUNC(0x001B2A40) void* hkContactMgrFactory2::createContactMgr(const void* bodyA, const void* bodyB, const void* input) {
    hkEntity* entityA = (hkEntity*)((const hkCollidable*)bodyA)->m_owner;
    hkEntity* entityB = (hkEntity*)((const hkCollidable*)bodyB)->m_owner;
    return new hkReportContactMgr(m_world, entityA, entityB);
}

// ---- the simple constraint contact manager (quality 1) -----------------------------------------------
// The per-point solver properties of the contact constraint (0x1C bytes).
struct hkContactPointPropertiesView {
    f32 m_00;            // 0x00: (1 + restitution) / (inverse masses + 1e-10) * projected velocity * 0.2
    f32 m_04;            // 0x04: restitution * input +0x30 * projected velocity * 1.3
    f32 m_friction;      // 0x08: sqrt of the entities' frictions' product
    f32 m_restitution;   // 0x0C: sqrt of the entities' restitutions' product
    f32 m_10;
    f32 m_14;            // 0x14: m_04 + the point's distance
    u32 m_18;
};
PON_SIZE(hkContactPointPropertiesView, 0x1C);

// The contact constraint's arrays as the manager reads them
// (hkContactConstraint.cpp has the full layout).
struct hkContactConstraintView {
    u8 m_00[0x20];
    hkArray<u8> m_idToIndex;                               // 0x20: contact point id -> index (0xFF free)
    u8 m_2C[0x34 - 0x2C];
    hkArray<hkContactPoint> m_points;                      // 0x34
    u8 m_40[0x90 - 0x40];
    hkArray<hkContactPointPropertiesView> m_properties;    // 0x90: one per point
    u8 m_9C[0x110 - 0x9C];
};
PON_SIZE(hkContactConstraintView, 0x110);

class hkSimpleConstraintContactMgr : public hkContactMgrInterface {
public:
    static void* operator new(unsigned int nbytes) {
        hkUncountedObject* b = (hkUncountedObject*)g_hkMemory_0037B1A0->allocateChunk(nbytes, 0x1D);
        b->m_memSizeAndFlags = (u16)nbytes;
        return b;
    }
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, ((hkUncountedObject*)p)->m_memSizeAndFlags, 0x1D);
    }
    hkSimpleConstraintContactMgr(hkWorld* world, hkEntity* entityA, hkEntity* entityB);   // 0x001B3100
    ~hkSimpleConstraintContactMgr();                                                       // 0x001B3080 (deleting 0x001B3180)
    u16 addContactPoint(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                        const hkContactPoint& point) override;                                     // 0x001B2AA0
    void removeContactPoint(u32 id) override;                                                    // 0x001B2CF0
    void processContact(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                        hkProcessCollisionOutput& output) override;                              // 0x001B2E40
    void cleanup() override;                                         // 0x001B30F0
    void* getContactPointProperties(u16 id) override;                // 0x001B2DC0
    hkContactPoint* getContactPoint(u16 id) override;                // 0x001B2DA0
    void getAllContactPointIds(hkArray<u16>& ids) override;          // 0x001B2E30

    hkConstraint* constraint() { return (hkConstraint*)&m_constraint; }

    hkWorld* m_world;                     // 0x08
    s32 m_processCallbackDelay;           // 0x0C
    hkContactConstraintView m_constraint; // 0x10
};
PON_SIZE(hkSimpleConstraintContactMgr, 0x120);

// The ids in use (map entries other than 0xFF), in id order (thiscall on the
// constraint's id map).
// PON_TEST: conv=thiscall args=0x40000100 ret=void poke=0x4F000100:0x40100100 poke=0x4F000104:{0|1|4|8}
// PON_TEST: poke=0x40100100:{0x02FF0100|0xFFFFFFFF|0x00FF01FF} poke=0x40100104:{0x03FFFF04|0xFF000102}
// PON_TEST: poke=0x40000100:0x40200100 poke=0x40000104:{0|1|3} poke=0x40000108:{4|3|0x80000004}
PON_FUNC(0x001B2DE0) void __thiscall hkContactConstraint_getAllContactPointIds_001B2DE0(const hkArray<u8>* idToIndex,
                                                                                       hkArray<u16>& ids) {
    for (int i = 0; i < idToIndex->m_size; i++) {
        if (idToIndex->m_data[i] != 0xFF)
            hkArray_pushBack(ids, (u16)i);
    }
}

// Slot 7: the constraint's ids.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001B2E30) void hkSimpleConstraintContactMgr::getAllContactPointIds(hkArray<u16>& ids) {
    hkContactConstraint_getAllContactPointIds_001B2DE0(&m_constraint.m_idToIndex, ids);
}

// Slots 6 / 5: a point and its properties by id.
// PON_TEST: conv=thiscall args={0|1|5|7|0xFFFF0003} ret=ptr poke=0x4F000130:0x40100100 poke=0x4F000144:0x40200100
// PON_TEST: poke=0x40100100:{0x02FF0100|0x00030201} poke=0x40100104:{0x03FFFF04|0xFF000102}
PON_FUNC(0x001B2DA0) hkContactPoint* hkSimpleConstraintContactMgr::getContactPoint(u16 id) {
    return &m_constraint.m_points.m_data[m_constraint.m_idToIndex.m_data[id]];
}

// PON_TEST: conv=thiscall args={0|1|5|7|0xFFFF0003} ret=ptr poke=0x4F000130:0x40100100 poke=0x4F0001A0:0x40200100
// PON_TEST: poke=0x40100100:{0x02FF0100|0x00030201} poke=0x40100104:{0x03FFFF04|0xFF000102}
PON_FUNC(0x001B2DC0) void* hkSimpleConstraintContactMgr::getContactPointProperties(u16 id) {
    return &m_constraint.m_properties.m_data[m_constraint.m_idToIndex.m_data[id]];
}

// Slot 4 (both managers): the manager deletes itself.
// PON_TEST: conv=thiscall this={0|0x4F000100} ret=void poke=0x4F000100:0x002B3080
PON_FUNC(0x001B30F0) void hkSimpleConstraintContactMgr::cleanup() {
    hkContactMgrInterface* self = this;
    __asm__("" : "+r"(self));   // the original tests `this` for NULL (delete)
    delete self;
}

// A new point (at most 251): the first one adds the constraint to the world;
// the constraint stores the point (its properties: friction and restitution
// from the entities of the bodies' root collidables); the added event; a
// point the listeners reject (status 1) is removed again (0xFFFF); else the
// solver properties from the projected velocity and the inverse masses. x87
// arithmetic as the original.
// The test: the bodies 0x40000100 / 0x40100100 (parents 0x40000200 / none),
// whose root owners are the entities 0x41200100 / 0x41200200 (frictions,
// restitutions, motions with inverse masses); the point 0x40300100; the
// constraint's new point 0x40500100 and properties 0x40600100 (written by the
// stubbed 0x001B62F0); the event's status written by the world's callback.
// PON_FIXTURE sc: poke=0x4F000108:0x40800100 poke=0x4F0001A4:{0|1|250|251}
// PON_FIXTURE sc: poke=0x4000010C:{0x40000200|0} poke=0x4000020C:0 poke=0x40000220:0x41200100 poke=0x40000120:0x41200100
// PON_FIXTURE sc: poke=0x4010010C:{0|0x40100200} poke=0x4010020C:0 poke=0x40100220:0x41200200 poke=0x40100120:0x41200200
// PON_FIXTURE sc: poke=0x4120014C:{0x3F000000|0x3F800000|0} poke=0x41200150:{0x3E800000|0x3F000000}
// PON_FIXTURE sc: poke=0x4120024C:{0x3F400000|0x3DCCCCCD} poke=0x41200250:{0|0x3F800000|0x3E99999A}
// PON_FIXTURE sc: poke=0x4140012C:{0x3F800000|0|0x3D800000} poke=0x4140022C:{0|0x3E000000|0x3F800000}
// PON_FIXTURE sc: poke=0x40200130:{0x3C888889|0x3D088889}
// PON_FIXTURE sc: out=0x001B62F0:0@0:{0x40500100} out=0x001B62F0:1@0:{0x40600100} stub=0x001B62F0:{3|0x12340005|0}
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,0x40200100,0x40300100 ret=int16 use=rm use=ad use=sc
// PON_TEST: out=0x001B21E0:1@0x20:{0|1|1|2} poke=0x4F000100:0x002B3080
// PON_TEST: deref=0x001B21E0:1:2 deref=0x001B21E0:1@4:12 deref=0x001B21E0:1@0x14:16
PON_FUNC(0x001B2AA0) u16 hkSimpleConstraintContactMgr::addContactPoint(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput& input,
                                                                       const hkContactPoint& point) {
    if (m_constraint.m_properties.m_size > 250)
        return 0xFFFF;
    hkEntity* entityA = hkRootEntity(&bodyA);
    hkEntity* entityB = hkRootEntity(&bodyB);
    if (m_constraint.m_properties.m_size == 0)
        m_world->addConstraint(constraint());
    hkContactPoint* cp;
    hkContactPointPropertiesView* props;
    u32 id = hkContactConstraint_newContactPoint_001B62F0(&m_constraint, &cp, (void**)&props);
    f32 projected = hkProjectedVelocity(entityA, entityB, point);
    hkEntity* rootA = hkRootEntity(&bodyA);
    hkEntity* rootB = hkRootEntity(&bodyB);
    props->m_friction = (f32)hkFsqrt((x87)rootB->m_friction * rootA->m_friction);
    props->m_restitution = (f32)hkFsqrt((x87)rootB->m_restitution * rootA->m_restitution);
    cp->m_position = point.m_position;
    cp->m_separatingNormal = point.m_separatingNormal;
    cp->m_position.m_quad[3] = point.m_position.m_quad[3];
    hkContactPointAddedEventView event;
    event.m_contactPointId = (u16)id;
    event.m_contactMgr = this;
    event.m_bodyA = &bodyA;
    event.m_bodyB = &bodyB;
    event.m_contactPoint = cp;
    event.m_contactPointProperties = props;
    event.m_projectedVelocity = projected;
    event.m_status = 0;
    hkWorldCallbackUtil_fireContactPointAdded_001B21E0(m_world, &event);
    if (entityA->m_collisionListeners.m_size != 0)
        hkEntityCallbackUtil_fireContactPointAdded_001AFC00(entityA, &event);
    if (entityB->m_collisionListeners.m_size != 0)
        hkEntityCallbackUtil_fireContactPointAdded_001AFC00(entityB, &event);
    if (event.m_status == 1) {
        removeContactPoint(id);
        return 0xFFFF;
    }
    x87 v = (x87)props->m_restitution * ((const f32*)&input)[12] * projected * g_hkRestitutionVelocityFactor_00283CE4;
    props->m_04 = (f32)v;
    props->m_14 = (f32)(v + point.m_position.m_quad[3]);
    x87 inverse = (x87)g_hkOneF_0027ECD0 / ((x87)entityB->m_motion->m_inertiaAndMassInv.m_quad[3] +
                                          entityA->m_motion->m_inertiaAndMassInv.m_quad[3] +
                                          g_hkContactMassEpsilon_002B3074);
    props->m_00 = (f32)(inverse * ((x87)props->m_restitution + g_hkOneF_0027ECD0) * projected *
                        g_hkContactImpulseFactor_002828DC);
    return (u16)id;
}

// The point is removed (the removal event first); without points left the
// constraint leaves the world (the world's lock flag cleared meanwhile, so
// the removal is not deferred).
// PON_TEST: conv=thiscall args=int ret=void poke=0x4F000108:0x40800100 poke=0x4F00012C:0x41200100 poke=0x4F000130:0x41200200
// PON_TEST: poke=0x41200164:{0|1|2} poke=0x41200264:{1|0|3} poke=0x4F0001A4:{0|1|0|3} poke=0x4080022C:{0|1|0x80}
// PON_TEST: deref=0x001B2270:1:2 deref=0x001B2270:1@4:12 deref=0x001AFC70:1:2 deref=0x001AFC70:1@4:12
// PON_TEST: deref=0x001A7010:*0x4080022C:1
PON_FUNC(0x001B2CF0) void hkSimpleConstraintContactMgr::removeContactPoint(u32 id) {
    hkFireContactPointRemoved(this, m_world, *(hkEntity**)&m_constraint.m_00[0xC], *(hkEntity**)&m_constraint.m_00[0x10],
                              (u16)id);
    hkContactConstraint_freeContactPoint_001B6100(&m_constraint, id);
    if (m_constraint.m_properties.m_size == 0) {
        s8 locked = (s8)m_world->m_locked;
        m_world->m_locked = 0;
        hkBool result;
        m_world->removeConstraint(&result, constraint());
        m_world->m_locked = (u8)locked;
    }
}

// The agent's points are copied into the constraint's (by their ids); the
// process event every n-th step.
// The test: 0-3 points at 0x40400100 (ids 0-2) through the output's array
// 0x40500100; the constraint's id map 0x40100100 and points 0x40200100.
// 0x001B2E59 is alignment padding after the jmp at 0x001B2E57 (no jump targets it).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,0x40300100 ret=void use=rm use=pr poke=0x4F00010C:{1|2|0|5}
// PON_TEST: dead=0x001B2E59-0x001B2E5F poke=0x40300100:0x40500100 poke=0x40500100:0x40400100 poke=0x40500104:{0|1|3}
// PON_TEST: poke=0x40400120:{0|2} poke=0x40400150:1 poke=0x40400180:{2|0}
// PON_TEST: poke=0x40400100:0x11 poke=0x4040011C:0x12 poke=0x40400130:0x21 poke=0x4040014C:0x22 poke=0x40400160:0x31
// PON_TEST: poke=0x4F000130:0x40100100 poke=0x40100100:{0x00020100|0x00000102} poke=0x4F000144:0x40200100
// PON_TEST: deref=0x001B2300:1:16 deref=0x001AFCE0:1:16
PON_FUNC(0x001B2E40) void hkSimpleConstraintContactMgr::processContact(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput& input,
                                                                       hkProcessCollisionOutput& output) {
    const hkArray<hkProcessCdPoint>* points = output.m_contactPoints;
    const hkProcessCdPoint* p = points->m_data;
    for (int i = points->m_size - 1; i >= 0; i--, p++) {
        hkContactPoint& cp = m_constraint.m_points.m_data[m_constraint.m_idToIndex.m_data[p->m_contactPointId]];
        cp.m_position = p->m_contact.m_position;
        cp.m_separatingNormal = p->m_contact.m_separatingNormal;
    }
    hkFireContactProcess(this, m_processCallbackDelay, bodyA, bodyB, output);
}

// The contact constraint's destructor: its three arrays, then hkConstraint's
// (no vftable store of its own).
// PON_TEST: conv=thiscall ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000198:{0x80000004|4|0} poke=0x4F00013C:{0x80000002|3} poke=0x4F000128:{0x80000008|0|8}
PON_FUNC(0x001B2FC0) void __thiscall hkContactConstraint_destruct_001B2FC0(hkContactConstraintView* constraint) {
    hkArray_free(constraint->m_properties);
    hkArray_free(constraint->m_points);
    hkArray_free(constraint->m_idToIndex);
    ((hkConstraint*)constraint)->hkConstraint::~hkConstraint();
}

// The constraint leaves the world first if it still has points.
// PON_TEST: conv=thiscall ret=void poke=0x4F000108:0x40800100 poke=0x4F0001A4:{0|1|3}
PON_FUNC(0x001B3080) hkSimpleConstraintContactMgr::~hkSimpleConstraintContactMgr() {
    if (m_constraint.m_properties.m_size != 0) {
        hkBool result;
        m_world->removeConstraint(&result, constraint());
    }
    hkContactConstraint_destruct_001B2FC0(&m_constraint);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x001B3100) hkSimpleConstraintContactMgr::hkSimpleConstraintContactMgr(hkWorld* world, hkEntity* entityA,
                                                                                hkEntity* entityB) {
    hkContactConstraint_construct_001B6470(&m_constraint);
    m_world = world;
    constraint()->setBodyA((hkRigidBody*)entityA);
    constraint()->setBodyB((hkRigidBody*)entityB);
    m_processCallbackDelay = 1;
}

// ---- its factory (quality 1) ---------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001B2F10) hkContactMgrFactory1::hkContactMgrFactory1(hkWorld* world) {
    m_world = world;
}

// A simple constraint manager for the two bodies' owners (0x120 bytes, memory
// class 0x1D; no NULL test).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=pr poke=0x4F000108:0x40800100
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
PON_FUNC(0x001B31B0) void* hkContactMgrFactory1::createContactMgr(const void* bodyA, const void* bodyB, const void* input) {
    hkEntity* entityB = (hkEntity*)((const hkCollidable*)bodyB)->m_owner;
    hkEntity* entityA = (hkEntity*)((const hkCollidable*)bodyA)->m_owner;
    return new hkSimpleConstraintContactMgr(m_world, entityA, entityB);
}

// ---- the world's backstepping query (+0x250 object, vftable 0x002B1E9C, slot 1) -------------------------
// Pairs with a fixed or keyframed (motion type 6) entity are backstepped
// (hkSimulationIsland::addCollisionPair).
// PON_TEST: conv=thiscall args=ptr,0x40100100,0x40200100 ret=ptr poke=0x40100120:0x41200100 poke=0x40200120:0x41200200
// PON_TEST: poke=0x41200140:{0|1|0} poke=0x41200240:{0|0|1} poke=0x4120013C:0x41400100 poke=0x4120023C:0x41400200
// PON_TEST: poke=0x41400100:0x002B32A8 poke=0x41400200:0x002B32A8 stub=0x0019A0A0:{1|6|5}
PON_FUNC(0x001B3220) hkBool* __thiscall hkWorldObject250_needsBackstepping_001B3220(const void* self, hkBool* result,
                                                                                   const hkCollidable* a,
                                                                                   const hkCollidable* b) {
    hkEntity* entityA = (hkEntity*)a->m_owner;
    hkEntity* entityB = (hkEntity*)b->m_owner;
    if (entityA->m_fixed || entityB->m_fixed || entityA->m_motion->getType() == 6 ||
        entityB->m_motion->getType() == 6) {
        result->m_bool = 1;
        return result;
    }
    result->m_bool = 0;
    return result;
}

// ---- construction infos and class descriptions (inline, emitted out of line here) ----------------------
// hkConstraint's construction info: no bodies, no user data
// (havok/hkdynamics/constraint/hkConstraints.h).
struct hkConstraintCinfoHead {
    hkConstraintCinfoHead();   // 0x001B3270
    void* m_bodyA;
    void* m_bodyB;
    void* m_userData;
};
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001B3270) hkConstraintCinfoHead::hkConstraintCinfoHead() {
    m_bodyA = 0;
    m_bodyB = 0;
    m_userData = 0;
}

// The rigid constraints' construction info (the ragdoll's and the limited
// hinge's call it): the head only.
struct hkRigidConstraintCinfoHead : public hkConstraintCinfoHead {
    hkRigidConstraintCinfoHead();   // 0x001B32F0
};
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001B32F0) hkRigidConstraintCinfoHead::hkRigidConstraintCinfoHead() {
}

// hkPhantom's construction info: the world object's (hkAabbPhantomCinfo's
// constructor calls it).
struct hkPhantomCinfoHead : public hkWorldObjectCinfo {
    hkPhantomCinfoHead();   // 0x001B32A0
};
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001B32A0) hkPhantomCinfoHead::hkPhantomCinfoHead() {
}

// hkShapePhantom's: the phantom's, then the identity transform (+0x20).
struct hkShapePhantomCinfoHead : public hkPhantomCinfoHead {
    hkShapePhantomCinfoHead();   // 0x001B32C0
    u8 m_18[0x20 - 0x18];
    hkTransform m_transform;     // 0x20
};
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001B32C0) hkShapePhantomCinfoHead::hkShapePhantomCinfoHead() {
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    m_transform.m_rotation[0].m_quad = zero;
    m_transform.m_rotation[1].m_quad = zero;
    m_transform.m_rotation[2].m_quad = zero;
    m_transform.m_rotation[0].m_quad[0] = 1.0f;
    m_transform.m_rotation[1].m_quad[1] = 1.0f;
    m_transform.m_rotation[2].m_quad[2] = 1.0f;
    m_transform.m_translation.m_quad = zero;
}

// getClassType (slot 3) of the abstract hkConstraint (vftable 0x002B21F8),
// hkPhantom (0x002B2030) and hkShapePhantom (0x002B2110).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001B3280) const hkClass* __thiscall hkConstraint_getClassType_001B3280(const void* self) {
    return &g_hkConstraintClass_0037B66C;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001B3290) const hkClass* __thiscall hkPhantom_getClassType_001B3290(const void* self) {
    return &g_hkPhantomClass_0037B694;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001B32B0) const hkClass* __thiscall hkShapePhantom_getClassType_001B32B0(const void* self) {
    return &g_hkShapePhantomClass_0037B6BC;
}
