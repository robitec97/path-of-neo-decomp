# SX2RigidBody.cpp (`0x0010CE79`–`0x0010D05F`)

Source: `src/Matrix/Shared/havok/SX2RigidBody.cpp` (classes in `SX2RigidBody.h` and
`SX2WorldBackground.h`). 12 functions, all VALIDATED (`0x0010D02E` through
`config/generated_functions.d/SX2RigidBody.tsv`). Class names from RTTI (SX2RigidBody,
SX2WorldBackground); the non-virtual methods are named descriptively.

## Bounds

- **observed** `.rdata`: Havok's constant triple `0x0029FA88`, the SX2RigidBody vftable
  `0x0029FA9C` (slots 5, 11, 12 `_purecall`), the SX2WorldBackground vftable `0x0029FAFC`; the next
  triple (`0x0029FB54`) starts SX2ObjHeaderBody's file (code `0x0010D060`).
- **inferred** `0x0010D054`–`0x0010D05F` is alignment padding before `0x0010D060` (SX2ObjHeaderBody's
  file aligns its functions to 16 bytes).

## Findings

- `+0xA0` body type (1 background, 2 ragdoll bone, 7 actor, 8 level object), `+0xA4` / `+0xA8`
  counters (-1 = off; slot 16 counts them on), `+0xAC` projectile flag, `+0xB0` the body's
  SX2BuoyancyAction while it is in water (SX2SimpleSpaceWarp starts / stops it and sets the plane).
- One deleting destructor serves both classes: SX2WorldBackground has no destructor of its own,
  so MSVC folded the two identical `??_G` (clang emits a trap for the abstract SX2RigidBody's, so
  the folded copy is validated as SX2WorldBackground's).
- `HavokLib.h` gained hkRigidBody's library constructor (`0x001AEFC0`) and destructor
  (`0x001AE800`), mapped in `config/symbols.d/SX2RigidBody.tsv`.
