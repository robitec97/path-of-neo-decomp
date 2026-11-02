// hkPhantom.h - Havok dynamics library: phantoms (0x001ABBC0-0x001AD35F;
// hkAabbPhantom.cpp, hkSimpleShapePhantom.cpp with hkShapePhantom's code,
// hkCachingShapePhantom.cpp).
//
// hkPhantom and hkAabbPhantom are declared in Matrix/Shared/havok/HavokLib.h
// (the game's view, extended there). The shape phantoms are declared here for
// the library: the game declares its own views of hkShapePhantom /
// hkCachingShapePhantom / hkShapePhantomCinfo (SX2CharacterController.h) and
// hkSimpleShapePhantom (SX2SimpleSpaceWarp.cpp), which cannot be included
// together with hkcollide.h (its own hkCdPoint / hkCdPointCollector). Both
// views have the same layout and vftable slots; keep them consistent.
//
// Names: classes from Havok's reflection strings ("hkAabbPhantom",
// "hkSimpleShapePhantom", "hkCachingShapePhantom" at 0x002B20B8 / 0x002B215C /
// 0x002B21D0) and RTTI (SX2CharacterPhantom: hkCachingShapePhantom,
// hkShapePhantom, hkPhantom); methods and fields are descriptive (hypotheses)
// unless a comment gives the evidence.
#pragma once
#include "havok/hkdynamics/hkdynamics.h"
#include "havok/hkcollide/hkCollisionDispatcher.h"

// Slot 5 of a phantom: its type (the AABB phantom's slot is the folded
// `return 0` 0x001B60E0).
enum hkPhantomType {
    HK_PHANTOM_AABB = 0,
    HK_PHANTOM_SIMPLE_SHAPE = 1,
    HK_PHANTOM_CACHING_SHAPE = 2,
};

// ---- listeners -----------------------------------------------------------------------------
// The listeners at hkPhantom +0x48: slot 0 is called with the phantom by
// ~hkPhantom (last listener first). Name hypothesis.
class hkPhantomListener {
public:
    virtual void phantomDeletedCallback(hkPhantom* phantom);   // slot 0
};
// The event of the overlap listeners' slot 1 (hkPhantom::fireCollidableRemoved).
struct hkCollidableRemovedEvent {
    hkPhantom* m_phantom;
    hkCollidable* m_collidable;
    hkBool m_wasAdded;   // 0x08: the collidable was in the phantom's list
};

// hkPhantom::fireCollidableRemoved's body (inline: the shape phantoms'
// removeOverlappingCollidable inline it when the collidable is not in their
// list and call the copy 0x001ABC20 when it is). The event passes as the
// game's listener declaration's type (the first two fields are common).
static inline void hkFireCollidableRemoved(hkPhantom* phantom, hkCollidable* collidable, hkBool wasAdded) {
    hkCollidableRemovedEvent event;
    event.m_phantom = phantom;
    event.m_collidable = collidable;
    event.m_wasAdded = wasAdded;
    for (int i = phantom->m_overlapListeners.m_size - 1; i >= 0; i--) {
        hkPhantomOverlapListener* listener = phantom->m_overlapListeners.m_data[i];
        if (listener != NULL)
            listener->collidableRemovedCallback((const hkCollidableAddedEvent&)event);
    }
}
// Drops the NULL entries of the overlap listener list (0x001AC160; /GL
// convention: the list in EAX).
void hkPhantom_removeNullOverlapListeners_001AC160(hkArray<hkPhantomOverlapListener*>* listeners);

// ---- the AABB phantom's own field --------------------------------------------------------------
// The AABB at 0x60 (inside hkPhantom::m_54 in the game's view).
static inline hkAabb& hkPhantomAabb(hkAabbPhantom* phantom) {
    return *(hkAabb*)((u8*)phantom + 0x60);
}
static inline const hkAabb& hkPhantomAabb(const hkAabbPhantom* phantom) {
    return *(const hkAabb*)((const u8*)phantom + 0x60);
}

// ---- construction infos --------------------------------------------------------------------
// hkPhantomCinfo's constructor (0x001B32A0, outside this block): the world
// object info's (0x001AFAC0), nothing else. Returns the info.
hkAabbPhantomCinfo* __thiscall hkPhantomCinfo_construct_001B32A0(void* info);
PON_REF(0x001B32A0, &hkPhantomCinfo_construct_001B32A0);

