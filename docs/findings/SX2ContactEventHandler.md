# SX2ContactEventHandler.cpp and the action files (`0x00100DAD`–`0x001017D8`)

Sources in `src/Matrix/Shared/havok/`: `SX2ContactEventHandler.cpp/.h`, `SX2FlagMovedAction.cpp`,
`SX2KeyframeBodyAction.cpp`, `SX2LevitateLaunchAction.cpp` (file names after the classes:
hypotheses). 9 + 2 + 2 + 6 functions, all VALIDATED.

## Bounds

- **observed** `.rdata`: `0x0029F240` triple + 0.1 + listener vftables (contact handler);
  `0x0029F288` triple (SX2FlagMovedAction); pi alone at `0x0029F2C8` (SX2KeyframeBodyAction)
  and `0x0029F300` (SX2LevitateLaunchAction); the next triple `0x0029F338` starts the
  levitate controller file (code from `0x001017D9`).
- **observed** SX2FlagMovedAction and SX2KeyframeBodyAction share SX2BuoyancyAction's folded
  deleting destructor and +8 thunk (`0x000FBDE9` / `0x000FBDE1`).

## SX2ContactEventHandler (0x110 bytes, SX2Physics +?, created at `0x0010A453`)

- **observed** hkCollisionListener (+0, no destructor) and hkWorldPostSimulationListener (+4);
  +0x08 the SX2Physics, +0x0C count, +0x10 up to 64 bodies (no bound check).
- **observed** Contact added: owners from the root collidables; against a type 1 body (the level
  background; slot 14 gives its SX2CollisionMesh) a type 2/3/4 body's contact is rejected
  (status +0x20 = 1) when the triangle normal · contact normal < 0; a body whose shape type is
  23 gets the velocity along the contact normal raised towards 6 along the unit triangle normal
  ((d - 6) / 6, rsqrtss + one Newton step). Then speed = |projected velocity| (event +0x1C):
  type 8 bodies whose slot 8 (key, speed) accepts are collected; above 0.1 both bodies get slot
  13 (key) and the impact sound `0x0010EE32` (speed × 100).
- **observed** After a step every collected body gets slot 9 (SX2Physics), then the list empties.

## Actions

- **observed** SX2FlagMovedAction: fires (body +0xD4 = 1, SX2Physics `0x0010439E`) once the body
  is farther than the distance from its start (motion +0xB0) or its orientation (motion +0x30)
  dot the start's is below cos(angle).
- **observed** SX2KeyframeBodyAction: with a state object (body +0x54) in state 2 the body is
  stopped (zero velocities, `0x0037B7C0`); else the game object's matrix (+0xC4) moved by the
  rotated offset (+0xB8) is converted (`0x0010A81F`) and applied as a hard keyframe
  (`0x001BD840` with 1/dt), then SX2ObjHeaderBody slot 5 (`0x0010D0D0`) runs.
- **observed** SX2LevitateLaunchAction: cancels gravity, then mode 0: impulse k(target - pos)
  - 0.1k·v (k = strength·dt·mass); mode 1: force strength·mass·10/f² towards the target
  (f = distance, or 16/f³ below 2 and 1e6 below 0.01) plus an optional damping impulse
  -0.2·strength·dt·(v·axis)·mass along +0x40. Construction / destruction switch the body with
  `0x001AEAA0` (1 / 2). Its body's removal is reported to the controller (+0x54, slot 2).

## Reconstruction notes

- HavokLib.h: hkMotion slot 23 `applyLinearImpulse`, hkEntityListener slot 2 takes the entity,
  hkUnaryAction declares its library override (`0x001ABA30`, symbols.d).
- Destructors written out with a qualified, non-virtual call (`self->X::~X()`): `self->~X()`
  is a virtual call for classes with virtual destructors.
- `fabs` is a transparent CRT helper (it runs for real): tests must not feed it NaN (the CRT
  error path writes to arbitrary memory; seen as seed-specific garbage diffs).
- SX2RigidBody slot 8 is declared `(s32, s32)` in SX2RigidBody.h; the second argument is a
  float here (passed by its bits).
