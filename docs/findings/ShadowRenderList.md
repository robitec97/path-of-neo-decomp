# mgBuildShadowRenderList (`0x0015D307`–`0x0015D662`)

Source: `src/unknown/ShadowRenderList.cpp` (file name and place are hypotheses). One function,
VALIDATED. Config: `config/names.manual.d/ShadowRenderList.tsv`.

## Bounds and data

- **observed** No `__FILE__`; the function names itself in its messages ("mgBuildShadowRenderList()
  - Material not loaded yet", "- Missing patch model", marker 0x51 "mgBuildShadowRenderList()").
  MG_DripText.cpp ends with the unoptimised `0x0015D29C`; the next function `0x0015D663` belongs to
  a unit with its own `.data`/`.bss` (src/unknown/DisplayEffects.cpp).
- **observed** Its data: .rdata strings `0x002AD280`–`0x002AD307`; .data `0x002E1288` (light
  limit 10) and a per-file header std::string `0x002E128C` (static, destroyed by `0x0021B6D7`,
  registered by the initializer `0x00219F01`); no .bss. The std::string pattern ({0, "", 0, 15},
  0x1C bytes) appears once per unit in MG_Display.cpp (`0x002E10B8`), MG_DripText.cpp
  (`0x0031277C`, dynamically constructed: unoptimised), this file and the effects file
  (`0x002E12B0`): the `.data` of a unit starts with a few variables, then this string.
- **inferred** It is an "mg" display file of SG (only caller MG_Display.cpp's `0x0015B290`).

## Behaviour

- **observed** Only while debugsettings `+0x154` is set: sets `g_sgReflectionGrey` (`0x00367D08`)
  for level 5 load point 2; takes render list 0x12 of the display (`0x003126A8`), clears it, saves
  the display matrices `+0x2AED4` and `+0x2AF14`, then for each of min(10, count) shadow lights
  (gamepointers `+0x1B8`: count `+8`, 0x214-byte records from `+0x1E8`): Begin; the material's
  float (`+0x4C`) and texture layer value (`+0x5C`), looking the material up by id (`+0x134`) and
  its texture on first use (returns from the whole function when the texture is missing, leaving
  the display matrices modified); or 0 and the record's first float without material. Then each
  caster (list at `+0x210`: kind 1 actor through its patch model's `sgRenderObject` slot 3, kind 2
  object through `0x0016C7B2`) is filed twice: with the light's projection (the transposed record
  matrix `+0xE8`, or object * light matrix; skipped for the first caster of a light without
  material) and in its own pass (the display matrix set to the light's, index from
  `sgDisplay::AddMatrix`). End; the matrices are restored at the end.
- **observed** A material that is not loaded skips the light without `End`.

## Test notes

- The marker `0x001604AE` is `jmp 0x00023ECD`: the harness cannot bound its argument words, the
  stale third word is masked (`argmask=0x001604AE:2:0`).
- Every caster object is a valid actor in the fixture: a random `sgRenderObject` vptr makes both
  builds call an unknown address whose `ret 0x10` the stub does not pop; the ESP-relative
  reconstruction then diverges (timeouts, lazy-map traps) where the EBP-framed original survives.
- `Mat4` copy, assignment, transpose and product run for real; `deref` compares the matrices pushed
  and added.
