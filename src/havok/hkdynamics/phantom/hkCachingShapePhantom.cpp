// hkCachingShapePhantom.cpp - Havok dynamics library: the caching shape
// phantom (0x001ACCA0-0x001AD35F).
//
// One object: its .rdata holds the vftable (0x002B2180), the cinfo function
// table (0x002B21B8) and the name "hkCachingShapePhantom" (0x002B21CC). The
// code starts with the folded `return 2` (the phantom's type), then the
// methods, constructor and destructors, the cinfo functions (getCinfoFunc /
// updateFromCinfoFunc 0x001AD280 / 0x001AD290 are hkShapePhantom's and serve
// the simple phantom's table too), and the info's constructor. The
// constraints follow (0x001AD360). The game's character phantom
// (SX2CharacterPhantom, RTTI) derives from this class.
// Declarations: phantom/hkPhantom.h.
#include "havok/hkdynamics/phantom/hkPhantom.h"

// ---- fixtures ------------------------------------------------------------------------------------
// "mem": the memory manager (the pool's vftable: real slot addresses).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "world": the phantom's world 0x40000100 with its collision input 0x40100100
// (dispatcher 0x40200100, tolerance 0.25 or 0.1) and the phantom's shape
// 0x40300100 (the box shape's vftable 0x002B1610: getType 0x0019AD30, stubbed
// to 6, getAabb 0x0019AE20).
// PON_FIXTURE world: poke=0x4F000108:0x40000100 poke=0x400001CC:0x40100100 poke=0x400001C8:0x40200100
// PON_FIXTURE world: poke=0x40100100:0x40200100 poke=0x40100104:0x12345 poke=0x40100108:{0x3E800000|0x3DCCCCCD}
// PON_FIXTURE world: poke=0x4010010C:0x40180100 poke=0x4F00010C:0x40300100 poke=0x40300100:0x002B1610
// PON_FIXTURE world: poke=0x40300106:{1|2|3} stub=0x0019AD30:6
// "agents": up to three entries (agent, collidable) at 0x40400100: agents
// 0x40800100 / 200 / 300 (the sphere-sphere agent's vftable 0x002B0CA8:
// getPenetrations 0x00191260, getClosestPoints 0x00190F80, linearCast
// 0x0019E730, cleanup 0x00190F20, slot 7 0x001896F0), collidables 0x40500100
// / 200 / 300 (shapes with the sphere shape's vftable 0x002B14C8, getType
// 0x0019A9D0 stubbed to 4). The dispatcher's creation entry [6][4] is the
// capsule-capsule agent's 0x0018DA30 (cdecl).
// PON_FIXTURE agents: poke=0x4F0001C0:0x40400100 poke=0x4F0001C4:{0|1|2|3} poke=0x4F0001C8:{3|4|0x80000003|0x80000008}
// PON_FIXTURE agents: poke=0x40400100:0x40800100 poke=0x40400104:0x40500100 poke=0x40400108:0x40800200
// PON_FIXTURE agents: poke=0x4040010C:0x40500200 poke=0x40400110:0x40800300 poke=0x40400114:0x40500300
// PON_FIXTURE agents: poke=0x40800100:0x002B0CA8 poke=0x40800200:0x002B0CA8 poke=0x40800300:0x002B0CA8
// PON_FIXTURE agents: poke=0x40500100:0x40600100 poke=0x40500200:0x40600200 poke=0x40500300:{0x40600300|0}
// PON_FIXTURE agents: poke=0x40600100:0x002B14C8 poke=0x40600200:0x002B14C8 poke=0x40600300:0x002B14C8
// PON_FIXTURE agents: stub=0x0019A9D0:4 poke=0x4020059C:0x0018DA30
// "lis": up to three overlap listeners (some NULL) with SX2BroadPhaseBorder's
// hkPhantomOverlapListener vftable 0x0029ED58 (slot 1: the folded `ret 4`
// 0x0016F10B).
// PON_FIXTURE lis: poke=0x4F00013C:0x40700100 poke=0x4F000140:{0|1|2|3}
// PON_FIXTURE lis: poke=0x40700100:{0x40900100|0} poke=0x40700104:0x40900200 poke=0x40700108:{0|0x40900300}
// PON_FIXTURE lis: poke=0x40900100:0x0029ED58 poke=0x40900200:0x0029ED58 poke=0x40900300:0x0029ED58

