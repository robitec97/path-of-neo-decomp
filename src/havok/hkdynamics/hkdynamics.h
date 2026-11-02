// hkdynamics.h - Havok's dynamics library as reconstructed from the binary:
// the world, entities and rigid bodies, phantoms, actions, constraints and the
// simulation (src/havok/hkdynamics/, 0x001A6080-0x001BEFFF).
//
// The classes the game already declares (Matrix/Shared/havok/HavokLib.h,
// SX2PhysicsLib.h, SX2Constraints.h) are extended there; this header adds the
// library's own types and the inline code its objects were compiled with
// (hkArray / hkLocalArray methods, reference counting, ...), which the original
// inlined wherever it is used.
//
// Names: classes from Havok's reflection strings (.rdata 0x002B1AB4-0x002B3674:
// "hkRigidBody", "hkWorld", ... with their construction info members and
// enums) and RTTI; methods and other fields are descriptive (hypotheses)
// unless a comment gives the evidence.
#pragma once
#include "havok/hkbase/hkbase.h"
#include "havok/hkmath/hkmath.h"
#include "Matrix/Shared/havok/SX2PhysicsLib.h"
#include "havok/hkcollide/hkcollide.h"
#include "Matrix/Shared/havok/SX2CollisionFilter.h"
#include "Matrix/Shared/havok/SX2Constraints.h"
#include "havok/hkbase/algorithm/hkUnionFind.h"

// Placement new (MSVC tests the result before the constructor; callers that
// need the test write it).
inline void* operator new(unsigned int, void* p) throw() {
    return p;
}

// ---- memory classes (the last argument of the allocation slots) -----------------------------
enum {
    HK_MEMCLASS_CINFO = 0x1C,          // the world's small listener objects (0x001A67C0)
    HK_MEMCLASS_ISLAND = 0x2D,         // hkSimulationIsland (0x001A6EC0)
    HK_MEMCLASS_WORLD = 0x2A,          // hkWorld (SX2Physics)
    HK_MEMCLASS_MOTION = 0x29,         // motions (0x001AEFC0)
};

