// hkInertiaTensorComputer.cpp - Havok library (hkutilities): mass properties
// of solids (0x001BD9A0-0x001BE80F): sphere, box and capsule volumes, the
// parallel-axis shifts and the combination of several mass elements. No
// __FILE__ string; class and method names are descriptive (Havok's inertia
// tensor computer; hypotheses). The game declares three of them as
// hkInertiaTensorComputer_compute{Sphere,Box,Cylinder}VolumeMassProperties_*
// (SX2PhysicsLib.h; "Cylinder" is the capsule).
//
// Results are hkResults (0 success, 1 failure; the game's declarations ignore
// them). Float code: the scalar formulas are x87 (written with the x87 type,
// rounded where the original stores), the vectors SSE. 0x001BDE30 (the local
// mass element array's storage free) is reached only from exception unwinding
// (funclet 0x0021896B's table): not reconstructed.
#include "havok/hkdynamics/hkdynamics.h"

enum hkResult { HK_SUCCESS = 0, HK_FAILURE = 1 };

// A solid's mass properties placed in a body (0x90 bytes): the properties
// (SX2PhysicsLib.h's hkMassProperties, inertia about the centre of mass) and
// the transform from the element's space.
struct hkMassElement {
    hkMassElement();   // 0x001BD9A0
    hkMassProperties m_properties;   // 0x00
    hkTransform m_transform;         // 0x50
};
PON_SIZE(hkMassElement, 0x90);
PON_OFFSET(hkMassElement, m_transform, 0x50);

struct hkInertiaTensorComputer {
    static hkResult computeSphereVolumeMassProperties(f32 radius, f32 mass, hkMassProperties& result);   // 0x001BD9F0
    static hkResult computeBoxVolumeMassProperties(const hkVector4& halfExtents, f32 mass,
                                                   hkMassProperties& result);                       // 0x001BDA80
    static void shiftInertiaToCom(const hkVector4& shift, f32 mass, hkMatrix3& inertia);             // 0x001BDB30
    static void shiftInertiaFromCom(const hkVector4& shift, f32 mass, hkMatrix3& inertia);           // 0x001BDBD0
    static hkResult combineMassProperties(const hkArray<hkMassElement>& elements,
                                          hkMassProperties& result);                                  // 0x001BDC70
    static hkResult computeCapsuleVolumeMassProperties(const hkVector4& startAxis, const hkVector4& endAxis,
                                                       f32 radius, f32 mass, hkMassProperties& result);   // 0x001BDE60
};

// hkMath::acos (the game's out-of-line copy, SX2CharacterRigidBody.cpp): result
// unrounded in ST0.
x87 hkMath_acos_0010A8DB(f32 r);
PON_REF(0x0010A8DB, &hkMath_acos_0010A8DB);

