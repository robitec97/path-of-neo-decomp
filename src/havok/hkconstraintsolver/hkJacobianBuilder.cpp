// hkJacobianBuilder.cpp - Havok library: the constraint solver's Jacobian
// builders (0x0020EE40-0x002103AD).
//
// Library code reconstructed from the binary (no RTTI, no strings). Each
// builder writes Jacobian rows into the solver buffer (output +0) and schema
// words describing them into the schema stream (output +4), then advances both
// pointers; the solver 0x0020D040 (src/havok/hkconstraintsolver/hkSolve.cpp)
// walks the schema stream. Callers: the constraints' buildJacobian slots
// (0x001AD9D0, 0x001ADBB0, 0x001AE3F0, 0x001AF9A0) and the contact
// constraint's slot 0x001B6260 (0x0020F740). Class, field and function names
// are hypotheses unless stated.
//
// Float code: vectors are packed SSE (written with hkQuadReal arithmetic in the
// original's association order); the effective-mass denominators and the
// right-hand sides are x87 (53-bit, written with the x87 type) and rounded
// only where the original stores them.
#include "havok/hkmath/hkmath.h"

// ---- the solver's per-body data -------------------------------------------------------------
// One per body in the solver buffer (0x80 bytes; the schema header names two).
// Name hypothesis ("accumulator" after the solver's use: it adds impulses to
// the velocities at +0x10 / +0x20).
struct hkJbAccumulator {
    u8 m_type;                 // 0x00
    u8 m_01[0x0B];
    u8 m_identityRotation;     // 0x0C: non-zero: the rotation below is not applied
    u8 m_0D[3];
    hkVector4 m_linearVelocity;     // 0x10
    hkVector4 m_angularVelocity;    // 0x20
    hkVector4 m_invMasses;          // 0x30: inverse inertia (xyz), inverse mass (w)
    hkVector4 m_centerOfMass;       // 0x40
    hkMatrix3 m_rotation;           // 0x50: columns
};
PON_OFFSET(hkJbAccumulator, m_identityRotation, 0x0C);
PON_OFFSET(hkJbAccumulator, m_invMasses, 0x30);
PON_OFFSET(hkJbAccumulator, m_rotation, 0x50);
PON_SIZE(hkJbAccumulator, 0x80);

// What the buildJacobian slots pass down (their first argument).
struct hkJbInput {
    hkJbAccumulator* m_bodyA;   // 0x00
    hkJbAccumulator* m_bodyB;   // 0x04
    f32 m_08;                   // 0x08: angular rows: times the data's m_08 into the schema
    f32 m_tau;                  // 0x0C: scales every right-hand side (name hypothesis)
    f32 m_10;                   // 0x10: contact: the most a contact may be pushed out per step (hypothesis)
    f32 m_14;
    f32 m_18;                   // 0x18: contact: scales the coupling of two contact rows
    f32 m_1C;                   // 0x1C: contact: scales the friction limit
};
PON_OFFSET(hkJbInput, m_1C, 0x1C);

// The words of the schema stream: types, constants, pointers and floats.
union hkJbSchemaWord {
    u32 m_word;
    f32 m_float;
    void* m_pointer;
};
PON_SIZE(hkJbSchemaWord, 4);

// The builders' output: where the next Jacobian row and schema word go.
struct hkJbOutput {
    char* m_jacobians;            // 0x00
    hkJbSchemaWord* m_schema;     // 0x04
};

// A Jacobian row of a linear constraint (0x30 bytes): the direction, then the
// angular parts for both bodies. w lanes: right-hand side, effective mass,
// inverse effective mass.
struct hkJbLinearRow {
    hkVector4 m_linear;     // 0x00
    hkVector4 m_angularA;   // 0x10
    hkVector4 m_angularB;   // 0x20
};
PON_SIZE(hkJbLinearRow, 0x30);
// An angular row (0x20 bytes).
struct hkJbAngularRow {
    hkVector4 m_angularA;   // 0x00
    hkVector4 m_angularB;   // 0x10
};
PON_SIZE(hkJbAngularRow, 0x20);

// ---- inline vector code -----------------------------------------------------------------------
// The w lane of a vector.
static inline f32& hkJbW(hkVector4& v) {
    return ((f32*)&v)[3];
}
static inline f32 hkJbW(const hkVector4& v) {
    return ((const f32*)&v)[3];
}
// a x b as the library computes it: a.yzx * b.zxy - a.zxy * b.yzx.
static inline hkQuadReal hkJbCross(hkQuadReal a, hkQuadReal b) {
    hkQuadReal ayzx = __builtin_shufflevector(a, a, 1, 2, 0, 3);
    hkQuadReal azxy = __builtin_shufflevector(a, a, 2, 0, 1, 3);
    hkQuadReal byzx = __builtin_shufflevector(b, b, 1, 2, 0, 3);
    hkQuadReal bzxy = __builtin_shufflevector(b, b, 2, 0, 1, 3);
    return ayzx * bzxy - azxy * byzx;
}
// x + y + z in the original's order: z + (y + x).
static inline f32 hkJbSum3(hkQuadReal v) {
    return v[2] + (v[1] + v[0]);
}
// A direction in the body's frame (unchanged when the body's flag says so).
static inline hkQuadReal hkJbRotate(const hkJbAccumulator* body, hkQuadReal v) {
    return body->m_identityRotation != 0 ? v : hkRotateDir(body->m_rotation, v);
}
// -x as the original computes it (fchs on the finished value): the barrier
// keeps clang from folding the negation into a multiply, which would flip the
// sign of a NaN result (the port drops it).
static inline x87 hkJbNegate(x87 x) {
#ifndef PON_PORT
    __asm__("" : "+t"(x));
#endif
    return -x;
}
// 1 / sqrt(x): rsqrtss and one Newton step, (0.5 r) (3 - (x r) r). The port
// computes rsqrtss exactly; the harness emulates the real instruction.
static inline f32 hkJbInvSqrt(f32 x) {
    f32 r = __builtin_ia32_rsqrtss((hkQuadReal){x, 0.0f, 0.0f, 0.0f})[0];
    return (0.5f * r) * (3.0f - (x * r) * r);
}
// sum((a * a) * invA + (b * b) * invB) over x, y, z.
static inline f32 hkJbAngularMass(hkQuadReal a, hkQuadReal b, const hkJbAccumulator* bodyA,
                                  const hkJbAccumulator* bodyB) {
    return hkJbSum3(a * a * bodyA->m_invMasses.m_quad + b * b * bodyB->m_invMasses.m_quad);
}
// The coupling of two linear rows (the later one first): their effective-mass
// cross term.
static inline f32 hkJbCoupling(const hkJbLinearRow* r, const hkJbLinearRow* s, const hkJbAccumulator* bodyA,
                               const hkJbAccumulator* bodyB) {
    hkQuadReal ll = r->m_linear.m_quad * s->m_linear.m_quad;
    hkQuadReal lin = hkQuadSplat(hkJbW(bodyA->m_invMasses)) * ll + hkQuadSplat(hkJbW(bodyB->m_invMasses)) * ll;
    hkQuadReal ang = r->m_angularA.m_quad * s->m_angularA.m_quad * bodyA->m_invMasses.m_quad +
                     r->m_angularB.m_quad * s->m_angularB.m_quad * bodyB->m_invMasses.m_quad;
    return hkJbSum3(ang + lin);
}
// A linear row along `dir` through the points pA (on A) and pB (on B): the angular parts
// rA x dir (A) and dir x rB (B) in the bodies' frames; w lanes: the inverse
// effective mass (((mA + mB) + 2^-23) + angular terms, x87) and its inverse.
static inline void hkJbBuildLinearRow(hkJbLinearRow* row, hkQuadReal pA, hkQuadReal pB, hkQuadReal dir,
                                      const hkJbAccumulator* bodyA, const hkJbAccumulator* bodyB) {
    hkQuadReal rA = pA - bodyA->m_centerOfMass.m_quad;
    hkQuadReal rB = pB - bodyB->m_centerOfMass.m_quad;
    row->m_angularA.m_quad = hkJbRotate(bodyA, hkJbCross(rA, dir));
    row->m_angularB.m_quad = hkJbRotate(bodyB, hkJbCross(dir, rB));
    x87 masses = ((x87)hkJbW(bodyA->m_invMasses) + hkJbW(bodyB->m_invMasses)) + (x87)1.1920928955078125e-07f;
    x87 invEffMass = masses + hkJbAngularMass(row->m_angularA.m_quad, row->m_angularB.m_quad, bodyA, bodyB);
    hkJbW(row->m_angularB) = (f32)invEffMass;
    hkJbW(row->m_angularA) = (f32)((x87)1.0f / invEffMass);
}

