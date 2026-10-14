// HavokLib.h - the Havok physics library as Shiny's havok\ code uses it.
//
// Havok is linked in (library code from 0x0017BBAD on) and stays external: its
// functions are bound to their original addresses, member functions with
// PON_REF, constructors and destructors through config/symbols.d. This is NOT
// Havok source. Class names come from RTTI (analysis/structures/rtti.json);
// layouts, virtual slots and what a method does come from the calling code in
// this binary. Method and field names are descriptive (hypotheses) unless they
// come from RTTI; library functions carry their address as a suffix.
//
// Inline methods are what the original inlined into Shiny's code. Where the
// original also emitted an out-of-line copy into one of Shiny's objects, that
// copy is reconstructed in the .cpp at whose position it lies (marked there).
#pragma once
#include <pon/pon.h>

// Out-of-line copies of inline methods: the .cpp at whose position the
// original's copy lies defines the matching HK_EMIT_*_COPIES macro before it
// includes this header, so that clang emits the inline definition there too
// (validated through config/generated_functions.d).
#ifdef HK_EMIT_ANTIGRAVITY_COPIES
#define HK_COPY_ANTIGRAVITY __attribute__((used))
#else
#define HK_COPY_ANTIGRAVITY
#endif
#ifdef HK_EMIT_BASESYSTEM_COPIES
#define HK_COPY_BASESYSTEM __attribute__((used))
#else
#define HK_COPY_BASESYSTEM
#endif
#ifdef HK_EMIT_BORDER_COPIES
#define HK_COPY_BORDER __attribute__((used))
#else
#define HK_COPY_BORDER
#endif
#ifdef HK_EMIT_BUOYANCY_COPIES
#define HK_COPY_BUOYANCY __attribute__((used))
#else
#define HK_COPY_BUOYANCY
#endif
#ifdef HK_EMIT_CONVERT_COPIES
#define HK_COPY_CONVERT __attribute__((used))
#else
#define HK_COPY_CONVERT
#endif

// ---- memory -------------------------------------------------------------------------
// The memory manager singleton (pointer at 0x0037B1A0, installed by
// SX2BaseSystem_Init through 0x00182C00). The instance is the pool allocator
// built by 0x00183180 (vftable 0x002B045C); hkMemory (RTTI vftable 0x0029F854)
// is its interface. Only the two slots Shiny's code calls are named.
class hkMemory {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void* allocateChunk(int nbytes, int memClass);             // slot 4 (+0x10)
    virtual void deallocateChunk(void* p, int nbytes, int memClass);   // slot 5 (+0x14)
    virtual void vf06();
    virtual void vf07();
    // Slot 8: the virtual destructor (inline; out-of-line copies 0x0010A6B9 and
    // the deleting destructor 0x0010A6C0, src/unknown/HavokConvert.cpp); slots
    // 0-7 are _purecall in hkMemory's vftable, slots 9 / 10 library code.
    virtual ~hkMemory();
    virtual void vf09();
    virtual void vf10();

    // The instance (inline; out-of-line copy 0x000FA31F, SX2AntiGravityAction.cpp).
    static hkMemory* getInstance();
};
extern hkMemory* g_hkMemory_0037B1A0;
PON_REF(0x0037B1A0, &g_hkMemory_0037B1A0);
inline HK_COPY_ANTIGRAVITY hkMemory* hkMemory::getInstance() {
    return g_hkMemory_0037B1A0;
}
// Not a trivial body, so that clang stores the vftable as the original does.
inline HK_COPY_CONVERT hkMemory::~hkMemory() {
    ;
}

// Memory classes (the last argument of allocateChunk/deallocateChunk) as used by
// the classes of these files. The numbers are the original's; names describe
// which classes use them.
enum {
    HK_MEMCLASS_BORDER = 0x0B,       // SX2BroadPhaseBorder
    HK_MEMCLASS_BASE = 0x10,         // hkBaseObject's operator delete
    HK_MEMCLASS_ARRAY = 0x12,        // hkArray storage
    HK_MEMCLASS_SYSTEM = 0x13,       // console, stream buffer factory, error handler
    HK_MEMCLASS_STREAM = 0x15,       // stream readers / writers
    HK_MEMCLASS_CHARACTER = 0x22,    // SX2CharacterController.cpp
    HK_MEMCLASS_ACTION = 0x24,       // hkAction subclasses
    HK_MEMCLASS_ENTITY = 0x28,       // rigid bodies
    HK_MEMCLASS_PHANTOM = 0x2C,      // phantoms
};

