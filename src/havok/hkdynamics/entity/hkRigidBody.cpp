// hkRigidBody.cpp - Havok dynamics library: the rigid body (0x001AE800-0x001AF69F).
//
// One object: its .rdata is hkRigidBody's vftable 0x002B258C (bound in
// config/symbols.d/hkWorld.tsv) and the motions' base vftable 0x002B25A0 with
// the sphere motions' 0x002B2620 / 0x002B26A0 (the other motions are in
// src/havok/hkdynamics/motion/hkMotions.cpp). Besides the body it holds the
// motions' base constructor, the sphere motions' constructors and the motion
// deleting destructor, the motion factory and an hkLocalArray instantiation.
// The class functions of hkRigidBody (0x001A6080-0x001A61E0) are in hkWorld.cpp.
// The world-side motion type changes (removeFixedEntity, moveEntityToFixedIsland,
// ...) are hkWorld's (hkWorld.cpp).
//
// Not reconstructed: the class operator deletes 0x001AE8A0 (memory class 0x26,
// the spatial deactivator) and 0x001AE8C0 (0x29, the motions), called only by
// exception-unwind funclets (0x002183A4 / 0x00218734 and 0x002183C4-0x00218487).
#include "havok/hkdynamics/motion/hkMotions.h"

// Names from the reflection strings: MotionType (MOTION_DYNAMIC 1 ... MOTION_FIXED
// 7, 0x002B1CE0-0x002B1DA0), DeactivatorType (DEACTIVATOR_NEVER 1,
// DEACTIVATOR_SPATIAL 2, 0x002B1DB0-0x002B1DFC).
enum {
    HK_MOTION_DYNAMIC = 1,
    HK_MOTION_SPHERE_INERTIA = 2,
    HK_MOTION_STABILIZED_SPHERE_INERTIA = 3,
    HK_MOTION_BOX_INERTIA = 4,
    HK_MOTION_STABILIZED_BOX_INERTIA = 5,
    HK_MOTION_KEYFRAMED = 6,
    HK_MOTION_FIXED = 7,
};
enum {
    HK_DEACTIVATOR_NEVER = 1,
    HK_DEACTIVATOR_SPATIAL = 2,
};
enum { HK_MEMCLASS_DEACTIVATOR = 0x26 };

// ---- the body's deactivator (hkEntity +0x54) --------------------------------------------------
// hkRigidBodyDeactivator ("hkRigidBodyDeactivator", class 0x0037B73C): a
// reference counted object; slot 7 is its DeactivatorType. Slots 5 / 6 are the
// world's deactivation checks.
class hkRigidBodyDeactivator : public hkSerializable {
public:
    virtual void vf05();
    virtual void vf06();
    virtual int getRigidBodyDeactivatorType();   // slot 7 (+0x1C)
};
static inline hkRigidBodyDeactivator*& hkDeactivatorOf(hkRigidBody* body) {
    return *(hkRigidBodyDeactivator**)&body->m_054;
}
// The shared "never" deactivator (hkFakeRigidBodyDeactivator; built by the
// static initializer 0x0021AD20, reference count at 0x0037B712).
extern hkRigidBodyDeactivator g_hkFakeRigidBodyDeactivator_0037B70C;
PON_REF(0x0037B70C, &g_hkFakeRigidBodyDeactivator_0037B70C);
// hkSpatialRigidBodyDeactivator's constructor for a body (0x60 bytes; outside this block).
hkRigidBodyDeactivator* __thiscall hkSpatialRigidBodyDeactivator_ctor_001B3D20(void* self, hkRigidBody* body);
PON_REF(0x001B3D20, &hkSpatialRigidBodyDeactivator_ctor_001B3D20);

// ---- library functions and data ----------------------------------------------------------------
// The keyframed motion's stored motion (folded with hkWorld::getC0: mov eax, [ecx + 0xC0]).
hkRigidMotion* __thiscall hkKeyframedRigidMotion_getStoredMotion_001A6870(const hkRigidMotion* motion);
PON_REF(0x001A6870, &hkKeyframedRigidMotion_getStoredMotion_001A6870);
// The identity transform (three axes, then (0, 0, 0, 1)).
extern const hkTransform g_hkIdentityTransform_002E47C0;
PON_REF(0x002E47C0, &g_hkIdentityTransform_002E47C0);
// The motions' vftables.
extern const void* const g_hkRigidMotionVftable_002B25A0[];
PON_REF(0x002B25A0, &g_hkRigidMotionVftable_002B25A0);
extern const void* const g_hkSphereMotionVftable_002B2620[];
PON_REF(0x002B2620, &g_hkSphereMotionVftable_002B2620);
extern const void* const g_hkStabilizedSphereMotionVftable_002B26A0[];
PON_REF(0x002B26A0, &g_hkStabilizedSphereMotionVftable_002B26A0);