// A shape phantom's construction info (0x60 bytes): the world object info,
// then the transform. Declared flat: its constructor (0x001B32C0, outside this
// block: hkPhantomCinfo's, identity rotation, zero translation) is called by
// name, because the game binds `hkShapePhantomCinfo::hkShapePhantomCinfo` to
// the caching phantom info's constructor 0x001AD310 (its local is one).
struct hkShapePhantomCinfo {
    u32 m_collisionFilterInfo;          // 0x00
    hkShape* m_shape;                   // 0x04
    s8 m_broadPhaseType;                // 0x08
    u8 m_09[3];
    hkArray<hkProperty> m_properties;   // 0x0C
    u8 m_18[0x20 - 0x18];
    hkTransform m_transform;            // 0x20
};
PON_OFFSET(hkShapePhantomCinfo, m_transform, 0x20);
PON_SIZE(hkShapePhantomCinfo, 0x60);
hkShapePhantomCinfo* __thiscall hkShapePhantomCinfo_construct_001B32C0(void* info);
PON_REF(0x001B32C0, &hkShapePhantomCinfo_construct_001B32C0);
// The caching shape phantom's info adds nothing; its constructor's
// out-of-line copy is 0x001AD310 (hkCachingShapePhantom.cpp).
struct hkCachingShapePhantomCinfo : public hkShapePhantomCinfo {
    hkCachingShapePhantomCinfo();   // 0x001AD310
};

// ---- linear casts ---------------------------------------------------------------------------
// What slot 10 is asked: move to m_to (from the new position given
// separately), report hits deeper than m_maxExtraPenetration; the start point
// tolerance widens the AABB and is the cast's tolerance.
struct __attribute__((aligned(16))) hkLinearCastInput {
    hkVector4 m_to;                  // 0x00
    f32 m_maxExtraPenetration;       // 0x10
    f32 m_startPointTolerance;       // 0x14
};
// The collision input of a linear cast (a local of slot 10): the world's
// collision input (dispatcher, tolerance, configuration), the path, the
// maximum extra penetration (FLT_EPSILON by default) and the path's length.
struct __attribute__((aligned(16))) hkLinearCastCollisionInput {
    hkCollisionDispatcher* m_dispatcher;   // 0x00
    u32 m_04;
    f32 m_tolerance;                       // 0x08
    const void* m_config;                  // 0x0C
    hkVector4 m_path;                      // 0x10
    f32 m_maxExtraPenetration;             // 0x20
    f32 m_cachedPathLength;                // 0x24
    // Inline; out-of-line copy 0x001AC3F0 (hkSimpleShapePhantom.cpp).
    void setPathAndTolerance(const hkVector4& path, f32 tolerance);
};
PON_OFFSET(hkLinearCastCollisionInput, m_cachedPathLength, 0x24);

// The dispatcher a collision input carries (+0).
static inline hkCollisionDispatcher* hkInputDispatcher(const hkCollisionInput* input) {
    return *(hkCollisionDispatcher* const*)input;
}
// A collidable as the collision body it starts with.
static inline const hkCdBody& hkBody(const hkCollidable& c) {
    return *(const hkCdBody*)&c;
}

// ---- shape phantoms -----------------------------------------------------------------------------
// hkShapePhantom (vftable 0x002B2110: slots 5, 7, 8, 10-13 _purecall; slot 3
// 0x001B32B0 outside this block): a world object for a shape, its transform
// at 0x80 behind a motion header (0x60: two vectors (0, 0, 0, 1e30); the
// collidable's motion points at it, so the transform is motion + 0x20), the
// shape's type cached at 0x54 for the dispatcher's tables.
class hkShapePhantom : public hkPhantom {
public:
    hkShapePhantom(const hkShapePhantomCinfo* info);   // 0x001ACB20
    // Inline and empty (no vftable store); out-of-line copy 0x001AC3D0.
    ~hkShapePhantom();
    void calcAabb(hkAabb& aabb) override;              // 0x001ACA80
    // Slot 10: moves the phantom to `position` and casts it along
    // input.m_to - position against the overlapping collidables.
    virtual void setPositionAndLinearCast(const hkVector4& position, const hkLinearCastInput& input,
                                          hkCdPointCollector& castCollector, hkCdPointCollector* startCollector);
    virtual void getClosestPoints(hkCdPointCollector& collector);    // slot 11
    virtual void getPenetrations(hkCdBodyPairCollector& collector);  // slot 12
    virtual void setShape(hkShape* shape);                           // slot 13

    void getCinfo(hkShapePhantomCinfo& info) const;          // 0x001AC980
    void updateFromCinfo(const hkShapePhantomCinfo& info);   // 0x001ACAB0
    void setTransform(const hkTransform& transform);         // 0x001AC9C0
    void setPosition(const hkVector4& position);             // 0x001ACA30

    // The fields in hkPhantom's m_54 (see HavokLib.h).
    s32& shapeType() { return *(s32*)&m_54[0x54 - 0x54]; }                      // 0x54
    hkVector4* motionHeader() { return (hkVector4*)&m_54[0x60 - 0x54]; }       // 0x60

    hkTransform m_transform;   // 0x80
};
PON_OFFSET(hkShapePhantom, m_transform, 0x80);
PON_SIZE(hkShapePhantom, 0xC0);
inline hkShapePhantom::~hkShapePhantom() {}
// The out-of-line copy of the inline destructor (a jump to ~hkPhantom).
void __thiscall hkShapePhantom_destruct_001AC3D0(hkShapePhantom* phantom);

