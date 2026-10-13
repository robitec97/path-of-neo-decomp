## AI tutorial level script and leading helpers (`AITutorialScript.cpp`), `0x00011019`–`0x000116EB`, `0x00011729`–`0x00011753`

- **observed** Five helpers emitted out of line at the start of `.text`:
  `0x00011019` a 3-dword copy returning nothing (SG_Shader_Skeleton.cpp's
  sgLVec3::Assign_00011019; `0x00011000`, the copy returning `this`, is
  text_00011000.cpp's), `0x00011030` Vec3 distance (float squares summed as
  `(dx*dx + dy*dy) + dz*dz`, then the CRT `sqrt`, result left in ST0; 22
  callers), `0x00011087` MSVC's `vector constructor iterator` (stdcall, no
  unwinding), `0x000110A9` an actor's zone (`(owner ? owner : this)->+0x1A0`,
  167 callers) and `0x000110C1` clearing bit 1 of a trigger's +0x31 (thiscall
  on the actor, which is not used, nor is the second argument; also called by
  the level scripts at `0x0001C7F8` / `0x0001C9E5`).
- **observed** `0x000110F0` is the save-game-variables callback of level 0xE
  ("levels\AITutorial1.3d2", "AITutorial Part 1", "AI_Tutorial01", registered
  by `0x00028CB8`): once per level it allocates "SaveGameVariables" (16 bytes)
  through the platform alloc callback (`0x002EFB00`) and lists `0x002EA568`
  (the flags) and `0x002EA564` (no code reference) for the save game.
- **observed** `0x00011729` is an actor callback (installed by `0x000245C3`):
  the player runs `0x000111DC`, others `0x000113EE`. The player's part keeps a
  space warp (`0x0002B657` create once, flag 0x20; `0x0002B67F` position;
  `0x0002B691` strength = min(horizontal distance from actor+0xD8, 10) * 0.1 /
  (viewport+0x2B0 * 0.5), then -1, -1) and, while actor+0xA3 bit 3 is set,
  flags triggers that fired (+0x30 bit 0x40 -> +0x31 bit 2): zone 2 trigger 13;
  zone 4 trigger 4 once (then flags |= 3, four particle effects 0x111, 0x112,
  0x15E, 0x160 at two fixed positions, trigger 9 cleared, `0x002EA574` = 1) and
  triggers 9 and 8 (flags |= 8). The tutor's part (while actor+0x14C == 1)
  sets flag 4 after flag 2, unlocks its AI agent (RemoveLock(-1)) and sets
  actor+0xA0 |= 3 once flag 8 is set, then a step counter (`0x002EA560`)
  enqueues walks to trigger positions 4:6, 4:7, 3:2, 3:3, 3:4, 2:15, 2:16,
  2:17 (step 0 also locks 0xFFF00), each further step only when the agent is
  idle (+0x33E), and finally sets actor+0xA0 |= 0x10.
- **inferred** The script is the AI tutorial's (shared globals with the
  registered save callback). The level scripts after the CChain block
  (`0x00016F5D`..) and `Matrix\Scripts\ScriptObjects.cpp` (`0x0001B49B`)
  suggest the directory `Matrix\Scripts`; the file name is a hypothesis.
- **hypothesis** The script helper names (`Script_TriggerPos_0002B5AB`,
  `Script_CreateSpaceWarp_0002B657` (platform callback `0x002EF3E4`),
  `Script_SetSpaceWarpPos_0002B67F` / `..Params_0002B691` (SoGlo SpaceWarps.cpp
  `0x001357F5` / `0x0013585B`), `Script_StartParticle_0002B6B9` (DebugSettings
  +0x2DC, platform callback `0x002EF3E0`)), the agent's `idle` byte and all
  view names are descriptive.
- **test design** The trigger position helper `0x0002B5AB` is executed on a
  small level fixture so the walk targets are real values; positions passed to
  stubbed callees are compared with `deref=`. Mutations checked: constant,
  operand order of the float sum, trigger/zone indices, the save list order,
  the flag mask, the reference point's y and the `== 1` test (a value 2 had to
  be added to the inputs for the last one).
- **complete** All 10 functions VALIDATED.
