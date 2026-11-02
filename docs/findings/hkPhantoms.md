# hkUnaryAction and the phantoms (Havok) — 0x001AB9D0-0x001AD35F

Files: `src/havok/hkdynamics/action/hkUnaryAction.cpp`,
`src/havok/hkdynamics/phantom/{hkPhantom.h,hkAabbPhantom.cpp,hkSimpleShapePhantom.cpp,hkCachingShapePhantom.cpp}`.
Config: `config/{function_overrides,generated_functions,symbols,names.manual}.d/<File>.tsv`
for each file, `custom_conventions.d` / `callee_types.d/hkAabbPhantom.tsv`.

## Objects (observed)

| Object | Code | .rdata |
|---|---|---|
| hkUnaryAction | 0x001AB9D0-0x001ABBBF | 0x002B1FCC-0x002B202F: hkEntityListener vftable 0x002B1FCC, the action's +8 vftable 0x002B1FDC, primary 0x002B1FEC, member "body", name |
| hkAabbPhantom (with hkPhantom's code) | 0x001ABBC0-0x001AC3CF | 0x002B2030-0x002B20CF: hkPhantom vftable 0x002B2030, hkAabbPhantom 0x002B2058, members, cinfo table 0x002B20A0, name |
| hkSimpleShapePhantom (with hkShapePhantom's code) | 0x001AC3D0-0x001ACC9F | 0x002B20D0-0x002B217F, interleaved: simple vftable 0x002B20D0, hkShapePhantom vftable 0x002B2110, simple cinfo table 0x002B2148, name |
| hkCachingShapePhantom | 0x001ACCA0-0x001AD35F | 0x002B2180-0x002B21E7: vftable, cinfo table 0x002B21B8, name |

The simple phantom's code is also interleaved: its methods (0x001AC3F0-0x001AC8FF),
then hkShapePhantom's (0x001AC900-0x001ACBEF), then its class functions
(0x001ACBF0-0x001ACC9F); one source file covers it.

## Status

71 functions, all VALIDATED (8 + 23 + 23 + 17). Skipped (reached only from
exception-unwind funclets): 0x001AB9D0 (out-of-line ~hkEntityListener; funclets
0x0021828A, 0x002182AE) and 0x001ABA00 (~hkAction; funclet 0x002180B0).

## Layouts (observed)

- hkPhantom (0x54 in the library): +0x3C overlap listeners
  (hkPhantomOverlapListener*), +0x48 phantom listeners (slot 0 called with the
  phantom by ~hkPhantom). HavokLib.h keeps the game's view (size 0x80, m_54
  padding holding the subclasses' first fields).
- hkAabbPhantom (0x90): AABB at 0x60, overlapping collidables at 0x80.
- hkShapePhantom (0xC0): cached shape type at 0x54 (slot 5 of the shape), a
  0x20-byte motion header at 0x60 (two vectors (0, 0, 0, 1e30); the collidable's
  m_motion points at it, so getTransform = motion + 0x20), transform at 0x80.
- hkSimpleShapePhantom (0xD0): hkCollidable* list at 0xC0.
- hkCachingShapePhantom (0xD0): list of {agent, collidable} at 0xC0; agents
  come from the dispatcher's creation table (+0x18C) with no contact manager.
- Construction infos: hkAabbPhantomCinfo (AABB at +0x20, ctor 0x001AC0D0 calls
  hkPhantomCinfo's 0x001B32A0); hkShapePhantomCinfo (transform at +0x20, ctor
  0x001B32C0, outside this block); 0x001AD310 is hkCachingShapePhantomCinfo's
  constructor (adds nothing). The game binds `hkShapePhantomCinfo::hkShapePhantomCinfo`
  to 0x001AD310 (its local is that type); the library calls 0x001B32C0 by name.
- Phantom types (slot 5): 0 AABB (folded 0x001B60E0), 1 simple (0x001AC3E0, the
  folded `return 1`), 2 caching (0x001ACCA0, the folded `return 2`; other
  vftables and direct callers in Havok share both).
- The "added" overlap event is {phantom, collidable, hkBool flag, s32 verdict};
  the verdict starts as flag != 0 and nonzero means "do not add". The "removed"
  event is {phantom, collidable, hkBool was-in-list}.
- hkPhantom::updateBroadPhase (0x001AC2A0) sizes its two local pair lists
  with the world's +0x238 (half the query size), calls broad phase slot 5
  (renamed `updateAabbs` in hkdynamics.h) and drops NULL overlap listeners
  (0x001AC160, /GL: list in EAX) after the dispatch.

## Reconstruction notes

- MSVC inlined some functions at one call site and called their out-of-line
  copy at another: hkWorldObject(shape, type) (copy 0x001ABE70, inlined by the
  AABB phantom's constructor: `hkInlined` tag overload in HavokLib.h),
  fireCollidableRemoved (copy 0x001ABC20; inlined on the shape phantoms'
  not-found path: `hkFireCollidableRemoved` in hkPhantom.h), ~hkShapePhantom
  (inline and empty, no vftable store; copy 0x001AC3D0 used only by
  hkShapePhantom's deleting destructor, which is written out as
  `hkShapePhantom_deletingDtor_001ACAF0`).
- The shape phantoms are declared in hkPhantom.h, separately from the game's
  views (SX2CharacterController.h: hkShapePhantom / hkCachingShapePhantom /
  hkShapePhantomCinfo; SX2SimpleSpaceWarp.cpp: hkSimpleShapePhantom), because
  SX2CharacterController.h conflicts with hkcollide.h (hkCdPoint,
  hkCdPointCollector). Same layouts and slots; the game's slot names differ
  (its `getPenetrations(hkCdPointCollector*)` is slot 11 = getClosestPoints,
  `getPenetrations2` slot 12 = getPenetrations, `vf0A` slot 10 =
  setPositionAndLinearCast). Both are linked into the port; bindings go by
  address.
- 0x001ABA20 (the deleting destructor's adjustor thunk in hkUnaryAction's
  +8 vftable) is written out as `hkUnaryAction_deletingDtorThunk_001ABA20`
  (this - 8, then 0x001ABB40 by address): the port does not export clang's
  `??_E...@@W7...` thunks (table_missing.txt; the constraint's 0x001AD450 and
  the island's 0x001B10E0 have the same problem).
- Pure slots (hkPhantom 5-8, hkShapePhantom 10-13) are declared non-pure and
  bound to _purecall (0x001FA474) in symbols.d; hkPhantom slot 9 is the folded
  empty function 0x00023ECD.
- hkAction now declares the action allocator (memory class 0x24). Side effect:
  SX2FlagMovedAction.cpp / SX2KeyframeBodyAction.cpp's clang-generated (unbound,
  unvalidated) deleting destructors free class 0x24 instead of 0x10 — what the
  original's shared deleting destructor 0x000FBDE9 does. No validated code changed
  (all TUs including HavokLib.h / hkdynamics.h compared before / after).

## Harness notes

- out= writes a dword: for a callee that returns an hkBool through a hidden
  result pointer on the caller's frame, stub the returned pointer instead
  (`stub=0x001B6D10:{0x40F00100|0x40F00200}` with poked bytes); an out= into a
  byte local clobbers the reconstruction's saved registers.
- Dispatcher tables: poke the entries the test's shape types select with a
  cdecl function of the right arity (0x0019E350 linear cast, 0x0018EE80
  closest points, 0x0018F260 penetrations, 0x0018DA30 creation), so deref= can
  name the callee and the stub pops nothing.

## Open questions

- hkPhantomListener's slot 0 name (phantom deleted / removed) and the +0x48
  list's adder are not in this range.
- Slot 9 (caching: agents' slot 7 with both bodies and the collision input)
  is named updateShapeCollectionFilter as a hypothesis (hkWorld calls it from
  updatePhantomOverlaps).

## Port (2026-11-02)

- All 71 functions are in the core's table at their addresses; none of the
  range is in stubbed.txt or table_missing.txt any more. The addPhantom trap
  (SX2BroadPhaseBorder's phantoms were NULL: the constructor stub returned 0)
  is gone.
- Next stop: SX2BroadPhaseBorder's constructor traps (out-of-bounds) after
  the stub `hkPhantomCinfo_construct_001B32A0`: hkPhantomCinfo's constructor
  (0x001B32A0, outside this range; `call 0x001AFAC0`, return this) is not
  reconstructed, so the info's world-object part (its properties array) is
  garbage when ~hkAabbPhantomCinfo (0x000FB18E) frees it. The shape phantom
  info's constructor 0x001B32C0 (same block) is the next stub on the character
  controller's path. With both shimmed in a private diagnostic link, the game
  got through SX2Physics' creation and on to the THX movie.
