# SX2ActorBody.cpp and SX2AntiGravity* (`0x000FA10A`–`0x000FA7D1`)

Sources: `src/Matrix/Shared/havok/SX2ActorBody.cpp`, `SX2AntiGravityAction.cpp/.h`,
`SX2AntiGravityRegion.cpp/.h`, the shared declarations `HavokLib.h` (Havok
library as used from Shiny's code) and `SX2RigidBody.h`. Kinds as in
`docs/FINDINGS.md`.

## Translation units

- **observed** Every Havok-including file has its own copies of three header
  constants at the start of its `.rdata`: `FLT_EPSILON` (`0x34000000`),
  `FLT_MAX` (`0x7F7FFFFF`) and pi (`0x40490FDB`), or only pi when the others are
  unused. They separate the files of `Matrix\Shared\havok\` cleanly:
  `0x0029EA24` SX2ActorBody, `0x0029EA8C` SX2AntiGravityAction, `0x0029EAC4`
  SX2AntiGravityRegion, `0x0029EAF4` SX2BaseSystem, `0x0029EBD8`
  SX2BroadPhaseBorder, `0x0029ED74` SX2BuoyancyAction, `0x0029EDD4`
  SX2CharacterController, `0x0029EF10` / `0x0029EF1C` the next two files.
- **observed** The exception handlers' unwind funclets (`0x002135CC` on) lie in
  the same order as the functions and name the out-of-line operator deletes
  each file's `new` needs (`0x000FA393` class 0x24, `0x000FA875` 0x13,
  `0x000FAC9B` 0x15, `0x000FAFA1` 0x2C, `0x000FC687` 0x22): each such copy sits
  at the start of the file that first needed it.
- **inferred** SX2ActorBody.cpp starts at `0x000FA10A` (`HavokTransformToMat4`,
  then the SX2ActorBody constructor `0x000FA134` and SX2RigidBody's inline
  virtual methods `0x000FA16F`/`0x000FA174`/`0x000FA179`). `0x000FA07F` (calls
  `0x000F9CB7`) belongs to the preceding UI/visibility file. The three
  functions before `0x000FA174` lie in the neighbouring range; they are
  reconstructed here because the coordinator assigned SX2ActorBody to this
  range (no other file defines them).
- **hypothesis** File names SX2ActorBody / SX2AntiGravityAction /
  SX2AntiGravityRegion follow the classes (no `__FILE__`).

## Behaviour

- **observed** Havok class allocator: `operator new` takes `allocateChunk(size,
  class)` from the memory manager (`*0x0037B1A0`, pool allocator vftable
  `0x002B045C`, slots 4/5) and stores the size at `+4`; `operator delete` returns
  that size. Memory classes: 0x0B border, 0x10 hkBaseObject, 0x12 arrays, 0x13
  base system objects, 0x15 streams, 0x22 character controller, 0x24 actions,
  0x28 rigid bodies, 0x2C phantoms.
- **observed** `HavokTransformToMat4` (`0x000FA10A`): `hkTransform::get4x4ColumnMajor`
  then `0x0010A87D` (game matrix conversion); SX2CharacterRigidBody uses it too.
- **observed** SX2RigidBody: constructor `0x0010CE79(cinfo, type)` (SX2ActorBody
  passes 7), fields `0xA0` type, `0xA4/0xA8` -1, `0xAC`, `0xB0`; virtual slots
  5–21 are Shiny's (11 = GetActor, 12 = the "loaded object"). SX2ActorBody adds
  `0xB4` an offset (actor space), `0xC0` the actor; `vf05` copies the body's
  transform to the actor's matrix (`+0x40`), moved back by the rotated offset,
  the position to `+0xCC` and position + row 2 × linear velocity (per
  component) to `+0xE4`. The destructor clears the actor's `+0x468`/`+0x46C`
  (`+0x46C` is the body: `SX2Physics::RemoveActorBody` 0x00105000 removes it).
- **observed** Anti-gravity: a rigid body in a region carries property 0xE280
  (count of regions). Entering (`AddToBody`) counts up or creates the
  `SX2AntiGravityAction` (user data 0xE280) and adds it to the world through
  the body's simulation island; leaving (`RemoveFromBody`) counts down or finds
  the action among the body's actions (`+0x94`) by its user data and removes it
  from its world. The action applies `mass × -1 × world gravity (+0xE0)` each
  step. The region skips motion types 6 and 7 (keyframed/fixed, hypothesis).
  The region's overrides do not call the base phantom methods.
- **observed** Folded code: `0x000FA16F` is also sfFileDataBlock's slot 1;
  `0x000FA179` is SX2RigidBody slots 19–21; `0x000FA33B` (`mov eax, ecx; ret`)
  is the one empty constructor every vector constructor iterator in the game
  uses (first copy here; hkVector4's is a hypothesis).
- **observed** Out-of-line copies of Havok header methods called only by the
  library: hkBool::operator bool `0x000FA317`, hkMemory::getInstance
  `0x000FA31F`; hkSimdReal(float) `0x000FA325` is called by
  SX2CharacterRigidBody (its reconstruction needs a symbols.d row, the header
  version is inline).

## Reconstruction notes

- Inline header methods whose original also exists out of line are emitted
  with `HK_EMIT_*_COPIES` (HavokLib.h) and validated as generated functions.
- MSVC returns class types from member functions through a hidden pointer;
  callers of `hasProperty`, `isActive`, `removeProperty` read the result
  through the returned EAX, so those are declared with the pointer explicit.
- Deleting-destructor adjustor thunks (`sub ecx, 8; jmp ??_G`) are written out:
  clang's `??_E...W7` thunk inlines a vector deleting destructor.
- Secondary vftables are named `??_7Class@@6BBase@@@` by clang; the primary one
  too when there are several (config/symbols.d rows).
- `0x000FA726` masks one argument word of the motion's getType call
  (`0x001ACCA0`, `mov eax, 2; ret`): the harness has no body for that library
  function and counts the register pushed before the loop as an argument.

## Status

All 32 functions of the three files VALIDATED (10 + 17 + 5, including the
deleting destructors), mutation checks fail as expected.