// An angular row about `axis`: A part the axis in A's frame, B part -axis in
// B's; w of the A part: 1 / (angular terms + 2^-23) (x87).
static inline void hkJbBuildAngularRow(hkJbAngularRow* row, hkQuadReal axis, const hkJbAccumulator* bodyA,
                                       const hkJbAccumulator* bodyB) {
    row->m_angularA.m_quad = hkJbRotate(bodyA, axis);
    row->m_angularB.m_quad = hkJbRotate(bodyB, hkQuadNeg(axis));
    x87 invEffMass = (x87)hkJbAngularMass(row->m_angularA.m_quad, row->m_angularB.m_quad, bodyA, bodyB) +
                     (x87)1.1920928955078125e-07f;
    hkJbW(row->m_angularA) = (f32)((x87)1.0f / invEffMass);
}

// ---- the contact constraint ---------------------------------------------------------------
// A contact point (the narrow phase's hkContactPoint: position, w the distance; normal).
struct hkJbContactPoint {
    hkVector4 m_position;   // 0x00; w: distance
    hkVector4 m_normal;     // 0x10
};
PON_SIZE(hkJbContactPoint, 0x20);

// Per contact point data the contact constraint keeps (its hkArray at +0x90,
// 0x1C bytes each). Field names are hypotheses from this function's use.
struct hkJbContactProperties {
    f32 m_00;           // 0x00: summed over the points into the friction limit
    f32 m_04;           // 0x04
    f32 m_08;           // 0x08: summed over the points into the friction limit (friction?)
    f32 m_0C;
    f32 m_10;
    f32 m_14;           // 0x14: updated (clamped to <= 0)
    u16 m_coupled;      // 0x18: non-zero: solved together with the previous point
    u16 m_1A;
};
PON_SIZE(hkJbContactProperties, 0x1C);

// The contact constraint's runtime data (constraint + 0x50).
struct hkJbContactRuntime {
    u32 m_flags;            // 0x00: bit 2: recompute the radius
    f32 m_04;               // 0x04: the friction schema points here
    f32 m_08;               // 0x08: right-hand side factor of friction row 0
    f32 m_0C;
    f32 m_10;               // 0x10: right-hand side factor of friction row 1
    f32 m_14;
    f32 m_18;               // 0x18: right-hand side factor of the angular friction row
    f32 m_radius;           // 0x1C: mean distance of the points from their centre
    hkVector4 m_tangent0;   // 0x20: friction directions (kept between steps)
    hkVector4 m_tangent1;   // 0x30
};
PON_OFFSET(hkJbContactRuntime, m_tangent0, 0x20);
PON_SIZE(hkJbContactRuntime, 0x40);

void hkJacobianBuilder_contact_0020F740(const hkJbContactPoint* points, int numPoints,
                                        hkJbContactProperties* properties, hkJbContactRuntime* runtime,
                                        const hkJbInput* in, hkJbOutput* out);