static inline hkRigidMotion* hkMotionOf(const hkRigidBody* body) {
    return (hkRigidMotion*)body->m_motion;
}
static inline void hkSetVftableOf(void* object, const void* const* vftable) {
    *(const void* const**)object = vftable;
}
// |v|^2 of the xyz lanes, summed z + (y + x).
static inline f32 hkLengthSquared3(hkQuadReal v) {
    hkQuadReal p = v * v;
    return p[2] + (p[1] + p[0]);
}
// hkRigidBody::activate (inline): an inactive body in an island wakes it.
static inline void hkActivateIfInIsland(hkRigidBody* body) {
    hkBool active;
    if (!*body->isActive_001A61F0(&active) && body->m_island != NULL)
        body->activate_001A6210();
}
// A motion's memory (memory class 0x29; the class operator new stores the size).
static inline void* hkAllocateMotion(int nbytes) {
    hkRigidMotion* m = (hkRigidMotion*)g_hkMemory_0037B1A0->allocateChunk(nbytes, HK_MEMCLASS_MOTION);
    m->m_memSizeAndFlags = (u16)nbytes;
    return m;
}

hkRigidMotion* hkRigidBody_createMotion_001AED60(const hkQuaternion& rotation, const hkVector4& position, int type,
                                                f32 mass, const hkMatrix3& inertia, const hkVector4& centerOfMass);
void __thiscall hkRigidBody_setDeactivator_001AEAA0(hkRigidBody* self, int type);
void __thiscall hkRigidBody_updateMotionRadius_001AEBA0(hkRigidBody* self);
void __thiscall hkRigidBody_setMotionType_001AF260(hkRigidBody* self, s32 type);
void __thiscall hkRigidBody_setMotionFromCinfo_001AF570(hkRigidBody* self, const hkRigidBodyCinfo* info);

// ---- hkRigidBody -----------------------------------------------------------------------------
// The destructor: a keyframed or fixed motion's stored motion, then the motion
// (deleted through their vftables), then ~hkEntity.
// PON_TEST: conv=thiscall ret=void poke=0x4F00013C:0x40100100 poke=0x40100100:0x002B3180
// PON_TEST: stub=0x0019AD30:{6|7|1|6|7}/{7|6|1|1|7} stub=0x001A6870:{0x40200100|0|0x40200100}
// PON_TEST: poke=0x40200100:0x002B3328
PON_FUNC(0x001AE800) hkRigidBody::~hkRigidBody() {
    hkRigidMotion* motion = hkMotionOf(this);
    if (motion->getType() == HK_MOTION_KEYFRAMED) {
        hkRigidMotion* stored = hkKeyframedRigidMotion_getStoredMotion_001A6870(motion);
        if (stored != NULL)
            delete stored;
    }
    if (hkMotionOf(this)->getType() == HK_MOTION_FIXED) {
        hkRigidMotion* stored = hkKeyframedRigidMotion_getStoredMotion_001A6870(motion);
        if (stored != NULL)
            delete stored;
    }
    if (motion != NULL)
        delete motion;
}

