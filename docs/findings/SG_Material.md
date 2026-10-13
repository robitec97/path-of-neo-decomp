# SG\SG_Material.cpp (`0x0017841E`–`0x0017A783`)

Source: `src/SG/SG_Material.cpp` + `SG_Material.h`. 65 functions (63 PON_FUNC + 2
compiler-generated deleting destructors), all VALIDATED. Config rows:
`config/{names.manual,symbols,generated_functions,callee_types}.d/SG_Material.tsv`.

## Bounds and data

- **observed** `__FILE__` "Z:\M3\Code\SG\SG_Material.cpp" only in `sgMaterial_Create`
  (`0x001787A7`, lines 0x247/0x24A/0x24D/0x250). The file ends at `0x0017A783`
  (`sgMaterial_Skeleton::Apply`), right before SG\Stripper\Adjacency.cpp.
- **inferred** It starts at `0x0017841E`: that function and every one up to `0x001787A6` is called
  only by material code (`0x00178480`, `0x0017849C`, `0x0017871E`... ), while `0x001782BF` before it
  is XBTextureManager.cpp's. The XB*.cpp graphics files sit between SG\Shaders and SG_Material.cpp,
  so this part of the link order is not alphabetical (**hypothesis**: files appended to the SG
  project late, as the Stripper files after it).
- **observed** .data of the file: `0x002E27DC`–`0x002E2A27` (tweakable floats/bytes, six actor
  colours, and the RTTI type descriptors of sgMaterial, sgMaterial_SX3LayerMaterial and the four
  kinds interleaved with them); .bss `0x00374E68`–`0x00377EB3` (texture offset/scale, specular
  triple, a function-local static colour with its guard `0x00374E90`, the drawn actor, and 1024
  12-byte "skinned object" records at `0x00374EB0` with their count `0x00374EAC`).
- **observed** Other files use this file's data and functions: the shaders read
  `0x00374E68/6C` (`0x0017346F`, `0x00174447`) and `0x00374EA0` (`0x001766F6`, `0x001770B1`,
  `0x00177525`), and call `sgMaterial_GetSpecular` (`0x0017893D`) and `sgMaterial_GetActorFade`
  (`0x001799B1`); `0x00159734` reads `0x002E2944`; `0x0015ED75`/`0x0016E8F4` call
  `sgMaterial_AddSkinnedObject`, `0x00159438` `sgMaterial_ResetSkinnedObjects`; `0x0016EE7C` calls
  `HasLayerFlag100Combined`; `0x000A897D` (SX3Material.cpp) and `0x0016B001` call `sgMaterial_Create`.

## Classes (RTTI) and layout

- **observed** suSharedObject <- sgMaterial <- sgMaterial_SX3LayerMaterial (vftable `0x002AFA34`)
  <- Background `0x002AFA74`, Louie `0x002AFA8C`, Particle `0x002AFAA0`, Skeleton `0x002AFAC4`.
  0x0C bytes: vptr, `+4` cleared by the (inline) base constructor, `+8` the SX3Material.
  sgMaterial has no vftable in the image; its slots 1/2 are the folded empty functions
  `0x0016F111` (`ret 8`) and `0x0016F108` (`ret 0xC`); slot 3 (`0x0017898A`) comes from
  SX3LayerMaterial; Background and Particle add a slot 4 with different signatures.
- **observed** `~suSharedObject` (`0x00162D05`) is out of line in another file; the four kinds'
  destructor is one function `0x00179539` (`jmp 0x00162D05`), their deleting destructor one
  function `0x00179A0B`; SX3LayerMaterial's deleting destructor (`0x0017896E`) calls
  `0x00162D05` directly.
- **inferred** Slot 1 sets the device up for an object in the current render pass (the pass is
  `0x0015F3AC`, switch over 0..19); slot 2 files an object into the display's render lists
  (`sgRenderList` slot 7, `0x00168829`, `Add(u16 key, value, object)`). The skeleton material's
  object is an index into the skinned-object records, except in passes 5 and 6 where it is passed
  on as a pointer (matrix / object).

## Behaviour

- **observed** `sgMaterial_SetupLayer` (`0x0017849C`) resets textures 0/1, blend, z, cull, then
  for one layer: texture, LOD bias (`layer+0x60 + 0x0031267C`), z-write (`flags & 8` = off), blend
  (mode 2 -> 5, mode 4 -> 1, flag 4 -> 1 with alpha test 3/255, func 6), texture offset/scale
  (mode 0x40: scale 0 and offset alpha or 1-alpha; 0x80 negates the scale), cull (flag 1).
  Layer 0 takes flags and alpha from the material and the low 3 mode bits from `material+0x30`.
