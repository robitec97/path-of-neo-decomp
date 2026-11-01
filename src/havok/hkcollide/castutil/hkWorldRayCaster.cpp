// hkWorldRayCaster.cpp - Havok library: the world's ray caster
// (0x00206C80-0x00206ECF).
//
// Library code reconstructed from the binary (no RTTI, no strings).
// hkWorld::castRay (0x001A6C20, Havok part 2) builds the caster on its stack
// (vftable 0x002B1E7C) and calls castRay (0x00206C80), which hands one ray to
// the broad phase's slot 12; the broad phase calls the caster's slot 1
// (0x00206D10) for every handle the ray reaches.
// hkdynamics.h declares the class with a partial layout; the full one is the
// view below. Names are hypotheses (Havok's names for these classes).
#include "havok/hkdynamics/hkdynamics.h"
#include "Matrix/Shared/havok/SX2CollisionMesh.h"

// The caster's layout: the world input and output, the two filter
// interfaces of the world's collision filter, and the shape ray input it
// builds per object.
struct hkWorldRayCasterView {
    const void* m_vftable;
    const hkWorldRayCastInput* m_input;     // 0x04
    const void* m_rayCollidableFilter;      // 0x08: the filter's +0x14 interface
    hkWorldRayCastOutput* m_result;         // 0x0C
    hkVector4 m_from;                       // 0x10: the shape ray, in the object's space
    hkVector4 m_to;                         // 0x20
    u32 m_filterInfo;                       // 0x30
    const void* m_rayShapeCollectionFilter; // 0x34: the filter's +0x10 interface, if enabled
};
PON_OFFSET(hkWorldRayCasterView, m_rayShapeCollectionFilter, 0x34);

// What the broad phase casts (0x20 bytes, built on the stack).
struct hkBroadPhaseCastRayInput {
    hkVector4 m_from;              // 0x00
    s32 m_numCasts;                // 0x10
    const hkVector4* m_toBase;     // 0x14
    s32 m_toStriding;              // 0x18
    const void* m_aabbCacheInfo;   // 0x1C
};
PON_SIZE(hkBroadPhaseCastRayInput, 0x20);

// The broad phase's ray cast (slot 12 of the 3-axis sweep, 0x0020AFD0).
class hkBroadPhaseRayCastInterface {
public:
    virtual void vf00();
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
    virtual void castRay(const hkBroadPhaseCastRayInput& input, void* collector, int collectorStriding) const;   // slot 12
};

// The interfaces of the world's collision filter (an hkCollisionFilter: its
// +0x10 / +0x14 bases), NULL kept.
static inline const void* hkFilterInterface(const void* filter, int offset) {
    return filter != NULL ? (const u8*)filter + offset : NULL;
}

// Casts one ray: the caster keeps the input, output and filter interfaces;
// the broad phase gets the ray (from, one destination, stride 16, the AABB
// cache) with the caster as collector.
// "bp": a broad phase whose fake slot 12 is stubbed (its input compared).
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,{0x40200100|0},int,0x40300100 ret=void
// PON_TEST: poke=0x40000100:0x4A420000 poke=0x4A420030:0x5C420030 poke=0x40100120:{0|1|0x101}
// PON_TEST: deref=0x5C420030:0:0x20
PON_FUNC(0x00206C80) void hkWorldRayCaster::castRay(const hkBroadPhase* broadPhase, const hkWorldRayCastInput& input,
                                                     const void* filter, int aabbCache, hkWorldRayCastOutput& output) {
    hkWorldRayCasterView* self = (hkWorldRayCasterView*)this;
    self->m_input = &input;
    self->m_result = &output;
    self->m_rayCollidableFilter = hkFilterInterface(filter, 0x14);
    if (input.m_enableShapeCollectionFilter)
        self->m_rayShapeCollectionFilter = hkFilterInterface(filter, 0x10);
    else
        self->m_rayShapeCollectionFilter = NULL;
    hkBroadPhaseCastRayInput ray;
    ray.m_from = input.m_from;
    ray.m_toBase = &input.m_to;
    ray.m_numCasts = 1;
    ray.m_toStriding = sizeof(hkVector4);
    ray.m_aabbCacheInfo = (const void*)aabbCache;
    ((const hkBroadPhaseRayCastInterface*)broadPhase)->castRay(ray, this, 0);
}

// The collidable owning a handle (NULL for none). The barriers keep clang from
// dropping MSVC's NULL test (the result is read and passed by reference).
static inline const hkCollidable* hkRayCasterCollidableOf(const void* handle) {
    __asm__("" : "+r"(handle));
    const hkCollidable* c = handle != NULL ? (const hkCollidable*)((const u8*)handle - 0x10) : NULL;
    __asm__("" : "+r"(c));
    return c;
}

// R^T * v for the rotation columns c (Havok's transpose by shuffles; rows
// x, y, z summed in that order).
static inline hkQuadReal hkRayCasterRotateInverse(const hkVector4* c, hkQuadReal v) {
    hkQuadReal rx, ry, rz;
    hkTranspose3(c[0].m_quad, c[1].m_quad, c[2].m_quad, rx, ry, rz);
    return rx * HK_SPLAT(v, 0) + ry * HK_SPLAT(v, 1) + rz * HK_SPLAT(v, 2);
}

