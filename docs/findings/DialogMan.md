## Matrix\Shared\Dialog\DialogMan.cpp (`0x00148636`–`0x0014A137`, `src/Matrix/Shared/Dialog/`)

- **observed** Bounds: the CDialogTracker constructor follows LouieViewport.cpp;
  `.rdata` from the CDialogTracker vftable / "CDialogMan::registerCallback()"
  through a table of 67 voice file names (`0x002AA188`, also read by the
  resource manager `0x0014DD0F`) and the names themselves; `0x0014A138` starts
  the resource manager code. The instance is `0x0030FDE4` (0x264 bytes).
- **observed** Data: CustomLinesV2.bin (8-byte records: preset, priority),
  RepeatTimeouts.bin (137 u32 dialog timeouts; the file size must be 137 * 4),
  per-voice DefaultLines files (0x14-byte lines: voice, dialog id, priority,
  chance, a timer, maximum distance, three presets with weights; voice 0xFF
  ends a file). Weights of all zero become 34/33/33; weights not summing to
  100 are rescaled with unsigned divisions of the sign-extended values.
- **observed** Shouts (`shout`): a CDialogTracker (0x28 bytes, RTTI) at the head
  of an SUList (64 nodes, cannot grow); the sound engine plays the preset with
  `SoundCallback`, which (event 0) shows custom subtitles, starts the
  checkpoint's mix program and only lets an actor's line start when the
  listener is within 10 units (squared distance in hundredths <= 100); events
  2 / 7 / 9 pass states 1 / 2 / 3 to the game callback (+0x260). A finished
  shout is removed one frame later; the last custom shout restarts mix
  program 5. `shoutDefault` checks the dialog's repeat timer, the line's
  timer, distance and chance (line chance + caller's, clamped 0..100), stifles
  a lower-priority shout of the actor, then picks one of three presets by
  weight; the preset used last is marked by negating its weight and retried
  (as is a preset whose sound is not loaded) up to 8 attempts.
- **original quirk** A default line's timer (+4) is compared with its own sign
  (`movsx; shr 16`): `Update` never advances it, `shoutDefault` refuses lines
  whose timer has the top bit set, `resetDefaultRepeatTimeout` sets it to its
  sign. Dead increment excluded with `dead=` (limit is 0 or 0xFFFF).
- **original quirk** `loadLines` (from buffer) computes and drops the first
  weight's quotient; it rewrites a timer of 0xFFFF with 0xFFFF.
- **headers** `SU/SUList.h`: added `RemoveNode`, `RemoveAt`,
  `GetTotalCapacity`, `IsFull` (declarations + bodies only); SX3Player.cpp and
  Overlays.cpp re-validated. Tracker nodes use MSVC's vector new / vector
  deleting destructor (spelled out, `0x00148A25`).
- **harness** Calls of a function to itself run for real, so recursive
  failure messages (`resetDefaultRepeatTimeout(Global)`) cannot be reached
  and are excluded with `dead=` (the recursive call only fails when not set
  up, which the caller checked). Voice lists live in zero BSS (`0x00490000`) in
  tests that walk all 67 lists (lazily filled memory forms cycles).
  `GetFreeNode` grows through `shallow=` AddBlock / AllocNodes. `shoutDefault`
  needs 1536 seeds with biased inputs to reach every abs/negation.
- **complete** 52 functions + 2 compiler-generated deleting destructors
  (`0x001488A9`, `0x001498A4`, `config/generated_functions.d/DialogMan.tsv`)
  VALIDATED.
