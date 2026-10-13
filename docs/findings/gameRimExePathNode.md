# CGameRimExePathNode file (`0x0012865A`–`0x001286C4`)

Source: `src/unknown/gameRimExePathNode.cpp`, `src/unknown/gameRimExePathNode.h` (file name a hypothesis).
3 functions, all VALIDATED: the constructor ("PATHNODE", 2 slots, vftable `0x002A5C1C`; "RimExePathNode",
GamePointers +0x440), the handler of command 1 and `RegisterFunctions` (`0x001286B6`-`0x001286C4`).

- **observed** Command 1 ("RIM ActivateHideNode") enables (params[1] != 0: clears bit 0 of node +1) or
  disables a path node as a hiding place: the same flag as the BGOBJ command 0x18 (gameRimExeBgObj.h's
  `RimBgHideNode`). Without a node it logs the script instance and params[0].
