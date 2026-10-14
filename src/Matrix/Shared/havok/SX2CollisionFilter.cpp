// SX2CollisionFilter.cpp - the game's Havok collision filter (0x000FF158-0x000FF849).
//
// No __FILE__ string: the file name follows the class (hypothesis). Bounds:
// its .rdata starts at the per-file FLT_EPSILON / FLT_MAX / pi copies
// (0x0029EF1C) followed by the vftables of hkSerializable, the four Havok
// filter interfaces, hkCollisionFilter and SX2CollisionFilter; the next triple
// (0x0029EFE8) starts SX2CollisionMesh.cpp, whose code begins at 0x000FF84A
// (hkShape's destructor). The code starts with Havok header code this object
// needed first (~hkSerializable and the interfaces' destructors, the
// hkCollisionFilter constructor / destructor) and ends with SX2CollisionFilter's
// destructor. See SX2CollisionFilter.h.
#include "Matrix/Shared/havok/SX2CollisionFilter.h"

// ---- test fixtures --------------------------------------------------------------
// "mem": the Havok memory manager is the pool allocator (real vftable).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// ---- Havok header code ---------------------------------------------------------------
// ~hkSerializable: an object still registered (bit 15 of the size word) is
// unregistered through slot 2 (called directly, as in a destructor), then the
// base parts' vftables are restored. Called by the destructors of hkShape,
// hkBvTreeShape, hkCollisionFilter, ... (never inlined).
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0x1C|0x801C|0xFFFF|0x8000}
PON_FUNC(0x000FF158) hkSerializable::~hkSerializable() {
    if (m_memSizeAndFlags & 0x8000) {
        m_memSizeAndFlags &= 0x7FFF;
        hkSerializable::vf02(0);
    }
}
// 0x000FF19D is hkSerializable's deleting destructor, 0x000FF1C5 and 0x000FF1E2
// those of hkShapeCollectionFilter / hkRayShapeCollectionFilter (global
// operator delete), 0x000FF31E hkCollisionFilter's (memory class 0x22):
// config/generated_functions.d/SX2CollisionFilter.tsv.

// ~hkCollisionFilter: the destructors of the two interfaces with virtual
// destructors restore their vftables, then ~hkSerializable. (The original
// null-tests `this` for each base conversion; `this` is never NULL here.)
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000FF1FF) hkCollisionFilter::~hkCollisionFilter() {}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000FF2D7) hkCollisionFilter::hkCollisionFilter() {}

// Slots 1 of the hkShapeCollectionFilter (+0xC) and hkRayShapeCollectionFilter
// (+0x10) vftables of hkCollisionFilter: this adjustment, then the deleting
// destructor (written out: clang's thunk inlines a vector deleting destructor).
void* __thiscall hkCollisionFilter_DeletingDtor_000FF31E(hkCollisionFilter* self, u32 flags);
PON_REF(0x000FF31E, &hkCollisionFilter_DeletingDtor_000FF31E);
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x000FF346) void* __thiscall hkCollisionFilter_ShapeFilterDeletingDtor(hkShapeCollectionFilter* filter,
                                                                               u32 flags) {
    return hkCollisionFilter_DeletingDtor_000FF31E((hkCollisionFilter*)((u8*)filter - 0xC), flags);
}
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x000FF34E) void* __thiscall hkCollisionFilter_RayShapeFilterDeletingDtor(hkRayShapeCollectionFilter* filter,
                                                                                  u32 flags) {
    return hkCollisionFilter_DeletingDtor_000FF31E((hkCollisionFilter*)((u8*)filter - 0x10), flags);
}

// ---- SX2CollisionFilter -------------------------------------------------------------
// Shape collection queries: every child collides while the filter is on.
// `this` is the hkShapeCollectionFilter part (+0xC).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr,int ret=ptr poke=0x4F00010C:{0|1|0x80}
PON_FUNC(0x000FF226) hkBool* SX2CollisionFilter::isCollisionEnabled(hkBool* result, const void*, const void*,
                                                                    const void*, const void*, u32) const {
    result->m_bool = m_enabled != 0;
    return result;
}

