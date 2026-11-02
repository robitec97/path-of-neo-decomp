// hkConvexWelderAgent.cpp - Havok library (hkcollide): the welding agent of a
// convex shape (shape type 1) against a convex welder shape (type 20), both
// orders (0x00188250-0x0018968C; registered by 0x00189620; timer
// "TtConvexWelder"). See hkWeldingAgents.h. Children whose agent is the GSK
// agent (asked through the function pointer at 0x002E477C, by default
// 0x001883A0) give their closest points through its slot 8; the points are
// visited by depth and each covers the weldable points of the other
// triangles behind its plane, as do the points already in the GSK agents'
// manifolds. The surviving points enter the GSK manifolds (0x0019CFF0), and
// every GSK agent then processes its manifold (0x0019D230).
//
// The object also holds the welder-as-B pairs' shared slots 3 and 7 and
// static getPenetrations.
#include "havok/hkcollide/agent/hkWeldingAgents.h"

extern const void* const g_hkConvexWelderAgentVftable_002B0B04[];
extern const void* const g_hkWelderConvexAgentVftable_002B0B24[];
PON_REF(0x002B0B04, &g_hkConvexWelderAgentVftable_002B0B04);
PON_REF(0x002B0B24, &g_hkWelderConvexAgentVftable_002B0B24);
extern const f32 g_hkWeldMinDistance_00285B3C;   // -0.1f
PON_REF(0x00285B3C, &g_hkWeldMinDistance_00285B3C);
extern const char g_hkTimerConvexWelder_002B0B48[];   // "TtConvexWelder"
PON_REF(0x002B0B48, &g_hkTimerConvexWelder_002B0B48);
// 0.01f, subtracted from a point's distance for the manifold update (the GSK
// agent's offset, .data).
extern f32 g_hkGskMinDistanceOffsetW_002E4788;
PON_REF(0x002E4788, &g_hkGskMinDistanceOffsetW_002E4788);
// The GSK agent's creation function (another file): its children are welded.
hkCollisionAgent* hkGskAgent_create_00191E50(const hkCdBody&, const hkCdBody&, const hkCollisionInput&,
                                             hkContactMgr*);
PON_REF(0x00191E50, &hkGskAgent_create_00191E50);
// The GSK manifold functions (another file; the agent's points at +0x30,
// their count at +0x18).
void hkGskManifold_addPointW_0019CFF0(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      const void* output, hkContactMgr* mgr, void* points, int* numPoints);
void hkGskManifold_processPointsW_0019D230(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                           const hkCollisionInput& input, f32 minDistance, void* points,
                                           int* numPoints, hkProcessCollisionOutput& result, hkContactMgr* mgr);
PON_REF(0x0019CFF0, &hkGskManifold_addPointW_0019CFF0);
PON_REF(0x0019D230, &hkGskManifold_processPointsW_0019D230);
void __thiscall hkVector4_setRotatedInverseDirW_001B6AF0(hkVector4* out, const void* rotation, const hkVector4* v);
PON_REF(0x001B6AF0, &hkVector4_setRotatedInverseDirW_001B6AF0);

// The GSK agent as the welder sees it: slot 8 gives the closest points of
// the bodies (an hkBool, through the hidden result pointer); +0x15 a byte
// (1 or 2: its points may be welded), +0x18 the manifold's point count,
// +0x30 the manifold, its points' positions from +0x40 (0x30 bytes apart,
// the normal at +0x10, the distance in the normal's w lane).
class hkGskAgentViewW : public hkCollisionAgent {
public:
    virtual hkBool* getClosestPointW(hkBool* result, const hkCdBody& bodyA, const hkCdBody& bodyB,
                                     const hkCollisionInput& input, void* output);   // slot 8 (+0x20)
};

