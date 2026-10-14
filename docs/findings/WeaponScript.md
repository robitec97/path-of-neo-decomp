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
- **observed** (added, second agent) Since the coordinator's 2026-10-14
  `push_counts` change, StartParticle calls compare all 7 words; the
  `deref=0x0002B6B9:6:4` entries stay (harmless).
- **observed** (added) `push ecx; movss [esp], xmm0; call 0x000E3853` in
  `0x00037354` (a cdecl float argument whose slot the next, callee-cleaned call
  reuses) gets 0 argument words from `Image.push_counts`, so the semitone
  argument is never compared (a mutant passing `volume - 0.25` survives).
  Harness limitation, reported to the coordinator.
- **observed** (added) Arguments a callee never reads are not compared, so some
  values are unobservable here: the 2nd word of `0x0008D61F` (the shot type),
  and the gun script's "aimed" flag, which only goes to `WS_WeaponShot` as an
  argument that function never reads.
- **observed** (added) The charge-gun timeout: the old fixture poked the fx
  fields at fx +0x1xx instead of +0x0xx (e.g. the fire effects at `0x40900118`
  instead of `0x40900018`). The emitter loop `while (*effect != -1)` then walked
  lazily filled memory that is never -1 (zero mode) up to the lazy-page limit in
  both builds. It was not a harness fault; with the offsets fixed a seed runs in
  milliseconds.

## The four late functions (added, second agent)

