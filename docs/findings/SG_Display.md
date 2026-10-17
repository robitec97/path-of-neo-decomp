# SG\SG_Display.cpp, the sgCamera unit and the font texture unit (`0x0015F069`–`0x0015F4B8`)

Sources: `src/unknown/FontTexture.cpp` (`0x0015F069`, 1 function), `src/unknown/SG_Camera.{h,cpp}`
(`0x0015F0A3`–`0x0015F1B3`, 5 functions + 1 compiler-generated), `src/SG/SG_Display.{h,cpp}`
(`0x0015F1B4`–`0x0015F4B8`, 19 functions + 1 compiler-generated). All 27 VALIDATED. Config rows:
`config/{names.manual,generated_functions}.d/{FontTexture,SG_Camera,SG_Display}.tsv`,
`config/symbols.d/SG_Camera.tsv`. Kinds as in `docs/FINDINGS.md`.

## Bounds: three translation units

- **observed** The previous SG file's last function `0x0015ED75` (756 bytes, ends at `0x0015F068`)
  uses `.data` up to `0x002E130C` and `.bss` up to `0x003272A0`. SG_FastInstanceDraw.cpp starts at
  `0x0015F4B9` (SX3FastInstanceDraw's inline constructor) and uses `.data` `0x002E13B8`.
- **observed** Each SG file includes a header that defines a `static std::string` (one per
  translation unit; atexit `_Tidy` thunks `0x0021B6D7`... registered by the dynamic initializers
  `0x00219F01`... in link order). Between the previous file's string (`0x002E12B0`, inside its
  data) and SG_FastInstanceDraw.cpp's (`0x002E13BC`, after its `0x002E13B8`, before its type
  descriptors; SG_GraphicsDevice.cpp has the same [data, string, type descriptor] order) there
  are three: `0x002E1310`, `0x002E1380`, `0x002E139C`, with the type descriptors of
  sgCameraDataSet, sgSceneNode and sgCamera (`0x002E132C`–`0x002E137F`) between the first two.
- **observed** `0x0015F1B4` and `0x0015F1C2` are out-of-line constructors used only by
  sgDisplay's constructor (for the vector constructor iterator); out-of-line copies of inline
  code open their translation unit elsewhere in the SG library (SG_Shader_Background.cpp,
  SG_FastInstanceDraw.cpp). `0x0015F1CC` (current display, `.bss` `0x003272AC`) follows.
