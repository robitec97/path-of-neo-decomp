// hkSphereWelderAgent.cpp - Havok library (hkcollide): the welding agent of a
// sphere (shape type 4) against a convex welder shape (type 20), both orders
// (0x00187400-0x0018824C; registered by 0x001881E0). See hkWeldingAgents.h.
// Each sphere-triangle child gives one point (0x0018F5A0, with a status:
// 2 = the point may be welded); the points are visited by depth, and a
// deeper point covers the weldable points behind its plane. The covered
// points give their contact ids back.
//
// This object also holds two slots shared by all welding agents
// (getPenetrations 0x00187400, the deleting destructor 0x001880F0) and the
// welder-as-B pairs' static getClosestPoints (0x00187440).
#include "havok/hkcollide/agent/hkWeldingAgents.h"

extern const void* const g_hkSphereWelderAgentVftable_002B0AC0[];
extern const void* const g_hkWelderSphereAgentVftable_002B0AE0[];
PON_REF(0x002B0AC0, &g_hkSphereWelderAgentVftable_002B0AC0);
PON_REF(0x002B0AE0, &g_hkWelderSphereAgentVftable_002B0AE0);
extern const f32 g_hkWeldMinDistance_00285B3C;   // -0.1f
PON_REF(0x00285B3C, &g_hkWeldMinDistance_00285B3C);
// The sphere-triangle agent (another file): its creation function, and its
// closest point of a sphere and a triangle (the agent's triangle cache at
// +0x10; the result 0 none, 1 a point, 2 a point that may be welded).
hkCollisionAgent* hkSphereTriangleAgent_create_0018F4A0(const hkCdBody&, const hkCdBody&, const hkCollisionInput&,
                                                        hkContactMgr*);
int hkSphereTriangleAgent_getClosestPoint_0018F5A0(const hkCdBody& sphereBody, const hkCdBody& triangleBody,
                                                   const hkCollisionInput& input, const void* cache,
                                                   hkContactPoint& point);
PON_REF(0x0018F4A0, &hkSphereTriangleAgent_create_0018F4A0);
PON_REF(0x0018F5A0, &hkSphereTriangleAgent_getClosestPoint_0018F5A0);

// One child's point (0x30 bytes).
struct __attribute__((aligned(16))) hkSphereWeldEntryW {
    hkContactPoint m_point;        // 0x00 (position w = distance; FLT_MAX until computed)
    hkCollisionAgent* m_agent;     // 0x20: its contact id at +0x0C
    const hkShape* m_triangle;     // 0x24
    u32 m_key;                     // 0x28
    int m_status;                  // 0x2C
};
PON_SIZE(hkSphereWeldEntryW, 0x30);
static inline u16& hkSphereWeldIdW(hkCollisionAgent* agent) {
    return *(u16*)((u8*)agent + 0x0C);
}

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE welder: poke=0x40100100:0x4B000000 poke=0x4B00000C:0x4B100000 poke=0x40100104:{7|0x12}
// PON_FIXTURE welder: poke=0x40100108:0x4B200000
// PON_FIXTURE welderA: poke=0x40000100:0x4B000000 poke=0x4B00000C:0x4B100000 poke=0x40000104:{7|0x12}
// PON_FIXTURE welderA: poke=0x40000108:0x4B200000
// PON_FIXTURE cast: poke=0x40200110:0x3F800000 poke=0x40200114:0xC0000000 poke=0x40200118:0x3E800000
// PON_FIXTURE cast: poke=0x4020011C:0x80000000 poke=0x40200120:{0|7} poke=0x40200124:{1|0}

// ---- shared slots ------------------------------------------------------------------------------------
// Slot 1 of the welder-as-B agents.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welder deref=0x00196B10:1:0x10
PON_FUNC(0x00187400) void __thiscall hkWelderAgent_getPenetrations_00187400(hkBvTreeAgentW* self, const hkCdBody& bodyA,
                                                                           const hkCdBody& bodyB,
                                                                           const hkCollisionInput& input,
                                                                           hkCdBodyPairCollector& collector) {
    hkCdBody child;
    hkWelderChildBodyW(child, bodyB);
    hkBvTreeAgent_getPenetrations_00196B10(self, bodyA, child, input, collector);
}

