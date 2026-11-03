// hk3AxisSweep.h - Havok library: the world's broad phase, a sweep and prune
// over three axes of 16-bit quantised end points (0x00206F90-0x0020CC1F,
// src/havok/hkcollide/broadphase/hk3AxisSweep.cpp).
//
// Library code reconstructed from the binary (no RTTI, no strings). The world
// (0x001AA8A0) creates it with hk3AxisSweep::create (0x0020C200) from its
// broad phase extents and marker count; it is an hkReferencedObject of 0x80
// bytes (memory class 0x1C) with the 16-slot vftable 0x002BA080. Quantisation
// constants 65536 / 65532 / 65531 at 0x002BA030-0x002BA07C. The class name is
// Havok's for this broad phase (hypothesis); member names describe their use.
#pragma once
#include "havok/hkbase/hkbase.h"
#include "havok/hkmath/hkmath.h"

// An object's node: the indices of its six end points in the three axes'
// arrays and its broad phase handle (a marker's node holds the marker's byte
// offset in the marker array, ORed with 1).
struct hkBpNode {
    u16 min_y;      // 0x00
    u16 min_z;      // 0x02
    u16 max_y;      // 0x04
    u16 max_z;      // 0x06
    u16 min_x;      // 0x08
    u16 max_x;      // 0x0A
    u32 m_handle;   // 0x0C
};
PON_SIZE(hkBpNode, 0x10);

// An end point on one axis: its quantised value (bit 0 set for a maximum) and
// its node.
struct hkBpEndPoint {
    u16 m_value;       // 0x00
    u16 m_nodeIndex;   // 0x02
};
PON_SIZE(hkBpEndPoint, 4);

// A marker: a fixed node at a position on the x axis that keeps the objects
// overlapping it (node indices).
struct hkBpMarker {
    hkBpMarker() {
        m_overlappingObjects.m_data = 0;
        m_overlappingObjects.m_size = 0;
        m_overlappingObjects.m_capacityAndFlags = (s32)0x80000000;
    }
    u16 m_nodeIndex;                // 0x00
    u16 m_value;                    // 0x02
    hkArray<u16> m_overlappingObjects;   // 0x04
};
PON_SIZE(hkBpMarker, 0x10);

// A broad phase handle (hkCollidable + 0x10): the sweep keeps the object's
// node index in its first word (the world's pair code reads +4 / +8).
struct hkBpHandle {
    u32 m_nodeIndex;   // 0x00
};

struct hkBroadPhaseHandlePair;

// The rays of slot 12 (hkWorldRayCaster::castRay builds one, 0x20 bytes):
// one start, numCasts destinations at toBase + i x toStriding (16-byte
// aligned), and optionally three end point arrays to use instead of the
// sweep's axes.
struct hkBpCastRayInput {
    hkVector4 m_from;                                  // 0x00
    s32 m_numCasts;                                    // 0x10
    const u8* m_toBase;                                // 0x14
    s32 m_toStriding;                                  // 0x18
    const hkArray<hkBpEndPoint>* m_aabbCacheInfo;      // 0x1C: NULL = the sweep's axes
};
PON_SIZE(hkBpCastRayInput, 0x20);
// An AABB cache (slot 14 fills it, slot 13 gives its size, the casts use it
// instead of the axes): three end point arrays with their storage after
// them (the caller's buffer).
struct hkBpAabbCache {
    hkArray<hkBpEndPoint> m_axis[3];   // 0x00
    hkBpEndPoint m_storage[1];         // 0x24
};
// The AABB cast of slot 15: a box of half extents moved from `from` to `to`,
// optionally over an AABB cache instead of the axes.
struct hkBpCastAabbInput {
    hkVector4 m_from;                                  // 0x00
    hkVector4 m_to;                                    // 0x10
    hkVector4 m_halfExtents;                           // 0x20
    const hkArray<hkBpEndPoint>* m_aabbCacheInfo;      // 0x30: NULL = the sweep's axes
};
// What the casts report to (hkBroadPhaseCastCollector, hkdynamics.h): slot 1
// gets a handle and the cast index and returns the fraction left in ST0
// (unrounded).
class hkBpCastCollector {
public:
    virtual void vf00();
#ifdef PON_PORT
    // The port: x87 is double there, and an indirect call must use the
    // definition's exact type (hkWorldRayCaster 0x00206D10 returns f32): a
    // double read of an f32 result gives a fraction near 0, every cast "hits".
    virtual f32 addBroadPhaseHandle(const void* handle, int castIndex);
#else
    virtual x87 addBroadPhaseHandle(const void* handle, int castIndex);
#endif
};

class hk3AxisSweep : public hkReferencedObject {
public:
    HK_DECLARE_ALLOCATOR(0x1C)
    hk3AxisSweep(const hkVector4& worldMin, const hkVector4& worldMax, int ld2NumMarkers);   // 0x00208FA0
    ~hk3AxisSweep();   // 0x0020C280; the deleting destructor 0x0020CBF0 is slot 0
    // The world's broad phase factory: ld2NumMarkers = floor(log2(max(numMarkers, 1))).
    static hk3AxisSweep* create(const hkVector4& worldMin, const hkVector4& worldMax, int numMarkers);   // 0x0020C200

