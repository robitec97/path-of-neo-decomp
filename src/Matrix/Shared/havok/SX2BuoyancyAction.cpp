// SX2BuoyancyAction.cpp - buoyancy of rigid bodies (0x000FB6FA-0x000FC686).
//
// No __FILE__ string: the file name follows the class (hypothesis). Bounds: its
// .rdata starts at the per-file FLT_EPSILON/FLT_MAX/pi copies (0x0029ED74),
// then the class's vftables and the integration constants (1/24, -1/12, -1/6,
// 1e-8, -1e-5, 0.025, -0.025, 0.992); .data holds the box's half-edge
// structure and corner signs (0x002D63B0-0x002D660F), .bss the integration
// state (0x0030BBE4-0x0030BC33). The code starts with out-of-line copies of
// hkRigidBody::setLinear/AngularVelocity and ends with applyAction; the next
// file (SX2CharacterController.cpp) starts at 0x000FC687. See
// SX2BuoyancyAction.h.
//
// SX2FlagMovedAction and SX2KeyframeBodyAction (other files) share this
// class's deleting destructor and its thunk (identical code folded).
#define HK_EMIT_BUOYANCY_COPIES   // hkRigidBody::setLinear/AngularVelocity
#include "Matrix/Shared/havok/SX2BuoyancyAction.h"

extern "C" double fabs(double x);   // 0x001F9F1B
extern "C" double sqrt(double x);   // 0x001F91A8 (result in ST0)

// ---- static data ------------------------------------------------------------------
// A box as half-edges: six faces of four edges. An edge ends at corner
// m_vertex; m_prev ends at its start corner; m_twin is the same edge in the
// neighbouring face.
struct SX2BoxHalfEdge {
    s32 m_visited;            // 0x00: number of the walk that last visited it
    s32 m_vertex;             // 0x04: corner index (end of the edge)
    SX2BoxHalfEdge* m_next;   // 0x08
    SX2BoxHalfEdge* m_prev;   // 0x0C
    SX2BoxHalfEdge* m_twin;   // 0x10
};
PON_SIZE(SX2BoxHalfEdge, 0x14);

PON_DATA(0x002D63B0) SX2BoxHalfEdge s_boxEdges[24] = {
    {0, 0, &s_boxEdges[1], &s_boxEdges[3], &s_boxEdges[12]},     // 0
    {0, 1, &s_boxEdges[2], &s_boxEdges[0], &s_boxEdges[8]},      // 1
    {0, 2, &s_boxEdges[3], &s_boxEdges[1], &s_boxEdges[20]},     // 2
    {0, 3, &s_boxEdges[0], &s_boxEdges[2], &s_boxEdges[16]},     // 3
    {0, 4, &s_boxEdges[5], &s_boxEdges[7], &s_boxEdges[14]},     // 4
    {0, 5, &s_boxEdges[6], &s_boxEdges[4], &s_boxEdges[18]},     // 5
    {0, 6, &s_boxEdges[7], &s_boxEdges[5], &s_boxEdges[22]},     // 6
    {0, 7, &s_boxEdges[4], &s_boxEdges[6], &s_boxEdges[10]},     // 7
    {0, 2, &s_boxEdges[9], &s_boxEdges[11], &s_boxEdges[1]},     // 8
    {0, 1, &s_boxEdges[10], &s_boxEdges[8], &s_boxEdges[15]},    // 9
    {0, 4, &s_boxEdges[11], &s_boxEdges[9], &s_boxEdges[7]},     // 10
    {0, 7, &s_boxEdges[8], &s_boxEdges[10], &s_boxEdges[21]},    // 11
    {0, 1, &s_boxEdges[13], &s_boxEdges[15], &s_boxEdges[0]},    // 12
    {0, 0, &s_boxEdges[14], &s_boxEdges[12], &s_boxEdges[19]},   // 13
    {0, 5, &s_boxEdges[15], &s_boxEdges[13], &s_boxEdges[4]},    // 14
    {0, 4, &s_boxEdges[12], &s_boxEdges[14], &s_boxEdges[9]},    // 15
    {0, 0, &s_boxEdges[17], &s_boxEdges[19], &s_boxEdges[3]},    // 16
    {0, 3, &s_boxEdges[18], &s_boxEdges[16], &s_boxEdges[23]},   // 17
    {0, 6, &s_boxEdges[19], &s_boxEdges[17], &s_boxEdges[5]},    // 18
    {0, 5, &s_boxEdges[16], &s_boxEdges[18], &s_boxEdges[13]},   // 19
    {0, 3, &s_boxEdges[21], &s_boxEdges[23], &s_boxEdges[2]},    // 20
    {0, 2, &s_boxEdges[22], &s_boxEdges[20], &s_boxEdges[11]},   // 21
    {0, 7, &s_boxEdges[23], &s_boxEdges[21], &s_boxEdges[6]},    // 22
    {0, 6, &s_boxEdges[20], &s_boxEdges[22], &s_boxEdges[17]},   // 23
};

