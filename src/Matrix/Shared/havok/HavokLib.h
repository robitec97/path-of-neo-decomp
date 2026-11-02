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
// is its interface. Slot names other than 4 / 5 (which Shiny's code calls)
// describe what the pool allocator's slots do (src/havok/hkbase/memory/).
class hkOstream;
struct hkMemoryStatistics;
class hkMemory {
public:
    virtual void* allocate(int nbytes, int memClass);                        // slot 0: size kept in a header
    virtual void deallocate(void* p);                                        // slot 1
    virtual void* alignedAllocate(int alignment, int nbytes, int memClass);  // slot 2
    virtual void alignedDeallocate(void* p);                                 // slot 3
    virtual void* allocateChunk(int nbytes, int memClass);             // slot 4 (+0x10)
    virtual void deallocateChunk(void* p, int nbytes, int memClass);   // slot 5 (+0x14)
    virtual void printStatistics(hkOstream* os);                       // slot 6
    virtual void calculateStatistics(hkMemoryStatistics& stats);       // slot 7
    // Slot 8: the virtual destructor (inline; out-of-line copies 0x0010A6B9 and
    // the deleting destructor 0x0010A6C0, src/unknown/HavokConvert.cpp); slots
    // 0-7 are _purecall in hkMemory's vftable, slots 9 / 10 library code.
    virtual ~hkMemory();
    virtual void* allocateStack(int nbytes);                 // slot 9 (0x00182C40)
    virtual void deallocateStack(void* p, int nbytes);       // slot 10 (0x00182CB0)

    // The instance (inline; out-of-line copy 0x000FA31F, SX2AntiGravityAction.cpp).
    static hkMemory* getInstance();
    // Library (src/havok/hkbase/hkMemory.cpp).
    static void replaceInstance(hkMemory* memory);   // 0x00182C00 (the game: hkMemory_replaceInstance_00182C00)
    void setStackBuffer(void* buffer, int nbytes);   // 0x00182BE0

    s32 m_referenceCount;   // 0x04: replaceInstance deletes the old instance when it drops to 0
    // The stack allocator (slots 9 / 10): the free part of the current block.
    // A request that does not fit gets a new chunk whose first 16 bytes save
    // these four fields.
    u8* m_stackCurrent;     // 0x08
    s32 m_stackFree;        // 0x0C
    u8* m_stackBlock;       // 0x10: the current chunk (its header)
    u8* m_stackData;        // 0x14: the chunk's data (header + 0x10); -1 for the initial buffer
};
PON_OFFSET(hkMemory, m_stackData, 0x14);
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
// Slot 1 copies the registered name into a buffer, slot 3 returns the class
// description (src/havok/hkbase/hkSerializable.cpp); the argument of slot 2 is
// the name (NULL unregisters).
class hkClass;
class hkSerializable : public hkReferencedObject {
public:
    ~hkSerializable();                 // 0x000FF158 (SX2CollisionFilter.cpp)
    virtual int getName(char* buf, int bufSize);   // slot 1 (0x001829E0)
    virtual void vf02(int registered); // 0x00182A10 (config/symbols.d/SX2CollisionFilter.tsv)
    virtual const hkClass* getClassType();         // slot 3 (0x001828B0)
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
struct hkMatrix3;   // havok/hkmath/hkmath.h

struct __attribute__((aligned(16))) hkVector4 {
    hkQuadReal m_quad;
    hkVector4();             // inline below; out-of-line copy 0x000FA33B (SX2AntiGravityAction.cpp)
    // Library: this = t * v (rotation and translation).
    void setTransformedPos_001B69D0(const hkTransform& t, const hkVector4& v);
    // Library (src/havok/hkmath/hkVector4.cpp): t^-1 * v; r * v; r^T * v.
    void setTransformedInversePos(const hkTransform& t, const hkVector4& v);   // 0x001B6A20
    void setRotatedDir(const hkMatrix3& r, const hkVector4& v);                // 0x001B6AA0
    void setRotatedInverseDir(const hkMatrix3& r, const hkVector4& v);         // 0x001B6AF0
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
    // Library (src/havok/hkmath/hkTransform.cpp): from 16 floats (column major,
    // w row ignored); this = a^-1 * b.
    void set4x4ColumnMajor(const f32* p);                                 // 0x001B6780
    void setMulInverseMul(const hkTransform& a, const hkTransform& b);    // 0x001B68D0
    // Library (inline; out-of-line copy 0x001AC900, src/havok/hkdynamics/
    // phantom/hkSimpleShapePhantom.cpp): rotation and translation (x, y, z)
    // within epsilon. Hidden result pointer explicit.
    hkBool* isApproximatelyEqual(hkBool* result, const hkTransform& t, f32 epsilon) const;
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
    u32 m_broadPhaseHandle[2];      // 0x10: the broad phase entry (its address is the handle; [1] a phantom's id)
    s32 m_type;                     // 0x18: 1 = owned by an entity, 2 = by a phantom
    u32 m_collisionFilterInfo;      // 0x1C: SX2BroadPhaseBorder tests layers 9 and 11
    hkWorldObject* m_owner;         // 0x20
};
PON_SIZE(hkCollidable, 0x24);

// Selects the inline copy of a library constructor that the original also
// emitted out of line (MSVC inlined it at some call sites and called the copy
// at others).
struct hkInlined {};

class hkWorldObject : public hkSerializable {
public:
    // Library: a world object for a shape (NULL for AABB phantoms) and a
    // collidable type (2: phantom), no properties. Inline; the out-of-line copy
    // 0x001ABE70 (src/havok/hkdynamics/phantom/hkAabbPhantom.cpp) is called by
    // hkShapePhantom's constructor, hkAabbPhantom's inlines it (hkInlined).
    hkWorldObject(const hkShape* shape, s32 type);              // 0x001ABE70
    hkWorldObject(const hkShape* shape, s32 type, hkInlined);
    // The value of a property, 0 if there is none (callers read the value
    // from their own result variable).
    hkPropertyValue getProperty(u32 key) const;          // 0x000FA412 (SX2AntiGravityAction.cpp)
    // Callers test the byte the returned EAX points at: the hidden result
    // pointer is explicit.
    hkBool* hasProperty(hkBool* result, u32 key) const;  // 0x000FA44A (SX2AntiGravityAction.cpp)
    // Library (thiscall; hidden result pointer explicit).
    hkPropertyValue* removeProperty_001AB740(hkPropertyValue* result, u32 key);
    void addProperty_001AB8D0(u32 key, hkPropertyValue value);
    // Library (src/havok/hkdynamics/world/hkWorld.cpp); the construction info is
    // struct hkWorldObjectCinfo (havok/hkdynamics/hkdynamics.h).
    hkWorldObject(const struct hkWorldObjectCinfo& info);       // 0x001AB930
    ~hkWorldObject();                                           // 0x001A6480
    void getCinfo(struct hkWorldObjectCinfo& info) const;       // 0x001AB7D0
    void setFromCinfo(const struct hkWorldObjectCinfo& info);   // 0x001AB860