// The simple shape phantom (vftable 0x002B20D0; memory class 0x2C, 0xD0 bytes):
// keeps the overlapping collidables; queries run the dispatcher's functions
// for the shape type pair.
class hkSimpleShapePhantom : public hkShapePhantom {
public:
    hkSimpleShapePhantom(const hkShapePhantomCinfo* info);   // 0x001AC810
    ~hkSimpleShapePhantom();                                 // 0x001AC850
    const hkClass* getClassType() override;                  // 0x001ACBF0 (hkClass 0x0037B4DC)
    s32 getType() override;                                  // 0x001AC3E0 (folded `return 1`)
    void addOverlappingCollidable(hkCollidable* collidable, int a2) override;   // 0x001AC770
    void removeOverlappingCollidable(hkCollidable* collidable) override;        // 0x001AC6E0
    void setPositionAndLinearCast(const hkVector4& position, const hkLinearCastInput& input,
                                  hkCdPointCollector& castCollector,
                                  hkCdPointCollector* startCollector) override;   // 0x001AC4D0
    void getClosestPoints(hkCdPointCollector& collector) override;              // 0x001AC600
    void getPenetrations(hkCdBodyPairCollector& collector) override;            // 0x001AC670
    void setShape(hkShape* shape) override;                                     // 0x001AC460

    hkArray<hkCollidable*> m_overlappingCollidables;   // 0xC0
};
PON_OFFSET(hkSimpleShapePhantom, m_overlappingCollidables, 0xC0);
PON_SIZE(hkSimpleShapePhantom, 0xD0);

// The caching shape phantom (vftable 0x002B2180; memory class 0x2C, 0xD0
// bytes): one collision agent per overlapping collidable, created from the
// dispatcher's table for the shape type pair (no contact manager); queries
// go through the agents.
struct hkCachingShapePhantomEntry {
    hkCollisionAgent* m_agent;      // 0x00
    hkCollidable* m_collidable;     // 0x04
};
class hkCachingShapePhantom : public hkShapePhantom {
public:
    hkCachingShapePhantom(const hkShapePhantomCinfo* info);   // 0x001AD160
    ~hkCachingShapePhantom();                                 // 0x001AD1A0
    const hkClass* getClassType() override;                   // 0x001AD2A0 (hkClass 0x0037B504)
    s32 getType() override;                                   // 0x001ACCA0 (folded `return 2`)
    void addOverlappingCollidable(hkCollidable* collidable, int a2) override;   // 0x001AD070
    void removeOverlappingCollidable(hkCollidable* collidable) override;        // 0x001ACF70
    void vf09() override;                                                       // 0x001AD020
    void setPositionAndLinearCast(const hkVector4& position, const hkLinearCastInput& input,
                                  hkCdPointCollector& castCollector,
                                  hkCdPointCollector* startCollector) override;   // 0x001ACDC0
    void getClosestPoints(hkCdPointCollector& collector) override;              // 0x001ACED0
    void getPenetrations(hkCdBodyPairCollector& collector) override;            // 0x001ACF20
    void setShape(hkShape* shape) override;                                     // 0x001ACCB0

    hkArray<hkCachingShapePhantomEntry> m_collisionDetails;   // 0xC0
};
PON_OFFSET(hkCachingShapePhantom, m_collisionDetails, 0xC0);
PON_SIZE(hkCachingShapePhantom, 0xD0);

// ---- reflection ---------------------------------------------------------------------------------
// The class descriptions (built by the library's initializers).
extern hkClass g_hkAabbPhantomClass_0037B4B4;
PON_REF(0x0037B4B4, &g_hkAabbPhantomClass_0037B4B4);
extern hkClass g_hkSimpleShapePhantomClass_0037B4DC;
PON_REF(0x0037B4DC, &g_hkSimpleShapePhantomClass_0037B4DC);
extern hkClass g_hkCachingShapePhantomClass_0037B504;
PON_REF(0x0037B504, &g_hkCachingShapePhantomClass_0037B504);

// The hkClass cinfo function tables (0x002B20A0 AABB, 0x002B2148 simple,
// 0x002B21B8 caching): createFunc, initCinfoFunc, destroyCinfoFunc (hkWorld.cpp's
// 0x001A61E0), getCinfoFunc, updateFromCinfoFunc.
void* hkAabbPhantom_createFunc(const void* info);                         // 0x001AC070
void hkAabbPhantom_initCinfoFunc(void* info);                             // 0x001AC0F0
void hkAabbPhantom_getCinfoFunc(const void* object, void* info);          // 0x001AC040
void hkAabbPhantom_updateFromCinfoFunc(void* object, const void* info);   // 0x001AC050
void* hkSimpleShapePhantom_createFunc(const void* info);                  // 0x001ACC00
void hkSimpleShapePhantom_initCinfoFunc(void* info);                      // 0x001ACC60
void hkShapePhantom_getCinfoFunc(const void* object, void* info);         // 0x001AD280 (both shape phantoms)
void hkShapePhantom_updateFromCinfoFunc(void* object, const void* info);  // 0x001AD290 (both shape phantoms)
void* hkCachingShapePhantom_createFunc(const void* info);                 // 0x001AD2B0
void hkCachingShapePhantom_initCinfoFunc(void* info);                     // 0x001AD320
