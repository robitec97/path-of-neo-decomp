// hkSimulationIsland.cpp - Havok dynamics library: the simulation island
// (0x001AFE40-0x001B1E5F): a group of entities that interact (actions,
// constraints, collision agents), integrated, collided and deactivated together.
//
// One object file: its .rdata (0x002B2FC0-0x002B3047) holds FLT_MAX
// (0x002B2FC0), the timer names ("TtIntegrate", "StExamine", "St3AxisSweep",
// "StCalcAabbs", "LtBroadPhase", "TtNarrowPhase") and the island's vftables
// (0x002B2FDC; the broad phase listener's 0x002B2FD0). The class is declared
// in Matrix/Shared/havok/HavokLib.h (the game's view of it); field and method
// names are descriptive (hypotheses) unless a comment gives the evidence. The
// island is the world's broad phase listener while it processes pairs
// (processPairs): the dispatcher calls addCollisionPair / removeCollisionPair
// on its +0x1C part, which merge the pairs into the sorted agent list through
// the cursors m_9C / m_A0 / m_A4.
#include "havok/hkdynamics/hkdynamics.h"
#include "havok/hkcollide/hkCollisionDispatcher.h"

// ---- .rdata of this object --------------------------------------------------------------------
extern const f32 g_hkFltMax_002B2FC0;                          // FLT_MAX
PON_REF(0x002B2FC0, &g_hkFltMax_002B2FC0);
extern const char g_hkTimerTtIntegrate_002B2FC4[];             // "TtIntegrate"
PON_REF(0x002B2FC4, &g_hkTimerTtIntegrate_002B2FC4);
extern const char g_hkTimerStExamine_002B2FF4[];               // "StExamine"
PON_REF(0x002B2FF4, &g_hkTimerStExamine_002B2FF4);
extern const char g_hkTimerSt3AxisSweep_002B3000[];            // "St3AxisSweep"
PON_REF(0x002B3000, &g_hkTimerSt3AxisSweep_002B3000);
extern const char g_hkTimerStCalcAabbs_002B3010[];             // "StCalcAabbs"
PON_REF(0x002B3010, &g_hkTimerStCalcAabbs_002B3010);
extern const char g_hkTimerLtBroadPhase_002B301C[];            // "LtBroadPhase"
PON_REF(0x002B301C, &g_hkTimerLtBroadPhase_002B301C);
extern const char g_hkTimerTtNarrowPhase_002B3034[];           // "TtNarrowPhase"
PON_REF(0x002B3034, &g_hkTimerTtNarrowPhase_002B3034);

// ---- other library code ------------------------------------------------------------------------------
// The constraint solver step (cdecl; src/havok/hkconstraintsolver/, outside
// this block): the step info, the world's solver info (+0x160) and +0x190,
// the gravity, the island and its entities and constraints.
void hkSolve_001B5D30(const hkStepInfo* step, const void* solverInfo, const void* solverData, const hkVector4* gravity,
                      hkSimulationIsland* island, hkEntity** entities, int numEntities, hkConstraint** constraints,
                      int numConstraints);
PON_REF(0x001B5D30, &hkSolve_001B5D30);

// The local arrays of hkWorld.cpp (explicit specializations defined there).
template <> hkLocalArray<hkBroadPhaseHandlePair>::hkLocalArray(int n);   // 0x001A7D60
template <> hkLocalArray<hkBroadPhaseHandlePair>::~hkLocalArray();       // 0x001A7DF0
template <> hkLocalArray<hkIslandAgentEntry>::hkLocalArray(int n);       // 0x001A80F0
template <> hkLocalArray<hkIslandAgentEntry>::~hkLocalArray();           // 0x001A8180

// ---- the interfaces as this file calls them (views; slot names hypotheses) --------------------------------
// The motion (hkEntity::m_motion): slot 29 (+0x74) moves it to a time of the
// step (the backstepping bisection; 0x001B5AE0 for hkMotion's vftable
// 0x002B32A8); +0x7C its current time.
class hkIslandMotionSlots {
public:
    virtual void s00();
    virtual void s01();
    virtual void s02();
    virtual void s03();
    virtual void s04();
    virtual void s05();
    virtual void s06();
    virtual void s07();
    virtual void s08();
    virtual void s09();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void s17();
    virtual void s18();
    virtual void s19();
    virtual void s20();
    virtual void s21();
    virtual void s22();
    virtual void s23();
    virtual void s24();
    virtual void s25();
    virtual void s26();
    virtual void s27();
    virtual void s28();
    virtual void setStepPosition(f32 position, f32 timeStep);   // slot 29 (+0x74)
};
static inline f32& hkMotionTime(hkMotion* m) {
    return *(f32*)((u8*)m + 0x7C);
}

// The entity's deactivator (hkEntity +0x54; vftable 0x002B3204): slots 5 / 6
// answer for the high / low frequency check.
class hkDeactivatorSlots {
public:
    virtual void s00();
    virtual void s01();
    virtual void s02();
    virtual void s03();
    virtual void s04();
    virtual hkBool* shouldDeactivateHighFrequency(hkBool* result, hkEntity* entity);   // slot 5
    virtual hkBool* shouldDeactivateLowFrequency(hkBool* result, hkEntity* entity);    // slot 6
};

// The broad phase: slot 5 updates the AABBs of several handles and reports the
// new and removed pairs.
class hkBroadPhaseSlots {
public:
    virtual void s00();
    virtual void s01();
    virtual void s02();
    virtual void s03();
    virtual void s04();
    virtual void updateAabbs(void** handles, hkAabb* aabbs, int numHandles, hkArray<hkBroadPhaseHandlePair>& newPairs,
                             hkArray<hkBroadPhaseHandlePair>& delPairs);   // slot 5
};

// A contact manager (the agent's +8): slot 3 processes the agent's points,
// slot 4 deletes it (report manager 0x002B304C / simple constraint manager
// 0x002B3080: 0x001B30F0).
class hkContactMgrSlots {
public:
    virtual void s00();
    virtual void s01();
    virtual void s02();
    virtual void processContact(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                hkProcessCollisionOutput& output);   // slot 3
    virtual void release();                                           // slot 4
};

// The world's 8-byte object at +0x250 (vftable 0x002B1E9C): slot 1
// (0x001B3220) tells whether the pair needs backstepping.
class hkWorldObject250Slots {
public:
    virtual void s00();
    virtual hkBool* query(hkBool* result, const hkCollidable* a, const hkCollidable* b);   // slot 1
};

// A constraint's entities and island.
struct hkIslandConstraintView {
    u8 m_00[0x0C];
    hkEntity* m_entityA;            // 0x0C
    hkEntity* m_entityB;            // 0x10
    hkSimulationIsland* m_island;   // 0x14
};

// ---- small helpers (inline in the original) -----------------------------------------------------------
// A broad phase handle's collidable and owner (agent entries hold non-NULL handles).
static inline hkCollidable* hkEntryCollidable(const void* handle) {
    return (hkCollidable*)((u8*)handle - 0x10);
}
static inline hkEntity* hkEntryOwner(const void* handle) {
    return (hkEntity*)hkEntryCollidable(handle)->m_owner;
}
static inline u32 hkHandleId(const void* handle) {
    return ((const u32*)handle)[1];
}
// The collidable of a pair handle that may be NULL (the barrier keeps the test).
static inline hkCollidable* hkPairCollidable(const void* handle) {
    __asm__("" : "+r"(handle));
    return hkHandleCollidable(handle);
}
// hkArray::removeAtAndCopy.
template <typename T>
static inline void hkArray_removeAtAndCopy(hkArray<T>& a, int index) {
    a.m_size--;
    for (int i = index; i < a.m_size; i++)
        a.m_data[i] = a.m_data[i + 1];
}
// hkArray::expandOne.
template <typename T>
static inline T& hkArray_expandOne(hkArray<T>& a) {
    hkArray_setSize(a, a.m_size + 1);
    return a.m_data[a.m_size - 1];
}
// Releases an agent and its contact manager.
static inline void hkReleaseAgent(hkIslandAgent* agent) {
    hkIslandAgent* mgr = agent->m_contactMgr;
    agent->release();
    mgr->vf04();
}
// A buffer on the memory manager's stack (hkLocalBuffer, inline).
static inline void* hkStackAllocate(int nbytes) {
    hkMemory* mem = g_hkMemory_0037B1A0;
    if (nbytes > mem->m_stackFree)
        return mem->allocateStack(nbytes);
    void* p = mem->m_stackCurrent;
    mem->m_stackCurrent += nbytes;
    mem->m_stackFree -= nbytes;
    return p;
}
static inline void hkStackDeallocate(void* p, int nbytes) {
    hkMemory* mem = g_hkMemory_0037B1A0;
    if (nbytes == 0 || ((u8*)p != mem->m_stackData && mem->m_stackData != 0)) {
        mem->m_stackCurrent -= nbytes;
        mem->m_stackFree += nbytes;
    } else {
        mem->deallocateStack(p, nbytes);
    }
}
// The step info inside the islands' collision input (world +0x150 = input + 0x10).
static inline const hkStepInfo& hkInputStep(const void* input) {
    return *(const hkStepInfo*)((const u8*)input + 0x10);
}

