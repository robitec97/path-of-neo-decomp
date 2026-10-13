# Flags128.cpp (`0x0003A3E1`–`0x0003A583`)

Source: `src/unknown/Flags128.cpp`; the class `Flags_0003A3E1` stays declared
in `src/Matrix/Shared/General/SX3Player.h` (five methods added there). 11
functions (419 bytes), all VALIDATED.

- **observed** A 0x14-byte set of 128 flag bits (4 words) plus an "all" byte:
  `IsSet` is true for every bit while the byte is non-zero. Bits from 128 on
  are ignored (`WordFor` returns NULL, `IsSet` false); negative bit numbers
  fall into word 0 with the shift count taken modulo 32 (x86 `shl`).
- **observed** `Merge` / `Assign` take the set **by value** (5 stack words,
  `ret 0x14`); `Merge` copies the all byte only when it is non-zero.
  `ClearRange(first, last)` clears first..last inclusive.
- **inferred** The functions are not inline (`/Ob1` would have inlined
  `WordFor` / `BitIndex` into `Set` / `Clear`), so they come from a `.cpp`.
  Nothing ties them to the pad code that follows (no calls, no data), and they
  have no `.rdata` / `.data` of their own. File name **hypothesis**.
- Users: CSX3Player's flag sets `+0x98`, `+0xAC`, `+0xC0`, the save code
  (`0x00042EA1`), small wrappers `0x000244F7`–`0x000245A1`, RIM commands.
- Tests: the all byte is read and written as a byte (`u8` access through the
  `bool` member): clang would test bit 0 or store 1.
