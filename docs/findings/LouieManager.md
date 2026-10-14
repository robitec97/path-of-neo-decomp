## Louie\LouieManager.cpp (`0x001446C0`–`0x00145DF6`, `src/Louie/LouieManager.cpp`)

- **observed** Bounds. The file starts before the `__FILE__` user `0x0014501B`:
  its `.rdata` begins at `0x002A9294` with its own FLT_EPSILON / FLT_MAX / pi /
  2/3, then the subtitle table (`0x002A92A0`), "%s%s_%d" (used by `0x001446CC`),
  the subtitle messages (`0x0014487A`) and "FREEING %s" (`0x00144D3C`), all
  before the path string `0x002A9494`; LouieKeyframe.cpp's last strings ("Begin
  Keyframe", `0x0014448A`) precede it. `0x001446C0` is the first function using
  the manager's layout (+0x628). The strings end with "00:00" (`0x002A9524`),
  followed by the LouieRenderObject vftable; `0x00145DF7` starts
  LouieRenderObject.cpp. So 9 functions of this file (`0x001446C0`–`0x00144FF3`)
  lie below `0x00145000`.
- **observed** The manager is one 0x654-byte object (SX2Game.cpp
  `0x00043505`: `new(0x654)`, constructor `0x00145737`, pointer `0x002EFB4C`).
  Its first 0x5F0 bytes are a separate class with an out-of-line constructor
  (`0x00144981`), destructor (`0x001449A9`) and reset (`0x0014495D`): the
  overlay pointers (+0 choice prompt … +0x14 subtitles, +0x18 timer file) and
  the CLoadSaveManager at +0x20 (named LouieGameUI here, hypothesis). Then:
  +0x5F0 pause count, +0x5F4 "slot 4 called" flag, four SU_LinkList<LouieFile*>
  (+0x5F8 unused here, +0x608 "LouieFileList", +0x618 "DisabledFiles", +0x644
  "ModalDialogStack"), +0x628 the pad passed to every file's Update (default
  `0x002EC300`, the object after `g_pads`; `0x001446C0` switches to the locked
  player pad `*0x00310188`), +0x62C debug pad, +0x634 / +0x638 file to start /
  stop next frame (keyframe "link file"), +0x63C text refresh delay (s8, -1
  none, 5 frames), +0x640 the file that paused the game.
- **observed** Factory `0x0014501B`: 15 overlay classes by file id (Overlays.md
  lists the classes); new's line numbers 0x266–0x2CB give the source order
  3, 2, 5, 7, 0x90, 0x5C, 6.., 0x54, 4, 0x84, 0x92, 0x91, 0x85, FMV, FMVLouieFile,
  default. FMVLouieFile is allocated with size 0x2C8 and line 0x2C8.
- **observed** File flags (+0x25C): 1 active, 2 pauses the game while shown
  (one file at a time, +0x640), 4 is disabled while the UI is paused, 0x20
  updated while inactive, 0x40 modal (pushes `SX2Game_PauseFrame(bit 12, bit
  13)` and the modal stack), 0x100 forced stop, 0x800 stopping. `HasFocus`: the
  top modal file only, else the pausing file only, else all.
- **observed** Subtitle file table: 17 load-point counts for levels 3..19
  (`0x002A92A0`), their sum 69 (`0x002A92E4`) and 69 (id, sub id) short pairs
  (`0x002A92E8`). **original bug**: the index check allows 69 (`> 0x45`), one
  past the table; index 69 (level 19, load point 7) reads the bytes of
  "%s%s_%d" as a file id.
- **observed** `LoadFileData` (`0x001446F0`) names the streamed resource after
  the path's file name without extension, lower case; **quirk**: a path
  without a backslash loses its first character. The empty string passed to
  `LouieFile::Load` is pooled with the end of another literal (`0x0027F6FF`).
- **observed** `RenderBlit` (`0x00144A6C`): blits are shrunk to 95% around the
  screen centre (`0x002D85B0`/`B4`) unless they cover the screen (x0, y0 <
  0.03, x1, y1 > 0.97; NaN counts as "covers") or their material has 0x400;
  materials with 0x84500 are scaled vertically by 0.4255 * (4/3 or 16/9 with
  the widescreen option `0x002EF5A4`). Colours are passed in 1/128 steps.
  Two prim buffers alternate per frame.
- **observed** /GL register use: `IsFileRunning` keeps the file in EDX across
  `HasFocus`, `ReleaseFocus` keeps the flags in EDX across `Top` (tests execute
  the callees); `LouieManager_PauseGame` tail-jumps into `SX2Game_PauseFrame`
  with its own arguments.
- **harness** `ReleaseFocus` (`0x001459D3`) is PARTIAL (94%): its "stack now
  empty" branch needs `Pop` to run, and Pop tail-jumps to RemoveHead. As
  `shallow=` callees the tail jump leaves two pass-through entries with the
  same return address and `machine.py` takes the caller's next block for a
  call; with `execute=` operator delete fails on arena memory.
- **headers** `SU/SU_LinkList.h`: added `AddHeadRef`, `AddTailRef`,
  `RemoveHead` (declarations + bodies, nothing else changed); RimExecute,
  RpgInterface, Overlays, rimRunTime and MoviePlayer re-validated unchanged.
  `LouieManager.h` has its own views of LouieFile, the overlays and
  CLoadSaveManager (Overlays.h / LoadSaveManager.h have theirs; do not include
  them together).
- **complete** 70 functions: 69 VALIDATED, `0x001459D3` PARTIAL (see above).
