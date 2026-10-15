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
- **reconstruction** unknown/SG_Camera.h declares the part of sgSceneNode the camera uses (same layout,
  constructor and destructor mapped in config/symbols.d/SG_Camera.tsv to these functions); this file
  declares the full class itself rather than editing that header (display range). The deleting
  destructor `0x0016FCD3` is compiler-generated (config/generated_functions.d/SG_SceneNode.tsv).
- **tests** The destructor's child loop uses `out=` on the children's stubbed deleting destructor to
  shorten the list; the traversal test uses a fake vftable whose slot 2 reads its argument so that the
  matrix index is compared.
- **complete** 14 functions + 1 generated VALIDATED.