// ---- the motions' base and the sphere motions ----------------------------------------------------
// The motions' base constructor (vftable 0x002B25A0, all slots of the derived
// classes pure): at rest at the position (the previous and current centre of
// mass, the transform's translation) with the rotation (also as the transform's
// matrix), angular step factor 1, no damping, the centre of mass at the origin
// with no inverse mass.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x001AE8E0) hkRigidMotion* __thiscall hkRigidMotion_ctor_001AE8E0(hkRigidMotion* self,
                                                                         const hkVector4& position,
                                                                         const hkQuaternion& rotation) {
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    self->m_08 = 0;
    hkSetVftableOf(self, g_hkRigidMotionVftable_002B25A0);
    self->m_linearVelocity.m_quad = zero;
    self->m_angularVelocity.m_quad = zero;
    self->m_angularStepFactor = 1.0f;
    self->m_linearDamping = 0.0f;
    self->m_angularDamping = 0.0f;
    self->m_centerOfMassLocal.m_quad = zero;
    self->m_previousCenterOfMass.m_quad = position.m_quad;
    self->m_previousCenterOfMass.m_quad[3] = 0.0f;
    self->m_centerOfMassWorld.m_quad = position.m_quad;
    self->m_transform.m_translation.m_quad = position.m_quad;
    self->m_rotation.m_vec.m_quad = rotation.m_vec.m_quad;
    hkGetRotation(self->m_transform).setFromQuaternion(rotation);
    self->m_centerOfMassWorld.m_quad[3] = 0.0f;
    return self;
}

// The deleting destructor of the body (0x001AE980) is generated
// (config/generated_functions.d/hkRigidBody.tsv).

// The body's construction info: the entity's, then the motion's state,
// type, local inertia, mass (0 for no inverse mass), centre of mass and
// damping, the body's friction and restitution and the deactivator's type
// (never without one).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F00013C:0x40100100 poke=0x40100100:0x002B3180
// PON_TEST: poke=0x4010012C:{0|0x3F800000|0x40400000|0x80000000|0x7FC00000|0x3DCCCCCD|0x00000001}
// PON_TEST: stub=0x0019AD30:{4|7|1|0x105} poke=0x4F000154:{0|0x40300100} poke=0x40300100:0x002B3204
// PON_TEST: stub=0x001ACCA0:{1|2|0x102}
PON_FUNC(0x001AE9B0) void hkRigidBody::getCinfo(hkRigidBodyCinfo& cinfo) const {
    hkRigidBodyCinfoFields& info = hkFields(cinfo);
    hkEntity::getCinfo(info);
    info.m_position.m_quad = hkMotionOf(this)->m_transform.m_translation.m_quad;
    info.m_rotation.m_vec.m_quad = hkMotionOf(this)->m_rotation.m_vec.m_quad;
    info.m_linearVelocity.m_quad = hkMotionOf(this)->m_linearVelocity.m_quad;
    info.m_angularVelocity.m_quad = hkMotionOf(this)->m_angularVelocity.m_quad;
    info.m_motionType = (s8)hkMotionOf(this)->getType();
    hkMotionOf(this)->getInertiaLocal(info.m_inertiaTensor);
    f32 invMass = hkMotionOf(this)->m_centerOfMassLocal.m_quad[3];
    info.m_mass = invMass == 0.0f ? 0.0f : (f32)(1.0L / invMass);
    info.m_centerOfMass.m_quad = hkMotionOf(this)->m_centerOfMassLocal.m_quad;
    info.m_friction = m_friction;
    info.m_linearDamping = hkMotionOf(this)->m_linearDamping;
    info.m_angularDamping = hkMotionOf(this)->m_angularDamping;
    info.m_restitution = m_restitution;
    hkRigidBodyDeactivator* deactivator = hkDeactivatorOf(const_cast<hkRigidBody*>(this));
    info.m_rigidBodyDeactivatorType = deactivator != NULL ? (s8)deactivator->getRigidBodyDeactivatorType()
                                                          : (s8)HK_DEACTIVATOR_NEVER;
}