static inline hkMatrix3& hkInertia(hkMassProperties& p) {
    return *(hkMatrix3*)&p.m_inertia[0];
}
static inline const hkMatrix3& hkInertia(const hkMassProperties& p) {
    return *(const hkMatrix3*)&p.m_inertia[0];
}
static inline void hkSetZero3(hkMatrix3& m) {
    m.m_col[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    m.m_col[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    m.m_col[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
}
// The mass element's copy: member by member (the padding at +0x08 is not copied).
static inline void hkMassElement_copy(hkMassElement* d, const hkMassElement* s) {
    d->m_properties.m_volume = s->m_properties.m_volume;
    d->m_properties.m_mass = s->m_properties.m_mass;
    d->m_properties.m_centerOfMass = s->m_properties.m_centerOfMass;
    for (int i = 0; i < 3; i++)
        d->m_properties.m_inertia[i] = s->m_properties.m_inertia[i];
    for (int i = 0; i < 3; i++)
        d->m_transform.m_rotation[i] = s->m_transform.m_rotation[i];
    d->m_transform.m_translation = s->m_transform.m_translation;
}
// hkArray<hkMassElement>::pushBack.
static inline void hkMassElementArray_pushBack(hkArray<hkMassElement>& a, const hkMassElement& e) {
    if (a.m_size == (a.m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(&a, sizeof(hkMassElement));
    hkMassElement* d = &a.m_data[a.m_size];
    a.m_size++;
    hkMassElement_copy(d, &e);
}

// ---- test fixtures ----------------------------------------------------------------------------
// The memory manager (hkMemory's vftable 0x002B045C).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// Two mass elements at 0x40400100 / 0x40400190 (an array's storage).
// PON_FIXTURE el: poke=0x40400100:{0x3F400000|0x40000000} poke=0x40400104:{0x3F800000|0x40200000|0xBF800000} poke=0x40400110:{0x3F841299|0xBEA2AB5E|0x00000000} poke=0x40400114:{0xBF76DE87|0x3D38B99C|0x00000000}
// PON_FIXTURE el: poke=0x40400118:{0xBEC2B1E4|0x3F914E0C|0x00000000} poke=0x4040011C:{0x00000000|0x3F800000} poke=0x40400120:{0x3F7AC785|0x3FBDB679} poke=0x40400124:{0x00000000|0x3DAAC434}
// PON_FIXTURE el: poke=0x40400128:{0x00000000|0x3ED0F42C} poke=0x4040012C:0x00000000 poke=0x40400130:{0x00000000|0x3B999432} poke=0x40400134:{0x3F6AD61F|0x4012AD61}
// PON_FIXTURE el: poke=0x40400138:{0x00000000|0x3DF26B72} poke=0x4040013C:0x00000000 poke=0x40400140:{0x00000000|0xBE7F7B44} poke=0x40400144:{0x00000000|0x3ED1CA43}
// PON_FIXTURE el: poke=0x40400148:{0x403CCE13|0x401CC6BD} poke=0x4040014C:0x00000000 poke=0x40400150:{0x3F800000|0x00000000|0x3F4CCCCD} poke=0x40400154:{0x00000000|0x3F800000|0x3F19999A}
// PON_FIXTURE el: poke=0x40400158:0x00000000 poke=0x4040015C:0x00000000 poke=0x40400160:{0x00000000|0xBF800000|0xBF19999A} poke=0x40400164:{0x3F800000|0x00000000|0x3F4CCCCD}
// PON_FIXTURE el: poke=0x40400168:0x00000000 poke=0x4040016C:0x00000000 poke=0x40400170:0x00000000 poke=0x40400174:0x00000000
// PON_FIXTURE el: poke=0x40400178:0x3F800000 poke=0x4040017C:0x00000000 poke=0x40400180:{0x4080B16F|0xBFF302D8} poke=0x40400184:{0x401317A2|0x407F41AA}
// PON_FIXTURE el: poke=0x40400188:{0x3FEB7FDB|0xBE8EA11A} poke=0x4040018C:{0x00000000|0x3F800000}
// PON_FIXTURE el: poke=0x40400190:{0x3F800000|0x40000000} poke=0x40400194:{0x3F000000|0x40400000|0x3E800000} poke=0x404001A0:{0x3E8DBAC3|0x3F9AC27C|0x00000000} poke=0x404001A4:{0xBFDFB076|0xBFC3A029|0x00000000}
// PON_FIXTURE el: poke=0x404001A8:{0x3F859CDF|0xBDE35DF1|0x00000000} poke=0x404001AC:{0x00000000|0x3F800000} poke=0x404001B0:{0x3F99B692|0x3F35786F} poke=0x404001B4:{0x00000000|0xBC46F4E0}
// PON_FIXTURE el: poke=0x404001B8:{0x00000000|0x3EC960DA} poke=0x404001BC:0x00000000 poke=0x404001C0:{0x00000000|0xBDE1ABEC} poke=0x404001C4:{0x3FEE47EF|0x4014C8D2}
// PON_FIXTURE el: poke=0x404001C8:{0x00000000|0x3E488869} poke=0x404001CC:0x00000000 poke=0x404001D0:{0x00000000|0xBE6F470B} poke=0x404001D4:{0x00000000|0x3E9A88FC}
// PON_FIXTURE el: poke=0x404001D8:{0x3FE83C75|0x3ECAFCA4} poke=0x404001DC:0x00000000 poke=0x404001E0:{0x3F800000|0x00000000|0x3F4CCCCD} poke=0x404001E4:{0x00000000|0x3F800000|0x3F19999A}
// PON_FIXTURE el: poke=0x404001E8:0x00000000 poke=0x404001EC:0x00000000 poke=0x404001F0:{0x00000000|0xBF800000|0xBF19999A} poke=0x404001F4:{0x3F800000|0x00000000|0x3F4CCCCD}
// PON_FIXTURE el: poke=0x404001F8:0x00000000 poke=0x404001FC:0x00000000 poke=0x40400200:0x00000000 poke=0x40400204:0x00000000
// PON_FIXTURE el: poke=0x40400208:0x3F800000 poke=0x4040020C:0x00000000 poke=0x40400210:{0xBFE9B0A8|0xC098DB5F} poke=0x40400214:{0x3FBF6B47|0xC09D0DEE}
// PON_FIXTURE el: poke=0x40400218:{0x4073FD5B|0x3FEEB308} poke=0x4040021C:{0x00000000|0x3F800000}

// Empty properties at the identity transform (the padding at +0x08 is left).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001BD9A0) hkMassElement::hkMassElement() {
    m_properties.m_volume = 0.0f;
    m_properties.m_mass = 0.0f;
    m_properties.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    hkSetZero3(hkInertia(m_properties));
    for (int i = 0; i < 3; i++)
        m_transform.m_rotation[i].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    m_transform.m_rotation[0].m_quad[0] = 1.0f;
    m_transform.m_rotation[1].m_quad[1] = 1.0f;
    m_transform.m_rotation[2].m_quad[2] = 1.0f;
    m_transform.m_translation.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
}

// A solid sphere: inertia 0.4 m r^2, volume 4/3 pi r^3 (failure for a mass or
// radius <= 0; NaN goes on).
// PON_TEST: args=float,float,ptr ret=int
PON_FUNC(0x001BD9F0) hkResult hkInertiaTensorComputer::computeSphereVolumeMassProperties(f32 radius, f32 mass,
                                                                                        hkMassProperties& result) {
    if (mass <= 0.0f || radius <= 0.0f)
        return HK_FAILURE;
    x87 r2 = (x87)radius * radius;
    hkMatrix3& inertia = hkInertia(result);
    hkSetZero3(inertia);
    f32 d = (f32)(((x87)mass * r2) * (x87)0.4f);
    inertia(0, 0) = d;
    inertia(1, 1) = d;
    inertia(2, 2) = d;
    result.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    result.m_mass = mass;
    result.m_volume = (f32)((r2 * radius) * (x87)4.18879032f);
    return HK_SUCCESS;
}

// A solid box from its half extents: inertia m/3 (b^2 + c^2) per axis (the z
// term from squares rounded to float), volume 8 x y z.
// PON_TEST: args=ptr,{0x3F800000|0x41200000|0x3DCCCCCD|0|0xBF800000|0x7FC00000},ptr ret=int
// PON_TEST: poke=0x40000100:{0x3F800000|0x3F8CCCCD|0x3E4CCCCD|0x42C80000} poke=0x40000104:{0x40000000|0x3F19999A|0x3DCCCCCD}
// PON_TEST: poke=0x40000108:{0x3F000000|0x3FB33333|0x41200000}
PON_FUNC(0x001BDA80) hkResult hkInertiaTensorComputer::computeBoxVolumeMassProperties(const hkVector4& halfExtents,
                                                                                     f32 mass,
                                                                                     hkMassProperties& result) {
    if (mass <= 0.0f)
        return HK_FAILURE;
    x87 x = halfExtents.m_quad[0];
    x87 y = halfExtents.m_quad[1];
    x87 z = halfExtents.m_quad[2];
    x87 k = (x87)mass * (x87)0.333333343f;
    hkMatrix3& inertia = hkInertia(result);
    hkSetZero3(inertia);
    x87 z2 = z * z;
    x87 y2 = y * y;
    f32 y2f = (f32)y2;
    inertia(0, 0) = (f32)((y2 + z2) * k);
    x87 x2 = x * x;
    f32 x2f = (f32)x2;
    inertia(1, 1) = (f32)((x2 + z2) * k);
    inertia(2, 2) = (f32)(((x87)x2f + y2f) * k);
    result.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    result.m_mass = mass;
    result.m_volume = (f32)(((z * y) * x) * (x87)8.0f);
    return HK_SUCCESS;
}

// The inertia about a point at `shift` from the centre of mass -> about the
// centre of mass (parallel axis): diagonal -= m (other two squares),
// off-diagonal += m a b (each pair written to both halves; the lower one read).
// PON_TEST: args=ptr,float,ptr ret=void
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF000000|0x40400000} poke=0x40000104:{0x40000000|0x3E800000|0}
// PON_TEST: poke=0x40000108:{0xC0000000|0x3DCCCCCD|0x3F800000}
// PON_TEST: poke=0x40200100:{0x3F800000|0x41200000} poke=0x40200104:{0x3E800000|0} poke=0x40200110:{0xBE800000|0x3F000000}
// PON_TEST: poke=0x40200114:{0x40000000|0x3DCCCCCD} poke=0x40200118:{0x3F000000|0} poke=0x40200124:{0x3F800000|0x3E000000}
// PON_TEST: poke=0x40200120:{0x3C23D70A|0xBF800000} poke=0x40200108:{0x3E800000|0} poke=0x40200128:{0x40400000|0x3F99999A}
PON_FUNC(0x001BDB30) void hkInertiaTensorComputer::shiftInertiaToCom(const hkVector4& shift, f32 mass,
                                                                     hkMatrix3& inertia) {
    const f32* d = (const f32*)&shift;
    f32* m = (f32*)&inertia;
    m[0] = (f32)((x87)m[0] - ((x87)d[1] * d[1] + (x87)d[2] * d[2]) * mass);
    m[5] = (f32)((x87)m[5] - ((x87)d[0] * d[0] + (x87)d[2] * d[2]) * mass);
    m[10] = (f32)((x87)m[10] - ((x87)d[0] * d[0] + (x87)d[1] * d[1]) * mass);
    f32 t = (f32)(((x87)mass * d[0]) * d[1] + m[1]);
    m[1] = t;
    m[4] = t;
    t = (f32)(((x87)mass * d[2]) * d[1] + m[6]);
    m[6] = t;
    m[9] = t;
    t = (f32)(((x87)mass * d[0]) * d[2] + m[8]);
    m[8] = t;
    m[2] = t;
}

// The inverse shift: inertia about the centre of mass -> about a point at
// `shift` from it (diagonal +=, off-diagonal -=).
// PON_TEST: args=ptr,float,ptr ret=void
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF000000|0x40400000} poke=0x40000104:{0x40000000|0x3E800000|0}
// PON_TEST: poke=0x40000108:{0xC0000000|0x3DCCCCCD|0x3F800000}
// PON_TEST: poke=0x40200100:{0x3F800000|0x41200000} poke=0x40200104:{0x3E800000|0} poke=0x40200110:{0xBE800000|0x3F000000}
// PON_TEST: poke=0x40200114:{0x40000000|0x3DCCCCCD} poke=0x40200118:{0x3F000000|0} poke=0x40200124:{0x3F800000|0x3E000000}
// PON_TEST: poke=0x40200120:{0x3C23D70A|0xBF800000} poke=0x40200108:{0x3E800000|0} poke=0x40200128:{0x40400000|0x3F99999A}
PON_FUNC(0x001BDBD0) void hkInertiaTensorComputer::shiftInertiaFromCom(const hkVector4& shift, f32 mass,
                                                                       hkMatrix3& inertia) {
    const f32* d = (const f32*)&shift;
    f32* m = (f32*)&inertia;
    m[0] = (f32)(((x87)d[1] * d[1] + (x87)d[2] * d[2]) * mass + m[0]);
    m[5] = (f32)(((x87)d[0] * d[0] + (x87)d[2] * d[2]) * mass + m[5]);
    m[10] = (f32)(((x87)d[0] * d[0] + (x87)d[1] * d[1]) * mass + m[10]);
    f32 t = (f32)((x87)m[1] - ((x87)mass * d[0]) * d[1]);
    m[1] = t;
    m[4] = t;
    t = (f32)((x87)m[6] - ((x87)mass * d[2]) * d[1]);
    m[6] = t;
    m[9] = t;
    t = (f32)((x87)m[8] - ((x87)mass * d[0]) * d[2]);
    m[8] = t;
    m[2] = t;
}

// The mass properties of several elements together: total mass and volume
// (float sums), the mass-weighted centre of mass, and the inertia tensors
// rotated into the body and shifted to the common centre of mass. Failure for
// no elements or a total mass <= 0.
// PON_TEST: args=ptr,ptr ret=int seeds=96 use=el
// PON_TEST: poke=0x40000100:0x40400100 poke=0x40000104:{0|1|2|2|2|0xFFFFFFFF}
// PON_TEST: execute=0x001B69D0,0x001B6F50,0x001BDBD0,0x001B6DA0
PON_FUNC(0x001BDC70) hkResult hkInertiaTensorComputer::combineMassProperties(const hkArray<hkMassElement>& elements,
                                                                            hkMassProperties& result) {
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    hkVector4 com;
    com.m_quad = zero;
    f32 totalMass = 0.0f;
    f32 totalVolume = 0.0f;
    if (elements.m_size <= 0)
        return HK_FAILURE;
    for (int i = 0; i < elements.m_size; i++) {
        hkVector4 p;
        p.setTransformedPos_001B69D0(elements.m_data[i].m_transform, elements.m_data[i].m_properties.m_centerOfMass);
        const hkMassElement& e = elements.m_data[i];
        totalMass = (f32)((x87)totalMass + e.m_properties.m_mass);
        f32 m = e.m_properties.m_mass;
        totalVolume = (f32)((x87)totalVolume + e.m_properties.m_volume);
        com.m_quad = com.m_quad + hkQuadSplat(m) * p.m_quad;
    }
    if (totalMass <= 0.0f)
        return HK_FAILURE;
    f32 inv = (f32)((x87)1.0f / totalMass);
    result.m_mass = totalMass;
    result.m_volume = totalVolume;
    com.m_quad = hkQuadSplat(inv) * com.m_quad;
    result.m_centerOfMass = com;
    hkMatrix3& inertia = hkInertia(result);
    inertia.m_col[0].m_quad = zero;
    inertia.m_col[1].m_quad = zero;
    inertia.m_col[2].m_quad = zero;
    for (int i = 0; i < elements.m_size; i++) {
        hkMatrix3 elementInertia = hkInertia(elements.m_data[i].m_properties);
        elementInertia.changeBasis(hkGetRotation(elements.m_data[i].m_transform));
        hkVector4 shift;
        shift.setTransformedPos_001B69D0(elements.m_data[i].m_transform,
                                         elements.m_data[i].m_properties.m_centerOfMass);
        shift.m_quad = shift.m_quad - com.m_quad;
        shiftInertiaFromCom(shift, elements.m_data[i].m_properties.m_mass, elementInertia);
        inertia.add(elementInertia);
    }
    return HK_SUCCESS;
}

// A solid capsule from its axis end points: a cylinder of the axis length and
// two half spheres, masses by volume share, as three mass elements combined
// (the combination's result is not checked). The elements are rotated from z
// to the axis (identity for a zero-length axis or one within 0.99999 of z) and
// placed at the centre / the ends; each half sphere has half the sphere's
// inertia shifted to its centre of mass (3/8 r from the end).
// PON_FIXTURE caps: poke=0x40000100:{0|0x3F800000|0xBF000000|0x40000000} poke=0x40000104:{0|0x3F800000|0x3E800000}
// PON_FIXTURE caps: poke=0x40000108:{0|0xBF800000|0x3F000000} poke=0x4000010C:{0|0x3F800000}
// PON_FIXTURE caps: poke=0x40100100:{0|0|0x3F800000|0xC0000000} poke=0x40100104:{0|0x3F800000|0x40000000}
// PON_FIXTURE caps: poke=0x40100108:{0x3F800000|0x40400000|0|0xBF800000} poke=0x4010010C:{0|0x3F800000}
// PON_FIXTURE caps: use=mem out=0x00184D90:0@0:0x40800100 out=0x00184D90:0@8:{1|2|4|0x80000004}
// PON_TEST: args=ptr,ptr,{0x3F000000|0x3E99999A|0x40000000|0x3FD9999A|0|0xBF800000},{0x41200000|0x3F800000|0x42C80000|0|0xC0000000},ptr
// PON_TEST: ret=int seeds=96 use=caps
// PON_TEST: execute=0x001BD9A0,0x0010A8DB,0x001B6B60,0x001B7020,0x001B6DE0,0x001B6AA0,0x001BD9F0,0x001BDB30
// PON_TEST: deref=0x001BDC70:0:12
PON_FUNC(0x001BDE60) hkResult hkInertiaTensorComputer::computeCapsuleVolumeMassProperties(const hkVector4& startAxis,
                                                                                         const hkVector4& endAxis,
                                                                                         f32 radius, f32 mass,
                                                                                         hkMassProperties& result) {
    if (mass <= 0.0f || radius <= 0.0f)
        return HK_FAILURE;
    hkQuadReal axis = endAxis.m_quad - startAxis.m_quad;
    hkQuadReal sq = axis * axis;
    f32 height = __builtin_ia32_sqrtss((hkQuadReal){sq[2] + (sq[1] + sq[0]), 0.0f, 0.0f, 0.0f})[0];

    // The rotation from z to the axis.
    hkRotation rotation;
    bool rotated = false;
    if (height > 0.0f) {
        f32 len2 = sq[2] + (sq[1] + sq[0]);
        f32 r = __builtin_ia32_rsqrtss((hkQuadReal){len2, 0.0f, 0.0f, 0.0f})[0];
        f32 s = (0.5f * r) * (3.0f - (len2 * r) * r);
        hkQuadReal n = hkQuadSplat(s) * axis;
        hkQuadReal z = {0.0f, 0.0f, 1.0f, 0.0f};
        hkQuadReal p = n * z;
        f32 cosAngle = p[2] + (p[1] + p[0]);
        if (__builtin_fabsf(cosAngle) < 0.99999f) {
            hkQuadReal c = __builtin_shufflevector(z, z, 1, 2, 0, 3) * __builtin_shufflevector(n, n, 2, 0, 1, 3) -
                           __builtin_shufflevector(z, z, 2, 0, 1, 3) * __builtin_shufflevector(n, n, 1, 2, 0, 3);
            hkQuadReal c2 = c * c;
            f32 clen2 = c2[2] + (c2[1] + c2[0]);
            f32 cr = __builtin_ia32_rsqrtss((hkQuadReal){clen2, 0.0f, 0.0f, 0.0f})[0];
            f32 cs = (0.5f * cr) * (3.0f - (clen2 * cr) * cr);
            hkVector4 rotationAxis;
            rotationAxis.m_quad = hkQuadSplat(cs) * c;
            f32 angle = (f32)hkMath_acos_0010A8DB(p[2] + (p[1] + p[0]));
            hkQuaternion q;
            q.setAxisAngle(rotationAxis, angle);
            rotation.setFromQuaternion(q);
            rotated = true;
        }
    }
    if (!rotated) {
        rotation.m_col[0].m_quad = (hkQuadReal){1.0f, 0.0f, 0.0f, 0.0f};
        rotation.m_col[1].m_quad = (hkQuadReal){0.0f, 1.0f, 0.0f, 0.0f};
        rotation.m_col[2].m_quad = (hkQuadReal){0.0f, 0.0f, 1.0f, 0.0f};
    }

    // Volumes and the masses by volume share.
    x87 r2 = (x87)radius * radius;
    hkQuadReal ends = startAxis.m_quad + endAxis.m_quad;
    f32 r2f = (f32)r2;
    hkSimdReal half(0.5f);
    hkVector4 center;
    center.m_quad = HK_SPLAT(half.m_real, 0) * ends;
    f32 sphereVolume = (f32)((r2 * radius) * (x87)4.18879032f);
    hkArray<hkMassElement> elements;
    hkArray_init(elements);
    x87 cylinderVolumeX = (((x87)height * radius) * radius) * (x87)3.14159274f;
    f32 cylinderVolume = (f32)cylinderVolumeX;
    x87 inv = (x87)1.0f / (cylinderVolumeX + sphereVolume);
    f32 sphereMass = (f32)(((x87)sphereVolume * inv) * mass);
    f32 cylinderMass = (f32)((inv * cylinderVolume) * mass);

    // The cylinder: (h^2 / 12 + r^2 / 4, same, r^2 / 2) m at the centre.
    {
        hkMassElement cylinder;
        x87 h2 = (x87)height * height;
        for (int i = 0; i < 3; i++)
            cylinder.m_transform.m_rotation[i] = rotation.m_col[i];
        x87 ixx = (h2 * (x87)0.25f) * (x87)0.333333343f + (x87)r2f * (x87)0.25f;
        cylinder.m_transform.m_translation = center;
        hkMatrix3& inertia = hkInertia(cylinder.m_properties);
        hkSetZero3(inertia);
        inertia(0, 0) = (f32)ixx;
        inertia(1, 1) = (f32)ixx;
        inertia(2, 2) = (f32)((x87)r2f * (x87)0.5f);
        cylinder.m_properties.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
        hkSimdReal m(cylinderMass);
        inertia.mul(m);
        cylinder.m_properties.m_volume = cylinderVolume;
        cylinder.m_properties.m_mass = cylinderMass;
        hkMassElementArray_pushBack(elements, cylinder);
    }

    // The half spheres at +h/2 and -h/2 along the axis.
    f32 halfHeight;
    f32 halfMass;
    f32 halfVolume;
    {
        hkMassElement sphere;
        halfHeight = (f32)((x87)height * (x87)0.5f);
        for (int i = 0; i < 3; i++)
            sphere.m_transform.m_rotation[i] = rotation.m_col[i];
        hkVector4 offset;
        offset.m_quad = (hkQuadReal){0.0f, 0.0f, halfHeight, 0.0f};
        offset.setRotatedDir(rotation, offset);
        sphere.m_properties.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, (f32)((x87)radius * (x87)0.375f), 0.0f};
        sphere.m_transform.m_translation.m_quad = offset.m_quad + center.m_quad;
        hkMassProperties props;
        hkSetZero3(hkInertia(props));
        computeSphereVolumeMassProperties(radius, sphereMass, props);
        hkInertia(sphere.m_properties) = hkInertia(props);
        hkInertia(sphere.m_properties).mul(half);
        halfMass = (f32)((x87)sphereMass * (x87)0.5f);
        shiftInertiaToCom(sphere.m_properties.m_centerOfMass, halfMass, hkInertia(sphere.m_properties));
        halfVolume = (f32)((x87)sphereVolume * (x87)0.5f);
        sphere.m_properties.m_volume = halfVolume;
        sphere.m_properties.m_mass = halfMass;
        hkMassElementArray_pushBack(elements, sphere);
    }
    {
        hkMassElement sphere;
        for (int i = 0; i < 3; i++)
            sphere.m_transform.m_rotation[i] = rotation.m_col[i];
        hkVector4 offset;
        offset.m_quad = (hkQuadReal){0.0f, 0.0f, -halfHeight, 0.0f};
        offset.setRotatedDir(rotation, offset);
        sphere.m_properties.m_centerOfMass.m_quad =
            (hkQuadReal){0.0f, 0.0f, (f32)((x87)radius * (x87)-0.375f), 0.0f};
        sphere.m_transform.m_translation.m_quad = offset.m_quad + center.m_quad;
        hkMassProperties props;
        hkSetZero3(hkInertia(props));
        computeSphereVolumeMassProperties(radius, sphereMass, props);
        hkInertia(sphere.m_properties) = hkInertia(props);
        hkInertia(sphere.m_properties).mul(half);
        shiftInertiaToCom(sphere.m_properties.m_centerOfMass, halfMass, hkInertia(sphere.m_properties));
        sphere.m_properties.m_mass = halfMass;
        sphere.m_properties.m_volume = halfVolume;
        hkMassElementArray_pushBack(elements, sphere);
    }
    combineMassProperties(elements, result);
    hkArray_free(elements);
    return HK_SUCCESS;
}