// Class allocator of hkReferencedObject subclasses: operator new stores the
// allocation size in m_memSizeAndFlags, operator delete returns that many bytes.
#define HK_DECLARE_ALLOCATOR(MEMCLASS)                                                      \
    static void* operator new(unsigned int nbytes) {                                     \
        hkReferencedObject* b =                                                          \
            (hkReferencedObject*)g_hkMemory_0037B1A0->allocateChunk(nbytes, MEMCLASS);   \
        b->m_memSizeAndFlags = (u16)nbytes;                                              \
        return b;                                                                        \
    }                                                                                    \
    static void operator delete(void* p) {                                               \
        g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, \
                                             MEMCLASS);                                  \
    }

// ---- base objects -----------------------------------------------------------------
// hkBaseObject's own operator delete (memory class 0x10) reads the size field of
// hkReferencedObject (+4) too.
class hkBaseObject {
public:
    virtual ~hkBaseObject();
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, ((const u16*)p)[2], HK_MEMCLASS_BASE);
    }
};
// The empty statement keeps clang from skipping the vptr store MSVC makes.
inline hkBaseObject::~hkBaseObject() {
    ;
}

class hkReferencedObject : public hkBaseObject {
public:
    hkReferencedObject() : m_referenceCount(1) {}   // the size is set by operator new
    ~hkReferencedObject();                          // out-of-line copy 0x000FADDF (SX2BaseSystem.cpp)
    void addReference() { ++m_referenceCount; }
    void removeReference() {
        if (--m_referenceCount == 0)
            delete this;
    }

    u16 m_memSizeAndFlags;   // 0x04: allocation size, written by the class operator new
    s16 m_referenceCount;    // 0x06
};
PON_SIZE(hkReferencedObject, 8);
inline HK_COPY_BASESYSTEM hkReferencedObject::~hkReferencedObject() {
    ;
}

// hkSerializable (RTTI vftable 0x0029EF2C) adds slots 1-4 (library code).
// Slot 2 (0x00182A10) registers (argument != 0) or unregisters the object in a
// library table (0x0037B174) and sets / clears bit 15 of m_memSizeAndFlags.
// The destructor is out of line in SX2CollisionFilter.cpp (0x000FF158), the
// first object that needed it; it is called, never inlined.
class hkSerializable : public hkReferencedObject {
public:
    ~hkSerializable();                 // 0x000FF158 (SX2CollisionFilter.cpp)
    virtual void vf01();
    virtual void vf02(int registered); // 0x00182A10 (config/symbols.d/SX2CollisionFilter.tsv)
    virtual void vf03();
    virtual void vf04();
};

// ---- small value types ----------------------------------------------------------------
// hkBool: a byte. Methods return it through a hidden pointer (MSVC returns every
// class type that way from member functions) and callers read it back through
// the returned EAX; such methods are declared with that pointer explicit.
struct hkBool {
    u8 m_bool;
    hkBool() {}
    hkBool(bool b) : m_bool(b) {}
    operator bool() const;   // inline below; out-of-line copy 0x000FA317 (SX2AntiGravityAction.cpp)
};
inline HK_COPY_ANTIGRAVITY hkBool::operator bool() const {
    return m_bool != 0;
}

typedef float hkQuadReal __attribute__((vector_size(16)));

// A scalar in the first lane of an SSE register (upper lanes zero).
struct hkSimdReal {
    hkQuadReal m_real;
    hkSimdReal(f32 x);       // inline below; out-of-line copy 0x000FA325 (SX2AntiGravityAction.cpp)
};
inline HK_COPY_ANTIGRAVITY hkSimdReal::hkSimdReal(f32 x) {
    m_real = (hkQuadReal){x, 0.0f, 0.0f, 0.0f};
}

struct hkTransform;

struct __attribute__((aligned(16))) hkVector4 {
    hkQuadReal m_quad;
    hkVector4();             // inline below; out-of-line copy 0x000FA33B (SX2AntiGravityAction.cpp)
    // Library: this = t * v (rotation and translation).
    void setTransformedPos_001B69D0(const hkTransform& t, const hkVector4& v);
};
inline HK_COPY_ANTIGRAVITY hkVector4::hkVector4() {}