// Sets the deactivator by type (the game's hkRigidBody_SetMotionMode_001AEAA0):
// the shared never-deactivator or a new spatial deactivator for the body;
// nothing when the type is unchanged or unknown. The body holds a reference.
// PON_FIXTURE deact: poke=0x4F000154:{0|0x40300100|0x40300100} poke=0x40300100:0x002B3204
// PON_FIXTURE deact: poke=0x40300106:{1|2|1} stub=0x001ACCA0:{1|2|1|2}
// PON_FIXTURE deact: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
// PON_FIXTURE deact: stub=0x001B3D20:this poke=0x4E200100:0x002B3204 poke=0x4E200106:{1|0|2}
// PON_TEST: conv=thiscall args={1|2|0|3} ret=void use=deact seeds=96
PON_FUNC(0x001AEAA0) void __thiscall hkRigidBody_setDeactivator_001AEAA0(hkRigidBody* self, int type) {
    hkRigidBodyDeactivator*& deactivator = hkDeactivatorOf(self);
    if (deactivator != NULL && deactivator->getRigidBodyDeactivatorType() == type)
        return;
    if (type == HK_DEACTIVATOR_NEVER) {
        g_hkFakeRigidBodyDeactivator_0037B70C.addReference();
        if (deactivator != NULL)
            deactivator->removeReference();
        deactivator = &g_hkFakeRigidBodyDeactivator_0037B70C;
    } else if (type == HK_DEACTIVATOR_SPATIAL) {
        void* mem = g_hkMemory_0037B1A0->allocateChunk(0x60, HK_MEMCLASS_DEACTIVATOR);
        ((hkReferencedObject*)mem)->m_memSizeAndFlags = 0x60;
        hkRigidBodyDeactivator* spatial = hkSpatialRigidBodyDeactivator_ctor_001B3D20(mem, self);
        if (spatial != NULL)
            spatial->addReference();
        if (deactivator != NULL)
            deactivator->removeReference();
        deactivator = spatial;
        spatial->removeReference();
    }
}

// The motion's angular step factor (+0x0C): the radius of the shape's AABB
// (identity transform, no tolerance) plus the distance of its centre from the
// centre of mass (x87 sum).
// PON_TEST: conv=thiscall ret=void poke=0x4F00010C:0x40100100 poke=0x40100100:0x002B1610
// PON_TEST: out=0x0019AE20:2@0:float out=0x0019AE20:2@4:float out=0x0019AE20:2@8:float
// PON_TEST: out=0x0019AE20:2@0x10:float out=0x0019AE20:2@0x14:float out=0x0019AE20:2@0x18:float
// PON_TEST: poke=0x4F00013C:0x40200100
PON_FUNC(0x001AEBA0) void __thiscall hkRigidBody_updateMotionRadius_001AEBA0(hkRigidBody* self) {
    hkAabb aabb;
    self->m_collidable.m_shape->getAabb(g_hkIdentityTransform_002E47C0, 0.0f, aabb);
    hkRigidMotion* motion = hkMotionOf(self);
    hkQuadReal extent = aabb.m_max.m_quad - aabb.m_min.m_quad;
    f32 diameter = __builtin_ia32_sqrtss((hkQuadReal){hkLengthSquared3(extent), 0.0f, 0.0f, 0.0f})[0];
    hkQuadReal offset = hkQuadSplat(0.5f) * (aabb.m_min.m_quad + aabb.m_max.m_quad) - motion->m_centerOfMassLocal.m_quad;
    f32 distance = __builtin_ia32_sqrtss((hkQuadReal){hkLengthSquared3(offset), 0.0f, 0.0f, 0.0f})[0];
    motion->m_angularStepFactor = (f32)((x87)diameter * 0.5L + distance);
}

// MOTION_SPHERE_INERTIA's constructor (vftable 0x002B2620): no force, torque or
// saved velocities.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x001AEC80) hkSphereMotion* __thiscall hkSphereMotion_ctor_001AEC80(hkSphereMotion* self,
                                                                           const hkVector4& position,
                                                                           const hkQuaternion& rotation) {
    hkRigidMotion_ctor_001AE8E0(self, position, rotation);
    hkSetVftableOf(self, g_hkSphereMotionVftable_002B2620);
    u32* p = (u32*)&self->m_force;
    for (int i = 0; i < 16; i++)
        p[i] = 0;
    return self;
}

// MOTION_STABILIZED_SPHERE_INERTIA's constructor (vftable 0x002B26A0).
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x001AED10) hkStabilizedSphereMotion* __thiscall hkStabilizedSphereMotion_ctor_001AED10(
    hkStabilizedSphereMotion* self, const hkVector4& position, const hkQuaternion& rotation) {
    hkSphereMotion_ctor_001AEC80(self, position, rotation);
    hkSetVftableOf(self, g_hkStabilizedSphereMotionVftable_002B26A0);
    return (hkStabilizedSphereMotion*)self;
}

// Slot 0 of every motion vftable but the fixed one: hkBaseObject's (folded)
// destructor, then the motion operator delete (memory class 0x29) when flag & 1.
// PON_TEST: conv=thiscall args={0|1} ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000104:{0x100|0x110|0xD0}
PON_FUNC(0x001AED30) void* __thiscall hkRigidMotion_deletingDtor_001AED30(hkRigidMotion* self, unsigned int flags) {
    hkBaseObject_emptyDestructor_001835D0(self);
    if (flags & 1)
        g_hkMemory_0037B1A0->deallocateChunk(self, self->m_memSizeAndFlags, HK_MEMCLASS_MOTION);
    return self;
}

