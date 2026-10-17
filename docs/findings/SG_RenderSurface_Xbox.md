# Matrix\xbox\Code\Graphics\SG_RenderSurface_Xbox.cpp (`0x0016A3A9`–`0x0016A9DF`)

Source: `src/Matrix/xbox/Code/Graphics/SG_RenderSurface_Xbox.cpp` (classes declared in
`src/SG/SG_RenderSurface.h`); 13 functions incl. the generated deleting destructors `0x0016A94F`,
`0x0016A9C4`: 13 VALIDATED (the constructor `0x0016A721` since 2026-10-17, below). Config:
`config/{names.manual,generated_functions,symbols}.d/SG_RenderSurface_Xbox.tsv`. Kinds as in
`docs/FINDINGS.md`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_RenderSurface_Xbox.cpp"
  (`0x002ADF4C`) in both constructors (`0x0016A635` lines 0x106/0x10A, `0x0016A721` lines 0x41,
  0x43, 0x4C, 0x5A, 0x61). Starts after the blur (SG_RenderSurface.cpp), ends with
  sgRemappedRenderSurface_Xbox's deleting destructor; SG_SX3ResourceManager.cpp follows at
  `0x0016A9E0`. .rdata `0x002ADF0C`–`0x002ADF93`, .data `0x002E18CC` (0.6), .bss
  `0x0033EBD4`–`0x0033EBDF`.

## sgRenderSurface_Xbox (0x2C bytes)

- **observed** Constructor: `+0x14` the texture, `+0x1C` one D3D surface header (0x18 bytes) per
  mip level, set up with XGSetSurfaceHeader over the texture's memory (sizes halved per level,
  at least 4; the pitch only when it differs from the width, i.e. linear textures) and
  registered (D3DResource_Register); for mipmapped textures also `+0x20`, per level an
  sgTexture_Xbox over the level's memory (`0x0017044B`) wrapped into an sgRenderSurface_Xbox (a
  recursion that stops at one level); `+0x18` the texture's D3D header (`+0x24`); linear
  textures get the size as texture coordinate scale. `+0x28` is cleared and not read here.
- **observed** Slots: 9 ToTexCoord (point * scale + half a texel; the 0.5 a function-local static
  `0x0033EBD4`, guard `0x0033EBDC`, divided by the size for swizzled textures), 10 Begin (keeps the
  device's render target at `+0x24`, sets itself), 11 End (restores it), 14 GenerateMipmaps (each
  level drawn from the one above, filtered, no z/culling; the last level with the shade
  `0x002E18CC` = 0.6 in r, g and b, **hypothesis**: fades the smallest mip), 15 ScaleToSize
  (point * rectangle size).
- **observed** Destructor: frees the level headers and their array, deletes the texture and the
  level array; the level surfaces themselves are not deleted (**inferred**: a leak for
  mipmapped render targets). The base destructor is suNonCopyable's out-of-line copy
  `0x000A8D68` (sgRenderSurface's is implicit).
- **observed** `0x0016A9A0` jumps to slot 12 (the depth buffer); SG_GraphicsDevice_Xbox.cpp calls it.

## sgRemappedRenderSurface_Xbox (0x10 bytes)

- **observed** (surface, format): a surface header and a one-level texture header of the given
  format over the surface's level 0 memory, with its size and pitch, both registered; the
  surface's own format is fetched and not used. The destructor frees both headers (no
  unregistering) through `0x0016A70A` (if (p) { delete p; p = 0; }, also sgRenderList's index
  array: identical code folded).

## Reconstruction notes

- `0x0016A721` test: allocations return distinct blocks (stub kind `ptr`) and the level texture's
  constructor runs its own body (`shallow=`), so the recursion sees a one-level texture.
  **resolved** (2026-10-17) `stub=0x00046D5B:ptr/.../0/0/ptr` (per-call kinds) fails
  allocations 15 and 16: level 2's texture and surface with 4 levels (`0x0016A8A7`,
  `0x0016A8D7`), its surface alone with 3; a NULL texture is never followed by a surface
  (which would read its vftable from page 0). Earlier: the NULL results of the level texture/surface allocations
  (`0x0016A8A7`, `0x0016A8D7`) stay uncovered: a stub value list containing 0 also hands out equal
  blocks, and a level surface built over its own texture block (or a NULL texture) makes
  garbage virtual calls whose stack cleanup the harness cannot know (the reconstruction's
  ESP-relative frame then diverges from the original's EBP frame).
- The headers are freed with plain `operator delete` calls (no NULL tests, as MSVC's `delete`
  of plain pointers); the XDK functions are mapped in symbols.d.