// ---- inline hkArray code --------------------------------------------------------------------
// Capacity in the low 31 bits; bit 31 set: the storage is not owned (in place or
// on the stack) and is never freed.
template <typename T>
static inline int hkArray_capacity(const hkArray<T>& a) {
    return a.m_capacityAndFlags & 0x7FFFFFFF;
}
template <typename T>
static inline void hkArray_pushBack(hkArray<T>& a, T v) {
    if (a.m_size == (a.m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(&a, sizeof(T));
    a.m_data[a.m_size] = v;
    a.m_size++;
}
// The index of v, -1 if absent.
template <typename T>
static inline int hkArray_indexOf(const hkArray<T>& a, T v) {
    for (int i = 0; i < a.m_size; i++) {
        if (a.m_data[i] == v)
            return i;
    }
    return -1;
}
// Removes element i by moving the last element into its place.
template <typename T>
static inline void hkArray_removeAt(hkArray<T>& a, int i) {
    a.m_size--;
    a.m_data[i] = a.m_data[a.m_size];
}
// Room for n elements: at least double the capacity.
template <typename T>
static inline void hkArray_reserve(hkArray<T>& a, int n) {
    if ((a.m_capacityAndFlags & 0x7FFFFFFF) < n) {
        int c = a.m_capacityAndFlags * 2;
        if (c <= n)
            c = n;
        hkArrayUtil::reserve(&a, c, sizeof(T));
    }
}
// The destructor: frees owned storage.
template <typename T>
static inline void hkArray_free(hkArray<T>& a) {
    if (a.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(a.m_data, (a.m_capacityAndFlags & 0x7FFFFFFF) * sizeof(T),
                                             HK_MEMCLASS_ARRAY);
}
template <typename T>
static inline void hkArray_init(hkArray<T>& a) {
    a.m_data = 0;
    a.m_size = 0;
    a.m_capacityAndFlags = (s32)0x80000000;
}

// ---- reference counting (hkReferencedObject's inline methods) -------------------------------
static inline void hkAddReference(hkReferencedObject* o) {
    o->m_referenceCount++;
}
static inline void hkRemoveReference(hkReferencedObject* o) {
    o->m_referenceCount--;
    if (o->m_referenceCount == 0)
        delete o;
}

// ---- construction infos (reflection members, 0x002B2EC0 / 0x002B2DA0) ----------------------
// hkWorldObject's construction info (0x18 bytes; constructor 0x001AFAC0).
struct hkWorldObjectCinfo {
    hkWorldObjectCinfo();                       // 0x001AFAC0
    u32 m_collisionFilterInfo;                  // 0x00
    hkShape* m_shape;                           // 0x04
    s8 m_broadPhaseType;                        // 0x08: 1 entity, 2 phantom (hkCollidable::m_type)
    hkArray<hkProperty> m_properties;           // 0x0C
};
PON_SIZE(hkWorldObjectCinfo, 0x18);

// hkEntity's (0x1C bytes; constructor 0x001AFA90).
struct hkEntityCinfo : public hkWorldObjectCinfo {
    hkEntityCinfo();                            // 0x001AFA90
    u8 m_collisionResponse;                     // 0x18
    u16 m_processContactCallbackDelay;          // 0x1A
};
PON_SIZE(hkEntityCinfo, 0x1C);

// ---- the cinfo function table of a reflected class (hkClass "CinfoFunctions",
// members createFunc / initCinfoFunc / destroyCinfoFunc / getCinfoFunc /
// updateFromCinfoFunc / getOwnedFunc at 0x002B0658) ------------------------------------------
typedef void* (*hkCreateFunc)(const void* cinfo);
typedef void (*hkInitCinfoFunc)(void* cinfo);
typedef void (*hkDestroyCinfoFunc)(void* cinfo);
typedef void (*hkGetCinfoFunc)(const void* object, void* cinfo);
typedef void (*hkUpdateFromCinfoFunc)(void* object, const void* cinfo);

// Class descriptions (hkClass objects built by the library's initializers).
extern hkClass g_hkRigidBodyClass_0037B464;
PON_REF(0x0037B464, &g_hkRigidBodyClass_0037B464);

// The world-object construction info's destructor (frees the properties array):
// an inline destructor whose out-of-line copy is game code (0x000FB18E); the
// cinfo destroy function jumps to a 5-byte game jump to it (0x000FED71).
void __thiscall hkWorldObjectCinfo_destroy_000FED71(hkWorldObjectCinfo* info);
PON_REF(0x000FED71, &hkWorldObjectCinfo_destroy_000FED71);

// ---- hkRigidBodyCinfo with its reflection member names (0x002B1B38) ---------------------------
// The game declares the struct flat (SX2PhysicsLib.h); the library code uses
// this view of the same 0xC0 bytes.
struct hkRigidBodyCinfoFields : public hkEntityCinfo {
    u8 m_1C[0x20 - 0x1C];
    hkVector4 m_position;            // 0x20
    hkQuaternion m_rotation;         // 0x30
    hkVector4 m_linearVelocity;      // 0x40
    hkVector4 m_angularVelocity;     // 0x50
    hkMatrix3 m_inertiaTensor;       // 0x60
    hkVector4 m_centerOfMass;        // 0x90
    f32 m_mass;                      // 0xA0
    f32 m_linearDamping;             // 0xA4
    f32 m_angularDamping;            // 0xA8
    f32 m_friction;                  // 0xAC
    f32 m_restitution;               // 0xB0
    s8 m_motionType;                 // 0xB4: enum MotionType (MOTION_FIXED 7, ...)
    s8 m_rigidBodyDeactivatorType;   // 0xB5: enum DeactivatorType
};
PON_OFFSET(hkRigidBodyCinfoFields, m_position, 0x20);
PON_OFFSET(hkRigidBodyCinfoFields, m_motionType, 0xB4);
PON_SIZE(hkRigidBodyCinfoFields, 0xC0);
static inline hkRigidBodyCinfoFields& hkFields(hkRigidBodyCinfo& info) {
    return *(hkRigidBodyCinfoFields*)&info;
}
static inline const hkRigidBodyCinfoFields& hkFields(const hkRigidBodyCinfo& info) {
    return *(const hkRigidBodyCinfoFields*)&info;
}

// ---- callbacks (src/havok/hkdynamics/world/util/; 0x001AFAE0-0x001AFCE0) ------------------------
void hkEntityCallbackUtil_fireEntityDeleted_001AFAE0(hkEntity* entity);
PON_REF(0x001AFAE0, &hkEntityCallbackUtil_fireEntityDeleted_001AFAE0);

// ---- collision input and agent configuration (the world's +0xCC) ------------------------------
// The tolerance (+8) and the agent configuration (+0xC); member names after the
// world construction info members they are copied from (getCinfo 0x001A6880).
struct hkCollisionAgentConfig {
    u8 m_useTims;                                // 0x00
    f32 m_convexManifoldWeldTolerance;           // 0x04
    f32 m_convexManifoldDriftTolerance;          // 0x08
    f32 m_convexWelderCullingPlaneTolerance;     // 0x0C
    f32 m_convexWelderAcosTolerance;             // 0x10
    u8 m_boxBoxUseAggresiveCompletion;           // 0x14
    f32 m_iterativeLinearCastEarlyOutDistance;   // 0x18
    s32 m_iterativeLinearCastMaxIterations;      // 0x1C
};
struct hkProcessCollisionInput : public hkCollisionInput {
    hkCollisionAgentConfig* m_config;            // 0x0C
};
PON_OFFSET(hkProcessCollisionInput, m_config, 0x0C);

// ---- listener interfaces ----------------------------------------------------------------------
// (The game declares the same interfaces in SX2ContactEventHandler.h, whose
// hkContactPoint conflicts with hkcollide.h's; library code uses these. RTTI
// vftables: hkCollisionListener 0x0029F260, hkWorldPostSimulationListener
// 0x0029F254.)
struct hkContactPointAddedEvent {
    u8 m_00[8];
    hkCollidable* m_bodyA;        // 0x08
    hkCollidable* m_bodyB;        // 0x0C
    u32 m_10;
    hkContactPoint* m_contact;    // 0x14: its w lane (+0xC) is the distance
    u32 m_18;
    f32 m_projectedVelocity;      // 0x1C
    s32 m_status;                 // 0x20: 1 rejects the point (hypothesis)
};
PON_OFFSET(hkContactPointAddedEvent, m_status, 0x20);
class hkCollisionListener {
public:
    virtual void contactPointAddedCallback(hkContactPointAddedEvent& event);   // slot 0
    virtual void contactPointConfirmedCallback(void* event);                   // slot 1
    virtual void contactPointRemovedCallback(void* event);                     // slot 2
};
class hkWorldPostSimulationListener {
public:
    virtual ~hkWorldPostSimulationListener();
    virtual void postSimulationCallback(void* a, void* b);   // slot 1
};

// ---- the world's helper classes -----------------------------------------------------------
// The base of the world's ray caster (vftable 0x002B1E54: deleting destructor
// 0x001A6810 with the global operator delete, slot 1 pure). Name hypothesis.
class hkBroadPhaseCastCollector {
public:
    virtual ~hkBroadPhaseCastCollector();                 // 0x001A6830
    // Called by the broad phase's ray cast for every handle the ray reaches
    // (the cast index; returns the hit fraction left, in ST0).
    virtual f32 addBroadPhaseHandle(const void* handle, int castIndex) = 0;
};
// The world's ray caster (vftable 0x002B1E7C: deleting destructor 0x001A6A30,
// slot 1 0x00206D10): a local of hkWorld::castRay. Name hypothesis.
struct hkWorldRayCastInput;
struct hkWorldRayCastOutput;
class hkWorldRayCaster : public hkBroadPhaseCastCollector {
public:
    hkWorldRayCaster() : m_34(0) {}
    f32 addBroadPhaseHandle(const void* handle, int castIndex) override;   // 0x00206D10 (outside this library block)
    void castRay(const hkBroadPhase* broadPhase, const hkWorldRayCastInput& input, const void* filter, int unused,
                 hkWorldRayCastOutput& output);   // 0x00206C80
    u8 m_04[0x34 - 0x04];
    u32 m_34;
    u8 m_38[0x40 - 0x38];
};

// The backstepping contact listener (0x14 bytes, memory class 4): an object
// laid out like an hkReferencedObject (vftable 0x002B1E90: the deleting
// destructor 0x001A7460 only; the constructor sets no reference count) with
// hkCollisionListener at +8 (vftable 0x002B1E84; slot 0 0x001A6B40). Its
// destructor reduces to hkBaseObject's (folded into 0x001835D0). Name hypothesis.
// An hkBaseObject with hkReferencedObject's size / count fields that its
// constructor leaves unset (the class operator new writes the size).
class hkUncountedObject : public hkBaseObject {
public:
    u16 m_memSizeAndFlags;   // 0x04: written by the class operator new
    s16 m_referenceCount;    // 0x06: never set
};
class hkBacksteppingCollisionListener : public hkUncountedObject, public hkCollisionListener {
public:
    static void* operator new(unsigned int nbytes) {
        hkBacksteppingCollisionListener* b =
            (hkBacksteppingCollisionListener*)g_hkMemory_0037B1A0->allocateChunk(nbytes, 4);
        b->m_memSizeAndFlags = (u16)nbytes;
        return b;
    }
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, ((hkBacksteppingCollisionListener*)p)->m_memSizeAndFlags, 4);
    }
    hkBacksteppingCollisionListener();    // 0x001A6B20
    ~hkBacksteppingCollisionListener();   // 0x001835D0 (folded; config/symbols.d/hkWorld.tsv)
    void contactPointAddedCallback(hkContactPointAddedEvent& event) override;   // 0x001A6B40
    u32 m_0C;   // 0x0C: cleared when a point closer than m_10 is rejected
    f32 m_10;   // 0x10: the distance below which points are rejected
};

// The contact manager factories the world gives the collision dispatcher for
// collision qualities 1-3 (0x001A6DA0). Factories are hkReferencedObjects whose
// slot 1 creates a contact manager; memory class 0x1D (their deleting
// destructor 0x001B2F30 is shared). Names hypotheses.
class hkContactMgrFactory : public hkReferencedObject {
public:
    virtual void* createContactMgr(const void* bodyA, const void* bodyB, const void* input) = 0;   // slot 1
};
// Quality 1 / 2 (src/havok/hkdynamics/collide/, constructors 0x001B2F10 / 0x001B2A20).
class hkContactMgrFactory1 : public hkContactMgrFactory {
public:
    HK_DECLARE_ALLOCATOR(0x1D)
    hkContactMgrFactory1(hkWorld* world);   // 0x001B2F10
    void* createContactMgr(const void* bodyA, const void* bodyB, const void* input) override;   // 0x001B31B0
    hkWorld* m_world;
};
class hkContactMgrFactory2 : public hkContactMgrFactory {
public:
    HK_DECLARE_ALLOCATOR(0x1D)
    hkContactMgrFactory2(hkWorld* world);   // 0x001B2A20
    void* createContactMgr(const void* bodyA, const void* bodyB, const void* input) override;   // 0x001B2A40
    hkWorld* m_world;
};
// The contact manager that keeps no points (vftable 0x002B1E68: deleting
// destructor 0x001B2F30, addContactPoint 0x001A6A20 returning 0, ...).
class hkNullContactMgr : public hkUncountedObject {
public:
    virtual u16 addContactPoint(const void* bodyA, const void* bodyB, const void* input, void* point);   // slot 1 (0x001A6A20)
};
// Quality 3: the factory returns its embedded null manager (vftable 0x002B1E94:
// deleting destructor 0x001A6D60, createContactMgr 0x001A6D50). 0x10 bytes,
// memory class 4.
class hkNullContactMgrFactory : public hkContactMgrFactory {
public:
    static void* operator new(unsigned int nbytes) {
        hkReferencedObject* b = (hkReferencedObject*)g_hkMemory_0037B1A0->allocateChunk(nbytes, 4);
        b->m_memSizeAndFlags = (u16)nbytes;
        return b;
    }
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, 4);
    }
    hkNullContactMgrFactory() {}
    ~hkNullContactMgrFactory();   // 0x001A6D90
    void* createContactMgr(const void* bodyA, const void* bodyB, const void* input) override;   // 0x001A6D50
    hkNullContactMgr m_contactMgr;   // 0x08 (its vftable only; +0x0C unused)
};
PON_SIZE(hkNullContactMgrFactory, 0x10);

