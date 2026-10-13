# SX3Player.cpp, `0x00047C56`–`0x000495C7`

Source: `src/Matrix/Shared/General/SX3Player.cpp` / `.h`, template header
`src/SU/SUList.h`. Kinds as in `docs/FINDINGS.md`.

## Translation unit

- **observed** `Z:\M3\Code\Matrix\Shared\General\SX3Player.cpp` is the
  `__FILE__` of the allocation in `0x000491E5`; class name from the messages
  "CSX3Player::HandleCharacterDeath -- ..." and "SX3Player::SetPlayerByActor()".
  82 functions between CSX3Heap (ends `0x00047C55`) and CSX3Ticker
  (`0x000495C8`).
- **observed** One static instance: the dynamic initializer `0x00218E66`
  (`.CRT$XCU` slot `0x002CD08C`) constructs `0x002F3040` with `0x000491E5`
  and registers `0x0021B014` (→ `~CSX3Player` `0x00049070`) with atexit.
  `0x002CF220` is statically initialised to `0x002F3040`; all callers load
  ECX from it (`g_pPlayer`).
- **observed** A second static object, `0x002F3200` (0x84 bytes: a bool and
  four SULists), is built by `0x00049563` from the next initializer slot
  (`0x00218E88`) and destroyed through `0x0021B02D` → `0x0004943A`; its
  pointer `0x002CF240` is never read. Before each of the two objects'
  initializers a static `std::string` (`0x002CF224`, `0x002CF244`) gets an
  atexit `_Tidy` thunk, and the `.data` pattern is pointer + string twice.
- **hypothesis** `0x00049356`–`0x000495C7` (the list set and its SUList
  instances) may be a separate small translation unit that follows
  SX3Player.cpp; it is reconstructed here because the range was assigned as
  one file.
- **observed** The LCG at the start of the range (`0x00047C56` Range,
  `0x00047C7D` FloatRange; constants 1664525 / 1013904223) is an out-of-line
  member of a 4-byte state object used by other files (`+0x70` of
  `0x000BC79E`'s object, global `0x002D6CD0`). FloatRange converts the
  unsigned result on the x87 stack and returns lo + (hi-lo)·r/32768 unrounded.

## CSX3Player (0x1BC bytes)

- **observed** Members (see `SX3Player.h`): three 0x14-byte flag sets at
  `+0x98/+0xAC/+0xC0` (class at `0x0003A3E1`–`0x0003A581`: 128 bits plus an
  "all" byte), a 0x78-byte data block at `+0xD4` (allocated in the
  constructor, line 478), the inventory at `+0xD8` (0x34 bytes,
  "Inventory"), SULists at `+0xDC` (0x1C-byte nodes, payload constructor
  `0x0003DBA4`) and `+0xFC` (trivial payload, unused in this file),
  checkpoint arguments and a 0x20-byte name (`+0x4C`..`+0x74`).
- **observed** `m_StoredPlayerActorID` (`+0x20`) is named by its own message.
  `SetPlayerByActor` stores the previous `+0x1C` there, the actor into
  `gamepointers+0x144` and the actor's id (`+0x14C`) into `+0x1C`.
- **observed** Bug in the original: `FindStoredPlayerActor` (`0x00048328`)
  ignores its argument, calls `SetPlayerByActor` itself for each active actor
  whose id matches, and always returns NULL, so `SetPlayerToStoredPlayer`
  always also prints "failed to find stored actor id %d".
- **observed** `HandleCharacterHurt` (`0x000488AC`) prints messages that say
  "HandleCharacterDeath -- pHurt/pHurtBy"; with scoring enabled (`+0x10`) and
  the player as attacker of an enemy (`0x0009C2D5`), it adds the damage to
  `+0x0C` and shows it with "%d" in HUD item 0x55 (`0x00145687`).
- **observed** `DeflectActor` (`0x00047F4D`) reverses an actor's direction
  within 250 units (distance² 62500) of the player and adds x-jitter from a
  *local* SXRandom seeded with the constant 0x5287 (always the same value).
  It and `StopActorNear8C` pass the effect callback (`0x002EF3E0`, set to
  `0x00138049`) a 4-byte bit-field structure of which only some fields are
  assigned (bits `0x273FFFF7`, all 0): MSVC keeps that local in a dead slot, so
  the unassigned bits (`0xD8C00008`) are stale stack data (the generator state
  / the actor pointer). The reconstruction assigns only what the original
  assigns; the tests compare only the assigned bits (`argmask`).
- **observed** `IsUnlockAhead` (`0x0004818F`) and `Update` (`0x00048741`)
  walk a 34-entry table `{id, level, loadpoint, flag}` at `0x002CEE60`;
  `Update` sets every id in flag set `+0x98` while `debugsettings+0x1AC` is
  set. A script function at `0x0011C88A` sets such a flag and calls
  `UpdateValue44` (`0x00048E48`) when `IsUnlockAhead` is true.
  **hypothesis**: the ids are unlocks.
- **observed** `gamepointers+0x120`/`+0x124` are the level and load point
  ("Level %d, Loadpoint %d" in `0x0014487A`); levels 10/9, 11/7 and 19 are
  special-cased by several functions.
- **observed** `UpdateValue44` and `ApplyLevelFlags` read and write through
  `g_pPlayer` instead of `this`, although callers pass ECX.

## SUList (`z:/m3/code/SU/SUList.h`)

- **observed** Every instance: 0x20-byte list {pool, capacity, head, tail,
  count, free, next block, can-grow}; nodes end with prev/next. Node arrays
  are `new (__FILE__, 111) Node[n]`, extra blocks `new (__FILE__, 602)
  SUList` (both through `operator new(size, file, line)` `0x00046D5B`).
  Free nodes are found in the first block that has one; without one, a
  block that may grow adds 10 nodes.
- **observed** `0x00138B45` (an instance owned by another file, used here
  for `+0xDC`) puts only the tail node back on the free list
  (`tail->next = free; free = tail`), so "release all" loses the other used
  nodes until the next Clear.
- **observed** For the goal node (constructor + destructor) MSVC uses
  `eh vector constructor/destructor iterator` (`0x001F93BA`/`0x001F92F8`)
  and a compiler-generated vector deleting destructor (`0x00048ED4`); the
  node destructor `0x001604AE` is a `jmp` to the empty function `0x00023ECD`
  (identical-code folding). Trivially destructible node arrays are freed by
  `0x0004697B`, so `operator delete[]` resolves there.

## Reconstruction notes

- Template instances are explicit specializations with PON_FUNC whose bodies
  forward to the generic `*Body` members in `SUList.h`. Clang cannot emit
  MSVC's array new/delete for classes with constructors, so those calls are
  spelled out (`SUList_NewNodes`/`SUList_DeleteNodes` specializations).
- `~CSX3Player` calls `operator delete(m_data)` directly: MSVC does not test
  for NULL when deleting a type without destructor, clang would.
- Harness: clang relies on MSVC-ABI constructors returning `this`; the spec
  of `0x00048675` stubs the payload constructor to return `this` (the harness
  now does this automatically for constructors declared in C++, and
  `stub=callee:this` exists for others).
