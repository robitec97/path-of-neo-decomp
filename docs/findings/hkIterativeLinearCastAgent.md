# hkIterativeLinearCastAgent.cpp (0x0019E350-0x0019EAEF)

The agents' generic linear cast (both VALIDATED): getClosestPoints at the
start (tolerance + input+0x24), then, if A moves into B, iterations that move
A's motion state copy (0x00193760, a 0x60-byte copy constructor of part 1's
range; config/symbols.d) to the estimated time of impact until the distance is
below tolerances+0x18 or tolerances+0x1C iterations are done. The hit's
position w lane is the fraction of the path.

- 0x0019E730 (thiscall, ret 0x14) is slot 3 of the agent vftables without a
  cast of their own and calls the agent's slot 2; 0x0019E350 (cdecl) looks up
  the dispatcher's getClosestPoints function (+0x218C) for the shapes' types
  once and reuses it. Otherwise the same code (one inline template).
- The local collectors use the library's vftable 0x002B0F54 (the same one
  hkBvAgent.cpp calls hkFlagCdPointCollector); config/symbols.d maps my class
  name to it. The class is not declared aligned (clang's MS ABI would pad the
  vptr to 16 bytes); the locals are `alignas(16)`.
- The original's exception frame (for the collector / motion locals) is
  plumbing (-fno-exceptions).
- Tests run the library's sphere-sphere getClosestPoints for real (0x001910F0 /
  slot 2 0x00190F80, with the library collector 0x001A3E90), so every step's
  geometry is real; the shapes' getType is the triangle shape's 0x0019A0A0,
  stubbed (a fake slot address made the harness compare the caller's register
  pushes as arguments).
- Mutation note: halving the early-out distance survives (the spheres converge
  in one step); removing the loop's break fails.
