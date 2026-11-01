// hkNullAgent.cpp - Havok library (hkcollide): the null agent (0x0019CD00-
// 0x0019CD42; vftable 0x002B17D0, no RTTI) and the shared `false` slot. The
// object's .rdata is the vftable (after the list shape's name): slots 0 the
// agents' deleting destructor 0x00198CF0, 1/2/4 the empty 4-argument query
// 0x0019CD30, 3 the empty linear cast 0x0019CD40, 5 the empty cleanup
// 0x001D66A0, 6 0x0019CD00, 7 0x001896F0. Agents return the static instance
// (0x0037B3D8) for pairs that do not collide. Names are hypotheses.
#include "havok/hkcollide/hkShapes.h"

extern hkNullAgent g_hkNullAgent_0037B3D8;
PON_REF(0x0037B3D8, &g_hkNullAgent_0037B3D8);

// `*result = false`: slot 6 of the agents' vftables (the null agent and the
// agents of part 1), and hkStreamWriter's seekTellSupported default (slot 4 of
// hkDebugConsoleStreamWriter 0x0029EB78 and the buffered writer 0x002B0618):
// linker-folded (descriptive name).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0019CD00) hkBool* __thiscall hkReturnFalse_0019CD00(const void*, hkBool* result) {
    result->m_bool = 0;
    return result;
}

// The static instance.
// PON_TEST: ret=ptr
PON_FUNC(0x0019CD10) hkCollisionAgent* hkNullAgent::getNullAgent() {
    return &g_hkNullAgent_0037B3D8;
}

// The constructor (no contact manager).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0019CD20) hkNullAgent::hkNullAgent() {
    m_contactMgr = NULL;
}

// Slots 1, 2 and 4 (and other library vftables' 4-argument slots, e.g.
// 0x002B1E74): nothing to do.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void
PON_FUNC(0x0019CD30) void hkNullAgent::getPenetrations(const hkCdBody&, const hkCdBody&, const hkCollisionInput&,
                                                       hkCdBodyPairCollector&) {}

// Slot 3: nothing to cast.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr ret=void
PON_FUNC(0x0019CD40) void hkNullAgent::linearCast(const hkCdBody&, const hkCdBody&, const hkCollisionInput&,
                                                  hkCdPointCollector&, hkCdPointCollector*) {}
