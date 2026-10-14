# Matrix\Shared\ActorSystem\SX2Actor.cpp

Source: `src/Matrix/Shared/ActorSystem/SX2Actor.cpp` / `.h`, from `0x000AB993`. Config rows:
`config/{callee_types,custom_conventions,symbols,not_functions,function_overrides}.d/SX2Actor.tsv`,
`config/names.manual.d/SX2Actor.tsv`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\Matrix\Shared\ActorSystem\SX2Actor.cpp" is used by the allocations
  in `0x000ADCE8`, `0x000ADF9E`, `0x000B1110` and `0x000B1E81`; the file's `.rdata` starts with its
  FLT_EPSILON / FLT_MAX / pi triple (`0x00289044`) and its last string, "Freed actor %s, EntityID: %d"
  (`0x002893D0`), is used by `0x000B4160`. SX2AnimPlayerCallback.cpp's triple (`0x002893F0`) is used
  by `0x000B65AB`.
- **inferred** The functions `0x000B48CB`-`0x000B64FA` (actor list update, weapon / inventory
  helpers) use no file-local `.rdata`, so the end of SX2Actor.cpp between `0x000B4160` and
  `0x000B65AB` is not fixed by strings.
- **observed** `.bss` of this file (by reference order): `0x003069B8` bone buffer of the skeleton
  being updated, `0x003069BC`/`0x003069C0` id and name of the last player-like actor created,
  `0x003069D0`/`0x003069D4` weapon sound table and count (filled elsewhere), `0x003069D8`/`DC` (body
  sounds, used by ScriptSetup.cpp), `0x003069E0`/`E4` hit sounds by actor type, `0x003069E8` time
  since the focus ran out, `0x003069EC` draw sort list, `0x003069F0` the level script's copy of the
  player (an SX2Actor built by the static initializer `0x002190C5` with the actor constructor
  `0x0003967B`), `0x00306EE0` 48 actor sound slots (static initializer `0x002190A1`), `0x00307120`,
  `0x00307124`, `0x00307128`.
- **observed** `sub_000B19C6` in Ghidra's inventory is the category jump table of `0x000B1110`
  (two case addresses and a 30-byte index table) followed by the real function `0x000B19EC`
  (called from SX2GameMain): `not_functions.d` and `function_overrides.d`.

## Layout

- **observed** SX2Actor is 0x4EC bytes (memset by the creator `0x000B1110` after the platform alloc
  callback, "SX2Actor"). The field table is generated into SX2Actor.h from the reconstructed code;
  names are descriptive hypotheses unless stated.
- **observed** +0x00 a reflection matrix (floor reflections, drawFlags bit 0), +0x40 world matrix,
  +0x80/+0x84 list links (gamepointers +0x14C, the second list +0x150 holds sleeping actors with flag
  8), +0x8C draw flags, +0x94/+0x98 per-actor frame counter and time (-1 / -1.0: gone),
  +0xCC position, +0xD8 previous position, +0xF0/+0xFC trace points, +0x120 bounding centre and
  +0x12C its radius, +0x130 camera depth, +0x134-+0x140 fades, +0x150-+0x160 LOD distances and
  clamp, +0x16C aiheader, +0x178 animation player (SkAI / FightActorAI, 0x880 bytes), +0x1A0 zone
  (a 0xF0-byte sector of gamepointers +0x13C -> +0x9C), +0x1B0 sweep record, +0x1B4 ambient colour
  and +0x1B8 eight light slots (0x40 each), +0x3C0/+0x3C4 health and its cap, +0x3D0/+0x3D4 focus
  and its maximum, +0x3EC-+0x3F4 owner / held items, +0x3F8 shooter, +0x3FC firing weapon,
  +0x400 actor hit by a bullet, +0x404-+0x414 floor material and normal, +0x41C/+0x420 held items,
  +0x438/+0x43C bullet / weapon effects, +0x440 inventory, +0x468 character controller, +0x494 marker
  handle, +0x4A8 FightCom, +0x4C4 a linked object whose health is mirrored.
