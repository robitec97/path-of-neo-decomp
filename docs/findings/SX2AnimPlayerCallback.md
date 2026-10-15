# Matrix\Shared\ActorSystem\SX2AnimPlayerCallback.cpp (`0x000B65AB`-`0x000BB49F`)

Source: `src/Matrix/Shared/ActorSystem/SX2AnimPlayerCallback.cpp` / `.h`. Config rows:
`config/{callee_types,names.manual,not_functions}.d/SX2AnimPlayerCallback.tsv`. Kinds as in
`docs/FINDINGS.md`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\Matrix\Shared\ActorSystem\SX2AnimPlayerCallback.cpp" (`0x002893FC`)
  is used by the two `new SX2LevitateLaunchController` of `0x000B65AB` (lines 0x1309 / 0x135D). The
  file's `.rdata` is its FLT_EPSILON / FLT_MAX / pi triple (`0x002893F0`), the path and
  "weaponinterpolation went slightly wrong, but recovered" (`0x0028943C`, also `0x000B65AB`); SX3Critters'
  "Levels\%s%s" follows. SX2Actor.cpp ends with `0x000B64FA`; SX3Critters.cpp starts at `0x000BB4A0`.
- **inferred** `0x000BADBB`-`0x000BB380` carry no file name. They are kept in this file: their `.bss`
  (`0x00307130`, 32 attachment records) follows SX2Actor.cpp's last `.bss` word (`0x00307128`) and their
  `.data` (hardpoint groups `0x002D4B40`-`0x002D4C4F`) follows SX2Actor.cpp's `.data` (`0x002D4B10`-
  `0x002D4B20`) with nothing of another file between. `0x000BAED0` (a Vec3 + w setter returning this,
  used only by SG_Shader_Skeleton.cpp) is an inline header function this file emitted out of line.
- **observed** `sub_000BB35C` is the jump table of `0x000BB300` (`not_functions.d`).

## The actor's message handler `0x000B65AB`

- **observed** Stored as the AI's message handler (+0x5F0) by Actor_Create (`0x000B1110`); called
  as `handler(cmd, ai, params)` by script, RIM, physics and AI code. `cmd & 0xFF` selects one of
  121 cases (byte index table `0x000BACBE`, 122 targets `0x000BAAD6`); everything else goes to
  SkAI_ScriptCommand (`0x00077B79`, AnimEd), the animation scripts' own handler. Bits 8-15 select a
  sound (0xF9, 0xFA), bark (0xFC), player flag (0x94, 0xCD); bits 8-11 a chain member (0x67).
- **observed** Results come back in ST0: 1 / 0 for tests, values (health 0x1F, health percent
  0x4D, headings 0x26 / 0xB9), and for 0x27 / 0x91 a pointer's bits loaded with `fld dword`.
