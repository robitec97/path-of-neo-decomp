# Static initializers and port gaps (`0x00218D20`–`0x0021BCFF`, 2026-11-01)

Source: `src/unknown/StaticInitializers.cpp` (game: 281 initializers + 227 atexit
destructors) and `src/unknown/HavokStaticInitializers.cpp` (Havok: 50 + 42), all 600
VALIDATED; additions to `src/NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.cpp` and
`src/Matrix/Shared/havok/SX2CharacterRigidBody.cpp` (below). Config rows:
`config/{function_overrides,names.manual}.d/{StaticInitializers,HavokStaticInitializers}.tsv`,
`config/callee_conventions.d/StaticInitializers.tsv`,
`config/generated_functions.d/StaticInitializers.tsv`.

## The initializer table

- **observed** `_cinit` (`0x0017FB94`) runs the non-null entries of `0x002CD034`–`0x002CD57C`
  (340 slots, the first and the slot after the last are 0): the game's 281 initializers
  (`0x002CD034`–`0x002CD494`, code `0x00218D20`–`0x0021A51C`), eight XDK ones in the D3D,
  XGRPH, DSOUND and XPP sections (`0x002CD498`–`0x002CD4B4`) and Havok's 50
  (`0x002CD4B8`–`0x002CD57C`, 16-byte aligned code `0x0021A540`–`0x0021AED0`). The order is link
  order: the entries are in address order and follow the translation units.
- **observed** The atexit destructors (`??__F`) follow in the same order: game
  `0x0021AF00`–`0x0021BA59`, Havok `0x0021BA60`–`0x0021BCFF`. Each is registered by exactly one
  initializer (269 in all); none is referenced from data.
- **observed** Initializer shapes: 122 only `atexit(dtor)` (the object is initialised
  statically), 142 constructor + atexit (70 of them the suDataSetRegistration objects, 39 hkClass
  objects with eight arguments; a 40th takes its name from a global pointer), 13 `mov ecx, obj;
  jmp ctor` (no destructor), 3 `eh vector constructor iterator` calls (+ atexit of a vector
  destructor), 3 Mat4 copies from the identity, the identity itself (Mat4 from four rows built on
  the stack), 10 `sin`/`cos` of float angles stored as floats, 10 float copies and one 16-byte
  struct copy from other (non-constant) globals, a clock started from the time stamp counter,
  6 Havok singleton-node links, two `fcos` (x87, inlined), and loops: constructor calls
  (8 RenderViewports, 8 critter animation sets, 0x44 drip vertices) and inline constructors
  (attachments, drip cells and colour, particle vertices and UVs, zeroed records).
- **observed** Destructor shapes: 143 `mov ecx, obj; jmp dtor`, 115 + 1 `~basic_string`
  (`_Tidy(true, 0)`), 4 vector destructor iterators, 4 + 1 vftable stores (inline destructors of
  CAudioManVector, CChain<int>), one empty (`ret`, `0x0021AF14`, object unknown).
- **observed** 116 std::string objects have destructors; 114 are initialised statically (empty,
  capacity 15) in `.data`, one per translation unit in most units (`0x002D8994` XBInput,
  `0x002D8A48` XBMemory, ...). `0x002D7BF0`'s initializer calls `_Eos(0)` (capacity static), and
  MG_DripText.cpp's (`0x0031277C`, unoptimised) `_Tidy(false, 0)`.
- **observed** MG_DripText.cpp's initializers `0x00219DEB`–`0x00219E8A` and the destructor
  `0x0021B6C1` are unoptimised (frames, counted loops on the stack), like the rest of that file.

## Reconstruction

- **inferred** The original source is each file's global definitions; clang generates the
  equivalent code inside one `_GLOBAL__sub_I_<file>` function (checked in SU_DataSet.obj: the 70
  registrations are inlined there), so a `??__E` symbol cannot be bound. The functions are
  written out one per original address, calling the reconstructed constructors and destructors
  by address (thiscall proxies named `<Class>_Ctor_<addr>`); std::string and SU_DataSet objects
  use the real classes (DkString.h, SU_DataSet.h).
- Tests: 8 seeds each; values the image already holds (zeros in `.bss`, a vftable in `.data`,
  the singleton list head) are poked to other values so that every store is checked; sources of
  float copies are poked with random floats. Mutations checked to fail: wrong object, wrong
  argument count/size, sin for cos, a missing or wrong field store, a wrong parent class or
  name, the singleton link (`--no-record`). `fcos` of a constant is deterministic: replacing it
  by its value passes (expected).
