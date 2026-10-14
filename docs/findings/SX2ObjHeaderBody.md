# SX2ObjHeaderBody.cpp (`0x0010D060`–`0x0010D950`)

Source: `src/Matrix/Shared/havok/SX2ObjHeaderBody.cpp` / `.h`. 16 functions, all VALIDATED
(`0x0010D760` through `config/generated_functions.d/SX2ObjHeaderBody.tsv`). Class name from RTTI;
slot names are the generated vfNN names, other names descriptive.

## Bounds

- **observed** `.rdata`: Havok's constant triple `0x0029FB54`, the vftable `0x0029FB64` and the
  message "impactspeed on object %s was %.2f, needed breakspeed was %.2f\n" (`0x0029FBBC`, no space
  in "impactspeed"); the next triple `0x0029FBFC` starts the SXRigidBody sound file (`0x0010D951`).
- **observed** The functions of this file are 16-byte aligned (`int3` padding), unlike the
  neighbouring files.

## Findings

- The body of a level object (`+0xC4`, 0x90 bytes; layout in `SX2ObjHeaderObject`): slot 5 copies
  the body to the object (matrix less the rotated box centre `+0xB8`, `+0x40` position copy unless
  the placement's info has flags 0xC0) and re-places the group members of kind 4.
- Breaking (slot 8 decides, slot 9 does it): an impact at least 0.99 and above the record's break
  speed (`+0x10`) breaks the object unless its break delay (`+0xB4`, counted down by slot 5) runs;
  slot 9 gives each kind-3 member its own body (delay 60) pushed with the old body's point
  velocity × mass × 1.25, flags kind-4 members broken (0x80), plays the break sound
  (`0x0010E492`) once, stops the sector's emitters / sounds on the object and removes the body.
  With the debug switch `g_debugSettings +0x214` slot 8 prints the impact message.
- Slot 6 (leaving the world): records flagged 2 are removed (flag 8 instead just clears 8),
  then reset (`+0x50` bit 22 cleared, `+0x76` = 0, `+0x77` = 30) unless flagged 0x10.
- The impact sound (`+0xE4` handle) follows the body in slot 16; `PlayImpactSound` (called by the
  levitation launch) looks the definition's key (`+0x4C`) up in SX2Game's object impact sounds.
- `SX2RigidBody::GetPosition` (`0x0010CFE7`) returns a Vec3 by value: callers read the returned EAX.