- **observed** Groups of commands (names are descriptive):
  - weapons: 0x01 held items follow their hold records on the bone matrices passed in `params`
    (blending position and rotation (Slerp) from the previous record; "weaponinterpolation went
    slightly wrong" when the previous record is missing); 0x06 / 0x07 find / pick up items
    (Actor_FindPickup ranges 100 / 150); 0x09 drop (flag 0x40000000, moving the left clip into an
    empty right one); 0x11 fire (kept items 0x1E use their own handler, grenades 0x13 play action
    0x65B / 0x1396, two 0x2D weapons fire twice, hands alternate through actor +0x475); 0x12 stop
    firing; 0x23 / 0x24 drop locks / re-hold; 0x55 / 0x5B / 0x5D take a chain member's item;
    0x56 hold record by kind; 0x81-0x87 category tests; 0x9A-0x9D, 0xD8, 0x2D, 0xF7 item flags;
    0xE9 / 0xFD particle and ribbon effects on the held weapon.
  - damage: 0x1E hurt by params[0] (rumble at debug mode 3, debug "no damage" switches, health
    cap at the FightAI's +0x28, revive for < 0), falling through to death (0x64: player revives
    with flag 0x24, death RIMs 0xEB7DB6A8 / 0x9A120FCC (type 0x5C) / 0x8DA63A35, view fade through
    the handler's own 0x1D, kill credit by entity id); 0x54 hurts without the rumble; 0x67 / 0xE0 /
    0xE4 hits through SkAI_MoveDamage / SkAI_TakeHit; 0x30 / 0xE1-0xE3 "would this move kill".
  - focus: 0x18, 0x25 (18), 0x35, 0x52 (params[0] / 100), 0x73 (50 / 30 by player flags 0xE / 0xD),
    0xE5 (a move's cost).
  - triggers: 0x28 tests the RIM trigger with id params[0] by test params[1] (17 tests against the
    trigger's planes, from the AI's position or its actor's trace point; unknown tests pass);
    0x2A finds a trigger by id (also inside grouping triggers).
  - levitation: 0xF1 creates the launch controller (with remembered bodies or a region in front of
    the AI) and starts it; 0xF3 launches at the player's aim point, the AI's target or 1000 units
    ahead.
  - sounds: 0xF9 weapon sounds ("WeaponSoundsV7.bin", `0x003069D0`) of the right-hand weapon's
    stats index (0x2E without one); 0xFA body impact sounds ("BodyImpactSounds2.bin", `0x0030BF78`)
    and hit effects.
  - others: headings (0x26, 0xB8, 0xB9), points (0x27, 0x91), debug flight (0xB, 0x63), view fade
    (0x1D), RIMs (0xF6, 0xFB), corridor slots (0x8B / 0x8C), melee (0xD6 / 0xD7), path nodes
    (0xDD-0xDF), FightCom slots (0xF5), ripples (0x50), background impulses (0x47), ragdoll (0x95).

## Original quirks (reproduced)

- **observed** A local (`[ebp-0x50]`) is set to 0 at entry and only tested in the death path: the
  clamp to 1000-2500 and the recursive message 0x52 to the chain parent / +0x650 (`0x000B913F`-
  `0x000B919A`) can never run (`dead=` in the test).
- **observed** 0x31 / 0x42 compare the item handler's result with 0 and return 0 either way.
- **observed** 0x36 reads the aiheader's +0x1B4 even when the aiheader is NULL.
- **observed** 0x09 reads the left item's clip when only the right item is tested for NULL.
- **observed** 0x2A with a negative trigger count stores the zone's trigger list itself.
- **observed** 0xFA reads a NULL record's sounds when no "BodyImpactSounds" record matches.
- **observed** 0x11's "both weapons of type 0x2D" fires twice, setting the last-shot frame back
  by one in between.

## Attachments `0x000BAF00`-`0x000BB380`

- **observed** 32 records of 0x54 bytes at `0x00307130`: flags (1 keep the object's sector flags,
  2 keep its own position), hardpoint, background object, actor, offset matrix, active, use-offset.
  RimBg_AttachToActorPart / RimBg_AttachToHeldPart attach (`0x000BB380`, the first free record or
  record 0) and detach (`0x000BB230`); Render_DrawWorld updates them (`0x000BB020` / `0x000BAF00`);
  SkAI_Destruct releases an actor's (`0x000BB050`), Actor_Free drops them (`0x000BB180`), Weapon_Fire
  moves them to the projectile (`0x000BB200`).
- **observed** `0x000BB2B0` / `0x000BB300`: six hardpoint ("BRP") groups for critter flocks
  (SX3CritterFlock::SetTargetBRPGroup), lists of 11 ending with -1 and of 7, each followed by its
  length; in `.data` in the order 0, 1, 3, 2, 4, 5.

## Harness notes

- /GL kept registers across calls to tiny SX2Actor.cpp helpers (ECX over Actor_GetHeldRight /
  Actor_HeldRight / Actor_HeldRightGone / Actor_HeldLeftGone, EDX over Actor_GetHeldLeft); the test
  executes them (stubs clobber ECX / EDX).
- Bytes pushed in dwords with stale upper bytes (Actor_PickUp, CreateRegion, AddBodiesInSphere)
  are typed in `config/callee_types.d/SX2AnimPlayerCallback.tsv`.
