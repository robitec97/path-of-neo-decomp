# SXRigidBody.cpp (`0x0010D951`–`0x0010F0FA`; impact and break sounds)

Source: `src/unknown/SXRigidBody.cpp`. 24 functions, all VALIDATED. The class name comes from the
file's own messages ("SXRigidBody::SoundPlay…(): Unidentified … ID: %i!"); there is no `__FILE__`
string, so the file lives under `src/unknown/`.

## Bounds

- **observed** `.rdata`: Havok's constant triple `0x0029FBFC` and six messages (`0x0029FC08`–
  `0x0029FDD8`); the next triple (`0x0029FDDC`, SX2SimpleSpaceWarp's) follows.
- **inferred** `0x0010F0FB`–`0x0010F19F` (a Vec4 dot / length / normalize and an inline
  destructor) are only used by SX2SimpleSpaceWarp's file and store its vftable, so they are that
  file's inline helpers: this file ends at `0x0010F0FA`.

## Findings

- A sound set is 36 ints: speeds 0–2, volumes 3–5 (percent), then a sound for each of three
  speed bands for ten material kinds (material word bits 0x02, 0x10, 0x08, 0x04, 0x01, 0x80, 0x20,
  0x40, 0x100, 0x200; default = bit 0x08's). `SoundPlayOnMaterial` picks the band above the impact
  speed and ramps the volume between the band volumes (above the top speed:
  (speed − top) / top + top volume), clamped to [0.0001, 1]; a band whose speed equals the next
  one's cannot be reached, so the "equal speeds" branches of the lower bands are dead in practice.
- Tables (loaded by SX2Game.cpp): shell sounds `0x0030BF70` (0x94 bytes, by gun), object sounds
  `0x0030BF68` (0x50: break sound +4, SX2ObjHeaderBody's impact sound +6, set +8), body sounds
  `0x0030BF78` (0x28, by actor), weapon sounds `0x003069D0` (0x7C, by gun), footsteps `0x002EB6B4`
  (0x1C0). Gun ids are weapon-stats record indices ((record − `g_weaponStats`) / 0xF4); a weapon
  without a holder maps ids 8 / 15 / 16 to guns 10 / 12 / 11.
- Delays: object and gun sounds need body `+0xA4` > 10, shells > 5, breaks `+0xA8` > 30 (unsigned:
  -1 means "never played"); a played sound restarts the counter. Shell sounds are skipped while the
  disk manager front end throttles (`+0x134`).
- `SoundPlayImpact` (contact handler) dispatches on the body types: 1 level, 3 / 4 ragdoll bones,
  7 actor bodies (projectile-flagged ones play shell sounds and mark the actor `+0x89` bit 1), 8
  level objects. Ragdoll bones play the body defaults (sounds 0x477 / 0x2C5 / 0x2AA), a hard and a
  soft limb set and, for knees and elbows, the footstep set.
