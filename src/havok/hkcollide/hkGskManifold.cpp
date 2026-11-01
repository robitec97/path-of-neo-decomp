// hkGskManifold.cpp - Havok library (hkcollide): the contact point manifold of
// the GSK agents (0x0019CD50-0x0019D48F): up to four cached contact points
// per agent, kept in the bodies' spaces and re-validated every step.
//
// Callers: the GSK agent's processCollision (0x00192600, timer "LtGsk"; its
// points at agent+0x30, the count at +0x18) and 0x00188E30. No strings; the
// file and function names are hypotheses (from the caller's "Gsk" timers).
// Its .rdata is the 0.01 normal tolerance at 0x002B17F0.
//
// Float code: the vectors are SSE (dot products summed (y + x) + z); the
// comparisons are x87 on stored floats, except the replace radius squared,
// which stays unrounded on the x87 stack.
#include "havok/hkcollide/hkCollideMathUtil.h"

// 0.010000001f: two normals closer than this (squared) are the same contact.
extern const f32 g_hkGskNormalTolerance_002B17F0;
PON_REF(0x002B17F0, &g_hkGskNormalTolerance_002B17F0);

static inline u16 hkGskPointId(const hkGskManifoldPoint& p) {
    return *(const u16*)((const u8*)&p + 0x1C);
}

// ---- test fixtures ----------------------------------------------------------------
// "mgr": the contact manager (0x4C000000) with a stub vftable: slot 1
// addContactPoint (0x5B610004, ret 0x10), slot 2 removeContactPoint
// (0x5B610008, ret 4); config/stub_stack_bytes.d/hkGskManifold.tsv.
// PON_FIXTURE mgr: poke=0x4C000000:0x4C000100 poke=0x4C000104:0x5B610004 poke=0x4C000108:0x5B610008
// "pts": five cached points at 0x4D000000 (0x30 bytes each): positions near
// each other or apart, ids 0x3F000001.., normals equal or not.
// PON_FIXTURE pts: poke=0x4D000000:{0|0x3F800000|0x40000000} poke=0x4D000004:{0|0x3F800000} poke=0x4D000008:{0|0x3DCCCCCD}
// PON_FIXTURE pts: poke=0x4D00000C:{0x3F000000|0x3E800000} poke=0x4D00001C:0x3F000001 poke=0x4D000020:0 poke=0x4D000024:0x3F800000 poke=0x4D000028:0
// PON_FIXTURE pts: poke=0x4D000030:{0x3F800000|0|0xBF800000} poke=0x4D000034:{0|0x3F800000|0x3F000000} poke=0x4D000038:{0|0x40400000}
// PON_FIXTURE pts: poke=0x4D00003C:{0x3F000000|0x3F800000} poke=0x4D00004C:0x3F000002 poke=0x4D000050:{0|0x3DCCCCCD} poke=0x4D000054:0x3F800000 poke=0x4D000058:0
// PON_FIXTURE pts: poke=0x4D000060:{0x40000000|0x3F800000|0} poke=0x4D000064:{0x40000000|0|0x3F800000} poke=0x4D000068:{0|0x3F800000}
// PON_FIXTURE pts: poke=0x4D00006C:0x3E800000 poke=0x4D00007C:0x3F000003 poke=0x4D000080:0 poke=0x4D000084:{0x3F800000|0x3F7FFFFF} poke=0x4D000088:0
// PON_FIXTURE pts: poke=0x4D000090:{0|0x40400000|0x3F800000} poke=0x4D000094:{0x40000000|0x3F800000} poke=0x4D000098:{0|0x3F000000|0x7FC00000}
// PON_FIXTURE pts: poke=0x4D00009C:0x3F000000 poke=0x4D0000AC:0x3F000004 poke=0x4D0000B0:{0|0x3E000000} poke=0x4D0000B4:0x3F800000 poke=0x4D0000B8:0
// PON_FIXTURE pts: poke=0x4D0000C0:{0x3F800000|0x3F800001|0x40A00000} poke=0x4D0000C4:{0|0x3F800000} poke=0x4D0000C8:{0x3DCCCCCD|0}
// PON_FIXTURE pts: poke=0x4D0000CC:0x3F000000 poke=0x4D0000DC:0x3F000005 poke=0x4D0000E0:0 poke=0x4D0000E4:0x3F800000 poke=0x4D0000E8:0

