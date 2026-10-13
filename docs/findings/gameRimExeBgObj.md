# CGameRimExeBgObj file (`0x00121CA7`–`0x00123212`)

Source: `src/unknown/gameRimExeBgObj.cpp`, `src/unknown/gameRimExeBgObj.h` (file name a hypothesis after
gameRimExeAI.cpp; directory probably `Matrix\Shared\RIM`). 45 functions, all VALIDATED: the constructor,
41 command handlers, two helpers and `RegisterFunctions`.

## Bounds and function discovery

- **observed** Code from the constructor `0x00121CA7` (right after CGameRimExeAI::RegisterFunctions) to
  CGameRimExeBgObj::RegisterFunctions (`0x00122FD0`-`0x00123212`, RTTI vftable slot 5); `0x00123213` is
  the CGameRimExeCamera constructor. `.rdata`: the three per-file floats, the vftable `0x002A4C88`, then the
  "BGOBJ" name and the handlers' strings (`0x002A4CA0`-`0x002A5292`). No `__FILE__` string.
- **observed** Three handlers are missing from the REA inventory (`0x0012244D` command 0x18, `0x001224A9`
  0x19, `0x00122AE2` 0x2E); their bodies are in `config/function_overrides.d/gameRimExeBgObj.tsv`.

## Class and handlers

- **observed** `CGameRimExeBgObj` = `CRimExecuteClass("BGOBJ")` with 0x31 handler slots; slot 4 is the shared
  `return true` (`0x000A8D8C`); slot 5 registers 41 handlers (ids 1-0x30 except 6-9, 0x1D, 0x1E, 0x24). The
  object is created as "RimExeGeom" (GamePointers +0x418).
- **observed** The second handler argument is the background object the command applies to (the AI file's
  `RimTriggerLink`, the objects a trigger points to): its world matrix at +0 (position +0x30), flags +0x50
  (0x80 hidden, 0x1000 no collision, 0x10000 targetable, 0x400000 transparent to the camera), handle +0x58,
  animation +0x64 (state +0x4C: frame, segment start/end, speed; play flags at *+0x44: 1 loop, 2 once),
  model +0x6C (name +4, materials +0xB4/+0xB8, 0x24 bytes each, movie textures flag +0x25 bit 0), health
  +0x70 (s16), LOD index +0x72, transparency +0x75-0x77, physics +0x80. Changes of visibility / collision
  set bits 3 / 4 of byte 2 of the record `0x000C089E` returns.
- **observed** HIDE / UNHIDE log `RimHeader +0x44 -> +0xC` as the frame: `RimHeader +0x44` is taken to be the
  running `CRim` (hypothesis, added to RimTypes.h).
- **observed** Command 0x2C (face the player) draws `rand()` once per non-zero parameter but uses only the
  first draw, and only as a flag (`rand() % (2n) - n != 0`): then the heading is replaced by a random
  "jitter" heading kept in GamePointers +0x47C / +0x480 (chosen by the size of the last heading, +0x478);
  otherwise the heading is stored and the jitter reset to -1. Headings at or beyond +-8 degrees are wrapped
  by two steps of 8 (`h - 8 - 8`), within 1 degree they become 0.

## Original quirks (reproduced)

- Command 0x13 (looping animation) logs "SetAnimNoLoop" like 0x12; LODINDEX prints an integer with `%.2f`;
  GetAnimFrame does not test the animation pointer; ActorImpulse (0x1F) passes the object's x coordinate
  as all three components of the position; AntiGravitySpace only logs that it must not be used.

## Shared headers changed

- `src/unknown/GamePointers.h`: `rimFaceHeading`, `rimFaceJitter1`, `rimFaceJitter2` (+0x478-0x480),
  padding replaced. `src/Matrix/Shared/RIM/RimTypes.h`: `RimHeader::rim` (+0x44; `name` shortened to
  0x44 bytes, nothing used its length).

## Harness notes

- **limitation** `Image.push_counts` counts only 4 argument words for the `0x0008CBAB` call of
  `0x00122576` (its argument block is built with `sub esp, 0xC` and stores through `eax = esp`): the
  position and the later arguments are not compared by validate.py (a mutant passing (x, y, z) survives
  there). Re-checked with a scratch wrapper that overrides `_arg_words` for that callee (14 words): passes,
  and the mutant fails. gameRimExeAI.cpp's ActorImpulse has the same call shape.
- The rigid body's virtual call (0x16) is tested through a fake vftable whose slot 8 is a `ret 8` function.
- Command 0x2C runs with its whole math chain executed (Mat4 helpers, normalize, signed angle, acos, sin,
  cos, sqrt). Mutants that fail: jitter ranges, multiply order, direction sign, `-x` for `0 - x` (0x27),
  the x87 product of BGTransparency, `>` for `>=` 0x7F, segment stores, the HIDE frame source. Surviving,
  equivalent for every reachable input: `h - 16` for `h - 8 - 8` (differs only for |h| >= 2^27; headings are
  within +-180) and `>` for `>= 8` (8 maps to 8 either way); re-reading the model pointer in the movie
  loops (stubs never change it).
