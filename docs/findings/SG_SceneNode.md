## SG_SceneNode (`0x0016FAE9`–`0x0016FD56`, `src/SG/SG_SceneNode.cpp`, file name a hypothesis)

- **observed** RTTI sgSceneNode (vftable `0x002AE728`: deleting destructor `0x0016FCD3`, the folded
  empty `0x00023ECD`, and slot 2 `0x0016F10B`, empty, which the traversal calls per node with the
  display's last matrix index, `(u16)(display+0x15ECC) - 1`). A node has a parent (+4), a child list
  (+8 first, +0xC next sibling) and an optional MatrixTransform (+0x10).
- **observed** Render (`0x0016FCAC`) resets a 32-matrix stack (`0x00366F18`, top at +0x840, matrices
  from +0x40; its first 0x40 bytes are never referenced), pushes the view matrix and walks the tree:
  a node with a transform computes transform × top (updating the transform first when its +0x50 flag
  is clear), transposes it and pushes it only when it has children. The pushed matrix is never read
  by the node's own slot 2 here (the matrix index passed comes from the display).
- **observed** The destructor leaves its parent and deletes its children until the list is empty
  (each child's destructor unlinks itself).
- **observed** Four helpers share the BSS: `sgIsPaused` (bytes `0x00367768`/`0x00367769`) and a viewport
  jitter (enable byte `0x002E1B14`, initially 1; offsets `0x00367760`/`0x00367764`; off switch
  `0x0036775C`, which MG_Display.cpp sets around its passes and defines). No code writes the pause bytes
  or the jitter offsets (no other references in the binary): sgIsPaused always returns 0 and the jitter
  adds zero, unless something writes them through a pointer.
- **reconstruction** The class has one declaration, `src/SG/SG_SceneNode.h` (with the four helpers);
  unknown/SG_Camera.h (sgCamera's base) includes it, SG_Display.h forward-declares it. The camera
  header's earlier view (`m_04`/`m_08`/`m_0C`/`void* m_10`, slot 2 `vf02(int)`, `Render_0016FCAC`)
  had the same layout; its fields are the named ones here, and its constructor/destructor rows in
  config/symbols.d/SG_Camera.tsv were dropped (these PON_FUNCs define the symbols). SG_Display.cpp
  calls `Render` (its `Render_0016FCAC` alias and PON_REF are gone). The deleting destructor
  `0x0016FCD3` is compiler-generated (config/generated_functions.d/SG_SceneNode.tsv).
- **reconstruction** The helpers' callers use the header too (SG_RenderList, MG_Display, MG_DripText,
  DisplayEffects, SG_GraphicsDevice_Xbox; their local aliases `sgSetViewFlag_0016FD1B`,
  `sgFn_0016FCEF`, `sgIsPaused_0016FCEF`, `sgViewportJitter_IsOn_0016FD01`, `_Apply_0016FD25` are
  gone). **observed** every caller of `sgIsPaused` / `sgViewportJitter_IsOn` tests AL (one with
  `movzx eax, al`), so both return `u8` (were `u32` here, `u8` in the aliases); the bodies also clear
  the rest of EAX, which the tests still compare (`ret=int`).
- **tests** The destructor's child loop uses `out=` on the children's stubbed deleting destructor to
  shorten the list; the traversal test uses a fake vftable whose slot 2 reads its argument so that the
  matrix index is compared.
- **complete** 14 functions + 1 generated VALIDATED.
