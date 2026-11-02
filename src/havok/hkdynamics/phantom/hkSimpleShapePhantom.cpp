// hkSimpleShapePhantom.cpp - Havok dynamics library: the simple shape phantom
// and hkShapePhantom's code (0x001AC3D0-0x001ACC9F).
//
// One object whose code holds, in order: the out-of-line ~hkShapePhantom, the
// folded `return 1` (the simple phantom's type), the linear cast input's
// setPathAndTolerance (inline, emitted here), the simple phantom's methods,
// constructor and destructors, then hkShapePhantom's (hkTransform's
// isApproximatelyEqual, the cinfo, transform and AABB methods, the deleting
// destructor, the constructor), then the simple phantom's class functions.
// Its .rdata interleaves the same way: hkSimpleShapePhantom's vftable
// (0x002B20D0), hkShapePhantom's (0x002B2110), then the simple phantom's cinfo
// function table (0x002B2148) and name "hkSimpleShapePhantom" (0x002B215C).
// hkCachingShapePhantom's object follows (0x001ACCA0).
// Declarations: phantom/hkPhantom.h.
#include "havok/hkdynamics/phantom/hkPhantom.h"

// ---- fixtures ------------------------------------------------------------------------------------
// "mem": the memory manager (the pool's vftable: real slot addresses).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "world": the phantom's world 0x40000100 with its collision input 0x40100100
// (dispatcher 0x40200100, tolerance 0.25 or 0.1) and the phantom's shape
// 0x40300100 (the box shape's vftable 0x002B1610: getType 0x0019AD30, getAabb
// 0x0019AE20).
// PON_FIXTURE world: poke=0x4F000108:0x40000100 poke=0x400001CC:0x40100100 poke=0x400001C8:0x40200100
// PON_FIXTURE world: poke=0x40100100:0x40200100 poke=0x40100104:0x12345 poke=0x40100108:{0x3E800000|0x3DCCCCCD}
// PON_FIXTURE world: poke=0x4010010C:0x40180100 poke=0x4F00010C:0x40300100 poke=0x40300100:0x002B1610
// PON_FIXTURE world: poke=0x40300106:{1|2|3}
// "ovl": up to three overlapping collidables 0x40500100 / 200 / 300 (their
// shapes 0x40600100 / 200 / 300 with the sphere shape's vftable 0x002B14C8,
// getType 0x0019A9D0, stubbed to 4); the phantom's cached shape type is 1 or 6,
// so the dispatcher entries used are [1][4] and [6][4] (the tests poke them).
// PON_FIXTURE ovl: poke=0x4F0001C0:0x40400100 poke=0x4F0001C4:{0|1|2|3} poke=0x4F0001C8:{3|4|0x80000003|0x80000008}
// PON_FIXTURE ovl: poke=0x40400100:0x40500100 poke=0x40400104:0x40500200 poke=0x40400108:0x40500300
// PON_FIXTURE ovl: poke=0x40500100:0x40600100 poke=0x40500200:0x40600200 poke=0x40500300:{0x40600300|0}
// PON_FIXTURE ovl: poke=0x40600100:0x002B14C8 poke=0x40600200:0x002B14C8 poke=0x40600300:0x002B14C8
// PON_FIXTURE ovl: poke=0x4F000154:{1|6} stub=0x0019A9D0:4
// "lis": up to three overlap listeners (some NULL) with SX2BroadPhaseBorder's
// hkPhantomOverlapListener vftable 0x0029ED58 (slot 1: the folded `ret 4`
// 0x0016F10B).
// PON_FIXTURE lis: poke=0x4F00013C:0x40700100 poke=0x4F000140:{0|1|2|3}
// PON_FIXTURE lis: poke=0x40700100:{0x40800100|0} poke=0x40700104:0x40800200 poke=0x40700108:{0|0x40800300}
// PON_FIXTURE lis: poke=0x40800100:0x0029ED58 poke=0x40800200:0x0029ED58 poke=0x40800300:0x0029ED58