// The collision dispatcher's method that installs a factory for a quality
// (hkcollide, 0x00197640).
void __thiscall hkCollisionDispatcher_setContactMgrFactory_00197640(hkCollisionDispatcher* dispatcher,
                                                                    hkContactMgrFactory* factory, int quality);
PON_REF(0x00197640, &hkCollisionDispatcher_setContactMgrFactory_00197640);

// ---- world callbacks (hkWorldCallbackUtil, 0x001B1E60-0x001B2780) --------------------------------
void hkWorldCallbackUtil_fireActionRemoved_001B1ED0(hkWorld* world, hkAction* action);
PON_REF(0x001B1ED0, &hkWorldCallbackUtil_fireActionRemoved_001B1ED0);
void hkWorldCallbackUtil_fireConstraintRemoved_001B2170(hkWorld* world, hkConstraint* constraint);
PON_REF(0x001B2170, &hkWorldCallbackUtil_fireConstraintRemoved_001B2170);
void hkWorldCallbackUtil_fireIslandActivated_001B2400(hkWorld* world, hkSimulationIsland* island);
PON_REF(0x001B2400, &hkWorldCallbackUtil_fireIslandActivated_001B2400);
void hkWorldCallbackUtil_fireIslandDeactivated_001B24E0(hkWorld* world, hkSimulationIsland* island);
PON_REF(0x001B24E0, &hkWorldCallbackUtil_fireIslandDeactivated_001B24E0);


