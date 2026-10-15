# AnimEd Skeleton.cpp (`0x00067607`–`0x00082090`)

Source: `src/AnimEd/Skeleton.cpp`, `Skeleton.h`. Kinds as in `docs/FINDINGS.md`.
Reconstructed in address order; every function of the file is VALIDATED
(mutation-checked) unless noted.

## Translation unit

- **observed** `Z:\M3\Code\AnimEd\Skeleton.cpp` (`.rdata` `0x00285A84`) is the
  `__FILE__` of the allocations (SkAI_InitSkeleton, Sk_NewDecompBlock,
  SkAI_StartAnim line 0x22DF "AP_ActionPlr", SkAI_Reinit lines 0xDC8/0xDCA,
  SkLib_Construct lines 0x478C/0x47A4).
- **inferred** The file starts at `0x00067607` (math helpers used only here)
  right after LipSync.cpp (`0x0006729D`–`0x00067606`).
- **observed** Data owned here: `g_skOrigin` `0x002FBB2C`, the decompression
  cache lists `0x002FBD9C`–`0x002FBDAF`, the recycled animation instances
  (same list head), sampler pointers `0x002FBDB4`/`0x002FBDB8`, the update
  nesting counter `0x002FBDC0`, the ragdoll shift `0x002FBDC8`, lip-sync
  tuning `0x002D0780`–`0x002D0793` and `0x002FBDD4`–`0x002FBDDF`, the head-look
  reference bone/flag `0x002D0794`/`0x002D0798`, the input direction tables
  `0x00285850`/`0x00285890`/`0x002858B0`, the face bone names `0x002D0644`,
  the counter-search tuning `0x002D06B0`/`0x002D079C`, the idle stamp
  `0x002D07A0`, the idle action instance `0x002FBB38` (0x224 bytes), the
  script command statics `0x002FBDE0`–`0x002FBDFF` (guard bits at
  `0x002FBDFC`), the switches `0x002FBE00`–`0x002FBE02`.
- **inferred** The file ends with SkAI_Update (`0x00080A50`–`0x00082090`).

## Layout notes (views in Skeleton.h, hypotheses where marked)

- **observed** The AI ("action player") is actor `+0x178`: placement rows at
  `+0x40` with the position at `+0x70`, anchor `+0x214`, animation list
  `+0x6D4` (first) / `+0x6D8` (last) / `+0x6DC` (count) linked through the
  instances' `+0x208`/`+0x20C`, chain links `+0x680` (next) / `+0x684`
  (parent), bone definitions `+0x6EC` (0x7C-byte records: `+0x48` position,
  `+0x54` rest rotation, `+0x78` rest quaternion, `+0x88` parent), skinning
  matrices `+0x7FC`, sound slots `+0x3EC` (u16 id/sub pairs, 8).
- **observed** Animation instances are 0x224 bytes ("AP_ActionPlr"): fades
  `+4..+0x20`, action `+0x34`, motion `+0x38` (`+0x1C` tracks), speed
  `+0x40`, flags `+0x44`/`+0x64`, blend `+0x48`/`+0x4C`/`+0x50`, frame
  `+0x54`/`+0x58`, cache entries from `+0x70`, turn `+0x214`.

## Quirks kept as in the original

- **observed** SkAnimInst_DecodeKeys: the `0xFE` (no keys) path releases the
  cache entry without incrementing the block's free count.
- **observed** SkAI_FindActorsInRange keeps the distances in a 3-entry local
  array; callers pass at most 3.
- **observed** SkLib_AddSkeleton with a file does not copy the name.
- **observed** SkAI_TakeHit's "was stunned" flag is always false.
- **observed** SkAI_Chain discards the faction check's result.
- **observed** Sk_FixupActions: the old-version default code is unreachable
  (`dead=` ranges with the proof in the source).
- **observed** Sk_FreeDecompLists would loop forever on a list head with a
  predecessor (excluded as dead code).
- **observed** SkAI_FindTarget compares the other AI's facing using
  `-180 - x` where SkAI_FindPoint uses `180 - x`.
- **observed** SkAI_EventStrike: when the attacker has no FightAI,
  SkAI_MoveDamage leaves `kind` unset and FightAI::AdaptToDamage receives a
  stale stack value (the test makes the stub write it).
- **observed** SkAI_BuildPose passes `lookAt`, the float returned (in ST0) by
  the AI's callback `+0x5F0` with event 0x27, as a `Vec3*` (bit cast), and
  compares it with 0 as an integer; Sk_AimBone's unused 6th argument receives
  a float.
- **observed** SkAI_UpdateSkeleton orthonormalizes `+0x7FC`'s first matrix
  once per bone (the pointer is not advanced).
- **observed** The parameter of SkAI_UpdateSkeleton compared with the bones'
  detail byte is an integer; its stack slot is then reused for a float.

- **observed** SkAI_ScriptCommand dispatches on `cmd & 0xFF` but compares the
  whole `cmd` with 0x3D, 0x37 and 0x3C (high bits change those commands'
  behaviour). Command 0x29/0x3D's box kinds 7/0x10 look for another box of
  the same group and never use the result. The statics at `0x002FBDE4` and
  `0x002FBDF0` are consumed (zeroed) by every placement / jump.