// Slot 1 of the caster's vftable 0x002B1E7C, called by the broad phase's ray
// cast for each handle it reaches (thiscall: handle, cast index; the early-out
// hit fraction in ST0). hkdynamics.h declares it with one argument and no
// result, so it is defined under its own name (bound by address).
// The owner is skipped without a shape or when the filter rejects it; else
// the ray goes into the object's space (inverse of the motion's transform at
// +0x20), the shape casts it, and a hit records the collidable and turns the
// normal back into world space.
// "caster": inputs at 0x40000100 (two of 0x30 bytes), output at 0x40100100,
// the filter 0x4C100000 (fake slot 0, answers through 0x4C200000 = 1 /
// 0x4C200010 = 0); the collidable 0x4D000000 with the shape 0x4D100000 (fake
// slot 8) and its motion 0x4D200000 (rotation about z: cos 0.6 / sin 0.8,
// translation (10, -5, 2)). A NULL handle reads page 0 (shape NULL).
// PON_TEST: conv=thiscall args={0x4D000010|0x4D000010|0},{0|1} ret=float
// PON_TEST: poke=0x4F000104:0x40000100 poke=0x4F000108:0x4C100000 poke=0x4F00010C:0x40100100
// PON_TEST: poke=0x4C100000:0x4A430000 poke=0x4A430000:0x5C430000 poke=0x4C200000:1 poke=0x4C200010:0
// PON_TEST: stub=0x5C430000:{0x4C200000|0x4C200000|0x4C200010}
// PON_TEST: poke=0x4D000000:{0x4D100000|0x4D100000|0} poke=0x4D000008:0x4D200000
// PON_TEST: poke=0x4D100000:0x4A440000 poke=0x4A440020:0x5C440020
// PON_TEST: stub=0x5C440020:{0x4C200000|0x4C200010}
// PON_TEST: poke=0x4D200020:0x3F19999A poke=0x4D200024:0x3F4CCCCD poke=0x4D200028:0 poke=0x4D20002C:0
// PON_TEST: poke=0x4D200030:0xBF4CCCCD poke=0x4D200034:0x3F19999A poke=0x4D200038:0 poke=0x4D20003C:0
// PON_TEST: poke=0x4D200040:0 poke=0x4D200044:0 poke=0x4D200048:0x3F800000 poke=0x4D20004C:0
// PON_TEST: poke=0x4D200050:0x41200000 poke=0x4D200054:0xC0A00000 poke=0x4D200058:0x40000000 poke=0x4D20005C:0
// PON_TEST: poke=0x40000100:0x3F800000 poke=0x40000104:0x40000000 poke=0x40000108:0x40400000 poke=0x4000010C:0
// PON_TEST: poke=0x40000110:0x40E00000 poke=0x40000114:0xC0A00000 poke=0x40000118:0x3F000000 poke=0x4000011C:0
// PON_TEST: poke=0x40000124:0x1234 poke=0x40000130:0x3E800000 poke=0x40000134:0x41200000
// PON_TEST: poke=0x40000138:0xC0A00000 poke=0x4000013C:0 poke=0x40000140:0x40000000 poke=0x40000144:0x40400000
// PON_TEST: poke=0x40000148:0x40E00000 poke=0x4000014C:0 poke=0x40000154:0x5678
// PON_TEST: poke=0x40100100:0x3F19999A poke=0x40100104:0 poke=0x40100108:0x3F4CCCCD poke=0x4010010C:0
// PON_TEST: poke=0x40100114:{0x3F000000|0x3F800000} poke=0x00000000:0
PON_FUNC(0x00206D10) f32 __thiscall hkWorldRayCaster_addBroadPhaseHandle_00206D10(hkWorldRayCaster* caster,
                                                                                 const void* handle, int castIndex) {
    hkWorldRayCasterView* self = (hkWorldRayCasterView*)caster;
    const hkCollidable* collidable = hkRayCasterCollidableOf(handle);
    const hkShape* shape = collidable->m_shape;
    if (shape != NULL) {
        hkBool result;
        const hkWorldRayCastInput& input = self->m_input[castIndex];
        if (!((const hkRayCollidableFilter*)self->m_rayCollidableFilter)
                 ->isCollisionEnabled(&result, (const hkWorldRayCastInputView&)input, *collidable)
                 ->m_bool)
            return self->m_result->m_hitFraction;
        const hkVector4* t = (const hkVector4*)(collidable->m_motion + 0x20);
        self->m_from.m_quad = hkRayCasterRotateInverse(t, self->m_input[castIndex].m_from.m_quad - t[3].m_quad);
        self->m_to.m_quad = hkRayCasterRotateInverse(t, self->m_input[castIndex].m_to.m_quad - t[3].m_quad);
        self->m_filterInfo = (u32)self->m_input[castIndex].m_userData;
        hkWorldRayCastOutput* out = self->m_result;
        if (!shape->castRay(&result, *(const hkShapeRayCastInput*)&self->m_from, *(hkShapeRayCastOutput*)out)->m_bool)
            return self->m_result->m_hitFraction;
        self->m_result->m_rootCollidable = (void*)collidable;
        hkQuadReal n = self->m_result->m_normal.m_quad;
        self->m_result->m_normal.m_quad =
            t[0].m_quad * HK_SPLAT(n, 0) + t[1].m_quad * HK_SPLAT(n, 1) + t[2].m_quad * HK_SPLAT(n, 2);
    }
    return self->m_result->m_hitFraction;
}