// One child's closest points (0x80 bytes): the GSK output (0x50 bytes), the
// point on the triangle as a plane (w = distance) with the normal in the
// triangle's space, the child agent, triangle and key, and two flags.
struct __attribute__((aligned(16))) hkConvexWeldEntryW {
    hkConvexWeldEntryW& operator=(const hkConvexWeldEntryW& other);   // 0x00188680
    hkVector4 m_00;                // 0x00
    hkVector4 m_pointA;            // 0x10
    f32 m_distance;                // 0x20
    f32 m_weight;                  // 0x24
    u8 m_28[8];
    hkVector4 m_pointB;            // 0x30
    hkVector4 m_normal;            // 0x40
    hkVector4 m_plane;             // 0x50: pointB, w = distance
    hkVector4 m_localNormal;       // 0x60
    hkCollisionAgent* m_agent;     // 0x70
    const hkShape* m_triangle;     // 0x74
    u32 m_key;                     // 0x78
    hkBool m_weldable;             // 0x7C
    hkBool m_hasPoint;             // 0x7D
    u8 m_7E[2];
};
PON_SIZE(hkConvexWeldEntryW, 0x80);
// A plane as the covering test reads it: a point (w = distance), a normal.
struct __attribute__((aligned(16))) hkConvexWeldPlaneW {
    hkVector4 m_point;
    hkVector4 m_normal;
};
struct hkConvexWeldArrayW : public hkArray<hkConvexWeldEntryW> {
    hkConvexWeldEntryW* expandOne();   // 0x001889C0
};
// The shape buffers of the children (0x100 bytes each).
struct __attribute__((aligned(16))) hkShapeBufferW {
    u8 m_data[0x100];
};

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE welder: poke=0x40100100:0x4B000000 poke=0x4B00000C:0x4B100000 poke=0x40100104:{7|0x12}
// PON_FIXTURE welder: poke=0x40100108:0x4B200000
// PON_FIXTURE welderA: poke=0x40000100:0x4B000000 poke=0x4B00000C:0x4B100000 poke=0x40000104:{7|0x12}
// PON_FIXTURE welderA: poke=0x40000108:0x4B200000
// PON_FIXTURE cast: poke=0x40200110:0x3F800000 poke=0x40200114:0xC0000000 poke=0x40200118:0x3E800000
// PON_FIXTURE cast: poke=0x4020011C:0x80000000 poke=0x40200120:{0|7} poke=0x40200124:{1|0}
// "entries": an array of three entries at 0x4D000000 (`this` = the array or arg 1).
// PON_FIXTURE entries: poke=0x4D00007C:{0x0101|0x0100|0x0001} poke=0x4D0000FC:{0x0101|0x0001|0}
// PON_FIXTURE entries: poke=0x4D00017C:{0x0101|0x0100} poke=0x4D00005C:{0xBF800000|0|0x3DCCCCCD}
// PON_FIXTURE entries: poke=0x4D0000DC:{0xBF800000|0x3D4CCCCD|0} poke=0x4D00015C:{0|0x3DCCCCCD}
// PON_FIXTURE entries: poke=0x4D000050:{0|0x3F800000} poke=0x4D0000D0:{0|0x3E800000} poke=0x4D000150:0x3F000000
// PON_FIXTURE entries: poke=0x4D000060:{0x3F800000|0} poke=0x4D000068:{0|0x3F800000} poke=0x4D0000E0:{0x3F800000|0x3F3504F3}
// PON_FIXTURE entries: poke=0x4D0000E8:{0|0x3F3504F3} poke=0x4D000160:0 poke=0x4D000168:0x3F800000
// PON_FIXTURE entries: poke=0x4D000020:{0x3E4CCCCD|0xBDCCCCCD} poke=0x4D0000A0:{0xBDCCCCCD|0x3DCCCCCD} poke=0x4D000120:0x3C23D70A
// "params": the welding thresholds the input's +0x0C points at.
// PON_FIXTURE params: poke=0x4020010C:0x4B800000 poke=0x4B80000C:{0x3E4CCCCD|0x3F800000|0xBDCCCCCD}
// PON_FIXTURE params: poke=0x4B800010:{0x3F7AE148|0x3F000000}

// ---- shared welder slots and statics ---------------------------------------------------------------
// The welder-as-B pairs' static getPenetrations.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=welder deref=0x00196D30:1:0x10
PON_FUNC(0x00188250) void hkWelderAgent_staticGetPenetrations_00188250(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput& input,
                                                                       hkCdBodyPairCollector& collector) {
    hkCdBody child;
    hkWelderChildBodyW(child, bodyB);
    hkBvTreeAgent::staticGetPenetrations(bodyA, child, input, collector);
}

// Slot 3 of the welder-as-B agents.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr ret=void use=welder deref=0x001964D0:1:0x10
PON_FUNC(0x00188290) void __thiscall hkWelderAgent_linearCast_00188290(hkBvTreeAgentW* self, const hkCdBody& bodyA,
                                                                      const hkCdBody& bodyB,
                                                                      const hkCollisionInput& input,
                                                                      hkCdPointCollector& collector,
                                                                      hkCdPointCollector* startCollector) {
    hkCdBody child;
    hkWelderChildBodyW(child, bodyB);
    self->hkBvTreeAgent::linearCast(bodyA, child, input, collector, startCollector);
}

