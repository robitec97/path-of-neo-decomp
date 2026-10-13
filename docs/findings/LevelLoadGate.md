# LevelLoadGate.cpp, `0x0003E49D`–`0x0003E4DE`

Source: `src/unknown/LevelLoadGate.cpp` (file name unknown, descriptive).
Kinds as in `docs/FINDINGS.md`. The one function (66 bytes) is VALIDATED.

## Translation unit and boundaries

- **observed** It lies between MoviePlayer.cpp (ends `0x0003E49C` with the
  `Movie2` deleting destructor) and the RPG interface (starts `0x0003E4DF`).
- **inferred** It is a translation unit of its own: the dynamic initializers
  run, in link order, MoviePlayer's header string `0x002CE4E4` and its two
  queues (`0x00218D98`–`0x00218DBA`), then a lone header-string thunk for
  `0x002CE500` (`0x00218DD0`), then the RPG interface's string `0x002CE51C`
  and its static object (`0x00218DDC`, `0x00218DE8`). One header-level static
  `std::string` exists per including file, so a third file sits between the
  two, and `0x0003E49D` is the only code there. Its only global, `0x002EEBE4`,
  lies between MoviePlayer's BSS (`0x002EEBA4`–`0x002EEBD3`) and the RPG
  interface's (`0x002EEC10`–`0x002EEC4F`).

## Contents

- **observed** `CanScheduleLevelLoad` (`0x0003E49D`), only caller
  `ScheduleLoadLevel` (`0x001383B3`, call at `0x001383EE`), which queues the
  load with "Waiting on Memory card. ScheduleLoadLevel: [%d,%d] has been
  queued" when it returns 0. It refuses while the memory-card state at
  `[0x002EFB4C]+0x20` is busy (`0x0003B785`: `+4` has bit 3 and none of bits
  9–11) and not idle (`0x0003BB64`: `+0x20..+0x2C` zero and `+0xC` == 11),
  only when `debugsettings+0x2E8` is set and the object exists, and always
  while `g_levelLoadBlocked` (`0x002EEBE4`) is non-zero.
- **observed** Nothing in the game region writes `0x002EEBE4` (one reference,
  the read here); it stays 0 (a debug switch, hypothesis).
- **inferred** `0x002EFB4C` is the Louie front-end object (the RPG interface
  looks HUD items up on it with `0x00144DA7`); the CLoadSaveManager code works
  on its `+0x20` (hypothesis: the manager is embedded there).

## Open questions

- The file's real name and whether it holds code elsewhere (only its BSS and
  initializer are seen).