// ---- the constraint owner slots ----------------------------------------------------------------------------
// Slot 2: a constraint's info is added (the largest of its first two words, the
// sums of words 1-3).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void
PON_FUNC(0x001AFE40) void hkSimulationIsland::addConstraintInfo(hkConstraint* constraint, hkConstraintInfo& info) {
    s32 m = (s32)info.m_data[0];
    if (m_08 > m)
        m = m_08;
    m_08 = m;
    if (!(m > (s32)info.m_data[1]))
        m = (s32)info.m_data[1];
    m_08 = m;
    m_0C += info.m_data[1];
    m_10 += info.m_data[2];
    m_18 += info.m_data[3];
}

// Slot 3: removed (the largest stays).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void
PON_FUNC(0x001AFE90) void hkSimulationIsland::removeConstraintInfo(hkConstraint* constraint, hkConstraintInfo& info) {
    m_0C -= info.m_data[1];
    m_10 -= info.m_data[2];
    m_18 -= info.m_data[3];
}

// Slots 4 / 5: the entities' motion counts.
// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x001AFEC0) void hkSimulationIsland::addMotionCount(int n) {
    m_14 += n;
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x001AFED0) void hkSimulationIsland::removeMotionCount(int n) {
    m_14 -= n;
}

// ---- entities, constraints, actions ---------------------------------------------------------------------
// The entity leaves: the last entity takes its place (and index), the motion
// count is added negated through slot 4, the island is marked changed.
// PON_TEST: conv=thiscall args=0x40000100 ret=void poke=0x4F000100:0x002B2FDC
// PON_TEST: poke=0x4F00013C:0x40100100 poke=0x4F000140:{1|2|3} poke=0x40000158:{0|1|2}
// PON_TEST: poke=0x40100100:0x40200100 poke=0x40100104:0x40000100 poke=0x40100108:0x40300100
// PON_TEST: poke=0x4000013C:0x40400100 poke=0x40400100:0x002B32A8
PON_FUNC(0x001AFEE0) void hkSimulationIsland::removeEntity(hkEntity* entity) {
    m_entities.m_data[entity->m_058] = m_entities.m_data[m_entities.m_size - 1];
    m_entities.m_data[entity->m_058]->m_058 = entity->m_058;
    m_entities.m_size--;
    entity->m_island = NULL;
    entity->m_058 = -1;
    addMotionCount(-entity->m_motion->vf05());
    m_28 = 1;
}