// Whether a weldable point `b` stays against the covering point `a` (the
// sphere welder's test with the convex thresholds: plane distance +0x0C).
// thiscall; `this` (the agent) is not used.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=ptr seeds=192
// PON_TEST: poke=0x4020010C:{0xBF800000|0xBDCCCCCD|0|0x3F000000|0x7FC00000}
// PON_TEST: poke=0x40200110:{0x3F800000|0|0x3F3504F3} poke=0x40200114:{0|0x3F800000|0x3F3504F3} poke=0x40200118:0
// PON_TEST: poke=0x40100110:{0x3F800000|0x3F3504F3} poke=0x40100114:{0|0x3F3504F3} poke=0x40100118:0
// PON_TEST: poke=0x40200100:{0|0x3F800000|0x3E800000} poke=0x40200104:{0|0x3DCCCCCD} poke=0x40200108:0
// PON_TEST: poke=0x40100100:0 poke=0x40100104:0 poke=0x40100108:0
// PON_TEST: poke=0x4030010C:{0x3E4CCCCD|0x3F800000} poke=0x40300110:{0x3F7AE148|0x3F000000|0x7FC00000}
PON_FUNC(0x001882E0) hkBool* __thiscall hkConvexWelder_isNotCovered_001882E0(void*, hkBool* result,
                                                                         const hkConvexWeldPlaneW* a,
                                                                         const hkConvexWeldPlaneW* b,
                                                                         const hkWeldingParamsW* params) {
    if (b->m_point.m_quad[3] < g_hkWeldMinDistance_00285B3C) {
        result->m_bool = 1;
        return result;
    }
    hkQuadReal aNormal = a->m_normal.m_quad;
    if (!(hkDot3A(aNormal, b->m_normal.m_quad) < params->m_cosAngle)) {
        result->m_bool = 1;
        return result;
    }
    hkQuadReal d = b->m_point.m_quad - a->m_point.m_quad;
    if (!(hkDot3A(d, aNormal) <= params->m_pointPlaneTolerance)) {
        result->m_bool = 1;
        return result;
    }
    result->m_bool = 0;
    return result;
}

// The default of the "is it the GSK agent" hook 0x002E477C (cdecl).
// PON_TEST: args=ptr,ptr,{0|1|4},{1|2|20} ret=ptr poke=0x4010035C:{0x00191E50|0}
// PON_TEST: poke=0x40100494:0x00191E50 poke=0x40100290:{0x00191E50|0x00189700}
PON_FUNC(0x001883A0) hkBool* hkConvexWelder_isGskAgent_001883A0(hkBool* result, const void* dispatcher, int typeA,
                                                                 int typeB) {
    const u8* d = (const u8*)dispatcher;
    if (*(void* const*)(d + 0x18C + (typeA * 32 + typeB) * 4) == (void*)hkGskAgent_create_00191E50)
        result->m_bool = 1;
    else
        result->m_bool = 0;
    return result;
}
extern hkBool* (*g_hkConvexWelderIsGskAgent_002E477C)(hkBool* result, const void* dispatcher, int typeA, int typeB);
PON_REF(0x002E477C, &g_hkConvexWelderIsGskAgent_002E477C);

// Slot 7 of the welder-as-B agents.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=welder deref=0x00195250:1:0x10
PON_FUNC(0x001883D0) void __thiscall hkWelderAgent_vf07_001883D0(hkBvTreeAgentW* self, const hkCdBody& bodyA,
                                                                const hkCdBody& bodyB, const hkCollisionInput& input) {
    hkCdBody child;
    hkWelderChildBodyW(child, bodyB);
    self->hkBvTreeAgent::vf07((int)&bodyA, (int)&child, (int)&input);
}

