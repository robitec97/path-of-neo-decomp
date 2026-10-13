# MoviePlayer.cpp, `0x0003DBA4`–`0x0003E49C`

Source: `src/Matrix/Shared/General/MoviePlayer.cpp` / `.h`; the list template
`src/SU/SU_LinkList.h` (new, shared). Kinds as in `docs/FINDINGS.md`.
All 29 functions (2,297 bytes; 27 written + 2 compiler-generated deleting
destructors in `config/generated_functions.d/MoviePlayer.tsv`) VALIDATED.

## Translation unit and boundaries

- **observed** `Z:\M3\Code\Matrix\Shared\General\MoviePlayer.cpp` is the
  `__FILE__` of `new (0x18, file, 0x35D) sgMoviePlayer_CRI` in `0x0003DE52`.
  Class names from RTTI: `MoviePlayer` (vftable `0x002836A4`, slots 1–3
  `_purecall`), `Movie2` (vftable `0x00283618`). Messages name
  `MoviePlayer::GetMovieAudioByName()` and `Movie2::soundLoad()`; every other
  name is descriptive.
- **observed** Start: the code before it is the CLoadSaveManager / memory-card
  file, whose last function `CLoadSaveManager::Update` (`0x0003DAAE`, messages
  "CLoadSaveManager::Update ...") ends at `0x0003DBA3`. That file starts
  before `0x0003C000` (see "Range note" below). Its BSS ends at `0x002EEBA3`
  (`0x002EEBA0` is used by `0x0003C6F9`); this file's BSS starts at
  `0x002EEBA4` (`g_movieAudio`).
- **hypothesis** `0x0003DBA4` (`SX3PlayerGoal::SX3PlayerGoal`, 22 bytes, only
  caller `0x00048678` in SX3Player.cpp) is a COMDAT inline constructor. It sits
  exactly on the boundary, so it may as well be emitted at the end of the
  memory-card file; it is reconstructed here.
- **observed** End: the `Movie2` deleting destructor `0x0003E481` ends at
  `0x0003E49C`. `0x0003E49D` is a separate translation unit
  (`docs/findings/LevelLoadGate.md`).
- **observed** Dynamic initializers in link order: `0x00218D98` registers the
  `_Tidy` thunk of a header-level static `std::string` (`0x002CE4E4`; every
  file including that header has one: `0x002CE458`, `0x002CE490` before,
  `0x002CE500`, `0x002CE51C` after), then `0x00218DA4` / `0x00218DBA`
  construct the two queues (`SU_LinkList` constructor `0x001397DC`) and
  register `0x0021AF97` / `0x0021AF8D` (→ `0x0003DEC0`, the list destructor).

## Range note (`0x0003C000`–`0x0003DBA3`, not reconstructed)

- **observed** The assigned range `0x0003C000`–`0x0003F9F5` starts inside the
  memory-card file: `0x0003C000`–`0x0003C015` is the tail of `0x0003BFE0`, and
  the 47 functions `0x0003C016`–`0x0003DAAE` (CMemoryCard deleting destructor
  `0x0003C0F1`, the `SU_CommonFunctions.h` inline `0x0003C08C`, the
  CLoadSaveManager update state machine) continue code that begins before
  `0x0003C000`: CLoadSaveManager messages appear on both sides
  (`0x0003BDF4` "SetRetrySaveState", `0x0003BE54` "Hook_MemCardBoot",
  `0x0003BF0E` "SendOverlayCallback" before; `0x0003C3C2`…`0x0003DAAE` after),
  in-range functions call the earlier ones (`0x0003B7E5`, `0x0003BB64`,
  `0x0003BEE9`, …), and the 13-entry `s16` text-id table at `0x002CE474`
  (`.data`) is read by `0x0003B758` and by `0x0003D2CB`.
- **inferred** That file (start somewhere before `0x0003C000`, around the
  CMemoryCard methods at `0x0003B6E1`) ends at `0x0003DBA3`; it belongs to
  the previous range. MoviePlayer.cpp is the first file that starts in this
  range.

## Contents

- **observed** The player singleton `g_moviePlayer` (`0x002EEBAC`) is created
  by `MoviePlayer_Create` (called from SX2Game.cpp `0x00043B23`, tail-jumped
  to from `0x0013DF18`) and destroyed by `MoviePlayer_Destroy` (also called
  from `0x0013DF13`); `MoviePlayer_Update`
  and `MoviePlayer_Destroy` are platform callbacks (`0x002EFB2C`,
  `0x002EFB30`, stored by XBRender `0x00177EEF`). The CRI implementation
  (`SG\SG_MoviePlayer.cpp`) implements `Play`, `Update`, `StopAll`
  (slots 1–3) and calls `GetMovieAudioByName` / `soundLoad` / `soundStart`.
- **observed** Movie textures queue their movies in two `SU_LinkList`s named
  "List_PendingMovies": `g_moviesExclusive` (`0x002EEBB4`; a texture only
  once, checked with `Find` `0x000F924B`) and `g_moviesPending`
  (`0x002EEBC4`). `MoviePlayer_Frame` (called by SX2Game_Frame `0x00044ED3`)
  tail-jumps to `MoviePlayer_StartPending`: exclusive movies first set the game
  state `0x002EF238` to 3 and start on the next frame with the game's sound
  paused (state 2); afterwards the sound is resumed unless a counted movie
  plays. Ghidra merged the two functions (`config/function_overrides.d`).
- **observed** `MoviePlayer_Frame` (hold flag `0x002EEBB0`, set by RIM
  handler `0x00123E1F`) tests the player's list count (`+0x10`) where
  `MoviePlayer_StartPending` tests the counted-movie count (`+4`).
- **observed** Sound: records of `common\misc\FMVSoundsV2.bin` (0x54 bytes,
  loaded by SX2Game.cpp into `0x002EEBA4`/`0x002EEBA8`) are matched as an
  upper-cased substring of the movie name. `soundLoad` mutes sound groups
  0, 4, 1, 5, 6, 3 and starts mix program 0x5F when the record's `+0x4C` is
  non-zero or there is no record, then prepares the record's sound (low 16
  bits) with the callback `Movie2_SoundEvent` (event 0: state 2, event 9:
  handle released); `soundUnload` reverses it. Nothing happens unless
  `debugsettings+0x2E0` (sound enabled, hypothesis) is set.
- **observed** `MoviePlayer_SetGameSoundPaused` calls slots 15 and 14 of
  `GamePointers::m_140` except in level 0x13 load point 2 (front end,
  hypothesis); also called by `0x0016FABF`.

## Harness notes

- **limitation** `callee_arg_reads` stops following the stack after an
  indirect call, so `0x0003DBBA`'s read of its argument (`push [esp+4]` after
  `call [eax+0x3C]`) is not seen and the harness compares **no** argument
  words of calls to it (in any caller). The specs of `0x0003DF73` and
  `0x0003E0B3` therefore execute `0x0003DBBA` with a faked `m_140` vftable
  whose slot 14 (`0x001384DA`) reads the value; a mutation that passes the
  wrong count now fails. Other callers (`0x0016FABF`) are affected too.
- Slots 1–3 of `MoviePlayer` are declared non-pure and mapped to `_purecall`
  in `config/symbols.d/MoviePlayer.tsv` (clang turns an abstract class's
  deleting destructor into a trap).
- SUString's constructors and destructor are called out of line here; the
  `MovieString` view maps them to SUString's addresses.

## Open questions

- The meaning of game state 3 at `0x002EF238` beyond "start the exclusive
  movies", of `Movie2::m_0C/m_10/m_14/m_20`, and of the queued value passed as
  `Play`'s fourth argument.