// Slot 1: the constraint leaves (ordered removal), its info is removed, the
// island is marked changed, the constraint forgets the island and loses the
// island's reference.
// PON_TEST: conv=thiscall args=0x40000100 ret=void poke=0x4F000100:0x002B2FDC poke=0x40000100:0x002B2428
// PON_TEST: poke=0x4F000158:0x40100100 poke=0x4F00015C:{1|2|3}
// PON_TEST: poke=0x40100100:{0x40000100|0x40200100} poke=0x40100104:{0x40200100|0x40000100} poke=0x40100108:0x40000100
// PON_TEST: poke=0x40000106:{1|2}
PON_FUNC(0x001AFF40) void hkSimulationIsland::removeConstraint(hkConstraint* constraint) {
    int i = hkArray_indexOf(m_constraints, constraint);
    hkArray_removeAtAndCopy(m_constraints, i);
    hkConstraintInfo info;
    constraint->getConstraintInfo(info);
    removeConstraintInfo(constraint, info);
    m_28 = 1;
    ((hkIslandConstraintView*)constraint)->m_island = NULL;
    hkRemoveReference(constraint);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=void
// PON_TEST: poke=0x4F00014C:0x40100100 poke=0x4F000150:{1|2|3}
// PON_TEST: poke=0x40100100:{0x40000100|0x40200100} poke=0x40100104:{0x40200100|0x40000100} poke=0x40100108:0x40000100
PON_FUNC(0x001B0880) void hkSimulationIsland::removeAction(hkAction* action) {
    int i = hkArray_indexOf(m_actions, action);
    hkArray_removeAtAndCopy(m_actions, i);
    action->m_10 = 0;
    m_28 = 1;
}

// A pair for an island that has not been integrated yet.
// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F000174:0x40300100 poke=0x4F000178:{0|1|3} poke=0x4F00017C:{1|3|4|0x80000003}
PON_FUNC(0x001B0B10) void hkSimulationIsland::addPendingPair(const hkBroadPhaseHandlePair& pair) {
    hkArray_pushBack(m_74, pair);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=void poke=0x4F000100:0x002B2FDC
// PON_TEST: poke=0x4F00013C:0x40300100 poke=0x4F000140:{0|1|3} poke=0x4F000144:{1|3|4|0x80000003}
// PON_TEST: poke=0x4000013C:0x40400100 poke=0x40400100:0x002B32A8
PON_FUNC(0x001B0B50) void hkSimulationIsland::addEntity(hkEntity* entity) {
    entity->m_island = this;
    hkArray_pushBack(m_entities, entity);
    entity->m_058 = m_entities.m_size - 1;
    addMotionCount(entity->m_motion->vf05());
}

// The island takes a reference to the constraint.
// PON_TEST: conv=thiscall args=0x40000100 ret=void poke=0x4F000100:0x002B2FDC poke=0x40000100:0x002B2428
// PON_TEST: poke=0x4F000158:0x40300100 poke=0x4F00015C:{0|1|3} poke=0x4F000160:{1|3|4|0x80000003}
PON_FUNC(0x001B0BB0) void hkSimulationIsland::addConstraint(hkConstraint* constraint) {
    hkArray_pushBack(m_constraints, constraint);
    hkConstraintInfo info;
    constraint->getConstraintInfo(info);
    addConstraintInfo(constraint, info);
    hkAddReference(constraint);
    ((hkIslandConstraintView*)constraint)->m_island = this;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=void
// PON_TEST: poke=0x4F00014C:0x40300100 poke=0x4F000150:{0|1|3} poke=0x4F000154:{1|3|4|0x80000003}
PON_FUNC(0x001B0C20) void hkSimulationIsland::addAction(hkAction* action) {
    hkArray_pushBack(m_actions, action);
    action->m_10 = (u32)this;
}

// ---- integration and deactivation -------------------------------------------------------------------------
// The actions apply, then the entities integrate: each motion's velocity (with
// the world's gravity), then its position; with constraints the solver does
// both. `input` is the world's +0x140 (the step info at +0x10).
// PON_FIXTURE timers: poke=0x003969DC:{0x4C000000|0x4C000100} poke=0x003969E0:{0x4C000100|0x4C000000|0x4C010000}
// PON_TEST: conv=thiscall args=ptr ret=void use=timers poke=0x4F000120:0x40800100
// PON_TEST: poke=0x4F00014C:0x40100100 poke=0x4F000150:{0|1|2}
// PON_TEST: poke=0x40100100:0x40200100 poke=0x40100104:0x40200200 poke=0x40200100:0x0029EAA8 poke=0x40200200:0x0029EAA8
// PON_TEST: poke=0x4F00015C:{0|0|2} poke=0x4F000158:0x40500100
// PON_TEST: poke=0x4F00013C:0x40300100 poke=0x4F000140:{0|1|2}
// PON_TEST: poke=0x40300100:0x40400100 poke=0x40300104:0x40400200
// PON_TEST: poke=0x4040013C:0x40600100 poke=0x4040023C:0x40600200 poke=0x40600100:0x002B32A8 poke=0x40600200:0x002B32A8
PON_FUNC(0x001B08E0) void hkSimulationIsland::integrate(const void* input) {
    const hkStepInfo& step = hkInputStep(input);
    for (hkAction **a = m_actions.m_data, **end = m_actions.m_data + m_actions.m_size; a != end; a++)
        (*a)->applyAction(&step);
    if (m_constraints.m_size == 0) {
        hkMonitorTimer(g_hkTimerTtIntegrate_002B2FC4);
        for (int i = m_entities.m_size - 1; i >= 0; i--) {
            hkMotion* motion = m_entities.m_data[i]->m_motion;
            motion->integrateVelocity(step, m_world->m_gravity);
            motion->integratePosition(step);
        }
        hkMonitorTimer(g_hkTimerEnd_002B0B44);
    } else {
        hkSolve_001B5D30(&step, (const u8*)input + 0x20, (const u8*)input + 0x50, &m_world->m_gravity, this,
                         m_entities.m_data, m_entities.m_size, m_constraints.m_data, m_constraints.m_size);
    }
}

// The deactivation timers advance by the step. When the high-frequency period
// has passed (minus the period) and every entity's deactivator agrees, the
// island deactivates after 5 such checks in a row (the counter restarts);
// else the low-frequency period, whose check deactivates at once (the
// counter is kept). x87 sums as the original.
// The world 0x40800100: periods (+0x30 / +0x34); entities with deactivators
// (vftable 0x002B3204) or none.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr poke=0x4F000120:0x40800100
// PON_TEST: poke=0x40100100:{0x3C888889|0x3F800000|0x3E000000} poke=0x4F000134:{0|0x3F000000|0x40000000|0x7FC00000}
// PON_TEST: poke=0x4F000138:{0|0x3F400000|0x40400000|0x7FC00000} poke=0x40800130:{0x3F000000|0x3F800000|0x7FC00000}
// PON_TEST: poke=0x40800134:{0x40000000|0x3F000000|0x7FC00000} poke=0x4F00012C:{0|4|5|6|0xFF}
// PON_TEST: poke=0x4F00013C:0x40300100 poke=0x4F000140:{0|1|2}
// PON_TEST: poke=0x40300100:0x40400100 poke=0x40300104:0x40400200
// PON_TEST: poke=0x40400154:{0x40500100|0} poke=0x40400254:0x40500100 poke=0x40500100:0x002B3204
// PON_TEST: stub=0x001B3AB0:{0x40600100|0x40600200} stub=0x001B3B80:{0x40600100|0x40600200}
// PON_TEST: poke=0x40600100:{0|1} poke=0x40600200:1
PON_FUNC(0x001B09F0) hkBool* hkSimulationIsland::shouldDeactivate(hkBool* result, const hkStepInfo& info) {
    m_34 = (f32)((x87)info.m_deltaTime + m_34);
    f32 lowTime = (f32)((x87)m_38 + info.m_deltaTime);
    m_38 = lowTime;
    hkWorld* world = m_world;
    bool high = m_34 > world->m_highFrequencyDeactivationPeriod;
    bool low = lowTime > world->m_lowFrequencyDeactivationPeriod;
    if (high) {
        m_34 = (f32)((x87)m_34 - world->m_highFrequencyDeactivationPeriod);
        u8 all = 1;
        for (int i = 0; i < m_entities.m_size; i++) {
            hkEntity* e = m_entities.m_data[i];
            hkBool r;
            if (e->m_054 == 0 || !((hkDeactivatorSlots*)e->m_054)->shouldDeactivateHighFrequency(&r, e)->m_bool)
                all = 0;
        }
        if (all) {
            if (m_2C < 5) {
                m_2C++;
                result->m_bool = 0;
                return result;
            }
            m_2C = 0;
            result->m_bool = 1;
            return result;
        }
    } else if (low) {
        m_38 = (f32)((x87)lowTime - world->m_lowFrequencyDeactivationPeriod);
        u8 all = 1;
        for (int i = 0; i < m_entities.m_size; i++) {
            hkEntity* e = m_entities.m_data[i];
            hkBool r;
            if (e->m_054 == 0 || !((hkDeactivatorSlots*)e->m_054)->shouldDeactivateLowFrequency(&r, e)->m_bool)
                all = 0;
        }
        if (all) {
            result->m_bool = 1;
            return result;
        }
    }
    result->m_bool = 0;
    return result;
}

// ---- broad phase pairs ---------------------------------------------------------------------------------
// The agent entries' order: by the handles' ids (A, then B).
static inline bool hkEntryLessThanPair(const hkIslandAgentEntry& e, const hkBroadPhaseHandlePair& pair) {
    u32 a = e.m_handleA[1];
    if (a < hkHandleId(pair.m_a))
        return true;
    return a == hkHandleId(pair.m_a) && e.m_handleB[1] < hkHandleId(pair.m_b);
}
static inline bool hkEntryIsPair(const hkIslandAgentEntry& e, const hkBroadPhaseHandlePair& pair) {
    return e.m_handleA[1] == hkHandleId(pair.m_a) && e.m_handleB[1] == hkHandleId(pair.m_b);
}

// The listener's new pair (this = the island's +0x1C): the old entries
// before it are copied; an existing entry ends; else a new entry: the other
// island is activated, an island that has not been integrated yet keeps the
// pair for later, islands of two non-fixed entities are merged; the contact
// manager comes from the dispatcher's factory for the two collision
// responses, the agent from its table for the two shape types; without
// either the manager deletes itself. +0x0C: -1 when both entities are fixed or
// keyframed (motion type 6), else the world's +0x250 query decides (0 / -1).
// Fixtures (shared with removeCollisionPair): the island 0x4F000100 (this
// 0x4F00011C), its world 0x40800100; handles h1 0x41000110, h2 0x41000210,
// h3 0x41000310 (ids 1, 2, 3; collidables 0x41000100-0x41000300, shapes
// 0x41100100-0x41100300 with a fake vftable, owners: entities 0x41200100-
// 0x41200300); the island's old entries 0x40900100 (h1/h2, h1/h3, h2/h3),
// cursors over 0-3 of them; agents 0x41900100 (fake vftable 0x4A1A1000) with
// the contact manager 0x41900200 (fake vftable 0x4A1A1100); the new entries
// go to 0x40B00100.
// PON_FIXTURE handles: poke=0x4F000120:0x40800100 poke=0x4F0001A4:0x40B00100
// PON_FIXTURE handles: poke=0x41000114:1 poke=0x41000214:2 poke=0x41000314:3
// PON_FIXTURE handles: poke=0x41000100:0x41100100 poke=0x41000200:0x41100200 poke=0x41000300:0x41100300
// PON_FIXTURE handles: poke=0x41000120:0x41200100 poke=0x41000220:0x41200200 poke=0x41000320:0x41200300
// PON_FIXTURE handles: poke=0x40900100:0x41000110 poke=0x40900104:0x41000210 poke=0x40900108:{0x41900100|0}
// PON_FIXTURE handles: poke=0x40900110:0x41000110 poke=0x40900114:0x41000310 poke=0x40900118:0x41900100
// PON_FIXTURE handles: poke=0x40900120:0x41000210 poke=0x40900124:0x41000310 poke=0x40900128:{0|0x41900100}
// PON_FIXTURE handles: poke=0x4F00019C:{0x40900100|0x40900110|0x40900130|0x40900100} poke=0x4F0001A0:{0x40900130|0x40900120|0x40900110}
// PON_FIXTURE handles: poke=0x41900100:0x4A1A1000 poke=0x41900108:0x41900200 poke=0x41900200:0x4A1A1100
// PON_FIXTURE handles: poke=0x4A1A1010:0x5C1A1010 poke=0x4A1A1014:0x5C1A1014 poke=0x4A1A110C:0x5C1A110C poke=0x4A1A1110:0x5C1A1110
// The pair (h1/h2, h2/h1 or h1/h3); the entities' islands (this one, 0x41300100,
// 0x41400100), fixed flags, collision responses and motions 0x41500100-
// 0x41500300 (vftable 0x002B32A8; getType stubbed); the dispatcher 0x40C00100
// (behind the input 0x40A00100) with the factory 0x40D00100 for every
// response pair and the agent creation function 0x5C1A3000 for shape types
// 4 / 6; the world's +0x250 object 0x40E00100 (vftable 0x002B1E9C).
// PON_FIXTURE np2: poke=0x40000100:{0x41000110|0x41000210|0x41000110|0|0x41000110} poke=0x40000104:{0x41000210|0x41000110|0x41000310|0x41000210|0}
// PON_FIXTURE np2: poke=0x41200144:{0x4F000100|0x41300100|0x41300100|0x4F000100} poke=0x41200244:{0x41300100|0x4F000100|0x41300100}
// PON_FIXTURE np2: poke=0x41200344:0x41400100 poke=0x41300124:{0xFFFFFFFF|1|2} poke=0x41300129:{0|1} poke=0x41300130:{0|1|1}
// PON_FIXTURE np2: poke=0x41400124:{1|0xFFFFFFFF} poke=0x41400129:{1|0} poke=0x41400130:{1|1|0}
// PON_FIXTURE np2: poke=0x41200140:{0|0|1} poke=0x41200240:{0|1|0} poke=0x41200340:{0|1}
// PON_FIXTURE np2: poke=0x41200148:{0|1} poke=0x41200248:{0|2} poke=0x41200348:{2|0}
// PON_FIXTURE np2: poke=0x4120013C:0x41500100 poke=0x4120023C:0x41500200 poke=0x4120033C:0x41500300
// PON_FIXTURE np2: poke=0x41500100:0x002B32A8 poke=0x41500200:0x002B32A8 poke=0x41500300:0x002B32A8 stub=0x0019A0A0:{1|6|6}
// PON_FIXTURE np2: poke=0x4F000198:0x40A00100 poke=0x40A00100:0x40C00100
// PON_FIXTURE np2: poke=0x40C0010C:0x40D00100 poke=0x40C00110:0x40D00100 poke=0x40C00114:0x40D00100
// PON_FIXTURE np2: poke=0x40C0012C:0x40D00100 poke=0x40C00130:0x40D00100 poke=0x40C00134:0x40D00100
// PON_FIXTURE np2: poke=0x40C0014C:0x40D00100 poke=0x40C00150:0x40D00100 poke=0x40C00154:0x40D00100
// PON_FIXTURE np2: poke=0x40D00100:0x4A1A1200 poke=0x4A1A1204:0x5C1A1204 stub=0x5C1A1204:0x41900200
// PON_FIXTURE np2: poke=0x41100100:0x4A1A2000 poke=0x41100200:0x4A1A2000 poke=0x41100300:0x4A1A2000 poke=0x4A1A2014:0x5C1A2014
// PON_FIXTURE np2: stub=0x5C1A2014:{4|6|6|4}
// PON_FIXTURE np2: poke=0x40C0049C:0x5C1A3000 poke=0x40C004A4:0x5C1A3000 poke=0x40C0059C:0x5C1A3000 poke=0x40C005A4:0x5C1A3000
// PON_FIXTURE np2: stub=0x5C1A3000:{0|0x41900100|0x41900100|0x41A00100} poke=0x41A00108:0
// PON_FIXTURE np2: poke=0x40800350:0x40E00100 poke=0x40E00100:0x002B1E9C stub=0x001B3220:0x40F00100 poke=0x40F00100:{0|1}
// A NULL handle (never passed by the dispatcher) reads page 0: the shape at 0,
// the id at 4, the owner at 0x20 (entity 0x41200300).
// PON_TEST: conv=thiscall this=0x4F00011C args=0x40000100 ret=void use=handles use=np2 poke=0x4F00016C:{0|2|1}
// PON_TEST: poke=0x00000000:0x41100300 poke=0x00000004:{1|3} poke=0x00000020:0x41200300
PON_FUNC(0x001B0C60) void hkSimulationIsland::addCollisionPair(const hkBroadPhaseHandlePair& pair) {
    while (m_9C < m_A0) {
        if (!hkEntryLessThanPair(*m_9C, pair))
            break;
        *m_A4 = *m_9C;
        m_A4++;
        m_9C++;
    }
    if (m_agents.m_size != 0 && m_9C != m_A0 && hkEntryIsPair(*m_9C, pair))
        return;
    hkIslandAgentEntry* entry = m_A4;
    hkCollidable* a = hkPairCollidable(pair.m_a);
    hkCollidable* b = hkPairCollidable(pair.m_b);
    entry->m_handleA = (const u32*)hkBroadPhaseHandleOf(a);
    entry->m_handleB = (const u32*)hkBroadPhaseHandleOf(b);
    hkEntity* entityA = (hkEntity*)a->m_owner;
    hkEntity* entityB = (hkEntity*)b->m_owner;
    if (entityA->m_island != entityB->m_island) {
        hkSimulationIsland* other = entityA->m_island == this ? entityB->m_island : entityA->m_island;
        if (other->m_storageIndex != -1 && !other->m_isActive)
            m_world->activateIsland_001A72B0(other);
        if (!other->m_30) {
            other->addPendingPair(pair);
            return;
        }
        if (!entityA->m_fixed && !entityB->m_fixed)
            m_world->addIslandMergeRequest(entityA, entityB);
    }
    const hkCollisionInput* input = (const hkCollisionInput*)m_98;
    hkCollisionDispatcher* dispatcher = *(hkCollisionDispatcher* const*)input;
    hkContactMgrFactory* factory =
        (hkContactMgrFactory*)dispatcher->m_qualityObjects[(s8)entityA->m_collisionResponse][(s8)entityB->m_collisionResponse];
    hkContactMgrSlots* mgr = (hkContactMgrSlots*)factory->createContactMgr(a, b, input);
    const hkCollisionInput* input2 = (const hkCollisionInput*)m_98;
    hkCollisionDispatcher* dispatcher2 = *(hkCollisionDispatcher* const*)input2;
    int typeA = a->m_shape->getType();
    int typeB = b->m_shape->getType();
    hkCollisionAgent* agent =
        dispatcher2->m_createFuncs[typeA][typeB](*(const hkCdBody*)a, *(const hkCdBody*)b, *input2, (hkContactMgr*)mgr);
    entry->m_agent = (hkIslandAgent*)agent;
    if (agent == NULL || agent->m_contactMgr == NULL) {
        entry->m_agent = NULL;
        mgr->release();
    } else {
        hkEntity* ownerA = (hkEntity*)a->m_owner;
        hkEntity* ownerB = (hkEntity*)b->m_owner;
        if ((ownerA->m_motion->getType() == 6 || ownerA->m_fixed) &&
            (ownerB->m_motion->getType() == 6 || ownerB->m_fixed)) {
            entry->m_0C = (u32)-1;
        } else {
            hkBool r;
            entry->m_0C = ((hkWorldObject250Slots*)m_world->m_250)->query(&r, a, b)->m_bool ? 0 : (u32)-1;
        }
    }
    m_A4++;
}

// The listener's removed pair: found in the merge, the old entries before it
// are copied and its agent released; else it is removed from either entity's
// island's pending pairs (swap with the last) or from the other island's
// agent list (ordered). The island is marked changed.
// The pair (h1/h2, h1/h3, h2/h3 or h2/h1; fixture `handles` above); the
// entities' islands (this one, 0x41300100, 0x41400100) with pending pairs
// (0x41700100 / 0x41700200) and agent lists (0x41800100 / 0x41800200).
// PON_FIXTURE rp: poke=0x40000100:{0x41000110|0x41000110|0x41000210|0x41000210|0|0x41000110} poke=0x40000104:{0x41000210|0x41000310|0x41000310|0x41000110|0x41000210|0}
// PON_FIXTURE rp: poke=0x41200144:{0x4F000100|0x41300100} poke=0x41200244:{0x41300100|0x4F000100|0x41400100}
// PON_FIXTURE rp: poke=0x41200344:{0x41400100|0x4F000100}
// PON_FIXTURE rp: poke=0x41300174:0x41700100 poke=0x41300178:{0|1|2|3} poke=0x41400174:0x41700200 poke=0x41400178:{0|1|2|3}
// PON_FIXTURE rp: poke=0x41700110:0x41000110 poke=0x41700114:0x41000210 poke=0x41700210:0x41000210 poke=0x41700214:0x41000310
// PON_FIXTURE rp: poke=0x41700100:{0x41000110|0x41000210} poke=0x41700104:{0x41000210|0x41000310}
// PON_FIXTURE rp: poke=0x41700108:0x41000310 poke=0x4170010C:0x41000210
// PON_FIXTURE rp: poke=0x41700200:{0x41000110|0x41000210} poke=0x41700204:0x41000310
// PON_FIXTURE rp: poke=0x41700208:0x41000210 poke=0x4170020C:0x41000110
// PON_FIXTURE rp: poke=0x41300168:0x41800100 poke=0x4130016C:{0|1|2|3} poke=0x41400168:0x41800200 poke=0x4140016C:{0|2|3}
// PON_FIXTURE rp: poke=0x41800100:0x41000110 poke=0x41800104:0x41000310 poke=0x41800108:{0x41900100|0}
// PON_FIXTURE rp: poke=0x41800110:{0x41000110|0x41000210} poke=0x41800114:{0x41000210|0x41000310} poke=0x41800118:0x41900100
// PON_FIXTURE rp: poke=0x41800120:0x41000210 poke=0x41800124:0x41000310 poke=0x41800128:{0|0x41900100}
// PON_FIXTURE rp: poke=0x41800200:0x41000110 poke=0x41800204:0x41000210 poke=0x41800208:0x41900100
// PON_FIXTURE rp: poke=0x41800210:0x41000210 poke=0x41800214:0x41000310 poke=0x41800218:{0x41900100|0}
// PON_FIXTURE rp: poke=0x41800220:0x41000110 poke=0x41800224:0x41000310 poke=0x41800228:0x41900100
// PON_FIXTURE rp: poke=0x4F000174:0x41700300 poke=0x4F000178:{0|1|2} poke=0x4F000168:0x41800300 poke=0x4F00016C:{0|1|2|3}
// PON_FIXTURE rp: poke=0x41700300:0x41000110 poke=0x41700304:{0x41000210|0x41000310} poke=0x41700308:0x41000210
// PON_FIXTURE rp: poke=0x4170030C:0x41000310
// PON_FIXTURE rp: poke=0x41800300:0x41000110 poke=0x41800304:0x41000210 poke=0x41800308:0x41900100
// PON_FIXTURE rp: poke=0x41800310:{0x41000110|0x41000210} poke=0x41800314:0x41000310 poke=0x41800318:{0|0x41900100}
// PON_FIXTURE rp: poke=0x41800320:0x41000210 poke=0x41800324:0x41000310 poke=0x41800328:0x41900100
// A NULL handle (never passed by the dispatcher) reads page 0: the id at 4,
// the owner at 0x20 (entity 0x41200300). 0x001B0055-0x001B005F is alignment
// padding after the jmp at 0x001B0053 (no jump targets it).
// PON_TEST: conv=thiscall this=0x4F00011C args=0x40000100 ret=void use=handles use=rp dead=0x001B0055-0x001B005F seeds=160
// PON_TEST: poke=0x00000004:{1|3} poke=0x00000020:0x41200300
PON_FUNC(0x001AFFD0) void hkSimulationIsland::removeCollisionPair(const hkBroadPhaseHandlePair& pair) {
    m_28 = 1;
    hkIslandAgentEntry* cur = m_9C;
    hkIslandAgentEntry* end = m_A0;
    while (cur < m_A0) {
        if (!hkEntryLessThanPair(*cur, pair))
            break;
        cur++;
    }
    if (cur != end && hkEntryIsPair(*cur, pair)) {
        while (m_9C < cur) {
            *m_A4 = *m_9C;
            m_A4++;
            m_9C++;
        }
        if (hkIslandAgent* agent = m_9C->m_agent)
            hkReleaseAgent(agent);
        m_9C++;
        return;
    }
    const void* handleA = pair.m_a;
    hkSimulationIsland* islandA = ((hkEntity*)hkPairCollidable(handleA)->m_owner)->m_island;
    for (int i = 0; i < islandA->m_74.m_size; i++) {
        const hkBroadPhaseHandlePair& p = islandA->m_74.m_data[i];
        if (hkHandleId(p.m_a) == hkHandleId(handleA) && hkHandleId(p.m_b) == hkHandleId(pair.m_b)) {
            hkArray_removeAt(islandA->m_74, i);
            return;
        }
    }
    const void* handleB = pair.m_b;
    hkSimulationIsland* islandB = ((hkEntity*)hkPairCollidable(handleB)->m_owner)->m_island;
    for (int i = 0; i < islandB->m_74.m_size; i++) {
        const hkBroadPhaseHandlePair& p = islandB->m_74.m_data[i];
        if (hkHandleId(p.m_a) == hkHandleId(handleA) && hkHandleId(p.m_b) == hkHandleId(handleB)) {
            hkArray_removeAt(islandB->m_74, i);
            return;
        }
    }
    hkSimulationIsland* other = ((hkEntity*)hkPairCollidable(handleA)->m_owner)->m_island;
    if (other == this)
        other = ((hkEntity*)hkPairCollidable(handleB)->m_owner)->m_island;
    for (int i = 0; i < other->m_agents.m_size; i++) {
        hkIslandAgentEntry& e = other->m_agents.m_data[i];
        if (e.m_handleA[1] == hkHandleId(handleA) && e.m_handleB[1] == hkHandleId(handleB)) {
            if (hkIslandAgent* agent = other->m_agents.m_data[i].m_agent)
                hkReleaseAgent(agent);
            hkArray_removeAtAndCopy(other->m_agents, i);
            return;
        }
    }
}

// ---- the contact point array of the narrow phase ------------------------------------------------------
// hkLocalArray<hkProcessCdPoint> (out-of-line template members; the storage
// rounded up to 16 bytes).
// PON_FIXTURE stack: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x4E000008:0x4D000000
// PON_FIXTURE stack: poke=0x4E00000C:{0|0x30|0xC00|0x10000} poke=0x4E000014:{0|0x4D000000|0xFFFFFFFF}
// PON_TEST: conv=thiscall args={0|1|3|64} ret=ptr use=stack
template <> PON_FUNC(0x001B0EF0) hkLocalArray<hkProcessCdPoint>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, (n * (int)sizeof(hkProcessCdPoint) + 15) & ~15);
}

// PON_TEST: conv=thiscall ret=void use=stack
// PON_TEST: poke=0x4F00010C:{0x4D000000|0x4D000100} poke=0x4F000110:{0|1|3|64} poke=0x4F000108:{0x80000040|0x40|0}
template <> PON_FUNC(0x001B0F90) hkLocalArray<hkProcessCdPoint>::~hkLocalArray() {
    hkLocalArray_destruct(this, (m_initialCapacity * (int)sizeof(hkProcessCdPoint) + 15) & ~15);
}

// ---- construction and destruction ------------------------------------------------------------------------
// Active, not yet integrated (m_30), storage for one entity and one
// constraint in place.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001B1030) hkSimulationIsland::hkSimulationIsland(hkWorld* world) {
    m_world = world;
    m_28 = 0;
    m_isActive = 1;
    m_2C = 0;
    m_30 = 1;
    m_34 = 0.0f;
    m_38 = 0.0f;
    m_entities.m_data = (hkEntity**)m_48;
    m_entities.m_size = 0;
    m_entities.m_capacityAndFlags = (s32)0x80000001;
    hkArray_init(m_actions);
    m_constraints.m_data = (hkConstraint**)m_64;
    m_constraints.m_size = 0;
    m_constraints.m_capacityAndFlags = (s32)0x80000001;
    hkArray_init(m_agents);
    hkArray_init(m_74);
    hkArray_init(m_addedPairs);
    hkArray_init(m_removedPairs);
}

