// SX2SimpleSpaceWarp.cpp - the physics side of space warps (RTTI SX2SimpleSpaceWarp,
// SX2SpaceWarpPairCollector, hkCdBodyPairCollector): 0x0010F0FB-0x0010FDBC.
//
// No __FILE__ string. .rdata: Havok's constant triple 0x0029FDDC, the vftables
// of hkCdBodyPairCollector (0x0029FDEC), SX2SpaceWarpPairCollector (0x0029FDF8)
// and SX2SimpleSpaceWarp (0x0029FE4C) and "Tell Ross that this code has been
// called, he doesn't think it should be" (0x0029FE00). The code starts with
// inline Vec4 helpers only this file uses. A warp's phantom (a box or sphere
// shape phantom) pushes the bodies in it with the warp's force or, for water
// warps (flag 0x2000), gives them buoyancy. The file name follows the RTTI
// class (hypothesis).
#include "Matrix/Shared/havok/SX2PhysicsLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "Matrix/Shared/havok/SX2CharacterController.h"
#include "unknown/RimTrace.h"

inline void* operator new(unsigned int, void* p) throw() {
    return p;
}

// ---- other files and the library -----------------------------------------------------------
// SoGlo's running space warp (SpaceWarps.h): +0x68 its creator's state word,
// +0xAC flags (0x2000: water).
struct SXSpaceWarpView {
    u8 m_00[0x68];
    u32* m_state;       // 0x68
    u8 m_6C[0xAC - 0x6C];
    u32 m_flags;        // 0xAC
};
s32 __thiscall SpaceWarp_GetForce_001365C2(SXSpaceWarpView* warp, const Vec3* pos, Vec3* out, s32 noise);
PON_REF(0x001365C2, &SpaceWarp_GetForce_001365C2);
// How strongly the warp acts on a body (another file; 1 without a list).
x87 SpaceWarp_BodyFactor_000C10C1(u32* state, SXSpaceWarpView* warp, hkRigidBody* body);
PON_REF(0x000C10C1, &SpaceWarp_BodyFactor_000C10C1);
hkVector4* HavokToGamePoint(hkVector4* result, const hkVector4* v);   // 0x000FCA6A (SX2CharacterController.cpp)
extern "C" double sqrt(double x);
extern "C" double fabs(double x);
// The default convex radius of the warp's box shape (library global).
extern f32 g_hkBoxRadius_002E4784;
PON_REF(0x002E4784, &g_hkBoxRadius_002E4784);

class hkBoxShape : public hkShape {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkBoxShape(const hkVector4& halfExtents, f32 radius);   // 0x0019B0D0
    u32 m_08;
    f32 m_radius;                // 0x0C
    hkVector4 m_halfExtents;     // 0x10
};
PON_SIZE(hkBoxShape, 0x20);
class hkSphereShape : public hkShape {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkSphereShape(f32 radius);   // 0x0019ACA0
    u32 m_08;
    f32 m_radius;                // 0x0C
};
PON_SIZE(hkSphereShape, 0x10);

typedef int hkQuadInt __attribute__((vector_size(16)));

// ---- inline Vec4 helpers -----------------------------------------------------------------
struct SXVec4 {
    f32 x, y, z, w;
    x87 Dot(const SXVec4* other) const;   // 0x0010F0FB
    x87 Length() const;                   // 0x0010F11E
    x87 Normalize();                      // 0x0010F131: xyz scaled, returns the length
};

// PON_TEST: conv=thiscall args=ptr ret=double
// PON_TEST: poke=0x4F000100:{0x3F800000|0x40400000} poke=0x4F000104:{0x3F000000|0xC0000000}
// PON_TEST: poke=0x4F000108:{0x3DCCCCCD|0} poke=0x4F00010C:{0|0x3F800000}
PON_FUNC(0x0010F0FB) x87 SXVec4::Dot(const SXVec4* other) const {
    x87 r = (x87)other->w * w;
    r = r + (x87)other->z * z;
    r = r + (x87)other->y * y;
    return r + (x87)other->x * x;
}

