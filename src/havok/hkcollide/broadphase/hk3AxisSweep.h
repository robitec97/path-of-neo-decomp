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

class hk3AxisSweep : public hkReferencedObject {
public:
    HK_DECLARE_ALLOCATOR(0x1C)
    hk3AxisSweep(const hkVector4& worldMin, const hkVector4& worldMax, int ld2NumMarkers);   // 0x00208FA0
    ~hk3AxisSweep();   // 0x0020C280; the deleting destructor 0x0020CBF0 is slot 0
    // The world's broad phase factory: ld2NumMarkers = floor(log2(max(numMarkers, 1))).
    static hk3AxisSweep* create(const hkVector4& worldMin, const hkVector4& worldMax, int numMarkers);   // 0x0020C200

    // Slots 1-15 of the vftable 0x002BA080 (0x00209740, 0x0020C360, 0x00209C40,
    // 0x0020C820, 0x00207640, 0x0020AD90, 0x00208310, 0x00208380, 0x002083A0,
    // 0x00208930, 0x00207410, 0x0020AFD0, 0x002072F0, 0x0020A600, 0x0020B8F0):
    // not reconstructed yet; declared in their places.
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();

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
};
PON_OFFSET(hk3AxisSweep, m_offsetLow, 0x10);
PON_OFFSET(hk3AxisSweep, m_nodes, 0x40);
PON_OFFSET(hk3AxisSweep, m_numMarkers, 0x70);
PON_SIZE(hk3AxisSweep, 0x80);