    hkWorld* m_world;                       // 0x08
    hkCollidable m_collidable;              // 0x0C
    hkArray<hkProperty> m_properties;       // 0x30
};
PON_OFFSET(hkWorldObject, m_world, 0x08);
PON_OFFSET(hkWorldObject, m_collidable, 0x0C);
PON_OFFSET(hkWorldObject, m_properties, 0x30);
PON_SIZE(hkWorldObject, 0x3C);
inline hkWorldObject::hkWorldObject(const hkShape* shape, s32 type, hkInlined) {
    m_world = NULL;
    m_collidable.m_shape = (hkShape*)shape;
    m_collidable.m_shapeKey = 0xFFFFFFFF;
    m_collidable.m_motion = NULL;
    m_collidable.m_parent = NULL;
    m_collidable.m_broadPhaseHandle[0] = 0;
    m_collidable.m_broadPhaseHandle[1] = 0;
    m_collidable.m_type = type;
    m_collidable.m_collisionFilterInfo = 0;
    m_collidable.m_owner = this;
    m_properties.m_data = NULL;
    m_properties.m_size = 0;
    m_properties.m_capacityAndFlags = (s32)0x80000000;
    if (shape != NULL)
        ((hkShape*)shape)->addReference();
}
PON_REF(0x000FA412, &hkWorldObject::getProperty);
PON_REF(0x000FA44A, &hkWorldObject::hasProperty);
PON_REF(0x001AB740, &hkWorldObject::removeProperty_001AB740);
PON_REF(0x001AB8D0, &hkWorldObject::addProperty_001AB8D0);

// The broad phase listener interface (library, src/havok/hkdynamics/; vftable
// 0x002B1E48: deleting destructor 0x001A67C0 with a 4-byte sized delete in
// memory class 0x1C; slots 1 / 2 add / remove a pair of broad phase
// handles). Name hypothesis.
struct hkBroadPhaseHandlePair;
class hkBroadPhaseListener {
public:
    // A class allocator with the class's own size (the derived collector's
    // deleting destructor 0x001A99B0 frees 4 bytes too).
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, 4, 0x1C);
    }
    // Inline (derived destructors store the vftable themselves); defined in
    // havok/hkdynamics/hkdynamics.h (out-of-line copy 0x001A6C10, hkWorld.cpp).
    virtual ~hkBroadPhaseListener();
    // Pure in the original (both slots of 0x002B1E48 are _purecall); declared
    // non-pure and bound to _purecall in config/symbols.d (clang traps an
    // abstract class's deleting destructor).
    virtual void addCollisionPair(const hkBroadPhaseHandlePair& pair);
    virtual void removeCollisionPair(const hkBroadPhaseHandlePair& pair);
};