// hkArray<T>: data, size, capacity in the low 31 bits (bit 31: storage not owned).
template <typename T>
struct hkArray {
    T* m_data;
    s32 m_size;
    s32 m_capacityAndFlags;
};

// A property of a world object (hkWorldObject::m_properties).
struct hkPropertyValue {
    u32 m_data;
};
struct hkProperty {
    u32 m_key;
    hkPropertyValue m_value;
};
PON_SIZE(hkProperty, 8);

PON_REF(0x001B69D0, &hkVector4::setTransformedPos_001B69D0);

// A rigid transform: rotation columns, then the translation. Library methods.
struct hkTransform {
    hkVector4 m_rotation[3];   // 0x00: columns
    hkVector4 m_translation;   // 0x30
    void get4x4ColumnMajor_001B6710(f32* out) const;   // 16 floats, w row (0, 0, 0, 1)
    void setInverse_001B67F0(const hkTransform& t);
    void setMul_001B6850(const hkTransform& a, const hkTransform& b);
};
PON_SIZE(hkTransform, 0x40);
PON_REF(0x001B6710, &hkTransform::get4x4ColumnMajor_001B6710);
PON_REF(0x001B67F0, &hkTransform::setInverse_001B67F0);
PON_REF(0x001B6850, &hkTransform::setMul_001B6850);

// An axis-aligned box.
struct hkAabb {
    hkVector4 m_min;
    hkVector4 m_max;
    // Whether the boxes overlap (x, y, z; touching counts). 0x000FF84F
    // (SX2CollisionMesh.cpp), hidden result pointer explicit.
    hkBool* overlaps(hkBool* result, const hkAabb& other) const;
};

// ---- shapes ------------------------------------------------------------------------------
// hkShape: slot 5 returns the shape type (10 = a shape collection, iterated by
// key), slot 6 the AABB under a transform with a tolerance, slot 8 casts a ray
// (SX2CollisionMesh.cpp: hkTriangleShape, SX2BvTreeShape). Shapes live in
// memory class 0x22 (hkShape's deleting destructor 0x000FFAE6). The
// destructor is inline; its out-of-line copy 0x000FF84A is written out in
// SX2CollisionMesh.cpp (clang replaces an empty inline destructor by its
// base's).
struct hkShapeRayCastInput;
struct hkShapeRayCastOutput;
class hkShape : public hkSerializable {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    ~hkShape();
    virtual s32 getType();                                                       // slot 5 (+0x14)
    virtual void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out);   // slot 6 (+0x18)
    virtual void vf07();
    virtual hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                            hkShapeRayCastOutput& output) const;                   // slot 8 (+0x20)
    virtual void vf09();
    virtual void vf0A();
};
inline hkShape::~hkShape() {}

// A shape collection (type 10): child shapes by key, -1 ends the iteration.
class hkShapeCollection : public hkShape {
public:
    virtual u32 getFirstKey();                // slot 11 (+0x2C)
    virtual u32 getNextKey(u32 key);          // slot 12 (+0x30)
    // Slot 13 (+0x34): the child built in `buffer` (SX2CollisionMesh: a triangle).
    // Not an overload of getChildShape: MSVC (and clang) group overloaded
    // virtual functions in one place of the vftable.
    virtual hkShape* getChildShapeInBuffer(u32 key, void* buffer);
    virtual void vf0E();
    virtual hkShape* getChildShape(u32 key);  // slot 15 (+0x3C)
};

// ---- world objects ---------------------------------------------------------------------
class hkWorld;
class hkWorldObject;
class hkMotion;
class hkShape;

// The collision part of a world object (embedded at hkWorldObject+0x0C). Field
// meanings from their uses: the shape (BuoyancyAction), the transform of the
// motion state at +0x20 (SX2ActorBody), the owner and its kind
// (overlap callbacks), the collision filter info (SX2BroadPhaseBorder).
struct hkCollidable {
    hkShape* m_shape;               // 0x00
    u32 m_shapeKey;                 // 0x04
    u8* m_motion;                   // 0x08: motion state; +0x20 is its transform
    hkCollidable* m_parent;         // 0x0C
    u8 m_10[0x18 - 0x10];
    s32 m_type;                     // 0x18: 1 = owned by an entity, 2 = by a phantom
    u32 m_collisionFilterInfo;      // 0x1C: SX2BroadPhaseBorder tests layers 9 and 11
    hkWorldObject* m_owner;         // 0x20
};
PON_SIZE(hkCollidable, 0x24);