// The motion for a MotionType (/GL convention: the rotation in ECX, the position
// in EDI): MOTION_DYNAMIC is a sphere motion when the inertia's diagonal is
// nearly isotropic (the sum of its differences below a tenth of its sum, x87),
// else a box motion (the test's 1, 1, 0x3F9435E5 tells the unrounded tenth
// from a float one); unknown types are fixed. All but the keyframed motion
// get the inertia, centre of mass and mass.
// PON_FIXTURE cm: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
// PON_FIXTURE cm: poke=0x4E200100:0x002B3180 stub=0x001AEC80:0x4E200100 stub=0x001AED10:0x4E200100
// PON_FIXTURE cm: stub=0x001B5160:0x4E200100 stub=0x001B4C90:0x4E200100 stub=0x001B33F0:0x4E200100
// PON_FIXTURE cm: stub=0x001B4AE0:0x4E200100
// PON_FIXTURE cm: poke=0x40400100:{0x3F800000|0x3F800000|0x40000000|0x7FC00000|0x3F800000|0x3F800000}
// PON_FIXTURE cm: poke=0x40400114:{0x3F800000|0x3F8CCCCD|0x3F800000|0x3F800000|0x3F99999A|0x3F800001}
// PON_FIXTURE cm: poke=0x40400128:{0x3F800000|0x3F9435E5|0x3F800000|0x3F9435E5|0x3F866666|0x3F800002|0x3F9435E5}
// PON_TEST: args=0x40000100,0x40100100,{1|2|3|4|5|6|7|0|8|1|1},float,0x40400100,0x40500100 ret=ptr use=cm seeds=150
PON_FUNC(0x001AED60) hkRigidMotion* hkRigidBody_createMotion_001AED60(const hkQuaternion& rotation,
                                                                     const hkVector4& position, int type, f32 mass,
                                                                     const hkMatrix3& inertia,
                                                                     const hkVector4& centerOfMass) {
    hkRigidMotion* motion;
    switch (type) {
    case HK_MOTION_DYNAMIC: {
        x87 a = inertia(0, 0);
        x87 b = inertia(1, 1);
        x87 c = inertia(2, 2);
        f32 sum = (f32)((c + b) + a);
        f32 diffBC = (f32)__builtin_fabsl(b - c);
        f32 diffAC = (f32)__builtin_fabsl(a - c);
        x87 diff = (__builtin_fabsl(a - b) + diffAC) + diffBC;
        if (diff < (x87)sum * (x87)0.1f)
            motion = hkSphereMotion_ctor_001AEC80((hkSphereMotion*)hkAllocateMotion(0x100), position, rotation);
        else
            motion = hkBoxMotion_ctor_001B5160((hkBoxMotion*)hkAllocateMotion(0x110), position, rotation);
        break;
    }
    case HK_MOTION_SPHERE_INERTIA:
        motion = hkSphereMotion_ctor_001AEC80((hkSphereMotion*)hkAllocateMotion(0x100), position, rotation);
        break;
    case HK_MOTION_STABILIZED_SPHERE_INERTIA:
        motion = hkStabilizedSphereMotion_ctor_001AED10((hkStabilizedSphereMotion*)hkAllocateMotion(0x100), position,
                                                        rotation);
        break;
    case HK_MOTION_BOX_INERTIA:
        motion = hkBoxMotion_ctor_001B5160((hkBoxMotion*)hkAllocateMotion(0x110), position, rotation);
        break;
    case HK_MOTION_STABILIZED_BOX_INERTIA:
        motion = hkStabilizedBoxMotion_ctor_001B4C90((hkStabilizedBoxMotion*)hkAllocateMotion(0x110), position,
                                                     rotation);
        break;
    case HK_MOTION_KEYFRAMED:
        motion = hkKeyframedRigidMotion_ctor_001B33F0((hkKeyframedRigidMotion*)hkAllocateMotion(0xD0), position,
                                                      rotation);
        break;
    default:
        motion = hkFixedRigidMotion_ctor_001B4AE0((hkFixedRigidMotion*)hkAllocateMotion(0xD0), position, rotation);
        break;
    }
    if (type != HK_MOTION_KEYFRAMED) {
        motion->setInertiaLocal(inertia);
        motion->setCenterOfMassInLocal(centerOfMass);
        motion->setMass(mass);
    }
    return motion;
}