// The corners of the box as signs of the half extents.
struct __attribute__((aligned(16))) SX2Float4 {
    f32 x, y, z, w;
};
PON_DATA(0x002D6590) SX2Float4 s_boxCornerSigns[8] = {
    {-1.0f, 1.0f, -1.0f, 0.0f}, {-1.0f, 1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 0.0f},
    {1.0f, 1.0f, -1.0f, 0.0f},  {-1.0f, -1.0f, 1.0f, 0.0f}, {-1.0f, -1.0f, -1.0f, 0.0f},
    {1.0f, -1.0f, -1.0f, 0.0f}, {1.0f, -1.0f, 1.0f, 0.0f},
};

// Integration state (.bss): the projection, face and volume integrals and the
// axes of the current face (C: the normal's largest component, A and B the
// next two).
PON_DATA(0x0030BBE4) f32 s_Faa;
PON_DATA(0x0030BBE8) f32 s_Paa;
PON_DATA(0x0030BBEC) s32 s_B;
PON_DATA(0x0030BBF0) f32 s_Fbb;
PON_DATA(0x0030BBF4) f32 s_T0;        // volume
PON_DATA(0x0030BBF8) f32 s_Pb;
PON_DATA(0x0030BBFC) f32 s_P1;
PON_DATA(0x0030BC00) f32 s_Fcc;
PON_DATA(0x0030BC04) f32 s_Fa;
PON_DATA(0x0030BC08) s32 s_C;
PON_DATA(0x0030BC0C) f32 s_Fc;
PON_DATA(0x0030BC10) f32 s_Pab;
PON_DATA(0x0030BC14) f32 s_Fb;
PON_DATA(0x0030BC18) f32 s_Pa;
PON_DATA(0x0030BC1C) f32 s_Pbb;
PON_DATA(0x0030BC20) s32 s_A;
PON_DATA(0x0030BC24) f32 s_T1[3];     // first moments
PON_DATA(0x0030BC30) s32 s_boxWalk;   // walk number for the edges' visit marks

// ---- vector helpers (SSE lane arithmetic, in the original's order) ---------------------
static inline hkQuadReal Splat(f32 x) {
    return (hkQuadReal){x, x, x, x};
}
// m = a * b; (m1 + m0) + m2.
static inline f32 Dot3(hkQuadReal a, hkQuadReal b) {
    hkQuadReal m = a * b;
    return m[2] + (m[1] + m[0]);
}
// e1 x e2 as (e1.yzx * e2.zxy) - (e1.zxy * e2.yzx); w = e1.w * e2.w - the same.
static inline hkQuadReal Cross(hkQuadReal e1, hkQuadReal e2) {
    hkQuadReal a = __builtin_shufflevector(e1, e1, 2, 0, 1, 3) * __builtin_shufflevector(e2, e2, 1, 2, 0, 3);
    hkQuadReal b = __builtin_shufflevector(e1, e1, 1, 2, 0, 3) * __builtin_shufflevector(e2, e2, 2, 0, 1, 3);
    return b - a;
}

// ---- test fixtures --------------------------------------------------------------
// "motion": the body (0x40100100) has a motion (0x40200100) with a real vftable
// (0x002B2620: getPointVelocity 0x001B38E0, applyForceAtPoint 0x001B4040,
// setLinear/AngularVelocity 0x001B38C0 / 0x001B38D0).
// PON_FIXTURE motion: poke=0x4010013C:0x40200100 poke=0x40200100:0x002B2620
// "shapes": a collection shape (0x40300100, vftable 0x002B1698) or a mesh shape
// (0x40400100, SX2CollisionMesh's vftable 0x0029F034); their virtual calls are
// stubbed.
// PON_FIXTURE shapes: poke=0x40300100:0x002B1698 poke=0x40400100:0x0029F034

// ---- out-of-line copies of hkRigidBody's inline velocity setters ---------------------------
// (called by SX2CharacterRigidBody, 0x0010AFEB / 0x0010BCE1; config/generated_functions.d)

