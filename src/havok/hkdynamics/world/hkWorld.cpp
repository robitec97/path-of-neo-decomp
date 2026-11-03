// hkWorld.cpp - Havok dynamics library: the world (0x001A6080-0x001AB9CF).
//
// One object file: its .rdata (0x002B1AB4-0x002B1FFF) holds hkRigidBody's
// class description data, the vftables of hkWorldObject (0x002B1E1C), hkEntity
// (0x002B1E30) and the world's helper classes, the monitor timer names
// ("LtSimulate", "TtIntegrate", ...), the source path ".\world\hkWorld.cpp"
// (the version check of the constructor 0x001AA8A0) and the world's own vftable
// (0x002B1FB8). The code starts with hkRigidBody's cinfo functions and
// hkEntity / hkWorldObject methods (inline in Havok's headers, emitted out of
// line here), then the world's methods; it ends with hkWorldObject's property
// methods (0x001AB740-0x001AB9CF). hkUnaryAction's object follows (0x001AB9D0).
// The directory follows the path string (relative to the library root).
#define HK_EMIT_WORLD_COPIES
#include "havok/hkdynamics/hkdynamics.h"

// ---- hkRigidBody's cinfo functions (hkClass function table 0x002B1C08) ----------------------
// getCinfoFunc: the body's construction info.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001A6080) void hkRigidBody_getCinfoFunc(const void* object, void* info) {
    ((const hkRigidBody*)object)->getCinfo(*(hkRigidBodyCinfo*)info);
}

// updateFromCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001A6090) void hkRigidBody_updateFromCinfoFunc(void* object, const void* info) {
    ((hkRigidBody*)object)->updateFromCinfo(*(const hkRigidBodyCinfo*)info);
}

// Slot 3: the class description (hkClass "hkRigidBody", 0x0037B464).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001A60A0) const hkClass* hkRigidBody::getClassType() {
    return &g_hkRigidBodyClass_0037B464;
}

// createFunc: a new body (memory class 0x28, 0xA0 bytes).
// PON_TEST: args=ptr ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
PON_FUNC(0x001A60B0) void* hkRigidBody_createFunc(const void* info) {
    return new hkRigidBody(info);
}

// The defaults: identity orientation and inertia, mass 1, damping 0 / 0.05,
// friction 0.5, restitution 0.4, MOTION_DYNAMIC (1), DEACTIVATOR_SPATIAL (2).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001A6110) hkRigidBodyCinfo::hkRigidBodyCinfo() {
    hkRigidBodyCinfoFields& f = hkFields(*this);
    new (&f) hkEntityCinfo;
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    f.m_position.m_quad = zero;
    f.m_rotation.m_vec.m_quad = zero;
    f.m_rotation.m_vec.m_quad[3] = 1.0f;
    f.m_linearVelocity.m_quad = zero;
    f.m_angularVelocity.m_quad = zero;
    f.m_inertiaTensor.m_col[0].m_quad = zero;
    f.m_inertiaTensor.m_col[1].m_quad = zero;
    f.m_inertiaTensor.m_col[2].m_quad = zero;
    f.m_inertiaTensor(0, 0) = 1.0f;
    f.m_inertiaTensor(1, 1) = 1.0f;
    f.m_inertiaTensor(2, 2) = 1.0f;
    f.m_mass = 1.0f;
    f.m_centerOfMass.m_quad = zero;
    f.m_linearDamping = 0.0f;
    f.m_angularDamping = 0.05f;
    f.m_friction = 0.5f;
    f.m_restitution = 0.4f;
    f.m_motionType = 1;
    f.m_rigidBodyDeactivatorType = 2;
}

// initCinfoFunc: constructs the info in place (MSVC tests the pointer).
// PON_TEST: args={0|ptr} ret=void
PON_FUNC(0x001A61A0) void hkRigidBody_initCinfoFunc(void* info) {
    if (info != NULL)
        new (info) hkRigidBodyCinfo;
}

// destroyCinfoFunc (shared by the world-object classes' tables): the
// world-object info's destructor, through the game's 5-byte jump to it.
// PON_TEST: args=ptr ret=void
PON_FUNC(0x001A61E0) void hkWorldObject_destroyCinfoFunc(void* info) {
    hkWorldObjectCinfo_destroy_000FED71((hkWorldObjectCinfo*)info);
}

// ---- hkEntity ---------------------------------------------------------------------------------
// Whether the entity's island is active (no island: not active).
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000144:{0|0x40100100} poke=0x40100129:{0|1|2}
PON_FUNC(0x001A61F0) hkBool* hkEntity::isActive_001A61F0(hkBool* result) const {
    if (m_island == NULL) {
        result->m_bool = false;
        return result;
    }
    result->m_bool = m_island->m_isActive;
    return result;
}

// In a world: activates the entity's island unless it is active or the fixed
// island (storage index -1).
// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|0x40200100} poke=0x4F000144:0x40100100
// PON_TEST: poke=0x40100129:{0|1} poke=0x40100124:{0xFFFFFFFF|0|3}
PON_FUNC(0x001A6210) void hkEntity::activate_001A6210() {
    if (m_world != NULL) {
        m_world->removeFromDeactivationList(this);
        if (!m_island->m_isActive && m_island->m_storageIndex != -1)
            m_world->activateIsland_001A72B0(m_island);
    }
}

// In a world: queues an active island (not the fixed one) for deactivation.
// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|0x40200100} poke=0x4F000144:0x40100100
// PON_TEST: poke=0x40100129:{0|1} poke=0x40100124:{0xFFFFFFFF|0|3}
PON_FUNC(0x001A6240) void hkEntity::requestDeactivation() {
    if (m_world != NULL && m_island->m_isActive && m_island->m_storageIndex != -1)
        m_world->addToDeactivationList(this);
}

// Clears the action's slot (not found: the slot before the array, as the
// original); the world removes the null slots later.
// PON_TEST: conv=thiscall args={0x40200100|0x40200200|0x40200300} ret=void
// PON_TEST: poke=0x4F000194:0x40300100 poke=0x4F000198:{0|1|3}
// PON_TEST: poke=0x40300100:{0x40200100|0} poke=0x40300104:{0x40200200|0} poke=0x40300108:0x40200300
// PON_TEST: poke=0x4F000108:{0|0x40400100}
PON_FUNC(0x001A6270) void hkEntity::removeAction(hkAction* action) {
    m_actions.m_data[hkArray_indexOf(m_actions, action)] = NULL;
    if (m_world != NULL)
        m_world->addToCleanUpList(this);
}

// The same for a constraint.
// PON_TEST: conv=thiscall args={0x40200100|0x40200200|0x40200300} ret=void
// PON_TEST: poke=0x4F000188:0x40300100 poke=0x4F00018C:{0|1|3}
// PON_TEST: poke=0x40300100:{0x40200100|0} poke=0x40300104:{0x40200200|0} poke=0x40300108:0x40200300
// PON_TEST: poke=0x4F000108:{0|0x40400100}
PON_FUNC(0x001A62C0) void hkEntity::removeConstraint(hkConstraint* constraint) {
    m_constraints.m_data[hkArray_indexOf(m_constraints, constraint)] = NULL;
    if (m_world != NULL)
        m_world->addToCleanUpList(this);
}

// Clears the listener's slot.
// PON_TEST: conv=thiscall args={0x40200100|0x40200200|0x40200300} ret=void
// PON_TEST: poke=0x4F000170:0x40300100 poke=0x4F000174:{0|1|3}
// PON_TEST: poke=0x40300100:{0x40200100|0} poke=0x40300104:{0x40200200|0} poke=0x40300108:0x40200300
PON_FUNC(0x001A6310) void hkEntity::removeActivationListener(void* listener) {
    m_activationListeners.m_data[hkArray_indexOf(m_activationListeners, listener)] = NULL;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001A6350) void hkEntity::getCinfo(hkEntityCinfo& info) const {
    hkWorldObject::getCinfo(info);
    info.m_collisionResponse = m_collisionResponse;
    info.m_processContactCallbackDelay = m_processContactCallbackDelay;
}

// PON_FIXTURE push: poke=0x4F000194:0x40300100 poke=0x4F000198:{0|1|3} poke=0x4F00019C:{1|3|4|0x80000003}
// PON_TEST: conv=thiscall args=ptr ret=void use=push
PON_FUNC(0x001A6380) void hkEntity::addAction(hkAction* action) {
    hkArray_pushBack(m_actions, action);
}

// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F000188:0x40300100 poke=0x4F00018C:{0|1|3} poke=0x4F000190:{1|3|4|0x80000003}
PON_FUNC(0x001A63C0) void hkEntity::addConstraint(hkConstraint* constraint) {
    hkArray_pushBack(m_constraints, constraint);
}

// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F000170:0x40300100 poke=0x4F000174:{0|1|3} poke=0x4F000178:{1|3|4|0x80000003}
PON_FUNC(0x001A6400) void hkEntity::addActivationListener(void* listener) {
    hkArray_pushBack(m_activationListeners, listener);
}

// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F000160:0x40300100 poke=0x4F000164:{0|1|3} poke=0x4F000168:{1|3|4|0x80000001}
PON_FUNC(0x001A6440) void hkEntity::addCollisionListener(void* listener) {
    hkArray_pushBack(m_collisionListeners, listener);
}

// ---- hkWorldObject's destructor ----------------------------------------------------------------
// Releases the shape and frees the properties array.
// PON_TEST: conv=thiscall ret=void poke=0x4F00010C:{0|0x40100100} poke=0x40100100:0x0029F0B0
// PON_TEST: poke=0x40100106:{1|2} poke=0x4F000138:{4|0x80000004|0} poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
PON_FUNC(0x001A6480) hkWorldObject::~hkWorldObject() {
    if (m_collidable.m_shape != NULL)
        m_collidable.m_shape->removeReference();
    hkArray_free(m_properties);
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001A6510) void hkEntity::setFromCinfo(const hkEntityCinfo& info) {
    hkWorldObject::setFromCinfo(info);
    m_collisionResponse = info.m_collisionResponse;
    m_processContactCallbackDelay = info.m_processContactCallbackDelay;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001A6570) hkEntity::hkEntity(const hkEntityCinfo& info) : hkWorldObject(info) {
    m_friction = 0.5f;
    m_restitution = 0.4f;
    m_collisionListeners.m_capacityAndFlags = (s32)0x80000001;
    m_collisionListeners.m_data = &m_collisionListenerStorage;
    m_collisionListeners.m_size = 0;
    hkArray_init(m_activationListeners);
    hkArray_init(m_entityListeners);
    hkArray_init(m_constraints);
    hkArray_init(m_actions);
    m_collidable.m_owner = this;
    m_island = NULL;
    m_fixed = 0;
    m_collisionResponse = info.m_collisionResponse;
    m_054 = 0;
    m_processContactCallbackDelay = info.m_processContactCallbackDelay;
    m_058 = -1;
}

// Tells the entity listeners, releases the deactivator (+0x54) and frees the
// arrays (in reverse order of declaration).
// PON_TEST: conv=thiscall ret=void poke=0x4F000154:{0|0x40100100} poke=0x40100100:0x0029F0B0 poke=0x40100106:{1|2}
// PON_TEST: poke=0x4F00019C:{4|0x80000004} poke=0x4F000190:{2|0x80000000} poke=0x4F000184:{0|1} poke=0x4F000178:{3|0x80000000}
// PON_TEST: poke=0x4F000168:{0x80000001|8} poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
PON_FUNC(0x001A6610) hkEntity::~hkEntity() {
    hkEntityCallbackUtil_fireEntityDeleted_001AFAE0(this);
    if (m_054 != 0)
        ((hkReferencedObject*)m_054)->removeReference();
    hkArray_free(m_actions);
    hkArray_free(m_constraints);
    hkArray_free(m_entityListeners);
    hkArray_free(m_activationListeners);
    hkArray_free(m_collisionListeners);
}

// ---- the world's ray caster base ------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001A6830) hkBroadPhaseCastCollector::~hkBroadPhaseCastCollector() {
    ;
}

// ---- world accessors and the construction info -------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001A6860) hkRigidBody* hkWorld::getFixedRigidBody() {
    return m_fixedRigidBody;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001A6870) void* hkWorld::getC0() {
    return m_C0;
}

// The construction info of the world (the agent configuration through the
// collision input; the incremental penetration is stored as a multiple of the
// allowed depth, divided on the x87 stack).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F0001CC:0x40200100 poke=0x4020010C:0x40300100
// PON_TEST: poke=0x4F000344:{0x3F800000|0x3F8CCCCD|0|0x40400000} poke=0x4F000348:{0x3E4CCCCD|0x3F3504F3|0x7FC00000}
PON_FUNC(0x001A6880) void hkWorld::getCinfo(hkWorldCinfo& info) const {
    info.m_gravity = m_gravity;
    info.m_enableSimulationIslands = m_enableSimulationIslands;
    info.m_broadPhaseMin = m_broadPhaseMin;
    info.m_broadPhaseMax = m_broadPhaseMax;
    info.m_broadPhaseQuerySize = m_broadPhaseQuerySize;
    info.m_broadPhaseNumMarkers = m_broadPhaseNumMarkers;
    info.m_solverTau = m_solverTau;
    info.m_solverDamp = m_solverDamp;
    info.m_solverIterations = m_solverIterations;
    info.m_collisionTolerance = m_collisionInput->m_tolerance;
    info.m_convexManifoldWeldTolerance = m_collisionInput->m_config->m_convexManifoldWeldTolerance;
    info.m_convexManifoldDriftTolerance = m_collisionInput->m_config->m_convexManifoldDriftTolerance;
    info.m_convexWelderCullingPlaneTolerance = m_collisionInput->m_config->m_convexWelderCullingPlaneTolerance;
    info.m_useTims = m_collisionInput->m_config->m_useTims;
    info.m_boxBoxUseAggresiveCompletion = m_collisionInput->m_config->m_boxBoxUseAggresiveCompletion;
    info.m_iterativeLinearCastEarlyOutDistance = m_collisionInput->m_config->m_iterativeLinearCastEarlyOutDistance;
    info.m_iterativeLinearCastMaxIterations = m_collisionInput->m_config->m_iterativeLinearCastMaxIterations;
    info.m_enableBackstepping = m_enableBackstepping;
    info.m_cullPenetratingPoints = m_cullPenetratingPoints;
    info.m_backstepAllowPenetrationDepth = m_backstepAllowPenetrationDepth;
    info.m_backstepIncrementalPenetration =
        (f32)((x87)m_backstepIncrementalPenetration / m_backstepAllowPenetrationDepth);
    info.m_minimumDivisibleDeltaTime = m_minimumDivisibleDeltaTime;
    info.m_enableDeactivation = m_enableDeactivation;
    info.m_highFrequencyDeactivationPeriod = m_highFrequencyDeactivationPeriod;
    info.m_lowFrequencyDeactivationPeriod = m_lowFrequencyDeactivationPeriod;
}

// Gravity, the solver parameters (tau / 2 and 1 / iterations on the x87 stack)
// and the deactivation periods.
// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x40000144:{0x3F800000|0x3F8CCCCD|0x3F19999A|0x7FC00000} poke=0x4000014C:{1|3|4|7|0|0xFFFFFFFF}
PON_FUNC(0x001A69B0) void hkWorld::updateFromCinfo(const hkWorldCinfo& info) {
    m_gravity = info.m_gravity;
    m_solverTau = info.m_solverTau;
    m_solverDamp = info.m_solverDamp;
    m_solverTauHalf = (f32)((x87)info.m_solverTau * 0.5f);
    m_solverIterations = info.m_solverIterations;
    f32 inv = (f32)(1.0f / (x87)info.m_solverIterations);
    m_invSolverIterations = inv;
    m_invSolverIterations2 = inv;
    m_1A8 = m_178;
    m_highFrequencyDeactivationPeriod = info.m_highFrequencyDeactivationPeriod;
    m_lowFrequencyDeactivationPeriod = info.m_lowFrequencyDeactivationPeriod;
}

// ---- actions and listeners ---------------------------------------------------------------------
// Tells the listeners, takes the action out of its island and releases the
// world's reference.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x40000100:0x0029EAA8 poke=0x40000106:{1|2}
PON_FUNC(0x001A6A50) void hkWorld::removeAction_001A6A50(hkAction* action) {
    hkWorldCallbackUtil_fireActionRemoved_001B1ED0(this, action);
    ((hkSimulationIsland*)action->m_10)->removeAction(action);
    action->m_world = NULL;
    action->removeReference();
}

// Clears the listener's slot (not found: the slot before the array).
// PON_TEST: conv=thiscall args={0x40200100|0x40200200|0x40200300} ret=void
// PON_TEST: poke=0x4F000184:0x40300100 poke=0x4F000188:{0|1|3}
// PON_TEST: poke=0x40300100:{0x40200100|0} poke=0x40300104:{0x40200200|0} poke=0x40300108:0x40200300
PON_FUNC(0x001A6A90) void hkWorld::removeWorldPostSimulationListener(hkWorldPostSimulationListener* listener) {
    m_worldPostSimulationListeners.m_data[hkArray_indexOf(m_worldPostSimulationListeners, listener)] = NULL;
}

// PON_TEST: conv=thiscall args={0x40200100|0x40200200|0x40200300} ret=void
// PON_TEST: poke=0x4F00016C:0x40300100 poke=0x4F000170:{0|1|3}
// PON_TEST: poke=0x40300100:{0x40200100|0} poke=0x40300104:{0x40200200|0} poke=0x40300108:0x40200300
PON_FUNC(0x001A6AE0) void hkWorld::removeWorldDeletionListener_001A6AE0(hkWorldDeletionListener* listener) {
    m_worldDeletionListeners.m_data[hkArray_indexOf(m_worldDeletionListeners, listener)] = NULL;
}

// ---- the backstepping listener --------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001A6B20) hkBacksteppingCollisionListener::hkBacksteppingCollisionListener() {
}

// Rejects a new contact point closer than m_10 (NaN keeps it).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x40000114:0x40100100
// PON_TEST: poke=0x4010010C:{0x3F800000|0x3F000000|0xBF800000|0x7FC00000} poke=0x4F000110:{0x3F000000|0x3F800000|0x7FC00000}
PON_FUNC(0x001A6B40) void hkBacksteppingCollisionListener::contactPointAddedCallback(hkContactPointAddedEvent& event) {
    if (event.m_contact->m_position.m_quad[3] < m_10) {
        m_0C = 0;
        event.m_status = 1;
    }
}