// PON_FIXTURE c_bodies: poke=0x41000000:0x00000000 poke=0x41000004:0x00000000 poke=0x41000008:0x00000000 poke=0x4100000C:0x00000000 poke=0x41000010:0x3F000000 poke=0x41000014:0xBE800000
// PON_FIXTURE c_bodies: poke=0x41000018:0x3E000000 poke=0x4100001C:0x00000000 poke=0x41000020:0x3CF5C28F poke=0x41000024:0x3E4CCCCD poke=0x41000028:0xBDCCCCCD poke=0x4100002C:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000030:0x3ECCCCCD poke=0x41000034:0x3E800000 poke=0x41000038:0x3EAAAAAB poke=0x4100003C:0x3DCCCCCD poke=0x41000040:0x3DCCCCCD poke=0x41000044:0x3F000000
// PON_FIXTURE c_bodies: poke=0x41000048:0xBE4CCCCD poke=0x4100004C:0x00000000 poke=0x41000050:0x3F7054A0 poke=0x41000054:0x3D7AB5FE poke=0x41000058:0xBEAD9212 poke=0x4100005C:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000060:0x3D7AB5FE poke=0x41000064:0x3F7054A0 poke=0x41000068:0x3EAD9212 poke=0x4100006C:0x00000000 poke=0x41000070:0x3EAD9212 poke=0x41000074:0xBEAD9212
// PON_FIXTURE c_bodies: poke=0x41000078:0x3F60A940 poke=0x4100007C:0x00000000 poke=0x41000100:0x00000000 poke=0x41000104:0x00000000 poke=0x41000108:0x00000000 poke=0x4100010C:0x00000001
// PON_FIXTURE c_bodies: poke=0x41000110:0x3F000000 poke=0x41000114:0xBE800000 poke=0x41000118:0x3E000000 poke=0x4100011C:0x00000000 poke=0x41000120:0x3CF5C28F poke=0x41000124:0x3E4CCCCD
// PON_FIXTURE c_bodies: poke=0x41000128:0xBDCCCCCD poke=0x4100012C:0x00000000 poke=0x41000130:0x00000000 poke=0x41000134:0x00000000 poke=0x41000138:0x00000000 poke=0x4100013C:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000140:0x00000000 poke=0x41000144:0xFFFFFFFF poke=0x41000148:0x00000000 poke=0x4100014C:0x00000000 poke=0x41000150:0x3F800000 poke=0x41000154:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000158:0x00000000 poke=0x4100015C:0x00000000 poke=0x41000160:0x00000000 poke=0x41000164:0x3F800000 poke=0x41000168:0x00000000 poke=0x4100016C:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000170:0x00000000 poke=0x41000174:0x00000000 poke=0x41000178:0x3F800000 poke=0x4100017C:0x00000000 poke=0x41000200:0x00000000 poke=0x41000204:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000208:0x00000000 poke=0x4100020C:0x00000001 poke=0x41000210:0x3F000000 poke=0x41000214:0xBE800000 poke=0x41000218:0x3E000000 poke=0x4100021C:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000220:0x3CF5C28F poke=0x41000224:0x3E4CCCCD poke=0x41000228:0xBDCCCCCD poke=0x4100022C:0x00000000 poke=0x41000230:0x3F333333 poke=0x41000234:0x3F333333
// PON_FIXTURE c_bodies: poke=0x41000238:0x3F333333 poke=0x4100023C:0x3EB33333 poke=0x41000240:0x3E99999A poke=0x41000244:0x3E4CCCCD poke=0x41000248:0x3F8CCCCD poke=0x4100024C:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000250:0x3F800000 poke=0x41000254:0x00000000 poke=0x41000258:0x00000000 poke=0x4100025C:0x00000000 poke=0x41000260:0x00000000 poke=0x41000264:0x3F800000
// PON_FIXTURE c_bodies: poke=0x41000268:0x00000000 poke=0x4100026C:0x00000000 poke=0x41000270:0x00000000 poke=0x41000274:0x00000000 poke=0x41000278:0x3F800000 poke=0x4100027C:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000300:0x00000000 poke=0x41000304:0x00000000 poke=0x41000308:0x00000000 poke=0x4100030C:0x00000000 poke=0x41000310:0x3F000000 poke=0x41000314:0xBE800000
// PON_FIXTURE c_bodies: poke=0x41000318:0x3E000000 poke=0x4100031C:0x00000000 poke=0x41000320:0x3CF5C28F poke=0x41000324:0x3E4CCCCD poke=0x41000328:0xBDCCCCCD poke=0x4100032C:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000330:0x3E19999A poke=0x41000334:0x3E99999A poke=0x41000338:0x3EE66666 poke=0x4100033C:0x3D4CCCCD poke=0x41000340:0xBECCCCCD poke=0x41000344:0x3FC00000
// PON_FIXTURE c_bodies: poke=0x41000348:0x3E800000 poke=0x4100034C:0x00000000 poke=0x41000350:0xBEE8CC6A poke=0x41000354:0x3D83DFDB poke=0x41000358:0x3F63690F poke=0x4100035C:0x00000000
// PON_FIXTURE c_bodies: poke=0x41000360:0xBF10E5D9 poke=0x41000364:0x3F3FCB11 poke=0x41000368:0xBEB022D1 poke=0x4100036C:0x00000000 poke=0x41000370:0xBF300B83 poke=0x41000374:0xBF28C252
// PON_FIXTURE c_bodies: poke=0x41000378:0xBE9BC019 poke=0x4100037C:0x00000000
// PON_FIXTURE c_ins: poke=0x40300100:0x41000000 poke=0x40300104:0x41000100 poke=0x40300108:0x3F666666 poke=0x4030010C:0x3F19999A poke=0x40300110:0x3C23D70A poke=0x40300114:0x00000000
// PON_FIXTURE c_ins: poke=0x40300118:0x3F800000 poke=0x4030011C:0x3F800000 poke=0x40300200:0x41000200 poke=0x40300204:0x41000300 poke=0x40300208:0x3E800000 poke=0x4030020C:0x3E99999A
// PON_FIXTURE c_ins: poke=0x40300210:0xBCA3D70A poke=0x40300214:0x00000000 poke=0x40300218:0x3F000000 poke=0x4030021C:0x3F4CCCCD poke=0x40300300:0x41000000 poke=0x40300304:0x41000300
// PON_FIXTURE c_ins: poke=0x40300308:0x3FC00000 poke=0x4030030C:0x3F800000 poke=0x40300310:0x3F800000 poke=0x40300314:0x00000000 poke=0x40300318:0x3F666666 poke=0x4030031C:0x3F000000
// PON_FIXTURE c_ins: poke=0x40300400:0x41000200 poke=0x40300404:0x41000100 poke=0x40300408:0xBF000000 poke=0x4030040C:0x3F4CCCCD poke=0x40300410:0x80000000 poke=0x40300414:0x00000000
// PON_FIXTURE c_ins: poke=0x40300418:0x3F800000 poke=0x4030041C:0x3F333333 poke=0x40300600:0x41000000 poke=0x40300604:0x41000300 poke=0x40300608:0x3F000000 poke=0x4030060C:0x7FC00000
// PON_FIXTURE c_ins: poke=0x40300610:0x3CF5C28F poke=0x40300614:0x00000000 poke=0x40300618:0x3F4CCCCD poke=0x4030061C:0x3F19999A poke=0x40300500:0x41000300 poke=0x40300504:0x41000000
// PON_FIXTURE c_ins: poke=0x40300508:0x7FC00000 poke=0x4030050C:0x3F000000 poke=0x40300510:0x7FC00000 poke=0x40300514:0x00000000 poke=0x40300518:0x3F400000 poke=0x4030051C:0x3F800000
// PON_FIXTURE c_outs: poke=0x40400100:0x41200000 poke=0x40400104:0x41300000
// PON_FIXTURE c_points: poke=0x40000100:0x3F800000 poke=0x40000104:0x00000000 poke=0x40000108:0x3F800000 poke=0x4000010C:0xBC23D70A poke=0x40000110:0x00000000 poke=0x40000114:0x3F800000
// PON_FIXTURE c_points: poke=0x40000118:0x00000000 poke=0x4000011C:0x00000000 poke=0x40000120:0xBF800000 poke=0x40000124:0x00000000 poke=0x40000128:0x3F800000 poke=0x4000012C:0x3CA3D70A
// PON_FIXTURE c_points: poke=0x40000130:0x00000000 poke=0x40000134:0x3F800000 poke=0x40000138:0x00000000 poke=0x4000013C:0x00000000 poke=0x40000140:0xBF800000 poke=0x40000144:0x00000000
// PON_FIXTURE c_points: poke=0x40000148:0xBF800000 poke=0x4000014C:0xBCF5C28F poke=0x40000150:0x00000000 poke=0x40000154:0x3F800000 poke=0x40000158:0x00000000 poke=0x4000015C:0x00000000
// PON_FIXTURE c_points: poke=0x40000160:0x3F800000 poke=0x40000164:0x00000000 poke=0x40000168:0xBF800000 poke=0x4000016C:0xBA83126F poke=0x40000170:0x00000000 poke=0x40000174:0x3F800000
// PON_FIXTURE c_points: poke=0x40000178:0x00000000 poke=0x4000017C:0x00000000 poke=0x40000300:0x3F000000 poke=0x40000304:0x3DCCCCCD poke=0x40000308:0x3E99999A poke=0x4000030C:0xBCA3D70A
// PON_FIXTURE c_points: poke=0x40000310:0x00000000 poke=0x40000314:0x3F800000 poke=0x40000318:0x00000000 poke=0x4000031C:0x00000000 poke=0x40000320:0xBF333333 poke=0x40000324:0x3E4CCCCD
// PON_FIXTURE c_points: poke=0x40000328:0x3ECCCCCD poke=0x4000032C:0x3C23D70A poke=0x40000330:0x3F19999A poke=0x40000334:0x3F4CCCCD poke=0x40000338:0x00000000 poke=0x4000033C:0x00000000
// PON_FIXTURE c_points: poke=0x40000340:0x3E4CCCCD poke=0x40000344:0xBDCCCCCD poke=0x40000348:0xBF666666 poke=0x4000034C:0xBBA3D70A poke=0x40000350:0x00000000 poke=0x40000354:0x3F4CCCCD
// PON_FIXTURE c_points: poke=0x40000358:0x3F19999A poke=0x4000035C:0x00000000 poke=0x40000360:0x3F666666 poke=0x40000364:0x3E99999A poke=0x40000368:0xBE4CCCCD poke=0x4000036C:0x2EDBE6FF
// PON_FIXTURE c_points: poke=0x40000370:0x00000000 poke=0x40000374:0x3F800000 poke=0x40000378:0x00000000 poke=0x4000037C:0x00000000 poke=0x40000500:0x00000000 poke=0x40000504:0x3F000000
// PON_FIXTURE c_points: poke=0x40000508:0x00000000 poke=0x4000050C:0x3BA3D70A poke=0x40000510:0x00000000 poke=0x40000514:0x3F800000 poke=0x40000518:0x00000000 poke=0x4000051C:0x00000000
// PON_FIXTURE c_points: poke=0x40000520:0x00000000 poke=0x40000524:0xBF000000 poke=0x40000528:0x00000000 poke=0x4000052C:0xBC23D70A poke=0x40000530:0x00000000 poke=0x40000534:0xBF800000
// PON_FIXTURE c_points: poke=0x40000538:0x00000000 poke=0x4000053C:0x00000000 poke=0x40000540:0x3E99999A poke=0x40000544:0x3F000000 poke=0x40000548:0x3DCCCCCD poke=0x4000054C:0xBCA3D70A
// PON_FIXTURE c_points: poke=0x40000550:0x00000000 poke=0x40000554:0x3F800000 poke=0x40000558:0x00000000 poke=0x4000055C:0x00000000 poke=0x40000560:0x3E4CCCCD poke=0x40000564:0xBF000000
// PON_FIXTURE c_points: poke=0x40000568:0x3ECCCCCD poke=0x4000056C:0x3A83126F poke=0x40000570:0x00000000 poke=0x40000574:0xBF800000 poke=0x40000578:0x00000000 poke=0x4000057C:0x00000000
// PON_FIXTURE c_points: poke=0x40000700:0x3FC00000 poke=0x40000704:0x00000000 poke=0x40000708:0x3F000000 poke=0x4000070C:0xBD23D70A poke=0x40000710:0x00000000 poke=0x40000714:0x3E4CCCCD
// PON_FIXTURE c_points: poke=0x40000718:0x00000000 poke=0x4000071C:0x00000000 poke=0x40000720:0x3F99999A poke=0x40000724:0x3DCCCCCD poke=0x40000728:0x3F333333 poke=0x4000072C:0xBC23D70A
// PON_FIXTURE c_points: poke=0x40000730:0x00000000 poke=0x40000734:0x3E4CCCCD poke=0x40000738:0x00000000 poke=0x4000073C:0x00000000 poke=0x40000740:0x3F4CCCCD poke=0x40000744:0x00000000
// PON_FIXTURE c_points: poke=0x40000748:0x3E4CCCCD poke=0x4000074C:0x00000000 poke=0x40000750:0x00000000 poke=0x40000754:0x3E4CCCCD poke=0x40000758:0x00000000 poke=0x4000075C:0x00000000
// PON_FIXTURE c_points: poke=0x40000760:0x3F8CCCCD poke=0x40000764:0xBDCCCCCD poke=0x40000768:0x3E99999A poke=0x4000076C:0x3CA3D70A poke=0x40000770:0x00000000 poke=0x40000774:0x3E4CCCCD
// PON_FIXTURE c_points: poke=0x40000778:0x00000000 poke=0x4000077C:0x00000000 poke=0x40000900:0x3F000000 poke=0x40000904:0x3E800000 poke=0x40000908:0xBF000000 poke=0x4000090C:0xBC23D70A
// PON_FIXTURE c_points: poke=0x40000910:0x3F800000 poke=0x40000914:0x00000000 poke=0x40000918:0x00000000 poke=0x4000091C:0x00000000 poke=0x40000920:0x3F000000 poke=0x40000924:0x3E800000
// PON_FIXTURE c_points: poke=0x40000928:0xBF000000 poke=0x4000092C:0xBC23D70A poke=0x40000930:0x3F800000 poke=0x40000934:0x00000000 poke=0x40000938:0x00000000 poke=0x4000093C:0x00000000
// PON_FIXTURE c_points: poke=0x40000940:0x3F000000 poke=0x40000944:0x3E800000 poke=0x40000948:0xBF000000 poke=0x4000094C:0xBC23D70A poke=0x40000950:0x3F800000 poke=0x40000954:0x00000000
// PON_FIXTURE c_points: poke=0x40000958:0x00000000 poke=0x4000095C:0x00000000 poke=0x40000960:0x3F000000 poke=0x40000964:0x3E800000 poke=0x40000968:0xBF000000 poke=0x4000096C:0xBC23D70A
// PON_FIXTURE c_points: poke=0x40000970:0x3F800000 poke=0x40000974:0x00000000 poke=0x40000978:0x00000000 poke=0x4000097C:0x00000000 poke=0x40000D00:0x3DCCCCCD poke=0x40000D04:0x3E4CCCCD
// PON_FIXTURE c_points: poke=0x40000D08:0x3E99999A poke=0x40000D0C:0xBC23D70A poke=0x40000D10:0x00000000 poke=0x40000D14:0x00000000 poke=0x40000D18:0x3F800000 poke=0x40000D1C:0x00000000
// PON_FIXTURE c_points: poke=0x40000D20:0xBE99999A poke=0x40000D24:0x3E800000 poke=0x40000D28:0x3EB33333 poke=0x40000D2C:0x00000000 poke=0x40000D30:0x00000000 poke=0x40000D34:0x00000000
// PON_FIXTURE c_points: poke=0x40000D38:0x3F800000 poke=0x40000D3C:0x00000000 poke=0x40000D40:0x3E19999A poke=0x40000D44:0xBE4CCCCD poke=0x40000D48:0x3F000000 poke=0x40000D4C:0xBD75C28F
// PON_FIXTURE c_points: poke=0x40000D50:0x00000000 poke=0x40000D54:0x00000000 poke=0x40000D58:0x3F800000 poke=0x40000D5C:0x00000000 poke=0x40000D60:0x3ECCCCCD poke=0x40000D64:0x3DCCCCCD
// PON_FIXTURE c_points: poke=0x40000D68:0xBE99999A poke=0x40000D6C:0x3C75C28F poke=0x40000D70:0x00000000 poke=0x40000D74:0x00000000 poke=0x40000D78:0x3F800000 poke=0x40000D7C:0x00000000
// PON_FIXTURE c_points: poke=0x40000F00:0x35C9539B poke=0x40000F04:0x00000000 poke=0x40000F08:0x00000000 poke=0x40000F0C:0xBC23D70A poke=0x40000F10:0x00000000 poke=0x40000F14:0x3F800000
// PON_FIXTURE c_points: poke=0x40000F18:0x00000000 poke=0x40000F1C:0x00000000 poke=0x40000F20:0xB5C9539B poke=0x40000F24:0x00000000 poke=0x40000F28:0x00000000 poke=0x40000F2C:0xBCA3D70A
// PON_FIXTURE c_points: poke=0x40000F30:0x00000000 poke=0x40000F34:0x3F800000 poke=0x40000F38:0x00000000 poke=0x40000F3C:0x00000000 poke=0x40000F40:0x00000000 poke=0x40000F44:0x00000000
// PON_FIXTURE c_points: poke=0x40000F48:0x00000000 poke=0x40000F4C:0x00000000 poke=0x40000F50:0x00000000 poke=0x40000F54:0x3F800000 poke=0x40000F58:0x00000000 poke=0x40000F5C:0x00000000
// PON_FIXTURE c_points: poke=0x40000F60:0x00000000 poke=0x40000F64:0x00000000 poke=0x40000F68:0x00000000 poke=0x40000F6C:0x00000000 poke=0x40000F70:0x00000000 poke=0x40000F74:0x3F800000
// PON_FIXTURE c_points: poke=0x40000F78:0x00000000 poke=0x40000F7C:0x00000000 poke=0x40000B00:0x3DCCCCCD poke=0x40000B04:0x3E4CCCCD poke=0x40000B08:0x3E99999A poke=0x40000B0C:0xBC23D70A
// PON_FIXTURE c_points: poke=0x40000B10:0x3F19999A poke=0x40000B14:0x3F4CCCCD poke=0x40000B18:0x00000000 poke=0x40000B1C:0x00000000 poke=0x40000B20:0xBE99999A poke=0x40000B24:0x3E800000
// PON_FIXTURE c_points: poke=0x40000B28:0x3EB33333 poke=0x40000B2C:0x00000000 poke=0x40000B30:0x3F19999A poke=0x40000B34:0x3F4CCCCD poke=0x40000B38:0x00000000 poke=0x40000B3C:0x00000000
// PON_FIXTURE c_points: poke=0x40000B40:0x3E19999A poke=0x40000B44:0xBE4CCCCD poke=0x40000B48:0x3F000000 poke=0x40000B4C:0xBD75C28F poke=0x40000B50:0x3F19999A poke=0x40000B54:0x3F4CCCCD
// PON_FIXTURE c_points: poke=0x40000B58:0x00000000 poke=0x40000B5C:0x00000000 poke=0x40000B60:0x3ECCCCCD poke=0x40000B64:0x3DCCCCCD poke=0x40000B68:0xBE99999A poke=0x40000B6C:0x3C75C28F
// PON_FIXTURE c_points: poke=0x40000B70:0x3F19999A poke=0x40000B74:0x3F4CCCCD poke=0x40000B78:0x00000000 poke=0x40000B7C:0x00000000
// PON_FIXTURE c_props: poke=0x40100100:0x3F000000 poke=0x40100104:0x00000000 poke=0x40100108:0x3F000000 poke=0x4010010C:0x11111111 poke=0x40100110:0x22222222 poke=0x40100114:0x80000000
// PON_FIXTURE c_props: poke=0x40100118:0x00000000 poke=0x4010011C:0x00000000 poke=0x40100120:0x3D4CCCCD poke=0x40100124:0x3F000000 poke=0x40100128:0x11111111 poke=0x4010012C:0x22222222
// PON_FIXTURE c_props: poke=0x40100130:0xBCA3D70A poke=0x40100134:0x00000001 poke=0x40100138:0x3F99999A poke=0x4010013C:0xBDCCCCCD poke=0x40100140:0x3E99999A poke=0x40100144:0x11111111
// PON_FIXTURE c_props: poke=0x40100148:0x22222222 poke=0x4010014C:0x3DCCCCCD poke=0x40100150:0x00000000 poke=0x40100154:0x3F4CCCCD poke=0x40100158:0x3CA3D70A poke=0x4010015C:0x3F000000
// PON_FIXTURE c_props: poke=0x40100160:0x11111111 poke=0x40100164:0x22222222 poke=0x40100168:0xBF000000 poke=0x4010016C:0x00010001 poke=0x40100200:0x00000000 poke=0x40100204:0x3C23D70A
// PON_FIXTURE c_props: poke=0x40100208:0x3F19999A poke=0x4010020C:0x11111111 poke=0x40100210:0x22222222 poke=0x40100214:0xBF000000 poke=0x40100218:0x00000000 poke=0x4010021C:0x00000000
// PON_FIXTURE c_props: poke=0x40100220:0xBD4CCCCD poke=0x40100224:0x3F19999A poke=0x40100228:0x11111111 poke=0x4010022C:0x22222222 poke=0x40100230:0x00000000 poke=0x40100234:0x00000000
// PON_FIXTURE c_props: poke=0x40100238:0x00000000 poke=0x4010023C:0x00000000 poke=0x40100240:0x3F19999A poke=0x40100244:0x11111111 poke=0x40100248:0x22222222 poke=0x4010024C:0x3DCCCCCD
// PON_FIXTURE c_props: poke=0x40100250:0x00000001 poke=0x40100254:0x00000000 poke=0x40100258:0x3E4CCCCD poke=0x4010025C:0x3F19999A poke=0x40100260:0x11111111 poke=0x40100264:0x22222222
// PON_FIXTURE c_props: poke=0x40100268:0xBCA3D70A poke=0x4010026C:0x00000000 poke=0x40100300:0x40000000 poke=0x40100304:0xBE4CCCCD poke=0x40100308:0x3ECCCCCD poke=0x4010030C:0x11111111
// PON_FIXTURE c_props: poke=0x40100310:0x22222222 poke=0x40100314:0x3E800000 poke=0x40100318:0x00030000 poke=0x4010031C:0x3F800000 poke=0x40100320:0x00000000 poke=0x40100324:0x3ECCCCCD
// PON_FIXTURE c_props: poke=0x40100328:0x11111111 poke=0x4010032C:0x22222222 poke=0x40100330:0xBDCCCCCD poke=0x40100334:0x00000000 poke=0x40100338:0x3E800000 poke=0x4010033C:0x3CF5C28F
// PON_FIXTURE c_props: poke=0x40100340:0x3ECCCCCD poke=0x40100344:0x11111111 poke=0x40100348:0x22222222 poke=0x4010034C:0x00000000 poke=0x40100350:0x00000000 poke=0x40100354:0x3F000000
// PON_FIXTURE c_props: poke=0x40100358:0x00000000 poke=0x4010035C:0x3ECCCCCD poke=0x40100360:0x11111111 poke=0x40100364:0x22222222 poke=0x40100368:0x00000000 poke=0x4010036C:0x00000000
// PON_FIXTURE c_props: poke=0x40100400:0x3F800000 poke=0x40100404:0x00000000 poke=0x40100408:0x3F000000 poke=0x4010040C:0x11111111 poke=0x40100410:0x22222222 poke=0x40100414:0x7FC00000
// PON_FIXTURE c_props: poke=0x40100418:0x00000000 poke=0x4010041C:0x3F800000 poke=0x40100420:0x7FC00000 poke=0x40100424:0x3F000000 poke=0x40100428:0x11111111 poke=0x4010042C:0x22222222
// PON_FIXTURE c_props: poke=0x40100430:0x00000000 poke=0x40100434:0x00000001 poke=0x40100438:0x3F000000 poke=0x4010043C:0x00000000 poke=0x40100440:0x3F000000 poke=0x40100444:0x11111111
// PON_FIXTURE c_props: poke=0x40100448:0x22222222 poke=0x4010044C:0xBE800000 poke=0x40100450:0x00000000 poke=0x40100454:0x3F800000 poke=0x40100458:0x3C23D70A poke=0x4010045C:0x3F000000
// PON_FIXTURE c_props: poke=0x40100460:0x11111111 poke=0x40100464:0x22222222 poke=0x40100468:0x00000000 poke=0x4010046C:0x00000001
// PON_FIXTURE c_runtime: poke=0x40200100:0x00000004 poke=0x40200104:0x00000000 poke=0x40200108:0x3E800000 poke=0x4020010C:0x00000000 poke=0x40200110:0xBE000000 poke=0x40200114:0x00000000
// PON_FIXTURE c_runtime: poke=0x40200118:0x3D800000 poke=0x4020011C:0x00000000 poke=0x40200120:0x3F800000 poke=0x40200124:0x00000000 poke=0x40200128:0x00000000 poke=0x4020012C:0x00000000
// PON_FIXTURE c_runtime: poke=0x40200130:0x33333333 poke=0x40200134:0x33333333 poke=0x40200138:0x33333333 poke=0x4020013C:0x33333333 poke=0x40200200:0x00000000 poke=0x40200204:0x00000000
// PON_FIXTURE c_runtime: poke=0x40200208:0x00000000 poke=0x4020020C:0x00000000 poke=0x40200210:0x3F000000 poke=0x40200214:0x00000000 poke=0x40200218:0xBE99999A poke=0x4020021C:0x3F400000
// PON_FIXTURE c_runtime: poke=0x40200220:0x00000000 poke=0x40200224:0x00000000 poke=0x40200228:0x00000000 poke=0x4020022C:0x00000000 poke=0x40200230:0x00000000 poke=0x40200234:0x00000000
// PON_FIXTURE c_runtime: poke=0x40200238:0x00000000 poke=0x4020023C:0x00000000 poke=0x40200300:0x00000005 poke=0x40200304:0x00000000 poke=0x40200308:0xBF000000 poke=0x4020030C:0x00000000
// PON_FIXTURE c_runtime: poke=0x40200310:0x3E000000 poke=0x40200314:0x00000000 poke=0x40200318:0x3E4CCCCD poke=0x4020031C:0x40000000 poke=0x40200320:0x7FC00000 poke=0x40200324:0x00000000
// PON_FIXTURE c_runtime: poke=0x40200328:0x3F800000 poke=0x4020032C:0x00000000 poke=0x40200330:0x00000000 poke=0x40200334:0x00000000 poke=0x40200338:0x00000000 poke=0x4020033C:0x00000000
// Scenarios (one per argument, each consistent): contact points on a plane
// (normals equal), with different normals, with opposite normals, with short
// normals, all at one position, along (0.6, 0.8, 0), along z, three points
// whose mean radius rounds up to the 1e-6 limit; 0-4 points; point data
// with friction, without (m_00 = 0), coupled with the previous point, with
// NaN; runtime data with the radius to recompute (tangent (1, 0, 0)), with a
// zero tangent (rebuilt), with a NaN tangent; a rotated moving body with a
// fixed one, a moving body without rotation with a rotated one, two moving;
// the push-out limit (input + 0x10) -0.0 and NaN, tau NaN. Equalities at the compares
// (2s + 0.001 = e, |rhs| = 1e-10, u = -0.0) are in the data.
// PON_TEST: args={0x40000100|0x40000300|0x40000500|0x40000700|0x40000900|0x40000B00|0x40000D00|0x40000F00},{0|1|2|3|4|4|3|2},{0x40100100|0x40100200|0x40100300|0x40100400},{0x40200100|0x40200200|0x40200300},{0x40300100|0x40300200|0x40300300|0x40300400|0x40300500|0x40300600},0x40400100
// PON_TEST: ret=void seeds=320 use=c_bodies use=c_ins use=c_outs use=c_points use=c_props use=c_runtime
// The contact constraint: schema header {0x00011801, Jacobians, properties,
// body A, body B, 0x1C}; one linear row per point along its normal (schema
// word 0x00030402, or with the previous point 0x00050803 plus the off-diagonal
// term), then, when friction applies (sum m_00 * sum m_08 / n > 0), two
// friction rows along tangents of the mean normal through the mean position
// (schema 0x00051407: runtime + 4, off-diagonal, friction limit, 8) and, for
// several points, an angular row about the normal (schema 0x00061808, the
// mean radius appended).
PON_FUNC(0x0020F740) void hkJacobianBuilder_contact_0020F740(const hkJbContactPoint* points, int numPoints,
                                                             hkJbContactProperties* properties,
                                                             hkJbContactRuntime* runtime, const hkJbInput* in,
                                                             hkJbOutput* out) {
    const hkJbAccumulator* bodyA = in->m_bodyA;
    const hkJbAccumulator* bodyB = in->m_bodyB;
    f32 invN = (f32)((x87)1.0f / (x87)numPoints);
    hkJbSchemaWord* header = out->m_schema;
    header[2].m_pointer = properties;
    header[0].m_word = 0x00011801;
    header[3].m_pointer = (void*)bodyA;
    header[4].m_pointer = (void*)bodyB;
    header[5].m_word = 0x1C;
    header[1].m_pointer = out->m_jacobians;
    hkJbLinearRow* row = (hkJbLinearRow*)out->m_jacobians;
    hkJbSchemaWord* schema = header + 6;

    hkQuadReal positionSum = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    hkQuadReal normalSum = positionSum;
    x87 sum08 = 0.0f;
    x87 sum00 = 0.0f;
    for (int i = 0; i < numPoints; i++, row++, schema++) {
        const hkJbContactPoint* point = &points[i];
        hkJbContactProperties* props = &properties[i];
        row->m_linear.m_quad = point->m_normal.m_quad;
        hkJbBuildLinearRow(row, point->m_position.m_quad, point->m_position.m_quad, point->m_normal.m_quad, bodyA, bodyB);
        sum08 += props->m_08;
        sum00 += props->m_00;

        // The right-hand side from the distance and the point's data.
        x87 p14 = props->m_14;
        f32 d = (f32)((x87)hkJbW(point->m_position) - p14);
        f32 e = (f32)(-(x87)props->m_04 - d);
        x87 scaled = p14 * (x87)-0x1.9999ap-5f;
        f32 s = scaled < (x87)in->m_10 ? (f32)scaled : in->m_10;
        f32 u = (f32)((x87)s + p14);
        x87 rhs = (x87)d - s;
        if (((x87)s + s) + (x87)0.001f < (x87)e) {
            u = (f32)((x87)u - e);
            rhs += e;
        }
        if (__builtin_fabsl(rhs) < (x87)1.0e-10f) rhs = 0.0f;
        props->m_14 = u < 0.0f ? u : 0.0f;
        positionSum += point->m_position.m_quad;
        normalSum += point->m_normal.m_quad;
        hkJbW(row->m_linear) = (f32)hkJbNegate(rhs * in->m_tau);

        if (props->m_coupled == 0) {
            schema->m_word = 0x00030402;
        } else {
            // Solved together with the previous point: the 2x2 inverse.
            hkJbLinearRow* prev = row - 1;
            x87 coupling = (x87)hkJbCoupling(row, prev, bodyA, bodyB) * in->m_18;
            schema[-1].m_word = 0x00050803;
            x87 dPrev = hkJbW(prev->m_angularB);
            x87 dThis = hkJbW(row->m_angularB);
            x87 invDet = (x87)1.0f / (dPrev * dThis - coupling * coupling);
            f32 invDetF = (f32)invDet;
            hkJbW(prev->m_angularB) = (f32)(invDet * dThis);
            hkJbW(row->m_angularB) = (f32)(invDetF * dPrev);
            schema->m_float = (f32)hkJbNegate(invDetF * coupling);
        }
    }

    x87 frictionLimit = sum00 * (sum08 * invN);
    if (!(frictionLimit > 0.0f)) {
        out->m_schema = schema;
        out->m_jacobians = (char*)row;
        return;
    }

    // The friction plane's normal: the first point's normal when all agree,
    // else the normalised sum, else (0, 1, 0) without friction.
    f32 normalSumLength2 = hkJbSum3(normalSum * normalSum);
    hkQuadReal normal;
    if ((x87)invN * invN * normalSumLength2 > (x87)0x1.fff2e4p-1f) {
        normal = points[0].m_normal.m_quad;
    } else if (normalSumLength2 > 0.1f) {
        normal = hkQuadSplat(hkJbInvSqrt(normalSumLength2)) * normalSum;
    } else {
        normal = points[0].m_normal.m_quad;
        if (hkJbSum3(normal * normal) < 0.9f) {
            normal = (hkQuadReal){0.0f, 1.0f, 0.0f, 0.0f};
            frictionLimit = 0.0f;
        }
    }

    // The tangents: the stored one projected, rebuilt from the normal's two
    // largest components when it has become parallel to the normal.
    for (;;) {
        hkQuadReal c = hkJbCross(runtime->m_tangent0.m_quad, normal);
        runtime->m_tangent1.m_quad = c;
        if (hkJbSum3(c * c) > 0.001f) break;
        frictionLimit = 0.0f;
        f32 ax = __builtin_fabsf(normal[0]);
        f32 ay = __builtin_fabsf(normal[1]);
        f32 az = __builtin_fabsf(normal[2]);
        int smallest, i0, i1 = 2;
        f32 m;
        if (ay < ax) {
            smallest = 1;
            i0 = 0;
            m = ay;
        } else {
            smallest = 0;
            i0 = 1;
            m = ax;
        }
        if (az < m) {
            i1 = smallest;
            smallest = 2;
        }
        f32* t = (f32*)&runtime->m_tangent0;
        t[smallest] = 0.0f;
        t[i0] = normal[i1];
        t[i1] = -normal[i0];
    }
    hkQuadReal t1 = runtime->m_tangent1.m_quad;
    runtime->m_tangent1.m_quad = hkQuadSplat(hkJbInvSqrt(hkJbSum3(t1 * t1))) * t1;
    runtime->m_tangent0.m_quad = hkJbCross(normal, runtime->m_tangent1.m_quad);

    // Two friction rows through the mean position.
    hkQuadReal center = hkQuadSplat(invN) * positionSum;
    hkJbLinearRow* f0 = row;
    f0->m_linear.m_quad = runtime->m_tangent0.m_quad;
    hkJbBuildLinearRow(f0, center, center, runtime->m_tangent0.m_quad, bodyA, bodyB);
    hkJbW(f0->m_linear) = (f32)((x87)runtime->m_08 * in->m_tau);
    hkJbLinearRow* f1 = row + 1;
    f1->m_linear.m_quad = runtime->m_tangent1.m_quad;
    hkJbBuildLinearRow(f1, center, center, runtime->m_tangent1.m_quad, bodyA, bodyB);
    hkJbW(f1->m_linear) = (f32)((x87)runtime->m_10 * in->m_tau);
    f32 coupling = hkJbCoupling(f1, f0, bodyA, bodyB);
    frictionLimit *= in->m_1C;
    schema[0].m_word = 0x00051407;
    x87 d0 = hkJbW(f0->m_angularB);
    x87 d1 = hkJbW(f1->m_angularB);
    x87 invDet = (x87)1.0f / (d1 * d0 - (x87)coupling * coupling);
    f32 invDetF = (f32)invDet;
    hkJbW(f0->m_angularB) = (f32)(invDet * d1);
    hkJbW(f1->m_angularB) = (f32)(invDetF * d0);
    schema[1].m_pointer = &runtime->m_04;
    schema[4].m_word = 8;
    schema[2].m_float = (f32)hkJbNegate(invDetF * coupling);
    schema[3].m_float = (f32)frictionLimit;
    char* jacobians = (char*)(row + 2);
    hkJbSchemaWord* next = schema + 5;
    if (numPoints > 1) {
        // The mean distance of the points from the centre (recomputed on request).
        while (runtime->m_flags & 4) {
            runtime->m_radius = 0.0f;
            for (int i = 0; i < numPoints; i++) {
                hkQuadReal r = points[i].m_position.m_quad - center;
                f32 length = __builtin_ia32_sqrtss((hkQuadReal){hkJbSum3(r * r), 0.0f, 0.0f, 0.0f})[0];
                runtime->m_radius = (f32)((x87)length + runtime->m_radius);
            }
            x87 radius = (x87)invN * runtime->m_radius;
            runtime->m_radius = (f32)radius;
            if (radius < (x87)1.0e-6f) {
                out->m_jacobians = jacobians;
                out->m_schema = next;
                return;
            }
            runtime->m_flags &= ~4u;
        }
        // An angular row about the normal.
        hkJbAngularRow* g = (hkJbAngularRow*)jacobians;
        hkJbBuildAngularRow(g, normal, bodyA, bodyB);
        x87 invRadius = (x87)1.0f / runtime->m_radius;
        schema[5].m_float = runtime->m_radius;
        schema[0].m_word = 0x00061808;
        next = schema + 6;
        hkJbW(g->m_angularA) = (f32)(invRadius * hkJbW(g->m_angularA));
        hkJbW(g->m_angularB) = (f32)((x87)runtime->m_18 * in->m_tau);
        jacobians += sizeof(hkJbAngularRow);
    }
    out->m_schema = next;
    out->m_jacobians = jacobians;
}

