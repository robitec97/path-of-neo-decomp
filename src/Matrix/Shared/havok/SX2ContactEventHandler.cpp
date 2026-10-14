// SX2ContactEventHandler.cpp - the physics world's contact listener
// (0x00100DAD-0x00101235).
//
// No __FILE__ string: the file name follows the class (hypothesis). Bounds:
// .rdata 0x0029F240 (the per-file FLT_EPSILON / FLT_MAX / pi copies, 0.1, the
// vftables of hkWorldPostSimulationListener, hkCollisionListener and the
// class) to 0x0029F287; the next triple (0x0029F288) starts the flag-moved
// action file, whose code begins at 0x00101236. The code starts with the
// out-of-line destructor of hkWorldPostSimulationListener (first needed here).
// See SX2ContactEventHandler.h.
#define SX2_EMIT_CONTACT_COPIES   // ~hkWorldPostSimulationListener (0x00100DAD)
#include "Matrix/Shared/havok/SX2ContactEventHandler.h"

extern "C" double fabs(double x);

// Impact sounds of two bodies (SX2ObjHeaderBody's file; cdecl).
void SX2PlayImpactSound_0010EE32(SX2RigidBody* a, u32 keyA, SX2RigidBody* b, u32 keyB, f32 speed);
PON_REF(0x0010EE32, &SX2PlayImpactSound_0010EE32);

static inline const hkCollidable* RootCollidable(const hkCollidable* body) {
    while (body->m_parent)
        body = body->m_parent;
    return body;
}

// The float's bits as the s32 argument SX2RigidBody slot 8 is declared with.
static inline s32 FloatArg(f32 f) {
    s32 i;
    __builtin_memcpy(&i, &f, 4);
    return i;
}

// ---- test fixtures --------------------------------------------------------------
// "bodies": four touched bodies whose slot 9 is a real `ret 4` function.
// PON_FIXTURE bodies: poke=0x4F00010C:{0|1|2|4} poke=0x4F000110:0x40400100 poke=0x4F000114:0x40500100
// PON_FIXTURE bodies: poke=0x4F000118:0x40400100 poke=0x4F00011C:0x40600100
// PON_FIXTURE bodies: poke=0x40400100:0x4E400000 poke=0x40500100:0x4E400000 poke=0x40600100:0x4E400000
// PON_FIXTURE bodies: poke=0x4E400024:0x0016F10B

// 0x00100DAD (~hkWorldPostSimulationListener) and 0x00100DB4 (its deleting
// destructor) are in config/generated_functions.d/SX2ContactEventHandler.tsv.

// After a step: every body touched hard enough is told (slot 9, with the
// physics manager), then the list is cleared. `this` is the
// hkWorldPostSimulationListener part (+4).
// (`this` = 0x4F000100 is the +4 part: the count is at 0x4F000108.)
// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x4F000104:0x40700100 poke=0x4F000108:{0|1|2|4}
// PON_TEST: poke=0x4F00010C:0x40400100 poke=0x4F000110:0x40500100 poke=0x4F000114:0x40400100 poke=0x4F000118:0x40600100
// PON_TEST: poke=0x40400100:0x4E400000 poke=0x40500100:0x4E400000 poke=0x40600100:0x4E400000 poke=0x4E400024:0x0016F10B
PON_FUNC(0x00100DD1) void SX2ContactEventHandler::postSimulationCallback(void*, void*) {
    for (s32 i = 0; i < m_count; i++)
        m_touched[i]->vf09((s32)m_physics);
    m_count = 0;
}

// Adds a body once (no bound check on the 64 entries).
// PON_TEST: conv=thiscall args={0x40400100|0x40500100|0x40800100} ret=void use=bodies
PON_FUNC(0x00100DFD) void SX2ContactEventHandler::AddTouchedBody(SX2RigidBody* body) {
    s32 n = m_count;
    for (s32 i = 0; i < m_count; i++) {
        if (m_touched[i] == body)
            return;
    }
    m_touched[n] = body;
    m_count++;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00100E28) SX2ContactEventHandler::SX2ContactEventHandler(SX2Physics* physics)
    : m_physics(physics), m_count(0) {}

// Slot 0 of the hkWorldPostSimulationListener vftable (+4): this adjustment,
// then the deleting destructor, whose body follows the jump (0x00100E54):
// the destructor, then the global operator delete when flag & 1. Written out
// (clang's thunk inlines a vector deleting destructor).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x00100E4C) void* __thiscall SX2ContactEventHandler_ListenerDeletingDtor(
    hkWorldPostSimulationListener* listener, u32 flags) {
    SX2ContactEventHandler* self = (SX2ContactEventHandler*)((u8*)listener - 4);
    self->SX2ContactEventHandler::~SX2ContactEventHandler();
    if (flags & 1)
        ::operator delete(self);
    return self;
}

// Only the base part's vftable is restored. (The original null-tests `this`
// for the base conversion.)
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00100E70) SX2ContactEventHandler::~SX2ContactEventHandler() {}

