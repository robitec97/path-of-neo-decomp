# Matrix\Shared\RIM\rimRunTime.cpp (`0x0012C522`–`0x0012CE66`)

Source: `src/Matrix/Shared/RIM/rimRunTime.cpp`, `rimRunTime.h` (path from the `__FILE__` string
`0x002A7514`). 24 functions, all VALIDATED: the running script's copy constructor and SetFrame, the sound
bank callback, `Rim_Load`, `Rim_FreeLoadData`, the run-time object's `FindRim`, `RunActorRims`,
`LoadGlobals`, `AddActorRim`, destructor, `RemoveActorRim`, `RemoveRim`, `RemoveActor`, constructor, the two
payload destructors and the SU_LinkList instances of both lists (two out-of-line list destructors are
compiler-generated rows).

## Bounds

- **observed** `.rdata` `0x002A7494`–`0x002A75D7`: the FLT_EPSILON / FLT_MAX / pi triplet that starts a TU
  including the math header, then "RimFile" … "REMOVEACTORRIM, %x from %x\n" in order of use. `.bss`
  `0x0030F784`–`0x0030F7D7`. Dynamic initializers `0x00219BF8` (run-time object, ctor `0x0012CE48`, atexit
  `0x0021B52C` → `0x0012CD24`) and `0x00219C0E` (RimLoadData list, ctor `0x001397DC`, atexit `0x0021B522` →
  `0x0012C73F`).
- **observed (start)** The file starts at `0x0012C522`, right after RimExecute.cpp's last function
  (CRimExecute::Run, `0x0012C41B`): the script copy constructor used by `Rim_Load` / `AddActorRim`
  ("CRimRunTimeCpy"), SetFrame (called by CRimExecute::NextFrame), the sound-bank callback, the RimLoadData
  payload destructor, `FindRim`, the RimLoadData node destructor, `RunActorRims` (called by
  CGameRimExecute::Update), the ActorRim payload destructor and the SU_LinkList instances of both lists
  (`0x0012C675`–`0x0012C743`, with the `SG/..` path of SU_LinkList.h like RimExecute.cpp's). The ActorRim
  list's Clear / Remove / DeleteNode / node destructor are emitted by gameRimExeGlobal.cpp (the NIM list
  helpers `0x00126C70`–`0x00126CD5`).
- **observed (end)** The code ends with the run-time object's constructor `0x0012CE48`. `0x0012CE67`–
  `0x0012D45F` is SoGlo particle WAD code (`.bss` from `0x0030F7D8`, strings "SPACEWARP %d NOT IN WAD" …
  "ERROR: Effect (%d) does not exist" at `0x002A75D8`–`0x002A7723`, before the next triplet); see
  findings/ParticleEngine.md. Those strings follow this file's without a triplet, so membership in this TU is
  not excluded by `.rdata` alone; the code is the particle engine's C API and is kept separate (hypothesis).

## Script loading (`Rim_Load`, `0x0012C744`)

- **observed** `Rim_Load(header, reload, inPlace)` (cdecl, returns bool) counts calls (`0x0030F798`). Unless
  `inPlace`, the header's running script (`+0x44`) comes from, in order:
  1. a scripts-of-groups copy: when the header has a group (`+0x6C`) and `0x000F5967` (the global at
     `0x002D5CF0`, "low memory" hypothesis) is set, a RimLoadData entry with the *name* hash gives the data a
     new 0x28-byte copy shares (copy constructor sets flag 0x800; "CRimRunTimeCpy", `__FILE__` line 0x13A;
     counters `0x0030F784` += 0x28, `0x0030F79C`++);
  2. the level's script pack (`0x0030F7A0`, "rimpack": count, `{hash, offset, size}` records): allocated on
     heap 0 ("Rimruntime"), copied, cached as a RimLoadData entry (name hash, size 0);
  3. the file `levels\rims\<name>.rim_5` (false if missing; "Loading: %s"): reloads and scripts without a
     group get the file buffer itself ("RimFileReload" / "RimFile"); scripts of groups go through the
     RimLoadData cache keyed by the *path* hash (users counted at `+4`) and get a private copy ("RimCache").
- **observed** Then `rim->header = header`, `header->sound (+0x78) = -1`, and unless the script is a shared
  copy (flag 0x800) the file image is relocated in place: tracks (0x28 bytes) follow the 0x28-byte script,
  then each track's child index list, the frames (8 bytes), all commands (0x10 bytes) and all parameters
  (8 bytes); child indices and command track indices become pointers. Header flag 0x200: a trigger record
  follows (`+0x70` = trigger when its leading count is non-zero, set up by `0x000C0617` with the data at
  +0x88); `+0x74` = the data after it (the object table RimExecute.cpp reads). Byte counters per kind at
  `0x0030F788`–`0x0030F794`.