// ---- hkShapePhantom's destructor ---------------------------------------------------------------
// The out-of-line copy of the inline (empty) ~hkShapePhantom: a jump to
// ~hkPhantom. Called by hkShapePhantom's deleting destructor 0x001ACAF0 (and
// two unwind funclets).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001AC3D0) void __thiscall hkShapePhantom_destruct_001AC3D0(hkShapePhantom* phantom) {
    phantom->hkPhantom::~hkPhantom();
}

// Slot 5: HK_PHANTOM_SIMPLE_SHAPE. The linker folded every `return 1`
// function into this one (hkConvexShape's slot 5 and other library code call
// or reference it too).
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x001AC3E0) s32 hkSimpleShapePhantom::getType() {
    return HK_PHANTOM_SIMPLE_SHAPE;
}

// The cast path, its length (sqrt(z^2 + (y^2 + x^2)), sqrtss) and the
// tolerance. Paths: (1, 2, 0.1); three whose length depends on the order of
// the sums (x^2 + (y^2 + z^2) rounds differently); (NaN, 0, 3); (FLT_MAX, 1, 0).
// PON_TEST: conv=thiscall args={0x40000100|0x40000200|0x40000300|0x40000400|0x40000500|0x40000600},{0x3F800000|0x7FC00000|0} ret=void
// PON_TEST: poke=0x40000100:0x3F800000 poke=0x40000104:0x40000000 poke=0x40000108:0x3DCCCCCD poke=0x4000010C:0
// PON_TEST: poke=0x40000200:0xC09CC17E poke=0x40000204:0xBDBAFA95 poke=0x40000208:0xBF814D89 poke=0x4000020C:0x3F800000
// PON_TEST: poke=0x40000300:0x408DC91E poke=0x40000304:0xC0AD9799 poke=0x40000308:0x410E7C93 poke=0x4000030C:0
// PON_TEST: poke=0x40000400:0x3DD86CE0 poke=0x40000404:0x3FE3D885 poke=0x40000408:0xC114F3A5 poke=0x4000040C:0
// PON_TEST: poke=0x40000500:0x7FC00000 poke=0x40000504:0 poke=0x40000508:0x40400000 poke=0x4000050C:0
// PON_TEST: poke=0x40000600:0x7F7FFFFF poke=0x40000604:0x3F800000 poke=0x40000608:0 poke=0x4000060C:0
PON_FUNC(0x001AC3F0) void hkLinearCastCollisionInput::setPathAndTolerance(const hkVector4& path, f32 tolerance) {
    m_path = path;
    hkQuadReal p = path.m_quad;
    hkQuadReal sq = p * p;
    f32 len2 = sq[2] + (sq[1] + sq[0]);
    m_cachedPathLength = __builtin_ia32_sqrtss((hkQuadReal){len2, 0.0f, 0.0f, 0.0f})[0];
    m_tolerance = tolerance;
}

// ---- hkSimpleShapePhantom ----------------------------------------------------------------------------
// Slot 13: a new shape (it gains a reference, the old one loses one; its type
// is cached); in a world, the broad phase follows its AABB.
// The new shape 0x40900100 (the box shape's vftable).
// PON_TEST: conv=thiscall args=0x40900100 ret=void use=world use=mem poke=0x40900100:0x002B1610
// PON_TEST: poke=0x40900106:{1|7} poke=0x4F000108:{0x40000100|0x40000100|0} stub=0x0019AD30:{6|1|4}
PON_FUNC(0x001AC460) void hkSimpleShapePhantom::setShape(hkShape* shape) {
    shape->addReference();
    shapeType() = shape->getType();
    m_collidable.m_shape->removeReference();
    m_collidable.m_shape = shape;
    if (m_world != NULL) {
        hkAabb aabb;
        shape->getAabb(m_transform, m_world->m_collisionInput->m_tolerance, aabb);
        updateBroadPhase(aabb);
    }
}