// The simulation island's first base (0x1C bytes): a vftable, the allocation
// size the class operator new writes (+4) and the counts the island's slots
// 2-5 keep (+0x08-+0x18, zeroed by the constructor; there is no reference
// count). Name hypothesis.
class hkConstraintOwner : public hkBaseObject {
public:
    hkConstraintOwner() : m_08(0), m_0C(0), m_10(0), m_14(0), m_18(0) {}
    u16 m_memSizeAndFlags;  // 0x04
    u16 m_06;
    s32 m_08;             // 0x08: the largest of the constraints' first two info words
    s32 m_0C;             // 0x0C: sums of the constraints' info words 1-3 (0x0C / 0x10 / 0x18)
    s32 m_10;
    s32 m_14;             // 0x14: the sum of the entities' motion slot 5 counts
    s32 m_18;
};

// The simulation island of an entity (0xA8 bytes, memory class 0x2D; vftable
// 0x002B2FDC, the broad phase listener base at +0x1C with vftable 0x002B2FD0):
// +0x20 its world, +0x24 a storage index, +0x29 the active flag (0x001A61F0 /
// 0x001A6210). The library defines it in src/havok/hkdynamics/world/
// (hkSimulationIsland.cpp).
struct hkSimulationIsland : public hkConstraintOwner, public hkBroadPhaseListener {
    HK_DECLARE_ALLOCATOR(0x2D)
    hkSimulationIsland(hkWorld* world);                              // 0x001B1030
    ~hkSimulationIsland();                                           // 0x001B10F0 (slot 0, deleting: 0x001B1E30)
    virtual void removeConstraint(class hkConstraint* constraint);   // slot 1 (0x001AFF40)
    virtual void addConstraintInfo(class hkConstraint* constraint, struct hkConstraintInfo& info);      // slot 2 (0x001AFE40)
    virtual void removeConstraintInfo(class hkConstraint* constraint, struct hkConstraintInfo& info);   // slot 3 (0x001AFE90)
    virtual void addMotionCount(int n);                              // slot 4 (0x001AFEC0): m_14 += n
    virtual void removeMotionCount(int n);                           // slot 5 (0x001AFED0): m_14 -= n
    // The broad phase listener (+0x1C): the island's world sends it the
    // pairs of processPairs and merges them into the agent list.
    void addCollisionPair(const hkBroadPhaseHandlePair& pair) override;      // 0x001B0C60
    void removeCollisionPair(const hkBroadPhaseHandlePair& pair) override;   // 0x001AFFD0
    // Library methods (thiscall).
    void removeAction(class hkAction* action);                       // 0x001B0880
    void addEntity(class hkEntity* entity);                          // 0x001B0B50
    void collide(class hkBroadPhase* broadPhase, const void* input);   // 0x001B1BA0
    hkBool* shouldDeactivate(hkBool* result, const struct hkStepInfo& info);   // 0x001B09F0
    void integrate(const void* input);                               // 0x001B08E0
    void addConstraint(class hkConstraint* constraint);              // 0x001B0BB0
    void addRemovedPair(const struct hkBroadPhaseHandlePair& pair);  // 0x001A8380
    void removeEntity(class hkEntity* entity);                       // 0x001AFEE0
    void addAction(class hkAction* action);                          // 0x001B0C20
    void processPairs(struct hkBroadPhaseHandlePair* newPairs, int numNew, struct hkBroadPhaseHandlePair* delPairs,
                      int numDel);                                   // 0x001B1260
    // The connections between its entities (indices in m_entities) through
    // actions, constraints and agents, for hkWorld's island split.
    void getEdges(hkArray<struct hkUnionFindEdge>& edges);          // 0x001B1BE0
    void addPendingPair(const struct hkBroadPhaseHandlePair& pair);  // 0x001B0B10 (m_74)
    void collideBroadPhase(class hkBroadPhase* broadPhase, const void* input);    // 0x001B1450
    void collideNarrowPhaseBackstep(const void* input);              // 0x001B17C0
    void collideNarrowPhase(const void* input);                      // 0x001B1A70