- **observed (quirk)** A cached file that fails to load leaves the header's previous script pointer in place
  and still relocates it. The two caches use different keys (name hash for copies and pack entries, path hash
  for files), so pack entries are never found by the file path.

## The run-time object (`0x0030F7B4`, 0x24 bytes)

- **observed** `+0` the `levels\_global.rmp_5` buffer (count, 0x28-byte records `{name[0x20], id, offset}`,
  scripts' data; loaded on heap 0 by `LoadGlobals`, called by SX2FirstTimeEngine), `+4` count, `+8` the
  0x7C-byte headers ("globalsx2rim": name, id, flags |= 0x204, script = file + offset with flags |= 0x204,
  `Rim_Load(header, 0, 1)` then `0x000C1F98(header, 0, 0)`), `+0x0C` the ActorRim entry being run,
  `+0x10` the ActorRim list (SU_LinkList, nodes `{actor, param, copy}`), `+0x20` the records.
- **inferred** `0x0030F7C0` (named `g_cameraActor_0030F7C0` by gameRimExeAI.cpp) is `+0x0C`: the entry
  `RunActorRims` is running, whose first field is the actor; the "camera actor override" reading is this.
  The list at `0x0030F7C4` (gameRimExeGlobal.md's NIM list) is `+0x10`; its payload `+8` is the actor's
  script copy (RimNimPayload::entry), `+0x18` of which is the shared tracks pointer.
- **observed** `AddActorRim(id, actor, param)` (18 call sites; ids are name hashes such as `0xEBF92C49`,
  param -1 or 10): nothing for actors with misc flag 0x400 (`+0x4C8`); "ADDACTORRIM ERROR" when no global
  script with that id has a running script; an actor script (byte `+0x12` bit 0) is not added twice for one
  actor; clears the script's flags 0x10 / 0x04 and appends a copy (`__FILE__` line 0x28C).
  `RemoveActorRim(id, actor)` finds the entry by actor and shared tracks (logs "REMOVEACTORRIM" with the
  actor handle when the copy has flag 0x1000). `RemoveRim(copy)` (CRimExecute::Stop) and
  `RemoveActor(actor)` (actor removal `0x000B4160`) drop entries; `RemoveActor` returns true always.
- **observed** `0x0012CB32` (`Rim_FreeLoadData`, called by `0x000C5124`) clears the RimLoadData list; the
  payload destructor `0x0012C5D1` frees the data only when `0x002EEC64` is 0 and debugsettings +0x2EC is 1–3.

## Running scripts

- **observed** The copy constructor (`0x0012C522`) copies the words at +0, +2, +4 (flags), +6, +0x12, +0x14,
  +0x16 and the tracks / frames / header pointers, clears time (+8), frame (+0xC), frame record (+0x10) and
  the executed record (+0x20), sets the previous frame (+0xE) to -1 and flag 0x800. SetFrame keeps the frame
  as the previous one.
- **observed** `Rim_SoundBankCallback(state, a2, rim)` (gameRimExeSound.cpp's RimWadCallback): states 0 and 1
  clear flag 0x2000 (loading), state 2 also forgets the bank (header +0x78 = -1); other states do nothing.
- **observed** `RunActorRims` runs every ActorRim copy through GamePointers->rimExecute's vftable slot 1 (Run)
  with `+0x0C` naming the entry, then clears `+0x0C`.

## Harness notes

- `Rim_Load` is tested on a real file image (3 tracks, 2 frames, 2 commands, 1 parameter, optional trigger)
  reached through each source: pack (memcpy runs), cache list nodes, file stubs; the copy constructor
  `0x0012C522` is executed (so copies skip the relocation as in the game). 5 of 160 seeds are inconclusive
  (timeouts: a NULL file buffer makes both versions relocate lazily mapped memory at 0).
- Mutants that fail: the copy's previous frame and +0x13, the callback's state 1, the free mode bound, FindRim's
  running-script test, RunActorRims clearing +0x0C, the payload's delete target, skipping `users++`, parameter stride, `sound = 0`, the name hash for the file cache, the
  0x800 test, the trigger data offset, AddActorRim's flag mask and id test, RemoveActorRim's tracks test and
  log flag, LoadGlobals' flags and record base, RemoveActor stopping at the first match.
