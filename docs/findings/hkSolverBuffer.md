# hkSolverBuffer (0x00206920-0x00206955)

src/havok/hkconstraintsolver/hkSolverBuffer.cpp.

## Observed
- Singleton list node 0x002EA400 (instance 0x003969EC); creation function 0x00206920 (missed by
  Ghidra): allocateChunk(0x4020, 0x13), size 0x4020, count 1, vftable 0x002B9FE0 (one slot,
  the library's folded deleting destructor 0x001835A0), +8 = this + 0x20, +0xC = 0x4000, +0x10 = 0.
- The solver step 0x001B5D30 (timer "MiNumJacobians", then the solver 0x0020D040) sets +0x10,
  lays out its data in [+8, +8 + +0xC) and takes hkMemory stack memory beyond it.

## Status
0x00206920: VALIDATED. Name hypothesis. This creation function was the Mac build's trap in
hkBaseSystem::initSingletons.