    // Slots 1-15 of the vftable 0x002BA080. Names follow Havok's broad phase
    // interface where the code shows the same behaviour (hypotheses).
    virtual void addObject(hkBpHandle* object, const hkAabb& aabb,
                           hkArray<hkBroadPhaseHandlePair>& newPairs);                    // 1: 0x00209740
    virtual void addObjectBatch(const hkArray<hkBpHandle*>& objects, const hkArray<hkAabb>& aabbs,
                                hkArray<hkBroadPhaseHandlePair>& newPairs);               // 2: 0x0020C360
    virtual void removeObject(hkBpHandle* object, hkArray<hkBroadPhaseHandlePair>& delPairs);   // 3: 0x00209C40
    virtual void removeObjectBatch(const hkArray<hkBpHandle*>& objects,
                                   hkArray<hkBroadPhaseHandlePair>& delPairs);            // 4: 0x0020C820
    virtual void updateAabbs(hkBpHandle** objects, const hkAabb* aabbs, int numObjects,
                             hkArray<hkBroadPhaseHandlePair>& newPairs,
                             hkArray<hkBroadPhaseHandlePair>& delPairs);                  // 5: 0x00207640
    virtual void defragment();                                                            // 6: 0x0020AD90
    virtual void getAllAabbs(hkArray<hkAabb>& aabbs) const;                               // 7: 0x00208310
    virtual void getAabb(const hkBpHandle* object, hkAabb& aabb) const;                   // 8: 0x00208380
    virtual void querySingleAabb(const hkAabb& aabb, hkArray<hkBroadPhaseHandlePair>& pairs) const;   // 9: 0x002083A0
    // The handles of objects whose end points were clamped to the world's
    // border come out in objectsEnteringBorder.
    virtual void shiftAllObjects(const hkVector4& shift, hkVector4& effectiveShift,
                                 hkArray<hkBpHandle*>& objectsEnteringBorder);            // 10: 0x00208930
    virtual void shiftBroadPhase(const hkVector4& shift, hkVector4& effectiveShift,
                                 hkArray<hkBpHandle*>& objectsEnteringBorder);            // 11: 0x00207410
    virtual void castRay(const hkBpCastRayInput& input, hkBpCastCollector* collectors,
                         int collectorStriding) const;                                    // 12: 0x0020AFD0
    virtual int getAabbCacheSize() const;                                                 // 13: 0x002072F0
    virtual void calcAabbCache(const hkAabb& aabb, hkBpAabbCache* cache) const;           // 14: 0x0020A600
    virtual void castAabb(const hkBpCastAabbInput& input, hkBpCastCollector& collector) const;   // 15: 0x0020B8F0

    // Helpers (thiscall; `this` unused by the first two).
    void updateNodesAfterInsert(hkBpNode* nodes, int numNodes, const hkBpNode* node);    // 0x00206FB0
    void updateNodesAfterRemove(hkBpNode* nodes, int numNodes, const hkBpNode* node);    // 0x002070B0
    void getAabbFromNode(const hkBpNode* node, hkAabb& aabb) const;                       // 0x00207310
    // The pairs (or marker list entries) of a batch of objects being added
    // (add != 0) or removed: `minima` holds (min_x index, node index) per object.
    void reportBatchOverlaps(hkBpEndPoint* minima, int numObjects, hkArray<hkBroadPhaseHandlePair>* pairs,
                             u8 add);                                                     // 0x0020A200

    hkVector4 m_offsetLow;    // 0x10: -worldMin
    hkVector4 m_offsetHigh;   // 0x20: -worldMin + span / 65532 (0x37800200 x span)
    hkVector4 m_scale;        // 0x30: 65532 / span (w 0)
    hkArray<hkBpNode> m_nodes;   // 0x40: node 0 holds the sentinels
    // hkArray<hkBpEndPoint> m_axis[3], built and destroyed by the CRT's
    // eh vector iterators (MSVC's code for the member array).
    u8 m_axisStorage[3 * 0xC];   // 0x4C
    s32 m_numMarkers;            // 0x70: 2^ld2NumMarkers - 1
    s32 m_ld2NumMarkers;         // 0x74
    hkBpMarker* m_markers;       // 0x78: from hkMemory::allocate (class 0x1C), or NULL
    f32 m_intersectEpsilon;      // 0x7C

    hkArray<hkBpEndPoint>* axes() { return (hkArray<hkBpEndPoint>*)m_axisStorage; }
    const hkArray<hkBpEndPoint>* axes() const { return (const hkArray<hkBpEndPoint>*)m_axisStorage; }
};
PON_OFFSET(hk3AxisSweep, m_offsetLow, 0x10);
PON_OFFSET(hk3AxisSweep, m_nodes, 0x40);
PON_OFFSET(hk3AxisSweep, m_numMarkers, 0x70);
PON_SIZE(hk3AxisSweep, 0x80);