// PON_TEST: conv=thiscall ret=double execute=0x0010F0FB stub=0x001F91A8:f{1|2.5|0}
// PON_TEST: poke=0x4F000100:{0x3F800000|0x40400000} poke=0x4F000104:{0x3F000000|0xC0000000}
PON_FUNC(0x0010F11E) x87 SXVec4::Length() const {
    return sqrt((double)Dot(this));
}

// PON_TEST: conv=thiscall ret=double execute=0x0010F11E execute=0x0010F0FB execute=0x001F91A8
// PON_TEST: poke=0x4F000100:{0x3F800000|0x40400000|0} poke=0x4F000104:{0x3F000000|0xC0000000|0}
// PON_TEST: poke=0x4F000108:{0x3DCCCCCD|0|0x7FC00000} poke=0x4F00010C:{0|0x3F800000|0}
PON_FUNC(0x0010F131) x87 SXVec4::Normalize() {
    x87 len = Length();
    f32 lenF = (f32)len;
    if (len == 0) {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
    } else {
        f32 k = 1.0f / lenF;
        x = x * k;
        y = y * k;
        z = z * k;
    }
    return len;
}

// ---- the pair collector --------------------------------------------------------------------
// Havok's body-pair collector (8 bytes, memory class 0x1A; slot 1 is pure).
class hkCdBodyPairCollector {
public:
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, 8, 0x1A);
    }
    // The empty statement keeps clang's vftable store (MSVC stores it).
    virtual ~hkCdBodyPairCollector() {
        ;
    }
    virtual void addCdBodyPair(const hkCollidable& a, const hkCollidable& b);   // slot 1 (pure in Havok)
    u8 m_earlyOut;      // 0x04
    u8 m_05[3];
};
PON_SIZE(hkCdBodyPairCollector, 8);

// Collects up to 64 dynamic bodies overlapping the warp.
class SX2SpaceWarpPairCollector : public hkCdBodyPairCollector {
public:
    SX2SpaceWarpPairCollector() {
        m_earlyOut = 0;
        m_count = 0;
    }
    ~SX2SpaceWarpPairCollector();                                               // 0x0010F199
    void addCdBodyPair(const hkCollidable& a, const hkCollidable& b) override;   // 0x0010F1A0
    s32 m_count;                    // 0x08
    hkRigidBody* m_bodies[64];      // 0x0C
};
PON_SIZE(SX2SpaceWarpPairCollector, 0x10C);

// The destructor stores hkCdBodyPairCollector's vftable (the derived one has
// nothing to do; MSVC's copy is the base destructor's).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0010F199) SX2SpaceWarpPairCollector::~SX2SpaceWarpPairCollector() {
}

static inline hkRigidBody* RootBody(const hkCollidable* c) {
    while (c->m_parent != NULL)
        c = c->m_parent;
    return hkGetRigidBody(c);
}

// A pair: the first body if it is dynamic (with a message nobody expects),
// else the second if it is.
// PON_FIXTURE pair: poke=0x40000100:0x4E100000 poke=0x40100100:0x4E100000 poke=0x40000118:{1|2}
// PON_FIXTURE pair: poke=0x4000010C:{0|0x40200100} poke=0x40200118:{1|0} poke=0x4020010C:0
// PON_FIXTURE pair: poke=0x40000120:0x40300100 poke=0x40200120:0x40300100 poke=0x40100118:{1|2}
// PON_FIXTURE pair: poke=0x4010010C:{0|0x40200100} poke=0x40100120:0x40400100 poke=0x4030013C:0x40500100
// PON_FIXTURE pair: poke=0x4040013C:0x40600100 poke=0x4050012C:{0x3F800000|0} poke=0x4060012C:{0x3E800000|0}
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=pair execute=0x000FA33E poke=0x4F000108:{0|5|63|64}
PON_FUNC(0x0010F1A0) void SX2SpaceWarpPairCollector::addCdBodyPair(const hkCollidable& a, const hkCollidable& b) {
    s32 count = m_count;
    if (count >= 64)
        return;
    hkRigidBody* body = RootBody(&a);
    if (body != NULL && body->m_motion->getMass() > 0) {
        RimTrace("Tell Ross that this code has been called, he doesn't think it should be");
        m_bodies[m_count] = body;
        m_count++;
        return;
    }
    body = RootBody(&b);
    if (body != NULL && body->m_motion->getMass() > 0) {
        m_bodies[count] = body;
        m_count++;
    }
}