// Ray casts against shape collections: only collections whose type is 10
// (hypothesis: a list / mesh shape) are entered. `this` is the
// hkRayShapeCollectionFilter part (+0x10).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,int ret=ptr poke=0x4F000108:{0|1|0x80}
// PON_TEST: poke=0x40200100:0x4E300000 poke=0x4E300014:0x5A300014 stub=0x5A300014:{10|9|11|0|10}
PON_FUNC(0x000FF23B) hkBool* SX2CollisionFilter::isCollisionEnabled(hkBool* result, const void*,
                                                                    const hkShape& collection, u32) const {
    if (m_enabled && const_cast<hkShape&>(collection).getType() == 10)
        result->m_bool = true;
    else
        result->m_bool = false;
    return result;
}

// World ray casts: phantoms are never hit; shapes of types 3, 19 and 20 always
// are; shapes of types 1, 4, 6, 7, 8 and 10 ask the owner (SX2RigidBody slot
// 15 with the word at user data +4, after storing the owner at user data +8);
// other shape types are skipped. `this` is the hkRayCollidableFilter part
// (+0x14).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr poke=0x4F000104:{1|1|1|0}
// PON_TEST: poke=0x40200118:{1|1|1|2|0} poke=0x40200100:0x40300100 poke=0x40300100:0x4E300000
// PON_TEST: poke=0x4E300014:0x5A300014 stub=0x5A300014:{0|1|2|3|4|5|6|7|8|9|10|11|19|20|21} poke=0x40200120:0x40400100
// PON_TEST: poke=0x40400100:0x4E400000 poke=0x4E40003C:0x5A40003C stub=0x5A40003C:{0|1|0x101|0x100}
// PON_TEST: poke=0x40100124:0x40500100 poke=0x40500104:{5|-1}
PON_FUNC(0x000FF262) hkBool* SX2CollisionFilter::isCollisionEnabled(hkBool* result,
                                                                    const hkWorldRayCastInputView& input,
                                                                    const hkCollidable& collidable) const {
    if (!m_enabled) {
        result->m_bool = false;
        return result;
    }
    if (collidable.m_type == 2) {
        result->m_bool = false;
        return result;
    }
    switch (collidable.m_shape->getType()) {
    case 1:
    case 4:
    case 6:
    case 7:
    case 8:
    case 10: {
        SX2RayCastUserData* data = input.m_userData;
        data->m_08 = collidable.m_owner;
        result->m_bool = ((SX2RigidBody*)collidable.m_owner)->vf0F(data->m_04);
        return result;
    }
    case 3:
    case 19:
    case 20:
        result->m_bool = true;
        return result;
    default:
        result->m_bool = false;
        return result;
    }
}

// Whether a constraint (other than type 11) joins the two entities, looked up
// in the constraints of `owner`.
static inline bool SX2CollisionFilter_Constrained(const hkEntity* owner, const hkEntity* a, const hkEntity* b) {
    const hkArray<hkConstraintView*>& list = ((const hkEntityConstraintsView*)owner)->m_constraints;
    for (s32 i = 0; i < list.m_size; i++) {
        hkConstraintView* c = list.m_data[i];
        if (c && c->getType() != 11) {
            if (c->m_entityA == a && c->m_entityB == b)
                return true;
            if (c->m_entityA == b && c->m_entityB == a)
                return true;
        }
    }
    return false;
}