    hkWorld* m_world;     // 0x20
    s32 m_storageIndex;   // 0x24: index in the world's active or inactive island array; -1 for the fixed island
    u8 m_28;              // 0x28: changed (entities, constraints, actions or agents removed): hkWorld checks for a split
    u8 m_isActive;        // 0x29
    u8 m_2A[0x2C - 0x2A];
    s8 m_2C;              // 0x2C: high-frequency deactivation checks passed in a row
    u8 m_2D[0x30 - 0x2D];
    u8 m_30;              // 0x30: set by the constructor, cleared when the island is activated
    f32 m_34;             // 0x34: high-frequency deactivation time (cleared when the island is activated)
    f32 m_38;             // 0x38: low-frequency deactivation time (cleared when the island is activated)
    hkArray<class hkEntity*> m_entities;   // 0x3C: storage for one in place at 0x48
    u8 m_48[0x4C - 0x48];
    hkArray<class hkAction*> m_actions;     // 0x4C
    hkArray<class hkConstraint*> m_constraints;   // 0x58: storage for one in place at 0x64
    u8 m_64[0x68 - 0x64];
    hkArray<struct hkIslandAgentEntry> m_agents;  // 0x68: sorted by the handles' ids
    hkArray<struct hkBroadPhaseHandlePair> m_74;  // 0x74: pairs for islands not yet integrated (m_30)
    hkArray<struct hkBroadPhaseHandlePair> m_addedPairs;     // 0x80
    hkArray<struct hkBroadPhaseHandlePair> m_removedPairs;   // 0x8C
    // processPairs' merge of the agent list: the collision input, the old
    // entries still to copy (cursor, end) and where the next entry goes.
    const void* m_98;                         // 0x98
    struct hkIslandAgentEntry* m_9C;          // 0x9C
    struct hkIslandAgentEntry* m_A0;          // 0xA0
    struct hkIslandAgentEntry* m_A4;          // 0xA4
};
PON_SIZE(hkConstraintOwner, 0x1C);
PON_OFFSET(hkSimulationIsland, m_world, 0x20);
PON_OFFSET(hkSimulationIsland, m_2C, 0x2C);
PON_OFFSET(hkSimulationIsland, m_34, 0x34);
PON_OFFSET(hkSimulationIsland, m_98, 0x98);
PON_OFFSET(hkSimulationIsland, m_removedPairs, 0x8C);
PON_OFFSET(hkSimulationIsland, m_isActive, 0x29);
PON_SIZE(hkSimulationIsland, 0xA8);

// The motion of a rigid body (hkEntity+0x3C). Virtual slots named from how the
// game uses them (hypotheses): 6 returns a motion type (6 and 7 are skipped by
// the anti-gravity region: keyframed / fixed), 20/21 set the linear / angular
// velocity, 22 a point velocity, 26/27 apply a force / impulse.
class hkMotion : public hkReferencedObject {
public:
    // Slots 1 / 2: the simulation island's integration (0x001B08E0) calls
    // slot 2 with the step info and the world's gravity, then slot 1 with the
    // step info (names hypotheses).
    virtual void integratePosition(const struct hkStepInfo& info);                               // slot 1 (+0x04)
    virtual void integrateVelocity(const struct hkStepInfo& info, const hkVector4& gravity);   // slot 2 (+0x08)
    virtual void vf03();
    virtual void vf04();
    // Slot 5 (+0x14): a count the simulation island sums over its entities
    // (island +0x14; hkWorld's island split moves it with the entity).
    virtual int vf05();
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
    // Memory class 0x28 (hkEntity's deleting destructor 0x001A6750; the game's
    // entity classes declare the same allocator themselves).
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_ENTITY)
    // Library (hidden result pointer explicit: callers read the returned EAX).
    hkBool* isActive_001A61F0(hkBool* result) const;
    void activate_001A6210();
    // Library (src/havok/hkdynamics/world/hkWorld.cpp; the construction info is
    // struct hkEntityCinfo, havok/hkdynamics/hkdynamics.h).
    hkEntity(const struct hkEntityCinfo& info);               // 0x001A6570
    ~hkEntity();                                              // 0x001A6610
    void requestDeactivation();                               // 0x001A6240
    void removeAction(class hkAction* action);                // 0x001A6270
    void removeConstraint(class hkConstraint* constraint);    // 0x001A62C0
    void removeActivationListener(void* listener);            // 0x001A6310
    void getCinfo(struct hkEntityCinfo& info) const;          // 0x001A6350
    void addAction(class hkAction* action);                   // 0x001A6380
    void addConstraint(class hkConstraint* constraint);       // 0x001A63C0
    void addActivationListener(void* listener);               // 0x001A6400
    void addCollisionListener(void* listener);                // 0x001A6440
    void setFromCinfo(const struct hkEntityCinfo& info);      // 0x001A6510
    void removeNullConstraints();                             // 0x001A7940
    void removeNullActions();                                 // 0x001A79B0
    void removeNullEntries();                                 // 0x001A7A20

    hkMotion* m_motion;                 // 0x3C
    u8 m_fixed;                         // 0x40: set by hkRigidBody's constructor for MOTION_FIXED (7)
    hkSimulationIsland* m_island;       // 0x44
    u8 m_collisionResponse;             // 0x48 (construction info member collisionResponse)
    f32 m_friction;                     // 0x4C (rigid body construction info: friction)
    union {
        f32 m_050;                      // 0x50: SX2ActorBody sets 0.6
        f32 m_restitution;              // (rigid body construction info: restitution)
    };
    u32 m_054;                          // 0x54: cleared by the constructor
    s32 m_058;                          // 0x58: -1 after construction
    u16 m_processContactCallbackDelay;  // 0x5C (construction info member)
    hkArray<void*> m_collisionListeners;   // 0x60: storage for one in place at 0x6C
    void* m_collisionListenerStorage;      // 0x6C
    hkArray<void*> m_activationListeners;  // 0x70
    hkArray<void*> m_entityListeners;      // 0x7C
    hkArray<class hkConstraint*> m_constraints;   // 0x88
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
    // Library (src/havok/hkdynamics/): the class description; the construction
    // info (struct hkRigidBodyCinfo, SX2PhysicsLib.h) of the body and back.
    const hkClass* getClassType() override;                      // 0x001A60A0
    void getCinfo(struct hkRigidBodyCinfo& info) const;          // 0x001AE9B0
    void updateFromCinfo(const struct hkRigidBodyCinfo& info);   // 0x001AF680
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