// ---- fixtures of the builders below ----------------------------------------------------
// PON_FIXTURE b_ang: poke=0x40000100:0x3E99999A poke=0x40000104:0xBECCCCCD poke=0x40000108:0x3F000000 poke=0x4000010C:0x00000000 poke=0x40000110:0x3F333333 poke=0x40000114:0x3E4CCCCD
// PON_FIXTURE b_ang: poke=0x40000118:0xBDCCCCCD poke=0x4000011C:0x00000000 poke=0x40000120:0x00000000 poke=0x40000124:0x00000000 poke=0x40000128:0x3F800000 poke=0x4000012C:0x00000000
// PON_FIXTURE b_ang: poke=0x40000200:0x7FC00000 poke=0x40000204:0x3E800000 poke=0x40000208:0xBE000000 poke=0x4000020C:0x00000000 poke=0x40000210:0x3F000000 poke=0x40000214:0x3F000000
// PON_FIXTURE b_ang: poke=0x40000218:0x3F000000 poke=0x4000021C:0x00000000 poke=0x40000220:0x3EF5C28F poke=0x40000224:0x3F19999A poke=0x40000228:0x3F23D70A poke=0x4000022C:0x00000000
// PON_FIXTURE b_ang: poke=0x40000300:0x3A83126F poke=0x40000304:0x399D4952 poke=0x40000308:0xBA378034 poke=0x4000030C:0x00000000 poke=0x40000310:0x3DCCCCCD poke=0x40000314:0x3E99999A
// PON_FIXTURE b_ang: poke=0x40000318:0x3F333333 poke=0x4000031C:0x00000000 poke=0x40000320:0x00000000 poke=0x40000324:0x00000000 poke=0x40000328:0x00000000 poke=0x4000032C:0x00000000
// PON_FIXTURE b_ang: poke=0x40000500:0x3F800000 poke=0x40000504:0x32400000 poke=0x40000508:0x3F800000 poke=0x4000050C:0x00000000 poke=0x40000510:0xBF800000 poke=0x40000514:0x32000000
// PON_FIXTURE b_ang: poke=0x40000518:0x3F800000 poke=0x4000051C:0x00000000 poke=0x40000520:0x3F19999A poke=0x40000524:0x3F4CCCCD poke=0x40000528:0x00000000 poke=0x4000052C:0x00000000
// PON_FIXTURE b_ang: poke=0x40000400:0x3F19999A poke=0x40000404:0x00000000 poke=0x40000408:0xBF4CCCCD poke=0x4000040C:0x00000000 poke=0x40000410:0x3E4CCCCD poke=0x40000414:0x3F666666
// PON_FIXTURE b_ang: poke=0x40000418:0x3ECCCCCD poke=0x4000041C:0x00000000 poke=0x40000420:0xBF19999A poke=0x40000424:0x00000000 poke=0x40000428:0x3F4CCCCD poke=0x4000042C:0x00000000
// PON_FIXTURE b_rows: poke=0x40000100:0x40000800 poke=0x40000104:0x40000900 poke=0x40000108:0x3F19999A poke=0x4000010C:0x00000003 poke=0x40000200:0x40000800 poke=0x40000204:0x40000900
// PON_FIXTURE b_rows: poke=0x40000208:0x3E800000 poke=0x4000020C:0x00000000 poke=0x40000300:0x40000A00 poke=0x40000304:0x40000900 poke=0x40000308:0xBFC00000 poke=0x4000030C:0x00000001
// PON_FIXTURE b_rows: poke=0x40000400:0x40000A00 poke=0x40000404:0x40000980 poke=0x40000408:0x3F400000 poke=0x4000040C:0x00000002 poke=0x40000800:0x3F800000 poke=0x40000804:0x00000000
// PON_FIXTURE b_rows: poke=0x40000808:0x00000000 poke=0x4000080C:0x00000000 poke=0x40000810:0x00000000 poke=0x40000814:0x3F800000 poke=0x40000818:0x00000000 poke=0x4000081C:0x00000000
// PON_FIXTURE b_rows: poke=0x40000820:0x00000000 poke=0x40000824:0x00000000 poke=0x40000828:0x3F800000 poke=0x4000082C:0x00000000 poke=0x40000900:0x12345678 poke=0x40000904:0x3CA3D70A
// PON_FIXTURE b_rows: poke=0x40000908:0x9ABCDEF0 poke=0x4000090C:0xBD4CCCCD poke=0x40000910:0x00000000 poke=0x40000914:0x3E000000 poke=0x40000918:0x00000000 poke=0x4000091C:0x7FC00000
// PON_FIXTURE b_rows: poke=0x40000980:0x00000000 poke=0x40000984:0xBE99999A poke=0x40000988:0x00000000 poke=0x4000098C:0x3ECCCCCD poke=0x40000A00:0x3EF5C28F poke=0x40000A04:0x3F19999A
// PON_FIXTURE b_rows: poke=0x40000A08:0x3F23D70A poke=0x40000A0C:0x00000000 poke=0x40000A10:0xBF4CCCCD poke=0x40000A14:0x3F19999A poke=0x40000A18:0x00000000 poke=0x40000A1C:0x00000000
// PON_FIXTURE b_lim: poke=0x40000100:0x00000000 poke=0x40000104:0x3F800000 poke=0x40000108:0x00000000 poke=0x4000010C:0x00000000 poke=0x40000110:0x3E99999A poke=0x40000114:0xBE4CCCCD
// PON_FIXTURE b_lim: poke=0x40000118:0x3D4CCCCD poke=0x40000200:0x3EF5C28F poke=0x40000204:0xBF19999A poke=0x40000208:0x3F23D70A poke=0x4000020C:0x00000000 poke=0x40000210:0x7FC00000
// PON_FIXTURE b_lim: poke=0x40000214:0x3FC00000 poke=0x40000218:0xBE800000 poke=0x40000300:0x00000000 poke=0x40000304:0x00000000 poke=0x40000308:0x00000000 poke=0x4000030C:0x00000000
// PON_FIXTURE b_lim: poke=0x40000310:0xBF333333 poke=0x40000314:0x3DCCCCCD poke=0x40000318:0x7FC00000
// PON_FIXTURE b_tr: poke=0x40000100:0x3F481981 poke=0x40000104:0x3F0CD47C poke=0x40000108:0xBE9681A6 poke=0x4000010C:0x00000000 poke=0x40000110:0xBEF74282 poke=0x40000114:0x3F54FFED
// PON_FIXTURE b_tr: poke=0x40000118:0x3E8BC0EF poke=0x4000011C:0x00000000 poke=0x40000120:0x3ECA1B56 poke=0x40000124:0xBD92363B poke=0x40000128:0x3F6A7FF7 poke=0x4000012C:0x00000000
// PON_FIXTURE b_tr: poke=0x40000130:0x3FC00000 poke=0x40000134:0xC0000000 poke=0x40000138:0x3E800000 poke=0x4000013C:0x00000000 poke=0x40000200:0x3F800000 poke=0x40000204:0x00000000
// PON_FIXTURE b_tr: poke=0x40000208:0x00000000 poke=0x4000020C:0x00000000 poke=0x40000210:0x00000000 poke=0x40000214:0x3F800000 poke=0x40000218:0x00000000 poke=0x4000021C:0x00000000
// PON_FIXTURE b_tr: poke=0x40000220:0x00000000 poke=0x40000224:0x00000000 poke=0x40000228:0x3F800000 poke=0x4000022C:0x00000000 poke=0x40000230:0x00000000 poke=0x40000234:0x00000000
// PON_FIXTURE b_tr: poke=0x40000238:0x00000000 poke=0x4000023C:0x00000000 poke=0x40100100:0x3F1C0327 poke=0x40100104:0xBF0DF17C poke=0x40100108:0xBF111487 poke=0x4010010C:0x00000000
// PON_FIXTURE b_tr: poke=0x40100110:0xBF4AD781 poke=0x40100114:0xBECD272D poke=0x40100118:0xBEEB891E poke=0x4010011C:0x00000000 poke=0x40100120:0x3CE550FC poke=0x40100124:0x3F3AB98E
// PON_FIXTURE b_tr: poke=0x40100128:0xBF2EFB3C poke=0x4010012C:0x00000000 poke=0x40100130:0xBF400000 poke=0x40100134:0x40400000 poke=0x40100138:0x3FA00000 poke=0x4010013C:0x00000000
// PON_FIXTURE b_tr: poke=0x40100200:0x3EE83DC0 poke=0x40100204:0x00000000 poke=0x40100208:0xBF64262A poke=0x4010020C:0x00000000 poke=0x40100210:0x00000000 poke=0x40100214:0x3F800000
// PON_FIXTURE b_tr: poke=0x40100218:0x00000000 poke=0x4010021C:0x00000000 poke=0x40100220:0x3F64262A poke=0x40100224:0x00000000 poke=0x40100228:0x3EE83DC0 poke=0x4010022C:0x00000000
// PON_FIXTURE b_tr: poke=0x40100230:0x41200000 poke=0x40100234:0x3F000000 poke=0x40100238:0xC0800000 poke=0x4010023C:0x00000000
// PON_FIXTURE b_piv: poke=0x40200100:0x3DCCCCCD poke=0x40200104:0x3E4CCCCD poke=0x40200108:0xBE99999A poke=0x4020010C:0x00000000 poke=0x40200200:0x3F800000 poke=0x40200204:0xBF000000
// PON_FIXTURE b_piv: poke=0x40200208:0x3E800000 poke=0x4020020C:0x3F800000 poke=0x40200300:0xBE4CCCCD poke=0x40200304:0x3ECCCCCD poke=0x40200308:0x3F19999A poke=0x4020030C:0x00000000
// PON_FIXTURE b_piv: poke=0x40200400:0x3F800000 poke=0x40200404:0xBF000000 poke=0x40200408:0x3E800000 poke=0x4020040C:0x3F800000 poke=0x40200500:0x7FC00000 poke=0x40200504:0x00000000
// PON_FIXTURE b_piv: poke=0x40200508:0x3F800000 poke=0x4020050C:0x00000000

