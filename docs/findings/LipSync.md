# AnimEd LipSync.cpp (`0x0006729D`–`0x00067606`)

Source: `src/AnimEd/LipSync.cpp` (types in `LTFFile.h`). Kinds as in
`docs/FINDINGS.md`. 4 functions, all VALIDATED.

## Translation unit

- **observed** `Z:\M3\Code\AnimEd\LipSync.cpp` (`0x00285814`) is the `__FILE__`
  of `new LTBFile` (line 0xCD) and `new CSX3Ticker` (0xD8) in `0x000673FA`.
- **inferred** It starts at `0x0006729D` (see LTFFile.md) and ends at
  `0x00067606`: `0x00067607` begins Skeleton.cpp's header math, whose `.bss`
  (`0x002FBB2C`, also used by `0x0006E059` and `0x00073EC5`) follows this
  file's counters `0x002FBB20`–`0x002FBB28`.
- **observed** `.data` `0x002D0638` (10, an action time) and `0x002D063C` (-1,
  the language of the loaded index); `.bss` `0x002F3B20` (s16[0x4000], LTB
  data size per audio id) and three counters.

## What it does

- **observed** `LipSync_Init` (`0x000675F0`) loads the index and registers
  `LipSync_DialogEvent` with `CDialogMan::registerCallback` (`0x001486A6`).
- **observed** The index is `common\dialog\<language>\LipSync.LTM`, language
  from `0x002EF5A0` (1 French, 3 Spanish, 4 German, 5 Italian, else English;
  2 falls back to English), loaded through the path fix-up `0x00156FFD` and
  `File_Incbin` (`0x001576CD`, from the WAD). Lines "name id size" up to "EOF".
- **observed** `LipSync_DialogEvent(event, request, audioId)`: request `+0x0C`
  speaker actor, `+0x08` dialog id, `+0x14` animation record (s16 action at
  `+2`), `+0x1C` sound handle. Event 0 creates an `LTBFile` and starts its
  load (the request waits for `LTFFile::LoadDone`), or lets the request go on
  when the line has an action, no index entry, or the load fails; event 1
  starts the action (`SetAction` `0x0008016C`, flag 8, time 10) or the
  actor's lip-sync clock (`+0x4E0`, a CSX3Ticker); event 3 deletes the clock
  and the file (`actor+0x4DC` through `0x000AF4A7`, which `Release`s the old
  file). Event 2 does nothing.

## Original quirks (reproduced)

- Event 0 dereferences the animation record without the NULL test events
  1 and 3 make (when request `+0x10` is 0).
- `LipSync_ParseIndex` copies a word into a 64-byte buffer without a bound.
- Ids are not range-checked against the 0x4000-entry table.

## Tests and harness notes

- clang deletes the NULL tests of `new LTBFile` and `delete file` once the
  pointer was used as `this` (UB); `LipOpaque` hides the value so the tests
  stay (MSVC keeps them).
- Stub values are drawn per call position and seed, so rare combinations
  (file allocated, load failed / ticker allocation failed) need many seeds
  (512).
- `LipSync_LoadIndex` executes `strcpy`/`strcat` and compares the built path
  at the path fix-up call (`deref`, 33 bytes).

## Open questions

- Meaning of request `+0x10` (when 0, a line with an action needs no lip
  sync) and of the action record's `+0x54`/`+0x64` bit 8.