// The arrays are freed (last member first), then the bases' vftables stored.
// PON_TEST: conv=thiscall ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000194:{0x80000002|2|0} poke=0x4F000188:{2|0x80000001} poke=0x4F00017C:{0|4}
// PON_TEST: poke=0x4F000170:{3|0x80000000} poke=0x4F000160:{0x80000001|5} poke=0x4F000154:{0|6|0x80000000}
// PON_TEST: poke=0x4F000144:{0x80000001|7}
PON_FUNC(0x001B10F0) hkSimulationIsland::~hkSimulationIsland() {
    hkArray_free(m_removedPairs);
    hkArray_free(m_addedPairs);
    hkArray_free(m_74);
    hkArray_free(m_agents);
    hkArray_free(m_constraints);
    hkArray_free(m_actions);
    hkArray_free(m_entities);
}

// Slot 0 of the broad phase listener's vftable 0x002B2FD0: this - 0x1C, then
// the deleting destructor 0x001B1E30. Written out (as the listener thunks of
// SX2Constraints.cpp): clang emits no symbol for MSVC's adjustor thunks, so the
// port had no function at this address.
void* __thiscall hkSimulationIsland_DeletingDtor_001B1E30(hkSimulationIsland* self, u32 flags);
PON_REF(0x001B1E30, &hkSimulationIsland_DeletingDtor_001B1E30);
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x001B10E0) void* __thiscall hkSimulationIsland_ListenerDeletingDtor(void* listener, u32 flags) {
    return hkSimulationIsland_DeletingDtor_001B1E30((hkSimulationIsland*)((u8*)listener - 0x1C), flags);
}