// hkArray<T*>::insertAt(index, other array): an out-of-line template member
// (thiscall; capacity doubled from the masked capacity).
void __thiscall hkArray_insertAt_001A6C80(hkArray<void*>* a, int index, const hkArray<void*>* src);

// Cross-file library methods (defined in other files of this library).
PON_REF(0x001B0880, &hkSimulationIsland::removeAction);
PON_REF(0x001B0B50, &hkSimulationIsland::addEntity);
PON_REF(0x00206C80, &hkWorldRayCaster::castRay);
PON_REF(0x001AE9B0, &hkRigidBody::getCinfo);
PON_REF(0x001AF680, &hkRigidBody::updateFromCinfo);

// ---- stack-allocated local arrays (hkLocalArray<T>) -------------------------------------------
// The storage comes from the memory manager's stack (part 1's hkMemory
// fields); out-of-line template members, one instantiation per element type
// (each with its own EH table, so the linker did not fold them).
template <typename T>
struct hkLocalArray : public hkArray<T> {
    hkLocalArray(int capacity);
    ~hkLocalArray();
    T* m_localMemory;       // 0x0C
    s32 m_initialCapacity;  // 0x10
};
template <typename T>
static inline void hkLocalArray_construct(hkLocalArray<T>* a, int n, int bytes) {
    a->m_data = 0;
    a->m_size = 0;
    a->m_capacityAndFlags = (s32)0x80000000;
    hkMemory* mem = g_hkMemory_0037B1A0;
    void* p;
    if (bytes > mem->m_stackFree) {
        p = mem->allocateStack(bytes);
    } else {
        p = mem->m_stackCurrent;
        mem->m_stackCurrent += bytes;
        mem->m_stackFree -= bytes;
    }
    a->m_data = (T*)p;
    a->m_localMemory = (T*)p;
    a->m_capacityAndFlags = n | (s32)0x80000000;
    a->m_initialCapacity = n;
}
template <typename T>
static inline void hkLocalArray_destruct(hkLocalArray<T>* a, int bytes) {
    hkMemory* mem = g_hkMemory_0037B1A0;
    if (bytes == 0 || ((u8*)a->m_localMemory != mem->m_stackData && mem->m_stackData != 0)) {
        mem->m_stackCurrent -= bytes;
        mem->m_stackFree += bytes;
    } else {
        mem->deallocateStack(a->m_localMemory, bytes);
    }
    hkArray_free(*a);
}

