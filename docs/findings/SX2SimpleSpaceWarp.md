# SX2SimpleSpaceWarp.cpp (`0x0010F0FB`–`0x0010FDBC`; space warp phantoms)

Source: `src/Matrix/Shared/havok/SX2SimpleSpaceWarp.cpp`. 19 functions, all VALIDATED (three
deleting destructors through `config/generated_functions.d/SX2SimpleSpaceWarp.tsv`). Class names
from RTTI (SX2SimpleSpaceWarp : hkSimpleShapePhantom, SX2SpaceWarpPairCollector :
hkCdBodyPairCollector); method names descriptive.

## Bounds

- **observed** `.rdata`: Havok's constant triple `0x0029FDDC`, the vftables `0x0029FDEC`
  (hkCdBodyPairCollector), `0x0029FDF8` (SX2SpaceWarpPairCollector), `0x0029FE4C`
  (SX2SimpleSpaceWarp) and "Tell Ross that this code has been called, he doesn't think it should
  be" (`0x0029FE00`); "SHINYMATRIX2" (`0x0029FE88`) begins the next file's data.
- **inferred** The Vec4 helpers `0x0010F0FB`–`0x0010F131` and the collector destructor `0x0010F199`
  start this file's code (only it uses them); the HSV colour code from `0x0010FDBD` is the next file.

## Findings

- SoGlo's `SpaceWarps.cpp` drives the phantoms through the collision world (SX2Physics): a box
  (half extents scaled by the matrix's row lengths, at least 0.0001 in Havok space, centred half a
  box along −z) or a sphere (radius scaled by the z row, centred half a radius along +z) on the
  warp's matrix; `UpdateWarpPhantom` moves it and, per dynamic body inside (the overlapping
  collidables when the warp asks for it, else a pair collector of up to 64 bodies), applies
  `SpaceWarp::GetForce` at the body (not to ragdoll bones, types 3 / 4) if the warp's body factor
  (`0x000C10C1`) is not 0. Water warps (flag 0x2000) set the bodies' water plane instead and start
  / stop their buoyancy as they enter / leave.
- The collector reports the first body of a pair with a "Tell Ross" message (the developers did
  not expect it to happen) and otherwise takes the second.
- The original's pair collector on the stack has no destructor call; the reconstruction builds it
  in place to keep the out-of-line destructor (`0x0010F199`, called by the deleting destructor)
  out of `UpdateWarpPhantom`.
