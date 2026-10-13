## HUD and menu overlays (`Overlays.cpp`), `0x000F5DB3`–`0x000F9BBB`

- **observed** Bounds. One translation unit without a `__FILE__` string: the
  overlay classes' methods interleave in `.text`; their vftables, strings and
  tables form one run of `.rdata` (`0x0029E07C`–`0x0029EA13`: reticle curve
  ranges, focus-stage hook tables, then the CInteractOverlay vftable
  `0x0029E13C` ... CChoicePromptOverlay `0x0029E93C` with each class's strings
  around it), their RTTI type descriptors one run of `.data`
  (`0x002D5D88`–`0x002D5FB4`, with the statics `0x002D5EE8`/`0x002D5EEC`) and
  their statics one run of BSS (`0x0030B8F8`–`0x0030B9D7`). It starts after the
  WAD loader (BSS ends `0x0030B8F7`) and ends before `0x000F9BBC` (allocates
  "gooptrs"; the float constants and Havok `SX2BaseSystem.cpp` data follow
  "PendingPrompt" in `.rdata`). File name "Overlays.cpp" is a hypothesis.
- **boundary** CStartScreenManager (`0x000F89B4`–`0x000F89D7`) and everything up
  to `0x000F9BBB` lie in this file (its vftable `0x0029E918` sits between
  CStaticPromptOverlay's and CChoicePromptOverlay's), so the file runs about
  4.6 KB past `0x000F89C5`; the next file starts at `0x000F9BBC`.
- **observed** Classes (RTTI, all `: LouieFile`, size from the factory
  `0x0014501B` in `Louie\LouieManager.cpp`): CInteractOverlay 0x2C0 (file id
  0x91, hypothesis), CSubtitleOverlay 0x2D8, CHealthBarOverlay 0x2E0,
  CWeaponSelectorOverlay 0x2DC, CNPCHealthBarOverlay 0x2CC (file 0x54, six
  slots), CReticleOverlay 0x2FC, CFocusBarOverlay 0x2E0, FMVLouieFile 0x2C8,
  CFMVOverlay 0x2CC, CAnimedInputsOverlay 0x2C0, CPauseMenuOverlay 0x2C0,
  CPromptManager 0x2C0, CStaticPromptOverlay 0x2C0 (file 0x84),
  CStartScreenManager 0x2C0, CChoicePromptOverlay 0x3B0.
- **inferred** LouieFile's 8 virtual slots: 0 scalar deleting destructor,
  1 Update(pad) (`ret 4`; the pad is tested with `0x0003A84C`), 2 OnStart
  (called after the manager starts a file), 3 OnStop (BOOL: may stop),
  4 OnFinished (default restarts with flag 0x400 or deactivates; most HUD
  overlays restart themselves), 5 OnUpdateControllerConfig (named by its
  message), 6/7 used by FMVLouieFile ("fmvdone"/"fmvready" events). Int, string
  and float variables ("hook values") are SULists at +0x17C/+0x19C/+0x1BC.
- **observed** The Louie manager (`0x002EFB4C`) keeps the choice prompt (+0),
  reticle (+4), reticle state (+8), pause menu (+0xC), weapon selector (+0x10)
  and subtitles (+0x14) overlays, the CLoadSaveManager at +0x20 and the game
  options at +0x1F0 (+0x30/+0x34/+0x3C sound volumes, +0x78 vibration, ...).
- **observed** Folded code: one scalar deleting destructor (`0x000F8FD8`) and
  one destructor (`0x000F6842`, a jmp to ~LouieFile) for the twelve overlay
  classes without destructor code; CInteractOverlay's OnFinished `0x000F66A0`
  is also CHealthBarOverlay's and CFocusBarOverlay's slot 4.
  `SU_LinkList::Find` `0x000F924B` (element compare by one word) is shared
  with MoviePlayer.cpp; `SUList::GetAt` `0x000F9233` serves the int and float
  variables (`0x001396D9`, `0x001396EE`). The three recursive
  `SUList::GetTotalCount` instances (`0x000F6A20` int vars, `0x000F6A36`
  string vars, `0x000F8D65` player goals) are identical but not folded (each
  calls itself).
- **observed** Subtitles: a ring of five {text id, frames} (free -2,
  cancelled -1); a cancelled text stays 30 frames; RIM requests go through the
  manager (`0x00144907`/`0x0014493B`) to OnSubtitle; texts flagged in the
  first text table (`0x0030F914`) show even with subtitles off.
- **observed** FMV files: "seen" bits in the save game (`0x002F0340`, file id
  >> 5 / & 31); a file animates only once seen, and OnStop marks it (file 0x11
  also sets bit 18 of its word).
- **observed** Button icons: for languages 1, 3, 5 (French, Spanish, Italian;
  names at `0x002D7F18`) icons of the sticks and triggers use a localized
  texture "<name>_<language>" instead of "<name>.lmt". `0x002EF59C` is the
  language option (0..11 via `0x000F9127`).
- **original quirks** `CNPCHealthBarOverlay::Show` tests `slot < 0 && slot >= 6`
  (never true, so no range check). `CHealthBarOverlay::CalculateHealthBarWidth`
  only sends the low-health event, it never sets its flag. The focus bar
  messages print floats with "%d". `CAnimedInputsOverlay::RemapButton` checks
  its search result after a loop that always leaves it NULL. ShowDefault /
  ShowYesNo use fixed text ids 0x1DD9, 0x1A31, 0xE4, 0x1988.
- **names** LoadSaveManager.h declares `LouieFile::Close` (`0x000F8760`) and
  `LouieFile::ShowMessage` (`0x000F9762`) for the choice prompt it drives;
  here they are CChoicePromptOverlay::Close and ShowChoicePrompt (message
  "CChoicePromptOverlay::ShowChoicePrompt"). `0x000F746B`/`0x000F7E56` are
  CSubtitleOverlay members that do not use `this` (`ret 4`, called with the
  manager's subtitle overlay in ECX).
- **headers** Additive: `SUList.h` GetTotalCount/GetAt (+ bodies),
  `SU_LinkList.h` FindBody.
- **harness** Tree walks are tested by executing the SUTree iterator
  (`0x0013C5D0`, `0x0013FFAC`, `0x00117848`) on poked trees; strings are
  poked at fixed addresses and chosen through pointer sets (value sets are
  drawn independently per poke, so a string spread over several pokes would
  be mixed).
- **not reconstructed** `0x000F79BD` was missing from the REA inventory
  (merged into `0x000F7A34`, see `config/function_overrides.d/Overlays.tsv`).
- **observed** /GL kept registers across calls to this file's small callees:
  ECX (`this`) across `ResetState`, `Init`, `IsQueueEmpty`, `Pop`, and EDX
  (0) across the option setters in `Options_HandleHook` (`0x000F99A3` pushes
  that EDX as SendEvent's second argument); the tests execute those callees.
- **complete** 195 functions (`0x000F5DB3`–`0x000F9B59`, incl. `0x000F79BD`)
  plus the 4 compiler-generated scalar deleting destructors (`0x000F8FD8`,
  `0x000F7606`, `0x000F94F7`, `0x000F9829`; `config/generated_functions.d`)
  VALIDATED. Mutations (float rounding of the focus-bar step, clamps, scroll
  bounds, curve ranges, volume channels, selection colours, prompt key, max
  health scale) fail as they should.
