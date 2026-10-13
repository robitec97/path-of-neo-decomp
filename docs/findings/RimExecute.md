# RIM execution core (`0x0012B5F2`–`0x0012C521`)

Source: `src/unknown/RimExecute.cpp`, `src/unknown/RimExecute.h` (file name a hypothesis from the class
names; directory probably `Matrix\Shared\RIM`). 37 functions, all VALIDATED: the three RIM log functions,
CGameRimExecute::Update / OnStop, the WAIT / SKIPNEXTWAIT predicates, CRimExecuteClass (constructor,
GetFunction, slots 0-3), CRimExecute (constructor, destructor, Init, Register, the shutdown 0x0012BCF9,
slots 0-3, 6, 8, Execute, ExecuteGroup, ExecuteCondGroup, ExecuteIf, ExecuteCommands, Start, Stop), the
IF comparisons and three SU_LinkList<CRim*> instances (NewNode, AddTailValue, Remove).

## Bounds

- **observed** Starts after CGameRimExeTrigger::RegisterFunctions (`0x0012B5F1`). Its `.rdata`
  (`0x002A72A0`-`0x002A7493`: log formats, CRimExecuteClass vftable `0x002A7304` and messages, the runner's
  messages, `z:/m3/code/SG/..\SU\SU_LinkList.h`, CRimExecute vftable `0x002A7464`, "ActiveRims") follows the
  trigger file's strings without the three float constants every CGameRimExe* file and rimRunTime.cpp
  (`0x002A7494`) start with: a translation unit that does not include that header.
- **inferred** The code ends with CRimExecute::Run (`0x0012C41B`-`0x0012C521`). `0x0012C522`-`0x0012C743`
  (12 functions) belong to `rimRunTime.cpp`, not to this file: `0x0012C522` copies a running script with
  resets (rimRunTime.cpp allocates such copies as "CRimRunTimeCpy" at `__FILE__` line 0x13A, so the running
  script class is CRimRunTime and this is its copy constructor); `0x0012C593` (SetFrame), `0x0012C5A7` (the
  sound bank load callback), `0x0012C5D1`/`0x0012C62D`/`0x0012C666` (RimLoadData / NIM list payload
  destructors), `0x0012C5FE` (find script by id), `0x0012C635` (runs the actor scripts) are non-inline
  methods, and the SU_LinkList instances `0x0012C675`-`0x0012C743` are used only by rimRunTime.cpp code
  (COMDATs are emitted with their user). As instructed, these were **not** taken: rimRunTime.cpp's
  reconstruction (`src/Matrix/Shared/RIM/rimRunTime.cpp`, which starts at `0x0012C744`) should own them.
- **open** Whether the RIM log and CGameRimExecute (`0x0012B5F2`-`0x0012B7E6`) are a translation unit of their
  own (e.g. gameRimExecute.cpp) cannot be told: there is no `.rdata` marker between them and CRimExecuteClass.

## Classes

- **observed** `CRimExecuteClass` (0x4C-byte objects in SX2Game.cpp): `+4` handler count, `+8` handler table
  (allocated through the platform alloc callback "RimExecuteAllocFunctions", freed through the free
  callback), `+0xC` name. Slot 0 prints "Missing OpCode %d in ExecuteClass %s" (gameRimExeAI.h declared it
  with a string parameter; corrected to `s32`). `GetFunction(id)` (`0x0012B833`, added to gameRimExeAI.h)
  returns NULL for ids beyond the count and calls slot 0 for empty slots.
- **observed** `CRimExecute` (0xAC bytes): `+4` SU_LinkList<CRim*> "ActiveRims", `+0x14` mask of execution
  class types that run, `+0x18` clock (frames, float), `+0x1C`/`+0x20` its whole frame now / before,
  `+0x24` object table while a script with flag 0x400 runs (its header +0x74), `+0x28` 0x21 executors by
  type. vftable: 0 Wait, 1 Run, 2 Update, 3 NextFrame, 4 OnStop and 5 OnLoop (both the folded `ret 4`
  `0x0016F10B` in the base), 6 CheckEnd, 7 DebugBreak (`0x00023ECD`), 8 IsActive.