class hkWorldObject : public hkSerializable {
public:
    // The value of a property, 0 if there is none (callers read the value
    // from their own result variable).
    hkPropertyValue getProperty(u32 key) const;          // 0x000FA412 (SX2AntiGravityAction.cpp)
    // Callers test the byte the returned EAX points at: the hidden result
    // pointer is explicit.
    hkBool* hasProperty(hkBool* result, u32 key) const;  // 0x000FA44A (SX2AntiGravityAction.cpp)
    // Library (thiscall; hidden result pointer explicit).
    hkPropertyValue* removeProperty_001AB740(hkPropertyValue* result, u32 key);
    void addProperty_001AB8D0(u32 key, hkPropertyValue value);

    hkWorld* m_world;                       // 0x08
    hkCollidable m_collidable;              // 0x0C
    hkArray<hkProperty> m_properties;       // 0x30
};
PON_OFFSET(hkWorldObject, m_world, 0x08);
PON_OFFSET(hkWorldObject, m_collidable, 0x0C);
PON_OFFSET(hkWorldObject, m_properties, 0x30);
PON_SIZE(hkWorldObject, 0x3C);
PON_REF(0x000FA412, &hkWorldObject::getProperty);
PON_REF(0x000FA44A, &hkWorldObject::hasProperty);
PON_REF(0x001AB740, &hkWorldObject::removeProperty_001AB740);
PON_REF(0x001AB8D0, &hkWorldObject::addProperty_001AB8D0);

// The simulation island of an entity: +0x20 its world, +0x24 a storage index,
// +0x29 the active flag (0x001A61F0 / 0x001A6210).
struct hkSimulationIsland {
    u8 m_00[0x20];
    hkWorld* m_world;     // 0x20
};

// The motion of a rigid body (hkEntity+0x3C). Virtual slots named from how the
// game uses them (hypotheses): 6 returns a motion type (6 and 7 are skipped by
// the anti-gravity region: keyframed / fixed), 20/21 set the linear / angular
// velocity, 22 a point velocity, 26/27 apply a force / impulse.
class hkMotion : public hkReferencedObject {
public:
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual int getType();                                              // slot 6 (+0x18)
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void setLinearVelocity(const hkVector4& v);                  // slot 20 (+0x50)
    virtual void setAngularVelocity(const hkVector4& v);                 // slot 21 (+0x54)
    virtual void getPointVelocity(const hkVector4& p, hkVector4& out);   // slot 22 (+0x58)
    virtual void applyLinearImpulse(const hkVector4& impulse);         // slot 23 (+0x5C) (SX2LevitateLaunchAction)
    virtual void vf24();
    virtual void vf25();
    virtual void applyForceAtPoint(const hkVector4& f, const hkVector4& p);  // slot 26 (+0x68)
    virtual void applyForce(const hkVector4& f);                          // slot 27 (+0x6C)

    // inline: the mass from the inverse mass (0 stays 0).
    x87 getMass() const;   // 0x000FA33E (SX2AntiGravityAction.cpp), result unrounded in ST0

    u8 m_08[0x20 - 0x08];
    hkVector4 m_inertiaAndMassInv;   // 0x20: w (0x2C) is the inverse mass
    u8 m_30[0x40 - 0x30];
    hkVector4 m_linearVelocity;      // 0x40
    hkVector4 m_angularVelocity;     // 0x50
};
PON_REF(0x000FA33E, &hkMotion::getMass);
PON_OFFSET(hkMotion, m_inertiaAndMassInv, 0x20);
PON_OFFSET(hkMotion, m_linearVelocity, 0x40);
PON_OFFSET(hkMotion, m_angularVelocity, 0x50);

class hkEntity : public hkWorldObject {
public:
    // Library (hidden result pointer explicit: callers read the returned EAX).
    hkBool* isActive_001A61F0(hkBool* result) const;
    void activate_001A6210();