- **observed** The specular triple (`0x00374E78/74/70`) comes from property 0 of type 0x21, else
  defaults (0.15, 0.5, 2.0) when a layer has flag 0x40 or 0x100, else 0 (stage 1 texture off).
  `sgMaterial_SetSpecular` replaces an all-small triple (< 0.0001) by the defaults in a loop
  that never ends if the defaults are all small too (**hypothesis**: a self-call with the defaults
  turned into a loop).
- **observed** Shader programs used here are static structs in SG\Shaders' .data
  (`0x002E1DB4`...`0x002E26A4`): `{handle = 0xFFFFB000 until loaded (0x00175846), data set name,
  vertex shader name[, pixel shader name]}`; only the handle is read. Skinned programs come in
  1/2/4-bone triples chosen by `0x001687B0()->+0x24`: 2 -> 2-bone, 3..4 -> 4-bone, else 1-bone,
  except the skeleton DOF pass (`0x00179C27`), which uses the 4-bone program only for exactly 4.
- **observed** `sgMaterial_GetActorColour` (`0x001797D6`): base colour by `actor+0x4E8 & 0xF`
  (2, 3, other; bright/normal sets), RGB->HSV (`0x0010FF00`), then non-players: saturation and
  value lerped towards 0.2 / 0.4*v by health ratio (`+0x3C0 / max(1, +0x3C4)`, clamped; colour set
  1 first hue +50 wrapped at 360 and saturation +0.2, floored at 0), the player: towards 0.5 /
  0.6*v by `1 - (1-health)^3`; HSV->RGB (`0x0010FDBD`).
- **observed** Quirks kept: `ApplyLit` (`0x00178AE9`) sets material flag 0x800 inside the test of
  that same flag; `SetupLayer` stores scale 1.0 again under redundant conditions (the mutant
  `(mode & 8) && (mode & 2)` -> `||` is equivalent); the background `CountOpaqueLayers` returns 1
  in passes 11, 16, 17.
- **observed** Device slots used (sgGraphicsDevice_Xbox `0x002AD89C`): 3 render state 0x93
  (0/0x900/0x901, cull), 5 RS 0x39, 6 RS 0x40, 7 RS 0x8F, 9 SetPixelBlendMode (its RimTrace text),
  10 RS 0x3C, 11 RS 0x3D, 12 RS 0x3A, 0x20 vertex shader by handle, 0x25 stream source, 0x26..0x29
  texture stage states 0-2 / 3-5 / 6 / 7, 0x2A SetTexture, 0x35. Names in the source are
  hypotheses from these numbers (XDK enum values).

## Reconstruction notes

- MSVC returned `HasLayerFlag100Combined` as `xor eax, eax; inc eax`, but every caller tests AL:
  a bool (`u8`). All bool-like results are `u8` so stubs returning 2 or 0x100 behave as in MSVC.
- x87: `0x0015E5DD` returns ST0 unrounded (`callee_types`: double); products with it, and with
  `sgMaterial_GetActorFade` / property values, are x87 expressions rounded where MSVC stores.
  `sgMaterial_GetActorFade` is declared to return `x87` (it computes in SSE and returns `fld`).
- `SetSpecular`'s loop has an empty `asm volatile` so clang cannot assume it terminates (it
  removed the loop otherwise).
- The four kinds' destructor is defined once as `~sgMaterial_Background` (`0x00179539`); the
  other three map to it in `symbols.d`.

## Harness limitations met (worked around)

- The push counter takes register saves made after the prologue (`push esi/edi/ebx` right before
  a call) for arguments of the next call; affected tests mask those words with
  `argmask=callee:i:0` (`0x001689CE`, `0x00168C88`, `0x0017849C`, `0x001687B0`, `0x000A889C`).
- A struct passed by value with `sub esp, N` + `movsd` is not seen as arguments (only the hidden
  pointer is compared): the conversion `0x0010FDBD` runs for real so its result is compared.
- `out=` writes one value per call and kind: components of one out-struct get different kinds.
- Float stubs never return NaN: NaN paths of comparisons with `sgMaterial_GetActorFade` are tested
  by running it (pure) on fixture actors with NaN fields.
- Values passed through pointers to locals into stubs are not compared: the pure shader constant
  setters (`0x0017355C`, `0x0017358D`/`0x001733F8`, `0x001767C4`, `0x001767FC`) run for real.
- All shader handles are 0xFFFFB000 in the image (a wrong program choice would compare equal):
  fixture `shaders` pokes distinct handles.

## Open questions

- Meaning of the passes (0..19) and of the layer flags/mode bits; names of the device render
  states (Xbox D3DRS enum values unverified).
- What `0x00374E7C` / `0x00374E98` (vertex shader constants argument, never written here) and
  `0x00377EB0` are set by (nothing in the image writes them: probably debug tweakables).
