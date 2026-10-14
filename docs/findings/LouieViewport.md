## Louie\LouieViewport.cpp (`0x001480CB`–`0x00148635`, `src/Louie/LouieViewport.cpp`)

- **observed** Bounds: the cache functions before the first `__FILE__` user
  (`0x001480F4`) use the viewport's +0x28/+0x2C; DialogMan.cpp starts with the
  CDialogTracker constructor (`0x00148636`).
- **observed** The viewport (UI: `0x0030F8F0`): +0x08 an SUTree of render
  objects keyed by their z (truncated), debug name "LouieRenderObjects";
  +0x28 a cache of render-object copies (+0x2C size, +0x30 used, grown by
  +0xAC entries, message "LouieViewport::ReallocCache"). `AddObject` skips fully
  transparent objects and positions outside -1..2 (NaN counts as outside),
  lets texts lay out their glyphs (which come back as blits), copies other
  objects into the cache, places them inside a group's bounds (x87: the width
  ratio is divided unrounded, the x position computed in one x87 expression)
  and tells the file about the copy (`LouieFile::AddMovie`).
- **observed** The SUTree.h template is shared with LouieTextSource.cpp in
  `src/Louie/LouieTree.h`; this instance has trivial 0x18-byte nodes (its Clear
  frees the blocks with operator delete), an out-of-line constructor taking the
  debug name and grow count, and an out-of-line copy of the inline destructor
  (`0x0014831C`, a jmp to Clear). Its Insert is the folded `0x0014769E`.
- **complete** 17 functions VALIDATED (the tree removal `0x001483A3` with the
  iterator executed on a poked tree).