// ---- broad phase -------------------------------------------------------------------------------------------
// The new and removed pairs (both sorted) are merged into the agent list: the
// island becomes the dispatcher's listener (its addCollisionPair /
// removeCollisionPair work on the cursors), then the rest of the old list is
// copied and the result replaces the list (exact reallocation).
// The test: the dispatcher's addPairs is stubbed; the old entries 0x40900100
// (m_agents; 0-3 of them) are all copied.
// PON_TEST: conv=thiscall args=ptr,{0|1|2},ptr,{0|1} ret=void use=stack poke=0x4F000120:0x40800100
// PON_TEST: poke=0x408001CC:0x40C00100 poke=0x40800238:0x40D00100 poke=0x408001D0:{0x40E00100|0}
// PON_TEST: poke=0x4F000168:0x40900100 poke=0x4F00016C:{0|1|3} poke=0x4F000170:{1|3|4|0x80000003}
// PON_TEST: out=0x001A80F0:ecx@0:{0x40F00100}
PON_FUNC(0x001B1260) void hkSimulationIsland::processPairs(hkBroadPhaseHandlePair* newPairs, int numNew,
                                                           hkBroadPhaseHandlePair* delPairs, int numDel) {
    if (numNew == 0 && numDel == 0)
        return;
    hkBroadPhaseHandlePair_sort_00206C30(newPairs, numNew);
    hkBroadPhaseHandlePair_sort_00206C30(delPairs, numDel);
    hkLocalArray<hkIslandAgentEntry> agents(m_agents.m_size + numNew);
    m_9C = m_agents.m_data;
    m_A0 = m_agents.m_data + m_agents.m_size;
    m_A4 = agents.m_data;
    m_98 = m_world->m_collisionInput;
    m_world->m_broadPhaseDispatcher->m_listener = this;
    m_world->m_broadPhaseDispatcher->addPairs(newPairs, numNew, delPairs, numDel, hkCcFilter(m_world->m_collisionFilter));
    hkTypedBroadPhaseDispatcher* dispatcher = m_world->m_broadPhaseDispatcher;
    dispatcher->m_listener = (hkBroadPhaseListener*)((u8*)dispatcher + 0x100);
    while (m_9C < m_A0) {
        *m_A4 = *m_9C;
        m_A4++;
        m_9C++;
    }
    agents.m_size = (int)(m_A4 - agents.m_data);
    // m_agents = agents
    if ((m_agents.m_capacityAndFlags & 0x7FFFFFFF) < agents.m_size) {
        if (m_agents.m_capacityAndFlags >= 0)
            g_hkMemory_0037B1A0->deallocateChunk(m_agents.m_data, (m_agents.m_capacityAndFlags & 0x7FFFFFFF) * 16,
                                                 HK_MEMCLASS_ARRAY);
        m_agents.m_data = (hkIslandAgentEntry*)g_hkMemory_0037B1A0->allocateChunk(agents.m_size * 16, HK_MEMCLASS_ARRAY);
        m_agents.m_capacityAndFlags = agents.m_size;
    }
    m_agents.m_size = agents.m_size;
    for (int i = 0; i < agents.m_size; i++)
        m_agents.m_data[i] = agents.m_data[i];
}

