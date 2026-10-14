# Matrix\Shared\havok\SX2Physics.cpp (`0x00102E25`–`0x0010A6B8`)

Source: `src/Matrix/Shared/havok/SX2Physics.cpp` / `SX2Physics.h` (plus the new headers
`SX2ObjHeaderBody.h` and `SX2WorldBackground.h`). 92 functions, all VALIDATED (85 written, 7 compiler-generated
deleting destructors in `config/generated_functions.d/SX2Physics.tsv`); `0x00103283` is a jump table
(`config/not_functions.d`). Class names from RTTI (SX2Physics, SX2EntityActivationListener,
SX2ConstraintListener, SX2PhysicsError, SX2KeyFrameObjHeaderBody, hkConvexWelderShape); method names
are Havok 2 API names where the code is Havok header code, otherwise descriptive.

## Bounds

- **observed** `.rdata` starts with the SX2Physics vftable `0x0029F428`; SX2KeyFrameObjHeaderBody
  (`0x0029F454`), hkConvexWelderShape (`0x0029F510`) and SX2PhysicsError (`0x0029F814`) vftables are
  in this file's `.rdata`. The SU_LinkList instances use `__FILE__`
  "z:\m3\code\matrix\shared\havok\../../../SU/SU_LinkList.h".
- **inferred** `0x0010A6B9` (hkMemory) starts the next file.

## The manager (GamePointers `+0x1BC`, 0x138 bytes)

- Other files call it `SXCollisionWorld` (`config/names.manual.tsv` names `0x001032EE`
  `SXCollisionWorld::Sweep`); RTTI says SX2Physics, and `0x001032EE` only forwards to the level
  mesh's ray cast (the source calls it `SX2Physics::CastRay`).
- Layout in `SX2Physics.h`: `+0x04` level mesh, `+0x08` 1/30, `+0x0C` 29.999998, `+0x10` hkWorld,
  `+0x14` background body, `+0x18` level, `+0x1C` collision filter, `+0x20` contact handler, `+0x24`
  constraint listener, `+0x28` projectile count (oldest removed beyond 128), hkArrays at
  `+0x2C`..`+0xA4` (pending bodies / constraints / removals / constraints waiting for a body),
  `+0xB4` shape cache (a u32-keyed SUTree instance), `+0xD4` actor-body list, `+0xE4` object list
  ("Cooky" pairs {constraint or NULL, body}), `+0xF4` activation listener, `+0x134` loading flag.
- An object's physics record (object `+0x80`): `+0` handle (the object-list pair; -1 removed, -2
  kept for later), `+4` kind (0x64 hinge, 0x65 ragdoll constraint kinds), `+8` mass, `+0x20` flags,
  `+0x24` shape type, `+0x28`/`+0x2C` group list. A constraint's `+0x18` is its object's record.

## Original quirks (reproduced)

- Projectile, shell, grenade and thrown-object bodies: the body offset is rotated by the matrix but
  the unrotated offset is added (the rotated vector is discarded).
- `GetBoxOrCapsuleShape` swaps x and y of the box; the capsule cache key uses r x 100.
- `GetGroupShape` overwrites the object's definition box with its members' box.
- The cylinder hull's first sine of each step uses the unrounded angle.
- The ragdoll cone limit passes the negated angle in degrees to `setConeAngularLimit` (a cosine).
- `CountObjectsInSphere` compares the Havok-space distance² with the unscaled radius².
- An unknown joint kind writes through NULL in `CreateConstraint`.
- `PreRegisterObjectShape` formats its failure message into a buffer that is never printed.
- SX2PhysicsError slots 2 and 3 are one function printing type : text : file : line.
- The thrown object (`0x00108143`, WeaponStats.cpp's bullets): weapon 0xF9 skips the steep-angle
  limits and keeps the target height in aim mode 0; an AI thrower aims 100 units higher.

## Folded / external code executed by the tests

`0x000F584B` (bv-tree getter), `0x000A9043` (SX3MaterialLibrary tree Find, identical to the shape
cache's), `0x00148366` (LouieTree AddBlock), `0x0012BEE9` / `0x0014A9F7` (SU_LinkList Remove /
Clear), `0x00023ECD` (empty slot), `0x000A8D8C` (returns true).

## Open questions

- Class 0x22, 0x50-byte objects freed by `0x00102EA4` are transform shapes (by allocation in
  `GetGroupShape`), but the class constant is not confirmed as hkTransformShape's.
- The 17-entry anti-gravity region table `0x0030BF20` (count `0x0030BF64`) is only filled through
  `AddAntiGravityRegion`; its callers are in the level loader.
