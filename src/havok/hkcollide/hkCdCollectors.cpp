// hkCdCollectors.cpp - Havok library (hkcollide): slot 1 of two small
// collectors whose vftables the agents use on the stack (0x001A3E80 /
// 0x001A3E90, out-of-line between the GJK solver and the shape reflection
// helpers):
// - vftable 0x002B0F4C (0x00186480, 0x001A3E80): a pair collector that only
//   records that a pair was reported (hkBvAgent.cpp: hkFlagCdBodyPairCollector);
// - vftable 0x002B0F54 (0x00198AC0, 0x001A3E90): a point collector that keeps
//   the closest point (hkBvAgent.cpp: hkFlagCdPointCollector,
//   hkIterativeLinearCastAgent.cpp: hkLinearCastClosestCollector).
// No RTTI. The slots are defined here as non-virtual methods of layout structs
// (the vftables are the original's; other files declare the classes with
// their own names). Names are descriptive.
#include "havok/hkcollide/hkcollide.h"

// The pair collector: +4 the flag.
struct hkFlagCdBodyPairCollectorSlots {
    void* m_vftable;     // 0x00
    hkBool m_hit;        // 0x04
    void addCdBodyPair(const hkCdBody& bodyA, const hkCdBody& bodyB);
};

// The closest point collector: the early-out distance (+4), whether a point
// is kept (+8) and the kept point (+0x10, its distance in the position's w).
struct __attribute__((aligned(16))) hkClosestCdPointCollectorSlots {
    void* m_vftable;             // 0x00
    f32 m_earlyOutDistance;      // 0x04
    hkBool m_hit;                // 0x08
    u8 m_09[7];
    hkContactPoint m_point;      // 0x10
    void addCdPoint(const hkCdPoint& point);
};
PON_OFFSET(hkClosestCdPointCollectorSlots, m_point, 0x10);
PON_SIZE(hkClosestCdPointCollectorSlots, 0x30);

// Slot 1 of 0x002B0F4C: a pair was reported (the bodies are not read).
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,ptr ret=void
PON_FUNC(0x001A3E80) void hkFlagCdBodyPairCollectorSlots::addCdBodyPair(const hkCdBody&, const hkCdBody&) {
    m_hit.m_bool = 1;
}

// Slot 1 of 0x002B0F54: the point (position and normal) replaces the kept one
// if none is kept or it is closer (NaN distances never replace); the early
// out distance becomes its distance.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100 ret=void
// PON_TEST: poke=0x4F000108:{0|1|0x100|0x7F} poke=0x4F00011C:{0x3F800000|0xBF000000|0x7FC00000|0x7F7FFFFF|0x3DCCCCCD}
// PON_TEST: poke=0x4000010C:{0x3F000000|0x3F800000|0xBF800000|0x7FC00000|0x3DCCCCCD|0x7F7FFFFF}
PON_FUNC(0x001A3E90) void hkClosestCdPointCollectorSlots::addCdPoint(const hkCdPoint& point) {
    if (m_hit.m_bool && !(point.m_contact.m_position.m_quad[3] < m_point.m_position.m_quad[3]))
        return;
    m_hit.m_bool = 1;
    m_point = point.m_contact;
    m_earlyOutDistance = point.m_contact.m_position.m_quad[3];
}
