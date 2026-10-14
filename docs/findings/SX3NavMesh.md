# AI nav meshes: SX3NavLoad.cpp (`0x0009F523`–`0x0009FCEB`) and SX3NavMesh.cpp (`0x0009FCEC`–`0x000A507D`)

Source: `src/Matrix/Shared/AI/SX3NavLoad.cpp`, `SX3NavMesh.cpp`, `SX3NavMesh.h`.
5 + 91 functions, all VALIDATED. Kinds as in `docs/FINDINGS.md`.

## Bounds

- **observed** One FLT_EPSILON / FLT_MAX / pi triple lies between SX2AI.cpp's
  `.rdata` and SX3FastInstance's: the one at `0x002879AC`. The TU it opens holds
  the SX3AIEntity, SX3AIBrain, SX3AICombatantBase, SX3AIFactionController and
  SX3AIOverlord vftables, the SX3AIOverlord.cpp path (`0x00287F40`, used by
  `0x0009D393` "AI_Squad"), the squad strings and the SX3AISquad vftable
  (`0x00288028`). No string, triple or vftable marks another boundary before
  `0x0009F523`.
- **inferred** So SX3AIOverlord.cpp is `0x00097864`–`0x0009F522` (one file).
  It starts in the SX2AI range and is not reconstructed here. `0x0009F3EA`–`0x0009F519`
  (the difficulty table at `.data` `0x002D09B8`, whose `+0x3A8` the overlord
  update reads, and a `g_navMeshes.Reset` wrapper) are left to it. That is a
  hypothesis from the `.data` order and how these functions are used.
- **observed** SX3NavLoad.cpp's `.rdata` starts with "Nav Trigger Link: ..."
  (`0x00288038`). Its loader strings end at `0x00288350`. The NavLoad/NavMesh
  boundary at `0x0009FCEC` is a **hypothesis**: it is the first function without
  a loader string. The `.rdata` order can't place it, because strings follow
  function order across the boundary.
- **observed** The dynamic initializers (`0x00218FBC`–`0x0021901B`, outside the
  game range) run in TU order:
  1. overlord `0x002FBEA8` (constructor `0x0009D53A`)
  2. `0x002FD3C8`
  3. a global SX3NavMesh `0x00303B08` (constructor `0x000A0536`)
  4. the manager `0x00300830` (`0x0009FEE0`)
  5. `0x00303BA8` (`0x000A50C3`, SX3Scheduler.cpp)
  6. the scheduler `0x00303C50`
- **observed** SX3Scheduler.cpp starts at `0x000A507E`: its `.rdata` starts with
  the path at `0x00288914`, after NavMesh's last string at `0x002888F8`.

## Data structures (SX3NavMesh.h)

- **observed** The mesh is `SX3NavMesh` ("AI_NavMesh", 0x98 bytes). It has:
  - polygons of 0x24 bytes ("NavMeshPoly"):
    - centre
    - attribute byte
    - flags: 0x04 height check, 0x20 nav link, 0x40 portal, 0x400 obtuse,
      0x800 facing down, 0xE000 blockable variations
    - three vertex indices
    - four neighbour bytes; the 4th is the nav link target
    - radius² / 64 + 1
  - 16 path tables
  - up to 16 variation masks
  - blocked bits `+0x84`, zone, slot and source.
- **observed** A path table ("AI_PathTable", 0x10 bytes) is a size × size grid
  of 4-bit cells holding the edge to take from polygon x towards y (6 none,
  7 unknown). Two cells share a byte, the odd index in the low nibble.
  `AIHeader.cpp`'s `AIGrid::Get` (`0x0008341B`) reads it.
- **observed** Tables are built per variation by the A* "AI_MeshPathFormer"
  (0x51E14 bytes). It holds edge[256][256], cached centre distances, 256 nodes
  of 0x18 bytes, open/closed marks and three rings of polygons grown out from
  polygon 1. The step cost is distance × factor[attribute] (19 factors set by
  the manager constructor, `0x003007D8`) × the nav link trigger's cost
  percentage. The heuristic is distance × 0.96.
- **observed** The manager `g_navMeshes` (`0x00300830`) holds:
  - 48 mesh pointers
  - `route[48][48]`: first the mesh to go through, later the portal polygon to head for
  - `next[48][48]`: the next mesh
  - 128 portals of {mesh, poly, linked mesh, linked poly}
  - 192 nav link triggers
  - counts, `foundPoly` (`0x00303AFC`) and the lowest vertex
- **observed** An AI brain holds a 0x30-byte `NavRoute` at `+0x248` (with
  `+0x244` = its mesh). It has the steering target, the path table in use,
  current/goal mesh and polygon, next mesh, the last goal (an unaligned Vec3 at
  `+0x1F`), the steering state `+0x2B` and the portal being crossed `+0x2C`.
  `SX3NavMesh::Steer` (`0x000A3C10`) returns states 0–9.
- **observed** Triggers link in pairs (`+0x68` link, `+0x6C` back link); a
  chain's last trigger is the nav link destination. `+0x54` is a radius,
  `+0x74` a cost percentage.

## Original bugs and quirks (reproduced)

- `NavLoad_LoadMesh`: a NULL object array returns false without freeing the
  new mesh. The polygon count runs on over every zone holding the object.
- `FindPoly` never uses polygon 1 as a hint (`hint > 1`).
- `FurthestVisible` reads `v[side + 1]` without wrapping, which is `m_16` for
  side 2. `Steer` does the same with `v[e]` for e = 3.
- `AutoPull`'s second pass tests the mark of the last vertex touched instead
  of each vertex's own.
- `FindPath`: when the goal neighbours the start, the walk back over the
  parents runs past the start and never ends. `Solve` never asks for a
  neighbour, so it is unreachable in the game. The tests avoid it.
- `CreatePaths` writes through `tables[-1]` (the vertex pointer) when 16 tables
  exist.
- `SetGoal` calls the tutorial-level test and ignores the result. So does
  `Steer`, when the goal mesh or polygon changed.
- `SetPosition` falls back to the global manager's mesh 0, not its own.
- The manager constructor and `Reset` clear only the first link slot
  (`memset(links, 0, 4)`). `Reset` sets the route table to 0, the constructor
  to -1.
- `WarnPoly` describes the polygon into a 0x80-byte buffer.

## Harness notes

- `GetNormal` returns its result through the hidden pointer and callers read it
  through EAX, so it is executed where callers use the result.
  `NavTrigger_LastLinked` keeps EDX across `NavTrigger_Other` (/GL), so
  `NavTrigger_Other` is executed.
- The harness reads 256 bytes to compare a string argument. A literal within
  256 bytes of the end of the mapped object can't be read, and the call then
  fails. `Steer` ends with a no-op reference to a 256-byte literal so that its
  last real string is not at the end. Harness request: read a string only up
  to the end of the mapping.
- `Walk` has `dead=0x000A2051-0x000A2058`: its loop always ends with the count
  at 0. `Steer` needs 8192 seeds (about 2 minutes) to reach every block.
- Mutation checks fail as expected:
  - constants (90 vs 91, 10 vs 11, 200 vs 201, 1e6, 2.7, 2.78)
  - comparison forms (`!(a >= b)` vs `a < b` with NaN)
  - neighbour exclusions, branch swaps
- One survivor is an equivalent mutant: `bit <= combinations` in the
  variation loop.