    hkMotion* m_motion;                 // 0x3C
    u8 m_40[0x44 - 0x40];
    hkSimulationIsland* m_island;       // 0x44
    u8 m_48[0x50 - 0x48];
    f32 m_050;                          // 0x50: SX2ActorBody sets 0.6 (meaning unknown)
    u8 m_54[0x94 - 0x54];
    hkArray<class hkAction*> m_actions; // 0x94: SX2AntiGravityAction finds its action here
};
PON_OFFSET(hkEntity, m_motion, 0x3C);
PON_OFFSET(hkEntity, m_island, 0x44);
PON_OFFSET(hkEntity, m_050, 0x50);
PON_OFFSET(hkEntity, m_actions, 0x94);
PON_SIZE(hkEntity, 0xA0);
PON_REF(0x001A61F0, &hkEntity::isActive_001A61F0);
PON_REF(0x001A6210, &hkEntity::activate_001A6210);

class hkRigidBody : public hkEntity {
public:
    // Library constructor (from the construction info) and destructor
    // (config/symbols.d/SX2RigidBody.tsv; SX2RigidBody.cpp calls them).
    hkRigidBody(const void* cinfo);      // 0x001AEFC0
    ~hkRigidBody();                      // 0x001AE800
    x87 getMass() const;                 // 0x000FA368 (SX2AntiGravityAction.cpp)
    void activateIfInIsland();           // 0x000FA370 (SX2AntiGravityAction.cpp)
    // Inline; out-of-line copies 0x000FB6FA / 0x000FB70B (SX2BuoyancyAction.cpp).
    void setLinearVelocity(const hkVector4& v);
    void setAngularVelocity(const hkVector4& v);
};
PON_SIZE(hkRigidBody, 0xA0);
PON_REF(0x000FA368, &hkRigidBody::getMass);
PON_REF(0x000FA370, &hkRigidBody::activateIfInIsland);
inline HK_COPY_BUOYANCY void hkRigidBody::setLinearVelocity(const hkVector4& v) {
    activateIfInIsland();
    m_motion->setLinearVelocity(v);
}
inline HK_COPY_BUOYANCY void hkRigidBody::setAngularVelocity(const hkVector4& v) {
    activateIfInIsland();
    m_motion->setAngularVelocity(v);
}

// The world: library methods called by Shiny's code (thiscall).
class hkWorld {
public:
    void addAction_001A8AE0(class hkAction* action);
    void removeAction_001A6A50(class hkAction* action);
    hkWorldObject* addPhantom_001A8BE0(class hkPhantom* phantom);   // returns the phantom
    void addWorldDeletionListener_001A7110(class hkWorldDeletionListener* listener);
    void removeWorldDeletionListener_001A6AE0(class hkWorldDeletionListener* listener);

    u8 m_00[0xE0];
    hkVector4 m_gravity;        // 0xE0
    u8 m_F0[0x210 - 0xF0];
    hkVector4 m_broadPhaseMin;  // 0x210: the broad phase's extent (SX2BroadPhaseBorder)
    hkVector4 m_broadPhaseMax;  // 0x220
};
PON_OFFSET(hkWorld, m_gravity, 0xE0);
PON_OFFSET(hkWorld, m_broadPhaseMin, 0x210);
PON_REF(0x001A8AE0, &hkWorld::addAction_001A8AE0);
PON_REF(0x001A6A50, &hkWorld::removeAction_001A6A50);
PON_REF(0x001A8BE0, &hkWorld::addPhantom_001A8BE0);
PON_REF(0x001A7110, &hkWorld::addWorldDeletionListener_001A7110);
PON_REF(0x001A6AE0, &hkWorld::removeWorldDeletionListener_001A6AE0);

// ---- listeners and actions ---------------------------------------------------------------
// hkEntityListener: a vftable only (dtor + 3 callbacks). Its slot names differ
// from hkSerializable's so that hkAction's do not override them.
class hkEntityListener {
public:
    virtual ~hkEntityListener();   // library
    virtual void listener_vf01();
    virtual void listener_vf02(hkEntity* entity);   // slot 2: the entity is being removed (hypothesis)
    virtual void listener_vf03();
};

// hkAction: hkSerializable, with hkEntityListener at +8. Slot 5 is
// applyAction(stepInfo).
class hkAction : public hkSerializable, public hkEntityListener {
public:
    virtual void applyAction(const void* stepInfo);   // slot 5
    virtual void vf06();

    hkWorld* m_world;     // 0x0C
    u32 m_10;
    u32 m_userData;       // 0x14: SX2AntiGravityAction stores its property key there
};