// ---- SX2BuoyancyAction ----------------------------------------------------------------------
// Adds itself to the body's world (which keeps the reference) and measures the
// volume of the body's boxes: 8 * the product of the half extents of each
// child's AABB (in the inverse of its transform), or of the shape's AABB.
// PON_TEST: conv=thiscall args=0x40100100 ret=ptr seeds=96 use=shapes poke=0x40100108:0x40500100
// PON_TEST: poke=0x4F000100:0x0029ED98 poke=0x4F000104:{0x00010040|0x00020040}
// PON_TEST: poke=0x4010010C:{0x40300100|0x40400100} stub=0x0019C090:{10|10|3} stub=0x000FF9FF:{10|11}
// PON_TEST: stub=0x001B60E0:{0|1|-1} stub=0x0019C170:{1|2|-1|-1} stub=0x0019C1B0:0x40400100
// PON_TEST: out=0x0019C0E0:2@16:{0x3F800000|0x40400000} out=0x0019C0E0:2@20:{0x3F000000|0x41200001}
// PON_TEST: out=0x0019C0E0:2@24:{0x3E99999A|0x40000000} out=0x00199C10:2@16:{0x3F800000|0x3DCCCCCD}
// PON_TEST: out=0x00199C10:2@20:{0x40A00000|0x3F7FFFFF} out=0x00199C10:2@24:{0x3F000000|0x42C80001}
// PON_TEST: deref=0x0019C0E0:0:64 deref=0x00199C10:0:64
PON_FUNC(0x000FB71C) SX2BuoyancyAction::SX2BuoyancyAction(hkRigidBody* body) : hkUnaryAction(body) {
    m_body = body;
    body->m_world->addAction_001A8AE0(this);
    removeReference();
    hkShape* shape = m_body->m_collidable.m_shape;
    hkTransform transform;
    transform.m_rotation[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    transform.m_rotation[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    transform.m_rotation[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    transform.m_translation.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    transform.m_rotation[0].m_quad[0] = 1.0f;
    transform.m_rotation[1].m_quad[1] = 1.0f;
    transform.m_rotation[2].m_quad[2] = 1.0f;
    hkAabb aabb;
    f32 volume = 0.0f;
    f32 v;
    if (shape->getType() == 10) {
        hkShapeCollection* list = (hkShapeCollection*)shape;
        for (u32 key = list->getFirstKey(); key != (u32)-1; key = list->getNextKey(key)) {
            hkShape* child = list->getChildShape(key);
            transform.setInverse_001B67F0(*(const hkTransform*)((u8*)child + 0x10));
            child->getAabb(transform, 0.0f, aabb);
            volume = aabb.m_max.m_quad[2] * aabb.m_max.m_quad[1] * aabb.m_max.m_quad[0] * 8.0f + volume;
        }
        v = volume;
    } else {
        shape->getAabb(transform, 0.0f, aabb);
        v = aabb.m_max.m_quad[2] * aabb.m_max.m_quad[1] * aabb.m_max.m_quad[0] * 8.0f;
    }
    m_invVolume = 1.0f / v;
}

// The projection integrals of a polygon (Pa, Pb: first, Paa, Pab, Pbb: second
// order) over the edges (previous corner, corner), in the A/B plane.
// PON_TEST: conv=thiscall args={0|1|3|4|6},0x40000100 ret=void seeds=96
// PON_TEST: poke=0x0030BBEC:{0|1|2} poke=0x0030BC20:{1|2|0}
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF000000} poke=0x40000104:{0x40000000|0x3DCCCCCD} poke=0x40000108:{0xC0400000|0x3F7FFFFF}
// PON_TEST: poke=0x40000110:{0xBF800000|0x40490FDB} poke=0x40000114:{0x3F000000|0xC1200000} poke=0x40000118:{0x3EAAAAAB|0x42C80001}
// PON_TEST: poke=0x40000120:{0x3F800000|0x3F800001} poke=0x40000124:{0xBF800000|0x3A83126F} poke=0x40000128:{0x40400000|0xC0000000}
// PON_TEST: poke=0x40000130:{0x3F000000|0x7FC00000} poke=0x40000134:{0x3F000000|0xBDCCCCCD} poke=0x40000138:{0x3F000000|0x41000000}
// PON_TEST: poke=0x40000140:0x3E800000 poke=0x40000144:0xBE800000 poke=0x40000148:0x3E000000
// PON_TEST: poke=0x40000150:0xC0800000 poke=0x40000154:0x40800000 poke=0x40000158:0x3C23D70A
PON_FUNC(0x000FB8A5) void SX2BuoyancyAction::computeProjectionIntegrals(s32 count, const hkVector4* verts) {
    s_P1 = s_Pb = s_Paa = s_Pa = s_Pbb = s_Pab = 0.0f;
    for (s32 i = 0; i < count; i++) {
        s32 prev = i == 0 ? count - 1 : i - 1;
        f32 a1 = verts[i].m_quad[s_A];
        f32 a0 = verts[prev].m_quad[s_A];
        f32 b0 = verts[prev].m_quad[s_B];
        f32 b1 = verts[i].m_quad[s_B];
        f32 a0_2 = a0 * a0;
        f32 db = b1 - b0;
        f32 da = a1 - a0;
        f32 C1 = a1 + a0;
        s_P1 = C1 * db + s_P1;
        f32 Ca = C1 * a1 + a0_2;
        s_Pa = Ca * db + s_Pa;
        f32 b0_2 = b0 * b0;
        f32 a0_3 = a0_2 * a0;
        f32 Cb = (b1 + b0) * b1 + b0_2;
        f32 b0_3 = b0_2 * b0;
        f32 Caa = a0_3 + Ca * a1;
        f32 a1_2 = a1 * a1;
        f32 a1a0_2 = a1 * a0 * 2.0f;
        s_Pb = Cb * da + s_Pb;
        f32 Cbb = b0_3 + Cb * b1;
        s_Pbb = Cbb * da + s_Pbb;
        f32 Cab = (a0_2 * 3.0f + a1a0_2 + a1_2) * b0 + (a1_2 * 3.0f + a1a0_2 + a0_2) * b1;
        s_Pab = Cab * db + s_Pab;
        s_Paa = Caa * db + s_Paa;
    }
    s_P1 = s_P1 * 0.5f;
    s_Pa = s_Pa * (1.0f / 6.0f);
    s_Pb = s_Pb * (-1.0f / 6.0f);
    s_Paa = s_Paa * (1.0f / 12.0f);
    s_Pbb = s_Pbb * (-1.0f / 12.0f);
    s_Pab = s_Pab * (1.0f / 24.0f);
}

// The face integrals from the projection integrals; the plane is (normal,
// offset w) and C its dominant axis.
// PON_TEST: conv=thiscall args={0|3|4},0x40100100,0x40000100 ret=void seeds=96 execute=0x000FB8A5
// PON_TEST: poke=0x0030BBEC:{0|1|2} poke=0x0030BC20:{1|2|0} poke=0x0030BC08:{2|0|1}
// PON_TEST: poke=0x40100100:{0x3F13CD3A|0xBF800000|0x3E99999A} poke=0x40100104:{0x3F13CD3A|0|0x3F333333}
// PON_TEST: poke=0x40100108:{0x3F13CD3A|0x80000000|0xBF4CCCCD} poke=0x4010010C:{0x40000000|0xC1200000|0}
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF000000} poke=0x40000104:{0x40000000|0x3DCCCCCD} poke=0x40000108:{0xC0400000|0x3F7FFFFF}
// PON_TEST: poke=0x40000110:{0xBF800000|0x40490FDB} poke=0x40000114:{0x3F000000|0xC1200000} poke=0x40000118:{0x3EAAAAAB|0x42C80001}
// PON_TEST: poke=0x40000120:{0x3F800000|0x3F800001} poke=0x40000124:{0xBF800000|0x3A83126F} poke=0x40000128:{0x40400000|0xC0000000}
// PON_TEST: poke=0x40000130:0x3F000000 poke=0x40000134:0xBDCCCCCD poke=0x40000138:0x41000000
PON_FUNC(0x000FBB10) void SX2BuoyancyAction::computeFaceIntegrals(s32 count, const hkVector4* plane, const hkVector4* verts) {
    computeProjectionIntegrals(count, verts);
    const f32* n = (const f32*)plane;
    f32 w = n[3];
    f32 k1 = 1.0f / n[s_C];
    f32 Pb = s_Pb;
    f32 Pa = s_Pa;
    s_Fa = Pa * k1;
    s_Fb = Pb * k1;
    const f32* nA = &n[s_A];
    const f32* nB = &n[s_B];
    f32 P1 = s_P1;
    f32 k2 = k1 * k1;
    s_Fc = 0.0f - (((w * P1) + *nA * Pa) + *nB * Pb) * k2;
    f32 Paa = s_Paa;
    s_Faa = Paa * k1;
    f32 Pbb = s_Pbb;
    s_Fbb = Pbb * k1;
    f32 fcc = ((*nA * Pa + *nB * Pb) * 2.0f + w * P1) * n[3];
    fcc = fcc + (*nA * *nA) * Paa;
    fcc = fcc + (*nB * *nB) * Pbb;
    fcc = fcc + *nA * *nB * s_Pab * 2.0f;
    s_Fcc = fcc * (k2 * k1);
}