- **observed** Gun script `0x0003175A` (`WS_GunScript`, cdecl `(gp, weapon,
  state, fx)`, returns 0). A held gun follows its holder unless the holder's
  flags88 bit 18 is set and the gun's bit 2 is not. It takes the holder's
  matrix, its position 50 units back along the forward axis, and its height plus
  the eye height (`0x0002276B`, x87 sum rounded once). First frame: brain +0xB8 = 8,
  +0x180 = 0, +0x184 = stats +0x40. Then it updates the sound position (5
  arguments) and, on the last step of a frame, the player's firing latch
  (flags88 bits 15/19). A drop request (bit 30) stops fx +0x174/+0x178. An
  unheld gun with an empty reserve and clip ages (`0x0002E512`). The lock-out
  fx +0x14 runs down by the frame time, times the holder AI's `ChainMax238`.
  In a held, active gun (not bit 2): bit 13 = clip empty; the twelve glow
  effects stop; an empty, firing AI gun reloads from stats +0x30 (from the
  reserve when the holder's brain +0x188 is set). A burst (bits 15+16 with
  ammo) sets fx +0x10 = -100, which counts up to 0; a positive fx +0x10 counts
  down and refills at 0. Bit 16 plays the reload (`0x0002E957`, which gets
  3 arguments). Bit 27 fires: it checks `WS_WeaponStuckInGeometry`, tells the
  target's brain (`0x0008D61F`), calls `WS_WeaponShot` (7 arguments, 4 read)
  and `WS_MuzzleEffects` (alt = the holder's player bit), sets the holder AI's
  +0x6C4 = 30, uses ammo (not for the player with the cheats: debug +0xB0,
  gamepointers +0x1D0 bit 0), sets holder +0x45C = holder +0x98, increments
  +0x460, and sets the lock-out to brain stat 15 times stats +0x34 (player) or
  +0x38. Bit 15 starts a shot: animation 0x650 / 0x651 (bit 23), or 0x652 for
  class 0x11 without a paired left weapon, then `WS_ShotEffects`. An idle gun
  stops its loop sound (fx +0x60 with +0x94 bits 0 and 3). The player's reserve
  is kept at stats +0x30 with the cheats (or debug +0x31C). On the ground, a
  gun with ammo glows (0x1589-0x158D, 0x159E). An inactive gun (bit 2) stops
  glow and loop sound, and a player's gun is refilled. Last, the player's gun
  counts fx +0xA4 up and clears +0x96 from 15 on (not while debug +0x314).
- **observed** Bullet flight `0x0003071E` (`WS_BulletFlight`). First frame: in
  focus mode (player AI +0x5D5 bit 0) or with gamepointers flag 0x400, unless
  bullet +0x8C bit 11, it calls `0x0015ED61`. A local "bulletAttractor" list
  (C++ constructor/destructor, mapped in `config/symbols.d/WeaponScript.tsv`)
  is filled from the bullet's zone and the zone at the end of its range
  (`0x0002C701`). If an attractor is found (`0x0002C273`), the bullet turns to
  it: forward = (-dx, dy, -dz) of the normalized direction (`0 - x`, so
  `+0.0`), side = d x up, up = d x side. Outside focus mode it attaches the
  trail effects info +0x30 / +0x32 (bone 10). Later frames: the sound follows;
  focus mode drops the trails. Every frame: flags88 bit 1, then CSX3Player's
  SlowActor (only while player +0x7B is 0), TurnActorToPoint7C (info +0x60
  bits 2-3), DeflectActor and StopActorNear8C. The bullet moves by the speed
  (+0x14); the following effects +0x08 / +0x0C move with it. Past its range
  (x87 `age * speed > (u32)range`) it is removed. A hit (`0x000B3285`; near or
  far sound by `speed * 1.1` or info +0x68's +0x10) on an actor (+0x400) deals
  damage[1] (player) or damage[2] minus `(age + 1) * speed * info +0x64`, at
  least info +0x62. The damage is zero with the bullet's brain flag 14. It is
  scaled by `1 - stat 4` of the victim and the shooter's stat 2 (15% when
  `0x0009C298` says so), written into the victim's AI +0x868..+0x874, applied
  with `Hit_0002746D`, with a rumble (GrenadeStats record 38) for the player
  and the body-hit effects. Exceptions: deflecting victims (agent +0x330 bit 14
  with +0x324 & 0x1010 or +0x98 == 3) turn with effect 0xCE5; immune victims
  have AI +0x294 == 0. Class 0xB2 / 0xB7 victims spark (0x387-0x389) at the
  info's start + 100 up, from a copy of the bullet's matrix whose translation
  is that point. With flags88 bit 9 the bullet alerts actors within 500 units
  (`0x0008D61F(shooter, 8)`), hits the scenery (`0x00030487`, not for info
  +0x60 bit 6), ends its effects and spawns an impact (10, damage[1]).
  Otherwise it stays at +0xE4. Info +0x60 bit 2 bullets live 300 frames and
  call `0x0015EAAA`, as do removed ones.
- **observed** `0x002EB72C` is never written (its only reference is this read):
  bullets pushing background objects (`0x00103D7E`) and breaking them
  (`0x000C3260`, `0x0002AD5F`, anim 2; health -= a quarter of an x87-computed
  falloff damage) is dead code in this build (hypothesis: a debug switch).
- **observed** Original slip: the second following effect (+0x0C) is moved
  only when the first (+0x08) exists, because the code tests +0x08 twice.
- **observed** Mounted gun `0x00037354` (16-byte locals; name a hypothesis).
  Each frame the gun actor uses turret camera 12's frame (`CTurretCam` +0xA5;
  its translation +0xD5 is the position) and restores its own matrix and
  position at the end. First frame: health 20000, the actor's script in var1
  (`Script_GetActorScript`), weapon record 7, muzzle (0, -25, 80), shot type
  0xB9, effects. Heat (var2) rises by a quarter frame per frame while the barrel
  is spun up (camera +0x100 >= +0x10C); at 30 it starts a 120-frame lock
  (+0x104, sounds 0x4C8 / 0x4D7). Otherwise it falls, never below stats +0x34.
  The player's gun shows the spin in its red colour (+0x1B4), switches the
  music mix by the actor's section (var3, `0x0002A829`; checkpoint mix table
  `0x0030ACB0`) and rumbles (`s_mountedGunRumble` `0x002CDB80` = {5, 15, 1,
  1.0}). A firing gun (+0xA0 bits 18/24) without lock-out fires type 0xB9 from
  the transformed muzzle. The spin loop 0x1A28 follows camera +0xF4 (volume
  /128, pitch `0x000E3853(volume - 0.5)`); 0x1A29 / 0x1A2A mark firing
  start / stop. `WS_CameraEvent` (`0x0003029A`) is that loop's sound callback:
  it clears camera +0x118, the handle.
- **observed** Original slips in the mounted gun: shot sounds 2/3 copy the
  player's sounds 0/1 of record 7, and the others' sound delay copies the
  player's (+0x6E twice).
- **inferred** Signatures from these callers: `WS_WeaponShot` takes 7
  arguments (4 read), `WS_WeaponSoundPos` 5 (the turret passes 1, the gun
  script 0), `WS_WeaponReload` 3, and `WS_BodyHitEffects` / `WS_BulletImpact`
  5. Their 4th parameter is the bullet info (`+0x3C` = `start`), not a hit
  record. The declarations now say so; the unread parameters are unnamed.

## Status

All 151 functions VALIDATED (with the 61 script thunks, 36 melee runners and
8 gun runners), including (added, second agent) the gun script `0x0003175A`
(800 seeds), the bullet flight `0x0003071E` (1,200 seeds), the charge gun
runner `0x000365CA` (1,000 seeds) and the mounted gun `0x00037354` (800
seeds). For each of the four, deliberate mutants fail (`--no-record`); the
survivors are equivalent or unobservable (see Harness notes).