// The world: library methods called by Shiny's code (thiscall). The library
// (src/havok/hkdynamics/world/hkWorld.cpp) defines the rest; its declarations
// live in havok/hkdynamics/hkdynamics.h where they need library types. An
// hkSerializable (vftable 0x002B1FB8), 0x260 bytes (SX2Physics allocates it).
// Field names follow the world's construction info members (reflection
// strings) where getCinfo (0x001A6880) copies them; others are descriptive.
struct hkSimulationIsland;
class hkBroadPhase;
class hkCollisionDispatcher;
class hkCollisionFilter;
struct hkProcessCollisionInput;
// (Declared on hkReferencedObject with hkSerializable's slots repeated: the
// world's destructor inlines ~hkSerializable, which other library destructors
// call out of line.)
class hkWorld : public hkReferencedObject {
public:
    virtual int getName(char* buf, int bufSize);   // slot 1 (0x001829E0)
    virtual void vf02(int registered);             // slot 2 (0x00182A10)
    virtual const hkClass* getClassType();         // slot 3 (0x001AF720)
    virtual void addObject(hkSerializable* object);   // slot 4 (0x001AB050)
    class hkAction* addAction_001A8AE0(class hkAction* action);   // returns the action
    void removeAction_001A6A50(class hkAction* action);
    hkWorldObject* addPhantom_001A8BE0(class hkPhantom* phantom);   // returns the phantom
    void addWorldDeletionListener_001A7110(class hkWorldDeletionListener* listener);
    void removeWorldDeletionListener_001A6AE0(class hkWorldDeletionListener* listener);
    hkWorld(const struct hkWorldCinfo& info, u32 sdkVersion);   // 0x001AA8A0 (library; the game calls hkWorld_ctor_001AA8A0)
    ~hkWorld();   // 0x001AB110 (library)
    // Library (src/havok/hkdynamics/world/hkWorld.cpp).
    void removeFromDeactivationList(class hkEntity* entity);       // 0x001A6B70
    void addToDeactivationList(class hkEntity* entity);            // 0x001A7200
    void deactivateIsland(hkSimulationIsland* island);             // 0x001A7240
    void activateIsland_001A72B0(hkSimulationIsland* island);      // 0x001A72B0
    void addToCleanUpList(class hkEntity* entity);                 // 0x001A7330
    class hkRigidBody* getFixedRigidBody();                        // 0x001A6860
    void* getC0();                                                 // 0x001A6870
    void getCinfo(struct hkWorldCinfo& info) const;                // 0x001A6880
    void updateFromCinfo(const struct hkWorldCinfo& info);         // 0x001A69B0
    void removeWorldPostSimulationListener(class hkWorldPostSimulationListener* listener);   // 0x001A6A90
    void castRay(const struct hkWorldRayCastInput& input, struct hkWorldRayCastOutput& output);   // 0x001A6C20
    hkBool* removeConstraint(hkBool* result, class hkConstraint* constraint);   // 0x001A7010
    void addWorldPostSimulationListener(class hkWorldPostSimulationListener* listener);      // 0x001A7090
    void addCollisionListener(class hkCollisionListener* listener);                           // 0x001A70D0
    void enableBackstepping(hkBool cullPenetratingPoints);         // 0x001A7150
    void removePendingConstraints();                               // 0x001A7380
    void processDeactivationList();                                // 0x001A73F0
    void setContactMgrFactories();                                 // 0x001A6DA0
    void addEntityToIsland(class hkEntity* entity);                // 0x001A6EC0
    void addIslandMergeRequest(class hkEntity* a, class hkEntity* b);   // 0x001A7780
    class hkConstraint* addConstraint(class hkConstraint* constraint);   // 0x001A78D0
    void updatePhantomOverlaps(class hkPhantom* phantom, hkBool removedFirst);   // 0x001A8430
    void addEntityToBroadPhase(class hkEntity* entity);            // 0x001A86D0
    void removeEntityFromBroadPhase(class hkEntity* entity);       // 0x001A8890
    void removeEntityFromIsland(class hkEntity* entity);           // 0x001A8A10
    void removePhantom(class hkPhantom* phantom);                  // 0x001A8D10
    hkSimulationIsland* mergeIslands(hkSimulationIsland* a, hkSimulationIsland* b);   // 0x001A9740 (returns a)
    void updateCollisionFilterOnEntity(class hkEntity* entity, hkBool mode);   // 0x001A99E0
    class hkEntity* addEntity(class hkEntity* entity);             // 0x001A9A10
    void reinsertEntity(class hkEntity* entity);                   // 0x001A9A80
    void processIslandMergeRequests();                             // 0x001A9DF0
    void updateCollisionFilterOnWorld();                           // 0x001A9E40
    hkBool* removeEntity(hkBool* result, class hkEntity* entity);  // 0x001A9F30
    hkBool* removeEntityNoCallbacks(hkBool* result, class hkEntity* entity);   // 0x001A9FE0
    void moveEntityFromFixedIsland(class hkEntity* entity, const hkArray<class hkConstraint*>& constraints);   // 0x001A9AC0
    void moveEntityToFixedIsland(class hkEntity* entity);          // 0x001AA070
    void removeFixedEntity(class hkEntity* entity, hkArray<class hkConstraint*>& constraints);   // 0x001AA250
    void splitSimulationIslands();                                 // 0x001A8E30
    void removePendingEntities();                                  // 0x001AA340
    void setCollisionFilter(class hkCollisionFilter* filter, hkBool updateWorld);   // 0x001AAFC0
    void stepDeltaTime(f32 deltaTime);                             // 0x001AB700
    void collide(const struct hkStepInfo& info);                   // 0x001AA3B0
    void simulate(const struct hkStepInfo& info);                  // 0x001AA5F0
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, 0x2A);
    }

    hkArray<hkSimulationIsland*> m_activeSimulationIslands;     // 0x08
    hkArray<hkSimulationIsland*> m_inactiveSimulationIslands;   // 0x14
    hkArray<struct hkEntityPair> m_islandMergeRequests;         // 0x20: entity pairs whose islands must merge
    hkSimulationIsland* m_fixedIsland;                          // 0x2C
    f32 m_highFrequencyDeactivationPeriod;                      // 0x30
    f32 m_lowFrequencyDeactivationPeriod;                       // 0x34
    class hkRigidBody* m_fixedRigidBody;                        // 0x38
    // Listener lists (initialised empty by the constructor, freed by the
    // destructor; the callback utilities 0x001B1E60-0x001B2780 walk them).
    hkArray<void*> m_actionListeners;                           // 0x3C
    hkArray<void*> m_entityListeners;                           // 0x48
    hkArray<void*> m_phantomListeners;                          // 0x54
    hkArray<void*> m_constraintListeners;                       // 0x60
    hkArray<class hkWorldDeletionListener*> m_worldDeletionListeners;           // 0x6C
    hkArray<void*> m_islandActivationListeners;                 // 0x78
    hkArray<class hkWorldPostSimulationListener*> m_worldPostSimulationListeners;   // 0x84
    hkArray<void*> m_worldPostCollideListeners;                 // 0x90
    hkArray<void*> m_islandPostIntegrateListeners;              // 0x9C
    hkArray<void*> m_islandPostCollideListeners;                // 0xA8
    hkArray<class hkCollisionListener*> m_collisionListeners;  // 0xB4
    void* m_C0;                                                 // 0xC0: cleared by the constructor
    hkBroadPhase* m_broadPhase;                                 // 0xC4
    hkCollisionDispatcher* m_collisionDispatcher;               // 0xC8
    hkProcessCollisionInput* m_collisionInput;                  // 0xCC
    hkCollisionFilter* m_collisionFilter;                       // 0xD0
    u8 m_D4[0xE0 - 0xD4];
    hkVector4 m_gravity;        // 0xE0
    hkArray<class hkEntity*> m_entitiesToRemove;                // 0xF0: removals requested while the world is locked
    hkArray<class hkConstraint*> m_constraintsToRemove;         // 0xFC: removals requested while the world is locked
    hkArray<class hkEntity*> m_entitiesToDeactivate;            // 0x108
    hkArray<class hkEntity*> m_entitiesToCleanUp;               // 0x114: their null action / constraint slots are removed
    hkArray<class hkPhantom*> m_phantoms;                       // 0x120
    u8 m_locked;                                                // 0x12C: 1 while the simulation runs
    u8 m_inCollide;                                             // 0x12D: 1 while islands collide (0 during their callbacks)
    s32 m_nextPhantomId;                                        // 0x130: the next id of a phantom or non-fixed entity (counts up)
    s32 m_nextFixedEntityId;                                    // 0x134: the next id of a fixed entity (counts down)
    class hkTypedBroadPhaseDispatcher* m_broadPhaseDispatcher;  // 0x138
    class hkBroadPhaseListener* m_defaultBroadPhaseListener;    // 0x13C (vftable 0x002B1E5C)
    // 0x140: the islands' collision input, a copy of the shared input's first 16
    // bytes (its shape collection filter at +0x144), then the step.
    u32 m_140;
    const void* m_shapeCollectionFilter;                        // 0x144: the filter's hkShapeCollectionFilter part
    u32 m_148;
    u32 m_14C;
    f32 m_stepDeltaTime;                                        // 0x150
    f32 m_stepInvDeltaTime;                                     // 0x154
    u8 m_158[0x160 - 0x158];
    f32 m_160;                                                  // 0x160: 1.0
    f32 m_solverTau;                                            // 0x164
    f32 m_solverDamp;                                           // 0x168
    f32 m_solverTauHalf;                                        // 0x16C: tau / 2
    f32 m_subStepDeltaTime;                                     // 0x170: step / iterations
    f32 m_subStepInvDeltaTime;                                  // 0x174: iterations / step
    f32 m_178;                                                  // 0x178
    s32 m_solverIterations;                                     // 0x17C
    f32 m_invSolverIterations;                                  // 0x180
    u8 m_184[0x198 - 0x184];
    f32 m_198;                                                  // 0x198: copy of 0x170
    f32 m_19C;                                                  // 0x19C: copy of 0x174
    f32 m_1A0;                                                  // 0x1A0: iterations * 0x170
    f32 m_1A4;                                                  // 0x1A4: 0x180 * 0x174
    f32 m_1A8;                                                  // 0x1A8: copy of 0x178
    f32 m_invSolverIterations2;                                 // 0x1AC
    u8 m_1B0[0x210 - 0x1B0];
    hkVector4 m_broadPhaseMin;  // 0x210: the broad phase's extent (SX2BroadPhaseBorder)
    hkVector4 m_broadPhaseMax;  // 0x220
    s32 m_broadPhaseNumMarkers;                                 // 0x230
    s32 m_broadPhaseQuerySize;                                  // 0x234
    s32 m_broadPhaseHalfQuerySize;                              // 0x238: query size / 2
    u8 m_enableSimulationIslands;                               // 0x23C
    u8 m_enableDeactivation;                                    // 0x23D
    u8 m_enableBackstepping;                                    // 0x23E
    u8 m_cullPenetratingPoints;                                 // 0x23F
    u8 m_backstepListenerAdded;                                 // 0x240
    f32 m_backstepAllowPenetrationDepth;                        // 0x244
    f32 m_backstepIncrementalPenetration;                       // 0x248: stored times the allowed depth
    f32 m_minimumDivisibleDeltaTime;                            // 0x24C
    class hkReferencedObject* m_250;                            // 0x250: an 8-byte object (vftable 0x002B1E9C)
    class hkBacksteppingCollisionListener* m_backstepListener;  // 0x254
    u8 m_258[0x260 - 0x258];
};
PON_OFFSET(hkWorld, m_activeSimulationIslands, 0x08);
PON_OFFSET(hkWorld, m_fixedRigidBody, 0x38);
PON_OFFSET(hkWorld, m_worldDeletionListeners, 0x6C);
PON_OFFSET(hkWorld, m_collisionListeners, 0xB4);
PON_OFFSET(hkWorld, m_collisionFilter, 0xD0);
PON_OFFSET(hkWorld, m_constraintsToRemove, 0xFC);
PON_OFFSET(hkWorld, m_phantoms, 0x120);
PON_OFFSET(hkWorld, m_nextPhantomId, 0x130);
PON_OFFSET(hkWorld, m_solverTau, 0x164);
PON_OFFSET(hkWorld, m_solverIterations, 0x17C);
PON_OFFSET(hkWorld, m_invSolverIterations2, 0x1AC);
PON_OFFSET(hkWorld, m_broadPhaseNumMarkers, 0x230);
PON_OFFSET(hkWorld, m_enableSimulationIslands, 0x23C);
PON_OFFSET(hkWorld, m_backstepAllowPenetrationDepth, 0x244);
PON_OFFSET(hkWorld, m_backstepListener, 0x254);
PON_SIZE(hkWorld, 0x260);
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
// Inline (the library's destructors store its vftable 0x002B1FCC themselves,
// e.g. ~hkConstraint 0x001AD3B0; config/symbols.d/hkConstraint.tsv binds it).
// The empty statement keeps clang's vftable store.
inline hkEntityListener::~hkEntityListener() {
    ;
}

