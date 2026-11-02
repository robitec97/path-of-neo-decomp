// hkRigidBodyDeactivators.cpp - Havok library (hkdynamics): the rigid body
// deactivators (0x001B3300-0x001B331F, 0x001B3A50-0x001B3E3F,
// 0x001B6570-0x001B6703).
//
// Library code reconstructed from the binary (no RTTI). Names from Havok's
// reflection strings: "hkEntityDeactivator", "hkRigidBodyDeactivator",
// "hkFakeRigidBodyDeactivator", "hkSpatialRigidBodyDeactivator" (0x002B33F0,
// 0x002B3404, 0x002B3434, 0x002B3530), the members of the spatial one's
// construction info (0x002B3450: radiusSqrd, minHighFrequencyTranslation,
// minHighFrequencyRotation, minLowFrequencyTranslation, minLowFrequencyRotation
// at +0 / +4 / +8 / +0xC / +0x10) and the DeactivatorType enum
// ("DEACTIVATOR_NEVER" 1, "DEACTIVATOR_SPATIAL" 2: slot 7 of the two vftables
// is the folded `return 1` 0x001AC3E0 / `return 2` 0x001ACCA0). Method names
// are hypotheses.
//
// The objects are hkSerializables (memory class 0x26). The fake deactivator
// (vftable 0x002B314C, 8 bytes) never deactivates; the library keeps one
// static instance (0x0037B70C, built by the static initializer 0x0021AD20).
// The spatial deactivator (vftable 0x002B3204, 0x60 bytes) samples the body's
// position and rotation (high- and low-frequency, island slots 5 / 6) and
// answers true while both stay within their thresholds. Their class
// descriptions (0x0037B764 / 0x0037B78C) point at the cinfo function tables
// 0x002B341C / 0x002B34A0.
#include "havok/hkdynamics/motion/hkMotions.h"

// ---- the objects ----------------------------------------------------------------------------
// The spatial deactivator's construction info (0x14 bytes, reflection 0x002B3450).
struct hkSpatialRigidBodyDeactivatorCinfo {
    f32 m_radiusSqrd;                    // 0x00
    f32 m_minHighFrequencyTranslation;   // 0x04
    f32 m_minHighFrequencyRotation;      // 0x08
    f32 m_minLowFrequencyTranslation;    // 0x0C
    f32 m_minLowFrequencyRotation;       // 0x10
};
PON_SIZE(hkSpatialRigidBodyDeactivatorCinfo, 0x14);

// The fields of hkSerializable the constructors set (the vftable is stored
// explicitly; the size at +4 comes from the class allocator).
struct hkDeactivatorHeader {
    const void* const* m_vtable;   // 0x00
    u16 m_memSizeAndFlags;         // 0x04
    s16 m_referenceCount;          // 0x06
};
PON_SIZE(hkDeactivatorHeader, 8);

struct hkSpatialRigidBodyDeactivator : public hkDeactivatorHeader {
    f32 m_radiusSqrd;                      // 0x08: half the shape's AABB diagonal, squared (-1 without a shape)
    u32 m_0C;
    hkVector4 m_highFrequencyPosition;     // 0x10: the samples (FLT_MAX / identity until the first check)
    hkQuaternion m_highFrequencyRotation;  // 0x20
    hkVector4 m_lowFrequencyPosition;      // 0x30
    hkQuaternion m_lowFrequencyRotation;   // 0x40
    f32 m_minHighFrequencyTranslation;     // 0x50
    f32 m_minHighFrequencyRotation;        // 0x54
    f32 m_minLowFrequencyTranslation;      // 0x58
    f32 m_minLowFrequencyRotation;         // 0x5C
};
PON_OFFSET(hkSpatialRigidBodyDeactivator, m_highFrequencyPosition, 0x10);
PON_OFFSET(hkSpatialRigidBodyDeactivator, m_minHighFrequencyTranslation, 0x50);
PON_SIZE(hkSpatialRigidBodyDeactivator, 0x60);

enum { HK_MEMCLASS_DEACTIVATOR = 0x26 };