// The welder-as-B pairs' static getClosestPoints.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=welder deref=0x001968E0:1:0x10
PON_FUNC(0x00187440) void hkWelderAgent_staticGetClosestPoints_00187440(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkCdPointCollector& collector) {
    hkCdBody child;
    hkWelderChildBodyW(child, bodyB);
    hkBvTreeAgent_staticGetClosestPoints_001968E0(bodyA, child, input, &collector);
}

// ---- welder against sphere: static queries --------------------------------------------------------
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x00196D30:1:0x10 deref=0x00196D30:3:5
// PON_TEST: deref=0x00196D30:3@8:4
PON_FUNC(0x00187480) void hkSphereWelderSym_staticGetPenetrations_00187480(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                           const hkCollisionInput& input,
                                                                           hkCdBodyPairCollector& collector) {
    hkWelderSymW_getPenetrations(NULL, bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x001968E0:1:0x10 deref=0x001968E0:3:0xC
PON_FUNC(0x00187500) void hkSphereWelderSym_staticGetClosestPoints_00187500(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                            const hkCollisionInput& input,
                                                                            hkCdPointCollector& collector) {
    hkWelderSymW_getClosestPoints(NULL, bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr,{0|0x40400100} ret=void use=welderA use=cast deref=0x001965E0:1:0x10
// PON_TEST: deref=0x001965E0:2:0x28 deref=0x001965E0:3:8 deref=0x001965E0:3@0x10:0x14
PON_FUNC(0x00187580) void hkSphereWelderSym_staticLinearCast_00187580(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                      const hkCollisionInput& input,
                                                                      hkCdPointCollector& collector,
                                                                      hkCdPointCollector* startCollector) {
    hkWelderSymW_linearCast(NULL, bodyA, bodyB, input, collector, startCollector);
}

// ---- the local array of points ------------------------------------------------------------------------
// PON_TEST: conv=thiscall args={0|1|3|0x40} ret=ptr use=mem poke=0x4E000008:0x4C000000
// PON_TEST: poke=0x4E00000C:{0|0x100|0x4000} stub=0x00182C40:0x4C800000
template <> PON_FUNC(0x001876C0) hkWeldArrayW<hkSphereWeldEntryW>::hkWeldArrayW(int capacity) {
    hkWeldArrayW_init(this, capacity);
}

// PON_TEST: conv=thiscall ret=void use=mem poke=0x4E000008:0x4C000400 poke=0x4E00000C:0x100
// PON_TEST: poke=0x4E000014:{0x4C000000|0|0x4C100000} poke=0x4F00010C:0x4C000000 poke=0x4F000110:{0|1|3}
// PON_TEST: poke=0x4F000100:0x4D000000 poke=0x4F000108:{0x80000003|3}
template <> PON_FUNC(0x00187760) hkWeldArrayW<hkSphereWeldEntryW>::~hkWeldArrayW() {
    hkWeldArrayW_destroy(this);
}

// ---- welder against sphere: virtual slots ------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x00196B10:1:0x10
// PON_TEST: deref=0x00196B10:3:5 deref=0x00196B10:3@8:4
PON_FUNC(0x00187800) void __thiscall hkSphereWelderSym_getPenetrations_00187800(hkBvTreeAgentW* self,
                                                                               const hkCdBody& bodyA,
                                                                               const hkCdBody& bodyB,
                                                                               const hkCollisionInput& input,
                                                                               hkCdBodyPairCollector& collector) {
    hkWelderSymW_getPenetrations(self, bodyA, bodyB, input, collector);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x001967D0:1:0x10
// PON_TEST: deref=0x001967D0:3:0xC
PON_FUNC(0x00187880) void __thiscall hkSphereWelderSym_getClosestPoints_00187880(hkBvTreeAgentW* self,
                                                                                const hkCdBody& bodyA,
                                                                                const hkCdBody& bodyB,
                                                                                const hkCollisionInput& input,
                                                                                hkCdPointCollector& collector) {
    hkWelderSymW_getClosestPoints(self, bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:0x4C000000 stub=0x00195570:this
PON_FUNC(0x00187900) hkCollisionAgent* hkSphereWelderAgent_create_00187900(const hkCdBody&, const hkCdBody&,
                                                                           const hkCollisionInput&,
                                                                           hkContactMgr* mgr) {
    return hkWelderAgentW_create(mgr, g_hkSphereWelderAgentVftable_002B0AC0);
}

// ---- sphere against welder: processCollision ----------------------------------------------------------
// "ps": two children at 0x4D000000: a sphere-triangle agent 0x4C000000 and
// another 0x4C100000 (stub vftables); the point helper's points and statuses
// come from out= / stub=.
// PON_FIXTURE ps: poke=0x4F00010C:0x4D000000 poke=0x4F000110:{0|1|3|5|9} poke=0x4D000000:5 poke=0x4D000008:0x4C000000
// PON_FIXTURE ps: poke=0x4D000024:8 poke=0x4D00002C:0x4C000000 poke=0x4D000030:9 poke=0x4D000038:0x4C300000
// PON_FIXTURE ps: poke=0x4D00003C:10 poke=0x4D000044:0x4C000000 poke=0x4D000048:11 poke=0x4D000050:0x4C000000
// PON_FIXTURE ps: poke=0x4D000054:12 poke=0x4D00005C:0x4C300000 poke=0x4D000060:13 poke=0x4D000068:0x4C000000
// PON_FIXTURE ps: poke=0x4D00000C:6 poke=0x4D000014:{0x4C100000|0x4C000000} poke=0x4D000018:7
// PON_FIXTURE ps: poke=0x4D000020:{0x4C000000|0x4C100000|0x4C300000}
// PON_FIXTURE ps: poke=0x4C000000:0x4A5F0000 poke=0x4C100000:0x4A5F0000 poke=0x4C300000:0x4A5F0000
// PON_FIXTURE ps: poke=0x4A5F0010:0x5A5F0010 poke=0x4C00000C:{0xFFFF|3} poke=0x4C30000C:{0xFFFF|4}
// PON_FIXTURE ps: poke=0x4B10000C:0x4B300000 poke=0x4B300000:0x4A600000 poke=0x4A600034:0x5A600034
// PON_FIXTURE ps: stub=0x5A600034:0x4B400000 poke=0x4B400000:0x4A610000 poke=0x4A610014:0x5A610014
// PON_FIXTURE ps: stub=0x5A610014:{2|2|2|3} poke=0x40000100:0x4B500000 poke=0x4B500000:0x4A620000
// PON_FIXTURE ps: poke=0x4A620014:0x5A620014 stub=0x5A620014:4
// PON_FIXTURE ps: poke=0x40200100:0x4B600000 poke=0x4B600394:0x0018F4A0 poke=0x4B600398:0x00191E50
// PON_FIXTURE ps: poke=0x4020010C:0x4B800000 poke=0x4B80000C:{0x3E4CCCCD|0x3F800000|0xBDCCCCCD}
// PON_FIXTURE ps: poke=0x4F000108:0x4C200000 poke=0x4C200000:0x4A630000 poke=0x4A630004:0x5A630004
// PON_FIXTURE ps: poke=0x4A630008:0x5A630008 stub=0x5A630004:{0xFFFF|7|8}
// PON_FIXTURE ps: poke=0x40300100:0x4D100000 poke=0x4D100000:0x4D200000 poke=0x4D100004:{0|1}
// PON_FIXTURE ps: poke=0x4D100008:{1|4|0x80000002}
// PON_FIXTURE ps: stub=0x0018F5A0:{2|2|1|0} out=0x0018F5A0:4@0xC:{0xBE4CCCCD|0x3D4CCCCD|0xBDCCCCCD|0xBF000000}
// PON_FIXTURE ps: out=0x0018F5A0:4@0x0:{0|0x3DCCCCCD|0x3F800000} out=0x0018F5A0:4@0x4:{0|0x3DCCCCCD}
// PON_FIXTURE ps: out=0x0018F5A0:4@0x10:{0|0x3F800000|0x3F3504F3} out=0x0018F5A0:4@0x18:{0x3F800000|0|0x3F3504F3}
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welder use=ps use=mem seeds=256
// PON_TEST: poke=0x4E000008:0x4A000000 poke=0x4E00000C:0x10000 stub=0x0019CD10:0x4C900000
// PON_TEST: out=0x00184D90:0@0:0x4A100000 out=0x00184D90:0@8:8 deref=0x5A630004:3:0x20 deref=0x0018F5A0:1:0x10
PON_FUNC(0x00187960) void __thiscall hkSphereWelderAgent_processCollision_00187960(hkBvTreeAgentW* self,
                                                                                  const hkCdBody& bodyA,
                                                                                  const hkCdBody& bodyB,
                                                                                  const hkCollisionInput& input,
                                                                                  hkProcessCollisionOutput& result) {
    hkCdBody child;
    hkWelderChildBodyW(child, bodyB);
    hkBvTreeAgent_updateChildren_00195640(self, bodyA, child, input, hkBvTreeAgent_childCallback_00195130);
    hkWeldArrayW<hkSphereWeldEntryW> points(self->m_children.m_size);
    const hkShape* bvTree = child.m_shape;
    hkCdBody triangle;
    triangle.m_motion = bodyB.m_motion;
    triangle.m_parent = &bodyB;
    __attribute__((aligned(16))) u8 buffer[0xF0];

    for (int i = 0; i < self->m_children.m_size; i++) {
        hkBvTreeAgentChildW* c = &self->m_children.m_data[i];
        if (c->m_agent == hkNullAgent_getNullAgent_0019CD10())
            continue;
        const hkShape* triShape = hkBvTreeCollectionW(bvTree)->getChildShapeInBuffer(c->m_key, buffer);
        triangle.m_shape = triShape;
        triangle.m_shapeKey = c->m_key;
        int typeB = hkShapeTypeW(triShape);
        int typeA = hkShapeTypeW(bodyA.m_shape);
        if (hkDispatcherCreateFuncW(input, typeA, typeB) == (void*)hkSphereTriangleAgent_create_0018F4A0) {
            if (points.m_size == (points.m_capacityAndFlags & 0x7FFFFFFF))
                hkArrayUtil::reserveMore(&points, sizeof(hkSphereWeldEntryW));
            points.m_size++;
            hkSphereWeldEntryW* e = &points.m_data[points.m_size - 1];
            e->m_agent = c->m_agent;
            e->m_triangle = triShape;
            e->m_key = c->m_key;
            ((u32*)&e->m_point.m_position)[3] = 0x7F7FFFFF;
            e->m_status = hkSphereTriangleAgent_getClosestPoint_0018F5A0(bodyA, triangle, input,
                                                                        (const u8*)c->m_agent + 0x10, e->m_point);
        } else {
            c->m_agent->processCollision(bodyA, triangle, input, result);
        }
    }

    // By depth: the deepest remaining point covers the weldable points behind
    // its plane (they move to the end).
    int n = points.m_size;
    for (int i = 0; i < n; i++) {
        hkSphereWeldEntryW* data = points.m_data;
        f32 best = data[i].m_point.m_position.m_quad[3];
        int bi = i;
        for (int j = i; j < n; j++) {
            if (data[j].m_point.m_position.m_quad[3] < best) {
                best = data[j].m_point.m_position.m_quad[3];
                bi = j;
            }
        }
        hkSphereWeldEntryW t = data[bi];
        data[bi] = data[i];
        data[i] = t;
        const hkSphereWeldEntryW* deepest = &data[i];
        for (int j = i + 1; j < n;) {
            hkSphereWeldEntryW* e = &data[j];
            if (e->m_status == 2) {
                f32 planeTolerance = hkWeldingParamsOfW(input)->m_pointPlaneTolerance;
                bool keep;
                if (e->m_point.m_position.m_quad[3] < g_hkWeldMinDistance_00285B3C) {
                    keep = true;
                } else {
                    hkQuadReal d = e->m_point.m_position.m_quad - deepest->m_point.m_position.m_quad;
                    keep = !(hkDot3A(d, deepest->m_point.m_separatingNormal.m_quad) <= planeTolerance);
                }
                if (!keep) {
                    e->m_status = 0;
                    hkSphereWeldEntryW s = *e;
                    *e = data[n - 1];
                    data[n - 1] = s;
                    n--;
                    continue;
                }
            }
            j++;
        }
    }

    // The contact points.
    for (int i = 0; i < points.m_size; i++) {
        hkSphereWeldEntryW* e = &points.m_data[i];
        if (e->m_status != 0) {
            hkArray<hkProcessCdPoint>* out = result.m_contactPoints;
            if (out->m_size == (out->m_capacityAndFlags & 0x7FFFFFFF))
                hkArrayUtil::reserveMore(out, sizeof(hkProcessCdPoint));
            hkProcessCdPoint* p = &out->m_data[out->m_size];
            out->m_size++;
            p->m_contact.m_position.m_quad = e->m_point.m_position.m_quad;
            p->m_contact.m_separatingNormal.m_quad = e->m_point.m_separatingNormal.m_quad;
            if (hkSphereWeldIdW(e->m_agent) == HK_INVALID_CONTACT_POINT) {
                triangle.m_parent = &bodyB;
                triangle.m_motion = bodyB.m_motion;
                const hkShape* triShape = hkBvTreeCollectionW(bvTree)->getChildShapeInBuffer(e->m_key, buffer);
                triangle.m_shapeKey = e->m_key;
                triangle.m_shape = triShape;
                hkSphereWeldIdW(e->m_agent) = self->m_contactMgr->addContactPoint(bodyA, triangle, input, *p);
            }
            u16 id = hkSphereWeldIdW(e->m_agent);
            if (id != HK_INVALID_CONTACT_POINT)
                p->m_contactPointId = id;
            else
                result.m_contactPoints->m_size--;
        } else {
            u16 id = hkSphereWeldIdW(e->m_agent);
            if (id != HK_INVALID_CONTACT_POINT) {
                self->m_contactMgr->removeContactPoint(id);
                hkSphereWeldIdW(e->m_agent) = HK_INVALID_CONTACT_POINT;
            }
        }
    }
}

// Slot 3 of the welder-against-sphere agent.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|0x40400100} ret=void use=welderA use=cast
// PON_TEST: deref=0x001964D0:1:0x10 deref=0x001964D0:2:0x28 deref=0x001964D0:3:8 deref=0x001964D0:3@0x10:0x14
PON_FUNC(0x00187FA0) void __thiscall hkSphereWelderSym_linearCast_00187FA0(hkBvTreeAgentW* self, const hkCdBody& bodyA,
                                                                          const hkCdBody& bodyB,
                                                                          const hkCollisionInput& input,
                                                                          hkCdPointCollector& collector,
                                                                          hkCdPointCollector* startCollector) {
    hkWelderSymW_linearCast(self, bodyA, bodyB, input, collector, startCollector);
}

// Slot 0 of all six welding agents (memory class 0x1A, size from +4).
// PON_TEST: conv=thiscall args={0|1} ret=ptr use=mem poke=0x4F000104:{0x40|0x10040}
PON_FUNC(0x001880F0) void* __thiscall hkWelderAgent_deletingDestructor_001880F0(hkBvTreeAgentW* self, u32 flags) {
    hkWelderAgent_destructor_001866C0(self);
    if (flags & 1)
        g_hkMemory_0037B1A0->deallocateChunk(self, self->m_memSizeAndFlags, HK_MEMCLASS_AGENT);
    return self;
}

// Slot 4 of the welder-against-sphere agent.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000
// PON_TEST: poke=0x4D000004:{0|1|3} out=0x00187960:3@0:{0x4D000010} poke=0x4D000014:{1|2|4}
PON_FUNC(0x00188120) void __thiscall hkSphereWelderSym_processCollision_00188120(hkBvTreeAgentW* self,
                                                                                const hkCdBody& bodyA,
                                                                                const hkCdBody& bodyB,
                                                                                const hkCollisionInput& input,
                                                                                hkProcessCollisionOutput& result) {
    hkWelderSymW_processCollision(self, bodyA, bodyB, input, result, hkSphereWelderAgent_processCollision_00187960);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:0x4C000000 stub=0x00195570:this
PON_FUNC(0x00188180) hkCollisionAgent* hkSphereWelderSym_create_00188180(const hkCdBody&, const hkCdBody&,
                                                                         const hkCollisionInput&, hkContactMgr* mgr) {
    return hkWelderAgentW_create(mgr, g_hkWelderSphereAgentVftable_002B0AE0);
}

// Sphere (4) against welder (20), and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x001881E0) void hkSphereWelderAgent_registerAgent_001881E0(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = hkSphereWelderAgent_create_00187900;
    f.m_getPenetrationsFunc = hkWelderAgent_staticGetPenetrations_00188250;
    f.m_getClosestPointsFunc = hkWelderAgent_staticGetClosestPoints_00187440;
    f.m_linearCastFunc = hkWelderAgent_staticLinearCast_00186330;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 4, HK_SHAPE_TYPE_CONVEX_WELDER);
    f.m_createFunc = hkSphereWelderSym_create_00188180;
    f.m_getPenetrationsFunc = hkSphereWelderSym_staticGetPenetrations_00187480;
    f.m_getClosestPointsFunc = hkSphereWelderSym_staticGetClosestPoints_00187500;
    f.m_linearCastFunc = hkSphereWelderSym_staticLinearCast_00187580;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, HK_SHAPE_TYPE_CONVEX_WELDER, 4);
}