// "bodies": transforms of A (motion 0x4B000000) and B (0x4B100000): rotations
// near identity with rounding entries, translations apart or together.
// PON_FIXTURE bodies: poke=0x40000108:0x4B000000 poke=0x40100108:0x4B100000
// PON_FIXTURE bodies: poke=0x4B000020:{0x3F800000|0x3F3504F3} poke=0x4B000024:{0|0x3F3504F3} poke=0x4B000028:0 poke=0x4B00002C:0
// PON_FIXTURE bodies: poke=0x4B000030:{0|0xBF3504F3} poke=0x4B000034:{0x3F800000|0x3F3504F3} poke=0x4B000038:0 poke=0x4B00003C:0
// PON_FIXTURE bodies: poke=0x4B000040:0 poke=0x4B000044:0 poke=0x4B000048:{0x3F800000|0x3F8CCCCD} poke=0x4B00004C:0
// PON_FIXTURE bodies: poke=0x4B000050:{0|0x3FC00000|0xC0400000} poke=0x4B000054:{0|0x3F8CCCCD} poke=0x4B000058:{0|0x3DCCCCCD} poke=0x4B00005C:{0|0x3F800000}
// PON_FIXTURE bodies: poke=0x4B100020:{0x3F800000|0x3F7FFFFF} poke=0x4B100024:0 poke=0x4B100028:{0|0x3E000000} poke=0x4B10002C:0
// PON_FIXTURE bodies: poke=0x4B100030:0 poke=0x4B100034:{0x3F800000|0xBF800000} poke=0x4B100038:0 poke=0x4B10003C:0
// PON_FIXTURE bodies: poke=0x4B100040:{0|0x3E000000} poke=0x4B100044:0 poke=0x4B100048:0x3F800000 poke=0x4B10004C:0
// PON_FIXTURE bodies: poke=0x4B100050:{0|0x3FC00000|0x3F800000} poke=0x4B100054:{0x3F800000|0xBF000000} poke=0x4B100058:{0|0x3DCCCCCD} poke=0x4B10005C:{0|0x40000000}
// "input": the tolerance (+8) and the tolerances block (+0xC: replace radius,
// drift).
// PON_FIXTURE input: poke=0x40200108:{0x3DCCCCCD|0x3F800000|0x40000000|0x7FC00000} poke=0x4020010C:0x4B400000
// PON_FIXTURE input: poke=0x4B400004:{0x3F000000|0x40000000|0|0x3FB504F3} poke=0x4B400008:{0x3E800000|0x3F800000|0x3DCCCCCD|0x40400000}
// "gsk": the GSK output (0x40300100): point on A near the cached ones, the
// distance, the weight, the point on B and a normal equal to the cached
// normals (0, 1, 0) or off by about the 0.1 tolerance; the count (0x40600100).
// PON_FIXTURE gsk: use=bodies use=input poke=0x40300110:{0|0x3F800000|0x3F800001|0x40400000} poke=0x40300114:{0|0x3F800000}
// PON_FIXTURE gsk: poke=0x40300118:{0|0x3DCCCCCD} poke=0x4030011C:{0|0x3F800000} poke=0x40300120:{0xBC23D70A|0x3F000000|0x3DCCCCCD}
// PON_FIXTURE gsk: poke=0x40300124:{0|0x3F000000|0x3F800000|0x3EAAAAAB} poke=0x40300130:{0|0x3F800000} poke=0x40300134:{0x3F000000|0}
// PON_FIXTURE gsk: poke=0x40300138:{0|0x3DCCCCCD} poke=0x4030013C:{0|0x3F800000} poke=0x40300140:{0|0x3DCCCCCD|0x3DCCCCCC}
// PON_FIXTURE gsk: poke=0x40300144:{0x3F800000|0x3F7EB852} poke=0x40300148:{0|0x3DCCCCCD} poke=0x4030014C:0
// PON_FIXTURE gsk: poke=0x40600100:{0|1|3|4|4|4}
// "proc": the result (0x40600100) with its contact point array (0x4E100000:
// data 0x4E200000, size, capacity and flags) and the count (0x40500100).
// PON_FIXTURE proc: use=bodies use=input poke=0x40600100:0x4E100000 poke=0x4E100000:0x4E200000 poke=0x4E100004:{0|2|3}
// PON_FIXTURE proc: poke=0x4E100008:{8|0x80000002|1|4} poke=0x40500100:{0|1|2|4|5}

// Removes every cached point (last first) from the contact manager.
// PON_TEST: args=0x4D000000,ptr,0x4C000000 ret=void use=mgr use=pts poke=0x40100100:{0|1|2|4|5}
PON_FUNC(0x0019CD50) void hkGskManifold_removeAllPoints(hkGskManifoldPoint* points, int* numPoints, hkContactMgr* mgr) {
    while (*numPoints != 0) {
        int n = *numPoints - 1;
        *numPoints = n;
        mgr->removeContactPoint(hkGskPointId(points[n]));
    }
}