// ---- data and other files' functions ------------------------------------------------------------
extern const void* const g_hkFakeRigidBodyDeactivatorVftable_002B314C[];
PON_REF(0x002B314C, &g_hkFakeRigidBodyDeactivatorVftable_002B314C);
extern const void* const g_hkSpatialRigidBodyDeactivatorVftable_002B3204[];
PON_REF(0x002B3204, &g_hkSpatialRigidBodyDeactivatorVftable_002B3204);
extern hkClass g_hkFakeRigidBodyDeactivatorClass_0037B764;
PON_REF(0x0037B764, &g_hkFakeRigidBodyDeactivatorClass_0037B764);
extern hkClass g_hkSpatialRigidBodyDeactivatorClass_0037B78C;
PON_REF(0x0037B78C, &g_hkSpatialRigidBodyDeactivatorClass_0037B78C);
// The identity transform (4x4 identity; also the axes, hkcollide.h).
extern const hkTransform g_hkIdentityTransform_002E47C0;
PON_REF(0x002E47C0, &g_hkIdentityTransform_002E47C0);

// ---- the functions of this file (declared for the calls between them) ------------------------
void __thiscall hkSerializable_Dtor_001B3D10(void* self);
x87 __thiscall hkSpatialRigidBodyDeactivator_calcRadiusSqrd_001B3C50(hkSpatialRigidBodyDeactivator* self,
                                                                     const hkShape* shape);
hkSpatialRigidBodyDeactivator* __thiscall hkSpatialRigidBodyDeactivator_ctor_001B3DD0(
    hkSpatialRigidBodyDeactivator* self, const hkSpatialRigidBodyDeactivatorCinfo& info);
void __thiscall hkSpatialRigidBodyDeactivator_getCinfo_001B3A50(const hkSpatialRigidBodyDeactivator* self,
                                                                hkSpatialRigidBodyDeactivatorCinfo& info);
void __thiscall hkSpatialRigidBodyDeactivator_updateFromCinfo_001B3A80(hkSpatialRigidBodyDeactivator* self,
                                                                       const hkSpatialRigidBodyDeactivatorCinfo& info);
void* __thiscall hkEmptyCtor_001B6570(void* self);
void* __thiscall hkRigidBodyDeactivatorCinfo_ctor_001B6580(void* self);

// The motion of a body (the entity's +0x3C) as the library sees it.
static inline const hkRigidMotion* hkBodyMotion(const hkEntity* entity) {
    return (const hkRigidMotion*)entity->m_motion;
}

// The thresholds and samples of a new spatial deactivator.
static inline void hkInitSamples(hkSpatialRigidBodyDeactivator* self) {
    hkQuadReal big = hkQuadSplat(3.40282347e+38f);
    self->m_highFrequencyPosition.m_quad = big;
    self->m_lowFrequencyPosition.m_quad = big;
    self->m_highFrequencyRotation.m_vec.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 1.0f};
    self->m_lowFrequencyRotation.m_vec.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 1.0f};
}

// One check (high or low frequency): true while the body stayed within
// `minTranslation` of the position sample (squared distance against the x87
// square) and its rotation within `minRotation` (the quaternion difference
// squared times the radius squared); otherwise the samples are reset to the
// body's current position and rotation.
static inline hkBool* hkCheckSamples(hkSpatialRigidBodyDeactivator* self, hkBool* result, const hkEntity* entity,
                                     hkVector4& position, hkQuaternion& rotation, f32 minTranslation,
                                     f32 minRotation) {
    const hkRigidMotion* motion = hkBodyMotion(entity);
    x87 t = minTranslation;
    x87 t2 = t * t;
    hkQuadReal d = position.m_quad - motion->m_transform.m_translation.m_quad;
    d = d * d;
    f32 distanceSqrd = d[2] + (d[1] + d[0]);
    hkQuadReal current = motion->m_rotation.m_vec.m_quad;
    hkQuadReal q = rotation.m_vec.m_quad - current;
    q = q * q;
    hkQuadReal s = HK_SHUF(q, 2, 3, 0, 1) + q;
    s = s + HK_SHUF(s, 1, 0, 3, 2);
    f32 rotationSqrd = s[0];
    if ((x87)distanceSqrd < t2) {
        x87 r = minRotation;
        if (r * r > (x87)rotationSqrd * self->m_radiusSqrd) {
            result->m_bool = 1;
            return result;
        }
    }
    rotation.m_vec.m_quad = current;
    position = hkBodyMotion(entity)->m_transform.m_translation;
    result->m_bool = 0;
    return result;
}