- **harness** ECX is compared at a call only when the callee's signature is thiscall; Ghidra lost
  `thiscall` for 14 callees used here (`DkString::_Tidy`/`_Eos`, `hkClass::hkClass`, Mat4's row
  constructor, ...), so a wrong object passed undetected. `callee_conventions.d/StaticInitializers.tsv`
  fixes them; the 38 other validated functions that call them still pass.

## Data the other files declare differently (for their owners)

- **observed** `0x002D07AC` (ControllerSettings.cpp `s32 g_ctlUnused7AC[6]`) is a std::string
  (0x1C bytes) destroyed at exit by `0x0021B064`: that unit's per-file string.
- **observed** `g_sgParticleBatch` `0x0033E078` (SG_ParticleElement.cpp, declared `[100]`): the
  initializer `0x0021A026` builds 104 (0x68) vertices of 0x18 bytes.
- **observed** `g_sgParticleElements` `0x0032C708` (declared `u32 [6000 * 3]`): the initializer
  `0x00219FFF` constructs 6004 (0x1774) elements of 0xC bytes.
- **observed** `s_b11Door0` `0x002EA5A4` (LevelScript_B11.cpp) is the first of four 0xC-byte
  LsDoor objects destroyed as one array (`0x0021AF00`).
- **observed** The data at `0x00353B80` (0x400 records of 0x4C bytes whose first Vec4 is zeroed),
  `0x003677B8`/`0x00367784`/`0x00367848` (4/2/3 zeroed 0x10-byte records), `0x00368DA0` (0x804
  particle vertices) and the clock `0x00374E50` (time stamp at start-up) have no owner file yet.

## Functions the original data points to (assignment item 2)

- **observed** 22 of the 23 listed addresses (`0x00115D88` ... `0x00176BDF`) are EH catch
  funclets, already in `config/not_functions*.tsv` with their parents. Only the C++ EH handler
  tables (`.rdata`) point to them; the build uses `-fno-exceptions` and the port never unwinds,
  so they need no source.
- **observed** `0x000EFCBD`, CTrain<CHeapRecord>'s deleting destructor: Heap.cpp defined the
  template destructor with PON_FUNC, and clang puts the deleting destructor of a template
  instance into the same PON section. The harness keeps the last of the two symbols in the
  section (it happened to be `??1`), tools/build_port.py the first (`??_G` was bound to
  `0x000EFCD9`, nothing to `0x000EFCBD`). Changed: the template destructor is bound by name
  (`config/generated_functions.d/StaticInitializers.tsv`, same test); Heap.obj changed only in
  the two sections' names; all 68 Heap functions re-validated.
- **observed** The adjustor thunks `0x0010B38D` / `0x0010B653` (`sub ecx, 8; jmp` to the deleting
  destructor) are written out in SX2CharacterRigidBody.cpp, as SG_SXPrim.cpp does for its thunk
  `0x0016F7F5`; the rows of these two addresses in
  `config/generated_functions.d/SX2CharacterRigidBody.tsv` are superseded (validation and the
  port take the PON_FUNC) and can be removed.
- **observed** "6 in the range not in the table": a scan of `.rdata`/`.data` (aligned) finds no
  pointer into `0x00218D20`–`0x0021BD00` except the table itself. The six addresses the port's
  surface analysis lists as data roots there (`0x00218D20`, `0x00219217`, `0x00219DEB`,
  `0x00219E0C`, `0x00219E45`, `0x00219E8A`: the only ones Ghidra had made functions) are table
  entries; `0x0021B6C1` (retained) is MG_DripText's string destructor. All are reconstructed.

## Port check (2026-11-01, `$PON_PORT_BUILD=~/tools/pon-port/agents/init`)

- **observed** `table.tsv` has all 600 addresses, `0x000EFCBD`/`0x000EFCD9` (`??_G`/`??1` of
  CTrain<CHeapRecord>) and the two thunks; no `table_missing.txt`, no duplicate PON function, no
  "game code without source" import. The Mac build logs `static initializers: 331 ran, 0 without
  source yet, 8 library ones replaced by the host`.
- **observed** main() then stops at an indirect call to `0x00206920`: the creation function of
  the Havok singleton node `0x002EA400` (linked by `0x0021AEB0`; `0x002EA3F4`'s is `0x002064D0`),
  which hkBaseSystem calls now that the list is built. Both lie outside the Havok agents'
  ranges (`0x00182000`-`0x001BEFFF`, `0x001D2000`-`0x001F8FFF`). The other two Havok
  constructors called here (`0x0019CD20`, `0x001B3310`) are still host stubs.
