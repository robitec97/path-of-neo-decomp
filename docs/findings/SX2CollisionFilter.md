# SX2CollisionAgents.cpp and SX2CollisionFilter.cpp (`0x000FF0B5`–`0x000FF849`)

Sources: `src/Matrix/Shared/havok/SX2CollisionAgents.cpp`, `SX2CollisionFilter.cpp/.h`
(file names hypotheses: no `__FILE__`; alphabetical like the other havok files).

## Bounds

- **observed** `.rdata` triples (FLT_EPSILON / FLT_MAX / pi) at `0x0029EF10` (no other
  `.rdata`: the one-function agent file) and `0x0029EF1C` (hkSerializable, the four filter
  interfaces, hkCollisionFilter, SX2CollisionFilter vftables); the next triple `0x0029EFE8`
  starts SX2CollisionMesh.cpp (code from `0x000FF84A`).
- **observed** `0x000FF0B5` (called by the SX2Physics constructor `0x0010A416` with
  hkWorld+0xC8) calls 17 Havok agent registrations; `0x00197630` (dispatcher +0x4D8D byte)
  is switched off around two of them.

## SX2CollisionFilter

- **observed** hkCollisionFilter = hkSerializable + hkCollidableCollidableFilter (+8) +
  hkShapeCollectionFilter (+0xC) + hkRayShapeCollectionFilter (+0x10) + hkRayCollidableFilter
  (+0x14), memory class 0x22; SX2CollisionFilter adds the enable byte +0x18 (0x1C bytes,
  created by SX2Physics `0x0010A510`, stored at SX2Physics+0x1C).
- **observed** The constructor fills a 12×12 byte table `0x0030BD90` (collision groups:
  SX2RigidBody type +0xA0 for bodies, filter info for phantoms): all 1, group 0 off, 43
  symmetric pairs off.
- **observed** Pair rules (`0x000FF356`): two phantoms collide when exactly one has info 1;
  phantom/body by the table (a body with +0xAC set always meets info 11); otherwise both owners
  are treated as rigid bodies: motion types 6/7 against each other never, then the table, two
  type 8 objects whose records (+0x80 -> float +0x20, bit 2) both carry the flag never, a type 5
  body with property 0x13B41 = 0x23 against a body with +0xD8 == 1 never, a type 8 body and a
  body it shares a constraint (other than type 11) with never.
- **observed** Ray filters: shape collections only of type 10; world rays skip phantoms,
  always hit shape types 3/19/20, ask SX2RigidBody slot 15 for types 1/4/6/7/8/10 with the word
  at ray user data +4 (storing the object at +8), skip the rest.
- **observed** Original quirk: a phantom paired with an owner that is neither a rigid body nor a
  phantom falls through to the rigid-body rules (reads the phantom's +0x3C as a motion).

## Header code emitted here

- `~hkSerializable` (`0x000FF158`): unregisters through slot 2 (`0x00182A10`, a library table
  `0x0037B174`, flag bit 15 of +4) when registered. Declared out of line in HavokLib.h (always
  called in the original).

## Reconstruction notes

- HavokLib.h: `~hkSerializable()` declared, slot 2 takes an int (`?vf02@hkSerializable@@UAEXH@Z`
  in symbols.d).
- The interfaces' pure query slots are declared non-pure: clang compiles the deleting destructor
  of an abstract class to a trap (ud2).
- Classes with several vftables: clang names each `??_7Class@@6BBase@@@`; all ten mapped in
  `config/symbols.d/SX2CollisionFilter.tsv`.
- Virtual calls in tests: fake vftables must point at real functions whose `ret N` the harness
  knows (`0x001ACCA0`, `0x000187A3`, ... read no arguments; `argmask=...:0:0` for the register
  save MSVC pushes before the first call).

## Status

Both files: 1 + 18 functions VALIDATED (5 compiler-generated); mutation checks fail as expected.
