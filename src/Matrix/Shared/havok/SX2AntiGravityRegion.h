// SX2AntiGravityRegion.h - an AABB phantom that cancels gravity on the rigid
// bodies inside it (RTTI SX2AntiGravityRegion: hkAabbPhantom; vftable
// 0x0029EACC). Keyframed and fixed bodies (motion types 6 and 7) are left alone.
// Slot names 7/8 are hypotheses from what the overrides do.
#pragma once
#include "Matrix/Shared/havok/SX2AntiGravityAction.h"

class SX2AntiGravityRegion : public hkAabbPhantom {
public:
    SX2AntiGravityRegion(const hkAabbPhantomCinfo* info);                 // 0x000FA698
    ~SX2AntiGravityRegion();                                              // 0x000FA726
    void addOverlappingCollidable(hkCollidable* collidable, int a2) override;   // 0x000FA6B0
    void removeOverlappingCollidable(hkCollidable* collidable) override;        // 0x000FA6EB
};
PON_SIZE(SX2AntiGravityRegion, 0x90);