// The constructor from a construction info: a fixed body gets a fixed motion
// and nothing else; other bodies the motion of their type with the info's
// velocities (waking an inactive island), damping and deactivator, and the
// angular step factor from the shape. Then friction and restitution. The
// collidable's motion state is the motion's +0x60.
// PON_FIXTURE rb: stub=0x001AED60:0x4E300100 poke=0x4E300100:0x002B3180 stub=0x001B4AE0:this
// PON_FIXTURE rb: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
// PON_FIXTURE rb: stub=0x001A61F0:0x4E400100 poke=0x4E400100:{0|1|0} poke=0x4F000144:{0|0x40300100|0x40300100}
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr use=rb seeds=96
// PON_TEST: poke=0x400001B4:{0x0107|0x0201|0xFF04|0x0106|0x02FF|0x0102|0x0207} poke=0x4F00010C:{0|0x40500100}
PON_FUNC(0x001AEFC0) hkRigidBody::hkRigidBody(const void* cinfo) : hkEntity(*(const hkEntityCinfo*)cinfo) {
    const hkRigidBodyCinfoFields& info = hkFields(*(const hkRigidBodyCinfo*)cinfo);
    if (info.m_motionType == HK_MOTION_FIXED) {
        m_fixed = 1;
        hkRigidMotion* motion = hkFixedRigidMotion_ctor_001B4AE0((hkFixedRigidMotion*)hkAllocateMotion(0xD0),
                                                                 info.m_position, info.m_rotation);
        m_motion = (hkMotion*)motion;
        m_collidable.m_motion = (u8*)motion + 0x60;
    } else {
        m_motion = (hkMotion*)hkRigidBody_createMotion_001AED60(info.m_rotation, info.m_position, info.m_motionType,
                                                                info.m_mass, info.m_inertiaTensor,
                                                                info.m_centerOfMass);
        hkActivateIfInIsland(this);
        hkMotionOf(this)->setLinearVelocity(info.m_linearVelocity);
        hkActivateIfInIsland(this);
        hkMotionOf(this)->setAngularVelocity(info.m_angularVelocity);
        hkMotionOf(this)->m_linearDamping = info.m_linearDamping;
        hkMotionOf(this)->m_angularDamping = info.m_angularDamping;
        m_collidable.m_motion = (u8*)m_motion + 0x60;
        hkRigidBody_setDeactivator_001AEAA0(this, info.m_rigidBodyDeactivatorType);
        if (m_collidable.m_shape != NULL)
            hkRigidBody_updateMotionRadius_001AEBA0(this);
    }
    m_friction = info.m_friction;
    m_restitution = info.m_restitution;
}

// ---- hkLocalArray<hkConstraint*> (out of line here, with its own EH tables) --------------------
// PON_FIXTURE stack: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x4E000008:0x4D000000
// PON_FIXTURE stack: poke=0x4E00000C:{0|0x10|0x40|0x400} poke=0x4E000014:{0|0x4D000000|0xFFFFFFFF}
// PON_FIXTURE local: poke=0x4F00010C:{0x4D000000|0x4D000100} poke=0x4F000110:{0|1|3|16} poke=0x4F000108:{0x80000010|8|0}

// PON_TEST: conv=thiscall args={0|1|3|16} ret=ptr use=stack
template <> PON_FUNC(0x001AF130) hkLocalArray<hkConstraint*>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, (n * 4 + 15) & ~15);
}

// PON_TEST: conv=thiscall ret=void use=stack use=local
template <> PON_FUNC(0x001AF1C0) hkLocalArray<hkConstraint*>::~hkLocalArray() {
    hkLocalArray_destruct(this, (m_initialCapacity * 4 + 15) & ~15);
}

