## CharacterScripts.cpp (descriptive name), `0x0001F0AE`–`0x00023599`

- **observed** No `__FILE__` string. The code lies between the Lobby Fight
  Demo level script and MainScript.cpp; its .rdata (`0x0027F0D0`–`0x0027F1A7`:
  "Error!! Fight AI Has no base!!!", the "ActorLocalVar" allocation name,
  "%s Section: ...", "Neo") lies between the Lobby Fight Demo's and
  MainScript.cpp's, which opens with the per-TU FLT_EPSILON / FLT_MAX / pi
  triple at `0x0027F1A8`. This TU has no triple of its own, so it may be one
  TU with the preceding level script (hypothesis; the split here follows the
  coordinator's range).
- **observed** These are per-character scripts, not a level script.
  ScriptSetup.cpp's `0x00027565` stores the creators (64-byte functions
  `0x00021688`–`0x00021E08`, `0x0002355A`) in the character records
  (GamePointers `+0x154`, 100-byte records, `+0x24`). A creator allocates the
  actor's "ActorLocalVar" (actor `+0x164`; 8, 0xC or 0x2C bytes here, 0x10 /
  0x14 in MainScript.cpp) on first use and runs the character script on it
  (thiscall, (game, actor)). The script keeps the level script state's `+0x1C`
  / `+0x20` (update / callback) in the ActorLocalVar between frames.
- **observed** First frame (actor `+0x94 == 0`): brain set-up (behaviour
  `+0xB8`, which MainScript.cpp's actor script getter `0x000245C3` receives
  as its id) and the callback from the getter. Later frames run the common
  character update `0x000220E1` and the callback; Neo's script (`0x000234C2`)
  runs the player update `0x000233DC` instead. `0x000226C0` is the init of
  level 1.7 (called by MainScript.cpp's init dispatcher).
- **observed** Original quirks kept: `0x0001F145` tests the same thing in
  three separate ifs; `0x00020A9C` / `0x00021140` fetch the getter's callback
  but never call it; `0x0002109C` also runs the update on the first frame;
  `0x0001FAB7` calls a 4-argument helper that the linker folded into the empty
  function `0x000187A3`; `0x000227F5` is called with an extra 4th argument
  (g_pPlayer); `0x000220E1` tests the AI pointer for NULL after dereferencing
  it (kept with an empty asm barrier, `CS_OPAQUE`); `0x00021F79` calls its
  debug hook only on the normal-animation path.
- **observed** Template instances placed here (first users in link order):
  NP3New<CNP3> `0x00022B83`, NP3New<CNP3MixMan> `0x00022C31`, the CNP3 /
  CNP3MixMan vector deleting destructors `0x00022CDF` / `0x00022D2D`,
  CSingleton<CNP3>::create `0x00022E10`, CSingleton<CNP3MixMan>::create
  `0x00022E2B`; also Vec2_Length `0x000226E1`, Vec2::Normalize `0x00022716`
  and FloatNearlyEqual `0x00022D7B` (called from other files).
- **reconstruction** `src/unknown/CharacterScripts.cpp`, 96 functions, all
  VALIDATED. Shared views in `src/unknown/LevelScript.h` (fields added
  additively, see ScriptSetup.md). Config: `callee_types.d`,
  `symbols.d` (CNP3 / CNP3MixMan constructors and destructors),
  `names.manual.d` (`CharacterScripts.tsv`).
