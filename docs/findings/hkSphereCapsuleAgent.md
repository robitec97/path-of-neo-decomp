# hkSphereCapsuleAgent.cpp (Havok, 0x00190150-0x00190F1C)

- Observed: the sphere-capsule agent (timer "TtSphereCapsule", vftable 0x002B0C58, 0x10 bytes) and its symmetric version (0x002B0C78); registered for (7, 4) and (4, 7); capsule segment at shape+0x10 / +0x20. The creation functions 0x00190150 / 0x00190180 and slot 1 0x00190BB0 were missed by Ghidra (config/function_overrides.d).
- Observed: slot 1 is an inline forwarder to the static 0x00190A60, so the symmetric versions call the static function directly.
- Observed: when the sphere's centre lies on the segment the normal is a perpendicular of the segment (the smallest component zeroed, the other two swapped with one negated: hkAgentLibB.h hkCalcPerpendicularB) and the normal is normalized with rsqrtss + one Newton step. In getClosestPoints that perpendicular's w lane is uninitialised stack (not compared).
- Float: the in-range test is `!(distSq >= maxDist^2)` (NaN counts as in range); the distance is the x87 square root, unrounded.
