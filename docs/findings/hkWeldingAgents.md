# Havok welding agents (hkcollide), 0x00186230-0x0018968C

Three object files (src/havok/hkcollide/agent/hk{Capsule,Sphere,Convex}WelderAgent.cpp,
header hkWeldingAgents.h), registered by 0x00187390 (capsule 7 / welder 20),
0x001881E0 (sphere 4) and 0x00189620 (convex 1), both orders each.

## Observed

- Shape type 20 is hkConvexWelderShape (RTTI; its class description names
  +0x0C "compoundShapeToBeWelded"): a bv-tree shape over a triangle
  collection. The welding agents derive from the bv-tree agent (constructor
  0x00195570, vftable 0x002B0A5C, 0x40 bytes) and pass every query to it with
  the welded shape's body {welder+0x0C, key, motion, &welderBody}.
- The bv-tree agent is Havok part 3's class (src/havok/hkcollide/agent/hkBvTreeAgent.h):
  its destructor 0x00186620 (defined here as hkBvTreeAgent::~hkBvTreeAgent)
  and deleting destructor 0x00186690 lie in the capsule file; the welding
  agents' destructor 0x001866C0 (also hkSymmetricAgent<hkBvTreeAgent>'s) is a
  `jmp` to it and is a free function here (a C++ destructor would add the
  vftable store the original leaves out); their deleting destructor 0x001880F0
  is shared by all six vftables (and 0x002B0E5C). The out-of-line copy of the
  bv-tree agent's inline constructor (0x00195570) is called through its own
  declaration (the inline one would be expanded).
- The welder-as-B pairs share their static functions across the three
  objects: linearCast 0x00186330 (capsule file), getClosestPoints 0x00187440
  (sphere file), getPenetrations 0x00188250 (convex file); also the virtual
  slots 1 (0x00187400), 2 (0x001862F0), 3 (0x00188290) and 7 (0x001883D0).
  The bodies-swapped versions are per file, byte-identical except their
  exception tables (not folded): written once as always-inline helpers.
- processCollision, per child agent of the tree:
  - capsule: children made by the capsule-triangle agent (create 0x00189700)
    get a manifold of up to three points computed here (0x00189820 with
    welding on). Points facing against the world triangle normal are pressed
    to -tolerance with the normalized normal. Then each unhandled point picks
    the deepest one (smallest |distance|), which covers the points behind its
    plane (0x00186250, /GL registers EDI/ECX/ESI/EDX: kept when distance <
    -0.1, or normal dot >= params+0x10, or plane distance > params+0x04).
    Points within the tolerance keep/get a contact id from the manager (ids
    at the child agent +0x0C); the others give theirs back.
  - sphere: sphere-triangle children (create 0x0018F4A0) give one point and a
    status (0x0018F5A0); selection by depth (a 4x unrolled minimum search),
    status-2 points behind the deepest point's plane (params+0x0C) are
    swapped to the end with status 0.
  - convex: GSK children (decided by the hook 0x002E477C, default 0x001883A0:
    create == 0x00191E50) answer through their slot 8; entries live in an
    hkInplaceArray of 4 (0x80 bytes each, padding not copied); each child has
    its own 0x100-byte shape buffer (an hkLocalArray sized to the child
    count). Coverage by depth and by the points already in the GSK
    manifolds (agent +0x18 count, points from +0x40); then
    hkGskManifold_addPoint (0x0019CFF0) and processPoints (0x0019D230, minimum
    distance = distance - 0.01 computed on the x87 and rounded once).
- The weld thresholds come from a structure the collision input's +0x0C
  points at: +0x04, +0x0C (plane distances), +0x10 (cosine).
- The local arrays (hkLocalArray) take their first storage from hkMemory's
  stack (inline fast path; slots 9/10 when it does not fit or when the block
  starts a stack chunk).

## Not reconstructed

0x001865F0, 0x00188650, 0x00188A30: hkArray destructors reached only from
exception-unwind funclets (0x00216E63, 0x00216FE3, 0x00217026); the port has
no exceptions.

## Status (2026-11-01, end of session)

All 60 functions of the three files are VALIDATED except
0x00188E30 (hkConvexWelderAgent processCollision): FAILED with 100%
coverage. In some seeds the triangle body passed to
hkGskManifold_addPoint (0x0019CFF0, deref of argument 1) has shape
0x4B000000 (body B's) instead of the triangle 0x4B400000: an entry's
triangle field differs after phase 2's swaps or after the in-place array
grows (the test stubs reserveMore with out= and executes 0x00188C10).
The code compiles and is in the port build; treat it as unverified until
this is resolved.
