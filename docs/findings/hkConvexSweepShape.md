# hkConvexSweepShape and its agent (0x001BE810-0x001BF4FF)

Status: **structure identified, not yet reconstructed** (stopped at the
coordinator's wrap-up order). No source file exists yet.

Done: none. Remaining:
- shape: 0x001BE810, 0x001BE8E0 (M), 0x001BE8F0, 0x001BE960, 0x001BE9C0 (M),
  0x001BE9D0, 0x001BEA50 (M), 0x001BEA70, 0x001BEAB0 (M), 0x001BEAC0 (M),
  0x001BEAD0, 0x001BEBA0, 0x001BEBD0, 0x001BEBF0, 0x001BEC70, 0x001BECA0,
  0x001BED00 (M), 0x001BED10 (M), 0x001BED20, 0x001BED80 (M);
  0x001BE870 / 0x001BE8A0 (getCinfo / setFromCinfo wrappers: no data or code
  reference found yet; skip unless something the port runs reaches them).
- agent: 0x001BED90, 0x001BEE50, 0x001BEEC0, and **0x001BF1C0** (825 bytes,
  slot 4 of the agent vftable; platform_surface.json files it under lib.cri
  because LIB_RANGES ends early - it is Havok, not part of
  hkSingletons_001BF500.cpp, which covers 0x001BF500-0x001BF6F3).
  0x001BEEC0 ends at about 0x001BF1B1.

## Evidence
- Reflection: class name "hkConvexSweepShape" (0x002B3674); members
  "childShape" (class 0x0037B2E8), "maxLinearVelocity",
  "linearVelocityClipDiff"; reflection function table 0x002B3630:
  [0x001BECA0, 0x001BED20, 0x001D66A0, 0x001BED00, 0x001BED10].
- Shape vftable 0x002B35B8: [0x001BEBA0 deleting dtor, 0x001829E0,
  0x00182A10, 0x001BED80, 0x001B60D0, 0x001BE9C0, 0x001BE9D0 getAabb (child
  slot +0x18), 0x00199F80, 0x001BEA50, 0x00199FE0, 0x001BEAB0, 0x001BEAC0,
  0x001BE8F0 (child +0x30), 0x001BE960 (child +0x34), 0x001BE8E0, 0x000FA179,
  0x001BEA70 (child +0x24)].
- Agent vftable 0x002B3694 ("TtConvexSweep" 0x002B36B8): [0x00198CF0,
  0x00191EB0, 0x00192990, 0x0019E730, 0x001BF1C0, 0x00191D70, 0x0019CD00,
  0x001896F0, 0x001BEEC0]. 0x001BED90 creates it (hkGskAgent ctor),
  0x001BEE50 registers it (registerCollisionAgent 0x00197970; data
  0x002E477C). 0x001BF1C0 calls setMulInverseMul, 0x001A17A0, 0x001A16B0 and
  hkGskAgent::processCollision.
- The game calls these under other names (bind by address):
  SX2Physics.cpp `hkGrenadeShapeCinfo::hkGrenadeShapeCinfo()` = 0x001BEC70
  (cinfo: +8 child shape, +0x0C 5.5), `hkGrenadeShape::hkGrenadeShape(const
  hkGrenadeShapeCinfo*)` = 0x001BEBF0 (size 0x40, allocator class 0x22),
  `hkGrenadeBody_001BEBD0(hkRigidBody*)` cdecl,
  `hkAgentRegisterUtil_001BEE50(void* dispatcher)`.
