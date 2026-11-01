# hkCollisionDispatcher.cpp / hkShapeTypes.cpp (0x001975B0-0x00197DA7, 0x001997C0-0x0019991F)

Havok's collision dispatcher (src/havok/hkcollide/dispatch/, header
src/havok/hkcollide/hkCollisionDispatcher.h) and the shape-type helpers.

## Observed
- Layout (0x4DA8 bytes, memory class 0x22): +0x08 default creation function,
  +0x0C 8x8 reference counted objects (rows/columns by "quality"), +0x10C
  32 type bit masks (1 << i initially), four 32x32 function tables
  (+0x18C create, +0x118C getPenetrations, +0x218C getClosestPoints, +0x318C
  linear cast), +0x418C 32x32 three-byte entries (registered type pair and
  the number of alternate-type steps, 100 = none), +0x4D8C "tables built",
  +0x4D8D the checks switch, +0x4D90 alternate type rules (8 bytes),
  +0x4D9C registrations (0x1C bytes: types, checks byte, functions).
- Unregistered pairs get the empty function 0x001D66A0 for the three queries.
- With the checks on, replacing an entry made by fewer alternate-type steps
  formats "Agent handling types <%s-%s> would override more specialized agent
  <%s-%s> ..." into a 1000-byte buffer that nothing reads (a stripped warning).
- registerAlternateShapeType re-runs every registration (each with the checks
  switch it was made with) when tables exist; registerCollisionAgent replaces
  a registration for the same pair.
- Shape type numbers come from 0x00199850's strings; 20 has no name there
  (hkConvexWelderShape's getType returns 20).
- Not reconstructed: 0x00197BC0 (the registrations array's destructor, only
  called by the unwind funclet 0x0021753F).

## Inferred
- 0x001997C0 registers the alternate types every world uses (the game calls
  it first); its name is descriptive.
