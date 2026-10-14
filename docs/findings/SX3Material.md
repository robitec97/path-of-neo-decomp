# Matrix\Shared\Rendering\SX3Material.cpp and SX3MaterialLibrary.cpp

Source: `src/Matrix/Shared/Rendering/SX3Material.cpp` / `.h` (`0x000A888B`–`0x000A9042`, 36
functions) and `SX3MaterialLibrary.cpp` / `.h` (`0x000A9043`–`0x000A971A`, 16 functions + the
compiler-generated deleting destructor `0x000A92C5`). All 53 VALIDATED. Config rows:
`config/{symbols,callee_types,custom_conventions,generated_functions}.d/SX3Material.tsv`.

## Bounds

- **observed** `SX3FastInstanceDraw.cpp` (`__FILE__` in `0x000A884D`) is a single function; its
  `.rdata` is the FLT_EPSILON/FLT_MAX/pi triple (`0x00288AB0`) and its path. The material
  serialiser labels ("Parameter3: " ... "Name: ") follow directly, then "SX3Material.cpp"
  (`0x000A8B1F`), the texture labels, "SX3MaterialLibrary" (pointed to by `.data` `0x002D0DD4`), the
  suNonCopyable / sfFileBase vftables, the platform names, ".mlt"/".mlb", "z:/m3/code/SU/SUTree.h",
  "Texture Data End/Start", then the SX3MaterialLibrary vftable (`0x00288DE8`) and
  "SX3MaterialLibrary.cpp". None of the Rendering files has its own float triple.
- **inferred** So SX3Material.cpp starts at `0x000A888B` (the shader property constructor, before the
  assigned range start `0x000A8B1F`; the functions `0x000A888B`–`0x000A8B1A` use only material
  labels) and ends with `0x000A8FC5` (the last function whose strings precede the library vftable).
- **observed** `.data`: static `std::string`s with atexit thunks in initializer order (`0x0021905B`
  string `0x002D0DB8`; `0x00219067` string `0x002D0DD8`; `0x00219073` the library tree `0x002D0DF4`):
  SX3Material.cpp's `.data` is `0x002D0DB8`–`0x002D0DD7` (string + the identifier pointer),
  SX3MaterialLibrary.cpp's starts at `0x002D0DD8`; the tree functions (`0x000A923E`, `0x000A9260`,
  `0x000A9590`) use the second file's static, so its template code from `0x000A9043` belongs to it.
- **hypothesis** The split of the library methods between the two files (lookups and texture data
  in SX3Material.cpp, constructor/destructor/streaming/Serialise in SX3MaterialLibrary.cpp) follows
  the string order; the original may have declared all of them in SX3MaterialLibrary.h.

## Layout and behaviour

- **observed** SX3MaterialLibrary (RTTI, base suNonCopyable, 0x7C bytes, vftable: deleting
  destructor, `Serialise(s, a2, a3)`): two `SU_CommonFunctions.h` arrays of 100 (file entries
  {?, offset, size}, stream buffers), file name `+0x1C`, per-texture "streamed" bytes `+0x20`, type
  `+0x38` ("Material Library Type", passed to `sgMaterial_Create`), platform `+0x3C` (0 PS2, 1 Win32,
  2 Xbox), stream tracking `+0x48` with an `SU_LinkList<s32>` at `+0x4C`, a second list `+0x5C`,
  materials `+0x6C` (0xE4 each), textures `+0x70` (0x80 each), counts `+0x74`/`+0x78`.
- **observed** `Serialise` reads header "SX3MaterialLibrary" version 2, checks the platform (RimTrace
  "SX3MaterialLibarary::Serialise() - Invalid data for platform. Loaded: %s. Needed: %s"), the
  counts and three file offsets; materials and textures are used in place in the loaded file
  (offset + `*0x0032C548`). Each material is bound to the library (texture slots from
  `textureIndex[]`) before and after the textures are read; a texture makes its 0x3C-byte sgTexture
  (`0x0017044B`) from its pixel data at once.
- **observed** Material: "Version" 4, `+0x50` "UVTiling" is overwritten by the renderer from
  `sgMaterial_Create`; texture: "Version" 5, `+0x5C` "UVChannel" is the pixel data offset and then
  the sgTexture. `GetSortKey`: 0 when blending bit 0 is set without flag 2, else
  `20 - SortGroup` for blending bits 1/2.
- **observed** Streaming: `GetTexture` requests a texture's pixels on first use when `+0x2C` is 0
  and `+0x20` exists; the disk request's callback is the empty debug hook `0x00023ECD` (folded) with
  the library and index as context; the resource manager's `+0x28` counts pending streams.
- **observed** File names: `<name minus extension>.ml[tb]` + "_ED"/"_IN"/"_SO"/"_LE" (kinds 1-4) +
  "P"/"W"/"X" + number; `0x000A96BA` builds the Xbox name and loads it (the kind/number are only
  appended, so a name with an extension keeps ".mlb" in the middle).

## Header code emitted here

- `0x000A8D68` out-of-line `~suNonCopyable`, `0x000A8D6F` its deleting destructor, `0x000A8D8F` /
  `0x000A8DAC` sfFileBase's (the deleting destructor inlines the vptr store), `0x000A8D8C`
  `return true` (sfFileBase::IsEOF; folded with RIM executor slot 4, RIM handlers, a level condition),
  `0x000A8DB3`/`0x000A8DBB` sfSerialiser's Seek/Tell wrappers (called by unoptimised code at
  `0x0016D44E`), `0x000A8DC3` the SUTree node count (folded for every tree), `0x000A8E2B`/`0x000A8E30`
  "return true" members of the library called by the resource manager.

## Reconstruction notes

- `0x000A8E08` (platform name) takes the platform in EAX (`custom_conventions.d`).
- `0x000A8F8A` relies on `GetMaterial` keeping ECX/EDX (/GL): its test executes it.
- The library destructor's NULL test of `&materials[i]` is kept with integer arithmetic (clang folds
  it otherwise).
- `sfFileDataBlock` locals are raw buffers (MSVC dropped their dead destructor stores), as in
  LouieTextSource.cpp.

## Original quirks

- The material's "UVTiling" and the texture's "UVChannel" values are lost (overwritten).
- `0x000A8E35` leaves its suffix buffer uninitialised for kinds outside 1-4.
- `FindMaterialByCrc` with a non-zero second argument looks the material up twice.