// Collidable pairs. `this` is the hkCollidableCollidableFilter part (+8).
// - two phantoms collide when exactly one has filter info 1;
// - a phantom and a rigid body by the group table (an SX2RigidBody with +0xAC
//   set always meets phantoms of info 11);
// - otherwise both owners are taken as rigid bodies (also a phantom paired
//   with a non-body owner: original quirk): keyframed/fixed motions (types 6
//   and 7, hypothesis) never collide with each other, then the group table,
//   then three game rules (two type 8 objects whose records both carry flag
//   2; a type 5 body with property 0x13B41 = 0x23 against a body whose +0xD8
//   is 1; a type 8 body and a body it is constrained to).
// Seeds: the motion types come from no-argument library functions whose
// results are stubbed (0x001ACCA0 for A, 0x000FA179 for B; GetLoadedObject
// 0x000187A3 / 0x001B60E0; the constraints' getType 0x00117B89 / 0x00018760).
// PON_FIXTURE pair: conv=thiscall args=ptr,ptr,ptr ret=ptr seeds=600 poke=0x4F000110:{1|1|1|1|1|1|1|0}
// PON_FIXTURE pair: poke=0x40100118:{2|1|1|2|1|0|1} poke=0x40200118:{2|1|2|1|1|3|1}
// PON_FIXTURE pair: poke=0x4010011C:{1|11|0|2|5|1} poke=0x4020011C:{1|11|3|0|9|1}
// PON_FIXTURE pair: poke=0x40100120:0x40300100 poke=0x40200120:0x40400100
// PON_FIXTURE bodies: poke=0x403001A0:{8|5|1|2|3|8|5} poke=0x404001A0:{8|5|7|2|4|8|5}
// PON_FIXTURE bodies: poke=0x403001AC:{0|1|0} poke=0x404001AC:{0|0|1}
// PON_FIXTURE bodies: poke=0x4030013C:0x40500100 poke=0x4040013C:0x40600100
// PON_FIXTURE bodies: poke=0x40500100:0x4E500000 poke=0x40600100:0x4E600000
// PON_FIXTURE bodies: poke=0x4E500018:0x001ACCA0 poke=0x4E600018:0x000FA179
// PON_FIXTURE bodies: stub=0x001ACCA0:{0|6|7|1|0|2|6|0|0|0} stub=0x000FA179:{0|6|7|2|1|0|7|0|0|0}
// PON_FIXTURE groups: poke=0x0030BD90:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BD94:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BD98:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BD9C:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDA0:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDA4:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BDA8:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDAC:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDB0:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BDB4:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDB8:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDBC:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BDC0:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDC4:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDC8:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BDCC:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDD0:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDD4:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BDD8:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDDC:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDE0:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BDE4:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDE8:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDEC:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BDF0:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDF4:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BDF8:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BDFC:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BE00:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BE04:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BE08:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BE0C:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BE10:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE groups: poke=0x0030BE14:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BE18:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001} poke=0x0030BE1C:{0x01010101|0x01010101|0x01010101|0x00010100|0x01000001}
// PON_FIXTURE objs: poke=0x40300100:0x4E700000 poke=0x40400100:0x4E800000
// PON_FIXTURE objs: poke=0x4E700030:0x000187A3 stub=0x000187A3:{0|0x40A00100|0x40A00100|0x40A00100}
// PON_FIXTURE objs: poke=0x4E800030:0x001B60E0 stub=0x001B60E0:{0x40B00100|0|0x40B00100|0x40B00100}
// PON_FIXTURE objs: poke=0x40A00180:0x40C00100 poke=0x40B00180:0x40D00100
// PON_FIXTURE objs: poke=0x40C00120:{0x40000000|0x40400000|0x3F800000|0x41000000}
// PON_FIXTURE objs: poke=0x40D00120:{0x40000000|0x40C00000|0x40800000}
// PON_FIXTURE props: poke=0x403001D8:{0|1|2} poke=0x404001D8:{1|0|1|2}
// PON_FIXTURE props: out=0x000FA412:0:{0x23|0x23|0x22|0}
// PON_FIXTURE cons: poke=0x4030018C:{0|1|3|2} poke=0x4040018C:{1|2|0|3}
// PON_FIXTURE cons: poke=0x40300188:0x40E00100 poke=0x40400188:0x40F00100
// PON_FIXTURE cons: poke=0x40E00100:{0|0x41000100|0x41000200} poke=0x40E00104:{0x41000200|0x41000100|0}
// PON_FIXTURE cons: poke=0x40E00108:0x41000100 poke=0x40F00100:{0x41000200|0|0x41000100}
// PON_FIXTURE cons: poke=0x40F00104:{0x41000100|0x41000200} poke=0x40F00108:0x41000200
// PON_FIXTURE cons: poke=0x41000100:0x4E900000 poke=0x41000200:0x4EA00000
// PON_FIXTURE cons: poke=0x4E900020:0x00117B89 poke=0x4EA00020:0x00018760
// PON_FIXTURE cons: stub=0x00117B89:{0|11|3} stub=0x00018760:{2|11}
// PON_FIXTURE cons: poke=0x4100010C:{0x40300100|0x40400100} poke=0x41000110:{0x40400100|0x40300100|0x40300100}
// PON_FIXTURE cons: poke=0x4100020C:{0x40400100|0x40300100|0x40500100} poke=0x41000210:{0x40300100|0x40400100}
// The `push edi` the original makes before the first getType call is a
// register save the harness counts as an argument of these no-argument
// callees (it has no body for the library functions): masked.
// PON_TEST: use=pair,bodies,groups,objs,props,cons argmask=0x001ACCA0:0:0 argmask=0x000FA179:0:0
// PON_TEST: argmask=0x000187A3:0:0 argmask=0x001B60E0:0:0 argmask=0x00117B89:0:0 argmask=0x00018760:0:0
PON_FUNC(0x000FF356) hkBool* SX2CollisionFilter::isCollisionEnabled(hkBool* result, const hkCollidable& a,
                                                                    const hkCollidable& b) const {
    if (!m_enabled) {
        result->m_bool = false;
        return result;
    }
    if (a.m_type == 2) {
        if (b.m_type == 2) {
            u32 infoA = a.m_collisionFilterInfo;
            if ((infoA == 1 && b.m_collisionFilterInfo != 1) || (infoA != 1 && b.m_collisionFilterInfo == 1))
                result->m_bool = true;
            else
                result->m_bool = false;
            return result;
        }
        u32 info = a.m_collisionFilterInfo;
        SX2RigidBody* body = (SX2RigidBody*)hkGetRigidBody(&b);
        if (body) {
            if (body->m_AC && info == 11) {
                result->m_bool = true;
                return result;
            }
            result->m_bool = g_sx2CollisionGroups_0030BD90[info][body->m_type] != 0;
            return result;
        }
    } else if (b.m_type == 2) {
        SX2RigidBody* body = (SX2RigidBody*)hkGetRigidBody(&a);
        if (body) {
            u32 info = b.m_collisionFilterInfo;
            if (body->m_AC && info == 11) {
                result->m_bool = true;
                return result;
            }
            result->m_bool = g_sx2CollisionGroups_0030BD90[body->m_type][info] != 0;
            return result;
        }
    }

    SX2RigidBody* bodyA = (SX2RigidBody*)a.m_owner;
    SX2RigidBody* bodyB = (SX2RigidBody*)b.m_owner;
    if (bodyA->m_motion->getType() == 6 &&
        (bodyB->m_motion->getType() == 6 || bodyB->m_motion->getType() == 7)) {
        result->m_bool = false;
        return result;
    }
    if (bodyA->m_motion->getType() == 7 && bodyB->m_motion->getType() == 6) {
        result->m_bool = false;
        return result;
    }
    s32 typeA = bodyA->m_type;
    s32 typeB = bodyB->m_type;
    if (!g_sx2CollisionGroups_0030BD90[typeA][typeB]) {
        result->m_bool = false;
        return result;
    }
    SX2LoadedObjectFilterView* objA = (SX2LoadedObjectFilterView*)bodyA->GetLoadedObject();
    SX2LoadedObjectFilterView* objB = (SX2LoadedObjectFilterView*)bodyB->GetLoadedObject();
    if (objA && objB && bodyA->m_type == 8 && bodyB->m_type == 8 && ((s32)objA->m_80->m_flags & 2) &&
        ((s32)objB->m_80->m_flags & 2)) {
        result->m_bool = false;
        return result;
    }
    if (typeA == 5 && objB && ((SX2RigidBodyFilterView*)bodyB)->m_D8) {
        hkPropertyValue v = bodyA->getProperty(0x13B41);
        if (v.m_data == 0x23 && ((SX2RigidBodyFilterView*)bodyB)->m_D8 == 1) {
            result->m_bool = false;
            return result;
        }
    } else if (typeB == 5 && objA && ((SX2RigidBodyFilterView*)bodyA)->m_D8) {
        hkPropertyValue v = bodyB->getProperty(0x13B41);
        if (v.m_data == 0x23 && ((SX2RigidBodyFilterView*)bodyA)->m_D8 == 1) {
            result->m_bool = false;
            return result;
        }
    }
    hkEntity* body8;
    hkEntity* other;
    if (typeA == 8) {
        body8 = bodyA;
        other = bodyB;
    } else if (typeB == 8) {
        body8 = bodyB;
        other = bodyA;
    } else {
        result->m_bool = true;
        return result;
    }
    // Walk the shorter constraint list.
    const hkEntity* owner =
        ((hkEntityConstraintsView*)body8)->m_constraints.m_size < ((hkEntityConstraintsView*)other)->m_constraints.m_size
            ? body8
            : other;
    if (SX2CollisionFilter_Constrained(owner, body8, other)) {
        result->m_bool = false;
        return result;
    }
    result->m_bool = true;
    return result;
}

