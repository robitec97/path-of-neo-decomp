# hkRigidBodyDeactivators (0x001B3300-0x001B331F, 0x001B3A50-0x001B3E3F, 0x001B6570-0x001B6703)

src/havok/hkdynamics/entity/hkRigidBodyDeactivators.cpp. 21 functions, all
VALIDATED (100% coverage). Agent hk-motions, 2026-11-02.

## Observed

- Strings: "hkEntityDeactivator", "hkRigidBodyDeactivator",
  "hkFakeRigidBodyDeactivator", "hkSpatialRigidBodyDeactivator"; the spatial
  one's reflection members (0x002B3450) radiusSqrd @0, minHighFrequencyTranslation
  @4, minHighFrequencyRotation @8, minLowFrequencyTranslation @0xC,
  minLowFrequencyRotation @0x10 (the 0x14-byte construction info); enum
  DeactivatorType (NEVER 1, SPATIAL 2) = slot 7 of the two vftables (0x001AC3E0 /
  0x001ACCA0, folded `return 1` / `return 2`, not in this range).
- Fake deactivator: vftable 0x002B314C, 8 bytes, slots 5/6 0x001B3300 (false),
  slot 3 0x001B6590 (class 0x0037B764). Constructor 0x001B3310 (refcount 1,
  vftable) builds the static instance 0x0037B70C (initializer 0x0021AD20).
  Cinfo table 0x002B341C: create 0x001B65E0 (allocateChunk(8, 0x26), inline
  constructor, no NULL test), initCinfo 0x001B65A0, then three 0x001D66A0.
- Spatial deactivator: vftable 0x002B3204, 0x60 bytes: +8 radiusSqrd, +0x10 /
  +0x20 high-frequency position / rotation samples, +0x30 / +0x40 low-frequency
  ones (FLT_MAX splat / identity quaternion at construction), +0x50..+0x5C the
  four thresholds (0.01, 0.005, 0.1, 0.2 by default). Constructors 0x001B3D20
  (from a body: radius from body+0xC = the collidable's shape) and 0x001B3DD0
  (from the info). Cinfo table 0x002B34A0: create 0x001B6640, initCinfo
  0x001B66A0, destroy 0x001D66A0, getCinfo 0x001B6610 -> 0x001B3A50,
  updateFromCinfo 0x001B6620 -> 0x001B3A80. Slot 3 0x001B6630 (class 0x0037B78C).
- Both share the deleting destructor 0x001B3CE0 (memory class 0x26) and the
  destructor 0x001B3D10 = `jmp ~hkSerializable` (folded with the shapes' and
  hkClass's; config/symbols.d/hkCapsuleShape.tsv / hkClass.tsv bind those names to it).
- 0x001B3C50: shape->getAabb(identity 0x002E47C0, 0, aabb); radiusSqrd =
  |0.5 (max - min)|^2 (z + (y + x)), -1 without a shape; returns the stored
  float in ST0 (config/callee_types.d row).
- Checks (slots 5 high / 6 low frequency, island 0x001B09F0): with the body's
  motion (entity+0x3C), true when |sample - position|^2 < t^2 (x87 square) and
  r^2 > |sampleQ - q|^2 (lanes (x+z)+(y+w)) * radiusSqrd (x87); otherwise the
  samples are reset to the motion's +0xB0 / +0x30 and the result is false.
- 0x001B6570 (`mov eax, ecx; ret`) is a folded empty constructor: the
  deactivator cinfo constructor 0x001B6580 calls it, and so does the null
  collision filter's loaded-object function 0x00206EF0 (which names it
  hkFinishLoadedObjectCtor_001B6570; same address, bound by address).

## Port

The three stubs of this range (HavokObject_Ctor_001B3310,
hkSerializable_Dtor_001B3D10, hkFinishLoadedObjectCtor_001B6570) now have
definitions.