// ---- the schema header ---------------------------------------------------------------------
void hkJacobianSchema_writeHeader_0020EE40(const hkJbInput* in, hkJbOutput* out, void* runtime, int runtimeSize);

// A constraint's schema header (0x18 bytes): {0x00011801, its first Jacobian
// row, its runtime data, body A, body B, the runtime data's size}.
// PON_TEST: args=ptr,ptr,ptr,{8|0x1C|0x40} ret=void poke=0x40100100:0x41200000 poke=0x40100104:0x41300000
PON_FUNC(0x0020EE40) void hkJacobianSchema_writeHeader_0020EE40(const hkJbInput* in, hkJbOutput* out, void* runtime,
                                                                int runtimeSize) {
    hkJbSchemaWord* schema = out->m_schema;
    char* jacobians = out->m_jacobians;
    hkJbAccumulator* bodyB = in->m_bodyB;
    schema[3].m_pointer = in->m_bodyA;
    schema[2].m_pointer = runtime;
    schema[4].m_pointer = bodyB;
    schema[5].m_word = runtimeSize;
    schema[0].m_word = 0x00011801;
    schema[1].m_pointer = jacobians;
    out->m_schema = schema + 6;
}

// ---- angular rows -----------------------------------------------------------------------------
// The data of one angular row (hypothesis): two vectors whose dot product is
// the error, then the axis.
struct hkJbAngularRowData {
    hkVector4 m_a;      // 0x00
    hkVector4 m_b;      // 0x10
    hkVector4 m_axis;   // 0x20
};

