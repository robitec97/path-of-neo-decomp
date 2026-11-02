// hkPhantomBroadPhaseListener.cpp - Havok dynamics library: the world's
// broad phase listener for phantoms (0x001AFD50-0x001AFE2F; vftable 0x002B1E5C:
// deleting destructor 0x00206970, outside this block). The world stores the
// vftable into a 4-byte object at +0x13C and gives it to the broad phase
// dispatcher. A new or removed broad phase pair whose handle belongs to a
// phantom (handle type 2, hkCollidable::m_type) adds or removes the other
// collidable from the phantom's overlaps. No .rdata. Class name hypothesis
// (Havok's name for this listener; evidence: behaviour and the world's use).
#include "havok/hkdynamics/hkdynamics.h"

class hkPhantomBroadPhaseListener : public hkBroadPhaseListener {
public:
    void addCollisionPair(const hkBroadPhaseHandlePair& pair) override;      // 0x001AFD50
    void removeCollisionPair(const hkBroadPhaseHandlePair& pair) override;   // 0x001AFDD0
};

// The type of a broad phase handle (its collidable's m_type, handle + 8).
static inline s32 hkHandleType(const void* handle) {
    return ((const s32*)handle)[2];
}
// The collidable of a handle that may be NULL (the original tests it even
// after reading through it; the barrier keeps clang from folding the test).
static inline hkCollidable* hkPairCollidable(const void* handle) {
    __asm__("" : "+r"(handle));
    return hkHandleCollidable(handle);
}

// The pair's handles: 0x40200110 / 0x40300110 (collidables 0x40200100 /
// 0x40300100, owners: phantoms 0x40400100 / 0x40500100 with
// hkSimpleShapePhantom's vftable 0x002B20D0), swapped or NULL in some seeds.
// A NULL handle reads the lazily mapped page 0 (type at 8, owner at 0x20:
// phantom 0x40600100).
// PON_FIXTURE pair: poke=0x40000100:{0x40200110|0x40300110|0|0x40200110|0x40300110}
// PON_FIXTURE pair: poke=0x40000104:{0x40300110|0x40200110|0x40300110|0|0x40300110}
// PON_FIXTURE pair: poke=0x40200118:{2|1|2} poke=0x40300118:{1|2|2|2} poke=0x00000008:{2|1}
// PON_FIXTURE pair: poke=0x40200120:0x40400100 poke=0x40300120:0x40500100 poke=0x00000020:0x40600100
// PON_FIXTURE pair: poke=0x40400100:0x002B20D0 poke=0x40500100:0x002B20D0 poke=0x40600100:0x002B20D0

// A new pair: each phantom of the pair adds the other collidable (hkBool 0).
// PON_TEST: conv=thiscall args=0x40000100 ret=void use=pair
PON_FUNC(0x001AFD50) void hkPhantomBroadPhaseListener::addCollisionPair(const hkBroadPhaseHandlePair& pair) {
    if (hkHandleType(pair.m_a) == 2) {
        hkCollidable* a = hkPairCollidable(pair.m_a);
        hkCollidable* b = hkPairCollidable(pair.m_b);
        ((hkPhantom*)a->m_owner)->addOverlappingCollidable(b, 0);
    }
    if (hkHandleType(pair.m_b) == 2) {
        hkCollidable* a = hkPairCollidable(pair.m_a);
        hkCollidable* b = hkPairCollidable(pair.m_b);
        ((hkPhantom*)b->m_owner)->addOverlappingCollidable(a, 0);
    }
}

// A removed pair: each phantom of the pair removes the other collidable.
// PON_TEST: conv=thiscall args=0x40000100 ret=void use=pair
PON_FUNC(0x001AFDD0) void hkPhantomBroadPhaseListener::removeCollisionPair(const hkBroadPhaseHandlePair& pair) {
    if (hkHandleType(pair.m_a) == 2) {
        hkCollidable* a = hkPairCollidable(pair.m_a);
        hkCollidable* b = hkPairCollidable(pair.m_b);
        ((hkPhantom*)a->m_owner)->removeOverlappingCollidable(b);
    }
    if (hkHandleType(pair.m_b) == 2) {
        hkCollidable* a = hkPairCollidable(pair.m_a);
        hkCollidable* b = hkPairCollidable(pair.m_b);
        ((hkPhantom*)b->m_owner)->removeOverlappingCollidable(a);
    }
}