// Slot 10: the phantom moves to `position`; its AABB (widened by the start
// point tolerance) grows by the path to input.m_to and goes to the broad
// phase; then the phantom's shape is cast along the path against every
// overlapping collidable (last first) with the dispatcher's linear cast
// function for the two shape types. The cast input copies the world's
// collision input, then the path and the start point tolerance
// (setPathAndTolerance, executed) and the maximum extra penetration.
// The input 0x40A00100: the target (paths with positive / negative / zero /
// NaN lanes), the penetration and tolerance. The dispatcher's linear cast
// entries [1][4] / [6][4] hold the iterative cast 0x0019E350 (cdecl). The
// AABB comes from getAabb's stub (out=), so the box sums round.
// PON_FIXTURE cast: poke=0x40A00100:{0x40A00000|0xC0A00000|0x3F800000|0x7FC00000} poke=0x40A00104:{0x3F800000|0x40000000|0xBF800000}
// PON_FIXTURE cast: poke=0x40A00108:{0x3DCCCCCD|0xC1200000|0x40400000} poke=0x40A0010C:{0x3F800000|0}
// PON_FIXTURE cast: poke=0x40A00110:{0x3C23D70A|0} poke=0x40A00114:{0x3E4CCCCD|0x3A83126F|0x7FC00000}
// PON_FIXTURE cast: poke=0x40B00100:{0x3F800000|0x40400000|0x3F800000} poke=0x40B00104:{0x40000000|0xBF800000}
// PON_FIXTURE cast: poke=0x40B00108:{0x3DCCCCCD|0x41200000} poke=0x40B0010C:{0|0x3F800000}
// PON_FIXTURE cast: out=0x0019AE20:2@0:{0x3F800000|0xC0000000} out=0x0019AE20:2@4:{0x3DCCCCCD|0x40000000}
// PON_FIXTURE cast: out=0x0019AE20:2@8:{0x4CBEBC20|0x3F800000} out=0x0019AE20:2@0xC:{0|0x3F800000}
// PON_FIXTURE cast: out=0x0019AE20:2@0x10:{0x40000000|0x33D6BF95} out=0x0019AE20:2@0x14:{0x40400000|0x3DCCCCCD}
// PON_FIXTURE cast: out=0x0019AE20:2@0x18:{0x40800000|0xC0400000} out=0x0019AE20:2@0x1C:{0|0x3F800000}
// PON_FIXTURE cast: deref=0x001AC2A0:0:32 poke=0x4020331C:0x0019E350 poke=0x4020359C:0x0019E350
// PON_TEST: conv=thiscall args=0x40B00100,0x40A00100,0x40C00100,{0|0x40D00100} ret=void use=world use=ovl use=cast
// PON_TEST: execute=0x001AC3F0 deref=0x0019E350:2:0x28
PON_FUNC(0x001AC4D0) void hkSimpleShapePhantom::setPositionAndLinearCast(const hkVector4& position,
                                                                          const hkLinearCastInput& input,
                                                                          hkCdPointCollector& castCollector,
                                                                          hkCdPointCollector* startCollector) {
    m_transform.m_translation = position;
    hkAabb aabb;
    m_collidable.m_shape->getAabb(m_transform,
                                  (f32)((x87)m_world->m_collisionInput->m_tolerance + input.m_startPointTolerance), aabb);
    hkVector4 path;
    path.m_quad = input.m_to.m_quad - position.m_quad;
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    aabb.m_min.m_quad = aabb.m_min.m_quad + __builtin_ia32_minps(zero, path.m_quad);
    aabb.m_max.m_quad = aabb.m_max.m_quad + __builtin_ia32_maxps(zero, path.m_quad);
    updateBroadPhase(aabb);

    hkLinearCastCollisionInput castInput;
    castInput.m_maxExtraPenetration = 0x1p-23f;   // FLT_EPSILON (the inline constructor)
    const u32* collisionInput = (const u32*)m_world->m_collisionInput;
    ((u32*)&castInput)[0] = collisionInput[0];
    ((u32*)&castInput)[1] = collisionInput[1];
    ((u32*)&castInput)[2] = collisionInput[2];
    ((u32*)&castInput)[3] = collisionInput[3];
    castInput.setPathAndTolerance(path, input.m_startPointTolerance);
    castInput.m_maxExtraPenetration = input.m_maxExtraPenetration;

    hkCollisionDispatcher* dispatcher = m_world->m_collisionDispatcher;
    for (int i = m_overlappingCollidables.m_size - 1; i >= 0; i--) {
        hkCollidable** slot = &m_overlappingCollidables.m_data[i];
        s32 typeB = (*slot)->m_shape->getType();
        (&dispatcher->m_linearCastFuncs[0][0])[(shapeType() << 5) + typeB](
            hkBody(m_collidable), hkBody(**slot), *(const hkCollisionInput*)&castInput, castCollector, startCollector);
    }
}

