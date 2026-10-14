# AnimEd Skeleton.cpp (`0x00067607`– , in progress)

Source: `src/AnimEd/Skeleton.cpp`, `Skeleton.h`. Kinds as in `docs/FINDINGS.md`.
Reconstructed in address order; every function below `0x00077B79` is
VALIDATED (mutation-checked) unless noted. The file is large (it runs to
about `0x00082090`); the rest is still open.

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
  `0x00285850`/`0x00285890`/`0x002858B0`, the face bone names `0x002D0644`.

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
