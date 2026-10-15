# SG\SG_RenderList.cpp (`0x001687B0`–`0x00169B89`)

Source: `src/SG/SG_RenderList.{h,cpp}`; 79 functions incl. the generated deleting destructors
`0x00168FE2`, `0x00168FFE`, `0x00169804`, `0x00169B69`: 78 VALIDATED, `0x001699E5` (std::sort)
FAILED on a harness limitation only (below). Config: `config/{names.manual,generated_functions,
callee_types,function_overrides,not_functions,noreturn,symbols}.d/SG_RenderList.tsv`. Kinds as in
`docs/FINDINGS.md`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SG\SG_RenderList.cpp" (`0x002ADE04`) in the list
  constructor `0x001687C0` (line 0x30). The file starts with the current-element getter/setter
  (`0x001687B0`/`0x001687B6`, first users of its .bss `0x0033EA3C`) after sgRenderElement's code
  and ends with sgRenderList_DepthSorted's destructor thunk `0x00169B85`; SG_RenderSurface.cpp
  follows at `0x00169B8A`. .rdata `0x002ADDE4`–`0x002ADEA3` (five vftables, `__FILE__`), .data
  `0x002E179C`, .bss `0x0033EA3C`–`0x0033EAAB`.
- **observed** It also holds slot 3 of MG_Display.cpp's sgRenderList_Character (`0x0016895F`) and
  sgRenderList_Background (`0x00168985`), the std::sort instances for the sorted lists, and the
  vector<8-byte entry> members whose identical code SU_DataSet.cpp's registration vector shares
  (`size` `0x00168CAE`, `capacity` `0x00168CC1`, `_Construct` `0x00168CF6`, `copy_backward`
  `0x00168E85`, `_Uninit_fill_n` `0x001691BE`); the folded copies the sort vector uses are SU_DataSet's
  (`0x00115E11`, `0x00115FFC`, `0x00114D5A`, `0x00114D7C`, `_Tidy` `0x0011608C`).

## The lists

- **observed** sgRenderList (0x14 bytes, suNonCopyable): `+4` "handled" flag (a material's
  slot 1 that drew the element itself sets it), `+8` capacity, `+0xC` count, `+0x10` s16 indices
  of display entries (sgDisplay::AddEntry `0x0015F2D4`: {element, matrix key, object}). Drawing
  an entry: the device's world-view-projection (slot 51) when its matrix key differs from
  `0x002E179C`, then for each pass of the element's material (material slot 3) the material's
  slot 1 with the object and the element's slot 1 unless handled. Slots 1, 2, 4 are the folded
  empty function, 5/6 the folded getters `0x00117B81` (count) and `0x00162F17` (capacity).
- **observed** sgRenderList_Sorted<float> (0x2C): a vector of {position, key} (`+0x14`), its
  capacity and count (`+0x24`, `+0x28`). Add files the entry and records the key `0x0033EAA8`;
  Draw sorts min(count, capacity) entries by key (std::less) and draws them, then resets
  `0x0033EA44`. sgRenderList_DepthSorted (0x30, `+0x2C` by-material flag): the key is
  `0x0033EA48` (the caller's depth), or by material SX3Material::GetSortKey (0 opaque, else 20 -
  sort group) plus a fraction: `1 - depth * 1e-6` for group 20, else the filing counter
  `0x0033EA44` (incremented) `* 1e-5`, keeping the filing order within a group.
- **observed** sgRenderList_ProjectedShadow (0x8124 bytes, one instance `0x0033EA60`):
  mgBuildShadowRenderList (ShadowRenderList.cpp) files commands as entries without element:
  0 begin a light (the shadow buffer cleared to white, depth 1; the light record
  gamepointers`+0x1B8 + 0x1E8 + light * 0x214` to `0x0033EA5C`; the direction record`+0x38 -
  +0x44`, normalized, to the skeleton shader `0x00176834`), 1 end it (leave the buffer, next
  light), 2 next matrix (of `+0xA0`, 0x202 Mat4), 3 the casters are done (leave the buffer;
  when the light has a texture (`+0x20[light]`) it is drawn into the temporary surface and the
  shadow buffer blended over it, the receivers then sample that one: GetSurface), 4 casters
  follow (enter the shadow buffer, viewport shrunk by one texel, z/blend off). After the
  commands: colour writes on, the list cleared.

## Reconstruction notes

- std::sort's helpers are the Dinkumware (VC7.1) algorithms instantiated for {s32, float} with
  std::less on the key; reconstructed from the code (`_Sort` with the 32-entry insertion-sort
  limit and the 3/4 budget, `_Unguarded_partition` returning its pair through a hidden
  pointer, rotate-based `_Insertion_sort`, gcd `_Rotate`, the heap functions).
- The less-than object is an empty class passed by value; MSVC zeroes one byte of the argument
  word (`stosb`) and pushes the whole word. Declared with a 4-byte member so clang copies the
  word as MSVC does further down; Draw's call masks the uninitialised bytes (argmask). The
  iterator tags are empty objects that are never read.
- `~sgRenderList_Sorted<float>` has an empty body (no vftable store); clang stores the vptr
  before destroying a member with a destructor, so it is the free function
  `sgRenderList_Sorted_Destruct`, with the destructor symbol mapped in symbols.d.
- `_Insert_n` has a catch block `0x0016992B` (function_overrides.d, not_functions.d); `_Xlen`
  is noreturn.
- **harness limitation** `0x001699E5` (std::sort): Ghidra gives `_Sort` (`0x00169735`) an ECX
  argument (its prologue reserves locals with `push ecx`), so the harness compares ECX at the
  call: the original passes its caller's ECX through, the reconstruction holds `last` there.
  Arguments and behaviour match; needs a convention override for the callee.
- `GetEntry` takes an s16 (callee_types.d): callers push their whole int counters.