- **inferred** Three units: the font texture function `0x0015F069` (string `0x002E1310`, no other
  data), the camera code `0x0015F0A3`–`0x0015F1B3` (its type descriptors and string `0x002E1380`;
  `.rdata` 0.5625 and the two vftables at `0x002AD360`–`0x002AD37F`) and SG_Display.cpp from
  `0x0015F1B4` (string `0x002E139C`; `.rdata` `0x002AD380`–`0x002AD3B7`: `__FILE__` used by
  `0x0015F1D2` and the sgDisplay vftable; `.bss` `0x003272AC`–`0x003272B7`). The SG files link
  in case-sensitive ASCII order (SG_SXChar_Export.cpp < SG_SceneNode code < SG_Texture.cpp), so the
  camera file's name sorts before "SG_Display" (**hypothesis**: SG_Camera.cpp) and the font file's
  between the previous file and it. A data-only unit between them cannot be excluded; then the
  camera code could belong to SG_Display.cpp (the coordinator's first guess).
- **observed** `0x0015F069`'s only caller is Font_Load (`0x0003AF8E`, src/unknown/Font.cpp):
  `font+0x838 = 0`, `font+0x83C = XBTexture_CreateMipmapped(texels, font+0x818, font+0x81C, 1, 1, 1)`
  (8-bit, one level, source kept), `font+0x820 = 1`.

## sgCamera / sgCameraDataSet

- **observed** sgCameraDataSet (0x30 bytes, base suDataSet): constructor `0x0015F0A3` sets
  `+8` = 0.5625, `+0xC` = 1, `+0x18..+0x24` = 0, `+0x28` = 0, `+0x2C` = 1 (`+0x10`/`+0x14` untouched).
  Its vftable slot 0 is the deleting destructor shared by the empty-destructor suDataSet classes
  (`0x00115719`). `0x0015F0EF` sets `+8`; mgDisplayGame passes the render callbacks' float at
  `0x002EF270` (**hypothesis**: the screen aspect, 9/16 by default).
- **observed** sgCamera (0x44 bytes, base sgSceneNode of 0x14 bytes) holds the data set at `+0x14`;
  constructor `0x0015F0FD`, destructor `0x0015F1A8` (implicit: no vftable store of its own, only
  the member's inline `~suDataSet` and a tail call to `~sgSceneNode` `0x0016FC83`), deleting
  destructor `0x0015F18C`. sgCamera overrides only slot 0.
- **observed** `0x0015F134(out)` fetches the device's two values for index 1 (`0x00160323`), builds
  an identity matrix, sets its diagonal to 1.0 again and computes `out = viewport.proj * that`:
  the values are never used (**inferred**: leftovers of a depth scale).

## sgDisplay

- **observed** Layout (0x2AF58 bytes; mgDisplayGame's own fields start at `0x2AF58`): 25 render
  list slots `{list, enabled byte}` at `+4`, 0x578 matrices at `+0xCC` (set to the identity by the
  constructor) with their count at `+0x15ECC`, 0x1C00 12-byte entries `{value, u16 key, object}` at
  `+0x15ED0` with their count at `+0x2AED0`, the view-projection matrix `+0x2AED4`, the projection
  `+0x2AF14`, the camera `+0x2AF54` (allocated with line 0x23, deleted with the folded
  `suSafeDelete` `0x00114D44`).
- **observed** vftable `0x002AD3A4`: 0 deleting destructor, 1 `Update` (counts to 0, the display
  becomes current (`0x003272AC`), slot 8 of every list), 2 `DrawScene(node)` (sgSceneNode
  `0x0016FCAC(display, &viewProj)`), 3 `EndUpdate` (no current display), 4 the empty `0x00023ECD`.
- **observed** `AddEntry`/`AddMatrix` return the new 16-bit index in AX, or 0 when full (also a
  valid index); `AddMatrix` reads the count again after the out-of-line copy. `DrawRenderList(t)`
  draws list `t` (slot 3 with the display) only when its enabled byte and pointer are set, with
  `0x003272B4` = t and `0x003272B0` = list meanwhile, then clears both and `0x00367D74` (the
  skeleton shader's current part). `SetupView`: `viewProj = camera matrix (viewport+0x238) *
  projection`, and the transpose goes into the matrix table. `DrawObject(key, object)` calls
  `object->slot2()` (sgMesh: the material) `->slot2(key, object, 0)` (sgMaterial::AddToRenderLists).

## Reconstruction notes

- Names follow MG_Display.h's earlier view where it had one (Update, SetRenderList,
  GetRenderList, DrawRenderList, RenderScene, m_viewProj); slot 3 is `EndUpdate`, slot 2
  `DrawScene` (MG_Display.h: vf03 / vf02). `suNonCopyable` comes from `SG/Shaders/SG_Shader.h`.
- The two array constructors are free `__thiscall` functions passed to the vector constructor
  iterator by their original addresses (PON_REF names), as in SX3Critters.cpp; the matrices use
  the folded empty constructor `0x000FA33B`.
- sgCamera's base sgSceneNode is declared once, in `src/SG/SG_SceneNode.h` (SG_Camera.h includes
  it; SG_Display.h forward-declares it). SG_Camera.h's earlier view had the same layout; its
  `Render_0016FCAC` survives as an inline alias of `sgSceneNode::Render` only for SG_Display.cpp's
  DrawScene and PON_REF (to be replaced by `Render` there).
- `~sgCamera` is the free function `sgCamera_Destruct` mapped to `??1sgCamera@@UAE@XZ`: clang stores
  the class's own vftable in a destructor whose members' destructors have bodies (here
  `~suDataSet() { ; }`), MSVC does not.
- Tests that call virtual slots through poked objects use real vftables whose targets read their
  arguments (sgMaterial_Louie's slot 2, sgRenderList_ProjectedShadow's slot 3): the harness
  compares only argument words the callee's body reads, so an empty or fake target hides wrong
  arguments (found with a mutation).
- Lazily filled memory repeats within a page, so copies from a `ptr` argument (AddEntry's
  record) only catch field mix-ups when the source is poked with distinct values.

## Open questions

- The meaning of the 25 list types (passes 0..19 in the materials), of the entries' value/key and
  of sgCameraDataSet's other fields.