// ---- test fixtures --------------------------------------------------------------------------------
// "spatial": `this` is a spatial deactivator: radius squared, samples near the
// body's position and rotation, thresholds (the defaults, 0.5, NaN, 0).
// PON_FIXTURE spatial: poke=0x4F000108:{0x3F800000|0x40800000|0x3E800000}
// PON_FIXTURE spatial: poke=0x4F000110:{0x3F800000|0} poke=0x4F000114:0x40000000 poke=0x4F000118:0x40400000 poke=0x4F00011C:0
// PON_FIXTURE spatial: poke=0x4F000120:0 poke=0x4F000124:0 poke=0x4F000128:0 poke=0x4F00012C:0x3F800000
// PON_FIXTURE spatial: poke=0x4F000130:{0x3F800000|0} poke=0x4F000134:0x40000000 poke=0x4F000138:0x40400000 poke=0x4F00013C:0
// PON_FIXTURE spatial: poke=0x4F000140:0 poke=0x4F000144:0 poke=0x4F000148:0 poke=0x4F00014C:0x3F800000
// PON_FIXTURE spatial: poke=0x4F000150:{0x3C23D70A|0x3F000000|0x7FC00000|0x3C23D70A}
// PON_FIXTURE spatial: poke=0x4F000154:{0|0|0x3BA3D70A|0x3E4CCCCD|0x7FC00000|0x3F000000}
// PON_FIXTURE spatial: poke=0x4F000158:{0x3DCCCCCD|0x3F000000|0x7FC00000|0x3C23D70A}
// PON_FIXTURE spatial: poke=0x4F00015C:{0|0|0x3BA3D70A|0x3E4CCCCD|0x7FC00000|0x3F000000}
// "body": the entity (argument 2) and its motion: position and rotation at,
// near (exactly the threshold away) or far from the samples.
// PON_FIXTURE body: poke=0x4010013C:0x40200100
// PON_FIXTURE body: poke=0x402001B0:{0x3F800000|0x3C23D70A|0x3F8020C5|0x41200000|0x3F800000|0x3F80624E|0x3DCCCCCD}
// PON_FIXTURE body: poke=0x402001B4:{0x40000000|0x40000000|0x40000000|0x40000000|0x7FC00000|0x40000000}
// PON_FIXTURE body: poke=0x402001B8:0x40400000 poke=0x402001BC:{0|0x3F800000}
// PON_FIXTURE body: poke=0x40200130:{0|0|0x3C23D70A|0x3E4CCCCD} poke=0x40200134:{0|0|0x3E4CCCCD|0x3A83126F}
// PON_FIXTURE body: poke=0x40200138:{0|0|0x3B449BA6} poke=0x4020013C:{0x3F800000|0x3F800000|0x3F7AD42C|0x3F7FFFAC|0x7FC00000}

// ---- the fake deactivator ---------------------------------------------------------------------

// Slots 5 and 6 of the fake deactivator (high / low frequency): never
// deactivate. Folded.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr seeds=8
PON_FUNC(0x001B3300) hkBool* __thiscall hkFakeRigidBodyDeactivator_shouldDeactivate_001B3300(void* self,
                                                                                            hkBool* result,
                                                                                            const hkEntity* entity) {
    result->m_bool = 0;
    return result;
}

// The constructor (out of line: the static instance 0x0037B70C).
// PON_TEST: conv=thiscall ret=ptr seeds=8
PON_FUNC(0x001B3310) void* __thiscall HavokObject_Ctor_001B3310(void* self) {
    hkDeactivatorHeader* d = (hkDeactivatorHeader*)self;
    d->m_referenceCount = 1;
    d->m_vtable = g_hkFakeRigidBodyDeactivatorVftable_002B314C;
    return self;
}

// ---- the spatial deactivator --------------------------------------------------------------------