// Slot 5: HK_PHANTOM_CACHING_SHAPE. The linker folded every `return 2`
// function into this one (hkCapsuleShape's slot 15, SX2BreakableHinge's slot 8,
// the motions' type, ...).
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x001ACCA0) s32 hkCachingShapePhantom::getType() {
    return HK_PHANTOM_CACHING_SHAPE;
}

// Slot 13: a new shape (it gains a reference, the old one loses one; its type
// is cached). Every agent is released and created anew from the dispatcher's
// table for the (new) shape type pair (the world must exist: its collision
// input is read first); in a world the broad phase follows the AABB.
// The new shape 0x40A00100 (the box shape's vftable).
// PON_TEST: conv=thiscall args=0x40A00100 ret=void use=world use=agents use=mem poke=0x40A00100:0x002B1610
// PON_TEST: poke=0x40A00106:{1|7} deref=0x001AC2A0:0:32
// PON_TEST: out=0x0019AE20:2@0:{0x3F800000|0xC0000000} out=0x0019AE20:2@0x10:{0x40000000|0x41200000}
PON_FUNC(0x001ACCB0) void hkCachingShapePhantom::setShape(hkShape* shape) {
    shape->addReference();
    shapeType() = shape->getType();
    m_collidable.m_shape->removeReference();
    m_collidable.m_shape = shape;
    const hkProcessCollisionInput* input = m_world->m_collisionInput;
    for (int i = m_collisionDetails.m_size - 1; i >= 0; i--) {
        hkCachingShapePhantomEntry* entry = &m_collisionDetails.m_data[i];
        entry->m_agent->cleanup();
        hkCollisionDispatcher* dispatcher = hkInputDispatcher(input);
        hkCollidable* other = entry->m_collidable;
        s32 typeA = m_collidable.m_shape->getType();
        s32 typeB = other->m_shape->getType();
        entry->m_agent = (&dispatcher->m_createFuncs[0][0])[(typeA << 5) + typeB](hkBody(m_collidable), hkBody(*other),
                                                                                  *input, NULL);
    }
    if (m_world != NULL) {
        hkAabb aabb;
        shape->getAabb(m_transform, m_world->m_collisionInput->m_tolerance, aabb);
        updateBroadPhase(aabb);
    }
}

// Slot 10: as the simple phantom's (the phantom moves to `position`, its AABB
// grows by the path and goes to the broad phase), but the cast runs through
// each overlapping collidable's agent (slot 3; last first).
// The input 0x40A00100: the target, the penetration and tolerance.
// PON_FIXTURE cast: poke=0x40A00100:{0x40A00000|0xC0A00000|0x3F800000|0x7FC00000} poke=0x40A00104:{0x3F800000|0x40000000|0xBF800000}
// PON_FIXTURE cast: poke=0x40A00108:{0x3DCCCCCD|0xC1200000|0x40400000} poke=0x40A0010C:{0x3F800000|0}
// PON_FIXTURE cast: poke=0x40A00110:{0x3C23D70A|0} poke=0x40A00114:{0x3E4CCCCD|0x3A83126F|0x7FC00000}
// PON_FIXTURE cast: poke=0x40B00100:{0x3F800000|0x40400000|0x3F800000} poke=0x40B00104:{0x40000000|0xBF800000}
// PON_FIXTURE cast: poke=0x40B00108:{0x3DCCCCCD|0x41200000} poke=0x40B0010C:{0|0x3F800000}
// PON_FIXTURE cast: out=0x0019AE20:2@0:{0x3F800000|0xC0000000} out=0x0019AE20:2@4:{0x3DCCCCCD|0x40000000}
// PON_FIXTURE cast: out=0x0019AE20:2@8:{0x4CBEBC20|0x3F800000} out=0x0019AE20:2@0xC:{0|0x3F800000}
// PON_FIXTURE cast: out=0x0019AE20:2@0x10:{0x40000000|0x33D6BF95} out=0x0019AE20:2@0x14:{0x40400000|0x3DCCCCCD}
// PON_FIXTURE cast: out=0x0019AE20:2@0x18:{0x40800000|0xC0400000} out=0x0019AE20:2@0x1C:{0|0x3F800000}
// PON_FIXTURE cast: deref=0x001AC2A0:0:32
// PON_TEST: conv=thiscall args=0x40B00100,0x40A00100,0x40C00100,{0|0x40D00100} ret=void use=world use=agents use=cast
// PON_TEST: execute=0x001AC3F0 deref=0x0019E730:2:0x28
PON_FUNC(0x001ACDC0) void hkCachingShapePhantom::setPositionAndLinearCast(const hkVector4& position,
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

    for (int i = m_collisionDetails.m_size - 1; i >= 0; i--) {
        hkCachingShapePhantomEntry& entry = m_collisionDetails.m_data[i];
        entry.m_agent->linearCast(hkBody(m_collidable), hkBody(*entry.m_collidable),
                                  *(const hkCollisionInput*)&castInput, castCollector, startCollector);
    }
}

