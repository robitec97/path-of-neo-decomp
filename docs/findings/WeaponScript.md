# WeaponScript.cpp (`0x0002DFFA`–`0x00038AF5`)

Source: `src/Matrix/Scripts/WeaponScript.cpp` (path from the `__FILE__` of the
tracked `new SX2BulletInfo`, e.g. in `0x00034342`). Kinds as in `docs/FINDINGS.md`.

## Translation unit

- **observed** `.rdata` `0x002826BC`–`0x002828BB`: the FLT_EPSILON / FLT_MAX / pi
  triple, 1/6, "AI weapon is stuck in geometry ...", "HandleWeaponDrop" warning,
  bullet messages, "meleeInfo", "grenadeInfo", "SX2BulletInfo", the path and float
  constants up to ScripterCams.cpp's vftable (`0x002828BC`). `.data`: the
  "BulletDamageTable" (`0x002CD998`, 60 (actor type, damage class) pairs and a -1
  end) and `0x002CDB80`–`0x002CDB8C` (used by `0x00037354`). `.bss`
  `0x002EB710`–`0x002EB733`: the grenade / weapon stats tables, the bullet hit
  tables (goo, particles, sounds), "BulletOnBodyEffects" and its count, two more
  words (`0x002EB72C`, `0x002EB730`).
- **observed** `0x0002DFFA`–`0x0002E153` are small helpers used by this file and
  by many others (AnimEd, SG, AI): out-of-line inline functions, emitted here
  (hypothesis; nothing else of this file precedes them).
- **observed** The file ends with 54 + 7 "ActorLocalVar" thunks: actor callbacks
  that allocate the actor's local block (actor `+0x164`, 8 bytes; 12 or 16 bytes
  for the bullet and grenade scripts) through the platform alloc callback, clear
  it and run one script method on it (thiscall `(gamepointers, actor)`).
- **observed** The script runners copy the local words into a 0x24-byte state in
  their frame (brain at `+0x10`, words at `+0x1C`/`+0x20`), reset a negative
  actor `+0x94` to 0 (unless the actor is NULL or positive and gamepointers `+4`
  is set), run the script and write the words back (some from registers, some
  from the state). Where the called script provably ignores the state, MSVC
  dropped the stores (/GL): e.g. `0x0002FA79` passes an uninitialised state.

## Weapons, shots, bullets

- **observed** "weaponFX" (`+0x43C`, 0x17C bytes) layout as used here: muzzle
  offset, shot type `+0x48`, effect ids `+0x4C`–`+0x5E`, shot particle list
  `+0x18` (-1 terminated) with emitters `+0xA8`, four shot sounds `+0x54` (player /
  player in focus mode / others / others in focus mode, chosen by the player AI's
  `+0x5D5` bit 0), sound delay counters `+0x11C`–`+0x120`, the looping sound
  handle `+0x60`, twelve ground-glow effects `+0x64`, age on the ground `+0x98`,
  stats `+0x128` (WeaponStats16.bin) and `+0x12C` (GrenadeStats6.bin).
- **observed** Gun runners (`0x00035CA8`–`0x00036D97`) fill the fx on the first
  frame from constants and the 0x7C-byte records of the sound table
  (`*0x003069D0`), then call the gun script `0x0003175A`.
- **observed** Dropped weapons glow (six or seven effects, chosen by actor type;
  level 5 load point 2 has its own), age 240 frames, shrink by 0.95 per frame
  and vanish at 300; decaying weapons (`0x0002F3C1`) lose stats `+0xC4` of their
  `+0x3C0` per shot unless the holder has miscFlags 0x100 or is the player with
  player flag 0x2B, and dissolve when empty.
- **observed** Bullets: `WS_SetupBulletInfo` picks the damage by the shooter's
  class from the BulletDamageTable ("Did Not Find ActorClass ...") or the
  player's values, and hit sounds by projectile type ("BULLET INFO NOT VALID ...
  TELL TONY!"). `WS_BulletImpact` selects the hit tables by surface bits (the
  level material replaces the hit's `+0xF4`); non-player bullets do it only 25%
  of the time (`rand() % 100 < 25`).
- **observed** Grenades (`0x00034342`, `0x0003476E`: one inline body, GrenadeStats
  records 2 and 1, RIM scripts by hash `0x9ED78D29` / `0x34D0D297`): fuse from the
  record, trail effect 0x741, explosion when the fuse ends or `0x000B3285`
  reports a hit (not for a dud, bullet info `+0x60` bit 3), ten effects, impulse
  `0x0002E1E7`, the shooter's `+0x460` incremented.
- **observed** More projectile scripts: the frag grenade (`0x00033927`, record 0,
  "grenadeInfo" through the platform alloc callback) and the remote charge
  (`0x00033E24`, record 3: the player's charge waits until the player's miscFlags
  bit 3 is cleared) rumble pad 1 and shake the camera (`*(viewport+0x4BC)+0x94`,
  `0x000A9FDA`) by the impulse result and linger two frames (var2) before a
  second blast; rockets (`0x00034B9A` / `0x000353C3`, one inline body, 16-byte
  locals with the damage in var3) explode after 90 / 300 frames, on a hit or
  when flagged; in the hit path the impulse's 4th argument is the damage, in the
  others stats `+0xA8` (MSVC merged the tails). The melee script (`0x0003230D`,
  "meleeInfo") damages the actor hit by the record's `+0x10` times
  `1 - stat5` and spawns a type or ten effects at its end. The turret
  (`0x00036EF6`, WeaponStats16.bin record 50) and the charge gun (`0x000365CA`,
  120-frame charge, 150-frame cool-down, target trigger in `0x002EB730`) feed the
  gun script `0x0003175A`.
- **observed** Several "copies" of a position into the frame are stores into a
  local matrix's translation row (e.g. `0x0002E2A1`, `0x00030487`: the particle
  matrix gets the hit / bullet position; the turret's frame gets the turret, then
  the muzzle position). Tests compare the three axes and the translation row
  with `deref=...:3@0x30:12` (the w column stays uninitialised).
- **observed** Quirks kept: the bullet particle list reads 16 shorts from
  0x18-byte records (past the record's end); `HandleWeaponDrop` calls
  `Weapon_IsGun` and drops the result; the shot-effect state copies of runners
  are written back unchanged.

## Harness notes

- **observed** The harness's argument count for `0x0002B6B9` (StartParticle) is
  6, not 7, whenever the handle pointer is pushed before the zone's
  `GetZone` call (`push handle; call 0x000110A9; push eax; ...`): the push is
  attributed to `GetZone`. Tests add `deref=0x0002B6B9:6:4` (the pointee of the
  7th word) so a wrong handle slot fails; a constant NULL 7th argument is not
  compared (harness limitation, `Image.push_counts`).
- **observed** `0x00030407` was sized 5 bytes by Ghidra; its body is given in
  `config/function_overrides.d/WeaponScript.tsv`.

## Status

147 of 151 functions VALIDATED (with the 61 script thunks, 36 melee runners,
8 gun runners). Not reconstructed (declared with `PON_REF`, callers validated
with stubs): `0x0003071E` (the bullet flight, 3,375 bytes, `__EH_prolog` with
a local `{head, count}` list of "bulletAttractor"s, constructor `0x0002C194`,
destructor `0x0002C19E`), `0x0003175A` (the gun script, 2,995 bytes),
`0x00037354` (2,594 bytes, 16-byte locals). `0x000365CA` (charge gun runner)
is written but disabled (`#if 0`): its harness runs time out in both builds
even with a minimal fixture; the cause was not found.
