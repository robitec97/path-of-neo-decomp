# hkSolveStep (0x001B5D30-0x001B60CC)

src/havok/hkdynamics/world/hkSolveStep.cpp: the solver step of a simulation
island with constraints. Agent hk-motions, 2026-11-02. Names hypotheses.

## Observed (asm read)

cdecl, 9 arguments, as the island's integrate 0x001B08E0 passes them: step
info (input + 0x10), solver info (input + 0x20; +0x20 the slot 4 scale), the
Jacobian builder input (input + 0x50: {accumulator A, accumulator B, ...}),
gravity, island, entities, count, constraints, count.

1. hkSolverBuffer (0x003969EC): +0x10 = 1 (in use); start = +8, end = start +
   +0xC. Impulse bytes = island.m_18 * 4 + 8.
2. Layout from base: accumulators up to base + island.m_14 + 0x90 (fixed
   world 0x80, one 0x80 block per motion, the type-3 end marker), Jacobians
   (island.m_0C bytes), impulses, schemas (island.m_10 + 4 bytes).
3. When that does not fit, one block from hkMemory's stack ((n + 15) & ~15;
   the current chunk when m_stackFree allows, else slot 9 allocateStack):
   - the Jacobian start already past the buffer: everything (size from the
     buffer start), the layout redone from the block;
   - the Jacobians fit: impulses and schemas only;
   - otherwise: (Jacobian end - buffer end) + 2 * island.m_08 bytes of
     Jacobians, then impulses and schemas; the Jacobian cursor switches to the
     block when it reaches buffer end - island.m_08 (then the limit is -1).
4. Fixed accumulator: type 2, +0x10..+0x7F zero. Each motion: +8 = its block's
   offset from base (written only when different), then slot 3 (step,
   gravity, block) returns the next block; the last gets type 3.
5. Each constraint (+0x0C / +0x10 its entities): input = {base + motionA+8,
   base + motionB+8}; slot 9 (input, &{Jacobian cursor, schema cursor}).
   Schema end: dword 0x400. Impulses: island.m_18 dwords zeroed.
6. Solver 0x0020D040(solver info, schemas, base, impulses). Timer value
   "MiNumJacobians" (0x002B33A4) with (f32)island.m_18 (8-byte entry: name,
   float) when the monitor stream has room.
7. Solved (1): each motion's slot 4 (step, solver info +0x20, block).
8. +0x10 = 0; the stack block is returned like hkLocalArray's (inline unless
   it is the chunk's data or the chunk is the initial buffer: slot 10).
VALIDATED: 0x001B5D30 (200 seeds, 100% coverage).