// Element types of the local arrays (8 / 16 bytes). Names hypotheses.
struct hkBroadPhaseHandlePair {
    void* m_a;
    void* m_b;
};
struct hkEntityPair {
    hkEntity* m_entityA;
    hkEntity* m_entityB;
};

// ---- broad phase listeners -----------------------------------------------------------------
// hkBroadPhaseListener itself is declared in Matrix/Shared/havok/HavokLib.h
// (the simulation island derives from it).
// The collector of the islands whose pairs change when a world object's broad
// phase entry is added or removed (vftable 0x002B1ED0: deleting destructor
// 0x001A99B0, slots 0x001A8220 / 0x001A82F0); a local with storage for four
// islands. The pair's other handle is the object's collidable + 0x10. Name hypothesis.
class hkIslandPairCollector : public hkBroadPhaseListener {
public:
    ~hkIslandPairCollector();   // 0x001A83D0
    void addCollisionPair(const hkBroadPhaseHandlePair& pair) override;      // 0x001A8220
    void removeCollisionPair(const hkBroadPhaseHandlePair& pair) override;   // 0x001A82F0
    const hkCollidable* m_collidable;           // 0x04
    hkArray<hkSimulationIsland*> m_islands;     // 0x08
    hkSimulationIsland* m_islandStorage[4];     // 0x14
};
PON_SIZE(hkIslandPairCollector, 0x24);
#ifdef HK_EMIT_WORLD_COPIES
#define HK_COPY_WORLD __attribute__((used))
#else
#define HK_COPY_WORLD
#endif
inline HK_COPY_WORLD hkBroadPhaseListener::~hkBroadPhaseListener() {
    ;
}
// The pair's other object (the handle is the collidable's +0x10).
// The collidable of a broad phase handle (handle - 0x10), NULL for none. The
// original passes the result by reference even when it is NULL; the barrier
// keeps clang from dropping the NULL test.
static inline hkCollidable* hkHandleCollidable(const void* handle) {
    hkCollidable* c = handle != NULL ? (hkCollidable*)((const u8*)handle - 0x10) : NULL;
    __asm__("" : "+r"(c));
    return c;
}
static inline const hkCollidable* hkOtherCollidable(const hkCollidable* self, const hkBroadPhaseHandlePair& pair) {
    const void* own = self != NULL ? (const u8*)self + 0x10 : NULL;
    const void* other = pair.m_a;
    if (other == own)
        other = pair.m_b;
    const hkCollidable* c = other != NULL ? (const hkCollidable*)((const u8*)other - 0x10) : NULL;
    // The original dereferences the result even when it is NULL (reading
    // address 0x20); the barrier keeps clang from folding the NULL test into
    // the dereference.
    __asm__("" : "+r"(c));
    return c;
}

// hkNullCollisionFilter (class description 0x003969F0): every query answers
// true. hkSerializable with the four filter interfaces at +8 / +0xC / +0x10 /
// +0x14 (vftables 0x002B1EBC / B8 / B0 / A8 / A4). It does not derive from the
// game's hkCollisionFilter declaration (whose constructor is a game out-of-line
// copy; this one is inlined), but has its layout.
class hkNullCollisionFilter : public hkSerializable,
                              public hkCollidableCollidableFilter,
                              public hkShapeCollectionFilter,
                              public hkRayShapeCollectionFilter,
                              public hkRayCollidableFilter {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    // Inline (the world's constructor inlines it); out-of-line copy 0x001A77D0
    // (hkWorld.cpp), which setCollisionFilter calls.
    hkNullCollisionFilter();
    ~hkNullCollisionFilter();   // 0x001A78A0
    const hkClass* getClassType() override;   // 0x00206EE0 (outside this block)
    hkBool* isCollisionEnabled(hkBool* result, const hkCollidable& a, const hkCollidable& b) const override;
    hkBool* isCollisionEnabled(hkBool* result, const void* input, const void* bodyA, const void* bodyB,
                               const void* collection, u32 key) const override;
    hkBool* isCollisionEnabled(hkBool* result, const void* input, const hkShape& collection, u32 key) const override;
    hkBool* isCollisionEnabled(hkBool* result, const hkWorldRayCastInputView& input,
                               const hkCollidable& collidable) const override;
};
PON_SIZE(hkNullCollisionFilter, 0x18);
inline HK_COPY_WORLD hkNullCollisionFilter::hkNullCollisionFilter() {
}
// The out-of-line copy, called by name where the original calls it.
hkNullCollisionFilter* __thiscall hkNullCollisionFilter_ctor_001A77D0(void* mem);
PON_REF(0x001A77D0, &hkNullCollisionFilter_ctor_001A77D0);
void hkWorldCallbackUtil_fireConstraintAdded_001B2100(hkWorld* world, hkConstraint* constraint);
PON_REF(0x001B2100, &hkWorldCallbackUtil_fireConstraintAdded_001B2100);
PON_REF(0x001B0BB0, &hkSimulationIsland::addConstraint);