- **observed** SkAI_RunEvents' counter search (action 0x18) filters the
  actors found by the stick direction but tests the first entry every
  time; its third pass can only see entries without a hit frame (the code
  for the others is dead, `dead=` with the proof). Action 0x0E tests the
  target's +0x694 for less than 11 right after setting it to 11; action 0x0A
  tests the old phase for less than -10000 right after testing it for more
  (both `dead=`).
- **observed** SkAI_RunEvents, SkAI_Update and SkAI_BuildPose use the AI's
  callback (+0x5F0) result bits as a pointer for some events (0x91 here).
- **observed** SkAI_UpdateCrowd tests the length of +0x2C4 in its first pass
  but probes with +0x2D0 in both; the AI found is the one put into hit
  reaction 0x9DA. SkAI_Update copies only the x of +0x2C4 into +0x2D0.
- **observed** SkAI_Construct's third argument is unused.

## Cross-file notes

- **observed** `0x001F9E64` is CRT `acos` (fxch before fpatan, error record
  "acos" at `0x002E8130`); `0x001FA764` is `asin` (error record "asin").
  `config/symbols.d/WeaponStats.tsv` maps `_acos` to `0x001FA764` and
  `config/names.tsv` names it `acos`: both look swapped (not changed here).
- **observed** BuildBoneMatrices (`0x00057A47`) and ClothStep (`0x00057F17`,
  FightAI.cpp) are called with the AI's extra arguments.

## Harness notes

- Stub register clobbering: SkAI_BestVariant/FindKeyedRecord keep `edx`
  across the call to SkAI_ActionPriority (whole-program register use), so
  the tests execute the callee.
- Random arena fills make linked-list fixtures cycle; inconsistent list
  heads/tails make the code walk random memory (timeouts). Fixtures keep
  lists consistent (e.g. `poke=0x00000208:0`).
- NaN payload/sign differences are not detected by the float comparison
  ("relaxed"); x87 round trips and `x * -1` are still written as in the
  original (asm barriers).
- Sk_TypeCategory (`0x00069537`) keeps `ecx`/`edx`: SkAI_RunEvents relies on
  that (callback arguments), so its test executes it.
- The empty debug-draw stub `0x00023ECD` is called with 5 and with 9
  arguments (identical-code folding): two declarations reference it.
- AnimEdError is varargs: a test that passes one argument masks the
  second stack word (`argmask`).
- SkAI_RunEvents' fixture is generated (random event programs over fixed
  objects; `0x002FBE00` and the AI pointers poked); inconsistent random
  chain links (`+0x680`/`+0x684`) can loop forever, which shows as a few
  inconclusive timeouts.
- SkAI_RunEvents completed 2026-10-15 (was PARTIAL 99.78%, 11 timeouts).
  The spec holds eight generations of the generated fixture: a poke's random
  choice is seeded by its position (`make_value(kind, seed, 200 + index)`) and
  coverage is heavy-tailed (38 instructions were reached by one seed of 16384),
  so regenerating or removing a generation re-draws every seed and loses
  coverage. The additions therefore replace one element of a list by another
  (same length: only seeds that drew that element change) or append pokes at
  new positions, and were checked by re-running just the seeds whose inputs
  change, against per-seed coverage bitmaps of all 16384 seeds. Added: attacker
  O3 (`0x4B400000`, one of `+0x674`'s choices: no chain links, animation at
  frame 8 of a hit at frame 10 with hit angle -180) for the counter timing's
  ratio in (0, 1) (`0x0007D542`) and the block's angle below -180
  (`0x0007EBB5`); `+0x7F4` may be 10 (hit effect point 0xC, `0x0007D679`);
  FModF may return a negative remainder (phase below 0, `0x0007E57F`); ACT2's
  program calls an action more often (15 nested calls, `0x0007FBEB`);
  `out=` on SkAI_UpdateAnim may change the target `+0x660` (it runs the new
  animation's events; `0x0007F990`); program word 5's else markers became
  angles (action 0x64 took 1e15 as its turn and wrapped it forever: 5
  timeouts). Mutants in each of these places fail.
- Still inconclusive (6 seeds, timeouts alike in both builds): the target's
  chain parent `+0x684` is this AI while this AI has no chain child (action
  0x0E walks the parents forever; replacing that choice loses the consistent
  case `0x0007C0C0`), the second animation is the list head while its `+0x20C`
  names the first (the fade cap walks a self-loop; this seed is the only one
  reaching `0x0007E354`–`0x0007E360`, so that unlink store is covered but never
  compared), and a program that jumped into random memory.
- The pending harness change that gives each `out=` entry of one callee its
  own values (`tools_dev_harness/emu/differential.py`) re-draws the second and
  third outputs of `0x0006B3C7` and `0x000692AC` in this fixture; re-running
  the 392 seeds that call them under that copy still reaches every
  instruction (checked 2026-10-15), but re-validate when it lands.
- callee types added: `0x0006913B` (FModF, ST0), `0x0006DC70` (SkAI_Chain's
  flag is a byte; the event runner passes `(w >> 15) & 0xFFFFFF01`).