// ---- welder against convex: static queries --------------------------------------------------------
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x00196D30:1:0x10 deref=0x00196D30:3:5
// PON_TEST: deref=0x00196D30:3@8:4
PON_FUNC(0x00188410) void hkConvexWelderSym_staticGetPenetrations_00188410(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                           const hkCollisionInput& input,
                                                                           hkCdBodyPairCollector& collector) {
    hkWelderSymW_getPenetrations(NULL, bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x001968E0:1:0x10 deref=0x001968E0:3:0xC
PON_FUNC(0x00188490) void hkConvexWelderSym_staticGetClosestPoints_00188490(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                            const hkCollisionInput& input,
                                                                            hkCdPointCollector& collector) {
    hkWelderSymW_getClosestPoints(NULL, bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr,{0|0x40400100} ret=void use=welderA use=cast deref=0x001965E0:1:0x10
// PON_TEST: deref=0x001965E0:2:0x28 deref=0x001965E0:3:8 deref=0x001965E0:3@0x10:0x14
PON_FUNC(0x00188510) void hkConvexWelderSym_staticLinearCast_00188510(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                      const hkCollisionInput& input,
                                                                      hkCdPointCollector& collector,
                                                                      hkCdPointCollector* startCollector) {
    hkWelderSymW_linearCast(NULL, bodyA, bodyB, input, collector, startCollector);
}

// ---- the entries ------------------------------------------------------------------------------------
// Field by field (the padding is not copied).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00188680) hkConvexWeldEntryW& hkConvexWeldEntryW::operator=(const hkConvexWeldEntryW& other) {
    m_00.m_quad = other.m_00.m_quad;
    m_pointA.m_quad = other.m_pointA.m_quad;
    *(u32*)&m_distance = *(const u32*)&other.m_distance;
    *(u32*)&m_weight = *(const u32*)&other.m_weight;
    m_pointB.m_quad = other.m_pointB.m_quad;
    m_normal.m_quad = other.m_normal.m_quad;
    m_plane.m_quad = other.m_plane.m_quad;
    m_localNormal.m_quad = other.m_localNormal.m_quad;
    m_agent = other.m_agent;
    m_triangle = other.m_triangle;
    m_key = other.m_key;
    m_weldable = other.m_weldable;
    m_hasPoint = other.m_hasPoint;
    return *this;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:0x4C000000 stub=0x00195570:this
PON_FUNC(0x001886F0) hkCollisionAgent* hkConvexWelderAgent_create_001886F0(const hkCdBody&, const hkCdBody&,
                                                                           const hkCollisionInput&,
                                                                           hkContactMgr* mgr) {
    return hkWelderAgentW_create(mgr, g_hkConvexWelderAgentVftable_002B0B04);
}

// The children's shape buffers.
// PON_TEST: conv=thiscall args={0|1|3|0x40} ret=ptr use=mem poke=0x4E000008:0x4C000000
// PON_TEST: poke=0x4E00000C:{0|0x100|0x4000} stub=0x00182C40:0x4C800000
template <> PON_FUNC(0x00188750) hkWeldArrayW<hkShapeBufferW>::hkWeldArrayW(int capacity) {
    hkWeldArrayW_init(this, capacity);
}

// PON_TEST: conv=thiscall ret=void use=mem poke=0x4E000008:0x4C000400 poke=0x4E00000C:0x100
// PON_TEST: poke=0x4E000014:{0x4C000000|0|0x4C100000} poke=0x4F00010C:0x4C000000 poke=0x4F000110:{0|1|3}
// PON_TEST: poke=0x4F000100:0x4D000000 poke=0x4F000108:{0x80000003|3}
template <> PON_FUNC(0x001887E0) hkWeldArrayW<hkShapeBufferW>::~hkWeldArrayW() {
    hkWeldArrayW_destroy(this);
}

// ---- welder against convex: virtual slots ------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x00196B10:1:0x10
// PON_TEST: deref=0x00196B10:3:5 deref=0x00196B10:3@8:4
PON_FUNC(0x00188880) void __thiscall hkConvexWelderSym_getPenetrations_00188880(hkBvTreeAgentW* self,
                                                                               const hkCdBody& bodyA,
                                                                               const hkCdBody& bodyB,
                                                                               const hkCollisionInput& input,
                                                                               hkCdBodyPairCollector& collector) {
    hkWelderSymW_getPenetrations(self, bodyA, bodyB, input, collector);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x001967D0:1:0x10
// PON_TEST: deref=0x001967D0:3:0xC
PON_FUNC(0x00188900) void __thiscall hkConvexWelderSym_getClosestPoints_00188900(hkBvTreeAgentW* self,
                                                                                const hkCdBody& bodyA,
                                                                                const hkCdBody& bodyB,
                                                                                const hkCollisionInput& input,
                                                                                hkCdPointCollector& collector) {
    hkWelderSymW_getClosestPoints(self, bodyA, bodyB, input, collector);
}

// Slot 7 of the welder-as-A agents.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=welderA deref=0x00195250:1:0x10
PON_FUNC(0x00188980) void __thiscall hkWelderSym_vf07_00188980(hkBvTreeAgentW* self, const hkCdBody& bodyA,
                                                              const hkCdBody& bodyB, const hkCollisionInput& input) {
    hkCdBody child;
    hkWelderChildBodyW(child, bodyA);
    self->hkBvTreeAgent::vf07((int)&bodyB, (int)&child, (int)&input);
}

// One more entry (its flags false, the rest as the new element was).
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000100:0x4D000000 poke=0x4F000104:{0|1|3}
// PON_TEST: poke=0x4F000108:{4|0x80000004|3} out=0x00184D90:0@0:0x4D100000 deref=0x00188680:0@0x7C:2
PON_FUNC(0x001889C0) hkConvexWeldEntryW* hkConvexWeldArrayW::expandOne() {
    hkConvexWeldEntryW e;
    e.m_hasPoint.m_bool = 0;
    e.m_weldable.m_bool = 0;
    if (m_size == (m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(this, sizeof(hkConvexWeldEntryW));
    hkConvexWeldEntryW* p = &m_data[m_size];
    m_size++;
    *p = e;
    return &m_data[m_size - 1];
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|0x40400100} ret=void use=welderA use=cast
// PON_TEST: deref=0x001964D0:1:0x10 deref=0x001964D0:2:0x28 deref=0x001964D0:3:8 deref=0x001964D0:3@0x10:0x14
PON_FUNC(0x00188A60) void __thiscall hkConvexWelderSym_linearCast_00188A60(hkBvTreeAgentW* self, const hkCdBody& bodyA,
                                                                          const hkCdBody& bodyB,
                                                                          const hkCollisionInput& input,
                                                                          hkCdPointCollector& collector,
                                                                          hkCdPointCollector* startCollector) {
    hkWelderSymW_linearCast(self, bodyA, bodyB, input, collector, startCollector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:0x4C000000 stub=0x00195570:this
PON_FUNC(0x00188BB0) hkCollisionAgent* hkConvexWelderSym_create_00188BB0(const hkCdBody&, const hkCdBody&,
                                                                         const hkCollisionInput&, hkContactMgr* mgr) {
    return hkWelderAgentW_create(mgr, g_hkWelderConvexAgentVftable_002B0B24);
}

// The weldable entries of [start, end) that `plane` covers move behind the
// others (swapped with the last); the new end. thiscall: `this` is the agent
// (passed on, not used).
static inline __attribute__((always_inline)) void hkConvexWeldSwapW(hkConvexWeldEntryW* a, hkConvexWeldEntryW* b) {
    hkConvexWeldEntryW t;
    t.m_00 = a->m_00;
    t.m_pointA = a->m_pointA;
    *(u32*)&t.m_distance = *(const u32*)&a->m_distance;
    *(u32*)&t.m_weight = *(const u32*)&a->m_weight;
    t.m_pointB = a->m_pointB;
    t.m_normal = a->m_normal;
    t.m_plane = a->m_plane;
    t.m_localNormal = a->m_localNormal;
    t.m_agent = a->m_agent;
    t.m_triangle = a->m_triangle;
    t.m_key = a->m_key;
    t.m_weldable = a->m_weldable;
    t.m_hasPoint = a->m_hasPoint;
    a->m_00 = b->m_00;
    a->m_pointA = b->m_pointA;
    *(u32*)&a->m_distance = *(const u32*)&b->m_distance;
    *(u32*)&a->m_weight = *(const u32*)&b->m_weight;
    a->m_pointB = b->m_pointB;
    a->m_normal = b->m_normal;
    a->m_plane = b->m_plane;
    a->m_localNormal = b->m_localNormal;
    a->m_agent = b->m_agent;
    a->m_triangle = b->m_triangle;
    a->m_key = b->m_key;
    a->m_weldable = b->m_weldable;
    a->m_hasPoint = b->m_hasPoint;
    b->m_00 = t.m_00;
    b->m_pointA = t.m_pointA;
    *(u32*)&b->m_distance = *(const u32*)&t.m_distance;
    *(u32*)&b->m_weight = *(const u32*)&t.m_weight;
    b->m_pointB = t.m_pointB;
    b->m_normal = t.m_normal;
    b->m_plane = t.m_plane;
    b->m_localNormal = t.m_localNormal;
    b->m_agent = t.m_agent;
    b->m_triangle = t.m_triangle;
    b->m_key = t.m_key;
    b->m_weldable = t.m_weldable;
    b->m_hasPoint = t.m_hasPoint;
}
// PON_TEST: conv=thiscall args=ptr,ptr,{0|1},{0|2|3},ptr ret=int use=entries
// PON_TEST: poke=0x40100100:0x4D000000 stub=0x001882E0:{0x4B900000|0x4B900010} poke=0x4B900000:0
// PON_TEST: poke=0x4B900010:1
PON_FUNC(0x00188C10) int __thiscall hkConvexWelder_removeCovered_00188C10(void* self, const hkConvexWeldPlaneW* plane,
                                                                         hkConvexWeldArrayW* entries, int start,
                                                                         int end, const hkWeldingParamsW* params) {
    for (int i = start; i < end;) {
        hkConvexWeldEntryW* e = &entries->m_data[i];
        if (e->m_weldable.m_bool == 1) {
            hkBool keep;
            if (!hkConvexWelder_isNotCovered_001882E0(self, &keep, plane, (const hkConvexWeldPlaneW*)&e->m_plane,
                                                      params)->m_bool) {
                hkConvexWeldSwapW(e, &entries->m_data[end - 1]);
                end--;
                continue;
            }
        }
        i++;
    }
    return end;
}

// ---- convex against welder: processCollision ----------------------------------------------------------
// Test note: slot 8's stub sets the hkBool result with a 4-byte out= write; the
// original's flag byte sits in an otherwise unused word, so the reconstruction
// keeps it in a word too (a byte local let the write clobber the low bytes of
// the spilled triangle pointer: docs/findings/hkWeldingAgents.md, Status).
// "pw": children at 0x4D000000 (GSK agents 0x4C000000 / 0x4C300000 and
// another 0x4C100000, stub vftables) with triangles 0x4B400000 / 0x4B410000 /
// 0x4B420000; the hook, slot 8 and the rotation are stubs (their results by
// out= / stub=); the covering pass runs, and the entry array grows for real
// (reserveMore with the allocation stubbed).
// PON_FIXTURE pw: poke=0x4F00010C:0x4D000000 poke=0x4F000110:{0|1|3|5|10} poke=0x4D000000:5 poke=0x4D000008:0x4C000000
// PON_FIXTURE pw: poke=0x4D00000C:6 poke=0x4D000014:{0x4C100000|0x4C000000} poke=0x4D000018:7
// PON_FIXTURE pw: poke=0x4D000020:{0x4C300000|0x4C100000} poke=0x4D000024:8 poke=0x4D00002C:0x4C000000
// PON_FIXTURE pw: poke=0x4D000030:9 poke=0x4D000038:0x4C300000 poke=0x4D00003C:10 poke=0x4D000044:0x4C000000
// PON_FIXTURE pw: poke=0x4D000048:11 poke=0x4D000050:0x4C300000 poke=0x4D000054:12 poke=0x4D00005C:0x4C000000
// PON_FIXTURE pw: poke=0x4D000060:13 poke=0x4D000068:0x4C300000 poke=0x4D00006C:14 poke=0x4D000074:0x4C000000
// PON_FIXTURE pw: poke=0x4C000000:0x4A5F0000 poke=0x4C100000:0x4A5F0000 poke=0x4C300000:0x4A5F0000
// PON_FIXTURE pw: poke=0x4A5F0010:0x5A5F0010 poke=0x4A5F0020:0x5A5F0020
// PON_FIXTURE pw: poke=0x4C000015:{0x01|0x02|0x03|0} poke=0x4C300015:{0x02|0}
// PON_FIXTURE pw: poke=0x4C000018:{0|1|2} poke=0x4C300018:{0|1} poke=0x4C100018:0
// PON_FIXTURE pw: poke=0x4B10000C:0x4B300000 poke=0x4B300000:0x4A600000 poke=0x4A600034:0x5A600034
// PON_FIXTURE pw: stub=0x5A600034:{0x4B400000|0x4B410000|0x4B420000} poke=0x4B400000:0x4A610000
// PON_FIXTURE pw: poke=0x4B410000:0x4A610000 poke=0x4B420000:0x4A610000 poke=0x4A610014:0x5A610014
// PON_FIXTURE pw: stub=0x5A610014:{2|3} poke=0x40000100:0x4B500000 poke=0x4B500000:0x4A620000
// PON_FIXTURE pw: poke=0x4A620014:0x5A620014 stub=0x5A620014:1 poke=0x40200100:0x4B600000
// PON_FIXTURE pw: stub=0x001883A0:{0x4B900010|0x4B900010|0x4B900000} poke=0x4B900000:0 poke=0x4B900010:1
// PON_FIXTURE pw: out=0x5A5F0020:0@0:{0|1|1} out=0x5A5F0020:4@0x20:{0x3DCCCCCD|0xBDCCCCCD|0x3E4CCCCD}
// PON_FIXTURE pw: out=0x5A5F0020:4@0x00:int out=0x5A5F0020:4@0x04:int out=0x5A5F0020:4@0x08:int out=0x5A5F0020:4@0x0C:int
// PON_FIXTURE pw: out=0x5A5F0020:4@0x10:float out=0x5A5F0020:4@0x14:float out=0x5A5F0020:4@0x18:float
// PON_FIXTURE pw: out=0x5A5F0020:4@0x1C:float out=0x5A5F0020:4@0x24:float out=0x5A5F0020:4@0x30:float
// PON_FIXTURE pw: out=0x5A5F0020:4@0x34:float out=0x5A5F0020:4@0x38:float out=0x5A5F0020:4@0x3C:float
// PON_FIXTURE pw: out=0x5A5F0020:4@0x40:float out=0x5A5F0020:4@0x44:float out=0x5A5F0020:4@0x48:float
// PON_FIXTURE pw: out=0x5A5F0020:4@0x4C:float out=0x001B6AF0:ecx@0:float out=0x001B6AF0:ecx@4:float
// PON_FIXTURE pw: out=0x001B6AF0:ecx@8:float out=0x001B6AF0:ecx@0xC:float
// PON_FIXTURE pw: out=0x00188750:ecx@0:0x4A000000 execute=0x00188C10
// PON_FIXTURE pw: poke=0x4C000040:0x3F800000 poke=0x4C000044:0 poke=0x4C000048:0 poke=0x4C00005C:0xBDCCCCCD
// PON_FIXTURE pw: poke=0x4C000070:0x3E800000 poke=0x4C000074:0 poke=0x4C000078:0 poke=0x4C00008C:0x3DCCCCCD
// PON_FIXTURE pw: poke=0x4C300040:0 poke=0x4C300044:0x3F800000 poke=0x4C300048:0 poke=0x4C30005C:0
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welder use=pw use=params use=mem use=timer seeds=96
// PON_TEST: stub=0x0019CD10:0x4C900000 shallow=0x001889C0 deref=0x0019CFF0:3:0x28 deref=0x0019CFF0:3@0x30:0x20
// PON_TEST: deref=0x0019CFF0:1:0x10 deref=0x0019D230:1:0x10 deref=0x5A5F0020:2:0x10
// PON_TEST: argmask=0x5A620014:0:0 shallow=0x00184D90 execute=0x00185250 stub=0x00182EE0:0x4A100000/0x4A200000
// PON_FIXTURE timer: poke=0x003969DC:0x4C800000 poke=0x003969E0:{0x4C800100|0x4C800000}
PON_FUNC(0x00188E30) void __thiscall hkConvexWelderAgent_processCollision_00188E30(hkBvTreeAgentW* self,
                                                                                  const hkCdBody& bodyA,
                                                                                  const hkCdBody& bodyB,
                                                                                  const hkCollisionInput& input,
                                                                                  hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerConvexWelder_002B0B48);
    hkCdBody child;
    hkWelderChildBodyW(child, bodyB);
    self->prepareCollisionPartnersProcess(bodyA, child, input, hkBvTreeAgent_createChildAgent);
    // An hkInplaceArray of 4 entries.
    hkConvexWeldEntryW inplace[4];
    hkConvexWeldArrayW entries;
    entries.m_data = inplace;
    entries.m_size = 0;
    entries.m_capacityAndFlags = (int)0x80000004;
    {
    hkWeldArrayW<hkShapeBufferW> buffers(self->m_collisionPartners.m_size);
    buffers.m_size = self->m_collisionPartners.m_size;
    const hkShape* bvTree = child.m_shape;
    hkCdBody triangle;
    triangle.m_motion = bodyB.m_motion;
    triangle.m_parent = &bodyB;

    for (int i = 0; i < self->m_collisionPartners.m_size; i++) {
        hkBvTreeAgentChildW* c = &self->m_collisionPartners.m_data[i];
        if (c->m_agent == hkNullAgent_getNullAgent_0019CD10())
            continue;
        const hkShape* triShape = hkBvTreeCollectionW(bvTree)->getChildShapeInBuffer(c->m_key, &buffers.m_data[i]);
        triangle.m_shape = triShape;
        triangle.m_shapeKey = c->m_key;
        int typeB = hkShapeTypeW(triShape);
        int typeA = hkShapeTypeW(bodyA.m_shape);
        hkBool isGsk;
        if (!g_hkConvexWelderIsGskAgent_002E477C(&isGsk, *(const void* const*)&input, typeA, typeB)->m_bool) {
            c->m_agent->processCollision(bodyA, triangle, input, result);
            continue;
        }
        hkGskAgentViewW* gsk = (hkGskAgentViewW*)c->m_agent;
        __attribute__((aligned(16))) hkConvexWeldEntryW out;
        u32 hasPointWord;   // an hkBool in a word (the test's stub of slot 8 writes a word)
        hkBool& hasPoint = *(hkBool*)&hasPointWord;
        gsk->getClosestPointW(&hasPoint, bodyA, triangle, input, &out);
        entries.expandOne();
        entries.m_data[entries.m_size - 1].m_agent = gsk;
        entries.m_data[entries.m_size - 1].m_triangle = triShape;
        entries.m_data[entries.m_size - 1].m_key = c->m_key;
        entries.m_data[entries.m_size - 1].m_hasPoint = hasPoint;
        if (!hasPoint.m_bool)
            continue;
        hkConvexWeldEntryW* e = &entries.m_data[entries.m_size - 1];
        e->m_00 = out.m_00;
        e->m_pointA = out.m_pointA;
        *(u32*)&e->m_distance = *(const u32*)&out.m_distance;
        *(u32*)&e->m_weight = *(const u32*)&out.m_weight;
        e->m_pointB = out.m_pointB;
        e->m_normal = out.m_normal;
        hkVector4 localNormal;
        hkVector4_setRotatedInverseDirW_001B6AF0(&localNormal, triangle.m_motion + 0x20, &out.m_normal);
        e = &entries.m_data[entries.m_size - 1];
        e->m_plane.m_quad = out.m_pointB.m_quad;
        e->m_localNormal.m_quad = localNormal.m_quad;
        e->m_plane.m_quad[3] = out.m_distance;
        u8 weldType = *((const u8*)gsk + 0x15);
        entries.m_data[entries.m_size - 1].m_weldable.m_bool = (weldType == 1 || weldType == 2) ? 1 : 0;
    }

    // By depth: each point covers the weldable points of later entries behind
    // its plane (they move to the end).
    int n = entries.m_size;
    for (int i = 0; i < n; i++) {
        hkConvexWeldEntryW* data = entries.m_data;
        f32 best = data[i].m_distance;
        int bi = i;
        for (int j = i; j < n; j++) {
            if (data[j].m_hasPoint.m_bool && data[j].m_distance < best) {
                best = data[j].m_distance;
                bi = j;
            }
        }
        hkConvexWeldSwapW(&data[i], &data[bi]);
        if (entries.m_data[i].m_hasPoint.m_bool)
            n = hkConvexWelder_removeCovered_00188C10(self, (const hkConvexWeldPlaneW*)&entries.m_data[i].m_plane,
                                                      &entries, i + 1, n, hkWeldingParamsOfW(input));
    }
    // The points already in the GSK manifolds cover as well.
    int size = entries.m_size;
    for (int k = 0; k < size; k++) {
        u8* gsk = (u8*)entries.m_data[k].m_agent;
        int count = *(int*)(gsk + 0x18);
        const u8* point = gsk + 0x40;
        for (int p = 0; p < count; p++, point += 0x30) {
            hkConvexWeldPlaneW plane;
            plane.m_point.m_quad = ((const hkVector4*)point)->m_quad;
            plane.m_point.m_quad[3] = ((const hkVector4*)(point + 0x10))->m_quad[3];
            hkVector4 localNormal;
            hkVector4_setRotatedInverseDirW_001B6AF0(&localNormal, bodyB.m_motion + 0x20, (const hkVector4*)(point + 0x10));
            plane.m_normal.m_quad = localNormal.m_quad;
            n = hkConvexWelder_removeCovered_00188C10(self, &plane, &entries, 0, n, hkWeldingParamsOfW(input));
        }
    }
    // Into the manifolds, then each GSK agent processes its manifold.
    for (int k = 0; k < size; k++) {
        triangle.m_parent = &bodyB;
        triangle.m_motion = bodyB.m_motion;
        hkConvexWeldEntryW* e = &entries.m_data[k];
        triangle.m_shapeKey = e->m_key;
        triangle.m_shape = e->m_triangle;
        u8* gsk = (u8*)e->m_agent;
        if (k < n && e->m_hasPoint.m_bool)
            hkGskManifold_addPointW_0019CFF0(bodyA, triangle, input, e, self->m_contactMgr, gsk + 0x30,
                                             (int*)(gsk + 0x18));
        f32 minDistance = (f32)((x87)entries.m_data[k].m_distance - g_hkGskMinDistanceOffsetW_002E4788);
        hkGskManifold_processPointsW_0019D230(bodyA, triangle, input, minDistance, gsk + 0x30, (int*)(gsk + 0x18),
                                              result, self->m_contactMgr);
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
    }
    if (entries.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(entries.m_data, (entries.m_capacityAndFlags & 0x7FFFFFFF) * 0x80,
                                             HK_MEMCLASS_ARRAY);
}

// Slot 4 of the welder-against-convex agent.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000
// PON_TEST: poke=0x4D000004:{0|1|3} out=0x00188E30:3@0:{0x4D000010} poke=0x4D000014:{1|2|4}
PON_FUNC(0x001895C0) void __thiscall hkConvexWelderSym_processCollision_001895C0(hkBvTreeAgentW* self,
                                                                                const hkCdBody& bodyA,
                                                                                const hkCdBody& bodyB,
                                                                                const hkCollisionInput& input,
                                                                                hkProcessCollisionOutput& result) {
    hkWelderSymW_processCollision(self, bodyA, bodyB, input, result, hkConvexWelderAgent_processCollision_00188E30);
}

// Convex (1) against welder (20), and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00189620) void hkConvexWelderAgent_registerAgent_00189620(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = hkConvexWelderAgent_create_001886F0;
    f.m_getPenetrationsFunc = hkWelderAgent_staticGetPenetrations_00188250;
    f.m_getClosestPointsFunc = hkWelderAgent_staticGetClosestPoints_00187440;
    f.m_linearCastFunc = hkWelderAgent_staticLinearCast_00186330;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 1, HK_SHAPE_TYPE_CONVEX_WELDER);
    f.m_createFunc = hkConvexWelderSym_create_00188BB0;
    f.m_getPenetrationsFunc = hkConvexWelderSym_staticGetPenetrations_00188410;
    f.m_getClosestPointsFunc = hkConvexWelderSym_staticGetClosestPoints_00188490;
    f.m_linearCastFunc = hkConvexWelderSym_staticLinearCast_00188510;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, HK_SHAPE_TYPE_CONVEX_WELDER, 1);
}
