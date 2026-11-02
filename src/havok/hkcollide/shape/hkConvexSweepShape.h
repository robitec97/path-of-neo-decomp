// hkConvexSweepShape.h - Havok's convex sweep shape (0x001BE810-0x001BED85,
// vftable 0x002B35B8, no RTTI; type 23 HK_SHAPE_UTILITY_CONVEX_SWEEP; 0x40
// bytes) and the construction info its agent and the game use. The shape
// stretches a convex child along the motion of its rigid body during a step
// (the sweep vector +0x10, set by the agent hkConvexSweepAgent.cpp when the
// body is faster than maxLinearVelocity).
//
// Names: the class "hkConvexSweepShape" and the members "childShape",
// "maxLinearVelocity", "linearVelocityClipDiff" are Havok's reflection
// strings (0x002B3648-0x002B3674); the other names are descriptive
// (hypotheses). The game calls the info and the shape hkGrenadeShapeCinfo /
// hkGrenadeShape (SX2Physics.cpp).
#pragma once
#include "havok/hkcollide/hkShapes.h"

// The info (0x14 bytes; constructor 0x001BEC70): the convex info, the child,
// the speed above which the shape sweeps (20 by default) and the margin below
// it that the agent keeps (5).
struct hkConvexSweepShapeCinfo : public hkConvexShapeCinfo {
    hkConvexSweepShapeCinfo();               // 0x001BEC70
    const hkConvexShape* m_childShape;       // 0x08 ("childShape")
    f32 m_maxLinearVelocity;                 // 0x0C ("maxLinearVelocity")
    f32 m_linearVelocityClipDiff;            // 0x10 ("linearVelocityClipDiff")
};
PON_SIZE(hkConvexSweepShapeCinfo, 0x14);

class __attribute__((aligned(16))) hkConvexSweepShape : public hkConvexShape {
public:
    hkConvexSweepShape(const hkConvexSweepShapeCinfo& cinfo);   // 0x001BEBF0
    ~hkConvexSweepShape();                                       // 0x001BE810 (deleting: 0x001BEBA0)
    const hkClass* getClassType() override;                                                      // 0x001BED80 (3)
    s32 getType() override;                                                                      // 0x001BE9C0 (5)
    void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) override;          // 0x001BE9D0 (6)
    hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                    hkShapeRayCastOutput& output) const override;                                // 0x001BEA50 (8)
    void getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const;                            // 0x001BEAB0 (10)
    hkVector4* getCollisionSpheres(hkVector4* spheres) const;                                    // 0x001BEAC0 (11)
    void getSupportingVertex(const hkVector4& direction, hkVector4& vertex) const;               // 0x001BE8F0 (12)
    void convertVertexIdsToVertices(const u16* ids, int numIds, hkVector4* vertices) const;      // 0x001BE960 (13)
    void getFirstVertex(hkVector4& vertex) const;                                                // 0x001BE8E0 (14)
    void castRayWithCollectorOnChild(const hkShapeRayCastInput& input, const hkCdBody& body,
                                     hkRayHitCollector& collector) const;                        // 0x001BEA70 (16)
    void getCinfo(hkConvexSweepShapeCinfo& cinfo) const;                                         // 0x001BE870
    void setFromCinfo(const hkConvexSweepShapeCinfo& cinfo);                                     // 0x001BE8A0

    hkVector4 m_sweep;                 // 0x10: the body's movement in the shape's space (0: none)
    f32 m_maxLinearVelocitySqrd;       // 0x20
    f32 m_maxLinearVelocity;           // 0x24
    f32 m_linearVelocityClipDiff;      // 0x28
    f32 m_clipVelocitySqrd;            // 0x2C: (maxLinearVelocity - linearVelocityClipDiff)^2
    const hkConvexShape* m_childShape; // 0x30: referenced
    hkRigidBody* m_body;               // 0x34: the body whose velocity sweeps the box (0x001BEAD0)
    u8 m_38[0x40 - 0x38];
};
PON_OFFSET(hkConvexSweepShape, m_sweep, 0x10);
PON_OFFSET(hkConvexSweepShape, m_childShape, 0x30);
PON_SIZE(hkConvexSweepShape, 0x40);