// Slot 11: the closest points through every agent (slot 2; last first).
// PON_TEST: conv=thiscall args=0x40C00100 ret=void use=world use=agents
PON_FUNC(0x001ACED0) void hkCachingShapePhantom::getClosestPoints(hkCdPointCollector& collector) {
    const hkProcessCollisionInput* input = m_world->m_collisionInput;
    for (int i = m_collisionDetails.m_size - 1; i >= 0; i--) {
        hkCachingShapePhantomEntry& entry = m_collisionDetails.m_data[i];
        entry.m_agent->getClosestPoints(hkBody(m_collidable), hkBody(*entry.m_collidable), *input, collector);
    }
}

// Slot 12: the penetrating pairs through every agent (slot 1; last first).
// PON_TEST: conv=thiscall args=0x40C00100 ret=void use=world use=agents
PON_FUNC(0x001ACF20) void hkCachingShapePhantom::getPenetrations(hkCdBodyPairCollector& collector) {
    const hkProcessCollisionInput* input = m_world->m_collisionInput;
    for (int i = m_collisionDetails.m_size - 1; i >= 0; i--) {
        hkCachingShapePhantomEntry& entry = m_collisionDetails.m_data[i];
        entry.m_agent->getPenetrations(hkBody(m_collidable), hkBody(*entry.m_collidable), *input, collector);
    }
}

// Slot 8 (collidables without a shape are ignored): found (searching from
// the end), the listeners hear of it through the out-of-line copy, its agent
// (if any) is released and the last entry takes its place; not found, they
// hear of it inline.
// PON_TEST: conv=thiscall args={0x40500100|0x40500200|0x40500300|0x40500400} ret=void use=agents use=lis
// PON_TEST: poke=0x40500400:{0x40600100|0} poke=0x40400108:{0x40800200|0} deref=0x0016F10B:0:9
PON_FUNC(0x001ACF70) void hkCachingShapePhantom::removeOverlappingCollidable(hkCollidable* collidable) {
    if (collidable->m_shape != NULL) {
        for (int i = m_collisionDetails.m_size - 1; i >= 0; i--) {
            if (m_collisionDetails.m_data[i].m_collidable == collidable) {
                fireCollidableRemoved(collidable, hkBool(true));
                hkCollisionAgent* agent = m_collisionDetails.m_data[i].m_agent;
                if (agent != NULL)
                    agent->cleanup();
                hkArray_removeAt(m_collisionDetails, i);
                return;
            }
        }
        hkFireCollidableRemoved(this, collidable, hkBool(false));
    }
}

// Slot 9: every agent (first to last; the list may change) gets slot 7 with
// the two bodies and the world's collision input (the shape collection
// filters changed; name hypothesis).
// PON_TEST: conv=thiscall ret=void use=world use=agents
PON_FUNC(0x001AD020) void hkCachingShapePhantom::vf09() {
    for (int i = 0; i < m_collisionDetails.m_size; i++) {
        hkCachingShapePhantomEntry& entry = m_collisionDetails.m_data[i];
        entry.m_agent->vf07((int)&m_collidable, (int)entry.m_collidable, (int)m_world->m_collisionInput);
    }
}

