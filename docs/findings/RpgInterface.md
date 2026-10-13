# RpgInterface.cpp, `0x0003E4DF`–`0x0003F9F5`

Source: `src/unknown/RpgInterface.cpp` / `.h` (file name unknown; named after
the debug name "rpginterface"), list template `src/SU/SU_LinkList.h`. Kinds as
in `docs/FINDINGS.md`. All 27 functions (5,399 bytes) VALIDATED.

## Translation unit and boundaries

- **observed** No `__FILE__` and no RTTI. Every list node this code allocates
  gets the debug name "rpginterface" (`AddTail("rpginterface")` in
  `0x0003ECB5` and `0x0003F504`); the SU_LinkList node allocations name
  `z:/m3/code/SU/SU_LinkList.h` line 333.
- **observed** Start: `0x0003E4DF` follows the one-function file at
  `0x0003E49D` (`docs/findings/LevelLoadGate.md`). Its dynamic initializers
  are the header string `0x002CE51C` (`0x00218DDC`) and the static object
  `g_rpgInterface` (`0x00218DE8` → constructor `0x0003F4C5`, atexit
  `0x0021AFCE` → `0x0003F4BD`).
- **observed** End: `RpgInterface::Open` (`0x0003F504`, 1,266 bytes) ends at
  `0x0003F9F5`; SX2Game.cpp starts at `0x0003F9F6` (its findings).
- **observed** BSS: `g_rpgItemState` `0x002EEC10` (only read, by
  `0x0003E7F9`; nothing writes it: a debug override, hypothesis) and
  `g_rpgInterface` `0x002EEC14` (0x3C bytes, to `0x002EEC4F`).

## The upgrade menu

- **observed** Entry points: the RIM global command `RimGlb_RpgInterface`
  (`0x0012642F`) calls `Open` when its parameter is non-zero, else `Close`;
  SX2GameMain (`0x00044B46`) calls `Update` every frame while `m_open`
  (`0x002EEC18`) is set and `Close` once `m_closing` (`0x002EEC19`) is set.
  `Open` sets gamepointers flag `0x1000`, `Close` clears it.
- **observed** `Open` builds four pages (11, 11, 5 and 7 items: 34). A page
  holds a camera-path handle (`0x142Cxxxx`) and three object ids of the menu
  level (two display objects, one centre); an item holds an object id
  (`0x2B44xxxx`), a HUD text id, an item-menu text id, a CSX3Player flag bit,
  a prerequisite flag (-1 = none) and a RIM script id (`0x3438xxxx`, started
  to preview it, hypothesis). `RpgPage::Resolve` matches the ids against the
  level (`gamepointers+0x13C`, first sector) and computes each item's stick
  direction from the first display object's animation frames.
- **observed** Flag sets of `CSX3Player`: `+0x98` set = unlocked (bought),
  `+0xC0` set = buyable. Item objects get state 3/2/1 (unlocked / buyable /
  locked). Buying spends one point (`m_points`), sets the 98 bit, clears the
  C0 bit and starts RIM script `0x3A380D20`; opening starts `0x2B386E3B`.
- **inferred** The item flags are the ids of SX3Player.cpp's 34-entry table
  `{id, level, loadpoint, flag}` at `0x002CEE60` (29 ids shared; the five
  "special" flags 0x24–0x29 of `Rpg_IsSpecialFlag` are not in it), so that
  table schedules when upgrades become buyable (refines SX3Player.md's
  "unlocks" hypothesis).
- **observed** Points: `Open` sets `m_points` to 1 if any item is buyable,
  not yet unlocked and its prerequisite is met, unless the current level
  record's `+0x88` (`0x002EED60`) is set; items already unlocked lose their
  buyable bit. One upgrade per visit (inferred).
- **observed** Pad (pad 0, `0x00310188`): buttons `[0x002FBE10]+0x28` /
  `+0x2C` accept/back (hypothesis), 2/0x10 and 4/0x12 move the yes/no and
  item-menu choice, 0xD/2/0x14 and 0xA/4/0x16 change page while the RIM camera
  (blender camera 11) is at rest (`+0xAC <= 0`), the stick (axes 0x11/0x13,
  0x12/0x10 through `0x0003AF61`, threshold `|v| > 0.25`, NaN false) picks
  the item whose direction has the largest dot product, buttons 3/5 step
  through the items. Button 1 leaves: nothing while `0x0031017E` is set;
  with `0x002D8A45` clear or no points it schedules the pending level
  (`0x002EFB54`/`0x002EFB58`, reset to -1) and closes, else it shows the exit
  prompt.
- **observed** HUD (Louie object `0x002EFB4C`, `0x00144DA7`/`0x00144F22`):
  item 0x83 shows the item text, the item-menu text (+0x63/+0x64/choice) or a
  prompt (0x72 exit, 0x73 prerequisite missing, `m_confirmText` 0x70/0x6E +
  choice); item 0x5D shows the points (value 3 for none); both hide while
  gamepointers flag 0x10 is set.

## Original quirks reproduced

- `ResolvePages` returns true only when there is no page: `Resolve` always
  returns true and a true result clears the flag, so `Open` returns false
  after building the pages (the RIM command ignores it).
- `Open` tests the page count of the static `g_rpgInterface`, not `this`.
- `RpgPage::Resolve` walks `last + 1` item nodes for the animation frames
  without a NULL test; `StartScript` tests each record's address for NULL.
- `~RpgPage` clears the item list explicitly and again through the list's
  destructor (two calls of `0x0014A9F7`).
- Several helpers keep ECX/EDX across calls (/GL): `Rpg_IsSpecialFlag` and
  `RpgPage::RpgPage` run with `execute=` in their callers' tests.

## Harness notes

- The fixtures of `Resolve` and `SU_LinkList<RpgPage>::Clear` left object
  pointers to random memory, which made emulation run into the 2M-instruction
  limit on many seeds (validation took >10 minutes); they now poke every
  pointer the code follows.
- `Update` executes the pad-axis code (`0x0003AF61`, `0x0003A92E`) on poked
  calibration tables so the stick values hit the 0.25 threshold exactly;
  float stubs never return 0.25, so `>` vs `>=` was not tested before.
- Mutations checked to fail: wrong sound id, `>=` in the dot-product or the
  threshold test, missing point decrement, wrong prerequisite in `Open`,
  `this` instead of `g_rpgInterface`, wrong HUD offset, wrong camera blend
  frames, wrong item state, wrong `Show` condition.

## Open questions

- The real file and class names; what `g_rpgItemState` overrides in a debug
  build; the exact meaning of buttons 1/0xA/0xD/0x14/0x16 and of the flags
  `0x0031017E` / `0x002D8A45`.