// Five points (the four cached ones and a new one) reduced to four: keep the
// point farthest from the first, the point farthest from that, the point
// farthest from their line and the point farthest from that; the remaining
// one is removed from the contact manager and replaced by the last. Returns
// the new count (4). The bodies are not used.
// PON_TEST: args=0x4C200000,ptr,ptr,0x4C000000 ret=int use=mgr use=pts
// PON_TEST: poke=0x4C200000:0x4D000000 poke=0x4C200004:{0x4D000030|0x4D000060} poke=0x4C200008:{0x4D000060|0x4D000030}
// PON_TEST: poke=0x4C20000C:0x4D000090 poke=0x4C200010:{0x4D0000C0|0x4D000000}
PON_FUNC(0x0019CD90) int hkGskManifold_reduceToFour(hkGskManifoldPoint** points, const hkCdBody&, const hkCdBody&,
                                                    hkContactMgr* mgr) {
    u8 used[5];
    *(u32*)used = 0;
    used[4] = 0;
    int numPoints = 5;

    // The point farthest from point 0.
    int best = 0;
    f32 bestDist = 0.0f;
    for (int i = 0; i < 5; i++) {
        if (!used[i] && i != best) {
            f32 d = hkLengthSq3M(points[0]->m_pointA.m_quad - points[i]->m_pointA.m_quad);
            if (d > bestDist) {
                bestDist = d;
                best = i;
            }
        }
    }
    int first = best;
    used[first] = 1;

    // The point farthest from that.
    bestDist = 0.0f;
    for (int i = 0; i < 5; i++) {
        if (!used[i]) {
            f32 d = hkLengthSq3M(points[first]->m_pointA.m_quad - points[i]->m_pointA.m_quad);
            if (d > bestDist) {
                bestDist = d;
                best = i;
            }
        }
    }
    int second = best;
    used[second] = 1;

    // The point farthest from the line through both.
    hkQuadReal edge = points[first]->m_pointA.m_quad - points[second]->m_pointA.m_quad;
    bestDist = 0.0f;
    for (int i = 0; i < 5; i++) {
        if (!used[i]) {
            hkQuadReal c = hkCrossM(points[second]->m_pointA.m_quad - points[i]->m_pointA.m_quad, edge);
            f32 d = hkLengthSq3M(c);
            if (d > bestDist) {
                bestDist = d;
                best = i;
            }
        }
    }
    int third = best;
    used[third] = 1;

    // The point farthest from the third.
    bestDist = 0.0f;
    for (int i = 0; i < 5; i++) {
        if (!used[i]) {
            f32 d = hkLengthSq3M(points[third]->m_pointA.m_quad - points[i]->m_pointA.m_quad);
            if (d > bestDist) {
                bestDist = d;
                best = i;
            }
        }
    }
    used[best] = 1;

    // Remove the rest: the last point moves into the freed slot.
    hkGskManifoldPoint** last = &points[4];
    for (int i = 0; i < numPoints;) {
        if (used[i]) {
            i++;
            continue;
        }
        mgr->removeContactPoint(hkGskPointId(*points[i]));
        *points[i] = **last;
        used[i] = used[numPoints - 1];
        numPoints--;
        last--;
    }
    return numPoints;
}