// PON_FIXTURE tri: poke=0x40200124:0x4EA00000 poke=0x40200120:0x4E900000
// PON_FIXTURE tri: poke=0x4EA00000:0 poke=0x4EA00004:{1|2} poke=0x4EA00008:{2|1} poke=0x4EA0000C:{3|0}
// PON_FIXTURE tri: poke=0x4EA00010:{2|3} poke=0x4EA00014:1
// PON_FIXTURE tri: poke=0x4E900000:{0|0x3F800000|0xC0000000} poke=0x4E900004:{0|0xBF000000} poke=0x4E900008:{0|0x40400000}
// PON_FIXTURE tri: poke=0x4E90000C:{0x3F800000|0x40000000|0} poke=0x4E900010:{0|0x3E800000} poke=0x4E900014:{0|0x3F800000|0xBF800000}
// PON_FIXTURE tri: poke=0x4E900018:{0|0x3F000000} poke=0x4E90001C:{0x3F800000|0x40800000} poke=0x4E900020:{0x3F800000|0}
// PON_FIXTURE tri: poke=0x4E900024:{0x40000000|0xC0400000} poke=0x4E900028:{0x3F800000|0x3DCCCCCD} poke=0x4E90002C:{0|0x7FC00000}
// PON_TEST: conv=thiscall args=ptr,{0|1},ptr,ptr ret=float use=tri seeds=200
// PON_TEST: poke=0x40000110:{0x3F800000|0|0xBF800000} poke=0x40000114:{0|0x3F800000|0x3F000000|0x4CBEBC20}
// PON_TEST: poke=0x40000118:{0x3F800000|0xBF800000|0x4CBEBC20|0xCCBEBC20}
PON_FUNC(0x00100E82) f32 SX2ContactEventHandler::TriangleNormalDot(const hkContactPoint* contact, u32 triangle,
                                                                   const SX2CollisionMesh* mesh, hkVector4* normal) {
    const u32* t = &mesh->m_indices[triangle * 3];
    const Vec3& a = mesh->m_vertices[t[0]];
    const Vec3& b = mesh->m_vertices[t[1]];
    const Vec3& c = mesh->m_vertices[t[2]];
    hkQuadReal v0 = (hkQuadReal){a.x, a.y, a.z, 0.0f};
    hkQuadReal v1 = (hkQuadReal){b.x, b.y, b.z, 0.0f};
    hkQuadReal v2 = (hkQuadReal){c.x, c.y, c.z, 0.0f};
    hkQuadReal e1 = v2 - v1;
    hkQuadReal e0 = v1 - v0;
    hkQuadReal n = __builtin_shufflevector(e0, e0, 1, 2, 0, 3) * __builtin_shufflevector(e1, e1, 2, 0, 1, 3) -
                   __builtin_shufflevector(e0, e0, 2, 0, 1, 3) * __builtin_shufflevector(e1, e1, 1, 2, 0, 3);
    normal->m_quad = n;
    hkQuadReal p = n * contact->m_normal.m_quad;
    return p[2] + (p[1] + p[0]);
}