// ---- the phantom -----------------------------------------------------------------------------
// Havok's simple shape phantom (library): the overlapping collidables at +0xC0.
class hkSimpleShapePhantom : public hkShapePhantom {
public:
    hkSimpleShapePhantom(const hkShapePhantomCinfo* info);   // 0x001AC810
    ~hkSimpleShapePhantom();                                 // 0x001AC850
    void addOverlappingCollidable(hkCollidable* collidable, int a2) override;   // 0x001AC770
    void removeOverlappingCollidable(hkCollidable* collidable) override;        // 0x001AC6E0
    virtual void getPenetrations2(hkCdBodyPairCollector* collector);           // slot 12 (+0x30)
    void setTransform_001AC9C0(const hkTransform& transform);
    u8 m_80[0xC0 - 0x80];
    hkArray<hkCollidable*> m_overlapping;   // 0xC0
    u8 m_CC[0xD0 - 0xCC];
};
PON_REF(0x001AC9C0, &hkSimpleShapePhantom::setTransform_001AC9C0);
PON_SIZE(hkSimpleShapePhantom, 0xD0);

class SX2SimpleSpaceWarp : public hkSimpleShapePhantom {
public:
    SX2SimpleSpaceWarp(const hkShapePhantomCinfo* info, SXSpaceWarpView* warp, const Vec3* offset,
                       u8 useOverlaps);                                        // 0x0010F236
    ~SX2SimpleSpaceWarp();                                                     // 0x0010F397
    void addOverlappingCollidable(hkCollidable* collidable, int a2) override;  // 0x0010F27C
    void removeOverlappingCollidable(hkCollidable* collidable) override;       // 0x0010F2CC
    // Returned by value: callers read the plane through the returned EAX.
    hkVector4* GetWaterPlane(hkVector4* result);                               // 0x0010F39C

    Vec3 m_offset;              // 0xD0: the shape's centre from the warp's matrix
    SXSpaceWarpView* m_warp;    // 0xDC
    u8 m_useOverlaps;           // 0xE0: walk the overlapping collidables (else collect penetrations)
    u8 m_E1[0xF0 - 0xE1];
};
PON_SIZE(SX2SimpleSpaceWarp, 0xF0);

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,{0|1|0x101} ret=ptr
PON_FUNC(0x0010F236) SX2SimpleSpaceWarp::SX2SimpleSpaceWarp(const hkShapePhantomCinfo* info, SXSpaceWarpView* warp,
                                                            const Vec3* offset, u8 useOverlaps)
    : hkSimpleShapePhantom(info) {
    m_offset = *offset;
    m_warp = warp;
    m_useOverlaps = useOverlaps;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0010F397) SX2SimpleSpaceWarp::~SX2SimpleSpaceWarp() {
}

