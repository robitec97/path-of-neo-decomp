# hkContactConstraint (0x001B60D0-0x001B656F)

src/havok/hkdynamics/constraint/contact/hkContactConstraint.cpp. 11 functions,
all VALIDATED (100% coverage). Agent hk-motions, 2026-11-02. Names hypotheses.

## Observed

- The quality-1 contact manager (constructor 0x001B3100, part 2) embeds this
  constraint at its +0x10 and calls its constructor 0x001B6470; its
  destructor is 0x001B2FC0 (frees the arrays at +0x90 / +0x34 / +0x20 with
  memory class 0x12, then ~hkConstraint 0x001AD3B0; part 2).
- Vftable 0x002B33C4: 0 deleting destructor 0x001B6540 (memory class 0x27), 1/2
  hkSerializable, 3/5/6 0x001B60E0 (`return 0`), 4 0x001B60D0 (`ret 4`), 7
  0x00198BF0 (true), 8 0x001B60F0 (type 11), 9 0x001B6260 (buildJacobian:
  0x0020F740(points, n, properties, &runtime +0x50, in, out)), 10 0x001B6200
  (constraint info). Listener vftable 0x002B33B4 at +8 (base 0x002B1FCC stored
  first by the constructor): 0x001B6530 (this - 8, jmp 0x001B6540), 0x001B60D0 x3.
- Layout: +0x14 the owning island (hkSimulationIsland slots 2 / 3 add / remove
  constraint info), +0x20 hkArray<u8> id -> index map (in place, 8), +0x34
  points (0x20 bytes, data owned), +0x50 runtime data (flags |= 6 on add, 5 on
  remove; +0x70 initial tangent (1,2,3)/|(1,2,3)|), +0x90 properties (0x1C
  bytes, in place x4; +0x18 u16 "coupled with the previous point").
- Constraint info {Jacobian bytes, schema bytes?, rows...}: slot 10 gives
  {n*0x30 + 0x80, (n+2)*0x30, n*4 + 0x2C, n+2} (+0x20, +4, +1 for n >= 2);
  addContactPoint adds {n*0x30 + 0xB0, 0x30, 4, 1} (+0x20, +4, +1 when n == 1);
  removeContactPoint removes {0, 0x30, 4, 1} (+0x20, +4, +1 when n == 2).
- 0x001B60D0 / 0x001B60E0 are folded and used all over the library (and CRI).

## Harness notes

- The island owner gets the real island vftable 0x002B2FDC; the info struct
  passed by address is compared with deref (slots 0x001AFE40 / 0x001AFE90).
- config/callee_types.d: 0x001B6100 takes a u16, 0x001B6290 a u8 (its caller
  pushes the whole register).