// Slot 11: the closest points to every overlapping collidable (last first),
// with the dispatcher's function for the two shape types (entries [1][4] /
// [6][4]: the capsule-capsule function 0x0018EE80, cdecl).
// PON_TEST: conv=thiscall args=0x40C00100 ret=void use=world use=ovl
// PON_TEST: poke=0x4020231C:0x0018EE80 poke=0x4020259C:0x0018EE80
PON_FUNC(0x001AC600) void hkSimpleShapePhantom::getClosestPoints(hkCdPointCollector& collector) {
    const hkProcessCollisionInput* input = m_world->m_collisionInput;
    hkCollisionDispatcher* dispatcher = hkInputDispatcher(input);
    for (int i = m_overlappingCollidables.m_size - 1; i >= 0; i--) {
        hkCollidable** slot = &m_overlappingCollidables.m_data[i];
        s32 typeB = (*slot)->m_shape->getType();
        (&dispatcher->m_getClosestPointsFuncs[0][0])[(shapeType() << 5) + typeB](hkBody(m_collidable), hkBody(**slot),
                                                                                 *input, collector);
    }
}

// Slot 12: the penetrating pairs, the same way (0x0018F260).
// PON_TEST: conv=thiscall args=0x40C00100 ret=void use=world use=ovl
// PON_TEST: poke=0x4020131C:0x0018F260 poke=0x4020159C:0x0018F260
PON_FUNC(0x001AC670) void hkSimpleShapePhantom::getPenetrations(hkCdBodyPairCollector& collector) {
    const hkProcessCollisionInput* input = m_world->m_collisionInput;
    hkCollisionDispatcher* dispatcher = hkInputDispatcher(input);
    for (int i = m_overlappingCollidables.m_size - 1; i >= 0; i--) {
        hkCollidable** slot = &m_overlappingCollidables.m_data[i];
        s32 typeB = (*slot)->m_shape->getType();
        (&dispatcher->m_getPenetrationsFuncs[0][0])[(shapeType() << 5) + typeB](hkBody(m_collidable), hkBody(**slot),
                                                                                *input, collector);
    }
}

// Slot 8 (collidables without a shape are ignored): found (searching from
// the end), the listeners hear of it through the out-of-line copy and the last
// entry takes its place; not found, they hear of it inline.
// PON_TEST: conv=thiscall args={0x40500100|0x40500200|0x40500300|0x40500400} ret=void use=ovl use=lis
// PON_TEST: poke=0x40500400:{0x40600100|0} deref=0x0016F10B:0:9
PON_FUNC(0x001AC6E0) void hkSimpleShapePhantom::removeOverlappingCollidable(hkCollidable* collidable) {
    if (collidable->m_shape != NULL) {
        for (int i = m_overlappingCollidables.m_size - 1; i >= 0; i--) {
            if (m_overlappingCollidables.m_data[i] == collidable) {
                fireCollidableRemoved(collidable, hkBool(true));
                hkArray_removeAt(m_overlappingCollidables, i);
                return;
            }
        }
        hkFireCollidableRemoved(this, collidable, hkBool(false));
    }
}

// Slot 7 (collidables without a shape are ignored): when the flag (a byte) is
// set, the collidable may be in the list already; it is added unless it is or
// a listener rejects it.
// PON_TEST: conv=thiscall args={0x40500100|0x40500200|0x40500300|0x40500400},{0|1|0x7F01|0x100} ret=void
// PON_TEST: use=ovl use=mem poke=0x40500400:{0x40600100|0} stub=0x001ABBC0:{0|0|1|0|0|2}
PON_FUNC(0x001AC770) void hkSimpleShapePhantom::addOverlappingCollidable(hkCollidable* collidable, int a2) {
    if (collidable->m_shape != NULL) {
        hkBool found(false);
        if ((u8)a2 != 0) {
            for (int i = 0; i < m_overlappingCollidables.m_size; i++) {
                if (m_overlappingCollidables.m_data[i] == collidable) {
                    found.m_bool = true;
                    break;
                }
            }
        }
        if (fireCollidableAdded(collidable, found) == 0 && !found.m_bool)
            hkArray_pushBack(m_overlappingCollidables, collidable);
    }
}

