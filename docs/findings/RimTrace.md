# RimTrace and suTimer (`0x00117227`–`0x00117478`)

Source: `src/unknown/RimTrace.cpp`.

## Placement

- **observed** The range lies between SU_DataSet.cpp (last function `0x001171ED`) and
  SUString.cpp (`0x00117479`), so it is SU code, but no `__FILE__` names it. RimTrace's buffer
  `0x0030D570` is the next BSS object after SU_DataSet.cpp's (next one: `0x0030F770`, used from
  `0x001189A6`). `0x002D7A08` (1.0f, suTimer's seconds per tick) sits in .data right before the
  `.?AVsuTimer@@` type descriptor (`0x002D7A0C`).
- **open** One translation unit or several (RimTrace / colour / date / suTimer)? Unknown; one
  file for now, named after RimTrace.

## Behaviour

- **observed** `RimTrace(format, ...)`: `vsprintf` into `0x0030D570`; nothing reads the buffer
  (retail build). A NULL format re-enters with "BUG! Some programmer made a mistake, and put an
  RIMTRACE(NULL) somewhere\n" (`0x00115F0F` really calls `RimTrace(0, name)`).
- **observed** `0x00117251` packs a float RGBA (`this`) into 0xAARRGGBB: clamp to [0,1] (SSE,
  NaN passes), multiply by 255 on the x87 stack, truncate with `__ftol2` (`0x001F9A34`). The x87
  product is not observable: for every float in [0,1], trunc(float(v*255)) == trunc(v*255)
  (checked exhaustively); kept as x87 anyway. A NaN channel gives 0 (low dword of the 64-bit
  conversion). `__ftol2` is now transparent (`config/transparent.d/RimTrace.tsv`).
- **observed** `0x00117326`/`0x00117343`: a 7-int date (day, weekday, month, year = 2000 by
  default, hour, minute, second) filled from XAPI `GetSystemTime` (`0x0017C274`); only user
  `0x001186F6`.
- **observed** `suTimer` (vftable `0x002A0AFC`): ctor sets start/stop 0, running false and the
  global seconds-per-tick to 1 / QueryPerformanceFrequency (`0x0017CF72`, constant 733333333)
  computed on the x87 stack; Start/Stop store counter * seconds-per-tick as floats; GetSeconds
  and GetMilliseconds return unrounded x87 values. A global suTimer lives at `0x003126BC`
  (dynamic initialiser `0x00219DC4`, atexit `0x0021B6A8` -> `~suTimer` `0x001173FF`).

## Harness

- **bug** `Machine.fp_top()` reads `UC_X86_REG_FP0`, which is physical register R0, not ST0
  (after a one-value return TOP = 7 and ST0 is R7). So `ret=float|double` only compares TOP,
  never the value. With a scratch copy that reads `FP0 + TOP` (tools unchanged), `0x00117387`,
  `0x00117406` and `0x0011740D` pass and their rounding mutants fail. Suggested fix:
  `uc.reg_read(UC_X86_REG_FP0 + top)`.
- **note** Clang skips the vptr store in a destructor with an empty body; `~suTimer` has an
  empty statement so the store MSVC makes is kept.
