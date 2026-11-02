# hkConvexSweepShape and its agent (0x001BE810-0x001BF4FF)

Status (2026-11-02, agent hk-inertia): **done**, 27/27 VALIDATED.

| File | Functions |
|---|---|
| src/havok/hkcollide/shape/hkConvexSweepShape.cpp (+ .h) | 0x001BE810, 0x001BE870, 0x001BE8A0, 0x001BE8E0 (M), 0x001BE8F0, 0x001BE960, 0x001BE9C0 (M), 0x001BE9D0, 0x001BEA50 (M), 0x001BEA70, 0x001BEAB0 (M), 0x001BEAC0 (M), 0x001BEAD0, 0x001BEBA0 (generated deleting destructor), 0x001BEBD0, 0x001BEBF0, 0x001BEC70, 0x001BECA0, 0x001BED00 (M), 0x001BED10 (M), 0x001BED20, 0x001BED80 (M) |
| src/havok/hkcollide/agent/hkConvexSweepAgent.cpp | 0x001BED90, 0x001BEE10 (M), 0x001BEE50, 0x001BEEC0, 0x001BF1C0 |

(M) = Ghidra missed it: config/function_overrides.d/hkConvexSweepShape.tsv,
hkConvexSweepAgent.tsv. 0x001BEE10 was not in the earlier list: it is the
"is it a GSK agent" hook the registration stores at 0x002E477C. Config:
symbols.d (`??_7hkConvexSweepShape@@6B@` = 0x002B35B8),
generated_functions.d (0x001BEBA0), names.manual.d for both files.
0x001BF500-0x001BF6F3 is hkSingletons_001BF500.cpp (not part of this range).

## Observed

- Shape (0x40 bytes, type 23, memory class 0x22): +0x10 sweep vector, +0x20
  maxLinearVelocity^2, +0x24 maxLinearVelocity, +0x28 linearVelocityClipDiff,
  +0x2C (max - clip)^2, +0x30 child (referenced; its radius becomes the
  shape's), +0x34 the rigid body. Info (0x14 bytes): convex info, +8 child,
  +0x0C maxLinearVelocity (20), +0x10 clip diff (5). The squares are x87.
- vftable 0x002B35B8 (17 slots): 0 0x001BEBA0, 1/2 hkSerializable's, 3
  0x001BED80, 4 0x001B60D0, 5 0x001BE9C0 (23), 6 0x001BE9D0, 7 0x00199F80, 8
  0x001BEA50, 9 0x00199FE0, 10/11/14 jumps to the child's slots, 12
  0x001BE8F0, 13 0x001BE960, 15 0x000FA179 (`return -1`), 16 0x001BEA70 (the
  child's slot 9 with a child body; this extra slot's name is a hypothesis).
- Slot 12 adds the sweep to the child's supporting vertex when sweep .
  direction > 0; slot 13 adds it to every converted vertex (w lanes kept
  through x87 loads); slot 6 grows the child's AABB by the body's linear
  velocity times hkWorld::m_stepDeltaTime (+0x150) with maxps / minps.
- 0x001BEAD0 (cdecl shape, body; recursive) walks collections (2, 10: every
  child through a 0x100-byte buffer), bv tree / MOPP / transform (+0x0C), bv
  (+0x10), the welder (+0x0C's +0x0C) and sets +0x34 of sweep shapes;
  0x001BEBD0 starts it from the body's own shape (the game's hkGrenadeBody).
- Reflection table 0x002B3630: create 0x001BECA0 (no NULL test of the
  allocation), info constructor in place 0x001BED20, 0x001D66A0 (folded
  empty), get / set info wrappers 0x001BED00 / 0x001BED10.
- Agent (0x100 bytes): an hkGskAgent (constructor 0x00191DA0) with vftable
  0x002B3694 and +0xF0 = the bodies swept in the last query (bit 0 A, bit 1
  B). Slots 4 (0x001BF1C0, timer "TtConvexSweep") and 8 (0x001BEEC0) first
  update the sweep of each type-23 shape: the root body's entity (+0x20
  owner, +0x3C motion, +0x40 linear velocity) faster than the shape's max
  (x87 compare of the float squares, strictly greater) gives sweep =
  splat(input +0x10) * R^T v, else 0. When the swept set differs from +0xF0
  the input's separating-plane flag (byte at input +0x0C) is cleared for the
  query; then (or when a body is swept) the GSK cache is set up again
  (0x001A16B0, triangles 0x001A17A0) and the separating plane dropped (+0x2C
  = -1). Then the GSK agent's own slot 4 / 8 (0x00192600 / 0x001920D0), +0xF0
  updated, the flag restored.
- 0x001BEE50 registers (23,1), (1,23), (23,23) with the GSK statics
  (0x00191FC0, 0x00192370, 0x0019E350) and stores 0x001BEE10 at 0x002E477C;
  0x001BEE10 answers true for pairs created by 0x001BED90, else the default
  0x001883A0.

## Harness notes

- Slot 8's first argument is the hidden hkBool result: its test gives the
  arguments explicitly so the body fixtures stay at 0x40000100 / 0x40100100,
  and runs 0x001920D0 `shallow=` (the GSK slot writes the result byte the
  function copies; out= would write 4 bytes into the frame).
- Fake vftable slots outside the image cannot cap a call's compared stack
  words: 0x001BEAD0's fixture points the slots at real functions (0x001BE9C0,
  0x001B60E0, 0x0019C170, 0x0019C190) and stubs them.

## Open: the game's info is 4 bytes short (SX2Physics.cpp, not this file's)

SX2Physics.cpp declares `hkGrenadeShapeCinfo` with 0x10 bytes (+8 shape,
+0x0C 5.5), but the info is 0x14 bytes: its constructor 0x001BEC70 writes
+0x10 (linearVelocityClipDiff 5.0) and the shape constructor 0x001BEBF0
reads it. The original AddGrenadeBody (0x001075F7) keeps the info at
[esp+0xBC..0xCF] with nothing else there. The validated test stubs both
constructors, so it did not show. The rebuilt game (xemu, port), which runs
the real constructor, writes 4 bytes past the local `sc` and the shape may read a
stale clip diff. Fix for the owner of SX2Physics.cpp: add `f32 m_10;` (0x10)
and `PON_SIZE(hkGrenadeShapeCinfo, 0x14)`, then re-validate 0x001075F7.
