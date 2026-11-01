# Port: the game core's C runtime (port/libc)

The reconstruction calls the XDK's LIBCMT (MSVC 7.1) and zlib 1.1.4. In the
port these are compiled into the wasm32 game core (`port/libc`, freestanding
C11), except the maths the module forwards to the host (`port/host/crt`).
Every CRT and zlib function the game imports is now defined; `imports.tsv`
keeps only the heap (`malloc`/`free`/`realloc`, port/host/sysmem.c) and the
stdio file functions (files agent).

## Files

| File | Contents |
|---|---|
| `pon_libc.h` | shared declarations; `PON_NAME()` gives every public name a `t_` prefix in the native test build |
| `string.c` | mem*, str*, `_stricmp`, `strtok`, `wcslen` (16-bit), `StrLowerAscii_00211E30` |
| `ctype.c` | LIBCMT's "C" locale classes (`isdigit`, `isspace`, `isalnum`, `tolower`, ...) |
| `stdlib.c` | `abs`, `atol`/`atoi`/`Atol_001FC51F`, `strtol` (strtoxl), `rand`/`srand`, `qsort`, `atexit`, `calloc` |
| `float.c` | `atof`/`strtod`; `pon_fltout` (the digits printf formats) |
| `printf.c` | `sprintf`, `vsprintf`, `_vsnprintf`, `_snprintf` (LIBCMT's `_output`) |
| `math.c` | sqrt/fabs/floor in wasm; sin, cos, tan, acos, atan, atan2, pow, log, log10, fmod via the host; all the reconstruction's names for them |
| `cxx.c` | eh vector constructor/destructor iterators (3 names each), `_purecall`, `_CxxThrowException`, `exception` ctors/dtor, `DkString::_Xran/_Xlen` |
| `zlib/` | zlib 1.1.4 inflate, unmodified (the XBE links "inflate 1.1.4"); `zlib_layout.c` asserts the 0x38-byte z_stream |
| `string.h`, `stdlib.h`, `errno.h` | the declarations zlib includes |
| `tests/` | `msvc_oracle.py`, `msvc_vectors.inc`, `test_libc.c`, `test_zlib.c`, `run_tests.sh` |
| `port/host/crt/crt.c` | `pon_abort`, `pon_log`, `pon_crt_ptd`, `pon_crt_<math>` |

## LIBCMT behaviour reproduced (read from the XBE's own code)

- `strcmp`, `strncmp`, `memcmp`, `_stricmp` return -1/0/1, not a difference.
  `_stricmp` is `___ascii_stricmp` (C locale): only A-Z fold.
- `memcpy` is overlap-safe (MSVC's memcpy is memmove); both are wasm `memory.copy`.
- ctype: the static `_pctype` table (0x002B91D8); 128-255 have no class. A
  negative `char` other than EOF reads the bytes before the table, as LIBCMT
  does (the module reads the original table in guest memory for those).
- `rand`/`srand` and `strtok` keep per-thread state (LIBCMT `_getptd`): a
  16-byte block in guest memory per host thread (`pon_crt_ptd`), seed 1.
- `strtol` (strtoxl 0x001FC2F0): with no digits (also after a bare "0x") the
  end pointer is the start of the string; overflow clamps; an invalid base
  returns 0 with end = start.
- `atol` (0x001FC4C7): no overflow check (wraps).
- `atof` (`_fltin2` -> `__strgtold12` -> `_ld12tod`): 21 significant digits are
  kept, exponents may be introduced by `d`/`D`; no inf/nan/hex parsing; the
  rounding is LIBCMT's `_RoundMan`: to nearest, but an exact tie rounds toward
  zero ("9007199254740995" gives ...994), and subnormals are rounded to 2^-1075
  first and then truncated ("2.5e-324" gives 0, "7.5e-324" gives 5e-324).
- `qsort` (0x001FADC0): the VS2003+ algorithm (median of three, selection sort
  below 9 elements, 30-entry stack), so equal elements end up where they did.
- `sprintf`/`_vsnprintf` (`_output` 0x001FF287): LIBCMT's state machine with its
  class/transition table (`%y` prints `y`, `%I64`, `%I32`, `h`, `l`, `w`, `%Z`,
  `%S`/`%C` wide, `%p` = 8 upper-case digits, "(null)"); 3-digit exponents;
  `-0.0` prints without a sign; infinities and NaNs as `1.#INF00`, `-1.#IND00`,
  `1.#QNAN0`, `1.#SNAN0` (and `%.2f` of infinity is `1.#J`); precision capped
  at 512; `_vsnprintf` returns -1 and writes no terminator when the text does
  not fit, and only counts with a NULL buffer.
- The digits: `$I10_OUTPUT` (0x00203DC2) scales the value into [0.1, 1) with
  LIBCMT's 12-byte arithmetic (`__multtenpow12`, `__ld12mul`, the power-of-ten
  tables at 0x002E8C58/0x002E8DB8), generates 18 digits and rounds on the 18th;
  the formatter rounds those 17 digits again (`%.2f` of 0.125 is "0.13").
  `float.c` reproduces this operation by operation: an exact conversion
  differs in the 17th digit for values whose 18th digit is an exact 5 (7 of
  25,000 random doubles), e.g. `%.17g` of -201536987701091.375.
- `exception` (0x001FC0D6/0x001FC0E7/0x001FC136): vftable 0x002B8E5C; the copy
  constructor duplicates an owned message with malloc.
- The vector iterators call constructors as `void* (*)(void*)` (MSVC ABI
  constructors return `this`) and destructors as `void (*)(void*)`, last first.

## Checking

`port/libc/tests/msvc_oracle.py` runs the original LIBCMT functions of
`default.xbe` in Unicorn (`_cfltcvt_init` run first, `_getptd`'s static block,
malloc/free patched for `_output`'s big-precision buffer) and writes
`msvc_vectors.inc`; `run_tests.sh` builds port/libc natively and compares:
6,799 of 6,799 checks pass (5,201 sprintf cases with random doubles, floats,
ties, NaNs, odd formats; 632 atof strings incl. random 17-digit values,
subnormals, ties; strtol x 9 bases, atol, comparisons, ctype -1..255, strtok,
strncpy, strstr/strchr/strrchr/memchr, rand sequences, qsort with duplicate
keys and 12-byte records). A one-off run of 25,030 random `%.16e/%.17g/%.20e/
%.25f/%f/%.3f/%g/%.10g` cases also matched completely. zlib: inflate of host
zlib streams (levels 0-9, Z_FINISH and Z_SYNC_FLUSH, the game's call
sequence with its own allocator): 9 of 9.

## Notes

- Maths precision: the host's libm is correctly rounded or within an ulp;
  LIBCMT used x87 instructions (fsin, fpatan, fyl2x, f2xm1) at 53-bit
  precision, which can differ in the last bit. NaN results carry the host's
  NaN sign, not the x87 "indefinite".
- `atexit` registers nothing (the game never returns from main).
- `_purecall`, `_CxxThrowException` and `DkString::_Xran/_Xlen` end the game
  through `pon_abort` (pon_fatal: message plus host backtrace); the exception's
  type name comes from its throw information and the message from its
  `what()`.

## Run (2026-11-01, full build of the tree at 20:15)

`imports.tsv` has no CRT or zlib function left besides malloc/free/realloc
(host) and fopen/fread/fwrite/fseek/ftell/fclose/fflush (files agent). A
30-second run logs no CRT stub: the static initializers (331), threads, D3D,
input, DirectSound and movie set-up run, the shader and data paths the game
builds with sprintf/strcpy/strcat open correctly (97 files), and the game
loads its first level until Havok's `hkBaseSystem::initSingletons` makes an
indirect call to 0x00206920, which is not in the module yet (Havok agents).

An earlier build without src/unknown/StaticInitializers.cpp hung in
`InitShaders`: `suDataSetManager::s_dataSets` (0x0030D450) was never
constructed (m_head NULL), so `ShaderMap::find` walked the zero page at guest
address 0 forever (with the old stub `_stricmp` as well).

`tools/build_port.py` compiles every `.c` under `port/libc`, including
`tests/`: the two test programs are wrapped in `#ifdef PON_LIBC_TEST_MAIN`
and compile to nothing there.