// ---- motion type changes ------------------------------------------------------------------------
// Sets the body's MotionType (the game's hkRigidBody_setMotionType_001AF260).
// Between dynamic types the motion is replaced by one of the new type with the
// old one's state (MOTION_DYNAMIC keeps the motion). A keyframed or fixed body
// keeps its dynamic motion as its stored motion: going back restores it
// (replaced if its type differs) with the keyframed motion's state; a body
// that never had one cannot become dynamic. In a world, a body leaving
// MOTION_FIXED moves out of the fixed island with its constraints and one
// becoming fixed moves into it; the body is re-inserted afterwards.
// PON_FIXTURE mt: poke=0x4F00013C:0x40100100 poke=0x40100100:0x002B3180
// PON_FIXTURE mt: stub=0x0019AD30:{1|4|6|7|2|6|7|5|6|1|6}/{2|4|1|5|6}
// PON_FIXTURE mt: stub=0x001A6870:{0x40600100|0|0x40600100}/0x40600100 poke=0x40600100:0x002B3180
// PON_FIXTURE mt: poke=0x4F000108:{0|0x40400100|0x40400100|0x40400100}
// PON_FIXTURE mt: stub=0x001AED60:0x4E300100 poke=0x4E300100:0x002B3180 stub=0x001B4AE0:this stub=0x001B33F0:this
// PON_FIXTURE mt: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
// PON_FIXTURE mt: poke=0x4E200100:0x002B3180 stub=0x000FA33E:f{2.5|0.10000000149|0}
// PON_TEST: conv=thiscall args={1|2|4|6|7|5|3} ret=void use=mt seeds=240
PON_FUNC(0x001AF260) void __thiscall hkRigidBody_setMotionType_001AF260(hkRigidBody* self, s32 newType) {
    int oldType = hkMotionOf(self)->getType();
    if (oldType == newType)
        return;
    bool newDynamic = !(newType == HK_MOTION_FIXED || newType == HK_MOTION_KEYFRAMED);
    bool oldDynamic = !(oldType == HK_MOTION_FIXED || oldType == HK_MOTION_KEYFRAMED);
    if (newDynamic && !oldDynamic && hkKeyframedRigidMotion_getStoredMotion_001A6870(hkMotionOf(self)) == NULL)
        return;
    hkWorld* world = self->m_world;
    hkLocalArray<hkConstraint*> constraints(16);
    if (world != NULL) {
        if (oldType == HK_MOTION_FIXED)
            world->removeFixedEntity(self, constraints);
        if (newType == HK_MOTION_FIXED)
            world->moveEntityToFixedIsland(self);
    }
    if (newDynamic) {
        if (oldDynamic) {
            if (newType != HK_MOTION_DYNAMIC) {
                hkRigidMotion* old = hkMotionOf(self);
                hkMatrix3 inertia;
                old->getInertiaLocal(inertia);
                hkRigidMotion* motion = hkRigidBody_createMotion_001AED60(
                    old->m_rotation, old->m_transform.m_translation, newType, (f32)((hkMotion*)old)->getMass(),
                    inertia, old->m_centerOfMassLocal);
                old->getMotionStateCopy(motion);
                motion->m_linearDamping = old->m_linearDamping;
                motion->m_angularDamping = old->m_angularDamping;
                self->m_motion = (hkMotion*)motion;
                delete old;
            }
        } else {
            hkRigidMotion* keyframed = hkMotionOf(self);
            self->m_motion = (hkMotion*)hkKeyframedRigidMotion_getStoredMotion_001A6870(keyframed);
            if (hkMotionOf(self)->getType() != newType && newType != HK_MOTION_DYNAMIC) {
                hkRigidMotion* old = hkMotionOf(self);
                hkMatrix3 inertia;
                old->getInertiaLocal(inertia);
                hkRigidMotion* motion = hkRigidBody_createMotion_001AED60(
                    old->m_rotation, old->m_transform.m_translation, newType, (f32)((hkMotion*)old)->getMass(),
                    inertia, old->m_centerOfMassLocal);
                motion->m_linearDamping = old->m_linearDamping;
                motion->m_angularDamping = old->m_angularDamping;
                self->m_motion = (hkMotion*)motion;
                delete old;
            }
            keyframed->getMotionStateCopy(hkMotionOf(self));
            ((hkKeyframedRigidMotion*)keyframed)->setStoredMotion(NULL);
            delete keyframed;
        }
    } else {
        hkKeyframedRigidMotion* motion = (hkKeyframedRigidMotion*)hkAllocateMotion(0xD0);
        hkRigidMotion* old = hkMotionOf(self);
        if (newType == HK_MOTION_FIXED)
            motion = hkFixedRigidMotion_ctor_001B4AE0((hkFixedRigidMotion*)motion, old->m_transform.m_translation,
                                                      old->m_rotation);
        else
            motion = hkKeyframedRigidMotion_ctor_001B33F0(motion, old->m_transform.m_translation, old->m_rotation);
        if (oldDynamic) {
            motion->setStoredMotion(hkMotionOf(self));
            self->m_motion = (hkMotion*)motion;
        } else {
            old = hkMotionOf(self);
            if (hkKeyframedRigidMotion_getStoredMotion_001A6870(old) != NULL) {
                old->getMotionStateCopy(hkKeyframedRigidMotion_getStoredMotion_001A6870(old));
                motion->setStoredMotion(hkKeyframedRigidMotion_getStoredMotion_001A6870(old));
            }
            self->m_motion = (hkMotion*)motion;
            if (old != NULL)
                delete old;
        }
    }
    self->m_collidable.m_motion = (u8*)self->m_motion + 0x60;
    self->m_fixed = newType == HK_MOTION_FIXED;
    if (world != NULL) {
        if (oldType == HK_MOTION_FIXED)
            world->moveEntityFromFixedIsland(self, constraints);
        if (newType == HK_MOTION_FIXED)
            world->reinsertEntity(self);
    }
}