- **inferred** ScripterCams.cpp's "ScriptActor" (constructor `0x0003967B`, copy `0x00039697`) is
  SX2Actor itself: its operator= is called by `0x000B19EC` to copy the player.
- **observed** The level markers (0x94 bytes, gameRimExeAI.h RimMarker): +0x0C placement matrix,
  +0x4C actor type, +0x50 zone (s16), +0x54 flags (1 forced only, 2 held item of the previous
  marker, 4 spawned, 8 no squad brain), +0x58 id, +0x5C route, +0x68 name (empty for held items),
  +0x7C handle, +0x80 squad, +0x84 faction.

## Behaviour

- **observed** `0x000AFEA3` (actor in EAX, `custom_conventions.d`) is the per-frame physics:
  scripted actors follow their AI placement; controller actors move through the character
  controller (`0x000FED4C`), slide off steep slopes, keep the floor material / normal and take fall
  damage (`0x000B65AB` with 100000 beyond the FightAI's deadly height, else `SkAI_TakeHit`
  proportionally); ragdolls at rest blend the AI back; dropped weapons fall onto the level;
  anything 10000 below the nav meshes "hit deep fryer" and is removed; bullets sweep for objects.
- **observed** `0x000AF5B3` prepares an actor for drawing once per frame: matrix double buffer,
  lights (`SX2Light_Gather`), LOD from the camera depth, skeleton update (every other frame for
  LOD 2 when `0x00307128` is set) and a fade-out / distance fade before submitting (`0x0016E413`).
  `0x000B2CD0` runs it over the visibility-sorted list (`0x000B2AD7`, `0x000ACD85`).
- **observed** Focus: drained per frame by FightAI stats chosen by what the AI does (`0x000B0FC2`),
  regenerated below a threshold (`0x000B20BA`), gained per hit taken (`0x000B3F36`); once empty it
  recovers until the time since (`0x003069E8`) passes the stats' cost (`0x000B10D5`).
