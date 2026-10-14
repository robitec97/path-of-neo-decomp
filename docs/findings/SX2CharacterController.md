# SX2CharacterController.cpp (0x000FC687-0x000FF0B4)

`Z:\M3\Code\Matrix\Shared\havok\SX2CharacterController.cpp`, reconstructed in
`src/Matrix/Shared/havok/SX2CharacterController.cpp` (+ `.h`): 47 functions,
46 VALIDATED, `Move` (0x000FE9E3) PARTIAL (94%). (Since then VALIDATED: see "Addition" at the end.)

## Bounds

- **observed** `__FILE__` uses at 0x000FC8A2 (line 0x288) and 0x000FF05F
  (line 0x262); string at 0x0029EE40.
- **observed** .rdata of the file: 0x0029EDD4 (the FLT_EPSILON / FLT_MAX / pi
  triple every Havok-including file starts with) to 0x0029EF0F: vftables of
  hkCdPointCollector, SX2AnimatedCollector, SX2PhantomLimbCollider,
  SX2CharacterPhantom, the string, SX2PenetrationPointCollector and its float
  constants. The next triple, 0x0029EF10, starts a file without other .rdata,
  then 0x0029EF1C the next (hkSerializable, collision filter).
- **observed** first function 0x000FC687 (operator delete of memory class
  0x22) is used only by this file's unwind funclets (0x002137CA on);
  SX2BuoyancyAction.cpp's last function is 0x000FC67B. Last function
  0x000FF05F; 0x000FF0B5 (a list of Havok agent registrations, no .rdata) is
  the next file (inferred from the empty .rdata triple 0x0029EF10).
- **observed** .data 0x002D6630/34/38 (75, 0.3, 400: the type 3/4 push) and
  0x002D6764 (0.1: the floor lift); .bss three collector objects 0x0030BC40
  (SX2AnimatedCollector), 0x0030BCA0 (SX2PhantomLimbCollider), 0x0030BCB0
  (SX2PenetrationPointCollector), constructed by the dynamic initializers
  0x002191BF/D5/EB (outside the game range, not reconstructed) whose atexit
  handlers call 0x000FC6A1 and 0x000FE41F.

## Classes

- **observed** hkCdPointCollector (8 bytes: vptr, early-out distance =
  FLT_MAX) has a class operator delete returning `sizeof(hkCdPointCollector)`
  bytes to memory class 0x1A. SX2AnimatedCollector (0x60 bytes) declares none,
  so its deleting destructor returns only 8 bytes (original quirk);
  SX2PhantomLimbCollider (0xC) and SX2PenetrationPointCollector (0xE0)
  declare their own.
- **observed** ~hkCdPointCollector, ~SX2AnimatedCollector and
  ~SX2PhantomLimbCollider are one folded body (0x000FC6A1).
- **observed** SX2PhantomLimbCollider::addCdPoint walks both bodies' parent
  chains for a penetrating contact and does nothing with the result (the use
  was compiled out): no effect.