// A new contact. Against the level background (type 1 bodies, slot 14 = the
// mesh): bodies of types 2-4 reject the contact (status 1) when the
// triangle's normal points away from the contact normal; other bodies whose
// shape type is 23 have the part of their velocity along the contact normal
// below 6 pushed back along the triangle's unit normal ((d - 6) / 6). Then,
// with speed = |projected velocity|: type 8 bodies that accept the impact
// (slot 8) are remembered for the post-step notification; above 0.1 both
// bodies hear about it (slot 13) and an impact sound plays (speed * 100).
// PON_FIXTURE ev: conv=thiscall args=ptr ret=void seeds=800
// PON_FIXTURE ev: poke=0x40000108:{0x40100100|0x40180100} poke=0x4000010C:{0x40200100|0x40200100|0x40280100}
// PON_FIXTURE ev: poke=0x40180100:0x40900100 poke=0x4018010C:0x40100100 poke=0x40180104:{6|9}
// PON_FIXTURE ev: poke=0x40900100:0x4E100000
// PON_FIXTURE ev: poke=0x40000114:0x40300100 poke=0x4000011C:{0x3F800000|0xBDCCCCCD|0x3DCCCCCC|0x3DCCCCCD|0xC1200000}
// PON_FIXTURE ev: poke=0x4010010C:0 poke=0x40100104:{3|5} poke=0x40100100:0x40900100
// PON_FIXTURE ev: poke=0x40100120:0x40400100 poke=0x4020010C:0 poke=0x4028010C:0x40200100
// PON_FIXTURE ev: poke=0x40200104:{1|7} poke=0x40200120:0x40500100 poke=0x4E100014:0x001ACCA0
// PON_FIXTURE ev: stub=0x001ACCA0:{0x17|0x17|2} argmask=0x001ACCA0:0:0
// PON_FIXTURE ev: poke=0x404001A0:{2|3|4|5|8|1} poke=0x405001A0:{1|1|1|8|2}
// PON_FIXTURE ev: poke=0x40400100:0x4E400000 poke=0x40500100:0x4E500000
// PON_FIXTURE ev: poke=0x4E500038:0x000187A3 stub=0x000187A3:0x40600100 argmask=0x000187A3:0:0
// PON_FIXTURE ev: poke=0x40600124:0x4EA00000 poke=0x40600120:0x4E900000
// PON_FIXTURE ev: stub=0x00100E82:f{-1|0.5|0|nan|-0.25}
// PON_FIXTURE ev: out=0x00100E82:3@0:{0x3F800000|0|0x40000000|0x3E99999A|0x3F9E0419|0x40490FDB}
// PON_FIXTURE ev: out=0x00100E82:3@4:{0|0x3F800000|0x3F000000|0x3FD9999A|0x3DFCD6E9|0x402DF854}
// PON_FIXTURE ev: out=0x00100E82:3@8:{0x3F800000|0xBF800000|0|0x40F33333|0x3F13CD3A|0xC0C90FDB} out=0x00100E82:3@0xC:{0}
// PON_FIXTURE ev: poke=0x40300110:{0|0x3F800000|0xBF800000} poke=0x40300114:{0x3F800000|0} poke=0x40300118:{0|0x3F000000}
// PON_FIXTURE ev: poke=0x4040013C:0x40700100 poke=0x40700140:{0x40C00000|0x40800000|0xC0000000|0x41200000}
// PON_FIXTURE ev: poke=0x40700144:{0|0x3F800000|0x40E00000} poke=0x40700148:{0x40400000|0|0xC1000000}
// PON_FIXTURE ev: poke=0x40700100:0x4E700000 poke=0x4E700050:0x0016F10B
// PON_FIXTURE ev: stub=0x000FA370:0 deref=0x0016F10B:0:16
// PON_FIXTURE ev: poke=0x4E400020:0x000FA16F stub=0x000FA16F:{0|1|1} poke=0x4E500020:0x000FA16F
// PON_FIXTURE ev: poke=0x4E400034:0x0016F10B poke=0x4E500034:0x0016F10B
// (fabs runs for real: no NaN, the CRT would enter its error handling.)
// PON_TEST: use=ev
PON_FUNC(0x00100FA4) void SX2ContactEventHandler::contactPointAddedCallback(hkContactPointAddedEvent& event) {
    SX2RigidBody* bodyA = (SX2RigidBody*)RootCollidable(event.m_bodyA)->m_owner;
    SX2RigidBody* bodyB = (SX2RigidBody*)RootCollidable(event.m_bodyB)->m_owner;
    if (bodyB->m_type == 1) {
        s32 typeA = bodyA->m_type;
        if (typeA == 2 || typeA == 4 || typeA == 3) {
            u32 key = event.m_bodyB->m_shapeKey;
            hkVector4 normal;
            const SX2CollisionMesh* mesh = (const SX2CollisionMesh*)bodyB->vf0E();
            f32 d = TriangleNormalDot(event.m_contact, key, mesh, &normal);
            if (0.0f > d)
                event.m_status = 1;
            else
                event.m_status = 0;
        } else if (event.m_bodyA->m_shape->getType() == 0x17) {
            u32 key = event.m_bodyB->m_shapeKey;
            const hkContactPoint* contact = event.m_contact;
            hkVector4 normal;
            const SX2CollisionMesh* mesh = (const SX2CollisionMesh*)bodyB->vf0E();
            TriangleNormalDot(contact, key, mesh, &normal);
            hkQuadReal sq = normal.m_quad * normal.m_quad;
            f32 length2 = sq[2] + (sq[1] + sq[0]);
            hkQuadReal r0 = __builtin_ia32_rsqrtss((hkQuadReal){length2, 0.0f, 0.0f, 0.0f});
            f32 r = r0[0];
            r = (0.5f * r) * (3.0f - (length2 * r) * r);
            hkQuadReal unit = (hkQuadReal){r, r, r, r} * normal.m_quad;
            hkMotion* motion = bodyA->m_motion;
            hkQuadReal p = contact->m_normal.m_quad * motion->m_linearVelocity.m_quad;
            f32 along = p[2] + (p[1] + p[0]);
            if (6.0f > along) {
                f32 k = (along - 6.0f) * 0.16666667f;
                hkVector4 velocity;
                velocity.m_quad = motion->m_linearVelocity.m_quad - (hkQuadReal){k, k, k, k} * unit;
                bodyA->activateIfInIsland();
                bodyA->m_motion->setLinearVelocity(velocity);
            }
        }
    }
    f32 speed = (f32)fabs((double)event.m_projectedVelocity);
    if (bodyA->m_type == 8 && bodyA->vf08(event.m_bodyA->m_shapeKey, FloatArg(speed)))
        AddTouchedBody(bodyA);
    if (bodyB->m_type == 8 && bodyB->vf08(event.m_bodyB->m_shapeKey, FloatArg(speed)))
        AddTouchedBody(bodyB);
    if (speed > 0.1f) {
        bodyA->vf0D(event.m_bodyA->m_shapeKey);
        bodyB->vf0D(event.m_bodyB->m_shapeKey);
        SX2PlayImpactSound_0010EE32(bodyA, event.m_bodyA->m_shapeKey, bodyB, event.m_bodyB->m_shapeKey,
                                    speed * 100.0f);
    }
}
