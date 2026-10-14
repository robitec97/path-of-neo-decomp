# SUString.cpp (`0x00117479`–`0x001177CD`)

Source: `src/SU/SUString.cpp`, `src/SU/SUString.h`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SU\SUString.cpp" at `0x00117482`, `0x001174B8`,
  `0x0011752D`. `0x00117479` (`operator delete(*this)`) precedes them and is the class's
  destructor. The unit ends at `0x001177CD`: `0x001177CE`–`0x00117B52` is red-black tree code
  (node: left, right, parent, colour at +0xC; rotations `0x001177CE`/`0x0011780A`, fix-up
  `0x0011786C`) of another file, not taken.

## Behaviour

- **observed** A one-pointer string class (name hypothesis: SUString). The buffer is always
  allocated (`new(len + 1, "SUString.cpp", line)` through `0x00046D5B`); `Alloc` frees and
  reallocates, `Resize` keeps min(len, strlen) bytes, `Format` grows a buffer by 100 bytes until
  `_vsnprintf` succeeds (a cdecl variadic member: `this` on the stack). There are 16-bit helpers
  (`GetLengthW`, `GetBufferW` sizing 2n + 1 bytes).
- **observed** `0x00117792` compares two `std::string`s with `_stricmp`; it orders the
  suDataSetManager map (via `0x00114857`).
- **observed** `~SUString` is inline in `0x0011772B` but called out of line from 34 sites
  (other files and C++ unwind handlers).

## Not validated (superseded: see the addition below)

- `0x0011772B` `CompareNoCase(a, b)`: builds two local SUStrings, lower-cases them, `strcmp`.
  The harness stubs the constructors, so the locals stay uninitialised and the original's strcmp
  and delete arguments are its frame's leftovers (ECX and the first argument slot). It would
  need a stub that writes through ECX (e.g. `out=callee:ecx@0:kind`) or `execute` with nested
  stubs. Its body is given in a comment; `0x001177C0` (which calls it) is validated.

## Addition (leftovers pass, 2026-10-14)

- **complete** `0x0011772B` `CompareNoCase(a, b)` is now defined (PON_FUNC) and
  VALIDATED with the harness's `shallow=` option: the `SUString(const char*)`
  constructor, `Alloc` and `MakeLower` run their own bodies (their calls stubbed,
  operator new returning 0x4C000000 or 0x4C001000), CRT `tolower` runs for real,
  so the locals hold real lower-cased buffers and strcmp/delete see them.
  Mutations fail: strcmp arguments swapped, second MakeLower dropped,
  construction order swapped. All 21 SUString.cpp functions now validate.
