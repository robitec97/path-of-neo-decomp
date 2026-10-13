# CGameRimExeCamera file (`0x00123213`–`0x00123A39`)

Source: `src/unknown/gameRimExeCamera.cpp`, `src/unknown/gameRimExeCamera.h` (file name a hypothesis after
gameRimExeAI.cpp; directory probably `Matrix\Shared\RIM`). 23 functions, all VALIDATED: the constructor,
21 command handlers and `RegisterFunctions`.

## Bounds and function discovery

- **observed** Code from the constructor `0x00123213` (after CGameRimExeBgObj::RegisterFunctions) to
  CGameRimExeCamera::RegisterFunctions (`0x0012390F`-`0x00123A39`, RTTI vftable slot 5); `0x00123A3A` is
  the CGameRimExeGlobal constructor. `.rdata`: the vftable `0x002A5298`, "CAMERA" and four messages.
- **observed** Six handlers are missing from the REA inventory (`0x00123363` command 4, `0x001233C8` 5,
  `0x00123715` 0x11, `0x0012378B` 0x12, `0x001237C4` 0x15, `0x001237FD` 0x16); their bodies are in
  `config/function_overrides.d/gameRimExeCamera.tsv`.

## Class and handlers

- **observed** `CGameRimExeCamera` = `CRimExecuteClass("CAMERA")` with 0x18 handler slots; slot 5 registers
  21 handlers (ids 1-0x17 except 6 and 8). Created as "RimExeCamera" (GamePointers +0x434).
- **observed** Every handler works on AnimEd's camera blender (`viewport +0x234 +0x78`,
  `CCamBlender::FindCamera(id, create, blend)`): camera 11 (CRimCamera, blend 1) shows script camera objects
  (methods in the file `0x00038B2C`-`0x0003965F`/`0x00039xxx`), camera 10 (CFlightCam, blend 20 frames)
  follows camera paths, camera 0 (CFollowCamera2) gets fov / roll / +0x96 / +0x9C, camera 2
  (CTrackTriggerCamera) +0x98 / +0x9C.
- **observed** The second handler argument is the script's camera object; for commands 0x11 it is a camera
  path (0xE0 bytes, AnimEd/Camera.h's CamPath): +0x1C handle, +0x20 flags (8 = active path of its group),
  +0xB0 group number. Camera.h's comment calls +0xB0 "curve 8 (never fixed up)": it is not a curve.
  Paths are found by handle in `GamePointers13C +0xA0` (count `+0x50`).
- **observed** PlayRandomCamera picks `children[rand() & (count - 1)]` (only uniform for power-of-two group
  sizes). ResetFlightCam's not-found test compares the loop index with -1 after a search (an inlined
  "find index" helper).
- **observed** Command 0x14 calls `0x0016F111`, a `ret 8` function shared by identical-code folding (it is
  also CLiftNearEdgeTweaker::Update): an empty CFlightCam method in this build.

## Harness notes

- GAMECAMERA / FlightCamera pass FindCamera's blend through the argument slot left by a RimTrace call
  (no pop in between); the harness compares it like a pushed argument.
- Mutants that fail: `% count` for `& (count - 1)`, the flight start time, the self test of 0x11, the
  else-if of 0x13, the argument order of the path blend, the create flag of GAMECAMERA, the tunable index,
  the conditional +0x9C store.