// The shape phantom, then an empty overlap list.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001AC810) hkSimpleShapePhantom::hkSimpleShapePhantom(const hkShapePhantomCinfo* info) : hkShapePhantom(info) {
    hkArray_init(m_overlappingCollidables);
}

// Frees the overlap list; ~hkShapePhantom is inline (no vftable store), so
// ~hkPhantom follows directly.
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F0001C0:0x40200100 poke=0x4F0001C8:{0|4|0x80000004|0x7FFFFFFF}
PON_FUNC(0x001AC850) hkSimpleShapePhantom::~hkSimpleShapePhantom() {
    hkArray_free(m_overlappingCollidables);
}

// 0x001AC8D0 is the scalar deleting destructor (memory class 0x2C;
// config/generated_functions.d).

// ---- hkShapePhantom -------------------------------------------------------------------------------
// hkTransform::isApproximatelyEqual (inline, emitted here): the rotations
// (hkMatrix3's test) and the translations' x, y, z within epsilon (a NaN
// difference counts as equal: the test is epsilon < |difference|).
// The rotation test's verdict is read through the pointer it returns (its
// stub: a byte 0 / 1 at 0x40F00100 / 0x40F00200).
// PON_TEST: conv=thiscall args=ptr,ptr,{0x38D1B717|0x3F000000|0|0x7FC00000} ret=ptr
// PON_TEST: stub=0x001B6D10:{0x40F00100|0x40F00200|0x40F00200} poke=0x40F00100:0 poke=0x40F00200:1
// PON_TEST: poke=0x4F000130:{0x3F800000|0x3FC00000|0x7FC00000}
// PON_TEST: poke=0x40100130:{0x3F800000|0x3F800000|0x3F800000|0x40000000} poke=0x4F000134:{0x40000000|0}
// PON_TEST: poke=0x40100134:{0x40000000|0x3E000000} poke=0x4F000138:{0x40400000|0x40400001}
// PON_TEST: poke=0x40100138:0x40400000 poke=0x4F00013C:{0|0x41200000} poke=0x4010013C:0
PON_FUNC(0x001AC900) hkBool* hkTransform::isApproximatelyEqual(hkBool* result, const hkTransform& t, f32 epsilon) const {
    hkBool rotationEqual;
    if (((const hkMatrix3*)m_rotation)->isApproximatelyEqual(&rotationEqual, *(const hkMatrix3*)t.m_rotation, epsilon)->m_bool) {
        hkQuadReal diff = hkQuadAbs(m_translation.m_quad - t.m_translation.m_quad);
        if ((hkQuadSignMask((hkQuadReal)(hkQuadSplat(epsilon) < diff)) & 7) == 0) {
            result->m_bool = true;
            return result;
        }
    }
    result->m_bool = false;
    return result;
}

// The world object's info, then the transform.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AC980) void hkShapePhantom::getCinfo(hkShapePhantomCinfo& info) const {
    hkWorldObject::getCinfo((hkWorldObjectCinfo&)info);
    info.m_transform = m_transform;
}

// A new transform; the broad phase follows the shape's AABB under it (the
// argument's address is what getAabb gets). The world is not tested here.
// PON_TEST: conv=thiscall args=ptr ret=void use=world deref=0x001AC2A0:0:32
// PON_TEST: out=0x0019AE20:2@0:{0x3F800000|0xC0000000} out=0x0019AE20:2@0x10:{0x40000000|0x41200000}
PON_FUNC(0x001AC9C0) void hkShapePhantom::setTransform(const hkTransform& transform) {
    m_transform = transform;
    hkAabb aabb;
    m_collidable.m_shape->getAabb(transform, m_world->m_collisionInput->m_tolerance, aabb);
    updateBroadPhase(aabb);
}

