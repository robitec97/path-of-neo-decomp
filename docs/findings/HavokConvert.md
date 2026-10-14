# HavokConvert.cpp (`0x0010A6B9`–`0x0010A8DA`; file name descriptive)

Source: `src/unknown/HavokConvert.cpp`. 6 functions, all VALIDATED: `0x0010A6DD`, `0x0010A77E`,
`0x0010A81F`, `0x0010A87D` written; `0x0010A6B9` (`hkMemory::~hkMemory`) and `0x0010A6C0`
(its deleting destructor) are inline Havok header code emitted from `HavokLib.h`
(`HK_EMIT_CONVERT_COPIES`, `config/generated_functions.d/HavokConvert.tsv`).

## Bounds

- **observed** `.rdata`: a Havok per-file constant triple (FLT_EPSILON, FLT_MAX, pi) at `0x0029F844`,
  then hkMemory's vftable (`0x0029F854`, COL `0x002BE220`; slots 0-7 `_purecall`, 8 the deleting
  destructor, 9 / 10 library code `0x00182C40` / `0x00182CB0`). The library's own hkMemory code
  (`0x00182D70`) uses this copy of the vftable, so this file came first in link order.
- **observed** The next function, `0x0010A8DB`, reads the pi of the next triple (`0x0029F944`), so
  the next file starts there. No code reads this file's triple.
- **inferred** No `__FILE__` string; the file name describes its content.

## The conversion

Game space is centimetres with x and z exchanged relative to Havok (metres). In place
(`0x0010A6DD`): swap elements 0/10, 1/9, 2/8, 4/6 and 12/14, then multiply 2, 6, 8, 9 and 14 by
-1 (a real multiply: NaN signs survive, so the reconstruction keeps the constant opaque).
`0x0010A77E` multiplies first, then swaps. `0x0010A81F` / `0x0010A87D` copy the matrix (Mat4 copy
constructor `0x0011012B`), scale the translation by 0.01 before / by 100 after the axis change,
and return a copy (two copy-constructor calls; `return Mat4(t)` keeps clang from eliding one).