// The entities' AABBs (the collision tolerance / 2) go to the broad phase in
// one call; its new pairs, with the pending ones (m_74), and its removed pairs
// are processed. The handle of an entity is its collidable's +0x10 (NULL
// only for an entity at 0xFFFFFFF4, whose collidable was read just before:
// 0x001B15B1 is dead).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=stack use=timers poke=0x4F000120:0x40800100 dead=0x001B15B1-0x001B15B2
// PON_TEST: poke=0x40800338:{0|4} poke=0x408001CC:0x40C00100 poke=0x40C00108:{0x3F800000|0x3DCCCCCD}
// PON_TEST: poke=0x4F00013C:0x40300100 poke=0x4F000140:{0|1|2}
// PON_TEST: poke=0x40300100:0x40400100 poke=0x40300104:0x40400200
// PON_TEST: poke=0x4040010C:0x40500100 poke=0x40400114:0x40500200 poke=0x4040020C:0x40500100 poke=0x40400214:0x40500300
// PON_TEST: poke=0x40500100:0x002B1610 poke=0x40000100:0x002BA080
// PON_TEST: poke=0x4F000174:0x40600100 poke=0x4F000178:{0|1|2} poke=0x40600100:0x111 poke=0x40600104:0x222
// PON_TEST: poke=0x40600108:0x333 poke=0x4060010C:0x444
// PON_TEST: out=0x001A7D60:ecx@0:{0x40700100} out=0x001A7D60:ecx@4:{0|1|2} out=0x001A7D60:ecx@8:{0x80000002|0x80000004|2}
PON_FUNC(0x001B1450) void hkSimulationIsland::collideBroadPhase(hkBroadPhase* broadPhase, const void* input) {
    hkMonitorTimer(g_hkTimerLtBroadPhase_002B301C);
    hkLocalArray<hkBroadPhaseHandlePair> newPairs(m_world->m_broadPhaseHalfQuerySize);
    hkLocalArray<hkBroadPhaseHandlePair> delPairs(m_world->m_broadPhaseHalfQuerySize);
    int numEntities = m_entities.m_size;
    int aabbBytes = (numEntities * (int)sizeof(hkAabb) + 15) & ~15;
    hkAabb* aabbs = (hkAabb*)hkStackAllocate(aabbBytes);
    int handleBytes = (numEntities * (int)sizeof(void*) + 15) & ~15;
    void** handles = (void**)hkStackAllocate(handleBytes);
    f32 tolerance = (f32)((x87)m_world->m_collisionInput->m_tolerance * g_hkHalfF_0027EADC);
    hkMonitorTimer(g_hkTimerStCalcAabbs_002B3010);
    {
        hkAabb* aabb = aabbs;
        void** handle = handles;
        hkEntity** entity = m_entities.m_data;
        for (int i = m_entities.m_size - 1; i >= 0; i--) {
            hkCollidable* c = &(*entity)->m_collidable;
            *handle = hkBroadPhaseHandleOf(c);
            c->m_shape->getAabb(*(const hkTransform*)(c->m_motion + 0x20), tolerance, *aabb);
            aabb++;
            entity++;
            handle++;
        }
    }
    hkMonitorTimer(g_hkTimerSt3AxisSweep_002B3000);
    ((hkBroadPhaseSlots*)broadPhase)->updateAabbs(handles, aabbs, m_entities.m_size, newPairs, delPairs);
    hkMonitorTimer(g_hkTimerStExamine_002B2FF4);
    if (m_74.m_size > 0) {
        int old = newPairs.m_size;
        hkArray_setSize(newPairs, old + m_74.m_size);
        for (int i = 0; i < m_74.m_size; i++)
            newPairs.m_data[old + i] = m_74.m_data[i];
        m_74.m_size = 0;
    }
    hkStackDeallocate(handles, handleBytes);
    hkStackDeallocate(aabbs, aabbBytes);
    processPairs(newPairs.m_data, newPairs.m_size, delPairs.m_data, delPairs.m_size);
    m_30 = 1;
    hkMonitorTimer(g_hkTimerLt_002B0D44);
}

// ---- narrow phase --------------------------------------------------------------------------------------------
// The smallest distance (w lane) of the output's points, FLT_MAX for none
// (/GL: the output in EAX; the result in ST0).
// PON_TEST: args=0x40000100 ret=float poke=0x40000100:0x40100100 poke=0x40100104:{0|1|3|4|5|9}
// PON_TEST: poke=0x40100100:0x40200100 poke=0x4020010C:{0x3F800000|0xBF800000|0x7FC00000}
// PON_TEST: poke=0x4020013C:{0x40000000|0x3E000000|0x7FC00000} poke=0x4020016C:{0xC0000000|0x3F000000}
// PON_TEST: poke=0x4020019C:{0x3F800000|0x7FC00000} poke=0x402001CC:{0x3E800000|0xC1200000} poke=0x402001FC:{0x7FC00000|0x3D000000}
// PON_TEST: poke=0x4020022C:0x3F000000 poke=0x4020025C:{0xC2000000|0x40000000} poke=0x4020028C:0x3C000000
PON_FUNC(0x001B0280) x87 hkSimulationIsland_getMinDistance_001B0280(const hkProcessCollisionOutput* output) {
    f32 minDistance = g_hkFltMax_002B2FC0;
    const hkArray<hkProcessCdPoint>* points = output->m_contactPoints;
    for (int i = 0; i < points->m_size; i++) {
        f32 d = points->m_data[i].m_contact.m_position.m_quad[3];
        if (minDistance > d)
            minDistance = d;
    }
    return minDistance;
}

// One processCollision of the entry's agent with the backstepping listener's
// threshold, classified: 0 penetrating (the listener rejected a point, or a
// point is closer than the threshold), 1 points and none penetrating, 2 no
// points.
static inline void hkBacksteppingProcess(const hkIslandAgentEntry* entry, const void* input,
                                         hkProcessCollisionOutput* output) {
    ((hkCollisionAgent*)entry->m_agent)
        ->processCollision(*(const hkCdBody*)hkEntryCollidable(entry->m_handleA),
                           *(const hkCdBody*)hkEntryCollidable(entry->m_handleB), *(const hkCollisionInput*)input,
                           *output);
}
static inline int hkBacksteppingResult(hkSimulationIsland* island, const hkProcessCollisionOutput* output, f32 threshold) {
    if (island->m_world->m_backstepListener->m_0C == 0)
        return 0;
    int r = 2;
    const hkArray<hkProcessCdPoint>* points = output->m_contactPoints;
    for (int i = 0; i < points->m_size; i++) {
        if (points->m_data[i].m_contact.m_position.m_quad[3] < threshold)
            return 0;
        r = 1;
    }
    return r;
}

