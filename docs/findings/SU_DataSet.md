# SU_DataSet.cpp (`0x00114857`–`0x00117226`)

Source: `src/SU/SU_DataSet.cpp`, `SU_DataSet.h`, `SU_DataSet_Registration.h`, and the library
mirrors `src/SU/DkString.h`, `src/SU/DkStdexcept.h`. 141 functions (133 PON_FUNC + 8
compiler-generated) VALIDATED; one function and the EH catch blocks are not reconstructed (below).

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SU\SU_DataSet.cpp" is used at `0x00116CA4`, `0x001170E9`,
  `0x001171ED`; "z:\m3\code\su\SU_DataSet_Registration.h" by the 70 creators
  `0x001148B5`–`0x00115C76`. RimTrace (`0x00117227`) follows the last function.
- **inferred** The unit starts at `0x00114857`, right after the vector math run (ends with
  `Vec2_LineIntersection` at `0x00114856`): `0x00114857` is the data set map's comparator (only
  used by this file's map instances), `0x00114872` suDataSet's deleting destructor, then the
  creators. The library instances `0x00114CD1`–`0x00116B3D` are interleaved with this file's own
  functions, and the file's BSS (`0x0030D428`–`0x0030D56B`) holds the registrations.
- **observed** BSS: `0x0030D438`–`0x0030D558` are the 70 four-byte `suDataSetRegistration`
  objects (addresses scattered); their dynamic initialisers `0x002192AA`–`0x00219B4A`
  (`push creator; push "name"; mov ecx, obj; call 0x00116CA4; atexit(thunk)`) are followed by the
  map's (`0x00219B6A`) and the record vector's atexit (`0x00219B80` → `0x0021B1DA` → `_Tidy`).
  The initialisers and atexit thunks (`0x0021B1E4`…, `mov ecx, obj; jmp ~suDataSetRegistration`)
  lie outside the game region and are not reconstructed.

## SU_DataSet_Registration.h

- **observed** All 70 registered data sets are shaders: the registered name is the class name
  (RTTI), each creator does `new (__FILE__, line) T` with line 23..115 (one per type, a few gaps),
  and the initialisers run in line order. **inferred** The header is a list with one
  registration per line, most likely a macro expanding to the creator and the static object
  (`__LINE__` of the macro use); the macro's name is unknown. Reconstructed as one template body
  (`suDataSetNew<T, line>`) and one explicit specialization `suDataSetCreate<T>` per address.
