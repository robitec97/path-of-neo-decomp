# gameRimDialogLoader.cpp (`0x001189A6`–`0x00118AEB`)

Source: `src/Matrix/Shared/RIM/gameRimDialogLoader.cpp`, `gameRimDialogLoader.h`, and the RIM
runtime types it uses in `src/Matrix/Shared/RIM/RimTypes.h`. All 4 functions VALIDATED.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\Matrix\Shared\RIM\gameRimDialogLoader.cpp" (allocation in
  `0x00118AAB`, line 15). The unit's `.rdata` is one run after SF_Serialiser.cpp's: the three
  "Rim dialog loader: ..." messages, the allocation name "CGameRimDialogLoader" and the `__FILE__`
  string (`0x002A0DE8`–`0x002A0ECF`). The next bytes (FLT_EPSILON, FLT_MAX, pi, then the
  CGameRimExeAI complete object locator and vftable at `0x002A0EE0`) open the next unit; the same
  three floats precede the CGameRimExeBgObj vftable, so they are per-file constants of the
  CGameRimExe* files.
- **observed** The code ends at `0x00118AEB`; `0x00118AEC` stores the CGameRimExeAI vftable
  (first function of the next unit, see gameRimExeAI.md). The singleton pointer `0x0030F770`
  is the BSS object after RimTrace's buffer.

## Class

- **observed** `CGameRimDialogLoader` (8 bytes, no vftable): next frame to scan (+0) and the id of
  the script being scanned (+4, `RimHeader +0x68`). `GetInstance` allocates it with the tracked
  `operator new(size, __FILE__, 15)`, names the allocation through the empty hook `0x00023ECD`
  and keeps it in `0x0030F770`; `DestroyInstance` (`0x001189A6`, called from `0x000449B7`) deletes
  and clears it. The constructor is inline (its two stores are in `GetInstance`); `0x001189BE`
  is a separate `Reset()` (called as `GetInstance()->Reset()` by `0x00126F28`; no `mov eax, ecx`,
  so not a constructor).
- **observed** `LoadAhead(CRim*)` (`0x001189C6`) is called after dialog commands 0x4E / 0x51 of
  CGameRimExeAI run (when GamePointers flag 0x10 is set) and from `0x00126DD6`. It scans the frames
  of the current script (`0x0030F77C`) from `m_nextFrame` for a command with id 0x4E or 0x51
  whose description (`cmd+0xC`) has flag 0x40, asks `CDialogMan` (`0x00149747` instance,
  `0x00148D5F` request, BOOL) to load its dialog (first parameter) and remembers the frame after
  it. A new script id restarts the scan at 0.
- **observed, original quirks** the last frame is never scanned (`i < count - 1`); the inner loop
  runs once per command of a frame but always tests the frame's first command (the index is never
  applied); the frame pointer is tested for NULL on every iteration (with a NULL frame array and
  more than one frame the code reads near address 0).

## RIM runtime types (RimTypes.h; layouts observed, names descriptive)

- `RimParam` {type, value} (type 1 int, 2 float); `RimCommand` {+2 id, +6 parameter count, +8
  parameters, +0xC description}; `RimFrame` {frame, command count, commands}; `CRim` (running
  script: +4 flags, 0x1000 = log movement commands; +0xC frame; +0x16 frame count; +0x1C frames;
  +0x24 header); `RimHeader` {name[0x68], id, locals}. SX2Game.cpp (another agent) already uses
  this header for `g_nimRim_0030F780`.

## Tests

- LoadAhead runs on a five-frame script (frames 2, 5, 8, 12, 15) with dialog / non-dialog
  commands, flag variants and `m_nextFrame` values equal to and between frame numbers. Mutants
  (`<=` frame bound, `>=` vs `>` next-frame test, frame + 1, indexing the commands, line number of
  the allocation) fail.
