# Path routines (`PathRoutines.cpp`), `0x0002D387`–`0x0002DFF9`

Source: `src/unknown/PathRoutines.cpp`. Kinds as in `docs/FINDINGS.md`.
30 functions (3,187 bytes), all VALIDATED.

## Translation unit

- **observed** Each translation unit's `.rdata` here opens with its own
  FLT_EPSILON / FLT_MAX / pi triple (`00000034 ffff7f7f db0f4940`):
  `0x0027F1A8` (the MainScript.cpp unit, whose first string "atmanWeaponInfo" is
  used by `0x0002359A`), `0x0028261C` (this file: 3.0f at `0x00282628`, first
  used by `0x0002D57C`, then the two kill-trigger messages) and `0x002826BC`
  (WeaponScript.cpp: 1/6 at `0x002826C8`, first used by `0x0002E154`).
- **observed** The last MainScript.cpp string, "playHitReax(): ..." (`0x002825D8`),
  is used by `0x0002D2A3`, which ends at `0x0002D386`. `0x0002DFFA`–`0x0002E153`
  are helpers called only by WeaponScript.cpp and other files, so this file ends
  at `0x0002DFF9`. Its only `.bss` word is `0x002EB70C` (routine 6's counter).
- **inferred** MainScript.cpp starts at `0x0002359A` (not at `0x00026F80`, the
  first `__FILE__` use), in the range before this one.
- **hypothesis** `0x0002D387` belongs here: it is the trigger code's "interact"
  call made right next to the path-routine dispatch (`0x000ACEC0`), but nothing
  in the bytes separates it from the end of MainScript.cpp. The file name
  follows the "PathRoutineList" table; directory unknown (`Matrix\Scripts`
  likely, as for its neighbours).

## The routine table

- **observed** MainScript.cpp's level setup (`0x00027565`) allocates
  gamepointers `+0x1A4` ("PathRoutineList") and fills 19 entries, counting in
  `+0x1A0`: 0 `0x2D3F5`, 1 `0x2D984`, 2 `0x2D9AB`, 3 `0x2D9D2`, 4 `0x2D430`,
  5 `0x2D45E`, 6 `0x2DABC`, 7 `0x2DA47`, 8 `0x2D9F9`, 9 `0x2DA20`, 10 `0x2DB33`,
  11 `0x00023ECD` (an empty function), 12 `0x2DBFE`, 13 `0x2DC3B`, 14 `0x2DA6E`,
  15 `0x2DA95`, 16 `0x2DC69`, 17 `0x2DDAD`, 18 `0x2DEB2`.
- **observed** The trigger test (`0x000ACEC0`) calls entry `trigger+0x66 - 1`
  as `routine(gamepointers, actor, trigger)` when the trigger fired (`+0x30` bit
  0x40), `+0x32` bit 0x40 is set and the index is within the count.
- **observed** Every routine first calls `0x0002D397`: actor non-NULL, byte
  `+0xA3` bit 3, trigger `+0x30` bit 0x40. Callers keep ECX/EDX (actor,
  trigger) across that call (/GL register knowledge), so their tests execute it.
- **observed** Ghidra missed routines 7, 9, 14 and 15 (reached only through the
  table); their bodies are in `config/function_overrides.d/PathRoutines.tsv`.

## What the routines do

- **observed** 0/4/5: set actor `+0xA2` bit 4 and agent request bit 4
  (`brain+0x5C -> +0x328`; the brain's `+0x27C` keeps the first trigger that
  asked): the player only / anyone / non-players.
- **observed** Door routines (1–3, 14 = kinds 0, 1, 2, 3): non-players request
  bit 1; unless the trigger's first door record (`zone+0x68`, 0x90 bytes,
  indexed by `*trigger+0x7C`) has `+0x52` bit 2, an actor already in a door
  animation opens the doors (`0x000C6460`, speed 3 / 2 / 1) and plays door
  sound 0 (1 for the "kick" animations) when the animation state's `+0x44`
  bit 1 is set; otherwise, with actor `+0xA1` bit 4, it starts the kind's
  animation. 8, 9, 15 (kinds 0, 1, 3) do the same for the player facing the
  trigger (`0x0002BB4C`, dot ≥ 0.8) with door sound 3 and no door opening.
  7: animation 0x39FC with request 2 when facing, request 0x20 for a
  non-player that is not.
- **observed** 6: every fifth call (a global counter, `% 5` signed) hurts the
  actor's AI by 1000 (actor type 0x5C) or 20, damage type `0x002D0668`.
- **observed** 10 (debug setting `+0x150`): a fired trigger with flag 2 (flag
  0x2000: the player only; actor `+0x88` bit 0 excludes) sets actor
  `+0x4C8` bit 5 and the actor's matrix (at `+0`) to identity with `m[5] = -1`,
  `m[13] = 2 * height` (link `+0x60 -> +0x34`, else trigger `+0x3C`), and calls
  `0x000C32C0(1, actor)` for the player; otherwise the bit is cleared and the
  player calls `0x000C32C0(0, 0)`. **hypothesis**: an upside-down (ceiling)
  view.
- **observed** 12: player `+0xA0` bit 6 becomes bit 7; 13 clears both.
- **observed** 16/17/18: kill triggers (anyone / non-players / the player), the
  same sequence as RIM AI's Kill (`0x0011B8AC`); the player is refused while a
  NIM script runs (`0x0030F780`). 18 adds the death script (`AddActorRim`,
  hash `0xEB7DB6A8`) after `HandleCharacterDeath`, 16 before it.
- **observed** Quirk: routine 10's "clear" path writes actor `+0x4C8` even when
  the actor is NULL (only reachable with a NULL actor, which the trigger code
  never passes).

## Test design

Fixtures build the actor (`0x40100100`), its AI, animation state and
animation, the zone's door records and the trigger's door list. Predicates
return `u8` (callers test the byte; a stubbed predicate returning e.g. 0xFF
must give door sound 1). Mutations checked (all fail): a missing animation id,
request bit, `% 5`, the height factor, the health store, an animation id, the
actor flag mask, the `m_7A` test.
