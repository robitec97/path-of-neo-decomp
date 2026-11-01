# hkJacobianBuilder (0x0020EE40-0x00210386)

Planned file: src/havok/hkconstraintsolver/hkJacobianBuilder.cpp (not created yet).

## Status
No function reconstructed yet: the session was stopped by the coordinator after the analysis below.
Remaining: 0x0020EE40, 0x0020EE80, 0x0020EFD0, 0x0020F160, 0x0020F2C0, 0x0020F540, **and
0x0020F740** (needed; see below).

## 0x0020F740 is NOT dead (observed)
- No absolute dword anywhere in the image (any section, any alignment) points to 0x0020F740, and no jump table
  holds it. But a rel32 `call 0x20f740` sits at **0x001B627D**, in code Ghidra did not mark as a function
  (who.py / refs.txt cannot see it; found by scanning every E8/E9/0F8x in the code sections):
  `0x001B6260: thiscall, ret 8` calls `0x0020F740(this->m_34, this->m_38, this->m_90, &this->m_50, arg0, arg1)`
  (cdecl, 6 words, `add esp, 0x18`).
- 0x001B6260 is slot 9 (+0x24) of vftable **0x002B33C4** (slots 0x001B6540, 0x001829E0, 0x00182A10,
  0x001B60E0, 0x001B60D0, 0x001B60E0, 0x001B60E0, 0x00198BF0, 0x001B60F0, 0x001B6260, 0x001B6200; second
  vftable 0x002B33B4 at +8, base 0x002B1FCC). The constructor 0x001B6470 (called from 0x001B3100, which
  is called from hkContactMgrFactory1::createContactMgr 0x001B31B0) stores it. So the quality-1 contact
  manager's constraint calls 0x0020F740 from its buildJacobian slot: this is most likely **the contact
  constraint's Jacobian builder**, used every step by colliding bodies. The port needs it.
- Inferred layout of that object: +0x34/+0x38 an hkArray's data/size (contact points, 0x20 bytes each:
  hypothesis), +0x50..+0x7C runtime data (zeros, then 0.267, 0.534, 0.802, 0.802), +0x90 an hkArray
  with 4 in-place elements of 0x1C bytes at +0x9C. Ghidra also missed 0x001B60F0 and 0x001B6200 (slots 8
  and 10). These all lie in Havok part 2's range; part 2's owner should add them.
- 0x0020F740 is 3,175 bytes of SSE + x87 code (constant 0.9 = 0x3F666666 inline); not yet disassembled in
  detail.

## The builders (observed from the disassembly)
Common arguments: `in` = {bodyA, bodyB, ?, f32 factor at +0x0C}, `out` = {jacobian write pointer +0,
schema write pointer +4}. A body (the solver's per-body data; name hypothesis) has a byte flag at +0x0C
(non-zero: the matrix multiply is skipped and the raw vector is stored), a vector at +0x30 (per-axis
inverse inertia; w lane +0x3C the inverse mass), the centre of mass at +0x40, and a 3x3 matrix in
columns at +0x50/+0x60/+0x70 (applied as `(c0*x + c1*y) + c2*z`).
- **0x0020EE40** (cdecl 4): schema header at out->m_4: {0x00011801, out->m_0, arg2, in[0], in[1], arg3};
  out->m_4 += 0x18. Callers pass arg2 = the constraint's runtime data, arg3 = 8.
- **0x0020EE80** (cdecl 3: dirs, in, out): one angular row (0x20 bytes): A part = M_A * dir (+0x20 of
  arg0), B part = M_B * (-dir) (or -dir / dir if the flag is set), w of A part = 1 / (sum + 2^-23) with
  sum = horizontal sum of `A*A*invInA + B*B*invInB` (lane order `z + (y + x)`, SSE, then x87 for the
  divide: `fld eps-sum; fdivr 1.0`), w of B part = -(x87 dot of arg0's 3+3 floats) * in->m_0C;
  schema word 0x0004040C.
- **0x0020EFD0** (cdecl 3): the same per row for n rows (count at arg0->m_0C), schema 0x00040809 + one
  float (arg0->m_08 * in->m_08) per row.
- **0x0020F160** (cdecl 3): one row, schema 0x0004100A plus three floats (-in->m_0C times arg0
  +0x10/+0x14, and 0.5), w = 0.5 / (...).
- **0x0020F2C0** (cdecl 6: transformA, transformB, pivotA, pivotB, in, out): ball-socket: world pivots
  `(c0*x + c1*y) + (c2*z + t)`, three linear rows from the identity rows at **0x002E47C0** (.data,
  48 bytes), angular parts `M * cross(rA, row)` and `M * cross(row, rB)`, 0x30-byte rows; w lanes:
  +0x2C = (f32)((invMassB + invMassA) + 2^-23 + sum) (x87, unrounded until the store), +0x1C =
  (f32)(1.0 / that unrounded value), +0x0C = dot(pivotB - pivotA, row) * in->m_0C; schema 0x0003040D
  per row. Caller 0x001AF9A0 (SX2BlendAnimationJoint slot 9).
- **0x0020F540** (cdecl 4: pointA, pointB, in, out): the same three rows from world points given
  directly.
- Constants: 0x002BA21C = 2^-23, 0x0027ECD0 = 1.0, 0x0027EADC = 0.5, 0x0029F950 = sign mask.
- Callers: 0x001AD9D0, 0x001ADBB0, 0x001AE3F0 (constraint buildJacobian slots), 0x001AF9A0.

## Notes for the reconstruction
- Mixed SSE / x87: the denominators are summed on the x87 stack (53-bit) and rounded only at the
  stores; write them with `x87`. SSE sums use one rounding per lane in the original's order.
- Scan script for references: scratchpad block204500/hkJacobianBuilder/scanaddr.py (absolute dwords at
  every offset + rel32 call/jmp/jcc).