// Bodies entering a water warp float (dynamic ones only).
// PON_FIXTURE warp: poke=0x4F0001DC:0x40600100 poke=0x406001AC:{0x2000|0|0x2040} poke=0x40000118:{1|2}
// PON_FIXTURE warp: poke=0x40000120:{0x40300100|0} poke=0x4030013C:0x40500100 poke=0x4050012C:{0x3F800000|0}
// PON_TEST: conv=thiscall args=ptr,int ret=void use=warp execute=0x000FA33E
PON_FUNC(0x0010F27C) void SX2SimpleSpaceWarp::addOverlappingCollidable(hkCollidable* collidable, int a2) {
    hkSimpleShapePhantom::addOverlappingCollidable(collidable, a2);
    if (m_warp->m_flags & 0x2000) {
        hkRigidBody* body = hkGetRigidBody(collidable);
        if (body != NULL && body->m_motion->getMass() > 0)
            ((SX2RigidBody*)body)->StartBuoyancy();
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void use=warp execute=0x000FA33E
PON_FUNC(0x0010F2CC) void SX2SimpleSpaceWarp::removeOverlappingCollidable(hkCollidable* collidable) {
    if (m_warp->m_flags & 0x2000) {
        hkRigidBody* body = hkGetRigidBody(collidable);
        if (body != NULL && body->m_motion->getMass() > 0)
            ((SX2RigidBody*)body)->StopBuoyancy();
    }
    hkSimpleShapePhantom::removeOverlappingCollidable(collidable);
}

// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000110:0x40100100
PON_FUNC(0x0010F31C) void SX2Physics::RemoveWarpPhantom(hkPhantom* phantom) {
    hkWorld_removePhantom_001A8D10(m_world, phantom);
}

// The water plane of the phantom: the body's up axis and the top of the
// shape's local box (normal, -distance).
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F00010C:0x40100100 poke=0x40100100:0x4E100000
// PON_TEST: poke=0x4E100018:0x0016F108 out=0x0016F108:2@0x14:{0x40400000|0xBF800000} poke=0x4F000114:0x40200100
// PON_TEST: out=0x001B69D0:ecx:{0x3F800000|0} out=0x001B69D0:ecx@4:{0x41200000|0xC0000000} out=0x001B69D0:ecx@8:0x40000000
// PON_TEST: out=0x001B6AA0:ecx:{0|0x3F3504F3} out=0x001B6AA0:ecx@4:{0x3F800000|0x3F3504F3} out=0x001B6AA0:ecx@8:0
// PON_TEST: out=0x001B6AA0:ecx@0xC:0x12345678 deref=0x0016F108:0:64 deref=0x001B69D0:1:16 deref=0x001B6AA0:1:16
PON_FUNC(0x0010F39C) hkVector4* SX2SimpleSpaceWarp::GetWaterPlane(hkVector4* result) {
    hkTransform identity;
    identity.m_rotation[0].m_quad = (hkQuadReal){1.0f, 0.0f, 0.0f, 0.0f};
    identity.m_rotation[1].m_quad = (hkQuadReal){0.0f, 1.0f, 0.0f, 0.0f};
    identity.m_rotation[2].m_quad = (hkQuadReal){0.0f, 0.0f, 1.0f, 0.0f};
    identity.m_translation.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    hkAabb box;
    m_collidable.m_shape->getAabb(identity, 0.0f, box);
    const hkTransform* t = (const hkTransform*)(m_collidable.m_motion + 0x20);
    hkVector4 top;
    top.m_quad = (hkQuadReal){0.0f, box.m_max.m_quad[1], 0.0f, 0.0f};
    hkVector4 up;
    up.m_quad = (hkQuadReal){0.0f, 1.0f, 0.0f, 0.0f};
    hkVector4 p;
    hkVector4_setTransformedPos_001B69D0(&p, t, &top);
    hkVector4 n;
    hkVector4_setRotatedDir_001B6AA0(&n, t, &up);
    hkQuadReal prod = n.m_quad * p.m_quad;
    f32 d = prod[2] + (prod[1] + prod[0]);
    n.m_quad[3] = 0.0f - d;
    *result = n;
    return result;
}

// ---- the manager's warp phantoms ---------------------------------------------------------------
// One body in a warp: water warps set its water plane, others push dynamic
// bodies other than ragdoll bones with the warp's force at the body.
static inline void ApplyWarp(SXSpaceWarpView* warp, SX2SimpleSpaceWarp* phantom, hkRigidBody* body, bool water,
                             const hkVector4& plane) {
    if (SpaceWarp_BodyFactor_000C10C1(warp->m_state, warp, body) == 0)
        return;
    if (water) {
        ((SX2RigidBody*)body)->SetWaterPlane(plane);
        return;
    }
    s32 type = ((SX2RigidBody*)body)->m_type;
    if (type == 3 || type == 4)
        return;
    hkVector4 gp;
    HavokToGamePoint(&gp, (const hkVector4*)((const u8*)body->m_motion + 0xB0));
    Vec3 pos;
    pos.x = gp.m_quad[0];
    pos.y = gp.m_quad[1];
    pos.z = gp.m_quad[2];
    Vec3 force;
    SpaceWarp_GetForce_001365C2(phantom->m_warp, &pos, &force, 0);
    hkVector4 f;
    f.m_quad = (hkQuadReal){force.x, force.y, force.z, 0.0f};
    hkVector4 hf;
    GameToHavokPoint(&hf, &f);
    body->activateIfInIsland();
    body->m_motion->applyForce(hf);
}

// Moves a warp's phantom to the warp's matrix (rows normalized, the shape's
// offset applied) and acts on the dynamic bodies in it: the overlapping
// collidables, or the bodies a pair collector finds.
// PON_FIXTURE upd: poke=0x40100100:0x4E100000 poke=0x4E100030:0x00102E41 poke=0x401001DC:0x40000100
// PON_FIXTURE upd: poke=0x401001D0:0x41200000 poke=0x401001D4:0 poke=0x401001D8:0xC0A00000 poke=0x400001AC:{0x2000|0}
// PON_FIXTURE upd: poke=0x40000168:0x40300100 poke=0x401001E0:{1|0} poke=0x401001C0:0x40400100 poke=0x401001C4:{0|1|2}
// PON_FIXTURE upd: poke=0x40400100:0x40500100 poke=0x40400104:0x40500200 poke=0x40500118:{1|2} poke=0x40500120:0x40600100
// PON_FIXTURE upd: poke=0x40500218:1 poke=0x40500220:0x40700100 poke=0x4060013C:0x40800100 poke=0x4070013C:0x40800100
// PON_FIXTURE upd: poke=0x4080012C:{0x3F800000|0} poke=0x406001A0:{2|3|8} poke=0x407001A0:{7|4}
// PON_FIXTURE upd: poke=0x40800100:0x4E300000 poke=0x4E30006C:0x0016F10B
// PON_FIXTURE upd: out=0x00102E41:0@8:{0|1|2} out=0x00102E41:0@0xC:0x40600100 out=0x00102E41:0@0x10:0x40700100
// PON_FIXTURE upd: stub=0x000C10C1:f{1|0|0.5} execute=0x000FA33E execute=0x0011012B execute=0x0010F131
// PON_FIXTURE upd: execute=0x0010F11E execute=0x0010F0FB execute=0x001F91A8 execute=0x00111D73
// PON_FIXTURE upd: stub=0x0010F39C:0x40900100 poke=0x40900100:{0x3F800000|0} poke=0x40900104:0x3F000000
// PON_FIXTURE upd: poke=0x40900108:0 poke=0x4090010C:0xC1200000
// PON_FIXTURE upd: out=0x001365C2:1:{0x41200000|0} out=0x001365C2:1@4:0x40000000 out=0x001365C2:1@8:0xBF800000
// PON_FIXTURE upd: deref=0x0010A81F:1:64 deref=0x0010CF51:0:16 deref=0x000FCA6A:1:16 deref=0x000FCABB:1:16
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,ptr ret=void use=upd seeds=128
// PON_TEST: poke=0x40200100:{0x3F800000|0x40000000} poke=0x40200114:{0x3F800000|0} poke=0x40200120:0x3F000000
// PON_TEST: poke=0x40200130:0x42C80000 poke=0x40200134:0x41200000 poke=0x40200138:0xC2480000
PON_FUNC(0x0010F4B1) void SX2Physics::UpdateWarpPhantom(void* warpPtr, SX2SimpleSpaceWarp* phantom, const Mat4* m) {
    SXSpaceWarpView* warp = (SXSpaceWarpView*)warpPtr;
    Mat4 mm(*m);
    ((SXVec4*)&mm.m[0])->Normalize();
    ((SXVec4*)&mm.m[4])->Normalize();
    ((SXVec4*)&mm.m[8])->Normalize();
    Vec3 off;
    mm.RotateVector(&phantom->m_offset, &off);
    mm.m[12] = mm.m[12] + off.x;
    mm.m[13] = mm.m[13] + off.y;
    mm.m[14] = mm.m[14] + off.z;
    Mat4 h = GameToHavokMatrix_0010A81F(&mm);
    hkTransform t;
    hkTransform_set4x4ColumnMajor_001B6780(&t, &h);
    phantom->setTransform_001AC9C0(t);
    bool water = false;
    hkVector4 plane;
    if (warp->m_flags & 0x2000) {
        water = true;
        hkVector4 tmp;
        plane = *phantom->GetWaterPlane(&tmp);
    }
    if (phantom->m_useOverlaps != 0) {
        for (s32 i = 0; i < phantom->m_overlapping.m_size; i++) {
            hkRigidBody* body = hkGetRigidBody(phantom->m_overlapping.m_data[i]);
            if (body != NULL && body->m_motion->getMass() > 0)
                ApplyWarp(warp, phantom, body, water, plane);
        }
    } else {
        // Built in place: the original keeps no destructor call for it.
        __attribute__((aligned(4))) u8 storage[sizeof(SX2SpaceWarpPairCollector)];
        SX2SpaceWarpPairCollector* collector = new (storage) SX2SpaceWarpPairCollector();
        phantom->getPenetrations2(collector);
        for (s32 i = 0; i < collector->m_count; i++)
            ApplyWarp(warp, phantom, collector->m_bodies[i], water, plane);
    }
}

// Adds the phantom to the world for its shape and releases both references
// (the world keeps the phantom; the caller gets it).
static inline SX2SimpleSpaceWarp* AddWarpPhantom(SX2Physics* physics, hkShapePhantomCinfo* info, hkShape* shape,
                                                 const Mat4* h, SXSpaceWarpView* warp, const Vec3* offset,
                                                 s32 useOverlaps) {
    hkTransform_set4x4ColumnMajor_001B6780((hkTransform*)info->m_rotation, h);
    info->m_00 = 9;
    info->m_shape = shape;
    SX2SimpleSpaceWarp* phantom = new SX2SimpleSpaceWarp(info, warp, offset, (u8)useOverlaps);
    physics->m_world->addPhantom_001A8BE0(phantom);
    shape->removeReference();
    phantom->removeReference();
    return phantom;
}

// A box warp: the half extents scaled by the matrix's row lengths (at least
// 0.0001 in Havok space), centred half a box along the warp's -z.
// PON_FIXTURE mk: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:{0x4E400100|0x4E500100}
// PON_FIXTURE mk: poke=0x4F000110:0x40700100 execute=0x0011012B execute=0x0010F131 execute=0x0010F11E
// PON_FIXTURE mk: execute=0x0010F0FB execute=0x001F91A8 execute=0x00111D73 execute=0x000FCABB execute=0x001AD310
// PON_FIXTURE mk: poke=0x40100100:{0x3F800000|0x40000000} poke=0x40100104:0 poke=0x40100114:{0x3F800000|0x3F000000}
// PON_FIXTURE mk: poke=0x40100120:0x3F800000 poke=0x40100128:{0x3F800000|0x40400000} poke=0x40100130:0x42C80000
// PON_FIXTURE mk: poke=0x40100134:0x41200000 poke=0x40100138:0xC2480000
// PON_FIXTURE mk: poke=0x4E400106:{1|2} poke=0x4E500106:{1|2} poke=0x4E400100:0x4E600000 poke=0x4E500100:0x4E600000
// PON_FIXTURE mk: poke=0x4E600000:0x0016F10B deref=0x0010A81F:1:64 deref=0x0010F236:2:12 deref=0x0016F10B:0:0
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,0x40200100,{0|1} ret=ptr use=mk
// PON_TEST: poke=0x40200100:{0x42480000|0} poke=0x40200104:0x41A00000 poke=0x40200108:{0x42C80000|0xC1200000|0}
// PON_TEST: deref=0x0019B0D0:0:16
PON_FUNC(0x0010F891) SX2SimpleSpaceWarp* SX2Physics::CreateBoxWarpPhantom(void* warp, const Mat4* m,
                                                                         const Vec3* halfExtents, s32 useOverlaps) {
    hkShapePhantomCinfo info;
    Mat4 mm(*m);
    f32 lz = (f32)((SXVec4*)&mm.m[8])->Normalize();
    f32 ly = (f32)((SXVec4*)&mm.m[4])->Normalize();
    f32 lx = (f32)((SXVec4*)&mm.m[0])->Normalize();
    f32 hz = lz * halfExtents->z;
    Vec3 offset;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = 0.0f - hz;
    Vec3 r;
    mm.RotateVector(&offset, &r);
    mm.m[12] = mm.m[12] + r.x;
    mm.m[13] = mm.m[13] + r.y;
    mm.m[14] = mm.m[14] + r.z;
    Mat4 h = GameToHavokMatrix_0010A81F(&mm);
    hkVector4 extents;
    extents.m_quad = (hkQuadReal){lx * halfExtents->x, halfExtents->y * ly, hz, 1.0f};
    hkVector4 he;
    GameToHavokPoint(&he, &extents);
    he.m_quad = __builtin_ia32_maxps(
        (hkQuadReal)((hkQuadInt)he.m_quad & (hkQuadInt){0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF}),
        (hkQuadReal){0.0001f, 0.0001f, 0.0001f, 0.0f});
    hkBoxShape* shape = new hkBoxShape(he, g_hkBoxRadius_002E4784);
    return AddWarpPhantom(this, &info, shape, &h, (SXSpaceWarpView*)warp, &offset, useOverlaps);
}

// A sphere warp: the radius scaled by the z row's length (the Havok-space x
// length of the scaled radii), centred half a radius along the warp's +z.
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,{0x42480000|0x41200000|0},{0|1} ret=ptr use=mk
// PON_TEST: deref=0x000FCABB:1:16
PON_FUNC(0x0010FB2E) SX2SimpleSpaceWarp* SX2Physics::CreateSphereWarpPhantom(void* warp, const Mat4* m, f32 radius,
                                                                            s32 useOverlaps) {
    hkShapePhantomCinfo info;
    Mat4 mm(*m);
    f32 lz = (f32)((SXVec4*)&mm.m[8])->Normalize();
    f32 ly = (f32)((SXVec4*)&mm.m[4])->Normalize();
    f32 lx = (f32)((SXVec4*)&mm.m[0])->Normalize();
    f32 rz = lz * radius;
    Vec3 offset;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = rz * 0.5f;
    Vec3 r;
    mm.RotateVector(&offset, &r);
    mm.m[12] = mm.m[12] + r.x;
    mm.m[13] = mm.m[13] + r.y;
    mm.m[14] = mm.m[14] + r.z;
    Mat4 h = GameToHavokMatrix_0010A81F(&mm);
    hkVector4 radii;
    radii.m_quad = (hkQuadReal){lx * radius, ly * radius, rz, 1.0f};
    hkVector4 hr;
    GameToHavokPoint(&hr, &radii);
    f32 hradius = (f32)fabs(hr.m_quad[0]);
    hkSphereShape* shape = new hkSphereShape(hradius);
    return AddWarpPhantom(this, &info, shape, &h, (SXSpaceWarpView*)warp, &offset, useOverlaps);
}