void hkJacobianBuilder_angularRow_0020EE80(const hkJbAngularRowData* data, const hkJbInput* in, hkJbOutput* out);

// One angular row (schema word 0x0004040C); w of the B part: -(a . b) * tau
// (x87, summed z, y, x).
// Data: an axis along z with an error, a unit axis with a NaN error term, a
// zero axis, an axis in the xz plane, an error that cancels (1 + 3 2^-55 - 1:
// the summation order shows); the bodies and inputs of the contact
// builder's test.
// PON_TEST: args={0x40000100|0x40000200|0x40000300|0x40000400|0x40000500},{0x40300100|0x40300200|0x40300300|0x40300400|0x40300500|0x40300600},0x40400100
// PON_TEST: ret=void seeds=96 use=b_ang use=c_bodies use=c_ins use=c_outs
PON_FUNC(0x0020EE80) void hkJacobianBuilder_angularRow_0020EE80(const hkJbAngularRowData* data, const hkJbInput* in,
                                                                hkJbOutput* out) {
    hkJbAngularRow* row = (hkJbAngularRow*)out->m_jacobians;
    hkJbSchemaWord* schema = out->m_schema;
    hkJbBuildAngularRow(row, data->m_axis.m_quad, in->m_bodyA, in->m_bodyB);
    const f32* a = (const f32*)&data->m_a;
    const f32* b = (const f32*)&data->m_b;
    x87 error = ((x87)b[2] * a[2] + (x87)b[1] * a[1]) + (x87)b[0] * a[0];
    schema->m_word = 0x0004040C;
    out->m_jacobians = (char*)(row + 1);
    out->m_schema = schema + 1;
    hkJbW(row->m_angularB) = (f32)hkJbNegate(error * in->m_tau);
}