// A new position (the translation only); the broad phase follows.
// PON_TEST: conv=thiscall args=ptr ret=void use=world deref=0x001AC2A0:0:32
// PON_TEST: out=0x0019AE20:2@0:{0x3F800000|0xC0000000} out=0x0019AE20:2@0x10:{0x40000000|0x41200000}
PON_FUNC(0x001ACA30) void hkShapePhantom::setPosition(const hkVector4& position) {
    m_transform.m_translation = position;
    hkAabb aabb;
    m_collidable.m_shape->getAabb(m_transform, m_world->m_collisionInput->m_tolerance, aabb);
    updateBroadPhase(aabb);
}

// Slot 6: the shape's AABB under the transform, widened by the world's
// collision tolerance.
// PON_TEST: conv=thiscall args=ptr ret=void use=world
PON_FUNC(0x001ACA80) void hkShapePhantom::calcAabb(hkAabb& aabb) {
    m_collidable.m_shape->getAabb(m_transform, m_world->m_collisionInput->m_tolerance, aabb);
}

// The world object's info, then the transform unless it is within 1e-4 of
// the current one.
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x001AC900:{0x40F00100|0x40F00200} poke=0x40F00100:0 poke=0x40F00200:1
PON_FUNC(0x001ACAB0) void hkShapePhantom::updateFromCinfo(const hkShapePhantomCinfo& info) {
    setFromCinfo((const hkWorldObjectCinfo&)info);
    hkBool equal;
    if (!info.m_transform.isApproximatelyEqual(&equal, m_transform, 1e-4f)->m_bool)
        setTransform(info.m_transform);
}

// hkShapePhantom's scalar deleting destructor (vftable 0x002B2110 slot 0;
// only an object under construction or destruction has that vftable): the
// out-of-line destructor copy 0x001AC3D0, then the phantom operator delete
// (memory class 0x2C). Written out: clang's would inline the empty
// destructor.
// PON_TEST: conv=thiscall args={0|1} ret=ptr use=mem poke=0x4F000104:{0xD0|0xC0}
PON_FUNC(0x001ACAF0) hkShapePhantom* __thiscall hkShapePhantom_deletingDtor_001ACAF0(hkShapePhantom* phantom,
                                                                                     u32 flags) {
    hkShapePhantom_destruct_001AC3D0(phantom);
    if (flags & 1)
        hkShapePhantom::operator delete(phantom);
    return phantom;
}

// A phantom for the info's shape (collidable type 2, the world object
// constructor's out-of-line copy), its motion header (two vectors
// (0, 0, 0, 1e30); the collidable's motion), filter info, the shape's type,
// the transform.
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr poke=0x40000104:0x40300100 poke=0x40300100:0x002B1610
// PON_TEST: poke=0x40000100:{5|0x10}
PON_FUNC(0x001ACB20) hkShapePhantom::hkShapePhantom(const hkShapePhantomCinfo* info) : hkPhantom(info->m_shape, 2) {
    hkVector4* motion = motionHeader();
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    motion[0].m_quad = zero;
    motion[1].m_quad = zero;
    motion[0].m_quad[3] = 1e30f;
    motion[1].m_quad[3] = 1e30f;
    m_collidable.m_collisionFilterInfo = info->m_collisionFilterInfo;
    m_collidable.m_motion = (u8*)motion;
    shapeType() = m_collidable.m_shape->getType();
    m_transform = info->m_transform;
}

// ---- the simple phantom's class functions (hkClass function table 0x002B2148) ------------------
// Slot 3: the class description (hkClass "hkSimpleShapePhantom", 0x0037B4DC).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001ACBF0) const hkClass* hkSimpleShapePhantom::getClassType() {
    return &g_hkSimpleShapePhantomClass_0037B4DC;
}

// createFunc: a new phantom (memory class 0x2C, 0xD0 bytes; not NULL-tested).
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:0x4E200100
PON_FUNC(0x001ACC00) void* hkSimpleShapePhantom_createFunc(const void* info) {
    return new hkSimpleShapePhantom((const hkShapePhantomCinfo*)info);
}

// initCinfoFunc: constructs the info in place (the simple phantom's info adds
// nothing to hkShapePhantomCinfo; MSVC tests the pointer).
// PON_TEST: args={0|ptr} ret=void
PON_FUNC(0x001ACC60) void hkSimpleShapePhantom_initCinfoFunc(void* info) {
    if (info != NULL)
        hkShapePhantomCinfo_construct_001B32C0(info);
}