- **observed** Bullets (`0x000B3285`): the nearest actor whose sphere the frame's segment crosses is
  hit (dodge percentage, allies, the shooter excepted; body parts by `0x000AEC07`), unless the
  level blocks the way; a held riot shield (type 0x4A) facing the shot stops it ("RIOTSHIELD WAS
  HIT"). Fly-by sounds play where a bullet crosses the camera plane (`0x000B2F4F`).

- **observed** Frame order (SX2GameMain): `0x000B19EC` (level script tick with a copy of the player,
  frame / time counters), `0x000B4989` (actor pass: sleeping lists `0x000B3E23`, `0x000B24D9` per
  actor, physics `0x000AFEA3`, sector flushing `0x000AED23`), `0x000B48CB` (frees actors gone for 2-3
  frames; only the first and those after the tenth per call), `0x000B2CD0` (draw preparation).
- **observed** `0x000B4160` frees an actor: AI / RIM / dialogue / shockwave / physics detach, held
  items first (recursively), then every reference other actors, their aiheaders (+0x88, +0x1B4 ...,
  the +0xE0 records), brains (+0x6D0), FightAI (+0x39C), FightCom slots and AI target slots
  (+0x410, +0x650-+0x68C) keep to it; in debug flight mode (+0x314 == 4) the flight list
  (gamepointers +0x5D4/+0x5D8) loses the entries of every *other* actor visited, not of the freed
  one (original behaviour, reproduced). The aiheader slot +0x1F0 is tested twice (the second
  store, `0x000B4493`, can never run).
- **observed** Actor sound sequences (`0x000B3C83` / `0x000B3D5A` / `0x000B3DCE`): 48 slots
  {sound, handle, actor} at `0x00306EE0`; the sound engine's end event (9) frees a slot through
  `0x000AECE9`.

- **observed** Held items: right hand +0x420, left hand +0x41C (riot shields, category 1, and a
  second weapon beside a right-hand weapon that allows it: categories 0xD / 0x17 or weapon stats
  +0xD4), +0x428 / +0x42C the dual-wield / second weapon. `0x000B59FB` equips, `0x000B58D2`
  holsters, `0x000B5780` mirrors the hands into the AI flags +0x5D8 (0x20000-0x800000, 0x4000 riot
  shield), `0x000B4D33` picks the hold record (SkAI keyed records) into the item's aiheader
  (+0x40 / +0x54), `0x000B4F79` resets the pose, `0x000B64FA` gives an item through the pick-up
  `0x000B5B63`, `0x000B50C9` decides whether an AI wants an item (health 0x1C / focus 0x1D
  pick-ups, ammo) and `0x000B526E` finds the nearest such item in reach with a clear line.
- **observed** The pick-up `0x000B5B63` (owner, item, equip, useSpare, hold kind): category 3 items
  set a player flag (`CSX3Player::SetFlagACFor` with the item's +0x148), health / focus pick-ups are
  used at once. A weapon of a type the owner already holds twice, or once when it does not pair
  (`Inventory::IsPairable`), is merged: its clip and reserve (half for the player, after a `rand()`
  whose result is unused) go into the held weapon's reserve (weaponFX +0x9E, cap stats +0x2C), the
  excess into its clip (+0x9C, cap +0x30) and then the second one's; health is added up to the cap;
  the merged item is gone (+0x94 = -1) and `equip` wields the held one(s) at the item's matrix.
  Otherwise the item goes into the first free or pairing inventory slot, the spare slot (`useSpare`)
  or, for the player with three full slots, replaces the weapon the selector overlay returns
  (`0x000F7EE8`; the replaced items get flag 0x40000000). It is then taken into a hand when its
  weaponFX +0x126 exceeds 0 (-10 for AI actors) and nothing or the right-hand weapon is of its type,
  or when `equip` asks for it. Returns NULL when merged / used, else the item. +0x45C keeps the
  actor time (+0x98) of the last weapon pick-up.
- **observed** Original quirk in `0x000B5B63`: the first time the player picks a weapon up (flag
  0x4000000), its clip is cleared unless the category is 0x13 *and* 0x14 (two separate tests), i.e.
  always; reproduced.

## Reconstruction notes

- Several functions read through pointers before the original tests them for NULL (`0x000AF5B3`
  owner, `0x000AFE45` AI); an empty `asm` keeps clang from dropping the later tests.
- `0x000B1DB7` reads the handle of the spawned actor even when nothing was spawned (NULL).
- `0x000B1E81` reuses its outer marker cursor for the inner search (the outer loop then runs past
  it), reproduced as is.
- `0x000AFEA3` leaves the fall step uninitialised before frame 2 (stale stack); the
  reconstruction uses 0, which is what the harness's fresh stack holds.
- The quiet / loud choice of the "deep fryer" trace cannot be validated (RimTrace is transparent).
- Several functions rely on /GL register knowledge across calls (`0x000B24D9` keeps EDX over
  `Actor_ZoneActive`, `0x000B2AD7` passes ECX = viewport after it): their tests execute
  `0x000ABA1B`, since harness stubs set EAX/EDX.
- `0x000B2CD0`'s test executes the sort-list insertion (`0x000ACD85` / `0x000ACD0E`) so the sorted
  pass is reached; the bullet and hold tests stub the heading helpers with extreme values to reach
  the angle wrapping loops.
- `0x000B5B63` pushes Actor_Equip's `instant` byte in a dword whose top byte holds another flag;
  the test masks it (`argmask`) because `config/callee_types.d/WeaponStats.tsv` types that argument
  `int` and wins over this file's row (Actor_Equip reads only byte ptr [ebp+0x14]: `ptr,ptr,bool,u8,int`).