// Adds the GSK result as a contact point: a cached point within the replace
// radius with (nearly) the same normal is replaced in place (keeping its id);
// otherwise the point gets a contact point id from the manager and is cached
// (a fifth point reduces the manifold to four).
// PON_TEST: args=ptr,ptr,ptr,ptr,0x4C000000,0x4D000000,ptr ret=void use=mgr use=pts use=gsk
// PON_TEST: stub=0x5B610004:{0|7|0xFFFF|0x12345} execute=0x001B69D0 shallow=0x0019CD90
// PON_TEST: deref=0x5B610004:3:32
PON_FUNC(0x0019CFF0) void hkGskManifold_addPoint(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                                 const hkGskOutput& output, hkContactMgr* mgr,
                                                 hkGskManifoldPoint* points, int* numPoints) {
    x87 bestDist = (x87)hkInputTolerances(input)->m_replaceRadius * hkInputTolerances(input)->m_replaceRadius;
    int found = -1;
    int i = 0;
    int n = *numPoints;
    hkGskManifoldPoint* slot;
    hkGskManifoldPoint spare;
    if (n > 0) {
        hkQuadReal pointA = output.m_pointA.m_quad;
        for (; i < n; i++) {
            f32 d = hkLengthSq3M(points[i].m_pointA.m_quad - pointA);
            if ((x87)d < bestDist) {
                f32 dn = hkLengthSq3M(points[i].m_normal.m_quad - output.m_normal.m_quad);
                if (dn < g_hkGskNormalTolerance_002B17F0) {
                    bestDist = d;
                    found = i;
                }
            }
        }
        if (found >= 0) {
            hkGskManifoldPoint& p = points[found];
            f32 id = p.m_pointB.m_quad[3];
            p.m_pointA.m_quad = pointA;
            p.m_pointB = output.m_pointB;
            p.m_normal = output.m_normal;
            p.m_normal.m_quad[3] = output.m_distance;
            p.m_pointB.m_quad[3] = id;
            p.m_pointA.m_quad[3] = output.m_weight;
            return;
        }
        if (i >= 4) {
            slot = &spare;
            goto fill;
        }
    }
    slot = &points[i];
fill:
    slot->m_pointA = output.m_pointA;
    slot->m_pointB = output.m_pointB;
    slot->m_normal = output.m_normal;
    slot->m_pointA.m_quad[3] = output.m_weight;
    slot->m_normal.m_quad[3] = output.m_distance;
    {
        hkVector4 worldA, worldB;
        const hkTransform& ta = bodyA.getTransform();
        const hkTransform& tb = bodyB.getTransform();
        worldA.setTransformedPos_001B69D0(ta, slot->m_pointA);
        worldB.setTransformedPos_001B69D0(tb, slot->m_pointB);

        hkProcessCdPoint point;
        hkQuadReal t = hkQuadSplat(output.m_weight);
        point.m_contact.m_position.m_quad = (g_hkQuadOne_002B09F0.m_quad - t) * worldB.m_quad + t * worldA.m_quad;
        point.m_contact.m_position.m_quad[3] = slot->m_normal.m_quad[3];
        point.m_contact.m_separatingNormal = slot->m_normal;
        u16 id = mgr->addContactPoint(bodyA, bodyB, input, point);
        if (id != HK_INVALID_CONTACT_POINT) {
            *(u32*)((u8*)slot + 0x1C) = id | 0x3F000000;
            int count = *numPoints + 1;
            *numPoints = count;
            if (count > 4) {
                hkGskManifoldPoint* all[5];
                all[0] = points;
                all[1] = points + 1;
                all[2] = points + 2;
                all[4] = slot;
                all[3] = points + 3;
                *numPoints = hkGskManifold_reduceToFour(all, bodyA, bodyB, mgr);
            }
        }
    }
}

// Re-validates the cached points and appends them to the result: a point is
// kept while its distance along the normal is below the tolerance and above
// minDistance and its lateral drift stays within the tolerances' limit;
// otherwise it is removed from the manager (the last point takes its place).
// PON_TEST: args=ptr,ptr,ptr,{0xBF800000|0|0xC2C80000|0x7FC00000},0x4D000000,ptr,ptr,0x4C000000 ret=void
// PON_TEST: use=mgr use=pts use=proc
PON_FUNC(0x0019D230) void hkGskManifold_processPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                      const hkCollisionInput& input, f32 minDistance,
                                                      hkGskManifoldPoint* points, int* numPoints,
                                                      hkProcessCollisionOutput& result, hkContactMgr* mgr) {
    const hkCollisionTolerances* tol = hkInputTolerances(input);
    f32 maxDrift2 = (f32)((x87)tol->m_maxDrift * tol->m_maxDrift);
    hkArray<hkProcessCdPoint>* out = result.m_contactPoints;
    int oldSize = out->m_size;
    int newSize = *numPoints + oldSize;
    int capacity = out->m_capacityAndFlags & 0x7FFFFFFF;
    if (capacity < newSize) {
        int c = capacity * 2;
        if (newSize >= c)
            c = newSize;
        hkArrayUtil::reserve(out, c, 0x30);
    }
    out->m_size = newSize;
    hkProcessCdPoint* dst = out->m_data + oldSize;
    int i = 0;
    while (i < *numPoints) {
        hkGskManifoldPoint& p = points[i];
        hkQuadReal worldA = hkTransformPosM(bodyA.getTransform(), p.m_pointA.m_quad);
        hkQuadReal worldB = hkTransformPosM(bodyB.getTransform(), p.m_pointB.m_quad);
        hkQuadReal normal = p.m_normal.m_quad;
        f32 dist = hkDot3M(worldA - worldB, normal);
        hkQuadReal onB = worldB + hkQuadSplat(dist) * normal;
        f32 drift = hkLengthSq3M(worldA - onB);
        if (dist < input.m_tolerance && dist > minDistance && drift < maxDrift2) {
            hkQuadReal t = hkQuadSplat(p.m_pointA.m_quad[3]);
            dst->m_contact.m_position.m_quad = (g_hkQuadOne_002B09F0.m_quad - t) * worldB + t * worldA;
            dst->m_contact.m_separatingNormal = p.m_normal;
            dst->m_contact.m_position.m_quad[3] = dist;
            dst->m_contactPointId = hkGskPointId(p);
            i++;
            dst++;
        } else {
            mgr->removeContactPoint(hkGskPointId(p));
            int n = *numPoints - 1;
            *numPoints = n;
            p = points[n];
            result.m_contactPoints->m_size--;
        }
    }
}