// ---- broad phase -------------------------------------------------------------------------------
// The broad phase (world +0xC4; the 3-axis sweep, outside this block): slot 1
// adds an object (its handle, AABB; the new pairs out), 3 removes one, 9 finds
// the objects overlapping an AABB. Slot names hypotheses.
class hkBroadPhase : public hkReferencedObject {
public:
    virtual void addObject(void* handle, const hkAabb& aabb, hkArray<hkBroadPhaseHandlePair>& newPairs);   // slot 1
    virtual void vf02();
    virtual void removeObject(void* handle, hkArray<hkBroadPhaseHandlePair>& delPairs);                    // slot 3
    virtual void vf04();
    // Slot 5: moves objects (their handles, new AABBs); the pairs that start
    // and stop overlapping out (hkPhantom::updateBroadPhase 0x001AC2A0; the
    // 3-axis sweep's 0x00207640).
    virtual void updateAabbs(void* const* handles, const hkAabb* aabbs, int numObjects,
                             hkArray<hkBroadPhaseHandlePair>& newPairs, hkArray<hkBroadPhaseHandlePair>& delPairs);
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void querySingleAabb(const hkAabb& aabb, hkArray<hkBroadPhaseHandlePair>& pairs) const;      // slot 9
};
// Dispatches broad phase pairs to listeners (world +0x138; its default
// listener is embedded at +0x100). Name and members hypotheses.
class hkTypedBroadPhaseDispatcher {
public:
    void addPairs(hkBroadPhaseHandlePair* newPairs, int numNew, hkBroadPhaseHandlePair* delPairs, int numDel,
                  const hkCollidableCollidableFilter* filter);   // 0x002069A0 (outside this block)
    u8 m_00[0x24];
    hkBroadPhaseListener* m_listener;   // 0x24: the listener the world swaps for its pair collector
    hkBroadPhaseListener* m_28;         // 0x28: the world's default listener (also 0x44 / 0x48)
    u8 m_2C[0x44 - 0x2C];
    hkBroadPhaseListener* m_44;
    hkBroadPhaseListener* m_48;
};
PON_REF(0x002069A0, &hkTypedBroadPhaseDispatcher::addPairs);
// Puts the smaller id first in every pair and sorts the pairs (cdecl;
// src/havok/hkcollide/dispatch/hkTypedBroadPhaseDispatcher.cpp).
void hkBroadPhaseHandlePair_sort_00206C30(hkBroadPhaseHandlePair* pairs, int n);
PON_REF(0x00206C30, &hkBroadPhaseHandlePair_sort_00206C30);

static inline void* hkBroadPhaseHandleOf(hkCollidable* c) {
    return c != NULL ? (void*)c->m_broadPhaseHandle : NULL;
}
static inline const hkCollidableCollidableFilter* hkCcFilter(const hkCollisionFilter* f) {
    return f;
}
static inline bool hkIsFixedIsland(const hkSimulationIsland* island) {
    return island->m_storageIndex == -1;
}

// hkArray::setSize(0): the reallocation test cannot pass (the capacity is
// masked first); MSVC still emitted it.
template <typename T>
static inline void hkArray_setSizeZero(hkArray<T>& a) {
    int cap = a.m_capacityAndFlags & 0x7FFFFFFF;
    if (cap < 0) {
        int c = cap + cap;
        if (c <= 0)
            c = 0;
        hkArrayUtil::reserve(&a, c, sizeof(T));
    }
    a.m_size = 0;
}

// hkInplaceArray<T, N>: storage for N elements in place (not owned: bit 31).
template <typename T, int N>
struct hkInplaceArray : public hkArray<T> {
    hkInplaceArray() {
        this->m_data = m_storage;
        this->m_size = 0;
        this->m_capacityAndFlags = (s32)(0x80000000u | N);
    }
    T m_storage[N];
};
template <typename T>
using hkInplaceArray4 = hkInplaceArray<T, 4>;

void hkWorldCallbackUtil_fireActionAdded_001B1E60(hkWorld* world, hkAction* action);
PON_REF(0x001B1E60, &hkWorldCallbackUtil_fireActionAdded_001B1E60);
void hkWorldCallbackUtil_firePhantomAdded_001B2020(hkWorld* world, hkPhantom* phantom);
PON_REF(0x001B2020, &hkWorldCallbackUtil_firePhantomAdded_001B2020);
void hkWorldCallbackUtil_firePhantomRemoved_001B2090(hkWorld* world, hkPhantom* phantom);
PON_REF(0x001B2090, &hkWorldCallbackUtil_firePhantomRemoved_001B2090);
PON_REF(0x001AFEE0, &hkSimulationIsland::removeEntity);
PON_REF(0x001B0C20, &hkSimulationIsland::addAction);
PON_REF(0x001B1260, &hkSimulationIsland::processPairs);
PON_REF(0x001B1BE0, &hkSimulationIsland::getEdges);