// hkAction: hkSerializable, with hkEntityListener at +8. Slot 5 is
// applyAction(stepInfo).
class hkAction : public hkSerializable, public hkEntityListener {
public:
    // Memory class 0x24 (hkUnaryAction's deleting destructor 0x001ABB40; the
    // game's actions declare the same allocator themselves).
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_ACTION)
    virtual void applyAction(const void* stepInfo);   // slot 5
    virtual void getEntities(hkArray<hkEntity*>& entities);   // slot 6 (hkUnaryAction: 0x001ABB70)

    hkWorld* m_world;     // 0x0C
    u32 m_10;             // 0x10: the simulation island (hkSimulationIsland*)
    u32 m_userData;       // 0x14: SX2AntiGravityAction stores its property key there
};

// Library: src/havok/hkdynamics/action/hkUnaryAction.cpp (vftables 0x002B1FEC,
// at +8 0x002B1FDC).
class hkUnaryAction : public hkAction {
public:
    hkUnaryAction(hkEntity* entity);   // 0x001ABAD0
    ~hkUnaryAction();                  // 0x001ABA50
    void listener_vf02(hkEntity* entity) override;   // 0x001ABA30 (library; SX2LevitateLaunchAction calls it)
    const hkClass* getClassType() override;                   // 0x001ABBB0 (hkClass 0x0037B48C)
    void getEntities(hkArray<hkEntity*>& entities) override;  // 0x001ABB70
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
// The library's "added" event (hkPhantom::fireCollidableAdded 0x001ABBC0) adds
// the flag it was called with and the verdict the listeners may change
// (nonzero: the collidable is not added; it starts as flag != 0). The
// "removed" event has the first three fields only (library header
// havok/hkdynamics/phantom/hkPhantom.h).
struct hkCollidableAddedEvent {
    class hkPhantom* m_phantom;
    hkCollidable* m_collidable;
    hkBool m_alreadyOverlapping;    // 0x08 (library; name hypothesis)
    s32 m_reject;                   // 0x0C (library; name hypothesis)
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
// Library: src/havok/hkdynamics/phantom/ (vftable 0x002B2030: slots 5-8
// _purecall, 9 the folded empty function 0x00023ECD). The library's hkPhantom
// ends at 0x54; this view keeps its subclasses' first fields in m_54
// (hkAabbPhantom's AABB at 0x60; hkShapePhantom's shape type at 0x54 and
// motion at 0x60), which the library reaches through
// havok/hkdynamics/phantom/hkPhantom.h.
class hkPhantomListener;
class hkPhantom : public hkWorldObject {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_PHANTOM)
    // Library constructors (inline): the shape phantom's calls hkWorldObject's
    // out-of-line copy, the AABB phantom's inlines it.
    hkPhantom(const hkShape* shape, s32 type) : hkWorldObject(shape, type) {
        initLists();
    }
    hkPhantom(const hkShape* shape, s32 type, hkInlined inl) : hkWorldObject(shape, type, inl) {
        initLists();
    }
    void initLists() {
        m_overlapListeners.m_data = NULL;
        m_overlapListeners.m_size = 0;
        m_overlapListeners.m_capacityAndFlags = (s32)0x80000000;
        m_phantomListeners.m_data = NULL;
        m_phantomListeners.m_size = 0;
        m_phantomListeners.m_capacityAndFlags = (s32)0x80000000;
        m_collidable.m_owner = this;   // stored again after hkWorldObject's constructor
    }
    ~hkPhantom();                          // 0x001AC1E0 (library)
    virtual s32 getType();                 // slot 5: 0 AABB, 1 simple shape, 2 caching shape phantom
    virtual void calcAabb(hkAabb& aabb);   // slot 6 (the world queries the broad phase with it)
    // Slot 7: a1 is a byte flag (the collidable may already be in the list).
    virtual void addOverlappingCollidable(hkCollidable* collidable, int a2);   // slot 7 (two words popped)
    virtual void removeOverlappingCollidable(hkCollidable* collidable);        // slot 8
    virtual void vf09();   // slot 9: the overlaps' shape collection filters are to be updated (hypothesis)