class hkUnaryAction : public hkAction {
public:
    hkUnaryAction(hkEntity* entity);   // 0x001ABAD0
    ~hkUnaryAction();                  // 0x001ABA50
    void listener_vf02(hkEntity* entity) override;   // 0x001ABA30 (library; SX2LevitateLaunchAction calls it)
    hkEntity* m_entity;   // 0x18
};
PON_SIZE(hkUnaryAction, 0x1C);
PON_OFFSET(hkUnaryAction, m_world, 0x0C);
PON_OFFSET(hkUnaryAction, m_entity, 0x18);

// hkWorldDeletionListener: a vftable only. Its destructor 0x000FAFBB and deleting
// destructor 0x000FAFC2 (global operator delete) are in SX2BroadPhaseBorder.cpp.
class hkWorldDeletionListener {
public:
    virtual ~hkWorldDeletionListener();
    virtual void worldDeletedCallback(hkWorld* world);   // slot 1 (pure)
};
inline HK_COPY_BORDER hkWorldDeletionListener::~hkWorldDeletionListener() {
    ;
}

// The event of a phantom overlap callback: the phantom, then the collidable.
struct hkCollidableAddedEvent {
    class hkPhantom* m_phantom;
    hkCollidable* m_collidable;
};

class hkPhantomOverlapListener {
public:
    virtual void collidableAddedCallback(const hkCollidableAddedEvent& event);     // slot 0 (pure)
    virtual void collidableRemovedCallback(const hkCollidableAddedEvent& event);   // slot 1 (pure)
};

// ---- phantoms -------------------------------------------------------------------------------
// The construction info of an AABB phantom (local of SX2BroadPhaseBorder's
// constructor; argument of hkAabbPhantom's constructor): a properties array
// (+0x0C) and the AABB (+0x20, +0x30). Name and fields are hypotheses.
struct hkAabbPhantomCinfo {
    hkAabbPhantomCinfo();           // 0x001AC0D0
    ~hkAabbPhantomCinfo();          // 0x000FB18E (SX2BroadPhaseBorder.cpp; called, never inlined)
    u32 m_00;                       // 0x00: set to 1 by SX2BroadPhaseBorder
    u8 m_04[0x0C - 0x04];
    hkArray<hkProperty> m_properties;   // 0x0C
    u8 m_18[0x20 - 0x18];
    hkVector4 m_aabbMin;            // 0x20
    hkVector4 m_aabbMax;            // 0x30
};
PON_OFFSET(hkAabbPhantomCinfo, m_properties, 0x0C);
PON_OFFSET(hkAabbPhantomCinfo, m_aabbMin, 0x20);
PON_SIZE(hkAabbPhantomCinfo, 0x40);

// hkPhantom: slots 5-9 (7/8: an overlapping collidable is added / removed).
class hkPhantom : public hkWorldObject {
public:
    virtual void vf05();
    virtual void vf06();
    virtual void addOverlappingCollidable(hkCollidable* collidable, int a2);   // slot 7 (two words popped)
    virtual void removeOverlappingCollidable(hkCollidable* collidable);        // slot 8
    virtual void vf09();

    // Library.
    void addPhantomOverlapListener_001AC1A0(hkPhantomOverlapListener* listener);

    u8 m_3C[0x80 - 0x3C];
};
PON_REF(0x001AC1A0, &hkPhantom::addPhantomOverlapListener_001AC1A0);

class hkAabbPhantom : public hkPhantom {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_PHANTOM)
    hkAabbPhantom(const hkAabbPhantomCinfo* info);   // 0x001ABF00
    ~hkAabbPhantom();                                // 0x001ABF90
    hkArray<hkCollidable*> m_overlappingCollidables;   // 0x80
    u8 m_8C[0x90 - 0x8C];
};
PON_OFFSET(hkAabbPhantom, m_overlappingCollidables, 0x80);
PON_SIZE(hkAabbPhantom, 0x90);

// The rigid body owning a collidable, NULL for other owners (inline in the
// original wherever it appears).
inline hkRigidBody* hkGetRigidBody(const hkCollidable* collidable) {
    return collidable->m_type == 1 ? (hkRigidBody*)collidable->m_owner : NULL;
}
inline hkPhantom* hkGetPhantom(const hkCollidable* collidable) {
    return collidable->m_type == 2 ? (hkPhantom*)collidable->m_owner : NULL;
}
