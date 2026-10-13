# Weapon code before SXCamera.cpp (`0x0004968E`–`0x0004B22A`)

Source: `src/unknown/WeaponStats.cpp`, `WeaponStats.h` (file name descriptive).
Kinds as in `docs/FINDINGS.md`.

## Translation unit

- **observed** 28 functions (7,069 bytes) from `0x0004968E` up to SXCamera.cpp,
  whose first function `0x0004B22B` (constructor allocating "CFightingCam" /
  "CCamBlender" with `__FILE__` SXCamera.cpp) directly follows `Weapon_Fire`'s
  `ret` at `0x0004B22A`. No `__FILE__` string names this file. Its `.rdata`
  ("WEAPON NOT FOUND! STATS DEFAULT TO PISTOL!!", "RibbonFX", "bulletFX") lies
  between CSX3Ticker's strings and SXCamera.cpp's; between the two TUs sit three
  unreferenced floats (`0x00284B50`: FLT_EPSILON, FLT_MAX, pi).
- **inferred** A separate TU from CSX3Ticker (no shared data or callers; all
  functions are about weapons/projectiles). **hypothesis** a
  `Matrix\Shared\General\SX3W…cpp` file by the alphabetical link order of that
  directory (SX3Ticker < it < SXCamera).
- **observed** `0x0004AE43` (acos of x clamped to [-1, 1]) has the same body as
  `0x00023F1D` and is called from 7 functions in other files (`0x00068E26`,
  `0x0006FE57`, `0x00070144`, `0x000729EE`, `0x00072E21`, `0x001075F7`,
  `0x00108143`). **hypothesis** a header function emitted out of line, placed
  with this TU; reconstructed here because it is in the range.

- **observed** `analysis/functions/code_gaps.json` lists `0x00049717`,
  `0x0004979B` and `0x0004ADC5` as "new-function" gaps; they are the switch
  tables (dword targets + byte index table) of `0x000496F5`, `0x00049764` and
  `0x00049EA1` (`jmp [eax*4 + 0x4ADC5]` at `0x0004A659`), not code.

## Data

- **observed** `0x002EB710` = table loaded from `common\misc\GrenadeStats6.bin`,
  `0x002EB714` = table loaded from `common\misc\WeaponStats16.bin` (both by
  `0x0003FD5F`). Records are 0x90 and 0xF4 bytes. Records 0–3 / 10–13 belong
  to the four grenade types (8, 0x10, 0xF, 0xB1); the other weapons use records
  up to 37 / 50. Weapon record 0 is the "pistol" default.
- **observed** Per actor: `+0x438` "bulletFX" (0x74 bytes: `+0x68` weapon
  record, `+0x6C` grenade record, `+0x70` "RibbonFX" 0xE14 bytes), `+0x43C`
  "weaponFX" (0x17C bytes, allocated by `0x000AC2A9`: `+0x9C` s16 ammo,
  `+0x9E` s16, `+0x128`/`+0x12C` the two records, `+0x130` ribbon template),
  `+0x144` class description (`+0x28` category, `+0x2C` type), `+0x3F8` the
  shooter of a projectile, `+0x41C`/`+0x420` two held weapons, `+0x440`
  inventory. SX3Player.h calls `+0x438` "SX2ActorMove" and its `+0x68->+0x48`
  a source: that is the projectile's weapon stats record (CSX3Player deflects
  projectiles).

## Behaviour

- **observed** `Weapon_SetupStats` (`0x00049EA1`, 3,876 bytes, a switch over
  ~60 types): for a weapon type returns its class through the third argument
  (values 4–0x2A; 0x25 for no weapon; never non-NULL in the two callers), else
  its projectile type through the second (-1: none), else stores its two
  records into weaponFX (weapon record only for the melee-like types). Unknown
  types RIMTRACE "WEAPON NOT FOUND! STATS DEFAULT TO PISTOL!!" and get class 4,
  no projectile, weapon record 0. The per-type values were tabulated by running
  the original in Unicorn for types -2..0x21F (all three output modes); the
  switch in the source is that table.
  Some types share stats (0xCA/0xE2, 0x7E/0x10A/0x1B0, 0x6/0x171/0x1AE,
  0x2A/0x170/0x1AD, 0x9/0x1AC).