// The cinfo table's getCinfo (through 0x001B6610).
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B3A50) void __thiscall hkSpatialRigidBodyDeactivator_getCinfo_001B3A50(
    const hkSpatialRigidBodyDeactivator* self, hkSpatialRigidBodyDeactivatorCinfo& info) {
    info.m_minHighFrequencyTranslation = self->m_minHighFrequencyTranslation;
    info.m_minHighFrequencyRotation = self->m_minHighFrequencyRotation;
    info.m_minLowFrequencyTranslation = self->m_minLowFrequencyTranslation;
    info.m_minLowFrequencyRotation = self->m_minLowFrequencyRotation;
    info.m_radiusSqrd = self->m_radiusSqrd;
}

// The cinfo table's updateFromCinfo (through 0x001B6620).
// PON_TEST: conv=thiscall args=ptr ret=void seeds=8
PON_FUNC(0x001B3A80) void __thiscall hkSpatialRigidBodyDeactivator_updateFromCinfo_001B3A80(
    hkSpatialRigidBodyDeactivator* self, const hkSpatialRigidBodyDeactivatorCinfo& info) {
    self->m_minHighFrequencyTranslation = info.m_minHighFrequencyTranslation;
    self->m_minHighFrequencyRotation = info.m_minHighFrequencyRotation;
    self->m_minLowFrequencyTranslation = info.m_minLowFrequencyTranslation;
    self->m_minLowFrequencyRotation = info.m_minLowFrequencyRotation;
    self->m_radiusSqrd = info.m_radiusSqrd;
}

// Slot 5: the high-frequency check (hidden result pointer explicit).
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr seeds=400 use=spatial use=body
PON_FUNC(0x001B3AB0) hkBool* __thiscall hkSpatialRigidBodyDeactivator_shouldDeactivateHighFrequency_001B3AB0(
    hkSpatialRigidBodyDeactivator* self, hkBool* result, const hkEntity* entity) {
    return hkCheckSamples(self, result, entity, self->m_highFrequencyPosition, self->m_highFrequencyRotation,
                          self->m_minHighFrequencyTranslation, self->m_minHighFrequencyRotation);
}

// Slot 6: the low-frequency check.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr seeds=400 use=spatial use=body
PON_FUNC(0x001B3B80) hkBool* __thiscall hkSpatialRigidBodyDeactivator_shouldDeactivateLowFrequency_001B3B80(
    hkSpatialRigidBodyDeactivator* self, hkBool* result, const hkEntity* entity) {
    return hkCheckSamples(self, result, entity, self->m_lowFrequencyPosition, self->m_lowFrequencyRotation,
                          self->m_minLowFrequencyTranslation, self->m_minLowFrequencyRotation);
}

// The radius squared from the shape's AABB under the identity (half the
// diagonal, squared), -1 without a shape; returned unrounded in ST0 (the stored
// value reloaded).
// PON_TEST: conv=thiscall args={0x40000100|0} ret=double poke=0x40000100:0x002B1610
// PON_TEST: out=0x0019AE20:2@0:float out=0x0019AE20:2@4:float out=0x0019AE20:2@8:float
// PON_TEST: out=0x0019AE20:2@0x10:float out=0x0019AE20:2@0x14:float out=0x0019AE20:2@0x18:float
PON_FUNC(0x001B3C50) x87 __thiscall hkSpatialRigidBodyDeactivator_calcRadiusSqrd_001B3C50(
    hkSpatialRigidBodyDeactivator* self, const hkShape* shape) {
    if (shape != NULL) {
        hkAabb aabb;
        const_cast<hkShape*>(shape)->getAabb(g_hkIdentityTransform_002E47C0, 0.0f, aabb);
        hkQuadReal half = hkQuadSplat(0.5f) * (aabb.m_max.m_quad - aabb.m_min.m_quad);
        hkQuadReal sq = half * half;
        self->m_radiusSqrd = sq[2] + (sq[1] + sq[0]);
    } else {
        self->m_radiusSqrd = -1.0f;
    }
    return self->m_radiusSqrd;
}