- **observed** Two creator shapes from the same source: 18 call T's out-of-line constructor
  (59 bytes; 16 in SG code, two kept in this file: `sgShader_1Bone_ShadowReceiver` `0x0011488F`,
  `sgShader_1Bone_DOF` `0x00114DA1`, the only ones that initialise fields); 52 inline an empty
  constructor (71 bytes: nearest out-of-line base constructor, then T's vftable).
- **observed** Hierarchy (RTTI): `suDataSet` ← `sgShader` (ctor `0x00171943`) ←
  `sgShader_Screen` / `sgShader_Skeleton` / `sgShader_Background` / particle and misc shaders;
  2- and 4-bone variants derive from the 1-bone class. `sgShader_2Bone_DepthOnly` derives from
  `sgShader_1Bone_DOF`, not from `sgShader_1Bone_DepthOnly` (original quirk).
- **observed** suDataSet: vptr + one field cleared by its constructor `0x00114CC4` (also called by
  `sgCameraDataSet`'s). Slot 1 is pure in suDataSet and `0x00023ECD` (empty) in every shader.
- **observed** Identical-code folding: every shader's (and sgCameraDataSet's) implicit destructor
  is `0x001149DC` (only suDataSet's vftable store) and their deleting destructor `0x00115719`;
  `0x00114D44` (`if (p) { delete p; p = 0; }`, virtual) serves 27 callers in many files;
  `0x0011608C` (pointer vector `_Tidy`) 40 callers, including the registration vector.

## Behaviour

- **observed** `suDataSetRegistration(name, create)` allocates the entry vector on the first
  registration (`new` 0x10 bytes, line 0x230, `reserve(0x80)`), appends `{name, create}` and
  RIMTRACEs "Registered data set". The last registration destroyed (`0x00116A2D`, count 0) frees
  the vector. `suDataSetManager()` stores itself in `0x0030D42C`, then for every entry builds a
  `suDataSetRecord` (0x14 bytes: name, create, index, data set), files it in a
  `std::map<std::string, suDataSetRecord*>` (`0x0030D450`, case-insensitive key order through
  `0x00114857` -> `0x00117792` `_stricmp`) and a `std::vector<suDataSetRecord*>` (`0x0030D55C`),
  calls `create()` and then slot 1 of the new data set.
- **observed** `GetDataSetCreator(name)` (`0x00115F0F`) finds the record and returns its create
  function; when missing it RIMTRACEs "...DataSet name %s not found" and then calls
  `RimTrace(NULL, name)` (RimTrace's "BUG!" message). `0x001160AB` creates a data set by name
  (tail call); its only caller is `sgShaderManager` (`0x00172018`).
- **observed** `~suDataSetManager` deletes every record, clears the map and swaps the vector
  with an empty temporary.
- **observed** Library code is VC7.1 Dinkumware: std::string (`_Inside`, `erase`, `_Copy`,
  `_Grow`, three `assign`, two constructors), vector of `{name, create}` (`_Insert_n`, `reserve`,
  `insert`, `push_back`, `_Ufill`, `_Uninit_copy`, `fill`, `_Copy_backward_opt`; max size
  0x1FFFFFFF), vector of records (`_Insert_n`, `insert`, `_Ufill`, `_Tidy`; 0x3FFFFFFF), the map
  (`_Dec`, node constructor, `_Buynode`, `_Erase`, `clear`, `erase` ×2, `_Insert`; limit
  0x7FFFFFE), `logic_error`/`length_error`/`out_of_range` (constructors, copy constructors for
  the throw information, destructors, `what`). Shared instances in other files: `_Inc`
  `0x00171A13`, `_Lbound` `0x00171AA4`, rotations `0x00171ADD`/`0x00171B1F`, `find`
  `0x00171BA7`, size/capacity `0x00168CAE`/`0x00168CC1`/`0x0015E4FC`/`0x00171A00`.
- **observed** MSVC kept an empty loop over the elements before freeing a vector of entries
  (trivial destructors), and inlined `fill` for pointers but not for entries.

## Reconstruction notes

- Members returning a class (iterator, pair) return it through MSVC's hidden pointer; the mirrors
  make it an explicit first parameter.
- Clang deletes a new-expression's null check when the result is then used as `this`, and
  assumes `operator new(size)` never returns NULL (`_Buynode`): a compiler barrier / laundering
  asm keeps MSVC's checks.
- Clang makes the deleting destructor of an abstract class a trap (`ud2`); suDataSet's slot 1 is
  therefore declared non-pure in the mirror (its vftable is the original's anyway).
- Clang drops the vftable store of a destructor with an empty body; MSVC keeps it for
  user-declared destructors (`~suDataSet`, `~logic_error`, `~length_error`, …) and drops it for
  implicit ones (the shaders). The mirrors use `{ ; }` accordingly, and declare `~sgShader` out of
  line so that the deleting destructor calls `0x001149DC` as the original does.
- `throw E(msg)` is written as building the string and E in the frame and calling
  `_CxxThrowException` (`0x001FC09D`, not declared noreturn: MSVC places the normal path right
  after the call, and the harness stubs it). The try/catch blocks of `_Copy`, `_Insert_n`,
  `reserve`, `_Buynode` cannot be expressed without exceptions; only their normal path is
  reconstructed (the game's operator new does not throw).
- `bool`/`char` arguments are compared on their low byte (`_Grow`'s trim, the node colour of
  `_Buynode` and the node constructor): `config/callee_types.d/SU_DataSet.tsv`.
- Ghidra split `_Copy` and vector `_Insert_n` at their catch blocks:
  `config/function_overrides.d/SU_DataSet.tsv`.

## Not reconstructed

- `0x001161C8` `vector<T>::_Xlen` (throw length_error "vector<T> too long"; body in a comment):
  it ends with `int3` after `_CxxThrowException`; the harness compares the trap outcome including
  EIP, which cannot match. Needs: a call to a declared-noreturn callee ending the run, or traps
  compared by kind with code addresses aliased.
- EH catch blocks `0x00115D88` (+ resume code `0x00115DA6`–`0x00115DAE`), `0x00115DFC`,
  `0x0011636E`–`0x0011637F`, `0x0011679F`, `0x001169FA`: funclets of the functions above, not
  separately callable.

## Validation notes and harness limitations

- **harness** Two pointers to identical C strings compare equal. Every shader vftable starts with
  the same slot (`0x00115719`, bytes `19 57 11 00`), so stores of different shader vftables
  compared equal (a mutant creating the wrong type survived). The creator and constructor tests
  poke slot 0 of the 54 shader vftables of this file with distinct zero-free values (fixture
  `vftables`).
- **harness** A stub's stack cleanup is taken from the first `ret` in a linear scan; for
  `~length_error`/`~out_of_range` (vftable store + `jmp ~logic_error`) that is the next function's
  `ret 4`, so the deleting destructors' flag was read from the wrong slot (the delete branch was
  never covered). `config/stub_stack_bytes.d/SU_DataSet.tsv` gives 0 (the loader already reads
  `stub_stack_bytes.d`, not listed in RECONSTRUCTION.md).
- **harness** Two `PON_REF`s with the same address in one object land in one `.ponref$addr`
  section; only the relocation at offset 0 is read, so the second name stays unresolved
  (`0x001161C8` for both vectors): the second is mapped in `config/symbols.d/SU_DataSet.tsv`.
- **harness** `erase(pos, count)` with pos beyond the end (after the stubbed `_Xran`) and a small
  count moves ~4 GB in both versions and times out: 11 of 128 seeds are inconclusive.
- **harness** Arguments that point at the caller's temporaries are compared as addresses only
  (the `{name, create}` pair passed to `push_back`, the `{key, NULL}` pair passed to `insert`);
  checked ad hoc earlier (see the history of this file).
- Tree tests use a 13-node binary search tree (plus head) (fixture `tree`) with per-seed colours and
  per-seed root/leftmost/rightmost, the iterator steps and rotations running for real, so the
  red-black fix-ups of `erase(where)` and `_Insert` reach every branch.
- Mutants rejected (examples): `_Dec` end()/max loop, `_Inside` bound, `_Copy` growth test,
  `_Grow` trim bound, wrong creator line / created type, `GetDataSetCreator` field, comparator
  `<=`, `erase` fix-up `&&`→`||` and rotation direction, rightmost update, successor parent link,
  size decrement, `_Insert` rotation/size/limit, `_Insert_n` fill range and capacity,
  `assign` erase range, `assign(s, n)` offset, `_Erase` recursion, `erase(first, last)` clear
  test, `~suDataSetRegistration` count test. One equivalent mutant (`m_res <=` vs `<` in `_Copy`:
  `m_res + m_res/2 == 0xFFFFFFFE` has no solution).

## Open questions

- Names of the registration macro, of `suSafeDelete`, of `CreateDataSet` and of suDataSet's
  field `+4` and slot 1.
- `sgShader` fields `+8` (0xFFFFB000 after construction) and `+0xC`; the shaders' slot 2.

## Update (coordinator, 2026-10-13)

- `0x001161C8` `vector<T>::_Xlen` is now reconstructed and VALIDATED: the harness ends a run at a call
  to a callee that never returns (`config/noreturn.tsv`) and compares the thrown object's vftable
  (`config/deref.tsv`).