// Removes every entry of the entity from the deactivation list (each releases
// the reference the list held). The inner search cannot fail (the entity was
// just found at index i < size, with no call in between): its `or edx, -1`
// (0x001A6BBC) is dead.
// PON_TEST: conv=thiscall args={0x40200100|0x40200200} ret=void dead=0x001A6BBC-0x001A6BBE
// PON_TEST: poke=0x4F000208:0x40300100 poke=0x4F00020C:{0|1|2|3}
// PON_TEST: poke=0x40300100:{0x40200100|0x40200200} poke=0x40300104:{0x40200100|0x40200200} poke=0x40300108:0x40200100
// PON_TEST: poke=0x40200100:0x0029EA34 poke=0x40200106:{1|2|3} poke=0x40200200:0x0029EA34 poke=0x40200206:{1|2}
PON_FUNC(0x001A6B70) void hkWorld::removeFromDeactivationList(hkEntity* entity) {
    for (int i = 0; i < m_entitiesToDeactivate.m_size; i++) {
        if (m_entitiesToDeactivate.m_data[i] == entity) {
            hkArray_removeAt(m_entitiesToDeactivate, hkArray_indexOf(m_entitiesToDeactivate, entity));
            entity->removeReference();
        }
    }
}

// Casts a ray through the broad phase with the world's ray caster (a local
// whose destructor reduces to nothing: the original calls none; the union
// keeps clang from calling the out-of-line base destructor).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void deref=0x00206C80:ecx@0x34:4 deref=0x00206C80:ecx@0:4
PON_FUNC(0x001A6C20) void hkWorld::castRay(const hkWorldRayCastInput& input, hkWorldRayCastOutput& output) {
    union Local {
        hkWorldRayCaster caster;
        Local() : caster() {}
        ~Local() {}
    } local;
    local.caster.castRay(m_broadPhase, input, m_collisionFilter, 0, output);
}

// Inserts the elements of src at index (the tail moves up, both copies run
// backwards).
// PON_TEST: conv=thiscall args={0|1|2},ptr ret=void
// PON_TEST: poke=0x4F000100:0x40200100 poke=0x4F000104:{2|3} poke=0x4F000108:{2|4|5|8|0x80000006}
// PON_TEST: poke=0x40100100:0x40300100 poke=0x40100104:{0|1|3}
PON_FUNC(0x001A6C80) void __thiscall hkArray_insertAt_001A6C80(hkArray<void*>* a, int index, const hkArray<void*>* src) {
    int n = src->m_size;
    int newSize = a->m_size + n;
    int numToMove = a->m_size - index;
    int cap = a->m_capacityAndFlags & 0x7FFFFFFF;
    if (cap < newSize) {
        cap += cap;
        if (newSize >= cap)
            cap = newSize;
        hkArrayUtil::reserve(a, cap, 4);
    }
    void** from = a->m_data + index;
    void** to = a->m_data + index + n;
    for (int i = numToMove - 1; i >= 0; i--)
        to[i] = from[i];
    void* const* s = src->m_data;
    void** d = a->m_data + index;
    for (int i = n - 1; i >= 0; i--)
        d[i] = s[i];
    a->m_size = newSize;
}

// ---- the null contact manager factory (quality 3) ---------------------------------------------
// The null contact manager keeps no point (id 0).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=int16
PON_FUNC(0x001A6A20) u16 hkNullContactMgr::addContactPoint(const void*, const void*, const void*, void*) {
    return 0;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x001A6D50) void* hkNullContactMgrFactory::createContactMgr(const void*, const void*, const void*) {
    return &m_contactMgr;
}

// The member's and the base's destructors reduce to hkBaseObject's vftable.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001A6D90) hkNullContactMgrFactory::~hkNullContactMgrFactory() {
    ;
}

// Gives the dispatcher a contact manager factory for qualities 1, 2 and 3 and
// drops the references taken here.
// PON_TEST: conv=thiscall ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: stub=0x00182EE0:0x4E200100/0x4E200200/0x4E200300 execute=0x001B2F10 execute=0x001B2A20
// PON_TEST: poke=0x4E200100:0x002B3078 poke=0x4E200200:0x002B306C
PON_FUNC(0x001A6DA0) void hkWorld::setContactMgrFactories() {
    hkContactMgrFactory* f1 = new hkContactMgrFactory1(this);
    hkContactMgrFactory* f2 = new hkContactMgrFactory2(this);
    hkContactMgrFactory* f3 = new hkNullContactMgrFactory;
    hkCollisionDispatcher* dispatcher = m_collisionDispatcher;
    hkCollisionDispatcher_setContactMgrFactory_00197640(dispatcher, f1, 1);
    hkCollisionDispatcher_setContactMgrFactory_00197640(dispatcher, f2, 2);
    hkCollisionDispatcher_setContactMgrFactory_00197640(dispatcher, f3, 3);
    f1->removeReference();
    f2->removeReference();
    f3->removeReference();
}

// Puts a new entity into an island: the fixed island for fixed entities, a new
// island each with simulation islands enabled, else the single active island
// (created on first use).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x40000140:{0|1} poke=0x4F00033C:{0|1}
// PON_TEST: poke=0x4F00010C:{0|0|1|3} poke=0x4F000110:{0|1|3|4|0x80000003} poke=0x4F000108:0x40300100 poke=0x40300100:0x40400100
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
PON_FUNC(0x001A6EC0) void hkWorld::addEntityToIsland(hkEntity* entity) {
    entity->m_world = this;
    if (entity->m_fixed) {
        m_fixedIsland->addEntity(entity);
        return;
    }
    if (m_enableSimulationIslands) {
        hkSimulationIsland* island = new hkSimulationIsland(this);
        island->m_storageIndex = m_activeSimulationIslands.m_size;
        island->addEntity(entity);
        hkArray_pushBack(m_activeSimulationIslands, island);
        return;
    }
    if (m_activeSimulationIslands.m_size == 0) {
        hkSimulationIsland* island = new hkSimulationIsland(this);
        island->m_storageIndex = m_activeSimulationIslands.m_size;
        hkArray_pushBack(m_activeSimulationIslands, island);
    }
    m_activeSimulationIslands.m_data[0]->addEntity(entity);
}

// Removes a constraint from its island (the first body's, unless that is the
// fixed island); while the world is locked the removal is deferred (the list
// holds a reference) and the result is false.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr poke=0x4F00022C:{0|1|2}
// PON_TEST: poke=0x4F0001FC:0x40300100 poke=0x4F000200:{0|1|3} poke=0x4F000204:{1|3|4|0x80000003}
// PON_TEST: poke=0x4010010C:0x40400100 poke=0x40100110:0x40500100 poke=0x40400144:0x40600100 poke=0x40500144:0x40700100
// PON_TEST: poke=0x40600124:{0xFFFFFFFF|0|2} poke=0x40600100:0x002B2FDC poke=0x40700100:0x002B2FDC
PON_FUNC(0x001A7010) hkBool* hkWorld::removeConstraint(hkBool* result, hkConstraint* constraint) {
    hkConstraintPhysicsView* c = (hkConstraintPhysicsView*)constraint;
    if (m_locked == 1) {
        hkArray_pushBack(m_constraintsToRemove, constraint);
        ((hkReferencedObject*)constraint)->addReference();
        result->m_bool = false;
        return result;
    }
    hkSimulationIsland* island = c->m_entityA->m_island;
    if (island->m_storageIndex == -1)
        island = c->m_entityB->m_island;
    hkWorldCallbackUtil_fireConstraintRemoved_001B2170(this, constraint);
    island->removeConstraint(constraint);
    result->m_bool = true;
    return result;
}

// PON_FIXTURE wpush: poke=0x4F000184:0x40300100 poke=0x4F000188:{0|1|3} poke=0x4F00018C:{1|3|4|0x80000003}
// PON_TEST: conv=thiscall args=ptr ret=void use=wpush
PON_FUNC(0x001A7090) void hkWorld::addWorldPostSimulationListener(hkWorldPostSimulationListener* listener) {
    hkArray_pushBack(m_worldPostSimulationListeners, listener);
}

// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F0001B4:0x40300100 poke=0x4F0001B8:{0|1|3} poke=0x4F0001BC:{1|3|4|0x80000003}
PON_FUNC(0x001A70D0) void hkWorld::addCollisionListener(hkCollisionListener* listener) {
    hkArray_pushBack(m_collisionListeners, listener);
}

// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F00016C:0x40300100 poke=0x4F000170:{0|1|3} poke=0x4F000174:{1|3|4|0x80000003}
PON_FUNC(0x001A7110) void hkWorld::addWorldDeletionListener_001A7110(hkWorldDeletionListener* listener) {
    hkArray_pushBack(m_worldDeletionListeners, listener);
}

// Once: creates the backstepping listener and, with point culling, adds it to
// the collision listeners.
// PON_TEST: conv=thiscall args={0|1|0x100} ret=void poke=0x4F00033E:{0|1}
// PON_TEST: poke=0x4F0001B4:0x40300100 poke=0x4F0001B8:{0|1|3} poke=0x4F0001BC:{1|3|4|0x80000003}
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:{0x4E200100|0}
PON_FUNC(0x001A7150) void hkWorld::enableBackstepping(hkBool cullPenetratingPoints) {
    if (m_enableBackstepping)
        return;
    m_enableBackstepping = 1;
    m_cullPenetratingPoints = cullPenetratingPoints.m_bool;
    hkBacksteppingCollisionListener* listener = new hkBacksteppingCollisionListener;
    m_backstepListener = listener;
    __asm__("" : "+r"(listener));   // keeps the NULL test of the base conversion (MSVC tests new's result)
    if (m_cullPenetratingPoints) {
        hkArray_pushBack(m_collisionListeners, (hkCollisionListener*)listener);
        m_backstepListenerAdded = 1;
    } else {
        m_backstepListenerAdded = 0;
    }
}

// ---- island activation ----------------------------------------------------------------------
// The deactivation list holds a reference.
// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F000208:0x40300100 poke=0x4F00020C:{0|1|3} poke=0x4F000210:{1|3|4|0x80000003}
PON_FUNC(0x001A7200) void hkWorld::addToDeactivationList(hkEntity* entity) {
    hkArray_pushBack(m_entitiesToDeactivate, entity);
    entity->addReference();
}

// Moves an active island to the inactive list (the last active island takes its
// place) and tells the listeners.
// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F000114:0x40300100 poke=0x4F000118:{0|1|3} poke=0x4F00011C:{1|3|4|0x80000003}
// PON_TEST: poke=0x4F000108:0x40400100 poke=0x4F00010C:{1|2|3} poke=0x40000124:{0|1|2}
// PON_TEST: poke=0x40400100:0x40500100 poke=0x40400104:0x40500200 poke=0x40400108:0x40500300
PON_FUNC(0x001A7240) void hkWorld::deactivateIsland(hkSimulationIsland* island) {
    hkArray_pushBack(m_inactiveSimulationIslands, island);
    m_activeSimulationIslands.m_data[island->m_storageIndex] =
        m_activeSimulationIslands.m_data[m_activeSimulationIslands.m_size - 1];
    m_activeSimulationIslands.m_data[island->m_storageIndex]->m_storageIndex = island->m_storageIndex;
    m_activeSimulationIslands.m_size--;
    island->m_storageIndex = m_inactiveSimulationIslands.m_size - 1;
    island->m_isActive = 0;
    hkWorldCallbackUtil_fireIslandDeactivated_001B24E0(this, island);
}

// The reverse; the island's step state is reset.
// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F000108:0x40300100 poke=0x4F00010C:{0|1|3} poke=0x4F000110:{1|3|4|0x80000003}
// PON_TEST: poke=0x4F000114:0x40400100 poke=0x4F000118:{1|2|3} poke=0x40000124:{0|1|2}
// PON_TEST: poke=0x40400100:0x40500100 poke=0x40400104:0x40500200 poke=0x40400108:0x40500300
PON_FUNC(0x001A72B0) void hkWorld::activateIsland_001A72B0(hkSimulationIsland* island) {
    hkArray_pushBack(m_activeSimulationIslands, island);
    m_inactiveSimulationIslands.m_data[island->m_storageIndex] =
        m_inactiveSimulationIslands.m_data[m_inactiveSimulationIslands.m_size - 1];
    m_inactiveSimulationIslands.m_data[island->m_storageIndex]->m_storageIndex = island->m_storageIndex;
    m_inactiveSimulationIslands.m_size--;
    island->m_storageIndex = m_activeSimulationIslands.m_size - 1;
    island->m_isActive = 1;
    island->m_34 = 0;
    island->m_38 = 0;
    hkWorldCallbackUtil_fireIslandActivated_001B2400(this, island);
    island->m_30 = 0;
}

// The clean-up list holds a reference.
// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F000214:0x40300100 poke=0x4F000218:{0|1|3} poke=0x4F00021C:{1|3|4|0x80000003}
PON_FUNC(0x001A7330) void hkWorld::addToCleanUpList(hkEntity* entity) {
    entity->addReference();
    hkArray_pushBack(m_entitiesToCleanUp, entity);
}

// The deferred constraint removals (constraints whose first body is still in an
// island); every entry releases the list's reference.
// PON_TEST: conv=thiscall ret=void poke=0x4F0001FC:0x40300100 poke=0x4F000200:{0|1|2}
// PON_TEST: poke=0x40300100:0x40400100 poke=0x40300104:0x40500100 poke=0x4040010C:0x40600100 poke=0x4050010C:0x40600200
// PON_TEST: poke=0x40600144:{0|0x40700100} poke=0x40600244:{0|0x40700100} poke=0x40400100:0x0029F1D0 poke=0x40500100:0x0029F1D0
// PON_TEST: poke=0x40400106:{1|2} poke=0x40500106:{1|2}
PON_FUNC(0x001A7380) void hkWorld::removePendingConstraints() {
    for (int i = 0; i < m_constraintsToRemove.m_size; i++) {
        hkConstraint* c = m_constraintsToRemove.m_data[i];
        if (((hkConstraintPhysicsView*)c)->m_entityA->m_island != NULL) {
            hkBool result;
            removeConstraint(&result, c);
        }
        ((hkReferencedObject*)m_constraintsToRemove.m_data[i])->removeReference();
    }
    m_constraintsToRemove.m_size = 0;
}

// The deferred deactivations (entities whose island is still active); every
// entry releases the list's reference.
// PON_TEST: conv=thiscall ret=void poke=0x4F000208:0x40300100 poke=0x4F00020C:{0|1|2}
// PON_TEST: poke=0x40300100:0x40400100 poke=0x40300104:0x40500100 poke=0x40400144:{0|0x40600100} poke=0x40500144:{0|0x40600200}
// PON_TEST: poke=0x40600129:{0|1} poke=0x40600229:{0|1} poke=0x40400100:0x0029EA34 poke=0x40500100:0x0029EA34
// PON_TEST: poke=0x40400106:{1|2} poke=0x40500106:{1|2}
PON_FUNC(0x001A73F0) void hkWorld::processDeactivationList() {
    for (int i = 0; i < m_entitiesToDeactivate.m_size; i++) {
        hkSimulationIsland* island = m_entitiesToDeactivate.m_data[i]->m_island;
        if (island != NULL && island->m_isActive)
            deactivateIsland(island);
        m_entitiesToDeactivate.m_data[i]->removeReference();
    }
    m_entitiesToDeactivate.m_size = 0;
}

// ---- the owned objects (getOwnedFunc of the world's class description) -----------------------
// /GL helpers with register arguments (config/custom_conventions.d/hkWorld.tsv).
// The entities: the fixed island's (without the fixed body when it has no
// shape: the last entity takes its place; data[0] is read even when the list
// is empty, as the original), then those of the active and inactive islands.
// PON_TEST: args=ptr,ptr ret=void poke=0x4000012C:{0|0x40200100}
// PON_TEST: poke=0x40100100:0x40300100 poke=0x40100104:{1|2|3} poke=0x40100108:{2|3|4}
// PON_TEST: poke=0x40300100:0x40400100 poke=0x40300104:0x40400200 poke=0x4040010C:{0|0x40500100}
// PON_TEST: poke=0x40000108:0x40600100 poke=0x4000010C:{0|1|2} poke=0x40000114:0x40700100 poke=0x40000118:{0|1}
PON_FUNC(0x001A7490) void hkWorld_getEntities_001A7490(const hkWorld* world, hkArray<void*>* entities) {
    if (world->m_fixedIsland != NULL)
        hkArray_insertAt_001A6C80(entities, 0, (const hkArray<void*>*)&world->m_fixedIsland->m_entities);
    if (((hkEntity*)entities->m_data[0])->m_collidable.m_shape == NULL)
        hkArray_removeAt(*entities, 0);
    for (hkSimulationIsland** i = world->m_activeSimulationIslands.m_data;
         i != world->m_activeSimulationIslands.m_data + world->m_activeSimulationIslands.m_size; i++)
        hkArray_insertAt_001A6C80(entities, entities->m_size, (const hkArray<void*>*)&(*i)->m_entities);
    for (hkSimulationIsland** i = world->m_inactiveSimulationIslands.m_data;
         i != world->m_inactiveSimulationIslands.m_data + world->m_inactiveSimulationIslands.m_size; i++)
        hkArray_insertAt_001A6C80(entities, entities->m_size, (const hkArray<void*>*)&(*i)->m_entities);
}

// The constraints of the active and inactive islands, except type 11 (slot 8).
// PON_TEST: args=ptr,ptr ret=void poke=0x40000100:0x40B00100 poke=0x40000104:{0|1} poke=0x40000108:{1|4}
// PON_TEST: poke=0x40100108:0x40600100 poke=0x4010010C:{0|1|2} poke=0x40100114:0x40700100 poke=0x40100118:{0|1}
// PON_TEST: poke=0x40600100:0x40800100 poke=0x40600104:0x40800200 poke=0x40700100:0x40800300
// PON_TEST: poke=0x40800158:0x40900100 poke=0x4080015C:{0|1|2} poke=0x40800258:0x40900100 poke=0x4080025C:{0|1}
// PON_TEST: poke=0x40800358:0x40900100 poke=0x4080035C:{1|2}
// PON_TEST: poke=0x40900100:0x40A00100 poke=0x40900104:0x40A00200 poke=0x40A00100:0x0029F1D0 poke=0x40A00200:0x0029F1D0
// PON_TEST: stub=0x001AD630:{11|2|7}
PON_FUNC(0x001A7530) void hkWorld_getConstraints_001A7530(hkArray<void*>* constraints, const hkWorld* world) {
    for (hkSimulationIsland** i = world->m_activeSimulationIslands.m_data;
         i != world->m_activeSimulationIslands.m_data + world->m_activeSimulationIslands.m_size; i++) {
        hkArray<hkConstraint*>& list = (*i)->m_constraints;
        int n = list.m_size;
        for (int j = 0; j < n; j++) {
            if (((hkConstraintView*)list.m_data[j])->getType() != 11)
                hkArray_pushBack(*constraints, (void*)list.m_data[j]);
        }
    }
    for (hkSimulationIsland** i = world->m_inactiveSimulationIslands.m_data;
         i != world->m_inactiveSimulationIslands.m_data + world->m_inactiveSimulationIslands.m_size; i++) {
        hkArray<hkConstraint*>& list = (*i)->m_constraints;
        int n = list.m_size;
        for (int j = 0; j < n; j++) {
            if (((hkConstraintView*)list.m_data[j])->getType() != 11)
                hkArray_pushBack(*constraints, (void*)list.m_data[j]);
        }
    }
}