// The deactivators' deleting destructor (slot 0 of 0x002B314C and 0x002B3204):
// memory class 0x26.
// PON_TEST: conv=thiscall args={0|1} ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000104:{0x8|0x60|0x8060}
PON_FUNC(0x001B3CE0) void* __thiscall hkRigidBodyDeactivator_deletingDtor_001B3CE0(void* self, unsigned int flags) {
    hkSerializable_Dtor_001B3D10(self);
    if (flags & 1)
        g_hkMemory_0037B1A0->deallocateChunk(self, ((hkDeactivatorHeader*)self)->m_memSizeAndFlags,
                                             HK_MEMCLASS_DEACTIVATOR);
    return self;
}

// A destructor that is hkSerializable's (a jump to 0x000FF158): the
// deactivators', hkClass's and the shapes' (folded).
// PON_TEST: conv=thiscall ret=void seeds=4
PON_FUNC(0x001B3D10) void __thiscall hkSerializable_Dtor_001B3D10(void* self) {
    ((hkSerializable*)self)->hkSerializable::~hkSerializable();
}

// The constructor from a body (the rigid body's constructor): default
// thresholds, empty samples, the radius from the body's shape.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001B3D20) hkSpatialRigidBodyDeactivator* __thiscall hkSpatialRigidBodyDeactivator_ctor_001B3D20(
    hkSpatialRigidBodyDeactivator* self, const hkEntity* entity) {
    self->m_referenceCount = 1;
    self->m_vtable = g_hkSpatialRigidBodyDeactivatorVftable_002B3204;
    self->m_minHighFrequencyTranslation = 0.01f;
    self->m_minHighFrequencyRotation = 0.005f;
    self->m_minLowFrequencyTranslation = 0.1f;
    self->m_minLowFrequencyRotation = 0.2f;
    hkInitSamples(self);
    hkSpatialRigidBodyDeactivator_calcRadiusSqrd_001B3C50(self, entity->m_collidable.m_shape);
    return self;
}

// The constructor from a construction info (the class description's create function).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001B3DD0) hkSpatialRigidBodyDeactivator* __thiscall hkSpatialRigidBodyDeactivator_ctor_001B3DD0(
    hkSpatialRigidBodyDeactivator* self, const hkSpatialRigidBodyDeactivatorCinfo& info) {
    self->m_referenceCount = 1;
    self->m_vtable = g_hkSpatialRigidBodyDeactivatorVftable_002B3204;
    self->m_minHighFrequencyTranslation = info.m_minHighFrequencyTranslation;
    self->m_minHighFrequencyRotation = info.m_minHighFrequencyRotation;
    self->m_minLowFrequencyTranslation = info.m_minLowFrequencyTranslation;
    self->m_minLowFrequencyRotation = info.m_minLowFrequencyRotation;
    hkInitSamples(self);
    self->m_radiusSqrd = info.m_radiusSqrd;
    return self;
}

// ---- reflection: construction info and the cinfo function tables ------------------------------

// An empty constructor (returns this; folded): the base of the deactivator
// construction infos, and the null collision filter's loaded-object
// constructor (0x00206EF0).
// PON_TEST: conv=thiscall ret=ptr seeds=4
PON_FUNC(0x001B6570) void* __thiscall hkEmptyCtor_001B6570(void* self) {
    return self;
}

// The deactivator construction info's constructor (empty; its base's is called).
// PON_TEST: conv=thiscall ret=ptr seeds=4
PON_FUNC(0x001B6580) void* __thiscall hkRigidBodyDeactivatorCinfo_ctor_001B6580(void* self) {
    hkEmptyCtor_001B6570(self);
    return self;
}

// The fake deactivator's slot 3: its class description.
// PON_TEST: conv=thiscall ret=ptr seeds=4
PON_FUNC(0x001B6590) const hkClass* __thiscall hkFakeRigidBodyDeactivator_getClassType_001B6590(const void* self) {
    return &g_hkFakeRigidBodyDeactivatorClass_0037B764;
}

// The fake deactivator's initCinfo (table 0x002B341C, cdecl): placement
// construction of the info, NULL tested.
// PON_TEST: args={0x40000100|0} ret=void seeds=8
PON_FUNC(0x001B65A0) void hkFakeRigidBodyDeactivator_initCinfo_001B65A0(void* info) {
    if (info != NULL)
        hkRigidBodyDeactivatorCinfo_ctor_001B6580(info);
}