// Several angular rows (hypothesis: one per constrained axis).
struct hkJbAngularTarget {
    u32 m_00;
    f32 m_value;   // 0x04: the row's right-hand side before tau
};
struct hkJbAngularRowsData {
    const hkVector4* m_axes;              // 0x00
    const hkJbAngularTarget* m_targets;   // 0x04
    f32 m_08;                             // 0x08: times input + 8: the schema's float
    s32 m_numRows;                        // 0x0C
};

void hkJacobianBuilder_angularRows_0020EFD0(const hkJbAngularRowsData* data, const hkJbInput* in, hkJbOutput* out);

// One angular row per axis: schema {0x00040809, input m_08 * data m_08} each;
// w of the B part: the target times tau.
// Data: the three axes, none, one, two (targets with NaN).
// PON_TEST: args={0x40000100|0x40000200|0x40000300|0x40000400},{0x40300100|0x40300200|0x40300300|0x40300400|0x40300500|0x40300600},0x40400100
// PON_TEST: ret=void seeds=96 use=b_rows use=c_bodies use=c_ins use=c_outs
PON_FUNC(0x0020EFD0) void hkJacobianBuilder_angularRows_0020EFD0(const hkJbAngularRowsData* data, const hkJbInput* in,
                                                                 hkJbOutput* out) {
    hkJbAngularRow* row = (hkJbAngularRow*)out->m_jacobians;
    hkJbSchemaWord* schema = out->m_schema;
    const hkVector4* axes = data->m_axes;
    const hkJbAngularTarget* targets = data->m_targets;
    int numRows = data->m_numRows;
    for (int i = 0; i < numRows; i++, row++, schema += 2) {
        hkJbBuildAngularRow(row, axes[i].m_quad, in->m_bodyA, in->m_bodyB);
        schema[0].m_word = 0x00040809;
        schema[1].m_float = (f32)((x87)in->m_08 * data->m_08);
        hkJbW(row->m_angularB) = (f32)((x87)targets[i].m_value * in->m_tau);
    }
    out->m_jacobians = (char*)row;
    out->m_schema = schema;
}