// The time step (a local of stepDeltaTime: the step and its inverse).
struct hkStepInfo {
    f32 m_deltaTime;
    f32 m_invDeltaTime;
};
// The collision input's shape collection filter (+4, inside hkcollide.h's
// hkCollisionInput padding).
static inline const void*& hkInputShapeCollectionFilter(hkProcessCollisionInput* input) {
    return *(const void**)((u8*)input + 4);
}
void hkWorldCallbackUtil_fireEntityAdded_001B1F40(hkWorld* world, hkEntity* entity);
PON_REF(0x001B1F40, &hkWorldCallbackUtil_fireEntityAdded_001B1F40);
void hkWorldCallbackUtil_fireEntityRemoved_001B1FB0(hkWorld* world, hkEntity* entity);
PON_REF(0x001B1FB0, &hkWorldCallbackUtil_fireEntityRemoved_001B1FB0);
void hkEntityCallbackUtil_fireEntityRemoved_001AFB70(hkEntity* entity);
PON_REF(0x001AFB70, &hkEntityCallbackUtil_fireEntityRemoved_001AFB70);

// ---- the islands' agent lists ---------------------------------------------------------------------
// An entry of an island's collision agent list (island +0x68; 16 bytes): the
// two broad phase handles (sorted by their ids, handle[1]), the agent and one
// more word. The agent's slot 5 releases it, then its +8 object's slot 4.
// Names hypotheses.
class hkIslandAgent {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void release();   // slot 5
    u32 m_04;
    hkIslandAgent* m_contactMgr;   // 0x08: released through slot 4
};
struct hkIslandAgentEntry {
    const u32* m_handleA;    // 0x00: broad phase handle; [1] its id
    const u32* m_handleB;    // 0x04
    hkIslandAgent* m_agent;  // 0x08
    u32 m_0C;
};
PON_SIZE(hkIslandAgentEntry, 0x10);
// hkArray::reserveExactly: room for n elements, no more.
template <typename T>
static inline void hkArray_reserveExactly(hkArray<T>& a, int n) {
    if ((a.m_capacityAndFlags & 0x7FFFFFFF) < n)
        hkArrayUtil::reserve(&a, n, sizeof(T));
}
// hkArray::setSize (capacity doubled from the masked capacity).
template <typename T>
static inline void hkArray_setSize(hkArray<T>& a, int n) {
    int cap = a.m_capacityAndFlags & 0x7FFFFFFF;
    if (cap < n) {
        cap += cap;
        if (n >= cap)
            cap = n;
        hkArrayUtil::reserve(&a, cap, sizeof(T));
    }
    a.m_size = n;
}

// What a constraint tells its island (constraint slot 10, island slots 2 / 3);
// 16 bytes on the callers' stacks. Contents unknown.
struct hkConstraintInfo {
    u32 m_data[4];
};
static inline hkConstraintPhysicsView* hkView(hkConstraint* c) {
    return (hkConstraintPhysicsView*)c;
}

// ---- timer names (.rdata strings of this library's objects) -----------------------------------------
extern const char g_hkTimerLt_002B0D44[];                    // "lt"
PON_REF(0x002B0D44, &g_hkTimerLt_002B0D44);
extern const char g_hkTimerStPostCollideCB_002B1EDC[];
PON_REF(0x002B1EDC, &g_hkTimerStPostCollideCB_002B1EDC);
extern const char g_hkTimerTtIslandPostCollideCb_002B1EEC[];
PON_REF(0x002B1EEC, &g_hkTimerTtIslandPostCollideCb_002B1EEC);
extern const char g_hkTimerLtSimulate_002B1F04[];
PON_REF(0x002B1F04, &g_hkTimerLtSimulate_002B1F04);
extern const char g_hkTimerTtPostSimulateCb_002B1F18[];
PON_REF(0x002B1F18, &g_hkTimerTtPostSimulateCb_002B1F18);
extern const char g_hkTimerTtPostIntegrateCb_002B1F2C[];
PON_REF(0x002B1F2C, &g_hkTimerTtPostIntegrateCb_002B1F2C);
extern const char g_hkTimerLtSimulate_002B1F40[];
PON_REF(0x002B1F40, &g_hkTimerLtSimulate_002B1F40);

void hkWorldCallbackUtil_fireIslandPostCollide_001B2780(hkWorld* world, hkSimulationIsland* island, const hkStepInfo& info);
PON_REF(0x001B2780, &hkWorldCallbackUtil_fireIslandPostCollide_001B2780);
void hkWorldCallbackUtil_firePostCollide_001B2660(hkWorld* world, const hkStepInfo& info);
PON_REF(0x001B2660, &hkWorldCallbackUtil_firePostCollide_001B2660);
void hkWorldCallbackUtil_fireIslandPostIntegrate_001B26F0(hkWorld* world, hkSimulationIsland* island, const hkStepInfo& info);
PON_REF(0x001B26F0, &hkWorldCallbackUtil_fireIslandPostIntegrate_001B26F0);
void hkWorldCallbackUtil_firePostSimulate_001B25C0(hkWorld* world, const hkStepInfo& info);
PON_REF(0x001B25C0, &hkWorldCallbackUtil_firePostSimulate_001B25C0);
PON_REF(0x001B1BA0, &hkSimulationIsland::collide);
PON_REF(0x001B09F0, &hkSimulationIsland::shouldDeactivate);
PON_REF(0x001B08E0, &hkSimulationIsland::integrate);
// The library's empty function (part 3: src/havok/hkbase/hkFoldedStubs.cpp).
void hkEmptyFunction_001D66A0();
PON_REF(0x001D66A0, &hkEmptyFunction_001D66A0);