// The groups that collide: all except group 0 and the pairs below.
static inline void SX2CollisionFilter_Disable(s32 a, s32 b) {
    g_sx2CollisionGroups_0030BD90[a][b] = 0;
    g_sx2CollisionGroups_0030BD90[b][a] = 0;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000FF634) SX2CollisionFilter::SX2CollisionFilter() {
    m_enabled = 1;
    for (s32 i = 0; i < 12; i++)
        for (s32 j = 0; j < 12; j++)
            g_sx2CollisionGroups_0030BD90[i][j] = 1;
    for (s32 i = 0; i < 12; i++) {
        g_sx2CollisionGroups_0030BD90[0][i] = 0;
        g_sx2CollisionGroups_0030BD90[i][0] = 0;
    }
    SX2CollisionFilter_Disable(1, 1);
    SX2CollisionFilter_Disable(1, 2);
    SX2CollisionFilter_Disable(1, 9);
    SX2CollisionFilter_Disable(1, 10);
    SX2CollisionFilter_Disable(1, 11);
    SX2CollisionFilter_Disable(2, 2);
    SX2CollisionFilter_Disable(2, 3);
    SX2CollisionFilter_Disable(2, 4);
    SX2CollisionFilter_Disable(2, 5);
    SX2CollisionFilter_Disable(2, 6);
    SX2CollisionFilter_Disable(2, 9);
    SX2CollisionFilter_Disable(2, 11);
    SX2CollisionFilter_Disable(3, 3);
    SX2CollisionFilter_Disable(3, 4);
    SX2CollisionFilter_Disable(3, 6);
    SX2CollisionFilter_Disable(4, 4);
    SX2CollisionFilter_Disable(4, 6);
    SX2CollisionFilter_Disable(5, 5);
    SX2CollisionFilter_Disable(5, 6);
    SX2CollisionFilter_Disable(5, 9);
    SX2CollisionFilter_Disable(5, 11);
    SX2CollisionFilter_Disable(6, 6);
    SX2CollisionFilter_Disable(6, 9);
    SX2CollisionFilter_Disable(6, 11);
    SX2CollisionFilter_Disable(7, 2);
    SX2CollisionFilter_Disable(7, 3);
    SX2CollisionFilter_Disable(7, 4);
    SX2CollisionFilter_Disable(7, 5);
    SX2CollisionFilter_Disable(7, 6);
    SX2CollisionFilter_Disable(7, 7);
    SX2CollisionFilter_Disable(7, 9);
    SX2CollisionFilter_Disable(7, 10);
    SX2CollisionFilter_Disable(7, 11);
    SX2CollisionFilter_Disable(9, 9);
    SX2CollisionFilter_Disable(9, 11);
    SX2CollisionFilter_Disable(10, 2);
    SX2CollisionFilter_Disable(10, 3);
    SX2CollisionFilter_Disable(10, 4);
    SX2CollisionFilter_Disable(10, 6);
    SX2CollisionFilter_Disable(10, 9);
    SX2CollisionFilter_Disable(10, 10);
    SX2CollisionFilter_Disable(10, 11);
    SX2CollisionFilter_Disable(11, 11);
}

// Slots 1 of the +0xC / +0x10 vftables (written out, see above).
void* __thiscall SX2CollisionFilter_DeletingDtor_000FF81D(SX2CollisionFilter* self, u32 flags);
PON_REF(0x000FF81D, &SX2CollisionFilter_DeletingDtor_000FF81D);
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x000FF80D) void* __thiscall SX2CollisionFilter_ShapeFilterDeletingDtor(hkShapeCollectionFilter* filter,
                                                                                u32 flags) {
    return SX2CollisionFilter_DeletingDtor_000FF81D((SX2CollisionFilter*)((u8*)filter - 0xC), flags);
}
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x000FF815) void* __thiscall SX2CollisionFilter_RayShapeFilterDeletingDtor(
    hkRayShapeCollectionFilter* filter, u32 flags) {
    return SX2CollisionFilter_DeletingDtor_000FF81D((SX2CollisionFilter*)((u8*)filter - 0x10), flags);
}

// No own state: the base destructor (a jmp in the original).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000FF845) SX2CollisionFilter::~SX2CollisionFilter() {}
// 0x000FF81D is the scalar deleting destructor (config/generated_functions.d).