- **observed** `CGameRimExecute::Update` adds the frame step (`0x002EECC4`) to the clock and runs every active
  script once per whole frame crossed (calling `CRimExecute::Run` directly), then the run-time object's
  `0x0012C635`; the flag `0x0030F778` (set by RIM GLOBAL SetNIM) stops the catch-up at the frame reached.
  `OnStop` stops and releases the script's sound bank (header +0x78).
- **observed** Running scripts (CRim): `+4` flags (1 loop, 2 waiting, 4 no restart, 8 skip next wait,
  0x10 stop, 0x400 object table, 0x1000 log movement), `+6` last frame, `+8` time, `+0xC` frame, `+0xE`
  previous frame, `+0x10` frame record index, `+0x12` (2 = paused), `+0x16` number of frame records,
  `+0x1C` records (8 bytes: frame, command count, commands), `+0x20` the record executed last.
- **observed** Commands (16 bytes): execution class type, id, flags (1 single, 4 built-in, 8 IF, 0x10 IF
  condition, 0x40 end of an IF branch, 0x80 run on a group's children, 0x100 DebugBreak first, 0x200 debug
  draw / IF: first condition decides, 0x400 IF: false, 0x800 the track's own object, 0x1000 reached, 0x2000 /
  0x4000 start / end of a block run once per child of its group), parameters, track. A track (the AI file's
  RimContext) is "item"/"child track" in the messages: `+0x14` child count, `+0x16` bit 0 muted, `+0x1C`
  handle (bits 18-22 = execution class type - 1), `+0x20` object (or its index with flag 0x400),
  `+0x24` children.
- **observed** IF parameters: type (0/1 int, 2 float), operator (0 ==, 1 <, 2 >, 3 <=, 4 >=, 5 !=, applied as
  `result op value`), value, then / else / end command pointers. A WAIT (id 0x10, flag 4) stops the frame
  unless SKIPNEXTWAIT (id 0x20) set flag 8; a waiting script runs the same frame record again.
- **observed** Execute: commands of a disabled type succeed without running; an AI command (type 7) may run on
  a track of another type while the camera actor override (`0x0030F7C0`) is set; a track with a negative
  object index gets NULL (only with an object table).

## Shared headers changed

- `src/Matrix/Shared/General/SX2Game.h`: its CRimExecute / CGameRimExecute block (padding and placeholder
  virtuals) replaced by `#include "unknown/RimExecute.h"`, which declares both classes with their fields and
  real slots; the names SX2Game.cpp uses (Register, Fn_0012BCF9, Run, the inline constructor, the destructor)
  are kept; sizes unchanged (PON_SIZE 0xAC).
- `src/unknown/gameRimExeAI.h`: CRimExecuteClass slot 0 takes `s32 opcode`; `GetFunction` declared.
- `src/SU/SU_LinkList.h`: `SU_LINKLIST_FILE` can be predefined (this file's instances name
  `z:/m3/code/SG/..\SU\SU_LinkList.h`; rimRunTime.cpp uses it too); `AddTailValue`, `DeleteNode`
  (`0x0014AA73`) and the `RemoveBody` / `AddTailValueBody` templates added.
- All functions of the files that include these headers were re-validated.

## Harness notes

- Calls to the function under test run for real (recursion): ExecuteIf's and ExecuteGroup's fixtures make
  every nested IF jump forwards and every pointer followed explicit (a loop over random memory hit the
  per-seed instruction limit: inconclusive timeouts).
- Handlers return `bool`, but the runner passes their result byte on unchanged (`al` = 2 stays 2); the
  reconstruction calls them through a `u8`-returning pointer type and Execute / ExecuteGroup /
  ExecuteCondGroup / Rim_CompareParam return `u8`.
- The IF result and the command block are locals with out-of-line empty constructors / destructor (folded
  `0x000FA33B`, `0x00023ECD`), mapped in `config/symbols.d/RimExecute.tsv`.
- Mutants that fail: catch-up bound, disabled-type result, float `<=`, the backwards-frame test, the frame
  search bound, the WAIT break (with WAIT stubbed), CMD_FALSE, CheckEnd's `>`, the recursion condition of
  ExecuteCondGroup.