// The backstepping of an entry whose points penetrate (thiscall on the island;
// `threshold` the allowed distance): the later of the two motions is moved
// back to the earlier one's time; with no points there, a bisection between
// both times (until the half interval is not above the world's minimum
// divisible step, +0x24C) finds a time with points that do not penetrate.
// Otherwise both motions are moved together, bisecting from half the earlier
// time. When that fails too, the entry is marked -3 and the points are
// processed again without a threshold (-1000) at the original (or earlier)
// times. x87 arithmetic as the original (the intervals' halves are rounded
// to float where it stores them). The listener's +0x0C / +0x10 are the
// rejection flag and the threshold.
// The test: entities 0x41200100 / 0x41200200 with motions 0x41400100 /
// 0x41400200 (hkMotion's vftable 0x002B32A8; times +0x7C); the world
// 0x40800100 (minimum step +0x24C, listener 0x40900100); the agent
// 0x41900100 (fake vftable: processCollision 0x5C1A1010, whose stub sets the
// listener flag and the output's point count; points at 0x41A00100).
// PON_FIXTURE bs: poke=0x4F000120:0x40800100 poke=0x40800354:0x40900100 poke=0x4080034C:{0x3C800000|0x3D800000|0x3E800000|0x3F800000}
// PON_FIXTURE bs: poke=0x40000100:0x41000110 poke=0x40000104:0x41000210 poke=0x40000108:0x41900100
// PON_FIXTURE bs: poke=0x41000120:0x41200100 poke=0x41000220:0x41200200 poke=0x4120013C:0x41400100 poke=0x4120023C:0x41400200
// PON_FIXTURE bs: poke=0x41400100:0x002B32A8 poke=0x41400200:0x002B32A8
// PON_FIXTURE bs: poke=0x4140017C:{0x3F800000|0x3F000000|0x3F800000|0x7FC00000} poke=0x4140027C:{0x3F000000|0x3F800000|0x3F800000}
// PON_FIXTURE bs: poke=0x41900100:0x4A1A1000 poke=0x4A1A1010:0x5C1A1010
// PON_FIXTURE bs: poke=0x40200100:0x41A00100 poke=0x41A00100:0x41B00100 poke=0x40100110:{0x3C888889|0x3F800000}
// PON_FIXTURE bs: poke=0x41B0010C:{0x3F800000|0xBF800000|0x3E000000|0x3F800000} poke=0x41B0013C:{0x40000000|0x3E000000|0x7FC00000|0xC0000000}
// PON_FIXTURE bs: out=0x5C1A1010:*0x4090010C:{0|2|2} out=0x5C1A1010:*0x41A00104:{0|1|2|0|2|1}
// PON_FIXTURE bs: poke=0x4090010C:{0|2|2} poke=0x41A00104:{0|1|2}
// PON_TEST: conv=thiscall args=0x40100100,0x40000100,0x40200100,{0x3F000000|0|0xBF000000} ret=void use=bs seeds=256
PON_FUNC(0x001B0320) void __thiscall hkSimulationIsland_backstep_001B0320(hkSimulationIsland* island, const void* input,
                                                                         hkIslandAgentEntry* entry,
                                                                         hkProcessCollisionOutput* output, f32 threshold) {
    hkMotion* motionA = hkEntryOwner(entry->m_handleA)->m_motion;
    hkMotion* motionB = hkEntryOwner(entry->m_handleB)->m_motion;
    f32 timeA = hkMotionTime(motionA);
    f32 timeB = hkMotionTime(motionB);
    f32 earlier = timeA < timeB ? timeA : timeB;
    if (timeA != timeB) {
        hkMotion* later = timeA > timeB ? motionA : motionB;
        ((hkIslandMotionSlots*)later)->setStepPosition(earlier, hkInputStep(input).m_deltaTime);
        output->m_contactPoints->m_size = 0;
        island->m_world->m_backstepListener->m_0C = 2;
        island->m_world->m_backstepListener->m_10 = threshold;
        hkBacksteppingProcess(entry, input, output);
        int r = hkBacksteppingResult(island, output, threshold);
        if (r == 1)
            return;
        if (r == 2) {
            x87 d = __builtin_fabsl((x87)timeA - timeB) * g_hkHalfF_0027EADC;
            f32 half = (f32)d;
            f32 time = (f32)((x87)earlier + d);
            if (d > island->m_world->m_minimumDivisibleDeltaTime) {
                do {
                    ((hkIslandMotionSlots*)later)->setStepPosition(time, hkInputStep(input).m_deltaTime);
                    output->m_contactPoints->m_size = 0;
                    island->m_world->m_backstepListener->m_0C = 2;
                    island->m_world->m_backstepListener->m_10 = threshold;
                    hkBacksteppingProcess(entry, input, output);
                    r = hkBacksteppingResult(island, output, threshold);
                    if (r == 0) {
                        half = (f32)((x87)half * g_hkHalfF_0027EADC);
                        time = (f32)((x87)time - half);
                    } else if (r == 1) {
                        return;
                    } else if (r == 2) {
                        half = (f32)((x87)half * g_hkHalfF_0027EADC);
                        time = (f32)((x87)time + half);
                    }
                } while (half > island->m_world->m_minimumDivisibleDeltaTime);
            }
            if (hkBacksteppingResult(island, output, threshold) == 0) {
                ((hkIslandMotionSlots*)later)->setStepPosition(earlier, hkInputStep(input).m_deltaTime);
                entry->m_0C = (u32)-3;
                output->m_contactPoints->m_size = 0;
                island->m_world->m_backstepListener->m_0C = 2;
                island->m_world->m_backstepListener->m_10 = -1000.0f;
                hkBacksteppingProcess(entry, input, output);
                return;
            }
        }
    }
    // Both motions together.
    x87 h = (hkMotionTime(motionA) < hkMotionTime(motionB) ? hkMotionTime(motionA) : hkMotionTime(motionB)) *
            (x87)g_hkHalfF_0027EADC;
    f32 time = (f32)h;
    f32 half = (f32)h;
    if (h > island->m_world->m_minimumDivisibleDeltaTime) {
        do {
            ((hkIslandMotionSlots*)motionA)->setStepPosition(time, hkInputStep(input).m_deltaTime);
            ((hkIslandMotionSlots*)motionB)->setStepPosition(time, hkInputStep(input).m_deltaTime);
            island->m_world->m_backstepListener->m_0C = 2;
            island->m_world->m_backstepListener->m_10 = threshold;
            output->m_contactPoints->m_size = 0;
            hkBacksteppingProcess(entry, input, output);
            int r = hkBacksteppingResult(island, output, threshold);
            if (r == 0) {
                half = (f32)((x87)half * g_hkHalfF_0027EADC);
                time = (f32)((x87)time - half);
            } else if (r == 1) {
                return;
            } else if (r == 2) {
                x87 hh = (x87)half * g_hkHalfF_0027EADC;
                half = (f32)hh;
                time = (f32)(hh + time);
            }
        } while (half > island->m_world->m_minimumDivisibleDeltaTime);
    }
    if (half <= island->m_world->m_minimumDivisibleDeltaTime) {
        if (hkBacksteppingResult(island, output, threshold) == 0) {
            entry->m_0C = (u32)-3;
            ((hkIslandMotionSlots*)motionA)->setStepPosition(timeA, hkInputStep(input).m_deltaTime);
            ((hkIslandMotionSlots*)motionB)->setStepPosition(timeB, hkInputStep(input).m_deltaTime);
            island->m_world->m_backstepListener->m_10 = -1000.0f;
            output->m_contactPoints->m_size = 0;
            hkBacksteppingProcess(entry, input, output);
        }
    }
}