// One angular row with three factors (hypothesis: a limit or motor).
struct hkJbAngularLimitData {
    hkVector4 m_axis;   // 0x00
    f32 m_10;
    f32 m_14;
    f32 m_18;           // 0x18: the row's right-hand side before -tau
};

void hkJacobianBuilder_angularRowHalf_0020F160(const hkJbAngularLimitData* data, const hkJbInput* in, hkJbOutput* out);

// Schema {0x0004100A, -tau * m_10, -tau * m_14, 0.5}; w of the A part halved,
// of the B part -tau * m_18.
// Data: the y axis, a unit axis with NaN, a zero axis with NaN.
// PON_TEST: args={0x40000100|0x40000200|0x40000300},{0x40300100|0x40300200|0x40300300|0x40300400|0x40300500|0x40300600},0x40400100
// PON_TEST: ret=void seeds=96 use=b_lim use=c_bodies use=c_ins use=c_outs
PON_FUNC(0x0020F160) void hkJacobianBuilder_angularRowHalf_0020F160(const hkJbAngularLimitData* data,
                                                                    const hkJbInput* in, hkJbOutput* out) {
    hkJbAngularRow* row = (hkJbAngularRow*)out->m_jacobians;
    hkJbSchemaWord* schema = out->m_schema;
    hkJbBuildAngularRow(row, data->m_axis.m_quad, in->m_bodyA, in->m_bodyB);
    x87 negTau = -(x87)in->m_tau;
    schema[1].m_float = (f32)(negTau * data->m_10);
    schema[0].m_word = 0x0004100A;
    schema[3].m_float = 0.5f;
    schema[2].m_float = (f32)(negTau * data->m_14);
    out->m_schema = schema + 4;
    out->m_jacobians = (char*)(row + 1);
    hkJbW(row->m_angularB) = (f32)(negTau * data->m_18);
    hkJbW(row->m_angularA) = (f32)((x87)hkJbW(row->m_angularA) * 0.5f);
}

// ---- three linear rows (point to point) ----------------------------------------------------
// The x, y and z axes (.data, read by the builders below).
extern const hkVector4 g_hkIdentityRows_002E47C0[3];
PON_REF(0x002E47C0, &g_hkIdentityRows_002E47C0);

// Three linear rows along the axes between the points pA (on A) and pB (on
// B); w of the linear part: ((pB - pA) . axis) * tau; schema word 0x0003040D
// each. The points are read again for every row.
static inline void hkJbBuildLinearRows3(const hkVector4* pointA, const hkVector4* pointB, const hkJbInput* in,
                                        hkJbOutput* out) {
    const hkJbAccumulator* bodyA = in->m_bodyA;
    const hkJbAccumulator* bodyB = in->m_bodyB;
    hkJbLinearRow* row = (hkJbLinearRow*)out->m_jacobians;
    hkJbSchemaWord* schema = out->m_schema;
    for (int i = 0; i < 3; i++, row++, schema++) {
        const hkVector4* axis = &g_hkIdentityRows_002E47C0[i];
        row->m_linear.m_quad = axis->m_quad;
        hkJbBuildLinearRow(row, pointA->m_quad, pointB->m_quad, axis->m_quad, bodyA, bodyB);
        hkJbW(row->m_linear) = (f32)((x87)hkJbSum3((pointB->m_quad - pointA->m_quad) * axis->m_quad) * in->m_tau);
        schema->m_word = 0x0003040D;
    }
    out->m_schema = schema;
    out->m_jacobians = (char*)row;
}

void hkJacobianBuilder_linear3_0020F540(const hkVector4* pointA, const hkVector4* pointB, const hkJbInput* in,
                                        hkJbOutput* out);

// From two world points.
// Points: two different, two equal, one with NaN.
// PON_TEST: args={0x40200100|0x40200200|0x40200500},{0x40200300|0x40200400},{0x40300100|0x40300200|0x40300300|0x40300400|0x40300500|0x40300600},0x40400100
// PON_TEST: ret=void seeds=96 use=b_piv use=c_bodies use=c_ins use=c_outs
PON_FUNC(0x0020F540) void hkJacobianBuilder_linear3_0020F540(const hkVector4* pointA, const hkVector4* pointB,
                                                             const hkJbInput* in, hkJbOutput* out) {
    hkJbBuildLinearRows3(pointA, pointB, in, out);
}

void hkJacobianBuilder_ballSocket_0020F2C0(const hkTransform* transformA, const hkTransform* transformB,
                                           const hkVector4* pivotA, const hkVector4* pivotB, const hkJbInput* in,
                                           hkJbOutput* out);

// t * v as the builders compute it: (c0 x + c1 y) + (c2 z + t).
static inline hkQuadReal hkJbTransformPos(const hkTransform* t, hkQuadReal v) {
    return (t->m_rotation[0].m_quad * HK_SPLAT(v, 0) + t->m_rotation[1].m_quad * HK_SPLAT(v, 1)) +
           (t->m_rotation[2].m_quad * HK_SPLAT(v, 2) + t->m_translation.m_quad);
}

// From two pivots in the bodies' frames (the pivots transformed once).
// Transforms: rotated and translated, identity; pivots as for 0x0020F540.
// PON_TEST: args={0x40000100|0x40000200},{0x40100100|0x40100200},{0x40200100|0x40200200|0x40200500},{0x40200300|0x40200400},{0x40300100|0x40300200|0x40300300|0x40300400|0x40300500|0x40300600},0x40400100
// PON_TEST: ret=void seeds=96 use=b_tr use=b_piv use=c_bodies use=c_ins use=c_outs
PON_FUNC(0x0020F2C0) void hkJacobianBuilder_ballSocket_0020F2C0(const hkTransform* transformA,
                                                                const hkTransform* transformB, const hkVector4* pivotA,
                                                                const hkVector4* pivotB, const hkJbInput* in,
                                                                hkJbOutput* out) {
    hkVector4 pointA;
    hkVector4 pointB;
    pointA.m_quad = hkJbTransformPos(transformA, pivotA->m_quad);
    pointB.m_quad = hkJbTransformPos(transformB, pivotB->m_quad);
    hkJbBuildLinearRows3(&pointA, &pointB, in, out);
}