- **observed** The type tests form consistent groups: "pistols"
  (`0x0004980A`, class 4 mostly) fire exactly the "pistol bullets"
  (`0x000496F5`); "guns" (`0x00049856`) fire "bullets" (`0x00049764`);
  "throwables" (`0x0004994A`) throw "grenades" (`0x000496D5`); weapons with no
  projectile and no grenade record are tested by `0x00049901` ("melee").
  Group names are **hypotheses**.
- **observed** `Weapon_Fire` (`0x0004AE80`, only caller `0x00022992`):
  spawns the projectile (`0x000B2155`) with owner = shooter, allocates its
  bulletFX if missing, copies the weapon's records (or the grenade's), sets up
  a RibbonFX (copied from the weapon's template, or 0x25/0x24/0x17BC for
  bullets), tells the brain about grenades (`0x0008368A`), then decrements the
  ammo: the player always unless debugsettings `+0xB0` or bit 0 of
  gamepointers `+0x1D0`; other shooters spend throwables and type 0xE8 only
  while brain `+0x188` is set. An emptied weapon (except the player's 0xB0) is
  marked (`+0x94 = -1`, `+0x98 = -1.0f`), removed from the inventory and
  dropped. Without a projectile type, a shooter whose brain allows it (bit 13
  of faction `+0x324`) throws grenade `0x00049A16(brain+0x328)`; the `== -1`
  test after it can never be true.
- **observed** `Actor_EquipFromInventory` (`0x00049CFC`) returns true at once
  when both hands are busy; otherwise it takes the first of inventory items
  0–2 (not the right-hand weapon) of the wanted type (0 = any), or else the
  last such item, if `Actor_CanEquip` agrees.

## Compiler observations

- **observed** /GL register knowledge: callers keep values in ECX/EDX across
  calls to the small type tests, which use only EAX (`0x0004996A` keeps the
  argument in ECX; `0x00049A99`, `0x00049BDA`, `0x00049DAC` keep the actor in
  EDX; `0x0004AE80` relies on EDX = 0 after `0x00049764`). Stubs clobber EDX,
  so these tests `execute` the pure callees (as realistic anyway).
- **observed** `0x00049CFC` passes a bool local through a 4-byte slot whose
  upper bytes are the caller's ECX (prologue `push ecx`); `0x000B4F02` reads
  only the byte, `0x000B59FB` not at all (`config/callee_types.d`).
- **observed** `0x00049B7E` tests `&player->m_target` (address of a member at
  +0x3E0) against NULL; clang folds such a test, an empty `asm` keeps it.
- **observed** `0x00049E2C` evaluates `!IsGun(..) & check` with `neg/sbb/not/and`
  (both operands always evaluated: `&`, not `&&`).

## Shared header changes

- `src/unknown/GamePointers.h`: `DebugSettings::m_0B0` and
  `GamePointers::m_1D0` (padding split, sizes unchanged). SX3Collide.cpp and
  SX3Player.cpp re-validated.

## Status

All 28 functions VALIDATED (100% coverage). Mutants rejected include: a
changed class/record in the stats switch, the no-weapon class, the
`&player->m_target` test removed, the "any type" break and the hand flag of
`Actor_EquipFromInventory`, `strict` inverted, `&&` for `&` in `0x00049E2C`,
rounding `Grenade_GetStat14` to float, the clock test `>= 1`, the ammo sum,
the acos clamp, and in `Weapon_Fire` the `-1` test, the AI ammo condition,
the pending-weapon test, the 0xB0 exception, the debug bit, the ribbon
constants/fields, `IsBullet(type, FALSE)` and the missing `weaponFX != NULL` test
(a seed with a weapon but no weaponFX makes the original read `[0x130]`).