// The rigid body part of updateFromCinfo: the motion type, then (unless the
// body is fixed) velocities, inertia, centre of mass and mass (not keyframed),
// damping and a changed deactivator; friction and restitution.
// PON_FIXTURE uf: poke=0x4F00013C:0x40100100 poke=0x40100100:0x002B3180 stub=0x0019AD30:{7|1|4|1|6}/{1|6|4|6|1}
// PON_FIXTURE uf: stub=0x001A61F0:0x4E400100 poke=0x4E400100:{0|1|0}
// PON_FIXTURE uf: poke=0x4F000144:{0|0x40300100|0x40300100} poke=0x4F000154:{0|0x40500100|0x40500100}
// PON_FIXTURE uf: poke=0x40500100:0x002B3204 stub=0x001ACCA0:{1|2} poke=0x400001B4:{0x0101|0x0207|0x0206|0x0204}
// PON_TEST: conv=thiscall args=0x40000100 ret=void use=uf seeds=96
PON_FUNC(0x001AF570) void __thiscall hkRigidBody_setMotionFromCinfo_001AF570(hkRigidBody* self,
                                                                            const hkRigidBodyCinfo* cinfo) {
    const hkRigidBodyCinfoFields& info = hkFields(*cinfo);
    hkRigidBody_setMotionType_001AF260(self, info.m_motionType);
    if (hkMotionOf(self)->getType() != HK_MOTION_FIXED) {
        hkActivateIfInIsland(self);
        hkMotionOf(self)->setLinearVelocity(info.m_linearVelocity);
        hkActivateIfInIsland(self);
        hkMotionOf(self)->setAngularVelocity(info.m_angularVelocity);
        if (hkMotionOf(self)->getType() != HK_MOTION_KEYFRAMED) {
            hkMotionOf(self)->setInertiaLocal(info.m_inertiaTensor);
            hkMotionOf(self)->setCenterOfMassInLocal(info.m_centerOfMass);
            hkMotionOf(self)->setMass(info.m_mass);
        }
        hkMotionOf(self)->m_linearDamping = info.m_linearDamping;
        hkMotionOf(self)->m_angularDamping = info.m_angularDamping;
        hkRigidBodyDeactivator* deactivator = hkDeactivatorOf(self);
        if (deactivator == NULL || deactivator->getRigidBodyDeactivatorType() != info.m_rigidBodyDeactivatorType)
            hkRigidBody_setDeactivator_001AEAA0(self, info.m_rigidBodyDeactivatorType);
    }
    self->m_friction = info.m_friction;
    self->m_restitution = info.m_restitution;
}

// updateFromCinfo: the entity's part, then the body's.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001AF680) void hkRigidBody::updateFromCinfo(const hkRigidBodyCinfo& info) {
    hkEntity::setFromCinfo(hkFields(info));
    hkRigidBody_setMotionFromCinfo_001AF570(this, &info);
}