- **observed** the controller (0x60 bytes, global operator new with this
  file's `__FILE__`): +0x10 position (Havok space), +0x20 velocity, +0x38
  capsule shape (library ctor 0x00185B00, memory class 0x22), +0x3C
  SX2CharacterPhantom (an hkCachingShapePhantom, 0xD0 bytes), +0x40 a
  0x318-byte ragdoll object (ctor 0x0010C084, SX2CharacterRigidBody's file;
  name hypothesis), +0x44 actor (actor +0x468 points back), +0x48 SX2Physics.
  The phantom carries property 0x55C585 = actor (SX2BroadPhaseBorder reads
  it).
- **inferred** coordinates: Havok = (z, y, -x) / 100 of the game's (0x000FCABB);
  the reverse multiplies by 100 (0x000FCA6A); directions without scale
  (0x000FE23F). These three are called from several other files.

## Behaviour

- `Move` (0x000FE9E3): sets the collision masks 0x0030BE20/24 (0x3000 for the
  player's controller, 0x5000 for others; 0xF000/0x04001000 afterwards),
  resizes the capsule (actor scale * 0.2 for the player, * 0.4 for others),
  limits the move to 10 radii and splits it into Steps. Quirk: the first sub
  step is shortened by the capsule size, later ones are not (`r - 0`, the
  loop condition compares with r). In levels of type 4 actors with +0x170
  set are not moved. A flat deep floor contact lifts the result by
  (depth - 0.03) * 0.1.
- `Step` (0x000FE5A5): up to four penetration queries (the phantom's own
  slot 11 and the dispatcher's pair function for the phantom's and the level
  background's shape types, +0x218C table of the dispatcher at world +0xC8,
  collision input world +0xCC), push-out along the deepest normal, the lost
  length re-added perpendicular to it; ResolvePenetrations corrects for moving
  keyframed contacts on the first pass. Always returns false.
- The penetration collector also pushes dynamic bodies: type 3/4 bodies
  (when +0x7C, the player) with a force from the move speed (cap 400) and,
  with property 0xC9, a spin; type 8 bodies are remembered when fast (|v|^2 >
  25) and, through `HurtTouchedBodies`, hurt the actor when its AI +0x294 > 1
  (damage from the grenade stats +0x1330, scaled 0.1/0.25 for light bodies,
  property 0x8B070F can exclude by a brain table).
- `ResolvePenetrations` uses SSE `rsqrtss` with one Newton step (and once
  without), reproduced with `__builtin_ia32_rsqrtss`; association orders
  and the x87 compares (0.707 / -0.707 doubles, fabs results) are as the
  original.

## Not validated / harness

- `Move` 0x000FEC7B-0x000FECB7 (floor lift) needs a floor contact recorded
  into the local result by the collector during `Step`; Step is a stub in the
  test (it needs the Havok queries), so the local's +1 stays 0. All other
  paths VALIDATED (PARTIAL 94%).
  (Superseded by the addition below.)

## Open questions

- 0x0030BE20/24/30 (masks, "query in progress" flag) are used by other files
  (0x000FF686, 0x0010091D, 0x00100AB9): defined here or there is unknown;
  declared extern.
- The 0x318-byte ragdoll class name; SX2Physics +0x08 (a time step?) and
  +0xF4.

## Addition (leftovers pass, 2026-10-14): Move VALIDATED

- **complete** `Move` `0x000FE9E3` is VALIDATED (100%, 256 seeds, no
  inconclusive runs); only its PON_TEST changed (fixture "floor"), the code did
  not. All 47 functions of the file re-validate.
- **test design** The floor lift needs `m_onGround` set in Move's local result,
  which only `addCdPoint` writes (through `g_penetrationCollector.m_result`).
  `shallow=0x000FE5A5` runs Step's own body; in two thirds of the runs the
  controller's phantom (`+0x3C`) is the collector itself (`0x0030BCB0`, given a
  fake vftable whose slot 11, the phantom's getPenetrations, is `addCdPoint`, also
  shallow), so the query passes the collector's own fields to addCdPoint as one
  contact point: a floor (`m_up` × normal.y from `0x0030BD30` / `0x0030BCC4`) of a
  fake body (type 1 or 5, motion type 2 through `0x001ACCA0`, not a level
  triangle). Step then sets `m_floorDepth = -1`, so the lift runs whenever
  `m_floorUp` (poked, or the contact's) exceeds 0.999.
- **test design** SetupCapsule's ST0 value is now chosen
  (`stub=0x000FCBD8:f{0.001|0.002|0.0005|-1}`): with the harness's own random
  values (e.g. 100, i.e. a 10000-unit capsule) the first sub step went backwards
  and the loop then needed tens of thousands of radius-sized steps (the old 4
  timeouts; with Step running, a lazy-page-limit trap after 3 minutes per seed).
- **checked** Mutations fail: the m_onGround test dropped, `>=` 0.999, 0.02 for
  0.03, the lift factor dropped.