// ---- the world's construction (0x001AA8A0) --------------------------------------------------
// The error handler singleton (0x0037B1A4) and its strings.
extern hkError* g_hkError_0037B1A4;
PON_REF(0x0037B1A4, &g_hkError_0037B1A4);
extern const char g_hkErrorType_002B0440[];   // "Error"
PON_REF(0x002B0440, &g_hkErrorType_002B0440);
extern const char g_hkWorldVersionText1_002B1F6C[];   // "** Havok libs built with version ["
PON_REF(0x002B1F6C, &g_hkWorldVersionText1_002B1F6C);
extern const char g_hkWorldVersionText2_002B1F90[];   // "], used with code built with ["
PON_REF(0x002B1F90, &g_hkWorldVersionText2_002B1F90);
extern const char g_hkWorldVersionText3_002B1FB0[];   // "]. **"
PON_REF(0x002B1FB0, &g_hkWorldVersionText3_002B1FB0);
extern const char g_hkWorldFile_002B1F58[];           // ".\world\hkWorld.cpp"
PON_REF(0x002B1F58, &g_hkWorldFile_002B1F58);
// The broad phase (outside this block): created from the extent and marker count.
hkBroadPhase* hkBroadPhase_create_0020C200(const hkVector4* worldMin, const hkVector4* worldMax, int numMarkers);
PON_REF(0x0020C200, &hkBroadPhase_create_0020C200);
// The dispatcher's constructor and destructor (outside this block; 0x104 bytes,
// memory class 0x22, allocated without a size header and NULL-tested).
hkTypedBroadPhaseDispatcher* __thiscall hkTypedBroadPhaseDispatcher_ctor_00206B20(void* mem);
PON_REF(0x00206B20, &hkTypedBroadPhaseDispatcher_ctor_00206B20);
void __thiscall hkTypedBroadPhaseDispatcher_dtor_00206960(hkTypedBroadPhaseDispatcher* d);
PON_REF(0x00206960, &hkTypedBroadPhaseDispatcher_dtor_00206960);
// hkClass::isTypeOf (part 1's hkClass.cpp), hidden result pointer explicit.
hkBool* __thiscall hkClass_isTypeOf_001854B0(const hkClass* cls, hkBool* result, hkSerializable* object);
PON_REF(0x001854B0, &hkClass_isTypeOf_001854B0);
extern hkClass g_hkCollisionFilterClass_0037B220;
PON_REF(0x0037B220, &g_hkCollisionFilterClass_0037B220);
extern hkClass g_hkActionClass_0037B644;
PON_REF(0x0037B644, &g_hkActionClass_0037B644);
extern hkClass g_hkConstraintClass_0037B66C;
PON_REF(0x0037B66C, &g_hkConstraintClass_0037B66C);
extern hkClass g_hkPhantomClass_0037B694;
PON_REF(0x0037B694, &g_hkPhantomClass_0037B694);
// The null agent's creation function (part 1) and the dispatcher constructor.
hkCollisionAgent* hkNullAgent_create_0019CD10();
PON_REF(0x0019CD10, &hkNullAgent_create_0019CD10);
hkCollisionDispatcher* __thiscall hkCollisionDispatcher_ctor_00197BF0(void* mem, void* defaultCreateFunc,
                                                                      hkReferencedObject* factory);
PON_REF(0x00197BF0, &hkCollisionDispatcher_ctor_00197BF0);
// An allocation without a size header (NULL-tested by the callers: a
// non-throwing class allocator in the original).
static inline void* hkAllocateNoHeader(int nbytes, int memClass) {
    void* p = g_hkMemory_0037B1A0->allocateChunk(nbytes, memClass);
    __asm__("" : "+r"(p));   // keeps the callers' NULL tests
    return p;
}
// The vftable of the dispatcher's default listener (0x002B1E5C: 0x00206970,
// 0x001AFD50, 0x001AFDD0), stored into a 4-byte object.
extern const void* const g_hkDefaultBroadPhaseListenerVftable_002B1E5C[];
PON_REF(0x002B1E5C, &g_hkDefaultBroadPhaseListenerVftable_002B1E5C);
// hkSerializable's slot 2 called directly (part 1: unregisters the object's name).
void __thiscall hkSerializable_vf02_00182A10(void* object, int registered);
PON_REF(0x00182A10, &hkSerializable_vf02_00182A10);
void hkWorldCallbackUtil_fireWorldDeleted_001B2390(hkWorld* world);
PON_REF(0x001B2390, &hkWorldCallbackUtil_fireWorldDeleted_001B2390);