// Slot 7 (collidables without a shape are ignored): when the flag (a byte) is
// set, the collidable may be in the list already; unless it is or a listener
// rejects it, it gets an entry whose agent comes from the dispatcher's table
// for the shape type pair (no contact manager).
// PON_TEST: conv=thiscall args={0x40500100|0x40500200|0x40500300|0x40500400},{0|1|0x7F01|0x100} ret=void
// PON_TEST: use=world use=agents use=mem poke=0x40500400:{0x40600100|0} stub=0x001ABBC0:{0|0|1|0|0|2}
PON_FUNC(0x001AD070) void hkCachingShapePhantom::addOverlappingCollidable(hkCollidable* collidable, int a2) {
    if (collidable->m_shape != NULL) {
        hkBool found(false);
        if ((u8)a2 != 0) {
            for (int i = 0; i < m_collisionDetails.m_size; i++) {
                if (m_collisionDetails.m_data[i].m_collidable == collidable) {
                    found.m_bool = true;
                    break;
                }
            }
        }
        if (fireCollidableAdded(collidable, found) == 0 && !found.m_bool) {
            if (m_collisionDetails.m_size == (m_collisionDetails.m_capacityAndFlags & 0x7FFFFFFF))
                hkArrayUtil::reserveMore(&m_collisionDetails, sizeof(hkCachingShapePhantomEntry));
            hkCachingShapePhantomEntry* entry = &m_collisionDetails.m_data[m_collisionDetails.m_size];
            m_collisionDetails.m_size++;
            const hkProcessCollisionInput* input = m_world->m_collisionInput;
            hkCollisionDispatcher* dispatcher = hkInputDispatcher(input);
            s32 typeA = m_collidable.m_shape->getType();
            s32 typeB = collidable->m_shape->getType();
            entry->m_agent = (&dispatcher->m_createFuncs[0][0])[(typeA << 5) + typeB](hkBody(m_collidable),
                                                                                      hkBody(*collidable), *input, NULL);
            entry->m_collidable = collidable;
        }
    }
}

// The shape phantom, then an empty entry list.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001AD160) hkCachingShapePhantom::hkCachingShapePhantom(const hkShapePhantomCinfo* info)
    : hkShapePhantom(info) {
    hkArray_init(m_collisionDetails);
}

// Releases every agent (last first), empties and frees the list;
// ~hkShapePhantom is inline (no vftable store), so ~hkPhantom follows
// directly.
// PON_TEST: conv=thiscall ret=void use=agents use=mem
PON_FUNC(0x001AD1A0) hkCachingShapePhantom::~hkCachingShapePhantom() {
    for (int i = m_collisionDetails.m_size - 1; i >= 0; i--)
        m_collisionDetails.m_data[i].m_agent->cleanup();
    m_collisionDetails.m_size = 0;
    hkArray_free(m_collisionDetails);
}

// 0x001AD250 is the scalar deleting destructor (memory class 0x2C;
// config/generated_functions.d).

// ---- the cinfo functions (hkClass function tables 0x002B2148 / 0x002B21B8) -------------------
// getCinfoFunc of both shape phantoms.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001AD280) void hkShapePhantom_getCinfoFunc(const void* object, void* info) {
    ((const hkShapePhantom*)object)->getCinfo(*(hkShapePhantomCinfo*)info);
}

// updateFromCinfoFunc of both shape phantoms.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001AD290) void hkShapePhantom_updateFromCinfoFunc(void* object, const void* info) {
    ((hkShapePhantom*)object)->updateFromCinfo(*(const hkShapePhantomCinfo*)info);
}

// Slot 3: the class description (hkClass "hkCachingShapePhantom", 0x0037B504).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AD2A0) const hkClass* hkCachingShapePhantom::getClassType() {
    return &g_hkCachingShapePhantomClass_0037B504;
}

// createFunc: a new phantom (memory class 0x2C, 0xD0 bytes; not NULL-tested).
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:0x4E200100
PON_FUNC(0x001AD2B0) void* hkCachingShapePhantom_createFunc(const void* info) {
    return new hkCachingShapePhantom((const hkShapePhantomCinfo*)info);
}

// The caching phantom info's constructor (out-of-line copy; it adds nothing
// to hkShapePhantomCinfo). The game constructs its character phantom's info
// with it (0x000FED76).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AD310) hkCachingShapePhantomCinfo::hkCachingShapePhantomCinfo() {
    hkShapePhantomCinfo_construct_001B32C0(this);
}

// initCinfoFunc: constructs the info in place (MSVC tests the pointer).
// PON_TEST: args={0|ptr} ret=void
PON_FUNC(0x001AD320) void hkCachingShapePhantom_initCinfoFunc(void* info) {
    if (info != NULL)
        hkShapePhantomCinfo_construct_001B32C0(info);
}
