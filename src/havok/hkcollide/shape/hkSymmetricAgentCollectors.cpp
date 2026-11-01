// hkSymmetricAgentCollectors.cpp - Havok library (hkcollide): slot 1 of the
// flipping collectors the symmetric agents wrap around the caller's collector
// (0x0019CBE0-0x0019CCF6): an agent run with bodies B and A reports through
// them as if run with A and B. Their vftables (0x002B0A44, 0x002B0A4C,
// 0x002B0A54) and destructors are emitted with the agents that use them;
// classes from Havok part 1's agent/hkAgentLibB.h. Names are hypotheses.
#include "havok/hkcollide/agent/hkAgentLibB.h"

// ---- test fixtures --------------------------------------------------------------
// "child": the wrapped collector (0x4B000000) has a stub slot 1
// (config/stub_stack_bytes.d/hkShapes.tsv) and an early-out distance.
// PON_FIXTURE child: poke=0x4F000108:0x4B000000 poke=0x4F000120:0x4B000000 poke=0x4B000000:0x4A640000
// PON_FIXTURE child: poke=0x4A640004:0x5B640004 poke=0x4B000004:{0x3F800000|0x7F7FFFFF|0}
// "point": the point (position, its w the distance; normal; bodies).
// PON_FIXTURE point: poke=0x40000100:{0x3F800000|0|0xC1200000} poke=0x40000104:{0|0x3F000000|0x3F800000}
// PON_FIXTURE point: poke=0x40000108:{0x40000000|0|0xBDCCCCCD} poke=0x4000010C:{0x3E800000|0xBDCCCCCD|0|0x7FC00000}
// PON_FIXTURE point: poke=0x40000110:{0|0x3F800000|0x3F13CD3A} poke=0x40000114:{0x3F800000|0|0xBF13CD3A}
// PON_FIXTURE point: poke=0x40000118:{0|0x3F13CD3A} poke=0x4000011C:{0|0x7FC00000}
// PON_FIXTURE point: poke=0x40000120:0x4C100000 poke=0x40000124:0x4C200000

// The pair with the bodies exchanged.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x4F000108:0x4B000000 poke=0x4B000000:0x4A650000
// PON_TEST: poke=0x4A650004:0x5B650004
PON_FUNC(0x0019CBE0) void hkSymmetricAgentFlipBodyCollector::addCdBodyPair(const hkCdBody& bodyA, const hkCdBody& bodyB) {
    m_child->addCdBodyPair(bodyB, bodyA);
}

// The point moved by its distance along the normal (onto the other body), the
// normal negated, the bodies exchanged; the child's early-out distance is
// copied back.
// PON_TEST: conv=thiscall args=ptr ret=void use=child use=point deref=0x5B640004:0:40
PON_FUNC(0x0019CC00) void hkSymmetricAgentFlipCollector::addCdPoint(const hkCdPoint& point) {
    hkCdPoint flipped;
    f32 distance = point.m_contact.m_position.m_quad[3];
    flipped.m_contact.m_position.m_quad =
        point.m_contact.m_position.m_quad + hkQuadSplat(distance) * point.m_contact.m_separatingNormal.m_quad;
    flipped.m_contact.m_position.m_quad[3] = distance;
    flipped.m_contact.m_separatingNormal.m_quad = hkNegateB(point.m_contact.m_separatingNormal.m_quad);
    flipped.m_cdBodyA = point.m_cdBodyB;
    flipped.m_cdBodyB = point.m_cdBodyA;
    m_child->addCdPoint(flipped);
    m_earlyOutDistance = m_child->m_earlyOutDistance;
}

// The same for linear casts: the point is moved by its distance along the
// cast path instead.
// PON_TEST: conv=thiscall args=ptr ret=void use=child use=point deref=0x5B640004:0:40
// PON_TEST: poke=0x4F000110:{0x3F800000|0|0xC0000000} poke=0x4F000114:{0|0x3F13CD3A|0x41200000} poke=0x4F000118:{0|0xBF800000}
// PON_TEST: poke=0x4F00011C:{0|0x3F800000}
PON_FUNC(0x0019CC80) void hkSymmetricAgentFlipCastCollector::addCdPoint(const hkCdPoint& point) {
    hkCdPoint flipped;
    f32 distance = point.m_contact.m_position.m_quad[3];
    flipped.m_contact.m_position.m_quad = point.m_contact.m_position.m_quad + hkQuadSplat(distance) * ((const hkVector4*)m_path)->m_quad;
    flipped.m_contact.m_position.m_quad[3] = distance;
    flipped.m_contact.m_separatingNormal.m_quad = hkNegateB(point.m_contact.m_separatingNormal.m_quad);
    flipped.m_cdBodyA = point.m_cdBodyB;
    flipped.m_cdBodyB = point.m_cdBodyA;
    m_child->addCdPoint(flipped);
    m_earlyOutDistance = m_child->m_earlyOutDistance;
}