// hkArray<T>'s destructor for 4-byte elements, out of line: frees owned
// storage (memory class 0x12). The 3-axis sweep hands it to the vector
// destructor iterator (hk3AxisSweep.cpp), so it is reached at run time; the
// 16- and 8-byte copies 0x001A76F0 / 0x001A7720 are reached only from
// exception unwinding (not reconstructed).
// PON_TEST: conv=thiscall ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000100:0x40000100 poke=0x4F000108:{0|4|0x80000004|0x40000003}
PON_FUNC(0x001A7750) void __thiscall hkArray4_destruct_001A7750(hkArray<u32>* a) {
    hkArray_free(*a);
}

// The actions of the active and inactive islands.
// PON_TEST: args=ptr,ptr ret=void
// PON_TEST: poke=0x40000108:0x40600100 poke=0x4000010C:{0|1|2} poke=0x40000114:0x40700100 poke=0x40000118:{0|1}
PON_FUNC(0x001A7680) void hkWorld_getActions_001A7680(const hkWorld* world, hkArray<void*>* actions) {
    for (hkSimulationIsland** i = world->m_activeSimulationIslands.m_data;
         i != world->m_activeSimulationIslands.m_data + world->m_activeSimulationIslands.m_size; i++)
        hkArray_insertAt_001A6C80(actions, actions->m_size, (const hkArray<void*>*)&(*i)->m_actions);
    for (hkSimulationIsland** i = world->m_inactiveSimulationIslands.m_data;
         i != world->m_inactiveSimulationIslands.m_data + world->m_inactiveSimulationIslands.m_size; i++)
        hkArray_insertAt_001A6C80(actions, actions->m_size, (const hkArray<void*>*)&(*i)->m_actions);
}

// Queues a pair of entities whose islands must merge.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void
// PON_TEST: poke=0x4F000120:0x40300100 poke=0x4F000124:{0|1|3} poke=0x4F000128:{1|2|4|0x80000003}
PON_FUNC(0x001A7780) void hkWorld::addIslandMergeRequest(hkEntity* a, hkEntity* b) {
    int n = m_islandMergeRequests.m_size + 1;
    int cap = m_islandMergeRequests.m_capacityAndFlags & 0x7FFFFFFF;
    if (cap < n) {
        cap += cap;
        if (n >= cap)
            cap = n;
        hkArrayUtil::reserve(&m_islandMergeRequests, cap, 8);
    }
    m_islandMergeRequests.m_size = n;
    m_islandMergeRequests.m_data[m_islandMergeRequests.m_size - 1].m_entityA = a;
    m_islandMergeRequests.m_data[m_islandMergeRequests.m_size - 1].m_entityB = b;
}

// ---- hkNullCollisionFilter -------------------------------------------------------------------
// (The constructor is inline in hkdynamics.h; its out-of-line copy 0x001A77D0
// is config/generated_functions.d/hkWorld.tsv.)

// Every query collides. The collidable/collidable and ray/collidable queries
// share this body (the linker folded them; the ray/collidable override has no
// address of its own).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x001A7820) hkBool* hkNullCollisionFilter::isCollisionEnabled(hkBool* result, const hkCollidable&,
                                                                     const hkCollidable&) const {
    result->m_bool = true;
    return result;
}
hkBool* hkNullCollisionFilter::isCollisionEnabled(hkBool* result, const hkWorldRayCastInputView&,
                                                 const hkCollidable&) const {
    result->m_bool = true;
    return result;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr,int ret=ptr
PON_FUNC(0x001A7830) hkBool* hkNullCollisionFilter::isCollisionEnabled(hkBool* result, const void*, const void*,
                                                                     const void*, const void*, u32) const {
    result->m_bool = true;
    return result;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,int ret=ptr
PON_FUNC(0x001A7840) hkBool* hkNullCollisionFilter::isCollisionEnabled(hkBool* result, const void*, const hkShape&,
                                                                     u32) const {
    result->m_bool = true;
    return result;
}

// Only the two interfaces with virtual destructors store their vftables (the
// body is empty, so the class's own vftable stores are skipped, as MSVC did),
// then hkSerializable's destructor runs. The original converts `this` to the
// interfaces with NULL tests; its only caller, the deleting destructor reached
// through the vftable, never passes NULL (dead).
// PON_TEST: conv=thiscall ret=void dead=0x001A78A9-0x001A78AA dead=0x001A78C3-0x001A78CF
PON_FUNC(0x001A78A0) hkNullCollisionFilter::~hkNullCollisionFilter() {
}

// Slot 0 of the hkShapeCollectionFilter (+0xC) and hkRayShapeCollectionFilter
// (+0x10) vftables 0x002B1EB0 / 0x002B1EA8: this adjustment, then the deleting
// destructor 0x001A7870. Written out (as SX2Constraints.cpp's listener thunks):
// clang emits no symbol for MSVC's adjustor thunks, so the port had no function
// at these addresses.
void* __thiscall hkNullCollisionFilter_DeletingDtor_001A7870(hkNullCollisionFilter* self, u32 flags);
PON_REF(0x001A7870, &hkNullCollisionFilter_DeletingDtor_001A7870);
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x001A7850) void* __thiscall hkNullCollisionFilter_ShapeFilterDeletingDtor(void* filter, u32 flags) {
    return hkNullCollisionFilter_DeletingDtor_001A7870((hkNullCollisionFilter*)((u8*)filter - 0xC), flags);
}
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x001A7860) void* __thiscall hkNullCollisionFilter_RayShapeFilterDeletingDtor(void* filter, u32 flags) {
    return hkNullCollisionFilter_DeletingDtor_001A7870((hkNullCollisionFilter*)((u8*)filter - 0x10), flags);
}

// ---- constraints ---------------------------------------------------------------------------
// Adds a constraint to the island of its first body (its second body's when
// the first is fixed; different islands are queued for merging) and activates
// that island; tells the listeners.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4000010C:0x40100100 poke=0x40000110:0x40200100
// PON_TEST: poke=0x40100144:{0x40300100|0x40400100} poke=0x40200144:{0x40300100|0x40400100|0x40500100}
// PON_TEST: poke=0x4F00012C:{0x40300100|0x40500100} poke=0x40300129:{0|1} poke=0x40400129:{0|1} poke=0x40500129:{0|1}
PON_FUNC(0x001A78D0) hkConstraint* hkWorld::addConstraint(hkConstraint* constraint) {
    hkConstraintPhysicsView* c = (hkConstraintPhysicsView*)constraint;
    hkSimulationIsland* islandB = c->m_entityB->m_island;
    hkSimulationIsland* islandA = c->m_entityA->m_island;
    if (islandA == m_fixedIsland) {
        islandB->addConstraint(constraint);
        if (!islandB->m_isActive)
            activateIsland_001A72B0(islandB);
    } else {
        if (islandB != m_fixedIsland && islandA != islandB)
            addIslandMergeRequest(c->m_entityA, c->m_entityB);
        islandA->addConstraint(constraint);
        if (!islandA->m_isActive)
            activateIsland_001A72B0(islandA);
    }
    hkWorldCallbackUtil_fireConstraintAdded_001B2100(this, constraint);
    return constraint;
}

// ---- removing null entries --------------------------------------------------------------------
// Removes the NULL slots (keeping the order); the new size is set with
// hkArray::setSize (capacity at least doubled from the masked capacity).
template <typename T>
static inline void hkArray_removeNulls(hkArray<T>& a) {
    int n = a.m_size;
    int i = 0;
    for (; i < n; i++) {
        if (a.m_data[i] == NULL)
            break;
    }
    int j = i;
    for (i = i + 1; i < n; i++) {
        T v = a.m_data[i];
        if (v != NULL)
            a.m_data[j++] = v;
    }
    int cap = a.m_capacityAndFlags & 0x7FFFFFFF;
    if (cap < j) {
        cap += cap;
        if (j >= cap)
            cap = j;
        hkArrayUtil::reserve(&a, cap, sizeof(T));
    }
    a.m_size = j;
}

// PON_FIXTURE nulls: poke=0x40300100:{0|0x1111|0} poke=0x40300104:{0|0x2222} poke=0x40300108:{0x3333|0}
// PON_FIXTURE nulls: poke=0x4030010C:{0|0x4444} poke=0x40300110:{0x5555|0}

// PON_TEST: conv=thiscall ret=void use=nulls
// PON_TEST: poke=0x4F000188:0x40300100 poke=0x4F00018C:{0|1|3|5} poke=0x4F000190:{1|2|5|0x80000005}
PON_FUNC(0x001A7940) void hkEntity::removeNullConstraints() {
    hkArray_removeNulls(m_constraints);
}

// PON_TEST: conv=thiscall ret=void use=nulls
// PON_TEST: poke=0x4F000194:0x40300100 poke=0x4F000198:{0|1|3|5} poke=0x4F00019C:{1|2|5|0x80000005}
PON_FUNC(0x001A79B0) void hkEntity::removeNullActions() {
    hkArray_removeNulls(m_actions);
}

// The entity listeners, then the constraints and actions (the last a tail call).
// PON_TEST: conv=thiscall ret=void use=nulls
// PON_TEST: poke=0x4F00017C:0x40300100 poke=0x4F000180:{0|1|3|5} poke=0x4F000184:{1|2|5|0x80000005}
PON_FUNC(0x001A7A20) void hkEntity::removeNullEntries() {
    hkArray_removeNulls(m_entityListeners);
    removeNullConstraints();
    removeNullActions();
}

// The world's getOwnedFunc: every entity, phantom, constraint (except type 11)
// and action, then the collision filter. The temporary lists are passed to
// insertAt as non-owning arrays (capacity flag set), so their destructors free
// nothing: the original's tests of those flags never pass (dead below).
// PON_TEST: args=ptr,ptr ret=void
// PON_TEST: dead=0x001A7B1E-0x001A7B39 dead=0x001A7BAC-0x001A7BC7 dead=0x001A7C28-0x001A7C43 dead=0x001A7CCD-0x001A7CE8
// PON_TEST: poke=0x40000124:{0|2} poke=0x40000120:0x40200100 poke=0x400000D0:{0|0x40300100}
// PON_TEST: poke=0x40100104:{0|1} poke=0x40100108:{1|8}
// PON_TEST: stub=0x00184D90:0 out=0x001A7490:1@0:{0x40400100} out=0x001A7490:1@4:{0|2} out=0x001A7490:1@8:{0x80000000|2}
// PON_TEST: out=0x001A7530:0@0:{0x40400100} out=0x001A7530:0@4:{0|2} out=0x001A7530:0@8:{0x80000000|2}
// PON_TEST: out=0x001A7680:1@0:{0x40400100} out=0x001A7680:1@4:{0|2} out=0x001A7680:1@8:{0x80000000|2}
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
PON_FUNC(0x001A7AA0) void hkWorld_getOwnedFunc(const void* object, hkArray<void*>* owned) {
    const hkWorld* world = (const hkWorld*)object;
    {
        hkArray<void*> entities;
        hkArray_init(entities);
        hkWorld_getEntities_001A7490(world, &entities);
        hkArray<void*> view = {entities.m_data, entities.m_size, entities.m_size | (s32)0x80000000};
        hkArray_insertAt_001A6C80(owned, owned->m_size, &view);
        hkArray_free(view);
        hkArray_free(entities);
    }
    if (world->m_phantoms.m_size > 0) {
        hkArray<void*> view = {(void**)world->m_phantoms.m_data, world->m_phantoms.m_size,
                               world->m_phantoms.m_size | (s32)0x80000000};
        hkArray_insertAt_001A6C80(owned, owned->m_size, &view);
        hkArray_free(view);
    }
    {
        hkArray<void*> constraints;
        hkArray_init(constraints);
        hkWorld_getConstraints_001A7530(&constraints, world);
        hkArray<void*> view = {constraints.m_data, constraints.m_size, constraints.m_size | (s32)0x80000000};
        hkArray_insertAt_001A6C80(owned, owned->m_size, &view);
        hkArray_free(view);
        hkArray_free(constraints);
    }
    {
        hkArray<void*> actions;
        hkArray_init(actions);
        hkWorld_getActions_001A7680(world, &actions);
        hkArray<void*> view = {actions.m_data, actions.m_size, actions.m_size | (s32)0x80000000};
        hkArray_insertAt_001A6C80(owned, owned->m_size, &view);
        hkArray_free(view);
        hkArray_free(actions);
    }
    hkCollisionFilter* filter = world->m_collisionFilter;
    if (filter != NULL)
        hkArray_pushBack(*owned, (void*)filter);
}

// ---- local arrays ------------------------------------------------------------------------------
// PON_FIXTURE stack: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x4E000008:0x4D000000
// PON_FIXTURE stack: poke=0x4E00000C:{0|0x10|0x40|0x400} poke=0x4E000014:{0|0x4D000000|0xFFFFFFFF}

// PON_TEST: conv=thiscall args={0|1|3|8} ret=ptr use=stack
template <> PON_FUNC(0x001A7D60) hkLocalArray<hkBroadPhaseHandlePair>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, (n * 8 + 15) & ~15);
}

// PON_FIXTURE local: poke=0x4F00010C:{0x4D000000|0x4D000100} poke=0x4F000110:{0|1|3|8} poke=0x4F000108:{0x80000008|8|0}

// PON_TEST: conv=thiscall ret=void use=stack use=local
template <> PON_FUNC(0x001A7DF0) hkLocalArray<hkBroadPhaseHandlePair>::~hkLocalArray() {
    hkLocalArray_destruct(this, (m_initialCapacity * 8 + 15) & ~15);
}

// PON_TEST: conv=thiscall ret=void use=stack use=local
template <> PON_FUNC(0x001A7E90) hkLocalArray<hkWorldObject*>::~hkLocalArray() {
    hkLocalArray_destruct(this, (m_initialCapacity * 4 + 15) & ~15);
}

// PON_TEST: conv=thiscall args={0|1|3|8} ret=ptr use=stack
template <> PON_FUNC(0x001A7F30) hkLocalArray<hkUnionFindEdge>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, (n * 8 + 15) & ~15);
}

// PON_TEST: conv=thiscall ret=void use=stack use=local
template <> PON_FUNC(0x001A7FC0) hkLocalArray<hkUnionFindEdge>::~hkLocalArray() {
    hkLocalArray_destruct(this, (m_initialCapacity * 8 + 15) & ~15);
}

// PON_TEST: conv=thiscall args={0|1|3|8} ret=ptr use=stack
template <> PON_FUNC(0x001A8060) hkLocalArray<hkWorldObject*>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, (n * 4 + 15) & ~15);
}

// PON_TEST: conv=thiscall args={0|1|3|8} ret=ptr use=stack
template <> PON_FUNC(0x001A80F0) hkLocalArray<hkIslandAgentEntry>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, n * 16);
}

// PON_TEST: conv=thiscall ret=void use=stack use=local
template <> PON_FUNC(0x001A8180) hkLocalArray<hkIslandAgentEntry>::~hkLocalArray() {
    hkLocalArray_destruct(this, m_initialCapacity * 16);
}

// ---- the island pair collector ---------------------------------------------------------------
// PON_FIXTURE pair: poke=0x4F000104:{0|0x40200100} poke=0x40000100:{0x40200110|0x40300110} poke=0x40000104:{0x40300110|0}
// PON_FIXTURE pair: poke=0x40300120:0x40400100 poke=0x40400140:{0|1} poke=0x40400144:{0x40500100|0x40600100}
// PON_FIXTURE pair: poke=0x4F000108:0x40700100 poke=0x4F00010C:{0|1|2} poke=0x4F000110:{2|3|0x80000004}
// PON_FIXTURE pair: poke=0x40700100:{0x40500100|0x40600100} poke=0x40700104:{0x40500100|0x40600100}

// A new pair: the other object's island (unless the object is fixed) gets the
// pair and joins the list.
// PON_TEST: conv=thiscall args=ptr ret=void use=pair
// PON_TEST: poke=0x40500180:0x40800100 poke=0x40500184:{0|1} poke=0x40500188:{1|2|0x80000004}
PON_FUNC(0x001A8220) void hkIslandPairCollector::addCollisionPair(const hkBroadPhaseHandlePair& pair) {
    const hkCollidable* other = hkOtherCollidable(m_collidable, pair);
    hkEntity* owner = (hkEntity*)other->m_owner;
    if (owner->m_fixed)
        return;
    hkSimulationIsland* island = owner->m_island;
    hkArray_pushBack(island->m_addedPairs, pair);
    if (hkArray_indexOf(m_islands, island) != -1)
        return;
    hkArray_pushBack(m_islands, island);
}

// A removed pair: the same, through the island's out-of-line method.
// PON_TEST: conv=thiscall args=ptr ret=void use=pair
PON_FUNC(0x001A82F0) void hkIslandPairCollector::removeCollisionPair(const hkBroadPhaseHandlePair& pair) {
    const hkCollidable* other = hkOtherCollidable(m_collidable, pair);
    hkEntity* owner = (hkEntity*)other->m_owner;
    if (owner->m_fixed)
        return;
    hkSimulationIsland* island = owner->m_island;
    island->addRemovedPair(pair);
    if (hkArray_indexOf(m_islands, island) != -1)
        return;
    hkArray_pushBack(m_islands, island);
}

// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F00018C:0x40300100 poke=0x4F000190:{0|1|3} poke=0x4F000194:{1|3|4|0x80000003}
PON_FUNC(0x001A8380) void hkSimulationIsland::addRemovedPair(const hkBroadPhaseHandlePair& pair) {
    hkArray_pushBack(m_removedPairs, pair);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000110:{4|0x80000004|0} poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
PON_FUNC(0x001A83D0) hkIslandPairCollector::~hkIslandPairCollector() {
    hkArray_free(m_islands);
}

// ---- broad phase entries of world objects -------------------------------------------------------
// The phantom's overlaps after its broad phase entry changed: the objects whose
// AABBs overlap it are added (filter says collide) or removed (filter says
// not); with `removed` set the phantom's slot 9 runs between both lists.
// The filter is called without a NULL test (a member call).
// "bpw": the world's broad phase (vftable 0x002BA080), dispatcher (+0x138) and
// collision filter (SX2CollisionFilter's vftables; NULL in some seeds).
// PON_FIXTURE bpw: poke=0x4F0001C4:0x40400100 poke=0x40400100:0x002BA080 poke=0x4F000238:0x40500100
// PON_FIXTURE bpw: poke=0x4F0001D0:{0x40700100|0x40700100|0} poke=0x40700108:0x0029EFCC poke=0x4070010C:0x0029EFC0

// The test: the phantom (vftable 0x002B20D0, as the other phantom) at
// 0x40000100; the stubbed query leaves up to three pairs (the phantom's own
// handle, other collidables of type 1 or 2, a NULL handle; page 0 reads as
// zeros); the filter (0x000FF356) says yes / no per call; the stubbed
// reallocation gives both local lists one buffer. The phantom's collidable
// (phantom + 0xC) is NULL only for phantom 0xFFFFFFF4, whose slot 6 was
// called just before: the NULL handle (0x001A84D0) is dead.
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=void use=stack dead=0x001A84D0-0x001A84D1
// PON_TEST: poke=0x40000100:0x002B20D0 poke=0x4F0001C4:0x40400100 poke=0x40400100:0x002BA080
// PON_TEST: poke=0x4F0001D0:0x40500100 poke=0x40500108:0x0029EFCC
// PON_TEST: out=0x001A7D60:ecx@0:{0x40600100} out=0x001A7D60:ecx@4:{0|1|2|3}
// PON_TEST: poke=0x40600104:{0x4000011C|0x40700110} poke=0x4060010C:{0x4000011C|0x40800110|0} poke=0x40600114:0x40800110
// PON_TEST: poke=0x40700118:{1|2} poke=0x40800118:{2|1} poke=0x40700120:0x40900100 poke=0x40800120:0x40900100 poke=0x40900100:0x002B20D0
// PON_TEST: stub=0x000FF356:0x40A00100/0x40A00110/0x40A00100 poke=0x40A00100:{0|1} poke=0x40A00110:{1|0|1|0|0}
// PON_TEST: out=0x00184D90:0@0:0x40B00100 out=0x00184D90:0@8:0x10
PON_FUNC(0x001A8430) void hkWorld::updatePhantomOverlaps(hkPhantom* phantom, hkBool removedFirst) {
    hkLocalArray<hkBroadPhaseHandlePair> pairs(m_broadPhaseQuerySize);
    hkAabb aabb;
    phantom->calcAabb(aabb);
    m_broadPhase->querySingleAabb(aabb, pairs);
    hkArray<hkCollidable*> added;
    hkArray_init(added);
    hkArray<hkCollidable*> removed;
    hkArray_init(removed);
    for (int i = 0; i < pairs.m_size; i++) {
        if (pairs.m_data[i].m_b == hkBroadPhaseHandleOf(&phantom->m_collidable))
            continue;
        const hkCollidable* other = hkHandleCollidable(pairs.m_data[i].m_b);
        hkBool enabled;
        if (static_cast<const hkCollidableCollidableFilter&>(*m_collisionFilter)
                .isCollisionEnabled(&enabled, phantom->m_collidable, *other)->m_bool) {
            hkCollidable* c = hkHandleCollidable(pairs.m_data[i].m_b);
            hkArray_pushBack(added, c);
        } else {
            hkCollidable* c = hkHandleCollidable(pairs.m_data[i].m_b);
            hkArray_pushBack(removed, c);
        }
    }
    if (removed.m_size != 0) {
        for (int j = 0; j < removed.m_size; j++) {
            phantom->removeOverlappingCollidable(removed.m_data[j]);
            hkCollidable* c = removed.m_data[j];
            if (c->m_type == 2)
                ((hkPhantom*)c->m_owner)->removeOverlappingCollidable(&phantom->m_collidable);
        }
    }
    if (removedFirst.m_bool)
        phantom->vf09();
    if (added.m_size != 0) {
        for (int j = 0; j < added.m_size; j++) {
            phantom->addOverlappingCollidable(added.m_data[j], 1);
            hkCollidable* c = added.m_data[j];
            if (c->m_type == 2)
                ((hkPhantom*)c->m_owner)->addOverlappingCollidable(&phantom->m_collidable, 1);
        }
    }
    hkArray_free(removed);
    hkArray_free(added);
}

// An entity's broad phase entry: the AABB of its shape (tolerance / 2) goes into
// the broad phase; the new pairs go to the entity's island, or, for a fixed
// entity, through the dispatcher with the island pair collector as the
// listener, to every island they touch. The collector's islands' pair lists are
// emptied with setSize(0), whose reallocation test `cap < 0` cannot pass after
// the `and 0x7FFFFFFF` (dead).
// The test: the stubbed dispatcher leaves islands in the collector (through
// the listener pointer it was given, dispatcher + 0x24).
// PON_TEST: conv=thiscall args=ptr ret=void use=stack use=bpw dead=0x001A881D-0x001A8834
// PON_TEST: poke=0x4000010C:{0|0x40100100|0x40100100|0x40100100} poke=0x40100100:0x002B1610 poke=0x40000114:0x40200100
// PON_TEST: poke=0x40000140:{0|1|1|1|1} poke=0x40000144:0x40800100
// PON_TEST: poke=0x4F0001CC:0x40300100 poke=0x40300108:{0x3F800000|0x3C23D70A}
// PON_TEST: out=0x001A7D60:ecx@0:{0x40600100} out=0x001A7D60:ecx@4:{0|1|2}
// PON_TEST: out=0x002069A0:**0x40500124@0xC:{0|1|2} out=0x002069A0:**0x40500124@0x14:0x40A00100
// PON_TEST: out=0x002069A0:**0x40500124@0x18:0x40C00100
// PON_TEST: poke=0x40A00180:0x40D00100 poke=0x40A00184:{1|2} poke=0x40A00188:{2|0x80000002|4}
// PON_TEST: poke=0x40C00180:0x40D00200 poke=0x40C00184:3 poke=0x40C00188:{4|0x80000004}
PON_FUNC(0x001A86D0) void hkWorld::addEntityToBroadPhase(hkEntity* entity) {
    hkCollidable* collidable = &entity->m_collidable;
    if (collidable->m_shape == NULL)
        return;
    hkLocalArray<hkBroadPhaseHandlePair> newPairs(m_broadPhaseQuerySize);
    hkAabb aabb;
    collidable->m_shape->getAabb(*(const hkTransform*)(collidable->m_motion + 0x20),
                                 (f32)((x87)m_collisionInput->m_tolerance * 0.5f), aabb);
    m_broadPhase->addObject((u8*)collidable + 0x10, aabb, newPairs);
    if (newPairs.m_size > 0) {
        if (entity->m_fixed) {
            hkIslandPairCollector collector;
            collector.m_collidable = collidable;
            collector.m_islands.m_data = collector.m_islandStorage;
            collector.m_islands.m_size = 0;
            collector.m_islands.m_capacityAndFlags = (s32)0x80000004;
            m_broadPhaseDispatcher->m_listener = &collector;
            m_broadPhaseDispatcher->addPairs(newPairs.m_data, newPairs.m_size, NULL, 0, hkCcFilter(m_collisionFilter));
            m_broadPhaseDispatcher->m_listener = (hkBroadPhaseListener*)((u8*)m_broadPhaseDispatcher + 0x100);
            for (int i = 0; i < collector.m_islands.m_size; i++) {
                hkSimulationIsland* island = collector.m_islands.m_data[i];
                island->processPairs(island->m_addedPairs.m_data, island->m_addedPairs.m_size, NULL, 0);
                hkArray_setSizeZero(island->m_addedPairs);
            }
        } else {
            entity->m_island->processPairs(newPairs.m_data, newPairs.m_size, NULL, 0);
        }
    }
}

// Removing an entity's broad phase entry: the deleted pairs, the same way.
// PON_TEST: conv=thiscall args=ptr ret=void use=stack use=bpw dead=0x001A899F-0x001A89B6
// PON_TEST: poke=0x4000010C:{0|0x40100100|0x40100100|0x40100100} poke=0x40000140:{0|1|1|1|1} poke=0x40000144:0x40800100
// PON_TEST: out=0x001A7D60:ecx@0:{0x40600100} out=0x001A7D60:ecx@4:{0|1|2}
// PON_TEST: out=0x002069A0:**0x40500124@0xC:{0|1|2} out=0x002069A0:**0x40500124@0x14:0x40A00100
// PON_TEST: out=0x002069A0:**0x40500124@0x18:0x40C00100
// PON_TEST: poke=0x40A0018C:0x40D00100 poke=0x40A00190:{1|2} poke=0x40A00194:{2|0x80000002|4}
// PON_TEST: poke=0x40C0018C:0x40D00200 poke=0x40C00190:3 poke=0x40C00194:{4|0x80000004}
PON_FUNC(0x001A8890) void hkWorld::removeEntityFromBroadPhase(hkEntity* entity) {
    hkLocalArray<hkBroadPhaseHandlePair> delPairs(m_broadPhaseQuerySize);
    hkCollidable* collidable = &entity->m_collidable;
    if (collidable->m_shape == NULL)
        return;
    m_broadPhase->removeObject((u8*)collidable + 0x10, delPairs);
    if (delPairs.m_size <= 0)
        return;
    if (entity->m_fixed) {
        hkIslandPairCollector collector;
        collector.m_collidable = collidable;
        collector.m_islands.m_data = collector.m_islandStorage;
        collector.m_islands.m_size = 0;
        collector.m_islands.m_capacityAndFlags = (s32)0x80000004;
        m_broadPhaseDispatcher->m_listener = &collector;
        m_broadPhaseDispatcher->addPairs(NULL, 0, delPairs.m_data, delPairs.m_size, hkCcFilter(m_collisionFilter));
        m_broadPhaseDispatcher->m_listener = (hkBroadPhaseListener*)((u8*)m_broadPhaseDispatcher + 0x100);
        for (int i = 0; i < collector.m_islands.m_size; i++) {
            hkSimulationIsland* island = collector.m_islands.m_data[i];
            island->processPairs(NULL, 0, island->m_removedPairs.m_data, island->m_removedPairs.m_size);
            hkArray_setSizeZero(island->m_removedPairs);
        }
    } else {
        entity->m_island->processPairs(NULL, 0, delPairs.m_data, delPairs.m_size);
    }
}

// Takes an entity out of its island; an island left empty (not the fixed one)
// leaves its world list and is deleted. Then the entities queued for clean-up
// drop their NULL entries and the list's references.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x40000144:0x40100100 poke=0x40100124:{0xFFFFFFFF|0|1}
// PON_TEST: poke=0x40100140:{0|1} poke=0x40100129:{0|1} poke=0x40100100:0x002B2FDC
// PON_TEST: poke=0x4F000108:0x40200100 poke=0x4F00010C:{2|3} poke=0x4F000114:0x40300100 poke=0x4F000118:{2|3}
// PON_TEST: poke=0x40200100:0x40400100 poke=0x40200104:0x40400200 poke=0x40200108:0x40400300
// PON_TEST: poke=0x40300100:0x40400100 poke=0x40300104:0x40400200 poke=0x40300108:0x40400300
// PON_TEST: poke=0x4F000214:0x40500100 poke=0x4F000218:{0|1|2} poke=0x40500100:0x40600100 poke=0x40500104:0x40600200
// PON_TEST: poke=0x40600100:0x0029EA34 poke=0x40600106:{1|2} poke=0x40600200:0x0029EA34 poke=0x40600206:{1|2}
PON_FUNC(0x001A8A10) void hkWorld::removeEntityFromIsland(hkEntity* entity) {
    hkSimulationIsland* island = entity->m_island;
    entity->m_world = NULL;
    island->removeEntity(entity);
    if (island->m_storageIndex != -1 && island->m_entities.m_size == 0) {
        if (!island->m_isActive) {
            m_inactiveSimulationIslands.m_data[island->m_storageIndex] =
                m_inactiveSimulationIslands.m_data[m_inactiveSimulationIslands.m_size - 1];
            m_inactiveSimulationIslands.m_data[island->m_storageIndex]->m_storageIndex = island->m_storageIndex;
            m_inactiveSimulationIslands.m_size--;
        } else {
            m_activeSimulationIslands.m_data[island->m_storageIndex] =
                m_activeSimulationIslands.m_data[m_activeSimulationIslands.m_size - 1];
            m_activeSimulationIslands.m_data[island->m_storageIndex]->m_storageIndex = island->m_storageIndex;
            m_activeSimulationIslands.m_size--;
        }
        delete island;
    }
    for (int i = 0; i < m_entitiesToCleanUp.m_size; i++) {
        m_entitiesToCleanUp.m_data[i]->removeNullEntries();
        m_entitiesToCleanUp.m_data[i]->removeReference();
    }
    m_entitiesToCleanUp.m_size = 0;
}

// Adds an action (the world takes a reference) to the island of its first
// non-fixed entity, queueing island merges for its other entities.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=stack poke=0x40000100:0x0029EAA8 poke=0x40000106:{1|2}
// PON_TEST: out=0x001ABB70:0@0:{0x40100100} out=0x001ABB70:0@4:{0|1|2|3} out=0x001ABB70:0@8:{0x80000004|8|0x80000004}
// PON_TEST: poke=0x40100100:0x40200100 poke=0x40100104:0x40200200 poke=0x40100108:0x40200300
// PON_TEST: poke=0x40200144:0x40300100 poke=0x40200244:{0x40300100|0x40400100} poke=0x40200344:0x40400100
// PON_TEST: poke=0x40300124:{0xFFFFFFFF|1} poke=0x40400124:{0xFFFFFFFF|2} poke=0x40300129:{0|1} poke=0x40400129:{0|1}
PON_FUNC(0x001A8AE0) hkAction* hkWorld::addAction_001A8AE0(hkAction* action) {
    action->addReference();
    hkInplaceArray4<hkEntity*> entities;
    action->getEntities(entities);
    action->m_world = this;
    hkEntity* first = NULL;
    for (int i = 0; i < entities.m_size; i++) {
        hkEntity* e = entities.m_data[i];
        hkSimulationIsland* island = e->m_island;
        if (hkIsFixedIsland(island))
            continue;
        if (first == NULL) {
            first = e;
            island->addAction(action);
            if (!island->m_isActive)
                activateIsland_001A72B0(island);
        } else if (first->m_island != island) {
            addIslandMergeRequest(first, e);
        }
    }
    hkWorldCallbackUtil_fireActionAdded_001B1E60(this, action);
    hkArray_free(entities);
    return action;
}

// Adds a phantom: its broad phase entry (the new pairs sorted, then
// dispatched), a phantom id, the world's reference.
// The phantom's collidable (phantom + 0xC) is NULL only for phantom
// 0xFFFFFFF4, whose slot 6 was called just before: the NULL handle
// (0x001A8C39) is dead.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=stack use=bpw poke=0x40000100:0x002B20D0 poke=0x40000106:{1|2}
// PON_TEST: dead=0x001A8C39-0x001A8C3A
// PON_TEST: out=0x001A7D60:ecx@0:{0x40600100} out=0x001A7D60:ecx@4:{0|1|2}
// PON_TEST: poke=0x4F000230:{0|7} poke=0x4F000220:0x40800100 poke=0x4F000224:{0|1|3} poke=0x4F000228:{1|3|4|0x80000003}
PON_FUNC(0x001A8BE0) hkWorldObject* hkWorld::addPhantom_001A8BE0(hkPhantom* phantom) {
    phantom->m_world = this;
    hkLocalArray<hkBroadPhaseHandlePair> newPairs(m_broadPhaseQuerySize);
    hkAabb aabb;
    phantom->calcAabb(aabb);
    m_broadPhase->addObject(hkBroadPhaseHandleOf(&phantom->m_collidable), aabb, newPairs);
    phantom->m_collidable.m_broadPhaseHandle[1] = m_nextPhantomId++;
    if (newPairs.m_size != 0) {
        hkBroadPhaseHandlePair_sort_00206C30(newPairs.m_data, newPairs.m_size);
        m_broadPhaseDispatcher->addPairs(newPairs.m_data, newPairs.m_size, NULL, 0, hkCcFilter(m_collisionFilter));
    }
    phantom->addReference();
    hkArray_pushBack(m_phantoms, phantom);
    hkWorldCallbackUtil_firePhantomAdded_001B2020(this, phantom);
    return phantom;
}

// Removes a phantom: its broad phase entry, the listeners, the world's
// reference and its slot in the phantom list.
// The phantom's collidable (phantom + 0xC) is NULL only for phantom
// 0xFFFFFFF4: the NULL handle (0x001A8D55) is dead.
// PON_TEST: conv=thiscall args={0x40000100|0x40000200} ret=void use=stack dead=0x001A8D55-0x001A8D56
// PON_TEST: poke=0x40000100:0x002B20D0 poke=0x40000106:{1|2} poke=0x40000200:0x002B20D0 poke=0x40000206:{1|2}
// PON_TEST: use=bpw out=0x001A7D60:ecx@0:{0x40600100} out=0x001A7D60:ecx@4:{0|1|2}
// PON_TEST: poke=0x4F000220:0x40800100 poke=0x4F000224:{1|2|3} poke=0x40800100:{0x40000100|0x40000200} poke=0x40800104:{0x40000200|0x40000100}
PON_FUNC(0x001A8D10) void hkWorld::removePhantom(hkPhantom* phantom) {
    hkLocalArray<hkBroadPhaseHandlePair> delPairs(m_broadPhaseQuerySize);
    m_broadPhase->removeObject(hkBroadPhaseHandleOf(&phantom->m_collidable), delPairs);
    if (delPairs.m_size != 0) {
        hkBroadPhaseHandlePair_sort_00206C30(delPairs.m_data, delPairs.m_size);
        m_broadPhaseDispatcher->addPairs(NULL, 0, delPairs.m_data, delPairs.m_size, hkCcFilter(m_collisionFilter));
    }
    hkWorldCallbackUtil_firePhantomRemoved_001B2090(this, phantom);
    phantom->m_world = NULL;
    phantom->removeReference();
    hkArray_removeAt(m_phantoms, hkArray_indexOf(m_phantoms, phantom));
}

// ---- splitting islands --------------------------------------------------------------------------
// The union-find's destructor is empty and out of line (the library's folded
// empty function 0x001D66A0, called with the object in ECX).
void __thiscall hkUnionFind_destruct_001D66A0(hkUnionFind* self);
PON_REF(0x001D66A0, &hkUnionFind_destruct_001D66A0);
struct hkIslandUnionFind : public hkUnionFind {
    hkIslandUnionFind(hkArray<s32>& parents, hkArray<s32>& edgeRoots) : hkUnionFind(parents, edgeRoots) {}
    ~hkIslandUnionFind() { hkUnionFind_destruct_001D66A0(this); }
};

// The active islands marked for a check (+0x28) are split into their
// connected parts: the entities, linked by the island's edges (actions,
// constraints, agents), fall into union-find groups; every group after the
// first gets a new active island, and the actions, constraints and agents
// follow their entities. Empty islands are deleted. Island +0x14 is the sum
// of the entities' motion slot 5 counts.
// The test: two active islands at 0x40100100 / 0x40200100 (vftable 0x002B2FDC),
// the first possibly empty (deleted). The edges, the union-find and the
// groups come from stubs: the union-find's first parent entry says one group
// or more; assignGroups leaves up to three groups at 0x40600100 (the first
// stays). The first island's entities 0x40300100 / 200 / 300 (motion vftable
// 0x002B32A8, slot 5 0x001B3320) move to the new islands (the stubbed
// allocation gives 0x40700100, then 0x40800100). Entity 0x40300400 is in a
// fixed island. Two actions (vftable 0x0029EAA8; getEntities leaves fixed and
// moved entities), two constraints (vftable 0x002B2428) and three agents
// (the entities' broad phase handles, entity + 0x1C) are sorted out.
// The agents' final setSize cannot grow the list (the kept entries are at
// most its size, at most its capacity): 0x001A93AE-0x001A93C1 is dead.
// PON_TEST: conv=thiscall ret=void use=stack dead=0x001A93AE-0x001A93C1
// PON_TEST: poke=0x4F000108:0x40000100 poke=0x4F00010C:{0|1|2|2|1} poke=0x4F000110:{2|3|0x80000002}
// PON_TEST: poke=0x40000100:0x40100100 poke=0x40000104:0x40200100
// PON_TEST: poke=0x40100100:0x002B2FDC poke=0x40100140:{3|0|3|3} poke=0x40100128:{1|1|0|1|1} poke=0x40100114:{100|7}
// PON_TEST: poke=0x40100130:{0|1} poke=0x4010013C:0x40310000
// PON_TEST: poke=0x40200100:0x002B2FDC poke=0x40200140:{0|2} poke=0x40200128:{1|0|0} poke=0x4020013C:0x40310000
// PON_TEST: out=0x001A7F30:ecx@0:0x40380000 out=0x001A7F30:ecx@4:{0|2|5}
// PON_TEST: out=0x00206510:ecx@0:0x40500100 out=0x00206510:ecx@4:0x40500200
// PON_TEST: poke=0x40500100:0x40500300 poke=0x40500104:3 poke=0x40500300:{0xFFFFFFFD|0|0xFFFFFFFD|0|0}
// PON_TEST: deref=0x00206800:0:12 out=0x00206800:0@0:0x40600100 out=0x00206800:0@4:{1|2|3}
// PON_TEST: poke=0x40600100:0x40600200 poke=0x40600104:1 poke=0x4060010C:0x40600210 poke=0x40600110:1
// PON_TEST: poke=0x40600118:0x40600220 poke=0x4060011C:{1|0}
// PON_TEST: poke=0x40600200:0 poke=0x40600210:{1|2} poke=0x40600220:2
// PON_TEST: poke=0x40310000:0x40300100 poke=0x40310004:0x40300200 poke=0x40310008:0x40300300
// PON_TEST: poke=0x40300144:0x40100100 poke=0x40300244:0x40100100 poke=0x40300344:0x40100100
// PON_TEST: poke=0x4030013C:0x40400100 poke=0x4030023C:0x40400100 poke=0x4030033C:0x40400100 poke=0x40400100:0x002B32A8
// PON_TEST: poke=0x4030012C:0x40300100 poke=0x4030022C:0x40300200 poke=0x4030032C:0x40300300 poke=0x4030042C:0x40300400
// PON_TEST: poke=0x40300444:0x40900100 poke=0x40900124:0xFFFFFFFF
// PON_TEST: stub=0x00182EE0:0x40700100/0x40800100
// PON_TEST: poke=0x40700100:0x002B2FDC poke=0x40700144:{0|1|4} poke=0x4070013C:0x40710000
// PON_TEST: poke=0x4070014C:0x40720000 poke=0x40700154:4 poke=0x40700158:0x40730000 poke=0x40700160:{4|0} poke=0x4070015C:0
// PON_TEST: poke=0x40700168:0x40740000 poke=0x40700170:{4|0}
// PON_TEST: poke=0x40800100:0x002B2FDC poke=0x40800144:{0|4} poke=0x4080013C:0x40810000
// PON_TEST: poke=0x4080014C:0x40820000 poke=0x40800154:{0|4} poke=0x40800158:0x40830000 poke=0x40800160:4 poke=0x4080015C:0
// PON_TEST: poke=0x40800168:0x40840000 poke=0x40800170:4
// PON_TEST: poke=0x40100150:{0|1|2} poke=0x4010014C:0x40320000 poke=0x40100154:{2|0x80000002}
// PON_TEST: poke=0x40320000:0x40330100 poke=0x40320004:0x40330200 poke=0x40330100:0x0029EAA8 poke=0x40330200:0x0029EAA8
// PON_TEST: deref=0x001ABB70:0@4:8 out=0x001ABB70:0@0:0x40340000 out=0x001ABB70:0@4:{1|2|2|1}
// PON_TEST: poke=0x40340000:{0x40300400|0x40300100|0x40300200} poke=0x40340004:{0x40300300|0x40300200}
// PON_TEST: poke=0x4010015C:{0|1|2} poke=0x40100158:0x40350000 poke=0x40100160:{2|0x80000002}
// PON_TEST: poke=0x40350000:0x40360100 poke=0x40350004:0x40360200 poke=0x40360100:0x002B2428 poke=0x40360200:0x002B2428
// PON_TEST: poke=0x4036010C:{0x40300400|0x40300200} poke=0x40360110:{0x40300300|0x40300100}
// PON_TEST: poke=0x4036020C:0x40300100 poke=0x40360210:0x40300400
// PON_TEST: poke=0x4010016C:{0|1|2|3} poke=0x40100168:0x40370000 poke=0x40100170:{4|0x80000004}
// PON_TEST: poke=0x40370000:0x4030011C poke=0x40370004:0x4030021C poke=0x40370010:0x4030041C poke=0x40370014:{0x4030031C|0x4030011C}
// PON_TEST: poke=0x40370020:0x4030031C poke=0x40370024:0x4030011C poke=0x40370008:0x1111 poke=0x40370018:0x2222 poke=0x40370028:0x3333
PON_FUNC(0x001A8E30) void hkWorld::splitSimulationIslands() {
    for (int i = m_activeSimulationIslands.m_size - 1; i >= 0; i--) {
        hkSimulationIsland* island = m_activeSimulationIslands.m_data[i];
        if (island->m_entities.m_size == 0) {
            m_activeSimulationIslands.m_data[i] =
                m_activeSimulationIslands.m_data[m_activeSimulationIslands.m_size - 1];
            m_activeSimulationIslands.m_data[i]->m_storageIndex = i;
            m_activeSimulationIslands.m_size--;
            delete island;
            continue;
        }
        if (!island->m_28)
            continue;
        hkLocalArray<hkUnionFindEdge> edges(island->m_agents.m_size + island->m_actions.m_size * 4 +
                                            island->m_constraints.m_size);
        island->getEdges(edges);
        hkLocalArray<s32> parents(island->m_entities.m_size);
        hkLocalArray<s32> edgeRoots(edges.m_size);
        hkIslandUnionFind unionFind(parents, edgeRoots);
        unionFind.init(edges, island->m_entities.m_size);
        // One tree holding every node: its root's entry is minus the node count.
        if (!((*unionFind.m_parents).m_data[0] == -unionFind.m_parents->m_size)) {
            hkUnionFindGroupArray groups;
            groups.m_data = NULL;
            groups.m_size = 0;
            groups.m_capacityAndFlags = (s32)0x80000000;
            unionFind.assignGroups(groups);
            for (int g = 1; g < groups.m_size; g++) {
                hkSimulationIsland* newIsland = new hkSimulationIsland(this);
                hkArray_pushBack(m_activeSimulationIslands, newIsland);
                newIsland->m_storageIndex = m_activeSimulationIslands.m_size - 1;
                newIsland->m_30 = island->m_30;
                hkArray_reserveExactly(newIsland->m_entities, groups.m_data[g].m_numNodes);
                hkArray_setSize(newIsland->m_entities, groups.m_data[g].m_numNodes);
                for (int k = 0; k < groups.m_data[g].m_numNodes; k++) {
                    hkEntity* entity = island->m_entities.m_data[groups.m_data[g].m_nodes[k]];
                    entity->m_island = newIsland;
                    entity->m_058 = k;
                    int n = entity->m_motion->vf05();
                    island->m_14 -= n;
                    newIsland->m_14 += n;
                    newIsland->m_entities.m_data[k] = entity;
                }
            }
            for (int k = 0; k < island->m_entities.m_size;) {
                hkEntity* entity = island->m_entities.m_data[k];
                if (entity->m_island == island) {
                    entity->m_058 = k;
                    k++;
                } else {
                    island->m_entities.m_size--;
                    island->m_entities.m_data[k] = island->m_entities.m_data[island->m_entities.m_size];
                }
            }
            for (int a = island->m_actions.m_size - 1; a >= 0; a--) {
                hkInplaceArray<hkEntity*, 16> entities;
                island->m_actions.m_data[a]->getEntities(entities);
                hkSimulationIsland* target = NULL;
                for (int k = 0; k < entities.m_size; k++) {
                    target = entities.m_data[k]->m_island;
                    if (!hkIsFixedIsland(target))
                        break;
                }
                island->m_actions.m_data[a]->m_10 = (u32)target;
                hkSimulationIsland* actionIsland = (hkSimulationIsland*)island->m_actions.m_data[a]->m_10;
                if (actionIsland != island) {
                    hkArray_pushBack(actionIsland->m_actions, island->m_actions.m_data[a]);
                    island->m_actions.m_size--;
                    island->m_actions.m_data[a] = island->m_actions.m_data[island->m_actions.m_size];
                }
                hkArray_free(entities);
            }
            for (int c = island->m_constraints.m_size - 1; c >= 0; c--) {
                hkConstraintPhysicsView* view = hkView(island->m_constraints.m_data[c]);
                hkSimulationIsland* target = view->m_entityA->m_island;
                if (hkIsFixedIsland(target))
                    target = view->m_entityB->m_island;
                if (target != island) {
                    hkConstraint* constraint = island->m_constraints.m_data[c];
                    island->m_constraints.m_size--;
                    island->m_constraints.m_data[c] = island->m_constraints.m_data[island->m_constraints.m_size];
                    hkArray_pushBack(target->m_constraints, constraint);
                    ((hkSimulationIsland**)constraint)[5] = target;
                    hkConstraintInfo info;
                    constraint->getConstraintInfo(info);
                    target->addConstraintInfo(constraint, info);
                    island->removeConstraintInfo(constraint, info);
                }
            }
            int kept = 0;
            for (int k = 0; k < island->m_agents.m_size; k++) {
                hkIslandAgentEntry& entry = island->m_agents.m_data[k];
                hkSimulationIsland* target =
                    ((hkEntity*)((const hkCollidable*)((const u8*)entry.m_handleA - 0x10))->m_owner)->m_island;
                if (hkIsFixedIsland(target))
                    target = ((hkEntity*)((const hkCollidable*)((const u8*)entry.m_handleB - 0x10))->m_owner)->m_island;
                if (target == island) {
                    island->m_agents.m_data[kept] = entry;
                    kept++;
                } else {
                    hkArray_pushBack(target->m_agents, entry);
                }
            }
            hkArray_setSize(island->m_agents, kept);
        }
        island->m_28 = 0;
    }
}

// ---- adding and removing entities -------------------------------------------------------------
// Re-adds the entity's broad phase entry (the filter may have changed) and marks
// its island (+0x28). The mode is not read.
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=void poke=0x40000144:0x40100100
PON_FUNC(0x001A99E0) void hkWorld::updateCollisionFilterOnEntity(hkEntity* entity, hkBool) {
    removeEntityFromBroadPhase(entity);
    addEntityToBroadPhase(entity);
    entity->m_island->m_28 = 1;
}

// The world locks itself while it adds the entity: an id (fixed entities count
// down from 0x134, others up from 0x130), an island, the broad phase entry,
// then the world's reference and the listeners.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000140:{0|1} poke=0x4F00022C:{0|1|0x80}
// PON_TEST: poke=0x4F000230:{0|5} poke=0x4F000234:{0xFFFFFFFF|0x80000000}
PON_FUNC(0x001A9A10) hkEntity* hkWorld::addEntity(hkEntity* entity) {
    s8 locked = m_locked;
    m_locked = 1;
    if (entity->m_fixed)
        entity->m_collidable.m_broadPhaseHandle[1] = m_nextFixedEntityId--;
    else
        entity->m_collidable.m_broadPhaseHandle[1] = m_nextPhantomId++;
    addEntityToIsland(entity);
    addEntityToBroadPhase(entity);
    m_locked = locked;
    entity->addReference();
    hkWorldCallbackUtil_fireEntityAdded_001B1F40(this, entity);
    return entity;
}

// The same without id, reference or listeners.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F00022C:{0|1|0x80}
PON_FUNC(0x001A9A80) void hkWorld::reinsertEntity(hkEntity* entity) {
    s8 locked = m_locked;
    m_locked = 1;
    addEntityToIsland(entity);
    addEntityToBroadPhase(entity);
    m_locked = locked;
}

// Merges the islands of the queued entity pairs (where still different).
// PON_TEST: conv=thiscall ret=void poke=0x4F000120:0x40100100 poke=0x4F000124:{0|1|2}
// PON_TEST: poke=0x40100100:0x40200100 poke=0x40100104:0x40200200 poke=0x40100108:0x40200300 poke=0x4010010C:0x40200400
// PON_TEST: poke=0x40200144:{0x40300100|0x40400100} poke=0x40200244:{0x40300100|0x40400100}
// PON_TEST: poke=0x40200344:{0x40300100|0x40400100} poke=0x40200444:0x40300100
PON_FUNC(0x001A9DF0) void hkWorld::processIslandMergeRequests() {
    for (int i = 0; i < m_islandMergeRequests.m_size; i++) {
        hkEntityPair& p = m_islandMergeRequests.m_data[i];
        hkSimulationIsland* a = p.m_entityA->m_island;
        hkSimulationIsland* b = p.m_entityB->m_island;
        if (a != b)
            mergeIslands(a, b);
    }
    m_islandMergeRequests.m_size = 0;
}

// Re-adds the broad phase entries of all entities (active, then inactive
// islands) and recomputes every phantom's overlaps.
// PON_TEST: conv=thiscall ret=void
// PON_TEST: poke=0x4F000108:0x40600100 poke=0x4F00010C:{0|1|2} poke=0x4F000114:0x40700100 poke=0x4F000118:{0|1}
// PON_TEST: poke=0x40600100:0x40800100 poke=0x40600104:0x40800200 poke=0x40700100:0x40800300
// PON_TEST: poke=0x4080013C:0x40900100 poke=0x40800140:{0|1|2} poke=0x4080023C:0x40900100 poke=0x40800240:{0|1}
// PON_TEST: poke=0x4080033C:0x40900100 poke=0x40800340:{1|2} poke=0x40900100:0x40A00100 poke=0x40900104:0x40A00200
// PON_TEST: poke=0x40A00144:0x40B00100 poke=0x40A00244:0x40B00200
// PON_TEST: poke=0x4F000224:{0|1|2} poke=0x4F000220:0x40C00100
PON_FUNC(0x001A9E40) void hkWorld::updateCollisionFilterOnWorld() {
    for (int i = 0; i < m_activeSimulationIslands.m_size; i++) {
        hkArray<hkEntity*>& entities = m_activeSimulationIslands.m_data[i]->m_entities;
        for (int j = 0; j < entities.m_size; j++) {
            hkEntity* e = entities.m_data[j];
            removeEntityFromBroadPhase(e);
            addEntityToBroadPhase(e);
            e->m_island->m_28 = 1;
        }
    }
    for (int i = 0; i < m_inactiveSimulationIslands.m_size; i++) {
        hkArray<hkEntity*>& entities = m_inactiveSimulationIslands.m_data[i]->m_entities;
        for (int j = 0; j < entities.m_size; j++) {
            hkEntity* e = entities.m_data[j];
            removeEntityFromBroadPhase(e);
            addEntityToBroadPhase(e);
            e->m_island->m_28 = 1;
        }
    }
    for (int i = 0; i < m_phantoms.m_size; i++)
        updatePhantomOverlaps(m_phantoms.m_data[i], hkBool(true));
}

// Removes an entity: deferred while the world is locked (the list holds a
// reference; false), else pending island merges first, then the broad phase,
// the listeners, the island and the world's reference (true).
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr poke=0x4F00022C:{0|1|2} poke=0x4F000124:{0|1}
// PON_TEST: poke=0x4F0001F0:0x40300100 poke=0x4F0001F4:{0|1|3} poke=0x4F0001F8:{1|3|4|0x80000003}
// PON_TEST: poke=0x40100100:0x0029EA34 poke=0x40100106:{1|2}
PON_FUNC(0x001A9F30) hkBool* hkWorld::removeEntity(hkBool* result, hkEntity* entity) {
    if (m_locked == 1) {
        hkArray_pushBack(m_entitiesToRemove, entity);
        entity->addReference();
        result->m_bool = false;
        return result;
    }
    if (m_islandMergeRequests.m_size > 0)
        processIslandMergeRequests();
    removeEntityFromBroadPhase(entity);
    hkWorldCallbackUtil_fireEntityRemoved_001B1FB0(this, entity);
    hkEntityCallbackUtil_fireEntityRemoved_001AFB70(entity);
    removeEntityFromIsland(entity);
    entity->removeReference();
    result->m_bool = true;
    return result;
}

// The same without listeners or reference (its constraint list is compacted).
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr poke=0x4F00022C:{0|1|2} poke=0x4F000124:{0|1}
// PON_TEST: poke=0x4F0001F0:0x40300100 poke=0x4F0001F4:{0|1|3} poke=0x4F0001F8:{1|3|4|0x80000003}
PON_FUNC(0x001A9FE0) hkBool* hkWorld::removeEntityNoCallbacks(hkBool* result, hkEntity* entity) {
    if (m_locked == 1) {
        hkArray_pushBack(m_entitiesToRemove, entity);
        entity->addReference();
        result->m_bool = false;
        return result;
    }
    if (m_islandMergeRequests.m_size > 0)
        processIslandMergeRequests();
    removeEntityFromBroadPhase(entity);
    entity->removeNullConstraints();
    removeEntityFromIsland(entity);
    result->m_bool = true;
    return result;
}

// The deferred removals (entities still in an island); every entry releases
// the list's reference.
// PON_TEST: conv=thiscall ret=void poke=0x4F0001F0:0x40300100 poke=0x4F0001F4:{0|1|2}
// PON_TEST: poke=0x40300100:0x40400100 poke=0x40300104:0x40500100 poke=0x40400144:{0|0x40600100} poke=0x40500144:{0|0x40600200}
// PON_TEST: poke=0x40400100:0x0029EA34 poke=0x40500100:0x0029EA34 poke=0x40400106:{1|2} poke=0x40500106:{1|2}
PON_FUNC(0x001AA340) void hkWorld::removePendingEntities() {
    for (int i = 0; i < m_entitiesToRemove.m_size; i++) {
        hkEntity* e = m_entitiesToRemove.m_data[i];
        if (e->m_island != NULL) {
            hkBool result;
            removeEntity(&result, e);
        }
        m_entitiesToRemove.m_data[i]->removeReference();
    }
    m_entitiesToRemove.m_size = 0;
}

// Replaces the collision filter (NULL: a new null filter; the old one is
// released without a NULL test); the collision input and the world keep its
// shape collection part. With `updateWorld` every entry is refiltered.
// PON_TEST: conv=thiscall args={0|0x40000100},{0|1} ret=void poke=0x40000100:0x0029EFD4 poke=0x40000106:{1|2}
// PON_TEST: poke=0x4F0001D0:0x40100100 poke=0x40100100:0x0029EFD4 poke=0x40100106:{1|2} poke=0x4F0001CC:0x40200100
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
// The constructor's copy returns `this` (the allocation, written to before);
// its stub also answers NULL here so that the two NULL tests of the filter
// (0x001AB016, 0x001AB030) run.
// PON_TEST: stub=0x001A77D0:{0x4E200100|0x4E200100|0}
PON_FUNC(0x001AAFC0) void hkWorld::setCollisionFilter(hkCollisionFilter* filter, hkBool updateWorld) {
    if (filter == NULL)
        filter = (hkCollisionFilter*)hkNullCollisionFilter_ctor_001A77D0(
            hkNullCollisionFilter::operator new(sizeof(hkNullCollisionFilter)));
    else
        filter->addReference();
    m_collisionFilter->removeReference();
    m_collisionFilter = filter;
    hkInputShapeCollectionFilter(m_collisionInput) =
        filter != NULL ? (const void*)static_cast<const hkShapeCollectionFilter*>(filter) : NULL;
    m_shapeCollectionFilter = m_collisionFilter != NULL
                                  ? (const void*)static_cast<const hkShapeCollectionFilter*>(m_collisionFilter)
                                  : NULL;
    if (updateWorld.m_bool)
        updateCollisionFilterOnWorld();
}

// One step: collide, then simulate (the inverse step on the x87 stack).
// PON_TEST: conv=thiscall args={0x3C888889|0x3D088889|0x3F800000|0x3A83126F} ret=void
// PON_TEST: deref=0x001AA3B0:0:8 deref=0x001AA5F0:0:8
PON_FUNC(0x001AB700) void hkWorld::stepDeltaTime(f32 deltaTime) {
    hkStepInfo info;
    info.m_invDeltaTime = (f32)(1.0f / (x87)deltaTime);
    info.m_deltaTime = deltaTime;
    collide(info);
    simulate(info);
}

// ---- hkWorldObject's properties and construction info ---------------------------------------------
// PON_FIXTURE props: poke=0x4F000130:0x40300100 poke=0x4F000134:{0|1|2|3} poke=0x4F000138:{3|4|0x80000003}
// PON_FIXTURE props: poke=0x40300100:{0x10|0x20} poke=0x40300104:0x1111 poke=0x40300108:{0x20|0x30}
// PON_FIXTURE props: poke=0x4030010C:0x2222 poke=0x40300110:{0x30|0x10} poke=0x40300114:0x3333

// Removes the property (later ones move down); its value, 0 if absent.
// PON_TEST: conv=thiscall args=ptr,{0x10|0x20|0x30|0x40} ret=ptr use=props
PON_FUNC(0x001AB740) hkPropertyValue* hkWorldObject::removeProperty_001AB740(hkPropertyValue* result, u32 key) {
    for (int i = 0; i < m_properties.m_size; i++) {
        if (m_properties.m_data[i].m_key == key) {
            hkPropertyValue value = m_properties.m_data[i].m_value;
            m_properties.m_size--;
            for (int j = i; j < m_properties.m_size; j++) {
                m_properties.m_data[j].m_key = m_properties.m_data[j + 1].m_key;
                m_properties.m_data[j].m_value = m_properties.m_data[j + 1].m_value;
            }
            *result = value;
            return result;
        }
    }
    result->m_data = 0;
    return result;
}

// The construction info: shape, broad phase type, a copy of the properties and
// the collision filter info.
// PON_TEST: conv=thiscall args=ptr ret=void use=props
// PON_TEST: poke=0x4000010C:0x40400100 poke=0x40000110:{0|1} poke=0x40000114:{1|4|8|0x80000004}
PON_FUNC(0x001AB7D0) void hkWorldObject::getCinfo(hkWorldObjectCinfo& info) const {
    info.m_shape = m_collidable.m_shape;
    info.m_broadPhaseType = (s8)m_collidable.m_type;
    hkArray_reserve(info.m_properties, m_properties.m_size);
    for (int i = 0; i < m_properties.m_size; i++) {
        info.m_properties.m_data[info.m_properties.m_size] = m_properties.m_data[i];
        info.m_properties.m_size++;
    }
    info.m_collisionFilterInfo = m_collidable.m_collisionFilterInfo;
}

// Filter info and properties from a construction info.
// PON_TEST: conv=thiscall args=ptr ret=void use=props poke=0x40000100:{0|5} poke=0x4F000128:{0|5}
// PON_TEST: poke=0x4000010C:0x40400100 poke=0x40000110:{0|1|2|5|8}
PON_FUNC(0x001AB860) void hkWorldObject::setFromCinfo(const hkWorldObjectCinfo& info) {
    if (m_collidable.m_collisionFilterInfo != info.m_collisionFilterInfo)
        m_collidable.m_collisionFilterInfo = info.m_collisionFilterInfo;
    int n = info.m_properties.m_size;
    hkArray_reserve(m_properties, n);
    m_properties.m_size = n;
    for (int i = 0; i < info.m_properties.m_size; i++)
        m_properties.m_data[i] = info.m_properties.m_data[i];
}

// Adds a property unless the key exists.
// PON_TEST: conv=thiscall args={0x10|0x20|0x30|0x40},int ret=void use=props
PON_FUNC(0x001AB8D0) void hkWorldObject::addProperty_001AB8D0(u32 key, hkPropertyValue value) {
    for (int i = 0; i < m_properties.m_size; i++) {
        if (m_properties.m_data[i].m_key == key)
            return;
    }
    hkProperty p;
    p.m_key = key;
    p.m_value = value;
    hkArray_pushBack(m_properties, p);
}

// The collidable is set up for the broad phase type of the info (entities 1,
// phantoms 2); the shape gets a reference.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000104:{0|0x40100100} poke=0x40000108:{1|2|0xFF}
PON_FUNC(0x001AB930) hkWorldObject::hkWorldObject(const hkWorldObjectCinfo& info) {
    m_world = NULL;
    m_collidable.m_shape = info.m_shape;
    m_collidable.m_motion = NULL;
    m_collidable.m_parent = NULL;
    m_collidable.m_shapeKey = 0xFFFFFFFF;
    m_collidable.m_broadPhaseHandle[0] = 0;
    m_collidable.m_type = info.m_broadPhaseType;
    m_collidable.m_broadPhaseHandle[1] = 0;
    m_collidable.m_collisionFilterInfo = 0;
    m_collidable.m_owner = NULL;
    hkArray_init(m_properties);
    m_collidable.m_owner = this;
    if (m_collidable.m_shape != NULL)
        m_collidable.m_shape->addReference();
    setFromCinfo(info);
}

// ---- merging islands -----------------------------------------------------------------------------
// The handle-id order of two agent entries.
static inline bool hkAgentEntryLess(const hkIslandAgentEntry& a, const hkIslandAgentEntry& b) {
    return a.m_handleA[1] < b.m_handleA[1] || (a.m_handleA[1] == b.m_handleA[1] && a.m_handleB[1] < b.m_handleB[1]);
}

// Merges src's sorted agent list into dst's (/GL: dst in ESI). Entries for the
// same pair of handles keep dst's; src's agent is released.
// Test: the local copy's constructor (stubbed) sets its data, size 0 and a
// capacity; capacities below dst's size reach the copy's reserve (the real
// constructor gives exactly that size), small dst capacities the growth to
// the exact size.
// PON_TEST: args=ptr,ptr ret=void use=stack poke=0x40000100:0x40200100 poke=0x40000104:{0|1|2|3}
// PON_TEST: poke=0x40000108:{1|2|3|6|0x80000006}
// PON_TEST: poke=0x40100100:0x40300100 poke=0x40100104:{0|1|2}
// PON_TEST: poke=0x40200100:0x40400100 poke=0x40200104:0x40400200 poke=0x40200110:0x40400100 poke=0x40200114:0x40400300
// PON_TEST: poke=0x40200120:0x40400200 poke=0x40200124:0x40400300
// PON_TEST: poke=0x40300100:{0x40400100|0x40400200} poke=0x40300104:{0x40400200|0x40400300} poke=0x40300108:0x40500100
// PON_TEST: poke=0x40300110:0x40400200 poke=0x40300114:{0x40400200|0x40400300} poke=0x40300118:0x40500100
// PON_TEST: poke=0x40400104:1 poke=0x40400204:2 poke=0x40400304:3 poke=0x40500100:0x002B0D08 poke=0x40500108:0x40500200
// PON_TEST: poke=0x40500200:0x002B3080
// PON_TEST: out=0x001A80F0:ecx@0:{0x40600100} out=0x001A80F0:ecx@4:{0}
// PON_TEST: out=0x001A80F0:ecx@8:{0x80000000|0x80000001|0x80000002|0x80000003|0x80000008}
PON_FUNC(0x001A9450) void hkSimulationIsland_mergeAgents_001A9450(hkArray<hkIslandAgentEntry>* dst,
                                                                  const hkArray<hkIslandAgentEntry>* src) {
    hkLocalArray<hkIslandAgentEntry> copy(dst->m_size);
    hkArray_setSize(copy, dst->m_size);
    int numCopy = copy.m_size;
    for (int i = 0; i < dst->m_size; i++)
        copy.m_data[i] = dst->m_data[i];
    hkArray_setSize(*dst, dst->m_size + src->m_size);
    int i = 0;
    int j = 0;
    int k = 0;
    int dups = 0;
    if (numCopy > 0) {
        do {
            if (j >= src->m_size)
                break;
            const hkIslandAgentEntry& s = src->m_data[j];
            const hkIslandAgentEntry& c = copy.m_data[i];
            if (hkAgentEntryLess(c, s)) {
                dst->m_data[k] = c;
                i++;
                k++;
            } else if (c.m_handleA[1] == s.m_handleA[1] && c.m_handleB[1] == s.m_handleB[1]) {
                hkIslandAgent* agent = s.m_agent;
                hkIslandAgent* mgr = agent->m_contactMgr;
                agent->release();
                mgr->vf04();
                j++;
                dups++;
            } else {
                dst->m_data[k] = s;
                j++;
                k++;
            }
        } while (i < numCopy);
    }
    hkArray_setSize(*dst, numCopy - dups + src->m_size);
    if (i == numCopy) {
        for (; j < src->m_size; j++, k++)
            dst->m_data[k] = src->m_data[j];
    } else if (i < numCopy) {
        for (; i < numCopy; i++, k++)
            dst->m_data[k] = copy.m_data[i];
    }
}

// Moves b's entities, actions, constraints, agents and pairs into a, removes b
// from the active list and deletes it; returns a.
// Test: a's four arrays get storage, sizes and capacities (a capacity of
// 2^30 or more, which no array can have, would double past INT_MAX).
// PON_TEST: conv=thiscall args={0x40000100|0x40100100},0x40100100 ret=ptr poke=0x40000129:{0|1} poke=0x40100129:{0|1}
// PON_TEST: poke=0x4000014C:0x40700100 poke=0x40000150:{0|1|2} poke=0x40000154:{1|2|4|0x80000002}
// PON_TEST: poke=0x40000158:0x40700200 poke=0x4000015C:{0|1} poke=0x40000160:{1|2|0x80000001}
// PON_TEST: poke=0x40000174:0x40700300 poke=0x40000108:{0|1|3} poke=0x40100108:{0|2|4}
// PON_TEST: poke=0x4000013C:0x40200100 poke=0x40000140:{0|1} poke=0x40000144:{1|2|4|0x80000001}
// PON_TEST: poke=0x4010013C:0x40300100 poke=0x40100140:{0|1|2} poke=0x40300100:0x40400100 poke=0x40300104:0x40400200
// PON_TEST: poke=0x4010014C:0x40300100 poke=0x40100150:{0|1} poke=0x40100158:0x40300100 poke=0x4010015C:{0|2}
// PON_TEST: poke=0x40100178:{0|1} poke=0x40100174:0x40300100 poke=0x40000178:{0|1} poke=0x4000017C:{1|2|4}
// PON_TEST: poke=0x40000128:{0|1} poke=0x40100128:{0|1} poke=0x40100100:0x002B2FDC poke=0x40100124:{0|1}
// PON_TEST: poke=0x4F000108:0x40500100 poke=0x4F00010C:{1|2} poke=0x40500100:0x40100100 poke=0x40500104:0x40600100
PON_FUNC(0x001A9740) hkSimulationIsland* hkWorld::mergeIslands(hkSimulationIsland* a, hkSimulationIsland* b) {
    if (a == b)
        return a;
    if (!a->m_isActive)
        activateIsland_001A72B0(a);
    if (!b->m_isActive)
        activateIsland_001A72B0(b);
    hkSimulationIsland_mergeAgents_001A9450(&a->m_agents, &b->m_agents);
    int base = a->m_entities.m_size;
    hkArray_setSize(a->m_entities, b->m_entities.m_size + base);
    for (int i = 0; i < b->m_entities.m_size; i++, base++) {
        a->m_entities.m_data[base] = b->m_entities.m_data[i];
        b->m_entities.m_data[i]->m_island = a;
        b->m_entities.m_data[i]->m_058 = base;
    }
    int baseA = a->m_actions.m_size;
    hkArray_setSize(a->m_actions, b->m_actions.m_size + baseA);
    for (int i = 0; i < b->m_actions.m_size; i++) {
        a->m_actions.m_data[baseA + i] = b->m_actions.m_data[i];
        b->m_actions.m_data[i]->m_10 = (u32)a;
    }
    int baseC = a->m_constraints.m_size;
    hkArray_setSize(a->m_constraints, b->m_constraints.m_size + baseC);
    for (int i = 0; i < b->m_constraints.m_size; i++) {
        hkConstraint* c = b->m_constraints.m_data[i];
        a->m_constraints.m_data[baseC + i] = c;
        ((u32*)c)[5] = (u32)a;
    }
    int m = b->m_08;
    if (a->m_08 > m)
        m = a->m_08;
    a->m_08 = m;
    a->m_0C += b->m_0C;
    a->m_10 += b->m_10;
    a->m_18 += b->m_18;
    a->m_14 += b->m_14;
    int baseP = a->m_74.m_size;
    hkArray_setSize(a->m_74, b->m_74.m_size + baseP);
    for (int i = 0; i < b->m_74.m_size; i++)
        a->m_74.m_data[baseP + i] = b->m_74.m_data[i];
    m_activeSimulationIslands.m_data[b->m_storageIndex] =
        m_activeSimulationIslands.m_data[m_activeSimulationIslands.m_size - 1];
    m_activeSimulationIslands.m_data[b->m_storageIndex]->m_storageIndex = b->m_storageIndex;
    m_activeSimulationIslands.m_size--;
    a->m_28 = (a->m_28 || b->m_28) ? 1 : 0;
    delete b;
    return a;
}

// ---- motion type changes: fixed <-> dynamic ---------------------------------------------------------
// The island merge request as inlined into the functions below (0x001A7780 is
// the out-of-line copy other callers use).
static inline void hkWorld_queueIslandMerge(hkWorld* world, hkEntity* a, hkEntity* b) {
    int n = world->m_islandMergeRequests.m_size + 1;
    int cap = world->m_islandMergeRequests.m_capacityAndFlags & 0x7FFFFFFF;
    if (cap < n) {
        cap += cap;
        if (n >= cap)
            cap = n;
        hkArrayUtil::reserve(&world->m_islandMergeRequests, cap, 8);
    }
    world->m_islandMergeRequests.m_size = n;
    world->m_islandMergeRequests.m_data[world->m_islandMergeRequests.m_size - 1].m_entityA = a;
    world->m_islandMergeRequests.m_data[world->m_islandMergeRequests.m_size - 1].m_entityB = b;
}

// A fixed entity becomes dynamic: it gets an island (the world locked
// meanwhile), takes the given constraints, queues merges with the non-fixed
// bodies of its constraints and actions, and takes over its actions from the
// fixed island. The entities of the actions accumulate in one local list.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=stack poke=0x4F00022C:{0|1} poke=0x40000140:{0|0|1}
// PON_TEST: poke=0x40000144:0x40200100 poke=0x40200158:0x40300100 poke=0x4020015C:{0|1} poke=0x40200160:{1|4}
// PON_TEST: poke=0x40200100:0x002B2FDC poke=0x40100100:0x40400100 poke=0x40100104:{0|1|2}
// PON_TEST: poke=0x40400100:0x40500100 poke=0x40400104:0x40500200 poke=0x40500100:0x0029F1D0 poke=0x40500200:0x0029F1D0
// PON_TEST: poke=0x40000188:0x40600100 poke=0x4000018C:{0|1|2} poke=0x40600100:0x40500100 poke=0x40600104:0x40500200
// PON_TEST: poke=0x4050010C:{0x40000100|0x40700100} poke=0x40500110:{0x40000100|0x40700100} poke=0x40700140:{0|1}
// PON_TEST: poke=0x4050020C:{0x40000100|0x40700100} poke=0x40500210:{0x40000100|0x40700100}
// PON_TEST: stub=0x001AD630:{11|2|7}
// PON_TEST: poke=0x4F000120:0x40800100 poke=0x4F000124:{0|1|2} poke=0x4F000128:{0x80000000|1|2|4|0x80000000}
// PON_TEST: poke=0x40000194:0x40900100 poke=0x40000198:{0|1|2} poke=0x40900100:0x40A00100 poke=0x40900104:0x40A00200
// PON_TEST: poke=0x40A00100:0x0029EAA8 poke=0x40A00200:0x0029EAA8 poke=0x4F00012C:0x40B00100
// PON_TEST: poke=0x40B0014C:0x40C00100 poke=0x40B00150:{0|1|2} poke=0x40C00100:{0x40A00100|0x40A00200} poke=0x40C00104:0x40A00200
// PON_TEST: out=0x001A8060:ecx@0:{0x40D00100} out=0x001A8060:ecx@4:{0|1} out=0x001ABB70:0@4:{0|1|2}
// PON_TEST: poke=0x40D00100:{0x40000100|0x40700100} poke=0x40D00104:0x40700100
PON_FUNC(0x001A9AC0) void hkWorld::moveEntityFromFixedIsland(hkEntity* entity, const hkArray<hkConstraint*>& constraints) {
    s8 locked = m_locked;
    m_locked = 1;
    addEntityToIsland(entity);
    addEntityToBroadPhase(entity);
    m_locked = locked;
    hkSimulationIsland* island = entity->m_island;
    for (int i = 0; i < constraints.m_size; i++) {
        hkArray_pushBack(island->m_constraints, constraints.m_data[i]);
        hkConstraintInfo info;
        constraints.m_data[i]->getConstraintInfo(info);
        island->addConstraintInfo(constraints.m_data[i], info);
        ((u32*)constraints.m_data[i])[5] = (u32)island;
    }
    for (int i = 0; i < entity->m_constraints.m_size; i++) {
        if (((hkConstraintView*)entity->m_constraints.m_data[i])->getType() == 11)
            continue;
        // A fixed second body falls through to the first-body test, so with
        // the entity first (and not fixed) it is queued with itself (0x001A9BF7).
        hkConstraintPhysicsView* c = hkView(entity->m_constraints.m_data[i]);
        hkEntity* a = c->m_entityA;
        hkEntity* b;
        if (a == entity && !(b = c->m_entityB)->m_fixed)
            hkWorld_queueIslandMerge(this, entity, b);
        else if (!a->m_fixed)
            hkWorld_queueIslandMerge(this, entity, a);
    }
    hkLocalArray<hkWorldObject*> entities(16);
    hkArray<hkAction*>& fixedActions = m_fixedIsland->m_actions;
    for (int i = 0; i < entity->m_actions.m_size; i++) {
        for (int j = 0; j < fixedActions.m_size; j++) {
            hkAction* action = entity->m_actions.m_data[i];
            if (action == fixedActions.m_data[j]) {
                island->addAction(action);
                m_fixedIsland->removeAction(fixedActions.m_data[j]);
                entity->m_actions.m_data[i]->m_10 = (u32)island;
                break;
            }
        }
        entity->m_actions.m_data[i]->getEntities(*(hkArray<hkEntity*>*)&entities);
        for (int k = 0; k < entities.m_size; k++) {
            hkEntity* e = (hkEntity*)entities.m_data[k];
            if (!e->m_fixed && e != entity)
                hkWorld_queueIslandMerge(this, e, entity);
        }
    }
}

// A dynamic entity becomes fixed: the constraints to fixed bodies move to the
// fixed island, so do the actions without other non-fixed entities; then the
// entity leaves its island and the broad phase (no listeners).
// PON_TEST: conv=thiscall args=ptr ret=void use=stack
// PON_TEST: poke=0x40000144:0x40200100 poke=0x40200158:0x40300100 poke=0x4020015C:{0|1|2} poke=0x40200100:0x002B2FDC
// PON_TEST: poke=0x40300100:0x40500100 poke=0x40300104:0x40500200 poke=0x40500100:0x0029F1D0 poke=0x40500200:0x0029F1D0
// PON_TEST: poke=0x4050010C:{0x40000100|0x40700100} poke=0x40500110:{0x40000100|0x40700100} poke=0x40700140:{0|1}
// PON_TEST: poke=0x4050020C:{0x40000100|0x40700100} poke=0x40500210:{0x40000100|0x40700100} poke=0x40000140:{0|1}
// PON_TEST: stub=0x001AD630:{11|2|7}
// PON_TEST: poke=0x4F00012C:0x40B00100 poke=0x40B00158:0x40C00100 poke=0x40B0015C:{0|1} poke=0x40B00160:{1|4} poke=0x40B00100:0x002B2FDC
// PON_TEST: poke=0x40000194:0x40900100 poke=0x40000198:{0|1|2} poke=0x40900100:0x40A00100 poke=0x40900104:0x40A00200
// PON_TEST: poke=0x40A00100:0x0029EAA8 poke=0x40A00200:0x0029EAA8
// PON_TEST: out=0x001A8060:ecx@0:{0x40D00100} out=0x001A8060:ecx@4:{0|1} out=0x001ABB70:0@4:{0|1|2}
// PON_TEST: poke=0x40D00100:{0x40000100|0x40700100} poke=0x40D00104:0x40700100
PON_FUNC(0x001AA070) void hkWorld::moveEntityToFixedIsland(hkEntity* entity) {
    hkSimulationIsland* island = entity->m_island;
    for (int i = 0; i < island->m_constraints.m_size; i++) {
        if (((hkConstraintView*)island->m_constraints.m_data[i])->getType() == 11)
            continue;
        hkConstraintPhysicsView* c = hkView(island->m_constraints.m_data[i]);
        hkEntity* a = c->m_entityA;
        if (!((a == entity && c->m_entityB->m_fixed) || (c->m_entityB == entity && a->m_fixed)))
            continue;
        hkConstraint* constraint = island->m_constraints.m_data[i];
        island->m_constraints.m_size--;
        for (int j = i; j < island->m_constraints.m_size; j++)
            island->m_constraints.m_data[j] = island->m_constraints.m_data[j + 1];
        hkConstraintInfo info;
        constraint->getConstraintInfo(info);
        island->removeConstraintInfo(constraint, info);
        hkArray_pushBack(m_fixedIsland->m_constraints, constraint);
        m_fixedIsland->addConstraintInfo(constraint, info);
        ((u32*)constraint)[5] = (u32)m_fixedIsland;
        i--;
    }
    hkLocalArray<hkWorldObject*> entities(16);
    for (int i = 0; i < entity->m_actions.m_size; i++) {
        entity->m_actions.m_data[i]->getEntities(*(hkArray<hkEntity*>*)&entities);
        int k = 0;
        for (; k < entities.m_size; k++) {
            hkEntity* e = (hkEntity*)entities.m_data[k];
            if (!e->m_fixed && e != entity)
                break;
        }
        if (k < entities.m_size)
            continue;
        m_fixedIsland->addAction(entity->m_actions.m_data[i]);
        island->removeAction(entity->m_actions.m_data[i]);
        entity->m_actions.m_data[i]->m_10 = (u32)m_fixedIsland;
    }
    hkBool result;
    removeEntityNoCallbacks(&result, entity);
}

// A fixed entity leaves the world: the fixed island's constraints on it are
// collected (and their island data removed), then the entity is removed
// without listeners.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x40100100:0x40200100 poke=0x40100108:{1|4|0x80000004}
// PON_TEST: poke=0x4F00012C:0x40B00100 poke=0x40B00158:0x40C00100 poke=0x40B0015C:{0|1|2|3} poke=0x40B00100:0x002B2FDC
// PON_TEST: poke=0x40C00100:0x40500100 poke=0x40C00104:0x40500200 poke=0x40C00108:0x40500300
// PON_TEST: poke=0x40500100:0x0029F1D0 poke=0x40500200:0x0029F1D0 poke=0x40500300:0x0029F1D0
// PON_TEST: poke=0x4050010C:{0x40000100|0x40700100} poke=0x40500110:{0x40000100|0x40700100}
// PON_TEST: poke=0x4050020C:{0x40000100|0x40700100} poke=0x40500210:{0x40800100|0x40700100}
// PON_TEST: poke=0x4050030C:{0x40000100|0x40700100} poke=0x40500310:0x40700100
PON_FUNC(0x001AA250) void hkWorld::removeFixedEntity(hkEntity* entity, hkArray<hkConstraint*>& constraints) {
    hkArray<hkConstraint*>& fixedConstraints = m_fixedIsland->m_constraints;
    constraints.m_size = 0;
    for (int i = 0; i < fixedConstraints.m_size; i++) {
        hkConstraintPhysicsView* c = hkView(fixedConstraints.m_data[i]);
        if (c->m_entityA != entity && c->m_entityB != entity)
            continue;
        hkArray_pushBack(constraints, fixedConstraints.m_data[i]);
        hkConstraintInfo info;
        fixedConstraints.m_data[i]->getConstraintInfo(info);
        m_fixedIsland->removeConstraintInfo(fixedConstraints.m_data[i], info);
        hkArray<hkConstraint*>& list = m_fixedIsland->m_constraints;
        list.m_size--;
        for (int j = i; j < list.m_size; j++)
            list.m_data[j] = list.m_data[j + 1];
        i--;
    }
    hkBool result;
    removeEntityNoCallbacks(&result, entity);
}

// ---- the step ------------------------------------------------------------------------------------
// The step and the solver's sub-step (x87, stored as floats).
static inline void hkWorld_setStepInfo(hkWorld* w, const hkStepInfo& info, bool collide) {
    w->m_stepDeltaTime = info.m_deltaTime;
    w->m_stepInvDeltaTime = info.m_invDeltaTime;
    if (collide)
        w->m_subStepDeltaTime = (f32)((x87)info.m_deltaTime * w->m_invSolverIterations);
    else
        w->m_subStepDeltaTime = (f32)((x87)w->m_invSolverIterations * info.m_deltaTime);
    w->m_subStepInvDeltaTime = (f32)((x87)w->m_solverIterations * info.m_invDeltaTime);
    w->m_198 = w->m_subStepDeltaTime;
    w->m_19C = w->m_subStepInvDeltaTime;
    w->m_1A0 = (f32)((x87)w->m_solverIterations * w->m_subStepDeltaTime);
    w->m_1A4 = (f32)((x87)w->m_invSolverIterations * w->m_subStepInvDeltaTime);
}

// PON_FIXTURE timers: poke=0x003969DC:{0x4C000000|0x4C000100} poke=0x003969E0:{0x4C000100|0x4C000000|0x4C010000}

// Collision detection of all active islands (the world locked; pending merges
// before and after), then the deferred removals and the post-collide listeners.
// Test: the world's lock and in-collide bytes (+0x12C / +0x12D) are compared at
// the island post-collide callback (the flag is cleared around it).
// PON_TEST: conv=thiscall args=ptr ret=void use=timers poke=0x4F0001CC:0x40200100
// PON_TEST: poke=0x40000100:{0x3C888889|0x3F800000} poke=0x40000104:{0x42700000|0x3F800000}
// PON_TEST: poke=0x4F000280:{0x3E800000|0x3EAAAAAB} poke=0x4F00027C:{4|3}
// PON_TEST: poke=0x4F000124:{0|1} poke=0x4F000108:0x40300100 poke=0x4F00010C:{0|1|2} poke=0x4F0001AC:{0|1}
// PON_TEST: deref=0x001B2780:*0x4F00022C:2
// PON_TEST: poke=0x4F0001F4:{0|1} poke=0x4F000200:{0|1}
PON_FUNC(0x001AA3B0) void hkWorld::collide(const hkStepInfo& info) {
    hkMonitorTimer(g_hkTimerLtSimulate_002B1F04);
    m_stepDeltaTime = info.m_deltaTime;
    m_stepInvDeltaTime = info.m_invDeltaTime;
    const u32* input = (const u32*)m_collisionInput;
    m_140 = input[0];
    m_shapeCollectionFilter = (const void*)input[1];
    m_148 = input[2];
    m_14C = input[3];
    hkWorld_setStepInfo(this, info, true);
    m_locked = 1;
    if (m_islandMergeRequests.m_size > 0)
        processIslandMergeRequests();
    m_inCollide = 1;
    for (int i = 0; i < m_activeSimulationIslands.m_size; i++) {
        m_activeSimulationIslands.m_data[i]->collide(m_broadPhase, &m_140);
        if (m_islandPostCollideListeners.m_size != 0) {
            hkMonitorTimer(g_hkTimerTtIslandPostCollideCb_002B1EEC);
            m_inCollide = 0;
            hkWorldCallbackUtil_fireIslandPostCollide_001B2780(this, m_activeSimulationIslands.m_data[i], info);
            m_inCollide = 1;
            hkMonitorTimer(g_hkTimerEnd_002B0B44);
        }
    }
    m_inCollide = 0;
    m_locked = 0;
    if (m_islandMergeRequests.m_size > 0)
        processIslandMergeRequests();
    if (m_entitiesToRemove.m_size != 0)
        removePendingEntities();
    if (m_constraintsToRemove.m_size != 0)
        removePendingConstraints();
    if (m_islandMergeRequests.m_size > 0)
        processIslandMergeRequests();
    hkMonitorTimer(g_hkTimerStPostCollideCB_002B1EDC);
    hkWorldCallbackUtil_firePostCollide_001B2660(this, info);
    hkMonitorTimer(g_hkTimerLt_002B0D44);
}

// Integration of the active islands (last first): an island that should sleep
// is deactivated, the others integrate; then the islands split, the deferred
// removals and clean-ups run, and the post-simulate listeners.
// Test: one dword poke sets both flags (+0x23C islands, +0x23D deactivation).
// PON_TEST: conv=thiscall args=ptr ret=void use=timers
// PON_TEST: poke=0x40000100:{0x3C888889|0x3F800000} poke=0x40000104:{0x42700000|0x3F800000}
// PON_TEST: poke=0x4F000280:{0x3E800000|0x3EAAAAAB} poke=0x4F00027C:{4|3}
// PON_TEST: poke=0x4F000124:{0|1} poke=0x4F00020C:{0|1} poke=0x4F00033C:{0|0x101|0x100|1}
// PON_TEST: poke=0x4F000108:0x40300100 poke=0x4F00010C:{0|1|2} poke=0x4F0001A0:{0|1}
// PON_TEST: stub=0x001B09F0:0x40500100 poke=0x40500100:{0|1}
// PON_TEST: poke=0x4F0001F4:{0|1} poke=0x4F000200:{0|1} poke=0x4F000218:{0|1} poke=0x4F000214:0x40600100
// PON_TEST: poke=0x40600100:0x40700100 poke=0x40700100:0x0029EA34 poke=0x40700106:{1|2}
PON_FUNC(0x001AA5F0) void hkWorld::simulate(const hkStepInfo& info) {
    hkMonitorTimer(g_hkTimerLtSimulate_002B1F40);
    hkWorld_setStepInfo(this, info, false);
    hkEmptyFunction_001D66A0();
    if (m_islandMergeRequests.m_size > 0)
        processIslandMergeRequests();
    if (m_entitiesToDeactivate.m_size != 0)
        processDeactivationList();
    m_entitiesToDeactivate.m_size = 0;
    m_locked = 1;
    for (int i = m_activeSimulationIslands.m_size - 1; i >= 0; i--) {
        hkSimulationIsland* island = m_activeSimulationIslands.m_data[i];
        hkBool deactivate;
        if (m_enableDeactivation && island->shouldDeactivate(&deactivate, info)->m_bool) {
            deactivateIsland(island);
        } else {
            island->integrate(&m_140);
            island->m_30 = 0;
        }
        if (m_islandPostIntegrateListeners.m_size != 0) {
            hkMonitorTimer(g_hkTimerTtPostIntegrateCb_002B1F2C);
            hkWorldCallbackUtil_fireIslandPostIntegrate_001B26F0(this, island, info);
            hkMonitorTimer(g_hkTimerEnd_002B0B44);
        }
    }
    if (m_enableSimulationIslands)
        splitSimulationIslands();
    m_locked = 0;
    if (m_entitiesToRemove.m_size != 0)
        removePendingEntities();
    if (m_constraintsToRemove.m_size != 0)
        removePendingConstraints();
    for (int i = 0; i < m_entitiesToCleanUp.m_size; i++) {
        m_entitiesToCleanUp.m_data[i]->removeNullEntries();
        m_entitiesToCleanUp.m_data[i]->removeReference();
    }
    m_entitiesToCleanUp.m_size = 0;
    hkMonitorTimer(g_hkTimerLt_002B0D44);
    hkMonitorTimer(g_hkTimerTtPostSimulateCb_002B1F18);
    hkWorldCallbackUtil_firePostSimulate_001B25C0(this, info);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// ---- construction and destruction ---------------------------------------------------------------
// The world's 8-byte object at +0x250 (vftable 0x002B1E9C: deleting destructor
// 0x001A7460 (folded with the backstepping listener's), slot 1 0x001B3220).
class hkWorldObject250 : public hkReferencedObject {
public:
    static void* operator new(unsigned int nbytes) {
        hkReferencedObject* b = (hkReferencedObject*)g_hkMemory_0037B1A0->allocateChunk(nbytes, 4);
        b->m_memSizeAndFlags = (u16)nbytes;
        return b;
    }
    virtual void vf01();   // 0x001B3220
};

// The defaults of the agent configuration (0x20 bytes, memory class 0x1A).
static inline hkCollisionAgentConfig* hkNewAgentConfig() {
    hkCollisionAgentConfig* c = (hkCollisionAgentConfig*)hkAllocateNoHeader(0x20, 0x1A);
    if (c != NULL) {
        c->m_useTims = 1;
        c->m_convexManifoldWeldTolerance = 0.1f;
        c->m_convexManifoldDriftTolerance = 0.1f;
        c->m_convexWelderCullingPlaneTolerance = 0.0f;
        c->m_boxBoxUseAggresiveCompletion = 1;
        c->m_iterativeLinearCastEarlyOutDistance = 0.01f;
        c->m_iterativeLinearCastMaxIterations = 20;
    }
    return c;
}

// Builds the world from its construction info: a version check of the caller's
// SDK (0x4F4C), the broad phase, its dispatcher and default listener, the
// collision dispatcher with the contact manager factories, a null filter, the
// collision input and agent configuration, the fixed island with the fixed
// rigid body, the solver parameters and backstepping.
// Test: the allocations (dispatcher, listener, factory, collision dispatcher,
// filter, input, agent configuration, island, rigid body, +0x250) may fail
// where the original tests for NULL (a NULL dispatcher, input or configuration
// is then written through: both builds fault there); the factory is deleted
// when the collision dispatcher kept no reference.
// dead: 0x001AADAC (the filter's NULL test). The filter was stored from its
// allocation, written to at 0x001AAC50 (NULL faults there); the stores before
// the re-read go to the input and configuration, separate allocations.
// PON_TEST: conv=thiscall args=ptr,{0x4F4C|0x4F4D} ret=ptr dead=0x001AADAC-0x001AADAD
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x0037B1A4:0x4E100000 poke=0x4E100000:0x0029F814
// PON_TEST: stub=0x00182EE0:{0x4E200100|0x4E200100|0}/{0x4E200200|0}/0x4E200300/0x4E200400/0x4E200500/{0x4E200600|0x4E200600|0}/{0x4E200700|0x4E200700|0}/0x4E200800/0x4E200900/0x4E200A00
// PON_TEST: poke=0x4E200300:0x002B3078 poke=0x4E200306:{1|2}
// PON_TEST: stub=0x00197BF0:0x4E200300 stub=0x0020C200:0x4E300100 stub=0x00206B20:0x4E300200 stub=0x001B1030:0x4E200800
// PON_TEST: poke=0x40000150:{0|1} poke=0x40000151:{0|1} poke=0x40000154:{0x3F800000|0x3C23D70A} poke=0x40000158:{0x3F000000|0x3F800000}
// PON_TEST: poke=0x4000014C:{1|4|8} poke=0x40000144:{0x3F19999A|0x3F800000} poke=0x40000114:{7|8|0xFFFFFFFF}
PON_FUNC(0x001AA8A0) hkWorld::hkWorld(const hkWorldCinfo& info, u32 sdkVersion) {
    hkArray_init(m_activeSimulationIslands);
    hkArray_init(m_inactiveSimulationIslands);
    hkArray_init(m_islandMergeRequests);
    hkArray_init(m_actionListeners);
    hkArray_init(m_entityListeners);
    hkArray_init(m_phantomListeners);
    hkArray_init(m_constraintListeners);
    hkArray_init(m_worldDeletionListeners);
    hkArray_init(m_islandActivationListeners);
    hkArray_init(m_worldPostSimulationListeners);
    hkArray_init(m_worldPostCollideListeners);
    hkArray_init(m_islandPostIntegrateListeners);
    hkArray_init(m_islandPostCollideListeners);
    hkArray_init(m_collisionListeners);
    hkArray_init(m_entitiesToRemove);
    hkArray_init(m_constraintsToRemove);
    hkArray_init(m_entitiesToDeactivate);
    hkArray_init(m_entitiesToCleanUp);
    hkArray_init(m_phantoms);
    if (sdkVersion != 0x4F4C) {
        char buf[0x200];
        hkOstream os(buf, 0x200, hkBool(true));
        os << g_hkWorldVersionText1_002B1F6C << 0x4F4C << g_hkWorldVersionText2_002B1F90 << sdkVersion
           << g_hkWorldVersionText3_002B1FB0;
        g_hkError_0037B1A4->errorMessage(g_hkErrorType_002B0440, 0x53C94B42, buf, g_hkWorldFile_002B1F58, 0xA62);
    }
    m_nextPhantomId = 1;
    m_nextFixedEntityId = 0x0FFFFFFF;
    m_gravity = info.m_gravity;
    m_enableSimulationIslands = info.m_enableSimulationIslands;
    m_enableDeactivation = info.m_enableDeactivation;
    m_highFrequencyDeactivationPeriod = info.m_highFrequencyDeactivationPeriod;
    m_lowFrequencyDeactivationPeriod = info.m_lowFrequencyDeactivationPeriod;
    m_broadPhaseMin = info.m_broadPhaseMin;
    m_broadPhaseMax = info.m_broadPhaseMax;
    m_broadPhaseNumMarkers = info.m_broadPhaseNumMarkers;
    m_broadPhase = hkBroadPhase_create_0020C200(&m_broadPhaseMin, &m_broadPhaseMax, info.m_broadPhaseNumMarkers);
    m_broadPhaseQuerySize = info.m_broadPhaseQuerySize;
    m_broadPhaseHalfQuerySize = info.m_broadPhaseQuerySize / 2;
    void* mem = hkAllocateNoHeader(0x104, 0x22);
    m_broadPhaseDispatcher = mem != NULL ? hkTypedBroadPhaseDispatcher_ctor_00206B20(mem) : NULL;
    void* listener = hkAllocateNoHeader(4, HK_MEMCLASS_CINFO);
    if (listener != NULL)
        *(const void**)listener = g_hkDefaultBroadPhaseListenerVftable_002B1E5C;
    m_defaultBroadPhaseListener = (hkBroadPhaseListener*)listener;
    m_broadPhaseDispatcher->m_28 = m_defaultBroadPhaseListener;
    m_broadPhaseDispatcher->m_44 = m_defaultBroadPhaseListener;
    m_broadPhaseDispatcher->m_48 = m_defaultBroadPhaseListener;
    hkContactMgrFactory* factory = new hkContactMgrFactory1(this);
    hkReferencedObject* d = (hkReferencedObject*)g_hkMemory_0037B1A0->allocateChunk(0x4DA8, 0x22);
    d->m_memSizeAndFlags = 0x4DA8;
    m_collisionDispatcher = hkCollisionDispatcher_ctor_00197BF0(d, (void*)&hkNullAgent_create_0019CD10, factory);
    factory->removeReference();
    m_collisionFilter = (hkCollisionFilter*)new hkNullCollisionFilter;
    hkProcessCollisionInput* input = (hkProcessCollisionInput*)hkAllocateNoHeader(0x10, 0x1A);
    if (input != NULL) {
        ((u32*)input)[0] = 0;
        ((u32*)input)[1] = 0;
        ((u32*)input)[2] = 0;
        ((u32*)input)[3] = 0;
    }
    m_collisionInput = input;
    ((hkCollisionDispatcher**)input)[0] = m_collisionDispatcher;
    m_collisionInput->m_tolerance = info.m_collisionTolerance;
    m_collisionInput->m_config = hkNewAgentConfig();
    m_collisionInput->m_config->m_convexManifoldWeldTolerance = info.m_convexManifoldWeldTolerance;
    m_collisionInput->m_config->m_convexManifoldDriftTolerance = info.m_convexManifoldDriftTolerance;
    m_collisionInput->m_config->m_convexWelderCullingPlaneTolerance = info.m_convexWelderCullingPlaneTolerance;
    m_collisionInput->m_config->m_convexWelderAcosTolerance = info.m_convexWelderAcosTolerance;
    m_collisionInput->m_config->m_useTims = info.m_useTims;
    m_collisionInput->m_config->m_boxBoxUseAggresiveCompletion = info.m_boxBoxUseAggresiveCompletion;
    m_collisionInput->m_config->m_iterativeLinearCastEarlyOutDistance = info.m_iterativeLinearCastEarlyOutDistance;
    m_collisionInput->m_config->m_iterativeLinearCastMaxIterations = info.m_iterativeLinearCastMaxIterations;
    hkInputShapeCollectionFilter(m_collisionInput) =
        m_collisionFilter != NULL ? (const void*)static_cast<const hkShapeCollectionFilter*>(m_collisionFilter)
                                  : NULL;
    setContactMgrFactories();
    m_fixedIsland = new hkSimulationIsland(this);
    m_fixedIsland->m_storageIndex = -1;
    m_fixedIsland->m_isActive = 0;
    m_fixedIsland->m_30 = 1;
    {
        // The info's destructor is inlined here (the game's out-of-line copy is
        // not called): the union keeps clang from calling it.
        union Local {
            hkRigidBodyCinfo info;
            Local() : info() {}
            ~Local() {}
        } local;
        hkFields(local.info).m_motionType = 7;
        hkFields(local.info).m_mass = 0.0f;
        m_fixedRigidBody = new hkRigidBody(&local.info);
        addEntity(m_fixedRigidBody);
        hkArray_free(hkFields(local.info).m_properties);
    }
    const u32* in = (const u32*)m_collisionInput;
    m_140 = in[0];
    m_shapeCollectionFilter = (const void*)in[1];
    m_148 = in[2];
    m_14C = in[3];
    m_160 = 1.0f;
    m_solverTau = info.m_solverTau;
    m_solverDamp = info.m_solverDamp;
    m_solverTauHalf = (f32)((x87)info.m_solverTau * 0.5f);
    m_solverIterations = info.m_solverIterations;
    m_178 = 0.99f;
    m_invSolverIterations = (f32)(1.0f / (x87)info.m_solverIterations);
    m_invSolverIterations2 = m_invSolverIterations;
    m_1A8 = m_178;
    m_stepDeltaTime = 0.0f;
    m_backstepListener = NULL;
    m_enableBackstepping = 0;
    m_backstepListenerAdded = 0;
    if (info.m_enableBackstepping) {
        hkBool cull;
        cull.m_bool = info.m_cullPenetratingPoints;
        enableBackstepping(cull);
    }
    f32 depth = info.m_backstepAllowPenetrationDepth;
    m_backstepAllowPenetrationDepth = depth;
    m_backstepIncrementalPenetration = (f32)((x87)depth * info.m_backstepIncrementalPenetration);
    m_minimumDivisibleDeltaTime = info.m_minimumDivisibleDeltaTime;
    m_250 = new hkWorldObject250;
    m_locked = 0;
    m_C0 = NULL;
    m_inCollide = 0;
}

// Adds a serialized object by its class: rigid body, phantom, constraint,
// action, or collision filter (with a refilter).
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x001854B0:0x40100100/0x40100200/0x40100300/0x40100400/0x40100500
// PON_TEST: poke=0x40100100:{0|1} poke=0x40100200:{0|1} poke=0x40100300:{0|1} poke=0x40100400:{0|1} poke=0x40100500:{0|1}
PON_FUNC(0x001AB050) void hkWorld::addObject(hkSerializable* object) {
    hkBool is;
    if (hkClass_isTypeOf_001854B0(&g_hkRigidBodyClass_0037B464, &is, object)->m_bool) {
        addEntity((hkEntity*)object);
        return;
    }
    if (hkClass_isTypeOf_001854B0(&g_hkPhantomClass_0037B694, &is, object)->m_bool) {
        addPhantom_001A8BE0((hkPhantom*)object);
        return;
    }
    if (hkClass_isTypeOf_001854B0(&g_hkConstraintClass_0037B66C, &is, object)->m_bool) {
        addConstraint((hkConstraint*)object);
        return;
    }
    if (hkClass_isTypeOf_001854B0(&g_hkActionClass_0037B644, &is, object)->m_bool) {
        addAction_001A8AE0((hkAction*)object);
        return;
    }
    if (hkClass_isTypeOf_001854B0(&g_hkCollisionFilterClass_0037B220, &is, object)->m_bool)
        setCollisionFilter((hkCollisionFilter*)object, hkBool(true));
}

// Removes everything (pending merges first; phantoms, the entities of the
// active, inactive and fixed islands, the fixed body), tells the deletion
// listeners, releases the broad phase, dispatchers, filter, input and helper
// objects, frees the lists, then runs hkSerializable's destructor inline
// (unregistering a registered name).
// Test: the stubbed removals shrink the lists the loops work on, as the real
// ones do: removePhantom (0x001A8D10) empties the phantom list, removeEntity
// (0x001A9F30) the active and inactive island lists and leaves 0 or 1 entity
// in the fixed island.
// PON_TEST: conv=thiscall ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x4F000124:{0|1}
// PON_TEST: poke=0x4F000220:0x40E00100 poke=0x4F000224:{0|1|2} poke=0x40E00100:0x40E00200 poke=0x40E00104:0x40E00300
// PON_TEST: out=0x001A8D10:*0x4F000224:{0}
// PON_TEST: poke=0x4F000108:0x41000100 poke=0x4F00010C:{0|1} poke=0x41000100:0x41100100 poke=0x4110013C:0x41200100
// PON_TEST: poke=0x41200100:0x41300100 poke=0x4F000114:0x41400100 poke=0x4F000118:{0|1|0} poke=0x41400100:0x41500100
// PON_TEST: poke=0x4150013C:0x41600100 poke=0x41600100:0x41700100
// PON_TEST: out=0x001A9F30:*0x4F00010C:{0} out=0x001A9F30:*0x4F000118:{0} out=0x001A9F30:*0x40500140:{0|1}
// PON_TEST: poke=0x4F0001F4:{0|1|2} poke=0x4F0001F0:0x40200100 poke=0x40200104:0x40400100
// PON_TEST: poke=0x40200100:0x40300100 poke=0x40300100:0x0029EA34 poke=0x40300106:{1|2}
// PON_TEST: poke=0x4F000138:0x40400100 poke=0x40400100:0x0029EA34 poke=0x40400106:{1|2}
// PON_TEST: poke=0x4F00012C:0x40500100 poke=0x40500100:0x002B2FDC poke=0x4050013C:0x41800100 poke=0x41800100:0x41900100
// PON_TEST: poke=0x4F000218:{0|1} poke=0x4F000214:0x40200100
// PON_TEST: poke=0x4F0001C4:0x40600100 poke=0x40600100:0x002B1E48 poke=0x40600106:{1|2}
// PON_TEST: poke=0x4F0001C8:0x40700100 poke=0x40700100:0x002B1E48 poke=0x40700106:{1|2}
// PON_TEST: poke=0x4F000350:0x40800100 poke=0x40800100:0x002B1E48 poke=0x40800106:{1|2}
// PON_TEST: poke=0x4F000238:{0|0x40900100} poke=0x4F00023C:{0|0x40A00100} poke=0x40A00100:0x002B1E48
// PON_TEST: poke=0x4F0001D0:0x40B00100 poke=0x40B00100:0x0029EFD4 poke=0x40B00106:{1|2}
// PON_TEST: poke=0x4F0001CC:0x40C00100 poke=0x4F000354:{0|0x40D00100} poke=0x40D00100:0x002B1E90
// PON_TEST: poke=0x4F000104:{0x260|0x8260}
PON_FUNC(0x001AB110) hkWorld::~hkWorld() {
    if (m_islandMergeRequests.m_size > 0)
        processIslandMergeRequests();
    m_locked = 0;
    while (m_phantoms.m_size > 0)
        removePhantom(m_phantoms.m_data[0]);
    hkBool result;
    while (m_activeSimulationIslands.m_size > 0)
        removeEntity(&result, m_activeSimulationIslands.m_data[0]->m_entities.m_data[0]);
    while (m_inactiveSimulationIslands.m_size > 0)
        removeEntity(&result, m_inactiveSimulationIslands.m_data[0]->m_entities.m_data[0]);
    if (m_entitiesToRemove.m_size != 0) {
        for (int i = 0; i < m_entitiesToRemove.m_size; i++)
            m_entitiesToRemove.m_data[i]->removeReference();
        m_entitiesToRemove.m_size = 0;
    }
    removeEntity(&result, m_fixedRigidBody);
    m_fixedRigidBody->removeReference();
    m_fixedRigidBody = NULL;
    while (m_fixedIsland->m_entities.m_size > 0)
        removeEntity(&result, m_fixedIsland->m_entities.m_data[0]);
    delete m_fixedIsland;
    m_fixedIsland = NULL;
    for (int i = 0; i < m_entitiesToCleanUp.m_size; i++) {
        m_entitiesToCleanUp.m_data[i]->removeNullEntries();
        m_entitiesToCleanUp.m_data[i]->removeReference();
    }
    m_entitiesToCleanUp.m_size = 0;
    hkWorldCallbackUtil_fireWorldDeleted_001B2390(this);
    m_broadPhase->removeReference();
    m_broadPhase = NULL;
    ((hkReferencedObject*)m_collisionDispatcher)->removeReference();
    m_collisionDispatcher = NULL;
    m_250->removeReference();
    hkTypedBroadPhaseDispatcher* d = m_broadPhaseDispatcher;
    if (d != NULL) {
        hkTypedBroadPhaseDispatcher_dtor_00206960(d);
        g_hkMemory_0037B1A0->deallocateChunk(d, 0x104, 0x22);
    }
    delete m_defaultBroadPhaseListener;
    m_collisionFilter->removeReference();
    g_hkMemory_0037B1A0->deallocateChunk(m_collisionInput->m_config, 0x20, 0x1A);
    g_hkMemory_0037B1A0->deallocateChunk(m_collisionInput, 0x10, 0x1A);
    delete m_backstepListener;
    hkArray_free(m_phantoms);
    hkArray_free(m_entitiesToCleanUp);
    hkArray_free(m_entitiesToDeactivate);
    hkArray_free(m_constraintsToRemove);
    hkArray_free(m_entitiesToRemove);
    hkArray_free(m_collisionListeners);
    hkArray_free(m_islandPostCollideListeners);
    hkArray_free(m_islandPostIntegrateListeners);
    hkArray_free(m_worldPostCollideListeners);
    hkArray_free(m_worldPostSimulationListeners);
    hkArray_free(m_islandActivationListeners);
    hkArray_free(m_worldDeletionListeners);
    hkArray_free(m_constraintListeners);
    hkArray_free(m_phantomListeners);
    hkArray_free(m_entityListeners);
    hkArray_free(m_actionListeners);
    hkArray_free(m_islandMergeRequests);
    hkArray_free(m_inactiveSimulationIslands);
    hkArray_free(m_activeSimulationIslands);
    // ~hkSerializable, inlined.
    if (m_memSizeAndFlags & 0x8000) {
        m_memSizeAndFlags &= 0x7FFF;
        hkSerializable_vf02_00182A10(this, 0);
    }
}
