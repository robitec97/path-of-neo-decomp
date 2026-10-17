# Matrix\Shared\ActorSystem\SX2AnimPlayerCallback.cpp (`0x000B65AB`-`0x000BB49F`)

Source: `src/Matrix/Shared/ActorSystem/SX2AnimPlayerCallback.cpp` / `.h`. Config rows:
`config/{callee_types,names.manual,not_functions}.d/SX2AnimPlayerCallback.tsv`. Kinds as in
`docs/FINDINGS.md`.

## Status

12/12 VALIDATED: `0x000B65AB` (the 17.7 KB message handler, 18432 seeds), `0x000BADBB`, `0x000BAED0`,
`0x000BAF00`, `0x000BB020`, `0x000BB050`, `0x000BB180`, `0x000BB200`, `0x000BB230`, `0x000BB2B0`,
`0x000BB300`, `0x000BB380`. `0x000BB35C` is a jump table.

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
- The handler's test runs one command per seed (weighted list, sub-commands in bits 8-15) on one
  object graph (AI 0x41000000 with actor 0x43000000, other AIs 0x411-0x413xxxxx, items 0x47000000 /
  0x47100000, zone 0x46000000 with five triggers and their planes, tables, game pointers ...) whose
  fields take several values per seed. Page 0 is poked into a sane AI / actor so that a NULL AI (0x1D)
  or a NULL actor (the -1 attacker ids) still leads to defined memory.
- The AI's own handler pointer (+0x5F0) is a test address (0x7C500000): with 0x000B65AB itself the
  original would run its own body recursively while the reconstruction's call is a stub.
- clang drops NULL tests after a dereference of the same pointer (0x09's item, 0x11's right-hand
  item, 0x1E's params); empty `asm` statements keep them. 0x1E's rumble length (2 x damage) wraps around
  (the original's `lea`).
- Float fields take "awkward" values (0.1, pi, -123.456, 999, ...) so that sums and products round;
  the trigger planes get unit-axis / 0.6-0.8 normals and offsets around the tests' limits.
- Mutation checks (`--no-record`, on the seeds of the command concerned): wrong flag constants,
  swapped sound / hand / blend arguments, a dropped float compare, `-a` for `0 - a`, re-associated
  sums (0xF1; 0x47's direction transform), truncation changes and the small functions' mutants all
  fail. Since 2026-10-17 (fixture `limits`) also: trigger test 6's limit moved by 10 (160 -> 150; 15 of
  the 784 test-6 seeds fail), 0x47's offset transform re-associated (`A + (B + C)`: 32 of 542 0x47
  seeds, `(A + C) + B`: 39) and 0x26's heading subtraction done in SSE on the rounded heading (16 of
  210). The fixture gives each trigger one of three plane blocks (the shared one, a unit x normal with
  k = -(p1.d + p0.d) 145-165 at 0x46400000, a 1/32 x normal with k / 1024 = 155 or 160 at
  0x46400100), so test 6's r lands between 150 and 160 and on 160; more seeds reach a trigger test
  (four more 6 in params[1], more trigger ids, fewer counts <= 0, Ms_TestBit 3/4 true); 0x47 gets
  non-exact offsets through a NULL params pointer (page 0 +4..+0xC; block 0x42000000 shares them with
  integer parameters) and body points that keep the result (0x41000754.., 0x42F77844 for the NULL
  pointer's index 0x29F414), and 24 more command-list entries (appended: Python's rejection sampling
  leaves every other seed's command unchanged); the heading stub (0x000680A4) also returns values with
  more precision than a float.
- **observed** Equivalent mutant (no input can fail it): 0x26's `t.x - ai.x` (`fld` / `fsub` at
  precision control 53 bits, stored as a float) done with `subss`. For float operands rounding the
  exact difference to 53 bits and then to 24 equals rounding it once (double rounding through
  >= 2p + 1 = 49 bits is innocuous for + and -); in Unicorn 0 of 192,607 random pairs and of all NaN /
  inf / denormal pairs differ. On a real CPU only two NaN operands would differ (SSE returns the first,
  x87 the one with the larger significand), but Unicorn (QEMU softfloat) applies the x87 rule to SSE
  as well, so the harness cannot show it.

## Addition: PARTIALs of other files (this pass)

- `Actor_Free` `0x000B4160` (SX2Actor.cpp): VALIDATED. The held-item loop (`0x000B42D1`) runs with an
  item in +0x3EC; the recursive Actor_Free(item) (the reconstruction calls its own copy) unlinks it
  through Actor_SetOwner, whose stub clears the owner's +0x3EC (`out=0x000ABDDA:*0x400003EC:0`);
  `0x000B4493` is excluded with `dead=` (the same aiheader slot +0x1F0 was cleared 0x33 bytes
  earlier; only NULL is stored in between). The other aiheader's record count (+0xDC) is bounded,
  which also removes the earlier timeouts.
- `Bullet_HitActors` `0x000B3285` (SX2Actor.cpp): VALIDATED. The missing `+= 360` (`0x000B3AE6`) needs
  a heading difference below -360 (stubs of Vec2::HeadingDegreesUnit now include -300 / 300); the
  hit-direction quadrants are reached by only a few seeds, so the hit actors carry flag 0x20000 more
  often, the stub list repeats 0 / 180 and the test runs 6144 seeds.
- `SX3PostFX_Fan` `0x000A9A25` (SX3PostFX.cpp): the unsigned-to-float fix-up of `segments`
  (`0x000A9AD9`) is reached with segments 0xCCCCCCD0 and rings 0 (the sine table count
  segments + segments / 4 wraps to 4). The fix-up of `rings` (`0x000A9B4D`) needs rings >= 2^31, i.e.
  2^31 iterations of the ring loop: beyond the harness's 2,000,000-instruction limit (resolved
  2026-10-17 with `guard=`, see SX3PostFX.md).