// The narrow phase with backstepping: each agent processes its pair with the
// backstepping listener's threshold (+0x0C of the entry: the backstep count;
// the allowed penetration plus the count times the increment); penetrating
// points start the backstepping (0x001B0320, the count up); a pair whose
// points are all above the threshold of one step less counts down. A
// negative count processes without threshold (-1000); -2 becomes 0 when no
// point is below 0. Then the contact manager processes the points.
// The test: entries 0x40900100 (agents 0x41900100 or none); the agent's
// processCollision (0x5C1A1010) sets the listener flag and replaces the
// output's point array with 0x41A00100 (4 points at 0x41B00100); the contact
// manager 0x41C00100 (process 0x5C1A110C).
// PON_FIXTURE np: poke=0x4F000168:0x40900100 poke=0x4F00016C:{0|1|2|3}
// PON_FIXTURE np: poke=0x40900100:0x41000110 poke=0x40900104:0x41000210 poke=0x40900108:{0x41900100|0x41900100|0}
// PON_FIXTURE np: poke=0x4090010C:{0|1|2|0xFFFFFFFF|0xFFFFFFFE|1}
// PON_FIXTURE np: poke=0x40900110:0x41000210 poke=0x40900114:0x41000310 poke=0x40900118:0x41900100
// PON_FIXTURE np: poke=0x4090011C:{0xFFFFFFFE|3|0}
// PON_FIXTURE np: poke=0x40900120:0x41000110 poke=0x40900124:0x41000310 poke=0x40900128:{0|0x41900100}
// PON_FIXTURE np: poke=0x4090012C:{1|0xFFFFFFFF}
// PON_FIXTURE np: poke=0x41900100:0x4A1A1000 poke=0x41900108:0x41C00100 poke=0x4A1A1010:0x5C1A1010
// PON_FIXTURE np: poke=0x41C00100:0x4A1A1100 poke=0x4A1A110C:0x5C1A110C
// PON_FIXTURE np: out=0x5C1A1010:3@0:{0x41A00100} poke=0x41A00100:0x41B00100 out=0x5C1A1010:*0x41A00104:{0|1|2|4}
// PON_FIXTURE np: poke=0x41B0010C:{0x3F800000|0xBF800000|0x40000000} poke=0x41B0013C:{0x40400000|0x3E000000}
// PON_FIXTURE np: poke=0x41B0016C:{0x40800000|0x7FC00000} poke=0x41B0019C:{0x40A00000|0xBE000000}
// PON_TEST: conv=thiscall args=ptr ret=void use=stack use=timers use=np
// PON_TEST: poke=0x4F000120:0x40800100 poke=0x40800354:0x40A00100
// PON_TEST: poke=0x40800344:{0x3D000000|0x3F800000|0x3F800000} poke=0x40800348:{0x3D800000|0x3E000000|0x7FC00000}
// PON_TEST: out=0x5C1A1010:*0x40A0010C:{0|2|2} stub=0x001B0280:f{0.5|2|0|-1|1|1} seeds=192
// PON_TEST: out=0x001B0EF0:ecx@0:{0x40F00100}
PON_FUNC(0x001B17C0) void hkSimulationIsland::collideNarrowPhaseBackstep(const void* input) {
    hkMonitorTimer(g_hkTimerTtNarrowPhase_002B3034);
    {
        hkLocalArray<hkProcessCdPoint> points(64);
        hkProcessCollisionOutput output;
        output.m_contactPoints = &points;
        hkIslandAgentEntry* entry = m_agents.m_data;
        for (int i = m_agents.m_size - 1; i >= 0; i--, entry++) {
            if (entry->m_agent == NULL)
                continue;
            output.m_contactPoints->m_size = 0;
            s32 count = (s32)entry->m_0C;
            if (count >= 0) {
                hkWorld* world = m_world;
                f32 threshold = (f32)((x87)count * world->m_backstepIncrementalPenetration +
                                      world->m_backstepAllowPenetrationDepth);
                world->m_backstepListener->m_0C = 2;
                m_world->m_backstepListener->m_10 = threshold;
                hkBacksteppingProcess(entry, input, &output);
                if (hkBacksteppingResult(this, &output, threshold) != 0) {
                    if ((s32)entry->m_0C > 0) {
                        s32 less = (s32)entry->m_0C - 1;
                        f32 lessThreshold = (f32)((x87)less * m_world->m_backstepIncrementalPenetration +
                                                  m_world->m_backstepAllowPenetrationDepth);
                        if (hkSimulationIsland_getMinDistance_001B0280(&output) > lessThreshold)
                            entry->m_0C = less;
                    }
                } else {
                    entry->m_0C++;
                    f32 next = (f32)((x87)threshold + m_world->m_backstepIncrementalPenetration);
                    hkSimulationIsland_backstep_001B0320(this, input, entry, &output, next);
                }
            } else {
                m_world->m_backstepListener->m_0C = 2;
                m_world->m_backstepListener->m_10 = -1000.0f;
                hkBacksteppingProcess(entry, input, &output);
                if ((s32)entry->m_0C == -2 && m_world->m_backstepListener->m_0C != 0) {
                    bool below = false;
                    const hkArray<hkProcessCdPoint>* p = output.m_contactPoints;
                    for (int k = 0; k < p->m_size; k++) {
                        if (p->m_data[k].m_contact.m_position.m_quad[3] < g_hkZeroF_0027ECCC) {
                            below = true;
                            break;
                        }
                    }
                    if (!below)
                        entry->m_0C = 0;
                }
            }
            ((hkContactMgrSlots*)((hkCollisionAgent*)entry->m_agent)->m_contactMgr)
                ->processContact(*(const hkCdBody*)hkEntryCollidable(entry->m_handleA),
                                 *(const hkCdBody*)hkEntryCollidable(entry->m_handleB), *(const hkCollisionInput*)input,
                                 output);
        }
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// The narrow phase: each agent processes its pair; points go to its contact
// manager.
// PON_TEST: conv=thiscall args=ptr ret=void use=stack use=timers use=np
// PON_TEST: out=0x001B0EF0:ecx@0:{0x40F00100}
PON_FUNC(0x001B1A70) void hkSimulationIsland::collideNarrowPhase(const void* input) {
    hkMonitorTimer(g_hkTimerTtNarrowPhase_002B3034);
    {
        hkLocalArray<hkProcessCdPoint> points(64);
        hkProcessCollisionOutput output;
        output.m_contactPoints = &points;
        hkIslandAgentEntry* entry = m_agents.m_data;
        for (int i = m_agents.m_size - 1; i >= 0; i--, entry++) {
            if (entry->m_agent == NULL)
                continue;
            output.m_contactPoints->m_size = 0;
            hkCollidable* a = hkEntryCollidable(entry->m_handleA);
            hkCollidable* b = hkEntryCollidable(entry->m_handleB);
            ((hkCollisionAgent*)entry->m_agent)
                ->processCollision(*(const hkCdBody*)a, *(const hkCdBody*)b, *(const hkCollisionInput*)input, output);
            if (output.m_contactPoints->m_size != 0)
                ((hkContactMgrSlots*)((hkCollisionAgent*)entry->m_agent)->m_contactMgr)
                    ->processContact(*(const hkCdBody*)a, *(const hkCdBody*)b, *(const hkCollisionInput*)input, output);
        }
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// The island's collision step: broad phase, then the narrow phase (with
// backstepping when the world enables it, +0x23E).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x4F000120:0x40800100 poke=0x4080033E:{0|1}
PON_FUNC(0x001B1BA0) void hkSimulationIsland::collide(hkBroadPhase* broadPhase, const void* input) {
    collideBroadPhase(broadPhase, input);
    if (m_world->m_enableBackstepping)
        collideNarrowPhaseBackstep(input);
    else
        collideNarrowPhase(input);
}

// ---- island splitting ------------------------------------------------------------------------------------------
// The edges between the island's non-fixed entities (their indices +0x58):
// each action links its first non-fixed entity with each later one; each
// constraint and each agent links its two entities.
// The test: actions 0x40200100 (hkUnaryAction's vftable 0x0029EAA8; slot 6
// stubbed: entities written through its array argument), constraints
// 0x40500100, agents 0x40700100; entities 0x41200100-0x41200400.
// PON_TEST: conv=thiscall args=0x40000100 ret=void use=stack
// PON_TEST: poke=0x40000100:0x40100100 poke=0x40000104:{0|1|3} poke=0x40000108:{0|2|0x80000004|8}
// PON_TEST: poke=0x4F00014C:0x40300100 poke=0x4F000150:{0|1|2}
// PON_TEST: poke=0x40300100:0x40200100 poke=0x40300104:0x40200200 poke=0x40200100:0x0029EAA8 poke=0x40200200:0x0029EAA8
// PON_TEST: out=0x001ABB70:0@4:{0|1|2|3} out=0x001ABB70:0@8:{0x8000000A|0x8000000A|4}
// PON_TEST: out=0x001ABB70:0@0:{0x40600100|0x40600100|0x40600200}
// PON_TEST: poke=0x40600100:{0x41200100|0x41200200} poke=0x40600104:0x41200300 poke=0x40600108:{0x41200400|0x41200100}
// PON_TEST: poke=0x40600200:0x41200300 poke=0x40600204:0x41200100 poke=0x40600208:0x41200200
// PON_TEST: poke=0x41200140:{0|1} poke=0x41200240:{1|0} poke=0x41200340:{0|1|0} poke=0x41200440:0
// PON_TEST: poke=0x41200158:1 poke=0x41200258:2 poke=0x41200358:3 poke=0x41200458:4
// PON_TEST: poke=0x4F000158:0x40400100 poke=0x4F00015C:{0|1|2}
// PON_TEST: poke=0x40400100:0x40500100 poke=0x40400104:0x40500200
// PON_TEST: poke=0x4050010C:0x41200100 poke=0x40500110:0x41200200 poke=0x4050020C:0x41200300 poke=0x40500210:0x41200400
// PON_TEST: poke=0x4F000168:0x40700100 poke=0x4F00016C:{0|1|2}
// PON_TEST: poke=0x40700100:0x41000110 poke=0x40700104:0x41000210 poke=0x40700110:0x41000310 poke=0x40700114:0x41000410
// PON_TEST: poke=0x41000120:0x41200100 poke=0x41000220:0x41200200 poke=0x41000320:0x41200300 poke=0x41000420:0x41200400
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
PON_FUNC(0x001B1BE0) void hkSimulationIsland::getEdges(hkArray<hkUnionFindEdge>& edges) {
    edges.m_size = 0;
    hkInplaceArray<hkEntity*, 10> entities;
    for (int a = 0; a < m_actions.m_size; a++) {
        entities.m_size = 0;
        m_actions.m_data[a]->getEntities(entities);
        int first = -1;
        int i = 0;
        while (i < entities.m_size) {
            if (!entities.m_data[i]->m_fixed)
                first = i;
            i++;
            if (first != -1)
                break;
        }
        for (; i < entities.m_size; i++) {
            if (!entities.m_data[i]->m_fixed) {
                hkUnionFindEdge& e = hkArray_expandOne(edges);
                e.m_a = entities.m_data[first]->m_058;
                e.m_b = entities.m_data[i]->m_058;
            }
        }
    }
    hkArray_free(entities);
    for (int c = 0; c < m_constraints.m_size; c++) {
        hkIslandConstraintView* constraint = (hkIslandConstraintView*)m_constraints.m_data[c];
        if (!constraint->m_entityA->m_fixed && !constraint->m_entityB->m_fixed) {
            hkUnionFindEdge& e = hkArray_expandOne(edges);
            e.m_a = ((hkIslandConstraintView*)m_constraints.m_data[c])->m_entityA->m_058;
            e.m_b = ((hkIslandConstraintView*)m_constraints.m_data[c])->m_entityB->m_058;
        }
    }
    for (int g = 0; g < m_agents.m_size; g++) {
        hkEntity* entityA = hkEntryOwner(m_agents.m_data[g].m_handleA);
        hkEntity* entityB = hkEntryOwner(m_agents.m_data[g].m_handleB);
        if (!entityA->m_fixed && !entityB->m_fixed) {
            hkUnionFindEdge& e = hkArray_expandOne(edges);
            e.m_a = entityA->m_058;
            e.m_b = entityB->m_058;
        }
    }
}
