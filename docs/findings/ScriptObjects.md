## Matrix\Scripts\ScriptObjects.cpp, `0x0001ADD6`–`0x0001C166`

- **observed** `__FILE__` "Z:\M3\Code\Matrix\Scripts\ScriptObjects.cpp"
  (`0x0027EFD8`) is passed to the tracked operator new by `0x0001B49B`
  (line 0x23, 0x1C4 bytes, allocation name "CScriptObjects"). The TU's
  `.rdata` opens with the per-TU FLT_EPSILON / FLT_MAX / pi triple at
  `0x0027ED48`, then the "CScriptObjects -- ..." messages, the `__FILE__`
  string and the CChain<SX3NP3Resource> vftable (`0x0027F00C`, locator
  `0x002BA4BC`); the next TU's .rdata ("IMS_SETUP() disabled", `0x0027F048`)
  follows. Code: the level scripts end at `0x0001ADD5`, the next level
  script file starts at `0x0001C167` (preloads, AI test levels).
- **observed** CScriptObjects (singleton `0x002EA678`): 15 countdown timers
  {start, left} (Update counts `left` down and, when it reaches 0, calls the
  level event callback GamePointers `+0x6A8` with the timer id), an on-screen
  clock (minutes `+0x78`, seconds `+0x79`, a tick every 30 units of
  GamePointers `+0x4` or `+0x6B0`, shown through the Louie timer overlay as
  "%d:%d" / "%d:0%d"), 16 counters, five 32-bit flag sets (`+0xC4`..`+0xD4`),
  three saved actor positions + matrices (`+0xD8`, 0x4C each; elements built
  with the folded empty constructor `0x000FA33B` through the vector
  constructor iterator) and two saved health values (`+0x1BC`). Reset keeps
  the counters and flag sets C4 / CC while the player object's `+0x4C` is set
  (hypothesis: across a checkpoint restart).
- **observed** Method names from messages: SetTimer, HasTimerElapsed,
  GetTimeElapsed, IncrementCounter, DecrementCounter, SetCounter,
  GetCounterValue, PushActorPos, PushActorHealth, GetSavedHealth. PopActorPos
  and GetActorPos reuse PushActorPos's messages (copy-paste in the original).
  `0x0001B516` is `jmp Reset` (a second member with Reset's body, called by
  MainScript.cpp).
- **observed** Template / library instances kept in this object: Dinkumware
  std::string `_Eos` `0x0001B3D9`, `_Tidy` `0x0001B51B` and the default
  constructor `0x0001B5A6` (SU_DataSet.cpp and the shader files call them;
  DkString.h already declared them as "another file"); and the CChain
  instance for an 8-byte element SX3NP3Resource (non-virtual operator= /
  operator== `0x0014A2C1` / `0x0014A2D8`, constructor `0x0014A2B7`, empty
  destructor) — 25 members here; getFirst, allocLink, getElement, operator[],
  append, findIndex, findData and NP3Delete<CChain> are folded copies
  elsewhere. MSVC inlined setData() into add().
- **reconstruction** `src/Matrix/Scripts/ScriptObjects.{h,cpp}`. The CChain
  members are explicit specializations with NP3ChainImpl bodies, as in
  NoisePilot3\unknown\ChainInstances.cpp; `~CChain` (`0x0001B5BB`) and
  `CChainLink()` (`0x0001BCCF`) are generated functions. Ghidra split
  UpdateClock after its `__EH_prolog` (`0x0001AF43` + `0x0001AF4F`):
  corrected in `config/function_overrides.d/ScriptObjects.tsv`, and
  `0x0001AF4F` listed in `config/not_functions.d/ScriptObjects.tsv` (a new
  per-file table of `not_functions.tsv`).
- **complete** 62 functions VALIDATED (37 CScriptObjects / string members,
  23 CChain members, 2 generated).