// The fake deactivator's create function (table 0x002B341C, cdecl): a new
// 8-byte object (the inline constructor; no NULL test).
// PON_TEST: args=ptr ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4C100000
PON_FUNC(0x001B65E0) void* hkFakeRigidBodyDeactivator_create_001B65E0(const void* info) {
    hkDeactivatorHeader* d =
        (hkDeactivatorHeader*)g_hkMemory_0037B1A0->allocateChunk(sizeof(hkDeactivatorHeader), HK_MEMCLASS_DEACTIVATOR);
    d->m_memSizeAndFlags = sizeof(hkDeactivatorHeader);
    d->m_referenceCount = 1;
    d->m_vtable = g_hkFakeRigidBodyDeactivatorVftable_002B314C;
    return d;
}

// The spatial deactivator's getCinfo (table 0x002B34A0, cdecl: object, info).
// PON_TEST: args=ptr,ptr ret=void seeds=8
PON_FUNC(0x001B6610) void hkSpatialRigidBodyDeactivator_getCinfoFunc_001B6610(const void* object, void* info) {
    hkSpatialRigidBodyDeactivator_getCinfo_001B3A50((const hkSpatialRigidBodyDeactivator*)object,
                                                    *(hkSpatialRigidBodyDeactivatorCinfo*)info);
}

// The spatial deactivator's updateFromCinfo (table 0x002B34A0, cdecl: object, info).
// PON_TEST: args=ptr,ptr ret=void seeds=8
PON_FUNC(0x001B6620) void hkSpatialRigidBodyDeactivator_updateFromCinfoFunc_001B6620(void* object, const void* info) {
    hkSpatialRigidBodyDeactivator_updateFromCinfo_001B3A80((hkSpatialRigidBodyDeactivator*)object,
                                                           *(const hkSpatialRigidBodyDeactivatorCinfo*)info);
}

// The spatial deactivator's slot 3: its class description.
// PON_TEST: conv=thiscall ret=ptr seeds=4
PON_FUNC(0x001B6630) const hkClass* __thiscall hkSpatialRigidBodyDeactivator_getClassType_001B6630(const void* self) {
    return &g_hkSpatialRigidBodyDeactivatorClass_0037B78C;
}

// The spatial deactivator's create function (table 0x002B34A0, cdecl): a new
// 0x60-byte object from the info (no NULL test).
// PON_TEST: args=ptr ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4C100000
PON_FUNC(0x001B6640) void* hkSpatialRigidBodyDeactivator_create_001B6640(const void* info) {
    hkSpatialRigidBodyDeactivator* d = (hkSpatialRigidBodyDeactivator*)g_hkMemory_0037B1A0->allocateChunk(
        sizeof(hkSpatialRigidBodyDeactivator), HK_MEMCLASS_DEACTIVATOR);
    d->m_memSizeAndFlags = sizeof(hkSpatialRigidBodyDeactivator);
    return hkSpatialRigidBodyDeactivator_ctor_001B3DD0(d, *(const hkSpatialRigidBodyDeactivatorCinfo*)info);
}

// The spatial deactivator's initCinfo (table 0x002B34A0, cdecl): the default
// info (radius -1: computed from the shape), NULL tested.
// PON_TEST: args={0x40000100|0} ret=void seeds=8
PON_FUNC(0x001B66A0) void hkSpatialRigidBodyDeactivator_initCinfo_001B66A0(void* info) {
    if (info != NULL) {
        hkRigidBodyDeactivatorCinfo_ctor_001B6580(info);
        hkSpatialRigidBodyDeactivatorCinfo* c = (hkSpatialRigidBodyDeactivatorCinfo*)info;
        c->m_radiusSqrd = -1.0f;
        c->m_minHighFrequencyTranslation = 0.01f;
        c->m_minHighFrequencyRotation = 0.005f;
        c->m_minLowFrequencyTranslation = 0.1f;
        c->m_minLowFrequencyRotation = 0.2f;
    }
}