    // Library.
    void addPhantomOverlapListener_001AC1A0(hkPhantomOverlapListener* listener);
    s32 fireCollidableAdded(hkCollidable* collidable, hkBool alreadyOverlapping);   // 0x001ABBC0
    void fireCollidableRemoved(hkCollidable* collidable, hkBool found);             // 0x001ABC20
    void updateBroadPhase(const hkAabb& aabb);                                      // 0x001AC2A0

    hkArray<hkPhantomOverlapListener*> m_overlapListeners;   // 0x3C
    hkArray<hkPhantomListener*> m_phantomListeners;          // 0x48: told when the phantom is destroyed
    u8 m_54[0x80 - 0x54];
};
PON_REF(0x001AC1A0, &hkPhantom::addPhantomOverlapListener_001AC1A0);
PON_OFFSET(hkPhantom, m_overlapListeners, 0x3C);

// Library: src/havok/hkdynamics/phantom/hkAabbPhantom.cpp (vftable 0x002B2058;
// slot 5 is the folded `return 0` 0x001B60E0). The AABB is at 0x60 (m_54).
class hkAabbPhantom : public hkPhantom {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_PHANTOM)
    hkAabbPhantom(const hkAabbPhantomCinfo* info);   // 0x001ABF00
    ~hkAabbPhantom();                                // 0x001ABF90
    const hkClass* getClassType() override;                                     // 0x001AC060 (hkClass 0x0037B4B4)
    void calcAabb(hkAabb& aabb) override;                                       // 0x001ABDB0
    void addOverlappingCollidable(hkCollidable* collidable, int a2) override;   // 0x001ABDD0
    void removeOverlappingCollidable(hkCollidable* collidable) override;        // 0x001ABD40
    void getCinfo(hkAabbPhantomCinfo& info) const;                              // 0x001ABC60
    void updateFromCinfo(const hkAabbPhantomCinfo& info);                       // 0x001ABC90
    void setAabb(const hkAabb& aabb);                                           // 0x001ABD20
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
