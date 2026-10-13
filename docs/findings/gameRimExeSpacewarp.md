# CGameRimExeSpacewarp file (`0x0012A007`–`0x0012A0F4`)

Source: `src/unknown/gameRimExeSpacewarp.cpp`, `src/unknown/gameRimExeSpacewarp.h` (file name a
hypothesis). 4 functions, all VALIDATED: the constructor ("SPACEWARP", 3 slots, vftable `0x002A6AE8`;
"RimExeSpacewarp", GamePointers +0x42C), 2 handlers and `RegisterFunctions` (`0x0012A0D4`-`0x0012A0F4`);
`0x0012A0F5` is the CGameRimExeTrigger constructor.

- **observed** `.rdata` starts with FLT_EPSILON, FLT_MAX and pi (`0x002A6AD8`) before the vftable, as in the
  AI and BgObj files; the six files from Group to Sound have none.
- **observed** Both handlers do nothing while DebugSettings +0x2DC (particles) is 0. Command 1 spawns the
  placed warp (`0x000C0B61`) in its owner's section (+0x1C -> +0x48) or the script's track-handle section,
  clearing flag 8 (+4); command 2 sets flag 8, removes the running effect's body (+0xC -> +0xB0) from the
  collision world (`0x0010F31C`, a thunk to its +0x10 member) and releases the effect (`0x001357D5`).
- **observed** Original quirk: command 2 always returns false.
